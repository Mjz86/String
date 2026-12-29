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
SOFTWARE.*/

// s117_lca_family.hpp -- the lca family round ( the s117 worklist 's 15
// faces of opt/lca.hpp ) : the lca_query_t accessor battery --
// depth_of_seat_ , block_min_base_ , sparse_base_ , type_ids_base_ ,
// leftmost_min_seat_ , in_block_argmin_ , sparse_argmin_ , first_occ_of_ ,
// tour_node_ ( public struct members on the built query -- no private face
// on this family , every one CALLED DIRECTLY ) + the dom_lca_detail_ns free
// functions ( make_virtual_root_children_forest_ , for_each_euler_seat_impl_
// , count_virtual_root_reachable_ -- qualified with their real namespace )
// + the public faces ( for_each_lca_euler_tour_seat , make_lca_query ,
// make_lca_query_given_dominators ) , all against plain-C++ brute mirrors :
// the children-forest row decode , the chain-walk reachability count , the
// recursive euler tour ( the +-1 seat law , the 2r-1 length law , the two
// walkers ' identical streams ) , the block / sparse / in-block argmin
// mirrors over the mirror tour depths , the arena layout-base arithmetic ,
// and the all-pairs brute lca ( the junk parents contract : none / past-n
// parents stay out of the forest , the virtual root a separator answering
// none , cycles unreachable ) . arms : the random junk-menu forest ( self
// roots , none , n+1..n+4 , the huge bit , the literal seat-n , in-range
// parents ) , the cfg dominator face ( the lib idoms vs the reference
// oracle 's mirror parents + the first-occurrence depth law ) , single
// node , chain ( the min ( u , v ) closed form ) , star ( the center
// closed form ) , empty forest , the parents cycle , the all-junk board ,
// the literal empty vector ( the guard owns every query ) .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_dom_s117_lca_family_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_dom_s117_lca_family_FILE_

#include "../../../opt/lca.hpp"
#include "../fuzz_common.hpp"
#include "../fuzz_oracles.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

// the width mirror : my own bit_width ( no <bit> dependency , a different
// pen than the lib 's std::bit_width )
static uintlen_t s117_bit_width_(uintlen_t x) noexcept {
  uintlen_t w = 0;
  while (x) {
    ++w;
    x >>= 1;
  }
  return w;
}

// the leftmost-min rule : the smaller depth wins , the equal depths keep
// the leftmost ( smaller ) seat
static uintlen_t s117_leftmost_min_(const std::vector<uintlen_t> &depths,
                                    uintlen_t lhs, uintlen_t rhs) noexcept {
  if (depths[size_t(lhs)] < depths[size_t(rhs)])
    return lhs;
  if (depths[size_t(rhs)] < depths[size_t(lhs)])
    return rhs;
  return lhs < rhs ? lhs : rhs;
}

// the chain-walk mirror of the parents contract : in-forest iff the parent
// chain terminates at a self root or the virtual root seat n ; the none /
// past-n parents and the cycles answer out
static bool s117_hits_root_(const std::vector<uintlen_t> &parents,
                            uintlen_t node) noexcept {
  const uintlen_t m = uintlen_t(parents.size());
  for (uintlen_t step = 0; step <= m + 1; ++step) {
    const uintlen_t parent = parents[size_t(node)];
    if (parent == node || parent == m)
      return true;
    if (parent == uintlen_t(-1) || m < parent)
      return false;
    node = parent;
  }
  return false;
}

// the plain-C++ brute lca : the rhs ancestor chain marked ( the virtual
// root seat excluded ) , the lhs walk up to the first marked node -- the
// separator rule answers none when the lhs walk terminates first
static uintlen_t s117_brute_lca_(const std::vector<uintlen_t> &parents,
                                 uintlen_t lhs, uintlen_t rhs) noexcept {
  const uintlen_t m = uintlen_t(parents.size());
  if (m <= lhs || m <= rhs)
    return uintlen_t(-1);
  if (!s117_hits_root_(parents, lhs) || !s117_hits_root_(parents, rhs))
    return uintlen_t(-1);
  std::vector<uint8_t> anc((size_t)(m) + 1, 0);
  {
    uintlen_t node = rhs;
    for (;;) {
      anc[size_t(node)] = 1;
      const uintlen_t parent = parents[size_t(node)];
      if (parent == node || parent == m)
        break;
      node = parent;
    }
  }
  uintlen_t node = lhs;
  for (;;) {
    if (anc[size_t(node)])
      return node;
    const uintlen_t parent = parents[size_t(node)];
    if (parent == node || parent == m)
      return uintlen_t(-1);
    node = parent;
  }
}

// the virtual-root children-forest mirror : the self roots and the literal
// seat-n parents re-parent onto the virtual root , the none / past-n junk
// drops out , the children ride each row in ascending ids
static std::vector<std::vector<uintlen_t>>
s117_mirror_rows_(const std::vector<uintlen_t> &parents) {
  const uintlen_t m = uintlen_t(parents.size());
  std::vector<std::vector<uintlen_t>> rows((size_t)(m) + 1);
  for (uintlen_t i = 0; i < m; ++i) {
    const uintlen_t parent = parents[size_t(i)];
    const uintlen_t vp = (parent == i) ? m : parent;
    if (vp != uintlen_t(-1) && vp <= m)
      rows[size_t(vp)].push_back(i);
  }
  return rows;
}

// the recursive euler-tour mirror : the node appended on entry , the parent
// appended again on every child return -- the same 2r-1 stream the lib
// walker emits
static void s117_walk_(const std::vector<std::vector<uintlen_t>> &rows,
                       uintlen_t node, uintlen_t depth,
                       std::vector<std::pair<uintlen_t, uintlen_t>> &tour) {
  tour.emplace_back(node, depth);
  for (uintlen_t child : rows[size_t(node)]) {
    s117_walk_(rows, child, depth + 1, tour);
    tour.emplace_back(node, depth);
  }
}

// the shared battery : one parents array through every worklist face --
// the forest decode , the reachability count , the two euler walkers , the
// query build ( both faces ) , the nine accessors , the all-pairs brute .
// every arm below feeds it a shape ; the return is the built query for the
// arm 's own extra closed-form checks .
static mjz::graph_ns::opt_ns::lca_query_t<pi_version_v>
s117_battery_(std::mt19937_64 &rng, const uint64_t seed,
              std::vector<uintlen_t> parents) {
  using namespace mjz::graph_ns::opt_ns;
  const uintlen_t m = uintlen_t(parents.size());

  // ( 1 ) the virtual-root children forest vs my own row decode
  const auto rows_mirror = s117_mirror_rows_(parents);
  const auto forest =
      dom_lca_detail_ns::make_virtual_root_children_forest_<pi_version_v>(
          parents);
  if (forest.node_count() != m + 1)
    fail("lca-forest-node-count", seed);
  g_checks++;
  {
    uintlen_t p = 0;
    for (auto &&row : forest.range()) {
      std::vector<uintlen_t> lib_row{};
      for (uintlen_t v : row)
        lib_row.push_back(v);
      if (lib_row != rows_mirror[size_t(p)])
        fail("lca-forest-row-decode", seed);
      g_checks++;
      ++p;
    }
  }

  // ( 2 ) the reachability count vs the chain-walk mirror ( the virtual
  // root included -- the tour node count )
  const uintlen_t reach =
      dom_lca_detail_ns::count_virtual_root_reachable_<pi_version_v>(forest);
  uintlen_t reach_mirror = 1;
  for (uintlen_t i = 0; i < m; ++i)
    reach_mirror += uintlen_t(s117_hits_root_(parents, i));
  if (reach != reach_mirror)
    fail("lca-reach-count", seed);
  g_checks++;

  // ( 3 ) the euler seat walker vs my recursive tour mirror
  std::vector<uintlen_t> impl_node{}, impl_depth{};
  const uintlen_t impl_seats =
      dom_lca_detail_ns::for_each_euler_seat_impl_<pi_version_v>(
          forest, [&](uintlen_t node, uintlen_t depth) noexcept {
            impl_node.push_back(node);
            impl_depth.push_back(depth);
          });
  std::vector<std::pair<uintlen_t, uintlen_t>> tour{};
  s117_walk_(rows_mirror, m, 0, tour);
  const uintlen_t L = uintlen_t(tour.size());

  // ( 4 ) the events face : the same parents , the same stream
  std::vector<uintlen_t> ev_node{}, ev_depth{};
  const uintlen_t ev_seats = for_each_lca_euler_tour_seat<pi_version_v>(
      parents, [&](uintlen_t node, uintlen_t depth) noexcept {
        ev_node.push_back(node);
        ev_depth.push_back(depth);
      });

  // the laws : the 2r-1 length , the identical streams , the +-1 seats
  if (impl_seats != L || ev_seats != L || L != 2 * reach - 1)
    fail("lca-tour-length-law", seed);
  g_checks++;
  if (impl_node.size() == L && ev_node.size() == L) {
    for (uintlen_t i = 0; i < L; ++i) {
      if (impl_node[size_t(i)] != tour[size_t(i)].first ||
          impl_depth[size_t(i)] != tour[size_t(i)].second)
        fail("lca-tour-stream", seed);
      if (ev_node[size_t(i)] != impl_node[size_t(i)] ||
          ev_depth[size_t(i)] != impl_depth[size_t(i)])
        fail("lca-tour-events-face", seed);
      if (i &&
          uintlen_t(impl_depth[size_t(i - 1)] + 1) != impl_depth[size_t(i)] &&
          uintlen_t(impl_depth[size_t(i - 1)] - 1) != impl_depth[size_t(i)])
        fail("lca-tour-not-pm1", seed);
      g_checks += 3;
    }
  }

  // ( 5 ) the query build : both faces , the tour length law
  const auto q = make_lca_query<pi_version_v>(parents);
  const auto qd = make_lca_query_given_dominators<pi_version_v>(parents);
  if (q.tour_length != L)
    fail("lca-query-tour-length", seed);
  g_checks++;

  // ( 6 ) the layout accessors : the arena slice arithmetic -- the four
  // bases and the arena end law
  if (q.block_min_base_() != m + 2 * q.tour_length)
    fail("lca-block-min-base", seed);
  if (q.sparse_base_() != q.block_min_base_() + q.block_count)
    fail("lca-sparse-base", seed);
  if (q.type_ids_base_() != q.sparse_base_() + q.sparse_levels * q.block_count)
    fail("lca-type-ids-base", seed);
  if (q.arena.size() != q.type_ids_base_() + q.block_count)
    fail("lca-arena-size", seed);
  g_checks += 4;

  // ( 7 ) the seat accessors : tour_node_ + depth_of_seat_ over every seat
  if (q.tour_length == L) {
    for (uintlen_t seat = 0; seat < L; ++seat) {
      if (q.tour_node_(seat) != tour[size_t(seat)].first)
        fail("lca-tour-node-accessor", seed);
      if (q.depth_of_seat_(seat) != tour[size_t(seat)].second)
        fail("lca-tour-depth-accessor", seed);
      g_checks += 2;
    }
  }

  // ( 8 ) first_occ_of_ : the mirror first occurrence , the out-of-forest
  // nodes stay none
  std::vector<uintlen_t> fo((size_t)(m), uintlen_t(-1));
  for (uintlen_t i = 0; i < L; ++i) {
    const uintlen_t node = tour[size_t(i)].first;
    if (node < m && uintlen_t(-1) == fo[size_t(node)])
      fo[size_t(node)] = i;
  }
  for (uintlen_t node = 0; node < m; ++node) {
    if (q.first_occ_of_(node) != fo[size_t(node)])
      fail("lca-first-occ-accessor", seed);
    g_checks++;
  }

  // ( 9 ) the block decomposition mirrors : the shape law , the block
  // minima ( read off the arena through the layout accessors ) , the
  // sparse table ( the valid entries vs my recurrence , the unwritten ones
  // none ) , the in-block argmin tables ( the pattern machinery
  // cross-checked against the direct leftmost-min-depth offsets over the
  // real seats of each block )
  const uintlen_t b =
      std::max(uintlen_t(2), uintlen_t((s117_bit_width_(L) + 1) / 2));
  const uintlen_t bc = (L + b - 1) / b;
  const uintlen_t lv = s117_bit_width_(bc);
  if (q.block_width != b || q.block_count != bc || q.sparse_levels != lv)
    fail("lca-block-shape", seed);
  g_checks++;
  if (q.tour_length == L && q.block_width == b && q.block_count == bc &&
      q.sparse_levels == lv) {
    std::vector<uintlen_t> tdepth((size_t)(L), 0);
    for (uintlen_t i = 0; i < L; ++i)
      tdepth[size_t(i)] = tour[size_t(i)].second;
    std::vector<uintlen_t> bmin((size_t)(bc), 0);
    for (uintlen_t block = 0; block < bc; ++block) {
      const uintlen_t begin = block * b;
      const uintlen_t end = std::min(begin + b, L);
      uintlen_t best = begin;
      for (uintlen_t seat = begin; seat < end; ++seat)
        if (tdepth[size_t(seat)] < tdepth[size_t(best)])
          best = seat;
      bmin[size_t(block)] = best;
    }
    for (uintlen_t block = 0; block < bc; ++block) {
      if (q.arena[q.block_min_base_() + block] != bmin[size_t(block)])
        fail("lca-block-min", seed);
      g_checks++;
    }
    std::vector<std::vector<uintlen_t>> sp(
        size_t(lv), std::vector<uintlen_t>(size_t(bc), uintlen_t(-1)));
    for (uintlen_t block = 0; block < bc; ++block)
      sp[0][size_t(block)] = bmin[size_t(block)];
    for (uintlen_t level = 1; level < lv; ++level) {
      const uintlen_t step = uintlen_t(1) << (level - 1);
      for (uintlen_t block = 0; block + step + step <= bc; ++block) {
        sp[size_t(level)][size_t(block)] =
            s117_leftmost_min_(tdepth, sp[size_t(level) - 1][size_t(block)],
                               sp[size_t(level) - 1][size_t(block + step)]);
      }
    }
    for (uintlen_t level = 0; level < lv; ++level) {
      for (uintlen_t block = 0; block < bc; ++block) {
        const bool valid = level == 0 || block + (uintlen_t(1) << level) <= bc;
        const uintlen_t want =
            valid ? sp[size_t(level)][size_t(block)] : uintlen_t(-1);
        if (q.sparse_argmin_(level, block) != want)
          fail("lca-sparse-argmin", seed);
        g_checks++;
      }
    }
    for (uintlen_t block = 0; block < bc; ++block) {
      const uintlen_t begin = block * b;
      const uintlen_t len = std::min(b, L - begin);
      for (uintlen_t lo = 0; lo < len; ++lo) {
        for (uintlen_t hi = lo; hi < len; ++hi) {
          uintlen_t want = lo;
          for (uintlen_t p = lo; p <= hi; ++p)
            if (tdepth[size_t(begin + p)] < tdepth[size_t(begin + want)])
              want = p;
          if (q.in_block_argmin_(block, lo, hi) != want)
            fail("lca-in-block-argmin", seed);
          g_checks++;
        }
      }
    }
    // ( 10 ) leftmost_min_seat_ on drawn seat pairs + the degenerate
    // self pairs
    for (uintlen_t k = 0; k < 6; ++k) {
      const uintlen_t seat_a = uintlen_t(g_div.mod(rng(), L, seed));
      const uintlen_t seat_b = uintlen_t(g_div.mod(rng(), L, seed));
      if (q.leftmost_min_seat_(seat_a, seat_b) !=
          s117_leftmost_min_(tdepth, seat_a, seat_b))
        fail("lca-leftmost-min", seed);
      if (q.leftmost_min_seat_(seat_a, seat_a) != seat_a)
        fail("lca-leftmost-min-self", seed);
      g_checks += 2;
    }
  }

  // ( 11 ) the all-pairs brute + the identity face + the junk query args
  // ( the node-range guard answers none )
  for (uintlen_t u = 0; u < m; ++u) {
    for (uintlen_t v = 0; v < m; ++v) {
      const uintlen_t want = s117_brute_lca_(parents, u, v);
      if (q.common_ancestor(u, v) != want)
        fail("lca-brute-pairs", seed);
      if (qd.common_ancestor(u, v) != want)
        fail("lca-identity-face", seed);
      g_checks += 2;
    }
  }
  if (uintlen_t(-1) != q.common_ancestor(m, 0) ||
      uintlen_t(-1) != q.common_ancestor(0, m + 2) ||
      uintlen_t(-1) != q.common_ancestor(uintlen_t(-1), uintlen_t(-1)))
    fail("lca-junk-query-args", seed);
  g_checks++;
  return q;
}

static void s117_lca_family(fuzz_state_t &st) {
  using namespace mjz::graph_ns::opt_ns;
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  MJZ_MAYBE_UNUSED const uintlen_t n = st.n;
  std::printf("  [s117]\n");

  // ( s117a ) the random forest : the junk-menu parents -- self roots ,
  // none , the out-of-range n+1..n+4 , the huge bit , the literal
  // virtual-root seat , the in-range parents ( the cycles ride along ) ,
  // one drawn root so the real forest is non-empty
  {
    const uintlen_t m = uintlen_t(2 + g_div.mod(rng(), 13, seed));
    std::vector<uintlen_t> parents((size_t)(m), 0);
    for (uintlen_t i = 0; i < m; ++i) {
      const uintlen_t roll = uintlen_t(g_div.mod(rng(), 100, seed));
      if (roll < 12)
        parents[size_t(i)] = i;
      else if (roll < 20)
        parents[size_t(i)] = uintlen_t(-1);
      else if (roll < 26)
        parents[size_t(i)] = m + 1 + uintlen_t(g_div.mod(rng(), 4, seed));
      else if (roll < 30)
        parents[size_t(i)] = uintlen_t(1) << (sizeof(uintlen_t) * 8 - 1);
      else if (roll < 34)
        parents[size_t(i)] = m;
      else
        parents[size_t(i)] = uintlen_t(g_div.mod(rng(), m, seed));
    }
    const uintlen_t root_at = uintlen_t(g_div.mod(rng(), m, seed));
    parents[size_t(root_at)] = root_at;
    s117_battery_(rng, seed, std::move(parents));
  }

  // ( s117b ) the dominator face : the cfg 's own idoms as the parents --
  // the given-dominators build against the reference oracle 's mirror
  // parents ( the root-owned re-selfed , the unreachable none 'd ) , plus
  // the first-occurrence depth = the dominator depth law
  {
    const ref_dominators_t ref(c.raw_succs, c.entries);
    auto idoms =
        calculate_dominators_from_entries<pi_version_v>(c.entries, f.succs_f);
    idoms.resize(n);
    const auto qd = make_lca_query_given_dominators<pi_version_v>(idoms);
    std::vector<uintlen_t> dom_parents((size_t)(n), uintlen_t(-1));
    for (uintlen_t b = 0; b < n; ++b) {
      const uintlen_t d = ref.idom[size_t(b)];
      dom_parents[size_t(b)] =
          uintlen_t(-1) == d ? uintlen_t(-1) : (ref.root == d ? b : d);
    }
    for (uintlen_t u = 0; u < n; ++u) {
      for (uintlen_t v = 0; v < n; ++v) {
        if (qd.common_ancestor(u, v) != s117_brute_lca_(dom_parents, u, v))
          fail("lca-dom-face", seed);
        g_checks++;
      }
    }
    for (uintlen_t b = 0; b < n; ++b) {
      if (uintlen_t(-1) == ref.idom[size_t(b)]) {
        if (uintlen_t(-1) != qd.first_occ_of_(b))
          fail("lca-dom-unreached-first-occ", seed);
        g_checks++;
        continue;
      }
      uintlen_t dom_depth = 0;
      for (uintlen_t node = b; node != ref.root; node = ref.idom[size_t(node)])
        dom_depth++;
      const uintlen_t fo_seat = qd.first_occ_of_(b);
      if (uintlen_t(-1) == fo_seat || qd.depth_of_seat_(fo_seat) != dom_depth)
        fail("lca-dom-first-occ-depth", seed);
      g_checks++;
    }
  }

  // ( s117c ) the single node : one self root , the whole tour the
  // virtual-root sandwich
  {
    s117_battery_(rng, seed, std::vector<uintlen_t>{0});
  }

  // ( s117d ) the chain : parent [ i ] = i-1 -- the lca is the shallower
  // endpoint , a second known-answer oracle on top of the brute
  {
    const uintlen_t m = uintlen_t(2 + g_div.mod(rng(), 9, seed));
    std::vector<uintlen_t> parents((size_t)(m), 0);
    for (uintlen_t i = 1; i < m; ++i)
      parents[size_t(i)] = i - 1;
    const auto q = s117_battery_(rng, seed, std::move(parents));
    for (uintlen_t k = 0; k < 8; ++k) {
      const uintlen_t u = uintlen_t(g_div.mod(rng(), m, seed));
      const uintlen_t v = uintlen_t(g_div.mod(rng(), m, seed));
      if (q.common_ancestor(u, v) != std::min(u, v))
        fail("lca-chain-closed-form", seed);
      g_checks++;
    }
  }

  // ( s117e ) the star : the center a self root , every leaf on the
  // center -- distinct nodes meet at the center , the self pair at itself
  {
    const uintlen_t m = uintlen_t(2 + g_div.mod(rng(), 9, seed));
    std::vector<uintlen_t> parents((size_t)(m), 0);
    for (uintlen_t i = 1; i < m; ++i)
      parents[size_t(i)] = 0;
    const auto q = s117_battery_(rng, seed, std::move(parents));
    for (uintlen_t k = 0; k < 8; ++k) {
      const uintlen_t u = uintlen_t(g_div.mod(rng(), m, seed));
      const uintlen_t v = uintlen_t(g_div.mod(rng(), m, seed));
      const uintlen_t want = u == v ? u : 0;
      if (q.common_ancestor(u, v) != want)
        fail("lca-star-closed-form", seed);
      g_checks++;
    }
  }

  // ( s117f ) the empty forest : every parent none -- only the virtual
  // root reachable , the one-seat tour , every query none
  {
    const uintlen_t m = uintlen_t(2 + g_div.mod(rng(), 7, seed));
    std::vector<uintlen_t> parents((size_t)(m), uintlen_t(-1));
    s117_battery_(rng, seed, std::move(parents));
  }

  // ( s117g ) the parents cycle : every edge in-range yet no chain hits
  // the virtual root -- the guarded decode answers none all round
  {
    const uintlen_t m = uintlen_t(3 + g_div.mod(rng(), 8, seed));
    std::vector<uintlen_t> parents((size_t)(m), 0);
    for (uintlen_t i = 0; i < m; ++i)
      parents[size_t(i)] = (i + 1) % m;
    s117_battery_(rng, seed, std::move(parents));
  }

  // ( s117h ) the all-junk board : none of the parents decodes -- the
  // out-of-range n+1..n+4 and the huge bit , the same none answers
  {
    const uintlen_t m = uintlen_t(2 + g_div.mod(rng(), 7, seed));
    std::vector<uintlen_t> parents((size_t)(m), 0);
    for (uintlen_t i = 0; i < m; ++i) {
      if (g_div.mod(rng(), 2, seed))
        parents[size_t(i)] = m + 1 + uintlen_t(g_div.mod(rng(), 4, seed));
      else
        parents[size_t(i)] = uintlen_t(1) << (sizeof(uintlen_t) * 8 - 1);
    }
    s117_battery_(rng, seed, std::move(parents));
  }

  // ( s117i ) the literal empty board : zero parents -- the guard owns
  // every query , the tour the virtual root 's own single seat
  {
    s117_battery_(rng, seed, std::vector<uintlen_t>{});
  }
}

} // namespace fuzz_ns
} // namespace graph_fuzz_detail_ns
} // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : a TU per fuzz
// file , every main = int run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv)
// with _ being / . the cmake wrapper ( the generated tus/<slug>.cpp )
// calls this face ; the driver rides fuzz_seat_main.hpp . the
// monolith graph_fuzz.hpp keeps the byte-identical campaign .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_fuzz_dom_s117_lca_family(int argc, char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s117_lca_family",
      [](fn::fuzz_state_t &st) { fn::s117_lca_family(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
