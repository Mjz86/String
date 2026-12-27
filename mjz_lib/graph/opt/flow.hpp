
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

#ifndef MJZ_SRC_OPT_flow_FILE_
#define MJZ_SRC_OPT_flow_FILE_
#include "../csr.hpp"

MJZ_EXPORT
//
namespace mjz::graph_ns::opt_ns {

/* ===== the flow layer =======================================================
   dinic ' s maximum flow over a CSR digraph with per-edge capacities ,
   the s-t minimum cut read off the final residual , and the min-cost
   successive-shortest-path flow built on the same residual skeleton .
   the model : the client ' s graph is the CAPACITY graph -- edge i (
   u -> v ) has capacity caps [ i ] . internally each edge i becomes
   the residual ARC PAIR ( 2i , 2i^1 ) : arc 2i starts with caps [ i ]
   of headroom , its twin 2i^1 with zero ; pushing f along an edge
   moves f from 2i ' s headroom to 2i^1 ' s . parallel edges are legal
   input ( each is its own pair ) ; a self loop never carries flow (
   its two arcs share one node , so the level rule never crosses it )
   . an UNDIRECTED client passes each undirected edge as two input
   arcs ( u->v and v->u , the capacity split between them ) --
   undirected max flow is a convention , not an algorithm .
   the weights : cap_t must be an unsigned integer ( or one of the
   uintN fixed widths ) : residuals are compared to zero and
   subtracted , which is only sound without signedness traps . the
   flow VALUE is at most the sum of capacities leaving the source --
   pick a width where that sum fits .
   the events faces : the capacities arrive as the
   capacity_of_edge ( + edge_index ) callback ( the min-cost costs as
   cost_of_edge ( + edge_index ) , signed ) and every pushed
   augmentation streams through on_augmentation ( + amount ) -- the
   successive-shortest-path face fires once per augmentation , the
   dinic face once per blocking-flow path . the range faces at the
   bottom bind one iterator walk each and dummy the event .        */
template <version_t version_v, class cap_t> struct max_flow_result_t {
  cap_t flow{};                   // the maximum source->sink value
  std::vector<cap_t> edge_flow{}; // per INPUT edge: the net flow it carries
  std::vector<char> cut_side{};   // the MIN CUT's source side (post-flow)
};

namespace detail {

template <class cap_t>
concept flow_cap_c = std::unsigned_integral<cap_t> || requires() {
  typename cap_t::mjz_uintN_t_id_val_t_2354675648764874753789;
};

// the residual skeleton every flow algorithm here shares: the arc
// pairs, the per-node arc rows (each row's arcs in ascending edge
// index -- one ascending scan fills them deterministically), the
// headroom, and the edge endpoints cached once
template <version_t version_v, flow_cap_c cap_t> struct residual_graph_t {
  uintlen_t node_count{};
  std::vector<uintlen_t> edge_from{};    // per input edge
  std::vector<uintlen_t> edge_to{};      // per input edge
  std::vector<uintlen_t> arcs_of_node{}; // CSR: node -> arc row bounds
  std::vector<uintlen_t> arc_ids{};      // the row-flattened arc list
  std::vector<uintlen_t> arc_to{};       // arc -> head node
  std::vector<cap_t> arc_headroom{};     // arc -> residual capacity

  MJZ_CX_FN uintlen_t arc_tail(uintlen_t arc) const noexcept {
    return arc_to[arc ^ 1];
  }
  MJZ_CX_FN cap_t arc_cap(uintlen_t arc) const noexcept {
    return arc_headroom[arc];
  }
  MJZ_CX_FN void arc_push(uintlen_t arc, cap_t f) noexcept {
    asserts(asserts.assume_rn, f <= arc_headroom[arc]);
    arc_headroom[arc] -= f;
    arc_headroom[arc ^ 1] += f;
  }
  MJZ_CX_FN uintlen_t arc_row_begin(uintlen_t node) const noexcept {
    return arcs_of_node[node];
  }
  MJZ_CX_FN uintlen_t arc_row_end(uintlen_t node) const noexcept {
    return arcs_of_node[node + 1];
  }

  template <class R>
  MJZ_CX_FN static residual_graph_t
  make(const basic_forest_t<version_v, R> &graph,
       auto &&capacity_of_edge) noexcept {
    residual_graph_t ret{};
    ret.node_count = uintlen_t(std::ranges::size(graph.range()));
    const uintlen_t nedges = uintlen_t(std::ranges::size(graph.edges));
    ret.edge_from.resize(nedges);
    ret.edge_to.resize(nedges);
    auto eids = graph.edge_range(); // row slots -> full arc ids
    for (uintlen_t u = 0; u < ret.node_count; ++u)
      for (auto e : eids[u]) {
        asserts(e.index < nedges);
        asserts(e.from < ret.node_count &&
                e.to < ret.node_count); // the CSR clean-rows contract ,
                                        // the cut.hpp precedent -- junk
                                        // targets would burn the row
                                        // bounds below ( e . to + 1 )
        ret.edge_from[e.index] = e.from;
        ret.edge_to[e.index] = e.to;
      }
    // every node owns a row slot for each arc that leaves it: arc 2i
    // (tail = edge_from[i]) and arc 2i^1 (tail = edge_to[i])
    ret.arcs_of_node.assign(ret.node_count + 1, 0);
    for (uintlen_t i = 0; i < nedges; ++i) {
      ret.arcs_of_node[ret.edge_from[i] + 1]++;
      ret.arcs_of_node[ret.edge_to[i] + 1]++;
    }
    for (uintlen_t u = 0; u < ret.node_count; ++u)
      ret.arcs_of_node[u + 1] += ret.arcs_of_node[u];
    ret.arc_ids.resize(uintlen_t(nedges * 2));
    ret.arc_to.resize(uintlen_t(nedges * 2));
    ret.arc_headroom.resize(uintlen_t(nedges * 2));
    std::vector<uintlen_t> fill = ret.arcs_of_node; // begin cursors
    for (uintlen_t i = 0; i < nedges; ++i) {
      const uintlen_t fwd = fill[ret.edge_from[i]]++;
      const uintlen_t bwd = fill[ret.edge_to[i]]++;
      ret.arc_ids[fwd] = i * 2;
      ret.arc_ids[bwd] = i * 2 + 1;
      ret.arc_to[i * 2] = ret.edge_to[i];
      ret.arc_to[i * 2 + 1] = ret.edge_from[i];
      ret.arc_headroom[i * 2] = cap_t(capacity_of_edge(+i));
      ret.arc_headroom[i * 2 + 1] = cap_t();
    }
    // the per-edge endpoint caches were the build 's own input -- the
    // arcs carry them now ( arc_to [ 2i^1 ] == from , arc_to [ 2i ] ==
    // to ) , so the 2E words go home
    std::vector<uintlen_t>().swap(ret.edge_from);
    std::vector<uintlen_t>().swap(ret.edge_to);
    return ret;
  }

  // the source side of the cut the current residual defines: every
  // node reachable from `entry` through arcs with headroom
  MJZ_CX_FN std::vector<char> reachable_side(uintlen_t entry) const noexcept {
    std::vector<char> side(node_count, 0);
    std::vector<uintlen_t> stack{entry};
    side[entry] = 1;
    while (!stack.empty()) {
      const uintlen_t u = stack.back();
      stack.pop_back();
      for (uintlen_t k = arc_row_begin(u); k < arc_row_end(u); ++k) {
        const uintlen_t arc = arc_ids[k];
        if (arc_headroom[arc] && !side[arc_to[arc]]) {
          side[arc_to[arc]] = 1;
          stack.push_back(arc_to[arc]);
        }
      }
    }
    return side;
  }
};

// Dinic's level-graph phases (shared by every max-flow variant here):
// repeat (BFS levels over positive-headroom arcs, one blocking flow
// with per-node cursors) until the sink stops being leveled
template <version_t version_v = version_t{}, flow_cap_c cap_t>
MJZ_CX_FN void dinic_run_(residual_graph_t<version_v, cap_t> &res,
                          uintlen_t source, uintlen_t sink,
                          auto &&on_augmentation) noexcept {
  if (source == sink || source >= res.node_count || sink >= res.node_count)
    return;
  std::vector<intlen_t> level(res.node_count);
  std::vector<uintlen_t> queue(res.node_count);
  std::vector<uintlen_t> cursor(res.node_count + 1);
  std::vector<uintlen_t> path{};
  for (;;) {
    // ---- the level graph: BFS over positive-headroom arcs
    std::ranges::fill(level, -1);
    level[source] = 0;
    uintlen_t qh = 0, qt = 0;
    queue[qt++] = source;
    while (qh < qt) {
      const uintlen_t u = queue[qh++];
      for (uintlen_t k = res.arc_row_begin(u); k < res.arc_row_end(u); ++k) {
        const uintlen_t arc = res.arc_ids[k];
        const uintlen_t w = res.arc_to[arc];
        if (res.arc_headroom[arc] && level[w] < 0) {
          level[w] = level[u] + 1;
          queue[qt++] = w;
        }
      }
    }
    if (level[sink] < 0)
      return; // nothing more can reach the sink
    // ---- one blocking flow over the level graph
    std::ranges::copy(res.arcs_of_node, cursor.begin());
    path.clear();
    uintlen_t v = source;
    for (;;) {
      if (v == sink) {
        // bottleneck along the path, push it, retreat to the first
        // arc the bottleneck saturated (the prefix keeps its headroom)
        cap_t f = res.arc_cap(path[0]);
        for (uintlen_t arc : path)
          f = res.arc_cap(arc) < f ? res.arc_cap(arc) : f;
        for (uintlen_t arc : path)
          res.arc_push(arc, f);
        on_augmentation(+f);
        uintlen_t k = 0;
        while (k < path.size() && res.arc_cap(path[k]))
          ++k;
        v = k < path.size() ? res.arc_tail(path[k]) : source;
        path.resize(k);
        continue;
      }
      uintlen_t arc = uintlen_t(-1);
      while (cursor[v] < res.arc_row_end(v)) {
        const uintlen_t cand = res.arc_ids[cursor[v]];
        if (res.arc_headroom[cand] && level[res.arc_to[cand]] == level[v] + 1) {
          arc = cand;
          break;
        }
        ++cursor[v];
      }
      if (arc != uintlen_t(-1)) {
        path.push_back(arc);
        v = res.arc_to[arc];
        continue;
      }
      // dead end in the level graph: retire v and retreat
      level[v] = -1;
      if (v == source)
        break;
      const uintlen_t last = path.back();
      path.pop_back();
      v = res.arc_tail(last);
      ++cursor[v]; // past the arc that led into the dead node
    }
  }
}

// the net per-edge flow from a finished residual: cap(i)-headroom(2i)
// (a directed edge's headroom can only exceed its capacity by the
// amount of flow cancelled back along it, so the difference IS the
// net forward flow)
template <version_t version_v = version_t{}, flow_cap_c cap_t>
MJZ_CX_FN std::vector<cap_t>
    edge_flows_of_(const residual_graph_t<version_v, cap_t> &res,
                   auto &&capacity_of_edge) noexcept {
  std::vector<cap_t> edge_flow(res.arc_to.size() / 2);
  for (uintlen_t i = 0; i < edge_flow.size(); ++i)
    edge_flow[i] = cap_t(capacity_of_edge(+i)) - res.arc_headroom[i * 2];
  return edge_flow;
}

// the net value crossing into the sink: inflow minus outflow -- ONE
// pass over the SINK 's own arc row ( every crossing edge seats one
// arc there : its forward arc when it LEAVES the sink , its backward
// twin when it ENTERS ) , each edge 's flow read off its forward arc
template <version_t version_v = version_t{}, flow_cap_c cap_t>
MJZ_CX_FN cap_t flow_value_of_(const residual_graph_t<version_v, cap_t> &res,
                               auto &&capacity_of_edge,
                               uintlen_t sink) noexcept {
  cap_t net{};
  if (sink >= res.node_count) // the dinic twin 's own bail -- the row
    return net;               // bounds of an out-of-range sink read OOB
  for (uintlen_t k = res.arc_row_begin(sink); k < res.arc_row_end(sink); ++k) {
    const uintlen_t arc = res.arc_ids[k];
    const uintlen_t i = arc >> 1;
    const cap_t f = cap_t(capacity_of_edge(+i)) - res.arc_headroom[i * 2];
    net += (arc & 1) ? f : -f; // the entering twin 's edge : plus . the
                               // leaving forward arc 's edge : minus
  }
  return net;
}
} // namespace detail

// ---- the events kernels ----------------------------------------------------
// THE MAXIMUM FLOW (Dinic: O(V^2 E) worst case, one level graph per
// blocking flow). Deterministic in the input's edge order; the VALUE
// is the maximum, the per-edge split is one witness.
template <version_t version_v = version_t{}, class R>
MJZ_CX_FN auto calculate_maximum_flow_events(
    uintlen_t source, uintlen_t sink, const basic_forest_t<version_v, R> &graph,
    auto &&capacity_of_edge, auto &&on_augmentation) noexcept
  requires requires(uintlen_t edge_index) {
    { capacity_of_edge(+edge_index) } noexcept;
    { on_augmentation(capacity_of_edge(+edge_index)) } noexcept;
  }
{
  using cap_t = std::remove_cvref_t<decltype(capacity_of_edge(+uintlen_t()))>;
  max_flow_result_t<version_v, cap_t> ret{};
  // the degenerate endpoints ( the s59 seat 's recorded contract :
  // dinic answers the empty flow before any arc is walked ) -- the
  // 543a209 debug lanes exposed the mis-stated precondition . the
  // answers r the full path 's own on the untouched residual : the
  // zero flow , the zero edge flows , the source-reachable side .
  if (source == sink) {
    auto res = detail::residual_graph_t<version_v, cap_t>::make(
        graph, capacity_of_edge);
    ret.edge_flow = detail::edge_flows_of_(res, capacity_of_edge);
    ret.cut_side = res.reachable_side(source);
    return ret;
  }
  asserts(source != sink);
  auto res =
      detail::residual_graph_t<version_v, cap_t>::make(graph, capacity_of_edge);
  detail::dinic_run_<version_v>(res, source, sink, on_augmentation);
  ret.flow = detail::flow_value_of_(res, capacity_of_edge, sink);
  ret.edge_flow = detail::edge_flows_of_(res, capacity_of_edge);
  ret.cut_side = res.reachable_side(source);
  return ret;
}

// THE s-t MINIMUM CUT: the max flow, the source side the final
// residual defines, and the input edges that cross it (their weight
// sum equals the flow -- max-flow min-cut, an invariant the component
// fuzzer pins)
template <version_t version_v, class cap_t> struct st_min_cut_result_t {
  cap_t weight{};                     // = the max flow value
  std::vector<char> source_side{};    // the S side of a minimum cut
  std::vector<uintlen_t> cut_edges{}; // input edge ids crossing S->T
};
template <version_t version_v = version_t{}, class R>
MJZ_CX_FN auto calculate_st_min_cut_events(
    uintlen_t source, uintlen_t sink, const basic_forest_t<version_v, R> &graph,
    auto &&capacity_of_edge, auto &&on_augmentation) noexcept
  requires requires(uintlen_t edge_index) {
    { capacity_of_edge(+edge_index) } noexcept;
    { on_augmentation(capacity_of_edge(+edge_index)) } noexcept;
  }
{
  using cap_t = std::remove_cvref_t<decltype(capacity_of_edge(+uintlen_t()))>;
  auto flow = calculate_maximum_flow_events<version_v>(
      source, sink, graph, capacity_of_edge, on_augmentation);
  st_min_cut_result_t<version_v, cap_t> ret{};
  ret.weight = flow.flow;
  ret.source_side = std::move(flow.cut_side);
  auto eids = graph.edge_range();
  for (auto eid_row : eids) {
    for (auto e : eid_row) {
      if (ret.source_side[e.from] && !ret.source_side[e.to])
        ret.cut_edges.push_back(e.index);
    }
  }
  std::ranges::sort(ret.cut_edges);
  return ret;
}

// THE MIN-COST FLOW (successive shortest paths: ONE Bellman-Ford to
// seed the potentials -- negative input costs are legal, a negative
// CYCLE in the input is out of contract -- then one Dijkstra per
// augmentation over the REDUCED costs, which the potentials keep
// non-negative on every positive-headroom arc: Johnson's trick, the
// O(E log V) shortest path instead of SPFA's unbounded-in-adversarial
// queue walk, O(F * E log V) over the whole run for integral
// capacities -- the optimal-plexity SSP engine; the per-augmentation
// cost accumulates as dist[sink] + pot[sink] - pot[source], the
// reduced distance un-discounted). Deterministic in the input's edge
// order: the heap pops the least (dist, node) pair, so equal-distance
// ties settle by node id and the parent arcs are a pure function of
// the input. Stops at `flow_limit` (none_v = push until no augmenting
// path exists). The accumulated cost is the exact minimum for the
// flow carried.
template <version_t version_v, class cap_t> struct min_cost_flow_result_t {
  cap_t flow{};
  int64_t cost{}; // int64 floor; a wider caller domain is their call
  std::vector<cap_t> edge_flow{};
};
template <version_t version_v = version_t{}, class R>
MJZ_CX_FN auto calculate_min_cost_flow_events(
    uintlen_t source, uintlen_t sink, const basic_forest_t<version_v, R> &graph,
    auto &&capacity_of_edge, auto &&cost_of_edge, uintlen_t flow_limit,
    auto &&on_augmentation) noexcept
  requires requires(uintlen_t edge_index) {
    { capacity_of_edge(+edge_index) } noexcept;
    { cost_of_edge(+edge_index) } noexcept -> std::convertible_to<int64_t>;
    { on_augmentation(capacity_of_edge(+edge_index)) } noexcept;
  }
{
  using cap_t = std::remove_cvref_t<decltype(capacity_of_edge(+uintlen_t()))>;
  constexpr int64_t unreached_v = 0x7fffffffffffffff;
  asserts(source != sink);
  min_cost_flow_result_t<version_v, cap_t> ret{};
  auto res =
      detail::residual_graph_t<version_v, cap_t>::make(graph, capacity_of_edge);
  const uintlen_t n = res.node_count;
  // the arc's signed cost: the forward twin carries the input cost,
  // the reverse twin its negation (cancelling flow earns it back)
  auto arc_cost = [&](uintlen_t arc) noexcept {
    const int64_t c = int64_t(cost_of_edge(+uintlen_t(arc / 2)));
    return arc & 1 ? -c : c;
  };
  // ---- the potentials: one Bellman-Ford over the ORIGINAL costs
  // (every arc starts with its full headroom). dist[v] finite = a
  // cheapest path from source exists; a change on round n means a
  // negative cycle -- out of contract, the assert says so.
  std::vector<int64_t> pot(n, unreached_v);
  {
    pot[source] = 0;
    for (uintlen_t round = 0; round <= n; ++round) {
      bool changed = false;
      for (uintlen_t u = 0; u < n; ++u) {
        if (pot[u] == unreached_v)
          continue;
        for (uintlen_t k = res.arc_row_begin(u); k < res.arc_row_end(u); ++k) {
          const uintlen_t arc = res.arc_ids[k];
          if (!res.arc_headroom[arc])
            continue;
          const uintlen_t w = res.arc_to[arc];
          const int64_t cand = pot[u] + arc_cost(arc);
          if (cand < pot[w]) {
            pot[w] = cand;
            changed = true;
          }
        }
      }
      if (!changed)
        break;
      asserts(asserts.assume_rn,
              round < n && "min-cost flow: the input costs form a negative "
                           "cycle (out of contract)");
    }
    for (uintlen_t v = 0; v < n; ++v)
      if (pot[v] == unreached_v)
        pot[v] = 0; // unreachable now: no reduced cost ever reads it
  }
  // ---- the Dijkstra state, reused across the augmentations
  std::vector<int64_t> dist(n);
  std::vector<uintlen_t> parent_arc(n);
  // the heap of (reduced dist, node): pair_t's operator< is the
  // (first, second) lexicographic order, so equal distances pop the
  // LOWER node first -- the deterministic tiebreak
  std::vector<pair_t<int64_t, uintlen_t>> heap;
  auto heap_push = [&](int64_t d, uintlen_t v) noexcept {
    heap.push_back(pair_t<int64_t, uintlen_t>{d, v});
    std::ranges::push_heap(heap, std::ranges::greater{});
  };
  auto heap_pop = [&]() noexcept {
    std::ranges::pop_heap(heap, std::ranges::greater{});
    const pair_t<int64_t, uintlen_t> top = heap.back();
    heap.pop_back();
    return top;
  };
  for (;;) {
    // ---- Dijkstra over the reduced costs: c'(u,v) = c + pot[u] -
    // pot[v] >= 0 on every positive-headroom arc (the invariant the
    // potential updates below maintain), so the greedy settle is
    // sound and dist stays non-negative
    std::ranges::fill(dist, unreached_v);
    std::ranges::fill(parent_arc, uintlen_t(-1));
    dist[source] = 0;
    heap.clear();
    heap_push(0, source);
    while (!heap.empty()) {
      const auto [d, u] = heap_pop();
      if (d != dist[u])
        continue; // a stale entry: the node settled cheaper already
      for (uintlen_t k = res.arc_row_begin(u); k < res.arc_row_end(u); ++k) {
        const uintlen_t arc = res.arc_ids[k];
        if (!res.arc_headroom[arc])
          continue;
        const uintlen_t w = res.arc_to[arc];
        const int64_t step =
            arc_cost(arc) + pot[u] - pot[w]; // the reduced cost, >= 0
        asserts(asserts.assume_rn, step >= 0);
        if (d + step < dist[w]) {
          dist[w] = d + step;
          parent_arc[w] = arc;
          heap_push(dist[w], w);
        }
      }
    }
    if (dist[sink] == unreached_v)
      break; // no augmenting path left
    // ---- the bottleneck along the parent chain, capped by the limit
    cap_t f{};
    {
      uintlen_t v = sink;
      bool first = true;
      while (v != source) {
        const uintlen_t arc = parent_arc[v];
        if (first) {
          f = res.arc_cap(arc);
          first = false;
        } else {
          f = res.arc_cap(arc) < f ? res.arc_cap(arc) : f;
        }
        v = res.arc_tail(arc);
      }
    }
    if (flow_limit != uintlen_t(-1)) {
      const uintlen_t room = flow_limit > uintlen_t(ret.flow)
                                 ? flow_limit - uintlen_t(ret.flow)
                                 : 0;
      if (uintlen_t(f) > room)
        f = cap_t(room);
      if (!f)
        break; // the caller's limit is met
    }
    uintlen_t v = sink;
    while (v != source) {
      const uintlen_t arc = parent_arc[v];
      res.arc_push(arc, f);
      v = res.arc_tail(arc);
    }
    ret.flow += f;
    on_augmentation(+f);
    // the TRUE path cost of this augmentation: the reduced dist with
    // the potentials folded back out (pot[source] is 0 by the seed
    // round, kept explicit for the identity's sake)
    ret.cost += (dist[sink] + pot[sink] - pot[source]) * int64_t(f);
    // ---- the potential update: every REACHED node folds its dist
    // in, restoring the non-negative invariant for the next Dijkstra
    // (unreached nodes keep theirs: augmentation only ever adds
    // headroom between two reached nodes, so no arc out of an
    // unreached tail ever carries flow again)
    for (uintlen_t u = 0; u < n; ++u)
      if (dist[u] != unreached_v)
        pot[u] += dist[u];
    if (flow_limit != uintlen_t(-1) && uintlen_t(ret.flow) >= flow_limit)
      break;
  }
  ret.edge_flow = detail::edge_flows_of_(res, capacity_of_edge);
  return ret;
}

// ---- the range faces -------------------------------------------------------
template <version_t version_v = version_t{}, class R,
          usable_range_exact_c<version_v> caps_t,
          detail::flow_cap_c cap_t = std::ranges::range_value_t<caps_t>>
MJZ_CX_FN max_flow_result_t<version_v, cap_t>
    calculate_maximum_flow(uintlen_t source, uintlen_t sink,
                           const basic_forest_t<version_v, R> &graph,
                           const caps_t &caps) noexcept {
  return calculate_maximum_flow_events<version_v>(
      source, sink, graph,
      [it_caps = std::ranges::begin(caps)](uintlen_t e) noexcept {
        return cap_t(*(it_caps + intlen_t(e)));
      },
      [](cap_t) noexcept {});
}

template <version_t version_v = version_t{}, class R,
          usable_range_exact_c<version_v> caps_t,
          detail::flow_cap_c cap_t = std::ranges::range_value_t<caps_t>>
MJZ_CX_FN st_min_cut_result_t<version_v, cap_t>
    calculate_st_min_cut(uintlen_t source, uintlen_t sink,
                         const basic_forest_t<version_v, R> &graph,
                         const caps_t &caps) noexcept {
  return calculate_st_min_cut_events<version_v>(
      source, sink, graph,
      [it_caps = std::ranges::begin(caps)](uintlen_t e) noexcept {
        return cap_t(*(it_caps + intlen_t(e)));
      },
      [](cap_t) noexcept {});
}

template <version_t version_v = version_t{}, class R,
          usable_range_exact_c<version_v> caps_t,
          usable_range_exact_c<version_v> costs_t,
          detail::flow_cap_c cap_t = std::ranges::range_value_t<caps_t>>
MJZ_CX_FN min_cost_flow_result_t<version_v, cap_t>
    calculate_min_cost_flow(uintlen_t source, uintlen_t sink,
                            const basic_forest_t<version_v, R> &graph,
                            const caps_t &caps, const costs_t &costs,
                            uintlen_t flow_limit = uintlen_t(-1)) noexcept {
  return calculate_min_cost_flow_events<version_v>(
      source, sink, graph,
      [it_caps = std::ranges::begin(caps)](uintlen_t e) noexcept {
        return cap_t(*(it_caps + intlen_t(e)));
      },
      [it_costs = std::ranges::begin(costs)](uintlen_t e) noexcept {
        return int64_t(*(it_costs + intlen_t(e)));
      },
      flow_limit, [](cap_t) noexcept {});
}

}; // namespace mjz::graph_ns::opt_ns
#endif // MJZ_SRC_OPT_flow_FILE_
