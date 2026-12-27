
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

#ifndef MJZ_SRC_OPT_cut_FILE_
#define MJZ_SRC_OPT_cut_FILE_
#include "../csr.hpp"
#include "flow.hpp"

MJZ_EXPORT
//
namespace mjz::graph_ns::opt_ns {

/* ===== the cut layer ========================================================
   the s-t minimum cut is flow.hpp ' s calculate_st_min_cut ; this
   file adds the cut families around it :
     * the GLOBAL minimum cut of an UNDIRECTED graph ( stoer-wagner :
       n-1 maximum-adjacency phases , each folding the phase ' s
       tightest vertex into its neighbor -- O ( n^3 ) on the weight
       matrix , exact ) .
     * the GLOBAL minimum cut of a DIGRAPH ( the classical sweep :
       fix any source s ; the global cut is the cheapest of the 2 ( n
       - 1 ) s-t cuts { mincut ( s , t ) , mincut ( t , s ) } over
       every other node -- every global cut ( S , T ) has s on one
       side and some t on the other , so the sweep cannot miss it ) .
     * the MAXIMUM cut : the exact answer for tiny graphs ( 2^n
       enumeration ) and the greedy + local-search witness for the
       general case ( the derandomized greedy alone guarantees half
       the optimum ; the flip loop only improves it ) .
     * the GOMORY-HU tree ( gusfield ' s simplification : n-1 max
       flows , no edge contractions ) : the tree whose path-minima
       encode EVERY pair ' s minimum cut value .
     * the MAXIMUM-WEIGHT CLOSURE ( the project-selection lens ) : the
       heaviest successor-closed node set under SIGNED node weights ,
       one min cut away -- the source feeds the positives , the
       negatives drain to the sink , requirement arcs run at infinity ,
       and S ' s side of the min cut is the answer .
   the undirected convention ( stoer-wagner and gomory-hu ) : the rows
   are SYMMETRIC ( each undirected edge present as both arcs , its
   weight on each ) , and the algorithms count each pair exactly once
   ( the arc u -> v with u < v ; parallel arcs count separately , so
   multi-edges scale the cut exactly as intended ; self loops never
   cross a cut ) . the MAX CUT is the DIRECTED cut ( every crossing ARC
   counts its own weight ) -- symmetric input simply doubles the
   answer , consistently .
   the events faces : the weights arrive as the weight_of_edge (
   + edge_index ) callback -- the index is the FLAT CSR ARC id in
   [ 0 , edge_count ( ) ) , NOT a pipe number : an undirected edge
   living in BOTH rows means the table carries TWO entries ( one per
   ARC ) , and a per-PIPE-sized table reads silently past its end
   ( the waterworks user 's trap : 10 pipes answered a wrong cut of 9
   instead of 7 with no diagnostic -- the callback 's bounds are
   the client 's own ) . the closure 's weights arrive as
   node_weight_of ( + node_index ) , signed , and the interesting
   moments stream -- stoer-wagner ' s phase cuts ( on_phase_weight ) ,
   the directed sweep ' s candidates ( on_cut_candidate ) , the
   greedy ' s flips ( on_node_flip ) , the gusfield rounds ' tree
   edges ( on_tree_edge ) . the range faces bind one iterator walk
   and dummy the event ; the tiny bruteforce stays a plain range
   face ( the exact enumeration has no moment worth streaming ) .  */
template <version_t version_v, class weight_t> struct global_min_cut_result_t {
  weight_t weight{};        // the global minimum cut value
  std::vector<char> side{}; // one side of the cheapest cut
};
template <version_t version_v, class weight_t> struct max_cut_result_t {
  weight_t weight{};        // the cut value achieved
  std::vector<char> side{}; // one side of the cut
};
template <version_t version_v, class weight_t> struct gomory_hu_tree_t {
  // node i's tree edge goes to parent[i] with weight[i] (node 0 is
  // the root, parent[0] and weight[0] are zero). The minimum cut
  // value between ANY two nodes is the minimum weight on their unique
  // tree path (gomory_hu_query below).
  std::vector<uintlen_t> parent{};
  std::vector<weight_t> weight{};
};

// ---- stoer-wagner -----------------------------------------------------------
template <version_t version_v = version_t{}, class R>
MJZ_CX_FN auto calculate_global_min_cut_undirected_events(
    const basic_forest_t<version_v, R> &graph, auto &&weight_of_edge,
    auto &&on_phase_weight) noexcept
  requires requires(uintlen_t edge_index) {
    { weight_of_edge(+edge_index) } noexcept;
    { on_phase_weight(weight_of_edge(+edge_index)) } noexcept;
  }
{
  using weight_t = std::remove_cvref_t<decltype(weight_of_edge(+uintlen_t()))>;
  global_min_cut_result_t<version_v, weight_t> ret{};
  const uintlen_t n = uintlen_t(std::ranges::size(graph.range()));
  ret.side.assign(n, 0);
  if (n <= 1)
    return ret; // no cut exists; the empty side says so
  // the working matrix: w[u][v] = the total undirected weight between
  // u and v (each input edge folded into both cells), groups track
  // the merged supernodes through the phases. ONE flat n*n row --
  // the jagged n-rows-of-n the port paid are gone .
  std::vector<weight_t> w(uintlen_t(n) * n, weight_t());
  {
    auto eids = graph.edge_range();
    for (uintlen_t u = 0; u < n; ++u)
      for (auto e : eids[u]) {
        const uintlen_t v = e.to;
        asserts(v < n);
        if (v == u || u > v)
          continue; // self loops never cross; the u<v arc counts once
        w[uintlen_t(u) * n + v] += weight_t(weight_of_edge(+e.index));
        w[uintlen_t(v) * n + u] = w[uintlen_t(u) * n + v];
      }
  }
  // the phase groups as ONE flat union list ( the n inner vectors are
  // gone ) : group_next chains each live group 's members , head / tail
  // splice on the fold -- O(1) where the push_back loop copied -- and the
  // snapshot walks the chain once . the chain order IS the push order
  // ( tail splices concatenate ) , so every snapshot lands identical .
  std::vector<uintlen_t> group_next(n, uintlen_t(-1));
  std::vector<uintlen_t> group_head(n), group_tail(n);
  for (uintlen_t u = 0; u < n; ++u)
    group_head[u] = group_tail[u] = u;
  std::vector<char> merged(n, 0);
  std::vector<weight_t> conn(n); // connection weight to the added set
  std::vector<char> added(n);
  weight_t best{};        // valid when have_best holds
  bool have_best = false; // the directed sibling's flag, not the -1 sentinel
  std::vector<uintlen_t> best_group{}; // the best phase's isolated side
  // n-1 phases: each isolates one vertex t (cut-of-the-phase = its
  // connection weight at isolation), then folds t into the vertex
  // added just before it
  for (uintlen_t phase = 1; phase < n; ++phase) {
    std::ranges::fill(added, 0);
    std::ranges::fill(conn, weight_t());
    uintlen_t prev = uintlen_t(-1), last = uintlen_t(-1);
    for (uintlen_t added_count = 0, live = n - phase + 1; added_count < live;
         ++added_count) {
      // the unmerged vertex most tightly connected to the added set
      // (maximum-adjacency order; the FIRST pick is arbitrary -- node
      // order is the deterministic tiebreak)
      uintlen_t pick = uintlen_t(-1);
      for (uintlen_t u = 0; u < n; ++u) {
        if (merged[u] || added[u])
          continue;
        if (pick == uintlen_t(-1) || conn[u] > conn[pick])
          pick = u;
      }
      asserts(pick != uintlen_t(-1));
      added[pick] = 1;
      prev = last;
      last = pick;
      for (uintlen_t u = 0; u < n; ++u)
        if (!merged[u] && !added[u])
          conn[u] += w[uintlen_t(pick) * n + u];
    }
    on_phase_weight(+conn[last]);
    if (!have_best || conn[last] < best) {
      best = conn[last];
      have_best = true;
      // the SNAPSHOT (later phases keep merging) : the chain walked
      // into one flat copy
      best_group.clear();
      for (uintlen_t u = group_head[last]; u != uintlen_t(-1);
           u = group_next[u])
        best_group.push_back(u);
    }
    // fold `last` into `prev`: merge weights, groups, and liveness
    asserts(prev != uintlen_t(-1));
    for (uintlen_t u = 0; u < n; ++u) {
      if (u == prev || u == last || merged[u])
        continue;
      w[uintlen_t(prev) * n + u] += w[uintlen_t(last) * n + u];
      w[uintlen_t(u) * n + prev] = w[uintlen_t(prev) * n + u];
    }
    // the group splice : prev 's chain swallows last 's chain whole
    group_next[group_tail[prev]] = group_head[last];
    group_tail[prev] = group_tail[last];
    group_head[last] = group_tail[last] = uintlen_t(-1); // the dead group
    merged[last] = 1;
  }
  ret.weight = best;
  // the best phase's snapshot is the isolated side (empty only when
  // no cut exists -- a one-node graph)
  for (uintlen_t u : best_group) {
    asserts(u < n);
    ret.side[u] = 1;
  }
  return ret;
}

// ---- the directed global minimum cut
// -----------------------------------------
template <version_t version_v = version_t{}, class R>
MJZ_CX_FN auto calculate_global_min_cut_directed_events(
    const basic_forest_t<version_v, R> &graph, auto &&capacity_of_edge,
    auto &&on_cut_candidate) noexcept
  requires requires(uintlen_t edge_index) {
    { capacity_of_edge(+edge_index) } noexcept;
    { on_cut_candidate(capacity_of_edge(+edge_index)) } noexcept;
  }
{
  using cap_t = std::remove_cvref_t<decltype(capacity_of_edge(+uintlen_t()))>;
  global_min_cut_result_t<version_v, cap_t> ret{};
  const uintlen_t n = uintlen_t(std::ranges::size(graph.range()));
  if (n <= 1)
    return ret;
  cap_t best = cap_t(-1);
  bool have_best = false;
  std::vector<char> best_side{};
  const uintlen_t s = 0;
  for (uintlen_t t = 0; t < n; ++t) {
    if (t == s)
      continue;
    // both directions run: every global cut (S, T) has s on one side
    // and some t on the other, so the sweep cannot miss it
    auto cut01 = calculate_st_min_cut_events<version_v>(
        s, t, graph, capacity_of_edge, [](cap_t) noexcept {});
    on_cut_candidate(+cut01.weight);
    if (!have_best || cut01.weight < best) {
      best = cut01.weight;
      best_side = std::move(cut01.source_side); // the s side realizes it
      have_best = true;
    }
    auto cut10 = calculate_st_min_cut_events<version_v>(
        t, s, graph, capacity_of_edge, [](cap_t) noexcept {});
    on_cut_candidate(+cut10.weight);
    if (!have_best || cut10.weight < best) {
      best = cut10.weight;
      // the t side realizes this weight -- reporting its complement
      // would pair the side with the OTHER direction's value (the flip
      // the component fuzzer caught: the side must satisfy
      // cap(side -> rest) == weight, and only the source side does)
      best_side = std::move(cut10.source_side);
      have_best = true;
    }
  }
  ret.weight = best;
  ret.side = std::move(best_side);
  return ret;
}

// ---- the maximum cut
// --------------------------------------------------------- exact, by
// enumeration: n <= ~24 in practice (2^(n-1) sides, node 0 pinned to side 0 --
// the two orientations of a cut are one cut) . the brute enumeration has no
// moment worth streaming : the plain range face stays .
template <version_t version_v = version_t{}, class R,
          usable_range_exact_c<version_v> weights_t,
          std::integral weight_t = std::ranges::range_value_t<weights_t>>
MJZ_CX_FN max_cut_result_t<version_v, weight_t>
    calculate_max_cut_bruteforce(const basic_forest_t<version_v, R> &graph,
                                 const weights_t &weights) noexcept {
  max_cut_result_t<version_v, weight_t> ret{};
  const uintlen_t n = uintlen_t(std::ranges::size(graph.range()));
  ret.side.assign(n, 0);
  if (n <= 1)
    return ret;
  asserts(n <= 31); // the enumeration's domain, stated as a contract
  auto it_w = std::ranges::begin(weights);
  const uintlen_t enumerate_bits = n - 1;
  const uintlen_t limit = uintlen_t(1) << enumerate_bits;
  weight_t best = weight_t();
  uint32_t best_bits = 0;
  for (uint32_t bits = 0; uintlen_t(bits) < limit; ++bits) {
    weight_t val = weight_t();
    auto eids = graph.edge_range();
    for (uintlen_t u = 0; u < n; ++u) {
      const bool su = u == 0 ? false : bool((bits >> (u - 1)) & 1);
      for (auto e : eids[u]) {
        const uintlen_t v = e.to;
        if (v == u || v >= n)
          continue;
        const bool sv = v == 0 ? false : bool((bits >> (v - 1)) & 1);
        if (su != sv)
          val += weight_t(*(it_w + intlen_t(e.index)));
      }
    }
    if (bits == 0 || val > best) {
      best = val;
      best_bits = bits;
    }
  }
  ret.weight = best;
  for (uintlen_t u = 1; u < n; ++u)
    ret.side[u] = (best_bits >> (u - 1)) & 1;
  return ret;
}

// the general-case witness: the derandomized greedy (each node joins
// the side that maximizes the crossing weight against the nodes
// already placed -- alone this guarantees at least half the optimum)
// followed by the first-improvement flip loop (a maximal cut under
// single flips; each flip strictly raises the value, so the loop is a
// descending-at-most-weight_t-steps ratchet, never a cycle) . the
// flip loop IS the event stream ( on_node_flip ) -- the client
// watches the local search converge . the neighbor tallies ride ONE
// flat CSR ( both directions of every arc in one count-then-fill row
// -- the two jagged adjacency copies the port paid are gone ) .
template <version_t version_v = version_t{}, class R>
MJZ_CX_FN auto
    calculate_max_cut_greedy_events(const basic_forest_t<version_v, R> &graph,
                                    auto &&weight_of_edge,
                                    auto &&on_node_flip) noexcept
  requires requires(uintlen_t edge_index, uintlen_t node_index) {
    { weight_of_edge(+edge_index) } noexcept;
    { on_node_flip(+node_index) } noexcept;
  }
{
  using weight_t = std::remove_cvref_t<decltype(weight_of_edge(+uintlen_t()))>;
  max_cut_result_t<version_v, weight_t> ret{};
  const uintlen_t n = uintlen_t(std::ranges::size(graph.range()));
  ret.side.assign(n, 0);
  if (n <= 1)
    return ret;
  auto eids = graph.edge_range();
  // the greedy placement: nodes in id order, each joining the side
  // against which its placed edges weigh more (ties to side 0)
  for (uintlen_t u = 0; u < n; ++u) {
    weight_t w0 = weight_t(), w1 = weight_t();
    for (auto e : eids[u]) {
      const uintlen_t v = e.to;
      if (v >= n || v == u)
        continue;
      if (v < u) { // only placed nodes count
        const weight_t wt = weight_t(weight_of_edge(+e.index));
        if (ret.side[v])
          w0 += wt;
        else
          w1 += wt;
      }
    }
    ret.side[u] = w0 > w1 ? 1 : 0;
  }
  // the flat incident-arc CSR: one row per node holding every arc it
  // touches in either direction ( the tail ' s slot and the head ' s
  // slot both land in their own rows ) , count then fill -- the flip
  // tallies and the final value walk the same rows
  std::vector<uintlen_t> begins(n + 1, 0);
  for (uintlen_t u = 0; u < n; ++u)
    for (auto e : eids[u])
      if (e.to < n && e.to != e.from)
        begins[u + 1]++, begins[e.to + 1]++; // u's out-slot, v's in-slot
  for (uintlen_t u = 0; u < n; ++u)
    begins[u + 1] += begins[u];
  std::vector<uintlen_t> adj(begins[n], 0);
  std::vector<weight_t> adj_w(begins[n], weight_t());
  {
    std::vector<uintlen_t> fill(begins.begin(), begins.end() - 1);
    for (uintlen_t u = 0; u < n; ++u)
      for (auto e : eids[u]) {
        const uintlen_t v = e.to;
        if (v >= n || v == u)
          continue;
        const weight_t wt = weight_t(weight_of_edge(+e.index));
        adj[fill[u]++] = v; // u's out-arc
        adj_w[fill[u] - 1] = wt;
        adj[fill[v]++] = u; // and v's view of the same arc
        adj_w[fill[v] - 1] = wt;
      }
  }
  // first-improvement flips, round-robin, until stable: each flip's
  // delta is the row tally below (BOTH directions -- an out-only
  // tally would miss the in-arcs and could flip downhill on
  // asymmetric input), strictly positive by the test, and the
  // directed cut value lives in a finite lattice -- termination is
  // structural
  bool improved = true;
  while (improved) {
    improved = false;
    for (uintlen_t u = 0; u < n; ++u) {
      weight_t same = weight_t(), cross = weight_t();
      for (uintlen_t k = begins[u]; k < begins[u + 1]; ++k) {
        if (ret.side[adj[k]] == ret.side[u])
          same += adj_w[k];
        else
          cross += adj_w[k];
      }
      if (same > cross) {
        ret.side[u] = !ret.side[u];
        on_node_flip(+u);
        improved = true;
      }
    }
  }
  // the achieved value: each crossing arc counted once ( the u < v
  // half of each row )
  ret.weight = weight_t();
  for (uintlen_t u = 0; u < n; ++u)
    for (uintlen_t k = begins[u]; k < begins[u + 1]; ++k) {
      const uintlen_t v = adj[k];
      if (u < v && ret.side[u] != ret.side[v])
        ret.weight += adj_w[k];
    }
  return ret;
}

// ---- the gomory-hu tree ( gusfield )
// ----------------------------------------- n-1 max flows on the SYMMETRIZED
// graph (each input edge becomes a both-ways arc pair carrying its full weight
// -- the undirected convention above). parent[i] starts at 0; each round flows
// (i, parent[i]), records the value, and re-parents every later node on the
// i-side of that cut. the symmetrized network rides ONE flat CSR whose arcs map
// straight back to the input edge they carry ( the caps vector the port paid is
// gone -- the weight callback chains through the arc table ) , and each
// gusfield round streams its tree edge through on_tree_edge ( + node_index , +
// parent_index ,
// + cut_weight ) .
template <version_t version_v = version_t{}, class R>
MJZ_CX_FN auto
    calculate_gomory_hu_tree_events(const basic_forest_t<version_v, R> &graph,
                                    auto &&weight_of_edge,
                                    auto &&on_tree_edge) noexcept
  requires requires(uintlen_t edge_index, uintlen_t node_index,
                    uintlen_t parent_index) {
    { weight_of_edge(+edge_index) } noexcept;
    {
      on_tree_edge(+node_index, +parent_index, +weight_of_edge(+edge_index))
    } noexcept;
  }
{
  using weight_t = std::remove_cvref_t<decltype(weight_of_edge(+uintlen_t()))>;
  gomory_hu_tree_t<version_v, weight_t> ret{};
  const uintlen_t n = uintlen_t(std::ranges::size(graph.range()));
  ret.parent.assign(n, 0);
  ret.weight.assign(n, weight_t());
  if (n <= 1)
    return ret;
  // the symmetrized pairs: one edge_id_t per undirected pair ( the
  // u < v arc carries the undirected edge once )
  std::vector<edge_id_t<version_v>> sym{};
  {
    auto eids = graph.edge_range();
    for (uintlen_t u = 0; u < n; ++u)
      for (auto e : eids[u]) {
        if (e.to == e.from || e.to >= n || u > e.to)
          continue; // the u<v arc carries the undirected edge once
        sym.push_back(e);
      }
  }
  // the flat symmetrized CSR: each pair lands one slot in each
  // endpoint ' s row , and edge_of_arc maps every slot back to the
  // INPUT edge it carries ( the weight lookup chains through it )
  std::vector<uintlen_t> begins(n + 1, 0);
  for (auto e : sym) {
    begins[e.from + 1]++;
    begins[e.to + 1]++;
  }
  for (uintlen_t u = 0; u < n; ++u)
    begins[u + 1] += begins[u];
  std::vector<uintlen_t> sym_targets(begins[n], 0);
  std::vector<uintlen_t> edge_of_arc(begins[n], 0);
  {
    std::vector<uintlen_t> fill(begins.begin(), begins.end() - 1);
    for (auto e : sym) {
      const uintlen_t u = e.from, v = e.to, i = e.index;
      sym_targets[fill[u]++] = v;
      edge_of_arc[fill[u] - 1] = i;
      sym_targets[fill[v]++] = u;
      edge_of_arc[fill[v] - 1] = i;
    }
  }
  traversal_result_t<version_v> sym_graph{};
  sym_graph.nodes_index = begins;
  sym_graph.edges = sym_targets;
  // the weight of a symmetrized arc: the input edge it carries
  auto sym_weight_of_arc = [&](uintlen_t arc) noexcept {
    return weight_t(weight_of_edge(+edge_of_arc[arc]));
  };
  // Gusfield's loop: flow (i, parent[i]) on the symmetrized graph,
  // record, re-parent the i-side members that still point at the old
  // parent
  for (uintlen_t i = 1; i < n; ++i) {
    auto cut = calculate_st_min_cut_events<version_v>(
        i, ret.parent[i], sym_graph, sym_weight_of_arc,
        [](weight_t) noexcept {});
    ret.weight[i] = cut.weight;
    on_tree_edge(+i, +ret.parent[i], +cut.weight);
    for (uintlen_t j = i + 1; j < n; ++j) {
      if (ret.parent[j] == ret.parent[i] && cut.source_side[j])
        ret.parent[j] = i; // j rode the i side: hang it under i
    }
  }
  return ret;
}

// the tree query: the minimum cut value between u and v is the
// smallest tree-edge weight on their unique path (walk both up to the
// common ancestor by depth)
template <version_t version_v = version_t{}, class weight_t>
MJZ_CX_FN
    weight_t gomory_hu_query(const gomory_hu_tree_t<version_v, weight_t> &tree,
                             uintlen_t u, uintlen_t v) noexcept {
  const uintlen_t n = tree.parent.size();
  asserts(u < n && v < n);
  if (u == v)
    return weight_t();
  auto depth_of = [&](uintlen_t x) {
    uintlen_t d = 0;
    while (x != 0) {
      x = tree.parent[x];
      ++d;
    }
    return d;
  };
  uintlen_t du = depth_of(u), dv = depth_of(v);
  weight_t best = weight_t(-1);
  bool any = false;
  // one step up : fold the edge x hangs by into the running minimum ,
  // then re-parent x
  auto lift = [&](uintlen_t &x) noexcept {
    if (!any || tree.weight[x] < best) {
      best = tree.weight[x];
      any = true;
    }
    x = tree.parent[x];
  };
  uintlen_t a = u, b = v;
  while (du > dv) {
    lift(a);
    --du;
  }
  while (dv > du) {
    lift(b);
    --dv;
  }
  while (a != b) {
    lift(a);
    if (tree.weight[b] < best)
      best = tree.weight[b];
    b = tree.parent[b];
  }
  return any ? best : weight_t();
}

// ---- the maximum-weight closure ---------------------------------------------
// A closure is a successor-closed node set: an arc u->v with u inside
// forces v inside. With SIGNED node weights the heaviest closure is
// one min cut away (Picard): the source feeds every positive node its
// weight, every negative node drains to the sink, and every
// requirement arc runs at INFINITY -- cutting a requirement arc admits
// an unclosed choice, so the min cut trades exactly the weight of the
// nodes it strands, and the source side IS a heaviest closure. The
// answer is the positive weight kept: sum(w+) - mincut (>= 0: the
// empty set is closed, and cutting every source arc buys it).
// the node weights arrive as the node_weight_of ( + node_index )
// callback ( signed ) ; the augmented network rides ONE flat CSR
// built in one ordered pass ( rows , targets and caps appended row by
// row -- the jagged rows + row_caps the port paid are gone ) .
template <version_t version_v = version_t{}> struct max_closure_result_t {
  int64_t weight{};               // int64 floor, the min_cost_flow precedent
  std::vector<char> in_closure{}; // the chosen closure (n entries)
};
template <version_t version_v = version_t{}, class R>
MJZ_CX_FN max_closure_result_t<version_v>
    calculate_maximum_weight_closure_events(
        const basic_forest_t<version_v, R> &graph,
        auto &&node_weight_of) noexcept
  requires requires(uintlen_t node_index) {
    { node_weight_of(+node_index) } noexcept -> std::convertible_to<int64_t>;
  }
{
  max_closure_result_t<version_v> ret{};
  const uintlen_t n = uintlen_t(std::ranges::size(graph.range()));
  ret.in_closure.assign(n, 0);
  if (!n)
    return ret;
  // the augmented network: node n is the source, n+1 the sink. The
  // rows, targets and capacities ride ONE flat CSR built count-then-
  // fill ( every push lands in its own row ' s contiguous slots ,
  // whichever order the passes push -- the arc id IS the slot ) :
  // the cap stream walks the same slots , so it stays row-aligned
  // with the forest ' s own enumeration for free
  const uintlen_t S = n, T = n + 1;
  uint64_t pos_sum = 0;
  std::vector<int64_t> node_w(n, 0);
  for (uintlen_t u = 0; u < n; ++u) {
    node_w[u] = int64_t(node_weight_of(+u));
    if (node_w[u] > 0)
      pos_sum += uint64_t(node_w[u]);
  }
  // the requirement arcs at infinity: severing one strands more
  // weight than keeping every positive node, which the min cut can
  // always afford instead; self loops are satisfied by any choice
  // (u inside forces u inside) and carry nothing
  const uint64_t inf = pos_sum + 1;
  auto eids = graph.edge_range();
  std::vector<uintlen_t> begins(n + 3, 0);
  // ---- the count pass
  for (uintlen_t u = 0; u < n; ++u) {
    if (node_w[u] > 0)
      begins[S + 1]++; // the source feeds the positive node
    else if (node_w[u] < 0)
      begins[u + 1]++; // the negative node drains to the sink
  }
  for (uintlen_t u = 0; u < n; ++u)
    for (auto e : eids[u])
      if (e.to < n && e.to != e.from)
        begins[u + 1]++; // the requirement arc u -> v at infinity
  for (uintlen_t row = 0; row + 1 < begins.size(); ++row)
    begins[row + 1] += begins[row];
  // ---- the fill pass ( rows may fill in any order -- each row ' s
  // cursor owns its own contiguous slots )
  std::vector<uintlen_t> edges(begins[n + 2], 0);
  std::vector<uint64_t> caps(begins[n + 2], 0);
  std::vector<uintlen_t> fill(begins.begin(), begins.end() - 1);
  auto land = [&](uintlen_t row, uintlen_t target, uint64_t cap) noexcept {
    const uintlen_t slot = fill[row]++;
    edges[slot] = target;
    caps[slot] = cap;
  };
  for (uintlen_t u = 0; u < n; ++u) {
    if (node_w[u] > 0)
      land(S, u, uint64_t(node_w[u]));
    else if (node_w[u] < 0)
      land(u, T, uint64_t(-node_w[u]));
  }
  for (uintlen_t u = 0; u < n; ++u)
    for (auto e : eids[u])
      if (e.to < n && e.to != e.from)
        land(u, e.to, inf);
  traversal_result_t<version_v> aug{};
  aug.nodes_index = begins;
  aug.edges = std::move(edges);
  auto cap_of_arc = [it_caps =
                         std::ranges::begin(caps)](uintlen_t arc) noexcept {
    return uint64_t(*(it_caps + intlen_t(arc)));
  };
  auto cut = calculate_st_min_cut_events<version_v>(S, T, aug, cap_of_arc,
                                                    [](uint64_t) noexcept {});
  ret.weight = int64_t(pos_sum) - int64_t(cut.weight);
  for (uintlen_t u = 0; u < n; ++u)
    ret.in_closure[u] = cut.source_side[u] ? 1 : 0;
  return ret;
}

// ---- the range faces --------------------------------------------------------
template <
    version_t version_v = version_t{}, class R,
    usable_range_exact_c<version_v> weights_t,
    std::unsigned_integral weight_t = std::ranges::range_value_t<weights_t>>
MJZ_CX_FN global_min_cut_result_t<version_v, weight_t>
    calculate_global_min_cut_undirected(
        const basic_forest_t<version_v, R> &graph,
        const weights_t &weights) noexcept {
  return calculate_global_min_cut_undirected_events<version_v>(
      graph,
      [it_w = std::ranges::begin(weights)](uintlen_t e) noexcept {
        return weight_t(*(it_w + intlen_t(e)));
      },
      [](weight_t) noexcept {});
}

template <version_t version_v = version_t{}, class R,
          usable_range_exact_c<version_v> caps_t,
          detail::flow_cap_c cap_t = std::ranges::range_value_t<caps_t>>
MJZ_CX_FN global_min_cut_result_t<version_v, cap_t>
    calculate_global_min_cut_directed(const basic_forest_t<version_v, R> &graph,
                                      const caps_t &caps) noexcept {
  return calculate_global_min_cut_directed_events<version_v>(
      graph,
      [it_caps = std::ranges::begin(caps)](uintlen_t e) noexcept {
        return cap_t(*(it_caps + intlen_t(e)));
      },
      [](cap_t) noexcept {});
}

template <version_t version_v = version_t{}, class R,
          usable_range_exact_c<version_v> weights_t,
          std::integral weight_t = std::ranges::range_value_t<weights_t>>
MJZ_CX_FN max_cut_result_t<version_v, weight_t>
    calculate_max_cut_greedy(const basic_forest_t<version_v, R> &graph,
                             const weights_t &weights) noexcept {
  return calculate_max_cut_greedy_events<version_v>(
      graph,
      [it_w = std::ranges::begin(weights)](uintlen_t e) noexcept {
        return weight_t(*(it_w + intlen_t(e)));
      },
      [](uintlen_t) noexcept {});
}

template <
    version_t version_v = version_t{}, class R,
    usable_range_exact_c<version_v> weights_t,
    std::unsigned_integral weight_t = std::ranges::range_value_t<weights_t>>
MJZ_CX_FN gomory_hu_tree_t<version_v, weight_t>
    calculate_gomory_hu_tree(const basic_forest_t<version_v, R> &graph,
                             const weights_t &weights) noexcept {
  return calculate_gomory_hu_tree_events<version_v>(
      graph,
      [it_w = std::ranges::begin(weights)](uintlen_t e) noexcept {
        return weight_t(*(it_w + intlen_t(e)));
      },
      [](uintlen_t, uintlen_t, weight_t) noexcept {});
}

template <version_t version_v = version_t{}, class R,
          usable_range_exact_c<version_v> weights_t>
MJZ_CX_FN max_closure_result_t<version_v>
    calculate_maximum_weight_closure(const basic_forest_t<version_v, R> &graph,
                                     const weights_t &weights) noexcept {
  return calculate_maximum_weight_closure_events<version_v>(
      graph, [it_w = std::ranges::begin(weights)](uintlen_t u) noexcept {
        return int64_t(*(it_w + intlen_t(u)));
      });
}

}; // namespace mjz::graph_ns::opt_ns
#endif // MJZ_SRC_OPT_cut_FILE_
