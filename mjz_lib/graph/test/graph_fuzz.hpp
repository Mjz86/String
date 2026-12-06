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

// the structured fuzzer for the graph sub directory , the new SSA
// construction / destruction / optimization machinery , the division
// magic ( with the lib 's own unsigned integers ) and the optimization
// kernel family .
//
// every iteration builds a random CFG ( duplicate edges , self loops ,
// unreachable blocks , multiple entries , optional exceptional edge
// classes ) plus a random event program , then verifies :
//   - dominators ( single + multi entry ) against an independent
//     Cooper Harvey Kennedy fixpoint ,
//   - dominators again through the lib 's own dominance intervals ,
//   - phi placement against an independent brute force IDF closure ,
//   - rename_ssa against an independent recursive renaming reference ,
//   - the exact edge -> phi operand correspondence ( duplicates included ) ,
//   - uninitialized-on-some-paths reports against the reference ,
//   - SSA destruction vs the SSA interpreter on many paths ( semantics ) ,
//   - sparse conditional constant propagation soundness on branching paths ,
//   - dead code elimination against a reference liveness fixpoint ,
//   - live ranges + register allocation validity ( no conflicting colors ) ,
//   - the count changing transforms ( compress round trip ) ,
//   - graph lib pieces : SCC vs brute force reachability , natural loops ,
//     greedy + interval coloring validity , orderings , reorders ,
//     dijkstra vs Bellman Ford ,
//   - the scc ORDER contract : the row emission sequence is a reverse
//     topological order of the condensation for every entry order ( the
//     partition itself invariant under the entry order ) , the reversed
//     row sequence is a topological order , the unique destination copy
//     graph rows are one simple cycle walked in discovery order , the
//     topo scc kernel rows are topological , resolve_parallel_copies
//     serializes the parallel semantics whatever the input pair order ,
//     calculate_too_much_t 's dominators match the multi entry kernel over
//     the condensation 's source components and its wave numbers strictly
//     increase along the condensation , and the reachability checker
//     answers can_reach exactly as the brute condensation reachability ,
//   - the division magic : every / and % the generator needs goes through
//     make_division_magic and is cross checked against the native
//     operators ; plus dedicated random uintN_t<128/256> division checks
//     against the lib 's own long division ,
//   - lazy code motion against a per expression scalar reference LCM and
//     by path walks : every deleted evaluation is covered on every walked
//     path ,
//   - control dependence against the pdom tree convention + the adce
//     liveness flood against the brute fixpoint ,
//   - the loop exit phi layer : every out of loop block reachable from the
//     loop is dominated by a phi block ,
//   - the gcd dependence test vs the math + a box search , and the loop
//     distribution cuts ( exact forced / unforced ) ,
//   - the critical path list schedule ( dependency , resource and
//     unschedulable invariants ) and the recurrence mii vs a brute simple
//     cycle enumeration ,
//   - the difference constraints vs a dense Bellman Ford , the bound
//     satisfaction + maximality , and the negative cycle witness walk ,
//   - block frequencies vs a dense reference and the chain layout
//     permutation + determinism ,
//   - the live range splitting : the replayed cuts fit the register budget
//     and cover every use ,
//   - the shrink wrapping : every walked path keeps the hold discipline (
//     uses held , clobbers unheld , no leaks ) ,
//   - the known / demanded bits engines : known bits never disagree with a
//     concrete run , and masking the non demanded bits of every read does
//     not change a single print ,
//   - the fixed width integers ( 64 vs native , 128 vs __int128 , 256 vs a
//     schoolbook reference ) and the dynamic width span view against the
//     same references , plus the ascii round trips .
//   - the dijkstra family ( s26 ) : the parent returning variants vs
//     Bellman Ford ( every parent edge tight ) , the events kernel 's
//     settle / drop / select / stale / hit stream ( the settle order non
//     decreasing , exactly one tight hit per reachable non entry node ) ,
//     the early exit at the first entry event , the reweight wrapper
//     ( zero potentials identical , {0,1} potentials telescope :
//     d'[v] == d[v] + p[v] - p[entry] ) and the A star path ( the walked
//     path length equals the reference shortest distance ) ;
//   - the dependency graph family ( s27 ) : the uni graph 's Kahn waves
//     ( the wave count is the DAG height + 1 ) , the cycle taint set ,
//     the three dynamic make_edge cases ( the premature completion
//     contract ) , the unsafe variant 's free list recycling rounds ,
//     the bidirectional signal graph 's seed set + convergence , and the
//     event driven graph 's per wave event accounting ;
//   - the dot printer ( s28 ) : the node declarations and the edge
//     multiset round trip back out of the printed graph ( skipped under
//     gcc 's ubsan , see below ) ;
//   - the disjoint set union ( s29 ) : random find / unite sequences vs
//     the naive reference partition ( the ranked and the rankless
//     variants ) ;
//   - the graph edge ordering kernels + the regalloc compact linear scan
//     ( s30 ) : trim keeps exactly the comp satisfied edges in row order ,
//     organize sorts each row per the comparator with the multiset
//     preserved , and the compact linear scan assigns every range once
//     with no overlapping conflict and no register overflow .
//   - the search BFS round ( s39 ) : the two breadth-first kernels ( with
//     and without the parent array ) vs the brute BFS — the levels , the
//     parents , the visit order , the entry / tree / visited edge streams ,
//     the { max_level , visited } return — and for_each_unreachable_block
//     vs the brute reachability set ;
//   - the search DFS interval round ( s40 ) :
//     calculate_depth_first_intervals vs a recursive reference DFS — the
//     begin / end arrays , the parent array , the timer , the interval
//     nesting and the six callback streams ( entry / tree / back / cross /
//     forward / exit ) ;
//   - the search reducibility round ( s41 ) : for_each / count / union
//     unreducibles vs the brute predicate ( the edge u -> v is
//     unreducible iff v is a DFS ancestor of u AND v does not dominate
//     u ) , the interval vs chain cross checks , and the DSU union ==
//     the transitive closure of the unreducible edges ;
//   - the use lists round ( s42 ) : make_event_use_lists and
//     make_phi_user_lists vs the brute CSR — the event ordinals , the
//     block_of_phi map keyed by the phi 's CSR edge id , the re-run rows
//     with the -1 / out-of-range guards , the phi user rows with the
//     duplicated operands ;
//   - the debug remap round ( s43 ) : remap_source_ids and
//     remap_debug_source_refs vs the brute bookkeeping ;
//   - the coloring round ( s44 ) : color_graph_greedy_by_order vs the
//     reference first-fit over the same order , color_graph_greedy (
//     the iota order ) , color_chordal_graph ( the MCS order is a
//     permutation — THE FIND of the session : the parallel-edge face ,
//     see optimize.hpp ) , the timeline colorer ( the packed and the
//     unpacked key forms answer identically , overlapping timelines
//     never share a color , the count covers the max overlap ) ;
//   - the csr / bijective round ( s45 ) : make_forest_given_parents ( +
//     the includes filter ) vs the brute children rows ( the rows come
//     out in descending child order ) , the edge lookups (
//     get_edge_from / get_edge_to / the _opt forms ) vs the brute CSR ,
//     make_basic_inv_forest ( + the callbacked form 's contract ) , and
//     the two in-place reorder_range primitives ( the gather contract
//     with the map left the identity ) ;
//   - the misc kernels round ( s46 ) : calculate_post_dominators_from_exit
//     vs the brute reversed-graph dominators , the scc with_entry
//     wrapper 's partition invariance , the inverse / post / iterated
//     dominance frontier kernels vs the brute walks , and the loop
//     nesting over generated well-nested loop trees ;
//   - the acyclic sequence round ( s47 ) : the five Kahn kernels (
//     sequenced_components , topological_sort_sequenced_components ,
//     topological_sort_components , topological_sort_waves and the
//     events variant with the seven callbacks and the early exits ) vs
//     the brute wave schedule on DAGs and on cyclic inputs .
//
// run : graph_fuzz [--iters N] [--seconds T] [--seed S] [--quiet]

// ------------------------------------------------------------------
// the layout ( session 10 ) : the monolith became a directory --
//   mjz_lib/graph/test/graph_fuzz/ -- with one subdirectory per
//   graph lib file ( dom/ search/ scc/ sequence/ csr/ bijective/ ... )
//   and one file per fuzzed kernel family inside it ; the grab-bag
//   sections split along their inner blocks ( s12 -> five files ,
//   s36 -> eight , s45/s46 -> their per-kernel parts ) . four shared
//   headers carry the common parts : fuzz_common.hpp ( the counters
//   , the fail reporter , the ubsan gate , the division magic ) ,
//   fuzz_graph_gen.hpp ( the common generators and their named
//   knobs : the node count , the edge density / out degree cap ,
//   the duplicate rate , the self loop face , the entry count , the
//   exceptional classes , the acyclic family ) , fuzz_oracles.hpp
//   ( the independent reference implementations + the shared brute
//   closure ) and fuzz_state.hpp ( the per-iteration state ) .
//   every section header is a proper standalone header since the
//   independence round ( session 11 ) : each carries its own
//   includes -- the shared fuzz harness and the std headers it
//   uses -- so any section compiles on its own . this file stays
//   the single include of the test aggregate : it
//   pulls every piece in the section order ( the RNG stream and the
//   check counts are byte identical to the monolith on the same
//   seed ) and keeps the run_graph_fuzz entry points verbatim .
// ------------------------------------------------------------------

// ------------------------------------------------------------------
// converted to a header test ( mjz_lib/graph/test/ ) from
// tests/fuzz/graph_fuzz.cpp : the program body is verbatim ; only the include
// paths moved and the file 's main ( ) became run_graph_fuzz_impl ( ) inside
// graph_fuzz_detail_ns . running the test :
//   include this header and call mjz::graph_ns::test_ns::run_graph_fuzz( )  (
//   returns 0 on pass ) .
// the 56-section fuzz harness ; the counters reset at every call ;
// run_graph_fuzz ( argc , argv ) keeps the command line verbatim
// ( --iters , --seconds , --seed , --quiet ) and the ( iters , seed ,
// quiet , seconds ) overload is the plain-call form .
// ------------------------------------------------------------------

#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_FILE_

#include "cmdline.hpp"
#include "ssa_pipeline.hpp"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <random>
#include <set>
#include <string>
#include <vector>

#include "graph_fuzz/fuzz_common.hpp"
#include "graph_fuzz/fuzz_graph_gen.hpp"
#include "graph_fuzz/fuzz_oracles.hpp"
#include "graph_fuzz/fuzz_state.hpp"

#include "graph_fuzz/base/s32a_partial_remap_inverse.hpp"
#include "graph_fuzz/biconnect/s52_biconnect_family.hpp"
#include "graph_fuzz/bijective/s12d_reorder_roundtrip.hpp"
#include "graph_fuzz/bijective/s32c_index_vector_ranges.hpp"
#include "graph_fuzz/bijective/s45e_reorder_range.hpp"
#include "graph_fuzz/bits/s23_known_demanded_bits.hpp"
#include "graph_fuzz/cd/s15_control_dependence_adce.hpp"
#include "graph_fuzz/cd/s46d_post_dominance_frontiers.hpp"
#include "graph_fuzz/color/s44_coloring_round.hpp"
#include "graph_fuzz/constraints/s19_difference_constraints.hpp"
#include "graph_fuzz/csr/s11_compress_nodes.hpp"
#include "graph_fuzz/csr/s31_named_edges.hpp"
#include "graph_fuzz/csr/s32b_inv_transform_edge_only.hpp"
#include "graph_fuzz/csr/s32e_transform_remap.hpp"
#include "graph_fuzz/csr/s45a_forest_given_parents.hpp"
#include "graph_fuzz/csr/s45b_edge_lookups.hpp"
#include "graph_fuzz/csr/s45c_inv_forest.hpp"
#include "graph_fuzz/csr/s45d_callbacked_inv_forest.hpp"
#include "graph_fuzz/cuts/s49_cut_family.hpp"
#include "graph_fuzz/dependence/s17_gcd_distribution.hpp"
#include "graph_fuzz/deps/s27_dependency_graph_family.hpp"
#include "graph_fuzz/deps/s35_error_faces.hpp"
#include "graph_fuzz/deps/s37_completion_round.hpp"
#include "graph_fuzz/dijkstra/s12e_dijkstra_bellman_ford.hpp"
#include "graph_fuzz/dijkstra/s26_dijkstra_family.hpp"
#include "graph_fuzz/dijkstra/s33_early_exit.hpp"
#include "graph_fuzz/distances/s54_distances_family.hpp"
#include "graph_fuzz/dom/s01_dominators_from_entries.hpp"
#include "graph_fuzz/dom/s36a_zero_count_faces.hpp"
#include "graph_fuzz/dom/s46a_post_dominators_from_exit.hpp"
#include "graph_fuzz/dot/s28_dot_printer.hpp"
#include "graph_fuzz/dsu/s29_disjoint_set_union.hpp"
#include "graph_fuzz/euler/s53_euler_family.hpp"
#include "graph_fuzz/flow/s48_flow_family.hpp"
#include "graph_fuzz/idf/s03_phi_placement.hpp"
#include "graph_fuzz/idf/s46c_inverse_dominance_frontiers.hpp"
#include "graph_fuzz/idf/s46e_iterated_dominance_frontiers.hpp"
#include "graph_fuzz/layout/s20_frequencies_layout.hpp"
#include "graph_fuzz/lcm/s14_lazy_code_motion.hpp"
#include "graph_fuzz/lcssa/s16_loop_exit_phi_blocks.hpp"
#include "graph_fuzz/loop/s12b_natural_loops.hpp"
#include "graph_fuzz/loop/s36b_zero_sized_headers.hpp"
#include "graph_fuzz/loop/s36c_unreachable_loop_pred.hpp"
#include "graph_fuzz/loop/s36g_zero_intervals.hpp"
#include "graph_fuzz/loop/s46f_loop_nesting.hpp"
#include "graph_fuzz/matching/s50_matching_family.hpp"
#include "graph_fuzz/mst/s51_mst_family.hpp"
#include "graph_fuzz/optimize/s12c_degree_orderings.hpp"
#include "graph_fuzz/optimize/s30a_edge_ordering.hpp"
#include "graph_fuzz/optimize/s32d_transformer_ordering.hpp"
#include "graph_fuzz/pressure/s21_live_range_splits.hpp"
#include "graph_fuzz/reach/s38_reach_hard.hpp"
#include "graph_fuzz/regalloc/s10a_live_range_scan.hpp"
#include "graph_fuzz/regalloc/s10b_interference_coloring.hpp"
#include "graph_fuzz/regalloc/s30b_compact_linear_scan.hpp"
#include "graph_fuzz/rmas/s55_rmas_family.hpp"
#include "graph_fuzz/scc/s12a_scc_vs_brute.hpp"
#include "graph_fuzz/scc/s25_scc_order_contract.hpp"
#include "graph_fuzz/scc/s46b_scc_with_entry.hpp"
#include "graph_fuzz/schedule/s18_critical_path_mii.hpp"
#include "graph_fuzz/search/s02_dominance_intervals.hpp"
#include "graph_fuzz/search/s36h_duplicate_visit_order.hpp"
#include "graph_fuzz/search/s39_breadth_first.hpp"
#include "graph_fuzz/search/s40_depth_first_intervals.hpp"
#include "graph_fuzz/search/s41_unreducibles.hpp"
#include "graph_fuzz/sequence/s34_sequenced_components_events.hpp"
#include "graph_fuzz/sequence/s47_acyclic_kahn.hpp"
#include "graph_fuzz/shrinkwrap/s22_shrink_wrapping.hpp"
#include "graph_fuzz/ssa/s04_rename.hpp"
#include "graph_fuzz/ssa/s05_phi_operand_correspondence.hpp"
#include "graph_fuzz/ssa/s06_uninitialized_reads.hpp"
#include "graph_fuzz/ssa/s56_rename_tables.hpp"
#include "graph_fuzz/ssa_debug/s43_debug_remap.hpp"
#include "graph_fuzz/ssa_destruct/s07_destruct_semantics.hpp"
#include "graph_fuzz/ssa_destruct/s57_parallel_copies.hpp"
#include "graph_fuzz/ssa_opt/s08_constant_propagation.hpp"
#include "graph_fuzz/ssa_opt/s09_dead_code_elimination.hpp"
#include "graph_fuzz/ssa_opt/s36d_out_degree_mask.hpp"
#include "graph_fuzz/ssa_opt/s36e_trivial_phis.hpp"
#include "graph_fuzz/ssa_opt/s36f_merge_self_loop_veto.hpp"
#include "graph_fuzz/uint/s13_wide_division.hpp"
#include "graph_fuzz/uint/s24_fixed_dynamic_width.hpp"
#include "graph_fuzz/use_lists/s42_use_lists.hpp"

namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

// ---------- one fuzz iteration ----------
// the section calls stay in the monolith order : the same seed
// answers the same stream and the same check counts .
static void fuzz_iteration(std::mt19937_64 &rng, uint64_t seed) {
  std::printf("  [cfg]\n");
  fuzz_state_t st{rng, seed};
  st.c = make_random_cfg(rng, seed);
  st.n = st.c.func.node_count;
  st.first_entry = st.c.entries.empty() ? 0 : st.c.entries.front();
  s01_dominators_from_entries(st);
  s02_dominance_intervals(st);
  s03_phi_placement(st);
  s04_rename(st);
  s05_phi_operand_correspondence(st);
  s06_uninitialized_reads(st);
  s07_destruct_semantics(st);
  s08_constant_propagation(st);
  s09_dead_code_elimination(st);
  auto ranges_s10 = s10a_live_range_scan(st);
  s10b_interference_coloring(st, ranges_s10);
  s11_compress_nodes(st);
  s12a_scc_vs_brute(st);
  s12b_natural_loops(st);
  s12c_degree_orderings(st);
  s12d_reorder_roundtrip(st);
  s12e_dijkstra_bellman_ford(st);
  s13_wide_division(st);
  s14_lazy_code_motion(st);
  s15_control_dependence_adce(st);
  s16_loop_exit_phi_blocks(st);
  s17_gcd_distribution(st);
  s18_critical_path_mii(st);
  s19_difference_constraints(st);
  s20_frequencies_layout(st);
  s21_live_range_splits(st);
  s22_shrink_wrapping(st);
  s23_known_demanded_bits(st);
  s24_fixed_dynamic_width(st);
  s25_scc_order_contract(st);
  s26_dijkstra_family(st);
  s27_dependency_graph_family(st);
  s28_dot_printer(st);
  s29_disjoint_set_union(st);
  s30a_edge_ordering(st);
  s30b_compact_linear_scan(st);
  s31_named_edges(st);
  { // the s32 round : one shared graph ( the stream is unchanged )
    std::printf("  [s32]\n");
    fuzz_graph_t g = make_fuzz_graph(rng, seed, 2, 9, 3);
    const uintlen_t n = g.n;
    std::vector<uintlen_t> map(n);
    for (uintlen_t v = 0; v < n; ++v)
      map[v] = v;
    const uintlen_t dropped = uintlen_t(g_div.mod(rng(), n, seed));
    s32a_partial_remap_inverse(st, n, map, dropped);
    s32b_inv_transform_edge_only(st, g, n, dropped);
    s32c_index_vector_ranges(st, n);
    s32d_transformer_ordering(st, g, n);
    s32e_transform_remap(st, g, n, dropped);
  }
  s33_early_exit(st);
  s34_sequenced_components_events(st);
  s35_error_faces(st);
  s36a_zero_count_faces(st);
  s36b_zero_sized_headers(st);
  s36c_unreachable_loop_pred(st);
  s36d_out_degree_mask(st);
  s36e_trivial_phis(st);
  s36f_merge_self_loop_veto(st);
  s36g_zero_intervals(st);
  s36h_duplicate_visit_order(st);
  s37_completion_round(st);
  s38_reach_hard(st);
  s39_breadth_first(st);
  s40_depth_first_intervals(st);
  s41_unreducibles(st);
  s42_use_lists(st);
  s43_debug_remap(st);
  s44_coloring_round(st);
  { // the s45 round : the forest part draws its own shape
    std::printf("  [s45]\n");
    s45a_forest_given_parents(st);
    fuzz_graph_t g = make_fuzz_graph(rng, seed, 3, 11, 4);
    s45b_edge_lookups(st, g);
    s45c_inv_forest(st, g);
    s45d_callbacked_inv_forest(st, g);
    s45e_reorder_range(st);
  }
  { // the s46 round : one shared graph ( the stream is unchanged )
    std::printf("  [s46]\n");
    fuzz_graph_t g = make_fuzz_graph(rng, seed, 3, 11, 4);
    s46a_post_dominators_from_exit(st, g);
    s46b_scc_with_entry(st, g);
    s46c_inverse_dominance_frontiers(st, g);
    s46d_post_dominance_frontiers(st, g);
    s46e_iterated_dominance_frontiers(st, g);
    s46f_loop_nesting(st);
  }
  s47_acyclic_kahn(st);
  // the ported families ( s48-s57 ) : each draws its own shape and
  // carries its own oracle ; appended at the stream 's end so the
  // earlier sections ' draws are unchanged
  s48_flow_family(st);
  s49_cut_family(st);
  s50_matching_family(st);
  s51_mst_family(st);
  s52_biconnect_family(st);
  s53_euler_family(st);
  s54_distances_family(st);
  s55_rmas_family(st);
  s56_rename_tables(st);
  s57_parallel_copies(st);
}

} // namespace fuzz_ns

inline int run_graph_fuzz_impl(const ::mjz::cmdline_ns::main_args_t &args) {
  fuzz_ns::g_checks = 0;
  fuzz_ns::g_fails = 0;
  fuzz_ns::g_quiet = false;
  fuzz_ns::g_div = fuzz_ns::div_magic_fuzzer_t{};
  fuzz_ns::g_dump = false;
  fuzz_ns::g_dump_cd = false;
  using namespace fuzz_ns;
  // the typed option spec ( parsed with mjz_lib/cmdline.hpp -- the
  // same constexpr machinery the test mains use ) :
  //   --iters <u64> ( default 200 ) , --seconds <u64> ( default 0 ) ,
  //   --seed <u64> ( 0 = time based ) , --quiet ,
  //   --dump ( the section dumps , was FUZZ_DUMP ) ,
  //   --dump-cd ( the control dependence dump , was MJZ_DUMP_CD )
  constexpr auto spec =
      ::mjz::tuple_t{::mjz::cmdline_ns::val_opt_t{"--iters", uint64_t(200)},
                     ::mjz::cmdline_ns::val_opt_t{"--seconds", uint64_t(0)},
                     ::mjz::cmdline_ns::val_opt_t{"--seed", uint64_t(0)},
                     ::mjz::cmdline_ns::flag_opt_t{"--quiet"},
                     ::mjz::cmdline_ns::flag_opt_t{"--dump"},
                     ::mjz::cmdline_ns::flag_opt_t{"--dump-cd"}};
  const auto parsed = args.parse(spec);
  if (!parsed) {
    std::printf("graph fuzz : bad command line ( token %llu : '%.*s' : %s )\n",
                (unsigned long long)parsed.bad_token_,
                int(parsed.bad_name_.size()), parsed.bad_name_.data(),
                ::mjz::cmdline_ns::errc_message(parsed.errc()).data());
    ::mjz::cmdline_ns::print_usage("graph_fuzz", spec);
    return 2;
  }
  const auto [iters, seconds, seed_opt, quiet, dump, dump_cd] = parsed.values_;
  g_quiet = quiet;
  g_dump = dump;
  g_dump_cd = dump_cd;
  uint64_t seed = seed_opt;
  if (!seed)
    seed =
        uint64_t(std::chrono::steady_clock::now().time_since_epoch().count()) &
        ~uint64_t(0xf);
  std::printf("graph fuzz : seed %llu , iters %llu%s%s\n",
              (unsigned long long)seed, (unsigned long long)iters,
              seconds ? " ( or time limit )" : "",
              g_dump || g_dump_cd ? " ( dumps on )" : "");
  const auto t0 = std::chrono::steady_clock::now();
  uint64_t done = 0;
  std::mt19937_64 rng(seed);
  for (uint64_t i = 0; i < iters; ++i) {
    fuzz_iteration(rng, seed * 1000003ull + i);
    done++;
    if (seconds && std::chrono::duration_cast<std::chrono::seconds>(
                       std::chrono::steady_clock::now() - t0)
                           .count() >= int64_t(seconds))
      break;
    if (!g_quiet && (done % 50) == 0)
      std::printf("  iter %llu : %llu checks , %llu fails\n",
                  (unsigned long long)done, (unsigned long long)g_checks,
                  (unsigned long long)g_fails);
  }
  std::printf("graph fuzz done : %llu iterations , %llu checks , %llu "
              "fails , div magic %llu checks / %llu fails\n",
              (unsigned long long)done, (unsigned long long)g_checks,
              (unsigned long long)g_fails, (unsigned long long)g_div.checked,
              (unsigned long long)g_div.failed);
  return g_fails ? 1 : 0;
}

} // namespace graph_fuzz_detail_ns

inline int run_graph_fuzz(int argc, char **argv) {
  return graph_fuzz_detail_ns::run_graph_fuzz_impl(
      ::mjz::cmdline_ns::main_args_t::from_argc_argv(argc, argv));
}
// the plain-call form : zero / omitted arguments keep the harness
// defaults ( 200 iterations , the time-based seed ) . the typed values
// are formatted into a command-line string and parsed by the same
// typed spec as the real argv ( no more char** plumbing ) .
inline int run_graph_fuzz(uint64_t iters_ = 0, uint64_t seed_ = 0,
                          bool quiet_ = false, uint64_t seconds_ = 0,
                          bool dump_ = false, bool dump_cd_ = false) {
  std::string cmdline = "graph_fuzz";
  if (iters_) {
    cmdline += " --iters ";
    cmdline += std::to_string(iters_);
  }
  if (seed_) {
    cmdline += " --seed ";
    cmdline += std::to_string(seed_);
  }
  if (seconds_) {
    cmdline += " --seconds ";
    cmdline += std::to_string(seconds_);
  }
  if (quiet_)
    cmdline += " --quiet";
  if (dump_)
    cmdline += " --dump";
  if (dump_cd_)
    cmdline += " --dump-cd";
  return graph_fuzz_detail_ns::run_graph_fuzz_impl(
      ::mjz::cmdline_ns::main_args_t::from_string(cmdline));
}

} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_fuzz_FILE_
