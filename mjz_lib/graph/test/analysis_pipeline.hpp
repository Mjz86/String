/*MIT License

Copyright (c) 2026 Mjz86

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software") to deal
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
// THE SIMPLE ANALYSIS PIPELINE -- the one-call analysis bundle over a CFG .
//
// the chain , exactly the stages the consumers hand-rolled one call at a
// time , stated once :
//   the successor CSR in -> preds ( the inverse CSR ) -> immediate
//   dominators ( the from_entry / from_entries pair , Lengauer-Tarjan )
//   -> dominator forest ( the children rows ) -> dominance intervals (
//   the DFS ( begin , end ) numbering , dominates ( d , s ) an integer
//   containment test ) -> natural loops per header ( the member rows ,
//   the zero-sized headers counted ) -> the nesting ranks ( inner-most
//   per node , outer-most + nest per loop ) -> dominance frontiers (
//   keyed by block ) .
//
// the entry faces mirror dom.hpp 's own pair : from_entry ( the single
// entry , self-idomed , the unreachable -1 ) and from_entries ( the
// synthetic-root twin , many entries , the SAME -1 unreachables ) . the
// two agree call for call on a single-entry graph , so a consumer may
// hold either .
//
// the consumer contract : the bundle is the STANDARD table set a CFG
// consumer reads ( the compiler tree 's analysis bundle -- its analyze ( )
// hand-rolled exactly these calls in exactly this order -- is the first
// rider , byte-identical tables by construction ) ; the battery block +
// the s88 fuzz round pin the chain against the direct kernel calls (
// the delegation identity ) and the brute oracles ( the remove-a-node
// dominators , the idom-chain dominance , the definition frontiers ,
// the flood loops ) .
#ifndef MJZ_SRC_GRAPH_TEST_analysis_pipeline_FILE_
#define MJZ_SRC_GRAPH_TEST_analysis_pipeline_FILE_
#include "../csr.hpp"
#include "../dom.hpp"
#include "../idf.hpp"
#include "../loop.hpp"
#include "../search.hpp"

MJZ_EXPORT
//
namespace mjz::graph_ns {

// the analysis bundle : every field is the standard table a CFG
// consumer reads ( the field names spell the kernel parameter names
// they came from ) .
template <version_t version_v> struct analysis_pipeline_t {
  // the inverse of the successor CSR ( the predecessor rows -- the
  // transpose the dominator / loop / frontier stages all read ) .
  treversal_result_t<version_v> preds_of_node{};
  // the immediate dominators : the entry ( each entry ) self-idomed ,
  // the unreachable -1 , the rest the unique closest dominator .
  std::vector<uintlen_t> idoms_of_node{};
  // the dominator TREE as children rows ( idom -> its children ; the
  // roots are the entries and the unreachable ) .
  treversal_result_t<version_v> dominator_forest{};
  // the DFS interval pair : d dominates s iff begin[d] <= begin[s] &&
  // end[d] >= end[s] ( 0 = never entered , the unreachable marker ) .
  std::vector<uintlen_t> dominance_interval_begin{};
  std::vector<uintlen_t> dominance_interval_end{};
  // the natural-loop member rows keyed by header ( [ header , the
  // back-edge sources , the rest of the loop ] , the zero-sized
  // headers counted ) .
  treversal_result_t<version_v> natural_loops{};
  // the nesting ranks : inner-most loop per NODE ( -1 = in no loop ) ,
  // outer-most loop + nesting depth per LOOP ( the first loops-count
  // slots , sized node_count to mirror the driver the family ships ) .
  std::vector<uintlen_t> inner_most_loop_of_node{};
  std::vector<uintlen_t> outer_most_loop_of_loop{};
  std::vector<uintlen_t> nest_of_loop{};
  // the dominance frontiers keyed by block ( DF ( d ) = the join
  // blocks first reachable from d without passing through d ) .
  treversal_result_t<version_v> dominance_frontiers{};
  uintlen_t node_count{};
};

// the shared tail , stated once ( both entry faces ride it ) : preds
// inverse -> dominator forest -> dominance intervals -> natural loops
// + the nesting ranks -> dominance frontiers .
template <version_t version_v, class R = std::span<const uintlen_t>>
MJZ_CX_FN analysis_pipeline_t<version_v>
run_analysis_pipeline_(const basic_forest_t<version_v, R> &succs_of_node,
                       treversal_result_t<version_v> &&preds_of_node,
                       std::vector<uintlen_t> &&idoms_of_node) noexcept {
  analysis_pipeline_t<version_v> ret{};
  ret.node_count = succs_of_node.node_count();
  ret.preds_of_node = std::move(preds_of_node);
  ret.idoms_of_node = std::move(idoms_of_node);
  ret.dominator_forest =
      make_dominator_forest_given_dominators<version_v>(ret.idoms_of_node);
  auto intervals =
      calculate_dominance_intervals_given_dominators_and_forest<version_v>(
          ret.dominator_forest, ret.idoms_of_node);
  ret.dominance_interval_begin = intervals.first;
  ret.dominance_interval_end = intervals.second;
  ret.natural_loops =
      calculate_natural_loops_with_header_given_dominance_intervals<version_v>(
          ret.dominance_interval_begin, ret.dominance_interval_end,
          ret.preds_of_node, true);
  ret.inner_most_loop_of_node.assign(ret.node_count, uintlen_t(-1));
  ret.outer_most_loop_of_loop.assign(ret.node_count, 0);
  ret.nest_of_loop.assign(ret.node_count, 0);
  calculate_nesting_of_natural_loop_headers<version_v>(
      ret.natural_loops, ret.inner_most_loop_of_node,
      ret.outer_most_loop_of_loop, ret.nest_of_loop);
  ret.dominance_frontiers =
      calculate_dominance_frontiers_given_dominators<version_v>(
          ret.idoms_of_node, ret.preds_of_node);
  return ret;
}

// the single-entry face ( dom.hpp 's from_entry twin ) .
template <version_t version_v, class R = std::span<const uintlen_t>>
MJZ_CX_FN analysis_pipeline_t<version_v> run_analysis_pipeline_from_entry(
    const basic_forest_t<version_v, R> &succs_of_node,
    uintlen_t entry_node) noexcept {
  auto preds_of_node = succs_of_node.make_inv(succs_of_node.node_count());
  auto idoms_of_node = calculate_dominators_from_entry<version_v>(
      entry_node, succs_of_node, preds_of_node);
  return run_analysis_pipeline_<version_v>(
      succs_of_node, std::move(preds_of_node), std::move(idoms_of_node));
}

// the many-entries face ( dom.hpp 's from_entries twin , the synthetic
// root folded back : each entry self-idomed , the unreachable -1 ) .
template <version_t version_v, class R = std::span<const uintlen_t>,
          index_range_of_c<version_v> Rt = std::span<const uintlen_t>>
MJZ_CX_FN analysis_pipeline_t<version_v> run_analysis_pipeline_from_entries(
    const basic_forest_t<version_v, R> &succs_of_node,
    Rt &&entry_nodes) noexcept {
  return run_analysis_pipeline_<version_v>(
      succs_of_node, succs_of_node.make_inv(succs_of_node.node_count()),
      calculate_dominators_from_entries<version_v>(
          std::forward<Rt>(entry_nodes), succs_of_node));
}

}; // namespace mjz::graph_ns

#endif // MJZ_SRC_GRAPH_TEST_analysis_pipeline_FILE_
