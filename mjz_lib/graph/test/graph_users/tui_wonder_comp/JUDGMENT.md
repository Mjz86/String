# JUDGMENT.md -- the tui_wonder_comp competition ( the 2026-12-26 round , THE SUBAGENT-RUN " CORRECT WAY " ROUND )

the shape : the author 's asks -- the 845a31a " run an 8 agent 4 project one
, with diverse themes , like the other ones i said judgemtcriteria would be
that way , especially a fun instractive ui i can use ... the projects
preferably would have iriginal ideas , bonus if they used my linear header ,
other headrs in opt and graph r genrally things to use , and , bonous if they
find the most bugs along the way ( not as the goal tho , just bonous ) " over
the d936f9f " the correct way " ask ( " the agents author their OWN projects
through the subagent seats , they had to wonder and they often found bugs
along they way , they often had creative ideas " ) + the 170b12c/64dcd9e
riders ( the themed prompts , the 4x4-per-agent shape , the timing strategy
TOLD -- less time = scored higher -- NEVER the log ) . THE LANE : EIGHT
themed agents x FOUR games each through the REAL --subsetup seats ( the
worktrees , the branches sub/w8_* , the wrapper-ridden commands ) , the dom
judging from the OUTSIDE -- the 35th round 's directly-authored
tui_lattice_comp fleet stands as the surface 's own reference .

## the lane ( how it ran )

- 8 seats opened ( agents/w8_a..w8_h , the thin wrappers + the worktrees ) ,
  the themed prompts ridden down the Task lanes ( two waves of 4 -- the 3GB
  box ) , each agent authoring ITS OWN 4 games + the aggregate + the report
  on ITS branch .
- w8_h hit a context deadline mid-flight ( all four headers authored , 0
commits ) -- the seat 's context.md carried the full derivation + the
pinned machine data , the re-summon read it FIRST + landed the fleet ( the
block-protocol 's recovery discipline , the same shape ) .
- THE NEW --fleet-status SEAT ( the 845a31a " extend and shape cmd,.py "
latitude ) : the dashboard over the registered seats -- the branch tip ,
the commits , the files , THE AGENT-ERA TIMING ( the seat 's git.log
first-to-last stamp span , read by the dom ALONE -- the 6c5abe8 source ,
never told to the agents ) , the block state .
- the 8 branches merged onto fix ( the ort strategy , all clean -- the
agents ' guard prefixes disjoint : the ONE-TU safety held by design ) .

## the judge TU ( the dom 's OWN run , not the agents ' )

all **32 game headers + the 8 aggregates in ONE translation unit** ( the
strict clang-19 no-I lane , zero warnings , 43.7s build ) under
MALLOC_CHECK_=3 : **0 of 40 seats failed** -- the 8 aggregate suites + the 32
frame audits ( every game 12 frames , every frame exactly 24 lines x 80
columns , 384 frames ) -- **571 pinned facts / 0 FAIL** + **119,843 self-fuzz
checks / 0 fails** ( the agents ' own LCG-vs-brute differentials re-run
inside the judge TU ) .

## the timing scoreboard ( the 64dcd9e ask -- the git.log eras )

| fleet | era | note |
|---|---|---|
| w8_e GREENHOUSE | 13m | the round 's fastest full delivery |
| w8_c TELEGRAPH | 16m | |
| w8_g MENAGERIE | 20m | |
| w8_b BAZAAR | 21m | |
| w8_a ORRERY | 23m | |
| w8_d GARRET | 27m | the 47.7k-check fleet |
| w8_h MUSEUM | 34m | includes the context-death + the resume gap |
| w8_f FOUNDRY | unmeasured | THE WRAPPER BYPASS : the seat 's git.log holds ONE entry ( the open line ) -- the commands never rode the wrapper , the timing evidence died with the discipline ( the tell itself is data ) |

## the scoreboard

| fleet | projects | facts | fuzz | the theme |
|---|---|---|---|---|
| a | escapewheel / bellchanges / geartrain / fuseechain | 68 | 6,750 | THE CLOCKWORK ORRERY |
| b | fracsplits / funicular / modring / primery | 68 | 3,529 | THE ABSURD ARITHMETIC BAZAAR |
| c | morserelay / switchyard / tickertape / sparewire | 71 | 6,504 | THE TELEGRAPH SIGNAL OFFICE |
| d | contourloom / atollglass / fenlamp / ridgewatch | 117 | 47,672 | THE CARTOGRAPHER ' S GARRET |
| e | espalier / phloemfeed / graftbench / bloomwheel | 56 | 39,428 | THE GREENHOUSE CONSERVATORY |
| f | cruciblefire / cupelbeads / temperrack / quenchwave | 60 | 3,900 | THE FOUNDRY & ASSAY OFFICE |
| g | antmarch / fireflyglade / flywaygate / lemmingrace | 71 | 7,200 | THE MENAGERIE ARCADE |
| h | marblefall / delayline / semaphoreworks / coinbrass | 60 | 4,860 | THE MUSEUM OF SMALL MACHINES |

## the podium

- **GOLD -- w8_d ( THE CARTOGRAPHER ' S GARRET )** : 117 facts ( the round 's
  highest ) + 47,672 checks ( the round 's largest ) across the round 's
  widest honest surface span -- contourloom rides THE CRITERION twice ( the
  word-for-word + both valve counts , zero at the fixpoint ) , atollglass
  re-draws the archipelago LIVE when the typhoon breaks the back lane
  ( 7 -> 9 islands on screen ) , ridgewatch 's avalanche shears the middle
  lap + the profile re-draws , fenlamp lights THE ETERNAL FEN ( DF(5)={5} --
  its own header 's lamp ) . the round 's best engineering honesty : three
  hand-derived " obviously right " pinned facts were WRONG ( the harbor
  master 's target , the ferry count , the twin dedup ) -- the cloth was
  right every time , and the report says so .
- **SILVER -- w8_e ( THE GREENHOUSE CONSERVATORY )** : 39,428 checks ( the
  second largest ) at the round 's FASTEST full-delivery era ( 13m ) --
  espalier pins the WHOLE lattice wall ( the 64-cell join + the 512-triple
  laws + the 256-cell presence table ) , graftbench 's scion-names-its-stock
  in ONE hop + the two-stock-UNINIT rule , phloemfeed 's 13,386-pair flood
  differential , bloomwheel 's seasonal SCC clumps -- + the independent
  quirk find ( join_lattice(1<<CPY) answers impure , the fold-seed
  semantics ) .
- **BRONZE -- w8_g ( THE MENAGERIE ARCADE )** : THE ROUND 'S REAL BUG FIND --
  `def_t::join_lattice(make_lattice(value_alias_op))` answers
  `impure_or_constlike_op` , NOT `value_alias_op` -- the make_lattice /
  join_lattice ROUND-TRIP BREAKS on the singleton {CPY} mask ( the ASH x CPY
  collision cell in join_op_impl ) ; latent ( no sweep path feeds a
  singleton {CPY} ; the criterion + the counts held over ~12k draws ) , the
  repro pinned + the fact landed in fireflyglade . + the round 's best
  re-derivation : the agent re-derived the join semantics ( the depth band
  above the target 's floor , the unreducibles cut the band ) as the eager
  brute the oracle agrees with on ten thousand draws .
- **THE DIVERSITY CITATION -- w8_b ( THE ABSURD ARITHMETIC BAZAAR )** : the
  170b12c ask 's own alley taken the furthest -- " telling them to make an
  intractive fun UI with absurd math compiler stuff brought the most
  original stuff " : the fraction flea-market 's Egyptian splits AS LATTICE
  WORDS ( the second-hand reseller alias skips the middleman ) , the
  continued-fraction funicular whose every station is a LINEAR word ( the
  VALUE-BLINDNESS of the q-cable hanging from nothing ) , the modulo
  carousel whose closed loop TERMINATES in the lattice as a queue of added
  words while SCC still counts its rings , + primery 's LEDGER : the word
  { mult , t = n/spf } IS the smallest-prime factorization , the Goldbach
  twin stalls as THE DUALITY of 10 -- the round 's most original mechanics .

## the special awards

- best self-fuzz : w8_d 's atollglass + ridgewatch ( 16,928 + 16,560
  single-project checks , removal-dominance idoms + raw-reach closure +
  bitset frontiers + reverse-reachability loops brutes ) .
- best single mechanic : w8_b 's primery -- the lattice word AS the
  smallest-prime factorization ( the mult class + the target quotient ) ,
  the Goldbach duality + the BFS echo waves counting Omega ( n ) exactly .
- best drama : w8_d 's typhoon + avalanche ( the charts re-drawing LIVE as
  the graph mutates ) ; w8_a 's escapewheel d8 -- the stamped CONST cannot
  ride the train , the barrel dominates it into the uninitialized .
- best wonder line : w8_c -- " the eager 's initial args never need the
  depth floor because every arg of a visited def is provably deeper than
  its idom : the dominance guard is the whole reason one sweep closes a
  cycle " . ( w8_h 's full derivation -- the idom semantics read BACKWARDS
  from a brute until the count criterion closed -- stands beside it . )
- best engineering honesty : w8_d -- the three own-facts corrected by the
  criterion ; w8_h -- the two no-idom encodings brute-proved deliberate
  before pinning .
- the recovery award : w8_h -- the context deadline mid-flight , the
  context.md carried the whole derivation , the re-summon landed the
  museum ( 60 facts / 4,860 checks ) .

## the finds ledger ( the bug-hunt bonus -- " not as the goal tho , just
bonous " )

1. **THE ROUND-TRIP BREAK ( w8_g , PINNED )** :
   `join_lattice(make_lattice(value_alias_op)) == impure_or_constlike_op` ,
   not `value_alias_op` -- the singleton {CPY} mask breaks the
   make_lattice/join_lattice round-trip at the ASH x CPY collision cell .
   LATENT ( the sweep never folds a singleton {CPY} ) . The same cell
   independently pinned by w8_c + w8_e ( the fold-seed semantics -- the
   accumulator starts at impure , so the lone CPY presence folds back to
   impure ) -- three fleets , one find .
2. the const-VOID flip ( w8_a + w8_f ) : a constlike seed reachable from an
   impure entry turns UNINITIALIZED through the copy-target phase ( the
   b3d4068 ruling re-derived independently twice ) .
3. the idom floor gate ( w8_f ) : a def whose only arg IS its own idom never
   folds it ( pinned as cruciblefire 's c07 ) .
4. the two no-idom encodings ( w8_h ) : -1 unreachable vs SELF join-of-roots
   -- looked like a bug , brute-proved deliberate .
5. NO wrong-answer repros : every kernel face agreed with every brute on
   every draw -- the criterion ( make ( ) == make_oracle ( ) ) held across
   the whole round 's ~120k checks .

## the standing invariants ( every game rides them )

1. THE CRITERION : make ( ) == make_oracle ( ) on every draw .
2. THE COUNT : the sweep 's return == the oracle 's return == the
   changed-words diff , where the game reads it .
3. THE VALVES : the second pass prices zero over the fixpoint .
4. THE FRAMES : every TUI frame 24 lines x 80 columns ( the judge 's own
   audit , 384 frames ) .
