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
#ifndef MJZ_SRC_GRAPH_idf_frontiers_FILE_
#define MJZ_SRC_GRAPH_idf_frontiers_FILE_
#include "csr.hpp"
MJZ_EXPORT
//
namespace mjz::graph_ns {
template <version_t version_v = version_t{},
          usable_index_range_c<version_v> immediate_dominators_t,
          class R = std::span<const uintlen_t>>
MJZ_CX_FN traversal_result_t<version_v>
    calculate_inverse_dominance_frontiers_given_dominators(
        immediate_dominators_t &&immediate_dominators,
        const basic_forest_t<version_v, R> &preds_of_node,
        auto &&keep_idf) noexcept
  requires requires(uintlen_t node, uintlen_t stop_node,
                    uintlen_t current_inverse_frontiers_head,
                    uintlen_t offset_of_idf) {
    {
      keep_idf(+node, +stop_node, +current_inverse_frontiers_head,
               +offset_of_idf)
    } noexcept -> std::same_as<bool>;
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

template <version_t version_v = version_t{},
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

template <version_t version_v = version_t{},
          usable_index_range_c<version_v> immediate_dominators_t,
          class R = std::span<const uintlen_t>>
MJZ_CX_FN traversal_result_t<version_v>
    calculate_dominance_frontiers_given_dominators(
        immediate_dominators_t &&immediate_dominators,
        const basic_forest_t<version_v, R> &preds_of_node,
        auto &&keep_idf) noexcept
  requires requires(uintlen_t df_owner, uintlen_t frontier) {
    { keep_idf(+df_owner, +frontier) } noexcept -> std::same_as<bool>;
  }
{
  return calculate_inverse_dominance_frontiers_given_dominators<version_v>(
             std::forward<immediate_dominators_t>(immediate_dominators),
             preds_of_node,
             [&](uintlen_t frontier, uintlen_t, uintlen_t df_owner,
                 uintlen_t) noexcept { return keep_idf(+df_owner, +frontier); })
      .make_inv();
}

template <version_t version_v = version_t{},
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

template <version_t version_v = version_t{},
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

template <version_t version_v = version_t{},
          usable_index_range_c<version_v> immediate_post_dominators_t,
          class R = std::span<const uintlen_t>>
MJZ_CX_FN traversal_result_t<version_v>
    calculate_post_dominance_frontiers_given_post_dominators(
        immediate_post_dominators_t &&immediate_post_dominators,
        const basic_forest_t<version_v, R> &edges_of_node,
        auto &&keep_pdf) noexcept
  requires requires(uintlen_t dest, uintlen_t src) {
    { keep_pdf(+dest, +src) } noexcept -> std::same_as<bool>;
  }
{
  return calculate_dominance_frontiers_given_dominators<version_v>(
      std::forward<immediate_post_dominators_t>(immediate_post_dominators),
      edges_of_node, keep_pdf);
}

}; // namespace mjz::graph_ns

#endif // MJZ_SRC_GRAPH_idf_frontiers_FILE_
