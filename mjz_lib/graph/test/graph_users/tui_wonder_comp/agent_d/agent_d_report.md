# agent_d -- THE CARTOGRAPHER'S GARRET -- the wonder fleet delivery

four original interactive TUI projects under `tui_wonder_comp/agent_d/` , every one
built on the repo 's own graph kernels , every one gated through the strict compiler
line ( clang19 , -std=c++2a -O3 -Wall -Wextra -Wshadow -Wsign-conversion -Wformat=2
... ) and run under `MALLOC_CHECK_=3` . the whole agent was also compiled as ONE
translation unit ( the judge-style TU that globs every header ) and runs green :
**117 pinned facts / 0 failed , 47,672 self-fuzz checks / 0 fails , 48 frames
( 4 renderers x 12 indices , each exactly 24 lines x 80 columns , all distinct )** .

## the four maps

### 1. `usage_contourloom.hpp` -- THE CONTOUR LOOM ( the star )
the weaver 's relief map of the def-use province : 12 survey points wired by 15 arg
threads over `ssa_linear_analysis.hpp` ( THE STAR -- `def_linear_analysis_result_t` ) .
every def is a survey point whose lattice word is its contour -- the **target** the
reading-chain dominator ( the contour the point hangs from ) , the **op** the
elevation band ( the CONLIKE sea floor up to the SAGE summit ) . the loom weaves :
the fold gives every point its contour , the sweep re-bands the north massif from
POLY into SAGE ( the observatory 's glow , `update_opeartions` re-bands exactly ONE
point ) , the channel aliases the sea ( the one-arg copy contract ) , the wellspring
drowns ( a const reading the impure goes uninit ) , and the harbor master 's contour
rides the channel chain all the way back to the sea ( the copy-collapse ) .
**THE CRITERION rides twice** : `make() == make_oracle()` word-for-word , and both
`update_opeartions()/update_opeartion_oracle()` valves price the same count and then
zero ( the settled cloth ) . the fuzz carries a genuinely independent brute : the
**removal-dominance idoms** ( x dominates v iff deleting x strands v off the impure
coast ) + the definition sweep ( fold + the depth-floored subgraph join ) , over
cyclic / acyclic / tideless LCG provinces ( the tideless draws -- zero impures --
fold the whole cloth into dependent-consts and price zero at the valve ) .
**36 facts / 5,122 fuzz checks / 0 fails** ; 12 frames : the blank cloth , the fold
walking the pins , the glow lifting the massif , the criterion , the finished relief
with its legend .

### 2. `usage_atollglass.hpp` -- THE ATOLL GLASS
the surveyor 's lens over the archipelago : 10 stations , 14 lanes over
`scc_analysis.hpp` ( `calculate_strongly_connected_components_canon_analysis` ) .
the strongly-tied atoll ring 2-3-5 is one island , the lagoon eye a self-looping
cyclic singleton , the islets 7-8 twin ; the condensation chart prices SEVEN
distinct ferries ( the twin lanes 7->9 / 8->9 fold to ONE charted ferry -- the
canonicalize dedup , pinned ) , every lane runs island-down ( the reverse
topological tide law , pinned over all 14 lanes ) , the harbor sails first and the
open sea last ( the `partial_node_order` face ) . a TYPHOON breaks the back lane
5->2 and the chart re-draws live ( SEVEN islands become NINE , the ring shatters
into three still islets ) ; the eye swallows its own loop and goes still . the fuzz
brute is the raw-reachability closure : u ~ v iff u reaches v AND v reaches u .
**28 facts / 16,928 fuzz checks / 0 fails** ; 12 frames : the survey , the banks of
islands , the tide order ledger , the typhoon chart , the atlas restated .

### 3. `usage_fenlamp.hpp` -- THE FEN LAMP
the lamplighter 's round over the fenlands : 9 blocks , 11 lanes over
`dom_dominators.hpp` + `idf_frontiers.hpp` + `idf_iterated.hpp` . the fens are the
dominance frontiers : the dikes both spill into the confluence , the inner fen pours
over the outer weir AND the open lock , and the weir 's frontier feeds the weir
itself -- **THE ETERNAL FEN** ( DF(5) = {5} , the frontier that lights its own
header ) . the lamps are the iterated frontiers ( the light 's reach : IDF ) , the
ferry 's control chart is the post-dominance twin ( the dikes answer the fork ) .
the brute is the naive bitset oracle ( dom sets by dataflow , the frontiers by the
definition , the spill by a plain worklist ) and it re-derives every table .
**24 facts / 9,062 fuzz checks / 0 fails** ; 12 frames : the dusk round , the
ladder , the spills per block , the eternal fen , the round 's reach , the oracle .

### 4. `usage_ridgewatch.hpp` -- THE RIDGE WATCH
the watchman 's profile of the loop mountains : 9 stations , 11 lanes over
`dom_dominators.hpp` + `dom_forest.hpp` + `search_dominance_intervals.hpp` +
`loop.hpp` . the natural loops are the massifs : the great ridge nests the middle
col , the middle col nests the cirque bowl ( 7/5/3 member seats , the nesting count
the climber 's GEAR : 2/1/0 ) , each latch hangs from its own header ( the lap law ,
verified through the dominance-interval face ) . an AVALANCHE shears the middle lap
5->2 and the whole profile re-draws live : the col is no header any more , the ridge
sheds the shoulder ( 6 stations ) , the gear drops , the cirque survives untouched .
the brute re-climbs every massif from raw scratch ( bitset dominators + the
back-edge definition + reverse-reachability membership ) , including the degenerate
one-station massif of a self-loop .
**29 facts / 16,560 fuzz checks / 0 fails** ; 12 frames : the dawn watch , the three
nested ranges , the hut table , the climber 's card , the avalanche , the sleep .

## the surfaces used
`ssa_linear_analysis.hpp` ( the star : make / make_copy_targets / make_oracle /
update_opeartions / update_opeartion_oracle / the def_t vocabulary / join_lattice ) ,
`scc_analysis.hpp` , `scc_components.hpp` ( the plain with_index twin ) ,
`dom_dominators.hpp` , `dom_forest.hpp` , `search_dominance_intervals.hpp` ,
`idf_frontiers.hpp` , `idf_iterated.hpp` , `loop.hpp` , `csr.hpp` (
make_basic_forest / make_inv / traversal_result_t ) , and `uintN.hpp` ( the 128-bit
LCG state in the shared harness ) .

## the bug finds
**none** -- 47,672 differential checks against independent brutes ( removal-dominance
idoms , raw-closure SCC , bitset frontiers , reverse-reachability loops ) found zero
library failures . three library behaviors got pinned as facts instead of bug
reports : the copy-target collapse redirects ANY def whose contour-target is an
alias ( the harbor master 's fact ) , the condensation `canonicalize()` sorts AND
dedupes the ferry rows ( the twin-ferry fact ) , and `scc_has_cycle` names both the
multi-member islands and the self-looped singletons . the one find that cost the
most thinking : the eager sweep chases copy chains through the LIVE words , so my
brute had to fold the chain targets before reading them -- without that fold the
cyclic draws transiently poison copies into uninit and land a different fixpoint .

## what i wondered about most
whether the linear-analysis criterion ( sweep == eager , one cloth , every draw )
could survive a fully independent brute -- it did , on all 300 LCG provinces , and
the moment it did i stopped trusting my own hand-derivations more than the kernel :
three of my "obviously right" pinned facts were wrong ( the harbor master 's
contour , the condensation ferry count , the twin dedup ) and the cloth was right
every time .
