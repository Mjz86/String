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

// the s60 round of the graph fuzz campaign : the may_reach cascade
// face . s38 walks the all pairs matrix in row order on small sparse
// graphs -- the deep deduction rules of reachability_checker_t ( the
// representative lattice : f_u / b_u , the fifteen structured_may_reach
// probes and the test_and_set fixpoint dance ) only ever run on the
// COLD queries , and the row order warms the cache exactly the wrong
// way ( every early pair traverses its roots before the interesting
// condensations ever meet ) . this round draws the richer shapes the
// cascade needs -- more nodes , wider out degrees ( the multi route
// condensations : diamonds and chains of sccs side by side ) , self
// loops ( the singleton sccs ) and duplicate arcs -- and walks the
// pair matrix in a FISHER-YATES shuffle : every draw answers a
// different cold pair first , the deep rules fire against a different
// partial cache every time . every answer is still pinned against
// the brute transitive closure ( the cascade is an optimization , not
// a semantic change -- can_reach must answer exactly ) .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_reach_s60_reach_cascade_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_reach_s60_reach_cascade_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s60_reach_cascade(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  std::printf("  [s60]\n");
  {
    // ---- the dominance-loop template : the deep rules ' engine .
    // the shape the deduction lattice needs : a LONG entry to v 's
    // loop ( the wave depth puts v strictly under u ) walked FIRST
    // ( the dfs never nests u inside it ) , the short u -> v arc ,
    // the dead-end branch under u ( u 's forward rep can escape the
    // loop ) and v 's own cycle ( v dominates its forward rep ) --
    // the random knobs around it ( the chords , the rewiring , the
    // second loop ) move the representative lattice through every
    // rule pattern
    {
      const uintlen_t n = uintlen_t(8 + g_div.mod(rng(), 4, seed));
      std::vector<std::vector<uintlen_t>> rows(n);
      rows[0] = {6, 1}; // the long entry first ( the dfs order )
      rows[6] = {7};
      rows[7] = {2};
      rows[1] = {2, 5}; // u -> v + the dead-end branch
      rows[2] = {3};
      rows[3] = {4};
      rows[4] = {2}; // the loop back
      for (uintlen_t k = 8; k < n; ++k)
        rows[k].push_back(uintlen_t(g_div.mod(rng(), n, seed)));
      if (g_div.mod(rng(), 2, seed) == 0)
        rows[0].push_back(uintlen_t(g_div.mod(rng(), n, seed)));
      if (g_div.mod(rng(), 3, seed) == 0)
        rows[1].push_back(uintlen_t(g_div.mod(rng(), n, seed)));
      if (g_div.mod(rng(), 3, seed) == 0)
        rows[7].push_back(uintlen_t(g_div.mod(rng(), 5, seed)));
      if (g_div.mod(rng(), 4, seed) == 0)
        rows[5].push_back(uintlen_t(g_div.mod(rng(), n, seed)));
      if (g_div.mod(rng(), 5, seed) == 0) // a second loop under v
        rows[3].push_back(2);
      // the brute closure + the shuffled pair order
      std::vector<std::vector<uint8_t>> reach(n, std::vector<uint8_t>(n, 0));
      for (uintlen_t s = 0; s < n; ++s) {
        reach[s][s] = 1;
        std::vector<uintlen_t> stack{s};
        while (!stack.empty()) {
          const uintlen_t u = stack.back();
          stack.pop_back();
          for (uintlen_t v : rows[u])
            if (!reach[s][v]) {
              reach[s][v] = 1;
              stack.push_back(v);
            }
        }
      }
      std::vector<uintlen_t> order;
      order.reserve(n * n);
      for (uintlen_t u = 0; u < n; ++u)
        for (uintlen_t v = 0; v < n; ++v)
          order.push_back(u * n + v);
      for (uintlen_t i = order.size(); i > 1; --i) {
        const uintlen_t j = uintlen_t(g_div.mod(rng(), i, seed));
        std::swap(order[i - 1], order[j]);
      }
      reachability_checker_t<pi_version_v> checker(rows);
      for (uintlen_t pair : order) {
        const uintlen_t u = pair / n, v = pair % n;
        if (checker.can_reach(u, v) != bool(reach[u][v]))
          fail("reach-cascade-template-can-reach", seed);
      }
      g_checks++;
    }
    // the richer shapes : 6..17 nodes ( the small condensations the
    // deep rules live in -- every traverse covers more of the
    // representative lattice ) , out degrees 0..4 , the odd self
    // loop ( the singleton sccs ) -- two independent checkers per
    // iteration ( the second draws a fresh shape )
    for (uintlen_t round = 0; round < 2; ++round) {
      const uintlen_t nc = uintlen_t(6 + g_div.mod(rng(), 12, seed));
      std::vector<std::vector<uintlen_t>> succs(nc);
      for (uintlen_t from = 0; from < nc; ++from) {
        const uintlen_t out = uintlen_t(g_div.mod(rng(), 5, seed));
        for (uintlen_t i = 0; i < out; ++i)
          succs[from].push_back(uintlen_t(g_div.mod(rng(), nc, seed)));
        if (g_div.mod(rng(), 6, seed) == 0)
          succs[from].push_back(from); // the singleton scc face
      }
      // the brute transitive closure ( the oracle )
      std::vector<std::vector<uint8_t>> reach(nc, std::vector<uint8_t>(nc, 0));
      for (uintlen_t s = 0; s < nc; ++s) {
        reach[s][s] = 1;
        std::vector<uintlen_t> stack{s};
        while (!stack.empty()) {
          const uintlen_t u = stack.back();
          stack.pop_back();
          for (uintlen_t v : succs[u])
            if (!reach[s][v]) {
              reach[s][v] = 1;
              stack.push_back(v);
            }
        }
      }
      // the shuffled pair order : every draw answers a different
      // cold pair first ( the cascade 's deep rules live there )
      std::vector<uintlen_t> order;
      order.reserve(nc * nc);
      for (uintlen_t u = 0; u < nc; ++u)
        for (uintlen_t v = 0; v < nc; ++v)
          order.push_back(u * nc + v);
      for (uintlen_t i = order.size(); i > 1; --i) {
        const uintlen_t j = uintlen_t(g_div.mod(rng(), i, seed));
        std::swap(order[i - 1], order[j]);
      }
      reachability_checker_t<pi_version_v> checker(succs);
      for (uintlen_t pair : order) {
        const uintlen_t u = pair / nc, v = pair % nc;
        if (checker.can_reach(u, v) != bool(reach[u][v]))
          fail("reach-cascade-can-reach", seed);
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
inline int run_test_graph_fuzz_reach_s60_reach_cascade(int argc, char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s60_reach_cascade",
      [](fn::fuzz_state_t &st) { fn::s60_reach_cascade(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
