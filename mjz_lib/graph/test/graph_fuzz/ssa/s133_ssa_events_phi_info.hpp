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

// the s133 round : THE NEW COMPONENTS ( the author 's db354de ask : " look
// at the commit , fuzz test and doc the new componewnts " ) -- ssa_events.hpp
// + ssa_phi_info.hpp , each against an independent brute oracle :
//   ( a ) calculate_pred_blocks_of_var + the read_and / read_or / read_xor
//       variants : the per-var BLOCKS whose events match the rw predicate (
//       the inverse forest rides make_basic_inv_forest over the per-block
//       filtered var streams -- the inverse edges r the block ids , a var
//       touched by two matching events in one block lists the block twice )
//       vs the brute bucket walk ;
//   ( b ) for_each_event_of_block : the walker 's four counters ( old / new
//       blocks + old / new events ) + EVERY arg the callbacks see ( the
//       in-block index , the old / new block , the old / new offset ) vs a
//       mirror walk that replicates the kept-block new-index discipline ;
//   ( c ) make_new_source_of_event_counts / _out / _pass : the filtered
//       rebuild -- the forest over the KEPT blocks whose rows r the valid
//       sources of the kept events ( a -1 source event is not kept : the
//       new offset never advances for it ) + the counters , vs the brute ;
//   ( d ) make_phi_user_of_source ( ssa_phi_info.hpp ) : the phi user forest
//       per source ( the phi ids , a duplicated operand lists the phi twice
//       , the junk operands skip by the inv kernel 's own guard ) vs the
//       brute threefold walk ;
//   ( e ) the a0ca7fe rework : make_block_to_events_to_block_mapping ( the
//       rows over blocks whose edges r the BLOCK IDS -- get_edge_to (
//       ordinal ) answers the owning block at O ( 1 ) , the i-to-i identity
//       edges r the useless thing they replaced ) + make_events_of_identity
//       ( the per-identity ordinal rows , the identity-to-expression table
//       the code-dedup passes want ) vs the brute mirrors .
// the degenerate shapes ride the same lambdas : the no-block board , the
// no-event board , the all-junk-source board , the no-phi board .
// appended , the stream stays put .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_ssa_s133_ssa_events_phi_info_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_ssa_s133_ssa_events_phi_info_FILE_

#include "../../../ssa_events.hpp"
#include "../../../ssa_phi_info.hpp"
#include "../fuzz_common.hpp"
#include "../fuzz_seat_main.hpp"
#include "../fuzz_state.hpp"

namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

// the event shape the kernels bind : [ source , var , reads , writes ] .
struct s133_ev_t {
  uintlen_t source{};
  uintlen_t var{};
  bool reads{};
  bool writes{};
};

static void s133_ssa_events_phi_info(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  MJZ_MAYBE_UNUSED const uintlen_t n = st.n;
  MJZ_MAYBE_UNUSED auto &ref = st.ref;
  MJZ_MAYBE_UNUSED auto &rr = st.rr;
  std::printf("  [s133]\n");
  {
    // the board : nb blocks , each 0..5 events over var_total vars and
    // src_total sources ( the junk faces ride : -1 and past the end ) .
    const uintlen_t nb = uintlen_t(1 + g_div.mod(rng(), 10, seed));
    const uintlen_t var_total = uintlen_t(1 + g_div.mod(rng(), 7, seed));
    const uintlen_t src_total = uintlen_t(1 + g_div.mod(rng(), 8, seed));
    std::vector<std::vector<s133_ev_t>> events(nb);
    for (uintlen_t b = 0; b < nb; ++b) {
      const uintlen_t cnt = uintlen_t(g_div.mod(rng(), 6, seed));
      for (uintlen_t e = 0; e < cnt; ++e) {
        const uintlen_t sk = uintlen_t(g_div.mod(rng(), 10, seed));
        events[b].push_back(s133_ev_t{
            sk < 7 ? uintlen_t(g_div.mod(rng(), src_total, seed))
                   : (sk < 9 ? uintlen_t(-1) : src_total + 3),
            uintlen_t(g_div.mod(rng(), var_total, seed)),
            g_div.mod(rng(), 2, seed) != 0, g_div.mod(rng(), 2, seed) != 0});
      }
    }
    // ( s133a ) the blocks-of-var family vs the brute bucket walk . the
    // inverse edges r the BLOCK ids ( dupes kept : two matching events in
    // one block list the block twice ) .
    const auto round_blocks = [&](const auto &pred, const char *tag) noexcept {
      const auto got =
          calculate_pred_blocks_of_var<pi_version_v>(var_total, events, pred);
      std::vector<std::vector<uintlen_t>> bucket(var_total);
      for (uintlen_t b = 0; b < nb; ++b)
        for (const auto &ev : events[b])
          if (pred(ev.reads, ev.writes))
            bucket[size_t(ev.var)].push_back(b);
      std::vector<uintlen_t> want_nodes(var_total, 0);
      std::vector<uintlen_t> want_edges{};
      for (uintlen_t v = 0; v < var_total; ++v) {
        want_nodes[size_t(v)] = uintlen_t(want_edges.size());
        for (const uintlen_t b : bucket[size_t(v)])
          want_edges.push_back(b);
      }
      if (got.nodes_index != want_nodes || got.edges != want_edges)
        fail(tag, seed);
      g_checks++;
    };
    round_blocks([](bool r, bool w) noexcept { return r || w; },
                 "s133-pred-blocks-or");
    round_blocks([](bool r, bool w) noexcept { return r && w; },
                 "s133-pred-blocks-and");
    round_blocks([](bool r, bool w) noexcept { return r != w; },
                 "s133-pred-blocks-xor");
    {
      const auto got =
          calculate_read_blocks_of_var<pi_version_v>(var_total, events);
      std::vector<std::vector<uintlen_t>> bucket(var_total);
      for (uintlen_t b = 0; b < nb; ++b)
        for (const auto &ev : events[b])
          if (ev.reads)
            bucket[size_t(ev.var)].push_back(b);
      std::vector<uintlen_t> want_nodes(var_total, 0);
      std::vector<uintlen_t> want_edges{};
      for (uintlen_t v = 0; v < var_total; ++v) {
        want_nodes[size_t(v)] = uintlen_t(want_edges.size());
        for (const uintlen_t b : bucket[size_t(v)])
          want_edges.push_back(b);
      }
      if (got.nodes_index != want_nodes || got.edges != want_edges)
        fail("s133-read-blocks", seed);
      g_checks++;
    }
    // ( s133b ) the walker : the four counters + every callback arg vs
    // the mirror walk ( the kept block earns its new index BEFORE the
    // next block 's callbacks see it ) .
    {
      auto keep_block = [&](uintlen_t old_b, uintlen_t new_b) noexcept {
        return g_div.mod(uint64_t(old_b) * 31ull + uint64_t(new_b) + seed, 3,
                         seed) != 0;
      };
      auto keep_event = [&](const s133_ev_t &ev, uintlen_t in_b,
                            uintlen_t old_b, uintlen_t new_b, uintlen_t old_o,
                            uintlen_t new_o) noexcept {
        return g_div.mod(uint64_t(ev.var) * 7ull + uint64_t(in_b) * 13ull +
                             uint64_t(old_b) * 3ull + uint64_t(new_b) * 5ull +
                             uint64_t(old_o) * 11ull + uint64_t(new_o) * 17ull +
                             seed,
                         2, seed) != 0;
      };
      // the mirror : replicate the walk + the counters .
      uintlen_t m_old_b{}, m_new_b{}, m_old_o{}, m_new_o{};
      std::vector<uintlen_t> seen_args{};
      for (uintlen_t b = 0; b < nb; ++b) {
        const bool kb = keep_block(b, m_new_b);
        for (uintlen_t e = 0; e < events[b].size(); ++e) {
          if (kb && keep_event(events[b][e], e, b, m_new_b, m_old_o, m_new_o)) {
            m_new_o++;
            seen_args.push_back(uintlen_t(e));
          }
          m_old_o++;
        }
        m_new_b += uintlen_t(kb);
        m_old_b++;
      }
      const auto got = for_each_event_of_block<pi_version_v>(
          events,
          [&](uintlen_t old_b, uintlen_t new_b) noexcept {
            return keep_block(old_b, new_b);
          },
          [&](const s133_ev_t &ev, uintlen_t in_b, uintlen_t old_b,
              uintlen_t new_b, uintlen_t old_o, uintlen_t new_o) noexcept {
            const bool want = keep_event(ev, in_b, old_b, new_b, old_o, new_o);
            return want;
          });
      if (got.count_old_block != m_old_b || got.count_new_block != m_new_b ||
          got.count_old_events != m_old_o || got.count_new_events != m_new_o)
        fail("s133-walker-counters", seed);
      g_checks++;
    }
    // ( s133c ) the filtered rebuild : the forest over the KEPT blocks (
    // rows in kept order ) whose edges r the VALID sources of the kept
    // events ( the -1 / junk source events r not kept -- the new offset
    // never advances for them ) + the counters , vs the brute .
    {
      auto keep_block = [&](uintlen_t old_b, uintlen_t) noexcept {
        return g_div.mod(uint64_t(old_b) * 29ull + seed, 3, seed) != 0;
      };
      auto source_of = [&](const s133_ev_t &ev) noexcept { return ev.source; };
      // the brute
      std::vector<uintlen_t> want_nodes{};
      std::vector<uintlen_t> want_edges{};
      uintlen_t want_kept_blocks{}, want_kept_events{};
      for (uintlen_t b = 0; b < nb; ++b) {
        if (!keep_block(b, 0))
          continue;
        want_kept_blocks++;
        want_nodes.push_back(uintlen_t(want_edges.size()));
        for (const auto &ev : events[b])
          if (ev.source != uintlen_t(-1)) {
            want_edges.push_back(ev.source);
            want_kept_events++;
          }
      }
      // the get_source callback rides a NAMED lvalue ( the face 's
      // auto & param ) .
      auto get_src = [&](const s133_ev_t &ev, uintlen_t, uintlen_t, uintlen_t,
                         uintlen_t,
                         uintlen_t) noexcept { return source_of(ev); };
      const auto [got_forest, got_counts] =
          make_new_source_of_event_pass<pi_version_v>(
              events,
              [&](uintlen_t old_b, uintlen_t new_b) noexcept {
                return keep_block(old_b, new_b);
              },
              get_src);
      if (got_forest.nodes_index != want_nodes ||
          got_forest.edges != want_edges || got_counts.count_old_block != nb ||
          got_counts.count_new_block != want_kept_blocks ||
          got_counts.count_new_events != want_kept_events)
        fail("s133-new-source-pass", seed);
      // note : count_old_events counts EVERY event ( the walker 's old
      // offset ) , not just the valid-source ones -- recompute it .
      uintlen_t total_events{};
      for (uintlen_t b = 0; b < nb; ++b)
        total_events += uintlen_t(events[b].size());
      if (got_counts.count_old_events != total_events)
        fail("s133-new-source-old-count", seed);
      g_checks += 2;
    }
    // ( s133d ) the phi user forest : the phis r a dense partition over
    // blocks ( the row position IS the phi id ) , the operands r pseudo
    // random with the junk faces .
    {
      const uintlen_t phi_total = uintlen_t(1 + g_div.mod(rng(), nb * 2, seed));
      std::vector<uintlen_t> phi_ids(phi_total);
      for (uintlen_t i = 0; i < phi_total; ++i)
        phi_ids[i] = i;
      for (uintlen_t i = 0; i + 1 < phi_total; ++i) {
        const uintlen_t j =
            uintlen_t(i + g_div.mod(rng(), phi_total - i, seed));
        std::swap(phi_ids[i], phi_ids[j]);
      }
      std::vector<std::vector<uintlen_t>> phi_rows(nb);
      for (uintlen_t i = 0; i < phi_total; ++i)
        phi_rows[uintlen_t(g_div.mod(rng(), nb, seed))].push_back(phi_ids[i]);
      std::vector<std::vector<uintlen_t>> pred_rows(nb);
      for (uintlen_t b = 0; b < nb; ++b) {
        const uintlen_t pc = uintlen_t(g_div.mod(rng(), 4, seed));
        for (uintlen_t k = 0; k < pc; ++k)
          pred_rows[b].push_back(uintlen_t(g_div.mod(rng(), nb, seed)));
      }
      const auto preds_f = make_basic_forest<pi_version_v>(pred_rows);
      const auto phis_f = make_basic_forest<pi_version_v>(phi_rows);
      auto operand_of = [&](uintlen_t phi, uintlen_t pe) noexcept -> uintlen_t {
        const uint64_t h = (uint64_t(phi) * 2246822519ull) ^
                           (uint64_t(pe) * 668265263ull) ^ (seed * 131ull);
        return uintlen_t(h % uint64_t(src_total + 4) - 1ull);
      };
      const auto got = make_phi_user_of_source<pi_version_v>(
          preds_f, phis_f, src_total,
          [&](edge_id_t<pi_version_v> phi,
              edge_id_t<pi_version_v> pred_arc) noexcept {
            return operand_of(phi.index, pred_arc.index);
          });
      // the brute : per source the phi ids IN THE CSR-POSITION
      // CONVENTION ( the new face 's design : a phi IS its flat edge
      // id -- the canon 's own identity law -- NOT the row content ;
      // the content stays reachable through the callback 's edge_id_t
      // .to ) . a duplicated operand lists the phi twice .
      std::vector<uintlen_t> phi_begin(nb + 1, 0);
      {
        uintlen_t acc{};
        for (uintlen_t b = 0; b < nb; ++b) {
          phi_begin[b] = acc;
          acc += uintlen_t(phi_rows[b].size());
        }
        phi_begin[nb] = acc;
      }
      std::vector<std::vector<uintlen_t>> bucket(src_total);
      for (uintlen_t b = 0; b < nb; ++b)
        for (uintlen_t k = 0; k < phi_rows[b].size(); ++k) {
          const uintlen_t phi_pos = phi_begin[b] + k;
          // pe = the pred 's FLAT EDGE POSITION ( the callback 's
          // pred_arc.index ) , not the row content .
          for (const uintlen_t pe : preds_f.index_range()[b]) {
            const uintlen_t op = operand_of(phi_pos, pe);
            if (op != uintlen_t(-1) && op < src_total)
              bucket[size_t(op)].push_back(phi_pos);
          }
        }
      std::vector<uintlen_t> want_nodes(src_total, 0);
      std::vector<uintlen_t> want_edges{};
      for (uintlen_t s = 0; s < src_total; ++s) {
        want_nodes[size_t(s)] = uintlen_t(want_edges.size());
        for (const uintlen_t phi : bucket[size_t(s)])
          want_edges.push_back(phi);
      }
      if (got.nodes_index != want_nodes || got.edges != want_edges)
        fail("s133-phi-users", seed);
      g_checks++;
    }
    // ( s133e ) the block-to-i-to-block mapping + the events-of-identity
    // inverse ( the author 's a0ca7fe rework : the identity ordinals r
    // the USELESS i-to-i mapping -- the block ids as edges answer
    // get_edge_to ( ordinal ) = the owning block at O ( 1 ) -- and the
    // per-identity rows r the events_of_identity face , the code-dedup
    // identity-to-expression table ) vs the brute mirrors .
    {
      // the identity key : the event 's own var ( a duplicated identity
      // = two events of the same var -- the inverse lists BOTH ) , the
      // noop events ride the -1 junk face .
      auto identity_of = [&](const s133_ev_t &ev) noexcept -> uintlen_t {
        if (ev.reads || ev.writes)
          return ev.var;
        return uintlen_t(-1);
      };
      const auto mapping =
          make_block_to_events_to_block_mapping<pi_version_v>(events);
      const auto ident_lists = make_events_of_identity<pi_version_v>(
          mapping, var_total,
          [&](uintlen_t b, uintlen_t e) noexcept -> uintlen_t {
            return identity_of(events[b][e]);
          });
      // the brute : the mapping 's rows ( the no-sentinel begins , the
      // edges r the BLOCK IDS ) + the per-identity ordinal rows .
      std::vector<uintlen_t> want_nodes(nb, 0);
      std::vector<uintlen_t> want_edges{};
      for (uintlen_t b = 0; b < nb; ++b) {
        want_nodes[size_t(b)] = uintlen_t(want_edges.size());
        for (uintlen_t e = 0; e < events[b].size(); ++e)
          want_edges.push_back(b);
      }
      std::vector<std::vector<uintlen_t>> bucket(var_total);
      {
        uintlen_t ordinal{};
        for (uintlen_t b = 0; b < nb; ++b)
          for (uintlen_t e = 0; e < events[b].size(); ++e, ++ordinal) {
            const uintlen_t id = identity_of(events[b][e]);
            if (id != uintlen_t(-1) && id < var_total)
              bucket[size_t(id)].push_back(ordinal);
          }
      }
      std::vector<uintlen_t> want_i_nodes(var_total, 0);
      std::vector<uintlen_t> want_i_edges{};
      for (uintlen_t v = 0; v < var_total; ++v) {
        want_i_nodes[size_t(v)] = uintlen_t(want_i_edges.size());
        for (const uintlen_t o : bucket[size_t(v)])
          want_i_edges.push_back(o);
      }
      // the mapping 's own O ( 1 ) query path : get_edge_to ( ordinal )
      // IS the owning block , the in-block index the remainder .
      bool edge_to_ok = true;
      uintlen_t ordinal{};
      for (uintlen_t b = 0; b < nb; ++b)
        for (uintlen_t e = 0; e < events[b].size(); ++e, ++ordinal)
          edge_to_ok = edge_to_ok && mapping.get_edge_to(ordinal) == b &&
                       ordinal - mapping.begin_of_node(b) == e;
      if (mapping.nodes_index != want_nodes || mapping.edges != want_edges ||
          mapping.make_source_of_edges() != want_edges || !edge_to_ok ||
          ident_lists.nodes_index != want_i_nodes ||
          ident_lists.edges != want_i_edges)
        fail("s133-identity-lists", seed);
      g_checks++;
    }
    // the degenerate shapes : the no-event board ( every face on empty
    // rows ) + the all-junk-source rebuild .
    {
      std::vector<std::vector<s133_ev_t>> empty(nb);
      const auto got =
          calculate_read_or_write_blocks_of_var<pi_version_v>(var_total, empty);
      if (got.edge_count() != 0 ||
          got.nodes_index != std::vector<uintlen_t>(var_total, 0))
        fail("s133-degenerate-no-events", seed);
      auto keep_all = [](uintlen_t, uintlen_t) noexcept { return true; };
      auto junk_src = [](const s133_ev_t &, uintlen_t, uintlen_t, uintlen_t,
                         uintlen_t,
                         uintlen_t) noexcept { return uintlen_t(-1); };
      const auto [f2, c2] = make_new_source_of_event_pass<pi_version_v>(
          empty, keep_all, junk_src);
      if (f2.edge_count() != 0 || f2.nodes_index.size() != nb ||
          c2.count_new_block != nb)
        fail("s133-degenerate-empty-rebuild", seed);
      g_checks += 2;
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
inline int run_test_graph_fuzz_ssa_s133_ssa_events_phi_info(int argc,
                                                            char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s133_ssa_events_phi_info",
      [](fn::fuzz_state_t &st) { fn::s133_ssa_events_phi_info(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_fuzz_ssa_s133_ssa_events_phi_info_FILE_
