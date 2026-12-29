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

// the s46 round of the graph fuzz campaign .
// part of the split of the graph_fuzz monolith ( session 10 ) ;
// a proper standalone header since the independence round : the
// section carries its own includes ( the shared fuzz harness and
// the std headers it uses ) ; ../graph_fuzz.hpp still pulls every
// section in the monolith order .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_cd_s46d_post_dominance_frontiers_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_cd_s46d_post_dominance_frontiers_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_graph_gen.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s46d_post_dominance_frontiers(fuzz_state_t &st,
                                          const fuzz_graph_t &g) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  MJZ_MAYBE_UNUSED const uintlen_t n = st.n;
  MJZ_MAYBE_UNUSED const uintlen_t first_entry = st.first_entry;
  MJZ_MAYBE_UNUSED auto &ref = st.ref;
  MJZ_MAYBE_UNUSED auto &rr = st.rr;
  {
    {
      // the post dominance frontiers : DF over the pdom tree with the
      // successors as the " preds " — row x = { y : x pdom-reaches a
      // successor of y below pdom ( y ) }
      const uintlen_t pe = uintlen_t(g_div.mod(rng(), g.n, seed));
      auto pdoms = calculate_post_dominators_from_exit<pi_version_v>(
          pe, g.succs_f, g.preds_f);
      const auto pdf = calculate_post_dominance_frontiers_given_post_dominators<
          pi_version_v>(pdoms, g.succs_f);
      std::vector<std::vector<uintlen_t>> want_sets(g.n);
      for (uintlen_t y = 0; y < g.n; ++y) {
        const uintlen_t stop = (pdoms[y] == y) ? uintlen_t(-1) : pdoms[y];
        std::vector<uint8_t> seen(g.n, 0);
        for (uintlen_t s : g.succs_f.range()[y]) {
          uintlen_t runner = s;
          while (runner != stop && runner != uintlen_t(-1) && !seen[runner]) {
            seen[runner] = 1;
            want_sets[runner].push_back(y);
            runner = pdoms[runner];
          }
        }
      }
      for (uintlen_t x = 0; x < g.n; ++x) {
        const auto row = pdf.range()[x];
        std::vector<uintlen_t> got(row.begin(), row.end());
        std::sort(got.begin(), got.end());
        if (got != want_sets[x])
          fail("post-df", seed);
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
inline int run_test_graph_fuzz_cd_s46d_post_dominance_frontiers(int argc,
                                                                char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s46d_post_dominance_frontiers", [](fn::fuzz_state_t &st) {
        auto &rng = st.rng;
        const uint64_t seed = st.seed;
        fn::fuzz_graph_t g = fn::make_fuzz_graph(rng, seed, 3, 11, 4);
        fn::s46d_post_dominance_frontiers(st, g);
      });
}
} // namespace mjz::graph_ns::test_ns

#endif
