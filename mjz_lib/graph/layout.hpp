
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
MJZ_CX_FN std::vector<uintlen_t> calculate_block_frequencies(
    uintlen_t node_count, entries_t &&entry_nodes, uintlen_t entry_weight,
    const basic_forest_t<version_v, R1> &succs_of_node_, auto &&edge_multiplier,
    uintlen_t saturation_cap) noexcept requires requires(uintlen_t edge_index) {
  { edge_multiplier(+edge_index) }
  noexcept->std::convertible_to<uintlen_t>;
}
{
  std::vector<uintlen_t> frequency(node_count, 0);
  if (!node_count)
    return frequency;
  const auto succs = succs_of_node_.range();
  std::vector<uintlen_t> is_entry(node_count, 0);
  for (uintlen_t entry : std::forward<entries_t>(entry_nodes))
    if (entry < node_count)
      is_entry[entry] = 1;

  // the whole sweep iterates from the source side , so every multiplier
  // lookup is a direct edge id : contribution = saturate ( freq * mult ) .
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

  // jacobi sweeps from below : the values only grow to the least fixpoint ,
  // the cap bounds the lattice so the fixpoint always lands .
  std::vector<uintlen_t> next(node_count, 0);
  for (bool changed = true; changed;) {
    std::ranges::fill(next, 0);
    for (uintlen_t pred = 0; pred < node_count; pred++) {
      if (!frequency[pred])
        continue;
      uintlen_t edge = uintlen_t(succs_of_node_.basic_index_range()[pred].i);
      for (uintlen_t target : succs[pred]) {
        saturating_add(
            next[target],
            saturating_mul(frequency[pred], uintlen_t(edge_multiplier(+edge))));
        edge++;
      }
    }
    for (uintlen_t block = 0; block < node_count; block++)
      if (is_entry[block])
        saturating_add(next[block], entry_weight);
    changed = false;
    for (uintlen_t block = 0; block < node_count; block++) {
      if (next[block] != frequency[block]) {
        frequency[block] = next[block];
        changed = true;
      }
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

  // the seeds by ( weight descending , id ascending ) : a plain stable scan
  // per chain seed keeps the code branch simple for the sizes that matter .
  while (order.size() < node_count) {
    uintlen_t seed = uintlen_t(-1);
    for (uintlen_t block = 0; block < node_count; block++) {
      if (placed[block])
        continue;
      if (seed == uintlen_t(-1) ||
          uintlen_t(block_weight(+block)) > uintlen_t(block_weight(+seed)))
        seed = block;
    }
    asserts(asserts.assume_rn, seed != uintlen_t(-1));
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
