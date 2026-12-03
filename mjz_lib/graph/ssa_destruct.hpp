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

#ifndef MJZ_SRC_GRAPH_ssa_destruct_FILE_
#define MJZ_SRC_GRAPH_ssa_destruct_FILE_
#include "ssa.hpp"

MJZ_EXPORT
//
namespace mjz::graph_ns {

/* ============ parallel copy resolution ============
 * sequences one set of parallel ( simultaneous ) copies into ordinary
 * sequential moves with identical semantics :
 *   parallel : all sources are read before any destination is written .
 * the pairs are ( dst_location[i] , src_location[i] ) for i in
 * [0 , pair_count) , accessed through the get_dst/get_src callbacks (
 * locations are opaque ids ) . identity copies ( dst == src ) are dropped
 * ( and not emitted ) . moves are emitted as
 *   emit_move(dst , src , pair_index , sequence_index)
 * in execution order ; pair_index is the pair the move belongs to ( the
 * move that closes a broken cycle belongs to the pair the cycle was broken
 * at ) . copy cycles ( a := b , b := a , ... ) are broken with temporary
 * locations requested from alloc_temp() -> temp_location .
 * returns the emitted move count .
 * complexity O(pair_count^2) per pass with at most pair_count passes ,
 * which is fine for the per edge sets phi destruction produces .
 */
MJZ_CX_FN uintlen_t resolve_parallel_copies(uintlen_t pair_count,
                                            auto &&get_dst, auto &&get_src,
                                            auto &&alloc_temp,
                                            auto &&emit_move) noexcept {
  std::vector<uintlen_t> pending(pair_count, uintlen_t(-1));
  uintlen_t pending_count = pair_count;
  for (uintlen_t i = 0; i < pair_count; ++i) {
    if (get_dst(+i) == get_src(+i)) {
      pending[i] = uintlen_t(-2); // identity : dropped
      pending_count--;
    }
  }
  uintlen_t emitted{};

  // is dst a source of any other pending move ?
  auto is_pending_source = [&](uintlen_t location) noexcept {
    for (uintlen_t j = 0; j < pair_count; ++j) {
      if (pending[j] == uintlen_t(-1) && get_src(+j) == location)
        return true;
    }
    return false;
  };

  // emit every move whose destination nobody still reads
  bool changed = true;
  while (changed && pending_count) {
    changed = false;
    for (uintlen_t i = 0; i < pair_count; ++i) {
      if (pending[i] != uintlen_t(-1))
        continue;
      if (is_pending_source(get_dst(+i)))
        continue;
      emit_move(get_dst(+i), get_src(+i), +i, +emitted);
      emitted++;
      pending[i] = uintlen_t(-2);
      pending_count--;
      changed = true;
    }
  }
  if (!pending_count)
    return emitted;

  // the rest are cycles : follow dst -> src links around each cycle .
  std::vector<uintlen_t> on_cycle(pair_count, 0);
  for (uintlen_t start = 0; start < pair_count; ++start) {
    if (pending[start] != uintlen_t(-1) || on_cycle[start])
      continue;
    // collect the cycle through start
    std::vector<uintlen_t> cycle{};
    uintlen_t current = start;
    bool closed = false;
    for (;;) {
      on_cycle[current] = 1;
      cycle.push_back(current);
      // the next move is the one whose dst equals this move's src
      uintlen_t next = uintlen_t(-1);
      for (uintlen_t j = 0; j < pair_count; ++j) {
        if (pending[j] == uintlen_t(-1) && get_dst(+j) == get_src(+current)) {
          next = j;
          break;
        }
      }
      if (next == uintlen_t(-1)) {
        // not a pure cycle ( should not happen after the greedy phase ) ;
        // emit it directly so progress is guaranteed .
        closed = false;
        break;
      }
      if (on_cycle[next]) {
        closed = true;
        break;
      }
      current = next;
    }
    if (!closed) {
      emit_move(get_dst(+start), get_src(+start), +start, +emitted);
      emitted++;
      pending[start] = uintlen_t(-2);
      pending_count--;
      continue;
    }
    // break the cycle at `start` : tmp := src(start) saves the value that
    // the LAST move of the chain would read ; then the moves AFTER start
    // in link order ( their sources are still intact ) ; close with
    // dst(start) := tmp .
    const uintlen_t temp = alloc_temp();
    emit_move(temp, get_src(+start), +start, +emitted);
    emitted++;
    for (uintlen_t k = 1; k < cycle.size(); ++k) {
      const uintlen_t move = cycle[k];
      emit_move(get_dst(+move), get_src(+move), +move, +emitted);
      emitted++;
      pending[move] = uintlen_t(-2);
      pending_count--;
    }
    emit_move(get_dst(+start), temp, +start, +emitted);
    emitted++;
    pending[start] = uintlen_t(-2);
    pending_count--;
  }
  return emitted;
}

/* ============ SSA destruction ============
 * SSA destruction : edge specific phi copies + critical edge handling +
 * parallel copy resolution + phi removal , all reported through callbacks .
 *
 * inputs ( the same structures rename_ssa consumes ) :
 *   succs_of_block / preds_of_block : the CSR CFG .
 *   succ_edge_to_pred_bijective_map : succ edge -> pred edge bijection (
 *       make_inv_bij output ; after make_edge_class_grouped_forest
 *       recompose it through old_edge_to_new ) .
 *   phis_of_block : phi rows per block ; phis_of_block.edges[phi] = var of
 *       the phi . the SSA source index of phi p in block b is
 *       source_count + p ( rename_ssa's numbering ) .
 *   phi_operand_source_of(phi , pred_edge) -> the SSA source index of the
 *       phi's operand coming in over that predecessor edge ( rename_ssa's
 *       set_phi_slot output : reach of (phi , pred edge) ) . may return
 *       uintlen_t(-1) : the operand is undefined on that path .
 *
 * locations : every SSA source index is mapped to an allocation location
 * through location_of_source(source_index) . the default identity mapping
 * ( every source is its own location ) never forms copy cycles except
 * identities ; coalesced mappings ( several sources share one location ,
 * e.g. after register allocation ) do form cycles and they are resolved
 * by resolve_parallel_copies with temps .
 *
 * callbacks :
 *   critical_edge_callback(succ_edge , pred_edge , from , to)
 *       fires BEFORE the copies of a critical edge ( from has multiple
 *       successors AND to has multiple predecessors ) . the caller must
 *       split the edge or place the copies appropriately ; the copies are
 *       still emitted in edge order so the caller can place them in the
 *       split block . non critical edges need no split : the copies go at
 *       the end of `from` ( when `from` has one successor ) or the start
 *       of `to` ( when `to` has one predecessor ) .
 *   copy_callback(dst_location , src_location , succ_edge , pred_edge ,
 *                 from , to , phi , var , sequence_index)
 *       one sequential move of the edge's resolved copy program . the
 *       moves of one edge execute in sequence_index order and together
 *       implement the parallel semantics of that edge's phi copies .
 *   temp_callback(temp_location , succ_edge) — a cycle breaking temporary
 *       was used on that edge ( alloc_temp style ) .
 *   remove_phi_callback(phi , block , var) — every phi , after all the
 *       copies have been emitted ; the phis are all gone now .
 *
 * the operand of phi `p` on edge (from , to) IS the location of
 * phi_operand_source_of(p , pred_edge) ; every predecessor edge of `to`
 * ( duplicate edges included ) gets exactly one operand per phi , so the
 * edge to phi operand correspondence is exact by construction .
 */
template <version_t version_v, class Rsu = std::span<const uintlen_t>,
          class Rpr = std::span<const uintlen_t>,
          class Rph = std::span<const uintlen_t>,
          usable_index_range_c<version_v> spbij_t>
MJZ_CX_FN uintlen_t destroy_ssa(
    const basic_forest_t<version_v, Rsu> &succs_of_block,
    const basic_forest_t<version_v, Rpr> &preds_of_block,
    const spbij_t &succ_edge_to_pred_bijective_map,
    const basic_forest_t<version_v, Rph> &phis_of_block, uintlen_t source_count,
    auto &&phi_operand_source_of, auto &&location_of_source,
    auto &&critical_edge_callback, auto &&copy_callback, auto &&temp_callback,
    auto &&remove_phi_callback) noexcept {
  const uintlen_t node_count = succs_of_block.node_count();
  auto succ_rows = succs_of_block.index_range();
  auto pred_rows = preds_of_block.index_range();
  auto phi_rows = phis_of_block.index_range();
  uintlen_t copy_count{};

  for (uintlen_t from : succs_of_block.node_index_range()) {
    const uintlen_t succ_begin = succs_of_block.nodes_index[from];
    const uintlen_t succ_end = (from + 1 < node_count)
                                   ? succs_of_block.nodes_index[from + 1]
                                   : succs_of_block.edge_count();
    const uintlen_t succ_count = succ_end - succ_begin;
    for (uintlen_t succ_edge : succ_rows[from]) {
      const uintlen_t to = succs_of_block.edges[succ_edge];
      const uintlen_t pred_edge = succ_edge_to_pred_bijective_map[succ_edge];
      if (phi_rows[to].empty())
        continue;
      const uintlen_t pred_count = uintlen_t(std::ranges::size(pred_rows[to]));
      const bool is_critical = succ_count > 1 && pred_count > 1;
      if (is_critical)
        critical_edge_callback(+succ_edge, +pred_edge, +from, +to);
      // collect the parallel copies of this edge
      std::vector<uintlen_t> phis{};
      for (uintlen_t phi : phi_rows[to])
        phis.push_back(phi);
      auto get_dst = [&](uintlen_t i) noexcept {
        return location_of_source(source_count + phis[i]);
      };
      auto get_src = [&](uintlen_t i) noexcept {
        return location_of_source(phi_operand_source_of(phis[i], pred_edge));
      };
      uintlen_t edge_temp_count = 0;
      auto alloc_temp = [&]() noexcept {
        // a fresh location id : deterministic and past every source id .
        const uintlen_t temp_id = source_count * 2 +
                                  phis_of_block.edge_count() + succ_edge * 4 +
                                  edge_temp_count;
        edge_temp_count++;
        temp_callback(temp_id, +succ_edge);
        return temp_id;
      };
      copy_count += resolve_parallel_copies(
          uintlen_t(phis.size()), get_dst, get_src, alloc_temp,
          [&](uintlen_t dst, uintlen_t src, uintlen_t pair_index,
              uintlen_t /*sequence*/) noexcept {
            copy_callback(dst, src, +succ_edge, +pred_edge, +from, +to,
                          +phis[pair_index],
                          +phis_of_block.edges[phis[pair_index]], +copy_count);
            copy_count++;
          });
    }
  }
  // every phi is gone now
  for (uintlen_t block : phis_of_block.node_index_range())
    for (uintlen_t phi : phi_rows[block])
      remove_phi_callback(+phi, +block, +phis_of_block.edges[phi]);
  return copy_count;
}

};     // namespace mjz::graph_ns
#endif // MJZ_SRC_GRAPH_ssa_destruct_FILE_
