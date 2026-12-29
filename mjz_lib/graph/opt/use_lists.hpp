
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
template <version_t version_v = version_t{}>
using dedup_worklist_t = dedup_queue_worklist_t<version_v>;

/* ===== the ssa event bundle use lists ====================================
   THE MODEL : the ssa bundle of the sparse engines ( the phi rows , the
   event rows ) plus the caller 's source lookups . the kernel builds the
   shared tables of the use list discipline ONCE , so every sparse fixpoint
   ( known bits , demanded bits , constant propagation , any later one )
   reuses them instead of rebuilding its own copy .
   THE CANONICAL CSR FORM ( the author 's ask : every CSR of index
   structure outside csr.hpp rides basic_forest_t ) :
     - events_of_block : the forest over blocks whose rows are the event
       ordinals ( the identity payload -- an event 's flat CSR position
       IS its ordinal ) . the old event_begin IS its nodes_index ( the
       no-sentinel form : a row 's end is the next row 's begin , the
       last row ends at edge_count ( ) ) , the old block_of_ordinal IS
       its make_source_of_edges ( ) ;
     - the old block_of_phi is GONE : it IS the caller 's own
       phis_of_block . make_source_of_edges ( ) ( the author 's TODO ,
       paid ) ;
     - re_runs_of_source : the forest over the re run sources whose rows
       are the event ordinals ( the reader source for the forward
       engines , the writer source for the backward one -- the caller 's
       key owns every guard , uintlen_t ( -1 ) or past the end never re
       runs ) . the old re_run_row IS its nodes_index , the old re_run_of
       IS its edges . a source ' s state moving re runs exactly its row .
   one flat arena per row family -- the bump allocator discipline of the
   scc / dominator kernels .                                    */
template <version_t version_v = version_t{}> struct event_use_lists_t {
  // the events forest : rows = the per-block event ordinals ( identity )
  traversal_result_t<version_v> events_of_block{};
  // the re-run forest : rows = the event ordinals per re-run source
  traversal_result_t<version_v> re_runs_of_source{};
};

// TODO :  make it use make_new_source_of_event style of things ,and dont handwrite CSR inv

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
  auto &events = lists.events_of_block;

  // the events forest : the count prefix ( the no-sentinel nodes_index ,
  // the +1 scratch hosts the prefix then shrinks ) + the identity
  // ordinals .
  events.nodes_index.assign(node_count, 0);
  uintlen_t total{};
  for (uintlen_t block = 0; block < node_count; block++) {
    events.nodes_index[block] = total;
    total += uintlen_t(std::ranges::size(events_of_block[block]));
  }
  events.edges.resize(total);
  for (uintlen_t ordinal = 0; ordinal < total; ordinal++)
    events.edges[ordinal] = ordinal;

  // the re-run forest : the same two-pass count / fill over the key .
  auto &re_runs = lists.re_runs_of_source;
  std::vector<uintlen_t> row(total_source_count + 1, 0);
  for (uintlen_t block = 0; block < node_count; block++)
    for (uintlen_t event_index = 0;
         event_index < uintlen_t(std::ranges::size(events_of_block[block]));
         event_index++) {
      const uintlen_t source =
          uintlen_t(re_run_source_of_event(+block, +event_index));
      if (source != uintlen_t(-1) && source < total_source_count)
        row[source + 1]++;
    }
  for (uintlen_t source = 0; source < total_source_count; source++)
    row[source + 1] += row[source];
  re_runs.nodes_index.assign(row.begin(), row.end() - 1);
  re_runs.edges.resize(row[total_source_count]);
  {
    std::vector<uintlen_t> fill(row.begin(), row.end() - 1);
    for (uintlen_t block = 0; block < node_count; block++)
      for (uintlen_t event_index = 0;
           event_index < uintlen_t(std::ranges::size(events_of_block[block]));
           event_index++) {
        const uintlen_t source =
            uintlen_t(re_run_source_of_event(+block, +event_index));
        if (source != uintlen_t(-1) && source < total_source_count)
          re_runs.edges[fill[source]++] =
              events.nodes_index[block] + event_index;
      }
  }
  return lists;
};

}; // namespace mjz::graph_ns::opt_ns
#endif // MJZ_SRC_OPT_use_lists_FILE_
