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
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_csr_s45c_inv_forest_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_csr_s45c_inv_forest_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_graph_gen.hpp"
#include "../fuzz_state.hpp"
#include <cstdint>
#include <vector>

namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s45c_inv_forest(fuzz_state_t &st, const fuzz_graph_t &g) {
  [[maybe_unused]] auto &rng = st.rng;
  [[maybe_unused]] const uint64_t seed = st.seed;
  [[maybe_unused]] auto &c = st.c;
  [[maybe_unused]] auto &f = st.c.func;
  [[maybe_unused]] const uintlen_t n = st.n;
  [[maybe_unused]] const uintlen_t first_entry = st.first_entry;
  [[maybe_unused]] auto &ref = st.ref;
  [[maybe_unused]] auto &rr = st.rr;
  {
    {
      // the inverse forest : rows are the sources in edge order
      std::vector<std::vector<uintlen_t>> want_inv(g.n);
      for (uintlen_t u = 0; u < g.n; ++u)
        for (uintlen_t v : g.succs[u])
          want_inv[v].push_back(u);
      const auto inv = make_basic_inv_forest<pi_version_v>(g.succs, g.n);
      const auto inv2 = g.succs_f.make_inv(g.n);
      for (uintlen_t v = 0; v < g.n; ++v) {
        const auto r1 = inv.range()[v];
        const auto r2 = inv2.range()[v];
        if (r1.size() != want_inv[v].size() || r2.size() != want_inv[v].size())
          fail("inv-row-size", seed);
        for (uintlen_t k = 0; k < r1.size(); ++k)
          if (uintlen_t(*(std::ranges::begin(r1) + intlen_t(k))) !=
                  want_inv[v][k] ||
              uintlen_t(*(std::ranges::begin(r2) + intlen_t(k))) !=
                  want_inv[v][k])
            fail("inv-row", seed);
      }
      g_checks++;
    }
  }
}

} // namespace fuzz_ns
} // namespace graph_fuzz_detail_ns
} // namespace mjz::graph_ns::test_ns

#endif
