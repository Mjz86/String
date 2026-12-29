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

// 36. the degenerate + little things round : the zero count answers ,
// the zero sized loop headers , the unreachable loop preds , the

// the s36 round of the graph fuzz campaign .
// part of the split of the graph_fuzz monolith ( session 10 ) ;
// a proper standalone header since the independence round : the
// section carries its own includes ( the shared fuzz harness and
// the std headers it uses ) ; ../graph_fuzz.hpp still pulls every
// section in the monolith order .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_dom_s36a_zero_count_faces_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_dom_s36a_zero_count_faces_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_state.hpp"
// the author 's 9e57c9d retired the deprecated greedy-coloring
// allocator ( regalloc.hpp is gone ) -- the section now walks the
// two CURRENT callback-driven location faces from color.hpp ( the
// compact sweep + the plain linear scan ) over the same zero-count
// shapes .

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s36a_zero_count_faces(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  MJZ_MAYBE_UNUSED const uintlen_t n = st.n;
  MJZ_MAYBE_UNUSED const uintlen_t first_entry = st.first_entry;
  MJZ_MAYBE_UNUSED auto &ref = st.ref;
  MJZ_MAYBE_UNUSED auto &rr = st.rr;
  std::printf("  [s36]\n");
  {
    // the empty graph faces : dominators , the dataflow engine , the
    // linear scan , the orderings .
    {
      std::vector<uintlen_t> dom_ret{};
      traversal_result_t<pi_version_v> empty{};
      empty.nodes_index = {0};
      empty.nodes_index.clear();
      calculate_dominators_from_entry<pi_version_v>(dom_ret, 0, empty, empty);
      if (!dom_ret.empty())
        fail("dom-zero-nodes", seed);
      // the ONE closure for the dataflow engine : silent on the empty
      // system , the one-shot chain on the live one ( every block
      // moves once then quiets -- the seed arms AND the re queue arms
      // fire in the same instantiation ) .
      {
        uintlen_t runs[3] = {0, 0, 0};
        auto one_shot = [&](uintlen_t b) noexcept {
          return b < 3 && ++runs[b] == 1; // moves exactly once
        };
        opt_ns::run_monotone_block_dataflow<pi_version_v>(empty, empty, false,
                                                          one_shot);
        std::vector<std::vector<uintlen_t>> l_rows(3);
        l_rows[0] = {1};
        l_rows[1] = {2};
        const auto l_succ = make_basic_forest<pi_version_v>(l_rows);
        std::vector<std::vector<uintlen_t>> p_rows(3);
        p_rows[1] = {0};
        p_rows[2] = {1};
        const auto l_pred = make_basic_forest<pi_version_v>(p_rows);
        runs[0] = runs[1] = runs[2] = 0;
        opt_ns::run_monotone_block_dataflow<pi_version_v>(l_succ, l_pred, false,
                                                          one_shot);
        if (!runs[0] || !runs[1] || !runs[2] || runs[0] > 3 || runs[1] > 3 ||
            runs[2] > 3)
          fail("dataflow-live-chain", seed);
        g_checks++;
      }
      // the empty-input callback faces ( the round-8 extension ) :
      // zero ranges mean zero reports -- the callbacks record and the
      // counts must stay zero . the closures are HOISTED : the SAME
      // instantiations also walk live ranges below ( the empty-only
      // faces keep the kernels ' whole bodies dark ) .
      uintlen_t scan_calls = 0, plain_calls = 0;
      auto on_scan = [&](uintlen_t, uintlen_t, uintlen_t, bool,
                         uintlen_t) noexcept { ++scan_calls; };
      auto on_plain = [&](uintlen_t, uintlen_t, uintlen_t, bool,
                          uintlen_t) noexcept { ++plain_calls; };
      auto scan = assign_locations_linear_scan_compact<pi_version_v>(
          std::vector<std::array<uintlen_t, 3>>{}, 2, on_scan);
      if (scan.first || scan.second || scan_calls)
        fail("scan-zero-ranges", seed);
      auto plain = assign_locations_linear_scan<pi_version_v>(
          std::vector<std::array<uintlen_t, 3>>{}, 2, on_plain);
      if (plain.first || plain.second || plain_calls)
        fail("plain-zero-ranges", seed);
      g_checks += 2;
      // the same closures over LIVE overlapping pairs : [ 0 , 4 )
      // and [ 2 , 5 ) interfere -- two colors ; two registers fit
      // both , one register spills exactly one .
      {
        const std::vector<std::array<uintlen_t, 3>> pair_ranges{{0, 0, 4},
                                                                {1, 2, 3}};
        scan_calls = 0;
        const auto scan2 = assign_locations_linear_scan_compact<pi_version_v>(
            pair_ranges, 2, on_scan);
        if (scan_calls != 2 || scan2.first != 2 || scan2.second)
          fail("scan-live-pair-fits", seed);
        scan_calls = 0;
        const auto scan1 = assign_locations_linear_scan_compact<pi_version_v>(
            pair_ranges, 1, on_scan);
        if (scan_calls != 2 || scan1.first != 1 || scan1.second != 1)
          fail("scan-live-pair-spills", seed);
        g_checks++;
        plain_calls = 0;
        const auto plain2 = assign_locations_linear_scan<pi_version_v>(
            pair_ranges, 2, on_plain);
        if (plain_calls != 2 || plain2.first != 2 || plain2.second)
          fail("plain-live-pair-fits", seed);
        plain_calls = 0;
        const auto plain1 = assign_locations_linear_scan<pi_version_v>(
            pair_ranges, 1, on_plain);
        if (plain_calls != 2 || plain1.first != 1 || plain1.second != 1)
          fail("plain-live-pair-spills", seed);
        g_checks++;
      }
      g_checks++;
      auto o =
          optimize_maximum_cardinality_search_ordering<pi_version_v>(empty);
      if (!o.empty())
        fail("mcs-zero-nodes", seed);
      // the isolated + self loop shapes : the complement skips and the
      // empty priority walk ( the MCS edge cases ) .
      {
        std::vector<std::vector<uintlen_t>> iso(4);
        const auto oi =
            optimize_maximum_cardinality_search_ordering<pi_version_v>(
                make_basic_forest<pi_version_v>(iso));
        if (oi.size() != 4)
          fail("mcs-isolated-size", seed);
        iso[2].push_back(2); // the self loop
        const auto os =
            optimize_maximum_cardinality_search_ordering<pi_version_v>(
                make_basic_forest<pi_version_v>(iso));
        if (os.size() != 4)
          fail("mcs-self-loop-size", seed);
        const auto ob = optimize_maximum_bucket_ordering<pi_version_v>(
            make_basic_forest<pi_version_v>(iso),
            std::views::iota(uintlen_t(), uintlen_t(4)),
            [&](uintlen_t v) noexcept { return v % 3; }, 3);
        if (ob.size() != 4)
          fail("bucket-self-loop-size", seed);
      }
      // the bucket closure set : the empty system AND a live chain
      // ride the SAME instantiation ( the empty-only face keeps the
      // whole priority-list walk dark ) .
      {
        auto zero_bucket = [](uintlen_t) noexcept { return uintlen_t(0); };
        auto b = optimize_maximum_bucket_ordering<pi_version_v>(
            empty, std::views::iota(uintlen_t(), uintlen_t()), zero_bucket,
            uintlen_t(4));
        // the zero answer is the padded layout : 1 + bucket_max cells .
        if (b.size() != uintlen_t(1) + 4)
          fail("bucket-zero-nodes", seed);
        std::vector<std::vector<uintlen_t>> b_rows(3);
        b_rows[0] = {1};
        b_rows[1] = {0, 2};
        const auto b_g = make_basic_forest<pi_version_v>(b_rows);
        const auto bl = optimize_maximum_bucket_ordering<pi_version_v>(
            b_g, std::views::iota(uintlen_t(), uintlen_t(3)), zero_bucket,
            uintlen_t(4));
        if (bl.size() != 3)
          fail("bucket-live-size", seed);
        std::vector<char> seen(3, 0);
        for (uintlen_t v : bl) {
          if (v >= 3 || seen[v])
            fail("bucket-live-perm", seed);
          seen[v] = 1;
        }
        g_checks++;
      }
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
inline int run_test_graph_fuzz_dom_s36a_zero_count_faces(int argc,
                                                         char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s36a_zero_count_faces",
      [](fn::fuzz_state_t &st) { fn::s36a_zero_count_faces(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
