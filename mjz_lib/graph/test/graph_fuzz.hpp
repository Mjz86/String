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
//   - the semicolor round ( s84 ) : the SDP coloring family -- the KMS
//     pipeline ( color_graph_sdp ) and the exponential relaxation (
//     color_graph_sdp_exponential , the spec 's alpha = 5 potential )
//     on the symmetric random graphs and the named shapes : legality (
//     no monochromatic edge ) , the count bounds , the determinism gate
//     ( the same seed answers the same bits -- the self-computed math ,
//     no libm ) , the events phase stream , the junk-target tolerance ,
//     the k / alpha knob sweep ;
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
//   - the degenerate family round ( s59 ) : the empty / lone graphs ,
//     the junk rows ( targets >= n ) and the self loops through every
//     ported family -- the guards the random generators never feed ,
//     each with its hand built invariant ( only the kernels carrying
//     their own junk guards ever meet the junk rows ) .
//   - the reach cascade round ( s60 ) : the shuffled all-pairs
//     can_reach walk over the richer condensations ( 10-28 nodes ,
//     wider out degrees , self loops , duplicate arcs ) vs the brute
//     closure -- the deep may_reach deduction rules fire against a
//     different cold pair every draw .
//   - the main-born gaps round ( s61 ) : the null-EDGE sequence events
//     ( the front-dropped scc rows -- the kept -> null edges ) with
//     the five targeted early exits , the bdeps capacity discipline
//     ( the forced shrink guard and the implicit 2^k-1 flip ) , the
//     optimize duplicate / missing orders , the deps premature-
//     completion blame inside the running wave , the unreachable-node
//     unreducible predicates , the open-chain constraints witness ,
//     the demanded-bits junk read , the already-live DCE seed , the
//     phi pair cycle of ssa destruction and the empty rename .
//   - the hard shapes round ( s62 ) : the irreducible contract break
//     of the reducible FAS engine , the region self loops , the
//     blossom-stem matchings ( the dense non bipartite + the joined
//     odd cycles shapes vs the exact oracle ) and the random
//     undirected biconnect probe ( the bridges vs the brute removal
//     oracle , the junk / self arcs skipped ) .
//
// ------------------------------------------------------------------
// THE COVERAGE FACE ( the s63 / s64 resolution round 's outcome ) :
// 43 of 46 graph files at 100 % gcov line coverage , 51 residual
// lines in the 3 below . the s63 round RESOLVED the s59 - s62
// campaign 's 83 residual lines -- 32 by REMOVAL ( the provably
// dead guards , each with its own proof ) , 2 by NEW FACES ( the
// euler two-ends bail + the gcov line-attribution restructures ) :
//   REMOVED -- the proofs :
//   - biconnect ( 9 ) : the arc-id guards ( the ids are IOTA
//     positions over the offsets -- a row running past edge_count
//     forces a sibling row 's size to underflow , a ~ 2^64 -slot
//     hang : the guard only ever fires inside a non terminating
//     walk ) and the root-leave close ( every biconnected piece
//     closes at a root child 's own close , the LIFO is provably
//     empty at the root pop ) .
//   - matching ( 4 ) : kuhn 's root skip ( a from-scratch run
//     never matches a free root out from under itself ) , the
//     cover walk 's own-pair skip ( the mate 's slot is always
//     already claimed when its left pops -- zr [ mate ] is set at
//     the push ) , the plain-odd queue skip ( every queued odd
//     enters via a melt and the melt folds its base away -- find_
//     ( odd ) == odd never holds ) and blossom 's pre-checked
//     empty ( the wrapper answers ! n first ; the body is a no-op
//     at n == 0 anyway ) .
//   - rmas ( 6 ) : dominates ( a , a ) ( all four callers pre-check
//     a != b ) , the region self-loop guards ( the global pass
//     marks self arcs live == 0 before any region build ) , the
//     reduction 's junk / self guard and the min-equivalent
//     condensation guards ( the scc tarjan holds the clean-rows
//     contract -- junk targets UB there first , the guards can
//     never fire on a well defined run ) .
//   - euler ( 2 ) : the junk arc-id guard ( the underflow proof ,
//     same as biconnect 's ) and the symmetric-rows assert ( a
//     contract break is UB by definition -- firing it is not a
//     state a fuzz can observe ) .
//   - dijkstra ( 1 ) : the std :: align failure assert ( the
//     allocation always carries exactly one alignment unit of
//     slack -- asz == sz + alignm can never fail a power of two
//     alignment ) .
//   - mst ( 1 ) : the seed scan 's tie arm ( the rows are
//     consecutive ascending positions -- a later arc never carries
//     a smaller id ) .
//   - ssa_opt ( 2 ) : run_branch 's exec guard ( every worklist
//     push checks the flag and the pass only flips exec 0 -> 1 )
//     and mark_phi 's live guard ( mark_source dedups the sources ,
//     each phi is pushed exactly once ) .
//   - optimize ( 1 ) : the already-placed skip ( a duplicate
//     order entry corrupts the bucket list into a stale self-loop
//     head -- the skip fires exactly once and then the walk spins
//     forever : it only ever fires inside a NON TERMINATING run )
//   - distances ( 1 ) : the dag kernel 's junk guard ( the
//     cycle-nodes + sequenced-components delegation holds the
//     clean-rows contract , same as rmas ) .
//   - reach ( 4 ) : the empty-scc guards ( the tarjan closes every
//     component around its root -- a row always carries at least
//     the root ) .
//   RESOLVED BY FACES :
//   - euler 's two-ends bail : the two disjoint paths with both
//     ENDS at the low indices ( the s63 round ) .
//   - ssa_destruct 's phi ternary + bijective 's join point : the
//     gcov line-attribution restructures ( the arms already ran ,
//     the counters landed on the merge lines ) .
//   THE REMAINING 51 :
//   - dijkstra ( 9 ) : the MJZ_IF_CONSTEVAL arms ( 350 - 357 /
//     385 - 386 -- the constexpr-evaluation allocation paths , dead
//     in a gcov-instrumented runtime binary BY DESIGN -- the author
//     ' s standing exclusion ) .
//   - reach ( 39 ) : the deep may_reach deduction lattice + the
//     five no-side early outs . the s60 fresh-checker shuffle , the
//     s63 cache-evolution hunt ( 3 rounds on one checker , the
//     traversals mutating the cache / interval state between rounds
//     ) and the s64 diverse classes never fired one -- the banner
//     ' s own contradiction chains cover them , but a REMOVAL needs
//     the signed-wave potential proof ( wave_seq is intlen_t with
//     the structural roots at -1 : the abs-wave discipline is not
//     established ) . they stay until that proof or the author ' s
//     own consult .
//   - udeps ( 1 ) / rdeps ( 1 ) : the uni state machine ' s
//     defuse-succeeded-but-unrecoverable check and the reverse
//     defuse assert ( the blame lands on the bidirectional side --
//     the s61 consumer-ahead face pinned THAT one ) .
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
//   the campaign rounds ( s59 - s64 ) live in the ROUND
//   directories -- degenerate/ reach/ gaps/ diverse/ -- one round
//   spanning many kernel families , beside the per-family layout ;
//   since the resolution round the include block is back in the
//   STRICT numeric section order ( s01 s02 ... s64 ) , the calls
//   always were .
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
// the author 's 543a209 ask : the fuzz lanes run with the lib 's debug
// seat ON ( MJZ_IN_DEBUG_MODE -- the asserts fire ) + the std lib 's
// bounds checks ON ( _GLIBCXX_ASSERTIONS -- the container bounds seat )
// , each guarded the lib 's own way -- a caller who already spelled
// either one keeps theirs ( the #ifndef is the particular way ) . the
// aggregate TU carries the battery side too ( alllib.hpp includes this
// file ) ; the compile-line spellings for the OTHER harnesses ride
// lessons.md + IMPORTANT 's useful-commands block :
//   g++ / clang + libstdc++ : -DMJZ_IN_DEBUG_MODE=1 -D_GLIBCXX_ASSERTIONS
//   clang + libc++        : -DMJZ_IN_DEBUG_MODE=1 -D_LIBCPP_ASSERTIONS=1
#ifndef MJZ_IN_DEBUG_MODE
#define MJZ_IN_DEBUG_MODE 1
#endif
#ifndef _GLIBCXX_ASSERTIONS
#define _GLIBCXX_ASSERTIONS 1
#endif
#include "cmdline.hpp"
#include "graph_fuzz/base/s111_base_stack_views_family.hpp"
#include "graph_fuzz/base/s130_bijective_inv_family.hpp"
#include "graph_fuzz/base/s32a_partial_remap_inverse.hpp"
#include "graph_fuzz/base/s58_base_kernels.hpp"
#include "graph_fuzz/base/s97_spsc_ring.hpp"
#include "graph_fuzz/biconnect/s52_biconnect_family.hpp"
#include "graph_fuzz/bijective/s12d_reorder_roundtrip.hpp"
#include "graph_fuzz/bijective/s32c_index_vector_ranges.hpp"
#include "graph_fuzz/bijective/s45e_reorder_range.hpp"
#include "graph_fuzz/bits/s23_known_demanded_bits.hpp"
#include "graph_fuzz/cd/s15_control_dependence_adce.hpp"
#include "graph_fuzz/cd/s46d_post_dominance_frontiers.hpp"
#include "graph_fuzz/color/s44_coloring_round.hpp"
#include "graph_fuzz/color/s84_semicolor_round.hpp"
#include "graph_fuzz/color/s93_timeline_packed.hpp"
#include "graph_fuzz/constraints/s19_difference_constraints.hpp"
#include "graph_fuzz/csr/s102_builder_pair_round.hpp"
#include "graph_fuzz/csr/s106_csr_builders_family.hpp"
#include "graph_fuzz/csr/s107_csr_edge_ids_family.hpp"
#include "graph_fuzz/csr/s108_csr_predicates_family.hpp"
#include "graph_fuzz/csr/s11_compress_nodes.hpp"
#include "graph_fuzz/csr/s132_forest_edge_sources.hpp"
#include "graph_fuzz/csr/s31_named_edges.hpp"
#include "graph_fuzz/csr/s32b_inv_transform_edge_only.hpp"
#include "graph_fuzz/csr/s32e_transform_remap.hpp"
#include "graph_fuzz/csr/s45a_forest_given_parents.hpp"
#include "graph_fuzz/csr/s45b_edge_lookups.hpp"
#include "graph_fuzz/csr/s45c_inv_forest.hpp"
#include "graph_fuzz/csr/s45d_callbacked_inv_forest.hpp"
#include "graph_fuzz/csr/s45f_undirect_forest_from_directed.hpp"
#include "graph_fuzz/csr/s78_csr_invariant.hpp"
#include "graph_fuzz/csr/s81_csr_faces.hpp"
#include "graph_fuzz/csr/s82_leftovers.hpp"
#include "graph_fuzz/csr/s83_events_twins.hpp"
#include "graph_fuzz/csr/s90_csr_canon_round.hpp"
#include "graph_fuzz/csr/s96_checked_rows.hpp"
#include "graph_fuzz/cuts/s121_cut_matching_family.hpp"
#include "graph_fuzz/cuts/s49_cut_family.hpp"
#include "graph_fuzz/degenerate/s59_degenerate_family.hpp"
#include "graph_fuzz/dependence/s17_gcd_distribution.hpp"
#include "graph_fuzz/deps/s113_deps_query_state.hpp"
#include "graph_fuzz/deps/s114_udeps_query_state.hpp"
#include "graph_fuzz/deps/s115_bdeps_rdeps_state.hpp"
#include "graph_fuzz/deps/s27_dependency_graph_family.hpp"
#include "graph_fuzz/deps/s35_error_faces.hpp"
#include "graph_fuzz/deps/s37_completion_round.hpp"
#include "graph_fuzz/dijkstra/s123_distances_dijkstra_mst.hpp"
#include "graph_fuzz/dijkstra/s12e_dijkstra_bellman_ford.hpp"
#include "graph_fuzz/dijkstra/s26_dijkstra_family.hpp"
#include "graph_fuzz/dijkstra/s33_early_exit.hpp"
#include "graph_fuzz/distances/s54_distances_family.hpp"
#include "graph_fuzz/diverse/s64_diverse_shapes.hpp"
#include "graph_fuzz/dom/s01_dominators_from_entries.hpp"
#include "graph_fuzz/dom/s100_lca_family.hpp"
#include "graph_fuzz/dom/s105_dominator_pred_family.hpp"
#include "graph_fuzz/dom/s109_dominator_faces_family.hpp"
#include "graph_fuzz/dom/s110_dom_intervals_family.hpp"
#include "graph_fuzz/dom/s117_lca_family.hpp"
#include "graph_fuzz/dom/s36a_zero_count_faces.hpp"
#include "graph_fuzz/dom/s46a_post_dominators_from_exit.hpp"
#include "graph_fuzz/dot/s28_dot_printer.hpp"
#include "graph_fuzz/dsu/s122_dsu_scc_order_bits.hpp"
#include "graph_fuzz/dsu/s29_disjoint_set_union.hpp"
#include "graph_fuzz/euler/s120_euler_rmas_family.hpp"
#include "graph_fuzz/euler/s53_euler_family.hpp"
#include "graph_fuzz/flow/s119_flow_family.hpp"
#include "graph_fuzz/flow/s48_flow_family.hpp"
#include "graph_fuzz/fold/s95_fold_gropus.hpp"
#include "graph_fuzz/fuzz_common.hpp"
#include "graph_fuzz/fuzz_graph_gen.hpp"
#include "graph_fuzz/fuzz_oracles.hpp"
#include "graph_fuzz/fuzz_state.hpp"
#include "graph_fuzz/gaps/s104_pattern_dark_map.hpp"
#include "graph_fuzz/gaps/s61_main_gaps.hpp"
#include "graph_fuzz/gaps/s62_hard_shapes.hpp"
#include "graph_fuzz/gaps/s63_resolved_faces.hpp"
#include "graph_fuzz/idf/s03_phi_placement.hpp"
#include "graph_fuzz/idf/s124_ssa_events_idf_family.hpp"
#include "graph_fuzz/idf/s46c_inverse_dominance_frontiers.hpp"
#include "graph_fuzz/idf/s46e_iterated_dominance_frontiers.hpp"
#include "graph_fuzz/idf/s76_callbacked_idf_intervals.hpp"
#include "graph_fuzz/idf/s86_idfex_round.hpp"
#include "graph_fuzz/idf/s87_idfex_callers_round.hpp"
#include "graph_fuzz/idf/s89_unpack_seeded_placement.hpp"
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
#include "graph_fuzz/opt/s116_semicolor_family.hpp"
#include "graph_fuzz/opt/s127_opt_bits_a.hpp"
#include "graph_fuzz/opt/s128_opt_bits_b.hpp"
#include "graph_fuzz/opt/s65_opt_kernels.hpp"
#include "graph_fuzz/opt/s66_opt_kernels_2.hpp"
#include "graph_fuzz/opt/s67_opt_kernels_3.hpp"
#include "graph_fuzz/opt/s68_opt_kernels_4.hpp"
#include "graph_fuzz/opt/s70_census_kernels.hpp"
#include "graph_fuzz/opt/s71_refaced_kernels.hpp"
#include "graph_fuzz/opt/s72_structure_kernels.hpp"
#include "graph_fuzz/opt/s73_escape_kernels.hpp"
#include "graph_fuzz/opt/s74_ipa_route_kernels.hpp"
#include "graph_fuzz/opt/s75_scoped_table_kernels.hpp"
#include "graph_fuzz/opt/s77_gap_fill.hpp"
#include "graph_fuzz/opt/s79_value_faces.hpp"
#include "graph_fuzz/opt/s80_table_faces.hpp"
#include "graph_fuzz/optimize/s126_sccp_ssaopt_optimize.hpp"
#include "graph_fuzz/optimize/s12c_degree_orderings.hpp"
#include "graph_fuzz/optimize/s30a_edge_ordering.hpp"
#include "graph_fuzz/optimize/s32d_transformer_ordering.hpp"
#include "graph_fuzz/pipeline/s88_analysis_pipeline_round.hpp"
#include "graph_fuzz/pressure/s21_live_range_splits.hpp"
#include "graph_fuzz/reach/s118_reach_family.hpp"
#include "graph_fuzz/reach/s38_reach_hard.hpp"
#include "graph_fuzz/reach/s60_reach_cascade.hpp"
#include "graph_fuzz/regalloc/s10a_live_range_scan.hpp"
#include "graph_fuzz/regalloc/s10b_interference_coloring.hpp"
#include "graph_fuzz/regalloc/s30b_compact_linear_scan.hpp"
#include "graph_fuzz/rmas/s55_rmas_family.hpp"
#include "graph_fuzz/scc/s12a_scc_vs_brute.hpp"
#include "graph_fuzz/scc/s25_scc_order_contract.hpp"
#include "graph_fuzz/scc/s46b_scc_with_entry.hpp"
#include "graph_fuzz/scc/s85_scc_analysis_round.hpp"
#include "graph_fuzz/scc/s92_condensation_dag.hpp"
#include "graph_fuzz/schedule/s18_critical_path_mii.hpp"
#include "graph_fuzz/search/s02_dominance_intervals.hpp"
#include "graph_fuzz/search/s125_search_toposort_family.hpp"
#include "graph_fuzz/search/s36h_duplicate_visit_order.hpp"
#include "graph_fuzz/search/s39_breadth_first.hpp"
#include "graph_fuzz/search/s40_depth_first_intervals.hpp"
#include "graph_fuzz/search/s41_unreducibles.hpp"
#include "graph_fuzz/sequence/s34_sequenced_components_events.hpp"
#include "graph_fuzz/sequence/s47_acyclic_kahn.hpp"
#include "graph_fuzz/sequence/s91_sequenced_tuple.hpp"
#include "graph_fuzz/shrinkwrap/s22_shrink_wrapping.hpp"
#include "graph_fuzz/ssa/s04_rename.hpp"
#include "graph_fuzz/ssa/s05_phi_operand_correspondence.hpp"
#include "graph_fuzz/ssa/s06_uninitialized_reads.hpp"
#include "graph_fuzz/ssa/s101_linear_analysis_draft.hpp"
#include "graph_fuzz/ssa/s103_relax_operation.hpp"
#include "graph_fuzz/ssa/s112_def_t_eager_family.hpp"
#include "graph_fuzz/ssa/s129_generic_crtp_family.hpp"
#include "graph_fuzz/ssa/s133_ssa_events_phi_info.hpp"
#include "graph_fuzz/ssa/s56_rename_tables.hpp"
#include "graph_fuzz/ssa/s94_copy_rename_live_defs.hpp"
#include "graph_fuzz/ssa/s99_linear_analysis.hpp"
#include "graph_fuzz/ssa_debug/s43_debug_remap.hpp"
#include "graph_fuzz/ssa_destruct/s07_destruct_semantics.hpp"
#include "graph_fuzz/ssa_destruct/s131_elision_family.hpp"
#include "graph_fuzz/ssa_destruct/s57_parallel_copies.hpp"
#include "graph_fuzz/ssa_opt/s08_constant_propagation.hpp"
#include "graph_fuzz/ssa_opt/s09_dead_code_elimination.hpp"
#include "graph_fuzz/ssa_opt/s36d_out_degree_mask.hpp"
#include "graph_fuzz/ssa_opt/s36e_trivial_phis.hpp"
#include "graph_fuzz/ssa_opt/s36f_merge_self_loop_veto.hpp"
#include "graph_fuzz/uint/s13_wide_division.hpp"
#include "graph_fuzz/uint/s24_fixed_dynamic_width.hpp"
#include "graph_fuzz/use_lists/s42_use_lists.hpp"
#include "ssa_pipeline.hpp"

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
  s105_dominator_pred_family(st);
  s02_dominance_intervals(st);
  s03_phi_placement(st);
  s04_rename(st);
  s05_phi_operand_correspondence(st);
  s06_uninitialized_reads(st);
  s07_destruct_semantics(st);
  s131_elision_family(st);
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
  s91_sequenced_tuple(st);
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
  s93_timeline_packed(st);
  s84_semicolor_round(st);
  { // the s45 round : the forest part draws its own shape
    std::printf("  [s45]\n");
    s45a_forest_given_parents(st);
    fuzz_graph_t g = make_fuzz_graph(rng, seed, 3, 11, 4);
    s45b_edge_lookups(st, g);
    s45c_inv_forest(st, g);
    s45d_callbacked_inv_forest(st, g);
    s45f_undirect_forest_from_directed(st, g);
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
  // the base kernels round ( s58 ) : the base.hpp runtime kernels
  // against their models -- appended at the stream 's end so the
  // earlier sections ' draws are unchanged
  s58_base_kernels(st);
  // the degenerate family round ( s59 ) : the empty / lone / junk /
  // self shapes through every ported family ( the guards the random
  // generators never feed ) -- appended , the stream stays put
  s59_degenerate_family(st);
  // the reach cascade round ( s60 ) : the shuffled all-pairs walk
  // over the richer condensations ( the deep may_reach rules )
  s60_reach_cascade(st);
  // the main-born gaps round ( s61 ) : the null-edge sequence faces
  // , the bdeps capacity discipline , the optimize order faces ,
  // the deps blame wave , the unreachable unreducibles , the open
  // chain witness , the junk read , the live seed , the phi cycle
  // and the empty rename
  s61_main_gaps(st);
  // the hard shapes round ( s62 ) : the irreducible bail , the
  // region self loops , the blossom stems and the biconnect probe
  s62_hard_shapes(st);
  // the resolved faces round ( s63 ) : the two-ends euler bail ,
  // the duplicate order entry and the reach cache-evolution hunt --
  // appended , the stream stays put
  s63_resolved_faces(st);
  // the pattern-dark-map round ( s104 , the 5ebe903 ask : the
  // pattern fuzzes for the coverage ) : the aliased + short edge
  // rows , the ai widening staircase + the give-up + the empty board
  // + the junk preds , the divcert rejects , the alias phi-agree
  // arms , the deps state-space never-called faces , the toposort
  // early-exit event arms -- one deliberate shape per dark family
  s104a_edge_patterns(st);
  s104b_ai_widen_patterns(st);
  s104c_divcert_rejects(st);
  s104d_alias_phi_patterns(st);
  s104e_deps_space_patterns(st);
  s104f_topo_events_patterns(st);
  // the diverse shapes round ( s64 ) : the structural
  // classes ( components / stars / chains / rings / cliques /
  // ladders / layered dags / ring-of-rings ) with the reach ,
  // scc and matching oracles -- appended , the stream stays put
  s64_diverse_shapes(st);
  // the opt kernels round ( s65 ) : the ported mjz opt family 's
  // first lib-side differential campaign -- appended , the stream stays put
  s65_opt_kernels(st);
  // the opt kernels round two ( s66 ) : the second port batch 's
  // campaign -- the cse memo table + fixpoint driver and the
  // region family ( skip flood , loop flags , dead-node remap ) ,
  // differentially against plain references -- appended , the stream
  // stays put
  s66_opt_kernels_2(st);
  // the opt kernels round three ( s67 ) : the third port batch 's
  // campaign -- the linform canonical algebra + the divcert
  // exactness certificate + the edge state query + the split plan ,
  // differentially against plain references -- appended , the
  // stream stays put
  s67_opt_kernels_3(st);
  // the opt kernels round four ( s68 ) : the fourth port batch 's
  // campaign -- the fix driver + the hoist plan + the apply spine +
  // the ipa census , plus the FIRST rounds for the ssa-destruction
  // callback faces ( resolve_parallel_copies ,
  // calculate_edge_splits ) -- appended , the stream stays put
  s68_opt_kernels_4(st);
  // the census family round ( s70 ) : the D-audit 's new kernels --
  // the census tables , the defs-in-region mask , the innermost-first
  // header order -- differentially against plain reference loops .
  // appended , the stream stays put .
  s70_census_kernels(st);
  // the refaced kernels round ( s71 ) : for_each_exit_edge ( the CSR
  // edge-index identity , the arity-3 parallel-arc face ) +
  // refine_by_keys ( the canonical sort face vs the retired pairwise
  // engine as the reference ) . appended , the stream stays put .
  s71_refaced_kernels(st);
  // the structure kernels round ( s72 ) : opt/structure.hpp -- the CFG
  // structure classification ( the loop form ladder , the if / else
  // diamond , the whole structure plan with the irreducible mask )
  // against the brute references ( the CHK dominators , the avoid-h
  // loop rows , the reversed-graph fixpoint ) . appended , the stream
  // stays put .
  s72_structure_kernels(st);
  s73_escape_kernels(st);
  s74_ipa_route_kernels(st);
  s75_scoped_table_kernels(st);
  s76_callbacked_idf_intervals(st);
  s77_gap_fill(st);
  // the csr invariant round ( s78 ) : the author 's dc7b7df ask --
  // the constructive guarantee ( make_basic_forest output holds ) +
  // the brute twin of the four checks against the mutation battery
  // ( the empty arm , the row-0 begin , the tail bound , the
  // sortedness ) . appended , the stream stays put .
  std::printf("  [s78]\n");
  s78_csr_invariant(st);
  // the aaf57dd coverage ask ( s79-s80 ) : the opt family 's value
  // faces ( the interval lattice , the linform scale/cost , sccp 's
  // meet , vn 's mixed key , divcert 's certificate , ai 's fixpoint
  // + edge query , alias 's fixpoint , constraints ' sentinel ) and
  // the table faces ( liveness + interference , shape , layout ,
  // structure , the cfg splice plan , inv 's outside pred ) -- the
  // audit 's real gaps . appended , the stream stays put .
  std::printf("  [s79]\n");
  s79_opt_value_faces(st);
  std::printf("  [s80]\n");
  s80_opt_table_faces(st);
  // the s81-s82 continuation : csr.hpp 's direct faces ( the bijection
  // twins , the data map family , the row rekeys , the view plumbing )
  // and the audit 's leftovers ( the ssa transpose family + the
  // grouped forest , the eliminations , the thin scc faces , the
  // classifier , bijective 's view , the word stack ) . appended .
  std::printf("  [s81]\n");
  s81_csr_faces(st);
  std::printf("  [s82]\n");
  s82_leftovers(st);
  // the s83 round : the events twins -- every _events face of the
  // combinatorics + walk families ( euler / mst x3 / flow x3 /
  // matching x2 / biconnect x2 / cut x3 / rmas x2 / distances x3 ) ,
  // the answer-equality differential vs the plain faces + the event
  // stream closures . appended .
  std::printf("  [s83]\n");
  s83_events_twins(st);
  // the s85 round : the author 's new components -- the scc analysis
  // family ( with_index / the mechanical analysis / the canonical canon
  // analysis ) against the brute condensation oracles + the degenerate
  // shapes on the same lambdas , the csr joined_edge_range flat walk ,
  // and the named-edge builder 's remove_duplicate_edges knob against
  // the kept-pair oracle . appended , the stream stays put .
  s85_scc_analysis_round(st);
  s92_condensation_dag(st);
  // the s86 round : the author 's idf experiment ( the condensed
  // faces in idf.hpp ) -- the condensed iterated-df face over the
  // df-graph 's canon condensation ( the pq walk GONE in the collect --
  // the pq verdict rode : the reads are the fifo 's ) , the scc_has_cycle
  // emission bit -- against the plain kernel 's answer-set oracle + the
  // has_cycle brute scan + the buffer reuse / zero-out discipline + the
  // degenerate shapes . appended , the stream stays put .
  s86_idfex_round(st);
  // the s87 round : the idf CALLER faces -- the blocks-of-phis /
  // phis-of-block condensed face against the plain family on the live
  // cfg-derived dfs + the random forests with random write rows ( the
  // rows compare as sets ) , plus the condensed kernel 's returned
  // emission-count oracle ( the count = the callback rides ) . appended ,
  // the stream stays put .
  s87_idfex_callers_round(st);
  // the s88 round : THE SIMPLE ANALYSIS PIPELINE ( analysis_pipeline.hpp
  // , the one-call analysis bundle ) -- the delegation identity ( every
  // member equals its own direct kernel call ) + the independent idom
  // reference over the virtual root + the definition oracles ( the
  // frontiers , the loop flood ) + the entries twin + the degenerate
  // shapes . appended , the stream stays put .
  s88_analysis_pipeline_round(st);
  // the s89 round : THE UNPACK-SEEDED PLACEMENT -- the two-range IDF
  // faces ( the ordinary seeds + the unpack writes , both plain index
  // ranges , the answer IDF ( D u U ) u U ) against the definition
  // closure ( the brute DF over the reference dominance ) and the
  // algebraic identity ( the one-range kernel + the u U union ) --
  // the plain / vector / callbacked / scc-condensed kernels , the
  // blocks-of-phis families with the aligned unpack forest , the
  // for_each pair , the default-empty back-compat identity , the
  // duplicate + out-of-range tolerance . appended , the stream stays
  // put .
  s89_unpack_seeded_placement(st);
  // the s90 round : the author 's new csr faces ( the 5896cfe collect )
  // -- canonicalize / graphize against the per-row oracles ( sort +
  // dedup + junk drop vs the junk drop alone ) , the predicate family
  // ( is_graph / is_sorted_unique_graph / is_canon_graph ) against the
  // brute scans , get_row_of , the filtered builders ( both inv faces )
  // against the hand-filtered oracles , the span-backed forest through
  // the subspan branch of the shrink hook , the shrink hook 's four
  // faces ( resize / subspan / the user hook / the -1 fallback ) + the
  // degenerate shapes on the same lambdas . appended , the stream stays
  // put .
  s90_csr_canon_round(st);
  // the s94 round : the author 's two new faces ( his e727fcb + 1d333b1
  // asks ) -- graph/ssa.hpp 's make_copy_rename against the value-table
  // interpreter ( the old-face differential retired with opt/ren.hpp 's
  // removal , the author 's 2d806e3 call ) , and calculate_live_defs
  // against the brute BFS closure + the identity bridge vs opt/mark.hpp
  // 's calculate_live_sites ( the e4644fa promotion probe in-tree ) ,
  // the junk guards and the degenerate shapes on the same lambdas .
  // appended , the stream stays put .
  s94_copy_rename_live_defs(st);
  // the s95 round : the author 's new fold ( his f8accb3 ask ) --
  // calculate_equal_expression_gropus vs refine_by_keys ( the
  // identity-seeded all-candidates differential -- the two faces are
  // each other 's transpose ) + the independent comparator oracle
  // over random total preorders + the degenerate shapes ( the empty
  // domain , the lone expression , the all-equal / all-distinct
  // folds ) . appended , the stream stays put .
  s95_fold_gropus(st);
  // the s96 round : the checked row seats ( the 29fb993 faces ) --
  // the in-range rows equal the unchecked twins element-wise , the
  // out-of-range seats answer the empty row ( the bounds at
  // { edge_count , 0 } ) , the toes pair rides the same differential .
  // appended , the stream stays put .
  s96_checked_rows(st);

  // the s102 round : the author 's 3dfa1cc rider ( the new csr builder
  // faces ) -- the direct split ( basic_forest_sizes + the fill 's
  // offset seats + the reworked make + the pass twin + the append )
  // against the naive rows oracle , THE PAIR ( the setup + the ends )
  // in both arms against the hand bucket twin : the callback contract
  // ( the per-slot sizes + the per-row brackets + the ordinals + the
  // slots ) , the + 1 scratch seat ( the shifted hand , the ends '
  // self-heal -- the pop_back 's arena twin ) , the no-sentinel view
  // ( the starts + the EXACT fill -- invariant ( ) pins it , the
  // 99710bb + d86caea + e7e5df5 ruling ) , the RECTANGULAR draws (
  // many rows into few slots -- the sweep 's own shape , the prefix
  // rides the slots not the rows ) + the junk skip + the degenerate
  // empties + the undirect arm 's 3-arg map against the hand twin .
  // appended , the stream stays put .
  std::printf("  [s102]\n");
  s102_builder_pair_round(st);

  // the s97 round : the spsc ring ( the a80cb75 stdin-pump seat ) --
  // the deque-model rounds on the random-capacity seats + the live
  // producer/consumer fifo oracle through the 16k seat . appended ,
  // the stream stays put .
  s97_spsc_ring(st);

  // the s99 round : the linear analysis kernel ( the 3a4626f + f411646
  // asks : the consensus model ) -- the pinned seats + the jacobi
  // differential + the lattice invariants . appended , the stream
  // stays put .
  s99_linear_analysis(st);
  // the s100 round : the dom_lca family ( the least common dominator
  // as an O ( 1 ) query ) -- the cfg pair differential against the CHK
  // walk-up oracle , the euler events laws ( the +-1 invariant , the
  // 2r-1 length , the first-occurrence depth ) , and the junk parents
  // decode contract . appended , the stream stays put .
  s100_lca_family(st);
  // the s101 round : the rewrite model ( the author 's 4b485f9 ask -- the
  // draft made working in the original + the brute-force op+target
  // oracle ) : the pinned seats ( the impure chain , the argument , the
  // const , the cyclic pair + the row common target ) + the random
  // differential ( the CHK idoms , the jacobi words , the walk-up lca )
  // . appended , the stream stays put .
  s101_linear_analysis_draft(st);
  // the s103 round : THE RELAX OPERATION PASS ( the adf4f60 ask : the
  // missing fuzz seat ) -- the two-phase model ( the compile-time probe
  // cut + the mid-flight fold ) , the re-deriving callback under the
  // 5529d91 contract ( the options lattice excludes the impure bit ) vs the
  // independent Jacobi oracle , the per-def contract checks ( the targets /
  // the monotone shrink / the unreducible barrier / the idempotence valve )
  // + the motivating mul-demotion pin . appended , the stream stays put .
  s103_relax_operation(st);
  // the s106-s112 coverage round : the per-family seats for the
  // functions that had no fuzz -- the csr builder family ( s106 : the
  // sizes/pass split , the edgeless trio , the inv-csr pair , the
  // callbacked builder , the filtered twins , the undirect family ,
  // the parents-includes , the data-map family , the bijection twins
  // , the named-edge ctor ) + the edge-id conversion family ( s107 )
  // + the predicate/view/transform faces ( s108 ) + the dominator
  // kernel 's OTHER faces ( s109 : from_entry / and_ranges / the impl
  // core / the pred overloads ' singleton boards / the sorted-sccs
  // face / the post twins ) + the dominance interval + depth faces
  // ( s110 ) + the base views / word stack / worklist faces ( s111 )
  // + the def_t packing / lattice join / eager faces + the scoped
  // block walk ( s112 ) . appended , the stream stays put .
  s106_csr_builders_family(st);
  s107_csr_edge_ids_family(st);
  s108_csr_predicates_family(st);
  s109_dominator_faces_family(st);
  s110_dom_intervals_family(st);
  s111_base_stack_views_family(st);
  s112_def_t_eager_family(st);
  // the s113-s128 coverage round : the remaining families that had no
  // fuzz -- the deps state machine trio ( s113 deps_query 57 / s114
  // udeps 48 / s115 bdeps+rdeps 38 ) + the semicolor math/color
  // kernels ( s116 23 ) + the lca leftovers ( s117 15 ) + the reach
  // family ( s118 17 ) + the max-flow family ( s119 15 ) + the euler
  // + rmas kernels ( s120 26 ) + the cut/matching/biconnect family
  // ( s121 29 ) + the dsu/scc/order/loop/cd/fold/bijective/color/dot
  // kernels ( s122 35 ) + the distances/dijkstra/A*/mst family ( s123
  // 24 ) + the ssa events/rename/destruct/edge-class/idf/phi family
  // ( s124 28 ) + the search/toposort/stated-query family ( s125 25 )
  // + the sccp/ssa-opt/optimize family ( s126 21 ) + the opt small
  // kernels A ( s127 28 : bits/census/constraints/dependence/divcert/
  // edge/fix/hoist/ipa/lcm/liveness/cse/layoutb/ai ) + the opt small
  // kernels B ( s128 32 : pressure/route/schedule/split/ssa_debug/
  // escape/inv/lcssa/linform/mem/shrinkwrap/apply/cfg/dse/vn/region/
  // use_lists/structure ) . appended , the stream stays put .
  s113_deps_query_state(st);
  s114_udeps_query_state(st);
  s115_bdeps_rdeps_state(st);
  s116_semicolor_family(st);
  s117_lca_family(st);
  s118_reach_family(st);
  s119_flow_family(st);
  s120_euler_rmas_family(st);
  s121_cut_matching_family(st);
  s122_dsu_scc_order_bits(st);
  s123_distances_dijkstra_mst(st);
  s124_ssa_events_idf_family(st);
  s125_search_toposort_family(st);
  s126_sccp_ssaopt_optimize(st);
  s127_opt_bits_a(st);
  s128_opt_bits_b(st);
  // the 44th round : the author 's CRTP rework -- the generic face
  // ( the zero-copy adapter riding def_linear_analysis_generic_t over
  // the user 's own rows + the self-CRTP result faces + the small
  // faces + the words differential vs the sweep + the oracle ) .
  // appended , the stream stays put .
  s129_generic_crtp_family(st);
  // the 45th round : the 6080d24 library faces -- the
  // range_bijective_inv two-arg overload ( the explicit result size ,
  // the bounds-guarded junk ids , the generalized input ranges ) +
  // the reworked one-arg wrapper , against the backwards-walk mirror
  // ( the pinned boards + the filter / take_while pipelines + the
  // constexpr pins ) . appended , the stream stays put .
  s130_bijective_inv_family(st);
  // the 50th round : the author 's 4d258cc ask ( " fuzz test and
  // cocument the changes since 84543521837b365169a4b17402f931a70c2802c8
  // " ) -- basic_forest_t 's make_from_of_edges / make_source_of_edges
  // ( the reverse-walk from-array ) against the forward oracle + the
  // dedup_worklist_t inheritance rework ( the wrapper 's kernel member
  // GONE , the public face inherited ) + the pop () alias , the pops
  // alternating both spellings on the same FIFO mirror . appended ,
  // the stream stays put .
  s132_forest_edge_sources(st);
  // the 52nd round : the author 's db354de ask ( " look at the commit ,
  // fuzz test and doc the new componewnts " ) -- the ssa_events family
  // ( calculate_pred_blocks_of_var + the read_and / or / xor variants ,
  // for_each_event_of_block 's four counters + every callback arg ,
  // make_new_source_of_event_counts / _out / _pass -- the filtered
  // rebuild over the kept blocks ) + make_phi_user_of_source (
  // ssa_phi_info.hpp , the phi user forest per source , the dup
  // operands , the junk guards ) , against the brute oracles . appended
  // , the stream stays put .
  s133_ssa_events_phi_info(st);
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
  // the author 's 05fec20 ask : the stacktrace handler rides every
  // campaign ( the lib 's panic slot + the bounds-abort signal -- the
  // firing seats name themselves in the logs )
  install_fuzz_panic_handlers_();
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

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face .
// the historical run_* spellings stay ( the callers keep compiling ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_fuzz(int argc, char **argv) {
  return run_graph_fuzz(argc, argv);
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_fuzz_FILE_
