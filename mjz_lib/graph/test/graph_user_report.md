# graph_user_report -- how the experience went ( the 2272a84 ask , re-seated per the 0ac0632 ask : a header in graph test , the fuzz-header pattern )

" also make a simple user of the graph lib , using the things in
their context , and saying how the expirience went " -- the user is
`graph/test/graph_user.hpp` ( a header , the fuzz-header pattern : the
plain-call `run_graph_user` face + the main-like `graph_user_main`
twin a real main rides via `MJZ_MAIN` ; the battery rides the quiet
face as the " graph_user " suite ) , this file is the experience .

## what the user is

a tiny compiler backend over ONE hardcoded function ( a while loop
with an if inside : entry -> head -> body -> latch -> head , exit off
the head ) . the whole middle end a real consumer runs , spelled ONLY
with the lib 's own kernels :

- `make_basic_forest` from the CFG rows + `make_inv` for the preds --
  the CSR discipline , two calls , zero hand-rolled adjacency ;
- `calculate_dominators_from_entry` ( Lengauer-Tarjan ) ->
  `make_dominator_forest_given_dominators` ->
  `calculate_dominance_intervals_given_dominators_and_forest` ->
  `calculate_natural_loops_with_header_given_dominance_intervals` :
  the dominance chain the analysis_pipeline banner describes ,
  re-seated here by an outside consumer ;
- `calculate_strongly_connected_components_cacon_analisis` ( ONE call :
  the partition , the node -> scc map , the condensation DAG , the
  cyclic flags ) ->
  `calculate_acyclic_graph_topological_sort_waves` over the
  condensation : the emission plan ;
- `opt_ns::calculate_block_liveness` + `opt_ns::
  calculate_interference_rows` -> `color_graph_greedy` over the rows :
  the register homes ( the answer : 5 needed , budget 4 , one spill --
  the 5-clique is real : the three params pair-conflict plus the two
  loop-carried temps are live into the entry together ) .

the whole pipeline is `constexpr` -- the compiler runs it TOO (
`static_assert` on the hand-verified facts : the idoms , the 3 sccs ,
the one loop header , the live-in sets ) and the runtime prints the
compile report . the gates it rode on this box : the strict face (
g++ -std=c++2a -O2 -fsyntax-only , the full IMPORTANT.md warning set )
0 diagnostics over the pipeline TU ( the header rides the battery
aggregate ) , the " graph_user " battery suite green inside the
one-call pipeline verdict , exit 0 .

## how it went -- the good

- ONE include ( `graph/alllib.hpp` ) pulls the whole family ( root +
  opt ) ; nothing else is needed but `<cstdio>` .
- the banners ARE the api doc . the liveness caller was written off
  `opt/liveness.hpp` 's banner alone -- the model ( block sites ,
  backward def-kills-use , the entry-defs rule ) , the junk rule , the
  round-cap semantics are all stated at the top ; the kernel body was
  never opened . same for the interference banner ( " the regalloc
  caller built a forest out of the old shape every call " -- the rows
  now come back as the lib 's own CSR shape , exactly what the
  coloring kernel wants ) .
- THE CONSTEXPR TWIN IS THE SUPERPOWER . the first draft sorted the
  SCC PARTITION forest ( rows of member ids ) instead of the
  condensation -- the lib 's own `asserts ( to_index <
  total_node_count )` tripped INSIDE the constant evaluation : the
  compiler itself caught the wrong-input call before the binary ever
  ran . " run both in compiler and runtime to check UB " is real , and
  every kernel here actually carries it ( MJZ_CX_FN end to end ) .
- the plain-face / events-face split : the events faces carry the
  streaming contract , the plain faces dummy them -- the user rides
  the plain ones and never writes a callback unless streaming is
  wanted .
- determinism everywhere it matters ( the coloring 's tie order , the
  wave order ) -- the compile report is reproducible byte for byte .

## how it went -- the friction ( all hit this session , honest )

1. THE version SPELLING : every call writes `<pv>` ( ~12 call sites in
   a 200-line user ) -- the version does not deduce and has no default
   at the plain faces . the lib 's own catalog knows ( " the
   `<version_v>` must be explicit at the call site " ) , but it is
   still the FIRST error a new user meets .
2. THE SIZED-RANGE TRAP : the opt adapters call `.size ( )` on their
   row arguments ( `succs_rows` , `entry_defs` ) -- a C array of
   initializer lists ( perfectly fine for `make_basic_forest` )
   dies INSIDE the kernel with a hard " request for member size "
   error . the signature does not say " sized range " : this is the
   requires-clause gap the catalog keeps naming , felt from the
   outside .
3. THE PARTITION-vs-CONDENSATION TRAP : `calculate_strongly_
   connected_components_with_index` answers the MEMBER forest ; the
   condensation lives inside the analisis / cacon_analisis faces (
   `dag_of_sccs` ) . the names do not say which -- the constexpr
   assert was the signpost ( caught in the compiler , see above ) ,
   and the cacon banner + the catalog carry the answer once grepped .
   a face literally named `make_condensation_dag` ( or a one-line
   note at the with_index banner ) would spare the trip .
4. THE MISNOMER : `count_zero_sized_headers = true` emits an EMPTY
   placeholder row per node ( so row index == node id ) -- the flag
   reads backwards at the call site . the catalog knows ; a new user
   greps ( the pivot to `false` is one word ) .
5. THE TYPO SURFACE : `treversal_result_t` , `immidiate_dominators` ,
   `analisis` , `cacon` -- typed verbatim at every use ( autocomplete
   saves ; reading code aloud trips ) . ABI renames are the author 's
   call , the report only names them .
6. THE SENTINEL SPLIT : the root answers unreachable ids as
   `uintlen_t ( -1 )` , the opt family spells `opt_ns::none_v` ( the
   same value ) -- one user holding both halves writes two spellings
   ( the report 's user did ) .
7. the interference face 's 8 positional parameters : the banner
   carries every contract , but the callsite is long ; the
   requires-clause / named-knob discipline the canon itself states
   would compress it .
8. `calculate_graph_sequenced_components` 's plain pair packs node
   and scc data in ONE vector ( `sequence_number.resize ( nodes * 2 +
   sccs )` ) with no plain-face doc line saying which span is which
   -- the user pivoted to the acyclic waves over the condensation (
   cleaner anyway ) rather than decode the packing .

## the verdict

usable end to end , and the parts that were good were EXCELLENT ( the
CSR pair , the cacon bundle , the banners , the constexpr twin ) . the
friction is all in one family : the contracts the banners state in
prose but the signatures do not state in `requires` ( sized ranges ,
the condensation , the row semantics ) plus the spelling surface .
the requires-clause gap is already the ledger 's own most-repeated
opt-side item -- this user is the outside confirmation : every prose
contract the banners carry is a clause the signatures could carry .
