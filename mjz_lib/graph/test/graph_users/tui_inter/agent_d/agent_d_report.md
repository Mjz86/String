# agent_d -- the SYSTEMS-CONSOLE round ( four projects , TUI round 2 )

folder: ` mjz_lib/graph/test/graph_users/tui_inter/agent_d/ `
theme: SYSTEMS CONSOLE -- live infrastructure you reconfigure with the
keyboard ; every key mutates the console 's state and the whole graph
answer ( cut / flow / order / distance ) recomputes from scratch over
a fresh CSR on every step . the app contract rides
`tui_app_t{ std::function<bool(std::string&)> step }` -- the closure
captures ARE the state ( cause : the keys ; effect : the frame ) .

## the four projects ( one graph/opt family each )

### 1 . LINKOPS -- the network operations console ( `usage_linkops.hpp` )
- family : **`graph/opt/cut.hpp`** -- `calculate_global_min_cut_undirected`
  ( Stoer-Wagner ) + `calculate_gomory_hu_tree` + `gomory_hu_query` .
- what it does : an 8-router backbone ( R0 = the NOC hub , R7 = the DR
  site ) with 12 candidate trunks , each a capacity . every key opens
  or closes one trunk ; the live symmetric CSR rebuilds and the
  GLOBAL minimum cut ( the weakest split of the mesh ) , its A/B side
  split and the hub-vs-DR cut ( through the Gomory-Hu tree ) re-answer
  live . the router row paints the cut sides , the overlay stars the
  crossing trunks , and the mesh reports UP / SPLIT .
- key map : `1`-`9` , `a` , `b` , `c` toggle trunks L1-L12 ( 12
  distinct visible toggles ) ; `s` cut overlay ; `r` reset ; `q` quit
  -- 15 commands .
- faces : `make_linkops_app()` + `run_linkops_facts()` ( 32 facts ,
  32/32 ) + `run_linkops_selffuzz(iters, seed)` ( 1317 checks , 0
  fail at 300 rounds ) .
- oracles : a 2^(n-1) brute-force split enumeration for the global
  cut and a hand-rolled Ford-Fulkerson for the pair cut , plus an
  independent key-model replay .
- interactive story : closing L9 ( R6-R7 ) and L8 ( R5-R7 ) isolates
  the DR site -- the hub-DR cut drops to 0 while R0..R6 stay one
  island ; darkening all 12 trunks puts the mesh report to SPLIT ( cut
  0 ) ; reopening everything restores the pinned baseline ( cut 8 ,
  the R7 tail ) .

### 2 . GRIDFLOW -- the power-grid dispatcher ( `usage_gridflow.hpp` )
- family : **`graph/opt/flow.hpp`** -- `calculate_maximum_flow` (
  Dinic ) + `calculate_st_min_cut` .
- what it does : a plant bus feeds 3 generators , 6 transmission
  lines , 4 substations and 4 city districts into the city bus ( 13
  nodes , 17 edges ) . keys trip generators , open substation feeders
  , cycle the demand plan ( normal / heatwave +2 MW per district /
  rolling blackout ) and up/down-rate the selected line ; the Dinic
  max flow ( delivered MW ) , the per-line utilization bars and the
  s-t minimum cut ( the reinforcement list ) re-answer live .
- key map : `1`-`3` generators ; `4`-`7` feeders ; `8` plan ; `n` / `p`
  line cursor ; `u` / `d` up/down-rate ; `c` cut overlay ; `r` ;
  `q` -- 15 commands .
- faces : `make_gridflow_app()` + `run_gridflow_facts()` ( 33 facts ,
  33/33 ) + `run_gridflow_selffuzz(iters, seed)` ( 2100 checks , 0
  fail ) .
- oracles : an independent Edmonds-Karp max flow with its own residual
  reachability ( the cut side ) , conservation + capacity-bound
  sweeps , plus an independent key-model replay .
- interactive story : the baseline delivers the pinned 19 MW ; G1
  trips -> 14 MW ( district C1 loses its only feed ) ; the heatwave
  plan adds demand but 19 MW stays ( the plant lines were not the
  binding cut ) ; uprating the G1->S1 line to 6 MW lifts the whole
  grid to 20 MW ; the blackout plan answers 0 .

### 3 . DEPDOC -- the dependency doctor ( `usage_depdoc.hpp` )
- family : **`graph/toposort_acyclic.hpp`** --
  `calculate_acyclic_graph_topological_sort_components` ( the Kahn
  order ) + `calculate_acyclic_graph_topological_sort_waves` .
- what it does : a fleet of 12 services with a fixed prerequisite web
  ( DNS under DHCP/NTP under AUTH , a DB pair under QUEUE/WORKER , the
  deliberate METRICS<->ALERTS cycle ) ; srv5 ( DB-REPLICA ) starts
  DISABLED and starves the queue chain . a disabled service becomes a
  SELF-DEPENDENCY ( the one-edge trick : it blocks itself and
  everything that transitively needs it ) and the boot order , the
  parallel boot waves and the BLOCKED set ( the complaint list )
  recompute live on every toggle .
- key map : `0`-`9` , `a` , `b` toggle srv00-srv11 ( 12 distinct
  visible toggles ) ; `w` boot-index/wave view ; `x` blocked-detail ;
  `r` ; `q` -- 16 commands .
- faces : `make_depdoc_app()` + `run_depdoc_facts()` ( 37 facts ,
  37/37 ) + `run_depdoc_selffuzz(iters, seed)` ( 1500 checks , 0
  fail ) .
- oracles : a hand-rolled smallest-first Kahn peel ( its own rows ,
  its own level array ) for the ordered set , per-node wave level ,
  wave count and blocked set , plus an independent key-model replay .
- interactive story : the baseline boots 6/12 in 4 waves ( 6 starved
  by the disabled replica + the cycle ) ; key `5` returns srv5 : 10/12
  boot in 6 waves and only the METRICS<->ALERTS pair stays blocked ;
  `4` ( DB-PRIMARY ) leaving drops the board to 5 bootable / 7
  blocked ; DNS leaving blocks the whole fleet .

### 4 . BUSBANK -- the memory-bus monitor ( `usage_busbank.hpp` )
- family : **`graph/opt/distances.hpp`** --
  `calculate_all_pairs_shortest_paths` ( Floyd-Warshall ) +
  `calculate_eccentricities_unweighted` ( the BFS hop sweep ) .
- what it does : a 3x3 interconnect grid ( node 0 = the memory
  controller ) with 12 bidirectional bus links and 5 DRAM banks
  parked on the grid . a link 's latency = base + 2 ns per bank
  seated at either endpoint ( the contention model ) . the keys move
  banks across the grid , select banks , walk a link cursor and
  power/darken links ; the whole all-pairs latency matrix ( the
  controller row , the per-bank latencies , the bottleneck bank ) and
  the interconnect 's hop diameter / radius / center re-answer live .
- key map : `h` / `j` / `k` / `l` move the selected bank ; `n` / `p`
  select ; `[` / `]` link cursor ; `x` link on/off ; `t`
  controller-row overlay ; `r` ; `q` -- 13 commands .
- faces : `make_busbank_app()` + `run_busbank_facts()` ( 35 facts ,
  35/35 ) + `run_busbank_selffuzz(iters, seed)` ( 1200 checks , 0
  fail ) .
- oracles : an independent all-pairs relaxation ( my own Floyd ) and
  an independent BFS hop sweep mirroring the family 's none_v
  semantics , plus an independent key-model replay .
- interactive story : the far corner bank c rides a 19 ns worst path ;
  moving it west to the loaded node 7 drops the worst read to 14 ns (
  and shows the contention tax on its new neighbours ) ; darkening
  link 0 ( R0-R1 ) pushes nodes 1/2 behind the long way ( worst 20 )
  ; darkening all 12 links splits the bus : every bank UNREACHABLE ,
  the diameter SPLIT , the center list empty .

## the verification block ( every gate run live , nothing claimed )

- per-project standalone TUs ( absolute include , NO -I ) :
  `/tmp/tu_linkops.cpp` , `/tmp/tu_gridflow.cpp` ,
  `/tmp/tu_depdoc.cpp` , `/tmp/tu_busbank.cpp` -- each runs facts
  ( 0 ) + selffuzz ( 0 ) :
  - linkops : facts 32/32 , selffuzz 1317 checks 0 failed
  - gridflow : facts 33/33 , selffuzz 2100 checks 0 failed
  - depdoc  : facts 37/37 , selffuzz 1500 checks 0 failed
  - busbank : facts 35/35 , selffuzz 1200 checks 0 failed
- the scripted 24x80 audit TU ( `/tmp/tu_audit_d.cpp` , independent
  byte-level checker , 3 frames per project ) : linkops ok , gridflow
  ok , depdoc ok , busbank ok -- 24 lines x 80 visible columns ,
  the `\x1b[2J\x1b[H` prefix , CSI-clean , no control bytes but '\n' .
- the aggregate `run_agent_d()` TU ( `/tmp/tu_aggr.cpp` ) : exit 0 ,
  per-project lines ( linkops ok , gridflow ok , depdoc ok , busbank
  ok ) + the summary " all green " ; totals : 137 facts , 6117 fuzz
  checks .
- the two-TU ODR probe ( `/tmp/tu_odr1.cpp` = all four usage headers
  + the aggregate + main ; `/tmp/tu_odr2.cpp` = the aggregate only )
  : LINKS CLEAN ( g++ two-TU link , exit 0 , no multiple-definition
  errors ) and runs green -- verdict : ODR-safe ( all run functions
  inline , the detail namespaces own the helpers ) .
- one `host.run_piped(app, script, 2, capture)` pin per project :
  linkops "3c" , gridflow "1un" , depdoc "5w" , busbank "kt" -- each
  pinned steps >= 3 , whole frames only , >= 3 frames , the
  clear-screen escape , and the exact final digest .
- >= 3 pinned different-scripts-different-frames facts per project
  ( full frame streams compared ) : linkops / gridflow / depdoc /
  busbank each pin 3 pairs .
- warning-clean pass ( the full flag set , `-O3 -g -march=native` +
  the 22-warning wall ) : **g++ exit 0 with 0 warnings from my
  code** ( the only warnings are the 2 lib ones below ) ;
  **clang-19 exit 0 with 0 warnings at all** ( after one sign-cast
  fix in usage_depdoc.hpp , the range-for over the waves row ) .
  verdict : MY code is warning-clean under BOTH compilers .

## lib warnings ( verbatim , never fixed -- the lib is not mine )

g++ ( x2 at the same site , two different inline chains ) :
```
/home/z/my-project/String/mjz_lib/memories.hpp:339:49: warning: 'void* memcpy(void*, const void*, size_t)' forming offset 16 is out of the bounds [0, 16] of object 'buf' with type 'std::array<char, 16>' [-Warray-bounds=]
```
g++ also prints the note ( not a warning ) :
```
/home/z/my-project/String/mjz_lib/byte_str/formatting/opt_formatters.hpp:101: note: '-Wmisleading-indentation' is disabled from this point onwards, since column-tracking was disabled due to the size of the code/headers
```
clang-19 : zero lib warnings .

## weaknesses ( the honest list )

- every action recomputes from scratch ( a fresh CSR + a fresh kernel
  run per step ) -- the consoles are O( small ) on purpose ; an
  incremental structure would beat them at scale .
- the boards are small fixed stages ( 8/13/12/9 nodes ) ; the key
  vocabulary is toggle-shaped rather than free-form editing .
- the digests deliberately exclude the pulse/title state ( the tick )
  so the pinned facts stay byte-stable -- the frames themselves do
  tick .
- my fuzz oracles mirror the lib 's documented none_v / sentinel
  semantics where the family spec leaves a choice ( the eccentricity
  center list when the graph splits ) -- the mirror is a
  spec-reading , not an independent derivation .
- the goodbye frame of the scripted face is not streamed ( the host
  's step contract ) -- the pinned quit facts assert steps == 0 and
  an empty stream instead of a farewell capture .
