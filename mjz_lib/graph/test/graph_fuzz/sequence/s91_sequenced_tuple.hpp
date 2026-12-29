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

// part of the split of the graph_fuzz monolith ; the s91 round : THE
// TUPLE FACE OF THE SEQUENCED-COMPONENTS FAMILY -- the author 's 31ea88a
// wrapper ( calculate_graph_sequenced_components_tuple ) carves the pair
// face 's packed 2n+s arena into four named regions ; this round pins
// every region against the pair face ( they must agree element-for-
// element on every input ) and the wave count against the brute unit
// schedule .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_sequence_s91_sequenced_tuple_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_sequence_s91_sequenced_tuple_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s91_sequenced_tuple(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  MJZ_MAYBE_UNUSED const uintlen_t n = st.n;
  MJZ_MAYBE_UNUSED const uintlen_t first_entry = st.first_entry;
  MJZ_MAYBE_UNUSED auto &ref = st.ref;
  MJZ_MAYBE_UNUSED auto &rr = st.rr;
  std::printf("  [s91]\n");
  {
    // 91. the tuple face vs the pair face : on a random graph ( DAG or
    //     cyclic ) the tuple 's four regions must equal the pair 's
    //     packed arena segment-for-segment , and the wave count must
    //     equal the brute unit-wave count over the condensation .
    {
      const bool is_dag = g_div.mod(rng(), 2, seed) == 0;
      const uintlen_t sn = uintlen_t(2 + g_div.mod(rng(), 11, seed));
      std::vector<std::vector<uintlen_t>> ssuccs(sn);
      if (is_dag) {
        for (uintlen_t u = 0; u + 1 < sn; ++u) {
          const uintlen_t out = uintlen_t(g_div.mod(rng(), 4, seed));
          for (uintlen_t k = 0; k < out; ++k) {
            const uintlen_t span = sn - u - 1;
            const uintlen_t v = uintlen_t(u + 1 + g_div.mod(rng(), span, seed));
            ssuccs[u].push_back(v);
            if (g_div.mod(rng(), 5, seed) == 0)
              ssuccs[u].push_back(v); // a duplicate edge
          }
        }
      } else {
        for (uintlen_t u = 0; u < sn; ++u) {
          const uintlen_t out = uintlen_t(g_div.mod(rng(), 4, seed));
          for (uintlen_t k = 0; k < out; ++k)
            ssuccs[u].push_back(uintlen_t(g_div.mod(rng(), sn, seed)));
        }
        if (g_div.mod(rng(), 3, seed) == 0)
          ssuccs[uintlen_t(g_div.mod(rng(), sn, seed))].push_back(
              uintlen_t(g_div.mod(rng(), sn, seed))); // a self loop
      }
      const auto sf = make_basic_forest<pi_version_v>(ssuccs);
      const traversal_result_t<pi_version_v> sccs =
          calculate_strongly_connected_components<pi_version_v>(sf);
      const uintlen_t s = sccs.node_count();
      // the unit graph : scc u -> scc v for every crossing arc ( dedup )
      std::vector<std::vector<uintlen_t>> unit_rows(s);
      {
        std::vector<uintlen_t> scc_of(sn, uintlen_t(-1));
        for (uintlen_t u = 0; u < s; ++u)
          for (uintlen_t m : sccs.get_row_of(u))
            scc_of[m] = u;
        for (uintlen_t m = 0; m < sn; ++m)
          for (uintlen_t v : ssuccs[m]) {
            const uintlen_t a = scc_of[m];
            const uintlen_t b = scc_of[v];
            if (a != b)
              unit_rows[a].push_back(b);
          }
        for (auto &row : unit_rows) {
          std::ranges::sort(row);
          row.erase(std::unique(row.begin(), row.end()), row.end());
        }
      }
      const auto unit = make_basic_forest<pi_version_v>(unit_rows);
      // the brute unit-wave count ( Kahn over the condensation )
      std::vector<uintlen_t> in_deg(s, 0);
      for (uintlen_t u = 0; u < s; ++u)
        for (uintlen_t v : unit_rows[u])
          in_deg[v]++;
      std::vector<uintlen_t> que(s, 0);
      uintlen_t head{};
      uintlen_t tail{};
      for (uintlen_t i = 0; i < s; ++i) {
        que[head] = i;
        head += !in_deg[i];
      }
      uintlen_t brute_waves{};
      while (head != tail) {
        brute_waves++;
        const uintlen_t stop = head;
        for (uintlen_t qi = tail; qi < stop; ++qi)
          for (uintlen_t v : unit_rows[que[qi]])
            if (!--in_deg[v])
              que[head++] = v;
        tail = stop;
      }
      const auto pair =
          calculate_graph_sequenced_components<pi_version_v>(sccs, sf);
      const auto tup =
          calculate_graph_sequenced_components_tuple<pi_version_v>(sccs, sf);
      if (std::get<3>(tup) != pair.second)
        fail("tuple-wave-count", seed);
      if (uintlen_t(std::get<0>(tup).size()) != sn ||
          uintlen_t(std::get<1>(tup).size()) != sn ||
          uintlen_t(std::get<2>(tup).size()) != s)
        fail("tuple-region-sizes", seed);
      for (uintlen_t i = 0; i < sn; ++i) {
        if (std::get<0>(tup)[i] != pair.first[i])
          fail("tuple-region-numbers", seed);
        if (std::get<1>(tup)[i] != pair.first[sn + i])
          fail("tuple-region-map", seed);
      }
      for (uintlen_t i = 0; i < s; ++i)
        if (std::get<2>(tup)[i] != pair.first[sn * 2 + i])
          fail("tuple-region-order", seed);
      if (pair.second != intlen_t(brute_waves))
        fail("tuple-brute-waves", seed);
      g_checks++;
    }
    // the degenerate seats : the empty graph and the all-cycle graph .
    {
      const auto empty = make_basic_forest<pi_version_v>(
          std::vector<std::vector<uintlen_t>>{});
      const traversal_result_t<pi_version_v> esccs =
          calculate_strongly_connected_components<pi_version_v>(empty);
      const auto [eq, ewc] =
          calculate_graph_sequenced_components<pi_version_v>(esccs, empty);
      const auto etup =
          calculate_graph_sequenced_components_tuple<pi_version_v>(esccs,
                                                                   empty);
      if (!eq.empty() || ewc || !std::get<0>(etup).empty() || std::get<3>(etup))
        fail("tuple-empty-graph", seed);
      g_checks++;

      std::vector<std::vector<uintlen_t>> cyc(4);
      for (uintlen_t i = 0; i < 4; ++i)
        cyc[i] = {(i + 1) % 4};
      const auto cf = make_basic_forest<pi_version_v>(cyc);
      const traversal_result_t<pi_version_v> csccs =
          calculate_strongly_connected_components<pi_version_v>(cf);
      const auto ctup =
          calculate_graph_sequenced_components_tuple<pi_version_v>(csccs, cf);
      if (csccs.node_count() != 1 || std::get<3>(ctup) != 1 ||
          std::get<2>(ctup)[0] != 0)
        fail("tuple-full-cycle", seed);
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
inline int run_test_graph_fuzz_sequence_s91_sequenced_tuple(int argc,
                                                            char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s91_sequenced_tuple",
      [](fn::fuzz_state_t &st) { fn::s91_sequenced_tuple(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_fuzz_sequence_s91_sequenced_tuple_FILE_
