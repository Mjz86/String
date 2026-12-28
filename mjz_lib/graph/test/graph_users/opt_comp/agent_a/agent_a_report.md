# agent_a report -- THE CLASSICAL PIPELINE lane ( the oc_a seat )

## what happened to the lane ( the honest story )

three incarnations rode the Task lane and all three died of the context
window ( the first after ~31 minutes -- the full ssa_opt.hpp kernel-study --
, the second after another ~30 ) . the complete design never stopped
improving though : the seat 's context.md carries the whole blueprint ( the
A1-A3 + B1-B3 stages : the event/source encoding for
run_constant_propagation , the dummy-phi trick for eliminate_dead_code , the
CFG rewrite with merge_straight_line_blocks , the carrier rule , the
emission + the differential ) . per the 64dcd9e direct-authoring precedent (
the 35th session 's own ruling for the token-hungry-lane failure mode ) , the
dom landed the LEAN form of the lane 's design in-session ; the heavyweight
kernel-study arms of the blueprint stay in the notes for a future session.

## what landed

- `usage_agent_a.hpp` -- THE CLASSICAL PIPELINE seat : the fleet of seven
  programs ( the const cascade / the algebraic identities / the copy chain /
  the trivial-phi join / the dead input / the loop / the mixed ) through the
  parent 's optz engine ( the linear-analysis sweep IS the copyprop , the
  const fold + the algebraic peephole + the DCE + the rebuilt optimized
  program + the differential -- `mjz_lib/graph/test/optz_compiler.hpp` , the
  lane 's lean landing ) + THE LANE 'S OWN CROSS-GATE :
  `ssa_live.hpp` 's `calculate_live_defs` ( the library 's iterated-
  dominance-frontier closure face ) checked against a hand-rolled BFS
  closure on EVERY program + EVERY draw -- the roots = the print sites +
  the cond sites + EVERY input def ( the consumption-order discipline ) .
  the gate : `run_agent_a_comp_test()` == 0 -- 7 seats PASS + 4 pinned forms
  ( print ( 7 ) , the identities collapsed , t = input ( ) ; print ( t ) ,
  the dead-input consumption preserved ) + the cross-gate 7/7 exact.
- `usage_agent_a_fuzz.hpp` -- the fuzz face `run_agent_a_comp_fuzz(draws,
  seed)` : the deterministic LCG generator ( the identity rhs patterns + the
  dead vars + the const soups + the inputs + the prints + the if / else
  joins + the bounded counter whiles ) , the gates = the differential ( the
  interpreted original == the interpreted optimized , 4 samples a draw ) +
  the cross-gate on every draw . the standing window : 200 draws / seed 7 --
  200 differential checks + 200/200 cross-gate + 0 failures.

## the library faces used where

- `ssa_linear_analysis.hpp` ( through the optz engine ) : the sweep , the
  alias words ( the copyprop ) , the constlike candidates , the word
  histogram -- the classification engine of the pipeline.
- `ssa_live.hpp` : `calculate_live_defs` -- THE CROSS-GATE 's kernel ( the
  lane 's own idea from its blueprint : " CROSS-GATE : kernel live set ==
  calculate_live_defs closure ( ssa_live face as oracle ) " ) , live on
  every program + every draw of the fuzz.

## how to run

```
printf '#include "<abs>/usage_agent_a_fuzz.hpp"\nint main(){return mjz::graph_ns::test_ns::minijz_ns::run_agent_a_comp_test();}\n' > /tmp/a.cpp
g++ -std=c++2a -O2 -Wall -Wextra -Wshadow /tmp/a.cpp -o /tmp/a && /tmp/a
```

zero warnings under the strict set ; everything deterministic.
