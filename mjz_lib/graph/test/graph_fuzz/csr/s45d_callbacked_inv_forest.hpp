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

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s45d_callbacked_inv_forest(fuzz_state_t &st,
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
      // the callbacked inverse : the callback contract
      std::vector<uintlen_t> nsz{};
      std::vector<uintlen_t> nbegin{};
      std::vector<uintlen_t> nend{};
      std::vector<uintlen_t> emap{};
      uintlen_t param_nodes = 0;
      uintlen_t param_edges = 0;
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
            param_nodes = nodes;
            param_edges = edges;
          });
      if (param_nodes != g.n || param_edges != g.succs_f.edge_count())
        fail("inv-callback-param", seed);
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

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : a TU per fuzz
// file , every main = int run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv)
// with _ being / . the cmake wrapper ( the generated tus/<slug>.cpp )
// calls this face ; the driver rides fuzz_seat_main.hpp . the
// monolith graph_fuzz.hpp keeps the byte-identical campaign .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_fuzz_csr_s45d_callbacked_inv_forest(int argc,
                                                              char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s45d_callbacked_inv_forest", [](fn::fuzz_state_t &st) {
        auto &rng = st.rng;
        const uint64_t seed = st.seed;
        fn::fuzz_graph_t g = fn::make_fuzz_graph(rng, seed, 3, 11, 4);
        fn::s45d_callbacked_inv_forest(st, g);
      });
}
} // namespace mjz::graph_ns::test_ns

#endif
