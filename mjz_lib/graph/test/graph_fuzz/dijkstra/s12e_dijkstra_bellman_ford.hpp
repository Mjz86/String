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

// the s12 round of the graph fuzz campaign .
// part of the split of the graph_fuzz monolith ( session 10 ) ;
// a proper standalone header since the independence round : the
// section carries its own includes ( the shared fuzz harness and
// the std headers it uses ) ; ../graph_fuzz.hpp still pulls every
// section in the monolith order .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_dijkstra_s12e_dijkstra_bellman_ford_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_dijkstra_s12e_dijkstra_bellman_ford_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_state.hpp"
#include <cstdint>
#include <vector>

namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s12e_dijkstra_bellman_ford(fuzz_state_t &st) {
  [[maybe_unused]] auto &rng = st.rng;
  [[maybe_unused]] const uint64_t seed = st.seed;
  [[maybe_unused]] auto &c = st.c;
  [[maybe_unused]] auto &f = st.c.func;
  [[maybe_unused]] const uintlen_t n = st.n;
  [[maybe_unused]] const uintlen_t first_entry = st.first_entry;
  [[maybe_unused]] auto &ref = st.ref;
  [[maybe_unused]] auto &rr = st.rr;
  {
    // dijkstra vs Bellman Ford ( per edge weights )
    {
      const uintlen_t source = first_entry;
      std::vector<uint64_t> w(f.succs_f.edge_count(), 0);
      for (uintlen_t se = 0; se < f.succs_f.edge_count(); ++se)
        w[se] = 1 + rng() % 50;
      const uint64_t inf = distance_inf<pi_version_v, uint64_t>();
      std::vector<uint64_t> dist(n, inf);
      dist[source] = 0;
      bool bf_changed = true;
      while (bf_changed) {
        bf_changed = false;
        for (uintlen_t u = 0; u < n; ++u) {
          if (dist[u] == inf)
            continue;
          for (uintlen_t se : f.succs_f.index_range()[u]) {
            const uintlen_t v = f.succs_f.edges[se];
            if (dist[u] + w[se] < dist[v]) {
              dist[v] = dist[u] + w[se];
              bf_changed = true;
            }
          }
        }
      }
      auto lib_dist =
          calculate_shortest_positive_path_entry_edge_distance<pi_version_v>(
              source, f.succs_f, w);
      for (uintlen_t v = 0; v < n; ++v) {
        if (lib_dist[v] != dist[v]) {
          fail("dijkstra", seed);
          break;
        }
        g_checks++;
      }
    }
  }
}

} // namespace fuzz_ns
} // namespace graph_fuzz_detail_ns
} // namespace mjz::graph_ns::test_ns

#endif
