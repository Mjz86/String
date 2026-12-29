/*MIT License

Copyright (c) 2026 Mjz86

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software") to deal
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

// the s88 round of the graph fuzz campaign : THE SIMPLE ANALYSIS
// PIPELINE ( graph/test/analysis_pipeline.hpp , the one-call analysis
// bundle ) -- the condensed chain the consumer tree rides . the round
// pins it three ways on the live random graphs : the DELEGATION
// IDENTITY ( every bundle member equals its own direct kernel call --
// the chain stated once must not drift from the calls it composes ) ,
// the INDEPENDENT REFERENCE ( the iterated idom oracle over the
// virtual root , its dominates ( ) the containment oracle ) , and the
// definition oracles ( the frontier definition over the idom chain ,
// the natural-loop flood ) . the degenerate shapes ( the empty graph
// , the single node , the self-loop singleton , the edgeless triple )
// ride the SAME faces -- the empty-dead instantiation discipline .
// appended , the stream stays put .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_pipeline_s88_analysis_pipeline_round_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_pipeline_s88_analysis_pipeline_round_FILE_

#include "../../analysis_pipeline.hpp"
#include "../fuzz_common.hpp"
#include "../fuzz_graph_gen.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s88_analysis_pipeline_round(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  std::printf("  [s88]\n");
  // the CSR pair equality ( the forest carries no operator== -- the
  // member rows compare as vectors ) .
  auto forest_eq_ = [](const auto &a, const auto &b) {
    return a.node_count() == b.node_count() &&
           a.edge_count() == b.edge_count() && a.nodes_index == b.nodes_index &&
           a.edges == b.edges;
  };
  // the idom-chain dominance ( the -1 walk mirrors the reference 's
  // own : the unreachable own nothing beyond themselves ) .
  auto chain_dominates_ = [](const std::vector<uintlen_t> &idoms, uintlen_t a,
                             uintlen_t b) noexcept {
    uintlen_t walk = b;
    for (uintlen_t step = 0;; step++) {
      if (walk == uintlen_t(-1))
        return false;
      if (walk == a)
        return true;
      const uintlen_t next = idoms[walk];
      if (next == walk)
        return false;
      walk = next;
      if (step > idoms.size())
        return false;
    }
  };
  // the frontier definition brute : v in DF ( d ) iff d dominates
  // some pred of v while d does not STRICTLY dominate v .
  auto frontiers_def_ = [&](const std::vector<std::vector<uintlen_t>> &rows,
                            const std::vector<uintlen_t> &idoms) {
    const uintlen_t n = uintlen_t(rows.size());
    std::vector<std::set<uintlen_t>> df(n);
    for (uintlen_t d = 0; d < n; ++d)
      for (uintlen_t v = 0; v < n; ++v) {
        bool dom_pred = false;
        for (uintlen_t u = 0; u < n && !dom_pred; ++u)
          for (uintlen_t y : rows[u])
            if (y == v && chain_dominates_(idoms, d, u)) {
              dom_pred = true;
              break;
            }
        const bool strict_v = d != v && chain_dominates_(idoms, d, v);
        if (dom_pred && !strict_v)
          df[d].insert(v);
      }
    return df;
  };
  // the natural-loop flood brute : per back edge u -> h ( h
  // dominating u ) the members = everything reaching u without
  // passing h , h pre-seeded ( the SET is the contract ) .
  auto loops_def_ = [&](const std::vector<std::vector<uintlen_t>> &rows,
                        const std::vector<uintlen_t> &idoms) {
    const uintlen_t n = uintlen_t(rows.size());
    std::vector<std::vector<uintlen_t>> preds(n);
    for (uintlen_t u = 0; u < n; ++u)
      for (uintlen_t v : rows[u])
        if (v < n)
          preds[v].push_back(u);
    std::map<uintlen_t, std::set<uintlen_t>> loops{};
    for (uintlen_t u = 0; u < n; ++u)
      for (uintlen_t h : rows[u]) {
        if (h >= n || !chain_dominates_(idoms, h, u))
          continue;
        // the textbook seed : h first , u only when it is not h ( a
        // self-loop 's loop is the header alone -- re-seeding u would
        // flood the header 's OUTSIDE preds in , the s88 catch ) .
        std::set<uintlen_t> members{h};
        std::vector<uintlen_t> stack{};
        if (u != h && members.insert(u).second)
          stack.push_back(u);
        while (!stack.empty()) {
          const uintlen_t x = stack.back();
          stack.pop_back();
          // THE KERNEL 'S OWN CONTRACT : the flood walks only preds the
          // header DOMINATES ( the interval filter inside the kernel )
          // -- the pure textbook definition would admit an unreachable
          // outside pred hanging into the loop region ( the s88 catch :
          // the kernel 's row stays the dominated world ) .
          for (uintlen_t p : preds[x])
            if (chain_dominates_(idoms, h, p) && members.insert(p).second)
              stack.push_back(p);
        }
        auto &row = loops[h];
        row.insert(members.begin(), members.end());
      }
    return loops;
  };
  // ---- the live shape : the random graph , the single-entry
  // pipeline vs the direct chain + the entries twin + the oracles ----
  {
    fuzz_graph_t g = make_fuzz_graph(rng, seed, 2, 12, 3);
    const auto P = run_analysis_pipeline_from_entry<pi_version_v>(g.succs_f, 0);
    // the delegation identity : every member == its own direct call .
    {
      auto preds = g.succs_f.make_inv(g.n);
      if (!forest_eq_(P.preds_of_node, preds) ||
          P.idoms_of_node != calculate_dominators_from_entry<pi_version_v>(
                                 0, g.succs_f, preds) ||
          !forest_eq_(P.dominator_forest,
                      make_dominator_forest_given_dominators<pi_version_v>(
                          P.idoms_of_node)))
        fail("s88-delegation", seed);
      g_checks++;
      auto iv = calculate_dominance_intervals_given_dominators_and_forest<
          pi_version_v>(P.dominator_forest, P.idoms_of_node);
      if (P.dominance_interval_begin != iv.first ||
          P.dominance_interval_end != iv.second ||
          !forest_eq_(
              P.natural_loops,
              calculate_natural_loops_with_header_given_dominance_intervals<
                  pi_version_v>(P.dominance_interval_begin,
                                P.dominance_interval_end, preds, true)))
        fail("s88-delegation", seed);
      g_checks++;
      std::vector<uintlen_t> inner(g.n, uintlen_t(-1)), outer(g.n, 0),
          nest(g.n, 0);
      calculate_nesting_of_natural_loop_headers<pi_version_v>(
          P.natural_loops, inner, outer, nest);
      if (P.inner_most_loop_of_node != inner ||
          P.outer_most_loop_of_loop != outer || P.nest_of_loop != nest ||
          !forest_eq_(
              P.dominance_frontiers,
              calculate_dominance_frontiers_given_dominators<pi_version_v>(
                  P.idoms_of_node, preds)))
        fail("s88-delegation", seed);
      g_checks++;
    }
    // the entries twin : the single-entry graph answers identically
    // through both faces ( idoms / preds / frontiers / loops / ranks ) .
    {
      const auto M = run_analysis_pipeline_from_entries<pi_version_v>(
          g.succs_f, g.entries);
      const bool single = g.entries.size() == 1 && g.entries[0] == 0;
      if (single &&
          (M.idoms_of_node != P.idoms_of_node ||
           !forest_eq_(M.preds_of_node, P.preds_of_node) ||
           !forest_eq_(M.dominance_frontiers, P.dominance_frontiers) ||
           !forest_eq_(M.natural_loops, P.natural_loops) ||
           M.inner_most_loop_of_node != P.inner_most_loop_of_node ||
           M.dominance_interval_begin != P.dominance_interval_begin))
        fail("s88-entries-twin", seed);
      g_checks++;
    }
    // the independent reference ( the iterated idom over the virtual
    // root , its dominates ( ) ) : the multi-entry face vs the oracle ,
    // the interval containment == the chain dominance on the SAME face .
    {
      const auto M = run_analysis_pipeline_from_entries<pi_version_v>(
          g.succs_f, g.entries);
      ref_dominators_t ref(g.succs, g.entries);
      for (uintlen_t b = 0; b < g.n; ++b) {
        const uintlen_t want = ref.idom[b] == g.n ? b : ref.idom[b];
        if (M.idoms_of_node[b] != want)
          fail("s88-ref-idom", seed);
      }
      g_checks++;
      for (uintlen_t d = 0; d < g.n; ++d)
        for (uintlen_t s = 0; s < g.n; ++s) {
          const bool interval =
              M.dominance_interval_begin[d] != 0 &&
              M.dominance_interval_begin[s] != 0 &&
              M.dominance_interval_begin[d] <= M.dominance_interval_begin[s] &&
              M.dominance_interval_end[d] >= M.dominance_interval_end[s];
          if (interval != ref.dominates(d, s))
            fail("s88-interval-vs-ref", seed);
        }
      g_checks++;
      // the definition oracles : the frontiers + the loops on the
      // multi-entry face 's own idoms .
      const auto df = frontiers_def_(g.succs, M.idoms_of_node);
      for (uintlen_t d = 0; d < g.n; ++d) {
        std::set<uintlen_t> row{M.dominance_frontiers.range()[d].begin(),
                                M.dominance_frontiers.range()[d].end()};
        if (row != df[d])
          fail("s88-frontier-def", seed);
      }
      g_checks++;
      const auto loops = loops_def_(g.succs, M.idoms_of_node);
      uintlen_t nonempty{};
      for (uintlen_t h = 0; h < g.n; ++h)
        nonempty += uintlen_t(M.natural_loops.range()[h].size() != 0);
      if (nonempty != uintlen_t(loops.size()))
        fail("s88-loop-count", seed);
      g_checks++;
      for (const auto &[header, members] : loops) {
        std::set<uintlen_t> row{M.natural_loops.range()[header].begin(),
                                M.natural_loops.range()[header].end()};
        if (row != members)
          fail("s88-loop-def", seed);
      }
      g_checks++;
    }
  }
  // ---- the degenerate shapes : the same faces fed the empty , the
  // singleton , the self-loop , the edgeless -- the empty-dead
  // instantiation discipline ( one closure set , live + degenerate ) .
  {
    const std::vector<std::vector<uintlen_t>> shapes[] = {
        {},           // the empty graph
        {{}},         // the single node , edgeless
        {{0}},        // the self-loop singleton
        {{}, {}, {}}, // the edgeless triple
    };
    for (const auto &shape : shapes) {
      const auto succs = make_basic_forest<pi_version_v>(shape);
      const auto S = run_analysis_pipeline_from_entry<pi_version_v>(succs, 0);
      const auto E = run_analysis_pipeline_from_entries<pi_version_v>(
          succs, std::vector<uintlen_t>{0});
      if (S.node_count != shape.size() || S.idoms_of_node != E.idoms_of_node ||
          !forest_eq_(S.preds_of_node, E.preds_of_node) ||
          !forest_eq_(S.dominance_frontiers, E.dominance_frontiers))
        fail("s88-degenerate", seed);
      g_checks++;
    }
    // the self-loop singleton 's loop row : the header only .
    {
      const std::vector<std::vector<uintlen_t>> selfloop{{0}};
      const auto L = run_analysis_pipeline_from_entry<pi_version_v>(
          make_basic_forest<pi_version_v>(selfloop), 0);
      std::set<uintlen_t> row{L.natural_loops.range()[0].begin(),
                              L.natural_loops.range()[0].end()};
      if (row != std::set<uintlen_t>{0} || L.inner_most_loop_of_node[0] != 0)
        fail("s88-selfloop", seed);
      g_checks++;
    }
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
inline int
run_test_graph_fuzz_pipeline_s88_analysis_pipeline_round(int argc,
                                                         char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s88_analysis_pipeline_round",
      [](fn::fuzz_state_t &st) { fn::s88_analysis_pipeline_round(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_fuzz_pipeline_s88_analysis_pipeline_round_FILE_
