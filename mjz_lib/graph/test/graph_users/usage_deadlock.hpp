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
// usage_deadlock.hpp -- a runtime deadlock detector (a DB-engine lock monitor),
// written by a first-time user of mjz::graph_ns as a UX probe of the library.
// Scenario: 5 threads, 5 locks.
//   T0 holds L0 wants L1   T1 holds L1 wants L2   T2 holds L2 wants L0
//   T3 holds L3 wants L1   T4 holds L4 wants L3
// Wait-for edge: thread X -> thread Y (the holder of the lock X wants).
// Expected facts, all self-verified below: exactly one deadlock cycle
// {T0,T1,T2}; T3/T4 stalled but not deadlocked; victim = T0 (lowest id in
// cycle); after virtually killing T0 the graph drains (T2, T1, T3, T4).

#ifndef MJZ_GRAPH_USERS_usage_deadlock_FILE_
#define MJZ_GRAPH_USERS_usage_deadlock_FILE_

#include "../../csr.hpp"
#include "../../scc.hpp"
#include "../../search.hpp"
#include "../../toposort.hpp"

namespace mjz_usage_deadlock_ns {

using namespace mjz; // uintlen_t, version_t, pair_t
using namespace mjz::graph_ns;

inline int deadlock_monitor_run() {
  int failed = 0;
  auto check = [&failed](bool ok, const char *what) noexcept {
    std::printf("  [%s] %s\n", ok ? "PASS" : "FAIL", what);
    if (!ok)
      ++failed;
  };
  auto ull = [](uintlen_t v) noexcept -> unsigned long long {
    return static_cast<unsigned long long>(v);
  };

  // ---- 1. the lock table -> the wait-for graph -----------------------------
  const uintlen_t N = 5;
  const std::vector<uintlen_t> holder_of_lock = {0, 1, 2, 3, 4};
  const std::vector<uintlen_t> wanted_lock_of = {1, 2, 0, 1, 3};

  std::vector<std::vector<uintlen_t>> wait_for_rows(N);
  for (uintlen_t t = 0; t < N; ++t)
    wait_for_rows[t].push_back(holder_of_lock[wanted_lock_of[t]]);

  const auto wf = make_basic_forest(wait_for_rows); // CSR wait-for graph

  std::printf("=== runtime deadlock detector ===\n");
  std::printf("wait-for graph: %llu threads, %llu waits\n",
              ull(wf.node_count()), ull(wf.edge_count()));
  for (uintlen_t t = 0; t < N; ++t) {
    std::printf("  T%llu waits for:", ull(t));
    for (uintlen_t holder : wf.get_toes_of(t))
      std::printf(" T%llu", ull(holder));
    std::printf("\n");
  }
  check(wf.node_count() == 5 && wf.edge_count() == 5,
        "wait-for graph has 5 threads and 5 waits");

  // ---- 2. deadlocks = cyclic SCCs of the wait-for graph --------------------
  // A wait-for cycle is a nontrivial SCC (or a self-wait); the condensation
  // analysis answers that directly with its scc_has_cycle per-component bit.
  const auto scc = calculate_strongly_connected_components_analysis(wf);

  std::printf("deadlock scan: %llu strongly-connected components\n",
              ull(scc.sccs.node_count()));
  std::vector<uintlen_t> deadlocked; // union of cyclic components' members
  uintlen_t cyclic_components = 0;
  for (uintlen_t row = 0; row < scc.sccs.node_count(); ++row) {
    if (!scc.scc_has_cycle[row])
      continue;
    ++cyclic_components;
    std::printf("  DEADLOCK cycle #%llu:{", ull(cyclic_components));
    const char *sep = "";
    for (uintlen_t member : scc.sccs.get_toes_of(row)) {
      std::printf("%sT%llu", sep, ull(member));
      sep = ", ";
      deadlocked.push_back(member);
    }
    std::printf("}\n");
  }
  std::sort(deadlocked.begin(), deadlocked.end());
  check(cyclic_components == 1, "exactly ONE deadlock cycle exists");
  check(deadlocked == std::vector<uintlen_t>({0, 1, 2}),
        "deadlock members are T0, T1, T2");
  check(!scc.scc_has_cycle[scc.scc_indices_of_node[3]] &&
            !scc.scc_has_cycle[scc.scc_indices_of_node[4]] &&
            !wf.get_toes_of(3).empty() && !wf.get_toes_of(4).empty(),
        "T3 and T4 are waiting but NOT deadlocked");

  const uintlen_t victim =
      *std::min_element(deadlocked.begin(), deadlocked.end());
  std::printf("victim selection (lowest thread id in cycle): T%llu\n",
              ull(victim));
  check(victim == 0, "suggested victim is T0");

  // ---- 3. who is stalled behind the deadlock -------------------------------
  // "X is stalled behind the deadlock" = X reaches the cycle along wait-for
  // edges.  Exact set = BFS on the inverse graph, seeded with the cycle.
  // (reach.hpp is a heuristic yes/no/idk oracle; a lock monitor needs exact
  // answers, so it stays out of this program.)
  const auto inverse_wf = wf.make_inv();
  std::vector<uintlen_t> stall_level(N, 0), bfs_order(N, 0);
  dummy_lambda_t dummy{};
  const pair_t<uintlen_t, uintlen_t> bfs =
      calculate_breadth_first_levels_no_parent(
          stall_level, bfs_order, inverse_wf, deadlocked, dummy, dummy, dummy);

  // Exact hop depth: BFS on the inverse CONDENSATION, seeded with the one
  // cyclic component (single seed on a DAG => true distances).  Footgun:
  // seeding the node-level BFS with ALL cycle members does NOT give
  // distance-to-the-cycle -- the members reach each other, so the first
  // seed's drain assigns their levels.  Node BFS = membership, this = hops.
  const uintlen_t cycle_row = scc.scc_indices_of_node[deadlocked.front()];
  const uintlen_t comp_count = scc.sccs.node_count();
  std::vector<uintlen_t> comp_level(comp_count, 0), comp_order(comp_count, 0);
  const auto inv_dag_of_sccs = scc.dag_of_sccs.make_inv();
  calculate_breadth_first_levels_no_parent(
      comp_level, comp_order, inv_dag_of_sccs,
      std::vector<uintlen_t>{cycle_row}, dummy, dummy, dummy);

  std::printf(
      "stall analysis (BFS on inverse wait-for graph, seeded with cycle):\n");
  std::vector<uintlen_t> stalled;
  for (uintlen_t t = 0; t < N; ++t) {
    const uintlen_t comp = scc.scc_indices_of_node[t];
    if (scc.scc_has_cycle[comp]) {
      std::printf("  T%llu: DEADLOCKED\n", ull(t));
    } else if (stall_level[t] != 0) {
      stalled.push_back(t);
      const uintlen_t target = wf.get_toes_of(t).front();
      const bool target_in_cycle =
          scc.scc_has_cycle[scc.scc_indices_of_node[target]];
      std::printf("  T%llu: STALLED behind deadlock (%llu hop%s), waits on "
                  "T%llu (%s)\n",
                  ull(t), ull(comp_level[comp] - 1),
                  comp_level[comp] == 2 ? "" : "s", ull(target),
                  target_in_cycle ? "in the cycle" : "also stalled");
    } else if (!wf.get_toes_of(t).empty()) {
      std::printf("  T%llu: waiting (will get the lock, not stalled)\n",
                  ull(t));
    } else {
      std::printf("  T%llu: not blocked\n", ull(t));
    }
  }
  check(bfs.second == 5, "all 5 threads are in the deadlock's wait chain");
  check(stalled == std::vector<uintlen_t>({3, 4}),
        "exactly T3 and T4 are transitively stalled");
  check(wf.get_toes_of(3).front() == 1 &&
            scc.scc_has_cycle[scc.scc_indices_of_node[1]],
        "T3 stalls behind T1 (a cycle member)");
  check(wf.get_toes_of(4).front() == 3 &&
            comp_level[scc.scc_indices_of_node[3]] == 2 &&
            comp_level[scc.scc_indices_of_node[4]] == 3,
        "T4 stalls behind T3 (itself stalled), one hop farther out");

  // ---- 4. recovery: virtually kill the victim ------------------------------
  // The victim's waits disappear AND its held locks are released; waiting on
  // a dead thread forever would be no recovery (only dropping its waits would
  // leave the graph acyclic but never draining).
  std::vector<std::vector<uintlen_t>> after_rows(N);
  for (uintlen_t t = 0; t < N; ++t) {
    if (t == victim)
      continue; // killed
    for (uintlen_t holder : wf.get_toes_of(t))
      if (holder != victim) // victim's locks released
        after_rows[t].push_back(holder);
  }
  const auto after = make_basic_forest(after_rows);

  const auto after_scc =
      calculate_strongly_connected_components_analysis(after);
  uintlen_t cycles_left = 0;
  for (uintlen_t row = 0; row < after_scc.sccs.node_count(); ++row)
    cycles_left += after_scc.scc_has_cycle[row] ? 1u : 0u;
  check(cycles_left == 0, "after killing T0: no deadlock cycles remain");

  // Completion order: Kahn on the inverse post-kill graph -- a thread enters
  // the order the moment everything it waits on has finished.  uintlen_t(-1)
  // entries would mark nodes blocked by leftover cycles.
  const auto drained =
      calculate_acyclic_graph_topological_sort_components(after.make_inv());
  const std::vector<uintlen_t> &finish_order = drained.first;
  bool order_sane = finish_order.size() == N;
  std::vector<uintlen_t> pos(N, uintlen_t(-1));
  for (uintlen_t i = 0; order_sane && i < N; ++i) {
    if (finish_order[i] == uintlen_t(-1)) {
      order_sane = false; // cyclic leftover sentinel
      break;
    }
    pos[finish_order[i]] = i;
  }
  if (order_sane) {
    std::printf("after killing T%llu the graph drains, completion order:",
                ull(victim));
    for (uintlen_t t : finish_order)
      std::printf(" T%llu", ull(t));
    std::printf("\n");
  }
  check(order_sane, "post-recovery graph is fully orderable (no -1 leftovers)");
  check(order_sane && pos[2] < pos[1] && pos[1] < pos[3] && pos[3] < pos[4],
        "T1 and T3 (and T2, T4) all proceed: T2 < T1 < T3 < T4");

  if (failed)
    std::printf("=== %d CHECK(S) FAILED ===\n", failed);
  else
    std::printf("=== all checks passed ===\n");
  return failed ? 1 : 0;
}

} // namespace mjz_usage_deadlock_ns

#endif // MJZ_GRAPH_USERS_usage_deadlock_FILE_
