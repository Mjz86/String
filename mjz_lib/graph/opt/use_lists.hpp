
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

#ifndef MJZ_SRC_OPT_use_lists_FILE_
#define MJZ_SRC_OPT_use_lists_FILE_
#include "../csr.hpp"

MJZ_EXPORT
//
namespace mjz::graph_ns::opt_ns {

/* ===== the dedup worklist =================================================
   THE MODEL : a FIFO of index ids over a fixed id space , where an id is
   pending at most once ( the flag array owns the dedup , push of a
   pending id is a no op ) . the drain pops the oldest pending id and
   clears its flag first , so re pushing the popped id mid drain re
   queues it for a later round — exactly the sparse engines ' discipline .
   the shared queue of the fixpoint family ( known bits , demanded bits ,
   constant propagation , the dead block cascade , the straight line
   merges , the frequency / monotone block flows ) : every hand rolled
   ` work + in_work + push + for ( head ... ) ` dance rides this one .
   THE KERNEL : basic_dedup_worklist_t ( base.hpp ) — the single store .
   the one zero-init allocation owns BOTH the flags and the ring : the
   low bit of word k is the pending flag of id k , the payload of word k
   is the ring entry that occupies slot k ( ` index << 1 ` , the flag
   stays clear of the payload ) . ONE allocation where the two vector
   form paid two , the same three statements per push / pop , the ring
   wraps forever ( the payload write is an overwrite , the stale entry
   of a recycled slot is replaced ) .                       */
template <version_t version_v = version_t{}> struct dedup_worklist_t {
  using kernel_t = basic_dedup_worklist_t<version_v, std::vector<uintlen_t>>;

  kernel_t kernel{};

  // index_count : the fixed id space ( and the ring capacity : the ids
  // are < index_count , the pending count never exceeds it , the queue
  // never overflows ) . the one allocation is index_count zero words .
  MJZ_CX_FN explicit dedup_worklist_t(const uintlen_t index_count) noexcept
      : kernel{.data = std::vector<uintlen_t>(index_count, 0)} {}

  // returns whether the index was newly queued ( false : it was already
  // pending ) . the caller 's own guards stay at the call site .
  MJZ_CX_FN bool push(const uintlen_t index) noexcept {
    return kernel.push(index);
  }
  MJZ_CX_FN bool has_next() const noexcept { return kernel.has_next(); }
  MJZ_CX_FN bool is_empty() const noexcept { return kernel.is_empty(); }
  MJZ_CX_FN uintlen_t size() const noexcept { return kernel.size(); }
  MJZ_CX_FN uintlen_t max_size() const noexcept { return kernel.max_size(); }

  // pops the oldest pending index ( the flag clears BEFORE the engine
  // runs , so a re push inside the drain re queues the index ) .
  MJZ_CX_FN uintlen_t pop_next() noexcept { return kernel.pop_next(); }
};

/* ===== the ssa event bundle use lists ====================================
   THE MODEL : the ssa bundle of the sparse engines ( the phi rows , the
   event rows ) plus the caller 's source lookups . the kernel builds the
   shared tables of the use list discipline ONCE , so every sparse fixpoint
   ( known bits , demanded bits , constant propagation , any later one )
   reuses them instead of rebuilding its own copy :
     - the event ordinals : event_begin [ block ] .. [ block + 1 ] and
       block_of_ordinal [ ordinal ] ( the ( block , event ) pair and the
       ordinal are one translation apart , engines pick whichever they
       walk ) ,
     - block_of_phi [ phi ] ( the block that owns the phi ) ,
     - the re run rows : the flat CSR of event ordinals per source , keyed
       by the caller 's re run source ( the reader source for the forward
       engines , the writer source for the backward one — the caller 's
       key owns every guard , uintlen_t ( -1 ) or past the end never re
       runs ) . a source ' s state moving re runs exactly its row .
   one flat arena per row family — the bump allocator discipline of the
   scc / dominator kernels .                                    */
template <version_t version_v = version_t{}> struct event_use_lists_t {
  std::vector<uintlen_t> event_begin{};
  std::vector<uintlen_t> block_of_ordinal{};
  std::vector<uintlen_t> block_of_phi{};
  std::vector<uintlen_t> re_run_row{};
  std::vector<uintlen_t> re_run_of{};
};

/* the key : re_run_source_of_event ( block , event ) -> the source whose
   growth re runs the event ( uintlen_t ( -1 ) : never ) . the count walk
   and the fill walk query the key the same way the engines do , twice (
   the lookups are the caller 's cheap table reads ) . */
template <version_t version_v = version_t{},
          class Rph = std::span<const uintlen_t>>
MJZ_CX_FN event_use_lists_t<version_v>
    make_event_use_lists(const basic_forest_t<version_v, Rph> &phis_of_block,
                         const auto &events_of_block,
                         uintlen_t total_source_count,
                         auto &&re_run_source_of_event) noexcept
  requires requires(uintlen_t block_index, uintlen_t event_index) {
    {
      re_run_source_of_event(+block_index, +event_index)
    } noexcept -> std::same_as<uintlen_t>;
  }
{
  event_use_lists_t<version_v> lists{};
  const uintlen_t node_count = phis_of_block.node_count();
  const uintlen_t phi_count = phis_of_block.edge_count();
  const auto phi_rows = phis_of_block.index_range();

  uintlen_t total{};
  lists.event_begin.assign(node_count + 1, 0);
  for (uintlen_t block = 0; block < node_count; block++) {
    lists.event_begin[block] = total;
    total += uintlen_t(std::ranges::size(events_of_block[block]));
  }
  lists.event_begin[node_count] = total;
  lists.block_of_ordinal.assign(total, 0);
  lists.block_of_phi.assign(phi_count, uintlen_t(-1));
  {
    uintlen_t ordinal{};
    for (uintlen_t block = 0; block < node_count; block++) {
      for (uintlen_t phi : phi_rows[block])
        lists.block_of_phi[phi] = block;
      const uintlen_t event_count =
          uintlen_t(std::ranges::size(events_of_block[block]));
      for (uintlen_t event_index = 0; event_index < event_count; event_index++)
        lists.block_of_ordinal[ordinal++] = block;
    }
  }

  lists.re_run_row.assign(total_source_count + 1, 0);
  for (uintlen_t block = 0; block < node_count; block++)
    for (uintlen_t event_index = 0;
         event_index < uintlen_t(std::ranges::size(events_of_block[block]));
         event_index++) {
      const uintlen_t source =
          uintlen_t(re_run_source_of_event(+block, +event_index));
      if (source != uintlen_t(-1) && source < total_source_count)
        lists.re_run_row[source + 1]++;
    }
  for (uintlen_t source = 0; source < total_source_count; source++)
    lists.re_run_row[source + 1] += lists.re_run_row[source];
  lists.re_run_of.assign(lists.re_run_row[total_source_count], 0);
  {
    std::vector<uintlen_t> fill(lists.re_run_row.begin(),
                                lists.re_run_row.end() - 1);
    for (uintlen_t block = 0; block < node_count; block++)
      for (uintlen_t event_index = 0;
           event_index < uintlen_t(std::ranges::size(events_of_block[block]));
           event_index++) {
        const uintlen_t source =
            uintlen_t(re_run_source_of_event(+block, +event_index));
        if (source != uintlen_t(-1) && source < total_source_count)
          lists.re_run_of[fill[source]++] =
              lists.event_begin[block] + event_index;
      }
  }
  return lists;
};

/* ===== the phi user rows =================================================
   the flat CSR of phi ids per source : value [ s ] growing re meets every
   phi that carries s as an operand ( a duplicated operand lists the phi
   twice — the extra re meet is a harmless no op ) . the operand rows walk
   the pred arcs of the phi 's block : the seat rides the NORMAL edge
   argument ( the pred-side edge_id_t — index , from = the row 's block ,
   to = the pred block ) , minted O ( 1 ) by the row walk itself . the BI
   arc ( the b6ea8ec ruling ) is for the kernels that HOLD the bijection
   ( both sides ok to give ) ; this one walks the pred rows only , so the
   pred-side arc is the whole identity available at O ( 1 ) . */
template <version_t version_v = version_t{},
          class Rpr = std::span<const uintlen_t>,
          class Rph = std::span<const uintlen_t>>
MJZ_CX_FN pair_t<std::vector<uintlen_t>, std::vector<uintlen_t>>
    make_phi_user_lists(const basic_forest_t<version_v, Rpr> &preds_of_block,
                        const basic_forest_t<version_v, Rph> &phis_of_block,
                        uintlen_t total_source_count,
                        auto &&phi_operand_source_of) noexcept
  requires requires(uintlen_t phi_index, edge_id_t<version_v> pred_arc) {
    {
      phi_operand_source_of(+phi_index, pred_arc)
    } noexcept -> std::same_as<uintlen_t>;
  }
{
  const uintlen_t node_count = preds_of_block.node_count();
  const auto phi_rows = phis_of_block.index_range();
  const auto pred_arcs = preds_of_block.edge_range();

  std::vector<uintlen_t> row(total_source_count + 1, 0);
  for (uintlen_t block = 0; block < node_count; block++)
    for (uintlen_t phi : phi_rows[block])
      for (edge_id_t<version_v> pred_arc : pred_arcs[block]) {
        const uintlen_t operand =
            uintlen_t(phi_operand_source_of(+phi, pred_arc));
        if (operand != uintlen_t(-1) && operand < total_source_count)
          row[operand + 1]++;
      }
  for (uintlen_t source = 0; source < total_source_count; source++)
    row[source + 1] += row[source];
  std::vector<uintlen_t> users(row[total_source_count], 0);
  {
    std::vector<uintlen_t> fill(row.begin(), row.end() - 1);
    for (uintlen_t block = 0; block < node_count; block++)
      for (uintlen_t phi : phi_rows[block])
        for (edge_id_t<version_v> pred_arc : pred_arcs[block]) {
          const uintlen_t operand =
              uintlen_t(phi_operand_source_of(+phi, pred_arc));
          if (operand != uintlen_t(-1) && operand < total_source_count)
            users[fill[operand]++] = phi;
        }
  }
  return pair_t{std::move(row), std::move(users)};
};
}; // namespace mjz::graph_ns::opt_ns
#endif // MJZ_SRC_OPT_use_lists_FILE_
