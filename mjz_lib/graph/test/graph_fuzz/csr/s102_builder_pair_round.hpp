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

// the s102 round : the author 's 3dfa1cc rider ( his " i did somthing
// better i think , now fi=uzz test the new functions and use them
// instead of make_basic_inv_forest_spanned " ask ) -- the NEW csr
// builder faces fuzzed against the hand oracles :
//   - the direct split : basic_forest_sizes + fill_basic_forest ( the
//     mid-array resume seats -- the node/edge offsets + the returned
//     pair ) + make_basic_forest ( the sized resize+fill rework ) +
//     make_basic_forest_pass + append_basic_forest ( the pre-filled
//     forest + the second half ) against the naive rows oracle ,
//   - THE PAIR ( make_edge_count_setup_inv_csr_nodes_index + _ends )
//     in the inv arm : the callback contract ( the node_size calls
//     per slot , the begin/end brackets per row , the edge_map
//     ordinals + slots ) , the + 1 scratch seat ( the shifted hand --
//     the ends ' post-increments self-heal the slots into the
//     next-row starts , the pop_back 's arena twin ) , the view
//     rides the starts + the EXACT fill -- NO sentinel ( the 99710bb
//     + d86caea + e7e5df5 ruling : the lib 's CSR never had one ,
//     basic_forest_t::invariant ( ) pins it ) ,
//   - the RECTANGULAR draws : many rows into few slots ( the sweep 's
//     own shape -- the prefix rides the SLOTS not the rows ) , the
//     rows-short-of-slots tail , the junk edges ( >= the slot count ,
//     skipped everywhere ) , the degenerate empties ( zero slots ,
//     zero rows ) ,
//   - the undirect arm ( both_directions ) : the direct pair call with
//     the 3-arg edge_map against the hand undirected twin .
// appended , the stream stays put .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_csr_s102_builder_pair_round_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_csr_s102_builder_pair_round_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_graph_gen.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s102_builder_pair_round(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  {
    {
      // ---------- the direct split ----------
      // the naive rows oracle : the starts + the concatenation
      const auto naive = [](const auto &rows_) noexcept {
        std::vector<uintlen_t> nodes_{};
        std::vector<uintlen_t> edges_{};
        for (const auto &row : rows_) {
          nodes_.push_back(uintlen_t(edges_.size()));
          for (uintlen_t e : row)
            edges_.push_back(e);
        }
        return pair_t<std::vector<uintlen_t>, std::vector<uintlen_t>>{nodes_,
                                                                      edges_};
      };
      const uintlen_t rn = uintlen_t(rng() % 10); // the empty arm included
      std::vector<std::vector<uintlen_t>> rows(rn);
      uintlen_t total{};
      for (uintlen_t u = 0; u < rn; ++u) {
        const uintlen_t deg = uintlen_t(rng() % 4);
        for (uintlen_t k = 0; k < deg; ++k)
          rows[u].push_back(uintlen_t(rng() % (rn + 3))); // + junk values
        total += uintlen_t(rows[u].size());
      }
      const auto [want_nodes, want_edges] = naive(rows);
      // ( 1 ) the sizes
      const auto [sz_n, sz_e] = basic_forest_sizes<pi_version_v>(rows);
      if (sz_n != rn || sz_e != total)
        fail("pair-round-sizes", seed);
      // ( 2 ) the reworked make ( the sized resize + fill )
      const auto made = make_basic_forest<pi_version_v>(rows);
      if (made.nodes_index != want_nodes || made.edges != want_edges)
        fail("pair-round-make", seed);
      if (!made.invariant())
        fail("pair-round-make-invariant", seed);
      // ( 3 ) the pass twin ( the push_back way )
      const auto passed = make_basic_forest_pass<pi_version_v>(rows);
      if (passed.nodes_index != want_nodes || passed.edges != want_edges)
        fail("pair-round-pass", seed);
      // ( 4 ) the append : a pre-filled forest + the second half
      // ( 5 ) the fill : the mid-array resume + the returned pair
      if (rn) {
        const uintlen_t cut = uintlen_t(rng() % (rn + 1));
        std::vector<std::vector<uintlen_t>> half_a(
            rows.begin(), rows.begin() + intlen_t(cut));
        std::vector<std::vector<uintlen_t>> half_b(rows.begin() + intlen_t(cut),
                                                   rows.end());
        const auto [wa, _ea] = naive(half_a);
        const auto [wn, we] = naive(rows);
        (void)wa;
        // the append seat
        auto appended = make_basic_forest_pass<pi_version_v>(half_a);
        append_basic_forest<pi_version_v>(appended, half_b);
        if (appended.nodes_index != wn || appended.edges != we)
          fail("pair-round-append", seed);
        // the fill seats : the two halves at their own offsets
        traversal_result_t<pi_version_v> filled_forest{};
        filled_forest.nodes_index.resize(rn);
        filled_forest.edges.resize(total);
        const auto [fa, fe] =
            fill_basic_forest<pi_version_v>(filled_forest, half_a, 0, 0);
        if (fa != cut || fe != uintlen_t(naive(half_a).second.size()))
          fail("pair-round-fill-half", seed);
        const auto [fb, fbe] =
            fill_basic_forest<pi_version_v>(filled_forest, half_b, fa, fe);
        if (fb != rn || fbe != total)
          fail("pair-round-fill-tail", seed);
        if (filled_forest.nodes_index != wn || filled_forest.edges != we)
          fail("pair-round-fill-combined", seed);
      }
      g_checks++;
    }
    {
      // ---------- the pair : the inv arm ( both_directions false ) ----------
      // the RECTANGULAR draws : the node slots independent of the rows
      // ( many rows into few slots -- the sweep 's own shape ) + the
      // junk edges + the degenerate empties
      const uintlen_t m = uintlen_t(rng() % 7); // the zero-slot arm included
      const uintlen_t rc = m * 2 + 3 + uintlen_t(rng() % 9);
      std::vector<std::vector<uintlen_t>> rows(rc);
      for (uintlen_t u = 0; u < rc; ++u) {
        const uintlen_t deg = uintlen_t(rng() % 3);
        for (uintlen_t k = 0; k < deg; ++k)
          rows[u].push_back(uintlen_t(rng() % (m + 2))); // + junk ( >= m )
      }
      // the hand bucket oracle : the inv rows in the scan order + the
      // callback contracts
      std::vector<std::vector<uintlen_t>> want(m);
      std::vector<uintlen_t> want_ordinals{};
      std::vector<uintlen_t> want_begin{};
      std::vector<uintlen_t> want_end{};
      uintlen_t ordinal{};
      uintlen_t valid{};
      for (uintlen_t u = 0; u < rc; ++u) {
        want_begin.push_back(u);
        for (uintlen_t v : rows[u]) {
          if (m <= v) {
            ordinal++;
            continue; // the junk skip : no scatter , no map , no size
          }
          want_ordinals.push_back(ordinal);
          want[v].push_back(u);
          ordinal++;
          valid++;
        }
        want_end.push_back(u);
      }
      // the pair on the scratch seats : the + 1 leading zero ( the
      // shifted hand ) , the edges scratch rides the whole flatten (
      // >= the fill -- the arena discipline )
      std::vector<uintlen_t> nodes(m + 1, 0);
      std::vector<uintlen_t> edges(ordinal, 0);
      std::vector<uintlen_t> csizes{};
      std::vector<uintlen_t> cbegin{};
      std::vector<uintlen_t> cend{};
      std::vector<uintlen_t> emap{};
      const std::span<uintlen_t> nds = std::span(nodes).subspan(1, m);
      const uintlen_t filled =
          make_edge_count_setup_inv_csr_nodes_index<false, pi_version_v>(
              nds, rows, [&](uintlen_t, uintlen_t cnt) noexcept {
                csizes.push_back(cnt);
              });
      if (filled != valid)
        fail("pair-round-fill-count", seed);
      if (csizes.size() != m)
        fail("pair-round-size-total", seed);
      for (uintlen_t v = 0; v < m; ++v)
        if (csizes[v] != uintlen_t(want[v].size()))
          fail("pair-round-size-order", seed);
      make_edge_count_setup_inv_csr_nodes_index_ends<false, pi_version_v>(
          edges, nds, rows,
          [&](uintlen_t ord_, uintlen_t inv_) noexcept {
            emap.push_back(ord_);
            emap.push_back(inv_);
          },
          [&](uintlen_t u) noexcept { cbegin.push_back(u); },
          [&](uintlen_t u) noexcept { cend.push_back(u); });
      // the callback contract : the brackets sandwich every row , the
      // ordinals r the flattened seats ( the junk keeps its ordinal )
      if (cbegin != want_begin || cend != want_end)
        fail("pair-round-brackets", seed);
      if (emap.size() != 2 * valid)
        fail("pair-round-map-total", seed);
      for (uintlen_t k = 0; k < valid; ++k) {
        if (emap[2 * k] != want_ordinals[k])
          fail("pair-round-map-order", seed);
        if (edges[emap[2 * k + 1]] ==
            uintlen_t(-1)) // never : keeps the slot read honest
          fail("pair-round-map-slot", seed);
      }
      // the no-sentinel view : the starts + the EXACT fill ( the
      // invariant 's own rule -- the last row ends at the fill )
      const basic_forest_t<pi_version_v, std::span<uintlen_t>> view{
          .edges = std::span(edges).subspan(0, filled),
          .nodes_index = std::span(nodes).subspan(0, m)};
      if (!view.invariant())
        fail("pair-round-view-invariant", seed);
      if (view.node_count() != m || view.edge_count() != filled)
        fail("pair-round-view-shape", seed);
      for (uintlen_t v = 0; v < m; ++v) {
        const auto row = view.get_row_of(v);
        if (row.size() != want[v].size())
          fail("pair-round-view-row-size", seed);
        uintlen_t k = 0;
        for (uintlen_t x : row)
          if (x != want[v][k++])
            fail("pair-round-view-row-content", seed);
      }
      // the k-th map slot holds the source row of the k-th valid edge
      {
        uintlen_t flat{};
        uintlen_t seen{};
        for (uintlen_t u = 0; u < rc && seen < valid; ++u) {
          for (uintlen_t v : rows[u]) {
            if (m <= v) {
              flat++;
              continue;
            }
            if (edges[emap[2 * seen + 1]] != u)
              fail("pair-round-map-source", seed);
            flat++;
            seen++;
          }
        }
        (void)flat;
      }
      g_checks++;
    }
    {
      // ---------- the pair : the undirect arm ( both_directions ) ----------
      // the square draws ( the undirect rows ARE the slots ) : every
      // directed edge u -> v joins both rows ( the multiset union )
      const uintlen_t m = 2 + uintlen_t(rng() % 6);
      std::vector<std::vector<uintlen_t>> rows(m);
      uintlen_t total{};
      for (uintlen_t u = 0; u < m; ++u) {
        const uintlen_t deg = uintlen_t(rng() % 4);
        for (uintlen_t k = 0; k < deg; ++k)
          rows[u].push_back(uintlen_t(rng() % m)); // all valid ( < m )
        total += uintlen_t(rows[u].size());
      }
      std::vector<std::vector<uintlen_t>> want(m);
      std::vector<uintlen_t> flat_from{};
      std::vector<uintlen_t> flat_to{};
      for (uintlen_t u = 0; u < m; ++u)
        for (uintlen_t v : rows[u]) {
          want[u].push_back(v);
          want[v].push_back(u);
          flat_from.push_back(u);
          flat_to.push_back(v);
        }
      std::vector<uintlen_t> nodes(m + 1, 0);
      std::vector<uintlen_t> csizes{};
      const uintlen_t filled =
          make_edge_count_setup_inv_csr_nodes_index<true, pi_version_v>(
              std::span(nodes).subspan(1, m), rows,
              [&](uintlen_t, uintlen_t cnt) noexcept {
                csizes.push_back(cnt);
              });
      if (filled != 2 * total)
        fail("pair-round-undirect-fill-count", seed);
      for (uintlen_t v = 0; v < m; ++v)
        if (csizes[v] != uintlen_t(want[v].size()))
          fail("pair-round-undirect-size", seed);
      std::vector<uintlen_t> edges(filled, 0);
      std::vector<uintlen_t> emap{};
      make_edge_count_setup_inv_csr_nodes_index_ends<true, pi_version_v>(
          edges, std::span(nodes).subspan(1, m), rows,
          [&](uintlen_t ord_, uintlen_t fwd_, uintlen_t inv_) noexcept {
            emap.push_back(ord_);
            emap.push_back(fwd_);
            emap.push_back(inv_);
          },
          dummy_lambda_t{}, dummy_lambda_t{});
      if (emap.size() != 3 * total)
        fail("pair-round-undirect-map-total", seed);
      for (uintlen_t k = 0; k < total; ++k) {
        if (emap[3 * k] != k)
          fail("pair-round-undirect-map-order", seed);
        if (edges[emap[3 * k + 1]] != flat_to[k] ||
            edges[emap[3 * k + 2]] != flat_from[k])
          fail("pair-round-undirect-map-slots", seed);
      }
      // the no-sentinel view : the rows r the sorted multiset unions
      const basic_forest_t<pi_version_v, std::span<uintlen_t>> view{
          .edges = std::span(edges).subspan(0, filled),
          .nodes_index = std::span(nodes).subspan(0, m)};
      if (!view.invariant())
        fail("pair-round-undirect-view-invariant", seed);
      for (uintlen_t v = 0; v < m; ++v) {
        const auto row = view.get_row_of(v);
        if (row.size() != want[v].size())
          fail("pair-round-undirect-row-size", seed);
        std::vector<uintlen_t> got_row(row.begin(), row.end());
        std::vector<uintlen_t> want_row(want[v]);
        std::ranges::sort(got_row);
        std::ranges::sort(want_row);
        if (got_row != want_row)
          fail("pair-round-undirect-row-content", seed);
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
inline int run_test_graph_fuzz_csr_s102_builder_pair_round(int argc,
                                                           char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s102_builder_pair_round",
      [](fn::fuzz_state_t &st) { fn::s102_builder_pair_round(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
