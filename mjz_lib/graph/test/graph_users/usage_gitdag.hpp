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
#ifndef MJZ_GITDAG_USAGE_HEADER_GUARD_2026_
#define MJZ_GITDAG_USAGE_HEADER_GUARD_2026_

/* UX-study file #4: a mini git commit-DAG analyzer, written by a first-time
   user of mjz::graph_ns. Plain user code on purpose -- no macros, no mains.

   Edge direction convention (mine, printed in the report):
       every edge points parent -> child, so "time flows forward".
       "X is an ancestor of Y"  <=>  Y is reachable from X.
       "generation number"      <=>  longest path from any root
                                     ( == Kahn wave index - 1 ).
*/

#include "../../csr.hpp" // make_basic_forest, traversal_result_t, make_forest_given_parents_includes
#include "../../reach.hpp" // reachability_checker_t (pulls in algo.hpp = whole family)
#include "../../search.hpp" // calculate_breadth_first_levels_and_parent, calculate_depth_first_intervals
#include "../../toposort.hpp" // calculate_acyclic_graph_sequenced_components

namespace gitdag_usage {

namespace g = mjz::graph_ns;
using mjz::uintlen_t; // NB: the scalar lives in the PARENT ns mjz, not graph_ns
inline constexpr uintlen_t none = uintlen_t(-1); // no parent / no merge-base
inline constexpr uintlen_t node_count = 12;      // c0..c11

struct commit_t {
  std::string_view name;
  std::array<uintlen_t, 2> parents; // first parent first
  int parent_count;
};

// c0 root; c1..c4 main line; c5,c6 branch off c2; c7 = merge(c4,c6);
// c8,c9 after the merge; c10,c11 an unrelated orphan line.
// node id K == commit cK (chosen so the table below is self-evident).
inline constexpr std::array<commit_t, node_count> commits{{
    {"c0", {none, none}, 0},
    {"c1", {0, none}, 1},
    {"c2", {1, none}, 1},
    {"c3", {2, none}, 1},
    {"c4", {3, none}, 1},
    {"c5", {2, none}, 1},
    {"c6", {5, none}, 1},
    {"c7", {4, 5}, 2},
    {"c8", {7, none}, 1},
    {"c9", {8, none}, 1},
    {"c10", {none, none}, 0},
    {"c11", {10, none}, 1},
}};
// (c7 is the merge: parents c4 (node 4) first, c6 (node 5) second.)

inline int gitdag_entry() {
  int failures = 0;
  auto check = [&](bool ok, std::string_view what) {
    std::cout << (ok ? "  [ok]   " : "  [FAIL] ") << what << '\n';
    if (!ok)
      ++failures;
  };

  // ---- build the commit graph: rows of children, edges parent -> child ----
  std::array<std::vector<uintlen_t>, node_count> child_rows{};
  for (uintlen_t i = 0; i < node_count; ++i)
    for (uintlen_t j = 0; j < uintlen_t(commits[i].parent_count); ++j)
      child_rows[commits[i].parents[j]].push_back(i);

  const auto dag = g::make_basic_forest(child_rows);
  const auto preds = dag.make_inv(); // child -> parents

  std::cout << "=== mini git commit-DAG analyzer ===\n"
            << "nodes: " << dag.node_count() << ", edges: " << dag.edge_count()
            << " (direction: parent -> child)\n";

  // ---- ancestry queries via the reachability face (reach.hpp) ----
  g::reachability_checker_t<mjz::version_t{}> reach(child_rows);
  struct anc_pin_t {
    uintlen_t anc, desc;
    bool want;
  };
  constexpr std::array<anc_pin_t, 4> anc_pins{
      {{0, 9, true}, {4, 7, true}, {6, 4, false}, {11, 9, false}}};
  std::cout << "--- ancestry (reachability_checker_t::can_reach) ---\n";
  for (auto [a, d, want] : anc_pins) {
    const bool got = reach.can_reach(a, d); // a reaches d <=> a ancestor of d
    std::cout << "  " << commits[a].name << " ancestor-of " << commits[d].name
              << " : " << (got ? "yes" : "no") << '\n';
    check(got == want, "ancestry " + std::string(commits[a].name) + " -> " +
                           std::string(commits[d].name));
  }

  // ---- generation numbers: Kahn waves of the forward DAG (toposort.hpp) ----
  auto [waves, wave_count] =
      g::calculate_acyclic_graph_sequenced_components(dag);
  std::vector<uintlen_t> gen(node_count, none);
  for (uintlen_t i = 0; i < node_count; ++i)
    gen[i] = waves[i] > 0 ? uintlen_t(waves[i] - 1) : none;

  constexpr std::array<uintlen_t, node_count> gen_pins{0, 1, 2, 3, 4, 3,
                                                       4, 5, 6, 7, 0, 1};
  std::cout << "--- generation numbers (Kahn wave - 1; " << wave_count
            << " waves) ---\n  ";
  for (uintlen_t i = 0; i < node_count; ++i)
    std::cout << commits[i].name << '=' << gen[i] << ' ';
  std::cout << '\n';
  for (uintlen_t i = 0; i < node_count; ++i)
    check(gen[i] == gen_pins[i],
          "generation of " + std::string(commits[i].name));

  // ---- ancestor sets: BFS on the inverse graph (search.hpp) ----
  auto ancestors_of = [&](uintlen_t x) {
    std::vector<uintlen_t> level(node_count, 0), order(node_count, 0),
        parent(node_count, 0);
    std::array<uintlen_t, 1> start{x};
    std::ignore = g::calculate_breadth_first_levels_and_parent(
        level, order, parent, preds, start, g::dummy_lambda_t{},
        g::dummy_lambda_t{}, g::dummy_lambda_t{});
    return level; // level[i] != 0 <=> i is an ancestor of x (x included)
  };

  // ---- merge-base: deepest common ancestor (max generation wins) ----
  auto merge_base = [&](uintlen_t a, uintlen_t b, auto &common_out) {
    const auto la = ancestors_of(a), lb = ancestors_of(b);
    uintlen_t best = none;
    for (uintlen_t i = 0; i < node_count; ++i)
      if (la[i] && lb[i]) {
        common_out.push_back(i);
        if (best == none || gen[i] > gen[best])
          best = i;
      }
    return best;
  };
  std::cout << "--- merge-base (deepest common ancestor) ---\n";
  {
    std::vector<uintlen_t> common;
    const uintlen_t mb = merge_base(4, 6, common); // c4 vs c6
    std::cout << "  common ancestors(c4,c6): ";
    for (uintlen_t c : common)
      std::cout << commits[c].name << ' ';
    std::cout << "\n  merge-base(c4,c6) = "
              << (mb == none ? "<none>" : commits[mb].name.data()) << '\n';
    check(mb == 2, "merge-base(c4,c6) == c2");
  }
  {
    std::vector<uintlen_t> common;
    const uintlen_t mb = merge_base(9, 11, common); // c9 vs c11
    std::cout << "  common ancestors(c9,c11): <none>\n  merge-base(c9,c11) = "
              << (mb == none ? "<none>" : commits[mb].name.data()) << '\n';
    check(mb == none && common.empty(),
          "merge-base(c9,c11) == none (unrelated histories)");
  }

  // ---- first-parent history of c9: DFS parents in the first-parent forest
  // ----
  std::array<uintlen_t, node_count> first_parent{};
  for (uintlen_t i = 0; i < node_count; ++i)
    first_parent[i] = commits[i].parent_count ? commits[i].parents[0] : none;
  const auto fp_forest =
      g::make_forest_given_parents_includes<mjz::version_t{}>(
          first_parent, [](uintlen_t p, uintlen_t) noexcept {
            return p != none; // roots have no first parent
          });
  std::vector<uintlen_t> dfs_begin(node_count, 0), dfs_end(node_count, 0),
      dfs_parent(node_count, 0);
  std::ignore = g::calculate_depth_first_intervals(
      dfs_begin, dfs_end, dfs_parent, fp_forest,
      std::views::iota(uintlen_t{0}, node_count));

  std::vector<uintlen_t> history; // c9, then each first parent, up to the root
  for (uintlen_t c = 9; c != none; c = dfs_parent[c])
    history.push_back(c);
  const std::array<uintlen_t, 8> hist_pins{9, 8, 7, 4, 3, 2, 1, 0};
  std::cout << "--- first-parent history of c9 ---\n  ";
  for (uintlen_t c : history)
    std::cout << commits[c].name << ' ';
  std::cout << '\n';
  check(history.size() == hist_pins.size() &&
            std::equal(history.begin(), history.end(), hist_pins.begin()),
        "first-parent history of c9 == c9 c8 c7 c4 c3 c2 c1 c0");

  // ---- bonus cross-check: can_reach vs BFS ground truth, all 144 pairs ----
  int mismatch = 0;
  for (uintlen_t d = 0; d < node_count; ++d) {
    const auto anc = ancestors_of(d);
    for (uintlen_t a = 0; a < node_count; ++a)
      if (reach.can_reach(a, d) != (anc[a] != 0))
        ++mismatch;
  }
  std::cout << "--- cross-check: reachability face vs BFS ground truth: "
            << mismatch << " mismatches over 144 pairs\n";
  check(mismatch == 0, "reachability agrees with BFS on every pair");

  std::cout << (failures ? "RESULT: FAILED " : "RESULT: ALL PINS VERIFIED ")
            << "(" << failures << " failures)\n";
  return failures;
}

} // namespace gitdag_usage

#endif // MJZ_GITDAG_USAGE_HEADER_GUARD_2026_
