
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

#ifndef MJZ_SRC_OPT_matching_FILE_
#define MJZ_SRC_OPT_matching_FILE_
#include "../csr.hpp"
#include "base.hpp"

MJZ_EXPORT
//
namespace mjz::graph_ns::opt_ns {

/* ===== the matching layer ==================================================
   the bipartite and general matching set :
     * bipartite maximum matching over a left-rows relation ( left
       row l ' s slots list right ids -- the same bipartite shape
       make_basic_inv_forest_ universe transposes ) . two engines :
       hopcroft-karp ( the O ( E sqrt ( V ) ) layered engine ) and
       kuhn ' s augmenting path ( the O ( V * E ) classic , kept as
       the family ' s simple sibling -- and as the fuzzer ' s
       independent cross-check ) .
     * konig ' s minimum vertex cover of the same bipartite graph ,
       read off a maximum matching by the alternating-reachability
       sweep ( | cover | == | matching | -- the duality the fuzzer
       pins ) .
     * the minimum path cover of a DAG ( dilworth ' s lens ) : the
       fewest vertex-disjoint paths covering the nodes = n - a
       maximum bipartite matching over the split graph ( tails x
       heads ) ; the chains are walked off the matched succ / pred
       pairing .
     * general maximum matching ( edmonds ' blossoms ) over a
       symmetric CSR graph : one alternating search per exposed
       vertex , the odd cycles melted into even supernodes in place
       ( a base union-find and re-pointed parents -- no graph is
       ever rebuilt ) , iterative .
   the conventions . bipartite input : left_rows [ l ] lists right
   ids ( duplicates legal -- they are separate adjacency slots ) ,
   right_count sizes the right space . general input : the graph is
   undirected -- every edge must appear in BOTH endpoint rows (
   each direction is a separate arc of the same undirected edge ;
   parallel arcs and self loops are tolerated , self loops never
   match ) . none_v marks the unmatched .
   the events faces : the bipartite kernels take the relation as
   the two callbacks right_of_slot ( + left_index , + slot_index )
   and slot_count ( + left_index ) -- the container never has to be
   materialized ( a slot answering none_v rides the junk rule , it
   is the caller ' s own skip ) -- and stream every newly paired (
   left , right ) through on_augment ( + left_index , +right_index
   ) as the augmenting paths land . the blossom kernel streams its
   re-pairs the same way . the plain faces bind the rows container
   and dummy the event .                                       */
template <version_t version_v = version_t{}>
struct bipartite_matching_result_t {
  std::vector<uintlen_t> right_of_left{}; // none_v = free
  std::vector<uintlen_t> left_of_right{}; // none_v = free
  uintlen_t size{};
};
template <version_t version_v = version_t{}> struct maximum_matching_result_t {
  std::vector<uintlen_t> mate{}; // none_v = unmatched (undirected)
  uintlen_t size{};
};

// ---- the shared alternating-path walk ---------------------------------------
// Hopcroft-Karp 's layered walk and Kuhn 's plain walk are ONE walk :
// the iterative ( node , cursor ) frame stack ( the recursion kept
// explicit ) , the trail of the chosen ( left , right ) steps , and the
// re pairing + the reporting on success . the policy is one predicate ,
// descend ( l , r , matched left ) -- the layers answer it for
// Hopcroft-Karp , the visited marks for Kuhn . the frames / the trail
// are the caller 's scratch ( reused across roots , one clear inside ) .
template <version_t version_v = version_t{}>
MJZ_CX_FN bool bipartite_augmenting_walk_(
    bipartite_matching_result_t<version_v> &ret, uintlen_t root,
    uintlen_t right_count, auto &&right_of_slot, auto &&slot_count,
    auto &&descend, auto &&on_augment, std::vector<uintlen_t> &frame_node,
    std::vector<uintlen_t> &frame_cursor,
    std::vector<pair_t<uintlen_t, uintlen_t>> &trail) noexcept {
  frame_node.clear();
  frame_cursor.clear();
  trail.clear();
  frame_node.push_back(root);
  frame_cursor.push_back(0);
  while (!frame_node.empty()) {
    const uintlen_t l = frame_node.back();
    if (frame_cursor.back() >= slot_count(+l)) {
      // exhausted: backtrack ( the step that led here is abandoned )
      frame_node.pop_back();
      frame_cursor.pop_back();
      if (!trail.empty() && !frame_node.empty())
        trail.pop_back();
      continue;
    }
    const uintlen_t r = right_of_slot(+l, +frame_cursor.back()++);
    if (r >= right_count)
      continue; // junk slot (none_v included): skipped, not fatal
    const uintlen_t l2 = ret.left_of_right[r];
    if (l2 == none_v) {
      // augmenting path found: re-pair the trail plus this step
      trail.push_back({l, r});
      for (const auto &[li, ri] : trail) {
        ret.right_of_left[li] = ri;
        ret.left_of_right[ri] = li;
        on_augment(+li, +ri);
      }
      ret.size++;
      return true;
    }
    if (descend(+l, +r, +l2)) {
      // follow the matched left node ( the policy said so )
      trail.push_back({l, r});
      frame_node.push_back(l2);
      frame_cursor.push_back(0);
    }
  }
  return false;
}

// ---- hopcroft-karp ---------------------------------------------------------
template <version_t version_v = version_t{}>
MJZ_CX_FN bipartite_matching_result_t<version_v>
    calculate_maximum_bipartite_matching_events(uintlen_t left_count,
                                                uintlen_t right_count,
                                                auto &&right_of_slot,
                                                auto &&slot_count,
                                                auto &&on_augment) noexcept
  requires requires(uintlen_t left_index, uintlen_t slot_index,
                    uintlen_t right_index) {
    {
      right_of_slot(+left_index, +slot_index)
    } noexcept -> std::same_as<uintlen_t>;
    { slot_count(+left_index) } noexcept -> std::same_as<uintlen_t>;
    { on_augment(+left_index, +right_index) } noexcept;
  }
{
  bipartite_matching_result_t<version_v> ret{};
  const uintlen_t nl = left_count;
  ret.right_of_left.assign(nl, none_v);
  ret.left_of_right.assign(right_count, none_v);
  ret.size = 0;
  if (!nl || !right_count)
    return ret;
  std::vector<intlen_t> dist(nl);
  std::vector<uintlen_t> queue(nl);
  auto bfs_layers = [&]() noexcept {
    uintlen_t qh = 0, qt = 0;
    std::ranges::fill(dist, -1);
    for (uintlen_t l = 0; l < nl; ++l) {
      if (ret.right_of_left[l] == none_v) {
        dist[l] = 0;
        queue[qt++] = l;
      }
    }
    while (qh < qt) {
      const uintlen_t l = queue[qh++];
      for (uintlen_t k = 0; k < slot_count(+l); ++k) {
        const uintlen_t r = right_of_slot(+l, +k);
        if (r >= right_count)
          continue; // junk slot (none_v included): skipped, not fatal
        const uintlen_t l2 = ret.left_of_right[r];
        if (l2 != none_v && dist[l2] < 0) {
          dist[l2] = dist[l] + 1;
          queue[qt++] = l2;
        }
      }
    }
  };
  // the layered policy : descend exactly one layer down ( dist is the
  // layer ) . the walk and the re pairing are the shared ones .
  std::vector<uintlen_t> frame_node{}, frame_cursor{};
  std::vector<pair_t<uintlen_t, uintlen_t>> trail{};
  auto layered_descend = [&](uintlen_t l, uintlen_t, uintlen_t l2) noexcept {
    return dist[l2] == dist[l] + 1;
  };
  for (;;) {
    bfs_layers();
    uintlen_t augmented = 0;
    for (uintlen_t l = 0; l < nl; ++l) {
      if (ret.right_of_left[l] == none_v && dist[l] == 0)
        augmented +=
            bipartite_augmenting_walk_<version_v>(
                ret, l, right_count, right_of_slot, slot_count, layered_descend,
                on_augment, frame_node, frame_cursor, trail)
                ? 1
                : 0;
    }
    if (!augmented)
      break;
  }
  return ret;
}

// ---- kuhn -------------------------------------------------------------------
// the simple sibling: one DFS per left node, no layers -- O(V*E)
template <version_t version_v = version_t{}>
MJZ_CX_FN bipartite_matching_result_t<version_v>
    calculate_maximum_bipartite_matching_kuhn_events(uintlen_t left_count,
                                                     uintlen_t right_count,
                                                     auto &&right_of_slot,
                                                     auto &&slot_count,
                                                     auto &&on_augment) noexcept
  requires requires(uintlen_t left_index, uintlen_t slot_index,
                    uintlen_t right_index) {
    {
      right_of_slot(+left_index, +slot_index)
    } noexcept -> std::same_as<uintlen_t>;
    { slot_count(+left_index) } noexcept -> std::same_as<uintlen_t>;
    { on_augment(+left_index, +right_index) } noexcept;
  }
{
  bipartite_matching_result_t<version_v> ret{};
  const uintlen_t nl = left_count;
  ret.right_of_left.assign(nl, none_v);
  ret.left_of_right.assign(right_count, none_v);
  ret.size = 0;
  std::vector<char> visited(right_count + 1, 0);
  // the plain policy : every right node is seen once per root ( the
  // visited marks replace the layers ) . the walk and the re pairing
  // are the shared ones .
  std::vector<uintlen_t> frame_node{}, frame_cursor{};
  std::vector<pair_t<uintlen_t, uintlen_t>> trail{};
  auto once_descend = [&](uintlen_t, uintlen_t r, uintlen_t) noexcept {
    if (visited[r])
      return false;
    visited[r] = 1;
    return true;
  };
  for (uintlen_t root = 0; root < nl; ++root) {
    std::ranges::fill(visited, 0);
    bipartite_augmenting_walk_<version_v>(ret, root, right_count, right_of_slot,
                                          slot_count, once_descend, on_augment,
                                          frame_node, frame_cursor, trail);
  }
  return ret;
}

// ---- konig ' s minimum vertex cover
// ------------------------------------------ from a maximum matching: Z = the
// right nodes reachable from free left nodes by alternating paths (free-left ->
// unmatched-right is impossible by maximality, so the sweep alternates
// matched-right -> left -> unmatched-right); the cover is (L \ Z_L) + (R in
// Z_R), and its size equals the matching (the duality). the rows arrive as a
// plain range -- a read-off , not a search : no events face , and the
// walk indexes the caller ' s rows directly ( the container copy the
// port paid is gone ) .
template <version_t version_v = version_t{}>
MJZ_CX_FN std::vector<char> calculate_bipartite_minimum_vertex_cover(
    const auto &left_rows, uintlen_t right_count,
    const bipartite_matching_result_t<version_v> &matching) noexcept {
  const uintlen_t nl = uintlen_t(std::ranges::size(left_rows));
  std::vector<char> zl(nl, 0), zr(right_count, 0);
  std::vector<uintlen_t> stack{};
  for (uintlen_t l = 0; l < nl; ++l) {
    if (matching.right_of_left[l] == none_v) {
      zl[l] = 1;
      stack.push_back(l);
    }
  }
  while (!stack.empty()) {
    const uintlen_t l = stack.back();
    stack.pop_back();
    for (uintlen_t r : left_rows[l]) {
      if (r >= right_count || zr[r])
        continue;
      zr[r] = 1;
      const uintlen_t l2 = matching.left_of_right[r];
      if (l2 != none_v && !zl[l2]) {
        zl[l2] = 1;
        stack.push_back(l2);
      }
    }
  }
  std::vector<char> cover(nl + right_count, 0);
  for (uintlen_t l = 0; l < nl; ++l)
    cover[l] = !zl[l]; // L \ Z
  for (uintlen_t r = 0; r < right_count; ++r)
    cover[nl + r] = zr[r]; // R in Z
  return cover;
}

// ---- edmonds ' blossoms ( general graphs )
// ------------------------------------ THE GENERAL MATCHING, one exposed root
// at a time: an alternating breadth-first search whose ODD vertices would be
// dead ends -- every augmenting path uses their unmatched arcs from the far end
// -- EXCEPT that an even-even arc of one tree closes an odd cycle: a BLOSSOM.
// The blossom is contracted IN PLACE: its members melt into one even
// supernode (base_, a union-find; find_ climbs to the cycle's even
// attachment point, the base), the ODD members join the scan queue --
// the whole cycle's adjacency now hangs off the even side -- and the
// search continues without touching the graph. The melt re-points
// parents along the way: a cycle member's p_ turns from its tree
// parent toward the other side of the closing arc, so the later
// augment walk -- which steps from a re-paired node to the displaced
// mate, then up p_ -- can enter the cycle at ANY member and thread it
// alternately to the base: down one side, across the closing arc, up
// the other (the blossom lemma). Nested blossoms need no special
// case: the melts walk the chains by the STABLE pointers only (an
// odd's original parent, an even's mate -- neither is ever
// re-written), so a new cycle threads straight through the inner
// ones, absorbing their supernodes whole, and the inner wiring keeps
// working for whichever member a later walk enters by.
// `graph` must be symmetric (each undirected edge in both rows);
// parallel arcs are separate slots; self loops never match.
// Complexity: O(V^2 * E) worst case -- library scale by design.
namespace detail {

template <version_t version_v = version_t{}, class R>
MJZ_CX_FN void blossom_solve_(const basic_forest_t<version_v, R> &graph,
                              std::vector<uintlen_t> &mate,
                              auto &&on_augment) noexcept {
  const uintlen_t n = uintlen_t(std::ranges::size(graph.range()));
  mate.assign(n, none_v);
  auto rows = graph.range(); // row slots -> TARGETS
  // p_: the alternating-tree parent -- an odd's p_ is the even that
  // scanned it (an unmatched arc), a fresh even's p_ is its mate (a
  // matched one), and a melted member's p_ is its cycle turn. state_:
  // the ORIGINAL parity (-1 unseen, 0 even, 1 odd) -- melted odds keep
  // theirs; the supernode tells them apart at the queue. base_: the
  // contraction -- a melted node's find_ is its blossom's base
  std::vector<uintlen_t> p_(n, none_v), base_(n, 0);
  std::vector<uintlen_t> queue{}, mark_(n, none_v);
  std::vector<intlen_t> state_(n, -1);
  for (uintlen_t i = 0; i < n; ++i)
    base_[i] = i;
  uintlen_t token = 0;
  auto find_ = [&](uintlen_t x) noexcept {
    while (base_[x] != x) {
      base_[x] = base_[base_[x]];
      x = base_[x];
    }
    return x;
  };
  // the stable up-step: an even climbs through its mate (an odd, one
  // arc up), an odd through its original parent -- neither pointer is
  // ever re-written by a melt, so every chain walk below is immune to
  // whatever the melts have re-pointed
  auto step_up_ = [&](uintlen_t v) noexcept {
    return state_[v] == 0 ? p_[mate[v]] : p_[v];
  };
  // the first common supernode of the two closing endpoints: mark one
  // root chain, sweep the other (both end at the root, which carries
  // the first chain's mark -- the sweep cannot run past it)
  auto lca_ = [&](uintlen_t a, uintlen_t b) noexcept {
    ++token;
    uintlen_t v = a;
    for (;;) {
      mark_[find_(v)] = token;
      if (state_[v] == 0 && mate[v] == none_v)
        break; // the root
      v = step_up_(v);
    }
    v = b;
    for (;;) {
      if (mark_[find_(v)] == token)
        return find_(v);
      v = step_up_(v);
    }
  };
  // the melt: walk the endpoint's chain up to the base, turning every
  // member's p_ toward `other` (the endpoint across the closing arc,
  // then each odd down the cycle side), folding the crossed
  // supernodes into the base and queueing the odds -- interior to an
  // even supernode now, their arcs join the scan
  auto melt_ = [&](uintlen_t x, uintlen_t other, uintlen_t b) noexcept {
    uintlen_t v = x, child = other;
    while (find_(v) != b) {
      const uintlen_t up = step_up_(v); // read BEFORE the re-point
      p_[v] = child;
      base_[find_(v)] = b;
      queue.push_back(v);
      if (state_[v] == 0) {
        const uintlen_t odd = mate[v]; // the odd above, on the cycle
        base_[find_(odd)] = b;
        queue.push_back(odd);
        child = odd;
      } else {
        child = v; // the odd endpoint: the even above turns toward it
      }
      v = up;
    }
  };
  // the augment: re-pair along the alternating path from the exposed
  // end to the root -- each step's partner comes from p_, the
  // partner's displaced mate walks on (the root's mate is free; the
  // walk ends there) . every re-pair is one on_augment event .
  auto augment_ = [&](uintlen_t w) noexcept {
    uintlen_t v = w;
    while (v != none_v) {
      const uintlen_t pv = p_[v];
      const uintlen_t nv = mate[pv];
      mate[v] = pv;
      mate[pv] = v;
      on_augment(+pv, +v);
      v = nv;
    }
  };
  for (uintlen_t root = 0; root < n; ++root) {
    if (mate[root] != none_v)
      continue; // only the exposed start searches
    std::ranges::fill(state_, intlen_t(-1));
    std::ranges::fill(p_, none_v);
    for (uintlen_t i = 0; i < n; ++i)
      base_[i] = i; // the contractions of one search never leak
    queue.clear();
    state_[root] = 0;
    queue.push_back(root);
    bool augmented = false;
    for (uintlen_t qh = 0; qh < queue.size() && !augmented; ++qh) {
      const uintlen_t u = queue[qh];
      for (uintlen_t w : rows[u]) {
        if (w >= n)
          continue; // junk slot: not a neighbor
        if (find_(u) == find_(w))
          continue; // one supernode: a self loop or a cycle interior
        if (state_[w] == 1 && find_(w) == w)
          continue; // a plain odd of another blossom-free tree spot
        if (state_[w] == -1) {
          p_[w] = u;
          if (mate[w] == none_v) {
            augment_(w); // the exposed leaf: the path is open
            augmented = true;
            break;
          }
          state_[w] = 1;
          const uintlen_t x = mate[w];
          if (state_[x] == -1) {
            state_[x] = 0;
            p_[x] = w;
            queue.push_back(x);
          }
          continue;
        }
        // even meets even inside the one tree: an odd cycle closes
        const uintlen_t b = lca_(u, w);
        melt_(u, w, b);
        melt_(w, u, b);
      }
    }
  }
}
} // namespace detail

template <version_t version_v = version_t{}, class R>
MJZ_CX_FN maximum_matching_result_t<version_v>
    calculate_maximum_matching_events(const basic_forest_t<version_v, R> &graph,
                                      auto &&on_augment) noexcept
  requires requires(uintlen_t left_index, uintlen_t right_index) {
    { on_augment(+left_index, +right_index) } noexcept;
  }
{
  maximum_matching_result_t<version_v> ret{};
  const uintlen_t n = uintlen_t(std::ranges::size(graph.range()));
  if (!n)
    return ret;
  detail::blossom_solve_<version_v>(graph, ret.mate, on_augment);
  ret.size = 0;
  for (uintlen_t u = 0; u < n; ++u)
    ret.size += ret.mate[u] != uintlen_t(-1);
  ret.size /= 2;
  return ret;
}

// ---- the minimum path cover of a DAG
// ----------------------------------------- A vertex-disjoint path cover is a
// set of paths touching every node exactly once. Dilworth's lens: matching a
// tail u to the head v it flows into (the split graph's left = tails, right =
// heads, one slot per arc) fuses two paths into one, so the fewest paths is n
// minus a maximum bipartite matching. The reconstruction walks the matched
// succ/pred pairing from every headless node, starts ascending --
// deterministic in the input. The input must be a DAG (the name says
// it: matched arcs cannot cycle on a real DAG, and the walk cap is
// the belt-and-braces guard the capped resolves carry).
// the split relation rides the graph 's own rows through the
// callback face -- the jagged rows copy the port paid is gone (
// self loops and junk slots answer none_v , the kernel ' s junk
// rule skips them ) .
template <version_t version_v = version_t{}> struct min_path_cover_result_t {
  std::vector<uintlen_t> succ_of{};      // node -> successor / none
  traversal_result_t<version_v> paths{}; // the decomposition : row p = the
                                         // p 'th path , path_count ==
                                         // paths.node_count()
};
template <version_t version_v = version_t{}, class R>
MJZ_CX_FN min_path_cover_result_t<version_v> calculate_minimum_path_cover_dag(
    const basic_forest_t<version_v, R> &graph) noexcept {
  min_path_cover_result_t<version_v> ret{};
  const uintlen_t n = uintlen_t(std::ranges::size(graph.range()));
  ret.succ_of.assign(n, none_v);
  if (!n)
    return ret;
  auto rows = graph.range();
  const auto m = calculate_maximum_bipartite_matching_events<version_v>(
      n, n,
      [&](uintlen_t u, uintlen_t k) noexcept -> uintlen_t {
        const uintlen_t v = uintlen_t(rows[u][intlen_t(k)]);
        if (v >= n || v == u)
          return uintlen_t(-1); // junk / self loop: the caller's skip
        return v;
      },
      [&](uintlen_t u) noexcept -> uintlen_t {
        return uintlen_t(std::ranges::size(rows[u]));
      },
      [](uintlen_t, uintlen_t) noexcept {});
  ret.succ_of = m.right_of_left; // none_v where a path ends
  // the chains : every node no match flows into starts one
  std::vector<char> is_head(n, 1);
  for (uintlen_t u = 0; u < n; ++u) {
    const uintlen_t v = ret.succ_of[u];
    if (v != none_v && v < n)
      is_head[v] = 0;
  }
  // the paths pack into the tree 's own CSR face ( the traversal result
  // -- the repo 's canonical two-arena pack , rows via paths.range() ) as
  // they walk ( vertex-disjoint : every node rides exactly one path , so
  // edges is exactly n and the two arenas size themselves -- the jagged
  // rows the port paid are gone )
  ret.paths.edges.reserve(n);
  ret.paths.nodes_index.reserve(n);
  for (uintlen_t s = 0; s < n; ++s) {
    if (!is_head[s])
      continue;
    ret.paths.nodes_index.push_back(uintlen_t(ret.paths.edges.size()));
    uintlen_t u = s, hops = 0;
    for (;;) {
      ret.paths.edges.push_back(u);
      const uintlen_t v = ret.succ_of[u];
      if (v == none_v || v >= n || ++hops >= n)
        break; // path end / junk / the paranoia cap
      u = v;
    }
  }
  return ret;
}

// ---- the plain faces -------------------------------------------------------
template <version_t version_v = version_t{}>
MJZ_CX_FN bipartite_matching_result_t<version_v>
    calculate_maximum_bipartite_matching(const auto &left_rows,
                                         uintlen_t right_count) noexcept {
  auto it_rows = std::ranges::begin(left_rows);
  return calculate_maximum_bipartite_matching_events<version_v>(
      uintlen_t(std::ranges::size(left_rows)), right_count,
      [&](uintlen_t l, uintlen_t k) noexcept -> uintlen_t {
        auto &&row = *(it_rows + intlen_t(l));
        return uintlen_t(*(std::ranges::begin(row) + intlen_t(k)));
      },
      [&](uintlen_t l) noexcept -> uintlen_t {
        auto &&row = *(it_rows + intlen_t(l));
        return uintlen_t(std::ranges::size(row));
      },
      [](uintlen_t, uintlen_t) noexcept {});
}

template <version_t version_v = version_t{}>
MJZ_CX_FN bipartite_matching_result_t<version_v>
    calculate_maximum_bipartite_matching_kuhn(const auto &left_rows,
                                              uintlen_t right_count) noexcept {
  auto it_rows = std::ranges::begin(left_rows);
  return calculate_maximum_bipartite_matching_kuhn_events<version_v>(
      uintlen_t(std::ranges::size(left_rows)), right_count,
      [&](uintlen_t l, uintlen_t k) noexcept -> uintlen_t {
        auto &&row = *(it_rows + intlen_t(l));
        return uintlen_t(*(std::ranges::begin(row) + intlen_t(k)));
      },
      [&](uintlen_t l) noexcept -> uintlen_t {
        auto &&row = *(it_rows + intlen_t(l));
        return uintlen_t(std::ranges::size(row));
      },
      [](uintlen_t, uintlen_t) noexcept {});
}

template <version_t version_v = version_t{}, class R>
MJZ_CX_FN maximum_matching_result_t<version_v> calculate_maximum_matching(
    const basic_forest_t<version_v, R> &graph) noexcept {
  return calculate_maximum_matching_events<version_v>(
      graph, [](uintlen_t, uintlen_t) noexcept {});
}

}; // namespace mjz::graph_ns::opt_ns
#endif // MJZ_SRC_OPT_matching_FILE_
