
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

#ifndef MJZ_SRC_OPT_distances_FILE_
#define MJZ_SRC_OPT_distances_FILE_
#include "../csr.hpp"
#include "../dijkstra.hpp"
#include "../toposort.hpp"
// the DAG-shortest-paths contract check rides rmas 's cycle_nodes (
// a same-family cross-file call -- the explicit include keeps it off
// the ADL crutch the root-namespace days used ) .
#include "rmas.hpp"
// THE STANDALONE-INCLUDE FIX -- the opt-round hubfinder user found the
// header spelled none_v 14 times ( the eccentricity sentinel ) but never
// included opt/base.hpp , so a lone #include "graph/opt/distances.hpp"
// died at parse time ( the matching.hpp precedent , same class of bug ) .
#include "base.hpp"

MJZ_EXPORT
//
namespace mjz::graph_ns::opt_ns {

/* ===== the distances layer ================================================
   the shortest-path family around dijkstra ' s positive-weight
   engine :
     * bellman-ford : the maybe-negative single-source engine (
       plain rounds , O ( V * E ) , deterministic edge order ) ,
       reporting the negative-cycle verdict -- distances of nodes
       reachable FROM a negative cycle are not facts , so they come
       back as unreachable and ` has_negative_cycle ` says why .
     * floyd-warshall : all-pairs on the dense matrix ( O ( V^3 ) ,
       the classic in-place relaxation ) , same negative-cycle
       verdict .
     * dag shortest paths : one pass over the wave order ( the
       acyclic engine , O ( V log V + E ) : the cyc check + the
       layered Kahn build the order , the wave sort is the log
       factor -- the compiler ' s own loop-shape machinery ' s
       favorite ) ; the DAG contract is asserted .
     * eccentricities ( unweighted ) : BFS from every node ( O ( V *
       ( V + E ) ) ) , with the diameter ( max eccentricity ) and the
       radius / center ( min eccentricity ) derived in the same sweep
       . unreachable pairs read as eccentricity none_v -- the caller
       decides whether that is " infinite " or " not a fact " ( the
       graph may be a forest ) . NOTE on DISCONNECTED graphs the
       none_v collapse poisons the diameter / center answers -- a
       center-finding caller goes through the REACHABLE CORE
       subgraph first ( the none_v rows drop , the core 's answers
       are the facts ) .
   the weights : dist_t is the metric type , signed or unsigned
   integers ( or uintN widths ) , arriving as the weight_of_edge (
   edge_id ) callback on every kernel -- the canonical triple , the
   same face the dijkstra / mst families spell -- the range faces
   bind one iterator walk . none_v ( uintlen_t ( -1 ) ) marks " no path "
   for the unweighted answers , unreached_v the signed ones .
   the events faces : every kernel settles each node ' s distance
   once -- on_settle ( + node_index , + distance ) -- and streams the
   final rows through it ( bellman-ford and the dag engine after
   their sweeps , floyd per source row , the eccentricity sweep per
   node with its ecc ) . the plain faces dummy the event .        */
template <version_t version_v = version_t{}> struct bellman_ford_result_t {
  std::vector<int64_t> dist{}; // unreached_v = no path / poisoned by a cycle
  bool has_negative_cycle{};
};

// ---- bellman-ford ----------------------------------------------------------
template <version_t version_v = version_t{}, class R>
MJZ_CX_FN bellman_ford_result_t<version_v>
    calculate_shortest_path_maybe_negative_events(
        uintlen_t entry, const basic_forest_t<version_v, R> &graph,
        auto &&weight_of_edge, auto &&on_settle) noexcept
  requires requires(edge_id_t<version_v> edge_id, uintlen_t node_index,
                    int64_t distance) {
    { weight_of_edge(+edge_id) } noexcept -> std::convertible_to<int64_t>;
    { on_settle(+node_index, +distance) } noexcept;
  }
{
  constexpr int64_t unreached_v = 0x7fffffffffffffff;
  bellman_ford_result_t<version_v> ret{};
  const uintlen_t n = uintlen_t(std::ranges::size(graph.range()));
  auto rows = graph.range();      // targets
  auto eids = graph.edge_range(); // full arc ids
  ret.dist.assign(n, unreached_v);
  if (entry >= n)
    return ret;
  ret.dist[entry] = 0;
  // n-1 plain rounds (deterministic: row order, then arc order)
  for (uintlen_t round = 0; round + 1 < n; ++round) {
    bool changed = false;
    for (uintlen_t u = 0; u < n; ++u) {
      if (ret.dist[u] == unreached_v)
        continue;
      for (auto e : eids[u]) {
        const uintlen_t v = e.to;
        if (v >= n)
          continue;
        const int64_t cand = ret.dist[u] + int64_t(weight_of_edge(+e));
        if (cand < ret.dist[v]) {
          ret.dist[v] = cand;
          changed = true;
        }
      }
    }
    if (!changed)
      break;
  }
  // the verdict round: anything still relaxing sits on/behind a
  // negative cycle -- flood the poison from every such node
  std::vector<char> poison(n, 0);
  bool any = false;
  for (uintlen_t u = 0; u < n; ++u) {
    if (ret.dist[u] == unreached_v)
      continue;
    for (auto e : eids[u]) {
      const uintlen_t v = e.to;
      if (v >= n)
        continue;
      if (ret.dist[u] + int64_t(weight_of_edge(+e)) < ret.dist[v]) {
        poison[u] = 1;
        any = true;
      }
    }
  }
  ret.has_negative_cycle = any;
  if (any) {
    std::vector<uintlen_t> stack{};
    for (uintlen_t u = 0; u < n; ++u)
      if (poison[u])
        stack.push_back(u);
    while (!stack.empty()) {
      const uintlen_t u = stack.back();
      stack.pop_back();
      for (uintlen_t v : rows[u]) {
        if (v < n && !poison[v]) {
          poison[v] = 1;
          stack.push_back(v);
        }
      }
    }
    for (uintlen_t u = 0; u < n; ++u)
      if (poison[u])
        ret.dist[u] = unreached_v;
  }
  for (uintlen_t u = 0; u < n; ++u)
    on_settle(+u, +ret.dist[u]);
  return ret;
}

// ---- floyd-warshall --------------------------------------------------------
template <version_t version_v = version_t{}> struct all_pairs_result_t {
  std::vector<int64_t> dist{}; // n*n row-major; unreached_v = no path
  bool has_negative_cycle{};
};

template <version_t version_v = version_t{}, class R>
MJZ_CX_FN all_pairs_result_t<version_v>
    calculate_all_pairs_shortest_paths_events(
        const basic_forest_t<version_v, R> &graph, auto &&weight_of_edge,
        auto &&on_settle) noexcept
  requires requires(edge_id_t<version_v> edge_id, uintlen_t node_index,
                    int64_t distance) {
    { weight_of_edge(+edge_id) } noexcept -> std::convertible_to<int64_t>;
    { on_settle(+node_index, +distance) } noexcept;
  }
{
  constexpr int64_t unreached_v = 0x7fffffffffffffff;
  all_pairs_result_t<version_v> ret{};
  const uintlen_t n = uintlen_t(std::ranges::size(graph.range()));
  ret.dist.assign(uintlen_t(n) * n, unreached_v);
  for (uintlen_t u = 0; u < n; ++u)
    ret.dist[uintlen_t(u) * n + u] = 0;
  auto eids = graph.edge_range();
  for (uintlen_t u = 0; u < n; ++u)
    for (auto e : eids[u]) {
      const uintlen_t v = e.to;
      if (v >= n)
        continue;
      const int64_t w = int64_t(weight_of_edge(+e));
      const uintlen_t k = uintlen_t(u) * n + v;
      if (w < ret.dist[k])
        ret.dist[k] = w; // parallel arcs: the cheapest wins
    }
  for (uintlen_t k = 0; k < n; ++k) {
    for (uintlen_t i = 0; i < n; ++i) {
      const int64_t dik = ret.dist[uintlen_t(i) * n + k];
      if (dik == unreached_v)
        continue;
      for (uintlen_t j = 0; j < n; ++j) {
        const int64_t dkj = ret.dist[uintlen_t(k) * n + j];
        if (dkj == unreached_v)
          continue;
        const int64_t cand = dik + dkj;
        if (cand < ret.dist[uintlen_t(i) * n + j])
          ret.dist[uintlen_t(i) * n + j] = cand;
      }
    }
  }
  for (uintlen_t u = 0; u < n; ++u)
    if (ret.dist[uintlen_t(u) * n + u] < 0)
      ret.has_negative_cycle = true; // a negative closed walk exists
  // the settle stream : one row per source , the row ' s own metric
  for (uintlen_t s = 0; s < n; ++s)
    for (uintlen_t u = 0; u < n; ++u)
      on_settle(+u, +ret.dist[uintlen_t(s) * n + u]);
  return ret;
}

// ---- dag shortest paths ----------------------------------------------------
template <version_t version_v = version_t{}, class R>
MJZ_CX_FN std::vector<int64_t> calculate_dag_shortest_paths_events(
    uintlen_t entry, const basic_forest_t<version_v, R> &graph,
    auto &&weight_of_edge, auto &&on_settle) noexcept
  requires requires(edge_id_t<version_v> edge_id, uintlen_t node_index,
                    int64_t distance) {
    { weight_of_edge(+edge_id) } noexcept -> std::convertible_to<int64_t>;
    { on_settle(+node_index, +distance) } noexcept;
  }
{
  constexpr int64_t unreached_v = 0x7fffffffffffffff;
  const uintlen_t n = uintlen_t(std::ranges::size(graph.range()));
  std::vector<int64_t> dist(n, unreached_v);
  if (entry >= n) {
    for (uintlen_t u = 0; u < n; ++u)
      on_settle(+u, +dist[u]);
    return dist;
  }
  {
    const auto cyc = calculate_cycle_nodes<version_v>(graph);
    for (uintlen_t u = 0; u < n; ++u)
      asserts(!cyc[u]); // the DAG contract
  }
  auto eids = graph.edge_range();
  const auto [waves, wave_count] =
      calculate_acyclic_graph_sequenced_components<version_v>(graph);
  std::vector<uintlen_t> order(n, 0);
  for (uintlen_t u = 0; u < n; ++u)
    order[u] = u;
  std::ranges::sort(order, std::ranges::less{},
                    [&](uintlen_t u) { return uintlen_t(waves[u]); });
  dist[entry] = 0;
  for (uintlen_t u : order) {
    if (dist[u] == unreached_v)
      continue;
    for (auto e : eids[u]) {
      const uintlen_t v = e.to;
      const int64_t cand = dist[u] + int64_t(weight_of_edge(+e));
      if (cand < dist[v])
        dist[v] = cand;
    }
  }
  for (uintlen_t u = 0; u < n; ++u)
    on_settle(+u, +dist[u]);
  return dist;
}

// ---- eccentricity / diameter / radius ( unweighted ) ----------------------
template <version_t version_v = version_t{}> struct eccentricity_result_t {
  std::vector<uintlen_t> eccentricity{}; // per node; none_v = unreachable pair
  uintlen_t diameter{none_v};
  uintlen_t radius{none_v};
  std::vector<uintlen_t> center{}; // the nodes at the radius
};

template <version_t version_v = version_t{}, class R>
MJZ_CX_FN eccentricity_result_t<version_v>
    calculate_eccentricities_unweighted_events(
        const basic_forest_t<version_v, R> &graph, auto &&on_settle) noexcept
  requires requires(uintlen_t node_index, uintlen_t eccentricity_value) {
    { on_settle(+node_index, +eccentricity_value) } noexcept;
  }
{
  eccentricity_result_t<version_v> ret{};
  const uintlen_t n = uintlen_t(std::ranges::size(graph.range()));
  ret.eccentricity.assign(n, 0);
  auto rows = graph.range();
  std::vector<uintlen_t> level(n), queue(n);
  for (uintlen_t s = 0; s < n; ++s) {
    std::ranges::fill(level, uintlen_t(-1));
    level[s] = 0;
    uintlen_t qh = 0, qt = 0;
    queue[qt++] = s;
    uintlen_t far = 0;
    bool all = true;
    while (qh < qt) {
      const uintlen_t u = queue[qh++];
      for (uintlen_t v : rows[u]) {
        if (v >= n)
          continue;
        if (level[v] == uintlen_t(-1)) {
          level[v] = level[u] + 1;
          far = far < level[v] ? level[v] : far;
          queue[qt++] = v;
        }
      }
    }
    for (uintlen_t u = 0; u < n; ++u)
      if (level[u] == uintlen_t(-1))
        all = false;
    ret.eccentricity[s] = all ? far : none_v;
  }
  for (uintlen_t u = 0; u < n; ++u)
    on_settle(+u, +ret.eccentricity[u]);
  for (uintlen_t u = 0; u < n; ++u)
    if (ret.eccentricity[u] != none_v)
      ret.diameter =
          ret.diameter == none_v
              ? ret.eccentricity[u]
              : (ret.diameter < ret.eccentricity[u] ? ret.eccentricity[u]
                                                    : ret.diameter);
  for (uintlen_t u = 0; u < n; ++u)
    if (ret.eccentricity[u] != none_v)
      ret.radius = ret.radius == none_v
                       ? ret.eccentricity[u]
                       : (ret.eccentricity[u] < ret.radius ? ret.eccentricity[u]
                                                           : ret.radius);
  if (ret.radius != none_v)
    for (uintlen_t u = 0; u < n; ++u)
      if (ret.eccentricity[u] == ret.radius)
        ret.center.push_back(u);
  return ret;
}

// ---- the range faces -------------------------------------------------------
template <version_t version_v = version_t{}, class R,
          usable_range_exact_c<version_v> weights_t>
MJZ_CX_FN bellman_ford_result_t<version_v>
    calculate_shortest_path_maybe_negative(
        uintlen_t entry, const basic_forest_t<version_v, R> &graph,
        const weights_t &weights) noexcept {
  return calculate_shortest_path_maybe_negative_events<version_v>(
      entry, graph,
      [it_w =
           std::ranges::begin(weights)](edge_id_t<version_v> edge_id) noexcept {
        return int64_t(*(it_w + intlen_t(edge_id.index)));
      },
      [](uintlen_t, int64_t) noexcept {});
}

template <version_t version_v = version_t{}, class R,
          usable_range_exact_c<version_v> weights_t>
MJZ_CX_FN all_pairs_result_t<version_v> calculate_all_pairs_shortest_paths(
    const basic_forest_t<version_v, R> &graph,
    const weights_t &weights) noexcept {
  return calculate_all_pairs_shortest_paths_events<version_v>(
      graph,
      [it_w =
           std::ranges::begin(weights)](edge_id_t<version_v> edge_id) noexcept {
        return int64_t(*(it_w + intlen_t(edge_id.index)));
      },
      [](uintlen_t, int64_t) noexcept {});
}

template <version_t version_v = version_t{}, class R,
          usable_range_exact_c<version_v> weights_t>
MJZ_CX_FN std::vector<int64_t>
    calculate_dag_shortest_paths(uintlen_t entry,
                                 const basic_forest_t<version_v, R> &graph,
                                 const weights_t &weights) noexcept {
  return calculate_dag_shortest_paths_events<version_v>(
      entry, graph,
      [it_w =
           std::ranges::begin(weights)](edge_id_t<version_v> edge_id) noexcept {
        return int64_t(*(it_w + intlen_t(edge_id.index)));
      },
      [](uintlen_t, int64_t) noexcept {});
}

template <version_t version_v = version_t{}, class R>
MJZ_CX_FN eccentricity_result_t<version_v> calculate_eccentricities_unweighted(
    const basic_forest_t<version_v, R> &graph) noexcept {
  return calculate_eccentricities_unweighted_events<version_v>(
      graph, [](uintlen_t, uintlen_t) noexcept {});
}

}; // namespace mjz::graph_ns::opt_ns
#endif // MJZ_SRC_OPT_distances_FILE_
