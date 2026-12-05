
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

#ifndef MJZ_SRC_GRAPH_layout_FILE_
#define MJZ_SRC_GRAPH_layout_FILE_
#include "csr.hpp"

MJZ_EXPORT
//
namespace mjz::graph_ns {

/* ===== the saturating block frequency fixpoint ==========================
   THE MODEL : every entry block carries entry_weight ; every edge carries
   an integer multiplier ( how many times the edge fires per execution of
   its source , the profile ' s branch counts are the client ' s business ) .
   a block ' s frequency is the sum over its in edges of ( source frequency
   * multiplier ) , saturated at the cap so the loop fixpoint always lands :
   the values only grow and the cap bounds them , full sweeps until stable .
   blocks unreachable from the entries stay 0 . returns the frequencies .   */
template <version_t version_v, class R1 = std::span<const uintlen_t>,
          index_range_of_c<version_v> entries_t = std::span<const uintlen_t>>
MJZ_CX_FN std::vector<uintlen_t>
calculate_block_frequencies(entries_t &&entry_nodes, uintlen_t entry_weight,
                            const basic_forest_t<version_v, R1> &succs_of_node_,
                            auto &&edge_multiplier,
                            uintlen_t saturation_cap) noexcept requires
    requires(uintlen_t edge_index) {
  { edge_multiplier(+edge_index) }
  noexcept->std::convertible_to<uintlen_t>;
}
{
  const uintlen_t node_count = succs_of_node_.node_count();
  std::vector<uintlen_t> frequency(node_count, 0);
  if (!node_count)
    return frequency;

  auto saturating_add = [&](uintlen_t &to, uintlen_t value) noexcept {
    to = (saturation_cap - to < value) ? saturation_cap : to + value;
  };
  auto saturating_mul = [&](uintlen_t a, uintlen_t b) noexcept {
    if (!a || !b)
      return uintlen_t(0);
    if (a > saturation_cap / b)
      return saturation_cap;
    return a * b;
  };

  // the worklist discipline ( the old full Jacobi sweeps paid V + E per
  // round however small the active frontier ) : a block is recomputed only
  // when some predecessor ' s frequency moved , and it re pushes only its
  // own successors . the equation per block is the same saturating sum
  // ( in edge contributions + the entry weight ) , the lattice is the same
  // monotone grow to cap , so the least fixpoint — and the answer — is
  // identical .
  // the multiplier is a SUCC edge id , so the pred forest rides with the
  // pred edge -> succ edge bijection ( make_inv_ibij ) .
  const auto [preds, pred_edge_to_succ_edge] =
      succs_of_node_.make_inv_ibij(node_count);
  const auto pred_rows = preds.index_range();

  std::vector<uintlen_t> is_entry(node_count, 0);
  for (uintlen_t entry : std::forward<entries_t>(entry_nodes))
    if (entry < node_count)
      is_entry[entry] = 1;

  std::vector<uintlen_t> work{};
  work.reserve(node_count * 2);
  std::vector<uintlen_t> in_work(node_count, 0);
  auto push = [&](uintlen_t block) noexcept {
    if (in_work[block])
      return;
    in_work[block] = 1;
    work.push_back(block);
  };
  for (uintlen_t entry = 0; entry < node_count; entry++)
    if (is_entry[entry])
      push(entry);

  for (uintlen_t head = 0; head < work.size(); head++) {
    const uintlen_t block = work[head];
    in_work[block] = 0;
    uintlen_t sum{};
    for (uintlen_t pred_edge : pred_rows[block]) {
      const uintlen_t source = preds.edges[pred_edge];
      if (frequency[source])
        saturating_add(
            sum, saturating_mul(frequency[source],
                                uintlen_t(edge_multiplier(
                                    +pred_edge_to_succ_edge[pred_edge]))));
    }
    if (is_entry[block])
      saturating_add(sum, entry_weight);
    if (sum > frequency[block]) {
      frequency[block] = sum;
      for (uintlen_t target : succs_of_node_.range()[block])
        push(target);
    }
  }
  return frequency;
}

/* ===== the greedy weighted chain layout ==================================
   THE MODEL : the client supplies a block weight ( the frequency ) and an
   edge weight ( the expected taken count ) . the layout walks chains : the
   heaviest unplaced block seeds a chain , then the heaviest ( edge weight ,
   target id ) edge to an unplaced successor extends it by fallthrough ,
   until no unplaced successor remains . the leftover blocks ( unreachable )
   land at the tail , ascending . ties break by the lower index everywhere ,
   so the layout is deterministic . returns the blocks in layout order .   */
template <version_t version_v, class R1 = std::span<const uintlen_t>,
          class R2 = std::span<const uintlen_t>>
MJZ_CX_FN std::vector<uintlen_t>
calculate_block_layout(const basic_forest_t<version_v, R1> &succs_of_node_,
                       auto &&edge_weight,
                       auto &&block_weight) noexcept requires
    requires(uintlen_t edge_index, uintlen_t block_index) {
  { edge_weight(+edge_index) }
  noexcept->std::convertible_to<uintlen_t>;
  { block_weight(+block_index) }
  noexcept->std::convertible_to<uintlen_t>;
}
{
  const uintlen_t node_count = succs_of_node_.node_count();
  const auto succs = succs_of_node_.range();
  std::vector<uintlen_t> placed(node_count, 0);
  std::vector<uintlen_t> order{};
  order.reserve(node_count);

  // the seeds by ( weight descending , id ascending ) : precomputed once
  // ( the old per chain rescan was quadratic ) . popping the first
  // unplaced seed of the sorted order is exactly the scan ' s pick .
  std::vector<uintlen_t> by_weight(node_count);
  for (uintlen_t block = 0; block < node_count; block++)
    by_weight[block] = block;
  const auto weight_of = [&](uintlen_t block) noexcept {
    return uintlen_t(block_weight(+block));
  };
  std::ranges::sort(by_weight, [&](uintlen_t a, uintlen_t b) noexcept {
    if (weight_of(a) != weight_of(b))
      return weight_of(a) > weight_of(b);
    return a < b;
  });
  uintlen_t next_seed{};

  while (order.size() < node_count) {
    while (next_seed < node_count && placed[by_weight[next_seed]])
      next_seed++;
    asserts(asserts.assume_rn, next_seed < node_count);
    uintlen_t seed = by_weight[next_seed];
    for (;;) {
      placed[seed] = 1;
      order.push_back(seed);
      uintlen_t best_edge = uintlen_t(-1);
      uintlen_t best_target = uintlen_t(-1);
      uintlen_t edge = uintlen_t(succs_of_node_.basic_index_range()[seed].i);
      for (uintlen_t target : succs[seed]) {
        if (!placed[target]) {
          if (best_target == uintlen_t(-1) ||
              uintlen_t(edge_weight(+edge)) >
                  uintlen_t(edge_weight(+best_edge))) {
            best_edge = edge;
            best_target = target;
          }
        }
        edge++;
      }
      if (best_target == uintlen_t(-1))
        break;
      seed = best_target;
    }
  }
  return order;
}
};     // namespace mjz::graph_ns
#endif // MJZ_SRC_GRAPH_layout_FILE_
