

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

MJZ_EXPORT
//
namespace mjz::graph_ns {

template <version_t version_v,
          usable_index_range_c<version_v> immidiate_dominators_t,
          class R = std::span<const uintlen_t>>
MJZ_CX_FN treversal_result_t<version_v>
calculate_inverse_dominance_frontiers_given_dominators(
    immidiate_dominators_t &&immidiate_dominators,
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
  treversal_result_t<version_v> ret{};
  ret.nodes_index.reserve(total_node_count);
  ret.edges.reserve(total_node_count + preds_of_node.edge_count());

  auto preds = preds_of_node.range();
  auto current_inverse_frontiers =
      std::vector<uintlen_t>(total_node_count, uintlen_t(-1));

  for (uintlen_t y = 0; y < total_node_count; ++y) {
    uintlen_t current_inverse_frontiers_head = uintlen_t(-1);
    uintlen_t current_inverse_frontiers_count{};
    uintlen_t stop_node = (immidiate_dominators[y] == y)
                              ? uintlen_t(-1)
                              : immidiate_dominators[y];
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
        runner = immidiate_dominators[runner];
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
          usable_index_range_c<version_v> immidiate_dominators_t,
          class R = std::span<const uintlen_t>>
MJZ_CX_FN treversal_result_t<version_v>
calculate_inverse_dominance_frontiers_given_dominators(
    immidiate_dominators_t &&immidiate_dominators,
    const basic_forest_t<version_v, R> &preds_of_node) noexcept {
  return calculate_inverse_dominance_frontiers_given_dominators<version_v>(
      immidiate_dominators, preds_of_node,
      [](auto &&...) noexcept { return true; });
}

template <version_t version_v,
          usable_index_range_c<version_v> immidiate_dominators_t,
          class R = std::span<const uintlen_t>>
MJZ_CX_FN treversal_result_t<version_v>
calculate_dominance_frontiers_given_dominators(
    immidiate_dominators_t &&immidiate_dominators,
    const basic_forest_t<version_v, R> &preds_of_node,
    auto &&keep_idf) noexcept requires requires(uintlen_t dest, uintlen_t src) {
  { keep_idf(+dest, +src) }
  noexcept->std::same_as<bool>;
}
{
  return calculate_inverse_dominance_frontiers_given_dominators<version_v>(
             std::forward<immidiate_dominators_t>(immidiate_dominators),
             preds_of_node,
             [&](uintlen_t dest, uintlen_t, uintlen_t src, uintlen_t) noexcept {
               return keep_idf(+src, +dest);
             })
      .make_inv();
}

template <version_t version_v,
          usable_index_range_c<version_v> immidiate_dominators_t,
          class R = std::span<const uintlen_t>>
MJZ_CX_FN treversal_result_t<version_v>
calculate_dominance_frontiers_given_dominators(
    immidiate_dominators_t &&immidiate_dominators,
    const basic_forest_t<version_v, R> &preds_of_node) noexcept {
  return calculate_inverse_dominance_frontiers_given_dominators<version_v>(
             std::forward<immidiate_dominators_t>(immidiate_dominators),
             preds_of_node)
      .make_inv();
}

template <version_t version_v,
          usable_index_range_c<version_v> immidiate_post_dominators_t,
          class R = std::span<const uintlen_t>>
MJZ_CX_FN treversal_result_t<version_v>
calculate_post_dominance_frontiers_given_post_dominators(
    immidiate_post_dominators_t &&immidiate_post_dominators,
    const basic_forest_t<version_v, R> &edges_of_node) noexcept {
  return calculate_dominance_frontiers_given_dominators<version_v>(
      std::forward<immidiate_post_dominators_t>(immidiate_post_dominators),
      edges_of_node);
}

template <version_t version_v,
          usable_index_range_c<version_v> immidiate_post_dominators_t,
          class R = std::span<const uintlen_t>>
MJZ_CX_FN treversal_result_t<version_v>
calculate_post_dominance_frontiers_given_post_dominators(
    immidiate_post_dominators_t &&immidiate_post_dominators,
    const basic_forest_t<version_v, R> &edges_of_node,
    auto &&keep_pdf) noexcept requires requires(uintlen_t dest, uintlen_t src) {
  { keep_pdf(+dest, +src) }
  noexcept->std::same_as<bool>;
}
{
  return calculate_dominance_frontiers_given_dominators<version_v>(
      std::forward<immidiate_post_dominators_t>(immidiate_post_dominators),
      edges_of_node, keep_pdf);
}

template <version_t version_v, class R = std::span<const uintlen_t>,
          index_range_of_c<version_v> definion_range_t>
MJZ_CX_FN uintlen_t
calculate_iterated_dominance_frontiers_given_dominance_frontiers(
    std::vector<uintlen_t> &ret,
    const basic_forest_t<version_v, R> &dominance_frontiers_forest,
    definion_range_t &&definion_range) noexcept {
  auto dominance_frontiers_range = dominance_frontiers_forest.range();
  uintlen_t total_node_count = dominance_frontiers_forest.node_count();
  if (!total_node_count) {
    return 0;
  }

  uintlen_t ret_append_entact_sz = ret.size();
  uintlen_t max_size_total = total_node_count * 2;
  asserts(total_node_count <= max_size_total);
  //
  ret.resize(max_size_total + ret_append_entact_sz);
  //
  uintlen_t bump_alloc_ptr{ret_append_entact_sz};
  auto alloc_ptr_fn_ = [&](uintlen_t sz) noexcept {
    uintlen_t old = bump_alloc_ptr;
    bump_alloc_ptr += sz;
    asserts(bump_alloc_ptr <= ret_append_entact_sz + max_size_total);
    return std::span(ret).subspan(old, sz);
  };

  auto iterated_dominance_frontiers = alloc_ptr_fn_(total_node_count);
  auto work_que = alloc_ptr_fn_(total_node_count);

  uintlen_t iterated_dominance_frontiers_count{};
  uintlen_t work_head{};
  uintlen_t work_tail{};

  for (uintlen_t node : std::forward<definion_range_t>(definion_range)) {
    if (node >= total_node_count || (work_que[node] & 1))
      continue;
    work_que[node] |= 1;
    work_que[work_tail++] |= node << 1;
  }

  while (work_head < work_tail) {
    for (uintlen_t node :
         dominance_frontiers_range[work_que[work_head++] >> 1]) {
      if ((iterated_dominance_frontiers[node] & 1))
        continue;
      iterated_dominance_frontiers[node] |= 1;
      iterated_dominance_frontiers[iterated_dominance_frontiers_count++] |=
          node << 1;

      if (work_que[node] & 1)
        continue;
      work_que[node] |= 1;
      work_que[work_tail++] |= node << 1;
    }
  }

  for (uintlen_t i = 0; i < iterated_dominance_frontiers_count; ++i) {
    ret[ret_append_entact_sz + i] = iterated_dominance_frontiers[i] >> 1;
  }

  // canonicalize
  std::ranges::sort(std::span(ret).subspan(ret_append_entact_sz,
                                           iterated_dominance_frontiers_count));
  ret_append_entact_sz += iterated_dominance_frontiers_count;
  const bool please_dont_emit_realloc = ret_append_entact_sz <= ret.size();
  asserts(please_dont_emit_realloc);
  MJZ_JUST_ASSUME_(please_dont_emit_realloc);
  if (please_dont_emit_realloc) {
    ret.resize(ret_append_entact_sz);
  }
  return iterated_dominance_frontiers_count;
}

template <version_t version_v, class R = std::span<const uintlen_t>,
          index_range_of_c<version_v> definion_range_t>
MJZ_CX_FN std::vector<uintlen_t>
calculate_iterated_dominance_frontiers_given_dominance_frontiers(
    const basic_forest_t<version_v, R> &dominance_frontiers_forest,
    definion_range_t &&definion_range) noexcept {
  std::vector<uintlen_t> ret{};
  calculate_iterated_dominance_frontiers_given_dominance_frontiers<version_v>(
      ret, dominance_frontiers_forest,
      std::forward<definion_range_t>(definion_range));
  return ret;
}
};     // namespace mjz::graph_ns
#endif // MJZ_SRC_GRAPH_idf_FILE_