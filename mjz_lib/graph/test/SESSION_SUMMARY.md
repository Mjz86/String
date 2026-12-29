# SESSION_SUMMARY -- THE FORTY-NINTH SESSION ( 2026-12-29 , fix branch )

the ask ( the author 's 1b49d0d prompt-commit : " make a TU per fuzz
file , and NORMALIZE all 'main' functions of the fuzzes and tests and
users to be int run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _
being / , so cmake can run them with a mnimal wrapper , put all the 3
includes that the graph lib has to one , and include it in the PCHs "
+ the live dd96ef2 arrival : the batches-without-cpp-files ask + the
heavy-ness question + the grep call-out ) :

( 1 ) THE NORMALIZED MAINS : 452 runnable files under mjz_lib/graph/
each carry int run_<rel-path-with-/-as->_(int argc, char **argv) --
the 156 fuzz seats ( each driving exactly its own seats through the
new graph_fuzz/fuzz_seat_main.hpp , the monolith 's command line +
per-iteration board verbatim , the round seats rebuilding their round
's shared graph , the s10b consumer rerunning its s10a producer ) ,
the 25 test files ( thin faces over the historical run_* spellings ,
which stay ) , the 271 users ( the demos ' own entries + the
tui_live playable dispatches moved verbatim out of the retired
main.cpp files ) .

( 2 ) THE BUILD : run_mains.cmake ( the table ) + the rewritten
CMakeLists -- one GENERATED wrapper TU per row ( build/tus/<slug>.cpp
: the include + a 3-line main ) , every TU REUSE_FROM the
pch_foundation . THE ONE INCLUDE : pch_all.hpp = import_std_ +
graph/alllib.hpp + graph/opt/alllib.hpp , precompiled once ( 320 MB ,
11 s ) . the whole-world pch ( with graph/test/alllib.hpp inside ) was
MEASURED and rejected : every rider paid the world 's AST -- 4.3-GB
peaks on the heavy suites , ~5 min per target pair at -j2 ; the
lib-only pch is the proven -j2 face ( ~5-10 s per TU ) .

( 3 ) THE CPP-FREE REPO ( the dd96ef2 preference ) : the ten cpp
files removed -- the eight tui_live_comp/agent_*/main.cpp ( their
--game=/--live/--interact/--script dispatches live in the agents '
normalized mains now ) + tests/main.cpp + tests/uvec.cpp ( the old
layout 's leftovers ) . the wrappers are generated into the build dir
, never the repo .

( 4 ) THE -O2 FACE : the no-build-type default ( -O0 ) emitted every
inline function as its own COMDAT section -- 65 MB per OBJECT , ~50 GB
the fleet ; at -O2 ( the strict gates ' own face , no NDEBUG -- the
debug lanes stay armed ) the objects are 150 KB , the binaries 100-
200 KB , the whole build dir ~1.5 GB incl the pch .

( 5 ) THE FINDS : ( a ) the latent unqualified opt_ns calls ( s19 's
calculate_difference_constraint_bounds x2 + s82 's
eliminate_dead_blocks ) that the monolith 's transitive usings hid --
the per-TU split surfaced them , one-line qualifications ; ( b ) the
shared-harness statics warning -Wunused-function in every other seat
' s TU -- MJZ_MAYBE_UNUSED ( before static , the decl-specifier
placement rule ) on the six shared helpers ; ( c ) the eleven user
files without the global using-hoist -- the generated entries call
their demos qualified .

( 6 ) THE COMMAND-PROTOCOL REPAIR ( the author 's grep call-out ) :
the session 's early exploration rode raw shell greps outside the
wrapper -- a straight violation ; every command since the arrival
rides cmd.py ( --run / --bg ) , the lesson rides lessons.md .

the 49.5 leg ( the 6d72421 ask , same-session ) : THE BATCH SHAPE --
the 1:1 fleet paid the pch load + the link PER FILE ( 9.4 s x 452 ) ;
the batches pay it once per NATURAL GROUP ( the fuzz families , the
users root aggregate , the comps at the AGENT granularity -- the
whole-comp batches OOM 'd cc1plus at -j2 , the judges ' own TU size
was the fit , the test_users one knob-locked batch ) ; the suites +
the monolith stay 1:1 ( the OOM boundary ) . 452 rows -> 118 targets
, measured : the 19-seat csr family = 20 s ONE TU ( ~1.05 s/seat ,
9x better ) , the users root = 58.7 s . the batch finds : the
anonymous-namespace merge ( the spliced live helpers collided across
agents -- agent_X_-prefixed now ) + the 34 GUARD-LESS user files (
their all.hpp + the batch double-included them -- guarded now , the
repo 's own header contract ) + the pipeline aggregate EXCLUDE_FROM_ALL
( its own -j1 door , the OOM face ) + the outside tests/ cpp files
RESTORED ( the 6d72421 ruling : turn the mjz_lib ones into hpp -- done
via the splices -- dont touch the dum tests outside ) . THE FINAL
GATES : the 118-target fleet builds ZERO errors + ctest 113/118 green
( the five reds = the documented pre-session rot + the excluded
pipeline row ) . the DLL ANSWER ( his question ) rides asks ' 49.5
section .

the gates : the full 452-target fleet builds ( the lib-only pch :
320 MB / 11 s to build , ~5-10 s per TU , ~1.5 GB the whole build
dir ) + ctest 443/452 green ( 98% ) . the eight reds = THE
RESURRECTED-DOOR ROT ( pre-session artifacts the dead doors hid :
slotcar ' s null-pool construct_at + all_users inheriting it ,
wordmine/hoprace vs the 33rd csr rework , the opt_comp agent_b trio
vs the 43rd/44th reworks , ux_all ' s mid-suite terminate -- the
author ' call , the finds in asks.md ' 49th section ) ; the tui_inter
flake = the KNOWN run_piped settle-starvation race ( now RUN_SERIAL
) . the per-seat state debt PAID ( the ten st.ref/st.rr readers
replay their fillers , 13/13 after ) . see asks.md ' 49th section +
CONTINUE.md ' s new head .

# SESSION_SUMMARY -- THE FORTY-EIGHTH SESSION ( 2026-12-28 , fix branch )

the ask ( the author 's ":(" catch + the build-system asks 38631f1 /
6a34f93 : " add cmake ... precompiled headers ... the goal is to break
the OOM down strategically " ) :

( 1 ) THE :( REPAIR : the nine direct resolver callers outside the
47th 's gates ( csr_transform_test x4 , scc_order_probe x1 ,
usage_lowering x1 , the ux usage_ssa x4 ) -- the no-op 6th on the
classic boards , the elision-slot liveness exemption in
scc_order_probe , the elided-cycle recording + the elision-aware
battery law in usage_lowering . THE GATES : the full split battery
15/15 , the users suite ( exit 0 , all usages verified ) , usage_ssa
44/44 , the campaign window 699,141/0 .

( 2 ) THE PANICFALL FIND : the graph_users bounds-lane abort -- the
fuzz draw pushes self-loop edges without their x2 exposure entries (
the cascade walks edge_count , the x table runs short ) -- latent ,
pre-existing , proven NOT the resolver round 's doing ( the baseline
with the assertions aborts too ; the earlier baseline pass was the
missing-flags artifact ) . the fix : the self-loop arc carries its
own exposure ( one line ) .

( 3 ) THE MERGE-RULING : his c1b4906 positional-check rework walked
unrotated_cycle -- the reversed row order has the internal dst at the
PREVIOUS member -- the probe caught the false elision at 1-in-300k ;
resolved to the verified rcycle-order form ( his positional intent +
the comparison spell kept ) .

( 4 ) THE BUILD SYSTEM ( the strategic OOM breakdown ) :
graph/test/CMakeLists.txt -- the pch layer ( import_std_ + the whole
lib precompiled ONCE , the foundation target + REUSE_FROM : the
per-target pch copies blew the 9.9-GB disk first try -- the one-pch
rule is load-bearing ) + the 17 suite TUs each riding the pch +
ctest as the battery runner ( the one-TU battery OOM 'd even WITH the
pch -- the suites ' instantiation is the hog , the split is the cure
) + the fuzz / fuzz_cli targets riding the pch . the build door :
cmake -S mjz_lib/graph/test -B mjz_lib/graph/test/build && cmake
--build ... ; the battery door : ctest --test-dir ... ; the debug +
bounds lanes default-on ( -DMJZ_DEBUG_LANES=OFF to drop ) .

# SESSION_SUMMARY -- THE FORTY-SEVENTH SESSION ( 2026-12-28 , fix branch )

the ask ( the author 's 1e283af rework + the 0fbfc2d / b689f81 question
batch : " for all the new funcs like destroy_ssa_generic add new fuzz
and doc to new components , also fuzz the new elision as a requierment ,
i think this is at the theoretical limit of phi minimal copy without
graph coloring , is it " ) :

( 1 ) THE THEORY ANSWER -- YES ( the move-count floor argument + the
empirical law ) : every non-self pair costs >= 1 move , every
way-out-free cycle forces + 1 ( the scratch argument ) , the elided
resolver hits exactly moves == non-self pairs + way-out-free cycles --
verified on 500k random boards + the battery 's 2000-board sweep ( the
naive-parallel differential + the move-count law , 0 fails ) . THE
STRUCTURAL FACT : the dst-uniqueness forces every >= 2 scc to a simple
cycle -- the head rotation is sound . THE BOUNDARIES : the move model
( no xchg double-writes ) , the fixed locations ( coalescing = the
graph coloring route excluded ) , the dst-uniqueness contract .

( 2 ) THE DRAFT 'S FIVE BUGS ( three cured by his own 4b03c71 /
87be816 / 9810df9 chain , two this session -- the cycle_index
member->row table + the node-vs-var temp leak the 500k probe caught )
.

( 3 ) THE NEW FUZZ ( the ask 's requirement ) : s131_elision_family.hpp
( the rotate view mirror + THE ELISION differential + the move-count
law + destroy_ssa_generic 's classification + resolution-set
equivalence ) , the battery 's elision arms ( the pinned board + the
2000-board differential + the classic no-way-out pin ) , the five
classic-model seats re-cut for the -1 tell ( s57 's greedy way-out ,
s25 's liveness exemption , s68 's saved-value replay , the s124
census + copy faces , the pipeline destroy ( ) tell ) .

( 4 ) THE DOCS : algo.json 's three new / re-cut entries ( the lint 0
over 803 ) + TESTS + lessons + asks .

( 5 ) THE MEASUREMENT ( the 53aa462 ask ) : the three corpora -- the
abstract resolver domain 60.0 % of the cycles elide ( 25,048 of 41,750
over 200k boards ) ; the strict-SSA phi-lowering domain ZERO cycles (
structurally never -- the classic never minted there either ) ; the
non-strict coalescing shapes 11.9 % -- the same improvement measured
on three corpora , a pure Pareto win ( one move + one temp per
escape-bearing cycle , never a cost ) .

( 6 ) THE GATES : the destruct battery suite PASSED ; the author 's
40-iter window 699,141 / 0 fails + the seed-171717 100-iter window
1,732,042 / 0 ; the 500k-board probe 0 fails + the pinned board exact .

# SESSION_SUMMARY -- THE FORTY-SIXTH SESSION ( 2026-12-28 , fix branch )

the ask ( the author 's 816664d arrival , " fix thoese fuzz fails i
fiund in win11 " + the task rider : fuzz + test the non-test functions
changed since 6080d24 ) :

( 1 ) THE RING HALT ( the worst one ) -- FIXED + THE AUTHOR 'S HACK
LIFTED : the WIN TIMER TRAP -- a sub-millisecond sleep_for rounds UP
to the ~15.6-ms coarse tick on win11 , the threaded seats ' sleep-poll
loops crawl at zero cpu load ( the " my win PC just waits here idel no
load " complaint string in his early-return hack ) . THE BACKOFF
LADDER ( ring_test.hpp + the s97 seat ) : the first 64 misses YIELD (
the scheduler , never the timer ) , only the starved tail rides a
coarse 1-ms sleep . THE ECHO-LOCKSTEP TRAP the rewrite exposed : a
redraw after a failed try_push eats a sequence value the drain-side
oracle never sees ( 33,723 of 262,144 at the first clamp ) -- one draw
per PUSHED byte , retry the same value until it lands . the full ring
suite 13,977 / 0 fails with the hack removed .

( 2 ) THE AI-CONVERGED PAIR -- FIXED ( the s127 banner 's own shape ,
now the author 's ruling ) : the sticky hull in solve_forward 's widen
step -- W ( old , st ) keeps the stored side when the fresh one falls
back inside ( each side moves at most once , oscillation on >= 2-block
cycles impossible , convergence structural ) . the s127 identity +
containment arms now run on every draw .

( 3 ) THE S124 GDB PASS ( the 44th 's open tail ) -- PAID , THE
MIRROR 'S BUG : the dumped board ( a 2-block CFG with self-loop phis )
hand-traced to the FINAL OUT EDGE -- make_path records it , the step
cap never pushes its target , the destructed walk applied its copies
( the phi slots of the unrecorded continuation ) while eval_ssa
assigns phis only at recorded entries . THE LIB IS CORRECT ( the SSA
eval at the unrecorded entry produces exactly the destructed values )
; the battery never saw it ( sources-only comparison ) . the cap-cut
tail guard lands in BOTH walkers ( eval_destructed + the s124 inline
walk ) .

( 4 ) THE CHANGED-FACES RIDER : s106 's junk-parent board ( the
ec0a333 assert face -- the veto callback + the junk rows excluded ,
the lca.hpp caller shape ) , the dijkstra A*-arena align fix ridden by
s26/s123 , the fold version-arg fix ridden by s95 , the algo.json
riders ( solve_forward 's sticky hull + the includes-builder 's assert
contract , the lint 0 over 801 ) .

( 5 ) THE GATES : the author 's 40-iter window on the FINAL tree
679,260 / 0 fails ( the pre-fix same-tree window : 23 s124 fails ) +
the 100-iter seed-171717 window 1,729,704 / 0 ; the decisive
A/B -- seed 171717 x 100 iters : 55 fails pre-fix / 0 fixed ( the
s124 kind ) , seed 2 x 100 iters : 65 fails pre-fix ( 1 + 1
ai-converged pair + 63 s124 -- BOTH kinds ) / 0 fixed ; the ring suite
13,977 / 0 ; THE SPLIT BATTERY 15/0 ( the whole-library aggregate TU
OOMs this 7-GB box under g++ -- the known small-box trap , the
per-suite driver TUs the standing cure ) .

# SESSION_SUMMARY -- THE FORTY-FIFTH SESSION ( 2026-12-28 , fix branch )

the task ask ( " inspect the latest upstream messages around the
fuzzing failures , and implement fuzzing and tests for non test
functions added in 6080d24 " ) :

( 1 ) THE 4-FAILURE INSPECTION ( the 6080d24 report , decoded +
reproduced ) : the author 's three per-iteration seeds decode to ONE
campaign -- seed 2078217661088 ( st.seed = seed * 1000003 + i , the
house derivation ) : iteration 6 fires [ai-converged] +
[ai-converged-narrow] at seed 2078223895740983270 , iteration 36 fires
[s124-destroy-semantics-values] at seed 2078223895740983300 -- the
40-iter window on the 6080d24 tree reproduces the exact report ( 2 +
48 fails , 672,564 checks ) . THE VERDICTS : the ai-converged pair is
the s127 banner 's DOCUMENTED lib bug ( opt/ai.hpp solve_forward 's
non-sticky widening -- kept failing on purpose , the sticky-hull fix
shape spelled in the banner , the ruling the author 's ) ; the s124
kind is the 44th 's open tail ( the gdb pass owed ) ; THE RING HALT (
the worst one ) is WINDOWS-ONLY -- the author 's early-return hack
lifted locally , the full suite runs CLEAN on this linux box ( 13,977
checks / 0 fails ) , the stall shape is the threaded seats '
sleep-poll loops ( the 2M live-thread fifo + the two-ring interactive
) , the hack restored verbatim after .

( 2 ) THE UPSTREAM PAIR ( landed mid-session , both merged ) :
ec0a333 " fix " ( the clang-format pass over the mangled
MJZ_MAYBE_UNUSED doubles + the csr includes_edge_fn asserts -- no
behavioral delta , proven by the identical 40-iter fail set on both
trees ) + 2eb2c9f " alignfix " ( THE REAL UB FIX : the A*-path arena
freed the ALIGNED pointer -- std::align moves it -- the original
calloc base now kept + freed , one RAII line ) .

( 3 ) THE s130 SEAT ( the 6080d24 library faces -- the ask 's
implementation half ) : graph_fuzz/base/s130_bijective_inv_family.hpp
, the NEW non-test function of 6080d24 ( range_bijective_inv ( range
, sz ) , the explicit-size two-arg overload ) + the reworked one-arg
wrapper , against the INDEPENDENT backwards-walk mirror ( the first
claim from the right == the impl 's forward last write ) : ( a ) the
two-arg face over the whole value domain ( in-range ids , past-the-end
junk >= sz , the -1 sentinel , duplicates -- the bounds rule the
pre-6080d24 face VIOLATED ( the old one-arg wrote junk out of bounds
; the debug + bounds lanes would have caught it ) , one fully random
+ one relation-forced draw per iteration ( sz < len / == / > dense )
; ( b ) the pinned boards ( the late-position claim [ 5 , 0 , 0 ] @ 2
-> [ 2 , -1 ] ( the stored position is the INPUT position , never
clamped ) , the tail junk , the last-writer pin , the in-range
duplicate pin , the empty row @ sz 3 , the singleton @ sz 0 ) ; ( c )
the wrapper equivalence ( 1-arg == 2-arg @ distance == the mirror ,
the junk boards + the s32a partial-injective consumer shape ) ; ( d )
THE GENERALIZED INPUT DOMAIN ( the filter + take_while pipelines --
forward-only , NOT sized , no operator [ ] , static_asserts pin the
face the old usable_index_range_c rejected -- through BOTH forms ,
the wrapper 's distance WALKS the non-sized range ) ; ( e ) the
constexpr pins ( both forms round-trip INSIDE the constexpr
evaluation , the vector never escapes it ) . THE GATES : the strict
clang-19 aggregate 0 warnings / 0 errors ; the battery 18/0 ; the
fuzz windows 0 inv2 fails ( the 40-iter author window + 4x100-iter
windows at seeds 2 / 3 / 11 / 171717 , ~8.6M checks total -- the only
fails the two documented kinds ) .

( 4 ) THE ALGO FLEET : the STALE 1-arg range_bijective_inv entry
re-cut ( it still documented the pre-6080d24 OOB contract -- " a
value >= sz writes out of bounds ( no guard ) " -- now the skip rule
+ the any-input-range domain + the wrapper 's double walk ) + the NEW
2-arg overload entry ( the explicit sz , the unclamped positions ,
the decoupled result size ) + the MCS entry 's history-tells scrubbed
-- the lint 0 issues over 801 entries .

( 5 ) THE STREAM-SHIFT RULE ( the appended-seat mechanics , measured )
: the campaign rng is ONE SHARED OBJECT across iterations -- 1 iter
answers the old checks + the seat 's own 7 ( 14,130 -> 14,137 ) , 2
iters re-deal every later board ( 34,143 vs 29,725 -- the fail SET
changes shape , 50 -> 23 s124 fails on this tree , the ai-converged
board at iteration 6 never drawn ) -- the appended-seat rule of the
44th 's notes confirmed empirically ; the known-kind analysis must
ride the KINDS , never the counts .

( 6 ) THE TOOL RIDER : the ASAN lane 's runtime restored on this /tmp
-wiped box ( the libclang-rt-19-dev deb from the apt.llvm.org pool ,
extracted into /tmp/clang19/root , the NEW lib/linux layout symlinked
into the lib/x86_64-pc-linux-gnu dir the linker wants -- lessons '
tool section carries the spell ) .

# SESSION_SUMMARY -- THE FORTY-FOURTH SESSION ( 2026-12-28 , fix branch )

the carry-over ask ( " do the remaining work and upstream merge " ) + the
author 's live ask batch ( seven .gitignore-marker commits with the
messages as the asks : the rework ask + the backup question + the
generic-perf ask + the LT worst-case ask + the warnings ask + the cache
ask + the decay-pattern audit ask ) :

( 1 ) THE UPSTREAM MERGE : the author batch ( c21dd28 the main copy +
b064044 the opt-library backup commit + the 3-commit ssa_linear_analysis
CRTP rework + the ask commits ) merged as 403a90d -- HIS side
ssa_linear_analysis.hpp ( his base verified the byte-identical fix copy
BEFORE the merge : the 760-line identity , so his restructure lost none
of our work ) , OUR side the semicolor depth_cap fix + the 43rd docs (
his b064044 copies predate the round ) , the .gitignore union . The
conflict set : exactly six files , everything else already identical .

( 2 ) THE " SEE IF THIS CAN WORK " ANSWER : YES -- after the five named
draft fixes in his own style : crtp () 's missing return ( one line ) ;
the result_t two-arg shape reworked to the self-CRTP single-arg form (
def_linear_analysis_result_t<version_v> : generic_t<result_t<v> , v> --
the 10 consumer sites keep their def_linear_analysis_result_t<version_v>
spelling ) + the def_t alias re-exposed ( the template-arg lookup cure ) ;
the missing semicolon after the struct ; THE HIDDEN-COPY find ( the
author 's own live question : " is that cache effect , or is the binary
secretly copyful " -- SECRETLY COPYFUL : the rework 's own view lambdas
returned get_dependants_base ( def ) with the plain auto deduction --
WHICH DECAYS THE ROW REFERENCE into a per-access std::vector copy -- the
gdb catch ( the vector copy-ctor breakpoint on the cone-direct probe )
named the site + the caller -- the cone 's direct face measured
474,000 ns/def @1e6 , the hidden quadratic ; the one-token -> decltype (
auto ) cure on both lambdas -- the probe 50x faster after , 0 warnings )
; the warnings 0 ( the two lattice shadow renames + the relax_allows
uint8_t cast + the two dominator-index begin ( ) -plus-difference forms
-- the strict set over both the see-gate TU and the perf TU : 0 warnings
/ 0 errors ) . THE GATES : the battery 18/0 + the minijz gate 0 + the
optz gate 0 + the see-gate differential PASS .

( 3 ) THE FUZZED ANSWER : s129_generic_crtp_family.hpp -- the generic
CRTP seat : the zero-copy adapter riding def_linear_analysis_generic_t
over the user 's own rows/users ( the words differential : direct ==
sweep == oracle on every draw + the direct oracle + the fixpoint no-op
valves + the zero-copy wiring witness ) , the self-CRTP result faces (
make_base 's two CSR copies vs the mirror rows , the def_t identity ,
node_count / node_index_range / the spans / the depths / get_def_alias )
, the crtp routing through both derivations . THE SEAT 's OWN TWO TRAPS
( lessons.md ) : THE CRTP LYING-CAST ( the first draft derived over
draft_t -- the machinery routed to the result 's members through the
lying cast , a SEGV -- the base must ride the DERIVED itself ) + THE
DEPTH MIRROR ( the post-pass arena 's section 0 holds the DEPTHS , not
the idoms -- the idom-walk check rides the s112 CHK oracle ) . THE
REPRO : the 5-seed battery / 0 fails .

( 4 ) THE DOCED ANSWER : the algo.json fleet through --algo-bulk ( 67
entries : the 58 re-anchors + the generic umbrella
def_linear_analysis_generic_t + make_base + crtp + the base routes +
node_count + node_index_range + the two umbrella updates ) -- the lint
0 issues over 800 entries .

( 5 ) THE GENERIC-PERF + CACHE + LT ANSWERS ( the measured riders on
linear_analysis_perf.hpp ) : THE DIRECT-GENERIC A/B over the four
families at 1e3..1e6 ( the 1e7 + 1e8 rungs extrapolated -- the box 's
OOM ceiling , the oracle never past 32k per the N^2 ask ) : POST the
decltype ( auto ) cure the direct path SAVES on every family -- mixed
5.7-53.8 % , chain ~32-33 % , cone ~35 % ( 98.2 vs 151.3 ns/def @1e6 ) ,
cyclic ~29 % -- the two CSR copies + the inverse the result path pays
inside make_base eliminated , the words identical ( the s129
differential ) . THE CACHE DISCIPLINE ( the L1->L2->L3 ask ) : the
warm pre-touch vs the plain ~0-2 % delta ( the copies dominated , not
the cache ) + the working-set bytes column ( the cliff shown as bytes ,
not eaten into the exponent ) . THE LT WORST-CASE HUNT ( the dominator
kernel alone over the crafted adversarial families -- the triangle
sling , the braid , the root comb , 1e3..1e6 ) : every family
effectively LINEAR ( the sustained expos 1.00-1.03 ; the sporadic
blips the noise ) -- the honest verdict : the theoretical simple-LT
worst case IS Theta ( n log n ) ( path compression without
union-by-rank ) but the log gap at n <= 1e6 is <= 6.9 % , under the box
's own measured thermal noise -- the worst-case witness UNMEASURABLE
below ~1e9 on this box . THE SANITY RIDER : make == make_oracle PASS on
all four families .

( 6 ) THE SEMICOLOR CAPPED-DROP FIX ( THE 43RD 's LATE-ABORT TAIL
CLOSED ) : the gdb + addr2line catch on the current-tree campaign
localized the abort to color_graph_sdp_events ' compaction (
semicolor.hpp:1262 -- remap [ vals [ i ] ] with vals [ i ] == uintlen_t (
-1 ) ) ; the minimal repro sweep ( 32,000 boards , the n=2..9 x the
seed range ) caught the trigger at n=3 seed=3 -- the board with the
self-loop row -- the odd-cycle recursion re-entering with the whole set
( the self-loop puts v in its own Nv ) , 24 levels to the depth cap ,
the capped branch DROPPING the set uncolored ( the 43rd 's cap guard
stopped the stack overflow but left the drop ) -- the -1 sentinel
surviving to the compaction 's remap -- the OOB abort . THE FIX ( in
the style , the safety-net branch ) : the capped branch paints
one-per-color . THE VERIFICATION : the one-board repro legal + the
32,000-board sweep CLEAN + the 100-iteration campaign on the fixed tree
COMPLETES ( the first full-length clean run -- no abort ) .

( 7 ) THE DECAY-PATTERN AUDIT ( the 77e94ac ask : " look in the
codebase for such a pattern ? to copy while we ment deltype auto " ) :
the audit script over every views::transform lambda in the lib headers (
65 sites ) -- the flagged candidates vetted by return type : ALL the
rest return subranges / spans / scalars ( the cheap value semantics --
the decay harmless ) ; the ONLY heap-row decay instances were the
rework 's own two get_*_base lambdas -- already cured . NO further
instances .

( 8 ) THE NEW OPEN TAIL ( the 45th 's ) : the fixed campaign 's 100
iterations : 1,739,308 checks , 58 fails -- ALL the one kind
s124-destroy-semantics-values ( the destruct-semantics interpreter vs
the SSA evaluation 's values mismatch on the later iterations ' boards
-- the s129 append 's stream shift exposed new boards , the appended-
seat rule says the shift is expected -- but the FAILS need their own gdb
pass : a real miscompile-shaped find or the seat 's own mirror bug ) .
THE MCS RULING still rides the author 's call ( the s126 banner ) .
THE BACKUP ANSWER ( the fa578a8 ask ) : the 43rd round lives in my git
( commit 2869677 + 0d5b8ce , the 251-commit fix history intact , the
String_0d5b8ce_backup.zip in download/ ) .
