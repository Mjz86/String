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

// SSA construction (graph/ssa.hpp) correctness test for the fix branch.
// updated for the new API : rename_ssa takes write_count and the
// set_phi_slot callback now receives the successor block too.
// make_basic_inv_forest_callbacked now fills rows FORWARD (pred rows and
// phi rows come out in source order , not reversed like before).
//
// the cfg :
//   B0 ----> B1 <-----+
//            | \      |
//            v  v     |
//   B5      B2  B4    |
// (dead)     |        |
//            v        |
//           B3 -------+
// vars : v0 defined in B0,B3 (read in B2,B4) -> phi in B1
//        v1 defined in B0     (read in B4)   -> no phi
//        v2 defined in B2     (read in B3)   -> phi in B1 (undef on entry)
//
// ------------------------------------------------------------------
// converted to a header test ( mjz_lib/graph/test/ ) from tests/ssa_test.cpp :
// the program body is verbatim ; only the include paths moved and the
// file 's main ( ) became run_ssa_test_impl ( ) inside ssa_test_detail_ns .
// running the test :
//   include this header and call mjz::graph_ns::test_ns::run_ssa_test( )  (
//   returns 0 on pass ) .
//
// the compile-time check is stage-split : the shared chain ( the inverse
// with the bijection , the dominators , the forests , the phis , the
// rename walk , the reflow ) is built by one fixture and each stage
// carries its own static_assert -- a failing host names the exact stage
// instead of the one opaque 'SSA construction test failed!' line .
// ------------------------------------------------------------------

#ifndef MJZ_SRC_GRAPH_TEST_ssa_test_FILE_
#define MJZ_SRC_GRAPH_TEST_ssa_test_FILE_

#include "../../alllib_import.hpp"
#include "../dom.hpp"
#include "../ssa.hpp"

namespace mjz::graph_ns::test_ns {
namespace ssa_test_detail_ns {

using namespace mjz;
using namespace mjz::graph_ns;
inline static constexpr version_t version_v{};

struct event_t {
  uintlen_t source_index;
  uintlen_t var_index;
  bool reads;
  bool writes;
};

using forest_t = traversal_result_t<version_v>;

MJZ_CX_FN bool eq_forest(const forest_t &f, std::vector<uintlen_t> nodes,
                         std::vector<uintlen_t> edges) noexcept {
  return f.nodes_index == nodes && f.edges == edges;
}

// the shared fixture : the cfg , its inverse with the edge bijection ,
// the dominators , the dominator forest , the dominance frontiers , the
// write blocks of the vars , the phis of the blocks and the event rows .
struct ssa_test_fixture_t {
  forest_t succs{};
  forest_t preds{};
  std::vector<uintlen_t> succ_to_pred{};
  std::vector<uintlen_t> idoms{};
  forest_t dom_forest{};
  forest_t dominance_frontiers{};
  forest_t write_blocks_of_var{};
  forest_t phis_of_block{};
  std::vector<std::vector<event_t>> events{};

  MJZ_CX_FN ssa_test_fixture_t() noexcept {
    // B0:{B1} B1:{B2,B4} B2:{B3} B3:{B1} B4:{} B5:{}
    succs.nodes_index = {0, 1, 3, 4, 5, 5};
    succs.edges = {1, 2, 4, 3, 1};
    auto [preds_, succ_to_pred_] = succs.make_inv_bij(uintlen_t(6), false);
    preds = std::move(preds_);
    succ_to_pred = std::move(succ_to_pred_);
    idoms = calculate_dominators_from_entry<version_v>(0, succs, preds);
    dom_forest = make_dominator_forest_given_dominators<version_v>(idoms);
    dominance_frontiers =
        calculate_dominance_frontiers_given_dominators<version_v>(idoms, preds);
    // v0:{B0,B3} v1:{B0} v2:{B2}
    write_blocks_of_var.nodes_index = {0, 2, 3};
    write_blocks_of_var.edges = {0, 3, 0, 2};
    phis_of_block = calculate_phis_of_block<version_v>(
        dominance_frontiers, write_blocks_of_var,
        make_edgeless_view_of<version_v>(write_blocks_of_var));
    events.resize(6);
    events[0] = {{0, 0, false, true}, {1, 1, false, true}};
    events[2] = {{2, 2, false, true}, {3, 0, true, false}};
    events[3] = {{4, 0, false, true}, {5, 2, true, false}};
    events[4] = {{6, 0, true, false}, {7, 1, true, false}};
  }
};

// stage 1 : the inverse forest rows and the edge bijection .
MJZ_CX_FN bool ssa_inv_bij_stage_impl() noexcept {
  const ssa_test_fixture_t fx_{};
  if (fx_.preds.nodes_index != std::vector<uintlen_t>{0, 0, 2, 3, 4, 5}) {
    return false;
  }
  // the rows of the inverse forest now come out in source order :
  // B1 preds {B0,B3} B2 {B1} B3 {B2} B4 {B1}
  if (fx_.preds.edges != std::vector<uintlen_t>{0, 3, 1, 2, 1}) {
    return false;
  }
  // succ edge 0 (B0->B1) -> pred edge 0 ; 1 (B1->B2) -> 2 ;
  // 2 (B1->B4) -> 4 ; 3 (B2->B3) -> 3 ; 4 (B3->B1) -> 1
  if (fx_.succ_to_pred != std::vector<uintlen_t>{0, 2, 4, 3, 1}) {
    return false;
  }
  return true;
}

// stage 2 : the dominators , the dominator forest and the frontiers --
// one static_assert per kernel ( a failing host names the exact kernel
// , not just the stage ) .
MJZ_CX_FN bool ssa_idoms_stage_impl() noexcept {
  const ssa_test_fixture_t fx_{};
  // B5 is unreachable so it keeps uintlen_t(-1)
  if (fx_.idoms != std::vector<uintlen_t>{0, 0, 1, 2, 1, uintlen_t(-1)}) {
    return false;
  }
  return true;
}
MJZ_CX_FN bool ssa_dom_forest_stage_impl() noexcept {
  const ssa_test_fixture_t fx_{};
  // B0:{B1} B1:{B2,B4} B2:{B3} B3:{} B4:{} B5:{}
  // (make_forest_given_parents_includes fills children rows forwards
  //  so B1's children come out as {B2,B4})
  if (!eq_forest(fx_.dom_forest, {0, 1, 3, 4, 4, 4}, {1, 2, 4, 3})) {
    return false;
  }
  return true;
}
MJZ_CX_FN bool ssa_frontiers_stage_impl() noexcept {
  const ssa_test_fixture_t fx_{};
  // DF(B1)={B1} DF(B2)={B1} DF(B3)={B1}
  if (!eq_forest(fx_.dominance_frontiers, {0, 0, 1, 2, 3, 3}, {1, 1, 1})) {
    return false;
  }
  return true;
}

// stage 3 : the phi placement forests ( both directions ) -- one
// static_assert per kernel .
MJZ_CX_FN bool ssa_blocks_of_phis_stage_impl() noexcept {
  const ssa_test_fixture_t fx_{};
  auto blocks_of_phis = calculate_blocks_of_phis<version_v>(
      fx_.dominance_frontiers, fx_.write_blocks_of_var,
      make_edgeless_view_of<version_v>(fx_.write_blocks_of_var));
  // v0:{B1} v1:{} v2:{B1}
  if (!eq_forest(blocks_of_phis, {0, 1, 1}, {1, 1})) {
    return false;
  }
  return true;
}
MJZ_CX_FN bool ssa_phis_of_block_stage_impl() noexcept {
  const ssa_test_fixture_t fx_{};
  // B1 has the phi of var0 then the phi of var2 (source order now)
  if (!eq_forest(fx_.phis_of_block, {0, 0, 2, 2, 2, 2}, {0, 2})) {
    return false;
  }
  return true;
}

// stage 4 : the rename walk ( the callback streams and the scratch
// restore ) . every seat takes the LIVE current-defs view first --
// the var-top pipeline over the scratch arena -- and the edge seats
// ride ONE bi_edge_id_t ( the succ arc + its pred twin ) .
MJZ_CX_FN bool ssa_rename_stage_impl() noexcept {
  const ssa_test_fixture_t fx_{};
  std::vector<uintlen_t> starts{}, children{}, ends{};
  std::vector<uintlen_t> phi_srcs{}, slots{}, reads{}, writes{};
  std::vector<uintlen_t> event_begins{}, event_ends{}, edge_obs{};

  std::vector<uintlen_t> scratch{42};

  rename_ssa<version_v>(
      scratch, 3, 8, 4, fx_.idoms, fx_.dom_forest, fx_.succs, fx_.preds,
      fx_.succ_to_pred, fx_.phis_of_block, fx_.events,
      /*set_phi_source (view , src , phi , block , reach , var)*/
      [&](auto &&, uintlen_t src, uintlen_t phi, uintlen_t blk, uintlen_t reach,
          uintlen_t var) noexcept {
        phi_srcs.insert(phi_srcs.end(), {src, phi, blk, reach, var});
      },
      /*set_phi_slot (view , phi , edge , slot , reach , var)*/
      [&](auto &&, uintlen_t phi, bi_edge_id_t<version_v> edge, uintlen_t slot,
          uintlen_t reach, uintlen_t var) noexcept {
        slots.insert(slots.end(), {phi, slot, edge.succ_index, edge.pred_index,
                                   edge.from, edge.to, reach, var});
      },
      [&](auto &&, uintlen_t src, uintlen_t event, uintlen_t blk,
          uintlen_t reach, uintlen_t var) noexcept {
        reads.insert(reads.end(), {src, event, blk, reach, var});
      },
      [&](auto &&, uintlen_t src, uintlen_t event, uintlen_t blk,
          uintlen_t var) noexcept {
        writes.insert(writes.end(), {src, event, blk, var});
      },
      /*observe_node_event_begin_view (view , block)*/
      [&](auto &&, uintlen_t blk) noexcept { event_begins.push_back(blk); },
      /*observe_node_event_end_view (view , block)*/
      [&](auto &&, uintlen_t blk) noexcept { event_ends.push_back(blk); },
      /*observe_edge_view (view , edge , slot)*/
      [&](auto &&, bi_edge_id_t<version_v> edge, uintlen_t slot) noexcept {
        edge_obs.insert(edge_obs.end(), {edge.succ_index, edge.pred_index,
                                         edge.from, edge.to, slot});
      },
      [&](auto &&, uintlen_t blk) noexcept { starts.push_back(blk); },
      [&](auto &&, uintlen_t blk) noexcept { children.push_back(blk); },
      [&](auto &&, uintlen_t blk) noexcept { ends.push_back(blk); },
      /*push_log*/ [](auto &&, uintlen_t, uintlen_t, uintlen_t) noexcept {},
      /*pop_log*/ [](auto &&, uintlen_t, uintlen_t, uintlen_t) noexcept {});

  // the scratch buffer must be restored to its old contents
  if (scratch != std::vector<uintlen_t>{42}) {
    return false;
  }

  // dfs pre order of the dominator tree ; B5 is unreachable
  // (children rows are filled forwards by make_forest_given_parents_includes
  //  so B1's children come out as {B2,B4})
  if (starts != std::vector<uintlen_t>{0, 1, 2, 3, 4}) {
    return false;
  }
  if (children != std::vector<uintlen_t>{0, 1, 2, 3, 4}) {
    return false;
  }
  // dfs post order
  if (ends != std::vector<uintlen_t>{3, 2, 4, 1, 0}) {
    return false;
  }

  // phi0 = var0 phi at B1 : entry reaching def is source 0
  // phi1 = var2 phi at B1 : no reaching def on entry (uintlen_t(-1))
  // (src , phi , block , reaching source , var index)
  if (phi_srcs !=
      std::vector<uintlen_t>{8, 0, 1, 0, 0, 9, 1, 1, uintlen_t(-1), 2}) {
    return false;
  }

  // (src , event , block , var)
  if (writes !=
      std::vector<uintlen_t>{0, 0, 0, 0, 1, 1, 0, 1, 2, 0, 2, 2, 4, 0, 3, 0}) {
    return false;
  }

  // (src , event , block , reaching source , var)
  // B2/B3 are visited before B4 but the reaching defs are still correct :
  // reads of v0 see the phi source 8 and reads of v1 see source 1
  if (reads != std::vector<uintlen_t>{3, 1, 2, 8, 0, 5, 1, 3, 2, 2,
                                      6, 0, 4, 8, 0, 7, 1, 4, 1, 1}) {
    return false;
  }

  // (phi , pred slot , succ edge , pred edge , from , succ , reaching
  // source , var index) -- the bi_edge_id_t 's own fields , same stream
  // B0->B1 is pred slot 0 , B3->B1 is pred slot 1 (source order now) :
  // phi0 (var0) has reaching source 0 from B0 and 4 from B3 ;
  // phi1 (var2) has none from B0 and source 2 from B3
  if (slots != std::vector<uintlen_t>{
                   0, 0, 0, 0, 0, 1, 0, 0, 1, 0, 0, 0, 0, 1, uintlen_t(-1),
                   2, 0, 1, 4, 1, 3, 1, 4, 0, 1, 1, 4, 1, 3, 1,
                   2, 2}) {
    return false;
  }

  // the event bracket observers fire once per walked block , the
  // same stream as start_block ( B5 is unreachable , never walked )
  if (event_begins != starts || event_ends != starts) {
    return false;
  }
  // every succ edge of every walked block observed exactly once , in
  // walk order : (succ edge , pred edge , from , to , pred slot)
  if (edge_obs != std::vector<uintlen_t>{0, 0, 0, 1, 0, 1, 2, 1, 2, 0, 2, 4, 1,
                                         4, 0, 3, 3, 2, 3, 0, 4, 1, 3, 1, 1}) {
    return false;
  }
  return true;
}

// stage 5 : the reflow plan .
MJZ_CX_FN bool ssa_reflow_stage_impl() noexcept {
  forest_t inst_after_counts{};
  // block0 : 2 instructions (after counts 1 and 0) ; block1 : 1 (after count 0)
  inst_after_counts.nodes_index = {0, 2};
  inst_after_counts.edges = {1, 0, 0};
  std::vector<uintlen_t> head_counts{1, 0};
  auto plan = calculate_reflow_plan<version_v>(head_counts, inst_after_counts);
  // [ block starts 0,4 | total 5 | per-instruction indices 1,3,4 ]
  if (plan != std::vector<uintlen_t>{0, 4, 5, 1, 3, 4}) {
    return false;
  }

  // with instruction 2 (the last one) deleted (after count uintlen_t(-1))
  inst_after_counts.edges = {1, 0, uintlen_t(-1)};
  plan = calculate_reflow_plan<version_v>(head_counts, inst_after_counts);
  // deleted instructions take no space but keep an index
  if (plan != std::vector<uintlen_t>{0, 4, 4, 1, 3, 4}) {
    return false;
  }
  return true;
}

// run the stages at compile time too (checks UB free constexpr execution) ;
// each stage names itself , so a failing host points at the exact check
// family instead of one opaque message .
// THE BUDGET : the fixture chain ( make_inv_bij + the dsu dominators +
// the frontiers + the phi placement , ~450K constexpr ops on gcc thanks
// to its call cache , far more on the clang hosts ) rides past the 1M
// step default of the strict hosts , so the seven fixture stages are
// OPT - IN : define MJZ_SSA_TEST_CX_STAGES_ to 1 ( with a raised step
// budget where the host needs it ) to run the whole chain in the
// compiler . the reflow stage ( ~30K ops , no fixture ) stays on
// everywhere . the runtime test below runs every stage either way .
#ifndef MJZ_SSA_TEST_CX_STAGES_
#define MJZ_SSA_TEST_CX_STAGES_ 0
#endif
#if MJZ_SSA_TEST_CX_STAGES_
static_assert(ssa_inv_bij_stage_impl(), "SSA inv bij stage failed!");
static_assert(ssa_idoms_stage_impl(), "SSA idoms stage failed!");
static_assert(ssa_dom_forest_stage_impl(), "SSA dom forest stage failed!");
static_assert(ssa_frontiers_stage_impl(), "SSA frontiers stage failed!");
static_assert(ssa_blocks_of_phis_stage_impl(),
              "SSA blocks of phis stage failed!");
static_assert(ssa_phis_of_block_stage_impl(),
              "SSA phis of block stage failed!");
static_assert(ssa_rename_stage_impl(), "SSA rename stage failed!");
#endif
static_assert(ssa_reflow_stage_impl(), "SSA reflow stage failed!");
MJZ_CX_FN bool ssa_reflow_test_impl() noexcept {
  return ssa_inv_bij_stage_impl() && ssa_idoms_stage_impl() &&
         ssa_dom_forest_stage_impl() && ssa_frontiers_stage_impl() &&
         ssa_blocks_of_phis_stage_impl() && ssa_phis_of_block_stage_impl() &&
         ssa_rename_stage_impl() && ssa_reflow_stage_impl();
}

inline int run_ssa_test_impl() {
  bool ok = ssa_reflow_test_impl();
  std::printf("ssa + reflow test : %s\n", ok ? "PASSED" : "FAILED");
  return ok ? 0 : 1;
}

} // namespace ssa_test_detail_ns

inline int run_ssa_test() { return ssa_test_detail_ns::run_ssa_test_impl(); }

} // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face .
// the historical run_* spellings stay ( the callers keep compiling ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_ssa_test(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return run_ssa_test();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_ssa_test_FILE_
