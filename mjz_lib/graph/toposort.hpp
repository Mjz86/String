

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

#ifndef MJZ_SRC_GRAPH_sequence_FILE_
#define MJZ_SRC_GRAPH_sequence_FILE_
#include "csr.hpp"

MJZ_EXPORT
//
namespace mjz::graph_ns {

template <version_t version_v, class R1 = std::span<const uintlen_t>,
          class R2 = std::span<const uintlen_t>>
MJZ_CX_AL_FN pair_t<std::vector<intlen_t>, intlen_t>
calculate_graph_sequenced_components_events(
    const basic_forest_t<version_v, R1> &scc_forest_,
    const basic_forest_t<version_v, R2> &edge_of_node_, auto &&wave_exit_event,
    auto &&wave_entry_event, auto &&scc_found_event, auto &&node_exit_event,
    auto &&node_entry_event, auto &&scc_entry_event, auto &&scc_exit_event,
    auto &&edge_remove_event, auto &&same_scc_edge_remove_event,
    auto &&null_scc_edge_remove_event, auto &&edge_found_event,
    auto &&same_scc_edge_found_event, auto &&null_scc_edge_found_event,
    auto &&null_scc_node_found_event, auto &&scc_node_found_entry_event,
    auto &&scc_node_found_exit_event) noexcept requires
    requires(edge_id_t<version_v> edge_id, uintlen_t node_index,
             uintlen_t from_scc_index, uintlen_t to_scc_index,
             uintlen_t degree_index, bool early_exit,
             std::span<const intlen_t> scc_wave_que,
             uintlen_t wave_index_sequence, bool was_self_sequencal) {
  //
  {
    early_exit ==
        bool(wave_exit_event(+wave_index_sequence, std::span(scc_wave_que),
                             bool(early_exit)))
  }
  noexcept;
  {
    early_exit ==
        bool(wave_entry_event(+wave_index_sequence, std::span(scc_wave_que)))
  }
  noexcept;

  //
  { early_exit == bool(scc_found_event(+from_scc_index, +degree_index)) }
  noexcept;
  //
  {
    early_exit ==
        bool(node_exit_event(+node_index, +from_scc_index, bool(early_exit),
                             bool(was_self_sequencal)))
  }
  noexcept;

  { early_exit == bool(node_entry_event(+node_index, +from_scc_index)) }
  noexcept;
  //
  { early_exit == bool(scc_entry_event(+from_scc_index)) }
  noexcept;
  { early_exit == bool(scc_exit_event(+from_scc_index, bool(early_exit))) }
  noexcept;
  //
  {
    early_exit == bool(edge_remove_event(+edge_id, +from_scc_index,
                                         +to_scc_index, +degree_index))
  }
  noexcept;
  { early_exit == bool(same_scc_edge_remove_event(+edge_id, +from_scc_index)) }
  noexcept;
  { early_exit == bool(null_scc_edge_remove_event(+edge_id, +from_scc_index)) }
  noexcept;
  //

  {
    early_exit == bool(edge_found_event(+edge_id, +from_scc_index,
                                        +to_scc_index, +degree_index))
  }
  noexcept;
  { early_exit == bool(same_scc_edge_found_event(+edge_id, +from_scc_index)) }
  noexcept;
  { early_exit == bool(null_scc_edge_found_event(+edge_id, +from_scc_index)) }
  noexcept;
  //
  { early_exit == bool(null_scc_node_found_event(+node_index)) }
  noexcept;
  //
  {
    early_exit == bool(scc_node_found_entry_event(+node_index, +from_scc_index))
  }
  noexcept;
  {
    early_exit == bool(scc_node_found_exit_event(+node_index, +from_scc_index,
                                                 bool(early_exit)))
  }
  noexcept;
}
{
  auto eids = edge_of_node_.edge_range();
  auto scc_forest = scc_forest_.range();
  uintlen_t total_node_count = edge_of_node_.node_count();
  uintlen_t total_scc_count = scc_forest_.node_count();
  std::vector<intlen_t> sequence_number((total_node_count + total_scc_count) *
                                        2);
  auto scc_indices_compl =
      std::span(sequence_number).subspan(total_node_count, total_node_count);
  auto wave_que =
      std::span(sequence_number).subspan(total_node_count * 2, total_scc_count);
  auto in_degree =
      std::span(sequence_number)
          .subspan(total_node_count * 2 + total_scc_count, total_scc_count);
  uintlen_t tail{};
  uintlen_t head{};
  bool early_exit{};
  uintlen_t monotonic_id_counter{};
  for (auto &&scc : scc_forest) {
    for (uintlen_t node : scc) {
      asserts(node < total_node_count);
      scc_indices_compl[node] = intlen_t(~monotonic_id_counter);
    }
    monotonic_id_counter++;
  }

  monotonic_id_counter = 0;
  for (auto &&node_eids : eids) {
    const uintlen_t node_index_ = monotonic_id_counter++;
    uintlen_t src_scc = ~uintlen_t(scc_indices_compl[node_index_]);
    if (src_scc == uintlen_t(-1)) {
      early_exit = bool(null_scc_node_found_event(+node_index_));
      if (early_exit)
        break;
      continue;
    }
    early_exit = bool(scc_node_found_entry_event(+node_index_, +src_scc));

    if (early_exit)
      break;

    for (auto edge_id : node_eids) {
      uintlen_t to_index{edge_id.to};
      asserts(to_index < total_node_count);
      uintlen_t dst_scc = ~uintlen_t(scc_indices_compl[to_index]);
      if (dst_scc == uintlen_t(-1)) {
        early_exit = bool(null_scc_edge_found_event(+edge_id, +src_scc));
        if (early_exit)
          break;
        continue;
      }
      if (src_scc == dst_scc) {
        early_exit = bool(same_scc_edge_found_event(+edge_id, +src_scc));
        if (early_exit)
          break;
        continue;
      }
      early_exit = bool(edge_found_event(+edge_id, +src_scc, +dst_scc,
                                         +uintlen_t(in_degree[dst_scc]++)));
      if (early_exit)
        break;
    }
    early_exit = bool(
        scc_node_found_exit_event(+node_index_, +src_scc, bool(early_exit)));
    if (early_exit)
      break;
  }

  for (uintlen_t i{}; !early_exit && i < in_degree.size(); i++) {
    if (!in_degree[i])
      wave_que[head++] = intlen_t(i);
    early_exit = bool(scc_found_event(+i, +uintlen_t(in_degree[i])));
    if (early_exit)
      break;
  }

  intlen_t wave_index_sequence{};
  while (!early_exit && head != tail) {
    wave_index_sequence++;
    auto sp = wave_que.subspan(tail, head - tail);

    early_exit = bool(wave_entry_event(+uintlen_t(wave_index_sequence),
                                       std::span<const intlen_t>(sp)));
    if (early_exit)
      break;

    tail = head;
    for (intlen_t si : sp) {

      uintlen_t i = uintlen_t(si);
      early_exit = bool(scc_entry_event(+i));
      if (early_exit)
        break;

      bool was_self_sequencal = std::ranges::size(scc_forest[i]) > 1;
      for (uintlen_t node : scc_forest[i]) {
        early_exit = bool(node_entry_event(+node, +i));
        if (early_exit)
          break;

        for (auto edge_id : eids[node]) {
          uintlen_t next{edge_id.to};
          asserts(next < total_node_count);
          uintlen_t dst_scc = ~uintlen_t(scc_indices_compl[next]);
          if (dst_scc == uintlen_t(-1)) {
            early_exit = bool(null_scc_edge_remove_event(+edge_id, +i));
            if (early_exit)
              break;
            continue;
          }
          if (i == dst_scc) {
            was_self_sequencal = true;
            early_exit = bool(same_scc_edge_remove_event(+edge_id, +i));
            if (early_exit)
              break;
            continue;
          }
          intlen_t deg = --in_degree[dst_scc];
          if (!deg)
            wave_que[head++] = intlen_t(dst_scc);

          early_exit =
              bool(edge_remove_event(+edge_id, +i, +dst_scc, +uintlen_t(deg)));
          if (early_exit)
            break;
        }
        sequence_number[node] =
            was_self_sequencal ? -wave_index_sequence : wave_index_sequence;
        early_exit = bool(node_exit_event(+node, +i, bool(early_exit),
                                          bool(was_self_sequencal)));
        if (early_exit)
          break;
      }

      early_exit = bool(scc_exit_event(+i, bool(early_exit)));
      if (early_exit)
        break;
    }
    early_exit =
        bool(wave_exit_event(+uintlen_t(wave_index_sequence),
                             std::span<const intlen_t>(sp), bool(early_exit)));
    if (early_exit)
      break;
  }

  std::ranges::fill(wave_que.subspan(tail, total_scc_count - tail),
                    uintlen_t(-1));
  sequence_number.resize(total_node_count * 2 + total_scc_count);
  return {std::move(sequence_number), wave_index_sequence};
}

template <version_t version_v, class R1 = std::span<const uintlen_t>,
          class R2 = std::span<const uintlen_t>>
MJZ_CX_FN pair_t<std::vector<intlen_t>, intlen_t>
calculate_graph_sequenced_components(
    const basic_forest_t<version_v, R1> &scc_forest_,
    const basic_forest_t<version_v, R2> &edge_of_node_) noexcept {
  auto dummy = [](auto &&...) noexcept -> bool { return false; };
  return calculate_graph_sequenced_components_events(
      scc_forest_, edge_of_node_, dummy, dummy, dummy, dummy, dummy, dummy,
      dummy, dummy, dummy, dummy, dummy, dummy, dummy, dummy, dummy, dummy);
}

template <version_t version_v, class R1 = std::span<const uintlen_t>,
          class R2 = std::span<const uintlen_t>>
MJZ_CX_FN tuple_t<std::vector<intlen_t>, std::vector<intlen_t>,
                  std::vector<intlen_t>, intlen_t>
calculate_graph_sequenced_components_tuple(
    const basic_forest_t<version_v, R1> &scc_forest_,
    const basic_forest_t<version_v, R2> &edge_of_node_) noexcept {
  const uintlen_t total_node_count = edge_of_node_.node_count();
  const uintlen_t total_scc_count = scc_forest_.node_count();
  auto [sequence_number, wave_count] =
      calculate_graph_sequenced_components<version_v>(scc_forest_,
                                                      edge_of_node_);
  std::vector<intlen_t> scc_indices_compl_of_node{
      sequence_number.begin() + intlen_t(total_node_count),
      sequence_number.begin() + intlen_t(total_node_count * 2)};
  std::vector<intlen_t> scc_topological_order{
      sequence_number.begin() + intlen_t(total_node_count * 2),
      sequence_number.begin() +
          intlen_t(total_node_count * 2 + total_scc_count)};
  sequence_number.resize(total_node_count);
  return {std::move(sequence_number), std::move(scc_indices_compl_of_node),
          std::move(scc_topological_order), wave_count};
}

template <version_t version_v, class R = std::span<const uintlen_t>>
MJZ_CX_FN pair_t<std::vector<uintlen_t>, uintlen_t>
calculate_acyclic_graph_topological_sort_events(
    const basic_forest_t<version_v, R> &edge_of_node_,

    auto &&edge_found_event, auto &&node_found_event,

    auto &&node_entry_event, auto &&node_exit_event,

    auto &&edge_remove_event,

    auto &&wave_entry_event, auto &&wave_exit_event

    ) noexcept requires
    requires(edge_id_t<version_v> edge_id, uintlen_t node_index,
             uintlen_t degree_index, bool early_exit,
             std::span<const uintlen_t> wave_que,
             uintlen_t wave_index_sequence) {
  { early_exit == bool(node_entry_event(+node_index)) }
  noexcept;
  { early_exit == bool(node_exit_event(+node_index, bool(early_exit))) }
  noexcept;
  { early_exit == bool(node_found_event(+node_index, +degree_index)) }
  noexcept;

  //

  { early_exit == bool(edge_remove_event(+edge_id, +degree_index)) }
  noexcept;

  { early_exit == bool(edge_found_event(+edge_id, +degree_index)) }
  noexcept;

  //
  { early_exit == bool(wave_entry_event(+wave_index_sequence, wave_que)) }
  noexcept;
  {
    early_exit ==
        bool(wave_exit_event(+wave_index_sequence, wave_que, bool(early_exit)))
  }
  noexcept;
}
{
  auto eids = edge_of_node_.edge_range();
  uintlen_t total_node_count = edge_of_node_.node_count();
  std::vector<uintlen_t> wave_que(total_node_count * 2 + 1);
  auto in_degree =
      std::span(wave_que).subspan(total_node_count + 1, total_node_count);
  uintlen_t tail{};
  uintlen_t head{};
  bool early_exit{};

  for (uintlen_t node_index{}; node_index < total_node_count; node_index++) {
    for (auto edge_id : eids[node_index]) {
      uintlen_t to_index{edge_id.to};
      asserts(to_index < total_node_count);
      early_exit = bool(edge_found_event(+edge_id, +(in_degree[to_index]++)));
      if (early_exit)
        break;
    }
    if (early_exit)
      break;
  }
  for (uintlen_t node_index{}; !early_exit && node_index < in_degree.size();
       node_index++) {
    wave_que[head] = node_index;
    uintlen_t degree_index = in_degree[node_index];
    head += !degree_index;
    early_exit = bool(node_found_event(+node_index, +degree_index));
    if (early_exit)
      break;
  }
  uintlen_t wave_index_sequence{};
  while (!early_exit && head != tail) {
    wave_index_sequence++;
    auto sp = std::span<const uintlen_t>(wave_que).subspan(tail, head - tail);
    early_exit = bool(
        wave_entry_event(+wave_index_sequence, std::span<const uintlen_t>(sp)));
    if (early_exit)
      break;
    tail = head;

    for (uintlen_t from_index : sp) {
      early_exit = bool(node_entry_event(+from_index));
      if (early_exit)
        break;
      for (auto edge_id : eids[from_index]) {
        uintlen_t to_index{edge_id.to};
        wave_que[head] = to_index;
        uintlen_t degree_edge = --in_degree[to_index];
        bool hits = !degree_edge;
        head += hits;
        early_exit = bool(edge_remove_event(+edge_id, +degree_edge));
        if (early_exit)
          break;
      }
      early_exit = bool(node_exit_event(+from_index, bool(early_exit)));
      if (early_exit)
        break;
    }
    early_exit =
        bool(wave_exit_event(+wave_index_sequence,
                             std::span<const uintlen_t>(sp), bool(early_exit)));
    if (early_exit)
      break;
  }
  // leftover cycles/blocked by cycles
  std::ranges::fill(std::span(wave_que).subspan(tail, total_node_count - tail),
                    uintlen_t(-1));
  wave_que.resize(total_node_count);
  return {std::move(wave_que), wave_index_sequence};
}

template <version_t version_v, class R = std::span<const uintlen_t>>
MJZ_CX_FN pair_t<std::vector<intlen_t>, intlen_t>
calculate_acyclic_graph_sequenced_components(
    const basic_forest_t<version_v, R> &edge_of_node_) noexcept {
  auto dummy = [](auto &&...) noexcept -> bool { return false; };
  const uintlen_t total_node_count = edge_of_node_.node_count();
  std::vector<intlen_t> sequence_number(total_node_count * 2, 0);
  intlen_t wave{};
  auto [order, wave_count] =
      calculate_acyclic_graph_topological_sort_events<version_v>(
          edge_of_node_, dummy, dummy,
          /*node_entry*/
          [&](uintlen_t i) noexcept {
            sequence_number[i] = wave;
            return false;
          },
          dummy, dummy,
          /*wave_entry*/
          [&](uintlen_t w, std::span<const uintlen_t>) noexcept {
            wave = intlen_t(w);
            return false;
          },
          dummy);
  std::ranges::copy(order,
                    sequence_number.begin() + intlen_t(total_node_count));
  return {std::move(sequence_number), intlen_t(wave_count)};
}

template <version_t version_v, class R = std::span<const uintlen_t>>
MJZ_CX_FN pair_t<std::vector<uintlen_t>, uintlen_t>
calculate_acyclic_graph_topological_sort_sequenced_components(
    const basic_forest_t<version_v, R> &edge_of_node_) noexcept {
  auto dummy = [](auto &&...) noexcept -> bool { return false; };
  const uintlen_t total_node_count = edge_of_node_.node_count();
  std::vector<uintlen_t> sequence_number(total_node_count * 2, 0);
  uintlen_t wave{};
  auto [order, wave_count] =
      calculate_acyclic_graph_topological_sort_events<version_v>(
          edge_of_node_, dummy, dummy,
          /*node_entry*/
          [&](uintlen_t i) noexcept {
            sequence_number[i] = wave;
            return false;
          },
          dummy, dummy,
          /*wave_entry*/
          [&](uintlen_t w, std::span<const uintlen_t>) noexcept {
            wave = w;
            return false;
          },
          dummy);
  std::ranges::copy(order,
                    sequence_number.begin() + intlen_t(total_node_count));
  return {std::move(sequence_number), wave_count};
}
// uintlen_t(-1) for leftover cycles/blocked by cycles
// returns the non-cycle-blocked nodes in topological order with the wave count
template <version_t version_v, class R = std::span<const uintlen_t>>
MJZ_CX_FN pair_t<std::vector<uintlen_t>, uintlen_t>
calculate_acyclic_graph_topological_sort_components(
    const basic_forest_t<version_v, R> &edge_of_node_) noexcept {
  auto dummy = [](auto &&...) noexcept -> bool { return false; };
  return calculate_acyclic_graph_topological_sort_events<version_v>(
      edge_of_node_, dummy, dummy, dummy, dummy, dummy, dummy, dummy);
}

template <version_t version_v, class R1 = std::span<const uintlen_t>,
          class R2 = std::span<const uintlen_t>>
MJZ_CX_FN
    tuple_t<traversal_result_t<version_v>, std::vector<intlen_t>, intlen_t>
    calculate_graph_topo_sequenced_components(
        const basic_forest_t<version_v, R1> &scc_forest_,
        const basic_forest_t<version_v, R2> &edge_of_node_) noexcept {
  uintlen_t total_node_count = edge_of_node_.node_count();
  uintlen_t total_scc_count = scc_forest_.node_count();
  auto [sequence_number, wave_count] =
      calculate_graph_sequenced_components(scc_forest_, edge_of_node_);
  auto scc_order =
      std::span(sequence_number).subspan(total_node_count * 2, total_scc_count);
  traversal_result_t<version_v> ordered =
      scc_forest_.transform_node_only(scc_order);
  sequence_number.resize(total_node_count);
  return {std::move(ordered), std::move(sequence_number), wave_count};
}

template <version_t version_v, class R1 = std::span<const uintlen_t>,
          class R2 = std::span<const uintlen_t>>
MJZ_CX_FN traversal_result_t<version_v> calculate_graph_topo_scc_order(
    const basic_forest_t<version_v, R1> &scc_forest_,
    const basic_forest_t<version_v, R2> &edge_of_node_) noexcept {
  auto [scc_ordered, _0, _1] =
      calculate_graph_topo_sequenced_components(scc_forest_, edge_of_node_);
  return std::move(scc_ordered);
}

template <version_t version_v, class R1 = std::span<const uintlen_t>,
          mutable_index_range_c<version_v> uninit_index_range_t>
MJZ_CX_FN void
node_to_scc_map(uninit_index_range_t &&uninit_scc_indices,
                const basic_forest_t<version_v, R1> &scc_forest_) noexcept {
  uintlen_t scc_index{};
  auto uninit_scc_indices_it = std::ranges::begin(uninit_scc_indices);
  for (auto &&scc : scc_forest_.range()) {
    for (uintlen_t node : scc) {
      *(uninit_scc_indices_it + intlen_t(node)) = scc_index;
    }
    scc_index++;
  }
}

template <version_t version_v, class R = std::span<const uintlen_t>>
MJZ_CX_FN traversal_result_t<version_v>
calculate_acyclic_graph_topological_sort_waves(
    const basic_forest_t<version_v, R> &edge_of_node_) noexcept {
  auto dummy = [](auto &&...) noexcept -> bool { return false; };
  traversal_result_t<version_v> ret{};
  ret.nodes_index.reserve(edge_of_node_.node_count());
  uintlen_t offset{};
  MJZ_UNUSED auto [order, wave_count] =
      calculate_acyclic_graph_topological_sort_events<version_v>(
          edge_of_node_, dummy, dummy, dummy, dummy, dummy,
          /*wave_entry*/
          [&](uintlen_t, std::span<const uintlen_t> sp) noexcept {
            ret.nodes_index.push_back(offset);
            offset += uintlen_t(sp.size());
            return false;
          },
          dummy);
  ret.edges = std::move(order);
  ret.edges.resize(offset);
  return ret;
}

} // namespace mjz::graph_ns
#endif // MJZ_SRC_GRAPH_toposort_FILE_