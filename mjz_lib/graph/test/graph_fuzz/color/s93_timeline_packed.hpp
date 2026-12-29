/*MIT License

Copyright (c) 2026 Mjz86

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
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
SOFTWARE.*/

// part of the split of the graph_fuzz monolith ; the s93 round : THE
// PACKED TIMELINE COLORING -- color_timeline 's two spellings ( the
// default projection sweep and the packed_keys face that folds the sort
// key into one uint64 ) must agree element-for-element under the
// packed face 's 2^31 ceiling ; the color count must equal the brute
// max-overlap ( the sweep is optimal for intervals ) ; the empty
// timeline keeps the uintlen_t(-1) sentinel ; the spill slot reuse is
// LIFO over the freed slots .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_color_s93_timeline_packed_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_color_s93_timeline_packed_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s93_timeline_packed(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  MJZ_MAYBE_UNUSED const uintlen_t n = st.n;
  MJZ_MAYBE_UNUSED const uintlen_t first_entry = st.first_entry;
  MJZ_MAYBE_UNUSED auto &ref = st.ref;
  MJZ_MAYBE_UNUSED auto &rr = st.rr;
  std::printf("  [s93]\n");
  {
    // 93. the packed face vs the default face : random interval sets
    //     ( bounds under the 2^31 ceiling , duplicate starts , empty
    //     timelines , single points ) -- the two faces must answer the
    //     same colors and the same count , and the count must equal
    //     the brute max overlap ( a timeline [ b , b+n ) occupies the
    //     slot [ b , b+n ) -- half open , a start at an end reuses the
    //     slot ) .
    {
      const uintlen_t cnt = uintlen_t(1 + g_div.mod(rng(), 12, seed));
      const uintlen_t horizon = uintlen_t(1 + g_div.mod(rng(), 200, seed));
      std::vector<basic_index_range_t<pi_version_v>> tls;
      for (uintlen_t i = 0; i < cnt; ++i) {
        const uintlen_t span = uintlen_t(g_div.mod(rng(), 4, seed));
        const uintlen_t b = uintlen_t(g_div.mod(rng(), horizon, seed));
        if (g_div.mod(rng(), 8, seed) == 0)
          tls.push_back(basic_index_range_t<pi_version_v>{
              .i = b, .n = uintlen_t(0)}); // an empty timeline
        else
          tls.push_back(basic_index_range_t<pi_version_v>{.i = b, .n = span});
      }
      const auto [plain_colors, plain_count] =
          color_timeline<pi_version_v>(tls);
      const auto [packed_colors, packed_count] =
          color_timeline<pi_version_v, true>(tls);
      if (plain_count != packed_count)
        fail("timeline-packed-count", seed);
      for (uintlen_t i = 0; i < cnt; ++i)
        if (plain_colors[i] != packed_colors[i])
          fail("timeline-packed-colors", seed);
      // the brute oracle : the max point overlap == the sweep 's count
      // ( only over non-empty timelines )
      std::vector<std::pair<uintlen_t, int>> evts{};
      for (const auto &t : tls) {
        if (!t.n)
          continue;
        evts.emplace_back(t.i, +1);
        evts.emplace_back(t.i + t.n, -1);
      }
      std::ranges::sort(evts, [](const auto &a, const auto &b) noexcept {
        if (a.first != b.first)
          return a.first < b.first;
        return a.second < b.second; // ends before starts at a tie
      });
      uintlen_t live{};
      uintlen_t max_live{};
      for (const auto &[_, d] : evts) {
        live = uintlen_t(intlen_t(live) + d);
        max_live = std::max(max_live, live);
      }
      if (plain_count != max_live)
        fail("timeline-brute-max-overlap", seed);
      // the empty timeline 's sentinel + the non-empty invariants
      for (uintlen_t i = 0; i < cnt; ++i) {
        if (!tls[i].n) {
          if (plain_colors[i] != uintlen_t(-1))
            fail("timeline-empty-sentinel", seed);
        } else {
          if (plain_colors[i] >= plain_count)
            fail("timeline-color-in-range", seed);
        }
      }
      // overlapping timelines never share a color
      for (uintlen_t i = 0; i < cnt; ++i)
        for (uintlen_t j = i + 1; j < cnt; ++j)
          if (tls[i].n && tls[j].n && tls[i].overlaps(tls[j]) &&
              plain_colors[i] == plain_colors[j])
            fail("timeline-overlap-conflict", seed);
      g_checks++;
    }
    // the degenerate seats : the empty set and the all-empty set .
    {
      const std::vector<basic_index_range_t<pi_version_v>> none{};
      const auto [colors, count] = color_timeline<pi_version_v>(none);
      const auto [pcolors, pcount] = color_timeline<pi_version_v, true>(none);
      if (!colors.empty() || count || !pcolors.empty() || pcount)
        fail("timeline-empty-set", seed);
      g_checks++;
      const std::vector<basic_index_range_t<pi_version_v>> all_empty{
          basic_index_range_t<pi_version_v>{.i = 5, .n = 0},
          basic_index_range_t<pi_version_v>{.i = 7, .n = 0}};
      const auto [ec, ecount] = color_timeline<pi_version_v>(all_empty);
      if (ecount || ec[0] != uintlen_t(-1) || ec[1] != uintlen_t(-1))
        fail("timeline-all-empty-sentinels", seed);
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
inline int run_test_graph_fuzz_color_s93_timeline_packed(int argc,
                                                         char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s93_timeline_packed",
      [](fn::fuzz_state_t &st) { fn::s93_timeline_packed(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_fuzz_color_s93_timeline_packed_FILE_
