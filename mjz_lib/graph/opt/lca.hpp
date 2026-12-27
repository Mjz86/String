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

#ifndef MJZ_SRC_OPT_lca_FILE_
#define MJZ_SRC_OPT_lca_FILE_
#include "../csr.hpp"
MJZ_EXPORT
//
namespace mjz::graph_ns::opt_ns {

/* ===== the dom_lca layer ====================================================
   the least common dominator as an O ( 1 ) query . on the dominator tree the
   dominators of u are exactly the ancestors of u , so the common dominators
   of two nodes are their common ancestors and the LEAST one ( the one every
   other common dominator dominates ) is the tree 's LCA . the reduction the
   round builds ( the author 's own sketch -- " convert the tree into an
   array of elem and convert the elem array into minimum subarray " ) :
     * the euler tour : the virtual-rooted tree walked depth-first , every
       node appended on entry and its parent appended again on every child
       return -- a 2n-1 seat array where the two first occurrences of u and
       v bracket exactly the LCA 's territory ;
     * the depth array : the seat depths , where ADJACENT seats differ by
       exactly +-1 ( every step is either a child entry or a parent return )
       -- the +-1 RMQ property ;
     * the minimum subarray : LCA ( u , v ) = the node at the leftmost
       minimum-depth seat of [ first ( u ) , first ( v ) ] , answered O ( 1 )
       by the block decomposition : blocks of width ~ log2 ( L ) /2 , a
       sparse table over the block minima for the whole-block spans , and a
       per-block +-1 pattern class whose table answers the in-block spans --
       the patterns number at most 2^ ( b-1 ) ~ sqrt ( L ) , so the whole
       structure is O ( n ) space , O ( n ) build , O ( 1 ) query .
   the parents contract ( the dominator face is the same array ) : parents [ i
   ] == i marks a root ; parents [ i ] == none ( or any value past the node
   count ) leaves the node out of the forest ; every other in-range value is
   the parent edge . the junk-decode is guarded : an out-of-forest node has
   no dominator basis , every query touching it answers none ; a parents
   cycle is unreachable from the virtual root and answers none the same way
   . the virtual root is a SEPARATOR seat between the real trees : two
   nodes under different roots have no common dominator at all -- the query
   answers none instead of the virtual seat .
   the answers : common_ancestor ( u , u ) is u for an in-forest node , none
   for an out-of-forest one ; a dominator idom array rides the same contract
   verbatim ( roots self , unreachable none ) . deterministic : the rows
   walk in CSR order ( ascending ids ) , the argmin tie-break is the
   leftmost seat , the block patterns are the sorted distinct occurring
   values .                                                     */
template <version_t version_v = version_t{}> struct lca_query_t {
  // the flat arena : first_occ ( n ) | tour_nodes ( L ) | tour_depths ( L )
  // | block_min_seats ( B ) | block_argmin_sparse ( levels * B ) |
  // block_type_ids ( B )
  std::vector<uintlen_t> arena{};
  // the per-pattern in-block argmin tables , type_count * b * b seats
  std::vector<uintlen_t> type_tables{};
  uintlen_t total_node_count{};
  uintlen_t tour_length{};
  uintlen_t block_width{};
  uintlen_t block_count{};
  uintlen_t sparse_levels{};
  uintlen_t type_count{};

  MJZ_CX_FN uintlen_t node_count() const noexcept { return total_node_count; }

  MJZ_CX_FN uintlen_t depth_of_seat_(uintlen_t seat) const noexcept {
    return arena[total_node_count + tour_length + seat];
  }

  MJZ_CX_FN uintlen_t block_min_base_() const noexcept {
    return total_node_count + 2 * tour_length;
  }

  MJZ_CX_FN uintlen_t sparse_base_() const noexcept {
    return block_min_base_() + block_count;
  }

  MJZ_CX_FN uintlen_t type_ids_base_() const noexcept {
    return sparse_base_() + sparse_levels * block_count;
  }

  MJZ_CX_FN uintlen_t leftmost_min_seat_(uintlen_t lhs,
                                         uintlen_t rhs) const noexcept {
    const uintlen_t lhs_depth = depth_of_seat_(lhs);
    const uintlen_t rhs_depth = depth_of_seat_(rhs);
    return lhs_depth < rhs_depth
               ? lhs
               : (rhs_depth < lhs_depth ? rhs : (lhs < rhs ? lhs : rhs));
  }

  MJZ_CX_FN uintlen_t in_block_argmin_(uintlen_t block, uintlen_t begin,
                                       uintlen_t end) const noexcept {
    const uintlen_t type = arena[type_ids_base_() + block];
    const uintlen_t b = block_width;
    return type_tables[type * b * b + begin * b + end];
  }

  MJZ_CX_FN uintlen_t sparse_argmin_(uintlen_t level,
                                     uintlen_t block) const noexcept {
    return arena[sparse_base_() + level * block_count + block];
  }

  MJZ_CX_FN uintlen_t first_occ_of_(uintlen_t node) const noexcept {
    return arena[node];
  }

  MJZ_CX_FN uintlen_t tour_node_(uintlen_t seat) const noexcept {
    return arena[total_node_count + seat];
  }

  MJZ_CX_FN uintlen_t common_ancestor(uintlen_t lhs_node,
                                      uintlen_t rhs_node) const noexcept {
    if (total_node_count <= lhs_node || total_node_count <= rhs_node)
      return uintlen_t(-1);
    uintlen_t lhs_seat = first_occ_of_(lhs_node);
    uintlen_t rhs_seat = first_occ_of_(rhs_node);
    if (uintlen_t(-1) == lhs_seat || uintlen_t(-1) == rhs_seat)
      return uintlen_t(-1);
    if (lhs_seat > rhs_seat)
      std::swap(lhs_seat, rhs_seat);
    if (lhs_seat == rhs_seat)
      return tour_node_(lhs_seat);
    const uintlen_t b = block_width;
    const uintlen_t lhs_block = lhs_seat / b;
    const uintlen_t rhs_block = rhs_seat / b;
    uintlen_t best{};
    if (lhs_block == rhs_block) {
      best = lhs_block * b +
             in_block_argmin_(lhs_block, lhs_seat % b, rhs_seat % b);
    } else {
      best = lhs_block * b + in_block_argmin_(lhs_block, lhs_seat % b, b - 1);
      const uintlen_t tail =
          rhs_block * b + in_block_argmin_(rhs_block, 0, rhs_seat % b);
      best = leftmost_min_seat_(best, tail);
      if (2 <= rhs_block - lhs_block) {
        const uintlen_t span = rhs_block - lhs_block - 1;
        const uintlen_t level = uintlen_t(std::bit_width(span) - 1);
        const uintlen_t step = uintlen_t(1) << level;
        const uintlen_t inner_a = sparse_argmin_(level, lhs_block + 1);
        const uintlen_t inner_b = sparse_argmin_(level, rhs_block - step);
        best = leftmost_min_seat_(best, leftmost_min_seat_(inner_a, inner_b));
      }
    }
    const uintlen_t node = tour_node_(best);
    return total_node_count == node ? uintlen_t(-1) : node;
  }
};

namespace dom_lca_detail_ns {
// the junk-guarded virtual-root children forest : the roots ( self parents
// ) re-parented onto the virtual root seat n , the none / out-of-range
// parents dropped entirely , the in-range parents kept as real edges -- the
// parents cycles survive as rows unreachable from the virtual root .
template <version_t version_v = version_t{},
          usable_index_range_c<version_v> parents_t>
MJZ_CX_FN basic_forest_t<version_v, std::vector<uintlen_t>>
    make_virtual_root_children_forest_(parents_t &&parents) noexcept {
  const uintlen_t total_node_count = uintlen_t(std::ranges::size(parents));
  std::vector<uintlen_t> virtual_parents(total_node_count + 1, uintlen_t(-1));
  for (uintlen_t node : std::views::iota(uintlen_t(), total_node_count)) {
    const uintlen_t parent = uintlen_t(parents[node]);
    virtual_parents[node] = node == parent ? total_node_count : parent;
  }
  virtual_parents[total_node_count] = total_node_count;
  return make_forest_given_parents_includes<version_v>(
      std::move(virtual_parents),
      [total_node_count](uintlen_t parent, uintlen_t node) noexcept {
        return parent != node && parent != uintlen_t(-1) &&
               parent <= total_node_count;
      });
}

// the shared euler seat walker : every node appended on entry , the parent
// appended again on every child return , the virtual root 's own return
// never appended ( the tour ends there ) . the seat depths differ by
// exactly +-1 .
template <version_t version_v = version_t{}, class R>
MJZ_CX_FN uintlen_t for_each_euler_seat_impl_(
    const basic_forest_t<version_v, R> &forest, auto &&on_seat) noexcept {
  const uintlen_t total_node_count = forest.node_count();
  if (!total_node_count)
    return 0;
  const uintlen_t virtual_root = total_node_count - 1;
  auto rows = forest.range();
  std::vector<uintlen_t> walk_slot(total_node_count, 0);
  std::vector<uintlen_t> walk_depth(total_node_count, 0);
  std::vector<uintlen_t> walk_stack{};
  walk_stack.reserve(total_node_count);
  uintlen_t seat{};
  walk_stack.push_back(virtual_root);
  walk_depth[virtual_root] = 0;
  on_seat(+virtual_root, uintlen_t(0));
  seat++;
  while (!walk_stack.empty()) {
    const uintlen_t node = walk_stack.back();
    if (walk_slot[node] < uintlen_t(std::ranges::size(rows[node]))) {
      const uintlen_t child = rows[node][intlen_t(walk_slot[node]++)];
      walk_depth[child] = walk_depth[node] + 1;
      walk_stack.push_back(child);
      on_seat(+child, +walk_depth[child]);
      seat++;
      continue;
    }
    walk_stack.pop_back();
    if (!walk_stack.empty()) {
      const uintlen_t parent = walk_stack.back();
      on_seat(+parent, +walk_depth[parent]);
      seat++;
    }
  }
  return seat;
}

// the reachable count from the virtual root ( the virtual root included )
// -- the tour 's node count , so the tour length is 2 * this - 1 .
template <version_t version_v = version_t{}, class R>
MJZ_CX_FN uintlen_t count_virtual_root_reachable_(
    const basic_forest_t<version_v, R> &forest) noexcept {
  const uintlen_t total_node_count = forest.node_count();
  if (!total_node_count)
    return 0;
  const uintlen_t virtual_root = total_node_count - 1;
  auto rows = forest.range();
  std::vector<char> marked(total_node_count, 0);
  std::vector<uintlen_t> work_stack{virtual_root};
  marked[virtual_root] = 1;
  uintlen_t reachable = 1;
  while (!work_stack.empty()) {
    const uintlen_t node = work_stack.back();
    work_stack.pop_back();
    for (uintlen_t child : rows[node]) {
      if (marked[child])
        continue;
      marked[child] = 1;
      reachable++;
      work_stack.push_back(child);
    }
  }
  return reachable;
}
} // namespace dom_lca_detail_ns

// ---- the events face -------------------------------------------------------
template <version_t version_v = version_t{},
          usable_index_range_c<version_v> parents_t>
MJZ_CX_FN uintlen_t for_each_lca_euler_tour_seat(parents_t &&parents,
                                                 auto &&on_seat) noexcept
  requires requires(uintlen_t node, uintlen_t depth) {
    { on_seat(+node, +depth) } noexcept;
  }
{
  auto forest =
      dom_lca_detail_ns::make_virtual_root_children_forest_<version_v>(
          std::forward<parents_t>(parents));
  return dom_lca_detail_ns::for_each_euler_seat_impl_<version_v>(
      forest, std::forward<decltype(on_seat)>(on_seat));
}

// ---- the query structure ---------------------------------------------------
template <version_t version_v = version_t{},
          usable_index_range_c<version_v> parents_t>
MJZ_CX_FN lca_query_t<version_v> make_lca_query(parents_t &&parents) noexcept {
  lca_query_t<version_v> ret{};
  ret.total_node_count = uintlen_t(std::ranges::size(parents));
  const uintlen_t n = ret.total_node_count;
  auto forest =
      dom_lca_detail_ns::make_virtual_root_children_forest_<version_v>(
          std::forward<parents_t>(parents));
  const uintlen_t reachable =
      dom_lca_detail_ns::count_virtual_root_reachable_<version_v>(forest);
  asserts(1 <= reachable);
  const uintlen_t tour_length = 2 * reachable - 1;
  ret.tour_length = tour_length;
  const uintlen_t b =
      std::max(uintlen_t(2), uintlen_t(std::bit_width(tour_length) + 1) / 2);
  ret.block_width = b;
  const uintlen_t block_count = (tour_length + b - 1) / b;
  ret.block_count = block_count;
  const uintlen_t levels = uintlen_t(std::bit_width(block_count));
  ret.sparse_levels = levels;
  ret.arena.assign(n + 2 * tour_length + 2 * block_count + levels * block_count,
                   uintlen_t(-1));
  const auto first_occ = std::span(ret.arena).subspan(0, n);
  const auto tour_nodes = std::span(ret.arena).subspan(n, tour_length);
  const auto tour_depths =
      std::span(ret.arena).subspan(n + tour_length, tour_length);
  const auto block_min_seats =
      std::span(ret.arena).subspan(n + 2 * tour_length, block_count);
  const auto block_argmin_sparse = std::span(ret.arena).subspan(
      n + 2 * tour_length + block_count, levels * block_count);
  const auto block_type_ids = std::span(ret.arena).subspan(
      n + 2 * tour_length + block_count + levels * block_count, block_count);
  {
    uintlen_t seat = 0;
    dom_lca_detail_ns::for_each_euler_seat_impl_<version_v>(
        forest, [&](uintlen_t node, uintlen_t depth) noexcept {
          tour_nodes[seat] = node;
          tour_depths[seat] = depth;
          if (n != node && uintlen_t(-1) == first_occ[node])
            first_occ[node] = seat;
          seat++;
        });
    asserts(seat == tour_length);
  }
  {
    std::vector<uintlen_t> patterns(block_count, 0);
    for (uintlen_t block : std::views::iota(uintlen_t(), block_count)) {
      const uintlen_t block_begin = block * b;
      const uintlen_t block_end = std::min(block_begin + b, tour_length);
      uintlen_t min_seat = block_begin;
      for (uintlen_t seat = block_begin; seat < block_end; seat++) {
        if (seat + 1 < block_end && tour_depths[seat + 1] > tour_depths[seat])
          patterns[block] |= uintlen_t(1) << (seat - block_begin);
        if (tour_depths[seat] < tour_depths[min_seat])
          min_seat = seat;
      }
      block_min_seats[block] = min_seat;
    }
    std::vector<uintlen_t> sorted_patterns(patterns);
    std::ranges::sort(sorted_patterns);
    const auto [unique_begin, unique_end] =
        std::ranges::unique(sorted_patterns);
    sorted_patterns.erase(unique_begin, unique_end);
    const uintlen_t type_count = uintlen_t(sorted_patterns.size());
    ret.type_count = type_count;
    ret.type_tables.assign(type_count * b * b, 0);
    for (uintlen_t block : std::views::iota(uintlen_t(), block_count)) {
      block_type_ids[block] =
          uintlen_t(std::ranges::lower_bound(sorted_patterns, patterns[block]) -
                    std::ranges::begin(sorted_patterns));
    }
    for (uintlen_t type : std::views::iota(uintlen_t(), type_count)) {
      const uintlen_t pattern = sorted_patterns[type];
      std::vector<intlen_t> relative_depths(b + 1, 0);
      for (uintlen_t step = 0; step < b; step++)
        relative_depths[step + 1] =
            relative_depths[step] + (pattern & (uintlen_t(1) << step) ? 1 : -1);
      for (uintlen_t span_begin = 0; span_begin < b; span_begin++) {
        uintlen_t argmin = span_begin;
        for (uintlen_t span_end = span_begin; span_end < b; span_end++) {
          if (relative_depths[span_end] < relative_depths[argmin])
            argmin = span_end;
          ret.type_tables[type * b * b + span_begin * b + span_end] = argmin;
        }
      }
    }
  }
  {
    for (uintlen_t block : std::views::iota(uintlen_t(), block_count))
      block_argmin_sparse[block] = block_min_seats[block];
    for (uintlen_t level = 1; level < levels; level++) {
      const uintlen_t step = uintlen_t(1) << (level - 1);
      for (uintlen_t block = 0; block + step + step <= block_count; block++) {
        block_argmin_sparse[level * block_count + block] =
            ret.leftmost_min_seat_(
                block_argmin_sparse[(level - 1) * block_count + block],
                block_argmin_sparse[(level - 1) * block_count + block + step]);
      }
    }
  }
  return ret;
}

// ---- the dominator face ----------------------------------------------------
template <version_t version_v = version_t{},
          usable_index_range_c<version_v> immediate_dominators_t>
MJZ_CX_FN lca_query_t<version_v> make_lca_query_given_dominators(
    immediate_dominators_t &&immediate_dominators) noexcept {
  return make_lca_query<version_v>(
      std::forward<immediate_dominators_t>(immediate_dominators));
}

}; // namespace mjz::graph_ns::opt_ns
#endif // MJZ_SRC_OPT_lca_FILE_
