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
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_loop_s36c_unreachable_loop_pred_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_loop_s36c_unreachable_loop_pred_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s36c_unreachable_loop_pred(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  MJZ_MAYBE_UNUSED const uintlen_t n = st.n;
  MJZ_MAYBE_UNUSED const uintlen_t first_entry = st.first_entry;
  MJZ_MAYBE_UNUSED auto &ref = st.ref;
  MJZ_MAYBE_UNUSED auto &rr = st.rr;
  {
    // the unreachable loop pred : an unreachable block pointing into a
    // reachable header — the dominance guard answers false , the pred
    // never joins the loop .
    {
      std::vector<std::vector<uintlen_t>> succs{{1}, {2}, {1}, {1}};
      auto sf = make_basic_forest<pi_version_v>(succs);
      auto pf = sf.make_inv(4);
      auto dom = calculate_dominators_from_entries<pi_version_v>(
          std::vector<uintlen_t>{0}, sf);
      auto forest = make_dominator_forest_given_dominators<pi_version_v>(dom);
      auto [db, de] = calculate_dominance_intervals_given_dominators_and_forest<
          pi_version_v>(forest, dom);
      auto loops =
          calculate_natural_loops_with_header_given_dominance_intervals<
              pi_version_v>(db, de, pf, true);
      bool found = false;
      for (auto row : loops.range()) {
        if (row.empty() || row[0] != 1)
          continue;
        found = true;
        for (uintlen_t m = 1; m < row.size(); ++m) {
          const uintlen_t member = *(std::ranges::begin(row) + intlen_t(m));
          if (member != 2 && member != 1)
            fail("loops-unreachable-pred-members", seed);
        }
      }
      if (!found)
        fail("loops-unreachable-pred-header", seed);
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
inline int run_test_graph_fuzz_loop_s36c_unreachable_loop_pred(int argc,
                                                               char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s36c_unreachable_loop_pred",
      [](fn::fuzz_state_t &st) { fn::s36c_unreachable_loop_pred(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
