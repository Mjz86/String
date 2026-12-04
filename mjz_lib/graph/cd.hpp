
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

#ifndef MJZ_SRC_GRAPH_cd_FILE_
#define MJZ_SRC_GRAPH_cd_FILE_
#include "csr.hpp"
#include "idf.hpp"
MJZ_EXPORT
//
namespace mjz::graph_ns {
template <version_t version_v,
          usable_index_range_c<version_v> immediate_post_dominators_t,
          class R = std::span<const uintlen_t>>
MJZ_CX_FN treversal_result_t<version_v> make_control_dependence_forest(
    /*uintlen_t(-1) no unreachable-successor entries, use post dom of exits*/
    immediate_post_dominators_t &&immediate_post_dominators,
    const basic_forest_t<version_v, R> &succs_of_node) noexcept {
  return calculate_post_dominance_frontiers_given_post_dominators<version_v>(
             std::forward<immediate_post_dominators_t>(
                 immediate_post_dominators),
             succs_of_node)
      .filter_edges([](uintlen_t, uintlen_t, uintlen_t new_src_i,
                       uintlen_t new_dest_i) noexcept {
        return new_dest_i != new_src_i;
      });
}
template <version_t version_v, class R = std::span<const uintlen_t>>
MJZ_CX_FN std::vector<uintlen_t> calculate_live_control_dependences(
    const basic_forest_t<version_v, R> &control_dependence_of_block_,
    auto &&is_observable) noexcept requires requires(uintlen_t block_index) {
  { is_observable(+block_index) }
  noexcept->std::same_as<bool>;
}
{
  std::vector<uintlen_t> live_branches =
      calculate_iterated_dominance_frontiers_given_dominance_frontiers<
          version_v>(control_dependence_of_block_,
                     control_dependence_of_block_.node_index_range() |
                         std::views::filter(is_observable));
  std::ranges::sort(live_branches);
  return live_branches;
}
};     // namespace mjz::graph_ns
#endif // MJZ_SRC_GRAPH_cd_FILE_
