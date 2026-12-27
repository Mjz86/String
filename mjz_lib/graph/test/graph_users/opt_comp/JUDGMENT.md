# JUDGMENT.md -- the opt_comp competition ( the 2026-12-27 round , THE OPTIMIZING-COMPILER COMPETITION )

the shape : the author 's 6099a20 idea + the fd1c4bd rider ( " after
inspecting , do the competition this session ! , make sure u can last the
whole 5h " ) -- three subagent seats ( agents/oc_a..oc_c , the live_comp
seat mechanics : the thin wrapper + the worktree on sub/<name> + the
context.md protocol + the block/suspend blind lane ) , each told to make
the best optimizing compiler with the stuff in the graph lib ( the named
trio : the DCE + the algebraic simplification + the const fold , the
copyprop already inside ssa_linear_analysis ) , the IR-specific
optimizations encouraged , the time discipline told ( " less time means you
were smarter " -- the timing measured from the seats ' own logs , never
told ) .

## the lane ( how it ran )

- THE THEMES : oc_a THE CLASSICAL PIPELINE ( the lib 's own opt kernels
  front and center ) , oc_b THE ALGEBRA ENGINE ( the idiom fleet ) , oc_c
  THE VERIFICATION MONSTER ( the adversarial differential ) .
- oc_b + oc_c landed whole ( one lane each , the sub --commit + --finish
  protocols ridden clean ) . oc_a died THREE TIMES of the context window (
  the incarnations at ~31m + ~30m + the instant-launch refusals ) -- the
  seat 's context.md carries the COMPLETE blueprint ( the A1-A3 + B1-B3
  stages : the run_constant_propagation event/source encoding , the
  dummy-phi trick for eliminate_dead_code , the CFG rewrite with
  merge_straight_line_blocks ) , so per the 64dcd9e direct-authoring
  precedent the dom landed the LEAN form of the lane 's own design in-session
  ( the calculate_live_defs cross-gate was the lane 's own blueprint idea ) .
- THE MERGE : the three sub branches merged onto fix ( the ort strategy ,
  clean -- the fleets' dirs r disjoint ) . THE ONE-TU JUDGE caught ONE
  cross-lane collision exactly as the live_comp round did : agent_b 's
  expr_to_text ( nested in minijz_ns::algbr_ns ) vs the parent 's
  optz_compiler.hpp expr_to_text -- the ambiguity died at the compile ,
  the dom 's rename ( expr_to_text -> optz_expr_to_text , the live_comp
  dlv_ precedent : heal on the dom 's side ) healed it .

## the judge 's OWN run ( not the agents ' )

THE ONE-TU JUDGE : all three fleets ' headers in ONE translation unit ( the
a + b + c usage headers , the strict set ` g++ -std=c++2a -O2 -Wall
-Wextra -Wshadow ` , zero warnings ) -- the six gates in one binary ,
**EXIT = 0** :

- agent_a : the 7-seat fleet + the 4 pinned forms + THE CROSS-GATE (
  calculate_live_defs == the reference BFS ) + the fuzz 200 draws / 0
  failures.
- agent_b : the 13 pinned seats + the 11-program fleet ( 66 samples , 210
  prints , 0 failed ) + the fuzz 300 draws / 1200 differentials / 2560
  print sites , 0 failures.
- agent_c : the 12 pinned seats + the 12 contract gates + the 2000-draw
  adversarial fuzz ( 12,117 sample runs , 12,117 print-count checks ,
  62,301 per-site value checks , 12,117 input-cursor checks , 0 failures )
  -- re-verified at 400 draws inside the judge TU itself.

## the timing ledger ( the seats ' own logs , the fleet-status span )

| fleet | the era | the story |
|---|---|---|
| oc_b | **22m** | one clean lane , the round 's time-discipline mark |
| oc_c | 32m | one clean lane , the verification volume done lean |
| oc_a | 156m | three context deaths + the dom 's lean landing |

## the podium

- **GOLD -- AGENT C ( the verification monster )** : the round 's criterion
  IS the differential , and C owns it : 2,000 adversarial draws over an
  11-family trap catalog ( dead inputs x338 , loop-carried phis , the
  equal/unequal joins , the div/mod guards , the uninit ghost reads , the
  same-arg cmps , the copy/neg chains , the mixed trees ) , 62,301
  per-site value checks + the 12,117 input-cursor ( consumption-order )
  checks -- the cursor seat is C 's own insight , the round 's sharpest
  correctness lens . the compiler itself is complete AND careful : the
  pure-def CSE , the trivial-phi joins , THE x/x TRAP REFUSED ( x/x is NOT
  1 at x = 0 under the interpreter 's guard -- the one identity half the
  world gets wrong , caught + pinned as its own seat with the x=0 sample )
  , the folded-phi-needs-no-carriers refinement , the standing make ==
  make_oracle contract gate. 12 pinned seats , 12 contract gates , 0
  failures , the measured wins : 57,147 defs -> 26,236 live ( 54.1% dead )
  over the fuzz.
- **SILVER -- AGENT B ( the algebra engine )** : the deepest IR-specific
  OPTIMIZATION work of the round -- THE LINEAR-FORM REASSOCIATION over the
  analysis 's own affine license ( (x+1)+1 -> x+2 , (x*c1)*c2 -> x*(c1*c2)
  , the residue collapses (x+1)-1 -> x , the offset comparisons x < x+c ,
  the guard-exactness family 0/x -> 0 + x%(-1) -> 0 + x/(-1) -> -x , the
  bool-origin double-not , the phi joins , the strength-reduction policy
  proven exact in its own dedicated differential seat ) -- a ~25-identity
  catalog WITH the honest REJECTED list ( x/x , (x*c)/c , x/2^k -- each
  with the reason ) . 13 pinned seats + the 11-program fleet + 300 draws /
  1,200 differentials / 2,560 prints , 0 failures , the measured wins :
  6,761 defs -> 2,239 live ( 66.9% dead -- the round 's highest
  elimination rate ) . AND the time-discipline mark : 22m , the fleet 's
  fastest lane. the silver not the gold only for the soundness caveat the
  agent itself flagged honestly ( the no-overflow-domain identities kept
  in-domain by its gates ) -- C never needed one.
- **BRONZE -- AGENT A ( the classical pipeline )** : the design was the
  round 's most ambitious ( the ssa_opt kernels wired through the minijz
  IR : the const-prop event encoding , the dummy-phi DCE , the CFG rewrite
  + merge ) and it survived three context-window deaths in the seat 's
  context.md blueprint ; the lean landing rides the parent 's optz engine
  + THE LANE 'S OWN CROSS-GATE -- calculate_live_defs ( ssa_live.hpp , the
  library 's IDF-closure kernel ) checked against a reference BFS on every
  program + every draw ( 7/7 + 200/200 exact agreements , 0 failures ) --
  the kernel-as-oracle discipline , the classical pipeline 's own point.
  the honest report + the blueprint ride for a future session 's
  heavyweight build.

## the special awards

- THE TIME DISCIPLINE : agent B ( 22m -- the logs ' own ledger ) .
- THE CATCH OF THE ROUND : agent C 's x/x refusal ( the zero-guard trap ,
  pinned with the x = 0 sample ) -- mirrored by agent B 's honest
  REJECTED-identities list ( the same trap , the same verdict , from the
  optimization side ) .
- THE RECOVERY PRECEDENT : agent A 's lane -- the third 64dcd9e
  application ( the context-hungry lane + the dom 's direct authoring from
  the saved blueprint ) .

## the scoreboard ( the judge 's own numbers )

| fleet | pinned seats | fuzz draws | the differentials | the failures | the era |
|---|---|---|---|---|---|
| C | 12 + 12 contract gates | 2,000 | 12,117 samples / 62,301 site checks | 0 | 32m |
| B | 13 + the 11-prog fleet | 300 | 1,200 / 2,560 prints | 0 | 22m |
| A | 7 + 4 forms + the cross-gate 7/7 | 200 | 200 checks + 200/200 gate | 0 | 156m* |

* the oc_a era includes the three dead incarnations + the dom 's lean
authoring -- disclosed , the blueprint + the report carry the split .
