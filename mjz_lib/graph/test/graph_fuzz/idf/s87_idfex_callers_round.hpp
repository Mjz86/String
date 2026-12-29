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

// the s87 round of the graph fuzz campaign : the idf caller faces --
// the completion of the author 's idf experiment 's fuzz coverage . the
// s86 round fuzzed the condensed kernel itself ( the answer-set oracle ,
// the has_cycle brute scan , the buffer discipline ) but the two CALLER
// faces of the experiment file ( the blocks-of-phis / the phis-of-block
// condensed face ) rode only the battery 's one pinned shape -- this
// round rides them against the PLAIN family on the live cfg-derived dfs
// + the random forests ( the richer scc structure ) with random write
// rows ( 2 - 3 vars , 1 - 3 in-range defs , the rows compare as sets --
// the discovery order vs the scc-grouped order ) . plus the kernel 's
// returned emission-count oracle : the count equals the callback rides
// on the same live shape . appended , the stream stays put .
// ( the collect dropped the pq ( the faces live in idf.hpp / ssa.hpp
// -- the names are the _scc_condensed ones , the ride is the single-buf
// fifo discipline . )
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_idf_s87_idfex_callers_round_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_idf_s87_idfex_callers_round_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_graph_gen.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s87_idfex_callers_round(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  std::printf("  [s87]\n");
  // ---- the emission-count face : the kernel 's returned count equals
  // the callback rides , the member set stays the plain kernel 's answer
  // ( the s86 oracle , the count now pinned too ) ----
  {
    fuzz_graph_t g = make_fuzz_graph(rng, seed, 2, 12, 3);
    auto idoms =
        calculate_dominators_from_entries<pi_version_v>(g.entries, g.succs_f);
    idoms.resize(g.n);
    const auto df =
        calculate_dominance_frontiers_given_dominators<pi_version_v>(idoms,
                                                                     g.preds_f);
    const auto an =
        calculate_strongly_connected_components_canon_analysis<pi_version_v>(
            df);
    std::vector<uintlen_t> defs{};
    const uintlen_t dcount = uintlen_t(g_div.mod(rng(), g.n + 1, seed));
    for (uintlen_t k = 0; k < dcount; ++k)
      defs.push_back(uintlen_t(g_div.mod(rng(), g.n + 2, seed)));
    if (g_div.mod(rng(), 3, seed) == 0 && !defs.empty())
      defs[0] =
          g_div.mod(rng(), 4, seed) == 0 ? uintlen_t(-1) : uintlen_t(g.n + 3);
    std::vector<uintlen_t> buf0(g.n, 0);
    std::vector<uintlen_t> want{};
    calculate_iterated_dominance_frontiers_given_dominance_frontiers_callbacked<
        pi_version_v>(buf0, df, defs, [&](uintlen_t node, uintlen_t) noexcept {
      want.push_back(node);
    });
    std::ranges::sort(want);
    std::vector<uintlen_t> buf(2 * g.n, 0);
    std::vector<uintlen_t> got{};
    uintlen_t rides{};
    const uintlen_t emissions =
        calculate_iterated_dominance_frontiers_given_dominance_frontiers_callbacked_scc_condensed<
            pi_version_v>(buf, an, defs,
                          [&](uintlen_t scc, uintlen_t) noexcept {
                            ++rides;
                            for (uintlen_t m : an.sccs.range()[scc])
                              got.push_back(m);
                          });
    std::ranges::sort(got);
    if (got != want || emissions != rides)
      fail("s87-emission-count", seed);
    g_checks++;
  }
  // ---- the caller faces : the blocks-of-phis / phis-of-block
  // experiment vs the plain family on the same df + the random write
  // rows ( the rows compare as sets -- the discovery order vs the
  // scc-grouped order ) , the live cfg-derived df and the
  // random-forest df ----
  {
    auto caller_face_ = [&](const traversal_result_t<pi_version_v> &df_,
                            const char *tag) {
      std::vector<std::vector<uintlen_t>> wrows{};
      const uintlen_t vars = 2 + uintlen_t(g_div.mod(rng(), 2, seed));
      for (uintlen_t v = 0; v < vars; ++v) {
        std::vector<uintlen_t> defs{};
        const uintlen_t dcount = 1 + uintlen_t(g_div.mod(rng(), 3, seed));
        for (uintlen_t k = 0; k < dcount; ++k)
          defs.push_back(uintlen_t(g_div.mod(rng(), df_.node_count(), seed)));
        wrows.push_back(std::move(defs));
      }
      const auto wr = make_basic_forest<pi_version_v>(wrows);
      auto set_of_ = [](const auto &row) {
        std::vector<uintlen_t> v(row.begin(), row.end());
        std::ranges::sort(v);
        return v;
      };
      const auto plain_b = calculate_blocks_of_phis<pi_version_v>(
          df_, wr, make_edgeless_view_of<pi_version_v>(wr));
      const auto exp_b = calculate_blocks_of_phis_scc_condensed<pi_version_v>(
          df_, wr, make_edgeless_view_of<pi_version_v>(wr));
      if (plain_b.edge_count() != exp_b.edge_count())
        fail(tag, seed);
      g_checks++;
      for (uintlen_t v = 0; v < vars; ++v)
        if (set_of_(plain_b.range()[v]) != set_of_(exp_b.range()[v]))
          fail(tag, seed);
      g_checks++;
      const auto plain_p = calculate_phis_of_block<pi_version_v>(
          df_, wr, make_edgeless_view_of<pi_version_v>(wr));
      const auto exp_p = calculate_phis_of_block_scc_condensed<pi_version_v>(
          df_, wr, make_edgeless_view_of<pi_version_v>(wr));
      if (plain_p.edge_count() != exp_p.edge_count())
        fail(tag, seed);
      g_checks++;
      for (uintlen_t b = 0, bn = df_.node_count(); b < bn; ++b)
        if (set_of_(plain_p.range()[b]) != set_of_(exp_p.range()[b]))
          fail(tag, seed);
      g_checks++;
    };
    fuzz_graph_t g = make_fuzz_graph(rng, seed, 2, 12, 3);
    auto idoms =
        calculate_dominators_from_entries<pi_version_v>(g.entries, g.succs_f);
    idoms.resize(g.n);
    const auto df =
        calculate_dominance_frontiers_given_dominators<pi_version_v>(idoms,
                                                                     g.preds_f);
    caller_face_(df, "s87-callers-live");
    fuzz_graph_t r = make_fuzz_graph(rng, seed, 2, 12, 4);
    caller_face_(r.succs_f, "s87-callers-forest");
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
inline int run_test_graph_fuzz_idf_s87_idfex_callers_round(int argc,
                                                           char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s87_idfex_callers_round",
      [](fn::fuzz_state_t &st) { fn::s87_idfex_callers_round(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_fuzz_idf_s87_idfex_callers_round_FILE_
