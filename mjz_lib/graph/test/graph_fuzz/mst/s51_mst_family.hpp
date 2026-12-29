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

// the s51 round of the graph fuzz campaign : the spanning family --
// Kruskal , Prim and Boruvka on the same symmetric weighted graph :
// the three totals must agree ( the MSF total is unique ) , the
// chosen arcs form a spanning forest ( acyclic , the same component
// partition as the whole graph ) , and a tiny-graph brute-force
// subset enumeration confirms the minimum .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_mst_s51_mst_family_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_mst_s51_mst_family_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s51_mst_family(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  std::printf("  [s51]\n");
  {
    // a tiny symmetric weighted graph : n <= 6 , arcs <= 12 ( the
    // brute enumerates 2^arcs subsets )
    const uintlen_t n = uintlen_t(3 + g_div.mod(rng(), 4, seed));
    std::vector<std::vector<uintlen_t>> succs(n);
    for (uintlen_t u = 0; u + 1 < n; ++u) {
      for (uintlen_t v = u + 1; v < n; ++v) {
        if (g_div.mod(rng(), 3, seed) == 0)
          continue;
        succs[u].push_back(v);
        succs[v].push_back(u);
      }
    }
    // the junk face : none_v / past-the-end targets sprinkled into
    // random rows -- the family 's junk-tolerant tier ( kruskal 's
    // guard joins prim 's + boruvka 's own this session ; the oracles
    // below walk the VALID arcs only , exactly what the three
    // kernels answer )
    for (uintlen_t u = 0; u < n; ++u)
      if (g_div.mod(rng(), 2, seed) == 0)
        succs[u].push_back(g_div.mod(rng(), 2, seed) == 0
                               ? uintlen_t(-1)
                               : n + uintlen_t(g_div.mod(rng(), 3, seed)));
    auto g = make_basic_forest<pi_version_v>(succs);
    const uintlen_t m = g.edge_count();
    // the SYMMETRIC weights : one weight per undirected pair , on BOTH
    // of its arcs ( the family 's convention -- an asymmetric draw
    // would make the two directions different parallel edges )
    std::vector<uint32_t> w(m);
    {
      std::map<pair_t<uintlen_t, uintlen_t>, uint32_t> pw{};
      auto edge_ids = g.index_range();
      for (uintlen_t u = 0; u < n; ++u)
        for (uintlen_t ei : edge_ids[u]) {
          const uintlen_t v = g.get_edge_to(ei);
          const pair_t<uintlen_t, uintlen_t> key{u < v ? u : v, u < v ? v : u};
          const auto it = pw.find(key);
          if (it == pw.end()) {
            const uint32_t draw = uint32_t(1 + g_div.mod(rng(), 9, seed));
            pw.emplace(key, draw);
            w[ei] = draw;
          } else {
            w[ei] = it->second;
          }
        }
    }
    const auto k =
        calculate_minimum_spanning_forest_kruskal<pi_version_v>(g, w);
    const auto p = calculate_minimum_spanning_forest_prim<pi_version_v>(g, w);
    const auto b =
        calculate_minimum_spanning_forest_boruvka<pi_version_v>(g, w);
    // ( a ) the totals agree -- the MSF total is unique
    if (k.total != p.total || p.total != b.total)
      fail("mst-totals-disagree", seed);
    // ( b ) each chosen set is a spanning forest : acyclic , and the
    // same undirected component partition as the whole graph
    const auto check_forest = [&](const std::vector<uintlen_t> &edges,
                                  const char *tag) {
      disjoint_set_union_t<pi_version_v, std::vector<uintlen_t>> dsu{};
      dsu.parent_then_rank.assign(n, 0);
      dsu.init(n);
      bool acyclic = true;
      for (uintlen_t e : edges) {
        asserts(e < m);
        const uintlen_t u = g.get_edge_from(e), v = g.get_edge_to(e);
        if (u == v || !dsu.find_and_unite_root(u, v)) {
          acyclic = false; // a self loop or a closing arc : not a forest
          continue;
        }
      }
      if (!acyclic) {
        fail(tag, seed);
        return;
      }
      // the partition matches the whole graph 's
      disjoint_set_union_t<pi_version_v, std::vector<uintlen_t>> full{};
      full.parent_then_rank.assign(n, 0);
      full.init(n);
      for (uintlen_t e = 0; e < m; ++e) {
        const uintlen_t u = g.get_edge_from(e), v = g.get_edge_to(e);
        if (u != v && v < n) // junk arcs union nothing
          (void)full.find_and_unite_root(u, v);
      }
      for (uintlen_t u = 0; u < n; ++u)
        for (uintlen_t v = u + 1; v < n; ++v)
          if ((full.find_and_cache_root(u) == full.find_and_cache_root(v)) !=
              (dsu.find_and_cache_root(u) == dsu.find_and_cache_root(v)))
            fail(tag, seed);
    };
    check_forest(k.edges, "mst-kruskal-not-spanning");
    check_forest(p.edges, "mst-prim-not-spanning");
    check_forest(b.edges, "mst-boruvka-not-spanning");
    // the totals are the chosen arcs ' weight sums
    {
      uint32_t tk = 0, tp = 0, tb = 0;
      for (uintlen_t e : k.edges)
        tk += w[e];
      for (uintlen_t e : p.edges)
        tp += w[e];
      for (uintlen_t e : b.edges)
        tb += w[e];
      if (tk != k.total || tp != p.total || tb != b.total)
        fail("mst-total-is-the-sum", seed);
    }
    g_checks++;
    // ( c ) the brute-force minimum over every acyclic spanning
    // subset ( m <= 14 keeps the 2^m sweep cheap with the junk arcs )
    if (m <= 14) {
      uint32_t brute = ~uint32_t(0);
      for (uintlen_t bits = 0; bits < (uintlen_t(1) << m); ++bits) {
        disjoint_set_union_t<pi_version_v, std::vector<uintlen_t>> dsu{};
        dsu.parent_then_rank.assign(n, 0);
        dsu.init(n);
        bool acyclic = true;
        uint32_t total = 0;
        for (uintlen_t e = 0; e < m && acyclic; ++e)
          if ((bits >> e) & 1) {
            const uintlen_t u = g.get_edge_from(e), v = g.get_edge_to(e);
            if (u == v || v >= n)
              continue; // self loops / junk never enter a forest
            total += w[e];
            if (!dsu.find_and_unite_root(u, v))
              acyclic = false;
          }
        if (!acyclic)
          continue;
        // the partition must match the whole graph 's
        disjoint_set_union_t<pi_version_v, std::vector<uintlen_t>> full{};
        full.parent_then_rank.assign(n, 0);
        full.init(n);
        for (uintlen_t e = 0; e < m; ++e) {
          const uintlen_t u = g.get_edge_from(e), v = g.get_edge_to(e);
          if (u != v && v < n) // junk arcs union nothing
            (void)full.find_and_unite_root(u, v);
        }
        bool spans = true;
        for (uintlen_t u = 0; u < n && spans; ++u)
          for (uintlen_t v = u + 1; v < n && spans; ++v)
            if ((full.find_and_cache_root(u) == full.find_and_cache_root(v)) &&
                dsu.find_and_cache_root(u) != dsu.find_and_cache_root(v))
              spans = false;
        if (spans && total < brute)
          brute = total;
      }
      if (k.total != brute)
        fail("mst-total-vs-brute-subsets", seed);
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
inline int run_test_graph_fuzz_mst_s51_mst_family(int argc, char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s51_mst_family",
      [](fn::fuzz_state_t &st) { fn::s51_mst_family(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
