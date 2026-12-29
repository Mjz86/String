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
SOFTWARE.*/

// part of the split of the graph_fuzz monolith ; the s92 round : THE
// CONDENSATION-DAG FACE -- make_condensation_dag ( the alias face over
// the canon analysis ) pinned against a brute condensation : the
// partition ( every node lands in exactly one scc row , the row of the
// node it can reach-and-be-reached-from ) , the dag rows ( unit u -> v
// iff some arc crosses , no self arcs , sorted-unique ) and the
// full-cycle / empty degenerate seats .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_scc_s92_condensation_dag_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_scc_s92_condensation_dag_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s92_condensation_dag(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  MJZ_MAYBE_UNUSED const uintlen_t n = st.n;
  MJZ_MAYBE_UNUSED const uintlen_t first_entry = st.first_entry;
  MJZ_MAYBE_UNUSED auto &ref = st.ref;
  MJZ_MAYBE_UNUSED auto &rr = st.rr;
  std::printf("  [s92]\n");
  {
    // 92. the condensation dag : a random graph ( DAG / cyclic / mixed )
    //     condensed by make_condensation_dag ; the brute oracle walks
    //     the mutual-reachability partition by hand ( a plain
    //     transitive-closure over <= 13 nodes ) and builds the expected
    //     unit rows ; every face of the analysis must agree with it .
    {
      const uintlen_t shape = uintlen_t(g_div.mod(rng(), 3, seed));
      const uintlen_t sn = uintlen_t(2 + g_div.mod(rng(), 11, seed));
      std::vector<std::vector<uintlen_t>> ssuccs(sn);
      if (shape == 0) { // a DAG
        for (uintlen_t u = 0; u + 1 < sn; ++u) {
          const uintlen_t out = uintlen_t(g_div.mod(rng(), 4, seed));
          for (uintlen_t k = 0; k < out; ++k) {
            const uintlen_t span = sn - u - 1;
            const uintlen_t v = uintlen_t(u + 1 + g_div.mod(rng(), span, seed));
            ssuccs[u].push_back(v);
          }
        }
      } else if (shape == 1) { // arbitrary ( cycles welcome )
        for (uintlen_t u = 0; u < sn; ++u) {
          const uintlen_t out = uintlen_t(g_div.mod(rng(), 4, seed));
          for (uintlen_t k = 0; k < out; ++k)
            ssuccs[u].push_back(uintlen_t(g_div.mod(rng(), sn, seed)));
        }
      } else { // circles chained by one-ways
        for (uintlen_t u = 0; u < sn; ++u) {
          ssuccs[u].push_back((u + 1) % sn);
          if (u + 2 < sn && g_div.mod(rng(), 4, seed) == 0)
            ssuccs[u].push_back(u + 2);
        }
      }
      const auto sf = make_basic_forest<pi_version_v>(ssuccs);
      const scc_analysis_t<pi_version_v> an =
          make_condensation_dag<pi_version_v>(sf);
      // the brute closure : reach[u][v] over <= 13 nodes
      std::vector<std::vector<uint8_t>> reach(sn, std::vector<uint8_t>(sn, 0));
      for (uintlen_t u = 0; u < sn; ++u) {
        reach[u][u] = 1;
        for (uintlen_t v : ssuccs[u])
          reach[u][v] = 1;
      }
      for (uintlen_t k = 0; k < sn; ++k)
        for (uintlen_t u = 0; u < sn; ++u)
          if (reach[u][k])
            for (uintlen_t v = 0; v < sn; ++v)
              if (reach[k][v])
                reach[u][v] = 1;
      // the brute partition ( order-agnostic ) : the circles as SETS ,
      // matched to the analysis rows through the analysis 's own member
      // map -- the row ORDER is the kernel 's own ( not the brute 's )
      std::vector<uintlen_t> brute_circle_of(sn, uintlen_t(-1));
      uintlen_t brute_s{};
      for (uintlen_t u = 0; u < sn; ++u)
        if (brute_circle_of[u] == uintlen_t(-1)) {
          for (uintlen_t v = u; v < sn; ++v)
            if (reach[u][v] && reach[v][u])
              brute_circle_of[v] = brute_s;
          brute_s++;
        }
      if (an.sccs.node_count() != brute_s)
        fail("condensation-count", seed);
      // the analysis 's own member -> row map
      std::vector<uintlen_t> row_of(sn, uintlen_t(-1));
      for (uintlen_t r = 0; r < an.sccs.node_count(); ++r)
        for (uintlen_t m : an.sccs.get_row_of(r))
          row_of[m] = r;
      // every row is exactly the brute circle of its members , the
      // circle->row map is a bijection , the cycle bit honest
      std::vector<uint8_t> row_seen(an.sccs.node_count(), 0);
      for (uintlen_t m = 0; m < sn; ++m) {
        const uintlen_t r = row_of[m];
        if (r == uintlen_t(-1))
          fail("condensation-member-map", seed);
        if (row_seen[r]++)
          continue; // one check per row
        std::vector<uintlen_t> got(an.sccs.get_row_of(r).begin(),
                                   an.sccs.get_row_of(r).end());
        std::sort(got.begin(), got.end());
        std::vector<uintlen_t> want{};
        for (uintlen_t v = 0; v < sn; ++v)
          if (brute_circle_of[v] == brute_circle_of[m])
            want.push_back(v);
        if (got != want)
          fail("condensation-row", seed);
        bool want_cycle = want.size() > 1;
        for (uintlen_t w : want) // a self loop cycles a singleton too
          if (std::ranges::find(ssuccs[w], w) != ssuccs[w].end())
            want_cycle = true;
        if (bool(an.scc_has_cycle[r]) != want_cycle)
          fail("condensation-cycle-bit", seed);
      }
      // the dag rows : row u lists the successor row of every crossing
      // arc from u 's members ( canon = sorted + unique )
      std::vector<std::vector<uintlen_t>> unit_rows(an.sccs.node_count());
      for (uintlen_t m = 0; m < sn; ++m)
        for (uintlen_t v : ssuccs[m]) {
          const uintlen_t a = row_of[m];
          const uintlen_t b = row_of[v];
          if (a != b)
            unit_rows[a].push_back(b);
        }
      for (auto &row : unit_rows) {
        std::ranges::sort(row);
        row.erase(std::unique(row.begin(), row.end()), row.end());
      }
      if (an.dag_of_sccs.node_count() != an.sccs.node_count())
        fail("condensation-dag-count", seed);
      for (uintlen_t u = 0; u < unit_rows.size(); ++u) {
        std::vector<uintlen_t> got(an.dag_of_sccs.get_row_of(u).begin(),
                                   an.dag_of_sccs.get_row_of(u).end());
        if (got != unit_rows[u])
          fail("condensation-dag-row", seed);
      }
      // the alias-face intent : byte-for-byte the canon analysis
      const scc_analysis_t<pi_version_v> canon =
          calculate_strongly_connected_components_canon_analysis<pi_version_v>(
              sf);
      if (an.dag_of_sccs.nodes_index != canon.dag_of_sccs.nodes_index ||
          an.dag_of_sccs.edges != canon.dag_of_sccs.edges)
        fail("condensation-alias-face", seed);
      g_checks++;
    }
    // the degenerate seats : empty and the full cycle .
    {
      const auto empty = make_basic_forest<pi_version_v>(
          std::vector<std::vector<uintlen_t>>{});
      const scc_analysis_t<pi_version_v> ea =
          make_condensation_dag<pi_version_v>(empty);
      if (ea.sccs.node_count() || ea.dag_of_sccs.edge_count())
        fail("condensation-empty", seed);
      g_checks++;
      std::vector<std::vector<uintlen_t>> cyc(3);
      for (uintlen_t i = 0; i < 3; ++i)
        cyc[i] = {(i + 1) % 3};
      const auto cf = make_basic_forest<pi_version_v>(cyc);
      const scc_analysis_t<pi_version_v> ca =
          make_condensation_dag<pi_version_v>(cf);
      if (ca.sccs.node_count() != 1 || ca.dag_of_sccs.edge_count() != 0 ||
          !ca.scc_has_cycle[0])
        fail("condensation-full-cycle", seed);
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
inline int run_test_graph_fuzz_scc_s92_condensation_dag(int argc, char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s92_condensation_dag",
      [](fn::fuzz_state_t &st) { fn::s92_condensation_dag(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_fuzz_scc_s92_condensation_dag_FILE_
