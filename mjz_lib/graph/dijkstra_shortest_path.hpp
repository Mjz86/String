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
#ifndef MJZ_SRC_GRAPH_dijkstra_shortest_path_FILE_
#define MJZ_SRC_GRAPH_dijkstra_shortest_path_FILE_
#include "csr.hpp"
MJZ_EXPORT
//
namespace mjz::graph_ns {
template <version_t version_v = version_t{}, class dist_t>
MJZ_CX_FN dist_t distance_inf() noexcept {
  static_assert(std::floating_point<dist_t> || std::unsigned_integral<dist_t> ||
                requires() {
                  typename dist_t::mjz_uintN_t_id_val_t_2354675648764874753789;
                });
  if constexpr (std::floating_point<dist_t>) {
    static_assert(std::numeric_limits<dist_t>::has_infinity);
    return std::numeric_limits<dist_t>::infinity();
  } else {
    return dist_t(~dist_t());
  }
}

template <version_t version_v = version_t{}, class T>
MJZ_CX_AL_FN void calculate_shortest_positive_path_entry_edge_distance_events(
    usable_range_exact_c<version_v> auto &&inf_initialized_distance_range,
    uintlen_t entry_index, const basic_forest_t<version_v, T> &graph,
    auto &&weight_of_edge, auto &&node_entry_event, auto &&node_exit_event,
    auto &&edge_drop_event, auto &&edge_select_event, auto &&edge_stale_event,
    auto &&edge_hit_event) noexcept
  requires requires(
      uintlen_t node_index, uintlen_t edge_index, edge_id_t<version_v> edge_id,
      weighted_edge_id_t<version_v, std::remove_cvref_t<decltype(weight_of_edge(
                                        edge_id_t<version_v>{}))>>
          weighted_edge,
      bool early_exit) {
    //
    { weight_of_edge(+edge_id) } noexcept;
    //
    { early_exit == bool(node_entry_event(+node_index)) } noexcept;
    {
      early_exit == bool(node_exit_event(+node_index, bool(early_exit)))
    } noexcept;
    //
    { early_exit == bool(edge_drop_event(+weighted_edge)) } noexcept;
    { early_exit == bool(edge_select_event(+weighted_edge)) } noexcept;
    requires(
        requires() {
          { early_exit == bool(edge_stale_event(+edge_index)) } noexcept;
          { early_exit == bool(edge_hit_event(+edge_index)) } noexcept;
        } ||
        requires() {
          { early_exit == bool(edge_stale_event(+edge_id)) } noexcept;
          { early_exit == bool(edge_hit_event(+edge_id)) } noexcept;
        });
  }
{
  uintlen_t esz = graph.edge_count();
  uintlen_t nsz = graph.node_count();
  auto eids = graph.edge_range();

  using dist_t =
      std::remove_cvref_t<decltype(weight_of_edge(edge_id_t<version_v>{}))>;
  auto dv_ = std::views::transform(
      [iidrit = std::ranges::begin(inf_initialized_distance_range)](
          uintlen_t i) noexcept -> decltype(auto) {
        return *(iidrit + intlen_t(i));
      });
  asserts(entry_index < nsz);
  //
  uintlen_t *heap_storage = std::allocator<uintlen_t>().allocate(esz);
  MJZ_RAII_RELEASE {
    std::allocator<uintlen_t>().deallocate(heap_storage, esz);
  };
  //

  auto node_distance = std::views::iota(uintlen_t(), nsz) | dv_;
  auto edge_distance = std::views::iota(nsz, esz + nsz) | dv_;
  node_distance[entry_index] = dist_t();

  uintlen_t heap_count{};
  auto comp = [&](uintlen_t edge_il, uintlen_t edge_ir) noexcept {
    return +edge_distance[edge_il] > +edge_distance[edge_ir];
  };
  uintlen_t node_i{entry_index};
  bool early_exit{};
  while (true) {
    early_exit = bool(node_entry_event(+node_i));
    if (early_exit)
      break;
    for (auto edge_id : eids[node_i]) {
      uintlen_t target_node = edge_id.to;
      const dist_t edge_weight_ = weight_of_edge(+edge_id);
      const dist_t edge_dist = dist_t(edge_weight_ + +node_distance[node_i]);
      edge_distance[edge_id.index] = edge_dist;
      if constexpr (std::floating_point<dist_t>) {
        asserts(dist_t() <= edge_weight_, "no negative / NAN weight ");
      } else {
        asserts(+node_distance[node_i] <= edge_dist,
                "no overflow , use bigger uints if this happens");
      }
      if (+node_distance[target_node] <= edge_dist) {
        early_exit = bool(edge_drop_event(edge_id.with_weight(edge_weight_)));
        if (early_exit)
          break;
        continue;
      } else {
        early_exit = bool(edge_select_event(edge_id.with_weight(edge_weight_)));
        if (early_exit)
          break;
      }
      node_distance[target_node] = edge_dist;
      heap_storage[heap_count++] = edge_id.index;
      std::ranges::push_heap(std::span(heap_storage, heap_count), comp);
    }
    early_exit = bool(node_exit_event(+node_i, bool(early_exit)));
    if (early_exit)
      break;
    if (!heap_count)
      break;

    uintlen_t edge_i{};
    bool stale{};
    do {
      std::ranges::pop_heap(std::span(heap_storage, heap_count), comp);
      edge_i = heap_storage[--heap_count];
      node_i = graph.get_edge_to(edge_i);
      stale = make_bitcast(+edge_distance[edge_i]) !=
              make_bitcast(+node_distance[node_i]);
      if constexpr (requires(uintlen_t edge_index) {
                      {
                        early_exit == bool(edge_stale_event(+edge_index))
                      } noexcept;
                      {
                        early_exit == bool(edge_hit_event(+edge_index))
                      } noexcept;
                    }) {
        if (stale) {
          early_exit = bool(edge_stale_event(+edge_i));
        } else {
          early_exit = bool(edge_hit_event(+edge_i));
        }
      } else {
        const auto [from_index, to_index] = graph.get_edge_from_to(+edge_i);
        const edge_id_t<version_v> edge_id{edge_i, from_index, to_index};
        if (stale) {
          early_exit = bool(edge_stale_event(+edge_id));
        } else {
          early_exit = bool(edge_hit_event(+edge_id));
        }
      }
      if (early_exit)
        break;
    } while (stale && heap_count);
    if (early_exit)
      break;
    if (stale)
      break;
  }
}

template <version_t version_v = version_t{}, class T,
          usable_range_exact_c<version_v> edge_weights_t>
MJZ_CX_FN
    std::vector<std::remove_cvref_t<std::ranges::range_value_t<edge_weights_t>>>
        calculate_shortest_positive_path_distanced_impl_(
            uintlen_t entry_index, const basic_forest_t<version_v, T> &graph,
            edge_weights_t &&weight_of_adjust,
            auto &&edge_select_event) noexcept
  requires requires(
      edge_id_t<version_v> edge_id,
      weighted_edge_id_t<
          version_v,
          std::remove_cvref_t<std::ranges::range_value_t<edge_weights_t>>>
          weighted_edge,
      bool early_exit) {
    { early_exit == bool(edge_select_event(+weighted_edge)) } noexcept;
  }
{
  auto dummy = [](auto &&...) noexcept { return false; };
  using dist_t =
      std::remove_cvref_t<std::ranges::range_value_t<edge_weights_t>>;
  std::vector<dist_t> distance_metric_(graph.edge_count() + graph.node_count(),
                                       distance_inf<version_v, dist_t>());
  calculate_shortest_positive_path_entry_edge_distance_events(
      distance_metric_, entry_index, graph,
      [it_weights = std::ranges::begin(weight_of_adjust)](
          edge_id_t<version_v> edge_id) noexcept {
        return *(it_weights + intlen_t(edge_id.index));
      },
      dummy, dummy, dummy, edge_select_event, dummy, dummy);

  return distance_metric_;
}

template <version_t version_v = version_t{}, class T,
          usable_range_exact_c<version_v> edge_weights_t>
MJZ_CX_FN
    std::vector<std::remove_cvref_t<std::ranges::range_value_t<edge_weights_t>>>
        calculate_shortest_positive_path_entry_edge_distance(
            uintlen_t entry_index, const basic_forest_t<version_v, T> &graph,
            edge_weights_t &&weight_of_adjust) noexcept {
  return calculate_shortest_positive_path_distanced_impl_(
      entry_index, graph, weight_of_adjust,
      [](auto &&...) noexcept { return false; });
}

template <version_t version_v = version_t{}, class T,
          usable_range_exact_c<version_v> edge_weights_t>
MJZ_CX_FN tuple_t<std::vector<uintlen_t>,
                  std::vector<std::remove_cvref_t<
                      std::ranges::range_value_t<edge_weights_t>>>>
    calculate_shortest_positive_path_distanced(
        uintlen_t entry_index, const basic_forest_t<version_v, T> &graph,
        edge_weights_t &&weight_of_adjust) noexcept {
  auto node_parents = std::vector<uintlen_t>(graph.node_count(), uintlen_t(-1));
  auto distance_metric_ = calculate_shortest_positive_path_distanced_impl_(
      entry_index, graph, weight_of_adjust,
      [&](weighted_edge_id_t<
          version_v,
          std::remove_cvref_t<std::ranges::range_value_t<edge_weights_t>>>
              weighted_edge) noexcept {
        node_parents[weighted_edge.to] = weighted_edge.from;
        return false;
      });
  return {std::move(node_parents), std::move(distance_metric_)};
}

template <version_t version_v = version_t{}, class T,
          usable_range_exact_c<version_v> edge_weights_t>
MJZ_CX_FN std::vector<uintlen_t>
    calculate_shortest_positive_path(uintlen_t entry_index,
                                     const basic_forest_t<version_v, T> &graph,
                                     edge_weights_t &&edge_weight_) noexcept {
  auto [ret, dist] = calculate_shortest_positive_path_distanced(
      entry_index, graph, edge_weight_);
  return (std::move(ret));
}

}; // namespace mjz::graph_ns

#endif // MJZ_SRC_GRAPH_dijkstra_shortest_path_FILE_
