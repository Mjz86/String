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

// the s43 round of the graph fuzz campaign .
// part of the split of the graph_fuzz monolith ( session 10 ) ;
// a proper standalone header since the independence round : the
// section carries its own includes ( the shared fuzz harness and
// the std headers it uses ) ; ../graph_fuzz.hpp still pulls every
// section in the monolith order .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_ssa_debug_s43_debug_remap_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_ssa_debug_s43_debug_remap_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_state.hpp"
#include <cstdint>
#include <cstdio>
#include <vector>

namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s43_debug_remap(fuzz_state_t &st) {
  [[maybe_unused]] auto &rng = st.rng;
  [[maybe_unused]] const uint64_t seed = st.seed;
  [[maybe_unused]] auto &c = st.c;
  [[maybe_unused]] auto &f = st.c.func;
  [[maybe_unused]] const uintlen_t n = st.n;
  [[maybe_unused]] const uintlen_t first_entry = st.first_entry;
  [[maybe_unused]] auto &ref = st.ref;
  [[maybe_unused]] auto &rr = st.rr;
  std::printf("  [s43]\n");
  {
    // 43. the debug remap round : remap_source_ids ( the compaction map ,
    //     the survivor order , the -1 verdicts ) and remap_debug_source_refs
    //     ( the mapped / dangling streams carrying the row ids ) against
    //     the brute bookkeeping .
    {
      const uintlen_t sc = uintlen_t(2 + g_div.mod(rng(), 20, seed));
      std::vector<uint8_t> keep(sc);
      for (uintlen_t i = 0; i < sc; ++i)
        keep[i] = uint8_t(g_div.mod(rng(), 4, seed) != 0);
      std::vector<uintlen_t> got{};
      const uintlen_t survivors = remap_source_ids<pi_version_v>(
          sc, [&](uintlen_t o) noexcept { return !!keep[o]; },
          [&](uintlen_t o, uintlen_t nw) noexcept {
            got.push_back(o);
            got.push_back(nw);
          });
      std::vector<uintlen_t> want{};
      uintlen_t want_survivors{};
      for (uintlen_t o = 0; o < sc; ++o) {
        if (keep[o]) {
          want.push_back(o);
          want.push_back(want_survivors);
          want_survivors++;
        } else {
          want.push_back(o);
          want.push_back(uintlen_t(-1));
        }
      }
      if (survivors != want_survivors || got != want)
        fail("remap-source-ids", seed);
      g_checks++;
      // the debug row remap
      const uintlen_t mc = uintlen_t(2 + g_div.mod(rng(), 12, seed));
      std::vector<uintlen_t> new_of_old(mc);
      for (uintlen_t i = 0; i < mc; ++i)
        new_of_old[i] = g_div.mod(rng(), 4, seed)
                            ? uintlen_t(g_div.mod(rng(), sc, seed))
                            : uintlen_t(-1);
      const uintlen_t rc = uintlen_t(2 + g_div.mod(rng(), 16, seed));
      std::vector<uintlen_t> refs(rc);
      for (uintlen_t i = 0; i < rc; ++i)
        refs[i] = uintlen_t(g_div.mod(rng(), mc, seed));
      std::vector<uintlen_t> mapped{};
      std::vector<uintlen_t> deleted{};
      const uintlen_t dangling = remap_debug_source_refs<pi_version_v>(
          refs, new_of_old,
          [&](uintlen_t row, uintlen_t old_s, uintlen_t new_s) noexcept {
            mapped.push_back(row);
            mapped.push_back(old_s);
            mapped.push_back(new_s);
          },
          [&](uintlen_t row, uintlen_t old_s) noexcept {
            deleted.push_back(row);
            deleted.push_back(old_s);
          });
      std::vector<uintlen_t> want_mapped{};
      std::vector<uintlen_t> want_deleted{};
      uintlen_t want_dangling{};
      for (uintlen_t row = 0; row < rc; ++row) {
        const uintlen_t old_s = refs[row];
        const uintlen_t new_s = new_of_old[old_s];
        if (new_s == uintlen_t(-1)) {
          want_dangling++;
          want_deleted.push_back(row);
          want_deleted.push_back(old_s);
        } else {
          want_mapped.push_back(row);
          want_mapped.push_back(old_s);
          want_mapped.push_back(new_s);
        }
      }
      if (dangling != want_dangling || mapped != want_mapped ||
          deleted != want_deleted)
        fail("remap-debug-refs", seed);
      g_checks++;
    }
  }
}

} // namespace fuzz_ns
} // namespace graph_fuzz_detail_ns
} // namespace mjz::graph_ns::test_ns

#endif
