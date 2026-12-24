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
#ifndef MJZ_SRC_GRAPH_search_depth_first_FILE_
#define MJZ_SRC_GRAPH_search_depth_first_FILE_
#include "base.hpp"
#include "csr.hpp"
MJZ_EXPORT
//
namespace mjz::graph_ns {
template <version_t version_v = version_t{},
          mutable_index_range_c<version_v> zero_init_interval_begin_t,
          mutable_index_range_c<version_v> zero_init_interval_end_t,
          mutable_index_range_c<version_v> uninit_dfs_parent_t,
          class R = std::span<const uintlen_t>,
          index_range_of_c<version_v> RIR_t>
MJZ_CX_FN uintlen_t calculate_depth_first_intervals(
    zero_init_interval_begin_t &&zero_init_interval_begin,
    zero_init_interval_end_t &&zero_init_interval_end,
    uninit_dfs_parent_t &&uninit_dfs_parent,
    const basic_forest_t<version_v, R> &edge_of_node_, RIR_t &&visit_order,
    auto &&entry_callback, auto &&tree_edge_callback, auto &&back_edge_callback,
    auto &&cross_edge_callback, auto &&forward_edge_callback,
    auto &&exit_callback) noexcept
  requires requires(uintlen_t parent, uintlen_t entry_time, uintlen_t exit_time,
                    uintlen_t node, edge_id_t<version_v> edge_id) {
    { (void)entry_callback(+parent, +node, +entry_time) } noexcept;
    { (void)tree_edge_callback(+edge_id) } noexcept;
    { (void)back_edge_callback(+edge_id) } noexcept;
    { (void)cross_edge_callback(+edge_id) } noexcept;
    { (void)forward_edge_callback(+edge_id) } noexcept;
    { (void)exit_callback(+parent, +node, +exit_time) } noexcept;
  }
{

  auto eids = edge_of_node_.edge_range();
  uintlen_t timer{};
  for (uintlen_t graph_node : visit_order) {
    if (zero_init_interval_begin[graph_node])
      continue;
    uninit_dfs_parent[graph_node] = uintlen_t(-1);
    do {
      uintlen_t graph_size = uintlen_t(std::ranges::size(eids[graph_node]));
      uintlen_t next_leaf_index = ~--zero_init_interval_end[graph_node];
      if (!next_leaf_index) {
        zero_init_interval_begin[graph_node] = ++timer;
        (void)entry_callback(+uninit_dfs_parent[graph_node], +graph_node,
                             +timer);
      }

      if (next_leaf_index < graph_size) {
        const edge_id_t<version_v> edge_id =
            eids[graph_node][intlen_t(next_leaf_index)];
        uintlen_t next_graph_node = edge_id.to;
        uintlen_t start_time_next = zero_init_interval_begin[next_graph_node];
        if (start_time_next) {
          if (~zero_init_interval_end[next_graph_node] <
              std::ranges::size(eids[next_graph_node])) {
            (void)back_edge_callback(+edge_id);
            continue;
          }
          if (zero_init_interval_begin[graph_node] <=
              zero_init_interval_begin[next_graph_node]) {
            (void)forward_edge_callback(+edge_id);
            continue;
          }
          (void)cross_edge_callback(+edge_id);
          continue;
        }
        (void)tree_edge_callback(+edge_id);
        uninit_dfs_parent[next_graph_node] = graph_node;
        graph_node = next_graph_node;
        continue;
      }

      zero_init_interval_end[graph_node] = ++timer;
      uintlen_t parent_graph = uninit_dfs_parent[graph_node];
      (void)exit_callback(+parent_graph, +graph_node, +timer);
      if (parent_graph == uintlen_t(-1))
        break;
      graph_node = parent_graph;

      continue;
    } while (true);
  }
  return timer;
}
template <version_t version_v = version_t{},
          mutable_index_range_c<version_v> zero_init_interval_begin_t,
          mutable_index_range_c<version_v> zero_init_interval_end_t,
          mutable_index_range_c<version_v> uninit_dfs_parent_t,
          class R = std::span<const uintlen_t>,
          index_range_of_c<version_v> RIR_t>
MJZ_CX_FN uintlen_t calculate_depth_first_intervals(
    zero_init_interval_begin_t &&zero_init_interval_begin,
    zero_init_interval_end_t &&zero_init_interval_end,
    uninit_dfs_parent_t &&uninit_dfs_parent,
    const basic_forest_t<version_v, R> &edge_of_node_,
    RIR_t &&visit_order) noexcept {
  dummy_lambda_t dummy_callback{};
  return calculate_depth_first_intervals(
      zero_init_interval_begin, zero_init_interval_end, uninit_dfs_parent,
      edge_of_node_, visit_order, dummy_callback, dummy_callback,
      dummy_callback, dummy_callback, dummy_callback, dummy_callback);
}

template <version_t version_v = version_t{},
          usable_index_range_c<version_v> dominance_interval_begin_t,
          usable_index_range_c<version_v> dominance_interval_end_t,
          usable_index_range_c<version_v> post_dominance_interval_begin_t,
          usable_index_range_c<version_v> post_dominance_interval_end_t,
          mutable_index_range_c<version_v> zero_init_interval_begin_t,
          mutable_index_range_c<version_v> zero_init_interval_end_t,
          mutable_index_range_c<version_v> uninit_dfs_parent_t,
          class R = std::span<const uintlen_t>,
          index_range_of_c<version_v> RIR_t>
MJZ_CX_FN
    uintlen_t calculate_depth_first_intervals_given_both_dominance_intervals(
        dominance_interval_begin_t &&dominance_interval_begin,
        dominance_interval_end_t &&dominance_interval_end,
        post_dominance_interval_begin_t &&post_dominance_interval_begin,
        post_dominance_interval_end_t &&post_dominance_interval_end,
        zero_init_interval_begin_t &&zero_init_interval_begin,
        zero_init_interval_end_t &&zero_init_interval_end,
        uninit_dfs_parent_t &&uninit_dfs_parent,
        const basic_forest_t<version_v, R> &edge_of_node_, RIR_t &&visit_order,
        auto &&entry_callback, auto &&tree_edge_callback,
        auto &&back_edge_callback, auto &&cross_edge_callback,
        auto &&forward_edge_callback, auto &&exit_callback) noexcept
  requires requires(uintlen_t parent, uintlen_t entry_time, uintlen_t exit_time,
                    uintlen_t node, edge_id_t<version_v> edge_id,
                    bool structured) {
    { (void)entry_callback(+parent, +node, +entry_time) } noexcept;
    { (void)tree_edge_callback(+edge_id, bool(structured)) } noexcept;
    { (void)back_edge_callback(+edge_id, bool(structured)) } noexcept;
    { (void)cross_edge_callback(+edge_id, bool(structured)) } noexcept;
    { (void)forward_edge_callback(+edge_id, bool(structured)) } noexcept;
    { (void)exit_callback(+parent, +node, +exit_time) } noexcept;
  }
{
  auto dominates = is_superset_interval_of_fn<version_v>(
      dominance_interval_begin, dominance_interval_end);
  auto post_dominates = is_superset_interval_of_fn<version_v>(
      post_dominance_interval_begin, post_dominance_interval_end);
  auto is_structured = [&](uintlen_t u, uintlen_t v) noexcept {
    return dominates(u, v) || dominates(v, u) || post_dominates(v, u);
  };
  return calculate_depth_first_intervals<version_v>(
      zero_init_interval_begin, zero_init_interval_end, uninit_dfs_parent,
      edge_of_node_, std::forward<RIR_t>(visit_order), entry_callback,
      [&](edge_id_t<version_v> edge_id) noexcept {
        return tree_edge_callback(+edge_id,
                                  !!is_structured(edge_id.from, edge_id.to));
      },
      [&](edge_id_t<version_v> edge_id) noexcept {
        return back_edge_callback(+edge_id,
                                  !!dominates(edge_id.to, edge_id.from));
      },
      [&](edge_id_t<version_v> edge_id) noexcept {
        return cross_edge_callback(+edge_id,
                                   !!is_structured(edge_id.from, edge_id.to));
      },
      [&](edge_id_t<version_v> edge_id) noexcept {
        return forward_edge_callback(+edge_id,
                                     !!is_structured(edge_id.from, edge_id.to));
      },
      exit_callback);
}

}; // namespace mjz::graph_ns

#endif // MJZ_SRC_GRAPH_search_depth_first_FILE_
