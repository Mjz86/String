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

// the s45f entry of the graph fuzz campaign : the undirect-forest
// round -- the author 's upstream ask ( the 9371a89 prompt ) . the
// kernel had no caller and no fuzz entry before this round ( the
// 29f4789 round only noted the wrappers ) ; this section rides the
// shared s45 graph ( self loops and multi edges included , the
// stream is unchanged ) and pins the whole contract : the param pair ,
// the per-node size walk , the row multisets , the three-slot edge
// map , and the two wrapper faces against the callbacked answer .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_csr_s45f_undirect_forest_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_csr_s45f_undirect_forest_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_graph_gen.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s45f_undirect_forest_from_directed(fuzz_state_t &st,
                                               const fuzz_graph_t &g) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  MJZ_MAYBE_UNUSED const uintlen_t n = st.n;
  MJZ_MAYBE_UNUSED const uintlen_t first_entry = st.first_entry;
  MJZ_MAYBE_UNUSED auto &ref = st.ref;
  MJZ_MAYBE_UNUSED auto &rr = st.rr;
  {
    {
      // the reference rows : for every directed edge u -> v the
      // undirect row of u gains v and the undirect row of v gains u
      // ( self loops land twice in the same row , multi edges too )
      std::vector<std::vector<uintlen_t>> want_rows(g.n);
      for (uintlen_t u = 0; u < g.n; ++u) {
        for (uintlen_t v : g.succs[u]) {
          want_rows[u].push_back(v);
          want_rows[v].push_back(u);
        }
      }

      // the callbacked undirect forest : the callback contract
      std::vector<uintlen_t> nsz{};
      std::vector<uintlen_t> emap{};
      uintlen_t param_nodes = 0;
      uintlen_t param_edges = 0;
      const auto undir = make_basic_undirect_forest_from_directed<pi_version_v>(
          g.succs, g.n,
          [&](uintlen_t old_e, uintlen_t fwd_e, uintlen_t inv_e) noexcept {
            emap.push_back(old_e);
            emap.push_back(fwd_e);
            emap.push_back(inv_e);
          },
          [&](uintlen_t node, uintlen_t cnt) noexcept {
            nsz.push_back(node);
            nsz.push_back(cnt);
          },
          [&](uintlen_t nodes, uintlen_t edges) noexcept {
            param_nodes = nodes;
            param_edges = edges;
          });

      // the param pair and the whole shape
      if (param_nodes != g.n || param_edges != 2 * g.succs_f.edge_count())
        fail("undirect-param", seed);
      if (undir.node_count() != g.n || undir.edge_count() != param_edges)
        fail("undirect-shape", seed);

      // the per-node size walk : node order , and the row is the
      // multiset union of the out targets and the in sources
      for (uintlen_t u = 0; u < g.n; ++u) {
        if (nsz[2 * u] != u || nsz[2 * u + 1] != want_rows[u].size())
          fail("undirect-size", seed);
        const auto row = undir.range()[u];
        if (row.size() != want_rows[u].size())
          fail("undirect-row-size", seed);
        std::vector<uintlen_t> got_row(row.begin(), row.end());
        std::vector<uintlen_t> want_row = want_rows[u];
        std::ranges::sort(got_row);
        std::ranges::sort(want_row);
        if (got_row != want_row)
          fail("undirect-row-content", seed);
      }

      // the k-th edge_map call : directed edge k ( from , to ) rides
      // ( the fwd slot of the from-row holding to , the inv slot of
      // the to-row holding from ) ; the walk is the scan order
      if (emap.size() != 3 * g.succs_f.edge_count())
        fail("undirect-map-total", seed);
      for (uintlen_t k = 0; k < g.succs_f.edge_count(); ++k) {
        const uintlen_t old_e = emap[3 * k];
        const uintlen_t fwd_e = emap[3 * k + 1];
        const uintlen_t inv_e = emap[3 * k + 2];
        if (old_e != k)
          fail("undirect-map-order", seed);
        const uintlen_t u = g.succs_f.get_edge_from(k);
        const uintlen_t v = g.succs_f.get_edge_to(k);
        if (undir.get_edge_from(fwd_e) != u || undir.get_edge_to(fwd_e) != v)
          fail("undirect-map-fwd", seed);
        if (undir.get_edge_from(inv_e) != v || undir.get_edge_to(inv_e) != u)
          fail("undirect-map-inv", seed);
      }

      // the two wrapper faces : the same csr as the callbacked answer
      {
        const auto undir_n =
            make_basic_undirect_forest_from_directed<pi_version_v>(g.succs,
                                                                   g.n);
        const auto undir_deduced =
            make_basic_undirect_forest_from_directed<pi_version_v>(g.succs);
        if (undir_n.nodes_index != undir.nodes_index ||
            undir_n.edges != undir.edges)
          fail("undirect-wrapper", seed);
        if (undir_deduced.nodes_index != undir.nodes_index ||
            undir_deduced.edges != undir.edges)
          fail("undirect-deduced", seed);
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
run_test_graph_fuzz_csr_s45f_undirect_forest_from_directed(int argc,
                                                           char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s45f_undirect_forest_from_directed",
      [](fn::fuzz_state_t &st) {
        auto &rng = st.rng;
        const uint64_t seed = st.seed;
        fn::fuzz_graph_t g = fn::make_fuzz_graph(rng, seed, 3, 11, 4);
        fn::s45f_undirect_forest_from_directed(st, g);
      });
}
} // namespace mjz::graph_ns::test_ns

#endif
