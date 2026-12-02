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

#ifndef MJZ_SRC_GRAPH_ssa_FILE_
#define MJZ_SRC_GRAPH_ssa_FILE_
#include "csr.hpp"
#include "idf.hpp"

MJZ_EXPORT
//
namespace mjz::graph_ns {

template <version_t version_v, class Rdf = std::span<const uintlen_t>,
          class Rvdf = std::span<const uintlen_t>>
MJZ_CX_FN treversal_result_t<version_v> calculate_blocks_of_phis(
    const basic_forest_t<version_v, Rdf> &dominance_frontiers,
    const basic_forest_t<version_v, Rvdf> &write_blocks_of_var) noexcept {
  uintlen_t total_node_count = std::ranges::size(dominance_frontiers.range());
  treversal_result_t<version_v> inv_ret{};
  std::vector<uintlen_t> idf{};
  inv_ret.nodes_index.reserve(std::ranges::size(write_blocks_of_var.range()));
  inv_ret.edges.reserve(total_node_count + dominance_frontiers.edges.size());
  idf.reserve(total_node_count);
  for (const auto &write_row : write_blocks_of_var.range()) {
    inv_ret.nodes_index.push_back(inv_ret.edges.size());
    idf.clear();
    calculate_iterated_dominance_frontiers_given_dominance_frontiers<version_v>(
        idf, dominance_frontiers, write_row);
    inv_ret.edges.insert(inv_ret.edges.end(), idf.begin(), idf.end());
  }
  return inv_ret;
}

template <version_t version_v, class Rdf = std::span<const uintlen_t>,
          class Rvdf = std::span<const uintlen_t>>
MJZ_CX_FN treversal_result_t<version_v> calculate_phis_of_block(
    const basic_forest_t<version_v, Rdf> &dominance_frontiers,
    const basic_forest_t<version_v, Rvdf> &write_blocks_of_var) noexcept {
  return calculate_blocks_of_phis<version_v>(dominance_frontiers,
                                             write_blocks_of_var)
      .make_inv(dominance_frontiers.node_count());
}

template <version_t version_v,
          usable_index_range_c<version_v> idoms_t = std::span<const uintlen_t>,
          class Rdf = std::span<const uintlen_t>,
          class Rsu = std::span<const uintlen_t>,
          class Rpr = std::span<const uintlen_t>,
          class Rph = std::span<const uintlen_t>,
          usable_index_range_c<version_v> spbij_t>
MJZ_CX_FN void rename_ssa(
    std::vector<uintlen_t> &scratch_buffer, uintlen_t var_count,
    uintlen_t source_count, uintlen_t write_count, const idoms_t &idom_of_block,
    const graph_ns::basic_forest_t<version_v, Rdf> &dom_forest,
    const graph_ns::basic_forest_t<version_v, Rsu> &succs_of_block,
    const graph_ns::basic_forest_t<version_v, Rpr> &preds_of_block,
    const spbij_t &succ_edge_to_pred_bijective_map,
    const graph_ns::basic_forest_t<version_v, Rph> &phis_of_block,
    const auto &events_of_block, auto &&set_phi_source, auto &&set_phi_slot,
    auto &&set_read_source, auto &&set_write_source, auto &&start_block,
    auto &&children_block, auto &&end_block) noexcept {
  struct frame_members_t {
    uintlen_t &child_idx;
  };
  struct write_log_t {
    uintlen_t &variable_index;
    uintlen_t &source_index;
  };
  const uintlen_t max_recursion_frame_size =
      std::ranges::size(idom_of_block) *
      (1 + sizeof(frame_members_t) / sizeof(uintlen_t *));
  const uintlen_t max_recursion_defs_size =
      (write_count + phis_of_block.edge_count()) * sizeof(write_log_t) /
      sizeof(uintlen_t *);
  const uintlen_t call_stack_sz =
      max_recursion_frame_size + max_recursion_defs_size + var_count;
  const uintlen_t offset_sz = scratch_buffer.size();
  scratch_buffer.resize(offset_sz + call_stack_sz, uintlen_t());
  word_call_stack_t call_stack{scratch_buffer.data() + offset_sz};
  std::span<uintlen_t> variable_top_compl(scratch_buffer.data() + offset_sz +
                                              call_stack.sized_push(var_count),
                                          var_count);

  auto dominated_childs = dom_forest.range();
  auto phi_index_range = phis_of_block.index_range();

  auto succ_index_range = succs_of_block.index_range();

  auto frame = [&]() noexcept {
    return call_stack.template object<frame_members_t>();
  };

  auto pop_def = [&]() noexcept {
    write_log_t def = call_stack.template pop_object<write_log_t>();
    variable_top_compl[def.variable_index] = ~def.source_index;
  };

  auto var_top = [&](uintlen_t var_index) noexcept {
    return ~variable_top_compl[var_index];
  };
  auto push_def = [&](uintlen_t source_index, uintlen_t var_index) noexcept {
    write_log_t def = call_stack.template push_object<write_log_t>();
    def.variable_index = var_index;
    def.source_index = ~variable_top_compl[var_index];
    variable_top_compl[var_index] = ~source_index;
  };
  auto process_block = [&](uintlen_t block_index) noexcept {
    for (const uintlen_t phi : phi_index_range[block_index]) {
      set_phi_source(source_count + phi, +phi, +block_index,
                     +var_top(phis_of_block.edges[phi]));
      push_def(source_count + phi, phis_of_block.edges[phi]);
    }
    uintlen_t event_idx{};
    for (auto &&[source_index, var_index, reads, writes] :
         events_of_block[block_index]) {
      if (reads) {
        set_read_source(+source_index, +event_idx, +block_index,
                        +var_top(var_index));
      }
      if (writes) {
        set_write_source(+source_index, +event_idx, +block_index, +var_index);
        push_def(source_index, var_index);
      }
      event_idx++;
    }
    for (uintlen_t index_suc_edge : succ_index_range[block_index]) {
      const uintlen_t succ_block_index = succs_of_block.edges[index_suc_edge];
      uintlen_t index_prd_edge =
          succ_edge_to_pred_bijective_map[index_suc_edge];
      const uintlen_t pred_slot =
          index_prd_edge - preds_of_block.nodes_index[succ_block_index];
      for (const uintlen_t phi : phi_index_range[succ_block_index]) {
        set_phi_slot(+phi, +pred_slot, +index_suc_edge, +index_prd_edge,
                     +block_index, +succ_block_index,
                     +var_top(phis_of_block.edges[phi]));
      }
    }
  };
  //

  uintlen_t current_block_index = uintlen_t(-1);
  auto push_block_frame = [&](uintlen_t block_index) noexcept {
    auto f = call_stack.template push_frame_object<frame_members_t>();
    current_block_index = block_index;
    f.child_idx = uintlen_t(-1);
  };

  auto run_block_frame = [&]() noexcept {
    const uintlen_t block_index = current_block_index;
    if (frame().child_idx == uintlen_t(-1)) {
      start_block(+block_index);
      process_block(block_index);
      children_block(+block_index);
      frame().child_idx++;
    }
    if (frame().child_idx != std::ranges::size(dominated_childs[block_index])) {
      return push_block_frame(
          dominated_childs[block_index][frame().child_idx++]);
    }
    while (call_stack.template remain_frame_size<frame_members_t>())
      pop_def();

    end_block(+block_index);
    call_stack.pop_frame();
    current_block_index = idom_of_block[current_block_index];
  };
  for (uintlen_t root_block_index :
       std::views::iota(uintlen_t(), succs_of_block.node_count())) {
    if (idom_of_block[root_block_index] != root_block_index)
      continue;
    push_block_frame(root_block_index);
    while (call_stack.has_frame())
      run_block_frame();
    current_block_index = uintlen_t(-1);
  }

  scratch_buffer.resize(offset_sz);
}

template <version_t version_v,
          usable_index_range_c<version_v> Rhc = std::span<const uintlen_t>,
          class Rac = std::span<const uintlen_t>>
MJZ_CX_FN std::vector<uintlen_t>
calculate_reflow_plan(const Rhc &head_count_of_block,
                      const graph_ns::basic_forest_t<version_v, Rac>
                          &inst_after_count_of_block) noexcept {
  std::vector<uintlen_t> ret{};
  uintlen_t instruction_index{};
  uintlen_t block_index{};
  uintlen_t first_section = inst_after_count_of_block.node_count() + 1;
  ret.resize(first_section + inst_after_count_of_block.edge_count());
  for (auto inst_after_count_idx : inst_after_count_of_block.index_range()) {
    ret[block_index] = instruction_index;
    instruction_index += uintlen_t(head_count_of_block[block_index]);
    for (uintlen_t i : inst_after_count_idx) {
      ret[first_section + i] = instruction_index;
      // uintlen_t(-1) is a deleted instruction
      instruction_index += 1 + inst_after_count_of_block.edges[i];
    }
    block_index++;
  }
  ret[block_index] = instruction_index;
  return ret;
}

};     // namespace mjz::graph_ns
#endif // MJZ_SRC_GRAPH_ssa_FILE_
