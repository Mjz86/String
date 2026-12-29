- [ ] THE auto&& TEST-SIDE REMAINDER ( the 52nd round 's a4547eb sweep : the LIB headers r fully swept -- 154 params across 35 files , every const auto & in param position now auto && ; the for-loop element bindings + the local row bindings stay by the author 's own pattern ( his ssa_events.hpp keeps [ & ] ( const auto &event ) element lambdas ) ) : a follow-up sweep over the TEST harnesses ' own const auto & params is the author 's call .
- [ ] THE reach.hpp WATCH-ITEMS ( the 52nd round 's opinion , both author-call , neither a correctness risk ) : ( 1 ) traverse ( ) re-assigns begin_temp / end_temp per root ( twice a traversal -- a reusable scratch discipline would shave the fallback constant ) ; ( 2 ) the forward / backward representative picks happen at CONSTRUCTION on the condensation -- after enough traverses change the graph 's effective density the representatives go stale ( never wrong , just less useful ) .
- [ ] THE OPT STYLE CAMPAIGN ( the 51st round 's ruling : opt stays in opt , align with the CANON style -- the algo.json verdicts name 158 non-canon opt entries ) : the classes -- ( 1 ) hand-rolled worklists / BFS ( flow 's dinic BFS + residual reachable_side , distances ' eccentricities BFS + the BF/Dijkstra sub-engines -- the canon 's own rule : every hand-rolled work+in_work+push dance rides dedup_worklist_t ) ; ( 2 ) missing requires-clauses ( ~20 faces -- the callback contracts undocumented at the signature ) ; ( 3 ) junk-contract gaps ( cut 's assert-instead-of-skip , distances ' unmet junk contract , deps ' unguarded junk ) ; ( 4 ) no version_v faces ( 4 ) ; ( 5 ) comment-less faces ( optimize.hpp 's ordering trio ) ; ( 6 ) hand-rolled UF ( matching 's blossom ) . each class owes its conversions + the fuzz gates ( s119 flow / s54+ s123 distances / s121 cut+matching / s113-115 deps ) .
- [ ] THE CSR SWEEP 'S REMAINDER ( the 51st round ) : sccp_engine_t 's phi_entry trio ( the client-facing input contract , pinned by s126 -- the canonical form wants a forest pair or a two-payload forest face ) , rmas 's loop_begin rows , the interval_begin / interval_end pairs ( structure.hpp + reach.hpp -- a forest-of-permutation form , the dominator kernels ' public results , many callers ) . each its own round .
- [ ] THE 49TH NORMALIZED-MAIN ROUND 'S OPEN TAIL : ( 1 ) the ctest verdict recorded : 443/452 green ( 98% ) , the eight reds = the resurrected-door rot below ; ( 2 ) THE PRE-EXISTING GCC SEAT WARNINGS ( -Wsign-conversion x13 + -Wshadow x6 in s47/s52/s121/s122/s125/s127 -- the clang-19 strict lane was always the 0-warning gate , the gcc face never was ; the cleanup is its own round , the author 's call ) ; ( 3 ) THE TWO DEAD STUBS ( graph_fuzz/scc/s85_scc_analisis_round.hpp the typo leftover beside the live s85_scc_analysis_round.hpp + graph_fuzz/ssa/s98_linear_analysis.hpp the retired guard-only file -- no seat bodies , no TUs , removal is the author 's call ) .
- [ ] THE NAMING-LAW DEBT ( standing from the 49th ) : every NEW runnable file under mjz_lib/graph/ owes its normalized main ( int run_<rel-path-with-/-as->_(int argc, char **argv) ) + its row in run_mains.cmake the same session it lands -- the table is hand-maintained now .
# TODO -- the checklist of things to do ( the 8516cdd split : the todo responsibility moved out of CONTINUE.md , which now carries the state + the protocol only )

> **IMPORTANT.md IS A MUST READ** -- every session starts there ( the
> author 's 79deb7b ruling ) ; its pitfalls + its loop + its archive
> contract are not optional .

## the action items ( the head of the list , newest ask first )
- [x] THE f0e7958 COVERAGE-MAX ROUND ( the author 's live ask : " btw also fuzz the whole graph lib and try to max the covrage " ) : PAID across the 39th + the 40th -- the fresh two-window gcov measurement ( the 39th ) + THE PATTERN SEAT ( the 40th , the 5ebe903 ask " making more pattern fuzzes " ) : s104_pattern_dark_map.hpp , six deliberate families each with its own differential ( the aliased + short edge rows , the AI widening staircase + the give-up + the junk preds , the divcert rejects , the alias phi-agree arms , the deps never-called state-space faces , the toposort early-exit event arms ) , the fresh two-window aggregate + COVERAGE.md re-cut ; the successor 's remainder : the same classes under the OTHER closures ( the empty-dead instantiations the map 's tail names -- ssa_rename 's 56-line block , matching / lcm / ssa_opt / bits ' callback arms ) , one seat per family .
- [ ] THE 39TH ROUND 'S MEASURED FOLLOW-UPS ( the perf seat 's own findings , the author 's call ) : ( 1 ) THE DOMINATOR-KERNEL BOTTLENECK -- DIAGNOSED the 39th ( the 41c1b7f ask , the domwhy probe ) , THE CURE ( a ) PAID the 41st ( the edeb2af ask : calculate_dominators_from_entries_pred wired into the lin -- the preds passed straight through , the impl 's own copy + make_inv retired , the same-box -138 ns/def delivered : the kernel face 578.0 vs the pred path ~440 ns/def @1e6 ; the sweep 's pre-reserve paid too -- the cyclic family the sweep 85.6 -> 55.5 , the full make 242.7 -> 154.0 ) ; STILL OPEN : ( b ) the entry-set collapse / the semi-dominators path for the walk 's own ~10x-over-DFS floor ( the LT proper 's memory wall ) ; ( 2 ) THE MEMORY-WALL DRIFT ( the inv CSR + the pre-pass bend past 1e5 -- the arena layout / the prefetch lanes ) ; ( 3 ) the B metric seat 's BIG-PROGRAM corpus is the standing fuzz 's missing window ( the 30..59-stmt draws caught TWO latent miscompiles the <= 10-stmt windows never drew -- the corpora should widen permanently ) .
- [ ] THE oc_a BLUEPRINT 'S HEAVYWEIGHT ARMS ( the 36th session 's leftover ) : the agent_a_blueprint.md carries the full A1-A3 + B1-B3 design ( the run_constant_propagation event/source encoding over the minijz def graph , the dummy-phi trick for eliminate_dead_code , the CFG rewrite + merge_straight_line_blocks ) -- the lean landing rode the parent 's engine + the calculate_live_defs cross-gate only ; the kernel-driven build is the natural next-session seat if the author wants it .
- [ ] THE SMALL-BOX BATTERY GATE ( the 36th session 's find ) : the whole-library aggregate TU OOMs at this box 's 4GB ( cc1plus killed , -O0 too ) -- the battery include set itself untouched this session ( the gate rides the 35th 's green record ) ; a small-box session wants the split-suite gate ( the per-header driver TUs ) before any aggregate trust .

- [ ] THE ROUND-TWO OPEN SEATS ( the judge 's notes , non-blocking ) : ( 1 ) THE run_scripted GOODBYE-FRAME DROP ( w9_e 's find : the direct face drops the quitting step 's final frame -- the host contract , the author 's call ) ; ( 2 ) THE SETTLE-STARVATION RACE ( w9_a/b/c : the small-settle run_piped starves the stdin pump , the trailing q never consumed -- a tui_host.hpp contract seat , settle >= 30 the working spell , the author 's call whether the face wants a floor ) ; ( 3 ) THE value_alias MULTI-READ VOID ( w9_f 's pin : the alias pour voids under a multi-read in update_all_copy_targets -- the lib semantic , the author 's call ) ; ( 4 ) the w9_c saturating movers ( the wall-clamped cursors -- the key-probe 's 8-vs-16 reads them as clamped , the cross-key streams still differ -- a UX note , not a defect ) ; ( 5 ) the timing eras for w9_e/w9_g read the tail alone ( the stamp-span caveat , the lane 's own clock ) .
- [x] THE 37TH INTERACTIVITY RE-RUN ( the author 's live-chat ask : " re-run this competition with emphasis on the intractivity , the judge should play the games via --live / --intract flags ... using atomic ring buffer for non blocking input " ) : the w8 fleet 's aggregates were SUITE-ONLY ( 571 facts / 0 fails but zero interactive play -- the " run all took no input " ) -- the re-run rides the REAL seats again ( the 8 lanes , the own projects ) with THE INTERACTIVE CONTRACT : every game a tui_host_t app ( the spsc-ring stdin pump , the 6b74daa cause-and-effect closure state ) , every aggregate a playable binary with --live ( run_interactive , the tty face ) + --interact=<script> ( run_piped , the deterministic judge 's audit path ) , THE JUDGE PLAYS EVERY GAME ( keystroke scripts through the pipes , the input-must-mutate-the-state gate , a DNF for the input-deaf ) -- the JUDGMENT.md v2 ( gold/silver/bronze + the INTERACTIVITY citation replacing the diversity one ) . [ the pre-flight PAID this session : the e16175c upstream merge verified ( battery 18/0 + the lattice judge 0/20 + the wonder judge 0/40 after the 7 re-pinned fold-seed facts ) + the new lattice components fuzzed ( 6 seats / 0 fails ) + tui_host.hpp + spsc_ring.hpp confirmed as the interactive substrate ]
- [x] THE FINDS-LEDGER SEAT : CLOSED -- the author 's e16175c moved join_lattice 's fold seed to value_alias ( the identity ) , the singleton-{CPY} mask round-trips for all eight ops ( fuzz_full_lattice 's seat pins it ) , the fleet 's stale-seed facts re-pinned -- the design question answered by the author himself ; retired here , nothing rides the successor .
- [ ] THE PAIR 's R GENERALIZATION ( the 19edf8c + ae91013 riders , reshaped by the 3dfa1cc round : the twins r GONE -- the R seat now rides the PAIR -- the zero-init mutable index ranges + the subranges as the pair 's two scratch seats , basic_forest_t storing R , the index_range_shrink_to_impl_ pop-backs , 2 callbacks for the 2 slots , nothing taken as a param whose size is unknown )

- [ ] THE UNDONE-THIS-SESSION LEDGER ( the c3ef7e7 ask ) : ( 1 ) the 1e5c3b1 packed-pair join table -- the author 's alternative to the landed 256-seat table ( " 8x8 statespace is 64 states , each with 3 bits , ( mask1 , mask2 , mask3 ) >> ( op1 * 8 + op2 ) " ) -- the packed 24-byte pair table + the shift extraction , his call whether to swap ; ( 2 ) MOOT ( the 3dfa1cc pair round : the spanned family removed -- the undirect callbacked + the filtered twins retired with it , the pair serves the caller-owned storage directly ) ; ( 3 ) the imidiate_dependants_of_def_that_are_in_scc member now rides UNREAD ( its sole consumer was the pruned fixpoint driver ) -- the 35d4f8d struct-layout latitude covers the removal , the author 's call ; ( 4 ) the tui_ssa_comp flavor strings that still say " the fixpoint sweep " + " six twins " in places -- the mirror checks + the call sites r re-pointed + green , the prose cosmetics r the leftover .
- [ ] THE 8e81b99 PATCH-ARRAY SEAT ( the author 's own alternative spelling -- the DP join array assuming join ( copy ) = join ( copy-target ) + the after-pass patching per copy -- the landed df face needs NO patch ( the climb 's chain hop carries the copy 's value , the copy 's own word stays copy ) ; his call whether the patch-array form is wanted as an alternative face ) .
- [ ] THE DF ROUND 's OPEN SEATS ( the 932fa29 round paid the inverse-frontier band DP -- update_operation_egare_df + the make_eager_df twin , the on-the-fly idom-chain bands + the unreducible cut + the scc sweep + the valve , the probe 299999/0 + the 64-chain 1953-vs-62 + the NOCUT leak seat ; the open remainders ) : ( 1 ) THE POOL 'S BLIND SPOT -- the random pool 's unreducible args r all UNVISITED ( idom = -1 , the climbs die at -1 ) so the cut 's leak class ( the const-with-live-idom , the impure-call-with-args ) NEVER draws -- the pinned s101 seat carries the cut 's A/B alone , the author 's call whether the fuzz wants the const-with-args seeds ( the empty-arg coupling relaxed ) ; ( 2 ) THE STORED-FRONTIER ALTERNATIVE -- the author 's own " maybe we dont need to even store the frontiers ? " answered YES ( the on-the-fly climbs ) , the stored forest + the scc-condensed walker as the OTHER extreme ( the scc_condensed IDF function as the driver ) stays UNBUILT -- the author 's call if he wants the forest form too ; ( 3 ) THE VALVE 's HONEST COST -- the nest seat 18 vs 24 + the random pool +38% climbs ( 948508 vs 1309113 -- the same class the dp face pays +29% ) -- the same-depth cyclic families pay the repetition , the author 's call whether the df wants the memo-hybrid there .
- [ ] THE DEFINITION ROUND 's AUTHOR-CALL SEATS ( the c972928 round paid the SCC direction + the copy-target extension + the definition-oracle + the minimal-diff challenge ; the new-design review round then paid the author 's dcc6e6b rewrite + the 8b648ba + 383b06f / 9c46883 rulings ; the open remainders ) : ( 1 ) THE TARGETLESS-HYBRID -- the eager 's boundary is the per-node strictly-dominated region for the parametered words + the FULL arg closure for the targetless junctions ( the 6945e68 pred-DFS-union reading ) -- the author 's call whether the eager ever runs off the fixpoint ( the standing Gauss-Seidel open item -- NOTE the 7dd2a10 round : BOTH faces r the SAME subgraph walk now , the static words r order-independent , the criterion holds structurally -- the open item is the targetless-junction boundary alone ) ; ( 2 ) the region-vs-per-node reading of " TARGET WHO DEF DEPENDS ON " ( the per-node regions implemented , the d5 evidence in the asks file , his call if he meant the global one ) . [ the all-constlike assert seat is PAID -- the 21st session 's debug lanes ( the 543a209 ask ) exposed it + the guard reform made it hold on every legal draw , the A/B in lessons ' top entry + ALGO 's weaknesses note ]
- [ ] THE LADDER IDEAS SEATS ( the copy2 round pays half of the old list -- the op ladder IS the branchless-friendly enum now ) : the euler first-occurrence seat as the ( domdepth , wave ) total order ( one tour replaces the wave computation -- the heap comparator becomes a seat compare ) ; the copy-chain union-find .
- [ ] THE INTERACTIVE ROUND 's UX REMAINDERS ( the judge 's notes , non-blocking ) : wordloom 's discoverability ( the only app the generic key trio cannot wake -- its alphabet is ,.[]ix/0az , the judge verified it interactive on its own keys ) -- consider a visible key legend line the generic keys also demo ; agent D 's fuzz window is the fleet 's lightest ( 6,117 -- the breadth cost ) ; the discovered fix-later warnings are all PAID ( tollroad 's unused tax , phiq 's shadow , the lambda captures , the sign conversions -- cleaned in place this session ) .
- [ ] THE KERNEL 's SECOND-CALL NOTE ( the out-of-contract seat , still standing ) : compute_linear_analysis re-invoked with its OWN output re-interprets the analysis classes as opcodes ( the opcode + analysis share the word ) -- the seed split fixed the in-run conflation but the re-invocation itself stays the author 's call .

  - [ ] the author-call frictions the round surfaced ( main-branch seats , documented not fixed ) : byte_str format() 's const-char*-as-pointer-hex + the not-formattable std::string ( nightrun F3 / vncost F1 ) ; the census last-def-wins position-blindness ( livepulse F1 -- the standing author-call pin ) ; the coloring faces ' missing legality witness ( ringfeud F3 ) . the uintN.hpp standalone gap is PAID ( the author 's f33ce36 split : uintN_impl.hpp + the wrapper -- see the next item ) .
  - [ ] the ALGO-anchor refresh note : the tui_comp usages are test material ( not catalogued , the coverage ruling ) ; the competition 's QUERK notes landed in the entries themselves .

  - [ ] the TUI-round author-call worry ledger ( the reports' numbered frictions , each with its disposition ) : MAIN-ORIGIN seats ( outside the permission ) -- reachability_checker_t 's missing const can_reach ( evacmap ) , uintN_t 's 64-multiple requires ( marquee ) , dom 's 4-arg append-face trap + zero banners ( gridfault ) , scc 's canon-condensation sort key + three_way_compare taking NODE ids + the total-order tie behavior ( streetfair ) , make_basic_inv_forest_callbacked 's 5-callback ordering ( streetfair ) . FIX-ORIGIN design calls -- vn 's const-only thin face + the block-0 hardcoded walk root ( baggage + vendomat CONVERGENT ) , dse 's discovery-order output + site-numbering doc ( copydesk ) , route 's is_graph-on-plan-false ( the plan forests are id-carriers ) + the " route " name ( liftcab ) , apply 's growth-only clamp + the prose-vs-code boundary row ( conveyor ) , bits ' one-read-source-per-event + no input-seed face + the OR-merge across program points ( marquee -- the SSA requirement is the real design note ) .
  - [ ] the showcase extension : the TUI gallery lives repo-side ( graph/test/tui_frames.hpp ) ; porting the 16 renderers into minijzc 's graph_opt_showcase.cpp dashboard is the author 's-side wiring ( his repo , his call ) .

  - [ ] the SSA-bundle-heavy opt families still carrying no graph_user ( the TUI round paid 8 : bits / dse / vn / cse / alias / census / route / apply ; still open : base / use_lists / ssa_opt / ssa_debug / lcssa / cfg / mem / ipa / linform / edge / divcert / semicolor / split / shrinkwrap / fix ) -- the natural next round .

- [ ] THE FORWARD-PASS REVIEW ROUND 's AUTHOR-CALL LEDGER ( his 3ec7fcb " see if these r ok " + 5e53c8b " ewview the code " ) : the review PAID -- the inclusive-scan bug under his new forward fill caught + fixed ( ASAN-proven , the exclusive-scan idiom from the inversion kernel 's own line ) , the moved user tree 's 101 includes re-anchored ( his " fix the includes " removed the std half , the relative half was one level short -- the no-I contract broken at the new home ) , the forward-order migration across the fuzz oracles ( s45a + s56 ) + the battery ( ssa_test ) + the ux expectations ( substrate + dominance + ssa -- each value re-derived , the per-pred reaching defs order-independent ) . the REMAINDERS ( all author-call ) :
  - [ ] make_basic_undirect_forest_from_directed carries NO junk guards ( the inversion kernel 's new junk convention not applied there -- junk burns `nds[edge]++` OOB at csr.hpp : 827 / : 844 ) : extend the guard or state the clean-rows contract at the face .
  - [ ] the inversion kernel 's edge_map id-vs-count semantic gap : `edge_map` 's first arg is the SOURCE-ENUMERATION position ( junk ids burn ) while `param_callback` 's edge_count counts KEPT edges only -- a rider sizing a side array by the param and indexing by the id overflows on junk input ; the clause states neither .
  - [x] ssa.hpp 's `#include "bijective.hpp"` REMOVED ( the 40th 's TODO-reduction ask ) -- the redundant include dropped , the aggregate + the standalone gates green .
  - [x] `node_end_callback(+node_index++)` -- the unary `+` added ( the 40th 's TODO-reduction ask , csr.hpp : 904 ) , the twin 's idiom restored .
  - [ ] OPT_VS_GRAPH.md 's numbers are pre-landing ( the format pass retired + ren.hpp 's removal by his own hand + the deps family renames ) -- the refresh of the mechanical-signal table is an ask away .
  - [ ] the minijzc main branch 's allocation-quality note ( the audit table 's 573 -> 516 housed , proven NOT this round 's order flip -- the copy-rename-migration era 's cost , outputs unchanged ) : a regalloc-coalescing follow-up , the author 's call .
- [ ] THE UX ROUND 's AUTHOR-CALL LEDGER ( the author 's 2d806e3 ask : " using contextless agents test the UX of the graph/*.hpp files and opt/*.hpp , the agents may not read the api from the test/.../*.hpp files " + his 45a0002 " every api and functionality , scenario and header " + his a748ce2 " fix the easy ones , skip the expensive " ) : the fleet PAID -- 16 contextless agents ( 8 graph + 8 opt ) , every non-test header driven , the usages + reports now in mjz_lib/graph/test/test_users/ux/ ( the author 's own re-home , 16 programs 1,082 checks 0 failed after this round 's re-anchoring , the two-TU ODR probe green ) ; the easy fixes landed ( the typo renames inludes->includes + cacon->canon , optimize.hpp 's bijective include , basic_index_range_t re-exported , the idf keep_idf + ssa_destruct copy_callback clauses honest , the escape row guard , the inv mask guard , the csr inv-builder junk guards + the keep-none edge , the mst twin-convention line ) ; the forward-order migration PAID this round ( the fuzz oracles + the battery + the ux expectations re-derived against the fixed forward fill ) . the REMAINDERS ( all author-call ) :
  - [ ] the format_* faces undrivable ( the queries agent : format_node_state formats a span , is_formatted_c<span> is false -- the placeholder-clause class , the known trap item ) .
  - [ ] the dot.hpp string consumption ( the basic_str_t view UX took 4 attempts -- bview is a nested type , the view has no data/size ) : an author-call doc note or a view face .
  - [ ] mst 's prim vs kruskal/boruvka on one-arc rows ( 7 vs 6 -- the twin-convention banner landed , the kernel-side divergence is the author 's call ) .
  - [ ] the contracts-in-bodies class ( the top UX complaints ) : the sequenced-components return packing , the dijkstra distance layout , the schedule MII flat-edge-id keying , the census last-def-wins def_block , the run_constant_propagation phis_of_block shape rule ( the edgeless-forest crash ) -- each pinned in a ux report , the header-side notes are the author 's call .
  - [ ] QUICKSTART.md lives in graph/test/ ( the author 's own 9e57c9d move -- off-limits to a fresh user by the UX rule ) : the no-entry-doc UX consequence is recorded , the location is his ruling .
- [ ] THE e4644fa REVIEW 's OPEN SEAM ( the author 's ask : " see if this can replace the old component " + " i dont like that dest=junk is just ignored " ) : the review PAID ( both faces land entries in the catalog 's ssa section ( today algo.json ) ; the agreement probes rode the session archive , the s94 fuzz round pins the same contracts in-tree now ) -- calculate_live_defs AGREES EXACTLY with opt/mark.hpp 's calculate_live_sites ( the identity bridge , fuzzed in s94b ) ; make_copy_rename is the version-honest SSA rename but NOT a drop-in for opt/ren.hpp 's build_copy_rename ( 2265/26070 disagreements on random ordered streams , ALL capture-then-redefine -- the old conflates SSA versions ; the new anchors at capture time ; the two agree on single-version streams , pinned hard in s94a ) . the open author-calls : ( 1 ) ANSWERED -- the s65 old-contract section retired with the face ( the author 's 2d806e3 removal ) ; ( 2 ) the junk-dest skip ( his own flag ) : it names no var -- the cheap honest meaning is a debug assert ; a semantic answer needs the fresh-slot spelling his -1 already uses for sources ; ( 3 ) the result-domain widening past var_count ( fresh-slot answers ) is a caller contract to state . the compile fix PAID ( bool->auto on the root finder lambda ) .
- [ ] THE NON-GRAPH OTHER-COMPONENTS ROUND 's AUTHOR-CALL LEDGER ( the author 's " the other components of the lib " ask : SIX first-time-user programs over the non-graph families -- slotcar ( allocs , 45 ) , dumbwaiter ( threads , 43 ) , bakery ( byte_str + formatting , 57 ) , observatory ( uintN/uintdyn/uintconv/maths , 57 ) , patchbay ( the tuple family , 43 ) , aquarium ( containers + lifetime + id , 45 ) -- 290/290 PASS , zero warnings on g++ AND clang-19 strict , the reports + the aggregate in mjz_lib/test_users/reports/ ; the paid riders + the compile-order-knob findings live in all_users.hpp ) :
  - [ ] allocs : the default-upstream escape ( uses_default_upstream_forwarding defaults 1 -- a bounded arena silently forwards overflow to global new , generic_alloc.hpp:140 ) ; the ref 's own dtor reads the dead vtable on a dangling ref ( alloc_ref.hpp:700 ) ; wrong-allocator deallocate silently succeeds + leaks ( the " wrong allocator UB !! " assert unreachable when an upstream exists ) ; the non-top stack pop deletes arena memory under the default empty ref . each pinned by a slotcar check -- author 's call .
  - [ ] threads : the lock_guard try-form 's unconstrained clause ( a try-less mutex hard-errors at instantiation -- no try-face concept in-family ) ; the three attempt-count loop shapes behind one try_lock ( bool , uint64_t ) signature ( bit_mutex vs big_mutext vs mutex_ref -- bit returns-false , the other two BLOCK ) ; mutex_ref 's asymmetric RAII ( ctor doesn 't lock , dtor always unlocks -- guaranteed underflow ) ; the referenced integer IS the lock state ( payloads get clobbered ) ; the four optional files ( recursive_mutex / jthread / counting_semaphore / worker ) do not exist . the declval noexcept fix PAID .
  - [ ] byte_str + formatting : implace_str_t::operator()(b,e) silently returns empty ( the wipe at implace_string.hpp:264 ) ; the fixed-float formatter strips trailing zeros ( "{:.2f}" 3.5 -> "3.5" , traits.hpp:3688 -- printf says "3.50" ) . the vformatln_to / vformatlna_to newline loss PAID ( the free v faces forward to their ln members now , the bakery checks flipped from BUG PINNED to FIXED ) . the base.hpp -> optional_ref standalone-include fix PAID .
  - [ ] the big-number family : the consteval/runtime split in maths.hpp hides TWO disagreements ( consteval mjz_sin computes x*sin(x) , mjz_cos computes 1+x*(cos x -1) -- runtime delegates to std ) ; the plain operator/ with zero divisor silently sets exponent 65535 ; the author-flagged corners ( acumilate_halfs " buggy rn " , uint_to_dec_forward " has bug ? " ) . the self-resolving byteswap/bitswap members + the mjz_cos fwd-decl PAID .
  - [ ] the tuple family : the aggregate_tuple knob-ON public faces are hard errors on current compilers ( the wrong-arity structured bindings in the requires-lambda , aggregate_tuple.hpp:1358 ) ; tuple_t<> is uninstantiable ( tuple.hpp:199 ) ; -Wnarrowing and -Wfloat-equal fire FROM INSIDE the lib ( tuple.hpp:150/:72 ) ; packings ' assume_aligned is UB on unaligned holders ; releaser_t has no deduction guide . the traits.hpp standalone-include fix PAID .
  - [ ] the containers family : the id story is two stories ( slot ids from insert die in swap-and-pop while interning ids survive -- the header says nothing ) ; insert is insert-or-FIND not upsert ( duplicates silently drop values ) ; the ring 's origin never rewinds after clear ( writes resume at the old head slot ) ; the ccoro pc/fnp convention is unwritten ; lifetimes.hpp changes move semantics between build modes ( is_trivially_relocatable_v flips with the knobs ) .

- [ ] THE ALL-GRAPH-LIB ROUND 's AUTHOR-CALL ITEMS ( the author 's 4d268e2 ask : " redo the usage for all graph lib + review/fix/doc/fuzz-test the 24h components " -- five new usages ( zeroedge/filterworks/filmset/netlist/dishes ) , the battery now 29 ; the paid fixes live in the round record + the catalog ( today algo.json ) , these are the REMAINDERS ) : :
  - [ ] THE PLACEHOLDER-CLAUSE TRAP 's full cure : the ssa/ssa_destruct clauses spell the placeholder alias ( the honest literal spelling , the macro theater removed -- it expands to nothing ) but the bodies pass their own lazy views -- a concrete-typed callback still passes the clause then dies at instantiation . the materializing fix ( the kernel builds a spellable span , the clause tells the whole truth ) is the author 's call ; the trap is catalogued at every entry + the usages pin the auto&& spelling .
  - [ ] edge_list_push_back 's OVERLOAD PAIR is ambiguous on an integer literal ( the bool force_realloc vs the uintlen_t extra_later -- a hard error , not silent ) : spell `false`/`uintlen_t(n)` explicitly ; the reservation flavor 's rename is the author 's call .
  - [ ] is_undirected_graph 's O ( V + E*max-deg ) reverse probe ( a star pays O(V*E) ) : the make_inv + lockstep-merge spell is the recorded recommendation ( the author 's 557169d question , the sharpened analysis in the ALGO entry ) -- his call .
  - [ ] the toposort sequenced twins ( the int/uint wrappers , byte-identical modulo the result element type ) : hoisting one template kernel is the author 's call .
  - [ ] the two toposort events kernels ' macro mismatch ( MJZ_CX_AL_FN vs MJZ_CX_FN , the forced-inline choice ) : probably deliberate ; the author 's call .
  - [ ] base.hpp 's to_index_vec : a dead forwarder ( zero callers , no catalog entry ) ; wire + document it or drop it -- the author 's call .
  - [ ] deps_query 's dependency_node_data_t alignas ( bit_floor ( sizeof ) ) pads a 64-bit-underlying enum to 128B/node ( 37.5% ) : a static_assert pinning the <=32-bit expectation is the cheap ask ; the author 's call .
  - [ ] the flag-test idiom mix in deps_query ( `+` vs `!!` for the same boolean ) : cosmetic ; the author 's spelling , his call .
  - [ ] color_timeline 's packed face ceiling is assert-only ( UB past 2^31 in release ) : a face-level documented bound ; the author 's call .
- [ ] THE OTHER-COMPONENTS ROUND 's LEDGER ( the author 's 9973b94 ask : " now do the tests but with other components diversely " -- eight MORE contextless users over the UNTOUCHED graph/*.hpp components : the dependency-query family ( stated / rdeps / udeps + the deps/bdeps bases ) , ssa + idf , ssa_destruct , regalloc , loop + cd , dot + bijective -- 394/394 facts PASS , the aggregate in reports/summary.md ) :
  - [ ] the query family 's contracts-in-folklore ( each pinned in a usage now , the header-side notes are the author 's call ) : is_unresolved means not-finished not broken ; rdeps is_failed ≡ is_unresolved ; error() silently bumps the degree ; run_all_callback answers the REMAINING limit ; the {current,trigger} state lattice undocumented at the faces ; dependency( me , !direction ) footgun ; zero cycle detection .
  - [ ] ssa_destruct 's debug invariant is compiled out in plain client builds ( MJZ_IN_DEBUG_MODE needs -D_DEBUG ) ; the emit_move none_v pseudo-arcs : pinned in usage_lowering , header-side notes are the author 's call .
  - [ ] loop.hpp needs the preds-forest + its intervals from three headers away + the index-space coupling pinned by hand ( the hotloops user ) : a banner/quickstart note is the cheap ask ; the author 's call .
- [ ] the author 's 9973b94 RULINGS to carry forever : opt/*.hpp is NOT his responsibility yet ( his attention is mostly graph/*.hpp ; promotion opt->graph = it passed his bar ) ; i may NOT create NEW graph/*.hpp files on my own -- only CHANGE existing ones , he reviews .
- [ ] the author 's 7f85367 RULING ( the unsafe-uni question , retired for good ) : basic_unsafe_uni_dependency_graph_base_t is unsafe BY DESIGN ( " funnily enogh unsafe to use if thins are not well tested " ) -- when a node dies it is DELETED from the edge list , so an " unrecoverable node " would be a use-after-free : the unrecovrable/death distinction has no meaning on this base and no such face will be added -- do not re-raise it .
- [ ] the post-commit fetch loop on both repos -- the author lands task commits MID-SESSION ( the 8a63759 / 66209ff pattern : git as the messenger , the fetch is the RX ) .
- [ ] THE DIVERSE ROUND 's LEDGER ( the eight non-toposort users -- dijkstra / dsu / coloring / matching / mst / flow / euler / biconnect , 159/159 facts PASS , the aggregate in reports/summary.md ) :
  - [ ] the timeline interval type is `{start, length}` not `{start, end}` ( silent wrong answers if guessed -- the exams user ) : a signature-side note is the 53b628a question ; the author 's call .
  - [ ] the DSU lacks a component-count / set-size face ( the islands user hand-counted self-roots ) : an author-call feature ask .
  - [ ] the dijkstra weight layout is per-flat-arc with no (from,to,w) builder ( a silent-wrong-answer trap if rows and weights desync -- the roadnet user ) : an author-call builder ask .
  - [ ] `calculate_A_start_path` : the A* name ( grep "A*" finds nothing -- the roadnet user ) : the author 's coinage , his call .
- [ ] THE EIGHT-USER ROUND 's LEDGER ( after the 26df7df / e35025c / b39eb3c triage -- the real bites kept , the pedantry retired , the simple ones PAID ) :
  - [ ] csr.hpp the `.range ( )` lifetime trap : documented ( QUICKSTART + the catalog entry ) ; the views-capture-this hazard on TEMPORARIES is stated -- a structural fix ( owning views ) stays the author 's call .
  - [ ] search.hpp MULTI-SEED BFS LEVELS : documented ( the catalog entry + the quickstart warning state the first-seed-drain semantics ) ; a true distance-to-the-set face is the author 's call .
  - [ ] csr.hpp `make_forest_given_parents` -1-root OOB : documented ( the catalog + quickstart name the `_includes` face as the guarded one ) ; the guard in the plain face is the author 's call .
  - [ ] the return-layout contracts header-side ( the 53b628a ruling may already answer this NO -- the catalog is the doc ) : the author 's call .
- [ ] the author-call doc notes the eight users still leave open ( each now covered by QUICKSTART.md + the catalog on my side ; the header-side banners are the 53b628a question ) : the exact-rows contract at make_basic_forest 's face ( the filtered builders are the builder-side answer ) , the -1 TAIL note at the topo faces , the deps_query banner pointer to the plain CSR kernels .

## the per-file ledger ( the open todos , one line each , as the checklist -- the full prose lives in the round records + the algo.json entries ; the IMPORTANT rule : ONLY NOT-DONE ITEMS STAY -- paid / fixed / retired items leave the list , a partially-paid item keeps only its still-open remainder )

- [ ] make_lca_query ( opt/lca.hpp line 286 ) : the walk 's per-node slot / depth scratch could ride the arena ( the calculate_dominators_from_entry ret-as-arena precedent ) .

### search.hpp + ssa.hpp -- origin: main ( the 883c987 faces )
- [ ] calculate_dominance_intervals_given_dominators_and_forest ( line 333 ) : the depth is walk-local bookkeeping ( ++ / -- ) -- a persistent row needs the depth variant ; consider hoisting the two callbacks ' ( node , depth ...
- [ ] calculate_dominance_intervals_and_depth_given_dominators_and_forest ( line 419 ) : the zero row doubles as the unreachable marker ( 0 = never entered ) -- say so at the signature ; the exit callback seat is empty ( a dummy rides ...
- [ ] for_each_phi_block_of_var / calculate_blocks_of_phis : the in-row order is DISCOVERY ( the callbacked idf 's stream ) while the plural engine 's spans stay SORTED -- the two faces disagree on in-row ...

### opt/semicolor.hpp -- origin: fix ( the semicolor round , the seeded-ramp round over it )
- [ ] run_jacobi_eigen_ ( line 440 ) : the full Q accumulation is the classic O(n^3)-per-sweep cost ( the eigenvalue-only callers would not need it -- the factoring DOES ) ; an early ...
- [ ] find_vector_coloring ( line 517 ) : the PSD reconstruction walks the full n^3 even when the iterate barely moved ( an incremental update or a sweep-skip would pay ) ; the ...
- [ ] repair_monochromatic_edges ( line 632 ) : the scratch allocates inside the kernel ( a client zero_init storage face would match the main-branch canon -- no such caller today ) .
- [ ] kms_engine_t::color_set_ ( line 780 ) : the vectors ride the engine ( a client wanting them pays the report copy ) ; the per-level scratch ( inS / deg / hit / the bipartite marks ) ...
- [ ] greedy_saturation_color_ ( line 219 ) : ( the seeded-ramp round ) : the pick scan is O ( n ) per pick ( a ( sat , deg , id ) heap with lazy deletion answers O ( n log n + E ) -- the ...
- [ ] descend_exponential_potential ( line 994 ) : a fixed eta is a heuristic schedule ( the antipodal optimum 's 1e-6 tolerance took 505 rounds -- a decaying eta or a Barzilai-Borwein step would ...
- [ ] round_vectors_ ( line 1136 ) : the centers arena allocates per call ( hoistable when a caller rounds repeatedly -- no such caller today ) .
- [ ] color_graph_sdp_events / color_graph_sdp : lines 1190 / 1253: the seed is the only exposed knob ( the paper 's constants stay internal -- a caller wanting t = -1/3 for a 4-coloring round ...
- [ ] color_graph_sdp_exponential_events / color_graph_sdp_exponential : lines 1275 / 1339: the greedy-count palette default LANDED on the seeded path ( the seeded-ramp round -- the degree bound stays the sphere path 's ...

### scc.hpp -- origin: fix ( the contract-migration round over the author 's 2c586a8 )
- [ ] calculate_strongly_connected_components_with_index ( line 209 ) : the pair materializes the map even when only the forest is wanted ( the plain face stays lighter ) ; a zero_init client-storage face for the map ...
- [ ] calculate_strongly_connected_components_analysis ( line 249 ) : the transform / filter view is consumed TWICE ( the count walk then the fill walk ) -- a materialized ( from-scc , to-scc ) pair arena would make ...
- [ ] calculate_strongly_connected_components_canon_analysis ( line 288 ) : the per-row `std::ranges::sort` pays O ( m log m ) -- a bucket / counting pass over the component ids ( they are a dense [ 0 , scc-count ) key , ...

### opt/biconnect.hpp -- origin: fix
- [ ] detail::biconnect_dfs_ ( line 76 ) : extract the close-bcc pop loop into one lambda ( the verbatim-duplicate while pair ) ; record each walked arc 's twin so the events-face mirror is O ( 1 ) . ( the dead child_count field is PAID , gone . )
- [ ] calculate_biconnectivity_events ( line 184 ) : build a one-pass twin_of_arc table (the flow.hpp 2i/2i^1 pairing is the library's own answer) or push both arcs during the DFS; fold seen/touch ...

### opt/cut.hpp -- origin: fix
- [ ] calculate_global_min_cut_undirected_events ( line 94 ) : heap/bucket maximum-adjacency order for sparse graphs -- the perf hypothesis stays the author 's call . ( the -1 sentinel is PAID : the directed sibling 's have_best flag . )
- [ ] calculate_global_min_cut_directed_events ( line 205 ) : Ho-Orlin style sweep, or at minimum reuse one residual_graph_t across the t loop; document the flow-count in the banner.
- [ ] calculate_max_cut_bruteforce ( line 263 ) : gray-code enumeration with O(deg) delta per step if this ever becomes perf-relevant; state the n<=31 domain in the banner, not only the assert.
- [ ] calculate_max_cut_greedy_events ( line 313 ) : a dedup_worklist_t of flippable candidates (a flip only re-evaluates its row's endpoints) would bound the flip loop's stable passes; pack (target, ...
- [ ] calculate_gomory_hu_tree_events ( line 427 ) : drop the sym_* triples and count-then-fill straight from graph.index_range() as calculate_maximum_weight_closure_events does; optionally cache ...
- [ ] gomory_hu_query ( line 513 ) : store depth in the tree struct (or precompute an LCA sparse table for O(1) queries); unify the b-side fold with lift.
- [ ] calculate_maximum_weight_closure_events ( line 577 ) : pack (target, cap) rows into one arena (two-vectors-where-one-would-do is the reversed canon smell); node_w could be dropped by re-calling the ...

### opt/euler.hpp -- origin: fix
- [ ] calculate_eulerian_circuit_directed_events ( line 213 ) : fold indeg/outdeg into one out-minus-in array; consider exposing the pre-checks as a standalone predicate face.
- [ ] calculate_eulerian_path_directed_events ( line 254 ) : factor the degree pass shared with the circuit face.

### opt/flow.hpp -- origin: fix
- [ ] detail::residual_graph_t::reachable_side ( line 148 ) : ride dedup_worklist_t (side flags + ring in one arena).
- [ ] detail::dinic_run_ ( line 171 ) : generalize search.hpp's calculate_breadth_first_levels_no_parent over row ranges and ride it; stop the level BFS at the sink's level.
- [ ] calculate_st_min_cut_events ( line 316 ) : iterate only source-side rows; mark crossing arcs during reachable_side to skip the extra pass; guard junk v.
- [ ] calculate_min_cost_flow_events ( line 365 ) : extract the potentials-Dijkstra to ride/extend dijkstra.hpp (it needs the reduced-cost arc view -- generalize over row ranges); extract the BF ...

### opt/matching.hpp -- origin: fix
- [ ] detail::bipartite_augmenting_walk_ ( line 91 ) : offer an optional frame mark (or document loudly) that policies must consume; the trail pop condition deserves a comment tying it to the root frame.
- [ ] calculate_maximum_bipartite_matching_events ( line 141 ) : consume on retreat (retire exhausted lefts' dist) or mark rights visited per phase -- restores the textbook O(E) per phase; stop the BFS at the ...
- [ ] calculate_maximum_bipartite_matching_kuhn_events ( line 218 ) : drop the +1 slot; note in the banner that this engine, not HK, is the safe default until HK gets consumption marks.
- [ ] calculate_bipartite_minimum_vertex_cover ( line 268 ) : acceptable as-is; if a shared alternating-reach kernel appears (HK's BFS layers are half of it), ride it.
- [ ] detail::blossom_solve_ ( line 331 ) : grow dsu.hpp a unite-into-base primitive and ride it; split the lambdas into a small blossom_t state struct (find/lca/melt/augment as methods) for ...
- [ ] calculate_minimum_path_cover_dag ( line 508 ) : switch to the kuhn face (or fix HK first) -- for this caller the O(VE) bound is honest and safe; optionally certify the DAG with sequence.hpp topo ...

### opt/mst.hpp -- origin: fix
- [ ] calculate_minimum_spanning_forest_kruskal_events ( line 71 ) : ( the weighted face ) : extract make_from_of_edge shared with boruvka; junk edges still enter the sort (harmless, but worth a comment).
- [ ] calculate_minimum_spanning_forest_prim_events ( line 118 ) : ( the weighted face , this session ): make the seed tiebreak explicit for symmetry (or comment the rows-are-ascending argument where it is relied on).
- [ ] calculate_minimum_spanning_forest_boruvka_events ( line 188 ) : ( the weighted face , this session ): cache the weights once (one table, or sort (w,id) pairs up front like kruskal); share make_from_of_edge with ...

### opt/distances.hpp -- origin: fix
- [ ] calculate_shortest_path_maybe_negative_events ( line 80 ) : ride `dedup_worklist_t` (opt/use_lists.hpp) for the poison flood instead of the hand-rolled stack; optionally skip the verdict round when the last ...
- [ ] calculate_all_pairs_shortest_paths_events ( line 170 ) : none urgent; consider an `on_row(source)` event or a per-row face so the source index is explicit; n*n as size_t.
- [ ] calculate_dag_shortest_paths_events ( line 225 ) : document the clean-rows contract at the signature ( or make the chain junk-tolerant end-to-end -- a deliberate change, the scc kernel is ...
- [ ] calculate_eccentricities_unweighted_events ( line 284 ) : reuse or extract a BFS-levels kernel with client-hoisted buffers (search.hpp already owns the algorithm); replace the `all` scan with a reached ...
- [ ] calculate_dag_shortest_paths ( line 370 ) : fix the kernel it delegates to.

### opt/constraints.hpp -- origin: fix
- [ ] constraint_inf<version_v, dist_t> ( line 44 ) : document the weight-range precondition (|w| << inf) on the solver, or derive inf from the actual weight range.
- [ ] calculate_difference_constraint_bounds_checked ( line 230 ) : none; optionally name it `..._with_witness` for symmetry with the events/plain naming discipline.

### opt/dependence.hpp -- origin: fix
- [ ] gcd_dependence_impossible ( line 44 ) : promote the size-equality assert to the requires clause; take the coefficient ranges as `auto&&` with a sized-range contract; document/verify the ...
- [ ] calculate_dependence_distribution ( line 77 ) : none required; optionally accept a plain range-of-ranges or predicate face for symmetry with the other kernels.

### idf.hpp -- origin: main
- [ ] calculate_iterated_dominance_frontiers_given_dominance_frontiers_callbacked ( line 225 ) : state the found_idf contract in a requires-clause ( the family 's other callback kernels carry one -- the plain kernel 's banner does not name the ...
- [ ] calculate_iterated_dominance_frontiers_given_dominance_frontiers_callbacked_scc_condensed ( line 273 ) : the found_idf contract is not stated in a requires-clause ( the same gap the callbacked kernel above carries ) ; the returned count is COMPONENT ...

### ssa.hpp -- origin: main ( the condensed drivers re-seated here )
- [ ] calculate_blocks_of_phis_scc_condensed ( line 127 ) : the `total_pair_count` accumulator counts component emissions then dies unused ( the plain family 's own vestige -- drop it or count the expanded ...

### opt/layoutb.hpp -- origin: fix
- [ ] calculate_block_frequencies ( line 45 ) : state the (pseudo-polynomial worst case / near-linear typical) complexity in the banner; if cap is small, consider iterating in rounds with an ...

### opt/lcm.hpp -- origin: fix
- [ ] run_monotone_block_dataflow ( line 51 ) : none needed; optionally expose a `seed_subset` parameter so callers with known-hot roots can skip full seeding (lcm's four systems all seed ...
- [ ] calculate_lazy_code_motion ( line 126 ) : extract the meet into two forms (row copy meet + per-neighbor binary meet) and reuse both here; zero the tail word once at packing time in every ...

### opt/lcssa.hpp -- origin: fix
- [ ] calculate_loop_exit_phi_blocks ( line 49 ) : fold the outside-filter into the merge (merge_while_filtered) to drop one vector; reserve exits; one banner sentence stating the junk-query ...

### opt/pressure.hpp -- origin: fix
- [ ] calculate_live_range_splits ( line 106 ) : extract a `detail::` binary heap kernel (push/pop/comparator) reusable by future priority sweeps; consider one arena for the per-range scalar ...

### opt/shrinkwrap.hpp -- origin: fix
- [ ] calculate_shrink_wrapping ( line 60 ) : extract the shared packed-row matrix helper (rows + row_of + set_bit/has_bit) into a detail header for lcm/shrinkwrap/any future bit-row dataflow; ...

### opt/bits.hpp -- origin: fix
- [ ] run_known_bits_analysis ( line 64 ) : constrain `events_of_block` (sized range of events per block) in the requires clause; state the O(n_bits * U) derived bound in the banner; the ...
- [ ] run_demanded_bits_analysis ( line 191 ) : same extraction as the forward engine (shared driver); factor the valid-source guard into one helper used by both the key lambda and run_event; ...

### opt/rmas.hpp -- origin: fix
- [ ] calculate_minimum_feedback_arc_set_events ( line 106 ) : materialize weights into ONE flat nedges arena once (wof cost is paid O(2^V*E) times today); bit-pack `choice` (5 bits/entry) or fold it into f's ...
- [ ] detail::make_guarded_preds_ ( line 343 ) : if more kernels need it, promote beside csr.hpp's `make_inv`/`make_inverse_to_normal_bij` as a shared guarded face (the comment at l.336-339 already explains ...
- [ ] calculate_minimum_feedback_arc_set_reducible_given_dominators_events ( line 367 ) : (1) extract build_network/net_paths into detail kernels (or a loop-network layer) with a hoisted reusable member_id scratch filled only for region ...
- [ ] calculate_minimum_feedback_arc_set_reducible_events ( line 901 ) : pass the already-built preds through (or an optional preds param) to kill the double transpose; consider matching the other range faces' ...
- [ ] calculate_cycle_nodes ( line 921 ) : none beyond maybe folding into scc.hpp's family.
- [ ] calculate_transitive_reduction_dag_events ( line 945 ) : hoist one reusable `arcs` scratch instead of per-node vectors; consider skipping ...
- [ ] calculate_minimum_equivalent_arc_set_events ( line 1031 ) : replace the C^2 seen table with sort-dedup or a reusable hash/dedup ...

### opt/schedule.hpp -- origin: fix
- [ ] calculate_critical_path_list_schedule ( line 52 ) : (1) guard junk deps (or route through a guarded transpose like rmas.hpp's make_guarded_preds_) per the junk-tolerance contract; (2) extract the ...
- [ ] calculate_recurrence_mii ( line 294 ) : pack the three layer tables into one (n+1)*n cell array ({latency, ...

### opt/ssa_debug.hpp -- origin: fix
- [ ] for_each_source_live_range ( line 131 ) : spell the reflow_plan layout as a named concept/assert at the top (first_section + global_event indexing is easy to get wrong); if a client runs ...

### opt/ssa_opt.hpp -- origin: fix
- [ ] out_degree_mask_truncated_ ( line 80 ) : if 64+ out edges ever matter, the branch mask model needs a callback face instead of a word; document that ceiling at the interpret_branch contract.
- [ ] run_constant_propagation ( line 114 ) : delete block_mask (dead allocation); note or reuse that make_event_use_lists already yields block_of_ordinal (the local source_of_ordinal walk is ...
- [ ] eliminate_dead_code ( line 328 ) : none on the driver.
- [ ] eliminate_trivial_phis ( line 498 ) : name the sentinels (e.g. constexpr replacements) or pack the state into the resolve_state cell; a one-line note tying this pass to ...
- [ ] eliminate_dead_blocks ( line 650 ) : one banner sentence stating that self-loop-only dead blocks belong to eliminate_unreachable_blocks (or skip self edges in the pending seed if the ...
- [ ] merge_straight_line_blocks ( line 729 ) : (1) if edge identity is ever needed for debug info, consider emitting the child's inherited row span in on_merge (the spans are available); (2) ...

### opt/base.hpp -- origin: fix
- [ ] for_each_dom_scoped_block<version_v, marks_t> ( line 61 ) : a multi-root seed overload if a forest (not a tree) ever reaches this .

### opt/ai.hpp -- origin: fix
- [ ] edge_state_at ( line 51 ) : take a client out-row (uninit_* discipline) with a thin vector-returning plain face; make the junk row actually bottom or fix the comment.
- [ ] solve_forward ( line 67 ) : ride dedup_worklist_t (opt/use_lists.hpp) to propagate dirty succs only -- sweeps then cost the changed region; state the callback face as a ...

### opt/alias.hpp -- origin: fix
- [ ] resolve_single_ids ( line 56 ) : build the copy graph once (event_use_lists_t or a basic_forest_t over the records) and ride graph/sequence.hpp topological order, or a ...

### opt/apply.hpp -- origin: fix
- [ ] calculate_apply_plan ( line 80 ) : emit rekeys as flat CSR edge indices (splice the edge array in place, no row re-scan); actually default the plan (clear clone_of) or document the ...
- [ ] calculate_row_shifts ( line 147 ) : state both directions with a signed (intlen_t) delta, or rename to calculate_row_shifts_growth so the clamp is in the name; ignore/assert ...
- [ ] calculate_row_shifts<version_v> ( line 173 ) : keep; use as the pattern when the plain twin gets its shrink semantics fixed.

### opt/census.hpp -- origin: fix
- [ ] calculate_census_tables ( line 77 ) : hoist the three sizes before the site loop (or require equal-length rows, checked once); write const_value only when the const mask is set.
- [ ] calculate_defs_in_region_mask ( line 109 ) : nothing beyond the family-wide requires-clause contract.

### opt/cfg.hpp -- origin: fix
- [ ] calculate_splice_plan<version_v> ( line 61 ) : decide "entered only from b" via absorbed_of chains or a small graph/dsu.hpp union-find instead of mutating the copied buffer at all .
- [ ] region_uses_escape ( line 118 ) : version_v; optionally a for_each_-style callback face so callers can compose policies.

### opt/cse.hpp -- origin: fix
- [ ] calculate_dominator_scoped_memo_hits ( line 72 ) : drop ent_t::args -- memo stores (site, key_a, key_b, val) and compares args through key_args_of_site[e.site]: zero allocations per miss; consider ...

### opt/divcert.hpp -- origin: fix
- [ ] check_exactness ( line 61 ) : the D >= 2^63 rejection ( the s >= 128 clamp landed ) .

### opt/dse.hpp -- origin: fix
- [ ] calculate_dead_stores ( line 95 ) : pack (group,key) into one 128-bit (or client-supplied) key for single-compare scans, or keep the window sorted/hashed; ignore unknown kinds ...

### opt/edge.hpp -- origin: fix
- [ ] calculate_edge_state ( line 80 ) : unify on iv_ns::iv_t rows (or one packed SoA) shared with ai_result_t; build out directly from exit_st in one pass (no zero-fill); fix the ...
- [ ] calculate_edge_readable ( line 116 ) : nothing beyond the family-wide requires-clause convention.

### opt/escape.hpp -- origin: fix
- [ ] scan_position_escapes ( line 85 ) : version_v; optionally a for_each_position callback face for composability.

### opt/fix.hpp -- origin: fix
- [ ] run_fixpoint ( line 65 ) : add the requires-clause; absorb the cse duplicate.
- [ ] run_fixpoint_rebuild ( line 89 ) : consider expressing via run_fixpoint + a compose helper (or share the loop body through a detail ns helper); add requires-clauses for both callbacks.

### opt/hoist.hpp -- origin: fix
- [ ] calculate_hoist_plan<version_v> ( line 82 ) : bundle the loop/dom/table views into a query struct; bounds-check (or require) the eligible row; reuse the dom.hpp dominance query instead of the hand-rolled bracket test.
- [ ] run_hoist_rounds<version_v> ( line 191 ) : express as run_fixpoint_rebuild + a step callback that returns "plan non-empty"; bundle the view parameters; state Build_fn as a requires-clause ( { fn() } -> (defs, mask) ).

### opt/interval.hpp -- origin: fix
- [ ] iv_equal ( line 62 ) : none beyond the banner: move the ai_ns::solve_forward doc to ai.hpp (or add a one-line "driver lives in ai.hpp" pointer) so the file's banner ...

### opt/inv.hpp -- origin: fix
- [ ] find_unique_outside_pred ( line 49 ) : cross-reference the last-wins rule with shape.hpp::calculate_header_preds (same discipline, two spellings -- one shared doc line or one shared ...
- [ ] calculate_first_invariant_site<version_v> ( line 63 ) : early-break on first failing arg; consider a `for_each_loop_block` helper ( header-then-row is also shape.hpp 's vocabulary ) so the idiom is spelled once .

### opt/ipa.hpp -- origin: fix
- [ ] calculate_live_params<version_v> ( line 56 ) : none on the driver; the census's own row families below are the file's remaining flat-CSR reface.
- [ ] calculate_call_site_census<version_v> ( line 146 ) : reuse site_rows in place instead of the sites copy ( or make it a view ) .

### opt/layout.hpp -- origin: fix
- [ ] calculate_reverse_postorder ( line 59 ) : either derive RPO from search.hpp's DFS intervals (post numbering is already there) or extract this stack discipline as a shared for_each_dfs ...
- [ ] calculate_trace_layout ( line 98 ) : version_v; consider a callback face (for_each_trace_edge) or zero_init/uninit out-params to match the BFS/DFS kernels' storage convention; ...

### opt/liveness.hpp -- origin: fix
- [ ] calculate_block_liveness<version_v> ( line 67 ) : flatten to one `std::vector<char>`/bit-packed arena of nb x n_vars (or uint64 words), OR/compare word-wise; switch to a reverse-CFG worklist ...
- [ ] calculate_interference_rows<version_v> ( line 119 ) : word-wise live sets shared with the liveness kernel ( extract the backward scan as one for_each_site_backward helper used by both functions -- they are the same walk twice ) .

### opt/linform.hpp -- origin: fix
- [ ] lin_term ( line 72 ) : optional: std::ranges::lower_bound for the find/insert point (one search instead of find-then-insert).
- [ ] lin_expand<version_v> ( line 140 ) : convert to an explicit (id, coeff) work stack like run_dom_scoped_table/value_number; add requires-clauses for const_fn/absorb_fn; consider a step ...

### opt/mem.hpp -- origin: fix
- [ ] run_dom_scoped_table<version_v, MayKill> ( line 73 ) : optionally a per-group cursor/sorted-table face if tables grow.

### opt/region.hpp -- origin: fix
- [ ] calculate_loop_member_flags<version_v> ( line 136 ) : none (trivial); optionally a zero_init out-param overload for callers that batch the masks.
- [ ] calculate_dead_node_remap<version_v> ( line 163 ) : optional views::iota + partial_sum spelling; a companion for_each over survivors could spare clients the remap array when streaming.

### opt/ren.hpp -- RETIRED ( the content is empty : the version-conflating pair removed , the sole rename face is ssa.hpp 's make_copy_rename )

### opt/route.hpp -- origin: fix
- [ ] calculate_supplier_routes<version_v> ( line 70 ) : none on the driver.
- [ ] calculate_route_needs<version_v> ( line 182 ) : per-route closure cache ( or a single settled bitset per (site,val) pair -- the walk then becomes O(total closure edges) ) .

### opt/sccp.hpp -- origin: fix
- [ ] sccp_engine_t::pred_exec_into ( line 132 ) : precompute per phi entry the owning edge ids once at run() start (or an inverted pred-slot CSR), making pred_exec_into O(#entries-for-that-pred); ...
- [ ] sccp_engine_t::lower ( line 150 ) : either enforce it (tag==cn && tag==cn && cval!=val -> OVERDEF) or document the "client must meet CONSTs itself" rule at lower(); a debug assert ...
- [ ] sccp_engine_t::eval_phi ( line 163 ) : early-exit the entry loop when r == sccp_od_v (meet is absorbing); same pred-entry caching as pred_exec_into.
- [ ] sccp_engine_t::run ( line 185 ) : binary-search the owning block (std::ranges::upper_bound over edge_base) or build a flat edge->block array alongside eexec; add the ...

### opt/shape.hpp -- origin: fix
- [ ] calculate_header_preds ( line 56 ) : share the sweep with inv.hpp::find_unique_outside_pred (one kernel, two thin faces or one struct return).
- [ ] calculate_loop_shape ( line 76 ) : accept the raw succ row + slot pair and do its own validity filtering (or document the pre-filtering contract at the signature).

### opt/split.hpp -- origin: fix
- [ ] calculate_split_plan<version_v> ( line 75 ) : reconcile banner and code (materialize-and-say-so, or provide clone_of(v) as an O(1) arithmetic accessor over a positions prefix); take seeds as a ...
- [ ] classify_split_edge ( line 126 ) : take (from, slot) and consult the succ row for the target (or pass the flat edge id) so two same-target slots are distinguishable; either return ...
- [ ] check_split_uses<version_v> ( line 159 ) : add the requires-clause for hphi_face_fn; dedup bail_ids (a seen-bitmap over nv, or sorted insert); consider also emitting the through-only remap ...

### opt/structure.hpp -- origin: fix ( this session )
- [ ] make_branch_face ( line 192 ) : none material (a full-distinct-count variant if a consumer ever needs arity > 2 routing).
- [ ] calculate_loop_form<version_v> ( line 238 ) : accept an optional in_loop mask beside the row (the census and the arm tests then read O(1)); take the header as an explicit param (or assert ...
- [ ] calculate_if_form<version_v> ( line 378 ) : reuse region_ns::calculate_skip_region for the arm floods (or extract the shared cut-flood once and let both files ride it); hoist the work stack ...
- [ ] calculate_sese_structure<version_v> ( line 587 ) : the outermost region 's member run still walks its whole subtree ( the dom-preorder run 's own limit -- a nested-region inheritance scheme would ...
- [ ] calculate_structure_plan<version_v> ( line 1083 ) : drop the duplicated table members (keep the sese member, thin accessors for the old names) or move the form tables INTO sese_structure_t; the ...

### opt/vn.hpp -- origin: fix
- [ ] value_number<version_v> ( line 97 ) : consider a hash or sorted-insert key for the table (or keep linear but document the small-table assumption); precompute per-block phi taint sets ...
- [ ] mixed_sort_key ( line 315 ) : make vn_op_t::sort_key call this (or vice versa) so the (1<<63)^val tag exists once.

### opt/alllib.hpp -- origin: fix
- [ ] the __has_include gates : the file is self-configuring but silently partial -- a sibling include that fails to exist drops a kernel family with no diagnostic; consider one canonical include path (the file sits next to them) with plain includes, or an MJZ_STATIC_ASSERT-style presence check for the core set (base/mark/vn/sccp at minimum).

## the improvement ledger ( cross-file , ranked )

### tier A -- correctness / contract consistency
- [ ] 1. the deps family 's divergent error policy : `rdeps::defuse_resolution` asserts-and-continues where `udeps` returns false -- release builds answer two different behaviors for the same contract break . OPEN ( main-born substrate ; needs the author 's ruling , both are his ) .

### tier B -- canonicity ( fix-born style alignment )
- [ ] 1. the duplicate sub-algorithms ' remaining face : `euler.hpp` + `biconnect.hpp` 's O(E x delta) twin rescans -- `flow.hpp` 's 2i / 2i^1 arc pairing is the lib 's own answer ( the pairing IS static under row-order consumption -- the twin table or the paired renumbering needs its own equivalence argument + the s52/s53 pins ) .
- [ ] 2. `rmas.hpp` -- `loads_raw` jagged `vector<vector<pair>>` + the per-call `member_id_of` n-word allocations + the O(depth) `dominates()` walks against its own dom-interval table ; three rebuilt split networks . OPEN .

- [ ] THE AUTHOR 's 557169d QUESTION ( " is the O(V+E+V*max(edge)^2 ok for undirected check , its just a chexk? " ) -- the answer , for the record :
  - the bound itself is the naive scan ( for each arc (u,v) , scan row(v) for the mirror -- E * maxdeg <= V * maxdeg^2 ) . as a DEBUG-MODE assert or an occasional validation on fuzz-scale graphs : fine , nothing to fix .
  - as a face users call per-operation : NO -- on a hub graph ( one node holding ~E arcs ) it degenerates to O(E^2) , asymptotically MORE than every consumer kernel ( the kernels are O(V+E) or O(V+E log V) ) ; the check would cost more than the work it guards .
  - the O(V+E) shape rides the lib 's own machinery : make_inv ( O(V+E) , csr.hpp:389 ) + the lockstep merge of row(u) vs inv.row(u) per node -- LINEAR on canon-sorted rows ( and canonicalize is the lib 's own producer of that shape ) ; on raw rows it is the same cost class as canonicalize itself ( the per-row sort ) .
  - the zero-allocation middle shape : binary-search per arc on sorted rows , O(E log maxdeg) -- fine for a non-canon-input check that must not allocate .
  - the semantic seat the naive bound hides : symmetry with PARALLEL ARCS must match MULTIPLICITY ( two u->v need two v->u ) and the new canon flag 's can_have_equal_edges semantics interact with that -- the merge shape answers multiplicity for free ( the lockstep walk counts both sides ) , the scan shape does not .
  - verdict : the check is worth writing as the make_inv + lockstep merge ( linear on canon input , the house discipline ) ; the V*maxdeg^2 scan is ok ONLY as the debug assert . the author 's call .
