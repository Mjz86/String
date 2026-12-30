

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
#ifndef MJZ_SRC_GRAPH_ssa_phi_info_FILE_
#define MJZ_SRC_GRAPH_ssa_phi_info_FILE_
#include "csr.hpp"
MJZ_EXPORT
//
namespace mjz::graph_ns {
template <version_t version_v = version_t{},
          class Rpr = std::span<const uintlen_t>,
          class Rph = std::span<const uintlen_t>>
MJZ_CX_FN traversal_result_t<version_v> make_phi_user_of_source(
    const basic_forest_t<version_v, Rpr> &preds_of_block,
    const basic_forest_t<version_v, Rph> &phis_of_block,
    uintlen_t total_source_count, auto &&phi_operand_source_of) noexcept
  requires requires(edge_id_t<version_v> phi, edge_id_t<version_v> pred) {
    { uintlen_t(phi_operand_source_of(+phi, pred)) } noexcept;
  }
{
  auto view_source_of_phi_user =
      phis_of_block.joined_edge_range() |
      std::views::transform([&](edge_id_t<version_v> phi) noexcept {
        return preds_of_block.get_edge_of(phi.from) |
               std::views::transform([&phi_operand_source_of,
                                      phi](edge_id_t<version_v> pred) noexcept {
                 return uintlen_t(phi_operand_source_of(+phi, +pred));
               });
      });
  return make_basic_inv_forest<version_v>(view_source_of_phi_user,
                                          total_source_count);
};

}; // namespace mjz::graph_ns
#endif // MJZ_SRC_GRAPH_ssa_phi_info_FILE_