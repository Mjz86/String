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

#ifndef MJZ_SRC_GRAPH_ssa_opt_FILE_
#define MJZ_SRC_GRAPH_ssa_opt_FILE_
#include "search.hpp"
#include "ssa.hpp"

MJZ_EXPORT
//
namespace mjz::graph_ns {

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
 *   read_source_of_event(block , event) -> source or uintlen_t(-1)
 *       the reaching def the event's read sees ( rename_ssa's
 *       set_read_source output ) .
 *   phi_operand_source_of(phi , pred_edge) -> source or uintlen_t(-1)
 *       ( rename_ssa's set_phi_slot output : reach ) .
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
 *   on_edge_state(succ_edge , executable) — false edges are statically dead
 */
// helper : the caller reports the branch mask over its out edges in row
// order ; bits past the out degree are ignored .
template <version_t version_v, class T>
MJZ_CX_FN uintlen_t
out_degree_mask_truncated_(const basic_forest_t<version_v, T> &succs_of_block,
                           uintlen_t block, uintlen_t mask) noexcept {
  const uintlen_t node_count = succs_of_block.node_count();
  const uintlen_t succ_begin = succs_of_block.nodes_index[block];
  const uintlen_t succ_end = (block + 1 < node_count)
                                 ? succs_of_block.nodes_index[block + 1]
                                 : succs_of_block.edge_count();
  const uintlen_t out_count = succ_end - succ_begin;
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

template <version_t version_v, class Rsu = std::span<const uintlen_t>,
          class Rpr = std::span<const uintlen_t>,
          class Rph = std::span<const uintlen_t>,
          usable_index_range_c<version_v> spbij_t>
MJZ_CX_FN void
run_constant_propagation(const basic_forest_t<version_v, Rsu> &succs_of_block,
                         const basic_forest_t<version_v, Rpr> &preds_of_block,
                         const spbij_t &succ_edge_to_pred_bijective_map,
                         const basic_forest_t<version_v, Rph> &phis_of_block,
                         const auto &events_of_block, uintlen_t source_count,
                         const auto &entry_blocks, auto &&read_source_of_event,
                         auto &&phi_operand_source_of, auto &&interpret_event,
                         auto &&interpret_branch, auto &&on_source_value,
                         auto &&on_block_state,
                         auto &&on_edge_state) noexcept requires
    requires(uintlen_t block_index, uintlen_t event_index,
             uintlen_t source_index, uintlen_t phi_index, uintlen_t pred_edge,
             uintlen_t succ_edge, const_prop_value_t read_value,
             decltype([](uintlen_t) noexcept { return const_prop_value_t{}; })
                 value_of_source) {
  { read_source_of_event(+block_index, +event_index) }
  noexcept->std::same_as<uintlen_t>;
  { phi_operand_source_of(+phi_index, +pred_edge) }
  noexcept->std::same_as<uintlen_t>;
  { interpret_event(+block_index, +event_index, +source_index, read_value) }
  noexcept->std::same_as<const_prop_value_t>;
  { interpret_branch(+block_index, value_of_source) }
  noexcept->std::same_as<uintlen_t>;
  { on_source_value(+source_index, read_value) }
  noexcept;
  { on_block_state(+block_index, true) }
  noexcept;
  { on_edge_state(+succ_edge, true) }
  noexcept;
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
  auto succ_rows = succs_of_block.range();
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
  bool changed = true;
  while (changed) {
    changed = false;
    for (uintlen_t block = 0; block < node_count; ++block) {
      if (!block_exec[block])
        continue;
      // events in order
      uintlen_t event_index = 0;
      for (auto &&[event_source, var_index, reads, writes] :
           events_of_block[block]) {
        std::ignore = +var_index;
        std::ignore = +writes;
        const_prop_value_t new_value{};
        if (reads) {
          const uintlen_t read_source =
              read_source_of_event(+block, +event_index);
          const const_prop_value_t read_value = (read_source == uintlen_t(-1))
                                                    ? const_prop_value_t{}
                                                    : value[read_source];
          new_value =
              interpret_event(+block, +event_index, +read_source, read_value);
        } else {
          new_value = interpret_event(+block, +event_index, +uintlen_t(-1),
                                      const_prop_value_t{});
        }
        if (!(new_value == value[event_source])) {
          value[event_source] = new_value;
          changed = true;
        }
        event_index++;
      }
      // branch mask ( only narrows )
      {
        uintlen_t mask = interpret_branch(+block, value_of_source);
        if (out_degree_mask_truncated_(succs_of_block, block, mask) !=
            block_mask[block]) {
          block_mask[block] =
              out_degree_mask_truncated_(succs_of_block, block, mask);
          changed = true;
        }
      }
    }
    // out edge executability from the masks . only blocks that were
    // executable BEFORE this sweep are processed : blocks that became
    // executable inside the sweep have no mask yet ( the next round takes
    // their edges ) .
    const std::vector<uintlen_t> block_exec_sweep_entry = block_exec;
    for (uintlen_t block = 0; block < node_count; ++block) {
      if (!block_exec_sweep_entry[block])
        continue;
      const uintlen_t succ_begin = succs_of_block.nodes_index[block];
      const uintlen_t succ_end = (block + 1 < node_count)
                                     ? succs_of_block.nodes_index[block + 1]
                                     : uintlen_t(succ_edge_count);
      uintlen_t out_index = 0;
      for (uintlen_t succ_edge = succ_begin; succ_edge < succ_end;
           ++succ_edge) {
        const uintlen_t executable =
            ((block_mask[block] >> out_index) & 1) ? 1u : 0u;
        if (executable && !edge_exec[succ_edge]) {
          edge_exec[succ_edge] = 1;
          const uintlen_t to = succs_of_block.edges[succ_edge];
          if (!block_exec[to]) {
            block_exec[to] = 1;
            changed = true;
          }
        }
        out_index++;
      }
    }
    // phi values : meet over the operands from executable pred edges
    // ( pred rows iterate by GLOBAL pred edge id )
    for (uintlen_t block = 0; block < node_count; ++block) {
      const uintlen_t row_begin = preds_of_block.nodes_index[block];
      const uintlen_t row_end = (block + 1 < node_count)
                                    ? preds_of_block.nodes_index[block + 1]
                                    : uintlen_t(preds_of_block.edge_count());
      for (uintlen_t phi : phi_rows[block]) {
        const_prop_value_t new_value{};
        bool any_edge = false;
        for (uintlen_t pred_edge = row_begin; pred_edge < row_end;
             ++pred_edge) {
          const uintlen_t succ_edge = pred_edge_to_succ[pred_edge];
          if (!edge_exec[succ_edge])
            continue;
          const uintlen_t operand = phi_operand_source_of(+phi, +pred_edge);
          if (operand == uintlen_t(-1))
            continue;
          new_value =
              any_edge ? meet(new_value, value[operand]) : value[operand];
          any_edge = true;
        }
        if (any_edge && !(new_value == value[source_count + phi])) {
          value[source_count + phi] = new_value;
          changed = true;
        }
      }
    }
  }
  for (uintlen_t block = 0; block < node_count; ++block)
    on_block_state(+block, !!block_exec[block]);
  for (uintlen_t succ_edge = 0; succ_edge < succ_edge_count; ++succ_edge)
    on_edge_state(+succ_edge, !!edge_exec[succ_edge]);
  for (uintlen_t source = 0; source < total_source_count; ++source)
    on_source_value(+source, value[source]);
}

template <version_t version_v, class Rsu = std::span<const uintlen_t>,
          class Rpr = std::span<const uintlen_t>,
          class Rph = std::span<const uintlen_t>>
MJZ_CX_FN uintlen_t
eliminate_dead_code(const basic_forest_t<version_v, Rsu> &succs_of_block,
                    const basic_forest_t<version_v, Rpr> &preds_of_block,
                    const basic_forest_t<version_v, Rph> &phis_of_block,
                    const auto &events_of_block, uintlen_t source_count,
                    auto &&is_observable_event, auto &&read_source_of_event,
                    auto &&phi_operand_source_of, auto &&on_dead_event,
                    auto &&on_dead_phi, auto &&on_live_event) noexcept requires
    requires(uintlen_t block_index, uintlen_t event_index, uintlen_t phi_index,
             uintlen_t pred_edge, uintlen_t var_index) {
  { is_observable_event(+block_index, +event_index) }
  noexcept->std::same_as<bool>;
  { read_source_of_event(+block_index, +event_index) }
  noexcept->std::same_as<uintlen_t>;
  { phi_operand_source_of(+phi_index, +pred_edge) }
  noexcept->std::same_as<uintlen_t>;
  { on_dead_event(+block_index, +event_index) }
  noexcept;
  { on_dead_phi(+block_index, +phi_index, +var_index) }
  noexcept;
  { on_live_event(+block_index, +event_index) }
  noexcept;
}
{
  const uintlen_t node_count = succs_of_block.node_count();
  const uintlen_t phi_count = phis_of_block.edge_count();
  const uintlen_t total_source_count = source_count + phi_count;
  auto phi_rows = phis_of_block.index_range();
  // event table : global ordinals , per block rows
  std::vector<uintlen_t> event_begin(node_count + 1, 0);
  uintlen_t total_event_count = 0;
  for (uintlen_t block = 0; block < node_count; ++block) {
    event_begin[block] = total_event_count;
    total_event_count += uintlen_t(std::ranges::size(events_of_block[block]));
  }
  event_begin[node_count] = total_event_count;
  // reader id space : [0 , total_event_count) events ,
  // [total_event_count , +phi_count) phis .
  // definer of each source : event ordinal or phi id ( or -1 ) .
  std::vector<uintlen_t> definer_kind(total_source_count, 0);
  std::vector<uintlen_t> definer_id(total_source_count, uintlen_t(-1));
  for (uintlen_t block = 0; block < node_count; ++block) {
    uintlen_t event_index = 0;
    for (auto &&[event_source, var_index, reads, writes] :
         events_of_block[block]) {
      std::ignore = +var_index;
      std::ignore = +reads;
      if (writes) {
        definer_kind[event_source] = 1;
        definer_id[event_source] = event_begin[block] + event_index;
      }
      event_index++;
    }
  }
  for (uintlen_t phi = 0; phi < phi_count; ++phi) {
    definer_kind[source_count + phi] = 2;
    definer_id[source_count + phi] = phi;
  }
  // mark sources live / events live / phis live , worklist over sources .
  std::vector<uintlen_t> live_source(total_source_count, 0);
  std::vector<uintlen_t> live_event(total_event_count, 0);
  std::vector<uintlen_t> live_phi(phi_count, 0);
  // the block of each phi ( for operand marking )
  std::vector<uintlen_t> block_of_phi(phi_count, uintlen_t(-1));
  for (uintlen_t block = 0; block < node_count; ++block)
    for (uintlen_t phi : phi_rows[block])
      block_of_phi[phi] = block;
  std::vector<uintlen_t> work_list{};
  work_list.reserve(total_source_count);
  auto mark_source = [&](uintlen_t source) noexcept {
    asserts(asserts.assume_rn, source < total_source_count);
    if (live_source[source])
      return;
    live_source[source] = 1;
    work_list.push_back(source);
  };
  auto mark_event = [&](uintlen_t event_ordinal) noexcept {
    if (live_event[event_ordinal])
      return;
    live_event[event_ordinal] = 1;
    // find the block/event back
    uintlen_t block =
        uintlen_t(std::ranges::upper_bound(event_begin, event_ordinal) -
                  event_begin.begin()) -
        1;
    uintlen_t event_index = event_ordinal - event_begin[block];
    uint32_t reads{};
    uintlen_t read_source = uintlen_t(-1);
    {
      auto it = std::ranges::begin(events_of_block[block]);
      it += intlen_t(event_index);
      auto &&[src, var, r, w] = *it;
      std::ignore = +src;
      std::ignore = +var;
      std::ignore = +w;
      reads = r;
    }
    if (reads) {
      read_source = read_source_of_event(+block, +event_index);
      if (read_source != uintlen_t(-1))
        mark_source(read_source);
    }
  };
  auto mark_phi = [&](uintlen_t phi) noexcept {
    if (live_phi[phi])
      return;
    live_phi[phi] = 1;
    // all operand sources of the phi become live ( its block's pred edges ,
    // by GLOBAL pred edge id )
    const uintlen_t block = block_of_phi[phi];
    asserts(asserts.assume_rn, block != uintlen_t(-1));
    const uintlen_t row_begin = preds_of_block.nodes_index[block];
    const uintlen_t row_end = (block + 1 < node_count)
                                  ? preds_of_block.nodes_index[block + 1]
                                  : uintlen_t(preds_of_block.edge_count());
    for (uintlen_t pred_edge = row_begin; pred_edge < row_end; ++pred_edge) {
      const uintlen_t operand = phi_operand_source_of(+phi, +pred_edge);
      if (operand == uintlen_t(-1))
        continue;
      mark_source(operand);
    }
  };
  // seeds : observable events
  for (uintlen_t block = 0; block < node_count; ++block) {
    uintlen_t event_index = 0;
    for (auto &&[event_source, var_index, reads, writes] :
         events_of_block[block]) {
      std::ignore = +var_index;
      std::ignore = +writes;
      std::ignore = +event_source;
      if (is_observable_event(+block, +event_index)) {
        const uintlen_t ordinal = event_begin[block] + event_index;
        live_event[ordinal] = 1;
        if (reads) {
          const uintlen_t read_source =
              read_source_of_event(+block, +event_index);
          if (read_source != uintlen_t(-1))
            mark_source(read_source);
        }
      }
      event_index++;
    }
  }
  // propagate
  while (!work_list.empty()) {
    const uintlen_t source = work_list.back();
    work_list.pop_back();
    const uintlen_t kind = definer_kind[source];
    const uintlen_t id = definer_id[source];
    if (kind == 1) {
      mark_event(id);
    } else if (kind == 2) {
      mark_phi(id);
    }
  }
  // report
  uintlen_t dead_count = 0;
  for (uintlen_t block = 0; block < node_count; ++block) {
    uintlen_t event_index = 0;
    for (auto &&[event_source, var_index, reads, writes] :
         events_of_block[block]) {
      std::ignore = +reads;
      std::ignore = +writes;
      const uintlen_t ordinal = event_begin[block] + event_index;
      if (live_event[ordinal]) {
        on_live_event(+block, +event_index);
      } else {
        dead_count++;
        on_dead_event(+block, +event_index);
      }
      event_index++;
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
template <version_t version_v, class Rpr = std::span<const uintlen_t>,
          class Rph = std::span<const uintlen_t>>
MJZ_CX_FN uintlen_t eliminate_trivial_phis(
    const basic_forest_t<version_v, Rpr> &preds_of_block,
    const basic_forest_t<version_v, Rph> &phis_of_block, uintlen_t source_count,
    auto &&phi_operand_source_of, auto &&on_trivial_phi) noexcept requires
    requires(uintlen_t phi_index, uintlen_t pred_edge, uintlen_t block_index,
             uintlen_t var_index, uintlen_t replacement_source) {
  { phi_operand_source_of(+phi_index, +pred_edge) }
  noexcept->std::same_as<uintlen_t>;
  { on_trivial_phi(+block_index, +phi_index, +var_index, +replacement_source) }
  noexcept;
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
  // resolve chains to a fixpoint ; a chain that cycles resolves to undef .
  for (uintlen_t phi = 0; phi < phi_count; ++phi) {
    if (replacement[phi] == uintlen_t(-2))
      continue;
    uintlen_t r = replacement[phi];
    uintlen_t guard = 0;
    while (r != uintlen_t(-1) && r >= source_count && guard++ <= phi_count) {
      const uintlen_t r_phi = r - source_count;
      if (replacement[r_phi] == uintlen_t(-2))
        break; // the replacement is a non trivial phi : stop there
      r = replacement[r_phi];
    }
    if (r >= source_count) // cycle ( or guard hit ) : undefined
      r = uintlen_t(-1);
    replacement[phi] = r;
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
 * edge_mapping(old_edge , new_edge , old_src , new_src , old_dest ,
 * new_dest or -1 dropped) fires for every edge in old edge order .
 * returns { the new succs forest , new_to_old } exactly like
 * transform_remap / compress_nodes ( csr.hpp ) - invert new_to_old (
 * range_bijective_inv ) for old_block -> new_block .
 */
template <version_t version_v, class Rsu = std::span<const uintlen_t>,
          usable_index_range_c<version_v> Rt = std::span<const uintlen_t>>
MJZ_CX_FN pair_t<treversal_result_t<version_v>, std::vector<uintlen_t>>
eliminate_unreachable_blocks(
    const basic_forest_t<version_v, Rsu> &succs_of_block, Rt &&entries,
    auto &&edge_mapping) noexcept requires
    requires(uintlen_t old_edge_i, uintlen_t new_edge_i, uintlen_t old_src_i,
             uintlen_t new_src_i, uintlen_t old_dest_i, uintlen_t new_dest_i) {
  {
    edge_mapping(+old_edge_i, +new_edge_i, +old_src_i, +new_src_i, +old_dest_i,
                 +new_dest_i)
  }
  noexcept;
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
template <version_t version_v, class Rsu = std::span<const uintlen_t>,
          usable_index_range_c<version_v> Rt = std::span<const uintlen_t>>
MJZ_CX_FN pair_t<treversal_result_t<version_v>, std::vector<uintlen_t>>
eliminate_dead_blocks(const basic_forest_t<version_v, Rsu> &succs_of_block,
                      Rt &&entries, auto &&keep_block_callback,
                      auto &&edge_mapping) noexcept requires
    requires(uintlen_t block_index, uintlen_t old_edge_i, uintlen_t new_edge_i,
             uintlen_t old_src_i, uintlen_t new_src_i, uintlen_t old_dest_i,
             uintlen_t new_dest_i) {
  { keep_block_callback(+block_index) }
  noexcept->std::same_as<bool>;
  {
    edge_mapping(+old_edge_i, +new_edge_i, +old_src_i, +new_src_i, +old_dest_i,
                 +new_dest_i)
  }
  noexcept;
}
{
  const uintlen_t node_count = succs_of_block.node_count();
  std::vector<uintlen_t> keep(node_count, 1);
  std::vector<uintlen_t> is_entry(node_count, 0);
  for (uintlen_t entry : entries) {
    asserts(asserts.assume_rn, entry < node_count);
    is_entry[entry] = 1;
  }
  const auto preds = succs_of_block.make_inv();
  auto pred_rows = preds.index_range();
  bool changed = true;
  while (changed) {
    changed = false;
    for (uintlen_t block : succs_of_block.node_index_range()) {
      if (!keep[block] || is_entry[block])
        continue;
      if (keep_block_callback(+block))
        continue;
      bool has_kept_pred = false;
      // index_range() rows yield the PRED EDGE IDS : the from node of
      // pred edge e is preds.edges[e] ( range() rows would yield the
      // from nodes directly ) .
      for (uintlen_t pred_edge : pred_rows[block])
        has_kept_pred = has_kept_pred || !!keep[preds.edges[pred_edge]];
      if (has_kept_pred)
        continue;
      keep[block] = 0;
      changed = true;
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
template <version_t version_v, class Rsu = std::span<const uintlen_t>,
          usable_index_range_c<version_v> Rt = std::span<const uintlen_t>>
MJZ_CX_FN treversal_result_t<version_v>
merge_straight_line_blocks(const basic_forest_t<version_v, Rsu> &succs_of_block,
                           Rt &&entries, auto &&merge_allowed_callback,
                           auto &&on_merge,
                           auto &&block_map_callback) noexcept requires
    requires(uintlen_t block_index, uintlen_t parent_block_index,
             uintlen_t new_block_index) {
  { merge_allowed_callback(+block_index, +parent_block_index) }
  noexcept->std::same_as<bool>;
  { on_merge(+block_index, +parent_block_index) }
  noexcept;
  { block_map_callback(+block_index, +new_block_index) }
  noexcept;
}
{
  const uintlen_t node_count = succs_of_block.node_count();
  std::vector<uintlen_t> is_entry(node_count, 0);
  for (uintlen_t entry : entries) {
    asserts(asserts.assume_rn, entry < node_count);
    is_entry[entry] = 1;
  }
  // adjacency copy ( parent rows get rewired during merging )
  std::vector<std::vector<uintlen_t>> adj(node_count);
  for (uintlen_t block : succs_of_block.node_index_range())
    for (uintlen_t target : succs_of_block.range()[block])
      adj[block].push_back(target);
  std::vector<uintlen_t> merged_into(node_count, uintlen_t(-1));
  auto root_of = [&](uintlen_t block) noexcept {
    uintlen_t root = block;
    while (merged_into[root] != uintlen_t(-1))
      root = merged_into[root];
    return root;
  };
  bool changed = true;
  while (changed) {
    changed = false;
    // preds over the current adjacency
    std::vector<std::vector<uintlen_t>> preds(node_count);
    for (uintlen_t block : succs_of_block.node_index_range())
      for (uintlen_t target : adj[block])
        preds[target].push_back(block);
    for (uintlen_t child : succs_of_block.node_index_range()) {
      if (is_entry[child] || merged_into[child] != uintlen_t(-1))
        continue;
      if (preds[child].size() != 1)
        continue;
      const uintlen_t parent = preds[child][0];
      if (parent == child)
        continue;
      if (adj[parent].size() != 1 || adj[parent][0] != child)
        continue;
      if (!merge_allowed_callback(+child, +parent))
        continue;
      merged_into[child] = parent;
      adj[parent] = adj[child]; // the parent had exactly the one edge to child
      adj[child].clear();
      changed = true;
    }
  }
  // build the merged forest from the kept rows and fire the maps
  std::vector<uintlen_t> keep(node_count, 0);
  for (uintlen_t block : succs_of_block.node_index_range())
    keep[block] = (merged_into[block] == uintlen_t(-1)) ? 1u : 0u;
  std::vector<std::vector<uintlen_t>> kept_rows{};
  kept_rows.reserve(node_count);
  for (uintlen_t block : succs_of_block.node_index_range()) {
    if (!keep[block])
      continue;
    kept_rows.emplace_back();
    for (uintlen_t target : adj[block]) {
      asserts(asserts.assume_rn, keep[target]);
      kept_rows.back().push_back(target);
    }
  }
  treversal_result_t<version_v> merged_forest =
      make_basic_forest<version_v>(kept_rows);
  // old -> new ids : kept blocks in source order
  std::vector<uintlen_t> new_of_old(node_count, uintlen_t(-1));
  {
    uintlen_t new_id = 0;
    for (uintlen_t block : succs_of_block.node_index_range())
      if (keep[block])
        new_of_old[block] = new_id++;
  }
  // merges are reported with their FINAL roots ( original block ids ;
  // translate through block_map for the new ids ) .
  for (uintlen_t block : succs_of_block.node_index_range())
    if (!keep[block])
      on_merge(+block, +root_of(block));
  for (uintlen_t block : succs_of_block.node_index_range()) {
    if (keep[block])
      block_map_callback(+block, +new_of_old[block]);
    else
      block_map_callback(+block, +new_of_old[root_of(block)]);
  }
  return merged_forest;
}

} // namespace mjz::graph_ns
#endif // MJZ_SRC_GRAPH_ssa_opt_FILE_