TASK ID: other-components-4/8 (the "phis" usage, ssa.hpp + idf.hpp)

I am a senior C++ engineer who had never touched this library before. What
follows is my honest first-time-user experience; the deliverable is
`usage_phis.hpp` ( 46 pinned checks , all passing ) and this report.

## the task

(the components under test: graph/ssa.hpp + graph/idf.hpp)

A mini compiler front end placing phi nodes on a hardcoded 8-block CFG
( 0 entry , 1 branch , 2 then , 3 else , 4 join , 5 loop-header , 6 loop-body ,
7 exit — a diamond feeding a loop ; successors given as rows , the CSR built by
the library ) . Two-plus virtual vars defined in different blocks ( I used
four: x entry+then+else , y loop-body only , z entry only , t then only PLUS an
edge-carried unpack on the back edge 6->5 ) . Pin and answer , hand-derived
first: per-block dominance frontiers ( idf.hpp faces ) , the phi block set per
var ( classic iterated frontier ) , the scc-condensed twins' agreement with the
plain faces ( and what " condensed " means ) , the per-block phi view for the
join and the header , the trivial-phi pick on a same-value-from-both-sides phi ,
and the edge-class grouping face on at least one block . Oracle : a naive
worklist iterated-frontier over my own bitset-dominator dataflow + my own brute
frontier definition .

## what I read , in order

1. ` test/QUICKSTART.md ` — the 40-line entry . The preamble , `make_basic_forest`
   from a vector-of-vectors , `.make_inv()` , the noexcept-callback rule , and
   the honest-warnings list ( the lazy-view-of-temporary trap and the `~0`
   padding junk both matter below ) .
2. ` test/ALGO.md ` — grepped `### idf.hpp` ( lines 2324-2414 ) and `### ssa.hpp`
   ( 2415-2553 ) , read those sections only . I skipped the RETIRED
   `ssa_rename.hpp` section per the brief .
3. The headers : `graph/idf.hpp` ( 371 lines , the whole file ) , `graph/ssa.hpp`
   ( 793 lines , the whole file ) , then the glue as needed : `graph/csr.hpp`
   ( basic_forest_t , make_basic_forest/make_inv/make_edgeless_view_of ) ,
   `graph/dom.hpp` ( calculate_dominators_from_entry / _from_exit ) ,
   `graph/scc.hpp` ( scc_analysis_t , the canon analysis ) , `graph/base.hpp`
   ( the concepts , dummy_lambda_t , edge_id_t ) , plus a peek at
   `asserts.hpp` to learn what ` asserts(...) ` does at trust level 0 .

## scenario -> library mapping

| scenario step | library face ( file ) |
| --- | --- |
| CFG rows -> CSR + transpose | `make_basic_forest` / `.make_inv()` ( csr.hpp ) |
| dominators of the CFG | `calculate_dominators_from_entry` ( dom.hpp ) |
| dominance frontier table | `calculate_dominance_frontiers_given_dominators` ( idf.hpp ) |
| per-join arg feeders | `calculate_inverse_dominance_frontiers_given_dominators` ( idf.hpp ) |
| per-var phi set , materialized | `calculate_iterated_dominance_frontiers_given_dominance_frontiers` ( vector face , idf.hpp ) + `calculate_blocks_of_phis` ( ssa.hpp ) |
| per-var phi set , callback | `for_each_phi_blocks_of_var` / `for_each_phi_block_of_var` ( ssa.hpp ) |
| write/read rows from the IR | `calculate_write_blocks_of_var` / `_read_` / `_read_or_write_` ( ssa.hpp ) |
| per-block phi view | `calculate_phis_of_block` ( ssa.hpp ) |
| the forced-phi ( edge-def ) seat | the third " unpack " forest param of the phi family ( ssa.hpp ) |
| condensed twins | `calculate_blocks_of_phis_scc_condensed` / `calculate_phis_of_block_scc_condensed` ( ssa.hpp ) over idf.hpp 's condensed kernel ; prepass `calculate_strongly_connected_components_canon_analysis` ( scc.hpp ) |
| trivial-phi elimination check | `calculate_trivial_phi_picked` ( ssa.hpp ) |
| regroup the branch's arms by " redefines t ? " | `make_edge_class_grouped_forest` + `class_of_slot` / `slot_in_class` ( ssa.hpp ) |
| the one-buffer arena contract | the in-place + callbacked iterated-DF kernels ( idf.hpp ) |
| control dependence ( bonus ) | `calculate_post_dominators_from_exit` ( dom.hpp ) + `calculate_post_dominance_frontiers_given_post_dominators` ( idf.hpp ) |

## the hand derivation ( done on paper before any code )

- dom sets : 0{0} 1{0,1} 2{0,1,2} 3{0,1,3} 4{0,1,4} 5{0,1,4,5} 6{+6} 7{+7} ;
  idoms [0 0 1 1 1 4 5 5] .
- DF : 2:{4} 3:{4} 5:{5} 6:{5} , all other rows empty ( the join's frontier
  contributors are the arms ; the header is in its OWN frontier via the back
  edge ) .
- IDF(x:{0,2,3})={4} ; IDF(y:{6})={5} ; IDF(z:{0})={} ; IDF(t:{2})={4} ;
  with the unpack seat U={5} : IDF(t)={4,5} ( = IDF(D u U) u U ) .
- per-block phis : join 4 = {x,t} , header 5 = {y} ( plain ) / {y,t} ( unpack ) .
- inverse-DF rows : row 4 = {2,3} , row 5 = {5,6} .
- post-dominators [1 4 4 4 5 7 5 7] ; post-DF : 2,3 -> {1} , 5,6 -> {5} .
- trivial picks : {5,undef}->5 ; {1,2}->none ; {8,8}->8 ; {11,dst}->11 .

Everything matched the library on the FIRST run except one check — which was my
own oracle's bug ( see below ) .

## what was smooth

- The paper derivation translated 1:1 into faces . CHK runners + iterated-DF +
  phi placement over them is a clean pipeline , and every face did exactly what
  ALGO.md promised ( including the subtle parts : the unpack semantics
  ` IDF(D u U) u U ` , and the discovery-vs-sorted row orders ) .
- `make_basic_forest` + `.make_inv()` is a genuinely pleasant two-liner for
  building a CFG and its transpose .
- The `write_blocks_of_var` family turning my IR event rows straight into the
  def-block CSR ( via `make_basic_inv_forest` over filter/transform views )
  felt like the library doing front-end work for me .
- The `noop` callback rule is real but easy : every callback I wrote was a
  one-line noexcept lambda .
- The condensed twins matching the plain faces byte-for-byte ( including the
  [5,4] discovery order ) is a strong internal-consistency signal : two
  different algorithms agreeing to the byte .

## what bit me ( diagnostics , wrong turns , silent traps )

1. **` version_t ` is the first template parameter and non-deducible on every
   free function in idf.hpp/ssa.hpp/dom.hpp — with NO default** . My first
   probe call `calculate_dominators_from_entry(0, succ, preds)` failed with
   `no matching function for call ... note: template argument deduction failed`
   until I spelled `calculate_dominators_from_entry<version_t{}>(...)`.
   Every single call site carries `<version_t{}>` — the one rough edge of the
   API ( `traversal_result_t<>` and `scc_analysis_t<>` DO default it , so the
   inconsistency is what confuses ) .
2. **`edge_id_t<>` has no default either** : my edge-class callback
   `[&](edge_id_t<> e)` died with `wrong number of template arguments (0,
   should be 1)` + a follow-on `request for member 'to' in 'e', which is of
   non-class type 'int'` ( the +x decay protocol ) . `edge_id_t<version_t{}>`
   is required .
3. **The DF face takes PREDS in the second slot** — and the post-DF face takes
   SUCCS in the same slot ( the duality is only argument placement , per
   ALGO ) . A first-timer can absolutely swap these two silently : both are
   `basic_forest_t` . I pinned both faces so a swap would have been caught .
4. **Discovery order vs canonical order is observable and different between
   sibling faces** : `calculate_blocks_of_phis` rows come out in the
   callbacked kernel's DISCOVERY order ( my t row is [5,4] , unpack-first ) ,
   while `for_each_phi_blocks_of_var` hands the SAME var a SORTED span [4,5]
   ( the plain kernel's compaction ) , and the in-place kernel writes the
   sorted answer into the buffer prefix . All three are pinned ( checks 22 , 24 ,
   43 ) — this is the family's sharpest silent trap for an order-sensitive
   consumer .
5. **The arena contract is asserted only , and ` asserts ` compiles out
   outside debug** ( `asserts.hpp` : `MJZ_IN_DEBUG_MODE` gate ) . The iterated-DF
   kernels demand an EXACTLY-n zero buffer ( `std::ranges::size(work_que) ==
   total_node_count` ) ; in a release build a wrong-size buffer is UB with no
   diagnostic . I rode the documented contract with one reused buffer and
   verified the self-clean sweep leaves it all-zero ( check 44 ) .
6. **The callbacked kernel's `found_idf` has no requires-clause** ( ALGO admits
   this ) — an arity typo there is a hard error from deep inside the template ,
   not a clean constraint message . I got it right only because I read the
   header first .
7. **My own oracle bug** ( honest note ) : my naive worklist had
   `q[qh++]` inside the inner for — pinning check 14 caught it ( "oracle
   worklist IDF == library vector face" FAILED on the first run ) . The pinned
   checks had teeth against ME , which is exactly the point .
8. Minor : the QUICKSTART's " never iterate the views of a TEMPORARY forest "
   warning is easy to violate with `forest.range()[i]` on a call result ; I
   named every forest first ( also needed because `.range()` captures the
   forest ) .

## compile time + warnings

` g++ ( g++ 14.2 ) -std=c++2a -O0 -Wall -Wextra -I <repo>/mjz_lib ` : **zero
warnings** , build ~**3.2-4.1 s** per TU ( the whole graph header chain ) .
No `<iostream>` / `<cstdio>` / any std include was needed — `std::printf` ,
`std::vector` , `std::array` , `std::span` , `std::tuple` all arrive via the
lib's re-export chain ( `graph/ssa.hpp -> csr.hpp -> base.hpp ->
../releasers.hpp -> tuple.hpp -> all_macors.hpp -> include_externals.hpp ->
import_std_.hpp` ) , confirmed by compiling with ONLY `graph/*.hpp` includes .

## pinned facts + results

- **46 numbered pinned checks** , **46 PASS / 0 FAIL** , `run_phis()` returns 0 ,
  final line `RESULT: ALL CHECKS PASSED` ( `usage_phis.hpp` , 450 lines ) .
- Full run output is one `[PASS] check N : ...` line per pinned fact , grouped :
  CSR build ( 1-2 ) , dominators lib-vs-hand-vs-oracle ( 3-4 ) , the frontier
  family incl. the inverse-DF rows ( 5-8 ) , iterated DF per var + the oracle
  cross-check ( 9-14 ) , def/read rows from the IR ( 15-17 ) , plain phi
  placement ( 18-21 ) , the unpack seat + both for_each faces ( 22-25 ) , the
  per-block phi view ( 26-29 ) , the condensed twins + what " condensed "
  means ( 30-32 : 8 singleton comps , only node 5 's cyclic via the DF(5)={5}
  self-loop , 3 dag edges , byte-identical rows ) , the trivial-phi picks
  ( 33-36 ) , the edge-class grouping ( 37-42 : block 1 's arms SWAP to [3,2] ,
  old->new [0,2,1,...] , the 16-entry class_start grid , class_of_slot /
  slot_in_class ) , the one-buffer arena discipline ( 43-44 ) , post-dominators
  + the control-dependence table ( 45-46 ) .

## mutation check

Copied the header to /tmp/mut , broke ONE pinned expectation
( `row_is(df, 5, {5})` -> `row_is(df, 5, {})` — the loop-header self-frontier
pin ) . Recompiled clean , ran :

- ` [FAIL] check  5 : library DF table == hand : DF(2)={4} DF(3)={4}
  DF(5)={5} DF(6)={5} ` — exactly the mutated pin fails , all 45 others PASS ;
- final line `RESULT: FAILED` , process exit code **1** ( non-zero ) .

The pristine header in `agents_stage/` still passes 46/46 with exit 0 .

## typos noticed in graph/*.hpp ( not fixed — the author collects these )

- csr.hpp:1020-1058 ( and the caller dom.hpp:276 ) : `make_forest_given_parents_
  **includes**` / `includes_edge_fn` — "includes" -> "includes" ( a load-bearing
  PUBLIC name ; QUICKSTART documents the name as-is ) .
- dom.hpp:292-303 : `scc_forest_with_topological_**sequnce**` — "sequnce" ->
  "sequence" ( parameter name ) .
- idf.hpp:177-367 ( ~20 occurrences ) : `**definion**_range_t` /
  `definion_range` — "definion" -> "definition" ( template parameter names of
  the whole iterated-DF family ) .
- scc.hpp:297 , scc.hpp:309 , ssa.hpp:136 :
  `calculate_strongly_connected_components_**canon**_analysis` — "canon"
  ( intended "canon"/"canonical" ? a suspicious coinage , also public ) .
- dom.hpp:76 : comment " lifetimes **dont** overlap " -> "don't" .
- ssa_destruct.hpp:92 : comment " **doesnt** check " -> "doesn't" , plus a
  stray double space in " self assigned  a=a; " .
- csr.hpp:160 : member comment `// the to` ( the `edges` member — cryptic ;
  presumably "the to[]" ) .
- adjacent ( outside graph/ , same chain , for the author's list ) :
  asserts.hpp:43 " if you see an error **hear** " -> "here" ; asserts.hpp:68/78
  `panic_handle_**deafult**` / `**deafult**_breakpoint_handler` -> "default" ;
  `MJZ_**PAINC**_TRACE_` -> "PANIC" ; all_macors.hpp:46-47 "**assumbtion**" ->
  "assumption" ( also ASSUMBTION_EXPRESION_ macros ) ; tuple.hpp /
  MJZ_DISABLE_ALL_**WANINGS**_START_ -> "WARNINGS" .

## verdict + would I use it again

Yes — for the phi-placement problem this is the most algorithmically tidy
header-only library I have ridden in a while : every answer ( frontier table ,
both phi orders , the condensed twins , the arena self-clean , the trivial
picks ) matched my paper derivation and my independent oracle on the first
correct compile . The costs are the `<version_t{}>` spelling at every call
site , the two orderings of the same answer across sibling faces , and arena
contracts that are assert-only ( debug-gated ) — all three are learnable in an
afternoon and all three are now pinned in my usage header so they can't bite
me again . I would use ssa.hpp + idf.hpp again , with `calculate_blocks_of_phis`
+ the unpack seat as my default front-end placement pipeline .
