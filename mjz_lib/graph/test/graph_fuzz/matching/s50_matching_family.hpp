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
SOFTWARE.
*/

// the s50 round of the graph fuzz campaign : the matching family --
// Hopcroft-Karp and Kuhn against the exact recursive bipartite
// oracle , the Konig vertex cover ( its size must equal the matching
// and it must cover every edge ) , and Edmonds ' blossoms against
// the exact recursive general-matching oracle ( the symmetric-mate
// validity checked too ) .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_matching_s50_matching_family_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_matching_s50_matching_family_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s50_matching_family(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  std::printf("  [s50]\n");
  {
    // ---- the bipartite face : left rows over a right space
    const uintlen_t nl = uintlen_t(1 + g_div.mod(rng(), 6, seed));
    const uintlen_t nr = uintlen_t(1 + g_div.mod(rng(), 6, seed));
    std::vector<std::vector<uintlen_t>> lrows(nl);
    for (uintlen_t l = 0; l < nl; ++l) {
      const uintlen_t deg = uintlen_t(g_div.mod(rng(), 4, seed));
      for (uintlen_t k = 0; k < deg; ++k)
        lrows[l].push_back(uintlen_t(g_div.mod(rng(), nr, seed)));
    }
    // the exact recursive bipartite oracle : match the first
    // unmatched left to each candidate right in its row , or skip it
    std::vector<uint8_t> rused(nr, 0);
    std::function<uintlen_t(uintlen_t)> bip = [&](uintlen_t li) -> uintlen_t {
      if (li >= nl)
        return 0;
      // skip this left
      uintlen_t best = bip(li + 1);
      for (uintlen_t r : lrows[li]) {
        if (rused[r])
          continue;
        rused[r] = 1;
        const uintlen_t sub = 1 + bip(li + 1);
        rused[r] = 0;
        if (sub > best)
          best = sub;
      }
      return best;
    };
    const uintlen_t brute = bip(0);
    const auto hk =
        calculate_maximum_bipartite_matching<pi_version_v>(lrows, nr);
    const auto ku =
        calculate_maximum_bipartite_matching_kuhn<pi_version_v>(lrows, nr);
    if (hk.size != brute || ku.size != brute)
      fail("bipartite-size-vs-brute", seed);
    // the matchings are valid : distinct rights , in-row choices
    {
      bool ok = true;
      std::vector<uint8_t> seen(nr, 0);
      for (uintlen_t l = 0; l < nl && ok; ++l) {
        const uintlen_t r = hk.right_of_left[l];
        if (r == uintlen_t(-1))
          continue;
        if (r >= nr || seen[r])
          ok = false;
        else {
          seen[r] = 1;
          ok = std::find(lrows[l].begin(), lrows[l].end(), r) != lrows[l].end();
        }
      }
      if (!ok)
        fail("bipartite-matching-valid", seed);
    }
    g_checks++;
    // ---- the Konig cover : size == matching , covers every edge
    {
      const auto cov =
          calculate_bipartite_minimum_vertex_cover<pi_version_v>(lrows, nr, hk);
      uintlen_t csize = 0;
      for (uintlen_t l = 0; l < nl; ++l)
        csize += cov[l] ? 1 : 0;
      for (uintlen_t r = 0; r < nr; ++r)
        csize += cov[nl + r] ? 1 : 0;
      if (csize != hk.size)
        fail("konig-cover-size", seed);
      for (uintlen_t l = 0; l < nl; ++l)
        for (uintlen_t r : lrows[l])
          if (!cov[l] && !cov[nl + r])
            fail("konig-cover-misses-edge", seed);
      g_checks++;
    }
    // ---- the general face : blossoms vs the exact recursion
    {
      const uintlen_t n = uintlen_t(2 + g_div.mod(rng(), 6, seed));
      std::vector<std::vector<uintlen_t>> rows(n);
      for (uintlen_t u = 0; u < n; ++u) {
        const uintlen_t deg = uintlen_t(g_div.mod(rng(), 4, seed));
        for (uintlen_t k = 0; k < deg; ++k) {
          const uintlen_t v = uintlen_t(g_div.mod(rng(), n, seed));
          if (v != u)
            rows[u].push_back(v);
        }
      }
      // the symmetric view : arc u->v implies v->u ( every undirected
      // edge in both rows -- the blossom contract )
      std::vector<std::vector<uintlen_t>> undir(n);
      {
        std::vector<std::vector<uint8_t>> adj(n, std::vector<uint8_t>(n, 0));
        for (uintlen_t u = 0; u < n; ++u)
          for (uintlen_t v : rows[u])
            if (v < n) {
              adj[u][v] = 1;
              adj[v][u] = 1;
            }
        for (uintlen_t u = 0; u < n; ++u)
          for (uintlen_t v = 0; v < n; ++v)
            if (adj[u][v])
              undir[u].push_back(v);
      }
      // the exact recursive general-matching oracle : the lowest
      // unmatched vertex either stays unmatched or pairs with each
      // unmatched neighbor
      std::vector<uint8_t> mated(n, 0);
      std::function<uintlen_t()> gen = [&]() -> uintlen_t {
        uintlen_t v = 0;
        while (v < n && mated[v])
          ++v;
        if (v == n)
          return 0;
        mated[v] = 1;
        const uintlen_t best = gen(); // v unmatched
        mated[v] = 0;
        uintlen_t with_pair = 0;
        for (uintlen_t u : undir[v]) {
          if (mated[u] || u == v)
            continue;
          mated[u] = 1;
          mated[v] = 1;
          const uintlen_t sub = 1 + gen();
          mated[u] = 0;
          mated[v] = 0;
          if (sub > with_pair)
            with_pair = sub;
        }
        return best > with_pair ? best : with_pair;
      };
      const uintlen_t brute_g = gen();
      auto g = make_basic_forest<pi_version_v>(undir);
      const auto bm = calculate_maximum_matching<pi_version_v>(g);
      if (bm.size != brute_g)
        fail("blossom-size-vs-brute", seed);
      // the mate table is a valid matching : symmetric , no self
      {
        bool ok = bm.mate.size() == n;
        for (uintlen_t u = 0; u < n && ok; ++u) {
          const uintlen_t m = bm.mate[u];
          ok = m == uintlen_t(-1) ||
               (m < n && m != u && bm.mate[m] == u &&
                std::find(undir[u].begin(), undir[u].end(), m) !=
                    undir[u].end());
        }
        if (!ok)
          fail("blossom-mate-valid", seed);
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
inline int run_test_graph_fuzz_matching_s50_matching_family(int argc,
                                                            char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s50_matching_family",
      [](fn::fuzz_state_t &st) { fn::s50_matching_family(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
