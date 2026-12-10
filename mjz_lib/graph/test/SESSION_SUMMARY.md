# the session summary ( fix branch , 2026-12-10 , the re-take round + the minijzc integration )

## the ask

" analize fuzz test and document the new impl , also use the newly
added + operator for edge_ids given to callbacks and fix errors ,
afterwards integerate the new fix branch into minijzc replacing
old " -- the standing protocol ( upstream loop at open / per
commit / at close , commit , summary + continue files , the zip
with .git , one last loop check ) riding along .

## where the round stood at open

- upstream at open : origin/fix @ 883c987 -- a "." commit , NOT
  empty : the author 's re-take of the callback family -- the
  unary `+` on the four edge-id types ( csr.hpp ) , the
  dominance-interval `node_entry` / `node_exit` callbacks + the
  depth variant ( search.hpp ) , the callbacked iterated-DF kernel
  ( idf.hpp ) , and the phi-block family rewritten over it
  ( ssa.hpp ) . per the empty-commit rule the diff WAS the brief .
- THE RE-TAKE BROKE THE BUILD IN FOUR SPOTS ( the round-nine /
  round-ten lessons , now five for five ) : the `returh` typos x4
  ( csr.hpp 's new operator+ bodies ) , the `alculate` calls x2 (
  the two wrapper faces forwarding to the kernel ) , the depth
  wrapper 's lambda missing its `&` capture . battery 12/0 on his
  tree after the three one-line fixes .

## what shipped ( the re-take round )

- THE ERROR FIXES : `returh` -> `return` ( x4 ) , `alculate` ->
  `calculate` ( x2 ) , the `[&]` capture . the requires-clause
  spelling the author used ( `noexcept requires requires(...)` )
  parses fine -- isolated-probe tested before touching it , no
  fix needed .
- THE + SWEEP ( the user 's ask ) : every edge-id LVALUE handed to
  a callback now spells `+id` -- the prvalue-copy idiom the scalar
  sites already carried ( `+node` , `+depth` ) extended to the id
  sites so a forwarding callback can never capture a reference
  into the walk 's locals . 12 files , 99 lines : search ( the
  BFS / DFS edge classes + the unreducibles pair + the structured
  wrapper 's forwarders ) , sequence ( the kahn family 's eight
  event fires ) , layout , ssa ( edge_class ) , distances ,
  dijkstra ( the drop / select / stale / hit probes and fires ) ,
  mst ( the three prim faces + their probes ) , ssa_destruct (
  the emit / split / node-mapping contracts ) , ssa_opt , csr (
  the remap / compress / named-edges contracts ) , opt/shape ,
  and the callbacked idf 's own firing . prvalue sites ( braced
  ids , `.with_weight()` chains ) left alone .
- THE S76 FUZZ ROUND ( the new impl 's first coverage ) :
  - s76a the callbacked IDF vs the old canonical engine : the
    stream is a permutation of the sorted row , the emission
    indices a bijection onto [0,count) , the zero-out contract (
    the buffer all-zero on return ) AND the cross-row reuse ( a
    second def set on the same un-re-zeroed buffer answers right
    -- the contract for_each_phi_block_of_var rides ) . junk defs
    + the -1 odd ride the enqueue guard like s46e .
  - s76b the phi-block family : the new singular stream vs the old
    plural engine 's per-row spans ( pair sets + the total ) ,
    calculate_blocks_of_phis vs the plural-built CSR ( rows as
    sets -- the in-row order changed , discovery replaced sorted ;
    nodes_index + row count stable ) .
  - s76c the interval callbacks vs an independent row-order DFS :
    same arrays , entry timer == begin[node] and exit timer ==
    end[node] ( the callbacks receive the values that land in the
    arrays ) , 2n events ( every node entered + exited exactly
    once ) , the stack discipline , the depth == 1 + the idom
    chain ( 0 for the -1 singles -- the " zero = unreachable "
    reading , kept as delivered ) , the depth variant 's row ,
    the plain 5-param wrapper , determinism on re-run .
  - s76d the unary + on the four id types : the same type (
    decltype static_asserts ) , equality , and the copy
    independence ( a scribbled +copy never touches the original ) .
  - THE S76C LESSON : the reference 's walk roots must be the
    kernel 's OWN filter ( idom == self || idom == -1 ) -- the
    first draft walked every node as its own root and mis-pinned
    both the intervals and the depths until the standalone probe
    ( the OOM-safe focused-TU pattern ) showed the kernel right .
- THE MINIJZC INTEGRATION ( the third ask ) : the vendored clone
  replaced with the new fix tree ( .git carried -- the clone rides
  5 commits ahead of origin ) , and the CONSUMER PORTS the new
  graph API demands : resolve_parallel_copies / calculate_edge_splits
  / destroy_ssa now speak the edge-id faces ( destruct.hpp 's
  adapter callbacks re-shaped : the bi-edge id 's pred_index
  where the old scalars rode ) , the route plan 's flat born-site
  pair ( taildup 's rplan + the fuzz replica re-faced
  STRUCTURALLY -- the s74 token discipline , the born ids number
  differently between the engines ) , run_dom_scoped_table 's
  sites-free face + the may_kill noexcept contracts ,
  calculate_live_params ' version_v , for_each_exit_edge 's
  edge-id callback + version_v , the BFS / DFS dummy callbacks ,
  unit_tests.cpp 's eight sites . the hand-rolled build/Makefile
  ( -j1 , -DMJZ_MULTI_CPP , the no-header-deps touch discipline ,
  the header-only unit-tests TU ) . gates : units 6507/0 ,
  selftest 208/0 , --fuzz 100/300/random-cfg 0 mismatches ,
  --fuzz-kernels 25000 clean , THE STRONG NATIVE WINDOW (
  --fuzz=100 --fuzz-from=601 --fuzz-native=100 --fuzz-cfg=random )
  0 failures , stress ALL PASS , demo 206/0 .
- THE INVERSE.HPP HALF-PORT ( found BY the integration -- the
  payoff of porting consumers ) : inv_forest_fill_ fires the
  2-arg edge-id place while 12 of its own riders still took the
  stale 3-arg (rindex, node, edge_index) spelling -- templated
  code the String battery never instantiates , minijzc does .
  all 12 riders re-faced , the ALGO entry updated . a REAL bug
  class the author 's re-takes now carry three examples of (
  s54 's dcount , the idf/ssa re-take 's returh/alculate , this
  one -- the display-eaten half-ports ).

## the verification

- battery : 12 suites , 0 failed . fuzz : 200 iters 1375811
  checks 0 fails ( time seed ) + fresh 200 iters 1382458 checks
  0 fails ( seed 916310284755 ) + div magic ~4.7M checks / 0
  fails each . strict face ( -O2 -fsyntax-only , -Wall -Wextra
  -Wsign-conversion -Wcast-qual -Wshadow -Wcast-align ) : clean .
  ALGO.md re-faced per change ( the callbacked idf , the interval
  events kernel + its two faces , the phi-block streams , the id
  family 's + , the inverse fill 's id face ) .
- the minijzc gates above ( the full battery per its own CONTINUE ,
  the fuzz cap honored -- every window under the 2-minute bar ,
  the 300-iter window time-capped at 120s with 0 mismatches ) .

## the crx round

- the post-commit fetches on both repos answered NOTHING at every
  checkpoint ( open , per-commit , close ) : origin/fix stayed at
  883c987 under the five local commits , origin/main stayed at
  c9fdfdd under the one local minijzc commit . the loop converged
  with no upstream correction to absorb .

## what stays open ( the ledger after this round )

- tier-B #4 's last member : euler + biconnect 's O(E x delta)
  twin rescans vs flow.hpp 's 2i/2i^1 arc pairing .
- the census 's nested row families ; vn 's linear scans + the
  taint rescan + the mixed-sort-key duplication ; ssa_rename 's
  ~13 vectors + the reflow-plan name collision ; rmas '
  member_id_of + the O(depth) dominates() ; regalloc 's O(T^2)
  sweep ; route_needs ' cross-read memoization .
- the main-side reconciliation watch ( origin/main 's
  pre-canonical triplet callbacks vs our edge_id_t faces ) .
- NEW : the instantiation-gap lesson -- the lib 's templated
  families only break at their instantiation sites , and the
  String battery instantiates less than minijzc does ( the
  inverse family 's 12 stale riders rode two sessions unnoticed
  ) . the standing fix is the one this session paid : keep the
  minijzc build green as a second instantiation oracle , and
  consider an instantiate_check.hpp deep-probe for the inverse /
  bijection families next session .
