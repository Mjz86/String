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
/* UX usage driver, first-time-user style: the opt control family.
   route.hpp / rmas.hpp / hoist.hpp / lcssa.hpp / linform.hpp / vn.hpp
   Every public face driven on a small hand-checked input. */
#ifndef MJZ_UX_usage_opt_control_FILE_
#define MJZ_UX_usage_opt_control_FILE_

#include "../../../opt/hoist.hpp"
#include "../../../opt/lcssa.hpp"
#include "../../../opt/linform.hpp"
#include "../../../opt/rmas.hpp"
#include "../../../opt/route.hpp"
#include "../../../opt/vn.hpp"

namespace ux_opt_control_ns {

namespace uxg = mjz::graph_ns;
namespace uxopt = mjz::graph_ns::opt_ns;
using uxlen = mjz::graph_ns::uintlen_t;
using uxf = mjz::graph_ns::traversal_result_t<mjz::graph_ns::version_t{}>;
using uxvsite = mjz::graph_ns::opt_ns::vn_site_t<mjz::graph_ns::version_t{}>;

inline uxf ux_forest(const std::vector<std::vector<uxlen>> &rows) {
  return uxg::make_basic_forest(rows);
}

inline void ux_report(unsigned &total, unsigned &failed, bool ok,
                      const char *what) {
  ++total;
  failed += unsigned(!ok);
  printf("[%s] check %u: %s\n", ok ? "PASS" : "FAIL", total, what);
}

// is `order` a topological order of the graph with `removed` arcs deleted
inline bool ux_is_topo_dag(const std::vector<std::vector<uxlen>> &rows,
                           const std::vector<uxlen> &removed,
                           const std::vector<uxlen> &order) {
  const uxlen n = uxlen(rows.size());
  uxlen nedges = 0;
  for (const auto &r : rows)
    nedges += uxlen(r.size());
  std::vector<char> rm(nedges, 0);
  for (uxlen e : removed)
    if (e < nedges)
      rm[e] = 1;
  if (order.size() != n)
    return false;
  std::vector<uxlen> pos(n, uxopt::none_v);
  for (uxlen i = 0; i < n; ++i) {
    if (order[i] >= n)
      return false;
    pos[order[i]] = i;
  }
  uxlen eid = 0;
  for (uxlen u = 0; u < n; ++u)
    for (uxlen v : rows[u]) {
      if (v < n && !rm[eid] && pos[u] >= pos[v])
        return false;
      ++eid;
    }
  return true;
}

/* ================= route.hpp ================= */
inline void ux_route(unsigned &total, unsigned &failed) {
  // constants face
  const bool cok = uxopt::route_pending_v == uxlen(-2) &&
                   uxopt::route_born_base_v == 2 && uxopt::none_v == uxlen(-1);
  ux_report(total, failed, cok,
            "route: route_pending_v=-2, route_born_base_v=2, none_v=-1");

  // R1: the diamond: 0 (src0) -> 2 <- 1 (src1); 2 -> 3 with preds {2,2}
  {
    std::vector<std::vector<uxlen>> preds{{}, {}, {0, 1}, {2, 2}};
    std::vector<char> dead{0, 0, 0, 0};
    std::vector<char> dom0{1, 0, 0, 0};
    std::vector<char> dom1{0, 1, 0, 0};
    auto plan = uxopt::calculate_supplier_routes(preds, dead, dom0, dom1, 2);
    const bool ok = plan.route.size() == 4 && plan.route[0] == 0 &&
                    plan.route[1] == 1 && plan.route[2] == 2 &&
                    plan.route[3] == 2;
    ux_report(total, failed, ok,
              "route: diamond join born site 0 (route 2), pred 2 inherits it");
    const bool ok2 = plan.site_block.size() == 1 && plan.site_block[0] == 2 &&
                     plan.site_proutes.edges.size() == 2 &&
                     plan.site_proutes.edges[0] == 0 &&
                     plan.site_proutes.edges[1] == 1 &&
                     plan.site_proutes.nodes_index.size() == 1 &&
                     plan.site_proutes.nodes_index[0] == 0;
    ux_report(total, failed, ok2,
              "route: born site block=2, pred routes CSR row {0,1}");
    // the need closure over the plan
    std::vector<std::pair<uxlen, uxlen>> reads{{0, 5}, {2, 7}, {3, 5}};
    std::vector<std::vector<char>> need;
    uxf bvals{};
    uxopt::calculate_route_needs(2, 8, plan, reads, need, bvals);
    const bool ok3 = need.size() == 2 && need[0].size() == 8 &&
                     need[0][5] == 1 && need[0][7] == 1 && need[0][6] == 0 &&
                     need[1].size() == 8 && need[1][7] == 1 && need[1][5] == 0;
    ux_report(total, failed, ok3,
              "route needs: src0 carries {5,7}, src1 carries {7}");
    const bool ok4 = bvals.nodes_index.size() == 1 &&
                     bvals.nodes_index[0] == 0 && bvals.edges.size() == 1 &&
                     bvals.edges[0] == 7;
    ux_report(total, failed, ok4,
              "route needs: born site 0 merges val 7 (bvals row {7})");
    // degenerate reads: nothing read -> empty bvals rows
    std::vector<std::vector<char>> need2;
    uxf bvals2{};
    std::vector<std::pair<uxlen, uxlen>> no_reads{};
    uxopt::calculate_route_needs(2, 0, plan, no_reads, need2, bvals2);
    const bool ok5 = need2.size() == 2 && need2[0].empty() &&
                     bvals2.nodes_index.size() == 1 && bvals2.edges.empty();
    ux_report(total, failed, ok5,
              "route needs degenerate: no reads -> empty need rows/bvals");
  }

  // R2: arity bound: block2 has 3 preds, phi arity capped at 2 -> dead
  {
    std::vector<std::vector<uxlen>> preds{{}, {}, {0, 1, 3}, {0, 1}};
    std::vector<char> dead{0, 0, 0, 0};
    std::vector<char> dom0{1, 0, 0, 0};
    std::vector<char> dom1{0, 1, 0, 0};
    auto plan = uxopt::calculate_supplier_routes(preds, dead, dom0, dom1, 2);
    const bool ok = plan.route.size() == 4 && plan.route[0] == 0 &&
                    plan.route[1] == 1 && plan.route[2] == uxopt::none_v &&
                    plan.route[3] == 2;
    ux_report(total, failed, ok,
              "route: 3 preds vs arity 2 -> block dead (route none)");
    const bool ok2 = plan.site_block.size() == 1 && plan.site_block[0] == 3 &&
                     plan.site_proutes.edges.size() == 2;
    ux_report(total, failed, ok2,
              "route: the born site moved to block 3 (arity fits there)");
  }

  // R3: a dead pred kills the routing of its successor
  {
    std::vector<std::vector<uxlen>> preds{{}, {}, {0, 3}, {}};
    std::vector<char> dead{0, 0, 0, 1};
    std::vector<char> dom0{1, 0, 0, 0};
    std::vector<char> dom1{0, 1, 0, 0};
    auto plan = uxopt::calculate_supplier_routes(preds, dead, dom0, dom1, 2);
    const bool ok = plan.route.size() == 4 && plan.route[0] == 0 &&
                    plan.route[1] == 1 && plan.route[2] == uxopt::none_v &&
                    plan.route[3] == uxopt::none_v && plan.site_block.empty();
    ux_report(total, failed, ok,
              "route: dead pred -> join dies, no phi born anywhere");
  }

  // R4: lone node, no preds, no dominance -> dead to the routing
  {
    std::vector<std::vector<uxlen>> preds{{}};
    std::vector<char> dead{0};
    std::vector<char> dom0{0};
    std::vector<char> dom1{0};
    auto plan = uxopt::calculate_supplier_routes(preds, dead, dom0, dom1, 2);
    const bool ok = plan.route.size() == 1 && plan.route[0] == uxopt::none_v &&
                    plan.site_block.empty();
    ux_report(total, failed, ok,
              "route degenerate: lone pred-less node routes to none");
  }

  // R5: empty CFG
  {
    std::vector<std::vector<uxlen>> preds{};
    std::vector<char> no_mask{};
    auto plan =
        uxopt::calculate_supplier_routes(preds, no_mask, no_mask, no_mask, 2);
    const bool ok = plan.route.empty() && plan.site_block.empty() &&
                    plan.site_proutes.edges.empty();
    ux_report(total, failed, ok, "route degenerate: empty CFG -> empty plan");
  }

  // R6: out-of-range (junk) pred is dead to the routing, not skipped
  {
    std::vector<std::vector<uxlen>> preds{{}, {0, 99}};
    std::vector<char> dom0{1, 0};
    std::vector<char> dom1{0, 0};
    std::vector<char> no_mask{};
    auto plan = uxopt::calculate_supplier_routes(preds, no_mask, dom0, dom1, 2);
    const bool ok = plan.route.size() == 2 && plan.route[0] == 0 &&
                    plan.route[1] == uxopt::none_v;
    ux_report(total, failed, ok,
              "route junk rule: out-of-range pred kills the block's route");
  }
}

/* ================= rmas.hpp ================= */
inline void ux_rmas(unsigned &total, unsigned &failed) {
  // the exact minimum feedback arc set: a 3-cycle, weights {5,1,1}
  {
    std::vector<std::vector<uxlen>> rows{{1}, {2}, {0}};
    auto g = ux_forest(rows);
    std::vector<unsigned> w{5, 1, 1};
    std::vector<uxlen> seen_removed;
    auto res = uxopt::calculate_minimum_feedback_arc_set_events(
        g, [&w](uxlen e) noexcept { return w[e]; },
        [&seen_removed](uxlen e) noexcept { seen_removed.push_back(e); });
    const bool ok = res.total_weight == 1;
    ux_report(total, failed, ok,
              "min FAS (events face): 3-cycle {5,1,1} -> pay 1");
    const bool ok2 = res.removed_arcs.size() == 1 && res.removed_arcs[0] == 2 &&
                     seen_removed.size() == 1 && seen_removed[0] == 2;
    ux_report(total, failed, ok2,
              "min FAS: removes arc 2 (2->0), event stream matches result");
    const bool ok3 = res.order.size() == 3 && res.order[0] == 0 &&
                     res.order[1] == 1 && res.order[2] == 2;
    ux_report(total, failed, ok3,
              "min FAS: survivors' topo order certificate [0,1,2]");
    // the range face must agree byte-for-byte
    auto res2 = uxopt::calculate_minimum_feedback_arc_set(g, w);
    const bool ok4 = res2.total_weight == res.total_weight &&
                     res2.removed_arcs == res.removed_arcs &&
                     res2.order == res.order;
    ux_report(total, failed, ok4,
              "min FAS (range face) equals the events face");
  }

  // a lone node with a self loop: removed outright
  {
    std::vector<std::vector<uxlen>> rows{{0}};
    auto g = ux_forest(rows);
    std::vector<unsigned> w{7};
    auto res = uxopt::calculate_minimum_feedback_arc_set(g, w);
    const bool ok = res.total_weight == 7 && res.removed_arcs.size() == 1 &&
                    res.removed_arcs[0] == 0 && res.order.size() == 1 &&
                    res.order[0] == 0;
    ux_report(total, failed, ok,
              "min FAS degenerate: self loop removed, weight 7, order [0]");
  }

  // empty graph
  {
    std::vector<std::vector<uxlen>> rows{};
    auto g = ux_forest(rows);
    std::vector<unsigned> w{};
    auto res = uxopt::calculate_minimum_feedback_arc_set(g, w);
    const bool ok =
        res.total_weight == 0 && res.removed_arcs.empty() && res.order.empty();
    ux_report(total, failed, ok,
              "min FAS degenerate: empty graph -> empty everything");
  }

  // cycle nodes
  {
    auto cyc = uxopt::calculate_cycle_nodes(ux_forest({{1}, {2}, {0}}));
    const bool ok =
        cyc.size() == 3 && cyc[0] == 1 && cyc[1] == 1 && cyc[2] == 1;
    ux_report(total, failed, ok, "cycle nodes: 3-cycle marks all three");
    auto cyc2 = uxopt::calculate_cycle_nodes(ux_forest({{1, 2}, {}, {}}));
    const bool ok2 = cyc2.size() == 3 && !cyc2[0] && !cyc2[1] && !cyc2[2];
    ux_report(total, failed, ok2, "cycle nodes: DAG marks none");
    auto cyc3 = uxopt::calculate_cycle_nodes(ux_forest({{0}}));
    const bool ok3 = cyc3.size() == 1 && cyc3[0] == 1;
    ux_report(total, failed, ok3, "cycle nodes: self loop marks the node");
    auto cyc4 = uxopt::calculate_cycle_nodes(ux_forest({}));
    ux_report(total, failed, cyc4.empty(),
              "cycle nodes degenerate: empty graph -> empty mask");
  }

  // transitive reduction of a DAG: the diamond, arc 0->3 is redundant
  {
    std::vector<std::vector<uxlen>> rows{{1, 2, 3}, {3}, {3}, {}};
    auto g = ux_forest(rows);
    std::vector<uxlen> seen_kept;
    auto res = uxopt::calculate_transitive_reduction_dag_events(
        g, [&seen_kept](uxlen e) noexcept { seen_kept.push_back(e); });
    const bool ok = res.keep_edges.size() == 4 && res.keep_edges[0] == 0 &&
                    res.keep_edges[1] == 1 && res.keep_edges[2] == 3 &&
                    res.keep_edges[3] == 4 && seen_kept == res.keep_edges;
    ux_report(total, failed, ok,
              "transitive reduction: diamond drops arc 2 (0->3), keeps "
              "{0,1,3,4}, on_keep stream matches");
    // a chain keeps everything; empty degenerates
    auto res2 =
        uxopt::calculate_transitive_reduction_dag(ux_forest({{1}, {2}, {}}));
    const bool ok2 = res2.keep_edges.size() == 2 && res2.keep_edges[0] == 0 &&
                     res2.keep_edges[1] == 1;
    ux_report(total, failed, ok2, "transitive reduction: chain keeps both");
    auto res3 = uxopt::calculate_transitive_reduction_dag(ux_forest({}));
    auto res4 = uxopt::calculate_transitive_reduction_dag(ux_forest({{}}));
    ux_report(total, failed, res3.keep_edges.empty() && res4.keep_edges.empty(),
              "transitive reduction degenerate: empty / lone node keep none");
  }

  // minimum equivalent arc set: the diamond (a DAG)
  {
    std::vector<std::vector<uxlen>> rows{{1, 2, 3}, {3}, {3}, {}};
    auto g = ux_forest(rows);
    std::vector<uxlen> seen_kept;
    auto res = uxopt::calculate_minimum_equivalent_arc_set_events(
        g, [&seen_kept](uxlen e) noexcept { seen_kept.push_back(e); });
    const bool ok = res.keep_edges.size() == 4 && res.keep_edges[0] == 0 &&
                    res.keep_edges[1] == 1 && res.keep_edges[2] == 3 &&
                    res.keep_edges[3] == 4 && res.scc_count == 4 &&
                    res.approx_scc_arcs == 0 && seen_kept == res.keep_edges;
    ux_report(total, failed, ok,
              "min equivalent arc set: diamond keeps {0,1,3,4}, 4 SCCs, "
              "0 approx arcs, stream matches");
  }

  // minimum equivalent arc set: a 2-cycle plus a tail
  {
    std::vector<std::vector<uxlen>> rows{{1}, {0, 2}, {}};
    auto g = ux_forest(rows);
    auto res = uxopt::calculate_minimum_equivalent_arc_set(g);
    const bool ok = res.keep_edges.size() == 3 && res.keep_edges[0] == 0 &&
                    res.keep_edges[1] == 1 && res.keep_edges[2] == 2 &&
                    res.scc_count == 2 && res.approx_scc_arcs == 2;
    ux_report(total, failed, ok,
              "min equivalent arc set: 2-cycle+tail keeps {0,1,2}, 2 SCCs, "
              "2 in-SCC arcs (the documented 2x approximation)");
  }

  // the reducible minimum FAS: a while loop, back arc weight 10
  {
    std::vector<std::vector<uxlen>> rows{{1}, {2, 3}, {1}, {}};
    auto g = ux_forest(rows);
    std::vector<unsigned> w{1, 1, 1, 10};
    auto res = uxopt::calculate_minimum_feedback_arc_set_reducible(0, g, w);
    const bool ok = res.reducible && res.total_weight == 1 &&
                    res.removed_arcs.size() == 1 && res.removed_arcs[0] == 1;
    ux_report(total, failed, ok,
              "reducible min FAS (standalone): while loop pays 1 by cutting "
              "arc 1 (1->2), not the weight-10 back arc");
    const bool ok2 = ux_is_topo_dag(rows, res.removed_arcs, res.order) &&
                     res.packing_weight <= res.total_weight &&
                     res.order.size() == 4;
    ux_report(total, failed, ok2,
              "reducible min FAS: order is a topo order of the survivors, "
              "packing witness <= answer");
    // the exact sweep agrees on the same graph
    auto exact = uxopt::calculate_minimum_feedback_arc_set(g, w);
    const bool ok3 = exact.total_weight == res.total_weight &&
                     exact.removed_arcs == res.removed_arcs;
    ux_report(total, failed, ok3,
              "reducible min FAS equals the exact 2^V sweep on this graph");
    // the standalone events face (computes the idom table itself)
    std::vector<uxlen> seen_rem2;
    auto rese = uxopt::calculate_minimum_feedback_arc_set_reducible_events(
        0, g, [&w](uxlen e) noexcept { return w[e]; },
        [&seen_rem2](uxlen e) noexcept { seen_rem2.push_back(e); });
    const bool oke = rese.reducible && rese.total_weight == 1 &&
                     rese.removed_arcs.size() == 1 &&
                     rese.removed_arcs[0] == 1 &&
                     seen_rem2 == rese.removed_arcs;
    ux_report(total, failed, oke,
              "reducible min FAS (standalone events face): builds the idom "
              "table inline, same answer, stream matches");
    // the given-dominators form (idoms from dom.hpp's output shape)
    auto preds = g.make_inv();
    auto idoms =
        uxg::calculate_dominators_from_entry<uxg::version_t{}>(0, g, preds);
    const bool ok4 = idoms.size() == 4 && idoms[0] == 0 && idoms[1] == 0 &&
                     idoms[2] == 1 && idoms[3] == 1;
    ux_report(total, failed, ok4,
              "dom.hpp idom table (feeding the given-dominators face): "
              "[0,0,1,1]");
    std::vector<uxlen> seen_rem;
    auto res2 = uxopt::
        calculate_minimum_feedback_arc_set_reducible_given_dominators_events(
            0, g, [&w](uxlen e) noexcept { return w[e]; }, idoms,
            [&seen_rem](uxlen e) noexcept { seen_rem.push_back(e); });
    const bool ok5 = res2.reducible && res2.total_weight == 1 &&
                     res2.removed_arcs.size() == 1 &&
                     res2.removed_arcs[0] == 1 && seen_rem == res2.removed_arcs;
    ux_report(total, failed, ok5,
              "reducible min FAS (given-dominators events face): same answer, "
              "stream matches");
    auto res3 =
        uxopt::calculate_minimum_feedback_arc_set_reducible_given_dominators(
            0, g, w, idoms);
    const bool ok6 = res3.total_weight == res.total_weight &&
                     res3.removed_arcs == res.removed_arcs &&
                     res3.order == res.order &&
                     res3.packing_weight == res.packing_weight;
    ux_report(total, failed, ok6,
              "reducible min FAS: given-dominators range face equals "
              "standalone byte for byte");
  }

  // irreducible input reports itself and answers nothing
  {
    std::vector<std::vector<uxlen>> rows{{1, 2}, {2}, {1}, {}};
    auto g = ux_forest(rows);
    std::vector<unsigned> w{1, 1, 1, 1};
    auto res = uxopt::calculate_minimum_feedback_arc_set_reducible(0, g, w);
    const bool ok = !res.reducible && res.removed_arcs.empty() &&
                    res.order.empty() && res.total_weight == 0 &&
                    res.packing_weight == 0;
    ux_report(total, failed, ok,
              "reducible min FAS: irreducible two-entry cycle reports "
              "reducible=false and returns empty");
  }

  // self loop only: Kahn is the answer
  {
    std::vector<std::vector<uxlen>> rows{{0, 1}, {}};
    auto g = ux_forest(rows);
    std::vector<unsigned> w{7, 1};
    auto res = uxopt::calculate_minimum_feedback_arc_set_reducible(0, g, w);
    const bool ok = res.reducible && res.total_weight == 7 &&
                    res.removed_arcs.size() == 1 && res.removed_arcs[0] == 0 &&
                    res.order.size() == 2 && res.order[0] == 0 &&
                    res.order[1] == 1;
    ux_report(total, failed, ok,
              "reducible min FAS: self loop + straight line -> remove loop "
              "(7), Kahn order [0,1]");
  }
}

/* ================= hoist.hpp ================= */
inline void ux_hoist(unsigned &total, unsigned &failed) {
  // blocks: 0 preheader, 1 header, 2 body, 3 exit; loop = {1,2}
  std::vector<char> in_loop{0, 1, 1, 0};
  std::vector<uxlen> defv{0, 2, 2}; // v0 in blk0, v1/v2 in blk2
  std::vector<char> cmask{0, 0, 1}; // v2 is a Const
  std::vector<uxlen> dom_begin{1, 2, 3, 4};
  std::vector<uxlen> dom_end{4, 4, 3, 4};
  auto sob = ux_forest({{}, {0, 1}, {2, 3}, {}}); // block -> sites
  auto aos = ux_forest({{0}, {1}, {2}, {}});      // site -> operand vars
  std::vector<char> eligible{1, 1, 1, 1};
  {
    std::vector<uxlen> loop_row{2};
    auto P =
        uxopt::calculate_hoist_plan(loop_row, 1, 0, in_loop, defv, cmask,
                                    dom_begin, dom_end, sob, aos, eligible);
    const bool ok = P.sites.size() == 3 && P.sites[0].first == 1 &&
                    P.sites[0].second == 0 && P.sites[1].first == 2 &&
                    P.sites[1].second == 2 && P.sites[2].first == 2 &&
                    P.sites[2].second == 3;
    ux_report(total, failed, ok,
              "hoist plan: scan order [(1,0),(2,2),(2,3)], header first");
    const bool ok2 =
        P.dup_args.nodes_index.size() == 3 && P.dup_args.nodes_index[0] == 0 &&
        P.dup_args.nodes_index[1] == 0 && P.dup_args.nodes_index[2] == 1 &&
        P.dup_args.edges.size() == 1 && P.dup_args.edges[0] == 2;
    ux_report(total, failed, ok2,
              "hoist plan: the const defined INSIDE the loop rides the dup "
              "row of planned site 1 (CSR row {v2})");
    // site 1 (operand v1 defined inside the loop) is excluded
    bool excluded = true;
    for (auto &s : P.sites)
      excluded &= !(s.first == 1 && s.second == 1);
    ux_report(total, failed, excluded,
              "hoist plan: a site with a loop-defined operand is not "
              "planned");
  }

  // the round driver: one round hoists all three, second round is quiet
  {
    auto sob2 = ux_forest({{}, {0, 1}, {2, 3}, {}});
    bool applied = false;
    uxlen applied_n = 0;
    auto build = [&]() -> std::pair<std::vector<uxlen>, std::vector<char>> {
      return {defv, cmask};
    };
    auto apply = [&](const uxopt::hoist_plan_t &P) {
      applied = true;
      applied_n = uxlen(P.sites.size());
      // the client's surgery: the hoisted sites leave the loop
      sob2.edges.clear();
      sob2.nodes_index.assign(4, 0);
    };
    auto R = uxopt::run_hoist_rounds(std::vector<uxlen>{2}, 1, 0, in_loop,
                                     build, apply, 5, dom_begin, dom_end, sob2,
                                     aos, eligible);
    const bool ok = R.rounds == 1 && R.hoists == 3 && applied && applied_n == 3;
    ux_report(total, failed, ok,
              "run_hoist_rounds: 1 round, 3 hoists, quiet second round");
  }

  // quiet loop: nothing eligible
  {
    std::vector<char> neligible{0, 0, 0, 0};
    auto build = [&]() -> std::pair<std::vector<uxlen>, std::vector<char>> {
      return {defv, cmask};
    };
    auto apply = [](const uxopt::hoist_plan_t &) {};
    auto R = uxopt::run_hoist_rounds(std::vector<uxlen>{2}, 1, 0, in_loop,
                                     build, apply, 5, dom_begin, dom_end, sob,
                                     aos, neligible);
    ux_report(total, failed, R.rounds == 0 && R.hoists == 0,
              "run_hoist_rounds degenerate: nothing eligible -> zero rounds");
  }

  // degenerate: empty member row, header-only scan; and a loop row that
  // carries the header itself (must not double-scan it)
  {
    auto P = uxopt::calculate_hoist_plan(std::vector<uxlen>{}, 1, 0, in_loop,
                                         defv, cmask, dom_begin, dom_end, sob,
                                         aos, eligible);
    const bool ok =
        P.sites.size() == 1 && P.sites[0].first == 1 && P.sites[0].second == 0;
    ux_report(total, failed, ok,
              "hoist plan degenerate: empty member row -> header sites only");
    auto P2 = uxopt::calculate_hoist_plan(std::vector<uxlen>{1, 2}, 1, 0,
                                          in_loop, defv, cmask, dom_begin,
                                          dom_end, sob, aos, eligible);
    const bool ok2 = P2.sites.size() == 3;
    ux_report(total, failed, ok2,
              "hoist plan: loop row carrying the header scans it once "
              "(no duplicate plan entries)");
  }
}

/* ================= lcssa.hpp ================= */
inline void ux_lcssa(unsigned &total, unsigned &failed) {
  // CFG: 0->1, 1->2, 2->1(back), 2->3, 1->4, 3->5, 4->5; loop = {1,2}
  {
    auto df = ux_forest({{}, {}, {1}, {5}, {5}, {}});
    auto prd = ux_forest({{}, {0, 2}, {1}, {2}, {1}, {3, 4}});
    std::vector<char> inl{0, 1, 1, 0, 0, 0};
    auto res = uxopt::calculate_loop_exit_phi_blocks(
        df, prd, [&inl](uxlen b) noexcept { return bool(inl[b]); });
    const bool ok =
        res.size() == 3 && res[0] == 3 && res[1] == 4 && res[2] == 5;
    ux_report(total, failed, ok,
              "lcssa: exits {3,4} plus IDF closure {5} -> phi blocks "
              "[3,4,5], ascending");
  }

  // a self loop with a single exit: the exit is the only phi block
  {
    auto df = ux_forest({{}, {1}, {}});
    auto prd = ux_forest({{}, {0, 1}, {1}});
    std::vector<char> inl{0, 1, 0};
    auto res = uxopt::calculate_loop_exit_phi_blocks(
        df, prd, [&inl](uxlen b) noexcept { return bool(inl[b]); });
    const bool ok = res.size() == 1 && res[0] == 2;
    ux_report(total, failed, ok,
              "lcssa: self-loop's single exit 2 has empty frontier -> [2]");
  }

  // degenerates: nothing in the loop / everything in the loop / empty
  {
    auto df = ux_forest({{}, {}, {1}, {5}, {5}, {}});
    auto prd = ux_forest({{}, {0, 2}, {1}, {2}, {1}, {3, 4}});
    std::vector<char> none{0, 0, 0, 0, 0, 0};
    auto r1 = uxopt::calculate_loop_exit_phi_blocks(
        df, prd, [&none](uxlen b) noexcept { return bool(none[b]); });
    std::vector<char> all{1, 1, 1, 1, 1, 1};
    auto r2 = uxopt::calculate_loop_exit_phi_blocks(
        df, prd, [&all](uxlen b) noexcept { return bool(all[b]); });
    auto df0 = ux_forest({});
    auto prd0 = ux_forest({});
    auto r3 = uxopt::calculate_loop_exit_phi_blocks(
        df0, prd0, [](uxlen) noexcept { return false; });
    ux_report(total, failed, r1.empty() && r2.empty() && r3.empty(),
              "lcssa degenerate: no loop / whole graph looped / empty CFG "
              "-> no phi blocks");
  }
}

/* ================= linform.hpp ================= */
inline void ux_linform(unsigned &total, unsigned &failed) {
  // lin_term: merge, zero-delete, sorted insert
  {
    uxopt::lin_form_t L{};
    uxopt::lin_term(L, 3, 10);
    uxopt::lin_term(L, 2, 10);
    uxopt::lin_term(L, -5, 10); // coefficient hits zero -> term deleted
    const bool ok = L.t.empty() && L.c == 0;
    ux_report(total, failed, ok,
              "lin_term: same-id merge, zero coefficient deletes the term");
    uxopt::lin_term(L, 1, 20);
    uxopt::lin_term(L, 1, 30);
    uxopt::lin_term(L, 2, 25);
    const bool ok2 = L.t.size() == 3 && L.t[0].first == 20 &&
                     L.t[0].second == 1 && L.t[1].first == 25 &&
                     L.t[1].second == 2 && L.t[2].first == 30 &&
                     L.t[2].second == 1;
    ux_report(total, failed, ok2,
              "lin_term: insertion keeps terms sorted by id");
  }

  // lin_term wrap arithmetic
  {
    uxopt::lin_form_t L{};
    uxopt::lin_term(L, 1, 10);
    uxopt::lin_term(L, INT64_MAX, 10);
    const bool ok = L.t.size() == 1 && L.t[0].second == INT64_MIN;
    ux_report(total, failed, ok,
              "lin_term: 1 + INT64_MAX wraps to INT64_MIN (mod 2^64)");
  }

  // lin_const: fold and wrap
  {
    uxopt::lin_form_t L{};
    uxopt::lin_const(L, 4, INT64_MAX);
    const bool ok = L.c == -4 && L.t.empty();
    ux_report(total, failed, ok,
              "lin_const: 4 * INT64_MAX wraps to -4, constants fold");
  }

  // lin_scale
  {
    uxopt::lin_form_t L{};
    L.t = {{20, 1}, {30, 1}};
    L.c = 5;
    uxopt::lin_scale(L, 3);
    const bool ok = L.t.size() == 2 && L.t[0].second == 3 &&
                    L.t[1].second == 3 && L.c == 15;
    ux_report(total, failed, ok, "lin_scale: terms and constant scale by 3");
    uxopt::lin_scale(L, 0);
    ux_report(total, failed, L.t.empty() && L.c == 0,
              "lin_scale: scaling by 0 empties the form");
  }

  // lin_equal
  {
    uxopt::lin_form_t A{};
    A.t = {{3, 1}, {4, -1}};
    A.c = 2;
    uxopt::lin_form_t B{};
    B.t = {{3, 1}, {4, -1}};
    B.c = 2;
    uxopt::lin_form_t C{};
    C.t = {{3, 1}, {4, -1}};
    C.c = 3;
    uxopt::lin_form_t D{};
    D.t = {{3, 1}};
    D.c = 2;
    ux_report(total, failed,
              uxopt::lin_equal(A, B) && !uxopt::lin_equal(A, C) &&
                  !uxopt::lin_equal(A, D) && uxopt::lin_equal({}, {}),
              "lin_equal: canonical-shape equality / const and term "
              "differences / empty forms");
  }

  // lin_expand: 5 = 3 - 4 absorbs; 9 is the known constant 2
  {
    uxopt::lin_form_t L{};
    std::vector<uxlen> absorbed;
    auto const_fn = [](uxlen v) noexcept {
      return v == 9 ? std::pair<bool, int64_t>{true, 2}
                    : std::pair<bool, int64_t>{false, 0};
    };
    auto absorb_fn = [&](uxlen v) noexcept {
      uxopt::lin_absorb_t a{};
      if (v == 5) {
        a = {3, 4, true, true};
        absorbed.push_back(v);
      }
      return a;
    };
    uxopt::lin_expand(L, 1, 5, const_fn, absorb_fn);
    uxopt::lin_expand(L, 1, 9, const_fn, absorb_fn);
    const bool ok = L.t.size() == 2 && L.t[0].first == 3 &&
                    L.t[0].second == 1 && L.t[1].first == 4 &&
                    L.t[1].second == -1 && L.c == 2 && L.t[0].second == 1;
    ux_report(total, failed, ok,
              "lin_expand: (3-4) + const 9(=2) -> t={(3,1),(4,-1)}, c=2");
    ux_report(total, failed, absorbed.size() == 1 && absorbed[0] == 5,
              "lin_expand: the client's absorb callback records id 5");
    // degenerates: k = 0 and v = none leave the form untouched
    uxopt::lin_form_t L2{};
    uxopt::lin_expand(L2, 0, 5, const_fn, absorb_fn);
    uxopt::lin_expand(L2, 1, uxopt::none_v, const_fn, absorb_fn);
    ux_report(total, failed, L2.t.empty() && L2.c == 0,
              "lin_expand degenerate: k=0 / none operand contribute "
              "nothing");
  }

  // lin_cost: the client emission price of the canonical sequence
  {
    uxopt::lin_form_t E{}; // the empty form
    uxopt::lin_form_t V{}; // +x
    V.t = {{5, 1}};
    uxopt::lin_form_t N{}; // -x
    N.t = {{5, -1}};
    uxopt::lin_form_t T{}; // 2x
    T.t = {{5, 2}};
    uxopt::lin_form_t S{}; // x + y
    S.t = {{5, 1}, {6, 1}};
    uxopt::lin_form_t F{}; // 2x + y + 3
    F.t = {{5, 2}, {6, 1}};
    F.c = 3;
    uxopt::lin_form_t C{}; // the pure constant
    C.c = 7;
    const bool ok = uxopt::lin_cost(E) == 1 && uxopt::lin_cost(V) == 1 &&
                    uxopt::lin_cost(N) == 2 && uxopt::lin_cost(T) == 2 &&
                    uxopt::lin_cost(S) == 1 && uxopt::lin_cost(F) == 5 &&
                    uxopt::lin_cost(C) == 1;
    ux_report(total, failed, ok,
              "lin_cost: empty=1, +v=1, -v=2, 2v=2, v+w=1, 2v+w+3=5, "
              "const=1");
  }
}

/* ================= vn.hpp ================= */
inline void ux_vn(unsigned &total, unsigned &failed) {
  // constants face
  ux_report(total, failed,
            uxopt::vn_skip_v == 0 && uxopt::vn_const_v == 1 &&
                uxopt::vn_phi_v == 2 && uxopt::vn_bin_v == 3 &&
                uxopt::vn_comm_v == 1,
            "vn: tag constants 0/1/2/3, commutative flag 1");

  // vn_op_t: the keyed operand
  {
    uxopt::vn_op_t kc{true, 5};
    uxopt::vn_op_t kv{false, 5};
    const bool ok = kc.sort_key() == (uint64_t(1) << 63) ^ uint64_t(5) &&
                    kv.sort_key() == 5;
    ux_report(total, failed, ok,
              "vn_op_t: const sorts after every var ((1<<63)^val), var keys "
              "itself");
    const bool ok2 = (kc == uxopt::vn_op_t{true, 5}) && !(kc == kv) &&
                     !(uxopt::vn_op_t{false, 7} == kv);
    ux_report(total, failed, ok2, "vn_op_t: equality is tag+value exact");
  }

  // mixed_sort_key
  {
    std::vector<char> cmask{0, 0, 0, 1};
    std::vector<int64_t> cvals{0, 0, 0, 9};
    const bool ok =
        uxopt::mixed_sort_key(4, cmask, cvals, uxopt::none_v) == 0 &&
        uxopt::mixed_sort_key(4, cmask, cvals, 3) ==
            ((uint64_t(1) << 63) ^ uint64_t(9)) &&
        uxopt::mixed_sort_key(4, cmask, cvals, 2) == 2;
    ux_report(total, failed, ok,
              "mixed_sort_key: none=0, const=(1<<63)^value, var=id");
  }

  // value_number: the dominator-scoped table
  {
    auto domt = ux_forest({{1, 2}, {3}, {}, {}});
    std::vector<std::vector<uxlen>> sobv{{0, 1}, {2, 3, 8, 9}, {4}, {5, 6, 7}};
    std::vector<std::vector<uxlen>> args{
        {}, {}, {7, 8}, {7, 8}, {7, 8}, {7, 8}, {3, 8}, {2, 8}, {7, 8}, {7, 8}};
    std::vector<std::vector<uxlen>> preds(10);
    preds[8] = {0};
    preds[9] = {0};
    std::vector<uxvsite> sinfo{
        uxvsite{.tag = uxopt::vn_const_v, .dst = 0, .c = 5},
        uxvsite{.tag = uxopt::vn_const_v, .dst = 1, .c = 5},
        uxvsite{.tag = uxopt::vn_bin_v, .dst = 2, .op = 1},
        uxvsite{.tag = uxopt::vn_bin_v, .dst = 3, .op = 1},
        uxvsite{.tag = uxopt::vn_bin_v, .dst = 6, .op = 1},
        uxvsite{.tag = uxopt::vn_bin_v, .dst = 9, .op = 1},
        uxvsite{.tag = uxopt::vn_bin_v, .dst = 10, .op = 2},
        uxvsite{.tag = uxopt::vn_bin_v, .dst = 11, .op = 2},
        uxvsite{.tag = uxopt::vn_phi_v, .dst = 4},
        uxvsite{.tag = uxopt::vn_phi_v, .dst = 5}};
    std::vector<char> cmask(12, 0);
    std::vector<int64_t> cvals(12, 0);
    auto res =
        uxopt::value_number(12, domt, sobv, sinfo, args, preds, cmask, cvals);
    const bool ok =
        res.ren.size() == 12 && res.ren[1] == 0 && res.ren[3] == 2 &&
        res.ren[5] == 4 && res.ren[9] == 2 && res.ren[11] == 10 &&
        res.ren[0] == uxopt::none_v && res.ren[2] == uxopt::none_v &&
        res.ren[4] == uxopt::none_v && res.ren[6] == uxopt::none_v &&
        res.ren[7] == uxopt::none_v && res.ren[8] == uxopt::none_v &&
        res.ren[10] == uxopt::none_v;
    ux_report(total, failed, ok,
              "value_number: ren map {1->0, 3->2, 5->4, 9->2, 11->10} "
              "(const dup, bin dup, phi dup, resolve chain)");
    const bool ok2 = res.keep.size() == 10 && !res.keep[1] && !res.keep[3] &&
                     !res.keep[5] && !res.keep[7] && !res.keep[9] &&
                     res.keep[0] && res.keep[2] && res.keep[4] && res.keep[6] &&
                     res.keep[8] && res.hits == 5;
    ux_report(total, failed, ok2,
              "value_number: keep drops exactly the 5 hit sites, hits=5");
    // the scoping: block 2 (a dom-tree sibling of 1) must NOT see block 1's
    // entries -- site 4 survives
    ux_report(total, failed, res.keep[4] == 1 && res.ren[6] == uxopt::none_v,
              "value_number scoping: a sibling block's identical bin site "
              "does not hit (entry out of scope)");
    // degenerate: empty dominator tree
    auto r0 = uxopt::value_number(
        0, ux_forest({}), std::vector<std::vector<uxlen>>{},
        std::vector<uxvsite>{}, std::vector<std::vector<uxlen>>{},
        std::vector<std::vector<uxlen>>{}, std::vector<char>{},
        std::vector<int64_t>{});
    ux_report(total, failed, r0.ren.empty() && r0.keep.empty() && r0.hits == 0,
              "value_number degenerate: empty CFG -> empty result");
    // degenerate: no vars -- every site skipped
    auto domt1 = ux_forest({{}});
    std::vector<std::vector<uxlen>> sob1{{0}};
    std::vector<uxvsite> si1{
        uxvsite{.tag = uxopt::vn_const_v, .dst = 0, .c = 7}};
    auto r1 = uxopt::value_number(0, domt1, sob1, si1,
                                  std::vector<std::vector<uxlen>>{},
                                  std::vector<std::vector<uxlen>>{},
                                  std::vector<char>{}, std::vector<int64_t>{});
    ux_report(total, failed,
              r1.ren.empty() && r1.keep.size() == 1 && r1.keep[0] == 1 &&
                  r1.hits == 0,
              "value_number degenerate: n_vars=0 skips every site");
  }
}

} // namespace ux_opt_control_ns

inline int ux_opt_control() {
  unsigned total = 0, failed = 0;
  ux_opt_control_ns::ux_route(total, failed);
  ux_opt_control_ns::ux_rmas(total, failed);
  ux_opt_control_ns::ux_hoist(total, failed);
  ux_opt_control_ns::ux_lcssa(total, failed);
  ux_opt_control_ns::ux_linform(total, failed);
  ux_opt_control_ns::ux_vn(total, failed);
  printf("ux_opt_control: %u/%u checks passed, %u failed\n", total - failed,
         total, failed);
  return int(failed);
}

#endif // MJZ_UX_usage_opt_control_FILE_
