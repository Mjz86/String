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

// the s38 round of the graph fuzz campaign .
// part of the split of the graph_fuzz monolith ( session 10 ) ;
// a proper standalone header since the independence round : the
// section carries its own includes ( the shared fuzz harness and
// the std headers it uses ) ; ../graph_fuzz.hpp still pulls every
// section in the monolith order .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_reach_s38_reach_hard_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_reach_s38_reach_hard_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s38_reach_hard(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  MJZ_MAYBE_UNUSED const uintlen_t n = st.n;
  MJZ_MAYBE_UNUSED const uintlen_t first_entry = st.first_entry;
  MJZ_MAYBE_UNUSED auto &ref = st.ref;
  MJZ_MAYBE_UNUSED auto &rr = st.rr;
  std::printf("  [s38]\n");
  {
    // 38. the reach hard round : bigger sparser graphs over the
    //     reachability checker — all pairs can_reach against the brute
    //     transitive closure ( the deep may_reach chains fire on the
    //     larger condensations ) .
    {
      const uintlen_t nc = uintlen_t(12 + g_div.mod(rng(), 13, seed));
      std::vector<std::vector<uintlen_t>> succs(nc);
      const uintlen_t out_max = uintlen_t(1 + g_div.mod(rng(), 3, seed));
      for (uintlen_t from = 0; from < nc; ++from) {
        const uintlen_t out = uintlen_t(g_div.mod(rng(), out_max + 1, seed));
        for (uintlen_t i = 0; i < out; ++i)
          succs[from].push_back(uintlen_t(g_div.mod(rng(), nc, seed)));
      }
      std::vector<std::vector<uint8_t>> reach(nc, std::vector<uint8_t>(nc, 0));
      for (uintlen_t s = 0; s < nc; ++s) {
        reach[s][s] = 1;
        std::vector<uintlen_t> stack{s};
        while (!stack.empty()) {
          const uintlen_t u = stack.back();
          stack.pop_back();
          for (uintlen_t v : succs[u])
            if (!reach[s][v]) {
              reach[s][v] = 1;
              stack.push_back(v);
            }
        }
      }
      reachability_checker_t<pi_version_v> checker(succs);
      for (uintlen_t u = 0; u < nc; ++u)
        for (uintlen_t v = 0; v < nc; ++v)
          if (checker.can_reach(u, v) != bool(reach[u][v]))
            fail("reach-hard-can-reach", seed);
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
inline int run_test_graph_fuzz_reach_s38_reach_hard(int argc, char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s38_reach_hard",
      [](fn::fuzz_state_t &st) { fn::s38_reach_hard(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
