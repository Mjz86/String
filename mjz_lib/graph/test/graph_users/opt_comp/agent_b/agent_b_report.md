# agent_b — THE ALGEBRA ENGINE ( the opt-comp competition seat )

theme : the algebraic / idiom-heavy fleet . the minijz front-end ( `minijz_compiler.hpp` , included as-is )
builds the CFG + the SSA def graph ; **THE OPTIMIZER IS THIS SEAT 'S OWN** — an identity-driven fleet
whose spine is the repo 's own `def_linear_analysis` sweep and whose depth is a linear-form
reassociation stack over the analysis 's own affine license . every identity is proven by the
interpreter-based differential ( the optimized program must behave EXACTLY like the original ,
same print outputs on every sample , negatives + zero included ) .

## the files

- `agent_b_common.hpp` — the engine : the rounds , the linear forms , the identity catalog ,
  the const fold , the DCE , the rebuilt program , the differential , the report printers .
- `usage_algcomp.hpp` — the gate seat : 13 pinned seats + the fleet aggregate ; `run_agent_b_comp_test()`
  ( 0 on pass ) .
- `usage_algfuzz.hpp` — the fuzz seat : random idiom-sprinkled programs ; `run_agent_b_comp_fuzz(draws, seed)` .
- `agent_b_all.hpp` — the aggregator : `run_agent_b_comp_all()` = the gate + the fuzz ( 300 draws ) .

## the pipeline ( one round , repeated to the fixpoint — the cap is 12 )

1. **the analysis sweep** : `def_linear_analysis_result_t::make` over the refined seeds — the sweep
   itself runs `update_all_copy_targets` ( the analysis 's own copy-propagation ) . the collapsed
   alias targets are then adopted ( the `copies` ledger ) .
2. **the const fold** : the gray/black walk with the interpreter 's own semantics ( the guarded
   div/mod fold to the guard 's 0 , the boolean family never short-circuits , the phis fold when
   all the non-self args agree ) .
3. **the algebraic peephole** — the identity catalog ( fires FIRST so the cheap idioms keep their
   own ledger credit ) :
4. **the linear-form reassociation** — the affine stack : for every def whose lattice word
   `is_affine()` ( the analysis 's own license — impure / select / poly words never reassociate ) ,
   compute the normal form `value = k * base + c` over the opaque bases ( the inputs , the phis ,
   the divs , the mods , the bools ) and rewrite to the canonical cheapest shape . the strict
   cost-decrease rule is the termination proof .
5. round end : the redirected defs lose their stale consts ; the loop exits when a round fires
   nothing ( `last_round_fires == 0` — the fixpoint witness ) .

then **the DCE** ( the roots : the print sites , the cond sites , EVERY input def — the
consumption order is observable — + the uninit word ) , the phi carriers , and **the rebuilt
optimized program** ( the dead assigns dropped , the live inputs as temp assigns at their home
blocks ' heads in def-id order , the surviving phis read back as their source vars , everything
else inlined ) .

## the identity catalog

the base trio 's algebraic simplification ( each with its own ledger ) :

| identity | ledger | guard |
|---|---|---|
| `x+0`, `0+x -> x` | `add_zero` | exact |
| `x-0 -> x` | `sub_zero` | exact |
| `x-x -> 0` | `sub_self` | exact |
| `x*1`, `1*x -> x` | `mul_one` | exact |
| `x*0`, `0*x -> 0` | `mul_zero` | exact ( the input consumption stays : the temps emit ) |
| `x/1 -> x` | `div_one` | exact |
| `x%1 -> 0` | `mod_one` | exact ( trunc mod : `a%1 == 0` always ) |
| `-(-x) -> x` | `neg_neg` | exact over the wrapping ring |
| `x<x=0 , x<=x=1 , x==x=1 , ...` | `cmp_self` | exact |
| `phi(a,a) -> a` | `trivial_phis` | all the non-self args resolve to ONE def |
| const fold ( all ops ) | `folds` | the interpreter 's own semantics |
| copy-prop | `copies` | the analysis 's own `update_all_copy_targets` |
| DCE | `dead_defs` / `dead_assigns` | the observable roots kept |

the theme 's deeper idioms ( the seat 's own identity ) :

| identity | ledger | the guard ( the honest note ) |
|---|---|---|
| `(x+1)+1 -> x+2` , `(x+c1)+c2 -> x+(c1+c2)` , `(x+c1)-c2 -> x+(c1-c2)` | `reassoc_add` | exact over the wrapping ring ( Z/2^64 : + - * neg reassociate exactly ) ; needs the affine license |
| `(x*c1)*c2 -> x*(c1*c2)` | `reassoc_mul` | same ring proof ; the affine license |
| `(x*c1)+c2 -> (x*c1)+c2` canonical linear form | `reassoc_lin` | same |
| `(x+1)-1 -> x` ( the residue cancels ) | `affine_collapse` | the linear form is the base itself |
| `(x-x)*c -> 0` ( the const residue ) | `affine_const` | the linear form is a pure const |
| `0-x -> -x` | `zero_sub` | exact ( the neg is the cheaper word ) |
| `x*(-1) -> -x` , `(-1)*x -> -x` | `mul_neg_one` | exact over the ring |
| `x/(-1) -> -x` | `div_neg_one` | trunc-division domain : true for every x but the INT64_MIN trap corner ( the machine 's own UB corner ) — the gates + the fuzz keep the no-overflow domain |
| `x%(-1) -> 0` | `mod_neg_one` | same domain note |
| `0/x -> 0` | `div_zero_lhs` | EXACT always ( the interpreter 's own guard : `b ? a/b : 0` — 0/x is 0 for every x incl. x=0 ) |
| `0%x -> 0` | `mod_zero_lhs` | EXACT always ( same guard ) |
| `x && 0 -> 0` | `land_zero` | exact ( both operands always eval in this IR — the consumption is structural ) |
| `x \|\| 1 -> 1` | `lor_one` | exact |
| `!(!(b)) -> b` | `double_not` | ONLY over a boolean-origin word ( the inner def is an `ev_bool` : the interpreter 's own 0/1 domain — the guard IS the proof ) |
| `x < x+c` , `x+c2 < x+c1` ( the offset comparisons ) | `cmp_offset` | the linear forms differ ONLY in the const : `lhs == rhs + delta` → the truth is delta 's sign . exact in the no-overflow domain ( the pinned + the fuzz seats keep the machine there ) |
| `x*2 -> x+x` ( the power-of-two as the repeated addition ) | `mul_pow2` | exact over the wrapping ring ( x*2 and x+x are the same doubling map mod 2^64 ) — a POLICY , off in the fleet runs ( cost-neutral in this IR ) , fired + differential-proven in its own seat |

**the rejected identities ( the honest list )** :
- `x/x -> 1` — REJECTED : x=0 reads the guard 's 0 , not 1 ( the differential catches it ) .
- `(x*c)/c -> x` — REJECTED : the wrapping multiplication can lose the bits the division would need back .
- `x/2^k -> x>>k` — REJECTED : the trunc division is NOT the shift for the negatives .
- `x&&1 -> !!x` — REJECTED : not cheaper ( the boolean normalize keeps 2 words ) .

## the measured wins ( the exact gate numbers )

the gate seat ( `run_agent_b_comp_test()` , 13 seats , **0 failures** ) :
- the fleet aggregate over 11 programs : **the defs 117 -> 59 live ( 67 dead ) , the ops 71 -> 55 ,
  28 dead assigns** , 17 folds , 4 copies , 1 phi join .
- the fleet gates : **11 programs , 11 differentials ( 66 samples , 210 prints compared ) , 0 failures** .
- the rounds to the fixpoint : 19 over 11 programs ( 19 sweeps ) — every run exits on the quiet round .
- the pinned facts : the const cascade reduces the whole program to `print(7)` ; the identity table
  ( add0 x2 , sub0 x1 , subself x1 , mul1 x2 , mul0 x1 , div1 x1 , mod1 x1 , negneg x1 , cmpself x2 ) ;
  `(x+1)+1 -> x+2 -> x+3` , `(x*2)*3 -> x*6` , `(x*6+1)-1 -> x*6` , `(x-x)*3 -> 0` , `(x+1)-1 -> x` ;
  the offset truths `x<x+1=1 , x>x+1=0 , x<=x+1=1 , x+1==x=0 , x+1!=x=1 , x+2<x+1=0` ( ledger 6 ) ;
  the double-not `!(!(x<3))` reads the boolean word itself ; the neg + guard family ledger
  ( zero-sub x3 , negneg x1 , collapse 1 , mul-neg1 1 , div-neg1 1 , mod-neg1 1 , 0/x 1 , 0%x 1 ,
  land0 1 , lor1 1 ) ; the trivial-phi join ; the copy chain ; the dead-input rule ; the loop
  seat 's phis survive ; the strength policy 's own seat ( x*2 -> x+x , the fleet default keeps it OFF ) .

the fuzz seat ( `run_agent_b_comp_fuzz(300, 0x5eedc0de)` , **0 failures** ) :
- **300 draws ( 300 compiled ) , 1200 differentials ( 4 samples each : zero + positives + negatives ) ,
  2560 print sites compared** , 0 mismatches .
- the fuzz ledger : folds 2644 , copies 30 , phi joins 15 , reassoc add 10 / mul 7 / lin 2 ,
  collapse 1 , cmp-offset 17 , double-not 17 ; **the defs 6761 -> 2239 live , the ops 3819 -> 2279** .

## how to run

any TU ( the driver-TU pattern , no -I flags , g++ 14.2 , zero warnings with
`-std=c++2a -O2 -Wall -Wextra -Wshadow` ) :

```
printf '#include "<repo>/mjz_lib/graph/test/graph_users/opt_comp/agent_b/agent_b_all.hpp"\nint main(){return mjz::graph_ns::test_ns::minijz_ns::algbr_ns::run_agent_b_comp_all();}\n' > /tmp/agent_b.cpp
g++ -std=c++2a -O2 -Wall -Wextra -Wshadow /tmp/agent_b.cpp -o /tmp/agent_b && /tmp/agent_b
```

`run_agent_b_comp_test()` — the 13 pinned seats ( 0 on pass ) .
`run_agent_b_comp_fuzz(draws, seed)` — the fuzz face ( deterministic : the fixed seed ) .
`run_agent_b_comp_all()` — both .
