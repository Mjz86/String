TASK ID: other-components-3/8 (recalc, udeps_query.hpp + bdeps_query.hpp)

I am a senior C++ engineer using this library for the first time. The
deliverable is `usage_recalc.hpp` ( 54 pinned checks , all passing ) and this
report . Honest note up front : this is a CONTINUATION session . My earlier
self wrote the usage file , the session was cut off , and an integrator then
fixed two wrong pins in it ( both were MY expectation-ordering / mask
mistakes , both fixes carry inline comments in the file ) . This session
re-read the sources myself , re-verified everything end to end ( build ,
run , mutation , standalone ) , and wrote the report . The friction described
below is friction I either hit myself or re-derived and confirmed myself
this session — I am not laundering the integrator ' s work as the library ' s
fault , and I am not hiding my own bugs either .

## the task

( the components under test : graph/udeps_query.hpp + its storage base
graph/bdeps_query.hpp )

A spreadsheet recalculation engine : 12 cells ( A1..C4 ) , 14 formula
edges ( sources , add2/add3 , sub , mul-by-const , div-by-const ) . The
scenario walks the whole dependency-node life cycle : build-time state (
ready mask + packed in-degrees ) , a full recalc wave train , a single-cell
edit ( A1: 10->16 ) where the untouched sources are pre-completed so only
the affected closure of 9 cells recomputes , a yielded cell ( stale
dependency , defuse(as_complete=false, query_me=true) then succeed on
retry ) , a failing cell ( external source dies : error() poisoning ,
downstream cells merely unresolved vs unrecoverable vs failed ) , and
finally the edge-contract probes ( cycles , self-loops ,
live->completed " premature completion " , out-of-bounds ids ) . Two
independent oracles cross-check the engine at every phase : a naive
recompute-everything fixpoint sweep , and my own Kahn-style simulation of
the node-state rules .

## what I read , in order

1. ` test/QUICKSTART.md ` — the 40-line entry : the two-namespace preamble ,
   the noexcept-callback rule ( " the one wall every newcomer hits " ) , and
   the honest warnings ( lazy views of temporaries , BFS levels 1-based ) .
2. ` test/ALGO.md ` grepped for `### bdeps_query.hpp` ( line 1557 ) and
   `### udeps_query.hpp` ( line 1641 ) — read both sections . They flag
   exactly the things that ended up mattering : the packed node word , the
   in-degree counts DOWN , the " premature completion " poison-and-still-store
   edge contract , the defuse kernel ' s speculative error path , the
   ~70% duplication with deps_query/rdeps_query , and the defuse flag
   asymmetry ( three defaulted bools here vs a flags enum in deps ) .
3. The headers , in full this session : `graph/udeps_query.hpp` ( 647 lines )
   and `graph/bdeps_query.hpp` ( 310 lines ) . Peeked at `graph/rdeps_query.hpp`
   and `graph/deps_query.hpp` only to confirm the family asymmetries ALGO.md
   describes ( rdeps asserts where udeps returns false ; deps returns a
   3-tuple from its seed where udeps returns a scalar ) .
4. The predecessor ' s own file `usage_recalc.hpp` with its discovery-trail
   comments , including the two integrator fixes :
   ( a ) the " none unresolved " sample now rides AFTER the wave ( lines
   330-334 ) , ( b ) the edit-closure topo mask now excludes ALL THREE
   pre-completed sources ( lines 371-374 ) .
5. This continuation : driver in /tmp , g++ -std=c++2a -O0 -Wall -Wextra ,
   run , mutation check , standalone check , typo sweep ( git grep ) .

## scenario -> library mapping

| scenario step | library face ( file ) |
| --- | --- |
| 12 cells as nodes | `make_nodes_get_first` ( udeps_query.hpp ) |
| untouched cells pre-completed | `dependency(id).as_sentinel()` ( udeps ) |
| 14 formula edges | `make_edge(dependency, dependent)` ( udeps ) |
| fan-out read-back mid-run | `get_range_id_view` / `get_range_index_view` ( udeps ) |
| full recalc : find runnable cells | `seed_all_nodes()` ( udeps ) |
| the wave train | `run_all_callback(limit, fn)` ( udeps ) |
| one wave at a time , return codes | `run_one_callback(fn)` ( udeps ) |
| compute a cell , release dependents | `defuse(id)` ( = as_complete=true, query_me=false, query_deps=true ) |
| stale dependency , retry later | `defuse(id, false, true, false)` — the yield ( udeps ) |
| external source died | `dependency(id).error("#REF!...")` ( udeps ) |
| is the sheet done / broken | `is_complete` / `is_unresolved` / `is_unrecoverable` / `is_failed` ( udeps ) |
| sweep the broken cells | `view_all_fail_ids(unresolved_fail)` ( udeps ) |
| edge slabs behind it all | `base_edges_ids_t` / `base_edge_connections_list_t` arena ( bdeps ) |

## what was smooth

- It compiled and it worked . Both in-scope headers compile STANDALONE (
  udeps alone , bdeps alone ) with -Wall -Wextra and zero warnings — the
  matching.hpp standalone-bug class is not present here .
- The engine really is ` seed_all_nodes()` + ` run_all_callback(limit,
  [](ids){ for(id:ids) defuse(id); })` — that pair IS spreadsheet recalc .
  Five non-empty waves for the full build , the 9-cell closure for the edit ,
  exactly as hand-derived .
- The packed node word is elegant and honest : in-degree in the high bits ,
  2-bit state mask in the low bits , `inc_degree/dec_degree` add
  `±(mask_v+1)` = ±4 so the mask bits survive arithmetic ; can_trigger /
  is_complete / is_unrecoverable are single-word branchless reads . The
  pinned packed words ( B2 = 3*4+1 = 13 , C3 = 9 , error cell = 4 ) matched .
- Both oracles ( naive fixpoint sweep , my own Kahn sim of the state rules )
  agreed with the engine everywhere , including the yield and error phases .
  The semantics are learnable from the header + ALGO.md without guesswork .
- The checked faces behave : out-of-bounds ids -> false / empty optionals ;
  self-loops rejected with the node word untouched ; fail-fast on bad
  make_edges .
- Mid-flight observability is real : staging is visible between waves ( an
  auto-staged dependent shows active the moment its last provider defuses ) ,
  which is what made the six pinned state-moment snapshots possible .

## what bit me ( and my earlier self )

Ordered by how much they cost :

1. **the is_unresolved name — the big one .** `is_unresolved(i)` is just
   `!is_complete(i)` . A FRESH , never-run cell is " unresolved " because
   NOTHING has resolved yet — by design . My earlier self sampled " none of
   my cells is unresolved " BEFORE running the recalc wave and pinned it
   true ; it was false for all 12 cells . The integrator moved the sample
   after the wave ( file comment at lines 330-334 ) . The name suggests
   " something went wrong " ; it only means " not finished yet " . Same family
   trap : on an out-of-bounds id , `is_unresolved` and `is_unrecoverable`
   both answer TRUE ( fail-closed ) while `is_complete` answers false — not
   a uniform OOB convention .
2. **the live-mask for the edit closure .** After pre-completing A2/A3/A4
   ( cells 3 , 6 , 9 ) my topo-order checker ' s live mask forgot cell 6 , so
   never-visited A3 tripped the ` !!pos[6] ` clause and a CORRECT engine run
   failed the check . The integrator fixed the mask ( lines 371-374 ) . The
   trap is general : every hand-rolled checker needs its own notion of
   " which cells participate " , and it must match the pre-completion set
   exactly .
3. **the wave / visit-order contract .** ( i ) The runner flips every staged
   node active->passive BEFORE your callback runs — inside the callback the
   current wave is always passive ; " active " is only visible BETWEEN waves
   ( pinned W0-end vs W1-entry snapshots ) . ( ii ) The callback fires ONE
   more time with an EMPTY span as the terminator — collect waves and you
   get a trailing `[]` . ( iii ) `run_all_callback` returns the REMAINING
   limit ( 16 - 5 waves = 11 ) , not the wave count — the empty wave burns
   none . ( iv ) `defuse` asserts the node is passively-triggered : defuse
   exactly the ids the callback hands you , nothing else .
4. **the state-mask packing arithmetic .** Writing raw-word pins requires
   remembering the low 2 bits are the state : word = degree*4 + state .
   And `error()` bumps the in-degree by one BEFORE latching sentinel ,
   because `is_complete` is `!in_degree && sentinel` — without the bump a
   failed node would be indistinguishable from a complete one . Hence the
   error cell ' s pinned word = 1*4 + 0 = 4 . Clever , but nothing in the
   header says so out loud ; ALGO.md ' s " error() : latch sentinel , +1
   in-degree if zero ( so it reads unrecoverable ) " is the only trace .
5. **failed vs blocked-by-default .** `is_failed(i)` defaults to
   `unresolved_fail = false` , i.e. ONLY unrecoverable cells . The cells
   stuck downstream of the error ( C3 , C4 , in-degree stuck at 1 ) are NOT
   failed unless you ask for the soft sweep ( `is_failed(i, true)` /
   `view_all_fail_ids(true)` ) . Both pinned — but the default surprised me .
6. **the poison-and-still-store edge contract .** `make_edge(live ->
   completed)` returns false , poisons the completed dependent as
   unrecoverable , and STILL stores the edge in the provider ' s slab .
   Defensible ( the caller learns the failure but keeps the topology
   consistent ) , undocumented in the header , and asymmetric : rdeps
   ASSERTS where udeps returns false . `make_edge_impl2(bool ret, ...)`
   taking the pre-computed success flag as its first parameter is the odd
   API that makes this possible .
7. **no cycle detection at all .** The mutual pair X<->Y is accepted at
   build , `seed_all_nodes()` = 0 , `run_all_callback` fires once with an
   empty wave and returns the limit untouched , and the cells sit silently
   unresolved forever . Pinned in P5 . Keep the sheet acyclic ; find rings
   with the scc/toposort family .
8. **three positional defaulted bools** on `defuse(id, as_complete,
   query_me, query_deps)` — readable only with `/*comments=*/` at the call
   site ( deps_query uses a flags enum for the same thing ) .
9. bdeps storage layer ( below the scenario , but in scope ) : the
   signed-magnitude slab encoding ( negative begin = explicit capacity
   field at `~begin` , negative length = implicit pow2 capacity ) has one
   inline comment for the whole scheme , and `edge_list_push_back` ' s
   overload mutates the SHARED `expected_edges_per_node_v` heuristic via
   std::exchange and restores it — an invisible re-entrancy hazard ALGO.md
   flags . The in-place implicit->explicit capacity promotion via `~begin`
   is clever and completely uncommented .

## compile time + warning status

- driver TU ( 553-line usage header + driver ) : `g++ -std=c++2a -O0 -Wall
  -Wextra` — 4.2 s cold , 3.1 s warm , ZERO warning lines on stderr .
- standalone udeps TU : 2.2 s , zero warnings . standalone bdeps TU : also
  clean .
- runs exit 0 .

## pinned facts + PASS count

54 pinned checks ( P1 : 11 , P2 : 16 , P3 : 8 , P4 : 11 , P5 : 8 ) .
**54/54 PASS , 0 failed** , on the first run of this session . The pinned
facts include the wave sequences , exact visit orders , per-wave
run_one_callback return codes , the six mid-flight state snapshots , the
packed node words , the error/yield/cycle contracts , and both oracle
agreements per phase .

## mutation check

Copied the header to /tmp and broke ONE pin — the P1 visit order
( `...,10,11,8}` instead of `...,10,8,11}` ) . Rebuilt ( clean ) , ran :
`[FAIL] P1 #008 ... (got [0,3,6,9,1,4,7,2,5,10,8,11], want
[0,3,6,9,1,4,7,2,5,10,11,8])` , `RESULT: 53/54 checks passed, 1 failed` ,
exit code 1 . A wrong pin does not silently pass — the harness has teeth .

## standalone-header check

`#include "graph/udeps_query.hpp"` + empty main , `-I mjz_lib` , -std=c++2a
-Wall -Wextra : compiles , links , runs , exit 0 , zero warnings .
bdeps_query.hpp standalone : also clean . NOT the matching.hpp bug class —
no finding here .

## typos noticed in graph/*.hpp ( not fixed — the author collects these )

- `exeute` for " execute " — a parameter / local name :
  graph/udeps_query.hpp:88 ( decl in `speculative_dec_degree` ) , also
  lines 89 , 91 , 95 , 96 , 97 , 98 , 100 ( decl in
  `speculative_actively_trigger` ) , 101-104 ( decl in `speculative_error` ) ,
  268 , 270 , 272 , 274 — 15 occurrences ; and graph/rdeps_query.hpp:154 ,
  155 , 157 , 159 — 4 more .
- `teranary` for " ternary " — the helper `bit_branchless_teranary` ,
  defined in mjz_lib/memories.hpp:635 ( plus `force_bit_branchless_teranary`
  memories.hpp:613 , and `branchless_teranary` / `forced_branchless_teranary`
  in mjz_lib/releasers.hpp:132 , 156 — outside graph/ but on the include
  path ) , used in graph/bdeps_query.hpp:76 , 97 ;
  graph/udeps_query.hpp:91 , 97 , 101 , 103 ; graph/deps_query.hpp:94 , 95 ,
  137 , 157 , 158 , 159 , 160 , 198 , 204 , 219 , 227 , 350 , 370 , 371 ;
  graph/csr.hpp:265 .
- `includes` for " includes " — graph/csr.hpp:1020
  `make_forest_given_parents_includes` ( the misspelled name QUICKSTART.md:73
  tells users to call ) and its `includes_edge_fn` parameter at csr.hpp:1021 ,
  1023 , 1032 , 1047 .
- `litteral` for " literal " — the namespace `fmt_litteral_ns` ( defined at
  mjz_lib/byte_str/formatting/base.hpp:1183 , also formated_stream.hpp:67 ,
  named_args.hpp:75 ) , spelled out at every format call in the deps family
  ( e.g. graph/udeps_query.hpp:137 , 145 , 342 , 351 , 422 , 442 , 452 , 461 ) .
- minor : " it cant be a " Compressed Sparse Row "" — bdeps_query.hpp:60 ,
  " cant " missing its apostrophe ( it is the file ' s only banner voice ,
  since the header has no doc banner at all ) .
- ( filename , outside graph/ : `formatting/formated_stream.hpp` —
  " formated " for " formatted " . )

## the verdict

Would I use udeps_query.hpp again ? Yes — with a checklist . The engine is
genuinely good : one header , no dependencies beyond the family , the wave
machinery mapped 1:1 onto recalculation , two independent oracles agreed
with it everywhere I probed , zero warnings , standalone-clean , and every
pinned contract held across five phases . The cost is that the contract is
carried by folklore : `is_unresolved` means " not finished " , not " broken " ;
`error()` silently bumps the degree so a failed node is not read as complete ;
a fresh graph looks " unresolved " by design ; the callback fires once with
an empty span ; `run_all_callback` returns what is LEFT of the limit ; there
is no cycle detection anywhere in this header ; and the same operation has
different failure policies in the sibling variants ( udeps returns false ,
rdeps asserts ) . Every one of those is derivable from the header — none of
them is stated in it . For a wave-driven reactive engine under my control ,
I would use it again and pin the semantics in tests exactly the way this
usage file does . bdeps_query.hpp I would use as the substrate it is and
not touch its signed-magnitude encoding without ALGO.md open next to it .
