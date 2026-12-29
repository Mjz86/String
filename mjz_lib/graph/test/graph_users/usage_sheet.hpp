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
/* usage_sheet.hpp -- a tiny spreadsheet-recalculation engine built on
 * mjz::graph_ns by a first-time user of the library (UX usage 5).
 *
 * MODEL / EDGE SEMANTICS (the one design decision that must be documented):
 *   Every cell has an arbitrary integer id (a "sparse id"; built with the
 *   graph_from_sparse_id_edges_t face of csr.hpp).  One arc is stored per
 *   formula reference:
 *         arc  Y -> X   <=>  "cell Y feeds cell X"  <=>  "X's formula reads Y".
 *   Consequences of that orientation:
 *     - a topological order of this graph IS a valid recalculation order
 *       (inputs come first, consumers last);
 *     - "which cells must recalc when A1 changes" = cells reachable from A1
 *       in this graph (forward BFS);
 *     - "which cells feed D7" = cells reachable from D7 in the transposed
 *       graph (make_inv() + BFS) -- i.e. D7's transitive dependencies.
 */

#ifndef MJZ_GRAPH_USERS_USAGE_SHEET_FILE_GUARD_
#define MJZ_GRAPH_USERS_USAGE_SHEET_FILE_GUARD_

#include "../../csr.hpp"      // basic_forest_t / graph_from_sparse_id_edges_t
#include "../../scc.hpp"      // SCC + condensation analysis
#include "../../search.hpp"   // BFS kernel
#include "../../toposort.hpp" // layered Kahn

namespace sheet_recalc_usage_ns {
namespace g = ::mjz::graph_ns;
using ::mjz::uintlen_t;
using ::mjz::version_t;

inline constexpr version_t k_sheet_ver{}; /* named version, per lib guidance */

/* ------------------------------ the sheet ------------------------------ */

struct cell_t {
  const char *name;
  uintlen_t id;
};
inline constexpr std::array<cell_t, 7> k_cells{{{"A1", 101},
                                                {"B2", 202},
                                                {"C5", 305},
                                                {"D7", 407},
                                                {"E9", 509},
                                                {"F1", 601},
                                                {"H1", 801}}};

struct arc_t {
  uintlen_t feeds; /* Y: the input  */
  uintlen_t fed;   /* X: the reader */
};
/* B2=A1*2, C5=A1+B2, D7=C5+1, E9=D7+C5, F1=H1+1, H1=F1*2 (cycle on purpose) */
inline constexpr std::array<arc_t, 8> k_arcs{{{101, 202},
                                              {101, 305},
                                              {202, 305},
                                              {305, 407},
                                              {305, 509},
                                              {407, 509},
                                              {801, 601},
                                              {601, 801}}};

inline constexpr std::array<uintlen_t, 5> k_expect_recalc_A1{101, 202, 305, 407,
                                                             509};
inline constexpr std::array<uintlen_t, 3> k_expect_feed_D7{101, 202, 305};
inline constexpr std::array<uintlen_t, 2> k_expect_cycle{601, 801};

constexpr const char *name_of(uintlen_t id) noexcept {
  for (const cell_t &c : k_cells)
    if (c.id == id)
      return c.name;
  return "??";
}
constexpr bool arcs_only_use_known_ids() {
  for (const arc_t &a : k_arcs) {
    bool f = false, t = false;
    for (const cell_t &c : k_cells) {
      f = f || c.id == a.feeds;
      t = t || c.id == a.fed;
    }
    if (!(f && t))
      return false;
  }
  return true;
}
static_assert(k_cells.size() == 7, "the demo sheet has 7 cells");
static_assert(arcs_only_use_known_ids(), "arc table names an unknown cell id");
static_assert(name_of(407)[0] == 'D', "constexpr cell-name lookup works");

/* ------------------------------- engine -------------------------------- */

inline int run_sheet_recalc_demo() {
  int checks = 0, fails = 0;
  auto check = [&](bool ok, const char *what) {
    ++checks;
    if (!ok) {
      ++fails;
      std::printf("  [FAIL] %s\n", what);
    }
    return ok;
  };
  auto same_set = [](std::vector<uintlen_t> a, std::vector<uintlen_t> b) {
    std::ranges::sort(a);
    std::ranges::sort(b);
    return a == b;
  };
  constexpr auto noop = [](auto &&...) noexcept {};

  std::printf("== spreadsheet recalc engine (mjz::graph_ns, sparse-id CSR) "
              "==\n7 cells / 8 arcs; arc Y->X means \"Y feeds X\" (X reads "
              "Y).\n\n");

  /* (1) sparse cell ids -> dense CSR ---------------------------------- */
  using edge_id_t = g::edge_id_t<k_sheet_ver>;
  std::vector<edge_id_t> arc_ids;
  arc_ids.reserve(k_arcs.size());
  for (uintlen_t i = 0; i < k_arcs.size(); ++i)
    arc_ids.push_back(edge_id_t{i, k_arcs[i].feeds, k_arcs[i].fed});

  const g::graph_from_sparse_id_edges_t<k_sheet_ver> sheet{
      arc_ids,
      /*keep_edge_i*/ [](edge_id_t) noexcept -> bool { return true; },
      /*edge_maping*/ [](edge_id_t, edge_id_t) noexcept {},
      /*node_mapping*/ [](uintlen_t, uintlen_t) noexcept {}};
  const g::traversal_result_t<k_sheet_ver> &graph = sheet.graph;

  check(graph.is_canon_graph(), "built CSR passes is_canon_graph()");
  check(graph.node_count() == 7, "7 nodes");
  check(graph.edge_count() == 8, "8 arcs");
  bool roundtrip = true;
  for (const cell_t &c : k_cells)
    roundtrip &= (sheet.get_var_of(sheet.get_index_of(c.id)) == c.id);
  check(roundtrip, "sparse id <-> dense index round-trip for all cells");

  /* (2) circular references: a component is circular if it has >= 2
   *     members or references itself (scc_has_cycle bit) -------------- */
  const auto cyc = g::calculate_strongly_connected_components_analysis(graph);
  std::vector<std::vector<uintlen_t>> cycle_groups;
  {
    uintlen_t row = 0;
    for (auto &&members : cyc.sccs.range()) {
      if (cyc.scc_has_cycle[row])
        cycle_groups.emplace_back(members.begin(), members.end());
      ++row;
    }
  }
  for (std::vector<uintlen_t> &grp : cycle_groups)
    for (uintlen_t &idx : grp)
      idx = sheet.get_var_of(idx);

  check(cyc.sccs.node_count() == 6, "6 SCCs total (7 cells, one 2-cycle)");
  check(cycle_groups.size() == 1, "exactly one circular-reference group");
  if (cycle_groups.size() == 1)
    check(same_set(cycle_groups[0],
                   {k_expect_cycle.begin(), k_expect_cycle.end()}),
          "the circular group is exactly {F1, H1}");
  std::printf("1) circular references: %u group(s)\n",
              (unsigned)cycle_groups.size());
  for (const std::vector<uintlen_t> &grp : cycle_groups) {
    std::printf("     { ");
    for (uintlen_t id : grp)
      std::printf("%s(%llu) ", name_of(id), (unsigned long long)id);
    std::printf("}  -> left in ERR state\n");
  }

  /* (3) recalculation order: layered Kahn; cyclic leftovers = none_v ---- */
  auto [order, waves] =
      g::calculate_acyclic_graph_topological_sort_components(graph);
  const uintlen_t none_v = uintlen_t(-1);
  std::vector<uintlen_t> pos(graph.node_count(), none_v);
  std::vector<uintlen_t> recalc_ids;
  for (uintlen_t i = 0; i < order.size(); ++i)
    if (order[i] != none_v) {
      pos[order[i]] = i;
      recalc_ids.push_back(sheet.get_var_of(order[i]));
    }
  std::vector<uintlen_t> blocked_ids;
  for (uintlen_t i = 0; i < graph.node_count(); ++i)
    if (pos[i] == none_v)
      blocked_ids.push_back(sheet.get_var_of(i));

  bool deps_first = true;
  for (const edge_id_t &e : graph.joined_edge_range())
    if (pos[e.from] != none_v && pos[e.to] != none_v)
      deps_first &= pos[e.from] < pos[e.to];
  check(recalc_ids.size() == 5, "5 sortable cells in the recalc order");
  check(waves == 5, "5 Kahn waves");
  check(deps_first, "every cell appears after all of its dependencies");
  check(same_set(recalc_ids,
                 {k_expect_recalc_A1.begin(), k_expect_recalc_A1.end()}),
        "recalc set is exactly {A1,B2,C5,D7,E9}");
  check(same_set(blocked_ids, {k_expect_cycle.begin(), k_expect_cycle.end()}),
        "unsortable leftovers are exactly {F1,H1}");

  /* (4) actually recalc, in that order --------------------------------- */
  std::map<uintlen_t, long long> val;
  auto get = [&val](uintlen_t id) -> long long { return val.find(id)->second; };
  std::printf("2) recalculation order (%llu of %llu cells, %llu waves):\n",
              (unsigned long long)recalc_ids.size(),
              (unsigned long long)graph.node_count(),
              (unsigned long long)waves);
  for (uintlen_t id : recalc_ids) {
    long long v = -1;
    switch (id) {
    case 101:
      v = 5;
      break; /* A1 = 5          */
    case 202:
      v = get(101) * 2;
      break; /* B2 = A1*2      */
    case 305:
      v = get(101) + get(202);
      break; /* C5 = A1+B2     */
    case 407:
      v = get(305) + 1;
      break; /* D7 = C5+1      */
    case 509:
      v = get(407) + get(305);
      break; /* E9 = D7+C5     */
    default:
      break;
    }
    val[id] = v;
    std::printf("     %s(%llu) = %lld\n", name_of(id), (unsigned long long)id,
                v);
  }
  check(val[101] == 5 && val[202] == 10 && val[305] == 15 && val[407] == 16 &&
            val[509] == 31,
        "recalculated values are A1=5 B2=10 C5=15 D7=16 E9=31");

  /* (5) "I edited A1 -- what must recalc?" forward BFS from A1 --------- */
  const uintlen_t a1_idx = sheet.checked_get_index_of(101);
  check(a1_idx != none_v, "A1 present in the graph");
  std::vector<uintlen_t> level(graph.node_count(), 0), bfso(graph.node_count());
  std::vector<uintlen_t> dirty_idx;
  auto [dmax, dcount] = g::calculate_breadth_first_levels_no_parent(
      level, bfso, graph, std::array<uintlen_t, 1>{a1_idx},
      [&dirty_idx](uintlen_t node, uintlen_t) noexcept {
        dirty_idx.push_back(node);
      },
      noop, noop);
  std::vector<uintlen_t> dirty_ids;
  for (uintlen_t idx : dirty_idx)
    dirty_ids.push_back(sheet.get_var_of(idx));
  check(dcount == 5, "BFS from A1 visits 5 cells");
  check(same_set(dirty_ids,
                 {k_expect_recalc_A1.begin(), k_expect_recalc_A1.end()}),
        "edit-A1 recalc set is exactly {A1,B2,C5,D7,E9}");
  std::printf("3) edit A1 -> must recalc:");
  for (uintlen_t id : dirty_ids)
    std::printf(" %s", name_of(id));
  std::printf("  (%llu cells, BFS depth %llu)\n", (unsigned long long)dcount,
              (unsigned long long)dmax);

  /* (6) "what feeds D7?" -- BFS from D7 on the transposed graph --------- */
  const g::traversal_result_t<k_sheet_ver> deps_graph =
      graph.make_inv(); /* X -> Y == "X depends on Y" */
  const uintlen_t d7_idx = sheet.checked_get_index_of(407);
  check(d7_idx != none_v, "D7 present in the graph");
  std::vector<uintlen_t> level2(deps_graph.node_count(), 0),
      bfso2(deps_graph.node_count());
  std::vector<uintlen_t> feeder_idx;
  g::calculate_breadth_first_levels_no_parent(
      level2, bfso2, deps_graph, std::array<uintlen_t, 1>{d7_idx},
      [&feeder_idx](uintlen_t node, uintlen_t) noexcept {
        feeder_idx.push_back(node);
      },
      noop, noop);
  std::vector<uintlen_t> direct_ids;
  for (uintlen_t to : deps_graph.get_toes_of(d7_idx))
    direct_ids.push_back(sheet.get_var_of(to));
  std::vector<uintlen_t> feeder_ids;
  for (uintlen_t idx : feeder_idx)
    if (idx != d7_idx)
      feeder_ids.push_back(sheet.get_var_of(idx));
  check(
      same_set(feeder_ids, {k_expect_feed_D7.begin(), k_expect_feed_D7.end()}),
      "feeders of D7 are exactly {A1,B2,C5}");
  check(direct_ids.size() == 1 && direct_ids[0] == 305,
        "D7's only direct input is C5");
  std::printf("4) cells feeding D7: direct:");
  for (uintlen_t id : direct_ids)
    std::printf(" %s", name_of(id));
  std::printf(" ; direct+transitive:");
  for (uintlen_t id : feeder_ids)
    std::printf(" %s", name_of(id));
  std::printf("  (%llu cells)\n", (unsigned long long)feeder_ids.size());

  std::printf("\nself-checks: %d/%d passed%s\n", checks - fails, checks,
              fails ? "  <-- FAILURES" : "");
  return fails ? 1 : 0;
}
} // namespace sheet_recalc_usage_ns

/* global-scope entry point; returns 0 iff every expected fact held */
inline int sheet_recalc_entry() {
  return sheet_recalc_usage_ns::run_sheet_recalc_demo();
}

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_usage_sheet(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return sheet_recalc_usage_ns::run_sheet_recalc_demo();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GRAPH_USERS_USAGE_SHEET_FILE_GUARD_
