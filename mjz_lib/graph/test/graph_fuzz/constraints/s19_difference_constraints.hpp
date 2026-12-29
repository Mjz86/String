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

// the s19 round of the graph fuzz campaign .
// part of the split of the graph_fuzz monolith ( session 10 ) ;
// a proper standalone header since the independence round : the
// section carries its own includes ( the shared fuzz harness and
// the std headers it uses ) ; ../graph_fuzz.hpp still pulls every
// section in the monolith order .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_constraints_s19_difference_constraints_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_constraints_s19_difference_constraints_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_graph_gen.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s19_difference_constraints(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  MJZ_MAYBE_UNUSED const uintlen_t n = st.n;
  MJZ_MAYBE_UNUSED const uintlen_t first_entry = st.first_entry;
  MJZ_MAYBE_UNUSED auto &ref = st.ref;
  MJZ_MAYBE_UNUSED auto &rr = st.rr;
  std::printf("  [s19]\n");
  {
    // 19. the difference constraints vs the dense bellman ford + the witness
    // walk validity .
    {
      fuzz_graph_t g = make_fuzz_graph(rng, seed, 2, 8, 3);
      std::vector<int64_t> w(g.succs_f.edge_count());
      for (uintlen_t e = 0; e < g.succs_f.edge_count(); ++e)
        w[e] = int64_t(g_div.mod(rng(), 17, seed)) - 8;
      auto [bounds, witness] =
          mjz::graph_ns::opt_ns::calculate_difference_constraint_bounds<
              pi_version_v, int64_t>(
              g.succs_f, [&](uintlen_t e) noexcept { return w[e]; });
      // the dense reference : n full rounds , a change in the last round
      // means a negative cycle exists .
      std::vector<int64_t> dist(g.n, 0);
      bool neg = false;
      for (uintlen_t round = 0; round <= g.n; ++round) {
        bool changed = false;
        for (uintlen_t u = 0; u < g.n; ++u)
          for (uintlen_t e = g.succs_f.basic_index_range()[u].i;
               e < uintlen_t(g.succs_f.basic_index_range()[u].i) +
                       g.succs_f.index_range()[u].size();
               ++e) {
            const uintlen_t v = g.succs_f.edges[e];
            if (dist[u] + w[e] < dist[v]) {
              dist[v] = dist[u] + w[e];
              changed = true;
            }
          }
        if (round == g.n && changed)
          neg = true;
      }
      if (neg != !witness.empty())
        fail("constraints-feasibility", seed);
      if (witness.empty()) {
        for (uintlen_t u = 0; u < g.n; ++u)
          for (uintlen_t e = g.succs_f.basic_index_range()[u].i;
               e < uintlen_t(g.succs_f.basic_index_range()[u].i) +
                       g.succs_f.index_range()[u].size();
               ++e) {
            const uintlen_t v = g.succs_f.edges[e];
            if (bounds[v] > bounds[u] + w[e])
              fail("constraints-satisfaction", seed);
          }
        for (uintlen_t b = 0; b < g.n; ++b)
          if (bounds[b] > 0)
            fail("bounds-positive", seed);
        // maximality : every nonzero bound is tight on some in edge ( or 0 ) .
        for (uintlen_t b = 0; b < g.n; ++b) {
          if (bounds[b] == 0)
            continue;
          bool tight = false;
          for (uintlen_t u = 0; u < g.n && !tight; ++u)
            for (uintlen_t e = g.succs_f.basic_index_range()[u].i;
                 e < uintlen_t(g.succs_f.basic_index_range()[u].i) +
                         g.succs_f.index_range()[u].size();
                 ++e)
              if (g.succs_f.edges[e] == b && bounds[b] == bounds[u] + w[e])
                tight = true;
          if (!tight)
            fail("bounds-not-maximal", seed);
        }
      } else {
        // the witness : a real closed walk with a negative min weight sum .
        int64_t sum{};
        for (size_t i = 0; i < witness.size(); ++i) {
          const uintlen_t from = witness[i];
          const uintlen_t to = witness[(i + 1) % witness.size()];
          int64_t best = INT64_MAX;
          for (uintlen_t e = g.succs_f.basic_index_range()[from].i;
               e < uintlen_t(g.succs_f.basic_index_range()[from].i) +
                       g.succs_f.index_range()[from].size();
               ++e)
            if (g.succs_f.edges[e] == to)
              best = std::min(best, w[e]);
          if (best == INT64_MAX) {
            fail("witness-not-an-edge", seed);
            break;
          }
          sum += best;
        }
        if (sum >= 0)
          fail("witness-not-negative", seed);
      }
      // the checked face + the degenerate empty forest : the wrapper
      // carries the same bounds and the same witness out through the
      // pointer , and the empty system answers empty . the zero
      // callback rides one named closure over BOTH the empty face and
      // a live system ( the empty-only instantiation keeps its whole
      // body dark -- gcov counts every closure separately ) .
      {
        std::vector<uintlen_t> w2{};
        const auto b2 = mjz::graph_ns::opt_ns::
            calculate_difference_constraint_bounds_checked<pi_version_v,
                                                           int64_t>(
                g.succs_f, [&](uintlen_t e) noexcept { return w[e]; }, &w2);
        if (b2 != bounds || w2 != witness)
          fail("constraints-checked-face", seed);
        auto zero_w = [](uintlen_t) noexcept { return int64_t(0); };
        const auto b3 = mjz::graph_ns::opt_ns::
            calculate_difference_constraint_bounds_checked<pi_version_v,
                                                           int64_t>(
                traversal_result_t<pi_version_v>{}, zero_w);
        if (!b3.empty())
          fail("constraints-zero-vars", seed);
        {
          // the same closure over a live two-node system : every
          // weight zero -- feasible , every bound 0 , no witness .
          std::vector<std::vector<uintlen_t>> rows2{{1}, {}};
          auto two = make_basic_forest<pi_version_v>(rows2);
          std::vector<uintlen_t> w3{};
          const auto b4 = mjz::graph_ns::opt_ns::
              calculate_difference_constraint_bounds_checked<pi_version_v,
                                                             int64_t>(
                  two, zero_w, &w3);
          if (b4.size() != 2 || b4[0] || b4[1] || !w3.empty())
            fail("constraints-zero-weight-live", seed);
          g_checks++;
        }
        g_checks++;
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
inline int
run_test_graph_fuzz_constraints_s19_difference_constraints(int argc,
                                                           char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s19_difference_constraints",
      [](fn::fuzz_state_t &st) { fn::s19_difference_constraints(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
