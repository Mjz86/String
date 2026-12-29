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
// usage_streetfair.hpp -- task "streetfair" -- a first-time user's TUI demo of
// mjz::graph_ns's SCC family (graph/scc.hpp).
//
// SCENARIO. The downtown street festival turns every street into a one-way.
// The traffic engineer needs (a) which street groups form loops that can
// NEVER be acyclic under the current direction plan (the strongly-connected
// components that carry a cycle), and (b) the tier order in which closure
// crews must work (the condensation is a DAG -- close tiers in order).
//
// THE PLAN (12 intersections, 15 one-way streets), rows = successor lists:
//   0: {1,11}   the depot splits into the plaza entrance and a service lane
//   1: {2}      the big ring starts:   1 -> 2 -> 3 -> 1  (a 3-street ring)
//   2: {3,6}    plaza exit straight onto the chain's middle
//   3: {1,4}    the 2-street ring 3 <-> 4 SHARES this intersection with the
//   4: {3,5}    big ring; node 4 also drains onto the chain
//   5: {6}      the long one-way chain:  5 -> 6 -> 7 -> 8 -> 9 -> 10
//   6: {7}
//   7: {8}
//   8: {9}
//   9: {10}
//   10: {}      the one intersection with NO outgoing street (dead end)
//   11: {5}     the service lane joins the chain head
//
// ======================== HAND DERIVATIONS (made BEFORE any kernel call)
//
// D1. Counts. 12 intersections; 15 streets (2+1+2+2+2+1+1+1+1+1+0+1).
//     Node 10 is the unique no-outgoing intersection; its row is empty.
//
// D2. The rings MERGE. The 3-street ring is 1->2->3->1; the 2-street ring is
//     3->4->3. They share intersection 3, so every plaza node reaches every
//     other: 1->4 (1,2,3,4), 4->1 (4,3,1), 2->4 (2,3,4), 4->2 (4,3,1,2).
//     Hence SCC(plaza) = {1,2,3,4} is ONE component with the cycle bit set
//     (its intra-component arcs 1->2, 2->3, 3->1, 3->4, 4->3 are the loops).
//     Two visible "rings", one SCC -- a first-timer lesson.
//
// D3. Everything else is a singleton component (mutual reachability fails):
//     0 (nothing points back to the depot), 5,6,7,8,9,10 (the chain has no
//     back street), 11 (0->11->5 only).  So the partition is NINE components:
//     one 4-member cyclic component {1,2,3,4} + 8 acyclic singletons.
//
// D4. Condensation DAG (crossing streets only; canon = sorted + unique).
//     Named: A={0} B={1,2,3,4} C5={5} C6={6} C7={7} C8={8} C9={9} C10={10}
//            C11={11}.  Crossing streets and their component arcs:
//       0->1: A->B    0->11: A->C11   2->6: B->C6    4->5: B->C5
//       5->6: C5->C6  6->7: C6->C7    7->8: C7->C8   8->9: C8->C9
//       9->10: C9->C10    11->5: C11->C5
//     => exactly 10 arcs.  Canon rows:
//       A:{B,C11}  B:{C5,C6}  C5:{C6}  C6:{C7}  C7:{C8}  C8:{C9}
//       C9:{C10}   C10:{}    C11:{C5}
//
// D5. Tiers (Kahn waves on the condensation; crews close wave 0 first):
//       T0={A}   T1={B, C11}   T2={C5}   T3={C6}   T4={C7}
//       T5={C8}  T6={C9}      T7={C10}
//     => 8 tiers.  Every condensation arc goes T(u) < T(v) (all 10 checked
//     below).  Per-node tier table: node 0 -> tier 0; nodes 1,2,3,4 -> 1;
//     node 11 -> 1; node 5 -> 2; 6 -> 3; 7 -> 4; 8 -> 5; 9 -> 6; 10 -> 7.
//
// D6. Consistency contract for the tier order. For EVERY pair of components
//     in DIFFERENT tiers (representative nodes; 9 comps => 36 pairs, 35 of
//     them cross-tier): tier(x) < tier(y)  <=>  three_way_compare(x,y) is
//     std::partial_ordering::less AND three_way_compare(y,x) is greater.
//     (The rows come out in reverse topological order, so the comparator
//     must answer 'less' exactly on the earlier-tier side of every
//     cross-tier pair -- including pairs like B vs C5 that meet only
//     through the chain.)  The ONE same-tier pair (B, C11) is DAG-
//     incomparable; the comparator still answers a strict order there
//     (the row-id tie-break) -- pinned only as "not equivalent".
//     Also partial_node_order (an ascending rank: 9 - row - 1) must rank
//     the depot lowest (0) and the dead end highest (8) and agree with the
//     tier table on all 35 cross-tier pairs.
//
// D7. Transpose (the crews' inbound table): inv(0)={} (nothing feeds the
//     depot), inv(3)={2,4} (the two streets INTO intersection 3 are the
//     ring back-edges), inv(6)={2,5}.  The transpose also has 15 streets.
//
// D8. Wave cross-check. calculate_acyclic_graph_topological_sort_waves on
//     the canon condensation must answer 8 waves whose member sets are
//     exactly T0..T7 above (in-order, and covering all 9 components once).
//
// TUI. 12 frames: 0 = the plan, 1-2 = the SCC partition colors in, 3-10 =
// the 8 tiers filling top-to-bottom, 11 = the verified tier map + PASS.
// ============================================================================

#ifndef MJZ_GRAPH_USERS_USAGE_STREETFAIR_FILE_
#define MJZ_GRAPH_USERS_USAGE_STREETFAIR_FILE_

#include "../../csr.hpp"
#include "../../opt/base.hpp" // none_v + the opt_ns preamble namespace
#include "../../scc.hpp"
#include "../../toposort.hpp"

namespace mjz_usage_streetfair_ns {

using namespace mjz;                   // uintlen_t, version_t, pair_t
using namespace mjz::graph_ns;         // the graph family
using namespace mjz::graph_ns::opt_ns; // the opt family (one deeper)

// ---------------------------------------------------------------------------
// shared fixed data (all hand-derived above)
// ---------------------------------------------------------------------------
inline std::vector<std::vector<uintlen_t>> streetfair_rows() {
  return std::vector<std::vector<uintlen_t>>{
      {1, 11}, // 0  depot
      {2},     // 1
      {3, 6},  // 2
      {1, 4},  // 3
      {3, 5},  // 4
      {6},     // 5
      {7},     // 6
      {8},     // 7
      {9},     // 8
      {10},    // 9
      {},      // 10 the dead end
      {5}      // 11 service lane
  };
}
inline constexpr uintlen_t streetfair_nodes = 12;
inline constexpr uintlen_t streetfair_streets = 15;
inline constexpr uintlen_t streetfair_components = 9;
inline constexpr uintlen_t streetfair_arcs = 10;
inline constexpr uintlen_t streetfair_tiers = 8;
// per-node tier (D5): node -> tier
inline constexpr uintlen_t streetfair_tier_of_node[streetfair_nodes] = {
    0, 1, 1, 1, 1, 2, 3, 4, 5, 6, 7, 1};
// the 9 components by representative node: reps of tiers 0..7, then node 11
inline constexpr uintlen_t streetfair_reps[streetfair_components] = {
    0, 1, 11, 5, 6, 7, 8, 9, 10};
// the plaza member set (D2) and the singleton members (D3)
inline constexpr uintlen_t streetfair_plaza[4] = {1, 2, 3, 4};

// ---------------------------------------------------------------------------
// the fact-check core (silent or verbose); used by run_ and by the TUI badge
// ---------------------------------------------------------------------------
struct streetfair_log_t {
  uintlen_t total{};
  uintlen_t failed{};
  bool verbose{};
};

inline void streetfair_check(streetfair_log_t &log, bool ok, const char *what) {
  ++log.total;
  if (!ok)
    ++log.failed;
  if (log.verbose)
    std::printf("  [%s] %s\n", ok ? "PASS" : "FAIL", what);
}
inline unsigned long long streetfair_ull(uintlen_t v) {
  return static_cast<unsigned long long>(v);
}

inline streetfair_log_t streetfair_verify_core(bool verbose) {
  streetfair_log_t log{0, 0, verbose};

  // ---- build the plan (D1) -----------------------------------------------
  const traversal_result_t<> g = make_basic_forest(streetfair_rows());
  streetfair_check(log, g.is_graph(), "the plan rows build a valid graph");
  streetfair_check(log, g.node_count() == streetfair_nodes,
                   "the plan has 12 intersections");
  streetfair_check(log, g.edge_count() == streetfair_streets,
                   "the plan has 15 one-way streets");
  streetfair_check(log, uintlen_t(g.get_row_of(10).size()) == 0,
                   "intersection 10 has no outgoing street");

  // ---- the transpose + one callback-driven builder (D7) -------------------
  const traversal_result_t<> inv = g.make_inv();
  {
    std::vector<uintlen_t> row0(inv.get_row_of(0).begin(),
                                inv.get_row_of(0).end());
    std::vector<uintlen_t> row3(inv.get_row_of(3).begin(),
                                inv.get_row_of(3).end());
    std::vector<uintlen_t> row6(inv.get_row_of(6).begin(),
                                inv.get_row_of(6).end());
    streetfair_check(log, row0.empty(),
                     "transpose row 0 is empty (nothing feeds the depot)");
    streetfair_check(log, row3 == std::vector<uintlen_t>({2, 4}),
                     "transpose row 3 is {2,4} (both ring back-edges)");
    streetfair_check(log, row6 == std::vector<uintlen_t>({2, 5}),
                     "transpose row 6 is {2,5}");
  }
  {
    // the callback rule, exercised once: five noexcept callbacks, four dummies
    uintlen_t cb_nodes = none_v, cb_edges = none_v;
    const auto inv2 = make_basic_inv_forest_callbacked(
        streetfair_rows(), streetfair_nodes, dummy_lambda_t{}, dummy_lambda_t{},
        dummy_lambda_t{}, dummy_lambda_t{},
        [&](uintlen_t n, uintlen_t e) noexcept {
          cb_nodes = n;
          cb_edges = e;
        });
    streetfair_check(log, cb_nodes == streetfair_nodes,
                     "the callbacked inverse builder reports 12 nodes to its "
                     "param callback");
    streetfair_check(log, cb_edges == streetfair_streets,
                     "the callbacked inverse builder reports 15 edges");
    std::vector<uintlen_t> r(inv2.get_row_of(3).begin(),
                             inv2.get_row_of(3).end());
    std::vector<uintlen_t> r_ref(inv.get_row_of(3).begin(),
                                 inv.get_row_of(3).end());
    streetfair_check(log, r == r_ref && r == std::vector<uintlen_t>({2, 4}),
                     "the callbacked inverse row 3 equals make_inv row 3");
  }

  // ---- the SCC one-call (QUICKSTART shape) --------------------------------
  const scc_analysis_t<> an =
      calculate_strongly_connected_components_canon_analysis(g);
  const std::vector<uintlen_t> &comp_of = an.scc_indices_of_node;

  // ---- the partition (D2, D3) ---------------------------------------------
  const uintlen_t plaza_row = comp_of[streetfair_plaza[0]];
  {
    std::vector<uintlen_t> members(an.sccs.get_row_of(plaza_row).begin(),
                                   an.sccs.get_row_of(plaza_row).end());
    std::sort(members.begin(), members.end());
    streetfair_check(log, an.sccs.node_count() == streetfair_components,
                     "the SCC partition has 9 components");
    streetfair_check(
        log,
        members ==
            std::vector<uintlen_t>(streetfair_plaza, streetfair_plaza + 4),
        "the plaza component is exactly {1,2,3,4} (the two rings merged)");
    bool same = true;
    for (uintlen_t n : streetfair_plaza)
      same = same && (comp_of[n] == plaza_row);
    streetfair_check(log, same,
                     "nodes 1,2,3,4 all carry the same component id");
  }
  { // the 8 singletons, one by one (D3)
    static const uintlen_t singletons[8] = {0, 5, 6, 7, 8, 9, 10, 11};
    char buf[80];
    for (uintlen_t k = 0; k < 8; ++k) {
      const uintlen_t n = singletons[k];
      std::vector<uintlen_t> row(an.sccs.get_row_of(comp_of[n]).begin(),
                                 an.sccs.get_row_of(comp_of[n]).end());
      const bool ok = row.size() == 1 && row[0] == n;
      std::snprintf(buf, sizeof buf, "node %llu is a singleton component",
                    streetfair_ull(n));
      streetfair_check(log, ok, buf);
    }
  }
  { // the named faces over the partition (cyclic_range / acyclic_range)
    uintlen_t cyclic_rows = 0, acyclic_rows = 0;
    std::vector<uintlen_t> cyclic_members;
    for (const auto &row : an.sccs.cyclic_range()) {
      ++cyclic_rows;
      for (uintlen_t m : row)
        cyclic_members.push_back(m);
    }
    for (const auto &row : an.sccs.acyclic_range())
      acyclic_rows += (uintlen_t(std::ranges::size(row)) == 1) ? 1u : 0u;
    std::sort(cyclic_members.begin(), cyclic_members.end());
    streetfair_check(log, cyclic_rows == 1,
                     "exactly one component is cyclic (cyclic_range)");
    streetfair_check(log, acyclic_rows == 8,
                     "exactly eight components are singletons (acyclic_range)");
    streetfair_check(
        log,
        cyclic_members ==
            std::vector<uintlen_t>(streetfair_plaza, streetfair_plaza + 4),
        "the cyclic component's members are {1,2,3,4}");
  }

  // ---- the cycle bits (D2) --------------------------------------------------
  {
    uintlen_t bits = 0;
    for (uintlen_t c = 0; c < an.sccs.node_count(); ++c)
      bits += an.scc_has_cycle[c] ? 1u : 0u;
    streetfair_check(log, bits == 1, "exactly one scc_has_cycle bit is set");
    streetfair_check(log, an.scc_has_cycle[plaza_row],
                     "the cycle bit sits on the plaza component");
    static const uintlen_t singletons[8] = {0, 5, 6, 7, 8, 9, 10, 11};
    char buf[80];
    for (uintlen_t n : singletons) {
      std::snprintf(buf, sizeof buf,
                    "the cycle bit is clear for singleton node %llu",
                    streetfair_ull(n));
      streetfair_check(log, !an.scc_has_cycle[comp_of[n]], buf);
    }
  }

  // ---- the condensation DAG rows (D4) --------------------------------------
  {
    const traversal_result_t<> &dag = an.dag_of_sccs;
    streetfair_check(log, dag.node_count() == streetfair_components,
                     "the condensation has 9 components");
    streetfair_check(log, dag.edge_count() == streetfair_arcs,
                     "the canon condensation has 10 arcs");
    // expected successor sets, spelled in the representatives' ids:
    // A:{B,C11}  B:{C5,C6}  C5:{C6}  C6:{C7}  C7:{C8}  C8:{C9}  C9:{C10}
    // C10:{}     C11:{C5}
    struct exp_t {
      uintlen_t rep;
      const uintlen_t *succ;
      uintlen_t succ_n;
      const char *name;
    };
    static const uintlen_t succA[2] = {1, 11};
    static const uintlen_t succB[2] = {5, 6};
    static const uintlen_t succC5[1] = {6};
    static const uintlen_t succC6[1] = {7};
    static const uintlen_t succC7[1] = {8};
    static const uintlen_t succC8[1] = {9};
    static const uintlen_t succC9[1] = {10};
    static const uintlen_t succC10[1] = {99}; // empty, placeholder
    static const uintlen_t succC11[1] = {5};
    static const exp_t expected[9] = {
        {0, succA, 2, "A={0} -> {B,C11}"},
        {1, succB, 2, "B={1,2,3,4} -> {C5,C6}"},
        {11, succC11, 1, "C11={11} -> {C5}"},
        {5, succC5, 1, "C5={5} -> {C6}"},
        {6, succC6, 1, "C6={6} -> {C7}"},
        {7, succC7, 1, "C7={7} -> {C8}"},
        {8, succC8, 1, "C8={8} -> {C9}"},
        {9, succC9, 1, "C9={9} -> {C10}"},
        {10, succC10, 0, "C10={10} -> {} (the dead end)"}};
    bool canon_order = true;
    for (const exp_t &e : expected) {
      std::vector<uintlen_t> row(dag.get_row_of(comp_of[e.rep]).begin(),
                                 dag.get_row_of(comp_of[e.rep]).end());
      for (uintlen_t k = 1; k < row.size(); ++k)
        canon_order = canon_order && row[k - 1] < row[k];
      const std::vector<uintlen_t> want(e.succ, e.succ + e.succ_n);
      // FIRST-TIMER NOTE: the canon rows sort by the kernel's own component
      // row id (the reverse-topological Tarjan numbering), NOT by node id --
      // an expected vector written in node order fails here.  The semantic
      // pin is the successor SET; the canon order is pinned separately below.
      std::vector<uintlen_t> want_comps;
      for (uintlen_t w : want)
        want_comps.push_back(comp_of[w]);
      std::sort(want_comps.begin(), want_comps.end());
      streetfair_check(log, row == want_comps, e.name);
    }
    streetfair_check(
        log, canon_order,
        "every canon DAG row is strictly increasing (sorted + unique)");
  }

  // ---- the tier order (D5, D6) ----------------------------------------------
  const auto cmp = an.three_way_compare_fn();
  { // every condensation arc goes tier-up (all 10 arcs, one composite fact)
    uintlen_t violations = 0;
    for (uintlen_t u_rep : streetfair_reps) {
      for (uintlen_t v : an.dag_of_sccs.get_row_of(comp_of[u_rep])) {
        // find v's representative
        uintlen_t v_rep = an.sccs.get_row_of(v).front();
        if (streetfair_tier_of_node[u_rep] >= streetfair_tier_of_node[v_rep])
          ++violations;
      }
    }
    streetfair_check(
        log, violations == 0,
        "all 10 condensation arcs run from an earlier tier to a later tier");
  }
  { // ALL 35 cross-tier pairs (D6)
    char buf[96];
    for (uintlen_t i = 0; i < streetfair_components; ++i) {
      for (uintlen_t j = i + 1; j < streetfair_components; ++j) {
        const uintlen_t x = streetfair_reps[i], y = streetfair_reps[j];
        const uintlen_t tx = streetfair_tier_of_node[x],
                        ty = streetfair_tier_of_node[y];
        if (tx == ty)
          continue; // the only same-tier pair is handled below
        const bool forward = tx < ty;
        const std::partial_ordering f = cmp(x, y);
        const std::partial_ordering b = cmp(y, x);
        const bool ok = forward ? (f == std::partial_ordering::less &&
                                   b == std::partial_ordering::greater)
                                : (f == std::partial_ordering::greater &&
                                   b == std::partial_ordering::less);
        std::snprintf(buf, sizeof buf,
                      "pair (n%llu,n%llu): tier %llu < tier %llu matches the "
                      "comparator",
                      streetfair_ull(x), streetfair_ull(y),
                      streetfair_ull(tx < ty ? tx : ty),
                      streetfair_ull(tx < ty ? ty : tx));
        streetfair_check(log, ok, buf);
      }
    }
    // the same-tier pair: strict but meaningless tie-break (allowed)
    const std::partial_ordering tie = cmp(1, 11);
    streetfair_check(
        log,
        tie == std::partial_ordering::less ||
            tie == std::partial_ordering::greater,
        "the same-tier pair (B,C11) answers a strict order (never equivalent)");
  }
  { // partial_node_order: an ascending rank agreeing with the tiers
    uintlen_t mismatch = 0;
    for (uintlen_t i = 0; i < streetfair_components; ++i) {
      for (uintlen_t j = i + 1; j < streetfair_components; ++j) {
        const uintlen_t x = streetfair_reps[i], y = streetfair_reps[j];
        const uintlen_t tx = streetfair_tier_of_node[x],
                        ty = streetfair_tier_of_node[y];
        if (tx == ty)
          continue;
        const bool forward = tx < ty;
        if (forward != (an.partial_node_order(x) < an.partial_node_order(y)))
          ++mismatch;
      }
    }
    streetfair_check(log, mismatch == 0,
                     "partial_node_order agrees with the tier table on all 35 "
                     "cross-tier pairs");
    streetfair_check(log, an.partial_node_order(0) == 0,
                     "partial_node_order ranks the depot lowest (0)");
    streetfair_check(log,
                     an.partial_node_order(10) == streetfair_components - 1,
                     "partial_node_order ranks the dead end highest (8)");
  }

  // ---- the waves cross-check (D8) -------------------------------------------
  {
    const traversal_result_t<> waves =
        calculate_acyclic_graph_topological_sort_waves(an.dag_of_sccs);
    streetfair_check(log, waves.node_count() == streetfair_tiers,
                     "the condensation sorts into 8 parallel waves");
    static const uintlen_t tier_size[streetfair_tiers] = {1, 2, 1, 1,
                                                          1, 1, 1, 1};
    uintlen_t covered = 0;
    bool all_ok = true;
    char buf[96];
    for (uintlen_t k = 0; k < waves.node_count(); ++k) {
      std::vector<uintlen_t> row(waves.get_row_of(k).begin(),
                                 waves.get_row_of(k).end());
      covered += uintlen_t(row.size());
      bool row_ok = row.size() == tier_size[k];
      for (uintlen_t c : row) {
        const uintlen_t rep = an.sccs.get_row_of(c).front();
        row_ok = row_ok && streetfair_tier_of_node[rep] == k;
      }
      std::snprintf(buf, sizeof buf, "wave %llu is exactly hand tier %llu",
                    streetfair_ull(k), streetfair_ull(k));
      streetfair_check(log, row_ok, buf);
      all_ok = all_ok && row_ok;
    }
    streetfair_check(log, covered == streetfair_components,
                     "the 8 waves cover all 9 components exactly once");
    (void)all_ok;
  }
  return log;
}

// ---------------------------------------------------------------------------
// run_streetfair -- prints the audit and returns the FAILED-check count
// ---------------------------------------------------------------------------
inline int run_streetfair() {
  std::printf("=== streetfair: the one-way closure plan (scc.hpp) ===\n");
  std::printf("plan rows (successor lists):\n");
  const traversal_result_t<> g = make_basic_forest(streetfair_rows());
  for (uintlen_t n = 0; n < g.node_count(); ++n) {
    std::printf("  n%02llu ->", streetfair_ull(n));
    for (uintlen_t v : g.get_row_of(n))
      std::printf(" n%llu", streetfair_ull(v));
    std::printf("\n");
  }
  const streetfair_log_t log = streetfair_verify_core(true);
  std::printf("=== streetfair: %llu/%llu facts verified, %llu failed ===\n",
              streetfair_ull(log.total - log.failed), streetfair_ull(log.total),
              streetfair_ull(log.failed));
  return int(log.failed);
}

// ---------------------------------------------------------------------------
// the TUI face -- 12 frames, 24 lines x 80 visible columns, pure in `frame`
// ---------------------------------------------------------------------------
inline constexpr uintlen_t streetfair_frame_count = 12;

struct streetfair_canvas_t {
  char cells[24][80];
  unsigned char colors[24][80];
};
inline void streetfair_canvas_init(streetfair_canvas_t &cv) {
  for (uintlen_t r = 0; r < 24; ++r)
    for (uintlen_t c = 0; c < 80; ++c) {
      cv.cells[r][c] = ' ';
      cv.colors[r][c] = 0;
    }
}
inline void streetfair_canvas_put(streetfair_canvas_t &cv, uintlen_t r,
                                  uintlen_t c, const char *s,
                                  unsigned char color) {
  if (24 <= r)
    return;
  for (uintlen_t i = 0; s[i] != '\0' && c + i < 80; ++i) {
    cv.cells[r][c + i] = s[i];
    cv.colors[r][c + i] = color;
  }
}
inline void streetfair_canvas_h(streetfair_canvas_t &cv, uintlen_t r,
                                uintlen_t c, uintlen_t n, char ch,
                                unsigned char color) {
  if (24 <= r)
    return;
  for (uintlen_t i = 0; i < n && c + i < 80; ++i) {
    cv.cells[r][c + i] = ch;
    cv.colors[r][c + i] = color;
  }
}
inline void streetfair_canvas_v(streetfair_canvas_t &cv, uintlen_t r,
                                uintlen_t c, uintlen_t n, char ch,
                                unsigned char color) {
  for (uintlen_t i = 0; i < n && r + i < 24; ++i) {
    cv.cells[r + i][c] = ch;
    cv.colors[r + i][c] = color;
  }
}
inline void streetfair_canvas_node(streetfair_canvas_t &cv, uintlen_t r,
                                   uintlen_t c, uintlen_t id,
                                   unsigned char color) {
  if (24 <= r || 80 <= c)
    return;
  cv.cells[r][c] = '[';
  cv.colors[r][c] = color;
  if (id < 10) {
    cv.cells[r][c + 1] = char('0' + id);
    cv.colors[r][c + 1] = color;
    cv.cells[r][c + 2] = ']';
    cv.colors[r][c + 2] = color;
  } else {
    cv.cells[r][c + 1] = char('0' + id / 10);
    cv.cells[r][c + 2] = char('0' + id % 10);
    cv.cells[r][c + 3] = ']';
    for (uintlen_t k = 1; k < 4; ++k)
      cv.colors[r][c + k] = color;
  }
}
inline void streetfair_append_sgr(std::string &out, unsigned char code) {
  out += "\x1b[";
  out += char('0' + code / 10);
  if (code >= 10)
    out += char('0' + code % 10);
  out += 'm';
}
inline void streetfair_emit(const streetfair_canvas_t &cv, std::string &out) {
  for (uintlen_t r = 0; r < 24; ++r) {
    unsigned char cur = 0;
    for (uintlen_t c = 0; c < 80; ++c) {
      if (cv.colors[r][c] != cur) {
        streetfair_append_sgr(out, cv.colors[r][c]);
        cur = cv.colors[r][c];
      }
      out += cv.cells[r][c];
    }
    if (cur != 0)
      streetfair_append_sgr(out, 0);
    out += '\n';
  }
}

// tier palettes (bright for the tier being filled, dark for done tiers)
inline constexpr unsigned char streetfair_tier_bright[8] = {97, 91, 92, 94,
                                                            95, 96, 93, 90};
inline constexpr unsigned char streetfair_tier_dark[8] = {37, 31, 32, 34,
                                                          35, 36, 33, 30};

// the fixed node-edge drawing (see the file banner for the street list)
inline void streetfair_draw_plan(streetfair_canvas_t &cv,
                                 const unsigned char *node_color,
                                 unsigned char edge_color,
                                 unsigned char ring_color) {
  streetfair_canvas_node(cv, 4, 2, 0, node_color[0]);
  streetfair_canvas_node(cv, 4, 20, 1, node_color[1]);
  streetfair_canvas_node(cv, 4, 38, 2, node_color[2]);
  streetfair_canvas_node(cv, 4, 56, 3, node_color[3]);
  streetfair_canvas_node(cv, 8, 56, 4, node_color[4]);
  streetfair_canvas_node(cv, 14, 2, 5, node_color[5]);
  streetfair_canvas_node(cv, 14, 16, 6, node_color[6]);
  streetfair_canvas_node(cv, 14, 30, 7, node_color[7]);
  streetfair_canvas_node(cv, 14, 44, 8, node_color[8]);
  streetfair_canvas_node(cv, 14, 58, 9, node_color[9]);
  streetfair_canvas_node(cv, 14, 72, 10, node_color[10]);
  streetfair_canvas_node(cv, 9, 2, 11, node_color[11]);
  // 0->1, 1->2, 2->3
  streetfair_canvas_h(cv, 4, 5, 14, '-', edge_color);
  streetfair_canvas_put(cv, 4, 19, ">", edge_color);
  streetfair_canvas_h(cv, 4, 23, 14, '-', edge_color);
  streetfair_canvas_put(cv, 4, 37, ">", edge_color);
  streetfair_canvas_h(cv, 4, 41, 14, '-', edge_color);
  streetfair_canvas_put(cv, 4, 55, ">", edge_color);
  // 0->11
  streetfair_canvas_v(cv, 5, 3, 3, '|', edge_color);
  streetfair_canvas_put(cv, 8, 3, "v", edge_color);
  // 3->1 (the big ring's back street, drawn over the top)
  streetfair_canvas_put(cv, 3, 57, "|", ring_color);
  streetfair_canvas_put(cv, 2, 57, "+", ring_color);
  streetfair_canvas_h(cv, 2, 22, 35, '-', ring_color);
  streetfair_canvas_put(cv, 2, 21, "+", ring_color);
  streetfair_canvas_put(cv, 3, 21, "v", ring_color);
  // 3<->4 (the small ring, two parallel verticals)
  streetfair_canvas_v(cv, 5, 58, 2, '|', ring_color);
  streetfair_canvas_put(cv, 7, 58, "v", ring_color);
  streetfair_canvas_v(cv, 6, 56, 2, '|', ring_color);
  streetfair_canvas_put(cv, 5, 56, "^", ring_color);
  // 2->6 (down, across, down into the chain's middle)
  streetfair_canvas_v(cv, 5, 39, 7, '|', edge_color);
  streetfair_canvas_put(cv, 13, 39, "+", edge_color);
  streetfair_canvas_h(cv, 13, 18, 21, '-', edge_color);
  streetfair_canvas_put(cv, 13, 17, "v", edge_color);
  // 4->5 (down the right, across the middle, into the chain head)
  streetfair_canvas_v(cv, 9, 57, 3, '|', edge_color);
  streetfair_canvas_put(cv, 12, 57, "+", edge_color);
  streetfair_canvas_h(cv, 12, 5, 52, '-', edge_color);
  streetfair_canvas_put(cv, 12, 39, "+", edge_color); // crossing of 2->6
  streetfair_canvas_put(cv, 12, 4, "+", edge_color);
  streetfair_canvas_put(cv, 13, 4, "v", edge_color);
  // 11->5
  streetfair_canvas_v(cv, 10, 3, 2, '|', edge_color);
  streetfair_canvas_put(cv, 12, 3, "+", edge_color);
  streetfair_canvas_put(cv, 13, 3, "v", edge_color);
  // the chain 5->6->7->8->9->10
  streetfair_canvas_h(cv, 14, 5, 10, '-', edge_color);
  streetfair_canvas_put(cv, 14, 15, ">", edge_color);
  streetfair_canvas_h(cv, 14, 19, 10, '-', edge_color);
  streetfair_canvas_put(cv, 14, 29, ">", edge_color);
  streetfair_canvas_h(cv, 14, 33, 10, '-', edge_color);
  streetfair_canvas_put(cv, 14, 43, ">", edge_color);
  streetfair_canvas_h(cv, 14, 47, 10, '-', edge_color);
  streetfair_canvas_put(cv, 14, 57, ">", edge_color);
  streetfair_canvas_h(cv, 14, 61, 10, '-', edge_color);
  streetfair_canvas_put(cv, 14, 71, ">", edge_color);
  // little labels
  streetfair_canvas_put(cv, 3, 0, "depot", 0);
  streetfair_canvas_put(cv, 5, 23, "plaza rings", 0);
  streetfair_canvas_put(cv, 9, 7, "service lane", 0);
  streetfair_canvas_put(cv, 13, 68, "dead end", 0);
}

inline void tui_streetfair_frame(uintlen_t frame, std::string &out) {
  const streetfair_log_t log = streetfair_verify_core(false);
  const uintlen_t f = frame % streetfair_frame_count;
  streetfair_canvas_t cv;
  streetfair_canvas_init(cv);

  unsigned char node_color[streetfair_nodes];
  unsigned char edge_color = 90;
  unsigned char ring_color = 90;
  for (uintlen_t n = 0; n < streetfair_nodes; ++n)
    node_color[n] = 0;

  const char *subtitle = "";
  if (f == 0) {
    subtitle = "the one-way plan as filed";
  } else if (f == 1) {
    subtitle =
        "SCC scan: the 3-ring and the 2-ring share node 3 -- ONE cyclic SCC";
    for (uintlen_t n : streetfair_plaza)
      node_color[n] = 91;
    ring_color = 91;
  } else if (f == 2) {
    subtitle =
        "SCC scan: 8 acyclic singletons complete the 9-component partition";
    static const uintlen_t singletons[8] = {0, 5, 6, 7, 8, 9, 10, 11};
    for (uintlen_t n : singletons)
      node_color[n] = 92;
    for (uintlen_t n : streetfair_plaza)
      node_color[n] = 31;
    ring_color = 31;
  } else if (f <= 10) {
    const uintlen_t k = f - 3; // the tier being filled this frame
    for (uintlen_t n = 0; n < streetfair_nodes; ++n) {
      const uintlen_t t = streetfair_tier_of_node[n];
      if (t < k)
        node_color[n] = streetfair_tier_dark[t];
      else if (t == k)
        node_color[n] = streetfair_tier_bright[t];
    }
    ring_color = 31; // the plaza keeps its dark red in the tier phase
    static const char *tier_line[8] = {
        "TIER 0 (close FIRST): component {0} -- the depot feeds everything.",
        "TIER 1: component {1,2,3,4} (the plaza) AND component {11}.",
        "TIER 2: component {5} -- the chain head, after plaza and lane.",
        "TIER 3: component {6}.",
        "TIER 4: component {7}.",
        "TIER 5: component {8}.",
        "TIER 6: component {9}.",
        "TIER 7 (close LAST): component {10} -- the dead end."};
    subtitle = tier_line[k];
  } else {
    subtitle = "the verified tier map: 9 components in 8 closure tiers";
    for (uintlen_t n = 0; n < streetfair_nodes; ++n)
      node_color[n] = streetfair_tier_dark[streetfair_tier_of_node[n]];
    ring_color = 31;
  }

  streetfair_draw_plan(cv, node_color, edge_color, ring_color);

  // title / subtitle / panel / badge / footer
  streetfair_canvas_put(cv, 0, 0, "STREETFAIR ONE-WAY CLOSURE PLAN", 97);
  {
    char buf[32];
    std::snprintf(buf, sizeof buf, "frame %llu/11", streetfair_ull(f));
    streetfair_canvas_put(cv, 0, 80 - uintlen_t(11), buf, 0);
  }
  streetfair_canvas_put(cv, 1, 0, subtitle, 96);
  streetfair_canvas_h(cv, 16, 0, 80, '-', 90);
  if (f == 0) {
    streetfair_canvas_put(
        cv, 17, 1,
        "plan: 12 intersections, 15 one-way streets; n10 has no exit.", 0);
    streetfair_canvas_put(
        cv, 18, 1, "ask 1: which street groups can NEVER be made acyclic?", 0);
    streetfair_canvas_put(
        cv, 19, 1, "ask 2: in what tier order must the closure crews work?", 0);
    streetfair_canvas_put(
        cv, 20, 1,
        "kernel: calculate_strongly_connected_components_canon_analysis", 92);
  } else if (f == 1) {
    streetfair_canvas_put(
        cv, 17, 1,
        "rings: 1->2->3->1 (3 streets) and 3<->4 (2 streets), sharing n3.", 91);
    streetfair_canvas_put(
        cv, 18, 1, "shared node => all four nodes mutually reachable:", 91);
    streetfair_canvas_put(
        cv, 19, 1, "ONE component {1,2,3,4}, scc_has_cycle = 1. Never acyclic.",
        91);
  } else if (f == 2) {
    streetfair_canvas_put(
        cv, 17, 1,
        "singletons: {0} {5} {6} {7} {8} {9} {10} {11} -- all drain away.", 92);
    streetfair_canvas_put(
        cv, 18, 1,
        "partition: 9 components = 1 cyclic plaza + 8 acyclic singletons.", 0);
  } else if (f <= 10) {
    const uintlen_t k = f - 3;
    streetfair_canvas_put(
        cv, 17, 1, "closure crews fill the condensation DAG top to bottom:", 0);
    char buf[96];
    std::snprintf(buf, sizeof buf, "tiers closed so far: 0..%llu of 0..7",
                  streetfair_ull(k));
    streetfair_canvas_put(cv, 18, 1, buf, 0);
    streetfair_canvas_put(
        cv, 19, 1,
        "every condensation arc runs from an earlier tier to a later one.", 0);
  } else {
    streetfair_canvas_put(
        cv, 17, 1,
        "VERIFIED: partition {1,2,3,4} + 8 singletons; cycle bit on plaza;",
        92);
    streetfair_canvas_put(
        cv, 18, 1,
        "10/10 arcs tier-increasing; 35/35 cross-tier pairs consistent;", 92);
    streetfair_canvas_put(
        cv, 19, 1,
        "8 waves == the hand tiers; comparator strict on the one tie.", 92);
    streetfair_canvas_put(
        cv, 20, 1, "tiers: T0={0} T1={1,2,3,4}{11} T2={5} ... T7={10}", 0);
  }
  {
    char buf[80];
    if (log.failed == 0)
      std::snprintf(buf, sizeof buf, "[ PASS ] %llu/%llu facts verified",
                    streetfair_ull(log.total - log.failed),
                    streetfair_ull(log.total));
    else
      std::snprintf(buf, sizeof buf, "[ FAIL ] %llu of %llu facts failed",
                    streetfair_ull(log.failed), streetfair_ull(log.total));
    streetfair_canvas_put(cv, 22, 1, buf, log.failed == 0 ? 92 : 91);
  }
  streetfair_canvas_put(
      cv, 23, 0,
      "mjz_lib scc canon analysis + topo waves | 12 n / 15 st / 9 scc", 90);
  streetfair_emit(cv, out);
}

} // namespace mjz_usage_streetfair_ns

using mjz_usage_streetfair_ns::run_streetfair;
using mjz_usage_streetfair_ns::tui_streetfair_frame;

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_usage_streetfair(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return run_streetfair();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GRAPH_USERS_USAGE_STREETFAIR_FILE_
