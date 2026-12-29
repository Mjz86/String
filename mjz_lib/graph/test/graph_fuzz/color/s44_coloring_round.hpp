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

// the s44 round of the graph fuzz campaign .
// part of the split of the graph_fuzz monolith ( session 10 ) ;
// a proper standalone header since the independence round : the
// section carries its own includes ( the shared fuzz harness and
// the std headers it uses ) ; ../graph_fuzz.hpp still pulls every
// section in the monolith order .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_color_s44_coloring_round_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_color_s44_coloring_round_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s44_coloring_round(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  MJZ_MAYBE_UNUSED const uintlen_t n = st.n;
  MJZ_MAYBE_UNUSED const uintlen_t first_entry = st.first_entry;
  MJZ_MAYBE_UNUSED auto &ref = st.ref;
  MJZ_MAYBE_UNUSED auto &rr = st.rr;
  std::printf("  [s44]\n");
  {
    // 44. the coloring round : color_graph_greedy_by_order against the
    //     reference first-fit over the same order , color_graph_greedy (
    //     the iota order ) , color_chordal_graph ( the MCS order — the
    //     order is a permutation ) , the timeline colorer ( the packed and
    //     the unpacked key forms answer identically , overlapping
    //     timelines never share a color , empty timelines stay -1 , the
    //     color count covers the max overlap ) .
    {
      const uintlen_t cn = uintlen_t(2 + g_div.mod(rng(), 11, seed));
      std::vector<std::vector<uintlen_t>> adj(cn);
      const uintlen_t pairs = uintlen_t(g_div.mod(rng(), 2 * cn + 2, seed));
      for (uintlen_t k = 0; k < pairs; ++k) {
        const uintlen_t u = uintlen_t(g_div.mod(rng(), cn, seed));
        const uintlen_t v = uintlen_t(g_div.mod(rng(), cn, seed));
        if (u == v)
          continue;
        adj[u].push_back(v);
        adj[v].push_back(u);
      }
      const auto cf = make_basic_forest<pi_version_v>(adj);
      std::vector<uintlen_t> order(cn);
      for (uintlen_t i = 0; i < cn; ++i)
        order[i] = i;
      for (uintlen_t i = 0; i + 1 < cn; ++i) {
        const uintlen_t j = uintlen_t(i + g_div.mod(rng(), cn - i, seed));
        std::swap(order[i], order[j]);
      }
      // the reference first-fit over the given order
      auto first_fit = [&](const std::vector<uintlen_t> &fit_order) noexcept {
        std::vector<uintlen_t> colors(cn, uintlen_t(-1));
        uintlen_t color_count{};
        for (uintlen_t i : fit_order) {
          std::vector<uint8_t> used(color_count + 1, 0);
          for (uintlen_t j : adj[i])
            if (colors[j] != uintlen_t(-1))
              used[colors[j]] = 1;
          uintlen_t pick = color_count;
          for (uintlen_t cc = 0; cc < color_count; ++cc)
            if (!used[cc]) {
              pick = cc;
              break;
            }
          colors[i] = pick;
          color_count = std::max(color_count, pick + 1);
        }
        return std::pair{colors, color_count};
      };
      {
        const auto [wcolors, wcount] = first_fit(order);
        const auto [gcolors, gcount] =
            color_graph_greedy_by_order<pi_version_v>(cf, order);
        if (gcolors != wcolors || gcount != wcount)
          fail("greedy-by-order", seed);
        g_checks++;
      }
      {
        std::vector<uintlen_t> iota_order(cn);
        for (uintlen_t i = 0; i < cn; ++i)
          iota_order[i] = i;
        const auto [wcolors, wcount] = first_fit(iota_order);
        const auto [gcolors, gcount] = color_graph_greedy<pi_version_v>(cf);
        if (gcolors != wcolors || gcount != wcount)
          fail("greedy-iota", seed);
        g_checks++;
      }
      {
        const auto mcs_raw =
            optimize_maximum_cardinality_search_ordering<pi_version_v>(cf);
        const std::vector<uintlen_t> mcs(mcs_raw.begin(), mcs_raw.end());
        std::vector<uint8_t> seen(cn, 0);
        for (uintlen_t o : mcs) {
          if (o >= cn || seen[o])
            fail("mcs-permutation", seed);
          if (o < cn)
            seen[o] = 1;
        }
        for (uintlen_t i = 0; i < cn; ++i)
          if (!seen[i])
            fail("mcs-permutation-count", seed);
        const auto [wcolors, wcount] = first_fit(mcs);
        const auto [gcolors, gcount] = color_chordal_graph<pi_version_v>(cf);
        if (gcolors != wcolors || gcount != wcount)
          fail("chordal-coloring", seed);
        g_checks++;
      }
      // the validity face ( symmetric adjacency , self-loop free )
      {
        const auto [gcolors, gcount] =
            color_graph_greedy_by_order<pi_version_v>(cf, order);
        for (uintlen_t u = 0; u < cn; ++u)
          for (uintlen_t v : adj[u])
            if (gcolors[u] == gcolors[v])
              fail("greedy-validity", seed);
        if (gcount)
          for (uintlen_t col : gcolors)
            if (col != uintlen_t(-1) && col >= gcount)
              fail("greedy-color-range", seed);
        g_checks++;
      }
      // the timeline colorer
      const uintlen_t tcount = uintlen_t(2 + g_div.mod(rng(), 18, seed));
      std::vector<basic_index_range_t<pi_version_v>> tls(tcount);
      for (uintlen_t i = 0; i < tcount; ++i) {
        const uintlen_t beg = uintlen_t(g_div.mod(rng(), 40, seed));
        const uintlen_t len = uintlen_t(g_div.mod(rng(), 9, seed));
        tls[i] = basic_index_range_t<pi_version_v>{.i = beg, .n = len};
      }
      const auto [tc, tcc] = color_timeline<pi_version_v>(tls);
      const auto [tp, tpc] = color_timeline<pi_version_v, true>(tls);
      if (tc != tp || tcc != tpc)
        fail("timeline-packed-unpacked", seed);
      for (uintlen_t i = 0; i < tcount; ++i) {
        if (!tls[i].n) {
          if (tc[i] != uintlen_t(-1))
            fail("timeline-empty", seed);
          continue;
        }
        if (tc[i] == uintlen_t(-1) || tc[i] >= tcc)
          fail("timeline-color-range", seed);
      }
      for (uintlen_t a = 0; a < tcount; ++a)
        for (uintlen_t b = a + 1; b < tcount; ++b) {
          const bool overlap =
              tls[a].i < tls[b].ending() && tls[b].i < tls[a].ending();
          if (overlap && tc[a] == tc[b])
            fail("timeline-overlap", seed);
        }
      // the lower bound : the max simultaneous active timelines
      {
        std::vector<std::pair<uintlen_t, uintlen_t>> evs{};
        for (uintlen_t i = 0; i < tcount; ++i) {
          if (!tls[i].n)
            continue;
          evs.push_back({tls[i].i, 1});
          evs.push_back({tls[i].ending(), 0});
        }
        std::sort(evs.begin(), evs.end(), [](auto &&x, auto &&y) noexcept {
          if (x.first != y.first)
            return x.first < y.first;
          return x.second < y.second;
        });
        uintlen_t active{};
        uintlen_t peak{};
        for (auto &&e : evs) {
          if (e.second)
            active++;
          else
            active--;
          peak = std::max(peak, active);
        }
        if (peak > tcc)
          fail("timeline-lower-bound", seed);
      }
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
inline int run_test_graph_fuzz_color_s44_coloring_round(int argc, char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s44_coloring_round",
      [](fn::fuzz_state_t &st) { fn::s44_coloring_round(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
