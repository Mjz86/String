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
#ifndef MJZ_SRC_GRAPH_ssa_live_FILE_
#define MJZ_SRC_GRAPH_ssa_live_FILE_
#include "csr.hpp"
#include "idf.hpp"
MJZ_EXPORT
//
namespace mjz::graph_ns {
template <
    version_t version_v = version_t{}, class R = std::span<const uintlen_t>,
    usable_index_range_c<version_v> root_sites_t = std::span<const uintlen_t>>
MJZ_CX_FN std::vector<uintlen_t> calculate_live_defs(
    const graph_ns::basic_forest_t<version_v, R> &args_of_def,
    const root_sites_t &root_defs) noexcept {
  return calculate_iterated_dominance_frontiers_given_dominance_frontiers<
      version_v>(args_of_def, std::span<const uintlen_t>{}, root_defs);
}

}; // namespace mjz::graph_ns

#endif // MJZ_SRC_GRAPH_ssa_live_FILE_
