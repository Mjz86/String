TASK ID: other-components-2/8 (recycle, rdeps_query.hpp)

I am the same first-time user of this library, continuing a session that was cut
off. The deliverable `usage_recycle.hpp` ( a package-registry impact-analysis
workbench over `graph/rdeps_query.hpp` , the node-recycling unidirectional DAG )
already existed from my earlier session; this continuation is the honest
verification pass — re-reading the docs and the header myself, building ,
running , mutating , standalone-checking — and this report.

## the task

( the component under test : `graph/rdeps_query.hpp` —
`basic_unsafe_uni_dependency_graph_base_t` , " unsafe unidirectional DAG
variant , it does node recycling " )

The scenario : a package registry over a long editing session. 12 packages ,
29 dependency pairs ; `make_edge(P, D)` means " D depends on P " ( P 's slab
lists P 's dependents , D 's in-degree counts unmet providers ). Pinned and
hand-derived first , everything cross-checked against a naive oracle ( plain
BFS closures + a plain Kahn wave loop over the raw pair rows , never touching
the engine ) :

- the registry snapshot ( in-degrees , per-package dependents slabs in
  insertion order ) ;
- the re-test set ( reverse closure of orm ) and what orm needs ( forward
  closure ) ;
- a FULL resolution run with every wave pinned + the return code ;
- the recycling story : `defuse_and_free` archives slots , `make_node` /
  `make_nodes` reuse them LIFO , `node_size_limit` vs `node_count` , growth
  only on fresh allocs ;
- an INTERRUPTED session ( `run_all_callback(3)` ) and its fail view ;
- a mid-session selective archive via `run_one_callback` ( strand one
  package , manually archive it ) ;
- new packages landing on the recycled slots ( ids 7/6/5 reused by
  metrics/web/mobile ) and the resume run to completion ;
- a `defuse_and_yield` micro-session ( the non-freeing defuse ) .

## what I read , in order ( including this continuation )

Prior session ( the trail preserved in the usage file 's own comments ) :
QUICKSTART.md , the ALGO.md rdeps section , `rdeps_query.hpp` itself , and the
udeps parent for the contract split. This continuation re-did the reading so I
could describe the friction honestly rather than from memory :

1. ` test/QUICKSTART.md ` — the preamble ( `mjz::graph_ns` ) , the
   noexcept-callback rule , the honest-warnings list ( none of the lazy-view /
   padding traps apply here , but the callback rule does ) .
2. ` test/ALGO.md ` grepped `### rdeps_query.hpp` ( lines 1726-1798 ) — the
   blunt verdict " partial-to-off " , the fork-of-udeps divergence list ( the
   assert-then-continue error policy , no is_inbounds , is_failed ≡
   is_unresolved , " yield " spelling claim ) .
3. ` test/ALGO.md ` `### udeps_query.hpp` ( lines 1641-1724 ) — read because
   rdeps ' contract only makes sense against its CHECKED twin : udeps '
   `query`/`get_node` are bounds-checked ( optional returns ) where rdeps '
   same-named faces are not , and udeps ' `defuse_resolution` early-returns
   false where rdeps asserts .
4. ` graph/rdeps_query.hpp ` in full ( 401 lines ) — the 2-bit
   state-mask node , the single-direction slab store , the free list , the
   wave runner .
5. ` asserts.hpp ` ( trust levels ) — to pin down what
   ` asserts(asserts.assume_rn, false) ` actually does : `assume_rn` is trust
   level 0 vs the debug gate 4 ( `MJZ_assert_TRUST_LEVEL_` ) , so in a default
   release build a violated assumption becomes `MJZ_JUST_ASSUME_(false)` +
   `force_unreachable` — UB — and in debug a panic . Either way there is NO
   recoverable error return .
6. Typo-sweep greps across `graph/*.hpp` ( for the author 's collection ,
   below ) .

## scenario -> library mapping

| scenario step | library face ( file : line ) |
| --- | --- |
| the registry type | `basic_unsafe_uni_dependency_graph_base_t<version_t{}>` ( rdeps_query.hpp:35 ) |
| pre-size nodes + edges | `reserve(node, edge)` ( :259 ) , `make_nodes(span)` ( :314 ) |
| " D depends on P " | `make_edge(P, D)` ( :298 — provider first , dependent second , inc_degree on the dependent ) |
| unmet-provider counts | `get_node(id).in_degree()` ( :264 , udeps ' packed counting-down degree ) |
| direct dependents ( insertion order ) | `get_node_cref(id).get_connections(get_connections_view())` ( :275 / :387 ) |
| re-test set ( who transitively depends on X ) | engine slab scan over the connection views ( the uni graph 's native direction — no library closure face ) |
| what X needs ( forward closure ) | NOT STORED — transpose scan over all slabs ( no library face ) |
| ready-to-build seeds | `seed_all_nodes()` ( :337 ) |
| try to build one package now | `query(id)` ( :81 , UNCHECKED — can_trigger → actively_trigger + apply-list append ) |
| parallel build waves | `run_all_callback(limit, fn)` ( :373 ) / `run_one_callback(fn)` ( :361 ) |
| package completed ( archive slot ) | `defuse_and_free(id)` ( :329 → defuse_resolution(id, true) ) |
| completed but keep it live | `defuse_and_yield(id)` ( :333 → defuse_resolution(id, false) ) |
| stranded / unfinished set | `is_unresolved(i)` ( :345 ) , `is_failed(i)` ( :349 , an ALIAS of is_unresolved ) , `view_all_fail_ids()` ( :353 ) |
| new packages on recycled slots | `make_node()` ( :304 ) / `make_nodes(span)` ( :314 ) over `m_free_list` |
| live vs allocated counts | `node_count()` ( :271 ) vs `node_size_limit()` ( :268 ) |
| full teardown | `clear()` ( :391 , also clears the free list ) |

## what was smooth

- The wave machine is a pleasure : `seed_all_nodes()` then
  `run_all_callback(limit, fn)` and the callback receives a span-view of the
  wave 's ids . Deterministic , and my naive Kahn oracle agreed with the
  engine ORDER-EXACTLY on every wave of three different runs ( full ,
  interrupted+selective , resume ) — a strong internal-consistency signal .
- The recycling is real allocation discipline : after the interrupted session ,
  three new packages landed on the freed slots with `node_size_limit` staying
  at 12 ( zero growth ) — the exact niche this variant exists for .
- The packed node ( 2-bit state mask + counting-down degree in ONE
  uintlen_t ) is elegant ; `can_trigger()`/`is_complete()` make the wave
  preconditions obvious once you 've read the four states .
- One-directional storage is exactly right for the registry scenario : the
  re-test set ( reverse closure ) is a plain slab scan , no transpose needed .
- 401 lines , one struct , no hidden machinery — small enough to hold in
  your head after one reading .

## what bit me ( diagnostics , wrong turns , silent traps )

1. **" unsafe " is documented ONLY in the struct banner comment** ( line 32 )
   . There is no `is_inbounds()` , `get_node()` indexes `m_nodes[i.index()]`
   directly returning a copy ( :264 ) , `query()` is unchecked ( :81 ) — and
   the sibling udeps has SAME-NAMED CHECKED faces ( udeps `query` :529 ,
   `get_node` returning optional ) . Same name , different safety across the
   family is the worst kind of API asymmetry ; I avoided OOB only because I
   read the header first . Nothing in the API would have warned me .
2. **`is_failed` silently means `is_unresolved`** ( :349-351 ) — different
   semantics from udeps ' `is_failed` ( unrecoverable || unresolved&flag ) .
   In rdeps a FREED slot reads complete ( sentinel + degree 0 ) , so the
   fail view lists exactly the live-not-complete nodes — correct here , but
   the name collision across siblings is a porting trap ( pinned checks
   23-25 ) .
3. **`run_all_callback` returns the REMAINING limit , not the wave count**
   ( :373-385 : `while (limit && run_resolution_queries(fn)) limit--; return
   limit;` ) . Budget 100 over 7 non-empty waves → returns 93 ; exhausted 3
   → 0 ; budget 5 over 2 waves → 3 . And the loop only stops after seeing an
   EMPTY wave ( or the limit ) , so the callback runs waves+1 times with a
   trailing empty view — my recorder pinned that ( checks 10 , 40 , 46 ) .
4. **`make_nodes` ordering is fresh-FIRST-then-recycled-LIFO** ( :314-327 ) :
   `alloc_size = out.size() - min(free_list, out.size())` ; fresh ids fill
   the PREFIX , then recycled ids pop `m_free_list.back()` ( LIFO = reverse
   completion order ) . My batch of 12 over a 7-deep free list came out
   {12,13,14,15,16,6,5,4,3,2,1,0} — pinned ( check 18 ) . ALGO admits "
   recycled and fresh ids interleave in an order callers may not expect ; no
   doc " — confirmed first-hand .
5. **ID REUSE is the recycling contract 's sharp edge** : after
   `defuse_and_free` the slot id returns to the free list and `make_node`
   hands it to a DIFFERENT package ( cache 's slot 7 → metrics , auth 's 6 →
   web , orm 's 5 → mobile ) . Any `node_id_t` cached across a free is
   silently stale . My session pins slots 5/6/7 completing TWICE ( two lives )
   and the final visit order [0..10 , 7 , 11 , 6 , 5] ( check 43 ) .
6. **`node_count()` vs `node_size_limit()`** : live vs allocated . All 12
   freed → node_count 0 with node_size_limit still 12 ; growth happens only
   when the free list is empty ( 12→17 on a 12-batch with 7 slots free ) ;
   `clear()` zeroes both . Two names for what other variants call one thing .
7. **`defuse_and_yield` does NOT free** : and_free=false maps to
   {as_complete=false, query_me=true, query_deps=false} ( :90-92 ) — the node
   defuses passive → READY and is re-queued into the apply list . The
   micro-session shows A revisited ( waves [A][B][] , check 45-46 ) . The
   three-flag tuple of udeps collapsed into one bool with no doc of the
   mapping .
8. **The error policy : assert-then-continue where udeps returns false** .
   A bad defuse does `asserts(asserts.assume_rn, false)` and KEEPS GOING
   ( :130 ) where udeps ' same kernel early-returns false . I chased
   asserts.hpp : assume_rn is trust 0 < debug gate 4 , so a release build
   turns the violated assumption into unreachable-UB and debug into a panic —
   in BOTH cases there is no recoverable error path . The same algorithm
   family has two different release behaviors for the same contract
   violation . ( I did not and would not pin this — it 's UB , not a testable
   face . )
9. **`seed_all_nodes()` iterates ALL slots including sentinels** ( :339 :
   `i < m.m_nodes.size()` ) , safe only because the sentinel state fails
   `can_trigger()` — safe by accident of the 2-bit encoding ( ALGO 's words ,
   confirmed by my re-seed pin : the interrupted registry re-seeds 0 because
   queued nodes are ACTIVE , not ready , and the rest still has degree ) .
10. **No forward-closure face** : the uni graph stores one direction only ;
    " what does orm need " is a transpose scan over every slab ( O(V+E) per
    query in my naive version ) . Right for a registry ( reverse queries are
    native ) , but a first-timer looks for the twin face and won 't find it .
11. Not the library , worth recording : my check DESCRIPTIONS containing
    `[http,db]` / `[metrics,app]` / `[mobile]` had their `[` + first letter
    eaten in one terminal capture — an ANSI-filter artifact of the display
    layer . `od -c` on the program 's actual output file confirmed the bytes
    are correct . Trust the file , not the terminal .

Honest note : this continuation found ZERO failing checks — 46/46 on the
first run . I re-derived the trickiest pins ( LIFO pops 11/10/9 , the
fresh-first batch , the remaining-limit returns , the trailing empty wave )
against the header before running and they all matched the earlier session 's
pins .

## compile time + warnings

` g++ ( Debian 14.2.0-19 ) -std=c++2a -O0 -Wall -Wextra -I
<repo>/mjz_lib ` : **zero warnings** ( 0 bytes of stderr ) , ~**3.7 s** per
TU ( -O2 : ~3.4 s , also zero warnings ) . The usage file needs no std
includes — `std::printf` / `std::vector` / `std::span` arrive via the lib 's
re-export chain ( rdeps_query.hpp → udeps_query.hpp → csr/base → the
import_std_ chain ) .

## pinned facts + results

- **46 numbered pinned checks , 46 PASS / 0 FAIL** , `run_recycle()` returns
  0 , final line `RESULT: recycle workbench -- 46/46 pinned facts PASS,
  0 FAIL` ( `usage_recycle.hpp` , 439 lines ) .
- Groups : A registry snapshot ( 1-8 ) , B the full resolution run with
  wave pins + oracle cross-check + topological-order pin ( 9-15 ) , C the
  recycling story ( 16-20 ) , D the interrupted session + fail view ( 21-28 ) ,
  E the mid-session selective archive ( 29-33 ) , F new packages on recycled
  slots ( 34-39 ) , G the resume run to completion ( 40-43 ) , H the
  `defuse_and_yield` micro-session ( 44-46 ) .

## mutation check

Copied `usage_recycle.hpp` to /tmp , broke ONE pinned expectation
( `pinned_rdeps_of_orm[4] = {8, 9, 10, 11}` → `{8, 9, 10, 12}` — the
reverse closure of orm ) . Recompiled clean , ran :

- ` [FAIL] check  5 : reverse closure of orm ( engine connection views ) == … `
  and ` [FAIL] check  6 : reverse closure of orm ( oracle over raw rows ) == … `
  — one mutation , TWO failures , because the pin feeds both the engine-view
  check and the oracle cross-check : the oracle design has teeth .
- `RESULT: … 44/46 pinned facts PASS, 2 FAIL` , process exit code **2**
  ( non-zero ) .
- The pristine header in `agents_stage/` still passes 46/46 with exit 0
  ( re-verified after the mutation run ) .

## standalone-header check

A TU with ONLY `#include "graph/rdeps_query.hpp"` + an empty `main` , same
flags , `-I <repo>/mjz_lib` : **compiles clean — exit 0 , zero warnings** .
No missing-include bug of the class a previous round found in matching.hpp .

## typos noticed in graph/*.hpp ( not fixed — the author collects these )

- rdeps_query.hpp:154-159 — `exeute` → " execute " ( local bool in
  `defuse_resolution` , one decl + three uses ; THE file under test ) .
- udeps_query.hpp:88-103 , 268-274 — `exeute` → " execute " ( parameter +
  locals ; the rdeps clone inherited the misspelling from its parent ) .
- udeps_query.hpp:91, 97, 101, 103 ; deps_query.hpp:94, 95, 137, 157, 158,
  159, 160, 198, 204, 219, 227, 350, 370, 371 ; bdeps_query.hpp:76, 97 ;
  csr.hpp:265 — `bit_branchless_teranary` → " ternary " ( defined outside
  graph/ — memories.hpp / byte_str/string_abi.hpp — but every graph use
  carries the misspelling ) .
- csr.hpp:1020, 1021, 1023, 1032, 1047, 1058 ( + the caller dom.hpp:276 ) —
  `make_forest_given_parents_includes` / `includes_edge_fn` → " includes "
  ( load-bearing PUBLIC name ; already flagged in the phis round ,
  re-confirmed ) .
- stated_query.hpp:270, 273-275, 357, 359-361 — `please_optimize_emplaceback`
  → " emplace_back " ( variable name ) .
- rdeps_query.hpp:208, 217 ; udeps_query.hpp:137, 145, 342, 351, 422, 442,
  452, 461 ; deps_query.hpp:234, 246, 307, 316, 628, 648, 658, 666 ;
  dot.hpp:55, 69 — `fmt_litteral_ns` → " literal " ( bstr namespace ,
  used not defined inside graph/ ) .
- adjacent ( test/ALGO.md , not an hpp ) : line 1785 's sentence `"yield" is
  a misspelling of "yield"` is self-garbled — the header 's actual name
  `defuse_and_yield` ( rdeps_query.hpp:333 ) is spelled CORRECTLY , so either
  the typo the ALGO author meant to report was lost , or the ALGO sentence
  itself is the typo . The section intro ( line 1727 ) repeats the claim .

## verdict + would I use it again

A qualified yes , with my eyes open . The parts that matter for my scenario
were flawless : the wave machinery is deterministic and matched a naive Kahn
oracle order-exactly across three different runs , and the slot recycling
genuinely delivered zero-growth reuse ( three new packages on freed slots ,
`node_size_limit` flat at 12 ) — no other member of this family does that ,
and for a long-running registry with churn that is the whole point . But
rdeps is the honest " unsafe " sibling : no bounds checking anywhere ( and
the checked/unchecked split is invisible at the call site — the same-named
udeps faces ARE checked ) , `is_failed` silently meaning `is_unresolved` ,
no recoverable error path ( assert-then-UB where udeps returns false ) , the
fresh-first/LIFO batch ordering , and no forward-closure face . If I only
needed the wave scheduler I would reach for udeps_query.hpp ; for the
recycling niche I would use rdeps again — wrapped in my own bounds-checked
facade , with the 46 pins of this workbench as my regression net .
