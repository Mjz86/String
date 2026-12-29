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

// the s15 round of the graph fuzz campaign .
// part of the split of the graph_fuzz monolith ( session 10 ) ;
// a proper standalone header since the independence round : the
// section carries its own includes ( the shared fuzz harness and
// the std headers it uses ) ; ../graph_fuzz.hpp still pulls every
// section in the monolith order .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_cd_s15_control_dependence_adce_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_cd_s15_control_dependence_adce_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_graph_gen.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s15_control_dependence_adce(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  MJZ_MAYBE_UNUSED const uintlen_t n = st.n;
  MJZ_MAYBE_UNUSED const uintlen_t first_entry = st.first_entry;
  MJZ_MAYBE_UNUSED auto &ref = st.ref;
  MJZ_MAYBE_UNUSED auto &rr = st.rr;
  std::printf("  [s15]\n");
  {
    // 15. control dependence vs the brute pdom definition + the adce flood vs
    // the brute fixpoint .
    {
      fuzz_graph_t g = make_fuzz_graph(rng, seed, 2, 9, 3);
      std::vector<uintlen_t> exits{};
      for (uintlen_t b = 0; b < g.n; ++b)
        if (g.succs[b].empty())
          exits.push_back(b);
      if (!exits.empty()) {
        auto pdoms = calculate_post_dominators_from_exits<pi_version_v>(
            exits, g.succs_f);
        pdoms.resize(g.n); // drop the synthetic root
        auto cdf =
            make_control_dependence_forest<pi_version_v>(pdoms, g.succs_f);
        // the tree convention oracle : the ancestor sets of the given pdom
        // forest . c depends on b iff some succ s of b has c at or above it
        // and b itself does not ( the - 1 blocks control nothing : they sit
        // under no exit ) .
        std::vector<std::set<uintlen_t>> ancestors(g.n);
        for (uintlen_t x = 0; x < g.n; ++x) {
          uintlen_t walk = pdoms[x];
          while (walk != uintlen_t(-1) && walk != x) {
            ancestors[x].insert(walk);
            const uintlen_t next = pdoms[walk];
            if (next == walk)
              break;
            walk = next;
          }
        }
        auto tree_pdom = [&](uintlen_t ctrl, uintlen_t x) noexcept {
          if (pdoms[x] == uintlen_t(-1))
            return false;
          return ctrl == x || ancestors[x].count(ctrl);
        };
        for (uintlen_t branch = 0; branch < g.n; ++branch)
          for (uintlen_t ctrl = 0; ctrl < g.n; ++ctrl) {
            bool want = false;
            if (ctrl != branch && pdoms[ctrl] != uintlen_t(-1))
              for (uintlen_t s : g.succs[branch])
                if (pdoms[s] != uintlen_t(-1) && tree_pdom(ctrl, s) &&
                    !tree_pdom(ctrl, branch)) {
                  want = true;
                  break;
                }
            const bool have = std::ranges::find(cdf.range()[ctrl], branch) !=
                              cdf.range()[ctrl].end();
            if (want != have) {
              fail("control-dependence", seed);
              if (g_dump_cd) {
                std::printf("CD-DIFF c=%llu branch=%llu want=%d have=%d\n",
                            (unsigned long long)ctrl,
                            (unsigned long long)branch, want, have);
                std::printf("n=%llu entries:", (unsigned long long)g.n);
                for (auto e : g.entries)
                  std::printf(" %llu", (unsigned long long)e);
                std::printf("\nsuccs:\n");
                for (uintlen_t b = 0; b < g.n; b++) {
                  std::printf("  %llu ->", (unsigned long long)b);
                  for (auto s : g.succs[b])
                    std::printf(" %llu", (unsigned long long)s);
                  std::printf("\n");
                }
                std::printf("pdoms:");
                for (uintlen_t b = 0; b < g.n; b++)
                  std::printf(" %lld", (long long)pdoms[b]);
                std::printf("\ncdf rows:\n");
                for (uintlen_t b = 0; b < g.n; b++) {
                  std::printf("  %llu :", (unsigned long long)b);
                  for (auto x : cdf.range()[b])
                    std::printf(" %llu", (unsigned long long)x);
                  std::printf("\n");
                }
              }
              break;
            }
            g_checks++;
          }
        // the adce flood : a branch lives iff it controls a live or observable
        // block ( the brute fixpoint ) .
        std::vector<uint8_t> obs(g.n, 0);
        for (uintlen_t b = 0; b < g.n; ++b)
          obs[b] = uint8_t(g_div.mod(rng(), 100, seed) < 25);
        std::vector<uintlen_t> live_cb =
            calculate_live_control_dependences<pi_version_v>(
                cdf, [&](uintlen_t b) noexcept { return !!obs[b]; });
        std::vector<uint8_t> live(g.n, 0);
        for (bool changed = true; changed;) {
          changed = false;
          for (uintlen_t b = 0; b < g.n; ++b)
            for (uintlen_t ctrl = 0; ctrl < g.n; ++ctrl)
              if ((obs[ctrl] || live[ctrl]) &&
                  std::ranges::find(cdf.range()[ctrl], b) !=
                      cdf.range()[ctrl].end() &&
                  !live[b]) {
                live[b] = 1;
                changed = true;
              }
        }
        std::vector<uintlen_t> want_live{};
        for (uintlen_t b = 0; b < g.n; ++b)
          if (live[b])
            want_live.push_back(b);
        if (live_cb != want_live)
          fail("adce-flood", seed);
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
inline int run_test_graph_fuzz_cd_s15_control_dependence_adce(int argc,
                                                              char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s15_control_dependence_adce",
      [](fn::fuzz_state_t &st) { fn::s15_control_dependence_adce(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
