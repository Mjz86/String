# graphlib.md -- the compiler ON the author 's graph lib ( the e282476 ask )

the ask : " i wonder if we can use my graph lib in here , like we didnt
write a sema pass with deps , or codegen with SSA "

THE ANSWER : yes -- the compiler IS a graph-lib workload , + the lib
already carries every stage except one ( the AST->HIR lowering ) .
below : what is WIRED today ( proven ) , + the map for the two asks (
sema-with-deps , codegen-with-SSA ) .

## 1 . WIRED TODAY ( this round )

- THE SCOPE GRAPH WAS ALWAYS HIS LIB : post_parse_dot_of builds the
  scope graph via ` graph_ns::make_basic_inv_forest ` ( the parents
  CSR ) -- the dot dump has ridden the lib since the beginning .
- THE RESOLUTION ORDER NOW RIDES HIS TOPOSORT ( this round ) : the
  scope graph 's CHILDREN csr -> ` make_basic_forest ` ( his lib ) ->
  ` calculate_acyclic_graph_topological_sort_components ` ( his Kahn
  -- the wave model of events.md , verbatim from the lib ) : wave 0 =
  the builtin universe ( no parents ) , wave 1 = the root , then each
  nesting level -- ancestors complete BEFORE the scopes that walk
  into them . the wave count lands in sema.txt :
  ` [sema] 4 waves ( the graph lib 's toposort ) ` -- 4 = builtin ,
  root , the fn scopes , the body blocks ( the probe 's scope tree )
  . the results r identical ( the walk is over static rows ) , the
  churn = the 5 probe goldens only .

## 2 . THE SEMA-AS-DEPS MAP ( the ask 's first half )

the events.md design slots onto the lib 1:1 :

| the events.md piece | the lib piece |
| --- | --- |
| the event nodes ( E_DECL / E_LOOKUP / E_EXISTS rows ) | the basic_forest CSR rows ( the same substrate as the scope graph ) |
| the edges ( VALUE / TRIGGER / ORDER-ONLY ) | the CSR 's edge slots ( the trigger family = the non-phase deps -- deps_query 's passive triggers ) |
| THE WAVE LOOP ( the in-degree-zero batches , the frozen global sema per wave ) | ` calculate_acyclic_graph_topological_sort_events ` -- the wave_entry/wave_exit callbacks r the freeze points ( PROVEN this round at scope granularity ) |
| the INCREMENTAL round ( the lookups going PENDING once types exist -- re-run on edge arrival ) | ` deps_query.hpp ` : the S=(C,T) state machine , asleep/triggered/complete/error -- the author 's OWN scheduler.md , already implemented |
| the db ( the memo table , the cycle detection ) | ` engine/database.hpp ` : db_indexed_hash_t with the in_progress/fresh tags -- the memo the undecidable-reflection ask needs |

the wiring order i would follow : ( 1 ) the event graph as rows over
the EXISTING scope graph ( the lookup rows + the decl rows as nodes ,
the candidate edges from the current BFS ) -- static , one round ,
exactly today 's behavior but on the CSR ; ( 2 ) the pending lookup :
a lookup that hits an incomplete node emits the edge request instead
of the not-found , the round becomes the wave loop ( his Kahn ) ; ( 3 )
the memo : the resolve ( ) results into db_indexed_hash_t -- the
moment a query can RECUR ( the type-of-type cases ) the in_progress
tag is the cycle answer .

## 3 . THE CODEGEN-WITH-SSA MAP ( the ask 's second half )

the C backend today walks the AST directly ( the draft cgen.hpp ) .
the SSA route -- the one that makes HIS OWN opt passes run on colony
programs -- is a middle end :

    the fn body AST
      -> the HIR ( sema/hir.hpp 's 5 constructs : scope / decl /
         value / action ) -- the ONLY unwritten link
      -> the CFG as the CSR digraph ( basic blocks , the jumps the
         edges ) -- make_basic_forest / make_basic_inv_forest
      -> the dominators + the loop forest ( dom.hpp / dom_dominators.hpp
         / loop.hpp ) -- reachability + the natural loops
      -> the phi placement ( idf_frontiers.hpp / idf_iterated.hpp --
         the iterated dominance frontiers , the textbook phi spots )
      -> the SSA event machinery ( ssa_events.hpp + ssa_phi_info.hpp
         -- the events forest , the pred/phi/user tables )
      -> the opt family ( opt/ : the constant propagation , the
         dead-event passes , the elision resolver -- the parallel-copy
         minimalism the 47th session proved optimal )
      -> the linearization ( ssa_destruct.hpp -- the destruction that
         the C emission eats , same shape the destruct-semantics seats
         verify )
      -> C

THE HONEST BOUNDARY : SSA buys NOTHING for the C backend directly (
gcc/clang do their own regalloc on the C we emit ) -- the value is
the MIDDLE : colony programs become test cases for the lib ( the opt
passes , the dominators , the elision ) , + the eventual native
backend ( when/if the cgen stops being C ) needs exactly this middle
end . the one unwritten piece is the AST->HIR lowering -- + it is the
SAME lowering the sema wants for its value/action events , so the two
asks share their prerequisite .

## 4 . THE SUMMARY

- proven : the scope graph ( the dot ) + the resolution order + the
  wave count ( this round ) -- the sema already rides the lib .
- the acb735e split LIVES ON the lib : the parser 's pass builds the
  scope topology + the membership ( node_context ) , the sema 's fill
  ( fill_scope_names ) registers the names + completes the scopes in
  the toposort 's wave order -- the names r the sema 's task exactly as
  ruled .
- the sema-with-deps : every piece exists in the lib ( the CSR , the
  Kahn/waves , the S=(C,T) scheduler , the memo db ) -- the wiring is
  the event-graph rows + the pending-lookup rule .
- the codegen-with-SSA : every piece after the HIR exists in the lib
  ( dominators , frontiers , ssa_events , the opt family , the
  destruct ) -- the wiring is the AST->HIR lowering , shared with the
  sema 's value/action layer .
- the compiler is the lib 's best testbed : every colony program is a
  graph the lib already speaks .
