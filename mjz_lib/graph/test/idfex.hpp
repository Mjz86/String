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

#ifndef MJZ_SRC_GRAPH_idfex_FILE_
#define MJZ_SRC_GRAPH_idfex_FILE_
#include "../csr.hpp"
#include "../dom.hpp"
#include "../idf.hpp"
#include "../scc.hpp"
#include "../ssa.hpp"

MJZ_EXPORT
//
namespace mjz::graph_ns {

template <version_t version_v, mutable_index_range_c<version_v> zero_init_ret_t,
          class R = std::span<const uintlen_t>,
          index_range_of_c<version_v> definion_range_t>
MJZ_CX_FN uintlen_t
calculate_iterated_dominance_frontiers_given_dominance_frontiers_callbacked_experiment(
    zero_init_ret_t &&zero_init_zero_out_buf,
    std::span<uintlen_t> uninit_buffer,
    const scc_analisis_t<version_v> &dominance_frontiers_scc,
    definion_range_t &&definion_range, auto &&found_idf) noexcept {
  auto dominance_frontiers_range = dominance_frontiers_scc.dag_of_sccs.range();
  uintlen_t total_node_count = dominance_frontiers_scc.dag_of_sccs.node_count();
  auto &work_que = zero_init_zero_out_buf;
  asserts(((total_node_count << 2) >> 2) == total_node_count &&
          std::ranges::size(work_que) == total_node_count);
  uintlen_t queue_count{};
  uintlen_t work_count{};
  auto deq_work = [&]() noexcept {
    std::ranges::pop_heap(uninit_buffer.subspan(0, queue_count),
                          std::ranges::greater{});
    return work_que[--work_count];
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
    work_que[work_count++] = node;
    uninit_buffer[queue_count++] = node;
    std::ranges::push_heap(uninit_buffer.subspan(0, queue_count),
                           std::ranges::greater{});
  };
  for (uintlen_t scc_member : std::forward<definion_range_t>(definion_range))
    enq_work(dominance_frontiers_scc.scc_indexies_of_node[scc_member], false);

  uintlen_t iterated_dominance_frontiers_count{};
  while (queue_count)
    for (uintlen_t node : dominance_frontiers_range[deq_work()]) {
      enq_work(node, true);
    }

  for (uintlen_t i : std::views::iota(uintlen_t(), work_count)) {
    work_que[std::exchange(work_que[i], uintlen_t()) >> 2] &= ~uintlen_t(3);
  }
  return iterated_dominance_frontiers_count;
}

template <version_t version_v, class Rdf = std::span<const uintlen_t>,
          class Rvdf = std::span<const uintlen_t>>
MJZ_CX_FN treversal_result_t<version_v> calculate_blocks_of_phis_experiment(
    const basic_forest_t<version_v, Rdf> &dominance_frontiers,
    const basic_forest_t<version_v, Rvdf> &write_blocks_of_var) noexcept {
  uintlen_t total_node_count = dominance_frontiers.node_count();
  treversal_result_t<version_v> inv_ret{};
  inv_ret.nodes_index.reserve(write_blocks_of_var.node_count());
  inv_ret.edges.reserve(total_node_count + dominance_frontiers.edges.size());
  std::vector<uintlen_t> buf =
      std::vector<uintlen_t>(2 * dominance_frontiers.node_count());
  uintlen_t total_pair_count{};
  scc_analisis_t<version_v> dominance_frontiers_sccs =
      calculate_strongly_connected_components_cacon_analisis<version_v>(
          dominance_frontiers);
  for (const auto &write_row : write_blocks_of_var.range()) {
    inv_ret.nodes_index.push_back(inv_ret.edges.size());
    total_pair_count +=
        calculate_iterated_dominance_frontiers_given_dominance_frontiers_callbacked_experiment<
            version_v>(buf,
                       std::span(buf).subspan(dominance_frontiers.node_count()),
                       dominance_frontiers_sccs, write_row,
                       [&](uintlen_t scc, uintlen_t) noexcept {
                         for (uintlen_t block_index :
                              dominance_frontiers_sccs.sccs.range()[scc])
                           inv_ret.edges.push_back(block_index);
                       });
  }
  return inv_ret;
}

template <version_t version_v, class Rdf = std::span<const uintlen_t>,
          class Rvdf = std::span<const uintlen_t>>
MJZ_CX_FN treversal_result_t<version_v> calculate_phis_of_block_experiment(
    const basic_forest_t<version_v, Rdf> &dominance_frontiers,
    const basic_forest_t<version_v, Rvdf> &write_blocks_of_var) noexcept {
  return calculate_blocks_of_phis_experiment<version_v>(dominance_frontiers,
                                                        write_blocks_of_var)
      .make_inv(dominance_frontiers.node_count());
}

}; // namespace mjz::graph_ns

#endif // MJZ_SRC_GRAPH_idfex_FILE_
