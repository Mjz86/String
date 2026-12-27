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
// usage_traversal.hpp — first-time-user UX exercise of four graph headers:
//   mjz_lib/graph/search.hpp   (BFS / DFS / dominance-interval / unreachable
//   faces) mjz_lib/graph/reach.hpp     (reachability_checker_t)
//   mjz_lib/graph/dijkstra.hpp  (shortest-path faces, events, A*)
//   mjz_lib/graph/dsu.hpp       (disjoint_set_union_t)
// All quoted includes are TRUE RELATIVE paths from this file (no -I flags).

#ifndef MJZ_UX_TRAVERSAL_USAGE_FILE_
#define MJZ_UX_TRAVERSAL_USAGE_FILE_

#include "../../../csr.hpp" // make_basic_forest / basic_forest_t (CSR builder)
#include "../../../dijkstra.hpp" // shortest-path faces
#include "../../../dsu.hpp"      // disjoint_set_union_t
#include "../../../reach.hpp"    // reachability_checker_t
#include "../../../search.hpp"   // BFS / DFS / dominance / unreachable faces

namespace ux_trav_ns {

namespace g = mjz::graph_ns;
inline constexpr mjz::version_t V = mjz::version_t{};
using uvec = std::vector<g::uintlen_t>;

struct ux_ctx_t {
  unsigned total{};
  unsigned failed{};
};

inline void ux_check(ux_ctx_t &ctx, bool ok, const char *what) {
  ++ctx.total;
  std::printf("[%s] check %u: %s\n", ok ? "PASS" : "FAIL", ctx.total, what);
  if (!ok)
    ++ctx.failed;
}

inline bool ux_vec_eq(const uvec &a, const uvec &b) {
  return a.size() == b.size() && std::equal(a.begin(), a.end(), b.begin());
}

// ---- hand-checkable graphs (CSR via rows-of-targets) ----
// chain graph: 0->{1,2} 1->{3} 2->{3} 3->{4} 4->{} 5->{} (5 is unreachable)
inline std::vector<uvec> ux_rows_chain() {
  return {{1, 2}, {3}, {3}, {4}, {}, {}};
}
// edge-kind graph: tree/back/forward/cross edge demo (node 3 isolated)
inline std::vector<uvec> ux_rows_dfs_kinds() {
  return {{1, 4, 2}, {2}, {0}, {}, {}, {2}};
}
// irreducible edge 2->1: 0->{1,2} 1->{2} 2->{1}
inline std::vector<uvec> ux_rows_irreducible() { return {{1, 2}, {2}, {1}}; }
// dominator-tree rows of the chain graph (idom = [0,0,0,0,3,-1])
inline std::vector<uvec> ux_rows_dom_forest() {
  return {{1, 2, 3}, {}, {}, {4}, {}, {}};
}

// ================= dsu.hpp =================
inline void ux_dsu(ux_ctx_t &ctx) {
  // contract discovered in header: user supplies parent_then_rank storage;
  // >= 2n entries -> ranked flavor, n entries -> rankless flavor.
  g::disjoint_set_union_t<V, uvec> d{};
  d.parent_then_rank = uvec(12, 0);
  d.init(6);
  ux_check(ctx, d.get_range_size() == 6 && d.has_ranks(),
           "dsu init(6) on 2x-sized storage: range 6, ranks on");
  ux_check(ctx, d.find_and_cache_root(0) == 0 && d.find_no_cache_root(3) == 3,
           "dsu find_no_cache_root / find_and_cache_root of singleton");
  bool merged = d.find_and_unite_root(0, 1);
  ux_check(ctx, merged && d.is_united(0, 1) && d.get_parent(1) == 0,
           "dsu find_and_unite_root(0,1) merges; is_united + get_parent agree");
  ux_check(ctx, !d.find_and_unite_root(1, 0),
           "dsu re-union of same class returns false");
  d.find_and_unite_root(2, 3);
  d.find_and_unite_root(0, 2);
  ux_check(ctx, d.is_united(3, 1) && !d.is_united(4, 0),
           "dsu transitive unions; untouched node 4 separate");
  ux_check(ctx, d.get_rank(4) == 0, "dsu get_rank of untouched node is 0");
  ux_check(ctx, !d.find_and_unite_root(5, 5), "dsu self-union returns false");

  g::disjoint_set_union_t<V, uvec> d2{};
  d2.parent_then_rank = uvec(4, 0);
  d2.init(4);
  bool m2 = d2.rankless_find_and_unite_root(0, 1);
  bool m3 = d2.rankless_find_and_unite_root(1, 2);
  ux_check(
      ctx,
      !d2.has_ranks() && m2 && m3 && d2.is_united(2, 0) && !d2.is_united(3, 0),
      "dsu n-sized storage: rankless flavor + rankless_find_and_unite_root");
}

// ================= search.hpp: BFS =================
inline void ux_bfs(ux_ctx_t &ctx) {
  auto G = g::make_basic_forest<V>(ux_rows_chain());
  auto noop = [](auto &&...) noexcept {};

  // face 1: calculate_breadth_first_levels_and_parent (3-arg entry callback)
  uvec level(6, 0), order(6, 0), parent(6, 0);
  uvec entries{0};
  uvec entry_nodes, tree_edges, visited_edges;
  auto [max_level, visited_count] =
      g::calculate_breadth_first_levels_and_parent<V>(
          level, order, parent, G, entries,
          [&](g::uintlen_t, g::uintlen_t node, g::uintlen_t) noexcept {
            entry_nodes.push_back(node);
          },
          [&](g::edge_id_t<V> e) noexcept { tree_edges.push_back(e.index); },
          [&](g::edge_id_t<V> e) noexcept {
            visited_edges.push_back(e.index);
          });
  ux_check(ctx, max_level == 4 && visited_count == 5,
           "bfs levels+parent: {max_level=4, visited=5}");
  ux_check(ctx, ux_vec_eq(level, uvec{1, 2, 2, 3, 4, 0}),
           "bfs levels+parent: level row [1,2,2,3,4,0]");
  ux_check(ctx,
           parent[0] == (g::uintlen_t)-1 && parent[1] == 0 && parent[2] == 0 &&
               parent[3] == 1 && parent[4] == 3,
           "bfs levels+parent: parent row [-1,0,0,1,3]");
  ux_check(ctx, ux_vec_eq(entry_nodes, uvec{0, 1, 2, 3, 4}),
           "bfs levels+parent: entry order 0,1,2,3,4");
  ux_check(ctx,
           ux_vec_eq(tree_edges, uvec{0, 1, 2, 4}) &&
               ux_vec_eq(visited_edges, uvec{3}),
           "bfs levels+parent: tree edges {0,1,2,4}, visited-edge {3}");

  // multi-root entries: isolated node 5 becomes its own root
  uvec level2(6, 0), order2(6, 0), parent2(6, 0);
  uvec all_entries{0, 1, 2, 3, 4, 5};
  auto [ml2, vc2] = g::calculate_breadth_first_levels_and_parent<V>(
      level2, order2, parent2, G, all_entries, noop, noop, noop);
  ux_check(ctx, ml2 == 4 && vc2 == 6 && level2[5] == 1,
           "bfs multi-root: all 6 visited, isolated node at level 1");

  // face 2: calculate_breadth_first_levels_no_parent (2-arg entry callback)
  uvec level3(6, 0), order3(6, 0);
  uvec entry3;
  auto [ml3, vc3] = g::calculate_breadth_first_levels_no_parent<V>(
      level3, order3, G, entries,
      [&](g::uintlen_t node, g::uintlen_t) noexcept { entry3.push_back(node); },
      noop, noop);
  ux_check(ctx,
           ml3 == 4 && vc3 == 5 && ux_vec_eq(level3, uvec{1, 2, 2, 3, 4, 0}) &&
               ux_vec_eq(entry3, uvec{0, 1, 2, 3, 4}),
           "bfs no-parent: same levels/visited, 2-arg entry cb");

  // degenerate: self-loop-only graph
  auto S = g::make_basic_forest<V>(std::vector<uvec>{{0}});
  uvec sl(1, 0), so(1, 0), sp(1, 0);
  uvec self_seen;
  auto [mls, vcs] = g::calculate_breadth_first_levels_and_parent<V>(
      sl, so, sp, S, uvec{0}, noop, noop,
      [&](g::edge_id_t<V> e) noexcept { self_seen.push_back(e.index); });
  ux_check(ctx, mls == 1 && vcs == 1 && ux_vec_eq(self_seen, uvec{0}),
           "bfs self-loop: 1 node level 1, self edge via visited-edge cb");

  // degenerate: empty graph
  auto E = g::make_basic_forest<V>(std::vector<uvec>{});
  auto [mle, vce] = g::calculate_breadth_first_levels_no_parent<V>(
      uvec{}, uvec{}, E, uvec{}, noop, noop, noop);
  ux_check(ctx, mle == 0 && vce == 0, "bfs empty graph: returns {0,0}");
}

// ================= search.hpp: DFS =================
inline void ux_dfs(ux_ctx_t &ctx) {
  auto H = g::make_basic_forest<V>(ux_rows_dfs_kinds());
  uvec b(6, 0), e(6, 0), p(6, 0);
  uvec entries{0, 5};
  uvec entry_nodes, exit_nodes, tree_e, back_e, cross_e, fwd_e;
  g::uintlen_t timer = g::calculate_depth_first_intervals<V>(
      b, e, p, H, entries,
      [&](g::uintlen_t, g::uintlen_t node, g::uintlen_t) noexcept {
        entry_nodes.push_back(node);
      },
      [&](g::edge_id_t<V> ed) noexcept { tree_e.push_back(ed.index); },
      [&](g::edge_id_t<V> ed) noexcept { back_e.push_back(ed.index); },
      [&](g::edge_id_t<V> ed) noexcept { cross_e.push_back(ed.index); },
      [&](g::edge_id_t<V> ed) noexcept { fwd_e.push_back(ed.index); },
      [&](g::uintlen_t, g::uintlen_t node, g::uintlen_t) noexcept {
        exit_nodes.push_back(node);
      });
  ux_check(ctx, timer == 10,
           "dfs intervals: timer==10 (2 events per 5 visited nodes)");
  ux_check(ctx,
           ux_vec_eq(b, uvec{1, 2, 3, 0, 6, 9}) &&
               ux_vec_eq(e, uvec{8, 5, 4, 0, 7, 10}),
           "dfs intervals: begin/end rows");
  ux_check(ctx,
           ux_vec_eq(entry_nodes, uvec{0, 1, 2, 4, 5}) &&
               ux_vec_eq(exit_nodes, uvec{2, 1, 4, 0, 5}),
           "dfs entry/exit node order (entry 0,1,2,4,5 / exit 2,1,4,0,5)");
  ux_check(ctx, ux_vec_eq(tree_e, uvec{0, 3, 1}),
           "dfs tree edges fire in order {0,3,1}");
  ux_check(ctx,
           ux_vec_eq(back_e, uvec{4}) && ux_vec_eq(fwd_e, uvec{2}) &&
               ux_vec_eq(cross_e, uvec{5}),
           "dfs edge classification: back {4}, forward {2}, cross {5}");
  ux_check(ctx, b[3] == 0 && e[3] == 0,
           "dfs: isolated node 3 keeps zero intervals (unvisited)");

  // face: no-callback overload
  uvec b2(6, 0), e2(6, 0), p2(6, 0);
  g::uintlen_t t2 =
      g::calculate_depth_first_intervals<V>(b2, e2, p2, H, entries);
  ux_check(ctx, t2 == timer && ux_vec_eq(b2, b) && ux_vec_eq(e2, e),
           "dfs no-callback overload agrees with callback face");

  // degenerate: empty graph
  auto Eg = g::make_basic_forest<V>(std::vector<uvec>{});
  g::uintlen_t t0 =
      g::calculate_depth_first_intervals<V>(uvec{}, uvec{}, uvec{}, Eg, uvec{});
  ux_check(ctx, t0 == 0, "dfs empty graph: timer 0");
}

// ================= search.hpp: dominance intervals =================
inline void ux_dominance(ux_ctx_t &ctx) {
  auto dom_forest = g::make_basic_forest<V>(ux_rows_dom_forest());
  uvec idom{0, 0, 0, 0, 3, (g::uintlen_t)-1};

  // face: 2-arg convenience overload (allocates its own outputs)
  auto [db, de] =
      g::calculate_dominance_intervals_given_dominators_and_forest<V>(
          dom_forest, idom);
  ux_check(ctx,
           ux_vec_eq(db, uvec{1, 2, 4, 6, 7, 11}) &&
               ux_vec_eq(de, uvec{10, 3, 5, 9, 8, 12}),
           "dominance intervals (2-arg face): begin/end rows");

  // face: explicit out-arrays + node_entry/node_exit callbacks
  uvec b(6, 0), e(6, 0);
  uvec ent, ext;
  uvec visit{0, 5};
  g::uintlen_t t =
      g::calculate_dominance_intervals_given_dominators_and_forest<V>(
          b, e, dom_forest, idom, visit,
          [&](g::uintlen_t node, g::uintlen_t, g::uintlen_t) noexcept {
            ent.push_back(node);
          },
          [&](g::uintlen_t node, g::uintlen_t, g::uintlen_t) noexcept {
            ext.push_back(node);
          });
  ux_check(ctx,
           t == 12 && ux_vec_eq(b, db) && ux_vec_eq(e, de) &&
               ux_vec_eq(ent, uvec{0, 1, 2, 3, 4, 5}) &&
               ux_vec_eq(ext, uvec{1, 2, 4, 3, 0, 5}),
           "dominance intervals (callback face): same rows + entry/exit order");

  // face: no-callback overload with explicit out-arrays
  uvec b5(6, 0), e5(6, 0);
  g::uintlen_t t5 =
      g::calculate_dominance_intervals_given_dominators_and_forest<V>(
          b5, e5, dom_forest, idom, visit);
  ux_check(ctx, t5 == 12 && ux_vec_eq(b5, db) && ux_vec_eq(e5, de),
           "dominance intervals (5-arg no-callback overload) agrees");

  // face: with depth out-array
  uvec b3(6, 0), e3(6, 0), depth(6, 0);
  g::uintlen_t t3 =
      g::calculate_dominance_intervals_and_depth_given_dominators_and_forest<V>(
          b3, e3, depth, dom_forest, idom, visit);
  ux_check(ctx, t3 == 12 && ux_vec_eq(depth, uvec{1, 2, 2, 2, 3, 0}),
           "dominance intervals + depth: depth row [1,2,2,2,3,0]");
}

// ================= search.hpp: DFS given both dominance intervals
// =================
inline void ux_both_dom(ux_ctx_t &ctx) {
  auto G = g::make_basic_forest<V>(ux_rows_chain());
  uvec dom_b{1, 2, 4, 6, 7, 11}, dom_e{10, 3, 5, 9, 8, 12};
  uvec pdom_b{3, 5, 7, 2, 1, 11}, pdom_e{4, 6, 8, 9, 10, 12};
  uvec b(6, 0), e(6, 0), p(6, 0);
  uvec tree_e, fwd_e, cross_e, tree_str, fwd_str, cross_str;
  g::uintlen_t timer =
      g::calculate_depth_first_intervals_given_both_dominance_intervals<V>(
          dom_b, dom_e, pdom_b, pdom_e, b, e, p, G, uvec{0},
          [](g::uintlen_t, g::uintlen_t, g::uintlen_t) noexcept {},
          [&](g::edge_id_t<V> ed, bool s) noexcept {
            tree_e.push_back(ed.index);
            tree_str.push_back(s ? 1u : 0u);
          },
          [](g::edge_id_t<V>, bool) noexcept {},
          [&](g::edge_id_t<V> ed, bool s) noexcept {
            cross_e.push_back(ed.index);
            cross_str.push_back(s ? 1u : 0u);
          },
          [&](g::edge_id_t<V> ed, bool s) noexcept {
            fwd_e.push_back(ed.index);
            fwd_str.push_back(s ? 1u : 0u);
          },
          [](g::uintlen_t, g::uintlen_t, g::uintlen_t) noexcept {});
  ux_check(ctx,
           timer == 10 && ux_vec_eq(b, uvec{1, 2, 8, 3, 4, 0}) &&
               ux_vec_eq(e, uvec{10, 7, 9, 6, 5, 0}),
           "dfs given both dominance intervals: begin/end rows");
  ux_check(ctx,
           ux_vec_eq(tree_e, uvec{0, 2, 4, 1}) && ux_vec_eq(cross_e, uvec{3}) &&
               fwd_e.empty() && ux_vec_eq(tree_str, uvec{1, 1, 1, 1}) &&
               ux_vec_eq(cross_str, uvec{1}),
           "dfs given both dominance: tree {0,2,4,1} all structured; "
           "cross {3} structured; no forward edges");
}

// ================= search.hpp: unreducibles + unreachable =================
inline void ux_unreducible(ux_ctx_t &ctx) {
  auto I = g::make_basic_forest<V>(ux_rows_irreducible());
  uvec dfs_b{1, 2, 3}, dfs_e{6, 5, 4};
  uvec dom_b{1, 2, 4}, dom_e{6, 3, 5};
  uvec visit{0, 1, 2};

  uvec unred, red;
  g::uintlen_t cnt =
      g::for_each_unreducibles_given_depth_first_and_dominance_intervals<V>(
          dom_b, dom_e, dfs_b, dfs_e, I, visit,
          [&](g::edge_id_t<V> ed) noexcept { unred.push_back(ed.index); },
          [&](g::edge_id_t<V> ed, bool anc, bool dom) noexcept {
            (void)anc;
            (void)dom;
            red.push_back(ed.index);
          });
  ux_check(ctx, cnt == 1 && ux_vec_eq(unred, uvec{3}) && red.size() == 3,
           "for_each_unreducibles: irreducible edge 3 (2->1); 3 reducible");

  g::uintlen_t cnt2 =
      g::count_unreducibles_given_dfs_and_dominance_intervals<V>(
          dom_b, dom_e, dfs_b, dfs_e, I, visit);
  ux_check(ctx, cnt2 == 1, "count_unreducibles == 1");

  g::disjoint_set_union_t<V, uvec> u{};
  u.parent_then_rank = uvec(6, 0);
  g::union_unreducibles_given_depth_first_and_dominance_intervals<V>(
      u, dom_b, dom_e, dfs_b, dfs_e, I, visit);
  ux_check(ctx, u.is_united(1, 2) && !u.is_united(0, 1),
           "union_unreducibles: {1,2} merged, node 0 separate");
}

inline void ux_unreachable(ux_ctx_t &ctx) {
  auto G = g::make_basic_forest<V>(ux_rows_chain());
  uvec unreach;
  g::uintlen_t cnt = g::for_each_unreachable_block<V>(
      G, uvec{0}, [&](g::uintlen_t n) noexcept { unreach.push_back(n); });
  ux_check(ctx, cnt == 1 && ux_vec_eq(unreach, uvec{5}),
           "for_each_unreachable_block from entry 0: node 5");
  g::uintlen_t cnt2 =
      g::for_each_unreachable_block<V>(G, uvec{}, [](g::uintlen_t) noexcept {});
  ux_check(ctx, cnt2 == 6,
           "for_each_unreachable_block with no entries: all 6 unreachable");
}

// ================= dijkstra.hpp =================
inline void ux_dijkstra(ux_ctx_t &ctx) {
  auto W = g::make_basic_forest<V>(ux_rows_chain());
  std::vector<uint32_t> weights{1, 5, 1, 1, 1}; // one weight per CSR edge
  const auto inf = g::distance_inf<V, uint32_t>();

  ux_check(ctx, g::distance_inf<V, uint32_t>() == 0xFFFFFFFFu,
           "distance_inf<uint32_t> == ~0");
  ux_check(ctx, g::distance_inf<V, double>() > 1e300,
           "distance_inf<double> is +inf");

  // face: distances only (node block then edge block)
  auto dists =
      g::calculate_shortest_positive_path_entry_edge_distance<V>(0, W, weights);
  ux_check(ctx,
           dists.size() == 11 && dists[0] == 0 && dists[1] == 1 &&
               dists[2] == 5 && dists[3] == 2 && dists[4] == 3 &&
               dists[5] == inf,
           "dijkstra distances: node block [0,1,5,2,3,inf] (node 5 at inf)");

  // face: parents + distances
  auto [parents, dists2] =
      g::calculate_shortest_positive_path_distanced<V>(0, W, weights);
  ux_check(ctx,
           parents.size() == 6 && parents[0] == (g::uintlen_t)-1 &&
               parents[1] == 0 && parents[2] == 0 && parents[3] == 1 &&
               parents[4] == 3 && parents[5] == (g::uintlen_t)-1,
           "dijkstra distanced: parent row [-1,0,0,1,3,-1]");
  ux_check(ctx, dists2 == dists,
           "dijkstra distanced: distance vector matches plain face");

  // face: parents only
  auto parents2 = g::calculate_shortest_positive_path<V>(0, W, weights);
  ux_check(ctx, parents2 == parents, "dijkstra path face: same parent row");

  // face: raw events (settle order, drop of stale edge, user-owned dist range)
  std::vector<uint32_t> ev(11, inf);
  uvec entry_seq, drop_seq;
  g::calculate_shortest_positive_path_entry_edge_distance_events<V>(
      ev, 0, W, [&](g::edge_id_t<V> ed) noexcept { return weights[ed.index]; },
      [&](g::uintlen_t n) noexcept {
        entry_seq.push_back(n);
        return false;
      },
      [](g::uintlen_t, bool) noexcept { return false; },
      [&](auto we) noexcept {
        drop_seq.push_back(we.index);
        return false;
      },
      [](auto) noexcept { return false; },
      [](g::uintlen_t) noexcept { return false; },
      [](g::uintlen_t) noexcept { return false; });
  ux_check(ctx,
           ux_vec_eq(entry_seq, uvec{0, 1, 3, 4, 2}) &&
               ux_vec_eq(drop_seq, uvec{3}),
           "dijkstra events: settle order 0,1,3,4,2; stale edge 3 dropped");
  ux_check(ctx,
           ev[0] == 0 && ev[1] == 1 && ev[2] == 5 && ev[3] == 2 && ev[4] == 3 &&
               ev[5] == inf,
           "dijkstra events: node distances written to user range");

  // face: reweighted events (zero potentials == plain dijkstra)
  std::vector<uint32_t> ev2(11, inf);
  std::vector<uint32_t> zero_pot(6, 0);
  g::calculate_shortest_positive_path_entry_edge_distance_reweight<V>(
      ev2, 0, W, weights, zero_pot, [](g::uintlen_t) noexcept { return false; },
      [](g::uintlen_t, bool) noexcept { return false; },
      [](auto) noexcept { return false; }, [](auto) noexcept { return false; },
      [](g::uintlen_t) noexcept { return false; },
      [](g::uintlen_t) noexcept { return false; });
  ux_check(ctx, ev2 == dists,
           "dijkstra reweight with zero potentials == plain distances");

  // face: A* path
  auto path = g::calculate_A_start_path<V>(0, 4, W, weights, zero_pot);
  ux_check(ctx, ux_vec_eq(path, uvec{0, 2, 4}),
           "A* zero potential: path edge indices [0,2,4]");
  std::vector<uint32_t> true_h{3, 2, 2, 1, 0, 0};
  auto path2 = g::calculate_A_start_path<V>(0, 4, W, weights, true_h);
  ux_check(ctx, ux_vec_eq(path2, uvec{0, 2, 4}),
           "A* informed potential: same path edge indices");
  ux_check(ctx,
           g::calculate_A_start_path<V>(0, 0, W, weights, zero_pot).empty(),
           "A* entry==exit: empty path");
  ux_check(ctx,
           g::calculate_A_start_path<V>(0, 5, W, weights, zero_pot).empty(),
           "A* unreachable target: empty path");

  // degenerate: 1 node, 0 edges
  auto N1 = g::make_basic_forest<V>(std::vector<uvec>{{}});
  auto d1 = g::calculate_shortest_positive_path_entry_edge_distance<V>(
      0, N1, std::vector<uint32_t>{});
  ux_check(ctx, d1.size() == 1 && d1[0] == 0,
           "dijkstra single-node graph: dist[0]==0");
}

// ================= reach.hpp =================
inline void ux_reach(ux_ctx_t &ctx) {
  // face: constructor from rows-of-targets + can_reach
  g::reachability_checker_t<V> r{ux_rows_chain()};
  ux_check(ctx, r.can_reach(0, 4), "reach can_reach(0,4) on chain graph");
  ux_check(ctx, !r.can_reach(4, 0), "reach can_reach(4,0): direction matters");
  ux_check(ctx, !r.can_reach(0, 5) && !r.can_reach(5, 0),
           "reach: unreachable node 5 unreachable both ways");
  ux_check(ctx, r.can_reach(3, 3), "reach can_reach(u,u) is true");
  ux_check(ctx, r.can_reach(0, 1) && r.can_reach(2, 4),
           "reach can_reach along the chain");

  // face: may_reach / structured_may_reach tri-state
  auto mb = r.may_reach(0, 4);
  ux_check(ctx,
           mb == decltype(mb)::yes &&
               r.structured_may_reach(0, 4) == decltype(mb)::yes,
           "reach may_reach/structured_may_reach(0,4) == yes");

  // SCC-flavored graph: 2-cycle {0,1} and isolated 2
  std::vector<uvec> rows2{{1}, {0}, {}};
  g::reachability_checker_t<V> c{rows2};
  ux_check(ctx, c.can_reach(0, 1) && c.can_reach(1, 0) && c.can_reach(0, 0),
           "reach 2-cycle: mutually reachable");
  ux_check(ctx, !c.can_reach(0, 2) && !c.can_reach(2, 0),
           "reach: isolated node unreachable both ways");
}

inline int ux_traversal_impl() {
  ux_ctx_t ctx{};
  ux_dsu(ctx);
  ux_bfs(ctx);
  ux_dfs(ctx);
  ux_dominance(ctx);
  ux_both_dom(ctx);
  ux_unreducible(ctx);
  ux_unreachable(ctx);
  ux_dijkstra(ctx);
  ux_reach(ctx);
  std::printf("ux_traversal: %u/%u checks passed, %u failed\n",
              ctx.total - ctx.failed, ctx.total, ctx.failed);
  return int(ctx.failed);
}

} // namespace ux_trav_ns

// single entry point for the driver TU
inline int ux_traversal() { return ux_trav_ns::ux_traversal_impl(); }

#endif // MJZ_UX_TRAVERSAL_USAGE_FILE_
