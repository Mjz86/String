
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
  std::vector<bits_t> value(source_count + phi_count, bits_t{});
  const auto phi_rows = phis_of_block.index_range();
  const auto pred_rows = preds_of_block.index_range();

  auto grew = [&](bits_t &to, const bits_t &next) noexcept {
    const bits_t merged{to.zero | next.zero, to.one | next.one};
    const bool changed = !(merged.zero == to.zero && merged.one == to.one);
    to = merged;
    return changed;
  };

  for (bool changed = true; changed;) {
    changed = false;
    for (uintlen_t block = 0; block < node_count; block++) {
      for (uintlen_t event = 0;
           event < std::ranges::size(events_of_block[block]); event++) {
        const uintlen_t read = uintlen_t(read_source_of_event(+block, +event));
        const bits_t read_bits =
            (read == uintlen_t(-1)) ? bits_t{} : value[read];
        const uintlen_t written =
            uintlen_t(write_source_of_event(+block, +event));
        if (written == uintlen_t(-1))
          continue;
        const bits_t result =
            bits_t(interpret_event(+block, +event, read_bits));
        changed |= grew(value[written], result);
      }
      for (uintlen_t phi : phi_rows[block]) {
        const uintlen_t phi_source = source_count + phi;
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
        changed |= grew(value[phi_source], meet);
      }
    }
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
  std::vector<mask_t> demanded(source_count + phi_count, mask_t{});
  const auto phi_rows = phis_of_block.index_range();
  const auto pred_rows = preds_of_block.index_range();
  const mask_t empty{};

  for (bool changed = true; changed;) {
    changed = false;
    for (uintlen_t block = node_count; block-- > 0;) {
      for (uintlen_t phi : phi_rows[block]) {
        const uintlen_t phi_source = source_count + phi;
        for (uintlen_t pred_edge : pred_rows[block]) {
          const uintlen_t operand =
              uintlen_t(phi_operand_source_of(+phi, +pred_edge));
          if (operand == uintlen_t(-1) || operand >= demanded.size())
            continue;
          const mask_t before = demanded[operand];
          demanded[operand] |= demanded[phi_source];
          changed |= !(before == demanded[operand]);
        }
      }
      for (uintlen_t event = std::ranges::size(events_of_block[block]);
           event-- > 0;) {
        const uintlen_t read = uintlen_t(read_source_of_event(+block, +event));
        if (read == uintlen_t(-1))
          continue;
        const uintlen_t written =
            uintlen_t(write_source_of_event(+block, +event));
        const mask_t result_demand =
            (written == uintlen_t(-1) || written >= demanded.size())
                ? empty
                : demanded[written];
        const mask_t read_demand =
            mask_t(interpret_demand(+block, +event, result_demand));
        if (read >= demanded.size())
          continue;
        const mask_t before = demanded[read];
        demanded[read] |= read_demand;
        changed |= !(before == demanded[read]);
      }
    }
  }
  for (uintlen_t source = 0; source < demanded.size(); source++)
    on_source_demanded(+source, demanded[source]);
}
};     // namespace mjz::graph_ns
#endif // MJZ_SRC_GRAPH_bits_FILE_
