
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

#ifndef MJZ_SRC_OPT_constraints_FILE_
#define MJZ_SRC_OPT_constraints_FILE_
#include "../csr.hpp"
#include "../scc.hpp"
#include "use_lists.hpp"

MJZ_EXPORT
//
namespace mjz::graph_ns::opt_ns {

// the difference constraint model : every edge j -> i with the ( signed )
// weight w carries the constraint x[ i ] <= x[ j ] + w . the whole system is
// solved against an implicit virtual root x_root = 0 that carries
// x[ i ] <= x_root + 0 for every i , so every bound lands at or below 0 and
// the returned vector is the GREATEST solution of the system ( the one the
// longest paths from the root produce ) .
// a system with a negative cycle is infeasible : the greatest solution does
// not exist and the returned witness is the cycle ' s node walk ( the sum of
// its edge weights is negative ) .
template <version_t version_v = version_t{}, class dist_t>
MJZ_CX_FN dist_t constraint_inf() noexcept {
  static_assert(std::signed_integral<dist_t>);
  return dist_t(std::numeric_limits<dist_t>::max() / 4);
}

/* ===== the difference constraint solver ================================
   the two phase per scc form : the condensation is walked in topological
   order ( the lib ' s scc kernel emits its component rows in reverse
   topological order , so the descending row walk is topological ) , the
   inter component dag edges relax EXACTLY ONCE — every edge fires in the
   drain of its source component , when the source distances are already
   final — and the queue based Bellman Ford ( SPFA ) runs confined to each
   nontrivial component with already final seeds . the re relaxation work
   is bounded to the cyclic core unconditionally : a dag never touches the
   queue at all and a mostly dag graph probes only its cyclic components .
   the cycle guard is the classic relaxation count : a member relaxed more
   than its component ' s size times sits on , or under , a negative cycle
   of the component . the witness is extracted from the parent forest by
   walking parent links into the cycle and then once around — the walk is
   confined to the live component ( the completed components ' parent
   links are frozen and only a live chain carries the negativity argument
   ) , so the returned nodes form a real closed walk of the input graph
   whose weight sums below 0 .
   the client owns the weight type ( a signed integral ) and answers
   weight_of_edge ( edge_index ) for every edge of the forest .
   THE EXPLICIT-ARG TRAP ( the metrotimes user 's only compile failure ) :
   dist_t appears ONLY in the return type and the requires-clause -- it
   can never be DEDUCED -- and the FIRST template seat is version_t , so
   the explicit call spells `<version_t{}, int64_t>` :
     calculate_difference_constraint_bounds<version_t{}, int64_t>(g, w);
   a bare `<int64_t>` dies with " expected a constant of type
   'mjz::version_t', got 'int64_t' " -- found only in the lib 's own
   fuzz round , nowhere user-facing , until this note . */
template <version_t version_v = version_t{}, class dist_t,
          class R = std::span<const uintlen_t>>
MJZ_CX_FN pair_t<std::vector<dist_t>, std::vector<uintlen_t>>
    calculate_difference_constraint_bounds(
        const basic_forest_t<version_v, R> &edge_of_node_,
        auto &&weight_of_edge) noexcept
  requires requires(uintlen_t edge_index) {
    { weight_of_edge(+edge_index) } noexcept -> std::convertible_to<dist_t>;
    requires std::signed_integral<dist_t>;
  }
{
  pair_t<std::vector<dist_t>, std::vector<uintlen_t>> ret_{};
  auto &[bounds, witness] = ret_;
  const dist_t inf = constraint_inf<version_v, dist_t>();
  // the variable set IS the node set of the constraint forest ( x [ i ]
  // rides on node i ) : the count is the forest 's own , not a parameter .
  const uintlen_t var_count = edge_of_node_.node_count();
  if (!var_count)
    return ret_;
  const auto edges = edge_of_node_.range();
  const auto eids = edge_of_node_.edge_range();

  std::vector<dist_t> dist(var_count, dist_t(0));
  std::vector<uintlen_t> parent(var_count, uintlen_t(-1));
  std::vector<uintlen_t> relax_count(var_count, 0);
  // the spfa 's own queue : the dedup worklist ( the flag array owns
  // the dedup , the one zero-init store owns the flags AND the ring --
  // the hand-rolled queue + in_queue + queue_head trio retired ) .
  dedup_worklist_t<version_v> work{var_count};

  // the condensation : component_of carries the row index of every node ,
  // the rows are in reverse topological order so the inter component edges
  // all point at a lower row index ( a later processed component ) .
  auto scc_forest =
      calculate_strongly_connected_components<version_v>(edge_of_node_);
  const auto components = scc_forest.range();
  std::vector<uintlen_t> component_of(var_count, 0);
  for (uintlen_t component = 0; component < scc_forest.node_count();
       component++)
    for (uintlen_t member : components[component])
      component_of[member] = component;

  uintlen_t cycle_seed = uintlen_t(-1);
  // the over - count detection : a node relaxed more than its component '
  // s size times sits under a negative cycle ' s influence , but its
  // CURRENT parent chain can still be open ( the last relaxer may point
  // off the cycle , or out of the component ) . only a CLOSED parent walk
  // ( a repeated node ) is a witness , so the walk is verified before it
  // wins ; otherwise the relaxations continue ( the cycle keeps relaxing
  // itself , so a closing chain always arrives ) .
  std::vector<uintlen_t> chain_stamp(var_count, uintlen_t(-1));
  std::vector<uintlen_t> chain_path{};
  auto chain_closes_from = [&](uintlen_t start, uintlen_t component) noexcept {
    chain_path.clear();
    uintlen_t walker = start;
    for (uintlen_t step = 0; walker != uintlen_t(-1); step++) {
      asserts(asserts.assume_rn, step <= var_count);
      if (chain_stamp[walker] != uintlen_t(-1)) {
        const uintlen_t cycle_from = chain_stamp[walker];
        witness.assign(chain_path.begin() + intlen_t(cycle_from),
                       chain_path.end());
        for (uintlen_t node : chain_path)
          chain_stamp[node] = uintlen_t(-1);
        return true;
      }
      chain_stamp[walker] = uintlen_t(chain_path.size());
      chain_path.push_back(walker);
      const uintlen_t next = parent[walker];
      // the walk stays inside the live component : the completed
      // components ' parent links are frozen and a closed walk there
      // carries no negativity guarantee .
      walker = (next != uintlen_t(-1) && component_of[next] == component)
                   ? next
                   : uintlen_t(-1);
    }
    for (uintlen_t node : chain_path)
      chain_stamp[node] = uintlen_t(-1);
    return false;
  };
  // the components are processed in topological order ( the descending
  // row walk ) : every in edge of a component has fired before it starts
  // , so its seeds are final the moment it runs .
  for (uintlen_t component = scc_forest.node_count(); component-- > 0;) {
    const auto members = components[component];
    const uintlen_t member_count = uintlen_t(members.size());
    // the confined phase : the spfa over the internal edges only . a
    // trivial component ( one member , no self loop ) has no internal
    // edges and never touches the queue .
    bool cyclic = member_count > 1;
    if (!cyclic) {
      const uintlen_t node = members[0];
      for (uintlen_t target : edges[node])
        if (target == node) {
          cyclic = true;
          break;
        }
    }
    if (cyclic) {
      for (uintlen_t member : members) {
        relax_count[member] = 0;
        work.push(member);
      }
      while (work.has_next() && uintlen_t(-1) == cycle_seed) {
        const uintlen_t node = work.pop_next();
        for (auto edge_id : eids[node]) {
          const uintlen_t target = edge_id.to;
          const dist_t weight = dist_t(weight_of_edge(+edge_id.index));
          if (component_of[target] != component)
            continue;
          // dist starts at 0 , only ever takes values under its current
          // one and stays above - inf , so the positive inf guard here
          // could never fire — it is gone .
          const dist_t relaxed = dist[node] + weight;
          if (relaxed < dist[target] && relaxed > -inf) {
            dist[target] = relaxed;
            parent[target] = node;
            if (++relax_count[target] > member_count &&
                chain_closes_from(target, component)) {
              cycle_seed = target;
              break;
            }
            work.push(target);
          }
        }
      }
      if (uintlen_t(-1) != cycle_seed)
        break;
    }
    // the drain : the member distances are final now , so every inter
    // component out edge relaxes exactly once with a final value .
    for (uintlen_t member : members) {
      for (auto edge_id : eids[member]) {
        const uintlen_t target = edge_id.to;
        const dist_t weight = dist_t(weight_of_edge(+edge_id.index));
        if (component_of[target] == component)
          continue;
        const dist_t relaxed = dist[member] + weight;
        if (relaxed < dist[target] && relaxed > -inf) {
          dist[target] = relaxed;
          parent[target] = member;
        }
      }
    }
  }
  std::ranges::reverse(witness);

  bounds = std::move(dist);
  return ret_;
}

// the convenience query : the empty witness means the system is feasible .
template <version_t version_v = version_t{}, class dist_t,
          class R = std::span<const uintlen_t>>
MJZ_CX_FN std::vector<dist_t> calculate_difference_constraint_bounds_checked(
    const basic_forest_t<version_v, R> &edge_of_node_, auto &&weight_of_edge,
    std::vector<uintlen_t> *cycle_witness = nullptr) noexcept
  requires requires(uintlen_t edge_index) {
    { weight_of_edge(+edge_index) } noexcept -> std::convertible_to<dist_t>;
    requires std::signed_integral<dist_t>;
  }
{
  auto ret = calculate_difference_constraint_bounds<version_v, dist_t>(
      edge_of_node_, std::forward<decltype(weight_of_edge)>(weight_of_edge));
  if (cycle_witness)
    *cycle_witness = std::move(ret.second);
  return std::move(ret.first);
}
}; // namespace mjz::graph_ns::opt_ns
#endif // MJZ_SRC_OPT_constraints_FILE_
