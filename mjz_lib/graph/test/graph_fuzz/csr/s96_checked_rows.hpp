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

// the s96 round of the graph fuzz campaign ( the author 's 7fb99b5 +
// f0c442d asks : the functions u add r fuzz tested ) -- the checked
// row seats ( the 29fb993 faces : get_row_of_checked /
// get_toes_of_checked / get_node_basic_index_range_checked ) against
// the unchecked twins + the empty-row contract . appended at the
// stream 's end , the earlier sections ' draws stay put .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_csr_s96_checked_rows_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_csr_s96_checked_rows_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_graph_gen.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s96_checked_rows(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  std::printf("  [s96]\n");
  {
    // the differential : every in-range node 's checked row equals the
    // unchecked twin element-wise ( the bounds pair too ) , and every
    // out-of-range seat answers the EMPTY row -- the index-range
    // bounds sit at { edge_count , 0 } , the one-past-the-end seat .
    for (uintlen_t round = 0; round < 40; ++round) {
      fuzz_graph_t g = make_fuzz_graph(rng, seed, 0, 12, 5);
      const auto &f = g.succs_f;
      const uintlen_t n = f.node_count();
      const uintlen_t ec = f.edge_count();
      bool ok = true;
      for (uintlen_t i = 0; i < n && ok; ++i) {
        const auto plain = f.get_row_of(i);
        const auto checked = f.get_row_of_checked(i);
        if (std::ranges::size(plain) != std::ranges::size(checked)) {
          ok = false;
          break;
        }
        for (int64_t k = 0; k < int64_t(std::ranges::size(plain)); ++k)
          if (plain[k] != checked[k]) {
            ok = false;
            break;
          }
        const auto ir = f.get_node_basic_index_range_checked(i);
        if (ir.n != uintlen_t(std::ranges::size(plain)))
          ok = false;
        if (f.get_toes_of_checked(i).size() != f.get_toes_of(i).size())
          ok = false;
      }
      for (uintlen_t k = 0; k < 8 && ok; ++k) {
        if (!std::ranges::empty(f.get_row_of_checked(n + k)))
          ok = false;
        if (!std::ranges::empty(f.get_toes_of_checked(n + k)))
          ok = false;
        const auto ir = f.get_node_basic_index_range_checked(n + k);
        if (ir.i != ec || ir.n != 0)
          ok = false;
      }
      if (!ok)
        fail("s96-checked-rows", seed);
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
inline int run_test_graph_fuzz_csr_s96_checked_rows(int argc, char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s96_checked_rows",
      [](fn::fuzz_state_t &st) { fn::s96_checked_rows(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_fuzz_csr_s96_checked_rows_FILE_
