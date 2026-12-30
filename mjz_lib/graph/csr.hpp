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

#ifndef MJZ_SRC_GRAPH_CSR_FILE_
#define MJZ_SRC_GRAPH_CSR_FILE_
#include "../optional_ref.hpp"
#include "base.hpp"

MJZ_EXPORT
//
namespace mjz::graph_ns {
template <version_t version_v = version_t{}> struct bi_edge_id_t;
template <version_t version_v, class T> struct weighted_edge_id_t;
template <version_t version_v, class T> struct weighted_bi_edge_id_t;

template <version_t version_v = version_t{}> struct edge_id_t {
  uintlen_t index{};
  uintlen_t from{};
  uintlen_t to{};
  MJZ_CX_FN bool operator==(const edge_id_t &) const noexcept = default;
  MJZ_CX_FN edge_id_t operator+() const noexcept { return *this; }
  MJZ_CX_FN bi_edge_id_t<version_v>
  with_pred(uintlen_t pred_index_) const noexcept;
  template <class T>
  MJZ_CX_FN weighted_edge_id_t<version_v, T>
  with_weight(T weight_) const noexcept;
};

template <version_t version_v> struct bi_edge_id_t {
  uintlen_t succ_index{};
  uintlen_t pred_index{};
  uintlen_t from{};
  uintlen_t to{};
  MJZ_CX_FN bool operator==(const bi_edge_id_t &) const noexcept = default;
  MJZ_CX_FN bi_edge_id_t operator+() const noexcept { return *this; }
  MJZ_CX_FN edge_id_t<version_v> succ() const noexcept {
    return {succ_index, from, to};
  }
  MJZ_CX_FN edge_id_t<version_v> pred() const noexcept {
    return {pred_index, to, from};
  }
  MJZ_CX_FN explicit operator edge_id_t<version_v>() const noexcept {
    return succ();
  }
  template <class T>
  MJZ_CX_FN weighted_bi_edge_id_t<version_v, T>
  with_weight(T weight_) const noexcept;
};

template <version_t version_v, class T> struct weighted_edge_id_t {
  uintlen_t index{};
  uintlen_t from{};
  uintlen_t to{};
  T weight{};
  MJZ_CX_FN bool
  operator==(const weighted_edge_id_t &) const noexcept = default;
  MJZ_CX_FN weighted_edge_id_t operator+() const noexcept { return *this; }
  MJZ_CX_FN explicit operator edge_id_t<version_v>() const noexcept {
    return {index, from, to};
  }
  MJZ_CX_FN weighted_bi_edge_id_t<version_v, T>
  with_pred(uintlen_t pred_index_) const noexcept;
};

template <version_t version_v, class T> struct weighted_bi_edge_id_t {
  uintlen_t succ_index{};
  uintlen_t pred_index{};
  uintlen_t from{};
  uintlen_t to{};
  T weight{};
  MJZ_CX_FN bool
  operator==(const weighted_bi_edge_id_t &) const noexcept = default;
  MJZ_CX_FN weighted_bi_edge_id_t operator+() const noexcept { return *this; }
  MJZ_CX_FN edge_id_t<version_v> succ() const noexcept {
    return {succ_index, from, to};
  }
  MJZ_CX_FN edge_id_t<version_v> pred() const noexcept {
    return {pred_index, to, from};
  }
  MJZ_CX_FN bi_edge_id_t<version_v> bi() const noexcept {
    return {succ_index, pred_index, from, to};
  }
  MJZ_CX_FN weighted_edge_id_t<version_v, T> weighted() const noexcept {
    return {succ_index, from, to, weight};
  }
  MJZ_CX_FN explicit operator bi_edge_id_t<version_v>() const noexcept {
    return bi();
  }
  MJZ_CX_FN explicit
  operator weighted_edge_id_t<version_v, T>() const noexcept {
    return weighted();
  }
  MJZ_CX_FN explicit operator edge_id_t<version_v>() const noexcept {
    return succ();
  }
};

template <version_t version_v>
MJZ_CX_FN bi_edge_id_t<version_v>
edge_id_t<version_v>::with_pred(uintlen_t pred_index_) const noexcept {
  return {index, pred_index_, from, to};
}
template <version_t version_v>
template <class T>
MJZ_CX_FN weighted_edge_id_t<version_v, T>
edge_id_t<version_v>::with_weight(T weight_) const noexcept {
  return {index, from, to, weight_};
}
template <version_t version_v>
template <class T>
MJZ_CX_FN weighted_bi_edge_id_t<version_v, T>
bi_edge_id_t<version_v>::with_weight(T weight_) const noexcept {
  return {succ_index, pred_index, from, to, weight_};
}
template <version_t version_v, class T>
MJZ_CX_FN weighted_bi_edge_id_t<version_v, T>
weighted_edge_id_t<version_v, T>::with_pred(
    uintlen_t pred_index_) const noexcept {
  return {index, pred_index_, from, to, weight};
}
MJZ_CX_FN decltype(auto) index_range_shrink_to_impl_(auto &obj,
                                                     uintlen_t sz) noexcept {
  if constexpr (requires() {
                  { obj.resize(sz) };
                }) {
    obj.resize(sz);
    return;
  } else if constexpr (requires() {
                         { obj = obj.subspan(uintlen_t(), sz) };
                       }) {
    obj = obj.subspan(uintlen_t(), sz);
    return;
  } else if constexpr (requires() {
                         { user_index_range_shrink_to_impl_(obj, sz) };
                       }) {
    return user_index_range_shrink_to_impl_(obj, sz);
  } else {
    return -1;
  }
}
// the densest way i know to pack a graph
template <version_t version_v, usable_index_range_c<version_v> T>
struct MJZ_maybe_trivially_relocatable basic_forest_t {
  // the to
  T edges{};
  // the indices of where node's edges begin
  T nodes_index{};

  MJZ_CX_FN uintlen_t node_count() const noexcept {
    return uintlen_t(std::ranges::size(nodes_index));
  }
  MJZ_CX_FN uintlen_t edge_count() const noexcept {
    return uintlen_t(std::ranges::size(edges));
  }

  MJZ_CX_FN auto node_index_range() const noexcept {
    return std::views::iota(uintlen_t(0), node_count());
  }

  MJZ_CX_FN auto edge_index_range() const noexcept {
    return std::views::iota(uintlen_t(0), edge_count());
  }

  MJZ_CX_FN uintlen_t begin_of_node(uintlen_t node_i) const noexcept {
    return uintlen_t(*(std::ranges::begin(nodes_index) + intlen_t(node_i)));
  }

  MJZ_CX_FN auto begin_of_node_range() const noexcept {
    return node_index_range() |
           std::views::transform([this](uintlen_t node_i) noexcept {
             return begin_of_node(node_i);
           });
  }

  MJZ_CX_FN auto get_toes_of_index_range(
      basic_index_range_t<version_v> iotaview) const noexcept {
    auto [begin_index, end_index] = iotaview.bounds();
    return std::ranges::subrange(
        std::ranges::begin(edges) + intlen_t(begin_index),
        std::ranges::begin(edges) + intlen_t(end_index));
  }
  MJZ_CX_FN auto
  get_toes_of_index_range(basic_index_range_t<version_v> iotaview) noexcept {
    auto [begin_index, end_index] = iotaview.bounds();
    return std::ranges::subrange(
        std::ranges::begin(edges) + intlen_t(begin_index),
        std::ranges::begin(edges) + intlen_t(end_index));
  }

  MJZ_CX_FN auto get_toes_of(uintlen_t node_i) const noexcept {
    return get_toes_of_index_range(get_node_basic_index_range(node_i));
  }

  MJZ_CX_FN bool invariant() const noexcept {
    const uintlen_t nc = node_count();
    const uintlen_t ec = edge_count();
    if (0 == nc)
      return 0 == ec;
    if (begin_of_node(0)) {
      return false;
    }
    if (ec < begin_of_node(nc - 1)) {
      return false;
    }
    return std::ranges::is_sorted(begin_of_node_range());
  }
  MJZ_CX_FN bool is_graph() const noexcept {
    const uintlen_t nc = node_count();
    if (!invariant()) {
      return false;
    }
    for (uintlen_t node_i : node_index_range()) {
      for (uintlen_t to : get_toes_of(node_i))
        if (nc <= to)
          return false;
    }
    return true;
  }
  MJZ_CX_FN bool
  is_canon_graph(bool can_have_equal_edges = true) const noexcept {
    return is_sorted_unique_graph(can_have_equal_edges);
  }
  MJZ_CX_FN bool is_sorted_unique_graph(
      const bool can_have_equal_edges = false) const noexcept {
    const uintlen_t nc = node_count();
    if (!invariant()) {
      return false;
    }
    for (uintlen_t node_i : node_index_range()) {
      auto &&toes = get_toes_of(node_i);
      auto &&rtoes = toes | std::views::reverse;
      if (std::ranges::empty(toes))
        continue;
      if (nc <= uintlen_t(*std::ranges::begin(rtoes)))
        return false;
      if (can_have_equal_edges) {
        if (!std::ranges::is_sorted(toes, std::less{}))
          return false;
      } else {
        if (!std::ranges::is_sorted(toes, std::less_equal{}))
          return false;
      }
    }
    return true;
  }

  MJZ_CX_FN bool
  is_undirected_graph(const bool can_have_equal_edges = false) const noexcept {
    const uintlen_t nc = node_count();
    if (!invariant()) {
      return false;
    }
    for (uintlen_t node_i : node_index_range()) {
      for (uintlen_t to : get_toes_of(node_i)) {
        if (nc <= to)
          return false;
        uintlen_t to_count =
            uintlen_t(std::ranges::count(get_toes_of(to), node_i));
        if (!to_count)
          return false;
        if (!can_have_equal_edges && to_count != 1) {
          return false;
        }
      }
    }
    return true;
  }

  MJZ_CX_FN bool
  is_canon_undirected_graph(bool can_have_equal_edges = false) const noexcept {
    return is_sorted_unique_undirected_graph(can_have_equal_edges);
  }
  MJZ_CX_FN bool is_sorted_unique_undirected_graph(
      const bool can_have_equal_edges = false) const noexcept {
    if (!is_sorted_unique_graph(can_have_equal_edges)) {
      return false;
    }
    for (uintlen_t node_i : node_index_range()) {
      for (uintlen_t to : get_toes_of(node_i)) {
        uintlen_t to_count = uintlen_t(std::ranges::size(
            std::ranges::equal_range(get_toes_of(to), node_i)));
        if (!to_count)
          return false;
        if (!can_have_equal_edges && to_count != 1) {
          return false;
        }
      }
    }
    return true;
  }

  MJZ_CX_FN basic_index_range_t<version_v>
  get_node_basic_index_range(uintlen_t node_i) const noexcept {
    uintlen_t nodes_index_sz = node_count();
    uintlen_t edges_sz = edge_count();
    uintlen_t begin_index = begin_of_node(node_i);
    bool in_node = node_i + 1 < nodes_index_sz;
    uintlen_t end_index = begin_of_node(node_i + in_node);
    end_index = bit_branchless_teranary(in_node, end_index, edges_sz);
    return basic_index_range_t<version_v>{.i = begin_index,
                                          .n = end_index - begin_index};
  }

  MJZ_CX_FN basic_index_range_t<version_v>
  get_node_basic_index_range_checked(uintlen_t node_i) const noexcept {
    const uintlen_t edges_sz = edge_count();
    if (node_count() <= node_i)
      return basic_index_range_t<version_v>{.i = edges_sz, .n = 0};
    return get_node_basic_index_range(node_i);
  }

  MJZ_CX_FN auto get_node_index_range(uintlen_t node_i) const noexcept {
    return get_node_basic_index_range(node_i).iota();
  }
  MJZ_CX_FN auto get_node_index_range_checked(uintlen_t node_i) const noexcept {
    return get_node_basic_index_range_checked(node_i).iota();
  }
  MJZ_CX_FN auto basic_index_range_transform() const noexcept {
    return std::views::transform([this](uintlen_t node_i) noexcept {
      return get_node_basic_index_range(node_i);
    });
  }
  MJZ_CX_FN auto index_range_transform() const noexcept {
    return std::views::transform([this](uintlen_t node_i) noexcept {
      return get_node_index_range(node_i);
    });
  }

  MJZ_CX_FN auto get_row_of(uintlen_t node_i) const noexcept {
    return get_toes_of(node_i);
  }

  MJZ_CX_FN auto get_toes_of_checked(uintlen_t node_i) const noexcept {
    return get_toes_of_index_range(get_node_basic_index_range_checked(node_i));
  }

  MJZ_CX_FN auto get_row_of_checked(uintlen_t node_i) const noexcept {
    return get_toes_of_checked(node_i);
  }

  MJZ_CX_FN auto toes_of_transform() const noexcept {
    return std::views::transform(
        [this](uintlen_t node_i) noexcept { return get_toes_of(node_i); });
  }
  MJZ_CX_FN auto toes_of_index_range_transform() const noexcept {
    return std::views::transform(
        [this](basic_index_range_t<version_v> iotaview) noexcept {
          return get_toes_of_index_range(iotaview);
        });
  }

  MJZ_CX_FN auto get_edge_of(uintlen_t from) const noexcept {
    return get_node_index_range(from) |
           std::views::transform([this, from](uintlen_t index) noexcept {
             return edge_id_t<version_v>{index, from, get_edge_to(index)};
           });
  }

  MJZ_CX_FN auto edge_of_transform() const noexcept {
    return std::views::transform(
        [this](uintlen_t from) noexcept { return get_edge_of(from); });
  }

  MJZ_CX_FN auto basic_index_range() const noexcept {
    return node_index_range() | basic_index_range_transform();
  }

  MJZ_CX_FN auto index_range() const noexcept {
    return node_index_range() | index_range_transform();
  }
  MJZ_CX_FN
  auto edge_range() const noexcept {
    return node_index_range() | edge_of_transform();
  }

  MJZ_CX_FN auto joined_edge_range() const noexcept {
    return edge_range() | std::views::join;
  }

  MJZ_CX_FN auto range() const noexcept {
    return node_index_range() | toes_of_transform();
  }
  MJZ_CX_FN auto rrange() const noexcept {
    return range() | std::views::reverse;
  }
  MJZ_CX_FN auto range_re() const noexcept {
    return range() | std::views::transform([](auto &&r) noexcept {
             return std::move(r) | std::views::reverse;
           });
  }
  MJZ_CX_FN auto rrange_re() const noexcept {
    return range_re() | std::views::reverse;
  }

  MJZ_CX_FN std::optional<pair_t<uintlen_t, uintlen_t>>
  get_edge_from_to_opt(uintlen_t edge_index) const noexcept {
    std::optional<uintlen_t> from_opt = get_edge_from_opt(edge_index);
    if (!from_opt)
      return std::nullopt;
    uintlen_t to_ = get_edge_to(edge_index);
    uintlen_t from_ = *from_opt;
    return pair_t{+from_, +to_};
  }
  MJZ_CX_FN pair_t<uintlen_t, uintlen_t>
  get_edge_from_to(uintlen_t edge_index) const noexcept {
    return *get_edge_from_to_opt(edge_index);
  }

  MJZ_CX_FN std::optional<uintlen_t>
  get_edge_to_opt(uintlen_t edge_index) const noexcept {
    if (edge_index < edge_count())
      return get_edge_to(edge_index);
    return std::nullopt;
  }
  MJZ_CX_FN uintlen_t get_edge_to(uintlen_t edge_index) const noexcept {
    return uintlen_t(*(std::ranges::begin(edges) + intlen_t(edge_index)));
  }
  MJZ_CX_FN std::optional<uintlen_t>
  get_edge_from_opt(uintlen_t edge_index) const noexcept {
    if (edge_index >= edge_count())
      return std::nullopt;
    auto bnr = begin_of_node_range();
    auto it = std::ranges::upper_bound(bnr, edge_index);
    return uintlen_t(it - std::ranges::begin(bnr)) - 1;
  }
  MJZ_CX_FN uintlen_t get_edge_from(uintlen_t edge_index) const noexcept {
    return *get_edge_from_opt(edge_index);
  }

  MJZ_CX_FN static auto batchy_range_filter(uintlen_t min,
                                            uintlen_t max) noexcept {
    return std::views::filter([min, max](auto &&pan) noexcept {
      uintlen_t sz = uintlen_t(std::ranges::size(pan));
      return min <= sz && sz < max;
    });
  }
  MJZ_CX_FN auto batchy_range(uintlen_t min, uintlen_t max) const noexcept {
    return range() | batchy_range_filter(min, max);
  }
  // meaningful on SCC return value
  MJZ_CX_FN auto cyclic_range() const noexcept {
    return batchy_range(2, uintlen_t(-1));
  }
  // meaningful on SCC return value
  MJZ_CX_FN auto acyclic_range() const noexcept { return batchy_range(0, 2); }

  MJZ_CX_FN basic_forest_t<version_v, std::vector<uintlen_t>>
  make_inv(uintlen_t node_count_) const noexcept;
  MJZ_CX_FN basic_forest_t<version_v, std::vector<uintlen_t>>
  make_inv() const noexcept {
    return make_inv(node_count());
  }

  MJZ_CX_FN pair_t<basic_forest_t<version_v, std::vector<uintlen_t>>,
                   std::vector<uintlen_t>>
  make_inv_bij(const uintlen_t node_count,
               const bool inverse_to_normal) const noexcept;
  MJZ_CX_FN pair_t<basic_forest_t<version_v, std::vector<uintlen_t>>,
                   std::vector<uintlen_t>>
  make_inv_bij(const bool inverse_to_normal) const noexcept {
    return make_inv_bij(node_count(), inverse_to_normal);
  }

  MJZ_CX_FN pair_t<basic_forest_t<version_v, std::vector<uintlen_t>>,
                   std::vector<uintlen_t>>
  make_inverse_to_normal_bij(const uintlen_t node_count) const noexcept;
  MJZ_CX_FN pair_t<basic_forest_t<version_v, std::vector<uintlen_t>>,
                   std::vector<uintlen_t>>
  make_inverse_to_normal_bij() const noexcept {
    return make_inverse_to_normal_bij(node_count());
  }

  MJZ_CX_FN pair_t<basic_forest_t<version_v, std::vector<uintlen_t>>,
                   std::vector<uintlen_t>>
  make_normal_to_inverse_bij(const uintlen_t node_count) const noexcept;
  MJZ_CX_FN pair_t<basic_forest_t<version_v, std::vector<uintlen_t>>,
                   std::vector<uintlen_t>>
  make_normal_to_inverse_bij() const noexcept {
    return make_normal_to_inverse_bij(node_count());
  }

  template <usable_index_range_c<version_v> R1,
            usable_index_range_c<version_v> R2>
  MJZ_CX_FN basic_forest_t<version_v, std::vector<uintlen_t>>
  transform_impl_(R1 &&index_range, R2 &&inv_index_range) const noexcept;
  template <usable_index_range_c<version_v> R>
  MJZ_CX_FN basic_forest_t<version_v, std::vector<uintlen_t>>
  transform_node_only(R &&index_range) const noexcept {
    asserts(asserts.assume_rn,
            uintlen_t(std::ranges::size(index_range)) == node_count());
    basic_forest_t<version_v, std::vector<uintlen_t>> ordered{};
    ordered.nodes_index.reserve(nodes_index.size());
    ordered.edges.reserve(edges.size());
    auto rows = range();
    for (auto &&node_index_ : std::forward<R>(index_range)) {
      const uintlen_t i = uintlen_t(node_index_);
      ordered.nodes_index.push_back(uintlen_t(ordered.edges.size()));
      std::ranges::copy(rows[i], std::back_inserter(ordered.edges));
    }
    return ordered;
  }
  template <usable_index_range_c<version_v> R>
  MJZ_CX_FN basic_forest_t<version_v, std::vector<uintlen_t>>
  transform_edge_only(R &&index_range) const noexcept {
    asserts(asserts.assume_rn,
            uintlen_t(std::ranges::size(index_range)) == node_count());
    basic_forest_t<version_v, std::vector<uintlen_t>> ret{};
    ret.nodes_index = nodes_index;
    auto v = edges | std::views::transform(
                         [&](uintlen_t i) noexcept { return index_range[i]; });
    ret.edges = std::vector<uintlen_t>(v.begin(), v.end());
    return ret;
  }

  template <usable_index_range_c<version_v> R>
  MJZ_CX_FN basic_forest_t<version_v, std::vector<uintlen_t>>
  inv_transform_edge_only(R &&index_range) const noexcept {
    return transform_edge_only(
        range_bijective_inv<version_v>(std::forward<R>(index_range)));
  }
  template <usable_index_range_c<version_v> R>
  MJZ_CX_FN basic_forest_t<version_v, std::vector<uintlen_t>>
  inv_transform_node_only(R &&index_range) const noexcept {
    return transform_node_only(
        range_bijective_inv<version_v>(std::forward<R>(index_range)));
  }

  template <usable_index_range_c<version_v> R>
  MJZ_CX_FN basic_forest_t<version_v, std::vector<uintlen_t>>
  transform(R &&index_range) const noexcept {
    auto inv = range_bijective_inv<version_v>(index_range);
    asserts(asserts.assume_rn,
            uintlen_t(std::ranges::size(inv)) == node_count());
    return transform_impl_(index_range, std::move(inv));
  }
  template <usable_index_range_c<version_v> R>
  MJZ_CX_FN basic_forest_t<version_v, std::vector<uintlen_t>>
  inv_transform(R &&index_range) const noexcept {
    auto inv = range_bijective_inv<version_v>(index_range);
    asserts(asserts.assume_rn,
            uintlen_t(std::ranges::size(inv)) == node_count());
    return transform_impl_(std::move(inv), index_range);
  }
  template <usable_index_range_c<version_v> R>
  MJZ_CX_FN pair_t<basic_forest_t<version_v, std::vector<uintlen_t>>,
                   std::vector<uintlen_t>>
  transform_remap(R &&old_to_new, auto &&edge_mapping) const noexcept
    requires requires(edge_id_t<version_v> old_edge,
                      edge_id_t<version_v> new_edge) {
      { (void)edge_mapping(+old_edge, +new_edge) } noexcept;
    }
  {
    pair_t<basic_forest_t<version_v, std::vector<uintlen_t>>,
           std::vector<uintlen_t>>
        ret_{};
    auto &[ret, new_to_old] = ret_;
    uintlen_t sz = uintlen_t(std::ranges::size(old_to_new));
    asserts(asserts.assume_rn, sz == node_count());
    uintlen_t new_count{};
    for (uintlen_t old_i : std::views::iota(uintlen_t(0), sz)) {
      uintlen_t new_len_or_zero_on_wrap = uintlen_t(old_to_new[old_i]) + 1;
      new_count = std::max(new_len_or_zero_on_wrap, new_count);
    }
    new_to_old = std::vector<uintlen_t>(new_count, uintlen_t(-1));
    for (uintlen_t old_i : std::views::iota(uintlen_t(0), sz)) {
      uintlen_t new_i = old_to_new[old_i];
      if (uintlen_t(-1) == new_i)
        continue;
      asserts(std::exchange(new_to_old[new_i], old_i) == uintlen_t(-1),
              " mapping must be one-to-(one/none)");
    }
    ret.nodes_index.reserve(new_count);
    ret.edges.reserve(edge_count());
    auto old_eids = edge_range();
    for (uintlen_t new_i : std::views::iota(uintlen_t(), new_count)) {
      ret.nodes_index.push_back(ret.edges.size());
      uintlen_t old_i = new_to_old[new_i];
      if (old_i == uintlen_t(-1))
        continue;
      for (auto old_e : old_eids[old_i]) {
        uintlen_t new_dest = old_to_new[old_e.to];
        if (new_dest == uintlen_t(-1))
          continue;
        edge_mapping(+old_e, edge_id_t<version_v>{uintlen_t(ret.edges.size()),
                                                  new_i, new_dest});
        ret.edges.push_back(new_dest);
      }
    }
    return ret_;
  }

  MJZ_CX_FN pair_t<basic_forest_t<version_v, std::vector<uintlen_t>>,
                   std::vector<uintlen_t>>
  compress_nodes(auto &&keep_node_predicate, auto &&edge_mapping) const noexcept
    requires requires(edge_id_t<version_v> old_edge,
                      edge_id_t<version_v> new_edge) {
      { keep_node_predicate(+uintlen_t()) } noexcept -> std::same_as<bool>;
      { (void)edge_mapping(+old_edge, +new_edge) } noexcept;
    }
  {
    const uintlen_t node_count_ = node_count();
    std::vector<uintlen_t> mapping(node_count_, uintlen_t(-1));
    uintlen_t kept{};
    for (uintlen_t i : node_index_range()) {
      mapping[i] = keep_node_predicate(+i) ? kept++ : uintlen_t(-1);
    }
    return transform_remap(mapping,
                           std::forward<decltype(edge_mapping)>(edge_mapping));
  }

  MJZ_CX_FN basic_forest_t<version_v, std::vector<uintlen_t>>
  filter_edges(auto &&keep_edge_predicate_map) const noexcept
    requires requires(edge_id_t<version_v> old_edge, uintlen_t new_edge_i) {
      {
        keep_edge_predicate_map(old_edge, +new_edge_i)
      } noexcept -> std::same_as<bool>;
    }
  {
    basic_forest_t<version_v, std::vector<uintlen_t>> ret{};
    ret.nodes_index.reserve(node_count());
    ret.edges.reserve(edge_count());
    auto eids = edge_range();
    for (uintlen_t from : node_index_range()) {
      ret.nodes_index.push_back(uintlen_t(ret.edges.size()));
      for (auto e : eids[from])
        if (keep_edge_predicate_map(e, uintlen_t(ret.edges.size())))
          ret.edges.push_back(e.to);
    }
    return ret;
  }

  MJZ_CX_FN std::vector<uintlen_t> make_from_of_edges() const noexcept {
    uintlen_t from_end = edge_count();
    std::vector<uintlen_t> ret =
        std::vector<uintlen_t>(from_end, uintlen_t(-1));
    for (uintlen_t from : node_index_range() | std::views::reverse) {
      uintlen_t from_begin = begin_of_node(from);
      for (uintlen_t from_edge : std::views::iota(from_begin, from_end))
        ret[from_edge] = from;
      from_end = from_begin;
    }
    return ret;
  }
  MJZ_CX_FN std::vector<uintlen_t> make_source_of_edges() const noexcept {
    return make_from_of_edges();
  }

  MJZ_CX_FN uintlen_t canonicalize() noexcept
    requires requires(T obj) {
      { obj[uintlen_t()] } -> std::same_as<uintlen_t &>;
      { std::ranges::sort(obj) };
      { index_range_shrink_to_impl_(obj, uintlen_t()) } -> std::same_as<void>;
    }
  {
    const uintlen_t nc = node_count();
    uintlen_t edge_count_{};
    uintlen_t node_count_{};
    for (basic_index_range_t<version_v> ir : basic_index_range()) {
      auto &&edge_span = get_toes_of_index_range(ir);
      std::ranges::sort(edge_span);
      nodes_index[node_count_++] = edge_count_;
      uintlen_t prev = uintlen_t(-1);
      for (uintlen_t to : edge_span)
        if (to != prev && to < nc)
          edges[edge_count_++] = prev = to;
    }
    index_range_shrink_to_impl_(edges, edge_count_);
    return edge_count_;
  }

  MJZ_CX_FN uintlen_t graphize() noexcept
    requires requires(T obj) {
      { obj[uintlen_t()] } -> std::same_as<uintlen_t &>;
      { index_range_shrink_to_impl_(obj, uintlen_t()) } -> std::same_as<void>;
    }
  {
    const uintlen_t nc = node_count();
    uintlen_t edge_count_{};
    uintlen_t node_count_{};
    for (basic_index_range_t<version_v> ir : basic_index_range()) {
      nodes_index[node_count_++] = edge_count_;
      for (uintlen_t to : get_toes_of_index_range(ir))
        if (to < nc)
          edges[edge_count_++] = to;
    }
    index_range_shrink_to_impl_(edges, edge_count_);
    return edge_count_;
  }
};

template <version_t version_v = version_t{}>
using traversal_result_t = basic_forest_t<version_v, std::vector<uintlen_t>>;

template <version_t version_v = version_t{}>
MJZ_CX_AL_FN void append_basic_forest(traversal_result_t<version_v> &ret,
                                      auto &&range_of_range) noexcept {
  for (auto &&range : range_of_range) {
    ret.nodes_index.push_back(ret.edges.size());
    if constexpr (requires() {
                    {
                      ret.edges.insert(ret.edges.end(),
                                       std::ranges::begin(range),
                                       std::ranges::end(range))
                    };
                  }) {
      ret.edges.insert(ret.edges.end(), std::ranges::begin(range),
                       std::ranges::end(range));
    } else if constexpr (requires() {
                           { uintlen_t(std::ranges::size(range)) };
                         }) {
      uintlen_t edg_i = ret.edges.size();
      ret.edges.resize(edg_i + uintlen_t(std::ranges::size(range)));
      for (uintlen_t e : range)
        ret.edges[edg_i++] = e;
    } else {
      std::ranges::copy(range, std::back_inserter(ret.edges));
    }
  }
}

template <version_t version_v = version_t{}>
MJZ_CX_AL_FN pair_t<uintlen_t, uintlen_t>
    fill_basic_forest_iter(auto &&node_it, auto &&edge_it,
                           auto &&range_of_range, uintlen_t node_i = 0,
                           uintlen_t edge_i = 0) noexcept {
  for (auto &&range : range_of_range) {
    static_cast<uintlen_t &>(*node_it) = +edge_i;
    (void)++node_it;
    ++node_i;
    for (const uintlen_t elem : range) {
      static_cast<uintlen_t &>(*edge_it) = +elem;
      (void)++edge_it;
      ++edge_i;
    }
  }
  return {node_i, edge_i};
}

template <version_t version_v = version_t{},
          mutable_index_range_c<version_v> Rt = std::span<const uintlen_t>>
MJZ_CX_AL_FN pair_t<uintlen_t, uintlen_t>
    fill_basic_forest(basic_forest_t<version_v, Rt> &pre_uninit_ret,
                      auto &&range_of_range, uintlen_t node_i = 0,
                      uintlen_t edge_i = 0) noexcept {
  auto node_it =
      std::ranges::begin(pre_uninit_ret.nodes_index) + intlen_t(node_i);
  auto edge_it = std::ranges::begin(pre_uninit_ret.edges) + intlen_t(edge_i);
  return fill_basic_forest_iter<version_v>(node_it, edge_it, range_of_range,
                                           node_i, edge_i);
}

template <version_t version_v = version_t{}>
MJZ_CX_AL_FN pair_t<uintlen_t, uintlen_t>
    basic_forest_sizes(auto &&range_of_range) noexcept {
  uintlen_t edge_count{};
  uintlen_t node_count{};
  for (auto &&range : range_of_range) {
    node_count++;
    edge_count += uintlen_t(std::ranges::distance(range));
  }
  return {node_count, edge_count};
}

template <version_t version_v = version_t{}>
MJZ_CX_FN basic_forest_t<version_v, std::vector<uintlen_t>>
    make_basic_forest(auto &&range_of_range) noexcept {
  auto [node_count, edge_count] = basic_forest_sizes<version_v>(range_of_range);
  traversal_result_t<version_v> ret{};
  ret.nodes_index.resize(node_count);
  ret.edges.resize(edge_count);
  fill_basic_forest<version_v>(ret, range_of_range);
  return ret;
}

template <version_t version_v = version_t{}>
MJZ_CX_FN basic_forest_t<version_v, std::vector<uintlen_t>>
    make_basic_forest_pass(auto &&range_of_range) noexcept {
  traversal_result_t<version_v> ret{};
  append_basic_forest<version_v>(ret, range_of_range);
  return ret;
}
MJZ_CX_FN auto filtered_range_of_range(auto &&range_of_range,
                                       auto &&pred) noexcept {
  return range_of_range | std::views::transform([pred](auto &&r) noexcept {
           return std::forward<decltype(r)>(r) | std::views::filter(pred);
         });
}
MJZ_CX_FN auto filtered_range_of_range(auto &&range_of_range) noexcept {
  return filtered_range_of_range(range_of_range, [](uintlen_t to) noexcept {
    return to != uintlen_t(-1);
  });
}
template <version_t version_v = version_t{}>
MJZ_CX_FN basic_forest_t<version_v, std::vector<uintlen_t>>
    filtered_make_basic_forest(auto &&range_of_range) noexcept {
  return make_basic_forest<version_v>(filtered_range_of_range(range_of_range));
}

template <version_t version_v = version_t{}>
using edgeless_view_t = basic_forest_t<version_v, zeros_view_t<version_v>>;

template <version_t version_v = version_t{}>
MJZ_CX_FN edgeless_view_t<version_v>
    make_edgeless_view(const uintlen_t node_count) noexcept {
  return edgeless_view_t<version_v>{
      .edges{make_zeros_view<version_v>(uintlen_t{})},
      .nodes_index{make_zeros_view<version_v>(node_count)}};
}

template <version_t version_v = version_t{}>
MJZ_CX_FN traversal_result_t<version_v>
    make_edgeless_graph(const uintlen_t node_count) noexcept {
  traversal_result_t<version_v> ret{};
  ret.nodes_index = std::vector<uintlen_t>(node_count);
  return ret;
}

template <version_t version_v = version_t{}, usable_index_range_c<version_v> T>
MJZ_CX_FN edgeless_view_t<version_v> make_edgeless_view_of(
    const basic_forest_t<version_v, T> &primary) noexcept {
  return make_edgeless_view<version_v>(primary.node_count());
}

template <bool both_directions, version_t version_v = version_t{},
          mutable_index_range_c<version_v> zero_init_node_sized_range_t>
MJZ_CX_AL_FN uintlen_t make_edge_count_setup_inv_csr_nodes_index(
    zero_init_node_sized_range_t &&zero_init_node_sized_range,
    auto &&range_of_range, auto &&node_size_callback) noexcept
  requires requires(uintlen_t node_index, uintlen_t node_edge_count) {
    {
      node_size_callback(+node_index, +node_edge_count)
    } noexcept -> std::same_as<void>;
  }
{
  const uintlen_t node_count =
      uintlen_t(std::ranges::size(zero_init_node_sized_range));
  uintlen_t node_counter{};
  auto it = std::ranges::begin(zero_init_node_sized_range);
  auto geti = [&it](uintlen_t i) noexcept -> uintlen_t & {
    return *(it + intlen_t(i));
  };
  for (auto &&range : range_of_range) {
    uintlen_t forward_cnt{};
    for (uintlen_t edge : range) {
      if (node_count <= edge)
        continue;
      forward_cnt++;
      ++geti(edge);
    }
    if constexpr (both_directions) {
      geti(node_counter) += forward_cnt;
    }
    std::ignore = forward_cnt;
    node_counter++;
  }
  uintlen_t edge_count{};
  for (const uintlen_t node_index : std::views::iota(uintlen_t(), node_count)) {
    const uintlen_t node_edge_index = std::exchange(*it, edge_count);
    edge_count += node_edge_index;
    (void)++it;
    node_size_callback(+node_index, +node_edge_index);
  }
  return edge_count;
}

template <bool both_directions, version_t version_v = version_t{},
          mutable_index_range_c<version_v> zero_init_edge_sized_range_t,
          mutable_index_range_c<version_v> setup_inv_csr_node_sized_range_t>
MJZ_CX_AL_FN void make_edge_count_setup_inv_csr_nodes_index_ends(
    zero_init_edge_sized_range_t &&zero_init_edge_sized_range,
    setup_inv_csr_node_sized_range_t &&setup_inv_csr_node_sized_range,
    auto &&range_of_range, auto &&edge_map_callback, auto &&node_begin_callback,
    auto &&node_end_callback) noexcept
  requires requires(uintlen_t old_edge_index, uintlen_t edge_index,
                    uintlen_t inv_edge_index, uintlen_t node_index,
                    uintlen_t edge_count, uintlen_t node_edge_count) {
    { node_begin_callback(+node_index) } noexcept -> std::same_as<void>;
    { node_end_callback(+node_index) } noexcept -> std::same_as<void>;

    requires !both_directions || requires() {
      {
        edge_map_callback(+old_edge_index, +edge_index, +inv_edge_index)
      } noexcept -> std::same_as<void>;
    };
    requires both_directions || requires() {
      {
        edge_map_callback(+edge_index, +inv_edge_index)
      } noexcept -> std::same_as<void>;
    };
  }
{

  const uintlen_t node_count =
      uintlen_t(std::ranges::size(setup_inv_csr_node_sized_range));
  auto it = std::ranges::begin(setup_inv_csr_node_sized_range);
  auto geti = [&it](uintlen_t i) noexcept -> uintlen_t & {
    return *(it + intlen_t(i));
  };
  auto getei = [eit = std::ranges::begin(zero_init_edge_sized_range)](
                   uintlen_t edge) noexcept -> uintlen_t & {
    return *(eit + intlen_t(edge));
  };
  uintlen_t node_index = 0;
  uintlen_t edge_count = 0;
  for (auto &&range : range_of_range) {
    node_begin_callback(+node_index);
    for (uintlen_t edge : range) {
      uintlen_t edge_index_ = edge_count++;
      if (node_count <= edge)
        continue;
      uintlen_t edge_inv_index = geti(edge)++;
      getei(edge_inv_index) = node_index;
      if constexpr (both_directions) {
        uintlen_t new_edge_index = geti(node_index)++;
        getei(new_edge_index) = edge;
        edge_map_callback(+edge_index_, +new_edge_index, +edge_inv_index);
      } else {
        edge_map_callback(+edge_index_, +edge_inv_index);
      }
    }
    node_end_callback(+(node_index++));
  }
}
template <version_t version_v = version_t{}>
MJZ_CX_FN traversal_result_t<version_v> make_basic_inv_forest_callbacked(
    auto &&range_of_range, const uintlen_t node_count, auto &&edge_map_callback,
    auto &&node_begin_callback, auto &&node_end_callback,
    auto &&node_size_callback, auto &&param_callback) noexcept
  requires requires(uintlen_t edge_index, uintlen_t inv_edge_index,
                    uintlen_t node_index, uintlen_t edge_count,
                    uintlen_t node_edge_count) {
    {
      node_size_callback(+node_index, +node_edge_count)
    } noexcept -> std::same_as<void>;
    { param_callback(+node_count, +edge_count) } noexcept -> std::same_as<void>;
    { node_begin_callback(+node_index) } noexcept -> std::same_as<void>;
    {
      edge_map_callback(+edge_index, +inv_edge_index)
    } noexcept -> std::same_as<void>;
    { node_end_callback(+node_index) } noexcept -> std::same_as<void>;
  }
{
  traversal_result_t<version_v> ret{};
  ret.nodes_index = std::vector<uintlen_t>(node_count + 1, 0);
  std::span<uintlen_t> nds = std::span(ret.nodes_index).subspan(1);
  ret.edges = std::vector<uintlen_t>(
      make_edge_count_setup_inv_csr_nodes_index<false, version_v>(
          nds, range_of_range, node_size_callback),
      uintlen_t());
  param_callback(+node_count, +uintlen_t(ret.edges.size()));
  make_edge_count_setup_inv_csr_nodes_index_ends<false, version_v>(
      ret.edges, nds, range_of_range, edge_map_callback, node_begin_callback,
      node_end_callback);
  ret.nodes_index.pop_back();
  return ret;
}

template <version_t version_v = version_t{}>
MJZ_CX_FN basic_forest_t<version_v, std::vector<uintlen_t>>
    make_basic_undirect_forest_from_directed(auto &&range_of_range,
                                             const uintlen_t node_count,
                                             auto &&edge_map_callback,
                                             auto &&node_size_callback,
                                             auto &&param_callback) noexcept
  requires requires(uintlen_t old_edge_index, uintlen_t edge_index,
                    uintlen_t inv_edge_index, uintlen_t node_index,
                    uintlen_t edge_count, uintlen_t node_edge_count) {
    {
      node_size_callback(+node_index, +node_edge_count)
    } noexcept -> std::same_as<void>;
    { param_callback(+node_count, +edge_count) } noexcept -> std::same_as<void>;
    {
      edge_map_callback(+old_edge_index, +edge_index, +inv_edge_index)
    } noexcept -> std::same_as<void>;
  }
{
  traversal_result_t<version_v> ret{};
  ret.nodes_index = std::vector<uintlen_t>(node_count + 1, 0);
  std::span<uintlen_t> nds = std::span(ret.nodes_index).subspan(1);
  ret.edges = std::vector<uintlen_t>(
      make_edge_count_setup_inv_csr_nodes_index<true, version_v>(
          nds, range_of_range, node_size_callback),
      uintlen_t());
  param_callback(+node_count, +uintlen_t(ret.edges.size()));
  make_edge_count_setup_inv_csr_nodes_index_ends<true, version_v>(
      ret.edges, nds, range_of_range, edge_map_callback, dummy_lambda_t{},
      dummy_lambda_t{});
  ret.nodes_index.pop_back();
  return ret;
}

template <version_t version_v = version_t{}>
MJZ_CX_FN basic_forest_t<version_v, std::vector<uintlen_t>>
    make_basic_undirect_forest_from_directed(
        auto &&range_of_range, const uintlen_t node_count) noexcept {
  dummy_lambda_t dum{};
  return make_basic_undirect_forest_from_directed<version_v>(
      range_of_range, node_count, dum, dum, dum);
}

template <version_t version_v = version_t{}>
MJZ_CX_FN basic_forest_t<version_v, std::vector<uintlen_t>>
    make_basic_undirect_forest_from_directed(auto &&range_of_range) noexcept {
  return make_basic_undirect_forest_from_directed<version_v>(
      range_of_range, uintlen_t(std::ranges::size(range_of_range)));
}
template <version_t version_v = version_t{}>
MJZ_CX_FN basic_forest_t<version_v, std::vector<uintlen_t>>
    make_basic_inv_forest(auto &&range_of_range,
                          const uintlen_t node_count) noexcept {
  dummy_lambda_t dum{};
  return make_basic_inv_forest_callbacked<version_v>(range_of_range, node_count,
                                                     dum, dum, dum, dum, dum);
}
template <version_t version_v = version_t{}>
MJZ_CX_FN basic_forest_t<version_v, std::vector<uintlen_t>>
    make_basic_inv_forest(auto &&range_of_range) noexcept {
  return make_basic_inv_forest<version_v>(
      range_of_range, uintlen_t(std::ranges::distance(range_of_range)));
}

template <version_t version_v = version_t{}>
MJZ_CX_FN basic_forest_t<version_v, std::vector<uintlen_t>>
    filtered_make_basic_inv_forest(auto &&range_of_range,
                                   const uintlen_t node_count) noexcept {
  return make_basic_inv_forest<version_v>(
      filtered_range_of_range(
          range_of_range,
          [node_count](uintlen_t to) noexcept { return to < node_count; }),
      node_count);
}
template <version_t version_v = version_t{}>
MJZ_CX_FN basic_forest_t<version_v, std::vector<uintlen_t>>
    filtered_make_basic_inv_forest(auto &&range_of_range) noexcept {
  return filtered_make_basic_inv_forest<version_v>(
      range_of_range, uintlen_t(std::ranges::distance(range_of_range)));
}
template <version_t version_v, usable_index_range_c<version_v> T>
MJZ_CX_FN basic_forest_t<version_v, std::vector<uintlen_t>>
basic_forest_t<version_v, T>::make_inv(uintlen_t node_count_) const noexcept {
  return make_basic_inv_forest<version_v>(range(), node_count_);
}

template <version_t version_v = version_t{}, typename T>
MJZ_CX_FN pair_t<traversal_result_t<version_v>, std::vector<T>>
    map_basic_forest_edges_data(auto &&range_of_range,
                                auto &&range_of_edge_datas) noexcept {
  pair_t<traversal_result_t<version_v>, std::vector<T>> ret_{};
  auto &[ret, dret] = ret_;
  if constexpr (requires() {
                  { range_of_range } -> std::ranges::sized_range;
                }) {
    ret.nodes_index.reserve(uintlen_t(std::ranges::size(range_of_range)));
  }

  uintlen_t accumulate{};
  for (auto &&range : range_of_range) {
    accumulate += uintlen_t(std::ranges::size(range));
  }
  dret.reserve(accumulate);
  ret.edges.reserve(accumulate);
  auto &&itd = std::ranges::begin(range_of_edge_datas);
  for (auto &&range : range_of_range) {
    auto &&drange = *itd;
    ret.nodes_index.push_back(ret.edges.size());

    std::ranges::copy(range, std::back_inserter(ret.edges));
    std::ranges::copy(drange, std::back_inserter(dret));
    (void)++itd;
  }
  return ret_;
}
template <version_t version_v = version_t{}, typename T>
MJZ_CX_FN pair_t<traversal_result_t<version_v>, std::vector<T>>
    map_make_basic_inv_forest_edges_data(auto &&range_of_range,
                                         auto &&range_of_edge_datas,
                                         const uintlen_t node_count) noexcept {
  pair_t<traversal_result_t<version_v>, std::vector<T>> ret_{};
  auto &[ret, dret] = ret_;
  auto itd = std::ranges::begin(range_of_edge_datas);
  optional_of_t<decltype(*itd)> drange{};
  optional_of_t<decltype(std::ranges::begin(
      std::declval<std::remove_reference_t<decltype(*itd)> &>()))>
      ititd{};
  ret = make_basic_inv_forest_callbacked<version_v>(
      range_of_range, node_count,
      /*edge_map_callback*/
      [&](uintlen_t, uintlen_t inv_edge_index) noexcept {
        dret[inv_edge_index] = std::ranges::iter_move(*ititd);
        (void)++*ititd;
      }, /*node_begin_callback*/
      [&](uintlen_t) noexcept {
        drange = *itd;
        ititd = std::ranges::begin(*drange);
      }, /*node_end_callback*/
      [&](uintlen_t) noexcept {
        drange.reset();
        ititd.reset();
        (void)++itd;
      },
      /*node_size_callback*/
      dummy_lambda_t{}, /*param_callback*/
      [&](const uintlen_t, const uintlen_t edge_count) noexcept {
        dret = std::vector<T>(edge_count);
      });
  return ret_;
}

template <version_t version_v = version_t{}, typename T>
MJZ_CX_FN pair_t<traversal_result_t<version_v>, std::vector<T>>
    map_make_basic_inv_forest_edges_data(auto &&range_of_range,
                                         auto &&range_of_edge_datas) noexcept {
  return map_make_basic_inv_forest_edges_data<version_v, T>(
      range_of_range, range_of_edge_datas,
      uintlen_t(std::ranges::distance(range_of_range)));
}

template <version_t version_v = version_t{}>
MJZ_CX_AL_FN pair_t<traversal_result_t<version_v>, std::vector<uintlen_t>>
    map_make_basic_inv_forest_edges_bijection(
        auto &&range_of_range, const uintlen_t node_count,
        const bool inverse_to_normal = false) noexcept {
  pair_t<traversal_result_t<version_v>, std::vector<uintlen_t>> ret_{};
  auto &[ret, bijective_edge_map] = ret_;
  ret = make_basic_inv_forest_callbacked<version_v>(
      range_of_range, node_count,
      /*edge_map_callback*/
      [&](uintlen_t edge_index, uintlen_t inv_edge_index) noexcept {
        if (inverse_to_normal) {
          bijective_edge_map[inv_edge_index] = edge_index;
        } else {
          bijective_edge_map[edge_index] = inv_edge_index;
        }
      },                         /*node_begin_callback*/
      [](uintlen_t) noexcept {}, /*node_end_callback*/
      [](uintlen_t) noexcept {},
      /*node_size_callback*/
      dummy_lambda_t{}, /*param_callback*/
      [&](const uintlen_t, const uintlen_t edge_count) noexcept {
        bijective_edge_map = std::vector<uintlen_t>(edge_count);
      });
  return ret_;
}

template <version_t version_v, usable_index_range_c<version_v> T>
MJZ_CX_FN pair_t<basic_forest_t<version_v, std::vector<uintlen_t>>,
                 std::vector<uintlen_t>>
basic_forest_t<version_v, T>::make_inv_bij(
    const uintlen_t node_count, const bool inverse_to_normal) const noexcept {
  return map_make_basic_inv_forest_edges_bijection<version_v>(
      range(), node_count, inverse_to_normal);
}
template <version_t version_v, usable_index_range_c<version_v> T>
MJZ_CX_FN pair_t<basic_forest_t<version_v, std::vector<uintlen_t>>,
                 std::vector<uintlen_t>>
basic_forest_t<version_v, T>::make_inverse_to_normal_bij(
    const uintlen_t node_count) const noexcept {
  return map_make_basic_inv_forest_edges_bijection<version_v>(range(),
                                                              node_count, true);
}
template <version_t version_v, usable_index_range_c<version_v> T>
MJZ_CX_FN pair_t<basic_forest_t<version_v, std::vector<uintlen_t>>,
                 std::vector<uintlen_t>>
basic_forest_t<version_v, T>::make_normal_to_inverse_bij(
    const uintlen_t node_count) const noexcept {
  return map_make_basic_inv_forest_edges_bijection<version_v>(
      range(), node_count, false);
}

template <version_t version_v = version_t{}>
MJZ_CX_FN pair_t<traversal_result_t<version_v>, std::vector<uintlen_t>>
    map_make_basic_inv_forest_edges_bijection(
        auto &&range_of_range, const bool inverse_to_normal = false) noexcept {
  return map_make_basic_inv_forest_edges_bijection<version_v>(
      range_of_range, uintlen_t(std::ranges::distance(range_of_range)),
      inverse_to_normal);
}

template <version_t version_v, usable_index_range_c<version_v> T>
template <usable_index_range_c<version_v> R1,
          usable_index_range_c<version_v> R2>
MJZ_CX_FN basic_forest_t<version_v, std::vector<uintlen_t>>
basic_forest_t<version_v, T>::transform_impl_(
    R1 &&index_range, R2 &&inverse_index_range) const noexcept {
  traversal_result_t<version_v> ret{};
  ret.nodes_index.reserve(uintlen_t(std::ranges::size(nodes_index)));
  ret.edges.reserve(uintlen_t(std::ranges::size(edges)));
  auto edge_view = range();
  for (uintlen_t i : std::forward<R1>(index_range)) {
    ret.nodes_index.push_back(ret.edges.size());
    auto range_ =
        edge_view[i] | std::views::transform([&](uintlen_t j) noexcept {
          return inverse_index_range[j];
        });

    std::ranges::copy(range_, std::back_inserter(ret.edges));
  }
  return ret;
}

template <version_t version_v = version_t{},
          usable_index_range_c<version_v> parents_t>
MJZ_CX_FN basic_forest_t<version_v, std::vector<uintlen_t>>
    make_forest_given_parents_includes(parents_t &&parents,
                                       auto &&includes_edge_fn) noexcept
  requires requires(uintlen_t parent, uintlen_t child) {
    { includes_edge_fn(+parent, +child) } noexcept -> std::same_as<bool>;
  }
{
  const uintlen_t total_node_count = uintlen_t(std::ranges::size(parents));
  traversal_result_t<version_v> ret{};
  ret.nodes_index = std::vector<uintlen_t>(total_node_count + 1);
  std::span<uintlen_t> nd = std::span<uintlen_t>(ret.nodes_index).subspan(1);
  uintlen_t node_index{};
  for (uintlen_t parent : parents) {
    if (includes_edge_fn(+parent, +node_index)) {
      asserts(parent < total_node_count && "includes_edge_fn what are u doing");
      nd[parent]++;
    }
    node_index++;
  }

  uintlen_t accumulate{};
  for (uintlen_t &index_ : nd) {
    accumulate += std::exchange(index_, accumulate);
  }

  ret.edges = std::vector<uintlen_t>(accumulate);
  node_index = 0;
  for (uintlen_t parent : parents) {
    if (includes_edge_fn(+parent, +node_index)) {
      asserts(parent < total_node_count && "includes_edge_fn what are u doing");
      ret.edges[nd[parent]++] = node_index;
    }
    node_index++;
  }
  ret.nodes_index.pop_back();
  return ret;
}

template <version_t version_v = version_t{},
          usable_index_range_c<version_v> parents_t>
MJZ_CX_FN basic_forest_t<version_v, std::vector<uintlen_t>>
    make_forest_given_parents(parents_t &&parents) noexcept {
  return make_forest_given_parents_includes<version_v>(
      parents, [](auto &&...) noexcept { return true; });
}

template <version_t version_v = version_t{}>
struct graph_from_sparse_id_edges_t {
  using tpl_t = edge_id_t<version_v>;
  std::vector<tpl_t> sorted_src_dest_pairs{};
  std::vector<uintlen_t> sorted_var_of_index{};
  traversal_result_t<version_v> graph{};
  MJZ_CX_FN
  graph_from_sparse_id_edges_t(auto &&edge_from_to_range, auto &&keep_edge_i,
                               auto &&edge_maping, auto &&node_mapping,
                               bool remove_duplicate_edges = false) noexcept
    requires requires(edge_id_t<version_v> edge_id,
                      edge_id_t<version_v> new_edge, uintlen_t src_var,
                      uintlen_t new_index) {
      { keep_edge_i(+edge_id) } noexcept -> std::same_as<bool>;
      { edge_maping(+edge_id, +new_edge) } noexcept;
      { node_mapping(+src_var, +new_index) } noexcept;
    }
  {
    uintlen_t pair_count = uintlen_t(std::ranges::size(edge_from_to_range));
    sorted_var_of_index.reserve(pair_count * 2);
    sorted_src_dest_pairs.reserve(pair_count);
    for (edge_id_t<version_v> edge_id : edge_from_to_range) {
      sorted_var_of_index.push_back(edge_id.from);
      sorted_var_of_index.push_back(edge_id.to);
      if (keep_edge_i(+edge_id)) {
        sorted_src_dest_pairs.push_back(edge_id);
      }
    }
    std::ranges::sort(sorted_src_dest_pairs, [](tpl_t lhs, tpl_t rhs) noexcept {
      return tuple_t{+lhs.from, +lhs.to, +lhs.index} <
             tuple_t{+rhs.from, +rhs.to, +rhs.index};
    });
    if (remove_duplicate_edges) {
      auto [first, last] = std::ranges::unique(
          sorted_src_dest_pairs, [](tpl_t lhs, tpl_t rhs) noexcept {
            return tuple_t{+lhs.from, +lhs.to} == tuple_t{+rhs.from, +rhs.to};
          });
      sorted_src_dest_pairs.erase(first, last);
    }
    std::ranges::sort(sorted_var_of_index);
    {
      auto [first, last] = std::ranges::unique(sorted_var_of_index);
      sorted_var_of_index.erase(first, last);
    }

    graph.edges.reserve(sorted_src_dest_pairs.size());
    graph.nodes_index.reserve(sorted_var_of_index.size());
    uintlen_t j{};
    auto init_node = [&]() noexcept {
      node_mapping(+sorted_var_of_index[j], +j);
      graph.nodes_index.push_back(graph.edges.size());
      j++;
    };
    for (auto [pair_index, src, dest] : sorted_src_dest_pairs) {
      while (j < sorted_var_of_index.size() && sorted_var_of_index[j] <= src)
        init_node();
      uintlen_t dest_id = get_index_of(dest);
      uintlen_t src_id = j - 1;
      edge_maping(tpl_t{pair_index, src, dest},
                  edge_id_t<version_v>{graph.edge_count(), src_id, dest_id});
      graph.edges.push_back(+dest_id);
    }
    while (j < sorted_var_of_index.size())
      init_node();
  }
  MJZ_CX_FN uintlen_t get_index_of(uintlen_t var) const noexcept {
    return uintlen_t(std::ranges::lower_bound(sorted_var_of_index, var) -
                     std::ranges::begin(sorted_var_of_index));
  };
  MJZ_CX_FN uintlen_t checked_get_index_of(uintlen_t var) const noexcept {
    uintlen_t ret = get_index_of(var);
    if (ret == sorted_var_of_index.size())
      return uintlen_t(-1);
    if (sorted_var_of_index[ret] != var)
      return uintlen_t(-1);
    return ret;
  };

  MJZ_CX_FN uintlen_t get_var_of(uintlen_t index) const noexcept {
    return sorted_var_of_index[index];
  };
};

}; // namespace mjz::graph_ns
#endif // MJZ_SRC_GRAPH_CSR_FILE_