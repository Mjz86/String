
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

#ifndef MJZ_SRC_GRAPH_fold_FILE_
#define MJZ_SRC_GRAPH_fold_FILE_
#include "csr.hpp"
MJZ_EXPORT
//
namespace mjz::graph_ns {

template <version_t version_v = version_t{}>
MJZ_CX_FN traversal_result_t<version_v> calculate_equal_expression_gropus(
    uintlen_t expression_count,
    auto &&three_way_comp_expression_indexies) noexcept
  requires requires(uintlen_t lhs, uintlen_t rhs) {
    {
      std::strong_ordering(three_way_comp_expression_indexies(+lhs, +rhs))
    } noexcept;
  }
{
  traversal_result_t<version_v> ret{};
  ret.edges = make_index_vector_range<version_v>(expression_count);
  std::ranges::sort(ret.edges, [&three_way_comp_expression_indexies](
                                   uintlen_t lhs, uintlen_t rhs) noexcept {
    std::strong_ordering ord =
        std::strong_ordering(three_way_comp_expression_indexies(+lhs, +rhs));
    if (std::strong_ordering::equivalent == ord) {
      return lhs < rhs;
    }
    return ord == std::strong_ordering::less;
  });
  auto endit = ret.edges.end();
  auto begit = ret.edges.begin();
  auto iter = begit;
  while (iter != endit) {
    ret.nodes_index.push_back(uintlen_t(iter - begit));
    iter = std::ranges::find_if(
        iter, endit,
        [&three_way_comp_expression_indexies,
         first = uintlen_t(*iter)](uintlen_t i) noexcept {
          return std::strong_ordering::equivalent !=
                 std::strong_ordering(
                     three_way_comp_expression_indexies(+first, +i));
        });
  };
  return ret;
}

}; // namespace mjz::graph_ns

#endif // MJZ_SRC_GRAPH_fold_FILE_
