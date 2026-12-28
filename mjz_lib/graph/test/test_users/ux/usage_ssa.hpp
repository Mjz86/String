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
#ifndef MJZ_TEST_USERS_UX_usage_ssa_FILE_
#define MJZ_TEST_USERS_UX_usage_ssa_FILE_

// First-time-user UX exercise of:
//   mjz_lib/graph/ssa.hpp        (phi placement / SSA rename / misc faces)
//   mjz_lib/graph/ssa_destruct.hpp (SSA destruction lowering faces)
// Includes are spelled as true-relative paths from this file's directory.

#include "../../../ssa.hpp"
#include "../../../ssa_destruct.hpp"

namespace ux_ssa_ns {

using mjz::graph_ns::bi_edge_id_t;
using mjz::graph_ns::dummy_lambda_t;
using mjz::graph_ns::edge_id_t;
using mjz::graph_ns::traversal_result_t;
using mjz::graph_ns::uintlen_t;
namespace g = mjz::graph_ns;

inline constexpr mjz::version_t VX{};

inline std::vector<uintlen_t> row_of(const auto &forest, uintlen_t node) {
  auto r = forest.get_toes_of(node);
  return std::vector<uintlen_t>(r.begin(), r.end());
}

inline bool eq_rows(const auto &forest,
                    const std::vector<std::vector<uintlen_t>> &want) {
  if (forest.node_count() != uintlen_t(want.size()))
    return false;
  for (uintlen_t i = 0; i < want.size(); ++i)
    if (row_of(forest, i) != want[i])
      return false;
  return true;
}

inline std::vector<uintlen_t> sorted_vec(std::vector<uintlen_t> v) {
  std::sort(v.begin(), v.end());
  return v;
}

struct copy_move_t {
  uintlen_t from{};
  uintlen_t to{};
};

inline std::vector<uintlen_t> sim_moves(const std::vector<copy_move_t> &moves) {
  std::vector<uintlen_t> v(256);
  for (uintlen_t i = 0; i < 256; ++i)
    v[i] = i;
  for (const auto &m : moves)
    v[m.to] = v[m.from];
  return v;
}

inline int ux_ssa() {
  unsigned passed = 0, failed = 0;
  const auto check = [&passed, &failed](unsigned id, bool ok,
                                        const char *what) {
    if (ok)
      ++passed;
    else
      ++failed;
    std::printf("[%s] check %u: %s\n", ok ? "PASS" : "FAIL", id, what);
  };
  const dummy_lambda_t dum{};

  // ------------------------------------------------------------------
  // Diamond CFG: B0 -> {B1,B2}; B1 -> B3; B2 -> B3; B3 -> {}
  // vars: x = 0, y = 1
  // ------------------------------------------------------------------
  std::vector<std::vector<uintlen_t>> succ_rows{{1, 2}, {3}, {3}, {}};
  auto succs = g::make_basic_forest<VX>(succ_rows);
  std::vector<uintlen_t> s2p(succs.edge_count());
  auto preds = g::make_basic_inv_forest_callbacked<VX>(
      succ_rows, succs.node_count(),
      [&](uintlen_t e, uintlen_t inv_e) noexcept { s2p[e] = inv_e; }, dum, dum,
      dum, dum);
  std::vector<uintlen_t> idoms =
      g::calculate_dominators_from_entry<VX>(uintlen_t(0), succs, preds);
  auto dom_forest = g::make_dominator_forest_given_dominators<VX>(idoms);
  auto df = g::calculate_dominance_frontiers_given_dominators<VX>(idoms, preds);

  check(1, idoms == std::vector<uintlen_t>{0, 0, 0, 0},
        "scaffold: calculate_dominators_from_entry idoms [0,0,0,0]");
  check(2, eq_rows(df, {{}, {3}, {3}, {}}),
        "scaffold: dominance frontiers DF(B1)=DF(B2)={3}");

  // ------------------- phi placement faces (ssa.hpp) ---------------
  std::vector<std::vector<uintlen_t>> write_rows{{0, 2}, {1}};
  auto write_blocks = g::make_basic_forest<VX>(write_rows);
  std::vector<std::vector<uintlen_t>> unpack_rows{{}, {}};
  auto unpack_blocks = g::make_basic_forest<VX>(unpack_rows);

  std::vector<std::vector<uintlen_t>> got_blocks(2);
  uintlen_t ret_pairs = g::for_each_phi_blocks_of_var<VX>(
      df, write_blocks, unpack_blocks,
      [&](uintlen_t var, std::span<uintlen_t> blocks) noexcept {
        got_blocks[var].assign(blocks.begin(), blocks.end());
      });
  check(3,
        ret_pairs == 2 && got_blocks[0] == std::vector<uintlen_t>{3} &&
            got_blocks[1] == std::vector<uintlen_t>{3},
        "for_each_phi_blocks_of_var: phi blocks {3} for x and y, ret 2");

  auto unpack2 =
      g::make_basic_forest<VX>(std::vector<std::vector<uintlen_t>>{{}, {0}});
  std::vector<std::vector<uintlen_t>> got_blocks2(2);
  uintlen_t ret_pairs2 = g::for_each_phi_blocks_of_var<VX>(
      df, write_blocks, unpack2,
      [&](uintlen_t var, std::span<uintlen_t> blocks) noexcept {
        got_blocks2[var].assign(blocks.begin(), blocks.end());
      });
  check(4,
        ret_pairs2 == 3 && got_blocks2[0] == std::vector<uintlen_t>{3} &&
            got_blocks2[1] == std::vector<uintlen_t>({0, 3}),
        "for_each_phi_blocks_of_var with unpack seed: y gets {0,3}");

  std::vector<uintlen_t> pairs5;
  uintlen_t ret_pairs5 = g::for_each_phi_block_of_var<VX>(
      df, write_blocks, unpack_blocks,
      [&](uintlen_t var, uintlen_t block) noexcept {
        pairs5.insert(pairs5.end(), {var, block});
      });
  check(5, ret_pairs5 == 2 && pairs5 == std::vector<uintlen_t>({0, 3, 1, 3}),
        "for_each_phi_block_of_var: per-(var,block) pairs (0,3),(1,3)");

  auto blocks_of_phis =
      g::calculate_blocks_of_phis<VX>(df, write_blocks, unpack_blocks);
  check(6,
        blocks_of_phis.node_count() == 2 &&
            row_of(blocks_of_phis, 0) == std::vector<uintlen_t>{3} &&
            row_of(blocks_of_phis, 1) == std::vector<uintlen_t>{3},
        "calculate_blocks_of_phis: var rows x:[3], y:[3]");

  auto phis_of_block =
      g::calculate_phis_of_block<VX>(df, write_blocks, unpack_blocks);
  check(7,
        phis_of_block.node_count() == 4 && row_of(phis_of_block, 0).empty() &&
            row_of(phis_of_block, 1).empty() &&
            row_of(phis_of_block, 2).empty() &&
            row_of(phis_of_block, 3) == std::vector<uintlen_t>({0, 1}),
        "calculate_phis_of_block: block 3 has phis for vars [0,1]");

  auto blocks_of_phis_c = g::calculate_blocks_of_phis_scc_condensed<VX>(
      df, write_blocks, unpack_blocks);
  check(8,
        blocks_of_phis_c.nodes_index == blocks_of_phis.nodes_index &&
            blocks_of_phis_c.edges == blocks_of_phis.edges,
        "calculate_blocks_of_phis_scc_condensed == plain on acyclic DF");

  auto phis_of_block_c = g::calculate_phis_of_block_scc_condensed<VX>(
      df, write_blocks, unpack_blocks);
  check(9,
        phis_of_block_c.nodes_index == phis_of_block.nodes_index &&
            phis_of_block_c.edges == phis_of_block.edges,
        "calculate_phis_of_block_scc_condensed == plain on acyclic DF");

  { // single-block CFG degenerate
    std::vector<std::vector<uintlen_t>> one{{}};
    auto succs1 = g::make_basic_forest<VX>(one);
    auto preds1 = g::make_basic_inv_forest<VX>(one);
    auto idoms1 =
        g::calculate_dominators_from_entry<VX>(uintlen_t(0), succs1, preds1);
    auto df1 =
        g::calculate_dominance_frontiers_given_dominators<VX>(idoms1, preds1);
    auto wb1 =
        g::make_basic_forest<VX>(std::vector<std::vector<uintlen_t>>{{0}});
    auto ub1 =
        g::make_basic_forest<VX>(std::vector<std::vector<uintlen_t>>{{}});
    auto bop1 = g::calculate_blocks_of_phis<VX>(df1, wb1, ub1);
    uintlen_t cnt1{};
    uintlen_t blocks_seen{};
    g::for_each_phi_blocks_of_var<VX>(
        df1, wb1, ub1, [&](uintlen_t, std::span<uintlen_t> b) noexcept {
          ++cnt1;
          blocks_seen += uintlen_t(b.size());
        });
    check(10,
          bop1.node_count() == 1 && row_of(bop1, 0).empty() && cnt1 == 1 &&
              blocks_seen == 0,
          "single-block CFG: no phi blocks; callback still fires per var "
          "with an empty span, return count 0");
  }

  { // loop CFG: DF self-loop on the header
    std::vector<std::vector<uintlen_t>> lrows{{1}, {2}, {1, 3}, {}};
    auto lsuccs = g::make_basic_forest<VX>(lrows);
    auto lpreds = g::make_basic_inv_forest<VX>(lrows);
    auto lidoms =
        g::calculate_dominators_from_entry<VX>(uintlen_t(0), lsuccs, lpreds);
    auto ldf =
        g::calculate_dominance_frontiers_given_dominators<VX>(lidoms, lpreds);
    auto lwb =
        g::make_basic_forest<VX>(std::vector<std::vector<uintlen_t>>{{1, 2}});
    auto lub =
        g::make_basic_forest<VX>(std::vector<std::vector<uintlen_t>>{{}});
    std::vector<std::vector<uintlen_t>> lgot(1);
    uintlen_t lret = g::for_each_phi_blocks_of_var<VX>(
        ldf, lwb, lub, [&](uintlen_t var, std::span<uintlen_t> b) noexcept {
          lgot[var].assign(b.begin(), b.end());
        });
    check(11, lret == 1 && lgot[0] == std::vector<uintlen_t>{1},
          "loop CFG: phi placed at loop header block 1");
  }

  // ------------- pred/read/write blocks family (ssa.hpp) ------------
  std::vector<std::vector<std::array<uintlen_t, 4>>> events_noop{
      {{0, 0, 0, 1}, {5, 0, 0, 0}}, // B0: write x (s0); noop x (s5)
      {{1, 1, 0, 1}},               // B1: write y (s1)
      {{2, 0, 0, 1}},               // B2: write x (s2)
      {{3, 0, 1, 0}, {4, 1, 1, 0}}, // B3: read x (s3); read y (s4)
  };
  check(
      12,
      eq_rows(g::calculate_read_blocks_of_var<VX>(2, events_noop), {{3}, {3}}),
      "calculate_read_blocks_of_var: x:[3], y:[3]");
  check(13,
        eq_rows(g::calculate_write_blocks_of_var<VX>(2, events_noop),
                std::vector<std::vector<uintlen_t>>{{0, 2}, {1}}),
        "calculate_write_blocks_of_var: x:[0,2], y:[1]");
  check(14,
        eq_rows(g::calculate_read_and_write_blocks_of_var<VX>(2, events_noop),
                {{}, {}}),
        "calculate_read_and_write_blocks_of_var: no block both reads+writes");
  check(15,
        eq_rows(g::calculate_read_or_write_blocks_of_var<VX>(2, events_noop),
                std::vector<std::vector<uintlen_t>>{{0, 2, 3}, {1, 3}}),
        "calculate_read_or_write_blocks_of_var: x:[0,2,3], y:[1,3]");
  check(16,
        eq_rows(g::calculate_read_xor_write_blocks_of_var<VX>(2, events_noop),
                std::vector<std::vector<uintlen_t>>{{0, 2, 3}, {1, 3}}),
        "calculate_read_xor_write_blocks_of_var: same sets here");
  check(17,
        eq_rows(g::calculate_noop_blocks_of_var<VX>(2, events_noop),
                std::vector<std::vector<uintlen_t>>{{0}, {}}),
        "calculate_noop_blocks_of_var: x:[0], y:[] (noop event seen)");
  check(18,
        eq_rows(
            g::calculate_pred_blocks_of_var<VX>(
                2, events_noop, [](bool read, bool) noexcept { return read; }),
            {{3}, {3}}),
        "calculate_pred_blocks_of_var custom rw_pred (pure reads)");

  // ------------------------- SSA rename engine -----------------------
  std::vector<std::vector<std::array<uintlen_t, 4>>> events{
      {{0, 0, 0, 1}},               // B0: x := (s0)
      {{1, 1, 0, 1}},               // B1: y := (s1)
      {{2, 0, 0, 1}},               // B2: x := (s2)
      {{3, 0, 1, 0}, {4, 1, 1, 0}}, // B3: read x (s3); read y (s4)
  };
  std::vector<std::vector<uintlen_t>> phi_rows{{}, {}, {}, {0, 1}};
  auto phis = g::make_basic_forest<VX>(phi_rows); // B3: phi0(x), phi1(y)

  std::vector<uintlen_t> c_writes, c_reads, c_phisrc, c_phislot, c_start, c_end,
      c_push, c_pop;
  std::vector<uintlen_t> scratch;
  g::rename_ssa<VX>(
      scratch, /*var_count*/ 2, /*source_count*/ 5, /*write_count*/ 3, idoms,
      dom_forest, succs, preds, s2p, phis, events,
      /*set_phi_source*/
      [&](auto &&, uintlen_t src, uintlen_t phi, uintlen_t blk, uintlen_t reach,
          uintlen_t var) noexcept {
        c_phisrc.insert(c_phisrc.end(), {src, phi, blk, reach, var});
      },
      /*set_phi_slot*/
      [&](auto &&, uintlen_t phi, bi_edge_id_t<VX> edge, uintlen_t slot,
          uintlen_t reach, uintlen_t var) noexcept {
        c_phislot.insert(c_phislot.end(),
                         {phi, edge.from, edge.to, slot, reach, var});
      },
      /*set_read_source*/
      [&](auto &&, uintlen_t src, uintlen_t ev, uintlen_t blk, uintlen_t reach,
          uintlen_t var) noexcept {
        c_reads.insert(c_reads.end(), {src, ev, blk, reach, var});
      },
      /*set_write_source*/
      [&](auto &&, uintlen_t src, uintlen_t ev, uintlen_t blk,
          uintlen_t var) noexcept {
        c_writes.insert(c_writes.end(), {src, ev, blk, var});
      },
      /*observe_node_event_begin_view*/ dum,
      /*observe_node_event_end_view*/ dum, /*observe_edge_view*/ dum,
      /*start_block*/
      [&](auto &&, uintlen_t blk) noexcept { c_start.push_back(blk); },
      /*children_block*/ dum,
      /*end_block*/
      [&](auto &&, uintlen_t blk) noexcept { c_end.push_back(blk); },
      /*push_log*/
      [&](auto &&, uintlen_t var, uintlen_t new_src,
          uintlen_t old_src) noexcept {
        c_push.insert(c_push.end(), {var, new_src, old_src});
      },
      /*pop_log*/
      [&](auto &&, uintlen_t var, uintlen_t new_src,
          uintlen_t old_src) noexcept {
        c_pop.insert(c_pop.end(), {var, new_src, old_src});
      });

  const uintlen_t N = uintlen_t(-1);
  check(19,
        c_writes ==
            std::vector<uintlen_t>({0, 0, 0, 0, 1, 0, 1, 1, 2, 0, 2, 0}),
        "rename_ssa: write events (s0@B0, s1@B1, s2@B2) in dom-DFS order");
  check(20, c_reads == std::vector<uintlen_t>({3, 0, 3, 5, 0, 4, 1, 3, 6, 1}),
        "rename_ssa: reads at B3 reach the phi defs (x->5, y->6)");
  check(21, c_phisrc == std::vector<uintlen_t>({5, 0, 3, 0, 0, 6, 1, 3, N, 1}),
        "rename_ssa: phi defs 5/6 at B3 with reaching defs s0 / -1 (y undef)");
  check(22, c_phislot == std::vector<uintlen_t>({0, 1, 3, 0, 0, 0, 1, 1,
                                                 3, 0, 1, 1, 0, 2, 3, 1,
                                                 2, 0, 1, 2, 3, 1, N, 1}),
        "rename_ssa: phi slots per pred edge (B1-edge reach s0/s1, then "
        "B2-edge reach s2/N)");
  check(23, c_start == std::vector<uintlen_t>({0, 1, 2, 3}),
        "rename_ssa: dom-tree DFS start order [0,1,2,3] (children ascending "
        "by make_dominator_forest_given_dominators)");
  check(24,
        c_end == std::vector<uintlen_t>({1, 2, 3, 0}) && c_push.size() == 15 &&
            c_pop.size() == 15 &&
            (c_push.size() >= 3 && c_push[0] == 0 && c_push[1] == 0 &&
             c_push[2] == N),
        "rename_ssa: end order [1,2,3,0]; 5 push + 5 pop log entries; first "
        "push (x, s0, undef)");

  { // rename_ssa_callbacks with user-provided allocator
    std::vector<uintlen_t> buf;
    bool dealloc_called = false;
    std::vector<uintlen_t> k_writes, k_reads, k_phisrc, k_phislot;
    g::rename_ssa_callbacks<VX>(
        [&](uintlen_t n) noexcept {
          buf.resize(n);
          return buf.begin();
        },
        [&](auto &&, uintlen_t) noexcept {
          dealloc_called = true;
          buf.clear();
        },
        2, 5, 3, idoms, dom_forest, succs, preds, s2p, phis, events,
        /*set_phi_source*/
        [&](auto &&, uintlen_t src, uintlen_t phi, uintlen_t blk,
            uintlen_t reach, uintlen_t var) noexcept {
          k_phisrc.insert(k_phisrc.end(), {src, phi, blk, reach, var});
        },
        /*set_phi_slot*/
        [&](auto &&, uintlen_t phi, bi_edge_id_t<VX> edge, uintlen_t slot,
            uintlen_t reach, uintlen_t var) noexcept {
          k_phislot.insert(k_phislot.end(),
                           {phi, edge.from, edge.to, slot, reach, var});
        },
        /*set_read_source*/
        [&](auto &&, uintlen_t src, uintlen_t ev, uintlen_t blk,
            uintlen_t reach, uintlen_t var) noexcept {
          k_reads.insert(k_reads.end(), {src, ev, blk, reach, var});
        },
        /*set_write_source*/
        [&](auto &&, uintlen_t src, uintlen_t ev, uintlen_t blk,
            uintlen_t var) noexcept {
          k_writes.insert(k_writes.end(), {src, ev, blk, var});
        },
        dum, dum, dum, dum, dum,
        /*end_block*/ dum, dum, dum);
    check(25,
          dealloc_called && buf.empty() && k_writes == c_writes &&
              k_reads == c_reads && k_phisrc == c_phisrc &&
              k_phislot == c_phislot,
          "rename_ssa_callbacks: own allocator, same rename stream, scratch "
          "released");
  }

  { // for_each_maybe_uninitialized_read: y undef on the B0->B2 path
    std::vector<uintlen_t> scratch2;
    std::vector<uintlen_t> entries, operands, reads;
    uintlen_t uninit = g::for_each_maybe_uninitialized_read<VX>(
        scratch2, 2, 5, 3, idoms, dom_forest, succs, preds, s2p, phis, events,
        /*on_uninitialized_read*/
        [&](uintlen_t src, uintlen_t ev, uintlen_t blk,
            uintlen_t var) noexcept {
          reads.insert(reads.end(), {src, ev, blk, var});
        },
        /*on_uninitialized_phi_operand*/
        [&](uintlen_t phi, bi_edge_id_t<VX> edge, uintlen_t slot,
            uintlen_t var) noexcept {
          operands.insert(operands.end(), {phi, edge.from, edge.to, slot, var});
        },
        /*on_uninitialized_phi_entry*/
        [&](uintlen_t phi, uintlen_t blk, uintlen_t var) noexcept {
          entries.insert(entries.end(), {phi, blk, var});
        });
    check(26,
          uninit == 2 && reads.empty() &&
              entries == std::vector<uintlen_t>({1, 3, 1}) &&
              operands == std::vector<uintlen_t>({1, 2, 3, 1, 1}),
          "for_each_maybe_uninitialized_read (vector scratch): phi-entry "
          "(y) + phi-operand on B2 edge, no read reports");
  }

  { // allocator overload of the same face
    std::vector<uintlen_t> buf;
    std::vector<uintlen_t> entries, operands;
    uintlen_t uninit = g::for_each_maybe_uninitialized_read<VX>(
        [&](uintlen_t n) noexcept {
          buf.resize(n);
          return buf.begin();
        },
        [&](auto &&, uintlen_t) noexcept { buf.clear(); }, 2, 5, 3, idoms,
        dom_forest, succs, preds, s2p, phis, events,
        /*on_uninitialized_read*/ dum,
        /*on_uninitialized_phi_operand*/
        [&](uintlen_t phi, bi_edge_id_t<VX> edge, uintlen_t slot,
            uintlen_t var) noexcept {
          operands.insert(operands.end(), {phi, edge.from, edge.to, slot, var});
        },
        /*on_uninitialized_phi_entry*/
        [&](uintlen_t phi, uintlen_t blk, uintlen_t var) noexcept {
          entries.insert(entries.end(), {phi, blk, var});
        });
    check(27,
          uninit == 2 && buf.empty() &&
              entries == std::vector<uintlen_t>({1, 3, 1}) &&
              operands == std::vector<uintlen_t>({1, 2, 3, 1, 1}),
          "for_each_maybe_uninitialized_read (allocator face): same 2 "
          "reports");
  }

  // ---------------------- misc ssa.hpp faces ------------------------
  check(28,
        g::calculate_trivial_phi_picked<VX>(std::vector<uintlen_t>{5, 5, 5}) ==
                5 &&
            g::calculate_trivial_phi_picked<VX>(std::vector<uintlen_t>{5, 7}) ==
                N &&
            g::calculate_trivial_phi_picked<VX>(
                std::vector<uintlen_t>({N, 5})) == 5 &&
            g::calculate_trivial_phi_picked<VX>(std::vector<uintlen_t>{}) == N,
        "calculate_trivial_phi_picked: uniform->pick, mixed->-1, "
        "undef-skipping, empty->-1");

  check(29,
        g::calculate_trivial_phi_picked<VX>(std::vector<uintlen_t>{3, 3, 3},
                                            3) == N &&
            g::calculate_trivial_phi_picked<VX>(
                std::vector<uintlen_t>({2, 2, N})) == 2 &&
            g::calculate_trivial_phi_picked<VX>(
                std::vector<uintlen_t>({8, 8, N}), 8) == N,
        "calculate_trivial_phi_picked: dst-equal args skipped; all-dst->-1");

  {
    std::vector<uintlen_t> head{1, 0};
    auto inst_after = g::make_basic_forest<VX>(
        std::vector<std::vector<uintlen_t>>{{0, 2}, {0}});
    std::vector<uintlen_t> plan =
        g::calculate_reflow_plan<VX>(head, inst_after);
    check(30, plan == std::vector<uintlen_t>({0, 5, 6, 1, 2, 5}),
          "calculate_reflow_plan: block starts [0,5,6], final 6, edge "
          "positions [1,2,5]");
  }

  {
    auto grouped = g::make_edge_class_grouped_forest<VX>(
        succs, [](edge_id_t<VX> e) noexcept -> uintlen_t { return e.to % 2; },
        2);
    check(31,
          eq_rows(grouped.result,
                  std::vector<std::vector<uintlen_t>>{{2, 1}, {3}, {3}, {}}) &&
              grouped.old_edge_to_new == std::vector<uintlen_t>({1, 0, 2, 3}) &&
              grouped.class_start ==
                  std::vector<uintlen_t>({0, 1, 2, 2, 3, 3, 4, 4}),
          "make_edge_class_grouped_forest: rows regrouped by class, "
          "old->new edge map, class starts");
    check(32,
          grouped.class_of_slot(0) == 0 && grouped.class_of_slot(1) == 1 &&
              grouped.class_of_slot(2) == 1 && grouped.class_of_slot(3) == 1 &&
              grouped.slot_in_class(1, 1) == 0 &&
              grouped.slot_in_class(0, 0) == 0 &&
              grouped.slot_in_class(2, 1) == 0,
          "edge_class_grouped_t::class_of_slot / slot_in_class queries");
  }

  {
    auto cr1 = g::make_copy_rename(
        2, std::vector<std::pair<uintlen_t, uintlen_t>>{{0, 1}, {1, 0}});
    auto cr2 = g::make_copy_rename(
        3, std::vector<std::pair<uintlen_t, uintlen_t>>{{0, 1}, {1, 2}});
    check(33,
          cr1 == std::vector<uintlen_t>({1, 1}) &&
              cr2 == std::vector<uintlen_t>({1, 2, 2}),
          "make_copy_rename: swap (a:=b;b:=a) collapses to b; chain "
          "a:=b;b:=c collapses to c");
  }

  {
    auto cr3 = g::make_copy_rename(
        3, std::vector<std::pair<uintlen_t, uintlen_t>>{{1, 5}});
    auto cr4 =
        g::make_copy_rename(4, std::vector<std::pair<uintlen_t, uintlen_t>>{});
    auto cr5 =
        g::make_copy_rename(0, std::vector<std::pair<uintlen_t, uintlen_t>>{});
    auto cr6 = g::make_copy_rename(
        2, std::vector<std::pair<uintlen_t, uintlen_t>>{{7, 0}});
    check(34,
          cr3 == std::vector<uintlen_t>({0, N, 2}) &&
              cr4 == std::vector<uintlen_t>({0, 1, 2, 3}) && cr5.empty() &&
              cr6 == std::vector<uintlen_t>({0, 1}),
          "make_copy_rename: external src -> -1, identity, empty var space, "
          "out-of-range dest ignored");
  }

  {
    auto args_of_def = g::make_basic_forest<VX>(
        std::vector<std::vector<uintlen_t>>{{1, 2}, {}, {3}, {}, {5}, {}});
    auto ld1 =
        g::calculate_live_defs<VX>(args_of_def, std::vector<uintlen_t>{0});
    auto ld2 =
        g::calculate_live_defs<VX>(args_of_def, std::vector<uintlen_t>{4});
    auto ld3 =
        g::calculate_live_defs<VX>(args_of_def, std::vector<uintlen_t>{});
    check(35,
          ld1 == std::vector<uintlen_t>({0, 1, 2, 3}) &&
              ld2 == std::vector<uintlen_t>({4, 5}) && ld3.empty(),
          "calculate_live_defs: closure from live roots {0}->{0,1,2,3}, "
          "{4}->{4,5}, empty->{}");
  }

  // ------------------- ssa_destruct.hpp faces -----------------------
  check(36,
        !g::has_many_valid_indices<VX>(std::vector<uintlen_t>{}) &&
            !g::has_many_valid_indices<VX>(std::vector<uintlen_t>{5}) &&
            !g::has_many_valid_indices<VX>(std::vector<uintlen_t>{5, 5}) &&
            g::has_many_valid_indices<VX>(std::vector<uintlen_t>({5, 6})) &&
            !g::has_many_valid_indices<VX>(std::vector<uintlen_t>({N, 5})) &&
            g::has_many_valid_indices<VX>(std::vector<uintlen_t>({N, 5, 7})) &&
            g::has_many_valid_indices<VX>(std::vector<uintlen_t>({5, N, 6})),
        "has_many_valid_indices: empty/lone/dupe false; distinct true; "
        "-1-tolerant");

  { // resolve_parallel_copies, no cycle
    std::vector<std::pair<uintlen_t, uintlen_t>> pairs{{5, 20}, {6, 21}};
    std::vector<copy_move_t> moves;
    uintlen_t temps = 0;
    uintlen_t emits = g::resolve_parallel_copies<VX>(
        uintlen_t(pairs.size()),
        [&](uintlen_t i) noexcept -> uintlen_t { return pairs[i].first; },
        [&](uintlen_t i) noexcept -> uintlen_t { return pairs[i].second; },
        [&](auto &&) noexcept -> uintlen_t {
          ++temps;
          return 100;
        },
        [&](edge_id_t<VX> arc, uintlen_t) noexcept {
          moves.push_back({arc.from, arc.to});
        },
        [](auto &&) noexcept {});
    auto v = sim_moves(moves);
    check(37,
          emits == 2 && temps == 0 && moves.size() == 2 && v[5] == 20 &&
              v[6] == 21,
          "resolve_parallel_copies: 2 independent copies, 2 emits, no temp");
  }

  { // resolve_parallel_copies, swap cycle + degenerate 0 pairs
    std::vector<std::pair<uintlen_t, uintlen_t>> pairs{{5, 6}, {6, 5}};
    std::vector<copy_move_t> moves;
    uintlen_t temps = 0;
    uintlen_t emits = g::resolve_parallel_copies<VX>(
        uintlen_t(pairs.size()),
        [&](uintlen_t i) noexcept -> uintlen_t { return pairs[i].first; },
        [&](uintlen_t i) noexcept -> uintlen_t { return pairs[i].second; },
        [&](auto &&) noexcept -> uintlen_t {
          ++temps;
          return 100;
        },
        [&](edge_id_t<VX> arc, uintlen_t) noexcept {
          moves.push_back({arc.from, arc.to});
        },
        [](auto &&) noexcept {});
    auto v = sim_moves(moves);
    uintlen_t emits0 = g::resolve_parallel_copies<VX>(
        0, [](uintlen_t) noexcept -> uintlen_t { return 0; },
        [](uintlen_t) noexcept -> uintlen_t { return 0; },
        [](auto &&) noexcept -> uintlen_t { return 100; },
        [](edge_id_t<VX>, uintlen_t) noexcept {}, [](auto &&) noexcept {});
    check(38, emits == 3 && temps == 1 && v[5] == 6 && v[6] == 5 && emits0 == 0,
          "resolve_parallel_copies: swap broken via 1 temp, 3 emits; "
          "0 pairs -> 0");
  }

  { // resolve_parallel_copies, 3-cycle rotation
    std::vector<std::pair<uintlen_t, uintlen_t>> pairs{{5, 6}, {6, 7}, {7, 5}};
    std::vector<copy_move_t> moves;
    uintlen_t temps = 0;
    uintlen_t emits = g::resolve_parallel_copies<VX>(
        uintlen_t(pairs.size()),
        [&](uintlen_t i) noexcept -> uintlen_t { return pairs[i].first; },
        [&](uintlen_t i) noexcept -> uintlen_t { return pairs[i].second; },
        [&](auto &&) noexcept -> uintlen_t {
          ++temps;
          return 100;
        },
        [&](edge_id_t<VX> arc, uintlen_t) noexcept {
          moves.push_back({arc.from, arc.to});
        },
        [](auto &&) noexcept {});
    auto v = sim_moves(moves);
    check(39, emits == 4 && temps == 1 && v[5] == 6 && v[6] == 7 && v[7] == 5,
          "resolve_parallel_copies: 3-cycle rotation via 1 temp, 4 emits");
  }

  { // destroy_ssa on the diamond: phis of B3 lowered per incoming edge
    std::vector<uintlen_t> copies; // dst, src, from, to, phi, var (no seq)
    std::vector<uintlen_t> seqs;
    std::vector<uintlen_t> removed;
    uintlen_t crit = 0, temps = 0;
    std::vector<copy_move_t> moves;
    auto p = g::destroy_ssa<VX>(
        succs, preds, s2p, phis,
        /*phi_operand_source_of*/
        [&](uintlen_t phi, bi_edge_id_t<VX> edge) noexcept -> uintlen_t {
          return edge.from == 1 ? (phi == 0 ? 20 : 21) : (phi == 0 ? 22 : 23);
        },
        /*phi_source_of*/
        [&](uintlen_t phi) noexcept -> uintlen_t { return phi == 0 ? 10 : 11; },
        /*critical_edge_callback*/
        [&](bi_edge_id_t<VX>) noexcept { ++crit; },
        /*copy_callback*/
        [&](uintlen_t dst, uintlen_t src, bi_edge_id_t<VX> edge, uintlen_t phi,
            uintlen_t var, uintlen_t seq) noexcept {
          copies.insert(copies.end(), {dst, src, edge.from, edge.to, phi, var});
          seqs.push_back(seq);
          moves.push_back({src, dst});
        },
        /*temp_callback*/
        [&](bi_edge_id_t<VX>, auto &&, uintlen_t) noexcept -> uintlen_t {
          ++temps;
          return 100;
        },
        /*remove_phi_callback*/
        [&](uintlen_t phi, uintlen_t blk, uintlen_t var) noexcept {
          removed.insert(removed.end(), {phi, blk, var});
        });
    auto sorted = [](std::vector<uintlen_t> v) {
      std::sort(v.begin(), v.end());
      return v;
    };
    auto v = sim_moves(moves);
    std::vector<uintlen_t> want = {10, 20, 1, 3, 0, 0, 11, 21, 1, 3, 1, 1,
                                   10, 22, 2, 3, 0, 0, 11, 23, 2, 3, 1, 1};
    check(40,
          p.first == 4 && p.second == 0 && crit == 0 && temps == 0 &&
              sorted_vec(copies) == sorted_vec(want) &&
              sorted_vec(seqs) == std::vector<uintlen_t>({0, 1, 2, 3}) &&
              removed == std::vector<uintlen_t>({0, 3, 0, 1, 3, 1}) &&
              v[10] == 22 && v[11] == 23,
          "destroy_ssa (diamond): 4 copies / 0 temps, remove_phi x2, no "
          "critical edge, last-writer values win");
  }

  { // destroy_ssa with a critical edge (multi-succ -> multi-pred + phis)
    std::vector<std::vector<uintlen_t>> srows2{{1, 2}, {2}, {}};
    auto succs2 = g::make_basic_forest<VX>(srows2);
    std::vector<uintlen_t> s2p2(succs2.edge_count());
    auto preds2 = g::make_basic_inv_forest_callbacked<VX>(
        srows2, succs2.node_count(),
        [&](uintlen_t e, uintlen_t inv_e) noexcept { s2p2[e] = inv_e; }, dum,
        dum, dum, dum);
    auto phis2 = g::make_basic_forest<VX>(
        std::vector<std::vector<uintlen_t>>{{}, {}, {0}});
    std::vector<uintlen_t> copies;
    std::vector<uintlen_t> removed;
    uintlen_t crit = 0;
    std::vector<uintlen_t> crit_edges;
    auto p = g::destroy_ssa<VX>(
        succs2, preds2, s2p2, phis2,
        /*phi_operand_source_of*/
        [&](uintlen_t, bi_edge_id_t<VX> edge) noexcept -> uintlen_t {
          return edge.from == 0 ? 20 : 21;
        },
        /*phi_source_of*/
        [&](uintlen_t) noexcept -> uintlen_t { return 10; },
        /*critical_edge_callback*/
        [&](bi_edge_id_t<VX> edge) noexcept {
          ++crit;
          crit_edges.insert(crit_edges.end(), {edge.from, edge.to});
        },
        /*copy_callback*/
        [&](uintlen_t dst, uintlen_t src, bi_edge_id_t<VX> edge, uintlen_t phi,
            uintlen_t var, uintlen_t) noexcept {
          copies.insert(copies.end(), {dst, src, edge.from, edge.to, phi, var});
        },
        /*temp_callback*/
        [&](bi_edge_id_t<VX>, auto &&, uintlen_t) noexcept -> uintlen_t {
          return 100;
        },
        /*remove_phi_callback*/
        [&](uintlen_t phi, uintlen_t blk, uintlen_t var) noexcept {
          removed.insert(removed.end(), {phi, blk, var});
        });
    auto sorted = [](std::vector<uintlen_t> v) {
      std::sort(v.begin(), v.end());
      return v;
    };
    std::vector<uintlen_t> want = {10, 20, 0, 2, 0, 0, 10, 21, 1, 2, 0, 0};
    check(41,
          p.first == 2 && p.second == 0 && crit == 1 &&
              crit_edges == std::vector<uintlen_t>({0, 2}) &&
              sorted_vec(copies) == sorted_vec(want) &&
              removed == std::vector<uintlen_t>({0, 2, 0}),
          "destroy_ssa (critical edge): edge 0->2 flagged critical; 2 "
          "copies; remove_phi (0,2,0)");
  }

  { // calculate_edge_splits
    auto succs3 = g::make_basic_forest<VX>(
        std::vector<std::vector<uintlen_t>>{{1, 2}, {2}, {}});
    std::vector<uintlen_t> has_phi{0, 0, 1};
    std::vector<uintlen_t> splits, nosplits;
    uintlen_t new_nodes = g::calculate_edge_splits<VX>(
        succs3, has_phi,
        [&](edge_id_t<VX> e, uintlen_t n) noexcept {
          splits.insert(splits.end(), {e.from, e.to, n});
        },
        [&](edge_id_t<VX> e) noexcept {
          nosplits.insert(nosplits.end(), {e.from, e.to});
        });
    uintlen_t deg = g::calculate_edge_splits<VX>(
        g::make_basic_forest<VX>(std::vector<std::vector<uintlen_t>>{{}}),
        std::vector<uintlen_t>{0}, [](edge_id_t<VX>, uintlen_t) noexcept {},
        [](edge_id_t<VX>) noexcept {});
    check(42,
          new_nodes == 4 && splits == std::vector<uintlen_t>({0, 2, 3}) &&
              sorted_vec(nosplits) == std::vector<uintlen_t>({0, 1, 1, 2}) &&
              deg == 1,
          "calculate_edge_splits: only 0->2 (phi target from multi-succ) "
          "splits into node 3; degenerate 1-node graph -> 1");
  }

  { // calculate_edge_split_graph
    auto succs3 = g::make_basic_forest<VX>(
        std::vector<std::vector<uintlen_t>>{{1, 2}, {2}, {}});
    std::vector<uintlen_t> has_phi{0, 0, 1};
    std::vector<uintlen_t> splits;
    auto g3 = g::calculate_edge_split_graph<VX>(
        succs3, has_phi,
        [&](edge_id_t<VX> e, uintlen_t n, uintlen_t ne) noexcept {
          splits.insert(splits.end(), {e.from, e.to, n, ne});
        },
        [](edge_id_t<VX>) noexcept {});
    check(43,
          g3.node_count() == 4 &&
              eq_rows(
                  g3,
                  std::vector<std::vector<uintlen_t>>{{1, 3}, {2}, {}, {2}}) &&
              splits == std::vector<uintlen_t>({0, 2, 3, 3}),
          "calculate_edge_split_graph: 4 nodes, split node 3 with edge "
          "3->2, split mapping (0->2, node 3, edge 3)");

    auto g4 = g::calculate_edge_split_graph<VX>(
        g::make_basic_forest<VX>(std::vector<std::vector<uintlen_t>>{{1}, {}}),
        std::vector<uintlen_t>{0, 0},
        [](edge_id_t<VX>, uintlen_t, uintlen_t) noexcept {},
        [](edge_id_t<VX>) noexcept {});
    check(44,
          g4.node_count() == 2 &&
              eq_rows(g4, std::vector<std::vector<uintlen_t>>{{1}, {}}),
          "calculate_edge_split_graph degenerate: no phi target -> graph "
          "unchanged");
  }

  std::printf("ux_ssa: %u/%u checks passed, %u failed\n", passed,
              passed + failed, failed);
  return int(failed);
}

} // namespace ux_ssa_ns

using ux_ssa_ns::ux_ssa;

#endif // MJZ_TEST_USERS_UX_usage_ssa_FILE_
