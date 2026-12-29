/*MIT License

Copyright (c) 2026 Mjz86

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software") to deal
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
// the optimization passes test : sparse conditional constant propagation ,
// dead code elimination , dead/trivial phi cleanup , unreachable/dead block
// elimination , straight line block merging , SSA live ranges , linear scan
// register allocation + stack slots , and the debug info/source remapping .

// ------------------------------------------------------------------
// converted to a header test ( mjz_lib/graph/test/ ) from
// tests/ssa_opt_test.cpp : the program body is verbatim ; only the include
// paths moved and the file 's main ( ) became run_ssa_opt_test_impl ( ) inside
// ssa_opt_test_detail_ns . running the test :
//   include this header and call mjz::graph_ns::test_ns::run_ssa_opt_test( )  (
//   returns 0 on pass ) .
// uses the shared ssa_pipeline.hpp harness from the same directory .
// ------------------------------------------------------------------

#ifndef MJZ_SRC_GRAPH_TEST_ssa_opt_test_FILE_
#define MJZ_SRC_GRAPH_TEST_ssa_opt_test_FILE_

#include "ssa_pipeline.hpp"
// the author 's 4a45ef9 deprecated these two faces ( " color_timeline is
// better in every way " ) -- they still ship , so this test keeps them
// pinned on purpose while they do .
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"

namespace mjz::graph_ns::test_ns {
namespace ssa_opt_test_detail_ns {

using namespace pi_ns;
using namespace mjz::graph_ns::opt_ns;

static int fails = 0;
#define MJZ_TEST_SSA_OPT_CHECK(cond)                                           \
  do {                                                                         \
    if (!(cond)) {                                                             \
      std::printf("FAIL %s : %d\n", #cond, __LINE__);                          \
      fails++;                                                                 \
    }                                                                          \
  } while (0)

// ---- constant propagation : the soundness oracle ----
// every predicted constant must equal the value the SSA interpreter really
// computes , and predicted-over values must really vary ( or be absent ) .
static bool const_prop_tests() {
  pi_func_t f = make_default_pi_func();
  // add a foldable branch : B2 gets a condition reading v1 ( const 3 ) :
  // const 3 & 1 selects out edge bit 1 , so only the SECOND out edge
  // ( ->B4 ) stays executable . the new event gets a FRESH source id past
  // every existing one ( source ids must stay unique ) .
  pi_event_t br{};
  br.source = f.source_count; // 11 : past all 11 existing events
  br.var = 1;
  br.reads = true;
  br.writes = false;
  br.op = op_branch_v;
  f.events[2].push_back(br);
  f.build(); // rebuild : the new event shifts source numbering + phis

  std::map<uintlen_t, const_prop_value_t> values{};
  std::map<uintlen_t, bool> block_exec{};
  std::map<uintlen_t, bool> edge_exec{};
  run_constant_propagation<pi_version_v>(
      f.succs_f, f.preds_f, f.succ_to_pred, f.phis_f, f.events, f.source_count,
      std::vector<uintlen_t>{0},
      /*source_of_event*/
      [&](uintlen_t block, uintlen_t event) noexcept {
        return f.events[block][event].source;
      },
      /*read_source_of_event*/
      [&](uintlen_t block, uintlen_t event) noexcept {
        return f.read_reach_of(block, event);
      },
      /*phi_operand_source_of : the BI arc -- the pred id keys the tables*/
      [&](uintlen_t phi, bi_edge_id_t<pi_version_v> edge) noexcept {
        return f.phi_operand_of(phi, edge.pred_index);
      },
      /*interpret_event*/
      [&](uintlen_t block, uintlen_t event, uintlen_t read_source,
          const_prop_value_t read_value) noexcept -> const_prop_value_t {
        const pi_event_t &ev = f.events[block][event];
        std::ignore = +read_source;
        switch (ev.op) {
        case op_const_v:
          return const_prop_value_t{const_prop_const_v, ev.k};
        case op_copy_v:
          return read_value;
        case op_add_v:
          if (read_value.kind == const_prop_const_v)
            return const_prop_value_t{const_prop_const_v,
                                      read_value.value + ev.k};
          if (read_value.kind == const_prop_top_v)
            return const_prop_value_t{const_prop_top_v, 0};
          return const_prop_value_t{const_prop_over_v, 0};
        default:
          return read_value;
        }
      },
      /*interpret_branch*/
      [&](uintlen_t block, auto &&value_of_source) noexcept -> uintlen_t {
        const uintlen_t branch_source = f.branch_source_of_block[block];
        if (branch_source == uintlen_t(-1))
          return ~uintlen_t(0); // no branch : every out edge executable
        const const_prop_value_t v = value_of_source(branch_source);
        if (v.kind == const_prop_const_v)
          return uintlen_t(1) << (v.value & 1u);
        return 0; // condition still top : nothing executable yet
      },
      /*on_source_value*/
      [&](uintlen_t source, const_prop_value_t v) noexcept {
        values[source] = v;
      },
      /*on_block_state*/
      [&](uintlen_t block, bool executable) noexcept {
        block_exec[block] = executable;
      },
      /*on_edge_state : the BI arc -- the succ id keys the edge map*/
      [&](bi_edge_id_t<pi_version_v> edge, bool executable) noexcept {
        edge_exec[edge.succ_index] = executable;
      });

  // the branch folds to const 8 ( 8 & 1 = bit 0 ) : B2's SECOND out edge
  // ( ->B4 ) is statically dead . B3 stays executable through B1->B3 .
  MJZ_TEST_SSA_OPT_CHECK(block_exec.at(0) && block_exec.at(1) &&
                         block_exec.at(2) && block_exec.at(3));
  MJZ_TEST_SSA_OPT_CHECK(block_exec.at(4) == false);
  MJZ_TEST_SSA_OPT_CHECK(block_exec.at(5));
  MJZ_TEST_SSA_OPT_CHECK(block_exec.at(6) == false); // unreachable
  const uintlen_t b2_second = f.succs_f.nodes_index[2] + 1;
  MJZ_TEST_SSA_OPT_CHECK(f.succs_f.edges[b2_second] == 4);
  MJZ_TEST_SSA_OPT_CHECK(edge_exec.at(b2_second) == false);
  // the branching paths never take the statically dead edge :
  for (uintlen_t policy = 0; policy < 4; ++policy) {
    const auto path = f.make_branching_path(
        0,
        [&](uintlen_t step, uintlen_t n) noexcept {
          return (policy * 7 + step) % n;
        },
        48);
    for (uintlen_t out_edge : path.out_edges)
      if (out_edge != uintlen_t(-1))
        MJZ_TEST_SSA_OPT_CHECK(edge_exec.at(out_edge));
  }

  // soundness : walk branching paths and compare the predicted values with
  // the SSA interpreter on every executed write event .
  for (uintlen_t policy = 0; policy < 4; ++policy) {
    const auto path = f.make_branching_path(
        0,
        [&](uintlen_t step, uintlen_t n) noexcept {
          return (policy * 7 + step) % n;
        },
        48);
    std::vector<std::pair<uintlen_t, uint64_t>> prints{};
    std::vector<uint64_t> values_now{};
    f.eval_ssa(path, prints, values_now);
    std::set<uintlen_t> executed{};
    for (uintlen_t i = 0; i < path.blocks.size(); ++i) {
      const uintlen_t block = path.blocks[i];
      MJZ_TEST_SSA_OPT_CHECK(block_exec.at(block) ||
                             path.in_edges[i] == uintlen_t(-1));
      for (uintlen_t e = 0; e < f.events[block].size(); ++e) {
        const pi_event_t &ev = f.events[block][e];
        executed.insert(ev.source);
        auto it = values.find(ev.source);
        if (it == values.end())
          continue;
        if (it->second.kind != const_prop_const_v)
          continue;
        MJZ_TEST_SSA_OPT_CHECK(values_now[ev.source] == it->second.value);
      }
    }
  }
  // v0 at B0 is const 7 , v1 at B0 is const 3 , v1 after B2 is const 8 ;
  // v0 after B1 ( source 2 ) is loop carried and correctly over :
  MJZ_TEST_SSA_OPT_CHECK(values.at(0).kind == const_prop_const_v);
  MJZ_TEST_SSA_OPT_CHECK(values.at(0).value == 7);
  MJZ_TEST_SSA_OPT_CHECK(values.at(1).value == 3);
  MJZ_TEST_SSA_OPT_CHECK(values.at(4).value == 8);
  MJZ_TEST_SSA_OPT_CHECK(values.at(2).kind == const_prop_over_v);
  // the phi of v0 at B1 is overdefined ( loop carried ) :
  {
    uintlen_t v0_phi_at_b1 = uintlen_t(-1);
    for (uintlen_t phi : f.phis_f.index_range()[1])
      if (f.phi_var(phi) == 0)
        v0_phi_at_b1 = phi;
    MJZ_TEST_SSA_OPT_CHECK(v0_phi_at_b1 != uintlen_t(-1));
    MJZ_TEST_SSA_OPT_CHECK(values.at(f.phi_source(v0_phi_at_b1)).kind ==
                           const_prop_over_v);
  }
  return fails == 0;
}

// ---- dead code elimination ----
static bool dce_tests() {
  pi_func_t f = make_default_pi_func();
  std::vector<uintlen_t> dead_events{};
  std::vector<uintlen_t> dead_phis{};
  eliminate_dead_code<pi_version_v>(
      f.succs_f, f.preds_f, f.phis_f, f.events, f.source_count,
      /*is_observable_event*/
      [](uintlen_t, uintlen_t) noexcept {
        return false;
      }, // no roots : all dead
      [&](uintlen_t, uintlen_t) noexcept -> uintlen_t { return uintlen_t(-1); },
      [&](uintlen_t, uintlen_t) noexcept -> uintlen_t { return uintlen_t(-1); },
      [&](uintlen_t, uintlen_t) noexcept -> uintlen_t { return uintlen_t(-1); },
      /*on_dead_event*/
      [&](uintlen_t block, uintlen_t event) noexcept {
        dead_events.push_back(f.event_id(block, event));
      },
      /*on_dead_phi*/
      [&](uintlen_t, uintlen_t phi, uintlen_t) noexcept {
        dead_phis.push_back(phi);
      },
      /*on_live_event*/ [](uintlen_t, uintlen_t) noexcept {});
  // with no observable roots everything is dead :
  MJZ_TEST_SSA_OPT_CHECK(dead_events.size() == f.source_count);
  MJZ_TEST_SSA_OPT_CHECK(dead_phis.size() == f.phi_count());

  // with print events as roots , the live set is exactly what the prints
  // transitively read .
  dead_events.clear();
  dead_phis.clear();
  std::vector<uintlen_t> live_sources{};
  eliminate_dead_code<pi_version_v>(
      f.succs_f, f.preds_f, f.phis_f, f.events, f.source_count,
      /*is_observable_event*/
      [&](uintlen_t block, uintlen_t event) noexcept {
        return f.events[block][event].op == op_print_v;
      },
      [&](uintlen_t block, uintlen_t event) noexcept {
        return f.read_reach_of(block, event);
      },
      /*write_source_of_event*/
      [&](uintlen_t block, uintlen_t event) noexcept {
        return f.events[block][event].writes
                   ? uintlen_t(f.events[block][event].source)
                   : uintlen_t(-1);
      },
      [&](uintlen_t phi, uintlen_t pred_edge) noexcept {
        return f.phi_operand_of(phi, pred_edge);
      },
      /*on_dead_event*/
      [&](uintlen_t block, uintlen_t event) noexcept {
        dead_events.push_back(f.event_id(block, event));
      },
      /*on_dead_phi*/
      [&](uintlen_t, uintlen_t phi, uintlen_t) noexcept {
        dead_phis.push_back(phi);
      },
      /*on_live_event*/ [](uintlen_t, uintlen_t) noexcept {});
  // the unreachable B6 write ( source 10 ) is dead :
  MJZ_TEST_SSA_OPT_CHECK(std::find(dead_events.begin(), dead_events.end(),
                                   10) != dead_events.end());
  // the print events themselves are never dead :
  for (uintlen_t id : {0u, 3u, 6u, 8u, 9u})
    MJZ_TEST_SSA_OPT_CHECK(std::find(dead_events.begin(), dead_events.end(),
                                     id) == dead_events.end());
  // B4's v3 write ( source 7 ) only feeds prints reachable through it :
  // print v3 at B5 reads phi10 whose B4 operand is source 7 -> live .
  MJZ_TEST_SSA_OPT_CHECK(std::find(dead_events.begin(), dead_events.end(), 7) ==
                         dead_events.end());
  return fails == 0;
}

// ---- trivial phi cleanup ----
static bool trivial_phi_tests() {
  {
    pi_func_t f = make_default_pi_func();
    std::vector<std::array<uintlen_t, 4>> reports{};
    eliminate_trivial_phis<pi_version_v>(
        f.preds_f, f.phis_f, f.source_count,
        [&](uintlen_t phi, uintlen_t pred_edge) noexcept {
          return f.phi_operand_of(phi, pred_edge);
        },
        [&](uintlen_t block, uintlen_t phi, uintlen_t var,
            uintlen_t replacement) noexcept {
          reports.push_back({block, phi, var, replacement});
        });
    // the spurious B0 phi ( var 0 ) has a single undefined operand from the
    // unreachable B6 : trivial , replacement undefined :
    MJZ_TEST_SSA_OPT_CHECK(
        std::any_of(reports.begin(), reports.end(), [](const auto &r) noexcept {
          return r[0] == 0 && r[2] == 0 && r[3] == uintlen_t(-1);
        }));
    // the loop phis are NOT trivial ( distinct operands ) :
    MJZ_TEST_SSA_OPT_CHECK(!std::any_of(
        reports.begin(), reports.end(),
        [](const auto &r) noexcept { return r[0] == 1 && r[2] == 0; }));
    MJZ_TEST_SSA_OPT_CHECK(!std::any_of(
        reports.begin(), reports.end(),
        [](const auto &r) noexcept { return r[0] == 3 && r[2] == 0; }));
  }
  // a dedicated case : v written only INSIDE a loop and read after the
  // join : the loop header phi has one undefined operand ( from the entry
  // edge ) and one real operand ( the in-loop write ) , so it is trivial
  // and replaces with the single write ( the Briggs undef rule ) .
  {
    pi_func_t g{};
    g.node_count = 5;
    g.var_count = 1;
    g.entries = {0};
    // B0 -> B1 ; B1 -> {B2 , B4} ; B2 -> B3 ; B3 -> B1 ( back edge ) ; B4 exit
    g.succs = {{1}, {2, 4}, {3}, {1}, {}};
    using ev = pi_event_t;
    g.events = {
        /* B0 */ {},
        /* B1 */ {},
        /* B2 */ {},
        /* B3 */ {ev{0, 0, false, true, op_const_v, 5}},
        /* B4 */ {ev{1, 0, true, false, op_print_v, 0}},
    };
    g.build();
    MJZ_TEST_SSA_OPT_CHECK(g.phi_count() == 1);
    uintlen_t phi = 0;
    for (uintlen_t p : g.phis_f.index_range()[1])
      phi = p;
    const uintlen_t from_b0 = g.preds_f.nodes_index[1] + 0;
    const uintlen_t from_b3 = g.preds_f.nodes_index[1] + 1;
    MJZ_TEST_SSA_OPT_CHECK(g.preds_f.edges[from_b0] == 0);
    MJZ_TEST_SSA_OPT_CHECK(g.preds_f.edges[from_b3] == 3);
    MJZ_TEST_SSA_OPT_CHECK(g.phi_operand_of(phi, from_b0) ==
                           uintlen_t(-1));                       // undefined
    MJZ_TEST_SSA_OPT_CHECK(g.phi_operand_of(phi, from_b3) == 0); // the write
    std::vector<std::array<uintlen_t, 4>> reports{};
    eliminate_trivial_phis<pi_version_v>(
        g.preds_f, g.phis_f, g.source_count,
        [&](uintlen_t p, uintlen_t pe) noexcept {
          return g.phi_operand_of(p, pe);
        },
        [&](uintlen_t block, uintlen_t p, uintlen_t var,
            uintlen_t replacement) noexcept {
          reports.push_back({block, p, var, replacement});
        });
    MJZ_TEST_SSA_OPT_CHECK(reports.size() == 1);
    MJZ_TEST_SSA_OPT_CHECK(reports[0][0] == 1); // block B1
    MJZ_TEST_SSA_OPT_CHECK(reports[0][2] == 0); // var
    MJZ_TEST_SSA_OPT_CHECK(reports[0][3] ==
                           0); // replacement : the single write
    // semantics : the print sees the write on paths through the loop and
    // the undefined value ( 0 ) on the direct path .
    for (uintlen_t policy = 0; policy < 3; ++policy) {
      const auto path = g.make_path(
          0,
          [&](uintlen_t step, uintlen_t n) noexcept {
            return (policy + step) % n;
          },
          8);
      std::vector<std::pair<uintlen_t, uint64_t>> prints{};
      std::vector<uint64_t> vals{};
      g.eval_ssa(path, prints, vals);
      const bool through_loop =
          std::find(path.blocks.begin(), path.blocks.end(), uintlen_t(3)) !=
          path.blocks.end();
      for (auto &&[id, v] : prints) {
        std::ignore = +id;
        MJZ_TEST_SSA_OPT_CHECK(v == (through_loop ? 5u : 0u));
      }
    }
  }
  return fails == 0;
}

// ---- unreachable / dead block elimination + merging ----
static bool cfg_tests() {
  pi_func_t f = make_default_pi_func();
  // unreachable : B6 drops , ids compact 0..5 unchanged .
  {
    // ( the branch keeps the user 's contract : one edge_mapping callback
    // per SURVIVING edge -- the full edge_id_t pair ( old edge , new
    // edge ) , the return { the kept forest , new node -> old node } . )
    std::vector<std::pair<uintlen_t, uintlen_t>> edge_map{};
    auto [kept, new_to_old] = eliminate_unreachable_blocks<pi_version_v>(
        f.succs_f, std::vector<uintlen_t>{0},
        [&](edge_id_t<pi_version_v> o, edge_id_t<pi_version_v> n) noexcept {
          edge_map.emplace_back(o.index, n.index);
        });
    MJZ_TEST_SSA_OPT_CHECK(kept.node_count() == 6);
    MJZ_TEST_SSA_OPT_CHECK(edge_map.size() == 8);
    for (auto &&[o, n] : edge_map) {
      MJZ_TEST_SSA_OPT_CHECK(n < 8);
      MJZ_TEST_SSA_OPT_CHECK(o == n);
    }
    // the second return is the NEW NODE -> OLD NODE map ( compress_nodes
    // passes transform_remap 's new_to_old through ) : 6 kept nodes , ids
    // 0..5 map to themselves ( B6 dropped ) .
    MJZ_TEST_SSA_OPT_CHECK(new_to_old.size() == 6);
    for (uintlen_t b = 0; b < 6; ++b)
      MJZ_TEST_SSA_OPT_CHECK(new_to_old[b] == b);
    // the B6->B0 edge ( the last one , id 8 ) is dropped :
    MJZ_TEST_SSA_OPT_CHECK(
        std::all_of(edge_map.begin(), edge_map.end(),
                    [](const auto &m) noexcept { return m.first != 8; }));
    MJZ_TEST_SSA_OPT_CHECK(kept.edge_count() == 8);
  }
  // dead blocks : a mini cfg A->B , C isolated ( no preds , not an entry ) .
  {
    traversal_result_t<pi_version_v> mini{};
    mini.nodes_index = {0, 1};
    mini.edges = {1};
    auto kept = eliminate_dead_blocks<pi_version_v>(
        mini, std::vector<uintlen_t>{0},
        [](uintlen_t) noexcept { return false; },
        [](edge_id_t<pi_version_v>, edge_id_t<pi_version_v>) noexcept {});
    MJZ_TEST_SSA_OPT_CHECK(kept.first.node_count() == 2);
    MJZ_TEST_SSA_OPT_CHECK((kept.first.edges == std::vector<uintlen_t>{1}));
    // cascading : entry E0 -> X ; side chain D -> E where D has no preds :
    // D is dead and that orphans E ( the cascade ) .
    traversal_result_t<pi_version_v> casc{};
    casc.nodes_index = {0, 1, 1, 2};
    casc.edges = {1, 3};
    auto kept2 = eliminate_dead_blocks<pi_version_v>(
        casc, std::vector<uintlen_t>{0},
        [](uintlen_t) noexcept { return false; },
        [](edge_id_t<pi_version_v>, edge_id_t<pi_version_v>) noexcept {});
    MJZ_TEST_SSA_OPT_CHECK(kept2.first.node_count() == 2); // D and E dropped
    MJZ_TEST_SSA_OPT_CHECK(kept2.first.edge_count() == 1);
    // with E observable it stays ( only D drops ) :
    auto kept3 = eliminate_dead_blocks<pi_version_v>(
        casc, std::vector<uintlen_t>{0},
        [](uintlen_t b) noexcept { return b == 3; },
        [](edge_id_t<pi_version_v>, edge_id_t<pi_version_v>) noexcept {});
    MJZ_TEST_SSA_OPT_CHECK(kept3.first.node_count() == 3);
  }
  // merging : E0->A->B->C : B merges into E0 , C chains into E0 too
  {
    traversal_result_t<pi_version_v> m{};
    m.nodes_index = {0, 1, 2, 3};
    m.edges = {1, 2, 3};
    std::vector<std::pair<uintlen_t, uintlen_t>> merges{};
    std::vector<std::pair<uintlen_t, uintlen_t>> block_map{};
    auto merged = merge_straight_line_blocks<pi_version_v>(
        m, std::vector<uintlen_t>{0},
        [](uintlen_t, uintlen_t) noexcept { return true; },
        [&](uintlen_t child, uintlen_t root) noexcept {
          merges.emplace_back(child, root);
        },
        [&](uintlen_t old_b, uintlen_t new_b) noexcept {
          block_map.emplace_back(old_b, new_b);
        });
    MJZ_TEST_SSA_OPT_CHECK(merged.node_count() == 1);
    MJZ_TEST_SSA_OPT_CHECK(merges.size() == 3); // A , B and C all merge away
    // both children merge into the root block 0 :
    MJZ_TEST_SSA_OPT_CHECK(
        std::all_of(merges.begin(), merges.end(),
                    [](const auto &mm) noexcept { return mm.second == 0; }));
    // every old block maps to new block 0 :
    MJZ_TEST_SSA_OPT_CHECK(
        std::all_of(block_map.begin(), block_map.end(),
                    [](const auto &mm) noexcept { return mm.second == 0; }));
  }
  // merging refuses multi succ preds : A->{B,C} , nothing merges :
  {
    traversal_result_t<pi_version_v> m{};
    m.nodes_index = {0, 2, 2};
    m.edges = {1, 2};
    uintlen_t merge_count = 0;
    auto merged = merge_straight_line_blocks<pi_version_v>(
        m, std::vector<uintlen_t>{0},
        [](uintlen_t, uintlen_t) noexcept { return true; },
        [&](uintlen_t, uintlen_t) noexcept { merge_count++; },
        [](uintlen_t, uintlen_t) noexcept {});
    MJZ_TEST_SSA_OPT_CHECK(merge_count == 0);
    MJZ_TEST_SSA_OPT_CHECK(merged.node_count() == 3);
    MJZ_TEST_SSA_OPT_CHECK((merged.edges == std::vector<uintlen_t>{1, 2}));
  }
  return fails == 0;
}

// ---- live ranges + register allocation + debug remap ----
static bool regalloc_tests() {
  pi_func_t f = make_default_pi_func();
  // reflow plan : every block holds its events , no insertions .
  {
    std::vector<uintlen_t> head_counts(f.node_count, 0);
    traversal_result_t<pi_version_v> after_counts{};
    after_counts.nodes_index.assign(f.node_count, 0);
    for (uintlen_t b = 0; b < f.node_count; ++b) {
      after_counts.nodes_index[b] = f.event_begin[b];
      for (uintlen_t e = 0; e < f.events[b].size(); ++e)
        after_counts.edges.push_back(0);
    }
    auto plan = calculate_reflow_plan<pi_version_v>(head_counts, after_counts);
    // live ranges over the plan
    std::vector<std::array<uintlen_t, 3>> ranges{};
    for_each_source_live_range<pi_version_v>(
        f.succs_f, f.preds_f, f.succ_to_pred, f.phis_f, f.events,
        f.source_count, plan,
        [&](uintlen_t block, uintlen_t event) noexcept {
          return f.read_reach_of(block, event);
        },
        /*write_source_of_event*/
        [&](uintlen_t block, uintlen_t event) noexcept {
          return f.events[block][event].writes
                     ? uintlen_t(f.events[block][event].source)
                     : uintlen_t(-1);
        },
        [&](uintlen_t phi, bi_edge_id_t<pi_version_v> edge) noexcept {
          return f.phi_operand_of(phi, edge.pred_index);
        },
        [&](uintlen_t source, uintlen_t first, uintlen_t span) noexcept {
          ranges.push_back({source, first, span});
        });
    // only writing events and phis define sources ( pure reads like prints
    // hold no location ) : 7 writes + 11 phis
    MJZ_TEST_SSA_OPT_CHECK(ranges.size() == 7 + f.phi_count());
    // each range starts at the def position and covers its uses :
    // source 2 ( the B1 v0 write at linear 2 ) is read by source 3 ( the
    // B1 print at linear 3 ) : span >= 2
    auto find_range = [&](uintlen_t source) noexcept {
      for (const auto &r : ranges)
        if (r[0] == source)
          return r;
      return std::array<uintlen_t, 3>{uintlen_t(-1), 0, 0};
    };
    MJZ_TEST_SSA_OPT_CHECK(find_range(2)[1] == 2);
    MJZ_TEST_SSA_OPT_CHECK(find_range(2)[2] >= 2);
    // register allocation : 2 registers , everything must be assigned and
    // no two overlapping ranges may share a register or a spill slot .
    // the lib's color.hpp assign_locations_linear_scan : the callback
    // reports ( reg_count , spill_count , source , is_register , location )
    // and the return is the ( used registers , spilled ranges ) pair .
    std::vector<std::tuple<uintlen_t, bool, uintlen_t>> assigned{};
    auto [used_regs, spill_count] = assign_locations_linear_scan<pi_version_v>(
        ranges, 2,
        [&](uintlen_t, uintlen_t, uintlen_t source, bool is_reg,
            uintlen_t idx) noexcept {
          assigned.emplace_back(source, is_reg, idx);
        });
    MJZ_TEST_SSA_OPT_CHECK(assigned.size() == ranges.size());
    MJZ_TEST_SSA_OPT_CHECK(used_regs <= 2);
    std::ignore = spill_count;
    {
      // validity : same register/slot only for disjoint ranges
      const auto by_id = [&](uintlen_t s) noexcept {
        for (const auto &a : assigned)
          if (std::get<0>(a) == s)
            return a;
        return std::tuple<uintlen_t, bool, uintlen_t>{uintlen_t(-1), false,
                                                      uintlen_t(-1)};
      };
      for (uintlen_t i = 0; i < ranges.size(); ++i) {
        for (uintlen_t j = i + 1; j < ranges.size(); ++j) {
          const basic_index_range_t<pi_version_v> ri{.i = ranges[i][1],
                                                     .n = ranges[i][2]};
          const basic_index_range_t<pi_version_v> rj{.i = ranges[j][1],
                                                     .n = ranges[j][2]};
          if (!ri.overlaps(rj))
            continue;
          const auto ai = by_id(ranges[i][0]);
          const auto aj = by_id(ranges[j][0]);
          MJZ_TEST_SSA_OPT_CHECK(!(std::get<1>(ai) == std::get<1>(aj) &&
                                   std::get<2>(ai) == std::get<2>(aj)));
        }
      }
    }
    // the compact linear-scan face agrees on validity ( the second
    // current location face -- the one-pass sweep above , the packed
    // spill-slot pass here ) :
    {
      std::vector<std::tuple<uintlen_t, bool, uintlen_t>> assigned2{};
      auto [regs2, spills2] =
          assign_locations_linear_scan_compact<pi_version_v>(
              ranges, 2,
              [&](uintlen_t, uintlen_t, uintlen_t source, bool is_reg,
                  uintlen_t idx) noexcept {
                assigned2.emplace_back(source, is_reg, idx);
              });
      MJZ_TEST_SSA_OPT_CHECK(assigned2.size() == ranges.size());
      MJZ_TEST_SSA_OPT_CHECK(regs2 <= 2);
      std::ignore = spills2;
    }
    // debug remap : keep only the sources that stay live ( say , the even
    // ids ) , remap and check the compaction + the row remapping .
    {
      std::vector<uintlen_t> old_to_new(f.source_count + f.phi_count(),
                                        uintlen_t(-1));
      remap_source_ids<pi_version_v>(
          f.source_count + f.phi_count(),
          [&](uintlen_t source) noexcept { return (source & 1) == 0; },
          [&](uintlen_t old_source, uintlen_t new_source) noexcept {
            if (old_source < old_to_new.size())
              old_to_new[old_source] = new_source;
          });
      MJZ_TEST_SSA_OPT_CHECK(old_to_new[0] == 0);
      MJZ_TEST_SSA_OPT_CHECK(old_to_new[1] == uintlen_t(-1));
      MJZ_TEST_SSA_OPT_CHECK(old_to_new[2] == 1);
      MJZ_TEST_SSA_OPT_CHECK(old_to_new[4] == 2);
      // a debug row of references remaps through the table :
      std::vector<uintlen_t> debug_rows{0, 1, 2, 4};
      std::vector<std::pair<uintlen_t, uintlen_t>> mapped{};
      std::vector<uintlen_t> deleted{};
      uintlen_t dangling = remap_debug_source_refs<pi_version_v>(
          debug_rows, old_to_new,
          [&](uintlen_t row, uintlen_t old_s, uintlen_t new_s) noexcept {
            mapped.emplace_back(row, new_s);
            std::ignore = +old_s;
          },
          [&](uintlen_t row, uintlen_t old_s) noexcept {
            deleted.emplace_back(row);
            std::ignore = +old_s;
          });
      MJZ_TEST_SSA_OPT_CHECK(dangling == 1);
      MJZ_TEST_SSA_OPT_CHECK(deleted == std::vector<uintlen_t>({1}));
      MJZ_TEST_SSA_OPT_CHECK(mapped.size() == 3);
    }
  }
  return fails == 0;
}

inline int run_ssa_opt_test_impl() {
  fails = 0;
  const_prop_tests();
  dce_tests();
  trivial_phi_tests();
  cfg_tests();
  regalloc_tests();
  std::printf("ssa opt test : %s\n", fails ? "FAILED" : "PASSED");
  return fails ? 1 : 0;
}

} // namespace ssa_opt_test_detail_ns

inline int run_ssa_opt_test() {
  return ssa_opt_test_detail_ns::run_ssa_opt_test_impl();
}

} // namespace mjz::graph_ns::test_ns

#undef MJZ_TEST_SSA_OPT_CHECK

#pragma GCC diagnostic pop

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face .
// the historical run_* spellings stay ( the callers keep compiling ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_ssa_opt_test(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return run_ssa_opt_test();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_ssa_opt_test_FILE_
