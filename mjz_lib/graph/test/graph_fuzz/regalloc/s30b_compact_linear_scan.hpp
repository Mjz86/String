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

// the s30 round of the graph fuzz campaign .
// part of the split of the graph_fuzz monolith ( session 10 ) ;
// a proper standalone header since the independence round : the
// section carries its own includes ( the shared fuzz harness and
// the std headers it uses ) ; ../graph_fuzz.hpp still pulls every
// section in the monolith order .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_regalloc_s30b_compact_linear_scan_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_regalloc_s30b_compact_linear_scan_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s30b_compact_linear_scan(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  MJZ_MAYBE_UNUSED const uintlen_t n = st.n;
  MJZ_MAYBE_UNUSED const uintlen_t first_entry = st.first_entry;
  MJZ_MAYBE_UNUSED auto &ref = st.ref;
  MJZ_MAYBE_UNUSED auto &rr = st.rr;
  {
    // the regalloc compact linear scan : the assignment is valid
    {
      const uintlen_t rcount = uintlen_t(1 + g_div.mod(rng(), 4, seed));
      const uintlen_t ranges = uintlen_t(1 + g_div.mod(rng(), 8, seed));
      std::vector<std::array<uintlen_t, 3>> live(ranges);
      for (uintlen_t k = 0; k < ranges; ++k) {
        live[k][0] = k; // the source
        const uintlen_t lo = uintlen_t(g_div.mod(rng(), 12, seed));
        const uintlen_t ln = uintlen_t(g_div.mod(rng(), 6, seed));
        live[k][1] = lo;
        live[k][2] = ln;
      }
      std::map<uintlen_t, std::pair<uint8_t, uintlen_t>> assigned{};
      uintlen_t assigned_count = 0;
      auto [used, spilled] = assign_locations_linear_scan_compact<pi_version_v>(
          live, rcount,
          [&](uintlen_t, uintlen_t, uintlen_t source, bool is_reg,
              uintlen_t loc) noexcept {
            assigned[source] = {uint8_t(is_reg ? 1 : 0), loc};
            assigned_count++;
          });
      if (assigned_count != ranges)
        fail("regalloc-compact-count", seed);
      for (uintlen_t i = 0; i < ranges; ++i)
        for (uintlen_t j = i + 1; j < ranges; ++j) {
          const basic_index_range_t<pi_version_v> ri{.i = live[i][1],
                                                     .n = live[i][2]};
          const basic_index_range_t<pi_version_v> rj{.i = live[j][1],
                                                     .n = live[j][2]};
          if (!ri.overlaps(rj) || ri.n == 0 || rj.n == 0)
            continue;
          const auto &ai = assigned[live[i][0]];
          const auto &aj = assigned[live[j][0]];
          if (ai.first == aj.first && ai.second == aj.second)
            fail("regalloc-compact-conflict", seed);
          g_checks++;
        }
      for (uintlen_t k = 0; k < ranges; ++k) {
        const auto &a = assigned[live[k][0]];
        if (a.first && a.second >= rcount)
          fail("regalloc-compact-reg-overflow", seed);
        g_checks++;
      }
      (void)used;
      (void)spilled;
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
inline int run_test_graph_fuzz_regalloc_s30b_compact_linear_scan(int argc,
                                                                 char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s30b_compact_linear_scan",
      [](fn::fuzz_state_t &st) { fn::s30b_compact_linear_scan(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
