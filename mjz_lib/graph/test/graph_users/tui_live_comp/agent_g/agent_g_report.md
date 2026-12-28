# agent_g -- THE MENAGERIE ARCADE , round two : THE INTERACTIVITY RE-RUN

the fleet dir : `wt/mjz_lib/graph/test/graph_users/tui_live_comp/agent_g/` .
round one 's arcades were static picture galleries ; this round every game
IS A REAL APP riding the interactive substrate ( `tui_host.hpp` -- the
`tui_app_t` step closure , the spsc-ring stdin pump , the stdout sink ) :
**the input bytes mutate the state , the state effects the frame** , the
frame is always exactly 24 lines x 80 visible columns , CSI-clean ,
`\x1b[2J`-led .

the rides : `mjz_lib/graph/ssa_linear_analysis.hpp` ( the star -- every
game re-runs `make` / `make_copy_targets` / `make_oracle` +
`update_operations` / `update_operation_oracle` LIVE , inside the render
loop ) + `search_breadth_first.hpp` ( batcave 's pings ) +
`dijkstra_shortest_path.hpp` ( moledig 's worm routing ) . TRUE relative
includes only ( `../../../../...` ) , no `-I` anywhere .

## THE KEYS TABLE ( the judge plays with these )

| game | key | what it does to the state |
|------|-----|---------------------------|
| spiderloom | `a` / `h` | the spider crawls one strand left ( the strand column + the LIVE depth/dye panel follow ) |
| spiderloom | `d` / `l` | the spider crawls one strand right |
| spiderloom | `w` | WEAVE : strands s>=3 gain the rope smell i-3 under the spider -- the dominance ladder visibly shortcut-cuts ( depth 5 -> 3 on s7 ) ; press again to un-weave |
| spiderloom | `space` | SNATCH : if the fly sits on the spider 's strand its word joins into the strand 's dye ( SUM + a MUL fly -> LIN on the frame ) ; else a whiff |
| spiderloom | `q` | quit |
| froghop | `a` / `h` | the frog hops one pad left over the op lattice |
| froghop | `d` / `l` | the frog hops one pad right |
| froghop | `space` | TONGUE : if the fly sits on the frog 's pad , the fly 's word joins into the frog 's running word ( `join_op` ) ; reaching SAGE scores the climb and the word resets to ASH ; else a whiff |
| froghop | `r` | resets the frog 's word to ASH |
| froghop | `q` | quit |
| batcave | `a` / `h` | the bat flies one seat left -- the whole cave RELIGHTS ( the BFS level column is recomputed from the bat 's seat every frame ) |
| batcave | `d` / `l` | the bat flies one seat right |
| batcave | `space` | PING : the breadth-first flash ( pings counter + the moth 's seat/word reveal ) |
| batcave | `q` | quit |
| batcave | ( move ) | landing on the moth 's seat CATCHES it -- its word joins into the drip-chain seat 's dye ( join(SEL,MUL) -> SAGE on the frame ) |
| moledig | `h` | DIG west : the mole digs the tunnel edge and moves -- the graph mutates |
| moledig | `j` | DIG south ( same , the edge both directions ) |
| moledig | `k` | DIG north |
| moledig | `l` | DIG east |
| moledig | `space` | POUNCE : catches the worm if it sits on the mole 's cell , else a whiff |
| moledig | `q` | quit |

the fly / moth / worm all move on their own between keys ( the tick is
never static ) : the frames move even with EMPTY input chunks -- the
round-two ask 's " possibly empty " tick .

## the four games ( the cause-and-effect story )

1. **SPIDERLOOM** ( `usage_spiderloom.hpp` ) -- the orb loom : 12 silk
   strands on the chain smell i-1 with two SPOKES ( s4 + s8 smell the
   queen ) and two FRAYED strands ( s5 + s10 the uninit barriers ) . the
   keys mutate the LOOM GRAPH ITSELF : `w` weaves the rope i-3 ( the
   dominance ladder cuts , depth 5 -> 3 , the strand 's word jumps to
   SAGE ) , the snatch joins the fly 's word into the strand 's seed --
   and every frame re-runs the sweep over the mutated loom , so the depth
   + dye columns on screen ARE the analysis . 15 facts , 1200 fuzz
   checks , 0 fails .
2. **FROGHOP** ( `usage_froghop.hpp` ) -- the pond of the op semilattice
   : the eight pads are the eight lattice words , the frog 's word is the
   running `join_op` . the tongue key joins the fly 's word into the
   frog 's word ; catching { SUM , MUL , SEL } in any order snaps to SAGE
   ( commutativity + associativity as gameplay ) . 19 facts ( the 8x8
   join table vs the hand brute , the semilattice laws , the croak-chain
   lattice ) , 1800 fuzz checks , 0 fails .
3. **BATCAVE** ( `usage_batcave.hpp` ) -- the echolocation ring : 14
   seats on a flight ring ( both directions + 3 chords ) for the BFS ping
   , and a DRIP CHAIN ( the stalactite ladder , c7 the dark seat barrier )
   for the lattice sweep . moving the bat changes the BFS root -- the
   level column re-lights the whole cave -- and catching the moth joins
   its word into the chain seat 's dye . 15 facts , 1800 fuzz checks , 0
   fails .
4. **MOLEDIG** ( `usage_moledig.hpp` ) -- the mole vs the worm : the 4x4
   burrow starts as the reference spiral dig ; every h/j/k/l DIG mutates
   the tunnel graph , so BOTH maps re-price live -- the worm 's flee
   route ( `calculate_shortest_positive_path_distanced` , re-run every
   tick ) re-routes , and the lattice depths/dyes ( the idom chain along
   the tunnel ) shift . digging c0-c4 lights the dark corner : d(4) = 1
   , depth 0 -> 2 . 15 facts , 1500 fuzz checks , 0 fails .

**the totals : 64 facts PASS / 0 FAIL , 6300 self-fuzz checks / 0 fails ,
48 distinct 24x80 audit frames ( 12 per game , via `run_scripted` ) .**

## the standing invariants ( every game rides them )

1. THE CRITERION : `make() == make_oracle()` on every fixed graph AND on
   every fuzz draw .
2. THE COUNT : the sweep 's return == the oracle 's return == the
   changed-words diff .
3. THE VALVES : the second sweep + the second oracle price zero .
4. THE BRUTES : the set-based dominator fixpoint ( the ground oracle ,
   `mx_ground_t` ) pins the copy-target twin on every lattice fuzz draw ;
   the queue-BFS brute pins the cave pings ; Bellman-Ford pins the
   dijkstra distances ; the hand join table pins `join_op` .
5. THE FRAME AUDIT ( per game , via `run_scripted` ) : 12 frames , 24x80
   , CSI-clean , `\x1b[2J`-led ; the tick gate ( no static picture ) ;
   **THE KEY GATE** ( different key scripts -> different frame streams ) ;
   the q-gate ( `q` ends the run early , steps stop at the quit byte ) .

## the playable binary ( `main.cpp` )

- no args -> `run_agent_g_all()` ( the four suites ) .
- `--game=<name> --live` -> the tty face at 20 fps ( `q` quits ) , exit
  code from `run_interactive` .
- `--game=<name> --interact=<keys>` ( alias `--intract` ) ->
  `run_piped(app, keys, 30, capture)` , the capture printed , exit 0 .
- `--game=<name> --script=<keys>` -> `run_scripted(app, keys, 30,
  frames)` , the frames printed , exit 0 .
- unknown `--game` -> the four names , exit 1 .

compile gate : the strict clang-19 line (
`-std=c++2a -O3 -g -fconstexpr-steps=55555555 -fexperimental-library
-march=native -Wall -Wextra -Wsign-conversion` ) -- clean , zero
warnings ; runs green under `MALLOC_CHECK_=3` .

## the bug finds on the way

1. **the ground oracle 's index-order bug ( round one 's own brute ,
   `am_ground_t` pattern )** : the round-one set-based dominator brute
   assigned depths inline in node-index order -- a root ( impure seed )
   sitting past index 0 handed its descendants a STALE depth ( depth 0
   instead of 1 ) , and a node whose idom sat at a higher index read a
   stale idom depth too . it never fired in round one because the impure
   roots always sat at index 0 of the backward-only columns . the
   batcave / moledig fuzz ( roots at random indices , undirected cyclic
   graphs ) fired it at 617/2000 ; `mx_ground_t` now pre-seats the root
   depths and resolves ALL depths to a fixpoint -- 0/2000 after the fix
   , and the batcave fuzz ( 1800 checks ) rides the random roots on
   purpose as the regression gate .
2. **the round-one lattice singleton bug is HEALED upstream** :
   round-one pinned `join_lattice(make_lattice(CPY)) == ASH` as WRONG ;
   the current tree round-trips `join_lattice(make_lattice(o)) == o` for
   ALL 8 words -- froghop re-pins the healed round-trip so the marker
   moves with the tree .
