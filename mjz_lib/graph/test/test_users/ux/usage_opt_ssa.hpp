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
// UX usage driver for the opt/ssa-family public headers (Task 2-h).
// first-time-user style: everything below was derived ONLY from the headers
// themselves (signatures, requires-clauses, banner contracts).
//
// assigned headers exercised here:
//   graph/opt/ssa_opt.hpp   - run_constant_propagation, eliminate_dead_code,
//                             eliminate_trivial_phis, eliminate_unreachable_
//                             blocks, eliminate_dead_blocks, merge_straight_
//                             line_blocks (+ const_prop_value_t lattice)
//   graph/opt/ssa_debug.hpp - remap_source_ids, remap_debug_source_refs,
//                             for_each_source_live_range
//   graph/opt/sccp.hpp     - sccp_meet, sccp_engine_t::run (+ lower /
//                             push_edge / eval_phi through the callback)
//   graph/opt/structure.hpp - make_branch_face, calculate_loop_form,
//                             calculate_if_form, calculate_sese_structure,
//                             calculate_structure_plan
//   graph/opt/ren.hpp      - EMPTY FILE (0 bytes): nothing to drive (finding)
//   graph/opt/alllib.hpp   - aggregator (verified lone-include-able)
//   graph/optimize.hpp     - organize_graph_edges, trim_to_directed_graph_
//                             edges, optimize_maximum_degree_ordering,
//                             optimize_maximum_cardinality_search_ordering,
//                             optimize_transformer_ordering_graph
//
// includes are TRUE-RELATIVE from mjz_lib/test_users/ux/ (no -I flags):
#include "../../../opt/sccp.hpp"
#include "../../../opt/ssa_debug.hpp"
#include "../../../opt/ssa_opt.hpp"
#include "../../../opt/structure.hpp"
// bijective.hpp must come BEFORE any include that pulls graph/optimize.hpp
// (alllib.hpp does, through color.hpp): optimize.hpp's transformer face
// fails to resolve its own dependency otherwise (verified - the report):
#include "../../../bijective.hpp"
// ren.hpp is an empty file - see the report; alllib.hpp includes it behind
// __has_include so it contributes nothing:
#include "../../../opt/alllib.hpp"
#include "../../../optimize.hpp"

namespace ux_opt_ssa_ns {
namespace g = mjz::graph_ns;
namespace o = mjz::graph_ns::opt_ns;
using id_t = g::uintlen_t;
inline constexpr g::version_t VX{};
inline constexpr id_t N = id_t(-1);

// ---------------------------------------------------------------------------
// helpers (spelled the way a first-time user would: make_basic_forest)
// ---------------------------------------------------------------------------
inline g::traversal_result_t<VX>
rows_forest(std::vector<std::vector<id_t>> rows) noexcept {
  return g::make_basic_forest<VX>(rows);
}
inline g::traversal_result_t<VX> empty_forest() noexcept {
  return g::make_basic_forest<VX>(std::vector<std::vector<id_t>>{});
}
inline g::traversal_result_t<VX> edgeless(id_t n) noexcept {
  return g::make_edgeless_graph<VX>(n);
}

struct cnt_t {
  unsigned total, passed, failed;
  cnt_t() : total(0), passed(0), failed(0) {}
};
inline cnt_t &counter() noexcept {
  static cnt_t c;
  return c;
}
inline void ck(bool ok, const char *what) noexcept {
  auto &c = counter();
  ++c.total;
  if (ok) {
    ++c.passed;
    std::printf("[PASS] check %u: %s\n", c.total, what);
  } else {
    ++c.failed;
    std::printf("[FAIL] check %u: %s\n", c.total, what);
  }
}
inline bool row_is(const g::traversal_result_t<VX> &f, id_t b,
                   std::vector<id_t> want) noexcept {
  auto rows = f.range();
  if (b >= f.node_count())
    return false;
  const auto row = rows[b];
  if (std::ranges::size(row) != want.size())
    return false;
  id_t i = 0;
  for (id_t v : row)
    if (v != want[i++])
      return false;
  return true;
}

// ===========================================================================
// A. ssa_opt.hpp
// ===========================================================================
// the diamond CFG used by the sparse engines: 0 branches to 1/2, both arms
// re-join at 3. one event in block 0 (the branch condition, source 0, const
// 5), one phi at the join (its operand is source 0 on both arms).
inline void drive_ssa_opt() noexcept {
  { // ---- A1 : run_constant_propagation, lattice structs ---------------
    using cpv = o::const_prop_value_t;
    ck(o::const_prop_top_v == 0 && o::const_prop_const_v == 1 &&
           o::const_prop_over_v == 2,
       "ssa_opt: const_prop lattice kind constants are 0/1/2");
    const cpv top{}, five{1, 5};
    ck(top == cpv{} && !(top == five),
       "ssa_opt: const_prop_value_t default is top and == is defaulted");

    const auto succs = rows_forest({{1, 2}, {3}, {3}, {}});
    const auto inv = succs.make_normal_to_inverse_bij();
    const auto &preds = inv.first; // inverse forest
    const auto &s2p = inv.second;  // succ edge id -> pred edge id
    const auto phis = rows_forest({{}, {}, {}, {0}}); // 1 phi, var id 0
    std::vector<std::vector<id_t>> events = {{0}, {}, {}, {}};
    id_t src_vals[2] = {9, 9};         // final lattice value per source
    id_t block_exec[4] = {9, 9, 9, 9}; // final executability per block
    id_t edge_exec[4] = {9, 9, 9, 9};  // per succ edge id
    std::vector<id_t> entries{0};
    o::run_constant_propagation<VX>(
        succs, preds, s2p, phis, events, 1, entries,
        /*source_of_event*/ [&](id_t, id_t) noexcept -> id_t { return 0; },
        /*read_source_of_event*/ [&](id_t, id_t) noexcept -> id_t { return N; },
        /*phi_operand_source_of*/
        [&](id_t, g::bi_edge_id_t<VX>) noexcept -> id_t { return 0; },
        /*interpret_event*/
        [&](id_t, id_t, id_t, cpv) noexcept -> cpv {
          return cpv{o::const_prop_const_v, 5};
        },
        /*interpret_branch : const 5 (nonzero) -> only the then-edge */
        [&](id_t b, auto &&value_of_source) noexcept -> id_t {
          if (b != 0)
            return ~id_t(0); // unconditional fall-through for the arms
          const cpv v = value_of_source(0);
          if (v.kind == o::const_prop_top_v)
            return 0; // SCCP discipline: top -> no edge executable yet
          if (v.kind == o::const_prop_const_v)
            return v.value ? id_t(1) : id_t(2);
          return id_t(3); // over -> both arms
        },
        /*on_source_value*/
        [&](id_t s, cpv v) noexcept {
          src_vals[s] = id_t(v.kind * 10 + v.value);
        },
        /*on_block_state*/
        [&](id_t b, bool e) noexcept { block_exec[b] = e ? 1 : 0; },
        /*on_edge_state*/
        [&](g::bi_edge_id_t<VX> e, bool x) noexcept {
          edge_exec[e.succ_index] = x ? 1 : 0;
        });
    ck(src_vals[0] == 15, // kind 1 value 5
       "ssa_opt: SCCP event source lands const 5 (15)");
    ck(src_vals[1] == 15, // the phi: meet over the single executable pred arm
       "ssa_opt: SCCP join phi folds to const 5 (15)");
    ck(block_exec[0] == 1 && block_exec[1] == 1 && block_exec[2] == 0 &&
           block_exec[3] == 1,
       "ssa_opt: SCCP marks the else block statically dead");
    ck(edge_exec[0] == 1 && edge_exec[1] == 0 && edge_exec[2] == 1 &&
           edge_exec[3] == 0,
       "ssa_opt: SCCP marks the false branch edge dead, others live");
  }
  { // ---- A1b : degenerate - empty CFG, straight-line CFG ---------------
    using cpv = o::const_prop_value_t;
    {
      const auto succs = empty_forest();
      const auto inv = succs.make_normal_to_inverse_bij();
      unsigned fired = 0;
      o::run_constant_propagation<VX>(
          succs, inv.first, inv.second, empty_forest(),
          std::vector<std::vector<id_t>>{}, 0, std::vector<id_t>{},
          [&](id_t, id_t) noexcept -> id_t { return N; },
          [&](id_t, id_t) noexcept -> id_t { return N; },
          [&](id_t, g::bi_edge_id_t<VX>) noexcept -> id_t { return N; },
          [&](id_t, id_t, id_t, cpv) noexcept -> cpv { return cpv{}; },
          [&](id_t, auto &&) noexcept -> id_t { return 0; },
          [&](id_t, cpv) noexcept { fired++; },
          [&](id_t, bool) noexcept { fired++; },
          [&](g::bi_edge_id_t<VX>, bool) noexcept { fired++; });
      ck(fired == 0, "ssa_opt: SCCP on an empty CFG fires no callbacks");
    }
    { // straight line: one block, one const event, no branch
      // NOTE: phis_of_block must carry the CFG's node count (here 1) even
      // with zero phis - a fully empty forest crashes the engine:
      const auto succs = rows_forest({{}});
      const auto inv = succs.make_normal_to_inverse_bij();
      std::vector<std::vector<id_t>> events = {{0}};
      id_t got = 99;
      o::run_constant_propagation<VX>(
          succs, inv.first, inv.second, edgeless(1), events, 1,
          std::vector<id_t>{0}, [&](id_t, id_t) noexcept -> id_t { return 0; },
          [&](id_t, id_t) noexcept -> id_t { return N; },
          [&](id_t, g::bi_edge_id_t<VX>) noexcept -> id_t { return N; },
          [&](id_t, id_t, id_t, cpv) noexcept -> cpv {
            return cpv{o::const_prop_const_v, 7};
          },
          [&](id_t, auto &&) noexcept -> id_t { return 0; },
          [&](id_t s, cpv v) noexcept { got = id_t(v.kind * 10 + v.value); },
          [&](id_t, bool) noexcept {},
          [&](g::bi_edge_id_t<VX>, bool) noexcept {});
      ck(got == 17, "ssa_opt: SCCP on a lone block propagates const 7 (17)");
    }
  }
  { // ---- A2 : eliminate_dead_code --------------------------------------
    const auto succs = rows_forest({{}}); // one block, four events
    const auto preds = succs.make_inv();
    std::vector<std::vector<id_t>> events = {{0, 0, 0, 0}};
    // e0 writes src 7 (never read -> dead); e1 writes 0; e2 writes 1 reads 0;
    // e3 is observable and reads 1 (-> e2, e1 transitively live)
    id_t dead_e[4] = {0, 0, 0, 0};
    id_t live_e[4] = {0, 0, 0, 0};
    const id_t dead = o::eliminate_dead_code<VX>(
        succs, preds, edgeless(1), events, 8,
        /*is_observable*/ [&](id_t, id_t e) noexcept -> bool { return e == 3; },
        /*read_source_of_event*/
        [&](id_t, id_t e) noexcept -> id_t {
          const id_t r[4] = {N, N, 0, 1};
          return r[e];
        },
        /*write_source_of_event*/
        [&](id_t, id_t e) noexcept -> id_t {
          const id_t w[4] = {7, 0, 1, N};
          return w[e];
        },
        /*phi_operand_source_of*/
        [&](id_t, id_t) noexcept -> id_t { return N; },
        /*on_dead_event*/ [&](id_t, id_t e) noexcept { dead_e[e] = 1; },
        /*on_dead_phi*/ [&](id_t, id_t, id_t) noexcept {},
        /*on_live_event*/ [&](id_t, id_t e) noexcept { live_e[e] = 1; });
    ck(dead == 1 && dead_e[0] == 1 && live_e[1] && live_e[2] && live_e[3] &&
           !live_e[0],
       "ssa_opt: DCE kills the never-read def, keeps the observable chain");
    ck(dead_e[1] == 0 && dead_e[2] == 0 && dead_e[3] == 0,
       "ssa_opt: DCE reports exactly the one dead event");
    { // degenerate: no events at all
      const id_t d2 = o::eliminate_dead_code<VX>(
          succs, preds, edgeless(1), std::vector<std::vector<id_t>>{{}}, 0,
          [&](id_t, id_t) noexcept -> bool { return false; },
          [&](id_t, id_t) noexcept -> id_t { return N; },
          [&](id_t, id_t) noexcept -> id_t { return N; },
          [&](id_t, id_t) noexcept -> id_t { return N; },
          [&](id_t, id_t) noexcept {}, [&](id_t, id_t, id_t) noexcept {},
          [&](id_t, id_t) noexcept {});
      ck(d2 == 0, "ssa_opt: DCE on an eventless CFG removes nothing");
    }
  }
  { // ---- A3 : eliminate_trivial_phis -----------------------------------
    // blocks: 0 branches 1/2, both arms join at 3, then 3 -> 4.
    // phi0 at block 3: both operands source 4 -> trivial, replaced by 4.
    // phi1 at block 4: its only operand is itself -> all-self -> undefined.
    const auto succs = rows_forest({{1, 2}, {3}, {3}, {4}, {}});
    const auto preds = succs.make_inv();
    const auto phis = rows_forest({{}, {}, {}, {0}, {1}}); // vars 0 and 1
    id_t got[2][2] = {{9, 9}, {9, 9}}; // {block,phi} -> (var, replacement)
    const id_t ntriv = o::eliminate_trivial_phis<VX>(
        preds, phis, 5,
        /*phi_operand_source_of(phi, GLOBAL pred edge id)*/
        [&](id_t phi, id_t pred_edge) noexcept -> id_t {
          if (phi == 0)
            return 4; // both arms of the join carry source 4
          if (phi == 1 && pred_edge == 4)
            return 5 + 1; // source_count + phi == the phi itself
          return N;
        },
        [&](id_t block, id_t phi, id_t var, id_t repl) noexcept {
          got[phi][0] = id_t(block * 10 + var);
          got[phi][1] = repl;
        });
    ck(ntriv == 2, "ssa_opt: trivial-phi pass finds both trivial phis");
    ck(got[0][0] == 30 && got[0][1] == 4,
       "ssa_opt: join phi (var 0) replaced by its single other source 4");
    ck(got[1][0] == 41 && got[1][1] == N,
       "ssa_opt: all-self phi (var 1) replaced by undefined (-1)");
  }
  { // ---- A4 : eliminate_unreachable_blocks -----------------------------
    const auto succs = rows_forest({{1}, {2}, {}, {3, 4}, {}}); // 3,4 orphaned
    id_t map_calls = 0;
    const auto res = o::eliminate_unreachable_blocks<VX>(
        succs, std::vector<id_t>{0},
        [&](g::edge_id_t<VX> old_e, g::edge_id_t<VX> new_e) noexcept {
          (void)old_e;
          (void)new_e;
          map_calls++;
        });
    ck(res.second.size() == 3 && res.second[0] == 0 && res.second[1] == 1 &&
           res.second[2] == 2,
       "ssa_opt: unreachable elimination returns new_to_old [0,1,2]");
    ck(res.first.node_count() == 3 && row_is(res.first, 0, {1}) &&
           row_is(res.first, 1, {2}) && row_is(res.first, 2, {}),
       "ssa_opt: unreachable elimination keeps the reachable chain rows");
    ck(map_calls == 2, "ssa_opt: edge_mapping fires once per surviving edge");
    { // degenerate: everything reachable -> identity
      const auto r2 = o::eliminate_unreachable_blocks<VX>(
          rows_forest({{1}, {0}}), std::vector<id_t>{0},
          [&](g::edge_id_t<VX>, g::edge_id_t<VX>) noexcept {});
      ck(r2.second.size() == 2 && r2.second[0] == 0 && r2.second[1] == 1,
         "ssa_opt: fully-reachable CFG survives unreachable elimination");
    }
  }
  { // ---- A5 : eliminate_dead_blocks (pred-less cascade) ----------------
    // NOTE the discovered contract: the cascade starts only at blocks with
    // ZERO preds; a predecessor CYCLE never fires (that is unreachable-
    // blocks' job). here 3 is pred-less -> dies, orphaning 4 -> dies too.
    const auto succs = rows_forest({{1}, {2}, {}, {4}, {}});
    const auto res = o::eliminate_dead_blocks<VX>(
        succs, std::vector<id_t>{0},
        /*keep_block_callback*/ [&](id_t) noexcept -> bool { return false; },
        /*edge_mapping*/ [&](g::edge_id_t<VX>, g::edge_id_t<VX>) noexcept {});
    ck(res.second.size() == 3 && res.second[0] == 0 && res.second[1] == 1 &&
           res.second[2] == 2,
       "ssa_opt: dead-block elimination cascades pred-less orphans");
    ck(res.first.node_count() == 3 && row_is(res.first, 0, {1}) &&
           row_is(res.first, 1, {2}),
       "ssa_opt: dead-block elimination keeps the entry chain");
    { // a pred cycle never starts the cascade (unreachable-cycle rule):
      const auto cyc = o::eliminate_dead_blocks<VX>(
          rows_forest({{1}, {2}, {}, {4}, {5}, {3}}), std::vector<id_t>{0},
          [&](id_t) noexcept -> bool { return false; },
          [&](g::edge_id_t<VX>, g::edge_id_t<VX>) noexcept {});
      ck(cyc.second.size() == 6,
         "ssa_opt: a predecessor cycle is NOT dropped by dead-block pass");
    }
  }
  { // ---- A6 : merge_straight_line_blocks --------------------------------
    const auto succs = rows_forest({{1}, {2}, {}}); // straight chain 0->1->2
    id_t merges[2][2] = {{9, 9}, {9, 9}};
    id_t bmap[3] = {9, 9, 9};
    const auto merged = o::merge_straight_line_blocks<VX>(
        succs, std::vector<id_t>{0},
        /*merge_allowed*/ [&](id_t, id_t) noexcept -> bool { return true; },
        /*on_merge(child, root)*/
        [&](id_t c, id_t p) noexcept {
          merges[c - 1][0] = c;
          merges[c - 1][1] = p;
        },
        /*block_map(old, new)*/
        [&](id_t old_b, id_t new_b) noexcept { bmap[old_b] = new_b; });
    ck(merged.node_count() == 1 && merged.edge_count() == 0,
       "ssa_opt: straight-line merge collapses the whole chain to one block");
    ck(merges[0][0] == 1 && merges[0][1] == 0 && merges[1][0] == 2 &&
           merges[1][1] == 0,
       "ssa_opt: on_merge reports children 1 and 2 into root 0");
    ck(bmap[0] == 0 && bmap[1] == 0 && bmap[2] == 0,
       "ssa_opt: block_map maps every old block to new block 0");
    { // degenerate: the child is an entry itself -> must NOT merge
      const auto m2 = o::merge_straight_line_blocks<VX>(
          rows_forest({{1}, {}}), std::vector<id_t>{0, 1},
          [&](id_t, id_t) noexcept -> bool { return true; },
          [&](id_t, id_t) noexcept {}, [&](id_t, id_t) noexcept {});
      ck(m2.node_count() == 2, "ssa_opt: an entry block is never merged away");
    }
    { // degenerate: lone node
      const auto m3 = o::merge_straight_line_blocks<VX>(
          rows_forest({{}}), std::vector<id_t>{0},
          [&](id_t, id_t) noexcept -> bool { return true; },
          [&](id_t, id_t) noexcept {}, [&](id_t, id_t) noexcept {});
      ck(m3.node_count() == 1, "ssa_opt: lone node merges nothing");
    }
  }
}

// ===========================================================================
// B. ssa_debug.hpp
// ===========================================================================
inline void drive_ssa_debug() noexcept {
  { // ---- B1 : remap_source_ids ----------------------------------------
    id_t log[10][2];
    id_t n_log = 0;
    const id_t kept = o::remap_source_ids<VX>(
        5, /*keep_source*/
        [&](id_t s) noexcept -> bool { return s == 0 || s == 2 || s == 4; },
        /*on_remap(old, new_or_-1)*/
        [&](id_t old_s, id_t new_s) noexcept {
          log[n_log][0] = old_s;
          log[n_log++][1] = new_s;
        });
    ck(kept == 3, "ssa_debug: source remap returns the survivor count 3");
    ck(n_log == 5 && log[0][1] == 0 && log[1][1] == N && log[2][1] == 1 &&
           log[3][1] == N && log[4][1] == 2,
       "ssa_debug: survivors renumber 0,1,2 in order; dead ones get -1");
    ck(log[0][0] == 0 && log[1][0] == 1 && log[2][0] == 2 && log[3][0] == 3 &&
           log[4][0] == 4,
       "ssa_debug: on_remap fires once per old source in order");
  }
  { // ---- B2 : remap_debug_source_refs ----------------------------------
    const std::vector<id_t> rows = {0, 1, 2};
    const std::vector<id_t> new_of_old = {0, N, 1};
    id_t mapped[3][2] = {{9, 9}, {9, 9}, {9, 9}};
    id_t deleted[3] = {0, 0, 0};
    const id_t dangling = o::remap_debug_source_refs<VX>(
        rows, new_of_old,
        /*on_mapped(row, old, new)*/
        [&](id_t r, id_t old_s, id_t new_s) noexcept {
          mapped[r][0] = old_s;
          mapped[r][1] = new_s;
        },
        /*on_deleted(row, old)*/
        [&](id_t r, id_t old_s) noexcept { deleted[r] = id_t(old_s + 1); });
    ck(dangling == 1, "ssa_debug: one dangling debug row reported");
    ck(mapped[0][0] == 0 && mapped[0][1] == 0 && mapped[2][0] == 2 &&
           mapped[2][1] == 1 && deleted[1] == 2,
       "ssa_debug: rows remap through new_of_old; dangling row deleted");
  }
  { // ---- B3 : for_each_source_live_range --------------------------------
    // 0 -> 1 straight line; one event per block (after-counts 0), block 1
    // has 1 phi head event. event e0 (block 0) writes source 0; event e1
    // (block 1) reads source 0 and writes source 1; the phi (source 2) has
    // its single operand = source 0 on the pred edge.
    const auto succs = rows_forest({{1}, {}});
    const auto inv = succs.make_normal_to_inverse_bij();
    const auto &preds = inv.first;
    const auto &s2p = inv.second;
    const auto phis = rows_forest({{}, {0}}); // one phi at block 1, var 0
    std::vector<std::vector<id_t>> events = {{0}, {0}};
    const std::vector<id_t> head_counts = {0, 1};
    // the after-count forest: ONE ROW PER BLOCK (a single flat row of both
    // counts was my first, wrong, reading - the rows own the events):
    const auto reflow =
        g::calculate_reflow_plan<VX>(head_counts, rows_forest({{0}, {0}}));
    // reflow: block starts [0, 1], final 3, event positions e0=0, e1=2.
    ck(reflow.size() == 5 && reflow[0] == 0 && reflow[1] == 1 &&
           reflow[2] == 3 && reflow[3] == 0 && reflow[4] == 2,
       "ssa_debug: reflow plan positions [0,1,3 | 0,2] as documented");
    id_t rng[4][2] = {{9, 9}, {9, 9}, {9, 9}, {9, 9}};
    const id_t n_ranges = o::for_each_source_live_range<VX>(
        succs, preds, s2p, phis, events, 2, reflow,
        /*read_source_of_event*/
        [&](id_t b, id_t) noexcept -> id_t {
          return b == 1 ? id_t(0) : id_t(N);
        },
        /*write_source_of_event*/
        [&](id_t b, id_t) noexcept -> id_t {
          return b == 0 ? id_t(0) : id_t(1);
        },
        /*phi_operand_source_of(phi, BI edge)*/
        [&](id_t, g::bi_edge_id_t<VX>) noexcept -> id_t { return 0; },
        /*on_source_live_range(source, first, span)*/
        [&](id_t s, id_t first, id_t span) noexcept {
          rng[s][0] = first;
          rng[s][1] = span;
        });
    // source 0: def at pos 0, use at pos 2 -> [0, span 3]
    // source 1: def at pos 2, never read -> [2, span 1]
    // source 2 (the phi): def at block-1 entry (1), operand use at the
    //   pred-block end (reflow[0+1]=1) -> [1, span 1]
    ck(n_ranges == 3, "ssa_debug: three live ranges reported");
    ck(rng[0][0] == 0 && rng[0][1] == 3,
       "ssa_debug: source 0 range [0, 3] (def pos 0, use pos 2)");
    ck(rng[1][0] == 2 && rng[1][1] == 1,
       "ssa_debug: never-read source 1 gets a one-position range");
    ck(rng[2][0] == 1 && rng[2][1] == 1,
       "ssa_debug: phi def at block entry, operand use at pred end");
  }
}

// ===========================================================================
// C. sccp.hpp
// ===========================================================================
inline void drive_sccp() noexcept {
  { // ---- C1 : sccp_meet --------------------------------------------------
    uint8_t r{};
    int64_t rc{};
    o::sccp_meet(o::sccp_top_v, 0, o::sccp_cn_v, 5, r, rc);
    ck(r == o::sccp_cn_v && rc == 5, "sccp: meet(top, const 5) = const 5");
    o::sccp_meet(o::sccp_cn_v, 5, o::sccp_top_v, 0, r, rc);
    ck(r == o::sccp_cn_v && rc == 5, "sccp: meet(const 5, top) = const 5");
    o::sccp_meet(o::sccp_cn_v, 5, o::sccp_cn_v, 5, r, rc);
    ck(r == o::sccp_cn_v && rc == 5, "sccp: meet(5, 5) = const 5");
    o::sccp_meet(o::sccp_cn_v, 5, o::sccp_cn_v, 6, r, rc);
    ck(r == o::sccp_od_v, "sccp: meet(5, 6) = overdef");
    o::sccp_meet(o::sccp_od_v, 0, o::sccp_cn_v, 5, r, rc);
    ck(r == o::sccp_od_v, "sccp: meet(overdef, const) = overdef");
  }
  { // ---- C2 : the engine on the constant-branched diamond ---------------
    o::sccp_engine_t<VX> eng{};
    eng.succs = rows_forest({{1, 2}, {3}, {3}, {}});
    eng.sites_of_block = rows_forest({{0, 1}, {2}, {3}, {4}});
    eng.sites = {
        {o::sccp_value_v, 0, N},  // site 0: v0 = const 5
        {o::sccp_branch_v, N, N}, // site 1: branch on v0 (block 0)
        {o::sccp_branch_v, N, N}, // site 2: unconditional jump (block 1)
        {o::sccp_branch_v, N, N}, // site 3: unconditional jump (block 2)
        {o::sccp_phi_v, N, 0},    // site 4: phi record 0 (block 3)
    };
    eng.phi_block = {3};
    eng.phi_entry_begin = {0, 2};
    eng.phi_entry_pred = {1, 2};
    eng.phi_entry_arg = {0, 0};
    eng.phi_entry_dst = {1};              // the phi defines v1
    eng.uses = rows_forest({{1, 4}, {}}); // v0 used by the branch + the phi
    eng.entry_block = 0;
    eng.lat = {o::sccp_top_v, o::sccp_top_v};
    eng.cval = {0, 0};
    const auto eval = [&](id_t site, id_t) noexcept {
      if (site == 0)
        eng.lower(0, o::sccp_cn_v, 5);
      else if (site == 1) { // the branch: const nonzero -> then-edge only
        if (eng.lat[0] == o::sccp_cn_v)
          eng.push_edge(0, eng.cval[0] ? 0 : 1);
        else if (eng.lat[0] == o::sccp_od_v) {
          eng.push_edge(0, 0);
          eng.push_edge(0, 1);
        } // top: nothing executable yet (SCCP monotonicity)
      } else if (site == 2)
        eng.push_edge(1, 0); // arm 1 falls through to the join
      else if (site == 3)
        eng.push_edge(2, 0); // arm 2 falls through to the join
      return 0;
    };
    const bool ok = eng.run(eval, 10000);
    ck(ok, "sccp: engine run terminates inside the guard");
    ck(eng.lat[0] == o::sccp_cn_v && eng.cval[0] == 5,
       "sccp: v0 is const 5 at the fixpoint");
    ck(eng.lat[1] == o::sccp_cn_v && eng.cval[1] == 5,
       "sccp: the join phi (v1) meets to const 5 over the live edge");
    ck(eng.bexec.size() == 4 && eng.bexec[0] && eng.bexec[1] && !eng.bexec[2] &&
           eng.bexec[3],
       "sccp: blocks [1,1,0,1] executable at the fixpoint");
    ck(eng.eexec.size() == 4 && eng.eexec[0] && !eng.eexec[1] && eng.eexec[2] &&
           !eng.eexec[3],
       "sccp: edges [1,0,1,0] executable at the fixpoint");
    ck(!eng.run(eval, 0),
       "sccp: a zero guard trips immediately (run returns false)");
  }
  { // ---- C3 : degenerate empty engine ------------------------------------
    o::sccp_engine_t<VX> eng{};
    const bool ok = eng.run([&](id_t, id_t) noexcept { return 0; }, 10);
    ck(ok && eng.bexec.empty() && eng.eexec.empty(),
       "sccp: empty engine runs clean (nb == 0 -> true)");
  }
}

// ===========================================================================
// D. structure.hpp
// ===========================================================================
inline void drive_structure() noexcept {
  { // ---- D1 : make_branch_face ------------------------------------------
    const auto r1 = rows_forest({{1, 2, 1}});
    ck(o::make_branch_face(r1.range()[0], 4).n_valid == 2 &&
           o::make_branch_face(r1.range()[0], 4).arm0 == 1 &&
           o::make_branch_face(r1.range()[0], 4).arm1 == 2,
       "structure: branch face picks the first two distinct targets");
    const auto r2 = rows_forest({{1, 1}});
    ck(o::make_branch_face(r2.range()[0], 2).n_valid == 1 &&
           o::make_branch_face(r2.range()[0], 2).arm0 == 1,
       "structure: a parallel arc of arm 0 does not make a second arm");
    const auto r3 = rows_forest({{}});
    ck(o::make_branch_face(r3.range()[0], 1).n_valid == 0,
       "structure: an exit row has no branch face");
    const auto r4 = rows_forest({{9, 9}});
    ck(o::make_branch_face(r4.range()[0], 2).n_valid == 0,
       "structure: junk slots (past-the-end) are not edges");
    const auto r5 = rows_forest({{1, 2, 3}});
    ck(o::make_branch_face(r5.range()[0], 4).n_valid == 2,
       "structure: arity>2 rows cap at the first two distinct targets");
  }
  {   // ---- D2 : calculate_loop_form ----------------------------------------
    { // rotated do: latch 1 is the header branch's stay arm (blocks 0..3,
      // block 2 unused - the exit must be a real node, not a junk target)
      const auto succs = rows_forest({{1, 3}, {0}, {}, {}});
      const std::vector<id_t> loop_row = {0, 1};
      const std::vector<id_t> layout_pos = {0, 1, 2, 3};
      const auto f = o::calculate_loop_form<VX>(succs, loop_row, layout_pos);
      ck(f.kind == o::loop_form_e::rotated_do_v && f.nback == 1 &&
             f.latch == 1 && f.exit_arm == 3,
         "structure: rotated-do form (latch is the stay arm, exits to 3)");
    }
    { // bottom-tested do: latch's own branch tests the back edge, latch is
      // the layout-last member
      const auto succs = rows_forest({{1}, {0, 2}, {}});
      const std::vector<id_t> loop_row = {0, 1};
      const std::vector<id_t> layout_pos = {0, 1, 2};
      const auto f = o::calculate_loop_form<VX>(succs, loop_row, layout_pos);
      ck(f.kind == o::loop_form_e::bottom_tested_do_v && f.exit_arm == 2,
         "structure: bottom-tested-do form (latch closes on the header)");
    }
    { // guarded (while): the latch (2) is NOT a direct arm of the header
      // branch; the stay arm 1 is the body's first layout member
      const auto succs = rows_forest({{1, 3}, {2}, {0}, {}});
      const std::vector<id_t> loop_row = {0, 1, 2};
      const std::vector<id_t> layout_pos = {0, 1, 2, 3};
      const auto f = o::calculate_loop_form<VX>(succs, loop_row, layout_pos);
      ck(f.kind == o::loop_form_e::guarded_v && f.stay == 1 && f.exit_arm == 3,
         "structure: guarded while form (stay arm 1, exit arm 3)");
    }
    { // catch-all: two back edges
      const auto succs = rows_forest({{1, 2}, {0}, {0}});
      const std::vector<id_t> loop_row = {0, 1, 2};
      const std::vector<id_t> layout_pos = {0, 1, 2};
      const auto f = o::calculate_loop_form<VX>(succs, loop_row, layout_pos);
      ck(f.kind == o::loop_form_e::catch_all_for_v && f.nback == 2 &&
             f.exit_arm == N,
         "structure: multi-back-edge loop falls to catch_all_for");
    }
    { // degenerate: empty row / junk header
      const auto succs = rows_forest({{1}, {}});
      const auto f0 = o::calculate_loop_form<VX>(succs, std::vector<id_t>{},
                                                 std::vector<id_t>{2, 2});
      ck(f0.kind == o::loop_form_e::none_v,
         "structure: empty natural-loop row answers none");
      const std::vector<id_t> junk_row = {9};
      const auto f1 =
          o::calculate_loop_form<VX>(succs, junk_row, std::vector<id_t>{2, 2});
      ck(f1.kind == o::loop_form_e::none_v,
         "structure: junk header id makes no claim");
    }
  } // namespace ux_opt_ssa_ns
  {   // ---- D3 : calculate_if_form -------------------------------------------
    { // diamond
      const auto succs = rows_forest({{1, 2}, {3}, {3}, {}});
      std::vector<char> arm0(4), arm1(4);
      const auto f = o::calculate_if_form<VX>(succs, 0, 3, std::vector<char>{},
                                              arm0, arm1);
      ck(f.kind == o::if_form_e::diamond_v && f.join == 3 && f.n_arm0 == 1 &&
             f.n_arm1 == 1 && f.face.arm0 == 1 && f.face.arm1 == 2 &&
             f.arm0_single && f.arm1_single && !f.arm0_terminal &&
             !f.arm1_terminal,
         "structure: diamond if-form, arms {1}/{2}, single-block skeletons");
    }
    { // then-only: the else arm jumps straight to the join (node 2)
      const auto succs = rows_forest({{1, 2}, {2}, {}});
      std::vector<char> arm0(3), arm1(3);
      const auto f = o::calculate_if_form<VX>(succs, 0, 2, std::vector<char>{},
                                              arm0, arm1);
      ck(f.kind == o::if_form_e::then_only_v && f.n_arm0 == 1 && !f.n_arm1,
         "structure: empty else arm answers then_only");
    }
    { // terminal then: the then-arm self-loops (closed region), join exists
      const auto succs = rows_forest({{1, 2}, {1}, {3}, {}});
      std::vector<char> arm0(4), arm1(4);
      const auto f = o::calculate_if_form<VX>(succs, 0, 3, std::vector<char>{},
                                              arm0, arm1);
      ck(f.kind == o::if_form_e::terminal_then_v && f.arm0_terminal,
         "structure: closed arm answers terminal_then");
    }
    { // none: a jump row is not an if
      const auto succs = rows_forest({{1, 1}, {}});
      std::vector<char> arm0(2), arm1(2);
      const auto f = o::calculate_if_form<VX>(succs, 0, N, std::vector<char>{},
                                              arm0, arm1);
      ck(f.kind == o::if_form_e::none_v,
         "structure: a jump (n_valid<2) answers none");
    }
    { // none: the arms re-converge before the join (overlap)
      const auto succs = rows_forest({{1, 2}, {2}, {3}, {}});
      std::vector<char> arm0(4), arm1(4);
      const auto f = o::calculate_if_form<VX>(succs, 0, 3, std::vector<char>{},
                                              arm0, arm1);
      ck(f.kind == o::if_form_e::none_v,
         "structure: arms re-converging before the join answer none");
    }
    { // barrier: node 1 is an enclosing loop header -> its arm is empty
      const auto succs = rows_forest({{1, 2}, {3}, {3}, {}});
      std::vector<char> arm0(4), arm1(4);
      std::vector<char> barrier(4, 0);
      barrier[1] = 1;
      const auto f = o::calculate_if_form<VX>(succs, 0, 3, barrier, arm0, arm1);
      ck(f.kind == o::if_form_e::else_only_v && !f.n_arm0,
         "structure: a barrier header empties the then arm (else_only)");
    }
  }
  {   // ---- D4 : calculate_sese_structure ------------------------------------
    { // the reducible diamond: exactly one SESE region, no removals
      const auto succs = rows_forest({{1, 2}, {3}, {3}, {}});
      const auto sese = o::calculate_sese_structure<VX>(succs, 0);
      ck(sese.removed_edges.empty(),
         "structure: reducible diamond has no goto territory");
      ck(sese.regions.size() == 1 && sese.regions[0].entry == 0 &&
             sese.regions[0].exit == 3 &&
             sese.regions[0].kind == o::region_kind_e::if_v &&
             sese.regions[0].n_members == 4 && sese.regions[0].parent == N,
         "structure: one if-region (0,3) covering all 4 members");
      ck(row_is(sese.region_members, 0, {0, 1, 2, 3}),
         "structure: region member row is the whole diamond");
      ck(sese.pdom.size() == 4 && sese.pdom[0] == 3 && sese.pdom[1] == 3 &&
             sese.pdom[2] == 3 && sese.pdom[3] == 3,
         "structure: pdom row [3,3,3,3] (the exit is its own post-dom)");
      ck(sese.dominates(0, 3) && sese.post_dominates(3, 1) &&
             !sese.post_dominates(2, 0),
         "structure: dominates()/post_dominates() interval tests");
      ck(!sese.is_header(0) && sese.loops.edge_count() == 0,
         "structure: diamond has no natural loops");
      ck(row_is(sese.cleaned, 0, {1, 2}) && row_is(sese.cleaned, 1, {3}) &&
             row_is(sese.cleaned, 3, {}),
         "structure: cleaned SESE graph equals the input on reducible input");
    }
    { // the irreducible triangle: entry 0 -> {1,2}, 1 -> 2, 2 -> {1,3}
      const auto succs = rows_forest({{1, 2}, {2}, {1, 3}, {}});
      const auto sese = o::calculate_sese_structure<VX>(succs, 0);
      // flat edge ids: 0:0->1, 1:0->2, 2:1->2, 3:2->1, 4:2->3.
      // 2->1 is an irreducible back edge (1 does not dominate 2).
      ck(sese.removed_edges.size() == 1 && sese.removed_edges[0] == 3 &&
             sese.removed_is_irreducible.size() == 1 &&
             sese.removed_is_irreducible[0] == 1,
         "structure: irreducible edge 2->1 (flat id 3) logged as goto");
      ck(row_is(sese.cleaned, 0, {1, 2}) && row_is(sese.cleaned, 1, {2}) &&
             row_is(sese.cleaned, 2, {3}),
         "structure: cleaned graph drops the irreducible edge only");
      ck(sese.regions.size() == 2 && sese.regions[0].entry == 0 &&
             sese.regions[0].exit == 2 && sese.regions[0].n_members == 3 &&
             sese.regions[1].entry == 2 && sese.regions[1].exit == 3 &&
             sese.regions[1].n_members == 2,
         "structure: SESE regions (0,2) 3 members + (2,3) 2 members");
      ck(sese.regions[0].kind == o::region_kind_e::if_v &&
             sese.regions[1].kind == o::region_kind_e::chain_v,
         "structure: region kinds if_v then chain_v");
    }
    { // degenerate: empty graph / lone node / bad entry
      const auto e0 = o::calculate_sese_structure<VX>(empty_forest(), 0);
      ck(e0.regions.empty() && e0.removed_edges.empty(),
         "structure: empty CFG gives an empty SESE answer");
      const auto e1 = o::calculate_sese_structure<VX>(rows_forest({{}}), 0);
      ck(e1.regions.empty() && e1.removed_edges.empty(),
         "structure: lone node has no SESE regions and no gotos");
      const auto e2 = o::calculate_sese_structure<VX>(rows_forest({{}}), 9);
      ck(e2.regions.empty(),
         "structure: entry past the end returns the empty answer");
    }
  }
  {   // ---- D5 : calculate_structure_plan ------------------------------------
    { // diamond plan
      const auto succs = rows_forest({{1, 2}, {3}, {3}, {}});
      const auto plan = o::calculate_structure_plan<VX>(
          succs, 0, std::vector<id_t>{0, 1, 2, 3});
      ck(plan.sese.regions.size() == 1 && plan.dominates(0, 3) &&
             plan.is_header(0) == false,
         "structure: plan forwards dominates()/is_header() to the sese tables");
      ck(plan.if_form_of.size() == 4 &&
             plan.if_form_of[0].kind == o::if_form_e::diamond_v &&
             plan.if_form_of[0].join == 3,
         "structure: plan classifies the guard as a diamond at join 3");
      ck(plan.loop_form_of.size() == 4 &&
             plan.loop_form_of[0].kind == o::loop_form_e::none_v,
         "structure: plan loop forms stay none on a loopless CFG");
      ck(plan.irreducible.size() == 4 && !plan.irreducible[0] &&
             !plan.irreducible[1] && !plan.irreducible[2] &&
             !plan.irreducible[3],
         "structure: no irreducible blocks on a reducible CFG");
      ck(plan.layout_pos.size() == 4 && plan.layout_pos[0] == 0 &&
             plan.layout_pos[1] == 1 && plan.layout_pos[2] == 2 &&
             plan.layout_pos[3] == 3,
         "structure: layout positions follow the given emission order");
    }
    { // irreducible plan
      const auto succs = rows_forest({{1, 2}, {2}, {1, 3}, {}});
      const auto plan = o::calculate_structure_plan<VX>(
          succs, 0, std::vector<id_t>{0, 1, 2, 3});
      ck(plan.irreducible.size() == 4 && !plan.irreducible[0] &&
             plan.irreducible[1] && plan.irreducible[2] && !plan.irreducible[3],
         "structure: plan marks both endpoints of the irreducible edge");
      ck(plan.if_form_of[0].kind == o::if_form_e::then_only_v &&
             plan.if_form_of[0].join == 2,
         "structure: plan if-form of guard 0 = then_only at join 2");
      ck(plan.loop_form_of[0].kind == o::loop_form_e::none_v,
         "structure: after irreducible removal no loop row survives");
    }
    { // degenerate: empty CFG
      const auto plan = o::calculate_structure_plan<VX>(empty_forest(), 0,
                                                        std::vector<id_t>{});
      ck(plan.sese.regions.empty() && plan.if_form_of.empty() &&
             plan.layout_pos.empty(),
         "structure: plan on an empty CFG is empty everywhere");
    }
  }
}

// ===========================================================================
// E. optimize.hpp (namespace mjz::graph_ns, NOT opt_ns!) + the aggregators
// ===========================================================================
inline void drive_optimize() noexcept {
  { // ---- E1 : organize_graph_edges ---------------------------------------
    const auto f = rows_forest({{2, 1}, {0}});
    // NOTE: the documented `comp = std::ranges::less{}` default is NOT usable
    // (an auto&& parameter cannot be defaulted at the call site) - the
    // comparator must be passed explicitly:
    const auto sorted = g::organize_graph_edges<VX>(f, std::ranges::less{});
    ck(row_is(sorted, 0, {1, 2}) && row_is(sorted, 1, {0}),
       "optimize: organize_graph_edges sorts each row in place");
    const auto sorted2 =
        g::organize_graph_edges<VX>(f, [](id_t a, id_t b) noexcept {
          return b < a; // descending
        });
    ck(row_is(sorted2, 0, {2, 1}),
       "optimize: organize_graph_edges honors a custom comparator");
  }
  { // ---- E2 : trim_to_directed_graph_edges ------------------------------
    const auto f = rows_forest({{1, 0}, {1, 0}});
    const auto trimmed =
        g::trim_to_directed_graph_edges<VX>(f, std::ranges::less{});
    ck(row_is(trimmed, 0, {1}) && row_is(trimmed, 1, {}),
       "optimize: trim keeps only strictly-ascending edges (DAG view)");
  }
  { // ---- E3 : optimize_maximum_degree_ordering --------------------------
    const auto star = rows_forest({{1, 2, 3}, {0}, {0}, {0}});
    const auto ord = g::optimize_maximum_degree_ordering<VX>(star);
    ck(ord.size() == 4 && ord[0] == 0 && ord[1] == 1 && ord[2] == 2 &&
           ord[3] == 3,
       "optimize: max-degree ordering puts the degree-3 hub first");
    const auto par = rows_forest({{1, 1}, {0}});
    const auto ord2 = g::optimize_maximum_degree_ordering<VX>(par);
    ck(ord2.size() == 2 && ord2[0] == 0,
       "optimize: parallel edges count toward the degree bucket");
  }
  { // ---- E4 : optimize_maximum_cardinality_search_ordering -------------
    const auto e = rows_forest({{1}, {0}});
    const auto m1 = g::optimize_maximum_cardinality_search_ordering<VX>(e);
    ck(m1.size() == 2 && m1[0] == 0 && m1[1] == 1,
       "optimize: MCS ordering on one edge = [0,1] from the iota seed");
    const auto m2 = g::optimize_maximum_cardinality_search_ordering<VX>(
        e, std::vector<id_t>{1, 0});
    ck(m2.size() == 2 && m2[0] == 1 && m2[1] == 0,
       "optimize: MCS tie order follows the caller's seed order");
  }
  { // ---- E5 : optimize_transformer_ordering_graph ------------------------
    // keys 9/1/5 for nodes 0/1/2: ascending argsort = [1,2,0]
    const auto f = rows_forest({{1, 2}, {0, 2}, {0}});
    const auto res = g::optimize_transformer_ordering_graph<VX>(
        f, [](id_t i) noexcept -> id_t {
          const id_t keys[3] = {9, 1, 5};
          return keys[i];
        });
    ck(res.first.size() == 3 && res.first[0] == 1 && res.first[1] == 2 &&
           res.first[2] == 0,
       "optimize: transformer ordering argsorts by the caller key");
    ck(row_is(res.second, 0, {1, 2}) && row_is(res.second, 1, {2}) &&
           row_is(res.second, 2, {0, 1}),
       "optimize: transformer graph reindexes rows and edge targets");
  }
}

} // namespace ux_opt_ssa_ns

// one entry point, inline, returning the FAILED-check count.
inline int ux_opt_ssa() noexcept {
  using namespace ux_opt_ssa_ns;
  drive_ssa_opt();
  drive_ssa_debug();
  drive_sccp();
  drive_structure();
  drive_optimize();
  const cnt_t &c = counter();
  std::printf("ux_opt_ssa: %u/%u checks passed, %u failed\n", c.passed, c.total,
              c.failed);
  return int(c.failed);
}
