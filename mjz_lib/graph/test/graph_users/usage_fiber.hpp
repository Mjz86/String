/*MIT License

Copyright (c) 2026 Mjz86

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
*/
/* usage_fiber.hpp -- "fiber": the minimum-cost fiber layout for a small
 * regional ISP, written by a FIRST-TIME user of mjz::graph_ns (UX usage:
 * fiber).
 *
 * THE SCENARIO
 *   7 neighborhoods (nodes 0..6).  11 candidate fiber links, each with a
 * positive integer cost.  Find the minimum-cost connected layout = the
 * minimum spanning forest of the undirected link graph.  One link pair
 * is PARALLEL (two distinct links between Birch and Dell, costs 4 and
 * 9): the cheap one must win, and the pair must not confuse the engines
 * (no double-pick, no cycle through the twins).
 *
 * THE INPUT CONVENTION (found in ALGO.md's opt/mst.hpp banner + the s51
 * fuzz test): the three MSF engines walk a DIRECTED CSR, so
 * "undirected" is the caller's convention -- each link enters the rows
 * TWICE (u->v and v->u, the same weight on both arcs).
 * 11 links -> 22 arcs.  Rows are built with ascending targets (ALGO.md
 * notes prim's seed scan relies on "rows are id-ascending").
 *
 * HAND-DERIVED MST (done on paper BEFORE running anything)
 *   links sorted by (cost, link id):
 *     (3,  Elm-Fir     4-5) accept  {4,5}
 *     (4,  Birch-Dell  1-3) accept  {1,3}                <- cheap twin
 *     (5,  Alder-Cedar 0-2) accept  {0,2}
 *     (6,  Birch-Cedar 1-2) accept  {0,1,2,3}
 *     (7,  Alder-Birch 0-1) reject  (cycle)
 *     (7,  Cedar-Fir   2-5) accept  {0,1,2,3,4,5}
 *     (8,  Dell-Elm    3-4) reject  (cycle)
 *     (9,  Birch-Dell  1-3) reject  (cycle)               <- expensive twin
 *     (10, Elm-Grove   4-6) accept  {0..6} -- connected, done
 *     (11, Cedar-Dell  2-3) reject ; (12, Fir-Grove 5-6) reject
 *   => total = 3 + 4 + 5 + 6 + 7 + 10 = 35,
 *      6 tree edges = 7 nodes - 1 component.
 *   Uniqueness: the only same-weight swap available is Alder-Birch(7)
 *   for Cedar-Fir(7); that leaves {0,1,2,3} and {4,5,6} disconnected,
 *   so the total-35 tree is the unique MST and every engine must land
 *   on the SAME link set: {Alder-Cedar, Birch-Cedar, Birch-Dell(cheap),
 *   Cedar-Fir, Elm-Fir, Elm-Grove} = link ids {1, 2, 3, 7, 8, 10}.
 */

#ifndef MJZ_GRAPH_USERS_USAGE_FIBER_FILE_
#define MJZ_GRAPH_USERS_USAGE_FIBER_FILE_

#include "../../csr.hpp"     /* make_basic_forest / traversal_result_t */
#include "../../opt/mst.hpp" /* the three MSF engines (opt_ns) */

namespace fiber_usage_ns {
namespace g = ::mjz::graph_ns;
namespace go = ::mjz::graph_ns::opt_ns;
using ::mjz::uintlen_t;
using ::mjz::version_t;

inline constexpr version_t k_fiber_ver{}; /* named version, per lib guidance */

/* ------------------------------ the map -------------------------------- */

inline constexpr std::array<const char *, 7> k_hoods{
    {"Alder", "Birch", "Cedar", "Dell", "Elm", "Fir", "Grove"}};
inline constexpr uintlen_t k_n = 7;

struct link_t {
  uintlen_t a, b;
  uint32_t cost;
};

/* the 11 candidate links (a, b, cost); ids 3/4 are the PARALLEL pair. */
inline constexpr std::array<link_t, 11> k_links{{
    {0, 1, 7},  /* 0  Alder-Birch                 */
    {0, 2, 5},  /* 1  Alder-Cedar                 */
    {1, 2, 6},  /* 2  Birch-Cedar                 */
    {1, 3, 4},  /* 3  Birch-Dell   cheap twin     */
    {1, 3, 9},  /* 4  Birch-Dell   expensive twin */
    {2, 3, 11}, /* 5  Cedar-Dell                  */
    {3, 4, 8},  /* 6  Dell-Elm                    */
    {4, 5, 3},  /* 7  Elm-Fir                     */
    {4, 6, 10}, /* 8  Elm-Grove                   */
    {5, 6, 12}, /* 9  Fir-Grove                   */
    {2, 5, 7},  /* 10 Cedar-Fir                   */
}};
inline constexpr uintlen_t k_link_n = k_links.size();

constexpr bool links_are_wellformed() {
  for (const link_t &l : k_links)
    if (l.a >= k_n || l.b >= k_n || l.a == l.b || l.cost == 0)
      return false;
  return true;
}
static_assert(links_are_wellformed(), "every link joins two distinct hoods");
static_assert(k_links[3].a == k_links[4].a && k_links[3].b == k_links[4].b &&
                  k_links[3].cost < k_links[4].cost,
              "links 3 and 4 are the parallel pair, 3 the cheaper one");

/* the hand-derived answer (see the file header): link ids {1,2,3,7,8,10}. */
inline constexpr std::array<uintlen_t, 6> k_hand_links{{1, 2, 3, 7, 8, 10}};
inline constexpr uint32_t k_hand_total = 35;

/* --------------------------- my own DSU --------------------------------- */
/* deliberately NOT the library's dsu.hpp, so the connectivity / oracle
 * checks below are independent of the code under test.                 */

struct my_dsu_t {
  std::vector<uintlen_t> p{};
  void init(uintlen_t n_) {
    p.resize(n_);
    std::iota(p.begin(), p.end(), uintlen_t(0));
  }
  uintlen_t find(uintlen_t x) noexcept {
    while (p[x] != x) {
      p[x] = p[p[x]];
      x = p[x];
    }
    return x;
  }
  void unite(uintlen_t a, uintlen_t b) noexcept { p[find(a)] = find(b); }
};

/* ------------------------- riding one engine ---------------------------- */

enum class engine_e { kruskal_e, prim_e, boruvka_e };

struct mst_run_t {
  uint32_t total = 0;
  std::vector<uintlen_t> edges;         /* the result's chosen flat arc ids  */
  uint32_t streamed_total = 0;          /* sum of the on_edge_picked weights */
  std::vector<uintlen_t> streamed_arcs; /* arc id of each pick, in pick order */
  std::vector<uintlen_t> streamed_links; /* link id of each pick           */
  bool streamed_triple_ok = true; /* every streamed id was truthful      */
};

template <engine_e engine_v>
inline mst_run_t run_engine(const g::traversal_result_t<k_fiber_ver> &net,
                            const std::vector<uint32_t> &flat_w,
                            const std::vector<uintlen_t> &flat_link) {
  mst_run_t r{};
  /* the weighted face: every lookup is weight_of_edge(edge_id) -- a
   * full canonical edge id whose .index is the flat CSR arc id.        */
  auto w_of = [&flat_w](g::edge_id_t<k_fiber_ver> e) noexcept -> uint32_t {
    return flat_w[e.index];
  };
  /* the streaming face: every ACCEPTED forest edge arrives as
   * on_edge_picked(weighted_edge_id) with the weight riding the id.    */
  auto on_pick = [&](g::weighted_edge_id_t<k_fiber_ver, uint32_t> we) noexcept {
    r.streamed_total += we.weight;
    r.streamed_arcs.push_back(we.index);
    r.streamed_links.push_back(flat_link[we.index]);
    const auto [fu, tu] = net.get_edge_from_to(we.index);
    r.streamed_triple_ok = r.streamed_triple_ok && fu == we.from &&
                           tu == we.to && flat_w[we.index] == we.weight;
  };
  go::minimum_spanning_forest_result_t<k_fiber_ver, uint32_t> res{};
  if constexpr (engine_v == engine_e::kruskal_e)
    res = go::calculate_minimum_spanning_forest_kruskal_events(net, w_of,
                                                               on_pick);
  else if constexpr (engine_v == engine_e::prim_e)
    res = go::calculate_minimum_spanning_forest_prim_events(net, w_of, on_pick);
  else
    res = go::calculate_minimum_spanning_forest_boruvka_events(net, w_of,
                                                               on_pick);
  r.total = res.total;
  r.edges = std::move(res.edges);
  return r;
}

inline std::vector<uintlen_t>
links_of_arcs(const std::vector<uintlen_t> &arcs,
              const std::vector<uintlen_t> &flat_link) {
  std::vector<uintlen_t> out;
  out.reserve(arcs.size());
  for (uintlen_t e : arcs)
    out.push_back(flat_link[e]);
  std::ranges::sort(out);
  return out;
}

inline uintlen_t components_spanned_by(const std::vector<uintlen_t> &links) {
  my_dsu_t d{};
  d.init(k_n);
  for (uintlen_t l : links)
    d.unite(k_links[l].a, k_links[l].b);
  uintlen_t comps = 0;
  for (uintlen_t u = 0; u < k_n; ++u)
    comps += uintlen_t(d.find(u) == u);
  return comps;
}

/* --------------------- oracle 1: brute-force subsets --------------------- */
/* 2^11 link subsets; keep the ones that are spanning trees (n-1 links,
 * all connected) and take the minimum total.  11 links is why this is
 * feasible at all.                                                        */

inline uint32_t brute_force_mst(uintlen_t &found_trees) {
  uint32_t best = ~uint32_t(0);
  found_trees = 0;
  const uint32_t masks = uint32_t(1u) << k_link_n;
  for (uint32_t mask = 0; mask < masks; ++mask) {
    uintlen_t cnt = 0;
    uint32_t wsum = 0;
    my_dsu_t d{};
    d.init(k_n);
    for (uintlen_t l = 0; l < k_link_n; ++l)
      if ((mask >> l) & 1u) {
        ++cnt;
        wsum += k_links[l].cost;
        d.unite(k_links[l].a, k_links[l].b);
      }
    if (cnt != k_n - 1)
      continue; /* a spanning tree of 7 nodes has exactly 6 links */
    uintlen_t comps = 0;
    for (uintlen_t u = 0; u < k_n; ++u)
      comps += uintlen_t(d.find(u) == u);
    if (comps == 1) {
      ++found_trees;
      best = std::min(best, wsum);
    }
  }
  return best;
}

/* ------------- oracle 2: my own Prim, DIFFERENT tie-break --------------- */
/* seeded at Grove (the library seeds at node 0), ties resolved by the
 * HIGHEST node id (the library keeps the lowest), links scanned in
 * reverse and relax ties keeping the FIRST-seen (highest link id).
 * The MSF total is unique (cut property), so any correct tie-break --
 * mine included -- must still land on 35.                                  */

inline uint32_t my_own_prim_total() {
  std::vector<char> in(k_n, 0);
  std::vector<uint32_t> best(k_n, ~uint32_t(0));
  uint32_t total = 0;
  uintlen_t planted = 1;
  in[k_n - 1] = 1;
  while (planted < k_n) {
    for (uintlen_t li = k_link_n; li-- > 0;) {
      const link_t &lk = k_links[li];
      for (int dir = 0; dir < 2; ++dir) {
        const uintlen_t u = dir ? lk.b : lk.a;
        const uintlen_t v = dir ? lk.a : lk.b;
        if (!in[u] || in[v])
          continue;
        if (lk.cost < best[v]) /* strict: first-seen (highest link id) wins */
          best[v] = lk.cost;
      }
    }
    uintlen_t pick = k_n; /* none */
    for (uintlen_t v = k_n; v-- > 0;) {
      if (in[v] || best[v] == ~uint32_t(0))
        continue;
      if (pick == k_n || best[v] < best[pick])
        pick = v; /* strict: the highest node id wins ties */
    }
    if (pick == k_n)
      break; /* disconnected (not ours) */
    in[pick] = 1;
    ++planted;
    total += best[pick];
  }
  return total;
}

/* ------------------------------- the run -------------------------------- */

inline int run_fiber() {
  int checks = 0, fails = 0;
  auto check = [&checks, &fails](bool ok, const char *fact) {
    ++checks;
    std::printf("  [%s] %s\n", ok ? "PASS" : "FAIL", fact);
    if (!ok)
      ++fails;
  };

  std::printf("== fiber: the 7-neighborhood minimum-cost layout "
              "(mjz::graph_ns opt/mst.hpp) ==\n\n");

  /* (1) build the UNDIRECTED graph: every link in BOTH directions.
   *     make_basic_forest copies rows verbatim (no dedup -- the
   *     parallel twins must survive), flattening row-major, so the
   *     flat tables below are built in the same row-major order.     */
  std::vector<std::vector<uintlen_t>> rows(k_n);
  std::vector<uint32_t> flat_w;     /* weight per flat arc id      */
  std::vector<uintlen_t> flat_link; /* link id per flat arc id     */
  {
    struct row_arc_t {
      uintlen_t to, link;
      uint32_t w;
    };
    std::vector<std::vector<row_arc_t>> per_row(k_n);
    for (uintlen_t l = 0; l < k_link_n; ++l) {
      per_row[k_links[l].a].push_back({k_links[l].b, l, k_links[l].cost});
      per_row[k_links[l].b].push_back({k_links[l].a, l, k_links[l].cost});
    }
    for (uintlen_t u = 0; u < k_n; ++u) {
      std::ranges::stable_sort(per_row[u], {}, &row_arc_t::to);
      rows[u].reserve(per_row[u].size());
      for (const row_arc_t &a : per_row[u]) {
        rows[u].push_back(a.to);
        flat_w.push_back(a.w);
        flat_link.push_back(a.link);
      }
    }
  }
  const g::traversal_result_t<k_fiber_ver> net =
      g::make_basic_forest<k_fiber_ver>(rows);

  check(net.is_graph() && net.node_count() == k_n &&
            net.edge_count() == 2 * k_link_n,
        "built CSR: 7 nodes, 22 arcs (11 links x both directions), "
        "is_graph() holds");
  bool undirected_ok = true;
  for (uintlen_t l = 0; l < k_link_n; ++l) {
    uintlen_t seen = 0;
    uint32_t w0 = 0;
    uintlen_t f0 = 0, t0 = 0;
    for (uintlen_t e = 0; e < net.edge_count(); ++e)
      if (flat_link[e] == l) {
        const auto [u, v] = net.get_edge_from_to(e);
        if (seen == 0) {
          w0 = flat_w[e];
          f0 = u;
          t0 = v;
        } else {
          undirected_ok =
              undirected_ok && w0 == flat_w[e] && f0 == v && t0 == u;
        }
        ++seen;
      }
    undirected_ok = undirected_ok && seen == 2;
  }
  check(undirected_ok,
        "the input is honestly undirected: every link = exactly 2 mirror "
        "arcs (u->v and v->u) with the same cost");

  /* (2) run ALL THREE engines (the events faces -- the picks stream). */
  const mst_run_t kr = run_engine<engine_e::kruskal_e>(net, flat_w, flat_link);
  const mst_run_t pr = run_engine<engine_e::prim_e>(net, flat_w, flat_link);
  const mst_run_t bo = run_engine<engine_e::boruvka_e>(net, flat_w, flat_link);

  std::printf("\n-- the three faces (events family) --\n");
  check(kr.total == k_hand_total,
        "kruskal face total == 35 (the hand-derived cost)");
  check(pr.total == k_hand_total, "prim face total == 35");
  check(bo.total == k_hand_total, "boruvka face total == 35");
  check(kr.total == pr.total && pr.total == bo.total,
        "all three engines agree on the total");

  /* (3) per-engine forest facts: connected, edge count == n - comps,
   *     and riding the streaming picks.                              */
  struct engine_view_t {
    const mst_run_t *run;
    const char *name;
  };
  const std::array<engine_view_t, 3> engines{
      {{&kr, "kruskal"}, {&pr, "prim"}, {&bo, "boruvka"}}};
  for (const engine_view_t &eng : engines) {
    const std::string nm(eng.name);
    const std::vector<uintlen_t> links =
        links_of_arcs(eng.run->edges, flat_link);
    const uintlen_t comps = components_spanned_by(links);
    check(comps == 1, (nm + ": the chosen links connect all 7 neighborhoods "
                            "(no leftover component)")
                          .c_str());
    check(eng.run->edges.size() == k_n - comps,
          (nm + ": edge count == n - components (" +
           std::to_string(k_n - comps) + " == " + std::to_string(k_n) + " - " +
           std::to_string(comps) + ")")
              .c_str());
    check(eng.run->streamed_total == eng.run->total,
          (nm + ": riding the picks -- the streamed on_edge_picked "
                "weights sum to the result total")
              .c_str());
    {
      std::vector<uintlen_t> a = eng.run->streamed_arcs, b = eng.run->edges;
      std::ranges::sort(a);
      std::ranges::sort(b);
      check(a == b, (nm + ": the streamed picks are exactly the result's edge "
                          "list")
                        .c_str());
    }
    check(eng.run->streamed_triple_ok,
          (nm + ": every streamed pick carries the truthful "
                "(from, to, weight) triple")
              .c_str());
    bool has_cheap = false, has_dear = false;
    for (uintlen_t l : links)
      has_cheap = has_cheap || l == 3, has_dear = has_dear || l == 4;
    check(has_cheap && !has_dear,
          (nm + ": the parallel pair resolves -- cheap Birch-Dell (4) "
                "chosen, expensive twin (9) untouched")
              .c_str());
  }

  /* (4) the three engines pick the same link set == the hand derivation. */
  {
    const std::vector<uintlen_t> kl = links_of_arcs(kr.edges, flat_link);
    const std::vector<uintlen_t> pl = links_of_arcs(pr.edges, flat_link);
    const std::vector<uintlen_t> bl = links_of_arcs(bo.edges, flat_link);
    const std::vector<uintlen_t> hand(k_hand_links.begin(), k_hand_links.end());
    check(kl == pl && pl == bl && kl == hand,
          "all three pick the same link set == hand-derived "
          "{Alder-Cedar, Birch-Cedar, Birch-Dell(cheap), Cedar-Fir, "
          "Elm-Fir, Elm-Grove}");
    std::printf("\nthe minimum-cost layout (total %u):", (unsigned)kr.total);
    for (uintlen_t l : kl)
      std::printf("  %s-%s(%u)", k_hoods[k_links[l].a], k_hoods[k_links[l].b],
                  (unsigned)k_links[l].cost);
    std::printf("\n");
  }

  /* (5) the oracles. */
  std::printf("\n-- the oracles --\n");
  uintlen_t found_trees = 0;
  const uint32_t brute_best = brute_force_mst(found_trees);
  check(brute_best == k_hand_total && found_trees > 0,
        "brute-force oracle: best total over all 2^11 link subsets "
        "(spanning trees only) == 35");
  const uint32_t my_total = my_own_prim_total();
  check(my_total == k_hand_total,
        "my own Prim (seeded at Grove, ties by highest node id) also "
        "totals 35 -- the total is tie-break invariant");

  /* (6) bonus: the plain range faces (weights as a plain vector). */
  {
    const auto rk = go::calculate_minimum_spanning_forest_kruskal(net, flat_w);
    const auto rp = go::calculate_minimum_spanning_forest_prim(net, flat_w);
    const auto rb = go::calculate_minimum_spanning_forest_boruvka(net, flat_w);
    check(rk.total == k_hand_total && rp.total == k_hand_total &&
              rb.total == k_hand_total,
          "the range faces (kruskal/prim/boruvka over a plain weight "
          "vector) also total 35");
  }

  std::printf("\nfiber self-checks: %d/%d passed%s\n", checks - fails, checks,
              fails ? "  <-- FAILURES" : "");
  return fails ? 1 : 0;
}
} // namespace fiber_usage_ns

/* global-scope entry point; returns 0 iff every pinned fact held */
using fiber_usage_ns::run_fiber;

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_usage_fiber(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return run_fiber();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GRAPH_USERS_USAGE_FIBER_FILE_
