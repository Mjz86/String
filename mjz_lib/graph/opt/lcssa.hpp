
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

#ifndef MJZ_SRC_OPT_lcssa_FILE_
#define MJZ_SRC_OPT_lcssa_FILE_
#include "../csr.hpp"
#include "../idf.hpp"

MJZ_EXPORT
//
namespace mjz::graph_ns::opt_ns {

/* ===== the loop closed SSA exit layer ====================================
   THE MODEL : the client owns the loop membership ( is_in_loop ( block ) )
   and supplies the dominance frontiers ( of the ordinary dominators ) plus
   the pred forest . the exit blocks are the out of loop blocks with at
   least one in loop pred . the LCSSA phi layer for a value escaping the
   loop is the phi placement of a value DEFINED at every exit block : the
   seed exits themselves plus their iterated dominance frontiers , the
   whole set filtered to the outside of the loop . with those phis in
   place every outside use of an escaping value is dominated by an exit
   phi ( the Cytron placement theorem over the exit def set ) . the set is
   value independent : which values flow through which exit is the client
   ' s policy .
   returns the phi blocks , ascending .                                     */
template <version_t version_v = version_t{},
          class R = std::span<const uintlen_t>,
          class R2 = std::span<const uintlen_t>>
MJZ_CX_FN std::vector<uintlen_t> calculate_loop_exit_phi_blocks(
    const basic_forest_t<version_v, R> &dominance_frontiers_,
    const basic_forest_t<version_v, R2> &preds_of_node_,
    auto &&is_in_loop) noexcept
  requires requires(uintlen_t block_index) {
    { is_in_loop(+block_index) } noexcept -> std::convertible_to<bool>;
  }
{
  const uintlen_t node_count = dominance_frontiers_.node_count();
  std::vector<uintlen_t> exits{};
  for (uintlen_t block = 0; block < node_count; block++) {
    if (is_in_loop(+block))
      continue;
    for (uintlen_t pred : preds_of_node_.range()[block])
      if (is_in_loop(+pred)) {
        exits.push_back(block);
        break;
      }
  }
  if (exits.empty())
    return exits;
  // the frontier closure of the exit seeds ( the seeds themselves are not
  // part of the idf helper ' s answer , so they ride along separately ) .
  // the idf kernel canonicalizes its answer ( sorted , unique ) and the
  // exits arrive ascending — the two sorted rows merge in O ( V ) instead
  // of sorting the union , and the final unique still folds an exit that
  // rides its own frontier closure .
  std::vector<uintlen_t> closure =
      calculate_iterated_dominance_frontiers_given_dominance_frontiers<
          version_v>(dominance_frontiers_, exits);
  std::vector<uintlen_t> outside{};
  outside.reserve(closure.size());
  for (uintlen_t block : closure)
    if (block < node_count && !is_in_loop(+block))
      outside.push_back(block);
  std::vector<uintlen_t> filtered{};
  filtered.reserve(exits.size() + outside.size());
  std::ranges::merge(std::move(exits), std::move(outside),
                     std::back_inserter(filtered));
  filtered.erase(std::unique(filtered.begin(), filtered.end()), filtered.end());
  return filtered;
}
}; // namespace mjz::graph_ns::opt_ns
#endif // MJZ_SRC_OPT_lcssa_FILE_
