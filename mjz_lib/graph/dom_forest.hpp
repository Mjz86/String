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
#ifndef MJZ_SRC_GRAPH_dom_forest_FILE_
#define MJZ_SRC_GRAPH_dom_forest_FILE_
#include "csr.hpp"
MJZ_EXPORT
//
namespace mjz::graph_ns {
template <version_t version_v = version_t{},
          usable_index_range_c<version_v> immediate_dominators_t>
MJZ_CX_FN basic_forest_t<version_v, std::vector<uintlen_t>>
    make_dominator_forest_given_dominators(
        immediate_dominators_t &&immediate_dominators) noexcept {
  return make_forest_given_parents_includes<version_v>(
      immediate_dominators,
      [](uintlen_t immediate_dominator, uintlen_t node) noexcept {
        return immediate_dominator != node &&
               immediate_dominator != uintlen_t(-1);
      });
}

}; // namespace mjz::graph_ns

#endif // MJZ_SRC_GRAPH_dom_forest_FILE_
