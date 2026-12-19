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
#include "bijective.hpp"
#include "csr.hpp"
#include "dom.hpp"
#include "idf.hpp"

MJZ_EXPORT
//
namespace mjz::graph_ns {

template <version_t version_v, class Rdf = std::span<const uintlen_t>,
          class Rvdf = std::span<const uintlen_t>,
          class Rudf = std::span<const uintlen_t>>
MJZ_CX_FN uintlen_t for_each_phi_blocks_of_var(
    const basic_forest_t<version_v, Rdf> &dominance_frontiers,
    const basic_forest_t<version_v, Rvdf> &write_blocks_of_var,
    const basic_forest_t<version_v, Rudf> &unpack_blocks_of_var,
    auto &&phi_blocks_callback) noexcept requires
    requires(uintlen_t var_index, std::span<uintlen_t> block_indices) {
  { phi_blocks_callback(+var_index, std::span<uintlen_t>(block_indices)) }
  noexcept;
}
{
  asserts(asserts.assume_rn, unpack_blocks_of_var.node_count() ==
                                 write_blocks_of_var.node_count());
  std::vector<uintlen_t> idf =
      std::vector<uintlen_t>(dominance_frontiers.node_count());
  uintlen_t total_pair_count{};
  auto write_rows = write_blocks_of_var.range();
  auto unpack_rows = unpack_blocks_of_var.range();
  for (uintlen_t var_index : write_blocks_of_var.node_index_range()) {
    std::span<uintlen_t> block_indices(
        idf.data(),
        calculate_iterated_dominance_frontiers_given_dominance_frontiers<
            version_v>(idf, dominance_frontiers, write_rows[var_index],
                       unpack_rows[var_index]));
    total_pair_count += block_indices.size();
    phi_blocks_callback(+var_index, std::span<uintlen_t>(block_indices));
    std::ranges::fill(block_indices, uintlen_t());
  }
  return total_pair_count;
}

template <version_t version_v, class Rdf = std::span<const uintlen_t>,
          class Rvdf = std::span<const uintlen_t>,
          class Rudf = std::span<const uintlen_t>>
MJZ_CX_FN uintlen_t for_each_phi_block_of_var(
    const basic_forest_t<version_v, Rdf> &dominance_frontiers,
    const basic_forest_t<version_v, Rvdf> &write_blocks_of_var,
    const basic_forest_t<version_v, Rudf> &unpack_blocks_of_var,
    auto &&phi_block_callback) noexcept requires
    requires(uintlen_t var_index, uintlen_t block_index) {
  { phi_block_callback(+var_index, +block_index) }
  noexcept;
}
{
  asserts(asserts.assume_rn, unpack_blocks_of_var.node_count() ==
                                 write_blocks_of_var.node_count());
  std::vector<uintlen_t> buf =
      std::vector<uintlen_t>(dominance_frontiers.node_count());
  uintlen_t total_pair_count{};
  auto write_rows = write_blocks_of_var.range();
  auto unpack_rows = unpack_blocks_of_var.range();
  for (uintlen_t var_index : write_blocks_of_var.node_index_range()) {
    total_pair_count +=
        calculate_iterated_dominance_frontiers_given_dominance_frontiers_callbacked<
            version_v>(buf, dominance_frontiers, write_rows[var_index],
                       unpack_rows[var_index],
                       [&](uintlen_t block_index, uintlen_t) noexcept {
                         phi_block_callback(+var_index, +block_index);
                       });
  }
  return total_pair_count;
}

template <version_t version_v, class Rdf = std::span<const uintlen_t>,
          class Rvdf = std::span<const uintlen_t>,
          class Rudf = std::span<const uintlen_t>>
MJZ_CX_FN traversal_result_t<version_v> calculate_blocks_of_phis(
    const basic_forest_t<version_v, Rdf> &dominance_frontiers,
    const basic_forest_t<version_v, Rvdf> &write_blocks_of_var,
    const basic_forest_t<version_v, Rudf> &unpack_blocks_of_var) noexcept {
  asserts(asserts.assume_rn, unpack_blocks_of_var.node_count() ==
                                 write_blocks_of_var.node_count());
  uintlen_t total_node_count = dominance_frontiers.node_count();
  traversal_result_t<version_v> inv_ret{};
  inv_ret.nodes_index.reserve(write_blocks_of_var.node_count());
  inv_ret.edges.reserve(total_node_count + dominance_frontiers.edges.size());
  std::vector<uintlen_t> buf =
      std::vector<uintlen_t>(dominance_frontiers.node_count());
  auto write_rows = write_blocks_of_var.range();
  auto unpack_rows = unpack_blocks_of_var.range();
  for (uintlen_t var_index : write_blocks_of_var.node_index_range()) {
    inv_ret.nodes_index.push_back(inv_ret.edges.size());
    calculate_iterated_dominance_frontiers_given_dominance_frontiers_callbacked<
        version_v>(buf, dominance_frontiers, write_rows[var_index],
                   unpack_rows[var_index],
                   [&](uintlen_t block_index, uintlen_t) noexcept {
                     inv_ret.edges.push_back(block_index);
                   });
  }
  return inv_ret;
}

template <version_t version_v, class Rdf = std::span<const uintlen_t>,
          class Rvdf = std::span<const uintlen_t>,
          class Rudf = std::span<const uintlen_t>>
MJZ_CX_FN traversal_result_t<version_v> calculate_blocks_of_phis_scc_condensed(
    const basic_forest_t<version_v, Rdf> &dominance_frontiers,
    const basic_forest_t<version_v, Rvdf> &write_blocks_of_var,
    const basic_forest_t<version_v, Rudf> &unpack_blocks_of_var) noexcept {
  asserts(asserts.assume_rn, unpack_blocks_of_var.node_count() ==
                                 write_blocks_of_var.node_count());
  uintlen_t total_node_count = dominance_frontiers.node_count();
  traversal_result_t<version_v> inv_ret{};
  inv_ret.nodes_index.reserve(write_blocks_of_var.node_count());
  inv_ret.edges.reserve(total_node_count + dominance_frontiers.edges.size());
  scc_analysis_t<version_v> dominance_frontiers_sccs =
      calculate_strongly_connected_components_canon_analysis<version_v>(
          dominance_frontiers);
  std::vector<uintlen_t> buf =
      std::vector<uintlen_t>(dominance_frontiers_sccs.dag_of_sccs.node_count());
  auto write_rows = write_blocks_of_var.range();
  auto unpack_rows = unpack_blocks_of_var.range();
  for (uintlen_t var_index : write_blocks_of_var.node_index_range()) {
    inv_ret.nodes_index.push_back(inv_ret.edges.size());
    calculate_iterated_dominance_frontiers_given_dominance_frontiers_callbacked_scc_condensed<
        version_v>(buf, dominance_frontiers_sccs, write_rows[var_index],
                   unpack_rows[var_index],
                   [&](uintlen_t scc, uintlen_t) noexcept {
                     for (uintlen_t block_index :
                          dominance_frontiers_sccs.sccs.range()[scc])
                       inv_ret.edges.push_back(block_index);
                   });
  }
  return inv_ret;
}

template <version_t version_v, class Rdf = std::span<const uintlen_t>,
          class Rvdf = std::span<const uintlen_t>,
          class Rudf = std::span<const uintlen_t>>
MJZ_CX_FN traversal_result_t<version_v> calculate_phis_of_block_scc_condensed(
    const basic_forest_t<version_v, Rdf> &dominance_frontiers,
    const basic_forest_t<version_v, Rvdf> &write_blocks_of_var,
    const basic_forest_t<version_v, Rudf> &unpack_blocks_of_var) noexcept {
  return calculate_blocks_of_phis_scc_condensed<version_v>(
             dominance_frontiers, write_blocks_of_var, unpack_blocks_of_var)
      .make_inv(dominance_frontiers.node_count());
}

template <version_t version_v, class Rdf = std::span<const uintlen_t>,
          class Rvdf = std::span<const uintlen_t>,
          class Rudf = std::span<const uintlen_t>>
MJZ_CX_FN traversal_result_t<version_v> calculate_phis_of_block(
    const basic_forest_t<version_v, Rdf> &dominance_frontiers,
    const basic_forest_t<version_v, Rvdf> &write_blocks_of_var,
    const basic_forest_t<version_v, Rudf> &unpack_blocks_of_var) noexcept {
  return calculate_blocks_of_phis<version_v>(
             dominance_frontiers, write_blocks_of_var, unpack_blocks_of_var)
      .make_inv(dominance_frontiers.node_count());
}

template <version_t version_v = version_t{}>
MJZ_CX_FN traversal_result_t<version_v>
calculate_pred_blocks_of_var(uintlen_t var_count, const auto &events_of_block,
                             auto &&rw_pred) noexcept requires
    requires(bool read, bool write) {
  { rw_pred(read, write) }
  noexcept->std::same_as<bool>;
}
{
  return make_basic_inv_forest<version_v>(
      events_of_block |
          std::views::transform([&]<class T>(T &&events) noexcept {
            return std::forward<T>(events) |
                   std::views::filter([&](const auto &event) noexcept {
                     auto &&[source_index, var_index, reads, writes] = event;
                     return rw_pred(bool(reads), bool(writes));
                   }) |
                   std::views::transform([&](auto &&event) noexcept {
                     auto &&[source_index, var_index, reads, writes] = event;
                     return var_index;
                   });
          }),
      var_count);
}

template <version_t version_v = version_t{}>
MJZ_CX_FN traversal_result_t<version_v>
calculate_read_blocks_of_var(uintlen_t var_count,
                             const auto &events_of_block) noexcept {
  return calculate_pred_blocks_of_var<version_v>(
      var_count, events_of_block,
      [](bool read, bool) noexcept { return read; });
}
template <version_t version_v = version_t{}>
MJZ_CX_FN traversal_result_t<version_v>
calculate_write_blocks_of_var(uintlen_t var_count,
                              const auto &events_of_block) noexcept {
  return calculate_pred_blocks_of_var<version_v>(
      var_count, events_of_block,
      [](bool, bool write) noexcept { return write; });
}

template <version_t version_v = version_t{}>
MJZ_CX_FN traversal_result_t<version_v>
calculate_noop_blocks_of_var(uintlen_t var_count,
                             const auto &events_of_block) noexcept {
  return calculate_pred_blocks_of_var<version_v>(
      var_count, events_of_block,
      [](bool read, bool write) noexcept { return !(read || write); });
}

template <version_t version_v = version_t{}>
MJZ_CX_FN traversal_result_t<version_v>
calculate_read_and_write_blocks_of_var(uintlen_t var_count,
                                       const auto &events_of_block) noexcept {
  return calculate_pred_blocks_of_var<version_v>(
      var_count, events_of_block,
      [](bool read, bool write) noexcept { return read && write; });
}

template <version_t version_v = version_t{}>
MJZ_CX_FN traversal_result_t<version_v>
calculate_read_or_write_blocks_of_var(uintlen_t var_count,
                                      const auto &events_of_block) noexcept {
  return calculate_pred_blocks_of_var<version_v>(
      var_count, events_of_block,
      [](bool read, bool write) noexcept { return read || write; });
}

template <version_t version_v = version_t{}>
MJZ_CX_FN traversal_result_t<version_v>
calculate_read_xor_write_blocks_of_var(uintlen_t var_count,
                                       const auto &events_of_block) noexcept {
  return calculate_pred_blocks_of_var<version_v>(
      var_count, events_of_block,
      [](bool read, bool write) noexcept { return read != write; });
}

template <version_t version_v,
          usable_index_range_c<version_v> idoms_t = std::span<const uintlen_t>,
          class Rdf = std::span<const uintlen_t>,
          class Rsu = std::span<const uintlen_t>,
          class Rpr = std::span<const uintlen_t>,
          class Rph = std::span<const uintlen_t>,
          usable_index_range_c<version_v> spbij_t>
MJZ_CX_FN void rename_ssa_callbacks(
    auto &&allocate_zeroinit_words, auto &&deallocate_words,
    uintlen_t var_count, uintlen_t source_count, uintlen_t write_count,
    const idoms_t &idom_of_block,
    const graph_ns::basic_forest_t<version_v, Rdf> &dom_forest,
    const graph_ns::basic_forest_t<version_v, Rsu> &succs_of_block,
    const graph_ns::basic_forest_t<version_v, Rpr> &preds_of_block,
    const spbij_t &succ_edge_to_pred_bijective_map,
    const graph_ns::basic_forest_t<version_v, Rph> &phis_of_block,
    const auto &events_of_block, auto &&set_phi_source, auto &&set_phi_slot,
    auto &&set_read_source, auto &&set_write_source,
    auto &&observe_node_event_begin_view, auto &&observe_node_event_end_view,
    auto &&observe_edge_view, auto &&start_block, auto &&children_block,
    auto &&end_block, auto &&push_log, auto &&pop_log) noexcept requires
    requires(
        MJZ_IGNORE_CODE(const generic_index_range_placeholder_t<version_v> &)
            MJZ_VIEW_AS_CODE(auto &&) top_view,
        bi_edge_id_t<version_v> succ_edge, uintlen_t source_index,
        uintlen_t phi_index, uintlen_t block_index, uintlen_t event_index,
        uintlen_t reach, uintlen_t var_index, uintlen_t pred_slot,
        uintlen_t new_source_index, uintlen_t old_source_index,
        uintlen_t word_count) {
  { allocate_zeroinit_words(+word_count) }
  noexcept->mutable_index_iter_c;
  { deallocate_words(allocate_zeroinit_words(+word_count), +word_count) }
  noexcept;
  {
    set_phi_source(top_view, +source_index, +phi_index, +block_index, +reach,
                   +var_index)
  }
  noexcept;
  {
    set_phi_slot(top_view, +phi_index, succ_edge, +pred_slot, +reach,
                 +var_index)
  }
  noexcept;
  {
    set_read_source(top_view, +source_index, +event_index, +block_index, +reach,
                    +var_index)
  }
  noexcept;
  {
    set_write_source(top_view, +source_index, +event_index, +block_index,
                     +var_index)
  }
  noexcept;
  { observe_node_event_begin_view(top_view, +block_index) }
  noexcept;
  { observe_node_event_end_view(top_view, +block_index) }
  noexcept;
  { observe_edge_view(top_view, succ_edge, +pred_slot) }
  noexcept;
  { start_block(top_view, +block_index) }
  noexcept;
  { children_block(top_view, +block_index) }
  noexcept;
  { end_block(top_view, +block_index) }
  noexcept;
  { push_log(top_view, +var_index, +new_source_index, +old_source_index) }
  noexcept;
  { pop_log(top_view, +var_index, +new_source_index, +old_source_index) }
  noexcept;
}
{
  struct frame_members_t {
    uintlen_t &child_idx;
  };
  static_assert(sizeof(frame_members_t) == 1 * sizeof(uintlen_t *));
  struct write_log_t {
    uintlen_t &variable_index;
    uintlen_t &source_index;
  };
  static_assert(sizeof(write_log_t) == 2 * sizeof(uintlen_t *));
  const uintlen_t max_recursion_frame_size =
      std::ranges::size(idom_of_block) *
      (1 + sizeof(frame_members_t) / sizeof(uintlen_t *));
  const uintlen_t max_recursion_defs_size =
      (write_count + phis_of_block.edge_count()) * sizeof(write_log_t) /
      sizeof(uintlen_t *);
  const uintlen_t call_stack_sz =
      max_recursion_frame_size + max_recursion_defs_size + var_count;

  using scratch_begin_t = decltype(allocate_zeroinit_words(+call_stack_sz));
  scratch_begin_t scratch_begin = allocate_zeroinit_words(+call_stack_sz);
  MJZ_RAII_RELEASE {
    deallocate_words(std::forward<scratch_begin_t>(scratch_begin),
                     +call_stack_sz);
  };

  auto scratch_begin_transformer =
      std::views::transform([&](uintlen_t i) noexcept -> decltype(auto) {
        return *(scratch_begin + intlen_t(i));
      });
  auto variable_top_compl =
      std::views::iota(uintlen_t(), var_count) | scratch_begin_transformer;
  auto scratch_buffer =
      std::views::iota(var_count, call_stack_sz) | scratch_begin_transformer;
  word_call_stack_t call_stack{std::ranges::begin(scratch_buffer)};
  auto dominated_children = dom_forest.range();
  auto phi_index_range = phis_of_block.index_range();

  auto frame = [&]() noexcept {
    return call_stack.template object<frame_members_t>();
  };

  auto var_top = [&](uintlen_t var_index) noexcept {
    return ~variable_top_compl[var_index];
  };
  const auto var_top_view =
      variable_top_compl |
      std::views::transform(
          [](uintlen_t top_compl) noexcept { return ~top_compl; });
  auto push_def = [&](uintlen_t source_index, uintlen_t var_index) noexcept {
    write_log_t def = call_stack.template push_object<write_log_t>();
    def.variable_index = var_index;
    def.source_index = ~variable_top_compl[var_index];
    push_log(var_top_view, +def.variable_index, +source_index,
             +def.source_index);
    variable_top_compl[var_index] = ~source_index;
  };

  uintlen_t current_block_index = uintlen_t(-1);
  auto push_block_frame = [&](uintlen_t block_index) noexcept {
    auto f = call_stack.template push_frame_object<frame_members_t>();
    current_block_index = block_index;
    f.child_idx = uintlen_t(-1);
  };

  for (uintlen_t root_block_index :
       std::views::iota(uintlen_t(), succs_of_block.node_count())) {
    if (idom_of_block[root_block_index] != root_block_index)
      continue;
    push_block_frame(root_block_index);
    while (true) {
      const uintlen_t block_index = current_block_index;
      if (frame().child_idx != uintlen_t(-1)) {
        auto &&dominated_row_ = dominated_children[block_index];
        if (frame().child_idx != uintlen_t(std::ranges::size(dominated_row_))) {
          push_block_frame(*(std::ranges::begin(dominated_row_) +
                             intlen_t(frame().child_idx++)));
          continue;
        }
        while (call_stack.template remain_frame_size<frame_members_t>()) {
          write_log_t def = call_stack.template pop_object<write_log_t>();
          uintlen_t pop_top = ~std::exchange(
              variable_top_compl[def.variable_index], ~def.source_index);
          pop_log(var_top_view, +def.variable_index, +pop_top,
                  +def.source_index);
        }

        end_block(var_top_view, +block_index);
        call_stack.pop_frame();
        current_block_index = idom_of_block[current_block_index];
        if (call_stack.has_frame())
          continue;
        break;
      }
      start_block(var_top_view, +block_index);

      for (const uintlen_t phi : phi_index_range[block_index]) {
        const uintlen_t phi_var_index = phis_of_block.get_edge_to(phi);
        set_phi_source(var_top_view, source_count + phi, +phi, +block_index,
                       +var_top(phi_var_index), +phi_var_index);
        push_def(source_count + phi, phi_var_index);
      }

      observe_node_event_begin_view(var_top_view, +block_index);
      uintlen_t event_idx{};
      for (auto &&[source_index, var_index, reads, writes] :
           *(std::ranges::begin(events_of_block) + intlen_t(block_index))) {
        if (reads) {
          set_read_source(var_top_view, +source_index, +event_idx, +block_index,
                          +var_top(var_index), var_index);
        }
        if (writes) {
          set_write_source(var_top_view, +source_index, +event_idx,
                           +block_index, +var_index);
          push_def(source_index, var_index);
        }
        event_idx++;
      }
      observe_node_event_end_view(var_top_view, +block_index);
      for (auto succ_eid : succs_of_block.edge_range()[block_index]) {
        const uintlen_t succ_block_index = succ_eid.to;
        uintlen_t index_prd_edge =
            succ_edge_to_pred_bijective_map[succ_eid.index];
        const uintlen_t pred_slot =
            index_prd_edge - preds_of_block.nodes_index[succ_block_index];
        const bi_edge_id_t<version_v> edge = succ_eid.with_pred(index_prd_edge);
        observe_edge_view(var_top_view, edge, +pred_slot);
        for (const uintlen_t phi : phi_index_range[succ_block_index]) {
          const uintlen_t phi_var_index = phis_of_block.get_edge_to(phi);
          set_phi_slot(var_top_view, +phi, edge, +pred_slot,
                       +var_top(phi_var_index), +phi_var_index);
        }
      }

      children_block(var_top_view, +block_index);
      frame().child_idx++;
    }
    current_block_index = uintlen_t(-1);
  }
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
      instruction_index += 1 + inst_after_count_of_block.get_edge_to(i);
    }
    block_index++;
  }
  ret[block_index] = instruction_index;
  return ret;
}

template <
    version_t version_v = version_t{},
    usable_index_range_c<version_v> phi_args_t = std::span<const uintlen_t>>
MJZ_CX_FN uintlen_t calculate_trivial_phi_picked(
    const phi_args_t &phi_args, uintlen_t dst = uintlen_t(-1)) noexcept {
  uintlen_t pick = uintlen_t(-1);
  for (uintlen_t arg : phi_args) {
    if (arg == uintlen_t(-1) || arg == dst)
      continue;
    if (pick == uintlen_t(-1)) {
      pick = arg;
      continue;
    }
    if (pick != arg) {
      return uintlen_t(-1);
    }
  }
  return pick;
}
template <version_t version_v,
          usable_index_range_c<version_v> idoms_t = std::span<const uintlen_t>,
          class Rdf = std::span<const uintlen_t>,
          class Rsu = std::span<const uintlen_t>,
          class Rpr = std::span<const uintlen_t>,
          class Rph = std::span<const uintlen_t>,
          usable_index_range_c<version_v> spbij_t>
MJZ_CX_FN uintlen_t for_each_maybe_uninitialized_read(
    auto &&allocate_zeroinit_words, auto &&deallocate_words,
    uintlen_t var_count, uintlen_t source_count, uintlen_t write_count,
    const idoms_t &idom_of_block,
    const graph_ns::basic_forest_t<version_v, Rdf> &dom_forest,
    const graph_ns::basic_forest_t<version_v, Rsu> &succs_of_block,
    const graph_ns::basic_forest_t<version_v, Rpr> &preds_of_block,
    const spbij_t &succ_edge_to_pred_bijective_map,
    const graph_ns::basic_forest_t<version_v, Rph> &phis_of_block,
    const auto &events_of_block, auto &&on_uninitialized_read,
    auto &&on_uninitialized_phi_operand,
    auto &&on_uninitialized_phi_entry) noexcept requires
    requires(bi_edge_id_t<version_v> edge, uintlen_t source_index,
             uintlen_t event_index, uintlen_t block_index, uintlen_t var_index,
             uintlen_t phi_index, uintlen_t pred_slot, uintlen_t word_count) {
  { allocate_zeroinit_words(+word_count) }
  noexcept->mutable_index_iter_c;
  { deallocate_words(allocate_zeroinit_words(+word_count), +word_count) }
  noexcept;
  {
    on_uninitialized_read(+source_index, +event_index, +block_index, +var_index)
  }
  noexcept;
  { on_uninitialized_phi_operand(+phi_index, edge, +pred_slot, +var_index) }
  noexcept;
  { on_uninitialized_phi_entry(+phi_index, +block_index, +var_index) }
  noexcept;
}
{
  uintlen_t report_count{};
  dummy_lambda_t dummy_callback{};
  rename_ssa_callbacks<version_v>(
      allocate_zeroinit_words, deallocate_words, var_count, source_count,
      write_count, idom_of_block, dom_forest, succs_of_block, preds_of_block,
      succ_edge_to_pred_bijective_map, phis_of_block, events_of_block,
      /*set_phi_source*/
      [&](auto &&, uintlen_t, uintlen_t phi, uintlen_t block, uintlen_t reach,
          uintlen_t phi_var_index) noexcept {
        if (reach != uintlen_t(-1))
          return;
        report_count++;
        on_uninitialized_phi_entry(+phi, +block, +phi_var_index);
      },
      /*set_phi_slot*/
      [&](auto &&, uintlen_t phi, bi_edge_id_t<version_v> edge, uintlen_t slot,
          uintlen_t reach, uintlen_t phi_var_index) noexcept {
        if (reach != uintlen_t(-1))
          return;
        report_count++;
        on_uninitialized_phi_operand(+phi, edge, +slot, +phi_var_index);
      },
      /*set_read_source*/
      [&](auto &&, uintlen_t source_index, uintlen_t event_index,
          uintlen_t block, uintlen_t reach, uintlen_t var_index) noexcept {
        if (reach != uintlen_t(-1))
          return;
        report_count++;
        on_uninitialized_read(+source_index, +event_index, +block, +var_index);
      },
      /*set_write_source*/ dummy_callback,
      /*observe_node_event_begin_view*/ dummy_callback,
      /*observe_node_event_end_view*/ dummy_callback,
      /*observe_edge_view*/ dummy_callback,
      /*start_block*/ dummy_callback,
      /*children_block*/ dummy_callback,
      /*end_block*/ dummy_callback, /*push_log*/
      dummy_callback, /*pop_log*/ dummy_callback);
  return report_count;
}

template <version_t version_v,
          usable_index_range_c<version_v> idoms_t = std::span<const uintlen_t>,
          class Rdf = std::span<const uintlen_t>,
          class Rsu = std::span<const uintlen_t>,
          class Rpr = std::span<const uintlen_t>,
          class Rph = std::span<const uintlen_t>,
          usable_index_range_c<version_v> spbij_t>
MJZ_CX_FN uintlen_t for_each_maybe_uninitialized_read(
    std::vector<uintlen_t> &scratch_buffer, uintlen_t var_count,
    uintlen_t source_count, uintlen_t write_count, const idoms_t &idom_of_block,
    const graph_ns::basic_forest_t<version_v, Rdf> &dom_forest,
    const graph_ns::basic_forest_t<version_v, Rsu> &succs_of_block,
    const graph_ns::basic_forest_t<version_v, Rpr> &preds_of_block,
    const spbij_t &succ_edge_to_pred_bijective_map,
    const graph_ns::basic_forest_t<version_v, Rph> &phis_of_block,
    const auto &events_of_block, auto &&on_uninitialized_read,
    auto &&on_uninitialized_phi_operand,
    auto &&on_uninitialized_phi_entry) noexcept requires
    requires(bi_edge_id_t<version_v> edge, uintlen_t source_index,
             uintlen_t event_index, uintlen_t block_index, uintlen_t var_index,
             uintlen_t phi_index, uintlen_t pred_slot) {
  {
    on_uninitialized_read(+source_index, +event_index, +block_index, +var_index)
  }
  noexcept;
  { on_uninitialized_phi_operand(+phi_index, edge, +pred_slot, +var_index) }
  noexcept;
  { on_uninitialized_phi_entry(+phi_index, +block_index, +var_index) }
  noexcept;
}
{
  return for_each_maybe_uninitialized_read<version_v>(
      [&](uintlen_t sz) noexcept {
        scratch_buffer.resize(sz + scratch_buffer.size());
        return scratch_buffer.begin() + intlen_t(scratch_buffer.size() - sz);
      },
      [&](auto &&, uintlen_t sz) noexcept {
        scratch_buffer.resize(scratch_buffer.size() - sz);
      },
      var_count, source_count, write_count, idom_of_block, dom_forest,
      succs_of_block, preds_of_block, succ_edge_to_pred_bijective_map,
      phis_of_block, events_of_block, on_uninitialized_read,
      on_uninitialized_phi_operand, on_uninitialized_phi_entry);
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
    auto &&set_read_source, auto &&set_write_source,
    auto &&observe_node_event_begin_view, auto &&observe_node_event_end_view,
    auto &&observe_edge_view, auto &&start_block, auto &&children_block,
    auto &&end_block, auto &&push_log, auto &&pop_log) noexcept requires
    requires(MJZ_IGNORE_CODE(generic_index_range_placeholder_t<version_v>)
                 MJZ_VIEW_AS_CODE(auto &&) top_view,
             bi_edge_id_t<version_v> edge, uintlen_t source_index,
             uintlen_t phi_index, uintlen_t block_index, uintlen_t event_index,
             uintlen_t reach, uintlen_t var_index, uintlen_t pred_slot,
             uintlen_t new_source_index, uintlen_t old_source_index) {
  {
    set_phi_source(top_view, +source_index, +phi_index, +block_index, +reach,
                   +var_index)
  }
  noexcept;
  { set_phi_slot(top_view, +phi_index, edge, +pred_slot, +reach, +var_index) }
  noexcept;
  {
    set_read_source(top_view, +source_index, +event_index, +block_index, +reach,
                    +var_index)
  }
  noexcept;
  {
    set_write_source(top_view, +source_index, +event_index, +block_index,
                     +var_index)
  }
  noexcept;
  { observe_node_event_begin_view(top_view, +block_index) }
  noexcept;
  { observe_node_event_end_view(top_view, +block_index) }
  noexcept;
  { observe_edge_view(top_view, edge, +pred_slot) }
  noexcept;
  { start_block(top_view, +block_index) }
  noexcept;
  { children_block(top_view, +block_index) }
  noexcept;
  { end_block(top_view, +block_index) }
  noexcept;
  { push_log(top_view, +var_index, +new_source_index, +old_source_index) }
  noexcept;
  { pop_log(top_view, +var_index, +new_source_index, +old_source_index) }
  noexcept;
}
{
  return rename_ssa_callbacks<version_v>(
      [&](uintlen_t sz) noexcept {
        scratch_buffer.resize(sz + scratch_buffer.size());
        return scratch_buffer.begin() + intlen_t(scratch_buffer.size() - sz);
      },
      [&](auto &&, uintlen_t sz) noexcept {
        scratch_buffer.resize(scratch_buffer.size() - sz);
      },
      var_count, source_count, write_count, idom_of_block, dom_forest,
      succs_of_block, preds_of_block, succ_edge_to_pred_bijective_map,
      phis_of_block, events_of_block, set_phi_source, set_phi_slot,
      set_read_source, set_write_source, observe_node_event_begin_view,
      observe_node_event_end_view, observe_edge_view, start_block,
      children_block, end_block, push_log, pop_log);
}

template <version_t version_v> struct edge_class_grouped_t {
  traversal_result_t<version_v> result{};
  std::vector<uintlen_t> old_edge_to_new{};
  std::vector<uintlen_t> class_start{};
  uintlen_t class_count{};
  MJZ_CX_FN uintlen_t slot_in_class(uintlen_t edge_index, uintlen_t cls,
                                    uintlen_t edge_source) const noexcept {
    asserts(asserts.assume_rn, cls < class_count);
    const uintlen_t start = class_start[edge_source * class_count + cls];
    asserts(asserts.assume_rn, edge_index >= start);
    return edge_index - start;
  }
  MJZ_CX_FN uintlen_t class_of_slot(uintlen_t edge_index,
                                    uintlen_t edge_source) const noexcept {
    asserts(asserts.assume_rn, class_count);
    const uintlen_t base = edge_source * class_count;
    auto view = std::views::iota(uintlen_t(), class_count) |
                std::views::transform([this, base](uintlen_t cls) noexcept {
                  return class_start[base + cls];
                });
    return uintlen_t(std::ranges::upper_bound(view, edge_index) -
                     std::ranges::begin(view)) -
           1;
  }
  MJZ_CX_FN uintlen_t slot_in_class(uintlen_t edge_index,
                                    uintlen_t cls) const noexcept {
    return slot_in_class(edge_index, cls, result.get_edge_from(edge_index));
  }

  MJZ_CX_FN uintlen_t class_of_slot(uintlen_t edge_index) const noexcept {
    return class_of_slot(edge_index, result.get_edge_from(edge_index));
  }
};

template <version_t version_v, class Rpr = std::span<const uintlen_t>>
MJZ_CX_FN edge_class_grouped_t<version_v> make_edge_class_grouped_forest(
    const basic_forest_t<version_v, Rpr> &succ_of_block, auto &&edge_class,
    uintlen_t class_count_) noexcept requires
    requires(edge_id_t<version_v> edge_id) {
  { edge_class(+edge_id) }
  noexcept->std::same_as<uintlen_t>;
}
{
  edge_class_grouped_t<version_v> ret{};
  ret.class_count = class_count_;
  const uintlen_t node_count = succ_of_block.node_count();
  const uintlen_t edge_count = succ_of_block.edge_count();
  ret.class_start = std::vector<uintlen_t>(node_count * class_count_ * 2);
  ret.old_edge_to_new = std::vector<uintlen_t>(edge_count);
  std::span<uintlen_t> next_free_slot =
      std::span(ret.class_start).subspan(node_count * class_count_);
  ret.result.edges = std::vector<uintlen_t>(edge_count, uintlen_t(-1));
  ret.result.nodes_index = std::vector<uintlen_t>(node_count);
  auto eids = succ_of_block.edge_range();
  auto node_range = succ_of_block.node_index_range();
  for (uintlen_t block : node_range) {
    for (auto e : eids[block]) {
      const uintlen_t cls = edge_class(+e);
      asserts(asserts.assume_rn, cls < class_count_);
      ret.class_start[block * class_count_ + cls]++;
    }
  }
  uintlen_t total{};
  for (uintlen_t block : node_range) {
    for (uintlen_t cls : std::views::iota(uintlen_t(), class_count_)) {
      uintlen_t i = block * class_count_ + cls;
      total += std::exchange(ret.class_start[i], total);
      next_free_slot[i] = ret.class_start[i];
    }
  }
  for (uintlen_t block : node_range) {
    ret.result.nodes_index[block] = ret.class_start[block * class_count_];
    for (auto e : eids[block]) {
      const uintlen_t cls = edge_class(+e);
      const uintlen_t slot = next_free_slot[block * class_count_ + cls]++;
      ret.result.edges[slot] = e.to;
      ret.old_edge_to_new[e.index] = slot;
    }
  }
  ret.class_start.resize(next_free_slot.size());
  return ret;
}

template <version_t version_v = version_t{}>
MJZ_CX_FN std::vector<uintlen_t>
make_copy_rename(uintlen_t var_count,
                 const auto &ordered_dest_src_pair_range) noexcept {
  std::vector<uintlen_t> def_of_ssa = make_index_vector_range(var_count);
  auto dsu_root_of_ssa_def =
      [&](const uintlen_t dest_var) noexcept -> uintlen_t {
    auto is_unreducibles_def_ssa = [&](uintlen_t var) noexcept {
      return var == uintlen_t(-1) || def_of_ssa[var] == uintlen_t(-1) ||
             def_of_ssa[var] == var;
    };

    uintlen_t cur_var = dest_var;
    uintlen_t budget = def_of_ssa.size() + 1;
    while (!is_unreducibles_def_ssa(cur_var)) {
      cur_var = def_of_ssa[cur_var];
      // def cycle  src->(a->b->a)
      if (dest_var == cur_var || !budget)
        MJZ_IS_UNLIKELY { return dest_var; }
      budget--;
    }
    uintlen_t root_var = std::exchange(cur_var, +dest_var);
    while (cur_var != root_var) {
      cur_var = std::exchange(def_of_ssa[cur_var], root_var);
    }
    return root_var;
  };
  std::vector<uintlen_t> ssa_top_of_var = def_of_ssa;
  for (auto &&[dest, src] : ordered_dest_src_pair_range) {
    if (var_count <= dest)
      continue;
    uintlen_t def = src < var_count ? ssa_top_of_var[src] : uintlen_t(-1);
    ssa_top_of_var[dest] = def_of_ssa.size();
    def_of_ssa.push_back(def);
  }
  for (uintlen_t &top : ssa_top_of_var) {
    top = dsu_root_of_ssa_def(top);
    if (var_count <= top)
      top = uintlen_t(-1);
  }
  return ssa_top_of_var;
}

template <
    version_t version_v, class R = std::span<const uintlen_t>,
    usable_index_range_c<version_v> root_sites_t = std::span<const uintlen_t>>
MJZ_CX_FN std::vector<uintlen_t>
calculate_live_defs(const graph_ns::basic_forest_t<version_v, R> &args_of_def,
                    const root_sites_t &root_defs) noexcept {
  return calculate_iterated_dominance_frontiers_given_dominance_frontiers<
      version_v>(args_of_def, std::span<const uintlen_t>{}, root_defs);
}
}; // namespace mjz::graph_ns

#endif // MJZ_SRC_GRAPH_ssa_FILE_
