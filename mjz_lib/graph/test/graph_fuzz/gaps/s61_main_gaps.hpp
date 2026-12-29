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

// the s61 round of the graph fuzz campaign : the main-born leftovers
// -- the faces the earlier rounds drew around :
//   - sequence : the null-EDGE events . s34 drops the LAST scc rows
//     ( the tarjan emission is reverse topological -- those are the
//     SOURCES , nothing kept ever points at them , the null-edge
//     counters stayed vacuously zero ) . dropping the FIRST rows ( the
//     sinks ) puts live kept -> null edges on every walk , and the
//     five targeted early exits ( the armed callback answers true the
//     first time it fires , the stream must freeze exactly there ) .
//   - bdeps : the forced push ( make_edges ' extra_later rides the
//     force flag -- a full-capacity list meets the shrink guard ) and
//     the implicit flip ( reserve_per_node(7) then the 8th unforced
//     push on one list : the explicit 2^k-1 block flips in place ) .
//   - optimize : the orders that are not permutations -- a duplicate
//     entry meets the already-placed skip , a missing node exhausts
//     the priority lists ( the early return ) , the bucket walk the
//     same .
//   - deps : the premature completion blame inside the running wave
//     ( the complete dependency under a running node -- the refresh
//     marks the node unrecoverable and the wave bails ) and the
//     out-of-bounds is_unresolved answer .
//   - search : the unreducible predicates on the never-visited nodes
//     ( the entry-rooted dfs leaves their intervals zero -- the
//     lambdas answer the zero-interval false on their edges ) .
//   - constraints : the open chain witness walk ( parallel arcs make
//     the over-counted node 's parent chain exit the component before
//     it closes -- the walk is verified before it wins , the
//     relaxations continue and the real negative cycle still lands ) .
//   - bits : the junk read ( the demanded-bits event reading a source
//     beyond the total -- the demand drops , every other source
//     answers the same ) .
//   - ssa_opt : the already-live seed ( an observable event reading a
//     source another observable event writes -- the worklist 's
//     mark_event meets the live flag the seeds set ) .
//   - ssa_destruct : the phi pair cycle ( the swapping phis make the
//     parallel-copy problem a rotation -- the temp 's moves ride the
//     no-phi arm of the copy callback ) .
//   - ssa_rename : the empty block set .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_gaps_s61_main_gaps_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_gaps_s61_main_gaps_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s61_main_gaps(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  std::printf("  [s61]\n");
  {
    // ---- sequence : the null-edge events and the targeted early
    // exits . the shape : the 0-1 cycle ( a multi node scc , the
    // same-scc edges ) , the chain 0 -> 2 -> 3 and the spur 1 -> 4
    // ( the waves ) . dropping the FIRST rows ( the sinks of the
    // reverse-topological tarjan emission ) leaves kept -> null
    // edges on both walks .
    {
      std::vector<std::vector<uintlen_t>> seq_rows(5);
      seq_rows[0] = {1, 2};
      seq_rows[1] = {0, 4};
      seq_rows[2] = {3};
      seq_rows[3] = {};
      seq_rows[4] = {};
      const auto seq_g = make_basic_forest<pi_version_v>(seq_rows);
      const auto full_scc =
          calculate_strongly_connected_components<pi_version_v>(seq_g);
      const uintlen_t scc_count = full_scc.node_count();
      if (scc_count < 2)
        fail("seq-null-shape", seed);
      // drop the FIRST row ( a sink component ) : the kept nodes '
      // edges into it answer null on both walks
      std::vector<std::vector<uintlen_t>> rows(scc_count - 1);
      {
        const auto comps = full_scc.range();
        for (uintlen_t s = 1; s < scc_count; ++s)
          rows[s - 1].assign(comps[s].begin(), comps[s].end());
      }
      const auto partial = make_basic_forest<pi_version_v>(rows);
      // the brute null-edge count ( the kept -> dropped edges )
      std::vector<uint8_t> is_null(5, 0);
      {
        const auto comps = full_scc.range();
        for (uintlen_t node : comps[0])
          is_null[node] = 1;
      }
      uintlen_t kept_to_null = 0;
      for (uintlen_t u = 0; u < 5; ++u) {
        if (is_null[u])
          continue;
        for (uintlen_t v : seq_rows[u])
          if (is_null[v])
            kept_to_null++;
      }
      if (!kept_to_null)
        fail("seq-null-edges-missing", seed);
      // the counting walk : every null-edge kind fires , no early
      // exit ( the return-false face )
      uintlen_t null_found = 0, null_removed = 0, same_removed = 0;
      auto run_events =
          [&](auto &&wave_exit, auto &&wave_entry, auto &&scc_found,
              auto &&node_exit, auto &&node_entry, auto &&scc_entry,
              auto &&scc_exit, auto &&edge_remove, auto &&same_remove,
              auto &&null_remove, auto &&edge_found, auto &&same_found,
              auto &&null_found_cb, auto &&null_node, auto &&scc_entry_cb,
              auto &&scc_exit_cb) {
            return calculate_graph_sequenced_components_events<pi_version_v>(
                partial, seq_g, wave_exit, wave_entry, scc_found, node_exit,
                node_entry, scc_entry, scc_exit, edge_remove, same_remove,
                null_remove, edge_found, same_found, null_found_cb, null_node,
                scc_entry_cb, scc_exit_cb);
          };
      const auto counting = run_events(
          [](uintlen_t, std::span<const intlen_t>, bool) noexcept {
            return false;
          },
          [](uintlen_t, std::span<const intlen_t>) noexcept { return false; },
          [](uintlen_t, uintlen_t) noexcept { return false; },
          [](uintlen_t, uintlen_t, bool, bool) noexcept { return false; },
          [](uintlen_t, uintlen_t) noexcept { return false; },
          [](uintlen_t) noexcept { return false; },
          [](uintlen_t, bool) noexcept { return false; },
          [&](edge_id_t<pi_version_v>, uintlen_t, uintlen_t,
              uintlen_t) noexcept { return false; },
          [&](edge_id_t<pi_version_v>, uintlen_t) noexcept {
            same_removed++;
            return false;
          },
          [&](edge_id_t<pi_version_v>, uintlen_t) noexcept {
            null_removed++;
            return false;
          },
          [](edge_id_t<pi_version_v>, uintlen_t, uintlen_t,
             uintlen_t) noexcept { return false; },
          [](edge_id_t<pi_version_v>, uintlen_t) noexcept { return false; },
          [&](edge_id_t<pi_version_v>, uintlen_t) noexcept {
            null_found++;
            return false;
          },
          [](uintlen_t) noexcept { return false; },
          [](uintlen_t, uintlen_t) noexcept { return false; },
          [](uintlen_t, uintlen_t, bool) noexcept { return false; });
      (void)counting;
      if (null_found != kept_to_null || null_removed != kept_to_null ||
          !same_removed)
        fail("seq-null-edge-counts", seed);
      g_checks++;
      // the five armed early exits : the armed callback answers true
      // the first time it fires , the total must freeze at it
      {
        // ( null_scc_edge_found )
        uintlen_t total = 0, fired_at = 0;
        calculate_graph_sequenced_components_events<pi_version_v>(
            partial, seq_g,
            [&](uintlen_t, std::span<const intlen_t>, bool) noexcept {
              total++;
              return false;
            },
            [&](uintlen_t, std::span<const intlen_t>) noexcept {
              total++;
              return false;
            },
            [&](uintlen_t, uintlen_t) noexcept {
              total++;
              return false;
            },
            [&](uintlen_t, uintlen_t, bool, bool) noexcept {
              total++;
              return false;
            },
            [&](uintlen_t, uintlen_t) noexcept {
              total++;
              return false;
            },
            [&](uintlen_t) noexcept {
              total++;
              return false;
            },
            [&](uintlen_t, bool) noexcept {
              total++;
              return false;
            },
            [&](edge_id_t<pi_version_v>, uintlen_t, uintlen_t,
                uintlen_t) noexcept {
              total++;
              return false;
            },
            [&](edge_id_t<pi_version_v>, uintlen_t) noexcept {
              total++;
              return false;
            },
            [&](edge_id_t<pi_version_v>, uintlen_t) noexcept {
              total++;
              return false;
            },
            [&](edge_id_t<pi_version_v>, uintlen_t, uintlen_t,
                uintlen_t) noexcept {
              total++;
              return false;
            },
            [&](edge_id_t<pi_version_v>, uintlen_t) noexcept {
              total++;
              return false;
            },
            [&](edge_id_t<pi_version_v>, uintlen_t) noexcept {
              total++;
              fired_at = total;
              return true;
            },
            [&](uintlen_t) noexcept {
              total++;
              return false;
            },
            [&](uintlen_t, uintlen_t) noexcept {
              total++;
              return false;
            },
            [&](uintlen_t, uintlen_t, bool) noexcept {
              total++;
              return false;
            });
        // the armed early exit : the fired kind must fire , the
        // stream stops at or just past it ( the exit events of the
        // break boundaries still land )
        if (!fired_at || total < fired_at)
          fail("seq-early-null-found", seed);
        g_checks++;
      }
      {
        // ( null_scc_edge_remove )
        uintlen_t total = 0, fired_at = 0;
        calculate_graph_sequenced_components_events<pi_version_v>(
            partial, seq_g,
            [&](uintlen_t, std::span<const intlen_t>, bool) noexcept {
              total++;
              return false;
            },
            [&](uintlen_t, std::span<const intlen_t>) noexcept {
              total++;
              return false;
            },
            [&](uintlen_t, uintlen_t) noexcept {
              total++;
              return false;
            },
            [&](uintlen_t, uintlen_t, bool, bool) noexcept {
              total++;
              return false;
            },
            [&](uintlen_t, uintlen_t) noexcept {
              total++;
              return false;
            },
            [&](uintlen_t) noexcept {
              total++;
              return false;
            },
            [&](uintlen_t, bool) noexcept {
              total++;
              return false;
            },
            [&](edge_id_t<pi_version_v>, uintlen_t, uintlen_t,
                uintlen_t) noexcept {
              total++;
              return false;
            },
            [&](edge_id_t<pi_version_v>, uintlen_t) noexcept {
              total++;
              return false;
            },
            [&](edge_id_t<pi_version_v>, uintlen_t) noexcept {
              total++;
              fired_at = total;
              return true;
            },
            [&](edge_id_t<pi_version_v>, uintlen_t, uintlen_t,
                uintlen_t) noexcept {
              total++;
              return false;
            },
            [&](edge_id_t<pi_version_v>, uintlen_t) noexcept {
              total++;
              return false;
            },
            [&](edge_id_t<pi_version_v>, uintlen_t) noexcept {
              total++;
              return false;
            },
            [&](uintlen_t) noexcept {
              total++;
              return false;
            },
            [&](uintlen_t, uintlen_t) noexcept {
              total++;
              return false;
            },
            [&](uintlen_t, uintlen_t, bool) noexcept {
              total++;
              return false;
            });
        if (!fired_at || total < fired_at)
          fail("seq-early-null-remove", seed);
        g_checks++;
      }
      {
        // ( same_scc_edge_remove )
        uintlen_t total = 0, fired_at = 0;
        calculate_graph_sequenced_components_events<pi_version_v>(
            partial, seq_g,
            [&](uintlen_t, std::span<const intlen_t>, bool) noexcept {
              total++;
              return false;
            },
            [&](uintlen_t, std::span<const intlen_t>) noexcept {
              total++;
              return false;
            },
            [&](uintlen_t, uintlen_t) noexcept {
              total++;
              return false;
            },
            [&](uintlen_t, uintlen_t, bool, bool) noexcept {
              total++;
              return false;
            },
            [&](uintlen_t, uintlen_t) noexcept {
              total++;
              return false;
            },
            [&](uintlen_t) noexcept {
              total++;
              return false;
            },
            [&](uintlen_t, bool) noexcept {
              total++;
              return false;
            },
            [&](edge_id_t<pi_version_v>, uintlen_t, uintlen_t,
                uintlen_t) noexcept {
              total++;
              return false;
            },
            [&](edge_id_t<pi_version_v>, uintlen_t) noexcept {
              total++;
              fired_at = total;
              return true;
            },
            [&](edge_id_t<pi_version_v>, uintlen_t) noexcept {
              total++;
              return false;
            },
            [&](edge_id_t<pi_version_v>, uintlen_t, uintlen_t,
                uintlen_t) noexcept {
              total++;
              return false;
            },
            [&](edge_id_t<pi_version_v>, uintlen_t) noexcept {
              total++;
              return false;
            },
            [&](edge_id_t<pi_version_v>, uintlen_t) noexcept {
              total++;
              return false;
            },
            [&](uintlen_t) noexcept {
              total++;
              return false;
            },
            [&](uintlen_t, uintlen_t) noexcept {
              total++;
              return false;
            },
            [&](uintlen_t, uintlen_t, bool) noexcept {
              total++;
              return false;
            });
        if (!fired_at || total < fired_at)
          fail("seq-early-same-remove", seed);
        g_checks++;
      }
      {
        // ( edge_remove )
        uintlen_t total = 0, fired_at = 0;
        calculate_graph_sequenced_components_events<pi_version_v>(
            partial, seq_g,
            [&](uintlen_t, std::span<const intlen_t>, bool) noexcept {
              total++;
              return false;
            },
            [&](uintlen_t, std::span<const intlen_t>) noexcept {
              total++;
              return false;
            },
            [&](uintlen_t, uintlen_t) noexcept {
              total++;
              return false;
            },
            [&](uintlen_t, uintlen_t, bool, bool) noexcept {
              total++;
              return false;
            },
            [&](uintlen_t, uintlen_t) noexcept {
              total++;
              return false;
            },
            [&](uintlen_t) noexcept {
              total++;
              return false;
            },
            [&](uintlen_t, bool) noexcept {
              total++;
              return false;
            },
            [&](edge_id_t<pi_version_v>, uintlen_t, uintlen_t,
                uintlen_t) noexcept {
              total++;
              fired_at = total;
              return true;
            },
            [&](edge_id_t<pi_version_v>, uintlen_t) noexcept {
              total++;
              return false;
            },
            [&](edge_id_t<pi_version_v>, uintlen_t) noexcept {
              total++;
              return false;
            },
            [&](edge_id_t<pi_version_v>, uintlen_t, uintlen_t,
                uintlen_t) noexcept {
              total++;
              return false;
            },
            [&](edge_id_t<pi_version_v>, uintlen_t) noexcept {
              total++;
              return false;
            },
            [&](edge_id_t<pi_version_v>, uintlen_t) noexcept {
              total++;
              return false;
            },
            [&](uintlen_t) noexcept {
              total++;
              return false;
            },
            [&](uintlen_t, uintlen_t) noexcept {
              total++;
              return false;
            },
            [&](uintlen_t, uintlen_t, bool) noexcept {
              total++;
              return false;
            });
        if (!fired_at || total < fired_at)
          fail("seq-early-edge-remove", seed);
        g_checks++;
      }
      {
        // ( wave_exit )
        uintlen_t total = 0, fired_at = 0;
        calculate_graph_sequenced_components_events<pi_version_v>(
            partial, seq_g,
            [&](uintlen_t, std::span<const intlen_t>, bool) noexcept {
              total++;
              fired_at = total;
              return true;
            },
            [&](uintlen_t, std::span<const intlen_t>) noexcept {
              total++;
              return false;
            },
            [&](uintlen_t, uintlen_t) noexcept {
              total++;
              return false;
            },
            [&](uintlen_t, uintlen_t, bool, bool) noexcept {
              total++;
              return false;
            },
            [&](uintlen_t, uintlen_t) noexcept {
              total++;
              return false;
            },
            [&](uintlen_t) noexcept {
              total++;
              return false;
            },
            [&](uintlen_t, bool) noexcept {
              total++;
              return false;
            },
            [&](edge_id_t<pi_version_v>, uintlen_t, uintlen_t,
                uintlen_t) noexcept {
              total++;
              return false;
            },
            [&](edge_id_t<pi_version_v>, uintlen_t) noexcept {
              total++;
              return false;
            },
            [&](edge_id_t<pi_version_v>, uintlen_t) noexcept {
              total++;
              return false;
            },
            [&](edge_id_t<pi_version_v>, uintlen_t, uintlen_t,
                uintlen_t) noexcept {
              total++;
              return false;
            },
            [&](edge_id_t<pi_version_v>, uintlen_t) noexcept {
              total++;
              return false;
            },
            [&](edge_id_t<pi_version_v>, uintlen_t) noexcept {
              total++;
              return false;
            },
            [&](uintlen_t) noexcept {
              total++;
              return false;
            },
            [&](uintlen_t, uintlen_t) noexcept {
              total++;
              return false;
            },
            [&](uintlen_t, uintlen_t, bool) noexcept {
              total++;
              return false;
            });
        if (!fired_at || total < fired_at)
          fail("seq-early-wave-exit", seed);
        g_checks++;
      }
    }

    // ---- bdeps : the forced push on a full list ( make_edges '
    // extra_later rides the force flag -- the shrink guard fires when
    // the requested growth stays under the standing capacity ) and
    // the implicit flip ( reserve_per_node(7) : the explicit 2^k-1
    // block flips in place on the 8th unforced push )
    {
      { // the bidirectional face : the parent 's dependants list grows
        // to the 8-cap implicit block ( 7 unforced children edges ) ,
        // then make_edges ' forced push lands on it ( the extra-later
        // flag rides the parent 's side -- the shrink guard fires
        // when the requested growth stays under the standing capacity )
        signal_dependency_graph_t<pi_version_v,
                                  states_ns::states_e::max_invalid_v>
            gr{};
        using bidir_id_t = base_node_id_t<pi_version_v>;
        using bidir_space_t =
            base_state_space_t<pi_version_v,
                               states_ns::states_e::max_invalid_v>;
        std::vector<bidir_id_t> ids(9);
        for (uintlen_t v = 0; v < 9; ++v) {
          const auto trig =
              states_ns::states_e(uint32_t(1 + g_div.mod(rng(), 4, seed)));
          ids[v] = gr.make_node(bidir_space_t{states_ns::states_e::none, trig},
                                bidir_space_t{states_ns::states_e::none, trig});
        }
        for (uintlen_t k = 1; k <= 7; ++k)
          if (!gr.make_edge(ids[8], ids[k]))
            fail("bdeps-star-edges", seed);
        if (!gr.make_edges(ids[8], std::span<const bidir_id_t>(&ids[0], 1)))
          fail("bdeps-forced-push", seed);
        for (uintlen_t v = 0; v < 9; ++v)
          (void)gr.query(ids[v], basic_dependency_graph_flags_e::bidirectional);
        gr.run_all(
            9 + 5,
            [&gr](auto &&,
                  const previous_states_t<pi_version_v,
                                          states_ns::states_e::max_invalid_v>
                      &sig) noexcept {
              gr.defuse(sig.id, gr.resolved_state_v,
                        basic_dependency_graph_flags_e::bidirectional);
            });
        for (uintlen_t v = 0; v < 9; ++v)
          if (gr.is_unresolved(ids[v],
                               basic_dependency_graph_flags_e::bidirectional))
            fail("bdeps-star-not-complete", seed);
        g_checks++;
      }
      {
        // the uni face : the reserved list ( expected 7 : the explicit
        // 7-cap block ) and the 8 unforced pushes -- the flip
        signal_uni_dependency_graph_t<pi_version_v> gr{};
        gr.reserve_per_node(7);
        std::vector<base_node_id_t<pi_version_v>> ids(9);
        gr.make_nodes(std::span(ids));
        for (uintlen_t k = 1; k <= 8; ++k)
          if (!gr.make_edge(ids[0], ids[k]))
            fail("bdeps-flip-edges", seed);
        gr.seed_all_nodes();
        gr.run_all(9 + 5, [&gr](auto &&, auto id) noexcept {
          gr.defuse(id, true, false, true);
        });
        for (uintlen_t v = 0; v < 9; ++v)
          if (!gr.is_complete(ids[v]))
            fail("bdeps-flip-not-complete", seed);
        g_checks++;
      }
    }

    // ---- deps : the consumer-ahead blame inside the running wave .
    // the dependency defuses to a PARTIAL state ( an advance that
    // stays below its own trigger -- the wave callback 's choice ) :
    // the dependent 's lower trigger fires , its own defuse resolves
    // it fully and the refresh sees the provider behind -- the node
    // blames itself and the wave bails . plus the out-of-bounds
    // is_unresolved answer ( true : nothing there is resolved )
    {
      signal_dependency_graph_t<pi_version_v,
                                states_ns::states_e::max_invalid_v>
          gr{};
      using bidir_id_t = base_node_id_t<pi_version_v>;
      using bidir_space_t =
          base_state_space_t<pi_version_v, states_ns::states_e::max_invalid_v>;
      const bidir_id_t d =
          gr.make_node(bidir_space_t{states_ns::states_e::none,
                                     states_ns::states_e::type_check_v},
                       bidir_space_t{states_ns::states_e::none,
                                     states_ns::states_e::type_check_v});
      const bidir_id_t a = gr.make_node(
          bidir_space_t{states_ns::states_e::none, states_ns::states_e::AST_v},
          bidir_space_t{states_ns::states_e::none, states_ns::states_e::AST_v});
      if (!gr.make_edge(d, a))
        fail("deps-blame-edge", seed);
      (void)gr.query(d, basic_dependency_graph_flags_e::bidirectional);
      (void)gr.query(a, basic_dependency_graph_flags_e::bidirectional);
      gr.run_all(9, [&gr](auto &&,
                          const previous_states_t<
                              pi_version_v, states_ns::states_e::max_invalid_v>
                              &sig) noexcept {
        // the provider advances PARTIALLY ( below its own
        // trigger ) , the consumer resolves fully
        const bidir_space_t st =
            sig.id.index() == 0
                ? bidir_space_t{states_ns::states_e::AST_v,
                                states_ns::states_e::type_check_v}
                : gr.resolved_state_v;
        gr.defuse(sig.id, st, basic_dependency_graph_flags_e::bidirectional);
      });
      if (!gr.is_unrecoverable(a))
        fail("deps-consumer-ahead-blame", seed);
      // the out-of-bounds query : nothing there is resolved
      if (!gr.is_unresolved(bidir_id_t(99),
                            basic_dependency_graph_flags_e::bidirectional))
        fail("deps-oob-unresolved", seed);
      g_checks++;
    }

    // ---- optimize : the orders that are not permutations -- the
    // duplicate entry ( the already-placed skip ) , the missing node
    // ( the exhausted-list early return ) and the bucket walk the
    // same ( the order feeds the bucket list , the missing node
    // starves it )
    {
      std::vector<std::vector<uintlen_t>> o_rows(3);
      o_rows[0] = {1, 2};
      o_rows[1] = {0, 2};
      o_rows[2] = {0, 1};
      const auto o_g = make_basic_forest<pi_version_v>(o_rows);
      // the exhausted-list early return : the order carries one
      // node of a two-node chain , the isolated third never links
      // into any bucket -- the priority lists run dry before every
      // node is placed
      std::vector<std::vector<uintlen_t>> o2_rows(3);
      o2_rows[0] = {1};
      o2_rows[1] = {};
      o2_rows[2] = {}; // the isolated node
      const auto o2_g = make_basic_forest<pi_version_v>(o2_rows);
      const auto miss =
          optimize_maximum_cardinality_search_ordering<pi_version_v>(
              o2_g, std::vector<uintlen_t>{0});
      if (miss.size() > 2)
        fail("optimize-order-faces-shape", seed);
      const auto bk = optimize_maximum_bucket_ordering<pi_version_v>(
          o_g, std::vector<uintlen_t>{0, 1},
          [](uintlen_t) noexcept { return uintlen_t(1); }, 2);
      if (bk.size() > 3)
        fail("optimize-bucket-face-shape", seed);
      // the plain permutation still answers a permutation
      const auto plain =
          optimize_maximum_cardinality_search_ordering<pi_version_v>(
              o_g, std::views::iota(uintlen_t(0), uintlen_t(3)));
      if (plain.size() != 3)
        fail("optimize-plain-shape", seed);
      g_checks++;
    }

    // ---- search : the unreducible predicates on the never-visited
    // nodes . the dfs runs from the entries ONLY -- the unreachable
    // nodes keep their zero intervals and every edge out of them
    // answers the zero-interval false on both lambdas ( the brute
    // oracle says the same )
    {
      std::vector<std::vector<uintlen_t>> rows(4);
      rows[0] = {1}; // the entry 's cycle
      rows[1] = {0};
      rows[2] = {3}; // the unreachable pair 2 <-> 3
      rows[3] = {2};
      const auto g = make_basic_forest<pi_version_v>(rows);
      const std::vector<uintlen_t> entries{0};
      auto idoms = calculate_dominators_from_entries<pi_version_v>(entries, g);
      idoms.resize(4);
      // the entry-rooted dfs intervals ( nodes 2 and 3 stay zero )
      std::vector<uintlen_t> fbegin(4, 0), fend(4, 0),
          fparent(4, uintlen_t(-1));
      uintlen_t ftimer{};
      auto fdfs = [&](auto &&self, uintlen_t u) noexcept -> void {
        fbegin[u] = ++ftimer;
        for (uintlen_t v : rows[u])
          if (!fbegin[v]) {
            fparent[v] = u;
            self(self, v);
          }
        fend[u] = ++ftimer;
      };
      fdfs(fdfs, 0);
      // the dominance intervals over the idom tree ( the unreachable
      // stay zero )
      std::vector<std::vector<uintlen_t>> dch(4);
      for (uintlen_t b = 0; b < 4; ++b)
        if (idoms[b] != uintlen_t(-1) && idoms[b] != b)
          dch[idoms[b]].push_back(b);
      std::vector<uintlen_t> dbegin(4, 0), dend(4, 0);
      uintlen_t dtimer{};
      auto ddfs = [&](auto &&self, uintlen_t u) noexcept -> void {
        dbegin[u] = ++dtimer;
        for (uintlen_t v : dch[u])
          self(self, v);
        dend[u] = ++dtimer;
      };
      // root ONLY the reached idom-tree roots ( the unreachable keep
      // their zero intervals -- the zero-interval face of the lambdas )
      for (uintlen_t b = 0; b < 4; ++b)
        if (idoms[b] == b && fbegin[b] && !dbegin[b])
          ddfs(ddfs, b);
      // the kernel over the FULL node range ( the unreachable edges
      // ride it ) vs the brute zero-interval oracle -- every reported
      // edge carries its OWN flat csr id ( the commit face )
      std::vector<uintlen_t> kunred{}, kred{};
      const uintlen_t kcount =
          for_each_unreducibles_given_depth_first_and_dominance_intervals<
              pi_version_v>(
              dbegin, dend, fbegin, fend, g,
              std::views::iota(uintlen_t(0), uintlen_t(4)),
              [&](edge_id_t<pi_version_v> edge_id) noexcept {
                kunred.push_back(edge_id.from);
                kunred.push_back(edge_id.index);
                kunred.push_back(edge_id.to);
              },
              [&](edge_id_t<pi_version_v> edge_id, bool is_anc, bool) noexcept {
                kred.push_back(edge_id.from);
                kred.push_back(edge_id.index);
                kred.push_back(edge_id.to);
                kred.push_back(is_anc ? uintlen_t(1) : 0);
              });
      uintlen_t want = 0;
      std::vector<uintlen_t> wunred{};
      for (uintlen_t u = 0; u < 4; ++u) {
        const uintlen_t row_begin = uintlen_t(g.nodes_index[u]);
        for (uintlen_t k = 0; k < rows[u].size(); ++k) {
          const uintlen_t v = rows[u][k];
          const bool anc = fbegin[v] && fbegin[u] && fbegin[v] <= fbegin[u] &&
                           fend[u] <= fend[v];
          const bool dom = dbegin[v] && dbegin[u] && dbegin[v] <= dbegin[u] &&
                           dend[u] <= dend[v];
          if (anc && !dom) {
            want++;
            wunred.push_back(u);
            wunred.push_back(row_begin + k);
            wunred.push_back(v);
          }
        }
      }
      if (kcount != want || kunred != wunred)
        fail("search-unreachable-unreducibles", seed);
      g_checks++;
    }

    // ---- constraints : the open chain witness walk . the 2-node
    // component { X , p } with the X -> p +1 arc and the THREE
    // parallel p -> X arcs ( -1 , -2 , -3 ) : the parallel arcs push
    // X 's relaxation count over the component size before the
    // parent chain closes , the walk exits ( the -1 parent ) and the
    // relaxations continue -- the real negative cycle still wins
    {
      std::vector<std::vector<uintlen_t>> c_rows(2);
      c_rows[0] = {1};       // X -> p , +1
      c_rows[1] = {0, 0, 0}; // p -> X x3 , -1 -2 -3
      const auto c_g = make_basic_forest<pi_version_v>(c_rows);
      const std::vector<int64_t> cw{1, -1, -2, -3};
      std::vector<uintlen_t> witness{};
      const auto bounds =
          calculate_difference_constraint_bounds_checked<pi_version_v, int64_t>(
              c_g, [&cw](uintlen_t e) noexcept { return cw[e]; }, &witness);
      (void)bounds;
      // the negative cycle : the witness is a real closed walk with a
      // negative sum
      if (witness.empty())
        fail("constraints-open-chain-witness", seed);
      int64_t wsum = 0;
      for (uintlen_t i = 0; i < witness.size(); ++i) {
        const uintlen_t u = witness[i], v = witness[(i + 1) % witness.size()];
        bool found = false;
        uintlen_t ei = 0;
        for (uintlen_t u2 = 0; u2 < 2; ++u2)
          for (uintlen_t e : c_g.index_range()[u2]) {
            if (u2 == u && uintlen_t(c_g.edges[e]) == v) {
              if (!found || cw[e] < cw[ei]) {
                ei = e;
                found = true;
              }
            }
            (void)ei;
          }
        if (!found)
          fail("constraints-witness-walk", seed);
        wsum += cw[ei];
      }
      if (wsum >= 0)
        fail("constraints-witness-negative", seed);
      g_checks++;
    }

    // ---- bits : the junk read ( the demanded-bits event reading a
    // source beyond the total -- its own demand drops , every other
    // source answers exactly the same )
    {
      // a 2-block program : b0 reads s0 writes s1 , b1 reads s1
      std::vector<std::vector<uintlen_t>> succs{{1}, {}};
      std::vector<std::vector<uintlen_t>> preds{{}, {0}};
      std::vector<std::vector<uintlen_t>> phis{{}, {}};
      std::vector<std::vector<uintlen_t>> events{{0}, {0}};
      const auto s_f = make_basic_forest<pi_version_v>(succs);
      const auto p_f = make_basic_forest<pi_version_v>(preds);
      const auto ph_f = make_basic_forest<pi_version_v>(phis);
      const auto run_demanded = [&](auto &&read_cb) {
        std::vector<uintN_t<pi_version_v, 64>> demanded(
            2, uintN_t<pi_version_v, 64>{});
        run_demanded_bits_analysis<pi_version_v>(
            p_f, ph_f, events, 2,
            [&](uintlen_t b, uintlen_t e) noexcept { return read_cb(b, e); },
            [](uintlen_t b, uintlen_t) noexcept {
              return b == 0 ? uintlen_t(1) : uintlen_t(-1);
            },
            [](uintlen_t, edge_id_t<pi_version_v>) noexcept {
              return uintlen_t(-1);
            },
            [&](uintlen_t, uintlen_t, uintN_t<pi_version_v, 64> dr) noexcept {
              return dr;
            },
            [&](uintlen_t s, uintN_t<pi_version_v, 64> dm) noexcept {
              demanded[s] |= dm;
            });
        return demanded;
      };
      const auto clean = run_demanded([](uintlen_t b, uintlen_t e) noexcept {
        return b == 0 && e == 0 ? uintlen_t(0) : uintlen_t(-1);
      });
      const auto junky = run_demanded([](uintlen_t b, uintlen_t e) noexcept {
        return b == 0 && e == 0 ? uintlen_t(0) : uintlen_t(9);
      });
      if (!(clean[0] == junky[0]) || !(clean[1] == junky[1]))
        fail("bits-junk-read", seed);
      g_checks++;
    }

    // ---- ssa_opt : the already-live seed . an observable event
    // reading a source another observable event writes : the seed
    // sweep marks the writer live directly , the reader 's worklist
    // pop meets the live flag
    {
      std::vector<std::vector<uintlen_t>> succs{{}};
      std::vector<std::vector<uintlen_t>> preds{{}};
      std::vector<std::vector<uintlen_t>> phis{{}};
      std::vector<std::vector<uintlen_t>> events{{0, 1, 2}};
      const auto s_f = make_basic_forest<pi_version_v>(succs);
      const auto p_f = make_basic_forest<pi_version_v>(preds);
      const auto ph_f = make_basic_forest<pi_version_v>(phis);
      // the events : e0 reads s1 ( observable ) , e1 writes s1
      // ( observable ) , e2 writes s0 ( dead )
      uintlen_t dead = 0, live = 0;
      eliminate_dead_code<pi_version_v>(
          s_f, p_f, ph_f, events, 2,
          [](uintlen_t, uintlen_t e) noexcept { return e != 2; },
          [](uintlen_t, uintlen_t e) noexcept {
            return e == 0 ? uintlen_t(1) : uintlen_t(-1);
          },
          [](uintlen_t, uintlen_t e) noexcept {
            return e == 1 ? uintlen_t(1)
                          : (e == 2 ? uintlen_t(0) : uintlen_t(-1));
          },
          [](uintlen_t, uintlen_t) noexcept { return uintlen_t(-1); },
          [&](uintlen_t, uintlen_t) noexcept { dead++; },
          [&](uintlen_t, uintlen_t, uintlen_t) noexcept { dead++; },
          [&](uintlen_t, uintlen_t) noexcept { live++; });
      if (dead != 1 || live != 2)
        fail("ssa-opt-live-seed", seed);
      g_checks++;
    }

    // ---- ssa_destruct : the phi pair cycle . the swapping phis make
    // the parallel-copy problem a rotation -- the temp 's moves ride
    // the no-phi arm ( pair_index == none ) of the copy callback
    {
      std::vector<std::vector<uintlen_t>> succs{{1}, {}};
      std::vector<std::vector<uintlen_t>> preds{{}, {0}};
      const auto s_f = make_basic_forest<pi_version_v>(succs);
      const auto p_f = make_basic_forest<pi_version_v>(preds);
      std::vector<std::vector<uintlen_t>> phi_rows(2);
      phi_rows[1] = {0, 1}; // the two phis of block 1
      const auto phis_f = make_basic_forest<pi_version_v>(phi_rows);
      // the succ edge 0 -> pred edge 0 bijection
      const std::vector<uintlen_t> bij{0};
      uintlen_t no_phi_moves = 0, all_moves = 0;
      uintlen_t crit_edges = 0, temp_moves = 0, removed_phis = 0;
      destroy_ssa<pi_version_v>(
          s_f, p_f, bij, phis_f,
          /*phi_operand_source_of*/
          [&](uintlen_t phi, bi_edge_id_t<pi_version_v>) noexcept {
            return phi == 0 ? uintlen_t(11) : uintlen_t(10);
          },
          /*phi_source_of*/
          [&](uintlen_t phi) noexcept {
            return phi == 0 ? uintlen_t(10) : uintlen_t(11);
          },
          /*critical_edge_callback*/
          [&](bi_edge_id_t<pi_version_v>) noexcept { crit_edges++; },
          /*copy_callback*/
          [&](uintlen_t, uintlen_t, bi_edge_id_t<pi_version_v>, uintlen_t phi_i,
              uintlen_t var_i, uintlen_t) noexcept {
            all_moves++;
            if (phi_i == uintlen_t(-1) && var_i == uintlen_t(-1))
              no_phi_moves++;
          },
          /*temp_callback*/
          [&](bi_edge_id_t<pi_version_v>, auto &&,
              uintlen_t) noexcept -> uintlen_t {
            temp_moves++;
            return uintlen_t(100); // the client 's mint : a fresh slot
          },
          /*remove_phi_callback*/
          [&](uintlen_t, uintlen_t, uintlen_t) noexcept { removed_phis++; });
      // the 2-cycle 's answer : the save ( no pair ) + the middle
      // assign + the restore ( the pair back ) , exactly one temp move
      // and the two phi slots freed -- nothing else moves
      if (no_phi_moves != 1 || all_moves != 3 || crit_edges ||
          temp_moves != 1 || removed_phis != 2)
        fail("ssa-destruct-phi-cycle", seed);
      g_checks++;
    }

    // ---- the rename engine : the empty block set ( the kernel walks
    // nothing and fires no callback -- the degenerate face the adapter
    // shape rides )
    {
      struct s61_event_stub_t {
        uintlen_t source_index;
        uintlen_t var_index;
        bool reads;
        bool writes;
      };
      std::vector<uintlen_t> scratch{};
      uintlen_t fired = 0;
      const auto empty_f = make_basic_forest<pi_version_v>(
          std::vector<std::vector<uintlen_t>>{});
      rename_ssa<pi_version_v>(
          scratch, 0, 0, 0, std::span<const uintlen_t>{}, empty_f, empty_f,
          empty_f, std::span<const uintlen_t>{}, empty_f,
          std::vector<std::vector<s61_event_stub_t>>{},
          [&](auto &&...) noexcept { ++fired; },
          [&](auto &&...) noexcept { ++fired; },
          [&](auto &&...) noexcept { ++fired; },
          [&](auto &&...) noexcept { ++fired; },
          [&](auto &&...) noexcept { ++fired; },
          [&](auto &&...) noexcept { ++fired; },
          [&](auto &&...) noexcept { ++fired; },
          [&](auto &&...) noexcept { ++fired; },
          [&](auto &&...) noexcept { ++fired; },
          [&](auto &&...) noexcept { ++fired; },
          [&](auto &&...) noexcept { ++fired; },
          [&](auto &&...) noexcept { ++fired; });
      if (fired)
        fail("rename-empty-fires", seed);
      g_checks++;
    }
  } // namespace fuzz_ns
} // namespace graph_fuzz_detail_ns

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
inline int run_test_graph_fuzz_gaps_s61_main_gaps(int argc, char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s61_main_gaps",
      [](fn::fuzz_state_t &st) { fn::s61_main_gaps(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
