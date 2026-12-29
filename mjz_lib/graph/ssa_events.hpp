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
template <class events_of_block_t>
using event_type_t_impl = std::ranges::range_value_t<
    std::ranges::range_value_t<const events_of_block_t &>>;

template <version_t version_v = version_t{}>
MJZ_CX_FN traversal_result_t<version_v>
    calculate_pred_blocks_of_var(uintlen_t var_count, auto &&events_of_block,
                                 auto &&rw_pred) noexcept
  requires requires(bool read, bool write) {
    { rw_pred(read, write) } noexcept -> std::same_as<bool>;
  }
{
  return make_basic_inv_forest<version_v>(
      events_of_block |
          std::views::transform([&]<class T>(T &&events) noexcept {
            return std::forward<T>(events) |
                   std::views::filter([&](auto &&event) noexcept {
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
                                 auto &&events_of_block) noexcept {
  return calculate_pred_blocks_of_var<version_v>(
      var_count, events_of_block,
      [](bool read, bool) noexcept { return read; });
}
template <version_t version_v = version_t{}>
MJZ_CX_FN traversal_result_t<version_v>
    calculate_write_blocks_of_var(uintlen_t var_count,
                                  auto &&events_of_block) noexcept {
  return calculate_pred_blocks_of_var<version_v>(
      var_count, events_of_block,
      [](bool, bool write) noexcept { return write; });
}

template <version_t version_v = version_t{}>
MJZ_CX_FN traversal_result_t<version_v>
    calculate_noop_blocks_of_var(uintlen_t var_count,
                                 auto &&events_of_block) noexcept {
  return calculate_pred_blocks_of_var<version_v>(
      var_count, events_of_block,
      [](bool read, bool write) noexcept { return !(read || write); });
}

template <version_t version_v = version_t{}>
MJZ_CX_FN traversal_result_t<version_v>
    calculate_read_and_write_blocks_of_var(uintlen_t var_count,
                                           auto &&events_of_block) noexcept {
  return calculate_pred_blocks_of_var<version_v>(
      var_count, events_of_block,
      [](bool read, bool write) noexcept { return read && write; });
}

template <version_t version_v = version_t{}>
MJZ_CX_FN traversal_result_t<version_v>
    calculate_read_or_write_blocks_of_var(uintlen_t var_count,
                                          auto &&events_of_block) noexcept {
  return calculate_pred_blocks_of_var<version_v>(
      var_count, events_of_block,
      [](bool read, bool write) noexcept { return read || write; });
}

template <version_t version_v = version_t{}>
MJZ_CX_FN traversal_result_t<version_v>
    calculate_read_xor_write_blocks_of_var(uintlen_t var_count,
                                           auto &&events_of_block) noexcept {
  return calculate_pred_blocks_of_var<version_v>(
      var_count, events_of_block,
      [](bool read, bool write) noexcept { return read != write; });
}

template <version_t version_v = version_t{}>
struct for_each_event_of_block_result_t {
  uintlen_t count_old_block{};
  uintlen_t count_new_block{};
  uintlen_t count_old_events{};
  uintlen_t count_new_events{};
};
template <version_t version_v = version_t{}, class events_of_block_t>
MJZ_CX_AL_FN for_each_event_of_block_result_t<version_v>
    for_each_event_of_block(const events_of_block_t &events_of_block,
                            auto &&keep_block_call,
                            auto &&keep_event_call) noexcept
  requires requires(event_type_t_impl<events_of_block_t> &&event,
                    uintlen_t event_in_block_index, uintlen_t event_old_block,
                    uintlen_t event_new_block, uintlen_t event_old_offset,
                    uintlen_t event_new_offset) {
    { bool(keep_block_call(+event_old_block, +event_new_block)) } noexcept;
    {
      bool(keep_event_call(
          std::forward<event_type_t_impl<events_of_block_t>>(event),
          +event_in_block_index, +event_old_block, +event_new_block,
          +event_old_offset, +event_new_offset))
    } noexcept;
  }
{
  for_each_event_of_block_result_t<version_v> ret{};
  auto &[event_old_block, event_new_block, event_old_offset, event_new_offset] =
      ret;
  for (auto &&events : events_of_block) {
    const bool keep_blk =
        bool(keep_block_call(+event_old_block, +event_new_block));
    uintlen_t event_in_block_index{};
    for (auto &&event : events) {
      if (keep_blk &&
          bool(keep_event_call(std::forward<decltype(event)>(event),
                               +event_in_block_index, +event_old_block,
                               +event_new_block, +event_old_offset,
                               +event_new_offset))) {
        event_new_offset++;
      }
      event_old_offset++;
      event_in_block_index++;
    }
    event_new_block += uintlen_t(keep_blk);
    event_old_block++;
  }
  return ret;
}

template <version_t version_v = version_t{}, class events_of_block_t>
MJZ_CX_FN for_each_event_of_block_result_t<version_v>
    make_new_source_of_event_counts(const events_of_block_t &events_of_block,
                                    auto &&keep_block_callback,
                                    auto &get_source_of_event) noexcept
  requires requires(event_type_t_impl<events_of_block_t> &&event,
                    uintlen_t event_in_block_index, uintlen_t event_old_block,
                    uintlen_t event_new_block, uintlen_t event_old_offset,
                    uintlen_t event_new_offset) {
    { bool(keep_block_callback(+event_old_block, +event_new_block)) } noexcept;
    {
      uintlen_t(get_source_of_event(event, +event_in_block_index,
                                    +event_old_block, +event_new_block,
                                    +event_old_offset, +event_new_offset))
    } noexcept;
  }
{
  return for_each_event_of_block<version_v>(
      events_of_block, keep_block_callback,
      [&get_source_of_event](auto &&...args) noexcept {
        return uintlen_t(-1) != get_source_of_event(args...);
      });
}

template <version_t version_v = version_t{}, class events_of_block_t>
MJZ_CX_FN for_each_event_of_block_result_t<version_v>
    make_new_source_of_event_out(traversal_result_t<version_v> &ret,
                                 const events_of_block_t &events_of_block,
                                 auto &&keep_block_callback,
                                 auto &get_source_of_event) noexcept
  requires requires(event_type_t_impl<events_of_block_t> &&event,
                    uintlen_t event_in_block_index, uintlen_t event_old_block,
                    uintlen_t event_new_block, uintlen_t event_old_offset,
                    uintlen_t event_new_offset) {
    { bool(keep_block_callback(+event_old_block, +event_new_block)) } noexcept;
    {
      uintlen_t(get_source_of_event(event, +event_in_block_index,
                                    +event_old_block, +event_new_block,
                                    +event_old_offset, +event_new_offset))
    } noexcept;
  }
{
  return for_each_event_of_block<version_v>(
      events_of_block,
      [&](auto &&...args) noexcept {
        if (!bool(keep_block_callback(args...)))
          return false;
        ret.nodes_index.push_back(ret.edges.size());
        return true;
      },
      [&](auto &&...args) noexcept {
        uintlen_t src = get_source_of_event(args...);
        if (uintlen_t(-1) == src)
          return false;
        ret.edges.push_back(src);
        return true;
      });
}

template <version_t version_v = version_t{}, class events_of_block_t>
MJZ_CX_FN pair_t<traversal_result_t<version_v>,
                 for_each_event_of_block_result_t<version_v>>
    make_new_source_of_event_pass(const events_of_block_t &events_of_block,
                                  auto &&keep_block_callback,
                                  auto &get_source_of_event) noexcept
  requires requires(event_type_t_impl<events_of_block_t> &&event,
                    uintlen_t event_in_block_index, uintlen_t event_old_block,
                    uintlen_t event_new_block, uintlen_t event_old_offset,
                    uintlen_t event_new_offset) {
    { bool(keep_block_callback(+event_old_block, +event_new_block)) } noexcept;
    {
      uintlen_t(get_source_of_event(event, +event_in_block_index,
                                    +event_old_block, +event_new_block,
                                    +event_old_offset, +event_new_offset))
    } noexcept;
  }
{
  traversal_result_t<version_v> ret{};
  auto cnt = make_new_source_of_event_out<version_v>(
      ret, events_of_block, keep_block_callback, get_source_of_event);
  return {std::move(ret), std::move(cnt)};
}

template <version_t version_v = version_t{}, class events_of_block_t>
MJZ_CX_FN pair_t<traversal_result_t<version_v>,
                 for_each_event_of_block_result_t<version_v>>
    make_new_source_of_event(const events_of_block_t &events_of_block,
                             auto &&keep_block_callback,
                             auto &get_source_of_event) noexcept
  requires requires(event_type_t_impl<events_of_block_t> &&event,
                    uintlen_t event_in_block_index, uintlen_t event_old_block,
                    uintlen_t event_new_block, uintlen_t event_old_offset,
                    uintlen_t event_new_offset) {
    { bool(keep_block_callback(+event_old_block, +event_new_block)) } noexcept;
    {
      uintlen_t(get_source_of_event(event, +event_in_block_index,
                                    +event_old_block, +event_new_block,
                                    +event_old_offset, +event_new_offset))
    } noexcept;
  }
{
  auto cnt = make_new_source_of_event_counts<version_v>(
      events_of_block, keep_block_callback, get_source_of_event);
  traversal_result_t<version_v> ret{};
  ret.nodes_index.reserve(cnt.count_new_block);
  ret.edges.reserve(cnt.count_new_events);
  make_new_source_of_event_out<version_v>(
      ret, events_of_block, keep_block_callback, get_source_of_event);
  return {std::move(ret), std::move(cnt)};
}

template <version_t version_v = version_t{}>
MJZ_CX_FN traversal_result_t<version_v>
    make_block_to_events_to_block_mapping(auto &&events_of_block) noexcept {
  auto [node_count, edge_count] =
      basic_forest_sizes<version_v>(events_of_block);
  traversal_result_t<version_v> ret{};
  ret.nodes_index.resize(node_count);
  ret.edges.resize(edge_count);
  node_count = edge_count = 0;
  for (auto &&range : events_of_block) {
    ret.nodes_index[node_count] = edge_count;
    uintlen_t cnt = uintlen_t(std::ranges::distance(range));
    while (cnt) {
      ret.edges[edge_count++] = node_count;
      cnt--;
    };
    node_count++;
  }
  return ret;
};

template <version_t version_v = version_t{},
          class R = std::span<const uintlen_t>>
MJZ_CX_FN traversal_result_t<version_v> make_events_of_identity(
    const basic_forest_t<version_v, R> &block_to_events_to_block_mapping,
    uintlen_t total_identity_count, auto &&identity_of_event) noexcept
  requires requires(uintlen_t identity_index, uintlen_t block_index,
                    uintlen_t event_index) {
    {
      identity_index == uintlen_t(identity_of_event(+block_index, +event_index))
    } noexcept;
  }
{
  return make_basic_inv_forest<version_v>(
      block_to_events_to_block_mapping.edge_index_range() |
          std::views::transform([&](uintlen_t edge_index) noexcept {
            const uintlen_t block =
                block_to_events_to_block_mapping.get_edge_to(edge_index);
            const uintlen_t event_index =
                edge_index -
                block_to_events_to_block_mapping.begin_of_node(block);
            return std::views::single(
                uintlen_t(identity_of_event(+block, +event_index)));
          }),
      total_identity_count);
};

}; // namespace mjz::graph_ns

#endif // MJZ_SRC_GRAPH_ssa_events_FILE_
