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
SOFTWARE.*/

// the s85 round of the graph fuzz campaign : the author 's new components
// -- the scc analysis family ( with_index , the mechanical analysis , the
// canonical canon analysis ) against the brute condensation oracles , the
// csr joined_edge_range flat walk against the per-row walk , and the
// named-edge builder 's remove_duplicate_edges knob against the kept-pair
// oracle . the degenerate shapes ( the empty graph , the lone node ) ride
// the SAME lambdas as the live draw ( the empty-dead instantiation lesson )
// . appended , the stream stays put .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_scc_s85_scc_analysis_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_scc_s85_scc_analysis_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_graph_gen.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s85_scc_analysis_round(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  fuzz_graph_t g = make_fuzz_graph(rng, seed, 2, 12, 3);
  const uintlen_t n = g.n;
  std::printf("  [s85]\n");
  // ---- the family oracle : the brute mutual-reachability partition ----
  // scc_of [ v ] = the brute component id ( the canonical labeling by
  // first-seen node , NOT the kernel 's row order ) .
  std::vector<uintlen_t> scc_of(n, uintlen_t(-1));
  {
    std::vector<std::vector<uint8_t>> reach(n, std::vector<uint8_t>(n, 0));
    for (uintlen_t s = 0; s < n; ++s) {
      reach[s][s] = 1;
      std::vector<uintlen_t> stack{s};
      while (!stack.empty()) {
        const uintlen_t u = stack.back();
        stack.pop_back();
        for (uintlen_t v : g.succs_f.range()[u])
          if (!reach[s][v]) {
            reach[s][v] = 1;
            stack.push_back(v);
          }
      }
    }
    uintlen_t brute_count{};
    for (uintlen_t v = 0; v < n; ++v) {
      if (scc_of[v] != uintlen_t(-1))
        continue;
      for (uintlen_t u = v; u < n; ++u)
        if (scc_of[u] == uintlen_t(-1) && reach[v][u] && reach[u][v])
          scc_of[u] = brute_count;
      ++brute_count;
    }
  }
  // ---- the with_index face : the forest matches the plain face + the
  // map is the partition 's own labeling ----
  {
    auto [sccs, map] =
        calculate_strongly_connected_components_with_index(g.succs_f);
    auto plain = calculate_strongly_connected_components(g.succs_f);
    std::vector<std::vector<uintlen_t>> got{}, want{};
    for (auto &&row : sccs.range())
      got.emplace_back(row.begin(), row.end());
    for (auto &&row : plain.range())
      want.emplace_back(row.begin(), row.end());
    if (got != want)
      fail("s85-with_index-forest", seed);
    g_checks++;
    // the map : every node 's id is the row holding it ; the ids form
    // the partition 's own [ 0 , count ) labeling .
    std::vector<uintlen_t> row_of_member(n, uintlen_t(-1));
    uintlen_t row{};
    for (auto &&r : sccs.range()) {
      for (uintlen_t v : r) {
        if (row_of_member[v] != uintlen_t(-1))
          fail("s85-map-total", seed);
        row_of_member[v] = row;
      }
      ++row;
    }
    for (uintlen_t v = 0; v < n; ++v)
      if (map[v] != row_of_member[v])
        fail("s85-map-label", seed);
    g_checks++;
    // the map answers the same partition as the brute oracle .
    for (uintlen_t u = 0; u < n; ++u)
      for (uintlen_t v = 0; v < n; ++v)
        if ((scc_of[u] == scc_of[v]) != (map[u] == map[v]))
          fail("s85-map-partition", seed);
    g_checks++;
  }
  // ---- the mechanical / canonical analysis faces : the same lambdas feed
  // the live graph , the empty graph and the lone node ( one instantiation
  // for every shape ) ----
  auto analysis_faces_ = [&](const traversal_result_t<pi_version_v> &f,
                             const std::vector<uintlen_t> &of_node,
                             const char *tag) {
    const auto m = calculate_strongly_connected_components_analysis(f);
    const auto c = calculate_strongly_connected_components_canon_analysis(f);
    const uintlen_t k = m.sccs.node_count();
    if (c.sccs.node_count() != k || m.dag_of_sccs.node_count() != k ||
        c.dag_of_sccs.node_count() != k)
      fail(tag, seed);
    g_checks++;
    // the mechanical dag rows : the oracle appends scc ( to ) to row
    // scc ( from ) per CROSSING edge , in the original edge order ( the
    // intra-scc arcs drop at the build -- a condensation dag carries no
    // self loops ) .
    std::vector<std::vector<uintlen_t>> mech_want(k);
    for (edge_id_t<pi_version_v> e : f.joined_edge_range())
      if (of_node[e.from] != of_node[e.to])
        mech_want[of_node[e.from]].push_back(of_node[e.to]);
    std::vector<std::vector<uintlen_t>> mech_got{};
    for (auto &&r : m.dag_of_sccs.range())
      mech_got.emplace_back(r.begin(), r.end());
    if (mech_got != mech_want)
      fail(tag, seed);
    g_checks++;
    if (!m.dag_of_sccs.invariant() || !c.dag_of_sccs.invariant())
      fail(tag, seed);
    g_checks++;
    // the canonical dag rows : the sorted duplicate-free self-loop-free
    // successor sets of the crossing edges .
    std::vector<std::set<uintlen_t>> canon_want(k);
    for (edge_id_t<pi_version_v> e : f.joined_edge_range())
      if (of_node[e.from] != of_node[e.to])
        canon_want[of_node[e.from]].insert(of_node[e.to]);
    for (uintlen_t u = 0; u < k; ++u) {
      std::vector<uintlen_t> row_got(c.dag_of_sccs.range()[u].begin(),
                                     c.dag_of_sccs.range()[u].end());
      std::vector<uintlen_t> row_want(canon_want[u].begin(),
                                      canon_want[u].end());
      if (row_got != row_want)
        fail(tag, seed);
      // the row discipline : sorted , unique , no self loop .
      if (!std::ranges::is_sorted(row_got))
        fail(tag, seed);
      if (std::ranges::adjacent_find(row_got) != row_got.end())
        fail(tag, seed);
      for (uintlen_t x : row_got)
        if (x == u)
          fail(tag, seed);
    }
    g_checks++;
    // the reverse topological partial order : every crossing edge walks
    // DOWN the row ids ( the successor 's row pops first ) .
    for (uintlen_t u = 0; u < k; ++u)
      for (uintlen_t x : c.dag_of_sccs.range()[u])
        if (!(x < u))
          fail(tag, seed);
    g_checks++;
  };
  {
    // the live graph rides the kernel 's own map ( the row labeling ) .
    auto [sccs, map] =
        calculate_strongly_connected_components_with_index(g.succs_f);
    analysis_faces_(g.succs_f, map, "s85-analysis-live");
    // the degenerate shapes : the empty graph + the lone node ( the same
    // lambdas , the same instantiation ) .
    analysis_faces_(
        make_basic_forest<pi_version_v>(std::vector<std::vector<uintlen_t>>{}),
        std::vector<uintlen_t>{}, "s85-analysis-empty");
    analysis_faces_(make_basic_forest<pi_version_v>(
                        std::vector<std::vector<uintlen_t>>{{}}),
                    std::vector<uintlen_t>{0}, "s85-analysis-lone");
  }
  // ---- the joined_edge_range flat walk : the triples equal the per-row
  // walk concatenated ( index = the global slot , from = the owning row ,
  // to = the raw target ) ----
  {
    std::vector<std::tuple<uintlen_t, uintlen_t, uintlen_t>> flat{};
    for (edge_id_t<pi_version_v> e : g.succs_f.joined_edge_range())
      flat.emplace_back(e.index, e.from, e.to);
    std::vector<std::tuple<uintlen_t, uintlen_t, uintlen_t>> want{};
    uintlen_t slot{};
    for (uintlen_t u = 0; u < n; ++u)
      for (uintlen_t v : g.succs_f.range()[u])
        want.emplace_back(slot++, u, v);
    if (flat != want)
      fail("s85-joined-edge-range", seed);
    g_checks++;
  }
  // ---- the named-edge dedup knob : the kept pairs are the LOWEST index
  // per distinct ( from , to ) ( after the keep filter ) ; the dropped
  // duplicates never fire the edge mapping ; every mentioned var stays a
  // node ----
  {
    const uintlen_t vars = uintlen_t(3 + g_div.mod(rng(), 4, seed));
    const uintlen_t pair_count = uintlen_t(1 + g_div.mod(rng(), 12, seed));
    std::vector<edge_id_t<pi_version_v>> pairs{};
    for (uintlen_t i = 0; i < pair_count; ++i)
      pairs.emplace_back(i, uintlen_t(g_div.mod(rng(), vars, seed)),
                         uintlen_t(g_div.mod(rng(), vars, seed)));
    std::set<uintlen_t> mapped_old_ids{};
    std::set<uintlen_t> dedup_old_ids{};
    graph_from_sparse_id_edges_t<pi_version_v> plain_g(
        pairs, [](edge_id_t<pi_version_v>) noexcept { return true; },
        [&](edge_id_t<pi_version_v> old_edge,
            edge_id_t<pi_version_v>) noexcept {
          mapped_old_ids.insert(old_edge.index);
        },
        [](uintlen_t, uintlen_t) noexcept {});
    graph_from_sparse_id_edges_t<pi_version_v> dedup_g(
        pairs, [](edge_id_t<pi_version_v>) noexcept { return true; },
        [&](edge_id_t<pi_version_v> old_edge,
            edge_id_t<pi_version_v>) noexcept {
          dedup_old_ids.insert(old_edge.index);
        },
        [](uintlen_t, uintlen_t) noexcept {},
        /*remove_duplicate_edges=*/true);
    // the oracle : the first ( lowest-index ) pair of every distinct
    // ( from , to ) is the keeper .
    std::map<std::pair<uintlen_t, uintlen_t>, uintlen_t> first_of_pair{};
    for (const auto &p : pairs) {
      const std::pair<uintlen_t, uintlen_t> key{p.from, p.to};
      if (!first_of_pair.count(key))
        first_of_pair.emplace(key, p.index);
    }
    if (dedup_g.graph.edge_count() != first_of_pair.size())
      fail("s85-dedup-count", seed);
    g_checks++;
    // the plain face keeps every pair ( the knob 's default off ) .
    if (plain_g.graph.edge_count() != pair_count)
      fail("s85-plain-count", seed);
    g_checks++;
    // only the keepers fire the mapping .
    std::set<uintlen_t> want_keepers{};
    for (const auto &[key, idx] : first_of_pair)
      want_keepers.insert(idx);
    if (dedup_old_ids != want_keepers)
      fail("s85-dedup-kept", seed);
    g_checks++;
    if (mapped_old_ids.size() != pair_count)
      fail("s85-plain-mapped", seed);
    g_checks++;
    // the var universe is the same on both sides .
    if (plain_g.graph.node_count() != dedup_g.graph.node_count())
      fail("s85-dedup-nodes", seed);
    g_checks++;
    // the kept pair table : the ( src , dest , index ) sort + the dedup
    // keep the lowest index per pair .
    if (dedup_g.sorted_src_dest_pairs.size() != first_of_pair.size())
      fail("s85-dedup-table", seed);
    g_checks++;
    // the csr invariant holds on both graphs .
    if (!plain_g.graph.invariant() || !dedup_g.graph.invariant())
      fail("s85-dedup-invariant", seed);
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
inline int run_test_graph_fuzz_scc_s85_scc_analysis_round(int argc,
                                                          char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s85_scc_analysis_round",
      [](fn::fuzz_state_t &st) { fn::s85_scc_analysis_round(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
