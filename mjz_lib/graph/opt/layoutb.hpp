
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
#include "../csr.hpp"
#include "use_lists.hpp"

MJZ_EXPORT
//
namespace mjz::graph_ns::opt_ns {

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
    requires(edge_id_t<version_v> edge_id) {
  { edge_multiplier(+edge_id) }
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
  // pred edge -> succ edge bijection ( make_inverse_to_normal_bij ) .
  const auto [preds, pred_edge_to_succ_edge] =
      succs_of_node_.make_inverse_to_normal_bij(node_count);

  std::vector<uintlen_t> is_entry(node_count, 0);
  for (uintlen_t entry : std::forward<entries_t>(entry_nodes))
    if (entry < node_count)
      is_entry[entry] = 1;

  dedup_worklist_t<version_v> work{node_count};
  for (uintlen_t entry = 0; entry < node_count; entry++)
    if (is_entry[entry])
      work.push(entry);

  while (work.has_next()) {
    const uintlen_t block = work.pop_next();
    uintlen_t sum{};
    for (auto pred_eid : preds.edge_range()[block]) {
      const uintlen_t source = pred_eid.to;
      if (frequency[source])
        // the multiplier is the SUCC arc : the bijection answers its
        // index , the pred row answers its endpoints -- the full triple
        // at hand , the flat index face retired .
        saturating_add(
            sum, saturating_mul(frequency[source],
                                uintlen_t(edge_multiplier(edge_id_t<version_v>{
                                    pred_edge_to_succ_edge[pred_eid.index],
                                    source, block}))));
    }
    if (is_entry[block])
      saturating_add(sum, entry_weight);
    if (sum > frequency[block]) {
      frequency[block] = sum;
      for (uintlen_t target : succs_of_node_.range()[block])
        work.push(target);
    }
  }
  return frequency;
}

/* ===== the greedy weighted chain layout ==================================
   THE MODEL : the client supplies a block weight ( the frequency ) and an
   edge weight ( the expected taken count ) . the layout walks chains : the
   heaviest unplaced block seeds a chain , then the heaviest ( edge weight )
   edge to an unplaced successor extends it by fallthrough , until no
   unplaced successor remains . the leftover blocks ( unreachable )
   land at the tail , ascending . the tie breaks are the lower id for
   the seeds and the earliest CSR slot for the chain step ( the code
   compares the edge weight only -- an equal weight never displaces
   the earlier arc ) , so the layout is deterministic . returns the
   blocks in layout order .                                   */
template <version_t version_v, class R1 = std::span<const uintlen_t>,
          class R2 = std::span<const uintlen_t>>
MJZ_CX_FN std::vector<uintlen_t>
calculate_block_layout(const basic_forest_t<version_v, R1> &succs_of_node_,
                       auto &&edge_weight,
                       auto &&block_weight) noexcept requires
    requires(edge_id_t<version_v> edge_id, uintlen_t block_index) {
  { edge_weight(+edge_id) }
  noexcept->std::convertible_to<uintlen_t>;
  { block_weight(+block_index) }
  noexcept->std::convertible_to<uintlen_t>;
}
{
  const uintlen_t node_count = succs_of_node_.node_count();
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
      for (auto succ_eid : succs_of_node_.edge_range()[seed]) {
        const uintlen_t target = succ_eid.to;
        if (placed[target])
          continue;
        // the arcs of THIS chain step all leave seed -- the full
        // triple rides the walk ( the old face stripped the id to
        // its index ) .
        if (best_target == uintlen_t(-1) ||
            uintlen_t(edge_weight(+succ_eid)) >
                uintlen_t(edge_weight(
                    edge_id_t<version_v>{best_edge, seed, best_target}))) {
          best_edge = succ_eid.index;
          best_target = target;
        }
      }
      if (best_target == uintlen_t(-1))
        break;
      seed = best_target;
    }
  }
  return order;
}
};     // namespace mjz::graph_ns::opt_ns
#endif // MJZ_SRC_GRAPH_layout_FILE_
