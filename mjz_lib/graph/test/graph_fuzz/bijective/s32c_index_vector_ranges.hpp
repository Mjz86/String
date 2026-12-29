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

// the s32 round of the graph fuzz campaign .
// part of the split of the graph_fuzz monolith ( session 10 ) ;
// a proper standalone header since the independence round : the
// section carries its own includes ( the shared fuzz harness and
// the std headers it uses ) ; ../graph_fuzz.hpp still pulls every
// section in the monolith order .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_bijective_s32c_index_vector_ranges_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_bijective_s32c_index_vector_ranges_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s32c_index_vector_ranges(fuzz_state_t &st, const uintlen_t n) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  MJZ_MAYBE_UNUSED const uintlen_t first_entry = st.first_entry;
  MJZ_MAYBE_UNUSED auto &ref = st.ref;
  MJZ_MAYBE_UNUSED auto &rr = st.rr;
  {
    // the index vector over a non - vector range ( the iota view walks
    // the reserve + push branch of the view vector helper ) .
    {
      const auto iv = make_index_vector_range<pi_version_v>(n);
      if (iv.size() != n)
        fail("index-vector-size", seed);
      for (uintlen_t v = 0; v < n; ++v)
        if (iv[v] != v)
          fail("index-vector-values", seed);
      g_checks++;
    }

    // the view vector over a sentinel - typed range : a counted
    // iterator + the default sentinel is sized + random access but NOT
    // common — the vector ( begin , end ) ctor refuses the sentinel pair
    // , the reserve + push branch of the view vector helper runs ( its
    // only exercise ) .
    {
      auto ci = std::counted_iterator(
          std::ranges::begin(std::views::iota(uintlen_t{})), std::ptrdiff_t(n));
      auto sub = std::ranges::subrange(ci, std::default_sentinel);
      const auto vec = make_view_vector_range<pi_version_v>(sub);
      if (vec.size() != n)
        fail("counted-vector-size", seed);
      for (uintlen_t v = 0; v < n; ++v)
        if (vec[v] != v)
          fail("counted-vector-values", seed);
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
inline int run_test_graph_fuzz_bijective_s32c_index_vector_ranges(int argc,
                                                                  char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s32c_index_vector_ranges", [](fn::fuzz_state_t &st) {
        auto &rng = st.rng;
        const uint64_t seed = st.seed;
        fn::fuzz_graph_t g = fn::make_fuzz_graph(rng, seed, 2, 9, 3);
        const uintlen_t n = g.n;
        fn::s32c_index_vector_ranges(st, n);
      });
}
} // namespace mjz::graph_ns::test_ns

#endif
