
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

#ifndef MJZ_SRC_GRAPH_shrinkwrap_FILE_
#define MJZ_SRC_GRAPH_shrinkwrap_FILE_
#include "csr.hpp"
#include "lcm.hpp"

MJZ_EXPORT
//
namespace mjz::graph_ns {

/* ===== the shrink wrapping placements ====================================
   THE MODEL : the client owns the resources ( 0 .. resource_count - 1 ) and
   answers per ( block , resource ) : is_used ( the block consumes the
   resource before any clobber inside ) and is_clobbered ( something inside
   destroys the hold , a call that overwrites the register ) . a save gives
   the hold , a restore gives it back .
   THE PLACEMENTS : the saves are the lazy code motion insertions of the
   hold itself ( the uses are the evaluations , the clobbers are the
   operand redefinitions ) PLUS one save at the entry of every use the
   placements leave uncovered ( the lcm deletion set marks the uses an
   upstream save already covers ; a use nothing covers needs its own ) ,
   so every use finds the hold up . the restores land at two spots : the
   EXIT of the block where a may - held path would leave while no flow
   below needs it , and the ENTRY of every block a may - held path enters
   without needing it ( that is what keeps every clobber behind a pop ) .
   THE GUARDS : the block granularity cannot split edges , so a save may
   fire on a path that already holds and a restore may fire on a path that
   does not — clients emit them guarded ( push only if not held , pop only
   if held ) . the two hard guarantees : every use runs held and every
   clobber runs unheld .
   THE ROWS : on_save ( block , resource ) , on_restore ( block , resource ,
   at_block_entry ) , both ascending . returns ( save count , restore
   count ) .  */
template <version_t version_v, class R1 = std::span<const uintlen_t>,
          class R2 = std::span<const uintlen_t>,
          index_range_of_c<version_v> entries_t = std::span<const uintlen_t>>
MJZ_CX_FN pair_t<uintlen_t, uintlen_t>
calculate_shrink_wrapping(const basic_forest_t<version_v, R1> &succs_of_node,
                          const basic_forest_t<version_v, R2> &preds_of_node,
                          entries_t &&entry_nodes, uintlen_t resource_count,
                          auto &&is_used, auto &&is_clobbered, auto &&on_save,
                          auto &&on_restore) noexcept requires
    requires(uintlen_t block_index, uintlen_t resource_index) {
  { is_used(+block_index, +resource_index) }
  noexcept->std::convertible_to<bool>;
  { is_clobbered(+block_index, +resource_index) }
  noexcept->std::convertible_to<bool>;
  { on_save(+block_index, +resource_index) }
  noexcept->std::same_as<void>;
  { on_restore(+block_index, +resource_index, true) }
  noexcept->std::same_as<void>;
}
{
  pair_t<uintlen_t, uintlen_t> ret{};
  const uintlen_t node_count = succs_of_node.node_count();
  const uintlen_t word_count = (resource_count + uintlen_t(63)) / uintlen_t(64);
  if (!node_count || !word_count)
    return ret;
  const auto succs = succs_of_node.range();
  const auto preds = preds_of_node.range();

  std::vector<uintlen_t> entry_list{};
  for (uintlen_t entry : std::forward<entries_t>(entry_nodes))
    if (entry < node_count)
      entry_list.push_back(entry);

  // the client answers land in packed rows once : the lcm call , the hold
  // sweep and the need sweep all read them .
  auto row_of = [&](std::vector<uint64_t> &rows, uintlen_t block) noexcept {
    return std::span<uint64_t>(rows).subspan(size_t(block) * size_t(word_count),
                                             word_count);
  };
  auto row_of_const = [&](const std::vector<uint64_t> &rows,
                          uintlen_t block) noexcept {
    return std::span<const uint64_t>(rows).subspan(
        size_t(block) * size_t(word_count), word_count);
  };
  std::vector<uint64_t> used_rows(size_t(node_count) * size_t(word_count), 0);
  std::vector<uint64_t> clobber_rows(size_t(node_count) * size_t(word_count),
                                     0);
  for (uintlen_t block = 0; block < node_count; block++) {
    const auto used = row_of(used_rows, block);
    const auto clobber = row_of(clobber_rows, block);
    for (uintlen_t resource = 0; resource < resource_count; resource++) {
      const uint64_t bit = uint64_t(1) << (resource % 64);
      if (is_used(+block, +resource))
        used[resource / 64] |= bit;
      if (is_clobbered(+block, +resource))
        clobber[resource / 64] |= bit;
    }
  }

  // the saves : the lazy code motion of the hold , plus the entry saves of
  // the uses no placement covers ( the lcm deletion set is exactly the
  // covered uses ) .
  std::vector<uint64_t> saved(size_t(node_count) * size_t(word_count), 0);
  std::vector<uint64_t> deleted(size_t(node_count) * size_t(word_count), 0);
  auto set_bit = [&](std::vector<uint64_t> &rows, uintlen_t block,
                     uintlen_t resource) noexcept {
    rows[size_t(block) * size_t(word_count) + (resource / 64)] |=
        uint64_t(1) << (resource % 64);
  };
  auto has_bit = [&](const std::vector<uint64_t> &rows, uintlen_t block,
                     uintlen_t resource) noexcept {
    return !!(rows[size_t(block) * size_t(word_count) + (resource / 64)] &
              (uint64_t(1) << (resource % 64)));
  };
  {
    auto collect_save = [&](uintlen_t block, uintlen_t resource) noexcept {
      set_bit(saved, block, resource);
      ret.first++;
      on_save(+block, +resource);
    };
    auto collect_deletion = [&](uintlen_t block, uintlen_t resource) noexcept {
      set_bit(deleted, block, resource);
    };
    std::ignore = calculate_lazy_code_motion<version_v>(
        succs_of_node, preds_of_node, entry_list, resource_count,
        /*is_transparent*/
        [&](uintlen_t block, uintlen_t resource) noexcept {
          return !has_bit(clobber_rows, block, resource);
        },
        /*is_evaluated*/
        [&](uintlen_t block, uintlen_t resource) noexcept {
          return has_bit(used_rows, block, resource);
        },
        /*on_insertion*/ collect_save,
        /*on_deletion*/ collect_deletion);
    for (uintlen_t block = 0; block < node_count; block++)
      for (uintlen_t resource = 0; resource < resource_count; resource++)
        if (has_bit(used_rows, block, resource) &&
            !has_bit(deleted, block, resource) &&
            !has_bit(saved, block, resource)) {
          set_bit(saved, block, resource);
          ret.first++;
          on_save(+block, +resource);
        }
  }

  // the may need flow , clobber masked : need_in ( the hold needed at the
  // block entry ) = a use here , or the flow survives the block ( not
  // clobbered ) and some successor needs it . need_out = the flow below ,
  // dead after every clobber ( the hold cannot serve anyone through one ) .
  std::vector<uint64_t> need_rows(size_t(node_count) * size_t(word_count), 0);
  std::vector<uint64_t> need_in_rows(size_t(node_count) * size_t(word_count),
                                     0);
  // the may need flow : the worklist discipline ( the old full sweeps paid
  // V + E + V * W per round however small the frontier ) . the rows only
  // gain bits ( the monotone OR system ) , so the unique fixpoint — and
  // the whole plan — is identical . the seed runs the old descending
  // order once , then a block re fires only when some successor ' s
  // need_in moved ( its graph predecessors re queue ) .
  {
    std::vector<uintlen_t> work{};
    std::vector<uintlen_t> in_work(node_count, 0);
    auto push = [&](uintlen_t block) noexcept {
      if (in_work[block])
        return;
      in_work[block] = 1;
      work.push_back(block);
    };
    for (uintlen_t block = node_count; block-- > 0;)
      push(block);
    for (uintlen_t head = 0; head < work.size(); head++) {
      const uintlen_t block = work[head];
      in_work[block] = 0;
      const auto need = row_of(need_rows, block);
      const auto need_in = row_of(need_in_rows, block);
      const auto used = row_of_const(used_rows, block);
      const auto clobber = row_of_const(clobber_rows, block);
      bool need_in_changed = false;
      for (uintlen_t word = 0; word < word_count; word++) {
        uint64_t next = 0;
        for (uintlen_t successor : succs[block])
          next |= row_of_const(need_in_rows, successor)[word];
        next &= ~clobber[word];
        need[word] = next;
        const uint64_t next_in = used[word] | (need[word] & ~clobber[word]);
        need_in_changed |= need_in[word] != next_in;
        need_in[word] = next_in;
      }
      if (need_in_changed)
        for (uintlen_t predecessor : preds[block])
          push(predecessor);
    }
  }

  // the may hold fixpoint : could a path arrive at the block still holding ?
  // the flow : a path pops on ARRIVAL at a block it does not need (
  // entry_restore ) , a save raises the hold , a use keeps it , and a path
  // that would leave a block with nothing below needing pops on LEAVING
  // ( exit_restore ) — including every clobbered block , whose pop lands
  // between the use and the clobber . the clobber itself breaks what
  // survives .
  std::vector<uint64_t> may_in_rows(size_t(node_count) * size_t(word_count), 0);
  std::vector<uint64_t> may_out_rows(size_t(node_count) * size_t(word_count),
                                     0);
  std::vector<uint64_t> exit_restore_rows(
      size_t(node_count) * size_t(word_count), 0);
  std::vector<uint64_t> entry_restore_rows(
      size_t(node_count) * size_t(word_count), 0);
  // the may hold fixpoint : the same worklist discipline ( monotone OR ,
  // unique fixpoint , identical plan ) . the seed runs the old ascending
  // order once , then a block re fires only when some predecessor ' s
  // may_out moved ( its graph successors re queue ) . a back edge can
  // re - enter an entry block , so the entries carry no forced zero here
  // — only the program starts ( no preds ) do .
  {
    std::vector<uintlen_t> work{};
    std::vector<uintlen_t> in_work(node_count, 0);
    auto push = [&](uintlen_t block) noexcept {
      if (in_work[block])
        return;
      in_work[block] = 1;
      work.push_back(block);
    };
    for (uintlen_t block = 0; block < node_count; block++)
      push(block);
    for (uintlen_t head = 0; head < work.size(); head++) {
      const uintlen_t block = work[head];
      in_work[block] = 0;
      const auto may_in = row_of(may_in_rows, block);
      const auto may_out = row_of(may_out_rows, block);
      if (!std::ranges::size(preds[block])) {
        for (uint64_t &word : may_in)
          word = uint64_t(0);
      } else {
        for (uintlen_t word = 0; word < word_count; word++) {
          uint64_t join = 0;
          for (uintlen_t predecessor : preds[block])
            join |= row_of_const(may_out_rows, predecessor)[word];
          may_in[word] = join;
        }
      }
      const auto save = row_of_const(saved, block);
      const auto clobber = row_of_const(clobber_rows, block);
      const auto need = row_of_const(need_rows, block);
      const auto need_in = row_of_const(need_in_rows, block);
      const auto exit_restore = row_of(exit_restore_rows, block);
      const auto entry_restore = row_of(entry_restore_rows, block);
      bool may_out_changed = false;
      for (uintlen_t word = 0; word < word_count; word++) {
        const uint64_t next_entry = may_in[word] & ~need_in[word];
        entry_restore[word] = next_entry;
        // the hold at the block end : an arrival that survives its entry
        // pop , or the block ' s own save .
        const uint64_t held_up = (may_in[word] & need_in[word]) | save[word];
        const uint64_t next_exit = held_up & ~need[word];
        exit_restore[word] = next_exit;
        const uint64_t next_out = held_up & need[word] & ~clobber[word];
        may_out_changed |= may_out[word] != next_out;
        may_out[word] = next_out;
      }
      if (may_out_changed)
        for (uintlen_t successor : succs[block])
          push(successor);
    }
  }
  for (uintlen_t block = 0; block < node_count; block++) {
    const auto entry_restore = row_of_const(entry_restore_rows, block);
    const auto exit_restore = row_of_const(exit_restore_rows, block);
    for (uintlen_t word = 0; word < word_count; word++) {
      for (uint64_t bits = entry_restore[word]; bits;
           bits &= bits - uint64_t(1)) {
        const uintlen_t resource =
            word * uintlen_t(64) + uintlen_t(std::countr_zero(bits));
        ret.second++;
        on_restore(+block, +resource, true);
      }
      for (uint64_t bits = exit_restore[word]; bits;
           bits &= bits - uint64_t(1)) {
        const uintlen_t resource =
            word * uintlen_t(64) + uintlen_t(std::countr_zero(bits));
        ret.second++;
        on_restore(+block, +resource, false);
      }
    }
  }
  return ret;
}
};     // namespace mjz::graph_ns
#endif // MJZ_SRC_GRAPH_shrinkwrap_FILE_
