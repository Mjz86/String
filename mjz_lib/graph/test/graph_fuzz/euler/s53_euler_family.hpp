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

// the s53 round of the graph fuzz campaign : the Euler family -- a
// GUARANTEED-EULERIAN generator ( a random directed cycle cover :
// every node 's out-degree 1 , the permutation 's cycle structure )
// whose circuit must exist and chain head-to-tail through every arc
// exactly once , a guaranteed undirected Eulerian face ( a random
// even-degree multigraph ) , and the random face where the ok flag
// must equal the degree / imbalance conditions the oracle computes .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_euler_s53_euler_family_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_euler_s53_euler_family_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s53_euler_family(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  std::printf("  [s53]\n");
  {
    // ---- the guaranteed-Eulerian directed face : a random
    // permutation 's cycle structure is a set of directed cycles ,
    // so in == out at every node and the arcs form circuits only
    const uintlen_t n = uintlen_t(3 + g_div.mod(rng(), 6, seed));
    std::vector<uintlen_t> perm(n);
    for (uintlen_t i = 0; i < n; ++i)
      perm[i] = i;
    for (uintlen_t i = 0; i + 1 < n; ++i) {
      const uintlen_t j = uintlen_t(i + g_div.mod(rng(), n - i, seed));
      std::swap(perm[i], perm[j]);
    }
    std::vector<std::vector<uintlen_t>> succs(n);
    // the FIRST cover is the n-cycle ( 0 1 2 ... n-1 ) : one piece by
    // construction , so the union with any second cover stays one
    // piece ( two independent cycle covers could split into many )
    for (uintlen_t u = 0; u < n; ++u)
      succs[u].push_back((u + 1) % n);
    // the SECOND cover : the shuffled permutation ( in == out stays
    // true at every node , parallel arcs legal )
    if (g_div.mod(rng(), 2, seed) == 0) {
      for (uintlen_t i = 0; i < n; ++i)
        perm[i] = i;
      for (uintlen_t i = 0; i + 1 < n; ++i) {
        const uintlen_t j = uintlen_t(i + g_div.mod(rng(), n - i, seed));
        std::swap(perm[i], perm[j]);
      }
      for (uintlen_t u = 0; u < n; ++u)
        succs[u].push_back(perm[u]);
    }
    auto g = make_basic_forest<pi_version_v>(succs);
    const auto ec = calculate_eulerian_circuit_directed<pi_version_v>(g);
    if (!ec.ok || ec.edges.size() != g.edge_count())
      fail("euler-dir-circuit-must-exist", seed);
    {
      // the tour : a permutation of the arcs , chaining head-to-tail ,
      // closing on the start
      std::vector<uint8_t> used(g.edge_count(), 0);
      for (uintlen_t e : ec.edges) {
        if (e >= g.edge_count() || used[e]) {
          fail("euler-dir-circuit-arc-once", seed);
          break;
        }
        used[e] = 1;
      }
      uintlen_t at = ec.first_node;
      for (uintlen_t k = 0; k < ec.edges.size(); ++k) {
        const uintlen_t e = ec.edges[k];
        if (g.get_edge_from(e) != at)
          fail("euler-dir-circuit-chain", seed);
        at = g.get_edge_to(e);
      }
      if (at != ec.first_node)
        fail("euler-dir-circuit-closes", seed);
      g_checks++;
    }
    // ---- the random directed face : the ok flag must equal the
    // degree conditions the oracle computes ( in == out everywhere ,
    // one piece over the arcs with edges )
    {
      const uintlen_t rn = uintlen_t(2 + g_div.mod(rng(), 7, seed));
      std::vector<std::vector<uintlen_t>> rsuccs(rn);
      for (uintlen_t u = 0; u < rn; ++u) {
        const uintlen_t out = uintlen_t(g_div.mod(rng(), 4, seed));
        for (uintlen_t k = 0; k < out; ++k) {
          const uintlen_t v = uintlen_t(g_div.mod(rng(), rn, seed));
          rsuccs[u].push_back(v);
        }
      }
      auto rg = make_basic_forest<pi_version_v>(rsuccs);
      // the oracle conditions
      std::vector<uintlen_t> indeg(rn, 0), outdeg(rn, 0);
      for (uintlen_t u = 0; u < rn; ++u)
        for (uintlen_t v : rsuccs[u]) {
          ++outdeg[u];
          ++indeg[v];
        }
      bool balanced = true;
      for (uintlen_t u = 0; u < rn; ++u)
        balanced = balanced && indeg[u] == outdeg[u];
      // one piece : the weak connectivity over the arcs ( isolated
      // no-arc nodes do not break it )
      {
        std::vector<uintlen_t> parent(rn);
        for (uintlen_t i = 0; i < rn; ++i)
          parent[i] = i;
        const auto find = [&](uintlen_t x) {
          while (parent[x] != x)
            x = std::exchange(parent[x], parent[parent[x]]);
          return x;
        };
        for (uintlen_t u = 0; u < rn; ++u)
          for (uintlen_t v : rsuccs[u]) {
            const uintlen_t a = find(u), b = find(v);
            if (a != b)
              parent[a] = b;
          }
        uintlen_t pieces = 0;
        for (uintlen_t u = 0; u < rn; ++u)
          if (find(u) == u && (indeg[u] || outdeg[u]))
            ++pieces;
        // the contract : the empty graph 's circuit is trivially ok (
        // the vacuous tour -- the walk 's documented stance ) , so the
        // conditions alone decide ( no arcs : balanced vacuously ,
        // zero pieces )
        const bool want = balanced && pieces <= 1;
        const auto rec = calculate_eulerian_circuit_directed<pi_version_v>(rg);
        if (rec.ok != want)
          fail("euler-dir-ok-vs-conditions", seed);
        if (rec.ok && rec.edges.size() != rg.edge_count())
          fail("euler-dir-ok-uses-every-arc", seed);
        g_checks++;
      }
    }
    // ---- the guaranteed-Eulerian undirected face : pair up the
    // stubs ( every node 's degree even by construction )
    {
      const uintlen_t un = uintlen_t(3 + g_div.mod(rng(), 6, seed));
      // draw even stub counts
      std::vector<uintlen_t> stubs{};
      for (uintlen_t u = 0; u < un; ++u) {
        const uintlen_t deg = uintlen_t(2 * (g_div.mod(rng(), 2, seed) + 1));
        for (uintlen_t k = 0; k < deg; ++k)
          stubs.push_back(u);
      }
      if (stubs.size() % 2)
        stubs.push_back(0);
      for (uintlen_t i = 0; i + 1 < stubs.size(); i += 2) {
        const uintlen_t j =
            uintlen_t(i + g_div.mod(rng(), uintlen_t(stubs.size() - i), seed));
        std::swap(stubs[i + 1], stubs[j]);
      }
      std::vector<std::vector<uintlen_t>> usuccs(un);
      for (uintlen_t i = 0; i + 1 < stubs.size(); i += 2) {
        usuccs[stubs[i]].push_back(stubs[i + 1]);
        usuccs[stubs[i + 1]].push_back(stubs[i]);
      }
      auto ug = make_basic_forest<pi_version_v>(usuccs);
      const auto uc = calculate_eulerian_circuit_undirected<pi_version_v>(ug);
      // the degree condition holds by construction ; connectivity of
      // the stub graph is NOT guaranteed ( a pairing can isolate a
      // cycle ) -- the oracle checks ok == ( conditions ) , and when
      // ok verifies the tour
      std::vector<uintlen_t> deg(un, 0);
      for (uintlen_t u = 0; u < un; ++u)
        for (uintlen_t v : usuccs[u]) {
          ++deg[u];
          (void)v;
        }
      bool even = true;
      for (uintlen_t u = 0; u < un; ++u)
        even = even && (deg[u] % 2 == 0);
      // one piece over the edges
      std::vector<uintlen_t> parent(un);
      for (uintlen_t i = 0; i < un; ++i)
        parent[i] = i;
      const auto find = [&](uintlen_t x) {
        while (parent[x] != x)
          x = std::exchange(parent[x], parent[parent[x]]);
        return x;
      };
      for (uintlen_t u = 0; u < un; ++u)
        for (uintlen_t v : usuccs[u]) {
          const uintlen_t a = find(u), b = find(v);
          if (a != b)
            parent[a] = b;
        }
      uintlen_t pieces = 0;
      bool has_edge = false;
      for (uintlen_t u = 0; u < un; ++u) {
        if (deg[u])
          has_edge = true;
        if (find(u) == u && deg[u])
          ++pieces;
      }
      const bool want = has_edge && even && pieces <= 1;
      if (uc.ok != want)
        fail("euler-undir-ok-vs-conditions", seed);
      if (uc.ok) {
        // the tour records ONE arc per undirected edge ( the twin is
        // consumed alongside ) -- half the arcs of the symmetric rows
        if (uc.edges.size() != ug.edge_count() / 2)
          fail("euler-undir-uses-every-edge", seed);
        std::vector<uint8_t> used(ug.edge_count(), 0);
        for (uintlen_t e : uc.edges) {
          if (e >= ug.edge_count() || used[e]) {
            fail("euler-undir-arc-once", seed);
            break;
          }
          used[e] = 1;
        }
        // the chain : consecutive arcs share the walking node
        uintlen_t at = uc.first_node;
        for (uintlen_t k = 0; k < uc.edges.size(); ++k) {
          const uintlen_t e = uc.edges[k];
          const uintlen_t fu = ug.get_edge_from(e), tv = ug.get_edge_to(e);
          if (at != fu && at != tv) {
            fail("euler-undir-chain", seed);
            break;
          }
          at = at == fu ? tv : fu;
        }
        if (at != uc.first_node)
          fail("euler-undir-closes", seed);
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
inline int run_test_graph_fuzz_euler_s53_euler_family(int argc, char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s53_euler_family",
      [](fn::fuzz_state_t &st) { fn::s53_euler_family(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
