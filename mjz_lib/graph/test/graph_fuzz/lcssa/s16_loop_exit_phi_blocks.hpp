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

// the s16 round of the graph fuzz campaign .
// part of the split of the graph_fuzz monolith ( session 10 ) ;
// a proper standalone header since the independence round : the
// section carries its own includes ( the shared fuzz harness and
// the std headers it uses ) ; ../graph_fuzz.hpp still pulls every
// section in the monolith order .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_lcssa_s16_loop_exit_phi_blocks_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_lcssa_s16_loop_exit_phi_blocks_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_graph_gen.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s16_loop_exit_phi_blocks(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  MJZ_MAYBE_UNUSED const uintlen_t n = st.n;
  MJZ_MAYBE_UNUSED const uintlen_t first_entry = st.first_entry;
  MJZ_MAYBE_UNUSED auto &ref = st.ref;
  MJZ_MAYBE_UNUSED auto &rr = st.rr;
  std::printf("  [s16]\n");
  {
    // 16. the loop exit phi layer : every out of loop block reachable from
    // the loop is dominated by a phi block ( the Cytron placement property ) .
    {
      fuzz_graph_t g = make_fuzz_graph(rng, seed, 3, 10, 3);
      std::vector<uint8_t> in_loop(g.n, 0);
      for (uintlen_t b = 0; b < g.n; ++b)
        in_loop[b] = uint8_t(g_div.mod(rng(), 100, seed) < 40);
      if (uintlen_t(std::count(in_loop.begin(), in_loop.end(), 1)) &&
          uintlen_t(std::count(in_loop.begin(), in_loop.end(), 0))) {
        auto idoms = calculate_dominators_from_entries<pi_version_v>(g.entries,
                                                                     g.succs_f);
        idoms.resize(g.n);
        auto df = calculate_dominance_frontiers_given_dominators<pi_version_v>(
            idoms, g.preds_f);
        auto phis = calculate_loop_exit_phi_blocks<pi_version_v>(
            df, g.preds_f, [&](uintlen_t b) noexcept { return !!in_loop[b]; });
        for (uintlen_t p : phis)
          if (in_loop[p])
            fail("lcssa-in-loop-phi", seed);
        // the blocks reachable from the loop , outside it , must be dominated
        // by a phi block ( brute : removing the dominator makes them
        // unreachable from the entries ) .
        std::vector<uint8_t> reach(g.n, 0);
        std::vector<uintlen_t> stack{};
        for (uintlen_t b = 0; b < g.n; ++b)
          if (in_loop[b]) {
            reach[b] = 1;
            stack.push_back(b);
          }
        while (!stack.empty()) {
          const uintlen_t b = stack.back();
          stack.pop_back();
          for (uintlen_t s : g.succs[b])
            if (!reach[s]) {
              reach[s] = 1;
              stack.push_back(s);
            }
        }
        auto dom_by = [&](uintlen_t dom, uintlen_t u) noexcept {
          std::vector<uint8_t> seen(g.n, 0);
          std::vector<uintlen_t> work(g.entries);
          for (auto e : g.entries)
            seen[e] = 1;
          while (!work.empty()) {
            const uintlen_t b = work.back();
            work.pop_back();
            if (b == dom)
              continue;
            if (b == u)
              return false;
            for (uintlen_t s : g.succs[b])
              if (!seen[s]) {
                seen[s] = 1;
                work.push_back(s);
              }
          }
          return true;
        };
        for (uintlen_t u = 0; u < g.n; ++u) {
          if (!reach[u] || in_loop[u])
            continue;
          bool dominated = false;
          for (uintlen_t p : phis)
            if (dom_by(p, u)) {
              dominated = true;
              break;
            }
          if (!dominated)
            fail("lcssa-use-undominated", seed);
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
inline int run_test_graph_fuzz_lcssa_s16_loop_exit_phi_blocks(int argc,
                                                              char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s16_loop_exit_phi_blocks",
      [](fn::fuzz_state_t &st) { fn::s16_loop_exit_phi_blocks(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
