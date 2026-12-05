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

  // the use list engine ( the old round robin sweeps revisited every
  // executable block per round — quadratic on value chains ) : a source 's
  // value moving re runs exactly its reader events , the phis that carry
  // it as an operand , and the branch of its defining block ( the
  // documented model : the branch condition is one of its own block 's
  // sources ) . the lattice and the equations are unchanged , so the
  // least fixpoint — and the answer — is identical .
  std::vector<uintlen_t> event_begin(node_count + 1, 0);
  {
    uintlen_t total{};
    for (uintlen_t block = 0; block < node_count; block++) {
      event_begin[block] = total;
      total += uintlen_t(std::ranges::size(events_of_block[block]));
    }
    event_begin[node_count] = total;
  }
  const uintlen_t total_event_count = event_begin[node_count];
  std::vector<uintlen_t> block_of_ordinal(total_event_count, 0);
  std::vector<uintlen_t> source_of_ordinal(total_event_count, 0);
  std::vector<uint32_t> reads_of_ordinal(total_event_count, 0);
  std::vector<uintlen_t> block_of_phi(phi_count, uintlen_t(-1));
  {
    uintlen_t ordinal{};
    for (uintlen_t block = 0; block < node_count; block++) {
      uintlen_t event_index = 0;
      for (auto &&[event_source, var_index, reads, writes] :
           events_of_block[block]) {
        std::ignore = +var_index;
        std::ignore = +writes;
        block_of_ordinal[ordinal] = block;
        source_of_ordinal[ordinal] = uintlen_t(event_source);
        reads_of_ordinal[ordinal] = uint32_t(reads);
        ordinal++;
        event_index++;
      }
      for (uintlen_t phi : phi_rows[block])
        block_of_phi[phi] = block;
    }
  }
  std::vector<uintlen_t> block_of_source(total_source_count, uintlen_t(-1));
  for (uintlen_t ordinal = 0; ordinal < total_event_count; ordinal++)
    block_of_source[source_of_ordinal[ordinal]] = block_of_ordinal[ordinal];
  for (uintlen_t phi = 0; phi < phi_count; phi++)
    block_of_source[source_count + phi] = block_of_phi[phi];

  // the readers : a flat CSR of event ordinals per source ; the phi
  // users : a flat CSR of phi ids per source ( a duplicated operand
  // lists the phi twice — the extra re meet is a harmless no op ) .
  std::vector<uintlen_t> reader_row(total_source_count + 1, 0);
  std::vector<uintlen_t> phi_user_row(total_source_count + 1, 0);
  {
    for (uintlen_t ordinal = 0; ordinal < total_event_count; ordinal++) {
      if (!reads_of_ordinal[ordinal])
        continue;
      const uintlen_t block = block_of_ordinal[ordinal];
      const uintlen_t event_index = ordinal - event_begin[block];
      const uintlen_t read =
          uintlen_t(read_source_of_event(+block, +event_index));
      if (read != uintlen_t(-1))
        reader_row[read + 1]++;
    }
    for (uintlen_t block = 0; block < node_count; block++)
      for (uintlen_t phi : phi_rows[block])
        for (uintlen_t pred_edge : preds_of_block.index_range()[block]) {
          const uintlen_t operand =
              uintlen_t(phi_operand_source_of(+phi, +pred_edge));
          if (operand != uintlen_t(-1))
            phi_user_row[operand + 1]++;
        }
    for (uintlen_t source = 0; source < total_source_count; source++) {
      reader_row[source + 1] += reader_row[source];
      phi_user_row[source + 1] += phi_user_row[source];
    }
  }
  std::vector<uintlen_t> reader_of(reader_row[total_source_count], 0);
  std::vector<uintlen_t> phi_user_of(phi_user_row[total_source_count], 0);
  {
    std::vector<uintlen_t> reader_fill(reader_row.begin(),
                                       reader_row.end() - 1);
    std::vector<uintlen_t> phi_fill(phi_user_row.begin(),
                                    phi_user_row.end() - 1);
    for (uintlen_t ordinal = 0; ordinal < total_event_count; ordinal++) {
      if (!reads_of_ordinal[ordinal])
        continue;
      const uintlen_t block = block_of_ordinal[ordinal];
      const uintlen_t event_index = ordinal - event_begin[block];
      const uintlen_t read =
          uintlen_t(read_source_of_event(+block, +event_index));
      if (read != uintlen_t(-1))
        reader_of[reader_fill[read]++] = ordinal;
    }
    for (uintlen_t block = 0; block < node_count; block++)
      for (uintlen_t phi : phi_rows[block])
        for (uintlen_t pred_edge : preds_of_block.index_range()[block]) {
          const uintlen_t operand =
              uintlen_t(phi_operand_source_of(+phi, +pred_edge));
          if (operand != uintlen_t(-1))
            phi_user_of[phi_fill[operand]++] = phi;
        }
  }

  // the three queues : blocks to run ( events + branch ) , sources whose
  // value moved , phis to re meet .
  std::vector<uintlen_t> block_work{};
  std::vector<uintlen_t> in_block_work(node_count, 0);
  std::vector<uintlen_t> value_work{};
  std::vector<uintlen_t> in_value_work(total_source_count, 0);
  std::vector<uintlen_t> phi_work{};
  std::vector<uintlen_t> in_phi_work(phi_count, 0);
  auto push_block = [&](uintlen_t block) noexcept {
    if (in_block_work[block] || !block_exec[block])
      return;
    in_block_work[block] = 1;
    block_work.push_back(block);
  };
  auto push_value = [&](uintlen_t source) noexcept {
    if (in_value_work[source])
      return;
    in_value_work[source] = 1;
    value_work.push_back(source);
  };
  auto push_phi = [&](uintlen_t phi) noexcept {
    if (in_phi_work[phi])
      return;
    in_phi_work[phi] = 1;
    phi_work.push_back(phi);
  };

  auto run_event = [&](uintlen_t ordinal) noexcept {
    const uintlen_t block = block_of_ordinal[ordinal];
    if (!block_exec[block])
      return;
    const uintlen_t event_index = ordinal - event_begin[block];
    const_prop_value_t new_value{};
    if (reads_of_ordinal[ordinal]) {
      const uintlen_t read_source = read_source_of_event(+block, +event_index);
      const const_prop_value_t read_value = (read_source == uintlen_t(-1))
                                                ? const_prop_value_t{}
                                                : value[read_source];
      new_value =
          interpret_event(+block, +event_index, +read_source, read_value);
    } else {
      new_value = interpret_event(+block, +event_index, +uintlen_t(-1),
                                  const_prop_value_t{});
    }
    const uintlen_t target = source_of_ordinal[ordinal];
    if (!(new_value == value[target])) {
      value[target] = new_value;
      push_value(target);
    }
  };
  auto run_phi = [&](uintlen_t phi) noexcept {
    const uintlen_t block = block_of_phi[phi];
    const uintlen_t row_begin = preds_of_block.nodes_index[block];
    const uintlen_t row_end = (block + 1 < node_count)
                                  ? preds_of_block.nodes_index[block + 1]
                                  : uintlen_t(preds_of_block.edge_count());
    const_prop_value_t new_value{};
    bool any_edge = false;
    for (uintlen_t pred_edge = row_begin; pred_edge < row_end; ++pred_edge) {
      const uintlen_t succ_edge = pred_edge_to_succ[pred_edge];
      if (!edge_exec[succ_edge])
        continue;
      const uintlen_t operand = phi_operand_source_of(+phi, +pred_edge);
      if (operand == uintlen_t(-1))
        continue;
      new_value = any_edge ? meet(new_value, value[operand]) : value[operand];
      any_edge = true;
    }
    if (any_edge && !(new_value == value[source_count + phi])) {
      value[source_count + phi] = new_value;
      push_value(source_count + phi);
    }
  };
  auto run_branch = [&](uintlen_t block) noexcept {
    if (!block_exec[block])
      return;
    const uintlen_t mask = out_degree_mask_truncated_(
        succs_of_block, block,
        uintlen_t(interpret_branch(+block, value_of_source)));
    block_mask[block] = mask;
    // out edge executability from the mask ( the pass is idempotent :
    // edge_exec only flips 0 -> 1 , so re running it after every branch
    // re evaluation costs nothing extra and catches the first mask even
    // when it happens to equal the - 1 sentinel ) .
    const uintlen_t succ_begin = succs_of_block.nodes_index[block];
    const uintlen_t succ_end = (block + 1 < node_count)
                                   ? succs_of_block.nodes_index[block + 1]
                                   : uintlen_t(succ_edge_count);
    uintlen_t out_index = 0;
    for (uintlen_t succ_edge = succ_begin; succ_edge < succ_end; ++succ_edge) {
      const uintlen_t executable = ((mask >> out_index) & 1) ? 1u : 0u;
      if (executable && !edge_exec[succ_edge]) {
        edge_exec[succ_edge] = 1;
        const uintlen_t to = succs_of_block.edges[succ_edge];
        if (!block_exec[to]) {
          block_exec[to] = 1;
          push_block(to);
        }
        // a newly executable pred edge joins the target 's phi meets .
        for (uintlen_t phi : phi_rows[to])
          push_phi(phi);
      }
      out_index++;
    }
  };
  auto run_block = [&](uintlen_t block) noexcept {
    for (uintlen_t ordinal = event_begin[block];
         ordinal < event_begin[block + 1]; ordinal++)
      run_event(ordinal);
    run_branch(block);
  };

  // the seeds : the entries . the drain : blocks first , then moved
  // values , then phis — any fair order reaches the same fixpoint .
  for (uintlen_t entry : entry_blocks)
    push_block(entry);
  for (uintlen_t bh = 0, vh = 0, ph = 0; bh < block_work.size() ||
                                         vh < value_work.size() ||
                                         ph < phi_work.size();) {
    if (bh < block_work.size()) {
      const uintlen_t block = block_work[bh++];
      in_block_work[block] = 0;
      run_block(block);
    } else if (vh < value_work.size()) {
      const uintlen_t source = value_work[vh++];
      in_value_work[source] = 0;
      for (uintlen_t i = reader_row[source]; i < reader_row[source + 1]; i++)
        run_event(reader_of[i]);
      for (uintlen_t i = phi_user_row[source]; i < phi_user_row[source + 1];
           i++)
        push_phi(phi_user_of[i]);
      if (block_of_source[source] != uintlen_t(-1))
        run_branch(block_of_source[source]);
    } else {
      const uintlen_t phi = phi_work[ph++];
      in_phi_work[phi] = 0;
      run_phi(phi);
    }
  }
  for (uintlen_t block = 0; block < node_count; block++)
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
  // the worklist discipline ( the old full sweeps rescanned every block
  // per round — quadratic on removal cascades ) : the pending count is
  // the number of pred edges from kept blocks ( a merge of the count and
  // the old has_kept_pred scan ) ; a block whose count hits zero that is
  // neither an entry nor observable dies and drops its out edges from
  // its successors ' counts . the keep set is the same ( the removal
  // cascade is confluent ) .
  const auto preds = succs_of_block.make_inv(node_count);
  std::vector<uintlen_t> pending(node_count, 0);
  for (uintlen_t block = 0; block < node_count; block++) {
    const uintlen_t row_begin = preds.nodes_index[block];
    const uintlen_t row_end = (block + 1 < node_count)
                                  ? preds.nodes_index[block + 1]
                                  : uintlen_t(preds.edge_count());
    pending[block] = row_end - row_begin;
  }
  std::vector<uintlen_t> work{};
  std::vector<uintlen_t> in_work(node_count, 0);
  auto push = [&](uintlen_t block) noexcept {
    if (in_work[block] || !keep[block])
      return;
    in_work[block] = 1;
    work.push_back(block);
  };
  for (uintlen_t block = 0; block < node_count; block++)
    if (!pending[block])
      push(block);
  for (uintlen_t head = 0; head < work.size(); head++) {
    const uintlen_t block = work[head];
    in_work[block] = 0;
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
  std::vector<uintlen_t> merged_into(node_count, uintlen_t(-1));
  std::vector<uintlen_t> is_candidate(node_count, 0);
  for (uintlen_t block = 0; block < node_count; block++) {
    const uintlen_t row_begin = preds.nodes_index[block];
    const uintlen_t row_end = (block + 1 < node_count)
                                  ? preds.nodes_index[block + 1]
                                  : uintlen_t(preds.edge_count());
    is_candidate[block] =
        uintlen_t(row_end - row_begin == 1 && !is_entry[block]);
  }

  std::vector<uintlen_t> work{};
  std::vector<uintlen_t> in_work(node_count, 0);
  auto push = [&](uintlen_t block) noexcept {
    if (!is_candidate[block] || in_work[block] ||
        merged_into[block] != uintlen_t(-1))
      return;
    in_work[block] = 1;
    work.push_back(block);
  };
  for (uintlen_t block = 0; block < node_count; block++)
    if (is_candidate[block])
      push(block);

  // the alias walk with path compression : a compressed alias still
  // resolves to the same live root .
  auto find_root = [&](uintlen_t node) noexcept {
    uintlen_t root = node;
    while (merged_into[root] != uintlen_t(-1))
      root = merged_into[root];
    while (merged_into[node] != uintlen_t(-1)) {
      const uintlen_t next = merged_into[node];
      merged_into[node] = root;
      node = next;
    }
    return root;
  };

  for (uintlen_t head = 0; head < work.size(); head++) {
    const uintlen_t child = work[head];
    in_work[child] = 0;
    if (merged_into[child] != uintlen_t(-1))
      continue; // already merged away
    // the unique pred edge 's source , resolved to its live root .
    const uintlen_t pred_from = preds.edges[preds.nodes_index[child]];
    const uintlen_t parent = find_root(pred_from);
    if (parent == child)
      continue; // a self loop
    const row_span_t parent_row = live_row[parent];
    if (parent_row.len != 1 || edges_copy[parent_row.begin] != child)
      continue;
    if (!merge_allowed_callback(+child, +parent))
      continue;
    // the merge : the parent 's row becomes the child 's row ( the parent
    // had exactly the one edge to the child ) .
    const row_span_t child_row = live_row[child];
    merged_into[child] = parent;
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
    keep[block] = (merged_into[block] == uintlen_t(-1)) ? 1u : 0u;
  std::vector<std::vector<uintlen_t>> kept_rows{};
  kept_rows.reserve(node_count);
  for (uintlen_t block = 0; block < node_count; block++) {
    if (!keep[block])
      continue;
    kept_rows.emplace_back();
    for (uintlen_t i = 0; i < live_row[block].len; i++) {
      const uintlen_t target = edges_copy[live_row[block].begin + i];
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
    for (uintlen_t block = 0; block < node_count; block++)
      if (keep[block])
        new_of_old[block] = new_id++;
  }
  // merges are reported with their FINAL roots ( original block ids ;
  // translate through block_map for the new ids ) .
  for (uintlen_t block = 0; block < node_count; block++)
    if (!keep[block])
      on_merge(+block, +find_root(block));
  for (uintlen_t block = 0; block < node_count; block++) {
    if (keep[block])
      block_map_callback(+block, +new_of_old[block]);
    else
      block_map_callback(+block, +new_of_old[find_root(block)]);
  }
  return merged_forest;
}

} // namespace mjz::graph_ns
#endif // MJZ_SRC_GRAPH_ssa_opt_FILE_