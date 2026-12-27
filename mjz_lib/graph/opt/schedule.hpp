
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

#ifndef MJZ_SRC_OPT_schedule_FILE_
#define MJZ_SRC_OPT_schedule_FILE_
#include "../../uintN.hpp"
#include "../csr.hpp"
#include "../scc.hpp"
#include "constraints.hpp"
MJZ_EXPORT
//
namespace mjz::graph_ns::opt_ns {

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
template <version_t version_v = version_t{},
          class R = std::span<const uintlen_t>>
MJZ_CX_FN tuple_t<std::vector<uintlen_t>, std::vector<uintlen_t>, uintlen_t>
    calculate_critical_path_list_schedule(
        const basic_forest_t<version_v, R> &deps_of_node_, auto &&latency_of,
        uintlen_t resource_class_count, auto &&resource_use_of,
        auto &&resource_capacity_of, auto &&on_schedule,
        auto &&on_unschedulable) noexcept
  requires requires(uintlen_t node_index, uintlen_t resource_index) {
    { latency_of(+node_index) } noexcept -> std::convertible_to<uintlen_t>;
    {
      resource_use_of(+node_index, +resource_index)
    } noexcept -> std::convertible_to<uintlen_t>;
    {
      resource_capacity_of(+resource_index)
    } noexcept -> std::convertible_to<uintlen_t>;
    { on_schedule(+node_index, uintlen_t{}) } noexcept -> std::same_as<void>;
    { on_unschedulable(+node_index) } noexcept -> std::same_as<void>;
  }
{
  const uintlen_t node_count = deps_of_node_.node_count();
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
   maximum over every cycle : RecMII = ceil ( max ratio ) , and the ceil is
   monotone so it commutes with the max . no cycle ( or only zero cycles )
   answers 0 .
   THE ALGORITHM : Karp ' s walk endpoint dp inside a Dinkelbach iteration
   . the layer table holds , per ( k , node ) , the ( latency sum ,
   distance sum ) pair of the value maximal walk of exactly k edges
   starting at the node , where the value of a pair is q * a - p * b at the
   current ratio lam = p / q ( the comparisons ride the house unsigned 128
   type : both sides move the negatives across , every product stays
   non negative ) . Karp ' s max mean identity gives the sign question for
   free — some cycle carries a positive value iff some node 's n layer
   strictly dominates every shorter layer — and the domination proof goes
   further : that node 's n edge walk must contain a cycle with a positive
   value , found by the splice extraction ( cut the non positive cycles
   out of the walk , the first positive remainder wins ) . the extracted
   cycle 's ratio becomes the next lam : a real cycle ' s ratio , so the
   sequence rises strictly and never overshoots the maximum . the
   iteration lands exactly when no positive cycle remains , at which point
   lam IS the maximum ratio and the answer is its ceil . a cycle with a
   zero distance sum and a positive latency sum is the unbounded case and
   answers the latency cap ( max latency * node count , the value the old
   binary search converged to for them ) . every pass is O ( V * E ) exact
   — no queue heuristics , no relaxation count guards — and the pass
   count is the number of distinct ratios the iteration climbs , two or
   three on real dependence graphs . the layer table is O ( V ^ 2 ) cells
   , the price of the walk dp ( the loops of a dependence graph are small
   , the core restriction keeps the table at the cyclic part ) .          */
template <version_t version_v = version_t{},
          class R = std::span<const uintlen_t>>
MJZ_CX_FN uintlen_t calculate_recurrence_mii(
    const basic_forest_t<version_v, R> &deps_of_node_, auto &&latency_of_edge,
    auto &&distance_of_edge) noexcept
  requires requires(uintlen_t edge_index) {
    { latency_of_edge(+edge_index) } noexcept -> std::convertible_to<uintlen_t>;
    {
      distance_of_edge(+edge_index)
    } noexcept -> std::convertible_to<uintlen_t>;
  }
{
  const uintlen_t node_count = deps_of_node_.node_count();
  if (!node_count)
    return 0;
  uintlen_t max_latency{};
  const auto deps = deps_of_node_.range();
  for (uintlen_t node = 0; node < node_count; node++)
    for (uintlen_t edge : deps_of_node_.index_range()[node])
      max_latency = std::max(max_latency, uintlen_t(latency_of_edge(+edge)));
  // the unbounded answer : the zero distance positive latency sentinel ,
  // the value the old binary search converged to for them .
  const uintlen_t unbounded_answer = max_latency * node_count;

  // the cyclic core : every closed walk lives inside the nontrivial sccs
  // ( plus the self loops ) , so the whole ratio search runs there — a
  // dag answers 0 without one dp cell , and a mostly dag graph probes a
  // k - node system instead of an n - node one .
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
  // the renumbered core sub graph as one flat arena ( row offsets plus
  // the per edge ( target , latency , distance ) — the bump allocator
  // discipline ; the old nested vector per row is gone ) . the weight
  // callbacks fire once per core edge , at the arena fill .
  std::vector<uintlen_t> new_of_old(node_count, uintlen_t(-1));
  uintlen_t core_size{};
  for (uintlen_t node = 0; node < node_count; node++)
    if (is_core[node])
      new_of_old[node] = core_size++;
  if (!core_size)
    return 0;
  std::vector<uintlen_t> core_row(core_size + 1, 0);
  {
    for (uintlen_t node = 0; node < node_count; node++) {
      if (!is_core[node])
        continue;
      for (uintlen_t target : deps[node])
        if (target < node_count && is_core[target])
          core_row[new_of_old[node] + 1]++;
    }
    for (uintlen_t core = 0; core < core_size; core++)
      core_row[core + 1] += core_row[core];
  }
  const uintlen_t core_edge_count = core_row[core_size];
  std::vector<uintlen_t> core_target(core_edge_count, 0);
  std::vector<int64_t> core_latency(core_edge_count, 0);
  std::vector<int64_t> core_distance(core_edge_count, 0);
  {
    std::vector<uintlen_t> cursor(core_row.begin(),
                                  core_row.begin() + intlen_t(core_size));
    const auto edge_rows = deps_of_node_.index_range();
    for (uintlen_t node = 0; node < node_count; node++) {
      if (!is_core[node])
        continue;
      uintlen_t i{};
      for (uintlen_t target : deps[node]) {
        const uintlen_t edge = edge_rows[node][i++];
        if (target >= node_count || !is_core[target])
          continue;
        const uintlen_t slot = cursor[new_of_old[node]]++;
        core_target[slot] = new_of_old[target];
        core_latency[slot] = int64_t(latency_of_edge(+edge));
        core_distance[slot] = int64_t(distance_of_edge(+edge));
      }
    }
  }

  // the Karp / Dinkelbach engine : lam = p / q rises through real cycle
  // ratios to the exact maximum , one O ( V * E ) dp pass per step .
  const uintlen_t n = core_size;
  std::vector<int64_t> walk_latency((n + 1) * n, -1);
  std::vector<int64_t> walk_distance((n + 1) * n, 0);
  std::vector<uintlen_t> walk_edge((n + 1) * n, uintlen_t(-1));
  std::vector<uintlen_t> stamp(n, 0);
  std::vector<uintlen_t> pos(n, 0);
  std::vector<uintlen_t> walk_nodes{};
  std::vector<uintlen_t> walk_edges{};
  uintlen_t scan_counter{};
  int64_t p = 0;
  int64_t q = 1;
  for (;;) {

    using mjz_uint128_t_ = uintN_t<version_v, 128>;
    // the value of a ( latency sum , distance sum ) pair at lam = p / q :
    // q * a - p * b . every comparison moves the negatives across , so
    // both sides are non negative 128 bit sums ( the products stay below
    // 2 ^ 128 for every input the old int64 engine already survived ) .
    auto value_greater = [&](int64_t a1, int64_t b1, int64_t a2,
                             int64_t b2) noexcept {
      return (static_cast<mjz_uint128_t_>(q) * static_cast<mjz_uint128_t_>(a1) +
              static_cast<mjz_uint128_t_>(p) *
                  static_cast<mjz_uint128_t_>(b2)) >
             (static_cast<mjz_uint128_t_>(q) * static_cast<mjz_uint128_t_>(a2) +
              static_cast<mjz_uint128_t_>(p) * static_cast<mjz_uint128_t_>(b1));
    };
    auto value_positive = [&](int64_t a, int64_t b) noexcept {
      return static_cast<mjz_uint128_t_>(q) * static_cast<mjz_uint128_t_>(a) >
             static_cast<mjz_uint128_t_>(p) * static_cast<mjz_uint128_t_>(b);
    };
    // the layer table : walk_* [ k * n + node ] is the value maximal walk
    // of exactly k edges starting at the node ( its latency / distance
    // sums and its first edge ) . every core node has a core out edge (
    // an scc member 's cycle edge or the self loop ) and the latencies
    // are unsigned , so every cell is reachable from the empty layer 0
    // and stays set : no " no such walk " case exists in the core .
    for (uintlen_t node = 0; node < n; node++) {
      walk_latency[node] = 0;
      walk_distance[node] = 0;
      walk_edge[node] = uintlen_t(-1);
    }
    for (uintlen_t k = 1; k <= n; k++) {
      for (uintlen_t v = 0; v < n; v++) {
        int64_t best_a = -1;
        int64_t best_b{};
        uintlen_t best_e = uintlen_t(-1);
        for (uintlen_t slot = core_row[v]; slot < core_row[v + 1]; slot++) {
          const uintlen_t u = core_target[slot];
          const int64_t prev_a = walk_latency[(k - 1) * n + u];
          const int64_t cand_a = prev_a + core_latency[slot];
          const int64_t cand_b =
              walk_distance[(k - 1) * n + u] + core_distance[slot];
          if (best_e == uintlen_t(-1) ||
              value_greater(cand_a, cand_b, best_a, best_b)) {
            best_a = cand_a;
            best_b = cand_b;
            best_e = slot;
          }
        }
        walk_latency[k * n + v] = best_a;
        walk_distance[k * n + v] = best_b;
        walk_edge[k * n + v] = best_e;
      }
    }
    // the sign question : some cycle carries a positive value iff some
    // node 's n layer strictly dominates every shorter layer ( Karp 's
    // max mean identity , both directions ) . every layer cell is set (
    // the core invariant above ) , so no existence guard is needed .
    uintlen_t root = uintlen_t(-1);
    for (uintlen_t v = 0; v < n && root == uintlen_t(-1); v++) {
      root = v;
      for (uintlen_t k = 0; k < n; k++) {
        if (!value_greater(walk_latency[n * n + v], walk_distance[n * n + v],
                           walk_latency[k * n + v], walk_distance[k * n + v])) {
          root = uintlen_t(-1);
          break;
        }
      }
    }
    if (root == uintlen_t(-1))
      break; // no positive cycle : lam IS the maximum ratio .
    // the cycle extraction : the root 's n edge walk , reconstructed off
    // the layer table 's first edges , carries n + 1 node occurrences
    // over at most n distinct nodes , so some node repeats — the segment
    // between its two occurrences is a cycle of the walk , and it is
    // positive : were it not , cutting it out would leave a shorter (
    // n - len < n edges ) walk from the root carrying at least the n
    // layer 's own value , against the root 's strict domination of
    // every shorter layer . the first repeated node wins outright —
    // no splice pass can ever be needed ( the rescan loop the sketch
    // carried never fired once in 10 000 fuzz iterations , and the
    // argument above says why : it cannot ) .
    walk_nodes.assign(1, root);
    walk_edges.clear();
    for (uintlen_t k = n; k; k--) {
      const uintlen_t e = walk_edge[k * n + walk_nodes.back()];
      walk_edges.push_back(e);
      walk_nodes.push_back(core_target[e]);
    }
    int64_t cyc_a = 0;
    int64_t cyc_b = 0;
    {
      // the first repeated node : the segment between its two occurrences
      // is the cycle . one scan , one fresh stamp id per extraction .
      const uintlen_t scan = ++scan_counter;
      uintlen_t prior{};
      uintlen_t repeat_at = walk_nodes.size();
      for (uintlen_t t = 0; t < walk_nodes.size(); t++) {
        const uintlen_t node = walk_nodes[t];
        if (stamp[node] == scan) {
          prior = pos[node];
          repeat_at = t;
          break;
        }
        stamp[node] = scan;
        pos[node] = t;
      }
      asserts(asserts.assume_rn, repeat_at < walk_nodes.size());
      for (uintlen_t t = prior; t < repeat_at; t++) {
        cyc_a += core_latency[walk_edges[t]];
        cyc_b += core_distance[walk_edges[t]];
      }
      asserts(asserts.assume_rn, value_positive(cyc_a, cyc_b));
    }
    if (!cyc_b)
      return unbounded_answer; // the zero distance sentinel .
    p = cyc_a;
    q = cyc_b;
    {
      // the fraction stays reduced : the climb touches each ratio once .
      uint64_t a = uint64_t(p);
      uint64_t b = uint64_t(q);
      while (b) {
        const uint64_t t = a % b;
        a = b;
        b = t;
      }
      q = int64_t(uint64_t(q) / a);
      p = int64_t(uint64_t(p) / a);
    }
  }
  // lam = p / q is the exact maximum cycle ratio : the answer is its
  // ceil ( the monotone commute ) .
  return uintlen_t((uint64_t(p) + uint64_t(q) - 1) / uint64_t(q));
}
}; // namespace mjz::graph_ns::opt_ns
#endif // MJZ_SRC_OPT_schedule_FILE_
