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
#ifndef MJZ_SRC_GRAPH_search_unreducibles_FILE_
#define MJZ_SRC_GRAPH_search_unreducibles_FILE_
#include "base.hpp"
#include "csr.hpp"
#include "dsu.hpp"
MJZ_EXPORT
//
namespace mjz::graph_ns {
template <version_t version_v = version_t{},
          usable_index_range_c<version_v> dominance_interval_begin_t,
          usable_index_range_c<version_v> dominance_interval_end_t,
          usable_index_range_c<version_v> depth_first_interval_begin_t,
          usable_index_range_c<version_v> depth_first_interval_end_t,
          class R = std::span<const uintlen_t>,
          usable_index_range_c<version_v> visit_range_t>
MJZ_CX_FN
    uintlen_t for_each_unreducibles_given_depth_first_and_dominance_intervals(
        dominance_interval_begin_t &&dominance_interval_begin,
        dominance_interval_end_t &&dominance_interval_end,
        depth_first_interval_begin_t &&depth_first_interval_begin,
        depth_first_interval_end_t &&depth_first_interval_end,
        const basic_forest_t<version_v, R> &edge_of_node_,
        visit_range_t &&visit_range, auto &&call_back_unreducibles,
        auto &&call_back_reducibles) noexcept
  requires requires(edge_id_t<version_v> edge_id) {
    { (void)call_back_reducibles(+edge_id, bool(), bool()) } noexcept;
    { (void)call_back_unreducibles(+edge_id) } noexcept;
  }
{
  auto dominates = [&](uintlen_t dom, uintlen_t sub) noexcept -> bool {
    if (dominance_interval_begin[dom] == 0 ||
        dominance_interval_begin[sub] == 0)
      return false;
    return dominance_interval_begin[dom] <= dominance_interval_begin[sub] &&
           dominance_interval_end[dom] >= dominance_interval_end[sub];
  };
  auto is_dfs_ancestor = [&](uintlen_t dom, uintlen_t sub) noexcept -> bool {
    if (depth_first_interval_begin[dom] == 0 ||
        depth_first_interval_begin[sub] == 0)
      return false;
    return depth_first_interval_begin[dom] <= depth_first_interval_begin[sub] &&
           depth_first_interval_end[dom] >= depth_first_interval_end[sub];
  };

  auto eids = edge_of_node_.edge_range();

  uintlen_t unreducibles_count{};
  for (uintlen_t node : visit_range) {
    for (auto edge_id : eids[node]) {
      const bool is_dfs_ancestor_ = is_dfs_ancestor(edge_id.to, edge_id.from);
      const bool is_dominator_ = dominates(edge_id.to, edge_id.from);
      if (!is_dfs_ancestor_ || is_dominator_) {
        (void)call_back_reducibles(+edge_id, is_dfs_ancestor_, is_dominator_);
        continue;
      }
      unreducibles_count++;
      (void)call_back_unreducibles(+edge_id);
    }
  }
  return unreducibles_count;
}

template <version_t version_v = version_t{},
          mutable_index_range_c<version_v> range_t,
          usable_index_range_c<version_v> dominance_interval_begin_t,
          usable_index_range_c<version_v> dominance_interval_end_t,
          usable_index_range_c<version_v> depth_first_interval_begin_t,
          usable_index_range_c<version_v> depth_first_interval_end_t,
          class R = std::span<const uintlen_t>,
          usable_index_range_c<version_v> visit_range_t>
MJZ_CX_FN void union_unreducibles_given_depth_first_and_dominance_intervals(
    disjoint_set_union_t<version_v, range_t> &ret,
    dominance_interval_begin_t &&dominance_interval_begin,
    dominance_interval_end_t &&dominance_interval_end,
    depth_first_interval_begin_t &&depth_first_interval_begin,
    depth_first_interval_end_t &&depth_first_interval_end,
    const basic_forest_t<version_v, R> &edge_of_node_,
    visit_range_t &&visit_range) noexcept {
  ret.init(edge_of_node_.node_count());
  for_each_unreducibles_given_depth_first_and_dominance_intervals(
      dominance_interval_begin, dominance_interval_end,
      depth_first_interval_begin, depth_first_interval_end, edge_of_node_,
      visit_range,
      [&](edge_id_t<version_v> edge_id) noexcept {
        ret.find_and_unite_root(edge_id.to, edge_id.from);
      },
      dummy_lambda_t{});
}

template <version_t version_v = version_t{},
          usable_index_range_c<version_v> dominance_interval_begin_t,
          usable_index_range_c<version_v> dominance_interval_end_t,
          usable_index_range_c<version_v> depth_first_interval_begin_t,
          usable_index_range_c<version_v> depth_first_interval_end_t,
          class R = std::span<const uintlen_t>,
          usable_index_range_c<version_v> visit_range_t>
MJZ_CX_FN uintlen_t count_unreducibles_given_dfs_and_dominance_intervals(
    dominance_interval_begin_t &&dominance_interval_begin,
    dominance_interval_end_t &&dominance_interval_end,
    depth_first_interval_begin_t &&depth_first_interval_begin,
    depth_first_interval_end_t &&depth_first_interval_end,
    const basic_forest_t<version_v, R> &edge_of_node_,
    visit_range_t &&visit_range) noexcept {
  return for_each_unreducibles_given_depth_first_and_dominance_intervals(
      dominance_interval_begin, dominance_interval_end,
      depth_first_interval_begin, depth_first_interval_end, edge_of_node_,
      visit_range, dummy_lambda_t{}, dummy_lambda_t{});
}

}; // namespace mjz::graph_ns

#endif // MJZ_SRC_GRAPH_search_unreducibles_FILE_
