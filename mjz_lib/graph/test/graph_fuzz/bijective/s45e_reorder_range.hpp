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

// the s45 round of the graph fuzz campaign .
// part of the split of the graph_fuzz monolith ( session 10 ) ;
// a proper standalone header since the independence round : the
// section carries its own includes ( the shared fuzz harness and
// the std headers it uses ) ; ../graph_fuzz.hpp still pulls every
// section in the monolith order .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_bijective_s45e_reorder_range_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_bijective_s45e_reorder_range_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s45e_reorder_range(fuzz_state_t &st) {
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
      // the in-place reorders : the gather contract
      const uintlen_t rn = uintlen_t(2 + g_div.mod(rng(), 14, seed));
      std::vector<uintlen_t> map(rn);
      for (uintlen_t i = 0; i < rn; ++i)
        map[i] = i;
      for (uintlen_t i = 0; i + 1 < rn; ++i) {
        const uintlen_t j = uintlen_t(i + g_div.mod(rng(), rn - i, seed));
        std::swap(map[i], map[j]);
      }
      std::vector<uintlen_t> data(rn);
      for (uintlen_t i = 0; i < rn; ++i)
        data[i] = i * 7u + 3u;
      std::vector<uintlen_t> expected(rn);
      for (uintlen_t p = 0; p < rn; ++p)
        expected[p] = data[map[p]];
      reorder_range_bijective_transform_indices<pi_version_v>(map,
                                                              data.begin());
      for (uintlen_t p = 0; p < rn; ++p) {
        if (data[p] != expected[p])
          fail("reorder-idx-gather", seed);
        if (map[p] != p)
          fail("reorder-idx-map-reset", seed);
      }
      // the iterator map variant over a fresh permutation
      for (uintlen_t i = 0; i < rn; ++i)
        map[i] = i;
      for (uintlen_t i = 0; i + 1 < rn; ++i) {
        const uintlen_t j = uintlen_t(i + g_div.mod(rng(), rn - i, seed));
        std::swap(map[i], map[j]);
      }
      std::vector<uintlen_t> data2(rn);
      for (uintlen_t i = 0; i < rn; ++i)
        data2[i] = i * 7u + 3u;
      for (uintlen_t p = 0; p < rn; ++p)
        expected[p] = data2[map[p]];
      std::vector<std::vector<uintlen_t>::iterator> imap(rn);
      for (uintlen_t i = 0; i < rn; ++i)
        imap[i] = data2.begin() + intlen_t(map[i]);
      reorder_range_bijective_transform_iterators(imap, data2.begin());
      for (uintlen_t p = 0; p < rn; ++p) {
        if (data2[p] != expected[p])
          fail("reorder-iter-gather", seed);
        if (imap[p] - data2.begin() != intlen_t(p))
          fail("reorder-iter-map-reset", seed);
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
inline int run_test_graph_fuzz_bijective_s45e_reorder_range(int argc,
                                                            char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s45e_reorder_range",
      [](fn::fuzz_state_t &st) { fn::s45e_reorder_range(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
