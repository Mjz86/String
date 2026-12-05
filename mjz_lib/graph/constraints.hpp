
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

#ifndef MJZ_SRC_GRAPH_constraints_FILE_
#define MJZ_SRC_GRAPH_constraints_FILE_
#include "csr.hpp"
#include "scc.hpp"

MJZ_EXPORT
//
namespace mjz::graph_ns {

// the difference constraint model : every edge j -> i with the ( signed )
// weight w carries the constraint x[ i ] <= x[ j ] + w . the whole system is
// solved against an implicit virtual root x_root = 0 that carries
// x[ i ] <= x_root + 0 for every i , so every bound lands at or below 0 and
// the returned vector is the GREATEST solution of the system ( the one the
// longest paths from the root produce ) .
// a system with a negative cycle is infeasible : the greatest solution does
// not exist and the returned witness is the cycle ' s node walk ( the sum of
// its edge weights is negative ) .
template <version_t version_v, class dist_t>
MJZ_CX_FN dist_t constraint_inf() noexcept {
  static_assert(std::signed_integral<dist_t>);
  return dist_t(std::numeric_limits<dist_t>::max() / 4);
}

/* ===== the difference constraint solver ================================
   the engine is the queue based Bellman Ford ( SPFA ) with the classic
   relaxation count cycle guard : a node relaxed more than var_count times
   sits on , or under , a negative cycle . the witness is extracted from the
   parent forest by walking parent links var_count steps into the cycle and
   then once around , so the returned nodes form a real closed walk of the
   input graph whose weight sums below 0 .
   the client owns the weight type ( a signed integral ) and answers
   weight_of_edge ( edge_index ) for every edge of the forest . */
template <version_t version_v, class dist_t,
          class R = std::span<const uintlen_t>>
MJZ_CX_FN pair_t<std::vector<dist_t>, std::vector<uintlen_t>>
calculate_difference_constraint_bounds(
    uintlen_t var_count, const basic_forest_t<version_v, R> &edge_of_node_,
    auto &&weight_of_edge) noexcept requires requires(uintlen_t edge_index) {
  { weight_of_edge(+edge_index) }
  noexcept->std::convertible_to<dist_t>;
  requires std::signed_integral<dist_t>;
}
{
  pair_t<std::vector<dist_t>, std::vector<uintlen_t>> ret_{};
  auto &[bounds, witness] = ret_;
  const dist_t inf = constraint_inf<version_v, dist_t>();
  if (!var_count)
    return ret_;
  const auto edges = edge_of_node_.range();

  std::vector<dist_t> dist(var_count, dist_t(0));
  std::vector<uintlen_t> parent(var_count, uintlen_t(-1));
  std::vector<uintlen_t> relax_count(var_count, 0);
  std::vector<uintlen_t> in_queue(var_count, 0);
  std::vector<uintlen_t> queue{};
  queue.reserve(var_count);
  uintlen_t queue_head{};

  auto push = [&](uintlen_t node) noexcept {
    if (in_queue[node])
      return;
    in_queue[node] = 1;
    queue.push_back(node);
  };

  // the seed order : a topological order of the condensation ( the lib 's
  // scc kernel emits its component rows in reverse topological order , so
  // the reverse row walk is topological ) . a dag then relaxes in a
  // single wave however the edges point — the old ascending seed order
  // re pushed every backward edge ( the answer — the greatest solution ,
  // the witness validity — is order independent , only the wave count
  // changes ) . the negative cycle work is untouched : a cycle keeps
  // relaxing itself whatever the order .
  {
    auto scc_forest =
        calculate_strongly_connected_components<version_v>(edge_of_node_);
    const auto components = scc_forest.range();
    for (uintlen_t component = scc_forest.node_count(); component-- > 0;)
      for (uintlen_t member : components[component])
        push(member);
  }

  uintlen_t cycle_seed = uintlen_t(-1);
  // the over - count detection : a node relaxed more than var_count times
  // sits under a negative cycle ' s influence , but its CURRENT parent chain
  // can still be open ( the last relaxer may point off the cycle , or die at
  // a never - relaxed node ) . only a CLOSED parent walk ( a repeated node )
  // is a witness , so the walk is verified before it wins ; otherwise the
  // relaxations continue ( the cycle keeps relaxing itself , so a closing
  // chain always arrives ) .
  std::vector<uintlen_t> chain_stamp(var_count, uintlen_t(-1));
  std::vector<uintlen_t> chain_path{};
  auto chain_closes_from = [&](uintlen_t start) noexcept {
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
      walker = parent[walker];
    }
    for (uintlen_t node : chain_path)
      chain_stamp[node] = uintlen_t(-1);
    return false;
  };
  while (queue_head < queue.size() && uintlen_t(-1) == cycle_seed) {
    const uintlen_t node = queue[queue_head++];
    in_queue[node] = 0;
    uintlen_t edge_index = uintlen_t(edge_of_node_.basic_index_range()[node].i);
    for (uintlen_t target : edges[node]) {
      const dist_t weight = dist_t(weight_of_edge(+edge_index));
      edge_index++;
      if (dist[node] == inf)
        continue;
      const dist_t relaxed = dist[node] + weight;
      if (relaxed < dist[target] && relaxed > -inf) {
        dist[target] = relaxed;
        parent[target] = node;
        if (++relax_count[target] > var_count && chain_closes_from(target)) {
          cycle_seed = target;
          break;
        }
        push(target);
      }
    }
  }
  std::ranges::reverse(witness);

  bounds = std::move(dist);
  return ret_;
}

// the convenience query : the empty witness means the system is feasible .
template <version_t version_v, class dist_t,
          class R = std::span<const uintlen_t>>
MJZ_CX_FN std::vector<dist_t> calculate_difference_constraint_bounds_checked(
    uintlen_t var_count, const basic_forest_t<version_v, R> &edge_of_node_,
    auto &&weight_of_edge,
    std::vector<uintlen_t> *cycle_witness = nullptr) noexcept requires
    requires(uintlen_t edge_index) {
  { weight_of_edge(+edge_index) }
  noexcept->std::convertible_to<dist_t>;
  requires std::signed_integral<dist_t>;
}
{
  auto ret = calculate_difference_constraint_bounds<version_v, dist_t>(
      var_count, edge_of_node_,
      std::forward<decltype(weight_of_edge)>(weight_of_edge));
  if (cycle_witness)
    *cycle_witness = std::move(ret.second);
  return std::move(ret.first);
}
};     // namespace mjz::graph_ns
#endif // MJZ_SRC_GRAPH_constraints_FILE_
