# CONTINUE -- next-session state ( fix branch , the canonicalization round )

read this first , then ` git log --oneline -8 ` to see where we are .

## where the work stands

- repo : https://github.com/Mjz86/String , branch fix
- local fix is AHEAD of origin/fix ( not pushed , no credentials ) :
  SEVEN commits on top of 7cfc78b -- the canonicalization round ( the
  namespace flip , the inverse retirement , the ssa_ns table-face
  move , the structure return-value fix , the CSR sweep , the s77
  fuzz round , the ALGO re-face ) , the 51b4242/0f4fd3a round ( the
  interval-check factory sweep + the dummy_lambda_t sweep ) , the
  4f729ed/9371a89 round ( the factory 's base.hpp move + reach.hpp
  's two bracket sites + the s45f undirect-forest fuzz + the ALGO
  re-anchor ) , the dc7b7df/98b73ba round ( the s78 csr invariant
  fuzz + the original-contract check ) , the aaf57dd round ( THE
  100 % COVERAGE ASK -- the audit + the six new rounds s78-s83 ,
  every real gap closed + the coverage ruling in ALGO ) , the 7cfc78b
  round ( the line/code coverage analysis -- COVERAGE.md , the
  download copy + the missed-line detail ) , and the 7e0b5e1
  ABSORPTION + the coverage-increase round ( the author 's tree =
  the delivered state behind a clang-format pass , but the NINE
  untracked-new files rode past a git add -u apply -- COVERAGE.md ,
  s45f , s77 , s78 , s79-s83 restored whole , his format pass kept
  as the base ; then the increase ask : the empty-dead instantiation
  discovery + the seven corpus edits -- s18 / s19 / s26 / s34 /
  s36a / s59 / s63 , each degenerate face now rides ONE hoisted
  closure set over BOTH the empty AND a live shape -- 92.77 % ->
  95.21 % , -520 dark lines , 23 files at 100 % , the COVERAGE.md +
  download reports refreshed ) . origin/fix at session close :
  7e0b5e1 ( the ten mid-session upstream commits absorbed : 0f4fd3a
  , 51b4242 , 4f729ed , 9371a89 , dc7b7df , 98b73ba , aaf57dd ,
  7cfc78b the asks , 7e0b5e1 the format-pass apply -- ALL DONE , see
  SESSION_SUMMARY ) .
- THE MINIJZC SIDE : https://github.com/Mjz86/minijzc , main , ONE
  local commit ( the consumer ports + the ssa_ns table face + the
  CSR re-faces + the dead-test cleanup ) ahead of origin/main @
  1bc656e -- the namespace
  flip ( graph_ns::opt_ns , the flattened sub-namespaces , the
  using-face ) , the ssa_ns table face in its own tree (
  src/minijz/ir/ssa_tables.hpp , wired via ssa_generic.hpp ) , the
  CSR re-face ports ( licm 's per-round pack INSIDE build_fn -- the
  refresh-channel lesson , regalloc 's forest-is-the-answer ,
  taildup 's bvals rows , sccp 's packed engine fields , splice 's
  forest preds ) , the dead inverse/table-face tests dropped with
  the members they tested . gates all green : units 6495/0 ( the
  count dropped from 6507 -- the retired tests ) , demo 206/0 ,
  selftest 208/0 , fuzz=100 clean , fuzz-kernels 59x30000 clean .
  the vendored mjz_lib/ ( gitignored ) carries the re-anchored tree
  ( both vendor copies -- mjz_lib/ and scripts/mjz_lib/ -- are
  byte-identical mirrors of String 's mjz_lib ) . THE HAND-ROLLED
  build/Makefile is a LOCAL artifact : -j1 , -DMJZ_MULTI_CPP , NO
  HEADER DEPS -- ` make -f build/Makefile touch ` after any header
  edit ( the stale .o lesson -- THIS SESSION stepped on it again :
  the make build segfaulted on stale objects while the fresh ASAN
  TU was green ; touch FIRST , always ) . AND the runtests gate
  now spells ` --demo ` ( the ` demo ` typo predates this session
  -- a never-green gate rots silently , see IMPORTANT ) .

## what this session shipped ( see SESSION_SUMMARY.md for the record )

- THE NAMESPACE FLIP ( 3d92d24 ) : all non-test lib code in
  graph_ns / graph_ns::opt_ns ; the twelve feature sub-namespaces
  flattened ; every gns alias deleted .
- THE BACKWARD INVERSION RETIRED : inverse.hpp EMPTY ( nothing
  called it ; csr.hpp 's members are the canonical transpose ) .
- THE TABLE FACE MOVED ( 47168d7 ) : ssa_rename.hpp EMPTY , the
  ssa_ns tables + reflow + merge-chain plans in minijzc 's own
  ir/ssa_tables.hpp ; the String s56 fuzz re-anchored on the
  callback engine ( a test-local adapter -- the same shape the
  consumer carries ) .
- THE STRUCTURE RETURN VALUES ( ab0eabc ) : structure_plan_t 's
  four duplicated tables died ( the sese answer held whole ,
  dominates/is_header read through ) .
- THE CSR SWEEP : hoist ( forest rows + the CSR dup_args ) ,
  inv.hpp 's first-invariant-site ( the same rows ) , liveness (
  the interference CSR + sort/unique vs the per-insert dedup ) ,
  route ( the bitmatrix-dedup bvals CSR ) , ipa ( the census CSRs )
  , sccp ( the packed engine fields ) , cfg ( the flat-mutation
  preds face ) .
- THE ALGO COMPLEXITY DISCIPLINE : the touched entries state
  typical/worst/amortized/best ; the user-pinned idf entry fixed .
- THE DCRX ROUND ( 4f729ed + 9371a89 ) : the factory moved to
  base.hpp ( the substrate floor ) ; reach.hpp 's TWO hand-rolled
  bracket tests died ( is_dominator_impl_ + the DFS-ancestor arm )
  -- the factory is now THE only interval-bracket spelling in the
  lib ; the s45f undirect-forest fuzz entry ( the whole contract :
  pram pair , size walk , row multisets , the three-slot edge map ,
  the wrapper faces ) ; the ALGO re-anchor ( the undirect family
  catalogued + every csr/search/base/reach citation true to the
  current files ) .
- THE ECX ROUND ( dc7b7df + 98b73ba ) : the s78 csr invariant fuzz
  ( the constructive guarantee + the brute twin vs the mutation
  battery , the stream-appended discipline ) ; the original
  IMPORTANT.md contract re-checked item by item ( the session-end
  zip + the final loop-context check the closing move ) .
- THE FCX ROUND ( aaf57dd , the 100 % coverage ask ) : the audit
  ( 549 entries vs the corpus by name ) + SIX new rounds -- s78
  ( the invariant ) , s79 ( the opt value faces : the interval
  lattice , linform , sccp_meet , the mixed key , divcert , ai ,
  alias , the sentinel ) , s80 ( the opt table faces : liveness +
  interference , shape , layout , structure , cfg splice , the
  outside pred ) , s81 ( the csr faces : the bijection twins , the
  data maps , the rekeys , the view plumbing ) , s82 ( the leftovers
  : the ssa transposes , the eliminations , the scc thin faces ,
  the classifier , the word stack ) , s83 ( the events twins : the
  answer-equality differentials + the stream closures across
  euler/mst/flow/matching/biconnect/cut/rmas/distances ) ; the
  coverage RULING in ALGO ( the indirect rides , the printers , the
  deprecated face ) ; the four new input-contract pitfalls in
  IMPORTANT .
- THE S77 FUZZ ROUND : the dead-store scan vs the observability
  replay + the region leak vs the set reference ( both were
  unfuzzed ) .

## the lessons ( for the next differential anyone writes )

- THE BEGIN-ONLY nodes_index CANON : make_basic_forest builds NB
  BEGINs ( the last row 's end IS the edges count ) . A hand-rolled
  CSR pack counts into [id+1] , prefixes , fills , then POP_BACKs
  the trailing total ( make_basic_inv_forest_callbacked 's own
  closing move ) . An n+1-sized array left standing is a phantom
  row ( node_count ( ) miscounts ) and any [t+1] read at the last
  row is OOB .
- THE REFRESH CHANNEL : when a driver 's contract says " build_fn
  recomputes the tables , the kernel reads them AFTER build_fn ran
  " , a snapshot pack outside the driver captures the EMPTY rows --
  the pack must live INSIDE build_fn ( its output , rebuilt per
  round ) .
- THE FLAT DUP STREAM must ride the SUCCESS only : dups recorded
  for a site that then fails the scan keep an ordinal that never
  materializes -- the count pass writes past the array .
- the dead-stores output is NOT sorted by construction ( same_v
  answers the NEW site , a following overwrite answers the OLD
  remembered one ) -- never pin an order the kernel never promised .

## the author 's house rules ( unchanged )

- commit before verification is allowed , amend later .
- NO long ( >5 min ) fuzz unless needed/told -- the 60-iter rounds
  are the standard gate ; the 200-seed selftest needs the ~7-minute
  window , run it in the background while the docs write .
- write fuzz for every graph component found unfuzzed ( s77 closed
  the dse + region_uses_escape gaps ; the unfuzzed census is now
  empty for the opt family -- check the graph-level files the same
  way next session ) .

## open threads ( pick up here )

1. structure.hpp 's deeper debts : the if-form flood should ride
   region.hpp 's calculate_skip_region ( the hand-rolled
   work-stack disease ) ; the per-guard O(nb) barrier rebuild .
2. the older ledger ( unchanged ) : rmas ' member_id_of + the
   O(depth) dominates ( ) ; regalloc 's O(T^2) sweep ; route_needs '
   cross-read closure memoization ; vn 's linear scans + taint
   rescan + the mixed sort key ; euler + biconnect 's twin rescans
   ( tier-B #4 's last member ) ; ssa_rename 's arena packing notes
   MOVED WITH the table face to minijzc 's own gates .
3. THE ALGO COMPLEXITY SWEEP : the touched entries carry the O
   faces ; the untouched older entries still state single-O claims
   -- sweep them per-file as the rounds touch them ( the user 's
   standing format : average / worst / amortized / typical / best ,
   together when similar , and the MEMORY claims audited ) .
4. THE MAIN-SIDE RECONCILIATION WATCH : origin/main 's pre-canonical
   triplet callbacks in search.hpp vs our edge_id_t faces -- the
   next re-land meets both .
5. THE ORIGINS TABLE : the fix/main file lists in ALGO.md 's tail
   ( the 68e71a0 note ) need the two retired files struck ( they
   are now empty carriers ) .

## the coverage next-steps ( the increase round 's refreshed ranked list )

the baseline moved 92.77 % -> 95.21 % ( -520 dark lines ; the
empty-dead instantiations fixed by the hoisted-closure pattern ,
the seven edits in SESSION_SUMMARY ) . the tail :

- sequence 's s61 armed family : the five armed-exit blocks light
  only their own callback 's break -- the s34-style k-sweep
  conversion , one per block ( ~80 lines , the cheapest big chunk ) .
- deps ' failure schedules : s27 round 2 with deliberate failures (
  the refresh failure arms , the unrecoverable fallbacks , the
  uncalled state-space members -- ~114 ) .
- ssa_opt + ssa : the dead-elimination force-keep arms , the
  trivial-phi corners , the rename recovery arms ( ~145 ) .
- rmas ' reducible degenerate arms ( ~83 ) .
- matching 's blossom-contraction shapes + the printers ( ~75 ) .
- lcm 's occurrence-less hoist arms + the speculative fallbacks
  ( ~58 ) .
- the structural residue ( never fixable through the public faces )
  : the dummy-callback wrappers ' break arms , the empty-forest-only
  closures -- the coverage RULING in COVERAGE.md documents them .
( the full per-file table + the missed-line texts : COVERAGE.md +
graph_lib_missed_lines_detail.txt in the download )
## the standing protocol ( unchanged )

- fetch origin on both repos ; if upstream moved , check the diff ,
  fix , redo the batteries , RE-FETCH -- the loop only ends when a
  post-correction fetch answers nothing .
- the build on this box ( gcc-only , no cmake / clang-format ) :
  the String battery rides the one-TU runner ( g++ -std=c++2a -O0 -w
  -I String , include graph/test/alllib.hpp + call run_all_graph_tests )
  ; the fuzz TU includes graph/test/graph_fuzz.hpp with a plain
  argv main ; the strict face is -O2 -fsyntax-only with the flag set
  ; ASAN on the focused TU ( the minijzc unit_tests TU fits the box )
  -- it caught both this session 's landmines .
- the zip protocol : the repo zip incl .git rides download/ EVERY
  session ( String_fix_<tip>.zip ) .

# the todo ledger ( moved out of ALGO.md -- the catalog stays pure function doc )

per file , per entry , the open todos ( the "todo: none" lines dropped ) :


### search.hpp + ssa.hpp -- origin: main ( the 883c987 faces )
- #### `calculate_dominance_intervals_given_dominators_and_forest(..., node_entry, node_exit)` -- line 333: the depth is walk-local bookkeeping ( ++ / -- ) -- a persistent row needs the depth variant ; consider hoisting the two callbacks ' ( node , depth , timer ) triple into one event-struct callback if a second consumer ever wants the whole stream , and state the " timer == the value that lands in the arrays " contract at the signature ( s76c pins it ) .
- #### `calculate_dominance_intervals_and_depth_given_dominators_and_forest(...)` -- line 419: the zero row doubles as the unreachable marker ( 0 = never entered ) -- say so at the signature ; the exit callback seat is empty ( a dummy rides ) -- a future consumer wanting exit-time depths needs the events kernel itself .
- #### `for_each_phi_block_of_var / calculate_blocks_of_phis ( ssa.hpp )` -- the in-row order is DISCOVERY ( the callbacked idf 's stream ) while the plural engine 's spans stay SORTED -- the two faces disagree on in-row order ; if any consumer ever needs the canonical order back , collect + sort at the face or add a sorted ride , and document the split at both banners .

### ssa_rename.hpp -- origin: fix ( RETIRED this round )
- the file is an empty carrier ( the table face lives in minijzc 's ir/ssa_tables.hpp now ) . its old todos ( the arena packing , the reflow-plan name collision , the requires-clause ) moved with the code to the consumer tree -- they are minijzc 's own debt now , not the lib 's .

### biconnect.hpp -- origin: fix
- #### `detail::biconnect_dfs_(graph)` -- line 76: delete child_count; extract the close-bcc pop loop into one lambda; record each walked arc's twin (or build a twin table) so the events-face mirror becomes O(1) instead of a row rescan.
- #### `calculate_biconnectivity_events(graph, on_bridge_edge, on_articulation_node)` -- line 184: build a one-pass twin_of_arc table (the flow.hpp 2i/2i^1 pairing is the library's own answer) or push both arcs during the DFS; fold seen/touch into one sweep; expose the DFS's own root-child info to skip the touch pass.
- #### `calculate_biconnectivity(graph)` -- line 261: none beyond the kernel's; a zero_init_* client-storage face would match main-branch canon.
### cut.hpp -- origin: fix
- #### `calculate_global_min_cut_undirected_events(graph, weight_of_edge, on_phase_weight)` -- line 94: heap/bucket maximum-adjacency order for sparse graphs (O(nm + n² log n)); have_best flag like the directed sibling instead of the -1 sentinel; skip (or at least tolerate) junk targets per the CSR contract.
- #### `calculate_global_min_cut_directed_events(graph, capacity_of_edge, on_cut_candidate)` -- line 205: Ho-Orlin style sweep, or at minimum reuse one residual_graph_t across the t loop; document the flow-count in the banner.
- #### `calculate_max_cut_bruteforce(graph, weights)` -- line 263: gray-code enumeration with O(deg) delta per step if this ever becomes perf-relevant; state the n<=31 domain in the banner, not only the assert.
- #### `calculate_max_cut_greedy_events(graph, weight_of_edge, on_node_flip)` -- line 313: a dedup_worklist_t of flippable candidates (a flip only re-evaluates its row's endpoints) would bound the flip loop's stable passes; pack (target, weight) into one arena.
- #### `calculate_gomory_hu_tree_events(graph, weight_of_edge, on_tree_edge)` -- line 427: drop the sym_* triples and count-then-fill straight from graph.index_range() as calculate_maximum_weight_closure_events does; optionally cache node depths in gomory_hu_tree_t for cheaper queries.
- #### `gomory_hu_query(tree, u, v)` -- line 513: store depth in the tree struct (or precompute an LCA sparse table for O(1) queries); unify the b-side fold with lift.
- #### `calculate_maximum_weight_closure_events(graph, node_weight_of)` -- line 577: pack (target, cap) rows into one arena (two-vectors-where-one-would-do is the reversed canon smell); node_w could be dropped by re-calling the callback in the fill pass.
- #### `calculate_global_min_cut_undirected(graph, weights)` -- line 667: none beyond the kernel's.
- #### `calculate_global_min_cut_directed(graph, caps)` -- line 680: none beyond the kernel's.
- #### `calculate_max_cut_greedy(graph, weights)` -- line 694: none beyond the kernel's.
- #### `calculate_gomory_hu_tree(graph, weights)` -- line 708: none beyond the kernel's.
- #### `calculate_maximum_weight_closure(graph, weights)` -- line 721: none beyond the kernel's.

### euler.hpp -- origin: fix
- #### `detail::euler_one_piece_(graph, has_edge)` -- line 71: hoist a make_dsu(n) helper shared with mst.hpp; the has_edge mask could be computed by the callers from degrees they already hold.
- #### `detail::euler_walk_directed_(graph, start, edges)` -- line 106: none pressing; a paired frame is a micro-optimization only.
- #### `detail::euler_consume_twin_(used, graph, u, e)` -- line 141: build a twin_of_arc table once per graph (O(E)) in the walk, or per-head "next candidate" cursors; makes the undirected walk O(V+E).
- #### `detail::euler_walk_undirected_(graph, start, edges)` -- line 163: the twin table (see euler_consume_twin_); alternatively store the twin cursor per node so the rescan resumes where it stopped.
- #### `calculate_eulerian_circuit_directed_events(graph, on_edge_walked)` -- line 213: fold indeg/outdeg into one out-minus-in array; consider exposing the pre-checks as a standalone predicate face.
- #### `calculate_eulerian_path_directed_events(graph, on_edge_walked)` -- line 254: factor the degree pass shared with the circuit face.
- #### `calculate_eulerian_circuit_undirected_events(graph, on_edge_walked)` -- line 309: none beyond the walker's twin table.
- #### `calculate_eulerian_path_undirected_events(graph, on_edge_walked)` -- line 353: delegate the all-even case to the circuit face (as directed does) or share a pick_start helper; remove the dead `start` value in that branch.
- #### `calculate_eulerian_circuit_directed(graph)` -- line 405: none beyond the kernel's.
- #### `calculate_eulerian_path_directed(graph)` -- line 412: none beyond the kernel's.
- #### `calculate_eulerian_circuit_undirected(graph)` -- line 419: none beyond the kernel's.
- #### `calculate_eulerian_path_undirected(graph)` -- line 426: none beyond the kernel's.

### flow.hpp -- origin: fix
- #### `detail::residual_graph_t::make(graph, capacity_of_edge)` -- line 105: free edge_from/edge_to after build (or derive from arc_to); skip or clamp junk targets per the CSR contract (or assert them like cut.hpp's stoer-wagner does, but explicitly).
- #### `detail::residual_graph_t::reachable_side(entry)` -- line 148: ride dedup_worklist_t (side flags + ring in one arena).
- #### `detail::dinic_run_(res, source, sink, on_augmentation)` -- line 171: generalize search.hpp's calculate_breadth_first_levels_no_parent over row ranges and ride it; stop the level BFS at the sink's level.
- #### `detail::flow_value_of_(res, capacity_of_edge, sink)` -- line 264: sum from the sink's arc rows instead of all edges (micro).
- #### `calculate_maximum_flow_events(source, sink, graph, capacity_of_edge, on_augmentation)` -- line 284: none beyond the kernel's.
- #### `calculate_st_min_cut_events(source, sink, graph, capacity_of_edge, on_augmentation)` -- line 316: iterate only source-side rows; mark crossing arcs during reachable_side to skip the extra pass; guard junk v.
- #### `calculate_min_cost_flow_events(source, sink, graph, capacity_of_edge, cost_of_edge, flow_limit, on_augmentation)` -- line 365: extract the potentials-Dijkstra to ride/extend dijkstra.hpp (it needs the reduced-cost arc view -- generalize over row ranges); extract the BF seed next to distances.hpp's; replace the literal with std::numeric_limits<int64_t>::max().
- #### `calculate_maximum_flow(source, sink, graph, caps)` -- line 527: none beyond the kernel's.
- #### `calculate_st_min_cut(source, sink, graph, caps)` -- line 541: none beyond the kernel's.
- #### `calculate_min_cost_flow(source, sink, graph, caps, costs, flow_limit)` -- line 556: none beyond the kernel's.

### matching.hpp -- origin: fix
- #### `detail::bipartite_augmenting_walk_(ret, root, right_count, right_of_slot, slot_count, descend, on_augment, frame_node, frame_cursor, trail)` -- line 91: offer an optional frame mark (or document loudly) that policies must consume; the trail pop condition deserves a comment tying it to the root frame.
- #### `calculate_maximum_bipartite_matching_events(left_count, right_count, right_of_slot, slot_count, on_augment)` -- line 141: consume on retreat (retire exhausted lefts' dist) or mark rights visited per phase -- restores the textbook O(E) per phase; stop the BFS at the first free-right layer; then the O(E√V) banner is true.
- #### `calculate_maximum_bipartite_matching_kuhn_events(left_count, right_count, right_of_slot, slot_count, on_augment)` -- line 218: drop the +1 slot; note in the banner that this engine, not HK, is the safe default until HK gets consumption marks.
- #### `calculate_bipartite_minimum_vertex_cover(left_rows, right_count, matching)` -- line 268: acceptable as-is; if a shared alternating-reach kernel appears (HK's BFS layers are half of it), ride it.
- #### `detail::blossom_solve_(graph, mate, on_augment)` -- line 331: grow dsu.hpp a unite-into-base primitive and ride it; split the lambdas into a small blossom_t state struct (find/lca/melt/augment as methods) for reviewability; the V² could drop with per-root incremental LCA marks if ever needed.
- #### `calculate_maximum_matching_events(graph, on_augment)` -- line 468: none beyond the solver's.
- #### `calculate_minimum_path_cover_dag(graph)` -- line 508: switch to the kuhn face (or fix HK first) -- for this caller the O(VE) bound is honest and safe; optionally certify the DAG with sequence.hpp topo or scc.hpp when debug asserts are on.
- #### `calculate_maximum_bipartite_matching(left_rows, right_count)` -- line 563: none beyond the engine's.
- #### `calculate_maximum_bipartite_matching_kuhn(left_rows, right_count)` -- line 581: none beyond the engine's.
- #### `calculate_maximum_matching(graph)` -- line 599: none beyond the solver's.

### mst.hpp -- origin: fix
- #### `calculate_minimum_spanning_forest_kruskal_events(graph, weight_of_edge, on_edge_picked)` -- line 71 ( the weighted face , this session ): add `if (v >= n) continue;` (one line, matches the siblings); extract make_from_of_edge shared with boruvka; junk edges still enter the sort (harmless, but worth a comment).
- #### `calculate_minimum_spanning_forest_prim_events(graph, weight_of_edge, on_edge_picked)` -- line 118 ( the weighted face , this session ): make the seed tiebreak explicit for symmetry (or comment the rows-are-ascending argument where it is relied on).
- #### `calculate_minimum_spanning_forest_boruvka_events(graph, weight_of_edge, on_edge_picked)` -- line 188 ( the weighted face , this session ): cache the weights once (one table, or sort (w,id) pairs up front like kruskal); share make_from_of_edge with kruskal; fix the banner to state the id-sorted contract.
- #### `calculate_minimum_spanning_forest_kruskal(graph, weights)` -- line 270: none beyond the kernel's (the junk guard).
- #### `calculate_minimum_spanning_forest_prim(graph, weights)` -- line 285: none beyond the kernel's.
- #### `calculate_minimum_spanning_forest_boruvka(graph, weights)` -- line 300: none beyond the kernel's.

### mjz_lib/graph/distances.hpp -- origin: fix
- #### `calculate_shortest_path_maybe_negative_events(entry, graph, weight_of_edge, on_settle)` -- line 74: ride `dedup_worklist_t` (use_lists.hpp) for the poison flood instead of the hand-rolled stack; optionally skip the verdict round when the last plain round changed nothing (implied no negative cycle reachable).
- #### `calculate_all_pairs_shortest_paths_events(graph, weight_of_edge, on_settle)` -- line 165: none urgent; consider an `on_row(source)` event or a per-row face so the source index is explicit; n*n as size_t.
- #### `calculate_dag_shortest_paths_events(entry, graph, weight_of_edge, on_settle)` -- line 220: document the clean-rows contract at the signature ( or make the chain junk-tolerant end-to-end -- a deliberate change, the scc kernel is asserts-only ) ; drop the cycle assert (or fold it behind an `asserts` that the sequencing kernel already proves); replace the sort with a bucket/counting pass over wave indices (waves are already a dense [0, wave_count) key); reuse sequence.hpp's own topo order directly if it can emit one, killing the second SCC.
- #### `calculate_eccentricities_unweighted_events(graph, on_settle)` -- line 279: reuse or extract a BFS-levels kernel with client-hoisted buffers (search.hpp already owns the algorithm); replace the `all` scan with a reached counter; `std::ranges::max/min` with projections for diameter/radius.
- #### `calculate_dag_shortest_paths(entry, graph, weights)` -- line 370: fix the kernel it delegates to.

### mjz_lib/graph/constraints.hpp -- origin: fix
- #### `constraint_inf<version_v, dist_t>()` -- line 44: document the weight-range precondition (|w| << inf) on the solver, or derive inf from the actual weight range.
- #### `calculate_difference_constraint_bounds_checked(edge_of_node_, weight_of_edge, cycle_witness*)` -- line 230: none; optionally name it `..._with_witness` for symmetry with the events/plain naming discipline.

### mjz_lib/graph/dependence.hpp -- origin: fix
- #### `gcd_dependence_impossible(coefs_a, coefs_b, delta)` -- line 44: promote the size-equality assert to the requires clause; take the coefficient ranges as `auto&&` with a sized-range contract; document/verify the int64 cast range (or compute the gcd in a wider type).
- #### `calculate_dependence_distribution(dependence_of_statement_)` -- line 77: none required; optionally accept a plain range-of-ranges or predicate face for symmetry with the other kernels.

### idf.hpp -- origin: main
- #### `calculate_iterated_dominance_frontiers_given_dominance_frontiers_callbacked(zero_init_zero_out_buf, dominance_frontiers_forest, definion_range, found_idf)` -- line 228: state the found_idf contract in a requires-clause ( the family 's other callback kernels carry one -- the plain kernel 's banner does not name the discovery-vs-sorted order either ) ; optionally a sorted-emission variant face for callers that want the canonical row without collecting themselves .

### mjz_lib/graph/inverse.hpp -- origin: fix ( RETIRED )
- the file is an empty carrier ( the 3d92d24 round : nothing called it , the canonical transpose members are csr.hpp 's own ) . any future bipartite / payload-transpose need extends csr.hpp 's make_basic_inv_forest_callbacked , not this family .

### `detail::inv_forest_open_<version_v, forward_fill_v>(range_of_range, node_count, fill_cursors)` -- line 102: hoist the constraint to `requires std::ranges::input_range<decltype(...)> && sized` on the template; state the junk-target policy once in the family banner.
- #### `detail::inv_forest_fill_<version_v, forward_fill_v, Place_fn>(ret, range_of_range, fill_cursors, place)` -- line 141: constrain Place_fn with a requires clause `{ place(+rindex, +node_index, +edge_index) } noexcept;` to match the callback-contract canon.
- #### `detail::flatten_edge_datas_<T>(range_of_edge_datas)` -- line 165: document that the copy is per-call, not cached; optionally offer a flat-payload overload for clients who already hold payloads in walk order (the graph-taking members already do exactly this).
- #### `map_make_basic_inv_forest_edges_data_forward<T>(range_of_range, range_of_edge_datas)` -- line 199: see family todo below (payload-policy collapse).
- #### `map_make_basic_inv_forest_edges_bijection_forward(range_of_range)` -- line 219: family collapse (below).
- #### `map_make_basic_inv_forest_edges_data_bijection<T>(range_of_range, range_of_edge_datas)` -- line 238: family collapse (below).
- #### `map_make_basic_inv_forest_edges_data_bijection_forward<T>(range_of_range, range_of_edge_datas)` -- line 262: family collapse (below).
- #### `make_basic_inv_forest_universe_backward(range_of_range, node_count)` -- line 300: family collapse.
- #### `map_make_basic_inv_forest_edges_data_universe<T>(range_of_range, range_of_edge_datas, node_count)` -- line 314: family collapse.
- #### `map_make_basic_inv_forest_edges_data_universe_backward<T>(range_of_range, range_of_edge_datas, node_count)` -- line 334: family collapse.
- #### `map_make_basic_inv_forest_edges_bijection_universe(range_of_range, node_count)` -- line 355: family collapse.
- #### `map_make_basic_inv_forest_edges_bijection_universe_backward(range_of_range, node_count)` -- line 372: family collapse.
- #### `map_make_basic_inv_forest_edges_data_bijection_universe<T>(...)` -- line 391: family collapse.
- #### `map_make_basic_inv_forest_edges_data_bijection_universe_backward<T>(...)` -- line 414: FAMILY COLLAPSE: 13 public members differ only by (universe?, forward?, payload in {plain,data,bij,both}). One `template <bool forward_v, payload_e payload_v>` core face (or a small traits/enum) would generate all of them, deleting ~300 lines of boilerplate while keeping the historical names as thin aliases -- the same move csr.hpp made for its three.
- #### `make_inv_edges_bijection(forest)` -- line 473: rename or add `_edge_indexed`/`_slot_indexed` suffixes (or a bool mirror of csr.hpp's `inverse_to_normal`) so the map orientation is in the name, not the prose.
- #### `make_finv_edges_bijection(forest)` -- line 485: after a forward core lands in csr.hpp, make this a delegation too; fix the naming asymmetry above.
- #### `make_finv_edges_data_bijection(forest, payloads)` -- line 524: family collapse.

### mjz_lib/graph/layout.hpp -- origin: fix
- #### `calculate_block_frequencies(entry_nodes, entry_weight, succs_of_node_, edge_multiplier, saturation_cap)` -- line 45: state the (pseudo-polynomial worst case / near-linear typical) complexity in the banner; if cap is small, consider iterating in rounds with an epoch stamp instead of dedup re-push (same answers, tighter bound argument).
- #### `calculate_block_layout(succs_of_node_, edge_weight, block_weight)` -- line 126: add the `target < best_target` tie-break to match the banner (one line), or fix the banner to say "lowest edge index"; none of the sort comparator's `weight_of` calls are cached (O(V log V) callback invocations -- fine, but cacheable in a vector if clients pay for weight lookups).

### mjz_lib/graph/lcm.hpp -- origin: fix
- #### `run_monotone_block_dataflow(succs_of_node, preds_of_node, is_backward, run_block)` -- line 51: none needed; optionally expose a `seed_subset` parameter so callers with known-hot roots can skip full seeding (lcm's four systems all seed everything).
- #### `calculate_lazy_code_motion(succs, preds, entry_nodes, expression_count, is_transparent, is_evaluated, on_insertion, on_deletion)` -- line 126: extract the meet into two forms (row copy meet + per-neighbor binary meet) and reuse both here; zero the tail word once at packing time in every derived row (or assert it) so the invariant is local; state the total complexity bound.

### mjz_lib/graph/lcssa.hpp -- origin: fix
- #### `calculate_loop_exit_phi_blocks(dominance_frontiers_, preds_of_node_, is_in_loop)` -- line 49: fold the outside-filter into the merge (merge_while_filtered) to drop one vector; reserve exits; one banner sentence stating the junk-query tolerance requirement on `is_in_loop`.

### mjz_lib/graph/pressure.hpp -- origin: fix
- #### `calculate_live_range_splits(point_count, range_begins, range_ends, uses_of_range_, register_count, on_split)` -- line 106: extract a `detail::` binary heap kernel (push/pop/comparator) reusable by future priority sweeps; consider one arena for the per-range scalar rows; state the space bound in the banner (only time is given).

### mjz_lib/graph/shrinkwrap.hpp -- origin: fix
- #### `calculate_shrink_wrapping(succs, preds, entry_nodes, resource_count, is_used, is_clobbered, on_save, on_restore)` -- line 60: extract the shared packed-row matrix helper (rows + row_of + set_bit/has_bit) into a detail header for lcm/shrinkwrap/any future bit-row dataflow; convert the uncovered-use scan to word-wise bit iteration; pass the entries through a filter view instead of materializing entry_list; state the total complexity.

### mjz_lib/graph/bits.hpp -- origin: fix
- #### `run_known_bits_analysis(preds_of_block, phis_of_block, events_of_block, source_count, read_source_of_event, write_source_of_event, phi_operand_source_of, interpret_event, on_source_bits)` -- line 64: constrain `events_of_block` (sized range of events per block) in the requires clause; state the O(n_bits * U) derived bound in the banner; the seed/drain scaffolding is now duplicated by demanded-bits -- extract a shared "seed sweep + drain use lists" driver parameterized on the direction.
- #### `run_demanded_bits_analysis(preds_of_block, phis_of_block, events_of_block, source_count, read_source_of_event, write_source_of_event, phi_operand_source_of, interpret_demand, on_source_demanded)` -- line 191: same extraction as the forward engine (shared driver); factor the valid-source guard into one helper used by both the key lambda and run_event; state the bound.

### rmas.hpp -- origin: fix
- #### `calculate_minimum_feedback_arc_set_events(graph, weight_of_edge, on_remove)` -- line 106: materialize weights into ONE flat nedges arena once (wof cost is paid O(2^V*E) times today); bit-pack `choice` (5 bits/entry) or fold it into f's low bits; iterate set bits via ctz instead of the n-loop mask test; consider extracting the "least backward-weight order" DP as a named reusable kernel (it IS the reference oracle the fuzzer rides).
- #### `detail::make_guarded_preds_(graph)` -- line 343: if more kernels need it, promote beside csr.hpp's `make_inv`/`make_inv_ibij` as a shared guarded face (the comment at l.336-339 already explains why the guard is this one's price).
- #### `calculate_minimum_feedback_arc_set_reducible_given_dominators_events(root, graph, weight_of_edge, idoms, on_remove)` -- line 367: (1) extract build_network/net_paths into detail kernels (or a loop-network layer) with a hoisted reusable member_id scratch filled only for region members; (2) replace the dominates() chain walk with dom.hpp interval queries; (3) flatten loads_raw with count-then-fill like every other table; (4) cache each loop's network + path filter once (halves the rebuilds); (5) replace the reachability check with search.hpp BFS/DFS; (6) extract the triple Kahn into one helper; (7) materialize weights into one flat arena once; (8) replace the L*E on_path and L*n mark arenas with per-loop local bitsets or a region-containment test off `region_of`/parent chains.
- #### `calculate_minimum_feedback_arc_set_reducible_events(root, graph, weight_of_edge, on_remove)` -- line 905: pass the already-built preds through (or an optional preds param) to kill the double transpose; consider matching the other range faces' weights-range signature for symmetry.
- #### `calculate_cycle_nodes(graph)` -- line 931: none beyond maybe folding into scc.hpp's family.
- #### `calculate_transitive_reduction_dag_events(graph, on_keep)` -- line 955: (1) add the `v >= n` junk guard (correctness, not style); (2) hoist one reusable `arcs` scratch instead of per-node vectors; (3) consider skipping the bitset path for out-degree-1 nodes (pure merge, no OR needed); (4) document the O(V^2/64) memory class in the banner like the FAS sweep documents 2^V.
- #### `calculate_minimum_equivalent_arc_set_events(graph, on_keep)` -- line 1033: (1) add the `v >= n` guard to both condensation passes (correctness); (2) replace the C^2 seen table with sort-dedup or a reusable hash/dedup scratch (or ride the existing dedup kernels); (3) hoist ONE index_of scratch and reuse it for both trees; (4) materialize each SCC's reverse adjacency as a flat arena so the in-tree is O(E_S) like the out-tree; (5) the in-tree/out-tree pair is an extractable "strong component spanner" kernel.

### schedule.hpp -- origin: fix
- #### `calculate_critical_path_list_schedule(deps_of_node_, latency_of, resource_class_count, resource_use_of, resource_capacity_of, on_schedule, on_unschedulable)` -- line 52: (1) guard junk deps (or route through a guarded transpose like rmas.hpp's make_guarded_preds_) per the junk-tolerance contract; (2) extract the (priority, id) binary heap as a shared kernel (or document why std::priority_queue/`std::push_heap` discipline was avoided) -- it is exactly the ready-list every list scheduler will want; (3) consider a persistent per-class probe scratch or sorted unit structure if O(V*U) ever bites; (4) an on_unschedulable/on_schedule face pair with client storage would match the canon's zero_init_* naming.
- #### `calculate_recurrence_mii(deps_of_node_, latency_of_edge, distance_of_edge)` -- line 294: (1) junk-target guards (v >= n skips) in the core scan and component walk; (2) pack the three layer tables into one (n+1)*n cell array ({latency, distance, first_edge} per cell) -- one allocation, one cache line per cell; (3) state the worst-case pass bound (or cite the Dinkelbach iteration bound) next to the practical "two or three"; (4) reuse node_to_scc_map (scc.hpp) for the component_of walk instead of the hand-rolled double loop.

### ssa_debug.hpp -- origin: fix
- #### `remap_debug_source_refs(source_refs, new_of_old, on_mapped, on_deleted)` -- line 74: an `asserts(old_source < size)` would match house style.
- #### `for_each_source_live_range(succs_of_block, preds_of_block, succ_edge_to_pred_bijective_map, phis_of_block, events_of_block, source_count, reflow_plan, read/write_source_of_event, phi_operand_source_of, on_source_live_range)` -- line 131: spell the reflow_plan layout as a named concept/assert at the top (first_section + global_event indexing is easy to get wrong); if a client runs live ranges plus any sparse engine, consider sharing the phi/pred walk with use_lists.hpp's tables.

### ssa_opt.hpp -- origin: fix
- #### `out_degree_mask_truncated_(succs_of_block, block, mask)` -- line 80: if 64+ out edges ever matter, the branch mask model needs a callback face instead of a word; document that ceiling at the interpret_branch contract.
- #### `run_constant_propagation(succs_of_block, preds_of_block, succ_edge_to_pred_bijective_map, phis_of_block, events_of_block, source_count, entry_blocks, source_of_event, read_source_of_event, phi_operand_source_of, interpret_event, interpret_branch, on_source_value, on_block_state, on_edge_state)` -- line 114: delete block_mask (dead allocation); note or reuse that make_event_use_lists already yields block_of_ordinal (the local source_of_ordinal walk is only needed for the source-id column, which is pass-specific -- fine, but say so); consider documenting that block events run in ordinal order within a block (they do) for determinism-sensitive clients.
- #### `eliminate_dead_code(succs_of_block, preds_of_block, phis_of_block, events_of_block, source_count, is_observable_event, read_source_of_event, write_source_of_event, phi_operand_source_of, on_dead_event, on_dead_phi, on_live_event)` -- line 328: none on the driver.
- #### `eliminate_trivial_phis(preds_of_block, phis_of_block, source_count, phi_operand_source_of, on_trivial_phi)` -- line 498: name the sentinels (e.g. constexpr replacements) or pack the state into the resolve_state cell; a one-line note tying this pass to remap_source_ids (the deletion map consumer) would close the workflow story.
- #### `eliminate_dead_blocks(succs_of_block, entries, keep_block_callback, edge_mapping)` -- line 650: one banner sentence stating that self-loop-only dead blocks belong to eliminate_unreachable_blocks (or skip self edges in the pending seed if the intent is otherwise).
- #### `merge_straight_line_blocks(succs_of_block, entries, merge_allowed_callback, on_merge, block_map_callback)` -- line 729: (1) if edge identity is ever needed for debug info, consider emitting the child's inherited row span in on_merge (the spans are available); (2) row_span_t could be basic_index_range_t.

### opt/base.hpp -- origin: fix
- #### `for_each_dom_scoped_block<version_v, marks_t>(dom_rows, capture_marks, on_enter, on_leave)` -- line 61: a multi-root seed overload if a forest (not a tree) ever reaches this; the sentinel is still one of three coexisting none_v definitions in the tree (graph_ns's `ssa_none_v` in ssa_rename.hpp, a member `none_v` in distances.hpp, this one).

### opt/ai.hpp -- origin: fix
- #### `edge_state_at(R, nv, p, b, cb)` -- line 51: take a client out-row (uninit_* discipline) with a thin vector-returning plain face; make the junk row actually bottom or fix the comment.
- #### `solve_forward(nb, nv, preds, widen_at, entry_block, plain_cap, widen_cap, narrow_rounds, cb)` -- line 67: ride dedup_worklist_t (graph/use_lists.hpp) to propagate dirty succs only -- sweeps then cost the changed region; state the callback face as a requires-clause (`{ cb.entry_top(st) } noexcept;` etc.); delete the dead bottom re-store; consider packed SoA rows (lo/hi/bot words) for the two nb*nv tables.

### opt/alias.hpp -- origin: fix
- #### `resolve_single_ids(defs, single, n_vars, max_rounds)` -- line 56: build the copy graph once (event_use_lists_t or a basic_forest_t over the records) and ride graph/sequence.hpp topological order, or a dedup_worklist_t keyed on def id, for O(D + A) convergence; flatten phi args into one client row + (begin,end) spans.

### opt/apply.hpp -- origin: fix
- #### `calculate_apply_plan(in_mask, clone_of_arg, clone_base, succs_rows, row_begin, row_end, extra_len)` -- line 80: emit rekeys as flat CSR edge indices (splice the edge array in place, no row re-scan); actually default the plan (clear clone_of) or document the half-populated shape on the malformed path; drop or use clone_base; name the row coordinates (a two-field struct, not std::pair).
- #### `calculate_row_shifts(rows, at, removed, added)` -- line 147: state both directions with a signed (intlen_t) delta, or rename to calculate_row_shifts_growth so the clamp is in the name; ignore/assert straddling rows explicitly.
- #### `calculate_row_shifts<version_v>(rows, at, removed, added)` -- line 173: keep; use as the pattern when the plain twin gets its shrink semantics fixed.

### opt/census.hpp -- origin: fix
- #### `calculate_census_tables(block_sites, def_of_site, const_of_site, value_of_site, n_vars)` -- line 77: hoist the three sizes before the site loop (or require equal-length rows, checked once); write const_value only when the const mask is set.
- #### `calculate_defs_in_region_mask(C, in_region)` -- line 109: nothing beyond the family-wide requires-clause contract.
- #### `calculate_innermost_first_headers(inner, nest)` -- line 132: replace the double loop with a stable sort on a (-depth, id) key (or counting sort over depths) -- fixes the complexity AND delivers the documented order.

### opt/cfg.hpp -- origin: fix
- #### `calculate_splice_plan<version_v>(succs_of_node, preds_of_node, entry, has_phi)` -- line 61: PAID this round ( version_v + the basic_forest_t rows + the ONE flat mutated edges buffer ) ; still open : decide "entered only from b" via absorbed_of chains or a small graph/dsu.hpp union-find instead of mutating the copied buffer at all .
- #### `region_uses_escape(def_site_of_var, args_of_site, lo, hi)` -- line 118: version_v; optionally a for_each_-style callback face so callers can compose policies.

### opt/cse.hpp -- origin: fix
- #### `calculate_dominator_scoped_memo_hits(dominator_tree, sites_of_block, key_args_of_site, queries_of_site)` -- line 72: drop ent_t::args -- memo stores (site, key_a, key_b, val) and compares args through key_args_of_site[e.site]: zero allocations per miss; consider a for_each_dom_dfs face in graph/dom.hpp (enter/leave callbacks) so the mark/truncate walk is stated once; optionally accept a client key-hash policy for large tables.

### opt/divcert.hpp -- origin: fix
- #### `check_exactness(m, s, D)` -- line 61: clamp or reject s >= 128 (and ideally D >= 2^63) in check_exactness itself.

### opt/dse.hpp -- origin: fix
- #### `calculate_dead_stores(events_of_block)` -- line 95: pack (group,key) into one 128-bit (or client-supplied) key for single-compare scans, or keep the window sorted/hashed; ignore unknown kinds explicitly; state the tiny-window assumption in the banner like cse does.

### opt/edge.hpp -- origin: fix
- #### `calculate_edge_state(out, exit_st, nv, refine_fn)` -- line 80: unify on iv_ns::iv_t rows (or one packed SoA) shared with ai_result_t; build out directly from exit_st in one pass (no zero-fill); fix the eligible_fn/extra_fn naming; state refine_fn as a requires-clause (`{ fn(state) } noexcept;`).
- #### `calculate_edge_readable(nv, def_site, window_lo, window_hi, extra_fn)` -- line 116: nothing beyond the family-wide requires-clause convention.

### opt/equi.hpp -- origin: fix
- #### `refine_by_keys(keys, cand, rep)` -- line 44: take keys as a const reference/CSR span and guard null/size; add version_v; rename (calculate_key_refinement / run_refine_round); replace the double loop with a stable sort on the serialized keys + graph/dsu.hpp union-find over equal runs -- O(n*K*log n) per round with no inner scan.

### opt/escape.hpp -- origin: fix
- #### `scan_position_escapes(args_of_site, arg_safe_of_site, alias)` -- line 85: version_v; optionally a for_each_position callback face for composability.

### opt/fix.hpp -- origin: fix
- #### `run_fixpoint(step_fn, max_rounds)` -- line 65: add the requires-clause; absorb the cse duplicate.
- #### `run_fixpoint_rebuild(rebuild_fn, step_fn, max_rounds)` -- line 89: consider expressing via run_fixpoint + a compose helper (or share the loop body through a detail ns helper); add requires-clauses for both callbacks.

### opt/hoist.hpp -- origin: fix
- #### `calculate_hoist_plan<version_v>(loop_row, header, preheader, in_loop, def_block_of_var, const_mask, dom_begin, dom_end, sites_of_block, args_of_site, eligible)` -- line 82: PAID this round ( the basic_forest_t rows + the CSR dup_args ) ; still open : bundle the loop/dom/table views into a query struct; bounds-check (or require) the eligible row; reuse the dom.hpp dominance query instead of the hand-rolled bracket test.
- #### `run_hoist_rounds<version_v>(...)` -- line 191: PAID ( the forest rows ) ; still open : express as run_fixpoint_rebuild + a step callback that returns "plan non-empty"; bundle the view parameters; state Build_fn as a requires-clause (`{ fn() } -> (defs, mask)`).

### opt/interval.hpp -- origin: fix
- #### `iv_equal(a, b)` -- line 62: none beyond the banner: move the ai_ns::solve_forward doc to ai.hpp (or add a one-line "driver lives in ai.hpp" pointer) so the file's banner stops describing absent code.

### opt/inv.hpp -- origin: fix
- #### `find_unique_outside_pred(preds_of_header, in_loop)` -- line 49: cross-reference the last-wins rule with shape.hpp::calculate_header_preds (same discipline, two spellings -- one shared doc line or one shared helper).
- #### `calculate_first_invariant_site<version_v>(...)` -- line 63: PAID ( the forest rows , matching the hoist plan 's face ) ; still open : early-break on first failing arg; consider a `for_each_loop_block` helper (header-then-row is also shape.hpp's vocabulary) so the idiom is spelled once.

### opt/ipa.hpp -- origin: fix
- #### `calculate_live_params<version_v>(eligible, softs, alive&)` -- line 56: none on the driver; the census's own row families below are the file's remaining flat-CSR reface.
- #### `calculate_call_site_census<version_v>(site_rows, n_callees)` -- line 146: PAID this round ( both row families ARE treversal_result_t CSRs , the count-prefix-fill ) ; still open : reuse site_rows in place instead of the sites copy (or make it a view).

### opt/layout.hpp -- origin: fix
- #### `calculate_reverse_postorder(succs_rows, reach, entry)` -- line 59: either derive RPO from search.hpp's DFS intervals (post numbering is already there) or extract this stack discipline as a shared for_each_dfs face; add version_v; reverse in place to save the second buffer.
- #### `calculate_trace_layout(succs_rows, reach, score_of_block, rpo)` -- line 98: version_v; consider a callback face (for_each_trace_edge) or zero_init/uninit out-params to match the BFS/DFS kernels' storage convention; skip-scan optimization is optional.

### opt/liveness.hpp -- origin: fix
- #### `calculate_block_liveness<version_v>(succs_rows, block_sites, args_of_site, def_of_site, skip_site, n_vars, max_rounds)` -- line 67: flatten to one `std::vector<char>`/bit-packed arena of nb x n_vars (or uint64 words), OR/compare word-wise; switch to a reverse-CFG worklist (dedup_worklist_t over blocks, revisit preds when live_in changes) for O(E+visits) instead of rounds; return a converged flag when the cap trips.
- #### `calculate_interference_rows<version_v>(...)` -- line 119: PAID this round ( the CSR return + the sort+unique pack -- ascending duplicate-free rows , ONE allocation ) ; still open : word-wise live sets shared with the liveness kernel (extract the backward scan as one for_each_site_backward helper used by both functions -- they are the same walk twice).

### opt/linform.hpp -- origin: fix
- #### `lin_term(L, k, v)` -- line 72: optional: std::ranges::lower_bound for the find/insert point (one search instead of find-then-insert).
- #### `lin_expand<version_v>(L, k, v, const_fn, absorb_fn)` -- line 140: convert to an explicit (id, coeff) work stack like run_dom_scoped_table/value_number; add requires-clauses for const_fn/absorb_fn; consider a step cap for hostile absorb cycles.

### opt/mem.hpp -- origin: fix
- #### `run_dom_scoped_table<version_v, MayKill>(dominator_tree, drop_at, events_of_block, may_kill)` -- line 73: optionally a per-group cursor/sorted-table face if tables grow.

### opt/region.hpp -- origin: fix
- #### `calculate_loop_member_flags<version_v>(n_blocks, header, loop_row)` -- line 136: none (trivial); optionally a zero_init out-param overload for callers that batch the masks.
- #### `calculate_dead_node_remap<version_v>(survivor_mask)` -- line 163: optional views::iota + partial_sum spelling; a companion for_each over survivors could spare clients the remap array when streaming.

### opt/ren.hpp -- origin: fix
- #### `build_copy_rename(n_vars, pairs)` -- line 43: hoist resolve into one shared (path-compressing) helper used by both functions -- compression while building keeps ren a forest with O(alpha) walks (cf. graph/dsu.hpp's discipline); add version_v; consider returning a "cap tripped" flag or asserting instead of silent partial resolve.
- #### `resolve_capped(ren, v)` -- line 65: same as build_copy_rename -- one shared compressed resolver; optionally return the terminal so callers can chain cheaply.

### opt/route.hpp -- origin: fix
- #### `calculate_supplier_routes<version_v>(preds, dead_blocks, dom0, dom1, max_join_arity)` -- line 70: none on the driver.
- #### `calculate_route_needs<version_v>(n_sources, n_vals, plan, reads, need&, bvals&)` -- line 182: PAID ( the CSR bvals + the seen-bitmatrix dedup ) ; still open : per-route closure cache (or a single settled bitset per (site,val) pair -- the walk then becomes O(total closure edges)).

### opt/sccp.hpp -- origin: fix
- #### `sccp_engine_t::pred_exec_into(p, target)` -- line 132: precompute per phi entry the owning edge ids once at run() start (or an inverted pred-slot CSR), making pred_exec_into O(#entries-for-that-pred); worst case today is O(Σ entries x row size).
- #### `sccp_engine_t::lower(v, tag, val)` -- line 150: either enforce it (tag==cn && tag==cn && cval!=val -> OVERDEF) or document the "client must meet CONSTs itself" rule at lower(); a debug assert would catch misuse cheaply.
- #### `sccp_engine_t::eval_phi(p)` -- line 163: early-exit the entry loop when r == sccp_od_v (meet is absorbing); same pred-entry caching as pred_exec_into.
- #### `sccp_engine_t::run(eval, guard)` -- line 185: binary-search the owning block (std::ranges::upper_bound over edge_base) or build a flat edge->block array alongside eexec; add the requires-clause for Eval; accept CSR inputs (basic_forest_t) for succs/uses; optionally test eexec in push_edge to shrink the worklist.

### opt/shape.hpp -- origin: fix
- #### `calculate_header_preds(pred_row, in_loop)` -- line 56: share the sweep with inv.hpp::find_unique_outside_pred (one kernel, two thin faces or one struct return).
- #### `calculate_loop_shape(pred_row, in_loop, arm0, arm1)` -- line 76: accept the raw succ row + slot pair and do its own validity filtering (or document the pre-filtering contract at the signature).
- #### `collect_exit_edges(succs_rows, in_loop, skip_from, skip_to, forbid0, forbid1, out&)` -- line 106: identify edges by flat index -- emit (from_block, slot) pairs (or flat ids into a CSR built once) so downstream rewrites can address the edge, and take a callback `on_exit_edge(from, slot, to)` (or zero_init out-param arrays) instead of the vector-of-structs out-param; dedup repeated targets within a row (or document the duplicates); add version_t.

### opt/split.hpp -- origin: fix
- #### `calculate_split_plan<version_v>(succs_rows, in_mask, seed_x, def_block_of_id, n_ids)` -- line 75: reconcile banner and code (materialize-and-say-so, or provide clone_of(v) as an O(1) arithmetic accessor over a positions prefix); take seeds as a span-like range (or single seed scalar) to avoid the temp vector.
- #### `classify_split_edge(in_mask, from, to)` -- line 126: take (from, slot) and consult the succ row for the target (or pass the flat edge id) so two same-target slots are distinguishable; either return primary_v for a caller-named edge or drop the arm from the enum and document that break-vs-primary is caller policy.
- #### `check_split_uses<version_v>(merge_mask&, bail_ids&, uses_of_site, site_block_of, in_mask, P, hphi_face_fn)` -- line 159: add the requires-clause for hphi_face_fn; dedup bail_ids (a seen-bitmap over nv, or sorted insert); consider also emitting the through-only remap set (mirror of merge_mask) since every caller needs it.

### opt/structure.hpp -- origin: fix ( this session )
- #### `make_branch_face(row, node_count)` -- line 192: none material (a full-distinct-count variant if a consumer ever needs arity > 2 routing).
- #### `calculate_loop_form<version_v>(succs_of_node, natural_loop_row, layout_pos)` -- line 238: accept an optional in_loop mask beside the row (the census and the arm tests then read O(1)); take the header as an explicit param (or assert row[0] == header) to fail loud on row-trust breaks.
- #### `calculate_if_form<version_v>(succs_of_node, guard, join, barrier, uninit_arm0, uninit_arm1)` -- line 378: reuse region_ns::calculate_skip_region for the arm floods (or extract the shared cut-flood once and let both files ride it); hoist the work stack into client storage (a zero_init scratch param) for the hot caller; document the mask state on every bail kind at the signature.
- #### `calculate_sese_structure<version_v>(succs_of_node, entry_node)` -- line 587: the outermost region 's member run still walks its whole subtree ( the dom-preorder run 's own limit -- a nested-region inheritance scheme would share the walks , the galactic side of the ledger , NOT taken ) ; the parent links could ride one union-find over the containment lattice ( nr is small , the nr^2 tests read cheap ) ; the region kind could take the branch face from the CLEANED rows (one table face).
- #### `calculate_structure_plan<version_v>(succs_of_node, entry_node, layout_order)` -- line 1083: drop the duplicated table members (keep the sese member, thin accessors for the old names) or move the form tables INTO sese_structure_t; the per-guard barrier clear could ride a CSR of enclosing headers built once (it is -- the enclosing rows ARE built once; only the mask copy is per-guard).

### opt/vn.hpp -- origin: fix
- #### `value_number<version_v>(n_vars, dominator_tree, sites_of_block, site_info, args_of_site, preds_of_site, const_mask, const_val)` -- line 97: consider a hash or sorted-insert key for the table (or keep linear but document the small-table assumption); precompute per-block phi taint sets once (one pass over sites_of_block[b] building the arg-dst adjacency) instead of per-candidate rescans; unify vn_op_t::sort_key with mixed_sort_key (one function, two thin faces); state the ren-acyclicity invariant at the resolve lambda.
- #### `mixed_sort_key(n_vars, const_mask, const_val, v)` -- line 315: make vn_op_t::sort_key call this (or vice versa) so the (1<<63)^val tag exists once.

### opt/alllib.hpp -- origin: fix
- #### `mixed_sort_key(n_vars, const_mask, const_val, v)` -- line 315: the __has_include guards make the file self-configuring but silently partial -- a sibling include that fails to exist drops a kernel family with no diagnostic; consider one canonical include path (the file sits next to them) with plain includes, or an MJZ_STATIC_ASSERT-style presence check for the core set (base/mark/vn/sccp at minimum).


## the improvement ledger ( cross-file , ranked )

### tier A -- correctness / contract consistency
1. `opt/shape.hpp collect_exit_edges` -- non-canonical edge identity :
   `exit_edge_t{from,to}` with no CSR index , LOSSY on parallel arcs (
   a row `[A,B,A]` pushes two indistinguishable `{b,A}` pairs ) , plus
   the `std::vector<exit_edge_t>&` out-param face where the canon is
   callback-driven client storage . RESOLVED : re-faced over
   the CSR ( the edge index IS the identity ) with a callback emission
   face ; the bool contract ( degeneracy / forbid bail ) unchanged .
2. `mst.hpp` kruskal -- the family 's junk tier is inconsistent : prim
   ( l.146 ) and boruvka ( l.222 ) carry `v >= n` guards , kruskal does
   not ; s51 never feeds junk so the gap is silent . FIXED this session
   : the guard + a junk-fed fuzz shape ( the family is now uniformly
   junk-tolerant ) .
3. `opt/census.hpp calculate_innermost_first_headers` -- the banner
   promises stable ties ( " ids ascend within a depth " ) but the
   exchange sort performs non-adjacent swaps : counterexample
   `nest = [1,2,1,9]` answers `[3,1,2,0]` ( id 2 lands before same-depth
   id 0 ) ; the s70c oracle was deliberately weakened after " the
   family said no " . RESOLVED : the stable
   ( depth desc , id asc ) sort at O(H log H) and the oracle
   re-strengthened to the full contract order .
4. the deps family 's divergent error policy : `rdeps::defuse_resolution`
   asserts-and-continues where `udeps` returns false -- release builds
   answer two different behaviors for the same contract break . OPEN (
   main-born substrate ; needs the author 's ruling , both are his ) .
5. the clean-rows CONTRACT kernels ( per the s63 removals , NOT warts ) :
   `distances.hpp` 's DAG kernel , `rmas.hpp` 's min-equivalent +
   transitive reduction , `schedule.hpp` ( wholly ) -- the scc /
   transpose delegation meets junk first , the removed guards were
   provably dead . the leftover guards inside rmas 's min-equivalent
   ( l.1136 / l.1217 vs the unguarded l.1061 / l.1084 in the SAME
   function ) are the one inconsistency to resolve when that file is
   next touched .

### tier B -- canonicity ( fix-born style alignment )
1. `opt/equi.hpp refine_by_keys` -- the tree 's only `off` file : a raw
   `std::vector<uint64_t>*` keys parameter ( null / size unguarded ) ,
   no `version_v` , an O(n^2) pairwise scan for what a sort answers .
   RESOLVED : the canonical face ( version_v , spans , the
   sort-based O(n log n) with identical rep-of-first-equal semantics )
   verified differentially against the old engine .
2. `opt/sccp.hpp run()` -- the popped edge 's owning block recovered by
   a linear scan down `edge_base` per pop ( O(E x nb) worst ) . FIXED
   this session : the binary search ( `upper_bound` ) -- no behavior
   change , the existing s65-s70 coverage stands .
3. the hand-rolled worklist family vs `dedup_worklist_t` -- ALL
   RIDDEN NOW : `constraints.hpp` 's SPFA trio , `opt/mark.hpp` '
   s wl+flag ( the ever-marked guard -- the s65 lesson ) , `opt/
   escape.hpp` 's rescan closure ( the BFS face ) , `opt/region.hpp`
   's count-prefix-fill ( the filtered-row-views ride ) , `opt/
   structure.hpp calculate_sese_structure` 's member / parent scans
   ( the entry-time run + the O(1) endpoint test ) , and the four
   that closed this round : `opt/ipa.hpp calculate_live_params` ( the
   reverse caller rows + the fn worklist -- a flip re queues exactly
   the callers ) , `opt/route.hpp calculate_supplier_routes` ( the
   successor transpose over in-range-filtered row views + the
   pending-count wake , O(nb+E) ) , `ssa_opt.hpp` 's eliminate_dead_code
   ( the dedup worklist with live_source kept as the ever-marked face
   , the packed one-word definer row ) , `opt/vn.hpp` + `opt/mem.hpp`
   ( the twin dom-preorder frame stacks are base.hpp '
   s for_each_dom_scoped_block now -- one walk , two clients ) . KEPT
   BY RULING : `opt/structure.hpp calculate_if_form` 's private
   cut-flood work stack ( converting it to region.hpp 's skip_region
   pays a CSR rebuild per flood -- the private one-stack-two-arms
   face is the cheaper spelling of the same walk ; recorded here so
   the ruling survives ) .
4. the duplicate sub-algorithms : three of four CLOSED --
   `sequence.hpp` 's five Kahn bodies are one kernel + four thin
   faces ( the events kernel owns the body , the plain / sequenced /
   waves faces ride it with dummy or capturing callbacks , byte-
   identical outputs ) ; `opt/cse.hpp calculate_fixpoint_rounds`
   rides fix_ns::run_fixpoint ( one quiet-round count definition
   in-tree , the banner contradiction resolved at the ride ) ;
   `ssa_opt.hpp merge_straight_line_blocks` 's alias walk is dsu.hpp
   's rankless disjoint_set_union_t ( the live root stays the root )
   . STILL OPEN -- `euler.hpp` + `biconnect.hpp` 's O(E x delta) twin
   rescans where `flow.hpp` 's 2i / 2i^1 arc pairing is the lib 's own
   answer ( the pairing IS static under row-order consumption -- the
   twin table or the paired renumbering needs its own equivalence
   argument + the s52/s53 pins ) .
5. `ssa_rename.hpp` -- ~13 vectors per call vs the single-arena
   discipline , the `calculate_reflow_plan` cross-namespace name
   collision ( different semantics in graph_ns ) . OPEN .
6. `rmas.hpp` -- `loads_raw` jagged `vector<vector<pair>>` + the
   per-call `member_id_of` n-word allocations + the O(depth)
   `dominates()` walks against its own dom-interval table ; three
   rebuilt split networks . OPEN .
7. `regalloc.hpp build_interference_forest` -- O(T^2) all-pairs sweep (
   main-born low-level ; the endpoint-sweep fix is O(T log T + I) ) .
   OPEN .

### tier C -- doc-vs-code mismatches ( all resolved )
1. census.hpp 's stability banner -- FIXED ( with the sort ) .
2. `opt/ai.hpp edge_state_at` -- FIXED : the junk arm 's comment now
   says the default rows are TOP ( full range , bot stays false ) .
3. `opt/interval.hpp` 's banner -- FIXED : the header names the split
   ( iv_ns is the lattice HERE , the ai_ns driver lives in ai.hpp ) .
4. `opt/cse.hpp` vs `opt/fix.hpp` -- FIXED : the quiet-round count
   has ONE definition ( the run_fixpoint ride , the cse banner
   restated to the delivered discipline ) .
5. `layout.hpp` 's chain tie-break -- FIXED : the banner states the
   delivered rules ( the seeds by lower id , the chain step by the
   earliest CSR slot -- an equal weight never displaces the earlier
   arc ) .
6. `distances.hpp` 's DAG banner -- FIXED : O(V log V + E) stated (
   the cyc check + the layered Kahn + the wave sort is the log
   factor ) .
7. `opt/sccp.hpp lower()` -- FIXED : the pre-meet contract is stated
   at the kernel ( a CONST x CONST value conflict is silently
   ignored -- tag equal , no write ; the client must sccp_meet its
   CONSTs itself before lowering ) .

### tier D -- the low-level voice ( main-born , not style targets )
`stated.hpp` + the deps family + `reach.hpp` carry the compiler-project
voice ( no doc banners , typo 'd identifiers : `dgree` ,
`speculitive` , `teranary` , `plese_` , `yeild` , `immidiate` ,
`heap_strotage` ) . they are substrate , not the style reference ; the
typos are the author 's own and STAY ( the no-churn discipline on
main-born files ) .

---
