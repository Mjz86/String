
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

#ifndef MJZ_SRC_GRAPH_cd_FILE_
#define MJZ_SRC_GRAPH_cd_FILE_
#include "csr.hpp"

MJZ_EXPORT
//
namespace mjz::graph_ns {

/* ===== control dependence ( the Ferrante - Ottenstein - Warren walk ) ===
   THE MODEL : the client supplies the immediate post dominators ( from
   calculate_post_dominators_from_exit / _from_exits ) and the CFG .
   for every edge b -> s where s does not post dominate b , the walk climbs
   the post dominator tree from s up to ( excluded ) the immediate post
   dominator of b , and every block on that walk is control dependent on b .
   the returned forest ' s row c lists the branches c is control dependent
   on , ascending by branch id ( the classic control dependence graph ,
   transposed ) .                                                 */
template <version_t version_v,
          usable_index_range_c<version_v> immidiate_post_dominators_t,
          class R = std::span<const uintlen_t>>
MJZ_CX_FN treversal_result_t<version_v> make_control_dependence_forest(
    immidiate_post_dominators_t &&immidiate_post_dominators,
    const basic_forest_t<version_v, R> &succs_of_node_) noexcept {
  const uintlen_t node_count = succs_of_node_.node_count();
  const auto succs = succs_of_node_.range();
  const auto ipdom = std::span(
      std::forward<immidiate_post_dominators_t>(immidiate_post_dominators)
          .data(),
      node_count);

  // the post dominator chain ends at a self parent ( the root ) , not at a
  // sentinel : both walks below stop on it . a block with no immediate
  // post dominator ( unreachable from every exit ) is post dominated by
  // nothing at all — not even by itself ( the lib ' s - 1 convention ) .
  auto postdominates = [&](uintlen_t pd, uintlen_t node) noexcept {
    uintlen_t walk = node;
    for (uintlen_t step = 0;; step++) {
      if (walk == uintlen_t(-1))
        return false;
      asserts(asserts.assume_rn, step <= node_count);
      if (walk == pd && ipdom[walk] != uintlen_t(-1))
        return true;
      const uintlen_t next = ipdom[walk];
      if (next == walk)
        return false;
      walk = next;
    }
  };

  treversal_result_t<version_v> ret{};
  ret.nodes_index.assign(node_count + 1, 0);
  std::vector<uintlen_t> stamp(node_count, uintlen_t(-1));

  // the shared chain walk : every block above s ( s included ) that does
  // not post dominate b , each once per ( block , branch ) pair ( the
  // stamp dedupe ) .
  auto walk_chain = [&](uintlen_t branch, uintlen_t successor,
                        auto &&visit) noexcept {
    uintlen_t walk = successor;
    for (uintlen_t step = 0;; step++) {
      asserts(asserts.assume_rn, step <= node_count);
      if (walk == uintlen_t(-1) || ipdom[walk] == uintlen_t(-1))
        break;
      if (!postdominates(walk, branch) && stamp[walk] != branch) {
        stamp[walk] = branch;
        visit(walk, branch);
      }
      const uintlen_t next = ipdom[walk];
      if (next == walk)
        break;
      walk = next;
    }
  };
  for (uintlen_t branch = 0; branch < node_count; branch++)
    for (uintlen_t successor : succs[branch])
      if (!postdominates(successor, branch))
        walk_chain(branch, successor, [&](uintlen_t block, uintlen_t) noexcept {
          ret.nodes_index[block + 1]++;
        });
  for (uintlen_t node = 0; node < node_count; node++)
    ret.nodes_index[node + 1] += ret.nodes_index[node];
  ret.edges.assign(ret.nodes_index[node_count], 0);
  std::vector<uintlen_t> fill(ret.nodes_index.begin(), ret.nodes_index.end());
  std::ranges::fill(stamp, uintlen_t(-1));
  for (uintlen_t branch = 0; branch < node_count; branch++)
    for (uintlen_t successor : succs[branch])
      if (!postdominates(successor, branch))
        walk_chain(branch, successor,
                   [&](uintlen_t block, uintlen_t b) noexcept {
                     ret.edges[fill[block]++] = b;
                   });
  ret.nodes_index.pop_back();
  return ret;
}

/* ===== the aggressive DCE liveness flood ==================================
   THE MODEL : a branch stays alive when something it controls is observable
   ( or alive itself ) : the flood starts at the observable blocks and walks
   the control dependence forest backwards ( from a block to the branches it
   depends on ) , so every branch on any control chain to an observable
   block is marked alive . is_observable ( block ) is the client ' s root
   predicate ; on_live_branch ( block ) fires once per alive branch ,
   ascending . returns the alive branch count .                               */
template <version_t version_v, class R = std::span<const uintlen_t>>
MJZ_CX_FN uintlen_t calculate_live_control_dependences(
    const basic_forest_t<version_v, R> &control_dependence_of_block_,
    auto &&is_observable, auto &&on_live_branch) noexcept requires
    requires(uintlen_t block_index) {
  { is_observable(+block_index) }
  noexcept->std::convertible_to<bool>;
  { on_live_branch(+block_index) }
  noexcept->std::same_as<void>;
}
{
  const uintlen_t node_count = control_dependence_of_block_.node_count();
  const auto controllers = control_dependence_of_block_.range();
  std::vector<uintlen_t> is_live(node_count, 0);
  std::vector<uintlen_t> work{};
  work.reserve(node_count);
  // the observables only seed the flood : an observable block is not itself
  // a live branch , its controllers are .
  for (uintlen_t block = 0; block < node_count; block++)
    if (is_observable(+block))
      work.push_back(block);
  for (uintlen_t head = 0; head < work.size(); head++) {
    for (uintlen_t controller : controllers[work[head]]) {
      if (is_live[controller])
        continue;
      is_live[controller] = 1;
      work.push_back(controller);
    }
  }
  uintlen_t live_count{};
  for (uintlen_t block = 0; block < node_count; block++)
    if (is_live[block]) {
      live_count++;
      on_live_branch(+block);
    }
  return live_count;
}
};     // namespace mjz::graph_ns
#endif // MJZ_SRC_GRAPH_cd_FILE_
