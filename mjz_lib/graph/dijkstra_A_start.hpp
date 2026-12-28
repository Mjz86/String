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
#ifndef MJZ_SRC_GRAPH_dijkstra_A_start_FILE_
#define MJZ_SRC_GRAPH_dijkstra_A_start_FILE_
#include "csr.hpp"
#include "dijkstra_shortest_path.hpp"
MJZ_EXPORT
//
namespace mjz::graph_ns {
template <version_t version_v = version_t{}, class T,
          usable_range_exact_c<version_v> edge_weights_t,
          usable_range_exact_c<version_v> node_potential_t>
MJZ_CX_FN void calculate_shortest_positive_path_entry_edge_distance_reweight(
    usable_range_exact_c<version_v> auto &&inf_initialized_distance_range,
    uintlen_t entry_index, const basic_forest_t<version_v, T> &graph,
    edge_weights_t &&weight_of_adjust, node_potential_t &&potential_nodes,

    auto &&node_entry_event, auto &&node_exit_event,

    auto &&edge_drop_event, auto &&edge_select_event,

    auto &&edge_stale_event, auto &&edge_hit_event) noexcept
  requires requires(uintlen_t node_index, edge_id_t<version_v> edge_id,
                    bool early_exit) {
    { early_exit == bool(node_entry_event(+node_index)) } noexcept;
    {
      early_exit == bool(node_exit_event(+node_index, bool(early_exit)))
    } noexcept;
    requires(requires(
        weighted_edge_id_t<
            version_v,
            std::remove_cvref_t<std::ranges::range_value_t<edge_weights_t>>>
            weighted_edge) {
      { early_exit == bool(edge_drop_event(+weighted_edge)) } noexcept;
      { early_exit == bool(edge_select_event(+weighted_edge)) } noexcept;
    });
    requires(
        requires(uintlen_t edge_index) {
          { early_exit == bool(edge_stale_event(+edge_index)) } noexcept;
          { early_exit == bool(edge_hit_event(+edge_index)) } noexcept;
        } ||
        requires() {
          { early_exit == bool(edge_stale_event(+edge_id)) } noexcept;
          { early_exit == bool(edge_hit_event(+edge_id)) } noexcept;
        });
  }
{
  auto it_weights = std::ranges::begin(weight_of_adjust);
  auto it_potential = std::ranges::begin(potential_nodes);
  return calculate_shortest_positive_path_entry_edge_distance_events(
      inf_initialized_distance_range, entry_index, graph,
      [&](edge_id_t<version_v> edge_id) noexcept {
        return *(it_weights + intlen_t(edge_id.index)) +
               *(it_potential + intlen_t(edge_id.to)) -
               *(it_potential + intlen_t(edge_id.from));
      },
      node_entry_event, node_exit_event, edge_drop_event, edge_select_event,
      edge_stale_event, edge_hit_event);
}

template <version_t version_v = version_t{}, class T,
          usable_range_exact_c<version_v> edge_weights_t,
          usable_range_exact_c<version_v> node_potential_t>
MJZ_CX_FN std::vector<uintlen_t>
    calculate_A_start_path(uintlen_t entry_index, uintlen_t exit_index,
                           const basic_forest_t<version_v, T> &graph,
                           edge_weights_t &&weight_of_adjust,
                           node_potential_t &&potential_nodes) noexcept {
  if (entry_index == exit_index)
    return {};
  auto it_weights = std::ranges::begin(weight_of_adjust);
  auto it_potential = std::ranges::begin(potential_nodes);

  using dist_t =
      std::remove_cvref_t<std::ranges::range_value_t<edge_weights_t>>;
  uintlen_t node_sz = graph.node_count();
  uintlen_t distance_count = graph.edge_count() + node_sz;
  std::byte *calloc_ptr{};
  void *calloc_original_ptr{};
  dist_t *ptr{};

  using pair_path_t = pair_t<uintlen_t, uintlen_t>;
  pair_path_t *path_ptr{};
  MJZ_IF_CONSTEVAL {
    dist_t zero_init =
        std::bit_cast<dist_t>(std::array<char, sizeof(dist_t)>{});

    path_ptr = std::allocator<pair_path_t>().allocate(node_sz);
    ptr = std::allocator<dist_t>().allocate(distance_count);
    for (uintlen_t i : std::views::iota(uintlen_t(), distance_count))
      std::construct_at(ptr + i, zero_init);
    ptr = std::launder(ptr);
  }
  else {
    size_t alignm = std::max(alignof(dist_t), alignof(pair_path_t));
    size_t dist_sz = size_t(distance_count) * sizeof(dist_t);
    size_t path_sz = node_sz * sizeof(pair_path_t);
    size_t sz = dist_sz + path_sz;
    size_t asz = sz + alignm;
    void *calloc_ptr_ = std::calloc(asz, 1);
    calloc_original_ptr = calloc_ptr_;
    std::align(alignm, sz, calloc_ptr_, asz);
    calloc_ptr = reinterpret_cast<std::byte *>(calloc_ptr_);
    auto dist_p = calloc_ptr;
    auto path_p = calloc_ptr;
    if constexpr (alignof(dist_t) < alignof(pair_path_t)) {
      dist_p += path_sz;
    } else {
      path_p += dist_sz;
    }

    ptr = reinterpret_cast<dist_t *>(dist_p);
    path_ptr = reinterpret_cast<pair_path_t *>(path_p);
  }
  MJZ_RAII_RELEASE {
    static_assert(std::is_trivially_destructible_v<dist_t> &&
                  std::is_trivially_copy_constructible_v<dist_t>);
    static_assert(std::is_trivially_destructible_v<pair_path_t> &&
                  std::is_trivially_copy_constructible_v<pair_path_t>);
    MJZ_IF_CONSTEVAL {
      std::allocator<dist_t>().deallocate(ptr, distance_count);
      std::allocator<pair_path_t>().deallocate(path_ptr, node_sz);
    }
    else {
      std::free(calloc_original_ptr);
    }
  };

  auto inf_initialized_distance_range =
      std::span(ptr, distance_count) |
      std::views::transform([](dist_t &ref) noexcept {
        struct proxy {
          dist_t *p;
          MJZ_NO_MV_NO_CPY(proxy);
          MJZ_CX_FN proxy(dist_t &r) noexcept : p{&r} {}
          MJZ_CX_FN static dist_t xor_inf(dist_t d) noexcept {
            auto d_bytes = make_bitcast(d);
            uintlen_t i{};
            for (char inf_byte :
                 make_bitcast(distance_inf<version_v, dist_t>()))
              d_bytes[i++] ^= inf_byte;
            return std::bit_cast<dist_t>(d_bytes);
          }
          MJZ_CX_FN proxy &operator=(const dist_t &d) noexcept {
            *p = xor_inf(d);
            return *this;
          }
          MJZ_CX_FN dist_t operator+() const noexcept { return xor_inf(*p); }
        };
        return proxy{ref};
      });

  bool hit_exit{};

  auto node_entry_event = [&](uintlen_t i) noexcept {
    hit_exit |= i == exit_index;
    return hit_exit;
  };
  auto edge_select_event = [&](auto &&weighted_edge) noexcept {
    std::construct_at(path_ptr + weighted_edge.to, weighted_edge.index,
                      weighted_edge.from);
    return false;
  };
  auto dum = [](auto &&...) noexcept { return false; };

  calculate_shortest_positive_path_entry_edge_distance_events(
      inf_initialized_distance_range, entry_index, graph,
      [&](edge_id_t<version_v> edge_id) noexcept {
        return *(it_weights + intlen_t(edge_id.index)) +
               *(it_potential + intlen_t(edge_id.to)) -
               *(it_potential + intlen_t(edge_id.from));
      },
      node_entry_event, dum, dum, edge_select_event, dum, dum);
  if (!hit_exit)
    return {};

  std::vector<uintlen_t> path_vec{};
  uintlen_t index_node{exit_index};
  while (index_node != entry_index) {
    auto &&[edge_index, from_index] = path_ptr[index_node];
    index_node = from_index;
    path_vec.push_back(edge_index);
  };
  std::ranges::reverse(path_vec);
  return path_vec;
}

}; // namespace mjz::graph_ns

#endif // MJZ_SRC_GRAPH_dijkstra_A_start_FILE_
