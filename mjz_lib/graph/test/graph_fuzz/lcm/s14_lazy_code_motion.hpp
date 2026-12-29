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

// the s14 round of the graph fuzz campaign .
// part of the split of the graph_fuzz monolith ( session 10 ) ;
// a proper standalone header since the independence round : the
// section carries its own includes ( the shared fuzz harness and
// the std headers it uses ) ; ../graph_fuzz.hpp still pulls every
// section in the monolith order .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_lcm_s14_lazy_code_motion_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_lcm_s14_lazy_code_motion_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_graph_gen.hpp"
#include "../fuzz_oracles.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s14_lazy_code_motion(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  MJZ_MAYBE_UNUSED const uintlen_t n = st.n;
  MJZ_MAYBE_UNUSED const uintlen_t first_entry = st.first_entry;
  MJZ_MAYBE_UNUSED auto &ref = st.ref;
  MJZ_MAYBE_UNUSED auto &rr = st.rr;
  std::printf("  [s14]\n");
  {
    // 14. lazy code motion vs the scalar reference + the path walks : every
    // deleted evaluation must be covered on every walked path .
    {
      fuzz_graph_t g = make_fuzz_graph(rng, seed, 2, 10, 3);
      const uintlen_t expr_count = uintlen_t(1 + g_div.mod(rng(), 4, seed));
      std::vector<std::vector<uint8_t>> antloc(g.n), transp(g.n);
      for (uintlen_t b = 0; b < g.n; ++b) {
        antloc[b].resize(expr_count);
        transp[b].resize(expr_count);
        for (uintlen_t e = 0; e < expr_count; ++e) {
          antloc[b][e] = uint8_t(g_div.mod(rng(), 100, seed) < 35);
          transp[b][e] = uint8_t(g_div.mod(rng(), 100, seed) < 80);
        }
      }
      std::set<std::pair<uintlen_t, uintlen_t>> k_ins, k_del;
      std::ignore = calculate_lazy_code_motion<pi_version_v>(
          g.succs_f, g.preds_f, g.entries, expr_count,
          [&](uintlen_t b, uintlen_t e) noexcept { return !!transp[b][e]; },
          [&](uintlen_t b, uintlen_t e) noexcept { return !!antloc[b][e]; },
          [&](uintlen_t b, uintlen_t e) noexcept { k_ins.insert({b, e}); },
          [&](uintlen_t b, uintlen_t e) noexcept { k_del.insert({b, e}); });
      std::set<std::pair<uintlen_t, uintlen_t>> r_ins, r_del;
      ref_lcm(g, antloc, transp, expr_count, r_ins, r_del);
      if (k_ins != r_ins)
        fail("lcm-inserts", seed);
      if (k_del != r_del)
        fail("lcm-deletes", seed);
      g_checks += 2;
      for (uintlen_t walk = 0; walk < 24; ++walk) {
        std::vector<uint8_t> computed(expr_count, 0);
        uintlen_t cur = g.entries[g_div.mod(rng(), g.entries.size(), seed)];
        for (uintlen_t step = 0; step < 48; ++step) {
          for (uintlen_t e = 0; e < expr_count; ++e)
            if (k_ins.count({cur, e}))
              computed[e] = 1;
          for (uintlen_t e = 0; e < expr_count; ++e)
            if (antloc[cur][e]) {
              if (k_del.count({cur, e}) && !computed[e])
                fail("lcm-delete-uncovered", seed);
              computed[e] = 1;
            }
          for (uintlen_t e = 0; e < expr_count; ++e)
            if (!transp[cur][e])
              computed[e] = 0;
          if (g.succs[cur].empty())
            break;
          cur = g.succs[cur][g_div.mod(rng(), g.succs[cur].size(), seed)];
        }
        g_checks++;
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
inline int run_test_graph_fuzz_lcm_s14_lazy_code_motion(int argc, char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s14_lazy_code_motion",
      [](fn::fuzz_state_t &st) { fn::s14_lazy_code_motion(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
