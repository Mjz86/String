# AGENT E -- PUZZLE SOLVER'S DESK -- the four graph-family TUIs ( mazerun , dialock , tilewall , inkstroke )

location : `mjz_lib/graph/test/graph_users/tui_inter/agent_e/` ( branch fix )
theme : four puzzle desks , one per graph family ; every frame re-derives the
solver verdict from scratch over a fresh CSR -- the hint under your fingers is
never stale . the state rides the closure 's captures ( cause : the keys ;
effect : the frame ) , every renderer is a deterministic 24x80 CSI-clean
`tui_*_frame` , every project carries hand-pinned facts + a self-fuzz .

---

## 1. mazerun -- `usage_mazerun.hpp` ( the A* family , `graph/dijkstra_A_start.hpp` )

what it does : a 12x9 rock maze ( `#` walls , `E` exit star at (7,10) ) ; the
solver walks with hjkl while the lib 's **`calculate_A_start_path`** re-runs
EVERY frame over the fresh CSR ( unit weights , manhattan-to-exit potentials )
and paints the remaining shortest route as ` o ` marks .

key map / interactive story :
- `h/j/k/l` -- walk left/down/up/right ; walls refuse with a flash message ;
  stepping onto the exit cell ends the frame frozen ( `THE STAIR FOUND` ) .
- `p` -- A* preview on/off : the ` o ` route marks appear/vanish under the star .
- `t` -- trail overlay : your own footprints stay on walked cells .
- `s` -- heat overlay : manhattan digits painted on the maze .
- `r` -- reset the arena ; `q` -- quit ( the goodbye frame is the last ) .
- unknown keys are ignored ( no state , no flash ) .
visible effect : step OFF the painted route and the ` o ` trail bends under
your eyes -- the preview is recomputed from the new position each key .

## 2. dialock -- `usage_dialock.hpp` ( the BFS family , `graph/search_breadth_first.hpp` )

what it does : a three-tumbler combination lock . all dial states 000..999 are
nodes , legal rotations are arcs , rusted tumblers are forbidden nodes ;
EVERY frame the CSR is rebuilt and the lib 's
**`calculate_breadth_first_levels_and_parent`** runs from the current state :
the verdict line answers " N turns from the click " live , or " SEALED " when
the rust core cuts every route to target 123 .

key map / interactive story :
- `1/2/3` -- spin tumbler 0/1/2 UP ; `4/5/6` -- spin tumbler 0/1/2 DOWN .
- `f` -- rust the current state shut ( " no route may pass " ) ; rusting all
  six target in-neighbours ( 23 , 223 , 113 , 133 , 122 , 124 ) seals the
  click no matter where you stand .
- `h` -- star hint : follows the BFS parent chain and names the next spin .
- `r` -- scrub the rust , back to 000 ; `q` -- quit .
visible effect : each spin repaints the live " N turns from the click " verdict ;
one rust on the gate and the count jumps around it ; all six -> SEALED .
reaching 123 freezes the frame ( `THE CLICK` ) .

## 3. tilewall -- `usage_tilewall.hpp` ( the SCC family , `graph/scc_analysis.hpp` )

what it does : a five-tile slide on a 3x2 board ( tiles ABCDE + the gap ) ;
every slide is a swap along an arc of the move digraph , and every frame the
lib 's **`calculate_strongly_connected_components_canon_analysis`** re-runs
over the live cell digraph : the condensation answers the CHAMBER question ( a
split board can never bring the tiles together ) and on the pristine board the
classic inversion-parity criterion ( the 15-puzzle theorem , pinned against a
full 720-state BFS oracle in the facts ) answers the PARITY question .

key map / interactive story :
- `h/j/l/k` -- slide a tile into the gap ( left/down/right/up ) ; the frame
  re-renders the board , the SCC line and the verdicts .
- `w` -- wall mode : hjkl now RAISES/LOWERS walls at the gap 's edges ; every
  wall toggle re-runs the SCC and the condensation can tear the board into
  chambers under your eyes ( " SCC re-runs " / " the chambers may merge " ) .
- `p` -- parity overlay : inversion digits per tile .
- `r` -- reset ( every wall falls ) ; `q` -- quit .
visible effect : `verdict: SOLVED -- ABC/DE_` when the goal permutation is
reached ( frame freezes ) ; `CHAMBER-LOCK -- tiles split across N SCCs , the
goal is unreachable` when walls shatter the cell digraph ; the parity line
flags the unreachable half-solved permutations .

## 4. inkstroke -- `usage_inkstroke.hpp` ( the euler family , `graph/opt/euler.hpp` , opt_ns )

what it does : the one-stroke drawing of the puzzle desk -- 12 junctions , 13
bridges ; the pen walks with hjkl and inks every bridge it crosses ( each
bridge exactly once , the Euler trail IS the puzzle ) . every frame the lib 's
**`calculate_eulerian_path_undirected_events`** re-runs over the REMAINING
bridges ( symmetric rows , the twin-consumption walk ) : the verdict answers
whether the rest can still be one-stroked FROM THE PEN .

key map / interactive story :
- `h/j/k/l` -- cross a bridge left/down/up/right ( " no bridge leads that
  way " / " already inked -- one stroke , one pass " at the edges ) .
- `u` -- un-ink : the pen retraces , the ink dries up ( full undo history ) .
- `t` -- tour overlay : the lib 's own Hierholzer order painted as digits on
  the remaining bridges ( the only key still live after the win ) .
- `r` -- wash the ink away , pen back to the odd start ; `q` -- quit .
visible effect : inking all 13 bridges freezes the frame with `ONE STROKE` ;
the live verdict line flips the moment your ink makes the remainder
un-one-strokeable from the pen ( odd-degree / broken twin-pairing seats ) .

---

## the verification block ( run_agent_e gates , this finish pass )

gate TUs were 3-line-ish /tmp files with ABSOLUTE includes , no -I flags .

1. **the aggregate** -- TU : `#include ".../agent_e/agent_e_all.hpp"` +
   `int main(){ return mjz::graph_ns::test_ns::run_agent_e(); }` , built
   `g++ -std=c++2a -O3 -g -march=native` -> exit 0 , runs green :
   `mazerun (A*) ok / dialock (bfs) ok / tilewall (scc) ok / inkstroke
   (euler) ok / 4 projects , all green` , process exit 0 .
   totals inside the aggregate run ( facts 0 failed each + self-fuzz 300
   iters at the aggregate seeds 0xE11E/0xD1210C/0x71A2E5/0x1DCA7 ) :
   - mazerun 31 facts 0 failed ; selffuzz 1610 checks 0 failed
   - dialock 39 facts 0 failed ; selffuzz 2100 checks 0 failed
   - tilewall 35 facts 0 failed ; selffuzz 2100 checks 0 failed
   - inkstroke 30 facts 0 failed ; selffuzz 1257 checks 0 failed
   **135 facts / 0 failed ; 7067 fuzz checks / 0 fails.**
2. **the ODR probe** -- TU1 : the four usage headers + agent_e_all.hpp ,
   calls `run_agent_e()` ; TU2 : agent_e_all.hpp only , `tu2_e()` calls
   `run_agent_e()` ; both linked into ONE binary `g++ -std=c++2a -O3 -g
   -march=native odr1_e.cpp odr2_e.cpp -o odr_e` -> **build exit 0 , no
   multiple-definition errors** ( all four usage headers are inline + the
   detail namespaces are unique per project ) , the binary runs the whole
   suite twice -> `all green` , exit 0 .
3. **the warning-clean gate** on TU1 ( the four usage headers + aggregate ) :
   - g++ `-std=c++2a -O3 -g -march=native -Wall -Wextra -Walloca -Wcast-align
     -Wcast-qual -Wctor-dtor-privacy -Wdeprecated-copy-dtor -Wdouble-promotion
     -Wformat-signedness -Wformat=2 -Wmismatched-tags -Wmultichar
     -Wnon-virtual-dtor -Woverloaded-virtual -Wpointer-arith
     -Wrange-loop-construct -Wshadow -Wuninitialized -Wvla -Wwrite-strings
     -Wsign-conversion -Wdelete-non-virtual-dtor` -> exit 0 ,
     **ZERO warnings from agent E code** ; the only warnings are LIB warnings
     ( memories.hpp:339 , verbatim list below , x2 in the TU1 log ) .
   - clang 19 ( `/tmp/clang19/root/usr/lib/llvm-19/bin/clang++` ) , same flags
     + `-fconstexpr-steps=55555555 -ferror-limit=30` -> exit 0 ,
     **ZERO warnings -- not even from the lib** .
   - the fix this pass : clang flagged
     `usage_tilewall.hpp:341:30 -Wsign-conversion : implicit conversion
     changes signedness: 'uintlen_t' to 'range_difference_t<...subrange...>`
     ( the `row[i]` index into the sccs row subrange ) -- fixed in place with
     the smallest change : the index loop became a range-for with a
     `first_member` separator flag ( output byte-identical , facts stayed
     green ) ; re-ran BOTH compilers after -> clean under both .
4. **the per-project spot-check** ( this pass , seed 12345 ) -- one TU through
   the aggregate include : `run_*_facts()` + `run_*_selffuzz(300, 12345)` for
   all four projects -> all facts 0 failed ( 31/39/35/30 ) , all fuzz 0 failed
   ( 1610 / 2100 / 2100 / 1242 checks ) , process exit 0 .
   predecessor-run ( per PROGRESS.md , spot-checked by me via the aggregate +
   the seed-12345 re-run above ) : mazerun selffuzz 5418 checks ( default 1000
   rounds ) , dialock 7000 , tilewall 7000 , inkstroke 4162 -- 0 fails each ;
   scripted audit 10 frames 24x80 PASS + `run_piped` pin PASS per project ;
   g++ full -W set zero code warnings per project .

## the lib-warning list ( verbatim , g++ TU1 build ; NEVER fix the lib )

```
/home/z/my-project/String/mjz_lib/graph/test/graph_users/tui_inter/agent_e/../../../../../memories.hpp:339:49: warning: 'void* memcpy(void*, const void*, size_t)' forming offset 16 is out of the bounds [0, 16] of object 'buf' with type 'std::array<char, 16>' [-Warray-bounds=]
```
( twice in the TU1 log ; the same memories.hpp:339 site also surfaces as
`[-Wstringop-overread] reading 17 bytes from a region of size 16` on plain -O3
builds -- same lib line , different optimizer dress . clang 19 : silent . )

## weaknesses ( honest ledger )

- the four desks are hand-pinned fixtures ( one fixed maze / lock / board /
  bridge layout ) -- the fuzz perturbs STATE , never the TOPOLOGY , so a
  topology-level lib regression would only be caught by the lib 's own suites .
- mazerun / dialock rebuild the whole CSR every frame ( 108 / 1000 nodes ) --
  fine at this scale , not a pattern to copy to big graphs .
- inkstroke 's `u` undo keeps the full stroke history in the closure -- fine
  for 13 bridges , unbounded in principle .
- tilewall 's parity verdict is only quoted on the pristine ( wall-less )
  board -- with walls up only the chamber verdict is authoritative .
- the aggregate seeds are fixed constants ( 300 iters ) ; the seed-12345
  spot-check + the predecessor 's 1000-round runs are the wider-net evidence .
