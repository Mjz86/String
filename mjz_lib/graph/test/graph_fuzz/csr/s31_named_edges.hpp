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

// the s31 round of the graph fuzz campaign .
// part of the split of the graph_fuzz monolith ( session 10 ) ;
// a proper standalone header since the independence round : the
// section carries its own includes ( the shared fuzz harness and
// the std headers it uses ) ; ../graph_fuzz.hpp still pulls every
// section in the monolith order .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_csr_s31_named_edges_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_csr_s31_named_edges_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s31_named_edges(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  MJZ_MAYBE_UNUSED const uintlen_t n = st.n;
  MJZ_MAYBE_UNUSED const uintlen_t first_entry = st.first_entry;
  MJZ_MAYBE_UNUSED auto &ref = st.ref;
  MJZ_MAYBE_UNUSED auto &rr = st.rr;
  std::printf("  [s31]\n");
  {
    // 31. the named edges graph : random named pairs against the brute
    //     CSR — the kept edges sort ( src , dest , pair index ) , the vars
    //     renumber sorted unique ( a dropped edge 's endpoints still keep
    //     their empty rows ) , the index queries round trip and the absent
    //     vars answer - 1 .
    {
      const uintlen_t pair_count = uintlen_t(g_div.mod(rng(), 12, seed));
      const uintlen_t var_space = uintlen_t(1 + g_div.mod(rng(), 12, seed));
      std::vector<pair_t<uintlen_t, uintlen_t>> pairs(pair_count);
      std::vector<uint8_t> keep(pair_count);
      for (uintlen_t k = 0; k < pair_count; ++k) {
        pairs[k] = {uintlen_t(g_div.mod(rng(), var_space, seed)),
                    uintlen_t(g_div.mod(rng(), var_space, seed))};
        keep[k] = uint8_t(g_div.mod(rng(), 100, seed) < 70);
      }
      std::map<uintlen_t, std::array<uintlen_t, 5>> edge_map{};
      std::map<uintlen_t, uintlen_t> node_map{};
      graph_from_sparse_id_edges_t<pi_version_v> ng(
          // the named arcs as ids : { pair index , src var , dest var }
          std::views::iota(uintlen_t(), pair_count) |
              std::views::transform([&](uintlen_t k) noexcept {
                return edge_id_t<pi_version_v>{+k, +pairs[k].first,
                                               +pairs[k].second};
              }),
          [&](edge_id_t<pi_version_v> edge_id) noexcept {
            return !!keep[edge_id.index];
          },
          [&](edge_id_t<pi_version_v> old_edge,
              edge_id_t<pi_version_v> new_edge) noexcept {
            edge_map[old_edge.index] = {new_edge.index, old_edge.from,
                                        new_edge.from, old_edge.to,
                                        new_edge.to};
          },
          [&](uintlen_t var, uintlen_t new_index) noexcept {
            node_map[var] = new_index;
          });
      // the brute : all endpoints renumber sorted unique , the kept rows
      // are ( src , dest , pair index ) ordered .
      std::vector<uintlen_t> want_vars{};
      for (auto &&[src, dest] : pairs) {
        want_vars.push_back(src);
        want_vars.push_back(dest);
      }
      std::ranges::sort(want_vars);
      want_vars.erase(std::unique(want_vars.begin(), want_vars.end()),
                      want_vars.end());
      if (ng.sorted_var_of_index != want_vars)
        fail("named-edges-vars", seed);
      std::vector<tuple_t<uintlen_t, uintlen_t, uintlen_t>> want_pairs{};
      for (uintlen_t k = 0; k < pair_count; ++k)
        if (keep[k])
          want_pairs.push_back(tuple_t<uintlen_t, uintlen_t, uintlen_t>{
              pairs[k].first, pairs[k].second, k});
      std::ranges::sort(want_pairs);
      std::vector<uintlen_t> want_nodes_index{}, want_edges{};
      {
        uintlen_t j = 0;
        uintlen_t edge_ordinal = 0;
        for (auto &&[src, dest, k] : want_pairs) {
          while (j < want_vars.size() && want_vars[j] <= src) {
            if (node_map[want_vars[j]] != j)
              fail("named-edges-node-map", seed);
            want_nodes_index.push_back(want_edges.size());
            j++;
          }
          const uintlen_t dest_id = uintlen_t(
              std::ranges::lower_bound(want_vars, dest) - want_vars.begin());
          const uintlen_t src_id = j - 1;
          const auto found = edge_map.find(uintlen_t(k));
          if (found == edge_map.end() ||
              found->second != std::array<uintlen_t, 5>{edge_ordinal, src,
                                                        src_id, dest, dest_id})
            fail("named-edges-edge-map", seed);
          edge_ordinal++;
          want_edges.push_back(dest_id);
        }
        while (j < want_vars.size()) {
          if (node_map[want_vars[j]] != j)
            fail("named-edges-node-map", seed);
          want_nodes_index.push_back(want_edges.size());
          j++;
        }
      }
      if (ng.graph.nodes_index != want_nodes_index ||
          ng.graph.edges != want_edges)
        fail("named-edges-csr", seed);
      // the queries : present vars round trip , absent vars answer - 1 .
      for (uintlen_t var = 0; var < var_space + 3; ++var) {
        const bool present =
            !want_vars.empty() && std::ranges::binary_search(want_vars, var);
        const uintlen_t idx = ng.get_index_of(var);
        const uintlen_t checked = ng.checked_get_index_of(var);
        const uintlen_t lower = uintlen_t(
            std::ranges::lower_bound(want_vars, var) - want_vars.begin());
        if (idx != lower)
          fail("named-edges-lower-bound", seed);
        if (present) {
          if (checked != idx || idx == uintlen_t(-1) ||
              ng.get_var_of(idx) != var)
            fail("named-edges-roundtrip", seed);
        } else if (checked != uintlen_t(-1)) {
          fail("named-edges-absent", seed);
        }
        g_checks++;
      }
      // the degenerate : zero pairs answer an empty graph .
      {
        std::vector<edge_id_t<pi_version_v>> no_pairs{};
        uintlen_t mapped_arcs = 0, indexed_arcs = 0;
        graph_from_sparse_id_edges_t<pi_version_v> empty_g(
            no_pairs, [](edge_id_t<pi_version_v>) noexcept { return true; },
            [&](edge_id_t<pi_version_v>, edge_id_t<pi_version_v>) noexcept {
              mapped_arcs++;
            },
            [&](uintlen_t, uintlen_t) noexcept { indexed_arcs++; });
        if (!(empty_g.graph.nodes_index.empty() &&
              empty_g.graph.edges.empty() &&
              empty_g.sorted_var_of_index.empty()))
          fail("named-edges-empty", seed);
        if (empty_g.checked_get_index_of(0) != uintlen_t(-1))
          fail("named-edges-empty-absent", seed);
        // zero pairs ride zero streams : both callbacks stay silent
        if (mapped_arcs || indexed_arcs)
          fail("named-edges-empty-silent-stream", seed);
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
inline int run_test_graph_fuzz_csr_s31_named_edges(int argc, char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s31_named_edges",
      [](fn::fuzz_state_t &st) { fn::s31_named_edges(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
