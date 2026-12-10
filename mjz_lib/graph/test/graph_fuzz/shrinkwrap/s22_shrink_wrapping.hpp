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

// the s22 round of the graph fuzz campaign .
// part of the split of the graph_fuzz monolith ( session 10 ) ;
// a proper standalone header since the independence round : the
// section carries its own includes ( the shared fuzz harness and
// the std headers it uses ) ; ../graph_fuzz.hpp still pulls every
// section in the monolith order .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_shrinkwrap_s22_shrink_wrapping_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_shrinkwrap_s22_shrink_wrapping_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_graph_gen.hpp"
#include "../fuzz_state.hpp"
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <ranges>
#include <tuple>
#include <utility>
#include <vector>

namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s22_shrink_wrapping(fuzz_state_t &st) {
  [[maybe_unused]] auto &rng = st.rng;
  [[maybe_unused]] const uint64_t seed = st.seed;
  [[maybe_unused]] auto &c = st.c;
  [[maybe_unused]] auto &f = st.c.func;
  [[maybe_unused]] const uintlen_t n = st.n;
  [[maybe_unused]] const uintlen_t first_entry = st.first_entry;
  [[maybe_unused]] auto &ref = st.ref;
  [[maybe_unused]] auto &rr = st.rr;
  std::printf("  [s22]\n");
  {
    // 22. the shrink wrapping : every walked path saves , uses , restores and
    // clobbers in exactly that order ( the hold accounting ) .
    {
      fuzz_graph_t g = make_fuzz_graph(rng, seed, 2, 9, 3);
      const uintlen_t resource_count = uintlen_t(1 + g_div.mod(rng(), 3, seed));
      std::vector<std::vector<uint8_t>> used(g.n), clobbered(g.n);
      for (uintlen_t b = 0; b < g.n; ++b) {
        used[b].resize(resource_count);
        clobbered[b].resize(resource_count);
        for (uintlen_t r = 0; r < resource_count; ++r) {
          used[b][r] = uint8_t(g_div.mod(rng(), 100, seed) < 30);
          clobbered[b][r] = uint8_t(g_div.mod(rng(), 100, seed) < 15);
        }
      }
      std::vector<std::pair<uintlen_t, uintlen_t>> saves{}, restores{};
      std::vector<std::pair<uintlen_t, uintlen_t>> entry_restores{};
      std::ignore = calculate_shrink_wrapping<pi_version_v>(
          g.succs_f, g.preds_f, g.entries, resource_count,
          [&](uintlen_t b, uintlen_t r) noexcept { return !!used[b][r]; },
          [&](uintlen_t b, uintlen_t r) noexcept { return !!clobbered[b][r]; },
          [&](uintlen_t b, uintlen_t r) noexcept {
            saves.push_back({b, r});
          },
          [&](uintlen_t b, uintlen_t r, bool at_entry) noexcept {
            (at_entry ? entry_restores : restores).push_back({b, r});
          });
      auto save_of = [&](uintlen_t b, uintlen_t r) noexcept {
        return std::ranges::find(saves, std::pair{b, r}) != saves.end();
      };
      auto restore_of = [&](uintlen_t b, uintlen_t r) noexcept {
        return std::ranges::find(restores, std::pair{b, r}) != restores.end();
      };
      auto entry_restore_of = [&](uintlen_t b, uintlen_t r) noexcept {
        return std::ranges::find(entry_restores, std::pair{b, r}) !=
               entry_restores.end();
      };
      // the walk : the guards make saves and restores idempotent ; the two
      // hard rules are every use held and every clobber unheld , and no
      // block order at the exits ( the leak rule ) .
      for (uintlen_t walk = 0; walk < 24; ++walk) {
        std::vector<uint8_t> held(resource_count, 0);
        uintlen_t cur = g.entries[g_div.mod(rng(), g.entries.size(), seed)];
        for (uintlen_t step = 0; step < 48; ++step) {
          for (uintlen_t r = 0; r < resource_count; ++r) {
            if (entry_restore_of(cur, r))
              held[r] = 0; // guarded pop
            if (save_of(cur, r))
              held[r] = 1; // guarded push
            if (used[cur][r] && !held[r])
              fail("shrinkwrap-unheld-use", seed);
            if (restore_of(cur, r))
              held[r] = 0; // guarded pop
            if (clobbered[cur][r] && held[r])
              fail("shrinkwrap-clobber-while-held", seed);
          }
          if (g.succs[cur].empty()) {
            for (uintlen_t r = 0; r < resource_count; ++r)
              if (held[r])
                fail("shrinkwrap-leak", seed);
            break;
          }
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

#endif
