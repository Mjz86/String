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
#ifndef MJZ_UX_USAGE_OPT_GRAPHS_HPP
#define MJZ_UX_USAGE_OPT_GRAPHS_HPP

// First-time-user UX exercise of the "opt" graph-family public headers:
//   mst.hpp, flow.hpp, matching.hpp, cut.hpp, biconnect.hpp, euler.hpp,
//   distances.hpp, edge.hpp  (mjz_lib/graph/opt/*.hpp).
// Every public calculate_* face (+ gomory_hu_query + the two edge queries)
// is driven on a small hand-checkable input, degenerates included.

// true-relative includes from mjz_lib/test_users/ux/:
#include "../../../opt/biconnect.hpp"
#include "../../../opt/cut.hpp"
#include "../../../opt/distances.hpp"
#include "../../../opt/edge.hpp"
#include "../../../opt/euler.hpp"
#include "../../../opt/flow.hpp"
#include "../../../opt/matching.hpp"
#include "../../../opt/mst.hpp"

namespace uxopt {
using mjz::graph_ns::uintlen_t;
using mjz::graph_ns::opt_ns::none_v;
namespace og = mjz::graph_ns::opt_ns;

inline unsigned ux_total = 0;
inline unsigned ux_failed = 0;

inline void ck(bool ok, const char *what) {
  ++ux_total;
  if (!ok)
    ++ux_failed;
  std::printf("[%s] check %u: %s\n", ok ? "PASS" : "FAIL", ux_total, what);
}

using uvec = std::vector<uintlen_t>;
using graph_t = mjz::graph_ns::traversal_result_t<>;

inline graph_t uxg(std::vector<uvec> rows) {
  return mjz::graph_ns::make_basic_forest(rows);
}
inline bool veq(const uvec &a, std::initializer_list<uintlen_t> xs) {
  return a == uvec(xs);
}

// ===========================================================================
// mst.hpp -- kruskal / prim / boruvka, events faces + range faces
// ===========================================================================
inline void mst_tests() {
  { // one CSR arc per undirected edge (rows NOT symmetric)
    const graph_t g1 = uxg({{1, 3}, {2}, {}, {2}});
    const std::vector<uint32_t> w1{1, 4, 2, 3};
    const auto rk = og::calculate_minimum_spanning_forest_kruskal(g1, w1);
    ck(rk.total == 6 && veq(rk.edges, {0, 2, 3}),
       "mst/kruskal range, 1-arc rows: total 6, edges {0,2,3}");
    const auto rb = og::calculate_minimum_spanning_forest_boruvka(g1, w1);
    ck(rb.total == 6 && veq(rb.edges, {0, 2, 3}),
       "mst/boruvka range, 1-arc rows: total 6, edges {0,2,3}");
    const auto rp = og::calculate_minimum_spanning_forest_prim(g1, w1);
    ck(rp.total == 7 && rp.edges.size() == 3,
       "mst/prim range, 1-arc rows: OBSERVED total 7 -- prim scans out-rows "
       "only, kruskal/boruvka say 6 (header silent on row symmetry)");
  }
  { // symmetric rows: every undirected edge in BOTH endpoint rows
    const graph_t g2 = uxg({{1, 3}, {0, 2}, {1, 3}, {0, 2}});
    const std::vector<uint32_t> w2{1, 4, 1, 2, 2, 3, 4, 3};
    const auto rk = og::calculate_minimum_spanning_forest_kruskal(g2, w2);
    const auto rp = og::calculate_minimum_spanning_forest_prim(g2, w2);
    const auto rb = og::calculate_minimum_spanning_forest_boruvka(g2, w2);
    ck(rk.total == 6 && veq(rk.edges, {0, 3, 5}) && rp.total == 6 &&
           veq(rp.edges, {0, 3, 5}) && rb.total == 6 &&
           veq(rb.edges, {0, 3, 5}),
       "mst all three engines, symmetric rows: totals 6, identical edge sets "
       "{0,3,5}");
    uintlen_t picks = 0;
    uint32_t wsum = 0, lastw = 0;
    bool asc = true;
    const auto rk2 = og::calculate_minimum_spanning_forest_kruskal_events(
        g2, [&](auto eid) noexcept { return w2[eid.index]; },
        [&](auto weid) noexcept {
          ++picks;
          wsum += weid.weight;
          if (weid.weight < lastw)
            asc = false;
          lastw = weid.weight;
        });
    ck(rk2.total == 6 && picks == 3 && wsum == 6 && asc,
       "mst/kruskal events: 3 picks summing 6, ascending (w,id) pick order");
    uintlen_t pp = 0;
    uint32_t ps = 0;
    const auto rp2 = og::calculate_minimum_spanning_forest_prim_events(
        g2, [&](auto eid) noexcept { return w2[eid.index]; },
        [&](auto weid) noexcept {
          ++pp;
          ps += weid.weight;
        });
    ck(rp2.total == 6 && pp == 3 && ps == 6,
       "mst/prim events: 3 picks, weight 6");
    uintlen_t bp = 0;
    uint32_t bs = 0;
    const auto rb2 = og::calculate_minimum_spanning_forest_boruvka_events(
        g2, [&](auto eid) noexcept { return w2[eid.index]; },
        [&](auto weid) noexcept {
          ++bp;
          bs += weid.weight;
        });
    ck(rb2.total == 6 && bp == 3 && bs == 6,
       "mst/boruvka events: 3 picks, weight 6");
  }
  { // disconnected: minimum spanning FOREST
    const graph_t g3 = uxg({{1}, {}, {3}, {}});
    const std::vector<uint32_t> w3{2, 3};
    const auto rf = og::calculate_minimum_spanning_forest_kruskal(g3, w3);
    const auto rfp = og::calculate_minimum_spanning_forest_prim(g3, w3);
    ck(rf.total == 5 && veq(rf.edges, {0, 1}) && rfp.total == 5 &&
           rfp.edges.size() == 2,
       "mst disconnected: forest total 5, 2 edges (kruskal + prim)");
  }
  { // degenerates + self loops
    const std::vector<uint32_t> w0{};
    ck(og::calculate_minimum_spanning_forest_kruskal(uxg({}), w0).total == 0 &&
           og::calculate_minimum_spanning_forest_prim(uxg({}), w0).total == 0 &&
           og::calculate_minimum_spanning_forest_boruvka(uxg({}), w0).total ==
               0,
       "mst empty graph: all three totals 0");
    ck(og::calculate_minimum_spanning_forest_kruskal(uxg({{}}), w0).total ==
               0 &&
           og::calculate_minimum_spanning_forest_prim(uxg({{}}), w0).total ==
               0 &&
           og::calculate_minimum_spanning_forest_boruvka(uxg({{}}), w0).total ==
               0,
       "mst lone node: all three totals 0");
    const graph_t gs = uxg({{0, 1}, {}});
    const std::vector<uint32_t> ws{1, 7};
    const auto rs = og::calculate_minimum_spanning_forest_kruskal(gs, ws);
    ck(rs.total == 7 && veq(rs.edges, {1}) &&
           og::calculate_minimum_spanning_forest_prim(gs, ws).total == 7,
       "mst self loop skipped: total 7, edge {1}");
  }
}

// ===========================================================================
// flow.hpp -- dinic max flow, s-t min cut, min-cost successive shortest paths
// ===========================================================================
inline void flow_tests() {
  const graph_t g = uxg({{1, 2}, {2, 3}, {3}, {}});
  // arcs: e0:0->1 e1:0->2 e2:1->2 e3:1->3 e4:2->3
  const std::vector<uint32_t> caps{3, 2, 2, 2, 3};
  uint32_t aug = 0;
  uintlen_t augn = 0;
  const auto mf = og::calculate_maximum_flow_events(
      0, 3, g, [&](uintlen_t e) noexcept { return caps[e]; },
      [&](auto f) noexcept {
        aug += f;
        ++augn;
      });
  ck(mf.flow == 5 && aug == 5 && mf.edge_flow.size() == 5 &&
         mf.edge_flow[0] + mf.edge_flow[1] == 5 &&
         mf.edge_flow[3] + mf.edge_flow[4] == 5 && mf.cut_side[0] == 1 &&
         !mf.cut_side[3],
     "flow/max-flow events: value 5, augmentation stream sums 5, edge_flow "
     "conserves, cut side separates 0/3");
  ck(og::calculate_maximum_flow(0, 3, g, caps).flow == 5,
     "flow/max-flow range face: 5");
  const auto cut = og::calculate_st_min_cut_events(
      0, 3, g, [&](uintlen_t e) noexcept { return caps[e]; },
      [](auto) noexcept {});
  uint32_t cross = 0;
  for (uintlen_t e : cut.cut_edges)
    cross += caps[e];
  ck(cut.weight == 5 && cross == 5 && cut.source_side[0] && !cut.source_side[3],
     "flow/st-min-cut events: weight 5, crossing caps sum 5");
  ck(og::calculate_st_min_cut(0, 3, g, caps).weight == 5,
     "flow/st-min-cut range face: 5");
  const std::vector<int32_t> costs{1, 5, 1, 1, 1};
  const auto mcf = og::calculate_min_cost_flow(0, 3, g, caps, costs);
  ck(mcf.flow == 5 && mcf.cost == 19, "flow/min-cost range: flow 5, cost 19");
  const auto mcf4 = og::calculate_min_cost_flow(0, 3, g, caps, costs, 4);
  ck(mcf4.flow == 4 && mcf4.cost == 13,
     "flow/min-cost with flow_limit 4: flow 4, cost 13");
  uint32_t ce = 0;
  uintlen_t cev = 0;
  const auto mce = og::calculate_min_cost_flow_events(
      0, 3, g, [&](uintlen_t e) noexcept { return caps[e]; },
      [&](uintlen_t e) noexcept { return costs[e]; }, uintlen_t(-1),
      [&](auto f) noexcept {
        ce += f;
        ++cev;
      });
  ck(mce.flow == 5 && mce.cost == 19 && ce == 5 && cev == 3,
     "flow/min-cost events: 3 augmentations (2,1,2) summing 5, cost 19");
  // degenerates
  const graph_t iso = uxg({{}, {}});
  const std::vector<uint32_t> noc{};
  const auto mf0 = og::calculate_maximum_flow(0, 1, iso, noc);
  const auto ct0 = og::calculate_st_min_cut(0, 1, iso, noc);
  const auto mc0 =
      og::calculate_min_cost_flow(0, 1, iso, noc, std::vector<int32_t>{});
  ck(mf0.flow == 0 && ct0.weight == 0 && ct0.source_side[0] &&
         !ct0.source_side[1] && mc0.flow == 0 && mc0.cost == 0,
     "flow degenerate two isolated nodes: zero flow/cut/cost");
  const graph_t sl = uxg({{0, 1}, {}});
  const auto mfs =
      og::calculate_maximum_flow(0, 1, sl, std::vector<uint32_t>{10, 5});
  ck(mfs.flow == 5 && mfs.edge_flow[0] == 0 && mfs.edge_flow[1] == 5,
     "flow self loop never carries: flow 5, loop edge_flow 0");
}

// ===========================================================================
// matching.hpp -- hopcroft-karp / kuhn / konig / blossoms / dag path cover
// ===========================================================================
inline void matching_tests() {
  const std::vector<uvec> lrows{{0, 1}, {0}, {1, 2}};
  const auto hk = og::calculate_maximum_bipartite_matching(lrows, 3);
  const auto ku = og::calculate_maximum_bipartite_matching_kuhn(lrows, 3);
  bool ok1 = true, ok2 = true;
  for (uintlen_t l = 0; l < 3; ++l) {
    const uintlen_t r = hk.right_of_left[l];
    if (r != none_v && (r >= 3 || hk.left_of_right[r] != l))
      ok1 = false;
    const uintlen_t r2 = ku.right_of_left[l];
    if (r2 != none_v && (r2 >= 3 || ku.left_of_right[r2] != l))
      ok2 = false;
  }
  ck(hk.size == 3 && ku.size == 3 && ok1 && ok2,
     "matching/bipartite HK + kuhn plain faces: size 3 perfect, inverses "
     "consistent");
  uintlen_t ev = 0;
  const auto hke = og::calculate_maximum_bipartite_matching_events(
      3, 3,
      [&](uintlen_t l, uintlen_t k) noexcept -> uintlen_t {
        return lrows[l][k];
      },
      [&](uintlen_t l) noexcept -> uintlen_t {
        return uintlen_t(lrows[l].size());
      },
      [&](uintlen_t, uintlen_t) noexcept { ++ev; });
  ck(hke.size == 3 && ev >= 3,
     "matching/bipartite HK events face: size 3, augment stream fired");
  const std::vector<uvec> lrows2{{0}, {0}, {0, 1}};
  const auto ke = og::calculate_maximum_bipartite_matching_kuhn_events(
      3, 2,
      [&](uintlen_t l, uintlen_t k) noexcept -> uintlen_t {
        return lrows2[l][k];
      },
      [&](uintlen_t l) noexcept -> uintlen_t {
        return uintlen_t(lrows2[l].size());
      },
      [](uintlen_t, uintlen_t) noexcept {});
  ck(ke.size == 2, "matching/bipartite kuhn events face: size 2");
  const auto cover =
      og::calculate_bipartite_minimum_vertex_cover(lrows2, 2, ke);
  bool covered = true;
  uintlen_t csz = 0;
  for (uintlen_t l = 0; l < 3; ++l)
    for (uintlen_t r : lrows2[l])
      if (!cover[l] && !cover[3 + r])
        covered = false;
  for (char c : cover)
    csz += (c != 0);
  ck(cover.size() == 5 && csz == ke.size && covered,
     "matching/konig min vertex cover: |cover|==|matching|==2, every edge "
     "covered");
  // degenerates
  ck(og::calculate_maximum_bipartite_matching(lrows, 0).size == 0,
     "matching/bipartite right_count 0: size 0");
  const auto bl =
      og::calculate_maximum_bipartite_matching(std::vector<uvec>{}, 5);
  ck(bl.size == 0 && bl.right_of_left.empty() && bl.left_of_right.size() == 5,
     "matching/bipartite no left rows: size 0, right side all free");
  const auto bm = og::calculate_maximum_bipartite_matching(
      std::vector<uvec>{uvec{}, uvec{0}}, 1);
  ck(bm.size == 1 && bm.right_of_left[0] == none_v && bm.right_of_left[1] == 0,
     "matching/bipartite empty left row tolerated: size 1");
  // general matching (blossoms) over symmetric rows
  const graph_t pent = uxg({{1, 4}, {0, 2}, {1, 3}, {2, 4}, {3, 0}});
  uintlen_t bev = 0;
  const auto mm = og::calculate_maximum_matching_events(
      pent, [&](uintlen_t, uintlen_t) noexcept { ++bev; });
  bool sym = true;
  for (uintlen_t u = 0; u < 5; ++u) {
    const uintlen_t mu = mm.mate[u];
    if (mu == none_v)
      continue;
    if (mu >= 5 || mm.mate[mu] != u || mu == u)
      sym = false;
  }
  ck(mm.size == 2 && sym && bev == 2,
     "matching/blossoms pentagon events: size 2, symmetric mate table, 2 "
     "re-pair events");
  ck(og::calculate_maximum_matching(uxg({{1, 2}, {0, 2}, {0, 1}})).size == 1,
     "matching/blossoms triangle: size 1");
  ck(og::calculate_maximum_matching(uxg({{1}, {0, 2}, {1, 3}, {2}})).size == 2,
     "matching/blossoms path-4: size 2");
  const auto t2 = og::calculate_maximum_matching(uxg({{1}, {0}}));
  ck(t2.size == 1 && t2.mate[0] == 1 && t2.mate[1] == 0,
     "matching/blossoms two nodes: size 1");
  const auto l1 = og::calculate_maximum_matching(uxg({{}}));
  ck(l1.size == 0 && l1.mate.size() == 1 && l1.mate[0] == none_v,
     "matching/blossoms lone node: size 0");
  const auto ls = og::calculate_maximum_matching(uxg({{0}}));
  ck(ls.size == 0 && ls.mate[0] == none_v,
     "matching/blossoms self-loop-only: self loops never match");
  const auto l0 = og::calculate_maximum_matching(uxg({}));
  ck(l0.size == 0 && l0.mate.empty(), "matching/blossoms empty graph: size 0");
  // minimum path cover of a DAG
  const graph_t dag = uxg({{1, 2}, {3}, {3}, {}});
  const auto pc = og::calculate_minimum_path_cover_dag(dag);
  bool succ_ok = true;
  for (uintlen_t u = 0; u < 4; ++u) {
    const uintlen_t s = pc.succ_of[u];
    if (s == none_v)
      continue;
    bool found = false;
    for (uintlen_t v : dag.get_toes_of(u))
      if (v == s)
        found = true;
    if (!found)
      succ_ok = false;
  }
  uvec flat{};
  for (uintlen_t p = 0; p < pc.paths.node_count(); ++p)
    for (uintlen_t v : pc.paths.get_toes_of(p))
      flat.push_back(v);
  std::sort(flat.begin(), flat.end());
  ck(pc.succ_of.size() == 4 && succ_ok && pc.paths.node_count() == 2 &&
         veq(flat, {0, 1, 2, 3}),
     "matching/min-path-cover DAG: 2 paths, succ arcs valid, nodes covered "
     "exactly once");
  ck(og::calculate_minimum_path_cover_dag(uxg({})).paths.node_count() == 0,
     "matching/min-path-cover empty: 0 paths");
  ck(og::calculate_minimum_path_cover_dag(uxg({{}})).paths.node_count() == 1,
     "matching/min-path-cover lone node: 1 path");
  ck(og::calculate_minimum_path_cover_dag(uxg({{}, {}, {}}))
             .paths.node_count() == 3,
     "matching/min-path-cover 3 isolated nodes: 3 paths");
}

// ===========================================================================
// cut.hpp -- stoer-wagner, directed global cut, max cut, gomory-hu, closure
// ===========================================================================
inline void cut_tests() {
  { // stoer-wagner global undirected min cut (SYMMETRIC rows)
    const graph_t sw = uxg({{1, 2}, {0, 2, 3}, {0, 1, 3}, {1, 2}});
    const std::vector<uint32_t> wsw{3, 3, 3, 3, 4, 3, 3, 4, 4, 4};
    uintlen_t phases = 0;
    const auto r = og::calculate_global_min_cut_undirected_events(
        sw, [&](uintlen_t e) noexcept { return wsw[e]; },
        [&](auto) noexcept { ++phases; });
    ck(r.weight == 6 && r.side.size() == 4 && r.side[0] != r.side[1] &&
           phases == 3,
       "cut/stoer-wagner events: weight 6, side splits node 0, n-1=3 phase "
       "events");
    ck(og::calculate_global_min_cut_undirected(sw, wsw).weight == 6,
       "cut/stoer-wagner range face: 6");
    const graph_t dc = uxg({{1}, {0}, {3}, {2}});
    ck(og::calculate_global_min_cut_undirected(
           dc, std::vector<uint32_t>{2, 2, 5, 5})
               .weight == 0,
       "cut/stoer-wagner disconnected input: global cut 0");
  }
  {
    ck(og::calculate_global_min_cut_undirected(uxg({{1}, {0}}),
                                               std::vector<uint32_t>{7, 7})
               .weight == 7,
       "cut/stoer-wagner two nodes one edge: 7");
    ck(og::calculate_global_min_cut_undirected(uxg({{}}),
                                               std::vector<uint32_t>{})
               .weight == 0,
       "cut/stoer-wagner lone node: 0, no cut exists");
  }
  { // directed global min cut (sweep over 2(n-1) s-t cuts)
    const graph_t dg = uxg({{1}, {2}, {0, 3}, {2}});
    const std::vector<uint32_t> cdg{2, 3, 4, 1, 1};
    uintlen_t cand = 0;
    const auto gd = og::calculate_global_min_cut_directed_events(
        dg, [&](uintlen_t e) noexcept { return cdg[e]; },
        [&](auto) noexcept { ++cand; });
    ck(gd.weight == 1 && gd.side.size() == 4 && gd.side[0] && gd.side[1] &&
           gd.side[2] && !gd.side[3] && cand == 6,
       "cut/directed global events: weight 1, side {0,1,2}, 2(n-1)=6 "
       "candidates");
    ck(og::calculate_global_min_cut_directed(dg, cdg).weight == 1,
       "cut/directed global range face: 1");
    ck(og::calculate_global_min_cut_directed(uxg({{1}, {0}}),
                                             std::vector<uint32_t>{5, 5})
               .weight == 5,
       "cut/directed two-node 2-cycle: 5");
    ck(og::calculate_global_min_cut_directed(uxg({{}}), std::vector<uint32_t>{})
               .weight == 0,
       "cut/directed lone node: 0");
  }
  { // max cut: exact bruteforce + greedy/local-search witness
    const graph_t mc = uxg({{1, 2}, {2}, {}}); // one arc per undirected edge
    const std::vector<int32_t> wmc{3, 4, 5};
    const auto bf = og::calculate_max_cut_bruteforce(mc, wmc);
    uintlen_t flips = 0;
    const auto gr = og::calculate_max_cut_greedy_events(
        mc, [&](uintlen_t e) noexcept { return wmc[e]; },
        [&](uintlen_t) noexcept { ++flips; });
    ck(bf.weight == 9 && bf.side[2] == 1 && gr.weight == 9 &&
           gr.side[0] == gr.side[1] && gr.side[2] != gr.side[0] && flips == 2,
       "cut/max-cut bruteforce+greedy events (1-arc rows): both 9, greedy "
       "converges after 2 flips");
    ck(og::calculate_max_cut_greedy(mc, wmc).weight == 9,
       "cut/max-cut greedy range face: 9");
    const graph_t mcs = uxg({{1, 2}, {0, 2}, {0, 1}}); // symmetric rows
    const std::vector<int32_t> wms{3, 4, 3, 5, 4, 5};
    ck(og::calculate_max_cut_bruteforce(mcs, wms).weight == 18 &&
           og::calculate_max_cut_greedy(mcs, wms).weight == 18,
       "cut/max-cut symmetric rows: both faces double to 18 (directed cut "
       "convention)");
    ck(og::calculate_max_cut_bruteforce(uxg({{}}), std::vector<int32_t>{})
                   .weight == 0 &&
           og::calculate_max_cut_greedy(uxg({{}}), std::vector<int32_t>{})
                   .weight == 0,
       "cut/max-cut lone node: 0 both faces");
    ck(og::calculate_max_cut_bruteforce(uxg({{1}, {}}), std::vector<int32_t>{7})
                   .weight == 7 &&
           og::calculate_max_cut_greedy(uxg({{1}, {}}), std::vector<int32_t>{7})
                   .weight == 7,
       "cut/max-cut two nodes one arc: 7 both faces");
  }
  { // gomory-hu tree (gusfield) over symmetric rows
    const graph_t pg = uxg({{1}, {0, 2}, {1, 3}, {2}});
    const std::vector<uint32_t> wgh{10, 10, 1, 1, 10, 10};
    uintlen_t te = 0;
    const auto gh = og::calculate_gomory_hu_tree_events(
        pg, [&](uintlen_t e) noexcept { return wgh[e]; },
        [&](uintlen_t, uintlen_t, auto) noexcept { ++te; });
    ck(gh.parent.size() == 4 && gh.weight.size() == 4 && te == 3 &&
           og::gomory_hu_query(gh, 0, 1) == 10 &&
           og::gomory_hu_query(gh, 0, 2) == 1 &&
           og::gomory_hu_query(gh, 0, 3) == 1 &&
           og::gomory_hu_query(gh, 1, 2) == 1 &&
           og::gomory_hu_query(gh, 1, 3) == 1 &&
           og::gomory_hu_query(gh, 2, 3) == 10,
       "cut/gomory-hu events: 3 tree edges, all 6 pair queries equal the hand "
       "cuts (10/1/1/1/1/10)");
    const auto gh2 = og::calculate_gomory_hu_tree(uxg({{1}, {0}}),
                                                  std::vector<uint32_t>{7, 7});
    ck(og::gomory_hu_query(gh2, 0, 1) == 7,
       "cut/gomory-hu range face + query: two nodes, 7");
    const auto gh1 =
        og::calculate_gomory_hu_tree(uxg({{}}), std::vector<uint32_t>{});
    ck(gh1.parent.size() == 1, "cut/gomory-hu lone node: single-node tree");
  }
  { // maximum-weight closure (signed node weights)
    const graph_t cl = uxg({{1, 2}, {}, {3}, {}});
    const std::vector<int64_t> clw{5, -2, 3, -1};
    const auto cr = og::calculate_maximum_weight_closure(cl, clw);
    ck(cr.weight == 5 && cr.in_closure.size() == 4 && cr.in_closure[0] &&
           cr.in_closure[1] && cr.in_closure[2] && cr.in_closure[3],
       "cut/closure range face: weight 5, all 4 nodes in the closure");
    const auto cre = og::calculate_maximum_weight_closure_events(
        cl, [&](uintlen_t n) noexcept { return clw[n]; });
    ck(cre.weight == 5, "cut/closure events face: weight 5");
    const auto cr2 = og::calculate_maximum_weight_closure(
        uxg({{1}, {}}), std::vector<int64_t>{5, -8});
    ck(cr2.weight == 0 && !cr2.in_closure[0] && !cr2.in_closure[1],
       "cut/closure: +5 node drags -8, empty closure wins 0");
    const auto cr1 = og::calculate_maximum_weight_closure(
        uxg({{}}), std::vector<int64_t>{7});
    ck(cr1.weight == 7 && cr1.in_closure[0],
       "cut/closure lone +7: weight 7, in");
    const auto cr0 = og::calculate_maximum_weight_closure_events(
        uxg({{}}), [](uintlen_t) noexcept { return -7; });
    ck(cr0.weight == 0 && !cr0.in_closure[0],
       "cut/closure lone -7 (events): weight 0, out");
  }
}

// ===========================================================================
// biconnect.hpp -- bridges / articulation points / bccs / k-cores
// ===========================================================================
inline void biconnect_tests() {
  const graph_t g =
      uxg({{1, 2}, {0, 2}, {0, 1, 3}, {2, 4}, {3}}); // symmetric rows
  uintlen_t art = 0, br = 0;
  const auto r = og::calculate_biconnectivity_events(
      g, [&](uintlen_t) noexcept { ++br; }, [&](uintlen_t) noexcept { ++art; });
  ck(r.bcc_count == 3 && br == 4 && art == 2 && r.is_articulation[2] &&
         r.is_articulation[3] && !r.is_articulation[0] &&
         !r.is_articulation[1] && !r.is_articulation[4],
     "biconnect/events face: 3 bccs, 4 bridge arcs, articulation {2,3}");
  ck(veq(og::calculate_bridges(g), {6, 7, 8, 9}),
     "biconnect/calculate_bridges: both arcs of each bridge, {6,7,8,9}");
  const auto ap = og::calculate_articulation_points(g);
  ck(ap.size() == 5 && !ap[0] && !ap[1] && ap[2] && ap[3] && !ap[4],
     "biconnect/calculate_articulation_points: mask {0,0,1,1,0}");
  const auto all = og::calculate_biconnectivity(g);
  ck(all.bcc_of_edge[0] == all.bcc_of_edge[5] &&
         all.bcc_of_edge[6] == all.bcc_of_edge[7] &&
         all.bcc_of_edge[8] == all.bcc_of_edge[9] &&
         all.bcc_of_edge[0] != all.bcc_of_edge[6] &&
         all.bcc_of_edge[6] != all.bcc_of_edge[8],
     "biconnect/bcc_of_edge: triangle arcs one piece, bridges singleton "
     "pieces, twin arcs agree");
  const auto cores = og::calculate_k_cores(g);
  ck(veq(cores, {2, 2, 2, 1, 1}), "biconnect/k-cores range face: {2,2,2,1,1}");
  bool corev_ok = true;
  uintlen_t corev = 0;
  const auto ce =
      og::calculate_k_cores_events(g, [&](uintlen_t v, uintlen_t k) noexcept {
        if (k != cores[v])
          corev_ok = false;
        ++corev;
      });
  ck(corev == 5 && corev_ok && veq(ce, {2, 2, 2, 1, 1}),
     "biconnect/k-cores events face: 5 settles matching the table");
  // degenerates
  const graph_t two = uxg({{1}, {0}});
  ck(veq(og::calculate_bridges(two), {0, 1}) &&
         !og::calculate_articulation_points(two)[0] &&
         og::calculate_biconnectivity(two).bcc_count == 1,
     "biconnect two-node single edge: both arcs bridges, no articulation, 1 "
     "bcc");
  ck(veq(og::calculate_k_cores(two), {1, 1}),
     "biconnect/k-cores two nodes: both core 1");
  const graph_t lone = uxg({{}});
  ck(og::calculate_bridges(lone).empty() &&
         !og::calculate_articulation_points(lone)[0] &&
         og::calculate_biconnectivity(lone).bcc_count == 0 &&
         veq(og::calculate_k_cores(lone), {0}),
     "biconnect lone node: no bridges, no articulation, 0 bccs, core 0");
  ck(og::calculate_bridges(uxg({})).empty() &&
         og::calculate_k_cores(uxg({})).empty() &&
         og::calculate_biconnectivity(uxg({})).bcc_count == 0,
     "biconnect empty graph: empty answers all faces");
}

// ===========================================================================
// euler.hpp -- directed/undirected circuits and paths
// ===========================================================================
inline void euler_tests() {
  const graph_t c3 = uxg({{1}, {2}, {0}}); // directed 3-cycle
  uintlen_t walked = 0;
  const auto rc = og::calculate_eulerian_circuit_directed_events(
      c3, [&](uintlen_t) noexcept { ++walked; });
  ck(rc.ok && rc.first_node == 0 && veq(rc.edges, {0, 1, 2}) && walked == 3,
     "euler/directed circuit events: ok, tour arcs {0,1,2}, 3 walked events");
  const graph_t p3 = uxg({{1}, {2}, {}}); // directed open path
  uintlen_t wp = 0;
  const auto rp = og::calculate_eulerian_path_directed_events(
      p3, [&](uintlen_t) noexcept { ++wp; });
  ck(rp.ok && rp.first_node == 0 && veq(rp.edges, {0, 1}) && wp == 2,
     "euler/directed path events: ok from node 0, arcs {0,1}");
  ck(veq(og::calculate_eulerian_path_directed(c3).edges, {0, 1, 2}),
     "euler/directed path plain face on balanced graph: degenerates to the "
     "circuit");
  const auto badc = og::calculate_eulerian_circuit_directed(p3);
  ck(!badc.ok && badc.edges.empty(),
     "euler/directed circuit on open path: ok=false, no partial tour");
  const graph_t sep = uxg({{1}, {}, {2}}); // 0->1 piece + self-loop island
  ck(!og::calculate_eulerian_circuit_directed(sep).ok &&
         !og::calculate_eulerian_path_directed(sep).ok,
     "euler/directed self-loop island: two pieces, both faces ok=false");
  // undirected (symmetric rows)
  const graph_t tri = uxg({{1, 2}, {0, 2}, {0, 1}});
  const auto uc = og::calculate_eulerian_circuit_undirected(tri);
  ck(uc.ok && uc.first_node == 0 && veq(uc.edges, {0, 3, 4}),
     "euler/undirected circuit plain face: ok, tour arcs {0,3,4}");
  const graph_t pth = uxg({{1}, {0, 2}, {1}}); // path 0-1-2, two odd nodes
  uintlen_t wu = 0;
  const auto up = og::calculate_eulerian_path_undirected_events(
      pth, [&](uintlen_t) noexcept { ++wu; });
  ck(up.ok && up.first_node == 0 && veq(up.edges, {0, 2}) && wu == 2,
     "euler/undirected path events: ok from odd node 0, arcs {0,2}");
  ck(!og::calculate_eulerian_circuit_undirected(pth).ok,
     "euler/undirected circuit on odd degrees: ok=false");
  const graph_t ttri =
      uxg({{1, 2}, {0, 2}, {0, 1}, {4, 5}, {3, 5}, {3, 4}}); // two triangles
  ck(!og::calculate_eulerian_circuit_undirected(ttri).ok &&
         !og::calculate_eulerian_path_undirected(ttri).ok,
     "euler/undirected two triangles: not one piece, both faces ok=false");
  const auto sl = og::calculate_eulerian_circuit_undirected(uxg({{0, 0}}));
  ck(sl.ok && veq(sl.edges, {0}) && sl.first_node == 0,
     "euler/undirected self-loop-only node: ok, loop walked as one arc id");
  const graph_t lone = uxg({{}});
  ck(og::calculate_eulerian_circuit_directed(lone).ok &&
         og::calculate_eulerian_path_directed(lone).ok &&
         og::calculate_eulerian_circuit_undirected(lone).ok &&
         og::calculate_eulerian_path_undirected(lone).ok,
     "euler lone node: all four faces trivially ok with empty tours");
}

// ===========================================================================
// distances.hpp -- bellman-ford / floyd-warshall / dag sp / eccentricities
// ===========================================================================
inline void distances_tests() {
  const graph_t g = uxg({{1, 2}, {3}, {1}, {}});
  // arcs: e0:0->1(w4) e1:0->2(w5) e2:1->3(w7) e3:2->1(w-3)
  const std::vector<int64_t> w{4, 5, 7, -3};
  uintlen_t settled = 0;
  const auto bf = og::calculate_shortest_path_maybe_negative_events(
      0, g, [&](auto e) noexcept { return w[e.index]; },
      [&](uintlen_t, int64_t) noexcept { ++settled; });
  ck(bf.dist.size() == 4 && bf.dist[0] == 0 && bf.dist[1] == 2 &&
         bf.dist[2] == 5 && bf.dist[3] == 9 && !bf.has_negative_cycle &&
         settled == 4,
     "dist/bellman-ford events: dist {0,2,5,9}, no negative cycle, 4 "
     "settles");
  ck(og::calculate_shortest_path_maybe_negative(0, g, w).dist[3] == 9,
     "dist/bellman-ford range face: d(3)=9");
  const graph_t neg = uxg({{1}, {2}, {1}}); // 1->2->1 negative cycle
  const auto bn = og::calculate_shortest_path_maybe_negative(
      0, neg, std::vector<int64_t>{1, -1, -1});
  ck(bn.has_negative_cycle && bn.dist[0] == 0 &&
         bn.dist[1] == int64_t(0x7fffffffffffffff) &&
         bn.dist[2] == int64_t(0x7fffffffffffffff),
     "dist/bellman-ford negative cycle: poisoned nodes return as the "
     "0x7fff.. sentinel");
  const auto ap = og::calculate_all_pairs_shortest_paths(g, w);
  ck(ap.dist.size() == 16 && !ap.has_negative_cycle && ap.dist[1] == 2 &&
         ap.dist[3] == 9 && ap.dist[4 + 3] == 7 && ap.dist[2 * 4 + 1] == -3 &&
         ap.dist[2 * 4 + 3] == 4 && ap.dist[0] == 0 && ap.dist[4 + 1] == 0,
     "dist/floyd-warshall range: cells {0,1}=2 {0,3}=9 {1,3}=7 {2,1}=-3 "
     "{2,3}=4, diagonal 0");
  uintlen_t apev = 0;
  const auto ape = og::calculate_all_pairs_shortest_paths_events(
      g, [&](auto e) noexcept { return w[e.index]; },
      [&](uintlen_t, int64_t) noexcept { ++apev; });
  ck(ape.dist[1] == 2 && apev == 16,
     "dist/floyd-warshall events: 16 settle events (n*n)");
  const graph_t dg = uxg({{1, 2}, {3}, {3}, {}}); // DAG
  const std::vector<int64_t> wd{2, 6, 1, -2};
  uintlen_t dgev = 0;
  const auto dd = og::calculate_dag_shortest_paths_events(
      0, dg, [&](auto e) noexcept { return wd[e.index]; },
      [&](uintlen_t, int64_t) noexcept { ++dgev; });
  ck(dd.size() == 4 && dd[0] == 0 && dd[1] == 2 && dd[2] == 6 && dd[3] == 3 &&
         dgev == 4,
     "dist/dag-shortest events: {0,2,6,3} (negative arc legal on a DAG), 4 "
     "settles");
  ck(og::calculate_dag_shortest_paths(0, dg, wd)[3] == 3,
     "dist/dag-shortest range face: d(3)=3");
  // degenerates
  const auto dl = og::calculate_shortest_path_maybe_negative(
      0, uxg({{}}), std::vector<int64_t>{});
  ck(dl.dist.size() == 1 && dl.dist[0] == 0 && !dl.has_negative_cycle,
     "dist/bellman-ford lone node: {0}");
  const auto de = og::calculate_shortest_path_maybe_negative(
      0, uxg({}), std::vector<int64_t>{});
  ck(de.dist.empty(), "dist/bellman-ford empty graph: empty dist");
  const auto ddg =
      og::calculate_dag_shortest_paths(0, uxg({{}}), std::vector<int64_t>{});
  ck(ddg.size() == 1 && ddg[0] == 0, "dist/dag-shortest lone node: {0}");
  const auto dfl = og::calculate_all_pairs_shortest_paths(
      uxg({{}, {}}), std::vector<int64_t>{});
  ck(dfl.dist.size() == 4 && dfl.dist[0] == 0 && dfl.dist[3] == 0 &&
         dfl.dist[1] == int64_t(0x7fffffffffffffff),
     "dist/floyd two isolated nodes: diagonal 0, off-diagonal sentinel");
  // eccentricities (unweighted)
  const graph_t p4 = uxg({{1}, {0, 2}, {1, 3}, {2}}); // symmetric path
  const auto ec = og::calculate_eccentricities_unweighted(p4);
  ck(veq(ec.eccentricity, {3, 2, 2, 3}) && ec.diameter == 3 && ec.radius == 2 &&
         veq(ec.center, {1, 2}),
     "dist/eccentricities path-4: ecc {3,2,2,3}, D=3, R=2, center {1,2}");
  uintlen_t ecev = 0;
  const auto ece = og::calculate_eccentricities_unweighted_events(
      p4, [&](uintlen_t, uintlen_t) noexcept { ++ecev; });
  ck(ece.diameter == 3 && ecev == 4,
     "dist/eccentricities events face: D=3, 4 settles");
  const auto ec2 =
      og::calculate_eccentricities_unweighted(uxg({{1}, {0}, {3}, {2}}));
  ck(ec2.eccentricity.size() == 4 && ec2.eccentricity[0] == none_v &&
         ec2.diameter == none_v && ec2.radius == none_v && ec2.center.empty(),
     "dist/eccentricities disconnected: none_v everywhere, no center");
  const auto ec1 = og::calculate_eccentricities_unweighted(uxg({{}}));
  ck(ec1.eccentricity[0] == 0 && ec1.diameter == 0 && ec1.radius == 0 &&
         veq(ec1.center, {0}),
     "dist/eccentricities lone node: 0/0/0, center {0}");
  const auto ec0 = og::calculate_eccentricities_unweighted(uxg({}));
  ck(ec0.eccentricity.empty() && ec0.diameter == none_v,
     "dist/eccentricities empty graph: nothing");
}

// ===========================================================================
// edge.hpp -- edge-state query + edge-readable mask
// ===========================================================================
inline void edge_tests() {
  og::edge_state_t exit_st{};
  exit_st.lo = {0, 0, 0};
  exit_st.hi = {10, 10, 10};
  exit_st.bot = {0, 0, 0};
  og::edge_state_t out{};
  og::calculate_edge_state(out, exit_st, 3, [](og::edge_state_t &st) noexcept {
    st.lo[1] = 5;
    st.hi[1] = 9;
  });
  ck(out.lo.size() == 3 && out.lo[1] == 5 && out.hi[1] == 9 && out.lo[0] == 0 &&
         out.hi[2] == 10 && out.lo[2] == 0,
     "edge/calculate_edge_state fresh copy: refine applied, untouched ids keep "
     "exit state");
  og::calculate_edge_state(
      exit_st, exit_st, 3,
      [](og::edge_state_t &st) noexcept { st.lo[1] = 42; });
  ck(exit_st.lo[1] == 42 && exit_st.lo[0] == 0,
     "edge/calculate_edge_state aliased face: out IS exit_st, refined in "
     "place");
  og::edge_state_t short_st{};
  short_st.lo = {7};
  short_st.hi = {7};
  short_st.bot = {0};
  og::edge_state_t out2{};
  og::calculate_edge_state(out2, short_st, 3,
                           [](og::edge_state_t &) noexcept {});
  ck(out2.lo[0] == 7 && out2.lo[1] == INT64_MIN && out2.lo[2] == INT64_MIN &&
         out2.hi[1] == INT64_MAX,
     "edge/calculate_edge_state padding: short exit rows pad to "
     "INT64_MIN/INT64_MAX");
  og::edge_state_t o0{}, e0{};
  og::calculate_edge_state(o0, e0, 0, [](og::edge_state_t &) noexcept {});
  ck(o0.lo.empty(), "edge/calculate_edge_state nv=0: degenerate, no crash");
  const uvec def{none_v, 2, 7};
  const auto mask = og::calculate_edge_readable(
      3, def, 2, 5, [](uintlen_t v) noexcept { return v != 1; });
  ck(mask.size() == 3 && mask[0] == 1 && mask[1] == 0 && mask[2] == 1,
     "edge/calculate_edge_readable: none-def readable, window def gated by "
     "callback, outside readable");
  const uvec def2{4, 4, 4};
  const auto mask2 = og::calculate_edge_readable(
      3, def2, 2, 5, [](uintlen_t v) noexcept { return v == 0; });
  ck(mask2[0] == 1 && mask2[1] == 0 && mask2[2] == 0,
     "edge/calculate_edge_readable: window-local defs all gated");
  const auto mask3 = og::calculate_edge_readable(
      0, uvec{}, 2, 5, [](uintlen_t) noexcept { return true; });
  ck(mask3.empty(), "edge/calculate_edge_readable nv=0: empty mask");
}

inline void run_all() {
  mst_tests();
  flow_tests();
  matching_tests();
  cut_tests();
  biconnect_tests();
  euler_tests();
  distances_tests();
  edge_tests();
}
} // namespace uxopt

// the one entry point (global scope so the driver can spell it unqualified)
inline int ux_opt_graphs() {
  uxopt::run_all();
  const unsigned passed = uxopt::ux_total - uxopt::ux_failed;
  std::printf("ux_opt_graphs: %u/%u checks passed, %u failed\n", passed,
              uxopt::ux_total, uxopt::ux_failed);
  return int(uxopt::ux_failed);
}

#endif // MJZ_UX_USAGE_OPT_GRAPHS_HPP
