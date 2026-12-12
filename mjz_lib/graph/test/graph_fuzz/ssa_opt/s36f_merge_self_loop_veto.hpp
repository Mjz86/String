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

// the s36 round of the graph fuzz campaign .
// part of the split of the graph_fuzz monolith ( session 10 ) ;
// a proper standalone header since the independence round : the
// section carries its own includes ( the shared fuzz harness and
// the std headers it uses ) ; ../graph_fuzz.hpp still pulls every
// section in the monolith order .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_ssa_opt_s36f_merge_self_loop_veto_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_ssa_opt_s36f_merge_self_loop_veto_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_state.hpp"
#include <cstdint>
#include <vector>

namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s36f_merge_self_loop_veto(fuzz_state_t &st) {
  [[maybe_unused]] auto &rng = st.rng;
  [[maybe_unused]] const uint64_t seed = st.seed;
  [[maybe_unused]] auto &c = st.c;
  [[maybe_unused]] auto &f = st.c.func;
  [[maybe_unused]] const uintlen_t n = st.n;
  [[maybe_unused]] const uintlen_t first_entry = st.first_entry;
  [[maybe_unused]] auto &ref = st.ref;
  [[maybe_unused]] auto &rr = st.rr;
  {
    // the merge self loop + the merge veto .
    {
      { // node 1 ( not the entry ) has exactly one pred : itself ( the
        // self loop ) — the walk ' s parent == child skip fires , no
        // merge happens .
        treversal_result_t<pi_version_v> m{};
        m.nodes_index = {0, 0}; // node 0 empty , node 1 ' s row [ 0 , 1 )
        m.edges = {1};
        uintlen_t merge_count = 0;
        std::vector<uintlen_t> map_of(2, uintlen_t(-1));
        auto merged = merge_straight_line_blocks<pi_version_v>(
            m, std::vector<uintlen_t>{0},
            [](uintlen_t, uintlen_t) noexcept { return true; },
            [&](uintlen_t, uintlen_t) noexcept { merge_count++; },
            [&](uintlen_t b, uintlen_t nb) noexcept { map_of[b] = nb; });
        if (merge_count || merged.node_count() != 2)
          fail("merge-self-loop", seed);
        // the block map : every block reported exactly once , entries
        // stay themselves , no merge ever moves a block forward
        for (uintlen_t b = 0; b < 2; ++b) {
          if (map_of[b] != b)
            fail("merge-self-loop-map", seed);
        }
        g_checks++;
      }
      {
        treversal_result_t<pi_version_v> m{};
        m.nodes_index = {0, 1, 2};
        m.edges = {1, 2};
        uintlen_t merge_count = 0;
        std::vector<uintlen_t> map_of(3, uintlen_t(-1));
        auto merged = merge_straight_line_blocks<pi_version_v>(
            m, std::vector<uintlen_t>{0},
            [](uintlen_t, uintlen_t) noexcept { return false; },
            [&](uintlen_t, uintlen_t) noexcept { merge_count++; },
            [&](uintlen_t b, uintlen_t nb) noexcept { map_of[b] = nb; });
        if (merge_count || merged.node_count() != 3)
          fail("merge-veto", seed);
        // the veto leaves the identity map
        for (uintlen_t b = 0; b < 3; ++b)
          if (map_of[b] != b)
            fail("merge-veto-map", seed);
        g_checks++;
      }
    }
  }
}

} // namespace fuzz_ns
} // namespace graph_fuzz_detail_ns
} // namespace mjz::graph_ns::test_ns

#endif
