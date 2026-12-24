# agent_b -- the LIVE COMPILER REPL round ( tui_inter )

four projects , one per graph/opt family , all on the ` mjz::graph_ns::test_ns
::tui_app_t ` contract ( ` std::function<bool(std::string &io)> step ` -- the
closure 's captures ARE the internal state ; io : the input chunk in ( possibly
empty -- idle ticks still render ) , the 24x80 frame out ; ' q ' quits ) :

| project     | family ( includes )                                            | theme                                     |
|-------------|----------------------------------------------------------------|-------------------------------------------|
| phiq        | dom_dominators + idf_frontiers + ssa_phi_placement ( predecessor ) | the live SSA phi REPL                  |
| pipeloom    | opt/schedule ( predecessor )                                   | the step-the-pipeline console             |
| spillstage  | color.hpp ( regalloc retired -- the coloring family )           | the spill-cost coloring theater           |
| rulefire    | toposort.hpp ( toposort_acyclic 's layered Kahn )               | the rule-typing automaton                 |

all four ship ` make_<name>_app ( ) ` + ` run_<name>_facts ( ) ` ( 20+ pinned
deterministic facts incl. input transitions ) + ` run_<name>_selffuzz ( iters ,
seed ) ` ( >= 1000 checks against an independent oracle ) . every frame is
`\x1b[2J\x1b[H` + 24 lines x 80 visible columns + '\n' ( 1951 bytes ) ,
CSI-clean , pure render , byte-identical across reruns .

---

## 1 -- PHIQ ( the live SSA phi REPL , dom/idf/phi placement )

the predecessor 's file , verified green again this session ( one
behavior-neutral rename by the finish-verify pass -- see the warning
audit ) . the user types ` x=a+b ` , ` if/else/fi ` , ` do/od ` into a growing
CFG ; every ENTER re-runs lib dominators + dominance frontiers + phi placement live . keys :
letters type , ENTER commits , 0x7f rubs out , ` # ` the DF overlay , ` @ `
undo , ` ! ` reset , ` q ` quits on an empty line . 34 facts , 3658 fuzz
checks ( 300 iters , seed 0x7068697131 ) , 0 fails .

## 2 -- PIPELOOM ( the pass-toggle pipeline , opt/schedule )

the predecessor 's file , one REPAIR of the fuzz oracle on arrival ( see
weaknesses ) and one behavior-neutral capture drop by the finish-verify
pass ( see the warning audit ) . nine passes sit on a dependence chain ;
keys ` 1-9 ` toggle passes , ` [ ] ` move
the cursor , ` + - ` bend latencies , ` aAmMcC ` widen resource classes , `
y ` yanks the emit->sccp feedback arc ( the SCC filter wakes ) , ` x ` cuts
the cursor pass 's deps , ` g ` flips the gantt/priorities overlay , ` r `
resets , ` q ` quits -- the lib critical-path list scheduler re-runs every
keystroke . 30 facts , 3602 fuzz checks ( 300 iters , seed 0x7069706531 ) ,
0 fails after the repair ( it failed 431-510/3584-3612 checks on every seed
before -- see below ) .

## 3 -- SPILLSTAGE ( the spill-cost coloring theater , color.hpp )

**what it does** : a live register-allocation stage . typing ` a=2..7 ` seats
vreg ` a ` on the half-open timeline ` [2,7) ` ; EVERY commit re-runs the
whole coloring stack live -- lib interference (
` build_interference_undirected_graph ` over the overlap predicate ) , lib
greedy coloring in the spill-cost order ( ` color_graph_greedy_by_order ` --
the costly vregs pick their register first ) and the lib interval scan (
` assign_locations_linear_scan ` over ` color_timeline ` ) -- the frame shows
who holds ` r0..rk ` , who spills to a slot , and the register pressure ,
refreshed per keystroke .

**key map** : ` a..z 0..9 = . ` type the line ; ENTER commits ; 0x7f rubs
out ; ` + / - ` widen/narrow the register budget 1..8 ; ` < / > ` move the
cost cursor ; ` * ` bump the cursor vreg 's spill cost ( 1..9 ) ; ` # ` flips
the overlay ( interference rows vs the spill-cost order ) ; ` @ ` undo ; ` ! `
reset ; ` q ` quits on an empty line ( else it types ) . 12 key classes ,
each with a distinct visible effect .

**interactive story** : type ` a=0..4 ` ` b=1..5 ` -- the ranges overlap ,
one interference pair , two colors . press ` - ` twice -- the palette drops to
1 and ` b ` flashes SPILL live on its stage row . now ` > ` ` * ` -- ` b ` 's
spill cost rises to 2 , the spill-cost ORDER flips , and the theater recolors
: ` b ` takes ` r0 ` , the cheap ` a ` spills instead . ` # ` shows the cost
order row ` costs: b*2 a*1 ` ; touching ranges ` [0,5) [5,8) ` share ` r0 ` (
the half-open semantics the lib documents ) .

## 4 -- RULEFIRE ( the rule-typing automaton , toposort )

**what it does** : a rule-typing automaton . typing ` a->b ` ( or ` a>b ` )
teaches the automaton that ` a ` fires only after ` b ` ; every committed rule
joins a growing production graph and EVERY commit re-runs the lib toposort
stack live -- ` calculate_acyclic_graph_topological_sort_components ` ( the
firing queue , tail-padded ` -1 ` for cycle members and everyone downstream )
and ` calculate_acyclic_graph_topological_sort_waves ` ( the parallel tiers a
dataflow machine could fire together ) .

**key map** : letters , ` - ` , ` > ` type the rule ; ENTER commits ; 0x7f
rubs out ; ` # ` flips the overlay ( fanout rows vs wave seats ) ; ` @ ` undo
; ` ! ` reset ; ` q ` quits on an empty line . 8 key classes , distinct
visible effects .

**interactive story** : teach ` a->b ` -- two letters , two waves , ` a ` fires
first . teach ` b->c ` then ` c->a ` -- the ring never quiets : the fire row
empties , the refuse row names ` a b c ` . add ` d->c ` -- ` d ` alone fires (
digest ` x3 y3 ` ) while the ring still refuses . type ` a->a ` -- the
self-feeding rule is refused outright ( ` -1 ` in the lib 's order ) . ` # `
shows each letter 's wave seat ( ` a:w1 b:w2 c:w2 ` ) ; ` @ ` drops the last
rule and the automaton re-fires on the same keystroke .

---

## the verification block ( real driver outputs )

RE-VERIFIED end to end by the finish-verify pass : every gate below was
re-run this session . every driver compiled ALONE in a /tmp TU with
ABSOLUTE includes and no -I , ` g++ -std=c++2a -O3 -g -march=native
-pthread ` ( and the clang19 line below ) , compile + run in the same
shell call .

**gate 1 -- per project** : the facts driver -> 0 ; the self-fuzz driver
( 300 iters , seed 12345 ) -> 0 fails ; a scripted-drive audit :
` tui_host_t::run_scripted ( app , script , 2 , frames ) ` on a >= 8-key
script , then every frame must be whole -- 1951 bytes = the 7-byte
`\x1b[2J\x1b[H` prefix + 24 lines x 80 visible columns + '\n' ,
CSI-complete ( every `\x1b[` start ends in m/J/H , starts == ends ) ,
the frame count == the returned step count , and two DIFFERENT scripts
must yield DIFFERENT frame bytes :

```
phiq: 34 facts, 0 failed        phiq self-fuzz: 3661 checks, 0 fails    audit ok
pipeloom: 30 facts, 0 failed    pipeloom self-fuzz: 3564 checks, 0 fails  audit ok
spillstage: 43 facts, 0 failed  spillstage self-fuzz: 11754 checks, 0 fails  audit ok
rulefire: 42 facts, 0 failed    rulefire self-fuzz: 5284 checks, 0 fails   audit ok
```

the audit scripts ( frames = steps x 1951 bytes , the two streams always
differ ) : phiq `x=a+b` `if` `fi` vs `y=c*d` `do` `od` ( 12 keys -> 14
frames each ) ; pipeloom `1][g++amc` vs `yrg2[]--3` ( 9 keys -> 11
frames ) ; spillstage `a=0..4` `b=1..5` `##` ( 16 keys -> 18 frames ) vs
`b=2..6` `>*+-` ( 11 keys -> 13 frames ) ; rulefire `a->b` `b->c` `c->a`
( 15 keys -> 17 frames ) vs `x>y` `y>z` `z>x` ( 12 keys -> 14 frames ) .

the scripted audits also ride inside both fact suites ( the 24x80 ,
CSI-clean , clear-screen prefix and frame-count pins , plus the ` run_piped
` capture pins -- all PASSed in this pass 's runs ) . arm A of each fuzzer
crosses the lib against the independent oracle ( spillstage : interference
rows , greedy colors , scan assignment , legality ; rulefire : order ,
tiers , blocked set ) ; arm B replays random key scripts app-vs-model with
a digest compare + a frame audit per script .

**gate 2 -- the aggregate** ( one TU includes agent_b_all.hpp , main
calls ` mjz::graph_ns::test_ns::run_agent_b ( ) ` -> 0 , one line per
project + the summary ) :

```
run rc=0
phiq: 34 facts, 0 failed          phiq self-fuzz: 3658 checks, 0 fails
agent_b: phiq ( ssa phi repl ) ... ok
pipeloom: 30 facts, 0 failed       pipeloom self-fuzz: 3602 checks, 0 fails
agent_b: pipeloom ( opt schedule ) ... ok
spillstage: 43 facts, 0 failed     spillstage self-fuzz: 12330 checks, 0 fails
agent_b: spillstage ( color regalloc ) ... ok
rulefire: 42 facts, 0 failed       rulefire self-fuzz: 5245 checks, 0 fails
agent_b: rulefire ( toposort ) ... ok
agent_b: 4 projects ( phiq , pipeloom , spillstage , rulefire ) , all green
```

totals : **149 facts , 0 failed ; 24835 fuzz checks , 0 fails** .

**gate 3 -- the two-TU ODR probe** ( TU1 = all four usage headers + the
aggregate , CALLS run_agent_b ; TU2 = the aggregate only , CALLS
run_agent_b ; main links the pair and ORs both ) :

```
g++     : link rc=0 ( zero multiple-definition diagnostics ) , run rc=0 , all green twice
clang19 : link rc=0 , run rc=0 , all green twice
```

**gate 4 -- the warning audit** ( TU1 under the full 24-flag set
` -Wall -Wextra -Walloca -Wcast-align -Wcast-qual -Wctor-dtor-privacy
-Wdeprecated-copy-dtor -Wdouble-promotion -Wformat-signedness -Wformat=2
-Wmismatched-tags -Wmultichar -Wnon-virtual-dtor -Woverloaded-virtual
-Wpointer-arith -Wrange-loop-construct -Wshadow -Wuninitialized -Wvla
-Wwrite-strings -Wsign-conversion -Wdelete-non-virtual-dtor ` ) :

* g++ : **zero warnings from this round 's code** ; the only warning is
  the lib 's , verbatim ( 1 copy in this TU ) :

```
memories.hpp:339:49: warning: 'void* memcpy(void*, const void*, size_t)' forming offset 16 is out of the bounds [0, 16] of object 'buf' with type 'std::array<char, 16>' [-Warray-bounds=]
```

  ( a plain ` -O3 ` build with no warning flags instead prints ` [-Wstringop-overread] `
  reading 17 bytes from a region of size 16 -- same memories.hpp:339 site . )

* clang19 ( + ` -fconstexpr-steps=55555555 -ferror-limit=30 ` ) : **zero
  warnings of any kind** . the finish-verify pass found the aggregate 's
  two clang warnings and fixed both minimally ( behavior-neutral ) :
  usage_phiq.hpp:866 the ` idf ` parameter ` defs ` renamed ` def_seeds `
  ( it shadowed phiq_model_t 's ` defs ` field , [-Wshadow] ) ;
  usage_pipeloom.hpp:220 the unused ` &st ` capture dropped from the
  resource-count lambda ( [-Wunused-lambda-capture] ) . after the fixes
  every gate re-ran green ( gate 1 phiq/pipeloom , gate 2 , gate 3 , gate 4 )
  with identical facts/fuzz numbers .

lib warnings are recorded verbatim and NEVER fixed , per the round 's rules .

---

## weaknesses ( honest )

* **pipeloom 's oracle was broken on arrival** ( the predecessor died before
  running it ) : the model 's priority walk ran root-down with inverted
  waiter bookkeeping -- every priority stayed 0 and the model picked by id --
  and the legality oracle flagged BLOCKED deps as violations , so the fuzz
  failed 431-510 checks on EVERY seed ( 0 , 1 , 0xdeadbeef ) while its facts
  stayed green . fixed to mirror the lib 's documented leaf-up semantics (
  ` priority[node] = max(priority[waiters)) + latency ` , waiters-first
  wave ) and to skip unscheduled deps in the legality probe ; 0 fails on
  every seed since . the facts and the app transitions are untouched .
* **spillstage** : the bench-full guard is dead through ` commit ` ( once all
  26 letters seat , every legal lhs is an existing vreg -- re-seating moves
  instead of adding ) ; it stays as a defensive cap only . the digest pins no
  per-vreg scan fold , so scan locations are fuzz-crossed ( arm A ) but not
  digest-pinned . the lib interference build is O ( N^2 ) by construction --
  fine at 26 vregs , not a face for big benches . ` @ ` rebuilds the whole
  bench ( no incremental update ) . the stage is text rows , not a gantt
  strip . and ` assign_locations_linear_scan ` is a misnomer in the lib ( it
  is interval coloring -- ALGO.md 's own note ) , so the theater 's " scan "
  row is honest only with that footnote .
* **rulefire** : toposort-only -- the ` -1 ` tail cannot tell a cycle MEMBER
  from a downstream VICTIM ( the scc family would ; adding it would leave the
  toposort family claim ) . the fanout/seat overlay rows truncate at ~70
  columns . the 32-arc arena flashes big rule sets instead of growing .
  ` @ ` replays every rule ( O ( N^2 ) worst case ) . the oracle
  reimplements the same layered-Kahn SEMANTICS with its own structures -- it
  would not catch a lib bug shared by every textbook layered Kahn .
* **phiq** : the predecessor 's file except one behavior-neutral rename
  this session ( the finish-verify pass : the ` idf ` parameter ` defs ` ->
  ` def_seeds ` -- the clang -Wshadow finding is gone ) ; the O ( N^2 )
  brute oracle stays by design .

## files

```
usage_phiq.hpp        ( predecessor ; one param rename this session )
usage_pipeloom.hpp     ( predecessor ; oracle repaired + one capture dropped )
usage_spillstage.hpp   ( new -- color family )
usage_rulefire.hpp     ( new -- toposort family )
agent_b_all.hpp        ( new -- run_agent_b ( ) ORs the four )
agent_b_report.md      ( this file )
```
