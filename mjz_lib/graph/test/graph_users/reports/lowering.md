TASK ID: other-components-5/8 (lowering, ssa_destruct.hpp)

I am the same first-time user of this library, continuing a session that was
cut off: the usage program `usage_lowering.hpp` ( the out-of-SSA pass of a
tiny JIT ) was already written — its comments are the discovery trail — and
what remained was the honest verification. This session did exactly that:
rebuild , rerun , mutation-check , standalone-check , two adversarial probes
of my own , and this report. The deliverable is `usage_lowering.hpp`
( **104 pinned checks , all passing** ) plus the findings below.

## the task

( the component under test: graph/ssa_destruct.hpp )

A tiny JIT 's lowering pass : a 6-block CFG ( diamond + loop back edge ,
B0->B1/B2 , both arms -> B3 loop head , B3->B4 , B4->B5 exit and e6 B4->B3
back edge ) whose loop-head phis ( x y z ) and one single-pred unpack phi
( v at B5 ) must become per-edge SEQUENTIAL copy programs . Pin and answer ,
hand-derived first : the parallel-copy resolver 's move order on a chain
( far end first — the naive order corrupts a2 ) , the swap-cycle temp
discipline ( save / unwind / restore ) , the 3-rotation , a 7-set
deterministic battery cross-checked against my own cycle decomposition
( moves = kept pairs + cycles , temps = cycles ) , the phi elimination over
the whole CFG ( 11 copies , 1 temp on the back edge , the full flat copy
record ) , the critical-edge gate ( ONLY e6 critical — e5 's single-pred phi
home stays silent ) , the conservative split plan ( which DOES split e5 ) ,
the materialized split graph , and an end-to-end differential : an SSA-form
interpreter vs the destructed interpreter over 8 policies ( branch x trips )
. Oracle : snapshot-parallel simulation vs the engine 's sequential program
, on the pair-dst slots ( temps are scratch — their values may differ ) .

## what I read , in order ( including this continuation )

1. ` test/QUICKSTART.md ` — the 40-line entry : the preamble , the two
   namespaces , the noexcept-callback rule , the honest warnings ( the `~0`
   junk discipline matters for `has_many_valid_indices` below ) .
2. ` test/ALGO.md ` — grepped `### ssa_destruct.hpp` ( lines 2557-2593 ) :
   the four kernels ' contracts , the " VERDICT : canon " , the admitted
   weaknesses ( per-call SCC+sort cost , the self-assign assert hole , the
   critical-gate-vs-unpack-homes asymmetry ) .
3. ` graph/ssa_destruct.hpp ` — the whole file ( 276 lines ) : the gate ,
   the resolver , destroy_ssa , the split plan , the split graph . Then the
   directly-pulled glue as needed : ` graph/csr.hpp ` ( basic_forest_t ,
   make_basic_forest , make_inv_bij , graph_from_sparse_id_edges_t ,
   edge_id_t / bi_edge_id_t , get_edge_to ) , ` graph/scc.hpp ` (
   calculate_strongly_connected_components ) , and ` all_macors.hpp ` 's
   MJZ_IN_DEBUG_MODE gate ( to check what " debug-only " really means for a
   client build ) .
4. This continuation : ` usage_lowering.hpp ` end to end ( 527 lines — the
   comments record the earlier session 's derivation ) , then the
   verification battery below .

## scenario -> library mapping

| scenario step | library face ( file ) |
| --- | --- |
| CFG rows -> CSR + transpose + the succ->pred edge bijection | `make_basic_forest` / `.make_inv_bij` ( csr.hpp ) |
| parallel-copy sequentialization ( chain , swap , rotation , battery ) | `resolve_parallel_copies` ( ssa_destruct.hpp ) |
| the fan-out gate ( >=2 distinct valid targets ) | `has_many_valid_indices` ( ssa_destruct.hpp ) |
| phi elimination over the CFG | `destroy_ssa` ( ssa_destruct.hpp ) |
| critical-edge reporting | `destroy_ssa` 's `critical_edge_callback` ( ssa_destruct.hpp ) |
| per-edge copy programs ( dst , src , edge , phi , var , seq ) | `destroy_ssa` 's `copy_callback` + `temp_callback` ( ssa_destruct.hpp ) |
| phi removal notification | `destroy_ssa` 's `remove_phi_callback` ( ssa_destruct.hpp ) |
| the conservative pre-split plan | `calculate_edge_splits` ( ssa_destruct.hpp ) |
| the materialized split CFG | `calculate_edge_split_graph` ( ssa_destruct.hpp ) |
| the assignment graph + SCCs underneath the resolver | `graph_from_sparse_id_edges_t` + `calculate_strongly_connected_components` ( csr.hpp / scc.hpp , via ssa_destruct.hpp ) |

## what was smooth

- `make_basic_forest` + `.make_inv_bij` gave me the CFG , its transpose , and
  the succ->pred edge bijection in two lines — exactly what `destroy_ssa`
  wants , and the paired `bi_edge_id_t` ( `succ_edge.with_pred(...)` ) rides
  both rows at zero cost . The critical-edge report carries succ_index ,
  pred_index , from and to in ONE id — genuinely pleasant .
- The resolver 's move order is the CLASSICAL answer : a chain emits the far
  end first ( a2<-a1 then a1<-a0 — pinned A2 , and A5 pins that the naive
  order really does corrupt a2 to 10 ) ; each cycle gets exactly one temp ;
  my independent cycle-decomposition oracle ( moves = kept pairs + cycles ,
  temps = cycles ) agreed with the engine on all 7 battery sets including
  the 4-cycle , duplicate sources , and a swap nested inside a chain .
- The self-copy behavior is silent but consistent : `a<-a` is dropped by the
  keep filter , the return count and the cycle formula both ride the KEPT
  pairs — pinned ( B1 battery : 2 moves , none touching slot 4 ) .
- The end-to-end differential is the strongest signal in the file : an
  SSA-form interpreter ( phis read a snapshot on entry ) vs the destructed
  interpreter ( sequential per-edge programs ) produce IDENTICAL transcripts
  over all 8 policies ( branch x 0-3 loop trips ) — E1 — plus hand-derived
  finals ( v == 8 / 9 / 8 ) and transcript length 17 on path b0/i0 .
- The split graph came out exactly as hand-derived : B4 's row rewrites to
  the fresh nodes [6,7] , fresh node 6 falls through to B5 , node 7 loops
  back into B3 , every untouched row survives verbatim , `is_graph()` true .

## what bit me ( diagnostics , wrong turns , silent traps )

1. **THE requires-CLAUSE LIES ABOUT `alloc_temp` 's ARGUMENT TYPE — a real
   library finding ( my probe , this session ) .** The constraint documents
   `alloc_temp` as taking
   `std::ranges::iota_view<uintlen_t, uintlen_t> cycle_locs`
   ( ssa_destruct.hpp:55-63 ) — but the actual call site ( lines 118-121 )
   passes `cycle | std::views::transform(...)` over the REVERSED SCC : a
   `transform_view<reverse_view<subrange<...>>>` , NOT an iota_view . I
   typed my probe callback exactly per the constraint , it PASSED
   constraint checking , and then died deep inside the template :
   ```
   ssa_destruct.hpp:118:38: error: no match for call to
   '(main()::<lambda(std::ranges::iota_view<...>)>)
    (std::ranges::transform_view<std::ranges::reverse_view<...>, ...>)'
   ```
   The workaround is trivial — take `auto&&` ( which is what
   `destroy_ssa` itself , and my usage file , do ) — but a first-timer
   reading the requires-clause as documentation types it wrong and gets a
   wall of template noise instead of a clean constraint message .
   `destroy_ssa` 's `temp_callback` has the same declared-iota_view /
   actually-transform_view mismatch ( line 150 vs the pass-through at
   195-196 ) .
2. **The dst/src reading direction flips between the two callback faces .**
   `emit_move` receives an ARC — `edge_id_t{index , from = SOURCE ,
   to = DEST}` — while `destroy_ssa` 's `copy_callback` receives
   `(dst , src , ...)` with dst FIRST . My resolver harness records
   `move_t{arc.to , arc.from}` while the destruct record stores
   `{dst , src}` — the same datum spelled in opposite orders on two
   faces of the same file . Both are pinned ( A2/A7/A12 vs B3 ) so a
   flip cannot slip through silently .
3. **The save / restore moves ride PSEUDO-ARCS with index = none_v .** The
   temp save is `{none_v , head_var , temp}` ( T<-y ) and the restore is
   `{op_index , temp , dest_var}` ; in `destroy_ssa` 's wrapper a
   none-index arc maps to phi = none_v AND phi_slot = none_v — my flat
   copy record pins the save row as {12 , 9 , 6 , npos , npos , 8} . A
   client that assumes every emitted move has a real phi will index
   phi_row[none_v] — out of bounds .
4. **The critical gate is a CONJUNCTION of three notions** — succ row > 1 ,
   pred row > 1 , AND >= 2 DISTINCT valid targets . The duplicate-target
   subtlety ( the same target twice is NOT fan-out ) is real and pinned
   ( D2 : {3,3} is NOT many-valid ) ; `none_v` junk is skipped ( D4 ) .
   **The asymmetry is the file 's sharpest trap** : an unpack phi at a
   single-pred home ( my B5 , edge e5 ) stays SILENT in the critical gate
   but IS split by `calculate_edge_splits` ' conservative rule ( fan-out
   source + phi target alone ) — pinned as C4 . An adapter that places
   unsplit-edge moves at the FROM 's end must pre-split first or place at
   the TO 's head ; the header banner says so , ALGO.md says so , and now
   my check does too .
5. **The debug invariant is COMPILED OUT in a plain client build .** The
   <=1-assignment-per-SSA-var check ( lines 91-98 ) lives inside
   `if constexpr (MJZ_IN_DEBUG_MODE)` , and `MJZ_IN_DEBUG_MODE` is off
   unless the client defines `_DEBUG` ( or `_CONTAINER_DEBUG_LEVEL > 0` )
   — a plain `-std=c++2a -O0` build never sees it . My probe : with
   `-D_DEBUG` a genuine double assignment ( a<-b ; a<-c ) aborts
   ( exit 134 , " terminate called without an active exception " ) ; with
   no flags the SAME input silently emits 2 moves . And the header 's own
   comment ( line 92 ) admits the hole even when the gate is on :
   `a=a; a=b;` survives ( the keep filter drops a=a before the check
   ever runs — my probe confirms : 1 move , exit 0 ) . " just no
   assert :/ " — the author is honest about it , so I only had to verify
   it .
6. **The resolver 's cycle order is `rcycle | views::reverse` — the SCC 's
   reversed walk — so the " temp spans [ a2 , a1 ] " / " [ y , x ] " order
   my checks pin is an implementation detail of the SCC order .** ALGO
   promises deterministic ( fixed SCC order ) and my pinned orders are
   stable across builds , but a client must not attach semantic meaning
   to which cycle member is the head ( the save target ) .
7. Sandbox logistics that bit ME , not the library : copying only
   `graph/` to a /tmp mutation sandbox fails — `csr.hpp:26` includes
   `../optional_ref.hpp` from the PARENT tree
   ( `fatal error: ../optional_ref.hpp: No such file or directory` ) .
   The mutation check needs a copy of the whole mjz_lib tree . ( The same
   parent-include chain is why the previous rounds noted the lib is not
   relocatable by subdirectory . )

## compile time + warning status

` g++ ( Debian 14.2.0-19 ) -std=c++2a -O0 -Wall -Wextra -I <repo>/mjz_lib `
: **zero warnings** — the driver TU builds in **~4.3 s** ( reproducible :
a second build+run produced byte-identical output , 104/104 , exit 0 ) .
No std include was needed in the driver — `std::printf` , `std::vector` ,
`std::array` all arrive via the lib 's re-export chain , as in the earlier
rounds .

## the pinned facts + results

- **104 numbered pinned checks , 104 PASS / 0 FAIL** , `run_lowering()`
  returns 0 , final line `RESULT: lowering_demo 104 checks , 0 failed` .
  Grouped : A1-A15 the resolver faces ( #1-23 : chain / swap / 3-rotation —
  order , temp count , temp cycle span , snapshot-oracle equality , the
  naive-order corruption pin ) ; B0/B1 the 7-set battery ( #24-53 : moves
  == kept + cycles , temps == cycles , oracle equality , return == moves ,
  the dropped self copy ) ; D1-D5 the fan-out gate ( #54-58 ) ; B1-B8
  destroy_ssa ( #59-80 : 11 copies / 1 temp , the temp id 12 spanning
  [ y , x ] minted on e6 , the full 11-row flat copy record — dst , src ,
  edge , phi , var , seq — the per-edge programs e2/e3/e5/e6 , empty
  e0/e1/e4 , per-edge oracle + cycle counts , exactly one critical edge
  e6=B4->B3 , the removed-phi rows ) ; C1-C9 the split plan + split graph
  ( #81-92 : new node count 8 , exactly e5->6 and e6->7 minted , the five
  plains , the asymmetry pin , 8 nodes / 9 edges , the split callbacks
  {(5,6,7),(6,7,8)} , the rewritten and surviving rows , is_graph ) ;
  E1-E4 the end-to-end differential ( #93-104 : 8 policies SSA-vs-
  destructed identical , the hand-derived finals 8/9/8 , transcript
  length 17 ) .

## the mutation check

Copied the whole mjz_lib tree to /tmp , broke ONE pinned expectation by
deleting the two-line duplicate-target guard ( `if (i == j) continue;` ) in
`has_many_valid_indices` — the exact semantic the D2 check pins . Rebuilt
clean ( zero warnings ) , ran :

- ` [FAIL] #55  D2 gate : duplicate targets {3,3} are NOT many-valid ` —
  exactly the mutated pin fails , the other 103 PASS ;
- final line `RESULT: lowering_demo 104 checks , 1 failed` , process exit
  code **1** ( non-zero ) .

The pristine tree still passes 104/104 with exit 0 . The checks have teeth
— a one-line semantic change in the library is caught by exactly the one
check that pins that behavior .

## the standalone-header check

` #include "graph/ssa_destruct.hpp" ` + an empty `main` , compiled with
` -I <repo>/mjz_lib ` : **compiles clean — exit 0 , zero warnings , ~2.0 s**
( its own include chain — scc.hpp + ssa.hpp — is self-sufficient , no
`alllib.hpp` needed ) . So ssa_destruct.hpp does NOT have the
matching.hpp bug class the previous round found . The one caveat is the
parent-tree chain above : " standalone " here means " no aggregate include
needed " , not " the graph/ directory is relocatable on its own " .

## typos noticed in graph/*.hpp ( not fixed — the author collects these )

- ssa_destruct.hpp:76 : the comment `/*edge_maping*/` spells csr.hpp 's
  actual parameter name — `maping` -> `mapping` ( csr.hpp:1069 , 1076 ,
  1122 ) . ALGO.md records this coinage as RULED/kept , so it is
  load-bearing : listed , not lobbied against .
- ssa_destruct.hpp:92 : " doesnt check " -> "doesn't" ; " but its a
  contract " -> "it's" ; stray double space in " self assigned  a=a; " .
- Still present from my earlier pass ( verified this session by grep ,
  predecessor 's list confirmed ) : csr.hpp:1020-1058 ( + dom.hpp:276 )
  `make_forest_given_parents_includes` / `includes_edge_fn` ->
  "includes" ; dom.hpp:292/303 `scc_forest_with_topological_sequnce` ->
  "sequence" ; idf.hpp:177-367 `definion_range_t` / `definion_range` ->
  "definition" ( ~20 occurrences ) .
- Adjacent ( outside graph/ , in the include chain I had to read ) :
  all_macors.hpp:156/158/163 `STD_DEGUG_MODE` -> "STD_DEBUG_MODE" ( a
  typo'd macro that gates the debug mode — greppability hurts ) ;
  stated_query.hpp:61 " doesnt " -> "doesn't" ( grep-noticed , not read ) .

## verdict + would I use it again

Yes . The out-of-SSA pass is exactly what I want from a lowering utility :
the resolver gave the classical sequentialization on every input I threw at
it ( chain , swap , rotation , 4-cycle , nesting — all matching my own
cycle-decomposition oracle ) , the phi elimination over a real CFG produced
a per-edge copy program whose end-to-end behavior is byte-identical to the
SSA form across all 8 execution policies , and the split plan/graph pair
caught the single-pred-phi subtlety I would otherwise have shipped wrong .
The costs : the requires-clause that documents the wrong callback argument
type ( found by typing it as documented — use `auto&&` ) , the
dst-first/src-first flip between the two callback faces , the none_v
pseudo-arcs for save/restore , and the debug-only invariant that a plain
client build compiles out entirely . All four are now pinned in my usage
header so they cannot bite me again . I would use ssa_destruct.hpp again ,
with `destroy_ssa` + `calculate_edge_split_graph` as my default
out-of-SSA pipeline .
