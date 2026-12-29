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

// the s52 round of the graph fuzz campaign : the biconnectivity
// family -- bridges and articulation points vs the removal
// definition ( an arc is a bridge iff deleting it SPLITS a component
// -- the component count grows ; a node is an articulation point iff
// deleting it leaves two-plus pieces ) , the BCC partition vs the
// after-bridge-removal components , and the k-core numbers vs the
// peeling simulation .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_biconnect_s52_biconnect_family_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_biconnect_s52_biconnect_family_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;
using namespace mjz::graph_ns::opt_ns;

static void s52_biconnect_family(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  std::printf("  [s52]\n");
  {
    // a tiny SYMMETRIC graph : every undirected edge as both arcs
    const uintlen_t n = uintlen_t(3 + g_div.mod(rng(), 5, seed));
    std::vector<std::vector<uintlen_t>> succs(n);
    std::vector<pair_t<uintlen_t, uintlen_t>> uedges{}; // u < v
    for (uintlen_t u = 0; u + 1 < n; ++u)
      for (uintlen_t v = u + 1; v < n; ++v)
        if (g_div.mod(rng(), 3, seed) != 0) {
          succs[u].push_back(v);
          succs[v].push_back(u);
          uedges.push_back({u, v});
        }
    auto g = make_basic_forest<pi_version_v>(succs);
    const uintlen_t m = g.edge_count();
    auto edge_ids = g.index_range();
    // arc -> its undirected pair id ( the row owner and the target
    // identify the pair ; the pairs are generated ascending , so the
    // lower_bound over the sorted-by-construction list is exact )
    std::vector<uintlen_t> arc_pair(m, uintlen_t(-1));
    for (uintlen_t u = 0; u < n; ++u)
      for (uintlen_t ei : edge_ids[u]) {
        const uintlen_t v = g.get_edge_to(ei);
        const pair_t<uintlen_t, uintlen_t> key{u < v ? u : v, u < v ? v : u};
        const auto it = std::ranges::lower_bound(uedges, key);
        asserts(it != uedges.end() && *it == key);
        arc_pair[ei] = uintlen_t(it - uedges.begin());
      }
    // the undirected adjacency
    std::vector<std::vector<uintlen_t>> adj(n);
    for (const auto [u, v] : uedges) {
      adj[u].push_back(v);
      adj[v].push_back(u);
    }
    // the component count over the alive vertices , one undirected
    // edge optionally deleted ( none_v = nothing deleted )
    const auto weak_comps = [&](uintlen_t skip_pair) {
      std::vector<uint8_t> vis(n, 0);
      uintlen_t comps = 0;
      for (uintlen_t s = 0; s < n; ++s) {
        if (vis[s])
          continue;
        ++comps;
        std::vector<uintlen_t> work{s};
        vis[s] = 1;
        while (!work.empty()) {
          const uintlen_t u = work.back();
          work.pop_back();
          for (uintlen_t k = 0; k < adj[u].size(); ++k) {
            const uintlen_t v = adj[u][k];
            const pair_t<uintlen_t, uintlen_t> key{u < v ? u : v,
                                                   u < v ? v : u};
            const uintlen_t pi = uintlen_t(
                std::ranges::lower_bound(uedges, key) - uedges.begin());
            if (pi == skip_pair)
              continue; // this undirected edge is deleted
            if (!vis[v]) {
              vis[v] = 1;
              work.push_back(v);
            }
          }
        }
      }
      return comps;
    };
    const auto bi = calculate_biconnectivity<pi_version_v>(g);
    const auto bridges = calculate_bridges<pi_version_v>(g);
    const auto arts = calculate_articulation_points<pi_version_v>(g);
    if (bi.is_bridge_edge.size() != m || bi.bcc_of_edge.size() != m ||
        bi.is_articulation.size() != n)
      fail("biconnect-shape", seed);
    // ---- the bridges : deleting the pair grows the component count
    {
      std::vector<char> arc_is_bridge(m, 0);
      for (uintlen_t e : bridges) {
        if (e >= m)
          fail("bridges-id-range", seed);
        else
          arc_is_bridge[e] = 1;
      }
      if (arc_is_bridge != bi.is_bridge_edge)
        fail("bridges-vs-biconnectivity", seed);
      const uintlen_t base = weak_comps(uintlen_t(-1));
      for (uintlen_t i = 0; i < uedges.size(); ++i) {
        const bool want = weak_comps(i) > base;
        for (uintlen_t e = 0; e < m; ++e)
          if (arc_pair[e] == i && bool(bi.is_bridge_edge[e]) != want)
            fail("bridge-vs-removal", seed);
      }
      g_checks++;
    }
    // ---- the articulation points : deleting the node SPLITS its
    // component -- the component count of the REST grows ( isolated
    // vertices ride along , they are nobody 's glue and nobody 's
    // split ) , so the verdict compares against the base count
    {
      const auto full_comps = [&]() {
        std::vector<uint8_t> vis(n, 0);
        uintlen_t comps = 0;
        for (uintlen_t s = 0; s < n; ++s) {
          if (vis[s])
            continue;
          ++comps;
          std::vector<uintlen_t> work{s};
          vis[s] = 1;
          while (!work.empty()) {
            const uintlen_t u = work.back();
            work.pop_back();
            for (uintlen_t v : adj[u])
              if (!vis[v]) {
                vis[v] = 1;
                work.push_back(v);
              }
          }
        }
        return comps;
      }();
      for (uintlen_t x = 0; x < n; ++x) {
        std::vector<uint8_t> vis(n, 0);
        vis[x] = 1; // x is deleted
        uintlen_t comps = 0;
        for (uintlen_t s = 0; s < n; ++s) {
          if (vis[s])
            continue;
          ++comps;
          std::vector<uintlen_t> work{s};
          vis[s] = 1;
          while (!work.empty()) {
            const uintlen_t u = work.back();
            work.pop_back();
            for (uintlen_t v : adj[u])
              if (!vis[v]) {
                vis[v] = 1;
                work.push_back(v);
              }
          }
        }
        if (bool(arts[x]) != (comps > full_comps))
          fail("articulation-vs-removal", seed);
      }
      g_checks++;
    }
    // ---- the BCC partition , THE DEFINITION : two arcs are in the
    // same biconnected component iff they lie on a common SIMPLE
    // CYCLE ( a bridge is on none -- its own singleton bcc ) . The
    // oracle enumerates every simple cycle of the tiny graph and
    // unions both arcs of every cycle edge ; the butterfly ( two
    // cycles sharing one vertex ) stays two bccs -- the post-bridge
    // deletion components of the first oracle were the 2-EDGE-
    // connected classes , a weaker equivalence the round caught on
    // the shared-vertex butterfly
    {
      // the union-find over ARCS
      std::vector<uintlen_t> uf(m);
      for (uintlen_t e = 0; e < m; ++e)
        uf[e] = e;
      const auto find = [&](uintlen_t x) {
        while (uf[x] != x)
          x = std::exchange(uf[x], uf[uf[x]]);
        return x;
      };
      const auto unite = [&](uintlen_t a, uintlen_t b) {
        a = find(a);
        b = find(b);
        if (a != b)
          uf[a] = b;
      };
      // the pair id of an adjacency step ( v , u ) and its TWO arcs
      const auto pair_id = [&](uintlen_t v, uintlen_t u) {
        const pair_t<uintlen_t, uintlen_t> key{v < u ? v : u, v < u ? u : v};
        return uintlen_t(std::ranges::lower_bound(uedges, key) -
                         uedges.begin());
      };
      const auto arc_of_pair = [&](uintlen_t pi, uintlen_t from) {
        for (uintlen_t e = 0; e < m; ++e)
          if (arc_pair[e] == pi && g.get_edge_from(e) == from)
            return e;
        return uintlen_t(-1);
      };
      const auto unite_pair = [&](uintlen_t pi) {
        const auto [a, b] = uedges[pi];
        const uintlen_t e1 = arc_of_pair(pi, a);
        const uintlen_t e2 = arc_of_pair(pi, b);
        unite(e1, e2);
      };
      // enumerate every simple cycle : the DFS walks from the cycle
      // 's smallest vertex ( the start rule ) , closing at the start
      std::function<void(uintlen_t, uintlen_t, std::vector<uintlen_t> &)> dfs =
          [&](uintlen_t start, uintlen_t v,
              std::vector<uintlen_t> &path_pairs) {
            for (uintlen_t u : adj[v]) {
              const uintlen_t pi = pair_id(v, u);
              if (u == start && path_pairs.size() >= 2) {
                // a simple cycle closes : union every edge of it TOGETHER
                // -- the pair 's own twins AND the cross-pair links ( the
                // first draft united each pair 's twins separately and
                // never linked the cycle 's edges to each other )
                std::vector<uintlen_t> cycle = path_pairs;
                cycle.push_back(pi);
                const auto [a0, b0] = uedges[cycle[0]];
                const uintlen_t rep0 = arc_of_pair(cycle[0], a0);
                unite(rep0, arc_of_pair(cycle[0], b0));
                for (uintlen_t q = 1; q < cycle.size(); ++q) {
                  const auto [aq, bq] = uedges[cycle[q]];
                  const uintlen_t repq = arc_of_pair(cycle[q], aq);
                  unite(repq, arc_of_pair(cycle[q], bq));
                  unite(rep0, repq);
                }
                continue;
              }
              if (u <= start)
                continue; // the start is the smallest vertex of the cycle
              // simple : the step 's head must be off the path -- the
              // walk replays the path vertices from the pairs ( each
              // pair joins the walk 's current vertex to the next ) ,
              // cheap in the tiny shapes
              std::vector<uintlen_t> verts{start};
              {
                uintlen_t at = start;
                for (uintlen_t p : path_pairs) {
                  const auto [a, b] = uedges[p];
                  const uintlen_t nxt = a == at ? b : a;
                  verts.push_back(nxt);
                  at = nxt;
                }
              }
              if (std::find(verts.begin(), verts.end(), u) != verts.end())
                continue;
              path_pairs.push_back(pi);
              dfs(start, u, path_pairs);
              path_pairs.pop_back();
            }
          };
      for (uintlen_t startv = 0; startv < n; ++startv) {
        std::vector<uintlen_t> path_pairs{};
        dfs(startv, startv, path_pairs);
      }
      // every pair 's two arcs share the bcc always ( the twins )
      for (uintlen_t pi = 0; pi < uedges.size(); ++pi)
        unite_pair(pi);
      // the equivalence check : same bcc id iff same union root
      for (uintlen_t e1 = 0; e1 < m; ++e1)
        for (uintlen_t e2 = 0; e2 < m; ++e2) {
          const bool same_want = find(e1) == find(e2);
          const bool same_got = bi.bcc_of_edge[e1] == bi.bcc_of_edge[e2];
          if (same_got != same_want)
            fail("bcc-partition", seed);
        }
      // the count : the distinct roots
      {
        std::vector<uintlen_t> roots{};
        for (uintlen_t e = 0; e < m; ++e) {
          const uintlen_t r = find(e);
          if (std::find(roots.begin(), roots.end(), r) == roots.end())
            roots.push_back(r);
        }
        if (bi.bcc_count != roots.size())
          fail("bcc-count", seed);
      }
      g_checks++;
    }
    // ---- the k-cores vs the DEFINITION : core ( v ) is the largest
    // k such that some vertex set containing v has minimum ( inside )
    // degree >= k -- the subset sweep over the tiny n is the
    // definition itself , independent of any peeling order
    {
      const auto cores = calculate_k_cores<pi_version_v>(g);
      if (cores.size() != n)
        fail("kcores-shape", seed);
      for (uintlen_t v = 0; v < n; ++v) {
        uintlen_t best = 0;
        for (uintlen_t bits = 0; bits < (uintlen_t(1) << n); ++bits) {
          if (!((bits >> v) & 1))
            continue;
          std::vector<uint8_t> in(n, 0);
          uintlen_t cnt = 0;
          for (uintlen_t u = 0; u < n; ++u)
            if ((bits >> u) & 1) {
              in[u] = 1;
              ++cnt;
            }
          if (!cnt)
            continue;
          uintlen_t mind = ~uintlen_t(0);
          for (uintlen_t u = 0; u < n; ++u)
            if (in[u]) {
              uintlen_t d = 0;
              for (uintlen_t w : adj[u])
                d += in[w] ? 1 : 0;
              mind = d < mind ? d : mind;
            }
          if (mind > best)
            best = mind;
        }
        if (cores[v] != best)
          fail("kcores-vs-definition", seed);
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
inline int run_test_graph_fuzz_biconnect_s52_biconnect_family(int argc,
                                                              char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s52_biconnect_family",
      [](fn::fuzz_state_t &st) { fn::s52_biconnect_family(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
