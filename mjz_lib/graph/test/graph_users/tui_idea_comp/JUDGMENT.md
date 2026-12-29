# JUDGMENT.md -- the tui_idea_comp competition ( the 2026-12-30 round , THE OWN-IDEAS ROUND , v1 )

the shape : the author 's live ask -- " i think that its time for a new
competition , the agents pick their own ideas 4 projects each , 8 agents
, tui intractive programs using graph lib ... and the jusment similar to
live comp tui " -- over the w9 live-comp rubric ( the interactivity
contract + the fun / bug-bounty / novelty bonuses ) . the economy rule
rode the whole round ( the author 's " u must be economic with ur token
spent " -- the 420-line caps , the compact facts , the one judge binary ) .

## the lane ( how it ran )

- 8 lanes , two authoring waves + one relaunch ( the first g/h run died
  to a session recycle before writing -- the relaunch brief carried the
  write-early discipline + every wave-1/2 lesson ) .
- THE AUTHOR 'S THREE MID-ROUND ASKS ( d30e071 ) all paid : ( 1 ) the
  lib-UX post-mortems ( the eight agent_*_lib_ux.md files -- the lanes '
  experience of the lib , the fix-vs-main question , the memory-pattern
  verdicts + one improvement ask each ) ; ( 2 ) LIBTEST ACCOUNTS THE
  GAMES ( the battery wrapper 's tui_idea_* rows ride run_all_graph_tests
  through the alllib chain -- the d30e071 ask ) ; ( 3 ) the full-rubric
  judgment below ( incl. his novelty criticism , scored honestly ) .

## the judge 's OWN run

- THE ONE-TU ODR GATE : all 8 aggregates + 32 games in ONE translation
  unit , g++ -Wall -Wextra , ZERO warnings , ZERO collisions ( TWO name
  collisions healed in-flight : gatehold b/c + cascade a/d inside the
  round , hearsay h vs the OLD tui_comp 's rumormill at the battery gate
  -- the cross-competition ODR class the live round never met ) .
- THE SUITES : 383 facts / 0 failed + 30,680 self-fuzz checks / 0 fails
  fleet-wide , exit 0 .
- THE PLAY ( the scripted face , every game ) : 32/32 playable -- the
  frame contract ( 24x80 , the clear-screen lead , no stray escapes ) ,
  byte-identical determinism , the key-spread probe ( 16 keys x8 vs x16
  presses : 992 bound-key hits , the saturating movers distinct-but-
  clamped ) , 426 distinct streams fleet-wide .

## the scoreboard

| lane | projects | facts | fuzz | distinct streams |
|---|---|---|---|---|
| a | dyeshed / cascade / wardkeep / firebreak | 41 | 7,200 | 7/8/7/9 |
| b | dyeveil / kilnorder / sparkfall / gatehold | 42 | 2,400 | 6/7/9/7 |
| c | spillway / glasshouse / mothlamp / gatehall | 49 | 3,600 | 16/15/16/16 |
| d | cistern / pigment / gatekeep / beacon | 51 | 7,000 | 15/16/16/16 |
| e | choir / galley / pigeon / citadel | 43 | 2,080 | 15/16/13/16 |
| f | stewline / portcullis / banquet / theseus | 60 | 2,400 | 15/16/16/15 |
| g | wellfield / airwave / snowmelt / dragnet | 46 | 2,800 | 12/13/15/15 |
| h | hearsay / peckorder / redtape / turnstile | 59 | 2,800 | 16/16/16/15 |

( totals : 383 facts , 30,680 self-fuzz checks , 32/32 playable . )

## the novelty verdict ( the author 's criticism , scored honestly )

THE CRITICISM STANDS : " these almost all use the same ideas " -- the
fleet clustered HARD on four kernel families : coloring x7 ( dyeveil ,
dye-shed , choir , peckorder , airwave , pigment , banquet ) , toposort
x8 ( cascade , kilnorder , spillway , galley , cistern , stewline ,
redtape , snowmelt ) , BFS x7 ( firebreak , sparkfall , mothlamp ,
beacon , pigeon , wellfield , hearsay ) , dominators x8 ( wardkeep ,
gatehold , gatehall , gatekeep , citadel , portcullis , turnstile ,
dragnet ) -- ONE A* lane ( pigeon ) + ONE post-dominator ( dragnet ) as
the only outliers . the mst / flow / SCC / euler / matching / interval
families went UNTOUCHED ( the live round 's gold lane rode four
families , this round 's best rode one each of the same four ) . the
lesson recorded for the next round : the own-ideas brief needs a
kernel-family quota per lane ( the originality the author asked for
cannot emerge from eight agents reading the same header list in the
same order -- the brief must force the spread ) .

## the podium ( the live-comp rubric , scaled to this round )

- **GOLD -- agent_f ( THE FEAST AND THE LABYRINTH )** : the round 's
  highest facts ( 60 ) + the deepest interactive mechanics -- theseus '
  H/J/K/L flee-vs-seal asymmetry ( the player bends the BFS parent field
  the beast rides ) , banquet 's calling-line re-seat puzzle , portcullis '
  one-way dig puzzle -- + the round 's best recovery ( renamed galley ->
  stewline mid-flight after the collision call , trimmed under pressure ,
  landed green ) + the honest 455-518-line overage confessed .
- **SILVER -- agent_d ( THE KINGDOM WORKS )** : 51 facts + 7,000 checks
  ( the round 's largest fuzz ) + the richest HUD boards ( the wave
  ladders , the palette , the gate chains ) + the fleet 's best
  kernel-model discipline ( every fix pass landed on the first reply ,
  incl. the multi-source-drain law + the fresh-app quit law found by its
  own reasoning ) + THE BASE.HPP FIND ( the merge-conflict markers in
  the lib -- caught while reading , reported , the dom 's fix verified ) .
- **BRONZE -- agent_c ( THE ESTATE KEEPER )** : 49 facts + the fleet 's
  most improved arc ( the first run 's 220-fail fuzz arm + the mothlamp
  pins , both re-derived to exact -- the whirlpool-escape Kahn law is a
  real toposort invariant , correctly stated ) + 16/15/16/16 distinct
  streams ( the richest key surfaces with d + h ) .
- **THE INTERACTIVITY CITATION -- agent_h ( THE NIGHT CIVIC ATLAS )** :
  the round 's strangest keys -- hearsay 's ranked-gossip flood law
  ( rank 2 seeds only where rank 1 's flood already drained -- the
  multi-source BFS contract as a GAME RULE ) , redtape 's cohort wave
  ledger with the cycle-blocked tail , turnstile 's depot-crown choke
  walk + the idom-chain tour . + the round 's best lib-UX questionnaire
  ( the packed-return find , the scratch-face naming ask ) .

## the special awards

- best self-fuzz : agent_a ( 7,200 checks -- 1,800 x4 , every arm an
  independent model ) .
- best single mechanic : agent_h 's hearsay ( the drain law as the game ) .
- best find ( the bug-hunt bonus , the live rubric 's seat ) :
  ( 1 ) agent_a 's firebreak uint64 shift-overflow ( the 70-cell board
  x 1<<65 wraps -- a REAL bug in its own walls bitmask , found + fixed
  by its own re-derivation ) ; ( 2 ) agent_h 's turnstile fuzz-harness
  leak ( the default-snake edges re-entering the randomized square --
  a harness bug caught by its own numbers ) ; ( 3 ) the dom 's own :
  the base.hpp merge-marker left by the 53rd-round merge race . the
  lib kernels themselves : ZERO wrong-answer repros across 30,680
  checks -- every kernel face agreed with every independent model on
  every draw .
- best recovery : agent_f ( the mid-flight rename + trim ) .
- the live-drama award : agent_d 's beacon ( the fog-wall opening lights
  the ward tower at level nine -- the win script ) .

## the lib-UX digest ( the author 's first ask -- the eight post-mortems )

the lanes agree , one voice ( the eight agent_*_lib_ux.md files carry
the full text ) :
1. THE EXPERIENCE : the CSR substrate is genuinely smooth --
   make_basic_forest over vector<vector> fed every kernel identically ,
   + the requires-clause contracts made every error point at the
   caller 's lambda , never the template guts . THE FRICTION IS DOCS :
   the semantics live in source bodies , not banners -- the toposort 's
   packed 2n return ( waves [0,n) + order [n,2n) , -1 cycle-blocked ) ,
   the BFS seed-at-1 / 0-unvisited , the greedy 's color<<1|bit packing
   , the dominators ' four overloads -- every lane learned the lib by
   reading its bodies ( agent_e 's one-line ask : " document the front
   door " ) .
2. FIX vs MAIN : the distinction was INVISIBLE to consumers -- the
   kernels all read one hand ( version_t{} , MJZ_CX_FN , pair_t ,
   ranges ) . the split the lanes FELT : value-returning faces vs
   caller-supplies-scratch faces ( the BFS zero-init + the toposort 's
   own wave_que ) -- the scratch faces fail SILENTLY when mis-used ( a
   wrong zero-init reads garbage ) + the names do not say which they
   are .
3. MEMORY : happy at game scale -- traversal_result_t 's two flat
   arrays + the sequential get_toes_of scans r cache-perfect , the BFS
   kernel allocates nothing internally . the WASTE : every app rebuilds
   rows + CSR ( + make_inv for the dominator lanes -- a second full CSR
   just for preds ) on EVERY keystroke , ~3+3 allocations for a
   one-edge change . the asks : an edge-mutable persistent CSR ( agent_d
   + agent_f ) , reusable kernel scratch ( agent_b + agent_c ) , the
   dummy-lambda-free convenience tier ( agent_a + agent_b + agent_c ) ,
   a pred-included builder to spare the make_inv round-trip ( agent_h ) .

## the standing invariants ( every game rides them )

1. THE CRITERION : kernel == the independent model on every draw (
   30,680 checks , 0 fails ) .
2. THE FRAMES : every frame 24x80 , the clear-screen lead , the CSI-clean
   body -- the judge 's own audit , 0 bad frames fleet-wide .
3. THE DETERMINISM : the same script twice = byte-identical , every game .
4. THE INTERACTIVITY : the input mutates the state , the state effects
   the frame -- 32/32 playable , 992 bound-key hits .
