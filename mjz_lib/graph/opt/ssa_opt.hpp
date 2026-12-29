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

#ifndef MJZ_SRC_OPT_ssa_opt_FILE_
#define MJZ_SRC_OPT_ssa_opt_FILE_
#include "../search.hpp"
#include "../ssa.hpp"
#include "../ssa_events.hpp"
#include "../ssa_phi_info.hpp"
#include "base.hpp"

MJZ_EXPORT
//
namespace mjz::graph_ns::opt_ns {

/* ============ constant propagation ( generic sparse conditional ) ========
 * a Wegman Zadeck style sparse conditional constant propagation over the
 * renamed SSA event structure . the IR semantics are caller supplied : the
 * pass owns the lattices and the control flow , the caller only interprets
 * single events and single branches .
 *
 * source numbering : the events' own source ids ( 0 .. source_count ) and
 * the phis ( source_count + phi ) , exactly rename_ssa's numbering .
 *
 * lattice ( const_prop_value_t ) : top ( nothing known ) , const ( the
 * constant .value ) , over ( varies ) . meet(const , const) = const if
 * equal else over ; anything with over is over ; top is the identity .
 *
 * callbacks :
 *   source_of_event(block , event) -> the event ' s own result slot
 *       ( -1 : the event holds no slot , nothing stores and no branch
 *       queries it ) . the result lands there even for events that write
 *       nothing — that is how a branch condition event exposes its value
 *       to interpret_branch through value_of_source .
 *   read_source_of_event(block , event) -> source or uintlen_t(-1)
 *       the reaching def the event's read sees ( rename_ssa's
 *       set_read_source output ) .
 *   phi_operand_source_of(phi , edge) -> source or uintlen_t(-1)
 *       ( rename_ssa's set_phi_slot output : reach ) . the arc rides the
 *       BI edge id ( the succ index , the pred index , the from , the to )
 *       -- the rename family 's id discipline ( destroy_ssa 's ) .
 *   interpret_event(block , event , read_source , read_value)
 *       -> const_prop_value_t
 *       pure : the value the event produces . a missing read (
 *       uintlen_t(-1) ) arrives as top . the result is stored at the
 *       event's own source id ( even for events that write nothing , so
 *       branches can query it ) .
 *   interpret_branch(block , value_of_source) -> out edge bitmask
 *       bit i = the i-th out edge of the block ( in row order ) is
 *       executable . value_of_source(source) is the stored lattice value
 *       of any source ( use it to read the branch condition event ) .
 *       SCCP monotonicity : while the condition is still top return 0 (
 *       NO edge executable yet ) — the branch has not executed . bits are
 *       OR-ed into the edge executability , so masks only ever widen .
 * outputs ( at the fixpoint ) :
 *   on_source_value(source , value)  — the final lattice value
 *   on_block_state(block , executable) — false blocks are statically dead
 *   on_edge_state(edge , executable) — false edges are statically dead ;
 *       the arc rides the BI edge id too ( the walk 's own row order )
 */
// helper : the caller reports the branch mask over its out edges in row
// order ; bits past the out degree are ignored .
template <version_t version_v = version_t{}, class T>
MJZ_CX_FN uintlen_t out_degree_mask_truncated_(
    const basic_forest_t<version_v, T> &succs_of_block, uintlen_t block,
    uintlen_t mask) noexcept {
  const uintlen_t out_count =
      uintlen_t(std::ranges::size(succs_of_block.range()[block]));
  if (out_count >= 64)
    return mask;
  const uintlen_t all = (uintlen_t(1) << out_count) - 1;
  return mask & all;
}

struct const_prop_value_t {
  uint8_t kind{}; // 0 top , 1 const , 2 over
  uint64_t value{};
  MJZ_CX_FN bool
  operator==(const const_prop_value_t &) const noexcept = default;
};
inline constexpr uint8_t const_prop_top_v = 0;
inline constexpr uint8_t const_prop_const_v = 1;
inline constexpr uint8_t const_prop_over_v = 2;

// the requires-clause 's stand-in for the driver 's value_of_source
// query lambda : a named functor ( cl rejects closure types in
// requires-expression parameter lists -- " the parameter list is
// invalid " -- and the named type checks the same call shape ) .
struct const_prop_value_of_source_query_t {
  MJZ_CX_FN const_prop_value_t operator()(uintlen_t) const noexcept {
    return const_prop_value_t{};
  }
};

template <version_t version_v = version_t{},
          class Rsu = std::span<const uintlen_t>,
          class Rpr = std::span<const uintlen_t>,
          class Rph = std::span<const uintlen_t>,
          usable_index_range_c<version_v> spbij_t>
MJZ_CX_FN void run_constant_propagation(
    const basic_forest_t<version_v, Rsu> &succs_of_block,
    const basic_forest_t<version_v, Rpr> &preds_of_block,
    const spbij_t &succ_edge_to_pred_bijective_map,
    const basic_forest_t<version_v, Rph> &phis_of_block, auto &&events_of_block,
    uintlen_t source_count, auto &&entry_blocks, auto &&source_of_event,
    auto &&read_source_of_event, auto &&phi_operand_source_of,
    auto &&interpret_event, auto &&interpret_branch, auto &&on_source_value,
    auto &&on_block_state, auto &&on_edge_state) noexcept
  requires requires(uintlen_t block_index, uintlen_t event_index,
                    uintlen_t source_index, uintlen_t phi_index,
                    bi_edge_id_t<version_v> edge, const_prop_value_t read_value,
                    const_prop_value_of_source_query_t value_of_source) {
    {
      source_of_event(+block_index, +event_index)
    } noexcept -> std::same_as<uintlen_t>;
    {
      read_source_of_event(+block_index, +event_index)
    } noexcept -> std::same_as<uintlen_t>;
    {
      phi_operand_source_of(+phi_index, edge)
    } noexcept -> std::same_as<uintlen_t>;
    {
      interpret_event(+block_index, +event_index, +source_index, read_value)
    } noexcept -> std::same_as<const_prop_value_t>;
    {
      interpret_branch(+block_index, value_of_source)
    } noexcept -> std::same_as<uintlen_t>;
    { on_source_value(+source_index, read_value) } noexcept;
    { on_block_state(+block_index, true) } noexcept;
    { on_edge_state(edge, true) } noexcept;
  }
{
  const uintlen_t node_count = succs_of_block.node_count();
  const uintlen_t phi_count = phis_of_block.edge_count();
  const uintlen_t total_source_count = source_count + phi_count;
  const uintlen_t succ_edge_count = succs_of_block.edge_count();
  std::vector<const_prop_value_t> value(total_source_count,
                                        const_prop_value_t{});
  std::vector<uintlen_t> block_exec(node_count, 0);
  std::vector<uintlen_t> edge_exec(succ_edge_count, 0);
  std::vector<uintlen_t> block_mask(node_count, uintlen_t(-1));
  std::vector<uintlen_t> pred_edge_to_succ =
      range_bijective_inv<version_v>(succ_edge_to_pred_bijective_map);
  auto phi_rows = phis_of_block.index_range();
  auto meet = [](const const_prop_value_t &a,
                 const const_prop_value_t &b) noexcept {
    if (a.kind == const_prop_top_v)
      return b;
    if (b.kind == const_prop_top_v)
      return a;
    if (a.kind == const_prop_const_v && b.kind == const_prop_const_v &&
        a.value == b.value)
      return a;
    return const_prop_value_t{const_prop_over_v, 0};
  };
  for (uintlen_t entry : entry_blocks) {
    asserts(asserts.assume_rn, entry < node_count);
    block_exec[entry] = 1;
  }
  auto value_of_source = [&](uintlen_t source) noexcept {
    asserts(asserts.assume_rn, source < total_source_count);
    return value[source];
  };

  // the events-of-identity engine ( the old round robin sweeps revisited
  // every executable block per round — quadratic on value chains ) : a
  // source 's value moving re runs exactly its reader events , the phis
  // that carry it as an operand , and the branch of its defining block (
  // the documented model : the branch condition is one of its own block
  // 's sources ) . the lattice and the equations are unchanged , so the
  // least fixpoint — and the answer — is identical . the shared tables
  // come from ssa_events.hpp : the block-to-i-to-block mapping + the
  // events-of-identity rows keyed by the read source ; the event ' s own
  // slot table ( the const prop branch query path ) stays local .
  const auto events_of_block_mapping =
      make_block_to_events_to_block_mapping<version_v>(events_of_block);
  const auto re_runs_of_read = make_events_of_identity<version_v>(
      events_of_block_mapping, total_source_count,
      std::forward<decltype(read_source_of_event)>(read_source_of_event));
  // THE GRAPH-LEVEL FACE ( ssa_phi_info.hpp ) : the phi arrives as its
  // edge_id_t -- the adapter mints this engine 's BI arc ( the pred side
  // + the derived succ side ) exactly as before .
  const auto phi_users = make_phi_user_of_source<version_v>(
      preds_of_block, phis_of_block, total_source_count,
      [&](edge_id_t<version_v> phi, edge_id_t<version_v> pred_arc) noexcept {
        return phi_operand_source_of(
            +phi.index, bi_edge_id_t<version_v>{
                            pred_edge_to_succ[pred_arc.index], pred_arc.index,
                            pred_arc.to, pred_arc.from});
      });
  // THE CANONICAL FOREST READS ( precomputed once -- the source-of
  // walks are O ( N+E ) , never per query ) : block_of_ordinal IS the
  // events forest 's make_source_of_edges , block_of_phi IS the
  // caller 's own phis forest 's ( the struct no longer carries it ) .
  const auto block_of_ordinal_ = events_of_block_mapping.make_source_of_edges();
  const auto block_of_phi_ = phis_of_block.make_source_of_edges();
  const uintlen_t total_event_count = events_of_block_mapping.edge_count();
  std::vector<uintlen_t> source_of_ordinal(total_event_count, 0);
  {
    uintlen_t ordinal{};
    for (uintlen_t block = 0; block < node_count; block++) {
      const uintlen_t event_count =
          uintlen_t(std::ranges::size(events_of_block[block]));
      for (uintlen_t event_index = 0; event_index < event_count; event_index++)
        source_of_ordinal[ordinal++] =
            uintlen_t(source_of_event(+block, +event_index));
    }
  }
  std::vector<uintlen_t> block_of_source(total_source_count, uintlen_t(-1));
  for (uintlen_t ordinal = 0; ordinal < total_event_count; ordinal++)
    if (source_of_ordinal[ordinal] != uintlen_t(-1))
      block_of_source[source_of_ordinal[ordinal]] = block_of_ordinal_[ordinal];
  for (uintlen_t phi = 0; phi < phi_count; phi++)
    block_of_source[source_count + phi] = block_of_phi_[phi];

  // the three queues : blocks to run ( events + branch ) , sources whose
  // value moved , phis to re meet — the dedup worklist kernel owns each
  // ( ssa_events.hpp ) , the engine guards stay at the call sites .
  dedup_worklist_t<version_v> block_work{node_count};
  dedup_worklist_t<version_v> value_work{total_source_count};
  dedup_worklist_t<version_v> phi_work{phi_count};
  auto push_block = [&](uintlen_t block) noexcept {
    if (block_exec[block])
      block_work.push(block);
  };

  auto run_event = [&](uintlen_t ordinal) noexcept {
    const uintlen_t block = block_of_ordinal_[ordinal];
    if (!block_exec[block])
      return;
    const uintlen_t event_index =
        ordinal - events_of_block_mapping.begin_of_node(block);
    const uintlen_t read_source = read_source_of_event(+block, +event_index);
    const const_prop_value_t read_value = (read_source == uintlen_t(-1))
                                              ? const_prop_value_t{}
                                              : value[read_source];
    const const_prop_value_t new_value =
        interpret_event(+block, +event_index, +read_source, read_value);
    const uintlen_t target = source_of_ordinal[ordinal];
    if (target != uintlen_t(-1) && !(new_value == value[target])) {
      value[target] = new_value;
      value_work.push(target);
    }
  };
  auto run_phi = [&](uintlen_t phi) noexcept {
    const uintlen_t block = block_of_phi_[phi];
    const_prop_value_t new_value{};
    bool any_edge = false;
    for (uintlen_t pred_edge : preds_of_block.index_range()[block]) {
      const uintlen_t succ_edge = pred_edge_to_succ[pred_edge];
      if (!edge_exec[succ_edge])
        continue;
      // the BI arc ( the rename family 's discipline ) : the succ id ,
      // the pred id , the from ( the pred block ) , the to ( the phi 's
      // own block ) -- adapters key on either side , no bijection lookup .
      const bi_edge_id_t<version_v> edge{
          succ_edge, pred_edge, preds_of_block.edges[pred_edge], block};
      const uintlen_t operand = phi_operand_source_of(+phi, edge);
      if (operand == uintlen_t(-1))
        continue;
      new_value = any_edge ? meet(new_value, value[operand]) : value[operand];
      any_edge = true;
    }
    if (any_edge && !(new_value == value[source_count + phi])) {
      value[source_count + phi] = new_value;
      value_work.push(source_count + phi);
    }
  };
  auto run_branch = [&](uintlen_t block) noexcept {
    const uintlen_t mask = out_degree_mask_truncated_(
        succs_of_block, block,
        uintlen_t(interpret_branch(+block, value_of_source)));
    block_mask[block] = mask;
    // out edge executability from the mask ( the pass is idempotent :
    // edge_exec only flips 0 -> 1 , so re running it after every branch
    // re evaluation costs nothing extra and catches the first mask even
    // when it happens to equal the - 1 sentinel ) .
    uintlen_t out_index = 0;
    for (auto succ_eid : succs_of_block.edge_range()[block]) {
      const uintlen_t executable = ((mask >> out_index) & 1) ? 1u : 0u;
      if (executable && !edge_exec[succ_eid.index]) {
        edge_exec[succ_eid.index] = 1;
        const uintlen_t to = succ_eid.to;
        if (!block_exec[to]) {
          block_exec[to] = 1;
          push_block(to);
        }
        // a newly executable pred edge joins the target 's phi meets .
        for (uintlen_t phi : phi_rows[to])
          phi_work.push(phi);
      }
      out_index++;
    }
  };
  auto run_block = [&](uintlen_t block) noexcept {
    // the mapping 's row CONTENTS r the block ids ( not the ordinals the
    // old identity forest carried ) -- the ordinals of a block 's events
    // r the row 's POSITIONS , the get_node_index_range walk .
    for (uintlen_t ordinal :
         events_of_block_mapping.get_node_index_range(block))
      run_event(ordinal);
    run_branch(block);
  };

  // the seeds : the entries . the drain : blocks first , then moved
  // values , then phis — any fair order reaches the same fixpoint .
  for (uintlen_t entry : entry_blocks)
    push_block(entry);
  while (block_work.has_next() || value_work.has_next() ||
         phi_work.has_next()) {
    if (block_work.has_next()) {
      run_block(block_work.pop_next());
    } else if (value_work.has_next()) {
      const uintlen_t source = value_work.pop_next();
      for (uintlen_t ordinal : re_runs_of_read.get_toes_of(source))
        run_event(ordinal);
      for (uintlen_t phi : phi_users.get_toes_of(source))
        phi_work.push(phi);
      if (block_of_source[source] != uintlen_t(-1))
        run_branch(block_of_source[source]);
    } else {
      run_phi(phi_work.pop_next());
    }
  }
  for (uintlen_t block = 0; block < node_count; block++)
    on_block_state(+block, !!block_exec[block]);
  // the BI arc rides the succ rows ' own walk ( destroy_ssa 's discipline )
  // -- the row order IS the ascending global succ edge id order .
  for (auto succ_row : succs_of_block.edge_range())
    for (edge_id_t<version_v> succ_edge : succ_row)
      on_edge_state(
          succ_edge.with_pred(succ_edge_to_pred_bijective_map[succ_edge.index]),
          !!edge_exec[succ_edge.index]);
  for (uintlen_t source = 0; source < total_source_count; ++source)
    on_source_value(+source, value[source]);
}

template <version_t version_v = version_t{},
          class Rsu = std::span<const uintlen_t>,
          class Rpr = std::span<const uintlen_t>,
          class Rph = std::span<const uintlen_t>>
MJZ_CX_FN uintlen_t eliminate_dead_code(
    const basic_forest_t<version_v, Rsu> &succs_of_block,
    const basic_forest_t<version_v, Rpr> &preds_of_block,
    const basic_forest_t<version_v, Rph> &phis_of_block, auto &&events_of_block,
    uintlen_t source_count, auto &&is_observable_event,
    auto &&read_source_of_event, auto &&write_source_of_event,
    auto &&phi_operand_source_of, auto &&on_dead_event, auto &&on_dead_phi,
    auto &&on_live_event) noexcept
  requires requires(uintlen_t block_index, uintlen_t event_index,
                    uintlen_t phi_index, uintlen_t pred_edge,
                    uintlen_t var_index) {
    {
      is_observable_event(+block_index, +event_index)
    } noexcept -> std::same_as<bool>;
    {
      read_source_of_event(+block_index, +event_index)
    } noexcept -> std::same_as<uintlen_t>;
    {
      write_source_of_event(+block_index, +event_index)
    } noexcept -> std::same_as<uintlen_t>;
    {
      phi_operand_source_of(+phi_index, +pred_edge)
    } noexcept -> std::same_as<uintlen_t>;
    { on_dead_event(+block_index, +event_index) } noexcept;
    { on_dead_phi(+block_index, +phi_index, +var_index) } noexcept;
    { on_live_event(+block_index, +event_index) } noexcept;
  }
{
  const uintlen_t node_count = succs_of_block.node_count();
  const uintlen_t phi_count = phis_of_block.edge_count();
  const uintlen_t total_source_count = source_count + phi_count;
  auto phi_rows = phis_of_block.index_range();
  // THE EVENTS FOREST ( the canonical CSR -- the old hand-rolled
  // event_begin +1 table ) : nodes_index = the begins ( no sentinel ) ,
  // edges = the identity ordinals ; the block lookup rides its
  // make_source_of_edges ( O ( 1 ) -- the old upper_bound walk dies ) .
  traversal_result_t<version_v> events_of{};
  events_of.nodes_index.assign(node_count, 0);
  uintlen_t total_event_count = 0;
  for (uintlen_t block = 0; block < node_count; ++block) {
    events_of.nodes_index[block] = total_event_count;
    total_event_count += uintlen_t(std::ranges::size(events_of_block[block]));
  }
  events_of.edges.resize(total_event_count);
  for (uintlen_t ordinal = 0; ordinal < total_event_count; ++ordinal)
    events_of.edges[ordinal] = ordinal;
  const auto ordinal_block_ = events_of.make_source_of_edges();
  // reader id space : [0 , total_event_count) events ,
  // [total_event_count , +phi_count) phis .
  // definer of each source , one packed word : none_v ( -1 ) ,
  // an event ordinal as ( ordinal << 1 ) | 1 , a phi id as ( id << 1 )
  // ( the old kind + id row pair is one row now ) .
  std::vector<uintlen_t> definer(total_source_count, uintlen_t(-1));
  for (uintlen_t block = 0; block < node_count; ++block) {
    const uintlen_t event_count =
        uintlen_t(std::ranges::size(events_of_block[block]));
    for (uintlen_t event_index = 0; event_index < event_count; ++event_index) {
      const uintlen_t written = write_source_of_event(+block, +event_index);
      if (written == uintlen_t(-1))
        continue;
      definer[written] =
          ((events_of.begin_of_node(block) + event_index) << 1) | 1;
    }
  }
  for (uintlen_t phi = 0; phi < phi_count; ++phi) {
    definer[source_count + phi] = phi << 1;
  }
  // mark sources live / events live / phis live , the dedup worklist
  // over sources ( the pending flag dedups the ring , live_source is
  // the ever marked face -- a once only mark sweep keeps its own guard
  // , the s65 lesson ) .
  std::vector<uintlen_t> live_source(total_source_count, 0);
  std::vector<uintlen_t> live_event(total_event_count, 0);
  std::vector<uintlen_t> live_phi(phi_count, 0);
  // the block of each phi : the phis forest 's source-of ( the old
  // hand-rolled table dies with the CSR canonicalization )
  const auto phi_block_ = phis_of_block.make_source_of_edges();
  dedup_worklist_t<version_v> work_list{total_source_count};
  auto mark_source = [&](uintlen_t source) noexcept {
    asserts(asserts.assume_rn, source < total_source_count);
    if (live_source[source])
      return;
    live_source[source] = 1;
    work_list.push(source);
  };
  auto mark_event = [&](uintlen_t event_ordinal) noexcept {
    if (live_event[event_ordinal])
      return;
    live_event[event_ordinal] = 1;
    // find the block/event back -- the source-of array ( O ( 1 ) )
    const uintlen_t block = ordinal_block_[event_ordinal];
    uintlen_t event_index = event_ordinal - events_of.begin_of_node(block);
    const uintlen_t read_source = read_source_of_event(+block, +event_index);
    if (read_source != uintlen_t(-1))
      mark_source(read_source);
  };
  auto mark_phi = [&](uintlen_t phi) noexcept {
    live_phi[phi] = 1;
    // all operand sources of the phi become live ( its block's pred edges ,
    // by GLOBAL pred edge id )
    const uintlen_t block = phi_block_[phi];
    asserts(asserts.assume_rn, block != uintlen_t(-1));
    for (uintlen_t pred_edge : preds_of_block.index_range()[block]) {
      const uintlen_t operand = phi_operand_source_of(+phi, +pred_edge);
      if (operand == uintlen_t(-1))
        continue;
      mark_source(operand);
    }
  };
  // seeds : observable events
  for (uintlen_t block = 0; block < node_count; ++block) {
    const uintlen_t event_count =
        uintlen_t(std::ranges::size(events_of_block[block]));
    for (uintlen_t event_index = 0; event_index < event_count; ++event_index) {
      if (!is_observable_event(+block, +event_index))
        continue;
      const uintlen_t ordinal = events_of.begin_of_node(block) + event_index;
      live_event[ordinal] = 1;
      const uintlen_t read_source = read_source_of_event(+block, +event_index);
      if (read_source != uintlen_t(-1))
        mark_source(read_source);
    }
  }
  // propagate
  while (work_list.has_next()) {
    const uintlen_t source = work_list.pop_next();
    const uintlen_t def = definer[source];
    if (def == uintlen_t(-1))
      continue; // read but never defined ( an argument / undef var )
    if (def & 1) {
      mark_event(def >> 1);
    } else {
      mark_phi(def >> 1);
    }
  }
  // report
  uintlen_t dead_count = 0;
  for (uintlen_t block = 0; block < node_count; ++block) {
    const uintlen_t event_count =
        uintlen_t(std::ranges::size(events_of_block[block]));
    for (uintlen_t event_index = 0; event_index < event_count; ++event_index) {
      const uintlen_t ordinal = events_of.begin_of_node(block) + event_index;
      if (live_event[ordinal]) {
        on_live_event(+block, +event_index);
      } else {
        dead_count++;
        on_dead_event(+block, +event_index);
      }
    }
  }
  for (uintlen_t block = 0; block < node_count; ++block) {
    for (uintlen_t phi : phi_rows[block]) {
      if (!live_phi[phi]) {
        dead_count++;
        on_dead_phi(+block, +phi, +phis_of_block.edges[phi]);
      }
    }
  }
  return dead_count;
}

/* ============ dead phi cleanup ( trivial phis ) ============
 * a phi is trivial ( Briggs ) when every operand is the phi itself ,
 * undefined ( uintlen_t(-1) ) , or one single other source x ; then every
 * use of the phi can be replaced by x . when all operands are self or
 * undefined the replacement is uintlen_t(-1) ( the phi is undefined
 * wherever it matters ) .
 * replacements resolve to a fixpoint ( phi -> phi chains collapse ;
 * chains that cycle resolve to undefined ) and are reported :
 *   on_trivial_phi(block , phi , var , replacement_source_or_minus_1)
 * phis that are not trivial are not reported — they stay . this pass only
 * reports ; applying the replacement ( remapping reads , dropping phis ,
 * updating debug info ) is the caller's job .
 */
template <version_t version_v = version_t{},
          class Rpr = std::span<const uintlen_t>,
          class Rph = std::span<const uintlen_t>>
MJZ_CX_FN uintlen_t eliminate_trivial_phis(
    const basic_forest_t<version_v, Rpr> &preds_of_block,
    const basic_forest_t<version_v, Rph> &phis_of_block, uintlen_t source_count,
    auto &&phi_operand_source_of, auto &&on_trivial_phi) noexcept
  requires requires(uintlen_t phi_index, uintlen_t pred_edge,
                    uintlen_t block_index, uintlen_t var_index,
                    uintlen_t replacement_source) {
    {
      phi_operand_source_of(+phi_index, +pred_edge)
    } noexcept -> std::same_as<uintlen_t>;
    {
      on_trivial_phi(+block_index, +phi_index, +var_index, +replacement_source)
    } noexcept;
  }
{
  const uintlen_t node_count = preds_of_block.node_count();
  const uintlen_t phi_count = phis_of_block.edge_count();
  auto phi_rows = phis_of_block.index_range();
  auto pred_rows = preds_of_block.index_range();
  std::vector<uintlen_t> replacement(phi_count, uintlen_t(-2)); // -2 : none
  uintlen_t trivial_count{};
  // the per phi pick is the lib 's own calculate_trivial_phi_picked
  // ( ssa.hpp ) over the phi 's operand row , with the phi itself as
  // dst . its uintlen_t(-1) is ambiguous : either the operands disagree
  // or every operand is self/undefined - only the latter stays trivial
  // ( the replacement is undefined , e.g. an empty operand row ) .
  for (uintlen_t block : preds_of_block.node_index_range()) {
    for (uintlen_t phi : phi_rows[block]) {
      const uintlen_t self_source = source_count + phi;
      const uintlen_t picked = calculate_trivial_phi_picked<version_v>(
          pred_rows[block] |
              std::views::transform([&](uintlen_t pred_edge) noexcept {
                return phi_operand_source_of(+phi, +pred_edge);
              }),
          self_source);
      if (picked == uintlen_t(-1)) {
        bool all_self_or_undef = true;
        for (uintlen_t pred_edge : pred_rows[block]) {
          const uintlen_t operand = phi_operand_source_of(+phi, +pred_edge);
          if (operand != uintlen_t(-1) && operand != self_source) {
            all_self_or_undef = false;
            break;
          }
        }
        if (!all_self_or_undef)
          continue;
      }
      replacement[phi] = picked;
      trivial_count++;
    }
  }
  // resolve chains with memoized walks ( the old per phi chain walk was
  // quadratic in the chain length ) : every trivial phi resolves exactly
  // once , following an already resolved phi adopts its final answer ,
  // and a chain that cycles ( or ends at a non trivial phi — the old
  // walk ' s post check turned both into undefined ) resolves to
  // uintlen_t ( -1 ) . the resolution is compositional , so the answers
  // match the old walks one for one .
  {
    std::vector<uintlen_t> resolve_state(phi_count,
                                         0); // 0 new 1 walking 2 done
    std::vector<uintlen_t> stack{};
    for (uintlen_t phi = 0; phi < phi_count; ++phi) {
      if (replacement[phi] == uintlen_t(-2) || resolve_state[phi] != 0)
        continue;
      stack.clear();
      stack.push_back(phi);
      resolve_state[phi] = 1;
      uintlen_t walker = phi;
      uintlen_t final = uintlen_t(-1);
      for (;;) {
        const uintlen_t r = replacement[walker];
        if (r == uintlen_t(-1) || r < source_count) {
          final = r; // undefined , or an event source : done
          break;
        }
        const uintlen_t next_phi = r - source_count;
        if (replacement[next_phi] == uintlen_t(-2) ||
            resolve_state[next_phi] == 1) {
          final = uintlen_t(-1); // a non trivial phi end , or a cycle
          break;
        }
        if (resolve_state[next_phi] == 2) {
          final = replacement[next_phi]; // the memoized answer
          break;
        }
        resolve_state[next_phi] = 1;
        stack.push_back(next_phi);
        walker = next_phi;
      }
      for (uintlen_t node : stack) {
        resolve_state[node] = 2;
        replacement[node] = final;
      }
    }
  }
  for (uintlen_t block = 0; block < node_count; ++block) {
    for (uintlen_t phi : phi_rows[block]) {
      if (replacement[phi] == uintlen_t(-2))
        continue;
      on_trivial_phi(+block, +phi, +phis_of_block.edges[phi],
                     +replacement[phi]);
    }
  }
  return trivial_count;
}

/* ============ unreachable block elimination ============
 * drops every block not reachable from any of the entries ( multiple
 * entries handled consistently , the same reachability as
 * calculate_dominators_from_entries / for_each_unreachable_block ) .
 * the node count shrinks - the case the fixed size transforms can not do .
 * edge_mapping ( the full edge_id_t pair -- the old edge and the new
 * edge ) fires for every edge in old edge order .
 * returns { the new succs forest , new_to_old } exactly like
 * transform_remap / compress_nodes ( csr.hpp ) - invert new_to_old (
 * range_bijective_inv ) for old_block -> new_block .
 */
template <version_t version_v = version_t{},
          class Rsu = std::span<const uintlen_t>,
          usable_index_range_c<version_v> Rt = std::span<const uintlen_t>>
MJZ_CX_FN pair_t<traversal_result_t<version_v>, std::vector<uintlen_t>>
    eliminate_unreachable_blocks(
        const basic_forest_t<version_v, Rsu> &succs_of_block, Rt &&entries,
        auto &&edge_mapping) noexcept
  requires requires(edge_id_t<version_v> old_edge,
                    edge_id_t<version_v> new_edge) {
    { (void)edge_mapping(+old_edge, +new_edge) } noexcept;
  }
{
  const uintlen_t node_count = succs_of_block.node_count();
  std::vector<uintlen_t> keep(node_count, 1);
  for_each_unreachable_block<version_v>(
      succs_of_block, std::forward<Rt>(entries),
      [&](uintlen_t block) noexcept { keep[block] = 0; });
  return succs_of_block.compress_nodes(
      [&](uintlen_t block) noexcept { return !!keep[block]; },
      std::forward<decltype(edge_mapping)>(edge_mapping));
}

/* ============ dead block elimination ============
 * iteratively drops blocks with no predecessors that are not entries and
 * that the caller does not force keep ( keep_block_callback - blocks with
 * observable content ) . removing a block can orphan more blocks , so the
 * dead set is computed to a fixpoint over keep flags on the original
 * forest ( a pred only counts when it is itself kept ) , then dropped in
 * one transform . edge_mapping and the return value as in
 * eliminate_unreachable_blocks .
 */
template <version_t version_v = version_t{},
          class Rsu = std::span<const uintlen_t>,
          usable_index_range_c<version_v> Rt = std::span<const uintlen_t>>
MJZ_CX_FN pair_t<traversal_result_t<version_v>, std::vector<uintlen_t>>
    eliminate_dead_blocks(const basic_forest_t<version_v, Rsu> &succs_of_block,
                          Rt &&entries, auto &&keep_block_callback,
                          auto &&edge_mapping) noexcept
  requires requires(uintlen_t block_index, edge_id_t<version_v> old_edge,
                    edge_id_t<version_v> new_edge) {
    { keep_block_callback(+block_index) } noexcept -> std::same_as<bool>;
    { (void)edge_mapping(+old_edge, +new_edge) } noexcept;
  }
{
  const uintlen_t node_count = succs_of_block.node_count();
  std::vector<uintlen_t> keep(node_count, 1);
  std::vector<uintlen_t> is_entry(node_count, 0);
  for (uintlen_t entry : entries) {
    asserts(asserts.assume_rn, entry < node_count);
    is_entry[entry] = 1;
  }
  // the worklist discipline ( the old full sweeps rescanned every block
  // per round — quadratic on removal cascades ) : the pending count is
  // the number of pred edges from kept blocks ( a merge of the count and
  // the old has_kept_pred scan ) ; a block whose count hits zero that is
  // neither an entry nor observable dies and drops its out edges from
  // its successors ' counts . the keep set is the same ( the removal
  // cascade is confluent ) .
  const auto preds = succs_of_block.make_inv(node_count);
  std::vector<uintlen_t> pending(node_count, 0);
  for (uintlen_t block = 0; block < node_count; block++)
    pending[block] = uintlen_t(std::ranges::size(preds.range()[block]));
  dedup_worklist_t<version_v> work{node_count};
  auto push = [&](uintlen_t block) noexcept {
    if (keep[block])
      work.push(block);
  };
  for (uintlen_t block = 0; block < node_count; block++)
    if (!pending[block])
      push(block);
  while (work.has_next()) {
    const uintlen_t block = work.pop_next();
    if (!keep[block] || is_entry[block] || pending[block])
      continue;
    if (keep_block_callback(+block))
      continue;
    keep[block] = 0;
    for (uintlen_t target : succs_of_block.range()[block]) {
      asserts(asserts.assume_rn, pending[target]);
      if (--pending[target] == 0)
        push(target);
    }
  }
  return succs_of_block.compress_nodes(
      [&](uintlen_t block) noexcept { return !!keep[block]; },
      std::forward<decltype(edge_mapping)>(edge_mapping));
}

/* ============ straight line block merging ============
 * merges a block child into its single predecessor parent when parent has
 * exactly one successor ( child ) , child has exactly one predecessor (
 * parent ) , child is not an entry , and merge_allowed_callback(child ,
 * parent) accepts . iterated to a fixpoint ( chains collapse into their
 * root ) .
 * reports :
 *   on_merge(child_block , root_parent_block) — the child's events move to
 *       the end of the root parent .
 *   block_map(old_block , new_block) — surviving blocks get their new ids ;
 *       merged away children get the NEW id of their root parent .
 * NOTE : there is no edge_map : parent rows become their children 's rows
 * so old edge ids are not preserved . track content through
 * on_merge/block_map .
 * returns the new succs forest ( kept blocks in source order , rows from
 * the merged adjacency ) .
 */
template <version_t version_v = version_t{},
          class Rsu = std::span<const uintlen_t>,
          usable_index_range_c<version_v> Rt = std::span<const uintlen_t>>
MJZ_CX_FN traversal_result_t<version_v> merge_straight_line_blocks(
    const basic_forest_t<version_v, Rsu> &succs_of_block, Rt &&entries,
    auto &&merge_allowed_callback, auto &&on_merge,
    auto &&block_map_callback) noexcept
  requires requires(uintlen_t block_index, uintlen_t parent_block_index,
                    uintlen_t new_block_index) {
    {
      merge_allowed_callback(+block_index, +parent_block_index)
    } noexcept -> std::same_as<bool>;
    { on_merge(+block_index, +parent_block_index) } noexcept;
    { block_map_callback(+block_index, +new_block_index) } noexcept;
  }
{
  const uintlen_t node_count = succs_of_block.node_count();
  std::vector<uintlen_t> is_entry(node_count, 0);
  for (uintlen_t entry : entries) {
    asserts(asserts.assume_rn, entry < node_count);
    is_entry[entry] = 1;
  }
  // the worklist discipline ( the old full sweeps rebuilt the whole pred
  // adjacency and rescanned every child per round — quadratic on chains ) :
  // a merge never changes any live in degree ( the parent inherits the
  // child ' s out edges one for one ) , so the candidate set ( in degree
  // exactly 1 , not an entry ) is static . the live rows are spans into an
  // immutable copy of the succs edges , the dying children alias to their
  // merge roots ( the alias walk compresses ) , and a merge re queues the
  // candidates among the dying child ' s successors — exactly the blocks
  // whose qualification could newly flip . the merge decisions , the
  // reporting order and the returned forest match the sweeps one for one
  // ( the parent passed to merge_allowed is the LIVE root in both ) .
  const auto succ_index_rows = succs_of_block.basic_index_range();
  const auto succ_rows = succs_of_block.range();
  std::vector<uintlen_t> edges_copy(std::ranges::begin(succs_of_block.edges),
                                    std::ranges::end(succs_of_block.edges));
  struct row_span_t {
    uintlen_t begin{};
    uintlen_t len{};
  };
  std::vector<row_span_t> live_row(node_count);
  for (uintlen_t block = 0; block < node_count; block++)
    live_row[block] = {uintlen_t(succ_index_rows[block].i),
                       uintlen_t(std::ranges::size(succ_rows[block]))};

  const auto preds = succs_of_block.make_inv(node_count);
  std::vector<uintlen_t> is_candidate(node_count, 0);
  for (uintlen_t block = 0; block < node_count; block++)
    is_candidate[block] = uintlen_t(
        std::ranges::size(preds.range()[block]) == 1 && !is_entry[block]);

  // the alias walk is the lib 's own DSU ( dsu.hpp , rankless : the
  // live root stays the root -- the parent direction is the merge
  // direction ) : find_and_cache_root IS the path compressing walk
  // the old hand rolled lambda spelled , a dead block points at its
  // live root ( get_parent ( b ) == b is the live test ) .
  disjoint_set_union_t<version_v, std::vector<uintlen_t>> dsu{};
  dsu.parent_then_rank.resize(node_count);
  dsu.init(node_count);

  dedup_worklist_t<version_v> work{node_count};
  auto push = [&](uintlen_t block) noexcept {
    if (is_candidate[block] && dsu.get_parent(block) == block)
      work.push(block);
  };
  for (uintlen_t block = 0; block < node_count; block++)
    if (is_candidate[block])
      push(block);

  while (work.has_next()) {
    const uintlen_t child = work.pop_next();
    if (dsu.get_parent(child) != child)
      continue; // already merged away
    // the unique pred edge 's source , resolved to its live root .
    const uintlen_t pred_from = preds.edges[preds.nodes_index[child]];
    const uintlen_t parent = dsu.find_and_cache_root(pred_from);
    if (parent == child)
      continue; // a self loop
    const row_span_t parent_row = live_row[parent];
    if (parent_row.len != 1 || edges_copy[parent_row.begin] != child)
      continue;
    if (!merge_allowed_callback(+child, +parent))
      continue;
    // the merge : the parent 's row becomes the child 's row ( the parent
    // had exactly the one edge to the child ) . the child hangs under
    // the live root ( the rankless unite keeps the parent the root ) .
    const row_span_t child_row = live_row[child];
    (void)dsu.rankless_find_and_unite_root(parent, child);
    live_row[parent] = child_row;
    live_row[child] = row_span_t{};
    // the successors of the dying child re qualify exactly when the
    // parent 's new row makes them the single live successor : their pred
    // entries alias through the dead child to the parent .
    for (uintlen_t i = 0; i < child_row.len; i++)
      push(edges_copy[child_row.begin + i]);
  }

  // build the merged forest from the kept rows and fire the maps .
  std::vector<uintlen_t> keep(node_count, 0);
  for (uintlen_t block = 0; block < node_count; block++)
    keep[block] = (dsu.get_parent(block) == block) ? 1u : 0u;
  // the kept rows packed straight into the CSR ( the jagged kept_rows +
  // make_basic_forest 's copy pass are gone ) : the count pass sizes the
  // two flat arenas exactly ( the filter_edges idiom ) , the fill pass
  // walks the same kept blocks in the same source order -- the rows land
  // identical to what the staging built .
  traversal_result_t<version_v> merged_forest{};
  {
    uintlen_t kept_count = 0, edge_total = 0;
    for (uintlen_t block = 0; block < node_count; block++)
      if (keep[block]) {
        ++kept_count;
        edge_total += live_row[block].len;
      }
    merged_forest.nodes_index.reserve(kept_count);
    merged_forest.edges.reserve(edge_total);
    for (uintlen_t block = 0; block < node_count; block++) {
      if (!keep[block])
        continue;
      merged_forest.nodes_index.push_back(
          uintlen_t(merged_forest.edges.size()));
      for (uintlen_t i = 0; i < live_row[block].len; i++) {
        const uintlen_t target = edges_copy[live_row[block].begin + i];
        asserts(asserts.assume_rn, keep[target]);
        merged_forest.edges.push_back(target);
      }
    }
  }
  // old -> new ids : kept blocks in source order
  std::vector<uintlen_t> new_of_old(node_count, uintlen_t(-1));
  {
    uintlen_t new_id = 0;
    for (uintlen_t block = 0; block < node_count; block++)
      if (keep[block])
        new_of_old[block] = new_id++;
  }
  // merges are reported with their FINAL roots ( original block ids ;
  // translate through block_map for the new ids ) .
  for (uintlen_t block = 0; block < node_count; block++)
    if (!keep[block])
      on_merge(+block, +dsu.find_and_cache_root(block));
  for (uintlen_t block = 0; block < node_count; block++) {
    if (keep[block])
      block_map_callback(+block, +new_of_old[block]);
    else
      block_map_callback(+block, +new_of_old[dsu.find_and_cache_root(block)]);
  }
  return merged_forest;
}

} // namespace mjz::graph_ns::opt_ns
#endif // MJZ_SRC_OPT_ssa_opt_FILE_