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

// the s49 round of the graph fuzz campaign : the cut family --
// Stoer-Wagner 's global min cut vs the brute-force split
// enumeration , the directed global cut ( the cheapest s-t sweep )
// vs the same enumeration , Gomory-Hu tree queries vs brute pair
// cuts , and the max-cut pair : the exact 2^n answer vs the greedy
// ( which must be locally optimal -- no single flip improves -- and
// at least half the optimum ) .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_cuts_s49_cut_family_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_cuts_s49_cut_family_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s49_cut_family(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  std::printf("  [s49]\n");
  {
    // a tiny SYMMETRIC weighted graph : each undirected edge rides
    // as both arcs ( the u < v arcs carry the edge , parallel arcs
    // included ) , n <= 6 so the brute sweeps stay cheap
    const uintlen_t n = uintlen_t(3 + g_div.mod(rng(), 4, seed));
    std::vector<std::vector<uintlen_t>> usuccs(n);
    for (uintlen_t u = 0; u + 1 < n; ++u) {
      for (uintlen_t v = u + 1; v < n; ++v) {
        if (g_div.mod(rng(), 3, seed) == 0)
          continue; // sparse face : not every pair exists
        usuccs[u].push_back(v);
        usuccs[v].push_back(u);
        if (g_div.mod(rng(), 5, seed) == 0) {
          usuccs[u].push_back(v); // a parallel edge occasionally
          usuccs[v].push_back(u);
        }
      }
    }
    auto ug = make_basic_forest<pi_version_v>(usuccs);
    // the per-ARC weights : every arc draws its own ( parallel arcs
    // scale the cut exactly as intended )
    std::vector<uint32_t> arc_w{};
    {
      // one draw per arc , the edge-id order ( the rows walk ascending )
      arc_w.resize(ug.edge_count());
      for (auto &w : arc_w)
        w = uint32_t(1 + g_div.mod(rng(), 9, seed));
    }
    // the undirected crossing weight of a side ( each u < v arc
    // once ) and the directed crossing weight ( every crossing arc )
    auto edge_ids = ug.index_range();
    const auto ucut_of = [&](const std::vector<char> &side) {
      uint32_t cut = 0;
      for (uintlen_t u = 0; u < n; ++u)
        for (uintlen_t ei : edge_ids[u]) {
          const uintlen_t to = ug.get_edge_to(ei);
          if (u < to && side[u] != side[to])
            cut += arc_w[ei];
        }
      return cut;
    };
    const auto dcut_of = [&](const std::vector<char> &side) {
      uint32_t cut = 0;
      for (uintlen_t u = 0; u < n; ++u)
        for (uintlen_t ei : edge_ids[u]) {
          const uintlen_t to = ug.get_edge_to(ei);
          if (side[u] != side[to] && to != u)
            cut += arc_w[ei];
        }
      return cut;
    };
    // ---- Stoer-Wagner vs the brute split enumeration
    {
      uint32_t brute = ~uint32_t(0);
      for (uintlen_t bits = 1; bits + 1 < (uintlen_t(1) << n); ++bits) {
        std::vector<char> in_a(n, 0);
        for (uintlen_t u = 0; u < n; ++u)
          in_a[u] = char((bits >> u) & 1);
        const uint32_t cut = ucut_of(in_a);
        brute = cut < brute ? cut : brute;
      }
      const auto gc =
          calculate_global_min_cut_undirected<pi_version_v>(ug, arc_w);
      if (gc.weight != brute)
        fail("stoer-wagner-vs-brute", seed);
      // the reported side is a proper non-empty split realizing it
      uintlen_t side_n = 0;
      for (uintlen_t u = 0; u < n; ++u)
        side_n += gc.side[u] ? 1 : 0;
      if (side_n == 0 || side_n == n || ucut_of(gc.side) != brute)
        fail("stoer-wagner-side-realizes", seed);
      g_checks++;
    }
    // ---- Gomory-Hu : the tree 's pair queries vs brute pair cuts
    {
      const auto gh = calculate_gomory_hu_tree<pi_version_v>(ug, arc_w);
      if (gh.parent.size() != n || gh.weight.size() != n)
        fail("gomory-hu-shape", seed);
      if (gh.parent[0] != 0 || gh.weight[0] != 0)
        fail("gomory-hu-root", seed);
      // the tree is a tree : parents strictly below the child
      for (uintlen_t v = 1; v < n; ++v)
        if (gh.parent[v] >= v)
          fail("gomory-hu-parent-order", seed);
      const uintlen_t pairs = uintlen_t(1 + g_div.mod(rng(), 5, seed));
      for (uintlen_t q = 0; q < pairs; ++q) {
        const uintlen_t a = uintlen_t(g_div.mod(rng(), n, seed));
        const uintlen_t b = uintlen_t(g_div.mod(rng(), n, seed));
        if (a == b)
          continue;
        // the brute pair cut : every split separating a and b
        uint32_t brute = ~uint32_t(0);
        for (uintlen_t bits = 0; bits < (uintlen_t(1) << n); ++bits) {
          if (((bits >> a) & 1) == ((bits >> b) & 1))
            continue;
          std::vector<char> in_a(n, 0);
          for (uintlen_t u = 0; u < n; ++u)
            in_a[u] = char((bits >> u) & 1);
          const uint32_t cut = ucut_of(in_a);
          brute = cut < brute ? cut : brute;
        }
        if (gomory_hu_query<pi_version_v>(gh, a, b) != brute)
          fail("gomory-hu-query-vs-brute", seed);
      }
      g_checks++;
    }
    // ---- the max cut pair : the exact enumeration vs the greedy ,
    // the local-optimality witness , and the half-optimum bound
    {
      const auto mx = calculate_max_cut_bruteforce<pi_version_v>(ug, arc_w);
      const auto mg = calculate_max_cut_greedy<pi_version_v>(ug, arc_w);
      // my own enumeration : node 0 pinned to side 0 ( the two
      // orientations of a cut are one cut )
      uint32_t brute = 0;
      for (uintlen_t bits = 0; bits < (uintlen_t(1) << (n - 1)); ++bits) {
        std::vector<char> side(n, 0);
        for (uintlen_t u = 1; u < n; ++u)
          side[u] = char((bits >> (u - 1)) & 1);
        const uint32_t cut = dcut_of(side);
        brute = cut > brute ? cut : brute;
      }
      if (mx.weight != brute || dcut_of(mx.side) != mx.weight)
        fail("maxcut-brute-vs-own-enumeration", seed);
      if (dcut_of(mg.side) != mg.weight)
        fail("maxcut-greedy-self-consistent", seed);
      if (mg.weight > mx.weight)
        fail("maxcut-greedy-exceeds-optimum", seed);
      // the LOCAL OPTIMALITY witness : no single flip improves the
      // greedy side ( which also proves the half-optimum bound )
      {
        std::vector<char> side = mg.side;
        const uint32_t before = dcut_of(side);
        for (uintlen_t v = 0; v < n; ++v) {
          side[v] = !side[v];
          if (dcut_of(side) > before)
            fail("maxcut-greedy-not-locally-optimal", seed);
          side[v] = !side[v];
        }
      }
      if (uint64_t(mg.weight) * 2 < uint64_t(mx.weight))
        fail("maxcut-greedy-half-bound", seed);
      g_checks++;
    }
    // ---- the directed global min cut vs the brute enumeration
    {
      const uintlen_t dn = uintlen_t(3 + g_div.mod(rng(), 3, seed));
      std::vector<std::vector<uintlen_t>> dsuccs(dn);
      std::vector<pair_t<uintlen_t, uintlen_t>> darcs{};
      for (uintlen_t u = 0; u < dn; ++u) {
        const uintlen_t out = uintlen_t(g_div.mod(rng(), 3, seed));
        for (uintlen_t k = 0; k < out; ++k) {
          const uintlen_t v = uintlen_t(g_div.mod(rng(), dn, seed));
          if (v == u)
            continue;
          dsuccs[u].push_back(v);
          darcs.push_back({u, v});
        }
      }
      std::vector<uint32_t> dcaps(darcs.size());
      for (uintlen_t e = 0; e < darcs.size(); ++e)
        dcaps[e] = uint32_t(1 + g_div.mod(rng(), 8, seed));
      auto dg = make_basic_forest<pi_version_v>(dsuccs);
      const auto dgc =
          calculate_global_min_cut_directed<pi_version_v>(dg, dcaps);
      uint32_t brute = ~uint32_t(0);
      for (uintlen_t bits = 1; bits + 1 < (uintlen_t(1) << dn); ++bits) {
        std::vector<char> in_a(dn, 0);
        for (uintlen_t u = 0; u < dn; ++u)
          in_a[u] = char((bits >> u) & 1);
        uint32_t cut = 0;
        for (uintlen_t e = 0; e < darcs.size(); ++e)
          if (in_a[darcs[e].first] && !in_a[darcs[e].second])
            cut += dcaps[e];
        brute = cut < brute ? cut : brute;
      }
      if (dgc.weight != brute)
        fail("directed-global-cut-vs-brute", seed);
      // the reported side realizes the cut
      {
        uint32_t cut = 0;
        for (uintlen_t e = 0; e < darcs.size(); ++e)
          if (dgc.side[darcs[e].first] && !dgc.side[darcs[e].second])
            cut += dcaps[e];
        if (cut != dgc.weight)
          fail("directed-global-cut-side-realizes", seed);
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
inline int run_test_graph_fuzz_cuts_s49_cut_family(int argc, char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s49_cut_family",
      [](fn::fuzz_state_t &st) { fn::s49_cut_family(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
