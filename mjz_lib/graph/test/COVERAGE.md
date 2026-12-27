# the line/code coverage analysis ( the 7cfc78b ask , the increase round )

## THE 40TH RE-CUT ( 2026-12-27 -- the f0e7958 ask 's PATTERN ROUND , the 5ebe903 ask " making more pattern fuzzes " )

the corpus : the fuzz TU ( g++ -O0 --coverage ) , TWO 200-iteration runs ,
seeds 424242 + 31337 ( 1,805,609 + 1,786,905 checks , **0 fails** -- the
agent_b pinned-ledger flake cured this round , the order-invariant pin ) .
the numbers : **89 lib files carry counters , 27,533 line-instances ,
95.58 % ran** ( the 39th : 95.46 % / 27,203 -- the pattern seat 's six
families added ~330 instances AND lit their arms : **32 files at 100 %**
( was 30 -- divcert.hpp + alias.hpp joined the club ) , edge 82.61 -> **
91.84 %** ( the aliased face + the short rows ) , ai 82.83 -> **92.25 %**
( THE WIDENING STAIRCASE -- the grow-side arms + the give-up + the empty
board + the junk preds ) , divcert 83.33 -> **100 %** ( the reject arms )
, alias 87.50 -> **100 %** ( the phi-agree arms ) , toposort_scc 86.32
-> **88.28 %** ( the early-exit event arms -- the k-th event sweep over
all 16 callbacks , ONE shared closure ) , deps_query 86.31 -> **87.13 %
** ( the never-called faces now called ) .

THE LESSON THE ROUND PAID ( the instantiation-counting trap ) : the
line-instance metric bills EVERY new callback shape its own counter set
-- the first pattern seat ( three ai cb_t 's + three toposort lambdas )
DILUTED the percentage ( 95.05 % , ai.hpp 61 % under 4 partial closures )
; the restructure -- ONE closure type per family , the shapes through
the mode member -- collects the whole union of the arms under ONE
instantiation ( the number above ) . the rule for every successor seat .

the standing dark map ( the lib proper , the deepest 10 ) : ssa_rename
83.95 % ( the empty-dead instantiation class -- the 56-line walk block
dark under one closure the corpus feeds degenerate draws ) , constraints
86.53 % ( the self-loop witness arm + the drain arms ) , deps_query
87.13 % , toposort_scc 88.28 % ( the arms under the remaining closures )
, matching 88.54 % , ssa_opt 89.05 % , lcm 89.77 % , bits 89.83 % (
the seed-pass loop under an empty-board closure ) , dijkstra_A_start
90.82 % , edge 91.84 % ( the paranoia guard , the defensive class ) .
THE NEXT SEATS : the empty-dead instantiation class ( ssa_rename 's
block , bits ' seed pass -- feed the degenerate-riding closures live
shapes through the SAME type ) + one seat per remaining family , the
same discipline ( ONE closure , the union of the arms ) .

## THE 39TH REFRESH ( 2026-12-27 -- the f0e7958 ask 's first installment )

the corpus : the fuzz TU ( g++ -O0 --coverage ) , TWO 200-iteration runs ,
seeds 424242 + 31337 ( 1,788,609 + 1,770,105 checks , **0 fails** -- the
s103 motivating pin 's stale-contract catch healed this round , lessons '
third entry ) . the numbers : **89 lib files carry counters , 27,203
line-instances , 95.46 % ran** ( the 04f91f0 refresh was 95.34 % / 26,205
instances -- the corpus grew ~1k instances with the seats since ; missed
1,234 ; 30 files at 100 % ) .

the standing dark map ( the lib proper , the deepest 12 ) : edge 82.61 % (
the refine-callback exit arms ) , ai 82.83 % ( the widen grow-sides arms )
, divcert 83.33 % ( the overflow-shift rejects ) , ssa_rename 83.95 % ,
deps_query 86.31 % , toposort_scc 86.32 % , constraints 86.53 % ( the
self-loop witness arm ) , alias 87.50 % , matching 88.54 % , ssa_opt
89.05 % , lcm 89.77 % , bits 89.83 % -- the same classes the 04f91f0 round
named ( the callback arms , the error paths , the extreme-value
saturations ) . THE NEXT SEATS ( the successor 's f0e7958 work , TODO 's
head item ) : one fuzz seat per worst family , each with its own
differential , the two-window aggregate as the regression net , this file
re-cut after each seat .

## THE REFRESH ( this round , 2026-12-19 -- the author 's 04f91f0 " improving fuzz test covrage " )

the corpus : the fuzz TU at -O0 --coverage , TWO 200-iteration runs ,
seeds 424242 + 31337 ( 1,201,874 + 1,187,068 checks , 0 fails ) .
the numbers : **74 graph-lib files carry counters , 26,205
line-instances , 95.34 % ran** ( was 95.21 % / 21,928 instances --
the corpus grew ~4k instances with the new fuzz rounds since ; missed
1,220 ; 22 files at 100 % ) .

the two coverage fixes this round ( both the empty-dead class ) :

- **alias.hpp 63.64 % -> 87.50 %** : the s79g fuzz called
  resolve_single_ids with an ALL-NONE single table -- nothing can
  ever BECOME single , so the phi arm 's whole body sat dark . the
  fix : the caller-seeded table ( some vars carry their own id
  before the fixpoint -- the face 's real contract ) + the junk-def
  draw + the strictly-lower reference draw ( THE LESSON : a per-def
  fixpoint verification is only an oracle when the def graph HAS a
  fixpoint -- random cyclic defs oscillate and the guard exits
  mid-state ; the topological draw restores the oracle ) .
- **sccp.hpp 82.35 % -> 100 %** : the s79c meet table drew the two
  value pools DISJOINT ( va in {-3,4} , vb in {-2,3} -- no shared
  value , so the av == bv arm never fired ) . the fix : the pools
  share a value .

the standing dark map ( the deepest 10 ) : edge 82.61 % ( the
refine-callback exit arms ) , ai 82.83 % ( the widen grow-sides arms
) , divcert 83.33 % ( the overflow-shift rejects ) , deps_query
86.31 % , constraints 86.53 % ( the self-loop witness arm ) , opt
base 86.56 % , toposort 87.80 % , matching 88.54 % , ssa_opt
89.05 % , lcm 89.77 % . the missed lines are the same classes the
7cfc78b round named -- callback arms , error paths , extreme-value
saturations the corpus never reaches .

the ask : " give the line/code coverage analysis in the download ,
every non-consteval line should run prefarably " -- then : " try to
increse ur coverage " . this report is the fuzz corpus ' line
coverage of the graph lib ( gcov counters , ` --coverage ` at -O0 ,
the instrumented fuzz TU , TWO 200-iteration runs , seeds 424242 +
31337 -- 1,155,094 + 1,142,496 checks , 0 fails ) .

## the headline

- 73 graph-lib files carry gcov counters , **21,928 line-instances**
  ( a line-instance is one ( function-instantiation , source line )
  pair -- every closure shape counts separately , the gcov -f -b
  text form ) .
- **95.21 % ran under the fuzz corpus** ( was 92.77 % / 1,571 missed
  at the 7cfc78b baseline ) : -520 dark lines , +2.44 points ; 23
  files at 100 % ( was 16 ) .
- 0 never-invoked FUNCTIONS in the catalogued lib ( the 7cfc78b
  finding stands ) . the missed lines are ARMS inside invoked
  functions -- error paths , early-exit callback arms , defensive
  fallbacks , and the structural residue ( the dummy-callback
  wrappers whose break arms are unraisable by design ) .
- the battery TU ( all 12 test suites ) still cannot be
  instrumented on this box ( cc1plus OOMs past 3.6 GB at -O0
  --coverage ) : the numbers are the fuzz corpus ALONE , the floor .

## what the increase round did ( the seven edits )

the discovered disease : **the empty-dead instantiation** -- a fuzz
round 's degenerate face ( empty graph , zero ranges , empty board )
rides its own inline lambdas ; that closure set 's kernel
instantiation only ever sees the early return and its whole body
sits dark . the fix : hoist the closures , feed the SAME
instantiation a live shape .

- schedule 253 -> 28 ( s18 's zero-node faces now also walk a live
  chain + a live self loop ) ; euler 95 -> 12 ( s63 's two walk
  closures merged to one + the balanced triangle rides the circuit
  fallback + the two-starts bail ) ; constraints 82 -> 45 ( s19 's
  empty-face closure walks a live system ) ; matching 113 -> 75 (
  s59 's empty boards walk a live 2x2 board ) ; dijkstra 92 -> 57 (
  s26 's always-true entry closure reads a live flag , the full pass
  runs on the same instantiation ) ; lcm 71 -> 58 ( s36a 's dataflow
  closure walks the empty system AND a live chain ) ;
  regalloc+color+optimize+distances 113 -> 24 combined ( s36a 's /
  s59 's zero-range closure sets walk live inputs ) .

the per-file table and the full missed-line texts :
graph_lib_coverage_analysis.md + graph_lib_missed_lines_detail.txt
in the download .

## the ranked next-step list

1. sequence 's s61 armed family : five s34-style k-sweep conversions
   ( ~80 , the cheapest big chunk ) .
2. deps ' failure schedules : s27 round 2 with deliberate failures
   ( ~90 ) .
3. ssa_opt + ssa : the force-keep / recovery arms ( ~145 ) .
4. rmas ' reducible degenerate arms ( ~80 ) .
5. matching 's blossom-contraction shapes ( ~75 ) .
6. lcm 's occurrence-less hoist arms ( ~58 ) .

## the semicolor addition ( this round )

- opt/semicolor.hpp joins the campaign : 96.53 % lines / 99.19 %
  branches executed / 86.97 % branches taken in the s84 fuzz TU ALONE
  ( the same --coverage at -O0 discipline , two 60-iteration runs ,
  seeds 424242 + 31337 -- 345218 + 337816 checks , 0 fails ) . the
  battery TU covers on top : the exponential convergence path ( the
  single-edge 505-round quiet round ) , the empty-graph events
  reports , the singleton fallback -- the combined campaign holds the
  file at the corpus bar .
- THE REPAIR HOIST RE-CHECK : repair_monochromatic_edges 's
  epoch-stamped used row ( ONE allocation per call , the per-vertex
  bitmap retired ) re-run on the focused s84 TU ( 3 seeds x 40 iters )
  holds the bar : 96.43 % of 1711 line-instances / 99.20 % of 994
  branches executed / 87.02 % taken -- the same residual class , no
  darkening ( the resize-growth arm rides every fresh-color pick the
  fuzz's bad-edge shapes make ) .
- THE SEEDED-RAMP EXTENSION ( the low_to_high ask ) : the new code
  ( the DSATUR seed kernel + the one-hot / schedule / noise blocks )
  runs at 100 % line coverage in the fuzz TU -- zero dark lines . the
  round re-learned the EMPTY-DEAD INSTANTIATION one more way : the
  on_progress closure 's instantiation of the descent kernel never saw
  a greedy-seeded call ( all the sweep faces rode the dummy ) , so
  the whole one-hot block sat dark under it -- the noise face now
  rides the NAMED closure ( the sweep's dummy calls light the other
  instantiation ) and the determinism pair carries the noise knob so
  BOTH closures light the draw loop .
- the residual dark lines ( 59 instances , 35 distinct ) are the
  same catalogued defensive guards ( the nan / inf / denormal /
  overflow arms of the self-computed math , the paranoia eigen-slot ,
  the empty-graph arm under instantiations the fuzz feeds live shapes
  ) plus ONE probabilistic tail -- the unaccepted-capture singleton
  base ( the paper 's safety net : the t_cap ramp separates every
  reachable set , no deterministic feed lands there ) . classified ,
  not chased .

## the scc analysis addition ( this round )

- scc.hpp stays in the 100 % club after the canonicalize() reface :
  the whole file ( kernel + the with_index / analysis / canon family +
  the struct 's own canonicalize member ) runs at **100.00 % of 516
  line-instances , 100 % of 120 branches executed** in the fuzz TU (
  the same --coverage at -O0 discipline , one 60-iteration seed-1 run ,
  345,459 checks , 0 fails ) -- the s85 round 's degenerate rides ( the
  empty graph , the lone node through the SAME lambdas as the live draw
  ) are what light the analysis family 's empty arms , and the
  canonicalize member rides every canon call the round makes .
- the s85 round 's own components all sit at 100 % : the with_index map
  fill , the mechanical count / prefix / fill ( now over the
  crossing-only view -- every arm fed : the self-loop filter fires on
  the random named pairs ' intra arcs , the duplicates live in the
  parallel arcs ) , the canon sort / compaction , the
  joined_edge_range flat walk , the named-edge dedup knob ( BOTH arms :
  the plain face and the dedup face ride one section ) .
- the residual branch-taken misses ( 6.6 % of the scc.hpp branches )
  are the sortedness / early-exit arms the random shapes rarely flip --
  classified , not chased .

## the idfex round + the s87 caller completion round ( the collect 's faces now live in idf.hpp + ssa.hpp under the _scc_condensed names -- the measurements below were taken at the file 's own home )

- idfscc.hpp ( the author 's collect of the idf experiment : the
  condensed iterated-df kernel + the two caller faces ) lands at
  **100.00 % of 119 line-instances , 100 % of 64 branches** in the fuzz
  TU ( the same --coverage at -O0 discipline , two 40-iteration runs ,
  seeds 7 and 8 , 0 fails ) -- the number moved up from 35 : the s86
  round rode the kernel alone ( the caller faces lived only in the
  battery 's one pinned shape ) , the s87 round now rides them against
  the PLAIN family on the live cfg-derived dfs + the random forests
  with random write rows , so the whole file 's 119 line-instances
  count and cover . the faces feed every arm : the live cfg-derived
  rows ( the random forests with the richer scc structure ) , the
  junk-def guard ( -1 / past-the-end ) , the degenerate shapes ( the
  empty forest with junk defs , the lone node , the self loop , the
  2-cycle -- the seed emission 's cycle bit and the acyclic quiet arm
  both lit ) , and the kernel 's returned emission-count oracle ( the
  count = the callback rides ) .
- scc.hpp re-checked with the has_cycle build on the tree : **100.00 %
  of 518 line-instances , 100 % of 124 branches** -- the from == to
  branch pair ( the crossing count / fill vs the has_cycle bit ) rides
  every analysis call the s86 round makes ( the canon prepass per df
  forest ) , and the s85 round 's own degenerate rides still light the
  empty arms .
- the s86 fuzz section itself runs 94.81 % of 77 and the s87 section
  runs 92.59 % of 81 ( the uncovered lines are the fail-path arms the
  oracles never trip -- the battery 's KAT covers the same contracts
  statically ) . the s87 's ASAN+UBSAN gate : the focused TU , 3 seeds
  x 40 iterations , clean .

## the analysis pipeline round ( this round , the author 's pipeline ask )

- analysis_pipeline.hpp ( THE SIMPLE ANALYSIS PIPELINE , the test-tree
  exception the consumer tree imports ) lands at **100.00 % of 42
  line-instances / 100 % of 44 calls** in the fuzz TU alone ( the same
  --coverage at -O0 discipline , one 30-iteration seed-90210 run ,
  174,527 checks , 0 fails ) -- the s88 round rides BOTH entry faces on
  the live random graphs ( the delegation identity compares every
  member against its own direct kernel call , so every stage 's every
  arm fires ) , the entries twin , and the degenerate shapes through
  the SAME faces ( the empty graph , the single node , the self-loop ,
  the edgeless triple ) .
- the s88 fuzz section itself runs 89.91 % of 109 ( the uncovered
  lines are the fail-path arms the oracles never trip -- the battery
  's block covers the same contracts statically ) . the round 's
  ASAN+UBSAN gate : the focused TU , 2 seeds x 400 iterations , clean .
- THE ROUND 'S CATCHES ( the oracle bug class , both real finds , both
  in the ORACLE not the lib ) : the textbook loop flood mis-seeded the
  self-loop ( re-seeding u == h floods the header 's OUTSIDE preds into
  the loop -- the kernel 's own `work_stack[u] & 1` skip is the
  discipline ) , and the pure-textbook flood admits an UNREACHABLE
  outside pred hanging into the loop region ( the kernel 's interval
  filter -- the flood walks only preds the header dominates -- IS the
  contract ; the s12b round 's weaker oracle already knew to stay
  weak ) . both fixed in the round 's own oracle + the battery 's
  oracle , the contract-faithful spelling now commented in place .

## the consteval ruling ( unchanged )

- the CONSTEVAL face ( MJZ_CX_AL_FN consteval , the compile-time
  probes ) leaves NO runtime counters -- gcov already excludes it .
  no consteval line is counted as missed .
- the -O0 counters attribute INLINED header code to its true file ;
  the numbers are per-source-line as written .
- the debug printers and the deprecated dom face are counted in the
  missed lines -- the coverage RULING ( algo.json 's files map )
  excludes them from the fuzz bar by design .
