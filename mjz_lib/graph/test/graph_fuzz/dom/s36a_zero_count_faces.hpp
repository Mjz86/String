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
#include <cstdint>
#include <cstdio>
#include <ranges>
#include <vector>

namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s36a_zero_count_faces(fuzz_state_t &st) {
  [[maybe_unused]] auto &rng = st.rng;
  [[maybe_unused]] const uint64_t seed = st.seed;
  [[maybe_unused]] auto &c = st.c;
  [[maybe_unused]] auto &f = st.c.func;
  [[maybe_unused]] const uintlen_t n = st.n;
  [[maybe_unused]] const uintlen_t first_entry = st.first_entry;
  [[maybe_unused]] auto &ref = st.ref;
  [[maybe_unused]] auto &rr = st.rr;
  std::printf("  [s36]\n");
  {
    // the empty graph faces : dominators , the dataflow engine , the
    // linear scan , the orderings .
    {
      std::vector<uintlen_t> dom_ret{};
      treversal_result_t<pi_version_v> empty{};
      empty.nodes_index = {0};
      empty.nodes_index.clear();
      calculate_dominators_from_entry<pi_version_v>(dom_ret, 0, empty, empty);
      if (!dom_ret.empty())
        fail("dom-zero-nodes", seed);
      run_monotone_block_dataflow<pi_version_v>(
          empty, empty, false, [](uintlen_t) noexcept { return false; });
      // the empty-input callback faces ( the round-8 extension ) :
      // zero ranges mean zero reports -- the callbacks record and the
      // counts must stay zero .
      uintlen_t scan_calls = 0, greedy_calls = 0;
      auto scan = assign_locations_linear_scan_compact<pi_version_v>(
          std::vector<std::array<uintlen_t, 3>>{}, 2,
          [&](uintlen_t, uintlen_t, uintlen_t, bool, uintlen_t) noexcept {
            ++scan_calls;
          });
      if (scan.first || scan.second || scan_calls)
        fail("scan-zero-ranges", seed);
      auto greedy = assign_locations_greedy_coloring<pi_version_v>(
          std::vector<std::array<uintlen_t, 3>>{}, 2,
          [&](uintlen_t, uintlen_t, uintlen_t, bool, uintlen_t) noexcept {
            ++greedy_calls;
          });
      if (greedy.first || greedy.second || greedy_calls)
        fail("greedy-zero-ranges", seed);
      g_checks += 2;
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
      auto b = optimize_maximum_bucket_ordering<pi_version_v>(
          empty, std::views::iota(uintlen_t(), uintlen_t()),
          [](uintlen_t) noexcept { return uintlen_t(0); }, 4);
      // the zero answer is the padded layout : 1 + bucket_max cells .
      if (b.size() != uintlen_t(1) + 4)
        fail("bucket-zero-nodes", seed);
      g_checks++;
    }
  }
}

} // namespace fuzz_ns
} // namespace graph_fuzz_detail_ns
} // namespace mjz::graph_ns::test_ns

#endif
