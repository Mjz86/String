# TESTS -- the test-location index ( the organization ask : each function is clearly known where its tests are )

the map is MECHANICAL : every fuzz round file + battery suite
was scanned for the KERNEL SYMBOLS it calls ( the include graph
is useless here -- every TU rides the aggregate import -- so the
call is the truth ) , and each symbol was mapped to the lib file
that declares it . read per lib file : the rounds + the battery
suites that call its kernels ; per round : its family dir + file .
the per-FUNCTION detail ( which exact face a round pins ) lives
in ALGO.md `s verified fields where the entry carries them -- this
file is the file-level reverse map . REGENERATE after any new
round ( scripts/gen_tests_md.py ) .

## the battery ( run_all_graph_tests , the 15 deterministic suites )

- `aes_test.hpp` -- aes.hpp ( the base module )
- `csr_transform_test.hpp` -- csr.hpp
- `deps_family_probe.hpp` -- deps_query.hpp / rdeps_query.hpp / bdeps_query.hpp / udeps_query.hpp / stated_query.hpp
- `div_magic_test.hpp` -- opt/divcert.hpp
- `graph_kernels_test.hpp` -- search / dom / loop / color / sequence / scc / idf ( + the scc-condensed faces ) / analysis_pipeline
- `named_edge_test.hpp` -- csr.hpp ( graph_from_sparse_id_edges_t )
- `opt_kernels_test.hpp` -- opt/* ( the kernel KATs )
- `scc_order_probe.hpp` -- scc.hpp ( the order contract )
- `ssa_destruct_test.hpp` -- ssa_destruct.hpp
- `ssa_unpack_test.hpp` -- ssa.hpp / idf.hpp / ssa_destruct.hpp ( the unpack / dummy-phi round : the one-arg phis at non-IDF homes through placement + rename + uninit + destruct + semantics + the pre-split gate )
- `ssa_opt_test.hpp` -- ssa_opt.hpp
- `ssa_test.hpp` -- ssa.hpp / dom.hpp
- `uvec_test.hpp` -- unordered_vector.hpp ( the base module )
- `graph_user.hpp` -- the graph lib as a user sees it ( mini-ninja )
- `graph_users.hpp` -- the TWENTY-NINE real-world usages ( graph_users/usage_*.hpp -- the 5896cfe round : pkgmgr / ciorch / social / deadlock / sheet / gitdag / blastradius / curriculum ; the diverse round : roadnet ( dijkstra ) / islands ( dsu ) / exams ( coloring ) / oncall ( matching ) / fiber ( mst ) / shipnet ( flow ) / mailroute ( euler ) / backbone ( biconnect ) ; the other-components round ( the 9973b94 ask ) : deploy ( stated_query ) / recycle ( rdeps_query ) / recalc ( udeps_query ) / phis ( ssa + idf ) / lowering ( ssa_destruct ) / registers ( regalloc ) / hotloops ( loop + cd ) / servicemap ( dot + bijective ) ; the all-graph-lib round ( the 4d268e2 ask ) : zeroedge ( the edgeless family ) / filterworks ( the filtered builders + graphize ) / filmset ( the toposort tuple face ) / netlist ( deps_query + bdeps_query direct ) / dishes ( color_timeline + the current regalloc face ) -- every graph/*.hpp family has a direct usage )

## the fuzz corpus ( the sNN sections , in run order )

- `s01` -- `graph_fuzz/dom/s01_dominators_from_entries.hpp` -- dom.hpp
- `s02` -- `graph_fuzz/search/s02_dominance_intervals.hpp` -- search.hpp
- `s03` -- `graph_fuzz/idf/s03_phi_placement.hpp` -- ssa.hpp
- `s04` -- `graph_fuzz/ssa/s04_rename.hpp`
- `s05` -- `graph_fuzz/ssa/s05_phi_operand_correspondence.hpp`
- `s06` -- `graph_fuzz/ssa/s06_uninitialized_reads.hpp` -- ssa.hpp
- `s07` -- `graph_fuzz/ssa_destruct/s07_destruct_semantics.hpp`
- `s08` -- `graph_fuzz/ssa_opt/s08_constant_propagation.hpp` -- opt/ssa_opt.hpp
- `s09` -- `graph_fuzz/ssa_opt/s09_dead_code_elimination.hpp`
- `s10a` -- `graph_fuzz/regalloc/s10a_live_range_scan.hpp` -- csr.hpp, ssa.hpp, opt/ssa_debug.hpp
- `s10b` -- `graph_fuzz/regalloc/s10b_interference_coloring.hpp`
- `s11` -- `graph_fuzz/csr/s11_compress_nodes.hpp` -- csr.hpp
- `s12a` -- `graph_fuzz/scc/s12a_scc_vs_brute.hpp` -- scc.hpp
- `s12b` -- `graph_fuzz/loop/s12b_natural_loops.hpp` -- loop.hpp, search.hpp
- `s12c` -- `graph_fuzz/optimize/s12c_degree_orderings.hpp`
- `s12d` -- `graph_fuzz/bijective/s12d_reorder_roundtrip.hpp` -- bijective.hpp
- `s12e` -- `graph_fuzz/dijkstra/s12e_dijkstra_bellman_ford.hpp` -- dijkstra.hpp
- `s13` -- `graph_fuzz/uint/s13_wide_division.hpp`
- `s14` -- `graph_fuzz/lcm/s14_lazy_code_motion.hpp` -- opt/lcm.hpp
- `s15` -- `graph_fuzz/cd/s15_control_dependence_adce.hpp` -- cd.hpp, dom.hpp
- `s16` -- `graph_fuzz/lcssa/s16_loop_exit_phi_blocks.hpp` -- dom.hpp, idf.hpp, opt/lcssa.hpp
- `s17` -- `graph_fuzz/dependence/s17_gcd_distribution.hpp` -- algo.hpp, csr.hpp, opt/dependence.hpp
- `s18` -- `graph_fuzz/schedule/s18_critical_path_mii.hpp` -- algo.hpp, csr.hpp, opt/schedule.hpp
- `s19` -- `graph_fuzz/constraints/s19_difference_constraints.hpp` -- algo.hpp, opt/constraints.hpp, csr.hpp
- `s20` -- `graph_fuzz/layout/s20_frequencies_layout.hpp` -- csr.hpp, opt/layoutb.hpp
- `s21` -- `graph_fuzz/pressure/s21_live_range_splits.hpp` -- algo.hpp, csr.hpp, opt/pressure.hpp
- `s22` -- `graph_fuzz/shrinkwrap/s22_shrink_wrapping.hpp` -- opt/shrinkwrap.hpp
- `s23` -- `graph_fuzz/bits/s23_known_demanded_bits.hpp` -- opt/bits.hpp
- `s24` -- `graph_fuzz/uint/s24_fixed_dynamic_width.hpp`
- `s25` -- `graph_fuzz/scc/s25_scc_order_contract.hpp` -- algo.hpp, csr.hpp, dom.hpp, reach.hpp, scc.hpp, toposort.hpp
- `s26` -- `graph_fuzz/dijkstra/s26_dijkstra_family.hpp` -- csr.hpp, dijkstra.hpp
- `s27` -- `graph_fuzz/deps/s27_dependency_graph_family.hpp` -- deps_query.hpp, rdeps_query.hpp, stated_query.hpp, udeps_query.hpp
- `s28` -- `graph_fuzz/dot/s28_dot_printer.hpp`
- `s29` -- `graph_fuzz/dsu/s29_disjoint_set_union.hpp` -- dsu.hpp
- `s30a` -- `graph_fuzz/optimize/s30a_edge_ordering.hpp`
- `s30b` -- `graph_fuzz/regalloc/s30b_compact_linear_scan.hpp`
- `s31` -- `graph_fuzz/csr/s31_named_edges.hpp` -- csr.hpp
- `s32a` -- `graph_fuzz/base/s32a_partial_remap_inverse.hpp`
- `s32b` -- `graph_fuzz/csr/s32b_inv_transform_edge_only.hpp`
- `s32c` -- `graph_fuzz/bijective/s32c_index_vector_ranges.hpp` -- bijective.hpp
- `s32d` -- `graph_fuzz/optimize/s32d_transformer_ordering.hpp`
- `s32e` -- `graph_fuzz/csr/s32e_transform_remap.hpp` -- csr.hpp
- `s33` -- `graph_fuzz/dijkstra/s33_early_exit.hpp` -- csr.hpp, dijkstra.hpp
- `s34` -- `graph_fuzz/sequence/s34_sequenced_components_events.hpp` -- algo.hpp, csr.hpp, scc.hpp, toposort.hpp
- `s35` -- `graph_fuzz/deps/s35_error_faces.hpp` -- deps_query.hpp, rdeps_query.hpp, stated_query.hpp, udeps_query.hpp
- `s36a` -- `graph_fuzz/dom/s36a_zero_count_faces.hpp` -- algo.hpp, csr.hpp, dom.hpp, opt/lcm.hpp
- `s36b` -- `graph_fuzz/loop/s36b_zero_sized_headers.hpp` -- dom.hpp, loop.hpp, search.hpp
- `s36c` -- `graph_fuzz/loop/s36c_unreachable_loop_pred.hpp` -- algo.hpp, csr.hpp, dom.hpp, loop.hpp, search.hpp
- `s36d` -- `graph_fuzz/ssa_opt/s36d_out_degree_mask.hpp` -- algo.hpp, csr.hpp
- `s36e` -- `graph_fuzz/ssa_opt/s36e_trivial_phis.hpp` -- algo.hpp, csr.hpp
- `s36f` -- `graph_fuzz/ssa_opt/s36f_merge_self_loop_veto.hpp` -- csr.hpp
- `s36g` -- `graph_fuzz/loop/s36g_zero_intervals.hpp` -- loop.hpp
- `s36h` -- `graph_fuzz/search/s36h_duplicate_visit_order.hpp` -- dom.hpp, search.hpp
- `s37` -- `graph_fuzz/deps/s37_completion_round.hpp` -- deps_query.hpp, rdeps_query.hpp, stated_query.hpp, udeps_query.hpp
- `s38` -- `graph_fuzz/reach/s38_reach_hard.hpp` -- reach.hpp
- `s39` -- `graph_fuzz/search/s39_breadth_first.hpp` -- algo.hpp, csr.hpp, search.hpp
- `s40` -- `graph_fuzz/search/s40_depth_first_intervals.hpp` -- algo.hpp, csr.hpp, search.hpp
- `s41` -- `graph_fuzz/search/s41_unreducibles.hpp` -- csr.hpp, dom.hpp, dsu.hpp, search.hpp
- `s42` -- `graph_fuzz/use_lists/s42_use_lists.hpp` -- algo.hpp, base.hpp, csr.hpp, opt/use_lists.hpp
- `s43` -- `graph_fuzz/ssa_debug/s43_debug_remap.hpp`
- `s44` -- `graph_fuzz/color/s44_coloring_round.hpp` -- algo.hpp, csr.hpp
- `s45a` -- `graph_fuzz/csr/s45a_forest_given_parents.hpp` -- csr.hpp, dom.hpp
- `s45b` -- `graph_fuzz/csr/s45b_edge_lookups.hpp`
- `s45c` -- `graph_fuzz/csr/s45c_inv_forest.hpp` -- csr.hpp
- `s45d` -- `graph_fuzz/csr/s45d_callbacked_inv_forest.hpp` -- csr.hpp
- `s45e` -- `graph_fuzz/bijective/s45e_reorder_range.hpp`
- `s45f` -- `graph_fuzz/csr/s45f_undirect_forest_from_directed.hpp` -- csr.hpp
- `s46a` -- `graph_fuzz/dom/s46a_post_dominators_from_exit.hpp` -- dom.hpp, loop.hpp
- `s46b` -- `graph_fuzz/scc/s46b_scc_with_entry.hpp` -- scc.hpp
- `s46c` -- `graph_fuzz/idf/s46c_inverse_dominance_frontiers.hpp` -- dom.hpp, idf.hpp
- `s46d` -- `graph_fuzz/cd/s46d_post_dominance_frontiers.hpp` -- dom.hpp, idf.hpp
- `s46e` -- `graph_fuzz/idf/s46e_iterated_dominance_frontiers.hpp` -- dom.hpp, idf.hpp
- `s46f` -- `graph_fuzz/loop/s46f_loop_nesting.hpp` -- algo.hpp, csr.hpp, loop.hpp
- `s47` -- `graph_fuzz/sequence/s47_acyclic_kahn.hpp` -- algo.hpp, csr.hpp, toposort.hpp
- `s48` -- `graph_fuzz/flow/s48_flow_family.hpp` -- algo.hpp, csr.hpp, opt/flow.hpp
- `s49` -- `graph_fuzz/cuts/s49_cut_family.hpp` -- algo.hpp, csr.hpp, opt/cut.hpp
- `s50` -- `graph_fuzz/matching/s50_matching_family.hpp` -- algo.hpp, csr.hpp, opt/matching.hpp
- `s51` -- `graph_fuzz/mst/s51_mst_family.hpp` -- algo.hpp, csr.hpp, dsu.hpp, opt/mst.hpp
- `s52` -- `graph_fuzz/biconnect/s52_biconnect_family.hpp` -- algo.hpp, opt/biconnect.hpp, csr.hpp
- `s53` -- `graph_fuzz/euler/s53_euler_family.hpp` -- algo.hpp, csr.hpp, opt/euler.hpp
- `s54` -- `graph_fuzz/distances/s54_distances_family.hpp` -- algo.hpp, csr.hpp, opt/distances.hpp
- `s55` -- `graph_fuzz/rmas/s55_rmas_family.hpp` -- algo.hpp, csr.hpp, opt/rmas.hpp, scc.hpp
- `s56` -- `graph_fuzz/ssa/s56_rename_tables.hpp` -- algo.hpp, csr.hpp, dom.hpp
- `s57` -- `graph_fuzz/ssa_destruct/s57_parallel_copies.hpp` -- algo.hpp, csr.hpp, ssa_destruct.hpp
- `s58` -- `graph_fuzz/base/s58_base_kernels.hpp` -- base.hpp
- `s59` -- `graph_fuzz/degenerate/s59_degenerate_family.hpp` -- algo.hpp, bdeps_query.hpp, opt/biconnect.hpp, csr.hpp, opt/cut.hpp, deps_query.hpp, opt/distances.hpp, opt/euler.hpp, opt/flow.hpp, opt/matching.hpp, opt/mst.hpp, rdeps_query.hpp, opt/rmas.hpp, udeps_query.hpp
- `s60` -- `graph_fuzz/reach/s60_reach_cascade.hpp` -- reach.hpp
- `s61` -- `graph_fuzz/gaps/s61_main_gaps.hpp` -- algo.hpp, opt/bits.hpp, opt/constraints.hpp, csr.hpp, deps_query.hpp, dom.hpp, rdeps_query.hpp, scc.hpp, search.hpp, toposort.hpp, stated_query.hpp, udeps_query.hpp
- `s62` -- `graph_fuzz/gaps/s62_hard_shapes.hpp` -- algo.hpp, opt/biconnect.hpp, csr.hpp, opt/matching.hpp, opt/rmas.hpp
- `s63` -- `graph_fuzz/gaps/s63_resolved_faces.hpp` -- algo.hpp, csr.hpp, opt/euler.hpp, reach.hpp
- `s64` -- `graph_fuzz/diverse/s64_diverse_shapes.hpp` -- algo.hpp, csr.hpp, opt/matching.hpp, reach.hpp, scc.hpp
- `s65` -- `graph_fuzz/opt/s65_opt_kernels.hpp` -- opt/mark.hpp ( the live-sites oracle ; the ren section retired with the old face )
- `s66` -- `graph_fuzz/opt/s66_opt_kernels_2.hpp` -- dom.hpp, opt/cse.hpp, opt/region.hpp
- `s67` -- `graph_fuzz/opt/s67_opt_kernels_3.hpp` -- opt/edge.hpp, opt/linform.hpp, opt/split.hpp
- `s68` -- `graph_fuzz/opt/s68_opt_kernels_4.hpp` -- algo.hpp, csr.hpp, opt/apply.hpp, opt/cse.hpp, opt/fix.hpp, opt/hoist.hpp, opt/inv.hpp, opt/ipa.hpp, ssa_destruct.hpp
- `s70` -- `graph_fuzz/opt/s70_census_kernels.hpp` -- opt/census.hpp
- `s71` -- `graph_fuzz/opt/s71_refaced_kernels.hpp` -- algo.hpp, csr.hpp, opt/shape.hpp
- `s72` -- `graph_fuzz/opt/s72_structure_kernels.hpp` -- algo.hpp, csr.hpp, opt/structure.hpp
- `s73` -- `graph_fuzz/opt/s73_escape_kernels.hpp` -- opt/escape.hpp, opt/mark.hpp
- `s74` -- `graph_fuzz/opt/s74_ipa_route_kernels.hpp` -- csr.hpp, opt/ipa.hpp, opt/route.hpp
- `s75` -- `graph_fuzz/opt/s75_scoped_table_kernels.hpp` -- algo.hpp, opt/biconnect.hpp, csr.hpp, opt/base.hpp, opt/cse.hpp, opt/dse.hpp, opt/mem.hpp, opt/vn.hpp
- `s76` -- `graph_fuzz/idf/s76_callbacked_idf_intervals.hpp` -- opt/biconnect.hpp, csr.hpp, idf.hpp, opt/base.hpp, opt/cse.hpp, search.hpp, ssa.hpp
- `s77` -- `graph_fuzz/opt/s77_gap_fill.hpp` -- opt/dse.hpp
- `s78` -- `graph_fuzz/csr/s78_csr_invariant.hpp` -- algo.hpp, csr.hpp
- `s79` -- `graph_fuzz/opt/s79_value_faces.hpp` -- opt/ai.hpp, opt/alias.hpp, opt/linform.hpp
- `s80` -- `graph_fuzz/opt/s80_table_faces.hpp` -- algo.hpp, csr.hpp, dom.hpp, opt/cfg.hpp, opt/layout.hpp, opt/liveness.hpp, opt/shape.hpp, opt/structure.hpp
- `s81` -- `graph_fuzz/csr/s81_csr_faces.hpp` -- algo.hpp, csr.hpp
- `s82` -- `graph_fuzz/csr/s82_leftovers.hpp` -- algo.hpp, base.hpp, csr.hpp, dom.hpp, scc.hpp, search.hpp, ssa.hpp
- `s83` -- `graph_fuzz/csr/s83_events_twins.hpp` -- algo.hpp, opt/biconnect.hpp, csr.hpp, opt/cut.hpp, opt/distances.hpp, opt/euler.hpp, opt/flow.hpp, opt/matching.hpp, opt/mst.hpp, opt/rmas.hpp
- `s84` -- `graph_fuzz/color/s84_semicolor_round.hpp` -- algo.hpp, base.hpp, csr.hpp
- `s85` -- `graph_fuzz/scc/s85_scc_analysis_round.hpp` -- algo.hpp, csr.hpp, scc.hpp
- `s86` -- `graph_fuzz/idf/s86_idfex_round.hpp` -- algo.hpp, csr.hpp, dom.hpp, idf.hpp ( the condensed faces ) , scc.hpp
- `s87` -- `graph_fuzz/idf/s87_idfex_callers_round.hpp` -- algo.hpp, csr.hpp, dom.hpp, idf.hpp ( the condensed faces ) , scc.hpp, ssa.hpp
- `s88` -- `graph_fuzz/pipeline/s88_analysis_pipeline_round.hpp` -- algo.hpp, csr.hpp, dom.hpp, idf.hpp, loop.hpp, search.hpp
- `s89` -- `graph_fuzz/idf/s89_unpack_seeded_placement.hpp` -- algo.hpp, csr.hpp, dom.hpp, idf.hpp ( the condensed faces ) , scc.hpp, ssa.hpp
- `s90` -- `graph_fuzz/csr/s90_csr_canon_round.hpp` -- csr.hpp ( canonicalize / graphize / the predicate family / get_row_of / the filtered builders / the shrink hook )
- `s91` -- `graph_fuzz/sequence/s91_sequenced_tuple.hpp` -- toposort.hpp ( the tuple face vs the pair face , the brute unit-wave count )
- `s92` -- `graph_fuzz/scc/s92_condensation_dag.hpp` -- scc.hpp ( make_condensation_dag vs the brute closure partition + the crossing rows + the cycle bits )
- `s93` -- `graph_fuzz/color/s93_timeline_packed.hpp` -- color.hpp ( the packed vs the default timeline sweep , the brute max-overlap , the empty sentinel )
- `s94` -- `graph_fuzz/ssa/s94_copy_rename_live_defs.hpp` -- ssa.hpp ( make_copy_rename / calculate_live_defs ) + opt/mark.hpp ( the value-table oracle , the brute BFS closure , the identity bridge )

## the per-lib-file map ( the file -> the rounds / suites that call its kernels )

- algo.hpp -- `battery:graph_kernels_test.hpp`, `battery:named_edge_test.hpp`, `battery:opt_kernels_test.hpp`, `battery:scc_order_probe.hpp`, `battery:ssa_destruct_test.hpp`, `s17`, `s18`, `s19`, `s21` , ... +41 more ( the shared substrate -- called everywhere )
- base.hpp -- `battery:graph_kernels_test.hpp`, `s42`, `s58`, `s82`, `s84`
- bdeps_query.hpp -- `s59`
- opt/biconnect.hpp -- `s52`, `s59`, `s62`, `s75`, `s76`, `s83`
- bijective.hpp -- `battery:graph_kernels_test.hpp`, `s12d`, `s32c`
- opt/bits.hpp -- `battery:opt_kernels_test.hpp`, `s23`, `s61`
- cd.hpp -- `battery:opt_kernels_test.hpp`, `s15`
- opt/constraints.hpp -- `battery:graph_kernels_test.hpp`, `battery:opt_kernels_test.hpp`, `s19`, `s61`
- csr.hpp -- `battery:csr_transform_test.hpp`, `battery:graph_kernels_test.hpp`, `battery:named_edge_test.hpp`, `battery:opt_kernels_test.hpp`, `battery:scc_order_probe.hpp`, `battery:ssa_destruct_test.hpp`, `battery:ssa_opt_test.hpp`, `battery:ssa_test.hpp`, `s10a` , ... +60 more ( the shared substrate -- called everywhere )
- opt/cut.hpp -- `s49`, `s59`, `s83`
- opt/dependence.hpp -- `battery:opt_kernels_test.hpp`, `s17`
- deps_query.hpp -- `battery:deps_family_probe.hpp`, `s27`, `s35`, `s37`, `s59`, `s61`
- dijkstra.hpp -- `battery:graph_kernels_test.hpp`, `s12e`, `s26`, `s33`
- opt/distances.hpp -- `s54`, `s59`, `s83`
- dom.hpp -- `battery:csr_transform_test.hpp`, `battery:graph_kernels_test.hpp`, `battery:opt_kernels_test.hpp`, `battery:scc_order_probe.hpp`, `battery:ssa_test.hpp`, `s01`, `s15`, `s16`, `s25` , ... +18 more ( the shared substrate -- called everywhere )
- dsu.hpp -- `battery:graph_kernels_test.hpp`, `s29`, `s41`, `s51`
- opt/euler.hpp -- `s53`, `s59`, `s63`, `s83`
- opt/flow.hpp -- `s48`, `s59`, `s83`
- idf.hpp ( + the scc-condensed faces ) -- `battery:graph_kernels_test.hpp`, `battery:opt_kernels_test.hpp`, `battery:ssa_test.hpp`, `s16`, `s46c`, `s46d`, `s46e`, `s76`, `s86` , `s89` , ... +2 more ( the shared substrate -- called everywhere )
- opt/layoutb.hpp -- `battery:opt_kernels_test.hpp`, `s20`
- opt/lcm.hpp -- `battery:opt_kernels_test.hpp`, `s14`, `s36a`
- opt/lcssa.hpp -- `battery:opt_kernels_test.hpp`, `s16`
- loop.hpp -- `battery:graph_kernels_test.hpp`, `s12b`, `s36b`, `s36c`, `s36g`, `s46a`, `s46f`, `s88`
- opt/matching.hpp -- `s50`, `s59`, `s62`, `s64`, `s83`
- opt/mst.hpp -- `s51`, `s59`, `s83`
- opt/ai.hpp -- `s79`
- opt/alias.hpp -- `s79`
- opt/apply.hpp -- `s68`
- opt/base.hpp -- `s75`, `s76`
- opt/census.hpp -- `s70`
- opt/cfg.hpp -- `s80`
- opt/cse.hpp -- `s66`, `s68`, `s75`, `s76`
- opt/dse.hpp -- `s75`, `s77`
- opt/edge.hpp -- `s67`
- opt/escape.hpp -- `s73`
- opt/fix.hpp -- `s68`
- opt/hoist.hpp -- `s68`
- opt/inv.hpp -- `s68`
- opt/ipa.hpp -- `s68`, `s74`
- opt/layout.hpp -- `s80`
- opt/linform.hpp -- `s67`, `s79`
- opt/liveness.hpp -- `s80`
- opt/mark.hpp -- `s65`, `s73`, `s94`
- opt/mem.hpp -- `s75`
- opt/region.hpp -- `s66`
- opt/route.hpp -- `s74`
- opt/semicolor.hpp -- `battery:graph_kernels_test.hpp`
- opt/shape.hpp -- `s71`, `s80`
- opt/split.hpp -- `s67`
- opt/structure.hpp -- `s72`, `s80`
- opt/vn.hpp -- `s75`
- opt/pressure.hpp -- `battery:opt_kernels_test.hpp`, `s21`
- rdeps_query.hpp -- `battery:deps_family_probe.hpp`, `s27`, `s35`, `s37`, `s59`, `s61`
- reach.hpp -- `battery:scc_order_probe.hpp`, `s25`, `s38`, `s60`, `s63`, `s64`
- opt/rmas.hpp -- `s55`, `s59`, `s62`, `s83`
- scc.hpp -- `battery:graph_kernels_test.hpp`, `battery:named_edge_test.hpp`, `battery:scc_order_probe.hpp`, `s12a`, `s25`, `s34`, `s46b`, `s55`, `s61`, `s92` , ... +5 more ( the shared substrate -- called everywhere )
- opt/schedule.hpp -- `battery:opt_kernels_test.hpp`, `s18`
- search.hpp -- `battery:csr_transform_test.hpp`, `battery:graph_kernels_test.hpp`, `s02`, `s12b`, `s36b`, `s36c`, `s36h`, `s39`, `s40` , ... +5 more ( the shared substrate -- called everywhere )
- toposort.hpp -- `battery:graph_kernels_test.hpp`, `battery:scc_order_probe.hpp`, `s25`, `s34`, `s47`, `s61`, `s91`
- opt/shrinkwrap.hpp -- `battery:opt_kernels_test.hpp`, `s22`
- ssa.hpp ( + the scc-condensed drivers ) -- `battery:graph_kernels_test.hpp`, `battery:ssa_destruct_test.hpp`, `battery:ssa_opt_test.hpp`, `battery:ssa_test.hpp`, `s03`, `s06`, `s10a`, `s76`, `s82`, `s89` , ... +2 more ( the shared substrate -- called everywhere )
- opt/ssa_debug.hpp -- `battery:ssa_opt_test.hpp`, `s10a`
- ssa_destruct.hpp -- `battery:ssa_destruct_test.hpp`, `s57`, `s68`
- opt/ssa_opt.hpp -- `battery:ssa_opt_test.hpp`, `s08`
- stated_query.hpp -- `battery:deps_family_probe.hpp`, `s27`, `s35`, `s37`, `s61`
- udeps_query.hpp -- `battery:deps_family_probe.hpp`, `s27`, `s35`, `s37`, `s59`, `s61`
- opt/use_lists.hpp -- `s42`

## the gap audit ( no fuzz round + no battery suite calls this file 's kernels )

the hand notes first -- the files whose face names do not ride the
extractor `s prefixes ( stated once , stable ) :

- base.hpp -- the substrate macros / traits -- exercised by every TU by construction ( not a gap )
- color.hpp -- the battery KATs ( graph_kernels_test `s color_tests / semicolor_tests ) + s44 + s10b + s36a + s84 ( the SDP family ) + s93 ( not a gap )
- dot.hpp -- the debug printer -- excluded by design ( the coverage ruling ) ( not a gap )
- inverse.hpp -- the RETIRED empty carrier ( the unreachable-file protocol ) ( not a gap )
- opt/divcert.hpp -- the battery `s div_magic_test suite ( not a gap )
- opt/equi.hpp -- s65 / s71 ( the key-refinement / refaced rounds over refine_by_keys ) ( not a gap )
- opt/interval.hpp -- the iv_ns lattice -- s79 `s value faces + the ai driver rides it ( not a gap )
- opt/ren.hpp -- RETIRED ( the file 's content is empty : build_copy_rename + resolve_capped removed , the sole rename face is ssa.hpp 's make_copy_rename -- s94a 's value-table oracle carries it ) ( not a gap )
- opt/sccp.hpp -- s79 ( sccp_meet `s exhaustive lattice table ) + the engine members ride s08 `s propagation ( not a gap )
- optimize.hpp -- the include aggregator -- no functions ( not a gap )
- regalloc ( the fuzz DIRECTORY graph_fuzz/regalloc/ ) -- the s10a / s10b / s30b rounds ( the interference / coloring family over the liveness faces -- the lib header retired , the faces live in color.hpp ) ( not a gap )
- ssa_rename.hpp -- the RETIRED empty carrier ( the table face lives in the consumer tree ) ( not a gap )

the remaining true gaps ( none today : the corpus reaches every file
either directly or through a fuzzed public face -- the coverage
ruling in ALGO.md `s fuzz-coverage block ) :


