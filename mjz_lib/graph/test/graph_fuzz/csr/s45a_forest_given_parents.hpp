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

// 45. the csr / bijective round : make_forest_given_parents ( + the
// includes filter ) against the brute children rows , the edge
// lookups ( get_edge_from / get_edge_to / the _opt forms
// get_edge_from_to ) against the brute CSR , make_basic_inv_forest
// ( + the callbacked form : the node_size / node_begin / node_end
// edge_map / param contract ) against the brute inverse , and the
// two in-place reorder_range primitives ( the index map and the
// iterator map ) : the gather contract new [ p ] == old [ map [ p ] ]
// with the map left the identity .

// the s45 round of the graph fuzz campaign .
// part of the split of the graph_fuzz monolith ( session 10 ) ;
// a proper standalone header since the independence round : the
// section carries its own includes ( the shared fuzz harness and
// the std headers it uses ) ; ../graph_fuzz.hpp still pulls every
// section in the monolith order .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_csr_s45a_forest_given_parents_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_csr_s45a_forest_given_parents_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s45a_forest_given_parents(fuzz_state_t &st) {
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
      const uintlen_t pn = uintlen_t(2 + g_div.mod(rng(), 12, seed));
      std::vector<uintlen_t> parents(pn);
      for (uintlen_t i = 0; i < pn; ++i)
        parents[i] = uintlen_t(g_div.mod(rng(), pn, seed));
      {
        const auto pforest = make_forest_given_parents<pi_version_v>(parents);
        // the forward fill appends each child : the rows come out in
        // ASCENDING child order
        std::vector<std::vector<uintlen_t>> want_rows(pn);
        for (uintlen_t i = 0; i < pn; ++i)
          want_rows[parents[i]].push_back(i);
        for (uintlen_t p = 0; p < pn; ++p) {
          const auto row = pforest.range()[p];
          if (row.size() != want_rows[p].size())
            fail("parents-row-size", seed);
          for (uintlen_t k = 0; k < row.size(); ++k)
            if (uintlen_t(*(std::ranges::begin(row) + intlen_t(k))) !=
                want_rows[p][k])
              fail("parents-row", seed);
        }
        if (pforest.edge_count() != pn)
          fail("parents-edge-count", seed);
        g_checks++;
      }
      {
        auto incl = [&](uintlen_t p, uintlen_t cld) noexcept -> bool {
          return (((p * 31u + cld * 17u) ^ uintlen_t(seed)) % 3u) != 0u;
        };
        const auto pforest2 =
            make_forest_given_parents_includes<pi_version_v>(parents, incl);
        // the rows come out in ASCENDING child order here too
        std::vector<std::vector<uintlen_t>> want_rows(pn);
        for (uintlen_t i = 0; i < pn; ++i)
          if (incl(parents[i], i))
            want_rows[parents[i]].push_back(i);
        for (uintlen_t p = 0; p < pn; ++p) {
          const auto row = pforest2.range()[p];
          if (row.size() != want_rows[p].size())
            fail("parents-incl-row-size", seed);
          for (uintlen_t k = 0; k < row.size(); ++k)
            if (uintlen_t(*(std::ranges::begin(row) + intlen_t(k))) !=
                want_rows[p][k])
              fail("parents-incl-row", seed);
        }
        g_checks++;
      }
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
inline int run_test_graph_fuzz_csr_s45a_forest_given_parents(int argc,
                                                             char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s45a_forest_given_parents",
      [](fn::fuzz_state_t &st) { fn::s45a_forest_given_parents(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
