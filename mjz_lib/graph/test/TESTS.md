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

## the battery ( run_all_graph_tests , the 18 deterministic suites )

- `minijz_compiler.hpp` -- THE EQUATION-OPTIMIZING COMPILER ( the ce338e0 ask , the fourteenth session ; the taxonomy round , the fifteenth ) -- a STANDALONE seat ( not part of run_all_graph_tests , the playground pattern ) : the mini language ( assigns / if / while , input ( ) / print ( ) ) lowers to a CFG , the repo 's own kernels ( calculate_dominators_from_entry + calculate_dominance_frontiers_given_dominators + calculate_phis_of_block ) place the phis , a Cytron dom-order rename builds the SSA def graph , def_linear_analysis_result_t :: make_oracle + make ( the oracle == the sweep criterion , every program ) compute the words , THE TWO-PASS SEEDING ( the author 's ask chain : first analize what the targets should be , use update_dominance_scc_analysis 's result to build the seed -- the probe pass answers the operands ' constness , the mul seeds r cut BOTH-NON-CONST ? poly else mul ) , THE COMPOSED WORD per print site ( the join of the own class down the target chain -- ADD / MUL / ADD_MUL the linear transformation / POLY the mul by non const , the author 's taxonomy statement ) , the symbolic walk emits the OPTIMIZED MODEL AS A FUNCTION per print site ( the exact univariate polynomial when + - * over one input admits it , the honest general otherwise ) -- the gate : run_minijz_compiler_test ( ) 0 on pass ( the five demos + the exact-poly / const-fold / branch-join / loop / two-parameter pinned seats + THE TAXONOMY SEAT ( the seven expressions : x+1 add , 2*x mul , 2*x+3 and 2*(x+1) add_mult , x*x , (x+1)^2 and y=x*x+2*x+1 poly -- the 430600d ruling ) + THE DIFFERENTIAL : the interpreted output == the model at the sample inputs ) ; THE FUZZ run_minijz_compiler_fuzz ( tax , progs , seed ) ( the 25145a9 ask ) : the univariate taxonomy draws ( the AST-level oracle vs the composed word + the differential ) + the random programs ( the eager == fixpoint + the differential ) -- the standing windows 2000/400 x three seeds / 0 failures ; the CLI face run_minijz_main ( argc , argv ) rides the three-line driver TU
- `aes_test.hpp` -- aes.hpp ( the base module )
- `csr_transform_test.hpp` -- csr.hpp
- `deps_family_probe.hpp` -- deps_query.hpp / rdeps_query.hpp / bdeps_query.hpp / udeps_query.hpp / stated_query.hpp
- `div_magic_test.hpp` -- opt/divcert.hpp
- `graph_kernels_test.hpp` -- search / dom / loop / color / sequence / scc / idf ( + the scc-condensed faces ) / analysis_pipeline
- `named_edge_test.hpp` -- csr.hpp ( graph_from_sparse_id_edges_t )
- `lca_test.hpp` -- opt/lca.hpp ( the O ( 1 ) LCA / least-common-dominator seats : the all-pairs matrix , the multi-root + unreachable none seats , the junk decode , the cycle , the empty , the dominator integration )
- `opt_kernels_test.hpp` -- opt/* ( the kernel KATs )
- `scc_order_probe.hpp` -- scc.hpp ( the order contract )
- `ssa_destruct_test.hpp` -- ssa_destruct.hpp
- `ssa_unpack_test.hpp` -- ssa.hpp / idf.hpp / ssa_destruct.hpp ( the unpack / dummy-phi round : the one-arg phis at non-IDF homes through placement + rename + uninit + destruct + semantics + the pre-split gate )
- `ssa_opt_test.hpp` -- ssa_opt.hpp
- `ssa_test.hpp` -- ssa.hpp / dom.hpp
- `uvec_test.hpp` -- unordered_vector.hpp ( the base module )
- `graph_user.hpp` -- the graph lib as a user sees it ( mini-ninja )
- `graph_users.hpp` -- the SEVENTY-TWO real-world usages ( graph_users/usage_*.hpp -- the 5896cfe round : pkgmgr / ciorch / social / deadlock / sheet / gitdag / blastradius / curriculum ; the diverse round : roadnet ( dijkstra ) / islands ( dsu ) / exams ( coloring ) / oncall ( matching ) / fiber ( mst ) / shipnet ( flow ) / mailroute ( euler ) / backbone ( biconnect ) ; the other-components round ( the 9973b94 ask ) : deploy ( stated_query ) / recycle ( rdeps_query ) / recalc ( udeps_query ) / phis ( ssa + idf ) / lowering ( ssa_destruct ) / registers ( regalloc ) / hotloops ( loop + cd ) / servicemap ( dot + bijective ) ; the all-graph-lib round ( the 4d268e2 ask ) : zeroedge ( the edgeless family ) / filterworks ( the filtered builders + graphize ) / filmset ( the toposort tuple face ) / netlist ( deps_query + bdeps_query direct ) / dishes ( color_timeline + the current regalloc face ) ; the opt round : the sixteen opt families ( cut / distances / constraints / dependence / rmas / schedule / pressure / liveness / mark / escape / equi / hoist+inv / region / shape / layout+layoutb / ai+interval ) ; THE TUI ROUND ( the 9403fa9 ask ) : mazeguard ( dijkstra A* ) / evacmap ( reach ) / gridfault ( dom ) / streetfair ( scc ) / metroload ( loop ) / genomes ( bijective ) / watchtower ( search ) / shaderjit ( color regalloc ) + marquee ( bits ) / copydesk ( dse ) / baggage ( vn ) / vendomat ( cse ) / coldsnap ( alias ) / stockzone ( census ) / liftcab ( route ) / conveyor ( apply ) -- every project carries a deterministic TUI frame renderer , the gallery face is tui_frames.hpp )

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
- `s95` -- `graph_fuzz/fold/s95_fold_gropus.hpp` -- fold.hpp ( calculate_equal_expression_gropus : the refine_by_keys transpose differential + the CSR row invariants ) + opt/equi.hpp ( the one-round grouping bridge )

## the per-lib-file map ( the file -> the rounds / suites that call its kernels )

- fold.hpp -- `s95` ( calculate_equal_expression_gropus : the refine bridge + the comparator oracle ) + the no-I standalone gate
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
- dijkstra.hpp ( + the two ecf9743 family headers -- dijkstra_shortest_path / dijkstra_A_start , each self-contained , dijkstra.hpp the aggregate ) -- `battery:graph_kernels_test.hpp`, `s12e`, `s26`, `s33`
- opt/distances.hpp -- `s54`, `s59`, `s83`
- dom.hpp ( + the two ecf9743 family headers -- dom_dominators / dom_forest , each self-contained , dom.hpp the aggregate ) -- `battery:csr_transform_test.hpp`, `battery:graph_kernels_test.hpp`, `battery:opt_kernels_test.hpp`, `battery:scc_order_probe.hpp`, `battery:ssa_test.hpp`, `s01`, `s15`, `s16`, `s25` , ... +18 more ( the shared substrate -- called everywhere )
- dsu.hpp -- `battery:graph_kernels_test.hpp`, `s29`, `s41`, `s51`
- opt/euler.hpp -- `s53`, `s59`, `s63`, `s83`
- opt/flow.hpp -- `s48`, `s59`, `s83`
- idf.hpp ( + the scc-condensed faces ) ( + the two ecf9743 family headers -- idf_frontiers / idf_iterated , each self-contained , idf.hpp the aggregate ) -- `battery:graph_kernels_test.hpp`, `battery:opt_kernels_test.hpp`, `battery:ssa_test.hpp`, `s16`, `s46c`, `s46d`, `s46e`, `s76`, `s86` , `s89` , ... +2 more ( the shared substrate -- called everywhere )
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
- graph/ssa_linear_analysis.hpp -- `s101` ( the whole model : the drivers + the def_t vocabulary sweep -- the 21st session 's every-function extension , every face of the header carries a fuzz seat ) + `battery:minijz_compiler.hpp` ( the compiler calls join_op only )
- opt/shape.hpp -- `s71`, `s80`
- opt/split.hpp -- `s67`
- opt/structure.hpp -- `s72`, `s80`
- opt/vn.hpp -- `s75`
- opt/pressure.hpp -- `battery:opt_kernels_test.hpp`, `s21`
- rdeps_query.hpp -- `battery:deps_family_probe.hpp`, `s27`, `s35`, `s37`, `s59`, `s61`
- reach.hpp ( RETIRED from the ecf9743 breakdown -- one struct , no split ; the MIT banner landed with the round ) -- `battery:scc_order_probe.hpp`, `s25`, `s38`, `s60`, `s63`, `s64`
- opt/rmas.hpp -- `s55`, `s59`, `s62`, `s83`
- scc.hpp ( + the two ecf9743 family headers -- scc_components / scc_analysis , each self-contained , scc.hpp the aggregate ) -- `battery:graph_kernels_test.hpp`, `battery:named_edge_test.hpp`, `battery:scc_order_probe.hpp`, `s12a`, `s25`, `s34`, `s46b`, `s55`, `s61`, `s92` , ... +5 more ( the shared substrate -- called everywhere )
- opt/schedule.hpp -- `battery:opt_kernels_test.hpp`, `s18`
- csr.hpp ( + the 29fb993 checked row seats -- s96 's 40-round differential : the in-range twins element-wise + the out-of-range empty row ; + the 3dfa1cc pair round -- s102 : the new builder decomposition fuzzed , the spanned family removed ) -- `battery:csr_transform_test.hpp`, `battery:graph_kernels_test.hpp`, `battery:named_edge_test.hpp`, `s45c`, `s45d`, `s45f`, `s81`, `s90`, `s96`, `s102` , ... the shared substrate -- called everywhere
- search.hpp ( + the four ecf9743 family headers -- search_breadth_first / search_depth_first / search_dominance_intervals / search_unreducibles , each self-contained , search.hpp the aggregate ) -- `battery:csr_transform_test.hpp`, `battery:graph_kernels_test.hpp`, `s02`, `s12b`, `s36b`, `s36c`, `s36h`, `s39`, `s40` , ... +5 more ( the shared substrate -- called everywhere )
- toposort.hpp ( + the two ecf9743 family headers -- toposort_scc / toposort_acyclic , each self-contained , toposort.hpp the aggregate ) -- `battery:graph_kernels_test.hpp`, `battery:scc_order_probe.hpp`, `s25`, `s34`, `s47`, `s61`, `s91`
- opt/shrinkwrap.hpp -- `battery:opt_kernels_test.hpp`, `s22`
- ssa.hpp ( + the six 62efa30 family headers -- ssa_phi_placement / ssa_events / ssa_rename / ssa_edge_class / ssa_copy_propagate / ssa_live , each self-contained , ssa.hpp the aggregate ) -- `battery:graph_kernels_test.hpp`, `battery:ssa_destruct_test.hpp`, `battery:ssa_opt_test.hpp`, `battery:ssa_test.hpp`, `s03`, `s06`, `s10a`, `s76`, `s82`, `s89` , ... +2 more ( the shared substrate -- called everywhere )
- opt/ssa_debug.hpp -- `battery:ssa_opt_test.hpp`, `s10a`
- ssa_destruct.hpp -- `battery:ssa_destruct_test.hpp`, `s57`, `s68`
- opt/ssa_opt.hpp -- `battery:ssa_opt_test.hpp`, `s08`
- graph_users/tui_comp/ ( the 32-project competition , the a2b2af5 ask ) -- `battery:graph_users.hpp` ( the eight agent aggregates , 33 projects / 1,089 facts / 93,002 self-fuzz checks / 462 audited frames -- the judge 's own re-run , JUDGMENT.md carries the verdict ) ; the gallery face is graph_users/tui_comp/tui_comp_frames.hpp
- graph_users/tui_lattice_comp/ ( the 35th round 's directly-authored 4x4 fleet , the 170b12c/64dcd9e asks ) -- its own judge TU ( all 16 headers ONE translation unit + the 16 frame audits : 152 facts / ~13,150 self-fuzz checks / 192 frames -- 0 of 20 seats , JUDGMENT.md ) ; the reference fleet the subagent round rode against
- graph_users/tui_wonder_comp/ ( THE 845a31a SUBAGENT-RUN " CORRECT WAY " ROUND , the 8x4 fleet through the real --subsetup seats ) -- its own judge TU ( scripts/judge_wonder.cpp : all 32 game headers + the 8 aggregates in ONE translation unit , strict clang-19 no-I , MALLOC_CHECK_=3 : 571 facts / 119,843 self-fuzz checks / 384 frames -- 0 of 40 seats , JUDGMENT.md carries the podium + the finds ledger incl. the join_lattice singleton-{CPY} round-trip break )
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
- opt/lca.hpp -- s100 ( graph_fuzz/dom/s100_lca_family.hpp ) + the battery `s lca_test suite ( not a gap )
- opt/ren.hpp -- RETIRED ( the file 's content is empty : build_copy_rename + resolve_capped removed , the sole rename face is ssa.hpp 's make_copy_rename -- s94a 's value-table oracle carries it ) ( not a gap )
- opt/sccp.hpp -- s79 ( sccp_meet `s exhaustive lattice table ) + the engine members ride s08 `s propagation ( not a gap )
- optimize.hpp -- the include aggregator -- no functions ( not a gap )
- regalloc ( the fuzz DIRECTORY graph_fuzz/regalloc/ ) -- the s10a / s10b / s30b rounds ( the interference / coloring family over the liveness faces -- the lib header retired , the faces live in color.hpp ) ( not a gap )
- s98 ( graph_fuzz/ssa/s98_linear_analysis.hpp ) -- RETIRED ( the author 's a6be469 ask : the fuzz targeted the wrong model -- the compcost pair-join that merged different vars and the condition seat the new model replaces ; the kernel it targeted never existed as code ) .
- s101 ( graph_fuzz/ssa/s101_linear_analysis_draft.hpp ) -- THE DEFINITION-AS-ORACLE MODEL ( the c972928 round : the ladder + the current-word const seat + the target-arg skip + the alias rule + the accumulate head + THE COPY-TARGET EXTENSION -- the single-arg alias chains walked to the first non-copy def , the op never adopted , the 1-arg contract , the arity break = the uninit word , the degenerate impure-free loop = the constlike fold , the dominance guard retired -- mirrored in the classifier + the fold helper ) : the brute-force op+target oracle ( the independent CHK idoms over the usage graph with the impures-only entry set + the IN-PLACE gauss-seidel words sweep ) + the pinned seats ( the impure chain with the non-visited fold , the sin-of-impure purity -- the dead barrier , the const 's impure-dependence seat -- the b3d4068 ruling : the const answers the uninit , the terminal word ; the 2cf5662 ruling : the uninit never changes , the impure 's own idiom , the non-visited trio , the cyclic pair with the live targets , the many-arg-copy uninit , the degenerate copy loop , the copy-chain extension , the copy-op-never-adopts , the COMPRESSION RULING -- the three-deep chain + the mid-chain idom , no target a copy after the third pass , the eager fixpoint no-op -- the kernel face update_opeartion_egare , THE EAGER-FIXPOINT-SAME SEAT -- the three-cycle draw , the one-sweep local join can not close it ) + the random invariants ( the impurity monotonicity both directions , the uninit-needs-impure , the non-visited class , the eager no-op , THE EAGER-FIXPOINT-SAME -- the chat criterion ask : " your criteria should be that eger and fixpoint r the same " , make_eager must land the identical words on every draw , the reclassify stability ) -- the LCA seats RETIRED with the model 's own face ( the copy2 round ) . THE 7dd2a10 ROUND ( " maybe fix the fixpoint and the oracle " ) : the definition 's subgraph is the FULL closure -- the classify 's join is now the subgraph walk ( the fold-inline reads + the depth floor from the brute idom chain + the root-target skip + the through-the-copies descent -- the d2befdd copy-stop + the 1a42000 acyclic-only riders RETIRED with the layered fold ) , the words differential rides EVERY draw ( the static words r order-independent , the twins can not happen ) , the kernel 's fixpoint driver rides the same walk ) . THE COMPLEXITY ROUND ( 8cb3ed6 + ffc6225 ) : the level-shared DP -- update_opeartion_egare_levels + the make_eager_levels twin -- the fixed floor per level makes the subgraph join decompose ( the sibling families share the level words ) , the new every-draw invariants s101-eager-levels-same + s101-eager-levels-noop + the three-cycle seat 's levels face ( the probe : 299999 draws / 0 divergences ) . THE MEMO ROUND ( 9154811 + 111c931 + 9d1c479 ) : the memoized walk -- update_opeartion_egare_memo + the make_eager_memo twin -- the same-target processed node 's word subsumes the descent ( the cut skips the re-descent , the shared closures join once per target family ) , the new every-draw invariants s101-eager-memo-same + s101-eager-memo-noop + the three-cycle seat 's memo face ( the probe : 299999 / 0 ) ; the 9d1c479 different-target correction = the bands between the floors , the levels DP is its systematic form . THE 8158026 ROUND ( the LOOP-like dominance-driven ask ) : the loop-nested memo driver -- update_opeartion_egare_loop + the make_eager_loop twin -- the memo walk ( the same-target cut ) driven by the DOMINATOR-FOREST POST-ORDER ( the children before the parents , the inner loops resolved first ) , the new every-draw invariants s101-eager-loop-same + s101-eager-loop-noop + the three-cycle seat 's loop face ( the probe : 299999 / 0 + the 64-chain hop evidence 1953 vs 62 ) . THE 0ff765c ROUND ( the I0-jump dp ask ) : the I0-jump DP -- update_opeartion_egare_dp + the make_eager_dp twin -- the idom cut ( I0==IN : the same-floor subsumption ) + the idom enqueue ( IN dominates I0 : the band walk up the idom chain ) + the plain off-branch fallback , driven by the SCC order ( the providers-first canon rows , the intra-scc bounded repetition ) , the new every-draw invariants s101-eager-dp-same + s101-eager-dp-noop + the three-cycle seat 's dp face ( the probe : 299999 / 0 -- the dp + the dp-nojump + the kernel face ; the REV A/B : the reverse scc sweep diverges 13418-in-299999 , the order is load-bearing ; the 64-chain 1953 vs 62 the same linear class ; the honest random-pool cost 948508 vs 1221279 -- the chains + the repetition add ~29% on the small shallow draws , the win is the family shapes ) . THE 932fa29 ROUND ( the DF definition ask + the 3aebb4b make-the-function rider ) : the inverse-frontier band DP -- update_opeartion_egare_df + the make_eager_df twin -- the dominance frontier INTO the def ( the idom-chain segments from each arg up to the word-target , climbed ON THE FLY -- no forest , no worklist , no scratch ) + the unreducible cut ( the descent-cut mirrored -- the band through an unreducible node is dead , the live-idom const-arg leak seat ) + the scc-ordered sweep + the intra-scc valve ( the cyclic DF'ers , join ( DF-SCC ) = join ( SCC-members ) , the three-cycle all-around ) , the new every-draw invariants s101-eager-df-same + s101-eager-df-noop + the three-cycle seat 's df face + the NEW pinned unreducible-arg-band-cut seat ( the probe : 299999 / 0 -- the band form + the kernel face ; the NOCUT A/B leaks on the live-idom const-arg seat while the pool stays green -- the pool 's unreducible args r all unvisited so the leak needs the pinned seat ; the 64-chain 1953 vs 62 the same linear class ; the honest random-pool cost 948508 vs 1309113 climbs -- the same shape as the dp 's +29% , the win is the family shapes ) . THE TWENTY-FIRST ROUND ( the every-function ask : " write a fuzz test for EVERY function in linear analisys " ) : the VOCABULARY SWEEP -- the def_t faces the driver rounds only touch through the words : the join algebra EXHAUSTIVE ( all 64 ordered pairs + all 512 ordered triples : the ruled join table + the semilattice laws + the ruling pins ) , the eleven factories vs their recorded spellings , the word sweep ( every op code x the four target shapes ) : the packing + the getters + the setters + the fifteen word-class predicates + the six family predicates vs the la_standalone CHECKED matrix ( the pure-column CORRECTION : the ladder 's top absorbs every member ) + the unpredictable override + the is_in_class sweep vs the join-table oracle + the equivalent_class agreement mirrored at runtime ; THE EVERY-DRAW STRUCT SEATS -- the idoms + depths wiring differential vs the CHK chains , dominates ( ) vs the CHK chain walk , the alias members ( get_def_alias / get_aliased_target / find_root_cpy_def -- the compression end state ) , the three-pass composite no-op ; THE 543a209 DEBUG + BOUNDS LANES -- MJZ_IN_DEBUG_MODE=1 + _GLIBCXX_ASSERTIONS=1 default-on through the fuzz aggregate ( the battery TU inherits ) + the 05fec20 stacktrace handler ( the lib 's panic slot + the SIGABRT catcher , execinfo / CaptureStackBackTrace , exit 77 ) -- the lanes exposed + this round paid four dormant seats ( the all-constlike positivity conjunct , the flow s==t assert , the rmas raw-rows dom call , the s83 starved root -- lessons ' top entry carries the A/B evidence ) .  THE B6B9715 ROUND ( the dom 's own idea , the recovered-log derivation ) : the level-descending arrival sweep -- update_opeartion_egare_sweep + the make_eager_sweep twin -- the 8-bit presence masks over the growing region { depth > L } , the class- ( L+1 ) arrivals + the bit-gain relaxations over the dependants CSR + the floor-L query folds , the new every-draw invariants s101-eager-sweep-same + s101-eager-sweep-noop ( the 27af5b9 window : three seeds x 15 iters / 0 fails -- 129949 / 120920 / 127420 checks ; the standalone gate : the 11 pinned arenas + the join-table commutativity + associativity pins + the 12000-check LCG differential vs the faithful-pipeline oracle , 0 fails ; the judge TU : all 13 tui_ssa_comp usage headers one TU , 0 of 13 suites failed ; the perf bills : the staircase S_m eager hops 72/272/1056/4160 vs the sweep events 61/125/253/509 , the S_8192 wall-clock 388.8 vs 2.8 ms x139.9 , the honest shallow-pool note 5.6 vs 14.3 mean events ) . the gates stand green : the harness six seeds / 0 fails + the whole-family fuzz three seeds x 15 iters / 0 fails + the battery 18/0 + the 21st-round windows ( clang-19 strict , debug + bounds on ) 200 iters x seeds 2/3/11 / 0 fails .the gates stand green : the harness six seeds / 0 fails + the whole-family fuzz three seeds x 15 iters / 0 fails + the battery 18/0 + the 21st-round windows ( clang-19 strict , debug + bounds on ) 200 iters x seeds 2/3/11 / 0 fails . THE KERNEL-PROMOTION ROUND ( the author 's " implement all the preposed optimal algos as member functions like eger one , and compare their perf " ask ) : the HLD band lift -- update_opeartion_egare_hld + the make_eager_hld twin -- the df face 's own band equation computed with the idom-tree machinery ( the binary-lifting ancestors + the heavy-light chains + ONE iterative segment tree of join_op cells , the join identity = the alias op , the stopat unreducible ceilings , the def 's word never joins ) , the new every-draw invariants s101-eager-hld-same + s101-eager-hld-noop ( the df round 's pattern verbatim ) + the standalone gate TU ( the 3000-draw LCG differential vs the CHK/jacobi oracle + the no-op-at-fixpoint seat : 3022 checks / 0 fails , g++ strict 0 warnings ) + the perf bills ( the staircase m=8/16/32/64 : eager 36/136/528/2080 hops vs hld 17/62/187/508 cells , the m=64 wall-clock crossover hld 34.76 us vs eager 45.90 us -- the lower-bound family 's polylog answer ) .the gates stand green : the harness six seeds / 0 fails + the whole-family fuzz three seeds x 15 iters / 0 fails + the battery 18/0 + the 21st-round windows ( clang-19 strict , debug + bounds on ) 200 iters x seeds 2/3/11 / 0 fails . THE KERNEL-LIFT PROMOTION ( the comp_C round , the member-face ask ) : the binary-lifting band DP -- update_opeartion_egare_lift + the make_eager_lift twin -- the up[ k ] idom-ancestor jumps + the seg[ k ] 2^k-word window joins + the dead-window sentinel ( the eager walk 's descent-cut mirrored on the climb ) , the greedy first-bad landing + the power-of-two window tiling per band ( O ( log band ) per arg , the O ( N log N ) per-pass table toll , the per-pass rebuild -- the words move between the passes ) , the new every-draw invariants s101-eager-lift-same + s101-eager-lift-noop ( the 3-seed x 15-iter windows 120,920 / 127,420 / 121,635 checks / 0 fails + the 3000-draw gate TU 111,524 / 0 : make == the CHK oracle == the lift face bit for bit , the no-op on every draw ) . THE 45a4dda VALIDATION-AND-PERF ROUND ( the rider ask : validate ALL the join-ops functions under fuzz + the real perf across node-count magnitudes , the eager checked against all other impls + the e86f753 bench rider : the acyclic / cyclic / high-dominance / low-dominance / high-loops / many-irreducibles graphs ) : the standalone magnitude harness ( the kernel-only TU , the join call alone isolated on the shared prepared base , the fork-guarded cells under the real 60s deadline ) -- the NINE families ( the bench rider 's list + the mixed + the all-live staircase ) ; PART A the magnitude differential : the ten faces word-identical on every draw ( n 12x300 / 64x60 / 256x12 / 2048x2-per-family , the cross-face + self no-op seats ) 15,420 checks / 0 fails ; PART B the perf bills by magnitude 1e2..1e6 : the eager 's Theta ( n^2 ) realized on the all-live staircase ( 0.076 / 7.18 / 706.3 ms , x95 / x98 per x10 n -- the 1e5 / 1e6 extrapolations ~70s / ~7000s SKIP'd ) , the df face LINEAR through 1e6 ( 21.0 ms -- the extrapolated gap 33,000x ) , sweep near-linear ( 143 ms @1e6 ) , the word-mix find ( the mixed staircase 's eager 0.472 ms at 1e4 -- the unreducible seeds cut the descent , the quadratic is the all-live worst shape alone ) , the honest worsts ( the levels face 29.5s @1e5 on chain + TIMEOUT @1e6 on loops , the lift toll 5271 ms @1e6 , the hld machinery 230 ms ) , the words identity re-checked at every cell 427 / 0 ( the eager words == every impl 's through 1e5 , the 1e6 cells 9-way identical ) + the whole-family fuzz window ( the brute-oracle s101 seat ) re-run green . THE LATTICE ROUND ( the author 's d9ae1d2/8889925/f49e4b7 rework + this session 's re-point ) : the file graph-born ( ssa.hpp carries the include ) , the eager walk renamed update_opeartion_oracle ( make_oracle ) , the packed-lattice sweep update_opeartions IS make ( ) -- the seats re-pointed ( make_eager -> make_oracle , make_eager_sweep -> make , the count facts re-derived over make_copy_targets + the return ) , THE PACKED-LATTICE UB FOUND + FIXED ( the uint8_t operand 's int promotion made the >= 32 shift counts undefined -- x86 masked the count to 5 bits , every def at index 4..7 mod 8 wrote a neighbor 's byte : the sweep diverged vs the oracle on those draws , the pinned unreducible-arg-band-cut seat caught it + the 3-seed x 15-iter fuzz re-run green after the one-token uintlen_t ( joinee ) fix ) .
- s99 ( graph_fuzz/ssa/s99_linear_analysis.hpp ) -- RETIRED ( the 65c5119 + f87384b swap : the old consensus model 's non-member faces removed from the header , the round goes stub ) . the rewrite model 's fuzz is the s101 round .
- linear_analysis_test.hpp ( the battery suite ) -- RETIRED ( the 65c5119 + f87384b swap : the suite answered the removed non-member faces , the file stays banner-empty , the suite is a no-op ) .
- s97 ( graph_fuzz/base/s97_spsc_ring.hpp ) -- the a80cb75 spsc ring : the deque-model rounds on the random-capacity seats ( the room/held clamps + the fifo oracle + the conservation seats ) + the threaded rounds ( the 1<<16 producer/consumer fifo oracle through the 16k seat ) .
- s102 ( graph_fuzz/csr/s102_builder_pair_round.hpp ) -- the 3dfa1cc rider 's new-builder faces : the direct split ( basic_forest_sizes + the fill 's offset seats + the reworked make + the pass twin + the append ) vs the naive rows oracle , the setup-ends pair both arms vs the hand bucket twin ( the callback contracts + the no-sentinel views + invariant ( ) + the RECTANGULAR draws -- many rows into few slots , the sweep 's own shape + the junk skip + the degenerate empties ) .
- ring_test.hpp ( the battery suite ) -- the spsc ring 's own seats : the quiescent fill/drain/overflow/underflow + the tiny capacity-3 wraparound + the wide uint32_t units + the bulk-vs-deque model + the 2M live-thread fifo oracle + the two-ring three-thread interactive shape ( the user thread -> in ring -> the app -> out ring -> the sink thread ) -- the tsan gate rides both threaded suites .
- tui_inter ( the round-2 suite , its own TU -- the battery 's TU with all 32 interactive headers OOMs the 3GB box , the split documented in lessons ) -- the eight agents ' aggregates ( 32 projects x facts + self-fuzz ) + the judge TU ( all 32 in ONE translation unit , the guard-collision proof , the scripted 24x80 frame audits + the interactivity differential + the piped two-queue rides ) + the gallery face tui_inter_apps.hpp ( --list / --script / --piped / --interactive ) .
- ssa_rename.hpp -- REBORN ( the 62efa30 breakdown : the retired empty carrier now carries the rename family -- rename_ssa_callbacks / rename_ssa / the reflow plan / the trivial-phi pick / the two uninitialized-read walks ; the old table face stays the consumer 's own ; the entries live under ssa.hpp 's ALGO section , the anchors point here ) ( not a gap )

the remaining true gaps ( none today : the corpus reaches every file
either directly or through a fuzzed public face -- the coverage
ruling in ALGO.md `s fuzz-coverage block ) :


