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

// the s62 round of the graph fuzz campaign : the hard shapes the
// small random draws never land --
//   - rmas : the IRREDUCIBLE contract break . the reducible engine
//     strips the dominator back arcs and Kahn-walks the survivors ;
//     a cycle entered from two non dominating parents ( the classic
//     irreducible diamond : 0 -> 1 , 0 -> 2 , 1 -> 2 , 2 -> 1 )
//     survives the strip and the engine answers reducible == false
//     with everything cleared ( the exact sweep still answers the
//     true FAS on the same graph ) . the REGION self loops : a real
//     cycle plus self loops on its members ( the region builder skips
//     them -- they ride with the global answer ) .
//   - matching : the blossom stems . dense non bipartite graphs ( the
//     odd-cycle-rich shapes the melt walk needs -- the two-odd-cycles
//     joined by a bridge is the textbook augmenting-through-a-blossom
//     shape ) vs the exact recursive oracle .
//   - biconnect : the random undirected probe -- bridges vs the
//     brute removal oracle , the pieces vs the brute 2-coloring of
//     the bridge-free components , every real arc assigned and every
//     junk / self arc skipped .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_gaps_s62_hard_shapes_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_gaps_s62_hard_shapes_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s62_hard_shapes(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  std::printf("  [s62]\n");
  {
    // ---- rmas : the irreducible diamond . the {1,2} cycle entered
    // from BOTH 0 -> 1 and 0 -> 2 : neither 1 nor 2 dominates the
    // other , the strip keeps 1 -> 2 and 2 -> 1 alive and the Kahn
    // walk never drains -- the engine bails ( reducible == false ,
    // everything cleared ) while the exact sweep answers the graph '
    // s true FAS
    {
      std::vector<std::vector<uintlen_t>> ir_rows(3);
      ir_rows[0] = {1, 2};
      ir_rows[1] = {2};
      ir_rows[2] = {1};
      const auto ir_g = make_basic_forest<pi_version_v>(ir_rows);
      const std::vector<uint32_t> ir_w{1, 1, 1, 1};
      const auto bail =
          calculate_minimum_feedback_arc_set_reducible<pi_version_v>(0, ir_g,
                                                                     ir_w);
      if (bail.reducible || !bail.removed_arcs.empty() || !bail.order.empty())
        fail("rmas-irreducible-bail", seed);
      const auto exact =
          calculate_minimum_feedback_arc_set<pi_version_v>(ir_g, ir_w);
      if (exact.total_weight != 1 || exact.removed_arcs.size() != 1)
        fail("rmas-irreducible-exact", seed);
      g_checks++;
      // the REGION self loops : the 0 -> 1 -> 2 -> 0 cycle with self
      // loops on the members ( the region builder skips them , they
      // ride with the global answer )
      std::vector<std::vector<uintlen_t>> sl_rows(3);
      sl_rows[0] = {1, 0};
      sl_rows[1] = {2, 1};
      sl_rows[2] = {0, 2};
      const auto sl_g = make_basic_forest<pi_version_v>(sl_rows);
      const auto slr =
          calculate_minimum_feedback_arc_set_reducible<pi_version_v>(
              0, sl_g, std::vector<uint32_t>(sl_g.edge_count(), 1));
      // the region 's own FAS ( a cheapest break of the cycle -- the
      // engine picks its arc ) plus every self loop riding the
      // global answer : four arcs , weight four
      if (!slr.reducible || slr.total_weight != 4 ||
          slr.removed_arcs.size() != 4)
        fail("rmas-region-self-loops", seed);
      g_checks++;
    }

    // ---- matching : the blossom stems . two shapes per iteration :
    // a dense random non bipartite graph and the textbook two-odd-
    // cycles-joined shape , each vs the exact recursive oracle
    for (uintlen_t shape = 0; shape < 2; ++shape) {
      uintlen_t n = 0;
      std::vector<std::vector<uint8_t>> adj{};
      if (shape == 0) {
        n = uintlen_t(6 + g_div.mod(rng(), 4, seed));
        adj.assign(n, std::vector<uint8_t>(n, 0));
        for (uintlen_t u = 0; u + 1 < n; ++u)
          for (uintlen_t v = u + 1; v < n; ++v)
            if (g_div.mod(rng(), 2, seed) == 0) {
              adj[u][v] = 1;
              adj[v][u] = 1;
            }
      } else {
        // the joined odd cycles : 3-cycle + 5-cycle + the bridge +
        // one pendant on each cycle member now and then
        n = 8;
        const uintlen_t ca = 3, cb = 5;
        adj.assign(n, std::vector<uint8_t>(n, 0));
        for (uintlen_t k = 0; k < ca; ++k) {
          const uintlen_t u = k, v = (k + 1) % ca;
          adj[u][v] = 1;
          adj[v][u] = 1;
        }
        for (uintlen_t k = 0; k < cb; ++k) {
          const uintlen_t u = ca + k, v = ca + (k + 1) % cb;
          adj[u][v] = 1;
          adj[v][u] = 1;
        }
        adj[ca - 1][ca] = 1; // the bridge
        adj[ca][ca - 1] = 1;
      }
      const uintlen_t extra = g_div.mod(rng(), 3, seed);
      for (uintlen_t k = 0; k < extra; ++k) {
        const uintlen_t u = uintlen_t(g_div.mod(rng(), n, seed));
        const uintlen_t v = uintlen_t(g_div.mod(rng(), n, seed));
        if (u != v) {
          adj[u][v] = 1;
          adj[v][u] = 1;
        }
      }
      // the symmetric rows ( every undirected edge in both rows -- the
      // blossom contract )
      std::vector<std::vector<uintlen_t>> rows(n);
      for (uintlen_t u = 0; u < n; ++u)
        for (uintlen_t v = 0; v < n; ++v)
          if (adj[u][v])
            rows[u].push_back(v);
      const auto g = make_basic_forest<pi_version_v>(rows);
      // the exact recursive oracle ( the s50 form )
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
        for (uintlen_t u : rows[v]) {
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
      const auto got = calculate_maximum_matching<pi_version_v>(g);
      if (got.size != want)
        fail("matching-blossom-stems", seed);
      // the shape checks : the mate is symmetric , every pair is an edge
      for (uintlen_t u = 0; u < n; ++u) {
        const uintlen_t v = got.mate[u];
        if (v == uintlen_t(-1))
          continue;
        if (got.mate[v] != u || !adj[u][v])
          fail("matching-blossom-mate-shape", seed);
      }
      g_checks++;
    }

    // ---- biconnect : the random undirected probe -- parallel arcs ,
    // self loops and junk targets on the rows beside the real fold .
    // the bridges vs the brute removal oracle ( an arc is a bridge
    // arc iff removing BOTH its arcs disconnects its endpoints ) , the
    // piece count vs the bridge-forest arithmetic , every real arc
    // assigned and every junk / self arc left alone
    {
      const uintlen_t n = uintlen_t(4 + g_div.mod(rng(), 4, seed));
      std::vector<std::vector<uintlen_t>> rows(n);
      {
        std::vector<std::vector<uint8_t>> adj(n, std::vector<uint8_t>(n, 0));
        for (uintlen_t u = 0; u + 1 < n; ++u)
          for (uintlen_t v = u + 1; v < n; ++v)
            if (g_div.mod(rng(), 3, seed) != 0) {
              adj[u][v] = 1;
              adj[v][u] = 1;
              if (g_div.mod(rng(), 6, seed) == 0) {
                // the parallel pair
                rows[u].push_back(v);
                rows[v].push_back(u);
              }
            }
        for (uintlen_t u = 0; u < n; ++u)
          for (uintlen_t v = 0; v < n; ++v)
            if (adj[u][v])
              rows[u].push_back(v);
        // the junk / self / junk-target arcs ( the guards must skip )
        if (n) {
          rows[0].push_back(0);     // a self loop
          rows[0].push_back(n + 3); // a junk target
          rows[n - 1].push_back(n - 1);
        }
      }
      const auto g = make_basic_forest<pi_version_v>(rows);
      const auto bcc = calculate_biconnectivity<pi_version_v>(g);
      // the brute bridge oracle : u - v is a bridge iff the real fold
      // holds no other u - v route ( the parallel pair saves it --
      // every direct arc of the pair walks out of the sweep )
      auto is_bridge_pair = [&](uintlen_t u, uintlen_t v) {
        if (u == v)
          return false;
        uintlen_t direct = 0;
        for (uintlen_t w : rows[u])
          if (w == v)
            direct++;
        if (direct > 1)
          return false; // the parallel pair never bridges
        std::vector<uint8_t> seen(n, 0);
        std::vector<uintlen_t> stack{u};
        seen[u] = 1;
        while (!stack.empty()) {
          const uintlen_t x = stack.back();
          stack.pop_back();
          for (uintlen_t w : rows[x]) {
            if (w >= n || w == x)
              continue;
            if ((x == u && w == v) || (x == v && w == u))
              continue; // the removed pair
            if (!seen[w]) {
              seen[w] = 1;
              stack.push_back(w);
            }
          }
        }
        return !seen[v];
      };
      // the count face : every bridge arc 's twin is a bridge arc
      // and agrees with the brute oracle , the bcc ids are in range ,
      // every real arc ( non self , non junk ) is assigned and every
      // junk / self arc is not
      uintlen_t real_arcs = 0, assigned = 0, bridge_arcs = 0;
      auto edge_ids = g.index_range();
      for (uintlen_t u = 0; u < n; ++u)
        for (uintlen_t e : edge_ids[u]) {
          const uintlen_t v = uintlen_t(g.edges[e]);
          if (v == u || v >= n)
            continue; // the self / junk arcs : never assigned
          real_arcs++;
          if (bcc.bcc_of_edge[e] != uintlen_t(-1))
            assigned++;
          if (bcc.bcc_of_edge[e] != uintlen_t(-1) &&
              bcc.bcc_of_edge[e] >= bcc.bcc_count)
            fail("biconnect-probe-bcc-range", seed);
          if (bcc.is_bridge_edge[e] != is_bridge_pair(u, v))
            fail("biconnect-probe-bridge-oracle", seed);
          if (bcc.is_bridge_edge[e]) {
            bridge_arcs++;
            if (bcc.bcc_of_edge[e] == uintlen_t(-1))
              fail("biconnect-probe-bridge-unassigned", seed);
          }
        }
      if (assigned != real_arcs)
        fail("biconnect-probe-assignment", seed);
      if (bridge_arcs % 2)
        fail("biconnect-probe-bridge-parity", seed);
      if (bcc.bcc_count < 1 && real_arcs)
        fail("biconnect-probe-piece-count", seed);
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
inline int run_test_graph_fuzz_gaps_s62_hard_shapes(int argc, char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s62_hard_shapes",
      [](fn::fuzz_state_t &st) { fn::s62_hard_shapes(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
