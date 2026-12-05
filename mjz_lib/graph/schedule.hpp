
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

#ifndef MJZ_SRC_GRAPH_schedule_FILE_
#define MJZ_SRC_GRAPH_schedule_FILE_
#include "constraints.hpp"
#include "csr.hpp"
#include "scc.hpp"

MJZ_EXPORT
//
namespace mjz::graph_ns {

/* ===== the critical path list schedule ==================================
   THE MODEL : the client owns the nodes , the dependence digraph ( row n =
   the nodes n waits for ) , the latency of every node and the resource
   classes . every node holds latency_of ( node ) cycles and occupies
   resource_use_of ( node , resource ) units of class resource for its whole
   duration ; class resource has capacity_of ( resource ) units . nodes on a
   dependence cycle ( a nontrivial scc or a self edge ) are unschedulable and
   leave through on_unschedulable , in ascending order .
   THE SCHEDULE : the ready nodes ( every schedulable dep done ) enter a
   priority list keyed by the critical path length below the node ( the
   longest latency path to a leaf , ties by node id ) ; the head of the list
   starts at the earliest cycle where every dep finished and every resource
   class can serve it ( the k - th smallest unit free time with k = the use
   count ) . on_schedule ( node , start_cycle ) fires in schedule order .
   returns ( the node order , the start cycle per node , the makespan ) .   */
template <version_t version_v, class R = std::span<const uintlen_t>>
MJZ_CX_FN tuple_t<std::vector<uintlen_t>, std::vector<uintlen_t>, uintlen_t>
calculate_critical_path_list_schedule(
    uintlen_t node_count, const basic_forest_t<version_v, R> &deps_of_node_,
    auto &&latency_of, uintlen_t resource_class_count, auto &&resource_use_of,
    auto &&resource_capacity_of, auto &&on_schedule,
    auto &&on_unschedulable) noexcept requires
    requires(uintlen_t node_index, uintlen_t resource_index) {
  { latency_of(+node_index) }
  noexcept->std::convertible_to<uintlen_t>;
  { resource_use_of(+node_index, +resource_index) }
  noexcept->std::convertible_to<uintlen_t>;
  { resource_capacity_of(+resource_index) }
  noexcept->std::convertible_to<uintlen_t>;
  { on_schedule(+node_index, uintlen_t{}) }
  noexcept->std::same_as<void>;
  { on_unschedulable(+node_index) }
  noexcept->std::same_as<void>;
}
{
  tuple_t<std::vector<uintlen_t>, std::vector<uintlen_t>, uintlen_t> ret_{};
  auto &[order, start_of, makespan] = ret_;
  order.reserve(node_count);
  start_of.assign(node_count, uintlen_t(-1));
  if (!node_count)
    return ret_;
  const auto deps = deps_of_node_.range();
  const auto users_of_node = deps_of_node_.make_inv(node_count);

  // the scc filter : a node inside a nontrivial component , or waiting for
  // itself , can never become ready . the lib ' s scc rows are the
  // components ( the member sets ) .
  auto scc_forest =
      calculate_strongly_connected_components<version_v>(deps_of_node_);
  const uintlen_t scc_count = scc_forest.node_count();
  std::vector<uintlen_t> schedulable(node_count, 1);
  {
    const auto components = scc_forest.range();
    for (uintlen_t component = 0; component < scc_count; component++) {
      const bool nontrivial = std::ranges::size(components[component]) > 1;
      for (uintlen_t member : components[component])
        schedulable[member] = nontrivial ? 0 : schedulable[member];
    }
    for (uintlen_t node = 0; node < node_count; node++)
      for (uintlen_t dep : deps[node])
        if (dep == node)
          schedulable[node] = 0;
    for (uintlen_t node = 0; node < node_count; node++)
      if (!schedulable[node])
        on_unschedulable(+node);
  }

  // the critical path priorities : the longest latency path from the node
  // down to a leaf , by kahn order over the user edges ( the leaves first ) .
  std::vector<uintlen_t> pending_users(node_count, 0);
  for (uintlen_t node = 0; node < node_count; node++) {
    if (!schedulable[node])
      continue;
    for (uintlen_t user : users_of_node.range()[node])
      if (schedulable[user])
        pending_users[node]++;
  }
  std::vector<uintlen_t> priority(node_count, 0);
  std::vector<uintlen_t> kahn{};
  kahn.reserve(node_count);
  for (uintlen_t node = 0; node < node_count; node++)
    if (schedulable[node] && !pending_users[node])
      kahn.push_back(node);
  for (uintlen_t head = 0; head < kahn.size(); head++) {
    const uintlen_t node = kahn[head];
    uintlen_t below{};
    for (uintlen_t user : users_of_node.range()[node])
      if (schedulable[user])
        below = std::max(below, priority[user]);
    priority[node] = below + uintlen_t(latency_of(+node));
    for (uintlen_t dep : deps[node]) {
      if (!schedulable[dep])
        continue;
      if (!--pending_users[dep])
        kahn.push_back(dep);
    }
  }

  // the ready list as a binary max heap keyed ( priority descending ,
  // node id ascending ) — the exact pick order of the old linear scan
  // ( the scan was quadratic : O ( ready ) per pop plus an O ( ready )
  // erase ) . unique ( priority , node ) keys make the pop sequence
  // identical to the sorted order .
  std::vector<uintlen_t> ready_heap{};
  auto ready_better = [&](uintlen_t a, uintlen_t b) noexcept {
    return priority[a] > priority[b] || (priority[a] == priority[b] && a < b);
  };
  auto heap_up = [&](uintlen_t i) noexcept {
    while (i) {
      const uintlen_t parent = (i - 1) / 2;
      if (!ready_better(ready_heap[i], ready_heap[parent]))
        break;
      std::swap(ready_heap[i], ready_heap[parent]);
      i = parent;
    }
  };
  auto heap_down = [&](uintlen_t i) noexcept {
    for (;;) {
      const uintlen_t left = i * 2 + 1;
      const uintlen_t right = left + 1;
      uintlen_t best = i;
      if (left < ready_heap.size() &&
          ready_better(ready_heap[left], ready_heap[best]))
        best = left;
      if (right < ready_heap.size() &&
          ready_better(ready_heap[right], ready_heap[best]))
        best = right;
      if (best == i)
        break;
      std::swap(ready_heap[i], ready_heap[best]);
      i = best;
    }
  };
  auto ready_push = [&](uintlen_t node) noexcept {
    ready_heap.push_back(node);
    heap_up(uintlen_t(ready_heap.size() - 1));
  };
  auto ready_pop = [&]() noexcept {
    const uintlen_t node = ready_heap[0];
    ready_heap[0] = ready_heap.back();
    ready_heap.pop_back();
    if (!ready_heap.empty())
      heap_down(0);
    return node;
  };

  // the resource pool : the free time of every unit of every class , one
  // flat arena plus one offset per class ( the bump allocator discipline
  // of the scc / dominator kernels — the old nested vector per class paid
  // one allocation per class ) .
  std::vector<uintlen_t> unit_row(resource_class_count + 1, 0);
  for (uintlen_t resource = 0; resource < resource_class_count; resource++)
    unit_row[resource + 1] =
        unit_row[resource] + uintlen_t(resource_capacity_of(+resource));
  std::vector<uintlen_t> unit_free(unit_row[resource_class_count], 0);
  auto units_of = [&](uintlen_t resource) noexcept {
    return std::span(unit_free).subspan(
        unit_row[resource], unit_row[resource + 1] - unit_row[resource]);
  };

  std::vector<uintlen_t> remaining(node_count, 0);
  for (uintlen_t node = 0; node < node_count; node++)
    if (schedulable[node])
      for (uintlen_t dep : deps[node])
        if (schedulable[dep])
          remaining[node]++;

  for (uintlen_t node = 0; node < node_count; node++)
    if (schedulable[node] && !remaining[node])
      ready_push(node);

  // the k - th smallest probe scratch ( nth_element replaces the old
  // full copy + sort : the picked value is identical , the cost linear ) .
  std::vector<uintlen_t> free_times{};

  while (!ready_heap.empty()) {
    const uintlen_t node = ready_pop();

    uintlen_t start{};
    for (uintlen_t dep : deps[node])
      if (schedulable[dep] && start_of[dep] != uintlen_t(-1))
        start = std::max(start, start_of[dep] + uintlen_t(latency_of(+dep)));
    // the k - th smallest free time over every class the node uses ( k =
    // the use count ; k == capacity asks for the largest , the general
    // select handles it ) .
    for (uintlen_t resource = 0; resource < resource_class_count; resource++) {
      const uintlen_t use = uintlen_t(resource_use_of(+node, +resource));
      if (!use)
        continue;
      asserts(asserts.assume_rn, use <= units_of(resource).size());
      free_times.assign(units_of(resource).begin(), units_of(resource).end());
      std::ranges::nth_element(free_times,
                               free_times.begin() + intlen_t(use - 1));
      start = std::max(start, free_times[use - 1]);
    }
    for (uintlen_t resource = 0; resource < resource_class_count; resource++) {
      const uintlen_t use = uintlen_t(resource_use_of(+node, +resource));
      if (!use)
        continue;
      uintlen_t taken{};
      for (uintlen_t &free : units_of(resource)) {
        if (taken == use)
          break;
        if (free <= start) {
          free = start + uintlen_t(latency_of(+node));
          taken++;
        }
      }
      asserts(asserts.assume_rn, taken == use);
    }
    start_of[node] = start;
    order.push_back(node);
    on_schedule(+node, +start);
    makespan = std::max(makespan, start + uintlen_t(latency_of(+node)));
    for (uintlen_t user : users_of_node.range()[node]) {
      if (!schedulable[user])
        continue;
      if (!--remaining[user])
        ready_push(user);
    }
  }
  return ret_;
}

/* ===== the recurrence minimum initiation interval ========================
   THE MODEL : modulo scheduling ' s lower bound . every dependence cycle
   with the edge latencies ( latency_of_edge , the forest ' s edge ids ) and
   the edge distances ( distance_of_edge , iterations between producer and
   consumer ) bounds the initiation interval below by
   ceil ( latency_sum / distance_sum ) . the kernel returns the exact
   maximum over every cycle : an integer binary search on the candidate ii
   where " some cycle has latency_sum - ( ii - 1 ) * distance_sum >= 1 "
   becomes a negative cycle question over the negated weights , answered by
   the difference constraint solver . no cycle ( or only zero cycles )
   answers 0 .                                                          */
template <version_t version_v, class R = std::span<const uintlen_t>>
MJZ_CX_FN uintlen_t calculate_recurrence_mii(
    uintlen_t node_count, const basic_forest_t<version_v, R> &deps_of_node_,
    auto &&latency_of_edge, auto &&distance_of_edge) noexcept requires
    requires(uintlen_t edge_index) {
  { latency_of_edge(+edge_index) }
  noexcept->std::convertible_to<uintlen_t>;
  { distance_of_edge(+edge_index) }
  noexcept->std::convertible_to<uintlen_t>;
}
{
  if (!node_count)
    return 0;
  uintlen_t max_latency{};
  const auto deps = deps_of_node_.range();
  for (uintlen_t node = 0; node < node_count; node++)
    for (uintlen_t edge : deps_of_node_.index_range()[node])
      max_latency = std::max(max_latency, uintlen_t(latency_of_edge(+edge)));
  const uintlen_t upper_bound = max_latency * node_count + 1;

  // the cyclic core : every closed walk lives inside the nontrivial sccs
  // ( plus the self loops ) , so the whole binary search runs there — a
  // dag answers 0 without a single relaxation , and a mostly dag graph
  // probes a k - node system instead of an n - node one .
  auto scc_forest =
      calculate_strongly_connected_components<version_v>(deps_of_node_);
  std::vector<uintlen_t> core_count{}; // scc id -> member count
  {
    const auto components = scc_forest.range();
    core_count.assign(scc_forest.node_count(), 0);
    for (uintlen_t component = 0; component < scc_forest.node_count();
         component++)
      core_count[component] = uintlen_t(components[component].size());
  }
  std::vector<uintlen_t> is_core(node_count, 0);
  {
    // the trivial components carry a self loop check ( a self edge is a
    // one node cycle ) .
    const auto components = scc_forest.range();
    std::vector<uintlen_t> component_of(node_count, uintlen_t(-1));
    for (uintlen_t component = 0; component < scc_forest.node_count();
         component++)
      for (uintlen_t member : components[component])
        component_of[member] = component;
    for (uintlen_t node = 0; node < node_count; node++) {
      const uintlen_t component = component_of[node];
      if (component != uintlen_t(-1) && core_count[component] > 1) {
        is_core[node] = 1;
        continue;
      }
      for (uintlen_t dep : deps[node])
        if (dep == node) {
          is_core[node] = 1;
          break;
        }
    }
  }
  // the renumbered core sub graph ( rows keep the old edge ordinals so
  // the weight callbacks stay untouched ) .
  std::vector<uintlen_t> new_of_old(node_count, uintlen_t(-1));
  uintlen_t core_size{};
  for (uintlen_t node = 0; node < node_count; node++)
    if (is_core[node])
      new_of_old[node] = core_size++;
  if (!core_size)
    return 0;
  std::vector<std::vector<uintlen_t>> core_rows(core_size);
  std::vector<uintlen_t> old_edge_of{};
  {
    const auto edge_rows = deps_of_node_.index_range();
    for (uintlen_t node = 0; node < node_count; node++) {
      if (!is_core[node])
        continue;
      uintlen_t i{};
      for (uintlen_t target : deps[node]) {
        const uintlen_t edge = edge_rows[node][i++];
        if (is_core[target]) {
          core_rows[new_of_old[node]].push_back(new_of_old[target]);
          old_edge_of.push_back(edge);
        }
      }
    }
  }
  const auto core_forest = make_basic_forest<version_v>(core_rows);

  auto cycle_beyond = [&](uintlen_t ii) noexcept {
    // a cycle with latency_sum - ( ii - 1 ) * distance_sum >= 1 is a
    // negative cycle over w = ( ii - 1 ) * distance - latency , probed on
    // the cyclic core only ( every negative closed walk sits there ) .
    auto [bounds, witness] =
        calculate_difference_constraint_bounds<version_v, int64_t>(
            core_size, core_forest, [&](uintlen_t edge) noexcept {
              const uintlen_t old_edge = old_edge_of[edge];
              return int64_t(ii - 1) * int64_t(distance_of_edge(+old_edge)) -
                     int64_t(latency_of_edge(+old_edge));
            });
    std::ignore = bounds;
    return !witness.empty();
  };
  if (!cycle_beyond(1))
    return 0;
  uintlen_t low = 1;
  uintlen_t high = upper_bound;
  asserts(asserts.assume_rn, cycle_beyond(low));
  while (low + 1 < high) {
    const uintlen_t mid = low + (high - low) / 2;
    if (cycle_beyond(mid))
      low = mid;
    else
      high = mid;
  }
  return low;
}
};     // namespace mjz::graph_ns
#endif // MJZ_SRC_GRAPH_schedule_FILE_
