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

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s29_disjoint_set_union(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  MJZ_MAYBE_UNUSED const uintlen_t n = st.n;
  MJZ_MAYBE_UNUSED const uintlen_t first_entry = st.first_entry;
  MJZ_MAYBE_UNUSED auto &ref = st.ref;
  MJZ_MAYBE_UNUSED auto &rr = st.rr;
  std::printf("  [s29]\n");
  {
    // 29. the disjoint set union : random find / unite sequences against
    //     the naive reference partition ( the ranked and the rankless
    //     variants ) .
    {
      const uintlen_t sz = uintlen_t(2 + g_div.mod(rng(), 11, seed));
      const uintlen_t ops = uintlen_t(8 + g_div.mod(rng(), 40, seed));
      std::vector<uintlen_t> parent(sz);
      for (uintlen_t v = 0; v < sz; ++v)
        parent[v] = v;
      auto parent_find = [&](uintlen_t x) noexcept {
        while (parent[x] != x)
          x = parent[x];
        return x;
      };
      // the ranked variant
      {
        std::vector<uintlen_t> store(2 * sz);
        disjoint_set_union_t<pi_version_v, std::span<uintlen_t>> dsu{
            std::span<uintlen_t>(store)};
        dsu.init(sz);
        if (dsu.get_range_size() != sz || !dsu.has_ranks())
          fail("dsu-init", seed);
        for (uintlen_t k = 0; k < ops; ++k) {
          const uintlen_t a = uintlen_t(g_div.mod(rng(), sz, seed));
          const uintlen_t b = uintlen_t(g_div.mod(rng(), sz, seed));
          const bool merged_ref = parent_find(a) != parent_find(b);
          if (dsu.find_and_unite_root(a, b) != merged_ref)
            fail("dsu-unite-return", seed);
          if (merged_ref)
            parent[parent_find(b)] = parent_find(a);
          // the partition matches ( the root identity may differ , union by
          // rank picks its own root )
          for (uintlen_t v = 0; v < sz; ++v)
            if (dsu.is_united(a, v) != (parent_find(a) == parent_find(v))) {
              fail("dsu-partition", seed);
              break;
            }
          g_checks++;
        }
      }
      // the rankless variant
      for (uintlen_t v = 0; v < sz; ++v)
        parent[v] = v;
      {
        std::vector<uintlen_t> store(sz);
        disjoint_set_union_t<pi_version_v, std::span<uintlen_t>> dsu{
            std::span<uintlen_t>(store)};
        dsu.init(sz);
        if (dsu.has_ranks())
          fail("dsu-rankless-init", seed);
        for (uintlen_t k = 0; k < ops; ++k) {
          const uintlen_t a = uintlen_t(g_div.mod(rng(), sz, seed));
          const uintlen_t b = uintlen_t(g_div.mod(rng(), sz, seed));
          const bool merged_ref = parent_find(a) != parent_find(b);
          if (dsu.rankless_find_and_unite_root(a, b) != merged_ref)
            fail("dsu-rankless-unite-return", seed);
          if (merged_ref)
            parent[parent_find(b)] = parent_find(a);
          for (uintlen_t v = 0; v < sz; ++v)
            if (dsu.is_united(a, v) != (parent_find(a) == parent_find(v))) {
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

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : a TU per fuzz
// file , every main = int run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv)
// with _ being / . the cmake wrapper ( the generated tus/<slug>.cpp )
// calls this face ; the driver rides fuzz_seat_main.hpp . the
// monolith graph_fuzz.hpp keeps the byte-identical campaign .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_fuzz_dsu_s29_disjoint_set_union(int argc,
                                                          char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s29_disjoint_set_union",
      [](fn::fuzz_state_t &st) { fn::s29_disjoint_set_union(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
