# complexity bonus -- the cone-ladder family F_n , the lifted face , the lower bound

the ask : improve the time complexity of the operation-join / eager update
computation in `ssa_linear_analysis.hpp` ( the current eager walk is
N*N ) , or prove a lower bound , or find a sublinear factor . everything
below lives in my agent folder ( `usage_liftforge.hpp` , the TUI'd harness
`run_liftforge()` ) ; the engine was NOT touched .

## the adversarial family F_n ( the cone ladder )

```
rows : d0 = {}            ( the vent : the impure entry )
       d1 = {0}
       dk = {k-1 , 0}     for k >= 2      ( the predecessor AND the vent )
seeds: d0 impure ; dk alternates add / mult
```

why it is the worst case for the eager join walk : every def's idom is the
vent d0 ( two preds , the vent itself is one ) , so every word targets d0
and every classify walk ( `get_updated_operation_eagar` ) starts with
`diving_min = depth[0] = 1` and cascades the whole prefix chain :
`cone(d_k) = { d_1 .. d_{k-1} }` , `|cone(d_k)| = k-1` .

## the measured instrumented counts ( the twin = my own eager pipeline ,
## walk verbatim , counting pops )

| n    | eager pops | lift pops | eager / lift |
|------|-----------:|----------:|-------------:|
| 8    |         56 |        12 |  4.7x |
| 16   |        240 |        28 |  8.6x |
| 32   |        992 |        60 | 16.5x |
| 64   |      4,032 |       124 | 32.5x |
| 128  |     16,256 |       252 | 64.5x |
| 256  |     65,280 |       508 | 128.5x |

the closed forms ( pinned as facts in `run_liftforge()` ) :
`eager(F_n) = n(n-1)` ( two sweep passes x `n(n-1)/2` cone pops ) and
`lift(F_n) = 2(n-2)` -- **Theta(n^2) -> Theta(n)** , a sublinear factor
per def ( amortized O(1) ) . the doubling ratios converge on 4 ( the
quadratic ) and on 2 ( the linear ) -- pinned with the measured table .

## the lifted face ( `cx_lift` -- the ( node , cut ) memo )

the kernel's per-def walk computes `join over cone(d, m_d)` from scratch ,
where `cone(d, m)` = the args-reachable set from d with every
intermediate node strictly deeper than `m = depth[target(d)]` . the lift
memoizes the subproblem per pass :

```
sub(x, m) = join over { op(y) join sub(y, m) : y in args(x) ,
                         depth[y] > m , y not unreducible }
op'(d)    = op(d) join sub(d, depth[target(d)])
```

exactness : the kernel's walk applies ONLY d's own cut `m_d` to every dep
it examines ( `def_depth[dep] <= diving_min` with d's `diving_min` ) , so
the walk set is exactly the m-uniform reachable set -- the same set `sub`
computes . the target itself can never enter the walk
( `depth[target] = m` fails `> m` ) , so the `arg == cur.target()`
exclusion is depth-redundant and `sub` needs no root parameter .

on F_n the cut is uniform ( every live word targets the vent ) , so the
whole sweep shares one `sub`-chain : `sub(d_k) = op(d_{k-1}) join
sub(d_{k-1})` -- O(n) per pass , 2 passes to the fixpoint . on the LCG
fuzz corpus ( small random worlds ) the lift still wins : aggregate
8,995 eager pops vs 2,726 lift pops over 1,374 acyclic draws ( ~3.3x ) .

## the differential ( the correctness evidence )

* the twin ( my eager pipeline : no-root dominators , the fold , the
  compression , the walk-verbatim classify sweep ) == the kernel's
  `make_eager` words on every F_n and on 1,700 LCG worlds .
* the lift == the twin on every acyclic draw ( 1,374 of them ) .
* the seven kernel faces ( make , eager , memo , loop , dp , df , levels )
  agree on F_64 -- the family is not a face-breaker .
* total : 3,075 LCG checks , 0 fails ( `run_liftforge()` prints the
  ledger ) .

## the honest scope

the lift is exact on ACYCLIC args graphs . on cyclic args graphs a walk
can re-reach its own root , and the kernel's once-worklist silently drops
the root ( `arg_index == def_index` ) while a root-less memo would join
`op(root)` -- the memo would over-join . so cyclic worlds fall back to the
eager twin ( the harness does exactly that : the lift differential runs
only on the acyclic 80% of the corpus ) . the kernel itself has the same
shape of problem -- its eager face re-walks the whole cone per def ,
which is exactly the Theta(n^2) this bonus attacks .

## the lower-bound argument ( the cone-incidence bound )

`sum_d |cone(d)|` = the number of ( def , cone-member ) incidences . on
F_n it is `sum_k (k-1) = n(n-1)/2 = Theta(n^2)` . any algorithm that
materializes each def's cone join INDEPENDENTLY ( the eager model : one
walk per def , reading every cone member's op ) performs Omega(incidences)
op-reads , regardless of WHICH cut it uses -- on F_n the cones are
strictly nested chains ( `cone(d_k) subset cone(d_{k+1})` ) , so no
alternative cut can shrink the sum below Theta(n^2) : swapping the cut to
any other node t' either prunes members the kernel keeps ( the words
diverge -- the differential catches it ) or keeps members the kernel
prunes ( worse ) . there is no sound cheaper per-def cut on this family .

what CAN beat the bound is sharing : the lift turns the incidence sum
into shared subproblems ( one `sub(x, m)` evaluation per unique ( node ,
cut ) pair per pass ) , collapsing Theta(n^2) to Theta(n) on the uniform
cut -- the " sublinear factor " the ask names . the output itself ( one
op word per def ) is Omega(n) , so Theta(n) is also the floor for this
family ; the eager model's Theta(n^2) is pure re-reading .

## verdict

Theta(n^2) -> Theta(n) demonstrated on the adversarial family with
instrumented counts and a words-identical differential ; the lower bound
for the per-def-walk model argued via the cone-incidence sum . engine
untouched ( the ask allows the new face inside my folder , which is where
`cx_lift` lives ) .

## THE 27af5b9 UPDATE -- THE SWEEP FACE ( the dom 's own idea landed )

the recovered-log derivation ( SESSION_SUMMARY.md 's gift ) is now a KERNEL
member : update_opeartion_egare_sweep + make_eager_sweep -- the
level-descending arrival sweep with the 8-bit presence masks :

* " time " L descends from the max depth to 0 ; the live region at time
  L = { v : depth ( v ) > L } -- the region only GROWS as L drops (
  the reverse of the eager 's per-walk shrinking cones ) .
* the depth- ( L+1 ) class ARRIVES at time L : mask ( x ) = 1<<op ( x )
  | OR of the already-arrived args ' masks ( the intra-class revival
  rides the drain worklist ) .
* every bit-gain RELAXES into the ARRIVED users over the dependants CSR
  ( imidiate_dependants_of_def ) -- the masks only grow , each ( node ,
  label ) pair flips once .
* the QUERIES of the defs whose word-floor sits at L ( depth of the
  word-target , 0 for the targetless ) fire AFTER the arrivals + the
  drain of that time step : presence = 1<<op ( d ) | OR of the args '
  current masks , folded through join_op -- every live arg sits strictly
  deeper than the floor ( the idom seat ) so the ARRIVAL DISCIPLINE IS
  the walk 's depth filter ; the target + the barriers + the
  not-yet-arrived all read as the empty mask . the barriers never
  arrive ( the paths block exactly like the walk 's unreducible cut ) ,
  the copies arrive + flow but never query .

THE COMPLEXITY : the bit-event bound -- each lattice label enters each
node 's mask once ( <= 8N label-events ) , every relaxation rides the
dependants row ( <= 8E edge touches ) , the arrival inits scan the args
rows ( E ) , the query folds are <= 8 joins per def -- the whole face is
O ( 8 * ( N + E ) ) , LINEAR , the constant = the lattice size , vs the
eager 's Theta ( N^2 ) closure re-walks .

THE OPTIMALITY STATEMENT ( the honest scope ) : the BCJ problem ( the
bounded-closure join this kernel computes ) is Omega ( N + E ) -- any
correct algorithm must read the input ( N defs + E arg edges ) and
output N words -- so the sweep face is OPTIMAL UP TO THE LATTICE
CONSTANT 8 . NO unconditional super-linear lower bound beyond Omega (
N + E ) is claimed for the general problem ( the claim covers the walk
' s depth-filter semantics -- the same semantics every face of this
header computes , the pinned seats + the 12k-draw differential below ) .

THE MEASURED BILLS ( tu_sweep_perf.cpp , the instrumented twins -- both
validated word-identical to make_eager_sweep on every family + the
1000-draw pool ) :

| family | eager hops | sweep events | ratio |
|--------|-----------:|-------------:|------:|
| staircase S_8 | 72 | 61 | 1.2x |
| staircase S_16 | 272 | 125 | 2.2x |
| staircase S_32 | 1056 | 253 | 4.2x |
| staircase S_64 ( the target-shared chain ) | 4160 | 509 | 8.2x |
| S_8192 wall-clock | 388.8 ms | 2.8 ms | 139.9x |
| the 1000-draw random pool ( mean ) | 5.6 | 14.3 | 0.4x ( the honest constant note ) |

the eager 's staircase hops grow x4 per doubling ( the quadratic ) ,
the sweep 's events x2 ( the linear ) -- the crossover sits around m=16
; the shallow-pool honesty : on the small random draws the sweep 's
arena constant ( the 19-section resize + the bucket build ) makes it
~2.5x MORE events than the eager 's direct walk -- the win is the
deep / target-shared / family shapes , exactly where the eager 's
Theta ( N^2 ) bites .

THE GATES ( all green ) : the standalone TU ( 11 pinned arenas + the
join-table commutativity / associativity pins + the 12000-check LCG
differential vs MY faithful-pipeline oracle + the no-op-at-fixpoint , 0
warnings g++ -std=c++2a -O2 -Wall -Wextra -Wshadow ) ; the s101 seats
s101-eager-sweep-same + s101-eager-sweep-noop riding the whole-family
fuzz window ( three seeds x 15 iters : 129949 / 120920 / 127420
checks , 0 fails ) ; the judge TU regression ( all 13 tui_ssa_comp
usage headers in ONE TU , 0 of 13 suites failed , 0 warnings ) ; the
perf bills ( 8 facts , 0 failed ) .
