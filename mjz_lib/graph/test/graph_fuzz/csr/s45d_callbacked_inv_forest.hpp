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
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_csr_s45d_callbacked_inv_forest_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_csr_s45d_callbacked_inv_forest_FILE_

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

static void s45d_callbacked_inv_forest(fuzz_state_t &st,
                                       const fuzz_graph_t &g) {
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
      // the callbacked inverse : the callback contract
      std::vector<uintlen_t> nsz{};
      std::vector<uintlen_t> nbegin{};
      std::vector<uintlen_t> nend{};
      std::vector<uintlen_t> emap{};
      uintlen_t pram_nodes = 0;
      uintlen_t pram_edges = 0;
      const auto invc = make_basic_inv_forest_callbacked<pi_version_v>(
          g.succs, g.n,
          [&](uintlen_t old_e, uintlen_t inv_e) noexcept {
            emap.push_back(old_e);
            emap.push_back(inv_e);
          },
          [&](uintlen_t node) noexcept { nbegin.push_back(node); },
          [&](uintlen_t node) noexcept { nend.push_back(node); },
          [&](uintlen_t node, uintlen_t cnt) noexcept {
            nsz.push_back(node);
            nsz.push_back(cnt);
          },
          [&](uintlen_t nodes, uintlen_t edges) noexcept {
            pram_nodes = nodes;
            pram_edges = edges;
          });
      if (pram_nodes != g.n || pram_edges != g.succs_f.edge_count())
        fail("inv-callback-pram", seed);
      for (uintlen_t k = 0; k < g.n; ++k) {
        if (nsz[2 * k] != k ||
            nsz[2 * k + 1] != uintlen_t(invc.range()[k].size()))
          fail("inv-callback-size", seed);
        if (nbegin[k] != k || nend[k] != k)
          fail("inv-callback-brackets", seed);
      }
      // the k-th edge_map call : old edge k -> the inv slot holding from(k)
      for (uintlen_t k = 0; k < emap.size() / 2; ++k) {
        const uintlen_t old_e = emap[2 * k];
        const uintlen_t inv_e = emap[2 * k + 1];
        if (old_e != k)
          fail("inv-callback-order", seed);
        if (invc.get_edge_to(inv_e) != g.succs_f.get_edge_from(old_e))
          fail("inv-callback-slot", seed);
      }
      // the begin/end brackets sandwich each row's edge maps
      {
        uintlen_t bi = 0;
        uintlen_t ei = 0;
        uintlen_t mi = 0;
        for (uintlen_t node = 0; node < g.n; ++node) {
          if (bi >= nbegin.size() || nbegin[bi] != node)
            fail("inv-callback-begin-order", seed);
          bi++;
          mi += uintlen_t(invc.range()[node].size());
          if (ei >= nend.size() || nend[ei] != node)
            fail("inv-callback-end-order", seed);
          ei++;
        }
        if (mi != emap.size() / 2)
          fail("inv-callback-map-total", seed);
      }
      g_checks++;
    }
  }
}

} // namespace fuzz_ns
} // namespace graph_fuzz_detail_ns
} // namespace mjz::graph_ns::test_ns

#endif
