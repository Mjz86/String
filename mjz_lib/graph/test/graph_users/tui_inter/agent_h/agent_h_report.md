# agent_h -- the four OPERATIONS DECK TUI projects (crewboard / ferrydeck / slotbin / pairbay)

driver: `agent_h_all.hpp` -> `run_agent_h()` ( each project 's `run_<name>()`
= its facts | its self-fuzz , all inline , the aggregate ORs the four , the
`agent_a_all.hpp` shape ) . compile any single header ALONE in a /tmp TU with
the absolute include , no `-I` flags . state: all four green -- **134 pinned
facts , 0 failed** ; self-fuzz at the aggregate 's 300 iters : **8,100
checks , 0 fails** . project 4 ( pairbay ) was found half-orphaned on disk
after the predecessor died mid-project -- the file was complete but unlogged ;
it was verified fresh this session ( compile + 35 facts + 2,100-check fuzz ) .
five small in-place defects in the predecessor 's files were fixed ( 2
clang-only warnings in projects 1-2 , 3 truncated/lying help lines -- see the
fixes note under the verification block ) ; no file was rewritten from
scratch .

| project   | family header             | facts | fuzz @ 300 | keys |
|-----------|--------------------------|-------|------------|------|
| crewboard | `graph/opt/schedule.hpp` | 33/0  | 2,100/0    | 13   |
| ferrydeck | `graph/opt/flow.hpp`     | 35/0  | 2,100/0    | 9    |
| slotbin   | `graph/fold.hpp`         | 31/0  | 1,800/0    | 8    |
| pairbay   | `graph/opt/matching.hpp` | 35/0  | 2,100/0    | 12   |

the theme is ONE OPERATIONS DECK : live logistics the keyboard drives , and
EVERY key re-runs the family kernel from scratch over the live state -- the
recompute IS the render , the closure 's captures are the only state , `q`
quits .

---

## 1. usage_crewboard.hpp -- the crew dispatcher ( list schedule )

WHAT IT DOES: a yard-office crew board . EVERY key re-runs the lib critical-
path LIST scheduler `calculate_critical_path_list_schedule` from scratch over
the live roster ( the scc filter for dependence-cycle jobs , the reverse-kahn
priorities , the binary-heap ready list , the `nth_element` free-time probe )
so the whole start/finish/makespan table and the critical chain re-answer
live under the keys .

KEY MAP: `j/k`=job cursor , `+`=`-`=stretch / tighten the cursor job 's
latency , `e`=toggle the wait-pair ( a dependence ) , `a`=add a job , `u`/`f`=
hire / let go a hand , `c`/`v`=swing a crane to the cursor job , `g`=chain
view , `r`=reset , `q`=quit .

INTERACTIVE STORY: `+` stretches J0 and the critical path visibly re-packs (
"J0 stretches to 4" ) ; `e` toggles a wait-pair -- make a dependence CYCLE and
the scc filter turns those jobs STUCK on the spot ( they leave the order and
join the unschedulable line ) ; `f` fires a hand ( 3 -> 2 ) and the makespan
stretches to 27 ; `a` appends a job and the fresh table re-times everything ;
`g` lights the critical chain ; `r` restores the opening roster .

FACTS/FUZZ: 33 facts , 0 failed . self-fuzz : arm A random rosters -- the lib
schedule vs an independent longest-path/latency oracle ( makespan , order ,
stuck-set ) , arm B random key scripts through the real app vs the model ,
2,100 checks @300 iters , 0 fails .

---

## 2. usage_ferrydeck.hpp -- the harbor re-router ( max-flow + min-cut )

WHAT IT DOES: a ferry routing board . EVERY key re-runs the lib dinic
`calculate_maximum_flow` + `calculate_st_min_cut` from scratch over the live
lane capacities ( the residual arc-pair skeleton , the blocking-flow phases ,
the reachability read-off of the min cut ) so the sailed vessels , the flow
value and the crossing lanes of the minimum cut re-answer live .

KEY MAP: `j/k`=lane cursor , `+`/`-`=sail a vessel onto / off the cursor
lane , `x`=close the lane outright , `t`=storm ( every lane trims one
vessel ) , `m`=cut/flow view ( the min-cut lanes light up ) , `r`=reset ,
`q`=quit .

INTERACTIVE STORY: `x` closes the S>A lane and the flow starves to 7 ; close
all three mainland lanes and the flow starves to whatever the back-channel
carries -- the min-cut view names the exact bottleneck lanes ; `t` storms the
whole board ( one vessel off every lane , the flow sags ) ; `+` re-sails a
vessel and the dinic re-routes under your eyes ; `m` toggles the cut overlay .

FACTS/FUZZ: 35 facts , 0 failed ( incl. the lane-id == row-major-slot pin the
predecessor fixed ) . self-fuzz : arm A random lane networks -- the lib dinic
vs an edmonds-karp oracle ( flow value , cut weight duality , conservation ,
saturation , cut-side agreement ) , arm B random key scripts vs the model ,
2,100 checks @300 iters , 0 fails .

---

## 3. usage_slotbin.hpp -- the warehouse slot planner ( fold / grouping )

WHAT IT DOES: a warehouse floor . EVERY key re-runs the lib fold
`calculate_equal_expression_gropus` from scratch over the live shelf ( the
arbitrary total-preorder comparator , the sort by ( comparator , id ) , the
BEGINs-only run-walk group CSR ) so the whole bin roster rebuilds live . the
same shelf under a different mode folds into a different CSR -- that IS the
grouping question answered again .

KEY MAP: `j/k`=cursor , `z`=cycle the item 's zone , `w`=cycle its weight
class , `f`=flip its fragile flag , `m`=cycle the BINNING MODE , `r`=reset ,
`q`=quit .

INTERACTIVE STORY: the opening shelf folds into 9 bins , the largest holding
2 ( `[D] g9 l2 x1215 k0 m0` ) ; `m` re-modes the WHOLE shelf ( mode 2 folds
into 6 bins , mode 3 into 3 -- the same items , a different CSR , a different
digest every press ) ; `z` on the cursor re-bins that item ( the largest bin
and the live checksum move ) ; `w`/`f` re-rank it inside its bin ; `j` walks
the cursor and every fold view follows .

FACTS/FUZZ: 31 facts , 0 failed . self-fuzz : arm A random shelves -- the lib
fold vs a stable-sort oracle over every mode ( group count , membership ,
checksum ) , arm B random key scripts vs the model , 1,800 checks @300 iters ,
0 fails .

---

## 4. usage_pairbay.hpp -- the shop maintenance rotation ( bipartite matching )

WHAT IT DOES: the shop floor of the OPERATIONS DECK . 8 units wear under the
clock , 6 techs of two levels staff the floor , and EVERY key re-runs the
lib matching from scratch over the live eligibility relation :
`calculate_maximum_bipartite_matching_kuhn` ( the rotation answer ) , the
`calculate_maximum_bipartite_matching` hopcroft-karp twin ( the engine
cross-check ) , `calculate_maximum_bipartite_minimum_vertex_cover` ( konig 's
on-call roster ) and `calculate_maximum_bipartite_matching_kuhn_events` ( the
per-re-pair augment stream ) so the pairs re-team live under the keys .

KEY MAP: `j/k`=unit cursor , `h/l`=tech cursor , `t`=age every unit one shift
, `s`=service the cursor unit ( wear resets ) , `d`=decommission it , `v`=
send the cursor tech on leave , `x`=engines view ( kuhn vs hopcroft-karp ) ,
`c`=cover view ( konig ) , `r`=reset , `q`=quit .

INTERACTIVE STORY: the opening rotation pairs 6 crews over wear-sum 9 ( two
units sit FREE -- 8 units , 6 techs ) ; `t` turns the clock and U2 crosses
the senior line ( wear >= 3 needs an L2 tech ) ; four `t` s leave only the
three seniors eligible and the rotation falls to 3 pairs ; `s` services U4
and the wear-sum falls to 6 ; `d` decommissions a unit -- it leaves the pool
( `-` row ) ; `v` puts T0 on leave and a crew drops ( `[D] p5 ... e1` ) ; `x`
cross-checks kuhn against hopcroft-karp ( AGREE ) ; `c` lights konig 's
must-watch on-call roster ( | cover | == | matching | live ) ; the 21 kuhn
augment events land the 6 opening pairs ; `r` restores the opening rotation .

FACTS/FUZZ: 35 facts , 0 failed ( the pinned rotation , the wear cliff , the
leave/decommission transitions , the cursor wraps , the reset , the 3
distinct-script frame pins , determinism , the 12-frame 24x80 audit , the
piped goodbye + the 5-pair HUD pin ) . self-fuzz : arm A random eligibility
matrices -- the lib kuhn + hopcroft-karp vs an exact bitmask DP oracle ( max
pairs , pairing validity , konig duality , the events stream ) , arm B random
key scripts through the real app vs the model , 2,100 checks @300 iters ,
0 fails .

DIGEST FIELD MAP: `[D] p<pairs> q<engines-agree> w<wear-sum> d<down>
e<leave> u<unit-cursor> t<tech-cursor> x<engines-view> c<cover-view>` .

WEAKNESSES ( pairbay ) : the wear bar caps at 8 glyphs ( the true count rides
the `( n )` field ) ; the events count is pinned per-trail ( >= the size , a
re-paired crew fires again -- the fact pins 21 for the opening 6 ) ; every
frame re-runs all three engines -- the pure-render price , trivial at 8x6 ;
the konig cover is not unique ( only its SIZE is pinned , the membership is
the lib 's choice ) ; the tech roster is fixed at L1/L2 ( no level editing
key ) .

---

## the verification block ( every gate below was actually run this session )

drivers live in /tmp/agent_h/ , each a plain `#include "<absolute path>.hpp"`
TU + a main , compiled with NO `-I` flags . gate TU = `run_agent_h()` + a
fresh scripted 24x80 audit + a `run_piped(app , script , 2 , capture)` pin per
project ; ODR probe = TU1 ( the four headers + the aggregate ) + TU2 ( the
aggregate only ) linked together .

```bash
GFLAGS="-std=c++2a -O3 -g -march=native -Wall -Wextra -Walloca -Wcast-align
 -Wcast-qual -Wctor-dtor-privacy -Wdeprecated-copy-dtor -Wdouble-promotion
 -Wformat-signedness -Wformat=2 -Wmismatched-tags -Wmultichar -Wnon-virtual-dtor
 -Woverloaded-virtual -Wpointer-arith -Wrange-loop-construct -Wshadow
 -Wuninitialized -Wvla -Wwrite-strings -Wsign-conversion -Wdelete-non-virtual-dtor"

# gate 1 -- each of the five headers compiled ALONE under BOTH compilers
for n in crewboard ferrydeck slotbin pairbay all ; do
  g++ $GFLAGS -c alone_$n.cpp -o alone_$n.o        # exit 0
  clang++ $GFLAGS -fconstexpr-steps=55555555 -ferror-limit=30 \
      -c alone_$n.cpp -o clang_$n.o                # exit 0
done
#   agent_h-file warnings: 0 under BOTH compilers ( after the two fixes
#   below ) ; the only gcc diagnostics are the lib pair ( verbatim below )

# gate 2 -- the FULL gate TU ( run_agent_h + per-project scripted audit +
#           run_piped pin ) under BOTH compilers , runs green , EXIT=0
g++    $GFLAGS gate.cpp -o gate_g  && ./gate_g ; echo EXIT=$?    # EXIT=0
clang++ $GFLAGS -fconstexpr-steps=55555555 -ferror-limit=30 gate.cpp -o gate_c
./gate_c ; echo EXIT=$?                                          # EXIT=0
#   crewboard: 33 facts, 0 failed     ferrydeck: 35 facts, 0 failed
#   slotbin: 31 facts, 0 failed       pairbay: 35 facts, 0 failed
#   crewboard self-fuzz: 2100 checks, 0 fails   ferrydeck self-fuzz: 2100/0
#   slotbin self-fuzz: 1800 checks, 0 fails      pairbay self-fuzz: 2100/0
#   agent_h: 4 projects ( crewboard , ferrydeck , slotbin , pairbay ) , all green
#   gate run_agent_h(): PASS (0)
#   gate crewboard: scripted 24x80 audit ... PASS (11 frames)
#   gate ferrydeck: scripted 24x80 audit ... PASS (11 frames)
#   gate slotbin: scripted 24x80 audit ... PASS (10 frames)
#   gate pairbay: scripted 24x80 audit ... PASS (11 frames)
#   gate crewboard: run_piped(app,"+acq",2) pin ... PASS (3902 bytes)
#   gate ferrydeck: run_piped(app,"j+tq",2) pin ... PASS (3902 bytes)
#   gate slotbin: run_piped(app,"jzwq",2) pin ... PASS (3902 bytes)
#   gate pairbay: run_piped(app,"vq",2) pin ... PASS (1951 bytes)
#   gate: ALL PASS      ( the gcc and the clang runs print identical PASS lines )

# gate 3 -- the two-TU ODR probe under BOTH compilers
g++    $GFLAGS -c odr_tu1.cpp -o tu1.o ; g++    $GFLAGS -c odr_tu2.cpp -o tu2.o
g++    tu1.o tu2.o -o odr_probe_g && ./odr_probe_g ; echo EXIT=$?   # EXIT=0
clang++ $GFLAGS -fconstexpr-steps=55555555 -ferror-limit=30 -c odr_tu1.cpp ...
clang++ ... -c odr_tu2.cpp ... ; clang++ tu1.o tu2.o -o odr_probe_c
./odr_probe_c ; echo EXIT=$?                                        # EXIT=0
#   link CLEAN under both ( no duplicate-symbol / ODR noise ) , both run green :
#   agent_h: 4 projects ( crewboard , ferrydeck , slotbin , pairbay ) , all green
```

the two clang-only fixes this session ( minimal , in place -- the done files
were never rewritten ) : `usage_crewboard.hpp:192` dropped the unused `&v`
lambda capture on the empty event callback , and `usage_ferrydeck.hpp:644/661`
renamed the inner `e` loop variables to `edge` / `cut_e` ( -Wshadow against
the lane-generator 's outer `e` ) . three more in-place key-map fixes : the
crewboard help line was 84 cols ( truncated at 80 , hiding `r=reset q=quit` )
and named a phantom `=` where the real tighten key is `-` ; the ferrydeck
help line had the same phantom `=` ( the real off-key is `-` ) ; the pairbay
help line was 97 cols ( truncated , hiding `c=cover r=reset q=quit` ) -- all
three now render every key inside 80 cols ( verified by dumping the rendered
row ) . all four projects re-verified green after the fixes ( facts + fuzz +
audit + piped pin + ODR under BOTH compilers ) .

warning-clean verdict : **zero warnings from any agent_h file under g++-14 AND
clang-19** with the full 22-flag set ( clang + the 2 extras ) . clang emits
nothing at all ; gcc 's only diagnostics are the lib 's own pre-existing pair
-- never fixed , recorded verbatim below .

---

## lib warnings ( verbatim , never fixed )

the byte_str format machinery 's pre-existing gcc pair ( g++ only ; clang-19
emits nothing at all ) , one instantiation per inlined format site ( 2 in the
aggregate gate build , 1 per ODR TU ) :

```
/home/z/my-project/String/mjz_lib/graph/test/graph_users/tui_inter/agent_h/../../../../../memories.hpp:339:49: warning: ‘void* memcpy(void*, const void*, size_t)’ forming offset 16 is out of the bounds [0, 16] of object ‘buf’ with type ‘std::array<char, 16>’ [-Warray-bounds=]
```

and the companion note ( the huge-header column-tracking cutoff ) :

```
/home/z/my-project/String/mjz_lib/graph/test/graph_users/tui_inter/agent_h/../../../../../byte_str/formatting/opt_formatters.hpp:101: note: ‘-Wmisleading-indentation’ is disabled from this point onwards, since column-tracking was disabled due to the size of the code/headers
```

---

## shared weaknesses / honest margins

- all four apps re-run their family kernel inside the RENDER ( the
  pure-render discipline : every key , every idle tick pays the full
  recompute ) -- correct and visible , not the incremental face .
- the 24x80 frames are monochrome ASCII ( the CSI-clean rule ) -- no colors ,
  no double-width glyphs ; the only animation is the title 's pulse rotor .
- the integer counters ( wear , clock , storm , latency , weight class ) are
  coarse demo steps -- operations legibility , not simulation .
- `run_piped` needs a fresh `tui_host_t` per ride ( the host 's stop flags
  stay set after a shutdown -- the host 's own design , untouched ) ; the
  piped capture size depends on the pump chunking ( pinned as whole-frame +
  content , not as an exact byte count ) .
- pairbay 's konig cover and the kuhn pairing are the lib 's choice among
  optima -- only their size / validity / duality are pinned , so a lib
  re-implementation could legally shift the exact roster ( the fuzz oracles
  check sizes and validity , not byte-equality of the pairing itself ) .
