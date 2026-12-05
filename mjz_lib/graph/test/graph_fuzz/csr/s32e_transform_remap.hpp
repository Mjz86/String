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
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_csr_s32e_transform_remap_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_csr_s32e_transform_remap_FILE_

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

static void s32e_transform_remap(fuzz_state_t &st, const fuzz_graph_t &g,
                                 const uintlen_t n, const uintlen_t dropped) {
  [[maybe_unused]] auto &rng = st.rng;
  [[maybe_unused]] const uint64_t seed = st.seed;
  [[maybe_unused]] auto &c = st.c;
  [[maybe_unused]] auto &f = st.c.func;
  [[maybe_unused]] const uintlen_t first_entry = st.first_entry;
  [[maybe_unused]] auto &ref = st.ref;
  [[maybe_unused]] auto &rr = st.rr;
  {
    // transform_remap with a dropped node : the edge mapping callback
    // and the - 1 skip ride together .
    {
      std::vector<uintlen_t> old_to_new(n, uintlen_t(-1));
      uintlen_t new_count = 0;
      for (uintlen_t v = 0; v < n; ++v)
        if (v != dropped)
          old_to_new[v] = new_count++;
      uintlen_t map_calls = 0;
      auto [tf, new_to_old] = g.succs_f.transform_remap(
          old_to_new, [&](uintlen_t, uintlen_t, uintlen_t, uintlen_t, uintlen_t,
                          uintlen_t) noexcept { map_calls++; });
      if (tf.node_count() != new_count)
        fail("transform-remap-node-count", seed);
      if (new_to_old.size() != new_count)
        fail("transform-remap-inv-size", seed);
      g_checks++;
    }
  }
}

} // namespace fuzz_ns
} // namespace graph_fuzz_detail_ns
} // namespace mjz::graph_ns::test_ns

#endif
