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

// the s83 round ( the aaf57dd coverage ask ) : the EVENTS twins --
// every _events face of the combinatorics + walk families the audit
// found unfuzzed ( the plain faces were all fuzzed by their family
// rounds ; the callback twins never ran ) . the oracle is the
// answer-equality differential : the events face must return EXACTLY
// the plain face 's answer , and the event stream must close ( the
// euler walk IS the tour , the flow augmentations sum to the flow ,
// the picked mst weights sum to the total , the kuhn augmentations
// are the matching , the settle stream is the table ) . families :
// euler ( the directed circuit ) , mst ( kruskal / prim / boruvka ) ,
// flow ( max flow / st min cut / min cost ) , matching ( kuhn /
// blossom ) , biconnect ( biconnectivity / k cores ) , cut ( greedy
// max cut / gomory-hu / the closure pair ) , rmas ( the fas + the
// reducible face ) , distances ( bellman-ford / all pairs /
// eccentricities ) . appended , the stream stays put .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_csr_s83_events_twins_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_csr_s83_events_twins_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_graph_gen.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s83_events_twins(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  MJZ_MAYBE_UNUSED const uintlen_t n = st.n;
  MJZ_MAYBE_UNUSED const uintlen_t first_entry = st.first_entry;
  MJZ_MAYBE_UNUSED auto &ref = st.ref;
  MJZ_MAYBE_UNUSED auto &rr = st.rr;
  {
    // a small random digraph
    const uintlen_t nb = 2 + uintlen_t(rng() % 5);
    std::vector<std::vector<uintlen_t>> rows(nb);
    for (uintlen_t b = 0; b < nb; ++b) {
      const uintlen_t k = rng() % 4;
      for (uintlen_t j = 0; j < k; ++j)
        rows[b].push_back(uintlen_t(rng() % nb));
    }
    const auto g = make_basic_forest<pi_version_v>(rows);
    // the undirected twin : the author 's own symmetric-closure kernel
    // ( s45f-fuzzed ) -- the blossom / biconnect / cut families are
    // undirected-input algorithms
    const auto ug =
        make_basic_undirect_forest_from_directed<pi_version_v>(rows);
    std::vector<uint32_t> w(g.edge_count());
    for (auto &x : w)
      x = uint32_t(1 + rng() % 9);
    // the undirected weight contract : ONE weight per endpoint PAIR
    // ( the mirror arcs of an undirected edge agree -- s51 / s49 's
    // own harness discipline ) , a flat nb x nb table
    std::vector<uint32_t> pair_w(size_t(nb) * size_t(nb), 0);
    for (auto &x : pair_w)
      x = uint32_t(1 + rng() % 9);
    auto uwt_pair = [&](uintlen_t a, uintlen_t b) noexcept {
      return pair_w[size_t(a < b ? a : b) * size_t(nb) + size_t(a < b ? b : a)];
    };

    // ---- the euler twin : the walk events ARE the tour ------------
    {
      std::vector<uintlen_t> walk{};
      const auto ev = calculate_eulerian_circuit_directed_events<pi_version_v>(
          g, [&](uintlen_t e) noexcept { walk.push_back(e); });
      const auto pl = calculate_eulerian_circuit_directed<pi_version_v>(g);
      if (ev.ok != pl.ok || ev.first_node != pl.first_node ||
          ev.edges != pl.edges)
        fail("euler-twin", seed);
      if (walk != ev.edges)
        fail("euler-walk-stream", seed);
    }
    // ---- the mst twins : the totals + the picked-weight sum -------
    // ( the undirected input contract -- the ug twin )
    {
      auto uwt0 = [&](edge_id_t<pi_version_v> e) noexcept {
        return uwt_pair(e.from, e.to);
      };
      uint32_t k_sum = 0, p_sum = 0, b_sum = 0;
      const auto ke =
          calculate_minimum_spanning_forest_kruskal_events<pi_version_v>(
              ug, uwt0,
              [&](weighted_edge_id_t<pi_version_v, uint32_t> e) noexcept {
                k_sum += e.weight;
              });
      const auto pe =
          calculate_minimum_spanning_forest_prim_events<pi_version_v>(
              ug, uwt0,
              [&](weighted_edge_id_t<pi_version_v, uint32_t> e) noexcept {
                p_sum += e.weight;
              });
      const auto be =
          calculate_minimum_spanning_forest_boruvka_events<pi_version_v>(
              ug, uwt0,
              [&](weighted_edge_id_t<pi_version_v, uint32_t> e) noexcept {
                b_sum += e.weight;
              });
      const auto kp = calculate_minimum_spanning_forest_kruskal<pi_version_v>(
          ug, std::views::iota(uintlen_t(0), nb) |
                  std::views::transform([&](uintlen_t e) noexcept {
                    return uwt_pair(ug.get_edge_from(e), ug.get_edge_to(e));
                  }));
      if (ke.total != kp.total || pe.total != kp.total || be.total != kp.total)
        fail("mst-twin", seed);
      if (k_sum != ke.total || p_sum != pe.total || b_sum != be.total)
        fail("mst-picked-sum", seed);
    }
    // ---- the flow twins : the augmentation sum IS the flow --------
    {
      const uintlen_t s = 0, t = nb - 1;
      if (s == t)
        return;
      std::vector<uint32_t> caps(g.edge_count());
      for (auto &x : caps)
        x = uint32_t(1 + rng() % 9);
      auto cap = [&](uintlen_t e) noexcept { return caps[e]; };
      uint32_t aug = 0;
      const auto fe = calculate_maximum_flow_events<pi_version_v>(
          s, t, g, cap, [&](uint32_t d) noexcept { aug += d; });
      const auto fp = calculate_maximum_flow<pi_version_v>(s, t, g, caps);
      if (fe.flow != fp.flow)
        fail("flow-twin", seed);
      if (aug != fp.flow)
        fail("flow-aug-sum", seed);
      const auto se = calculate_st_min_cut_events<pi_version_v>(
          s, t, g, cap, [&](uint32_t) noexcept {});
      const auto sp = calculate_st_min_cut<pi_version_v>(s, t, g, caps);
      if (se.weight != sp.weight || se.source_side != sp.source_side)
        fail("stcut-twin", seed);
      std::vector<int64_t> costs(g.edge_count());
      for (auto &x : costs)
        x = int64_t(rng() % 7);
      auto cost = [&](uintlen_t e) noexcept { return costs[e]; };
      const auto ce = calculate_min_cost_flow_events<pi_version_v>(
          s, t, g, cap, cost, uintlen_t(-1), [&](uint32_t) noexcept {});
      const auto cp =
          calculate_min_cost_flow<pi_version_v>(s, t, g, caps, costs);
      if (ce.flow != cp.flow || ce.cost != cp.cost)
        fail("mcf-twin", seed);
    }
    // ---- the matching twins ---------------------------------------
    {
      // the kuhn face : on its own slot tables
      std::vector<std::vector<uintlen_t>> krows(nb);
      for (uintlen_t b = 0; b < nb; ++b) {
        const uintlen_t k = rng() % 3;
        for (uintlen_t j = 0; j < k; ++j)
          krows[b].push_back(uintlen_t(rng() % nb));
      }
      std::vector<std::pair<uintlen_t, uintlen_t>> aug_pairs{};
      const auto ke =
          calculate_maximum_bipartite_matching_kuhn_events<pi_version_v>(
              nb, nb,
              [&](uintlen_t l, uintlen_t slot) noexcept {
                return krows[l][slot];
              },
              [&](uintlen_t l) noexcept { return uintlen_t(krows[l].size()); },
              [&](uintlen_t l, uintlen_t r) noexcept {
                aug_pairs.push_back({l, r});
              });
      const auto kp =
          calculate_maximum_bipartite_matching_kuhn<pi_version_v>(krows, nb);
      if (ke.right_of_left != kp.right_of_left ||
          ke.left_of_right != kp.left_of_right || ke.size != kp.size)
        fail("kuhn-twin", seed);
      for (const auto &lr : aug_pairs) {
        bool found = false;
        for (const auto &r : krows[lr.first])
          if (uintlen_t(r) == lr.second)
            found = true;
        if (!found)
          fail("kuhn-aug-pair", seed);
      }
      // the blossom twin : the events face on the UNDIRECTED twin
      // ( both endpoint rows carry the arc , the input contract ) --
      // the stream re-pairs , so only the pair VALIDITY is checked
      // here ( the answer equality is the twin above )
      {
        const auto &ug0 = ug;
        std::vector<std::pair<uintlen_t, uintlen_t>> aug_pairs2{};
        const auto me = calculate_maximum_matching_events<pi_version_v>(
            ug0, [&](uintlen_t l, uintlen_t r) noexcept {
              aug_pairs2.push_back({l, r});
            });
        const auto mp = calculate_maximum_matching<pi_version_v>(ug0);
        if (me.size != mp.size || me.mate != mp.mate)
          fail("blossom-twin", seed);
        for (const auto &lr : aug_pairs2) {
          bool found = false;
          for (const auto &t : ug0.range()[lr.first])
            if (uintlen_t(t) == lr.second)
              found = true;
          if (!found)
            fail("blossom-aug-pair", seed);
        }
      }
    }
    // ---- the biconnect twins --------------------------------------
    {
      std::vector<uintlen_t> bridges{}, arts{};
      const auto be = calculate_biconnectivity_events<pi_version_v>(
          ug, [&](uintlen_t e) noexcept { bridges.push_back(e); },
          [&](uintlen_t nd) noexcept { arts.push_back(nd); });
      const auto bp = calculate_biconnectivity<pi_version_v>(ug);
      if (be.is_bridge_edge != bp.is_bridge_edge ||
          be.is_articulation != bp.is_articulation)
        fail("biconnect-twin", seed);
      uintlen_t want_bridges = 0, want_arts = 0;
      for (const auto &x : bp.is_bridge_edge)
        want_bridges += x ? 1u : 0u;
      for (const auto &x : bp.is_articulation)
        want_arts += x ? 1u : 0u;
      if (bridges.size() != want_bridges || arts.size() != want_arts)
        fail("biconnect-stream", seed);
      std::vector<uintlen_t> cores(nb, uintlen_t(-1));
      const auto kce = calculate_k_cores_events<pi_version_v>(
          ug, [&](uintlen_t nd, uintlen_t cv) noexcept { cores[nd] = cv; });
      const auto kcp = calculate_k_cores<pi_version_v>(ug);
      if (kce != kcp)
        fail("kcores-twin", seed);
      for (uintlen_t b = 0; b < nb; ++b)
        if (cores[b] != kcp[b])
          fail("kcores-order", seed);
    }
    // ---- the cut twins --------------------------------------------
    {
      auto uwt = [&](uintlen_t e) noexcept {
        return uwt_pair(ug.get_edge_from(e), ug.get_edge_to(e));
      };
      std::vector<uint32_t> uw2(ug.edge_count());
      for (uintlen_t e = 0; e < ug.edge_count(); ++e)
        uw2[e] = uwt_pair(ug.get_edge_from(e), ug.get_edge_to(e));
      // the flip ratchet : every flip strictly raises the cut , so
      // the flip count never exceeds the undirected total weight
      uint32_t total_pairs = 0;
      for (uintlen_t a = 0; a < nb; ++a)
        for (uintlen_t b = a + 1; b < nb; ++b)
          total_pairs += uwt_pair(a, b);
      uintlen_t flips = 0;
      const auto ge = calculate_max_cut_greedy_events<pi_version_v>(
          ug, uwt, [&](uintlen_t) noexcept { ++flips; });
      const auto gp = calculate_max_cut_greedy<pi_version_v>(ug, uw2);
      if (ge.weight != gp.weight || ge.side != gp.side)
        fail("greedy-twin", seed);
      if (flips > total_pairs)
        fail("greedy-flips", seed);
      std::vector<std::pair<uintlen_t, uint32_t>> tree_edges{};
      const auto ghe = calculate_gomory_hu_tree_events<pi_version_v>(
          ug, uwt, [&](uintlen_t v, uintlen_t, uint32_t wgt) noexcept {
            tree_edges.push_back({v, wgt});
          });
      const auto ghp = calculate_gomory_hu_tree<pi_version_v>(ug, uw2);
      if (ghe.parent != ghp.parent || ghe.weight != ghp.weight)
        fail("gomory-hu-twin", seed);
      if (tree_edges.size() + 1 < ghp.parent.size())
        fail("gomory-hu-stream", seed);
      std::vector<int64_t> nw(nb);
      for (auto &x : nw)
        x = int64_t(rng() % 11) - 4;
      const auto cle = calculate_maximum_weight_closure_events<pi_version_v>(
          ug, [&](uintlen_t v) noexcept { return nw[v]; });
      const auto clp = calculate_maximum_weight_closure<pi_version_v>(ug, nw);
      if (cle.weight != clp.weight || cle.in_closure != clp.in_closure)
        fail("closure-twin", seed);
    }
    // ---- the rmas twins -------------------------------------------
    {
      auto wt2 = [&](uintlen_t e) noexcept { return w[e]; };
      std::vector<uintlen_t> removed{};
      const auto fe = calculate_minimum_feedback_arc_set_events<pi_version_v>(
          g, wt2, [&](uintlen_t e) noexcept { removed.push_back(e); });
      const auto fp = calculate_minimum_feedback_arc_set<pi_version_v>(g, w);
      if (fe.removed_arcs != fp.removed_arcs || fe.order != fp.order ||
          fe.total_weight != fp.total_weight)
        fail("fas-twin", seed);
      if (removed != fp.removed_arcs)
        fail("fas-stream", seed);
      // the reducible twin : the family 's own input contract -- a
      // DAG + back edges to dominating ancestors ( always reducible ,
      // the s55 discipline ) , its own weights
      // the reducible construction : the forward DAG ( u -> v > u )
      // , then every back edge u -> h ONLY where the DAG REACHES h ->
      // ... -> u ( the ancestor rule : every cycle is a forward chain
      // + one back edge , single entry at h -- always reducible )
      std::vector<std::vector<uintlen_t>> rrows(nb);
      std::vector<std::vector<char>> reach(nb, std::vector<char>(nb, 0));
      for (uintlen_t u = 0; u + 1 < nb; ++u) {
        // the spine : root reaches every node ( the kernel 's own input
        // contract -- the 543a209 debug lanes caught the draw violating
        // it when the 50% skips starve node 0 )
        rrows[u].push_back(u + 1);
        reach[u][u + 1] = 1;
        if (rng() % 2) {
          const uintlen_t v = u + 1 + uintlen_t(rng() % (nb - u - 1));
          rrows[u].push_back(v);
          reach[u][v] = 1;
        }
      }
      for (uintlen_t k = 0; k < nb; ++k)
        for (uintlen_t a = 0; a < nb; ++a)
          if (reach[a][k])
            for (uintlen_t b = 0; b < nb; ++b)
              if (reach[k][b])
                reach[a][b] = 1;
      // the back edge targets a DOMINATOR of u ( the true back-edge
      // rule ) -- brute : h dominates u iff h on EVERY 0 -> u path ,
      // checked by the h-avoiding BFS ( nb is tiny )
      auto dominates = [&](uintlen_t h, uintlen_t u) noexcept {
        if (h == u || !reach[0][u])
          return h == u;
        std::vector<char> seen(nb, 0);
        std::vector<uintlen_t> work{0};
        seen[0] = 1;
        while (!work.empty()) {
          const uintlen_t x = work.back();
          work.pop_back();
          for (const auto &t : rrows[x])
            if (uintlen_t(t) < nb && uintlen_t(t) != h && !seen[uintlen_t(t)]) {
              seen[uintlen_t(t)] = 1;
              work.push_back(uintlen_t(t));
            }
        }
        return !seen[u];
      };
      for (uintlen_t u = 1; u < nb; ++u) {
        std::vector<uintlen_t> cands{};
        for (uintlen_t h = 0; h < u; ++h)
          if (dominates(h, u))
            cands.push_back(h);
        if (!cands.empty() && rng() % 2)
          rrows[u].push_back(cands[rng() % cands.size()]); // the back edge
      }
      const auto rg = make_basic_forest<pi_version_v>(rrows);
      std::vector<uint32_t> rw(rg.edge_count());
      for (auto &x : rw)
        x = uint32_t(1 + rng() % 9);
      std::vector<uintlen_t> removed2{};
      const auto re =
          calculate_minimum_feedback_arc_set_reducible_events<pi_version_v>(
              0, rg, [&](uintlen_t e) noexcept { return rw[e]; },
              [&](uintlen_t e) noexcept { removed2.push_back(e); });
      const auto rp =
          calculate_minimum_feedback_arc_set_reducible<pi_version_v>(0, rg, rw);
      if (re.removed_arcs != rp.removed_arcs || re.order != rp.order ||
          re.total_weight != rp.total_weight)
        fail("fasr-twin", seed);
      if (removed2 != rp.removed_arcs)
        fail("fasr-stream", seed);
    }
    // ---- the distances twins --------------------------------------
    {
      std::vector<int64_t> dw(g.edge_count());
      for (auto &x : dw)
        x = int64_t(rng() % 13) - 2;
      auto dwt = [&](edge_id_t<pi_version_v> e) noexcept {
        return dw[e.index];
      };
      {
        std::vector<std::pair<uintlen_t, int64_t>> settles{};
        const auto be =
            calculate_shortest_path_maybe_negative_events<pi_version_v>(
                0, g, dwt, [&](uintlen_t v, int64_t d) noexcept {
                  settles.push_back({v, d});
                });
        const auto bp =
            calculate_shortest_path_maybe_negative<pi_version_v>(0, g, dw);
        if (be.dist != bp.dist ||
            be.has_negative_cycle != bp.has_negative_cycle)
          fail("bf-twin", seed);
        if (settles.size() > nb)
          fail("bf-settle-count", seed);
      }
      {
        const auto ae = calculate_all_pairs_shortest_paths_events<pi_version_v>(
            g, dwt, [](uintlen_t, int64_t) noexcept {});
        const auto ap = calculate_all_pairs_shortest_paths<pi_version_v>(g, dw);
        if (ae.dist != ap.dist ||
            ae.has_negative_cycle != ap.has_negative_cycle)
          fail("apsp-twin", seed);
      }
      {
        std::vector<uintlen_t> ecc{};
        const auto ee =
            calculate_eccentricities_unweighted_events<pi_version_v>(
                g,
                [&](uintlen_t, uintlen_t ev) noexcept { ecc.push_back(ev); });
        const auto ep = calculate_eccentricities_unweighted<pi_version_v>(g);
        if (ee.eccentricity != ep.eccentricity)
          fail("ecc-twin", seed);
        if (ecc.size() > nb)
          fail("ecc-settle-count", seed);
      }
    }
    g_checks++;
  }
}

} // namespace fuzz_ns
} // namespace graph_fuzz_detail_ns
} // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : a TU per fuzz
// file , every main = int run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv)
// with _ being / . the cmake wrapper ( the generated tus/<slug>.cpp )
// calls this face ; the driver rides fuzz_seat_main.hpp . the
// monolith graph_fuzz.hpp keeps the byte-identical campaign .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_fuzz_csr_s83_events_twins(int argc, char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s83_events_twins",
      [](fn::fuzz_state_t &st) { fn::s83_events_twins(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
