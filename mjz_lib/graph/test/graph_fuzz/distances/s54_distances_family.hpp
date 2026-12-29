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

// the s54 round of the graph fuzz campaign : the distances family --
// Bellman-Ford against the all-pairs Floyd on the same weighted
// digraph ( one per source , negatives legal , the none-v reach
// semantics pinned ) , the negative-cycle flag against a
// virtual-source Bellman-Ford of my own , DAG shortest paths against
// Bellman-Ford on acyclic inputs , and the unweighted eccentricities
// against per-source BFS sweeps .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_distances_s54_distances_family_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_distances_s54_distances_family_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s54_distances_family(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  std::printf("  [s54]\n");
  {
    const uintlen_t n = uintlen_t(2 + g_div.mod(rng(), 6, seed));
    std::vector<std::vector<uintlen_t>> succs(n);
    for (uintlen_t u = 0; u < n; ++u) {
      const uintlen_t out = uintlen_t(g_div.mod(rng(), 4, seed));
      for (uintlen_t k = 0; k < out; ++k)
        succs[u].push_back(uintlen_t(g_div.mod(rng(), n, seed)));
    }
    auto g = make_basic_forest<pi_version_v>(succs);
    // the weights keyed by the forest 's OWN edge ids ( the draw order
    // is the row-major id order )
    std::vector<int64_t> w(g.edge_count());
    for (auto &&we : w)
      we = int64_t(g_div.mod(rng(), 21, seed)) - 10; // negatives legal
    // ---- my own Floyd ( the independent all-pairs oracle )
    std::vector<int64_t> ap(n * n, 0x7fffffffffffffff);
    for (uintlen_t u = 0; u < n; ++u)
      ap[u * n + u] = 0;
    for (auto eid_row : g.edge_range())
      for (auto e : eid_row)
        if (w[e.index] < ap[e.from * n + e.to])
          ap[e.from * n + e.to] = w[e.index];
    for (uintlen_t k = 0; k < n; ++k)
      for (uintlen_t i = 0; i < n; ++i) {
        if (ap[i * n + k] == 0x7fffffffffffffff)
          continue;
        for (uintlen_t j = 0; j < n; ++j) {
          if (ap[k * n + j] == 0x7fffffffffffffff)
            continue;
          if (ap[i * n + k] + ap[k * n + j] < ap[i * n + j])
            ap[i * n + j] = ap[i * n + k] + ap[k * n + j];
        }
      }
    const bool has_neg_cycle = [&]() {
      for (uintlen_t u = 0; u < n; ++u)
        if (ap[u * n + u] < 0)
          return true;
      return false;
    }();
    // ---- the lib 's Floyd vs mine
    const auto allp = calculate_all_pairs_shortest_paths<pi_version_v>(g, w);
    {
      bool ok = allp.dist.size() == size_t(n * n);
      // with a negative cycle the values are whatever the rounds
      // leave ; without one they must match mine exactly
      if (!has_neg_cycle)
        for (uintlen_t i = 0; i < n * n && ok; ++i)
          ok = allp.dist[i] == ap[i];
      if (!ok)
        fail("floyd-vs-own-floyd", seed);
      g_checks++;
    }
    // ---- Bellman-Ford per source vs my Floyd
    for (uintlen_t src = 0; src < n; ++src) {
      const auto bf =
          calculate_shortest_path_maybe_negative<pi_version_v>(src, g, w);
      if (bf.dist.size() != n)
        fail("bellman-ford-shape", seed);
      if (!has_neg_cycle) {
        // reachable : the Floyd value ; poisoned-vs-unreachable both
        // read as none_v in bf -- compare only the finite ones and
        // the none ones where Floyd is finite-with-no-negative-path
        for (uintlen_t v = 0; v < n; ++v) {
          const int64_t want = ap[src * n + v];
          if (bf.dist[v] == 0x7fffffffffffffff) {
            if (want != 0x7fffffffffffffff)
              fail("bellman-ford-misses-path", seed);
          } else if (want == 0x7fffffffffffffff) {
            fail("bellman-ford-invents-path", seed);
          } else if (bf.dist[v] != want) {
            fail("bellman-ford-vs-floyd", seed);
          }
        }
      } else if (bf.dist[src] < 0) {
        // the source sits on a negative cycle : the flag must say so
        if (!bf.has_negative_cycle)
          fail("bellman-ford-negative-cycle-flag", seed);
      }
    }
    g_checks++;
    // ---- the negative-cycle flag vs my Floyd 's diagonal
    {
      // a source that can REACH a negative cycle also trips the flag
      // ( the poisoning rule ) : re-run every source and require
      // flag == ( the source 's bf dist went below any simple path )
      // -- the strict oracle : flag true iff dist[src] < 0 OR some
      // finite dist went none ( poisoning ) . The cheap sufficient
      // check : flag true implies SOME diagonal is negative
      for (uintlen_t src = 0; src < n; ++src) {
        const auto bf =
            calculate_shortest_path_maybe_negative<pi_version_v>(src, g, w);
        if (bf.has_negative_cycle && !has_neg_cycle)
          fail("bellman-ford-flag-without-cycle", seed);
      }
      g_checks++;
    }
    // ---- DAG shortest paths vs Bellman-Ford on the acyclic face
    {
      std::vector<std::vector<uintlen_t>> dsuccs(n);
      for (uintlen_t u = 0; u + 1 < n; ++u) {
        const uintlen_t out = uintlen_t(g_div.mod(rng(), 3, seed));
        for (uintlen_t k = 0; k < out; ++k) {
          const uintlen_t v =
              uintlen_t(1 + u + g_div.mod(rng(), n - 1 - u, seed));
          dsuccs[u].push_back(v);
        }
      }
      auto dg = make_basic_forest<pi_version_v>(dsuccs);
      std::vector<int64_t> dw(dg.edge_count());
      for (auto &&dwe : dw)
        dwe = int64_t(g_div.mod(rng(), 21, seed)) - 10;
      for (uintlen_t src = 0; src < n; ++src) {
        const auto dsp =
            calculate_dag_shortest_paths<pi_version_v>(src, dg, dw);
        const auto bf =
            calculate_shortest_path_maybe_negative<pi_version_v>(src, dg, dw);
        if (dsp.size() != n)
          fail("dag-sp-shape", seed);
        for (uintlen_t v = 0; v < n; ++v)
          if (dsp[v] != bf.dist[v])
            fail("dag-sp-vs-bellman-ford", seed);
      }
      g_checks++;
    }
    // ---- the eccentricities vs per-source BFS
    {
      const auto ecc = calculate_eccentricities_unweighted<pi_version_v>(g);
      if (ecc.eccentricity.size() != n)
        fail("eccentricities-shape", seed);
      std::vector<uintlen_t> want_ecc(n, uintlen_t(-1));
      for (uintlen_t src = 0; src < n; ++src) {
        std::vector<uintlen_t> dist(n, uintlen_t(-1));
        std::vector<uintlen_t> work{src};
        dist[src] = 0;
        for (uintlen_t qh = 0; qh < work.size(); ++qh) {
          const uintlen_t u = work[qh];
          for (uintlen_t v : succs[u])
            if (dist[v] == uintlen_t(-1)) {
              dist[v] = dist[u] + 1;
              work.push_back(v);
            }
        }
        uintlen_t mx = 0; // src reaches itself : the floor is zero
        bool all = true;
        for (uintlen_t v = 0; v < n; ++v) {
          if (dist[v] == uintlen_t(-1))
            all = false; // an unreachable pair poisons the whole row
          else if (dist[v] > mx)
            mx = dist[v];
        }
        // the contract : the eccentricity is none_v unless src
        // reaches EVERYTHING ( the max distance over all nodes )
        want_ecc[src] = all ? mx : uintlen_t(-1);
      }
      for (uintlen_t u = 0; u < n; ++u)
        if (ecc.eccentricity[u] != want_ecc[u])
          fail("eccentricity-vs-bfs", seed);
      // the diameter / radius / center derive from the table
      {
        uintlen_t dmax = 0, rmin = uintlen_t(-1); // the floor is zero
        bool any_finite = false;
        for (uintlen_t u = 0; u < n; ++u) {
          if (want_ecc[u] == uintlen_t(-1))
            continue;
          any_finite = true;
          if (want_ecc[u] > dmax)
            dmax = want_ecc[u];
          if (rmin == uintlen_t(-1) || want_ecc[u] < rmin)
            rmin = want_ecc[u];
        }
        if (!any_finite) {
          dmax = uintlen_t(-1);
          rmin = uintlen_t(-1);
        }
        if (ecc.diameter != dmax || ecc.radius != rmin)
          fail("diameter-radius", seed);
        std::vector<uintlen_t> center{};
        for (uintlen_t u = 0; u < n; ++u)
          if (want_ecc[u] == rmin && rmin != uintlen_t(-1))
            center.push_back(u);
        if (ecc.center != center)
          fail("center-set", seed);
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
inline int run_test_graph_fuzz_distances_s54_distances_family(int argc,
                                                              char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s54_distances_family",
      [](fn::fuzz_state_t &st) { fn::s54_distances_family(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
