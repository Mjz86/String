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

// the s29 round of the graph fuzz campaign .
// part of the split of the graph_fuzz monolith ( session 10 ) ;
// a proper standalone header since the independence round : the
// section carries its own includes ( the shared fuzz harness and
// the std headers it uses ) ; ../graph_fuzz.hpp still pulls every
// section in the monolith order .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_dsu_s29_disjoint_set_union_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_dsu_s29_disjoint_set_union_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_state.hpp"
#include <cstdint>
#include <cstdio>
#include <span>
#include <vector>

namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s29_disjoint_set_union(fuzz_state_t &st) {
  [[maybe_unused]] auto &rng = st.rng;
  [[maybe_unused]] const uint64_t seed = st.seed;
  [[maybe_unused]] auto &c = st.c;
  [[maybe_unused]] auto &f = st.c.func;
  [[maybe_unused]] const uintlen_t n = st.n;
  [[maybe_unused]] const uintlen_t first_entry = st.first_entry;
  [[maybe_unused]] auto &ref = st.ref;
  [[maybe_unused]] auto &rr = st.rr;
  std::printf("  [s29]\n");
  {
    // 29. the disjoint set union : random find / unite sequences against
    //     the naive reference partition ( the ranked and the rankless
    //     variants ) .
    {
      const uintlen_t n = uintlen_t(2 + g_div.mod(rng(), 11, seed));
      const uintlen_t ops = uintlen_t(8 + g_div.mod(rng(), 40, seed));
      std::vector<uintlen_t> ref(n);
      for (uintlen_t v = 0; v < n; ++v)
        ref[v] = v;
      auto ref_find = [&](uintlen_t x) noexcept {
        while (ref[x] != x)
          x = ref[x];
        return x;
      };
      // the ranked variant
      {
        std::vector<uintlen_t> store(2 * n);
        disjoint_set_union_t<pi_version_v, std::span<uintlen_t>> dsu{
            std::span<uintlen_t>(store)};
        dsu.init(n);
        if (dsu.get_range_size() != n || !dsu.has_ranks())
          fail("dsu-init", seed);
        for (uintlen_t k = 0; k < ops; ++k) {
          const uintlen_t a = uintlen_t(g_div.mod(rng(), n, seed));
          const uintlen_t b = uintlen_t(g_div.mod(rng(), n, seed));
          const bool merged_ref = ref_find(a) != ref_find(b);
          if (dsu.find_and_unite_root(a, b) != merged_ref)
            fail("dsu-unite-return", seed);
          if (merged_ref)
            ref[ref_find(b)] = ref_find(a);
          // the partition matches ( the root identity may differ , union by
          // rank picks its own root )
          for (uintlen_t v = 0; v < n; ++v)
            if (dsu.is_united(a, v) != (ref_find(a) == ref_find(v))) {
              fail("dsu-partition", seed);
              break;
            }
          g_checks++;
        }
      }
      // the rankless variant
      for (uintlen_t v = 0; v < n; ++v)
        ref[v] = v;
      {
        std::vector<uintlen_t> store(n);
        disjoint_set_union_t<pi_version_v, std::span<uintlen_t>> dsu{
            std::span<uintlen_t>(store)};
        dsu.init(n);
        if (dsu.has_ranks())
          fail("dsu-rankless-init", seed);
        for (uintlen_t k = 0; k < ops; ++k) {
          const uintlen_t a = uintlen_t(g_div.mod(rng(), n, seed));
          const uintlen_t b = uintlen_t(g_div.mod(rng(), n, seed));
          const bool merged_ref = ref_find(a) != ref_find(b);
          if (dsu.rankless_find_and_unite_root(a, b) != merged_ref)
            fail("dsu-rankless-unite-return", seed);
          if (merged_ref)
            ref[ref_find(b)] = ref_find(a);
          for (uintlen_t v = 0; v < n; ++v)
            if (dsu.is_united(a, v) != (ref_find(a) == ref_find(v))) {
              fail("dsu-rankless-partition", seed);
              break;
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
