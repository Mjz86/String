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
#ifndef MJZ_SRC_GRAPH_search_dominance_intervals_FILE_
#define MJZ_SRC_GRAPH_search_dominance_intervals_FILE_
#include "base.hpp"
#include "csr.hpp"
MJZ_EXPORT
//
namespace mjz::graph_ns {
template <version_t version_v = version_t{},
          mutable_index_range_c<version_v> zero_init_interval_begin_t,
          mutable_index_range_c<version_v> zero_init_interval_end_t,
          class R = std::span<const uintlen_t>,
          usable_index_range_c<version_v> immediate_dominators_t,
          index_range_of_c<version_v> RIR_t>
MJZ_CX_FN uintlen_t calculate_dominance_intervals_given_dominators_and_forest(
    zero_init_interval_begin_t &&zero_init_interval_begin,
    zero_init_interval_end_t &&zero_init_interval_end,
    const basic_forest_t<version_v, R> &dominator_forest,
    immediate_dominators_t &&immediate_dominators, RIR_t &&visit_order,
    auto &&node_entry, auto &&node_exit) noexcept
  requires requires(uintlen_t node, uintlen_t depth, uintlen_t timer) {
    { (void)node_entry(+node, +depth, +timer) } noexcept;
    { (void)node_exit(+node, +depth, +timer) } noexcept;
  }
{

  auto dom_tree_range = dominator_forest.range();
  uintlen_t timer{};
  for (uintlen_t tree_node :
       visit_order | std::views::filter([&](uintlen_t i) noexcept -> bool {
         return immediate_dominators[i] == i ||
                immediate_dominators[i] == uintlen_t(-1);
       })) {
    uintlen_t parent_tree = immediate_dominators[tree_node];
    uintlen_t depth = 0;
    if (parent_tree == uintlen_t(-1)) {
      zero_init_interval_begin[tree_node] = ++timer;
      (void)node_entry(+tree_node, +depth, +timer);
      zero_init_interval_end[tree_node] = ++timer;
      (void)node_exit(+tree_node, +depth, +timer);
      continue;
    }
    if (zero_init_interval_begin[tree_node])
      continue;
    do {
      uintlen_t tree_size = std::ranges::size(dom_tree_range[tree_node]);
      uintlen_t next_leaf_index = zero_init_interval_end[tree_node]++;
      if (!next_leaf_index) {
        zero_init_interval_begin[tree_node] = ++timer;
        ++depth;
        (void)node_entry(+tree_node, +depth, +timer);
      }

      if (next_leaf_index < tree_size) {
        tree_node = dom_tree_range[tree_node][intlen_t(next_leaf_index)];
        continue;
      }

      zero_init_interval_end[tree_node] = ++timer;
      (void)node_exit(+tree_node, +depth, +timer);
      --depth;
      parent_tree = immediate_dominators[tree_node];
      if (tree_node == parent_tree || parent_tree == uintlen_t(-1))
        break;
      tree_node = parent_tree;
      continue;

    } while (true);
  }
  return timer;
}

template <version_t version_v = version_t{},
          mutable_index_range_c<version_v> zero_init_interval_begin_t,
          mutable_index_range_c<version_v> zero_init_interval_end_t,
          class R = std::span<const uintlen_t>,
          usable_index_range_c<version_v> immediate_dominators_t,
          index_range_of_c<version_v> RIR_t>
MJZ_CX_FN uintlen_t calculate_dominance_intervals_given_dominators_and_forest(
    zero_init_interval_begin_t &&zero_init_interval_begin,
    zero_init_interval_end_t &&zero_init_interval_end,
    const basic_forest_t<version_v, R> &dominator_forest,
    immediate_dominators_t &&immediate_dominators,
    RIR_t &&visit_order) noexcept {
  return calculate_dominance_intervals_given_dominators_and_forest<version_v>(
      zero_init_interval_begin, zero_init_interval_end, dominator_forest,
      immediate_dominators, visit_order, dummy_lambda_t{}, dummy_lambda_t{});
}

template <version_t version_v = version_t{},
          mutable_index_range_c<version_v> zero_init_interval_begin_t,
          mutable_index_range_c<version_v> zero_init_interval_end_t,
          mutable_index_range_c<version_v> zero_init_depth_t,
          class R = std::span<const uintlen_t>,
          usable_index_range_c<version_v> immediate_dominators_t,
          index_range_of_c<version_v> RIR_t>
MJZ_CX_FN uintlen_t
    calculate_dominance_intervals_and_depth_given_dominators_and_forest(
        zero_init_interval_begin_t &&zero_init_interval_begin,
        zero_init_interval_end_t &&zero_init_interval_end,
        zero_init_depth_t &&zero_init_depth,
        const basic_forest_t<version_v, R> &dominator_forest,
        immediate_dominators_t &&immediate_dominators,
        RIR_t &&visit_order) noexcept {
  return calculate_dominance_intervals_given_dominators_and_forest<version_v>(
      zero_init_interval_begin, zero_init_interval_end, dominator_forest,
      immediate_dominators, visit_order,
      [&](uintlen_t node, uintlen_t depth, uintlen_t) noexcept {
        zero_init_depth[node] = depth;
      },
      dummy_lambda_t{});
}

template <version_t version_v = version_t{},
          class R = std::span<const uintlen_t>,
          usable_index_range_c<version_v> immediate_dominators_t>
MJZ_CX_FN pair_t<std::vector<uintlen_t>, std::vector<uintlen_t>>
    calculate_dominance_intervals_given_dominators_and_forest(
        const basic_forest_t<version_v, R> &dominator_forest,
        immediate_dominators_t &&immediate_dominators) noexcept {
  uintlen_t sz = std::ranges::size(immediate_dominators);
  auto begin_interval = std::vector<uintlen_t>(sz);
  auto end_interval = std::vector<uintlen_t>(sz);
  calculate_dominance_intervals_given_dominators_and_forest(
      begin_interval, end_interval, dominator_forest, immediate_dominators,
      std::views::iota(uintlen_t(), sz));
  return {begin_interval, end_interval};
}

template <version_t version_v = version_t{},
          mutable_index_range_c<version_v> zero_init_depth_t,
          usable_index_range_c<version_v> immediate_dominators_t>
MJZ_CX_FN uintlen_t calculate_depth_given_immediate_dominators(
    zero_init_depth_t &&zero_init_depth,
    immediate_dominators_t &&immediate_dominators) noexcept {
  uintlen_t sz = std::ranges::size(immediate_dominators);
  uintlen_t max_depth{};
  for (const uintlen_t leaf : std::views::iota(uintlen_t(), sz)) {
    if (immediate_dominators[leaf] == uintlen_t(-1) || zero_init_depth[leaf]) {
      continue;
    }
    uintlen_t depth{};
    uintlen_t cur = leaf;
    while (true) {
      uintlen_t next = immediate_dominators[cur];
      asserts(next != uintlen_t(-1) && depth <= sz);
      uintlen_t &cur_depth = zero_init_depth[cur];
      if (next == cur) {
        cur_depth = uintlen_t(1);
      }
      if (cur_depth) {
        depth += cur_depth;
        break;
      }
      cur = next;
      depth++;
    };
    max_depth = std::max(max_depth, depth);
    cur = leaf;
    while (!zero_init_depth[cur]) {
      zero_init_depth[cur] = depth--;
      cur = immediate_dominators[cur];
    };
  };
  return max_depth;
}

}; // namespace mjz::graph_ns

#endif // MJZ_SRC_GRAPH_search_dominance_intervals_FILE_
