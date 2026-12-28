# JUDGMENT.md -- the tui_live_comp competition ( the 2026-12-27 round , THE INTERACTIVITY RE-RUN , v2 )

the shape : the author 's live-chat ask -- " i went to see w_h and it was
not intractive at all , the run all , took no input ... re-run this
competition with emphasis on the intractivity , the judge should play the
games via --live / --intract flags ... i think in one past tui design we
made this , using atomic ring buffer for non blocking input for example ,
havent we ?? " over the round-one d936f9f " correct way " shape ( the
agents author their OWN projects through the subagent seats ). THE VERDICT
ON THE MEMORY : YES -- the a80cb75 stdin-pump design ( the
basic_atomic_spsc_ring_t , spsc_ring.hpp + tui_host.hpp 's three faces )
IS the substrate , confirmed at the pre-flight + MANDATED as the round 's
contract.

## the lane ( how it ran )

- 8 seats opened ( agents/w9_a..w9_h , the same 8 themes as round one --
the v1-vs-v2 comparability ) , the themed prompts ridden down the Task
lanes ( two waves ) , each agent authoring ITS OWN 4 games + the
aggregate + THE PLAYABLE MAIN + the report on ITS branch sub/w9_* .
- TWO lanes hit the context deadline mid-flight ( w9_a with 3 headers +
0 commits , w9_c with the whole fleet unreported ) -- the re-summon read
the inherited work FIRST + landed both fleets ( the w8_h recovery
discipline , now proven twice ) .
- THE INTERACTIVE CONTRACT ( the round 's own gate , told to every lane ) :
  every game a tui_app_t closure ( the 6b74daa cause-and-effect law --
  the input mutates the state , the state effects the frame ) riding the
  tui_host faces ; every aggregate a playable binary with --live ( the
  tty face ) + --interact/--intract=<script> ( the piped face ) +
  --script=<bytes> ( the direct face ) .
- the 8 branches merged onto fix ( the ort strategy , clean ) -- ONE
  cross-lane ODR collision caught by the judge 's ONE-TU gate ( the lv_
  prefix : w9_b x w9_d both shipped lv_frame_bytes_v ; the dom 's dlv_
  rename on the d side healed it -- round one held this seat BY DESIGN ,
  round two broke it once ) .

## the judge 's OWN run ( not the agents ' )

- THE BUILDS : all 8 playable binaries + the one-TU judge ( the 8
  aggregates + their 32 games in ONE translation unit ) under the strict
  clang-19 no-I lane : ZERO warnings , **the judge TU : 0 of 8 aggregate
  seats failed** under MALLOC_CHECK_=3 .
- THE SUITES : 8/8 binaries exit 0 ( the facts + the self-fuzz + the
  frame audits inside ) .
- **THE PLAY ( the round 's own gate -- the judge plays the games via
  --interact )** : every one of the 32 games probed with a 15-key spread
  ( h l j k o x d g r s 1 2 . - space ) , each key at 8 presses vs 16 (
  the self-comparison : a BOUND key changes the stream with more presses ,
  a saturating key clamps ) + the cross-key distinctness ( the key
  surface ) + the --intract alias verified byte-identical + the frame
  contract ( 33 frames per piped game , every frame 24 lines x 80 , the
  clear-screen escape leading , 0 bad frames fleet-wide ) .
  **THE VERDICT : 32/32 playable , ZERO input-deaf games** -- round one 's
  failure class (" the run all took no input ") EXTINCT . 56
  non-saturating bound keys measured across the fleet + the saturating
  movers ( the wall-clamped cursors , distinct-but-clamped ) on every
  lane .
- **THE LIVE GATES ( the --live flags )** : the pty samples ( the judge
  spawns the binary under a REAL tty , keys with gaps , frames read live
  ) : 41 frames on w9_a/planetlattice + 41 on w9_c/poleline + 41 on
  w9_h/camdrum -- the spsc-ring pump + the sink streaming under real
  termios .
- the pre-flight gates on the merged tree ( the 37th pre-flight commit ) :
  the battery 18/0 + the lattice judge 0/20 + the wonder judge 0/40 (
  after the 7 stale-seed re-pins ) + the fuzz campaign 1,671,567 checks /
  0 fails ( after the dom 's own find below ) .

## the timing scoreboard ( the git.log eras )

| fleet | era | note |
|---|---|---|
| w9_d GARRET | 21m | the round 's fastest full delivery |
| w9_h MUSEUM | 23m | |
| w9_b BAZAAR | 28m | |
| w9_f FOUNDRY | 11m | |
| w9_g MENAGERIE | 2m | the short span ( the stamps read the tail alone ) |
| w9_e GREENHOUSE | 1m | the span caveat ( the lane 's own clock ) |
| w9_c TELEGRAPH | 48m | incl. the context-death + the resume gap |
| w9_a ORRERY | 51m | incl. the context-death + the resume gap |

## the scoreboard

| fleet | projects | facts | fuzz | key surface | bound |
|---|---|---|---|---|---|
| a | planetlattice / fuseewind / tidebell / syzygy | 109 | 24,200 | 13/11/13/14 | 7 |
| b | mediant / carousel / changedesk / powder | 86 | 5,801 | 5/7/10/7 | 11 |
| c | poleline / mergedesk / buzzbank / currentboard | 114 | 6,000 | 6/7/6/6 | 0* |
| d | trianglenet / atlasfolio / stormward / graticule | 172 | 9,522 | 8/8/8/7 | 6 |
| e | loomtrain / mistbeds / pollenguild / sapmerge | 100 | 11,072 | 12/10/10/9 | 5 |
| f | alloybench / fluegate / shardbench / annealrota | 64 | 4,200 | 4/6/6/4 | 6 |
| g | spiderloom / froghop / batcave / moledig | 64 | 6,300 | 4/2/4/4 | 10 |
| h | camdrum / elevator / telegraph / gumdispenser | 68 | 5,400 | 6/4/3/7 | 11 |

( * the c lane 's movers saturate by 8 presses -- distinct-but-clamped ,
the cross-key streams still differ 6-7 ways . totals : 777 facts ,
72,495 self-fuzz checks , 32/32 playable . )

## the podium

- **GOLD -- w9_d ( THE CARTOGRAPHER ' S GARRET )** : the round 's highest
  facts ( 172 ) + 9,522 checks across the round 's WIDEST lib span --
  trianglenet rides the BONUS linear header live , atlasfolio the mst
  trio ( kruskal / prim / boruvka on the live weighted CSR ) , stormward
  the dsu flood-clock , graticule the greedy + chordal brushes -- FOUR
  kernel families , one per game , at the round 's fastest honest era
  ( 21m ) with full key causality ( 8/8/8/7 ) . the o/i bands + the x
  cuts + the g grafts re-run the kernel inside the render loop -- the
  round 's best " the lib IS the game " engineering .
- **SILVER -- w9_a ( THE CLOCKWORK ORRERY )** : the round 's richest
  interactivity -- the key surface 13/11/13/14 distinct streams per game (
  every game answers the deepest key spread in the fleet ) + the round 's
  largest self-fuzz ( 24,200 ) + the 1-8 gear re-dyes + the c clutch +
  the w wind on the lattice wheel . + THE RECOVERY : the context death
  mid-flight ( 3 headers , 0 commits ) , the re-summon read the
  inherited derivation + landed the full fleet with a NEW fourth game (
  syzygy , the scc dial ) + two honest fixes to the inherited work ( the
  tidebell strike guard + the settle starvation ) .
- **BRONZE -- w9_e ( THE GREENHOUSE CONSERVATORY )** : 100 facts +
  11,072 checks + the second-richest key surface ( 12/10/10/9 ) -- the
  g/1-8 dye seed-words re-fold the whole lattice every frame , the o/x
  valves live-reprice the dijkstra moisture map , + THE HOST FIND ( the
  run_scripted goodbye-frame drop , below ) .
- **THE INTERACTIVITY CITATION -- w9_h ( THE MUSEUM OF SMALL MACHINES )** :
  the redemption arc -- round one 's w_h was the author 's own complaint
  ( " i went to see w_h and it was not intractive at all , the run all
  took no input " ) ; round two 's museum answers THE STRANGEST keys in
  the fleet : the telegraph 's morse . - fist graded against the target ,
  the elevator 's 0-5 hall riders routed by the SCAN brain , the
  camdrum 's , . crank + the 1-4 tunes , the gum dispenser 's a/s/d
  coins + the IOU crank -- the round 's most original interactive
  mechanics , 11 bound keys incl. the . - morse pair the judge 's probe
  found on its own .

## the special awards

- best self-fuzz : w9_a 's planetlattice ( 11,300 single-game checks ,
  the lib 's make vs make_oracle + the app-vs-model key replays ) .
- best single mechanic : w9_h 's telegraph -- the morse key as the input
  alphabet ( the gap keys decode the wire onto the tape + grade the fist
  against the target ) .
- best recovery : w9_a + w9_c -- both context-deaths landed full fleets (
  the discipline proven twice in one round ) .
- best engineering honesty : w9_a 's two inherited-work fixes declared in
  the report ; w9_g 's own-brute order bug confessed ( 617/2000 fired ) .
- the live-drama award : w9_d 's atlasfolio -- the tide raise + the m
  overlay re-prices the ferries LIVE ( the kruskal/prim/boruvka trio
  agreeing on screen ) .

## the finds ledger ( the bug-hunt bonus )

1. **THE DOM ' S OWN FIND -- the e16175c INVERTED DEPTH ASSERT** : the
   author 's new ` asserts(!depth[def]) ` in the sweep 's two
   arrival/query seats is INVERTED ( the old guard ` || !depth[def] `
   skipped the depth-0 words ; the survivors are the live words with
   depth >= 1 -- the intended assert ` !!depth ` ) . FIRED DETERMINISTICALLY
   in the debug-gated fuzz lane ( the campaign died at [s101] on every
   seed ; the release judges never saw it -- the asserts r debug-only ) .
   the one-token fix ( !depth -> !!depth ) heals the campaign : 1,671,567
   checks / 0 fails after . the finds-ledger seat the fuzz exists to
   catch , caught on the author 's own rework the session it landed .
2. **THE ONE-TU ODR COLLISION ( w9_b x w9_d )** : both lanes shipped the
   ` lv_ ` prefix family ( lv_frame_bytes_v et al ) -- the one-TU judge
   caught the redefinition at the build ; the dom 's dlv_ rename on the d
   side heals it ( round one held this seat " by design -- the guard
   prefixes disjoint " , round two broke it once ) .
3. **THE HOST SETTLE-STARVATION RACE ( w9_a + w9_b + w9_c )** : run_piped
   with a small settle starves the stdin pump under load -- the trailing
   q never consumed , the goodbye pin flakes . all three lanes found it
   independently ( the fix : settle >= 30 ) -- a real contract find
   against tui_host.hpp itself .
4. **THE run_scripted GOODBYE-FRAME DROP ( w9_e )** : the direct face
   drops the quitting step 's final frame -- the second host-contract
   find of the round .
5. **THE value_alias MULTI-READ VOID ( w9_f )** : a multi-read voids the
   alias pour in update_all_copy_targets -- the alias survives only while
   it reads exactly one row . a lib semantic pin ( the author 's call
   whether the seat is wanted ) .
6. the w9_g ground-oracle ORDER bug : the round-one inherited brute 's
   roots-off-index-0 slip ( 617/2000 fired ) -- found + fixed in its own
   mx_ground_t .
7. NO wrong-answer repros : every kernel face agreed with every brute on
   every draw -- the criterion held across the round 's 72,495 checks .

## the standing invariants ( every game rides them )

1. THE CRITERION : make ( ) == make_oracle ( ) on every draw .
2. THE COUNT : the sweep 's return == the oracle 's return == the
   changed-words diff , where the game reads it .
3. THE VALVES : the second pass prices zero over the fixpoint .
4. THE FRAMES : every TUI frame 24 lines x 80 columns ( the judge 's own
   audit , 33 piped frames per game , 0 bad fleet-wide ) .
5. **THE INTERACTIVITY ( new this round ) : the input mutates the state ,
   the state effects the frame -- 32/32 games pass the judge 's play
   gates , the input-dead aggregate EXTINCT .**
