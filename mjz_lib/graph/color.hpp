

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

#ifndef MJZ_SRC_GRAPH_color_FILE_
#define MJZ_SRC_GRAPH_color_FILE_
#include "csr.hpp"
#include "optimize.hpp"

MJZ_EXPORT
//
namespace mjz::graph_ns {

template <version_t version_v = version_t{}, class T,
          usable_index_range_c<version_v> R>
MJZ_CX_FN pair_t<std::vector<uintlen_t>, uintlen_t> color_graph_greedy_by_order(
    const basic_forest_t<version_v, T> &undirected_graph, R &&order) noexcept {
  uintlen_t color_count{};
  auto adjs = undirected_graph.range();
  uintlen_t sz = undirected_graph.node_count();
  std::vector<uintlen_t> graph_color(sz, uintlen_t(-1));
  for (uintlen_t i : std::forward<R>(order)) {
    uintlen_t selected_color{color_count};
    for (uintlen_t j : adjs[i]) {
      if ((graph_color[j] | 1) == uintlen_t(-1))
        continue;
      graph_color[graph_color[j] >> 1] &= ~uintlen_t(1);
    }

    for (uintlen_t j{}; j < color_count; j++) {
      if (!(graph_color[j] & 1))
        continue;
      selected_color = j;
      break;
    }
    for (uintlen_t j : adjs[i]) {
      if ((graph_color[j] | 1) == uintlen_t(-1))
        continue;
      graph_color[graph_color[j] >> 1] |= uintlen_t(1);
    }
    graph_color[i] = (selected_color << 1) | 1;
    color_count = std::max(color_count, selected_color + 1);
  }
  for (uintlen_t &c : graph_color)
    c = uintlen_t(intlen_t(c) >> 1);
  return {graph_color, color_count};
}

template <version_t version_v = version_t{}, class T>
MJZ_CX_FN pair_t<std::vector<uintlen_t>, uintlen_t> color_graph_greedy(
    const basic_forest_t<version_v, T> &undirected_graph) noexcept {
  return color_graph_greedy_by_order(
      undirected_graph,
      std::views::iota(uintlen_t(0), undirected_graph.node_count()));
}

template <
    version_t version_v = version_t{}, bool packed_keys = false,
    usable_type_range_c<basic_index_range_t<version_v>, version_v> timelines_t>
MJZ_CX_FN pair_t<std::vector<uintlen_t>, uintlen_t>
    color_timeline(const timelines_t &timelines) noexcept {
  const uintlen_t tsize{std::ranges::size(timelines)};
  // empty timelines get colored with  uintlen_t(-1)
  std::vector<uintlen_t> ret(tsize * 4, uintlen_t(-1));
  uintlen_t bump_alloc_ptr{tsize};
  auto alloc_ptr_fn_ = [&](uintlen_t sz) noexcept {
    bump_alloc_ptr += sz;
    asserts(bump_alloc_ptr <= ret.size());
    return std::span(ret).subspan(bump_alloc_ptr - sz, sz);
  };
  auto free_list = alloc_ptr_fn_(tsize);
  auto intersected_time = alloc_ptr_fn_(tsize * 2);
  uintlen_t color_count{};
  uintlen_t free_list_ptr{};
  uintlen_t intersected_time_ptr{};
  const auto timelines_begin_ = std::ranges::begin(timelines);
  const auto timeline_of_ = [&](uintlen_t i_) noexcept {
    return basic_index_range_t<version_v>(*(timelines_begin_ + intlen_t(i_)));
  };
  if constexpr (!packed_keys) {
    for (uintlen_t i{}; i < tsize; i++) {
      if (!timeline_of_(i).n)
        continue;
      intersected_time[intersected_time_ptr++] = (i << 1) | 1;
      intersected_time[intersected_time_ptr++] = (i << 1);
    }
  } else {
    for (uintlen_t i{}; i < tsize; i++) {
      auto bir = timeline_of_(i);
      if (!bir.n)
        continue;
      auto [begi, endi] = bir.bounds();
      asserts(asserts.assume_rn, endi < (uintlen_t(1) << 31));
      asserts(asserts.assume_rn, uint32_t(i) == i);
      intersected_time[intersected_time_ptr++] =
          (begi << 33) | (uintlen_t(1) << 32) | i;
      intersected_time[intersected_time_ptr++] = (endi << 33) | i;
    }
    static_assert(!packed_keys || sizeof(uintlen_t) >= 8);
  }

  auto intersected_time_slice =
      intersected_time.subspan(uintlen_t(), intersected_time_ptr);
  if constexpr (packed_keys) {
    std::ranges::sort(intersected_time_slice);
  } else {
    std::ranges::sort(
        intersected_time_slice, std::ranges::less{}, [&](uintlen_t i) noexcept {
          auto [begi, endi] = timeline_of_(i >> 1).bounds();
          return (i & 1) ? pair_t{begi * 2 + 1, i} : pair_t{endi * 2, i};
        });
  }
  for (uintlen_t index_and_bit : intersected_time_slice) {
    uintlen_t index = index_and_bit >> 1;
    bool is_end = !(index_and_bit & 1);
    if constexpr (packed_keys) {
      index = uint32_t(index_and_bit);
      is_end = !(index_and_bit & (uintlen_t(1) << 32));
    }
    if (is_end) {
      free_list[free_list_ptr++] = ret[index];
      continue;
    }
    free_list[free_list_ptr] = color_count;
    color_count += !free_list_ptr;
    free_list_ptr += !free_list_ptr;
    ret[index] = free_list[--free_list_ptr];
  }
  ret.resize(tsize);
  return {std::move(ret), color_count};
}

template <version_t version_v = version_t{}, class T>
MJZ_CX_FN pair_t<std::vector<uintlen_t>, uintlen_t> color_chordal_graph(
    const basic_forest_t<version_v, T> &undirected_graph) noexcept {
  return color_graph_greedy_by_order(
      undirected_graph,
      optimize_maximum_cardinality_search_ordering(undirected_graph));
}

template <version_t version_v = version_t{}>
MJZ_CX_FN pair_t<uintlen_t, uintlen_t>
    assign_locations_linear_scan(const auto &live_ranges,
                                 uintlen_t register_count,
                                 auto &&on_assignment) noexcept
  requires requires(uintlen_t reg_count, uintlen_t spill_count,
                    uintlen_t source_index, uintlen_t location_index) {
    {
      on_assignment(+reg_count, +spill_count, +source_index, true,
                    +location_index)
    } noexcept;
  }
{
  auto timelines =
      live_ranges | std::views::transform([](auto &&live_range) noexcept {
        const auto &[source, i, n] = live_range;
        return basic_index_range_t<version_v>{.i = uintlen_t(i),
                                              .n = uintlen_t(n)};
      });

  auto sources =
      live_ranges | std::views::transform([](auto &&live_range) noexcept {
        const auto &[source, i, n] = live_range;
        return uintlen_t(source);
      });
  auto [colors, color_count] = color_timeline<version_v>(timelines);
  uintlen_t reg_count = std::min(color_count, register_count);
  uintlen_t spill_count = color_count - reg_count;
  const auto sources_begin_ = std::ranges::begin(sources);
  for (uintlen_t i = 0; i < colors.size(); ++i) {
    const uintlen_t source_ = uintlen_t(*(sources_begin_ + intlen_t(i)));
    if (colors[i] < register_count) {
      on_assignment(+reg_count, +spill_count, +source_, true, +colors[i]);
    } else {
      on_assignment(+reg_count, +spill_count, +source_, false,
                    colors[i] - register_count);
    }
  }
  return {reg_count, spill_count};
}

template <version_t version_v = version_t{}>
MJZ_CX_FN pair_t<uintlen_t, uintlen_t>
    assign_locations_linear_scan_compact(const auto &live_ranges,
                                         uintlen_t register_count,
                                         auto &&on_assignment) noexcept
  requires requires(uintlen_t reg_count, uintlen_t spill_count,
                    uintlen_t source_index, uintlen_t location_index) {
    {
      on_assignment(+reg_count, +spill_count, +source_index, true,
                    +location_index)
    } noexcept;
  }
{
  auto timelines =
      live_ranges | std::views::transform([](auto &&live_range) noexcept {
        const auto &[source, begin, span] = live_range;
        return basic_index_range_t<version_v>{.i = uintlen_t(begin),
                                              .n = uintlen_t(span)};
      });
  auto sources =
      live_ranges | std::views::transform([](auto &&live_range) noexcept {
        const auto &[source, begin, span] = live_range;
        return uintlen_t(source);
      });
  auto [colors, color_count] = color_timeline<version_v>(timelines);
  const uintlen_t used_registers = std::min(color_count, register_count);
  uintlen_t spilled_count = color_count - used_registers;
  std::vector<basic_index_range_t<version_v>> spilled{};
  std::vector<uintlen_t> spilled_source{};
  const auto sources_begin_ = std::ranges::begin(sources);
  const auto timelines_begin_ = std::ranges::begin(timelines);
  for (uintlen_t i : std::views::iota(
           uintlen_t(), uintlen_t(std::ranges::size(live_ranges)))) {
    const uintlen_t source_ = uintlen_t(*(sources_begin_ + intlen_t(i)));
    if (colors[i] < register_count) {
      on_assignment(+used_registers, +spilled_count, +source_, true,
                    +colors[i]);
    } else {
      spilled.push_back(*(timelines_begin_ + intlen_t(i)));
      spilled_source.push_back(source_);
    }
  }
  if (!spilled.empty()) {
    auto [slot_colors, slot_count] = color_timeline<version_v>(spilled);
    for (uintlen_t i : std::views::iota(uintlen_t(), uintlen_t(spilled.size())))
      on_assignment(+used_registers, +spilled_count, +spilled_source[i], false,
                    +slot_colors[i]);
    std::ignore = slot_count;
  }
  return {used_registers, spilled_count};
}

template <version_t version_v = version_t{}>
MJZ_CX_FN traversal_result_t<version_v>
    build_interference_undirected_graph(const uintlen_t node_count,
                                        auto &&has_interference) noexcept
  requires requires(uintlen_t var_a, uintlen_t var_b) {
    {
      bool(has_interference(var_a, var_b)) ==
          bool(has_interference(var_b, var_a))
    } noexcept;
  }
{
  auto indices = std::views::iota(uintlen_t(), node_count);
  return make_basic_undirect_forest_from_directed<version_v>(
      indices | std::views::transform([&](uintlen_t a_) noexcept {
        return indices | std::views::transform([a_](uintlen_t b_) noexcept {
                 return pair_t{a_, b_};
               }) |
               std::views::filter([&has_interference](auto a_b) noexcept {
                 auto [a, b] = a_b;
                 return a < b && bool(has_interference(+a, +b));
               }) |
               std::views::transform([](auto a_b) noexcept {
                 auto [a, b] = a_b;
                 return b;
               });
      }));
}
}; // namespace mjz::graph_ns
#endif // MJZ_SRC_GRAPH_color_FILE_