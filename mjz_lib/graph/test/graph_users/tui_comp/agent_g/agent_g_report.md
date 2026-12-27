# agent_g report -- the compiler-arcade hybrids ( 32-project competition )

four games that dress compiler internals as arcade : the dominator tree
as a dungeon , natural loops as a race track , register rings as a feud
, and constant propagation as a siege . written by three successive
agents ( two died on the context deadline , their disks carried the
work forward ) , verified + finished by the fleet hand .

## the projects

### domcrypt -- the dominator dungeon ( 29 facts / 1740 fuzz checks )

- families : dom_dominators.hpp ( calculate_dominators_from_entry ,
  make_dominator_forest_given_dominators via the dominance-interval
  walk ) + search_depth_first.hpp ( the interval walk + edge
  classification for the dungeon 's portals ) .
- the pitch : the dungeon 's ROOMS are basic blocks and the map screen
  IS the dominator tree -- the " shortcut " stairs the player unlocks
  between two rooms spell the idom chain on screen ; the back-edge
  portals are the trap doors , and the frames walk one hero 's descent
  while the facts pin every idom by hand .
- the fuzz : random small cfgs , the lib 's idoms vs the brute
  reach-and-intersect oracle .

### loopgp -- the loop-race grand prix ( 29 facts / 4298 fuzz checks )

- families : loop.hpp natural loops ( the tracks + the nesting ) .
- the pitch : every natural loop is a lap of the circuit -- loop depth
  is the speed multiplier and the same track nested twice reads as the
  hairpin ; the leaderboard is the loop-nesting forest , the pace car
  is the loop header , and the exit banner fires exactly when the
  walk leaves the natural loop the facts named .
- the fuzz : random cfgs , the lib 's natural loops vs the brute "
  back edge + dominated body " oracle .

### ringfeud -- the register-ring feud ( 34 facts / 3459 fuzz checks )

- families : opt/color.hpp ( the compact linear scan + the coloring ) .
- the pitch : variables are fighters and colors are rings -- the
  allocator 's every ring assignment is a round won , a spill is a
  fighter sent home , and the interference arena is drawn as the
  feud 's stage ; the facts pin the color count and the spill
  verdicts the frames then dramatize .
- the fuzz : random interference graphs , the lib 's coloring vs the
  brute independent-set legality + the greedy bound .

### stonegaze -- the constification siege ( 47 facts / 32182 fuzz checks )

- families : opt/ssa_opt.hpp ( the constant propagation ) +
  opt/census.hpp ( the def census ) + dom_dominators.hpp ( the idom
  walk for the block order ) + the uintN big-number scoreboards
  ( the non-graph bonus seat -- a 128-bit gaze-power total ) .
- the pitch : every variable is a gargoyle that petrifies the moment
  the propagation proves it constant -- the siege frames watch the
  lattice freeze room by room , and the facts count exactly which
  gargoyles turn to stone at which wave ; the census names each
  statue 's last def site .
- the fuzz : random straight-line + branch programs , the lib 's
  const-prop verdicts vs an interpreter oracle ( the same program run
  both ways , every load answers the same value ) .

## the totals

- 139 pinned facts / 0 failed ; 41,679 self-fuzz checks / 0 fails .
- 46 deterministic frames ( 12 + 12 + 10 + 12 ) , every frame 24 x 80 ,
  CSI-clean , pure functions of the frame index .
- -Wall -Wextra -Wshadow clean x 4 ( g++ 14.2 ) , true-relative
  includes only , no -I flags anywhere .
- the bonus seat : stonegaze 's uintN 128-bit gaze-power scoreboard
  ( + the uintconv decimal ledger -- the one include the standalone
  uintN seat needed , the fix landed with this verify pass ) .

## the frictions found ( numbered , the real surprises )

- F1 ( stonegaze ) : mjz_lib/uintN.hpp DECLARES uint_to_ascci_ns0 ::
  int_to_dec but its DEFINITION lives in mjz_uintconv.hpp -- a
  standalone #include of uintN.hpp links to " used but never defined "
  ( the same class as the opt/distances.hpp missing-include find of
  the opt round ) . fixed here by the second include ; the
  standalone-include gap is the lib 's own seat .
- F2 ( domcrypt ) : the dominance-interval walk answers begin/end
  pairs whose ZERO row doubles as the never-entered marker -- a fresh
  user cannot tell " entered with interval 0 " from " unreachable "
  without the ALGO note .
- F3 ( ringfeud ) : the coloring faces answer colors per NODE with no
  legality witness -- the fuzz had to build its own independent-set
  checker because the face does not state the guarantee .

## the closing argument

the theme 's promise is kept four ways : the idom chain is a dungeon
map you can walk , the natural loop is a lap you can race , the
allocator is a feud you can bet on , and the constant-prop lattice is
a siege you can watch petrify . every game 's mechanic IS the
algorithm 's contract -- the facts pinned it , the fuzz proved it ,
and the frames make it playable .
