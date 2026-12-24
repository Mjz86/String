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
#ifndef MJZ_SRC_GRAPH_ssa_edge_class_FILE_
#define MJZ_SRC_GRAPH_ssa_edge_class_FILE_
#include "csr.hpp"
MJZ_EXPORT
//
namespace mjz::graph_ns {
template <version_t version_v = version_t{}> struct edge_class_grouped_t {
  traversal_result_t<version_v> result{};
  std::vector<uintlen_t> old_edge_to_new{};
  std::vector<uintlen_t> class_start{};
  uintlen_t class_count{};
  MJZ_CX_FN uintlen_t slot_in_class(uintlen_t edge_index, uintlen_t cls,
                                    uintlen_t edge_source) const noexcept {
    asserts(asserts.assume_rn, cls < class_count);
    const uintlen_t start = class_start[edge_source * class_count + cls];
    asserts(asserts.assume_rn, edge_index >= start);
    return edge_index - start;
  }
  MJZ_CX_FN uintlen_t class_of_slot(uintlen_t edge_index,
                                    uintlen_t edge_source) const noexcept {
    asserts(asserts.assume_rn, class_count);
    const uintlen_t base = edge_source * class_count;
    auto view = std::views::iota(uintlen_t(), class_count) |
                std::views::transform([this, base](uintlen_t cls) noexcept {
                  return class_start[base + cls];
                });
    return uintlen_t(std::ranges::upper_bound(view, edge_index) -
                     std::ranges::begin(view)) -
           1;
  }
  MJZ_CX_FN uintlen_t slot_in_class(uintlen_t edge_index,
                                    uintlen_t cls) const noexcept {
    return slot_in_class(edge_index, cls, result.get_edge_from(edge_index));
  }

  MJZ_CX_FN uintlen_t class_of_slot(uintlen_t edge_index) const noexcept {
    return class_of_slot(edge_index, result.get_edge_from(edge_index));
  }
};

template <version_t version_v = version_t{},
          class Rpr = std::span<const uintlen_t>>
MJZ_CX_FN edge_class_grouped_t<version_v> make_edge_class_grouped_forest(
    const basic_forest_t<version_v, Rpr> &succ_of_block, auto &&edge_class,
    uintlen_t class_count_) noexcept
  requires requires(edge_id_t<version_v> edge_id) {
    { edge_class(+edge_id) } noexcept -> std::same_as<uintlen_t>;
  }
{
  edge_class_grouped_t<version_v> ret{};
  ret.class_count = class_count_;
  const uintlen_t node_count = succ_of_block.node_count();
  const uintlen_t edge_count = succ_of_block.edge_count();
  ret.class_start = std::vector<uintlen_t>(node_count * class_count_ * 2);
  ret.old_edge_to_new = std::vector<uintlen_t>(edge_count);
  std::span<uintlen_t> next_free_slot =
      std::span(ret.class_start).subspan(node_count * class_count_);
  ret.result.edges = std::vector<uintlen_t>(edge_count, uintlen_t(-1));
  ret.result.nodes_index = std::vector<uintlen_t>(node_count);
  auto eids = succ_of_block.edge_range();
  auto node_range = succ_of_block.node_index_range();
  for (uintlen_t block : node_range) {
    for (auto e : eids[block]) {
      const uintlen_t cls = edge_class(+e);
      asserts(asserts.assume_rn, cls < class_count_);
      ret.class_start[block * class_count_ + cls]++;
    }
  }
  uintlen_t total{};
  for (uintlen_t block : node_range) {
    for (uintlen_t cls : std::views::iota(uintlen_t(), class_count_)) {
      uintlen_t i = block * class_count_ + cls;
      total += std::exchange(ret.class_start[i], total);
      next_free_slot[i] = ret.class_start[i];
    }
  }
  for (uintlen_t block : node_range) {
    ret.result.nodes_index[block] = ret.class_start[block * class_count_];
    for (auto e : eids[block]) {
      const uintlen_t cls = edge_class(+e);
      const uintlen_t slot = next_free_slot[block * class_count_ + cls]++;
      ret.result.edges[slot] = e.to;
      ret.old_edge_to_new[e.index] = slot;
    }
  }
  ret.class_start.resize(next_free_slot.size());
  return ret;
}

}; // namespace mjz::graph_ns

#endif // MJZ_SRC_GRAPH_ssa_edge_class_FILE_
