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
#ifndef MJZ_SRC_GRAPH_dom_dominators_FILE_
#define MJZ_SRC_GRAPH_dom_dominators_FILE_
#include "csr.hpp"
MJZ_EXPORT
//
namespace mjz::graph_ns {
template <version_t version_v = version_t{},
          range_of_usable_index_ranges_c<version_v> R1,
          range_of_usable_index_ranges_c<version_v> R2>
MJZ_CX_FN void calculate_dominators_from_entry_and_ranges(
    std::vector<uintlen_t> &ret, const uintlen_t entry_node, R1 &&edge_of_node_,
    R2 &&pred_of_node_) noexcept {
  auto &&adj_bg = std::ranges::begin(edge_of_node_);
  const auto &pred_bg = std::ranges::begin(pred_of_node_);
  uintlen_t total_node_count = std::ranges::size(edge_of_node_);
  uintlen_t ret_append_intact_sz = ret.size();
  if (!total_node_count) {
    return;
  }
  uintlen_t timer = 0;
  uintlen_t max_size_total = total_node_count * 8;
  asserts(total_node_count <= max_size_total);
  asserts(max_size_total <= max_size_total + ret_append_intact_sz);
  //
  ret.resize(max_size_total + ret_append_intact_sz, uintlen_t(-1));
  //
  uintlen_t bump_alloc_ptr{ret_append_intact_sz};
  auto alloc_storage_fn_ = [&](uintlen_t sz) noexcept {
    bump_alloc_ptr += sz;
    asserts(bump_alloc_ptr <= ret_append_intact_sz + max_size_total);
    return bump_alloc_ptr - sz;
  };

  auto alloc_ptr_fn_ = [&](uintlen_t sz) noexcept {
    return std::span(ret).subspan(alloc_storage_fn_(sz), sz);
  };
  //
  auto immediate_dominators = alloc_ptr_fn_(total_node_count);
  //
  auto linked_list_head = alloc_ptr_fn_(total_node_count);
  auto linked_list_next = alloc_ptr_fn_(total_node_count);
  auto semi_dominator_discovery_ordinal = alloc_ptr_fn_(total_node_count);
  auto depth_first_parent = alloc_ptr_fn_(total_node_count);
  std::span<uintlen_t> double_duty_buffer_with_non_overlaping_sub_lifetimes =
      alloc_ptr_fn_(total_node_count * 3);

  //

  {
    std::span<uintlen_t> call_stack =
        double_duty_buffer_with_non_overlaping_sub_lifetimes;
    uintlen_t current_node = entry_node;
    asserts(current_node < total_node_count);
    uintlen_t call_stack_ptr{};
    bool fresh_call = true;
    uintlen_t i = 0;
    uintlen_t edge_count_of_current_node = uintlen_t(-1);
    do {
      auto &&current_node_adj = *(adj_bg + intlen_t(current_node));
      if (std::exchange(fresh_call, false)) {
        edge_count_of_current_node =
            uintlen_t(std::ranges::size(current_node_adj));
        semi_dominator_discovery_ordinal[current_node] = timer++;
        i = 0;
      }
      if (i == edge_count_of_current_node) {
        if (!call_stack_ptr)
          break;
        i = call_stack[--call_stack_ptr] + 1;
        current_node = call_stack[--call_stack_ptr];
        edge_count_of_current_node = call_stack[--call_stack_ptr];
        continue;
      }

      uintlen_t connection_node =
          uintlen_t(*(std::ranges::begin(current_node_adj) + intlen_t(i)));
      if (total_node_count <= connection_node ||
          uintlen_t(-1) != semi_dominator_discovery_ordinal[connection_node]) {
        i++;
        continue;
      }
      call_stack[call_stack_ptr++] = edge_count_of_current_node;
      call_stack[call_stack_ptr++] = depth_first_parent[connection_node] =
          std::exchange(current_node, connection_node);
      call_stack[call_stack_ptr++] = std::exchange(i, uintlen_t());
      fresh_call = true;
    } while (true);
  }
  auto disjoint_set_union_label_path =
      double_duty_buffer_with_non_overlaping_sub_lifetimes.subspan(
          0, total_node_count);

  auto disjoint_set_union_parent =
      double_duty_buffer_with_non_overlaping_sub_lifetimes.subspan(
          total_node_count, total_node_count);
  //
  auto inverse_depth_first_ordinal =
      double_duty_buffer_with_non_overlaping_sub_lifetimes.subspan(
          total_node_count * 2, total_node_count);
  asserts(inverse_depth_first_ordinal.data() - 1 ==
          &disjoint_set_union_parent.back());
  for (uintlen_t i = 0; i < total_node_count; i++) {
    uintlen_t *dark_trick_that_depends_on_OOB_but_not_UB =
        inverse_depth_first_ordinal.data() +
        intlen_t(semi_dominator_discovery_ordinal[i]);
    *dark_trick_that_depends_on_OOB_but_not_UB = i;
  }
  for (uintlen_t i = 0; i < total_node_count; i++) {
    disjoint_set_union_label_path[i] = disjoint_set_union_parent[i] = i;
  }
  auto disjoint_set_union_path_find =
      [&](const uintlen_t original_node) noexcept {
        uintlen_t root_node = original_node;
        uintlen_t prev_node = original_node;
        while (true) {
          uintlen_t &next = disjoint_set_union_parent[root_node];
          if (next == root_node)
            break;
          next = std::exchange(prev_node, std::exchange(root_node, next));
        }

        if (prev_node == root_node) {
          return disjoint_set_union_label_path[original_node];
        }

        while (prev_node != original_node) {
          uintlen_t &next_down = disjoint_set_union_parent[prev_node];
          uintlen_t &next_path = disjoint_set_union_label_path[next_down];
          uintlen_t &prev_path = disjoint_set_union_label_path[std::exchange(
              prev_node, std::exchange(next_down, root_node))];
          if (semi_dominator_discovery_ordinal[prev_path] <
              semi_dominator_discovery_ordinal[next_path]) {
            next_path = prev_path;
          }
        }

        disjoint_set_union_parent[original_node] = root_node;
        return disjoint_set_union_label_path[original_node];
      };
  for (uintlen_t k = timer - 1; 0 < k; k--) {

    uintlen_t current_ordered_node = inverse_depth_first_ordinal[k];
    {
      auto &&pred_adj = *(pred_bg + intlen_t(current_ordered_node));
      for (uintlen_t connection_node : pred_adj) {
        if (total_node_count <= connection_node)
          continue;
        if (uintlen_t(-1) == semi_dominator_discovery_ordinal[connection_node])
          continue;
        uintlen_t current_node = disjoint_set_union_path_find(connection_node);
        if (semi_dominator_discovery_ordinal[current_node] <
            semi_dominator_discovery_ordinal[current_ordered_node])
          semi_dominator_discovery_ordinal[current_ordered_node] =
              semi_dominator_discovery_ordinal[current_node];
      }
    }
    linked_list_next[current_ordered_node] = std::exchange(
        linked_list_head
            [inverse_depth_first_ordinal
                 [semi_dominator_discovery_ordinal[current_ordered_node]]],
        +current_ordered_node);

    disjoint_set_union_parent[current_ordered_node] =
        depth_first_parent[current_ordered_node];
    for (uintlen_t connection_node = std::exchange(
             linked_list_head[depth_first_parent[current_ordered_node]],
             uintlen_t(-1));
         connection_node != uintlen_t(-1);
         connection_node = linked_list_next[connection_node]) {
      uintlen_t current_node = disjoint_set_union_path_find(connection_node);
      immediate_dominators[connection_node] =
          semi_dominator_discovery_ordinal[current_node] <
                  semi_dominator_discovery_ordinal[connection_node]
              ? current_node
              : depth_first_parent[current_ordered_node];
    }
  }

  immediate_dominators[entry_node] = entry_node;
  auto pre_fetch_fn_impl = [&](uintlen_t i, intlen_t phase) noexcept {
    if constexpr (!mjz_do_prefetch_v)
      return;
    if (--phase < 0)
      return;
    uintlen_t current_ordered_node =
        mjz_prefetch(inverse_depth_first_ordinal[i]);
    if (--phase < 0)
      return;
    uintlen_t cur_idom =
        mjz_prefetch(immediate_dominators[current_ordered_node]);
    uintlen_t cur_sidom =
        mjz_prefetch(semi_dominator_discovery_ordinal[current_ordered_node]);
    if (--phase < 0)
      return;
    mjz_prefetch(inverse_depth_first_ordinal[cur_sidom]);
    mjz_prefetch(immediate_dominators[cur_idom]);
  };

  constexpr uintlen_t ahead_v = 8;
  for (uintlen_t i = 1; i < std::min(timer, ahead_v); i++) {
    pre_fetch_fn_impl(i, ahead_v);
  }
  for (uintlen_t i = 1; i < std::min(timer, ahead_v); i++) {
    for (uintlen_t phase = 3, j = i + ahead_v; j < timer && 0 < phase;
         j++, phase--) {
      pre_fetch_fn_impl(j, intlen_t(phase));
    }
    uintlen_t current_ordered_node = inverse_depth_first_ordinal[i];
    uintlen_t &cur_idom = immediate_dominators[current_ordered_node];
    cur_idom =
        cur_idom != inverse_depth_first_ordinal
                        [semi_dominator_discovery_ordinal[current_ordered_node]]
            ? immediate_dominators[cur_idom]
            : cur_idom;
  }
  ret_append_intact_sz += total_node_count;
  const bool please_dont_emit_realloc = ret_append_intact_sz <= ret.size();
  asserts(please_dont_emit_realloc);
  MJZ_JUST_ASSUME_(please_dont_emit_realloc);
  if (please_dont_emit_realloc) {
    ret.resize(ret_append_intact_sz);
  }
  return;
}

template <version_t version_v = version_t{},
          class R1 = std::span<const uintlen_t>,
          class R2 = std::span<const uintlen_t>>
MJZ_CX_FN void calculate_dominators_from_entry(
    std::vector<uintlen_t> &ret, uintlen_t entry_node,
    const basic_forest_t<version_v, R1> &edge_of_node_,
    const basic_forest_t<version_v, R2> &pred_of_node_) noexcept {
  return calculate_dominators_from_entry_and_ranges<version_v>(
      ret, entry_node, edge_of_node_.range(), pred_of_node_.range());
}

template <version_t version_v = version_t{},
          class R1 = std::span<const uintlen_t>,
          class R2 = std::span<const uintlen_t>>
MJZ_CX_FN std::vector<uintlen_t> calculate_post_dominators_from_exit(
    uintlen_t exit_node, const basic_forest_t<version_v, R1> &edge_of_node_,
    const basic_forest_t<version_v, R2> &pred_of_node_) noexcept {
  std::vector<uintlen_t> ret{};
  calculate_dominators_from_entry(ret, exit_node, pred_of_node_, edge_of_node_);
  return ret;
}

template <version_t version_v = version_t{},
          class R1 = std::span<const uintlen_t>,
          class R2 = std::span<const uintlen_t>>
MJZ_CX_FN std::vector<uintlen_t> calculate_dominators_from_entry(
    uintlen_t entry_node, const basic_forest_t<version_v, R1> &edge_of_node_,
    const basic_forest_t<version_v, R2> &pred_of_node_) noexcept {
  std::vector<uintlen_t> ret{};
  calculate_dominators_from_entry(ret, entry_node, edge_of_node_,
                                  pred_of_node_);
  return ret;
}

template <version_t version_v = version_t{},
          range_of_usable_index_ranges_c<version_v> R1,
          range_of_usable_index_ranges_c<version_v> R2>
MJZ_CX_FN void calculate_dominators_from_vroot_pred_impl(
    std::vector<uintlen_t> &ret, auto &&is_entry_node, R1 &&edge_of_node_,
    R2 &&pred_of_node_) noexcept
  requires requires(uintlen_t node) {
    { bool(is_entry_node(+node)) } noexcept;
  }
{
  const uintlen_t root_node = std::ranges::size(edge_of_node_);
  uintlen_t ret_offset = ret.size();
  auto index_view = std::views::iota(uintlen_t(), root_node + 1);
  auto edge_of_node_extended =
      index_view | std::views::transform([&](uintlen_t node) noexcept {
        uintlen_t node_edge_count{root_node};
        if (root_node != node) {
          node_edge_count = uintlen_t(std::ranges::size(edge_of_node_[node]));
        }
        return std::views::iota(uintlen_t(), node_edge_count) |
               std::views::transform([&is_entry_node, &edge_of_node_, root_node,
                                      node](uintlen_t edge) noexcept {
                 if (root_node != node) {
                   auto &&row = edge_of_node_[node];
                   return *(std::ranges::begin(row) + intlen_t(edge));
                 }
                 if (bool(is_entry_node(+edge)))
                   return edge;
                 return uintlen_t(-1);
               });
      });
  auto pred_of_node_extended =
      index_view | std::views::transform([&](uintlen_t node) noexcept {
        uintlen_t node_edge_count{};
        if (root_node != node) {
          node_edge_count = uintlen_t(std::ranges::size(pred_of_node_[node]));
          node_edge_count++;
        }
        return std::views::iota(uintlen_t(), node_edge_count) |
               std::views::transform(
                   [&is_entry_node, &pred_of_node_, root_node, node,
                    node_edge_count](uintlen_t edge) noexcept {
                     if (edge + 1 != node_edge_count) {
                       auto &&row = pred_of_node_[node];
                       return *(std::ranges::begin(row) + intlen_t(edge));
                     }
                     if (bool(is_entry_node(+node)))
                       return root_node;
                     return uintlen_t(-1);
                   });
      });
  calculate_dominators_from_entry_and_ranges<version_v>(
      ret, root_node, edge_of_node_extended, pred_of_node_extended);
  for (uintlen_t node : std::views::iota(uintlen_t(), root_node)) {
    if (ret[node + ret_offset] == root_node)
      ret[node + ret_offset] = node;
  }
  ret.resize(root_node + ret_offset);
}

template <version_t version_v = version_t{},
          range_of_usable_index_ranges_c<version_v> R1,
          range_of_usable_index_ranges_c<version_v> R2>
MJZ_CX_FN void calculate_dominators_from_entries_pred(
    std::vector<uintlen_t> &ret, auto &&is_entry_node, R1 &&edge_of_node_,
    R2 &&pred_of_node_) noexcept
  requires requires(uintlen_t node) {
    { bool(is_entry_node(+node)) } noexcept;
  }
{
  calculate_dominators_from_vroot_pred_impl<version_v>(
      ret, is_entry_node, edge_of_node_, pred_of_node_);
}

template <version_t version_v = version_t{},
          class R1 = std::span<const uintlen_t>,
          class R2 = std::span<const uintlen_t>>
MJZ_CX_FN void calculate_dominators_from_entries_pred(
    std::vector<uintlen_t> &ret, auto &&is_entry_node,
    const basic_forest_t<version_v, R1> &edge_of_node_,
    const basic_forest_t<version_v, R2> &pred_of_node_) noexcept
  requires requires(uintlen_t node) {
    { bool(is_entry_node(+node)) } noexcept;
  }
{
  calculate_dominators_from_entries_pred<version_v>(
      ret, is_entry_node, edge_of_node_.range(), pred_of_node_.range());
}

template <version_t version_v = version_t{},
          class R1 = std::span<const uintlen_t>,
          class R2 = std::span<const uintlen_t>>
MJZ_CX_FN std::vector<uintlen_t> calculate_dominators_from_entries_pred(
    auto &&is_entry_node, const basic_forest_t<version_v, R1> &edge_of_node_,
    const basic_forest_t<version_v, R2> &pred_of_node_) noexcept
  requires requires(uintlen_t node) {
    { bool(is_entry_node(+node)) } noexcept;
  }
{
  std::vector<uintlen_t> ret{};
  calculate_dominators_from_entries_pred<version_v>(
      ret, is_entry_node, edge_of_node_, pred_of_node_);
  return ret;
}
template <version_t version_v = version_t{},
          range_of_usable_index_ranges_c<version_v> R1,
          range_of_usable_index_ranges_c<version_v> R2>
MJZ_CX_FN void calculate_post_dominators_from_exits_pred(
    std::vector<uintlen_t> &ret, auto &&is_exit_node, R1 &&edge_of_node_,
    R2 &&pred_of_node_) noexcept
  requires requires(uintlen_t node) {
    { bool(is_exit_node(+node)) } noexcept;
  }
{
  calculate_dominators_from_entries_pred<version_v>(
      ret, is_exit_node, pred_of_node_, edge_of_node_);
}

template <version_t version_v = version_t{},
          class R1 = std::span<const uintlen_t>,
          class R2 = std::span<const uintlen_t>>
MJZ_CX_FN void calculate_post_dominators_from_exits_pred(
    std::vector<uintlen_t> &ret, auto &&is_exit_node,
    const basic_forest_t<version_v, R1> &edge_of_node_,
    const basic_forest_t<version_v, R2> &pred_of_node_) noexcept
  requires requires(uintlen_t node) {
    { bool(is_exit_node(+node)) } noexcept;
  }
{
  calculate_post_dominators_from_exits_pred<version_v>(
      ret, is_exit_node, edge_of_node_.range(), pred_of_node_.range());
}

template <version_t version_v = version_t{},
          class R1 = std::span<const uintlen_t>,
          class R2 = std::span<const uintlen_t>>
MJZ_CX_FN std::vector<uintlen_t> calculate_post_dominators_from_exits_pred(
    auto &&is_exit_node, const basic_forest_t<version_v, R1> &edge_of_node_,
    const basic_forest_t<version_v, R2> &pred_of_node_) noexcept
  requires requires(uintlen_t node) {
    { bool(is_exit_node(+node)) } noexcept;
  }
{
  std::vector<uintlen_t> ret{};
  calculate_post_dominators_from_exits_pred<version_v>(
      ret, is_exit_node, edge_of_node_, pred_of_node_);
  return ret;
}

template <version_t version_v = version_t{},
          index_range_of_c<version_v> Rt = std::span<const uintlen_t>>
MJZ_CX_FN std::vector<uintlen_t> calculate_dominators_from_entries_impl(
    Rt &&entries_range,
    basic_forest_t<version_v, std::vector<uintlen_t>> edge_of_node_) noexcept {
  const uintlen_t root_node = edge_of_node_.node_count();
  edge_of_node_.nodes_index.push_back(edge_of_node_.edges.size());

  std::ranges::copy(entries_range, std::back_inserter(edge_of_node_.edges));
  std::vector<uintlen_t> idoms = calculate_dominators_from_entry<version_v>(
      root_node, edge_of_node_, edge_of_node_.make_inv());
  for (uintlen_t node : std::views::iota(uintlen_t(), root_node)) {
    if (idoms[node] == root_node)
      idoms[node] = node;
  }
  idoms.resize(root_node);
  return idoms;
}

template <version_t version_v = version_t{},
          index_range_of_c<version_v> Rt = std::span<const uintlen_t>,
          class R2 = std::span<const uintlen_t>>
MJZ_CX_FN std::vector<uintlen_t> calculate_dominators_from_entries(
    Rt &&entries_range,
    const basic_forest_t<version_v, R2> &edge_of_node_) noexcept {
  return calculate_dominators_from_entries_impl<version_v, Rt>(
      std::forward<Rt>(entries_range),
      make_basic_forest<version_v>(edge_of_node_.range()));
}

template <version_t version_v = version_t{},
          index_range_of_c<version_v> Rt = std::span<const uintlen_t>,
          class R2 = std::span<const uintlen_t>>
MJZ_CX_FN std::vector<uintlen_t> calculate_post_dominators_from_exits(
    Rt &&exits_range,
    const basic_forest_t<version_v, R2> &edge_of_node_) noexcept {
  return calculate_dominators_from_entries_impl<version_v, Rt>(
      std::forward<Rt>(exits_range),
      make_basic_inv_forest<version_v>(edge_of_node_.range()));
}

template <version_t version_v = version_t{},
          class R1 = std::span<const uintlen_t>,
          class R2 = std::span<const uintlen_t>>
MJZ_DEPRECATED_R("SCC entry and order requirements that are not required in "
                 "calculate_dominators_from_entry")
MJZ_CX_FN
    std::vector<uintlen_t> calculate_dominators_given_sorted_sccs_from_entry(
        uintlen_t entry_node,
        const basic_forest_t<version_v, R1>
            &scc_forest_with_topological_sequence,
        const basic_forest_t<version_v, R2> &preds_of_node) noexcept {
  uintlen_t total_node_count = preds_of_node.node_count();
  std::vector<uintlen_t> monotonic_dominator_ordinal(total_node_count * 2,
                                                     uintlen_t(-1));
  auto frozen_ordinal = std::span<uintlen_t>(monotonic_dominator_ordinal)
                            .subspan(total_node_count);
  uintlen_t monotonic_ordinal_counter = 0;
  monotonic_dominator_ordinal[entry_node] = entry_node;
  frozen_ordinal[entry_node] = monotonic_ordinal_counter++;
  auto monotonic_scc_range =
      scc_forest_with_topological_sequence.range() | std::views::reverse;
  for (auto &&scc : monotonic_scc_range) {
    for (uintlen_t node : scc) {
      if (node == entry_node)
        continue;
      frozen_ordinal[node] = monotonic_ordinal_counter++;
    }
  }
  auto preds = preds_of_node.range();
  for (auto &&scc : monotonic_scc_range) {
    bool changed = false;
    bool has_no_monotonic_progression = 1 < std::ranges::size(scc);
    do {
      changed = false;
      for (uintlen_t node_index : scc) {
        if (node_index == entry_node)
          continue;

        uintlen_t monotonic_dominator_ordinal_behind = uintlen_t(-1);

        for (uintlen_t behind_index : preds[node_index]) {
          bool behind_has_no_ordinal =
              monotonic_dominator_ordinal[behind_index] == uintlen_t(-1);
          if (behind_has_no_ordinal)
            continue;
          uintlen_t first_index_behind_monotonic_ordinal = behind_index;
          uintlen_t second_index_behind_monotonic_ordinal =
              monotonic_dominator_ordinal_behind;
          if (first_index_behind_monotonic_ordinal == uintlen_t(-1)) {
            monotonic_dominator_ordinal_behind =
                second_index_behind_monotonic_ordinal;
            continue;
          }
          if (second_index_behind_monotonic_ordinal == uintlen_t(-1)) {
            monotonic_dominator_ordinal_behind =
                first_index_behind_monotonic_ordinal;
            continue;
          }
          while (first_index_behind_monotonic_ordinal !=
                 second_index_behind_monotonic_ordinal) {
            while (frozen_ordinal[first_index_behind_monotonic_ordinal] >
                   frozen_ordinal[second_index_behind_monotonic_ordinal])
              first_index_behind_monotonic_ordinal = monotonic_dominator_ordinal
                  [first_index_behind_monotonic_ordinal];
            while (frozen_ordinal[second_index_behind_monotonic_ordinal] >
                   frozen_ordinal[first_index_behind_monotonic_ordinal])
              second_index_behind_monotonic_ordinal =
                  monotonic_dominator_ordinal
                      [second_index_behind_monotonic_ordinal];
          }
          monotonic_dominator_ordinal_behind =
              first_index_behind_monotonic_ordinal;
        }
        if (monotonic_dominator_ordinal[node_index] !=
            monotonic_dominator_ordinal_behind) {
          monotonic_dominator_ordinal[node_index] =
              monotonic_dominator_ordinal_behind;
          changed = has_no_monotonic_progression;
        }
      }
    } while (changed);
  }
  monotonic_dominator_ordinal.resize(total_node_count);

  return monotonic_dominator_ordinal;
}

}; // namespace mjz::graph_ns

#endif // MJZ_SRC_GRAPH_dom_dominators_FILE_
