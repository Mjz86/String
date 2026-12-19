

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

#ifndef MJZ_SRC_GRAPH_idf_FILE_
#define MJZ_SRC_GRAPH_idf_FILE_
#include "csr.hpp"
#include "scc.hpp"
MJZ_EXPORT
//
namespace mjz::graph_ns {

template <version_t version_v,
          usable_index_range_c<version_v> immediate_dominators_t,
          class R = std::span<const uintlen_t>>
MJZ_CX_FN traversal_result_t<version_v>
calculate_inverse_dominance_frontiers_given_dominators(
    immediate_dominators_t &&immediate_dominators,
    const basic_forest_t<version_v, R> &preds_of_node,
    auto &&keep_idf) noexcept requires
    requires(uintlen_t node, uintlen_t stop_node,
             uintlen_t current_inverse_frontiers_head,
             uintlen_t offset_of_idf) {
  {
    keep_idf(+node, +stop_node, +current_inverse_frontiers_head, +offset_of_idf)
  }
  noexcept->std::same_as<bool>;
}
{
  uintlen_t total_node_count = preds_of_node.node_count();
  traversal_result_t<version_v> ret{};
  ret.nodes_index.reserve(total_node_count);
  ret.edges.reserve(total_node_count + preds_of_node.edge_count());

  auto preds = preds_of_node.range();
  auto current_inverse_frontiers =
      std::vector<uintlen_t>(total_node_count, uintlen_t(-1));

  for (uintlen_t y = 0; y < total_node_count; ++y) {
    uintlen_t current_inverse_frontiers_head = uintlen_t(-1);
    uintlen_t current_inverse_frontiers_count{};
    uintlen_t stop_node = (immediate_dominators[y] == y)
                              ? uintlen_t(-1)
                              : immediate_dominators[y];
    auto pred_range = preds[y];
    for (uintlen_t p : pred_range) {
      uintlen_t runner = p;
      while (runner != stop_node && runner != uintlen_t(-1) &&
             current_inverse_frontiers[runner] == uintlen_t(-1)) {
        current_inverse_frontiers[runner] =
            (current_inverse_frontiers_head == uintlen_t(-1))
                ? uintlen_t(-2)
                : current_inverse_frontiers_head;
        current_inverse_frontiers_head = runner;
        current_inverse_frontiers_count++;
        runner = immediate_dominators[runner];
      }
    }

    uintlen_t offset_of_node = ret.edges.size();
    ret.nodes_index.push_back(offset_of_node);
    ret.edges.resize(offset_of_node + current_inverse_frontiers_count);
    while (current_inverse_frontiers_head != uintlen_t(-1) &&
           current_inverse_frontiers_head != uintlen_t(-2)) {
      if (keep_idf(+y, +stop_node, +current_inverse_frontiers_head,
                   +offset_of_node))
        ret.edges[offset_of_node++] = current_inverse_frontiers_head;
      current_inverse_frontiers_head = std::exchange(
          current_inverse_frontiers[current_inverse_frontiers_head],
          uintlen_t(-1));
    }
    ret.edges.resize(offset_of_node);
  }

  return ret;
}

template <version_t version_v,
          usable_index_range_c<version_v> immediate_dominators_t,
          class R = std::span<const uintlen_t>>
MJZ_CX_FN traversal_result_t<version_v>
calculate_inverse_dominance_frontiers_given_dominators(
    immediate_dominators_t &&immediate_dominators,
    const basic_forest_t<version_v, R> &preds_of_node) noexcept {
  return calculate_inverse_dominance_frontiers_given_dominators<version_v>(
      immediate_dominators, preds_of_node,
      [](auto &&...) noexcept { return true; });
}

template <version_t version_v,
          usable_index_range_c<version_v> immediate_dominators_t,
          class R = std::span<const uintlen_t>>
MJZ_CX_FN traversal_result_t<version_v>
calculate_dominance_frontiers_given_dominators(
    immediate_dominators_t &&immediate_dominators,
    const basic_forest_t<version_v, R> &preds_of_node,
    auto &&keep_idf) noexcept requires
    requires(uintlen_t df_owner, uintlen_t frontier) {
  { keep_idf(+df_owner, +frontier) }
  noexcept->std::same_as<bool>;
}
{
  return calculate_inverse_dominance_frontiers_given_dominators<version_v>(
             std::forward<immediate_dominators_t>(immediate_dominators),
             preds_of_node,
             [&](uintlen_t frontier, uintlen_t, uintlen_t df_owner,
                 uintlen_t) noexcept { return keep_idf(+df_owner, +frontier); })
      .make_inv();
}

template <version_t version_v,
          usable_index_range_c<version_v> immediate_dominators_t,
          class R = std::span<const uintlen_t>>
MJZ_CX_FN traversal_result_t<version_v>
calculate_dominance_frontiers_given_dominators(
    immediate_dominators_t &&immediate_dominators,
    const basic_forest_t<version_v, R> &preds_of_node) noexcept {
  return calculate_inverse_dominance_frontiers_given_dominators<version_v>(
             std::forward<immediate_dominators_t>(immediate_dominators),
             preds_of_node)
      .make_inv();
}

template <version_t version_v,
          usable_index_range_c<version_v> immediate_post_dominators_t,
          class R = std::span<const uintlen_t>>
MJZ_CX_FN traversal_result_t<version_v>
calculate_post_dominance_frontiers_given_post_dominators(
    immediate_post_dominators_t &&immediate_post_dominators,
    const basic_forest_t<version_v, R> &edges_of_node) noexcept {
  return calculate_dominance_frontiers_given_dominators<version_v>(
      std::forward<immediate_post_dominators_t>(immediate_post_dominators),
      edges_of_node);
}

template <version_t version_v,
          usable_index_range_c<version_v> immediate_post_dominators_t,
          class R = std::span<const uintlen_t>>
MJZ_CX_FN traversal_result_t<version_v>
calculate_post_dominance_frontiers_given_post_dominators(
    immediate_post_dominators_t &&immediate_post_dominators,
    const basic_forest_t<version_v, R> &edges_of_node,
    auto &&keep_pdf) noexcept requires requires(uintlen_t dest, uintlen_t src) {
  { keep_pdf(+dest, +src) }
  noexcept->std::same_as<bool>;
}
{
  return calculate_dominance_frontiers_given_dominators<version_v>(
      std::forward<immediate_post_dominators_t>(immediate_post_dominators),
      edges_of_node, keep_pdf);
}

template <
    version_t version_v, mutable_index_range_c<version_v> zero_init_ret_t,
    class R = std::span<const uintlen_t>,
    index_range_of_c<version_v> definition_range_t,
    index_range_of_c<version_v> unpack_range_t = std::span<const uintlen_t>>
MJZ_CX_FN uintlen_t
calculate_iterated_dominance_frontiers_given_dominance_frontiers(
    zero_init_ret_t &&zero_init_arg_ret_zero_append,
    const basic_forest_t<version_v, R> &dominance_frontiers_forest,
    definition_range_t &&definition_range,
    unpack_range_t &&unpack_range = unpack_range_t{}) noexcept {
  auto dominance_frontiers_range = dominance_frontiers_forest.range();
  uintlen_t total_node_count = dominance_frontiers_forest.node_count();
  auto &work_que = zero_init_arg_ret_zero_append;
  asserts(((total_node_count << 2) >> 2) == total_node_count &&
          std::ranges::size(work_que) == total_node_count);
  uintlen_t work_head{};
  uintlen_t work_tail{};
  uintlen_t iterated_dominance_frontiers_count{};
  auto deq_work = [&]() noexcept { return work_que[work_head++] >> 2; };
  auto enq_work = [&](uintlen_t node, bool incl) noexcept {
    if (!(node < total_node_count))
      return;
    if (incl)
      work_que[node] |= 2;
    if (work_que[node] & 1)
      return;
    work_que[node] |= 1;
    work_que[work_tail++] |= node << 2;
  };
  for (uintlen_t node : std::forward<definition_range_t>(definition_range))
    enq_work(node, false);
  for (uintlen_t node : std::forward<unpack_range_t>(unpack_range))
    enq_work(node, true);
  while (work_head < work_tail)
    for (uintlen_t node : dominance_frontiers_range[deq_work()])
      enq_work(node, true);

  // canonicalized (sorted)
  for (uintlen_t i : std::views::iota(uintlen_t(), total_node_count)) {
    if (std::exchange(work_que[i], uintlen_t()) & 2)
      work_que[iterated_dominance_frontiers_count++] = i;
  }
  return iterated_dominance_frontiers_count;
}

template <version_t version_v, mutable_index_range_c<version_v> zero_init_ret_t,
          class R = std::span<const uintlen_t>,
          index_range_of_c<version_v> definition_range_t,
          index_range_of_c<version_v> unpack_range_t>
MJZ_CX_FN uintlen_t
calculate_iterated_dominance_frontiers_given_dominance_frontiers_callbacked(
    zero_init_ret_t &&zero_init_zero_out_buf,
    const basic_forest_t<version_v, R> &dominance_frontiers_forest,
    definition_range_t &&definition_range, unpack_range_t &&unpack_range,
    auto &&found_idf) noexcept {
  auto dominance_frontiers_range = dominance_frontiers_forest.range();
  uintlen_t total_node_count = dominance_frontiers_forest.node_count();
  auto &work_que = zero_init_zero_out_buf;
  asserts(((total_node_count << 2) >> 2) == total_node_count &&
          std::ranges::size(work_que) == total_node_count);
  uintlen_t work_head{};
  uintlen_t work_tail{};
  uintlen_t iterated_dominance_frontiers_count{};
  auto deq_work = [&]() noexcept { return work_que[work_head++] >> 2; };
  auto enq_work = [&](uintlen_t node, bool incl) noexcept {
    if (!(node < total_node_count))
      return;
    uintlen_t &wqn_ref = work_que[node];
    if (wqn_ref & 2)
      return;
    if (incl) {
      found_idf(+node, iterated_dominance_frontiers_count++);
      wqn_ref |= 2;
    }
    if (wqn_ref & 1)
      return;
    wqn_ref |= 1;
    work_que[work_tail++] |= node << 2;
  };
  for (uintlen_t node : std::forward<definition_range_t>(definition_range))
    enq_work(node, false);
  for (uintlen_t node : std::forward<unpack_range_t>(unpack_range))
    enq_work(node, true);
  while (work_head < work_tail)
    for (uintlen_t node : dominance_frontiers_range[deq_work()])
      enq_work(node, true);

  for (uintlen_t i : std::views::iota(uintlen_t(), work_tail)) {
    work_que[std::exchange(work_que[i], uintlen_t()) >> 2] &= ~uintlen_t(3);
  }
  return iterated_dominance_frontiers_count;
}

template <version_t version_v, mutable_index_range_c<version_v> zero_init_ret_t,
          class R = std::span<const uintlen_t>,
          index_range_of_c<version_v> definition_range_t,
          index_range_of_c<version_v> unpack_range_t>
MJZ_CX_FN uintlen_t
calculate_iterated_dominance_frontiers_given_dominance_frontiers_callbacked_scc_condensed(
    zero_init_ret_t &&zero_init_zero_out_buf,
    const scc_analysis_t<version_v> &dominance_frontiers_scc,
    definition_range_t &&definition_range, unpack_range_t &&unpack_range,
    auto &&found_idf) noexcept {
  auto dominance_frontiers_range = dominance_frontiers_scc.dag_of_sccs.range();
  uintlen_t total_node_count = dominance_frontiers_scc.dag_of_sccs.node_count();
  auto &work_que = zero_init_zero_out_buf;
  asserts(((total_node_count << 2) >> 2) == total_node_count &&
          std::ranges::size(work_que) >= total_node_count);
  uintlen_t work_head{};
  uintlen_t work_tail{};
  uintlen_t iterated_dominance_frontiers_count{};
  auto deq_work = [&]() noexcept {
    return zero_init_zero_out_buf[work_head++] >> 2;
  };
  auto enq_work = [&](uintlen_t node, bool included) noexcept {
    included |= dominance_frontiers_scc.scc_has_cycle[node];
    if (work_que[node] & 2) {
      return;
    }
    if (included) {
      work_que[node] |= 2;
      found_idf(+node, iterated_dominance_frontiers_count++);
    }
    if (work_que[node] & 1) {
      return;
    }
    work_que[node] |= 1;
    work_que[work_tail++] |= node << 2;
  };
  for (uintlen_t scc_member :
       std::forward<definition_range_t>(definition_range))
    if (scc_member < dominance_frontiers_scc.scc_indices_of_node.size())
      enq_work(dominance_frontiers_scc.scc_indices_of_node[scc_member], false);

  for (uintlen_t scc_member : std::forward<unpack_range_t>(unpack_range))
    if (scc_member < dominance_frontiers_scc.scc_indices_of_node.size())
      enq_work(dominance_frontiers_scc.scc_indices_of_node[scc_member], true);

  while (work_head < work_tail)
    for (uintlen_t node : dominance_frontiers_range[deq_work()])
      enq_work(node, true);

  for (uintlen_t i : std::views::iota(uintlen_t(), work_tail)) {
    work_que[std::exchange(work_que[i], uintlen_t()) >> 2] &= ~uintlen_t(3);
  }
  return iterated_dominance_frontiers_count;
}

template <
    version_t version_v, class R = std::span<const uintlen_t>,
    index_range_of_c<version_v> definition_range_t,
    index_range_of_c<version_v> unpack_range_t = std::span<const uintlen_t>>
MJZ_CX_FN std::vector<uintlen_t>
calculate_iterated_dominance_frontiers_given_dominance_frontiers(
    const basic_forest_t<version_v, R> &dominance_frontiers_forest,
    definition_range_t &&definition_range,
    unpack_range_t &&unpack_range = unpack_range_t{}) noexcept {
  std::vector<uintlen_t> ret =
      std::vector<uintlen_t>(dominance_frontiers_forest.node_count());
  ret.resize(calculate_iterated_dominance_frontiers_given_dominance_frontiers<
             version_v>(ret, dominance_frontiers_forest,
                        std::forward<definition_range_t>(definition_range),
                        std::forward<unpack_range_t>(unpack_range)));
  return ret;
}

template <version_t version_v, mutable_index_range_c<version_v> zero_init_ret_t,
          class R = std::span<const uintlen_t>,
          index_range_of_c<version_v> definition_range_t>
MJZ_CX_FN uintlen_t
calculate_iterated_dominance_frontiers_given_dominance_frontiers_callbacked(
    zero_init_ret_t &&zero_init_zero_out_buf,
    const basic_forest_t<version_v, R> &dominance_frontiers_forest,
    definition_range_t &&definition_range, auto &&found_idf) noexcept {
  return calculate_iterated_dominance_frontiers_given_dominance_frontiers_callbacked<
      version_v>(std::forward<zero_init_ret_t>(zero_init_zero_out_buf),
                 dominance_frontiers_forest,
                 std::forward<definition_range_t>(definition_range),
                 std::span<const uintlen_t>{},
                 std::forward<decltype(found_idf)>(found_idf));
}

template <version_t version_v, mutable_index_range_c<version_v> zero_init_ret_t,
          class R = std::span<const uintlen_t>,
          index_range_of_c<version_v> definition_range_t>
MJZ_CX_FN uintlen_t
calculate_iterated_dominance_frontiers_given_dominance_frontiers_callbacked_scc_condensed(
    zero_init_ret_t &&zero_init_zero_out_buf,
    const scc_analysis_t<version_v> &dominance_frontiers_scc,
    definition_range_t &&definition_range, auto &&found_idf) noexcept {
  return calculate_iterated_dominance_frontiers_given_dominance_frontiers_callbacked_scc_condensed<
      version_v>(std::forward<zero_init_ret_t>(zero_init_zero_out_buf),
                 dominance_frontiers_scc,
                 std::forward<definition_range_t>(definition_range),
                 std::span<const uintlen_t>{},
                 std::forward<decltype(found_idf)>(found_idf));
}
};     // namespace mjz::graph_ns
#endif // MJZ_SRC_GRAPH_idf_FILE_