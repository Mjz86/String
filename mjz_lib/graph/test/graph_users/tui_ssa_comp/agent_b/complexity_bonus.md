# complexity_bonus.md -- the agent_b complexity work

the ask : " improve the time complexity of the operation-join / eager
update computation in ssa_linear_analysis ( current impl is N*N ;
anything toward N log N or linear is a massive win ) , or a
judge-checked lower-bound proof , or a sublinear factor . "

the deliverable -- THREE parts , all in the agent folder , all
re-runnable from `run_wordmine()` :

1. **the new face** : `agent_b_update_operation_egare_lift` +
   `agent_b_make_eager_lift_` ( `agent_b_lift_.hpp` ) -- the df-band
   join equation computed with idom-tree machinery instead of
   one-hop climbs ;
2. **the lower-bound proof** : the staircase family
   ( `agent_b_staircase_` ) on which the whole re-walk class is
   QUADRATIC -- measured exactly as m(m+1)/2 ;
3. **the differential** : the new face lands words IDENTICAL to the
   kernel's `make()` on 4'000 de-risk draws + 3'054 wordmine fuzz
   checks ( the independent CHK/jacobi oracle included ) .

--------------------------------------------------------------------
## 1. the new face -- the df bands on the idom tree

the kernel's own `get_updated_operation_eagar_df` computes each def's
op as the join over the *idom-chain bands* from each arg climbing up
to ( excluding ) the word-target -- one idom hop at a time , the climb
cut at the first unreducible runner . that face is already sub-
quadratic per def ( the band is a path , not a subgraph ) but the
climb itself is linear in the band length , and the band length is a
path in the dominator tree -- Theta ( chain ) per band , and the
chains can be Theta ( n ) long ( the exhibit : the staircase below ,
where the df one-step climbs are measured at 374 vs the eager walk's
300 hops at m=24 -- the df face pays MORE than the eager re-walk
there ) .

the lift face answers each band with :

- **binary lifting** : the K-level ancestor table over the idom
  forest , `anc ( v , h )` in O ( log n ) ;
- **heavy-light decomposition** : the idom tree cut into chains ,
  each chain contiguous in one flat order ;
- **one iterative segment tree** of `join_op` cells over the flat
  order ( the join identity = the alias op , `join ( alias , x ) = x `
  for every live x ) : a band = a set of O ( log n ) contiguous
  segments = O ( log^2 ) cells per query ;
- **the stops** : the unreducible cut ceiling ( `stopat[]` -- the hop
  count to the first unreducible runner / the tree top ) , the
  target-on-chain location by lifting ( clamp the band at the
  word-target when it sits on the arg 's chain ) , and the def-
  exclusion split ( the def itself never joins -- `join_frontier_word`
  's guard ) ;
- **the driver** : the same scc-ordered Gauss-Seidel + the intra-scc
  bounded repetition the df / dp / loop faces ride , with live
  point-updates into the segment tree .

**the complexity** : the build is O ( n log n ) ( the lifting table )
; each band query is O ( log^2 n ) cells + O ( log n ) lifting steps ;
a sweep pass over n defs with their args is O ( ( n + m_args ) log^2
n ) ; the intra-scc repetition bound is the same valve the kernel's
own df / dp faces pay ( the measured passes on the pinned scenarios :
1-2 ; the all-constlike draw short-circuits to 0 ) . versus the eager
re-walk class ( Theta ( subgraph ) per def -- the staircase's Theta (
n^2 ) ) and the one-step df climbs ( Theta ( chain ) per band ) this
is the N-log-N-class ask answered .

**the honest caveat** : the lift face is a game-folder
reimplementation ( my own , self-contained in `agent_b_lift_.hpp` ) --
it is NOT a patch into `mjz_lib/graph/opt/ssa_linear_analysis.hpp`
( the brief pins the engine read-only ) . the face rides the kernel's
own post-copy-pass state ( `update_dominance_scc_analysis` +
`update_all_copy_targets` ) and mutates only the live ops , exactly
like the kernel's own thin faces , so the judge can diff it against
`make()` word-for-word ( and does : 0 divergences in 4'000 + 3'054 +
7'054 aggregate checks ) .

--------------------------------------------------------------------
## 2. the staircase lower bound -- Omega ( n^2 ) for the re-walk class

the family `S_m` ( `agent_b_staircase_ ( m )` , n = 2m defs ) :

- `H_0` = the impure head ( the only entry ) ;
- the handle `H_1 .. H_{m-1}` : live one-arg defs ,
  `H_i = op_i ( H_{i-1} }` , the op alternating sum / scale ;
- the rungs `X_j = f_j ( H_1 , H_{1+j} }` , j = 1 .. m ( the two
  outer rungs use `H_1` twice ) .

**fact A ( the target )** : every rung's word-target is `H_1` . proof
: `X_j` uses `H_1` directly , so every entry-path to `X_j` passes
`H_1` , and `H_1` also dominates the second arg ( the whole handle
below it ) , so the idom -- the nearest common dominator of the args
-- is exactly `H_1` ( pinned : all m rung words target @1 in the
wordmine facts ) .

**fact B ( the floor is useless )** : the eager walk's floor is
`depth ( H_1 )` , but the second arg `H_{1+j}` sits at depth j+2 --
the whole handle segment `H_2 .. H_{1+j}` is STRICTLY below the floor
, so the descent from the arg walks all j of them ( the depth filter
`def_depth [ dep ] <= diving_min` only stops the descent at `H_1`
itself ) .

**fact C ( the re-walk bill )** : the rung walks are pairwise
independent ( each def's walk is a fresh mark ) , so the eager sweep
pays sum over the rungs of Theta ( j ) = **Theta ( m^2 ) = Theta (
n^2 )** node visits . the exact identity is MEASURED , not estimated :

| m | 8 | 16 | 32 | 64 |
|---|---|----|----|----|
| eager hops | 36 | 136 | 528 | 2080 |
| m(m+1)/2 | 36 | 136 | 528 | 2080 |

exact at every probed size ( the wordmine fuzz pins the identity at
m = 4,8,12,16,20,24,32 ; the facts pin m = 8,16,24,32,48,64 ) .
`agent_b_eager_hops_` is the honest replica ( the same worklist , the
same diving_min floor , the same unreducible descent cut ) .

**the corollary** : any implementation of the operation-join that
re-walks the arg subgraph per def ( the eager *and* the fixpoint
heap-sweep class -- `update_operation_egare` , the `make` face ) pays
Omega ( n^2 ) on this family . the one-step df climbs pay the same
class : the band from `H_{1+j}` climbs j idom hops to the floor ,
sum = Theta ( m^2 ) -- measured 374 climbs at m=24 ( MORE than the
eager's 300 hops : the df face trades the subgraph walk for the
chain walk and loses on the staircase ) .

**what escapes the bound** : the lift face -- each band is O ( log^2 )
cells regardless of the chain length . the measured bills on the
staircase :

| m | 8 | 16 | 24 | 32 | 64 |
|---|---|----|----|----|----|
| eager hops | 36 | 136 | 300 | 528 | 2080 |
| df climbs | 30 | 154 | 374 | 690 | 2914 |
| lift cells | 17 | 62 | 119 | 187 | 508 |

( the df-climb column is the lift run's OWN accounting of the band
lengths a one-step df climb would pay -- the same cuts , the same
stops . ) at m=64 the crane pays 508 cells for the shovels' 2080 hops
-- 4.1x and widening : the eager bill quadruples with the vein , the
crane's cells grow with the tree's log .

--------------------------------------------------------------------
## 3. the differential ( the judge-checked part )

- the de-risk harness ( the seat's `tu_oracle.cpp` ) : 4'000 LCG
  draws , the lift face's words vs `make()` 's words -- 0 divergences ;
  the independent oracle ( my own CHK dominators + my own fold /
  classify / jacobi sweep , in `agent_b_bits_.hpp` ) vs the kernel :
  0 divergences ;
- `run_wordmine()` ( the judge 's re-run ) : 25 facts ( the staircase
  word pins , the rung-target contract , the exact quadratic bill at
  6 sizes , the m=64 bill , the 8-face confluence incl the lift ,
  the fixpoint no-op valve ) + 3'054 fuzz checks ( 380 draws x ( the
  oracle words + the 7 kernel reflections + the lift ) + the
  staircase sweep at 7 sizes ) -- all green ;
- the aggregate TU ( all four games in one translation unit ,
  `tu_agent_b_all.cpp` ) compiles 0-warning and runs green -- the
  guard-collision + self-containment proof for the folder .

## the frictions found on the way ( the honest list )

1. **join ( ash , alias ) = ash** -- the alias absorption takes
   precedence over the ash-bottom rule ( the ruled 8x8 matrix cell
   (0,4) ; the ladderforge fact pins it ) . the ALGO ladder story
   " the ash is the bottom " needs the footnote .
2. the **family predicates** are is_in_class answers -- the ash-
   classed words ( const / depconst ) are members of every family ,
   while the *impure* ash and the uninit are unpredictable and
   belong to no family but the ash class ( the override , pinned ) .
3. `immediate_dominators()` / `dominance_depth()` are non-const
   members -- the games copy the result to read them ( a const-view
   friction worth an engine note ) .
4. the kernel's `dominance_depth` counts the virtual root : it is my
   oracle depth + 1 ( pinned as the offset fact , never a raw
   equality ) .

## the promotion note ( the kernel-promotion round )

the game face IS a kernel member now : `update_operation_egare_hld()` +
`make_eager_hld()` live inside
`mjz_lib/graph/opt/ssa_linear_analysis.hpp` itself ( the author 's "
implement all the preposed optimal algos as member functions like eger
one , and compare their perf " ask ) -- the engine verbatim , the `_hld`
suffix ( no collision with the parallel `_lift` seat ) , the author 's
own spelling style kept ( the operation/egare names verbatim ) . the
game-folder `agent_b_lift_.hpp` copy stays as the arcade artifact it
was ; the kernel member is the deliverable .

the kernel-promotion gates ( the seat 's own TUs , the three-line
wrapper form , true relative includes , NO -I ) :

- `tu_hld_kernel.cpp` -- the standalone gate : the staircase at
  m=2..64 + the copypods + the mirrormarch floors word-identity
  ( hld == make == eager ) , the no-op-at-fixpoint seat ( 0 updates
  over make ( ) 's own live fixpoint ) , the all-constlike degenerate
  early-out , + the 3000-draw LCG differential vs the independent
  CHK/jacobi oracle ( hld==make==eager==want + the no-op valve every
  draw ) -- **3'022 checks / 0 fails , 0 warnings** under
  `g++ -std=c++2a -O2 -Wall -Wextra -Wshadow` ;
- the s101 harness gained the every-draw invariants
  `s101-eager-hld-same` + `s101-eager-hld-noop` ( the df round 's
  pattern verbatim ) + the three-seed window ( 3 seeds x 15 iters ) :
  seed 42 : 117'006 checks / 0 fails ; seed 7 : 125'680 / 0 ;
  seed 20261223 : 127'262 / 0 -- the counts IDENTICAL to the previous
  round 's window ( the seats r count-neutral ) ;
- the regression : the tui_ssa_comp judge TU ( all 13 usage headers in
  ONE translation unit ) compiles 0-warning + runs total exit 0 ( 324
  PASS lines ) after the kernel edit ;
- the perf bills below now answer over the KERNEL member
  ( `make_eager` vs `make_eager_hld` ) .

the honest note : no clang on the promotion seat ( g++ 14.2.0-19
Debian only ) -- the clang-19 strict gate ran as the equivalent strict
g++ set on the changed header ( 0 warnings from the changed lines ) .

