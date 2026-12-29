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

// the s42 round of the graph fuzz campaign .
// part of the split of the graph_fuzz monolith ( session 10 ) ;
// a proper standalone header since the independence round : the
// section carries its own includes ( the shared fuzz harness and
// the std headers it uses ) ; ../graph_fuzz.hpp still pulls every
// section in the monolith order .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_use_lists_s42_use_lists_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_use_lists_s42_use_lists_FILE_

#include "../../../ssa_phi_info.hpp"
#include "../fuzz_common.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s42_use_lists(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  MJZ_MAYBE_UNUSED const uintlen_t n = st.n;
  MJZ_MAYBE_UNUSED const uintlen_t first_entry = st.first_entry;
  MJZ_MAYBE_UNUSED auto &ref = st.ref;
  MJZ_MAYBE_UNUSED auto &rr = st.rr;
  std::printf("  [s42]\n");
  {
    // 42. the use lists round : make_event_use_lists and
    //     make_phi_user_lists against the brute CSR — the event begin
    //     prefix , the block_of_ordinal / block_of_phi maps , the re-run
    //     rows with the -1 / out-of-range guards , and the phi user rows
    //     with the duplicated operands .
    {
      const uintlen_t un = uintlen_t(2 + g_div.mod(rng(), 10, seed));
      const uintlen_t phi_total = uintlen_t(1 + g_div.mod(rng(), un * 2, seed));
      // the phi ids are a dense partition : every id 0..phi_total-1 sits in
      // exactly one block row
      std::vector<uintlen_t> phi_ids(phi_total);
      for (uintlen_t i = 0; i < phi_total; ++i)
        phi_ids[i] = i;
      for (uintlen_t i = 0; i + 1 < phi_total; ++i) {
        const uintlen_t j =
            uintlen_t(i + g_div.mod(rng(), phi_total - i, seed));
        std::swap(phi_ids[i], phi_ids[j]);
      }
      std::vector<std::vector<uintlen_t>> phi_rows(un);
      for (uintlen_t i = 0; i < phi_total; ++i)
        phi_rows[uintlen_t(g_div.mod(rng(), un, seed))].push_back(phi_ids[i]);
      const auto phis_f = make_basic_forest<pi_version_v>(phi_rows);
      std::vector<std::vector<uintlen_t>> events_of_block(un);
      for (uintlen_t b = 0; b < un; ++b)
        events_of_block[b].resize(size_t(g_div.mod(rng(), 5, seed)));
      const uintlen_t src_total = uintlen_t(1 + g_div.mod(rng(), 8, seed));
      // the pseudo random re-run key : -1 , in range and past the end
      auto rerun_of = [&](uintlen_t b, uintlen_t e) noexcept -> uintlen_t {
        const uint64_t h = (uint64_t(b) * 2654435761ull) ^
                           (uint64_t(e) * 40503ull) ^ (seed * 97ull);
        return uintlen_t(h % uint64_t(src_total + 4) - 1ull);
      };
      const auto lists = make_event_use_lists<pi_version_v>(
          phis_f, events_of_block, src_total,
          [&](uintlen_t b, uintlen_t e) noexcept { return rerun_of(b, e); });
      // the brute
      std::vector<uintlen_t> want_begin(un + 1, 0);
      {
        uintlen_t acc{};
        for (uintlen_t b = 0; b < un; ++b) {
          want_begin[b] = acc;
          acc += uintlen_t(events_of_block[b].size());
        }
        want_begin[un] = acc;
      }
      const uintlen_t total = want_begin[un];
      // the canonical forest form : the events forest 's nodes_index IS
      // the begins ( no sentinel ) , its edges the identity ordinals .
      {
        std::vector<uintlen_t> want_nodes(want_begin.begin(),
                                          want_begin.end() - 1);
        std::vector<uintlen_t> want_ordinals(total);
        for (uintlen_t o = 0; o < total; ++o)
          want_ordinals[size_t(o)] = o;
        if (lists.events_of_block.nodes_index != want_nodes ||
            lists.events_of_block.edges != want_ordinals)
          fail("use-list-event-forest", seed);
      }
      // block_of_ordinal IS the events forest 's make_source_of_edges
      {
        const auto got_ordinal_block =
            lists.events_of_block.make_source_of_edges();
        for (uintlen_t o = 0; o < total; ++o) {
          uintlen_t want_block = 0;
          while (want_block + 1 < un && want_begin[want_block + 1] <= o)
            want_block++;
          if (got_ordinal_block[size_t(o)] != want_block)
            fail("use-list-ordinal", seed);
        }
      }
      // block_of_phi IS the caller 's own phis forest 's
      // make_source_of_edges ( the canonicalized face -- the struct no
      // longer carries it ) , keyed by the phi 's CSR edge id
      {
        const auto got_phi_block = phis_f.make_source_of_edges();
        std::vector<uintlen_t> phi_begin(un + 1, 0);
        {
          uintlen_t acc{};
          for (uintlen_t b = 0; b < un; ++b) {
            phi_begin[b] = acc;
            acc += uintlen_t(phi_rows[b].size());
          }
          phi_begin[un] = acc;
        }
        for (uintlen_t k = 0; k < phi_total; ++k) {
          uintlen_t want_block = 0;
          while (want_block + 1 < un && phi_begin[want_block + 1] <= k)
            want_block++;
          if (got_phi_block[size_t(k)] != want_block)
            fail("use-list-phi-block", seed);
        }
      }
      {
        std::vector<uintlen_t> want_row(src_total + 1, 0);
        for (uintlen_t b = 0; b < un; ++b)
          for (uintlen_t e = 0; e < uintlen_t(events_of_block[b].size()); ++e) {
            const uintlen_t s = rerun_of(b, e);
            if (s != uintlen_t(-1) && s < src_total)
              want_row[s + 1]++;
          }
        for (uintlen_t s = 0; s < src_total; ++s)
          want_row[s + 1] += want_row[s];
        std::vector<uintlen_t> want_of(want_row[src_total], 0);
        std::vector<uintlen_t> fill(want_row.begin(), want_row.end() - 1);
        for (uintlen_t o = 0; o < total; ++o) {
          uintlen_t block = 0;
          while (block + 1 < un && want_begin[block + 1] <= o)
            block++;
          const uintlen_t s = rerun_of(block, o - want_begin[block]);
          if (s != uintlen_t(-1) && s < src_total)
            want_of[size_t(fill[s]++)] = o;
        }
        // the re-run forest : nodes_index IS the row ( no sentinel ) ,
        // edges IS the of-array .
        std::vector<uintlen_t> want_rr_nodes(want_row.begin(),
                                             want_row.end() - 1);
        if (lists.re_runs_of_source.nodes_index != want_rr_nodes ||
            lists.re_runs_of_source.edges != want_of)
          fail("use-list-rerun-forest", seed);
      }
      g_checks++;
      // the phi user lists
      std::vector<std::vector<uintlen_t>> pred_rows(un);
      for (uintlen_t b = 0; b < un; ++b) {
        const uintlen_t pc = uintlen_t(g_div.mod(rng(), 4, seed));
        for (uintlen_t k = 0; k < pc; ++k)
          pred_rows[b].push_back(uintlen_t(g_div.mod(rng(), un, seed)));
      }
      const auto preds_f = make_basic_forest<pi_version_v>(pred_rows);
      auto operand_of = [&](uintlen_t phi, uintlen_t pe) noexcept -> uintlen_t {
        const uint64_t h = (uint64_t(phi) * 2246822519ull) ^
                           (uint64_t(pe) * 668265263ull) ^ (seed * 131ull);
        return uintlen_t(h % uint64_t(src_total + 4) - 1ull);
      };
      // THE GRAPH-LEVEL FACE ( ssa_phi_info.hpp ) : the phi arrives as
      // its edge_id_t -- .index IS the global phi id .
      const auto phi_users = make_phi_user_of_source<pi_version_v>(
          preds_f, phis_f, src_total,
          [&](edge_id_t<pi_version_v> phi,
              edge_id_t<pi_version_v> pred_arc) noexcept {
            return operand_of(phi.index, pred_arc.index);
          });
      // the callback receives the GLOBAL phi / pred edge ids ( the CSR
      // positions ) , not the row contents
      std::vector<uintlen_t> want_prow(src_total + 1, 0);
      for (uintlen_t b = 0; b < un; ++b)
        for (uintlen_t phi : phis_f.index_range()[b])
          for (uintlen_t pe : preds_f.index_range()[b]) {
            const uintlen_t op = operand_of(phi, pe);
            if (op != uintlen_t(-1) && op < src_total)
              want_prow[op + 1]++;
          }
      for (uintlen_t s = 0; s < src_total; ++s)
        want_prow[s + 1] += want_prow[s];
      std::vector<uintlen_t> want_pusers(want_prow[src_total], 0);
      {
        std::vector<uintlen_t> fill(want_prow.begin(), want_prow.end() - 1);
        for (uintlen_t b = 0; b < un; ++b)
          for (uintlen_t phi : phis_f.index_range()[b])
            for (uintlen_t pe : preds_f.index_range()[b]) {
              const uintlen_t op = operand_of(phi, pe);
              if (op != uintlen_t(-1) && op < src_total)
                want_pusers[size_t(fill[op]++)] = phi;
            }
      }
      // the canonical forest form : nodes_index IS the row ( no
      // sentinel ) , edges IS the users array .
      {
        std::vector<uintlen_t> want_pu_nodes(want_prow.begin(),
                                             want_prow.end() - 1);
        if (phi_users.nodes_index != want_pu_nodes ||
            phi_users.edges != want_pusers)
          fail("phi-users-forest", seed);
      }
      g_checks++;
    }
    {
      // 42b. the dedup worklist round : dedup_worklist_t against the
      //     std::set + std::deque brute — the push return ( newly queued
      //     vs already pending ) , the FIFO drain order , the flag
      //     clearing BEFORE the pop returns ( a re push mid drain re
      //     queues the popped id ) and has_next against the pending set .
      const uintlen_t wn = uintlen_t(2 + g_div.mod(rng(), 12, seed));
      const uintlen_t rounds = uintlen_t(4 + g_div.mod(rng(), 8, seed));
      dedup_worklist_t<pi_version_v> wl{wn};
      std::set<uintlen_t> model_pending{};
      std::deque<uintlen_t> model_order{};
      for (uintlen_t round = 0; round < rounds; round++) {
        // the push batch : the return must say whether the id was pending
        const uintlen_t batch = uintlen_t(1 + g_div.mod(rng(), 9, seed));
        for (uintlen_t k = 0; k < batch; k++) {
          const uintlen_t id = uintlen_t(g_div.mod(rng(), wn, seed));
          const bool want_new = !model_pending.count(id);
          if (wl.push(id) != want_new)
            fail("dedup-worklist-push", seed);
          if (want_new) {
            model_pending.insert(id);
            model_order.push_back(id);
          }
        }
        if (wl.has_next() != !model_pending.empty())
          fail("dedup-worklist-has-next", seed);
        // the drain : FIFO order , the flag clears before the pop returns
        // ( a random re push of the just popped id must re queue it )
        while (wl.has_next()) {
          if (model_order.empty())
            fail("dedup-worklist-extra-pop", seed);
          const uintlen_t want = model_order.front();
          model_order.pop_front();
          model_pending.erase(want);
          const uintlen_t got = wl.pop_next();
          if (got != want)
            fail("dedup-worklist-order", seed);
          // the mid drain re push ( sometimes the popped id itself )
          if (g_div.mod(rng(), 3, seed)) {
            const uintlen_t id = (g_div.mod(rng(), 4, seed))
                                     ? uintlen_t(g_div.mod(rng(), wn, seed))
                                     : want;
            if (wl.push(id)) {
              if (model_pending.count(id))
                fail("dedup-worklist-repush", seed);
              model_pending.insert(id);
              model_order.push_back(id);
            } else if (!model_pending.count(id)) {
              fail("dedup-worklist-repush-dup", seed);
            }
          }
        }
        if (!model_order.empty() || !model_pending.empty())
          fail("dedup-worklist-drain-tail", seed);
        g_checks++;
      }
    }
    {
      // 42c. the kernel round : basic_dedup_worklist_t itself ( the
      //     single store dedup_worklist_t rides ) against the same brute ,
      //     with the id space kept tiny and the ops interleaved so the
      //     ring wraps many times over its life — the payload write must
      //     be an overwrite , a recycled slot 's stale entry must never
      //     leak into the drain . the size / is_empty / max_size face
      //     rides the same checks .
      const uintlen_t kn = uintlen_t(2 + g_div.mod(rng(), 5, seed));
      const uintlen_t steps = uintlen_t(16 + g_div.mod(rng(), 48, seed));
      basic_dedup_worklist_t<pi_version_v, std::vector<uintlen_t>> kwl{
          .data = std::vector<uintlen_t>(kn, 0)};
      std::set<uintlen_t> model_pending{};
      std::deque<uintlen_t> model_order{};
      for (uintlen_t step = 0; step < steps; step++) {
        if (g_div.mod(rng(), 2, seed)) {
          const uintlen_t id = uintlen_t(g_div.mod(rng(), kn, seed));
          const bool want_new = !model_pending.count(id);
          if (kwl.push(id) != want_new)
            fail("dedup-kernel-push", seed);
          if (want_new) {
            model_pending.insert(id);
            model_order.push_back(id);
          }
        } else if (kwl.has_next()) {
          if (kwl.size() != model_pending.size())
            fail("dedup-kernel-size", seed);
          const uintlen_t want = model_order.front();
          model_order.pop_front();
          model_pending.erase(want);
          if (kwl.pop_next() != want)
            fail("dedup-kernel-order", seed);
        }
        if (kwl.has_next() != !model_pending.empty())
          fail("dedup-kernel-has-next", seed);
        if (kwl.is_empty() == kwl.has_next())
          fail("dedup-kernel-empty", seed);
      }
      while (kwl.has_next()) {
        if (model_order.empty())
          fail("dedup-kernel-extra-pop", seed);
        const uintlen_t want = model_order.front();
        model_order.pop_front();
        model_pending.erase(want);
        if (kwl.pop_next() != want)
          fail("dedup-kernel-drain", seed);
      }
      if (!model_order.empty() || !model_pending.empty())
        fail("dedup-kernel-drain-tail", seed);
      if (kwl.max_size() != kn)
        fail("dedup-kernel-max-size", seed);
      g_checks++;
    }
    {
      // 42d. the once worklist round : basic_once_worklist_t ( the
      //     never-clearing flag face , upstream 06e3d7b 's new
      //     kernel ) against the brute -- the push return ( seen ids
      //     return false FOREVER , the popped id included : the flag
      //     never clears , the once discipline ) , the FIFO drain
      //     order ( each pushed id exactly once ) , the size /
      //     is_empty / is_full / has_next faces , is_full == every
      //     id seen . the ids share the words with their own flags :
      //     the payload of push # k rides word k ' s high bits while
      //     word k ' s low bit stays id k 's flag -- the drain must
      //     strip the flag bit , never leak it into an id .
      const uintlen_t on = uintlen_t(2 + g_div.mod(rng(), 10, seed));
      basic_once_worklist_t<pi_version_v, std::vector<uintlen_t>> owl{
          .data = std::vector<uintlen_t>(on, 0)};
      std::vector<bool> seen(on, false);
      std::deque<uintlen_t> model_order{};
      uintlen_t pushed{};
      const uintlen_t steps = uintlen_t(8 + g_div.mod(rng(), 40, seed));
      for (uintlen_t step = 0; step < steps; step++) {
        if (g_div.mod(rng(), 3, seed)) {
          // the push face : a seen id returns false forever ( the
          // popped ones too ) , an unseen one enqueues in order
          const uintlen_t id = uintlen_t(g_div.mod(rng(), on, seed));
          const bool want_new = !seen[id];
          if (owl.push(id) != want_new)
            fail("once-worklist-push", seed);
          if (want_new) {
            seen[id] = true;
            model_order.push_back(id);
            pushed++;
          }
        } else if (owl.has_next()) {
          // the drain : FIFO , each pushed id exactly once
          const uintlen_t want = model_order.front();
          model_order.pop_front();
          if (owl.pop_next() != want)
            fail("once-worklist-order", seed);
          // a re push of the just popped id must return false : the
          // flag survived the pop ( the once discipline )
          if (owl.push(want))
            fail("once-worklist-repush", seed);
        }
        if (owl.size() != model_order.size())
          fail("once-worklist-size", seed);
        if (owl.is_empty() != model_order.empty())
          fail("once-worklist-empty", seed);
        if (owl.has_next() != !model_order.empty())
          fail("once-worklist-has-next", seed);
        if (owl.is_full() != (pushed == on))
          fail("once-worklist-full", seed);
      }
      while (owl.has_next()) {
        const uintlen_t want = model_order.front();
        model_order.pop_front();
        if (owl.pop_next() != want)
          fail("once-worklist-drain", seed);
      }
      if (!model_order.empty())
        fail("once-worklist-drain-tail", seed);
      g_checks++;
    }
  }
}

} // namespace fuzz_ns
} // namespace graph_fuzz_detail_ns
} // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : a TU per fuzz
// file , every main = int run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv)
// with _ being / . the cmake wrapper ( the generated tus/<slug>.cpp )
// calls this face ; the driver rides fuzz_seat_main.hpp . the
// monolith graph_fuzz.hpp keeps the byte-identical campaign .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_fuzz_use_lists_s42_use_lists(int argc, char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s42_use_lists",
      [](fn::fuzz_state_t &st) { fn::s42_use_lists(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
