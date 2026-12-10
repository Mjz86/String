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
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_csr_s45b_edge_lookups_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_csr_s45b_edge_lookups_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_graph_gen.hpp"
#include "../fuzz_state.hpp"
#include <cstddef>
#include <cstdint>
#include <vector>

namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s45b_edge_lookups(fuzz_state_t &st, const fuzz_graph_t &g) {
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
      const uintlen_t ec = g.succs_f.edge_count();
      std::vector<uintlen_t> want_to{};
      for (uintlen_t u = 0; u < g.n; ++u)
        for (uintlen_t v : g.succs[u])
          want_to.push_back(v);
      auto start_of = [&](uintlen_t u) noexcept -> uintlen_t {
        return g.succs_f.nodes_index[u];
      };
      if (want_to.size() != size_t(ec))
        fail("csr-lookups-size", seed);
      for (uintlen_t e = 0; e < ec; ++e) {
        uintlen_t want_from = 0;
        while (want_from + 1 < g.n && start_of(want_from + 1) <= e)
          want_from++;
        if (g.succs_f.get_edge_to(e) != want_to[e] ||
            g.succs_f.get_edge_from(e) != want_from)
          fail("csr-lookups", seed);
        const auto [ff, tt] = g.succs_f.get_edge_from_to(e);
        if (ff != want_from || tt != want_to[e])
          fail("csr-lookups-pair", seed);
        const auto t_opt = g.succs_f.get_edge_to_opt(e);
        const auto f_opt = g.succs_f.get_edge_from_opt(e);
        if (!t_opt || *t_opt != want_to[e] || !f_opt || *f_opt != want_from)
          fail("csr-lookups-opt", seed);
      }
      if (g.succs_f.get_edge_to_opt(ec) || g.succs_f.get_edge_from_opt(ec) ||
          g.succs_f.get_edge_from_to_opt(ec))
        fail("csr-lookups-opt-oob", seed);
      if (g.succs_f.get_edge_from_opt(ec + 7))
        fail("csr-lookups-opt-far-oob", seed);
      g_checks++;
    }
  }
}

} // namespace fuzz_ns
} // namespace graph_fuzz_detail_ns
} // namespace mjz::graph_ns::test_ns

#endif
