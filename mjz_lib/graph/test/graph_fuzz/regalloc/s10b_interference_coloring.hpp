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

// the s10 round of the graph fuzz campaign .
// part of the split of the graph_fuzz monolith ( session 10 ) ;
// a proper standalone header since the independence round : the
// section carries its own includes ( the shared fuzz harness and
// the std headers it uses ) ; ../graph_fuzz.hpp still pulls every
// section in the monolith order .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_regalloc_s10b_interference_coloring_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_regalloc_s10b_interference_coloring_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_state.hpp"
// the author 's 9e57c9d retired the deprecated interference faces (
// regalloc.hpp is gone ) -- the round now walks the current
// build_interference_undirected_graph face from color.hpp .

#include "../fuzz_seat_main.hpp"
#include "s10a_live_range_scan.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s10b_interference_coloring(
    fuzz_state_t &st, const std::vector<std::array<uintlen_t, 3>> &ranges) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  MJZ_MAYBE_UNUSED const uintlen_t n = st.n;
  MJZ_MAYBE_UNUSED const uintlen_t first_entry = st.first_entry;
  MJZ_MAYBE_UNUSED auto &ref = st.ref;
  MJZ_MAYBE_UNUSED auto &rr = st.rr;
  {
    // greedy coloring on the same ranges : the current interference
    // face takes the overlap predicate , the ranges answer it
    auto interference = build_interference_undirected_graph<pi_version_v>(
        uintlen_t(ranges.size()),
        [&ranges](uintlen_t a_, uintlen_t b_) noexcept {
          return basic_index_range_t<pi_version_v>{.i = ranges[a_][1],
                                                   .n = ranges[a_][2]}
              .overlaps(basic_index_range_t<pi_version_v>{.i = ranges[b_][1],
                                                          .n = ranges[b_][2]});
        });
    auto [colors, color_count] = color_graph_greedy<pi_version_v>(interference);
    std::ignore = color_count;
    for (uintlen_t u = 0; u + 1 < ranges.size(); ++u)
      for (uintlen_t v : interference.range()[u])
        if (colors[u] == colors[v])
          fail("greedy-coloring", seed);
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
inline int
run_test_graph_fuzz_regalloc_s10b_interference_coloring(int argc, char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s10b_interference_coloring", [](fn::fuzz_state_t &st) {
        auto ranges = fn::s10a_live_range_scan(
            st); // the producer rerun : the consumer 's context
        fn::s10b_interference_coloring(st, ranges);
      });
}
} // namespace mjz::graph_ns::test_ns

#endif
