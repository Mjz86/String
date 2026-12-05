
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

#ifndef MJZ_SRC_GRAPH_bits_FILE_
#define MJZ_SRC_GRAPH_bits_FILE_
#include "../uintN.hpp"
#include "csr.hpp"

MJZ_EXPORT
//
namespace mjz::graph_ns {

// the bit knowledge of one value : every set bit of zero is provably 0 ,
// every set bit of one is provably 1 ( zero & one is always empty ) .
template <version_t version_v, uintlen_t n_bits_v = 64>
struct basic_known_bits_t {
  uintN_t<version_v, n_bits_v> zero{};
  uintN_t<version_v, n_bits_v> one{};
};

/* ===== the known bits analysis ( the forward engine ) ====================
   THE MODEL : the ssa bundle of run_constant_propagation ( the pred rows ,
   the phi rows , the event rows ) plus the client ' s lookups :
     read_source_of_event ( block , event ) -> the read operand ' s source
       ( -1 : the event does not read ) ,
     write_source_of_event ( block , event ) -> the result source
       ( -1 : the event does not write ) ,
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
template <version_t version_v, uintlen_t n_bits_v = 64,
          class Rpr = std::span<const uintlen_t>,
          class Rph = std::span<const uintlen_t>>
MJZ_CX_FN void
run_known_bits_analysis(const basic_forest_t<version_v, Rpr> &preds_of_block,
                        const basic_forest_t<version_v, Rph> &phis_of_block,
                        const auto &events_of_block, uintlen_t source_count,
                        auto &&read_source_of_event,
                        auto &&write_source_of_event,
                        auto &&phi_operand_source_of, auto &&interpret_event,
                        auto &&on_source_bits) noexcept requires
    requires(uintlen_t block_index, uintlen_t event_index,
             uintlen_t source_index, uintlen_t phi_index, uintlen_t pred_edge,
             basic_known_bits_t<version_v, n_bits_v> read_bits,
             basic_known_bits_t<version_v, n_bits_v> result_bits) {
  { read_source_of_event(+block_index, +event_index) }
  noexcept->std::same_as<uintlen_t>;
  { write_source_of_event(+block_index, +event_index) }
  noexcept->std::same_as<uintlen_t>;
  { phi_operand_source_of(+phi_index, +pred_edge) }
  noexcept->std::same_as<uintlen_t>;
  { interpret_event(+block_index, +event_index, read_bits) }
  noexcept->std::same_as<basic_known_bits_t<version_v, n_bits_v>>;
  { on_source_bits(+source_index, result_bits) }
  noexcept;
}
{
  using bits_t = basic_known_bits_t<version_v, n_bits_v>;
  const uintlen_t node_count = preds_of_block.node_count();
  const uintlen_t phi_count = phis_of_block.edge_count();
  const uintlen_t total_source_count = source_count + phi_count;
  std::vector<bits_t> value(total_source_count, bits_t{});
  const auto phi_rows = phis_of_block.index_range();
  const auto pred_rows = preds_of_block.index_range();

  auto grew = [&](bits_t &to, const bits_t &next) noexcept {
    const bits_t merged{to.zero | next.zero, to.one | next.one};
    const bool changed = !(merged.zero == to.zero && merged.one == to.one);
    to = merged;
    return changed;
  };

  // the use list engine ( the old full sweeps revisited every event and
  // every phi per round — quadratic on chains ) : value [ s ] growing re
  // runs exactly the events that READ s and the phis that carry s as an
  // operand . the equations are the caller ' s monotone contract , so the
  // least fixpoint — the answer — is identical .
  std::vector<uintlen_t> event_begin(node_count + 1, 0);
  {
    uintlen_t total{};
    for (uintlen_t block = 0; block < node_count; block++) {
      event_begin[block] = total;
      total += uintlen_t(std::ranges::size(events_of_block[block]));
    }
    event_begin[node_count] = total;
  }
  std::vector<uintlen_t> block_of_phi(phi_count, uintlen_t(-1));
  for (uintlen_t block = 0; block < node_count; block++)
    for (uintlen_t phi : phi_rows[block])
      block_of_phi[phi] = block;

  // the readers : a flat CSR of ( block , event ) pairs per source . the
  // phis : a flat CSR of phi ids per source ( a duplicated operand lists
  // the phi twice — the extra re meet is a harmless no op ) .
  std::vector<uintlen_t> reader_row(total_source_count + 1, 0);
  std::vector<uintlen_t> phi_user_row(total_source_count + 1, 0);
  {
    for (uintlen_t block = 0; block < node_count; block++) {
      const uintlen_t event_count =
          uintlen_t(std::ranges::size(events_of_block[block]));
      for (uintlen_t event_index = 0; event_index < event_count;
           event_index++) {
        const uintlen_t read =
            uintlen_t(read_source_of_event(+block, +event_index));
        if (read != uintlen_t(-1))
          reader_row[read + 1]++;
      }
    }
    for (uintlen_t block = 0; block < node_count; block++)
      for (uintlen_t phi : phi_rows[block])
        for (uintlen_t pred_edge : pred_rows[block]) {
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
  std::vector<uintlen_t> reader_block(reader_row[total_source_count], 0);
  std::vector<uintlen_t> reader_event(reader_row[total_source_count], 0);
  std::vector<uintlen_t> phi_user(phi_user_row[total_source_count], 0);
  {
    std::vector<uintlen_t> reader_fill(reader_row.begin(),
                                       reader_row.end() - 1);
    std::vector<uintlen_t> phi_user_fill(phi_user_row.begin(),
                                         phi_user_row.end() - 1);
    for (uintlen_t block = 0; block < node_count; block++) {
      const uintlen_t event_count =
          uintlen_t(std::ranges::size(events_of_block[block]));
      for (uintlen_t event_index = 0; event_index < event_count;
           event_index++) {
        const uintlen_t read =
            uintlen_t(read_source_of_event(+block, +event_index));
        if (read != uintlen_t(-1)) {
          reader_block[reader_fill[read]] = block;
          reader_event[reader_fill[read]] = event_index;
          reader_fill[read]++;
        }
      }
    }
    for (uintlen_t block = 0; block < node_count; block++)
      for (uintlen_t phi : phi_rows[block])
        for (uintlen_t pred_edge : pred_rows[block]) {
          const uintlen_t operand =
              uintlen_t(phi_operand_source_of(+phi, +pred_edge));
          if (operand != uintlen_t(-1))
            phi_user[phi_user_fill[operand]++] = phi;
        }
  }

  std::vector<uintlen_t> work{};
  work.reserve(total_source_count * 2);
  std::vector<uintlen_t> in_work(total_source_count, 0);
  auto push = [&](uintlen_t source) noexcept {
    if (in_work[source])
      return;
    in_work[source] = 1;
    work.push_back(source);
  };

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
      push(written);
  };
  auto run_phi = [&](uintlen_t phi) noexcept {
    const uintlen_t block = block_of_phi[phi];
    bits_t meet{~uintN_t<version_v, n_bits_v>(),
                ~uintN_t<version_v, n_bits_v>()};
    for (uintlen_t pred_edge : pred_rows[block]) {
      const uintlen_t operand =
          uintlen_t(phi_operand_source_of(+phi, +pred_edge));
      if (operand == uintlen_t(-1)) {
        meet = bits_t{};
        break;
      }
      meet.zero &= value[operand].zero;
      meet.one &= value[operand].one;
    }
    if (grew(value[source_count + phi], meet))
      push(source_count + phi);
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
  for (uintlen_t head = 0; head < work.size(); head++) {
    const uintlen_t source = work[head];
    in_work[source] = 0;
    for (uintlen_t i = reader_row[source]; i < reader_row[source + 1]; i++)
      run_event(reader_block[i], reader_event[i]);
    for (uintlen_t i = phi_user_row[source]; i < phi_user_row[source + 1]; i++)
      run_phi(phi_user[i]);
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
template <version_t version_v, uintlen_t n_bits_v = 64,
          class Rpr = std::span<const uintlen_t>,
          class Rph = std::span<const uintlen_t>>
MJZ_CX_FN void run_demanded_bits_analysis(
    const basic_forest_t<version_v, Rpr> &preds_of_block,
    const basic_forest_t<version_v, Rph> &phis_of_block,
    const auto &events_of_block, uintlen_t source_count,
    auto &&read_source_of_event, auto &&write_source_of_event,
    auto &&phi_operand_source_of, auto &&interpret_demand,
    auto &&on_source_demanded) noexcept requires
    requires(uintlen_t block_index, uintlen_t event_index,
             uintlen_t source_index, uintlen_t phi_index, uintlen_t pred_edge,
             uintN_t<version_v, n_bits_v> mask) {
  { read_source_of_event(+block_index, +event_index) }
  noexcept->std::same_as<uintlen_t>;
  { write_source_of_event(+block_index, +event_index) }
  noexcept->std::same_as<uintlen_t>;
  { phi_operand_source_of(+phi_index, +pred_edge) }
  noexcept->std::same_as<uintlen_t>;
  { interpret_demand(+block_index, +event_index, mask) }
  noexcept->std::same_as<uintN_t<version_v, n_bits_v>>;
  { on_source_demanded(+source_index, mask) }
  noexcept;
}
{
  using mask_t = uintN_t<version_v, n_bits_v>;
  const uintlen_t node_count = preds_of_block.node_count();
  const uintlen_t phi_count = phis_of_block.edge_count();
  const uintlen_t total_source_count = source_count + phi_count;
  std::vector<mask_t> demanded(total_source_count, mask_t{});
  const auto phi_rows = phis_of_block.index_range();
  const auto pred_rows = preds_of_block.index_range();
  const mask_t empty{};

  // the use list engine ( the old full sweeps revisited every event and
  // every phi per round ) : demanded [ s ] growing re runs exactly the
  // events that WRITE s ; a phi source ' s growth scatters into its
  // operand sources . the masks only grow ( the monotone contract ) , so
  // the least fixpoint — the answer — is identical .
  std::vector<uintlen_t> block_of_phi(phi_count, uintlen_t(-1));
  for (uintlen_t block = 0; block < node_count; block++)
    for (uintlen_t phi : phi_rows[block])
      block_of_phi[phi] = block;

  // the writers : a flat CSR of ( block , event ) pairs per source , the
  // events whose read is a valid source ( an invalid read discards the
  // event ' s demand , so it never re runs ) .
  std::vector<uintlen_t> writer_row(total_source_count + 1, 0);
  {
    for (uintlen_t block = 0; block < node_count; block++) {
      const uintlen_t event_count =
          uintlen_t(std::ranges::size(events_of_block[block]));
      for (uintlen_t event_index = 0; event_index < event_count;
           event_index++) {
        const uintlen_t read =
            uintlen_t(read_source_of_event(+block, +event_index));
        const uintlen_t written =
            uintlen_t(write_source_of_event(+block, +event_index));
        if (read != uintlen_t(-1) && read < total_source_count &&
            written != uintlen_t(-1) && written < total_source_count)
          writer_row[written + 1]++;
      }
    }
    for (uintlen_t source = 0; source < total_source_count; source++)
      writer_row[source + 1] += writer_row[source];
  }
  std::vector<uintlen_t> writer_block(writer_row[total_source_count], 0);
  std::vector<uintlen_t> writer_event(writer_row[total_source_count], 0);
  {
    std::vector<uintlen_t> fill(writer_row.begin(), writer_row.end() - 1);
    for (uintlen_t block = 0; block < node_count; block++) {
      const uintlen_t event_count =
          uintlen_t(std::ranges::size(events_of_block[block]));
      for (uintlen_t event_index = 0; event_index < event_count;
           event_index++) {
        const uintlen_t read =
            uintlen_t(read_source_of_event(+block, +event_index));
        const uintlen_t written =
            uintlen_t(write_source_of_event(+block, +event_index));
        if (read != uintlen_t(-1) && read < total_source_count &&
            written != uintlen_t(-1) && written < total_source_count) {
          writer_block[fill[written]] = block;
          writer_event[fill[written]] = event_index;
          fill[written]++;
        }
      }
    }
  }

  std::vector<uintlen_t> work{};
  work.reserve(total_source_count * 2);
  std::vector<uintlen_t> in_work(total_source_count, 0);
  auto push = [&](uintlen_t source) noexcept {
    if (in_work[source])
      return;
    in_work[source] = 1;
    work.push_back(source);
  };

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
      push(read);
  };
  auto run_phi = [&](uintlen_t phi) noexcept {
    const uintlen_t block = block_of_phi[phi];
    const uintlen_t phi_source = source_count + phi;
    for (uintlen_t pred_edge : pred_rows[block]) {
      const uintlen_t operand =
          uintlen_t(phi_operand_source_of(+phi, +pred_edge));
      if (operand == uintlen_t(-1) || operand >= total_source_count)
        continue;
      const mask_t before = demanded[operand];
      demanded[operand] |= demanded[phi_source];
      if (!(before == demanded[operand]))
        push(operand);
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
  for (uintlen_t head = 0; head < work.size(); head++) {
    const uintlen_t source = work[head];
    in_work[source] = 0;
    if (source >= source_count) {
      run_phi(source - source_count);
    } else {
      for (uintlen_t i = writer_row[source]; i < writer_row[source + 1]; i++)
        run_event(writer_block[i], writer_event[i]);
    }
  }
  for (uintlen_t source = 0; source < demanded.size(); source++)
    on_source_demanded(+source, demanded[source]);
}
};     // namespace mjz::graph_ns
#endif // MJZ_SRC_GRAPH_bits_FILE_
