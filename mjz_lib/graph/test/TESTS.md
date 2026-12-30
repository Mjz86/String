## THE tui_buddy_comp ROUND -- COMPLETE ( the buddy-pairs state , the focus-claims round )

the full round : 4 groups x 2 buddies x 4 focus kernels = 16 games ,
every group green in its one-TU suite + the judge 's ONE-TU ODR gate +
the fleet target test_graph_users_tui_buddy_comp_all ( the battery
tui_buddy_a..d rows + 20 run_mains rows + the heavy chain ) : 178
facts / 0 failed , 83,951 self-fuzz checks / 0 fails ( after the
judge 's bannerloom catch : the proper-law check read greedy 's
uintlen_t(-1) UNDYED sentinel as a dye -- 342/3200 at the fleet build
, the dyed-only law re-proved 0/1200 ) , 16/16 playable ( the frame
contract + determinism + the key-spread probe : bound = 31 on EVERY
game , 192 distinct streams ) , exit 0 , the round 's only two
warnings ( group_c 's -Wparentheses pair ) fixed . THE CHAT.md DUALITY
( the author 's 1267046 + 4b0374f asks ) : the GLOBAL chat.md as the
focus-claims board ( the groups pick their OWN focuses ,
first-claim-wins -- one real collision , group_b amended around it )
+ the per-group chats as the buddy conversations ( the six-message
minimum , the cross-review seat ) + the shared context.md workspaces
with THE BUG-FIND LEDGERS -- all of it ( the chats , the contexts ,
BRIEF.md , the 33 algo/ digests ) RIDES THE DELIVERY ( the author 's
explicit ask ) . THE FOCUS SPREAD : 16 games / 16 DISTINCT kernel
families ( the idea round 's clustering criticism extinct ) . THE
SUBSTRATE : cmd.py 's sub wrapper now rides the algo QUERY seats (
--algo-read / --algo-get / --algo-list / --algo-fields , the writes
refused in sub mode -- the author 's ask , verified on a live seat ) .
THE FINDS : the whirlpool divergence ( loop.hpp vs the naive
dragon-book walk on unreachable preds + unreachable self-looped
headers , belief = the kernel both rows ) , the run_scripted quit
contract ( a + b independently ) , the cd.hpp -1 ipdom convention
edge , the dot.hpp 12/64 whitespace runs ( measured + shown live ) ,
the bannerloom undyed sentinel ( the judge 's own catch ) -- zero
wrong-answer kernel repros across the 83,951 checks . the full
verdict ( the scoreboard , the podium , the buddy dimension ) rides
tui_buddy_comp/JUDGMENT.md .

## THE tui_idea_comp ROUND -- COMPLETE ( the eight-lane state , the own-ideas round )

the full round : 8 lanes x 4 self-invented consoles = 32 games , every
lane green in the one-TU judge + the fleet target ( 40 rows wired ) :
383 facts / 0 failed , 30,680 self-fuzz checks / 0 fails , 32/32
playable ( the frame contract + determinism + the key-spread probe ,
992 bound-key hits , 426 distinct streams ) , exit 0 . the judgment (
the live-comp rubric + the honest novelty verdict + the lib-UX digest )
rides tui_idea_comp/JUDGMENT.md ; the eight post-mortems ride the lanes
( agent_*_lib_ux.md ) ; the battery wrapper carries the games into
run_all_graph_tests ( the d30e071 ask ) .
## the part-one record ( the six-agent state , superseded by the above )

the author 's live ask : the agents pick their OWN ideas , 4 projects
each , 8 agents , TUI interactive programs on the graph lib , the
live-comp judgment . SIX LANES SHIPPED ( a-f , 24 consoles ) : every
console re-runs a real lib kernel over live data every step ( the
greedy coloring pair-order faces , the toposort waves + components +
events trio , the BFS levels pair , the A* courier , the dominators
pair , the sequenced-components cistern ) , each lane 's aggregate
carries the playable --game/--live/--interact/--script door , the
per-file facts suites pin 10-16 hand-derived kernel answers + the
frame audits + the determinism + the fresh-app quit facts , the
self-fuzz arms ( 600-2100 checks each ) run independent models
against the kernels . THE ORCHESTRATOR GATES : the one-TU ODR probes
( two name collisions healed -- gatehold b/c + cascade a/d ) , the
compile classes ( the tui_app_t& rvalue binds , the vexing parses ,
the pair_t return , the C-array decay ) , the kernel-pin fix loop
( the BFS level seeding , the wave counts , the quit-step counts ,
a real uint64 shift-overflow bug in firebreak 's walls ) -- the
fleet target test_graph_users_tui_idea_comp_all ( 30 rows wired )
: 24/24 consoles green , 0 fact fails , 0 fuzz fails , exit 0 .

## THE 53RD ROUND -- THE a0ca7fe REWORK ( the use_lists retirement + the identity faces )

the author 's rework landed + re-pinned ( the s133 seat EXTENDED + the
s128w seat RE-CUT + the s42 seat RETIRED , the stream shifts by the
rework 's own shape -- the retired kernel 's checks r gone , the new
faces ' checks r in ) :

- make_block_to_events_to_block_mapping : the rows over blocks whose
  edges r the BLOCK IDS ( not the identity ordinals -- the useless
  i-to-i mapping , his words ) -- pinned in s133e ( the new-components
  seat ) vs the brute mirror : the no-sentinel begins , the block-id
  edges , make_source_of_edges == the same table , + THE O ( 1 ) QUERY
  PATH ( get_edge_to ( ordinal ) IS the owning block , the in-block
  index the remainder -- the round trip over every event ) ;
- make_events_of_identity : the per-identity ordinal rows ( the
  identity-to-expression table , the code-dedup essential ) -- pinned
  in s133e vs the brute bucket walk ( a duplicated identity lists BOTH
  ordinals , the -1 junk skips , the identity key queried once per
  event in stream order ) + in s128w vs the brute mirrors ( the
  engines ' own board shape , the junk faces -1 + past-the-end ) ;
- the s128w RE-CUT : the old make_event_use_lists block replaced by
  the new pair ( the mapping + the identity inverse ) , the same
  degenerate ( the no-event board ) ;
- the s42 seat RETIRED ( the use_lists kernel is gone -- the file
  emptied per the empty-not-remove rule , its graph_fuzz call + its
  run_mains row dropped ) ;
- the seat probes : s133 40 iters / 440 checks / 0 fails , s128 30
  iters / 4324 checks / 0 fails .

## THE 52ND ROUND -- THE NEW COMPONENTS ( the db354de ask )

the ssa_events family + make_phi_user_of_source , each with its own
differential ( the seat : graph_fuzz/ssa/s133_ssa_events_phi_info.hpp ,
appended , the stream stays put -- the monolith 40-iter window 699,019 /
0 ) :

- calculate_pred_blocks_of_var + the read / read_and / read_or /
  read_xor variants : the per-var BLOCKS whose events match the rw
  predicate , against the brute bucket walk ( the inverse edges r the
  block ids , a var touched by two matching events in one block lists
  the block twice ) ;
- for_each_event_of_block : the walker 's four counters + every arg the
  callbacks see , against the mirror walk ( the kept-block new-index
  discipline ) ;
- make_new_source_of_event_counts / _out / _pass : the filtered rebuild
  -- the forest over the KEPT blocks whose rows r the valid sources of
  the kept events ( a -1 source event is not kept ) + the counters ,
  against the brute ;
- make_phi_user_of_source ( ssa_phi_info.hpp ) : the phi user forest
  per source , against the brute -- THE POSITION CONVENTION : a phi IS
  its flat CSR edge id ( the canon 's identity law ) , the content
  reachable through the callback 's edge_id_t .to ;
- the degenerate shapes : the no-event board + the all-junk rebuild .

the per-file door : ctest -R test_graph_fuzz_ssa_s133 ( 40 iters / 400
checks / 0 fails + 100 iters / 0 at seed 2 ) .

## THE 51ST ROUND -- THE USE_LISTS CANONICALIZATION + THE COARSE-BATCH BUILD

the use_lists kernel is now THE CANONICAL CSR ( basic_forest_t from
csr.hpp -- the parallel-vector CSR of index structures retired ) :

- event_use_lists_t = TWO FORESTS : events_of_block ( the old
  event_begin IS its nodes_index -- the no-sentinel form , the old
  block_of_ordinal IS its make_source_of_edges , the edges ARE the
  identity ordinals ) + re_runs_of_source ( the old re_run_row /
  re_run_of IS its nodes_index / edges ) . the old block_of_phi is
  GONE -- it IS the caller 's own phis_of_block . make_source_of_edges
  ( the struct never duplicates the caller 's data ) .
- make_phi_user_lists returns the FOREST of phi ids per source ( the
  old row / users pair IS its nodes_index / edges ) .
- THE ENGINES translated ( the real callers -- the first sweep 's
  tail -25 cap hid them , the full build caught it ) : opt/bits.hpp
  BOTH engines ( known-bits + demanded-bits : the precomputed
  source-of arrays + the forest row walks + the phi-users forest ) ,
  opt/ssa_opt.hpp BOTH engines ( the const-prop engine + the live-mark
  sweep -- whose OWN hand-rolled event_begin + block_of_phi tables
  died too : the local events forest + the O ( 1 ) source-of block
  lookup replaced the upper_bound walk ) .
- the seats re-pinned : s42 + s128 ( s128w / s128x ) + the ux
  usage_opt_memory boards -- the brute mirrors re-cut to the forest
  form .

the build : 452 rows -> 23 targets ( the seats in 3 chunks of ~52 ,
the users root , each competition fleet , the suites in 4s , the
knob-locked test_users batch , the special doors 1:1 ) + THE STABLE
PCH ( pch_std = import_std_ + all_macors -- the two most stable
headers ; the lib deliberately NOT precompiled : the whole-lib pch
was the memory hog + the invalidation cascade ) + THE HEAVY CHAIN (
the big TUs serialize behind each other -- -j2 never pairs two
heavies ) . measured on the 7GB no-swap box : the full clean build
565s at -j2 ; the 156-seat single-TU variant peaked 6.8GB -- the seat
split brought each seat TU under ~2GB ( the half-memory objective ) .
the battery : 16/20 green ( the four reds = the documented pre-session
rot : the excluded pipeline row , slotcar / all_users , the opt_comp
agent_b trio , wordmine / hoprace ) .

## THE 50TH ROUND -- THE 4d258cc ASK ( fuzz + document the changes since 8454352 )

the author 's three changed faces , each with its own differential
( the seat : graph_fuzz/csr/s132_forest_edge_sources.hpp , appended ,
the stream stays put -- the monolith 40-iter window 703,325 / 0 ) :

- basic_forest_t::make_from_of_edges -- the reverse-walk from-array
  vs the FORWARD oracle ( each node 's row range stamped in node
  order ) + the -1 init discipline ( a well-formed forest owns every
  edge exactly once , no -1 survivor ) ;
- basic_forest_t::make_source_of_edges -- the alias identity , bit
  for bit , on every board ;
- the dedup_worklist_t INHERITANCE rework ( the wrapper 's .kernel
  member GONE , the public face inherited from
  basic_dedup_worklist_t ) + the new pop () alias : the class driven
  through its inherited face on the FIFO mirror , the pops alternating
  pop () / pop_next () -- both spellings one law ;
- the degenerate shapes on the same lambdas : the empty forest , the
  lone node , the no-edge board , the trailing-empty-rows board .
the per-file door : ctest -R test_graph_fuzz_csr_s132 ( 30 iters /
5,688 checks / 0 fails at seed 171717 ) . the algo.json side : three
new entries ( make_from_of_edges , make_source_of_edges , pop ) + the
seven dedup_worklist_t entries re-cut for the inheritance form , the
check 0 issues over 806 entries .

## THE 49TH ROUND -- THE NORMALIZED-MAIN DOORS ( the 1b49d0d ask )

every runnable file under mjz_lib/graph/ now carries its own binary
door ( the naming law : int run_<rel-path-with-/-as->_(argc,argv) ) .
the kernel-coverage map below is UNCHANGED ( the seats call the same
kernels ; the round only added the per-file doors ) . the new doors :

- the seat binaries : ctest -R test_graph_fuzz_ ( 156 targets , each
  its own 200-iter campaign , --iters/--seed/--seconds/--quiet the
  monolith 's own command line through fuzz_seat_main.hpp ) .
- the suites : ctest -R test_ ( the old 17-suite battery + the
  drivers -- minijz , optz , the pipeline , tui_frames , the
  playground , the perf seat -- each its own TU now ) .
- the users : ctest -R test_graph_users_ + test_test_users_ ( 271
  targets , the demos + the comp games + the live playable doors
  ( --game=<name> --live / --interact=<keys> / --script=<keys> , the
  dispatches that lived in the retired main.cpp files ) ) .
- the monolith campaign : the test_graph_fuzz target ( the old
  fuzz_cli ) -- the byte-identical stream .

# TESTS -- the test-location index ( the organization ask : each function is clearly known where its tests are )

the map is MECHANICAL : every fuzz round file + battery suite
was scanned for the KERNEL SYMBOLS it calls ( the include graph
is useless here -- every TU rides the aggregate import -- so the
call is the truth ) , and each symbol was mapped to the lib file
that declares it . read per lib file : the rounds + the battery
suites that call its kernels ; per round : its family dir + file .
the per-FUNCTION detail ( which exact face a round pins ) lives
in algo.json 's verified fields where the entry carries them -- this
file is the file-level reverse map . REGENERATE after any new
round ( scripts/gen_tests_md.py ) .

## the battery ( run_all_graph_tests , the 18 deterministic suites )

- `minijz_compiler.hpp` -- THE EQUATION-OPTIMIZING COMPILER ( the ce338e0 ask , the fourteenth session ; the taxonomy round , the fifteenth ) -- a STANDALONE seat ( not part of run_all_graph_tests , the playground pattern ) : the mini language ( assigns / if / while , input ( ) / print ( ) ) lowers to a CFG , the repo 's own kernels ( calculate_dominators_from_entry + calculate_dominance_frontiers_given_dominators + calculate_phis_of_block ) place the phis , a Cytron dom-order rename builds the SSA def graph , def_linear_analysis_result_t :: make_oracle + make ( the oracle == the sweep criterion , every program ) compute the words , THE TWO-PASS SEEDING ( the author 's ask chain : first analize what the targets should be , use update_dominance_scc_analysis 's result to build the seed -- the probe pass answers the operands ' constness , the mul seeds r cut BOTH-NON-CONST ? poly else mul ) , THE COMPOSED WORD per print site ( the join of the own class down the target chain -- ADD / MUL / ADD_MUL the linear transformation / POLY the mul by non const , the author 's taxonomy statement ) , the symbolic walk emits the OPTIMIZED MODEL AS A FUNCTION per print site ( the exact univariate polynomial when + - * over one input admits it , the honest general otherwise ) -- the gate : run_minijz_compiler_test ( ) 0 on pass ( the five demos + the exact-poly / const-fold / branch-join / loop / two-parameter pinned seats + THE TAXONOMY SEAT ( the seven expressions : x+1 add , 2*x mul , 2*x+3 and 2*(x+1) add_mult , x*x , (x+1)^2 and y=x*x+2*x+1 poly -- the 430600d ruling ) + THE DIFFERENTIAL : the interpreted output == the model at the sample inputs ) ; THE FUZZ run_minijz_compiler_fuzz ( tax , progs , seed ) ( the 25145a9 ask ) : the univariate taxonomy draws ( the AST-level oracle vs the composed word + the differential ) + the random programs ( the eager == fixpoint + the differential ) -- the standing windows 2000/400 x three seeds / 0 failures ; the CLI face run_minijz_main ( argc , argv ) rides the three-line driver TU
- `linear_analysis_perf.hpp` -- THE LINEAR-ANALYSIS PERFORMANCE + COMPLEXITY-CONSTANTS SEAT ( the chat ask : " extensively analize the linear analysys components performance and time complexity constants " ) : the measured staircase over THREE draw families ( the s101 mixed family + THE DEEP-CHAIN family + THE CONE family -- the shallow-idom collectors over a deep spine , the oracle 's true worst case ) , every component timed ALONE ( the per-rep prep outside the clock , the min of the reps ) : the forest build , the inv CSR , the dominator kernel , the copy-target pre-pass , the lattice sweep alone , the full make , the eager oracle ( the ns/def^2 column ) , the relax pass ( the re-deriving callback , the fires + the spin depth ) + the def_t word-ops micro ( join_op / full_lattice ) ; per scale the ms + ns/def + ns/edge + the growth ratio + the effective exponent -- the gates : the sanity rider ( make == make_oracle on all three families ) 0 on pass ; THE 40TH CYCLIC RIDER ( the 9085ecc ask ) : the FOURTH family -- the loop ladder ( the phi back-edges , k-stride def-cycles , all reachable from the impure root ) -- the sweep stays LINEAR on the cycles ( 85.6 ns/def @1e6 ) , the oracle terminates ( the once-worklist , 115-123 ns/def LINEAR ) , the full make 242.7 ns/def ( CHEAPER than the mixed DAG family -- the impure count drives it ) , the sanity rider now on all four families ; THE MEASURED CONSTANTS ride ALGO 's def_linear_analysis_result_t complexity field ( the sweep 103 ns/def @1e6 linear even at depth-N , the dominator kernel 486 ns/def the pre-pass 's bottleneck , the oracle 1.485 ns/def^2 on the cone , the sweep-vs-oracle contrast pair @32k ~1000x ) ; the driver TU : three lines in /tmp ; THE 44TH RIDERS ( the author 's live batch : the generic 's perf over many graph scenarios at 1e3..1e7 + the 1e8 rung EXTRAPOLATED ( the 3GB box 's ceiling -- the working set ~10GB at 1e8 ; the oracle never past 32k , the N^2 ask ) -- THE DIRECT-GENERIC A/B : the zero-copy adapter ( the user 's own rows/users , def_linear_analysis_generic_t ) vs the result path 's make ( the two CSR copies + the inverse inside make_base ) over all four families , the saved ns/def + the % printed per rung + THE OVERHEAD ANSWER line ; THE CACHE DISCIPLINE ( the L1->L2->L3 ask : the warm pre-touch vs the plain + the working-set bytes column -- the cliff shown as bytes , not eaten into the exponent ) ; THE LT WORST-CASE HUNT ( the " make my LT show its worst case nlogn " ask : the dominator kernel alone over the crafted adversarial families -- the triangle sling , the braid , the root comb -- the exponent per family + the honest verdict : the theoretical simple-LT worst case IS Theta ( n log n ) but the log gap at n <= 1e6 is <= 6.9 % , under the box 's thermal noise -- the witness unmeasurable below ~1e9 here )
- `graph_users/opt_comp/agent_b/usage_algmetric.hpp` -- THE % - OF - DEFS SEAT ( the chat ask : " how much % of defs does B optimize " ) : the per-def fate decomposition over THREE corpora ( the eleven-demo fleet + the standing fuzz window 300 x seeds 7/3/11 + THE BIG-PROGRAM corpus 30..59 stmts x 100 x 2 ) -- the buckets FOLDED / REDIRECTED / UNREFERENCED / SURVIVOR + THE ANSWER line ( everything not a plain survivor ) + the per-program spread + the ops cut + the identity ledger per 100 defs ; THE DIFFERENTIAL RIDES EVERY PROGRAM ( the criterion -- 1111 programs , 0 failures ) ; THE ANSWER MEASURED : the fleet 70.1 % , the standing fuzz 70.9 / 71.6 / 72.3 % ( the dead 66-67 % -- the 36th 's 66.9 % re-measured ) , the big programs 75.5 / 74.8 % , the spread 21-94 % median ~76 % ; THE FINDS THE CORPUS PAID : the agent_b phi-temps port ( the e51099b ruling -- the 38th fixed the parent only ) + THE ASSIGN-LEAF READ-BACK ( both engines ' latent miscompile on the live-rebind + late-redirect-read shape , the assign-temps cure , lessons ' two top entries )
- `optz_compiler.hpp` -- THE SIMPLE OPTIMIZATION COMPILER ( the author 's 6099a20 ask : " inspect the lender ( the linear ) analysis header + make a simple optimization compiler to use this in , combine it with DCE algebra simplification ( it already does copytprop ) and const fold " , the header-in-tests rider ; THE adf4f60 ROUND : the relax ask -- " the relax op pass has no documentaion entry , no fuzz , and u dint use it at all " + " i think b did well , tho , i would kinda like more of the optimizations being used too " -- THE RELAX OPERATION PASS now rides its own slot + agent_b 's catalog ported ) -- a STANDALONE seat ( the minijz playground pattern , the include ) : the minijz front-end builds the SSA def graph ( the seat 's own additions : the per-def block stamp , the cond + assign sites , the boolean sub-kind -- all additive , the minijz gate re-run green ; THE PHI HOME STAMP FIX ( the adf4f60 round ) : new_def 's cur_block stamping clobbered the phi pre-pass ' r.block = b -- the phis all answered block 0 -- fixed by riding b through the pre-pass , the e51099b ( args , pred ) ruling : the phi 's arg slot per pred = the var 's reaching value at that pred 's exit ( the phi placement 's own contract ) , the emitter 's phi temp captures the var at the home 's head ) , then THE ROUNDS : the analysis sweep ( la_draft_t :: make over the refined seeds , per round ) , THE RELAX OPERATION PASS ( step 1.5 , its own slot between the operation update + the copy-target adoption -- the author 's header note ; the re-deriving callback : the def 's base class ( the op 's seed table , the mul re-cut by the args ' constness -- the probe 's BOTH-NONCONST rule ) joined with the args ' current words , the spin to quiet , the relaxed ledger counts the unique demotions -- the motivating z = x * y with y turned constlike relaxes poly -> mult , THE AFFINE LICENSE WIDENS : a stale-poly word refuses the reassociation the relax re-opens ) , the copyprop adoption ( the alias words ' collapsed targets -- update_all_copy_targets IS the copyprop ) , the const fold ( the gray/black value walk , interp_t 's own semantics , the guarded div/mod fold to the guard 's 0 ) , the algebraic peephole FIRST ( the base identities x+0 / 0+x / x-0 / x-x / x*1 / 1*x / x*0 / 0*x / x/1 / x%1 / --x / the same-arg comparisons + THE AGENT_B CATALOG : 0-x -> the synthesized neg , x*-1 , x/-1 the neg rewrites , x%-1 -> 0 , 0/x + 0%x -> 0 ( the interpreter 's own guard ) , x&&0 -> 0 , x||1 -> 1 , the bool-origin double-not !(!(x<3)) -> x<3 , the offset comparisons over the linear forms ( the identical-expression compare delta 0 exact always -- eq -> 1 , ne -> 0 ; delta != 0 = the same comparison applied to ( delta vs 0 ) , the no-overflow domain , the machine 's own UB corner the recorded caveat ) ) , THE LINEAR-FORM REASSOCIATION ( the affine stack over the analysis 's own affine license -- only is_affine ( ) words fire : the normal form ( base , k , c ) , (x+1)+1 -> x+2 , (x*2)*3 -> x*6 , (x+1)-1 -> x the collapse , the const residue (x-x)*3 -> 0 , the __int128 saturation guard , the STRICT cost-decrease rule = the termination proof , the mk_add / mk_mul / mk_neg / mk_const synthesized words append to the def graph -- the next sweep re-classifies them , the words vector grows the seed 's own class so the license reads the mks in-bounds ) , the trivial-phi joins ( phi ( a , a ) -> a , the lone non-self arg ) -- the folded + redirected defs re-seed + the sweep repeats until quiet ( the last round fired nothing , the 12-round cap ) ; THE DCE : the mark-sweep with the roots = the prints + the conds + EVERY input def ( the consumption order is observable -- a dead input still consumes , as its temp ) ; THE OPTIMIZED PROGRAM : the rebuilt CFG ( the dead assigns dropped , the live inputs as temp assigns at their home blocks ' heads , THE PHI TEMPS ( the adf4f60 fuzz find : the fuzz 's loop + reassign draws caught the latent parent bug -- a phi read by a print AFTER the var was rebound read the var 's current value instead of the phi 's captured value ; the fix : every surviving phi materializes its temp at ITS home block 's head -- the assign reads the var BEFORE the home 's ops rebind it , every later leaf reads the captured value , never the rebound var ) + the carrier rule keeps the phi-feeding assigns , everything else inlined ) ; THE DIFFERENTIAL : the interpreted original == the interpreted optimized , every print site , every sample -- the criterion ; the report : the stats + the relax ledger + the identity ledger + the agent_b idiom ledger + the affine-stack ledger + the ops before/after + the analysis-use ledger ( the constlike candidates + the alias words + the live words ' histogram -- the " how useful each functionality is " answer , measured ) -- the gate : run_optz_compiler_test ( ) 0 on pass ( the eleven demos + the const-cascade / identities / copy-chain / trivial-phi / dead-input / poly-fold / THE RELAX-LICENSE ( the stale word itself gates the reassociation : c * ( x * 2 ) -> x * 10 , 1 relaxed , the seat fails without the relax ) / the offset-compare + double-not / the neg + guard family / the reassociation-stack pinned seats ) ; THE FUZZ run_optz_compiler_fuzz ( draws , seed ) : the random programs ( the identity rhs patterns + the dead vars + the const soups + the inputs + the prints + THE ADf4f60 IDIOMS : the reassoc chains , the offset comparison prints ( both the delta + the identical form ) , the neg + guard family , the double-nots , the same-arm branches , the bounded loops , THE RELAX FOOD ( the sub folding to a nonzero const mid-flight into a probe-poly mul ) ) -- the standing windows 300/200/200 x seeds 7/3/11 / 0 failures ; THE 0eae758 ROUND ( same-session ) : THE CONSTANT-PREDICATE PHI JOIN ( const_cond_phi_pass , the step 2.5 -- the phi 's pred-edge guards read straight : a CONSTANT guard means the never-taken arm 's arg slot is dead at runtime , the phi joins to the live arm 's def -- the theoretical unroll paid at the def level , the ( args , pred ) set narrowed to the taken edge ; the impure guard -- the author 's dummy-input anchor -- NEVER joins , the phi keeps the select word ) : the loop shape ( while ( 0 ) -- the header 's dead-succ region holds the latch , its slot dies ) + the diamond shape ( if ( 0 ) / if ( 1 ) -- the guard block whose succ IS the phi 's pred pair ) , the guard read kconst OR the literal itself ( the pass runs before the fold ) -- the seats : the const-cond phi join ( if ( 0 ) -> print ( 9 ) ) , the dead-loop phi join ( while ( 0 ) -> print ( 0 ) , the body dies ) , the impure guard ( the input-dep cond never joins , the negative pin ) + the fuzz case 13 ( the if ( 0 ) / if ( 1 ) / while ( 0 ) idioms ) ; the gate : the 14 demos + the 13 pinned seats 0 failed ; the CLI face run_optz_main ( argc , argv ) ( the program file -> the optimized listing + the stats + the differential ; the -fuzz spelling ) ; THE % - OF - DEFS ROUND ( the 39th ) : THE ASSIGN TEMPS ( the assign-leaf read-back cure , the phi-temps twin -- the assign writes the DEF 's OWN digit temp , every assign-live leaf reads the temp , the phi carriers keep the VAR writes ; the metric seat 's big-program corpus caught the latent miscompile ) + the read-back pins in the gates TU
- `graph_users/opt_comp/` -- THE OPTIMIZING-COMPILER COMPETITION ( the 6099a20 idea + the fd1c4bd rider : three subagent seats , the live_comp mechanics , the DCE + algebraic-simplification + const-fold trio mandated , the copyprop from the analysis , the IR-specific optimizations encouraged , the time discipline told , the timing secretly from the seats ' logs ) -- the JUDGMENT.md carries the full verdict ( GOLD agent_c the verification monster : the 2000-draw adversarial fuzz over the 11-family trap catalog , 62,301 per-site checks + 12,117 input-cursor checks , the x/x zero-guard trap refused + pinned , 0 failures ; SILVER agent_b the algebra engine : the ~25-identity catalog incl THE LINEAR-FORM REASSOCIATION over the analysis 's own affine license + the honest rejected list , the round 's highest elimination 66.9% , the fastest lane 22m ; BRONZE agent_a the classical pipeline : the three-context-death lane + the 64dcd9e lean landing with THE calculate_live_defs CROSS-GATE , the full blueprint kept at agent_a_blueprint.md ) -- the judge 's own one-TU run ( all three fleets ' headers in ONE translation unit , the strict set , zero warnings , the six gates EXIT 0 , ONE cross-lane expr_to_text collision caught + healed the live_comp way ) ; the fleet gates : run_agent_a_comp_test ( ) + run_agent_a_comp_fuzz ( draws , seed ) ( the cross-gate calculate_live_defs == the reference BFS on every draw ) , run_agent_b_comp_test ( ) + run_agent_b_comp_fuzz ( draws , seed ) ( the 13 pinned seats + the reassociation seats ) , run_agent_c_comp_test ( ) + run_agent_c_fuzz ( draws , seed , rep ) ( the 12 pinned seats + the 12 contract gates + the trap catalog )
- `aes_test.hpp` -- aes.hpp ( the base module )
- `csr_transform_test.hpp` -- csr.hpp
- `deps_family_probe.hpp` -- deps_query.hpp / rdeps_query.hpp / bdeps_query.hpp / udeps_query.hpp / stated_query.hpp
- `div_magic_test.hpp` -- opt/divcert.hpp
- `graph_kernels_test.hpp` -- search / dom / loop / color / sequence / scc / idf ( + the scc-condensed faces ) / analysis_pipeline
- `named_edge_test.hpp` -- csr.hpp ( graph_from_sparse_id_edges_t )
- `lca_test.hpp` -- opt/lca.hpp ( the O ( 1 ) LCA / least-common-dominator seats : the all-pairs matrix , the multi-root + unreachable none seats , the junk decode , the cycle , the empty , the dominator integration )
- `opt_kernels_test.hpp` -- opt/* ( the kernel KATs )
- `scc_order_probe.hpp` -- scc.hpp ( the order contract )
- `ssa_destruct_test.hpp` -- ssa_destruct.hpp ( THE ELISION ROUND : the four direct resolver calls carry the 6th view callback + THE ELISION ARMS -- the pinned board ( the {4,6} cycle , 4 's value escaping to 2 : one elision , zero mints , 5 moves where the classic pays 6 , the exact move list ) + the 2000-board LCG differential ( the injective-dst boards vs the naive parallel model + the move-count law + both classes fire ) + the no-way-out swap stays classic ( the mint fires , 3 moves ) )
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
- `s57` -- `graph_fuzz/ssa_destruct/s57_parallel_copies.hpp` -- algo.hpp, csr.hpp, ssa_destruct.hpp ( THE ELISION RE-CUT : the greedy reference now models the way-out -- the elided cycle resolves whole , no temp -- + the pair-src check accepts the elision slot + the -1 tell callback )
- `CMakeLists.txt` ( graph/test/ ) -- THE BUILD SYSTEM ( the OOM-breakdown ask ) : the pch layer ( import_std_ + the whole lib , precompiled once ) + the battery / fuzz / fuzz_cli targets riding it , the debug + bounds lanes default-on , every artifact in graph/test/build/
- `s131` -- `graph_fuzz/ssa_destruct/s131_elision_family.hpp` -- THE NEW-COMPONENTS ROUND ( the author 's 1e283af rework + the 0fbfc2d / b689f81 ask : " for all the new funcs like destroy_ssa_generic add new fuzz and doc to new components , also fuzz the new elision as a requierment " ) -- s131a make_rotate_index_view ( the rotation math vs the materialized mirror over every middle + the count-multiple identities + the degenerates , the sized + random-access static pins , the constexpr identity round-trips ) ; s131b THE TEMP ELISION ( the ask 's requirement : resolve_parallel_copies over the random injective-dst boards -- the contract the lib 's own debug assert states -- vs the NAIVE PARALLEL MODEL replayed over the emitted stream + THE MOVE-COUNT LAW : moves == the non-self pairs + the minted temps -- the theoretical floor , the author 's " minimal phi copy without graph coloring " claim , verified per board -- + the coverage stat : both the elided and the minted boards fire ) ; s131c destroy_ssa_generic ( the edge classification -- the critical / the phi-less flags -- vs the definitional mirror over the live program tables + the resolution-set equivalence : the phi-bearing edges of the generic walk are exactly the edges whose copy rows exist under destroy_ssa )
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
- graph_users/tui_live_comp/ ( THE 2026-12-27 INTERACTIVITY RE-RUN , v2 : the 8x4 fleet of REAL APPS through the same --subsetup seats ) -- its own judge lane ( the 8 playable binaries + the one-TU judge 0 of 8 + THE PLAY gates : the 15-key probe spread at 8-vs-16 presses per key + the cross-key distinctness + the --intract alias + the frame contract + the 41-frame live pty samples ) : 777 facts / 72,495 self-fuzz checks / 33 piped frames per game , 32/32 playable , ZERO input-dead games , JUDGMENT.md v2 ( GOLD w9_d , SILVER w9_a , BRONZE w9_e , THE INTERACTIVITY CITATION w9_h + the finds ledger incl. the e16175c inverted-depth-assert catch + the lv_ ODR collision + the two tui_host contract finds )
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
- s101 ( graph_fuzz/ssa/s101_linear_analysis_draft.hpp ) -- THE DEFINITION-AS-ORACLE MODEL ( the c972928 round : the ladder + the current-word const seat + the target-arg skip + the alias rule + the accumulate head + THE COPY-TARGET EXTENSION -- the single-arg alias chains walked to the first non-copy def , the op never adopted , the 1-arg contract , the arity break = the uninit word , the degenerate impure-free loop = the constlike fold , the dominance guard retired -- mirrored in the classifier + the fold helper ) : the brute-force op+target oracle ( the independent CHK idoms over the usage graph with the impures-only entry set + the IN-PLACE gauss-seidel words sweep ) + the pinned seats ( the impure chain with the non-visited fold , the sin-of-impure purity -- the dead barrier , the const 's impure-dependence seat -- the b3d4068 ruling : the const answers the uninit , the terminal word ; the 2cf5662 ruling : the uninit never changes , the impure 's own idiom , the non-visited trio , the cyclic pair with the live targets , the many-arg-copy uninit , the degenerate copy loop , the copy-chain extension , the copy-op-never-adopts , the COMPRESSION RULING -- the three-deep chain + the mid-chain idom , no target a copy after the third pass , the eager fixpoint no-op -- the kernel face update_operation_egare , THE EAGER-FIXPOINT-SAME SEAT -- the three-cycle draw , the one-sweep local join can not close it ) + the random invariants ( the impurity monotonicity both directions , the uninit-needs-impure , the non-visited class , the eager no-op , THE EAGER-FIXPOINT-SAME -- the chat criterion ask : " your criteria should be that eger and fixpoint r the same " , make_eager must land the identical words on every draw , the reclassify stability ) -- the LCA seats RETIRED with the model 's own face ( the copy2 round ) . THE 7dd2a10 ROUND ( " maybe fix the fixpoint and the oracle " ) : the definition 's subgraph is the FULL closure -- the classify 's join is now the subgraph walk ( the fold-inline reads + the depth floor from the brute idom chain + the root-target skip + the through-the-copies descent -- the d2befdd copy-stop + the 1a42000 acyclic-only riders RETIRED with the layered fold ) , the words differential rides EVERY draw ( the static words r order-independent , the twins can not happen ) , the kernel 's fixpoint driver rides the same walk ) . THE COMPLEXITY ROUND ( 8cb3ed6 + ffc6225 ) : the level-shared DP -- update_operation_egare_levels + the make_eager_levels twin -- the fixed floor per level makes the subgraph join decompose ( the sibling families share the level words ) , the new every-draw invariants s101-eager-levels-same + s101-eager-levels-noop + the three-cycle seat 's levels face ( the probe : 299999 draws / 0 divergences ) . THE MEMO ROUND ( 9154811 + 111c931 + 9d1c479 ) : the memoized walk -- update_operation_egare_memo + the make_eager_memo twin -- the same-target processed node 's word subsumes the descent ( the cut skips the re-descent , the shared closures join once per target family ) , the new every-draw invariants s101-eager-memo-same + s101-eager-memo-noop + the three-cycle seat 's memo face ( the probe : 299999 / 0 ) ; the 9d1c479 different-target correction = the bands between the floors , the levels DP is its systematic form . THE 8158026 ROUND ( the LOOP-like dominance-driven ask ) : the loop-nested memo driver -- update_operation_egare_loop + the make_eager_loop twin -- the memo walk ( the same-target cut ) driven by the DOMINATOR-FOREST POST-ORDER ( the children before the parents , the inner loops resolved first ) , the new every-draw invariants s101-eager-loop-same + s101-eager-loop-noop + the three-cycle seat 's loop face ( the probe : 299999 / 0 + the 64-chain hop evidence 1953 vs 62 ) . THE 0ff765c ROUND ( the I0-jump dp ask ) : the I0-jump DP -- update_operation_egare_dp + the make_eager_dp twin -- the idom cut ( I0==IN : the same-floor subsumption ) + the idom enqueue ( IN dominates I0 : the band walk up the idom chain ) + the plain off-branch fallback , driven by the SCC order ( the providers-first canon rows , the intra-scc bounded repetition ) , the new every-draw invariants s101-eager-dp-same + s101-eager-dp-noop + the three-cycle seat 's dp face ( the probe : 299999 / 0 -- the dp + the dp-nojump + the kernel face ; the REV A/B : the reverse scc sweep diverges 13418-in-299999 , the order is load-bearing ; the 64-chain 1953 vs 62 the same linear class ; the honest random-pool cost 948508 vs 1221279 -- the chains + the repetition add ~29% on the small shallow draws , the win is the family shapes ) . THE 932fa29 ROUND ( the DF definition ask + the 3aebb4b make-the-function rider ) : the inverse-frontier band DP -- update_operation_egare_df + the make_eager_df twin -- the dominance frontier INTO the def ( the idom-chain segments from each arg up to the word-target , climbed ON THE FLY -- no forest , no worklist , no scratch ) + the unreducible cut ( the descent-cut mirrored -- the band through an unreducible node is dead , the live-idom const-arg leak seat ) + the scc-ordered sweep + the intra-scc valve ( the cyclic DF'ers , join ( DF-SCC ) = join ( SCC-members ) , the three-cycle all-around ) , the new every-draw invariants s101-eager-df-same + s101-eager-df-noop + the three-cycle seat 's df face + the NEW pinned unreducible-arg-band-cut seat ( the probe : 299999 / 0 -- the band form + the kernel face ; the NOCUT A/B leaks on the live-idom const-arg seat while the pool stays green -- the pool 's unreducible args r all unvisited so the leak needs the pinned seat ; the 64-chain 1953 vs 62 the same linear class ; the honest random-pool cost 948508 vs 1309113 climbs -- the same shape as the dp 's +29% , the win is the family shapes ) . THE TWENTY-FIRST ROUND ( the every-function ask : " write a fuzz test for EVERY function in linear analisys " ) : the VOCABULARY SWEEP -- the def_t faces the driver rounds only touch through the words : the join algebra EXHAUSTIVE ( all 64 ordered pairs + all 512 ordered triples : the ruled join table + the semilattice laws + the ruling pins ) , the eleven factories vs their recorded spellings , the word sweep ( every op code x the four target shapes ) : the packing + the getters + the setters + the fifteen word-class predicates + the six family predicates vs the la_standalone CHECKED matrix ( the pure-column CORRECTION : the ladder 's top absorbs every member ) + the unpredictable override + the is_in_class sweep vs the join-table oracle + the equivalent_class agreement mirrored at runtime ; THE EVERY-DRAW STRUCT SEATS -- the idoms + depths wiring differential vs the CHK chains , dominates ( ) vs the CHK chain walk , the alias members ( get_def_alias / get_aliased_target / find_root_cpy_def -- the compression end state ) , the three-pass composite no-op ; THE 543a209 DEBUG + BOUNDS LANES -- MJZ_IN_DEBUG_MODE=1 + _GLIBCXX_ASSERTIONS=1 default-on through the fuzz aggregate ( the battery TU inherits ) + the 05fec20 stacktrace handler ( the lib 's panic slot + the SIGABRT catcher , execinfo / CaptureStackBackTrace , exit 77 ) -- the lanes exposed + this round paid four dormant seats ( the all-constlike positivity conjunct , the flow s==t assert , the rmas raw-rows dom call , the s83 starved root -- lessons ' top entry carries the A/B evidence ) .  THE B6B9715 ROUND ( the dom 's own idea , the recovered-log derivation ) : the level-descending arrival sweep -- update_operation_egare_sweep + the make_eager_sweep twin -- the 8-bit presence masks over the growing region { depth > L } , the class- ( L+1 ) arrivals + the bit-gain relaxations over the dependants CSR + the floor-L query folds , the new every-draw invariants s101-eager-sweep-same + s101-eager-sweep-noop ( the 27af5b9 window : three seeds x 15 iters / 0 fails -- 129949 / 120920 / 127420 checks ; the standalone gate : the 11 pinned arenas + the join-table commutativity + associativity pins + the 12000-check LCG differential vs the faithful-pipeline oracle , 0 fails ; the judge TU : all 13 tui_ssa_comp usage headers one TU , 0 of 13 suites failed ; the perf bills : the staircase S_m eager hops 72/272/1056/4160 vs the sweep events 61/125/253/509 , the S_8192 wall-clock 388.8 vs 2.8 ms x139.9 , the honest shallow-pool note 5.6 vs 14.3 mean events ) . the gates stand green : the harness six seeds / 0 fails + the whole-family fuzz three seeds x 15 iters / 0 fails + the battery 18/0 + the 21st-round windows ( clang-19 strict , debug + bounds on ) 200 iters x seeds 2/3/11 / 0 fails .the gates stand green : the harness six seeds / 0 fails + the whole-family fuzz three seeds x 15 iters / 0 fails + the battery 18/0 + the 21st-round windows ( clang-19 strict , debug + bounds on ) 200 iters x seeds 2/3/11 / 0 fails . THE KERNEL-PROMOTION ROUND ( the author 's " implement all the preposed optimal algos as member functions like eger one , and compare their perf " ask ) : the HLD band lift -- update_operation_egare_hld + the make_eager_hld twin -- the df face 's own band equation computed with the idom-tree machinery ( the binary-lifting ancestors + the heavy-light chains + ONE iterative segment tree of join_op cells , the join identity = the alias op , the stopat unreducible ceilings , the def 's word never joins ) , the new every-draw invariants s101-eager-hld-same + s101-eager-hld-noop ( the df round 's pattern verbatim ) + the standalone gate TU ( the 3000-draw LCG differential vs the CHK/jacobi oracle + the no-op-at-fixpoint seat : 3022 checks / 0 fails , g++ strict 0 warnings ) + the perf bills ( the staircase m=8/16/32/64 : eager 36/136/528/2080 hops vs hld 17/62/187/508 cells , the m=64 wall-clock crossover hld 34.76 us vs eager 45.90 us -- the lower-bound family 's polylog answer ) .the gates stand green : the harness six seeds / 0 fails + the whole-family fuzz three seeds x 15 iters / 0 fails + the battery 18/0 + the 21st-round windows ( clang-19 strict , debug + bounds on ) 200 iters x seeds 2/3/11 / 0 fails . THE KERNEL-LIFT PROMOTION ( the comp_C round , the member-face ask ) : the binary-lifting band DP -- update_operation_egare_lift + the make_eager_lift twin -- the up[ k ] idom-ancestor jumps + the seg[ k ] 2^k-word window joins + the dead-window sentinel ( the eager walk 's descent-cut mirrored on the climb ) , the greedy first-bad landing + the power-of-two window tiling per band ( O ( log band ) per arg , the O ( N log N ) per-pass table toll , the per-pass rebuild -- the words move between the passes ) , the new every-draw invariants s101-eager-lift-same + s101-eager-lift-noop ( the 3-seed x 15-iter windows 120,920 / 127,420 / 121,635 checks / 0 fails + the 3000-draw gate TU 111,524 / 0 : make == the CHK oracle == the lift face bit for bit , the no-op on every draw ) . THE 45a4dda VALIDATION-AND-PERF ROUND ( the rider ask : validate ALL the join-ops functions under fuzz + the real perf across node-count magnitudes , the eager checked against all other impls + the e86f753 bench rider : the acyclic / cyclic / high-dominance / low-dominance / high-loops / many-irreducibles graphs ) : the standalone magnitude harness ( the kernel-only TU , the join call alone isolated on the shared prepared base , the fork-guarded cells under the real 60s deadline ) -- the NINE families ( the bench rider 's list + the mixed + the all-live staircase ) ; PART A the magnitude differential : the ten faces word-identical on every draw ( n 12x300 / 64x60 / 256x12 / 2048x2-per-family , the cross-face + self no-op seats ) 15,420 checks / 0 fails ; PART B the perf bills by magnitude 1e2..1e6 : the eager 's Theta ( n^2 ) realized on the all-live staircase ( 0.076 / 7.18 / 706.3 ms , x95 / x98 per x10 n -- the 1e5 / 1e6 extrapolations ~70s / ~7000s SKIP'd ) , the df face LINEAR through 1e6 ( 21.0 ms -- the extrapolated gap 33,000x ) , sweep near-linear ( 143 ms @1e6 ) , the word-mix find ( the mixed staircase 's eager 0.472 ms at 1e4 -- the unreducible seeds cut the descent , the quadratic is the all-live worst shape alone ) , the honest worsts ( the levels face 29.5s @1e5 on chain + TIMEOUT @1e6 on loops , the lift toll 5271 ms @1e6 , the hld machinery 230 ms ) , the words identity re-checked at every cell 427 / 0 ( the eager words == every impl 's through 1e5 , the 1e6 cells 9-way identical ) + the whole-family fuzz window ( the brute-oracle s101 seat ) re-run green . THE LATTICE ROUND ( the author 's d9ae1d2/8889925/f49e4b7 rework + this session 's re-point ) : the file graph-born ( ssa.hpp carries the include ) , the eager walk renamed update_operation_oracle ( make_oracle ) , the packed-lattice sweep update_operations IS make ( ) -- the seats re-pointed ( make_eager -> make_oracle , make_eager_sweep -> make , the count facts re-derived over make_copy_targets + the return ) , THE PACKED-LATTICE UB FOUND + FIXED ( the uint8_t operand 's int promotion made the >= 32 shift counts undefined -- x86 masked the count to 5 bits , every def at index 4..7 mod 8 wrote a neighbor 's byte : the sweep diverged vs the oracle on those draws , the pinned unreducible-arg-band-cut seat caught it + the 3-seed x 15-iter fuzz re-run green after the one-token uintlen_t ( joinee ) fix ) . THE e16175c ROUND ( the dda0928 ask : " document and fuzz the new graph functions " ) : s101_e16175c_rounds -- the value_alias fold seed ( the 256-mask alias-seeded brute ) + the healed round-trip ( join_lattice ( make_lattice ( op ) ) == op , all eight , the w8_g collision cell answered ) + the full_lattice closure laws ( the superset + the same-op + the idempotent + the closure-join law ) + the op-bytes + the unpredictable early-return + the 250-draw LCG set_lattice sweep ( the closure fold-back , the unpredictable pair skipped ) -- the round that CAUGHT the e16175c inverted depth assert ( the campaign died at [s101] on every seed : asserts(!depth[def]) inverted , the survivors r the live words with depth >= 1 -- the one-token !!depth fix , 1,671,567 checks / 0 fails after ) .
- s99 ( graph_fuzz/ssa/s99_linear_analysis.hpp ) -- RETIRED ( the 65c5119 + f87384b swap : the old consensus model 's non-member faces removed from the header , the round goes stub ) . the rewrite model 's fuzz is the s101 round .
- linear_analysis_test.hpp ( the battery suite ) -- RETIRED ( the 65c5119 + f87384b swap : the suite answered the removed non-member faces , the file stays banner-empty , the suite is a no-op ) .
- s97 ( graph_fuzz/base/s97_spsc_ring.hpp ) -- the a80cb75 spsc ring : the deque-model rounds on the random-capacity seats ( the room/held clamps + the fifo oracle + the conservation seats ) + the threaded rounds ( the 1<<16 producer/consumer fifo oracle through the 16k seat -- THE 46TH BACKOFF LADDER : the win trap 's yield-then-coarse-sleep waits replaced the sub-millisecond sleep_for poll naps , the 20-us nap costs the full 15.6-ms win timer tick -- the campaign no longer halts at this seat on the author 's win11 box ) .
- s102 ( graph_fuzz/csr/s102_builder_pair_round.hpp ) -- the 3dfa1cc rider 's new-builder faces : the direct split ( basic_forest_sizes + the fill 's offset seats + the reworked make + the pass twin + the append ) vs the naive rows oracle , the setup-ends pair both arms vs the hand bucket twin ( the callback contracts + the no-sentinel views + invariant ( ) + the RECTANGULAR draws -- many rows into few slots , the sweep 's own shape + the junk skip + the degenerate empties ) .
- s103 ( graph_fuzz/ssa/s103_relax_operation.hpp ) -- THE RELAX OPERATION PASS ( the adf4f60 ask : " the relax op pass has no documentaion entry , no fuzz " -- the every-function seat 's missing round ) : the two-phase model drawn raw ( the compile-time probe cut : the eager phase-1 words over the drawn DAG answer each def 's base kind -- the mul-like re-cut by the args ' constness , the author 's BOTH-NONCONST rule ; the mid-flight fold : a third of the seeds re-cut const -- the stale-high words pinned by their own phase-1 labels ) , THE PASS vs THE INDEPENDENT JACOBI ORACLE ( the same re-deriving callback iterated in batch to the fixpoint -- the sequential in-place pass must land the identical words , every draw , the spin-to-quiet cascade ) , the per-def contract checks ( the targets unchanged , the full-lattice monotone shrink , the unreducible barrier -- the 5529d91 rider 's options mask , the idempotence valve at quiet , the make == make_oracle criterion on the same seeds ) + THE MOTIVATING MUL-DEMOTION PIN ( the mul-like def whose args were all nonconst at the probe with one folded constlike must sit inside the affine family -- the poly sibling keeps the word high legitimately ) ; the standalone gate 4 seeds / 1994 checks / 0 fails .
- s104 ( graph_fuzz/gaps/s104_pattern_dark_map.hpp ) -- THE PATTERN-DARK-MAP ROUND ( the 5ebe903 ask : " try to max the covrage by making more pattern fuzzes " ) : one deliberate shape per dark-map family , each with its own differential -- s104a the edge ALIASED face ( out IS exit_st , the callback alone ) + the SHORT rows ( the INT64_MIN / INT64_MAX defaults ) + the short def_site ; s104b THE AI WIDENING STAIRCASE ( the loop-carried growing transfers x = x+1 / y = y-1 + the widen point -- the grow-side arms lo -> INT64_MIN / hi -> INT64_MAX + the narrowing rounds the random corpus never drew ) + the give-up ( the caps break , converged false ) + the empty board + the junk preds + the junk-only unreachable block ; s104c the divcert rejects ( s >= 128 , m == 0 , s < 64 , s > 127 , the zero divisor ) + the good-candidate pin ; s104d the alias phi-agree arms ( the k == 0 pick , the disagreeing second arg ) vs the plain fixpoint reference ; s104e THE DEPS NEVER-CALLED FACES ( the directed state space 's refresh_dependency_triggers / refresh_dependency_defuse / make_dependency over every ternary arm -- called 0x under the standing corpus ) ; s104f the toposort early-exit event arms ( calculate_graph_sequenced_components_events called DIRECTLY , the k-th event sweep over all 16 callbacks + the null-scc + same-scc draws , the all-false twin the delegation differential )
- ring_test.hpp ( the battery suite ) -- the spsc ring 's own seats : the quiescent fill/drain/overflow/underflow + the tiny capacity-3 wraparound + the wide uint32_t units + the bulk-vs-deque model + the 2M live-thread fifo oracle + the two-ring three-thread interactive shape ( the user thread -> in ring -> the app -> out ring -> the sink thread ) -- the tsan gate rides both threaded suites . ( THE 6080d24 HALT CLOSED the 46th : the author 's early-return hack REMOVED -- the halt was the WIN TIMER TRAP ( a sub-millisecond sleep_for rounds up to the ~15.6-ms tick , the sleep-poll loops crawl at zero cpu load -- his " waits here idel no load " ) , the threaded seats now ride the BACKOFF LADDER ( the first misses yield -- the scheduler , never the timer -- only the starved tail sleeps a coarse 1 ms ) + the user thread 's ONE-DRAW-PER-PUSHED-BYTE retry ( the redraw-after-failed-push ate a sequence value the echo oracle never saw , the lockstep broke at the first clamp ) ; the full suite 13,977 / 0 fails on this box with the hack lifted )
- s105 ( graph_fuzz/dom/s105_dominator_pred_family.hpp ) -- THE PRED FAMILY ROUND ( the edeb2af + adbb745 asks : the predicate-driven dominator faces + the garbage-edge rule ) -- s105a the dom differential ( the ror face over the raw rows + the CSR face over the forests + the value face , all three against the s1 reference , the same want-mapping : the virtual root maps to the node itself , the unreached stay -1 ) ; s105b the post differential ( the same three faces of the post family + the range post family as the 4th face , all against the REVERSED-graph oracle -- my own ref_dominators_t instance over the transposed rows + the drawn exits , the empty-exits draw included ) ; s105c THE GARBAGE EDGES ( the adbb745 ruling : junk rows on BOTH sides -- the -1 + n+1 + n+2 + the huge bit , both the ror rows and the CSR forests -- the idoms identical to the clean draw 's , the >= total_node_count skip rule owns the junk ; NOTE the virtual root 's own index n is NOT garbage , an edge to it stays a legal edge ) ; s105d the append face ( the pre-filled ret keeps its prefix + the idoms land after the offset , the ret_offset contract ) ; s105e the empty-board draw ( no entry satisfies the predicate , every idom -1 , the root row all garbage , no crash )
- s106-s128 ( the 43rd round 's EVERY-FUNCTION-A-FUZZ fleet , 23 seats under graph_fuzz/{csr,dom,deps,dijkstra,dsu,euler,flow,idf,opt,optimize,reach,search,ssa,semicolor,lca}/s1XX_*.hpp -- the family map rides graph_fuzz.hpp 's registration comments + algo.json 's verified fields carry the per-entry seat ids : s106 the csr builders , s107 the edge-id conversions , s108 the predicates+transforms , s109 the dominator kernel 's other faces , s110 the dominance interval + depth faces , s111 the base views + word stack + worklists , s112 the def_t packing + lattice join + eager faces + the scoped walk , s113-s115 the deps/udeps/bdeps+rdeps state machine trio , s116 semicolor , s117 lca , s118 reach , s119 flow , s120 euler+rmas , s121 cut+matching+biconnect , s122 the dsu/scc/order bits , s123 distances+dijkstra+mst , s124 the ssa events family , s125 search+toposort , s126 sccp+ssa-opt+optimize , s127+s128 the opt small kernels A+B -- every seat a differential vs an independent plain-c++ mirror ; TWO REAL LIB FINDS : the semicolor depth_cap bypass ( fixed , the cap now guards the recursion ) + THE MCS partial-seed drop ( the bucket-0 head clobber -- the s126 banner documents it , the ruling the author 's ) ; THE 46TH RIDERS : s106 's junk-parent board ( the ec0a333 assert face -- the callback VETOES the past-n / none / huge-bit parents , the forest excludes the junk rows , an accepting callback is the documented contract break the debug-lane asserts catch ) + s124 's CAP-CUT TAIL GUARD ( the final out edge 's copies stay unapplied -- its target is never entered on the recorded path , eval_ssa assigns no phis there ; the seat 's own mirror carried the artifact , the lib 's copy stream is faithful ) + s127 's STICKY-HULL GATES GREEN ( the ai-converged pair -- the s127 banner 's documented widening bug -- fixed the 46th : solve_forward 's widen step keeps the stored side when the fresh one falls back inside , oscillation on >= 2-block cycles is impossible , the identity + containment arms now RUN on every draw ) )
- s129 ( graph_fuzz/ssa/s129_generic_crtp_family.hpp ) -- THE GENERIC CRTP ROUND ( the 44th , the author 's rework batch : the new liner analis fuzzed ) -- s129a THE DIRECT GENERIC ( the zero-copy adapter riding def_linear_analysis_generic_t over the user 's own rows/users : update_all_copy_targets + update_operations in place , the words differential vs the sweep + the oracle + the direct oracle , the fixpoint no-op valves , the board-wiring witness ) ; s129b the self-CRTP result faces ( make_base 's two CSR copies vs the mirror rows , the def_t identity , node_count / node_index_range / the span sections / the depths vs the idom-chain walk , get_def_alias vs the walked root ) ; s129c the crtp routing ( get_dependants_base / get_dependancies_base through BOTH derivations -- the adapter 's own hooks + the result 's members )
- s130 ( graph_fuzz/base/s130_bijective_inv_family.hpp ) -- THE 6080d24 LIBRARY FACES ROUND ( the author 's 4-failure report : the non-test functions his commit added , fuzzed + pinned ) -- s130a THE TWO-ARG FACE ( range_bijective_inv ( range , sz ) : one fully random draw + one relation-forced twin per iteration -- sz < len , sz == len , sz > len dense -- the values over the whole domain : the in-range ids , the past-the-end junk ( >= sz ) , the -1 sentinel , the duplicates ; every draw word-for-word vs the mirror 's BACKWARDS walk ( the first claim from the right == the impl 's forward last write ) -- the bounds rule the pre-6080d24 face violated : the junk ids r SKIPPED now , the old face wrote them out of bounds ( the debug + bounds lanes would have caught it ) ) ; s130b the pinned boards ( the late-position claim [ 5 , 0 , 0 ] @ sz 2 -> [ 2 , -1 ] -- the stored position is the INPUT position , never clamped ; the tail junk [ 0 , 1 , 2 ] @ 2 -> [ 0 , 1 ] ; the last-writer pin [ 0 , 0 , 0 ] @ 1 -> [ 2 ] ; the in-range duplicate [ 3 , 3 ] @ 4 -> [ -1 , -1 , -1 , 1 ] ; the empty row @ sz 3 ; the singleton @ sz 0 ) ; s130c THE WRAPPER EQUIVALENCE ( the reworked one-arg form == the two-arg form at sz == distance ( row ) == the mirror , over the junk boards + the partial-injective s32a consumer shape , the NEW bounds rule rides the wrapper too ) ; s130d THE GENERALIZED INPUT DOMAIN ( the filter + take_while pipelines -- forward-only , NOT sized , no operator [ ] , the static_asserts pin the face the old usable_index_range_c rejected -- through BOTH forms vs the mirror over the materialized keep ; the wrapper 's distance WALKS the non-sized range ) ; s130e the constexpr pins ( both forms round-trip INSIDE the constexpr evaluation , the vector never escapes it , the static_asserts ) ; THE REPRODUCTION RIDER ( the author 's campaign decoded : seed 2078217661088 , st.seed = seed * 1000003 + i -- iteration 6 the ai-converged pair , iteration 36 the s124 seat -- the 40-iter window reproduces the exact report : 2 + 48 fails , all the documented kinds ( the s127 banner 's widening bug + the 44th 's s124 open tail ) , the ring halt Windows-only ( the full suite 13,977 / 0 fails on this box ) )
- tui_inter ( the round-2 suite , its own TU -- the battery 's TU with all 32 interactive headers OOMs the 3GB box , the split documented in lessons ) -- the eight agents ' aggregates ( 32 projects x facts + self-fuzz ) + the judge TU ( all 32 in ONE translation unit , the guard-collision proof , the scripted 24x80 frame audits + the interactivity differential + the piped two-queue rides ) + the gallery face tui_inter_apps.hpp ( --list / --script / --piped / --interactive ) .
- ssa_rename.hpp -- REBORN ( the 62efa30 breakdown : the retired empty carrier now carries the rename family -- rename_ssa_callbacks / rename_ssa / the reflow plan / the trivial-phi pick / the two uninitialized-read walks ; the old table face stays the consumer 's own ; the entries live under ssa.hpp 's ALGO section , the anchors point here ) ( not a gap )

the remaining true gaps ( none today : the corpus reaches every file
either directly or through a fuzzed public face -- the coverage
ruling in the catalog 's fuzz-coverage block ( today algo.json ) ) :


