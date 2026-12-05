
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

#ifndef MJZ_SRC_GRAPH_lcm_FILE_
#define MJZ_SRC_GRAPH_lcm_FILE_
#include "csr.hpp"

MJZ_EXPORT
//
namespace mjz::graph_ns {

/* ===== the monotone block dataflow worklist =============================
   THE MODEL : the client owns the equations — run_block ( block ) rewrites
   the block ' s own state from its neighbors ' state ( a meet over the
   neighbors plus a local transfer , any granularity : bit rows , counters
   , lattices ) and reports whether the flow relevant output moved . the
   monotone contract ( the state only ever moves one way per system ) owns
   the uniqueness of the fixpoint , so the answer is seed order free .
   THE ENGINE : a backward system ( is_backward ) meets over the successors
   , re queues the predecessors and seeds descending ; a forward system
   meets over the predecessors , re queues the successors and seeds
   ascending . every block runs once from the seed , then a block re runs
   exactly when a neighbor ' s output moved — the old full sweeps paid
   V + E per round however small the frontier ( the round count was the
   only difference : the least fixpoint — the answer — is identical ) .   */
template <version_t version_v, class R1 = std::span<const uintlen_t>,
          class R2 = std::span<const uintlen_t>>
MJZ_CX_FN void
run_monotone_block_dataflow(const basic_forest_t<version_v, R1> &succs_of_node,
                            const basic_forest_t<version_v, R2> &preds_of_node,
                            bool is_backward,
                            auto &&run_block) noexcept requires
    requires(uintlen_t block_index) {
  { run_block(+block_index) }
  noexcept->std::same_as<bool>;
}
{
  const uintlen_t node_count = succs_of_node.node_count();
  if (!node_count)
    return;
  const auto succs = succs_of_node.range();
  const auto preds = preds_of_node.range();
  std::vector<uintlen_t> work{};
  work.reserve(node_count * 2);
  std::vector<uintlen_t> in_work(node_count, 0);
  auto push = [&](uintlen_t block) noexcept {
    if (in_work[block])
      return;
    in_work[block] = 1;
    work.push_back(block);
  };
  if (is_backward) {
    for (uintlen_t block = node_count; block-- > 0;)
      push(block);
  } else {
    for (uintlen_t block = 0; block < node_count; block++)
      push(block);
  }
  for (uintlen_t head = 0; head < work.size(); head++) {
    const uintlen_t block = work[head];
    in_work[block] = 0;
    if (!run_block(+block))
      continue;
    if (is_backward) {
      for (uintlen_t predecessor : preds[block])
        push(predecessor);
    } else {
      for (uintlen_t successor : succs[block])
        push(successor);
    }
  }
}

/* ===== lazy code motion ( partial redundancy elimination ) =============
   THE MODEL : the client owns the expression space ( 0 ..
   expression_count - 1 ) and answers two questions per ( block ,
   expression ) :
     - is_transparent ( block , expression ) : the expression ' s operands
       survive through the whole block ( no operand redefinition inside ) ,
     - is_evaluated ( block , expression ) : the block evaluates the
       expression before any operand redefinition ( the upward exposed
       evaluation ) .
   THE FIXPOINT : the classic Knoop / Rueping / Steffen system , one
   saturated uint64 row per block per property ( the expressions are packed
   words , so a whole dataflow system costs one word per block per step ) :
     antout = AND over successors of antin     ( exit rows are 0 )
     antin  = antloc OR ( transp AND antout )
     avin   = AND over preds of avout          ( entry rows are 0 )
     avout  = ( avin OR antloc ) AND transp
     earliest = antin AND NOT avin
     laterin  = AND over preds of ( earliest OR laterout ) ( entry rows 0 )
     laterout = ( laterin AND transp ) OR antloc
     insert   = antin AND NOT laterin AND NOT antloc
     finalin  = ( AND over preds of finalout ) OR insert  ( entry rows :
                insert only ) , finalout = ( finalin OR antloc ) AND transp
     delete   = antloc AND finalin
   ( the availability gens pair the evaluation with transparency : an
   upward exposed evaluation in a redefining block dies inside the block
   itself , so avout / finalout only propagate it through transparent
   blocks — the downward exposed classic ) .
   THE ROWS : on_insertion ( block , expression ) fires for every
   computation that must be placed at a block entry ; on_deletion ( block ,
   expression ) for every original evaluation the placements made fully
   redundant . every insertion point anticipates its expression ( no
   speculation ) , every deleted evaluation is covered on every path , and
   every kept evaluation is still needed on some path . blocks and
   expressions visit in ascending order , so the plan is deterministic .
   the granularity is the block boundary ( the classic block level LCM ) .
   returns ( insertion count , deletion count ) . */
template <version_t version_v, class R1 = std::span<const uintlen_t>,
          class R2 = std::span<const uintlen_t>,
          index_range_of_c<version_v> entries_t = std::span<const uintlen_t>>
MJZ_CX_FN pair_t<uintlen_t, uintlen_t> calculate_lazy_code_motion(
    const basic_forest_t<version_v, R1> &succs_of_node,
    const basic_forest_t<version_v, R2> &preds_of_node, entries_t &&entry_nodes,
    uintlen_t expression_count, auto &&is_transparent, auto &&is_evaluated,
    auto &&on_insertion, auto &&on_deletion) noexcept requires
    requires(uintlen_t block_index, uintlen_t expression_index) {
  { is_transparent(+block_index, +expression_index) }
  noexcept->std::convertible_to<bool>;
  { is_evaluated(+block_index, +expression_index) }
  noexcept->std::convertible_to<bool>;
  { on_insertion(+block_index, +expression_index) }
  noexcept->std::same_as<void>;
  { on_deletion(+block_index, +expression_index) }
  noexcept->std::same_as<void>;
}
{
  pair_t<uintlen_t, uintlen_t> ret{};
  const uintlen_t node_count = succs_of_node.node_count();
  const uintlen_t word_count =
      (expression_count + uintlen_t(63)) / uintlen_t(64);
  if (!node_count || !word_count)
    return ret;
  const auto succs = succs_of_node.range();
  const auto preds = preds_of_node.range();

  std::vector<uintlen_t> is_entry(node_count, 0);
  for (uintlen_t entry : std::forward<entries_t>(entry_nodes))
    if (entry < node_count)
      is_entry[entry] = 1;
  // the tail of the last word carries no expressions : every row keeps it
  // clean so the phantom expressions never enter any fixpoint .
  const uint64_t tail_mask = (expression_count % 64)
                                 ? (~(uint64_t(0)) << (expression_count % 64))
                                 : uint64_t(0);

  // one flat arena , one row per ( property , block ) : the bump allocator
  // discipline of the scc / dominator kernels .
  enum row_e : uintlen_t {
    antloc_e,
    transp_e,
    antin_e,
    antout_e,
    avin_e,
    avout_e,
    earliest_e,
    laterin_e,
    laterout_e,
    insert_e,
    delete_e,
    finalin_e,
    finalout_e,
    row_count_e
  };
  std::vector<uint64_t> arena(size_t(row_count_e) * size_t(node_count) *
                                  size_t(word_count),
                              uint64_t(-1));
  auto row_of = [&](row_e row, uintlen_t block) noexcept {
    return std::span<uint64_t>(arena).subspan(
        (size_t(row) * size_t(node_count) + size_t(block)) * size_t(word_count),
        word_count);
  };
  // the meet over a whole neighbor row set : AND ( the bit only survives
  // when every neighbor carries it ) or OR ( the bit appears when any
  // neighbor carries it ) , one word at a time .
  auto meet_neighbors = [&](uint64_t *into, row_e from_row,
                            const auto &neighbors) noexcept {
    for (uintlen_t word = 0; word < word_count; word++) {
      uint64_t meet = uint64_t(-1);
      for (uintlen_t neighbor : neighbors)
        meet &= row_of(from_row, neighbor)[word];
      into[word] = meet;
    }
  };

  // the client properties land in the antloc / transp rows .
  for (uintlen_t block = 0; block < node_count; block++) {
    const auto antloc = row_of(antloc_e, block);
    const auto transp = row_of(transp_e, block);
    for (uintlen_t word = 0; word < word_count; word++) {
      uint64_t eval_bits{};
      uint64_t trans_bits = uint64_t(-1);
      const uintlen_t first = word * uintlen_t(64);
      const uintlen_t last =
          std::min<uintlen_t>(first + uintlen_t(64), expression_count);
      for (uintlen_t expression = first; expression < last; expression++) {
        const uint64_t bit = uint64_t(1) << (expression - first);
        if (is_evaluated(+block, +expression))
          eval_bits |= bit;
        if (!is_transparent(+block, +expression))
          trans_bits &= ~bit;
      }
      antloc[word] = eval_bits;
      transp[word] = trans_bits;
    }
  }

  // the backwards anticipation system ( antout = the AND over the
  // successors ' antin , exit rows 0 ; antin = antloc OR ( transp AND
  // antout ) ) — the worklist engine , the bits only disappear ( the
  // monotone AND meet system ) , so the unique fixpoint — and the whole
  // plan — is identical to the old sweeps .
  run_monotone_block_dataflow<version_v>(
      succs_of_node, preds_of_node, /*is_backward*/ true,
      [&](uintlen_t block) noexcept {
        const auto antout = row_of(antout_e, block);
        if (!std::ranges::size(succs[block])) {
          for (uint64_t &word : antout)
            word = uint64_t(0);
        } else {
          meet_neighbors(antout.data(), antin_e, succs[block]);
        }
        const auto antin = row_of(antin_e, block);
        const auto antloc = row_of(antloc_e, block);
        const auto transp = row_of(transp_e, block);
        bool antin_changed = false;
        for (uintlen_t word = 0; word < word_count; word++) {
          const uint64_t next =
              (antloc[word] | (transp[word] & antout[word])) &
              (word + 1 == word_count ? ~tail_mask : ~uint64_t(0));
          antin_changed |= antin[word] != next;
          antin[word] = next;
        }
        return antin_changed;
      });

  // the forward availability system ( avin = the AND over the preds '
  // avout , entry rows 0 ; avout = ( avin OR antloc ) AND transp ) — the
  // same engine . blocks without preds that are not entries keep the
  // vacuous meet ( unreachable code never needs an insertion ) .
  run_monotone_block_dataflow<version_v>(
      succs_of_node, preds_of_node, /*is_backward*/ false,
      [&](uintlen_t block) noexcept {
        const auto avin = row_of(avin_e, block);
        if (is_entry[block]) {
          for (uint64_t &word : avin)
            word = uint64_t(0);
        } else if (std::ranges::size(preds[block])) {
          meet_neighbors(avin.data(), avout_e, preds[block]);
        }
        const auto avout = row_of(avout_e, block);
        const auto antloc = row_of(antloc_e, block);
        const auto transp = row_of(transp_e, block);
        bool avout_changed = false;
        for (uintlen_t word = 0; word < word_count; word++) {
          const uint64_t next = (avin[word] | antloc[word]) & transp[word];
          avout_changed |= avout[word] != next;
          avout[word] = next;
        }
        return avout_changed;
      });

  // earliest : the frontier where a computation first becomes needed and
  // unavailable , then the forward postponability system rides it
  // ( laterin = the AND over the preds ' ( earliest OR laterout ) , entry
  // rows 0 ; laterout = ( laterin AND transp ) OR antloc ) .
  for (uintlen_t block = 0; block < node_count; block++) {
    const auto earliest = row_of(earliest_e, block);
    const auto antin = row_of(antin_e, block);
    const auto avin = row_of(avin_e, block);
    for (uintlen_t word = 0; word < word_count; word++)
      earliest[word] = antin[word] & ~avin[word];
  }
  run_monotone_block_dataflow<version_v>(
      succs_of_node, preds_of_node, /*is_backward*/ false,
      [&](uintlen_t block) noexcept {
        const auto laterin = row_of(laterin_e, block);
        if (is_entry[block]) {
          for (uint64_t &word : laterin)
            word = uint64_t(0);
        } else if (std::ranges::size(preds[block])) {
          for (uintlen_t word = 0; word < word_count; word++) {
            uint64_t meet = uint64_t(-1);
            for (uintlen_t predecessor : preds[block])
              meet &= row_of(earliest_e, predecessor)[word] |
                      row_of(laterout_e, predecessor)[word];
            laterin[word] = meet;
          }
        }
        const auto laterout = row_of(laterout_e, block);
        const auto antloc = row_of(antloc_e, block);
        const auto transp = row_of(transp_e, block);
        bool laterout_changed = false;
        for (uintlen_t word = 0; word < word_count; word++) {
          const uint64_t next = (laterin[word] & transp[word]) | antloc[word];
          laterout_changed |= laterout[word] != next;
          laterout[word] = next;
        }
        return laterout_changed;
      });

  // the insertion rows : a fresh computation lands at entry ( block ) exactly
  // when the expression is needed there ( antin ) , cannot be postponed into
  // the block or below ( NOT laterin ) and the block does not already
  // evaluate it upward exposed ( NOT antloc : its own evaluation serves ) .
  for (uintlen_t block = 0; block < node_count; block++) {
    const auto antin = row_of(antin_e, block);
    const auto laterin = row_of(laterin_e, block);
    const auto antloc = row_of(antloc_e, block);
    const auto insert = row_of(insert_e, block);
    for (uintlen_t word = 0; word < word_count; word++)
      insert[word] = antin[word] & ~laterin[word] & ~antloc[word];
  }

  // the final availability of the transformed program ( insertions count as
  // computations , finalin = the AND over the preds ' finalout OR insert ,
  // entry rows insert only , no pred non entry rows stay vacuous full ;
  // finalout = ( finalin OR antloc ) AND transp ) , then the deletion rows .
  run_monotone_block_dataflow<version_v>(
      succs_of_node, preds_of_node, /*is_backward*/ false,
      [&](uintlen_t block) noexcept {
        const auto finalin = row_of(finalin_e, block);
        if (is_entry[block]) {
          for (uint64_t &word : finalin)
            word = uint64_t(0);
        } else if (std::ranges::size(preds[block])) {
          meet_neighbors(finalin.data(), finalout_e, preds[block]);
        } else {
          for (uint64_t &word : finalin)
            word = uint64_t(-1);
        }
        const auto insert = row_of(insert_e, block);
        for (uintlen_t word = 0; word < word_count; word++)
          finalin[word] |= insert[word];
        const auto finalout = row_of(finalout_e, block);
        const auto antloc = row_of(antloc_e, block);
        const auto transp = row_of(transp_e, block);
        bool finalout_changed = false;
        for (uintlen_t word = 0; word < word_count; word++) {
          const uint64_t next = (finalin[word] | antloc[word]) & transp[word];
          finalout_changed |= finalout[word] != next;
          finalout[word] = next;
        }
        return finalout_changed;
      });
  for (uintlen_t block = 0; block < node_count; block++) {
    const auto deleted = row_of(delete_e, block);
    const auto antloc = row_of(antloc_e, block);
    const auto finalin = row_of(finalin_e, block);
    for (uintlen_t word = 0; word < word_count; word++)
      deleted[word] = antloc[word] & finalin[word];
  }

  // the plan : ascending blocks , ascending expressions , one bit at a time .
  for (uintlen_t block = 0; block < node_count; block++) {
    const auto insert = row_of(insert_e, block);
    const auto deleted = row_of(delete_e, block);
    for (uintlen_t word = 0; word < word_count; word++) {
      for (uint64_t bits = insert[word]; bits; bits &= bits - uint64_t(1)) {
        const uintlen_t expression =
            word * uintlen_t(64) + uintlen_t(std::countr_zero(bits));
        ret.first++;
        on_insertion(+block, +expression);
      }
      for (uint64_t bits = deleted[word]; bits; bits &= bits - uint64_t(1)) {
        const uintlen_t expression =
            word * uintlen_t(64) + uintlen_t(std::countr_zero(bits));
        ret.second++;
        on_deletion(+block, +expression);
      }
    }
  }
  return ret;
}
};     // namespace mjz::graph_ns
#endif // MJZ_SRC_GRAPH_lcm_FILE_
