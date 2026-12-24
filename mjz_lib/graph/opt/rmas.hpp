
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

#ifndef MJZ_SRC_OPT_rmas_FILE_
#define MJZ_SRC_OPT_rmas_FILE_
#include "../csr.hpp"
#include "../dom.hpp"
#include "../scc.hpp"
#include "../toposort.hpp"
#include "flow.hpp"

MJZ_EXPORT
//
namespace mjz::graph_ns::opt_ns {

/* ===== the minimum arc set layer ===========================================
   the least arcs to REMOVE so nothing cycles , and the least to KEEP
   so every path survives . the reachability relation itself is
   reach.hpp ' s contract : the checker answers any pair from ~ O ( V
   + E ) standing bytes ( sketches , dominance intervals , a cache
   rule , a traversal only when they cannot decide ) . this layer
   never materialises that relation a second time -- one query API
   per relation -- it only SPENDS it .
     * the minimum feedback arc set : any digraph , a weight per arc
       , the minimum-weight arcs whose REMOVAL leaves a DAG . exact ,
       and exponential on purpose . a removal set is valid iff some
       order ' s backward arcs all lie inside it ( topologically sort
       what survives ) , so the minimum removal weight equals the
       least BACKWARD weight over the vertex orders , and the held-
       karp sweep over the subsets finds that : f [ S ] = the least
       backward weight among the orders of S , built by choosing S ' s
       first vertex v against f [ S \ v ] plus the weight the rest of
       S pours into v . a self loop is a one-arc cycle , backward
       under every order -- it rides along in the answer outright .
       2^V words and 2^V pool scans -- the exact answer for the small
       and dense ( a loop nest , a hot CFG ) , and the library says so
       instead of a polynomial pretending . ( the classical polynomial
       special case -- reducible flow graphs , Ramachandran ,
       " Finding a minimum feedback arc set in reducible flow graphs "
       , J . Algorithms 9 , 299-313 , 1988 -- is not reproduced as a
       claim ; the sweep below IS the exact-on-every-graph reference ,
       and the reducible engine rides against it . ) the survivors '
       topological order rides home as the certificate .
     * the transitive reduction of a DAG -- the UNIQUE minimum arc set
       with the same reachability ( aho-garey-ullman ) : the
       successors of each node are swept in topological order , and
       an arc u -> v survives iff v is not yet covered by the reach
       accumulated from u ' s earlier successors . parallel arcs
       collapse to the first . the DAG contract is checked ( a cycle
       fails the assert ) .
     * the minimum equivalent arc set of a GENERAL digraph : the
       fewest arcs preserving who-reaches-whom ( the minimum equivalent
       graph ) -- exact between SCCs ( the condensation is a DAG , and
       its transitive reduction is the unique inter-component minimum
       , mapped back to one original arc per condensed arc -- the
       first in input order ) , plus a documented approximation inside
       each SCC ( an in-tree to the component ' s lowest-id member
       unioned with an out-tree from it : 2 * ( | S | - 1 ) arcs worst
       case , at most twice the optimum -- the exact minimum
       equivalent graph is NP-hard there , and the library says so
       instead of pretending ) . the REMOVAL twin -- the least arcs
       whose deletion leaves a DAG -- is the feedback arc set above .
     * cycle nodes : the nodes sitting on some cycle ( SCC size > 1 or
       a self loop ) -- the helper every client of the above ends up
       writing , and the DAG contract checker .
   the conventions . weights are unsigned , per INPUT arc id , and
   every sum accumulates in weight_t ; kept and removed arcs are INPUT
   arc ids , ascending ; everything is a pure function of the CSR
   input . the events faces : the weights arrive as the weight_of_edge
   ( + edge_index ) callback , the removed streams through on_remove (
   + edge_index ) and the kept through on_keep ( + edge_index ) -- the
   range faces at the bottom bind the iterator and dummy the event .
   the flat CSR discipline ( count-then-fill rows , one arena per
   family -- the pool , the preds , the nets , the loops , the loads ,
   the marks ) replaces every jagged container the port carried .   */
// ---- the minimum feedback arc set ------------------------------------------
template <version_t version_v, class weight_t>
struct minimum_feedback_arc_set_result_t {
  std::vector<uintlen_t> removed_arcs{}; // the FAS: INPUT arc ids, ascending
  std::vector<uintlen_t> order{};        // the survivors' topological order
  weight_t total_weight{};               // the minimum the graph must pay
};

template <version_t version_v = version_t{}, class R>
MJZ_CX_FN auto calculate_minimum_feedback_arc_set_events(
    const basic_forest_t<version_v, R> &graph, auto &&weight_of_edge,
    auto &&on_remove) noexcept
  requires requires(uintlen_t edge_index) {
    { weight_of_edge(+edge_index) } noexcept;
    { on_remove(+edge_index) } noexcept;
  }
{
  using weight_t = std::remove_cvref_t<decltype(weight_of_edge(+uintlen_t()))>;
  minimum_feedback_arc_set_result_t<version_v, weight_t> ret{};
  const uintlen_t n = uintlen_t(std::ranges::size(graph.range()));
  const uintlen_t nedges = uintlen_t(std::ranges::size(graph.edges));
  if (!n)
    return ret;
  asserts(n < 26); // the sweep is exact and exponential: 2^V -- the
                   // caller holds the size class, the assert the shift
  auto eids = graph.edge_range(); // row slots -> full arc ids
  auto wof = [&](uintlen_t e) noexcept { return weight_t(weight_of_edge(+e)); };

  // the pool: arcs between DISTINCT nodes, filed under their head --
  // the sweep asks one question per (subset, head): what does the rest
  // of the subset pour into this head. Self loops never enter the pool
  // (their cycle closes without a second node); junk slots are not arcs.
  // ONE flat CSR ( count-then-fill ) -- the per-head jagged lists the
  // port paid are gone .
  std::vector<uintlen_t> pool_begin(n + 1, 0);
  std::vector<char> rm(nedges, 0);
  {
    for (auto eid_row : eids)
      for (auto e : eid_row) {
        asserts(e.index < nedges);
        if (e.to >= n)
          continue; // a junk slot: not an arc
        if (e.to == e.from) {
          rm[e.index] = 1; // a self loop: backward under every order
          ret.total_weight += wof(e.index);
          continue;
        }
        pool_begin[e.to + 1]++;
      }
    for (uintlen_t v = 0; v < n; ++v)
      pool_begin[v + 1] += pool_begin[v];
  }
  std::vector<uintlen_t> pool_src(pool_begin[n], 0);
  std::vector<uintlen_t> pool_edge(pool_begin[n], 0);
  {
    std::vector<uintlen_t> fill(pool_begin.begin(), pool_begin.end() - 1);
    for (auto eid_row : eids)
      for (auto e : eid_row) {
        if (e.to >= n || e.to == e.from)
          continue;
        const uintlen_t slot = fill[e.to]++;
        pool_src[slot] = e.from;
        pool_edge[slot] = e.index;
      }
  }

  // the sweep. f[S] = the least backward weight among the orders of S,
  // counting only the pool arcs with both ends inside S: choosing S's
  // first vertex v demotes every pool arc (u,v) with u still in S to a
  // backward arc, and hands the rest to f[S\v]. f[full] is then the
  // least backward weight over ALL the orders -- the minimum removal
  // weight, by the topo-sort argument above
  const uintlen_t full = uintlen_t(1) << n;
  std::vector<weight_t> f(full, 0);
  std::vector<uintlen_t> choice(full, 0);
  for (uintlen_t S = 1; S < full; ++S) {
    weight_t best = 0;
    uintlen_t arg = 0;
    bool any = false;
    for (uintlen_t v = 0; v < n; ++v) {
      if (!(S & (uintlen_t(1) << v)))
        continue;
      const uintlen_t T = S ^ (uintlen_t(1) << v);
      weight_t cost = f[T];
      for (uintlen_t k = pool_begin[v]; k < pool_begin[v + 1]; ++k)
        if (T & (uintlen_t(1) << pool_src[k]))
          cost += wof(pool_edge[k]);
      if (!any || cost < best) {
        best = cost;
        arg = v;
        any = true;
      }
    }
    asserts(any);
    f[S] = best;
    choice[S] = arg;
  }

  // the certificate: replay the choices front to back -- each pick is
  // the next entry of the survivors' topological order, and every pool
  // arc out of the still-unordered tail into the pick is backward
  {
    uintlen_t S = full - 1;
    while (S) {
      const uintlen_t v = choice[S];
      const uintlen_t T = S ^ (uintlen_t(1) << v);
      for (uintlen_t k = pool_begin[v]; k < pool_begin[v + 1]; ++k)
        if (T & (uintlen_t(1) << pool_src[k])) {
          rm[pool_edge[k]] = 1; // u is ordered AFTER v: the arc runs backward
          ret.total_weight += wof(pool_edge[k]);
        }
      ret.order.push_back(v);
      S = T;
    }
  }
  for (uintlen_t e = 0; e < nedges; ++e)
    if (rm[e]) {
      on_remove(+e);
      ret.removed_arcs.push_back(e); // row-major scan: ascending
    }
  return ret;
}

// ---- the minimum feedback arc set of a REDUCIBLE flow graph ----------------
//
// the polynomial case . the sweep above is exact on every digraph at
// 2^V cost ; on REDUCIBLE flow graphs the answer is polynomial (
// Ramachandran , " Finding a minimum feedback arc set in reducible
// flow graphs " , J . Algorithms 9 , 299-313 , 1988 -- with the min-max
// companion , " A minimax arc theorem for reducible flow graphs " ,
// SIAM J . Disc . Math . 1990 : the minimum feedback arc set weight
// equals the maximum arc-capacity-respecting cycle packing ) , and
// this is that algorithm as the library spells it : a cycle PACKING
// ( the dual witness ) priced to respect the outer loops , then one
// Dinic min cut per natural loop outermost-first , each loop ' s arcs
// priced by the packing loads of the loops inside it .
//
//   * the contract check . a rooted graph ( the root reaching
//     everything ) is reducible iff stripping the arcs u -> v whose
//     target DOMINATES their source leaves a DAG . both directions are
//     constructive : a simple cycle through such a back arc u -> v
//     enters v exactly once , so every cycle member reaches u avoiding
//     v and is therefore dominated by v -- v is an on-cycle header ;
//     while a cycle of the stripped graph would own no on-cycle
//     dominator at all ( its arc into any candidate header would be a
//     dominator back arc , already stripped ) . the check is the
//     function ' s first act ; an irreducible input reports itself in
//     the result and returns empty -- the exact sweep above remains
//     the answer there .
//   * the structure the algorithm rides . every cycle of a reducible
//     graph owns EXACTLY ONE on-cycle header ( two headers on one
//     simple cycle would dominate each other ) , so the cycles
//     partition by header : header h ' s cycles are exactly the h_out
//     -> h_in paths of h ' s region with the header node split in two
//     . the natural loops are laminar ( disjoint or nested ) , every
//     entry to a region targets its header , and an outer cycle
//     crosses an inner region only along header -> ... -> exit
//     TRANSIT paths -- never along the inner loop ' s back arcs (
//     that would revisit the header it already used to enter ) . back
//     arcs are private to their own loop ' s demand ; transit arcs
//     are shared with every enclosing loop , and that sharing is the
//     whole subtlety .
//   * why the naive greedy is wrong , both ways . breaking loop L ' s
//     cycles is a min cut of L ' s split network , but committing
//     each loop ' s ISOLATED min cut -- innermost or outermost first
//     -- fails in both directions and the library can spell both
//     counterexamples . innermost-first : an inner loop of two arcs ,
//     a cheap back arc ( 1 ) and a heavy transit arc ( 10 ) that an
//     outer cycle also crosses , the outer ' s own arcs at 10 -- the
//     isolated inner cut pays the back arc , the outer pays 10 in its
//     tail , the truth pays the transit arc ONCE . outermost-first :
//     the mirrored shape . the fix is the SHARED-CAPACITY view : the
//     two cuts are one ledger .
//   * the packing ( the dual witness ) . pack the cycles loop by loop
//     , INNERMOST FIRST , as flows over the SHARED arc capacities :
//     loop L ' s packing is a max flow h_out -> h_in in L ' s split
//     network over what the inner packings left , and the loads it
//     leaves are the bookkeeping . the decomposition choice matters (
//     a greedy max flow would spend an outer loop ' s transit arc on
//     an inner cycle when a private detour existed ) , so the packing
//     flow is a MIN COST flow : an arc costs the number of ENCLOSING
//     loops whose paths cross it -- the flow prefers the private back
//     arcs and the unshared detours , leaving the contested transit
//     for the loops that have no alternative . by the min-max theorem
//     the packing total is a lower bound on every feedback arc set .
//   * the cuts ( the primal ) . walk the loops OUTERMOST FIRST . at
//     loop L every inner loop ' s cycles are still unbroken and L ' s
//     cycles wade through their regions ; the min cut of L ' s split
//     network breaks all of L ' s cycles at once , and the prices are
//     the packing ' s : an arc e costs w ( e ) minus the packing load
//     the INNER loops of L route over e . the loads are the right
//     ledger where per-arc drops are not : deleting one of two
//     parallel transit arcs reroutes the inner flow ( the drop-based
//     credit undercounts the pair ) , while the LOADS sum to the inner
//     flow value over any cut of it -- the group credit is exact . a
//     fully loaded arc is free to L because the weight L pays for it
//     is paid back by the inner loop ' s own next cut ; the ties this
//     prices ( cut the shared transit now , or pay inside and outside
//     separately ) are the choices of equal total . each committed cut
//     is filtered to the arcs that still lie on some h_out -> h_in
//     path of the region ( free-to-L arcs no cycle of L uses are not
//     spent ) .
//   * the witness . the packing total rides home with the answer : a
//     feasible packing never exceeds any feedback arc set ' s weight (
//     the min-max theorem ) , so it bounds the answer from below , and
//     when the two meet the minimum is proven BY WITNESS -- no
//     exponential reference needed . the packing is greedy (
//     innermost first , the cost steering above ) , so the bound is
//     honest but not always tight ; the exactness of the committed
//     answer itself is what the component fuzzer pins , against the
//     exact sweep ' s 2^V minimum on every seed .
//
// the conventions . same as the sweep : weights unsigned , per INPUT
// arc id , sums in weight_t , removed arcs INPUT ids ascending . the
// root must reach every node ( dominators are the contract ' s
// vocabulary ) ; an irreducible graph reports itself instead of
// pretending .
//
// the params . the *_given_dominators form takes the caller ' s
// immediate-dominator table for this same graph ( upstream dom.hpp ' s
// calculate_dominators_from_entry output shape ) instead of computing
// it -- a caller that already holds idoms ( the compiler ' s An layer
// does ) skips the rebuild ; the 3-arg standalone form builds the table
// inline and forwards . same result either way , byte for byte : the
// component fuzzer pins the two forms against each other and the
// exact sweep .
template <version_t version_v, class weight_t> struct reducible_fas_result_t {
  std::vector<uintlen_t> removed_arcs{}; // the FAS: INPUT arc ids, ascending
  std::vector<uintlen_t> order{};        // the survivors' topological order
  weight_t total_weight{};               // the minimum the graph must pay
  weight_t packing_weight{}; // the dual witness: <= every FAS's weight
  bool reducible{};          // the contract check's verdict
};

// the preds forest every piece below wants : ONE flat count-then-fill
// CSR , the junk guard kept ( the transpose kernels index rows by
// target -- junk targets must not ) . the make_inverse_to_normal_bij kernel is
// the same shape for sanitized graphs ; the guard is this one ' s price .
namespace detail {
template <version_t version_v = version_t{}, class R>
MJZ_CX_FN traversal_result_t<version_v>
    make_guarded_preds_(const basic_forest_t<version_v, R> &graph) noexcept {
  const uintlen_t n = uintlen_t(std::ranges::size(graph.range()));
  auto rows = graph.range();
  traversal_result_t<version_v> preds{};
  preds.nodes_index.assign(n + 1, 0);
  for (uintlen_t u = 0; u < n; ++u)
    for (uintlen_t v : rows[u])
      if (v < n)
        preds.nodes_index[v + 1]++;
  for (uintlen_t v = 0; v < n; ++v)
    preds.nodes_index[v + 1] += preds.nodes_index[v];
  preds.edges.assign(preds.nodes_index[n], 0);
  std::vector<uintlen_t> fill(preds.nodes_index.begin(),
                              preds.nodes_index.end() - 1);
  for (uintlen_t u = 0; u < n; ++u)
    for (uintlen_t v : rows[u])
      if (v < n)
        preds.edges[fill[v]++] = u;
  return preds;
}

// the forward forest the dominator call wants : the guarded forward
// rows ( the junk targets dropped , the per-row order kept ) -- the
// standalone sibling 's dom call must not feed the raw rows ( a junk
// target reads the dom kernel 's spans out of range , the 543a209
// bounds lanes caught the dormant OOB ) . the builder keeps the
// forest 's OWN row convention ( nodes_index . size ( ) == n , the
// last row ends at the edge count -- make_guarded_preds_ 's n+1
// phantom row is the transpose 's harmless quirk , the FORWARD count
// IS the dom kernel 's total_node_count )
template <version_t version_v = version_t{}, class R>
MJZ_CX_FN traversal_result_t<version_v>
    make_guarded_forward_(const basic_forest_t<version_v, R> &graph) noexcept {
  const uintlen_t n = uintlen_t(std::ranges::size(graph.range()));
  auto rows = graph.range();
  std::vector<uintlen_t> count(n + 1, 0);
  for (uintlen_t u = 0; u < n; ++u)
    for (uintlen_t v : rows[u])
      if (v < n)
        count[u + 1]++;
  for (uintlen_t u = 0; u < n; ++u)
    count[u + 1] += count[u];
  traversal_result_t<version_v> fwd{};
  fwd.nodes_index.assign(count.begin(), count.begin() + intlen_t(n));
  fwd.edges.assign(count[n], 0);
  std::vector<uintlen_t> fill(count.begin(), count.begin() + intlen_t(n));
  for (uintlen_t u = 0; u < n; ++u)
    for (uintlen_t v : rows[u])
      if (v < n)
        fwd.edges[fill[u]++] = v;
  return fwd;
}
} // namespace detail

template <version_t version_v = version_t{}, class R>
MJZ_CX_FN auto
    calculate_minimum_feedback_arc_set_reducible_given_dominators_events(
        uintlen_t root, const basic_forest_t<version_v, R> &graph,
        auto &&weight_of_edge, const std::vector<uintlen_t> &idoms,
        auto &&on_remove) noexcept
  requires requires(uintlen_t edge_index) {
    { weight_of_edge(+edge_index) } noexcept;
    { on_remove(+edge_index) } noexcept;
  }
{
  using weight_t = std::remove_cvref_t<decltype(weight_of_edge(+uintlen_t()))>;
  reducible_fas_result_t<version_v, weight_t> ret{};
  const uintlen_t n = uintlen_t(std::ranges::size(graph.range()));
  const uintlen_t nedges = uintlen_t(std::ranges::size(graph.edges));
  ret.reducible = true;
  if (!n)
    return ret;
  asserts(root < n);
  auto rows = graph.range();      // row slots -> TARGETS
  auto eids = graph.edge_range(); // row slots -> full arc ids
  auto wof = [&](uintlen_t e) noexcept { return weight_t(weight_of_edge(+e)); };

  // ---- the arc table, the predecessors, the self loops ----------------
  std::vector<uintlen_t> from_of(nedges, uintlen_t(-1));
  std::vector<char> live(nedges, 1);
  std::vector<char> rm(nedges, 0);
  for (auto eid_row : eids)
    for (auto e : eid_row) {
      asserts(e.index < nedges);
      from_of[e.index] = e.from;
      if (e.to >= n)
        continue;           // a junk slot: not an arc
      if (e.to == e.from) { // a one-arc cycle: backward under every order
        rm[e.index] = 1;
        live[e.index] = 0; // and gone from every later network
      }
    }
  // the preds forest : the flat guarded CSR ( the transpose kernels
  // above ) -- the jagged preds the port paid are gone
  const traversal_result_t<version_v> preds =
      detail::make_guarded_preds_<version_v>(graph);
  // the root-reaches-everything contract (dominators are the
  // vocabulary; the assert is the library's say-so)
  {
    std::vector<char> seen(n, 0);
    std::vector<uintlen_t> stack{root};
    seen[root] = 1;
    while (!stack.empty()) {
      const uintlen_t u = stack.back();
      stack.pop_back();
      for (uintlen_t v : rows[u])
        if (v < n && !seen[v]) {
          seen[v] = 1;
          stack.push_back(v);
        }
    }
    for (uintlen_t u = 0; u < n; ++u)
      asserts(seen[u]);
  }

  // ---- the dominance query, the reducibility check -------------------
  // (idoms arrived as a param -- the standalone form's wrapper builds
  // it with calculate_dominators_from_entry over the same preds scan;
  // only the chain walks below consume it, never the interval table)
  asserts(uintlen_t(std::ranges::size(idoms)) == n);
  auto dominates = [&](uintlen_t a, uintlen_t b) noexcept -> bool {
    // a dominates b iff a sits on b's idom chain (the chain walk;
    // the interval table is the bulk answer, this is the small one)
    for (uintlen_t x = idoms[b];; x = idoms[x]) {
      if (x == a)
        return true;
      if (x == uintlen_t(-1) || x == root || idoms[x] == x)
        return false;
    }
  };
  {
    // the stripped walk runs INLINE over the rows ( the dominator
    // back arcs skipped on sight -- the jagged stripped copy the port
    // paid is gone ) : indeg over the kept arcs , Kahn over the same
    // walk , a cycle among the survivors is the irreducible verdict
    std::vector<uintlen_t> indeg(n, 0);
    for (uintlen_t u = 0; u < n; ++u) {
      for (auto e : eids[u]) {
        if (e.to >= n || e.to == u)
          continue;
        if (dominates(e.to, u))
          continue; // a dominator back arc: the loops' seed
        indeg[e.to]++;
      }
    }
    std::vector<uintlen_t> queue{};
    for (uintlen_t u = 0; u < n; ++u)
      if (!indeg[u])
        queue.push_back(u);
    for (uintlen_t qh = 0; qh < queue.size(); ++qh)
      for (auto e : eids[queue[qh]]) {
        if (e.to >= n || e.to == queue[qh])
          continue;
        if (dominates(e.to, queue[qh]))
          continue;
        if (!--indeg[e.to])
          queue.push_back(e.to);
      }
    if (queue.size() != n) { // a cycle survived the strip: the
      // input is not this contract's; say so, answer nothing
      ret.reducible = false;
      ret.removed_arcs.clear();
      ret.order.clear();
      ret.total_weight = weight_t();
      ret.packing_weight = weight_t();
      return ret;
    }
  }

  // ---- the natural loops: one region per header, the union over the
  // header's back arcs -- the reverse flood from the back arc tails
  // that never crosses the header ( the loop layer's contract spelled
  // inline; the loop layer's own API speaks dominance intervals ) .
  // the regions ride ONE flat CSR ( loop_begin + loop_members ) .
  std::vector<uintlen_t> loop_begin{};
  std::vector<uintlen_t> loop_members{};
  {
    std::vector<uintlen_t> headers{}; // ascending, deduplicated
    for (uintlen_t e = 0; e < nedges; ++e) {
      const uintlen_t u = from_of[e], v = graph.get_edge_to(e);
      if (u < n && v < n && u != v && dominates(v, u))
        headers.push_back(v);
    }
    std::ranges::sort(headers);
    headers.erase(std::unique(headers.begin(), headers.end()), headers.end());
    loop_begin.push_back(0);
    for (uintlen_t h : headers) {
      std::vector<char> in(n, 0);
      std::vector<uintlen_t> stack{};
      in[h] = 1;
      for (uintlen_t e = 0; e < nedges; ++e) { // seed the back arc tails
        const uintlen_t u = from_of[e], v = graph.get_edge_to(e);
        if (u < n && v < n && u != v && v == h && dominates(h, u) && !in[u]) {
          in[u] = 1;
          stack.push_back(u);
        }
      }
      while (!stack.empty()) { // who reaches a tail without the header
        const uintlen_t u = stack.back();
        stack.pop_back();
        for (uintlen_t v : preds.range()[u])
          if (!in[v]) {
            in[v] = 1;
            stack.push_back(v);
          }
      }
      for (uintlen_t u = 0; u < n; ++u)
        if (in[u])
          loop_members.push_back(u); // ascending, the header included
      loop_begin.push_back(uintlen_t(loop_members.size()));
    }
  }
  const uintlen_t nloops = uintlen_t(loop_begin.size() - 1);
  auto loop_size = [&](uintlen_t i) noexcept {
    return loop_begin[i + 1] - loop_begin[i];
  };
  auto loop_header = [&](uintlen_t i) noexcept {
    return loop_members[loop_begin[i]];
  };
  if (!nloops) { // a DAG plus self loops: Kahn alone is the answer
    std::vector<uintlen_t> indeg(n, 0);
    for (auto eid_row : eids)
      for (auto e : eid_row)
        if (live[e.index] && e.to < n)
          indeg[e.to]++;
    std::vector<uintlen_t> queue{};
    for (uintlen_t u = 0; u < n; ++u)
      if (!indeg[u])
        queue.push_back(u);
    for (uintlen_t qh = 0; qh < queue.size(); ++qh) {
      const uintlen_t u = queue[qh];
      for (auto e : eids[u])
        if (live[e.index] && e.to < n && !--indeg[e.to])
          queue.push_back(e.to);
    }
    asserts(queue.size() == n);
    ret.order = std::move(queue);
    for (uintlen_t e = 0; e < nedges; ++e)
      if (rm[e]) {
        on_remove(+e);
        ret.removed_arcs.push_back(e); // the row scan: ascending
        ret.total_weight += wof(e);
      }
    return ret;
  }

  // ---- the region lattice: the marks, the per-node deepest region,
  // and the region tree. Laminarity makes header containment the
  // whole nesting test (an inner region can never contain an outer
  // header: two headers on one cycle would dominate each other).
  // the marks ride ONE flat nloops x n row .
  std::vector<char> mark(uintlen_t(nloops) * n, 0);
  std::vector<uintlen_t> region_of(n, uintlen_t(-1)); // the DEEPEST region
  for (uintlen_t i = 0; i < nloops; ++i)
    for (uintlen_t k = loop_begin[i]; k < loop_begin[i + 1]; ++k)
      mark[uintlen_t(i) * n + loop_members[k]] = 1;
  {
    std::vector<uintlen_t> by_size(nloops, 0);
    for (uintlen_t i = 0; i < nloops; ++i)
      by_size[i] = i;
    std::ranges::sort(by_size, std::ranges::less{},
                      [&](uintlen_t i) { return loop_size(i); });
    for (uintlen_t k = nloops; k--;) // the smallest regions claim last
      for (uintlen_t k2 = loop_begin[by_size[k]];
           k2 < loop_begin[by_size[k] + 1]; ++k2)
        region_of[loop_members[k2]] = by_size[k];
  }
  std::vector<uintlen_t> parent_loop(nloops, uintlen_t(-1));
  for (uintlen_t i = 0; i < nloops; ++i) {
    const uintlen_t h = loop_header(i); // the header: the region's first
    uintlen_t best = uintlen_t(-1);
    for (uintlen_t j = 0; j < nloops; ++j)
      if (j != i && mark[uintlen_t(j) * n + h] &&
          (best == uintlen_t(-1) || loop_size(j) < loop_size(best)))
        best = j;
    parent_loop[i] = best;
  }
  // the children ride ONE flat CSR ( count-then-fill , ascending --
  // deterministic )
  std::vector<uintlen_t> child_begin(nloops + 1, 0);
  for (uintlen_t i = 0; i < nloops; ++i)
    if (parent_loop[i] != uintlen_t(-1))
      child_begin[parent_loop[i] + 1]++;
  for (uintlen_t i = 0; i < nloops; ++i)
    child_begin[i + 1] += child_begin[i];
  std::vector<uintlen_t> child_of(child_begin[nloops], 0);
  {
    std::vector<uintlen_t> fill(child_begin.begin(), child_begin.end() - 1);
    for (uintlen_t i = 0; i < nloops; ++i)
      if (parent_loop[i] != uintlen_t(-1))
        child_of[fill[parent_loop[i]]++] = i; // ascending: deterministic
  }

  // ---- the split network of a region (the members keep their ids,
  // the header gains h_out -- arcs out of the header leave it -- and
  // h_in -- arcs into the header arrive there; skip_edge carves one
  // arc out for probes). The net rides ONE flat CSR : the row starts ,
  // the ends table and the input-edge table are the row-major
  // flattening make_basic_forest produces -- the jagged buckets the
  // port paid are gone .
  auto member_id_of = [&](uintlen_t i) noexcept {
    std::vector<uintlen_t> member_id(n, uintlen_t(-1));
    const uintlen_t k = loop_size(i);
    for (uintlen_t idx = 0; idx < k; ++idx)
      member_id[loop_members[loop_begin[i] + idx]] = idx; // members 0..k-1
    return member_id;
  };
  struct net_t {
    uintlen_t node_count{};
    uintlen_t h_out{};
    uintlen_t h_in{};
    traversal_result_t<version_v> forest{};           // the flat CSR itself
    std::vector<pair_t<uintlen_t, uintlen_t>> ends{}; // net edge -> (from,to)
    std::vector<uintlen_t> edge_of{};                 // net edge -> INPUT id
  };
  auto build_network = [&](uintlen_t i, uintlen_t skip_edge) noexcept {
    net_t net{};
    const uintlen_t k = loop_size(i);
    const uintlen_t header = loop_header(i);
    const auto member_id = member_id_of(i);
    net.node_count = k + 2;
    net.h_out = k;
    net.h_in = k + 1;
    // ---- the count pass : every member arc lands one slot in its
    // net-node ' s row ( the header ' s out-arcs at h_out , the
    // into-header arcs at h_in )
    std::vector<uintlen_t> begins(net.node_count + 1, 0);
    for (uintlen_t k2 = loop_begin[i]; k2 < loop_begin[i + 1]; ++k2) {
      const uintlen_t u = loop_members[k2];
      for (auto e : eids[u]) {
        if (!live[e.index] || e.index == skip_edge)
          continue;
        if (e.to >= n || member_id[e.to] == uintlen_t(-1))
          continue; // junk or outside the region
        const uintlen_t fu = u == header ? net.h_out : member_id[u];
        begins[fu + 1]++;
      }
    }
    for (uintlen_t f = 0; f < net.node_count; ++f)
      begins[f + 1] += begins[f];
    // ---- the fill pass : row-major slots , the member order then the
    // edge order ( the bucket discipline of the port , kept )
    net.ends.assign(begins[net.node_count], pair_t<uintlen_t, uintlen_t>{});
    net.edge_of.assign(begins[net.node_count], 0);
    net.forest.nodes_index = begins;
    net.forest.edges.assign(begins[net.node_count], 0);
    {
      std::vector<uintlen_t> fill(begins.begin(), begins.end() - 1);
      for (uintlen_t k2 = loop_begin[i]; k2 < loop_begin[i + 1]; ++k2) {
        const uintlen_t u = loop_members[k2];
        for (auto e : eids[u]) {
          if (!live[e.index] || e.index == skip_edge)
            continue;
          if (e.to >= n || member_id[e.to] == uintlen_t(-1))
            continue;
          const uintlen_t fu = u == header ? net.h_out : member_id[u];
          const uintlen_t tv = e.to == header ? net.h_in : member_id[e.to];
          const uintlen_t slot = fill[fu]++;
          net.forest.edges[slot] = tv;
          net.ends[slot] = pair_t<uintlen_t, uintlen_t>{fu, tv};
          net.edge_of[slot] = e.index;
        }
      }
    }
    return net;
  };
  // the forward/backward sweep pair over a network: the nodes an
  // h_out walk reaches / the nodes that reach h_in -- together they
  // pick the arcs ON SOME header path (the only arcs a flow can
  // route, the only ones a cut needs). the reverse adjacency rides
  // ONE flat count-then-fill CSR too .
  auto net_paths = [&](const net_t &net) noexcept {
    std::vector<char> fwd(net.node_count, 0), bwd(net.node_count, 0);
    std::vector<uintlen_t> stack{net.h_out};
    fwd[net.h_out] = 1;
    while (!stack.empty()) {
      const uintlen_t u = stack.back();
      stack.pop_back();
      for (uintlen_t v : net.forest.range()[u])
        if (!fwd[v]) {
          fwd[v] = 1;
          stack.push_back(v);
        }
    }
    std::vector<uintlen_t> radj_begin(net.node_count + 1, 0);
    for (const auto &[fu, tv] : net.ends)
      radj_begin[tv + 1]++;
    for (uintlen_t f = 0; f < net.node_count; ++f)
      radj_begin[f + 1] += radj_begin[f];
    std::vector<uintlen_t> radj(radj_begin[net.node_count], 0);
    {
      std::vector<uintlen_t> fill(radj_begin.begin(), radj_begin.end() - 1);
      for (const auto &[fu, tv] : net.ends)
        radj[fill[tv]++] = fu;
    }
    stack = {net.h_in};
    bwd[net.h_in] = 1;
    while (!stack.empty()) {
      const uintlen_t u = stack.back();
      stack.pop_back();
      for (uintlen_t k = radj_begin[u]; k < radj_begin[u + 1]; ++k)
        if (!bwd[radj[k]]) {
          bwd[radj[k]] = 1;
          stack.push_back(radj[k]);
        }
    }
    return pair_t<std::vector<char>, std::vector<char>>{std::move(fwd),
                                                        std::move(bwd)};
  };

  // ---- the loop order: outermost first (region size descending, the
  // header ascending on ties -- disjoint regions are order-free); the
  // packing below walks it reversed
  std::vector<uintlen_t> walk(nloops, 0);
  for (uintlen_t i = 0; i < nloops; ++i)
    walk[i] = i;
  std::ranges::sort(walk, [&](uintlen_t a, uintlen_t b) noexcept {
    if (loop_size(a) != loop_size(b))
      return loop_size(a) > loop_size(b);
    return loop_header(a) < loop_header(b);
  });

  // ---- THE PACKING: the cycles of every loop, innermost first, as
  // min-cost flows over the SHARED capacities -- an arc costs the
  // number of ENCLOSING loops whose header paths cross it (the flow
  // spends the private arcs first and saves the contested transit
  // for the loops with no alternative), and each loop's loads ride
  // home as the discount ledger for the enclosing cut . the loads
  // ride ONE flat CSR ( load_begin + load_edge + load_amount ) .
  std::vector<uintlen_t> load_begin(nloops + 1, 0);
  std::vector<uintlen_t> load_edge{};
  std::vector<weight_t> load_amount{};
  {
    std::vector<weight_t> used(nedges, weight_t());
    // the relevance: for every loop, the arcs its header paths cross
    std::vector<char> on_path(uintlen_t(nloops) * nedges, 0);
    for (uintlen_t turn = 0; turn < nloops; ++turn) {
      const uintlen_t i = walk[turn];
      const auto net = build_network(i, uintlen_t(-1));
      const auto [fwd, bwd] = net_paths(net);
      for (uintlen_t k = 0; k < net.edge_of.size(); ++k)
        if (fwd[net.ends[k].first] && bwd[net.ends[k].second])
          on_path[uintlen_t(i) * nedges + net.edge_of[k]] = 1;
    }
    // ---- the count pass ( the loads per loop are unknown until the
    // flows run -- size the CSR after the packings , the pairs walk
    // a local row first )
    std::vector<std::vector<pair_t<uintlen_t, weight_t>>> loads_raw(nloops);
    for (uintlen_t turn = nloops; turn-- > 0;) { // innermost first
      const uintlen_t i = walk[turn];
      const auto net = build_network(i, uintlen_t(-1));
      std::vector<weight_t> caps{}, costs{};
      caps.reserve(net.edge_of.size());
      costs.reserve(net.edge_of.size());
      for (uintlen_t k = 0; k < net.edge_of.size(); ++k) {
        const uintlen_t e = net.edge_of[k];
        caps.push_back(
            weight_t(wof(e) - (used[e] < wof(e) ? used[e] : wof(e))));
        // the price: how many ENCLOSING loops' paths cross this arc
        uintlen_t cost = 0;
        for (uintlen_t p = parent_loop[i]; p != uintlen_t(-1);
             p = parent_loop[p])
          if (on_path[uintlen_t(p) * nedges + e])
            ++cost;
        costs.push_back(weight_t(cost));
      }
      const auto flow = calculate_min_cost_flow<version_v>(
          net.h_out, net.h_in, net.forest, caps, costs);
      ret.packing_weight += weight_t(flow.flow);
      for (uintlen_t k = 0; k < net.edge_of.size(); ++k) {
        const uintlen_t e = net.edge_of[k];
        const weight_t f = flow.edge_flow[k];
        if (f) {
          loads_raw[i].push_back(pair_t<uintlen_t, weight_t>{e, f});
          used[e] += f;
        }
      }
    }
    // ---- the fill pass : the local rows into ONE flat CSR
    for (uintlen_t i = 0; i < nloops; ++i)
      load_begin[i + 1] = uintlen_t(loads_raw[i].size());
    for (uintlen_t i = 0; i < nloops; ++i)
      load_begin[i + 1] += load_begin[i];
    load_edge.assign(load_begin[nloops], 0);
    load_amount.assign(load_begin[nloops], weight_t());
    for (uintlen_t i = 0; i < nloops; ++i)
      for (uintlen_t k = 0; k < loads_raw[i].size(); ++k) {
        load_edge[load_begin[i] + k] = loads_raw[i][k].first;
        load_amount[load_begin[i] + k] = loads_raw[i][k].second;
      }
  }

  // ---- THE CUTS: outermost first, each loop's arcs priced by the
  // packing loads of its proper inner loops (the loads sum to the
  // inner flow over any of its cuts -- the group credit is exact,
  // where per-arc drop credits undercount the rerouted parallel
  // pairs), the committed cut filtered to the arcs still on some
  // header path (a free arc no cycle of the loop uses is not spent)
  std::vector<weight_t> disc(nedges, weight_t());
  std::vector<uintlen_t> touched{};
  for (uintlen_t turn = 0; turn < nloops; ++turn) {
    const uintlen_t i = walk[turn];
    // the inner packing loads, summed per arc (static: the packing
    // ran on the whole graph before any cut)
    for (uintlen_t e : touched)
      disc[e] = weight_t();
    touched.clear();
    {
      std::vector<uintlen_t> stack{i};
      while (!stack.empty()) {
        const uintlen_t j = stack.back();
        stack.pop_back();
        for (uintlen_t k = child_begin[j]; k < child_begin[j + 1]; ++k) {
          const uintlen_t c = child_of[k];
          for (uintlen_t k2 = load_begin[c]; k2 < load_begin[c + 1]; ++k2) {
            const uintlen_t e = load_edge[k2];
            if (!disc[e])
              touched.push_back(e);
            disc[e] += load_amount[k2];
          }
          stack.push_back(c);
        }
      }
    }
    const auto net = build_network(i, uintlen_t(-1));
    std::vector<weight_t> caps{};
    caps.reserve(net.edge_of.size());
    for (uintlen_t k = 0; k < net.edge_of.size(); ++k) {
      const uintlen_t e = net.edge_of[k];
      const weight_t d = disc[e] < wof(e) ? disc[e] : wof(e);
      caps.push_back(weight_t(wof(e) - d));
    }
    const auto flow = calculate_maximum_flow<version_v>(net.h_out, net.h_in,
                                                        net.forest, caps);
    const auto [fwd, bwd] = net_paths(net);
    std::vector<uintlen_t> commit{};
    for (uintlen_t k = 0; k < net.edge_of.size(); ++k) {
      const auto &[fu, tv] = net.ends[k];
      if (flow.cut_side[fu] && !flow.cut_side[tv] && fwd[fu] && bwd[tv])
        commit.push_back(net.edge_of[k]);
    }
    std::ranges::sort(commit);
    for (uintlen_t e : commit) {
      asserts(live[e]);
      live[e] = 0;
      rm[e] = 1;
    }
  }

  // ---- the certificate: the survivors' topological order (Kahn; a
  // cycle among them would be a broken cut and the assert says so)
  {
    std::vector<uintlen_t> indeg(n, 0);
    for (auto eid_row : eids)
      for (auto e : eid_row)
        if (live[e.index] && e.to < n)
          indeg[e.to]++;
    std::vector<uintlen_t> queue{};
    for (uintlen_t u = 0; u < n; ++u)
      if (!indeg[u])
        queue.push_back(u);
    for (uintlen_t qh = 0; qh < queue.size(); ++qh) {
      const uintlen_t u = queue[qh];
      for (auto e : eids[u])
        if (live[e.index] && e.to < n && !--indeg[e.to])
          queue.push_back(e.to);
    }
    asserts(queue.size() == n);
    ret.order = std::move(queue);
  }
  for (uintlen_t e = 0; e < nedges; ++e)
    if (rm[e]) {
      on_remove(+e);
      ret.removed_arcs.push_back(e); // the row scan: ascending
      ret.total_weight += wof(e);    // the self loops and the cuts, once
    }
  return ret;
}

// the standalone sibling: builds the immediate-dominator table the
// kernel wants (the flat guarded preds CSR -- the same transpose the
// kernel itself uses; the kernel's preds is exactly this one) then
// upstream's dom kernel) and forwards. A caller that already holds
// idoms for this graph (the compiler's An layer does) calls the
// *_given_dominators form directly and skips the rebuild; the
// component fuzzer pins the two forms equal.
template <version_t version_v = version_t{}, class R>
MJZ_CX_FN auto calculate_minimum_feedback_arc_set_reducible_events(
    uintlen_t root, const basic_forest_t<version_v, R> &graph,
    auto &&weight_of_edge, auto &&on_remove) noexcept
  requires requires(uintlen_t edge_index) {
    { weight_of_edge(+edge_index) } noexcept;
    { on_remove(+edge_index) } noexcept;
  }
{
  const uintlen_t n = uintlen_t(std::ranges::size(graph.range()));
  if (!n)
    return calculate_minimum_feedback_arc_set_reducible_given_dominators_events<
        version_v>(root, graph, weight_of_edge, std::vector<uintlen_t>{},
                   on_remove);
  const traversal_result_t<version_v> preds =
      detail::make_guarded_preds_<version_v>(graph);
  const traversal_result_t<version_v> fwd =
      detail::make_guarded_forward_<version_v>(graph);
  const auto idoms =
      calculate_dominators_from_entry<version_v>(root, fwd, preds);
  return calculate_minimum_feedback_arc_set_reducible_given_dominators_events<
      version_v>(root, graph, weight_of_edge, idoms, on_remove);
}

// ---- cycle nodes ( and the DAG contract checker ) --------------------------
template <version_t version_v = version_t{}, class R>
MJZ_CX_FN std::vector<char>
    calculate_cycle_nodes(const basic_forest_t<version_v, R> &graph) noexcept {
  const uintlen_t n = uintlen_t(std::ranges::size(graph.range()));
  std::vector<char> cyc(n, 0);
  const auto scc = calculate_strongly_connected_components<version_v>(graph);
  for (auto &&row : scc.range()) {
    if (std::ranges::size(row) > 1)
      for (uintlen_t u : row)
        cyc[u] = 1;
  }
  auto rows = graph.range();
  for (uintlen_t u = 0; u < n; ++u)
    for (uintlen_t v : rows[u])
      if (v == u)
        cyc[u] = 1;
  return cyc;
}

// ---- the transitive reduction of a DAG -------------------------------------
template <version_t version_v = version_t{}>
struct transitive_reduction_result_t {
  std::vector<uintlen_t> keep_edges{}; // surviving INPUT arc ids
};

template <version_t version_v = version_t{}, class R>
MJZ_CX_FN transitive_reduction_result_t<version_v>
    calculate_transitive_reduction_dag_events(
        const basic_forest_t<version_v, R> &graph, auto &&on_keep) noexcept
  requires requires(uintlen_t edge_index) {
    { on_keep(+edge_index) } noexcept;
  }
{
  transitive_reduction_result_t<version_v> ret{};
  const uintlen_t n = uintlen_t(std::ranges::size(graph.range()));
  const uintlen_t nedges = uintlen_t(std::ranges::size(graph.edges));
  if (!n)
    return ret;
  // the DAG contract: no node sits on a cycle
  {
    const auto cyc = calculate_cycle_nodes<version_v>(graph);
    for (uintlen_t u = 0; u < n; ++u)
      asserts(!cyc[u]);
  }
  auto edge_ids = graph.index_range(); // arc ids
  const uintlen_t words = (n + 63) / 64;
  std::vector<uint64_t> reach(uintlen_t(n) * words, 0);
  auto set_bit = [&](uintlen_t u, uintlen_t v) noexcept {
    reach[uintlen_t(u) * words + (v >> 6)] |= uint64_t(1) << uint32_t(v & 63);
  };
  auto test_bit = [&](uintlen_t u, uintlen_t v) noexcept -> bool {
    return (reach[uintlen_t(u) * words + (v >> 6)] >> uint32_t(v & 63)) &
           uint64_t(1);
  };
  // per-node reach, descending topological order (the wave numbers of
  // the acyclic sequenced-components kernel; a node's successors all
  // carry strictly larger waves)
  const auto [waves, wave_count] =
      calculate_acyclic_graph_sequenced_components<version_v>(graph);
  std::vector<uintlen_t> order(n, 0);
  for (uintlen_t u = 0; u < n; ++u)
    order[u] = u;
  std::ranges::sort(order, std::ranges::greater{},
                    [&](uintlen_t u) { return uintlen_t(waves[u]); });
  for (uintlen_t u : order) {
    // the successors in ASCENDING wave order (a sibling that can
    // reach another sibling is swept first), ties by arc id
    auto target = [&](uintlen_t e) noexcept {
      return uintlen_t(*(std::ranges::begin(graph.edges) + intlen_t(e)));
    };
    std::vector<uintlen_t> arcs{};
    for (uintlen_t e : edge_ids[u])
      if (e < nedges && target(e) < n) // junk arc id / junk target
        arcs.push_back(e);
    std::ranges::sort(arcs, std::ranges::less{}, [&](uintlen_t e) noexcept {
      return pair_t<uintlen_t, uintlen_t>{uintlen_t(waves[target(e)]), e};
    });
    for (uintlen_t e : arcs) {
      const uintlen_t v = target(e);
      if (test_bit(u, v))
        continue; // covered by an earlier sibling: redundant arc
      set_bit(u, v);
      for (uintlen_t w = 0; w < words; ++w)
        reach[uintlen_t(u) * words + w] |= reach[uintlen_t(v) * words + w];
      ret.keep_edges.push_back(e);
    }
  }
  std::ranges::sort(ret.keep_edges);
  for (uintlen_t e : ret.keep_edges)
    on_keep(+e);
  return ret;
}

// ---- the minimum equivalent arc set ( general digraphs ) -------------------
template <version_t version_v = version_t{}>
struct minimum_equivalent_arc_set_result_t {
  std::vector<uintlen_t> keep_edges{}; // the surviving INPUT arc ids
  // honesty labels: exact between components, an approximation inside
  // (the true minimum equivalent graph is NP-hard)
  uintlen_t scc_count{};
  uintlen_t approx_scc_arcs{};
};

// forward : the exact inter-component pass below rides the plain
// TR face defined at the file 's tail ( a same-file dependent call --
// the explicit declaration keeps it off the ADL crutch ) .
template <version_t version_v = version_t{}, class R>
MJZ_CX_FN transitive_reduction_result_t<version_v>
    calculate_transitive_reduction_dag(
        const basic_forest_t<version_v, R> &graph) noexcept;

template <version_t version_v = version_t{}, class R>
MJZ_CX_FN minimum_equivalent_arc_set_result_t<version_v>
    calculate_minimum_equivalent_arc_set_events(
        const basic_forest_t<version_v, R> &graph, auto &&on_keep) noexcept
  requires requires(uintlen_t edge_index) {
    { on_keep(+edge_index) } noexcept;
  }
{
  minimum_equivalent_arc_set_result_t<version_v> ret{};
  const uintlen_t n = uintlen_t(std::ranges::size(graph.range()));
  const uintlen_t nedges = uintlen_t(std::ranges::size(graph.edges));
  if (!n)
    return ret;
  auto eids = graph.edge_range(); // full arc ids
  // ---- the condensation, de-paralleled and row-sorted : ONE flat
  // count-then-fill CSR ( the seen table rides one flat ncomp^2 row
  // -- the jagged uniq the port paid is gone )
  const auto scc = calculate_strongly_connected_components<version_v>(graph);
  std::vector<uintlen_t> comp_of(n, uintlen_t(-1));
  node_to_scc_map<version_v>(comp_of, scc);
  const uintlen_t ncomp = uintlen_t(std::ranges::size(scc.range()));
  ret.scc_count = ncomp;
  std::vector<char> seen(uintlen_t(ncomp) * ncomp, 0);
  std::vector<uintlen_t> cond_begin(ncomp + 1, 0);
  {
    // ---- the count pass
    for (uintlen_t u = 0; u < n; ++u) {
      for (auto e : eids[u]) {
        if (e.from >= n || e.to >= n)
          continue; // junk endpoints ( the family 's v >= n guard )
        const uintlen_t cu = comp_of[e.from], cv = comp_of[e.to];
        if (cu == cv)
          continue;
        if (!seen[uintlen_t(cu) * ncomp + cv]) {
          seen[uintlen_t(cu) * ncomp + cv] = 1;
          cond_begin[cu + 1]++;
        }
      }
    }
    for (uintlen_t c = 0; c < ncomp; ++c)
      cond_begin[c + 1] += cond_begin[c];
  }
  traversal_result_t<version_v> condensed{};
  {
    // ---- the fill pass ( the dedup marks clear and re-mark -- the
    // same guard walks both passes : the junk-endpoint skip and the
    // dedup mark )
    std::ranges::fill(seen, 0);
    condensed.nodes_index = cond_begin;
    condensed.edges.assign(cond_begin[ncomp], 0);
    std::vector<uintlen_t> fill(cond_begin.begin(), cond_begin.end() - 1);
    for (uintlen_t u = 0; u < n; ++u) {
      for (auto e : eids[u]) {
        if (e.from >= n || e.to >= n)
          continue; // junk endpoints ( the family 's v >= n guard )
        const uintlen_t cu = comp_of[e.from], cv = comp_of[e.to];
        if (cu == cv)
          continue;
        if (!seen[uintlen_t(cu) * ncomp + cv]) {
          seen[uintlen_t(cu) * ncomp + cv] = 1;
          condensed.edges[fill[cu]++] = cv;
        }
      }
    }
    // each row ascending ( the sorted-rows discipline the port kept ) .
    // range ( ) is const-only ( the forest face hands out const rows ) ,
    // so the row sort rides the mutable span directly .
    for (uintlen_t c = 0; c < ncomp; ++c)
      std::ranges::sort(
          std::span(condensed.edges)
              .subspan(condensed.nodes_index[c], condensed.nodes_index[c + 1] -
                                                     condensed.nodes_index[c]));
  }
  // ---- the exact inter-component minimum: the condensation's TR
  const auto red = calculate_transitive_reduction_dag<version_v>(condensed);
  std::vector<char> keep_cond(uintlen_t(std::ranges::size(condensed.edges)), 0);
  for (uintlen_t e : red.keep_edges)
    keep_cond[e] = 1;
  // the kept condensed arcs as a sorted (cu, cv) table for the
  // first-input-edge lookup (index_range walks ARC IDS; range() would
  // walk TARGETS -- conflating them indexes the keep mask with node
  // numbers, the row/id trap the new files kept hitting)
  std::vector<pair_t<uintlen_t, uintlen_t>> kept_pairs{};
  {
    auto ceids = condensed.edge_range();
    for (uintlen_t cu = 0; cu < ncomp; ++cu)
      for (auto ce : ceids[cu]) {
        if (!keep_cond[ce.index])
          continue;
        kept_pairs.push_back({cu, ce.to});
      }
    std::ranges::sort(kept_pairs);
  }
  // map each kept pair to the FIRST input edge realizing it
  {
    std::vector<char> claimed(kept_pairs.size(), 0);
    std::vector<uintlen_t> from_of_edge(nedges, uintlen_t(-1));
    for (auto eid_row : eids)
      for (auto e : eid_row) {
        asserts(e.index < nedges);
        from_of_edge[e.index] = e.from;
      }
    for (uintlen_t e = 0; e < nedges; ++e) {
      const uintlen_t u = from_of_edge[e], v = graph.get_edge_to(e);
      if (u >= n || v >= n)
        continue;
      const uintlen_t cu = comp_of[u], cv = comp_of[v];
      if (cu == cv)
        continue;
      // the kept-pairs binary search (sorted pair_t compares
      // lexicographically)
      const auto it = std::ranges::lower_bound(
          kept_pairs, pair_t<uintlen_t, uintlen_t>{cu, cv});
      if (it != kept_pairs.end() && it->first == cu && it->second == cv) {
        const uintlen_t k = uintlen_t(it - kept_pairs.begin());
        if (!claimed[k]) {
          claimed[k] = 1;
          ret.keep_edges.push_back(e);
        }
      }
    }
  }
  // ---- inside each SCC: the in-tree + out-tree around the lowest-id
  // member (2*(|S|-1) arcs worst case, <= 2x the optimum; the exact
  // answer is NP-hard and the library does not fake it)
  {
    uintlen_t ci = 0;
    for (auto &&row : scc.range()) {
      const uintlen_t size = uintlen_t(std::ranges::size(row));
      if (size > 1) {
        uintlen_t rep = row[0];
        for (uintlen_t u : row)
          rep = rep < u ? rep : u;
        std::vector<uintlen_t> index_of(n, uintlen_t(-1));
        auto en = std::ranges::end(row);
        auto bg = std::ranges::begin(row);
        for (auto it = bg; it != en; ++it)
          index_of[uintlen_t(*it)] = uintlen_t(it - bg);
        // the in-tree: reverse BFS toward the rep (each member picks
        // one arc INTO the growing tree)
        {
          std::vector<uintlen_t> parent_edge(size, uintlen_t(-1));
          std::vector<char> seen2(size, 0);
          std::vector<uintlen_t> queue{rep};
          seen2[index_of[rep]] = 1;
          auto en2 = std::ranges::end(row);
          auto bg2 = std::ranges::begin(row);
          for (uintlen_t qh = 0; qh < queue.size(); ++qh) {
            const uintlen_t v = queue[qh];
            for (auto it = bg2; it != en2; ++it) {
              const uintlen_t i = uintlen_t(it - bg2);
              const uintlen_t u = uintlen_t(*it);
              if (seen2[i])
                continue;
              for (auto e : eids[u]) {
                if (e.to == v) {
                  seen2[i] = 1;
                  parent_edge[i] = e.index;
                  queue.push_back(u);
                  break;
                }
              }
            }
          }
          for (uintlen_t i = 0; i < size; ++i)
            if (parent_edge[i] != uintlen_t(-1)) {
              ret.keep_edges.push_back(parent_edge[i]);
              ret.approx_scc_arcs++;
            }
        }
        // the out-tree: forward BFS from the rep
        {
          std::vector<uintlen_t> parent_edge(size, uintlen_t(-1));
          std::vector<char> seen2(size, 0);
          std::vector<uintlen_t> index_of2(n, uintlen_t(-1));
          auto en2 = std::ranges::end(row);
          auto bg2 = std::ranges::begin(row);
          for (auto it = bg2; it != en2; ++it)
            index_of2[uintlen_t(*it)] = uintlen_t(it - bg2);
          std::vector<uintlen_t> queue{rep};
          seen2[index_of2[rep]] = 1;
          for (uintlen_t qh = 0; qh < queue.size(); ++qh) {
            const uintlen_t u = queue[qh];
            for (auto e : eids[u]) {
              if (e.to >= n || comp_of[e.to] != ci || e.to == u)
                continue;
              if (seen2[index_of2[e.to]])
                continue;
              seen2[index_of2[e.to]] = 1;
              parent_edge[index_of2[e.to]] = e.index;
              queue.push_back(e.to);
            }
          }
          for (uintlen_t i = 0; i < size; ++i)
            if (parent_edge[i] != uintlen_t(-1)) {
              ret.keep_edges.push_back(parent_edge[i]);
              ret.approx_scc_arcs++;
            }
        }
      }
      ++ci;
    }
  }
  std::ranges::sort(ret.keep_edges);
  ret.keep_edges.erase(
      std::unique(ret.keep_edges.begin(), ret.keep_edges.end()),
      ret.keep_edges.end());
  for (uintlen_t e : ret.keep_edges)
    on_keep(+e);
  return ret;
}

// ---- the range faces -------------------------------------------------------
template <
    version_t version_v = version_t{}, class R,
    usable_range_exact_c<version_v> weights_t,
    std::unsigned_integral weight_t = std::ranges::range_value_t<weights_t>>
MJZ_CX_FN minimum_feedback_arc_set_result_t<version_v, weight_t>
    calculate_minimum_feedback_arc_set(
        const basic_forest_t<version_v, R> &graph,
        const weights_t &weights) noexcept {
  const uintlen_t nedges = uintlen_t(std::ranges::size(graph.edges));
  asserts(asserts.assume_rn, std::ranges::size(weights) == nedges);
  return calculate_minimum_feedback_arc_set_events<version_v>(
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
MJZ_CX_FN reducible_fas_result_t<version_v, weight_t>
    calculate_minimum_feedback_arc_set_reducible_given_dominators(
        uintlen_t root, const basic_forest_t<version_v, R> &graph,
        const weights_t &weights,
        const std::vector<uintlen_t> &idoms) noexcept {
  return calculate_minimum_feedback_arc_set_reducible_given_dominators_events<
      version_v>(
      root, graph,
      [it_w = std::ranges::begin(weights)](uintlen_t e) noexcept {
        return weight_t(*(it_w + intlen_t(e)));
      },
      idoms, [](uintlen_t) noexcept {});
}

template <
    version_t version_v = version_t{}, class R,
    usable_range_exact_c<version_v> weights_t,
    std::unsigned_integral weight_t = std::ranges::range_value_t<weights_t>>
MJZ_CX_FN reducible_fas_result_t<version_v, weight_t>
    calculate_minimum_feedback_arc_set_reducible(
        uintlen_t root, const basic_forest_t<version_v, R> &graph,
        const weights_t &weights) noexcept {
  return calculate_minimum_feedback_arc_set_reducible_events<version_v>(
      root, graph,
      [it_w = std::ranges::begin(weights)](uintlen_t e) noexcept {
        return weight_t(*(it_w + intlen_t(e)));
      },
      [](uintlen_t) noexcept {});
}

template <version_t version_v, class R>
MJZ_CX_FN transitive_reduction_result_t<version_v>
calculate_transitive_reduction_dag(
    const basic_forest_t<version_v, R> &graph) noexcept {
  return calculate_transitive_reduction_dag_events<version_v>(
      graph, [](uintlen_t) noexcept {});
}

template <version_t version_v = version_t{}, class R>
MJZ_CX_FN minimum_equivalent_arc_set_result_t<version_v>
    calculate_minimum_equivalent_arc_set(
        const basic_forest_t<version_v, R> &graph) noexcept {
  return calculate_minimum_equivalent_arc_set_events<version_v>(
      graph, [](uintlen_t) noexcept {});
}

}; // namespace mjz::graph_ns::opt_ns
#endif // MJZ_SRC_OPT_rmas_FILE_
