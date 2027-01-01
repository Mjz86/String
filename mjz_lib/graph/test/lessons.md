
THE EDGE-PAYLOAD SEMANTIC-SHIFT TRAP ( the 53rd session , the a0ca7fe rework ) : when a forest 's edge payload CHANGES MEANING ( the use_lists events forest carried IDENTITY ORDINALS as edge contents -- the a0ca7fe mapping carries BLOCK IDS ) , every caller that walked the row CONTENTS as ordinals breaks SILENTLY -- the shapes r identical ( the same CSR , the same counts ) so it compiles + mostly runs , but run_constant_propagation 's run_block fed block ids to a run_event that expected ordinals : wrong events , k-times repeats , + a bogus in-block index that finally crashed the assertions lane . THE RULE : a forest row 's POSITIONS r its stable identity ( the ordinals = get_node_index_range ( block ) or ordinal - begin_of_node ( block ) ) , the CONTENTS r payload -- never walk contents where positions r meant , + when re-pointing a caller to a new forest ASK which of the two the old code actually read ( the old get_toes_of ( block ) looked like a positions walk but WAS a contents walk that only worked because the contents WERE the positions -- the identity payload , the exact thing the author called useless ) .

THE CONST-JOIN-VIEW TRAP ( the 52nd session , the 0bb6c10 + a4547eb rulings ) : passing a nested lazy view ( a join over transform views -- the ssa_phi_info key streams ) into a const auto & param makes the kernel 's begin ( r ) ask the WHOLE chain for CONST-ITERABILITY -- libstdc++ 's join_view only models range as const when every layer under it opts in , and a deep nest multiplies the chances one layer refuses ( ours did : the constraints-not-satisfied wall at the first double iteration , the inv kernel 's count pass + fill pass ) . the first workaround ( materializing the rows into a std::vector<std::vector<uintlen_t>> ) worked but broke the author ' s no-vector-of-vectors rule . THE CURE ( his ruling ) : auto && on every range / callback param -- the mutable binding takes the non-const begin ( ) path , no const-iterability is ever asked of the chain , the views stream through BOTH passes lazily ( auto&& is strictly more permissive : everything a const auto & accepted still binds , mutable args keep their mutability ) . the lib-wide sweep : 154 params across 35 headers . THE SIDE RULE : the two passes r never the problem ( views r re-iterable -- begin ( ) again starts fresh , nothing is consumed ) ; the element for-loops + the local row bindings stay const ( his own ssa_events.hpp keeps [ & ] ( const auto &event ) ) .

THE TRUNCATED-SWEEP TRAP ( the 51st session , the engine-caller miss ) : the caller sweep ran the RIGHT grep ( every use_lists symbol , the whole lib ) but piped it through tail -25 -- the output cap silently ate the REAL consumers ( opt/bits.hpp + opt/ssa_opt.hpp , the two engines the whole kernel exists for ) and the session shipped a caller update for the seats + the demo alone . the first full build caught it ( 311 errors -- the engines read the dead members ) . THE RULE : a caller sweep for an API rework is NEVER done until grep -c says the count is fully seen -- pipe to a FILE or wc first , display the tail only after the count is known ; better : grep -rln ( the file list is short , nothing to truncate ) .

THE COARSE-BATCH MATH ( the 51st session , the 0e3ee71 + 98efa7b rulings ) : the per-target lib reparse is the fleet tax -- the author measured it ( 118 targets x ~1GB ran an HOUR where the 8GB monolith ran 20min ) . the strategic fit : one TU per NATURAL GROUP ( the seats ~3 chunks of 52 , the users root , each comp , the suites in 4s , the knob-locked test_users ) = ~23 targets , the heavies SERIALIZED behind each other ( add_dependencies chain -- -j2 never pairs two heavies ) . measured on the 7GB no-swap box : the full clean build 565s at -j2 ( the 156-seat single-TU variant peaked 6.8GB -- the seat split into 3 brought each seat TU under ~2GB , the author ' s half-the-memory objective ) . the -g note for the one-TU door : his 9.6GB monolith peak carried -g ; the DWARF of a whole-world TU is a large fraction of the peak + the artifact -- -g1 ( line tables only ) keeps the backtraces at a fraction of the cost .

THE ONE-TU INSTANTIATION WALL ( the 50th session , the libtest driver verification ) : a whole-world TU with an EMPTY main parses in ~85 s ( the 49th 's pch probe ) -- the same TU whose main CALLS the battery + the fuzz + the users instantiates every template in the lib and dies by the OOM killer at -O2 , -O1 AND -O0 -g on the 7-GB no-swap box ( the author 's swap-backed box carries -O2 -g to a 162-MB binary -- his words : O3 = infinitely slower on swap , O2 the sweet spot ) . THE MEMORY IS THE INSTANTIATION , not the parse . the no-swap box 's fit : -O0 without -g ( the DWARF of the whole world is a large fraction of the peak ) -- and the SPLIT doors ( the cmake per-suite / batched fleet ) r the real no-swap lane . the one-TU door rides the swap-backed boxes .

THE CLANG-ONLY FLAGS ( the 50th session , the driver command translation ) : -fconstexpr-steps has NO g++ spelling ( g++ rides -fconstexpr-ops-limit , and the repo 's g++ gates never needed it -- the default ops limit carried every pin ) ; -ferror-limit is clang ( g++ : -fmax-errors ) ; -fprebuilt-module-path is a no-op for the include-style driver . the warning list + -std=c++2a + -march=native translate verbatim .

THE RAW-SHELL GREP VIOLATION ( the 49th session , the author 's dd96ef2 call-out : " you ran grep without the cmd.py wrapping , awnsr meeee ????? " ) : the session 's early exploration ( the file surveys , the signature greps , the finds ) rode the LLM 's raw shell directly -- straight past the EVERY-COMMAND-RIDES-cmd.py mandate ( IMPORTANT.md 's own words : a missing capability means EXTEND the wrapper , never route around it ) . the wrapper has had the seats all along ( --run , --grep , --bg ) . THE RULE ( already the standing one -- this entry is the scar ) : every shell command rides the wrapper ; the native file read/edit tools are the only exempt lane ; the ledger + the chat answer the call-out same-session .

THE WHOLE-WORLD PCH TRAP ( the 49th session , the 1b49d0d " include it in the PCHs " reading ) : precompiling the TEST AGGREGATE too ( graph/test/alllib.hpp inside the pch ) makes every rider TU pay the whole world 's AST on top of its own instantiation -- measured on the 7-GB box : the heavy suites peaked 4.3 GB resident , the -j2 fleet crawled ~5 min per target pair . the LIB-ONLY pch ( import_std_ + graph/alllib + opt/alllib -- the graph lib 's own three faces ) is the right split : 320 MB , 11 s to build , ~5-10 s per rider TU . the wrapper TUs parse only their own ( small ) file on top .

THE -O0 COMDAT FLOOD ( the 49th session ) : cmake with NO build type compiles at -O0 -- and g++ at -O0 emits EVERY inline function as its own weak COMDAT section : 65 MB per OBJECT ( even an empty TU ! ) , ~60k sections , ~50 GB for the 452-target fleet . at -O2 ( no NDEBUG -- the debug lanes are macro-driven , not assert-driven ) : 150 KB objects , 100-200 KB binaries . any multi-target cmake here owes an explicit -O .

THE MONOLITH 'S TRANSITIVE-USINGS DEBT ( the 49th session , the s19 + s82 finds ) : a seat file calling an opt_ns kernel unqualified compiled ONLY because the monolith 's earlier includes hoisted the name -- the per-TU split ( the 1b49d0d ask ) surfaces every such latent call as a hard error . the cure is the one-line qualification ( mjz::graph_ns::opt_ns:: ) , and the -k ( keep-going ) fleet pass surfaces them ALL in one sweep instead of one per build death .
# lessons.md -- the uncommon pitfalls and lessons ( the 2026-12-12 split : the FREQUENT traps stay in IMPORTANT.md , the stories live here )

the shape : one entry per trap , the same caps-title + round-tag +
body form as IMPORTANT.md 's list -- these are the UNCOMMON ones ( a
trap that repeats gets PROMOTED back to IMPORTANT.md ) . the entries
below moved from IMPORTANT.md verbatim when the author asked for the
concise frequent-only list ( the 3695ba4 / 49562b0 / 3ad56a5 asks ) .

the list 's shape : one entry per trap , newest at the top ; the CAPS
title names the trap , the round tag names the session that hit it ,
the body is the trap and the rule ( what to do next time ) . entries
are never removed -- a trap 's value is its story , not its summary .

THE SPLIT-BATTERY-ON-SIGNATURE-BREAK RULE ( the 47th session , the
author 's :( catch ) : a LIBRARY SIGNATURE BREAK ( the 6th callback )
was gated only by the campaign TU + the destruct suite -- both green
-- while NINE direct callers lived outside them : csr_transform_test
( 4 sites , the battery ) , scc_order_probe ( 1 , the battery ) ,
usage_lowering ( 1 , the graph_users suite ) , usage_ssa ( 4 , the ux
usages ) . the author 's own aggregate compile caught it ( " did u not
actually test :( " ) . THE RULE : any change to a function SIGNATURE
owes the FULL split battery + the users suite + the ux suite BEFORE
the commit -- a grep of every direct caller ( the name , the whole
tree ) is the 30-second preflight the aggregate used to do for free ;
the aggregate TU OOMs this box , the split sweep IS the aggregate .

THE WAY-OUT POSITION FACT ( the 47th session , the temp-elision round )
: the dst-uniqueness ( the lib 's own debug assert -- each location
written by at most one pair ) forces every >= 2 scc of the assignment
graph to be EXACTLY A SIMPLE CYCLE -- one in-edge per member -- and in
the scc row order ( the dfs visit order ) each member 's ONE in-cycle
edge writes the NEXT ROW MEMBER ( wrapping ) . THAT is why the head
rotation is sound ( a rotation preserves the chain 's relative order )
and why the way-out test needs NO side table : the internal edge is
recognized POSITIONALLY ( the member at row position k skips the
candidate whose dest == rcycle [ ( k + 1 ) % count ] ) . THE TRAP THE
AUTHOR 'S 1f6f1af DRAFT HIT : indexing the expected internal dst by
the CANDIDATE counter ( next_i per edge ) instead of the MEMBER 's row
position -- a pure swap { a <- b , b <- a } drew a FALSE elision ( the
internal edge accepted as the way-out , the value lost , 2 moves for
a swap that needs 3 ) . THE RULE : the way-out check rides the member
' s position in the row ( fixed per member ) , never the candidate
counter ; and the 500k-board differential ( the naive parallel model
+ the move-count law ) is the gate -- the misalignment drew 1 mismatch
in 200k boards on the FIRST run .

THE VEXING-PARSE PAIR ( the 47th session , the battery arm ) :
` std::vector < T > v ( size_t ( n ) ) ; ` declares a FUNCTION when the
parser can read the parenthesized cast as a parameter declaration ( T
( name ) is a legal parameter form ) -- and the naive brace cure
` v { size_t ( n ) } ` is the INITIALIZER-LIST trap for vector ( ONE
element holding the value n , not n elements -- the bounds lane
aborts at v [ 1 ] ) . THE SPELL : the double-paren form
` std::vector < T > v ( ( size_t ( n ) ) ) ; ` . THE RULE : a
single-argument sized vector declaration ALWAYS earns the extra parens
.

THE SEED-DECODE REPRODUCTION SPELL ( the 45th session , the 4-failure
inspection ) : a FUZZ FAIL line carries the PER-ITERATION seed ( st.seed
= campaign_seed * 1000003 + i , the house derivation ) -- the reported
seed itself names its campaign : solve ( seed - i ) % 1000003 == 0 over
i < iters , the quotient IS the campaign seed , the remainder the
iteration index . the author 's three seeds decoded to ONE campaign (
2078217661088 : iteration 6 the ai-converged pair , iteration 36 the
s124 kind ) , the 40-iter window reproduced the report bit-for-bit .
THE RULE : before hunting a reported failure , DECODE the seed -- a
reproducible one-window answer beats a blind rerun ; and the report 's
counts r the TREE 's ( the stream shifts under every seat append -- the
KINDS stay , the counts do not ) .

THE WIN SLEEP TRAP ( the 46th session , the ring-halt fix ) : a
sub-millisecond ` std::this_thread::sleep_for ` rounds UP to the coarse
timer tick on win11 ( ~15.6 ms unless timeBeginPeriod ran ) -- a 20-us
poll nap costs a FULL TICK , the sleep-poll loops crawl at a few
hundred units a second with ZERO cpu load ( the author 's " my win PC
just waits here idel no load " -- the ring halt , everything naps ,
nothing spins ) . THE CURE : the backoff ladder -- the first misses
YIELD ( the scheduler , never the timer ; the peer runs NOW ) , only
the starved tail rides a coarse 1 ms sleep . THE SECOND TRAP THE
REWRITE EXPOSED : removing the pacing sleep let try_push FAIL -- and a
redraw after a failed push EATS a sequence value the drain-side oracle
never sees ( the echo lockstep broke at exactly the first clamp :
33,723 of 262,144 ) -- one draw per PUSHED byte , retry the SAME value
until it lands .

THE CAP-CUT TAIL ARTIFACT ( the 46th session , the s124 gdb pass ) :
make_path records the FINAL out edge ( the step cap cuts the walk --
the target block is never pushed ) , so a destructed walk that applies
EVERY out edge 's copies writes the phi slots of the UNRECORDED
continuation while eval_ssa assigns phis only at RECORDED entries --
the final phi-slot values diverge ( destructed = the last edge 's
operand values , ssa = the last recorded entry 's ) . the battery never
saw it ( it compares only the source locations -- the last edge 's
copies write phi slots + temps only ) ; the s124 seat 's widened span
exposed it . THE LIB IS CORRECT -- the SSA eval at the unrecorded
entry would produce exactly the destructed values . THE RULE : a
destructed walker applies the copy program only for edges whose target
is a RECORDED block ( ` i + 1 == blocks.size ( ) ` skips the tail ) .

THE CROSS-ITERATION STREAM SHIFT ( the 45th session , the appended-seat
mechanics measured ) : the campaign 's mt19937_64 is ONE SHARED OBJECT
-- fuzz_iteration draws it straight through , no per-iteration re-seed
-- so a seat APPENDED at the end changes every LATER ITERATION 's boards
( " the stream stays put " is about the seat ORDER , never the later
draws ) . the measured proof : 1 iter = the old checks + the seat 's
own 7 ; 2 iters re-deal everything after ( 34,143 vs 29,725 checks ,
the fail set 50 -> 23 , the ai-converged board at iteration 6 never
drawn ) . THE RULE : comparing fail COUNTS across tree states is
meaningless -- compare the KINDS ( a documented kind stays documented ;
a NEW kind on an appended tree is the only real signal ) ; a pinned
reproduction rides the tree it was reported on .

THE ASAN-RUNTIME / TMP-WIPE SPELL ( the 45th session , the tool lane )
: the /tmp wipe takes the clang ASAN runtimes with it ( the lib dir
under /tmp/clang19/root .../clang/19/lib is GONE , the linker 's
cannot-find libclang_rt.asan ) . the deb : libclang-rt-19-dev_<the
SAME version string as the clang lane>_amd64.deb from the apt.llvm.org
bookworm pool , dpkg-deb -x into /tmp/clang19/root -- BUT the deb 's
layout is lib/clang/19/lib/LINUX now , the linker wants
lib/x86_64-pc-linux-gnu : the four symlinks ( asan / asan_cxx /
asan_static / asan-preinit ) bridge it . gcc 's own -fsanitize=address
works out of the box but its aggregate TU OOMs the small box AND gcc
refuses clang 's -fexperimental-library / -ferror-limit ( -fmax-errors
is the gcc spelling ) . THE RULE : after a box reset , probe the ASAN
link on a 3-line TU BEFORE launching the 5-minute aggregate build .

THE CRTP LYING-CAST TRAP ( the 44th session , the generic-rework round )
: deriving from def_linear_analysis_generic_t<ANY_TYPE> makes the base
cast ` this ` to THAT type -- a user adapter that rides the base over
the RESULT type ( a " convenient " alias ) routes every machinery call
to the result 's members THROUGH A LYING CAST -- the adapter never
carried them , the reads land at garbage offsets ( the s129 seat 's
first draft SEGV'd exactly there , the frame chain : get_dependants_base
-> the result 's empty traversal rows ) . THE RULE : the CRTP base rides
the DERIVED ITSELF ( s129_direct_t : generic_t<s129_direct_t , v> ) --
the self-type is not a style choice , it is the only cast that tells the
truth ; a " generic home " alias is fine for TYPE comparisons , never
for a base clause .


THE STALE-BINARY HUNT TRAP ( the 44th session , the same round ) : a
/ tmp fuzz binary predates the LAST commit 's fixes -- the gdb hunt on
it catches the ALREADY-FIXED bug ( the semicolor depth_cap stack
overflow , s116 , 25+ recursive color_set_ frames -- the fix already in
the tree ) and answers nothing about the open tail . THE RULE : the
abort hunt rides a binary built from the CURRENT tree -- the mtime vs
the commit sha first ; a stale binary 's catch is a CONFIRMATION of
the recorded fix , never the open tail 's identity .

THE AUTHOR-REFINEMENT REGRESSION TRAP ( the 42nd session , the pull-and-do
batch ) : " i refined everything " from the author does NOT mean
tested -- his sz-hoist in update_all_copy_targets ( the ` const sz =
... node_count ( ) ` moved ABOVE the make_inv assignment -- the
first-pass forest still DEFAULT-EMPTY there ) OOB'd EVERY first make ,
the DEBUG+BOUNDS fuzz caught it in one 300-iter run , and his own
gates had never run on it . THE RULE : a merged author refinement
gets the same build-gate + fuzz ride the local work gets , BEFORE any
new work rides on top of it ; the merge commit is not the finish line
-- the gate is . ( the same batch 's empty .gitignore commits were
pure asks : the IMPORTANT.md format-section rider + the subagent
division hint . )

THE JSON-CATALOG MIGRATION SHAPE ( the 42nd session , the algo.json
round ) : a 600-entry prose catalog converts in THREE stages -- the
DETERMINISTIC parse ( the #### sections -> structured entries , the
field regex must handle the compressed single-bullet entries and the
multi-name family headings or whole entries drop silently ) , the
REGEX scrub ( the sha + attribution + session-ordinal parentheticals
-- " round " and " rounds " stay : they r ALGORITHMIC words , the
scrub must not eat them ) , and the FLEET pass ( 21 seats x ~28
entries , each agent RE-READING the live headers -- the catalog 's
line anchors had drifted ~everywhere , several file fields pointed
at umbrella headers after the author 's splits , the stale prose
contradicted the code in a dozen places ) . THE QUALITY SEAT : the
lint ( --algo-check ) holds the no-history discipline mechanically (
the hex-sha pattern must demand a DIGIT inside the 7 chars -- "
feedback" and the 0xdeadbeef / 0x7fffffffffffffff sentinels are all
hex letters and false-fire it ) ; the duplicated names ( the family
twins documented per file ) answer the NAME@file disambiguator .
THE WRAPPER RULE THAT FOLLOWED : once every edit rides the --algo-*
seats , the raw file never opens -- the seats become the only door ,
the lint the only judge .

THE UPSTREAM-DRAFT DUTY ( the 41st session , the edeb2af + adbb745
batch ) : an upstream arrival that carries CODE is an UNTESTED DRAFT ,
not a working integration -- the author 's from_entry_pred draft
carried THREE bugs it could never have survived ( ` return idoms ; ` in
a void body with no such name , a pred-slot guard ALWAYS TRUE inside
the iota -- one-past-the-row read , and a garbage-skip ` continue `
WITHOUT the cursor advance -- a do-while ( true ) LIVE-LOCK at the
first -1 slot of the virtual root 's own row ) , and the .gitignore-only
commits in the same batch are ASKS , not done work . THE RULE : every
draft arrival gets the compile-proof FIRST ( a probe TU that
instantiates the chain -- the typos + the concept failures surface
before any wiring ) , then the differential ( the pred face vs the
range family + the oracle ) , and only then the rewire ; the
message-only commits ride the ask list the same as the prose ones .

THE RETURNED-VECTOR CAPACITY TRAP ( the 41st session , the sweep 's own
pre-reserve find ) : a member buffer that gets its content from a
returned vector ( ` member = f ( ... ) ` ) inherits the CALLEE 's
capacity , not the member 's history -- the old pre-pass assigned the
impl 's idoms vector ( capacity ~ n ) into dominance_data , so the
sweep 's ~5n bump arena REALLOCATED ON EVERY CALL ( 8 MB alloc + copy
@1e6 , every sweep ) while the code LOOKED buffer-reused . THE RULE :
a reused arena buffer needs the reserve ON THE OWNER ( before the
resize ) + the clear-and-append pattern on the callee ( the clear keeps
the capacity , the kernel 's own arena reserve rides it ) -- the
before/after on the cyclic family : the sweep 85.6 -> 55.5 ns/def ,
the full make 242.7 -> 154.0 .

THE INSTANTIATION-COUNTING TRAP ( the 40th session , the pattern seat 's
own find ) : the coverage metric bills EVERY new callback shape its own
counter set -- a seat that lands three different cb_t 's + three lambdas
against one template DILUTES the file 's percentage ( ai.hpp went 61 %
under four partial closures , the aggregate dipped to 95.05 ) even though
the targeted arms lit . THE RULE : ONE closure type per family -- the
shapes ride the mode member / the shared counter through the SAME
instantiation -- the union of the arms lights one counter set , the
percentage climbs ( the restructure : 95.58 % , ai 92.25 ) .

THE SHELL-PRINTF FOLD ( the 40th session , the probe 's own trap ) : a
C probe source written through the SHELL 's ` printf ' gets its format
specifiers EATEN ( each %2d / %u substitutes a literal 0 -- the
generated C source prints constants , the probe answers nothing ) . THE
RULE : generate probe sources through a quoted heredoc ( ` cat > f <<
'EOF' ` ) , never the shell printf -- the bracket-family pitfall 's
own cousin .

THE PATTERN-SEAT CURE ( the 40th session , the 5ebe903 pattern-fuzz round
) : a dark map 's worst files share ONE disease -- the random corpus
draws the happy path ( acyclic preds , narrowing-only transfers ,
widen_at all-zero , callbacks that always answer false , state-space
members the protocol never walks ) so whole arms sit dark : the ai
WIDENING arms ( the grow-sides , the give-up , the narrowing ) , the
deps NEVER-CALLED faces ( refresh_dependency_triggers /
refresh_dependency_defuse at 0x calls ) , the toposort EARLY-EXIT event
arms ( the dummy closures answer false forever ) . THE RULE : when the
map names a class , feed the shape DIRECTLY ( the loop-carried growing
transfer + the widen point ; the deliberate state-machine walk ; the
k-th event early exit ) -- the pattern seat is cheap ( the shapes are
one-screen ) and the differential rides the same definition-oracle the
random seat uses .

THE DAG-BIAS IN THE PERF FAMILIES ( the 40th session , the 9085ecc rider
) : the perf seat 's three families were all DAGs -- the honest answer
to " SSA defs are not always DAGs " is NO , the dags-only diet
understates nothing asymptotic but hides TWO facts : the CYCLIC ladder
runs CHEAPER than the mixed DAG family ( the impure-entry COUNT drives
the dominator kernel 's cost -- 1 entry vs the 5 % count , 242.7 vs
738.7 ns/def for the full make ) , and the oracle 's once-worklist
TERMINATES on the cycles ( the self-adapting find holds , 115-123
ns/def LINEAR ) . THE RULE : every perf family claim gets its cyclic
twin -- the sanity rider ( make == make_oracle ) rides the cyclic draws
same-session .

THE REPRODUCIBLE MEASUREMENT ( the 40th session , the f0e7958 second
installment ) : the gcov methodology ( the -O0 --coverage corpus TU ,
two 200-iteration windows , seeds 424242 + 31337 , gcov -f -b , the
line-instance counting over the lib proper only -- the missed =
##### plus the 0-count lines , the '-' rows never counted ) reproduces
the recorded numbers EXACTLY ( 95.46 % of 27,203 , 30 files at 100 % ,
the same twelve worst files ) -- the successor can re-cut the map at
any time with the same spell , the numbers r comparable across rounds .


THE STALE PIN vs THE AUTHOR 'S MERGED CONTRACT ( the % - of - defs round , 2026-12-27 -- the f0e7958 coverage run 's own catch ) . THE TRAP : the 38th 's s103 fuzz seat pinned the motivating mul-demotion ( a mul-like def whose args were all nonconst at the probe , one turned constlike by the fold -- the word must sit affine ) -- written BEFORE the author 's 5529d91 options-mask rider merged ; the pin fired on ANY non-affine word , and the merged tree 's aggregate drew the motivating shape whose word legitimately answers the UNINIT ( the const-with-impure-dependence terminal , the b3d4068 ruling -- the Jacobi oracle agreeing , the words differential clean ) : 12 fails / 200 draws on seed 424242 + 11 on 31337 , ALL one family , every other seat clean . THE CATCH PATH : the coverage measurement run ( the gcov corpus ) -- the fuzz aggregate 's own failure lines were the coverage round 's first product . THE FIX : the pin exempts the unreducible ( terminal ) words -- it fires only on LIVE non-affine words ( the demotion story is about poly -> mult , never about the honest conservative class ) . THE RULE : a pinned EXPECTATION written against a contract the author later tightens goes stale silently -- the gates r only as current as their last merge ; when a fuzz family fails after an upstream merge , read the FAILING EXPECTATION first ( the oracle differential clean = the kernel fine , the pin stale ) , and the aggregate at 200-iteration windows is the cheapest regression net a coverage round can buy .

THE ASSIGN-LEAF READ-BACK ( the % - of - defs round , 2026-12-27 -- the chat ask : " how much % of defs does B optimize " ) . THE TRAP : the phi-temps cure ( the 38th ) materialized the PHI leaf but the ASSIGN leaf carried the IDENTICAL exposure -- a print ( q ) whose q redirects to an OLD assign def reads the VAR at the read point ( the ` !inline_self ` leaf branch , ` e.name = s.var ` ) : a LIVE rebind of the var between the def 's home and the read makes the leaf follow the rebinding ( the original prints the OLD SSA value , the rebuild prints the NEW one -- LATENT in BOTH optz_compiler + agent_b : the standing fuzz windows draw <= 10 stmts with 5 vars and the shape needs a rebind KEPT LIVE by a later read + a redirect-read of the old def -- the 30..59-stmt big-program corpus hit it at 5 % of the draws , 0 of the 900 standing ones , the differential died at the late print sites ) . THE CATCH PATH : the metric seat 's own corpus ( the big-program generator ) + THE MINIMAL SHAPE ( ` c = input ( ) ; z = c + 2 ; q = z + 0 ; z = c * 5 ; print ( q ) ; print ( z ) ` -- the second print keeps the rebind LIVE , the first miscompiles -- the const rebind variant FOLDS AWAY and never shows it : the rebind must be non-const AND live ) . THE FIX ( both engines , the same shape ) : THE ASSIGN TEMPS -- the assign writes the DEF 's OWN digit temp ( ` < d > = < inlined body > ` , written exactly once -- the SSA-faithful rename , no leaf can ever follow a rebind ) + the phi CARRIERS keep the VAR write ( ` z = < d > ` -- the phi 's runtime carrier , the phi temps read the var at their home heads ) + every assign-live leaf reads the temp . THE PINS : the assign-leaf read-back seat on BOTH engines ( the gates TU 's twin pins ) + the 1111-program metric seat green . THE RULE : the 38th 's own ruling GENERALIZES -- " a read-back as a var is a lease , not a property -- it expires at the first rebind " -- and the lease applies to EVERY leaf family ( the phi leaf AND the assign leaf ) : SSA-faithful rebuilds want per-def temps at every leaf , the vars stay the phi 's runtime carrier alone ; a fuzz generator that never draws the shape is a green lie -- widen the stmt count until the rebind + the late read co-occur .

THE STRING_VIEW LEAF 's DANGLING TEMPORARY ( the % - of - defs round , 2026-12-27 -- the assign-temps first cut 's own ) . THE TRAP : ` expr_t :: name ` is a ` std::string_view ` -- the first cut of the assign-temps fix wrote ` e.name = std::to_string ( d ) ` : the temporary std::string dies at the END OF THE FULL EXPRESSION , the view dangles , the listing printed raw garbage bytes ( 0xe0 -- the freed SSO/heap bytes ) while the temps ' own var_names copies printed clean digits ( the compile-time ` opt.var_of ( dtemp ) ` registered a stable copy , the view alone dangled ) . THE FIX : the names ride a STABLE member ( ` std::vector<std::string> assign_temp_of ` -- the phi_temp_of pattern ) , filled at the emission , read by the view ; the same shape guards the carrier write 's ` c.rhs.name = dtemp ` . THE RULE : a string_view member is a BORROW -- never bind it to a temporary ( ` to_string ` , ` substr ` , the concatenations ) ; every synthesized name goes into an owning member FIRST ( the vector-of-strings family : temp_of + phi_temp_of + assign_temp_of ) and the view reads it ; a leaf that prints 0xe0/garbage in a rebuilt listing is the dangling-view signature , check the temporary-source assignment first .

THE PHI READ-BACK AFTER THE REBIND + THE STAMP CLOBBER ( the adf4f60 relax round , 2026-12-27 -- the " more of the optimizations " ask ) . THE TRAP ( two stacked finds , the fuzz 's own catch ) : ( 1 ) the parent 's rebuild read a SURVIVING phi back as the SOURCE VAR NAME -- sound only while the var is never rebound between the phi 's home and the read site ; the new loop + reassign fuzz idioms manufactured exactly the rebind ( the loop phi 's value captured into y , the var rebound five times after the loop -- the print followed the rebind , the differential died at site 0 , LATENT since the 36th : the old fuzz generator drew NO loops , the bug sat green ) ; ( 2 ) the fix 's first cut ( the phi temp captured at the phi 's home block 's head ) landed the temps in BLOCK 0 -- ` new_def ` stamps ` rec.block = cur_block ` and the phi pre-pass runs before the walk , so the careful ` r.block = b ` at the pre-pass was CLOBBERED to 0 for every phi ( the loop seat then froze the header values once at the entry : the cond read the temp 0 forever , the infinite loop ) . THE FIX : the home stamp rides the pre-pass itself ( ` w.cur_block = b ` before ` new_def ` ) + every surviving phi materializes its temp AT ITS HOME BLOCK 'S HEAD -- the assign reads the var BEFORE the home 's own ops rebind it , every later leaf reads the captured value . THE e51099b RULING ( the author 's own reply , " dont u obay the ' given an SSA phi-def with ( args , pred ) ' comment ? " ) : YES -- the phi 's arg slot per pred is the var 's REACHING VALUE at that pred 's exit ( the phi placement 's own contract ) , so the var at the home 's entry IS the taken pred 's arg -- the temp capture realizes the ( args , pred ) semantics exactly ; the carriers feed the var along every pred edge , the temp snapshots it per entry . THE RULE : a phi read-back as a var is a lease , not a property -- it expires at the first rebind ; materialize at the home 's head ( the incoming value , the phi 's own semantics ) , and distrust a block stamp that rides a mutator with its own cur-state ( the pre-pass must OWN the stamp it wants ) .

THE DELTA-0 EQUALITY FOLD ( the adf4f60 relax round , 2026-12-27 ) . THE TRAP : the offset-comparison port ( agent_b 's catalog ) folded ` lhs == rhs + delta ` per the delta table -- but the table was written for delta != 0 only ( the original fires only there ) ; the parent 's extension ADDED the delta == 0 case ( the identical-expression compare , two DISTINCT defs with the same linear form) and the eq/ne rows answered 0/1 -- BACKWARDS at delta 0 : identical expressions r EQUAL ( eq -> 1 , ne -> 0 ) , the table 's 0/1 answers the delta != 0 case . THE CATCH : the fuzz 's ` ( y + 43 ) == ( y + 43 ) ` print ( the identical-form generator case ) died at site 0 -- the original prints 1 , the optimized printed 0 . THE FIX : the whole family collapses to ONE rule -- the truth is THE SAME COMPARISON applied to ( delta vs 0 ) : lt -> delta < 0 , eq -> delta == 0 , ne -> delta != 0 , le / ge / gt likewise -- delta 0 falls out as the self-compare semantics ( exact always ) , delta != 0 rides the no-overflow domain ( the recorded caveat ) . THE RULE : when extending an identity table into a case the original refused , re-derive the FAMILY as one closed-form rule instead of splicing table rows -- the spliced rows carry the refuted case 's assumptions .

THE PACKED-BYTE SHIFT 's PROMOTION UB ( the lattice round , 2026-12-26 -- the upstream verification find ) . THE TRAP : the author 's packed lattices pack EIGHT def-bytes per uintlen_t -- " masks [ d / 8 ] |= joinee << ( ( d % 8 ) * 8 ) " -- and " joinee " is uint8_t : the integer promotions turn the shift into a 32-BIT INT shift , so every def at index 4..7 ( mod 8 ) ( the shifts >= 32 ) is UNDEFINED BEHAVIOR -- on x86 the count is masked to 5 bits , the bits land in a NEIGHBOR 's byte , and the sweep quietly answers wrong words ( the s101 pinned unreducible-arg-band-cut seat failed on EVERY seed , the sweep-vs-oracle differential lit up on ~half the random draws -- the small all-agree draws passed and hid it ) . THE FIND PATH : the minimal repro driver ( the pinned 5-node draw , make vs make_oracle side by side ) + the INSTRUMENTED REPLICA ( the sweep re-implemented as a free function with a raw-masks dump at every arrival / pop / query -- the byte at d0 flipped from 0 to 2 between the arrival read and the query read , naming the writer step ) . THE FIX : one token -- " uintlen_t ( joinee ) << ( ... ) " -- the 64-bit operand makes the shift well-defined for every byte lane ( it also kills the -Wsign-conversion warning that had been pointing at the same line all along ) . THE RULE : a packed-byte write MUST widen the operand BEFORE the shift -- the uint8_t lane value rides an int shift by default , and the >= 32 lanes r UB ; when a byte-packing kernel diverges only on SOME draws , dump the raw packed words FIRST ( the corruption shows at the byte lane ) ; a compiler warning on a hot line is the find knocking .

THE INTERRUPTED SESSION 's QUIET DEATH ( the 6ae7b91 round , 2026-12-26 -- the context-loss recovery ) . THE TRAP : the session dies mid-flight ( the LLM context window loss ) , the successor context picks the work up + pays it -- but WITHOUT the wrapper ( the native tools answer , the shell bypasses cmd.py ) + WITHOUT the finish ( the union delivery never lands ) ; the author 's forensic reads catch it from the outside : the extermly short cmd.log ( the commands never rode the protocol ) + the missing delivery.7z in download/ ( the session never ENDED -- the box 's only delivery vehicles r the backup zips + THE ONE delivery ) . THE FIX : the successor session owes the FULL protocol -- re-open with ` --setup ` , ride EVERY shell command through cmd.py ( the 4297ccc rider exempts the native file tools alone ) , + END with ` --finish ` ( the delivery ) ; the tells r now the gates : a short cmd.log or a missing delivery = the session is NOT done -- finish it before the next round . THE RULE : an interrupted session 's protocol is owed by its successor -- the work continuing is NOT the session continuing .

THE AUTO-BACKUP 's DETACHED CHANNEL ( the 4ea67a6 round , 2026-12-26 -- the d50141a " make commits preiodically " reframe ) . THE SEAT : the detached loop child ( its own session , the bg-lane spawn spell -- start_new_session , it survives the command that spawned it ) + THE SHARED FLAG FILE backup.cmd.session.context.json the ONLY channel : the pid + the interval ride it , the on/off IS its existence ( the *.session.context.json ignore glob catches it -- the per-session state lives in the session-context-json family , the author 's own " btw " ruling ) . THE MECHANICS : deleting the file stops the loop ( the watcher exits at its tick -- the author 's own mechanism ) ; every command re-checks the pid + silently relaunches a dead loop ( the /proc cmdline marker guards the recycled pid ) ; the newest-pid-wins exit heals a double spawn ; the interval rewrite re-times the running loop without a respawn . THE TRAPS : ( 1 ) the detached child NEVER writes cmd.log ( the dom 's log races -- the record lands auto_backup.log , gitignored like bg.log ) ; ( 2 ) the loop + a concurrent commit may zip the SAME sha in PAR -- the zip tmp rides the pid suffix or the two writers interleave one shared tmp name ; ( 3 ) the per-session scope : on at --setup ( the 1-min default ) , off at --finish ( BEFORE the union delivery -- a detached writer must never race the delivery ) -- the flag file survives a box reset ( the relaunch vehicle ) but the finish deletes it ( the session 's scope ) . THE RULE : the flag file is the protocol -- no other channel , no polling loop , no signal magic .

THE HEADLESS LANE FOR THE GUI TOOL ( the 3643e77 visual round , 2026-12-25 -- the WSL slideshow ask ) . THE TRAP : a GUI deliverable ( the sweep_show.py slideshow ) can not be RUN on the headless box -- the naive finish would ship a script whose model hangs ( the equal-depth LCA loop that never steps BOTH branches -- a textbook infinite while ) or whose layout throws ( the KeyError reading a kid 's slot before the post-order walk assigns it ) -- the author would meet the crash on HIS first WSL run . THE FIX : every GUI tool splits into the MODEL ( the draw + the dominance + the run -- pure , testable without a display ) , the RENDER ( the canvas calls ) , and TWO lanes : ` --selftest ` ( headless : 120 knob-grid draws , the mini-sweep words == the mini-eager words -- the equivalence check the md itself claims ) + the Xvfb smoke ( ` Xvfb :97 ` + ` timeout 8 python3 tool.py ` -- rc 124 = the mainloop LIVED the whole window with zero stderr = the GUI constructed + drew + idled ; xvfb-run needs xauth -- the manual Xvfb does not ) . THE RULE : a GUI deliverable without a headless lane is UNVERIFIED -- split the model out , selftest the equivalence , Xvfb-smoke the mainloop , and only then call it a tool .

THE LATENT-OOB RESURRECTION ( the 3dfa1cc pair round , 2026-12-25 -- the rider 's new-functions ask ) . THE TRAP : the judge TU died mid-fact-print ( ` wordmine : the H4 lands scale @3 ... terminate ... std::length_error : cannot create std::vector larger than max_size ( ) ` ) -- the buffered stdout made the abort LOOK like the H4 seat 's fault ; the gdb --batch spell ( run + bt ) pointed at the TRUE site : ` agent_b_staircase_ ( m=18446744073709551615 ) ` -- the WORDMINE frame renderer 's ` frame <= 10 ? agent_b_mine_digs_ [ frame ] : 24 ` reading a TEN-slot array at index 10 , a latent slip from the project 's own landing ( b1fcc20 ) that sat GREEN for sessions : the OOB constexpr read happened to answer a benign value in those builds , this rebuild 's rodata layout handed it uintlen_t ( -1 ) -> the giant vector -> the abort . THE FIX : the one-character `[ frame < 10 ]` ( the ten digs r the frames 0..9 , the 24 cap the 10/11 pair ) . THE RULE : an out-of-bounds read on a constexpr array is UB that flips with every build -- a green gate is not an acquittal for an indexing slip ; on a mid-print abort , distrust the printed line ( the buffer lies ) , take the backtrace FIRST .

THE AUTO-MERGE RESURRECTING THE DELETED ( the 3dfa1cc pair round , 2026-12-25 -- the pull of the author 's rework ) . THE TRAP : the rider ( 3dfa1cc ) carried the author 's OWN rework of the session 's just-committed file set ( the session 's backup zip recovered from downloads + his " somthing better " on top -- the trees near-identical , the same content landed through BOTH sides of the merge ) , and the ort strategy AUTO-MERGED the one file the author had DELIBERATELY trimmed ( csr.hpp ) : the session 's spanned-family lines ( deleted in the author 's tree ) came back as " the other side 's additions " -- 193 lines of retired code resurrected next to the replacement pair , compiling fine ( the twins + the pair coexist ) so nothing failed , the tree just silently carried both mechanisms . THE FIND : the post-merge ` git diff origin/fix HEAD --stat ` ( the subsumption check : the author 's tree ⊇ the session 's work iff the diff is exactly the author 's deltas ) -- the 193-line csr.hpp surplus named the resurrection . THE FIX : the manual alignment ( the sed splice of the family block ) until the diff vs origin/fix = exactly the four draft-slip fixes . THE RULE : after ANY auto-merge with a rider that reworks the session 's own files , diff the merge result against the RIDER 's tree before trusting it -- " the merge succeeded " is not " the merge agreed " , and a compiling double-mechanism is the quietest wrong there is .


THE UNKILLABLE PERF CELL ( the 45a4dda validation round , 2026-12-25 -- the perf-magnitude ask ) . THE TRAP ( hit TWICE : the full 8-family --run ate the whole 600s tool window with zero output back , then again at the loops family ) : a perf bill across node-count magnitudes runs cells that are ONE library call -- there is NO mid-call abort , so a single runaway cell ( the levels face at n=1e6 on the pair-loops family , the eager closure blowups on the random pools ) spins for minutes-hours and the tool kill takes EVERYTHING with it -- the --run block prints only at exit , so the whole run 's data dies unprinted ( the --out file loses the block-buffered tail too ) . THE FIX : ( 1 ) THE FORK-GUARDED CELL -- fork ( ) per big cell : the child runs the join ( the COW copy of the prepared base , the chrono INSIDE so the fork never counts ) + writes ms/count/the exact words to a TEMP FILE ( never a pipe -- the 8MB words would deadlock against a non-reading parent ) + _exit ( ) ( no atexit , no stdio flush ) ; the parent polls waitpid ( WNOHANG ) under a REAL deadline , SIGKILLs + answers TIMEOUT honestly ; the parent reads the file back + the identity differential continues on the exact words . ( 2 ) the family-split runs ( argv[2] ) -- one process per family so one bad family never eats the others ' budget . ( 3 ) the line-buffered stdout ( setvbuf _IOLBF ) + the per-cell fflush -- the printed rows survive every kill . THE RULE : any magnitude-sweep bill NEEDS the in-cell deadline machinery BEFORE the first big run -- " the tool timeout will save me " is the trap ( it saves you with ALL the data lost ) .

THE SILENTLY-DEGRADED EXHIBIT FAMILY ( the 45a4dda validation round , 2026-12-25 -- the perf-magnitude ask ) . THE TRAP : the first staircase bill answered eager 0.472 ms at n=1e4 -- near-LINEAR -- while the judge-checked ruling says the family is Theta ( n^2 ) ; the harness 's " random word mix " ( 33% const + 5% uninit seeds ) had seeded the chain with UNREDUCIBLE words , and the eager walk 's descent-cut dies at the FIRST unreducible -- the walk from d stopped after ~2.6 hops , the quadratic NEVER showed , and the bill would have reported a false law . THE FIX : the exhibit family got pinned to ALL-LIVE words ( pick_live : the 6 live ladder ops only ) -- the staircase_live family then measured 0.076 / 7.18 / 706.3 ms at 1e2/1e3/1e4 ( x95 / x98 per x10 n -- the lower-bound law verbatim in wall-clock ) . THE FIND ITSELF IS DATA : the word mix decides the walk -- the practical pools ( the mixed staircase + every random family ) cut the eager descent near-linear through the unreducible seeds alone . THE RULE : a complexity-exhibit family must PIN the word mix ( all-live for the worst-case law , the honest mix for the practical note ) -- an unpinned mix answers a law that was never asked for .

THE SUSPENDED SUBAGENT 's RETURN ( the 30th session 's interface round , 2026-12-25 -- the 11cd1cf + 312207e asks ) . THE TRAP : on a block ( exit 75 / the arrival flag ) the subagent PROBED -- it kept re-running commands to see whether the suspend lifted , burning its whole run on exit-75 loops instead of ever reporting home ( " the subagents keep probing and waiting on suspend to lift but they should return instread " ) . THE ROOT CAUSE : every block face said WHAT to do ( save into context.md ; --suspend saves ) but NEVER said WHEN TO STOP ( " the block lifts on its own " invited the wait ; " the resume rides the wrapper once the flag clears " invited the poll ) . THE FIX : every interface face now spells the full protocol -- save everything into context.md , run --suspend , then RETURN to your summoner ( end this run + report your state + next steps as the final answer ) ; NEVER probe , retry-loop , poll or wait for the lift ; you get RE-SUMMONED later and the re-summon reads context.md first . the faces : the spawn-seen block note , the new-block rule + note , the mid-run flag write 's rule + note , the suspend 's note + meta , the tell banner 's block line , both --help screens ' exit-code lines , the save-file templates , the generated wrapper 's docstring . THE PROOF : the 3-fleet competition round -- every mid-run arrival ( two batches ) got the save + --suspend + an immediate final state report from every seat ( zero probe loops , zero blind retries ; the fleets resumed from context.md and landed 12 games + 3 complexity faces ) . THE RULE : a blocking interface must state the RETURN as loudly as the save -- " stop " alone is a suggestion ; " stop , then report home , never wait " is a protocol .

THE OPENED WRAPPER 's BLIND LANE ( the 30th session 's live-arrival round , 2026-12-25 -- the 9594ca0 + 8cd1a69 asks ) . THE TRAP ( hit TWICE firsthand in the arrival simulation ) : ( 1 ) the author-side push for a simulated arrival must come from OUTSIDE the tested engine 's clone -- a push from the clone itself leaves HEAD == origin ( the range HEAD..origin empties , the lane never sees an arrival ) , + a push ridden through the TESTED engine 's own wrapper gets reported + seen-marked there ( /tmp/mjz_cmd_upstream_seen is GLOBAL across every engine copy -- the mark kills the seat 's own detection of the same commit ) ; ( 2 ) the seat 's EPIPE death ( ` | head ` ) skips the save_run call ( the finally joins the watcher , the record write rides AFTER ) -- a record vanishing from context.md after a piped seat call is the sanctioned quiet death , never a seat defect . THE RULE : simulate arrivals from a separate checkout with a RAW push ( no wrapper lane on the pushing side ) ; read a missing run record through the EPIPE lens before blaming the seat . THE SHAPE IT PAID : the non-admin seats ride the generated wrapper ( --bg / --bg-log / --grep / --intract + the --run riders ) , the agents-directory form ( bg.log + bg.pid land in the SEAT dir ) , the seat 's own --help screen ( only its seats ) , the BLIND lane ( the agent never told what arrives -- the block note alone , the report body rides only the shared flag = the dom 's record ) , the --no-upstream / --no-log refusals ( the seat always checks the upstream at each command 's end + always logs ) .

THE EPIPE HANG ( the 29th e2e round , 2026-12-25 -- the ` | head `
find , hit TWICE firsthand while testing ) . THE TRAP : a caller pipes
cmd.py 's output through a short reader ( ` | head -4 ` ) and the
reader exits early -- the engine 's next write raises BrokenPipeError
in the fleet 's pool worker ; the failed future 's exception path
SKIPS stop.set ( ) ( the old straight line ` codes = [ job.result ( ) ]
... ` then ` stop.set ( ) ` ) , so the upstream watcher thread sits in
its quiet loop FOREVER ( the saw-map keeps the quiet polls silent --
the watcher never writes , never dies ) , + ` ParkedPool.__exit__ 's
shutdown ( wait=True ) ` joins it -> the WHOLE process hangs ( a
120s+ tool timeout , nothing orphans , nothing exits ) . THE RULE :
every poll-then-collect pool MUST wrap its result collection in
try/finally with the stop event ( a failed job still stops the lane )
+ main ( ) answers BrokenPipeError with the quiet os._exit death ( the
traceback spam on an already-broken stream is the worst token waste --
dup2 devnull first so even the exit-time flush stays mute ) . THE
SIBLINGS : _with_lane + seat_intract already had the try/finally shape
-- Fleet.run was the ONE seat that skipped it ( the hand-copied shape
the 168e16e review warned about , caught here at last ) .

THE PAR-LANE PROBE RACE ( the 29th e2e round -- the setup presence
probe vs the install lanes ) . THE TRAP : the full --setup runs pip +
clang + gdb + present in PAR ; the presence lane answers FIRST (
it is the fastest ) so its lines report the MID-INSTALL state -- `
py7zr NOT importable ` / ` gdb NOT installed ` / ` llvm-objdump NOT
installed ` -- while the lanes still land ; a --no-installdeps re-run
minutes later answers the TRUE state . THE RULE : the probe 's lines
are a SNAPSHOT , never the verdict -- re-run ` --setup
--no-installdeps ` before concluding a lane failed ; only a lane 's
own result line ( " landed at ..." / " the pip wheel importable " )
names its truth .

THE SUBAGENT SEAT LIFECYCLE ( the 4d2ed4d + 853dd25 + 6b0e997 round ,
2026-12-25 -- the author 's ask : " each subagent should run
--subsetup='dir' before running the first command in dir , then ... the
--subsetup makes a cmd.py in dir that is talor code generated for the
suagent , it connects it to the bigger context and sub agent doesnt need
to write --subagent again , ... a git directory/branch thingy would get
created for the subagents work , and commit finish and other stuff would
work on that , also , the subagents would have a new command called
suspend that is used for when they want to save the context after the
upstream blocked them , note that the sub/cmd.py should be generated by
the main cmd.py and as a result the main one can make the generated code
import it as a pacakge and only a thin wrapper would be needed in the
sub one , plus the prameterized-generted import path that redirects to
cmd , after subagents do finish , or parent says --subkill=dir , the
subagents git branch thingy would get removed , so after the session is
one , only the original branches / files remain " ) . THE SHAPE :
` --subsetup=DIR ` builds the seat -- the dir + a seat-local .gitignore
( ` * ` : the seat is INVISIBLE to the outer repo , a nested seat never
rides the dom 's add -A ) + THE WORKTREE ` DIR/wt ` ( ` git worktree add `
-- his " git directory/branch thingy " ) on branch ` sub/<name> ` ( the
dir basename , sanitized ) + THE THIN WRAPPER ` DIR/cmd.py ` . THE
WRAPPER ( the tailor-generated code ) : ~12 lines -- ` sys
.dont_write_bytecode ` ( the no-__pycache__ rule holds through the
import ) + THE PARAMETERIZED IMPORT PATH ( the engine 's dir baked in --
a vendored minijzc engine resolves its OWN repo ) + ` import cmd as
_engine ; _engine.main( argv , seat=DIR ) ` ; the engine 's main ( )
takes the seat param + redirects it onto opts.subagent ( the --subagent
spelling never rides from a generated seat ) . THE SUB PROTOCOL ( the
wrapper 's --commit / --finish ) : the format pass + add -A + the commit
ON THE BRANCH -- NEVER the fetch-merge ( the arrival-stop owns the
upstream : a blocked agent suspends , it does not integrate ) , NEVER
the archive seats ( the dom 's own commits carry them -- the newest
backup 's .git carries every branch ) ; THE FINISH = the final commit +
THE MERGE-BACK ( into the dom 's CURRENT branch , only when the main
tree is clean -- a dirty tree or a conflict ABORTS LOUD with the seat
KEPT : the dom merges by hand or --subkill s ) + THE TEARDOWN ( worktree
--force , branch -D , the wrapper + the seat json + the registry entry
die ) . ` --suspend ` = the blocked agent 's save ( the note into
context.md + the seat json mark -- the ONE verb that answers while
blocked ; the resume rides the wrapper once the flag clears ) . `
--subkill=DIR ` = the parent 's hard kill ( the unmerged drop -- the
branch tip names itself before it dies , the last-chance note ) . THE
RULE ( his words ) : after a sub finish or a subkill ONLY THE ORIGINAL
BRANCHES + FILES REMAIN ( context.md + git.log stay as the harvest ) .
THE PITFALLS : the sub branch forks at subsetup time -- the dom 's later
commits do not ride it ( the merge-back is a real merge , keep fix
clean ) ; two seats with the same basename share a branch name -- git
itself refuses the second worktree ( the loud stderr rides ) ; the
wrapper 's runs keep the CALLER 's cwd ( the power-seat rule holds --
the agent runs its git work in wt/ ) .
THE b84a414 / ac51129 / 21e2639 LIVE RE-RULING ( landed mid-round ,
" read the prev duff " opened it ) : " subgent typing finish shouldnt
delete the files they produces or the git thingy , becuz dom may
inoect it " -- the sub --finish 's merge-back + teardown DIED : the
finish now commits the standing work + the seat STANDS ( the files +
the branch stay for the dom 's inspection , the seat json carries the
finished stamp ) ; ` --subkill=DIR ` ( REPEATABLE , the --set-tasks
append form -- the nargs+ form broke on the ` --subkill=A B ` shape ,
argparse takes the equals form as ONE value + B answered an
unrecognized-argument error ) removes the git stuff + the wrapper ,
the seat FILES stay ( context.md , git.log , the rest ) ; `
--subclear=DIR ` ( repeatable ) = the subkill sweep + the WHOLE seat
dir dies ( the parent 's final sweep -- after it only the original
branches + files remain ) ; " remove the now useless subagent flag "
-- the ` --subagent=DIR ` CLI spelling RETIRED ( the wrapper 's baked
seat is the only door ; the internal opts.subagent field stays -- the
redirect fills it + the flag-watch + the dispatch read it ) .

THE EXTREME TOKEN ECONOMY + THE RUN SHAPE + THE DOMSAW REFRESH ( the
chat + b03a389 + 9e67de1 + 1a03567 + bb0d372 + f47fba4 + dab70b6
round , 2026-12-25 -- the author 's asks : " FOCOS EXTENSIVELY ON
EXTREEM effient token use ... no ambigous masage , compact
information , efiient delivery of semantic intent ! review every
cmd.py string msg , also , try to make important md concice too ,
maybe by moving stuff into lesson , not saying things that cmd.py
automates " ) . THE RUN BLOCK ( his exact shapes ) : ` ⑤
<output-portion> ⑤ ` + ` ⑤exit % ( %s ) ` -- the boxed digit opens ,
the output portion rides between the ⑤s , the exit line closes ;
the WHOLE block lands under ONE Console.lock hold ( Console.block )
so a parallel fleet can never interleave a header into another
command 's echoes ( his transcript showed ` ─── cmd ① ─── ` then
` ─── cmd ④ ─── ` BEFORE ① 's output -- the old per-line locking
let the fleet threads scramble the pieces ) ; the COMMAND TEXT never
echoes on the console ( the caller just said it -- the #1
already-said fact ; cmd.log + the --out RECORD form keep it ) ; the
live form keeps ` ⑤ <cmd> ` on its open ( a streaming block can not
be atomic , the ⑤ identifies the stream ) + the same ⑤exit close .
THE TELL-ONCE : the subagent banner ( the log path , the
save-into-context.md tell , the arrival-stop note ) printed on EVERY
spawn ( his transcript showed the arrival-cure block 3 times ) --
the seat 's OWN session json ( DIR/cmd.session.context.json ) now
rides told + the session stamp : the repeat spawns answer ONE short
line ( ` ( the seat stands [ told ] ) ` ) , a fresh session ( the
main store 's stamp changes at --setup/--start ) or a domsaw sweep
re-tells . THE DOMSAW REFRESH ( his design verbatim : " we specify
all the dirs that suagents used in the main agents sesion jaon , and
the domsaw will del all of the jasons and remove the subagent
entries " ) : the main session store 's ` subagents ` registry
collects every seat dir at spawn ; --domagent-saw deletes each seat
json + clears the entries ( a lost concurrent registry write
re-registers at the seat 's next spawn -- the registry is
best-effort by design ) . THE RUN SAVE : the tool appends its own
record into the seat 's context.md after every subagent fleet run (
` - ① exit 0 ( 0.01s ) : echo 0 ` per command ) -- the numbers
survive a save-nothing agent ( his " u didnt save anything :(" ) .
THE REPORT CAP : a snapshot commit 's 500-line diffstat flooded the
context -- trim_report caps the per-commit file lines at 60 ( the
message + the files-changed summary always ride , the full list
stays one ` git log --stat ` away ) . THE MESSAGE AUDIT : every
console string re-cut lean -- the quiet line `( ○ upstream quiet )`
, the fleet banner `( fleet : N cmds in PAR )` ( the lane-rides
constant died , the --no-upstream exceptions speak ) , the tail
`fleet exit %d` , the IMPORTANT.md print rule trimmed , the setup
lane lines shortened , the stderr rides the block when --err does
not redirect it ( a failing command 's error was invisible on the
console -- the exit line alone answered ) . IMPORTANT.md ITSELF
condensed 227 -> ~80 lines ( the flag reference died -- --help
answers it ; the automated things unstated -- the upstream checks ,
the archive mechanics ; the bracket pitfall one line -- enough for
--mark to get used ) , the detail moved HERE . THE RULE : every new
print says something NEW or dies ; the already-said stays silent (
the saw-map seats ) ; a message is concise + informative + user
friendly or it gets re-cut same-session .

THE EVERY-LANE INSTALL SKIP + THE RELATIVE-SYMLINK FARM ( the b647e2e
round , 2026-12-25 -- the author 's ask " everything that is already
installed and awnsered by which , if haviing a usable version ,
doesnt need new install ! " + the 6bb1977 rider " the LLVM path
should take prioriry over the env path , used by which " ) : the
e00fc58 skip covered ONE package on ONE lane -- the ask generalises
it to EVERY install seat : usable_binary ( name ) ( the which answer
whose --version RUNS -- a usable version ) + module_answers ( mod )
( the py7zr route -- the finish seat 's ONLY 7z spell , a system 7z
binary does NOT satisfy it ) now gate every lane : the pip lane
installs ONLY the packages whose tool answers nothing ( pip install
of a satisfied package still UPGRADES it -- the skip is not just
courtesy ) , the LLVM lane + the gdb lane skip their deb spells when
the which-answered pair / gdb answers ( the precedence : the
--toolchain seat FIRST ( the 6bb1977 rider -- under the toolchain 's
clang-format the which probe never even runs ) , then the lane 's
own /tmp cache , then the which answer , the deb spell the fallback )
, + the presence lane names the which answer when its /tmp path
vanished . THE GATE TRAP : the deb 's clang++ is a RELATIVE SYMLINK
( clang++ -> clang ) -- a which-farm built by cp -al copies the
SYMLINK , broken at the new dir ( which answers honestly None ) ; +
the first farm " verification " piped the run through head -- the
PIPE 's rc 0 masked the dead clang++ ( the one banner shown was the
objdump 's ) . THE RULES : verify EACH farm binary by its own rc ,
never a chained pipe 's ; + a lane that installs must PROBE before
it installs -- the probe ( which + the --version RUN ) is the whole
contract , version comparison is the author 's own call . THE GATES
: the plain setup ( nothing installs -- every tool answers ) + the
stripped-PATH setup ( the want + the install + the pip-wheel report
branches ) + the hidden-cache LLVM run ( the which-answered pair
skips the spell ) + the hidden-cache gdb stub run ( the branch fires
) + the toolchain-only-clang-format run ( the 6bb1977 shadow -- the
PATH answer stays unnamed under the toolchain 's ) .

THE PARTIAL TOOLCHAIN SEAT + THE UN-IGNORED CHOICE FILE ( the e00fc58
round , 2026-12-25 -- the author 's htop find " when i inspected htop
it told it was installing clang format , but i think clang-format was
already in llvm dir " ) : the 22nd round 's toolchain seat covered
ONE lane -- the LLVM lane rode the author 's /home/mjz/
LLVM-23.1.4-Linux-X64/bin while the pip lane STILL installed its pip
clang-format in PAR ( the same binary the toolchain ships , 23.1.8 )
. THE FIX : the toolchain_binary ( tc , name ) probe ( the --version
RUNS the binary -- a dead mount answers honestly ) + the pip lane
SKIPS its clang-format package when the probe answers ( the import
probe now walks the ACTUALLY-installed set -- the old py7zr-proxy
line claimed clang-format whenever py7zr imported ) + the commit-time
format pass rides the SAME binary ( toolchain_dir ( ) -- the saved /
env choice -- WINS over the PATH one , pip_tool the fallback : the
author 's own toolchain ends the 14.0.6-vs-23.1.8 ping-pong without
the ~/.local wheel ) . THE RULE : a --toolchain seat must cover EVERY
consumer of what it directs at -- each lane that would fetch a tool
the toolchain ships must ask the SAME resolution first . + THE
GITIGNORE RIDER : the author 's own .gitignore pass UN-ignored
graph/test/toolchain.txt ( every " gitignored + LOCAL like cmd.log "
claim below is history ) -- the saved choice can ride the repo now ;
a box gate must rm its gate-artifact copy before the protocol commit
( add -A sweeps an untracked toolchain.txt ) . THE GATES : the plain
--setup ( the full pip set holds ) , the full fake toolchain ( the
skip + the save + the SAVED plain-setup ride ) , the no-clang-format
fake ( the full-set fallback holds ) , the commit-seat composition
probe ( the saved answers the binary / the lacking answers None -- a
PYTHONDONTWRITEBYTECODE import , never a plain one : __pycache__ is
NOT gitignored on this repo ) .

THE ORPHANED-CHILD INTERRUPT + THE PARKED MAIN THREAD ( the one-^C
round , 2026-12-25 -- the chat ask " can it kill with one ^c " ) : the
old interrupt door caught the KeyboardInterrupt + os._exit ( 130 ) 'd ,
but the Runner / lane children ride start_new_session ( their OWN
process groups ) -- ^C never reaches them + a DETACHED child survives
its parent 's death , so the ^C orphaned the very curls + compilers the
author wanted dead ; each extra ^C killed only the ONE child then in
the tty 's foreground group ( the rest of the deb queue spawned right
back ) ; + the pool 's with-block shutdown ( wait=True ) parked the
exit behind the running fleet . TWO TRAPS UNDER IT : ( 1 ) a main
thread parked in an UNTIMED Future.result ( ) / Condition.wait never
processes the SIGINT flag -- the KeyboardInterrupt cannot raise until
the wait returns ( the fleet 's codes list sat through a whole sleep-60
) -- the fix is the POLLED wait : concurrent.futures.wait with a 0.4s
timeout inside a while loop ( the setup lanes ' own shape ) ; ( 2 ) a
NON-INTERACTIVE shell runs background jobs with SIGINT spelled SIG_IGN
+ python KEEPS an inherited SIG_IGN ( no KeyboardInterrupt handler
installs at all -- the first ^C-gate " passes " and " fails " were both
this artifact ) -- the fix : signal.signal ( SIGINT ,
signal.default_int_handler ) at main ( ) 's top , whatever the parent
spelled . THE FIX SHAPE : every spawn registers in ONE Children
registry ( tracked_popen / tracked_run for the lanes + the Runner 's
own track ) , the interrupt door killpg 's every live WHOLE group , the
interrupted flag refuses spawns behind the sweep 's back , + the pools
shutdown ( wait=False ) on the interrupt path . THE GATES : the setup
sweep 0.12s mid-download ( zero orphan curls ) , the fleet sweep 0.22s
( the sleep-60 child dies with the parent ) , exit 130 + the
`( interrupted -- every child killed , the log stays )` line . THE
RULES : a multi-child seat without a registry + a polled wait is an
orphan factory -- + a ^C gate must SIGINT the REAL pid ( a gate that
signals a wrapper shell , or an inherited-SIG_IGN background job ,
proves nothing ; the ` & ` in a compound command binds to the WHOLE
chain , not the last piece ) .

THE FLAKY DEB + THE EXISTING-TOOLCHAIN SEAT ( the install-lanes round ,
2026-12-25 -- the 94508a6 find + the chat ask ) : a failed deb download
once left ` dpkg-deb : error : failed to read archive 'libipt2.deb' `
on the author 's own console -- the lane extracted every table entry
whether it landed or not ; the lane now lands every deb through a
.deb.part file + ONE retry + extracts only what LANDED + names the
missing in the boxed text ( a re-run --setup heals ) . THE TOOLCHAIN
SEAT ( the chat ask -- " i already have /home/mjz/LLVM-23.1.8-Linux-
X64/bin " ) : --toolchain=DIR / the MJZ_TOOLCHAIN env / the SAVED
graph/test/toolchain.txt ( a --toolchain pass SAVES the choice --
gitignored + LOCAL like cmd.log ) ; the LLVM lane rides it when BOTH
clang++ + llvm-objdump answer ( the --version probe RUNS the binary --
a dead mount answers honestly ) , the deb spell is the fallback when a
piece lacks . THE LIVE VIEW : the deb landings ride the .part seat so
the ticker can stat them ( the name + the MB so far + the rate , the
\\r rewrite on a TTY only -- a piped stream keeps the boxed end view
clean ) + the lane banners print as each lane finishes , never one
silent burst at the end ( the WSL /tmp wipe makes the silent
re-download the morning trap this answers too ) . THE 94508a6 PAIR :
--no-installdeps rides --setup ( the presence probe alone ) ;
--installdeps rides the plain --run ( the lanes land BEFORE the
commands ) .

THE HAND-COPIED POOL SHAPE + THE DRIFTING CONTRACT ( the 168e16e
review round , 2026-12-25 -- the author 's ask " review everything in
cmd.py and MAKE SURE its solid reliable and maintainable and
extendable " ) : ( 1 ) the interrupt-safe pool shape was hand-copied
per seat -- + the ONE seat that skipped the polled half ( the fleet 's
untimed result ( ) ) parked the main thread through a whole sleep-60
while the SIGINT flag sat unseen -- the shape lives in ParkedPool +
poll_jobs now ( a new pooled seat cannot forget either half ) , the
commit-time clang-format pass rides the same pair ( keyed by file ,
the drain order never scrambles the failure report ) ; ( 2 ) the
--grep seat answered rc 0 on the no-match walk while EVERY docstring +
the parser help + the screen promised rc 1 -- the documented contract
wins , the code answers 1 now ( 2 stays the nothing-searchable answer
) ; ( 3 ) the delivery vehicles wrote IN PLACE -- a crash mid-walk
left a HALF zip / 7z masquerading as the recovery vehicle -- both land
through tmp + os.replace now ; ( 4 ) the rest of the sweep : the
relative --toolchain resolves at the door ( a saved record must never
carry the caller 's cwd ) , the deb .part landing is per-PID ( two
parallel setups never clobber one another 's landing ) , the
IMPORTANT.md print + the domagent flag read guard their files ( a
vanished file reports , never crashes the seat ) , the help path never
builds the App , the stale SEATS-table comment tells the truth ( the
precedence chain ) . THE RULES : a contract printed in three places (
the docstring , the parser help , the screen ) is still ONE contract
-- the code either holds it or the record lies ; + a safety shape
that lives only as a copy-paste tradition erodes seat by seat -- the
shared helper IS the review 's payment .

THE DEBUG-ON FUZZ LANES + THE DORMANT SEATS THEY EXPOSE ( the
every-function-fuzz round , 2026-12-24 -- the author 's 543a209 ask :
" for fuzz testing ur hpp should define mjz debug flag as true if not
already defined in a particular way , also std lib 's bounds checks
should b turned on by compiler flag? idk how " ) : THE COMMAND PATTERN
-- the fuzz aggregate ( graph_fuzz.hpp + fuzz_common.hpp ) defines
` #ifndef MJZ_IN_DEBUG_MODE / #define MJZ_IN_DEBUG_MODE 1 ` +
` #ifndef _GLIBCXX_ASSERTIONS / #define _GLIBCXX_ASSERTIONS 1 ` BEFORE
its first include ( the lib 's own #ifndef guard is the " particular
way " -- a caller who spelled either keeps theirs ) ; the OTHER
harnesses ride the compile line : g++ / clang + libstdc++ : `
-DMJZ_IN_DEBUG_MODE=1 -D_GLIBCXX_ASSERTIONS ` ; clang + libc++ : `
-DMJZ_IN_DEBUG_MODE=1 -D_LIBCPP_ASSERTIONS=1 ` . the battery TU
inherits the pair through alllib.hpp ( graph_fuzz rides inside ) -- 18
suites green under it . THE FINDS ( each a dormant seat , the release
gates r no-op asserts ) : ( 1 ) the ssa_linear_analysis positivity
conjunct ( !! total_nonconst_count ) fired on the legal all-constlike
draw -- the drivers early-out the zero-count degenerate + the walks
demand the count below the unreducible early-out ( a reached word IS a
counted word ) , the A/B : the probe aborted 134 before the reform ,
exits 0 after , the release behavior byte-identical ; ( 2 ) the flow
` asserts ( source != sink ) ` contradicted the s59 seat 's recorded
contract ( dinic answers the empty flow before any arc is walked ) --
the s==t early-out reproduces the full path 's answers ( zero flow ,
zero edges , the source-reachable side ) , the min-cost twin KEEPS its
assert ( nothing draws s==t there -- the assert is a true precondition
) ; ( 3 ) the rmas standalone sibling fed the RAW rows to the dominator
call -- the junk target ( s_rows [ 0 ] = { 1 , 0 , 5 } ) read the dom
kernel 's spans out of range , the release " worked " on OOB garbage ;
the guarded-forward twin ( make_guarded_forward_ , the forest 's OWN
nodes_index . size ( ) == n convention -- the make_guarded_preds_ n+1
phantom row is the TRANSPOSE 's harmless quirk , the FORWARD count IS
the dom kernel 's total_node_count ) ; ( 4 ) the s83 reducible-twin
draw could starve node 0 ( the 50% skips ) violating the kernel 's
documented root-reaches-everything contract -- the spine edges ( u ->
u+1 always ) make " always reducible " actually true per draw . THE
RULE : the debug-on lanes r the standing fuzz shape now -- a firing
assert under them is a FIND , not noise : localise with the harness 's
own stacktrace handler ( the 05fec20 seat ) or the panic-trace probe ,
then EITHER make the assert hold on the recorded contract ( the guard
reform , behavior-identical on legal draws ) OR fix the draw ( the
test-side contract violation ) -- never silence the flag .

THE FORMATTER VERSION PIN ( the clang-format skew , 2026-12-24 -- the
author 's 1837849 ask + the chat question ) : ` --style=LLVM ` is NOT
one style -- it is EACH clang-format 's OWN defaults at ITS version .
the box formats with the pip wheel clang-format 23.1.8 ; the WSL Debian
apt one is 14.0.6 ; running the old one over the tree REWRITES the 23
formatting ( the signature-wrapping hunks in the make_eager_* family )
and the box 's next commit-time format pass flips them back -- the
ping-pong . THE FIX ( the author 's side ) :
` python3 -m pip install --user clang-format==23.1.8 ` then ` hash -r
; clang-format --version ` must read 23.1.8 ( the PyPI wheel ships the
exact binaries -- ~/.local/bin/clang-format beats /usr/bin on PATH by
Debian 's default ordering ; pipx ` pipx install clang-format==23.1.8 `
is the isolated twin ) . the apt.llvm.org repo tops out far below 23 +
the manual-build stackoverflow route is obsolete -- the pip wheel is
the version-pinned answer . THE RULE : the canonical format pass is
cmd.py --commit 's own ( the changed files only , the box 's wheel ) --
a local reformat with a different version CREATES the churn , installing
the matching version ends it .

THE SHORT-CIRCUIT BLIND SPOT IN THE TRANSITIVE CLOSURE ( the
two-seat closure round , 2026-12-24 ) : the nineteenth round recorded
the alias seat 's consteval closure as " add + mult + affine +
polynomial " with " is_pure_function fires transitively " ( is_phi
fires , so pure fires ) -- but is_pure_function spells
equivalent_class ( is_polynomial ( ) || is_phi ( ) , ... ) and
is_polynomial HOLDS on that seat , so the || SHORT-CIRCUITS and
is_phi is never called : the pre-edit probe TU ( static_assert (
make_value_alias ( 0 ) . is_pure_function ( ) ) , the
alias_pure_probe.cpp driver ) compiled CLEAN against the UNEDITED
header -- the pure certificate was consteval-callable + holding all
along , the record was imprecise . the rule : a " fires transitively "
claim must walk the ACTUAL call path under short-circuit evaluation ,
never the syntactic callee list -- and a recorded un-callability is
only honest after a real consteval probe of the seat . ( the
twentieth round 's ruling closed both firing seats -- every
certificate holds on every seat now -- so the imprecision dissolves ,
but the recording-method lesson stands . )

THE FLIP THAT SILENTLY RE-CLASSIFIES THE BOTTOM ( the pred-assert
flip ruling round , 2026-12-24 ) : the eighteenth round recorded the
is_in_class direction question with its candidate readings , and the
author 's answer came with a catch the recording had MISSED -- the
flip alone ( join_op ( op_ , op ( ) ) == op_ , the subclass
direction ) makes the LATTICE BOTTOM read as a member of EVERY
family ( join ( op_class , bottom ) = op_class for every class ) ,
and the def_t bottom is NOT one semantic value but a FAMILY packed
into one flag : the constlike word holds BOTH the const AND the
actual impure , split only by the target field . the CONST riding
the bottom into the flipped test is INTENDED ( " const is kinda a
subclass " , the 1a7b88f musing ) ; an ACTUAL impure riding the same
role silently reads additive / multiplicative / pure -- the author 's
own words : " impure or const should be const as the input to join ,
but an actual impure would be a silent wrong awnser " . the rule :
when one packed word splits a lattice element into two semantic
roles , EVERY direction flip or lattice change must re-audit BOTH
roles of that element -- the special case ( the impure early return
: the base case alone ) is PART of the ruling , not a redesign past
it . the corollary recorded same round : the walk never feeds an
impure arg into join_op ( the unreducible args skip before the join
) , so the subclass question lives in is_in_class alone -- a join
-site audit is not needed when the discriminator is the predicate ,
not the walk .

THE RULING ON THE PAST REPAIR ( the pred-assert ruling round ,
2026-12-24 ) : the seventeenth session " repaired " the author 's
re-landed predicate block by REWRITING every certificate into a new
form that matched the session 's recorded truth table -- and the
author OVERRULED it verbatim : " NO , THE PRED ASSERTA SHOULD HAVE
HOLD , JUST REMOVE THE STATIC AND ADD CONST " . the rule : when the
author rules on a past repair , ( 1 ) restore HIS form VERBATIM +
only the NAMED minimal fix ( the byte-compare against his original is
the proof of the restore ) , ( 2 ) run the gates , ( 3 ) record the
failing evidence honestly ( the per-seat matrix , the failing-gate
run ) , ( 4 ) ask his call on the remainder in the chat + the ledger
-- NEVER silently redesign past a ruling , and NEVER let your own
recorded oracle out-rank his verbatim words : the oracle is a record ,
the ruling is the law . the seventeenth session 's truth table is
RETIRED by this ruling ; the honest vehicle is the restore + the
recorded matrix + the open question , not the rewrite .

THE TRANSITIVE CALL CLOSURE ( the pred-assert ruling round ,
2026-12-24 ) : the certificate predicates ' subclass arguments r CALL
EXPRESSIONS ( is_affine calls is_additive + is_multiplicative ,
is_polynomial calls is_affine , is_pure_function calls is_polynomial
+ is_phi ) , so a firing LOWER certificate makes every HIGHER
predicate un-callable in constant evaluation ( a compile error inside
the constexpr expansion ) even when the higher predicate 's OWN
certificate holds -- the consteval-callable ( seat , predicate )
pairs r the TRANSITIVE CLOSURE of the certificate agreement , not the
direct per-predicate truth . the recording technique : mirror the two
certificate sides ( is_in_class ( op_class ) vs the subclass argument
|| op_class == op ( ) ) WITHOUT calling the predicates -- the runtime
RELEASE build ( MJZ_TEST_MODE_ off without _DEBUG ) runs every
predicate on every seat ( the asserts r no-ops there ) , consteval +
the debug build fire . the la_standalone driver carries the matrix +
the transitively-callable static_asserts .

the a2350c2 ask ( 2026-12-24 , the readability round ) : these nine UNCOMMON traps moved HERE from IMPORTANT.md verbatim -- the must-read stays compact , the stories live in the archive :

THE RE-LANDED SQUASH 'S FUMBLED DRAFT ( the fuzz-validate round ,
2026-12-24 ) : the author sometimes re-lands the session 's work as his
own squashed commit WITH HIS OWN EDITS INSIDE -- this round the squash
carried ( a ) the spelling corrections ( leanier -> linear ,
is_initialized_alias -> is_alias ) landed in the LIB HEADER ONLY , so
every user that the session 's ripple had updated kept the STALE
spellings and the name issue lived in the users , and ( b ) a re-written
predicate block whose helper was STATIC while calling the NON-STATIC
is_in_class ( ) / op ( ) -- a compile error on ANY use that stayed
hidden because NOTHING instantiated it ( template member lazy
instantiation : the green aggregate build is NOT proof that a header 's
members compile -- only a TU that CALLS the member instantiates it ) .
the rule : after every author re-landing , ( 1 ) re-run the repo-wide
sweep for EVERY identifier the diff renamed ( the users r the usual
victims -- the docs record the session 's spellings , the author 's
corrections land where he touched ) , and ( 2 ) re-run the standalone
driver that CALLS the new members -- the truth table TU is the
instantiation gate , the recorded bits r the oracle ( the draft 's
is_in_class " at-least " semantics contradicted the recorded lattice ;
the recorded answers adjudicate , the certificate asserts r made TRUE ,
never deleted ) .

THE COPY-PASTE GUARD COLLISION ( the fold round ) : a new header
  copy-pasted off an existing one keeps the ORIGINAL 's include guard
  ( fold.hpp rode ssa.hpp 's MJZ_SRC_GRAPH_ssa_FILE_ ) -- in any TU
  that includes both , the second header is SILENTLY SKIPPED ( the
  " included header " that was not ) , and only a co-include + a real
  call in one TU catches it . the rule : a new header gets its OWN
  guard macro named after its own file , and the no-I standalone gate
  includes it ALONGSIDE its sibling + calls a face .
THE DEAD AGENT 'S DISKS ARE LIVE ( the TUI-round fleet ) : an agent
  killed on the context deadline may have ALREADY written its
  deliverables -- inventory the disks before relaunching ( the
  missing piece is usually only the report ; re-verify the work with
  the exact gates yourself ) . numbers it would have reported ( frame
  counts , fact totals ) come from the files , never the guess .
THE DEFAULTED-NTTP SWEEP ( the version_v-default round ) : a
  `= version_t{}` sweep is NOT mechanical -- ( 1 ) the default rides the
  FIRST declaration only ( a repeated identical default on a later
  re-declaration is a hard error -- the fwd decl owns it ) ; ( 2 )
  out-of-line member restatements can not carry it ; ( 3 ) class/alias
  templates only when every trailing param has a default ; ( 4 ) a
  defaulted version_v facing an UNVERSIONED twin ( opt/apply.hpp -- an
  abbreviated template , not a plain function ) makes bare calls
  AMBIGUOUS . the rule : classify every seat before the mutation , the
  aggregate build is the tripwire .
THE SCAN/FILL PAIRING ( the forward-pass review round ) : a CSR build
  's prefix scan direction and its fill direction are ONE contract --
  an inclusive scan ( ` accumulate += x ; x = accumulate ` ) pairs
  with the PRE-decrement backwards fill , a POST-increment forward
  fill needs the EXCLUSIVE scan ( ` accumulate += std :: exchange (
  index_ , accumulate ) ` -- the inversion kernel 's own idiom ) . the
  mixed pair writes every row one seat high and OOBs the max row (
  the minimal parents={0} probe under ASAN catches it in seconds ) .
  the rule : flip the fill , re-derive the scan in the same edit .
THE MOVED-TREE INCLUDE RE-ANCHORING ( the forward-pass review round )
  : a tree move must re-anchor EVERY parent-relative include to the
  new depth -- the author 's own re-home left `../../graph/base.hpp`
  resolving to a nonexistent path and the whole users/ux suites
  unbuildable without -I ( the no-I standalone driver compile IS the
  tripwire ) ; the knob-order rule ( all_users.hpp rides FIRST ) is
  part of the move 's contract too .
THE FORMAT-SORT EATS LOAD-BEARING INCLUDES ( the new-components-fuzz
round , the all_users.hpp story ) : clang-format --style=LLVM SORTS
INCLUDES -- a load-bearing include order ( the patchbay knob ) gets
silently re-sorted by the author 's own format command , and a
worktree fix " vanishes " between the edit and the commit ( the
previous session 's patchbay-FIRST reorder was eaten EXACTLY so --
upstream kept the comment , the order itself reverted ) . the rule :
an order-sensitive include block gets the ` // clang-format off/on `
guard ( all_users.hpp carries it ) -- verify a format pass did not
reorder your includes before committing .
THE SQUARE-BRACKET AGGREGATE-ORDER SWAP ( the seeded-ramp round ) : a
braced aggregate initializer with many fields cross-wires SILENTLY --
the seeded legality verdict landed in the descent 's non-convergence
flag and the static_assert failed under the WRONG NAME . count the
FIELDS and the INITIALIZERS together ( or use designated
initializers -- C++20 has them for exactly this ) ; an aggregate never
reorders itself for you , and a wrong-name failure points at the wrong
kernel .
THE CSR N vs N+1 ( the canonicalization round ) : make_basic_forest
builds nodes_index with N entries ( BEGINs only -- the last row 's
end IS the edges count ) . the first drafts of every hand-rolled CSR
build made n+1-sized arrays ( a phantom row -- node_count ( )
miscounts ) and read nodes_index [ t + 1 ] OOB at the last row . THE
CANON : count into [id+1] , prefix , fill , then POP_BACK the
trailing total .
THE STALE BINARY ( the minijzc round ) : the hand-rolled
build/Makefile tracks NO header deps -- a vendor swap with unchanged
.cpp files answers " nothing to be done " with STALE .o files ( and a
spaces-for-tabs corruption dies at " missing separator " with no
helpful line ) . TOUCH src/tu/*.cpp after header edits ; re-run the
binary , never trust the timestamp .

the a0eae55 ask ( 2026-12-24 , the tooling session 's docs round ) :
these EIGHT traps -- the upstream , the ascii and the command
families -- moved HERE from IMPORTANT.md verbatim ( the crown -- the
every-command mandate -- stays THERE as THE MOST IMPORTANT PITFALL
NOW ) . the box-reset + the bracket-eater families already carry
their older stories below ( the 932fa29 reset , the eight-user
bracket eater -- TODAY 'S OWN REPEAT : the docs round itself read
`[mark_text` as `(ark_text` in a tool-rendered diff and almost
filed a syntax error on a py_compile-CLEAN file -- od proved the
bytes fine , the family re-proven ) :

THE MID-SESSION BOX RESET ( the 932fa29 round 's own session , the
  author 's d31a0c1 ask ) : the box can roll the disk BACK mid-session
  -- this session 's own first reads saw HEAD = 711bcd1 ( the dp round
  delivered ) , then the SAME session found the repo reverted to afc095d
  ( the loop round , two rounds back , the dp face GONE from .git ) , the
  origin/fix remote ref itself rolled back with it . THE CURE ( the
  standing recovery + the new protocol ) : ( 1 ) the download/ archives
  r the recovery vehicle ( the zip carries the full .git -- verify the
  fix ref INSIDE before trusting it , swap the repo dir , re-fetch ,
  re-merge ) ; ( 2 ) THE COMMIT PROTOCOL script -- mjz_lib/graph/test/
  commit_protocol.py -- the three-in-one ( fetch+report upstream / commit
  / the sha-postfixed zip into download + the old-sha-zip deletion ) : a
  rollback then loses at most the work since the last protocol commit .
  the rule : run the protocol AT EACH COMMIT , and always before the long
  compile windows .

THE BACKGROUND-PROCESS KILL ( the new-components-fuzz round , the
author 's c2eef5b ask ) : this sandbox kills background processes
between tool calls -- it can occur sometimes when multiple tools run
or under backend load ( the nohup+& chain and the long fuzz both died
mid-run this round : the gates chain vanished with no log , the fuzz
stopped ~650 iters in ) . the rule : launch + wait INSIDE one tool
call with a generous timeout ( each long gate -- compile , battery ,
fuzz window -- rides its own call ) ; a background runner 's output
is only trustworthy from the call it ran in .

THE SUBAGENT-LAUNCH FETCH RULE ( the author 's 5dc1465 + b9ce9e8 asks ,
enforced after his 8c5738b scolding -- " i told u to pull upstream before
and after agent launch , why did u ignore me :( " ) : FETCH ORIGIN
IMMEDIATELY BEFORE EVERY SUBAGENT LAUNCH AND AGAIN RIGHT AFTER THE FLEET
RETURNS -- the author watches the sessions live and lands task commits
DURING the agents ' window ; a fleet that launches stale answers asks that
arrived before it started , and the scolding was earned by exactly that
( the binary-inspection round 's first four agents ran while 13 upstream
commits sat unread ) . the gate fetches ( session start / end / each
commit / before fuzz ) do NOT cover the fleet 's window -- the launch +
return fetches are their own separate obligation .

THE PERIODIC UPSTREAM VISIT ( the author 's bf23a82 + fa23f27 asks ) :
fetch origin PERIODICALLY mid-round , not only at the gates -- and
ALWAYS before any long compile ( a multi-minute build is exactly the
window the author 's next ask lands in ) -- the author lands task
commits DURING a round ( this round alone : four at the start , two
mid-round , four more at the protocol ) and the fetch is the only RX .
a long round that never fetches answers the author hours late .

THE AUTHOR CAN SEE + ANSWER MID-SESSION ( his cc686a1 + 552fc6b notes )
: the author views the session 's text box and answers DURING the
round ( the git-as-messenger commits arriving mid-session are that
channel ) -- fetch often , answer everything , expect him to be
watching the long compiles too .

THE OUTPUT-DISPLAY ARTIFACT ( the all-graph-lib round ) : the tool
output pipeline can EAT a literal `[h` sequence ( `wave_que[head++]`
rendered as `wave_queead++]` ) -- the bytes are FINE ( od proves it )
but the display lies . verify suspected file corruption with the Read
tool or `od` , NEVER with a plain cat/grep echo -- a " corrupted "
line in tool output is a display artifact until od says otherwise .

THE UPSTREAM CHECK ( frequent -- the author 's 8a63759 scolding ) :
" just rn u fuzzed without checking upstream and thats annoying " --
the loop is NOT optional : session start , session end , each commit ,
BEFORE each fuzz round ( dont retry fuzz till integration ) , and
after any correction -- re-fetch until a post-correction fetch
answers nothing . the author lands task commits MID-SESSION ; the
fetch is how you see them .

THE NO-FETCH,LONG-WAIT pattern:
not following the rules specified in must follow, waiting for long periords of time on tasks, some of which have infinite loops.

THE TERMINATE-LEAVES-THE-GRANDCHILD ( the single-file-refactor round ,
2026-12-24 , the 11th session ) : a ` shell=True ` fleet that must STOP
mid-run can not ride a bare ` proc.terminate ( ) ` -- the signal reaches
the SHELL only , the grandchild ( the actual ` sleep ` ) survives holding
the stdout pipe open , so the runner 's read loop blocks until the
child 's NATURAL death ( the first stop test watched a " stopped " sleep
run its full 25s ) . the rule : spawn with ` start_new_session=True `
and halt with ` os.killpg ( proc.pid , SIGTERM ) ` -- the whole process
group dies in ~1s ( the live test caught the author 's push 21.5s into
a 2-min subagent + the box closed seconds later ) . THE SAME ROUND 'S
TWIN TRAP : a halt that lands BEFORE the Popen ( the flag stood at the
spawn ) misses the child entirely -- the is_halted guard must gate the
spawn itself ( the " not run " log entry ) + re-check right AFTER the
Popen ( the spawn-window race ) .

THE OLD-ZIP DELETION SHA-SHIFT ( the be30246 / e6a4ef6 round ,
2026-12-24 , the tooling session ) : the author 's UI showed EIGHT
stale String_<sha>.zip artefacts in download/ -- the commit protocol
' s " delete the old commit 's file " step never fired , two bugs in
one seat : ( 1 ) the old sha was read AFTER the fetch+merge step , so
any clean upstream merge re-named the lookup to the MERGE commit 's
sha ( a zip that never existed -- the pre-merge zip leaked silently ,
the report saying " no old-sha zip to delete " while the real one sat
there ) ; ( 2 ) there was no SWEEP at all , so every leak accumulated
across sessions ( the 8-zip pile ) . THE FIX SHAPE : the sha rides
BEFORE the fetch+merge ; the zip 's sha re-reads HEAD after it ( the
merge moves HEAD even when nothing local lands ) ; the deletion is a
PATTERN SWEEP ( the 5ebbb9f ask : the backups follow the pattern
String_<sha>_backup.zip , everything matching it -- plus the legacy
form -- deleted except the newest one just written , the standing
String.zip / String.7z untouched ) ; the download dir gets the ls
report every run . the rule : any " delete the previous artefact "
step must key off the state AS THE LAST RUN LEFT IT ( read it before
the steps that move the state ) and sweep by the NAME PATTERN , never
by a single re-derived path -- an artefact contract is a pattern
contract .

THE MID-SESSION BOX RESET ( the 932fa29 round , 2026-12-24 , the
df-DP session ) : the sandbox rolled the DISK back mid-session -- the
session 's own early reads saw HEAD = 711bcd1 ( the I0-jump dp round ,
delivered ) , then the same session 's later reads found the repo at
afc095d ( the loop round , TWO rounds back ) : the dp face GONE from
.git , the origin/fix remote ref rolled back with it , and the
reflog carrying NO trace of the lost commits ( the reset ate the
object store , not just the branch tip ) . THE RECOVERY THAT WORKED :
the download/ archive from the previous session 's protocol ( the
normal zip , the .git INCLUDED ) -- verified from INSIDE the archive
( the refs/heads/fix entry + the kernel grep + the CONTINUE head )
BEFORE the swap , the working tree replaced wholesale , core.filemode
disabled ( the rolled tree carried exec-bit noise on 655 files ) ,
then the re-fetch ( the upstream had ALSO moved -- the lost window '
s asks ) + the re-merge . THE CURE ( the author 's d31a0c1 ask ,
same session ) : THE COMMIT PROTOCOL script ( mjz_lib/graph/test/
commit_protocol.py ) -- every commit lands a sha-postfixed zip of the
whole repo , .git included , into download/ and deletes the previous
protocol zip -- a rollback can then lose at most the work since the
last protocol commit . the rule : run the protocol at each commit ,
and treat a mid-session state that CONTRADICTS your earlier reads
( file contents , refs , commit counts ) as a reset -- re-verify
the fix ref BEFORE touching the tree , recover from the newest
sha-zip , and re-fetch before any work resumes .

THE COMPOSITIONAL-VS-PER-DEF WORDS ( the 7dd2a10 round , 2026-12-23 , the " maybe fix the fixpoint and the oracle " ask ) : a per-def SUBGRAPH join ( each def 's join bounded by ITS OWN target -- the parameter ) can NEVER be a per-node word that composes -- the node 's word is bound by the node 's OWN target ( shallower for the users ) , so the user 's local join reads a word that is structurally MISSING what the user 's subgraph contains ( the intermediate targets ' subtrees -- the probe 's seed-55 class : d8 through d5 's target d4 ) . the two coherent forms : the LAYERED walk ( the per-hop target skips -- the compositional mirror of the local join , the words compose ) or the FULL closure ( the per-def walk , the static words , order-independent -- W ( d ) = join ( seed ( d ) , seeds of the bounded closure ) ) . the rule : when a definition says " the join of the subgraph " , implement it as the per-def WALK on BOTH faces -- never a local-join fixpoint on one face + the closure walk on the other ( the author 's own 7dd2a10 form failed exactly there : the windows 14 + 8 + 14 , the probe 4-in-157 ) . THE RIDER : the static words make the words differential ride EVERY draw -- the acyclic-only rule ( the twin fixpoints ) retires with the layered model .

THE VACUOUS NO-OP GATE ( the criterion round , 2026-12-23 , the chat ask : " your criteria should be that eger and fixpoint r the same " ) : a no-op gate over a MONOTONE join pins NOTHING about the from-scratch equality -- at the fixpoint every local join absorbs , so the gate stays green WHATEVER the alternative face computes from scratch ( the eager walked the def 's own row only -- a plain local join -- for rounds while the no-op gate held it " green " ) . the rule : the criterion for two faces of one computation is the DIFFERENTIAL -- build the alternative pipeline from the same seeds and compare the WORDS ( the pinned seat for the sharp class + the every-draw invariant ) . THE RIDER : a mutating check ( the no-op call that writes on a fail ) must NEVER sit before the comparison -- the mutation hides exactly the divergence the criterion exists to catch ( the comparison rides the PRE-call words ) .

THE LAYERED-WALK PER-HOP SKIPS ( the criterion round , 2026-12-23 , the eager walk fix ) : a worklist walk that mirrors a fixpoint of LOCAL joins must carry the local skips at EVERY hop -- the fixpoint 's join skips the TARGET arg at each level , so the walk 's descent from node x must skip x 's own target arg ; a plain transitive closure over-joins what the layered joins never see ( the probe classes : d12 turning pure through d8 's target d7 -- the fixpoint 's d8 skipped its own target at its level , the closure walked straight through it ) . the rule : when folding a fixpoint 's semantics into a one-shot walk , port the JOIN 's skips into the WALK 's descent -- the hop structure is the semantics , not an optimization . the same round 's other half : the drafted walk 's inner loop read the DEF 's row every pop ( the walk never left the first row -- the once-worklist silently deduped the repeat pushes ) -- a worklist whose descent reads the popped node 's row only descends ; anything else is a one-row loop wearing a worklist 's clothes .

THE LOCAL-FUZZ IS STILL A FUZZ ( the 816242b routing round , the author 's c2dfc3c scolding -- " u were supoosed to pull from upstream before compile/fuzz , but u didnt ... " ) : a pre-integration differential in /tmp ( the new header 's own 3000-round random forest harness ) ran WITHOUT a fetch first -- and the author 's five asks sat unread the whole time ( the lca-routing ask among them : the file was in graph/ , it had to move to opt/ , and the move re-shaped the whole round ) . the rule : a /tmp differential IS a fuzz round for the gate 's purpose -- the BEFORE-FUZZ fetch rides every local harness run too , not only the repo 's own fuzz driver ; the gate exists so mid-session asks reshape the work BEFORE the gates bake the wrong shape in .

THE DEAD AGENT 'S DISKS ARE LIVE ( the TUI-round fleet , the 2026-12-20
session ) : the metroload+coldsnap agent died on the context deadline
with NO final report -- but its FOUR deliverable files were already
written and CORRECT ( both TUs compile zero-warning on both compilers ,
all facts pass , both reports exist ) ; the instinct to relaunch the
" failed " pair immediately would have run a second author over the
same files and cost a full agent 's wall-time for nothing . the rule :
when a fleet member dies , FIRST inventory the disks for its
deliverables -- the missing piece is usually only the REPORT , and the
work needs only your own re-verification ( the exact gate pair ) , not
a rewrite . the corollary : numbers the dead agent would have reported
( e.g. its TUI frame counts ) must be read from the files themselves ,
never guessed .

THE CLANG-FORMAT VERSION DRIFT ( the fresh-box rebootstrap , the
2026-12-20 session ) : ` pip install clang-format ` now answers
23.1.8 , and the tree was formatted with an OLDER release -- the
blanket ` find mjz_lib ... | xargs clang-format -i ` ( the standing
command ) churns EVERY file ( ` };     // namespace` reflows and
friends ) , a thousands-line diff that buries the session 's real
work . the rule : on a fresh box , run the format on ONE untouched
file and diff FIRST ; a dirty answer means format ONLY the session 's
changed files , never the blanket pass ( the version note belongs in
this file 's tool-pathway section the same session , 0066d10 ) .

THE SCAN/FILL PAIRING ( the forward-pass review round ) : a CSR build
  pairs its prefix scan with its fill direction , and the pair is
  LOAD-BEARING -- the author 's own forward-pass edit landed an
  INCLUSIVE scan ( ` accumulate += x ; x = accumulate ` ) under a
  POST-increment fill ( ` edges [ nd [ p ]++ ] ` ) , which writes every
  row one seat high : the minimal ` parents = { 0 } ` sizes edges to 1
  and writes ` edges [ 1 ] ` ( ASAN-proven , csr.hpp : 1097 ) , and any
  kept edge lands in the NEXT row 's slots . the old backwards fill
  ( ` edges [ -- nd [ p ] ] ` ) is the one the inclusive scan pairs
  with . the fix is the family 's own EXCLUSIVE-scan idiom ( ` accumulate
  += std :: exchange ( index_ , accumulate ) ` -- the inversion kernel
  's own line , csr.hpp : 779 ) and then the forward fill lands the
  BEGINs canon with ASCENDING children . the rule : when a fill
  direction flips , re-derive the scan direction in the same edit -- the
  two are one contract , and the tripwire is a one-row probe under ASAN
  ( parents = { 0 } catches it in seconds ) .

THE MOVED-TREE INCLUDE RE-ANCHORING ( the forward-pass review round ) :
  the author 's re-home of ` mjz_lib / test_users ` into ` graph / test /
  test_users ` kept the OLD depth-two/three include spellings ( ` .. / ..
  / graph / base.hpp ` from the new three-deep seat resolves to a path
  that does not exist ) -- the commit that " fixed the includes "
  removed the std includes but left the relative ones one level short ,
  and the whole users / ux suites were unbuildable at the new home
  without -I flags ( the no-I contract 's own tripwire is the detector :
  the standalone driver compile failed immediately ) . the rule : a
  tree move re-anchors EVERY parent-relative include to the new depth
  ( 101 lines this round ) , and the no-I standalone compile of every
  moved aggregator is the acceptance gate -- plus the knob-order rule
  ( all_users.hpp rides FIRST , the aggregate_tuple knob ) is part of
  the move 's contract too .

THE FIXPOINT-ORACLE VALIDITY ( the coverage-refresh round ) : a per-def
  fixpoint verification is only an oracle when the def graph HAS a
  fixpoint -- a random CYCLIC def set ( phi v1<-v3<-v5<-{v2,v4}<-v5 )
  oscillates forever and the round cap exits MID-STATE , so the
  " every def 's rule holds " check fails on healthy kernels ( the
  first two fixes -- duplicate vars , then cyclic refs -- both failed
  exactly here ) . the rule : the fuzz draws references STRICTLY
  LOWER than the def 's own var ( the topological draw ) and the
  oracle is honest again . the cousin trap in the same round : two
  " shared value " pools drawn disjoint ( av in {-3,4} vs vb in
  {-2,3} -- no shared value , so the meet 's equal arm never fired
  and sat dark ) -- when a coverage target is an EQUALITY arm , the
  two pools must intersect by construction .

THE OUTPUT-DISPLAY BRACKET-EATER ( the eight-user round ) : the tool
  reads of ` MJZ_MAYBE_UNUSED  ` rendered `[aybe_unused]]` -- one bracket
  swallowed by the display layer , not the file -- and a WORKING fuzz
  header almost went into the record as " broken syntax " ( the file
  compiles clean , od -c shows both brackets ). the rule : a claimed
  syntax error in a file that the BUILD already accepts is a DISPLAY
  artifact until od -c ( or the raw byte read ) says otherwise -- never
  report a broken file the gate did not break on .

THE ORACLE-MUST-RIDE-THE-FACE ( the s90 round ) : the dirty-rows edge
  count was checked against the JUNK-DROPPED sum ( the oracle filtered
  , the face copies verbatim ) -- a fail that was the TEST 's bug , not
  the kernel 's . the rule : every oracle in a fuzz round must ride
  the SAME face it checks ( verbatim count for the verbatim builder ,
  filtered count for the filtered face ) -- a mismatch of filters
  between the two sides is always the oracle 's fault first .

## the tool pathways ( the other-components round -- the author 's
fc9357f / db45b5a + 0066d10 asks : every tool bootstrapped on this
box , its install pathway documented -- the future session must not
rediscover them )

### clang-19 ( the author 's own compiler -- THE strict-face tool )

RE-VERIFIED on the fresh 2026-12-22 box too ( the lca round : the spell
answers verbatim again , the aggregate battery + the fuzz driver both
compiled under it same-session ) . RE-VERIFIED on the fresh 2026-12-20 box : the four-deb spell below
answers verbatim ( clang 19.1.7 , resource headers included ) and the
full aggregate battery + fuzz driver compiles under it in ~3 min (
g++ 14.2 still OOMs that TU on the 3 GB box -- the standing split :
clang for the aggregate TUs , g++ for the per-file gates ) .

the box : Debian bookworm , NO root , NO apt access ( the dpkg
frontend lock is root-only ) , network UP . the spell : the
apt.llvm.org bookworm pool carries the .debs -- download + rootless
extract :

  B="19.1.7~%2B%2B20250114103228%2Bcd708029e0b2-1~exp1~20250114103334.78"
  mkdir -p /tmp/clang19 && cd /tmp/clang19
  for p in clang-19 libclang-cpp19 libllvm19 libclang-common-19-dev; do
    curl -sLO "https://apt.llvm.org/bookworm/pool/main/l/llvm-toolchain-19/${p}_${B}_amd64.deb"
  done
  mkdir root && for d in *.deb; do dpkg-deb -x "$d" root/; done
  root/usr/lib/llvm-19/bin/clang++ --version

THE TRAP : clang-19 alone is NOT enough -- the first compile dies at
cfloat:42 " float.h file not found " ( the resource headers :
stddef.h / stdarg.h / float.h wrappers live in
libclang-common-19-dev , NOT in the clang-19 package ) . extract all
four debs into ONE prefix . the LLVM 19 github releases have NO
x86_64-linux tarball ( only aarch64-linux / armv7a / x86_64-windows )
-- the deb route is the only one . clang works against the system
libstdc++ ( -lstdc++ like the author 's own line ) ; the aggregate TU
that OOMs g++ on this box compiles under it -- the full strict gate
now runs here .

### cmake + clang-format + 7z ( the pip route -- no root needed )

- cmake : ` pip install cmake ` -- the binary lands in the venv ( /home/z/.venv/bin/cmake
  , reachable as ` cmake ` on PATH ; ` python3 -m cmake --version ` also answers ) ;
  needed by the minijzc CMake build ( the fresh-box rediscovery : the venv survives ,
  the PATH may not -- spell the full path if ` which cmake ` answers nothing ) ; the
  hand-rolled lox/qhi Makefiles do not need it .
- clang-format : ` pip install clang-format ` -- the binary ; the box
  does not ship one ( minijzc 's cmake warns exactly this ) .
- 7z : NO p7zip binary on this box -- ` pip install py7zr ` ( 1.1.4 )
  then the python archive spell :
    import py7zr ; py7zr.pack_7zarchive ( "<name-withOUT-.7z>" , "<dir>" )
  ( the function APPENDS the .7z itself -- passing a name that already
  ends in .7z answers "<name>.7z.7z" , the new-components-fuzz round 's
  own stumble ) . verify the archive with SevenZipFile ( name ) .
  getnames ( ) + test ( ) before trusting it .

### the binary-inspection suite ( the 58abc2a round : ghidra + objdump + the stats spell )

- the disassembler floor : binutils objdump ships on the box ( the
  per-kernel stats spell : objdump -d -l --no-show-raw-insn + a
  python pass over the k_* symbols -- insns / loads / stores / jcc
  / backjumps / calls / vector / muldiv ; the spell lives at
  scripts/bininspect/extract_stats.py in the session archive ,
  the harness pattern at scripts/bininspect/g1_substrate.cpp :
  extern "C" noinline wrappers , an LCG so nothing folds , a
  volatile sink so nothing elides ) .
- llvm-objdump : rides the LLVM debs ( the llvm-19 PACKAGE is
  the one that carries it -- clang-19 + libclang-cpp19 +
  libclang-common-19-dev alone do NOT ; add llvm-19 to the
  four-deb spell ) . [ the every-function-fuzz round : llvm-19 IS in
  SETUP_DEBS now -- the --setup lane extracts all five , the lane 's
  early-out requires BOTH clang++ + llvm-objdump so a new deb lands on
  an old prefix too . ]
- gdb 13.1 ( the de968a2 ask : " 'No gdb' ? :( u can add that to the
  tools being installed in setup " -- NO root , NO apt , the rootless
  deb spell over the debian pool , the SAME shape as the clang-19 lane
  ) : the binary deb alone is NOT enough -- the embedded python + four
  runtime libs ride along . the eleven-deb spell ( the --setup gdb lane
  carries it verbatim , every + is %2B in the url , curl -o a SAFE
  local name -- -O saves the %2B LITERALLY ) :
    gdb_13.1-3 + libpython3.11_3.11.2-6+deb12u8 + libpython3.11-stdlib
    ( same ver ) + libpython3.11-minimal ( same ver -- encodings lives
    HERE , the stdlib deb alone answers " No module named 'encodings' "
    ) + libsource-highlight4v5_3.1.9-3+b1 + libbabeltrace1_1.5.11-1+b2
    + libipt2_2.0.3-1 + libdebuginfod1_0.188-2.1 + libdw1_0.188-2.1 +
    libboost-regex1.74.0_1.74.0+ds1-21 ( the package name carries a
    DASH : libboost-regex , NOT libboost_regex ) + libicu72_72.1-3
    +deb12u1 -- all ` dpkg-deb -x ` into /tmp/gdb13/root .
  the run spell : ` LD_LIBRARY_PATH=/tmp/gdb13/root/usr/lib/
  x86_64-linux-gnu PYTHONHOME=/tmp/gdb13/root/usr
  /tmp/gdb13/root/usr/bin/gdb ` ( without PYTHONHOME the embedded
  python prints its path-config complaint ; without LD_LIBRARY_PATH it
  does not load ) . gdb -batch -ex run -ex bt names the firing frame
  on every fuzz abort -- the 05fec20 stacktrace handler in the fuzz
  hpp covers the same ground WITHOUT gdb ( the execinfo backtrace +
  addr2line resolve the raw offsets offline ) .
- ghidra 12.2 ( the decompiler ) : the github release zip (
  570 MB ) + a JDK 25 ( ghidra 12 REQUIRES 25+ ; the box 's
  openjdk-21 is " unsupported " -- the Temurin 25 tarball via
  the adoptium API , rootless ) :

    curl -sL -o ghidra.zip "https://github.com/NationalSecurityAgency/ghidra/releases/download/Ghidra_12.2_build/ghidra_12.2_PUBLIC_20261016.zip"
    unzip -q ghidra.zip
    curl -sL -o jdk25.tar.gz "https://api.adoptium.net/v3/binary/latest/25/ga/linux/x64/jdk/hotspot/normal/eclipse"
    mkdir jdk && tar -xzf jdk25.tar.gz -C jdk --strip-components=1
    JAVA_HOME=$PWD/jdk ./ghidra_12.2_PUBLIC/support/analyzeHeadless <projdir> <name> \
      -import <binary> -scriptPath <dir> -postScript DecompK.java <out.c>

  ( DecompK.java decompiles every k_* kernel to C -- it rides
  the session archive at scripts/bininspect/DecompK.java ) .
  NOTE the box 's 3 GB RAM : headless analysis of a 5 MB binary
  takes ~2 min ALONE -- never alongside a compile ; the github
  /releases page is JS-rendered ( the asset URL comes from the
  expanded_assets/<tag> endpoint , not the page HTML ) .
- the honest tool verdict : objdump + the stats tables answered
  every codegen question the round asked ( the entries cite them )
  ; ghidra 's decompiler earned its keep on ONE spot-check per
  family at most -- install it for the decompiled-C view , not
  for the counts .

### the decompile PROCESS ( the 216cbe9 prettified-artifacts round -- the
full pipeline , end to end , so a future session can redo it )

THE PIPELINE ( six stations ) :

1. THE HARNESS ( per lib family ) : one .cpp per family in
   scripts/bininspect/ -- ` extern "C" __attribute__((noinline))
   uint64_t k_<name>(...) ` wrappers , each calling 1-2 lib faces
   with CONCRETE types ; the inputs built at RUNTIME by an LCG (
   ` lcg_s = lcg_s * 6364136223846793005ull +
   1442695040888963407ull ; return lcg_s >> 33 ` -- the compiler
   cannot fold them ) ; every result lands in a global
   ` volatile uint64_t ` sink ( nothing elides ) ; thin predicates
   looped rep 8+ . the k_ names ARE the symbol table handles --
   everything downstream keys off them .

2. THE BUILD ( both compilers ) : g++ -std=c++2a -O3 -g
   -march=native AND the clang-19 spell ( -fconstexpr-steps
   -fexperimental-library -lstdc++ ) . the -g IS the payload ( the
   DWARF feeds ghidra 's types + the objdump line info ) . the
   binaries must RUN exit 0 ( a parity exit 1 from the sink '
   s checksum is FINE -- it is data , not a crash ; do not let a
   ` && ` chain mistake it for a failure and skip the next build
   -- this exact slip once cost the gcc side a whole rebuild ) .

3. THE STATS PASS : python3 scripts/bininspect/extract_stats.py
   <binary> <outdir> -- the per-kernel table ( insns / loads /
   stores / jcc / backjumps / calls / vector / muldiv ) + one
   raw .asm per kernel . CAVEAT : the table counts only the
   k_ WRAPPER 's own body -- both compilers outline big template
   faces into weak bodies the wrapper calls ; when an entry needs
   the true kernel numbers , walk the call graph ( the agents '
   merge_outlined.py / face_stats.py shape ) or disassemble the
   outlined symbol directly .

4. THE GHIDRA PASS ( the raw C ) : analyzeHeadless per binary
   into a FRESH project dir ( mkdir it first -- analyzeHeadless
   aborts on a missing dir ) with DecompK.java as the postScript
   ( it decompiles every k_* function to C ) :
     rm -rf projX && mkdir projX && JAVA_HOME=/tmp/ghidra/jdk \
       ./ghidra_12.2_PUBLIC/support/analyzeHeadless /tmp/ghidra/projX pX \
       -import <binary> -scriptPath <the scripts dir> \
       -postScript DecompK.java /tmp/ghidra/gN_decomp.c
   THE 60-SECOND TRAP : DecompK decompiles with a 60s-per-function
   budget -- the WIDEST kernel of the round ( k_use_lists , 1382
   insns ) was silently LOST to it ( the file came back 12/13 ,
   no error ) ; the re-decompile with the budget raised to 900s
   recovered it . CHECK THE KERNEL COUNT against the harness 's
   k_ count -- a silent missing kernel is a missing kernel .
   RUN IT ALONE ( 3 GB box : ~2 min per 5 MB binary ; never
   alongside a compile ) .

5. THE SPLIT : the raw decomp .c is megabytes -- ONE FILE PER
   KERNEL or nothing downstream can read it :
     re.split(r'(?m)^// ==== (\w+) \(', text)  ->  <family>__<k>.c
   ( the split script rides scripts/bininspect/ ; the same split
   feeds the prettify agents AND any future re-pass ) .

6. THE PRETTIFY PASS ( the author 's actual ask : " fixing the
   naming and stuff , so its actual C " + comments ) : agents ,
   ONE FAMILY FILE PER AGENT , reading the SPLIT files one at a
   time ( the multi-MB unsplit files are what killed the first
   fleet -- an agent that reads a 2 MB file dies on its own
   context ) . the pass : rename the uVar/local junk to names
   derived from what each variable DOES + the harness 's own names
   + surviving DWARF names ; undefined -> uint64_t/int64_t/size_t
   ; int bools -> bool ; STL internals as /* comments */ ; gotos
   kept when the knot resists a clean spelling ; NOTHING invented
   ( uncertain names get /* name? */ ) . the agent ALSO writes the
   per-kernel header : what it measures , the lib faces , the
   one-line ALGO codegen verdict .

THE VERIFICATION STATION ( do not skip ) : the prettify pass is
generative -- it WRITES C , so it can mis-prettify . this round '
s audit pass found real defects in the prior agents ' files :
reserve-block sizes off by n+1 , wave-loop entry tests inverted ,
DSU union-by-rank tie directions flipped , an MCS bucket
off-by-one that wrote past the arena , a missing symmetric-mirror
store , a NULL-dereference spelling , wrong stack-frame arity .
the discipline : every file re-verified kernel-by-kernel against
the raw dump + the harness source + the lib header BEFORE it
ships ; the C files compile ( gcc -std=c11 -fsyntax-only ) as
the smoke test ; the folder README carries the provenance + the
kernel->face map . the artifacts ride the 7z UNCOMMITTED ( the
author 's own ruling : he strips them from history ; the folder
is gitignored ) .

### the non-graph headers ' include-map ( the competition round 's finds )

- mjz_lib/uintN.hpp 's standalone-include gap ( uint_to_ascci_ns0 ::
  int_to_dec lived DECLARED in uintN.hpp , DEFINED in
  mjz_uintconv.hpp -- the opt/distances.hpp class , found by agent_g 's
  stonegaze ) : CLOSED by the author 's f33ce36 split -- uintN_impl.hpp
  carries the fixed-width types ( the old body verbatim , own guard ) ,
  uintN.hpp is now the WRAPPER : impl + mjz_uintconv + uintdyn , so a
  lone include links everything ( the standalone probe + stonegaze
  without the conv include both verify ) .
- mjz_lib/byte_str/formatting/format.hpp : `format()` prints
  const char* args as POINTER HEX and std::string/std::string_view are
  not formattable by default ( integrals only ) -- the format object
  seat lives three namespaces deep ( agents A + B both hit it ) . the
  discoverability is the author 's call ; the competition 's usages
  show the working shapes ( mjz_format_line / the _fmt literal ) .

### valgrind + ASAN ( the 8a1a1c7 ask : the memory-debug toolchain , the flow-UAF round 's spells )

- valgrind : NOT installable on this box ( no root , no
  prebuilt binary in the allowed routes -- apt-get download
  answers package-not-found for the trixie valgrind deb set ;
  the tool is ABSENT and the spells below replace it ) .
- ASAN ( the clang-19 four-deb tree -- the WORKING tool ) : the
  resource libs do NOT ride clang-19/libclang-cpp19/libllvm19/
  libclang-common-19-dev -- the FIFTH deb is libclang-rt-19-dev ,
  and its payload lands under lib/clang/19/lib/linux/ , NOT under
  lib/clang/19/lib/x86_64-pc-linux-gnu/ where the linker looks :

    cd /tmp/clang19 && apt-get download libclang-rt-19-dev
    for d in libclang-rt-19-dev*.deb; do dpkg-deb -x "$d" rt/; done
    mkdir -p root/usr/lib/llvm-19/lib/clang/19/lib/x86_64-pc-linux-gnu
    cp rt/usr/lib/llvm-19/lib/clang/19/lib/linux/libclang_rt.*-x86_64.a \
       root/usr/lib/llvm-19/lib/clang/19/lib/x86_64-pc-linux-gnu/
    cd root/usr/lib/llvm-19/lib/clang/19/lib/x86_64-pc-linux-gnu
    ln -sf libclang_rt.asan-x86_64.a libclang_rt.asan.a
    ln -sf libclang_rt.asan_cxx-x86_64.a libclang_rt.asan_cxx.a
    ln -sf libclang_rt.asan_static-x86_64.a libclang_rt.asan_static.a

- usage ( the aggregate-TU spell , -O1 keeps the line
  attribution honest while keeping the 3 GB box standing ) :

    C19=/tmp/clang19/root/usr/lib/llvm-19/bin/clang++
    $C19 -std=c++2a -O1 -g -fsanitize=address -fexperimental-library \
         -ferror-limit=30 fuzz_driver.cpp -o fuzz_asan -lstdc++
    ./fuzz_asan --iters 30 --seed <the-seed>   # the UAF reports
                                               # alloc + free + read stacks

- the symbolization trap : ASAN prints ` invalid path to external
  symbolizer ` and UNRESOLVED hex frames ( llvm-symbolizer does
  not ride the debs either ) -- addr2line fills the seat , the
  system /usr/bin/addr2line reads the -g DWARF fine :

    addr2line -e fuzz_asan -f -C 0x4a26b1 0x287c9e ...   # the frames

- the glibc route ( no rebuild at all -- the triage tools ) :
  MALLOC_CHECK_=3 ./binary ( glibc 's own metadata check --
  catches some corruptions WITHOUT ASAN but CHANGES the heap
  layout , so a layout-dependent detonation may go silent ) ;
  stdbuf -o0 -e0 ./binary ( a SEGV mid-run with piped stdout
  LOSES the buffered markers -- the " last section " in a plain
  run is a lie , re-run unbuffered before trusting the tail ) .
- the layout lesson ( the flow_value_of_ find ) : a UAF that
  reads freed-heap bytes as row bounds can answer " 0 " for
  hundreds of thousands of checks and detonate on ONE seed --
  the pristine-tree bisect ( stash , rebuild , rerun the seed )
  is the first move when a fuzz crash appears mid-refactor : it
  separates YOUR change from the latent bug in minutes .

### gcov ( the author 's 7f85367 ask : the install + usage tip )

- install : NOTHING to install -- the box 's g++ 14.2 SHIPS the
  gcov suite ( /usr/bin/gcov + gcov-dump + gcov-tool , the
  gcc-14 package carries them ; a rootless pip/apt fallback does
  not exist for gcov -- it rides the compiler ) . clang 's twin
  rides the llvm debs ( llvm-profdata + llvm-cov ) -- the same
  /tmp/clang19 prefix carries them .
- usage ( the header-only-lib spell , gcc side ) : compile the
  driver TU with ` --coverage ` at -O0 ( line attribution is
  honest there ; -O2 merges lines and the per-line counts lie ) ,
  run it once , then read the .gcda :

    g++ -std=c++2a -O0 -g --coverage /tmp/probe/agg.cpp -o /tmp/probe/agg
    /tmp/probe/agg                       # writes agg-agg.gcda next to the binary
    cd /tmp/probe && gcov agg-agg.gcda   # the TU 's own report ;
                                         # every included lib header gets its
                                         # own <header>.hpp.gcov line report

- the header-only caveat : the .gcov files land in the RUN
  directory named after the INCLUDED headers ( mjz_lib/graph/...
  paths in the notes file ) -- ` gcov -o . ` from the run dir
  picks them all up ; the COVERAGE.md snapshot ( 95.21 % ) came
  from exactly this spell over the aggregate TU .
- the no-clean-run trap : a stale .gcda from a PREVIOUS run
  silently merges into the next report ( --coverage APPENDS ) --
  ` rm -f *.gcda *.gcno ` between runs or the counts lie .

### the driver pattern ( the author 's 0066d10 : the repo keeps .hpp
only -- the tiny .cpp wrapper is never kept -- the minimal recipe )

every suite header carries a run function ( the shape the aggregate
documents ) ; the driver TU is THREE lines and lives OUTSIDE the
tree ( /tmp ) -- an absolute include keeps the repo clean :

  printf '#include "/path/to/repo/mjz_lib/graph/test/alllib.hpp"\nint main(){return mjz::graph_ns::test_ns::run_all_graph_tests();}\n' > /tmp/probe/agg.cpp
  clang++ -std=c++2a -O2 <the strict flag set> /tmp/probe/agg.cpp -o /tmp/probe/agg && /tmp/probe/agg

the same shape runs ONE usage header ( include the one you want ,
call its run function ) or the users aggregator (
mjz::users_ns::run_test_users_suite ) . the quoted include is a TRUE
RELATIVE path from the TU when the TU sits inside the repo , an
absolute path when it sits in /tmp -- either way NO -I flags ( the
no-I contract holds at the TU level too ) .


THE PARALLEL-AGENTS DIFF ( the eight-user round ) : eight contextless
  agents writing eight files in ONE folder is safe ( disjoint files ,
  no shared state ) , but the non-inline-definitions trap is the ONE
  thing every agent missed -- a header with a plain ` int run_x ( ) `
  is a single-TU program today and a multiple-definition link bomb the
  day a second TU includes it ( the battery is one TU ; the ODR probe
  with two TUs is what caught it ) . the rule : the integration gate
  for agent-written headers is the TWO-TU ODR probe ( include-everything
  TU x one-caller TU , link ) , not the single harness run .

THE ORDERING-INTUITION TRAP ( the idfex round , measured twice ) : " i
think pq makes it so that we avoid visiting unwanted edges " -- the
intuition is about ORDER , the cost is a SET : the entered-row set of
a worklist walk is order-independent ( the pq twin read EXACTLY the
fifo 's entries , 3200 / 3200 per seed , two separate probe runs ) ,
so the visited-skip bit is the guard that matters and the priority
order buys NOTHING in reads while paying ~15-16 heap ops per query .
the rule : an ordering claim about avoiding visits is a SET question --
measure the reads before paying the log factor ; the only lever that
cuts reads is cutting what the ROWS carry ( the condensation ) , never
the pop order .

THE COUNT-PREFIX-FILL CURSOR-AS-INDEX ( the s85 round ) : reading the
  `edge_count += std::exchange(slot, edge_count)` prefix loop as
  "nodes_index[j] = start of row j" is HALF the story -- the fill then
  ADVANCES the same slots (`nds[edge]++`), morphing the starts into the
  ENDS, and the trailing `pop_back` drops the total : the final
  nodes_index[0..k) is [0, end_0, end_1, ...] = the BEGIN-only canon by
  construction , NOT by the prefix loop alone . a hand-trace that
  ignores the fill 's increments " proves " the array shifted ( it
  doesn't) -- trace the WHOLE kernel or run the probe ( the
  probe_exchange pattern : 12 lines answer in seconds what an hour of
  exchange-tracing muddles ) .

THE UNTESTED ADDITION LADEN ( the s85 round ) : the author 's 76ba63e
  landed FOUR new scc faces that had NEVER COMPILED ( a `return ret_;`
  against a declared `ret` -- the whole include chain fails , the
  battery TU dies at the first instantiation ) , plus the analysis
  count keyed on `edge.to` while the fill buckets by `edge.from` (
  row sizes = in-degrees , fills = out-degrees -- an OOB heap write on
  any graph whose component in-degree differs from its out-degree ,
  i.e. nearly every graph ) , plus a missing return in the canon face
  kept alive only by a discarded `ranges::remove` and the -1 sentinel
  fill . the signature of the pattern : the commit 's diff ADDS
  template bodies with zero new tests -- instantiate FIRST ( the
  battery TU build is the gate ) , then read the count / fill KEY
  AGREEMENT before trusting any count-prefix-fill port .

THE RAMPED-SCHEDULE GATES ( the seeded-ramp round ) : a time-varying
  alpha makes the potential NON-COMPARABLE across rounds -- the
  quiet-round gate and every monotone pin ( potential <= the start )
  are the FIXED schedule 's own ; the ramped pins ride the full cap ,
  the end alpha , and the seed 's exact F0 == | E | instead . AND the
  EDGELESS draw : a fuzz graph with zero edges early-returns the
  descent before the seed block -- the ramp pins need the pairs gate
  or they fail on the empty draw ( the first s84 smoke run failed
  exactly there ) .

THE ONE-PASS DEGREE-INIT UNDERFLOW ( the semicolor round ) : merging
  the two-pass subset init ( mark every member , THEN count the
  degrees ) into one pass under-counts the not-yet-marked neighbors ,
  the later per-arc removal decrements underflow past uintlen_t-huge ,
  and the max-degree loop NEVER satisfies its break -- a silent
  29-million-iteration hang the fuzz caught only at iteration 2 . the
  two passes stay two passes ( or the epoch stamp below ) .

THE PARALLEL-ARC NEIGHBOR SET ( the semicolor round ) : a CSR row with
  DUPLICATE targets makes the neighborhood a MULTISET -- every
  per-neighbor accounting ( the degree decrement , the parity DFS )
  fires the duplicate twice and the bookkeeping goes negative . the
  epoch-stamped walk ( hit [ x ] == epoch dedups inside the loop , the
  counter++ per user ) is the family 's own answer ( layout.hpp 's
  trick , now in semicolor.hpp too ) .

THE CONSTEXPR-VECTOR KAT ( the semicolor round ) : a constexpr
  VARIABLE of std::vector type cannot persist ( the constant
  initializer 's operator new is the error ) -- run the whole
  pipeline INSIDE a constexpr lambda and static_assert the SCALAR
  verdicts out of the evaluation ( every vector dies inside it ,
  the transient-allocation rule ) . the AES KATs return scalars for
  exactly this reason .

THE HEX-LITERAL CONSTANTS TRAP ( the semicolor round ) : two ways a
  hex float lies . one : 0x1.71547652B82FEp+1 is the DOUBLED log2 ( e )
  ( the correct spelling is p+0 ) and the exp built on it was off at
  1e-7 . two : a mask literal with SEVENTEEN hex digits truncates
  silently under -w ( the ln2_hi mask ) . every hex float constant
  must be validated against a known decimal BEFORE the math that
  rides it ( the published-wins rule , now for math constants too ) .

THE CLIQUE-IS-NOT-VECTOR-3-COLORABLE ( the semicolor round ) : the
  vector ( 3 + eps ) -coloring SDP feasibility contract only holds
  for 3-colorable inputs -- a K4 's simplex bound is -1/3 , ABOVE the
  -1/2 + eps target , and the tau check on a clique fails LEGITIMATELY
  ( the first fuzz draft did exactly this with K4 ) . the tau gates
  ride the 3-colorable shapes ( C5 , the bipartite family ) .

THE GREEDY-READS-RAW-ROWS ( the semicolor round ) : color.hpp 's
  greedy is MAIN-BORN and indexes colors [ j ] for the RAW row targets
  -- junk targets OOB ( the ASAN catch ) . a fix-branch face that
  wants a junk-tolerant palette bound computes the degree upper bound
  in-kernel ( max clean out-degree + 1 ) instead of calling the
  greedy at all .


GCC ASAN+UBSAN make the constexpr path pointer math not work


MSVC RARELY MISCOMPILES with BIG binaries


the square braket is not rendered in ANSI display ( <- MUST READ ,
  confirmed AGAIN by the 16a2fed round : the phantom ` in] = 1; ` --
  od the bytes before believing a syntax break -- and AGAIN by this
  session , TWICE : census.hpp 's ` inner[h] ` / ` nest[headers[j]] `
  ate their brackets in every non-od face -- the display eats them
  INTERMITTENTLY , python repr included ; every patch this session
  went through exact-byte python with loud misses )
the fetch line names only the TIP -- a multi-commit move hides
  behind it ( the ed3b6c3 round : 2d1f48d rode in unseen ) -- always
  list ` git log old..origin/fix ` before judging
the author 's re-takes : the docs stay blob-identical ( seven rounds
  now ) , but the CODE re-take broke THREE times ( the insert probe +
  the transform_view operator[] + the MJZ_AL_LM keyword ) -- build his
  exact tree BEFORE choosing , every time . round NINE ( this session )
  : the re-take MOVED the opt family to graph/opt/ without fixing the
  hook or base.hpp 's include -- the family was silently
  unreachable ; probe the include chain compiles before anything
  else , every time . round TEN : the WHOLE HISTORY was rebuilt
  ( 4f11852 ) -- ` git merge-base --is-ancestor <old-tip> origin/fix `
  answers NO on a rebuild ; classify by CONTENT ( the port sites )
  , not by hashes

THE GCOV -T CWD TRAP : the gcov source paths are relative -- a parse
  run from the wrong cwd answers VACUOUS EMPTY reports . the gcov_lib
  parser also hardcodes the build at /home/z/cov -- keep cov_report.sh 's
  default outdir .


the 4GB box OOM trap : a full strict -O1 build of the whole test
  tree in one TU gets cc1plus KILLED -- build the runnable battery
  at -O0 -w , and do the strict warning face as -fsyntax-only . the
  ASAN face on the full TU OOMs the same way -- a focused standalone
  probe TU ( include graph_fuzz.hpp , call the one section with the
  failing seed ) is the sanitizer pattern that fits the box


a TEMPLATED half-port only breaks at INSTANTIATION : the 883c987
  re-take left inverse.hpp 's inv_forest_fill_ firing the 2-arg
  edge-id place while 12 of its own riders kept the stale 3-arg
  spelling -- the String battery instantiates less than minijzc
  does , so the break surfaced only in the consumer 's build (
  two sessions of green gates between ) . keep the minijzc build
  green as a second instantiation oracle , and probe deep
  instantiation ( instantiate_check.hpp ) when a re-take touches
  templated callback families .


the reference-walk filter lesson ( the s76c round ) : a
  differential 's independent walk must start from the KERNEL 's
  own root filter ( idom == self || idom == -1 here ) , never a
  walk-every-node face -- the first draft mis-pinned both the
  intervals and the depths , and the standalone focused-TU probe
  settled it in minutes ( the OOM-safe pattern again )


a "." COMMIT MAY CARRY REAL CONTENT : f81c50a 's message was the
  empty dot but the diff was the whole re-take ( s54 's dcount line
  died in the re-format , the build broke ) -- " the empty commit is
  a prompt " means read the DIFF , never assume the tree is unchanged


the born-ness trap ( the s74b round ) : a route VALUE cannot tell a
  born block from an inherited one ( both engines inherit born ids
  into the same 2+k space ) -- the identity of a routing answer is
  its recursive birth tuple , and a seen-row indexed by block must
  be SIZED by the block count ( the site-count-sized row OOB 'd and
  poisoned the sibling checks -- two hours of segfault bisecting
  before the classification rethink )

THE ALGO LINE-REF DRIFT ( the dcrx round ) : the catalog 's "-- line NNN"
  citations go stale EVERY upstream landing , and the drift-NOTE
  convention ( " refs below drift by +13 " ) only holds for ONE
  insertion -- two landings at different depths drift the file
  NON-UNIFORMLY ( the csr.hpp refs sat +103 .. +226 off , three
  rounds ) . RULE : when a round touches a file 's ALGO section ,
  RE-ANCHOR every citation in that section to the current file ( the
  rep ( ) counter in the re-face script refuses a stale pattern --
  a zero-match is a missing entry or a moved member , never
  " close enough " ) .

THE GATE-COMMAND TYPO ( the dcrx round ) : minijzc 's build/Makefile
  runtests spelled ` ./build/minijz demo --quiet ` -- the CLI wants
  ` --demo ` , so the gate printed " cannot read 'demo' " and failed
  EVERY time it ran . a gate that was NEVER green quietly rots :
  the fix rides the Makefile now , and any " gate command " that
  predates a CLI change must be re-run , not assumed .

THE UNDIRECTED-INPUT CONTRACT ( the fcx round ) : the mst / cut /
  matching / biconnect families are UNDIRECTED-input algorithms --
  feeding them the one-direction CSR is malformed input ( the
  blossom kernel HANGS on it ) . build the symmetric twin with
  make_basic_undirect_forest_from_directed ( the s45f-fuzzed kernel )
  AND key the weights per ENDPOINT PAIR ( the mirror arcs of an
  undirected edge must agree -- per-SLOT weights break the mst /
  gomory-hu contract and the faces legitimately diverge on them ) .

THE REDUCIBLE-INPUT CONTRACT ( the fcx round ) : the rmas reducible
  family assumes a REDUCIBLE graph -- a back edge to a REACHABLE
  ancestor is NOT enough ( a forward edge into the cycle 's body
  makes a 2-entry cycle and the reducible kernel loops forever ,
  reproduced on rows [3][2][3,1][2] ) . the back edge must target a
  DOMINATOR of its source -- the fuzz builds them via the
  brute-avoidance dominance test ( nb is tiny ) .

THE WEIGHT-FACE SPELLING ( the fcx round ) : the _events faces probe
  the weight callback with PRVALUE ids ( they need a CALLABLE --
  a lambda ) while the plain faces take the RANGE ( the vector ) .
  mixed spellings fail the requires clauses ; and bounds ( ) on a
  basic_index_range_t answers ( BEGIN , END ) -- not ( begin , len ) .

THE BUFFERED-OUTPUT TRAP ( the fcx round ) : a piped fuzz run is
  BLOCK-buffered -- the tail of a killed run shows the last FLUSHED
  line , not the current section ( a "hang" can be a truncated
  200-iter run ; the sNN sections after the last print simply print
  nothing ) . judge hangs with stdbuf -oL + per-section markers ,
  and check the CLI arg meaning first ( ` runner 1 5 ` is NOT
  1 iteration -- the flags are --seed / --seconds ) .

THE EMPTY-DEAD INSTANTIATION ( the coverage-increase round ) : a fuzz
  round 's degenerate face ( the empty graph , the zero ranges , the
  empty board ) rides its OWN inline lambdas -- that closure set 's
  kernel instantiation only ever sees the early return and its whole
  body sits dark forever ( the 7cfc78b report mis-read this as
  " experimental arms that never fire " -- schedule 's 253 dark
  lines were two EMPTY-FOREST instantiations , not dead code ) . the
  fix : HOIST the closures to named locals and feed the SAME
  instantiation BOTH the degenerate and a live shape ( s18 / s19 /
  s26 / s34 / s36a / s59 / s63 all carry the pattern now ) . a NEW
  lambda at a new source line is a NEW closure type -- a fresh
  " live " call with fresh lambdas lights nothing .

THE GCOV FILE FORMS ( the coverage-increase round ) : ` gcov -t `
  prints to stdout and writes PLAIN .gcov files ( no function
  sections ) -- the per-instantiation analysis needs ` gcov -f -b `
  . and a one-step ` g++ --coverage x.cpp -o x ` loses the named
  .gcno ( temp-object naming ) -- compile to a NAMED .o in the run
  directory , then link , or the gcda answer is "stamp mismatch" .

THE CLEAN-ROWS CONTRACT , THE HARD WAY ( the coverage-increase round
  ) : the dag-shortest-paths kernel rides the shared kahn face whose
  contract is CLEAN rows -- a "live entry" call with junk targets (
  4 , 9 >= n ) walks the in_degree row OOB and SEGFAULTS ( the
  degenerate round 's junk-g face was only ever safe behind the junk
  ENTRY that settles everything unreached BEFORE the rows are
  touched ) . the junk targets ride the OTHER distances faces only .

THE TYPED-FROM-MEMORY CONSTANTS TRAP ( the aes round ) : two ways a
  " reference " lies . one : constants typed from MEMORY ( the
  inv_mix_columns rows were typed 11 14 9 13 / 9 13 11 14
  -- the FIPS inverse circulant is 9 14 11 13 / 11 13 9 14 ) ;
  every nontrivial constant MUST come from a generated or published
  source , and the published one wins ties . two : the reference
  ITSELF must be verified first -- python 's pow ( a , 254 , 256 )
  is INTEGER modpow , NOT GF ( 2^8 ) exponentiation , and the
  sbox it " derived " had every even entry 0x63 ( a plausible-looking
  wrong table -- row 0 read 63 7c 63 96 63 67 ... ) . pin the
  reference against a PUBLISHED table ( the FIPS sbox row , the
  C.3 ciphertext ) before trusting anything downstream of it . the
  localization pattern that paid : the named-step debug probe (
  schedule / ark0 / rd1 / rd2 / output each dumped + compared
  against a second , now-verified reference ) -- and a
  constexpr-variable dump tells compile-time and runtime answers
  apart in one run .

THE BE-WORDS FIRST INSTANTIATION ( the aes round ) : nothing in the
  repo had ever instantiated uintN_t under a big-endian-words
  version before the AES test did -- and the strict warning face
  fired -Wsign-conversion INSIDE uintN.hpp 's own BE branch (
  `(word_count - 1) - i` under an INT argument ) . the trigger is
  the int-literal nth_word call ( nth_word ( 0 ) / nth_word ( 2 ) )
  -- always pass uintlen_t into nth_word ; the lib 's own
  internals stay clean ( they spell uintlen_t ) , and the warning
  dies at the call site without touching uintN.hpp .

THE GREEN-BUILD LYING-DOCS TRAP ( the 99bcd55 round ) : a re-land
  can carry the round 's DOC edits but DROP its NEW FILES ( the
  git-add-u shape , now THREE for three : the nine corpus files ,
  the aes trio ) -- and the tree still BUILDS GREEN because the
  __has_include guards hide the absence , while ALGO documents
  functions the tree does not carry . a green build is NOT an
  absorbed round : grep every file the docs CLAIM against the tree
  ( the doc-claims-vs-tree check ) before the loop closes . and
  when a re-restore must be rebuilt from the docs : the ALGO
  complexity line IS the contract ( the 13-mul gf_inv chain , not
  the 15-mul loop ) , and every pin rides a generated or published
  source -- the display-split pin typing ( 1a5da4c1 mis-split as
  1a a5 da 4c ) is caught only by a MECHANICAL diff against the
  oracle 's bytes , never by eyeballing .

THE MOVED-FILE RE-LAND ( the 635b3d6 round , the FOURTH drop ) : a
  re-land can DELETE a file from its old home while its companion
  umbrella edit names a NEW home the commit never adds -- the
  deletion rides git-add-u , the new path needs a fresh git-add and
  dies . the signature : an include REMOVED from one umbrella and
  ADDED ( same spelling , __has_include-guarded ) to another , plus
  an all-minus file deletion in the stat . the remedy : restore at
  the home the UMBRELLA names ( not the old one -- restoring at the
  old home quietly reverts the author 's own move and leaves his
  edit dark ) , repoint the direct includers , re-anchor the docs .
  AND the mid-loop payoff : the author may land his OWN new-home file
  minutes later -- possibly a full REDESIGN , not the restore 's
  content ; merge it in ( --theirs ) and rewire the companions to HIS
  faces ( published-beats-regenerated ) . the restore 's value is
  holding the home + the gates , never the bytes .
  and the vendor corollary : a fresh minijzc clone carries NO
  mjz_lib ( it is gitignored , it rides the zip ) -- the re-vendor
  from the restored tree is always the first minijzc task , and the
  AES battery must be re-run against the VENDORED copy too ( the
  vendor is the face minijzc compiles , not the String tree ) .

THE SILENT CONTRACT DRIFT ( the 2c586a8 round ) : an upstream push
  can carry a SEMANTIC change in a kernel with no commit message to
  say so ( the "." bodies ) -- the author 's canonicalize() refactor
  also moved the mechanical condensation to the crossing-only contract
  ( the intra-scc arcs now drop AT THE BUILD ) while every consumer
  ( the battery 's KAT , the fuzz oracle , the ALGO entries ) still
  spoke the retired self-loop-preserving contract . the signature :
  the battery fails to COMPILE on a clean upstream state ( the KAT 's
  static_asserts are the tripwire -- mech_edges 3 vs the code 's 1 ) ,
  the fuzz fails checks on the FIRST seed . the remedy : the author 's
  CODE is the newest authority ( the filter view is deliberate ) ,
  migrate every consumer to the ruling , probe-verify any new KAT
  numbers BEFORE writing the static_asserts , and re-state the ALGO
  entries in the current-contract voice ( no history ) . the
  step-loop 's " inspect that " means RUN the gates first -- a fetch
  that answers " behind 1 " is not a no-op .

THE PURE-DEFINITION ORACLE TRAP ( the pipeline round ) : an oracle
  written from the TEXTBOOK definition can disagree with the kernel 's
  OWN contract on exactly the shapes the textbook never names -- the
  s88 natural-loop flood caught it twice in one window . one : the
  self-loop seed ( the textbook loop seeds u onto the stack , but
  u == h re-floods the header 's OUTSIDE preds into the loop -- the
  kernel 's `work_stack[u] & 1` skip is the discipline ) . two : the
  unreachable outside pred ( a node the entry never reaches but that
  hangs into the loop region floods in under the pure definition ,
  while the kernel 's interval filter walks only preds the header
  DOMINATES -- the flood IS the dominated world , the contract ) .
  the house already knew : the s12b round deliberately kept its
  natural-loop oracle WEAK ( every member reaches its header ) instead
  of exact -- read the existing round 's oracle strength BEFORE
  writing a stricter one , the weakness is often the recorded
  contract . and the first-draft hand pins died the same way ( the
  DF self-member , the timed-not-zero unreachable intervals , the
  loop-count-vs-node-count ) : pin against the brute oracle 's
  OUTPUT , never from memory .

## the version_v-default round ( the defaulted-NTTP sweep )

- **the defaulted-NTTP sweep ( the version_v-default round )** : adding `= version_t{}` across a family looks mechanical and is NOT -- four rules bite : ( 1 ) the default rides the FIRST declaration only ( a repeated identical default on the re-declaration is a hard error , the forward declarations own it ) ; ( 2 ) out-of-line member restatements ( `basic_forest_t::make_inv` and friends ) can NOT carry it -- the class 's primary declaration does ; ( 3 ) class and alias templates only when EVERY trailing param has a default ( the trailing rule -- single-param result structs fine , `<version_v, payload_t>` structs unfixable without an API change ) ; ( 4 ) the one seat where a default CHANGES resolution : opt/apply.hpp 's versioned twin faces an unversioned ABBREVIATED twin , and the default makes every bare `calculate_row_shifts(...)` call ambiguous -- the compile gate caught it in the first rebuild . the sweep rule : classify every seat ( function / class / concept / member-restatement / twin-pair ) BEFORE the mutation , then let the aggregate build be the tripwire . the classification script + the dry-run report ride the session archive .

## the diverse round 's lessons ( the eight non-toposort users )
- **the standalone-include discipline** : matching.hpp used `none_v`
  30 times but never included `graph/opt/base.hpp` ( its only include
  was csr.hpp ) -- every OTHER opt/ header either includes base.hpp or
  never names `none_v` . a header that uses a sibling's coin ALWAYS
  includes the sibling itself -- the battery 's aggregate TU can mask
  the gap for years ( it never failed there ) . the probe that catches
  it : compile the lone include , not the aggregate .
- **the opt_ns namespace wall** : five of the eight users hit
  ' calculate_X was not declared in this scope ; did you mean ...
  mjz::graph_ns::opt_ns::calculate_X ? ' -- the QUICKSTART preamble
  ( `using namespace mjz::graph_ns`) is honest for the core family
  and silently insufficient for the whole opt/ half of the lib . the
  doc line is paid ; the re-export question is the author 's call .
- **the caller-only mirror convention** : " undirected = both
  directions in the rows " lives in fuzz comments , not docs -- and
  a one-direction graph does not fail loudly , it answers a DIFFERENT
  ( plausible ) question . every undirected-consumer face is one
  bad-but-compiling call away from a wrong answer ; the cheap fix is
  the quickstart warning line , the honest one is the mirror builder
  riding the doc .

- **the stale-fuzz-oracle class ( the 12-18 round )** : when the
  author CHANGES a face 's semantics ( the 9973b94 canon flag --
  is_canon_graph now allows parallel arcs by default ) the fuzz
  pins written against the OLD semantics go stale the same minute .
  symptom : one fuzz window fails on a seed nobody touched . fix :
  the oracle mirrors the NEW contract ( two oracles -- canon =
  sorted-with-parallels , strict = sorted-AND-unique -- checked
  against their own faces ) , never one oracle against two faces .
- **the lying requires-clause ( the 12-18 round )** : a clause can
  name an argument type the body never passes -- a clause-typed
  callback passes the concept check and dies ~100 lines deep in the
  instantiation . you cannot fix it with a placeholder ( requires-
  expression parameters reject `auto` -- gcc says "placeholder type
  not allowed in this context" ) ; the only honest fix is making
  the BODY pass a spellable type ( the span-buffer ) so the clause
  can tell the truth . the tell : every in-tree caller spells
  `auto&&` because the documented type never worked .
- **the include-set blind spot of the aggregates** : a header that
  only ever compiled behind alllib_import.hpp ( the fuzz harness )
  hides its missing includes the same way the battery TU hides
  them -- the STANDALONE one-include TU is the only gate that
  catches the class ( dot.hpp , matching.hpp -- now two sightings ) .
  every new component gets the lone-include check in its round .
- **the subagent deadline discipline ( the 12-18 round )** : eight
  heavy contextless agents launched at once -- two finished in
  budget , six hit the wall with their CODE done and their REPORTS
  missing . the continuation pattern ( a focused agent inheriting
  the file : verify + mutation check + standalone check + write the
  report ) recovered all six honestly -- the discovery trail rides
  the file 's own comments . the budget lesson : one agent = one
  usage = one report ; split the session when the wall approaches .

## the interactive round 's lessons ( the a80cb75 substrate + the 32-project competition + the linear kernel )

THE BOX-RESET RESTORE PATH ( the 3aa927b reality , proven live ) : the
  recycle hit THIS session 's start -- the repo at /home/z/my-project/
  String was a bare one-commit shell , the download/ folder SURVIVED .
  the restore : ` pip install py7zr ` ( it survived in the venv ) ,
  then py7zr . SevenZipFile ( download/String_fix_archive/
  String_fix_full_repo ) . extractall ( /tmp/extract ) , then move the
  String/ content ( INCLUDING .git ) back into /home/z/my-project/
  String/ and keep the download/ folder inside . the extracted repo
  was branch fix , clean tree , every protocol file intact -- THE
  7z IS THE STATE CARRIER ( and the NORMAL ZIP the author asked for
  rides next to it for the py7zr-less future self ) . the rule :
  the archive + the zip land in download/ EVERY session , the name
  carries the date + the round tag .

THE PROGRESS-FILE CHANNEL ( the 41dd844 ask : " any way to get
  updates on the progress while they do stuff " ) : the subagent
  channel BLOCKS until the launch dies -- no live window exists
  through the tool . the answer that worked : every agent writes
  PROGRESS.md ( one line per deliverable , the facts/fuzz numbers as
  they land ) , so the DISKS carry a live progress log the author
  can read ; the fetch + inventory moments between launches relay
  it . the author 's own reads then steered nothing mid-fleet -- but
  the file made every resume pass instant ( read PROGRESS.md ,
  continue exactly where the predecessor died ) .

THE BATTERY-TU OOM SPLIT ( the 3GB box ) : the battery TU ( alllib )
  + all 32 interactive usage headers in one translation unit KILLS
  both clang-19 and g++ mid-frontend ( " unable to execute command :
  Killed " ) -- and a SECOND back-to-back aggregate compile can
  OOM EVEN when the first passed ( the memory does not drain
  between calls ) . the split : the interactive suite keeps its OWN
  TU ( the gallery include , ~1 minute under clang ) , the battery
  keeps its 16 ; the judge TU ( the 32 headers + the host )
  compiles fine at ~1.5 min -- it is the battery 's OTHER weight on
  top that tips it . the rule : one aggregate TU per box-session ,
  never two big compiles back to back in one call chain .

THE OPCODE-SEAT CONFLATION ( the linear kernel 's fuzz catch , the
  5th-iteration find ) : the analysis word serves DOUBLE duty -- the
  SEED carries the instruction 's opcode ( add / copy / select ) ,
  the FIXPOINT carries the analysis class -- and a classify that
  reads the seat from the EVOLVING current value re-interprets the
  refined class as an opcode ( copy-of-const becomes a const-op
  instruction on the next visit , then a dependent-const , never
  settling right ) . the rule : the opcode + the phi condition ride
  the IMMUTABLE seed copy , only the args read the evolving state ;
  re-invoking the kernel with its own OUTPUT is out of contract (
  the analyses would be read as opcodes ) -- the ALGO entry + the
  TODO note carry it .

THE PHI-CYCLE FIXPOINT SPLIT ( the author 's own 1a42000 ruling ) :
  " real SSA def graphs are acyclic " is FALSE -- the def graph is
  cyclic through the PHIS ( the loop-carried values ) , and on those
  cycles the select OPCODE seeds are INCOMPARABLE lattice elements
  ( select vs add -- join_op says pure when combined ) so the seed
  state is not monotone : the worklist ( gauss-seidel ) and the
  recompute-sweep ( jacobi ) can settle on DIFFERENT legitimate
  fixpoints ( the transient select seat escalates one and not the
  other ) . the author 's answer : the compcost priority ( the costs
  non-equal ) gives the canonical lower bound . the fuzz rule : the
  element-wise differential is an ORACLE for the acyclic draws only
  ; the cyclic draws keep the stability + the invariant checks ( the
  impure spread , the copy transparency , the count honesty ) .

THE DEAD-FLEET DISCIPLINE ( proven the THIRD time ) : nine launches
  died on the ~12-minute deadline this round ; every resume read
  PROGRESS.md + the disks and continued -- agent A took THREE
  resumes ( each dead disk one project further ) , agent E died
  right before its report with all four projects verified , agent
  B 's finisher rewrote its verification block honestly . the disk-
  first instruction ( write each file the MOMENT it is drafted ,
  priority order : the usage files , the aggregate , the report )
  is what the fleet needs to survive -- never idle-verify before
  the deliverables are on disk .

THE SEAT-CONFLATION 'S FULL SHAPE ( the consensus-model round ) : the
opcode / the phi 's condition / the analysis class all share the one
word -- the ONLY safe design is the seed split : the kernel keeps an
IMMUTABLE copy of the caller 's input ( the opcodes + the conds ) and
the fold reads the class + the dispatch from the SEED , the roots from
the evolving words . every early-out must then also read the seed : a
terminal check on the EVOLVED word ( " is_impure already , return " )
bakes stale answers the fold can never revise ( the jacobi oracle
catches it as a differential split within two sweeps ) . the same for
the copy chain : it must re-derive from the SEED 's own target every
fold , else the chain 's product ( a const ) rides the word and the
next fold degrades it ( copy-of-const becomes dependent-const ) .

THE COND-COVER ( the consensus round ) : the phi 's condition rides
the seed 's target -- it is NOT a graph arg , so the fixpoint 's
re-enqueue ( the usages rows ) never sees the phi when the condition
def changes . the fixpoint needs the cond-users reverse index ( the
counting CSR built from the seed -- the canon build ) pushed on every
word change . the cleaner contract ( the author 's own note ) : the
caller passes the cond as an extra arg in the args row itself (
dependencies_of_def ) and the whole cover problem vanishes .

THE ZERO-INTERN TRAP ( the consensus round ) : make_const( 0 ) IS the
impure -- the const factory 's zero index is the impure sentinel , not
an interned constant . the seat sharing bites twice : a constlike
arg 's target is an INTERN index ( the self-check must never read it
as a def root -- check constlike FIRST ) , and a phi word 's target
is its COND seat ( never a value root -- the self-check and every
root read must treat a phi word 's target as absent and use the def
index as the provisional root ) . the fuzz generator must seed consts
with 1 + rng % k , never 0 .

THE CYCLIC SELF-ARM OSCILLATION ( the 1a42000 family , extended ) :
the phi cycles with self-arms admit states where the kernel ( the
gauss-seidel ) and the jacobi oracle settle DIFFERENTLY or flip
forever ( two defs mutually rooting through each other 's
provisional seats -- one sweep flips the pair , the next flips it
back , the oracle never converges and the element-wise differential
is meaningless there ) . the fuzz rule : the differential + the
reclassify stability are the ACYCLIC draws ' oracle only ; the cyclic
draws keep the cheap invariants ( the poison spread , the self-target
shape , the copy transparency ) . the deterministic dominance
formulation ( the asks file ) removes the whole class -- no iteration
order , no order-dependent fixpoint .

THE MIRROR-ORACLE TRAP ( the assertions round , the user 's own
challenge ) : a brute-force oracle that re-implements the SAME local
rule ( the jacobi mirroring the classifier ) CONFIRMS the model 's
bugs -- the agreement is circular , the differential can only catch
PORT bugs never MODEL bugs . the tiebreaker is an INDEPENDENT
formulation ( the eager 's pred-DFS closure walk , the author 's own
spec ) -- when the fixpoint and the eager disagree , the eager is the
ground truth ( " u sure that ur modle is correct if the eger one with
the treversal ( which sould b the correct awnser ) dosent match " --
NO , it was not ) . the two model bugs it caught : the raw-copy-op
join ( join ( x , copy ) = x is a transparent NO-OP -- a copy arg 's
join must resolve through the target chain to the product 's op , else
the closure joins starve and the phi-joins-copy -> pure pollution ) and
the self-arg twin ( a def joining its own arg reads the mid-update word
and opens polluted twin fixpoints -- skip it , the seed 's own op
already rides the join ) . the corollary : the eager no-op seat ( the
eager at the fixpoint changes nothing ) is the cheapest real
model-correctness gate -- it broke on the model bugs the words
differential MISSED ( the jacobi agreed with the broken fixpoint both
times ) .

THE STALE SCRATCH-MARK SEAT ( the arena reuse ) : the dominance arena '
s scratch sections survive the RAII shrink + the re-resize ( vector ::
resize preserves the bytes below the old size ) -- the eager 's dfs
marks ( section 4 ) inherited the fixpoint 's update counts and the
even values collide with the def_index+1 markers . the rule : every
scratch section starts with an explicit wipe ( the fill ) , the resize
alone is NOT a reset .

THE SEED-TRANSIENT TWIN ( the cyclic differential 's nature , the 1a42000
class extended ) : even the in-place ( gauss-seidel ) oracle sweep reads
LIVE words -- a seed that folds LATER ( the pure seed folding to the
dependent const once its own idom reads -1 ) can be joined LIVE by an
earlier-indexed user first , and the polluted twin is its OWN stable
fixpoint ( the reclassify stability passes for both twins ) . the
structural guard : the acyclic draws have the providers-first index order
by construction ( every row references lower indices ) so the in-place
sweep IS the closed form there ; the cyclic draws have NO canonical
order , the twins are order-dependent BY NATURE , and the element-wise
words differential for them is not a sound seat ( the 1a42000 ruling --
invariants only ) . the same class bit the SIMULTANEOUS jacobi too ( the
copy-of-phi twin : a mid-sweep foldable target folded a copy once and
the word never came back ) -- the oracle 's sweep discipline cannot
remove the class , only the acyclic-provider-order contract does .

## the copy2 round lessons ( 2026-12-23 )

THE BOX-RESET SPELL TRIPLE-CHECK ( the third fresh box , the pattern
holds ) : the 2026-12-23 box reset wiped /tmp again ( the clang-19 tree
+ the drivers ) -- the four-deb spell answered verbatim AGAIN ( the
lessons ' RE-VERIFIED line now covers 12-20 / 12-22 / 12-23 ) , the
drivers are three-line TUs that cost nothing to rebuild . the rule :
assume /tmp EMPTY at session start , rebuild the tool + the drivers
before any gate .

THE AUTHOR-PUSH CADENCE ( the mid-session rulings ) : EIGHT pushes
landed DURING the round ( e6b3722 .. 4583b13 ) -- the fetch loop
before EVERY long compile caught them all , and the LAST one ( 4583b13
: " READ ALL THE UPSTREAM MESSAGES NOT JUST THE LATEST ONE " ) is the
protocol 's own reminder : the messages SYNTHESIZE ( the e29cd5b
parameter ruling + the bb2633c region ask + the d2befdd alias rule are
ONE design , not three patches ) . the rule : re-read the whole message
set after each fetch , implement the SYNTHESIS , not the delta .

THE MODEL-LEVEL COHERENCE ORDER ( the eager-vs-fixpoint class , the
user 's standing challenge ) : when the eager ( the traversal ) and the
fixpoint disagree , FIRST ask which face is self-consistent -- the
kernel + the in-place oracle + the reclassify stability + the acyclic
words differential agreeing together means the LOCAL RULE is coherent
and the eager 's closure shape is the misaligned face ( this round :
the depth floor + the copy traversal-through were the two bugs , both
inside the eager draft ) . the no-op seat ( the eager at the fixpoint
changes nothing ) stays the cheapest real gate -- it caught BOTH seats
the words differential could not see .

THE ONCE-WORKLIST SHARED-WORDS TRICK ( the author 's design ) : the
flag of node x rides word x 's bit 0 and the queue slot at position p
rides word p 's bits 1+ -- the |= never clears bits so the two lives
share the words safely , and the zero-out clear must walk [ 0 , tail )
( the full-drain case leaves [ head , tail ) EMPTY -- the draft 's
walk would leak every flag and the next fill would silently skip the
nodes ) . the const-clear on a mutator = the parse-level blocker for
every TU that includes the header .

THE REGION-AS-THE-EXACT-FLOOR ( the traversal boundary ) : a global
depth floor ( depth > depth ( target ) ) is only an APPROXIMATION of
" the target 's side " -- the exact form is the dominator containment
( the region ) . the floor over-joined the intermediate targets ( the
nodes that are some arg 's own idom -- that arg 's composition base ,
whose class never rides the dependent 's op ) . when a boundary is
expressible as a domination check the model already owns ( the O ( 1 )
intervals ) , use the CHECK , not the depth proxy .

## the test-this round lessons ( 2026-12-23 )

THE RESIZE ZERO-INIT RULING ( the author 's 53b7a13 + 06b022f catch ) :
std :: vector :: resize VALUE-INITIALIZES every appended element -- a
shrink-then-grow cycle does NOT bring the old bytes back . the
" stale scratch survives the resize " folklore ( the copy2 lesson 's
wipe story , the old way 's fill + its comment ) is FALSE -- the
once-worklist 's zero-in contract rides the resize itself , the fill
was redundant work and the author caught it live . the rule : before
adding a wipe , re-derive what resize already guarantees .

THE REVERSE-TOPOLITICAL CANON ROWS ( the 398f38a question answered ) :
the canon SCC row emission is REVERSE-TOPOLOGICAL OF THE GRAPH IT IS
COMPUTED ON -- scc_components.hpp 's own line-198 comment + the fuzzer
' s own scc-ORDER contract say exactly this ( " the row emission
sequence is a reverse topological order of the condensation , the
REVERSED row sequence is a topological order " ) . consequences : on
the DATAFLOW graph ( the dependants , producer -> consumer ) the rows
come out CONSUMERS-FIRST -- a driver that needs the providers first
walks the rows REVERSED ( one views :: reverse , the linear extension
of the same condensation ) or computes the analysis on the USES graph
instead . the probe + the A/B draw ( rows { {} , { 0 , 2 } , { 0 } ,
{ 1 , 0 } } , seeds { impure , add , poly , mult } -- the direct walk
answers d3 = add_mult ( 0 ) , the stale provider ; the reversed walk
answers poly ( 0 ) ) is the recorded evidence .

THE A/B DISCIPLINE FOR CONTESTED SEATS ( the ab5fab2 + 4569c7f
rulings ) : the author watches the sessions live and answers MID-ROUND
( seven message-commits landed during this one ) -- and he distrusts
both the previous session 's file ( " the old version was the previous
session " -- never re-import from _old.hpp on the old file 's own
authority ) and its patched oracle ( " im not even sure if the oracle
was correct with how many patches it got " ) . the rule : a contested
seat is kept ONLY with a recorded failing-gate run of its reverted form
-- HIS OWN pinned seats + his verbatim message rulings adjudicate ,
then the oracle 's differential + stability confirm the whole ; the
evidence ( the A/B run + the failing seat ) rides the session text +
the asks file so he can rule on it live .

THE RENAMED-ARTIFACT GUARD ( the _old.hpp instance of the
copy-paste-guard-collision ) : a renamed / parked file KEEPS ITS
ORIGINAL include guard ( ssa_linear_analysis_old.hpp rode the live
header 's MJZ_SRC_GRAPH_ssa_linear_analysis_FILE_ ) -- in any TU that
co-includes both , the second header is SILENTLY SKIPPED . the rule
( IMPORTANT.md 's own first pitfall ) : re-guard any parked artifact
after its OWN file name the moment it stops being the live header .

### the g++ vs clang-19 flag spellings ( the definition-round find -- the
per-file gates )

the author 's strict line is a CLANG line : g++ answers " unrecognized
command-line option " on -fconstexpr-steps ( g++ spells it
-fconstexpr-ops-limit ) and -ferror-limit ( clang-only , g++ has no
twin -- drop it ) . the standing split rides it : clang-19 for the
aggregate TUs ( the fuzz driver , the battery -- g++ OOMs the battery
TU on the 3 GB box ) , g++ for the per-file gates ( the standalone
compiles ) -- but the per-file g++ runs must translate the two flag
spellings first or the gate dies on the command line , not the code .

## the new-design review round lessons ( 2026-12-23 )

THE CONST-TARGET OOB ( the two meanings of the target field ) : the
def word 's TARGET field is TWO different things -- the def index for
the live words ( the idom anchor , the alias chain ) , the INTERNED
CONST INDEX for the const words ( target = the interned id , NOT a
node ) . a pass that walks or rewrites targets MUST guard the
unreducible words FIRST : the new draft 's get_aliased_target read
analysis_of_def [ def . target ( ) ] on a const word -- the interned 8
on an n=2 graph read OOB garbage , and the set_target rewrote the
const word into the IMPURE word ( target 0 ) , which the
monotonicity invariant caught as " a const turned impure " . the rule
: is_unreducible ( ) || leads every target-walking condition , and
any " the target is a copy " probe is only meaningful on live words .

THE ONE-PASS FOLD MUST LAND THE FIXPOINT WORD ( the transient trap ) :
the oracle reaches some fixpoints through TRANSIENTS ( the const ->
uninit -> copy ( idom ) resolution chain , the sweep 's two steps ) --
a kernel that folds ONCE up front ( the pre-pass design ) can not
show the transient at all , it must land the ENDPOINT directly ( the
constlike-with-impure-idom -> the copy ( idom ) ; the many-arg form
falls through to the 1-arg contract 's uninit ) . the same trap in
miniature : the STRUCTURAL CONTRACT 's order -- the oracle applies the
copy 1-arg contract to the FOLD 's RESULT ( after the non-visited /
const branches ) , the draft applied it to the OLD word before them ,
answering the uninit word for non-visited copies where the oracle
folds the dependent const . the rule : when porting an iterative
oracle into a one-pass kernel , COLLAPSE the transient chains to their
endpoints and keep the oracle 's BRANCH ORDER , not just its checks .

THE CLANG-19 SPELL re-verified on the fresh 2026-12-23 box ( the
four-deb route answers verbatim again -- the fuzz driver + the battery
aggregate both compiled under it same-session , zero warnings ; the
g++ per-file gates translate the flag spellings as standing ) .

THE QUOTED-COMMIT-MESSAGE SHELL HANG ( the tooling session 's docs
round , 2026-12-24 ) : a raw ` git merge -m ' ... the author 's ask
... ' ` dies on the APOSTROPHE inside the single-quoted message -- the
quote closes early , the shell waits forever on the unterminated string
, and the tool call times out LOOKING like a hung git ( a stale-lock
theory wasted the first retry -- the kill left no lock , the string
never closed ) . the rule : the every-command mandate already forbids
the raw git call ( the merge rides cmd.py or a double-quoted message
with the apostrophe spelled safe ) ; a command that hangs with ZERO
output is first a QUOTING suspect -- re-read the -m string for the
author 's own 's before blaming the tool .

THE BYTECODE-CACHE PASSENGER ( the 217f980 ask , the __pycache__
round , 2026-12-24 ) : the delivery vehicles ( the 7z + the
sha-backup zip ) WALK THE DISK -- .gitignore never applies to a disk
walk , so an untracked __pycache__ rides the archive whenever it
exists at pack time . the dir only ever REAPPEARS when cmd.py gets
IMPORTED as a module ( a py_compile syntax probe or an import -- the
01:25:58 stamp rode the --intract seat 's probe window ) ; the plain
` python3 cmd.py ` run NEVER writes bytecode ( the 11th-session
single-file cure HOLDS -- proven live : dir deleted , plain runs ,
still gone ; one py_compile , back ) . the cache is DISPOSABLE (
regenerates on the next import -- its place is NOT mandatory ) . the
rule : BOTH walkers skip __pycache__ ( zip_repo + the 7z seat , the
217f980 cure ) , sweep the dir when found , and a py_compile probe on
cmd.py re-creates it BY DESIGN -- run the probe , then sweep the
cache .

THE STATEMENT-ATTRIBUTE TRAP ( the 49th session , the clang-23 catch )
: MJZ_MAYBE_UNUSED on a bare STATEMENT ( silencing an unused PARAMETER
mid-body ) is a GNU extension -- g++ accepts , clang rejects ( the
attribute belongs on DECLARATIONS ) . THE SPELL :
[[ maybe_unused ]] on the parameter itself . THE RULE : the
cross-compiler face ( the author 's wsl + win build ) gates every
commit -- one compiler 's acceptance is not the language .

## the vault round lessons ( 2026-12-31 )

- NEVER RAW-SLEEP THE SESSION AWAY ( the author 's ecdc31b ask ) : a
  ` sleep N ` in a command string holds the tool window doing NOTHING
  + the author watches dead air in cmd.log . THE CURE : the new
  ` --sleep-till ` seat -- sleeps till ONE OF timer:N / upstream ( a
  new commit , the report prints on the wake ) / cmd ( the --bg lane
  landed ) / pid:N , ` --interval=N ` the tick ( floor 5s , a timer
  condition still wakes ON TIME -- the timer caps the poll chunk ) .
  Tested live : the upstream condition caught a mid-sleep arrival .
- THE DELIVERY-SIZE LAW ( the ebbc862 ask ) : one giant archive is
  UNDELIVERABLE on a 200Kb/s line ( the 330MB 7z failed ) -- the
  delivery is MANY SMALL UNITS ( <= 20MB each ) , every unit
  independently retryable + verifiable ( sha256 in the MANIFEST ) .
- THE PUSH REALITY : this sandbox has NO github credentials ( no
  helper , no store , the https remote is bare ) -- every delivery to
  the author rides the DOWNLOAD DIR zips ( the backup zip 's .git
  carries every branch , his copy-merge workflow ) ; a git-branch
  delivery would need HIM to push it .
- THE OPTIONS-FIELD TRAP : a new argparse flag is INVISIBLE until
  parse ( ) passes it into Options ( ... ) -- the dataclass defaults
  None it away + the dispatch falls through to the plain check ( the
  silent rc=0 ) . every new flag needs BOTH the parser entry AND the
  Options constructor line .

- THE 7-ZIP DANGEROUS-LINK GUARD + THE PIPE HANG ( the author 's 0c4311f
  report ) : ( a ) 7-Zip REFUSES symlinks whose target escapes the
  extraction dir ( " ERROR : Dangerous link path was ignored " ) and
  returns rc!=0 -- an archive whose ONLY errors r these lines lost
  nothing ( the link targets all extract ; the links r convenience
  aliases , e.g. cp-algorithms ' src/contrib.md -> ../CONTRIBUTING.md )
  -- a verifier must classify them WARNINGS , not fails . ( b ) the
  " hung after printing error " : 7z 's per-file progress lines x
  thousands of files through the PowerShell pipeline read as a hang ,
  + any 7z stdin wait ( a confirm prompt under a pipe ) waits forever
  -- the cure : -bso0 -bsp0 ( no output to pipe ) + < NUL / <
  /dev/null ( the instant EOF ) + one progress line per unit ( a real
  stall names its unit ) . ( c ) THE TEST 'S OWN TRAP : a script that
  cd 's to its own dir tests NOTHING from another cwd -- copy the
  script into the test dir first ( the v3 " 0 units " silent pass
  was exactly this ) .
