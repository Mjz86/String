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

#ifndef MJZ_SRC_OPT_ssa_debug_FILE_
#define MJZ_SRC_OPT_ssa_debug_FILE_
#include "../ssa.hpp"

MJZ_EXPORT
//
namespace mjz::graph_ns::opt_ns {

/* ============ debug information / source variable mappings ============
 * passes delete and renumber SSA sources ( DCE , trivial phi replacement ,
 * destruction coalescing ) . debug info rows reference sources , so the
 * ids they hold must be remapped the same way . these helpers do the
 * bookkeeping generically :
 */

// the compaction map after deletions : keep_source(source) -> bool is the
// caller's per-source verdict ( e.g. the NOT dead / NOT replaced set ) ,
// surviving sources keep their relative order , and
// on_remap(old_source , new_source or uintlen_t(-1)) fires for every old
// source id in order . returns the survivor count .
template <version_t version_v = version_t{}>
MJZ_CX_FN uintlen_t remap_source_ids(uintlen_t source_count, auto &&keep_source,
                                     auto &&on_remap) noexcept
  requires requires(uintlen_t old_source_index, uintlen_t new_source_index) {
    { keep_source(+old_source_index) } noexcept -> std::same_as<bool>;
    { on_remap(+old_source_index, +new_source_index) } noexcept;
  }
{
  uintlen_t survivor_count{};
  for (uintlen_t old_source = 0; old_source < source_count; ++old_source) {
    if (!keep_source(+old_source)) {
      on_remap(+old_source, +uintlen_t(-1));
      continue;
    }
    on_remap(+old_source, +survivor_count);
    survivor_count++;
  }
  return survivor_count;
}

// remaps a row of debug references through new_of_old ( uintlen_t(-1) =
// the referenced source is gone ) :
//   on_mapped(row , old_source , new_source) for surviving references ,
//   on_deleted(row , old_source) for dangling ones .
// rows are caller defined : the row index is passed through untouched , so
// the caller can point at her own debug entries ( variable , location ,
// expression , ... ) .
template <version_t version_v = version_t{}>
MJZ_CX_FN uintlen_t remap_debug_source_refs(const auto &source_refs,
                                            const auto &new_of_old,
                                            auto &&on_mapped,
                                            auto &&on_deleted) noexcept
  requires requires(uintlen_t row_index, uintlen_t old_source_index,
                    uintlen_t new_source_index) {
    { on_mapped(+row_index, +old_source_index, +new_source_index) } noexcept;
    { on_deleted(+row_index, +old_source_index) } noexcept;
  }
{
  uintlen_t dangling_count{};
  uintlen_t row = 0;
  for (const uintlen_t old_source : source_refs) {
    asserts(old_source < uintlen_t(std::ranges::size(new_of_old)));
    const uintlen_t new_source = new_of_old[old_source];
    if (new_source == uintlen_t(-1)) {
      dangling_count++;
      on_deleted(+row, +old_source);
    } else {
      on_mapped(+row, +old_source, +new_source);
    }
    row++;
  }
  return dangling_count;
}

/* ============ SSA live ranges over the linear reflow order ============
 * the linear position of every event comes from calculate_reflow_plan (
 * ssa.hpp ) — the caller's block order . the event model is the ssa bundle
 * 's callback face ( the same contract as run_known_bits_analysis /
 * run_constant_propagation ) : the caller answers
 *   read_source_of_event ( block , event ) -> the read operand ' s source
 *     ( -1 : the event does not read ) ,
 *   write_source_of_event ( block , event ) -> the defined source
 *     ( -1 : the event does not write ) ,
 *   phi_operand_source_of ( phi , edge ) -> the operand ' s source
 *     ( -1 : undefined ) . the arc rides the BI edge id ( the succ
 *     index , the pred index , the from , the to ) -- the rename family 's
 *     id discipline ( destroy_ssa 's ) .
 * the live range of a source is
 *   [ first linear position where it is defined ,
 *     last linear position where it is used ]
 * where
 *   - a write event defines its source at its own linear position ,
 *   - a phi defines its source at its block's entry position
 *     ( reflow_plan[block] ) ,
 *   - a read uses its reaching source at the read's linear position ,
 *   - a phi operand uses its source at the END of the predecessor block
 *     ( reflow_plan[from + 1] — the standard linear scan approximation ) .
 * ranges come out as basic_index_range_t ( i = first , n = span ) which
 * the lib's color_timeline ( color.hpp ) consumes directly for stack slot
 * assignment .
 * sources never defined are reported with an empty range .
 */
template <version_t version_v = version_t{},
          class Rsu = std::span<const uintlen_t>,
          class Rpr = std::span<const uintlen_t>,
          class Rph = std::span<const uintlen_t>,
          usable_index_range_c<version_v> spbij_t>
MJZ_CX_FN uintlen_t for_each_source_live_range(
    const basic_forest_t<version_v, Rsu> &succs_of_block,
    const basic_forest_t<version_v, Rpr> &preds_of_block,
    // the bijection IS consulted now : the phi-operand seat rides the BI
    // arc ( the rename family 's id discipline ) , and the pred-side walk
    // needs the inverse ( the succ id of each pred arc ) to mint it .
    const spbij_t &succ_edge_to_pred_bijective_map,
    const basic_forest_t<version_v, Rph> &phis_of_block,
    const auto &events_of_block, uintlen_t source_count,
    const auto &reflow_plan, auto &&read_source_of_event,
    auto &&write_source_of_event, auto &&phi_operand_source_of,
    auto &&on_source_live_range) noexcept
  requires requires(uintlen_t block_index, uintlen_t event_index,
                    uintlen_t phi_index, bi_edge_id_t<version_v> edge,
                    uintlen_t source_index, uintlen_t begin_position,
                    uintlen_t span_count) {
    {
      read_source_of_event(+block_index, +event_index)
    } noexcept -> std::same_as<uintlen_t>;
    {
      write_source_of_event(+block_index, +event_index)
    } noexcept -> std::same_as<uintlen_t>;
    {
      phi_operand_source_of(+phi_index, edge)
    } noexcept -> std::same_as<uintlen_t>;
    {
      on_source_live_range(+source_index, +begin_position, +span_count)
    } noexcept;
  }
{
  const uintlen_t node_count = succs_of_block.node_count();
  const uintlen_t phi_count = phis_of_block.edge_count();
  const uintlen_t total_source_count = source_count + phi_count;
  const uintlen_t first_section = node_count + 1;
  auto phi_rows = phis_of_block.index_range();
  std::vector<uintlen_t> first(total_source_count, uintlen_t(-1));
  std::vector<uintlen_t> last(total_source_count, 0);
  auto define = [&](uintlen_t source, uintlen_t position) noexcept {
    if (source == uintlen_t(-1))
      return;
    if (first[source] == uintlen_t(-1) || position < first[source])
      first[source] = position;
  };
  auto use = [&](uintlen_t source, uintlen_t position) noexcept {
    if (source == uintlen_t(-1))
      return;
    if (position > last[source])
      last[source] = position;
  };
  {
    uintlen_t global_event = 0;
    for (uintlen_t block = 0; block < node_count; ++block) {
      const uintlen_t event_count =
          uintlen_t(std::ranges::size(events_of_block[block]));
      for (uintlen_t event_index = 0; event_index < event_count;
           ++event_index) {
        const uintlen_t position =
            uintlen_t(reflow_plan[first_section + global_event]);
        define(write_source_of_event(+block, +event_index), position);
        use(read_source_of_event(+block, +event_index), position);
        global_event++;
      }
    }
  }
  // phis : def at block entry , uses at each pred's end ( pred rows
  // iterate by GLOBAL pred edge id )
  const std::vector<uintlen_t> pred_edge_to_succ =
      range_bijective_inv<version_v>(succ_edge_to_pred_bijective_map);
  for (uintlen_t block = 0; block < node_count; ++block) {
    for (uintlen_t phi : phi_rows[block]) {
      define(source_count + phi, uintlen_t(reflow_plan[block]));
      for (auto pred_eid : preds_of_block.edge_range()[block]) {
        // the BI arc : the succ id ( the inverse bijection ) , the pred
        // id , the from ( the pred block -- pred_eid.to in the pred
        // forest 's orientation ) , the to ( the phi 's own block ) .
        const bi_edge_id_t<version_v> edge{pred_edge_to_succ[pred_eid.index],
                                           pred_eid.index, pred_eid.to,
                                           pred_eid.from};
        const uintlen_t operand = phi_operand_source_of(+phi, edge);
        const uintlen_t from = pred_eid.to;
        use(operand, uintlen_t(reflow_plan[from + 1]));
      }
    }
  }
  // report
  uintlen_t range_count = 0;
  for (uintlen_t source = 0; source < total_source_count; ++source) {
    if (first[source] == uintlen_t(-1))
      continue; // never defined : no range
    const uintlen_t span =
        (first[source] > last[source]) ? 1 : last[source] - first[source] + 1;
    range_count++;
    on_source_live_range(+source, +first[source], +span);
  }
  return range_count;
}

}; // namespace mjz::graph_ns::opt_ns
#endif // MJZ_SRC_OPT_ssa_debug_FILE_
