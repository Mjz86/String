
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

#ifndef MJZ_SRC_OPT_bits_FILE_
#define MJZ_SRC_OPT_bits_FILE_
#include "../../uintN.hpp"
#include "../csr.hpp"
#include "../ssa_events.hpp"
#include "../ssa_phi_info.hpp"
#include "base.hpp"

MJZ_EXPORT
//
namespace mjz::graph_ns::opt_ns {

// the bit knowledge of one value : every set bit of zero is provably 0 ,
// every set bit of one is provably 1 ( zero & one is always empty ) .
template <version_t version_v = version_t{}, uintlen_t n_bits_v = 64>
struct basic_known_bits_t {
  uintN_t<version_v, n_bits_v> zero{};
  uintN_t<version_v, n_bits_v> one{};
};

/* ===== the known bits analysis ( the forward engine ) ====================
   THE MODEL : the ssa bundle of run_constant_propagation ( the pred arcs ,
   the phi rows , the event rows ) plus the client ' s lookups :
     read_source_of_event ( block , event ) -> the read operand ' s source
       ( -1 : the event does not read ) ,
     write_source_of_event ( block , event ) -> the result source
       ( -1 : the event does not write ) ,
     phi_operand_source_of ( phi , pred_arc ) -> the operand ' s source ;
       the arc rides the NORMAL edge argument ( the pred-side edge_id_t --
       index , from = the phi 's block , to = the pred block , the b6ea8ec
       ruling : no bijection here , the pred arc is the whole O ( 1 )
       identity ) ,
     interpret_event ( block , event , read knowledge ) -> the result
       knowledge . the transfer must be monotone ( more input knowledge
       never shrinks the output knowledge ) .
   THE FIXPOINT : full sweeps , blocks / events / phis ascending , until
   stable . the knowledge only grows from empty , so the sweeps land on the
   least fixpoint , and the least fixpoint is sound for every execution (
   every concrete run is a fixpoint above it ) . phi meets AND the operand
   knowledge , an undefined operand ( -1 ) contributes nothing provable .
   on_source_bits ( source , knowledge ) fires once per source , ascending ,
   when the sweeps settle .                                                 */
template <version_t version_v = version_t{}, uintlen_t n_bits_v = 64,
          class Rpr = std::span<const uintlen_t>,
          class Rph = std::span<const uintlen_t>>
MJZ_CX_FN void run_known_bits_analysis(
    const basic_forest_t<version_v, Rpr> &preds_of_block,
    const basic_forest_t<version_v, Rph> &phis_of_block, auto &&events_of_block,
    uintlen_t source_count, auto &&read_source_of_event,
    auto &&write_source_of_event, auto &&phi_operand_source_of,
    auto &&interpret_event, auto &&on_source_bits) noexcept
  requires requires(uintlen_t block_index, uintlen_t event_index,
                    uintlen_t source_index, uintlen_t phi_index,
                    edge_id_t<version_v> pred_arc,
                    basic_known_bits_t<version_v, n_bits_v> read_bits,
                    basic_known_bits_t<version_v, n_bits_v> result_bits) {
    {
      read_source_of_event(+block_index, +event_index)
    } noexcept -> std::same_as<uintlen_t>;
    {
      write_source_of_event(+block_index, +event_index)
    } noexcept -> std::same_as<uintlen_t>;
    {
      phi_operand_source_of(+phi_index, pred_arc)
    } noexcept -> std::same_as<uintlen_t>;
    {
      interpret_event(+block_index, +event_index, read_bits)
    } noexcept -> std::same_as<basic_known_bits_t<version_v, n_bits_v>>;
    { on_source_bits(+source_index, result_bits) } noexcept;
  }
{
  using bits_t = basic_known_bits_t<version_v, n_bits_v>;
  const uintlen_t node_count = preds_of_block.node_count();
  const uintlen_t phi_count = phis_of_block.edge_count();
  const uintlen_t total_source_count = source_count + phi_count;
  std::vector<bits_t> value(total_source_count, bits_t{});
  const auto phi_rows = phis_of_block.index_range();

  auto grew = [&](bits_t &to, const bits_t &next) noexcept {
    const bits_t merged{to.zero | next.zero, to.one | next.one};
    const bool changed = !(merged.zero == to.zero && merged.one == to.one);
    to = merged;
    return changed;
  };

  // the events-of-identity engine ( the old full sweeps revisited every
  // event and every phi per round — quadratic on chains ) : value [ s ]
  // growing re runs exactly the events that READ s and the phis that
  // carry s as an operand . the equations are the caller ' s monotone
  // contract , so the least fixpoint — the answer — is identical . the
  // shared tables come from ssa_events.hpp : the block-to-i-to-block
  // mapping + the events-of-identity rows keyed by the read source .
  const auto events_of_block_mapping =
      make_block_to_events_to_block_mapping<version_v>(events_of_block);
  const auto re_runs_of_read = make_events_of_identity<version_v>(
      events_of_block_mapping, total_source_count,
      std::forward<decltype(read_source_of_event)>(read_source_of_event));
  // THE GRAPH-LEVEL FACE ( ssa_phi_info.hpp , the joined-edge-range build )
  // : the phi arrives as its edge_id_t ( .index = the phi id , .from = its
  // block ) -- the adapter keeps this engine 's own callback contract .
  const auto phi_users = make_phi_user_of_source<version_v>(
      preds_of_block, phis_of_block, total_source_count,
      [&](edge_id_t<version_v> phi, edge_id_t<version_v> pred_arc) noexcept {
        return uintlen_t(phi_operand_source_of(+phi.index, pred_arc));
      });
  // THE CANONICAL FOREST READS ( precomputed once -- the source-of
  // walks are O ( N+E ) , never per query ) : block_of_ordinal IS the
  // mapping 's make_source_of_edges , block_of_phi IS the caller 's own
  // phis forest 's .
  const auto block_of_ordinal_ = events_of_block_mapping.make_source_of_edges();
  const auto block_of_phi_ = phis_of_block.make_source_of_edges();

  dedup_worklist_t<version_v> work{total_source_count};

  auto run_event = [&](uintlen_t block, uintlen_t event_index) noexcept {
    const uintlen_t read =
        uintlen_t(read_source_of_event(+block, +event_index));
    const bits_t read_bits = (read == uintlen_t(-1)) ? bits_t{} : value[read];
    const uintlen_t written =
        uintlen_t(write_source_of_event(+block, +event_index));
    if (written == uintlen_t(-1))
      return;
    const bits_t result =
        bits_t(interpret_event(+block, +event_index, read_bits));
    if (grew(value[written], result))
      work.push(written);
  };
  auto run_phi = [&](uintlen_t phi) noexcept {
    const uintlen_t block = block_of_phi_[phi];
    bits_t meet{~uintN_t<version_v, n_bits_v>(),
                ~uintN_t<version_v, n_bits_v>()};
    // the pred arcs ( the NORMAL edge argument -- this kernel walks
    // the pred rows only , the b6ea8ec ruling ) , minted O ( 1 ) by
    // the row 's own edge walk .
    for (edge_id_t<version_v> pred_arc : preds_of_block.edge_range()[block]) {
      const uintlen_t operand =
          uintlen_t(phi_operand_source_of(+phi, pred_arc));
      if (operand == uintlen_t(-1)) {
        meet = bits_t{};
        break;
      }
      meet.zero &= value[operand].zero;
      meet.one &= value[operand].one;
    }
    if (grew(value[source_count + phi], meet))
      work.push(source_count + phi);
  };

  // the seed pass ( one sweep of every equation , the users queued as the
  // values grow ) , then the drain .
  for (uintlen_t block = 0; block < node_count; block++) {
    const uintlen_t event_count =
        uintlen_t(std::ranges::size(events_of_block[block]));
    for (uintlen_t event_index = 0; event_index < event_count; event_index++)
      run_event(block, event_index);
    for (uintlen_t phi : phi_rows[block])
      run_phi(phi);
  }
  while (work.has_next()) {
    const uintlen_t source = work.pop_next();
    for (uintlen_t ordinal : re_runs_of_read.get_toes_of(source)) {
      const uintlen_t block = block_of_ordinal_[ordinal];
      run_event(block, ordinal - events_of_block_mapping.begin_of_node(block));
    }
    for (uintlen_t phi : phi_users.get_toes_of(source))
      run_phi(phi);
  }
  for (uintlen_t source = 0; source < value.size(); source++)
    on_source_bits(+source, value[source]);
}

/* ===== the demanded bits analysis ( the backward engine ) ================
   THE MODEL : the same bundle , walked backwards . which bits of every
   source does anything downstream actually consume ?
     interpret_demand ( block , event , the demanded mask of the result )
       -> the demanded mask of the read . for events without a result (
       write -1 : prints , branches ) the engine passes an empty result
       mask and the answer IS the event ' s own root demand ( the whole
       word for an observable print ) . the transfer must be monotone .
   THE FIXPOINT : full sweeps , blocks / events / phis descending , until
   stable . the demanded masks only grow from empty , so the sweeps land on
   the least fixpoint : exactly the bits some consumer chain needs . phi
   operands inherit the phi source ' s demand .
   on_source_demanded ( source , demanded mask ) fires once per source ,
   ascending , when the sweeps settle .                                */
template <version_t version_v = version_t{}, uintlen_t n_bits_v = 64,
          class Rpr = std::span<const uintlen_t>,
          class Rph = std::span<const uintlen_t>>
MJZ_CX_FN void run_demanded_bits_analysis(
    const basic_forest_t<version_v, Rpr> &preds_of_block,
    const basic_forest_t<version_v, Rph> &phis_of_block, auto &&events_of_block,
    uintlen_t source_count, auto &&read_source_of_event,
    auto &&write_source_of_event, auto &&phi_operand_source_of,
    auto &&interpret_demand, auto &&on_source_demanded) noexcept
  requires requires(uintlen_t block_index, uintlen_t event_index,
                    uintlen_t source_index, uintlen_t phi_index,
                    edge_id_t<version_v> pred_arc,
                    uintN_t<version_v, n_bits_v> mask) {
    {
      read_source_of_event(+block_index, +event_index)
    } noexcept -> std::same_as<uintlen_t>;
    {
      write_source_of_event(+block_index, +event_index)
    } noexcept -> std::same_as<uintlen_t>;
    {
      phi_operand_source_of(+phi_index, pred_arc)
    } noexcept -> std::same_as<uintlen_t>;
    {
      interpret_demand(+block_index, +event_index, mask)
    } noexcept -> std::same_as<uintN_t<version_v, n_bits_v>>;
    { on_source_demanded(+source_index, mask) } noexcept;
  }
{
  using mask_t = uintN_t<version_v, n_bits_v>;
  const uintlen_t node_count = preds_of_block.node_count();
  const uintlen_t phi_count = phis_of_block.edge_count();
  const uintlen_t total_source_count = source_count + phi_count;
  std::vector<mask_t> demanded(total_source_count, mask_t{});
  const auto phi_rows = phis_of_block.index_range();
  const mask_t empty{};

  // the events-of-identity engine ( the old full sweeps revisited every
  // event and every phi per round ) : demanded [ s ] growing re runs
  // exactly the events that WRITE s ; a phi source ' s growth scatters
  // into its operand sources . the masks only grow ( the monotone
  // contract ) , so the least fixpoint — the answer — is identical .
  // the shared tables come from ssa_events.hpp , the events-of-identity
  // rows keyed by the write source of the events whose read is a valid
  // source ( an invalid read discards the event ' s demand , so it
  // never re runs ) .
  const auto events_of_block_mapping =
      make_block_to_events_to_block_mapping<version_v>(events_of_block);
  const auto re_runs_of_write = make_events_of_identity<version_v>(
      events_of_block_mapping, total_source_count,
      [&](uintlen_t block, uintlen_t event) noexcept {
        const uintlen_t read = uintlen_t(read_source_of_event(+block, +event));
        const uintlen_t written =
            uintlen_t(write_source_of_event(+block, +event));
        return (read != uintlen_t(-1) && read < total_source_count &&
                written != uintlen_t(-1) && written < total_source_count)
                   ? written
                   : uintlen_t(-1);
      });
  // THE CANONICAL FOREST READS ( precomputed once -- the source-of
  // walks are O ( N+E ) , never per query ) .
  const auto block_of_ordinal_ = events_of_block_mapping.make_source_of_edges();
  const auto block_of_phi_ = phis_of_block.make_source_of_edges();

  dedup_worklist_t<version_v> work{total_source_count};

  auto run_event = [&](uintlen_t block, uintlen_t event_index) noexcept {
    const uintlen_t read =
        uintlen_t(read_source_of_event(+block, +event_index));
    if (read == uintlen_t(-1))
      return;
    const uintlen_t written =
        uintlen_t(write_source_of_event(+block, +event_index));
    const mask_t result_demand =
        (written == uintlen_t(-1) || written >= total_source_count)
            ? empty
            : demanded[written];
    const mask_t read_demand =
        mask_t(interpret_demand(+block, +event_index, result_demand));
    if (read >= total_source_count)
      return;
    const mask_t before = demanded[read];
    demanded[read] |= read_demand;
    if (!(before == demanded[read]))
      work.push(read);
  };
  auto run_phi = [&](uintlen_t phi) noexcept {
    const uintlen_t block = block_of_phi_[phi];
    const uintlen_t phi_source = source_count + phi;
    // the pred arcs ( the NORMAL edge argument , the b6ea8ec ruling ) .
    for (edge_id_t<version_v> pred_arc : preds_of_block.edge_range()[block]) {
      const uintlen_t operand =
          uintlen_t(phi_operand_source_of(+phi, pred_arc));
      if (operand == uintlen_t(-1) || operand >= total_source_count)
        continue;
      const mask_t before = demanded[operand];
      demanded[operand] |= demanded[phi_source];
      if (!(before == demanded[operand]))
        work.push(operand);
    }
  };

  // the seed pass ( the original descending sweep shape , the users
  // queued as the masks grow ) , then the drain .
  for (uintlen_t block = node_count; block-- > 0;) {
    for (uintlen_t phi : phi_rows[block])
      run_phi(phi);
    for (uintlen_t event = std::ranges::size(events_of_block[block]);
         event-- > 0;)
      run_event(block, event);
  }
  while (work.has_next()) {
    const uintlen_t source = work.pop_next();
    if (source >= source_count) {
      run_phi(source - source_count);
    } else {
      for (uintlen_t ordinal : re_runs_of_write.get_toes_of(source)) {
        const uintlen_t block = block_of_ordinal_[ordinal];
        run_event(block,
                  ordinal - events_of_block_mapping.begin_of_node(block));
      }
    }
  }
  for (uintlen_t source = 0; source < demanded.size(); source++)
    on_source_demanded(+source, demanded[source]);
}
}; // namespace mjz::graph_ns::opt_ns
#endif // MJZ_SRC_OPT_bits_FILE_
