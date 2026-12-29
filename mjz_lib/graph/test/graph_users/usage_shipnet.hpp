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
#ifndef MJZ_GRAPH_USERS_USAGE_SHIPNET_FILE_
#define MJZ_GRAPH_USERS_USAGE_SHIPNET_FILE_

/* UX-study file: "shipnet" -- one shipping day on a small distribution
   network, written by a FIRST-TIME user of mjz::graph_ns (never seen the
   library before this file). Plain user code on purpose: no macros from
   the lib, no real main(), just `run_shipnet()`.

   The domain: one warehouse (WH, the single source), two distribution
   hubs (HubA north, HubB south), four retailers -- MegaMart, DepotDirect,
   PortShop, and ExitTerm; ExitTerm is the only retailer with a dock on
   the highway out of the region, so it is the single exit (sink) of the
   day. Nine arcs, each with a daily capacity in truckloads.

   Questions this program answers and self-verifies:
     1. the maximum daily flow WH -> Exit (Dinic, opt/flow.hpp);
     2. the per-arc flows: capacity never exceeded + flow conservation
        at every interior node -- the conservation check is written HERE,
        from the per-edge net flows the result struct carries;
     3. the minimum s-t cut: its capacity == the max-flow value
        (max-flow/min-cut duality), CROSS-CHECKED against a brute-force
        enumeration of all 2^(7-2) = 32 small s-t cuts, also written
        here (so the duality check is lib-vs-me, not lib-vs-lib);
     4. a storm configuration: one arc's capacity cut (WH->HubA 20 -> 6)
        and the new, tighter max flow.

   ===========================================================================
   HAND DERIVATION, CONFIG A (full capacities) -- done on paper BEFORE any
   ===========================================================================
   library call, so the pins below are predictions, not observations.

   Arc capacities (truckloads/day):
     WH->HubA 20   WH->HubB 20                  (warehouse -> hubs)
     HubA->Mart 8  HubA->Depot 10               (north hub -> retailers)
     HubB->Depot 6 HubB->Port 9                 (south hub -> retailers)
     Mart->Exit 12 Depot->Exit 11 Port->Exit 9  (retailers -> the exit)

   (a) Candidate cuts (S contains WH, T contains Exit):
         S = {WH}                  : WH->HubA 20 + WH->HubB 20        = 40
         S = {WH,HubA,HubB}       : 8 + 10 + 6 + 9                    = 33
         S = all but Exit         : 12 + 11 + 9                       = 32
         S = {WH,HubA,HubB,Depot} : HubA->Mart 8
                                    + HubB->Port 9
                                    + Depot->Exit 11                  = 28  <--
   (b) Feasibility of exactly 28:
         Mart  ships 8  (in: HubA->Mart 8, saturated; its only inbound)
         Depot ships 11 (in: HubA->Depot 5 + HubB->Depot 6 = 11)
         Port  ships 9  (in: HubB->Port 9, saturated; its only inbound)
         HubA forwards 8 + 5  = 13  -> WH->HubA 13
         HubB forwards 6 + 9  = 15  -> WH->HubB 15
         WH ships 13 + 15 = 28 = what Exit receives (8 + 11 + 9).
       Every interior node balances, every arc is within capacity, so 28
       is a legal flow and the min cut is <= 28.
   (c) 28 <= max flow <= min cut = 28
       ==> EXPECTED MAX DAILY FLOW = 28, expected min cut capacity = 28.
   (d) The saturation argument (which cut side the residual must give):
       For the flow to reach 28, Mart must ship 8 (its in-cap), Depot 11
       (its out-cap) and Port 9 (both its arcs' caps); so HubA->Mart,
       Depot->Exit and Port->Exit are saturated in EVERY max flow.  In
       the final residual Exit is therefore unreachable, and so are Mart
       and Port (their only inbound arcs are saturated), while WH, HubA,
       HubB and Depot stay reachable (WH->HubA 13<20, WH->HubB 15<20,
       HubA->Depot 5<10, HubB->Depot... whichever of HubA/HubB->Depot
       carries <cap).  => the library's cut side is DETERMINISTICALLY
       {WH, HubA, HubB, Depot} = {0,1,2,4} and the cut arcs are
       #2 HubA->Mart (8) + #5 HubB->Port (9) + #7 Depot->Exit (11) = 28.
       (The 5/6 vs 10/1 split of Depot's inflow is the engine's choice;
       only the invariants and the value 28 are pinned, not the split.)

   ===========================================================================
   HAND DERIVATION, CONFIG B (storm: the highway to HubA is down to one
   ===========================================================================
   lane, WH->HubA 20 -> 6; everything else unchanged):

   (a) HubA can now forward at most 6; HubB at most 6 + 9 = 15 (its
       WH->HubB capacity of 20 never binds).
       Cut S = {WH, HubB} pays WH->HubA 6 + HubB->Depot 6 + HubB->Port 9
       = 21.
   (b) Feasibility of exactly 21: HubA->Mart 6 (WH->HubA 6, saturated),
       HubB->Depot 6 + HubB->Port 9 (WH->HubB 15); Mart ships 6, Depot 6,
       Port 9; Exit receives 6 + 6 + 9 = 21 = what WH ships.
   (c) 21 <= max flow <= min cut = 21
       ==> EXPECTED NEW MAX FLOW = 21 = the new min cut capacity.
   (d) To reach 21, WH->HubA (6), HubB->Depot (6) and HubB->Port (9)
       must ALL be saturated (HubA's total 6 and HubB's total 15 are both
       forced), so in the residual HubA, Mart, Depot, Port and Exit are
       unreachable and the cut side is deterministically {WH, HubB} =
       {0,2}, with cut arcs #0 WH->HubA + #4 HubB->Depot + #5 HubB->Port
       = 6 + 6 + 9 = 21.  (HubA's own split of its 6 between Mart and
       Depot is the engine's choice; not pinned.)
*/

#include "../../csr.hpp"      /* make_basic_forest: rows-of-successors -> CSR */
#include "../../opt/flow.hpp" /* calculate_maximum_flow(_events),
                                  calculate_st_min_cut(_events) */

namespace shipnet_usage {

using mjz::uintlen_t;
namespace g = mjz::graph_ns;          /* the graph family */
namespace go = mjz::graph_ns::opt_ns; /* the flow faces live in the opt ns */

using cap_t = std::uint32_t; /* flow_cap_c: unsigned integral */

/* ---- the network, in my own vocabulary first --------------------------- */

enum : uintlen_t {
  n_wh,    /* 0: the warehouse -- source */
  n_hub_a, /* 1: north hub */
  n_hub_b, /* 2: south hub */
  n_mart,  /* 3: retailer MegaMart */
  n_depot, /* 4: retailer DepotDirect */
  n_port,  /* 5: retailer PortShop */
  n_exit,  /* 6: retailer ExitTerm -- the single exit, sink */
  k_node_count
};

inline constexpr std::array<const char *, k_node_count> k_node_names{
    "WH", "HubA", "HubB", "Mart", "Depot", "Port", "Exit"};

/* edge ids are row-major (WH's row first, then HubA's, ...), which for
   the table below means: edge id e == table index e.  The program pins
   that mapping instead of trusting it. */
enum : uintlen_t {
  e_wh_huba,   /* 0 */
  e_wh_hubb,   /* 1 */
  e_huba_mart, /* 2 */
  e_huba_dep,  /* 3 */
  e_hubb_dep,  /* 4 */
  e_hubb_port, /* 5 */
  e_mart_exit, /* 6 */
  e_dep_exit,  /* 7 */
  e_port_exit, /* 8 */
  k_arc_count
};

struct arc_t {
  uintlen_t from, to;
  cap_t cap;
  const char *name;
};

inline constexpr std::array<arc_t, k_arc_count> k_arcs{{
    {n_wh, n_hub_a, 20, "WH->HubA"},
    {n_wh, n_hub_b, 20, "WH->HubB"},
    {n_hub_a, n_mart, 8, "HubA->Mart"},
    {n_hub_a, n_depot, 10, "HubA->Depot"},
    {n_hub_b, n_depot, 6, "HubB->Depot"},
    {n_hub_b, n_port, 9, "HubB->Port"},
    {n_mart, n_exit, 12, "Mart->Exit"},
    {n_depot, n_exit, 11, "Depot->Exit"},
    {n_port, n_exit, 9, "Port->Exit"},
}};

inline constexpr cap_t k_expected_flow_a = 28; /* hand-derived above */
inline constexpr cap_t k_expected_flow_b = 21; /* hand-derived above */

/* ---- the main-like entry ------------------------------------------------ */

inline int run_shipnet_body() {
  int failures = 0;
  auto check = [&failures](bool ok, const char *what) {
    std::printf("  [%s] %s\n", ok ? "PASS" : "FAIL", what);
    if (!ok)
      ++failures;
  };

  std::printf(
      "=== shipnet: one shipping day on the distribution network ===\n");
  std::printf("nodes 7: WH(0)=source, HubA(1), HubB(2), Mart(3), Depot(4),"
              " Port(5), Exit(6)=sink; arcs: %u\n\n",
              unsigned(k_arc_count));

  /* ---- 1. the CSR: rows of successors -> the library's packed graph ---- */
  std::vector<std::vector<uintlen_t>> rows(k_node_count);
  for (const arc_t &a : k_arcs)
    rows[a.from].push_back(a.to);
  /* named variable on purpose: .range()/edge_range() views capture the
     CSR, so it must outlive every use (QUICKSTART's warning) */
  const auto net = g::make_basic_forest(rows);

  check(net.is_graph() && net.is_canon_graph(),
        "make_basic_forest: is_graph + is_canon_graph (invariants hold)");

  bool ids_ok =
      net.node_count() == k_node_count && net.edge_count() == k_arc_count;
  for (uintlen_t e = 0; ids_ok && e < k_arc_count; ++e)
    ids_ok = net.get_edge_from(e) == k_arcs[e].from &&
             net.get_edge_to(e) == k_arcs[e].to;
  check(ids_ok,
        "edge identity: arc i keeps edge id i (get_edge_from/get_edge_to)");

  /* ---- my own flow auditor: capacity + conservation + terminal balances.
         Written from the result struct's per-edge net flows alone; the
         graph's arc table is the only other input. */
  struct audit_t {
    const char *cap_violation{};  /* first arc over capacity, else nullptr */
    const char *cons_violation{}; /* first unbalanced interior node, or null */
    std::uint64_t src_out{}, snk_in{};
  };
  auto audit_flow = [&](const std::vector<cap_t> &flow,
                        const std::vector<cap_t> &cap) {
    audit_t r{};
    if (flow.size() != k_arc_count || cap.size() != k_arc_count) {
      r.cap_violation = "size mismatch";
      return r;
    }
    for (uintlen_t e = 0; e < k_arc_count; ++e)
      if (flow[e] > cap[e]) {
        r.cap_violation = k_arcs[e].name;
        break;
      }
    for (uintlen_t v = 0; v < k_node_count; ++v) {
      std::int64_t balance = 0; /* inflow - outflow */
      for (uintlen_t e = 0; e < k_arc_count; ++e) {
        if (k_arcs[e].to == v)
          balance += std::int64_t(flow[e]);
        if (k_arcs[e].from == v)
          balance -= std::int64_t(flow[e]);
      }
      if (v == n_wh)
        r.src_out = std::uint64_t(-balance);
      else if (v == n_exit)
        r.snk_in = std::uint64_t(balance);
      else if (balance != 0) {
        r.cons_violation = k_node_names[v];
        break;
      }
    }
    return r;
  };

  /* ---- my own brute force: enumerate every s-t cut of the 7-node net.
         Each of the 5 interior nodes is free to sit on either side, so
         2^5 = 32 cuts; a cut's capacity is the sum of the capacities of
         the arcs that cross S -> T. */
  struct brute_t {
    cap_t min_value{};
    uintlen_t tie_count{};
  };
  auto brute_min_cut = [&](const std::vector<cap_t> &cap) {
    brute_t r{~cap_t(0), 0};
    const uintlen_t interior = k_node_count - 2;
    for (uintlen_t bits = 0; bits < (uintlen_t(1) << interior); ++bits) {
      std::array<char, k_node_count> in_s{};
      in_s[n_wh] = 1;
      for (uintlen_t v = n_wh + 1; v < n_exit; ++v)
        in_s[v] = char((bits >> (v - 1)) & 1u);
      cap_t cut = 0;
      for (uintlen_t e = 0; e < k_arc_count; ++e)
        if (in_s[k_arcs[e].from] && !in_s[k_arcs[e].to])
          cut = cap_t(cut + cap[e]);
      if (cut < r.min_value) {
        r.min_value = cut;
        r.tie_count = 1;
      } else if (cut == r.min_value) {
        ++r.tie_count;
      }
    }
    return r;
  };

  /* ---- 2. config A: the maximum daily flow (the events face, so the
         capacity arrives as a callback and the augmentation log streams
         back -- Dinic fires it once per blocking-flow path) ------------- */
  std::printf("--- config A: full capacities ---\n");
  std::vector<cap_t> caps{};
  for (const arc_t &a : k_arcs)
    caps.push_back(a.cap);

  std::uint64_t aug_sum_a = 0;
  const auto mf_a = go::calculate_maximum_flow_events<mjz::version_t{}>(
      n_wh, n_exit, net, [&caps](uintlen_t e) noexcept { return caps[e]; },
      [&aug_sum_a](cap_t f) noexcept { aug_sum_a += f; });

  for (uintlen_t e = 0; e < k_arc_count; ++e)
    std::printf("  %-12s %3llu / %u%s\n", k_arcs[e].name,
                (unsigned long long)mf_a.edge_flow[e], (unsigned)caps[e],
                mf_a.edge_flow[e] == caps[e] ? "   (saturated)" : "");

  check(mf_a.flow == k_expected_flow_a,
        "config A: max daily flow WH->Exit == 28 (hand-derived)");
  check(aug_sum_a == std::uint64_t(mf_a.flow),
        "config A: the on_augmentation pushes sum to exactly the flow value");

  const audit_t aud_a = audit_flow(mf_a.edge_flow, caps);
  check(aud_a.cap_violation == nullptr,
        "config A: per-arc flows respect capacities (my check)");
  check(aud_a.cons_violation == nullptr,
        "config A: flow conservation at every interior node (my check)");
  check(aud_a.src_out == 28 && aud_a.snk_in == 28,
        "config A: WH ships 28, Exit receives 28 (net, from per-arc flows)");

  /* ---- 3. config A: the minimum s-t cut (the range face this time) --- */
  std::printf("--- config A: the minimum s-t cut ---\n");
  const auto cut_a =
      go::calculate_st_min_cut<mjz::version_t{}>(n_wh, n_exit, net, caps);

  std::printf("  weight %llu, S side {", (unsigned long long)cut_a.weight);
  for (uintlen_t v = 0; v < k_node_count; ++v)
    if (cut_a.source_side[v])
      std::printf(" %s", k_node_names[v]);
  std::printf(" }, cut arcs {");
  for (uintlen_t e : cut_a.cut_edges)
    std::printf(" %s", k_arcs[e].name);
  std::printf(" }\n");

  check(cut_a.weight == mf_a.flow,
        "config A: min-cut weight == max-flow value 28 (duality)");

  const bool side_a_ok =
      cut_a.source_side.size() == k_node_count && cut_a.source_side[n_wh] &&
      cut_a.source_side[n_hub_a] && cut_a.source_side[n_hub_b] &&
      !cut_a.source_side[n_mart] && cut_a.source_side[n_depot] &&
      !cut_a.source_side[n_port] && !cut_a.source_side[n_exit];
  check(side_a_ok,
        "config A: cut source side == {WH, HubA, HubB, Depot} (forced by the "
        "saturation argument)");

  const bool edges_a_ok =
      cut_a.cut_edges.size() == 3 && cut_a.cut_edges[0] == e_huba_mart &&
      cut_a.cut_edges[1] == e_hubb_port && cut_a.cut_edges[2] == e_dep_exit;
  check(edges_a_ok,
        "config A: cut arcs == {HubA->Mart, HubB->Port, Depot->Exit}");

  cap_t cut_cap_a = 0;
  bool cert_a_ok = true;
  for (uintlen_t e : cut_a.cut_edges) {
    cut_cap_a = cap_t(cut_cap_a + caps[e]);
    cert_a_ok = cert_a_ok && cut_a.source_side[k_arcs[e].from] &&
                !cut_a.source_side[k_arcs[e].to];
  }
  for (uintlen_t e = 0; e < k_arc_count; ++e) {
    const bool s_to_t =
        cut_a.source_side[k_arcs[e].from] && !cut_a.source_side[k_arcs[e].to];
    const bool t_to_s =
        !cut_a.source_side[k_arcs[e].from] && cut_a.source_side[k_arcs[e].to];
    if (s_to_t && mf_a.edge_flow[e] != caps[e]) /* must be saturated */
      cert_a_ok = false;
    if (t_to_s && mf_a.edge_flow[e] != 0) /* nothing flows back */
      cert_a_ok = false;
  }
  check(cut_cap_a == cap_t(28),
        "config A: the three cut arcs' capacities sum to 28 (8+9+11)");
  check(cert_a_ok,
        "config A: cut certificate (S->T arcs saturated, no flow into S)");

  const brute_t brute_a = brute_min_cut(caps);
  check(brute_a.min_value == cap_t(28) && brute_a.tie_count == 2 &&
            cut_a.weight == brute_a.min_value,
        "config A: my brute force over all 32 s-t cuts: min == 28 == the "
        "lib's weight (2 cuts tie)");

  /* ---- 4. config B: the storm, WH->HubA 20 -> 6 -----------------------
     max flow via the range face, min cut via the events face: all four
     public flow faces of the library get exercised by this program. --- */
  std::printf("--- config B: storm, WH->HubA capacity 20 -> 6 ---\n");
  std::vector<cap_t> caps_b = caps;
  caps_b[e_wh_huba] = 6;

  const auto mf_b =
      go::calculate_maximum_flow<mjz::version_t{}>(n_wh, n_exit, net, caps_b);
  std::uint64_t aug_sum_b = 0;
  const auto cut_b = go::calculate_st_min_cut_events<mjz::version_t{}>(
      n_wh, n_exit, net, [&caps_b](uintlen_t e) noexcept { return caps_b[e]; },
      [&aug_sum_b](cap_t f) noexcept { aug_sum_b += f; });

  for (uintlen_t e = 0; e < k_arc_count; ++e)
    std::printf("  %-12s %3llu / %u%s\n", k_arcs[e].name,
                (unsigned long long)mf_b.edge_flow[e], (unsigned)caps_b[e],
                mf_b.edge_flow[e] == caps_b[e] ? "   (saturated)" : "");

  check(mf_b.flow == k_expected_flow_b,
        "config B: new max flow == 21 (hand-derived; was 28)");
  const audit_t aud_b = audit_flow(mf_b.edge_flow, caps_b);
  check(aud_b.cap_violation == nullptr,
        "config B: per-arc flows respect capacities (my check)");
  check(aud_b.cons_violation == nullptr,
        "config B: flow conservation at every interior node (my check)");
  check(aud_b.src_out == 21 && aud_b.snk_in == 21,
        "config B: WH ships 21, Exit receives 21 (net, from per-arc flows)");
  check(aug_sum_b == std::uint64_t(cut_b.weight) && cut_b.weight == mf_b.flow,
        "config B: augmentation sum == cut weight == flow value (21)");

  const brute_t brute_b = brute_min_cut(caps_b);
  check(brute_b.min_value == cap_t(21) && brute_b.tie_count == 2 &&
            cut_b.weight == brute_b.min_value,
        "config B: my brute force over all 32 cuts: min == 21 == the lib's "
        "weight (2 cuts tie)");

  const bool side_b_ok =
      cut_b.source_side.size() == k_node_count && cut_b.source_side[n_wh] &&
      !cut_b.source_side[n_hub_a] && cut_b.source_side[n_hub_b] &&
      !cut_b.source_side[n_mart] && !cut_b.source_side[n_depot] &&
      !cut_b.source_side[n_port] && !cut_b.source_side[n_exit];
  check(side_b_ok, "config B: cut source side == {WH, HubB}");

  const bool edges_b_ok =
      cut_b.cut_edges.size() == 3 && cut_b.cut_edges[0] == e_wh_huba &&
      cut_b.cut_edges[1] == e_hubb_dep && cut_b.cut_edges[2] == e_hubb_port;
  check(edges_b_ok, "config B: cut arcs == {WH->HubA, HubB->Depot, HubB->Port} "
                    "(6+6+9 = 21)");

  std::printf("\n%s (%d failures)\n",
              failures ? "RESULT: FAILED" : "RESULT: ALL FACTS VERIFIED",
              failures);
  return failures;
}

} // namespace shipnet_usage

/* the main-like face of this usage file -- the UX gate TU calls it
   unqualified from a plain main() */
inline int run_shipnet() { return shipnet_usage::run_shipnet_body(); }

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_usage_shipnet(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return shipnet_usage::run_shipnet_body();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GRAPH_USERS_USAGE_SHIPNET_FILE_
