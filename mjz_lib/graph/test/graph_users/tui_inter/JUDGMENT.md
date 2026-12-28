# THE INTERACTIVE TUI COMPETITION, ROUND 2 -- the judgment

eight agents , 32 projects ( the author 's 2d11cb4 ask : " re run the
competin , this time , however , intractivity would be another bonous
, also copiling warning-clean is also a bonous " , on the a80cb75
interactive substrate -- the io string carries the input in +
the frame out , the internal state rides the std :: function
captures , the stdin pump thread -> the 16k spsc ring , the out ring
-> the stdout sink thread ; the 8fe26a7 ruling : warning-clean = the
AGENT code , lib warnings recorded for the fix-later list ) . the
themes : live arcade / compiler repl / turn-based games / systems
consoles / puzzle desks / text benches / debugger theaters /
operations decks .

## the verified scoreboard ( the judge 's own runs , not the agents ' )

- the judge TU ( all 32 usage headers + the host in ONE translation
  unit , the guard-collision + self-containment proof ) : every
  project 's facts re-run 0 failures , every self-fuzz re-run at 300
  iters with judge seeds 0 fails , **576 frames driven** , every one
  24 lines x 80 visible columns CSI-clean ( the frame audit split on
  the clear-screen prefix , every escape CSI-complete ) .
- the interactivity differential : **31/32 answer the generic-key
  trio ( hjkl / wasd / 1234 ) with distinct frame bytes** ;
  wordloom answers its own alphabet ( ,.[]ix/0az -- three distinct
  streams verified by the judge ) but is blind to the generic trio --
  the round 's one discoverability miss .
- the two-queue face : **32/32 piped rides green** ( the script bytes
  through the real stdin pipe -> the pump thread -> the 16k ring ->
  the app -> the out ring -> the sink thread -> the capture pipe ,
  every capture ending in a whole frame ) .
- the strict verdict : the suite TU ( the eight aggregates + the
  gallery , all 32 in one TU ) compiles under clang-19 's full flag
  set + -fexperimental-library with exactly ONE warning pre-cleanup --
  tollroad 's unused `tax` ( agent C 's , scored against C below ,
  then cleaned in place the round-1 way ) ; g++ strict shows the same
  + the one lib seat ( below ) . clang emits NO lib warning at all .
- the numbers , per agent ( the judge re-ran facts + fuzz ; the fuzz
  column cites the heaviest verified window ) :

| agent | projects | facts | fuzz | warn-clean | interactive |
|---|---|---|---|---|---|
| A | lavachase / gravmire / wyrmrace / tidelink | 173/0 | 202,618/0 | yes / yes | 4/4 |
| B | phiq / pipeloom / spillstage / rulefire | 149/0 | 24,835/0 | yes / yes | 4/4 |
| C | ringwar / bridgesiege / tollroad / matchlock | 135/0 | 100,080/0 | TOLLROAD MISSED | 4/4 |
| D | linkops / gridflow / depdoc / busbank | 137/0 | 6,117/0 | yes / yes | 4/4 |
| E | mazerun / dialock / tilewall / inkstroke | 135/0 | 23,580/0 | yes / yes | 4/4 |
| F | keylattice / gramfold / wordloom / cipherloom | 140/0 | 350,000/0 | yes / yes | 3/4 + own-alphabet |
| G | liverange / calldom / phiwalk / loopnest | 134/0 | 15,678/0 | yes / yes | 4/4 |
| H | crewboard / ferrydeck / slotbin / pairbay | 134/0 | 8,100/0 | yes / yes | 4/4 |

- total : **1,137 facts / 0 failures , ~771k self-fuzz checks verified
  across the agents ' own + the judge 's windows / 0 fails** .

## the podium

- GOLD -- AGENT A ( the live-arcade fleet ) : the fun axis IS the
  engineering axis here -- lavachase 's hound re-routes through a
  fresh BFS EVERY keypress and the mole digs new tunnels into the
  CSR mid-chase ( the dig adds mirrored arcs , pinned ) , wyrmrace 's
  goal MOVES ( the A* hunt against a walking exit ) , tidelink 's
  tide-clock floods the DSU live , gravmire prices every step
  through dijkstra . the biggest fact count ( 173 ) , 4 distinct
  families , both-compilers clean , and the fleet-survival story :
  three deadline kills , three resumes , every disk carried forward
  ( the dead agents ' files were correct -- the lesson the third
  time over ) .
- SILVER -- AGENT D ( the systems consoles ) : the deepest interactive
  command sets of the fleet ( 13-16 keys per console : trip
  generators , cycle demand plans , up/down-rate lines , toggle 12
  trunks + watch the global cut re-answer , boot-order waves with the
  blocked set live , hjkl the memory banks ) , four ops disciplines
  ( cut / flow / toposort / distances ) , both-compilers clean , and
  the only agent that finished the WHOLE contract in ONE launch .
  the fuzz window is the fleet 's lightest ( 6,117 ) -- the cost of
  the breadth .
- BRONZE -- AGENT B ( the compiler repl ) : the most coherent theme --
  every project is a live compiler seat ( the phi queue console , the
  pass-toggle loom , the spill-cost coloring stage , the rule-typing
  automaton ) , 149 facts , both-compilers clean , and the honest
  finish-verify pass that caught its own shadow + lambda-capture
  warnings and fixed them in place -- the round 's cleanest
  self-report .

- SPECIAL : matchlock ( C ) -- the best single GAME MECHANIC of the
  round ( the 6x7 bipartite dancefloor : every staple re-runs the lib
  kuhn , the cover overlay draws the konig duality live , the
  alternate turns make the matching a duel ) . agent C loses the
  warning-clean bonus to tollroad 's unused `tax` -- the only
  agent-code warning in the whole 32-project fleet .
- SPECIAL : agent F -- the engineering award : the heaviest verified
  fuzz of the round ( 350,000 checks , gramfold alone 80,000 ) , the
  resume pass that found + fixed THREE real defects in its own
  predecessor 's draft ( a strong_ordering operator< that broke the
  render sort , the pattern-row assumption the fold 's ascending
  members violated , and ten fact values the predecessor never
  actually ran ) . wordloom carries the round 's discoverability
  lesson : the only app the generic keys cannot wake ( its alphabet
  is ,.[]ix/0az -- the judge verified it interactive on its own
  keys ) .
- SPECIAL : lavachase ( A ) -- the pursuit award ; loopnest ( G ) --
  the lib-native award ( the deepest SSA seat : ssa_live ,
  dom_dominators , idf , the dominance intervals , every key re-runs
  the lib kernel ) ; crewboard ( H ) -- the cleanest HUD .

## the fix-later ledger ( the 8fe26a7 ruling : lib warnings are OK ,
noted -- and EIGHT of the eight agents independently hit the same
seat )

- `mjz_lib/memories.hpp:339:49` -- g++ : ` 'void* memcpy(void*, const
  void*, size_t)' forming offset 16 is out of the bounds [0, 16] of
  object 'buf' with type 'std::array<char, 16>' ` ( -Warray-bounds ;
  the same seat dresses as -Wstringop-overread " reading 17 bytes
  from a region of size 16 " on plain -O3 builds ) . the byte_traits
  hex/from_integral fill path -- the ONE g++-visible lib seat of the
  round , hit by every agent 's strict build , silent under
  clang-19 . THE fix-later item .
- `mjz_lib/byte_str/formatting/opt_formatters.hpp:101` -- the g++
  column-tracking notes ( -Wmisleading-indentation disabled from this
  point , " add -flarge-source-files " ) -- cosmetic machinery , no
  behavior .
- the round 's agent-side cleanup ( done by the judge the round-1
  way , AFTER scoring ) : tollroad 's unused `tax` ( agent C 's
  warning-clean miss , now MJZ_MAYBE_UNUSED  ) ; phiq 's shadowed
  `defs` -> `def_seeds` + pipeloom 's unused `&st` capture + tilewall
  's sign-conversion + keylattice 's unused `&rows` capture +
  crewboard 's unused `&v` + ferrydeck 's shadowed `e` ( each caught
  + fixed by the agents ' own finish passes ) .
