/*MIT License

Copyright (c) 2026 Mjz86

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software") to deal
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

#ifndef MJZ_SRC_GRAPH_regalloc_FILE_
#define MJZ_SRC_GRAPH_regalloc_FILE_
#include "color.hpp"

MJZ_EXPORT
//
namespace mjz::graph_ns {

template <version_t version_v>
MJZ_CX_FN pair_t<uintlen_t, uintlen_t>
assign_locations_linear_scan_compact(const auto &live_ranges,
                                     uintlen_t register_count,
                                     auto &&on_assignment) noexcept requires
    requires(uintlen_t reg_count, uintlen_t spill_count, uintlen_t source_index,
             uintlen_t location_index) {
  {
    on_assignment(+reg_count, +spill_count, +source_index, true,
                  +location_index)
  }
  noexcept;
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

template <version_t version_v>
MJZ_CX_FN treversal_result_t<version_v>
build_interference_forest(const auto &live_ranges) noexcept {
  const uintlen_t count = uintlen_t(std::ranges::size(live_ranges));
  std::vector<std::vector<uintlen_t>> rows(count);
  for (uintlen_t a : std::views::iota(uintlen_t(), count)) {
    const auto &[source_a, begin_a, span_a] = live_ranges[a];
    const basic_index_range_t<version_v> ra{.i = uintlen_t(begin_a),
                                            .n = uintlen_t(span_a)};
    for (uintlen_t b : std::views::iota(uintlen_t(), count)) {
      const auto &[source_b, begin_b, span_b] = live_ranges[b];
      const basic_index_range_t<version_v> rb{.i = uintlen_t(begin_b),
                                              .n = uintlen_t(span_b)};
      if (!ra.overlaps(rb) || a == b)
        continue;
      rows[a].push_back(b);
      rows[b].push_back(a);
    }
  }
  return make_basic_forest<version_v>(rows);
}
template <version_t version_v>
MJZ_CX_FN pair_t<uintlen_t, uintlen_t>
assign_locations_greedy_coloring(const auto &live_ranges,
                                 uintlen_t register_count,
                                 auto &&on_assignment) noexcept requires
    requires(uintlen_t reg_count, uintlen_t spill_count, uintlen_t source_index,
             uintlen_t location_index) {
  {
    on_assignment(+reg_count, +spill_count, +source_index, true,
                  +location_index)
  }
  noexcept;
}
{
  const uintlen_t count = uintlen_t(std::ranges::size(live_ranges));
  if (!count)
    return {};
  const treversal_result_t<version_v> interference =
      build_interference_forest<version_v>(live_ranges);
  auto [colors, color_count] = color_graph_greedy<version_v>(interference);
  const uintlen_t used_registers = std::min(color_count, register_count);
  uintlen_t spilled_count = color_count - used_registers;
  std::vector<basic_index_range_t<version_v>> spilled{};
  std::vector<uintlen_t> spilled_source{};
  for (uintlen_t i : std::views::iota(uintlen_t(), count)) {
    const auto &[source, begin, span] = live_ranges[i];
    if (colors[i] < register_count) {
      on_assignment(+used_registers, +spilled_count, +uintlen_t(source), true,
                    +colors[i]);
    } else {
      spilled.push_back(basic_index_range_t<version_v>{.i = uintlen_t(begin),
                                                       .n = uintlen_t(span)});
      spilled_source.push_back(uintlen_t(source));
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

};     // namespace mjz::graph_ns
#endif // MJZ_SRC_GRAPH_regalloc_FILE_
