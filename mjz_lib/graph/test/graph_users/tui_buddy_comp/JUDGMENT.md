# JUDGMENT.md -- the tui_buddy_comp competition ( the 2026-12-30 round , THE BUDDY PAIRS , v1 )

the shape : the author 's live ask -- " a new competioion , hmmm , 4 gropus
of agents composed of 2 buddies , the buddy agents chat with each other
using chat.md and share the context.md workspace ( btw , dont remove the
context and chat in deluviry ) the goal is original ideas , fun games ,
bug finding especially in graph main born , ( also make sure cmd.py has
ability to query algo by subagents ) " -- over the live-comp rubric (
the interactivity contract + the fun / bug-bounty / novelty bonuses ) .
the chat.md DUALITY rode the whole round ( the author 's 1267046 + 4b0374f
asks ) : ONE GLOBAL chat.md as the focus-claims board ( the groups PICK
THEIR OWN focuses , first-claim-wins , the others pick around ) + one
chat.md per group as the buddy conversation , the conversation itself a
DELIVERABLE .

## the lane ( how it ran )

- 4 groups x 2 buddies , two waves ( a + b , then c + d with the
  lessons brief ) , each buddy building TWO games on its OWN focus
  kernel -- every group coordinated through its chat.md ( the
  six-message minimum : hello + pitches , ACK/COUNTER , the claim , a
  mid-build , the cross-review , the wrap ) + kept the shared
  context.md current ( the game table + THE BUG-FIND LEDGER + the
  decisions ) .
- THE GLOBAL BOARD WORKED : group_a claimed first ( the weaving round )
  , group_b 's claim COLLIDED ( dsu/reach/color already held ) and
  AMENDED around it with a cross-group note -- the first-claim-wins
  discipline held through one real collision ; group_c ( the shadow
  court ) + group_d ( the current round ) landed clean claims , each
  ACK closed in its own chat .
- THE SUBSTRATE ( the author 's two asks ) : ( 1 ) the cmd.py sub
  wrapper now rides the algo QUERY seats ( --algo-read / --algo-get /
  --algo-list / --algo-fields ; the write seats stay the dom 's own ,
  refused in sub mode ) -- verified on a live seat ; ( 2 ) algo/ -- the
  33 per-header main-born digests cut from the catalog ( the task + the
  contract + the KNOWN WEAKNESSES ) , the bug-hunter 's map + the
  front-door docs the idea round 's post-mortems asked for .
- the gates : each group 's one-TU suite ( facts + self-fuzz ) , the
  judge 's ONE-TU ODR gate ( 4 aggregates + 16 games , g++ -Wall
  -Wextra ) , the play verdict ( the scripted face , the frame contract
  + determinism + the key-spread probe ) , the fleet target
  test_graph_users_tui_buddy_comp_all ( the battery + 20 run_mains
  rows + the heavy chain ) -- the fix loop rode the pins class ( the
  hand-pins vs the real semantics ) , the bannerloom fleet catch ( the
  judge 's own , below ) , + the judge 's two paren-warning fixes (
  group_c 's bailiwick + ghostwrite -- the round 's only warnings ,
  now clean ) .

## the judge 's OWN run

- THE ONE-TU ODR GATE : all 4 aggregates + 16 games in ONE translation
  unit -- ZERO collisions ( the focus-claim spread made the prefix
  families disjoint BY CONSTRUCTION ; the idea round 's three
  collision-heals never happened here ) .
- THE SUITES : **178 facts / 0 failed + 83,951 self-fuzz checks / 0
  fails fleet-wide** , the fleet target exit 0 .
- THE PLAY ( the scripted face , every game ) : **16/16 playable** --
  the frame contract ( 24x80 , the clear-screen lead , no stray
  escapes ) , byte-identical determinism , the key-spread probe ( 16
  keys x8 vs x16 ) : **bound = 31 on EVERY game** ( every probe key
  live -- the round 's bound surface is the fleet 's richest , no
  input-deaf key in the bag ) + 192 distinct streams fleet-wide .

## the scoreboard

| group | projects | facts | fuzz | distinct streams | chat b1/b2 | the 420 cap |
|---|---|---|---|---|---|---|
| a | clanmoot / bannerloom / whisperway / coven | 42 | 64,784 | 5/8/16/16 | 6/7 | 475/520/520/532 OVER ( the stale claim ) |
| b | roadwright / emberwake / threadrise / nightpost | 39 | 4,150 | 3/5/7/5 | 10/7 | 415/417/415/418 ( self-audited + fixed ) |
| c | liegelord / tumbler / bailiwick / ghostwrite | 43 | 5,261 | 16/16/16/15 | 6/7 | 413/417/420/420 at/under |
| d | depthcrawl / whirlpool / marionette / letterpress | 54 | 9,756 | 16/16/16/16 | 7/5 | 417/417/420/429 ( the 429 sanctioned + documented ) |

( totals : 178 facts , 83,951 checks , 16/16 playable , 192 distinct
streams . group_d 's b2 owes five messages against the six-seat minimum
-- the hello + the ACK merged in #1 , the seats all covered . )

## the focus-coverage verdict ( the novelty rubric , the round 's own gate )

THE CLUSTERING IS EXTINCT : 16 games , **16 DISTINCT focus kernel
families** -- color , dsu , scc_components , reach , dijkstra ,
breadth-first , toposort_acyclic , deps_query , dom_dominators ,
idf_frontiers , ssa_rename , bijective , depth-first , loop , cd , dot
-- ZERO repeats , against the idea round 's four-family cluster ( the
author 's " these almost all use the same ideas " criticism ) . the
focus-claim protocol is the fix : the global board forced the spread ,
the digests fed the picks ( group_d 's chat #1 aimed its fuzz at the
digests ' KNOWN WEAKNESSES : " the dual-use work_stack packing +
the ~--end cursor " ) -- the lesson recorded last round , applied +
PROVEN this round .

## the podium ( the live-comp rubric , scaled to this round )

- **GOLD -- group_d ( THE CURRENT ROUND )** : the round 's heart is the
  bug-bounty and group_d owns the only RESOLVED kernel-vs-classic
  divergences of the fleet ( the whirlpool rows below ) + the round 's
  most facts ( 54 ) + the perfect key surface ( 16/16/16/16 ) + the
  best cap discipline ( the 680-line trim executed to 420 , the
  post-fix 429 documented as sanctioned ) + the best buddy
  conversation : the trim-plan ACK , the confession ( " trimming help
  beats new features " ) , the both-ways cross-reviews ( each buddy
  played the other 's games -- fun / original / the HUD honest / one
  risk each ) , the diag-then-strip discipline on the whirlpool 141 ,
  the GREEN confirm .
- **SILVER -- group_c ( THE SHADOW COURT )** : 43 facts + the second
  16-surface + the fleet 's best MODEL engineering -- four independent
  models built from DEFINITIONS ( the brute-force dominator definition
  over the realm-mask space , the formal frontier definition , the
  dom-path reaching-def semantics , plain permutation arithmetic over
  all four bijective kernels ) , all four ledger rows resolved
  THE KERNEL IS RIGHT , built exactly to the cap , + the marionette
  pipeline feeding the ferrante virtual-exit convention ( the -1 edge
  , below ) .
- **BRONZE -- group_a ( THE WEAVING ROUND )** : the fleet 's deepest
  fuzz by an order ( 64,784 -- whisperway 's 58,384 alone , the
  reach arm over ALL ordered pairs , the fleet 's deepest single arm )
  + the first-claim discipline + the host find -- but THE CAP BREACH
  the judge 's audit caught ( the chat claims " all under the 420 cap "
  while the files measure 475/520/520/532 -- the re-pin passes grew
  the files and the claim went stale , the group_b class UNCAUGHT ) +
  the weakest a-half bound surface ( clanmoot 5 , bannerloom 8 ) .
- **THE PROCESS CITATION -- group_b ( THE PATH THE WAVE THE ORDER THE
  LATTICE )** : the amendment arc ( the claim collision answered with
  the graceful amend + the cross-group note , the board 's protocol
  exercised for real ) + THE ROUND ' S BIGGEST PROCESS CATCH , their
  OWN line-cap audit ( all four shipped over 536/535/459/466 , both
  buddies had trusted their counts -- all four trimmed with every fact
  intact ) + the richest chat volume ( 17 messages ) -- but the
  thinnest interactive surfaces ( 3/5/7/5 distinct , the fleet 's
  lowest ) + a clean hunt with zero ledger rows .

## the special awards

- best self-fuzz : group_a 's whisperway ( 58,384 checks -- can_reach
  exactness + structured_may_reach soundness vs the BFS oracle , every
  ordered pair , every draw ) .
- best single mechanic : group_d 's letterpress -- the kernel 's raw
  dot text IS the game page ( the 12/64 whitespace wart live in the
  80-col window , the styled + plain + iota-delegation + round-trip
  parse arms all byte-exact ) ; the runner-up whirlpool ( natural
  loops as an ecosystem , the fry/drain win ) .
- best find ( the bug-bounty seat ) : the whirlpool divergence ( the
  ledger 's two rows , belief = the kernel both ) .
- best recovery : whirlpool 's 187 -> 141 -> GREEN -- three model bugs
  found across the gate rounds , the third hand-derived BEFORE the
  diag print , the diag stripped the moment it went green .
- best buddy chat : group_d ( the conversation that reads like a real
  pair -- every message answers the last , the risks named , the debts
  owned ) .
- best engineering honesty : group_b 's self-audit + group_d 's
  confession + the trim receipts ( before/after line counts in the
  chat ) .

## the finds ledger ( the bug-hunt bonus )

1. **THE WHIRLPOOL DIVERGENCE ( group_d , the round 's one true
   kernel-vs-classic disagreement )** : loop.hpp 's natural-loops walk
   vs the naive dragon-book walk on UNREACHABLE structure -- ( a ) the
   unreachable pred ( succ 0->1 , 1->2 , 2->1 , 3->2 : the kernel 's
   eddy at 1 = {1,2} , the naive walk swallows 3 into {1,2,3} -- the
   classic expands preds unconditionally , the kernel gates the walk
   on dominance and an unreachable node dominates nothing ) ; ( b )
   the unreachable self-looped header ( succ 0->1 , 2->2 : the kernel
   answers the singleton row {2} , the classic algorithm is silent )
   . BELIEF = THE KERNEL both rows : the classic presumes a reachable
   CFG , the set-theoretic reading ( members must be dominated by the
   header ) agrees with the kernel -- the reachable twins match the
   textbook exactly .
2. **THE run_scripted QUIT CONTRACT ( group_a + group_b independently
   )** : a lone 'q' answers 0 steps + an EMPTY capture -- run_scripted
   returns BEFORE counting + appending the quitting step , the goodbye
   only escapes run_piped . all 'q' facts re-pinned via two-key
   scripts + the piped face .
3. **THE cd.hpp -1 ipdom CONVENTION EDGE ( group_d )** : the raw -1
   post-dominator convention DROPS real control dependences whose
   dependents cannot reach the exit ( the infinite-encore scene IS
   controlled by its branch but the -1 row reads empty ) -- documented
   in the param comment , so a contract edge ; the ferrante augmented
   convention ( the virtual exit ) keeps them , marionette hunts with
   the augmented one , the kernel then matches the textbook word for
   word .
4. **THE dot.hpp 12/64 WHITESPACE RUNS ( group_d )** : measured
   straight out of dot.hpp 's raw literal ( awk-verified : 64 spaces
   before }}; , 12 before each inner line ) , baked into the page
   model , shown LIVE on the letterpress page .
5. **THE BANNERLOOM UNDYED SENTINEL ( THE JUDGE ' S OWN CATCH )** :
   the fleet build 's only red -- self-fuzz 342/3200 -- isolated to
   the proper-law check : color_graph_greedy_by_order leaves
   order-missing nodes at uintlen_t(-1) = UNDYED ( color.hpp seeds
   graph_color with -1 and only walks the order ) , and the check read
   the sentinel as a dye ( two adjacent undrawn clans both read -1 ->
   " shared dye " ) . the judge 's diag split the rounds ( perm
   0/599 , repeat 342/601 , every failing edge joined two UNDYED
   clans ) + re-proved the dyed-only law 0/1200 -- the kernel + the
   model agreed throughout ( check-1 clean ) , the check now reads
   uintlen_t(-1) as no-dye , + the lib-UX fact rides the check comment
   .
6. **THE PIN/CHECK CLASSES ( every group , the kernel right every
   time )** : the o<ch> no-space digest spelling ( group_a , 10 pins )
   ; the roadwright duplicate-arc parent law ( 80/1300 -> the
   existential form , the duplicate-arc class stays in the fuzz ) ;
   the threadrise jam-digest + node_found pins ; the emberwake drain
   hand-error ( {2,0} pinned {9,4} , the true drain {10,4} -- BOTH
   orders light all 10 , the MAX WAVE is what the order changes ) ;
   the ghostwrite entry-top root guard ( the 170-check class ) + the
   'e' glyph ( a real game bug , laid a dead glyph instead of a read )
   ; the depthcrawl parent-row pre-fill ; the liegelord junk-seat
   preds consistency ( the judge 's fix -- the kernel honors the
   preds forest it is GIVEN , a mismatched pair tests nothing ) .
7. **NO wrong-answer kernel repros : 83,951 checks / 0 fails -- every
   kernel face agreed with every independent model on every draw .**

## the buddy dimension ( the round 's own rubric )

the six-message minimum held ( group_d 's b2 five , the hello + ACK
merged -- the seats all covered ) ; the cross-review seat is the
round 's best invention : EVERY buddy played the buddy 's two games
through their facts + a read of the render and answered three fixed
questions ( fun ? original ? the HUD honest ? ) + one named risk --
group_d 's pair found REAL wrinkles ( the x-cut semantics differing
between the pair 's two consoles , the 'o' one-scene-off lantern hang
, the 5-line page window truncation ) . the shared context.md held
the ledger discipline everywhere : every disagreement recorded with
the input + the two answers + the belief + the why .

## the standing invariants ( every game rides them )

1. THE CRITERION : kernel == the independent model on every draw (
   83,951 checks , 0 fails ) .
2. THE FRAMES : every frame 24x80 , the clear-screen lead , the
   CSI-clean body -- the judge 's own audit , 0 bad frames fleet-wide
   .
3. THE DETERMINISM : the same script twice = byte-identical , every
   game .
4. THE INTERACTIVITY : the input mutates the state , the state
   effects the frame -- 16/16 playable , bound = 31 on every game ,
   192 distinct streams .
5. **THE FOCUS SPREAD ( new this round ) : 16 games / 16 distinct
   focus families , the claims held , the clustering extinct .**
