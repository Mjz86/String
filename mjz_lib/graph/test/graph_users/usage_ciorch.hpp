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
#ifndef MJZ_GRAPH_USERS_USAGE_CIORCH_HPP_
#define MJZ_GRAPH_USERS_USAGE_CIORCH_HPP_

// UX-test deliverable: a small CI-pipeline orchestrator written by a
// FIRST-TIME user of mjz::graph_ns. Builds the stage graph as CSR, proves it
// is a DAG via SCC, schedules it through the wave/toposort EVENTS face (the
// live progress log), verifies waves / enter-exit discipline / dep ordering
// against pinned expectations, and prints serial vs critical-path makespan.
// Stages: checkout(2); lint(3,checkout); build(14,checkout); unittest(9,
// build+lint); package(4,build); integration(11,package+unittest);
// deploy(3,package); announce(2,deploy). Wall times in seconds.

#include "../../scc.hpp"      // CSR + strongly-connected components
#include "../../toposort.hpp" // wave (layered Kahn) topological sorts + events

namespace ciorch {

using mjz::uintlen_t;
namespace g = mjz::graph_ns;

enum stage_e : std::size_t {
  s_checkout,
  s_lint,
  s_build,
  s_unittest,
  s_package,
  s_integration,
  s_deploy,
  s_announce,
  k_stage_count
};

struct stage_info_t {
  const char *name;
  int seconds;
  std::vector<std::size_t> deps; // stage ids this stage waits on
};

inline const stage_info_t k_stages[k_stage_count] = {
    {"checkout", 2, {}},         {"lint", 3, {s_checkout}},
    {"build", 14, {s_checkout}}, {"unittest", 9, {s_build, s_lint}},
    {"package", 4, {s_build}},   {"integration", 11, {s_package, s_unittest}},
    {"deploy", 3, {s_package}},  {"announce", 2, {s_deploy}},
};

// The entry point of this usage demo. Returns 0 iff every check passed.
inline int run_ci_orchestration() {
  bool ok = true;
  auto check = [&ok](bool cond, const char *what) noexcept {
    std::printf("  * %-52s : %s\n", what, cond ? "OK" : "FAIL");
    ok = ok && cond;
    return cond;
  };

  // ---- 1. build the stage graph: CSR rows are "dep -> its dependents" ----
  std::vector<std::vector<uintlen_t>> successors(k_stage_count);
  for (std::size_t s = 0; s < k_stage_count; ++s)
    for (std::size_t d : k_stages[s].deps)
      successors[d].push_back(uintlen_t(s));
  const auto graph = g::make_basic_forest(successors);
  std::printf("[graph] make_basic_forest: %zu stages, %llu dep edges\n",
              std::size_t(graph.node_count()),
              (unsigned long long)graph.edge_count());

  // CSR sanity: the library's own invariant/graph predicates.
  check(graph.is_graph() && graph.is_canon_graph(),
        "CSR invariant + canon graph (is_graph/is_canon_graph)");

  // Edge set is exactly the declared deps (what the scheduler will consume).
  std::vector<std::pair<uintlen_t, uintlen_t>> got, want;
  for (auto e : graph.joined_edge_range())
    got.emplace_back(e.from, e.to);
  for (std::size_t s = 0; s < k_stage_count; ++s)
    for (std::size_t d : k_stages[s].deps)
      want.emplace_back(uintlen_t(d), uintlen_t(s));
  std::ranges::sort(got);
  std::ranges::sort(want);
  check(got == want, "CSR edge set == 9 declared dependencies");

  // ---- 2. prove the pipeline is acyclic (SCC + condensation family) ----
  auto [sccs, node_to_scc] =
      g::calculate_strongly_connected_components_with_index(graph);
  bool all_single =
      std::ranges::empty(sccs.cyclic_range()); // rows of size >= 2
  std::vector<uintlen_t> scc_copy = node_to_scc;
  std::ranges::sort(scc_copy);
  bool distinct = sccs.node_count() == k_stage_count &&
                  std::ranges::adjacent_find(scc_copy) == scc_copy.end();
  check(all_single && distinct,
        "SCC check: 8 singleton components => DAG (no cycles)");

  // ---- 3. schedule: wave toposort EVENTS face = the live progress log ----
  std::printf("\n--- scheduling run (layered-Kahn events face) ---\n");
  std::vector<int> entry_count(k_stage_count, 0), exit_count(k_stage_count, 0);
  std::vector<int> start_pos(k_stage_count, -1), wave_of(k_stage_count, 0);
  std::vector<std::vector<uintlen_t>> waves; // wave -> member stage ids
  uintlen_t cur_wave = 0;
  int seq = 0;
  auto on_wave_entry = [&](uintlen_t w,
                           std::span<const uintlen_t> sp) noexcept -> bool {
    cur_wave = w;
    waves.emplace_back(sp.begin(), sp.end());
    std::printf("wave %llu | %zu stage(s): ", (unsigned long long)w, sp.size());
    for (uintlen_t n : sp)
      std::printf("%s ", k_stages[n].name);
    std::printf("\n");
    return false; // false = keep scheduling (early-exit protocol)
  };
  auto on_node_entry = [&](uintlen_t n) noexcept -> bool {
    entry_count[n]++;
    wave_of[n] = int(cur_wave);
    start_pos[n] = seq++; // order in which stages got started
    std::printf("  [w%llu] stage '%-11s' started  (%2ds)\n",
                (unsigned long long)cur_wave, k_stages[n].name,
                k_stages[n].seconds);
    return false;
  };
  auto on_node_exit = [&](uintlen_t n, bool) noexcept -> bool {
    exit_count[n]++;
    std::printf("  [w%llu] stage '%-11s' finished\n",
                (unsigned long long)cur_wave, k_stages[n].name);
    return false;
  };
  auto on_wave_exit = [](uintlen_t, std::span<const uintlen_t>,
                         bool) noexcept -> bool { return false; };
  auto dummy = [](auto &&...) noexcept -> bool { return false; };

  auto [order, wave_count] = g::calculate_acyclic_graph_topological_sort_events(
      graph, /*edge_found*/ dummy, /*node_found*/ dummy, on_node_entry,
      on_node_exit, /*edge_remove*/ dummy, on_wave_entry, on_wave_exit);
  std::printf("(run complete: %zu stages scheduled in %llu waves)\n\n",
              order.size(), (unsigned long long)wave_count);

  // Plain "waves" face: a forest whose rows ARE the waves (nodes_index = wave
  // begins, edges = wave-ordered stage ids -- decoded by reading the body).
  const auto plan = g::calculate_acyclic_graph_topological_sort_waves(graph);
  bool plan_ok = plan.node_count() == waves.size();
  for (std::size_t w = 0; plan_ok && w < waves.size(); ++w) {
    std::vector<uintlen_t> a = waves[w], bid;
    auto b = plan.get_toes_of(uintlen_t(w)); // row w = wave w's members
    bid.assign(b.begin(), b.end());
    std::ranges::sort(a);
    std::ranges::sort(bid);
    plan_ok = a == bid;
  }
  check(plan_ok, "waves face agrees with the events run (cross-check)");

  // ---- 4. self-checked facts ----
  std::printf("--- verification ---\n");
  check(order.size() == k_stage_count && wave_count == 5,
        "8 stages scheduled, wave count pinned at 5");
  check(std::ranges::all_of(entry_count, [](int c) { return c == 1; }),
        "every stage enters exactly once");
  check(std::ranges::all_of(exit_count, [](int c) { return c == 1; }),
        "every stage exits exactly once");
  bool dep_order_ok = true;
  for (auto e : graph.joined_edge_range())
    dep_order_ok = dep_order_ok && start_pos[e.from] >= 0 &&
                   start_pos[e.from] < start_pos[e.to];
  check(dep_order_ok, "every dep precedes its dependent (start order)");

  // Pinned wave structure (compared as sorted name sets).
  const std::vector<std::vector<std::string>> expected = {
      {"checkout"},
      {"build", "lint"},
      {"package", "unittest"},
      {"deploy", "integration"},
      {"announce"}};
  bool waves_ok = waves.size() == expected.size();
  for (std::size_t w = 0; waves_ok && w < waves.size(); ++w) {
    std::vector<std::string> a;
    for (uintlen_t n : waves[w])
      a.push_back(k_stages[n].name);
    auto b = expected[w];
    std::ranges::sort(a);
    std::ranges::sort(b);
    waves_ok = a == b;
  }
  check(waves_ok, "waves == pinned expectation "
                  "{checkout}{lint,build}{package,unittest}{deploy,integration}"
                  "{announce}");

  // ---- 5. timings: serial vs unlimited-parallelism (critical path) ----
  int serial = 0;
  for (const auto &st : k_stages)
    serial += st.seconds;
  std::vector<int> finish(k_stage_count);
  for (std::size_t s = 0; s < k_stage_count; ++s)
    finish[s] = k_stages[s].seconds;
  for (uintlen_t n : order) // order is topological: longest-path DP rides it
    for (uintlen_t to : graph.get_toes_of(n))
      finish[to] = std::max(finish[to], finish[n] + k_stages[to].seconds);
  const int makespan = *std::ranges::max_element(finish);
  int lockstep = 0; // whole-wave barrier variant, for comparison
  for (std::size_t w = 0; w < waves.size(); ++w) {
    int m = 0;
    for (uintlen_t n : waves[w])
      m = std::max(m, k_stages[n].seconds);
    lockstep += m;
  }
  check(serial == 48, "serial time pinned at 48s");
  check(makespan == 36, "parallel makespan (critical path) pinned at 36s");
  std::printf("\n--- timings ---\n");
  std::printf("  serial (sum of stage times)         : %ds\n", serial);
  std::printf("  parallel makespan (critical path)   : %ds  (speedup %.2fx)\n",
              makespan, double(serial) / makespan);
  std::printf("  lockstep-wave makespan (for info)   : %ds\n", lockstep);

  // ---- 6. human-readable report ----
  std::printf("\n--- per-stage report ---\n");
  std::printf("  %-12s %4s %5s  %s\n", "stage", "wave", "secs", "deps");
  for (std::size_t s = 0; s < k_stage_count; ++s) {
    std::printf("  %-12s %4d %5d  ", k_stages[s].name, wave_of[s],
                k_stages[s].seconds);
    if (k_stages[s].deps.empty()) {
      std::printf("-");
    } else
      for (std::size_t d : k_stages[s].deps)
        std::printf("%s ", k_stages[d].name);
    std::printf("\n");
  }
  std::printf("\n%s\n", ok ? "ALL CHECKS PASSED" : "SOME CHECKS FAILED");
  return ok ? 0 : 1;
}

} // namespace ciorch

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_usage_ciorch(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return ciorch::run_ci_orchestration();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GRAPH_USERS_USAGE_CIORCH_HPP_
