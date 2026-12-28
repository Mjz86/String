# agent_f_report.md -- THE FOUNDRY & ASSAY OFFICE ( round two : THE
# INTERACTIVITY RE-RUN )

round one of this fleet drew the static picture galleries ( the frame
audit existed , the keys did not -- one lane famously " took NO INPUT " )
. round two fixes exactly that : every game below is a REAL APP -- a
`tui_app_t` closure whose captured state is mutated BY THE INPUT BYTES
and whose 24x80 frame is a pure render of that state ( the
cause-and-effect law ) , ridden through the repo 's own interactive
substrate ( `tui_host.hpp` : the stdin pump thread , the 16k spsc rings ,
the three faces ) . four fresh seats , four fresh lib families , every
game with pinned facts + an LCG self-fuzz against an INDEPENDENT brute +
the 12-frame audit via `run_scripted` .

## the four games

| # | game | the lib seat | facts | fuzz checks |
|---|------|--------------|-------|-------------|
| 1 | **alloybench** | `ssa_linear_analysis.hpp` ( THE STAR -- the round-two bonus ) | 20 | 1,200 |
| 2 | **fluegate** | `dijkstra_shortest_path.hpp` | 14 | 1,200 |
| 3 | **shardbench** | `dsu.hpp` | 15 | 900 |
| 4 | **annealrota** | `color.hpp` | 15 | 900 |

**totals : 64 facts + 4,200 self-fuzz checks + 48 frames ( 12 x 24 x 80
per game ) , 0 fails** -- the one-TU `main.cpp` gate ( all four headers +
the aggregate in ONE translation unit ) builds clean under the strict
clang-19 spell ( `-Wall -Wextra -Wsign-conversion` , zero warnings ) and
under `g++ -Wall -Wextra` ; both binaries run the whole suite green under
`MALLOC_CHECK_=3` .

## THE KEYS TABLE ( the judge plays with these )

### 1 -- alloybench ( the assay charge ledger )
| key | what it does to the state |
|-----|---------------------------|
| `j` / `k` | the assay pen steps down / up the 12 charge seats ( mod 12 ) |
| `t` | TEMPER the seat under the pen -- its seed word steps the 10-word wheel FIRE / BRASS / BELL / TOOL / MELD / WILD / BLACK / POUR / PIG / VOID |
| `x` | FLUX the seat 's band -- toggle a second read two seats down ( seats 2..11 only ) , the DAG itself mutates |
| `p` | the ladle pours -- the pour meter climbs 0..6 then a fresh charge cycle |
| `0` | reset to the pinned melt |
| `q` | bank the bench ( quit ) |

**cause-and-effect** : every `t` changes a SEED and every `x` changes an
EDGE -- the star sweep ( `make` ) re-grades the whole closure above on the
very next frame ( temper c01 to BELL and c02 's fold changes ) , and the
fluxed c04 demonstrates the semantic find below . the digest line `[D]`
pins cursor / word / grade / depth / counts / criterion bits every frame .

### 2 -- fluegate ( the heat-path desk )
| key | what it does to the state |
|-----|---------------------------|
| `h` / `j` / `k` / `l` | the stoker 's hand moves west / south / north / east ( clamped at the walls ) |
| `d` | CYCLE the damper under the hand : OPEN ( cost 1 ) -> CHOKE ( cost 4 ) -> BRICK ( no edge at all ) |
| `0` | reset the flue ( the c3 wall + the r6 choke gate ) |
| `q` | bank the fire ( quit ) |

**cause-and-effect** : a damper press changes an edge WEIGHT ( or deletes
the edges ) -- the lib dijkstra ( `calculate_shortest_positive_path_
distanced` ) re-runs per frame and the heat front `~` re-routes through
the 8x14 maze : bricking the roof gate costs 20 -> 23 heat-units (
every road then pays the r6 choke ) ; bricking both gates seals the flue
( NO DRAFT , dist = inf ) .

### 3 -- shardbench ( the billet 's blooms )
| key | what it does to the state |
|-----|---------------------------|
| `h` / `j` / `k` / `l` | the tongs move west / south / north / east |
| `w` | weld / unweld the seam EAST of the tongs |
| `v` | weld / unweld the seam SOUTH of the tongs |
| `x` | crack the shard out of the bench ( or set it back ) |
| `0` | reset to the shattered billet ( 12 blooms over 16 shards ) |
| `q` | rest the tongs ( quit ) |

**cause-and-effect** : every seam toggle ( or crack ) changes the union
input -- the lib `disjoint_set_union_t` ( `find_and_unite_root` ) re-unites
per frame and the bloom letters re-cluster : weld ( 0,2 ) east folds the
roof row into one 4-shard bloom ( 12 -> 11 blooms ) ; crack ( 2,2 )
dissolves the south bloom into two singles ( 13 blooms , 15 live ) .

### 4 -- annealrota ( the annealing ovens desk )
| key | what it does to the state |
|-----|---------------------------|
| `j` / `k` | the clerk 's pen steps down / up the 12 jobs ( mod 12 ) |
| `x` | drop / restore the job under the pen ( out of the rota ) |
| `e` | toggle the CLASH between the pen 's job and the next one |
| `0` | reset to the pinned rota ( the K4 quartet + the triangle + the path ) |
| `q` | close the office ( quit ) |

**cause-and-effect** : every drop / clash toggle changes the live
undirected clash graph -- the lib greedy coloring ( `color_graph_greedy` )
re-runs per frame and the oven letters re-shuffle : dropping J04 walks the
oven floor 4 -> 3 ( the K4 quartet pins the initial 4 ) ; closing the
4-cycle with a clash J08-J11 holds 2 ovens , a further J08-J10 clash
lifts it to 3 .

## the surfaces ridden

- **alloybench** : `ssa_linear_analysis.hpp` -- `make` / `make_oracle` /
  `make_copy_targets` + `update_operations` , `def_t` 's lattice words +
  `join_op` , `dominance_depth` , the criterion `make ( ) == make_oracle ( )`
  + the brute closure fixpoint ( round one 's oracle re-ridden LIVE ) .
- **fluegate** : `dijkstra_shortest_path.hpp` --
  `calculate_shortest_positive_path_distanced` ( the parents walk = the
  heat front ) vs a textbook priority-queue dijkstra brute ( all
  distances + the path 's own cost-validity ) .
- **shardbench** : `dsu.hpp` -- `disjoint_set_union_t` over the live
  seams ( `find_and_unite_root` / `find_and_cache_root` / `is_united` )
  vs a plain BFS component brute ( the pairwise partition + the bloom
  sizes + the idempotence law ) .
- **annealrota** : `color.hpp` -- `color_graph_greedy` over the live
  clash CSR vs a hand-rolled same-order greedy brute + the properness
  invariant ( no clash pair shares an oven , count == 1 + max color ) .
- **all four** : `tui_host.hpp` -- `run_scripted` ( the audit ) ,
  `run_piped` ( `--interact` ) , `run_interactive` ( `--live` ) , the
  stdin pump + both 16k spsc rings .

## the verification block

- the compile gate : `main.cpp` ( one TU , four headers + the aggregate )
  under the strict clang-19 spell -- exit 0 , zero warnings ; `g++ -O2
  -Wall -Wextra -fmax-errors=30` -- exit 0 ( only the lib 's
  opt_formatters.hpp column-tracking note , verbatim , not mine ) .
- the suite gate : `agent_f_all` prints 64 facts / 4,200 fuzz checks ,
  exit 0 , both compilers , `MALLOC_CHECK_=3` clean .
- the binary gates : `--script=` frames differ across key scripts ( the
  judge 's interactivity axis ) ; `--interact=` / `--intract=` print the
  piped capture ( exit 0 ) ; unknown `--game` prints the four names (
  exit 1 ) ; `--live` runs the real tty face under a pty -- movement
  keys mutate the state live ( the last digest moves + re-clusters ) ,
  `q` banks the bench , exit 0 .

## the bug / semantic finds ( bonus lane )

1. **the multi-read VOIDS the pure pour** ( alloybench , pinned as a
   fact ) : in `ssa_linear_analysis.hpp` , a `value_alias` seed whose seat
   gains a SECOND dependency ( the fluxed band ) collapses to an
   uninitialized / targetless def in `update_all_copy_targets` -- the
   pour " voids " rather than staying a copy . the brute + oracle agree
   with the sweep on every draw , so this is a semantic ( not a bug ) ,
   but it is a sharp edge : an alias is only ever a copy while it reads
   exactly one row .
2. **the empty-color floor** ( annealrota ) : `color_graph_greedy`
   answers `color_count = 0` only for a ZERO-node graph -- a graph of
   isolated nodes still answers 1 . the rota compacts to live jobs (
   dropped jobs leave the node set entirely ) so the " ovens " gauge
   stays honest ; noted rather than filed .
3. **the dijkstra event duality** ( fluegate , API quirk ) : the
   `edge_stale_event` / `edge_hit_event` requires-clause accepts EITHER a
   `uintlen_t index` OR an `edge_id_t` signature -- two valid shapes for
   the same callbacks . i rode the `_distanced` wrapper ( dummy events )
   ; the parents + node distances agree with the brute on every random
   bench ( 1,200 checks ) .

## what i wondered about most

whether the three faces agree on ONE state machine : the same closure
that `run_scripted` steps one key at a time is the one `run_piped` feeds
through both rings + threads and `run_interactive` runs at 20 fps under
termios raw -- and the fuzz 's arm B ( the app 's frame digest vs a
mirror state machine ) is checked through the scripted face while the
binary gates run the other two . the interactive substrate holds : same
keys , same frames , three transport lanes .
