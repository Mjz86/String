# agent_c_report.md -- THE VERIFICATION MONSTER ( the oc_c seat , opt_comp round )

## what I built

the seat `mjz_lib/graph/test/graph_users/opt_comp/agent_c/` :

- **monster_compiler.hpp** -- the monster optimizer + the differential seat : a full
  copy-propagation + algebraic-simplification + constant-folding + DCE pipeline over
  the minijz front-end ( `minijz_compiler.hpp` 's `compile` / `interp_t` ), driven by
  the library 's own `ssa_linear_analysis` sweep, then MY OWN monotone lattice
  const-prop, a trap-aware algebraic peephole, trivial-phi joins, pure-def CSE, a
  mark-sweep DCE with the observable-consumption root set, and the rebuilt optimized
  program ( my own emitter, the proven inline-only-leaf discipline : the surviving
  assign-leaves + phis read back as their vars , everything else inlined , the input
  temps at their home block 's head in def-id order ) .
- **monster_fuzz.hpp** -- the crown : the adversarial random-program generator x the
  differential ( `run_agent_c_fuzz ( draws , seed , rep )` ) .
- entry : `mjz::graph_ns::test_ns::minijz_ns::run_agent_c_comp_test ( )` -> 0 on pass .

## the pass pipeline ( per round , cap 16 , until fixpoint )

1. **the analysis sweep** ( the library 's `la_draft_t::make` ) over refined seeds :
   folded defs -> the const intern ( |v|+1-style nonzero encoding -- the analysis 's
   const word needs a NONZERO index , `make_const(0)` would read as impure ) ,
   redirected defs -> `value_alias ( repl )` . `update_all_copy_targets` IS the
   copy-propagation : the alias chains collapse onto their targets .
2. **MY monotone lattice const-prop** -- iterate `try_fold` to fixpoint with the
   interpreter 's EXACT semantics : the guarded div/mod folds to the guard 's 0 ,
   the phi needs arm-agreement , booleans never short-circuit . grey ( cyclic )
   defs stay unfoldable -- the honest unknown .
3. **the trap-aware algebraic peephole** : `x+0 0+x x-0 x*1 1*x x*0 0*x x-x x/1
   --x x%1->0 0%x->0 0/x->0 x%x->0` , the same-arg comparisons ( `x<x` -> 0 ,
   `x==x` -> 1 , `x!=x` -> 0 , `x<=x`/`x>=x` -> 1 ) , `0&&x -> 0` , `1||x -> 1` --
   and **THE TRAP : `x/x` is NEVER folded** ( the interpreter 's zero-guard answers
   0 at x=0 -- `x/x -> 1` would be a wrong program ) .
4. **the trivial-phi joins** : `phi ( a , a ) -> a` .
5. **the pure-def CSE dedup** : the op+args key over pure defs .
6. **the standing contract gate** : `make == make_oracle` over the FINAL seeds ( the
   eager face == the fixpoint face -- counted , 12 gates on the pinned seats , 0
   failures ) .

then the **mark-sweep DCE** ( roots : the print sites + the cond sites + EVERY input
def -- a dead input is still consumed , the consumption order is observable -- + the
uninit word ) , the **phi-carrier rule** ( a def feeding a SURVIVING phi keeps its
assign : the phi reads the VAR at runtime ; MY refinement : a FOLDED phi never reads
its var , so it needs no carriers ) , then **emit_optimized ( )** .

## the verification story

### the differential ( optimized-must-agree , at depth )

for every seat and every fuzz draw , over every sample :

- the **print count** equality ,
- the **per-site value** equality ( every print site , every ordinal ,
  `62301` site checks total ) ,
- the **input CURSOR** equality -- the optimized program must consume its inputs in
  EXACTLY the original 's order , the dead inputs included ( `12117` cursor checks ) .

sample pools : the edge pool `{ 0 , 1 , -1 , 2 , -2 , 7 , -7 , 1000000 ,
-1000000 , 3 , -3 }` + the all-zeros / all-ones / all-negatives structured samples
( the samples where the traps bite ) .

### the pinned exact facts ( 12 seats , all PASS )

| seat | the pinned fact |
| --- | --- |
| the const cascade | the whole program reduces to `print ( 7 )` ( 8 defs -> 2 live , 4 ops -> 1 ) |
| the dead input | both inputs consumed ( the temps ) , the print reads the temp -- 0 defs die |
| the x/x trap | never folded to 1 -- the x=0 sample rides the zero-guard ( 0 -> 0 ) |
| the x%x fold | `print ( 0 )` exactly ( x=0 rides the guard -- the interpreter answers 0 either way ) |
| the equal arms | the trivial-phi join ( `phi ( a , a )` ) , the print reads the temp straight |
| the unequal arms | the phi SURVIVES , the print reads the var , the carriers emit |
| the loop-carried phi | >= 2 live phis , the bounded samples agree ( const trips 1..5 -- the 100000-step cliff is a semantic hazard a fair differential never rides ) |
| the uninit read | the first print is the literal 0 ( def 0 , the uninit word ) |
| the neg chain | `- ( - ( - ( - x ) ) )` reads the temp straight |
| the same-arg cmps | `( x<x ) + ( x==x ) + ( x!=x )` is `print ( 1 )` |
| the copy chain | `a = b = c = x` collapses onto the temp |
| the deep cascade | the 11-step chain is `print ( 4 )` ( 22 defs -> 2 live , 12 ops -> 1 ) |

### the fuzz face ( the crown )

the adversarial generator assembles draws out of the 11-family TRAP CATALOG , the
draw 's first chunk on a rotating schedule ( `draw % families` -- every family is hit
in force , deterministically ) :

**dead inputs** ( the consumption order still matters ) , **loop-carried phis**
( const-bounded trips , per-iteration input consumption ) , **equal-arm joins**
( `phi ( a , a )` ) , **unequal-arm joins** ( the surviving splits ) , **deep const
cascades** , **div/mod guards** ( the 0 and 1 divisors , `x/x` , `x%x` , `0/x` ) ,
**uninit reads** ( the never-assigned ghosts `u w g k` -- read-before-def = the honest
0 ) , **same-arg comparisons** , **copy chains** , **neg chains** , **mixed pure
trees** . 6 samples per draw ( all-zeros / all-ones / all-negatives / 3 random edge
draws ) . the LCG is deterministic ( seeds pinned below ) .

**the exact gate numbers ( 0 failures everywhere ) :**

| batch | draws | seed | sample runs | count checks | site checks | cursor checks |
| --- | --- | --- | --- | --- | --- | --- |
| 1 | 1000 | 0xc0ffee | 6000 | 6000 | 30540 | 6000 |
| 2 | 600 | 0x5eed | 3600 | 3600 | 18906 | 3600 |
| 3 | 400 | 0xabcd | 2400 | 2400 | 12726 | 2400 |
| fuzz total | 2000 | -- | 12000 | 12000 | 62172 | 12000 |
| + pinned 12 seats | -- | -- | 117 | 117 | 129 | 117 |
| **total** | -- | -- | **12117** | **12117** | **62301** | **12117** |

**the trap catalog hits ( batch 1 / 2 / 3 ) :** dead inputs 589/338/222 ,
loop-carried phis 529/325/233 , equal-arm joins 521/327/228 , unequal-arm joins
535/319/211 , const cascades 570/340/218 , div/mod guards 533/347/208 , uninit
reads 551/308/227 , same-arg cmps 567/348/199 , copy chains 535/331/225 , neg chains
552/343/227 , mixed trees 572/332/208 .

## the measured wins

**the pinned seats ( aggregate ) :** 82 defs -> 42 live , 53 ops -> 37 ops ,
31 dead assigns ; the pass ledgers : 17 folds , 5 copies ( the analysis 's own ) ,
8 algebraic , 1 trivial-phi join , 1 cse ; 12 contract gates ( 0 failures ) .

**the fuzz ( aggregate over 2000 draws ) :**

| measure | before | after |
| --- | --- | --- |
| defs | 57147 | 26236 live ( 54.1 % dead ) |
| ops | 40918 | 30081 |
| dead assigns | -- | 19609 swept |

the pass ledgers : 18833 folds , 944 copies , 1827 algebraic , 301 phi joins ,
211 CSE over 4060 rounds ( avg ~2.03 rounds/program -- the fixpoint is fast ) .

## how to run

```sh
printf '#include "/ABS/mjz_lib/graph/test/graph_users/opt_comp/agent_c/monster_fuzz.hpp"\nint main(){return mjz::graph_ns::test_ns::minijz_ns::run_agent_c_comp_test();}\n' > /tmp/c.cpp
g++ -std=c++2a -O2 -Wall -Wextra -Wshadow /tmp/c.cpp -o /tmp/c && /tmp/c   # exit 0 on pass
```

( `monster_fuzz.hpp` includes `monster_compiler.hpp` includes the front-end ; zero
warnings under `-Wall -Wextra -Wshadow` , no -I flags , the absolute include rides
the 3-line driver . ) every seed , every sample , every count is deterministic -- the
same binary prints the same numbers every run .

## deviations / notes

- none to the protocol : the pipeline follows the parent `optz_compiler.hpp` 's
  proven discipline ( the seeds face , the DCE root set , the phi-carrier rule , the
  rebuild ) but the lattice const-prop , the trap-aware algebraic catalog , the CSE ,
  the folding-vs-carrier refinement , the fuzz generator and the whole verification
  harness are this seat 's own .
- the loop trips in the generator are const-bounded 1..5 : the interpreter 's
  100000-step cliff is a semantic hazard a fair differential never rides ( a
  divergent-under-the-cliff program would read as a spurious disagreement ) .
