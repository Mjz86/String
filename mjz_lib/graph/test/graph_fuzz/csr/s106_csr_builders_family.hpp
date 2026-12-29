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

// s106_csr_builders_family.hpp -- THE CSR BUILDER / VIEW FAMILY ROUND : the
// builder + view face of csr.hpp taken as one family -- the sizes / pass
// split , the filtered forward twin , the edgeless trio ( the zeros view ,
// the owning zero starts , the view of a primary ) , THE PAIR (
// make_edge_count_setup_inv_csr_nodes_index + _ends -- the counts into the
// shifted slots , the scan turning them into the starts , the ends '
// post-increments self-healing the slots into the next-row starts ) , the
// callbacked inv builder + its plain twins , the filtered inv twin , the
// undirect family , the parents-includes builder , the data-map family ,
// the bijection twins , the named-edge ctor -- every face against a
// plain-C++ hand mirror , the garbage edges ( the -1 + the out-of-range +
// the huge bit ) on every face whose skip rule owns them , the empty boards
// everywhere :
// ( s106a ) the sizes / pass split -- the counts vs the hand loop , the
//   pass-built forest vs the naive rows ( the junk rides the edge values --
//   the forward face never validates ) , the empty boards ;
// ( s106b ) the filtered forward twin -- the default filter drops ONLY the
//   -1 's , the out-of-range junk rides through ;
// ( s106c ) the edgeless trio -- the zeros views vs the owning zero starts
//   vs the view of the primary , the zero-node corner ;
// ( s106d ) THE PAIR false -- the rectangular draw ( many rows into few
//   slots ) : the fill count , the size walk in node order , the ordinals
//   ride the FULL flatten ( the junk keeps its ordinal ) , the
//   no-sentinel view rows ;
// ( s106e ) THE PAIR true -- the square draw : the exact edges array + the
//   exact starts + the 3-slot map against the shared-cursor hand walk (
//   the inv before the fwd , a self loop 's two slots adjacent ) ;
// ( s106f ) the callbacked inv builder + the plain twins -- the full
//   callback contract against the hand transpose ( the skip rule owns the
//   garbage ) ;
// ( s106g ) the filtered inv twin -- the < slot-count filter , the padded
//   slot count , the deduced spelling ;
// ( s106h ) the undirect family -- the 5-arg contract + the two wrapper
//   spellings against the hand undirected twin ;
// ( s106i ) the parents-includes builder -- the ascending child order , the
//   includes veto , the all-veto + the empty boards ;
// ( s106j ) the data-map family -- the forward flat carry + the inv
//   scatter ( the k-th VALID edge of a row consumes the row 's k-th data
//   seat , the junk edges ' seats go to the later valid ones ) ;
// ( s106k ) the bijection twins -- the round trip + the slot semantics +
//   the two spellings , the clean board only ( a junk ordinal would
//   overrun the valid-sized map -- the oob tripwire is not this seat 's
//   job ) ;
// ( s106l ) the named-edge ctor -- the sparse ids + the keep filter + the
//   map captures against the brute CSR , the dedup knob , the empty
//   board 's silent streams .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_csr_s106_csr_builders_family_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_csr_s106_csr_builders_family_FILE_

#include "../../../csr.hpp"
#include "../fuzz_common.hpp"
#include "../fuzz_graph_gen.hpp"
#include "../fuzz_oracles.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s106_csr_builders_family(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  MJZ_MAYBE_UNUSED const uintlen_t n = st.n;
  std::printf("  [s106]\n");

  // the junk rows : the raw cfg rows ( the dups + the self loops of the
  // draw already in ) + the campaign 's garbage menu ( the -1 , the
  // out-of-range n+1 / n+2 , the huge bit ) folded into a third of the
  // rows , a self loop + a dup edge riding the same spoon -- each
  // builder below owns its own junk rule ( the pair / inv family skip ,
  // the forward faces just carry the values )
  std::vector<std::vector<uintlen_t>> junk_rows = c.raw_succs;
  for (uintlen_t u = 0; u < n; ++u) {
    if (g_div.mod(rng(), 3, seed) != 0)
      continue;
    junk_rows[size_t(u)].push_back(uintlen_t(-1));
    junk_rows[size_t(u)].push_back(n + 1);
    junk_rows[size_t(u)].push_back(n + 2);
    junk_rows[size_t(u)].push_back(uintlen_t(1) << (sizeof(uintlen_t) * 8 - 1));
    junk_rows[size_t(u)].push_back(u); // the self loop
    junk_rows[size_t(u)].push_back(
        c.raw_succs[size_t(u)].empty()
            ? u
            : c.raw_succs[size_t(u)][0]); // the dup edge
  }

  // the naive forward mirror : the starts + the flat concatenation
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

  // ( s106a ) the sizes / pass split : the counts against the hand loop ,
  // the pass-built forest against the naive rows , the empty boards
  {
    const auto [sz_n, sz_e] = basic_forest_sizes<pi_version_v>(junk_rows);
    uintlen_t want_n{}, want_e{};
    for (const auto &row : junk_rows) {
      want_n++;
      want_e += uintlen_t(row.size());
    }
    if (sz_n != want_n || sz_e != want_e)
      fail("sizes-counts", seed);
    const auto [zn, ze] =
        basic_forest_sizes<pi_version_v>(std::vector<std::vector<uintlen_t>>{});
    if (zn || ze)
      fail("sizes-empty-board", seed);
    const auto passed = make_basic_forest_pass<pi_version_v>(junk_rows);
    const auto [want_nodes, want_edges] = naive(junk_rows);
    if (passed.nodes_index != want_nodes || passed.edges != want_edges)
      fail("pass-rows", seed);
    if (!passed.invariant() || passed.node_count() != want_n ||
        passed.edge_count() != want_e)
      fail("pass-shape", seed);
    const auto passed_empty = make_basic_forest_pass<pi_version_v>(
        std::vector<std::vector<uintlen_t>>{});
    if (passed_empty.node_count() != 0 || passed_empty.edge_count() != 0 ||
        !passed_empty.invariant())
      fail("pass-empty-board", seed);
    g_checks++;
  }

  // ( s106b ) the filtered forward twin : the default filter drops ONLY
  // the -1 's -- the out-of-range junk rides through ( the lib 's own
  // contract , the mirror keeps it )
  {
    const auto ff = filtered_make_basic_forest<pi_version_v>(junk_rows);
    std::vector<std::vector<uintlen_t>> want_rows(junk_rows.size());
    for (uintlen_t u = 0; u < junk_rows.size(); ++u)
      for (uintlen_t v : junk_rows[size_t(u)])
        if (v != uintlen_t(-1))
          want_rows[size_t(u)].push_back(v);
    const auto [want_nodes, want_edges] = naive(want_rows);
    uintlen_t want_total{};
    for (const auto &row : want_rows)
      want_total += uintlen_t(row.size());
    if (ff.nodes_index != want_nodes || ff.edges != want_edges)
      fail("filtered-forward-rows", seed);
    if (!ff.invariant() || ff.node_count() != uintlen_t(junk_rows.size()) ||
        ff.edge_count() != want_total)
      fail("filtered-forward-shape", seed);
    // the out-of-range junk survived the filter ( only the -1 drops )
    uintlen_t want_oor{}, got_oor{};
    for (const auto &row : junk_rows)
      for (uintlen_t v : row)
        if (v == n + 1)
          want_oor++;
    for (uintlen_t v : ff.edges)
      if (v == n + 1)
        got_oor++;
    if (want_oor != got_oor)
      fail("filtered-forward-keeps-oor", seed);
    const auto ff_empty = filtered_make_basic_forest<pi_version_v>(
        std::vector<std::vector<uintlen_t>>{});
    if (ff_empty.node_count() != 0 || ff_empty.edge_count() != 0 ||
        !ff_empty.invariant())
      fail("filtered-forward-empty", seed);
    g_checks++;
  }

  // ( s106c ) the edgeless trio : the view ( the zeros views ) , the
  // owning graph ( the zero starts ) , the view-of ( the primary 's own
  // node count ) -- the same shape all three ways : the node count kept ,
  // zero arcs , invariant ( ) , every row empty , the zero-node corner
  {
    const uintlen_t kn = uintlen_t(g_div.mod(rng(), 9, seed)); // 0 included
    const auto primary = make_basic_forest_pass<pi_version_v>(junk_rows);
    const auto view = make_edgeless_view<pi_version_v>(uintlen_t(kn));
    const auto owning = make_edgeless_graph<pi_version_v>(uintlen_t(kn));
    const auto view_of = make_edgeless_view_of<pi_version_v>(primary);
    if (view.node_count() != kn || owning.node_count() != kn)
      fail("edgeless-count", seed);
    if (view.edge_count() || owning.edge_count())
      fail("edgeless-arcs", seed);
    if (!view.invariant() || !owning.invariant() || !view_of.invariant())
      fail("edgeless-invariant", seed);
    if (view_of.node_count() != primary.node_count() || view_of.edge_count())
      fail("edgeless-of-shape", seed);
    if (owning.nodes_index.size() != size_t(kn))
      fail("edgeless-owning-starts-total", seed);
    for (uintlen_t x : owning.nodes_index)
      if (x)
        fail("edgeless-owning-starts", seed);
    for (uintlen_t u : view.node_index_range()) {
      if (view.begin_of_node(u) || !std::ranges::empty(view.range()[u]) ||
          !std::ranges::empty(view.get_toes_of(u)))
        fail("edgeless-view-row", seed);
      if (!std::ranges::empty(owning.range()[u]))
        fail("edgeless-owning-row", seed);
      if (!std::ranges::empty(view_of.range()[u]))
        fail("edgeless-of-row", seed);
    }
    g_checks++;
  }

  // ( s106d ) THE PAIR , the false face : the rectangular draw ( many
  // rows into few slots -- the sweep 's own shape ) + the garbage menu
  // ( everything >= the slot count skips ) : the returned fill == the
  // valid count , the size walk in node order , the ordinals ride the
  // FULL flatten ( the junk keeps its ordinal , no map , no scatter ,
  // no size ) , the no-sentinel view rows
  {
    const uintlen_t m = uintlen_t(g_div.mod(rng(), 7, seed)); // 0 included
    const uintlen_t rc = m * 2 + 3 + uintlen_t(g_div.mod(rng(), 9, seed));
    std::vector<std::vector<uintlen_t>> rows(rc);
    for (uintlen_t u = 0; u < rc; ++u) {
      const uintlen_t deg = uintlen_t(g_div.mod(rng(), 4, seed));
      for (uintlen_t k = 0; k < deg; ++k)
        rows[size_t(u)].push_back(
            uintlen_t(g_div.mod(rng(), m + 3, seed))); // + junk >= m
      if (g_div.mod(rng(), 4, seed) == 0)
        rows[size_t(u)].push_back(uintlen_t(-1));
      if (g_div.mod(rng(), 5, seed) == 0)
        rows[size_t(u)].push_back(uintlen_t(1) << (sizeof(uintlen_t) * 8 - 1));
    }
    // the hand bucket oracle : the inv rows in scan order + the
    // ordinals + the sources of the valid edges
    std::vector<std::vector<uintlen_t>> want(m);
    std::vector<uintlen_t> want_ordinals{};
    std::vector<uintlen_t> want_sources{};
    uintlen_t ordinal{};
    uintlen_t valid{};
    for (uintlen_t u = 0; u < rc; ++u)
      for (uintlen_t v : rows[size_t(u)]) {
        if (m <= v) {
          ordinal++;
          continue; // the skip : no scatter , no map , no size
        }
        want_ordinals.push_back(ordinal);
        want_sources.push_back(u);
        want[size_t(v)].push_back(u);
        ordinal++;
        valid++;
      }
    // the counts into the shifted slots , the scan into the starts
    std::vector<uintlen_t> nodes(m + 1, 0);
    std::vector<uintlen_t> edges(valid, 0);
    std::vector<uintlen_t> csizes{};
    const std::span<uintlen_t> nds = std::span(nodes).subspan(1, m);
    const uintlen_t filled =
        make_edge_count_setup_inv_csr_nodes_index<false, pi_version_v>(
            nds, rows,
            [&](uintlen_t, uintlen_t cnt) noexcept { csizes.push_back(cnt); });
    if (filled != valid)
      fail("pair-false-fill", seed);
    if (csizes.size() != size_t(m))
      fail("pair-false-size-total", seed);
    for (uintlen_t v = 0; v < m; ++v)
      if (csizes[size_t(v)] != want[size_t(v)].size())
        fail("pair-false-size", seed);
    // the ends : the brackets sandwich every row , the map ordinals +
    // the slots hold the source rows
    std::vector<uintlen_t> cbegin{}, cend{}, emap{};
    make_edge_count_setup_inv_csr_nodes_index_ends<false, pi_version_v>(
        edges, nds, rows,
        [&](uintlen_t ord_, uintlen_t inv_) noexcept {
          emap.push_back(ord_);
          emap.push_back(inv_);
        },
        [&](uintlen_t u) noexcept { cbegin.push_back(u); },
        [&](uintlen_t u) noexcept { cend.push_back(u); });
    if (cbegin.size() != size_t(rc) || cend.size() != size_t(rc))
      fail("pair-false-brackets-total", seed);
    for (uintlen_t u = 0; u < rc; ++u)
      if (cbegin[size_t(u)] != u || cend[size_t(u)] != u)
        fail("pair-false-brackets", seed);
    if (emap.size() != 2 * size_t(valid))
      fail("pair-false-map-total", seed);
    for (uintlen_t k = 0; k < valid; ++k) {
      if (emap[2 * size_t(k)] != want_ordinals[size_t(k)])
        fail("pair-false-map-order", seed);
      if (edges[emap[2 * size_t(k) + 1]] != want_sources[size_t(k)])
        fail("pair-false-map-slot", seed);
    }
    // the no-sentinel view : the starts + the EXACT fill ( the
    // invariant 's own rule -- the last row ends at the fill )
    const basic_forest_t<pi_version_v, std::span<uintlen_t>> view{
        .edges = std::span(edges).subspan(0, filled),
        .nodes_index = std::span(nodes).subspan(0, m)};
    if (!view.invariant())
      fail("pair-false-view-invariant", seed);
    if (view.node_count() != m || view.edge_count() != filled)
      fail("pair-false-view-shape", seed);
    for (uintlen_t v = 0; v < m; ++v) {
      const auto row = view.get_row_of(v);
      if (row.size() != want[size_t(v)].size())
        fail("pair-false-row-size", seed);
      uintlen_t k = 0;
      for (uintlen_t x : row)
        if (x != want[size_t(v)][size_t(k++)])
          fail("pair-false-row", seed);
    }
    g_checks++;
  }

  // ( s106e ) THE PAIR , the true face : the square draw + the garbage
  // menu -- every valid edge joins BOTH rows through the SHARED cursor (
  // the inv before the fwd , a self loop 's two slots adjacent ) , the
  // exact edges array + the exact starts + the 3-slot map all against
  // the hand walk
  {
    const uintlen_t m = 2 + uintlen_t(g_div.mod(rng(), 6, seed));
    std::vector<std::vector<uintlen_t>> rows(m);
    for (uintlen_t u = 0; u < m; ++u) {
      const uintlen_t deg = uintlen_t(g_div.mod(rng(), 4, seed));
      for (uintlen_t k = 0; k < deg; ++k)
        rows[size_t(u)].push_back(
            uintlen_t(g_div.mod(rng(), m + 3, seed))); // + junk >= m
      if (g_div.mod(rng(), 4, seed) == 0)
        rows[size_t(u)].push_back(uintlen_t(-1));
    }
    // the hand twin : the undirected rows ( the multiset unions ) + the
    // row starts ( the prefix sums )
    std::vector<std::vector<uintlen_t>> want(m);
    uintlen_t valid{};
    for (uintlen_t u = 0; u < m; ++u)
      for (uintlen_t v : rows[size_t(u)]) {
        if (m <= v)
          continue; // the junk joins neither row
        want[size_t(u)].push_back(v);
        want[size_t(v)].push_back(u);
        valid++;
      }
    std::vector<uintlen_t> starts(m + 1, 0);
    for (uintlen_t v = 0; v < m; ++v)
      starts[size_t(v) + 1] =
          starts[size_t(v)] + uintlen_t(want[size_t(v)].size());
    // the counts ( the in + the out per row ) into the shifted slots
    std::vector<uintlen_t> nodes(m + 1, 0);
    std::vector<uintlen_t> csizes{};
    const uintlen_t filled =
        make_edge_count_setup_inv_csr_nodes_index<true, pi_version_v>(
            std::span(nodes).subspan(1, m), rows,
            [&](uintlen_t, uintlen_t cnt) noexcept { csizes.push_back(cnt); });
    if (filled != 2 * valid)
      fail("pair-true-fill", seed);
    if (csizes.size() != size_t(m))
      fail("pair-true-size-total", seed);
    for (uintlen_t v = 0; v < m; ++v)
      if (csizes[size_t(v)] != want[size_t(v)].size())
        fail("pair-true-size", seed);
    // the ends : the 3-slot map ( the flatten ordinal , the fwd slot ,
    // the inv slot ) , dummies on the brackets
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
    // the hand walk : the SHARED cursor per row , the inv slot before
    // the fwd slot ( the self loop 's own order )
    std::vector<uintlen_t> want_emap{};
    std::vector<uintlen_t> want_edges(2 * (size_t)(valid), 0);
    {
      std::vector<uintlen_t> cur(starts.begin(), starts.end() - 1);
      uintlen_t ordinal{};
      for (uintlen_t u = 0; u < m; ++u)
        for (uintlen_t v : rows[size_t(u)]) {
          if (m <= v) {
            ordinal++;
            continue; // the junk keeps its ordinal , joins nothing
          }
          const uintlen_t inv_slot = cur[size_t(v)]++;
          const uintlen_t fwd_slot = cur[size_t(u)]++;
          want_emap.push_back(ordinal);
          want_emap.push_back(fwd_slot);
          want_emap.push_back(inv_slot);
          want_edges[size_t(inv_slot)] = u; // the inv slot holds the source
          want_edges[size_t(fwd_slot)] = v; // the fwd slot holds the target
          ordinal++;
        }
    }
    if (emap != want_emap)
      fail("pair-true-map", seed);
    if (edges != want_edges)
      fail("pair-true-edges", seed);
    // the post-increment self-heal : the starts land at [0..m)
    for (uintlen_t v = 0; v < m; ++v)
      if (nodes[size_t(v)] != starts[size_t(v)])
        fail("pair-true-starts", seed);
    g_checks++;
  }

  // ( s106f ) the callbacked inv builder + the plain twins : over the
  // junk rows -- the full callback contract ( the size walk in node
  // order during the count scan , the param pair , the per-row brackets ,
  // the map ordinals ride the full flatten ) against the hand transpose
  // ( the skip rule owns the garbage )
  {
    std::vector<std::vector<uintlen_t>> want_inv(n);
    std::vector<uintlen_t> want_ordinals{};
    std::vector<uintlen_t> want_sources{};
    uintlen_t ordinal{};
    uintlen_t valid{};
    for (uintlen_t u = 0; u < n; ++u)
      for (uintlen_t v : junk_rows[size_t(u)]) {
        if (n <= v) {
          ordinal++;
          continue; // the garbage skips the scatter , the map , the size
        }
        want_ordinals.push_back(ordinal);
        want_sources.push_back(u);
        want_inv[size_t(v)].push_back(u);
        ordinal++;
        valid++;
      }
    std::vector<uintlen_t> nsz{}, nbegin{}, nend{}, emap{};
    uintlen_t param_nodes = 0;
    uintlen_t param_edges = 0;
    const auto invc = make_basic_inv_forest_callbacked<pi_version_v>(
        junk_rows, n,
        [&](uintlen_t old_e, uintlen_t inv_e) noexcept {
          emap.push_back(old_e);
          emap.push_back(inv_e);
        },
        [&](uintlen_t node) noexcept { nbegin.push_back(node); },
        [&](uintlen_t node) noexcept { nend.push_back(node); },
        [&](uintlen_t node, uintlen_t cnt) noexcept {
          nsz.push_back(node);
          nsz.push_back(cnt);
        },
        [&](uintlen_t nodes_, uintlen_t edges_) noexcept {
          param_nodes = nodes_;
          param_edges = edges_;
        });
    if (param_nodes != n || param_edges != valid)
      fail("inv-callback-param", seed);
    if (invc.node_count() != n || invc.edge_count() != valid ||
        !invc.invariant())
      fail("inv-callback-shape", seed);
    for (uintlen_t v = 0; v < n; ++v) {
      if (nsz[2 * size_t(v)] != v ||
          nsz[2 * size_t(v) + 1] != want_inv[size_t(v)].size())
        fail("inv-callback-size", seed);
      if (nbegin[size_t(v)] != v || nend[size_t(v)] != v)
        fail("inv-callback-brackets", seed);
      const auto row = invc.range()[v];
      if (row.size() != want_inv[size_t(v)].size())
        fail("inv-callback-row-size", seed);
      uintlen_t k = 0;
      for (uintlen_t x : row)
        if (x != want_inv[size_t(v)][size_t(k++)])
          fail("inv-callback-row", seed);
    }
    if (emap.size() != 2 * size_t(valid))
      fail("inv-callback-map-total", seed);
    for (uintlen_t k = 0; k < valid; ++k) {
      if (emap[2 * size_t(k)] != want_ordinals[size_t(k)])
        fail("inv-callback-map-order", seed);
      if (invc.get_edge_to(emap[2 * size_t(k) + 1]) != want_sources[size_t(k)])
        fail("inv-callback-map-slot", seed);
    }
    // the plain twins : the explicit + the deduced spellings equal the
    // callbacked answer
    const auto inv_plain = make_basic_inv_forest<pi_version_v>(junk_rows, n);
    const auto inv_deduced = make_basic_inv_forest<pi_version_v>(junk_rows);
    if (inv_plain.nodes_index != invc.nodes_index ||
        inv_plain.edges != invc.edges)
      fail("inv-plain-twin", seed);
    if (inv_deduced.nodes_index != invc.nodes_index ||
        inv_deduced.edges != invc.edges)
      fail("inv-deduced-twin", seed);
    g_checks++;
  }

  // ( s106g ) the filtered inv twin : the filter drops every target >=
  // the slot count ( the whole garbage menu at once ) -- a padded slot
  // count independent of the row count , the deduced spelling takes the
  // row count as the slots
  {
    const uintlen_t m = uintlen_t(g_div.mod(rng(), 8, seed)); // 0 included
    const uintlen_t rc = 2 + uintlen_t(g_div.mod(rng(), 9, seed));
    std::vector<std::vector<uintlen_t>> rows(rc);
    for (uintlen_t u = 0; u < rc; ++u) {
      const uintlen_t deg = uintlen_t(g_div.mod(rng(), 4, seed));
      for (uintlen_t k = 0; k < deg; ++k)
        rows[size_t(u)].push_back(
            uintlen_t(g_div.mod(rng(), m + 4, seed))); // + junk >= m
    }
    const auto ffi = filtered_make_basic_inv_forest<pi_version_v>(rows, m);
    std::vector<std::vector<uintlen_t>> want(m);
    for (uintlen_t u = 0; u < rc; ++u)
      for (uintlen_t v : rows[size_t(u)])
        if (v < m)
          want[size_t(v)].push_back(u);
    uintlen_t want_total{};
    for (const auto &row : want)
      want_total += uintlen_t(row.size());
    if (ffi.node_count() != m || ffi.edge_count() != want_total ||
        !ffi.invariant())
      fail("filtered-inv-shape", seed);
    for (uintlen_t v = 0; v < m; ++v) {
      const auto row = ffi.range()[v];
      if (row.size() != want[size_t(v)].size())
        fail("filtered-inv-row-size", seed);
      uintlen_t k = 0;
      for (uintlen_t x : row)
        if (x != want[size_t(v)][size_t(k++)])
          fail("filtered-inv-row", seed);
    }
    // the deduced spelling : the row count IS the slot count
    const auto ffi2 = filtered_make_basic_inv_forest<pi_version_v>(rows);
    std::vector<std::vector<uintlen_t>> want2(rc);
    for (uintlen_t u = 0; u < rc; ++u)
      for (uintlen_t v : rows[size_t(u)])
        if (v < rc)
          want2[size_t(v)].push_back(u);
    if (ffi2.node_count() != rc || !ffi2.invariant())
      fail("filtered-inv-deduced-shape", seed);
    for (uintlen_t v = 0; v < rc; ++v) {
      const auto row = ffi2.range()[v];
      if (row.size() != want2[size_t(v)].size())
        fail("filtered-inv-deduced-row-size", seed);
      uintlen_t k = 0;
      for (uintlen_t x : row)
        if (x != want2[size_t(v)][size_t(k++)])
          fail("filtered-inv-deduced-row", seed);
    }
    g_checks++;
  }

  // ( s106h ) the undirect family : the 5-arg face 's contract ( the
  // param pair ( nodes , 2 * valid ) , the per-node size walk , the
  // 3-slot map ( the flatten ordinal , the fwd slot in the source row ,
  // the inv slot in the target row ) ) + the multiset-union rows + the
  // two wrapper spellings byte-equal to the callbacked answer
  {
    const uintlen_t m = 2 + uintlen_t(g_div.mod(rng(), 6, seed));
    std::vector<std::vector<uintlen_t>> rows(m);
    for (uintlen_t u = 0; u < m; ++u) {
      const uintlen_t deg = uintlen_t(g_div.mod(rng(), 4, seed));
      for (uintlen_t k = 0; k < deg; ++k)
        rows[size_t(u)].push_back(
            uintlen_t(g_div.mod(rng(), m + 3, seed))); // + junk >= m
      if (g_div.mod(rng(), 6, seed) == 0)
        rows[size_t(u)].push_back(rows[size_t(u)].empty()
                                      ? u                    // the self loop
                                      : rows[size_t(u)][0]); // the dup
    }
    // the hand twin : the multiset unions
    std::vector<std::vector<uintlen_t>> want(m);
    uintlen_t valid{};
    for (uintlen_t u = 0; u < m; ++u)
      for (uintlen_t v : rows[size_t(u)]) {
        if (m <= v)
          continue; // the junk joins neither row
        want[size_t(u)].push_back(v);
        want[size_t(v)].push_back(u);
        valid++;
      }
    std::vector<uintlen_t> starts(m + 1, 0);
    for (uintlen_t v = 0; v < m; ++v)
      starts[size_t(v) + 1] =
          starts[size_t(v)] + uintlen_t(want[size_t(v)].size());
    // the callbacked builder
    std::vector<uintlen_t> nsz{};
    std::vector<uintlen_t> emap{};
    uintlen_t param_nodes = 0;
    uintlen_t param_edges = 0;
    const auto undir = make_basic_undirect_forest_from_directed<pi_version_v>(
        rows, m,
        [&](uintlen_t old_e, uintlen_t fwd_e, uintlen_t inv_e) noexcept {
          emap.push_back(old_e);
          emap.push_back(fwd_e);
          emap.push_back(inv_e);
        },
        [&](uintlen_t node, uintlen_t cnt) noexcept {
          nsz.push_back(node);
          nsz.push_back(cnt);
        },
        [&](uintlen_t nodes_, uintlen_t edges_) noexcept {
          param_nodes = nodes_;
          param_edges = edges_;
        });
    if (param_nodes != m || param_edges != 2 * valid)
      fail("undirect-param", seed);
    if (undir.node_count() != m || undir.edge_count() != 2 * valid ||
        !undir.invariant())
      fail("undirect-shape", seed);
    // the hand walk : the SHARED cursor per row , the inv before the fwd
    std::vector<uintlen_t> want_emap{};
    std::vector<uintlen_t> want_edges(2 * (size_t)(valid), 0);
    {
      std::vector<uintlen_t> cur(starts.begin(), starts.end() - 1);
      uintlen_t ordinal{};
      for (uintlen_t u = 0; u < m; ++u)
        for (uintlen_t v : rows[size_t(u)]) {
          if (m <= v) {
            ordinal++;
            continue; // the junk keeps its ordinal , joins nothing
          }
          const uintlen_t inv_slot = cur[size_t(v)]++;
          const uintlen_t fwd_slot = cur[size_t(u)]++;
          want_emap.push_back(ordinal);
          want_emap.push_back(fwd_slot);
          want_emap.push_back(inv_slot);
          want_edges[size_t(inv_slot)] = u;
          want_edges[size_t(fwd_slot)] = v;
          ordinal++;
        }
    }
    if (emap != want_emap)
      fail("undirect-map", seed);
    if (undir.edges != want_edges)
      fail("undirect-edges", seed);
    for (uintlen_t v = 0; v < m; ++v) {
      if (nsz[2 * size_t(v)] != v ||
          nsz[2 * size_t(v) + 1] != want[size_t(v)].size())
        fail("undirect-size", seed);
      // the multiset row : the out targets + the in sources
      const auto row = undir.range()[v];
      if (row.size() != want[size_t(v)].size())
        fail("undirect-row-size", seed);
      std::vector<uintlen_t> got_row(row.begin(), row.end());
      std::vector<uintlen_t> want_row(want[(size_t)(v)]);
      std::ranges::sort(got_row);
      std::ranges::sort(want_row);
      if (got_row != want_row)
        fail("undirect-row", seed);
    }
    // the two wrapper spellings
    const auto undir_n =
        make_basic_undirect_forest_from_directed<pi_version_v>(rows, m);
    const auto undir_deduced =
        make_basic_undirect_forest_from_directed<pi_version_v>(rows);
    if (undir_n.nodes_index != undir.nodes_index ||
        undir_n.edges != undir.edges)
      fail("undirect-wrapper", seed);
    if (undir_deduced.nodes_index != undir.nodes_index ||
        undir_deduced.edges != undir.edges)
      fail("undirect-deduced", seed);
    g_checks++;
  }

  // ( s106i ) the parents-includes builder : the rows come out in
  // ASCENDING child order , the includes veto drops whole edges , the
  // all-veto + the empty boards stay well-formed
  {
    const uintlen_t pn = uintlen_t(2 + g_div.mod(rng(), 12, seed));
    std::vector<uintlen_t> parents(pn);
    for (uintlen_t i = 0; i < pn; ++i)
      parents[size_t(i)] = uintlen_t(g_div.mod(rng(), pn, seed));
    auto incl = [&](uintlen_t p, uintlen_t cld) noexcept -> bool {
      return (((p * 31u + cld * 17u) ^ uintlen_t(seed)) % 3u) != 0u;
    };
    const auto pforest =
        make_forest_given_parents_includes<pi_version_v>(parents, incl);
    std::vector<std::vector<uintlen_t>> want(pn);
    uintlen_t want_edges{};
    for (uintlen_t i = 0; i < pn; ++i)
      if (incl(parents[size_t(i)], i)) {
        want[size_t(parents[size_t(i)])].push_back(i);
        want_edges++;
      }
    if (pforest.node_count() != pn || !pforest.invariant() ||
        pforest.edge_count() != want_edges)
      fail("parents-incl-shape", seed);
    for (uintlen_t p = 0; p < pn; ++p) {
      const auto row = pforest.range()[p];
      if (row.size() != want[size_t(p)].size())
        fail("parents-incl-row-size", seed);
      uintlen_t k = 0;
      for (uintlen_t x : row)
        if (x != want[size_t(p)][size_t(k++)])
          fail("parents-incl-row", seed);
    }
    // the all-veto board : every row empty , the shape stays pn
    const auto veto = make_forest_given_parents_includes<pi_version_v>(
        parents, [](uintlen_t, uintlen_t) noexcept { return false; });
    if (veto.node_count() != pn || veto.edge_count() || !veto.invariant())
      fail("parents-incl-veto", seed);
    // the empty board
    const auto empty_forest = make_forest_given_parents_includes<pi_version_v>(
        std::vector<uintlen_t>{},
        [](uintlen_t, uintlen_t) noexcept { return true; });
    if (empty_forest.node_count() || empty_forest.edge_count() ||
        !empty_forest.invariant())
      fail("parents-incl-empty", seed);
    // the junk-parent board ( the ec0a333 assert face ) : the lca.hpp
    // caller shape -- the callback VETOES the junk rows ( the past-n
    // ids , the none , the huge bit ) , the builder excludes them and
    // the shape stays well-formed . an ACCEPTING callback on a junk
    // parent is the documented contract break : the csr.hpp asserts
    // fire under the debug lane .
    {
      const uintlen_t jn = uintlen_t(2 + g_div.mod(rng(), 10, seed));
      std::vector<uintlen_t> junk_parents(jn);
      for (uintlen_t i = 0; i < jn; ++i) {
        const uintlen_t draw = uintlen_t(g_div.mod(rng(), 5, seed));
        if (draw == 0)
          junk_parents[size_t(i)] =
              jn + uintlen_t(g_div.mod(rng(), 4, seed)); // past n
        else if (draw == 1)
          junk_parents[size_t(i)] = uintlen_t(-1); // none
        else if (draw == 2)
          junk_parents[size_t(i)] = uintlen_t(1)
                                    << (sizeof(uintlen_t) * 8 - 1); // huge bit
        else
          junk_parents[size_t(i)] =
              uintlen_t(g_div.mod(rng(), jn, seed)); // in range
      }
      auto junk_veto = [&](uintlen_t p, uintlen_t cld) noexcept -> bool {
        return p < jn && (((p * 31u + cld * 17u) ^ uintlen_t(seed)) % 3u) != 0u;
      };
      const auto jforest = make_forest_given_parents_includes<pi_version_v>(
          junk_parents, junk_veto);
      std::vector<std::vector<uintlen_t>> jwant(jn);
      uintlen_t jwant_edges{};
      for (uintlen_t i = 0; i < jn; ++i)
        if (junk_veto(junk_parents[size_t(i)], i)) {
          jwant[size_t(junk_parents[size_t(i)])].push_back(i);
          jwant_edges++;
        }
      if (jforest.node_count() != jn || !jforest.invariant() ||
          jforest.edge_count() != jwant_edges)
        fail("parents-incl-junk-shape", seed);
      for (uintlen_t p = 0; p < jn; ++p) {
        const auto jrow = jforest.range()[p];
        if (jrow.size() != jwant[size_t(p)].size())
          fail("parents-incl-junk-row-size", seed);
        uintlen_t k = 0;
        for (uintlen_t x : jrow)
          if (x != jwant[size_t(p)][size_t(k++)])
            fail("parents-incl-junk-row", seed);
      }
      g_checks++;
    }
    g_checks++;
  }

  // ( s106j ) the data-map family : the forward face carries the data
  // rows flat beside the naive forest ; the inv faces scatter the ids
  // into the inv slots -- the k-th VALID edge of a row consumes the row
  // 's k-th data seat ( the junk edges ' data seats go to the later
  // valid ones ) ; the two spellings agree
  {
    const uintlen_t m = 2 + uintlen_t(g_div.mod(rng(), 5, seed));
    std::vector<std::vector<uintlen_t>> rows(m);
    for (uintlen_t u = 0; u < m; ++u) {
      const uintlen_t deg = uintlen_t(g_div.mod(rng(), 4, seed));
      for (uintlen_t k = 0; k < deg; ++k)
        rows[size_t(u)].push_back(
            uintlen_t(g_div.mod(rng(), m + 3, seed))); // + junk >= m
      if (g_div.mod(rng(), 5, seed) == 0)
        rows[size_t(u)].push_back(uintlen_t(-1));
    }
    // the data rows : one distinct id per seat ( >= the valid count )
    std::vector<std::vector<uintlen_t>> data(m);
    {
      uintlen_t id = 0x300;
      for (uintlen_t u = 0; u < m; ++u)
        for (uintlen_t k = 0; k < rows[size_t(u)].size(); ++k)
          data[size_t(u)].push_back(id++);
    }
    // the forward face : the forest == the naive rows , the flat data
    {
      const auto [f0, d] =
          map_basic_forest_edges_data<pi_version_v, uintlen_t>(rows, data);
      const auto [wn, we] = naive(rows);
      if (f0.nodes_index != wn || f0.edges != we)
        fail("data-forward-forest", seed);
      std::vector<uintlen_t> want_flat{};
      for (uintlen_t u = 0; u < m; ++u)
        for (uintlen_t k = 0; k < data[size_t(u)].size(); ++k)
          want_flat.push_back(data[size_t(u)][size_t(k)]);
      if (d != want_flat)
        fail("data-forward-flat", seed);
    }
    // the hand walk : the transpose + the per-edge records ( the
    // within-row seat , the source row , the target row , the data seat )
    std::vector<std::vector<uintlen_t>> want_inv(m);
    std::vector<uintlen_t> within{}, srcrow{}, dstrow{}, seatk{};
    for (uintlen_t u = 0; u < m; ++u) {
      uintlen_t k = 0;
      for (uintlen_t v : rows[size_t(u)]) {
        if (m <= v)
          continue; // the junk skips the scatter AND the data seat
        within.push_back(uintlen_t(want_inv[size_t(v)].size()));
        want_inv[size_t(v)].push_back(u);
        srcrow.push_back(u);
        dstrow.push_back(v);
        seatk.push_back(k);
        k++;
      }
    }
    // the slots : row-major over the final want rows
    std::vector<uintlen_t> want_d(within.size(), 0);
    {
      std::vector<uintlen_t> starts(m + 1, 0);
      for (uintlen_t v = 0; v < m; ++v)
        starts[size_t(v) + 1] =
            starts[size_t(v)] + uintlen_t(want_inv[size_t(v)].size());
      for (uintlen_t k = 0; k < within.size(); ++k)
        want_d[starts[size_t(dstrow[size_t(k)])] + within[size_t(k)]] =
            data[size_t(srcrow[size_t(k)])][size_t(seatk[size_t(k)])];
    }
    // the inv faces : both spellings
    const auto [f1, d1] =
        map_make_basic_inv_forest_edges_data<pi_version_v, uintlen_t>(rows,
                                                                      data, m);
    const auto [f2, d2] =
        map_make_basic_inv_forest_edges_data<pi_version_v, uintlen_t>(rows,
                                                                      data);
    if (f1.node_count() != m || f1.edge_count() != uintlen_t(within.size()) ||
        !f1.invariant())
      fail("data-inv-shape", seed);
    for (uintlen_t v = 0; v < m; ++v) {
      const auto row = f1.range()[v];
      if (row.size() != want_inv[size_t(v)].size())
        fail("data-inv-row-size", seed);
      uintlen_t k = 0;
      for (uintlen_t x : row)
        if (x != want_inv[size_t(v)][size_t(k++)])
          fail("data-inv-row", seed);
    }
    if (f2.nodes_index != f1.nodes_index || f2.edges != f1.edges)
      fail("data-inv-faces-forest", seed);
    if (d1 != want_d || d2 != want_d)
      fail("data-inv-slots", seed);
    g_checks++;
  }

  // ( s106k ) the bijection twins : the clean board only ( the normal
  // face indexes the map by the flatten ordinal -- a junk ordinal
  // would overrun the valid-sized map , the oob tripwire is not this
  // seat 's job ) : the round trip map_i [ map_f [ k ] ] == k , the
  // slot semantics ( the inv slot of edge k holds from ( k ) inside row
  // to ( k ) ) , the two spellings
  {
    const uintlen_t m = 2 + uintlen_t(g_div.mod(rng(), 5, seed));
    std::vector<std::vector<uintlen_t>> rows(m);
    for (uintlen_t u = 0; u < m; ++u) {
      const uintlen_t deg = uintlen_t(g_div.mod(rng(), 4, seed));
      for (uintlen_t k = 0; k < deg; ++k)
        rows[size_t(u)].push_back(
            uintlen_t(g_div.mod(rng(), m, seed))); // all valid ( < m )
      if (g_div.mod(rng(), 6, seed) == 0 && !rows[size_t(u)].empty())
        rows[size_t(u)].push_back(rows[size_t(u)][0]); // the dup
    }
    const auto g = make_basic_forest_pass<pi_version_v>(rows);
    const uintlen_t ec = g.edge_count();
    const auto [inv_f, map_f] =
        map_make_basic_inv_forest_edges_bijection<pi_version_v>(rows, m, false);
    const auto [inv_i, map_i] =
        map_make_basic_inv_forest_edges_bijection<pi_version_v>(rows, m, true);
    // both forests == the plain inverse
    const auto plain = make_basic_inv_forest<pi_version_v>(rows, m);
    if (inv_f.nodes_index != plain.nodes_index || inv_f.edges != plain.edges ||
        inv_i.nodes_index != plain.nodes_index || inv_i.edges != plain.edges)
      fail("bij-forest", seed);
    // the maps are permutations of [0,ec)
    {
      std::set<uintlen_t> pf(map_f.begin(), map_f.end());
      std::set<uintlen_t> pi(map_i.begin(), map_i.end());
      if (uintlen_t(pf.size()) != ec || uintlen_t(pi.size()) != ec)
        fail("bij-perm", seed);
    }
    for (uintlen_t k = 0; k < ec; ++k) {
      const uintlen_t u = g.get_edge_from(k);
      const uintlen_t v = g.get_edge_to(k);
      const uintlen_t slot = map_f[size_t(k)];
      // the slot sits in v 's row and holds u
      if (inv_f.get_edge_to(slot) != u || inv_f.get_edge_from(slot) != v)
        fail("bij-slot", seed);
      // the round trip : the inverse face inverts the normal face
      if (map_i[size_t(slot)] != k)
        fail("bij-round-trip", seed);
    }
    // the 2-arg spelling == the 3-arg normal face
    const auto [inv_2, map_2] =
        map_make_basic_inv_forest_edges_bijection<pi_version_v>(rows);
    if (inv_2.nodes_index != inv_f.nodes_index || inv_2.edges != inv_f.edges ||
        map_2 != map_f)
      fail("bij-2arg", seed);
    g_checks++;
  }

  // ( s106l ) the named-edge ctor : the sparse var ids ( the drawn
  // space + the big-id sprinkle ) , the keep filter , the edge / node
  // map captures against the brute CSR , the dedup knob ( the smallest
  // pair index of each ( from , to ) run survives ) , the empty board 's
  // silent streams
  {
    const uintlen_t pair_count = uintlen_t(g_div.mod(rng(), 12, seed));
    const uintlen_t var_space = uintlen_t(1 + g_div.mod(rng(), 12, seed));
    std::vector<pair_t<uintlen_t, uintlen_t>> pairs(pair_count);
    std::vector<uint8_t> keep(pair_count);
    for (uintlen_t k = 0; k < pair_count; ++k) {
      // the sparse ids : most in the drawn space , a sixth far outside
      const bool big = g_div.mod(rng(), 6, seed) == 0;
      pairs[size_t(k)] = {big ? uintlen_t(0x500 + g_div.mod(rng(), 50, seed))
                              : uintlen_t(g_div.mod(rng(), var_space, seed)),
                          uintlen_t(g_div.mod(rng(), var_space, seed))};
      keep[size_t(k)] = uint8_t(g_div.mod(rng(), 100, seed) < 70);
    }
    // a forced duplicate pair ( the dedup knob 's own face )
    if (pair_count >= 2) {
      pairs[size_t(1)] = pairs[size_t(0)];
      keep[size_t(1)] = keep[size_t(0)];
    }
    std::map<uintlen_t, std::array<uintlen_t, 5>> edge_map{};
    std::map<uintlen_t, uintlen_t> node_map{};
    graph_from_sparse_id_edges_t<pi_version_v> ng(
        // the named arcs as ids : { pair index , src var , dest var }
        std::views::iota(uintlen_t(), pair_count) |
            std::views::transform([&](uintlen_t k) noexcept {
              return edge_id_t<pi_version_v>{+k, +pairs[size_t(k)].first,
                                             +pairs[size_t(k)].second};
            }),
        [&](edge_id_t<pi_version_v> edge_id) noexcept {
          return !!keep[size_t(edge_id.index)];
        },
        [&](edge_id_t<pi_version_v> old_edge,
            edge_id_t<pi_version_v> new_edge) noexcept {
          edge_map[old_edge.index] = {new_edge.index, old_edge.from,
                                      new_edge.from, old_edge.to, new_edge.to};
        },
        [&](uintlen_t var, uintlen_t new_index) noexcept {
          node_map[var] = new_index;
        });
    // the brute : all endpoints renumber sorted unique , the kept rows
    // are ( src , dest , pair index ) ordered
    std::vector<uintlen_t> want_vars{};
    for (auto &&[src, dest] : pairs) {
      want_vars.push_back(src);
      want_vars.push_back(dest);
    }
    std::ranges::sort(want_vars);
    want_vars.erase(std::unique(want_vars.begin(), want_vars.end()),
                    want_vars.end());
    if (ng.sorted_var_of_index != want_vars)
      fail("named-vars", seed);
    std::vector<tuple_t<uintlen_t, uintlen_t, uintlen_t>> want_pairs{};
    for (uintlen_t k = 0; k < pair_count; ++k)
      if (keep[size_t(k)])
        want_pairs.push_back(tuple_t<uintlen_t, uintlen_t, uintlen_t>{
            pairs[size_t(k)].first, pairs[size_t(k)].second, k});
    std::ranges::sort(want_pairs);
    std::vector<uintlen_t> want_nodes_index{}, want_edges{};
    {
      uintlen_t j = 0;
      uintlen_t edge_ordinal = 0;
      for (auto &&[src, dest, k] : want_pairs) {
        while (j < want_vars.size() && want_vars[size_t(j)] <= src) {
          if (node_map[want_vars[size_t(j)]] != j)
            fail("named-node-map", seed);
          want_nodes_index.push_back(uintlen_t(want_edges.size()));
          j++;
        }
        const uintlen_t dest_id = uintlen_t(
            std::ranges::lower_bound(want_vars, dest) - want_vars.begin());
        const uintlen_t src_id = j - 1;
        const auto found = edge_map.find((uintlen_t)(k));
        if (found == edge_map.end() ||
            found->second != std::array<uintlen_t, 5>{edge_ordinal, src, src_id,
                                                      dest, dest_id})
          fail("named-edge-map", seed);
        edge_ordinal++;
        want_edges.push_back(dest_id);
      }
      while (j < want_vars.size()) {
        if (node_map[want_vars[size_t(j)]] != j)
          fail("named-node-map", seed);
        want_nodes_index.push_back(uintlen_t(want_edges.size()));
        j++;
      }
    }
    if (ng.graph.nodes_index != want_nodes_index ||
        ng.graph.edges != want_edges)
      fail("named-csr", seed);
    // the dedup knob : the first of each ( from , to ) run in the
    // sorted kept order survives ( the smallest pair index )
    {
      std::vector<tuple_t<uintlen_t, uintlen_t, uintlen_t>> deduped{};
      uintlen_t last_src = 0;
      uintlen_t last_dest = 0;
      for (auto &&[src, dest, k] : want_pairs) {
        if (!deduped.empty() && src == last_src && dest == last_dest)
          continue;
        deduped.push_back(
            tuple_t<uintlen_t, uintlen_t, uintlen_t>{src, dest, k});
        last_src = src;
        last_dest = dest;
      }
      std::vector<uintlen_t> dnodes{}, dedges{};
      {
        uintlen_t j = 0;
        for (auto &&[src, dest, k] : deduped) {
          while (j < want_vars.size() && want_vars[size_t(j)] <= src) {
            dnodes.push_back(uintlen_t(dedges.size()));
            j++;
          }
          dedges.push_back(uintlen_t(std::ranges::lower_bound(want_vars, dest) -
                                     want_vars.begin()));
        }
        while (j < want_vars.size()) {
          dnodes.push_back(uintlen_t(dedges.size()));
          j++;
        }
      }
      std::map<uintlen_t, std::array<uintlen_t, 5>> edge_map2{};
      std::map<uintlen_t, uintlen_t> node_map2{};
      graph_from_sparse_id_edges_t<pi_version_v> dg(
          std::views::iota(uintlen_t(), pair_count) |
              std::views::transform([&](uintlen_t k) noexcept {
                return edge_id_t<pi_version_v>{+k, +pairs[size_t(k)].first,
                                               +pairs[size_t(k)].second};
              }),
          [&](edge_id_t<pi_version_v> edge_id) noexcept {
            return !!keep[size_t(edge_id.index)];
          },
          [&](edge_id_t<pi_version_v> old_edge,
              edge_id_t<pi_version_v> new_edge) noexcept {
            edge_map2[old_edge.index] = {new_edge.index, old_edge.from,
                                         new_edge.from, old_edge.to,
                                         new_edge.to};
          },
          [&](uintlen_t var, uintlen_t new_index) noexcept {
            node_map2[var] = new_index;
          },
          true); // the dedup knob
      if (dg.graph.nodes_index != dnodes || dg.graph.edges != dedges)
        fail("named-dedup-csr", seed);
      if (dg.sorted_var_of_index != want_vars)
        fail("named-dedup-vars", seed);
      if (edge_map2.size() != deduped.size())
        fail("named-dedup-map-total", seed);
      if (node_map2 != node_map)
        fail("named-dedup-node-map", seed);
    }
    // the empty board : zero pairs answer an empty graph , both
    // streams stay silent
    {
      std::vector<edge_id_t<pi_version_v>> no_pairs{};
      uintlen_t mapped_arcs = 0;
      uintlen_t indexed_arcs = 0;
      graph_from_sparse_id_edges_t<pi_version_v> empty_g(
          no_pairs, [](edge_id_t<pi_version_v>) noexcept { return true; },
          [&](edge_id_t<pi_version_v>, edge_id_t<pi_version_v>) noexcept {
            mapped_arcs++;
          },
          [&](uintlen_t, uintlen_t) noexcept { indexed_arcs++; });
      if (!(empty_g.graph.nodes_index.empty() && empty_g.graph.edges.empty() &&
            empty_g.sorted_var_of_index.empty()))
        fail("named-empty", seed);
      if (empty_g.checked_get_index_of(0) != uintlen_t(-1))
        fail("named-empty-absent", seed);
      if (mapped_arcs || indexed_arcs)
        fail("named-empty-silent", seed);
    }
    g_checks++;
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
inline int run_test_graph_fuzz_csr_s106_csr_builders_family(int argc,
                                                            char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s106_csr_builders_family",
      [](fn::fuzz_state_t &st) { fn::s106_csr_builders_family(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
