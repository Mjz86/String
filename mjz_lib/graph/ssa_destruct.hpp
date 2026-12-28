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

#ifndef MJZ_SRC_GRAPH_ssa_destruct_FILE_
#define MJZ_SRC_GRAPH_ssa_destruct_FILE_
#include "scc.hpp"
#include "ssa.hpp"

MJZ_EXPORT
//
namespace mjz::graph_ns {

template <version_t version_v = version_t{}>
MJZ_CX_FN bool
    has_many_valid_indices(index_range_of_c<version_v> auto &&range) noexcept {
  uintlen_t prev = uintlen_t(-1);
  for (uintlen_t i : range) {
    if (i == uintlen_t(-1))
      continue;
    uintlen_t j = std::exchange(prev, i);
    if (j == uintlen_t(-1))
      continue;
    if (i == j)
      continue;
    return true;
  }
  return false;
}
// todo : add templess (temp claaps into already exsisting value) cycle
// optimization calculate_strongly_connected_components_with_order_iota instead
// of calculate_strongly_connected_components
template <version_t version_v = version_t{}>
MJZ_CX_FN uintlen_t resolve_parallel_copies(uintlen_t pair_count,
                                            auto &&get_dst, auto &&get_src,
                                            auto &&alloc_temp, auto &&emit_move,
                                            auto &&view_temp_less) noexcept
  requires requires(
      edge_id_t<version_v> arc, uintlen_t pair_index, uintlen_t sequence_index,
      MJZ_IGNORE_CODE(generic_index_range_placeholder_t<version_v>)
          MJZ_VIEW_AS_CODE(auto &&) cycle_locations) {
    { get_dst(+pair_index) } noexcept -> std::same_as<uintlen_t>;
    { get_src(+pair_index) } noexcept -> std::same_as<uintlen_t>;
    {
      alloc_temp(std::move(cycle_locations))
    } noexcept -> std::same_as<uintlen_t>;
    {
      view_temp_less(std::move(cycle_locations))
    } noexcept -> std::same_as<void>;
    { emit_move(+arc, +sequence_index) } noexcept;
  }
{
  graph_from_sparse_id_edges_t<version_v> assignment_graph(
      std::views::iota(uintlen_t(), pair_count) |
          std::views::transform([&](uintlen_t i) noexcept {
            return edge_id_t<version_v>{+i, get_src(+i), get_dst(+i)};
          }),
      [](edge_id_t<version_v> edge_id) noexcept {
        return edge_id.from != edge_id.to;
      },
      /*edge_maping*/ dummy_lambda_t{},
      /*node_mapping*/ dummy_lambda_t{});
  uintlen_t total_emit_count{};

  uintlen_t graph_sz = assignment_graph.graph.node_count();
  std::vector<uintlen_t> data_flow_sccs_buffer{};
  uintlen_t scc_count =
      calculate_strongly_connected_components_with_order_get_scc_count(
          data_flow_sccs_buffer, assignment_graph.graph,
          assignment_graph.graph.node_index_range());
  data_flow_sccs_buffer.resize(data_flow_sccs_buffer.size() + graph_sz,
                               uintlen_t(-1));
  basic_forest_t<version_v, std::span<const uintlen_t>> data_flow_sccs{};
  data_flow_sccs.nodes_index =
      std::span(data_flow_sccs_buffer).subspan(0, scc_count);
  data_flow_sccs.edges =
      std::span(data_flow_sccs_buffer).subspan(scc_count, graph_sz);
  std::span<uintlen_t> cycle_index =
      std::span(data_flow_sccs_buffer).subspan(scc_count + graph_sz, graph_sz);

  for (uintlen_t i : assignment_graph.graph.node_index_range())
    cycle_index[data_flow_sccs.edges[i]] = i;

  auto assignments_source_id =
      assignment_graph.graph.basic_index_range() |
      std::views::transform(
          [&](basic_index_range_t<version_v> edge_i_range) noexcept {
            return edge_i_range.iota() |
                   std::views::transform([&](uintlen_t edge_i) noexcept {
                     return assignment_graph.sorted_src_dest_pairs[edge_i];
                   });
          });
  if constexpr (MJZ_IN_DEBUG_MODE) {
    // note: doesnt check self assigned  a=a; a=b; but its a contract violation
    // anyway, just no assert :/
    auto inv_graph = assignment_graph.graph.make_inv();
    asserts(uintlen_t(std::ranges::distance(
                inv_graph.batchy_range(2, uintlen_t(-1)))) == 0 &&
            " assignments to an SSA var must not exceed 1");
  }
  auto assign_all_src_id = [&](uintlen_t src_id) noexcept {
    for (const auto &[op_index, src_var, dest_var] :
         assignments_source_id[src_id]) {
      emit_move(edge_id_t<version_v>{op_index, src_var, dest_var},
                total_emit_count++);
    }
  };
  uintlen_t cycles_counter{};
  for (auto &&rcycle : data_flow_sccs.range()) {
    uintlen_t cur_cycle_index = cycles_counter++;
    auto &&unrotated_cycle = rcycle | std::views::reverse;
    uintlen_t cycle_count = std::ranges::size(rcycle);
    if (cycle_count < 2) {
      for (uintlen_t src_id : rcycle)
        assign_all_src_id(src_id);
      continue;
    }
    uintlen_t temp_edge = uintlen_t(-1);
    uintlen_t temp_source_index{};
    for (uintlen_t may_have_way_out : unrotated_cycle) {
      basic_index_range_t<version_v> edge_canidate_indexies =
          assignment_graph.graph.get_node_basic_index_range(may_have_way_out);
      for (uintlen_t way_out_canidate : edge_canidate_indexies.iota()) {
        uintlen_t dest_var_ =
            assignment_graph.graph.get_edge_to(way_out_canidate);
        if (cur_cycle_index == cycle_index[dest_var_])
          continue;
        temp_edge = way_out_canidate;
        break;
      }
      if (temp_edge != uintlen_t(-1))
        break;
      temp_source_index++;
    }
    if (temp_edge == uintlen_t(-1))
      temp_source_index = 0;
    auto cycle =
        make_rotate_index_view<version_v>(temp_source_index, cycle_count) |
        std::views::transform([&](uintlen_t i)noexcept->uintlen_t{
          return  *(std::ranges::begin(unrotated_cycle)+intlen_t(i));
        });

    auto it = std::ranges::begin(cycle);
    auto beg = it++;
    auto end = std::ranges::end(cycle);
    const auto beg_src_id = *beg;
    auto var_of_id = std::views::transform([&](uintlen_t src_id) noexcept {
      return +assignment_graph.get_var_of(src_id);
    });
    uintlen_t temp = uintlen_t(-1);
    if (temp_edge == uintlen_t(-1)) {
      temp= alloc_temp(cycle | var_of_id);
    } else {
      view_temp_less(cycle | var_of_id);
    }

    const uintlen_t head_var = assignment_graph.get_var_of(beg_src_id);
    if (temp_edge != uintlen_t(-1)) {
      const auto &[op_index, src_var, dest_var] =
          assignment_graph.sorted_src_dest_pairs[temp_edge];
      emit_move(edge_id_t<version_v>{op_index, src_var, dest_var},
                total_emit_count++);
                temp=dest_var;
    } else {
      emit_move(edge_id_t<version_v>{uintlen_t(-1), head_var, temp},
                total_emit_count++);
    }
    for (uintlen_t src_id : std::ranges::subrange(it, end))
      assign_all_src_id(src_id);

    for (const auto &[op_index, src_var, dest_var] :
         assignments_source_id[beg_src_id]) {
      if (temp_edge != uintlen_t(-1) && temp == dest_var)
        continue;
      emit_move(edge_id_t<version_v>{op_index, temp, dest_var},
                total_emit_count++);
    }
  }
  return total_emit_count;
}
template <version_t version_v = version_t{},
          class Rsu = std::span<const uintlen_t>,
          class Rpr = std::span<const uintlen_t>,
          class Rph = std::span<const uintlen_t>,
          usable_index_range_c<version_v> spbij_t>
MJZ_CX_FN void
    destroy_ssa_generic(const basic_forest_t<version_v, Rsu> &succs_of_block,
                        const basic_forest_t<version_v, Rpr> &preds_of_block,
                        const spbij_t &succ_edge_to_pred_bijective_map,
                        const basic_forest_t<version_v, Rph> &phis_of_block,
                        auto &&edge_callback,
                        auto &&remove_phi_callback) noexcept
  requires requires(bi_edge_id_t<version_v> edge, bool is_critical,
                    bool is_phi_less, uintlen_t phi_index,
                    uintlen_t block_index, uintlen_t var_index) {
    {
      edge_callback(+edge, bool(is_critical), bool(is_phi_less), phis_of_block)
    } noexcept;
    { remove_phi_callback(+phi_index, +block_index, +var_index) } noexcept;
  }
{
  auto pred_rows = preds_of_block.index_range();
  auto phi_rows = phis_of_block.index_range();
  for (auto succ_eid : succs_of_block.edge_range()) {
    bool multi_succ = 1 < uintlen_t(std::ranges::size(succ_eid));
    for (edge_id_t<version_v> succ_edge : succ_eid) {
      bool is_phi_less = bool(std::ranges::empty(phi_rows[succ_edge.to]));
      bool is_critical =
          !is_phi_less && multi_succ &&
          1 < uintlen_t(std::ranges::size(pred_rows[succ_edge.to])) &&
          has_many_valid_indices<version_v>(
              succs_of_block.get_row_of(succ_edge.from));
      edge_callback(+succ_edge.with_pred(
                        succ_edge_to_pred_bijective_map[succ_edge.index]),
                    bool(is_critical), bool(is_phi_less), phis_of_block);
    }
  }
  for (uintlen_t block : phis_of_block.node_index_range())
    for (uintlen_t phi : phi_rows[block])
      remove_phi_callback(+phi, +block, +phis_of_block.get_edge_to(phi));
}

template <version_t version_v = version_t{},
          class Rsu = std::span<const uintlen_t>,
          class Rpr = std::span<const uintlen_t>,
          class Rph = std::span<const uintlen_t>,
          usable_index_range_c<version_v> spbij_t>
MJZ_CX_FN pair_t<uintlen_t, uintlen_t>
    destroy_ssa(const basic_forest_t<version_v, Rsu> &succs_of_block_arg,
                const basic_forest_t<version_v, Rpr> &preds_of_block_arg,
                const spbij_t &succ_edge_to_pred_bijective_map_arg,
                const basic_forest_t<version_v, Rph> &phis_of_block_arg,
                auto &&phi_operand_source_of, auto &&phi_source_of,
                auto &&critical_edge_callback, auto &&copy_callback,
                auto &&temp_callback, auto &&remove_phi_callback) noexcept
  requires requires(
      uintlen_t phi_index, uintlen_t destination_index, uintlen_t source_index,
      bi_edge_id_t<version_v> edge, uintlen_t block_index, uintlen_t var_index,
      uintlen_t sequence_index,
      MJZ_IGNORE_CODE(generic_index_range_placeholder_t<version_v>)
          MJZ_VIEW_AS_CODE(auto &&) cycle_sources) {
    {
      phi_operand_source_of(+phi_index, edge)
    } noexcept -> std::same_as<uintlen_t>;
    { phi_source_of(+phi_index) } noexcept -> std::same_as<uintlen_t>;
    { critical_edge_callback(edge) } noexcept;
    {
      copy_callback(+destination_index, +source_index, edge, +phi_index,
                    +var_index, +sequence_index)
    } noexcept;
    {
      temp_callback(edge, cycle_sources, +sequence_index)
    } -> std::same_as<uintlen_t>;
    { remove_phi_callback(+phi_index, +block_index, +var_index) } noexcept;
  }
{
  uintlen_t copy_count{};
  uintlen_t temp_count{};
  destroy_ssa_generic<version_v>(
      succs_of_block_arg, preds_of_block_arg,
      succ_edge_to_pred_bijective_map_arg, phis_of_block_arg,
      [&](bi_edge_id_t<version_v> edge, bool is_critical, bool is_phi_less,
          const basic_forest_t<version_v, Rph> &phis_of_block) noexcept {
        if (is_phi_less)
          return;
        if (is_critical)
          critical_edge_callback(+edge);
        auto phi_rows = phis_of_block.index_range();
        auto &&phi_row = phi_rows[edge.to];
        resolve_parallel_copies<version_v>(
            uintlen_t(std::ranges::size(phi_row)), /*get_dst*/
            [&](uintlen_t i) noexcept { return phi_source_of(phi_row[i]); },
            /*get_src*/
            [&](uintlen_t i) noexcept {
              return phi_operand_source_of(phi_row[i], edge);
            },
            /*alloc_temp*/
            [&](auto &&cycle_range) noexcept {
              return temp_callback(edge, cycle_range, temp_count++);
            },
            /*emit_move*/
            [&](edge_id_t<version_v> arc, uintlen_t /*sequence*/) noexcept {
              uintlen_t phi_i = arc.index == uintlen_t(-1)
                                    ? uintlen_t(-1)
                                    : uintlen_t(phi_row[arc.index]);
              uintlen_t phi_slot = phi_i == uintlen_t(-1)
                                       ? uintlen_t(-1)
                                       : phis_of_block.get_edge_to(phi_i);
              copy_callback(+arc.to, +arc.from, edge, +phi_i, +phi_slot,
                            copy_count++);
            },
            [&](auto &&cycle_range) noexcept {
              temp_callback(edge, cycle_range, uintlen_t(-1));
            });
      },
      remove_phi_callback);
  return {copy_count, temp_count};
}

template <version_t version_v = version_t{},
          class R = std::span<const uintlen_t>>
MJZ_CX_FN uintlen_t calculate_edge_splits(
    const basic_forest_t<version_v, R> &succs_of_node, const auto &has_phi,
    auto &&edge_split_node_mapping, auto &&edge_node_mapping) noexcept
  requires requires(edge_id_t<version_v> edge_id, uintlen_t new_node_index) {
    {
      edge_split_node_mapping(+edge_id, +new_node_index)
    } noexcept -> std::same_as<void>;
    { edge_node_mapping(+edge_id) } noexcept -> std::same_as<void>;
  }
{
  auto eids = succs_of_node.edge_range();
  auto succs_rows = succs_of_node.range();
  uintlen_t new_node_index = succs_of_node.node_count();
  for (uintlen_t from : succs_of_node.node_index_range()) {
    const bool needs_split_from =
        has_many_valid_indices<version_v>(succs_rows[from]);
    for (auto edge_id : eids[from]) {
      if (!needs_split_from || succs_of_node.node_count() <= edge_id.to ||
          !has_phi[edge_id.to]) {
        edge_node_mapping(+edge_id);
        continue;
      }
      edge_split_node_mapping(+edge_id, +new_node_index++);
    }
  }
  return new_node_index;
}
template <version_t version_v = version_t{},
          class R = std::span<const uintlen_t>>
MJZ_CX_FN traversal_result_t<version_v> calculate_edge_split_graph(
    const basic_forest_t<version_v, R> &succs_of_node, const auto &has_phi,
    auto &&edge_split_node_mapping, auto &&edge_node_mapping) noexcept
  requires requires(edge_id_t<version_v> edge_id, uintlen_t new_node_index,
                    uintlen_t new_edge_index) {
    {
      edge_split_node_mapping(+edge_id, +new_node_index, +new_edge_index)
    } noexcept -> std::same_as<void>;
    { edge_node_mapping(+edge_id) } noexcept -> std::same_as<void>;
  }
{
  traversal_result_t<version_v> ret =
      make_basic_forest<version_v>(succs_of_node.range());
  uintlen_t node_count_ret = calculate_edge_splits<version_v>(
      succs_of_node, has_phi,
      [&](edge_id_t<version_v> edge_id, uintlen_t new_node_index) noexcept {
        asserts(new_node_index == ret.node_count() &&
                ret.edges[edge_id.index] == edge_id.to);
        uintlen_t new_edge_index = ret.edge_count();
        ret.nodes_index.push_back(new_edge_index);
        ret.edges[edge_id.index] = new_node_index;
        ret.edges.push_back(edge_id.to);
        edge_split_node_mapping(+edge_id, +new_node_index, +new_edge_index);
      },
      edge_node_mapping);
  asserts(node_count_ret == ret.node_count());
  return ret;
}
}; // namespace mjz::graph_ns
#endif // MJZ_SRC_GRAPH_ssa_destruct_FILE_
