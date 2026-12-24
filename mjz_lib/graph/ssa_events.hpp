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
#ifndef MJZ_SRC_GRAPH_ssa_events_FILE_
#define MJZ_SRC_GRAPH_ssa_events_FILE_
#include "csr.hpp"
MJZ_EXPORT
//
namespace mjz::graph_ns {
template <version_t version_v = version_t{}>
MJZ_CX_FN traversal_result_t<version_v> calculate_pred_blocks_of_var(
    uintlen_t var_count, const auto &events_of_block, auto &&rw_pred) noexcept
  requires requires(bool read, bool write) {
    { rw_pred(read, write) } noexcept -> std::same_as<bool>;
  }
{
  return make_basic_inv_forest<version_v>(
      events_of_block |
          std::views::transform([&]<class T>(T &&events) noexcept {
            return std::forward<T>(events) |
                   std::views::filter([&](const auto &event) noexcept {
                     auto &&[source_index, var_index, reads, writes] = event;
                     return rw_pred(bool(reads), bool(writes));
                   }) |
                   std::views::transform([&](auto &&event) noexcept {
                     auto &&[source_index, var_index, reads, writes] = event;
                     return var_index;
                   });
          }),
      var_count);
}

template <version_t version_v = version_t{}>
MJZ_CX_FN traversal_result_t<version_v>
    calculate_read_blocks_of_var(uintlen_t var_count,
                                 const auto &events_of_block) noexcept {
  return calculate_pred_blocks_of_var<version_v>(
      var_count, events_of_block,
      [](bool read, bool) noexcept { return read; });
}
template <version_t version_v = version_t{}>
MJZ_CX_FN traversal_result_t<version_v>
    calculate_write_blocks_of_var(uintlen_t var_count,
                                  const auto &events_of_block) noexcept {
  return calculate_pred_blocks_of_var<version_v>(
      var_count, events_of_block,
      [](bool, bool write) noexcept { return write; });
}

template <version_t version_v = version_t{}>
MJZ_CX_FN traversal_result_t<version_v>
    calculate_noop_blocks_of_var(uintlen_t var_count,
                                 const auto &events_of_block) noexcept {
  return calculate_pred_blocks_of_var<version_v>(
      var_count, events_of_block,
      [](bool read, bool write) noexcept { return !(read || write); });
}

template <version_t version_v = version_t{}>
MJZ_CX_FN traversal_result_t<version_v> calculate_read_and_write_blocks_of_var(
    uintlen_t var_count, const auto &events_of_block) noexcept {
  return calculate_pred_blocks_of_var<version_v>(
      var_count, events_of_block,
      [](bool read, bool write) noexcept { return read && write; });
}

template <version_t version_v = version_t{}>
MJZ_CX_FN traversal_result_t<version_v> calculate_read_or_write_blocks_of_var(
    uintlen_t var_count, const auto &events_of_block) noexcept {
  return calculate_pred_blocks_of_var<version_v>(
      var_count, events_of_block,
      [](bool read, bool write) noexcept { return read || write; });
}

template <version_t version_v = version_t{}>
MJZ_CX_FN traversal_result_t<version_v> calculate_read_xor_write_blocks_of_var(
    uintlen_t var_count, const auto &events_of_block) noexcept {
  return calculate_pred_blocks_of_var<version_v>(
      var_count, events_of_block,
      [](bool read, bool write) noexcept { return read != write; });
}

}; // namespace mjz::graph_ns

#endif // MJZ_SRC_GRAPH_ssa_events_FILE_
