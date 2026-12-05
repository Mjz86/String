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

// the s11 round of the graph fuzz campaign .
// part of the split of the graph_fuzz monolith ( session 10 ) ;
// a proper standalone header since the independence round : the
// section carries its own includes ( the shared fuzz harness and
// the std headers it uses ) ; ../graph_fuzz.hpp still pulls every
// section in the monolith order .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_csr_s11_compress_nodes_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_csr_s11_compress_nodes_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_state.hpp"
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <tuple>
#include <vector>

namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s11_compress_nodes(fuzz_state_t &st) {
  [[maybe_unused]] auto &rng = st.rng;
  [[maybe_unused]] const uint64_t seed = st.seed;
  [[maybe_unused]] auto &c = st.c;
  [[maybe_unused]] auto &f = st.c.func;
  [[maybe_unused]] const uintlen_t n = st.n;
  [[maybe_unused]] const uintlen_t first_entry = st.first_entry;
  [[maybe_unused]] auto &ref = st.ref;
  [[maybe_unused]] auto &rr = st.rr;
  std::printf("  [s11]\n");
  {
    // 11. the count changing transforms ( compress round trip )
    {
      std::vector<uintlen_t> keep(n, 0);
      for (uintlen_t b = 0; b < n; ++b) {
        keep[b] = (b & 1) ? 0u : 1u;
        if (std::find(c.entries.begin(), c.entries.end(), b) != c.entries.end())
          keep[b] = 1;
      }
      // the lib's compress_nodes reports only surviving EDGES ( its 6 arg
      // edge_mapping ) ; the node map is deterministic : kept blocks get
      // new ids in ascending old order ( the stable compaction order ) .
      std::vector<uintlen_t> old_to_new(n, uintlen_t(-1));
      {
        uintlen_t next_new = 0;
        for (uintlen_t b = 0; b < n; ++b)
          if (keep[b])
            old_to_new[b] = next_new++;
      }
      auto [kept, kept_new_to_old] = f.succs_f.compress_nodes(
          [&](uintlen_t b) noexcept { return !!keep[b]; },
          [](uintlen_t, uintlen_t, uintlen_t, uintlen_t, uintlen_t,
             uintlen_t) noexcept {});
      std::ignore = kept_new_to_old;
      for (uintlen_t from = 0; from < n; ++from) {
        if (!keep[from])
          continue;
        for (uintlen_t to : f.succs_f.range()[from]) {
          if (keep[to]) {
            bool found = false;
            for (uintlen_t t2 : kept.range()[old_to_new[from]])
              found = found || (t2 == old_to_new[to]);
            if (!found)
              fail("compress-edges", seed);
          }
          g_checks++;
        }
      }
    }
  }
}

} // namespace fuzz_ns
} // namespace graph_fuzz_detail_ns
} // namespace mjz::graph_ns::test_ns

#endif
