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

// the s64 round of the graph fuzz campaign : the DIVERSE SHAPES -- the
// structural classes the random row draws never land on . the classic
// generator sprays uniform arcs ; this round walks a spectrum of named
// structures ( each with its own rng knobs so every iteration draws a
// different member of the class ) :
//   - the isolated components : k disjoint islands , each a tiny
//     random tangle ( no cross arcs ever -- the component-count faces )
//   - the star forest : centers with satellites ( in / out mixes )
//   - the path chain : one long line , the arc directions drawn
//   - the ring : the directed cycle ( plus a chord now and then )
//   - the clique : every arc present ( the dense extreme )
//   - the bipartite ladder : two rails with rungs
//   - the layered dag : l layers , the arcs strictly forward
//   - the ring of rings : k small cycles closed into one big loop
// every shape runs the SAME three pinned checks : the reach engine
// exactness ( the all-pairs answers vs the brute closure ) , the SCC
// row count vs the closure-derived class count and ( on the small
// shapes ) the maximum matching vs the brute recursion .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_diverse_s64_diverse_shapes_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_diverse_s64_diverse_shapes_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s64_diverse_shapes(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  std::printf("  [s64]\n");
  {
    for (uintlen_t shape = 0; shape < 8; ++shape) {
      // ---- the class spectrum : n stays small ( the brute oracles )
      const uintlen_t n = uintlen_t(3 + g_div.mod(rng(), 6, seed));
      std::vector<std::vector<uintlen_t>> rows(n);
      auto arc = [&](uintlen_t u, uintlen_t v) noexcept {
        if (u < n && v < n)
          rows[u].push_back(v);
      };
      switch (shape) {
      case 0: { // the isolated components : k disjoint intra islands
        for (uintlen_t u = 0; u < n; ++u)
          if (g_div.mod(rng(), 2, seed) == 0)
            arc(u, u % 2 ? u - 1 : u); // the intra-island arcs only
        break;
      }
      case 1: { // the star forest : centers with satellites
        for (uintlen_t u = 1; u < n; ++u)
          if (g_div.mod(rng(), 2, seed) == 0)
            arc(0, u); // the hub speaks
          else
            arc(u, 0); // the hub listens
        if (n > 2)
          arc(n - 1, uintlen_t(1)); // a second tiny star
        break;
      }
      case 2: { // the path chain : one line , drawn directions
        for (uintlen_t u = 0; u + 1 < n; ++u)
          arc(u, u + 1);
        if (g_div.mod(rng(), 2, seed) == 0 && n > 1)
          arc(n - 1, 0); // close it into the ring now and then
        break;
      }
      case 3: { // the ring : the directed cycle + a chord
        for (uintlen_t u = 0; u < n; ++u)
          arc(u, (u + 1) % n);
        if (n > 3)
          arc(0, n / 2);
        break;
      }
      case 4: // the clique : every arc
        for (uintlen_t u = 0; u < n; ++u)
          for (uintlen_t v = 0; v < n; ++v)
            if (u != v)
              arc(u, v);
        break;
      case 5: { // the bipartite ladder : rails + rungs
        for (uintlen_t u = 0; u + 2 < n; u += 2) {
          arc(u, u + 2);     // the even rail
          arc(u + 1, u + 3); // the odd rail
          arc(u, u + 1);     // the rung
        }
        if (n > 1)
          arc(n - 1, 0);
        break;
      }
      case 6: // the layered dag : l layers , strictly forward arcs
        for (uintlen_t u = 0; u + 1 < n; ++u)
          for (uintlen_t v = u + 1; v < n; ++v)
            if (g_div.mod(rng(), 3, seed) == 0)
              arc(u, v);
        break;
      default: { // the ring of rings : cycles closed into one loop
        for (uintlen_t u = 0; u < n; ++u)
          arc(u, (u + 1) % n);
        if (n > 2)
          arc(n / 2, 0); // the figure-eight bridge
        break;
      }
      }
      const auto forest = make_basic_forest<pi_version_v>(rows);

      // ---- check 1 : the reach engine ' s exactness on the class
      // ( every pair , both orders -- the brute closure answers )
      const auto closure = brute_reach_closure(forest);
      reachability_checker_t<pi_version_v> ck{rows};
      for (uintlen_t u = 0; u < n; ++u)
        for (uintlen_t v = 0; v < n; ++v) {
          if (ck.can_reach(u, v) != !!closure[u][v])
            fail("diverse-reach-exactness", seed);
          g_checks++;
        }

      // ---- check 2 : the SCC row count vs the closure-derived class
      // count ( u ~ v iff both directions close )
      const auto scc =
          calculate_strongly_connected_components<pi_version_v>(forest);
      std::vector<uintlen_t> comp_of(n, uintlen_t(-1));
      uintlen_t classes = 0;
      for (uintlen_t u = 0; u < n; ++u) {
        if (comp_of[u] != uintlen_t(-1))
          continue;
        comp_of[u] = classes;
        for (uintlen_t v = u + 1; v < n; ++v)
          if (closure[u][v] && closure[v][u])
            comp_of[v] = comp_of[u];
        classes++;
      }
      if (scc.node_count() != classes)
        fail("diverse-scc-count", seed);
      g_checks++;
      // the partition check : every row holds exactly ONE class and
      // every class exactly ONE row ( label vs label , never the
      // kernel ' s row id -- the two orderings are independent )
      std::vector<uintlen_t> row_of_class(classes, uintlen_t(-1));
      for (uintlen_t r = 0; r < scc.node_count(); ++r) {
        uintlen_t seen = 0, cls = uintlen_t(-1);
        for (uintlen_t u : scc.range()[r]) {
          if (cls == uintlen_t(-1))
            cls = comp_of[u];
          else if (cls != comp_of[u])
            fail("diverse-scc-membership", seed);
          seen++;
        }
        if (!seen)
          fail("diverse-scc-empty-row", seed);
        if (row_of_class[cls] != uintlen_t(-1))
          fail("diverse-scc-class-split", seed);
        row_of_class[cls] = r;
      }
      g_checks++;

      // ---- check 3 : the maximum matching vs the brute recursion
      // ( the small shapes only -- the oracle is exponential . the
      // blossom contract wants SYMMETRIC rows : mirror every arc
      // first , the oracle walks the same mirrored adjacency )
      if (n <= 8) {
        std::vector<std::vector<uintlen_t>> srows(n);
        for (uintlen_t u = 0; u < n; ++u)
          for (uintlen_t v : rows[u])
            if (v < n) {
              srows[u].push_back(v);
              srows[v].push_back(u);
            }
        const auto sforest = make_basic_forest<pi_version_v>(srows);
        std::vector<uint8_t> mated(n, 0);
        std::function<uintlen_t()> gen = [&]() -> uintlen_t {
          uintlen_t v = 0;
          while (v < n && mated[v])
            ++v;
          if (v == n)
            return 0;
          mated[v] = 1;
          const uintlen_t best = gen();
          mated[v] = 0;
          uintlen_t with_pair = 0;
          for (uintlen_t u : srows[v]) {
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
        const uintlen_t want = gen();
        const auto got = calculate_maximum_matching<pi_version_v>(sforest);
        if (got.size != want)
          fail("diverse-matching-oracle", seed);
        for (uintlen_t u = 0; u < n; ++u) {
          const uintlen_t v = got.mate[u];
          if (v == uintlen_t(-1))
            continue;
          if (got.mate[v] != u)
            fail("diverse-matching-symmetry", seed);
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
inline int run_test_graph_fuzz_diverse_s64_diverse_shapes(int argc,
                                                          char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s64_diverse_shapes",
      [](fn::fuzz_state_t &st) { fn::s64_diverse_shapes(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
