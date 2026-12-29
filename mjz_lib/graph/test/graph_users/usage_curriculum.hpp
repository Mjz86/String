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
// usage_curriculum.hpp -- UX usage 8: a university curriculum planner on
// mjz::graph_ns, used for the FIRST time by this author. The catalog has 11
// courses; colloquium and capstone mutually require each other (deliberate
// circular pair). Finds every circular prereq group, the min-semester
// schedule for non-circular courses, the longest prereq chain, and the damage
// of deferring 'alg' -- every expected fact checked against hand-rolled
// oracles.
// Faces used (found via ALGO.md + reading headers): csr.hpp
// make_basic_inv_forest; scc.hpp SCC with_index/_analysis; toposort.hpp
// calculate_graph_sequenced_components (waves + cycle marks) and
// calculate_acyclic_graph_topological_sort_waves (schedule rows);
// search.hpp calculate_breadth_first_levels_and_parent ('alg' closure).

#ifndef MJZ_GRAPH_USERS_usage_curriculum_HPP_FILE_
#define MJZ_GRAPH_USERS_usage_curriculum_HPP_FILE_

#include "../../csr.hpp"
#include "../../scc.hpp"
#include "../../search.hpp"
#include "../../toposort.hpp"

namespace curriculum_usage {

using mjz::uintlen_t;
using namespace mjz::graph_ns;

enum : uintlen_t {
  k_calc1 = 0,
  k_calc2,
  k_linalg,
  k_intro,
  k_prog1,
  k_ds,
  k_alg,
  k_theo,
  k_phys1,
  k_colloq,
  k_capstone,
  k_course_count
};
inline constexpr std::array<const char *, k_course_count> k_names{
    "calc1", "calc2", "lin-alg", "intro",      "prog1",   "ds",
    "alg",   "theo",  "phys1",   "colloquium", "capstone"};

struct req_t {
  uintlen_t course, prereq;
};
// (course, prerequisite) pairs; the last two arcs are the circular pair.
inline constexpr std::array<req_t, 12> k_catalog{{
    {k_calc2, k_calc1},
    {k_linalg, k_calc2},
    {k_prog1, k_intro},
    {k_ds, k_prog1},
    {k_alg, k_ds},
    {k_alg, k_linalg},
    {k_theo, k_ds},
    {k_phys1, k_calc1},
    {k_colloq, k_theo},
    {k_colloq, k_capstone},
    {k_capstone, k_alg},
    {k_capstone, k_colloq},
}};

// course -> its prerequisite list, optionally waiving the catalog's
// "colloquium requires capstone" arc (the way an advisor would repair the
// pair).
inline std::vector<std::vector<uintlen_t>>
make_prereq_rows(bool waive_pair_arc) {
  std::vector<std::vector<uintlen_t>> rows(k_course_count);
  for (req_t r : k_catalog) {
    if (waive_pair_arc && r.course == k_colloq && r.prereq == k_capstone)
      continue;
    rows[r.course].push_back(r.prereq);
  }
  return rows;
}

// --- compile-time proof the library's SCC machinery is really constexpr ---
constexpr bool exactly_one_circular_pair_() {
  std::vector<std::vector<uintlen_t>> rows(k_course_count);
  for (req_t r : k_catalog)
    rows[r.course].push_back(r.prereq);
  auto [sccs, of_node] = // node -> component row
      calculate_strongly_connected_components_with_index<>(
          make_basic_inv_forest<>(rows));
  uintlen_t multi_rows{};
  bool pair_row{};
  for (uintlen_t r = 0; r < sccs.node_count(); ++r) {
    auto members = sccs.get_toes_of(r);
    if (members.size() < 2)
      continue;
    multi_rows++;
    bool colloq{}, capstone{};
    for (uintlen_t m : members) {
      colloq = colloq || m == k_colloq;
      capstone = capstone || m == k_capstone;
    }
    pair_row = colloq && capstone;
  }
  return multi_rows == 1 && pair_row &&
         of_node[k_colloq] == of_node[k_capstone];
}
static_assert(exactly_one_circular_pair_(),
              "the catalog's circular pair is {colloquium, capstone}");

// --- independent oracles (hand-rolled, no library code) ---
inline std::vector<uint8_t>
circular_mask(const std::vector<std::vector<uintlen_t>> &rows) {
  std::vector<std::vector<uintlen_t>> deps(k_course_count); // my own dependents
  for (uintlen_t v = 0; v < k_course_count; ++v)
    for (uintlen_t p : rows[v])
      deps[p].push_back(v);
  auto reaches = [&](uintlen_t from, uintlen_t to) {
    std::vector<uint8_t> seen(k_course_count, 0);
    std::vector<uintlen_t> stack{from};
    while (!stack.empty()) {
      uintlen_t u = stack.back();
      stack.pop_back();
      if (seen[u])
        continue;
      seen[u] = 1;
      for (uintlen_t v : deps[u])
        stack.push_back(v);
    }
    return seen[to] != 0;
  };
  std::vector<uint8_t> cyclic(k_course_count, 0);
  for (uintlen_t u = 0; u < k_course_count; ++u)
    for (uintlen_t v = u + 1; v < k_course_count; ++v)
      if (reaches(u, v) && reaches(v, u))
        cyclic[u] = cyclic[v] = 1;
  return cyclic;
}

inline int earliest_oracle(uintlen_t v,
                           const std::vector<std::vector<uintlen_t>> &rows,
                           const std::vector<uint8_t> &cyclic,
                           std::vector<int> &memo) {
  if (memo[v] >= 0)
    return memo[v];
  int e = 1;
  for (uintlen_t p : rows[v])
    if (!cyclic[p])
      e = std::max(e, 1 + earliest_oracle(p, rows, cyclic, memo));
  return memo[v] = e; // unlimited courses per semester: 1 + deepest prereq
}

inline bool
requires_transitively(uintlen_t v, uintlen_t target,
                      const std::vector<std::vector<uintlen_t>> &rows) {
  std::vector<uint8_t> seen(k_course_count, 0);
  std::vector<uintlen_t> stack(rows[v].begin(), rows[v].end());
  while (!stack.empty()) {
    uintlen_t u = stack.back();
    stack.pop_back();
    if (seen[u])
      continue;
    seen[u] = 1;
    if (u == target)
      return true;
    for (uintlen_t p : rows[u])
      stack.push_back(p);
  }
  return false;
}

// --- the planner ---
inline int run_curriculum_planner() {
  int failures = 0, checks = 0;
  auto check = [&](bool ok, const char *what) {
    std::printf("  [%s] %s\n", ok ? "ok " : "FAIL", what);
    checks++;
    if (!ok)
      failures++;
  };
  auto name = [](uintlen_t c) { return k_names[c]; };

  const auto rows = make_prereq_rows(false);
  const auto unlock = make_basic_inv_forest<>(rows); // prereq -> dependents
  const auto cyclic = circular_mask(rows);
  const uintlen_t n_cyclic = uintlen_t(std::ranges::count(cyclic, 1));

  std::printf(
      "curriculum: %u courses, %zu catalog arcs (%u circular courses)\n",
      unsigned(k_course_count), k_catalog.size(), unsigned(n_cyclic));

  // (1) circular prerequisite groups, via SCC + condensation analysis.
  const auto analysis =
      calculate_strongly_connected_components_analysis<>(unlock);
  std::vector<std::vector<uintlen_t>> groups;
  for (uintlen_t r = 0; r < analysis.sccs.node_count(); ++r) {
    auto members = analysis.sccs.get_toes_of(r);
    if (members.size() >= 2 || analysis.scc_has_cycle[r])
      groups.emplace_back(members.begin(), members.end());
  }
  std::printf("(1) circular prerequisite groups: %zu\n", groups.size());
  for (auto &g : groups) {
    std::sort(g.begin(), g.end());
    std::printf("    { ");
    for (uintlen_t m : g)
      std::printf("%s ", name(m));
    std::printf("}\n");
  }
  check(groups.size() == 1, "exactly one circular group");
  check(groups.size() == 1 && groups[0].size() == 2 &&
            groups[0][0] == k_colloq && groups[0][1] == k_capstone,
        "the group is {colloquium, capstone} (library == oracle == expected)");

  // (2) minimum semesters for the non-circular courses: layered Kahn waves
  // over the SCC condensation. Positive wave = semester; negative = circular.
  const auto [seq, wave_count] =
      calculate_graph_sequenced_components<>(analysis.sccs, unlock);
  std::vector<std::vector<uintlen_t>> semesters(k_course_count + 1);
  int noncircular_semesters = 0;
  for (uintlen_t v = 0; v < k_course_count; ++v)
    if (mjz::intlen_t(seq[v]) > 0) {
      semesters[unsigned(seq[v])].push_back(v);
      noncircular_semesters = std::max(noncircular_semesters, int(seq[v]));
    }
  std::printf("(2) non-circular schedule takes %d semesters "
              "(condensation wave count: %d)\n",
              noncircular_semesters, int(wave_count));
  std::vector<int> memo(k_course_count, -1);
  for (uintlen_t v = 0; v < k_course_count; ++v)
    if (!cyclic[v])
      earliest_oracle(v, rows, cyclic, memo);
  bool schedule_matches_oracle = noncircular_semesters == 4;
  for (uintlen_t v = 0; v < k_course_count; ++v)
    if (!cyclic[v] && int(seq[v]) != memo[v])
      schedule_matches_oracle = false;
  for (size_t s = 1; s <= size_t(noncircular_semesters); ++s) {
    std::printf("    semester %zu:", s);
    for (uintlen_t v : semesters[s])
      std::printf(" %s", name(v));
    std::printf("\n");
    std::sort(semesters[s].begin(), semesters[s].end());
  }
  check(schedule_matches_oracle,
        "per-course semester == oracle (unlimited-load DP)");
  check(noncircular_semesters == 4 &&
            semesters[1] == std::vector<uintlen_t>({k_calc1, k_intro}) &&
            semesters[2] ==
                std::vector<uintlen_t>({k_calc2, k_prog1, k_phys1}) &&
            semesters[3] == std::vector<uintlen_t>({k_linalg, k_ds}) &&
            semesters[4] == std::vector<uintlen_t>({k_alg, k_theo}),
        "semesters: {calc1,intro},{calc2,prog1,phys1},{lin-alg,ds},{alg,theo}");
  check(seq[k_colloq] == -wave_count && seq[k_capstone] == -wave_count &&
            wave_count == 5,
        "circular pair never scheduled: wave -5 of 5 (pinned by data)");

  // (3) longest prerequisite chain among non-circular courses = deepest wave.
  int longest = 0;
  for (uintlen_t v = 0; v < k_course_count; ++v)
    if (!cyclic[v])
      longest = std::max(longest, memo[v]);
  const uintlen_t chain[]{k_intro, k_prog1, k_ds, k_theo};
  bool chain_ok = longest == 4;
  for (uintlen_t i = 0; i < 4 && chain_ok; ++i) {
    chain_ok = int(seq[chain[i]]) == int(i + 1); // wave == position on chain
    if (i && chain_ok)
      chain_ok = requires_transitively(chain[i], chain[i - 1], rows);
  }
  std::printf("(3) longest non-circular chain: %d courses "
              "(intro -> prog1 -> ds -> theo)\n",
              longest);
  check(chain_ok, "chain intro,prog1,ds,theo has consecutive waves 1..4");
  check(longest == 4 && noncircular_semesters == longest,
        "longest chain == min semesters == 4 (pinned by data)");

  // (4) "if alg is deferred": forward closure of alg in the unlock graph.
  std::vector<uintlen_t> level(k_course_count, 0), order(k_course_count),
      parent(k_course_count);
  const uintlen_t roots[]{k_alg};
  auto entry_cb = [&](uintlen_t, uintlen_t, uintlen_t) noexcept {};
  auto edge_cb = [&](auto &&) noexcept {};
  auto [max_level, n_visited] = calculate_breadth_first_levels_and_parent<>(
      level, order, parent, unlock, roots, entry_cb, edge_cb, edge_cb);
  std::vector<uintlen_t> impossible;
  for (uintlen_t v = 0; v < k_course_count; ++v)
    if (level[v])
      impossible.push_back(v);
  std::sort(impossible.begin(), impossible.end());
  bool oracle_ok =
      true; // visited(v) <=> v requires alg transitively (or is alg)
  for (uintlen_t v = 0; v < k_course_count; ++v)
    oracle_ok =
        oracle_ok && (level[v] != 0) ==
                         (v == k_alg || requires_transitively(v, k_alg, rows));
  std::printf("(4) deferring 'alg' makes impossible:");
  for (uintlen_t v : impossible)
    std::printf(" %s", name(v));
  std::printf("\n    cascade: alg -> capstone -> colloquium "
              "(parents %u %u)\n",
              unsigned(parent[k_capstone]), unsigned(parent[k_colloq]));
  check(n_visited == 3 && max_level == 3,
        "BFS closure of alg: 3 courses, depth 3");
  check(
      oracle_ok &&
          impossible == std::vector<uintlen_t>({k_alg, k_colloq, k_capstone}),
      "impossible set == {alg, capstone, colloquium} (== reverse-dep oracle)");

  // (5) the whole catalog if an advisor waives one arc of the circular pair.
  const auto repaired_rows = make_prereq_rows(true);
  const auto repaired_unlock = make_basic_inv_forest<>(repaired_rows);
  const auto waves =
      calculate_acyclic_graph_topological_sort_waves<>(repaired_unlock);
  bool repaired_ok = waves.node_count() == 6;
  const auto cyclic_repaired = circular_mask(repaired_rows); // all clear now
  std::vector<int> memo2(k_course_count, -1);
  std::printf("(5) cycle-repaired catalog schedule (%zu semesters):\n",
              waves.node_count());
  for (uintlen_t s = 0; s < waves.node_count(); ++s) {
    std::printf("    semester %u:", unsigned(s + 1));
    for (uintlen_t v : waves.get_toes_of(s))
      std::printf(" %s", name(v));
    std::printf("\n");
    for (uintlen_t v : waves.get_toes_of(s))
      repaired_ok = repaired_ok &&
                    earliest_oracle(v, repaired_rows, cyclic_repaired, memo2) ==
                        int(s + 1);
  }
  check(repaired_ok, "repaired schedule rows == oracle semesters");

  std::printf("== %d checks, %d failures ==\n", checks, failures);
  return failures;
}

} // namespace curriculum_usage

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_usage_curriculum(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return curriculum_usage::run_curriculum_planner();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GRAPH_USERS_usage_curriculum_HPP_FILE_
