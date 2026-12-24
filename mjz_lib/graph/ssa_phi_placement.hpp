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
#ifndef MJZ_SRC_GRAPH_ssa_phi_placement_FILE_
#define MJZ_SRC_GRAPH_ssa_phi_placement_FILE_
#include "csr.hpp"
#include "idf.hpp"
#include "scc.hpp"
MJZ_EXPORT
//
namespace mjz::graph_ns {
template <version_t version_v = version_t{},
          class Rdf = std::span<const uintlen_t>,
          class Rvdf = std::span<const uintlen_t>,
          class Rudf = std::span<const uintlen_t>>
MJZ_CX_FN uintlen_t for_each_phi_blocks_of_var(
    const basic_forest_t<version_v, Rdf> &dominance_frontiers,
    const basic_forest_t<version_v, Rvdf> &write_blocks_of_var,
    const basic_forest_t<version_v, Rudf> &unpack_blocks_of_var,
    auto &&phi_blocks_callback) noexcept
  requires requires(uintlen_t var_index, std::span<uintlen_t> block_indices) {
    {
      phi_blocks_callback(+var_index, std::span<uintlen_t>(block_indices))
    } noexcept;
  }
{
  asserts(asserts.assume_rn, unpack_blocks_of_var.node_count() ==
                                 write_blocks_of_var.node_count());
  std::vector<uintlen_t> idf =
      std::vector<uintlen_t>(dominance_frontiers.node_count());
  uintlen_t total_pair_count{};
  auto write_rows = write_blocks_of_var.range();
  auto unpack_rows = unpack_blocks_of_var.range();
  for (uintlen_t var_index : write_blocks_of_var.node_index_range()) {
    std::span<uintlen_t> block_indices(
        idf.data(),
        calculate_iterated_dominance_frontiers_given_dominance_frontiers<
            version_v>(idf, dominance_frontiers, write_rows[var_index],
                       unpack_rows[var_index]));
    total_pair_count += block_indices.size();
    phi_blocks_callback(+var_index, std::span<uintlen_t>(block_indices));
    std::ranges::fill(block_indices, uintlen_t());
  }
  return total_pair_count;
}

template <version_t version_v = version_t{},
          class Rdf = std::span<const uintlen_t>,
          class Rvdf = std::span<const uintlen_t>,
          class Rudf = std::span<const uintlen_t>>
MJZ_CX_FN uintlen_t for_each_phi_block_of_var(
    const basic_forest_t<version_v, Rdf> &dominance_frontiers,
    const basic_forest_t<version_v, Rvdf> &write_blocks_of_var,
    const basic_forest_t<version_v, Rudf> &unpack_blocks_of_var,
    auto &&phi_block_callback) noexcept
  requires requires(uintlen_t var_index, uintlen_t block_index) {
    { phi_block_callback(+var_index, +block_index) } noexcept;
  }
{
  asserts(asserts.assume_rn, unpack_blocks_of_var.node_count() ==
                                 write_blocks_of_var.node_count());
  std::vector<uintlen_t> buf =
      std::vector<uintlen_t>(dominance_frontiers.node_count());
  uintlen_t total_pair_count{};
  auto write_rows = write_blocks_of_var.range();
  auto unpack_rows = unpack_blocks_of_var.range();
  for (uintlen_t var_index : write_blocks_of_var.node_index_range()) {
    total_pair_count +=
        calculate_iterated_dominance_frontiers_given_dominance_frontiers_callbacked<
            version_v>(buf, dominance_frontiers, write_rows[var_index],
                       unpack_rows[var_index],
                       [&](uintlen_t block_index, uintlen_t) noexcept {
                         phi_block_callback(+var_index, +block_index);
                       });
  }
  return total_pair_count;
}

template <version_t version_v = version_t{},
          class Rdf = std::span<const uintlen_t>,
          class Rvdf = std::span<const uintlen_t>,
          class Rudf = std::span<const uintlen_t>>
MJZ_CX_FN traversal_result_t<version_v> calculate_blocks_of_phis(
    const basic_forest_t<version_v, Rdf> &dominance_frontiers,
    const basic_forest_t<version_v, Rvdf> &write_blocks_of_var,
    const basic_forest_t<version_v, Rudf> &unpack_blocks_of_var) noexcept {
  asserts(asserts.assume_rn, unpack_blocks_of_var.node_count() ==
                                 write_blocks_of_var.node_count());
  uintlen_t total_node_count = dominance_frontiers.node_count();
  traversal_result_t<version_v> inv_ret{};
  inv_ret.nodes_index.reserve(write_blocks_of_var.node_count());
  inv_ret.edges.reserve(total_node_count + dominance_frontiers.edges.size());
  std::vector<uintlen_t> buf =
      std::vector<uintlen_t>(dominance_frontiers.node_count());
  auto write_rows = write_blocks_of_var.range();
  auto unpack_rows = unpack_blocks_of_var.range();
  for (uintlen_t var_index : write_blocks_of_var.node_index_range()) {
    inv_ret.nodes_index.push_back(inv_ret.edges.size());
    calculate_iterated_dominance_frontiers_given_dominance_frontiers_callbacked<
        version_v>(buf, dominance_frontiers, write_rows[var_index],
                   unpack_rows[var_index],
                   [&](uintlen_t block_index, uintlen_t) noexcept {
                     inv_ret.edges.push_back(block_index);
                   });
  }
  return inv_ret;
}

template <version_t version_v = version_t{},
          class Rdf = std::span<const uintlen_t>,
          class Rvdf = std::span<const uintlen_t>,
          class Rudf = std::span<const uintlen_t>>
MJZ_CX_FN traversal_result_t<version_v> calculate_blocks_of_phis_scc_condensed(
    const basic_forest_t<version_v, Rdf> &dominance_frontiers,
    const basic_forest_t<version_v, Rvdf> &write_blocks_of_var,
    const basic_forest_t<version_v, Rudf> &unpack_blocks_of_var) noexcept {
  asserts(asserts.assume_rn, unpack_blocks_of_var.node_count() ==
                                 write_blocks_of_var.node_count());
  uintlen_t total_node_count = dominance_frontiers.node_count();
  traversal_result_t<version_v> inv_ret{};
  inv_ret.nodes_index.reserve(write_blocks_of_var.node_count());
  inv_ret.edges.reserve(total_node_count + dominance_frontiers.edges.size());
  scc_analysis_t<version_v> dominance_frontiers_sccs =
      calculate_strongly_connected_components_canon_analysis<version_v>(
          dominance_frontiers);
  std::vector<uintlen_t> buf =
      std::vector<uintlen_t>(dominance_frontiers_sccs.dag_of_sccs.node_count());
  auto write_rows = write_blocks_of_var.range();
  auto unpack_rows = unpack_blocks_of_var.range();
  for (uintlen_t var_index : write_blocks_of_var.node_index_range()) {
    inv_ret.nodes_index.push_back(inv_ret.edges.size());
    calculate_iterated_dominance_frontiers_given_dominance_frontiers_callbacked_scc_condensed<
        version_v>(buf, dominance_frontiers_sccs, write_rows[var_index],
                   unpack_rows[var_index],
                   [&](uintlen_t scc, uintlen_t) noexcept {
                     for (uintlen_t block_index :
                          dominance_frontiers_sccs.sccs.range()[scc])
                       inv_ret.edges.push_back(block_index);
                   });
  }
  return inv_ret;
}

template <version_t version_v = version_t{},
          class Rdf = std::span<const uintlen_t>,
          class Rvdf = std::span<const uintlen_t>,
          class Rudf = std::span<const uintlen_t>>
MJZ_CX_FN traversal_result_t<version_v> calculate_phis_of_block_scc_condensed(
    const basic_forest_t<version_v, Rdf> &dominance_frontiers,
    const basic_forest_t<version_v, Rvdf> &write_blocks_of_var,
    const basic_forest_t<version_v, Rudf> &unpack_blocks_of_var) noexcept {
  return calculate_blocks_of_phis_scc_condensed<version_v>(
             dominance_frontiers, write_blocks_of_var, unpack_blocks_of_var)
      .make_inv(dominance_frontiers.node_count());
}

template <version_t version_v = version_t{},
          class Rdf = std::span<const uintlen_t>,
          class Rvdf = std::span<const uintlen_t>,
          class Rudf = std::span<const uintlen_t>>
MJZ_CX_FN traversal_result_t<version_v> calculate_phis_of_block(
    const basic_forest_t<version_v, Rdf> &dominance_frontiers,
    const basic_forest_t<version_v, Rvdf> &write_blocks_of_var,
    const basic_forest_t<version_v, Rudf> &unpack_blocks_of_var) noexcept {
  return calculate_blocks_of_phis<version_v>(
             dominance_frontiers, write_blocks_of_var, unpack_blocks_of_var)
      .make_inv(dominance_frontiers.node_count());
}

}; // namespace mjz::graph_ns

#endif // MJZ_SRC_GRAPH_ssa_phi_placement_FILE_
