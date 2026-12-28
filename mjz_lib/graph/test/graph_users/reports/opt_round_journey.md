# graph_users/reports/opt_round_journey.md -- the sixteen-project opt round : the journey

> the ask : " make list of 16 small projects that use the graph lib , and
> give contextless agents those projects to do using the graph/opt
> functions , i wonder if u can make cool stuff u can showcase in TUI or
> if possible GUI ( tho its ok if tui only ) , and after the agents r done
> resolve their worries if not pedantic and document their journey " .
>
> sixteen CONTEXTLESS agents ( no session context , scenario only ) each
> wrote ONE small real-world program riding a DISTINCT graph/opt family
> none of the earlier rounds touched -- cut , distances , constraints ,
> dependence , rmas , schedule , pressure , liveness , mark , escape ,
> equi , hoist+inv , region , shape , layout+layoutb , ai+interval --
> then the integrator verified every file himself , triaged the worries
> ( the non-pedantic ones paid , see the ledger ) , fixed two real
> library bugs the round surfaced , and built the TUI gallery that runs
> all sixteen live .

## 1 . the sixteen projects ( all compiled at -Wall -Wextra , zero warnings , ran , exit 0 , deterministic )

| # | usage | family | the scenario | facts | ttfc* |
|---|---|---|---|---|---|
| 1 | waterworks | opt/cut | the water utility : cheapest pipes to valve off the plant ( stoer-wagner global min cut ) + the max-weight pump closure + a gomory-hu cross-check | 18 | ~20 m |
| 2 | hubfinder | opt/distances | the campus parcel hub = the weighted center ( floyd-warshall all-pairs + eccentricities + a negative-walkway bellman-ford ) | 25 | ~45 m |
| 3 | metrotimes | opt/constraints | the single-track metro timetable as difference constraints , the greatest solution + an infeasible system 's negative-cycle witness | 20 | ~40 m |
| 4 | beltline | opt/dependence | the packaging line : the gcd direction test on affine subscripts + the minimal loop distribution into lanes | 13 | ~19 m |
| 5 | rankday | opt/rmas | the photo desk : the exact minimum feedback arc set over 10 editor votes ( two deadlocked trios ) + the survivors ' transitive reduction | 18 | ~30 m |
| 6 | kitchensink | opt/schedule | the food truck 's 8 prep steps on 2 stations ( critical-path list schedule + the rush cycle 's recurrence MII ) + a forgotten dependency cycle | 25 | ~22 m |
| 7 | crowdlane | opt/pressure | the bus lane 's crush profile over 10 trips ( the difference-array pressure + the linear-scan splits at a 3-bus limit ) | 20 | ~50 m |
| 8 | greenroom | opt/liveness | the film set 's gear across 5 scenes : backward liveness + the interference rows -> who can share a locker | 21 | ~32 m |
| 9 | stockroom | opt/mark | the warehouse mark-sweep over the def/use bipartite ( the order desk is the root ; the dead stock motion falls ) | 14 | ~14 m |
| 10 | lostproperty | opt/escape | the airport lost-property tag copy-closure ( cycles , dead-end chains , junk seeds , the direction contract ) | 19 | ~6 m |
| 11 | twinmenu | opt/equi | the restaurant group 's duplicate-dish folding through refine_by_keys rounds to the fixpoint ( two indirect folds ) | 15 | ~50 m |
| 12 | stagehand | opt/hoist + opt/inv | the opera 's 5-scene loop : the LICM plan + the first invariant site ( 30 step-runs -> 18 , 12 saved ) | 19 | ~55 m |
| 13 | detourmap | opt/region | parade day : the skip-region flood + the loop-member flags + the dead-node remap ( the compacted 5-block map ) | 14 | ~25 m |
| 14 | roundtrack | opt/shape | the kart circuit as a CFG : header preds , the canonical test-first lap shape , the exit edges ( a two-exit chicane ) | 13 | ~35 m |
| 15 | gallerywalk | opt/layout + opt/layoutb | the museum redesign : saturating block frequencies ( the x9 pair capped ) , the hot-first chain layout , the RPO tour | 24 | ~22 m |
| 16 | thermostats | opt/ai + opt/interval | the heating audit : interval abstract interpretation with widening on the stuck-open recirculation damper ( provable bounds ) | 20 | ~35 m |

` *ttfc = time-to-first-compiling-line , the agent 's own honest estimate . `
` total : 298 pinned facts , 0 failed , zero warnings x 16 , byte-deterministic x 16 . `

the per-project honest reports ( who / the pinned-fact tables / the smooth
and confusing parts with exact compiler errors / the verdicts ) live in the
sibling files : ` waterworks.md , hubfinder.md , metrotimes.md , beltline.md ,
rankday.md , kitchensink.md , crowdlane.md , greenroom.md , stockroom.md ,
lostproperty.md , twinmenu.md , stagehand.md , detourmap.md , roundtrack.md ,
gallerywalk.md , thermostats.md ` .

## 2 . the journey , project by project ( one paragraph each , from the agents ' own reports )

1 . **waterworks** hand-derived the whole stoer-wagner phase stream on paper first ; the kernel matched digit-for-digit including the phase weights { 10 , 14 , 8 , 7 , 13 , 10 } and both closure / gomory-hu bonuses . the real stumble was his OWN : a 10-entry per-PIPE weights table where the family wants 20 per-ARC entries -- no assert , no warning , a silently wrong answer ( resolved in the ledger , the banner now states the per-ARC indexing loudly ) . verdict : " every kernel output equaled my hand derivations digit-for-digit " .
2 . **hubfinder** hand-derived the full 7x7 floyd matrix before calling anything ( 25 minutes of paper ) ; 49/49 match . his one compile failure was the LIBRARY 's : opt/distances.hpp used ` none_v ` ( 14 times ) without including opt/base.hpp -- a lone include died at parse time , breaking the quickstart 's standalone promise ( the matching.hpp precedent , now fixed the same way ) .
3 . **metrotimes** hand-solved the 6-event system ( including an SPFA trace that predicted the exact infeasibility witness [ 1 , 0 , 2 ] ) before the first call . the wall : ` dist_t ` never appears in the parameter list , so it cannot be deduced , and the first template seat is ` version_t ` -- the correct spelling `< version_t{} , int64_t > ` was findable only inside the lib 's own fuzz round ( the banner now carries the example call ) .
4 . **beltline** the round 's one correctness CATCH : the distribution kernel 's final walk cut at the FORBIDDEN positions -- splitting exactly the carried pair its own banner point 1 keeps whole . the agent did not patch the library ( the round 's hard rule ) : he pinned the kernel 's literal output against his hand-trace of the source , kept his own oracle as the answer of record , and filed the inversion as worry #1 . the maintainer verified it independently and CONCURS ( the full story in section 4 ) .
5 . **rankday** replayed the held-karp DP by hand -- the full 25-minute replay -- and the kernel matched the exact removed ids , the weight , AND the certificate order [ 2 , 4 , 5 , 6 , 0 , 1 , 3 ] ; his own 1024-mask brute force proved minimality independently . zero correctness complaints -- the worries were docs ( the exact-order tie rule lives only in code , the n < 26 size-class gate is a runtime assert ) .
6 . **kitchensink** traced the pop-by-pop list schedule on paper ( order , starts , makespan 21 , unit assignments ) and cross-checked with his own two-station time-stepped simulation ; the kernel matched first run . the MII answered the exact rational 22/3 -> 8 with zero floats anywhere . his notes : the greedy is not work-conserving ( the LIST rules , not the clock ) and cyclic-node semantics ride four words of the banner .
7 . **crowdlane** hand-simulated the whole event sweep ( heap keys , rekeys , reload-drops ) before the first call and the emission order matched bit-for-bit . the split kernel 's reload-holds-a-register rule first misled his OWN hand derivation ( his mistake , recorded ) . the stub asks : the split entry 's true input shape lives only in the signature + banner ( the profile is internal ) .
8 . **greenroom** walked the scene table backwards by hand and both the live sets and the interference rows matched on the first compiling run . no callbacks in this family -- the noexcept wall never fires . the locker math ( 3 of 10 pairs share ) is the demo 's payoff .
9 . **stockroom** the round 's fastest on-ramp ( 14 minutes to first compiling line ) : three plain tables in , one mask out . designed the transitively-dead station ( reachable only through a dead feeder ) and the mask answered exactly as reachability says . the juiciest note : a ~40-line constructor-candidate cascade fires off an undeclared ` none_v ` before the real diagnosis .
10 . **lostproperty** the friendliest kernel face yet ( four plain args ) -- and the agent still hand-built the cycle case and the junk replay . the honest note : the closure is DIRECTIONAL ( src -> dst ) , which is right for " descendants of live roots " and opposite of the alias intuition -- pinned as a fact , filed as a wording ask .
11 . **twinmenu** decoded the fold protocol from one dense banner sentence ( ~20 minutes + a whiteboard -- " linker ICF in disguise " ) and designed the corpus so two INDIRECT folds ride the rep chain : 10 dishes -> 6 classes . the ALGO.md entry still described the retired quadratic pairwise engine ( re-stated this round ) .
12 . **stagehand** the LICM family : hand-derived which of six prep sites are invariant per arg provenance , then the plan ( sites + const-dup rows ) and the first-site answer matched first run ( 19/19 ) . the reading-time cost : the dominance-interval pipeline ( dom.hpp -> the dominator forest -> the intervals ) is undocumented at the point of use -- found by grepping ` dom_begin ` and reading a sibling .
13 . **detourmap** three masks hand-derived off a 9-block street graph ( the closed parade loop { 1 , 2 , 3 } ) ; the kernel matched the BFS oracle byte-for-byte including the junk ` none_v ` row filtering . the seed-on-skip-block ambiguity pinned as a bonus fact ( the code drops it ) .
14 . **roundtrack** the only agent whose compile failure came from a STALE CATALOG LINE : ALGO.md 's resolved note still spelled the exit-edge callback ` on_exit_edge ( from , edge , to ) ` while the real face takes ONE ` edge_id_t ` by value ( fixed this round ) . after that , every hand-derived number ( preds , test-first verdicts , exit id sets , the degeneracy ) matched .
15 . **gallerywalk** the round 's doc-catcher : the trace-layout banner promised ` none_v ` at every chain end while the code links chain ends to the next chain 's head ( only the global tail carries none_v ) -- his banner-reading hand-derivation FAILED and the divergence is what caught the lie ( the banner now states the code 's actual rule ) . same file : a banner reference to ` cfg_ns::calculate_reachable_mask ` , a kernel that no longer exists ( the reference is gone ) .
16 . **thermostats** interval abstract interpretation with widening : the divergent loop 's lo went to the sentinel exactly as hand-predicted while the stable hi stayed exactly 22 -- bit-for-bit . his wall : the driver takes ` const CB & ` so a plain struct 's non-const members fail with " discards qualifiers " ( undocumented -- now in the banner ) , and the banner 's ` iv_ns / ai_ns ` names are prose vocabulary , not real namespaces ( same fix ) .

## 3 . the aggregate verdicts ( the agents ' own scores )

| dimension | the 16 scores | the median |
|---|---|---|
| algorithms | 9 x15 , 6 x1 ( beltline , the pre-fix kernel ) | 9 |
| API surface | 8 , 8 , 8 , 7 , 7 , 7 , 7 , 8 , 8 , 8 , 6 , 6 , 6 , 6 , 7 , 6 | 7 |
| docs/onboarding | 5 , 3 , 5 , 3 , 6 , 5 , 5 , 5 , 4 , 5 , 3 , 6 , 5 , 5 , 5 , 4 | 5 |

16/16 answered " would use again " ( beltline 's " conditionally " became
unconditional after the cut-inversion fix landed ) . the convergent
friction , ranked by how many agents hit it :

1 . **the opt_ns preamble gap** ( ~12 of 16 , the standing complaint ) : the
quickstart 's " whole preamble " code block stopped two ` using ` lines
short of the opt family . PAID this round : the block now carries the
third line , the none_v home ( opt/base.hpp ) , and the breadth note
( the opt family is ~29 headers of dataflow and analysis passes , not
the " combinatorics six " the prose implied ) .
2 . **the noexcept-callback wall** ( ~7 of 16 ) : pre-warned in the
quickstart , still the noisiest diagnostic a newcomer meets ; the
requires-clauses themselves were praised every time .
3 . **the banner is the real manual** ( 16 of 16 , positively ) : every
agent that read the family banner end-to-end first-try-matched the
kernel ; every agent that trusted ALGO.md prose first hit a stale or
inverted line ( equi 's retired engine , shape 's callback arity ,
dependence 's inverted summary sentence ) . the catalog 's resolved
lines lag the re-faces .
4 . **the -Wformat dance** ( ~6 of 16 , user-side ) : uintlen_t is uint64_t
; everyone sidestepped with to_string or casts .
5 . **scalar/sentinel namespaces** ( ~5 of 16 ) : uintlen_t in mjz , none_v
in opt_ns , iv_t flat -- each documented now at its face .

## 4 . the two real library bugs the round surfaced ( verified independently , then fixed )

### 4 . 1 the dependence distribution CUT-INVERSION ( beltline 's worry #1 )

the claim : ` calculate_dependence_distribution ` increments its
segment walk at the FORBIDDEN cuts -- splitting exactly the carried
pairs its own banner point 1 ( " every backward edge stays inside one
segment " ) keeps whole -- while the banner 's summary sentence and the
s17 fuzz oracle agreed with the wrong side . verification : the
maintainer re-read the kernel , re-derived the semantics from the
banner 's own numbered contracts ( a cut is forbidden iff a backward
edge spans it ; the minimal distribution cuts at every NON-forbidden
position ) , and reproduced the inversion on a 3-statement toy ( a
single backward edge 2->1 returned three segments instead of gluing
the pair ) . the fix landed in five places at once :

- ` opt/dependence.hpp ` : the condition ( ` !cut_forbidden [ statement ] ` )
  + the banner ( the summary sentence corrected , the fix documented ) ;
- ` graph_fuzz/dependence/s17_gcd_distribution.hpp ` : the oracle
  flipped to the correct pole ( a cut happens iff ALLOWED ; no cut
  iff FORCED ) -- the pre-fix round had codified the inverted pole ;
- ` test/opt_kernels_test.hpp ` : both internal pins re-derived and
  updated ( { 0 , 1 , 1 , 2 } for the backward-edge case ; { 0 , 1 ,
  2 , 3 } for the forward-only body -- the old " minimal single loop "
  pin was the inverted pole ) ;
- ` graph_users/usage_beltline.hpp ` : B4/B5 re-pointed at the corrected
  kernel ( the kernel now EQUALS the agent 's own oracle , statement
  for statement ) ;
- the battery + the fuzz re-run green over the whole set .

### 4 . 2 the distances standalone-include ( hubfinder 's worry #1 )

` opt/distances.hpp ` spelled ` none_v ` fourteen times ( the
eccentricity sentinel ) without including ` opt/base.hpp ` : a lone
` #include "graph/opt/distances.hpp" ` died at parse time , breaking
the quickstart 's " every header compiles STANDALONE " promise ( the
exact class of bug the oncall round fixed in matching.hpp ) . the fix
: the explicit ` #include "base.hpp" ` + the provenance note ( the
matching.hpp precedent ) . verified by a standalone TU .

### 4 . 3 the integrator 's own stumble ( recorded for the next round )

the battery 's include graph resolves repo-root-relative includes
through THREE library copies on this box ( string-repo/mjz_lib ,
minijzc/src/mjz_lib , minijzc/mjz_lib/mjz_lib -- the true vendored
clone ) . fixing only the first two left the third carrying the old
kernel : the one-definition rule then let the linker pick the stale
body while the usage header pinned the fixed one -- beltline " failed "
in the battery while passing everywhere else . lesson : the sync
check is ` diff -qr ` over ALL THREE trees before any battery run .

## 5 . the worry ledger ( the triage the ask asked for )

RESOLVED this round ( every fix verified by rebuild + rerun ) :

| # | the worry ( who filed it ) | the fix |
|---|---|---|
| 1 | the distribution cut-inversion ( beltline ) | the kernel condition + banner + s17 oracle + opt_kernels_test pins + beltline pins ( section 4.1 ) |
| 2 | distances.hpp does not compile standalone ( hubfinder ) | ` #include "base.hpp" ` + the provenance note ( section 4.2 ) |
| 3 | the quickstart preamble does not reach opt_ns ( ~12 agents ) | the third ` using ` line in the preamble block + the none_v home + the breadth note |
| 4 | layout.hpp 's ` next[] ` banner lie ( gallerywalk ) | the banner now states the tail-pass rule the code actually implements |
| 5 | layout.hpp cites ` cfg_ns::calculate_reachable_mask ` , a kernel that no longer exists ( gallerywalk ) | the banner now says " any mask the client owns " + how to build one |
| 6 | ` iv_ns / ai_ns ` are prose names , everything is flat in opt_ns ( thermostats ) | the namespace-truth note in interval.hpp + ai.hpp |
| 7 | the driver takes ` const CB & ` -- const-callable members undocumented ( thermostats ) | the const-callback note at solve_forward ( with the exact error text ) |
| 8 | ALGO.md 's equi entry still describes the retired pairwise engine ( twinmenu ) | the entry re-stated over the re-faced engine ( O ( n log n ) , spans , version_v ) |
| 9 | ALGO.md 's for_each_exit_edge callback arity is stale ( roundtrack ) | the resolved line now spells the one-arg ` edge_id_t ` face |
| 10 | the per-ARC weight-indexing trap ( waterworks ) | the cut.hpp banner states the per-ARC indexing + the silent-OOB story |
| 11 | the dist_t explicit-arg trap ( metrotimes ) | the constraints.hpp banner carries the example `< version_t{} , int64_t > ` call |

DECLINED as pedantic or out of scope ( the ask 's " if not pedantic "
clause ) , each with its reason :

- the braced-init-list `{ 0 } ` cannot deduce against ` const auto & ` (
  stockroom , detourmap ) -- a C++ language rule , not the library 's ;
  named ranges are the standard idiom .
- the `-Wformat` dance with uintlen_t ( ~6 agents ) -- user-side printf
  hygiene , pre-warned in every sibling report since mailroute .
- the noexcept-callback diagnostic noise ( ~7 agents ) -- the wall itself
  is quickstart-documented ; the diagnostic QUALITY is g++ 's to fix .
- allocating ` noexcept ` kernels terminate on bad_alloc ( twinmenu ,
  stockroom ) -- the family 's documented design , stated in banners .
- relation CSRs answer ` is_graph ( ) == false ` ( stagehand ) -- the
  targets are var ids in a block->site relation , not node ids ; a
  contract nuance now covered by the round 's banner notes .
- the escape closure 's direction is src -> dst only ( lostproperty ) --
  correct for the " descendants of live roots " semantics ; the report
  documents which problems want which direction .
- ` weight_of_edge ` re-invoked O ( 2^V x deg ) times inside the exact
  DP ( rankday ) -- a documented perf characteristic of the exact face ,
  ALGO.md 's own weakness note .
- the rmas n < 26 size-class gate lives in a runtime assert ( rankday )
-- the banner states the exact-exponential cost honestly ; the cap is
  the same statement .
- the list scheduler is not work-conserving / cyclic nodes drop ( kitchensink ) -- that IS the
  LIST-scheduling contract ; the round 's report notes it for the next
  reader .
- equi 's keys-covers- [ 0 , n ) precondition is prose-only ( twinmenu )
  -- the banner states it ; a runtime guard is the family 's
  clean-rows philosophy call ( the author 's , not the round 's ) .
- the eccentricity none_v collapse poisons diameter/center on
  disconnected graphs ( hubfinder ) -- documented behavior ; the
  correct usage is the reachable-core subgraph ( the report shows the
  pattern ) .

## 6 . the showcase ( the ask 's TUI )

` minijzc/scripts/string_build/graph_opt_showcase.cpp ` -- a
dependency-free ANSI terminal gallery ( termios + escape codes , no
ncurses ) . the dashboard runs all sixteen programs LIVE on entry ( one
per frame , captured stdout through a dup2 'd pipe ) , tiles flip from
" ( ... ) " to `[OK] 18f 0ms`-style badges as they verify , the
arrow-key grid opens each demo 's full fact output in a scrollable
pane ( PASS lines green , FAIL red , sections cyan ) , ` r ` reruns
everything , ` q ` quits . the non-tty face is the CI smoke :
` --run-all ` prints the verdict table ( exit code = the failure
count ) , ` --list ` prints the roster , ` --run <name> ` runs one
demo loud . build :
` scripts/string_build/build_graph_opt_showcase.sh ` ; the binary
lands in ` minijzc/build/graph_opt_showcase ` .

## 7 . the gates ( every number re-verified by the integrator , not trusted from the agents )

- the 16 standalone TUs : ` -std=c++2a -O1 -Wall -Wextra -I mjz_lib ` ,
  ZERO warnings x 16 , exit 0 x 16 , 298/298 facts PASS ,
  byte-deterministic ( run twice , cmp ) .
- the suite aggregate ( all 56 usage programs in ONE TU ) : exit 0 ,
  45/45 usages verified .
- the battery ( alllib + the fuzz ) : ` graph tests : 15 suites ,
  0 failed ` ; ` graph fuzz done : 30 iterations , 183557 checks ,
  0 fails ` ( the flipped s17 oracle green over the fixed kernel ) .
- the showcase : ` --run-all ` 16/16 verified , 298 facts ; the
  interactive face exercised under a pty ( dashboard , sweep , pane ,
  navigation , quit ) ; zero build warnings .
- the three library copies on this box diff-identical after the sync .

## 8 . where the journey left the library

the opt family now carries first-timer usage programs over 16 MORE of
its families ( on top of the rounds before ) : of the ~29 opt headers ,
the ones still without a graph_user are the SSA-bundle-heavy set (
base , bits , use_lists , ssa_opt , ssa_debug , lcssa , route , apply ,
cfg , mem , cse , vn , dse , census , ipa , linform , edge , divcert ,
semicolor , split , shrinkwrap , alias , fix , interval-standalone )
-- the natural next round . the two real bugs the sixteen found are
fixed and re-gated ; the doc debt the round paid ( quickstart preamble
, the stale catalog lines , the namespace truth , the const-callback
rule , the per-ARC weight face , the explicit-arg example ) is the
kind that compounds : every one of them was hit by a first-timer WITH
the hand-derive-first discipline , so every one of them would have
cost a real user a compile cycle or a silently wrong answer .
