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

template <version_t version_v>
MJZ_CX_FN bool
has_many_valid_indexies(index_range_of_c<version_v> auto &&range) noexcept {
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

template <version_t version_v>
MJZ_CX_FN uintlen_t resolve_parallel_copies(uintlen_t pair_count,
                                            auto &&get_dst, auto &&get_src,
                                            auto &&alloc_temp,
                                            auto &&emit_move) noexcept requires
    requires(uintlen_t pair_index, uintlen_t dst_location,
             uintlen_t src_location, uintlen_t temp_location,
             uintlen_t sequence_index,
             std::ranges::iota_view<uintlen_t, uintlen_t> cycle_locs) {
  { get_dst(+pair_index) }
  noexcept->std::same_as<uintlen_t>;
  { get_src(+pair_index) }
  noexcept->std::same_as<uintlen_t>;
  { alloc_temp(std::move(cycle_locs)) }
  noexcept->std::same_as<uintlen_t>;
  { emit_move(+dst_location, +src_location, +pair_index, +sequence_index) }
  noexcept;
}
{
  graph_from_named_edges_t<version_v> assignment_graph(
      std::views::iota(uintlen_t(), pair_count) |
          std::views::transform([&](uintlen_t i) noexcept {
            return pair_t{get_src(+i), get_dst(+i)};
          }),
      [&](uintlen_t src, uintlen_t dest, uintlen_t) noexcept {
        return src != dest;
      },
      /*edge_maping*/ [](auto &&...) noexcept {},
      /*node_mapping*/ [](auto &&...) noexcept {});
  uintlen_t total_emit_count{};
  treversal_result_t<version_v> data_flow_sccs =
      calculate_strongly_connected_components<version_v>(
          assignment_graph.graph);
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
    for (const auto &[src_var, dest_var, op_index] :
         assignments_source_id[src_id]) {
      emit_move(+dest_var, +src_var, +op_index, total_emit_count++);
    }
  };
  for (auto &&rcycle : data_flow_sccs.range()) {
    auto &&cycle = rcycle | std::views::reverse;
    uintlen_t cycle_count = std::ranges::size(cycle);
    if (cycle_count < 2) {
      for (uintlen_t src_id : cycle)
        assign_all_src_id(src_id);
      continue;
    }
    auto it = std::ranges::begin(cycle);
    auto beg = it++;
    auto end = std::ranges::end(cycle);
    const auto beg_src_id = *beg;
    const uintlen_t temp = alloc_temp(
        cycle | std::views::transform([&](uintlen_t src_id) noexcept {
          return +assignment_graph.get_var_of(src_id);
        }));
    emit_move(+temp, +assignment_graph.get_var_of(beg_src_id), uintlen_t(-1),
              total_emit_count++);
    for (uintlen_t src_id : std::ranges::subrange(it, end))
      assign_all_src_id(src_id);
    for (const auto &[src_var, dest_var, op_index] :
         assignments_source_id[beg_src_id]) {
      emit_move(+dest_var, +temp, +op_index, total_emit_count++);
    }
  }
  return total_emit_count;
}
template <version_t version_v, class Rsu = std::span<const uintlen_t>,
          class Rpr = std::span<const uintlen_t>,
          class Rph = std::span<const uintlen_t>,
          usable_index_range_c<version_v> spbij_t>
MJZ_CX_FN pair_t<uintlen_t, uintlen_t>
destroy_ssa(const basic_forest_t<version_v, Rsu> &succs_of_block,
            const basic_forest_t<version_v, Rpr> &preds_of_block,
            const spbij_t &succ_edge_to_pred_bijective_map,
            const basic_forest_t<version_v, Rph> &phis_of_block,
            uintlen_t source_count, auto &&phi_operand_source_of,
            auto &&location_of_source, auto &&critical_edge_callback,
            auto &&copy_callback, auto &&temp_callback,
            auto &&remove_phi_callback) noexcept requires
    requires(uintlen_t phi_index, uintlen_t source_index,
             uintlen_t location_index, uintlen_t succ_edge, uintlen_t pred_edge,
             uintlen_t from, uintlen_t to, uintlen_t var_index,
             uintlen_t sequence_index,
             std::ranges::iota_view<uintlen_t, uintlen_t> cycle_sources) {
  { phi_operand_source_of(+phi_index, +pred_edge) }
  noexcept->std::same_as<uintlen_t>;
  { location_of_source(+source_index) }
  noexcept->std::same_as<uintlen_t>;
  { critical_edge_callback(+succ_edge, +pred_edge, +from, +to) }
  noexcept;
  {
    copy_callback(+location_index, +location_index, +succ_edge, +pred_edge,
                  +from, +to, +phi_index, +var_index, +sequence_index)
  }
  noexcept;
  { temp_callback(+source_index, +succ_edge, cycle_sources) }
  noexcept;
  { remove_phi_callback(+phi_index, +from, +var_index) }
  noexcept;
}
{
  auto succ_rows = succs_of_block.basic_index_range();
  auto pred_rows = preds_of_block.index_range();
  auto phi_rows = phis_of_block.index_range();
  uintlen_t copy_count{};
  uintlen_t edge_temp_i = source_count * 2 + phis_of_block.edge_count();
  std::vector<uintlen_t> phis{};
  for (uintlen_t from : succs_of_block.node_index_range()) {
    const bool multi_dest =
        has_many_valid_indexies<version_v>(succs_of_block.range()[from]);
    basic_index_range_t<version_v> succ_edges = succ_rows[from];
    for (uintlen_t succ_edge : succ_edges.iota()) {
      const uintlen_t to = succs_of_block.edges[succ_edge];
      const uintlen_t pred_edge = succ_edge_to_pred_bijective_map[succ_edge];
      if (std::ranges::empty(phi_rows[to]))
        continue;
      if (succ_edges.n > 1 && uintlen_t(std::ranges::size(pred_rows[to])) > 1 &&
          multi_dest) {
        critical_edge_callback(+succ_edge, +pred_edge, +from, +to);
      }
      auto &&phi_row = phi_rows[to];
      phis.clear();
      phis.reserve(std::ranges::size(phi_row));
      for (uintlen_t phi : phi_row)
        phis.push_back(phi);
      resolve_parallel_copies<version_v>(
          uintlen_t(phis.size()), /*get_dst*/
          [&](uintlen_t i) noexcept {
            return location_of_source(source_count + phis[i]);
          },
          /*get_src*/
          [&](uintlen_t i) noexcept {
            return location_of_source(
                phi_operand_source_of(phis[i], pred_edge));
          },
          /*alloc_temp*/
          [&](auto &&cycle_range) noexcept {
            const uintlen_t temp_id = edge_temp_i++;
            temp_callback(+temp_id, +succ_edge, cycle_range);
            return temp_id;
          },
          /*emit_move*/
          [&](uintlen_t dst, uintlen_t src, uintlen_t pair_index,
              uintlen_t /*sequence*/) noexcept {
            const uintlen_t phi_i =
                pair_index == uintlen_t(-1) ? uintlen_t(-1) : phis[pair_index];
            copy_callback(dst, src, +succ_edge, +pred_edge, +from, +to, +phi_i,
                          phi_i == uintlen_t(-1) ? uintlen_t(-1)
                                                 : +phis_of_block.edges[phi_i],
                          +copy_count);
            copy_count++;
          });
    }
  }
  for (uintlen_t block : phis_of_block.node_index_range())
    for (uintlen_t phi : phi_rows[block])
      remove_phi_callback(+phi, +block, +phis_of_block.edges[phi]);
  return {copy_count, edge_temp_i};
}

template <version_t version_v, class R = std::span<const uintlen_t>>
MJZ_CX_FN uintlen_t calculate_edge_splits(
    const basic_forest_t<version_v, R> &succs_of_node, const auto &has_phi,
    auto &&edge_split_node_mapping, auto &&edge_node_mapping) noexcept requires
    requires(uintlen_t from, uintlen_t to, uintlen_t edge_i,
             uintlen_t new_node_index) {
  { edge_split_node_mapping(+from, +to, +edge_i, +new_node_index) }
  noexcept->std::same_as<void>;
  { edge_node_mapping(+from, +to, +edge_i) }
  noexcept->std::same_as<void>;
}
{
  const uintlen_t sz = succs_of_node.node_count();
  auto succs_rows_index = succs_of_node.index_range();
  auto succs_rows = succs_of_node.range();
  uintlen_t new_node_index = sz;
  for (uintlen_t from : succs_of_node.node_index_range()) {
    const bool needs_split_from =
        has_many_valid_indexies<version_v>(succs_rows[from]);
    for (uintlen_t edge_i : succs_rows_index[from]) {
      uintlen_t to = succs_of_node.edges[edge_i];
      if (!needs_split_from || sz <= to || !has_phi[to]) {
        edge_node_mapping(+from, +to, +edge_i);
        continue;
      }
      edge_split_node_mapping(+from, +to, +edge_i, new_node_index++);
    }
  }
  return new_node_index;
}
template <version_t version_v, class R = std::span<const uintlen_t>>
MJZ_CX_FN treversal_result_t<version_v>
calculate_edge_split_graph(const basic_forest_t<version_v, R> &succs_of_node,
                           const auto &has_phi, auto &&edge_split_node_mapping,
                           auto &&edge_node_mapping) noexcept requires
    requires(uintlen_t from, uintlen_t to, uintlen_t edge_i,
             uintlen_t new_node_index, uintlen_t new_edge_index) {
  {
    edge_split_node_mapping(+from, +to, +edge_i, +new_node_index,
                            +new_edge_index)
  }
  noexcept->std::same_as<void>;
  { edge_node_mapping(+from, +to, +edge_i) }
  noexcept->std::same_as<void>;
}
{
  treversal_result_t<version_v> ret =
      make_basic_forest<version_v>(succs_of_node.range());
  uintlen_t node_count_ret = calculate_edge_splits<version_v>(
      succs_of_node, has_phi,
      [&](uintlen_t from, uintlen_t to, uintlen_t edge_i,
          uintlen_t new_node_index) noexcept {
        asserts(new_node_index == ret.node_count() && ret.edges[edge_i] == to);
        uintlen_t new_edge_index = ret.edge_count();
        ret.nodes_index.push_back(new_edge_index);
        ret.edges[edge_i] = new_node_index;
        ret.edges.push_back(to);
        edge_split_node_mapping(+from, +to, +edge_i, +new_node_index,
                                +new_edge_index);
      },
      edge_node_mapping);
  asserts(node_count_ret == ret.node_count());
  return ret;
}
};     // namespace mjz::graph_ns
#endif // MJZ_SRC_GRAPH_ssa_destruct_FILE_
