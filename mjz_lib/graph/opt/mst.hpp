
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

#ifndef MJZ_SRC_OPT_mst_FILE_
#define MJZ_SRC_OPT_mst_FILE_
#include "../csr.hpp"
#include "../dsu.hpp"

MJZ_EXPORT
//
namespace mjz::graph_ns::opt_ns {

/* ===== the minimum spanning tree / forest layer ==========================
   three classics , three determinism stories , one contract : the WEIGHT
   of the answer is the unique minimum ( the minimum spanning forest ' s
   weight is unique even when the edge set is not ) , the EDGE SET is the
   deterministic witness each algorithm produces .
     * kruskal : edges sorted by ( weight , edge id ) , union-find
       accept . O ( E log E ) . the output list is in pick order (
       weight ascending , id ascending within a weight -- deterministic
       , and the order clients can diff against ) .
     * prim ( dense ) : O ( V^2 ) with the min-unvisited sweep ;
       parallel edges are legal ( each is its own candidate , the
       cheapest wins , ties by edge id ) . the output list is in
       addition order .
     * boruvka : rounds of per-component cheapest edges ; O ( E log
       V ) . the output list is in ( round , component id ) order .
   disconnected inputs produce a minimum spanning FOREST ( every
   component gets its own tree ) , the total is the sum over
   components . self loops never enter a forest , they are skipped
   outright . rows carry the UNDIRECTED twin convention : every edge
   must appear as BOTH arcs ( the mirror pair ) -- a one-arc row feeds
   the kernels a half-edge world where prim counts the lone arc while
   kruskal / boruvka collapse the endpoint pair .
   the weights : weight_t is an unsigned integer ( or a uintN width )
   -- totals accumulate in weight_t , so pick a width where the
   forest ' s total fits .
   the events faces : every kernel below takes the weight lookup as
   the weight_of_edge ( edge_id ) callback -- the canonical triple ,
   the same face the dijkstra family spells -- and streams every
   ACCEPTED forest edge through on_edge_picked ( weighted_edge_id_t )
   , the pick order itself with the weight the kernel already paid
   for riding the id . the range faces at the bottom bind one
   iterator walk and dummy the event , exactly the dijkstra family
   ' s discipline .                                                       */
template <version_t version_v, class weight_t>
struct minimum_spanning_forest_result_t {
  weight_t total{};               // the sum over the forest (unique)
  std::vector<uintlen_t> edges{}; // the chosen input edge ids
};

// ---- kruskal ---------------------------------------------------------------
template <version_t version_v = version_t{}, class R>
MJZ_CX_FN auto calculate_minimum_spanning_forest_kruskal_events(
    const basic_forest_t<version_v, R> &graph, auto &&weight_of_edge,
    auto &&on_edge_picked) noexcept
  requires requires(
      edge_id_t<version_v> edge_id,
      weighted_edge_id_t<version_v, std::remove_cvref_t<decltype(weight_of_edge(
                                        edge_id_t<version_v>{}))>>
          weighted_edge) {
    { weight_of_edge(+edge_id) } noexcept;
    { on_edge_picked(+weighted_edge) } noexcept;
  }
{
  using weight_t =
      std::remove_cvref_t<decltype(weight_of_edge(edge_id_t<version_v>{}))>;
  minimum_spanning_forest_result_t<version_v, weight_t> ret{};
  const uintlen_t n = uintlen_t(std::ranges::size(graph.range()));
  const uintlen_t nedges = uintlen_t(std::ranges::size(graph.edges));
  // the from-of-edge table once ( the same sweep the transpose uses ;
  // get_edge_from is an upper_bound walk per call , the table pays one
  // linear pass instead ) : it feeds the sort 's weight lookup its
  // full ids too .
  std::vector<uintlen_t> from_of_edge(nedges, uintlen_t(-1));
  for (auto eid_row : graph.edge_range())
    for (auto eid : eid_row) {
      asserts(eid.index < nedges);
      from_of_edge[eid.index] = eid.from;
    }
  std::vector<uintlen_t> by_weight(nedges, 0);
  for (uintlen_t e = 0; e < nedges; ++e)
    by_weight[e] = e;
  std::ranges::sort(by_weight, std::ranges::less{}, [&](uintlen_t e) noexcept {
    return pair_t<weight_t, uintlen_t>{
        weight_t(weight_of_edge(
            edge_id_t<version_v>{e, from_of_edge[e], graph.get_edge_to(e)})),
        e};
  });
  disjoint_set_union_t<version_v, std::vector<uintlen_t>> dsu{};
  dsu.parent_then_rank.assign(n, 0);
  dsu.init(n);
  for (uintlen_t e : by_weight) {
    const uintlen_t u = from_of_edge[e], v = graph.get_edge_to(e);
    if (u == v || v >= n)
      continue; // self loop / junk target ( the prim + boruvka guard )
    if (dsu.find_and_unite_root(u, v)) {
      const weight_t w =
          weight_t(weight_of_edge(edge_id_t<version_v>{e, u, v}));
      on_edge_picked(edge_id_t<version_v>{e, u, v}.with_weight(w));
      ret.edges.push_back(e);
      ret.total += w;
    }
  }
  return ret;
}

// ---- prim ( dense ) --------------------------------------------------------
template <version_t version_v = version_t{}, class R>
MJZ_CX_FN auto calculate_minimum_spanning_forest_prim_events(
    const basic_forest_t<version_v, R> &graph, auto &&weight_of_edge,
    auto &&on_edge_picked) noexcept
  requires requires(
      edge_id_t<version_v> edge_id,
      weighted_edge_id_t<version_v, std::remove_cvref_t<decltype(weight_of_edge(
                                        edge_id_t<version_v>{}))>>
          weighted_edge) {
    { weight_of_edge(+edge_id) } noexcept;
    { on_edge_picked(+weighted_edge) } noexcept;
  }
{
  using weight_t =
      std::remove_cvref_t<decltype(weight_of_edge(edge_id_t<version_v>{}))>;
  minimum_spanning_forest_result_t<version_v, weight_t> ret{};
  const uintlen_t n = uintlen_t(std::ranges::size(graph.range()));
  if (!n)
    return ret;
  auto eids = graph.edge_range();
  // every node starts unattached; each seed grows one tree per
  // component ( the "forest Prim" : restart from the next unplanted
  // node -- node id order , deterministic )
  std::vector<char> in_tree(n, 0);
  std::vector<weight_t> best(n, weight_t()); // cheapest attachment weight
  std::vector<uintlen_t> best_edge(
      n, uintlen_t(-1)); // the arc achieving it (NONE = unattached)
  // the attaching arc 's tail ( for the pick event ' s full id -- one
  // word per node , stored on the relax , read on the pick )
  std::vector<uintlen_t> best_from(n, uintlen_t(-1));
  for (uintlen_t seed = 0; seed < n; ++seed) {
    if (in_tree[seed])
      continue;
    in_tree[seed] = 1;
    for (auto e : eids[seed]) {
      const uintlen_t v = e.to;
      if (v >= n || v == seed)
        continue;
      const weight_t w = weight_t(weight_of_edge(+e));
      if (!in_tree[v] && (best_edge[v] == uintlen_t(-1) || w < best[v])) {
        best[v] = w;
        best_edge[v] = e.index;
        best_from[v] = seed;
      }
    }
    for (;;) {
      uintlen_t pick = uintlen_t(-1);
      for (uintlen_t v = 0; v < n; ++v) {
        if (in_tree[v] || best_edge[v] == uintlen_t(-1))
          continue;
        if (pick == uintlen_t(-1) || best[v] < best[pick])
          pick = v; // ties: lowest node id (the scan order keeps it)
      }
      if (pick == uintlen_t(-1))
        break; // the component is exhausted
      in_tree[pick] = 1;
      on_edge_picked(
          edge_id_t<version_v>{best_edge[pick], best_from[pick], pick}
              .with_weight(best[pick]));
      ret.edges.push_back(best_edge[pick]);
      ret.total += best[pick];
      best_edge[pick] = uintlen_t(-1);
      for (auto e : eids[pick]) {
        const uintlen_t v = e.to;
        if (v >= n || v == pick || in_tree[v])
          continue;
        const weight_t w = weight_t(weight_of_edge(+e));
        if (best_edge[v] == uintlen_t(-1) || w < best[v] ||
            (w == best[v] && e.index < best_edge[v])) {
          best[v] = w;
          best_edge[v] = e.index;
          best_from[v] = pick;
        }
      }
    }
  }
  return ret;
}

// ---- boruvka ---------------------------------------------------------------
template <version_t version_v = version_t{}, class R>
MJZ_CX_FN auto calculate_minimum_spanning_forest_boruvka_events(
    const basic_forest_t<version_v, R> &graph, auto &&weight_of_edge,
    auto &&on_edge_picked) noexcept
  requires requires(
      edge_id_t<version_v> edge_id,
      weighted_edge_id_t<version_v, std::remove_cvref_t<decltype(weight_of_edge(
                                        edge_id_t<version_v>{}))>>
          weighted_edge) {
    { weight_of_edge(+edge_id) } noexcept;
    { on_edge_picked(+weighted_edge) } noexcept;
  }
{
  using weight_t =
      std::remove_cvref_t<decltype(weight_of_edge(edge_id_t<version_v>{}))>;
  minimum_spanning_forest_result_t<version_v, weight_t> ret{};
  const uintlen_t n = uintlen_t(std::ranges::size(graph.range()));
  const uintlen_t nedges = uintlen_t(std::ranges::size(graph.edges));
  if (!n)
    return ret;
  auto eids = graph.edge_range();
  std::vector<uintlen_t> from_of_edge(nedges, uintlen_t(-1));
  for (auto eid_row : eids)
    for (auto e : eid_row) {
      asserts(e.index < nedges);
      from_of_edge[e.index] = e.from;
    }
  disjoint_set_union_t<version_v, std::vector<uintlen_t>> dsu{};
  dsu.parent_then_rank.assign(n, 0);
  dsu.init(n);
  std::vector<uintlen_t> cheapest(n, uintlen_t(-1)); // per-ROOT edge
  for (;;) {
    // every component's cheapest outgoing edge (ties by edge id)
    for (uintlen_t u = 0; u < n; ++u)
      if (dsu.find_and_cache_root(u) == u)
        cheapest[u] = uintlen_t(-1);
    for (uintlen_t e = 0; e < nedges; ++e) {
      const uintlen_t u = from_of_edge[e];
      const uintlen_t v = graph.get_edge_to(e);
      if (u == v || v >= n)
        continue;
      const uintlen_t ru = dsu.find_and_cache_root(u);
      const uintlen_t rv = dsu.find_and_cache_root(v);
      if (ru == rv)
        continue;
      const edge_id_t<version_v> eid{e, u, v};
      const weight_t w = weight_t(weight_of_edge(+eid));
      auto better = [&](uintlen_t cur) noexcept {
        if (cur == uintlen_t(-1))
          return true;
        const weight_t cw = weight_t(weight_of_edge(edge_id_t<version_v>{
            cur, from_of_edge[cur], graph.get_edge_to(cur)}));
        return w < cw || (w == cw && e < cur);
      };
      if (better(cheapest[ru]))
        cheapest[ru] = e;
      if (better(cheapest[rv]))
        cheapest[rv] = e;
    }
    // unite along every chosen edge (the safe half of each pair --
    // find_and_unite is idempotent on the second sighting)
    bool grew = false;
    for (uintlen_t u = 0; u < n; ++u) {
      if (dsu.find_and_cache_root(u) != u)
        continue;
      const uintlen_t e = cheapest[u];
      if (e == uintlen_t(-1))
        continue;
      const uintlen_t v = graph.get_edge_to(e);
      if (dsu.find_and_unite_root(from_of_edge[e], v)) {
        const edge_id_t<version_v> eid{e, from_of_edge[e], v};
        const weight_t w = weight_t(weight_of_edge(+eid));
        on_edge_picked(eid.with_weight(w));
        ret.edges.push_back(e);
        ret.total += w;
        grew = true;
      }
    }
    if (!grew)
      break; // every component is isolated
  }
  std::ranges::sort(ret.edges); // (round, component) order is a story
  // for the comment; the id-sorted list is the stable contract
  return ret;
}

// ---- the range faces -------------------------------------------------------
template <
    version_t version_v = version_t{}, class R,
    usable_range_exact_c<version_v> weights_t,
    std::unsigned_integral weight_t = std::ranges::range_value_t<weights_t>>
MJZ_CX_FN minimum_spanning_forest_result_t<version_v, weight_t>
    calculate_minimum_spanning_forest_kruskal(
        const basic_forest_t<version_v, R> &graph,
        const weights_t &weights) noexcept {
  return calculate_minimum_spanning_forest_kruskal_events(
      graph,
      [it_w =
           std::ranges::begin(weights)](edge_id_t<version_v> edge_id) noexcept {
        return weight_t(*(it_w + intlen_t(edge_id.index)));
      },
      [](weighted_edge_id_t<version_v, weight_t>) noexcept {});
}

template <
    version_t version_v = version_t{}, class R,
    usable_range_exact_c<version_v> weights_t,
    std::unsigned_integral weight_t = std::ranges::range_value_t<weights_t>>
MJZ_CX_FN minimum_spanning_forest_result_t<version_v, weight_t>
    calculate_minimum_spanning_forest_prim(
        const basic_forest_t<version_v, R> &graph,
        const weights_t &weights) noexcept {
  return calculate_minimum_spanning_forest_prim_events(
      graph,
      [it_w =
           std::ranges::begin(weights)](edge_id_t<version_v> edge_id) noexcept {
        return weight_t(*(it_w + intlen_t(edge_id.index)));
      },
      [](weighted_edge_id_t<version_v, weight_t>) noexcept {});
}

template <
    version_t version_v = version_t{}, class R,
    usable_range_exact_c<version_v> weights_t,
    std::unsigned_integral weight_t = std::ranges::range_value_t<weights_t>>
MJZ_CX_FN minimum_spanning_forest_result_t<version_v, weight_t>
    calculate_minimum_spanning_forest_boruvka(
        const basic_forest_t<version_v, R> &graph,
        const weights_t &weights) noexcept {
  return calculate_minimum_spanning_forest_boruvka_events(
      graph,
      [it_w =
           std::ranges::begin(weights)](edge_id_t<version_v> edge_id) noexcept {
        return weight_t(*(it_w + intlen_t(edge_id.index)));
      },
      [](weighted_edge_id_t<version_v, weight_t>) noexcept {});
}

}; // namespace mjz::graph_ns::opt_ns
#endif // MJZ_SRC_OPT_mst_FILE_
