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

#ifndef MJZ_SRC_GRAPH_inverse_FILE_
#define MJZ_SRC_GRAPH_inverse_FILE_
#include "csr.hpp"

MJZ_EXPORT
//
namespace mjz::graph_ns {

// THE INVERSE FAMILY -- how many ways are there to inverse a
// relation? SIXTEEN, along three independent axes. csr.hpp ships the
// three historical backward square members (make_basic_inv_forest,
// map_make_basic_inv_forest_edges_data, map_make_basic_inv_forest_
// edges_bijection -- names and byte behavior intact); this header
// carries ONLY what csr.hpp does not:
//
//   * the UNIVERSE axis. SQUARE: rows and entries share one index
//     space (node->node graphs) -- the output sizes itself by the ROW
//     count. UNIVERSE: the relation is bipartite -- rows over one
//     space, entries over another (phi placement: variable rows,
//     block entries) -- the output universe is the ENTRY space,
//     passed explicitly (the square sibling sizes by the row count and
//     indexes out of bounds when the two spaces differ).
//
//   * the FILL ORDER axis. BACKWARD (the classic CSR transpose
//     idiom): counts become END offsets and the fill pre-decrements,
//     so each row's entries land in DESCENDING source order -- what
//     the historical members pin. FORWARD: counts become BEGIN
//     offsets and the fill walks cursors up, so each row's entries
//     land in ASCENDING source order (fn.preds' discipline -- the
//     order a phi entry's identity is keyed on).
//
//   * the PAYLOAD axis. PLAIN: the transposed forest. DATA: each
//     source edge carries a payload, transposed alongside. BIJECTION:
//     each target slot records the LINEAR index of the source edge it
//     came from -- the map a client follows an inverse slot back to
//     its edge with (and, inverted once, the map the SSA rename turns
//     the succ-slot -> pred-entry question into a lookup with). BOTH.
//
//   2 universes x 2 fill orders x 4 payloads = 16: the backward
//   square PLAIN/DATA/BIJECTION three are csr.hpp's own; the other
//   thirteen live here.
//
//   PLUS the graph-taking members (hand the forest, get the inverse
//   with the mapping -- the mirror of the make_inv / make_inv
//   members csr.hpp recently added): make_inv_edges_bijection is ONE
//   DELEGATION -- the backward square axis is csr.hpp's own function,
//   called, not re-implemented; the forward siblings ride the core.
//
//   (Two related-but-different inverses live elsewhere and are NOT
//   members of this family: range_bijective_inv inverts a
//   PERMUTATION of an index space, and basic_forest_t's
//   inv_transform* members re-express a forest under a permutation of
//   its own nodes -- both assume bijectivity, which a relation's
//   transpose does not have.)
//
// THE ONE CORE: a transpose is count (the in-edges per target), then
// offsets (BEGIN for the forward fill, END for the backward), then
// the walk placing every source edge into its slot -- and only WHAT
// HAPPENS AT A PLACED SLOT ever differed between the payload shapes.
// So the core is TWO helpers -- inv_forest_open_ (count + offsets +
// sizing) and inv_forest_fill_ (the walk + a per-slot place callback)
// -- and every member is open, size its outputs, fill with a lambda
// naming what its slots carry: plain = the empty lambda, data =
// dret[rindex] = flat[e], bijection = bij[rindex] = e, both = both
// lines. No payload has a walk of its own; the row-major DATA members
// flatten their payloads once (one big array, the walk order) and
// ride the same flat place the graph-taking members do.

namespace detail {

// THE OPEN: count each target's in-edges, turn the counts into row
// offsets (BEGIN offsets for the forward fill -- the fill cursors
// walk UP from the row start; END offsets for the backward -- the
// classic pre-decrement), and size the edges array. Forward fill
// hands back a CURSOR COPY of the begin offsets to consume; backward
// reuses the nodes_index itself (each pre-decrement finds the next
// free slot), so the cursor copy comes back EMPTY and stays empty.
template <version_t version_v, bool forward_fill_v>
MJZ_CX_FN treversal_result_t<version_v>
inv_forest_open_(const auto &range_of_range, uintlen_t node_count,
                 std::vector<uintlen_t> &fill_cursors) noexcept {
  treversal_result_t<version_v> ret{};
  static_assert(requires() {
    { range_of_range } -> std::ranges::sized_range;
  });
  ret.nodes_index = std::vector<uintlen_t>(node_count, 0);
  for (auto &&range : range_of_range) {
    for (uintlen_t edge : range) {
      asserts(edge < node_count);
      ret.nodes_index[edge]++;
    }
  }
  uintlen_t accumulate{};
  for (uintlen_t &node_index : ret.nodes_index) {
    const uintlen_t range_sz = node_index;
    if constexpr (forward_fill_v) {
      node_index = accumulate; // counts -> BEGIN offsets (house state)
      accumulate += range_sz;
    } else {
      accumulate += range_sz;
      node_index = accumulate; // counts -> END offsets (the classic)
    }
  }
  ret.edges = std::vector<uintlen_t>(accumulate, 0);
  if constexpr (forward_fill_v) {
    fill_cursors = ret.nodes_index; // the cursors the fill walks up
  }
  return ret;
}

// THE FILL, the one walk: visit the rows in order, place each source
// edge into its target's slot (ret.edges[rindex] = the source row),
// and fire place(rindex, edge_id_t) per PLACED SLOT --
// rindex the slot the edge OWNS in its target's row, node_index the
// source row, edge_index the LINEAR source-edge index (the bijection's
// identity, and the flat-payload index of the data members).
template <version_t version_v, bool forward_fill_v, class Place_fn>
MJZ_CX_FN void inv_forest_fill_(treversal_result_t<version_v> &ret,
                                const auto &range_of_range,
                                std::vector<uintlen_t> &fill_cursors,
                                Place_fn &&place) noexcept {
  uintlen_t node_index{}, edge_index{};
  for (auto &&range : range_of_range) {
    for (uintlen_t edge : range) {
      const uintlen_t rindex =
          forward_fill_v ? fill_cursors[edge]++ : --ret.nodes_index[edge];
      ret.edges[rindex] = node_index;
      place(rindex, edge_id_t<version_v>{edge_index, node_index, edge});
      ++edge_index;
    }
    ++node_index;
  }
}

// THE FLATTEN: a row-major payload range becomes one big array in
// the WALK order (row b's j-th payload rides the j-th edge of row b,
// i.e. flat edge_index), so every data member -- row-major or
// graph-taking flat -- feeds the same place: dret[rindex] =
// flat[edge_index]. One exact allocation instead of a per-row
// payload cursor the walk would have to own.
template <typename T>
MJZ_CX_FN std::vector<T>
flatten_edge_datas_(const auto &range_of_edge_datas) noexcept {
  uintlen_t total{};
  for (auto &&drange : range_of_edge_datas)
    total += uintlen_t(std::ranges::size(drange));
  std::vector<T> flat{};
  flat.reserve(total);
  for (auto &&drange : range_of_edge_datas)
    flat.insert(flat.end(), std::ranges::begin(drange),
                std::ranges::end(drange));
  return flat;
}
} // namespace detail

// ---- the SQUARE members (rows and entries share one index space) ----------
// (the three historical backward ones stay in csr.hpp, byte behavior
// intact; the both-payload backward sibling and the four _forward
// siblings live here)

template <version_t version_v>
MJZ_CX_FN basic_forest_t<version_v, std::vector<uintlen_t>>
make_basic_inv_forest_forward(const auto &range_of_range) noexcept {
  std::vector<uintlen_t> fill_cursors{};
  treversal_result_t<version_v> ret = detail::inv_forest_open_<version_v, true>(
      range_of_range, uintlen_t(std::ranges::size(range_of_range)),
      fill_cursors);
  detail::inv_forest_fill_<version_v, true>(
      ret, range_of_range, fill_cursors,
      [](uintlen_t, edge_id_t<version_v>) noexcept {});
  return ret;
}

template <version_t version_v, typename T>
MJZ_CX_FN pair_t<treversal_result_t<version_v>, std::vector<T>>
map_make_basic_inv_forest_edges_data_forward(
    const auto &range_of_range, auto &&range_of_edge_datas) noexcept {
  const std::vector<T> flat =
      detail::flatten_edge_datas_<T>(range_of_edge_datas);
  std::vector<uintlen_t> fill_cursors{};
  treversal_result_t<version_v> ret = detail::inv_forest_open_<version_v, true>(
      range_of_range, uintlen_t(std::ranges::size(range_of_range)),
      fill_cursors);
  std::vector<T> dret(ret.edges.size());
  detail::inv_forest_fill_<version_v, true>(
      ret, range_of_range, fill_cursors,
      [&dret, &flat](uintlen_t rindex, edge_id_t<version_v> edge_id) noexcept {
        dret[rindex] = flat[edge_id.index];
      });
  return {std::move(ret), std::move(dret)};
}

template <version_t version_v>
MJZ_CX_FN pair_t<treversal_result_t<version_v>, std::vector<uintlen_t>>
map_make_basic_inv_forest_edges_bijection_forward(
    const auto &range_of_range) noexcept {
  std::vector<uintlen_t> fill_cursors{};
  treversal_result_t<version_v> ret = detail::inv_forest_open_<version_v, true>(
      range_of_range, uintlen_t(std::ranges::size(range_of_range)),
      fill_cursors);
  std::vector<uintlen_t> bijective_edge_map(ret.edges.size());
  detail::inv_forest_fill_<version_v, true>(
      ret, range_of_range, fill_cursors,
      [&bijective_edge_map](uintlen_t rindex,
                            edge_id_t<version_v> edge_id) noexcept {
        bijective_edge_map[rindex] = edge_id.index;
      });
  return {std::move(ret), std::move(bijective_edge_map)};
}

template <version_t version_v, typename T>
MJZ_CX_FN pair_t<treversal_result_t<version_v>,
                 pair_t<std::vector<T>, std::vector<uintlen_t>>>
map_make_basic_inv_forest_edges_data_bijection(
    const auto &range_of_range, auto &&range_of_edge_datas) noexcept {
  const std::vector<T> flat =
      detail::flatten_edge_datas_<T>(range_of_edge_datas);
  std::vector<uintlen_t> fill_cursors{};
  treversal_result_t<version_v> ret =
      detail::inv_forest_open_<version_v, false>(
          range_of_range, uintlen_t(std::ranges::size(range_of_range)),
          fill_cursors);
  std::vector<T> dret(ret.edges.size());
  std::vector<uintlen_t> bijective_edge_map(ret.edges.size());
  detail::inv_forest_fill_<version_v, false>(
      ret, range_of_range, fill_cursors,
      [&dret, &bijective_edge_map,
       &flat](uintlen_t rindex, edge_id_t<version_v> edge_id) noexcept {
        dret[rindex] = flat[edge_id.index];
        bijective_edge_map[rindex] = edge_id.index;
      });
  return {std::move(ret), {std::move(dret), std::move(bijective_edge_map)}};
}

template <version_t version_v, typename T>
MJZ_CX_FN pair_t<treversal_result_t<version_v>,
                 pair_t<std::vector<T>, std::vector<uintlen_t>>>
map_make_basic_inv_forest_edges_data_bijection_forward(
    const auto &range_of_range, auto &&range_of_edge_datas) noexcept {
  const std::vector<T> flat =
      detail::flatten_edge_datas_<T>(range_of_edge_datas);
  std::vector<uintlen_t> fill_cursors{};
  treversal_result_t<version_v> ret = detail::inv_forest_open_<version_v, true>(
      range_of_range, uintlen_t(std::ranges::size(range_of_range)),
      fill_cursors);
  std::vector<T> dret(ret.edges.size());
  std::vector<uintlen_t> bijective_edge_map(ret.edges.size());
  detail::inv_forest_fill_<version_v, true>(
      ret, range_of_range, fill_cursors,
      [&dret, &bijective_edge_map,
       &flat](uintlen_t rindex, edge_id_t<version_v> edge_id) noexcept {
        dret[rindex] = flat[edge_id.index];
        bijective_edge_map[rindex] = edge_id.index;
      });
  return {std::move(ret), {std::move(dret), std::move(bijective_edge_map)}};
}

// ---- the UNIVERSE members (bipartite relations: rows over one space,
// entries over another; the output universe is the ENTRY space) -------------

template <version_t version_v>
MJZ_CX_FN basic_forest_t<version_v, std::vector<uintlen_t>>
make_basic_inv_forest_universe(const auto &range_of_range,
                               uintlen_t node_count) noexcept {
  std::vector<uintlen_t> fill_cursors{};
  treversal_result_t<version_v> ret = detail::inv_forest_open_<version_v, true>(
      range_of_range, node_count, fill_cursors);
  detail::inv_forest_fill_<version_v, true>(
      ret, range_of_range, fill_cursors,
      [](uintlen_t, edge_id_t<version_v>) noexcept {});
  return ret;
}

template <version_t version_v>
MJZ_CX_FN basic_forest_t<version_v, std::vector<uintlen_t>>
make_basic_inv_forest_universe_backward(const auto &range_of_range,
                                        uintlen_t node_count) noexcept {
  std::vector<uintlen_t> fill_cursors{};
  treversal_result_t<version_v> ret =
      detail::inv_forest_open_<version_v, false>(range_of_range, node_count,
                                                 fill_cursors);
  detail::inv_forest_fill_<version_v, false>(
      ret, range_of_range, fill_cursors,
      [](uintlen_t, edge_id_t<version_v>) noexcept {});
  return ret;
}

template <version_t version_v, typename T>
MJZ_CX_FN pair_t<treversal_result_t<version_v>, std::vector<T>>
map_make_basic_inv_forest_edges_data_universe(const auto &range_of_range,
                                              auto &&range_of_edge_datas,
                                              uintlen_t node_count) noexcept {
  const std::vector<T> flat =
      detail::flatten_edge_datas_<T>(range_of_edge_datas);
  std::vector<uintlen_t> fill_cursors{};
  treversal_result_t<version_v> ret = detail::inv_forest_open_<version_v, true>(
      range_of_range, node_count, fill_cursors);
  std::vector<T> dret(ret.edges.size());
  detail::inv_forest_fill_<version_v, true>(
      ret, range_of_range, fill_cursors,
      [&dret, &flat](uintlen_t rindex, edge_id_t<version_v> edge_id) noexcept {
        dret[rindex] = flat[edge_id.index];
      });
  return {std::move(ret), std::move(dret)};
}

template <version_t version_v, typename T>
MJZ_CX_FN pair_t<treversal_result_t<version_v>, std::vector<T>>
map_make_basic_inv_forest_edges_data_universe_backward(
    const auto &range_of_range, auto &&range_of_edge_datas,
    uintlen_t node_count) noexcept {
  const std::vector<T> flat =
      detail::flatten_edge_datas_<T>(range_of_edge_datas);
  std::vector<uintlen_t> fill_cursors{};
  treversal_result_t<version_v> ret =
      detail::inv_forest_open_<version_v, false>(range_of_range, node_count,
                                                 fill_cursors);
  std::vector<T> dret(ret.edges.size());
  detail::inv_forest_fill_<version_v, false>(
      ret, range_of_range, fill_cursors,
      [&dret, &flat](uintlen_t rindex, edge_id_t<version_v> edge_id) noexcept {
        dret[rindex] = flat[edge_id.index];
      });
  return {std::move(ret), std::move(dret)};
}

template <version_t version_v>
MJZ_CX_FN pair_t<treversal_result_t<version_v>, std::vector<uintlen_t>>
map_make_basic_inv_forest_edges_bijection_universe(
    const auto &range_of_range, uintlen_t node_count) noexcept {
  std::vector<uintlen_t> fill_cursors{};
  treversal_result_t<version_v> ret = detail::inv_forest_open_<version_v, true>(
      range_of_range, node_count, fill_cursors);
  std::vector<uintlen_t> bijective_edge_map(ret.edges.size());
  detail::inv_forest_fill_<version_v, true>(
      ret, range_of_range, fill_cursors,
      [&bijective_edge_map](uintlen_t rindex,
                            edge_id_t<version_v> edge_id) noexcept {
        bijective_edge_map[rindex] = edge_id.index;
      });
  return {std::move(ret), std::move(bijective_edge_map)};
}

template <version_t version_v>
MJZ_CX_FN pair_t<treversal_result_t<version_v>, std::vector<uintlen_t>>
map_make_basic_inv_forest_edges_bijection_universe_backward(
    const auto &range_of_range, uintlen_t node_count) noexcept {
  std::vector<uintlen_t> fill_cursors{};
  treversal_result_t<version_v> ret =
      detail::inv_forest_open_<version_v, false>(range_of_range, node_count,
                                                 fill_cursors);
  std::vector<uintlen_t> bijective_edge_map(ret.edges.size());
  detail::inv_forest_fill_<version_v, false>(
      ret, range_of_range, fill_cursors,
      [&bijective_edge_map](uintlen_t rindex,
                            edge_id_t<version_v> edge_id) noexcept {
        bijective_edge_map[rindex] = edge_id.index;
      });
  return {std::move(ret), std::move(bijective_edge_map)};
}

template <version_t version_v, typename T>
MJZ_CX_FN pair_t<treversal_result_t<version_v>,
                 pair_t<std::vector<T>, std::vector<uintlen_t>>>
map_make_basic_inv_forest_edges_data_bijection_universe(
    const auto &range_of_range, auto &&range_of_edge_datas,
    uintlen_t node_count) noexcept {
  const std::vector<T> flat =
      detail::flatten_edge_datas_<T>(range_of_edge_datas);
  std::vector<uintlen_t> fill_cursors{};
  treversal_result_t<version_v> ret = detail::inv_forest_open_<version_v, true>(
      range_of_range, node_count, fill_cursors);
  std::vector<T> dret(ret.edges.size());
  std::vector<uintlen_t> bijective_edge_map(ret.edges.size());
  detail::inv_forest_fill_<version_v, true>(
      ret, range_of_range, fill_cursors,
      [&dret, &bijective_edge_map,
       &flat](uintlen_t rindex, edge_id_t<version_v> edge_id) noexcept {
        dret[rindex] = flat[edge_id.index];
        bijective_edge_map[rindex] = edge_id.index;
      });
  return {std::move(ret), {std::move(dret), std::move(bijective_edge_map)}};
}

template <version_t version_v, typename T>
MJZ_CX_FN pair_t<treversal_result_t<version_v>,
                 pair_t<std::vector<T>, std::vector<uintlen_t>>>
map_make_basic_inv_forest_edges_data_bijection_universe_backward(
    const auto &range_of_range, auto &&range_of_edge_datas,
    uintlen_t node_count) noexcept {
  const std::vector<T> flat =
      detail::flatten_edge_datas_<T>(range_of_edge_datas);
  std::vector<uintlen_t> fill_cursors{};
  treversal_result_t<version_v> ret =
      detail::inv_forest_open_<version_v, false>(range_of_range, node_count,
                                                 fill_cursors);
  std::vector<T> dret(ret.edges.size());
  std::vector<uintlen_t> bijective_edge_map(ret.edges.size());
  detail::inv_forest_fill_<version_v, false>(
      ret, range_of_range, fill_cursors,
      [&dret, &bijective_edge_map,
       &flat](uintlen_t rindex, edge_id_t<version_v> edge_id) noexcept {
        dret[rindex] = flat[edge_id.index];
        bijective_edge_map[rindex] = edge_id.index;
      });
  return {std::move(ret), {std::move(dret), std::move(bijective_edge_map)}};
}

// ---- the graph-taking members (round fourteen)
// ------------------------------- THE MIRROR of the members csr.hpp recently
// added: make_inv / make_inv transpose the graph itself (hand the forest, get
// the inverse -- node_count defaults to the forest's own). These are the
// mapping siblings the members do not carry -- the edge bijection
// (and payloads) that let a client follow an inverse slot back to
// the edge it came from. They cannot be MEMBERS without patching
// upstream's class, so they are free functions over the graph, the
// make_inv/make_inv spelling: _inv_ = the historical backward axis as
// the fix branch now defines it (csr.hpp's own members fill FORWARD
// there -- rows in ASCENDING source order, same as _finv_), _finv_ =
// forward fill (each target's slots in ASCENDING source order --
// fn.preds' discipline, the order phi entry identity is keyed on).
//
// THE DELEGATION: the backward axis is csr.hpp's own code --
// make_inv_edges_bijection is map_make_basic_inv_forest_edges_
// bijection over (the forest's rows, the forest's node count), one
// call, zero re-implementation. NOTE the fix branch flipped the
// DEFAULT bijection direction there: the returned map is now
// EDGE-INDEXED (bij[edge] = the inverse slot that edge owns); the
// historical slot-indexed form (bij[slot] = the edge owning it) is
// the same function's inverse_to_normal=true mode, and the _finv_
// members below build slot-indexed maps with their own fill. The
// forward siblings ride the one core (csr.hpp ships nothing
// forward). Payloads are FLAT, riding the graph's own edges array --
// payload[i] belongs to edge i (edge i = the j-th slot of row b, i =
// nodes_index[b] + j) -- the CSR-native input. bij[inverse slot] =
// the LINEAR source edge index (the _finv_ maps), so a payload
// follow is a plain array read, and the map inverted once
// (slot_of_edge) turns any edge -> slot question into a lookup (the
// SSA rename's succ-slot -> pred-entry question).
//
//   make_inv_edges_bijection(forest) / make_finv_edges_bijection(forest)
//   make_finv_edges_data(forest, payloads) /
//   make_finv_edges_data_bijection(...)

template <version_t version_v, class T_>
MJZ_CX_FN pair_t<treversal_result_t<version_v>, std::vector<uintlen_t>>
make_inv_edges_bijection(const basic_forest_t<version_v, T_> &forest) noexcept {
  // ONE DELEGATION: the backward square axis is csr.hpp's own
  // function -- called here, not re-implemented (byte behavior is
  // the historical member's by construction: it IS the member). The
  // fix branch's contract: FORWARD-filled rows and an EDGE-INDEXED
  // map (bij[edge] = the inverse slot that edge owns).
  return map_make_basic_inv_forest_edges_bijection<version_v>(
      forest.range(), forest.node_count());
}

template <version_t version_v, class T_>
MJZ_CX_FN pair_t<treversal_result_t<version_v>, std::vector<uintlen_t>>
make_finv_edges_bijection(
    const basic_forest_t<version_v, T_> &forest) noexcept {
  std::vector<uintlen_t> fill_cursors{};
  treversal_result_t<version_v> ret = detail::inv_forest_open_<version_v, true>(
      forest.range(), forest.node_count(), fill_cursors);
  std::vector<uintlen_t> bijective_edge_map(ret.edges.size());
  detail::inv_forest_fill_<version_v, true>(
      ret, forest.range(), fill_cursors,
      [&bijective_edge_map](uintlen_t rindex,
                            edge_id_t<version_v> edge_id) noexcept {
        bijective_edge_map[rindex] = edge_id.index;
      });
  return {std::move(ret), std::move(bijective_edge_map)};
}

template <version_t version_v, class T_, class R_>
MJZ_CX_FN pair_t<treversal_result_t<version_v>,
                 std::vector<std::ranges::range_value_t<R_>>>
make_finv_edges_data(const basic_forest_t<version_v, T_> &forest,
                     R_ &&payloads) noexcept {
  using D = std::ranges::range_value_t<R_>;
  std::vector<uintlen_t> fill_cursors{};
  treversal_result_t<version_v> ret = detail::inv_forest_open_<version_v, true>(
      forest.range(), forest.node_count(), fill_cursors);
  std::vector<D> dret(ret.edges.size());
  auto pit = std::ranges::begin(payloads);
  detail::inv_forest_fill_<version_v, true>(
      ret, forest.range(), fill_cursors,
      [&dret, &pit](uintlen_t rindex, edge_id_t<version_v>) noexcept {
        dret[rindex] = *pit;
        (void)++pit;
      });
  return {std::move(ret), std::move(dret)};
}

template <version_t version_v, class T_, class R_>
MJZ_CX_FN pair_t<
    treversal_result_t<version_v>,
    pair_t<std::vector<std::ranges::range_value_t<R_>>, std::vector<uintlen_t>>>
make_finv_edges_data_bijection(const basic_forest_t<version_v, T_> &forest,
                               R_ &&payloads) noexcept {
  using D = std::ranges::range_value_t<R_>;
  std::vector<uintlen_t> fill_cursors{};
  treversal_result_t<version_v> ret = detail::inv_forest_open_<version_v, true>(
      forest.range(), forest.node_count(), fill_cursors);
  std::vector<D> dret(ret.edges.size());
  std::vector<uintlen_t> bijective_edge_map(ret.edges.size());
  auto pit = std::ranges::begin(payloads);
  detail::inv_forest_fill_<version_v, true>(
      ret, forest.range(), fill_cursors,
      [&dret, &bijective_edge_map,
       &pit](uintlen_t rindex, edge_id_t<version_v> edge_id) noexcept {
        dret[rindex] = *pit;
        (void)++pit;
        bijective_edge_map[rindex] = edge_id.index;
      });
  return {std::move(ret), {std::move(dret), std::move(bijective_edge_map)}};
}

};     // namespace mjz::graph_ns
#endif // MJZ_SRC_GRAPH_inverse_FILE_
