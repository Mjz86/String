# the 32-project TUI competition -- the judgment

eight agents , 33 projects delivered ( agent C over-delivered with a
fifth ) , the author 's a2b2af5 ask : " a competition over who
creates the most fun to use TUI idea with the graph lib , 8 agents x
4 , have u as the judge , projects from compiler to game like ,
bonus for other parts of the lib " + the 342f4d1 rider ( every file
in test subfolders , relative includes , bonus for self-fuzz ) .

## the verified scoreboard ( the judge 's own run , not the agents ' )

- 33 projects , every one gate-verified by an independent judge TU :
  **1,089 pinned facts / 0 failed** , **93,002 self-fuzz checks /
  0 fails** ( every agent carried a deterministic LCG differential
  vs its own brute oracle ) .
- **462 frames audited** ( 33 renderers x 14 indices ) : every frame
  exactly 24 lines x 80 visible columns , every escape sequence
  CSI-complete -- 33/33 renderers pass .
- the whole judge TU ( all eight aggregates in one translation unit )
  compiles 0-warning under -Wall -Wextra -Wshadow and runs green --
  the guard-collision + self-containment proof for the whole folder .

| agent | projects | facts | fuzz | the theme |
|---|---|---|---|---|
| A | rumormill / bridgekeepers / wayshrines / nightrun | 142 | 2,463 | arcade on the graph classics |
| B | bfdom / phiforge / vncost / livepulse | 125 | 21,982 | compilers |
| C | magmagopher / dominoforge / bastionbridge / wolfpine / millrace | 156 | 22,250 | games ( 5 projects ) |
| D | stormgrid / waferline / aqueduct / panicfall | 161 | 3,143 | systems + networks |
| E | bridgenight / dancecard / nightbus / gridfeed | 118 | 2,881 | algorithm puzzles |
| F | wordladder / editdag / cipherrings / ripplesheet | 118 | 4,210 | strings + text as graphs |
| G | domcrypt / loopgp / ringfeud / stonegaze | 139 | 41,679 | compiler-arcade hybrids |
| H | skyvalet / openoutcry / mazerush / ferryloop | 130 | 634 | operations made fun |

## the podium

- GOLD -- AGENT C : the only fleet that over-delivered ( five
  projects ) and the only one whose every game mechanic IS the
  kernel contract : the lava and the bat both read off ONE honest
  BFS call ( magmagopher ) , the stall / blocked-set / -1-tail are
  the game rules ( dominoforge ) , gomory-hu prices the realm while
  biconnectivity names the spared bridges ( bastionbridge ) , the
  three-valued may_bool IS the fog ( wolfpine ) , and " the back
  edge is the lap " ( millrace ) is the best single mechanic of the
  competition . 22,250 fuzz checks , the prettiest boards , the
  deepest coverage-per-project .
- SILVER -- AGENT H : the best frame DESIGN of the competition --
  ferryloop 's dual-pane harbor ( the map , the degree-parity
  scoreboard , the hierholzer stack explained while it walks ) is
  the frame a product would ship ; openoutcry makes konig duality
  the day 's drama ; mazerush makes the N+E distance layout a racing
  incident . the lowest fuzz count of the fleet , but the highest
  usability per pixel .
- BRONZE -- AGENT B : the deepest engineering -- phiforge 's 13,685-
  check IDF differential ( and the honest story of fixing its own
  oracle , the incl=false seed subtlety the predecessor died on ) ,
  vncost 's 50 -> 28 -> 16 cost story , livepulse 's five policies
  flipping liveness on unchanged tables . the compiler theme the
  author asked for , done at production depth .

## the special awards

- best self-fuzz : AGENT G 's stonegaze -- 32,182 interpreter-vs-
  lattice differential checks on the const-prop siege , the largest
  single-project fuzz of the round .
- best non-graph integration : AGENT F 's ripplesheet -- the tuple-
  AST formula cascade with the toposort -1 tail poisoning X1 's
  downstream , byte_str / hashing / uintN seats in every project .
- best drama : AGENT A 's nightrun -- the only project with a
  villain , the rival 's perfect map that reweights the winning road
  to fare zero ; AGENT D 's panicfall -- the bank run made legible
  before it happens .
- best puzzle-theorem : AGENT E 's dancecard -- identical wish
  cards fold into pools while konig 's cover names the chaperones .
- the answer that moves : AGENT D 's aqueduct -- the quake shifts
  the min cut on screen mid-animation .

## the competition 's honest frictions ( for the fix batch )

the eight reports ' numbered frictions , de-duplicated , the REAL
finds the judge will carry to the lib ( documented-quirk complaints
excluded per the brief ) :
- the uintN.hpp standalone-include gap ( stonegaze 's link error ,
  the int_to_dec definition rides mjz_uintconv.hpp ) .
- get_row_of ( k == node_count ) silent OOB on a waves forest (
  ripplesheet probed it , ALGO says " none material " ) .
- the two cut families ' OPPOSITE side conventions ( aqueduct 's
  fuzzer bled 40/40 before finding them ) .
- calculate_A_start_path ( entry==exit ) answers the same empty
  vector as " no route " ( stormgrid F1 ) .
- the toposort kernel 's two degree conventions inside one run (
  edge_found 's pre-increment vs node_found 's total ,
  ripplesheet F3 ) + the ALGO arity doc bug ( " 8 callbacks " for
  the 7-callback signature ) .
- the reweight face 's tentative-distance buffer for unsettled
  nodes ( nightrun F1 , undocumented ) .
- the IDF kernel 's incl=false def-seed rule ( phiforge F1 -- the
  exact subtlety that killed the predecessor 's oracle ) .
- byte_str format() printing const char* as pointer hex + the
  format faces ' three-namespace depth ( nightrun F3 , vncost F1 ) .
- census 's last-def-wins + mark 's def_of_var position-blindness (
  livepulse F1 -- 11 of 13 sites die under the print probe ) .
- the euler twin-pairing verification cost ( ferryloop F2 -- the
  tour can only be verified by replaying the lib 's own pairing
  walk ) .
- dom 's zero-row-doubles-as-unreachable ( domcrypt F2 ) + the
  coloring faces carrying no legality witness ( ringfeud F3 ) .
