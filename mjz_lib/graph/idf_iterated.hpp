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
#ifndef MJZ_SRC_GRAPH_idf_iterated_FILE_
#define MJZ_SRC_GRAPH_idf_iterated_FILE_
#include "csr.hpp"
#include "scc.hpp"
MJZ_EXPORT
//
namespace mjz::graph_ns {
template <
    version_t version_v = version_t{},
    mutable_index_range_c<version_v> zero_init_ret_t,
    class R = std::span<const uintlen_t>,
    index_range_of_c<version_v> definition_range_t,
    index_range_of_c<version_v> unpack_range_t = std::span<const uintlen_t>>
MJZ_CX_FN
    uintlen_t calculate_iterated_dominance_frontiers_given_dominance_frontiers(
        zero_init_ret_t &&zero_init_arg_ret_zero_append,
        const basic_forest_t<version_v, R> &dominance_frontiers_forest,
        definition_range_t &&definition_range,
        unpack_range_t &&unpack_range = unpack_range_t{}) noexcept {
  auto dominance_frontiers_range = dominance_frontiers_forest.range();
  uintlen_t total_node_count = dominance_frontiers_forest.node_count();
  auto &work_que = zero_init_arg_ret_zero_append;
  asserts(((total_node_count << 2) >> 2) == total_node_count &&
          std::ranges::size(work_que) == total_node_count);
  uintlen_t work_head{};
  uintlen_t work_tail{};
  uintlen_t iterated_dominance_frontiers_count{};
  auto deq_work = [&]() noexcept { return work_que[work_head++] >> 2; };
  auto enq_work = [&](uintlen_t node, bool incl) noexcept {
    if (!(node < total_node_count))
      return;
    if (incl)
      work_que[node] |= 2;
    if (work_que[node] & 1)
      return;
    work_que[node] |= 1;
    work_que[work_tail++] |= node << 2;
  };
  for (uintlen_t node : std::forward<definition_range_t>(definition_range))
    enq_work(node, false);
  for (uintlen_t node : std::forward<unpack_range_t>(unpack_range))
    enq_work(node, true);
  while (work_head < work_tail)
    for (uintlen_t node : dominance_frontiers_range[deq_work()])
      enq_work(node, true);

  // canonicalized (sorted)
  for (uintlen_t i : std::views::iota(uintlen_t(), total_node_count)) {
    if (std::exchange(work_que[i], uintlen_t()) & 2)
      work_que[iterated_dominance_frontiers_count++] = i;
  }
  return iterated_dominance_frontiers_count;
}

template <version_t version_v = version_t{},
          mutable_index_range_c<version_v> zero_init_ret_t,
          class R = std::span<const uintlen_t>,
          index_range_of_c<version_v> definition_range_t,
          index_range_of_c<version_v> unpack_range_t>
MJZ_CX_FN uintlen_t
    calculate_iterated_dominance_frontiers_given_dominance_frontiers_callbacked(
        zero_init_ret_t &&zero_init_zero_out_buf,
        const basic_forest_t<version_v, R> &dominance_frontiers_forest,
        definition_range_t &&definition_range, unpack_range_t &&unpack_range,
        auto &&found_idf) noexcept {
  auto dominance_frontiers_range = dominance_frontiers_forest.range();
  uintlen_t total_node_count = dominance_frontiers_forest.node_count();
  auto &work_que = zero_init_zero_out_buf;
  asserts(((total_node_count << 2) >> 2) == total_node_count &&
          std::ranges::size(work_que) == total_node_count);
  uintlen_t work_head{};
  uintlen_t work_tail{};
  uintlen_t iterated_dominance_frontiers_count{};
  auto deq_work = [&]() noexcept { return work_que[work_head++] >> 2; };
  auto enq_work = [&](uintlen_t node, bool incl) noexcept {
    if (!(node < total_node_count))
      return;
    uintlen_t &wqn_ref = work_que[node];
    if (wqn_ref & 2)
      return;
    if (incl) {
      found_idf(+node, iterated_dominance_frontiers_count++);
      wqn_ref |= 2;
    }
    if (wqn_ref & 1)
      return;
    wqn_ref |= 1;
    work_que[work_tail++] |= node << 2;
  };
  for (uintlen_t node : std::forward<definition_range_t>(definition_range))
    enq_work(node, false);
  for (uintlen_t node : std::forward<unpack_range_t>(unpack_range))
    enq_work(node, true);
  while (work_head < work_tail)
    for (uintlen_t node : dominance_frontiers_range[deq_work()])
      enq_work(node, true);

  for (uintlen_t i : std::views::iota(uintlen_t(), work_tail)) {
    work_que[std::exchange(work_que[i], uintlen_t()) >> 2] &= ~uintlen_t(3);
  }
  return iterated_dominance_frontiers_count;
}

template <version_t version_v = version_t{},
          mutable_index_range_c<version_v> zero_init_ret_t,
          class R = std::span<const uintlen_t>,
          index_range_of_c<version_v> definition_range_t,
          index_range_of_c<version_v> unpack_range_t>
MJZ_CX_FN uintlen_t
    calculate_iterated_dominance_frontiers_given_dominance_frontiers_callbacked_scc_condensed(
        zero_init_ret_t &&zero_init_zero_out_buf,
        const scc_analysis_t<version_v> &dominance_frontiers_scc,
        definition_range_t &&definition_range, unpack_range_t &&unpack_range,
        auto &&found_idf) noexcept {
  auto dominance_frontiers_range = dominance_frontiers_scc.dag_of_sccs.range();
  uintlen_t total_node_count = dominance_frontiers_scc.dag_of_sccs.node_count();
  auto &work_que = zero_init_zero_out_buf;
  asserts(((total_node_count << 2) >> 2) == total_node_count &&
          std::ranges::size(work_que) >= total_node_count);
  uintlen_t work_head{};
  uintlen_t work_tail{};
  uintlen_t iterated_dominance_frontiers_count{};
  auto deq_work = [&]() noexcept {
    return zero_init_zero_out_buf[work_head++] >> 2;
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
    work_que[node] |= 1;
    work_que[work_tail++] |= node << 2;
  };
  for (uintlen_t scc_member :
       std::forward<definition_range_t>(definition_range))
    if (scc_member < dominance_frontiers_scc.scc_indices_of_node.size())
      enq_work(dominance_frontiers_scc.scc_indices_of_node[scc_member], false);

  for (uintlen_t scc_member : std::forward<unpack_range_t>(unpack_range))
    if (scc_member < dominance_frontiers_scc.scc_indices_of_node.size())
      enq_work(dominance_frontiers_scc.scc_indices_of_node[scc_member], true);

  while (work_head < work_tail)
    for (uintlen_t node : dominance_frontiers_range[deq_work()])
      enq_work(node, true);

  for (uintlen_t i : std::views::iota(uintlen_t(), work_tail)) {
    work_que[std::exchange(work_que[i], uintlen_t()) >> 2] &= ~uintlen_t(3);
  }
  return iterated_dominance_frontiers_count;
}

template <
    version_t version_v = version_t{}, class R = std::span<const uintlen_t>,
    index_range_of_c<version_v> definition_range_t,
    index_range_of_c<version_v> unpack_range_t = std::span<const uintlen_t>>
MJZ_CX_FN std::vector<uintlen_t>
    calculate_iterated_dominance_frontiers_given_dominance_frontiers(
        const basic_forest_t<version_v, R> &dominance_frontiers_forest,
        definition_range_t &&definition_range,
        unpack_range_t &&unpack_range = unpack_range_t{}) noexcept {
  std::vector<uintlen_t> ret =
      std::vector<uintlen_t>(dominance_frontiers_forest.node_count());
  ret.resize(calculate_iterated_dominance_frontiers_given_dominance_frontiers<
             version_v>(ret, dominance_frontiers_forest,
                        std::forward<definition_range_t>(definition_range),
                        std::forward<unpack_range_t>(unpack_range)));
  return ret;
}

template <version_t version_v = version_t{},
          mutable_index_range_c<version_v> zero_init_ret_t,
          class R = std::span<const uintlen_t>,
          index_range_of_c<version_v> definition_range_t>
MJZ_CX_FN uintlen_t
    calculate_iterated_dominance_frontiers_given_dominance_frontiers_callbacked(
        zero_init_ret_t &&zero_init_zero_out_buf,
        const basic_forest_t<version_v, R> &dominance_frontiers_forest,
        definition_range_t &&definition_range, auto &&found_idf) noexcept {
  return calculate_iterated_dominance_frontiers_given_dominance_frontiers_callbacked<
      version_v>(std::forward<zero_init_ret_t>(zero_init_zero_out_buf),
                 dominance_frontiers_forest,
                 std::forward<definition_range_t>(definition_range),
                 std::span<const uintlen_t>{},
                 std::forward<decltype(found_idf)>(found_idf));
}

template <version_t version_v = version_t{},
          mutable_index_range_c<version_v> zero_init_ret_t,
          class R = std::span<const uintlen_t>,
          index_range_of_c<version_v> definition_range_t>
MJZ_CX_FN uintlen_t
    calculate_iterated_dominance_frontiers_given_dominance_frontiers_callbacked_scc_condensed(
        zero_init_ret_t &&zero_init_zero_out_buf,
        const scc_analysis_t<version_v> &dominance_frontiers_scc,
        definition_range_t &&definition_range, auto &&found_idf) noexcept {
  return calculate_iterated_dominance_frontiers_given_dominance_frontiers_callbacked_scc_condensed<
      version_v>(std::forward<zero_init_ret_t>(zero_init_zero_out_buf),
                 dominance_frontiers_scc,
                 std::forward<definition_range_t>(definition_range),
                 std::span<const uintlen_t>{},
                 std::forward<decltype(found_idf)>(found_idf));
}

}; // namespace mjz::graph_ns

#endif // MJZ_SRC_GRAPH_idf_iterated_FILE_
