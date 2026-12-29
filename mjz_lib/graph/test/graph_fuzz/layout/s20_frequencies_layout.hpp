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

// the s20 round of the graph fuzz campaign .
// part of the split of the graph_fuzz monolith ( session 10 ) ;
// a proper standalone header since the independence round : the
// section carries its own includes ( the shared fuzz harness and
// the std headers it uses ) ; ../graph_fuzz.hpp still pulls every
// section in the monolith order .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_layout_s20_frequencies_layout_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_layout_s20_frequencies_layout_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_graph_gen.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s20_frequencies_layout(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  MJZ_MAYBE_UNUSED const uintlen_t n = st.n;
  MJZ_MAYBE_UNUSED const uintlen_t first_entry = st.first_entry;
  MJZ_MAYBE_UNUSED auto &ref = st.ref;
  MJZ_MAYBE_UNUSED auto &rr = st.rr;
  std::printf("  [s20]\n");
  {
    // 20. block frequencies vs the dense reference + the chain layout .
    {
      fuzz_graph_t g = make_fuzz_graph(rng, seed, 2, 9, 3);
      std::vector<uintlen_t> mult(g.succs_f.edge_count());
      for (uintlen_t e = 0; e < g.succs_f.edge_count(); ++e)
        mult[e] = uintlen_t(g_div.mod(rng(), 3, seed));
      const uintlen_t entry_weight = uintlen_t(1 + g_div.mod(rng(), 20, seed));
      const uintlen_t cap = uintlen_t(60 + g_div.mod(rng(), 200, seed));
      auto freq = calculate_block_frequencies<pi_version_v>(
          g.entries, entry_weight, g.succs_f,
          [&](edge_id_t<pi_version_v> e) noexcept { return mult[e.index]; },
          cap);
      // the dense reference ( jacobi over plain arrays ) .
      std::vector<uintlen_t> want(g.n, 0);
      for (bool changed = true; changed;) {
        changed = false;
        std::vector<uintlen_t> next(g.n, 0);
        for (uintlen_t u = 0; u < g.n; ++u) {
          if (!want[u])
            continue;
          for (uintlen_t e = g.succs_f.basic_index_range()[u].i;
               e < uintlen_t(g.succs_f.basic_index_range()[u].i) +
                       g.succs_f.index_range()[u].size();
               ++e) {
            uintlen_t share = want[u] > cap ? cap : want[u];
            if (share && mult[e])
              share = (share > cap / mult[e]) ? cap : share * mult[e];
            else
              share = 0;
            next[g.succs_f.edges[e]] = (cap - next[g.succs_f.edges[e]] < share)
                                           ? cap
                                           : next[g.succs_f.edges[e]] + share;
          }
        }
        for (uintlen_t b = 0; b < g.n; ++b)
          if (std::ranges::find(g.entries, b) != g.entries.end())
            next[b] =
                (cap - next[b] < entry_weight) ? cap : next[b] + entry_weight;
        for (uintlen_t b = 0; b < g.n; ++b)
          if (next[b] != want[b]) {
            want[b] = next[b];
            changed = true;
          }
      }
      if (freq != want)
        fail("block-frequencies", seed);
      g_checks++;
      // the layout : a deterministic permutation , twice the same .
      std::vector<uintlen_t> bw(g.n);
      for (uintlen_t b = 0; b < g.n; ++b)
        bw[b] = uintlen_t(g_div.mod(rng(), 50, seed));
      auto edge_w = [&](edge_id_t<pi_version_v> e) noexcept {
        return uintlen_t(g_div.mod(uint64_t(e.index) + seed, 50, seed));
      };
      auto layout1 = calculate_block_layout<pi_version_v>(
          g.succs_f, edge_w, [&](uintlen_t b) noexcept { return bw[b]; });
      auto layout2 = calculate_block_layout<pi_version_v>(
          g.succs_f, edge_w, [&](uintlen_t b) noexcept { return bw[b]; });
      if (layout1 != layout2)
        fail("layout-nondeterministic", seed);
      std::vector<uint8_t> seen(g.n, 0);
      for (uintlen_t b : layout1)
        if (b >= g.n || seen[b])
          fail("layout-not-a-permutation", seed);
        else
          seen[b] = 1;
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
inline int run_test_graph_fuzz_layout_s20_frequencies_layout(int argc,
                                                             char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s20_frequencies_layout",
      [](fn::fuzz_state_t &st) { fn::s20_frequencies_layout(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
