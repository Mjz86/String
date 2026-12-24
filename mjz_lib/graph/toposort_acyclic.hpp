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
#ifndef MJZ_SRC_GRAPH_toposort_acyclic_FILE_
#define MJZ_SRC_GRAPH_toposort_acyclic_FILE_
#include "csr.hpp"
MJZ_EXPORT
//
namespace mjz::graph_ns {
template <version_t version_v = version_t{},
          class R = std::span<const uintlen_t>>
MJZ_CX_FN pair_t<std::vector<uintlen_t>, uintlen_t>
    calculate_acyclic_graph_topological_sort_events(
        const basic_forest_t<version_v, R> &edge_of_node_,

        auto &&edge_found_event, auto &&node_found_event,

        auto &&node_entry_event, auto &&node_exit_event,

        auto &&edge_remove_event,

        auto &&wave_entry_event, auto &&wave_exit_event

        ) noexcept
  requires requires(edge_id_t<version_v> edge_id, uintlen_t node_index,
                    uintlen_t degree_index, bool early_exit,
                    std::span<const uintlen_t> wave_que,
                    uintlen_t wave_index_sequence) {
    { early_exit == bool(node_entry_event(+node_index)) } noexcept;
    {
      early_exit == bool(node_exit_event(+node_index, bool(early_exit)))
    } noexcept;
    {
      early_exit == bool(node_found_event(+node_index, +degree_index))
    } noexcept;

    //

    { early_exit == bool(edge_remove_event(+edge_id, +degree_index)) } noexcept;

    { early_exit == bool(edge_found_event(+edge_id, +degree_index)) } noexcept;

    //
    {
      early_exit == bool(wave_entry_event(+wave_index_sequence, wave_que))
    } noexcept;
    {
      early_exit == bool(wave_exit_event(+wave_index_sequence, wave_que,
                                         bool(early_exit)))
    } noexcept;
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

template <version_t version_v = version_t{},
          class R = std::span<const uintlen_t>>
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

template <version_t version_v = version_t{},
          class R = std::span<const uintlen_t>>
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
template <version_t version_v = version_t{},
          class R = std::span<const uintlen_t>>
MJZ_CX_FN pair_t<std::vector<uintlen_t>, uintlen_t>
    calculate_acyclic_graph_topological_sort_components(
        const basic_forest_t<version_v, R> &edge_of_node_) noexcept {
  auto dummy = [](auto &&...) noexcept -> bool { return false; };
  return calculate_acyclic_graph_topological_sort_events<version_v>(
      edge_of_node_, dummy, dummy, dummy, dummy, dummy, dummy, dummy);
}

template <version_t version_v = version_t{},
          class R = std::span<const uintlen_t>>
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

}; // namespace mjz::graph_ns

#endif // MJZ_SRC_GRAPH_toposort_acyclic_FILE_
