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

// the s86 round of the graph fuzz campaign : the author 's idf experiment
// ( the condensed faces in idf.hpp , once test/idfex.hpp , now the
// _scc_condensed names ) -- the condensed iterated-df face over the
// df-graph 's canon condensation ( the pq walk GONE in the collect -- the
// pq verdict rode : the reads are the fifo 's ) , the scc_has_cycle
// emission bit . the oracle : the plain callbacked kernel 's own answer
// SET on the same df forest and the same def rows ( the sets must match ,
// the emission orders may not ) ; the has_cycle bit against the brute
// intra-arc scan ; the buffer discipline ( ONE buf reused across rows ,
// all-zero after every ride ) ; the junk-def guard ; the degenerate
// shapes ( the empty forest , the lone node , the self loop , the 2-cycle )
// on the same lambdas .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_idf_s86_idfex_round_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_idf_s86_idfex_round_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_graph_gen.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s86_idfex_round(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  std::printf("  [s86]\n");
  // ---- the experiment face : the df forest + the def row in , the
  // answer set + the buffer discipline out ----
  auto idfex_face_ = [&](const traversal_result_t<pi_version_v> &df_,
                         const std::vector<uintlen_t> &defs, const char *tag) {
    const uintlen_t fn = df_.node_count();
    // the oracle : the plain kernel 's own answer ( the discovery order )
    std::vector<uintlen_t> buf0(fn, 0);
    std::vector<uintlen_t> want{};
    calculate_iterated_dominance_frontiers_given_dominance_frontiers_callbacked<
        pi_version_v>(buf0, df_, defs, [&](uintlen_t node, uintlen_t) noexcept {
      want.push_back(node);
    });
    std::ranges::sort(want);
    // the condensation prepass ( the canon analysis the experiment rides )
    const auto an =
        calculate_strongly_connected_components_canon_analysis<pi_version_v>(
            df_);
    // the has_cycle bit : the brute intra-arc scan over the joined edges
    // ( an arc with both ends inside the same component sets its bit )
    {
      std::vector<uint8_t> brute(an.sccs.node_count(), 0);
      for (edge_id_t<pi_version_v> e : df_.joined_edge_range())
        if (an.scc_indices_of_node[e.from] == an.scc_indices_of_node[e.to])
          brute[an.scc_indices_of_node[e.from]] = 1;
      for (uintlen_t k = 0; k < an.sccs.node_count(); ++k)
        if (brute[k] != an.scc_has_cycle[k])
          fail("s86-has-cycle", seed);
      g_checks++;
    }
    // the experiment : ONE buf for TWO rides ( the reuse contract ) --
    // the first half the marks + the packed zero-out record -- the author 's
    // collected idfscc.hpp dropped the heap arena ( the pq verdict rode :
    // the reads are the fifo 's ) , ONE buffer of scc-count words now .
    std::vector<uintlen_t> buf(2 * fn, 0);
    auto ride_ = [&](std::vector<uintlen_t> &got) noexcept {
      got.clear();
      return calculate_iterated_dominance_frontiers_given_dominance_frontiers_callbacked_scc_condensed<
          pi_version_v>(buf, an, defs, [&](uintlen_t scc, uintlen_t) noexcept {
        for (uintlen_t m : an.sccs.range()[scc])
          got.push_back(m);
      });
    };
    std::vector<uintlen_t> got{};
    ride_(got);
    std::ranges::sort(got);
    if (got != want)
      fail(tag, seed);
    g_checks++;
    std::vector<uintlen_t> got2{};
    ride_(got2);
    std::ranges::sort(got2);
    if (got2 != got)
      fail("s86-reuse", seed);
    g_checks++;
    // the zero-out contract covers the MARK half alone ( the marks + the
    // packed record , the first fn words ) -- the heap arena is the
    // UNINIT scratch by its own name ( stale popped entries may stay ,
    // every ride rewrites [ 0 , queue_count ) before heapifying ) .
    for (uintlen_t w : std::span(buf).first(fn))
      if (w != uintlen_t(0))
        fail("s86-zero-out", seed);
    g_checks++;
  };
  // ---- the live usage shape : the cfg-derived df , random def rows
  // with the family 's own junk faces ( -1 / past-the-end ) ----
  {
    fuzz_graph_t g = make_fuzz_graph(rng, seed, 2, 12, 3);
    auto idoms =
        calculate_dominators_from_entries<pi_version_v>(g.entries, g.succs_f);
    idoms.resize(g.n);
    const auto df =
        calculate_dominance_frontiers_given_dominators<pi_version_v>(idoms,
                                                                     g.preds_f);
    for (uintlen_t row = 0; row < 3; ++row) {
      std::vector<uintlen_t> defs{};
      const uintlen_t dcount = uintlen_t(g_div.mod(rng(), g.n + 1, seed));
      for (uintlen_t k = 0; k < dcount; ++k)
        defs.push_back(uintlen_t(g_div.mod(rng(), g.n + 2, seed)));
      if (g_div.mod(rng(), 3, seed) == 0 && !defs.empty())
        defs[0] =
            g_div.mod(rng(), 4, seed) == 0 ? uintlen_t(-1) : uintlen_t(g.n + 3);
      idfex_face_(df, defs, "s86-idfex-live");
    }
  }
  // ---- the random-forest faces : richer scc structure than the
  // cfg-derived dfs ( the has_cycle / entered paths ) ----
  {
    fuzz_graph_t r = make_fuzz_graph(rng, seed, 2, 12, 4);
    std::vector<uintlen_t> defs{0, r.n / 2, r.n - 1};
    idfex_face_(r.succs_f, defs, "s86-idfex-forest");
    idfex_face_(r.succs_f, std::vector<uintlen_t>{uintlen_t(-1)},
                "s86-idfex-junk");
  }
  // ---- the degenerate shapes : the same lambdas , the same
  // instantiation ( the empty forest + the junk defs , the lone node ,
  // the self loop , the 2-cycle ) ----
  {
    idfex_face_(
        make_basic_forest<pi_version_v>(std::vector<std::vector<uintlen_t>>{}),
        {0, uintlen_t(-1)}, "s86-idfex-empty");
    idfex_face_(make_basic_forest<pi_version_v>(
                    std::vector<std::vector<uintlen_t>>{{}}),
                {0}, "s86-idfex-lone");
    idfex_face_(make_basic_forest<pi_version_v>(
                    std::vector<std::vector<uintlen_t>>{{0}}),
                {0}, "s86-idfex-selfloop");
    idfex_face_(make_basic_forest<pi_version_v>(
                    std::vector<std::vector<uintlen_t>>{{1}, {0}}),
                {0, 1}, "s86-idfex-cycle");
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
inline int run_test_graph_fuzz_idf_s86_idfex_round(int argc, char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s86_idfex_round",
      [](fn::fuzz_state_t &st) { fn::s86_idfex_round(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
