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
#ifndef MJZ_SRC_GRAPH_search_breadth_first_FILE_
#define MJZ_SRC_GRAPH_search_breadth_first_FILE_
#include "base.hpp"
#include "csr.hpp"
MJZ_EXPORT
//
namespace mjz::graph_ns {
template <version_t version_v = version_t{},
          mutable_index_range_c<version_v> zero_init_level_t,
          mutable_index_range_c<version_v> uninit_bfs_order_t,
          mutable_index_range_c<version_v> uninit_bfs_parent_t,
          class R = std::span<const uintlen_t>,
          index_range_of_c<version_v> RIR_t>
MJZ_CX_FN pair_t<uintlen_t, uintlen_t>
    calculate_breadth_first_levels_and_parent(
        zero_init_level_t &&zero_init_level,
        uninit_bfs_order_t &&uninit_bfs_order,
        uninit_bfs_parent_t &&uninit_bfs_parent,
        const basic_forest_t<version_v, R> &edge_of_node_, RIR_t &&visit_order,
        auto &&entry_callback, auto &&tree_edge_callback,
        auto &&visited_edge_callback) noexcept
  requires requires(uintlen_t parent, uintlen_t entry_level, uintlen_t node,
                    edge_id_t<version_v> edge_id) {
    { (void)entry_callback(+parent, +node, +entry_level) } noexcept;
    { (void)tree_edge_callback(+edge_id) } noexcept;
    { (void)visited_edge_callback(+edge_id) } noexcept;
  }
{

  auto eids = edge_of_node_.edge_range();
  uintlen_t head{};
  uintlen_t tail{};
  uintlen_t max_level{};
  for (uintlen_t graph_node : visit_order) {
    if (zero_init_level[graph_node])
      continue;
    uninit_bfs_parent[graph_node] = uintlen_t(-1);
    zero_init_level[graph_node] = 1;
    max_level = std::max(max_level, uintlen_t(1));
    uninit_bfs_order[head++] = graph_node;

    while (head != tail) {
      graph_node = uninit_bfs_order[tail++];
      uintlen_t level = zero_init_level[graph_node];
      (void)entry_callback(+uninit_bfs_parent[graph_node], +graph_node, +level);
      for (auto edge_id : eids[graph_node]) {
        const uintlen_t adj = edge_id.to;
        if (zero_init_level[adj]) {
          (void)visited_edge_callback(+edge_id);
          continue;
        }
        uninit_bfs_parent[adj] = graph_node;
        zero_init_level[adj] = level + 1;
        uninit_bfs_order[head++] = adj;
        max_level = std::max(max_level, level + 1);

        (void)tree_edge_callback(+edge_id);
      }
    }
  }
  return {max_level, head};
}

template <version_t version_v = version_t{},
          mutable_index_range_c<version_v> zero_init_level_t,
          mutable_index_range_c<version_v> uninit_bfs_order_t,
          class R = std::span<const uintlen_t>,
          index_range_of_c<version_v> RIR_t>
MJZ_CX_FN pair_t<uintlen_t, uintlen_t> calculate_breadth_first_levels_no_parent(
    zero_init_level_t &&zero_init_level, uninit_bfs_order_t &&uninit_bfs_order,
    const basic_forest_t<version_v, R> &edge_of_node_, RIR_t &&visit_order,
    auto &&entry_callback, auto &&tree_edge_callback,
    auto &&visited_edge_callback) noexcept
  requires requires(uintlen_t entry_level, uintlen_t node,
                    edge_id_t<version_v> edge_id) {
    { (void)entry_callback(+node, +entry_level) } noexcept;
    { (void)tree_edge_callback(+edge_id) } noexcept;
    { (void)visited_edge_callback(+edge_id) } noexcept;
  }
{

  auto eids = edge_of_node_.edge_range();
  uintlen_t head{};
  uintlen_t tail{};
  uintlen_t max_level{};
  for (uintlen_t graph_node : visit_order) {
    if (zero_init_level[graph_node])
      continue;
    zero_init_level[graph_node] = 1;
    max_level = std::max(max_level, uintlen_t(1));
    uninit_bfs_order[head++] = graph_node;

    while (head != tail) {
      graph_node = uninit_bfs_order[tail++];
      uintlen_t level = zero_init_level[graph_node];
      (void)entry_callback(+graph_node, +level);
      for (auto edge_id : eids[graph_node]) {
        const uintlen_t adj = edge_id.to;
        if (zero_init_level[adj]) {
          (void)visited_edge_callback(+edge_id);
          continue;
        }
        zero_init_level[adj] = level + 1;
        uninit_bfs_order[head++] = adj;
        max_level = std::max(max_level, level + 1);

        (void)tree_edge_callback(+edge_id);
      }
    }
  }
  return {max_level, head};
}

template <version_t version_v = version_t{},
          class R = std::span<const uintlen_t>,
          usable_index_range_c<version_v> Rt = std::span<const uintlen_t>>
MJZ_CX_FN uintlen_t for_each_unreachable_block(
    const basic_forest_t<version_v, R> &edge_of_node_, Rt &&entries_range,
    auto &&unreachable_block_callback) noexcept
  requires requires(uintlen_t node_index) {
    { unreachable_block_callback(+node_index) } noexcept;
  }
{
  const uintlen_t node_count = edge_of_node_.node_count();
  std::vector<uintlen_t> scratch(node_count * 2, 0);
  auto level = std::span<uintlen_t>(scratch).subspan(0, node_count);
  auto order = std::span<uintlen_t>(scratch).subspan(node_count, node_count);
  dummy_lambda_t dummy_callback{};
  std::ignore = calculate_breadth_first_levels_no_parent<version_v>(
      level, order, edge_of_node_, std::forward<Rt>(entries_range),
      dummy_callback, dummy_callback, dummy_callback);
  uintlen_t unreachable_count{};
  for (uintlen_t node : edge_of_node_.node_index_range()) {
    if (level[node])
      continue;
    unreachable_count++;
    unreachable_block_callback(+node);
  }
  return unreachable_count;
}

}; // namespace mjz::graph_ns

#endif // MJZ_SRC_GRAPH_search_breadth_first_FILE_
