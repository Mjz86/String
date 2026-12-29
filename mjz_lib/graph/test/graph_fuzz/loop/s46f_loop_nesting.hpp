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
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_loop_s46f_loop_nesting_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_loop_s46f_loop_nesting_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s46f_loop_nesting(fuzz_state_t &st) {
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
      // the loop nesting : a generated well-nested loop tree
      const uintlen_t ln = uintlen_t(6 + g_div.mod(rng(), 12, seed));
      const uintlen_t lc_raw = uintlen_t(1 + g_div.mod(rng(), 6, seed));
      const uintlen_t lc = (lc_raw * 2 > ln) ? uintlen_t(1 + ln / 4) : lc_raw;
      std::vector<uintlen_t> loop_parent(lc, uintlen_t(-1));
      for (uintlen_t L = 1; L < lc; ++L)
        loop_parent[L] = uintlen_t(g_div.mod(rng(), L, seed));
      // the private blocks : each loop grows by at least one fresh block
      // ( so the sizes strictly increase along the ancestry )
      std::vector<std::vector<uintlen_t>> members(lc);
      {
        uintlen_t pool = 0;
        for (uintlen_t L = 0; L < lc; ++L) {
          const uintlen_t want = uintlen_t(1 + g_div.mod(rng(), 2, seed));
          for (uintlen_t k = 0; k < want && pool < ln; ++k, ++pool)
            members[L].push_back(pool);
          for (uintlen_t p = loop_parent[L]; p != uintlen_t(-1);
               p = loop_parent[p])
            for (uintlen_t m : members[L])
              members[p].push_back(m);
        }
      }
      // the rows in a random order ( the row index is the loop id )
      std::vector<uintlen_t> row_of_loop(lc);
      for (uintlen_t i = 0; i < lc; ++i)
        row_of_loop[i] = i;
      for (uintlen_t i = 0; i + 1 < lc; ++i) {
        const uintlen_t j = uintlen_t(i + g_div.mod(rng(), lc - i, seed));
        std::swap(row_of_loop[i], row_of_loop[j]);
      }
      std::vector<std::vector<uintlen_t>> rows(lc);
      for (uintlen_t L = 0; L < lc; ++L)
        rows[row_of_loop[L]] = members[L];
      const auto loops_f = make_basic_forest<pi_version_v>(rows);
      // the oracle : the innermost = the deepest loop holding the block ,
      // the outermost = the tree root , the nest = the strict ancestor
      // count
      std::vector<uintlen_t> depth(lc, 0);
      std::vector<uintlen_t> root(lc, 0);
      for (uintlen_t L = 0; L < lc; ++L) {
        uintlen_t r = L;
        while (loop_parent[r] != uintlen_t(-1)) {
          depth[L]++;
          r = loop_parent[r];
        }
        root[L] = r;
      }
      std::vector<uintlen_t> inner(ln, uintlen_t(-1));
      for (uintlen_t L = 0; L < lc; ++L) {
        const uintlen_t row = row_of_loop[L];
        for (uintlen_t b : rows[row]) {
          const uintlen_t best = inner[b];
          if (best == uintlen_t(-1) || depth[L] > depth[best])
            inner[b] = L;
        }
      }
      std::vector<uintlen_t> got_inner(ln, 0);
      std::vector<uintlen_t> got_outer(lc, 0);
      std::vector<uintlen_t> got_nest(lc, 0);
      calculate_nesting_of_natural_loop_headers<pi_version_v>(
          loops_f, got_inner, got_outer, got_nest);
      for (uintlen_t b = 0; b < ln; ++b) {
        const uintlen_t want_inner =
            (inner[b] == uintlen_t(-1)) ? uintlen_t(-1) : row_of_loop[inner[b]];
        if (got_inner[b] != want_inner)
          fail("loop-nest-inner", seed);
      }
      std::vector<uintlen_t> loop_of_row(lc);
      for (uintlen_t L = 0; L < lc; ++L)
        loop_of_row[row_of_loop[L]] = L;
      for (uintlen_t row = 0; row < lc; ++row) {
        const uintlen_t L = loop_of_row[row];
        if (got_outer[row] != row_of_loop[root[L]])
          fail("loop-nest-outer", seed);
        if (got_nest[row] != depth[L])
          fail("loop-nest-depth", seed);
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
inline int run_test_graph_fuzz_loop_s46f_loop_nesting(int argc, char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s46f_loop_nesting",
      [](fn::fuzz_state_t &st) { fn::s46f_loop_nesting(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
