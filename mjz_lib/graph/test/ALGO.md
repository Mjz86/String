# ALGO -- the graph lib function catalog ( fix branch )

every NON-TEST function in `mjz_lib/graph/` ( the 49 root headers + the 33
`opt/` headers ) , catalogued for the standing review task : summary ,
time complexity , strengths / weaknesses , author style alignment . PURE
FUNCTION DOC -- the improvement todos and the cross-file ledger live in
CONTINUE.md ( the review state ) , not here .

how to read an entry :

- `origin: main` -- the file was born on the author 's main branch : the
 STYLE REFERENCE ( not automatically 100 % aligned -- some of these are
 "just low level" substrate ; the entry says which ).
- `origin: fix` -- born on the fix branch : a REVIEW TARGET ( the open
 improvements live in CONTINUE.md 's todo ledger ).
- every origin label is VERIFIED against the branch trees : the
 main-born files exist on origin/main , the fix-born files do not
 ( 78 labels , 0 mislabels , the git ls-tree check ).
- `style: canon | partial | off` -- alignment against the canon below.
- complexity is QUOTED from the file 's own doc banner when one exists ,
 otherwise marked `derived` from the actual loop structure. nothing is
 invented ; uncertain claims say so in the entry.

## the canon ( the main-branch style , as observed )

- `template <version_t version_v = version_t{},...>` first ; `MJZ_CX_FN` constexpr ;
 `noexcept` everywhere ; requires-clauses that DOCUMENT the callback
 contracts ( `{ cb(+a, +b) } noexcept; ` ) . THE DEFAULT FAMILY : EVERY
 defaultable face carries `= version_t{}` ( the version_v-default round
 swept 266 seats across the 53 headers -- plain calls now compile , the
 ux plain-call probe pins 13 families ) ; the non-defaulted leftovers are
 C++-structural only -- multi-param class/alias templates with a
 non-defaulted trailing param ( the trailing rule ) , the concepts , the
 out-of-line member restatements ( the primary declaration owns it ) , and
 opt/apply.hpp 's versioned twin ( a default would make bare calls
 ambiguous against the unversioned twin ) .
- callback-driven kernels + thin "plain faces" that dummy the events.
- the CSR discipline : `basic_forest_t` ( flat `edges` + `nodes_index`
 offsets , csr.hpp ) ; AN EDGE IS IDENTIFIED BY ITS FLAT CSR INDEX --
 never by a `{from,to}` struct pair ; the canonical identity is the
 `edge_id_t<version_v>` triple ( `{ index , from , to }` , csr.hpp ) and
 the `edge_range()` row views hand it out whole ; `basic_index_range_t`
 row views ; `none_v` sentinel.
- client-provided output storage named by init contract ( `zero_init_*` ,
 `uninit_*` ) ; small result structs by value ; single flat arenas ,
 packed words , inline capacities -- allocation optimization is a style
 rule , not an afterthought.
- C++20 ranges / views pipelines ( `std::views::iota` , `transform` ) ,
 spans , `uintlen_t` / `intlen_t` index discipline.
- naming : snake_case ; `calculate_*` ( compute + return ) , `make_*`
 ( build ) , `for_each_*` ( stream ) , `run_*` ( stateful driver ) ;
 types `*_t` ; internals trailing `_` or the `detail` namespace ; doc
 banners with determinism notes.
- THE TWO-TIER JUNK DISCIPLINE ( the s59/s63 resolution ) : a kernel
 either CARRIES its own junk guards ( `v >= n` / `none_v` skips -- the
 fuzzer then feeds it junk rows ) or is a CLEAN-ROWS CONTRACT kernel (
 junk targets are UB by contract , the delegation hits UB first , the
 provably-dead guards were removed in the s63 round ). an unguarded
 kernel next to guarded siblings in the SAME file is an inconsistency ,
 not a style choice.

the canonical building blocks ( " the existing ones " -- reuse before
hand-rolling ) : `basic_forest_t` + the make / transform / compress /
filter family ( csr.hpp ) ; `dedup_worklist_t` ( use_lists.hpp -- its own
banner : " every hand-rolled `work + in_work + push + for ( head... ) `
dance rides this one " ) ; `event_use_lists_t` ( use_lists.hpp ) ;
`basic_once_worklist_t` / the ring ( base.hpp ) ; the BFS / DFS interval
/ unreducible kernels ( search.hpp ) ; `calculate_dominators_*` ( dom.hpp
) ; `calculate_strongly_connected_components*` ( scc.hpp ) ; the Kahn
family ( toposort.hpp ) ; `disjoint_set_union_t` ( dsu.hpp ) ; the
dependency-graph family ( deps_query.hpp / stated_query.hpp ).

## the file map ( origin )

- main ( 26 ) : algo , alllib , base , bdeps , bijective , cd , color ,
 csr , deps , dijkstra , dom , dot , dsu , idf , loop , optimize ,
 rdeps , reach , scc , search , sequence , ssa ,
 ssa_destruct , stated , udeps ( + scheduler.md ).
- fix ( 54 , ALL under `graph/opt/` ) : ai , alias , alllib , apply ,
 base , biconnect , bits , census , cfg , constraints , cse , cut ,
 dependence , distances , divcert , dse , edge , equi , escape , euler ,
 fix , flow , hoist , interval , inv , ipa , layout , layoutb , lca , lcm ,
 lcssa , linform , liveness , mark , matching , mem , mst , pressure ,
 region , ren , rmas , route , sccp , schedule , semicolor , shape ,
 shrinkwrap , split , ssa_debug , ssa_opt , structure , use_lists , vn .
- fix , under `graph/` ( the 62efa30 breakdown + the author 's fold +
 the ecf9743 remainder ) : fold ( the equal-expression grouping ) +
 the six ssa family headers ( ssa_phi_placement / ssa_events /
 ssa_rename / ssa_edge_class / ssa_copy_propagate / ssa_live ) +
 the fourteen breakdown-remainder family headers ( search :
 search_breadth_first / search_depth_first /
 search_dominance_intervals / search_unreducibles ; toposort :
 toposort_scc / toposort_acyclic ; dijkstra : dijkstra_shortest_path /
 dijkstra_A_start ; idf : idf_frontiers / idf_iterated ; dom :
 dom_dominators / dom_forest ; scc : scc_components / scc_analysis )
 -- each self-contained , each reachable standalone with NO -I flags ,
 the parent headers stay the aggregates ( reach.hpp RETIRED from the
 breakdown : reachability_checker_t is ONE struct , not a function
 family -- the split would break the type itself ) .
- RETIRED ( the entries below keep their markers ) : idfscc ( merged
 into idf.hpp + ssa.hpp ) , inverse . ( ssa_rename was here : the
 carrier is BACK -- it now carries ssa.hpp 's rename family , see
 group 4 . )
- every fix-born file under `graph/opt/` lives in the `opt_ns` namespace (
 the non-author home ) ; the fix-born headers at `graph/` root ( fold +
 the six ssa family headers ) live in `graph_ns` .
- everything under `graph/test/` is test material and is NOT catalogued
 here.

THE FUZZ-COVERAGE RULING ( the aaf57dd ask ) : the catalog 's every
non-test function is now MEANINGFULLY covered -- directly ( its own
fuzz checks , the entry 's "verified" field names the round ) , or
through a fuzzed public face ( the deps-family variants ' internals
ride s27 's engines -- make_edge_impl / query / defuse / run_one /
the free lists all fire under the variant harnesses ; the detail::
walkers of euler / flow / matching / biconnect / rmas ride their
fuzzed plain faces ; the dsu / reach member accessors ride their
public engines ; ssa 's rename_ssa_callbacks rides s04 's rename_ssa
and s06 's uninitialized-read walk ; the sccp engine members ride
s08 's propagation ) . NOT covered by design : the debug printers (
format_node_state / state_to_str / format_graph_state -- no
algorithmic content ) , the prefetch hints ( no observable semantics )
, and the deprecated dom face ( calculate_dominators_given_sorted_sccs_
from_entry -- MJZ_DEPRECATED_R , the from_entries twin is the fuzzed
canon ) . the rounds : s45f ( the undirect forest ) , s77 ( the dse +
region gaps ) , s78 ( the invariant ) , s79 ( the opt value faces ) ,
s80 ( the opt table faces ) , s81 ( the csr direct faces ) , s82 ( the
leftovers -- ssa / eliminations / the classifier / the word stack ) ,
s83 ( the events twins ) .

## group 1 -- the substrate ( csr / base / bijective / algo / dsu / dot )

### csr.hpp -- origin: main
The canonical CSR substrate of the whole lib: `basic_forest_t<version_v, T>` (flat `edges` + `nodes_index` offsets, edge = flat CSR index), lazy row-view plumbing (`iota`/`transform` pipelines), from/to lookup by flat edge index, the permutation family (`transform*`, `inv_transform*`, `transform_remap`, `compress_nodes`, `filter_edges`), the counting-sort inversion kernels (`make_basic_inv_forest_callbacked` + plain faces + bijection/data-carrying variants), parent-array forest building, and named-id (sparse var) graph construction. THE ID FAMILY LIVES HERE ( top of the file 's completion of the author 's 0fb483a sketch ) : `edge_id_t` , `bi_edge_id_t` ( the paired succ / pred arc ) , `weighted_edge_id_t` / `weighted_bi_edge_id_t` ( the weight riding the id ) -- every kind binds structurally , converts explicitly to the narrower kinds , and enriches via `with_pred` / `with_weight` . every kind carries the unary `operator+` returning `*this` by value -- the prvalue-copy idiom the scalar callback sites already used ( `+node` , `+depth` ) , now available to the id sites : a kernel firing `callback(+edge_id)` hands the client a COPY , never a reference into the walk 's locals . Style verdict: **canon** — this file *is* the CSR canon the review is judged against (callback-driven kernel + dummy'd plain faces, requires-clauses documenting callback contracts, `version_v` first, `MJZ_CX_FN`, `noexcept` everywhere, reserves everywhere); deductions are cosmetic ( the kept coinages `traversal_result_t`/`includes`/`maping` -- the author 's names , ruled ; `param_callback` was the fixed `pram_callack` ) and a few missing junk guards noted below.

NOTE : the user-facing entry doc is graph/QUICKSTART.md ( the eight-user round 's 8/8 ask -- the 40-line build -> condensation -> waves walk + the honest warnings ) ; this file remains the reviewer 's catalog .

**codegen ( gcc-14 -O3 + clang-19 -O3 , the g1_substrate harness ) :** the counting-fill discipline ( count -> prefix -> fill ) compiles exactly as designed : the plain builder is a two-loop linear copy ( gcc 50 insns , 2 loops , 3 calls -- the vector growth only ; clang 47/2/3 same shape ) , the transpose twin pays the second row pass with its prefix vectorized in gcc ( 311 insns , 26 xmm -- the count loop folds to vector adds ) , and the undirect/filtered faces stay in the same 50-250-insn class ( the junk guards fold to one compare-and-skip per edge ) . canonicalize is the honest outlier : gcc pastes sort + dedup + compaction into one 754-insn / 45-loop body ( 114 jcc -- the sort 's own branches ) while clang keeps a 56-insn wrapper with the kernel as a separate weak body ( the outlining itself is taste , the shape matches ) . the is_graph / is_canon / sorted-unique check family is the vectorized win : the sortedness sweep folds to ymm compares under gcc ( 100 vec insns of 814 ) vs clang 's 21 -- both linear , gcc 's is wider . verdict : good -- the CSR substrate sits at its O(V+E) streaming floor in both compilers ; the only non-linear corner ( canonicalize 's sort ) is the algorithm 's own cost , not the codegen 's .

NOTE : the line refs below are the CURRENT files ( re-anchored this round over csr / scc / the deps family renames -- the author 's 5896cfe reshuffle of the struct head + the *_query / toposort file renames had drifted them ).

NOTE ( the author 's 9973b94 , per his 711c07e " btw document stuff! " ) : the round 's own tree changes beyond the graph slice -- ` basic_index_range_t ` gained the default template argument ( ` version_v = version_t{} ` , versions.hpp -- the ` basic_index_range_t<> ` spelling now compiles , closing the same class as the traversal_result_t / scc_analysis_t defaults the b39eb3c round paid ) ; ` import_std_.hpp ` gained ` <compare> ` + ` <initializer_list> ` + ` <iostream> ` ( the usage TUs ' std needs now ride the lib 's own import -- the graph/test files include ONLY graph/*.hpp headers , the author himself stripped the direct std includes from every usage file + graph_user.hpp in 9973b94 ) ; the color.hpp family 's ` graph ` parameters renamed ` undirected_graph ` ( the undirected-mirror contract carried in the name -- the entries below note it ) ; the is_canon_graph / is_sorted_unique_graph pair gained the ` can_have_equal_edges ` flag ( the entry below ) . his .gitignore kept its ` # ` line-count churn ( the 557169d sweep then deleted the 26 trailing ones ) .

#### `basic_forest_t::invariant()` -- line 206
- summary: the CSR shape predicate in one pass: an empty node list answers "no edges"; `nodes_index[0] == 0`; the LAST offset never exceeds `edge_count`; the offsets are sorted ( `std::ranges::is_sorted` ) -- together exactly the row-start discipline every kernel here assumes. Added by the author ( 9bf443d " invariant " ) after the catalog 's first pass.
- complexity: O(V) ( one is_sorted sweep over `nodes_index` ).
- strengths: the whole CSR contract as ONE constexpr bool -- every consumer 's assert/test can ride it ; the empty-forest arm first ( `0 == nc` implies `0 == ec` ) is the degenerate face the fuzzer 's s59 round feeds.
- weaknesses: the explicit last-offset check reads redundant at first blush ( sorted + `nodes_index[0]==0` cover every row start but the last ) -- it is not , it is the one the sortedness sweep cannot see.
- style: canon -- the author 's own small value kernel.
- verified: the s78 round ( the author 's dc7b7df ask ) -- the constructive guarantee ( make_basic_forest 's output answers true always ) + the brute twin of the four checks against the mutation battery ( the row-0 arm , the tail arm , the sortedness arm , the interior bump ) and the two empty faces , every answer twin-identical , 3x200 iterations clean .

#### `index_range_shrink_to_impl_(obj, sz)` -- line 141 ( the author 's 5896cfe )
- summary: the one spelling of " cut this index range down to n entries " the in-place compaction kernels ( `canonicalize` / `graphize` ) ride : `obj.resize(sz)` when the storage has it , the `obj = obj.subspan(0, sz)` assignment when it is a span , the client 's `user_index_range_shrink_to_impl_(obj, sz)` found by ADL when neither , `-1` when nothing fits.
- complexity: O(1) + the underlying shrink ( resize keeps the buffer , subspan re-points , the user hook is the client 's own ).
- strengths: the four faces dispatch on requires-clauses -- the contract IS the dispatch ; the user hook extends the in-place compaction to any client storage without touching the lib.
- weaknesses: the `-1` arm is a dead letter for the compaction kernels ( their requires-clauses demand the void shrink -- the fallback only answers direct calls ) ; the user-hook name is a customization point with no banner -- this entry is that note.
- style: canon -- the requires-clause ladder.
- verified: s90 ( the resize face on a vector , the subspan face on a span , the user hook on a hook-only type , the -1 on a dead type ).

#### `basic_forest_t::is_graph()` -- line 219 ( the author 's 5896cfe )
- summary: `invariant()` AND every row entry a valid target ( `< node_count` ) -- the junk predicate the verbatim-copy builders leave unchecked ; the plain row loop with the early exit on the first junk entry.
- complexity: O(V+E) worst case , O(first junk entry) when one rides.
- strengths: the predicate the transpose kernels need before they index rows by target ; the early exit -- the first junk target answers without the rest of the sweep ; empty rows ride the same loop free.
- style: canon.
- verified: s90 ( the brute junk scan vs the predicate on the dirty draws : junk targets + none_v padding + dups , the degenerate shapes ).

#### `basic_forest_t::is_canon_graph(bool can_have_equal_edges = true)` / `is_sorted_unique_graph(bool can_have_equal_edges = false)` -- lines 233 / 236 ( the author 's 5896cfe , the parallel-arc flag his 9973b94 )
- summary: `is_canon_graph` forwards to `is_sorted_unique_graph` : `invariant()` AND every entry a valid target AND every row sorted -- the strictness rides the comparator trick : with `can_have_equal_edges == false` ( is_sorted_unique_graph 's default ) `is_sorted(row, std::less_equal{})` rejects equal neighbors ( one sweep answers sorted-AND-unique without the adjacent_find second pass ) ; with `can_have_equal_edges == true` ( is_canon_graph 's default ) `is_sorted(row, std::less{})` allows equal neighbors -- sorted-WITH-parallels counts as canonical , answering the fiber user 's flag . the reversed-view head read is the row 's max for the junk check.
- complexity: O(V+E).
- strengths: the predicate states exactly what `canonicalize()` produces -- the producer / checker pair ; the comparator trick is one sweep ; the 9973b94 flag makes the canon verdict parallel-arc-honest ( a canonicalized graph with duplicate arcs IS canon under the new default ) .
- weaknesses: the two defaults point OPPOSITE ways ( canon allows parallels by default , the strict face does not ) -- the entry is the note that says so.
- style: canon.
- verified: s90 ( the strictly-increasing brute oracle on the dirty draws , the post-canonicalize flag pair ) + the 9973b94 re-read of the flag 's semantics .

#### `basic_forest_t::is_undirected_graph(bool can_have_equal_edges = false)` -- line 259 ( the author 's 5896cfe )
- summary: the symmetric-mirror predicate : `invariant()` AND every arc u -> to has its reverse incidence in to 's row -- `count(get_toes_of(to), u)` over the raw ( unsorted ) row ; a zero count answers false ( the missing mirror ) , and with `can_have_equal_edges == false` a count over one answers false too ( the multiplicity mismatch -- u -> to twice mirrored once is NOT simple-undirected ) . every junk target answers false first ( the row walk checks `to < node_count` before the reverse probe ).
- complexity: O ( V + E · max-deg ) worst case -- the reverse probe walks the FULL target row every time ( a star graph pays O ( V · E ) ) ; the early exit on the first missing mirror keeps the typical case one walk per arc.
- strengths: works on UNSORTED rows ( the plain mirror check the mechanical builders answer ) ; the multiplicity-honest simple-undirected verdict ( the default ) ; the junk check rides the same loop.
- weaknesses: the reverse probe is a linear count -- the make_inv + lockstep-merge spell ( one O ( V+E ) transpose , both rows walked in step , multiplicity-honest ) is the O ( V+E ) answer the sorted twin approximates ; zero in-tree callers today ( the author 's 557169d question -- the design call is his ) .
- style: canon -- the predicate family 's plain member.
- verified: the s90 round 's mirror oracle on the symmetric shapes ( the plain builders ' symmetric-closure answers answer true , one-sided deletions answer false ) .

#### `basic_forest_t::is_canon_undirected_graph(bool can_have_equal_edges = false)` / `is_sorted_unique_undirected_graph(bool can_have_equal_edges = false)` -- lines 281 / 284 ( the author 's 5896cfe )
- summary: the canonical twin : forwards to `is_sorted_unique_graph` ( every row sorted -- with the parallel-arc flag choosing the comparator ) then the same mirror walk with `equal_range` over the SORTED target row ( the binary-search reverse probe , no full-row count ) ; the same zero / multiplicity verdicts as the plain face.
- complexity: O ( V + E · log ( max-deg ) ) worst case ( the sortedness sweep + the per-arc equal_range probes ) -- the sorted rows ' discount over the plain face 's linear count.
- strengths: the probe the canonical form buys ( equal_range vs count ) ; the same parallel-arc flag contract as the directed pair.
- weaknesses: the sortedness precondition ( the plain face answers the UNSORTED build -- this pair does not ) ; zero in-tree callers today ( the design call is the author 's ) .
- style: canon -- the forwarder + the sorted twin , the directed pair 's own shape.
- verified: the s90 round 's mirror oracle on the canonicalized symmetric shapes ( the pair answers what the directed pair answers plus the mirror ) .

#### `basic_forest_t::get_row_of(node_i)` -- line 270 ( the author 's 5896cfe )
- summary: the row read in the graph vocabulary -- forwards to `get_toes_of`.
- complexity: O(1) view construction.
- strengths: the row-shaped name the row-shaped APIs speak ( the toes coinage stays the CSR 's own ).
- weaknesses: `node_i` is trusted -- `get_row_of(node_count())` on a waves
  forest reads `nodes_index[node_count]` OOB and answers a bogus row ( the
  competition 's ripplesheet probed it : a " row " of size 2^64-92 ) -- the
  caller bounds-checks ; the faces carry no guard .
- style: canon -- forwarder.
- verified: s90 ( every row check in the round rides it ) + the competition 's ripplesheet probe.


#### `basic_forest_t::get_row_of_checked(node_i) / get_toes_of_checked(node_i) / get_node_basic_index_range_checked(node_i)` -- line 343 / 338 / 321
- summary: the checked row seats ( the author 's 29fb993 ask , the ripplesheet probe the trigger ) : an out-of-range `node_i` answers the EMPTY row ( `i = edge_count , n = 0` -- the row bounds sit at the one-past-the-end edge seat , a valid subrange ) instead of walking `nodes_index` OOB ; in-range nodes forward verbatim to the unchecked faces . same return types as the twins ( no new shapes ) .
- complexity: O(1) view construction + one node_count compare .
- strengths: the empty-row convention reads as " no such node " without a sentinel type ; the range walks + every internal lib walk keep the unchecked faces ( the 9320a74 zero-overhead ruling ) .
- weaknesses: none .
- style: canon -- the guard-as-a-twin pattern .
- verified: the ripplesheet-shaped probe ( waves forest : `get_row_of_checked(node_count())` answers size 0 , valid rows unchanged ) + the s96 round ( the 7fb99b5 ask : 40 random graphs per iteration -- the in-range twins element-wise + the toes pair + the bounds pair , the out-of-range seats empty ) .
#### `basic_forest_t::canonicalize()` -- line 572 ( the author 's 5896cfe )
- summary: the in-place row compaction to the CANONICAL form : per row ( walked via the lazy `basic_index_range` view -- each row 's window is read BEFORE the body writes its BEGIN slot , the write cursor never passes the read cursor ) the sort , then the strictly-increasing in-range prefix collected forward , `nodes_index[k]` rewritten ahead of its fill , the trailing shrink on `index_range_shrink_to_impl_` ; returns the kept edge count. the requires-clause states the storage contract ( `[]` , `sort` , a void shrink ) -- the user hook is the extension seat.
- complexity: O(V + E log E) total ( the per-row sorts sum to E log of the row sizes ) , O(1) beyond the storage itself.
- strengths: no second arena ( the compaction overwrites in place ) ; `scc_analysis_t::canonicalize` and any mechanical-answer holder ride the SAME member ; junk targets , duplicate arcs and none_v padding all fall in the one pass ( none_v is just junk by value ) ; constexpr.
- weaknesses: pays the per-row sort even when every row is already canonical ( an is_canon_graph pre-check costs the same sweep it would save -- not taken , honest ) ; the junk drop is the only semantic guard ( `to < nc` ) -- no callback face.
- style: canon -- the lazy-view + write-cursor compaction.
- verified: s90 ( the per-row oracle -- sort + unique + junk drop , the returned count , the post-canonicalize flag pair , the span-backed storage through the subspan branch of the shrink hook ).

#### `basic_forest_t::graphize()` -- line 594 ( the author 's 5896cfe )
- summary: the in-place junk drop alone : per row the window is walked , the in-range entries compacted forward VERBATIM ( no sort , no dedup -- the row order stays the input 's own ) , the BEGIN slots rewritten ahead , the trailing shrink ; returns the kept count. the " just make it a graph " face.
- complexity: O(V+E), O(1) beyond the storage.
- strengths: the order-preserving twin of `canonicalize` -- callers that need the original row order ( the events families ' emission discipline ) get their junk drop without the canonical re-key.
- weaknesses: none material ( the canonicalize/graphize vocabulary split is this catalog 's job to carry ).
- style: canon.
- verified: s90 ( the per-row oracle -- the junk drop alone , the flags after : is_graph true , is_canon honest to the surviving dups ).

#### `basic_forest_t::basic_index_range()` -- line 297
- summary: Lazy view: per node i, a `basic_index_range_t{.i=nodes_index[i],.n=[i+1 or edge_count] - i}` row of flat edge indices; last row ends at `edge_count()` via `bit_branchless_teranary` (branchless select).
- complexity: O(1) view construction, O(1) per row (derived; assumes `nodes_index` random-access + sorted, i.e. CSR discipline).
- strengths: zero-cost row abstraction; branchless last-row handling; noexcept lambdas in the pipeline.
- weaknesses: relies silently on `nodes_index` being nondecreasing (no assert); junk nodes_index entries produce junk rows (tolerated by contract, undocumented here).
- style: canon -- ranges/views pipeline over the CSR rows, exactly the house pattern.

#### `basic_forest_t::index_range()` -- line 301
- summary: `basic_index_range()` piped to per-row `iota()` views; each row is the flat edge-index iota `[begin, end)`.
- complexity: O(1) lazy (derived).
- strengths: composable; gives "edge identified by flat CSR index" directly.
- weaknesses: none material.
- style: canon -- thin view combinator.

#### `basic_forest_t::begin_of_node(node_i)` -- line 161 ( the author 's 9aaff47 round )
- summary: the row-start read : `nodes_index[node_i]` , spelled once -- every
 row-bounds consumer ( invariant , the index-range builders ,
 get_edge_from_opt 's binary search ) now reads this one instead of
 re-indexing the raw row.
- complexity: O(1).
- strengths: the ONE spelling of the row-start read ( the algo-reuse ask ).
- weaknesses: none.
- style: canon.
- verified: s81d ( the aaf57dd coverage round : the row-start read vs nodes_index , every row )

#### `basic_forest_t::begin_of_node_range()` -- line 165 ( 9aaff47 )
- summary: `node_index_range() | transform(node_i => begin_of_node(node_i))`
 -- the row-starts AS A RANGE , so `invariant` 's `is_sorted` and
 `get_edge_from_opt` 's `upper_bound` ride the same view ( no raw
 `nodes_index` walks left in the family ).
- complexity: O(n) per pass.
- strengths: the sortedness / search consumers now share one pipeline.
- weaknesses: none material.
- style: canon.
- verified: s81d ( the aaf57dd coverage round : the row-start view == nodes_index )
- note: LANDED WITHOUT the lambda 's `[this]` capture ( it called the
 member `begin_of_node` uncaptured -- the tree did not compile ) ; the
 capture restored in the rebase correction.

#### `basic_forest_t::get_node_basic_index_range(node_i)` -- line 184 ( 9aaff47 )
- summary: the per-node `basic_index_range_t{.i,.n}` builder extracted
 from the old `basic_index_range()` view body ( the same
 branchless end-of-row rule : the last row ends at edge_count ).
- complexity: O(1).
- strengths: the row-bounds math spelled once , both the index-range
 family and the toes / edge-of builders read it.
- weaknesses: none material.
- style: canon.
- verified: s81d ( the aaf57dd coverage round : the bounds pair == ( begin , end ) )

#### `basic_forest_t::basic_index_range_transform()` -- line 195 ( 9aaff47 )
- summary: the PARTIAL transform adaptor ( `transform(node_i =>
 get_node_basic_index_range(node_i))` ) -- `basic_index_range()`
 is now `node_index_range() | this` , and the adaptor is reusable
 over any node-id range.
- complexity: O(1) view.
- strengths: the adaptor-over-composition face ( pipe onto anything ).
- weaknesses: none material.
- style: canon.
- verified: s81d ( the aaf57dd coverage round : the piped per-row bounds views )

#### `basic_forest_t::get_toes_of_index_range(basic_index_range_t)` / `get_toes_of(node_i)` -- lines 187 / 202 ( 9aaff47 )
- summary: the TARGETS of one row : `subrange(begin(edges)+i,
 begin(edges)+end)` off the row bounds -- the body the old `range()`
 carried inline , now per-row callable AND composable.
- complexity: O(1) view.
- strengths: the toes read is now a named piece ( the targets-only
 consumers -- cut 's degeneracy scans , the oracle walks -- can name
 it instead of re-deriving the iterator dance ).
- weaknesses: none material.
- style: canon.
- verified: s81d ( the aaf57dd coverage round : the per-row slices vs get_edge_to , every row )
- verified: s81d ( the aaf57dd coverage round : the edges slice twin )

#### `basic_forest_t::toes_of_transform()` / `toes_of_index_range_transform()` -- lines 274 / 278 ( 9aaff47 )
- summary: the partial target-view adaptors ( node-id keyed and
 row-bounds keyed ) ; `range()` is now `node_index_range() |
 toes_of_transform()`.
- complexity: O(1) views.
- strengths: the two-keying face ( by node , by row bounds ) lets both
 the node-major walks and the bounds-carrying pipelines reuse them.
- weaknesses: LANDED with a doubled `MJZ_CX_FN MJZ_CX_FN` on both ( a
 duplicate-constexpr that broke the whole tree ) -- corrected in the
 rebase.
- style: canon.
- verified: s81d ( the aaf57dd coverage round : the piped per-row slices )

#### `basic_forest_t::get_edge_of(from)` -- line 285 ( 9aaff47 )
- summary: ONE node 's out-edges as `edge_id_t`s :
 `get_node_basic_index_range(from).iota() | transform(index =>
 edge_id_t<version_v>{index, from, get_edge_to(index)})` -- the
 canonical row of triples , spelled with the version template
 argument CORRECT ( his 529ff3a edge_range body 's `edge_id_t{...}`
 lacked it -- the bug asked to be fixed first ;
 his re-take fixes it too ).
- complexity: O(1) view , O(1) per deref.
- strengths: the per-row identity read ( the cursored walkers can grab
 one row without the outer view ).
- weaknesses: none material.
- style: canon.
- verified: s81d ( the aaf57dd coverage round : the full id triples ( index , from , to ) )

#### `basic_forest_t::edge_of_transform()` -- line 292 ( 9aaff47 )
- summary: the partial edge-of adaptor ; `edge_range()` is now
 `node_index_range() | edge_of_transform()`.
- complexity: O(1) view.
- strengths: `edge_range` composes instead of re-walking ( the
 algo-reuse ask ).
- weaknesses: none material.
- style: canon.
- verified: s81d ( the aaf57dd coverage round : the piped id-triple views )

#### `basic_forest_t::edge_range()` -- line 245 ( the author 's 529ff3a , re-taken 9aaff47 )
- summary: the canonical edge identity view , now `node_index_range() | edge_of_transform()` ( the 9aaff47 re-take composes the pieces instead of the nested-lambda spelling ) -- per row a lazy view of the WHOLE triple ( id + both endpoints ) , one view replacing the rows+ids lockstep pair the walkers carried. the 529ff3a body 's `edge_id_t{...}` lacked the `<version_v>` template argument ( it did not compile anywhere it was used ) -- fixed first thing and again by his own re-take ; the `operator==` ( the stream comparisons want it ) is 's.
- complexity: O(1) view composition , O(1) per deref ( one warm load for the target ).
- strengths: the row owns its `from` for free ; every walker reads id / to ( and size / random access for the DFS ) off ONE view -- the `auto eids = edge_range()` hoist ; no allocation.
- weaknesses: the per-node inner view is rebuilt on each `eids[u]` deref ( the cursored walkers hoist the row ).
- style: canon ( the identity the whole lib now speaks ).

#### `basic_forest_t::joined_edge_range()` -- line 249 ( the author 's 76ba63e , verified + fuzzed this session )
- summary: `edge_range() | std::views::join` -- the WHOLE edge_id_t stream flat : one triple ( id = the global slot , from = the owning row , to = the raw target ) per arc , rows concatenated . The scc.hpp analysis family 's own driver ( the with_index map fill , the count / fill walks ) -- the per-edge sweep the rows+views lockstep used to spell by hand .
- complexity: O(1) view composition , O(1) per deref ( rides edge_range 's own ) .
- strengths: one spelling of " walk every arc with its owner " ; no allocation ; the joined view IS the edge_id discipline ( the triple rides each element ) .
- weaknesses: the join flattens ROW-wise ( junk rows included verbatim -- the rows contract rides the caller ) ; no short-circuit face ( a filtered walk needs the pipeline by hand ) .
- style: canon.
- verified: the battery 's flat-triple pins ( the hand shape + the empty graph ) + the s85 fuzz 's triple-vs-per-row-walk oracle on every random shape .

#### `basic_forest_t::node_index_range()` -- line 157
- summary: `iota(0, node_count())` — the node id space.
- complexity: O(1) lazy (derived).
- strengths: trivial, used consistently by sibling algorithms.
- weaknesses: none.
- style: canon -- trivial forwarder-ish accessor.

#### `basic_forest_t::node_count()` -- line 150
- summary: `size(nodes_index)`; note: node count is row count, i.e. **excludes** any virtual/terminal offset convention (callers that push a terminator must pop it).
- complexity: O(1) (derived).
- strengths: single source of truth for V.
- weaknesses: none.
- style: canon -- terse getter.

#### `basic_forest_t::edge_count()` -- line 153
- summary: `size(edges)`; an edge is its flat index here.
- complexity: O(1) (derived).
- strengths: single source of truth for E.
- weaknesses: none.
- style: canon -- terse getter.

#### `basic_forest_t::range()` -- line 253
- summary: Lazy view of *target* rows: per node, a `subrange(edges_it + begin, edges_it + end)` (captures `begin(edges)` once).
- complexity: O(1) lazy, O(1) per row (derived).
- strengths: the workhorse row view; iterator arithmetic with `intlen_t` per index discipline.
- weaknesses: the view captures `this`/`begin(edges)` -- iterating the views of a TEMPORARY forest ( `make_x(...).range()` ) dangles silently and aborts at runtime ( the eight-user round 's blastradius user 's only SIGABRT -- name the forest first ; QUICKSTART.md now says so at the honest-warnings list ) .
- style: canon -- views pipeline over CSR.

#### `basic_forest_t::rrange()` -- line 256
- summary: `range() | views::reverse` — nodes visited in reverse order.
- complexity: O(1) lazy (derived).
- strengths: cheap reversed traversal for backward passes.
- weaknesses: none.
- style: canon -- view combinator.
- verified: s81d ( the aaf57dd coverage round : the reversed row order )

#### `basic_forest_t::range_re()` -- line 259
- summary: Each row reversed (per-node edge order flipped), nodes in order.
- complexity: O(1) lazy (derived).
- strengths: distinct from `rrange` — the pair covers both reverse axes.
- weaknesses: the `std::move(r)` inside transform is a no-op move of a subrange; slightly noisy.
- style: canon -- view combinator.
- verified: s81d ( the aaf57dd coverage round : the per-row reversal )

#### `basic_forest_t::rrange_re()` -- line 264
- summary: Both reversals: nodes reversed and each row reversed.
- complexity: O(1) lazy (derived).
- strengths: completes the 2x2 reversal matrix.
- weaknesses: none.
- style: canon -- view combinator.
- verified: s81d ( the aaf57dd coverage round : both reversals )

#### `basic_forest_t::get_edge_from_to_opt(edge_index)` -- line 268
- summary: Optional (from,to) of a flat edge index; `nullopt` iff `edge_index >= edge_count()`. `from` found by binary search on `nodes_index`.
- complexity: O(log V) time, O(1) extra (derived).
- strengths: guarded variant exists; returns small struct by value in an optional.
- weaknesses: `to_` read after the guard only via `from_opt`'s check — correct but indirect; junk *targets* are returned as-is (tolerated by contract, not documented here).
- style: canon -- `*_opt` naming for guarded lookup.

#### `basic_forest_t::get_edge_from_to(edge_index)` -- line 277
- summary: Unchecked deref of `get_edge_from_to_opt` — plain face for hot paths with caller-guaranteed indices.
- complexity: O(log V) (derived, forwards).
- strengths: forwards to the guarded kernel.
- weaknesses: deref of the optional is UB on junk edge index; only `_opt` guards — contract must be known by caller (undocumented here).
- style: canon -- thin plain face (but unchecked, unlike the make_* dummies).

#### `basic_forest_t::get_edge_to_opt(edge_index)` -- line 282
- summary: Optional target of a flat edge index; `nullopt` past `edge_count()`.
- complexity: O(1) (derived).
- strengths: guard + value return.
- weaknesses: none material.
- style: canon -- guarded accessor.

#### `basic_forest_t::get_edge_to(edge_index)` -- line 288
- summary: Raw target read `*(begin(edges) + edge_index)` — unchecked.
- complexity: O(1) (derived).
- strengths: one line, honest.
- weaknesses: no bounds check by design; junk edge index is UB (contract).
- style: canon -- terse unchecked accessor.

#### `basic_forest_t::get_edge_from_opt(edge_index)` -- line 291
- summary: Owner node of a flat edge index: `upper_bound(nodes_index, edge_index) - 1`. `nullopt` if `edge_index >= edge_count()`.
- complexity: O(log V) time, O(1) extra (derived).
- strengths: binary search instead of a scan; the edge→owner inversion used everywhere.
- weaknesses: correctness assumes `nodes_index` sorted nondecreasing with `nodes_index[0] == 0` (CSR discipline, not asserted); junk edge index `< edge_count` but `< nodes_index[0]` would wrap to `uintlen_t(-1)` (unreachable under discipline).
- style: canon -- `*_opt` guarded lookup.

#### `basic_forest_t::get_edge_from(edge_index)` -- line 299
- summary: Unchecked deref of `get_edge_from_opt`.
- complexity: O(log V) (derived, forwards).
- strengths: thin plain face.
- weaknesses: optional-deref UB on junk index.
- style: canon -- thin face.

#### `basic_forest_t::batchy_range_filter(min, max)` (static) -- line 303
- summary: Returns a `views::filter` adaptor keeping rows whose size is in `[min, max)`.
- complexity: O(1) per row predicate (derived; inner ranges must be sized).
- strengths: static factory so the predicate is a named, reusable adaptor.
- weaknesses: `max` exclusive / `min` inclusive is implicit.
- style: canon -- adaptor factory.
- verified: s81d ( the aaf57dd coverage round : the size-window filter , count + membership )

#### `basic_forest_t::batchy_range(min, max)` -- line 310
- summary: `range()` filtered by row size.
- complexity: O(V) filter evaluation (derived).
- strengths: composable with all row consumers.
- weaknesses: none material.
- style: canon -- view pipeline.
- verified: s81d ( the aaf57dd coverage round : the size-window selection count twin )

#### `basic_forest_t::cyclic_range()` -- line 314
- summary: rows with `>= 2` members -- MEANINGFUL ON THE SCC RETURN VALUE ( the author 's own comment on the face , 9bf443d ) : there each row IS a component , so this is exactly the nontrivial ( cyclic ) SCC rows ; on any other CSR it degenerates to the >=2 out-degree class.
- complexity: O(V) filter (derived).
- strengths: named intent for the SCC face ( scc.hpp 's return ) -- exact there , not a heuristic ; the comment now pins the contract.
- weaknesses: on non-SCC CSRs the name reads as a degree heuristic ( the face is only exact on the SCC return value ).
- style: canon -- named face over the filter.
- verified: s81d ( the aaf57dd coverage round : == batchy ( 2 , inf ) , the count twin )

#### `basic_forest_t::acyclic_range()` -- line 318
- summary: rows with `< 2` members -- meaningful on the SCC return value : the singleton ( acyclic ) components.
- complexity: O(V) filter (derived).
- strengths: complement of `cyclic_range` on the same face.
- weaknesses: same non-SCC caveat.
- style: canon -- named face.
- verified: s81d ( the aaf57dd coverage round : == batchy ( 0 , 2 ) , the count twin )

#### `basic_forest_t::make_inv(node_count_)` (decl 320 / def 741) -- line 321
- summary: Builds the inverse (transpose) CSR over `node_count_` nodes by riding `make_basic_inv_forest<version_v>(range(), node_count_)`.
- complexity: O(V+E) time, O(V+E) extra space (derived from counting-sort kernel).
- strengths: reuses the shared kernel; caller-supplied node count allows junk-target headroom.
- weaknesses: allocating variant — no client-storage variant of make_inv exists (contrast with the callback kernel's design).
- style: canon -- kernel reuse, thin face.

#### `basic_forest_t::make_inv()` -- line 323
- summary: Forwards to `make_inv(node_count())`.
- complexity: O(V+E) (forwards).
- strengths: terse convenience overload.
- weaknesses: none.
- style: canon -- forwarder.

#### `basic_forest_t::make_inv_bij(node_count, inverse_to_normal)` (decl 327 / def 850) -- line 329
- summary: Inverse CSR plus the edge bijection vector (old flat edge index ↔ inverse flat edge index), direction chosen by the bool; rides `map_make_basic_inv_forest_edges_bijection`.
- complexity: O(V+E) time, O(V+E) extra (derived).
- strengths: returns small struct (pair) by value; single kernel for both directions.
- weaknesses: direction-by-bool is less self-documenting than the `_ibij`/`_fbij` named variants that already exist.
- style: canon -- kernel reuse.

#### `basic_forest_t::make_inv_bij(inverse_to_normal)` -- line 333
- summary: Forwards with `node_count()`.
- complexity: O(V+E) (forwards).
- strengths: terse overload.
- weaknesses: none.
- style: canon -- forwarder.

#### `basic_forest_t::make_inverse_to_normal_bij(node_count)` (decl 337 / def 858) -- line 339
- summary: Inverse CSR + bijection inverse→normal (`bijective_edge_map[inv_edge_index] = edge_index`).
- complexity: O(V+E) (forwards to the kernel).
- strengths: named direction; reuses kernel.
- weaknesses: naming (`ibij`/`fbij`) is cryptic without the def site.
- style: canon -- kernel reuse.
- verified: s81a ( the aaf57dd coverage round : the bijection twins -- the permutation + the slot semantics ( map [ k ] = the inv slot holding k 's source ) + the inverse closure )

#### `basic_forest_t::make_inverse_to_normal_bij()` -- line 342
- summary: Forwards with `node_count()`.
- complexity: O(V+E) (forwards).
- strengths: terse.
- weaknesses: none.
- style: canon -- forwarder.
- verified: s81a ( the aaf57dd coverage round : the 1-arg face vs the 3-arg )

#### `basic_forest_t::make_normal_to_inverse_bij(node_count)` (decl 346 / def 866) -- line 348
- summary: Inverse CSR + bijection normal→inverse (`bijective_edge_map[edge_index] = inv_edge_index`).
- complexity: O(V+E) (forwards to the kernel).
- strengths: named direction; kernel reuse.
- weaknesses: cryptic name.
- style: canon -- kernel reuse.
- verified: s81a ( the aaf57dd coverage round : the bijection twins as above )

#### `basic_forest_t::make_normal_to_inverse_bij()` -- line 351
- summary: Forwards with `node_count()`.
- complexity: O(V+E) (forwards).
- strengths: terse.
- weaknesses: none.
- style: canon -- forwarder.
- verified: s81a ( the aaf57dd coverage round : the 1-arg face vs the 3-arg )

#### `basic_forest_t::transform_impl_(index_range, inverse_index_range)` (decl 357 / def 885) -- line 358
- summary: The permutation core: emits rows in the order given by `index_range`, each row's targets remapped through `inverse_index_range`. Asserts (assume_rn) that the inverse covers `node_count()`.
- complexity: O(V+E) time, O(V+E) extra (derived; reserves both arrays).
- strengths: one core behind `transform`/`inv_transform`; reserves; trailing-`_` internal name per house convention.
- weaknesses: `inverse_index_range[j] == uintlen_t(-1)` for a deleted target would push a junk target silently (no guard here, unlike `transform_remap` which skips).
- style: canon -- internal `_` impl + exact reserves.

#### `basic_forest_t::transform_node_only(index_range)` -- line 360
- summary: Reorders rows only (targets untouched); asserts size == node_count.
- complexity: O(V+E) time, O(V+E) extra (derived).
- strengths: reserves; row gather via `range()` view.
- weaknesses: precondition only as debug `asserts(assume_rn)`, no requires-clause.
- style: canon -- except the precondition is assert-only.
- verified: s81c ( the aaf57dd coverage round : the row-rekey twin vs a random permutation )

#### `basic_forest_t::transform_edge_only(index_range)` -- line 375
- summary: Keeps row structure, permutes each edge target via `index_range[target]` through a transform view into a new vector.
- complexity: O(V+E) time, O(V+E) extra (derived).
- strengths: clean pipeline (`edges | views::transform` → vector ctor).
- weaknesses: same assert-only precondition.
- style: canon.

#### `basic_forest_t::inv_transform_edge_only(index_range)` -- line 387
- summary: `transform_edge_only(range_bijective_inv(index_range))` — applies the inverse permutation to targets.
- complexity: O(V) inverse build + O(V+E) (derived).
- strengths: composes the two primitives.
- weaknesses: none material.
- style: canon -- composition.

#### `basic_forest_t::inv_transform_node_only(index_range)` -- line 393
- summary: `transform_node_only(range_bijective_inv(index_range))` — inverse row permutation.
- complexity: O(V) + O(V+E) (derived).
- strengths: composition.
- weaknesses: none material.
- style: canon -- composition.
- verified: s81c ( the aaf57dd coverage round : the inverse rekey twin via range_bijective_inv )

#### `basic_forest_t::transform(index_range)` -- line 400
- summary: Full relabel: build inverse permutation, then `transform_impl_(index_range, inv)` — new node i = old `index_range[i]`, targets remapped.
- complexity: O(V) + O(V+E) time/space (derived).
- strengths: computes the inverse once; asserts bijection coverage.
- weaknesses: no junk (`uintlen_t(-1)`) tolerance in `index_range` here — this is the pure-bijective face (see `transform_remap` for the deleting variant).
- style: canon.

#### `basic_forest_t::inv_transform(index_index_range)` -- line 407
- summary: The other direction: `transform_impl_(inv, index_range)`.
- complexity: O(V) + O(V+E) (derived).
- strengths: symmetry with `transform`.
- weaknesses: none material.
- style: canon.

#### `basic_forest_t::transform_remap(old_to_new, edge_mapping cb)` -- line 538
- summary: Remaps node ids via `old_to_new` (with `uintlen_t(-1)` = delete); edges whose target is deleted are dropped; cb gets the FULL `edge_id_t` PAIR -- the old edge and the new edge , each `{index, from, to}` whole ( the canonical round re-faced the retired 6-id arg list ; the fill walk rides `edge_range()` ). Builds `new_to_old` with an `std::exchange`-assert enforcing one-to-(one/none).
- complexity: O(V+E) time, O(V+E) extra (derived; three linear passes + fill).
- strengths: exemplary requires-clause documenting the callback contract `noexcept`; junk tolerance via -1 skips; reserve of exact capacities.
- weaknesses: `new_count` computed via `std::max` scan over the survivors ( keep-none answers 0 nodes -- the empty remap 's honest shape ) ; asserts one-to-one only in debug.
- style: canon -- the reference example of the callback-contract pattern.

#### `basic_forest_t::compress_nodes(keep_node_predicate, edge_mapping)` -- line 581
- summary: Builds the keep-mapping (`kept++` prefix numbering, -1 for dropped; the kept-count itself arrives by the +1-wraparound scan -- `uintlen_t(old_to_new[old_i]) + 1`, the -1 kill wraps to 0 and never raises the max, so keep-none yields a 0-node forest) then rides `transform_remap`.
- complexity: O(V) + O(V+E) (derived).
- strengths: predicate face over the remap kernel; both callbacks contract-checked in requires.
- weaknesses: none material.
- style: canon.

#### `basic_forest_t::filter_edges(keep_edge_predicate_map)` -- line 485
- summary: Rebuilds the CSR keeping edges where cb `(edge_id_t old_e, new_edge_i)` returns true ( the canonical round re-faced the callback -- the whole triple in one value , the fill walk rides `edge_range()` ); per-row fill with running `edges.size()`.
- complexity: O(V+E) time, O(V+E) extra (derived; reserves node_count/edge_count).
- strengths: callback contract in requires; reserves; junk edge indices not possible (walks own rows).
- weaknesses: reserves `edge_count()` (upper bound — fine); nothing material.
- style: canon.
- verified: s81c ( the aaf57dd coverage round : the keep-mask replay + the new-slot trace ( 0,1,2.. in emission order ) )

**struct/alias one-liners:** `basic_forest_t<version_v, T>` (line 144): the CSR pair `edges` + `nodes_index` plus all methods above — the lib's core graph representation. `traversal_result_t<version_v = version_t{}>` (line 507): alias of `basic_forest_t<version_v, std::vector<uintlen_t>>` (owning CSR; the name the name-tax round ruled to KEEP -- the author 's own; the defaulted version_v answers the `traversal_result_t<>` spelling the fresh users write -- the eight-user round's ask, the b39eb3c simple-fix round). `graph_from_sparse_id_edges_t` fields (line 947): `sorted_src_dest_pairs` (src,dest,pair_index triples), `sorted_var_of_index` (sorted deduped var ids), `graph` (resulting CSR).

#### `make_basic_forest<version_v>(range_of_range)` -- line 511
- summary: Builds a CSR from a range-of-ranges in two passes: exact-size reserve pass, then per-row insert with `if constexpr` dispatch on insert-iterator capability / sized / generic push_back.
- complexity: O(V+E) time, O(V+E) extra (derived).
- strengths: exact `edges.reserve` from a distance pass — the single-arena allocation discipline; constexpr capability dispatch avoids per-element push_back when bulk insert exists.
- weaknesses: requires `range_of_range` to be re-iterable (takes const&, fine but implicit); rows must be input-iterable twice.
- style: canon -- two-pass exact-reserve builder.

#### `make_edgeless_graph<version_v>(node_count)` -- line 548
- summary: the OWNING zero-arc CSR : `nodes_index` = a `std::vector<uintlen_t>(node_count)` of row begins ( all zero -- the N-entry BEGIN-only discipline , the last row 's end IS the edges count , which is 0 ) , `edges` empty . every row reads as the empty span .
- complexity: O ( node_count ) time + one allocation .
- strengths: the honest spelling of " N nodes , no arcs " for a client that KEEPS the graph ; the invariant holds by construction ( row 0 begins 0 , the begin row is sorted ) .
- weaknesses: an allocation ( + a fill ) for what is semantically a constant -- the transient " absent secondary seat " ( the unpack forest of the phi families ) should ride the non-owning view below instead .
- style: canon .
- verified: the s82g round ( the owning side of the view-vs-owning differential ) + the csr transform battery 's edgeless block .

#### `zeros_view_t<version_v>` / `make_zeros_view<version_v>(n)` / `zero_transform_of_t<version_v>` -- lines 565 / 578 / 565
- summary: the constant-zero row storage : a sized random-access `std::ranges::transform_view` over `std::views::iota ( 0 , n )` with the `zero_transform_of_t` functor ( the C++20 spelling of a repeat -- every element 0 , no storage , no allocation , constexpr ) . `usable_index_range_c` holds ( random-access + sized + uintlen_t-convertible reference ) so it slots into `basic_forest_t` 's member seat .
- complexity: O ( 1 ) construction , O ( 1 ) per element read .
- strengths: one nameable type serves BOTH members ( the instance carries its own bound ) ; zero allocation ; constexpr-constructible .
- weaknesses: the value is a prvalue ( `operator ( )` returns by value ) -- a mutable-index consumer cannot write through it ( the read-only face is the whole point ) .
- style: canon ( the views-over-storage discipline ) .
- verified: the s82g round ( the view members through every CSR face the kernels read ) .

#### `edgeless_view_t<version_v>` / `make_edgeless_view<version_v>(node_count)` / `make_edgeless_view_of<version_v>(primary)` -- lines 575 / 585 / 597
- summary: THE SECONDARY EDGELESS GRAPH VIEW -- the non-owning zero-arc CSR . `basic_forest_t<version_v , zeros_view_t<version_v>>` with `edges` a zero-bound zeros view and `nodes_index` a node_count-bound zeros view : node_count ( ) = the bound , edge_count ( ) = 0 , every row the empty span , begin_of_node ( u ) = 0 , invariant ( ) holds . `make_edgeless_view_of` derives the bound from a primary graph 's own node_count ( ) -- the secondary seat spelling : the unpack forest when a var has no unpack sites . both makers return prvalues ; nothing allocates .
- complexity: O ( 1 ) time and space -- no allocation , no fill , no copy .
- strengths: the transient absent-seat seats ( the phi families ' third forest ) stop paying the owning graph 's vector allocation ; constexpr ; the same face answers through every kernel the owning graph answers ( the s82g differential ) .
- weaknesses: read-only ( the zeros are prvalues ) ; the node set is a count , not a stored id set -- a client needing ids materializes them itself .
- style: canon ( the zero-breakage view face beside its owning twin ) .
- verified: the s82g round ( view vs owning through calculate_blocks_of_phis and the scc-condensed twin , 2 windows x 25 iters clean ) + the csr transform battery 's edgeless block ( the static_asserts : constexpr node_count / edge_count / invariant ) .

#### `make_basic_inv_forest_callbacked<version_v>(range_of_range, node_count, 5 callbacks)` -- line 745
- summary: THE callback-driven inversion kernel: pass 1 counts in-degrees into `nodes_index[1..]` ( out-of-range targets skipped ) , prefix-sums (with `std::exchange`), pass 2 fills `edges[inv_index] = src` ( out-of-range targets skipped again ) and emits events: `node_size(node,node_edge_count)`, `param_callback(node_count, edge_count)` (allocation hook), `node_begin(node)`, `edge_map(edge_index, inv_edge_index)`, `node_end(node)`. Requires-clause types all five callbacks. The fill 's edge ids advance past junk entries too ( the id counter increments BEFORE the guard -- `edge_map` 's first arg is the SOURCE-ENUMERATION position , the kept edges keep their source-side ids while the callback seat itself is not consumed for junk ) .
- complexity: O(V+E) time, O(V+E) extra space (derived; pure counting sort).
- strengths: the canonical `*_callbacked` kernel + the pattern every `map_make_*` variant rides; allocation hook callback (`param_callback`) lets riders pre-size side arrays from `(node_count, edge_count)`.
- weaknesses: out-of-range targets are skipped by the junk guard in BOTH the count and the fill loops ( the family 's junk-skip convention -- a target >= node_count names no node , its callback seat is not consumed ) ; the caller-supplied `node_count` still sizes the world . Typo `param_callback` in a public API ( the coinage stands per the ruling ) .
- style: canon -- the kernel the rest of the lib should be measured against.

#### `make_basic_inv_forest<version_v>(range_of_range, node_count)` -- line 726
- summary: Plain face: dummies all five callbacks with `[](auto&&...) noexcept {}`.
- complexity: O(V+E) (forwards).
- strengths: textbook dummy-the-events plain face.
- weaknesses: none.
- style: canon.

#### `make_basic_inv_forest<version_v>(range_of_range)` -- line 734
- summary: Forwards, deriving node_count from `distance(range_of_range)`.
- complexity: O(V+E) (forwards).
- strengths: terse.
- weaknesses: derived node_count is the row count — junk targets would OOB in the kernel (contract).
- style: canon -- forwarder.

#### `filtered_range_of_range(range_of_range[, pred])` -- lines 654 / 660 ( the author 's 5896cfe )
- summary: the row-wise filter view : the pred face applies the client 's predicate to every entry of every row ; the defaulted face drops the `none_v` sentinel padding alone. a lazy transform-of-filter pipeline -- the caller keeps feeding any range-of-ranges shape.
- complexity: O(1) view construction , O(row) per deref ( the filter walks ).
- strengths: composes with the builders below and with `views::join` ; `none_v` is the sentinel the row-shaped APIs already speak -- the default pred is the padding rule stated once.
- weaknesses: a filter view is not sized -- the two-pass exact-reserve discipline of the builders below degrades to the unsized path ( the honest fallback , not the sized fast path ).
- style: canon -- views + the defaulted face.
- verified: s90 ( the flat join vs the hand-filtered oracle on the dirty draws ).

#### `filtered_make_basic_forest<version_v>(range_of_range)` -- line 665 ( the author 's 5896cfe )
- summary: `make_basic_forest` over the `none_v`-dropped rows -- the builder-side answer to the sentinel-padded-rows trap : the builder keeps its verbatim-copy contract , this face does the filtering for the caller.
- complexity: the `make_basic_forest` cost over the filtered rows.
- strengths: one spelling of " build from padded rows " ; the padding drop rides the lazy filter ( no intermediate row copy ).
- weaknesses: drops ONLY `none_v` -- junk targets ride ( `is_graph` / `graphize` are the next line 's job ) ; the unsized inner rows take the builder 's generic path.
- style: canon -- forwarder over the view.
- verified: s90 ( vs `make_basic_forest` over the hand-filtered rows , byte-identical edges + nodes_index ).

#### `filtered_make_basic_inv_forest<version_v>(range_of_range[, node_count])` -- lines 835 / 845 ( the author 's 5896cfe )
- summary: the transpose builders over filtered rows : both faces drop every junk target -- the counted face by the explicit `to < node_count` pred , the no-count face by delegating to the counted one with `distance(range_of_range)` ( every target at or past the row count is junk , the none sentinel included ) .
- complexity: the transpose cost over the filtered rows.
- strengths: BOTH faces are the guarded transpose ( junk targets must never ride a kernel that indexes rows by target ) -- the no-count face 's delegation closes the OOB the default `none_v`-only pred once left ( the ASAN-confirmed write past the arena ) ; both ride the same callback kernel.
- weaknesses: none material ( the delegation pays one `distance` walk ).
- style: canon.
- verified: s90 ( both faces vs the hand-filtered oracles , the degenerate shapes ) + the ASAN repro of the old no-count face ( rows `{{0,5}}` wrote past the arena ) now answers the guarded build .

#### `make_basic_undirect_forest_from_directed<version_v>(range_of_range, node_count, edge_map_callback, node_size_callback, param_callback)` -- line 655 ( the author 's 0f4fd3a family , the plain faces 51b4242 )
- summary: the symmetric-closure CSR kernel : every directed edge u -> v materializes TWICE -- v in u 's row and u in v 's row -- by the counting-fill discipline ( the degree pass counts both incidences , the exchange-prefix pass turns degrees into row begins , the fill pass writes both slots per edge ) . the callback contract : node_size_callback( node , degree ) walks nodes 0..n-1 in order ; param_callback( node_count , 2 * edge_count ) fires once with the whole shape ; edge_map_callback( old_e , fwd_e , inv_e ) fires per directed edge in row-major scan order -- old_e the scan ordinal , fwd_e the flat slot where v landed in u 's row , inv_e the flat slot where u landed in v 's row ( a self loop u -> u : the inv slot first , the fwd slot second , both in u 's row ) .
- complexity: O(n + 2m) time ( two passes over the incidences ) , O(n + 2m) output storage , O(1) beyond the output -- typical = worst ( the counting fill : no sorting , no hashing , no dedup ) .
- strengths: the undirected adjacency the weak-connectivity / euler / biconnectivity consumers want , ONE counting-sort pass pair ; the edge map hands out the ( fwd , inv ) slot pair per arc -- the twin identity flow.hpp and euler.hpp re-derive by rescans is handed out free here ; self loops and multi edges are multiset-correct ( each incidence lands its own slot ) .
- weaknesses: no row dedup ( a 2-cycle u < > v answers FOUR slots , two per row -- the multiset face ; simple-adjacency consumers dedup themselves ) ; the reverse incidences land interleaved with the forward ones per row ( rows unsorted , same as make_basic_forest ) ; `param_callback` ( the old `pram_callack` spelling -- fixed in the 31ea88a sweep ) .
- style: canon ( the counting-fill CSR pattern : the callbacked kernel + the dummy 'd plain faces ) .
- verified: the s45f round ( the author 's 9371a89 ask ) -- the param pair , the per-node size walk , the row multisets , the three-slot edge map ( fwd holds to in from 's row , inv holds from in to 's row ) , and the two wrapper faces against the callbacked answer ; the 200-iteration fuzz + extra seeds clean .

#### `make_basic_undirect_forest_from_directed<version_v>(range_of_range, node_count)` -- line 711
- summary: the plain face -- three `dummy_lambda_t` callbacks.
- complexity: as the kernel.
- strengths/weaknesses: none material.
- style: canon.

#### `make_basic_undirect_forest_from_directed<version_v>(range_of_range)` -- line 720
- summary: the deduced face -- node_count from the outer range 's size.
- complexity: as the kernel.
- strengths/weaknesses: none material.
- style: canon.

#### `map_basic_forest_edges_data<version_v, T>(range_of_range, range_of_edge_datas)` -- line 747
- summary: Forward CSR plus a parallel per-edge data vector; walks both ranges in lockstep (`itd` iterator advanced per row).
- complexity: O(V+E) time, O(V+E)+O(E·sizeof T) extra (derived; reserves from a size pass).
- strengths: parallel-array construction with exact reserves.
- weaknesses: the size pass uses `std::ranges::size(range)` while `make_basic_forest` uses `distance` — inconsistent input contracts between sibling builders (sized required here).
- style: canon with a contract inconsistency.
- verified: s81b ( the aaf57dd coverage round : the forward forest + the data-through rows , brute )

#### `map_make_basic_inv_forest_edges_data<version_v, T>(range_of_range, range_of_edge_datas, node_count)` -- line 777
- summary: Inverse CSR + per-edge data moved through the bijection: rides the callback kernel; `node_begin` rebinds `drange`/`ititd` optionals to the current data row, `edge_map` moves `*ititd` into `dret[inv_edge_index]`, `param_callback` allocates `dret(edge_count)`.
- complexity: O(V+E) time, O(V+E)+O(E·sizeof T) extra (derived).
- strengths: zero per-edge branching beyond the kernel's; optional-guarded iterator plumbing keeps state explicit.
- weaknesses: the optional-rebind dance is dense; `dret` is only allocated inside the kernel callback (allocation contract is implicit in call order).
- style: canon -- rides the callback kernel (dense but idiomatic here).
- verified: s81b ( the aaf57dd coverage round : the identity-data trick -- every inv slot 's data names its own source edge , both wrapper faces agree )

#### `map_make_basic_inv_forest_edges_data<version_v, T>(range_of_range, range_of_edge_datas)` -- line 813
- summary: Forwards with node_count = `distance(range_of_range)`.
- complexity: O(V+E) (forwards).
- strengths: terse overload.
- weaknesses: none.
- style: canon -- forwarder.
- verified: s81b ( the aaf57dd coverage round : the deduced face vs the 3-arg )

#### `map_make_basic_inv_forest_edges_bijection<version_v>(range_of_range, node_count, inverse_to_normal)` -- line 822
- summary: Inverse CSR + edge bijection vector; `param_callback` allocates the map once at known `edge_count`, `edge_map` fills either direction per the bool. `MJZ_CX_AL_FN`.
- complexity: O(V+E) time, O(V+E) extra (derived).
- strengths: allocation hook + single pass fill; the bijection that identifies edges across inversion; the direction bool is contained in one branch per edge.
- weaknesses: bool-parameter direction (see make_inv_bij note).
- style: canon.
- verified: s81a ( the aaf57dd coverage round : the default-flag face vs the member twins )

#### `map_make_basic_inv_forest_edges_bijection<version_v>(range_of_range, inverse_to_normal)` -- line 874
- summary: Forwards with node_count from `distance`.
- complexity: O(V+E) (forwards).
- strengths: terse.
- weaknesses: none.
- style: canon -- forwarder.
- verified: s81a ( the aaf57dd coverage round : the deduced-flag face vs the member twins )

#### `make_forest_given_parents_includes<version_v>(parents, includes_edge_fn)` -- line 1068
- summary: Children-CSR from a parent array, the canonical forward build: count children per parent into the `[id+1]` seats ( the +1-offset subspan -- `nd[parent]` IS `nodes_index[parent+1]` ) , EXCLUSIVE prefix scan ( the `std::exchange` idiom , the same line the inversion kernel uses ) , forward fill `edges[nd[parent]++] = child` , then `pop_back` the trailing total -- rows hold children in ASCENDING child order , `nodes_index` lands the N-entry BEGINs canon. Callback `(parent, child) -> bool` selects edges ( the -1-root filter is this callback 's job ) .
- complexity: O(n) time, O(n) extra (derived; two-pass counting sort).
- strengths: textbook O(n) parent-array inversion; callback contract in requires; the exclusive-scan/forward-fill pair matches the inversion kernel 's own discipline ( one spelling across both builders ) .
- weaknesses: hand-rolls the count→prefix→fill skeleton instead of riding a callback kernel like `make_basic_inv_forest_callbacked` (duplicate sub-algorithm); the kept `includes` coinage ( the author 's name , ruled ); junk parent (`>= n`) is an OOB write.
- style: canon.

#### `make_forest_given_parents<version_v>(parents)` -- line 1106
- summary: Forwards with an always-true include callback.
- complexity: O(n) (forwards).
- strengths: dummy-callback plain face.
- weaknesses: a `-1` root parent rides the always-true face as a junk target -- the PLAIN face writes out of bounds for it ( the eight-user round 's gitdag user 's find ) ; the `_includes` face is the guarded one ( its callback drops the -1 roots ) . QUICKSTART.md says so .
- style: canon.

#### `graph_from_sparse_id_edges_t::graph_from_sparse_id_edges_t(edge_from_to_range, keep_edge_i, edge_maping, node_mapping)` (ctor) -- line 953 ( the id face )
- summary: Builds a CSR over *named/sparse* ids, the CANONICAL EDGE-ID face : the input is a RANGE OF EDGE IDS -- `{ pair index , src var , dest var }` , the loop index IS the id 's own index ( no hand-rolled counter ) ; `keep_edge_i ( edge_id )` filters whole arcs ; the kept-pair sort spells the ( from , to , index ) key on `tuple_t` 's compare ( the member order would sort index-first -- the comparator makes the CSR row order explicit ) ; the mapping face is `edge_maping ( old_edge , new_edge )` -- transform_remap 's own ( old , new ) pair , the 6-arg flattened callback retired. `init_node()` walks `sorted_var_of_index` past each src while emitting `node_mapping(var, j)`.
- complexity: O(E log E + V log V) for the sorts + O(E log V) for the per-edge `lower_bound` dest lookups (derived) — not linear.
- strengths: dedups var ids with sort+unique; the callback contracts ride the id kinds ( keep / old-new mapping / node mapping ) -- three faces , all canonical ; the caller 's callbacks destructure the ids structurally ( the binding trick ) ; reserves.
- weaknesses: per-edge binary search `get_index_of(dest)` inside the merge loop — O(E log V) ( the honest alternative -- a dest-sorted merge -- pays E log E and one more vector , lower bounds win when V < E ; NOT the galactic hill ) ; duplicates the "var → compact id" job that the transform_remap/compress family already does; the kept `edge_maping` coinage ( ruled ).
- style: canon ( the id-family face )

#### `graph_from_sparse_id_edges_t::graph_from_sparse_id_edges_t(..., remove_duplicate_edges)` ( the dedup knob ) -- line 953 ( the author 's 76ba63e , verified + fuzzed this session )
- summary: the fifth defaulted parameter : after the ( src , dest , index ) sort , a `ranges::unique` on the ( from , to ) pair keeps the FIRST survivor -- by the sort 's own key the LOWEST pair index among the parallel arcs -- and erases the rest BEFORE the merge walk ( the dropped duplicates never build graph edges , never fire `edge_maping` ; every mentioned var stays a node -- the dedup is pair-wise , not var-wise ) . Default off : the pre-knob behavior byte-identical ( every kept pair an edge ) .
- complexity: O(E) over the already-sorted pairs ( one unique sweep + one erase ) ; the knob's dedup rides the sort the ctor already paid .
- strengths: the keeper rule is deterministic and stated by the sort ( the lowest index wins -- the s85 oracle pins it ) ; the knob is a defaulted TAIL parameter ( every existing call compiles unchanged ) ; the kept-pair table stays the honest record ( `sorted_src_dest_pairs` IS the kept set ) .
- weaknesses: the dedup is ( from , to )-pair-wise only -- a consumer wanting ( from , to , payload )-aware dedup filters in `keep_edge_i` instead ; no count-back face ( a caller wanting " how many dropped " counts the pair set itself ) .
- style: canon ( the defaulted-knob discipline ) .
- verified: the battery 's hand shape ( the ( 5 , 2 ) triple collapsing to pair 0 , the kept table , the mapped set ) + the s85 fuzz 's first-of-pair oracle on random named pairs ( the count , the kept ids , the var universe , the invariant , the plain face unchanged ) .

#### `graph_from_sparse_id_edges_t::get_index_of(var)` -- line 1014
- summary: `lower_bound` index of var in `sorted_var_of_index`; returns `size()` (not -1) when absent.
- complexity: O(log V) (derived).
- strengths: terse.
- weaknesses: absent-value result is `size()`, caller must know to compare (see checked variant).
- style: canon.

#### `graph_from_sparse_id_edges_t::checked_get_index_of(var)` -- line 1018
- summary: `get_index_of` + returns `uintlen_t(-1)` when the var is not present.
- complexity: O(log V) (derived).
- strengths: none_v sentinel per house style.
- weaknesses: none material.
- style: canon -- none_v sentinel.

#### `graph_from_sparse_id_edges_t::get_var_of(index)` -- line 1027
- summary: Direct read `sorted_var_of_index[index]` — inverse of get_index_of.
- complexity: O(1) (derived).
- strengths: terse.
- weaknesses: unchecked.
- style: canon.

---

### base.hpp -- origin: main
The graph substrate floor: THE SCALAR RE-EXPORT BLOCK ( ` using mjz::uintlen_t ; ... version_t , pair_t , tuple_t , success_t ` plus ` basic_index_range_t ` -- the timeline family 's interval type reaches a graph_ns-only user now -- at the namespace head -- the eight-user round 's 4/8 first-TU hard error : a using-directive for graph_ns does not pull the enclosing mjz names ; the re-exports make the graph namespace self-sufficient for the fresh user ) , the concept vocabulary (`usable_index_range_c`, `mutable_index_range_c`,...) that everything else is constrained against, `range_bijective_inv` (the shared inverse-permutation helper), `is_superset_interval_of_fn` (THE interval-superset predicate factory -- moved here from search.hpp in the 4f729ed round), `basic_iota_forest_t`, the `word_call_stack_t` manual stack machine (frame stack over a client-provided word array), and the two packed worklist kernels `basic_dedup_worklist_t` (FIFO + dedup flags packed in one word array, ring-backed) and `basic_once_worklist_t` (single-drain variant). Style verdict: **canon** — this is "just low level" substrate, but it follows the house rules (version_v first, MJZ_CX_FN, noexcept, client storage, packed words, trailing `_` internals); the sign-trick DSU-style cleverness is under-documented.

**codegen ( gcc-14 -O3 + clang-19 -O3 , the g1_substrate harness -- measured through the substrate 's consumers ) :** the floor is a zero-cost-abstraction floor : the row views and range adapters the csr builders read through fold into the same tight loops a raw pointer walk would give ( the builders ' 2-loop / 3-call shape in the csr entry IS the base.hpp plumbing inlined ) ; the packed worklists ( flags + ring in one word array ) compile to branch-free ring arithmetic in the use_lists churn ( gcc 1382-insn composite with 112 vec insns -- the flag zeroing and the ring drain vectorize ; clang 1528/67 -- same shape , more unrolling ) ; the word_call_stack_t frame machine rides the same pattern ( the scc/toposort kernels ' stack walks show no calls inside the walk loops -- the frame push/pop is register work ) . verdict : good -- the substrate layer disappears at -O3 in both compilers , exactly what a substrate owes .

#### `range_bijective_inv<version_v>(index_range)` -- line 76
- summary: Inverse of a permutation-with-holes: `inverse[i]` defaults to `uintlen_t(-1)`; entries whose value is `-1` are skipped, all others write `inverse[v] = i`.
- complexity: O(n) time, O(n) extra (derived).
- strengths: none_v sentinel tolerance; the shared helper reused by csr.hpp's `inv_transform*`.
- weaknesses: a non-injective input silently leaves stale `-1`s in the inverse (documented only by reading); returns a fresh vector (allocating face only, no client-storage variant).
- style: canon.

#### `is_superset_interval_of_fn<version_v>(interval_begin, interval_end)` -- line 88
- summary: the shared interval-superset predicate FACTORY: returns a closure `[&](dom, sub)` answering `begin[dom] != 0 && begin[sub] != 0 && begin[dom] <= begin[sub] && end[dom] >= end[sub]` -- the ONE spelling of "x's interval contains y's" ( = x dominates / post-dominates / is a DFS-ancestor of y ) the whole lib reads. NOTE the `<version_v>` must be explicit at the call site -- the version rides only the concept , it does not deduce.
- complexity: O(1) per test, zero state beyond the two captured rows.
- strengths: born in search.hpp ( the 51b4242 round made it THE one spelling -- loop.hpp 's natural-loop kernel , opt/inv.hpp 's invariant test , opt/hoist.hpp 's plan kernel and opt/structure.hpp 's dominates / post_dominates methods all ride it ) ; the 4f729ed round moved it HERE , the substrate floor -- base.hpp is every consumer 's transitive include , and the factory outgrew its search.hpp birthplace the moment reach.hpp 's predicates wanted it -- and killed the LAST two hand-rolled bracket tests in the lib ( reach.hpp 's is_dominator_impl_ and its structured_may_reach DFS-ancestor arm now ride it ) : NO interval bracket test survives outside the factory anywhere . the 0-begin guard is the unreachable convention baked in ( an unreached node neither dominates nor is dominated ) .
- weaknesses: captures by reference -- the closure's lifetime is the enclosing scope (fine for the walk-time uses, a foot-gun for storage).
- style: canon (the thin predicate factory -- the substrate home, next to the other shared helpers).
- verified: the s72c differential (identical answers to the previous inline lambdas), the whole fuzz ( reach 's oracle rides it through every s38 / s60 / s59 round ).

**struct one-liner:** `basic_iota_forest_t<version_v>` (line 102): `edges_index` + `nodes_index_index` (two `basic_index_range_t` views) — an iota/implicit CSR skeleton (no methods).

**Concepts (lines 32–73, 107–108, grouped):** `random_access_iterator_c`, `usable_type_iter_exact_c/_c`, `usable_range_exact_c_/_c`, `usable_type_range_exact_c/_c`, `index_range_of_c`, `usable_index_range_exact_c/_c`, `mutable_index_range_exact_c/_c`, `mutable_index_iter_c`, `dummy_lambda_t` — the range/iterator contract vocabulary; note `version_v` params on several concepts are unused (inert), presumably for future versioning.

#### `word_call_stack_t::word(index)` (115 / const 119)
- summary: Raw word access `*(data + index)` with a (weak) `base_pointer <= stack_pointer` assert.
- complexity: O(1) (derived).
- strengths: const/non-const pair.
- weaknesses: the assert checks an invariant irrelevant to plain indexed reads.
- style: canon -- low-level accessor.

#### `word_call_stack_t::frame_word(index)` (123 / const 126)
- summary: `word(base_pointer + index)` — frame-relative access.
- complexity: O(1) (derived).
- strengths: frame-relative addressing for recursive-simulation algorithms.
- weaknesses: none.
- style: canon.

#### `word_call_stack_t::push(wrd)` -- line 129
- summary: `word(stack_pointer++) = wrd` with before/after asserts.
- complexity: O(1) (derived).
- strengths: assert-bracketed.
- weaknesses: no overflow check against capacity (capacity isn't even known to the struct).
- style: canon.

#### `word_call_stack_t::sized_push(count)` -- line 135
- summary: Bumps `stack_pointer` by `count`, returns the **relative** offset of the first new slot (frame-relative base for a block).
- complexity: O(1) (derived).
- strengths: block reservation in O(1); relative base keeps callers frame-agnostic.
- weaknesses: undocumented negative return possibility on overflow.
- style: canon.
- verified: s82f ( the aaf57dd coverage round : the frames/objects round-trip -- the abs/rel addressing , the nested frames , the drain )

#### `word_call_stack_t::abs_sized_push(count)` -- line 142
- summary: `sized_push(count) + base_pointer` — absolute-offset variant.
- complexity: O(1) (forwards).
- strengths: rel/abs naming pair is consistent through the whole struct.
- weaknesses: none.
- style: canon -- forwarder-ish.
- verified: s82f ( the aaf57dd coverage round : the object round-trip )

#### `word_call_stack_t::sized_pop(count)` -- line 145
- summary: Drops `count` slots, returns new frame-relative top.
- complexity: O(1) (derived).
- strengths: assert-bracketed.
- weaknesses: none material.
- style: canon.
- verified: s82f ( the aaf57dd coverage round : the object round-trip )

#### `word_call_stack_t::abs_sized_pop(count)` -- line 152
- summary: Absolute variant of `sized_pop`.
- complexity: O(1) (forwards).
- strengths: pairing.
- weaknesses: none.
- style: canon.
- verified: s82f ( the aaf57dd coverage round : the object round-trip )

#### `word_call_stack_t::has_frame()` -- line 155
- summary: `!!base_pointer` — whether inside a pushed frame.
- complexity: O(1).
- strengths: trivial.
- weaknesses: none.
- style: canon.

#### `word_call_stack_t::has_data()` -- line 156
- summary: `!!stack_pointer` — non-empty stack.
- complexity: O(1).
- strengths: trivial.
- weaknesses: none.
- style: canon.

#### `word_call_stack_t::frame_size()` -- line 158
- summary: `stack_pointer - base_pointer`.
- complexity: O(1).
- strengths: trivial.
- weaknesses: none.
- style: canon.

#### `word_call_stack_t::pop()` -- line 163
- summary: `word(--stack_pointer)` with asserts.
- complexity: O(1) (derived).
- strengths: classic.
- weaknesses: none.
- style: canon.

#### `word_call_stack_t::push_frame(reserve_after = 0)` -- line 170
- summary: Pushes the old `base_pointer` as a word, sets `base_pointer = stack_pointer`, reserves `reserve_after` slots; returns relative offset of the reserved block.
- complexity: O(1) (derived).
- strengths: linked-frame discipline (caller saves base in-band) — zero extra storage for frame links.
- weaknesses: cleverness is undocumented (no banner); comment density low for this file.
- style: canon -- substrate pattern.

#### `word_call_stack_t::abs_push_frame(reserve_after = 0)` -- line 177
- summary: Absolute-offset variant of `push_frame`.
- complexity: O(1) (forwards).
- strengths: pairing.
- weaknesses: none.
- style: canon.
- verified: s82f ( the aaf57dd coverage round : the nested-frame abs addressing )

#### `word_call_stack_t::pop_frame()` -- line 180
- summary: Restores `stack_pointer = base_pointer` and pops the in-band saved base word.
- complexity: O(1) (derived).
- strengths: symmetric with push_frame.
- weaknesses: none material.
- style: canon.

#### `word_call_stack_t::abs_object_impl<T>(offset, index_sequence)` (188 / const 195)
- summary: Aggregate-constructs `T` from `sizeof(T)/sizeof(uintlen_t*)` consecutive words -- `T` is an AGGREGATE OF `uintlen_t&` REFERENCES ( the author 's own comment on the face , 33a7e42 : " the object T below is an agragate of uintlen_t& es. not uintlen_t " ) : references INTO the stack arena , not values copied out of it.
- complexity: O(sizeof(T)/word) = O(1) for fixed T (derived).
- strengths: constexpr pack expansion; the reference-aggregate contract is now stated in the comment itself.
- weaknesses: no static_assert that T actually is such a reference aggregate ( the comment carries the contract alone ).
- style: canon (with the caveat above).
- verified: s82f ( the aaf57dd coverage round : the aggregate-of-references round-trip )

#### `word_call_stack_t::abs_object<T>(offset = 0)` (const 201 / 206)
- summary: `abs_object_impl<T>` at an absolute offset -- T an aggregate of `uintlen_t&` into the arena.
- complexity: O(1) fixed T (forwards).
- strengths: object-in-arena views.
- weaknesses: same reference-aggregate assumption ( now commented at the impl ).
- style: canon.
- verified: s82f ( the aaf57dd coverage round : the aggregate-of-references round-trip )

#### `word_call_stack_t::object<T>(offset = 0)` (const 211 / 216)
- summary: Frame-relative `abs_object<T>(offset + base_pointer)`.
- complexity: O(1) fixed T (forwards).
- strengths: frame-relative object access pairs with push_frame_object.
- weaknesses: same layout assumption.
- style: canon.

#### `word_call_stack_t::pop_object<T>()` -- line 221
- summary: Pops `sizeof(T)/word` slots and returns T assembled from them; banner comment notes references stay valid until the next push.
- complexity: O(1) fixed T (derived).
- strengths: the cheap "local variables" idiom for the simulated-recursion algorithms.
- weaknesses: relies on the untouched-storage guarantee (documented in one line only).
- style: canon.

#### `word_call_stack_t::push_object<T>()` -- line 224
- summary: Reserves T's words and returns the object view over them.
- complexity: O(1) fixed T (derived).
- strengths: symmetric with pop_object.
- weaknesses: none material.
- style: canon.

#### `word_call_stack_t::push_frame_object<T>()` -- line 227
- summary: `push_frame(sizeof(T)/word)` then object view — T becomes the frame header.
- complexity: O(1) fixed T (derived).
- strengths: the recursive-algorithm frame pattern in one call.
- weaknesses: none material.
- style: canon.

#### `word_call_stack_t::remain_frame_size<frame_obj_t>()` -- line 231
- summary: Frame words minus the header object's words.
- complexity: O(1) (derived).
- strengths: sizing helper for frame payloads.
- weaknesses: none.
- style: canon.

#### `basic_dedup_worklist_t::push(index)` -- line 245
- summary: FIFO enqueue with dedup: returns false if `at_(index) & 1` (already pending); else takes a ring slot `i = r.enqueue()`, stores `index << 1` into slot i *preserving slot i's own low bit*, and sets id index's pending bit.
- complexity: O(1) (derived).
- strengths: the single-store packing (flag bit + payload in one word; ring recycles slots forever) — one allocation where two vectors paid two; rides `basic_index_ring_t` (ring.hpp).
- weaknesses: asserts `enqueue() != -1` (debug-only overflow guard); capacity == id-space contract (`ids < index_count`) is implicit.
- style: canon -- this is the kernel use_lists.hpp's banner celebrates.

#### `basic_dedup_worklist_t::max_size()` -- line 256
- summary: `size(data)` — both id space and ring capacity.
- complexity: O(1).
- strengths: trivial.
- weaknesses: none.
- style: canon.

#### `basic_dedup_worklist_t::size()` -- line 259
- summary: Pending count via the ring's `size()`.
- complexity: O(1) (derived).
- strengths: ring delegation.
- weaknesses: none.
- style: canon.

#### `basic_dedup_worklist_t::is_empty()` -- line 260
- summary: `!size()`.
- complexity: O(1).
- strengths: trivial.
- weaknesses: none.
- style: canon.

#### `basic_dedup_worklist_t::has_next()` -- line 261
- summary: `!!size()` — drain-loop condition alias.
- complexity: O(1).
- strengths: the `for(...has_next())` idiom's named face.
- weaknesses: none.
- style: canon.

#### `basic_dedup_worklist_t::pop_next()` -- line 263
- summary: Ring dequeue slot `i`, index = `at_(i) >> 1`, then **clears the pending flag before returning** (`at_(index) ^= 1`) — so re-push inside the drain re-queues.
- complexity: O(1) (derived).
- strengths: flag-clears-first discipline documented in use_lists.hpp's banner; ring slot handed back for reuse.
- weaknesses: none material.
- style: canon.

#### `basic_dedup_worklist_t::at_(i)` -- line 274
- summary: Raw word access `begin(data) + i`.
- complexity: O(1).
- strengths: trailing-`_` internal.
- weaknesses: none.
- style: canon.

#### `basic_dedup_worklist_t::ring_() const` -- line 278
- summary: Loads the `basic_index_ring_t{capacity, head, tail}` value from the members.
- complexity: O(1).
- strengths: ring is kept by value, load/store helpers make that explicit.
- weaknesses: none.
- style: canon.

#### `basic_dedup_worklist_t::ring_(r)` -- line 282
- summary: Stores back head/tail after a ring mutation.
- complexity: O(1).
- strengths: explicit checkpointing.
- weaknesses: none.
- style: canon.

#### `basic_once_worklist_t::push(index)` -- line 295
- summary: Single-drain enqueue: sets id's flag, `at_(tail++) |= index << 1` — slots are never recycled, so an id can be queued at most once **ever** (not just once-pending).
- complexity: O(1) (derived).
- strengths: same packed single-store encoding; no ring bookkeeping at all.
- weaknesses: once-only semantics (push after pop of same id returns false) — subtly different contract from the dedup kernel, documented nowhere in this file; no full-check (assert-free, unlike dedup's enqueue assert).
- style: canon mechanically; under-documented contract.

#### `basic_once_worklist_t::max_size()` -- line 302
- summary: `size(data)`.
- complexity: O(1).
- strengths: trivial.
- weaknesses: none.
- style: canon.

#### `basic_once_worklist_t::size()` -- line 305
- summary: `tail - head`.
- complexity: O(1).
- strengths: trivial.
- weaknesses: none.
- style: canon.

#### `basic_once_worklist_t::is_empty()` -- line 306
- summary: `!size()`.
- complexity: O(1).
- strengths: trivial.
- weaknesses: none.
- style: canon.

#### `basic_once_worklist_t::is_full()` -- line 307
- summary: `tail == max_size()` — permanently full after total pushes reach capacity (once semantics).
- complexity: O(1).
- strengths: honest about the terminal condition.
- weaknesses: none material.
- style: canon.

#### `basic_once_worklist_t::has_next()` -- line 308
- summary: `!!size()`.
- complexity: O(1).
- strengths: drain-loop alias.
- weaknesses: none.
- style: canon.

#### `basic_once_worklist_t::pop_next()` -- line 309
- summary: `at_(head++) >> 1` — pops payload, leaves the id's flag set forever.
- complexity: O(1) (derived).
- strengths: minimal.
- weaknesses: cannot be re-pushed (see push note) — contract trap for readers assuming dedup semantics.
- style: canon mechanically.

#### `basic_once_worklist_t::at_(i)` -- line 310
- summary: Raw word access.
- complexity: O(1).
- strengths: trailing-`_`.
- weaknesses: none.
- style: canon.

---

### bijective.hpp -- origin: main
The permutation/remapping utility belt over index ranges: materializing ranges to vectors, argsort (`optimize_transformer_ordering`), gather-reorder (allocating + inverse variant) and the in-place cycle-chase reorder pair. Style verdict: **partial** — mostly canonical (version_v first, MJZ_CX_FN, noexcept, uintlen_t/intlen_t discipline), but `reorder_range_bijective_transform_iterators` drops the `version_v` template parameter entirely and near-duplicates its sibling; several names are unwieldy and the in-place reorders' map-destroying contract is undocumented.

#### `make_view_vector_range<version_v>(range_)` -- line 33
- summary: Materializes an index range into `std::vector<uintlen_t>`; `if constexpr` fast path via iterator-pair ctor, else reserve-if-sized + push_back loop.

**codegen ( gcc-14 -O3 + clang-19 -O3 , the g1_substrate harness , k_csr_bij ) :** the bijection twins ride two count-fill passes over the rows plus the map writes -- gcc pastes both twins + the map build into one 756-insn / 26-loop body with 39 vec insns ( the counting sweeps vectorize ; the 21 calls are vector growth ) while clang keeps a 148-insn wrapper with the twins as separate weak bodies ( 11 calls -- the same work , outlined ) . the cycle-chase in-place reorders are scalar by nature ( dependent loads -- each write unlocks the next ) and neither compiler pretends otherwise . verdict : good -- permutation plumbing at its linear floor ; the outline-vs-paste split between the compilers is taste , the access pattern ( two linear row walks + one map write pass ) is identical .
- complexity: O(n) time, O(n) extra (derived).
- strengths: capability dispatch; exact reserve when size is known.
- weaknesses: none material.
- style: canon.

#### `make_index_vector_range<version_v>(sz)` -- line 53
- summary: Identity permutation `iota(0, sz)` as a vector, via `make_view_vector_range`.
- complexity: O(n) (forwards).
- strengths: composition.
- weaknesses: none.
- style: canon -- forwarder.

#### `original_order_transform<version_v>(transform_range_)` -- line 59
- summary: Returns a `views::transform` adaptor that indexes `transform_range[i]` — a permuting view factory; the range is moved into the returned adaptor's capture.
- complexity: O(1) construction, O(1) per element (derived).
- strengths: non-allocating permutation application.
- weaknesses: no `index_range_of_c` constraint on the captured range's *reference* being uintlen_t-convertible is implied only by usage; capturing a moved-in temporary range is subtle (safe by value-capture, but easy to misuse).
- style: canon with a subtle-capture caveat.
- verified: s82e ( the aaf57dd coverage round : the piped view == the source row )

#### `optimize_transformer_ordering<version_v>(sz, index_transformer)` -- line 66
- summary: Argsort: sorts the identity vector by the `index_transformer` projection; requires-clause documents the callback.
- complexity: O(n log n) time, O(n) extra (derived from `std::ranges::sort`).
- strengths: projection sort, canonical callback contract.
- weaknesses: name says "optimize" but it is just argsort — slightly opaque naming.
- style: canon.

#### `make_reorder_bijective_transform_indices<version_v>(map, data)` -- line 80
- summary: Allocating gather: `ret[i] = *(data + map[i])` via a transform view + insert; returns `std::vector<iter_value_t<it_t>>`.
- complexity: O(n) time, O(n) extra (derived).
- strengths: constrained on both map (usable_index_range_c) and iterator (random_access_iterator_c).
- weaknesses: `insert(ret.begin(),...)` (end would be equivalent and clearer); the `indexies` plural in the public name -- fixed to `indices` in the 12-18 typo round.
- style: canon (naming warts).

#### `make_reorder_inv_bijective_transform_indices<version_v>(map, data)` -- line 95
- summary: `make_reorder_bijective_transform_indices(range_bijective_inv(map), data)` — applies the inverse permutation.
- complexity: O(n) + O(n) inverse build (derived).
- strengths: composes the shared primitives.
- weaknesses: none material.
- style: canon.

#### `reorder_range_bijective_transform_indices(map, data)` -- line 104
- summary: In-place permutation application by cycle chasing: follows `map`'s cycles moving elements, rewriting each `map[old_i] = old_i` as visited; a moved-out `first` carries each cycle head.
- complexity: O(n) time, O(1) extra space (derived — each element moved exactly once).
- strengths: zero allocation, zero-copy-permutation; skips fixed points.
- weaknesses: **destroys the map** (rewrites to identity) — the input-mutation contract is not documented in any requires or comment; requires map to be a *bijective* permutation (junk/`-1` entries loop forever or OOB).
- style: partial -- great kernel, missing contract docs.

#### `reorder_range_bijective_transform_iterators(map, beginning)` -- line 127
- summary: The same cycle-chase, but `map` holds iterators (`*(bg + old_i) = old_i + beginning` writes back iterators) and `beginning` is the base iterator.
- complexity: O(n) time, O(1) extra (derived — duplicate of the previous kernel).
- strengths: enables permuting non-index-addressable storage via iterator arithmetic.
- weaknesses: **no `version_v` template parameter** (off-canon signature for this lib); near-line-for-line duplicate of `reorder_range_bijective_transform_indices` — a candidate for one templated kernel or a projection; same undocumented map-destruction contract; the old `begining` spelling ( fixed in the 31ea88a sweep ).
- style: off -- missing version_v, duplicate sub-algorithm.

---

### algo.hpp -- origin: main
The umbrella aggregator header (includes all graph sub-lib headers) plus one kitchen-sink struct `calculate_too_much_t` whose `make` builds forward CSR, inverse, SCCs, wave-sequenced components, and immediate dominators in one shot by chaining the sub-lib kernels. Style verdict: **partial** — the kernel chaining is canonical, but the struct has a dead field, an unexplained in-place append/rollback of a virtual entry node, magic wave numbers, and none of the doc banners/determinism notes the canon demands.

**struct one-liner:** `calculate_too_much_t<version_v>` (line 43): fields `immediate_dominators`, `edge_of_node`, `pred_of_node`, `strongly_connected_components`, `sequenced_components` (pair of int wave numbers + count) — one-stop analysis result bundle.

**codegen ( gcc-14 -O3 + clang-19 -O3 , the g1_substrate harness , k_algo_too_much ) :** the kitchen-sink struct is pure glue in machine code : the wrapper is 83 insns / 9 calls in gcc and 33 insns / 2 calls in clang ( the rest outlined weak bodies ) -- every joule rides the composed kernels ( the scc walk , the sequenced-components waves , the dominator engine -- each measured in its own section ) . the composite 's own loops ( the wave-number copy-out and the id fixup ) fold into the callers above . verdict : good-enough -- the aggregator costs nothing of its own ; what it costs is the four separate analyses it runs by design , and those prices are catalogued where they belong .

#### `calculate_too_much_t::make(range_of_range)` (static) -- line 52
- summary: Builds `edge_of_node` (make_basic_forest), `pred_of_node` (make_inv), SCCs (calculate_strongly_connected_components), wave sequencing (calculate_graph_sequenced_components); then appends a **virtual entry node** (extra `nodes_index` offset) whose out-edges are all nodes of first-wave SCCs (`wave_num == 1 || -1`), computes `immediate_dominators` from that entry via the dom kernel + fresh make_inv, and rolls the virtual node back out (resize edges, pop nodes_index, pop the extra dominator); entries equal to `total_node_count` are self-canonicalized to their own index.
- complexity: local loops O(V + singleton-SCC nodes) (derived); total dominated by the callee kernels (CSR/inv O(V+E) derived; SCC/sequencing/dominators live in scc.hpp/toposort.hpp/dom.hpp — not read here, not claimed).
- strengths: single virtual-entry trick gives a well-defined dominator root for multi-entry graphs without copying the graph; reuses every sub-lib kernel instead of reimplementing.
- weaknesses: the append→compute→rollback mutation of `edge_of_node` in place is fragile and uncommented; magic constants `wave_num == 1 || -1` unexplained; `ret.pred_of_node` is computed before the virtual node (correct) but the dominator call recomputes `edge_of_node.make_inv()` on the mutated graph (correct but a second inversion allocation that `pred_of_node`-style reuse could have avoided — actually it *must* include the virtual node, so the extra make_inv is necessary but could ride make_inv_bij for reuse).
- style: partial -- canonical kernel reuse, uncanonical documentation hygiene + dead field.

---

### dsu.hpp -- origin: main
A single-header DSU (disjoint set union) over a client-provided mutable index range: optional union-by-rank via a sign trick on `m_range_size` (storage ≥ 2n ⇒ ranks in the back half), separate root-find (const, no compression), full path-compression caching, and unite/queries. Style verdict: **canon (low-level)** — version_v first, MJZ_CX_FN, noexcept, client storage, packed layout; the only gaps are missing doc banners (one joke comment aside) and debug-only guards.

**struct one-liner:** `disjoint_set_union_t<version_v, range_t>` (line 11): `parent_then_rank` (client range: parents [0,n), ranks [n,2n) when enabled) + `m_range_size` (positive ⇒ ranks active, negative ⇒ rankless — sign trick, per the "2x the size" comment).

**codegen ( gcc-14 -O3 + clang-19 -O3 , the g1_substrate harness , 16384 nodes / 32768 merges ) :** the find-walk is the honest cost : a parent-chase is a dependent-load chain ( each load 's result feeds the next address ) -- neither compiler can vectorize it and neither tries ( gcc 327 insns / clang 396 , within 20% , the 56-57 jcc are the chase 's own loop-back tests ) ; the ranked and rankless twins are near-identical bodies ( 306-327 gcc / 387-396 clang ) -- the sign trick costs nothing measurable . the is_united sweep DOES vectorize ( gcc 12 vec / clang 31 -- the find roots are shared , the sweep 's boolean fold widens ) . the path compression shows as the expected store-on-the-walk-back . verdict : good -- the DSU sits at its pointer-chase floor , the union-by-rank branch folds to cmov shapes , and the generic-ness price ( the client-range indirection ) is fully absorbed at -O3 .

#### `disjoint_set_union_t::get_range_size()` -- line 17
- summary: `max(m_range_size, -m_range_size)` — |size| regardless of rank mode.
- complexity: O(1) (derived).
- strengths: branch-free abs.
- weaknesses: sign trick under-documented (the one-liner comment is the only hint).
- style: canon.

#### `disjoint_set_union_t::has_ranks()` -- line 21
- summary: `0 < m_range_size` — rank half is active.
- complexity: O(1).
- strengths: trivial.
- weaknesses: none.
- style: canon.

#### `disjoint_set_union_t::get_impl(i)` -- line 22
- summary: Raw word read `begin(parent_then_rank) + i`.
- complexity: O(1).
- strengths: `_impl` internal accessor.
- weaknesses: unchecked (debug asserts absent here).
- style: canon.

#### `disjoint_set_union_t::set_impl(i, v)` -- line 25
- summary: Raw word write.
- complexity: O(1).
- strengths: pairs with get_impl.
- weaknesses: unchecked.
- style: canon.

#### `disjoint_set_union_t::get_parent(i)` -- line 28
- summary: `get_impl(i)` named.
- complexity: O(1).
- strengths: naming layer over impl.
- weaknesses: none.
- style: canon.

#### `disjoint_set_union_t::get_rank(i)` -- line 31
- summary: 0 when rankless, else `get_impl(get_range_size() + i)` (back half).
- complexity: O(1) (derived).
- strengths: silent rankless degradation.
- weaknesses: none material.
- style: canon.

#### `disjoint_set_union_t::set_parent(i, parent)` -- line 36
- summary: `set_impl` named.
- complexity: O(1).
- strengths: naming layer.
- weaknesses: none.
- style: canon.

#### `disjoint_set_union_t::set_rank(i, rank)` -- line 40
- summary: No-op when rankless; else writes back half.
- complexity: O(1).
- strengths: safe in both modes.
- weaknesses: none.
- style: canon.

#### `disjoint_set_union_t::init(range_size_)` -- line 45
- summary: Asserts `range_size_ <= size(storage)` and `< uintlen_t(-1)>>1`; picks rank mode iff storage ≥ 2n (sign of `m_range_size`); then parents self, ranks zero over `[0, n)`.
- complexity: O(n) time, O(1) extra (derived).
- strengths: capacity-probing layout choice is elegant; guard against the sign-trick overflow.
- weaknesses: rank half beyond `n` is *not* zeroed by init (set_rank only covers [0,n)) — stale words if the client reuses dirty storage; debug-only assert.
- style: canon with a junk-storage caveat.

#### `disjoint_set_union_t::find_no_cache_root(child)` (const) -- line 56
- summary: Walks parent chain to the root without mutation; loop exits when `parent == exchange(root_node, parent)` (self-parent).
- complexity: O(depth) worst O(n), no compression here (derived).
- strengths: const; the exchange idiom is compact.
- weaknesses: none material (compression is the caller's job via cache_root_of_found).
- style: canon.

#### `disjoint_set_union_t::is_cache_root_of_found_valid(root_node, child)` (const) -- line 65
- summary: Checker: root is child's parent and root is its own root — validates a cached state.
- complexity: O(1) (derived).
- strengths: invariant predicate for tests/assertions.
- weaknesses: unused within this header (test/debug-facing helper living in production substrate).
- style: canon.

#### `disjoint_set_union_t::cache_root_of_found(root_node, child)` -- line 69
- summary: Full path compression: walks child→root setting every node's parent to `root_node`.
- complexity: O(depth) this call; amortized α(n) combined with find_no_cache_root + ranks (derived — standard union-find analysis).
- strengths: split into const-find + mutator gives callers control.
- weaknesses: none material.
- style: canon.

#### `disjoint_set_union_t::find_and_cache_root(child)` -- line 79
- summary: `cache_root_of_found(find_no_cache_root(child), child)` — the usual find.
- complexity: amortized O(α(n)) with ranks / O(log n) amortized rankless (derived).
- strengths: composition of the two halves.
- weaknesses: none.
- style: canon.

#### `disjoint_set_union_t::find_and_unite_root(i, j)` -- line 83
- summary: Finds both roots; if equal returns false; else links by rank (tie ⇒ parent's rank++) and returns true.
- complexity: amortized O(α(n)) (derived).
- strengths: rank+compression both present when storage allows; branchless tie/child selection via bools.
- weaknesses: no cycle into `find_and_unite` naming symmetry with `rankless_...`; fine.
- style: canon.

#### `disjoint_set_union_t::rankless_find_and_unite_root(parent, child)` -- line 108
- summary: Rankless variant (asserts `!has_ranks()`): find both, link child→parent blindly.
- complexity: amortized O(log n) (path compression only, derived).
- strengths: cheap mode for small/transient unions; explicit assert of mode.
- weaknesses: blind linking can build degenerate chains in adversarial orders (accepted trade-off, undocumented).
- style: canon.

#### `disjoint_set_union_t::is_united(parent, child)` -- line 120
- summary: Same-root query via two find_and_cache_root calls.
- complexity: amortized O(α(n)) (derived).
- strengths: mutates (compresses) on query — consistent with the rest.
- weaknesses: query is non-const because it compresses (callers must know).
- style: canon.

---

### dot.hpp -- origin: main
DOT (graphviz) export: formats a `basic_forest_t` digraph through the lib's own `format` engine using nested range transforms; styled face + iota-named plain face. Style verdict: **canon** — version_v first, requires-clause on the name array, MJZ_CX_ND_FN, noexcept; it's a thin formatting leaf and reads like one.

**the 12-18 other-components round 's finding ( PAID )** : the header did NOT compile from its own include set at the CALL SITE -- the emitters stream ` tuple_t ` rows but the tuple/range formatters ( ` byte_str/formatting/range_formatters.hpp ` ) were never included ( the in-tree fuzz only compiled via the alllib_import aggregate ) ; the servicemap user 's first emission died ~100 lines deep in ` format_to_pv ` . the include landed ; the lone-include TU verified ( the second of the matching.hpp class ) .

**codegen ( gcc-14 -O3 + clang-19 -O3 , the g1_substrate harness , k_dot_emit over 8192 nodes ) :** the emitter is a service call , not a kernel : gcc 's body is 384 insns with 49 calls ( every edge line rides the format engine 's append/format leaves -- the lazy views mean zero temporary containers , so the emitter 's own loops are just the row walks feeding calls ) while clang keeps a 149-insn wrapper with 5 calls ( the engine outlined as weak bodies -- same shape , different cut ) . the 34 gcc vec insns are the string-append memmoves widening . verdict : good-enough -- the dot face is honestly call-shaped ( it exists to marshal into the format engine ) , the views-abstraction claim holds in the binary ( no per-line buffers , no intermediate vectors ) , and the remaining cost is the engine 's own , catalogued in the formatting family 's records .

**variable one-liner:** `directed_graph_to_dot_style_v_<version_v>` (line 33): constexpr inline static string_view — default node/edge styling string.

#### `directed_graph_to_dot_styled<version_v>(edge_of_node_, edge_name_array, name, style)` -- line 41
- summary: Produces the full `digraph` text: header, style line, one `name[i];` per node (iota over node_count), and per node a row of `src -> dest;` lines via nested `views::transform` into `tuple_t`s fed to the format engine; requires-clause documents `{ edge_name_array[+node_index] }`.
- complexity: O(V+E) output-sized, O(V+E) extra for the string (derived).
- strengths: zero temporary containers — everything is lazy views into the formatter; default style/name params.
- weaknesses: requires-clause checks indexability but not formattability of the element type (errors surface deep in format); the `R"RAW(...)"` literal embeds odd indentation whitespace into the output; no way to style individual nodes/edges (single global style).
- style: canon.

#### `directed_graph_to_dot<version_v>(edge_of_node_, name, style)` -- line 76
- summary: Plain face: calls the styled variant with `views::iota(uintlen_t())` as the name array (numbers as labels).
- complexity: O(V+E) (forwards).
- strengths: textbook plain face with default args.
- weaknesses: none material.
- style: canon.

---

### opt/use_lists.hpp -- origin: fix
The sparse-engine support layer: `dedup_worklist_t` (owning single-allocation wrapper over the `basic_dedup_worklist_t` kernel), `event_use_lists_t` + `make_event_use_lists` (event-ordinal CSR + per-source re-run rows), and `make_phi_user_lists` (flat CSR of phi users per source value). Style verdict: **canon** — this is the most canon-aligned file of the group: big THE MODEL/THE KERNEL doc banners with discipline notes, kernel reuse over base.hpp, single flat arenas, junk guards (`uintlen_t(-1)` or past-the-end sources are skipped by contract), requires-clauses with noexcept callback contracts.

**struct one-liner:** `event_use_lists_t<version_v>` (line 95): `event_begin` (per-block event-ordinal offsets), `block_of_ordinal`, `block_of_phi`, `re_run_row` + `re_run_of` (CSR of event ordinals per re-run source) — the shared SSA-bundle tables reused by every sparse fixpoint engine.

**codegen ( gcc-14 -O3 + clang-19 -O3 , the g1_substrate harness , k_use_lists ) :** the two builders inline whole under both compilers ( gcc 1382 insns / clang 1528 -- one body each , no weak-body split ) and keep the count-fill discipline 's linear shape ( the ordinals sweep + the per-source re-run fill are back-to-back row walks , 150/83 loads gcc ) ; the worklist churn rides the packed-word ring : branch-free push/pop with the dedup flag test folded into the ring arithmetic , and the flag-zeroing sweeps vectorize ( 112 gcc / 67 clang vec insns ) . the 41-58 calls are the vector growth and the two sort leaves , never inside the fill loops . verdict : good -- the sparse-engine support layer sits at the single-allocation floor the banner promises , and the once-per-engine cost of building these tables is honestly linear in what they index .

#### `dedup_worklist_t::dedup_worklist_t(index_count)` (ctor, explicit) -- line 59
- summary: Allocates the single `std::vector<uintlen_t>(index_count, 0)` — flags and ring share one zero-initialized arena; capacity == fixed id space.
- complexity: O(index_count) time/space (derived).
- strengths: one allocation, zero-init contract stated in the banner; `explicit` prevents accidental size conversion.
- weaknesses: none material.
- style: canon.

#### `dedup_worklist_t::push(index)` -- line 64
- summary: Forwards to `kernel.push`; false = already pending; comment notes caller-side guards stay at the call site.
- complexity: O(1) (forwards).
- strengths: contract documented inline.
- weaknesses: none.
- style: canon -- documented forwarder.

#### `dedup_worklist_t::has_next()` -- line 67
- summary: Forwards to kernel.
- complexity: O(1) (forwards).
- strengths: trivial.
- weaknesses: none.
- style: canon.

#### `dedup_worklist_t::is_empty()` -- line 68
- summary: Forwards to kernel.
- complexity: O(1) (forwards).
- strengths: trivial.
- weaknesses: none.
- style: canon.

#### `dedup_worklist_t::size()` -- line 69
- summary: Forwards to kernel.
- complexity: O(1) (forwards).
- strengths: trivial.
- weaknesses: none.
- style: canon.

#### `dedup_worklist_t::max_size()` -- line 70
- summary: Forwards to kernel.
- complexity: O(1) (forwards).
- strengths: trivial.
- weaknesses: none.
- style: canon.

#### `dedup_worklist_t::pop_next()` -- line 74
- summary: Forwards to kernel; inline comment restates the flag-clears-before-the-engine-runs discipline.
- complexity: O(1) (forwards).
- strengths: the re-queue semantics documented at the point of use.
- weaknesses: none.
- style: canon.

#### `make_event_use_lists<version_v>(phis_of_block, events_of_block, total_source_count, re_run_source_of_event)` -- line 107
- summary: Builds the event-ordinal tables (`event_begin` count pass, `block_of_ordinal`/`block_of_phi` fill pass) and the re-run CSR: counts `re_run_row[source+1]++` for every event whose key source is valid (`!= -1 && < total_source_count` — junk tolerated by contract, documented in the banner), prefix-sums, allocates `re_run_of`, and fills via a copied cursor array. The key callback is queried twice per event (count pass + fill pass) — banner states "the lookups are the caller's cheap table reads".
- complexity: O(node_count + total_events + total_source_count) time and extra space (derived; two passes over events).
- strengths: canonical two-pass counting sort; junk-source guard both passes; requires-clause types the key callback `(block, event) -> uintlen_t noexcept`; everything sized before fill (param-style single allocation per row family).
- weaknesses: the key is queried twice per event (accepted, documented); the `fill` cursor vector is an extra O(S) allocation (a second use of `re_run_row` shifted by one would do).
- style: canon.

#### `make_phi_user_lists<version_v>(preds_of_block, phis_of_block, total_source_count, phi_operand_source_of)` -- line 185
- summary: Flat CSR of phi ids per source: for each block, for each phi, walk the block's pred ARCS (`edge_id_t` triples from the pred rows' own `edge_range()` — index, from = the row's block, to = the pred block, minted O(1)), query `phi_operand_source_of(phi, pred_arc)`; junk operands (`-1` / `>= total_source_count`) skipped by contract (duplicated operands intentionally list the phi twice — harmless no-op re-meet, documented); two-pass count+prefix+fill with a copied cursor array; returns `(row, users)` pair by value. The seat rides the NORMAL edge argument — the pred-side arc IS the whole identity available at O(1) here (the kernel walks the pred rows only; the BI arc belongs to the kernels that hold the bijection — the author 's ruling : no non-O(1) work for a wider id ).
- complexity: O(Σ_blocks phis(block)·preds(block) + total_source_count) time and extra space (derived).
- strengths: junk guard both passes; the pred-arc seat keeps the phi operand identity whole (CSR edge-index discipline, no bijection lookup demanded of the client); banner documents the model + the arc-discipline ruling precisely.
- weaknesses: same twice-query pattern as make_event_use_lists; same extra `fill` allocation; triple-nested loop is as dense as the layout allows.
- style: canon.

---


## group 2 -- the event / trigger dependency family ( deps / bdeps / udeps / rdeps / stated )

### deps_query.hpp -- origin: main
Bidirectional, two-direction-slot dependency graph: each node stores `directed_state_space_t` (current/trigger state pair + edge slab + satisfied-deps counter) for forward and backward. Core is `defuse_resolution_impl1`, a Kahn-style in-degree-0 propagation with speculative batched apply-list writes and software prefetch. Overall: mechanically faithful to the author canon (version_v first param, MJZ_CX_FN, noexcept everywhere, requires-clause callback contracts, ranges/views, uintlen_t), but it owns its storage (vectors, not client `zero_init_*`/`uninit_*` buffers), enforces node-state contracts via `asserts(...)` instead of requires-clauses, has zero doc banner (the determinism notes live only in stated_query.hpp), and is riddled with identifier misspellings (`degree`, `speculative`, `please_optimize_`, `ternary`). Verdict: solid kernel, partial canon voice.

**codegen ( gcc-14 -O3 + clang-19 -O3 , the g2_deps harness ) :** the wave kernel ( k_deps_waves : 4096-node DAG , ~6k edges , build + seed_all_nodes(forward) + run_all_callback with a plain capturing lambda defusing every id ) walks the two connection spans linearly with random gathers into the node array and sequential speculative apply-list stores . the flagship `defuse_resolution_impl1` stays OUTLINED in both compilers -- one direct call per defused node -- while the wave runner , the passive-trigger loop and the client lambda all inline into the caller in gcc ( 1337 wrapper insns , 3501 merged over the outlined bodies , 229 jcc , 80 loops , 599 xmm insns ; clang 947 / 2107 merged , 174 jcc , 136 xmm ) . the per-dependency node copy + branchless-select refresh vectorizes to xmm state pairs in gcc where clang stays mostly scalar ; loop bounds are span sizes known at entry , the branchy corners ( unrecoverable , duplicate-event ) are cold . vs the one-load-per-edge bound the codegen pays the copy-restore of the whole node per dependency ( the refresh takes the dependent by value ) plus the 2x bidirectional edge storage -- a real but small algorithmic cost . verdict : good-enough -- the per-node call is the client-loop/kernel split of the callback engine ( generic-ness price ) , not a codegen miss .

**concept `dependency_state_c<T, version_v>`** (line 30): enum state whose `to_underlying` is noexcept unsigned integral.
**enum `basic_dependency_graph_flags_e`** (line 259, `MJZ_ENUM_MATH_FOR` line 271): direction (forward/backward) + query_me/query_deps/unresolved_fail bits; `forward`/`backward`/`bidirectional` presets.

#### `state_to_str_impl_(e)` -- line 37
- summary: constexpr ADL dispatch: user `state_to_str(e)` if formattable, else `to_underlying(e)`.
- complexity: O(1) time/space.
- strengths: lets states format as names or numbers with one hook; used by all debug printers.
- weaknesses: none.
- style: canon — trailing `_` internal, constexpr noexcept.

#### `base_state_space_t::is_asleep()` -- line 58 (doc comment 59-65 explaining the 5-state lattice)
- summary: not incomplete && not triggered && not unrecoverable ("none of the above" state).
- complexity: O(1).
- strengths: the inline state-lattice doc is the only real algorithmic comment in the file.
- weaknesses: comment typos (`sucsuss`, `in-dgree`) -- both fixed in the 12-18 typo round.
- style: partial — good inline doc, but this is the only doc outside stated_query.hpp.

#### `base_state_space_t::is_unrecoverable()` -- line 68
- summary: `max_invalid <= current || max_invalid < trigger`, ANDed with incomplete — latched fatal error.
- complexity: O(1). style: canon (branchless via operator_and).

#### `base_state_space_t::is_incomplete()` -- line 73
- summary: `min(trigger,current) < max_invalid`. O(1). style: canon.

#### `base_state_space_t::is_triggered()` -- line 77
- summary: latch: `trigger <= current < max_invalid`. O(1). style: canon.

#### `base_state_space_t::canonicalize()` -- line 80
- summary: clamps current/trigger into valid range, trigger raised to current unless unrecoverable.
- complexity: O(1).
- weaknesses: silently repairs invalid input instead of erroring (junk tolerated by contract, consistent with family voice).
- style: canon naming/shape.

#### `base_state_space_t::operator==` -- line 87
- defaulted. O(1). style: canon.

#### `base_state_space_t::refresh(fresh)` -- line 89
- summary: monotone state merge: takes `min(current)` with fresh, latches unrecoverable; returns `!is_unrecoverable()`. Uses the odd pattern of calling `cpy.error(msg)` on a throwaway copy to compute the bad branch's value.
- complexity: O(1).
- strengths: branchless select between bad/good copies via `bit_branchless_teranary`.
- weaknesses: `std::ignore = cpy.error(...)` builds the error state unconditionally then discards it — hard to read; the error *message* string argument is dead (never stored/printed) in all uses.
- style: partial — clever but voice-specific; error strings are decorative.

#### `base_state_space_t::error(auto&&)` -- line 98
- summary: latch failure: trigger=max_invalid-1, current=max_invalid; returns false. Comment explains the "changed A under B's feet" hazard.
- complexity: O(1).
- style: partial — return-code discipline (no exceptions) matches family voice, message param unused.

#### `base_state_space_t::basic_format_specs_formatted_pv_fn_` -- line 106
- formatting protocol hook → `state_to_str_impl_`. O(1). style: canon (matches the repo-wide formatted protocol).

#### `directed_state_space_t::refresh_dependency_triggers(old, fresh)` -- line 130
- summary: propagate a dependency's state change into this dependent: refresh state, detect regressions (`fresh.current < trigger || trigger <= old.current`), dec in-degree; selects bad/good copy branchlessly.
- complexity: O(1).
- strengths: single-word state machine, no branches.
- weaknesses: extremely dense; correctness of the bad-flag OR chain is not obvious and untested by any visible static assert.
- style: partial.

#### `directed_state_space_t::can_trigger()` -- line 140
- summary: not unrecoverable/triggered, active_connections == connection_count, incomplete — i.e. all deps satisfied.
- complexity: O(1). style: canon (branchless operator_and chain).

#### `directed_state_space_t::refresh_dependency_defuse(fresh)` -- line 147
- summary: three-way branchless merge (bad/lessme/badme) implementing dependent-side state update on defuse; returns !(bad||baded).
- complexity: O(1).
- weaknesses: same opacity as refresh; 4 temporary copies of the whole node (me/lessme/badme/cme) per call.
- style: partial.

#### `directed_state_space_t::make_dependency(fresh)` -- line 164
- summary: edge-creation contract: rejects unrecoverable provider, completed provider short-circuits (dec in-degree), regression → error latch.
- complexity: O(1).
- strengths: `MJZ_MOSTLY_UNLIKELY` annotations on cold paths.
- weaknesses: returns bool but the caller (`make_edge_impl2`, line 481) checks it while the uni variant's counterpart never latches — asymmetric contracts between variants.
- style: partial.

#### `directed_state_space_t::is_actively_triggered()` / `is_passively_triggered()` -- lines 183, 187
- summary: tag test on `active_connections` (uintlen_t(-1)/(-2) tags) with comma-and-true assert of consistency. O(1).
- weaknesses: sentinel values smuggled through a counter field; assert-as-expression is unusual.
- style: partial.

#### `directed_state_space_t::actively_trigger()` -- line 191
- sets tag + trigger=current. O(1). style: canon (MJZ_CX_AL_FN hot accessor).

#### `directed_state_space_t::passively_trigger()` -- line 196
- active→passive latch, returns whether it was active. O(1). style: canon.

#### `directed_state_space_t::get_passive_trigger()` -- line 203
- optional<states_e> of the latched trigger. O(1). style: canon.

#### `directed_state_space_t::defuse(fresh)` -- line 208
- summary: end-of-event latch: rejects defuse-while-ignited (`bad = fresh.is_triggered()`), resets active_connections=0, refreshes state.
- complexity: O(1).
- weaknesses: builds the error branch copy (`mer`) unconditionally again.
- style: partial.

#### `directed_state_space_t::dec_zero_in_degree()` -- line 222
- summary: ++active_connections, returns whether it reached connection_count (in-degree-0 test, Kahn). O(1). style: canon.
- weaknesses: name says "dec" but increments (counting-up convention, opposite of udeps' counting-down in_degree) — cross-file confusion.

#### `directed_state_space_t::format_node_state_direct(span)` / `format_node_state_direct_dot()` -- lines 230, 242
- summary: debug string builders via `fmt_litteral_ns::operator_fmt` with "current/trigger/active/needed/connections" fields.
- complexity: O(1) nodes + O(deg) for connections span (derived).
- style: canon formatting integration; dot-variant duplicated in udeps/rdeps.

#### `directed_state_space_t::basic_format_specs_formatted_pv_fn_` -- line 253
- delegates to format_node_state_direct({}). style: canon.

#### `basic_dependency_graph_base_t::format_node_state(me)` / `format_node_state_dot(me)` -- lines 304, 313
- per-node printer covering both directions. O(deg). style: canon; duplicated ×3 files.

#### `dependency_node(me)` (×2 overloads) -- lines 322, 327
- aligned access into the node array via `assume_aligned<std::bit_floor(sizeof(...))>`; nodes are `alignas(bit_floor)` arrays of two directions.
- complexity: O(1).
- strengths: explicit alignment discipline for the hot array.
- weaknesses: `dependency(me, direction)` (lines 333/337) then indexes `[!direction]` — double negation for callers; easy to get backwards.
- style: partial — the `[!direction]` indirection is the file's own voice.

#### `make_resolution_query_impl_(&can_trigger_, &node_dependency_, node_opposite_)` -- line 341
- summary: speculative query application: copy node, test can_trigger, actively_trigger, reject duplicate event if opposite direction already active; commit only if can_trigger.
- complexity: O(1).
- strengths: clean commit/rollback split via branchless select.
- style: canon naming (trailing `_`, `_impl_`).

#### `defuse_resolution_impl1(id, flag_args, space)` -- line 355
- summary: THE kernel. Defuse one ignited node: restore on RAII exit; prefetch batch of 4 over own+opposite connection spans (clamped-index prefetch lambda lines 365-374); Kahn comment at 388; refresh defuse state over dependencies; speculatively resize apply-list by reserve amount (397-410) and write committed entries via raw pointer; then Kahn in-degree-0 propagation over opposite span (comment 422-423) with speculative trigger + apply-list append.
- complexity: O(indeg(v)+outdeg(v)) time, O(1) extra space + apply-list growth — matches stated_query.hpp banner line 80-81 exactly.
- strengths: deferred-commit apply list avoids per-edge vector growth; prefetch pipeline; branchless selects; `MJZ_RAII_RELEASE` guarantees node restoration on early return.
- weaknesses: (1) three nested scopes + two RAII releases make ownership of `size_real_apply_list_size` hard to audit; (2) speculative writes into a shared vector then shrink — correct as written but one wrong increment silently corrupts the wave; (3) asserts-based contracts (`asserts(please_optimize_)`) rather than requires; (4) no determinism note locally (only in stated_query.hpp).
- style: partial — callback-driven kernel + allocation discipline are canon; control flow opacity and assert contracts are not.

#### `events_running()` -- line 443
- `!m_applied_list.empty()`. O(1). style: canon.

#### `run_resolution_queries(execute_resolution_wave_fn)` -- line 446
- summary: wave runner: swap applied/apply lists, passively_trigger every applied id in BOTH directions (with assert at 459), build `views::transform` id view, `static_assert` the callback contract (noexcept), invoke, RAII-clear applied list. Returns whether more events are pending.
- complexity: O(K) + callback cost; whole algorithm O(K+E_K) per wave per stated_query.hpp banner lines 83-84.
- strengths: static_assert'd callback contract is exactly the canon requires-style discipline; double-buffered lists = zero alloc per wave steady-state.
- weaknesses: near-verbatim duplicate in udeps_query.hpp:359 and rdeps_query.hpp:225 (only the passive-trigger loop differs); `std::move(id_view)` on a view is a no-op move that looks meaningful.
- style: canon for the contract machinery; duplication is a family-level defect.

#### `make_edge_impl2(direction, dependency_i, dependent_i, extra_later)` -- line 478
- summary: single-direction edge push with allocation hint. O(1) amortized. style: canon.

#### `make_edge_impl(direction, dependency_i, dependent_i, extra_later_dependency, extra_later_dependent)` -- line 491
- summary: bidirectional edge = two impl2 calls (line 512-515) with self-loop rejection and 4-way prefetch block (498-511).
- complexity: O(1) amortized time.
- weaknesses: prefetch block prefetches `a1.data()+a1.size()` (one-past-end) — technically fine for prefetch but reads like an off-by-one; the two extra_later params are positional and easy to swap.
- style: partial.

#### `edge_reserve_impl(extra_later)` -- line 518 / `make_node_temp_impl(f,b)` -- line 522 / `make_nodes_impl(count,f,b)` -- lines 530 / `reserve_impl(node,edge)` -- line 539
- reserves and node allocation; `reserve_impl` reserves `2*(node+edge)` slots for connections because edges are stored twice. O(n) reserve. style: canon (documented bidirectional doubling is good).

#### `query_bimpl(id, direction)` -- line 549
- unchecked query through make_resolution_query_impl_, appends to apply list. O(1). style: canon (`_bimpl` suffix family).

#### `defuse_bimpl(id, fresh, direction, query_me, query_deps)` -- line 559
- thin forwarder to defuse_resolution_impl1. O(deg). style: canon (thin face over kernel).

#### `is_unrecoverable_bimpl` / `is_unresolved_bimpl` / `is_failed_bimpl` -- lines 566, 572, 577
- direction-masked state predicates. O(1). style: canon.

#### `view_all_fail_ids_bimpl(forward_, backward_, unresolved_fail_)` -- line 582
- iota|transform|filter pipeline of failing node ids. O(1) construction, O(V) per evaluation (derived). style: canon (C++20 views).

#### `node_count()` -- line 593 / `operator<<` -- line 598 / `reserve_per_node` -- line 604 / `reserve` -- line 607 / `get_node` -- line 612 / `get_node_cref` -- line 618
- small accessors; `get_node` returns `std::optional<node>` and `get_node_cref` returns `optional_ref_t` after `is_inbounds` — bounds-checked, unlike rdeps. style: canon.

#### `format_graph_state()` -- line 625 / `format_graph_dot(name)` -- line 635 / `format_graph_dot(name, style)` -- line 644
- whole-graph printer: per node, dot edge list from direction-0 connections via nested views|transform with tuple join.
- complexity: O(V+E) time and O(V+E) string allocations (derived).
- weaknesses: quadratic-ish allocation churn per call (no arena), duplicated nearly verbatim in udeps_query.hpp:419-468; rdeps has no counterpart.
- style: partial.

#### `make_edges(id, child_is)` -- line 674 / `make_edges(ids, child_i)` -- line 689 / `make_edge(id, child_i)` -- line 704
- fan-out / fan-in / single edge builders with bounds checks and decrementing `extra_later` allocation hints (correctly routed to the slab that accumulates the edges — verified by tracing impl2 argument order).
- complexity: O(k) amortized.
- weaknesses: fan-in version at 698 passes `(false, child_i, id, extra_later, 0)` — argument order differs from the fan-out call at 683 `(true, id, child_i, extra_later, 0)`; symmetric but demands the reader re-derive direction semantics each time.
- style: partial.

#### `make_node(f_space, b_space)` -- line 712 / `make_nodes_get_first(count, f, b)` -- line 719 / `make_nodes(out_is, f, b)` -- line 726
- node creation with mandatory `canonicalize()` of both state spaces. O(k). style: canon.

#### `is_inbounds(id)` -- line 739
- O(1). style: canon.

#### `query(id, direction)` -- line 742 / `defuse(id, fresh, direction)` -- line 757
- flag-dispatching faces over query_bimpl/defuse_bimpl; defuse canonicalizes fresh first. O(deg). style: canon (thin face).

#### `query_forward` / `query_backward` / `query_bidirectional` -- lines 775, 778, 781
- flag presets. O(deg). style: canon.

#### `defuse_forward` / `defuse_backward` / `defuse_bidirectional` -- lines 787, 791, 796 (with `resolved_state_v` static at 784)
- convenience defuse with default resolved state; bidirectional ORs the two results. style: canon.

#### `seed_all_nodes(direction)` -- line 802
- summary: query every node in both selected directions, count seeds and invalid states.
- complexity: O(V) (+O(deg) per successful query).
- weaknesses: returns `tuple_t<uintlen_t,uintlen_t,uintlen_t>` while udeps/rdeps seed_all_nodes return a scalar — family API asymmetry.
- style: partial.

#### `is_unrecoverable(i, direction)` -- line 822 / `is_failed(i, direction)` -- line 831 / `is_unresolved(i, direction)` -- line 841 / `view_all_fail_ids(direction)` -- line 850
- flag-masked predicates + view. O(1)/O(1)/O(1)/O(V)-eval. style: canon.

**struct `previous_states_t`**: (line 858) `{node_id_t id; optional<states_e> forward; optional<states_e> backward;}` — the "signal" payload handed to events; data-only.

#### `passive_trigger(id)` -- line 863
- converts an applied id into a `previous_states_t` signal by passively latching both directions. O(1). style: canon.

#### `run_one_callback(fn)` -- line 871 / `run_all_callback(limit, fn)` -- lines 883
- requires-clause'd faces over run_resolution_queries; run_all loops while limit and events pending, returns remaining limit. THE CLAUSE now spells the kernel 's REAL argument type -- `node_id_view_t_<version_v>` ( the to_node_id_fn_ transform view over the applied list , the zero_transform_of_t pattern ) , not the span the old clause claimed ( a span-typed callback passed the clause then died inside run_resolution_queries ' static_assert -- the lying-clause class ; the same honest spelling landed in udeps and rdeps ) .
- complexity: O(waves × (K+E_K)).
- style: canon — requires-clause callback contract exactly per canon; but verbatim duplicated in udeps:585/597 and rdeps:361/373.

#### `get_connections_view()` -- line 896 / `get_range_index_view()` -- line 899 / `get_range_id_view()` -- line 908 / `basic_format_specs_formatted_pv_fn_` -- line 917 / `clear()` -- line 921
- views over the flat connection arena (span of uintlen_t); clear() asserts !events_running() then clears 4 members. style: canon.

**alias `previous_states_t<version_v, max_invalid_state_v>`** (line 930): re-export of nested type. style: canon.

---

### bdeps_query.hpp -- origin: main
Shared storage backend for the family: `base_node_id_t` handle, `base_edges_ids_t` edge-slab descriptor, and `base_edge_connections_list_t` — a single `vector<uintlen_t>` arena of edge slabs with 64 power-of-2-bucketed free lists. Overall: this is the family's own storage voice (per the banner task note), and it deliberately rejects CSR ("it cant be a 'Compressed Sparse Row', my graph evolves dynamically", line 60). Judged against the canon it is a split verdict: the arena+free-list scheme is *exactly* the canon's "allocation optimization (single arenas, free lists OK)", the macros/naming/noexcept are perfect — but the signed-magnitude encoding (negative begin index = explicit capacity field, negative length = implicit pow2 capacity) is far outside the flat-CSR discipline, is underdocumented, and the header pulls the entire formatting subsystem (lines 28-29) into a storage backend just for one format hook. Verdict: partial, but honest substrate.

**codegen ( gcc-14 -O3 + clang-19 -O3 , the g2_deps harness ) :** the arena churn kernel ( k_bdeps_arena : 64k mixed push / delete / heuristic-push reps over 48 slabs ) is random slab picks + sequential slab data + bucketed free-list pops , and the sign gymnastics compile to branchless bit ops ( bsr / countr_zero for the bit_ceil and pow2 checks ; the in-place pow2 promotion is one compare + sign flip exactly as designed ) . gcc keeps one outlined push chain and vectorizes the reserve_edge_list_impl copy loop ( 430 wrapper insns , 1082 merged , 107 jcc , 36 loops , 70 xmm ) ; clang keeps three separate outlined bodies ( push_back , edge_list_expand , the heuristic overload -- 265 / 701 merged , 67 jcc , 8 loops , zero xmm , 15 muldiv from the exchange heuristics vs gcc 's 7 ) . no bounds-check branch dominates any loop . vs a plain bump allocator the free-bucket scan ( mask & ~(cap_ceil-1) + countr_zero ) costs a handful of ops per pop -- constant , fine . verdict : good .

**struct `base_node_id_t<version_v>`**: (line 33) trivially-relocatable uintlen_t handle with sentinel_v=-1; `operator bool` (41), `operator!` (44), defaulted `<=>`/`==` (45-47), default ctor = sentinel (49), `index()` (50), explicit ctor (51), format hook (52) — all O(1), all canon.

#### `base_edges_ids_t::connection_count()` -- line 65
- `|m_connections_length|` via max(l,-l). O(1). style: canon branchless.

#### `base_edges_ids_t::connection_index_ids()` -- line 68
- returns `basic_index_range_t{.i=|begin|,.n=count}`. O(1).
- weaknesses: the |begin| abs() hides that negative begin means "capacity field precedes data".
- style: partial.

#### `expand_valid_impl(count)` / `emplace_back_valid_impl()` -- lines 74, 82
- grows |length| by count, returns old end index. O(1). style: partial (sign gymnastics).

#### `has_capacity_field()` -- line 86 / `capacity_field_index()` -- line 89 / `has_implicit_capacity()` -- line 92 / `implicit_capacity()` -- line 96
- the encoding: begin<0 → capacity stored in `connections_list[~begin]` (value = capacity-1); length<=0 → implicit capacity = bit_ceil(-length) (or 0). O(1).
- strengths: two capacities for the price of sign bits; zero per-slab overhead for pow2 slabs.
- weaknesses: triple-duty sign encoding with one inline comment (125-127) for the whole scheme; nothing documents the capacity-1 offset pairing between allocate (200) and get_capacity/deallocate.
- style: off vs canon CSR discipline — this is the documented family-voice departure.

#### `get_connections(connections_list)` -- line 103
- bounds-checked subspan of the arena; empty span if range not inside [0,size]. O(1). style: canon (junk tolerated by contract).

#### `get_capacity(connections_list)` -- line 112
- implicit capacity or stored field (fallback: connection_count). O(1). style: partial.

#### `base_edge_connections_list_t::connections_free_list_pop_impl(free_index)` -- line 131
- pops head of bucket free list (1-based index encoding; head<0 = slab has capacity field); maintains mask bit. O(1).
- weaknesses: 1-based/negative index encoding again; asserts head nonzero.
- style: partial.

#### `connections_free_list_push_impl(free_index, index)` -- line 144
- push with same encoding. O(1). style: partial.

#### `deallocate_connections(index, capacity)` -- line 151
- summary: return slab to bucket `log2(bit_floor(capacity))`; non-pow2 capacities store the remainder count in-slot and are re-marked via ~index (162-165).
- complexity: O(1).
- strengths: splits odd capacities into a pow2 bucket + inline remainder — no rounding waste on free.
- weaknesses: reader must reconstruct that stored value is capacity-1 from allocate's `--capacity` (line 200).
- style: partial.

#### `allocate_connections(&capacity, implicit_field)` -- line 169
- summary: bump-allocate at arena end (resize by exact_cap) or pop smallest fitting free bucket (`mask & ~(cap_ceil-1)` countr_zero); returns signed index (negative = explicit capacity field); writes capacity-1 field when needed.
- complexity: O(1) amortized (vector resize), O(1) free-list path.
- strengths: exact-fit bump allocation avoids bucket waste; mask compare at 177 correctly detects "no bucket >= cap_ceil".
- weaknesses: the assert pair ( the size wrap + the exact_cap <= 2^63 ceiling -- the bit_ceil overflow boundary would walk connections_free_list_heads[64] OOB ) is the only guard; three return paths with different index sign conventions.
- style: partial.

#### `reserve_edge_list(extra_later)` -- line 204 / `reserve_connections_list(reserve_val)` -- line 212 / `edge_reserve_all(v)` -- line 215 / `get_expected_edges_per_node()` -- line 218
- vector reserve with `*2+2` growth heuristic and +32 pad; per-node edge expectation setter/getter. O(n). style: canon (allocation optimization).

#### `reserve_edge_list_impl(&new_direct, new_capacity, &implicit_field)` -- line 222
- summary: grow a slab: allocate new, copy elements one-by-one through the arena (loop 235-238), deallocate old. THE EARLY-RETURN branch ( new_capacity <= old_capacity -- no allocation happens ) now clears the by-ref `implicit_field` BEFORE returning : the caller 's negation ( edge_list_expand 's tail ) then never re-encodes a slab that kept its standing capacity -- the stale-flag sign flip that once turned a live slab 's length negative ( the capacity field disagrees , the delete frees the wrong span , a later push walks the promotion branch into an EMPTY connections view ) .
- complexity: O(old_count) time (derived from copy loop).
- strengths: one line answers the arena 's worst corruption path ( forced pushes with standing capacity ) ; the engines ' 3-arg path never hit it ( the exchange-bumped heuristic forces a real realloc ) , the arena 's public face did .
- weaknesses: `prefer_cap` (230) is assigned but only used in the `implicit_field &= prefer_cap == new_capacity` line 239 — new_capacity is never modified, so that clause is dead-ish/always-true as written; suspicious code, flagged not fixed.
- style: partial.

#### `edge_list_expand(new_direct, add_count, force_realloc)` -- line 242
- summary: grow to max(expected_edges_per_node, bit_ceil(count+add)) unless capacity suffices; flip length negative if implicit capacity was chosen.
- complexity: O(count) on realloc path, else O(1). style: partial.

#### `edge_list_push_back(&direct, push_val, force_realloc=false)` -- line 259
- summary: fast path (263-271): when exactly full and count+1 is a pow2, flip to explicit capacity field in place via `~begin` — no realloc; else edge_list_expand. THE PROMOTION PREPENDS : the field slot becomes data[0] and the pushed value lands at the FRONT of the slab ( connection lists are UNORDERED SETS -- the span order after a promotion is [ new , old... ] , pinned by the netlist usage 's E-series ) .
- complexity: O(1) amortized.
- strengths: the in-place implicit→explicit capacity promotion is genuinely clever arena work.
- weaknesses: the `~begin` trick is one comment-free line (268).
- style: partial.

#### `edge_list_delete(&old_direct)` -- line 277
- summary: the delete takes the descriptor BY REFERENCE and resets it ( begin = 0 , length = 0 ) after returning the slab to the free list -- the caller 's stale descriptor can never alias a recycled block again ( the double-delete / stale-slab hazard the by-value spelling pushed onto every caller ; the rdeps engine 's std::exchange dance is retired with it ) .
- complexity: O(1).
- strengths: the null-after-delete contract is one line pair ; the in-tree caller simplifies to the plain call .
- weaknesses: none material.
- style: canon.

#### `edge_list_push_back(&direct, push_val, extra_later)` -- line 282
- summary: heuristic overload: force realloc if `extra_later > 2` and remaining capacity < extra_later; temporarily raises the global `expected_edges_per_node_v` via std::exchange, then restores.
- complexity: O(count) worst case.
- weaknesses: mutates and restores shared mutable heuristic state per push -- re-entrancy hazard and invisible coupling; the `force_realloc &= !!extra_later` line 294 is redundant; the OVERLOAD PAIR is AMBIGUOUS on an integer literal ( `push_back(node , v , 7)` -- bool vs uintlen_t , a hard error not a silent wrong ; spell `false` or `uintlen_t(7)` explicitly -- the rename is the author 's call ) .
- style: partial.

#### `clear()` -- line 298 / `operator std::span<const uintlen_t>()` -- line 305
- clears arena + all 64 free-list heads; span conversion for read access. O(1)/O(1). style: canon.

---

### udeps_query.hpp -- origin: main

> the 12-18 other-components round : the `exeute` parameter typos fixed ( -> execute , udeps + rdeps , 19 sites ) ; the recalc user pinned the family 's folklore contracts ( is_unresolved = not-finished not broken ; error() silently bumps the degree ; run_all_callback answers the REMAINING limit ; no cycle detection ) in usage_recalc.hpp -- header-side notes are the author 's call .
Unidirectional dependency graph: `uni_dependency_node_base_t` packs a 2-bit state mask + in-degree into ONE uintlen_t (in-degree counts DOWN from edges-added to 0, opposite of deps_query.hpp's counting-up `active_connections`), `uni_dependency_node_t` adds the edge slab, and `basic_uni_dependency_graph_base_t` is the full graph with the same wave machinery as deps_query.hpp. Overall: mechanically canon like deps_query.hpp (same macros, requires-clause callbacks, views, bounds-checked faces), the packed node is elegant and cache-friendly, but it is textually ~70% duplicated with deps_query.hpp/rdeps_query.hpp (run_resolution_queries, run_one/all_callback, format_*, reserve family) with no shared base, the file has zero doc banner, and "dependency" vs "dependency" spellings coexist. Verdict: partial.

**codegen ( gcc-14 -O3 + clang-19 -O3 , the g2_deps harness ) :** the packed single-word node pays off at the codegen level : the whole `defuse_resolution` kernel inlines INTO the client wave callback in gcc ( k_udeps_waves : 1164 wrapper insns , 1815 merged over the outlined bodies , 192 jcc , 61 loops , 123 xmm , zero defuse calls -- half the deps twin 's 3501 merged insns , matching the one-direction one-word state ) . clang does not go that far : `defuse_resolution` stays a call per defused node and the checked `query` face stays a real call site inside seed_all_nodes ' loop ( udeps_query.hpp:547 -- n calls per seed sweep ; 613 / 1685 merged , 169 jcc , 66 xmm ) . access is the arena slab scan + one random gather per dependant , loop bounds the span sizes at entry . verdict : good in gcc , good-enough in clang -- the per-node seed query call is a real outline miss , the per-node defuse call is the family-wide engine-split price .

**struct `uni_dependency_node_base_t<version_v>`** (line 31): data-only layout — `uintlen_t node_in_degree_and_mask` with `state_mask_e {sentinel=0b00, ready=0b01, active=0b10, passive=0b11}` in low 2 bits, in-degree in the high bits.
- `in_degree()` (44), `inc_degree()` (47), `dec_degree()` (52): `± (mask_v+1)` = ±(4) per degree so the mask bits survive. O(1). canon branchless.
- `state()` (57), `set_state(s)` (60): mask read/write. O(1). canon.
- `is_sentinel()` (65), `is_ready()` (66), `is_passively_triggered()` (67), `is_actively_triggered()` (70): O(1) tag tests. canon.
- `can_trigger()` (73): in-degree 0 && ready. `is_complete()` (76): !in-degree && sentinel. `is_unrecoverable()` (79): in-degree && sentinel — dead node with pending deps. O(1). canon (operator_and).
- `actively_trigger()` (83): assert can_trigger, set active. O(1). canon.
- `speculative_dec_degree(&exeute)` (88), `speculative_actively_trigger(exeute)` (95), `speculative_error(exeute,msg)` (100): branchless guarded mutations used by the defuse kernel; speculative_error bumps in-degree and latches sentinel so a bogus completion poisons the node. O(1). partial (message param decorative).
- `passively_trigger()` (107): active→passive latch with pre/post asserts. `as_sentinel()` (112). O(1). canon.
- `error(msg)` (116): latch sentinel, +1 in-degree if zero (so it reads unrecoverable). O(1). partial.
- `defuse(is_completed)` (123): passive → sentinel (complete) or ready (yield to re-trigger). O(1). canon.

**struct `uni_dependency_node_t<version_v>`** (line 130): node base + `base_edges_ids_t` slab. `format_node_state_direct` (134), `format_node_state_direct_dot` (142), format hook (149) — O(deg) string builders, canon formatting, duplicated ×3 files.

#### `basic_uni_dependency_graph_base_t::dependency(me)` / `dependency_base(me)` (×2 each) -- lines 172-186
- unchecked node refs. O(1). canon.

#### `prefetch_dependency(me)` -- line 187 / `prefetch_dependency_base(me)` -- line 195
- compile-time-gated (`mjz_do_prefetch_v`) double prefetch of base+derived subobjects. O(1). canon; verbatim duplicated in rdeps_query.hpp:67/75.

#### `make_resolution_query(id)` -- line 201
- unchecked: if can_trigger → actively_trigger + emplace to apply list, return success. O(1) amortized. canon.

#### `defuse_resolution(id, (as_complete, query_me, query_deps))` -- line 210
- summary: uni defuse kernel: speculatively resize apply list (`query_deps&&as_complete` × span + 1, line 221-223) with RAII shrink (226-234); prefetch batch 8 (235-244); defuse node under RAII restore, early-return false on bad state (247-252); then Kahn-style loop over dependants: speculative_error on sentinel deps ("premature completion", 268-269), speculative_dec_degree to 0, speculative trigger + apply-list commit when query_deps.
- complexity: O(outdeg(v)) time, O(1) extra space (derived from the single loop; consistent with stated_query.hpp banner O(indeg+outdeg) for the bidirectional case).
- strengths: sentinel-check with explicit "premature completion" poisoning; deferred-commit apply list; all branchless.
- weaknesses: ~95% duplicated in rdeps_query.hpp:90 with a *different failure policy* (see rdeps); raw-pointer arithmetic into `m_nodes.data()` (214) hand-rolled instead of using the `dependency_base()` accessor it already has.
- style: partial.

#### `make_node_temp_impl(complete)` -- line 281 / `node_count()` -- line 288 / `make_nodes_impl(count, complete)` -- line 291
- batch node creation with optional pre-completed (sentinel) state. O(k). canon.

#### `make_edge_impl2(ret, dependency_i, dependent_i, extra_later_dependent)` -- line 298
- pushes edge onto dependency's slab, returns `ret` unchanged — the error/carry flag is threaded through as a parameter. O(1) amortized. partial (odd API: caller computes success before calling).

#### `make_edge_impl(dependency_i, dependent_i, extra_later_dependent)` -- line 307
- summary: edge contract: self-loop reject; provider complete → plain edge; dependent live → inc in-degree + edge; dependent complete (sentinel) → `error("premature completion")` **but still stores the edge** (321-323) and returns the error flag.
- complexity: O(1) amortized.
- weaknesses: storing the edge on an already-completed node (while poisoning it) is defensible but undocumented; rdeps asserts where this returns — family contract asymmetry.
- style: partial.

#### `edge_reserve_impl` -- line 326 / `reserve_impl` -- line 330 / `reserve_per_node` -- line 396 / `reserve` -- line 400
- reserve family; note reserve_impl here does NOT double the edge estimate (unlike deps_query.hpp:546's `2*(...)`) — correct, uni stores each edge once. O(n). canon.

#### `format_node_state(me)` -- line 339 / `format_node_state_dot(me)` -- line 348 / `events_running()` -- line 355
- O(deg)/O(deg)/O(1). canon; duplicated ×3.

#### `run_resolution_queries(fn)` -- line 359
- identical wave runner to deps_query.hpp:446 but passively-triggers single direction without the both-directions assert. O(K)+callback. Weakness: third copy of the same 29 lines. style: partial (dedup miss).

#### `operator<<` -- line 389
- iostream gate to format_graph_dot. canon (MJZ_WITH_iostream guard).

#### `get_node(i)` -- line 405 / `get_node_cref(i)` -- line 412
- optional/optional_ref returns after is_inbounds — bounds-checked like deps, unlike rdeps. O(1). canon.

#### `format_graph_state()` -- line 419 / `format_graph_dot(name)` -- line 429 / `format_graph_dot(name, style)` -- line 438
- near-verbatim copy of deps_query.hpp:625-672 (only direction index differs). O(V+E) allocations. style: partial (duplication).

#### `make_edges(dependency_i, dependent_ids)` -- line 470 / `make_edges(dependency_ids, dependent_i)` -- line 487 / `make_edge(...)` -- line 501
- checked fan-out/fan-in/single builders with decrementing extra_later hint; fail-fast on any out-of-bounds id (returns false mid-way — partial mutation left behind). O(k) amortized. partial (no rollback on failure).

#### `make_node(complete=false)` -- line 509 / `make_nodes_get_first(count, complete)` -- line 513 / `make_nodes(out_is, complete)` -- line 518 / `is_inbounds(id)` -- line 525
- node creation faces, all append-only (no recycling — that's rdeps' job). O(k). canon.

#### `query(id)` -- line 529 / `defuse(id, as_complete, query_me, query_deps)` -- line 535
- bounds-checked faces over make_resolution_query / defuse_resolution; defuse takes three defaulted bools where deps takes a flags_e enum — API asymmetry between variants. O(deg). partial.

#### `seed_all_nodes()` -- line 544
- query all nodes, return seed count. O(V). Weakness: scalar return vs deps' 3-tuple. canon mechanics.

#### `is_unrecoverable(i)` -- line 552 / `is_complete(i)` -- line 558 / `is_unresolved(i)` -- line 564 / `is_failed(i, unresolved_fail)` -- line 570 / `view_all_fail_ids(unresolved_fail)` -- line 575
- checked predicates + iota|transform|filter view. O(1)…O(V)-eval. canon.

#### `run_one_callback(fn)` -- line 585 / `run_all_callback(limit, fn)` -- line 597
- requires-clause'd faces; verbatim duplicate of deps_query.hpp:871/883 and rdeps_query.hpp:361/373 ( the honest node_id_view_t_ clause spelling landed in all three ) . style: canon per-entry, family-level duplication.

#### `get_range_index_view()` -- line 610 / `get_range_id_view()` -- line 619 / `basic_format_specs_formatted_pv_fn_` -- line 628 / `get_connections_view()` -- line 632 / `clear()` -- line 636
- range views over flat arena; clear asserts !events_running(). O(1) construction. canon.

---

### rdeps_query.hpp -- origin: main

> the 12-18 other-components round : the recycle user pinned the recycling session ( zero-growth slot reuse , wave orders matching a naive Kahn oracle exactly ) and flagged is_failed ≡ is_unresolved + the no-bounds-checking contract ( usage_recycle.hpp ) .
"Unsafe unidirectional DAG variant, it does node recycling" (line 32): extends the udeps design with an `m_free_list` of node slots; `defuse_and_free` returns nodes to the pool and deletes their edge slabs. Overall: the weakest file of the family on canon voice — it is a fork of udeps_query.hpp (dependency/dependency_base/prefetch/run_resolution_queries/format_node_state/run_one_callback/run_all_callback/make_edges×2/make_edge/reserve family/clear are all clones), but the clone *diverged on error handling*: where udeps returns false, rdeps `asserts(asserts.assume_rn, false)` and keeps going, i.e. release builds silently continue after contract violations. It also drops all bounds checking (no is_inbounds), drops format_graph_state/dot, operator<<, and the range views, renames defuse to `defuse_and_free`/`defuse_and_yield` (misspelled "yield"), and `is_failed` silently means `is_unresolved` (line 349-351) with a different semantic than udeps' is_failed. Verdict: partial-to-off.

**codegen ( gcc-14 -O3 + clang-19 -O3 , the g2_deps harness ) :** the recycle kernel ( k_rdeps_recycle : build + seed + run_all_callback with `defuse_and_free` per id + 512 make_node recycling pops ) keeps `defuse_resolution` outlined in both compilers ( one call per freed node ) ; the recycling tail -- edge_list_delete to the bucket list , node reset , free-list push , the LIFO pops -- inlines into the wrapper ( gcc 1767 own / 2331 merged insns , 251 jcc , 74 loops , 241 xmm ; clang 1022 / 1891 merged , 188 jcc , 31 loops ) . gcc additionally keeps two small lambda bodies as calls inside the wave machinery . the freed-slab writes are random-index arena stores + the same branchless bit ops as the udeps twin , loop bounds known at entry , and the 10 muldiv ( gcc ) ride the pow2 bucket encoding . verdict : good-enough -- same shape as udeps minus the bounds checks , the per-node call is the family-wide split price .

#### `dependency(me)` / `dependency_base(me)` (×2 each) -- lines 52-66
- clones of udeps:172-186. O(1). style: partial (duplication).

#### `prefetch_dependency(me)` -- line 67 / `prefetch_dependency_base(me)` -- line 75
- verbatim clones of udeps:187/195. style: partial (duplication).

#### `query(id)` -- line 81
- summary: unchecked (no is_inbounds) can_trigger → actively_trigger + apply-list append. O(1) amortized.
- weaknesses: unlike udeps::query (udeps:529) there is NO bounds check — "unsafe" is documented only in the struct banner comment; name collision with a *checked* function of the same name in the sibling variant invites misuse.
- style: partial — the unsafe/checked split is a deliberate contract but the naming doesn't flag it (`query_unchecked` would).

#### `defuse_resolution(id, and_free)` -- line 90
- summary: clone of udeps::defuse_resolution with (a) flag tuple collapsed to a single bool, (b) different failure policy — bad defuse does `asserts(asserts.assume_rn, false)` and *continues* (line 127-131) where udeps early-returns false, and (c) when `and_free`: resets the node to sentinel, `edge_list_delete`s its slab, pushes the slot to the free list (163-169).
- complexity: O(outdeg(v)) time, O(1) extra space (derived; same loop structure as udeps).
- strengths: node recycling with slab reclamation is real allocation discipline; freed slot immediately reusable by make_node.
- weaknesses: (1) assert-then-continue vs udeps' return-false — the same algorithm family has two different release-build behaviors for the same contract violation; (2) `dependency_ptrs` raw-pointer dance again; (3) freed node is written into `m_apply_list` (if query_me) *before* being freed — the wave callback will receive an id whose node is now sentinel; presumably intentional (signals carry `previous_states_t`) but nowhere documented.
- style: off for the error-policy divergence; partial overall.

#### `make_nodes_impl(count_nodes)` -- line 172
- append nodes, return first id. O(k). canon.

#### `make_edge_impl(dependency_i, dependent_i, extra_later_dependent)` -- line 178
- summary: inc dependent in-degree, push edge — all guarded by asserts only (`assume_rn`: no self-loop, neither node sentinel).
- complexity: O(1) amortized.
- weaknesses: udeps' "premature completion" soft-error path is replaced by asserts — API/contract asymmetry with udeps for the same operation.
- style: partial.

#### `edge_reserve_impl` -- line 191 / `reserve_impl(node,edge)` -- line 195 / `reserve_per_node` -- line 255 / `reserve` -- line 259
- reserves; reserve_impl additionally reserves the free list (line 198). O(n). canon.

#### `format_node_state(me)` -- line 205 / `format_node_state_dot(me)` -- line 214
- third copy of the node printer. O(deg). style: partial (duplication).

#### `events_running()` -- line 221 / `run_resolution_queries(fn)` -- line 225 / `run_one_callback(fn)` -- line 361 / `run_all_callback(limit, fn)` -- line 373
- third verbatim copies of the wave machinery (udeps version, single direction; the honest node_id_view_t_ clause spelling landed in all three). O(K)+callback. style: partial (duplication; individually canon-shaped).

#### `get_node(i)` -- line 264 / `get_node_cref(i)` -- line 275
- returns by value / by ref with NO optional and NO bounds check — asymmetry vs deps/udeps which return optional. O(1). style: partial.

#### `node_size_limit()` -- line 268 / `node_count()` -- line 271
- `node_count = m_nodes.size() - m_free_list.size()` — live nodes; `node_size_limit` = allocated slots. Two names for what other variants call one thing. O(1). canon mechanics, asymmetric naming.

#### `make_edges(dependency_i, dependent_ids)` -- line 279 / `make_edges(dependency_ids, dependent_i)` -- line 290 / `make_edge(...)` -- line 298
- unchecked clones of udeps' builders (no is_inbounds); note fan-out keeps the decrementing extra_later hint, fan-in passes constant 0. O(k). style: partial.

#### `make_node()` -- line 304
- summary: recycling constructor — pops a free slot and value-resets it, else appends. O(1). canon (free list reuse).

#### `make_nodes(out_is)` -- line 314
- summary: batch with recycling: fresh IDs for `size - min(free,size)` then recycled IDs from the free list (order: fresh first, then recycled — different from udeps' sequential fill).
- complexity: O(k).
- weaknesses: recycled and fresh ids interleave in an order callers may not expect; no doc.
- style: partial.

#### `defuse_and_free(id)` -- line 329 / `defuse_and_yield(id)` -- line 333
- faces over defuse_resolution(id, true/false). O(outdeg).
- weaknesses: "yield" is a misspelling of "yield" in the public API; "and_free/yield" naming is ad-hoc vs udeps' (as_complete, query_me, query_deps) tuple — the flag semantics (as_complete vs query flags) collapsed into one bool here.
- style: partial.

#### `seed_all_nodes()` -- line 337
- unchecked query-all (will actively_trigger freed/sentinel slots? can_trigger()==in_degree0&&ready, sentinel slots fail it — safe by accident of the encoding). O(V). style: partial.

#### `is_unresolved(i)` -- line 345 / `is_failed(i)` -- line 349 / `view_all_fail_ids()` -- line 353
- `is_failed` just aliases is_unresolved (line 350-351) — different meaning from udeps' is_failed (unrecoverable || unresolved&flag). O(1)/O(V)-eval.
- weaknesses: same name, different semantics across sibling files — worst kind of API asymmetry.
- style: partial.

#### `get_connections_view()` -- line 387 / `clear()` -- line 391
- clear additionally clears the free list. O(1). canon.

---

### stated_query.hpp -- origin: main

> the 12-18 other-components round : the deploy user rode the whole engine ( states , failure defusal , complete-cancellation , waves -- 58/58 vs a naive simulation , usage_deploy.hpp ) and flagged : dummy_lambda_t unreachable from this chain ( the QUICKSTART now says so -- the structural routes are the author 's call ) , the {current,trigger} state lattice undocumented at the faces , dependency( me , !direction ) footgun , the banner 's chat-log register .
Facade and provenance file ("from my compiler project", line 31): pairs the two graph bases with event-driven execution (`basic_dependency_graph_t` materializes an `event_list` per wave and dispatches ignite/join/defuse; `signal_*` variants stream one callback per signal), plus the MCC SEMA state enum via X-macro and the `stated_dependency_graph_t`/`infinite_dependency_graph_t` aliases. Overall: the only file in the family with a real doc banner — and it's a genuinely good one (multithreading constraints, wave complexity O(K+E_K), determinism/OR-parallelism notes, graph-coloring parallel-defuse sketch) which is squarely canon. But the wave machinery is duplicated between the bidirectional and uni graph-of templates (identical `execute_resolution_wave` bodies modulo signal type), the X-macro enum is compiler-specific vocabulary living in the core library, `state_to_str` has two overloads with different return *kinds* (string view vs int32_t), and the "please optimize" capacity check idiom is an assert-trap in waiting. Verdict: partial, best-documented file of the family.

**codegen ( gcc-14 -O3 + clang-19 -O3 , the g2_deps harness ) :** the event facade ( k_stated_events , the deploy shape : run_all(64) with ignite/join/defuse events ) inlines the event_list materialization + the ignite/join/defuse dispatch + the per-id defuse into one wrapper in gcc -- 1605 own / 3769 merged insns , 248 jcc , 88 loops , 609 xmm , about 7% over the bare engine ride ( k_deps_waves ' 3501 merged ) : the facade adds no per-edge work , only the vectorized emplace loop . the streaming signal twin ( k_stated_signal ) lands at 3487 merged gcc / 2099 clang -- the zero-event-allocation claim shows up as allocation churn , not instruction count . clang keeps the event variant leaner ( 2305 merged ) by outlining execute_resolution_wave 's inner lambda and `query_bimpl` ( one static call site each ) . the X-macro state-name switch ( k_stated_statestr , LCG-driven state ) is a computed jump ( `jmp *%rax` ) -- 60 insns / 9 jcc in gcc , 124 / 16 jcc in clang , a print-only leaf . verdict : good-enough -- the facade and the streaming variant are within noise of the substrate engine .

#### `ignite_join_defuse_all_impl<version_v, event_t>(self_, ev, param...)` -- line 197
- summary: constexpr-if dispatch ladder: static `event_t::ignite_join_defuse_all(self_, ev, param...)` if present; else `ignite_all`/per-e `ignite`; then `join_all`/reverse-order per-e `join`; then `defuse_all`/reverse-order per-e **rvalue** `defuse(self_,...)` (move-qualified).
- complexity: O(K) dispatch + event costs (derived).
- strengths: graceful degradation of the event contract with static_asserts at each rung; reverse (LIFO) join/defuse matches ignition order — deterministic.
- weaknesses: four nested constexpr-if ladders in one function; the defuse rung requires rvalue-qualified member `defuse` which is a subtle contract not spelled out at the call site.
- style: canon — requires-expression contracts, noexcept, determinism-conscious ordering.

#### `basic_dependency_graph_t::execute_resolution_wave(param...)` -- line 260
- summary: builds `event_list` from the wave id view: per id, `passive_trigger(id)` → `previous_states_t` signal, emplace event (with param... if constructible), then ignite_join_defuse_all_impl; RAII clears event_list.
- complexity: O(K + E_K) per wave (banner lines 83-84).
- strengths: `event_list.reserve(size(id_range))` + assert capacity!=size is a deliberate no-realloc-in-loop discipline; events carry the latched previous states as signals.
- weaknesses: (1) `please_optimize_emplaceback` misspelling; (2) on a first-ever EMPTY wave, reserve(0) leaves capacity==size==0 → the assert `asserts(please_optimize_emplaceback)` at line 271 appears to trip (suspected edge case, not confirmed — depends on asserts() semantics for empty ranges); (3) near-duplicate of `basic_uni_dependency_graph_of_t::execute_resolution_wave` (line 349) differing only in signal construction.
- style: partial.

#### `basic_dependency_graph_t::reserve(node,edge)` -- line 287 / `run_one(param...)` -- line 292 / `run_all(limit, param...)` -- line 296
- reserve adds event_list; run_one/run_all drive waves with limit countdown (returns remaining limit). O(waves×(K+E_K)). style: canon (MJZ_CX_ND_FN on run_one, snake_case run_*).

#### `signal_dependency_graph_t::execute_resolution_wave(resolve_one_callback)` -- line 309
- per-signal streaming variant: static_assert'd callback contract, no materialized event list — zero event allocation. O(K). canon (allocation optimization).

#### `signal_dependency_graph_t::run_one(cb)` -- line 323 / `run_all(limit, cb)` -- line 330
- requires-clause'd faces (the requires on run_one line 323-327 is spelled on the function, canon style). O(waves×K). style: canon.

#### `basic_uni_dependency_graph_of_t<base,version_v,event_t>::execute_resolution_wave(param...)` -- line 349
- same as basic_dependency_graph_t's version but signals are bare `base_node_id_t` (line 361-366) — confirmed near-duplicate; the two templates could share a CRTP/base. O(K+E_K). style: partial (duplication).

#### `basic_uni_dependency_graph_of_t::reserve` -- line 375 / `run_one` -- line 380 / `run_all` -- line 384
- clones of the bidirectional faces. style: partial (duplication).

#### `signal_uni_dependency_graph_of_t<base,version_v>::execute_resolution_wave(cb)` -- line 395 / `run_one(cb)` -- line 408 / `run_all(limit, cb)` -- line 415
- uni streaming variant; static_assert contract inside execute (396-399) vs requires-clause on the faces (408-412) — mixed contract styles in one struct. O(waves×K). style: partial.

**aliases (lines 428-442)**: `basic_uni_dependency_graph_t`, `signal_uni_dependency_graph_t`, `basic_unsafe_uni_dependency_graph_t`, `signal_unsafe_uni_dependency_graph_t` — bind the uni/unsafe-uni bases into the event/signal facades. style: canon (alias templates, version_v first).

**the author 's 7f85367 ruling ( the unsafe-uni question , closed )** : the unsafe-uni base is unsafe BY DESIGN -- a dead node is deleted from the edge list , so an " unrecoverable node " would be a use-after-free ; the unrecovrable/death distinction has no meaning on this base and no such face will be added .

**namespace `states_ns`** (lines 444-462): X-macro `MJZ_MCC_SRC_DAG_STATES_ALL_` enum `states_e_impl_ {none, AST_v, type_check_v, codegen_v, eval_v, max_invalid_v}` and `inf_states_e {invalid = uint32_t(-1)}` — compiler-SEMA vocabulary in the core library (the banner says to prefer basic_dependency_graph_t outside mcc, but the states still ship here). style: partial.

#### `state_to_str(states_e state)` -- inside namespace states_ns ( the ADL relocation round )
- summary: X-macro switch returning the enumerator name as a static string view, "unknown" default. THE RELOCATION : the overload now lives INSIDE states_ns ( with the enum it names ) -- in the parent namespace the ADL lookup of `state_to_str(e)` for a `states_ns::states_e` argument found NOTHING ( the associated namespace of a scoped enum is its innermost enclosing one ) , every debug face of the flagship graph printed bare numbers while user enums co-located with their hooks worked -- the netlist usage pinned the fallback face , the relocation restores the names .
- complexity: O(1) time/space (static strings).
- strengths: satisfies `state_to_str_impl_`'s formattable hook so all debug printers show names -- and the ADL now actually finds it .
- style: canon mechanics; X-macro is voice-specific.

#### `state_to_str(inf_states_e state)` -- inside namespace states_ns ( the ADL relocation round )
- summary: returns `int32_t(state)` — the "infinite" (numeric) state space formats as a number, not a string.
- complexity: O(1).
- weaknesses: same function name, two different return *kinds* (string view vs integer); intentional (numeric state space) but asymmetry is undocumented.
- style: partial.

**aliases `stated_dependency_graph_t` / `infinite_dependency_graph_t`** (lines 483-489): bind `states_e::max_invalid_v` / `inf_states_e::invalid` as the state-space bounds. style: canon.

---


## group 3 -- the walk / order classics ( dom / search / scc / sequence / reach / loop / idf )

### dom.hpp -- origin: main ( the ecf9743 breakdown remainder : the
family AGGREGATE -- every calculation lives in dom_dominators.hpp ,
the forest builder in dom_forest.hpp , each self-contained , each
standalone with NO -I flags , the anchors below point at the family
files )

> the 12-18 other-components round : the `scc_forest_with_topological_sequnce` parameter 's typo fixed ( -> sequence ) .
Dominator machinery. The core is **not** CHK iterative dataflow as the family blurb assumed: it is a Lengauer–Tarjan-style semi-dominator kernel (iterative DFS numbering + sdom min via DSU eval + bucket-on-sdom + deferred-idom fixup) implemented as an 8-words-per-node bump arena carved out of the caller's `ret` vector — pure arena discipline, zero extra allocations. Verdict: mechanically very canon (arena, `version_v` first, `MJZ_CX_FN noexcept`, `uintlen_t(-1)` sentinels), but "just low level": no doc banners, no callback events, junk tolerance is asserts-only, and one deprecated O(passes·edges·chain) SCC variant is still shipped.

**codegen ( gcc-14 -O3 + clang-19 -O3 , the g3_walks harness ) :** the LT kernel ( k_dom_idom on the 8192-node random graph ) is linear CSR row scans ( dfs numbering , the pred sweeps ) plus the two classic pointer chases ( the dsu eval-with-min-label compression , the deferred-idom fixup walk ) ; both compilers emit the same shape -- gcc 589 merged insns over the outlined kernel body ( 72 jcc , 24 loops , 22 xmm , the 8-words-per-node arena carve is pure pointer arithmetic , the only calls are the entry resize/memset ) , clang 614 merged ( 75 jcc , 20 loops , 9 calls ) . the post-dominator face rides the identical kernel through the wrapper swap ( 594 / 617 merged ) . the multi-entry face pays exactly the documented double inversion : 1136 merged gcc / 1390 clang , 45/39 loops , 89/123 xmm ( the make_inv + the fresh vector-forest copy + a second full kernel ride -- ~2x the single-entry cost ) . vs the O(n+m·alpha) bound the codegen sits on it -- no per-edge calls , the compression loops are the textbook two-walk shape . verdict : good .

#### `calculate_dominators_from_entry(std::vector<uintlen_t>& ret, entry_node, edge_of_node_, pred_of_node_)` -- dom_dominators.hpp line 32
- summary: full immediate-dominator array for `entry_node`. Appends n idoms to `ret` (unreached nodes keep `uintlen_t(-1)`). `ret` is first grown to 8n and used as a bump arena (`alloc_storage_fn_`/`alloc_ptr_fn_` hand out 8 n-spans: idom, bucket head/next, sdom-ordinal, idfs, dfs-parent, dsu label/parent); DFS `call_stack` deliberately aliases `dsu_label_path` ("lifetimes dont overlap", asserted). Two-phase fill: first 4n slots initialized to `-1`, second 4n to `0`, so every consumer's sentinel is right. Structure: (1) iterative preorder DFS (timer, parent, idfs); (2) reverse-preorder sdom pass, `disjoint_set_union_path_find` = eval-with-min-label (path compression relabels by min sdom); (3) bucket on `idfs[sdom[v]]`, process buckets while linking `dsu_parent[v]=dfs_parent[v]`, tentative idom = `eval(w)` vs dfs-parent; (4) forward fixup `idom[w] = idom[w]!=idfs[sdom[w]] ? idom[idom[w]] : idom[w]` (classic deferred idom).
- complexity: O(n + m·α(n)) time (standard bound for the LT/eval-link structure — derived; the code documents nothing), O(n) transient scratch inside the caller's `ret` allocation (7n of 8n trimmed away by final `resize`).
- strengths: the arena = output buffer trick means a single allocation even for the by-ref face; unreachable nodes get a clean `-1` sentinel contract; the `please_dont_emit_realloc` assert + `MJZ_JUST_ASSUME_` pair documents the no-reallocation invariant for the optimizer; DSU label-on-compress is textbook-correct.
- weaknesses: `entry_node`/edge targets are trusted — `asserts(current_node < total_node_count)` is debug-only; junk (`none_v`/`>=n`) edges or entry cause OOB in release, weaker than the family's junk-tolerant contract; `total_node_count * 8` overflow only assert-guarded; zero comments for the `~`-sentinel and eval trickery; typos throughout (`immediate`, `ordinal`, `intact`, `bump`, `please`).
- style: partial -- all the mechanical canon is there (arena bump, sentinels, naming), but it is the family's "just low level" kernel: no doc banner, no callback contract, no release-mode junk guards.

#### `calculate_post_dominators_from_exit(exit_node, edge_of_node_, pred_of_node_)` -- dom_dominators.hpp line 208
- summary: thin face — swaps succ/pred forests into the kernel; post-dominators = dominators of the reversed graph.
- complexity: O(n + m·α(n)) (kernel) — derived.
- strengths: exactly the "thin plain face" pattern; zero duplicated logic.
- weaknesses: none.
- style: canon.

#### `calculate_dominators_from_entry(entry_node, edge_of_node_, pred_of_node_) -> std::vector<uintlen_t>` -- dom_dominators.hpp line 32
- summary: by-value face: empty vector + kernel; returns idoms (`-1` for unreached).
- complexity: same as kernel + one n-allocation.
- strengths: trivially correct face.
- weaknesses: none.
- style: canon.

#### `calculate_dominators_from_entries_impl(Rt&& entries_range, basic_forest_t edge_of_node_)` -- dom_dominators.hpp line 229
- summary: multi-entry dominators via synthetic root: appends row-boundary + entries as a new root node (`root_node = node_count`), runs the single-entry kernel with `edge_of_node_.make_inv()` as preds, then rewrites `idoms[node]==root → node` and truncates to n. Forest taken by value (mutated in place).
- complexity: O(n + m) for `make_inv` + kernel O(n + m·α(n)) — derived.
- strengths: canonical "virtual root" trick; reuses the single-entry kernel verbatim.
- weaknesses: entries containing junk `>= n` are not guarded (root's edges feed the DFS unchecked); `make_inv()` inverts the *already-inverted* graph in the post-dom face — a second O(n+m) inversion that a dedicated face could avoid.
- style: canon.

#### `calculate_dominators_from_entries(Rt&& entries_range, edge_of_node_)` -- dom_dominators.hpp line 250
- summary: face that materializes `make_basic_forest(edge_of_node_.range())` (one O(n+m) copy to vector-backed storage) and forwards to `_impl`.
- complexity: O(n + m) copy + kernel.
- strengths: accepts any `R2` row type; clean layering.
- weaknesses: always copies even when input is already vector-backed.
- style: canon.

#### `calculate_post_dominators_from_exits(Rt&& exits_range, edge_of_node_)` -- dom_dominators.hpp line 261
- summary: face: inverts the graph once (`make_basic_inv_forest`), then runs the entries/dominators machinery on the inverse.
- complexity: O(n + m) inversion + kernel + inner re-inversion.
- strengths: correct duality; reuses everything.
- weaknesses: double inversion (face inverts, `_impl` re-inverts to get "preds"); no comment explains the duality.
- style: canon.

#### `make_dominator_forest_given_dominators(immediate_dominators_t&& idoms)` -- dom_forest.hpp line 31
- summary: dominator forest CSR from parent array; delegates to `make_forest_given_parents_includes` with predicate `idom != node && idom != none_v` (drops self/none edges).
- complexity: O(n) — derived (two counting passes in the delegate).
- strengths: perfect thin-face; predicate documents the junk rule inline.
- weaknesses: none.
- style: canon.

#### `calculate_dominators_given_sorted_sccs_from_entry(...)` -- dom_dominators.hpp line 274 (deprecated attribute at 286)
- summary: pre-LT alternative: assigns a frozen ordinal by walking SCCs in reverse topological sequence, then fixpoint-iterates per SCC: each node's dominator-ordinal = LCA-by-climbing (`while frozen[a] > frozen[b]` loops, lines 341–352) over reached preds; repeats until stable.
- complexity: fixpoint: per pass O(Σ deg_in × dominator-chain length), passes until no change — worst case super-linear (no bound stated anywhere); superseded by the LT kernel and honestly marked `MJZ_DEPRECATED_R` with the reason string.
- strengths: deprecation reason documents *why* it's dead (SCC-order entry requirements the LT kernel doesn't need).
- weaknesses: worst-case behavior undocumented; the `changed = has_no_monotonic_progression` convergence gate is subtle and uncommented; would be a delete candidate.
- style: partial -- kept only as deprecated legacy.

**No data-only structs.**

**The no-op canon ( the 51b4242 round )** : every void-returning no-op callback in the graph lib is `graph_ns::dummy_lambda_t{}` ( base.hpp 's own `decltype([](auto &&...) noexcept {})` ) -- the inline spelling and the `auto dum = []...` locals died across search / ssa / ssa_destruct / csr / opt/structure / opt/escape . The BOOL-returning predicates ( `[](...) noexcept { return false; }` -- sequence 's and dijkstra 's filters ) are a different kind ( a real predicate , not a no-op sink ) and keep their inline spelling .

### search.hpp -- origin: main ( the ecf9743 breakdown remainder : the
family AGGREGATE -- the BFS pair + the unreachable walk live in
search_breadth_first.hpp , the DFS intervals in
search_depth_first.hpp , the dominance intervals in
search_dominance_intervals.hpp , the irreducibility trio in
search_unreducibles.hpp -- each self-contained , each standalone with
NO -I flags , the anchors below point at the family files )
BFS levels/parents, iterative DFS intervals with full edge classification, the back-edge classifier, THE STRUCTURED-EDGE CLASSIFIER (the depth-first walk over BOTH dominance tables -- the newest family member), the shared interval-superset predicate factory, dominator-forest intervals, reducibility tests, unreachable detection. THE EDGE IDENTITY (the commit face, search-wide): every edge every callback in this file reports is its OWN flat CSR edge id -- the row-slot position in edge_of_node_.edges -- beside its (from, to) endpoints, so parallel arcs (a row [A,B,A]) answer two distinct ids the {from,to} pair alone cannot tell apart; junk slots own their id positions in the numbering but are never reported (the two-tier rule). Verdict: the most canon-aligned file of the family -- callback-driven kernels with `requires`-clause contracts in exactly the canon form `{ (void)cb(+a,+b,+c) } noexcept;`, thin plain faces dummying the events, client-provided `zero_init_*`/`uninit_*` storage, zero allocations inside the kernels. Weak spot: two near-identical BFS bodies instead of one kernel.

**codegen ( gcc-14 -O3 + clang-19 -O3 , the g3_walks harness ) :** the dummy-callback BFS is fully inlined and tight ( k_search_bfs_plain : 198 insns / 21 jcc / 10 loops gcc , 211 / 33 jcc clang -- one load per arc slot , one store per node+level , the edge_id row indirection is the one extra indexed load per arc the catalog already flags ) . swapping in noinline free functions ( k_search_bfs_cb ) costs exactly 3 direct devirtualized call sites in gcc ( 219 merged insns , zero indirect calls ; clang 189 merged , 12 call sites , also all direct ) -- plain lambdas are free , a noinline function pointer costs one call per event , and the classification-bearing dfs kernel behaves the same ( k_search_dfs_cb : 338 merged gcc / 252 clang , the 4-class tests inline into the edge loop ) . the structured classifier over both dominance tables inlines its three interval relations into the edge loop with zero indirect calls ( 342 merged gcc , 50 jcc ; 254 clang , 35 jcc ) ; the dominance-intervals walk with noinline entry/exit events is 225 / 266 merged , the unreachable scan 143 gcc / 200 clang . verdict : good -- the callback abstraction is free for lambdas in both compilers , and the duplicated BFS pair compiles as two standalone ~200-insn bodies ( the dedup the catalog flags is also a code-size fact ) .

#### `calculate_breadth_first_levels_and_parent(zero_init_level, uninit_bfs_order, uninit_bfs_parent, edge_of_node_, visit_order, entry_cb, tree_edge_cb, visited_edge_cb)` -- search_breadth_first.hpp line 36
- summary: multi-root BFS over `visit_order`. `zero_init_level` doubles as visited mark (0 = unvisited, levels start at **1**); `uninit_bfs_parent[root] = none_v`; returns `{max_level, visited_count}`. Events: entry `(parent, node, level)`, tree edge `(node, edge, adj)`, non-tree edge `(node, edge, adj)` -- the `edge` is the flat CSR slot id (the row is walked through `index_range()`, the `adj` resolved per slot via `get_edge_to`). Duplicate roots in `visit_order` are absorbed by the level check.
- complexity: O(n + m) time, O(1) extra space (client buffers only) — derived.
- strengths: zero allocation; contract documented in requires-clause; visited-edge event makes the same kernel serve "print all edges" duties; the edge id on every event answers parallel arcs (the commit face).
- weaknesses: level numbering starting at 1 (0 reserved for unvisited) is a client-facing quirk, undocumented; junk node ids in `visit_order`/adj rows index the client arrays unchecked (contract-by-naming only); the per-slot id->to lookup is one extra random access per arc (O(1), cache-unfriendly).
- style: canon -- this is the reference implementation of the canon's kernel+callbacks pattern.

#### `calculate_breadth_first_levels_no_parent(zero_init_level, uninit_bfs_order, edge_of_node_, visit_order, entry_cb, tree_edge_cb, visited_edge_cb)` -- search_breadth_first.hpp line 91
- summary: same BFS minus parent tracking (entry event is 2-arg, edge events carry the id). Body is a near-verbatim copy of the previous kernel with the parent stores deleted.
- complexity: O(n + m) time, O(1) extra — derived.
- strengths: exists because `for_each_unreachable_block` needs a parentless BFS.
- weaknesses: **duplicated walk** — the canon way would be one kernel + an opt-out; the two bodies can drift apart (they already differ in callback arity) ; A MULTI-SEED CALL 's level array answers the FIRST seed 's drain that reaches the node , NOT the distance-to-the-seed-set ( members of a seeded cycle reach each other , so hop depths read wrong while membership reads right -- the eight-user round 's deadlock user 's find ; the distance-to-the-set face is one BFS per set or the condensation ) ; levels are 1-based , 0 = unvisited .
- style: partial -- duplicating a kernel body instead of riding it is off the canon's thin-face rule.

#### `calculate_depth_first_intervals(zero_init_interval_begin, zero_init_interval_end, uninit_dfs_parent, edge_of_node_, visit_order, entry_cb, tree_edge_cb, back_edge_cb, cross_edge_cb, forward_edge_cb, exit_cb)` -- search_depth_first.hpp line 36
- summary: iterative DFS computing preorder `begin`/postorder `end` times (both `++timer` from 1; 0 = unvisited, so `begin` doubles as the visited mark). The child cursor is *stored inside* `zero_init_interval_end`: `next = ~--end[node]` (end runs `0,-1,-2,...` while exploring; positive exit time on finish). Edge classification: target's end still negative ⇒ back edge; else `begin[u] <= begin[v]` ⇒ forward, else cross. Events carry `(parent, node, time)` for entry/exit and `(node, edge, adj)` for the four edge classes -- the `edge` is the flat CSR slot id beside the endpoints.
- complexity: O(n + m) time, O(1) extra space — derived.
- strengths: allocation-free iterative DFS with no call stack — the cursor-in-output trick is genuinely elegant; full 4-class edge classification without recursion; the edge ids on every event let reach.hpp's caches and the structuralizer name PARALLEL arcs apart; events let reach.hpp build its caches off this one kernel.
- weaknesses: the `~--end` / sign-of-end overloading is nowhere explained; a client that pre-fills `end` non-zero corrupts the cursor (the `zero_init_` name is the only contract); classification does per-edge random access (cache-unfriendly but O(1)).
- style: canon.

#### `calculate_depth_first_intervals(...)` (plain overload) -- search_depth_first.hpp line 36
- summary: plain face — six `dummy_callback` lambdas `[](auto&&...) noexcept {}`.
- complexity: same kernel.
- strengths: textbook canon face.
- weaknesses: none.
- style: canon.

#### `calculate_depth_first_intervals_given_both_dominance_intervals<version_v>(dominance_begin/end, post_dominance_begin/end, zero_init_interval_begin, zero_init_interval_end, uninit_dfs_parent, edge_of_node_, visit_order, entry_cb, tree_edge_cb, back_edge_cb, cross_edge_cb, forward_edge_cb, exit_cb)` -- search_depth_first.hpp line 136
- summary: THE STRUCTURED-EDGE CLASSIFIER, the newest depth-first family member, WRAPPING the old walk itself: `calculate_depth_first_intervals` runs on the CALLER's scratch intervals (the walk's zeroed begin/end rows + the parent row are params -- zero allocation inside, re-zero between runs) over the caller's visit order, and EVERY edge of the CSR is reported exactly once with its OWN flat edge id, its DFS class (tree/back/cross/forward), AND the `structured` flag -- the SESE relations the caller's DOMINANCE and POST-DOMINANCE intervals answer, read off the edge itself via `is_superset_interval_of_fn`: the flag is `u dom v || v dom u || v pdom u` (the three relations: the forward/chain-arm/body-entry, the back/loop-closure, the join/merge-return) for the tree/cross/forward classes, and exactly `v dom u` for the back class (so a FALSE back edge is an IRREDUCIBLE back edge -- the second entry). AN EDGE ANSWERING NONE OF THE THREE IS A CROSS-EDGE GOTO ( the goto territory ).
- complexity: O(n + m) time + O(1) inside (the caller owns the scratch) — derived.
- strengths: the author's own commit face ( the kernel arrived in 4f3e07c with a duplicated `tree_edge_callback` parameter and an `is_structured` body referencing undefined `a`/`b` -- both fixed , and the FOURTH relation `u pdom v` ( the source post-dominating the target ) RULED OUT : it answers on exactly the second-entry edges of a two-entry cycle -- entry->B , B->A , A->B , A->exit , where the edge A->B answers a pdom b and NONE of the three -- so keeping it would wrongly protect the very edges the removal rounds exist to catch ; the three relations are the complete set , fuzz-proven again post-fix ) ; the caller-scratch discipline ( the zero-allocation face the family holds ) ; one kernel answering both structuralizer rounds ( the full-graph round reading only the back flag , the cleaned-graph round reading every class's flag ).
- weaknesses: the back-edge flag reads only the dominance -- a caller wanting the honest tree/cross/forward flags on the FULL graph must pass the full-graph pdom intervals too ( the structuralizer pays one extra post-dominator pass for the honest flags -- correctness over micro-cost , the ruling documented in structure.hpp 's banner ).
- style: canon (the wrapper face over the old walk, the requires-clause contract carrying the bool).
- verified: s82d ( the aaf57dd coverage round : the structured flag vs the idom/ipdom chain brute , the back flag vs the dominance chain -- every edge fires exactly one class )
- verified: the s72c whole-plan differential on the kernel-based core (200+100+100 iters + ASAN, the brute oracle byte-identical answers to the manual loop it replaced).

#### `calculate_dominance_intervals_given_dominators_and_forest(zero_init_interval_begin, zero_init_interval_end, dominator_forest, immediate_dominators, visit_order, node_entry, node_exit)` -- search_dominance_intervals.hpp line 36
- summary: preorder/postorder intervals over the *dominator forest* with an entry/exit event stream: roots filtered from `visit_order` by `idom==i || idom==none_v`; `none_v` roots get a singleton `[t, t+1]` interval ( `node_entry` / `node_exit` both fire at depth 0 ) ; children walked via the forest CSR with `end` again doubling as cursor (`next = end++`), parent from the idom array. Every walk fires `node_entry(+node, +depth, +timer)` when a node 's interval opens and `node_exit(+node, +depth, +timer)` when it closes — the timer values are exactly the ones written into the begin/end arrays , and the depth counts 1 + the strict-dominator chain length ( 0 for the `none_v` singles ) .
- complexity: O(n) time, O(1) extra — derived (forest walk visits each node once; the callbacks are O(1) each by contract).
- strengths: reuses the interval idiom; `none_v` roots handled explicitly so dominance tests stay valid; `filter` view in the visit order is idiomatic C++20; the callback contract rides a requires-clause ( the `(uintlen_t, uintlen_t, uintlen_t)` probe with `+` copies ) .
- weaknesses: singleton-interval reasoning (why a root can't spuriously dominate) is left entirely to the reader; `end` cursor means a *different* reset discipline than the DFS version (post-increment vs `~pre-decrement`) for the same idea — two spellings of one trick; the depth is walk-local bookkeeping ( `++depth` at open , `--depth` at close ) — a caller wanting a persistent row must take the depth variant , not recompute from the stream 's pairing .
- style: canon.

#### `calculate_dominance_intervals_given_dominators_and_forest(zero_init_interval_begin, zero_init_interval_end, dominator_forest, immediate_dominators, visit_order)` -- search_dominance_intervals.hpp line 36
- summary: the plain five-argument face — forwards to the events kernel with two dummy `[](auto &&...) noexcept {}` callbacks ( identical walk , no observable stream ) .
- complexity: as the kernel.
- strengths/weaknesses: none material.
- style: canon.

#### `calculate_dominance_intervals_and_depth_given_dominators_and_forest(zero_init_interval_begin, zero_init_interval_end, zero_init_depth, dominator_forest, immediate_dominators, visit_order)` -- search_dominance_intervals.hpp line 118
- summary: the depth face — the same walk with `node_entry` capturing `(node, depth)` into `zero_init_depth[node]` ( the entry-time depth : 1 + the strict-dominator chain , 0 for the `none_v` singles and every never-entered row slot ) and a dummy exit callback .
- complexity: as the kernel ( O(n) , the depth write is one store per node ) .
- strengths: the zero-init row stays zero wherever no entry fired — " no depth " and " unreachable " read the same slot value ; one buffer , no per-node allocation .
- weaknesses: none material.
- style: canon.

#### `calculate_dominance_intervals_given_dominators_and_forest(dominator_forest, immediate_dominators)` -- search_dominance_intervals.hpp line 36
- summary: vector-returning face: allocates both interval arrays zero-init, drives the kernel with `views::iota`, returns `{begin, end}` pair. (The `immediate_dominatorsr` parameter spelling -- fixed in the 12-18 typo round.)
- complexity: O(n) + two allocations.
- strengths: thin face, correct zero-init.
- weaknesses: none material.
- style: canon.

#### `for_each_unreducibles_given_depth_first_and_dominance_intervals(dominance_begin/end, dfs_begin/end, edge_of_node_, visit_range, cb_unreducibles, cb_reducibles)` -- search_unreducibles.hpp line 38
- summary: irreducibility scan: edge u→v is *reducible* iff v is not a DFS ancestor of u, or v dominates u; otherwise fires `cb_unreducibles(edge, u, v)` and counts. THE EDGE ID: the FIRST callback argument is the flat CSR slot id (the author's own 2c0d0fb face -- parallel arcs answer distinct ids, the same identity the whole file now carries); `cb_reducibles(edge, u, v, is_dfs_ancestor, is_dominator)` receives the classification bits, so the same kernel answers "why". Interval tests treat 0 as "no interval" (unreached nodes can neither dominate nor be dominated) — junk-tolerant. Returns irreducible edge count.
- complexity: O(n + m) time, O(1) extra — derived.
- strengths: the classic DFS+dominance reducibility criterion in one clean pass; both callbacks receive the classification bits, so the same kernel answers "why".
- weaknesses: naming drift — "DepthFirst" vs "Dfs" vs "depth_first" across the three siblings in this file. ( the missing requires-clause was fixed by the canonical round -- the unreducibles pair now carries a documented `(edge_id_t, bool, bool)` contract )
- style: partial -- mostly canon, but the missing callback contract is a real gap against the family's own standard.

#### `union_unreducibles_given_depth_first_and_dominance_intervals(disjoint_set_union_t& ret,...)` -- search_unreducibles.hpp line 93
- summary: face — DSU-unites `adj` with `node` for every irreducible edge (grouping cycle-entangled nodes), dummy reducibles callback.
- complexity: O(n + m·α(n)) — derived.
- strengths: shows the intended use of the scan kernel (reducibility partitioning).
- weaknesses: none.
- style: canon.

#### `count_unreducibles_given_dfs_and_dominance_intervals(...)` -- search_unreducibles.hpp line 119
- summary: counting face — both callbacks dummy; returns the kernel's count.
- complexity: O(n + m) — derived.
- strengths/weaknesses: none material.
- style: canon.

#### `for_each_unreachable_block(edge_of_node_, entries_range, unreachable_block_callback)` -- search_breadth_first.hpp line 139
- summary: runs the parentless BFS with dummies over `entries_range` in a 2n scratch vector, then scans `node_index_range()` firing the callback for every node whose level is still 0; returns unreachable count.
- complexity: O(n + m) time, O(n) space (one `std::vector` scratch) — derived.
- strengths: exact reuse of the BFS kernel + dummies; 0-level sentinel makes the scan trivial.
- weaknesses: allocates 2n internally (the only allocating function in the file) — a `zero_init_*`-style face would fit the canon better; junk entries unchecked.
- style: partial.

**No data-only structs.**

### scc.hpp -- origin: main ( the ecf9743 breakdown remainder : the
family AGGREGATE -- the Tarjan kernel faces live in
scc_components.hpp , the analysis struct + the condensation in
scc_analysis.hpp -- each self-contained , each standalone with NO -I
flags , the anchors below point at the family files )
Tarjan SCC, iterative, with the 7-words-per-node arena carved from the caller's `ret`, plus zero-copy/copying/topological faces. Output discipline: `ret` gets `[scc row-starts (scc_count)] [member node ids (n)]` appended — consistent with the CSR rule "nodes_index has node_count entries, last row ends at edges.size()". Verdict: canon mechanics (arena, faces, sentinel encoding, deterministic given CSR order) but no events, no banners, asserts-only junk guards.

**codegen ( gcc-14 -O3 + clang-19 -O3 , the g3_walks harness ) :** the iterative tarjan ( k_scc_plain on the random cyclic 8192-node graph ) compiles to the two-word call stack + the 3-state sign-flip encoding with no recursion -- linear CSR scans , one arena resize at entry , no per-edge calls ( gcc 467 merged insns over the outlined kernel chain , 41 jcc , 15 loops , 28 xmm ; clang 570 , 67 jcc , 16 loops ) ; the one branchy corner is the data-dependent pop-scan ( `while (active_stack[--base] != u)` ) . the canonical condensation ( k_scc_cond ) is dominated by the per-row `std::ranges::sort` ride : 1667 merged gcc ( 205 jcc , 79 loops , 89 xmm , 47 calls ) vs 1345 clang ( 155 jcc , 35 loops ) , on top of the kernel and the crossing-arc count/fill sweeps . vs the O(n+m) kernel bound the codegen is on it ; the O(m log m) is the family 's own sort spelling , not a codegen miss . verdict : good for the kernel , good-enough for the condensation .

#### `calculate_strongly_connected_components_with_order_get_scc_count(std::vector<uintlen_t>& ret, edge_of_node_, entry_node_order)` -- scc_components.hpp line 32
- summary: iterative Tarjan: `frozen_ordinal` is a 3-state per-node value (0 = unvisited, positive = on-stack discovery ordinal, negative = finalized via `frozen = 1 + ~frozen` sign flip), `monotone_lowest_ahead` = lowlink, explicit two-word call stack (`call_stack[ptr++] = u;... = i;`), active stack holds the current SCC path; on `lowlink == ord`, pops the SCC row and records its start. Members are copied up by `scc_count` slots at the end so the flat layout is `[starts][elems]`.
- complexity: O(n + m) time (each edge once; the pop-scan is amortized into membership), O(1) extra beyond the 7n arena inside `ret` — derived.
- strengths: no recursion, single allocation (the output vector), the 3-state encoding avoids a separate on-stack bitset; deterministic w.r.t. `entry_node_order` and CSR order; SCCs come out in reverse topological order (documented only by a comment at the *plain face*, line 198).
- weaknesses: `asserts(parent_node_i < total_node_count)` is the only junk guard — a junk edge target indexes `frozen_ordinal` OOB in release; no callbacks (the family's event pattern is absent here); no doc banner; the old `bumbp`/`plese` spellings ( fixed in the 31ea88a sweep ); `ret_reserve_span` naming is opaque.
- style: partial -- strong canon mechanics, "just low level" otherwise.
- verified: s82c ( the aaf57dd coverage round : the fresh-buffer count vs the iota face 's own bounds )

#### `calculate_strongly_connected_components_with_order_iota(std::vector<uintlen_t>& ret, edge_of_node_, entry_node_order)` -- scc_components.hpp line 146
- summary: zero-copy face: runs the kernel, then returns `basic_iota_forest_t{edges_index = iota(base, base+scc_count), nodes_index_index = iota(base+scc_count, ret.size())}` — two index windows over the caller's `ret` storage: the row-starts region and the members region.
- complexity: O(1) beyond the kernel.
- strengths: zero-copy view; the *only* allocation is the caller's `ret`.
- weaknesses: **field naming looks inverted** — `edges_index` points at the row-boundary (nodes_index) region and `nodes_index_index` at the element (edges) region, opposite of `basic_forest_t{edges, nodes_index}`; `basic_iota_forest_t` is a bare aggregate with no methods and no other producer, so the intended reading is unverifiable from the repo (see uncertainties).
- style: partial.
- verified: s82c ( the aaf57dd coverage round : the row-start/member layout + the get_scc_count count twin )

#### `calculate_strongly_connected_components_with_order(edge_of_node_, entry_node_order)` -- scc_components.hpp line 166
- summary: copying face: kernel into `ret.nodes_index`, then members copied into `ret.edges`, starts kept as `nodes_index` (resized to `base+scc_count`).
- complexity: O(n + m) kernel + O(n) member copy.
- strengths: produces a standard `traversal_result_t` (CSR forest, rows = SCCs).
- weaknesses: one extra O(n) copy vs the iota face.
- style: canon.

#### `calculate_strongly_connected_components_with_entry(entry_node, edge_of_node_)` -- scc_components.hpp line 185
- summary: face: `views::iota(entry, entry+n) | transform(wrap)` — starts the DFS at `entry_node` then wraps to 0..entry-1 so every node is visited even if unreachable from the entry.
- complexity: O(n + m) — derived.
- strengths: elegant C++20-views wrap-around; entry's SCC is emitted first.
- weaknesses: none material.
- style: canon.

#### `calculate_strongly_connected_components(edge_of_node_)` -- scc_components.hpp line 201
- summary: plain face: `views::iota(n ^ n, n)` (xor-zero idiom) over all nodes.
- complexity: O(n + m).
- strengths: the one-liner face; the only comment in the file ("reverse topological partial order") documents the output ordering/determinism.
- weaknesses: comment is on the wrong function (it describes the kernel's contract).
- style: canon.

#### `calculate_strongly_connected_components_with_index(edge_of_node_)` -- scc_components.hpp line 211
- summary: the convenience pair : the plain iota-entry forest PLUS the node -> scc row map in one answer -- the map filled off `sccs.joined_edge_range()` ( one `edge_id_t` per member , from = the component 's row id , to = the member node ) , the same fill toposort.hpp 's `node_to_scc_map` spells over the rows , folded into the pair 's struct-of-arrays instead of a client-allocated row .
- complexity: O ( n + m ) over the kernel + the member walk.
- strengths: one call answers both the partition and its labeling ( the two-answer discipline the rmas / s25 consumers re-spelled by hand before ) ; the map is total by the kernel 's own entry walk ( every node lands in exactly one row ) .
- weaknesses: the pair build materializes the map even for consumers wanting only the forest ( the plain face stays the lighter spelling ) .
- style: canon.
- verified: the battery 's forest-vs-plain + partition pins , the s85 fuzz 's row-label + partition oracle ( vs the brute mutual-reachability partition ) on every random shape , the compile-time KAT .

#### `scc_analysis_t<version_v = version_t{}>` ( struct ) -- scc_analysis.hpp line 29
- summary: the condensation analysis in one struct : `sccs` ( the component forest ) , `dag_of_sccs` ( the condensation CSR -- a row per component , entries the successor component ids ) , `scc_indices_of_node` ( the node -> row map ) , `scc_has_cycle` ( the row-bit set for every component holding an arc with BOTH ends inside it -- a |C| >= 2 component or a self-looped trivial one , the cycle rule the idfscc family 's seed emission rides ) , plus the `canonicalize()` member -- a one-line forward to `dag_of_sccs.canonicalize()` ( the csr.hpp member does the in-place row compaction : the per-row sort , the strictly-increasing write cursor , the BEGIN slots rewritten ahead , the trailing shrink ) that turns the mechanical rows into the canonical ones . the ORDER FACE : `partial_node_order ( node )` answers `dag_of_sccs.node_count ( ) - scc_indices_of_node [ node ] - 1` ( the reverse-topological row id flipped into an ascending rank , two nodes with the same topological wave might get different orders based on the entry order , but if they have two different waves they would definitely have correct ordering ) , `three_way_compare_order ( lhs , rhs )` answers `scc_indices_of_node [ rhs ] <=> scc_indices_of_node [ lhs ]` ( the row order is REVERSE topological , so lhs sits before rhs in the partial order exactly when its row id is the larger -- the comparison the ranking clients need ) , and the two lambda factories `three_way_compare_fn ( )` / `compare_fn ( )` wrap it as the `std::partial_ordering` / bool-less shapes the std sorts and sets take .
- style: data carrier for the two faces below ( the "no data-only structs" rule 's exception -- it IS the answer ) ; the canonicalize member is the shared tail any client holding a mechanical answer may ride ; the order face answers the partial-order comparator without exposing the row-id flip to every client .

#### `make_condensation_dag<version_v>(edge_of_node_)` -- scc_analysis.hpp line 115
- summary: the one-word alias face : `calculate_strongly_connected_components_canon_analysis` spelled by the OBJECT it returns -- the name says condensation DAG ( the answer 's `dag_of_sccs` ) , not the algorithm that computes it . the partition-vs-condensation trap 's cure : the with_index face answers the MEMBER forest , this face 's name IS the condensation .
- complexity: the canon analysis 's own ( O ( n + m ) + the per-row sorts ) -- a pure forward .
- strengths: the outside caller 's vocabulary ( "give me the condensation" ) at the signature ; zero extra cost over the long spelling .
- weaknesses: none material ( the long spelling stays for the analysis-named call sites ) .
- style: canon ( the alias-face pattern ) .

#### `calculate_strongly_connected_components_analysis(edge_of_node_)` -- scc_analysis.hpp line 63
- summary: the MECHANICAL condensation : rides the with_index pair , then ONE view pipeline over `joined_edge_range()` -- `transform ( scc_of [ from ] , scc_of [ to ] )` -- feeding the count and the fill sweeps , each entry branching on `from != to` : the CROSSING arcs feed the count ( into [ source-scc + 1 ] , the `exchange` exclusive prefix ) and the fill ( each row 's cursor advancing so the trailing total pops -- the `make_basic_inv_forest_callbacked` discipline ) while the INTRA arcs ( from == to ) set the component 's `scc_has_cycle` bit instead . The DAG row of component u lists the successor component id of every CROSSING edge whose source sits in u : duplicates preserved ( the condensation multigraph 's parallel arcs ) , the intra-scc arcs consumed by the bit ( a condensation DAG carries no self loops ) , the slot order the original edge order .
- complexity: O ( n + m ) over the kernel + the edge walk ( the lazy pipeline rides the sweep twice -- the count and the fill are two O ( E ) consumption walks of the same view ) .
- strengths: one flat count / prefix / fill arena discipline shared with the csr canon ; the mechanical row IS the brute crossing-multiset oracle 's answer ( the fuzz pins it slot-for-slot ) ; the branch pair rides the view , so no second edges arena and no post-hoc self-loop scrub -- the intra arcs pay for the has_cycle bit the idfscc family rides instead of dying in a filter .
- weaknesses: no junk tolerance ( the family 's clean-rows contract -- the map reads the RAW targets ; the kernel 's own asserts-only ) ; the mechanical rows stay UNSORTED and duplicate-carrying ( the canonical face 's own job ) .
- style: canon.
- verified: the battery 's hand shapes ( the crossing rows , the all-intra shape 's empty rows , the empty graph , the compile-time KAT ) + the s85 fuzz 's slot-for-slot crossing-multiset oracle on every random shape + the degenerate rides ; the has_cycle bit pinned by the s86 fuzz 's brute intra-arc scan on every shape .

#### `calculate_strongly_connected_components_canon_analysis(edge_of_node_)` -- scc_analysis.hpp line 103
- summary: the CANONICAL condensation DAG -- the mathematical object : every row SORTED , duplicate-free ( the parallel arcs collapse ) , self-loop-free ( the intra-scc arcs never enter -- the analysis build 's own filter ) . the analysis + the struct 's `canonicalize()` ( the one-line forward to the csr.hpp member ) ride the shared in-place compaction : the per-row sort , the strictly-increasing write cursor ( the skipped slots are exactly the duplicate ids ) , the BEGIN slots rewritten ahead of their fills , the trailing shrink -- the same kernel every mechanical CSR answer may call its own .
- complexity: O ( scc-count + m log m ) ( the per-row sorts ) over the analysis 's own O ( n + m ) ; the compaction O ( m ) .
- strengths: the answer IS the condensation the textbooks spell ( the reverse-topological partial order pins every crossing edge walking DOWN the row ids ) ; the in-place compaction needs no second arena ; the compaction lives in the struct 's own canonicalize member ( any mechanical answer may canonicalize after the fact ) .
- weaknesses: same clean-rows contract as the family ; the per-row sort pays O ( m log m ) where a bucket pass would pay O ( m ) ( kept -- the row discipline rides `std::ranges::sort` , the family 's own spelling ) .
- style: canon.
- verified: the battery 's hand shapes ( the parallel-arc collapse , the csr invariant on the compacted dag , the empty graph , the KAT ) + the s85 fuzz 's sorted-unique-selfloop-free set oracle + the down-the-rows pin + the degenerate rides .

**No data-only structs.**

### toposort.hpp -- origin: main ( the ecf9743 breakdown remainder :
the family AGGREGATE -- the SCC-condensation wave sequencing lives
in toposort_scc.hpp ( the 17-callback kernel + the plain / tuple /
topo-order / node_to_scc_map faces ) , the plain-graph acyclic
waves in toposort_acyclic.hpp ( the 8-callback kernel + the
sequenced / components / waves faces ) -- each self-contained , each
standalone with NO -I flags , the anchors below point at the family
files )
Wave ("layered Kahn") topological sequencing, both on plain DAGs and on SCC-condensed graphs, with a 16-callback events kernel for the condensed case. Verdict: the events kernel itself is canon (callback-driven, early-exit protocol, flat arena doubling as the output, none_v padding); the rework consolidated the plain side to ONE Kahn body ( the acyclic events kernel -- every plain face rides it ) , the two sequenced twins remain a byte-identical pair differing only in the result element type ( the int/uint twin wrappers , the dedup is the author 's call ) .

**codegen ( gcc-14 -O3 + clang-19 -O3 , the g3_walks harness ) :** the plain Kahn events kernel with seven noinline events splits the compilers cleanly : gcc emits one outlined 344-insn body and dispatches the events through 8 INDIRECT `call *` sites ( the compile-time-known function pointers never devirtualize ; 388 merged insns , 30 jcc , 12 loops ) , while clang inlines the whole kernel into the wrapper and devirtualizes all seven callbacks to direct calls ( 417 merged , 45 jcc , zero indirect ) . the branch-free speculative enqueue ( `wave_que[head] = next; head += !--in_degree[next]` ) is branchless in both , and the faces riding plain capturing lambdas ( k_topo_seq : 391 merged gcc / 572 clang ) pay zero callback calls -- the capture inlines fully in both compilers . the 16-dummy condensed face is 628 merged gcc / 662 clang , the waves face 364 gcc / 601 clang . vs the one-load-per-edge + one-store-per-node bound the degree-count pass and the wave drain are linear scans , the early-exit ORs one test per event . verdict : good-enough -- gcc 's indirect dispatch on the 7-callback kernel is a real generic-ness price ; every plain-lambda rider compiles clean .

#### `calculate_graph_sequenced_components_events(scc_forest_, edge_of_node_, <16 event callbacks>)` -- toposort_scc.hpp line 32
- summary: layered topological sequencing of the SCC condensation. Arena = the returned `std::vector<intlen_t> sequence_number`, size (2n+2s), split into: `[0,n)` per-node wave (negated if the node sits in a multi-node/self-sequenced SCC), `[n,2n)` node→SCC map stored **complemented** (`~scc_id`, so 0 = none — this is the junk sentinel), `[2n,2n+s)` wave queue (later: SCC topological order, tail padded with `-1`). Phases: map build; degree-count pass firing edge/node-found events (each returns bool = early-exit); zero-in-degree seeding (a discovery-phase early exit now stops the seeding loop -- the wave phase never runs on partial in-degrees); Kahn waves firing wave/scc/node entry+exit and edge-remove events. Every callback result ORs into an `early_exit` protocol. the `node_entry`/`node_exit` callbacks receive ( node_index , from_scc_index ) -- node FIRST , the scc second ( the clause states the kernel 's real order ) ; the wave callbacks receive `std::span<const intlen_t>` of the live wave row .
- complexity: O(n + m + s) time, single allocation which is the returned value — derived.
- strengths: one flat arena that *is* the output; the complemented scc map makes "node not in any SCC" a representable, tested state (junk tolerance done right); early-exit protocol documented inside the requires-clause via the unusual `early_exit == bool(cb(...)) noexcept;` form; deterministic given CSR order; junk node/target ids assert at the kernel's own boundary checks ( the acyclic twin 's discipline ).
- weaknesses: 16 callbacks is a contract-explosion — the plain face must pass 16 dummies (`dummy`, sic); the requires-clause deviates from the family's `{ cb(+a,+b) } noexcept;` canon form; on early exit the final `fill` clobbers the in-flight wave from `tail` onward, so partial-state semantics are implicit; the speculative branch-free enqueue needs +1 slack slots which here are simply part of `wave_que` sizing with no comment.
- style: canon -- despite the arity, this is the family's flagship callback kernel.

#### `calculate_graph_sequenced_components(scc_forest_, edge_of_node_)` -- toposort_scc.hpp line 268
- summary: plain face — 16 `dummy` callbacks returning false.
- complexity: O(n + m + s).
- strengths: exactly the canon dummy-face pattern.
- weaknesses: 16 arguments of noise (a tagged/event-struct or grouped callbacks would scale better); the ONE packed arena the answer carries ( 2n + s words : waves , complemented map , order ) has no plain-face doc line saying which span is which .
- style: canon.

#### `calculate_graph_sequenced_components_tuple(scc_forest_, edge_of_node_)` -- toposort_scc.hpp line 281
- summary: THE TUPLE FACE : the plain pair 's packed arena answered as its three named regions plus the wave count -- `tuple_t` of ( the per-node wave numbers , negated on a multi-node or self-sequenced component ; the complemented node -> scc map , ~scc_id so 0 means " in no scc " ; the scc topological order , -1 padded past the sequenced prefix ; the wave count ) -- a caller structured-binds the parts instead of decoding the packing . the arena 's first region moves into the answer ( one resize ) , the two tail regions copy out .
- complexity: O ( n + m + s ) over the plain face + O ( n + s ) for the two region copies .
- strengths: the packing the plain face leaves implicit becomes the RETURN TYPE -- each span 's meaning is its member 's name ; structured bindings at the call site ( `auto [ waves , map , order , wc ] = ...` ) ; the plain pair stays for the arena-owning clients .
- weaknesses: two region copies vs holding the arena ( the price of the parts-as-vectors shape ) .
- style: canon ( the parts-tuple answer pattern -- the topo_sequenced composite 's own spelling ) .
- verified: the battery 's hand shape ( the cyclic pair 's negated waves , the complemented map , the row order vs the partition , the count ) + the s91 fuzz ( the four regions vs the pair face 's packed arena element-for-element on every random DAG/cyclic shape , the wave count vs the brute unit schedule , the empty and the full-cycle seats ) .

#### `calculate_acyclic_graph_sequenced_components(edge_of_node_)` -- toposort_acyclic.hpp line 144
- summary: the events kernel ride: node_entry writes the int wave number (the current wave captured at wave_entry) into the pre-allocated [0,n) half, the returned order is copied into [n,2n) -- the same output the private body built. Cyclic nodes keep wave 0 (never processed); unconsumed queue slots padded -1.
- complexity: O(n + m) time, two allocations (the kernel's queue+degree arena, the 2n result) -- derived.
- strengths: graceful degradation on cyclic input (partial order + -1 padding, no failure); the byte-identical output is pinned by the Kahn fuzz rounds.
- weaknesses: the order copy into the result's tail is n words (the price of keeping the API byte-identical -- the old body carved both halves out of one arena).
- style: canon (the plain-face ride).
#### `calculate_acyclic_graph_topological_sort_sequenced_components(edge_of_node_)` -- toposort_acyclic.hpp line 173
- summary: the events kernel ride (the uint twin of the previous face): node_entry writes the wave number, the returned order lands in [n,2n) -- {[0,n) waves, [n,2n+1) queue} as before (queue = topo order + -1 padding).
- complexity: O(n + m) -- derived.
- strengths: the +1 sentinel-slot trick (the branch-free speculative enqueue `wave_que[head] = next; head += !--in_degree[next];`) lives in the ONE kernel now, stated there once.
- weaknesses: the order copy into the result's tail (the same API-preservation price as the int face).
- style: canon (the plain-face ride).
#### `calculate_acyclic_graph_topological_sort_components(edge_of_node_)` -- toposort_acyclic.hpp line 203
- summary: the all-dummy ride of the events kernel: its return IS this face's return (the same arena, the same branch-free speculative enqueue, the same -1 padding) -- the order vector (2n+1) resized to n, -1 tail for cyclic leftovers.
- complexity: O(n + m).
- strengths: -1 padding = none_v junk sentinel for unsortable nodes -- good contract; zero private body left to drift.
- style: canon (the dummy-face pattern, verbatim).
#### `calculate_acyclic_graph_topological_sort_events(edge_of_node_, 7 callbacks)` -- toposort_acyclic.hpp line 31
- summary: THE plain-graph Kahn kernel (the file's one body): edge_found (degree count), node_found (seeding), wave_entry/exit, node_entry/exit, edge_remove; same early-exit protocol; arena = one vector [0,n] queue | [n] sentinel | [n+1,2n+1) in_degree; branch-free speculative enqueue; every plain face in the file rides it. TWO DEGREE CONVENTIONS RIDE ONE RUN ( the competition 's ripplesheet find ) : `edge_found_event` reports the PRE-increment degree ( the 0-based arrival ordinal of that arc ) while `node_found_event` reports the FINAL total -- a fuzz oracle summing them must not mix the two .
- complexity: O(n + m) time, single allocation -- derived.
- strengths: queue+degree packed in one buffer with the sentinel slot absorbing the speculative dead write; the sequenced (both flavors), the components and the waves faces ride it with dummy or capturing callbacks -- one engine, no drift.
- weaknesses: `asserts(to_index < total_node_count)` only.
- style: canon.
#### `calculate_graph_topo_sequenced_components(scc_forest_, edge_of_node_)` -- toposort_scc.hpp line 306
- summary: composite face: sequenced components, then `transform_node_only(scc_order)` — reorders the SCC forest rows into topological order; returns `{ordered forest, per-node waves, wave_count}`.
- complexity: O(n + m + s) + the transform's O(n + m) copy — derived.
- strengths: the wave-queue region doubling as the topological permutation is a nice arena reuse; clean tuple result.
- weaknesses: `MJZ_UNUSED auto scc_indices_compl =...` — a span bound and then ignored (self-documentation or dead code, unclear).
- style: canon.

#### `calculate_graph_topo_scc_order(scc_forest_, edge_of_node_)` -- toposort_scc.hpp line 326
- summary: face returning only the topologically ordered SCC forest.
- complexity: same as the composite.
- strengths/weaknesses: none material.
- style: canon.

#### `node_to_scc_map(uninit_scc_indices, scc_forest_)` -- toposort_scc.hpp line 337
- summary: fills node→scc-id by iterating forest rows; nodes absent from every row are **left uninitialized** (the `uninit_` contract), and there is no none_v encoding — unlike the complemented map in the events kernel.
- complexity: O(n).
- strengths: minimal.
- weaknesses: two different encodings of the same map in one file (complemented-with-none vs raw-uninit) — a footgun when composing; junk node ids write OOB unchecked.
- style: partial.
- verified: s82c ( the aaf57dd coverage round : the per-row membership walk )

#### `calculate_acyclic_graph_topological_sort_waves(edge_of_node_)` -- toposort_acyclic.hpp line 213
- summary: the events kernel ride: wave_entry pushes the running offset as the next row start (the wave spans ARE the rows), the returned order IS the arena -- resized to the processed count, the rows are exactly the old body's waves.
- complexity: O(n + m).
- strengths: the CSR builds itself from the kernel's own wave spans -- zero private Kahn code; nodes_index via the row-start callback, edges via the moved arena.
- style: canon (the capturing-callback ride).
### reach.hpp -- origin: main ( the ecf9743 breakdown remainder :
RETIRED from the split -- reachability_checker_t is ONE struct ,
not a function family ; carving it would break the type itself ;
the file keeps its whole body + its own guard )
A heuristic approximate-reachability oracle (`may_bool_t`: yes/no/idk) built on SCC condensation, wave numbers, dominator/DFS intervals, golden-ratio HyperLogLog-style 128-bit sketches, representative chaining, and an exact DFS fallback with a pair cache. Verdict: mechanically built from the family's kernels (good), but this is the family's outlier — a 550-line stateful monolith with a 14-rule inference cascade, fixed-seed PRNG heuristics, debug-only self-checks guarding soundness, and no doc banners at all ( the MIT banner landed in the 49be889 round ). Honest call: the "no" answers are only as sound as the sketch/wave/representative logic, which is only enforced by `asserts` in debug builds.

**codegen ( gcc-14 -O3 + clang-19 -O3 , the g3_walks harness ) :** the constructor is the integration monolith in codegen too : 8155 merged gcc insns over 26 outlined bodies on the 2048-node graph ( 722 jcc , 275 loops , 658 xmm , 255 calls -- scc + wave sequencing + dominators + intervals + both sketch passes + both representative passes + the weak-connectivity dsu ) ; clang 8426 merged ( 981 jcc , 266 loops ) . the query cascade ( 512 random can_reach pairs ) is 2230 merged gcc ( 220 jcc , 97 loops , 83 calls , 6 muldiv ) / 2452 clang ( 287 jcc , 106 loops , 22 muldiv -- the harmonic-mean/bit_width scoring ) -- a branchy ladder of interval compares + swar byte-max sketch merges ( the borrow-mask sequence compiles inline , no calls ) + the 128-bit bijective-mix cache lookups , with data-dependent loop bounds ( the fixpoint rule loop , the exact fallback ) : the branchiest code of the family . verdict : the ctor is poor-vs-theory by construction ( it runs the whole family 's kernels to answer pair queries -- the design 's own price ) , the query path good-enough ; both are the architecture , not codegen misses .

**struct reachability_checker_t** (line 9): the oracle; 16 members (cache, 128-bit HLL per SCC root, dom/DFS intervals, wave seq, forward/backward representative chains, traversed-roots bitmap, edge+pred CSR, SCC DSU + undirected DSU) + static `phi_128`/`phi_32` golden-ratio constants.
**struct rand_gen_t** (line 36): 64×u32 xorshift-with-phi state, deterministic from a fixed seed (`0xdeadbeef`) — queries are run-to-run deterministic.

#### `rand_gen_t::rand_gen_t()` -- line 38
- summary: seeds 64 words from `0xdeadbeef * phi_32` xorshift/mix (`bitswap`); deterministic.
- complexity: O(64).
- strengths: constexpr, fixed seed ⇒ reproducibility.
- weaknesses: fixed seed means adversarial inputs can, in principle, be tuned against the sketches; no way to reseed.
- style: canon (small, constexpr, noexcept).

#### `rand_gen_t::next()` -- line 47
- summary: advances all 64 words (`u32 ^= u32>>16; u32 *= phi_32;`) and returns `*this`.
- complexity: O(64) per call.
- strengths: batched generation suits the per-SCC sketch seeding.
- weaknesses: O(64) work even when one word is needed (fine here — 8 words consumed at a time).
- style: canon.

#### `tighten_max_byte_8x8(uint64_t, uint64_t)` -- line 56
- summary: branchless SWAR per-byte max of two u64s (borrow-based `>=` masks per byte lane, then select) — used to merge HLL sketch bytes.
- complexity: O(1), ~15 ops.
- strengths: textbook SWAR; constexpr.
- weaknesses: completely uncommented — the canonical SWAR max deserves the one-line comment it doesn't get.
- style: canon (bit-trick utility is in-style).

#### `representitive_power_impl(mjz_uint128_t_ tightness, intlen_t wave, intlen_t max_wave)` -- line 83
- summary: scores a candidate representative from its sketch: per-byte `2^min(byte,60)` sums for the forward/backward halves (approx cardinalities), bottleneck = min, 128-bit product, harmonic-mean approximation via `card >> (bit_width(...) - 1)`, plus a wave score favoring mid-graph nodes; returns a 4-tuple compared lexicographically by callers.
- complexity: O(1) (8-byte loop + a 128-bit multiply).
- strengths: deterministic; bottleneck-aware selection.
- weaknesses: the whole scoring model is heuristic with zero documentation; `2^min(byte,60)` can produce astronomically large lane values that only the min/harmonic-mean keeps sane — unexplained magic.
- style: partial.

#### `representitive_power_forward(...)` / `representitive_power_backward(...)` -- lines 120 / 126
- summary: forwarding wrappers (currently identical); exist as named seams for direction-specific scoring.
- complexity: O(1).
- strengths: seams allow asymmetric tuning.
- weaknesses: identical bodies today — speculative generality.
- style: canon (tiny inlined helpers).

#### `tighten_forward(mjz_uint128_t_ tightest, mjz_uint128_t_ rhs)` -- line 132
- summary: merges sketches: high 64 bits kept from `tightest`, low 64 = byte-max with `rhs` (SWAR), i.e. forward-HLL union.
- complexity: O(1).
- strengths: precise split-lane semantics via `tighten_max_byte_8x8`.
- weaknesses: half-assignment semantics undocumented.
- style: canon.

#### `make_forward(mjz_uint128_t_&, const rand_gen_t&)` -- line 139
- summary: seeds a sketch: 8 lanes = `countr_zero` of 8 random 256-bit words (bit_cast from the 64×u32 state), OR-ed into the low 64 bits. `MJZ_CX_AL_FN`.
- complexity: O(1).
- strengths: constexpr-with-alloc macro used appropriately.
- weaknesses: 256-bit words from a 32-bit PRNG — lane quality depends entirely on `rand_gen_t` mixing; uncommented.
- style: canon.

#### `tighten_backward(lhs, rhs)` -- line 151
- summary: `rotl(tighten_forward(rotr(lhs,64), rotr(rhs,64)), 64)` — the same merge for the high (backward) half via 64-bit rotation.
- complexity: O(1).
- strengths: elegant symmetry.
- weaknesses: none material.
- style: canon.

#### `make_backward(mjz_uint128_t_&, const rand_gen_t&)` -- line 156
- summary: rotate, `make_forward`, rotate back — seeds the backward half.
- complexity: O(1).
- strengths/weaknesses: none material.
- style: canon.

#### `reachability_checker_t::reachability_checker_t(const auto& range_of_range)` -- line 164
- summary: builds everything from `calculate_too_much_t::make` (CSR + inverse + SCCs + wave sequencing + dominators): forward sketch pass over SCCs in Tarjan order (each SCC root absorbs successors' sketches), backward pass in reverse (preds), then per-SCC representative selection maximizing `representitive_power_*` over neighbors, undirected DSU over all edges (weak connectivity), dominator forest + dominance intervals, and DFS intervals rooted at wave-±1 "structural roots". Takes any range-of-range.
- complexity: O(n + m·α(n)) with a heavy constant (dominators + 2 sketch passes + 2 representative passes each scanning all edges, each representative comparison doing O(1) scoring) — derived.
- strengths: maximal reuse of the family kernels (SCC, sequencing, dominators, intervals) — this file is the family's integration showcase; deterministic given input.
- weaknesses: no input validation at all (junk edge targets OOB); the unused template parameter `class R` (line 163) is dead weight; ~30 lines of member setup with no comments explaining the two-pass sketch invariant; the whole constructor is a wall of code with one `//`-free body.
- style: partial.

#### `maximizer_compress_pass_fn(auto& range_, uintlen_t start)` -- line 311
- summary: full path-compression on the representative chains (find root, then repoint every node on the path) — DSU-style amortization for the `*_representitive_*` arrays.
- complexity: amortized near-α per call.
- strengths: makes repeated `may_reach` queries cheap.
- weaknesses: trailing `;` after the function body (`};`) — harmless but sloppy.
- style: canon.

#### `is_dominator_impl_(u, v)` -- line 329
- summary: interval dominance test with 0-sentinel (nodes without intervals dominate nothing) — junk-tolerant; the FACTORY spelling now : `is_superset_interval_of_fn<version_v>(dominance_interval_begin, dominance_interval_end)(u, v)` -- the 4f729ed round killed the hand-rolled bracket test here ( reach.hpp 's site was the one the author flagged ) .
- complexity: O(1).
- strengths: the predicate is base.hpp's one truth -- the same closure search.hpp's classifier and structure.hpp's sese helpers read.
- weaknesses: none material.
- style: canon.

#### `structured_may_reach(u, v)` -- line 334
- summary: the cheap-answer cascade: same-SCC ⇒ yes; different weak components ⇒ no; `|wave[u]| >= |wave[v]|` ⇒ no; dominance ⇒ yes; DFS-ancestor ⇒ yes; HLL consistency (`tighten_forward/backward` expectations) ⇒ no; cached pair ⇒ yes; already-fully-traversed root ⇒ no; else `idk`.
- complexity: O(α(n)) + one hash lookup.
- strengths: each filter is a sound necessary/sufficient condition on its own (same-SCC, weak components, wave order, dominance, DFS ancestorship, exact-fallback closure); the ordering cheap→strong is right; the dominance and DFS-ancestor arms both ride base.hpp's `is_superset_interval_of_fn` ( the 4f729ed round -- the two hand-rolled bracket tests here were the last in the lib ) .
- weaknesses: the HLL-consistency "no" and the sketch soundness generally depend on the two-pass build being a valid topological fixed point — nowhere stated or checked outside debug; wave comparison assumes condensation waves are a strict order for reachability (true, but again implicit).
- style: partial.

#### `may_reach(u, v)` -- line 372
- summary: expands `idk` via representatives: computes f/b representatives of u and v (path-compressed), then a `while (mb == idk)` fixpoint applying ~14 inference rules (`smr_fu_v`, `smr_bu_bv`, …) with `test_and_set_fn`, including rules that *deduce* other sub-queries (e.g. `smr_bv_fu==no ⇒ smr_v_fu=no`). Rules are order-dependent; `test_and_set_fn` asserts consistency (`(val==yes)==res`) in debug.
- complexity: O(1) sub-queries (≤ ~12 `structured_may_reach` calls + 4 compressions); constant, but a large one.
- strengths: the deduced-implication rules give real transitivity power without graph walks.
- weaknesses: the rule block is the least verifiable code in the family — the loop terminates only because the final `break` is unconditional after one pass unless a `test_and_set` fired (re-loop is bounded by the ≤14 slots); correctness of every "no" rests on hand-verified implications with zero comments; the `tighest` spelling -- fixed in the 12-18 typo round.
- style: off -- a 100-line inference cascade with no contract documentation is outside the family's kernel style even by "just low level" standards.

#### `traverse_representitives(u)` -- line 475
- summary: exact-fallback helper — fully traverses (see `traverse`) u's forward and backward representatives.
- complexity: O(n + m) each.
- strengths/weaknesses: none material.
- style: canon.

#### `can_reach(u, v, bool extra = true)` -- line 482
- summary: public oracle: `structured_may_reach` → if `idk`: optionally traverse representatives, then traverse u and v exactly (forward DFS from u caches (u,·), backward DFS from v caches (·,v)); after a root is traversed, any un-cached pair against it is provably unreachable.
- complexity: worst case O(n + m) per query; amortized much better via `traversed_roots` + pair cache (each root traversed once ever).
- strengths: heuristic fast path + exact fallback is a sound architecture; `extra` flag lets callers trade latency for certainty.
- weaknesses: `may_bool_t::err` never handled; a single unlucky query pays two full DFS sweeps; memory footprint (128-bit sketch per node + cache) is heavy.
- style: partial.

#### `traverse(uintlen_t root)` -- line 502
- summary: exact fallback: two runs of `calculate_depth_first_intervals` (forward over edges caching `(root, x)` on entries/exits and every tree/back/cross/forward edge; then over preds caching `(x, root)` inverted), then `traversed_roots[root] = true`. Reuses `begin_temp/end_temp/parent_temp` scratch members.
- complexity: O(n + m) per direction; every `cache_reach` does a `structured_may_reach` + possible hash insert — still O(n + m) amortized.
- strengths: pure reuse of the search.hpp kernel with callbacks wired to `cache_reach` — the family's callback pattern paying off exactly as designed.
- weaknesses: `traversed_roots` is never reset — a stale checker after graph mutation is silently wrong (no invalidation story).
- style: canon.

#### `cache_reach(u, v)` -- line 543
- summary: reduces u,v to SCC roots, `structured_may_reach`; `asserts(mb != no)` (a *reached* pair must never be provably-unreachable — the heuristic's soundness tripwire), inserts into the 128-bit-key cache if `idk`.
- complexity: O(α + hash).
- strengths: the assert is the single most valuable self-check in the family.
- weaknesses: soundness enforced only in debug builds.
- style: partial.

#### `bijective_mix(u, v)` -- line 554
- summary: pair key: `(u<<64)|v`, xor-fold, `* phi_128` — bijective mixing for the cache.
- complexity: O(1).
- strengths/weaknesses: none material.
- style: canon.

### loop.hpp -- origin: main

> the 12-18 other-components round : the `max_natual_loop_count` local 's typo fixed ( natual -> natural ) ; the hotloops user pinned the preds-forest + the from-three-headers-away intervals + the index-space coupling ( usage_hotloops.hpp , the round 's report ) .
Natural loops from dominance intervals + loop-nesting computation via size-bucketed linked lists. Verdict: correct, dense, allocation-conscious — but the densest unreadable bit-packing of the family and completely unbannered.

**codegen ( gcc-14 -O3 + clang-19 -O3 , the g3_walks harness ) :** the natural-loop kernel ( k_loop_nat over the runtime dominance intervals + preds of the 8192-node DAG ) is pred-row scans + the worklist walk , with the dual-use work_stack packing compiling to the shift-and-mask sequence exactly as written and the dominates() interval test ( two compares ) inlined into both loops -- gcc 536 merged insns over the outlined kernel ( 71 loads / 106 stores , 50 jcc , 18 loops , 52 xmm ) , clang 729 ( 83 jcc , 15 loops ) , no calls inside the walk . the nesting sweep ( k_loop_nest ) is one size-bucket linked-list pass + the early-exit bucket walk ( 361 merged gcc , 31 jcc ; 417 clang , 50 jcc ) . vs the pred-scan bound ( sum O(m) + the worklist ) the codegen is on it ; the worst-case O(n·m) nested-loop blowup is algorithmic , not codegen . verdict : good-enough -- the packing costs a few bit ops per worklist slot and both compilers keep it branchless where the mask allows .

#### `calculate_natural_loops_with_header_given_dominance_intervals(interval_begin, interval_end, preds_of_node, emit_the_empty_loop_for_non_header_block)` -- line 37
- summary: for every candidate header v: back-edge sources = preds u with `dominates(v,u)`; first back edge opens the row (header pushed first), then worklist backward-walk over preds of members, filtered by `dominates(v, pred)` and stopping at v (marked) — exactly the natural loop ∪ per header (sound and complete: any w reaching a back-edge source without passing v is dominated by v). `work_stack` is dual-use: bit 0 = visited mark of *node index j*, bits 1+ = pushed *node id* payload at *stack slot* j (the `&= 1` on pop preserves the mark; the post-loop reset (line 94) clears only touched members — O(1) amortized reset). Output: forest rows = `[header | back-edge sources | rest]` (layout documented only via an in-body raw-string pseudo-comment, line 61). the `emit_the_empty_loop_for_non_header_block = true` face emits an empty placeholder row per node WITHOUT a back edge so row index == node id .
- complexity: pred scans sum to O(m); worklist total = Σ over headers of (loop edges) — worst case O(n·m) (nested big loops), typical O(n + m) — derived, nothing stated.
- strengths: per-header union of back-edge loops is handled in one row; interval 0-sentinel makes unreached/dominator-less nodes harmless (junk-tolerant); touched-only reset avoids the classic O(n) clear per header. ; the knob 's name states its true branch ( the empty-row emission ) at the signature
- weaknesses: the double-duty `work_stack` packing (`u << 1`, `|=`, `>> 1`, `&= 1`) is the least self-evident trick in the family and has zero explanation; worst-case quadratic behavior undocumented.
- style: partial -- sound kernel, canon mechanics (client CSR in/out, none_v/0 sentinels), but the packing is unexplained.

#### `calculate_nesting_of_natural_loop_headers(natural_loops_, uninit_inner_most_loops, uninit_outer_most_loop_of_loop, uninit_nest_of_loop)` -- line 107
- summary: buckets loops by size into flat linked lists (`linked_list_head/next` carved from one `temporary` vector), then processes sizes ascending: the first (smallest) loop containing a block becomes its inner-most; every larger containing loop re-links `outer_most[closest]` upward and bumps `nest[closest]` — single-pass nesting chain construction (innermost → outermost pointers + per-loop depth).
- complexity: O(Σ|loop|) time (each loop scans its members once) — worst O(n²) for deeply nested loops; O(n + loop_count) space (derived).
- strengths: size-bucketing replaces sorting (O(n + Σ|loop|) instead of O(s log s)); correct innermost/outermost/nest-depth results in one sweep; linked-list-in-flat-arrays is the canon idiom.
- weaknesses: `uninit_*` inputs are actually fully initialized internally (naming mismatch with the canon's "caller owns contents" meaning — only the *storage* is caller-provided); the `if (max_loop_size < current_loop_size++) break;` early-exit walk over all size buckets is subtle and unexplained; no doc banner.
- style: partial.

**No data-only structs.**

### idf.hpp -- origin: main ( the ecf9743 breakdown remainder : the
family AGGREGATE -- the DF / IDF / PDF builders given dominators
live in idf_frontiers.hpp , the iterated engines ( incl . the
scc-condensed pair ) in idf_iterated.hpp -- each self-contained ,
each standalone with NO -I flags , the anchors below point at the
family files )

> the 12-18 other-components round : the `definion_range` / `definion_range_t` template-parameter typos fixed ( -> definition_range , ~20 sites ) ; the phis user rode the whole family against a naive worklist oracle ( usage_phis.hpp ) and flagged the version_t{} first-param non-deducibility + the discovery-vs-sorted row-order duality across sibling faces .
Dominance frontiers via the CHK "runner" algorithm, computed as inverse-DF and inverted (CSR `make_inv`) to get DF; iterated DF via an in-place bit-packed worklist. Verdict: the most algorithmically tidy file — filter-callback kernels + plain faces, none_v/`-1` junk tolerance, and the family's densest arena trick (queue and visited-marks packed into one u32 array), but with a stricter callback form than the canon's.

**codegen ( gcc-14 -O3 + clang-19 -O3 , the g3_walks harness ) :** the chk runner ( k_idf_kernel with a plain capturing keep-filter ) inlines the whole kernel INCLUDING the filter in both compilers ( gcc 264 wrapper insns , 284 merged over the outlined bodies , 26 jcc , 8 loops ; clang 516 wrapper insns , zero outlined ) -- the runner chain is a pointer chase up the idom links with one store per runner step and the pop-and-reset list discipline amortized inline . the df face pays the documented make_inv materialization ( 566 merged gcc with the two-pass count/fill vectorizing to 76 xmm ; 634 clang ) . the iterated worklist compiles cleanest of the family : gcc inlines it wholly into the wrapper ( k_idf_iter : 164 insns , 20 jcc , 10 loops , only new/delete as calls ) while clang keeps the body outlined ( 104 own / 329 merged , 61 jcc ) ; the callbacked twin fires the noinline found_idf through one direct devirtualized call per emitted member ( 177 merged gcc / 215 clang ) . verdict : good -- the family 's densest arena tricks ( the bit-packed enq/deq , the intrusive list ) land in exactly the designed shape in both compilers .

#### `calculate_inverse_dominance_frontiers_given_dominators(immediate_dominators, preds_of_node, keep_idf)` -- idf_frontiers.hpp line 32
- summary: per node y: `stop = idom(y)` (or none_v for roots); for each pred p, walk `runner = p` up the idom chain, marking each runner (y enters IDF(runner)) via a per-y intrusive linked list over a once-allocated `-1`-filled `current_inverse_frontiers` array (`-2` = list tail sentinel); the materialization loop then pops the list, calls `keep_idf(y, stop, runner, offset)` as a keep-filter, and *resets the markers as it pops* (amortized O(1) cleanup). Output: forest rows = IDF sets.
- complexity: O(m + total IDF entries) time — output-sensitive; total frontier size is worst-case quadratic — derived. O(n) marker + output space.
- strengths: exact CHK runner structure; the pop-and-reset reuse of the visited array avoids any per-y clearing; `keep_idf` filter is a genuine callback contract with `requires`-clause; `runner != none_v` guard makes root/junk idoms safe.
- weaknesses: rows materialize in reverse runner order (LIFO pop) — deterministic but unsorted, and only the *iterated* version says "canonicalized (sorted)"; filter receives raw internals (`current_inverse_frontiers_head`, offset) rather than a clean (node, member) pair.
- style: canon (modulo the stricter `noexcept->std::same_as<bool>` callback form).

#### `calculate_inverse_dominance_frontiers_given_dominators(immediate_dominators, preds_of_node)` -- idf_frontiers.hpp line 32
- summary: plain face — keep-all filter `[](auto&&...) noexcept { return true; }`.
- complexity: same kernel.
- strengths/weaknesses: none material.
- style: canon.

#### `calculate_dominance_frontiers_given_dominators(immediate_dominators, preds_of_node, keep_idf)` -- idf_frontiers.hpp line 109
- summary: DF = inverse of IDF: runs the IDF kernel with a remapping filter (`keep_idf(df_owner, frontier)` protocol -- the filter sees each frontier pair as ( the DF owner , the frontier node ) ) and `.make_inv()`s the result forest.
- complexity: O(m + total entries) + O(n + total entries) for the inversion (which allocates a fresh CSR) — derived.
- strengths: DF-from-IDF-by-inversion is an elegant reuse of the CSR machinery — no second algorithm to get wrong.
- weaknesses: the make_inv is a full extra materialization (allocation + copy) that a direct succ-runner variant would avoid; the filter relabels the kernel's (frontier, df_owner) pair into the user-facing (df_owner, frontier) order — correct but requires the reader to track the inversion.
- style: canon.

#### `calculate_dominance_frontiers_given_dominators(immediate_dominators, preds_of_node)` -- idf_frontiers.hpp line 109
- summary: plain face (no filter), still via IDF + `make_inv`.
- complexity: as above.
- strengths/weaknesses: none material.
- style: canon.

#### `calculate_post_dominance_frontiers_given_post_dominators(immediate_post_dominators, edges_of_node)` -- idf_frontiers.hpp line 142
- summary: PDF = DF of the reversed problem: forwards to the DF kernel passing `edges_of_node` in the *preds* slot (successors play the predecessor role under post-dominance).
- complexity: as DF kernel.
- strengths: the duality is encoded purely by argument placement — zero duplicated logic.
- weaknesses: the swap is uncommented; a caller can easily pass the wrong forest (both are `basic_forest_t`).
- style: canon.

#### `calculate_post_dominance_frontiers_given_post_dominators(immediate_post_dominators, edges_of_node, keep_pdf)` -- idf_frontiers.hpp line 142
- summary: filtering variant of the above.
- complexity: as DF kernel.
- strengths/weaknesses: none material.
- style: canon.

#### `calculate_iterated_dominance_frontiers_given_dominance_frontiers(zero_init_arg_ret_zero_append, dominance_frontiers_forest, definion_range, unpack_range = empty)` -- idf_iterated.hpp line 36

> THE SEED RULE ( the competition 's phiforge find , the exact subtlety that
> broke a first-time differential oracle ) : the worklist seeds the DEFINITION
> blocks with the incl bit CLEAR -- a def block WALKS but does NOT join the
> answer unless a frontier edge re-hits it ; only the unpack seeds and the
> frontier hits answer with the incl bit set . an oracle that counts def
> seeds as members disagrees with every stream whose defs are also
> join-points .
- THE UNPACK RANGE 's PURPOSE ( the author 's 37bf7d1 note ) : it is
  USUALLY MEANT TO BE EMPTY -- a non-empty unpack range is the caller
  RIDING THE IDF AS A WORKLIST-LIKE BFS VISIT CALCULATOR ( the
  " forced members " seat , exactly what calculate_live_defs does with
  its root defs ) . an empty unpack is the plain IDF ; anything else is
  the visit-engine spelling .
- summary: iterated DF (Cytron-style worklist) with the client's n-array used as **everything at once**: bit 0 = enqueued mark, bit 1 = in-IDF mark, bits 2+ = packed queue payload (`work_que[work_tail++] |= node << 2`) — queue slots and mark slots share the same words safely because the payload is shifted above the mark bits (the leading asserts check the `<<2` round-trip for overflow). Result is compacted in-place into `[0, count)` in ascending node order ("canonicalized (sorted)"). `enq_work` silently drops out-of-range definition nodes (junk guard). THE UNPACK RANGE ( the b7b49ab follow-up round ) : a second plain index range whose members walk AND emit — the answer is `IDF ( D u U ) u U`, the forced-phi face the edge-defined vars need ( the qhi unpacks : one entry per edge whose value differs from the reaching def -- the merge at the successor rides ordinary phis , the placement is this kernel 's ) . The unpack loop is the frontier-hit body verbatim ( `work_que[node] |= 2; enq_work(node);` ) , so the out-of-range skip + the duplicate bit-dedup + the walk 's own re-hit all ride the existing discipline . The default empty range is the pre-unpack behavior byte-identical .
- complexity: each node enqueued at most once, each DF row scanned once: O(n + total DF size) time, O(1) extra space (in-place) — derived; the unpack range adds only its own emission ( already-counted nodes re-skip via bit 1 ) .
- strengths: the in-place queue/marks/output packing is the family's allocation discipline at its extreme; junk-tolerant input (`node < total_node_count` check); deterministic sorted output; the unpack face composes with the packed discipline without a single new bit.
- weaknesses: the bit layout is enforced only by an overflow assert at entry; caller must pass an exactly-size-n zero array (asserts).
- style: canon (in spirit) / partial (in documentation).
- verified: the battery 's frontier block ( the two-level loop graph 's unpack case : the distinguishing U = { 3 } shape , the in-closure U = { 1 } twin , the duplicates + out-of-range tolerance , the empty-U identity ) + the s89 fuzz ( the definition closure oracle over the brute DF , the algebraic identity oracle , 4 windows x 60 iters ) .

#### `calculate_iterated_dominance_frontiers_given_dominance_frontiers(dominance_frontiers_forest, definion_range, unpack_range = empty)` -- idf_iterated.hpp line 36
- summary: vector face: allocates the n-array, drives the in-place kernel, resizes to count, returns the sorted IDF node list; forwards the unpack range verbatim ( `IDF ( D u U ) u U` , the default empty = the pre-unpack answer ) .
- complexity: O(n + total DF size) + one allocation.
- strengths/weaknesses: none material.
- style: canon.
- verified: the battery 's unpack block + the s89 fuzz .

#### `calculate_iterated_dominance_frontiers_given_dominance_frontiers_callbacked(zero_init_zero_out_buf, dominance_frontiers_forest, definion_range, unpack_range, found_idf)` -- idf_iterated.hpp line 82
- summary: the callback-driven face of the iterated-DF kernel: the same bit-packed arena ( bit 0 = enqueued , bit 1 = emitted , bits 2+ = the packed queue payload ) walks the same worklist , but every newly-found member fires `found_idf(+node, emission_index)` IN DISCOVERY ORDER ( no canonicalization pass ) and the buffer is SELF-CLEANED on return ( the closing sweep exchanges every used slot to zero and strips the two mark bits of every enqueued node ) , so the same n-array can be reused row after row without the caller clearing anything . Returns the member count ; the emission indices are a bijection onto `[0, count)` . THE UNPACK RANGE ( this round ) : the second plain index range whose members are emitted FIRST ( the forced phi sites -- the primary placements ) , then the walk 's frontier hits in walk order -- the discovery order stays deterministic , duplicates and the walk 's own re-hits ride the bit-1/bit-2 dedup , out-of-range entries skip . The one-range face below forwards with an empty unpack range -- byte-identical for every existing rider .
- complexity: time TYPICAL = WORST = O(n + Sigma DF rows walked by the closure) ; AMORTIZED across the ssa.hpp phi-block family 's row-after-row reuse the ONE buffer is O(n) total ; BEST O(definition count + members) on trees with near-empty frontiers . memory O(1) extra beyond the caller 's n-array .
- strengths: the zero-out discipline is the real contract — the per-row callers ( ssa.hpp 's phi-block family ) ride ONE buffer across all vars ; the unpack-first discovery order spares the caller any ordering assumption beyond determinism ; junk definitions still silently drop .
- weaknesses: the discovery order is NOT the sorted order of the plain kernel — callers that need the canonical row must sort themselves ; the `found_idf` contract is not stated in a requires-clause ( the family's other callback kernels carry one ) .
- style: canon in spirit , the requires-clause gap noted .
- verified: the battery 's unpack block ( the count == the callback rides == the brute union ) + the s89 fuzz ( the two oracles , 4 windows x 60 iters ) .

#### `calculate_iterated_dominance_frontiers_given_dominance_frontiers_callbacked(zero_init_zero_out_buf, dominance_frontiers_forest, definion_range, found_idf)` -- idf_iterated.hpp line 82
- summary: the one-range face ( the pre-unpack API ) : forwards with an empty unpack range -- byte-identical behavior for every existing rider .
- complexity: as the two-range body .
- strengths/weaknesses: none material beyond the body 's own .
- style: canon ( the zero-breakage forwarding discipline ) .
- verified: the whole inherited corpus ( every existing rider 's own gates re-run green this round ) .

The SCC-condensed twin of the callbacked iterated-DF kernel ( the faces live here ) :

#### `calculate_iterated_dominance_frontiers_given_dominance_frontiers_callbacked_scc_condensed(zero_init_zero_out_buf, dominance_frontiers_scc, definion_range, unpack_range, found_idf)` -- idf_iterated.hpp line 131
- summary: the condensed walk : the def row maps to seed components through `scc_indices_of_node` ( the junk guard mirrors the plain kernel 's own ) ; the worklist runs over the condensation `dag_of_sccs` rows driven by a plain FIFO over the packed records -- every relaxed dag edge carries included = true ( an ENTERED component 's members all enter the answer ) while a seed component emits only through the `scc_has_cycle` bit ( a component on a cycle throws its whole member row in , an acyclic seed component emits nothing on its own ) ; the ONE buffer keeps the plain kernel 's own packing discipline ( bit 0 = enqueued , bit 1 = emitted , the record slots `|= node << 2` , the closing sweep zeroing marks + slots ) . THE UNPACK RANGE ( the b7b49ab follow-up round ) : the second plain index range seeds through the EXISTING `( node , included )` seam with included = true -- the unpack blocks ' components walk AND emit , the answer is `IDF ( D u U ) u U` on the condensation , the member expansion carrying the forced-phi blocks at the caller . The one-range face ( line 360 ) forwards with an empty span -- byte-identical for every existing rider . `found_idf` fires PER EMITTED COMPONENT ( the caller expands the members ) , so the returned count is the component count , NOT the member count .
- complexity: prepass ( the canon analysis , once per df graph ) O ( n + m ) + per-row O ( visited components + the dag rows they scan ) ; a plain fifo 's O ( 1 ) per record .
- strengths: the scc_has_cycle bit IS the exact cycle rule ; the per-row reads strictly fewer than the plain kernel 's ; the single buf rides the plain kernel 's in-place packing discipline verbatim ; the unpack face rides the existing seam -- one bool flip , zero new machinery ( the unpack block 's cyclic-scc case still force-included , consistent with the seeds ' own cycle rule ) .
- weaknesses: the count is component emissions ( a pair-count caller must expand the members itself ) ; the emission order is fifo record order ( the SET is the contract ) .
- style: canon in spirit ( the experiment 's own voice ) , the count-vs-members gap noted .
- verified: the battery 's idfex block + the s86 / s87 fuzz + the battery 's unpack block ( the member-set == the brute union ) + the s89 fuzz ( both oracles , the condensed-vs-plain equality with unpacks rides the two oracles agreeing ) .

#### `calculate_iterated_dominance_frontiers_given_dominance_frontiers_callbacked_scc_condensed(zero_init_zero_out_buf, dominance_frontiers_scc, definion_range, found_idf)` -- idf_iterated.hpp line 131
- summary: the one-range face ( the pre-unpack API ) : forwards with an empty unpack range -- byte-identical behavior for every existing rider .
- complexity: as the two-range body .
- strengths/weaknesses: none material beyond the body 's own .
- style: canon ( the zero-breakage forwarding discipline ) .
- verified: the whole inherited corpus ( every existing rider 's own gates re-run green this round ) .

## group 4 -- the SSA + coloring + alloc family ( ssa / the six ssa family headers / ssa_destruct / cd / color / optimize / dijkstra / fold ) -- ssa_rename REBORN ( the breakdown 's rename family home , see its note ) -- regalloc RETIRED ( the faces live in color.hpp )

### ssa.hpp -- origin: main ( the 62efa30 breakdown : the one-file
library is now the family AGGREGATE -- ssa.hpp itself is the include
face , every family lives in its own self-contained header , each
compiles standalone with NO -I flags )

THE FAMILY HEADERS ( composable , each one a proper header with its
own includes ) : ssa_phi_placement.hpp ( the six phi-query faces
-- for_each_phi_blocks_of_var / for_each_phi_block_of_var /
calculate_blocks_of_phis / _scc_condensed / calculate_phis_of_block /
_scc_condensed ) , ssa_events.hpp ( the read/write-class row builders
over the event program : calculate_pred_blocks_of_var + the six rw
faces ) , ssa_rename.hpp ( the rename family : rename_ssa_callbacks
the 12-callback cytron engine , rename_ssa the vector twin , the
reflow plan , the trivial-phi pick , the two uninitialized-read
walks ) , ssa_edge_class.hpp ( edge_class_grouped_t + the regrouping
builder ) , ssa_copy_propagate.hpp ( make_copy_rename ) ,
ssa_live.hpp ( calculate_live_defs ) . ssa.hpp keeps the historical
transitives ( bijective / csr / dom / idf ) and adds the six -- every
existing consumer compiles unchanged . THE UMBRELLA IS OPT-FREE (
the author 's 02187c0 / 62a49c4 ssa fix -- opt/ssa_linear_analysis
.hpp NEVER rides the umbrella ; the two consumers that fed on the
old transitive pull -- the s101 fuzz section + the minijz compiler
-- carry their OWN true-relative includes now , the 24th session 's
fix ) .

### ssa.hpp -- origin: main
SSA construction: phi placement over iterated dominance frontiers (IDF), event→block classification predicates, the callback-driven Cytron rename engine (iterative, explicit word stack, client arena), trivial-phi detection, uninitialized-read detection (engine reuse), a reflow plan, and edge-class regrouping. Verdict: the canon flagship — callback kernels + thin faces, CSR discipline, single-arena scratch, junk tolerated by contract; only blemishes are the kept `traversal_result_t` coinage + the repo-wide `indexies` spelling ( fixed in the 12-18 typo round ) and a cross-namespace `calculate_reflow_plan` name collision (see ssa_rename.hpp).

**codegen ( gcc-14 -O3 + clang-19 -O3 , the g4_ssa_color harness ) :** the k_ssa_phi / k_ssa_grouped / k_ssa_rename / k_ssa_uninit kernels cover the placement family ( both seats , plain + condensed + the for_each streams ) , the edge-class grouping , the reflow plan , the 12-callback cytron engine and the uninit adapter over runtime-built 1024/4096-block cfgs -- linear csr row scans throughout ( the phi-slot seeding is one succ-row pass per block , the idf closures one df-row pass per var ) , loop counts data-dependent per row . the callback question answers clean : both compilers inline the whole rename engine with every seat absorbed ( gcc 769 insns / 18 loops / 37 calls -- all allocators and glue ; clang 1063 insns / 18 loops / 53 calls ) , zero per-callback call density ; the store-heavy profile ( 191-252 stores per engine kernel ) is the complement-encoded var tops + the write-log pushes , not waste , and the only residue is gcc 's one out-of-line transform-view `ix` at a var-top access . the honest nits sit at the collect sites : gcc keeps the callback->csr adapter 's `emplace_back` as a call ( one per collected pair , capacity check included ) plus a tiny per-edge `toes_of_transform` call on the lazy row walks , while clang instead keeps the callbacked idf kernels themselves out-of-line ( 249 / 340 insns plain / condensed ) and the condensed twins are the family 's heavyweight either way ( gcc 650 insns / 23-24 loops , the canon prepass + the per-row walks ) . vs the one-load-per-edge ideal the placement family pays its scratch reuse + the prepass -- the design 's own cost ; verdict good , the callback abstraction is free at the hot walk and the two small calls at the adapters are the generic-ness price .

#### `for_each_phi_blocks_of_var(dominance_frontiers, write_blocks_of_var, unpack_blocks_of_var, phi_blocks_callback)` -- ssa_phi_placement.hpp line 13
- summary: per variable (row of write_blocks_of_var), computes the iterated dominance frontiers of its write blocks into one reused scratch vector (re-cleared after each var), invokes callback(var_index, span of phi blocks); returns total (var, block) pair count. The span holds the CANONICALIZED (sorted) member row ( the plain idf kernel 's compaction ) . THE UNPACK FOREST : the third parameter ( REQUIRED ) , a second per-var CSR aligned with write_blocks_of_var 's rows ( the alignment contract asserted ) ; the per-var answer is `IDF ( D u U ) u U` ( the qhi unpacks ) -- the sorted row carries the forced-phi blocks with the frontier members . the absent seat rides `make_edgeless_view_of` ( the zero-arc view ) or the owning `make_edgeless_graph` .
- complexity: derived -- O(total IDF closure work) time (output-sensitive per var), O(node_count) scratch + O(pairs) client storage.
- strengths: single scratch reused across vars; requires-clause callback contract; canonicalized (sorted) IDF output; exact minimal re-clear; the unpack rows ride the same scratch + the same kernel discipline ( no new buffers ) .
- weaknesses: none material; `uintlen_t()` for zero in fill is idiomatic-noise.
- style: canon
- verified: the battery 's for_each pin ( the unpack forest 's rows == the brute union ) + the s89 fuzz .

#### `for_each_phi_block_of_var(dominance_frontiers, write_blocks_of_var, unpack_blocks_of_var, phi_block_callback)` -- ssa_phi_placement.hpp line 48
- summary: flat per-(var, block) callback face over the CALLBACKED iterated-DF kernel: one scratch n-array shared across the whole var loop ( the kernel 's zero-out discipline cleans it per row -- no caller-side clear anywhere ) , each newly-found member fires `phi_block_callback(+var_index, +block_index)` in discovery order ( the unpack blocks first , then the frontier hits in walk order -- the two-range kernel 's deterministic emission ) . Returns total (var, block) pair count. THE UNPACK FOREST : as the plural face above -- the aligned second CSR , the absent seat riding the edgeless view / owning graph .
- complexity: derived -- O(total IDF closure work) time , ONE n-array scratch , O(pairs) client storage only .
- strengths: the callback stream needs no row buffer at all -- the client collects straight into its own storage ; the same scratch rides every var ; junk write ids drop inside the kernel 's enqueue guard .
- weaknesses: the stream order is the discovery order , not the sorted row of the plural face -- a caller wanting the canonical order must collect and sort itself .
- style: canon
- verified: the battery 's for_each pin + the s89 fuzz .

#### `calculate_blocks_of_phis(dominance_frontiers, write_blocks_of_var, unpack_blocks_of_var)` -- ssa_phi_placement.hpp line 80
- summary: materializes var→phi-blocks CSR (`traversal_result_t`): one node-index push and one callback-collected edge row per var, straight from the callbacked kernel 's stream ( the discovery order -- the in-row order is NOT the sorted order of the plural engine ) ; one scratch n-array for the whole loop ; reserve heuristic = node_count + DF edges . THE UNPACK FOREST : the third parameter ( REQUIRED ) -- the aligned second per-var CSR ( the alignment contract asserted ) ; the per-var row is `IDF ( D u U ) u U` ( the qhi unpacks -- the forced-phi blocks ride the same rows ) , the rows read through the forests ' own range views , no intermediate pair materialization . the absent seat rides `make_edgeless_view_of` / `make_edgeless_graph` ( every rider passes an explicit zero-arc forest ) .
- complexity: derived -- O(pairs) build after IDF work; O(N + P) output, one n-array scratch.
- strengths: callback→CSR adapter with no intermediate row vector; the scratch self-cleans across rows; reserve avoids most reallocation; the explicit third forest ( view or owning ) keeps the seat visible at every call site .
- weaknesses: reserve heuristic can under/over-shoot; the in-row order change is observable to any order-sensitive consumer of the CSR .
- style: canon
- verified: the battery 's unpack block ( the per-var rows == the brute union , the default-empty third == the one-range answer ) + the s89 fuzz .

#### `calculate_phis_of_block(dominance_frontiers, write_blocks_of_var, unpack_blocks_of_var)` -- ssa_phi_placement.hpp line 158
- summary: inverse CSR (block→phis) via `.make_inv(node_count)`; the unpack forest forwards verbatim .
- complexity: derived -- O(N + P).
- strengths: one-liner composition.
- weaknesses: none.
- style: canon
- verified: s82a ( the aaf57dd coverage round : the transpose-of-blocks-of-phis twin ) + the s89 fuzz 's back-compat pin

The SCC-condensed drivers ( the faces live here , over idf.hpp 's condensed kernel ) :

#### `calculate_blocks_of_phis_scc_condensed(dominance_frontiers, write_blocks_of_var, unpack_blocks_of_var)` -- ssa_phi_placement.hpp line 110
- summary: the per-var driver : the canon prepass ONCE for the whole df graph , the ONE scc-count buf riding every write row ( the marks + the packed records in the same words -- the collect dropped the heap , so the buf shrank from 2n to the dag-of-sccs count ) , the found_idf callback expanding each emitted component 's member row into the inverted edges -- the row content is the SET the plain `calculate_blocks_of_phis` emits . THE UNPACK FOREST : the third parameter ( REQUIRED ) , a second per-var CSR aligned with write_blocks_of_var 's rows ( the alignment contract asserted : node_count equal ; the absent seat rides the edgeless view / the owning edgeless graph ) ; the per-var answer is `IDF ( D u U ) u U` -- the unpack blocks seed the walk AND are emitted as phi sites themselves ( the qhi unpacks ) . The rows zip through the forests ' own range views ( `range_value_t` for the empty row 's type -- the default-constructed subrange ) , no intermediate pair materialization anywhere .
- complexity: O ( n + m ) prepass + the per-row walk + O ( members ) expansion ; the buffer amortized across all rows .
- strengths: the prepass amortization is the family 's whole point -- the condensation is paid once per df graph , not once per row ; the unpack forest rides the SAME amortization ( the prepass ignores it entirely ) ; the explicit third forest ( view or owning ) keeps the seat visible at every call site .
- weaknesses: `total_pair_count` accumulates the COMPONENT emissions ( not the expanded pairs ) -- the vestigial counter the plain family also discards .
- style: mirrors the plain `calculate_blocks_of_phis` shape verbatim .
- verified: the battery 's rows-vs-plain set equality ( now with the unpack rows on the hand shape ) + the s87 fuzz + the s89 fuzz ( the per-var rows vs both oracles ) .

#### `calculate_phis_of_block_scc_condensed(dominance_frontiers, write_blocks_of_var, unpack_blocks_of_var)` -- ssa_phi_placement.hpp line 145
- summary: the inverted face : the driver + `make_inv` -- the block -> vars rows ; the unpack forest forwards verbatim .
- complexity: as the driver + the inversion .
- strengths/weaknesses: none material beyond the driver 's own .
- style: canon ( the plain family 's own inversion spelling ) .
- verified: the battery 's verbatim row pins + the s87 fuzz + the s89 fuzz ( the back-compat default pin ) .

#### `calculate_pred_blocks_of_var(var_count, events_of_block, rw_pred)` -- ssa_events.hpp line 8
- summary: generic {reads,writes} predicate over per-block event streams → var→blocks inverse forest via `make_basic_inv_forest` (filter+transform views).
- complexity: derived -- O(N + events) time, output O(matching events).
- strengths: one kernel, all six faces ride it; structured-binding decomposition of events in the views.
- weaknesses: `rw_pred` contract is a requires-clause but no complexity note.
- style: canon
- verified: s82a ( the aaf57dd coverage round : the brute transpose per predicate )

#### `calculate_read_blocks_of_var / calculate_write_blocks_of_var / calculate_noop_blocks_of_var / calculate_read_and_write_blocks_of_var / calculate_read_or_write_blocks_of_var / calculate_read_xor_write_blocks_of_var` -- ssa_events.hpp lines 31 / 39 / 48 / 57 / 65 / 73
- summary: six one-liner predicate faces (read; write; neither; both; either; exactly-one) over `calculate_pred_blocks_of_var`.
- complexity: derived -- same O(N + events) as the kernel.
- strengths: zero duplication.
- weaknesses: none (six near-identical names is verbose but honest).
- style: canon
- verified: s82a ( the aaf57dd coverage round : the brute transpose twin per predicate , the read/write pair direct )

#### `rename_ssa_callbacks(allocate_zeroinit_words, deallocate_words, var_count, source_count, write_count, idom_of_block, dom_forest, succs, preds, succ_edge_to_pred_bijective_map, phis, events_of_block, set_phi_source, set_phi_slot, set_read_source, set_write_source, observe_node_event_begin_view, observe_node_event_end_view, observe_edge_view, start_block, children_block, end_block, push_log, pop_log)` -- ssa_rename.hpp line 14
- summary: THE Cytron rename engine. Iterative DFS over the dominator forest with explicit `word_call_stack_t` frames (no recursion); per block: push phi defs, stream events (reads see current var top, writes push), seed successor phis' positional slots via the succ-edge→pred-edge bijection; unwind defs on frame exit. Roots = idom-self nodes; idom-NONE never walked. Client supplies the exact-size zero-init scratch via allocate/deallocate callbacks (word budget: frames + write log + var tops). EVERY SEAT TAKES THE LIVE CURRENT-DEFS VIEW FIRST — the var-top pipeline over the scratch arena (`iota | transform` reading the words through the complement encoding), a random-access uintlen_t range the requires-clause stands in as `generic_index_range_placeholder_t<version_v>` ( the zeros_view_t alias -- the nameable representative of the view family , wrapped in the author 's MJZ_IGNORE_CODE / MJZ_VIEW_AS_CODE cue : the macro expands to nothing , it SHOWS that the seat wants an auto&& callback -- his 1556295 ; a CONCRETE placeholder-typed callback passes the clause then dies at instantiation , the body passes its own lazily-generated transform view -- THE PLACEHOLDER-CLAUSE TRAP , this entry is the note ); the walk's state is readable at every firing without a client-side mirror. THE EDGE SEATS RIDE ONE `bi_edge_id_t` (`succ_edge.with_pred(bij[succ_edge.index])`, the 3b40b19 id discipline): `set_phi_slot(view, phi, edge, pred_slot, reach, var)` and `observe_edge_view(view, edge, pred_slot)` see the paired succ/pred arc at zero cost. THE OBSERVER SEATS: `observe_node_event_begin_view`/`observe_node_event_end_view` bracket each block's event stream; `observe_edge_view` fires per succ edge before the phi-slot seeding. `push_log` fires BEFORE the top flips so the live view still shows the pre-push tops; `pop_log` after the restore.
- complexity: derived -- O(N + E + P + events + W) time (each block/event/edge visited once); O(N + W + P + V) words scratch.
- strengths: no recursion (deep-CFG safe); exact single arena; 12-hook observability with the live-defs view at every seat; the bi edge gives from/to/both arcs in one value (no 4-scalar unpack); multi-entry virtual-root model; complement-encoded var tops (~x) make none_v work with zero-init words; determinism throughout.
- weaknesses: 12 positional callbacks make call sites unreadable (callers need slot-label comments; the requires-clause view stand-in vs the actual transform-view type is a named-representative contract, not a same-type one); complement encoding undocumented here; frame-size arithmetic mixes sizeof ratios with word counts (correct but unit-dense).
- style: canon (flagship callback-driven kernel)

#### `calculate_reflow_plan(head_count_of_block, inst_after_count_of_block)` -- ssa_rename.hpp line 213
- summary: rebuild plan packed in ONE vector: first section = per-block new-begin offsets (plus final total), second section = per-edge offset after each kept instruction (`uintlen_t(-1)` = deleted, comment only).
- complexity: derived -- O(N + E) time, O(N + E) space, single allocation.
- strengths: packed two-section layout, reserve-free exact sizing.
- weaknesses: name collides with `ssa_ns::calculate_reflow_plan` (ssa_rename.hpp:302) with different signature/semantics; sentinel convention lives in a comment.
- style: canon (naming hazard)

#### `calculate_trivial_phi_picked(phi_args, dst)` -- ssa_rename.hpp line 239
- summary: trivial-phi detection: returns the single distinct incoming arg (ignoring none_v and dst itself), else none_v when 0 or ≥2 distinct.
- complexity: derived -- O(args) time, O(1) space.
- strengths: exactly the phi-elimination predicate; no allocation.
- weaknesses: none.
- style: canon
- verified: s82a ( the aaf57dd coverage round : the brute skip/dup/Conflict rule )

#### `for_each_maybe_uninitialized_read(allocate_zeroinit_words, deallocate_words,...)` (arena face) -- ssa_rename.hpp line 262
- summary: uninitialized-read report by REUSING the rename walk: guards each reach==none_v site (read / phi entry / phi operand) and forwards to the three client callbacks; returns report count. The operand report rides the engine's `bi_edge_id_t` (one value, both arcs).
- complexity: derived -- full walk O(N + E + P + events + W) even if no reports (no early-out).
- strengths: zero duplicated algorithm — adapter over the one engine; callback counts.
- weaknesses: full walk always (acceptable; uninit detection needs the walk anyway).
- style: canon

#### `for_each_maybe_uninitialized_read(std::vector<uintlen_t>& scratch_buffer,...)` (vector face) -- ssa_rename.hpp line 342
- summary: arena adapter over a caller-owned vector (resize up on allocate, shrink on deallocate).
- complexity: same walk; scratch O(N + W + P + V) words.
- strengths: `uninit/zero_init` scratch ownership stays client-side; identical to rename_ssa's face.
- weaknesses: `resize` growth may reallocate (no reserve) — the arena contract tolerates it but it is churn.
- style: canon

#### `rename_ssa(std::vector<uintlen_t>& scratch_buffer,...)` (vector face) -- ssa_rename.hpp line 390
- summary: the plain face of the engine: same 12 callbacks (view-first, the edge seats on the `bi_edge_id_t`), scratch = a growable client vector.
- complexity: same as `rename_ssa_callbacks`.
- strengths: thin, no duplication.
- weaknesses: inherits resize churn.
- style: canon

**struct edge_class_grouped_t**: regrouped-CSR result: `result` (inverted: edges store FROM), `old_edge_to_new`, `class_start` grid (node × class begin-offsets), `class_count`.
#### `edge_class_grouped_t::slot_in_class(edge_index, cls, edge_source)` -- ssa_edge_class.hpp line 12
- summary: O(1) offset subtraction (asserted ≥ class start).
- complexity: O(1) time/space.
- strengths: asserts preconditions; no search.
- weaknesses: caller must know the source node (two-arg overloads fix that).
- style: canon
#### `edge_class_grouped_t::class_of_slot(edge_index, edge_source)` -- ssa_edge_class.hpp line 19
- summary: binary search (`upper_bound`) over the lazily-transformed class-start view.
- complexity: O(log class_count) time (random-access iota|transform view).
- strengths: zero materialization for the searched view.
- weaknesses: subtle for readers.
- style: canon
#### `edge_class_grouped_t::slot_in_class(edge_index, cls) / class_of_slot(edge_index)` -- ssa_edge_class.hpp lines 31 / 36
- summary: convenience overloads resolving edge_source via `result.get_edge_from`.
- complexity: O(1) / O(log C).
- strengths: the useful defaults.
- weaknesses: none.
- style: canon

#### `make_edge_class_grouped_forest(succ_of_block, edge_class, class_count_)` -- ssa_edge_class.hpp line 43
- summary: counting-sort edges into per-(node,class) groups: count pass, prefix pass (exchange trick), scatter pass writing FROM into the inverted CSR; `next_free_slot` half of a doubled `class_start` arena, trimmed at the end.
- complexity: derived -- O(E + N·C) time, O(2·N·C + E) space trimmed to O(N·C + E).
- strengths: textbook two-pass counting sort; single doubled arena; `old_edge_to_new` kept for the caller; contract asserts cls < class_count.
- weaknesses: O(N·C) grid even when most (node,class) cells are empty (dense grid for sparse groupings).
- style: canon
- verified: s82a ( the aaf57dd coverage round : the grouped-pack rows ( class order + in-class order ) + the slot/class pair closure )

#### `make_copy_rename(var_count, ordered_dest_src_pair_range)` -- ssa_copy_propagate.hpp line 8
- summary: the graph-side copy-rename over ordered (dest,src) pairs : each pair mints a FRESH def slot whose def chains to the source 's current top ( capture-time anchoring ) , junk src answers a fresh root slot ( the -1 thing -- a junk source MEANS a kill/fresh-name ) , junk dest skips ( the lib 's junk-guard convention ) ; the final pass resolves every var 's top through a budget-walked path-compressing root finder whose cycle guard returns the dest itself . THE e4644fa REVIEW : the draft did not compile ( the root finder was spelled ` bool dsu_root_of_ssa_def = lambda ` -- the fix is the one-word ` auto ` ) , and the face is NOT isomorphic to opt/ren.hpp 's build_copy_rename on arbitrary streams : the agreement probe ( 4000 random ordered pair sets ) answers 2265/26070 disagreements , ALL in the capture-then-redefine class -- the old face walks the LATEST transitive state ( it conflates a var 's SSA versions : a chain captured before a var 's redefinition follows the REDEFINED target ) while this face anchors each link at its capture-time version ( the per-def slots ARE the version discipline -- the honest SSA answer ) ; the two agree exactly when no captured var is ever re-defined later in the stream ( the single-version discipline the old face 's name-indexed contract assumes ) . verdict : THE SOLE rename face ( opt/ren.hpp 's version-conflating pair retired by the author 's call -- the s65 old-contract section retired with it ) : every var answers its per-capture root honestly , kills answer -1 , the crossed-cycle knot resolves structurally ( the bounded walk cannot loop ) .
- complexity: O(P + V) slot chain-walks amortized under the path compression ; the budget walk is belt-and-braces ( the crossed/cycle case pays it ) .
- strengths: the version discipline ( per-def slots ) ; the -1 junk-source semantics ( a kill is a NAME , not a skip ) ; path compression rides the same arena as the slots .
- weaknesses: the result 's domain widens past var_count ( fresh-slot answers for killed chains -- a caller contract the old none_v spelling did not have ) ; the junk-dest skip is the one seam the author flagged himself ( it names no var -- the cheap honest meaning beyond skip is a debug assert ; a semantic answer needs the caller-side fresh-slot spelling his -1 already uses for sources , his call ) .
- style: canon-shaped ( the author 's own promotion of opt/ren.hpp 's face into graph/ssa.hpp ) .
- verified: s94a ( the value-table interpreter -- an original-var id or the kill , -1 , every pair copying the source 's CURRENT value : the capture-time anchoring pinned by construction , junk sources copy the kill , junk dests skip -- plus the single-version differential vs build_copy_rename : junk-free streams with no capture-then-redefine pair must answer identically through both faces ; the disagreement classes stay outside that hard domain , matching the recorded 2265/26070 split ) . THE COPY-PROP VERDICT ( the author 's 1467f77 question ) : the face IS correct copy propagation -- the value-table differential ( 500 iterations , two seeds , ~3M checks green ) proves the semantics , and the classic shapes answer honestly : chains collapse fully to the original value ( c:=a; d:=c answers d->a ) , swaps keep each side 's own value ( a:=b; b:=a answers b->b -- the capture happened before the redefinition ) , kills PROPAGATE ( a:=junk; c:=a answers c->-1 -- the old face is blind to junk pairs entirely ) , and a var re-defined between two captures of it answers the RIGHT one per capture ( a:=b; b:=c; d:=b : the old face rewires a->c , the honest answer is a->b -- the old conflation , visible as old [2,2,2,2] vs new [1,2,2,2] on the probe ) .

#### `def_linear_analysis_result_t::def_t` -- opt/ssa_linear_analysis.hpp ( NESTED ; the leaner face ; the f9d5415 definition comments superseded by THE NAMING ROUND -- ddd0f9f / 72e4543 / 1ec68b6 / 454d617 / 30b5e76 / f9e0b01 / 76e3459 / 3e37ccb / c15129c / dfa148f + the chat ask : the names r the definitions , the comments retired )
- summary: one 64-bit word per def -- `( target << 3 ) | op --` the single-var linear analysis state , the ONE uintlen_t member ` packed_target_op_ ` . THE LADDER : the op codes ARE the ladder -- impure_or_constlike ( 0 ) < args_only_added < args_mult_by_consts < linear_transformation < value_alias < select_merge < mul_by_nonconst ( the alias polynomial_op -- the multiple-names ask , 1ec68b6 ) < general_pure_function ( 7 ) -- join_op = the code max with the TWO LUB-PAIR LIFTS : add|mult answers linear ( NOT the max -- a value that is both an add and a mult IS the linear-transformation class ) and polynomial|select answers general_pure_function , + THE ALIAS RULE ( the 20th ruling : the alias joins into EVERY class -- the alias-as-lower case answers the other element , join ( alias , select ) = select , a copy of a select IS the select ) . the factories + predicates carry the definitions ( the ddd0f9f ask : the names state them ) : make_impure ( target 0 = the root ) , make_const ( any other valid target = the interned index ) , make_dependent_const ( the invalid target ) , make_args_only_added ( sum ( values ) + g ) , make_args_mult_by_consts ( product * f ) , make_linear_transformation ( sum ( values * f ) + g , the add|mult LUB ) , make_value_alias ( the identity , the alias joins into every class -- the 20th ruling : join ( alias , select ) = select , the copy-is-a-phi spelling ) , make_select_merge ( the phi seat , absorbs the lower ladder ) , make_polynomial ( the mul by non-const , x*x ) , make_general_pure_function ( the rest ) . THE CLASS-FAMILY PREDICATES ( the author 's re-landed equivalent_class form , restored VERBATIM per the 18th ruling -- the static removed , the const added on the helper -- + the 19th-round chat ruling paid inside is_in_class ALONE ) : every predicate returns is_in_class ( op_class ) -- the SUBCLASS spelling ( the flip : join_op ( op_class , op ( ) ) == op_class , the class ABSORBS the def 's word -- the def is a member of the class or a subclass of it ) + THE UNPREDICTABLE RULE ( an ACTUAL impure OR an uninit answers the base case alone : is_unpredictable ( ) ? impure_or_constlike_op == op_ : the flipped join -- the constlike bottom plays the CONST role into the join ( const = the subclass of every family , the 1a7b88f musing ) and an actual impure riding that role would read as a member of every family , the silent wrong answer -- the author 's 19th-round words : flip join_op ( op_ , op ( ) ) == op_ , and if impre only return the base case ; the 20th-round words : yea uninit is base case i gess -- the uninit joins the impure on the early return , the alias-flag lattice answers r retired ) -- while the equivalent ( ) assert checks the agreement with the enumerated spelling ( the subclass argument || op_class == op ( ) ) : is_additive = equivalent_class ( is_triviallike ( ) , args_only_added ) , is_multiplicative = equivalent_class ( is_triviallike ( ) , args_mult_by_consts ) , is_phi = equivalent_class ( is_triviallike ( ) , select_merge ) , is_affine = equivalent_class ( is_additive ( ) || is_multiplicative ( ) , linear_transformation ) , is_polynomial = equivalent_class ( is_affine ( ) , polynomial ) , is_pure_function = equivalent_class ( is_polynomial ( ) || is_phi ( ) , general_pure_function ) . THE RECORDED MATRIX ( the 11-seat sweep , the la_standalone runtime record -- the expectations r CHECKED now , not just printed ) : the returns read const / dependent-const 1111 ( + phi + pure -- the const-is-a-subclass musing ) , impure 0000 ( the base case alone -- the 19th ruling 's fix ) , add 1011 ( + pure -- the 21st session 's CORRECTION : the general-pure-function class is the family ladder 's TOP , every member + subclass answers pure , la_standalone 's printed phi|pure column reads 01 on this seat ) , mult 0111 ( + pure ) , linear 0011 ( + pure ) , poly 0001 ( + pure ) , pure 0000 ( + pure ) , phi 0000 ( + phi + pure ) , uninit 0000 ( the base case alone -- the 20th ruling , the alias-flag lattice answers retired ) , alias 1111 ( + phi + pure -- the copy-is-a-phi spelling , join ( alias , select ) = select ) -- and the certificates HOLD on ALL ELEVEN seats ( all six each -- the 19th round 's two firing seats r CLOSED by the 20th ruling ) . THE TRANSITIVE CALL CLOSURE : the subclass arguments r CALL expressions ( is_affine calls is_additive + is_multiplicative , is_polynomial calls is_affine , is_pure_function calls is_polynomial + is_phi ) , so a firing LOWER certificate makes every higher predicate un-callable in constant evaluation -- the consteval-callable pairs : ALL ELEVEN seats ( all six -- the two firing seats r closed by the ruling ) ; at runtime in the release build the asserts r no-ops + every predicate answers is_in_class on every seat . The 18th round 's absorb-direction record ( the returns const / impure / dependent-const / uninit / alias 0000 , add 1000 , mult 0100 , linear 1110 , poly 1111 + the certificates firing on 9 of the 11 ) is RETIRED by this ruling . is_unreducible_or_alias = the fixpoint 's dead-class early-out . the is_foldable seat : anything but the impure word carries a followable target ( the phi fold-through -- the alias of a phi IS the phi 's value ) .
- the fold ( per def ) : the word 's own target anchors to the idom ( the most rooted def on the def 's impure paths -- the self idom = the multi-impure junction , the targetless word with the own op ) ; the non-visited trio ( the const keeps , the uninit keeps , the live word folds to the dependent const ) ; the constlike-with-impure-dependence answers the UNINIT word ( the b3d4068 ruling : " a const CAN and SHOULD be uninitilized if it depends on impure , otherwise its unchanged " -- the terminal word , the old copy ( idom ) resolution chain retired ) and the uninit NEVER changes ( the 2cf5662 ruling : " an uninit shall also not change , similar to how impure shall not change " -- the guard rides right after the impure guard ) ; the copy 1-arg structural contract rides its drafted seat with the VISITED conjunct ( the 0-arg / many-arg VISITED copy word is the uninit word , the non-visited copy folds the dependent const ) ; the copy-target extension walks the single-arg alias chains ALL THE WAY to the first non-copy def ( the op never adopted , the arity break = the uninit word , the degenerate impure-free loop = the constlike fold ) ; the arg scan : the self arg + the TARGET arg ( the parameter -- its own class never rides the dependent 's op ) + the unreducible args + the ALIAS words ( the copy-stops ) all skip .
- verified: s101 's vocabulary round ( the 21st session , the author 's " write a fuzz test for EVERY function in linear analisys " ask ) : the def_t faces swept SYSTEMATICALLY -- all 64 join pairs + all 512 join triples ( the ruled join table + commutativity + idempotence + associativity , the join ( alias , select ) = select pin + the const-beats-copy pair pin ) , the eleven factories vs their recorded ( target , op ) spellings ( the parameterless defaults intern the invalid target , the default word IS the impure ) , the word sweep ( every op code x the four target shapes -- the invalid / the zero / the small interned / the wide ) : the packing + the getters + the setters + the fifteen word-class predicates vs the target-field semantics + the six family predicates vs the recorded 11-seat matrix + the unpredictable override ( the impure + the uninit answer the base case alone ) + the is_in_class sweep vs the join-table oracle + the equivalent_class agreement mirrored at runtime ( the release build no-ops the assert -- the fuzz carries the check itself ) .
- complexity: O(1) per face -- the whole state is the one word ; the fold is O( argc ) .

#### `def_linear_analysis_result_t` + `make(...)` + `update_opeartion_egare()` + `update_opeartion_egare_df()` + `update_opeartion_egare_sweep()` -- opt/ssa_linear_analysis.hpp ( the new-design round + the 7dd2a10 round + the 932fa29 round + the b6b9715 round + THE PRUNE ROUND : the full-subgraph model , the eager walk + the inverse-frontier band DP + the level-descending arrival sweep -- THE KEPT TRIO , the fixpoint/memo/loop/dp/levels/hld/lift faces retired by the author chat ask + the 580b4a3 + 83e3b89 rider clarifications ) -- def_t NESTED , the header is the struct ALONE
- summary: the whole model in ONE struct -- the args CSR + the dependants CSR + the SCC canon analysis ON THE DEPENDENCIES ( dependancy_scc_analysis -- the canon row emission is reverse-topological OF ITS OWN GRAPH , so the deps-graph rows come out PROVIDERS-FIRST natively and the driver walks them DIRECT -- no reverse , no condensation DFS , no scc stack ) + the in-SCC dependants CSR ( the views pipeline : the dataflow edge rows streamed through transform+filter+transform into make_basic_forest -- the direct build , row [ d ] = the in-SCC dependants of d ) + ONE 4n dominance arena ( idoms | interval-begin | interval-end | depth ) + the dominator forest + the words + the non-const count . the dominator call rides the USAGES forest with the entry set = the impure seeds ONLY ( the FILTER-VIEW form ) . THE MAKE ( ) PIPELINE : update_dominance_scc_analysis ( the idoms / intervals / depth / the SCC canon + the in-SCC dependants ) , then THE PRE-PASS update_all_copy_targets ( ) , then update_opeartion_fixpoint ( ) -- the targets are STRUCTURAL , they are computed ONCE up front , the fixpoint joins OPS ONLY . make_eager ( ) is the TWIN FACE ( the same pipeline , update_opeartion_egare ( ) in the make ( ) seat ) -- the criterion contract ( the chat ask : " your criteria should be that eger and fixpoint r the same " -- the eager pipeline must land the identical words , pinned by the s101 seat + the every-draw invariant ) . THE PRE-PASS 's THREE LOOPS : ( 1 ) the fold -- every word runs get_updated_target ( the idom anchor , the non-visited trio , the constlike 's uninit answer , the uninit terminal , the copy 1-arg contract on the fold 's result ) and the non-constlike words are counted into total_nonconst_count ( the fixpoint 's asserts ' sanity seat ) ; ( 2 ) THE COMPRESSION -- find_root_cpy_def per def : the chain lambda steps while the word AND its target word are initialized copies ( the idom ancestry -- a forest , so the walk terminates , no cycle guard needed ) , the walk 's end is the chain 's tail copy , the ROOT = the tail 's target ( the first NON-COPY above the chain ) , the second walk re-points every stepped-over copy DIRECTLY at the root ( copy ( copy ( t ) ) -> copy ( t ) with t non-copy -- the author 's ruling ) ; ( 3 ) THE ALIAS LEVEL -- get_aliased_target per def : the LIVE non-copy words whose target is a copy re-point through it ( the copy 's own target is already the non-copy root from the compression -- ONE level closes every chain ) ; the unreducible words keep their own targets ( the CONST word 's target is an INTERNED index , not a node -- the guard is load-bearing , the unguarded read is an OOB into the words ) ; the copies keep their targets ( the compression already resolved them ) ; the loop 's asserts pin the end state -- after the third pass NO target is a copy . THE FIXPOINT ( THE 7dd2a10 ROUND : the local-join seat RETIRED -- get_updated_operation_args , the layered words , the words-exclude-their-own-target shape ) : the ops join alone -- the driver 's per-def rule is THE WALK ITSELF ( get_updated_operation_eagar with the shared span-6 buffer ) , the SCC-heap sweep + the ( update-count , depth ) priorities stay verbatim -- both faces r the SAME subgraph walk under two drivers ( the SCC-heap order vs the index order ) . THE EAGER ( update_opeartion_egare -- returns the change count ) : the basic_once_worklist_t walk ( the zero-in zero-out contract ) is TRANSITIVE -- the descent reads the POPPED node 's row -- the FULL-SUBGRAPH closure ( the 7dd2a10 definition : the walk goes THROUGH the intermediate nodes ' targets -- they r the subgraph 's members , only the ROOT 's own target is excluded -- the parameter reasoning , tar = sin ( x ) ; y = tar * 7 ; y is mul in tar ) + the author 's own diving_min DEPTH FLOOR + the unreducible barriers -- the walk computes the STATIC subgraph join in ONE sweep per def ( W ( d ) = join ( seed ( d ) . op , seed ( v ) . op : v in the bounded closure ) -- the order-independent words , the mid-sweep twins can not happen ) , the cycles included . the copies are NOT exotic in the traversal ( they r a node , they are followed through the args rows like every node -- the ONLY special thing : the join never runs for them ) . THE LOOP-NESTED MEMO DRIVER ( update_opeartion_egare_loop + the make_eager_loop ( ) twin -- the 8158026 ask : the LOOP-like dominance-driven reachability-driven variable analysis matching the eager 's walks in lower complexity ) : the memo walk ( get_updated_operation_eagar_memo verbatim -- the same-target cut , the 111c931 ruling ) driven by the DOMINATOR-FOREST POST-ORDER -- the pre-order DFS over the dominator forest ( the explicit stack , the arena 's scratch sections ) reversed = the CHILDREN-BEFORE-PARENTS order , the innermost families ( the inner loops , the deeper floors ) resolved first , the outer walks then meet the inner families ' final words -- the author 's 2e4ef5b prescription ( the target->users inverse IS the dominator tree , the memo marks scheduled by the tree order ) . the walk 's order-independence ( the cut fires at any processed same-target node the walk pops -- the cut 's exactness reads the floor alone , the un-cut paths descend fully , the induction lands the static words whatever the schedule ) makes the tree order a pure savings seat : the probe 299999 draws / 0 divergences on the seed-state sweep + the hop counts -- the 64-def target-shared chain 1953 eager hops vs 62 ( the quadratic prefix walks made linear -- the cuts join the earlier family members ' final words instead of re-descending ) . THE I0-JUMP DP ( update_opeartion_egare_dp + the make_eager_dp ( ) twin -- the 0ff765c ask : " lets say that I0 is the immidiate dominator of def d0 , in the treversal with IN as our floor , if we reach d0 for our join operation , here are 2 cases , I0==IN : join d0 and dont search its deps . IN dominates I0 , we join d0 , then enqueue I0 instead of d0's deps " ) : the walk get_updated_operation_eagar_dp reads the reached node 's CURRENT word as the subtask answer -- the SCC-ORDERED driver ( the canon rows providers-first , the fixpoint driver 's own order ) computes the words so the popped word already joins its whole closure below ITS OWN floor ; the I0==IN cut is the same-floor subsumption ( the 111c931 geometry , the idom spelling -- a 1-arg copy 's idom IS its arg , so the rule descends through the copies exactly like the plain walk ) , the IN-dominates-I0 enqueue is the 9d1c479 band made walkable ( the closure between the floors rides the idom chain , each chain node 's word joining its own cone below its own idom , the chain strictly inside IN 's subtree so the floor holds and the walk stops at IN ) , the off-branch reached nodes keep the plain descent . the intra-SCC members mutually depend -- the bounded inner repetition is the small fixpoint ( the levels face 's own valve shape ) . THE ORDER IS LOAD-BEARING ( the A/B : the reverse SCC sweep + the same jump diverges 13418-in-299999 -- the stale cross-SCC cuts join words that never re-fire -- the probe 's rev ledger seat ) ; the virtual-root floor of the ask 's second half is the unreducible-anchor degenerate ( the live words always carry real targets , the scc order IS the linear sweep there ) . THE INVERSE-FRONTIER BAND DP ( update_opeartion_egare_df + the make_eager_df ( ) twin -- the 932fa29 definition : join ( Def ) = is_unreducible ? empty-set : join ( dominance-frontier ( def ) ... ) U def.op ) : the frontier INTO the def -- the idom-chain segments climbing from each arg up to ( excluding ) the word-target ( the floor , the collapsed copy-chain end ) -- the walk 's subgraph join re-expressed as the join over the frontier members ' OWN final words ( the scc-ordered sweep reads them final -- the same canon rows providers-first the fixpoint + the dp faces ride ) . the climb CUT at the unreducible runners ( the eager descent-cut mirrored -- the band through an unreducible node is dead , else the live-idom const-arg leaks its dominators ' ops , the pinned s101 seat ) . the cyclic DF'ers live inside the deps SCCs -- the intra-scc bounded repetition closes them all-around ( join ( DF-SCC ) = join ( SCC-members ) , the three-cycle pinned seat ) . NO forest , NO worklist , NO scratch sections : the bands climb the idom chains on the fly ( the per-def cost O ( args x the chain-distance-to-floor ) , the 64-chain lands the linear class -- 1953 eager hops vs 62 climbs ) . the floor geometry carries the exactness : the word-target dominates every arg ( the idom theorem ) , so the band members sit strictly below the floor automatically and every arg 's chain reaches the stop exactly ; the arg == the word-target = the empty band ( the parameter rule automatic ) , the segment between the idom and the collapsed target = all copies ( the absorbing joins , the copy transparency ) . THE LEVEL-DESCENDING ARRIVAL SWEEP ( update_opeartion_egare_sweep + the make_eager_sweep ( ) twin -- the b6b9715 rider 's own idea , the recovered-log derivation riding SESSION_SUMMARY.md , the 27af5b9 ask ) : " time " L runs from the max depth down to 0 , the live region at time L is { v : depth ( v ) > L } ( the walk 's diving floor -- the region only grows as L drops ) , the depth- ( L+1 ) class ARRIVES at time L ( the mask seeded with the own op-label | the or of the already-arrived args ' masks , the intra-class revival rides the drain ) , every bit-gain RELAXES into the ARRIVED users over the dependants CSR ( the 8-bit presence masks only grow -- each ( node , label ) pair flips once ) , and the QUERIES of the defs whose word-floor sits at L ( the target 's depth -- the idom seat , 0 for the targetless words ) read presence = the own op-label | the or of the args ' current masks and fold the labels through join_op -- every live arg sits strictly deeper than the floor so the ARRIVAL DISCIPLINE IS the walk 's depth filter , and the target + the barriers + the not-yet-arrived all read as the empty mask . the barriers never arrive ( the mask stays 0 , the paths block exactly like the walk 's unreducible cut ) , the copies arrive + flow ( the identity label joins nothing ) but never query . the +1 bucket encoding rides the arena 's scratch sections ( the arrivals bucketed by depth-1 , the queries by the word-floor , the 9-slot fifo for the <= 9N pushes -- one arrival push + <= 8 label-gain pushes per node ) .
- the fixpoint sweep : the DIRECT canon-row walk over the deps-graph analysis ( the providers-first linear extension -- one pass , no condensation DFS , no global stability loop , no scc stack ) + the ( update-count , depth ) heap inside each SCC + the WAKE-ON-CHANGE ( the stable pop is free , the changed def wakes itself and its in-SCC dependants -- the re-entry ) . the cross-SCC propagation rides the providers-first row order alone .
- complexity: the build O ( N log N + E ) ( the dominators + the SCC ) , the sweep one row pass + the in-SCC worklist ( the monotone word classes bound the pops -- no trip budget , the ladder climbs one way and the target settles once ) , the eager ONE sweep over the defs with the once-marks inside each walk ( O ( sum of the closure sizes ) -- the shared subgraphs re-walked per sibling ) , THE MEMO FACE update_opeartion_egare_memo ( the cut at the processed same-target nodes -- the re-descents skipped , the per-family closures joined once ) , THE LOOP FACE update_opeartion_egare_loop ( the memo walk + the dominator-forest post-order schedule : O ( N + E ) for the tree pass + the cut-bound walk work -- the target-shared families walk ONCE per member-cut , the chain/star families linear ( the measured 1953-vs-62 ) , the adversarial bound the levels face 's class O ( live-levels x ( V + E ) ) -- the different-target re-descents stay un-cut , the tree-depth-balanced workloads the O ( N log N ) goal , the degenerate deep-tree ties ) , THE LEVELS FACE update_opeartion_egare_levels O ( live-levels x ( V + E ) ) -- the fixed floor per level makes the subgraph join decompose ( J ( k , v ) = join ( seed ( v ) , J ( k , a ) : a in args ( v ) , non-barrier , depth ( a ) > k ) , W ( d ) = J at d 's own level ) , the sibling families share the level words -- the win on the broad shapes , the tie on the deep chains , THE DP FACE update_opeartion_egare_dp ( the scc-ordered driver + the I0-jump walk : the per-def walk O ( args + idom-chain-to-IN ) -- the chain bounded by the dominator-tree depth , the tree-depth-balanced workloads the O ( N log N ) shape , the 64-chain 1953-vs-62 the same linear class ; the intra-SCC repetition the small fixpoint cost ; the honest random-pool note -- the chains + the repetition ADD ~29% hops over the eager on the small shallow draws ( 948508 vs 1221279 ) , the win is the family/target-shared shapes ) , THE SWEEP FACE update_opeartion_egare_sweep O ( 8 * ( N + E ) ) -- the bit-event bound ( each lattice label enters each node 's mask once = 8N events , every relaxation rides the dependants row = <= 8E edge touches , the arrival inits scan the args rows = E ) -- LINEAR , the constant = the lattice size , vs the eager 's Theta ( N^2 ) closure re-walks ; THE OPTIMALITY STATEMENT ( the honest scope ) : the BCJ problem ( the bounded-closure join this header computes ) is Omega ( N + E ) ( must read the input , must output N words ) , so the sweep face is optimal UP TO the lattice constant 8 -- and NO unconditional super-linear lower bound beyond Omega ( N + E ) is claimed for the general problem ( the claim covers the walk 's depth-filter semantics , all the pinned seats + the fuzz differential ) , the space 4N + the forests + the RAII scratch ( the counts+flags , the heap , the walk buffer / the level words at the scratch sections ) .
- strengths: the ladder ( one order answers every join , branchless-able by construction , the traversal order irrelevant -- the eager needs no order discipline ) ; the terminal word rules ( the impure / the uninit never change , the const-with-impure-dependence answers the uninit -- the words tell one story , the pinned seats pin every step ) ; the eager == fixpoint criterion ( the 7dd2a10 round : STRUCTURAL -- both faces r the same subgraph walk , the static words r order-independent , the two drivers land them identically -- the pinned three-cycle seat + the every-draw invariant + the 300k-draw standalone probe ) ; the arena discipline ( the 4n vector + the RAII resize for the scratch sections -- resize value-initializes the appended section , the once-worklist 's zero-in contract rides it ) ; the brute-force differential ( s101 : the in-place oracle over the independent CHK idoms + the eager no-op + the monotonicity + the stability invariants ) ; the levels face ( the sub-quadratic differential -- make_eager_levels lands the identical words , the every-draw invariant + the no-op seat ) ; the memoized walk ( the 111c931 ruling verbatim -- the same-target processed node 's word subsumes the descent , the cut skips the re-descent , the shared closures join once per target family -- make_eager_memo lands the identical words too , the every-draw invariant + the no-op seat ) ; the loop-nested driver ( the 8158026 ask -- the dominator-forest post-order schedule + the same cuts : make_eager_loop lands the identical words , the every-draw s101-eager-loop-same + the no-op seat + the probe 's hop-count win on the target-shared families ) ; the I0-jump DP ( the 0ff765c ask -- the scc-ordered driver + the idom cut + the idom enqueue : make_eager_dp lands the identical words , the every-draw s101-eager-dp-same + the no-op seat + the probe 's 64-chain 1953-vs-62 -- the SCC order load-bearing , the reverse-sweep A/B diverges 13418-in-299999 ) ; the inverse-frontier band DP ( the 932fa29 definition -- the on-the-fly idom-chain bands + the unreducible cut + the same scc sweep : make_eager_df lands the identical words , the every-draw s101-eager-df-same + the no-op seat + the pinned unreducible-arg-band-cut seat + the probe 's 64-chain 1953-vs-62 with NO buffer and NO stored frontiers at all ) ; the arrival sweep ( the b6b9715 rider 's own idea -- the level-descending presence-mask sweep : make_eager_sweep lands the identical words , the every-draw s101-eager-sweep-same + the no-op seat + the standalone gate 's 11 pinned arenas + the 12000-check LCG differential vs the faithful-pipeline oracle + the perf bills -- the staircase S_m eager hops 72/272/1056/4160 vs the sweep events 61/125/253/509 , the ratio 1.2x .. 8.2x growing past the quadratic-vs-linear crossover ; the S_8192 wall-clock 388.8 ms vs 2.8 ms ( x139.9 ) ; the honest shallow note -- the 1000-draw pool mean 5.6 eager hops vs 14.3 sweep events + the 10-def world x20000 36.9 vs 40.1 ms , the sweep 's arena constant loses on the tiny draws , the win is the deep/shape families ) .
#### `def_linear_analysis_result_t` + `make(...)` + `update_opeartion_egare()` + `update_opeartion_egare_df()` + `update_opeartion_egare_sweep()` -- opt/ssa_linear_analysis.hpp ( the new-design round + the 7dd2a10 round + the 932fa29 round + the comp_C promotion round + THE PRUNE ROUND : the full-subgraph model , both faces one walk + the inverse-frontier band DP + the level-descending arrival sweep -- THE KEPT TRIO after the prune , the binary-lifting band DP retired with the levels/memo/loop/dp/hld faces ) -- def_t NESTED , the header is the struct ALONE
- summary: the whole model in ONE struct -- the args CSR + the dependants CSR + the SCC canon analysis ON THE DEPENDENCIES ( dependancy_scc_analysis -- the canon row emission is reverse-topological OF ITS OWN GRAPH , so the deps-graph rows come out PROVIDERS-FIRST natively and the driver walks them DIRECT -- no reverse , no condensation DFS , no scc stack ) + the in-SCC dependants CSR ( the views pipeline : the dataflow edge rows streamed through transform+filter+transform into make_basic_forest -- the direct build , row [ d ] = the in-SCC dependants of d ) + ONE 4n dominance arena ( idoms | interval-begin | interval-end | depth ) + the dominator forest + the words + the non-const count . the dominator call rides the USAGES forest with the entry set = the impure seeds ONLY ( the FILTER-VIEW form ) . THE MAKE ( ) PIPELINE : update_dominance_scc_analysis ( the idoms / intervals / depth / the SCC canon + the in-SCC dependants ) , then THE PRE-PASS update_all_copy_targets ( ) , then update_opeartion_fixpoint ( ) -- the targets are STRUCTURAL , they are computed ONCE up front , the fixpoint joins OPS ONLY . make_eager ( ) is the TWIN FACE ( the same pipeline , update_opeartion_egare ( ) in the make ( ) seat ) -- the criterion contract ( the chat ask : " your criteria should be that eger and fixpoint r the same " -- the eager pipeline must land the identical words , pinned by the s101 seat + the every-draw invariant ) . THE PRE-PASS 's THREE LOOPS : ( 1 ) the fold -- every word runs get_updated_target ( the idom anchor , the non-visited trio , the constlike 's uninit answer , the uninit terminal , the copy 1-arg contract on the fold 's result ) and the non-constlike words are counted into total_nonconst_count ( the fixpoint 's asserts ' sanity seat ) ; ( 2 ) THE COMPRESSION -- find_root_cpy_def per def : the chain lambda steps while the word AND its target word are initialized copies ( the idom ancestry -- a forest , so the walk terminates , no cycle guard needed ) , the walk 's end is the chain 's tail copy , the ROOT = the tail 's target ( the first NON-COPY above the chain ) , the second walk re-points every stepped-over copy DIRECTLY at the root ( copy ( copy ( t ) ) -> copy ( t ) with t non-copy -- the author 's ruling ) ; ( 3 ) THE ALIAS LEVEL -- get_aliased_target per def : the LIVE non-copy words whose target is a copy re-point through it ( the copy 's own target is already the non-copy root from the compression -- ONE level closes every chain ) ; the unreducible words keep their own targets ( the CONST word 's target is an INTERNED index , not a node -- the guard is load-bearing , the unguarded read is an OOB into the words ) ; the copies keep their targets ( the compression already resolved them ) ; the loop 's asserts pin the end state -- after the third pass NO target is a copy . THE FIXPOINT ( THE 7dd2a10 ROUND : the local-join seat RETIRED -- get_updated_operation_args , the layered words , the words-exclude-their-own-target shape ) : the ops join alone -- the driver 's per-def rule is THE WALK ITSELF ( get_updated_operation_eagar with the shared span-6 buffer ) , the SCC-heap sweep + the ( update-count , depth ) priorities stay verbatim -- both faces r the SAME subgraph walk under two drivers ( the SCC-heap order vs the index order ) . THE EAGER ( update_opeartion_egare -- returns the change count ) : the basic_once_worklist_t walk ( the zero-in zero-out contract ) is TRANSITIVE -- the descent reads the POPPED node 's row -- the FULL-SUBGRAPH closure ( the 7dd2a10 definition : the walk goes THROUGH the intermediate nodes ' targets -- they r the subgraph 's members , only the ROOT 's own target is excluded -- the parameter reasoning , tar = sin ( x ) ; y = tar * 7 ; y is mul in tar ) + the author 's own diving_min DEPTH FLOOR + the unreducible barriers -- the walk computes the STATIC subgraph join in ONE sweep per def ( W ( d ) = join ( seed ( d ) . op , seed ( v ) . op : v in the bounded closure ) -- the order-independent words , the mid-sweep twins can not happen ) , the cycles included . the copies are NOT exotic in the traversal ( they r a node , they are followed through the args rows like every node -- the ONLY special thing : the join never runs for them ) . THE LOOP-NESTED MEMO DRIVER ( update_opeartion_egare_loop + the make_eager_loop ( ) twin -- the 8158026 ask : the LOOP-like dominance-driven reachability-driven variable analysis matching the eager 's walks in lower complexity ) : the memo walk ( get_updated_operation_eagar_memo verbatim -- the same-target cut , the 111c931 ruling ) driven by the DOMINATOR-FOREST POST-ORDER -- the pre-order DFS over the dominator forest ( the explicit stack , the arena 's scratch sections ) reversed = the CHILDREN-BEFORE-PARENTS order , the innermost families ( the inner loops , the deeper floors ) resolved first , the outer walks then meet the inner families ' final words -- the author 's 2e4ef5b prescription ( the target->users inverse IS the dominator tree , the memo marks scheduled by the tree order ) . the walk 's order-independence ( the cut fires at any processed same-target node the walk pops -- the cut 's exactness reads the floor alone , the un-cut paths descend fully , the induction lands the static words whatever the schedule ) makes the tree order a pure savings seat : the probe 299999 draws / 0 divergences on the seed-state sweep + the hop counts -- the 64-def target-shared chain 1953 eager hops vs 62 ( the quadratic prefix walks made linear -- the cuts join the earlier family members ' final words instead of re-descending ) . THE I0-JUMP DP ( update_opeartion_egare_dp + the make_eager_dp ( ) twin -- the 0ff765c ask : " lets say that I0 is the immidiate dominator of def d0 , in the treversal with IN as our floor , if we reach d0 for our join operation , here are 2 cases , I0==IN : join d0 and dont search its deps . IN dominates I0 , we join d0 , then enqueue I0 instead of d0's deps " ) : the walk get_updated_operation_eagar_dp reads the reached node 's CURRENT word as the subtask answer -- the SCC-ORDERED driver ( the canon rows providers-first , the fixpoint driver 's own order ) computes the words so the popped word already joins its whole closure below ITS OWN floor ; the I0==IN cut is the same-floor subsumption ( the 111c931 geometry , the idom spelling -- a 1-arg copy 's idom IS its arg , so the rule descends through the copies exactly like the plain walk ) , the IN-dominates-I0 enqueue is the 9d1c479 band made walkable ( the closure between the floors rides the idom chain , each chain node 's word joining its own cone below its own idom , the chain strictly inside IN 's subtree so the floor holds and the walk stops at IN ) , the off-branch reached nodes keep the plain descent . the intra-SCC members mutually depend -- the bounded inner repetition is the small fixpoint ( the levels face 's own valve shape ) . THE ORDER IS LOAD-BEARING ( the A/B : the reverse SCC sweep + the same jump diverges 13418-in-299999 -- the stale cross-SCC cuts join words that never re-fire -- the probe 's rev ledger seat ) ; the virtual-root floor of the ask 's second half is the unreducible-anchor degenerate ( the live words always carry real targets , the scc order IS the linear sweep there ) . THE INVERSE-FRONTIER BAND DP ( update_opeartion_egare_df + the make_eager_df ( ) twin -- the 932fa29 definition : join ( Def ) = is_unreducible ? empty-set : join ( dominance-frontier ( def ) ... ) U def.op ) : the frontier INTO the def -- the idom-chain segments climbing from each arg up to ( excluding ) the word-target ( the floor , the collapsed copy-chain end ) -- the walk 's subgraph join re-expressed as the join over the frontier members ' OWN final words ( the scc-ordered sweep reads them final -- the same canon rows providers-first the fixpoint + the dp faces ride ) . the climb CUT at the unreducible runners ( the eager descent-cut mirrored -- the band through an unreducible node is dead , else the live-idom const-arg leaks its dominators ' ops , the pinned s101 seat ) . the cyclic DF'ers live inside the deps SCCs -- the intra-scc bounded repetition closes them all-around ( join ( DF-SCC ) = join ( SCC-members ) , the three-cycle pinned seat ) . NO forest , NO worklist , NO scratch sections : the bands climb the idom chains on the fly ( the per-def cost O ( args x the chain-distance-to-floor ) , the 64-chain lands the linear class -- 1953 eager hops vs 62 climbs ) . the floor geometry carries the exactness : the word-target dominates every arg ( the idom theorem ) , so the band members sit strictly below the floor automatically and every arg 's chain reaches the stop exactly ; the arg == the word-target = the empty band ( the parameter rule automatic ) , the segment between the idom and the collapsed target = all copies ( the absorbing joins , the copy transparency ) . THE BINARY-LIFTING BAND DP ( update_opeartion_egare_lift + the make_eager_lift ( ) twin -- the comp_C promotion , the member-face ask : " implement all the preposed optimal algos as member functions like eger one " -- the hoprace game face promoted ) : the df band climb made LOGARITHMIC -- up[ k ] the idom-ancestor jumps ( the roots + the unvisited self-loop , built ONCE , structural ) , seg[ k ] the 2^k-word window joins over the live words , the DEAD-WINDOW SENTINEL ( 8 , outside the 3-bit op codes ) marking every window holding an unreducible ( the eager walk 's descent-cut mirrored on the climb ) . THE QUERY ( get_updated_operation_eagar_lift ) : the greedy first-bad landing walks the 2^k windows up from the arg while they r clean -- the landed node is the first unreducible up the chain ( the cut depth = its depth + 1 , the landed unreducible itself unjoined ) or the clean self-idom root ( the band top , joined ) ; the word-target floor ( the stop dominates the arg : the floor 's depth + 1 ) ; the def hole ( the def sits mid-band , the depths below + above split into two runs ) ; the power-of-two windows tile each run -- O ( log band ) joins a band . THE DRIVER : the levels valve 's global pass shape ( the bounded repetition , the words climb one way -- the no-change pass reads fresh tables == the final words == the unique fixpoint ) , the segments re-read the live words EVERY pass ( the per-pass rebuild honesty : the words move between the passes , the stale-in-pass joins stay under the true fixpoint -- the join-closure ) , the ancestors once per sweep .
- the fixpoint sweep : the DIRECT canon-row walk over the deps-graph analysis ( the providers-first linear extension -- one pass , no condensation DFS , no global stability loop , no scc stack ) + the ( update-count , depth ) heap inside each SCC + the WAKE-ON-CHANGE ( the stable pop is free , the changed def wakes itself and its in-SCC dependants -- the re-entry ) . the cross-SCC propagation rides the providers-first row order alone .
- complexity: the build O ( N log N + E ) ( the dominators + the SCC ) , the sweep one row pass + the in-SCC worklist ( the monotone word classes bound the pops -- no trip budget , the ladder climbs one way and the target settles once ) , the eager ONE sweep over the defs with the once-marks inside each walk ( O ( sum of the closure sizes ) -- the shared subgraphs re-walked per sibling ) , THE MEMO FACE update_opeartion_egare_memo ( the cut at the processed same-target nodes -- the re-descents skipped , the per-family closures joined once ) , THE LOOP FACE update_opeartion_egare_loop ( the memo walk + the dominator-forest post-order schedule : O ( N + E ) for the tree pass + the cut-bound walk work -- the target-shared families walk ONCE per member-cut , the chain/star families linear ( the measured 1953-vs-62 ) , the adversarial bound the levels face 's class O ( live-levels x ( V + E ) ) -- the different-target re-descents stay un-cut , the tree-depth-balanced workloads the O ( N log N ) goal , the degenerate deep-tree ties ) , THE LEVELS FACE update_opeartion_egare_levels O ( live-levels x ( V + E ) ) -- the fixed floor per level makes the subgraph join decompose ( J ( k , v ) = join ( seed ( v ) , J ( k , a ) : a in args ( v ) , non-barrier , depth ( a ) > k ) , W ( d ) = J at d 's own level ) , the sibling families share the level words -- the win on the broad shapes , the tie on the deep chains , THE DP FACE update_opeartion_egare_dp ( the scc-ordered driver + the I0-jump walk : the per-def walk O ( args + idom-chain-to-IN ) -- the chain bounded by the dominator-tree depth , the tree-depth-balanced workloads the O ( N log N ) shape , the 64-chain 1953-vs-62 the same linear class ; the intra-SCC repetition the small fixpoint cost ; the honest random-pool note -- the chains + the repetition ADD ~29% hops over the eager on the small shallow draws ( 948508 vs 1221279 ) , the win is the family/target-shared shapes ), THE LIFT FACE update_opeartion_egare_lift ( the binary-lifting tables : the O ( N log N ) per-pass segment toll -- 2N log N window fills -- + O ( log band ) joins per arg + the bounded-repetition passes ; the df-staircase family ( the spine + the depth-i leapers , the word-target the shallow d1 , the deep arg i links down -- the band = the whole stretch ) measures m=128 : 8001 eager-df climbs vs 441 lift jumps ( + the 4572-fill toll , the m^2 vs the m log m -- the wall-clock lift 0ms vs df 2ms vs eager 6ms at m=1024 ) ; the flat-chain family ties ( every idom-chain a single link , every band one hop , 232 vs 232 -- the honest flat seat , the toll stands unpaid ) ; the random pool 8435 climbs vs 6495 jumps over 3000 draws ( the lift wins the hops , pays the toll -- the honest average case ) ) , the space 4N + the forests + the RAII scratch ( the counts+flags , the heap , the walk buffer / the level words at the scratch sections ) .
- strengths: the ladder ( one order answers every join , branchless-able by construction , the traversal order irrelevant -- the eager needs no order discipline ) ; the terminal word rules ( the impure / the uninit never change , the const-with-impure-dependence answers the uninit -- the words tell one story , the pinned seats pin every step ) ; the eager == fixpoint criterion ( the 7dd2a10 round : STRUCTURAL -- both faces r the same subgraph walk , the static words r order-independent , the two drivers land them identically -- the pinned three-cycle seat + the every-draw invariant + the 300k-draw standalone probe ) ; the arena discipline ( the 4n vector + the RAII resize for the scratch sections -- resize value-initializes the appended section , the once-worklist 's zero-in contract rides it ) ; the brute-force differential ( s101 : the in-place oracle over the independent CHK idoms + the eager no-op + the monotonicity + the stability invariants ) ; the levels face ( the sub-quadratic differential -- make_eager_levels lands the identical words , the every-draw invariant + the no-op seat ) ; the memoized walk ( the 111c931 ruling verbatim -- the same-target processed node 's word subsumes the descent , the cut skips the re-descent , the shared closures join once per target family -- make_eager_memo lands the identical words too , the every-draw invariant + the no-op seat ) ; the loop-nested driver ( the 8158026 ask -- the dominator-forest post-order schedule + the same cuts : make_eager_loop lands the identical words , the every-draw s101-eager-loop-same + the no-op seat + the probe 's hop-count win on the target-shared families ) ; the I0-jump DP ( the 0ff765c ask -- the scc-ordered driver + the idom cut + the idom enqueue : make_eager_dp lands the identical words , the every-draw s101-eager-dp-same + the no-op seat + the probe 's 64-chain 1953-vs-62 -- the SCC order load-bearing , the reverse-sweep A/B diverges 13418-in-299999 ) ; the inverse-frontier band DP ( the 932fa29 definition -- the on-the-fly idom-chain bands + the unreducible cut + the same scc sweep : make_eager_df lands the identical words , the every-draw s101-eager-df-same + the no-op seat + the pinned unreducible-arg-band-cut seat + the probe 's 64-chain 1953-vs-62 with NO buffer and NO stored frontiers at all ) ; the binary-lifting band DP ( the comp_C promotion -- the logarithmic windows over the idom chains : make_eager_lift lands the identical words , the every-draw s101-eager-lift-same + the no-op seat + the 3000-draw gate 111,524 / 0 + the bills pinned below ) .
- weaknesses: the eager 's diving_min depth floor is the author 's own shape ( green under the differential today -- the criterion adjudicates if a draw ever shows the floor pruning a real contributor ) ; the copy words at the fixpoint are the non-copy chain ends ( the copy-of-impure / the copy-of-add words ) -- their arg scan never runs , but their users ' walks now descend THROUGH them ( the 7dd2a10 full closure -- the copy 's source 's op joins the user 's word , the d2befdd copy-stop retired ) . THE ALL-CONSTLIKE ASSERT SEAT IS PAID ( the 543a209 debug lanes exposed it -- the A/B : the OLD positivity conjunct aborted on the legal all-constlike draw , exit 134 under MJZ_IN_DEBUG_MODE=1 ; the drivers now early-out the zero-count degenerate ( every word an early-out , the sweep a no-op -- the release behavior byte-identical ) + the walks demand the count only BELOW the unreducible early-out , where a REACHED word IS a counted word -- the probe green under the debug flag , the intent kept : a live word reaching the join still proves the pre-pass ran ) .
- the divergence ledgers ride linear_analysis_asks.md 's 2026-12-23 sections ( the new-design review round + the why-cant-this-work + criterion + minimize-the-diff + the maybe-fix-the-fixpoint-and-the-oracle rounds -- every corrected seat A/B-diffed against the author 's own gates before it was kept , the reverted forms ' failing gates recorded -- the 7dd2a10 form 's own failing runs : the windows 14 + 8 + 14 + the probe 4-in-157 ) .
- style: canon-with-rust ( the author 's own spellings kept verbatim -- imidiate_dependancies_of_def , dependancy_scc_analysis , update_opeartion_fixpoint , update_opeartion_egare , get_updated_operation_eagar -- the author 's file , the author 's names ) .
- verified: s101 ( the pinned seats -- the impure chain with the EXTENDED d2 , the sin-of-impure purity , the const 's impure-dependence uninit seat ( the b3d4068 + 2cf5662 rulings ) , the non-visited trio , the cyclic words , the many-arg-copy uninit , the degenerate copy loop , the copy-chain extension , the copy-op-never-adopts , the COMPRESSION RULING ( the three-deep chain + the mid-chain idom -- no target a copy after the third pass ) , the eager no-op , THE EAGER-FIXPOINT-SAME ( the three-cycle draw ) -- + the random IN-PLACE differential against the walk-oracle on EVERY draw ( the 7dd2a10 round : the acyclic-only rule retired with the static words ) + THE EAGER-FIXPOINT-SAME on EVERY draw + the monotonicity / uninit-needs-impure / non-visited-class / stability invariants + THE EAGER-LOOP-SAME + the eager-loop no-op ( the 8158026 round : the dominator-forest post-order driver -- the pinned three-cycle seat 's loop face + the every-draw invariants ) + THE EAGER-DP-SAME + the eager-dp no-op ( the 0ff765c round : the I0-jump DP -- the pinned three-cycle seat 's dp face + the every-draw invariants ) + THE EAGER-DF-SAME + the eager-df no-op + the unreducible-arg-band-cut seat ( the 932fa29 round : the inverse-frontier band DP -- the pinned three-cycle seat 's df face + the every-draw invariants + the cut 's own leak seat ) ) : the harness six seeds / 0 fails ( 11245133385856 / 987654321 / 42 / 7 / 20261223 / 555555 -- 9930 / 7679 / 7061 / 8558 / 9018 / 8157 checks ) ; the whole-family fuzz three seeds x 15 iters / 0 fails ( 126976 + 121489 + 121049 checks ) ; the battery 18/0 ( clang-19 full strict , zero warnings ) ; the strict no-I standalone 0/0 on the changed header ( g++ per-file strict , the make + make_eager face call ) . THE 8158026 ROUND 's OWN GATES : the loop face 's standalone 0/0 ( the make_eager_loop call ) ; the whole-family fuzz windows / 0 fails ( the 200-iter seed-42 run 1648808 checks + five 15-iter windows 121049 + 126185 + 120965 + 120911 + 121110 -- the seed-7 window 121049 IDENTICAL to the previous round 's count , the seats r count-neutral ) ; the probe 299999 draws / 0 divergences ( the loop-target + the loop-floor + the index-memo forms , the seed-state sweeps ) + the hop counts ( the 64-chain 1953 vs 62 , the random pool 948508 vs 747276 ) . THE 0ff765c ROUND 's OWN GATES : the dp face 's standalone 0/0 ( the make_eager_dp call + the family comparisons ) ; the whole-family fuzz windows / 0 fails ( the 200-iter seed-42 run 1648808 checks + five 15-iter windows 121049 + 117628 + 121624 + 128969 + 125731 -- the seed-7 window 121049 IDENTICAL to the previous round 's count , the seats r count-neutral ) ; the battery 18/0 zero warnings ( clang-19 full strict ) ; the probe 299999 draws / 0 divergences ( the dp + the dp-nojump + the kernel face , the scc-ordered sweeps ) + the rev A/B 13418 divergences ( the order seat ) + the hop counts ( the 64-chain 1953 vs 62 , the random pool 948508 vs 1221279 -- the honest cost note , the nest 18 vs 24 , the diamond 's per-def words ) . THE 932fa29 ROUND 's OWN GATES : the df face 's standalone 0/0 ( the make_eager_df call + the family comparisons + the unred-arg seat ) ; the whole-family fuzz windows / 0 fails ( the 200-iter seed-42 run 1649008 checks + the 15-iter windows 121064 + 117643 + 121639 + 128984 -- the counts GREW by the new df invariants , 0 fails everywhere ) ; the battery 18/0 zero warnings ( clang-19 full strict ) ; the probe 299999 draws / 0 divergences ( the band form + the kernel face ) + the NOCUT leak seat ( the cut load-bearing , the pool 's unreducible args r unvisited so the pool alone can not draw the leak ) + the hop counts ( the 64-chain 1953 vs 62 , the star 32 vs 32 , the nest 18 vs 24 , the random pool 948508 vs 1309113 -- the honest cost note ) .
- THE SSA_COMP ROUND ( 2026-12-25 , the cb2dd40..20dccb6 ask : the 3-fleet TUI competition over this header ) : the judge TU -- all 13 usage headers in ONE translation unit ( clang-19 full strict ) -- total exit 0 : 324 pinned facts / 0 failed , 130,887 LCG differential checks / 0 fails ( every fleet 's own independent brute oracle : CHK dominators + fold + classify + jacobi sweeps -- never a kernel re-call ) ; THE CONST VIEW ( the cc27429 friction cure ) : immediate_dominators / dominance_interval_begin / dominance_interval_end / dominance_depth + dominates now carry const overloads ( span < const uintlen_t > , the mutable writer faces kept ) -- a read-only seat reads the arena copy-free ( the tu_const_check gate : the sizes + the idom pair + the mutable-twin agreement ) ; the fleets ' pinned semantic seats ride the model verbatim : the CONTESTED-OWN-IDOM seat ( a def fed by two impure wells answers its OWN idom -- the no-root multi-entry dominator model ) , the DEPTH SCALE ( the roots 1 , the unreachable 0 -- a plain virtual-root oracle reads depth-1-less ) , the DOMINATES ( x , x ) -TRUE seat ( the interval self-superset holds even for the unreached nodes ) . THE 06527fe FUZZ WINDOW ( the changed-sections ask ) : the graph_fuzz aggregate ( the s101 seat sweeps every face of this header ) -- three seeds x 15 iters / 0 fails ( seed 42 : 117,006 checks ; seed 7 : 125,680 ; seed 20261223 : 127,262 -- 369,948 checks total , the div-magic lane 364,491/354,787/370,015 , all green ) , the driver TU the three-line wrapper form .
- THE HLD BAND LIFT ( the kernel-promotion round , the author 's " implement all the preposed optimal algos as member functions like eger one , and compare their perf " ask -- the ssa_comp agent_b bronze face promoted from tui_ssa_comp/agent_b/agent_b_lift_.hpp into the struct itself ) : update_opeartion_egare_hld + the make_eager_hld twin -- the df face 's own band equation ( the 932fa29 ruling ) computed with the idom-tree MACHINERY instead of the one-step climbs : BINARY LIFTING ( the K-level ancestor table over the idom forest , anc ( v , h ) in O ( log n ) -- the word-target 's chain location + the def 's split point ) + the HEAVY-LIGHT DECOMPOSITION ( the idom tree cut into chains , each chain contiguous in one flat order , the heads at the roots + the light children ) + ONE ITERATIVE SEGMENT TREE of join_op cells over the flat order ( the join identity = the alias op , join ( alias , x ) = x for every live x -- the band nodes r all reducible-or-alias so the fold is exact , the range join [ l , r ) answers a band , the live point-updates on every raised word ) + the df face 's own stops ( the stopat ceilings = the hop count to the first unreducible runner / the tree top , the target-arg empty band = the parameter rule , the def 's own word never joins = the join_frontier guard , the split around the def 's chain position ) + the df / dp faces ' own driver ( the scc-ordered Gauss-Seidel + the intra-scc bounded repetition -- the cyclic DF'ers , join ( DF-SCC ) = join ( SCC-members ) ) . the complexity : a band the df face climbs one idom hop at a time ( Theta ( chain ) per band ) becomes O ( log^2 n ) segment cells ; a sweep pass O ( ( n + m_args ) log^2 n ) + the O ( n log n ) build ( the lifting table + the chains + the tree ) ; the eager re-walk 's Theta ( subgraph ) per def ( the staircase family 's Theta ( n^2 ) , the judge-checked lower bound ) drops to the polylog class . the gates : the standalone tu_hld_kernel gate ( the staircase at m=2..64 + the copypods + mirrormarch floors : hld==make==eager word-identity , the no-op-at-fixpoint seat ( 0 updates over make ( ) 's own fixpoint ) , the all-constlike degenerate early-out , the 3000-draw LCG differential vs the independent CHK/jacobi oracle -- 3022 checks / 0 fails , 0 warnings under g++ -Wall -Wextra -Wshadow strict ) ; the s101 every-draw invariants s101-eager-hld-same + s101-eager-hld-noop ( the df round 's pattern verbatim ) + the three-seed window ( 117,006 + 125,680 + 127,262 checks / 0 fails -- the counts IDENTICAL to the previous round 's window , the seats r count-neutral ) ; the 13-header judge TU regression total exit 0 ( 324 PASS lines ) ; the perf bills ( the author 's " compare their perf " ask ) -- the staircase family m=8/16/32/64 : the eager re-walk 36/136/528/2080 hops ( m ( m+1 ) / 2 EXACT , the lower bound ) vs the df climbs 30/154/690/2914 vs the hld 17/62/187/508 cells ( the m=64 ratio 4.1x and widening ) ; the wall clocks ( 20 reps , make_eager vs make_eager_hld ) : the m=64 crossover -- hld 34.76 us vs eager 45.90 us ( FASTER ) , the 64-def chain 15.63 vs 17.94 us , the small shallow draws the eager wins ( the build overhead dominates -- the honest note ) ; the 1000-draw random pool : the mean band costs eager 19.2 hops vs hld 12.2 cells , the wall 3.75 vs 5.67 us ( the same honest shape : the build cost rides the shallow draws , the win is the deep-chain / many-rung families the lower bound names ) . NOTE : no clang on the promotion seat ( g++ 14.2.0-19 Debian only ) -- the clang-19 strict gate ran as the equivalent strict g++ set on the changed header ( 0 warnings from the changed lines ) .
- THE KERNEL-LIFT PROMOTION ROUND ( 2026-12-25 , the comp_C member-face ask : " implement all the preposed optimal algos as member functions like eger one " -- the hoprace game face promoted INTO the kernel ) : update_opeartion_egare_lift + get_updated_operation_eagar_lift + the make_eager_lift twin ( the same pipeline as the df face ) -- the up[ k ] ancestor jumps + the seg[ k ] window joins + the dead-window sentinel + the greedy first-bad landing + the window tiling + the levels-valve driver with the per-pass segment rebuilds . THE GATES : the standalone gate TU ( the 4 pinned arenas -- latladder / liegefeud / phiseer / hoprace -- make == make_eager == make_eager_df == make_eager_lift bit for bit + the no-op-at-fixpoint 0 updates ) + the 3000-draw LCG differential vs the independent bitset-CHK + fold/classify oracle ( 111,524 checks / 0 fails : the words + the idoms + the per-draw no-op ) + the s101 harness 's new every-draw invariants s101-eager-lift-same + s101-eager-lift-noop ( the 3-seed x 15-iter windows 120,920 / 127,420 / 121,635 checks / 0 fails ) + the 13-header judge TU regression ( all the tui_ssa_comp usage headers in ONE translation unit , total exit 0 , 324 facts / 0 failed , the kernel edit breaks nothing ) + the strict no-I syntax-only pass on the changed header ( g++-14 -Wall -Wextra -Wshadow -Wsign-conversion -Wconversion : ZERO warnings attributed to the changed lines -- the 6 pre-existing version_t conversions in versions.hpp r the author 's own , untouched ) . THE BILLS ( the instrumented twin of the two faces -- the racer differential-verified ) : the df-staircase family m=16..128 sums 10,524 eager-df climbs vs 730 lift jumps ( + the 7,816-fill toll once ) -- m=128 alone : 8001 vs 441 ; the wall-clock at m=1024 : eager 6ms , df 2ms , lift 0ms , the three faces one image ; the flat-chain family the honest tie ( 232 vs 232 -- every band a single hop , the toll unpaid ) ; the random pool 8435 vs 6495 ( the hops won , the toll paid ) . the honest scope : the per-pass rebuild makes the win per-pass not global , the toll on the small shallow draws outweighs the saved climbs -- the win is the deep-band families , stated plain .
- THE 45a4dda VALIDATION-AND-PERF ROUND ( 2026-12-25 , the rider : " validate all the  functions that join the ops in ssa_linear_analysis , and see if they all hold under fuzz , also , see the actual performance of them with real increse in node count , in order of magnitude -- tho the eger one tends to be slow , so to be effient , an eger calc should b checked against all other impls " + the e86f753 bench rider : " the acyclic , cyclic , high dominnce , low dominance , high loops , many idduducibkes and such graphs would b a good bench " ) : THE STANDALONE MAGNITUDE HARNESS -- the kernel-only TU ( no aggregate weight , the absolute include ) , the join call ALONE isolated ( update_dominance_scc_analysis + update_all_copy_targets run ONCE on the shared base , every face times ITS OWN update_opeartion_* sweep on a copy , g++ -O3 strict ) over NINE families : acyclic ( the dag pool ) / cyclic ( the random SCC pool ) / high dominance ( the staircase + the chain ) / low dominance ( the cone + the wide sliding-window pool ) / high loops ( the chained pair-SCCs , n/2 components ) / many irreducibles ( the irr pool , 60% dead words ) + the mixed staircase ( the honest word mix ) + THE ALL-LIVE staircase_live ( the S_m lower-bound family verbatim ) . PART A -- THE MAGNITUDE DIFFERENTIAL : the TEN faces word-identical on every draw ( n 12 x 300 / 64 x 60 / 256 x 12 / 2048 x 2-per-family ) , 15,420 checks / 0 fails , the cross-face no-op at the fixpoint + the self no-op pinned . PART B -- THE PERF BILLS : n 1e2 .. 1e6 by order of magnitude , the fork-guarded cells ( the child-measured join under a REAL 60s deadline , the honest TIMEOUT marks , the words riding the temp file back -- the identity differential continues in the parent , 427 checks / 0 fails ) . THE VERDICTS : ( 1 ) the eager 's Theta ( n^2 ) REALIZED in wall-clock on the all-live staircase -- 0.076 / 7.18 / 706.3 ms at 1e2 / 1e3 / 1e4 ( x95 , x98 per x10 n -- the lower-bound law verbatim ) , the 1e5 extrapolation ~70s + the 1e6 ~7000s SKIP'd honestly , the fixpoint the same law at x1.5 ( 1091.7 ms at 1e4 ) ; ( 2 ) the df face LINEAR -- 0.003 / 0.020 / 0.198 / 2.05 / 21.0 ms through 1e6 ( the eager at 1e4 already 3500x slower , at 1e6 the extrapolated gap 33,000x ) , sweep near-linear 0.009 -> 143 ms , memo / loop / dp / levels the linear class on the all-live spine ( the 1e6 lands 40-72 ms ) ; ( 3 ) THE WORD MIX DECIDES THE WALK -- the mixed staircase 's eager 0.472 ms at 1e4 ( the unreducible seeds CUT the descent , the near-linear practical case ) vs the all-live 706.3 ms : the eager 's quadratic is the ALL-LIVE worst shape , the random pools ( dag / cyclic / irr / wide / cone ) all near-linear eager ( the cuts + the shallow dominance keep the floors high ) ; ( 4 ) THE HONEST WORSTS PER FACE : levels on the chain 29.5 s at 1e5 ( the all-distinct target-depths = the per-level full scans , the Theta ( n^2 )+ class ) + TIMEOUT at 1e6 on loops ( the 60s guard ) ; lift 's superlinear toll 5271 ms at 1e6 ( the O ( N log N ) table fills + the log-band factors , x22 per magnitude ) ; hld the machinery toll 230-250 ms at 1e6 ; ( 5 ) the setup lane ( the dominators + the scc + the copies ) linear 0.3 ms @1e3 -> 302 ms @1e6 ; ( 6 ) THE EAGER CROSS-CHECK ( the rider 's own ask ) : the eager 's words == every other impl 's at every magnitude the eager ran -- 10/10 through 1e5 on every family , the 1e6 cells eager-excluded by the law with the other nine still 9-way identical + the whole-family aggregate fuzz window ( the s101 brute-oracle differential included ) re-run green .
- THE PRUNE + RESTYLE + OPTIMIZE ROUND ( 2026-12-25 , the author 's live chat ask : " make it , the df one , and the eger stay as the only implementations " + the 580b4a3 + 83e3b89 rider clarifications -- the df one = update_opeartion_egare_df ) : the fixpoint / memo / loop / dp / levels / hld / lift faces REMOVED from the header ( the magnitude round verdicts -- the eager 's Theta ( n^2 ) the reference , df LINEAR through 1e6 , sweep the linear seat , the rest dominated or tolled ) , make ( ) rides the eager driver itself ( the criterion holds by construction , the brute oracle still the reference ) . THE SWEEP RESTYLE ( the author 's live riders , each landed same-session ) : the bucket head/next hand chains REPLACED by the library 's own inverse CSR ( the buckets-to-elems direction , the 89c9765 ask + the e8f6f16 provider correction -- the edges storage rides the PROVIDER callback at the count 's own moment , the forward-only input ) ; the max depth rides the depth callback 's own byproduct ( the dominance_max_depth member , the 8358c5c + 61f7ac0 asks -- no extra pass ) ; the drain rides the library 's dedup ring ( basic_dedup_worklist_t , the 65fdbdd ask -- the flag clears at the pop so the bit-gain gainers re-enter , the in-queue keep their one entry , the 9-section queue slab dropped to ONE section ) ; the masks double as the arrival marks ( the 43b692f ask -- the nonzero mask IS arrived , the barrier cut rides the empty byte , no separate arrived seat ) ; 8 masks packed per uintlen_t ( the fc47d35 ask ) ; the query fold rides the 256-seat join-presence table ( the 45a4479 seat , the 1e5c3b packed-pair variant the noted alternative ) ; make_eager_sweep rides the LIGHT setup ( update_dominance_analysis alone -- the scc half rides only the scc-ordered faces , the level discipline replaces the scc order , the scc half was 79 of the 232 ms setup @1e6 ) . THE CSR FAMILY ( the 150786c ask + the 6c5a590 ruling : the old bodies stay VERBATIM , the additions only ) : make_basic_inv_forest_callbacked_into ( the fundamental -- the caller 's two index ranges , the edges via the provider ) + the SPANNED twins for EVERY traversal_result_t builder ( make_basic_inv_forest_spanned + make_basic_forest_spanned + make_basic_undirect_forest_from_directed_spanned + the filtered pair + make_edgeless_graph_spanned -- basic_forest_t<version_v , span> views , the + 1 sentinel tails , no pops no trims ) ; the sweep 's two forests ride ONE dominance_data arena -- the single allocation , the 4 vector allocs of the 2 inverse builders dropped ( the 89c9765 payoff ) . THE PERF ( the all-live staircase , g++ -O3 ) : eager 0.083 -> 6.1 -> 603 ms ( x75-x99 per x10 n -- the Theta ( n^2 ) law realized ) , df 0.021 -> 284.7 ms LINEAR , sweep 0.017 -> 232.1 ms LINEAR -- the sweep now the FASTEST face at every magnitude , the words identical at every magnitude ( the eager cross-checked through 1e4 , df == sweep through 1e6 ) . THE GATES : the fuzz aggregate seeds 2/3/11 x 15 iters ( 120920 / 127420 / 121635 checks / 0 fails ) + the battery 18/0 + the judge-style all-13 tui_ssa_comp usage headers one TU ( every runner PASS , the mirrors re-pointed to the kept trio ) + the spanned-family differential ( every twin == its original builder , the into == the callbacked parity , g++ strict ) + MALLOC_CHECK_=3 clean ( the arena-layout OOB found by it + fixed -- a phantom section gap between the packed masks + the ring ) . THE OPEN SEAT ( the 19edf8c + ae91013 riders , the author 's own refinement verbatim ) : the twins generalized to R ( the zero-init mutable index ranges + the subranges , the providers returning R , basic_forest_t storing R , the index_range_shrink_to_impl_ pop-backs , 2 callbacks for the 2 allocated slots , nothing taken as a param whose size is not yet known ) .
- THE 3dfa1cc PAIR ROUND ( 2026-12-25 , the author 's " i did somthing better i think , now fi=uzz test the new functions and use them instead of make_basic_inv_forest_spanned " rider + the 99710bb / d86caea / e7e5df5 no-sentinel rulings : " my lib NEVER had a CSR sentinal look at basic_forest_t::invariant " ) : the csr builders REWIRED onto the author 's own new decomposition -- basic_forest_sizes + fill_basic_forest ( the mid-array resume seats -- node_i/edge_i offsets + the returned pair ) + the sized make_basic_forest ( sizes -> resize -> fill ) + make_basic_forest_pass + append_basic_forest ; make_edge_count_setup_inv_csr_nodes_index ( the count + the prefix pass over the NODE SLOTS ) + make_edge_count_setup_inv_csr_nodes_index_ends ( the scatter -- the post-increments self-heal the slots into the next-row starts , the pop_back 's arena twin ) , the callbacked + undirect builders ride them ; the SPANNED FAMILY REMOVED ( the into fundamental + every twin -- the author 's own deletion in their tree ) , the sweep 's two level forests ride THE PAIR on the ONE arena : the + 1 scratch seat hosts the self-heal ( the shifted view hands the pair the counting slots , the view drops the tail ) , the views ride the starts + the EXACT fill -- NO sentinel ( the lib 's CSR never had one : get_node_basic_index_range 's last-row-ends-at-edge_count rule + basic_forest_t::invariant ( ) the authority ) . THE FOUR DRAFT SLIPS fixed in the author 's own seats ( the drafts may not compile -- the build gate is mandatory ) : fill_basic_forest 's ret.edges typo ( the parameter is pre_uninit_ret ) , the ends ' node_count derivation ( the size of the setup range , the junk guard needs it ) + the requires ' undeclared old_edge_index seat , and the setup 's prefix bound -- node_counter ( the ROWS ) corrected to node_count ( the SLOTS ) : the RECTANGULAR case ( many rows into few slots -- the sweep 's own level-forest shape ) rides the slots bound or the prefix walks off the span . THE SWEEP-VS-EAGER ANSWER ( the c508ffd rider 's question : " i still dont understand why update_opeartion_egare_sweep is equal to eger ... doesnt this make the args risk having the idom dep excluded join wrong " ) : the eager 's descent cut is the DEPTH rule verbatim ( def_depth [ dep ] <= def_depth [ target ] -- the walkable spelling of the strictly-dominated region , the author 's own comment at the dep loop : the subgraph nodes all sit strictly deeper than the target ) , and the sweep 's " args joining whenever they like " is illusory -- the mask doubles as the arrival mark : a node 's byte is nonzero only after its OWN arrival ( the level depth-1 ) , so at the floor-L query the arrived set is EXACTLY { depth > L } ( the eager 's live set -- the level descent seeds depth L+1 's class at iteration L ) , and the drain 's ` if ( !cur ) continue ` cuts every gain propagation at the not-yet-arrived user : THE EMPTY MASK IS THE DEPTH CUT , the relaxations never cross the floor into the shallow region ( the shallower users catch up at their own arrival ) , the barriers never arrive ( the unreducible cut -- the arrival row is the empty iota ) -- both faces compute the SAME op-join of the depth-bounded transitive dependency closure of the args , the sweep as the descending-level lattice fixpoint , the eager as the per-def walk ; the worry 's cross-subtree case is shared by BOTH faces ( the depth band , not the subtree membership , is the eager 's own cut -- the dep==target cut the author removed for exactly this reason , the comment at the loop ) and the differential settles it : the words identical on every draw . THE GATES : the NEW s102 round ( the direct split vs the naive rows oracle + the fill 's offset seats + the append 's pre-filled forest , the pair BOTH arms vs the hand bucket twin -- the callback contracts : the per-slot sizes , the per-row brackets , the ordinals + slots , the no-sentinel views + invariant ( ) , the RECTANGULAR draws -- the prefix bound 's own seat , the junk skip + the degenerate empties , the undirect 3-arg map ) + the fuzz seeds 2/3/11 x 15 iters 0 fails + the battery 18/0 + the judge TU ( all-13 tui_ssa_comp usage headers one TU , 324 facts / 0 failed -- the wordmine digs OOB found under it + fixed : the 10-slot array read at [ frame <= 10 ] , the latent [ frame < 10 ] slip from the project landing , b1fcc20 ) + MALLOC_CHECK_=3 clean . THE PERF ( the all-live staircase , g++ -O3 , the pair-rewired sweep ) : sweep 0.020 -> 0.235 -> 2.36 -> 25.0 -> 242.7 ms EXACTLY x10 per x10 n through 1e6 -- LINEAR , the fastest face at every magnitude , the words identical at every magnitude ( eager == df == sweep through 1e3 , df == sweep through 1e5 ) ; the df 's staircase bill ( 65.9 ms @1e4 -> 6376 @1e5 ) is the family 's own long-band climb exhibit ( the wordmine 's walkie-climb doc , m ( m+1 ) / 2 ) -- the draw 's property , not a regression : the df face untouched this round .
- THE VISUAL SHOW ROUND ( 2026-12-25 , the 6b5eccd + 9e11e04 + 5503303 + 3643e77 riders -- the md , the graphviz lane , the slideshow , the cleanup ) : sweep_vs_eager.md -- the extensive visual md ( the author 's asks verbatim : the same example walked by both faces picture-by-picture , the same-cut drawing , the cross-subtree case , PLUS the cyclic sections -- LOOPS ( the natural loop : the drain ring vs the eager 's scc valve -- the two classical fixpoint solvers ) , NESTED LOOPS ( the one-scc story , the nesting changes the order not the fixed point ) , the IRREDUCIBLE region ( the two-entry cycle , the depths flatten , no header needed by either face ) , the irreducible-inside-a-natural-loop ( the composite , one scc + one ring ) ) ; the gviz visuals in test/viz/ ( the 6 .gv sources + the rendered svgs -- the diagrams carry the floor-region shading , the back edges , the clusters ) ; THE GRAPHVIZ SETUP LANE ( the 6b5eccd ask -- the new --setup lane : the system dot answers or the rootless deb spell over the debian pool ( 6 debs , 1.5 MB , the LD_LIBRARY_PATH run spell -- both paths verified live : the probe + the full fetch ) , the present probe carries dot ) ; sweep_show.py ( the 3643e77 ask -- the WSL-runnable stdlib tkinter slideshow : the tunable dominance-ness + back-edge-having knobs , the mini-sweep model with the slides per phase ( the arrivals / the drain events / the queries -- the level cut line drawn live = the eager 's own floor rule ) , the 8-color additive op mixing ( the join IS the color mix -- add red + mult green = the linear yellow , the 5503303 ask ) , the play button + the original/current label toggle ( the 9e11e04 asks ) , the --selftest lane : 120 knob-grid draws , the mini-sweep words == the mini-eager words , 0 divergences , the GUI smoke under Xvfb ) .


#### `calculate_live_defs(args_of_def, root_defs)` -- ssa_live.hpp line 11
- summary: the graph-side live-defs closure : a two-line forwarding face over ` calculate_iterated_dominance_frontiers_given_dominance_frontiers ` ( the def-use forest + the root defs , empty unpack range ) -- the same closure opt/mark.hpp 's ` calculate_live_sites ` answers as a char mask through its own worklist fixpoint .
- complexity: the IDF kernel 's own ( the closure walk ) .
- strengths: THE AGREEMENT IS EXACT -- the probe ( 3000 random junk-free def-use forests , identity def_of_var bridge ) answers live_defs == live_sites on every def of every forest , so the promotion of the opt-side liveness into graph/ssa.hpp is sound AS-IS modulo the input shape ( this face takes the forest + root defs directly ; the opt face takes the def_of_var indirection + per-site arg rows ) .
- weaknesses: none found ; the input-shape difference means the opt callers pre-resolve their vars to defs when migrating ( their own one-liner ) .
- style: canon ( the forwarding face shape ) .
- verified: s94b ( the brute BFS closure over random def-use rows -- duplicates , self loops , junk row entries and junk roots dropped exactly as the kernel 's guards do -- plus the identity bridge vs calculate_live_sites : the same bipartite tables feed the opt face directly and the graph face through each site 's arg-def rows , the answers agree on every site ; the degenerate shapes ( the empty forest , the lone node , the all-junk roots ) ride the same lambda ) .

### ssa_rename.hpp -- origin: fix ( REBORN : the breakdown 's rename-family home )
The retired empty carrier came back as the home of the rename family : rename_ssa_callbacks ( the 12-callback cytron engine ) , rename_ssa ( the vector twin ) , calculate_reflow_plan , calculate_trivial_phi_picked and the two for_each_maybe_uninitialized_read walks -- the per-function entries live under ssa.hpp 's section above ( the anchors point HERE now ) . The old table face ( `rename_ssa` as pure tables ) stays the consumer 's own ( minijzc 's `ir/ssa_tables.hpp` ) -- the callback-driven engine is the library 's face , the table bureaucracy is the client 's .

**codegen ( none new ) :** the bodies are ssa.hpp 's verbatim -- the engine 's numbers ride the ssa.hpp entry above .

### ssa_destruct.hpp -- origin: main
SSA destruction: parallel-copy sequentialization (swap-cycle breaking via SCC of the assignment graph), phi elimination with critical-edge reporting, and critical-edge splitting (plan + materialized graph). Verdict: canon — every algorithm reuses in-tree kernels (scc.hpp, csr.hpp), EDGE-ID discipline throughout, all output via callbacks; only real weakness is the per-call SCC+sort cost in `resolve_parallel_copies` and an admitted self-assign assert hole.

**codegen ( gcc-14 -O3 + clang-19 -O3 , the g4_ssa_color harness ) :** the k_ssa_destruct_resolve kernel loops the resolver eight rounds over runtime-built 24-224-pair programs ( hashing emit_move + the temp gather ) , and the k_ssa_destruct_destroy kernel rides destroy_ssa + both split faces over a 1024-block cfg with phis at a quarter of the blocks . the resolver is a named-edge graph build + sort + tarjan scc + emit pipeline and both compilers inline the whole of it ( gcc 1465 insns / 63 loops / 43 calls -- only allocators , memcpy and the two insertion-sort leaves remain ; clang 1919 insns / 47 loops / 64 calls ) , the emit callback and the cycle-view gather fully absorbed . destroy_ssa is the volume king : the whole face + the per-edge resolve + both split planers inline into one 14.5-15 kb kernel ( gcc 2984 insns / 149 loops / 78 calls , clang 3271 / 88 loops / 104 calls ) with every callback seat inlined ; the access pattern is csr row scans + the scc 's stack-machine pointer chases , and the branchy corners are exactly the banner 's own costs ( the per-call sort + the duplicate-distinct gate scan ) . verdict good : zero call density at the callback sites , the machinery density is the design 's per-call scc+sort , not a codegen miss .

#### `has_many_valid_indices(range)` -- line 34
- summary: true iff the row holds ≥2 distinct valid (≠none_v) entries; early exit on second distinct.
- complexity: derived -- O(row) time, O(1) space.
- strengths: early exit; none_v-junk tolerated (the contract's junk discipline).
- weaknesses: the `indexies` spelling -- was repo-wide and established , fixed in the 12-18 typo round.
- style: canon

#### `resolve_parallel_copies(pair_count, get_dst, get_src, alloc_temp, emit_move)` -- line 51 ( the id face )
- summary: classic parallel-copy resolution: builds the assignment digraph on the NAMED-EDGE ID face -- `iota | transform` mints `{ i , get_src ( i ) , get_dst ( i ) }` arcs into `graph_from_sparse_id_edges_t` ( the keep filter reads `from != to` off the id , the structured bindings read `{ op_index , src_var , dest_var }` off the sorted table ) ; computes SCCs (`calculate_strongly_connected_components`), emits moves in reverse topological SCC order; each cycle (len ≥ 2) gets ONE temp from `alloc_temp` (over the cycle's vars) — head var saved to temp, the rest assigned, then temp lands in head's dsts; returns total emitted moves. THE MOVE AS AN ARC ( the author 's e48768b ask ) : `emit_move ( arc , sequence )` -- the arc is ` edge_id_t { assignment index | none_v , from = the move ' s source , to = the move ' s dest } ` ( the save / restore ride the none / assignment pseudo arcs ) , the flat ( dst , src , index ) triplet retired.
- complexity: derived -- O(P log P) time (named-edge graph construction sorts; Tarjan SCC O(V+E)), O(P) extra space.
- strengths: swap-cycle correctness with one temp per cycle; client mints temps and emits (pure callback kernel, requires-clause contract); debug-only invariant check that SSA vars have ≤1 assignment via inv-graph `batchy_range` (lines 92-99); deterministic (fixed SCC order).
- weaknesses: pays graph-build + SCC + sort on EVERY call, even the common acyclic/chain case (a union-find/deforestation walk would be O(P)); the debug check admits `a=a; a=b;` slips through (comment at line 93: "just no assert :/") AND is compiled out in plain client builds ( `MJZ_IN_DEBUG_MODE` needs -D_DEBUG -- the lowering user pinned it ) ; heavy machinery for tiny rows (destroy_ssa calls it per edge).
- the clause story ( the three-round arc ) : the other-components round materialized the cycle into a span + spelled the clause ` std::span<const uintlen_t> ` ; the author 's 395f2b2 replaced it with the `MJZ_IGNORE_CODE(...) MJZ_VIEW_AS_CODE(auto &&)` macro spelling -- which the preprocessor proves EXPANDS TO NOTHING ( the placeholder stays the active constraint , the auto&& tokens never reach the TU ; C++20 forbids placeholder types in requires-expression parameters ) ; the author 's 1556295 then explained the design -- MJZ_VIEW_AS_CODE is SUPPOSED to expand to nothing , it is the in-code cue that the seat wants an auto&& callback ( the placeholder stays the active constraint by design ) -- and the macro spelling is restored . THE TRAP STANDS EITHER WAY : alloc_temp receives the kernel 's own lazy gather view -- a callback typed to the placeholder passes the clause then dies deep in the no-match-for-call ; `auto&&` is the safe spelling ( the macro 's own message ) ; materializing the view so the clause can tell the whole truth is the author 's call .
- style: canon

#### `destroy_ssa(succs, preds, succ_edge_to_pred_bijective_map, phis, phi_operand_source_of, phi_source_of, critical_edge_callback, copy_callback, temp_callback, remove_phi_callback)` -- line 140 ( the bi face )
- summary: phi elimination: for each succ-edge whose target holds phis — the paired succ/pred arc rides ONE `bi_edge_id_t` ( `succ_edge.with_pred ( bij [ succ_edge.index ] )` at zero cost , `pred ( )` spelling the transpose row ) ; reports the edge as critical (source has ≥2 distinct valid targets AND target has >1 preds), then resolves that edge's phi-operand copies via `resolve_parallel_copies` (dst = phi's own def, src = operand arriving along THIS edge — the operand lookup takes the bi id too , `phi_operand_source_of ( phi , edge )` ; temp = client slot); finally removes all phis. Returns {copy_count, temp_count}. PLACEMENT- AND ARITY-AGNOSTIC : phis at ANY block ( non-IDF included -- the unpack homes ) and ONE-ARG phis ( the dummy unpack phi -- a single-pair copy , no cycle ) rename and destruct correctly . THE PLACEMENT NOTE : an IDF-placed phi 's block always has ≥2 preds ( X dom a lone pred => X strictly dom the block -- a single-pred block is in NO DF ) , so the classical critical gate ( fan-out source AND multi-pred target ) is EXACTLY " the edge 's copies cannot sit at the from 's end " for every placement-derived phi forest . an unpack phi at a single-pred home breaks that side condition : the gate stays silent ( the copies have the safe TO-HEAD home -- nothing else enters ) , so an adapter that places unsplit-edge moves at the FROM 's end must pre-split first ( calculate_edge_splits ' conservative rule ) or place at the to 's head .
- complexity: derived -- O(Σ over phi-bearing edges of P_to·log P_to) + O(N + E); extra space O(max phi row) per edge (inside resolve_parallel_copies).
- strengths: THE PHI VERSION 's pred / succ canonicalization -- one id where the paired edge_id_ts went ( the author 's 0fb483a sketch made the kind for exactly this ) ; callbacks carry full context (destination, source, the bi edge, phi index, slot via phis_of_block.edges, sequence -- the copy_callback 's clause spells all six seats in the arrival order) ; counts returned.
- weaknesses: critical-edge predicate is the CONJUNCTION of three notions (succ row n>1, pred row >1, AND ≥2 distinct valid targets) — the duplicate-edge subtlety (same target twice is not "multi_dest") is real but unexplained here; phi removal runs over ALL blocks including ones no edge ever reached (copies never emitted for them — consistent only under the preds-coverage contract); the classical critical gate vs the unpack homes ( single-pred targets -- the silent case ) is documented in the banner but the rule asymmetry with calculate_edge_splits deserves its own line .
- temp_callback 's clause rode the same three-round arc as alloc_temp 's ( the span spelling , the author 's 395f2b2 macro -- the intentional expands-to-nothing auto&& cue , restored ) ; the same auto&&-is-the-safe-spelling trap . the round also PINNED the pseudo-arc stream ( the none_v save/restore arcs ) and the debug-gate ( compiled out without -D_DEBUG ) in usage_lowering.hpp .
- style: canon

#### `calculate_edge_splits(succs_of_node, has_phi, edge_split_node_mapping, edge_node_mapping)` -- line 219
- summary: enumerates edges needing a split (source has ≥2 distinct valid targets AND target < original node_count AND target holds phis), minting sequential fresh node ids; unsplit edges get plain `edge_node_mapping`. Returns the new node count. THE CONSERVATIVE PRE-SPLIT : unlike destroy_ssa's critical gate ( which also requires the multi-pred target ) this rule splits on the fan-out source + the phi-bearing target ALONE -- an unpack home with a SINGLE pred still gets its split block , so an adapter that places unsplit-edge moves at the FROM 's end stays sound for edge-defined vars by pre-splitting here first ( the two rules agree on every placement-derived forest : a phi-bearing block there is multi-pred anyway ) .
- complexity: derived -- O(N + E) time, client storage only.
- strengths: plan-as-data (client mints the actual nodes); both callback forms (split/plain).
- weaknesses: `sz <= to` guards only original nodes — fresh nodes can't chain-splits in one pass (documented nowhere; fine for the one-shot use).
- style: canon

#### `calculate_edge_split_graph(succs_of_node, has_phi, edge_split_node_mapping, edge_node_mapping)` -- line 250
- summary: materializes the split graph: copy the CSR (`make_basic_forest`), rewrite each split edge to its fresh node, append the fresh-node→old-target edge; asserts `new_node_index == ret.node_count()` and target match on every split.
- complexity: derived -- O(N + E) time, O(N + E) output.
- strengths: in-place mutation of the copy with per-edge asserts; the callback's new_edge_index is exact (no second pass).
- weaknesses: `ret.edges[edge_i] =...; ret.edges.push_back(...)` — assignment-before-growth is safe here but a fragile pattern to imitate; copy-then-rewrite is two passes over E where one suffices.
- style: canon

### cd.hpp -- origin: main
Control dependence as two thin faces over idf.hpp's dominance-frontier machinery (Ferrante–Ottenstein–Warren runner walk). Verdict: canon — exactly the "thin plain faces over the callback kernel" pattern; nothing to improve.

**codegen ( gcc-14 -O3 + clang-19 -O3 , the g4_ssa_color harness ) :** the k_cd kernel rides both faces over a 1024-block cfg ( post-dominators as glue ) : the whole file compiles to 451 insns / 24 loops ( gcc , 33 simd insns of zero-fills ) and 531 insns / 17 loops ( clang , none ) inside the kernel -- the fow runner walk of make_control_dependence_forest and the packed-worklist idf of calculate_live_control_dependences are fully inlined with the is_observable predicate absorbed , the remaining calls being the glue faces ( make_inv , post-dominators ) and vector bookkeeping . the worklist is the classic marks-in-one-array walk : linear row scans , a data-dependent queue . verdict good -- the thin-face pattern costs nothing here ; this is the shape the rest of the family should keep .

#### `make_control_dependence_forest(immediate_post_dominators, succs_of_node)` -- line 35
- summary: control-dependence edges = post-dominance frontiers filtered to keep (dependent ≠ controller && ipdom[dependent] ≠ none_v); delegates to `calculate_post_dominance_frontiers_given_post_dominators`.
- complexity: derived -- output-sensitive Cytron runner walk (idf.hpp:37): O(N·preds-walk) worst, typically ≈ O(N + E); O(N + output) space.
- strengths: unreachable-successor entries (ipdom none_v) explicitly filtered per the param comment; zero duplication.
- weaknesses: none (60-line file is a model of restraint).
- style: canon

#### `calculate_live_control_dependences(control_dependence_of_block_, is_observable)` -- line 47
- summary: the ADCE face — iterated dominance frontiers over the CD forest seeded only from observable blocks (`node_index_range | filter(is_observable)`); returns the live-control-dependence set.
- complexity: derived -- output-sensitive IDF closure (idf.hpp:178: packed worklist, queue + 2 bits per node in one array).
- strengths: reuses the packed-worklist IDF kernel; requires-clause on the predicate.
- weaknesses: trailing-underscore param name is the only wrinkle.
- style: canon

### color.hpp -- origin: main
Coloring family: greedy first-fit by arbitrary order, interval/timeline coloring (sweep + free-list), chordal coloring (MCS + greedy), the linear-scan location-assigners (plain + compact), and the predicate-driven interference-graph builder. Verdict: canon — single-arena allocation discipline in `color_timeline` is the file's showpiece; weaknesses are un-commented bit tricks, a misnomer (`assign_locations_linear_scan` is interval coloring, not linear scan), and an O(N·C) worst case in greedy.

**codegen ( gcc-14 -O3 + clang-19 -O3 , the g4_ssa_color harness ) :** the k_color_greedy kernel rides all three graph faces over the 2048-node undirected mirror and the k_color_timeline kernel rides both timeline modes plus both location assigners over 4096 lcg timelines -- the compiler shapes differ sharply here : gcc inlines every greedy face into one 911-insn / 50-loop / 125-jcc kernel ( three greedy bodies + the mcs ) while clang keeps `color_graph_greedy_by_order` out-of-line and its kernel is 315 insns / 8 loops ( the shift-or tag encoding itself -- the `(c<<1)|1` pack and the byte-tag first-fit scan -- is a handful of alu ops per neighbor , two row passes per node , the algorithm 's own double pass ) . the timeline sweep is the file 's showpiece in codegen too : the event build is stride-2 packed stores , the sweep a tight free-list pop/push ( gcc 's timeline face 412 insns / 23 loops / 7 calls , clang 's 286 insns / 7 loops , packed twin 272 ) and the only outlined part is std::ranges::sort 's introsort + insertion-sort leaves -- the o ( t log t ) bound paid exactly once , the sweep linear-cheap ; the assigner callbacks ( both faces ) are fully inlined in both compilers . verdict good : the o ( n·c ) per-node color scan stays scalar ( inherently , the first-fit order matters ) and nothing pays beyond gcc 's tiny per-row transform-view helper calls at the lazy walks .

#### `color_graph_greedy_by_order(undirected_graph, order)` -- line 37 ( the author 's 5896cfe ; the param rename `graph` -> `undirected_graph` his 9973b94 )
- summary: greedy first-fit where the color array doubles as the neighbor-used bitmap: colors stored shifted left 1 with a tag bit (uncolored = none_v so `(x|1)==uintlen_t(-1)` skips); per node: clear neighbors' tags, first untagged color, restore tags, assign. the 9973b94 param rename states the undirected-mirror contract AT the signature ( the family takes undirected graphs ).
- complexity: derived -- O(E + N·C) worst time (per-node scan over color_count), O(N) space.
- strengths: single O(N) allocation, no per-node bitmap; order-generic (chordal input via MCS gives optimal coloring); the rename carries the caller-only convention into the name.
- weaknesses: O(color_count) scan per node can go quadratic on dense graphs; the shift/tag encoding is clever but has zero comments; no doc banner.
- style: partial -- structure and names are canon, but the undocumented bit-trick and missing banner drop it below the ssa.hpp bar.

#### `color_graph_greedy(undirected_graph)` -- line 72
- summary: iota-order face ( the 9973b94 rename applies here too ).
- complexity: same as above.
- strengths: thin.
- weaknesses: none.
- style: canon

#### `color_timeline(timelines)` -- line 81
- summary: interval-graph coloring by sweep: 2 endpoint events per non-empty timeline (packed_keys mode packs (bound, id, is-begin) into one 64-bit key: 33/32/1-bit split), sort, free-list stack of recycled colors; empty timelines get none_v; colors = max overlap ( the sweep 's optimality -- the s93 brute max-overlap oracle pins it ) .
- complexity: derived -- O(T log T) time (sort dominates; unpacked mode sorts with a bounds-projecting comparator), O(T) space in ONE arena (`ret` = tsize·4 words: colors + bump-allocated free_list + event buffer), trimmed to tsize at the end.
- strengths: single-allocation bump arena — the canon's allocation optimization done right; packed_keys mode is a genuine constant-factor win (plain sort, no projection); free-list recycling gives the classic optimal interval coloring; BOTH spellings answer the same colors and the same count under the packed face 's 2^31 bound ( the s93 differential ).
- weaknesses: the packed face 's 2^31 LEGALITY CEILING ( `endi < (1<<31)` and the id must fit 32 bits -- assert-level , UB past it in release ; the default face is unbound ) ; the magic constants 33/32/`1<<32` with asserts but no explanation; unpacked comparator recomputes bounds per comparison (fine, but the packed mode exists precisely to avoid it — say so).
- style: canon (allocation discipline outweighs the typos)
- verified: s44 / s10b / s36a ( the sweep 's tables ) + s93 ( the packed-vs-default differential on every random shape under the ceiling , the brute max-overlap count , the empty-timeline sentinel , the all-empty set , the overlap-conflict scan ) + the dishes usage ( the 63-fact hand-derived schedule round ) .

#### `color_chordal_graph(undirected_graph)` -- line 155
- summary: MCS ordering (optimize.hpp:104) + greedy = optimal coloring for chordal graphs; one-line composition ( the 9973b94 rename applies ).
- complexity: derived -- O(N + E) MCS + O(E + N·C) greedy.
- strengths: textbook composition of two in-tree kernels.
- weaknesses: none (no chordality check — caller's contract).
- style: canon

#### `assign_locations_linear_scan(live_ranges, register_count, on_assignment)` -- line 163
- summary: location assignment over live ranges {source, begin, span}: `color_timeline` colors the ranges; colors < register_count → registers (flag true), the rest → spill slots renumbered from 0 (flag false); returns {reg_count, spill_count}.
- complexity: derived -- O(T log T) time, O(T) space.
- strengths: requires-clause documents the 5-arg callback; one sort for the whole allocation; spill callbacks arrive INLINE in timeline order.
- weaknesses: NAME IS WRONG — this is interval coloring with a threshold split, not Poletto linear scan (misleading in a register-allocation context); spill slot ids restart at 0 per pass so they can collide with register ids in client bookkeeping unless the bool flag is respected.
- style: partial (algorithm canon, naming misleading)

#### `assign_locations_linear_scan_compact(live_ranges, register_count, on_assignment)` -- line 204
- summary: like the plain assigner but spilled ranges get a SECOND `color_timeline` pass so spill slots are shared/compacted (non-overlapping spills reuse slots).
- complexity: derived -- O(T log T) time (two sort passes), O(T) space per pass.
- strengths: two-pass compaction is the right memory discipline for stack slots; same 5-arg callback contract as the plain face; the deferred spill stream lets the slot pass answer after every register event.
- weaknesses: reports `spilled_count` as (color_count − registers) from the FIRST pass while the second pass's `slot_count` is `std::ignore`d — the reported spill-slot count is not the compacted one; a span-0 range takes the spill callback with no location (the two faces disagree on never-used ranges); spill callbacks arrive after ALL register callbacks (out of timeline order); each `color_timeline` call allocates its own arena (two allocations per allocation call).
- style: canon
- verified: s30b / s36a ( the zero-count + live-pair tables over BOTH faces ) + the dishes usage ( the current-face experience round ) + the registers usage ( the K=5/K=2 hand traces + the spill-ordinal pins ) + the ssa opt oracle block .

#### `build_interference_undirected_graph(node_count, has_interference)` -- line 257
- summary: undirected interference CSR over a caller-supplied overlap predicate: all ordered pairs (a,b) with a<b kept when `has_interference(a,b)` — a nested iota|iota|filter|transform pipeline into `make_basic_undirect_forest_from_directed`; the requires-clause demands predicate symmetry.
- complexity: derived -- O(N²) predicate calls (all pairs visited), O(I) output.
- strengths: pure views pipeline, zero extra storage beyond output; predicate-generic — the {source, begin, span} rows answer it through `basic_index_range_t::overlaps`.
- weaknesses: quadratic by construction — interval-shaped interference should ride `color_timeline` directly; the symmetry requirement is contract-only (no static check possible).
- style: canon-shaped (views + the undirect builder)
- verified: s10b ( the greedy-coloring legality walk ) + the registers usage 's recomposition ( the retired greedy allocator rebuilt as this face + `color_graph_greedy` + the packed spill pass , every hand table holding ) .

### optimize.hpp -- origin: main
Orderings and edge reorganization: transformer-ordering graph, edge trim/sort, maximum-cardinality search (MCS), bucket/degree orderings. Verdict: structurally canon (single-arena MCS, MJZ_RAII_RELEASE trims, requires-clauses) but the file has ZERO comments — the complement-encoding and bucket tricks go unexplained, which is off the canon's doc-banner standard.

**codegen ( gcc-14 -O3 + clang-19 -O3 , the g4_ssa_color harness ) :** the k_optimize kernel rides organize_graph_edges , trim_to_directed_graph_edges , mcs ( both faces , an lcg-shuffled order feeding the seeded one ) and both degree orderings over a 1024-node graph -- gcc inlines the whole family into one 1066-insn / 58-loop / 147-jcc kernel ( only the per-row partial_sort_copy 's `__introsort_loop` + `__adjust_heap` stay out-of-line ) while clang keeps the faces standalone ( mcs 274 insns / 7 loops , organize 224 , trim 253 , the bucket ordering 229 ) with a 389-insn glue kernel . the mcs bucket walk is doubly-linked-list pointer surgery -- unlink/link per bump with the two conditional neighbor fixes -- so it is inherently scalar and branchy ; the bucket walks themselves are monotone-descending with data-known bounds , and the 5n single arena shows as plain span slices ( no allocation calls past the one ) . verdict good-enough : the pointer-splice machinery compiles about as tight as pointer surgery gets , nothing vectorizes because nothing should , and the only generic-ness tax is the lazy-row helper calls on gcc 's side .

#### `optimize_transformer_ordering_graph(suboptimal_indexed_graph, index_transformer)` -- line 37
- summary: composes `optimize_transformer_ordering` (bijective.hpp:68) with `organize_graph_edges` (sorted by transformed key) and `.transform(order)`; returns {order, reindexed graph}.
- complexity: derived -- O(N + E log d_max) (per-row sorts dominate).
- strengths: pure composition; requires-clause on the transformer.
- weaknesses: no banner; three allocations (order, organized, transformed); the header includes bijective.hpp itself (the lone include compiles -- the optimizer face calls optimize_transformer_ordering directly).
- style: partial

#### `trim_to_directed_graph_edges(graph, comp)` -- line 55
- summary: keeps only row entries satisfying comp(i, j) (default `less` drops back-edges → DAG orientation); rebuilds CSR.
- complexity: derived -- O(N + E) time, O(N + kept) space.
- strengths: general predicate with sane default.
- weaknesses: none.
- style: canon

#### `organize_graph_edges(graph, comp)` -- line 81
- summary: per-row `partial_sort_copy` into exactly-sized output (i.e. full per-row sort, stable by contract of the algorithm), rebuilding a sorted-adjacency CSR.
- complexity: derived -- O(Σ d_i·log d_i) time, O(N + E) space.
- strengths: reserve + resize exact; comp passed through to the standard algorithm.
- weaknesses: partial_sort_copy with equal sizes is a slightly obscure way to say "sort each row".
- style: canon

#### `optimize_maximum_cardinality_search_ordering(graph, order)` -- line 104
- summary: MCS (Tarjan–Yannakakis): doubly-linked bucket lists; init seeds bucket 0 from the reversed given order; repeatedly unlink the head of the highest bucket, bump each unvisited neighbor (+1, capped at sz-1); output order written into a 5N single arena (order + next + prev + head + complement-encoded priority), RAII-trimmed to N at scope exit.
- complexity: derived -- O(N + E) time (each edge relaxes once per endpoint extraction), O(5N) words single allocation.
- strengths: linear-time MCS; the complement priority (`~x`, 0-init = unvisited) reuses the zero-init arena; single allocation + `MJZ_RAII_RELEASE` resize.
- weaknesses: ZERO comments — `~priority_of_node_compl[neighbor]`, the `min(prio+1, sz-1)` cap, and the reversed-seed are all unexplained; `priority_list_head` doubles as the bucket-head array (sized sz, buckets up to sz-1 — correct but unexplained).
- style: partial (canon mechanics, no documentation)

#### `optimize_maximum_cardinality_search_ordering(graph)` -- line 175
- summary: iota-order face of MCS.
- complexity: O(N + E).
- strengths: thin.
- weaknesses: none.
- style: canon

#### `optimize_maximum_bucket_ordering(graph, order, bucket_fn, bucket_max)` -- line 182
- summary: generic descending bucket sort by a client key ≤ bucket_max: singly-linked buckets seeded from the reversed order, then walk buckets from max_deg downward; ret = (2N + 1 + bucket_max) single arena, RAII-trimmed.
- complexity: derived -- O(N + bucket_max) time (bucket walk is monotone descending since nothing re-bumps), single allocation.
- strengths: one allocation; asserts key ≤ bucket_max; trivially correct.
- weaknesses: no comments; `bucket_max` must be ≥ all keys (edge_count in the degree face — an over-allocation of sorts).
- style: partial (same no-doc issue)

#### `optimize_maximum_degree_ordering(graph, order)` / `optimize_maximum_degree_ordering(graph)` -- lines 222 / 233
- summary: degree-keyed faces of the bucket ordering (bucket_max = edge_count).
- complexity: O(N + E) time, O(2N + E) single arena.
- strengths: maximal-degree heuristic ordering in linear time.
- weaknesses: same undocumented bucket arena.
- style: partial

### dijkstra.hpp -- origin: main ( the ecf9743 breakdown remainder :
the family AGGREGATE -- distance_inf + the events kernel + the
distance / parent faces live in dijkstra_shortest_path.hpp , the
potential-reweight face + calculate_A_start_path in
dijkstra_A_start.hpp -- each self-contained , each standalone with
NO -I flags , the anchors below point at the family files )
Dijkstra/A* family: the edge-keyed, lazy-deletion binary-heap kernel with a full cancellable event surface, plus thin faces (distances, parents, Johnson reweight, A* path). Verdict: canon — exact-size RAII heap, edge-ID-as-heap-key makes parent recovery free, and `calculate_A_start_path`'s xor-inf calloc proxy is the single-arena discipline at its best; blemishes were typos (`heap_strotage`/`inf_initilized`/`distance_metic_` -- all fixed in the 12-18 typo round; `A_start` stays , the author 's asterisk-free spelling) and a raw `std::allocator` heap instead of an in-tree arena/stack utility.

**codegen ( gcc-14 -O3 + clang-19 -O3 , the g4_ssa_color harness ) :** the k_dijkstra_events kernel runs the events kernel on a 4096-node / ~14k-edge cfg with all six seats live ( hashing lambdas -- the callback-inlining question ) and uint32 weights , and the answer is total : gcc inlines the whole kernel + every callback ( 382 insns / 13 loops / 8 calls , all allocators ) , clang likewise but tighter ( 256 insns / 10 loops , 7 loads for the whole kernel -- clang keeps the row ends in registers where gcc reloads the end from the stack each edge , the one visible gcc nit ) . the per-edge hot path is textbook -- weight load , add , the drop compare , one edge-distance store -- and the `__push_heap` sift is inlined with the parent-index arithmetic folded into shifts ( no call per push ) , the lazy-deletion pop loop 's bitcast stale check keeping the jcc density at 41 / 36 per kernel . the k_dijkstra_faces kernel ( thin faces + the reweight adapter + a* with zero and constant potentials ) compiles to 759 insns ( gcc ) / 415 ( clang ) with the calloc arena and the xor-inf proxy fully inlined -- the proxy 's xor-on-every-access is a couple of extra alu ops per distance touch , the documented price , and the reweight seat folds the three loads ( w + p ( v ) - p ( u ) ) into the same scan . vs the o ( ( n + e ) log e ) bound with one load per edge the codegen matches it ; verdict good .

#### `distance_inf()` -- dijkstra_shortest_path.hpp line 30
- summary: constexpr infinity: float → `numeric_limits::infinity()`, else all-ones (`~dist_t()`); wide-uint types detected via the `mjz_uintN` id-member concept.
- complexity: O(1).
- strengths: static_asserts the domain; used as the none-sentinel convention family-wide.
- weaknesses: none.
- style: canon

#### `calculate_shortest_positive_path_entry_edge_distance_events(inf_initialized_distance_range, entry_index, graph, weight_of_edge, node_entry_event, node_exit_event, edge_drop_event, edge_select_event, edge_stale_event, edge_hit_event)` -- dijkstra_shortest_path.hpp line 44 ( the weighted face )
- summary: THE kernel. Distances live client-side, layout [0,N) nodes + [N,N+E) edges (edge_distance[e] = tentative dist of e's target when scanned). Binary heap of EDGE ids (raw `std::allocator`, capacity E — each edge pushed at most once since a node's row is scanned once at settle); pop → stale iff `bitcast(edge_distance[e]) != bitcast(node_distance[v])`; every stage is a cancellable event (any callback returning true = early exit); asserts non-negative weights (float) / no-overflow (uint). THE WEIGHTED EVENTS : drop / select take `weighted_edge_id_t<version_v, dist_t>` -- the weight the kernel already paid for rides the id ( `edge_id.with_weight ( edge_weight_ )` at the fire site , zero extra work ) ; the stale / hit pair keeps the requires-disjunction ( the cheap 1-arg index face OR the full id -- only the index is at hand on the popped arc , `get_edge_from` is the upper_bound walk , the non-constant-work rule ).
- complexity: derived -- O((N + E) log E) time, O(E) heap words extra (RAII-released), distances client-provided (must be inf-initialized, N + E).
- strengths: exact-capacity heap with `MJZ_RAII_RELEASE`; lazy deletion bounded by pushes (≤E); edge-keyed heap → parent edge recovery is free (no extra parent array); full event surface incl. the weighted drop/select and the requires-disjunction for 1-arg vs 3-arg stale/hit callbacks; deterministic; positive-weight contract asserted, not assumed.
- weaknesses: the `heap_strotage` / `inf_initilized` spellings were typos -- both fixed in the 12-18 typo round (`heap_storage` / `inf_initialized_distance_range`); raw allocator instead of a canon scratch utility (`word_call_stack_t`-style); bit-identity stale check means NaN distances would mis-stale (NaN weights are asserted at scan, but staleness comparison itself is bitcast); the callback disjunction is clever but hard to read.
- style: canon (flagship kernel; typos cosmetic)

#### `calculate_shortest_positive_path_distanced_impl_(entry_index, graph, weight_of_adjust, edge_select_event)` -- dijkstra_shortest_path.hpp line 183
- summary: internal face: allocates the N+E inf vector, wires dummies, forwards select events.
- complexity: derived -- O((N + E) log E) time, O(N + E) output.
- strengths: one allocation; trailing-underscore marks it internal (canon `_` convention).
- weaknesses: the `distance_metic_` spelling (metric) -- fixed in the 12-18 typo round; no doc banner.
- style: canon

#### `calculate_shortest_positive_path_entry_edge_distance(entry_index, graph, weight_of_adjust)` -- dijkstra_shortest_path.hpp line 217
- summary: thin face — returns the whole N+E distance vector.
- complexity: same as kernel.
- strengths: one-liner plain face (canon's thin-face rule).
- weaknesses: caller must know the [N, N+E) edge-section layout (undocumented here).
- style: canon

#### `calculate_shortest_positive_path_distanced(entry_index, graph, weight_of_adjust)` -- dijkstra_shortest_path.hpp line 229
- summary: adds `node_parents` recorded in edge_select (each improvement overwrites; last write = settling edge — correct because distances only improve until settle).
- complexity: same as kernel + O(N) parents.
- strengths: parent recovery for free from the event surface.
- weaknesses: parent = FROM node, not the edge id (edge id is available in the event but dropped — a second face could record edges).
- style: canon

#### `calculate_shortest_positive_path(entry_index, graph, edge_weight_)` -- dijkstra_shortest_path.hpp line 250
- summary: parents-only face (moves out of the pair, discards distances).
- complexity: same as kernel.
- strengths: thin.
- weaknesses: the old `edge_wight_` spelling ( fixed in the 12-18 typo round ); discards the distances it just paid for.
- style: canon

#### `calculate_shortest_positive_path_entry_edge_distance_reweight(inf_initialized_distance_range, entry_index, graph, weight_of_adjust, potential_nodes,...events)` -- dijkstra_A_start.hpp line 33
- summary: Johnson-style reweight wrapper: effective weight w'(u,v) = w + p(v) − p(u), then straight into the kernel; passes the entire event surface through.
- complexity: same as kernel (O(1) per weight probe).
- strengths: reweighting as a pure adapter (zero kernel duplication); requires-clause mirrors the kernel's.
- weaknesses: none material IN THE ADAPTER ; the KERNEL 's buffer semantics are the caller 's trap ( the competition 's nightrun find ) : with an early exit at the target , the distance buffer keeps the last TENTATIVE reweighted fare for unsettled nodes ( neither inf nor the Johnson-shifted true fare ) while settled nodes sit at exactly 0 -- an oracle must pin the zero-key invariant , not the tail values .
- style: canon

#### `calculate_A_start_path(entry_index, exit_index, graph, weight_of_adjust, potential_nodes)` -- dijkstra_A_start.hpp line 84
- summary: A*: Johnson-reweighted weights (consistent heuristic), early exit when the exit node is SETTLED (node_entry_event), parent (edge, from) pairs recorded at select; ONE calloc'd, hand-aligned arena holds both the distance array and the path pairs, with an `xor_inf` proxy reference type so calloc-zeroed memory reads as +inf and stores are xor-encoded — no init loop, one `free()`. Path walked back exit→entry and reversed.
- complexity: derived -- O((N + E) log E) time, O(N + E) words in a single calloc arena, O(path) reconstruction.
- strengths: the xor-inf proxy is a genuinely clever zero-init trick (exactly the canon's allocation-optimization bar); consteval branch handles constexpr allocators properly (`construct_at` + launder); trivially-copyable dist_t static_asserts guard the proxy; early-exit-at-settle is correct for consistent potentials.
- weaknesses: `calculate_A_start_path` name (A* → "A start"); duplicates the reweight lambda instead of calling the reweight face (it needs its own node/select callbacks, but the lambda is copy-pasted at lines 432-437 vs 318-323); the `std::align` dance is subtle and unexplained; entry==exit and unreachable both return {} (ambiguous).
- the TUI-round caller pins ( the mazeguard user 's first-timer findings , now the contract notes ) : the returned path is a vector of EDGE ids , not nodes -- walk `get_edge_to(edge)` ( or the pair 's .to ) per element to recover the cell sequence ; the plain face 's distance vector is N+E long ( the tail [ N , N+E ) holds the per-EDGE tentative distances `dist[from]+w(e)` -- read [ exit ] for the node distance , not .back() ) ; the reweight `w + p(v) - p(u)` in UNSIGNED arithmetic silently wraps with a non-admissible heuristic -- consistency is the CALLER 's proof ( the banner states the contract , the arithmetic does not enforce it ) .
- style: canon (allocation discipline exemplary; naming typo)

---


### fold.hpp -- origin: fix ( the author 's draft , fixed + wired + fuzzed this round )
The equal-expression fold : one call over a [ 0 , n ) expression domain , a `std::strong_ordering` comparator decides both the rank and the equivalence ( `equivalent` = the same fold ) , the answer is the group CSR -- `traversal_result_t` with edges = the members sorted by ( comparator , id ) and nodes_index = the per-group BEGINs ( the BEGINs-only canon : the last row 's end IS the edge count , the group count is nodes_index . size ( ) ) . THE WIRED-IN : the draft shipped with a double template head ( a dead `expression_identities_t` seat ) , `var_count` for the parameter , and ssa.hpp 's include guard ( MJZ_SRC_GRAPH_ssa_FILE_ -- in any TU including both headers the second file is SILENTLY SKIPPED , the " included header " that was not ) ; all three fixed , the header rides alllib.hpp now and its own no-I standalone gate . ssa.hpp 's breakdown sibling : fold.hpp sits beside the family headers as a self-contained graph/ root header .

THE refine_by_keys COMPARISON ( the author 's ask ) : the two faces are each other 's TRANSPOSE over the same grouping problem . refine_by_keys ( equi.hpp ) : ONE refinement round over PRECOMPUTED 64-bit keys , a candidate mask ( only the candidates sort ) , the rep map in/out + the changed flag -- the caller drives rounds to the fixpoint ( the serial-numbering protocol : seed with wildcarded keys , re-serialize with the CURRENT representatives until a round answers quiet ) ; the class is rep-of-first-equal ( the lowest id in the equal-key run ) ; the answer direction is member -> class-head . the fold : ONE shot over an ARBITRARY comparator ( any total preorder -- the identity need NOT fit 64 bits : strings , trees , cross products ) , every expression groups at once , the answer direction is class -> members ( the CSR rows ) , the rows ordered by the comparator 's rank , the members ascending inside a row ( the `lhs < rhs` tie-break ) , no candidate mask and no round protocol -- a caller wanting the iterated fixpoint composes its own rounds or uses refine_by_keys . THE BRIDGE ( fuzzed in s95a ) : with cand = all-true and the identity-seeded rep map , ONE refine round 's answer IS the fold 's transpose -- rep [ m ] equals the fold row 's first member for every expression of every random key draw . the complexity pair : both O ( n log n ) at the sort ( the fold pays the comparator O ( n log n ) times + O ( n ) more at the run walk -- an expensive comparator precomputes ranks once and rides refine_by_keys instead ) ; refine sorts only the candidates , the fold always the whole domain . USE WHICH : the fold for the one-shot " which expressions are identical " question over any comparand ; refine_by_keys for the ITERATED refinement ( hash-consing / numbering rounds , its cand + changed are the round protocol ) .

#### `calculate_equal_expression_gropus(expression_count, three_way_comp_expression_indexies)` -- fold.hpp line 33
- summary: sorts the [ 0 , n ) expression ids by ( comparator , id ) , then walks the sorted run boundaries pushing each run 's BEGIN into nodes_index -- one row per equivalence class of the comparator 's `equivalent` , members ascending inside the row , rows in comparator order . the empty domain answers the empty forest ( no row , no member ) ; the lone expression answers one row { 0 } .
- complexity: derived -- O ( n log n ) comparator calls ( the sort ) + O ( n ) at the run walk ; O ( n ) output storage ( the id vector + the begins ) .
- strengths: the total-preorder generality ( the identity is the comparator , not a 64-bit serialization ) ; the BEGINs-only CSR canon ( node_count ( ) answers the group count , the row reads ride the forest 's own views ) ; the ascending members make the row 's first member the rep-of-first-equal refine agrees on ( the s95a bridge ) ; the requires-clause states the comparator contract ( the noexcept + strong_ordering convertibility ) .
- weaknesses: the comparator must be a strict weak ordering / total preorder -- an intransitive " equivalence " groups arbitrarily ( sort UB ) , and the contract is catalog-here not banner-there ( the comment-minimal ruling ) ; the name 's `gropus` spelling ( the author 's own -- a groups typo , his rename call ) ; `noexcept` on an allocating face ( the house style , refine_by_keys shares it ) ; no candidate mask ( the whole domain always groups ) and no changed flag ( no round protocol -- by design , the composition note above ) .
- style: canon ( the author 's body verbatim after the compile fixes : the tie-break lambda , the find_if run walk , the unary-plus call idiom ) .
- verified: s95 ( s95a : the refine_by_keys differential -- the rep-bridge per member , the CSR row invariants , the permutation + group-count + changed-flag pins over random key draws ; s95b : the brute stable-sort + run-walk oracle over random total preorders + the degenerate shapes -- the empty domain / the lone expression / the all-equal / the all-distinct folds ) + the no-I standalone gate ( the guard collision + the double template head + the parameter name ) .



## group 5 -- the classic combinatorics , fix-born ( opt/ : biconnect / cut / euler / flow / lca / matching / mst )

### opt/biconnect.hpp -- origin: fix
Undirected connectivity layer: one iterative Tarjan low-link DFS yields bridges, biconnected components (edge stack) and (via touch counts) articulation points, plus a definitional level-peel k-core. Style is close to canon (events kernel + plain faces, flat CSR arc-index identity, junk/self-loop guards, determinism banner); the real costs are the O(E·Δ) twin-mirror row rescans, a dead struct field, duplicated close-bcc blocks, and a hand-rolled peel stack where the canon's dedup_worklist_t folds marks+ring into one allocation. Like all six G5 files, results are returned by value -- no zero_init_*/uninit_* client-storage faces.

**codegen ( gcc-14 -O3 + clang-19 -O3 , the g5_combinatorics harness ) :** the k_biconnect kernel rides the events face ( hashing bridge/articulation callbacks ) , the bridges/articulation plain faces and the k-core peel over 2048-node symmetric rows -- the dfs is out-of-line in both compilers ( `biconnect_dfs_` 557 insns / 17 loops / 18 calls gcc , 489 / 13 clang : the iterative frame-cursor walk , one arc scan per visit , linear ) and the twin mirror + touch sweep live in `calculate_biconnectivity_events` ( gcc 's plain-face instantiation 352 insns of dense bit-unpacked record surgery -- the packed disc/low/bcc records are shifted apart field by field , no simd , the o ( e·δ ) mirror cost made visible as that unpacking volume ) . the k-core peel is its own face ( gcc 376 insns / 11 loops / 35 simd insns -- the degree/alive zero-fills vectorize , the per-level alive rescan is the banner 's own maxdeg factor ; clang 390 insns / 15 loops , no vec ) . verdict good-enough : the dfs core is a clean linear scan with zero callback call density , and both flagged costs ( the mirror rescan , the definitional peel ) are algorithmic choices , not codegen misses .

**struct biconnect_result_t** (line 60): per-arc bridge flags, per-node articulation flags, per-arc bcc id, bcc count.

#### `detail::biconnect_dfs_(graph)` -- line 76
- summary: the one-twin-skip iterative low-link DFS: bridges judged on pop (`low[u] > disc[p]`), bccs closed by popping the edge stack to the parent tree arc; articulation is NOT derived here (touch counts later).
- complexity: O(V+E) time, O(V+E) extra space (disc/low + edge_stack + frame stack) -- derived (cursor per frame, every arc scanned once).
- strengths: parallel-edge safety via the single skip_used twin skip; self loops skipped; iterative, no recursion; deterministic root/row order.
- weaknesses: the two bcc-close `while` loops are verbatim duplicates; `skip_target`+`skip_used`+`parent_edge` triple where the parent arc id alone identifies the twin . ( the dead `child_count` field -- incremented , never read -- is GONE . )
- style: canon -- detail ns, MJZ_CX_FN, noexcept, flat CSR arc ids as the only edge identity, junk `v >= n` guard.

#### `calculate_biconnectivity_events(graph, on_bridge_edge, on_articulation_node)` -- line 184
- summary: runs the DFS, mirrors bridge/bcc answers onto unwalked twin arcs by scanning the twin endpoint's row, derives articulation points as touch-count >= 2, fires events after the verdicts settle.
- complexity: DFS O(V+E); twin mirror worst O(E·Δ) -- each unresolved arc rescans the head's row (lines 209-226); touch sweep O(V+E). Derived.
- strengths: requires-clause callback contract (`{ cb(+a) } noexcept;`); settle-then-fire event discipline; `seen` stamp trick avoids per-node sets; documented fuzzer-pinned bridge-twin fix.
- weaknesses: O(E·Δ) mirror is the file's complexity bottleneck (parallel-edge stars); `seen` + `touch` two separate vectors; articulation re-derived from bcc ids although the DFS already knows root child counts.
- style: canon.
- verified: s83 ( the aaf57dd coverage round : the flag twins + the bridge/articulation stream counts )

#### `calculate_biconnectivity(graph)` -- line 261
- summary: plain face, dummies both events with no-op lambdas.
- complexity: same as the events kernel (O(V+E·Δ) worst).
- strengths: canonical thin face.
- weaknesses: none of its own.
- style: canon.

#### `calculate_bridges(graph)` -- line 269
- summary: full biconnectivity, then filters bridge arcs (both arcs of each bridge edge) into a list.
- complexity: O(V+E·Δ) via the parent kernel.
- strengths: returns flat arc ids (CSR identity).
- weaknesses: computes and discards bcc/articulation answers.
- style: canon.

#### `calculate_articulation_points(graph)` -- line 280
- summary: full biconnectivity, moves out `is_articulation`.
- complexity: O(V+E·Δ) via the parent kernel.
- strengths: move-out, no copy.
- weaknesses: pays for bridges/bcc it discards.
- style: canon.

#### `calculate_k_cores_events(graph, on_core_node)` -- line 301
- summary: definitional level peel: for k = 0,1,2,... an O(n) scan seeds a LIFO stack with alive vertices of degree <= k; popping removes them, drops neighbor degrees, re-queues newly degenerate ones; fires on_core_node(v, k).
- complexity: "O(V*maxdeg + E) worst case" (doc, line 293) -- the O(n) per-level rescan is the maxdeg factor; O(V) extra space.
- strengths: honest documented deviation from the bucket queue ("definitional is what a library wants to read"); asserts the degree invariant; symmetric rows used as the adjacency directly (no copy); events contract.
- weaknesses: hand-rolled `stack + alive` work dance -- exactly what dedup_worklist_t (use_lists.hpp lines 40-60) exists to replace (one allocation, flags folded into the ring words); O(n) alive rescan per level.
- style: partial -- the peel set should ride dedup_worklist_t; everything else canon.
- verified: s83 ( the aaf57dd coverage round : the core table twin + the per-node settle closure )

#### `calculate_k_cores(graph)` -- line 351
- summary: plain face, dummy on_core_node.
- complexity: O(V·maxdeg + E).
- strengths: canonical thin face.
- weaknesses: none of its own.
- style: canon.

---

### opt/cut.hpp -- origin: fix
Cut families around flow.hpp: Stoer-Wagner global undirected min-cut (flat n² matrix + chained supernode groups), the directed global cut as a 2(n-1) s-t min-cut sweep, exact (2^(n-1)) and greedy+local-search max-cut, Gusfield Gomory-Hu, and Picard maximum-weight closure. Overall a strong file: flat-arena discipline, move semantics, documented fuzzer fixes; the smells are the gomory-hu symmetrization's triple intermediate vectors, the O(n²) Stoer-Wagner memory, an unbounded-by-construction flip loop, weight_t(-1) "infinity" sentinels, and an `asserts(v < n)` that narrows the junk-target contract instead of tolerating it. By-value results only.

**codegen ( gcc-14 -O3 + clang-19 -O3 , the g5_combinatorics harness ) :** the file splits over three kernels -- k_cut_stoer ( the n³ sweep , n=18 ) , k_cut_maxcut ( the 2^17 brute + the greedy + the directed sweep , 128 nodes ) and k_cut_gh ( gomory-hu + the query loop + the closure , 64/128 nodes ) -- and the headline is a genuine compiler win : gcc vectorizes stoer-wagner 's flat n² group-fold into a 4x-unrolled `vpaddd` ymm loop ( 202 of the 779-insn face 's instructions are vector , 23 loops ) where clang 's stoer kernel carries 53 -- the linear pick scan beats its scalar bound on gcc . the brute enumeration inlines into gcc 's kernel ( 1067 insns with the full-csr rescan per bits word , 109 vec insns -- clang keeps it as a 319-insn face with 105 ) and the greedy face stands at 448 insns / 17 loops ; the directed sweep rides the shared dinic machinery ( `dinic_run_` 401 insns / 17 loops / 37 vec in gcc ) exactly as the flow entry describes . gomory-hu is the heavyweight ( gcc 's face 1602 insns / 61 loops with the symmetrize + n-1 flow rounds ; clang 's kernel 4783 insns / 150 loops / 303 vec -- clang inlines far more of the call chain ) and the closure face 1114 insns / 41 loops . verdict good : the stoer simd is above the theoretical scalar walk , and every per-round rebuild cost the banner flags is visible as instruction volume , not call density .

**struct global_min_cut_result_t** (line 75): cut weight + one side (char vector).
**struct max_cut_result_t** (line 79): achieved weight + one side.
**struct gomory_hu_tree_t** (line 83): parent + weight arrays, node 0 rooted.
**struct max_closure_result_t** (line 571): int64 weight + in_closure mask.

#### `calculate_global_min_cut_undirected_events(graph, weight_of_edge, on_phase_weight)` -- line 94
- summary: Stoer-Wagner: n-1 maximum-adjacency phases over a flat n·n weight matrix; group_head/tail/next chains snapshot the isolated supernode in O(1) splices; folds `last` into `prev` each phase.
- complexity: O(n³) time, O(n²) extra space (doc lines 39-40; the pick scan is O(n) per add, O(n²) per phase) -- quote/derived agree.
- strengths: one flat matrix row (documented: the port's jagged rows are gone); chain-splice snapshots instead of per-phase copies; deterministic node-order tiebreak for the arbitrary first pick; on_phase_weight streams.
- weaknesses: O(n²) memory even on sparse input; linear pick scan (no heap/bucket -- the sparse-graph maximum-adjacency order stays the author 's perf call); ` assert ( v < n ) ` at the pick rejects junk targets rather than skipping them (contract narrowing every sibling honors by skip) . the ` weight_t ( -1 ) ` infinity sentinel is GONE -- the directed sibling 's have_best flag owns the first-cut arm now ( no aliasing question at weight_t max ) .
- the SIDE convention ( the competition 's aqueduct find , the family 's two faces spell it OPPOSITELY ) : `calculate_global_min_cut_undirected` answers the side of the LAST-isolated supernode -- `side[0]` is 0 unless node 0 IS the supernode 's side -- while `calculate_st_min_cut` answers `source_side` with the SOURCE on 1 by construction ; a fuzzer mixing the two bleeds every check . read the member 's name , not the shape .
- style: canon except the junk-target assert (partial).

#### `calculate_global_min_cut_directed_events(graph, capacity_of_edge, on_cut_candidate)` -- line 205
- summary: fixes s = 0; for each other t runs min cut (s,t) and (t,s), keeps the cheapest; the realizing source side is kept with its weight (documented fuzzer fix, lines 241-245).
- complexity: 2(n-1) Dinic max-flows => O(n·V²E) worst -- derived from the flow kernel's O(V²E).
- strengths: correct side/weight pairing via `std::move(cut.source_side)`; have_best instead of a sentinel; on_cut_candidate streams both directions.
- weaknesses: nothing is reused across the 2(n-1) runs (residual rebuilt every call); Hao-Orlin's single-sweep would drop a factor of n.
- style: canon.

#### `calculate_max_cut_bruteforce(graph, weights)` -- line 263
- summary: exact max cut by enumerating 2^(n-1) side assignments (node 0 pinned to side 0), counting every crossing arc at its own weight (directed cut; symmetric input doubles, documented).
- complexity: O(2^(n-1) · E) time, O(V) extra -- derived; asserts n <= 31.
- strengths: plain range face kept deliberately (banner: "the exact enumeration has no moment worth streaming"); deterministic; junk/self loops skipped.
- weaknesses: full CSR rescan per bits word (no gray-code delta); weight re-read per arc via raw iterator arithmetic.
- style: partial -- no events face, but the banner justifies it; range-of-weights input instead of the callback face.

#### `calculate_max_cut_greedy_events(graph, weight_of_edge, on_node_flip)` -- line 313
- summary: derandomized greedy placement (each node joins the side maximizing crossing weight against placed nodes, >= half optimum alone) then round-robin first-improvement flips until stable; incident tallies ride one flat count-then-fill CSR holding both directions of every arc.
- complexity: greedy O(V+E); each flip pass O(V+E); pass count is a strictly-increasing value ratchet (finite lattice) -- no polynomial bound claimed or present. Derived.
- strengths: flat CSR (begins/adj/adj_w) replaces the port's two jagged copies; both-direction tallies (documented asymmetry fix); on_node_flip streams the local search; half-optimality guarantee of the greedy stage.
- weaknesses: adj + adj_w + begins + fill = four vectors where packed (target,weight) pairs or the canon's single-arena discipline would do; every pass rescans all vertices even when only flipped neighbors can change.
- style: canon.
- verified: s83 ( the aaf57dd coverage round : the weight/side twin + the flip ratchet bound ( the flip count <= the pair total ) )

#### `calculate_gomory_hu_tree_events(graph, weight_of_edge, on_tree_edge)` -- line 427
- summary: Gusfield: symmetrizes the u<v arcs into a flat CSR with an edge_of_arc back-map, then n-1 rounds of st-min-cut (i, parent[i]) with re-parenting of the i-side members.
- complexity: n-1 max flows on the 2m-arc symmetrized graph => O(n·V²E_sym) worst -- derived; space O(V+m) + the sym triples.
- strengths: one flat CSR, weight callback chains through edge_of_arc (no caps copy -- documented); on_tree_edge streams (node, parent, cut weight); re-parent rule correct and documented.
- weaknesses: sym_from/sym_to/sym_edge (lines 447-460) are pure intermediate vectors -- the count pass could walk graph rows directly (the closure builder 24 lines later does exactly that); three wasted allocations.
- style: canon.
- verified: s83 ( the aaf57dd coverage round : the parent/weight twins + the tree-edge stream )

#### `gomory_hu_query(tree, u, v)` -- line 513
- summary: min-cut(u,v) = minimum tree-edge weight on the unique path; walks both nodes up to their common ancestor by depth, folding the running minimum.
- complexity: O(n) worst per query (depth_of walks parent chains to root 0) -- derived.
- strengths: pure constexpr query; lift lambda folds the min on the a-side.
- weaknesses: depth recomputed per query (two full root walks); the b-side fold (lines 548-553) duplicates lift instead of calling it.
- style: canon.

#### `calculate_maximum_weight_closure_events(graph, node_weight_of)` -- line 577
- summary: Picard reduction: source n feeds positives, negatives drain to sink n+1, requirement arcs at inf = pos_sum+1; closure = source side of the min cut, weight = pos_sum - cut.
- complexity: one Dinic run on V' = n+2, E' = E + n arcs => O(V²E') worst -- derived; space O(V+E').
- strengths: count-then-fill flat CSR built in one ordered pass with per-row cursors (rows may fill in any order -- documented); int64 floor consistent with min_cost_flow; inf = pos_sum+1 provably never cut.
- weaknesses: edges + caps + fill + node_w + begins = five vectors; caps rides a parallel arena whose only consumer is a lambda -- packable.
- style: canon.
- verified: s83 ( the aaf57dd coverage round : the weight/in-closure twins )

#### `calculate_global_min_cut_undirected(graph, weights)` -- line 667
- summary: range face, binds an iterator lambda for weights, dummies on_phase_weight.
- complexity: kernel's O(n³).
- strengths: canonical iterator-binding face.
- weaknesses: unsigned weight_t only (vs bruteforce's integral) -- mild asymmetry.
- style: canon.

#### `calculate_global_min_cut_directed(graph, caps)` -- line 680
- summary: range face for the directed sweep; dummies on_cut_candidate.
- complexity: O(n·V²E) via the sweep.
- strengths: canonical face.
- weaknesses: none of its own.
- style: canon.

#### `calculate_max_cut_greedy(graph, weights)` -- line 694
- summary: range face; dummies on_node_flip.
- complexity: greedy + flip passes as in the kernel.
- strengths: canonical face.
- weaknesses: none of its own.
- style: canon.

#### `calculate_gomory_hu_tree(graph, weights)` -- line 708
- summary: range face; dummies on_tree_edge.
- complexity: n-1 max flows.
- strengths: canonical face.
- weaknesses: none of its own.
- style: canon.

#### `calculate_maximum_weight_closure(graph, weights)` -- line 721
- summary: range face; binds node weights (signed, int64-converted).
- complexity: one max flow.
- strengths: canonical face.
- weaknesses: none of its own.
- style: canon.
- verified: s83 ( the aaf57dd coverage round : the plain face vs the events twin , the pair-keyed weights )

---

### opt/euler.hpp -- origin: fix
Hierholzer circuits and paths, directed and undirected, on one shared iterative pop-append-reverse walker; the undirected twin consumption walks the "first unused opposite arc" discipline (parallel edges and self-loop twins behave). Degree pre-checks carry well-documented fuzzer-pinned fixes (own-row degree counting, loop-only starts). The one real cost: twin consumption is a linear row rescan per walked edge -- O(E·Δ) walks -- where flow.hpp's arc-pair identity is the library's own O(1) answer. Good dsu.hpp reuse for the one-piece test; by-value results only.

**codegen ( gcc-14 -O3 + clang-19 -O3 , the g5_combinatorics harness ) :** the k_euler_dir / k_euler_und kernels ride the circuit + path faces ( events and plain ) over 1024-node unions of three permutation cycles -- the runs verified live ( directed circuit ok , 3072-arc tour ; undirected path ok , 3071 , two odd nodes ) . the walker core is as tight as the twin-rescan design allows : the consume-twin inner loop is two loads + two compares per row slot ( the used byte , then the target word ) with the tour push_backs inlined ( gcc 's `euler_walk_undirected_` 581 insns / 13 loops / 12 calls , clang 's 550 / 9 loops ; the directed twin 397 / 377 insns ) -- the o ( e·δ ) rescan compiles to its two-load minimum , nothing wasted inside it . the one-piece dsu pre-check is a real fraction of the per-call cost ( `euler_one_piece_` 341 insns / 22 loops gcc , 411 / 23 clang -- and gcc instantiates one copy per face site , eight across the two kernels ) , and the degree pre-checks are the fuzzer-pinned own-row pass , one linear scan . verdict good-enough : the walk is clean scalar work and every extra cost cited ( the twin rescan , the per-face dsu ) is the file 's own documented design , not a compiler miss .

**struct euler_result_t** (line 61): ok flag, first_node, tour arcs in walk order.

#### `detail::euler_one_piece_(graph, has_edge)` -- line 71
- summary: weak connectivity over arc endpoints via disjoint_set_union_t; sets the has_edge out-mask; all edge-holding nodes must share a root.
- complexity: O(V+E·α(V)) ~ O(V+E), O(V) extra -- derived.
- strengths: reuses dsu.hpp instead of hand-rolling; self loops neutral; junk targets skipped.
- weaknesses: the `parent_then_rank.assign(n,0); init(n)` dance is repeated verbatim in mst.hpp (twice) -- no shared make/init helper; has_edge is an out-param of an internal helper (fine, but a stamp-free shape would be tidier).
- style: canon (kernel reuse is exactly the canon's ask).

#### `detail::euler_walk_directed_(graph, start, edges)` -- line 106
- summary: the directed Hierholzer walk: cursors row per node, walk_nodes/walk_edges stacks, pop-append, final reverse.
- complexity: O(V+E) time, O(V+E) scratch -- derived.
- strengths: iterative; one walker serves circuit and path faces; junk targets consumed silently (cursor already advanced).
- weaknesses: two parallel stacks where a (node,arc) frame would halve the pushes (micro).
- style: canon.

#### `detail::euler_consume_twin_(used, graph, u, e)` -- line 141

> THE TWIN-PAIRING WITNESS ( the competition 's ferryloop find ) : the tour
> 's arc ids come from EITHER side of a bridge ( parallel spans collide on
> canonical pairs ) -- " every span exactly once " can only be verified by
> replaying the lib 's own first-unused pairing walk , not by matching ids
> against a canonical list .
- summary: marks arc e used and its twin: the FIRST unused opposite arc in the twin row (parallel arcs pair independently; a self loop's twin is the next self arc) -- the greedy pairing IS the documented contract .
- complexity: O(deg(v)) per consumed arc -- the row rescan .
- strengths: the plainest correct pairing; parallel + self-loop safe.
- weaknesses: the O ( V + E·Δ ) walk cost . a PRECOMPUTED twin_of_arc table ( O ( E ) build ) would NOT preserve the contract : on parallel arcs the table pairs globally-row-major while the walk pairs first-unused-at-consumption -- the OBSERVED TOURS differ ( both valid ) -- the table is a behavior change , the author 's call .
- style: canon.

#### `detail::euler_walk_undirected_(graph, start, edges)` -- line 163
- summary: the undirected walker: same pop-append-reverse dance with a used mask; each advanced arc eats its twin via euler_consume_twin_.
- complexity: O(V + E·Δ) -- derived (one consume rescan per walked edge).
- strengths: self-loop and parallel-edge behavior documented; junk arcs/targets skipped.
- weaknesses: inherits the O(E·Δ) twin rescan; inner while-with-break restarts the outer loop per advance (correct, slightly awkward shape).
- style: partial (via the twin rescan).

#### `detail::euler_stream_events_(edges, on_edge_walked)` -- line 204
- summary: fires on_edge_walked(+e) for each tour arc in walk order.
- complexity: O(E).
- strengths: the tour IS the event stream (banner's stated design).
- weaknesses: none.
- style: canon.

#### `calculate_eulerian_circuit_directed_events(graph, on_edge_walked)` -- line 213
- summary: checks in==out per node and one-piece, walks from the lowest-id node with an out-arc (empty graph: start 0, ok), streams the tour.
- complexity: O(V+E) time, O(V+E) extra -- derived.
- strengths: fail-fast degree check (no partial tours, ok=false contract); deterministic start rule; events fired once from the finished tour.
- weaknesses: indeg/outdeg two vectors where one delta array would do.
- style: canon.
- verified: s83 ( the aaf57dd coverage round : the events-vs-plain twin + the walk stream == the tour )

#### `calculate_eulerian_path_directed_events(graph, on_edge_walked)` -- line 254
- summary: exactly one start (out-in==1) and one end (in-out==1), rest balanced, one-piece, walk from start; the all-balanced case delegates to the circuit face (events forwarded exactly once).
- complexity: O(V+E) -- derived (double in the delegation case: degrees recomputed inside the circuit call).
- strengths: delegation re-fires events through the circuit face without double-streaming; junk targets skipped in the degree pass.
- weaknesses: the delegation path recomputes the degree pass.
- style: canon.

#### `calculate_eulerian_circuit_undirected_events(graph, on_edge_walked)` -- line 309
- summary: even-degree check via u's own row (documented fuzzer fix: cross-increment would double-count in the pair representation), one-piece, start = lowest-id node holding any edge including loop-only nodes; walk + stream.
- complexity: O(V+E·Δ) via the walker; checks O(V+E) -- derived.
- strengths: exemplary bug-story comments; loop-only start fix documented; same settle discipline.
- weaknesses: none beyond the walker's twin rescan.
- style: canon.

#### `calculate_eulerian_path_undirected_events(graph, on_edge_walked)` -- line 353
- summary: at most two odd degrees (else fail -- one odd alone is impossible by the handshake lemma but guarded anyway), one-piece, start = odd_a; the ALL-EVEN case DELEGATES to the circuit face verbatim ( the directed path sibling 's shape -- the circuit owns the any-edge start rule + the walk ).
- complexity: O(V+E·Δ) via the walker -- derived.
- strengths: correct 0-or-2 rule; the delegation kills the duplicated start-pick loop + the half-dead `start` variable the catalog flagged .
- weaknesses: none left at this face -- the walker 's twin rescan rides euler_consume_twin_ 's documented contract .
- style: canon ( the directed sibling 's delegation shape , now mirrored ).

#### `calculate_eulerian_circuit_directed(graph)` -- line 405
- summary: plain face, dummy event.
- complexity: O(V+E).
- strengths: canonical thin face.
- weaknesses: none.
- style: canon.

#### `calculate_eulerian_path_directed(graph)` -- line 412
- summary: plain face, dummy event.
- complexity: O(V+E).
- strengths: canonical thin face.
- weaknesses: none.
- style: canon.

#### `calculate_eulerian_circuit_undirected(graph)` -- line 419
- summary: plain face, dummy event.
- complexity: O(V+E·Δ).
- strengths: canonical thin face.
- weaknesses: none.
- style: canon.

#### `calculate_eulerian_path_undirected(graph)` -- line 426
- summary: plain face, dummy event.
- complexity: O(V+E·Δ).
- strengths: canonical thin face.
- weaknesses: none.
- style: canon.

---


### opt/lca.hpp -- origin: fix
The LCA-of-any-tree query structure ( this round 's ask , the author 's 816242b routing : opt/ , any tree ) : the Bender-Farach euler-tour + pm1-RMQ reduction -- the author 's own sketch verbatim , " convert the tree into an array of elem and convert the elem array into minimum subarray " . one virtual root gathers the roots ( multi-root forests included , the separator seat keeps the tour strictly +-1 ) , the tour streams through a callback face , and the query structure answers common_ancestor ( u , v ) in strict O ( 1 ) with O ( n ) total space ( blocks of width ~ log2 ( L ) /2 , per-pattern in-block argmin tables , a sparse table over the block minima ) . the dominator reading : the idom array IS the parents array ( roots self , unreachable none ) -- the least common dominator of two nodes is the dominator tree 's LCA , answered O ( 1 ) ; the ssa_linear_analysis copy.hpp draft 's own " use LCA ( args ) " note is this file 's raison d 'etre . the junk parents decode is guarded ( none / past-n out ; a parents cycle is unreachable from the virtual root ; parent == n is the root seat ) .

**struct lca_query_t** ( line 67 ) : two vectors ( the flat arena -- first_occ | tour nodes | tour depths | block minima | block sparse | type ids , plus the per-pattern tables ) , six scalars , the O ( 1 ) common_ancestor method ; the internals are named seat-offset bases ( block_min_base_ / sparse_base_ / type_ids_base_ ) -- the round 's own caught bug ( an n + L + 2B vs n + 2L + B layout swap between the maker and the accessors , caught by the standalone seat before any integration ) is why the three bases are named members now .
- verified: s100 ( the cfg pair differential against the CHK walk-up oracle -- every pair , the unreachable + cross-entry none seats ; the events laws -- the +-1 invariant , the 2r-1 length law , the first-occurrence depth ; the junk parents decode against the chain-walk oracle + the rebuild determinism ) + the lca battery suite ( the 18th ) + the pre-integration 1.76M-check ASAN+UBSAN differential .

#### `common_ancestor(lhs_node, rhs_node)` -- lca_query_t , line 130
- summary: the O ( 1 ) query : the two first occurrences bracket the range , the leftmost minimum-depth seat 's node is the answer ; same-block through the pattern table , the crossing spans through the two partial-block pattern lookups + the sparse table over the inner blocks ; the virtual-root seat answers none ( no common ancestor below it ) .
- complexity: O ( 1 ) strict -- one to three table lookups .
- strengths: deterministic leftmost tie-break ; the junk guards ( out-of-range + out-of-forest nodes answer none ) .
- weaknesses: none observed .
- style: canon ( the doc banner carries the whole reduction , the guards , the determinism notes ) .

#### `for_each_lca_euler_tour_seat(parents, on_seat)` -- line 269
- summary: the events face : builds the virtual-rooted children CSR from the parents array ( make_forest_given_parents_includes -- the existing canon kernel ) , walks the euler tour , streams ( node , depth ) per seat , returns the tour length ( 2r-1 over the reachable r ) .
- complexity: O ( n ) time + O ( n ) transient scratch ( the CSR + the walk stacks ) -- derived .
- strengths: the tour IS the event stream ( the euler.hpp design ) ; the junk decode contract rides the includes filter .
- weaknesses: allocates the CSR + the walk arrays per call ( the maker builds its own -- this face is the streaming shape , not the builder ) .
- style: canon .
- verified: s100 ( the +-1 invariant + the 2r-1 law on every draw , both the cfg idoms and the junk parents seats ) .

#### `make_lca_query(parents)` -- line 286
- summary: the builder : the CSR + the reachability count , the exact-sized arena , the walk writes first_occ / tour / depths in place , then the block decomposition ( the patterns collected + sorted + unique , the per-pattern in-block tables , the sparse build over the block minima ) .
- complexity: O ( n ) time and space ( the pattern sort O ( B log B ) , B = L / b ; the table fill O ( T b^2 ) with T <= min ( B , 2^ ( b-1 ) ) ~ sqrt ( L ) ) -- derived .
- strengths: ONE arena + ONE tables vector ( two allocations ) ; exact sizing , no over-allocation ; the asserts pin the seat count .
- weaknesses: the walk 's per-node slot / depth arrays are per-builder scratch ( could ride the arena -- the calculate_dominators_from_entry ret-as-arena precedent ) .
- style: canon ( the allocation-optimization rule ) .
- verified: s100 + the battery suite .

#### `make_lca_query_given_dominators(immediate_dominators)` -- line 404
- summary: the dominator face : the idom array feeds make_lca_query verbatim ( the parents contract is the idom encoding : roots self , unreachable none ) -- the answers are the least common dominators of the pair .
- complexity: the same O ( n ) build , O ( 1 ) per query .
- strengths: no conversion layer at all ( the encodings already coincide -- the banner documents the mapping ) .
- weaknesses: none .
- style: canon ( the thin naming face ) .
- verified: s100 ( the cfg seat rides it as the same-call identity ) + the battery 's dominators-integration seat .

#### `detail::make_virtual_root_children_forest_ / for_each_euler_seat_impl_ / count_virtual_root_reachable_` -- lines 177 / 201 / 240
- summary: the junk-guarded CSR build ( the roots re-parented onto the virtual root seat n ) , the shared iterative seat walker ( every node appended on entry , the parent appended again on every child return , the virtual root 's own return never appended ) , the reachable count that sizes the arena .
- complexity: O ( n ) each -- derived .
- strengths: one walker serves the events face and the maker ; the +-1 property holds by construction ( the separator seat between the real trees ) .
- weaknesses: the walker 's slot / depth vectors could share one allocation ( micro ) .
- style: canon .
- verified: s100 ( through both public faces ) .

---

### opt/flow.hpp -- origin: fix
Dinic max-flow over a residual arc-pair skeleton (arc 2i / twin 2i^1 -- the library's canonical flat edge identity, done right), the s-t min cut read off the final residual, and SSP min-cost flow (Bellman-Ford-seeded potentials + reduced-cost Dijkstra). The skeleton and the events contracts are canon; the smells are redundant endpoint caches, two hand-rolled BFS/reachability walks that search.hpp/dedup_worklist_t should own, a 146-line min-cost monolith duplicating dijkstra.hpp/distances.hpp kernels, and -- as read -- no junk-target guard anywhere in the residual build (every sibling file skips `v >= n`; this file indexes with it). By-value results only.

**codegen ( gcc-14 -O3 + clang-19 -O3 , the g5_combinatorics harness ) :** the k_flow kernel rides the events faces + the range faces of max-flow / st-min-cut over 384-node random caps and the min-cost seat over a 384-node dag with signed costs ( the bf seed genuinely negative-cost-active , no cycles ) . `dinic_run_` stands out-of-line in both ( gcc 401 insns / 17 loops / 13 calls / 37 vec -- the level/queue zero-fills vectorize while the bfs level walk and the blocking-flow cursor walk stay scalar row scans ; clang keeps a 317-insn instantiation per caller , 6 loops each ) with the on_augmentation callbacks inlined ; the reachable-side cut dfs is its own 151-161-insn face and the crossing-edge sort is the o ( e log e ) tail . the min-cost monolith is the file 's codegen weight : gcc keeps it as a 1316-insn / 52-loop / 104-vec face ( the bf seed + one reduced-cost dijkstra per augmentation , the push_heap/pop_heap sifts inlined ) while clang inlines the whole body into its 4656-insn kernel -- same work , different shape . verdict good-enough : the dinic loops are clean linear scans with zero callback call density , and the monolith 's instruction volume is the banner 's own " hand-rolls what dijkstra.hpp owns " finding made measurable -- a structure cost , not a compiler miss .

**struct max_flow_result_t** (line 59): flow value, per-input-edge net flow, min-cut source side.
**struct st_min_cut_result_t** (line 309): cut weight, source side, sorted crossing input edge ids.
**struct min_cost_flow_result_t** (line 358): flow, int64 cost, per-edge flow.
**concept flow_cap_c** (line 68): unsigned integral or a uintN fixed width (tag-type detection).

#### `detail::residual_graph_t::arc_tail(arc) / arc_cap(arc) / arc_push(arc, f) / arc_row_begin(node) / arc_row_end(node)` -- lines 85 / 88 / 91 / 96 / 99
- summary: five terse accessors; arc_push asserts headroom and moves f to the twin.
- complexity: O(1) each.
- strengths: the 2i/2i^1 identity makes twins arithmetic, zero tables.
- weaknesses: none.
- style: canon.

#### `detail::residual_graph_t::make(graph, capacity_of_edge)` -- line 105
- summary: caches edge_from/edge_to per input edge, count-then-fills per-node arc rows (each row's arcs ascending by edge id -- documented), assigns forward headroom = capacity, twin = 0.
- complexity: O(V+E) time, O(V+E) space -- derived.
- strengths: pure flat CSR arenas; deterministic row fill; parallel edges legal (each its own pair).
- weaknesses: edge_from/edge_to duplicate arc_to[2i^1]/arc_to[2i] for the struct's whole lifetime -- 2E redundant words . the junk-target gap is CLOSED the cut.hpp way : ` assert ( e . from < node_count && e . to < node_count ) ` at the edge collection -- the clean-rows contract stated where it burns ( the row bounds below ) , debug-gated like every sibling assert , the fuzz generators hold the contract for flow by their own note .
- style: partial -- the redundancy ; the rest canon .

#### `detail::residual_graph_t::reachable_side(entry)` -- line 148
- summary: DFS from entry over positive-headroom arcs, marking the reachable side (the min cut's source side).
- complexity: O(V+E) time, O(V) marks + stack -- derived.
- strengths: correct cut read-off; simple.
- weaknesses: hand-rolled `stack + side` marks dance -- the exact pattern dedup_worklist_t (use_lists.hpp 40-60) replaces with one allocation.
- style: partial -- hand-rolled worklist.

#### `detail::dinic_run_(res, source, sink, on_augmentation)` -- line 171
- summary: repeated phases: BFS levels over positive-headroom arcs, then one blocking flow via per-node cursors and a path vector with retreat-to-first-saturated-arc; fires on_augmentation per pushed path.
- complexity: "O(V^2 E) worst case" (doc line 279); allocations (level/queue/cursor/path) reused across phases.
- strengths: textbook-correct iterative Dinic; deterministic; guards junk source/sink; event per blocking-flow path.
- weaknesses: hand-rolled BFS queue + level array (search.hpp's breadth-first levels kernels exist but are basic_forest_t-shaped -- needs a row-range generalization); no early sink-level stop noted in the BFS (it settles everything).
- style: partial -- the BFS is a hand-roll a shared kernel should own.

#### `detail::edge_flows_of_(res, capacity_of_edge)` -- line 252
- summary: net per-edge flow = capacity(i) - headroom(2i).
- complexity: O(E).
- strengths: the documented cancellation argument makes the subtraction sound.
- weaknesses: re-queries the capacity callback (fine for tables, repeated for expensive callbacks).
- style: canon.

#### `detail::flow_value_of_(res, capacity_of_edge, sink)` -- line 274
- summary: net value crossing into the sink: inflow minus outflow -- ONE pass over the SINK 's own arc row ( every crossing edge seats one arc there : the forward arc when it leaves , the backward twin when it enters ) , each edge 's flow read off its forward arc . the OUT-OF-RANGE sink answers 0 through the dinic twin 's own bail -- the row-bounds read ( `arcs_of_node[sink+1]` ) of a sink `>= node_count` walks OOB ( the s59 degenerate probe 's `(0,5,lone_g)` call made it a heap-use-after-free that detonated layout-dependent -- the seed 11245133385856 segfault , the ASAN proof , the guard rides the value pass now ) .
- complexity: O(deg(sink)) -- the sink 's row only .
- strengths: independent of the push bookkeeping (derives from the residual); the row-only scan answers in the row 's size instead of the edge count ; the OOR-sink guard carries the dinic kernel 's own early-bail contract to the value pass .
- weaknesses: none.
- style: canon.

#### `calculate_maximum_flow_events(source, sink, graph, capacity_of_edge, on_augmentation)` -- line 284
- summary: make residual, dinic_run_, report value + per-edge flows + cut side.
- complexity: O(V²E) doc; O(V+E) build.
- strengths: clean assembly; requires-clause contracts; asserts(source != sink).
- weaknesses: inherits the residual's junk gap.
- style: canon (modulo kernel items).
- verified: s83 ( the aaf57dd coverage round : the flow twin + the augmentation sum == the flow )

#### `calculate_st_min_cut_events(source, sink, graph, capacity_of_edge, on_augmentation)` -- line 316
- summary: the max flow, its source side, and the sorted list of input edges crossing S->T.
- complexity: O(V²E) + O(E log E) for the sort -- derived.
- strengths: weight == flow invariant pinned by the fuzzer (documented); sorted deterministic cut list; forwards on_augmentation.
- weaknesses: crossing-edge scan walks ALL rows (both endpoints of every edge) rather than only source-side rows; `source_side[v]` indexes with junk targets unchecked (same junk gap); the final sort is needed only because rows interleave ids.
- style: partial (junk gap).
- verified: s83 ( the aaf57dd coverage round : the weight + side twins )

#### `calculate_min_cost_flow_events(source, sink, graph, capacity_of_edge, cost_of_edge, flow_limit, on_augmentation)` -- line 365
- summary: successive shortest paths: one Bellman-Ford seeds potentials (negative costs legal, negative cycles asserted out), then per augmentation a Dijkstra over reduced costs on a lazy-deletion binary heap, bottleneck push capped by flow_limit, potential update folding dist into reached nodes; cost accumulates dist[sink] + pot[sink] - pot[source] per unit.
- complexity: "O(F * E log V) over the whole run for integral capacities" (doc lines 348-349) -- one Dijkstra per augmentation.
- strengths: Johnson's trick with a documented invariant; (dist,node) heap tiebreak = determinism; heap/dist/parent vectors reused across augmentations; int64 floor documented; flow_limit = none_v sentinel per canon.
- weaknesses: 146-line monolith; the reduced-cost Dijkstra hand-rolls what dijkstra.hpp/distances.hpp own (repo kernels), and the BF seed hand-rolls a Bellman-Ford; heap management via push_heap/pop_heap lambdas is verbose; `unreached_v = 0x7fffffffffffffff` literal INT64_MAX; inherits the junk-target gap in arc_to indexing.
- style: partial -- big hand-rolled sub-algorithms the repo already ships.
- verified: s83 ( the aaf57dd coverage round : the flow + cost twins )

#### `calculate_maximum_flow(source, sink, graph, caps)` -- line 527
- summary: range face; iterator-bound capacities, dummy event.
- complexity: O(V²E).
- strengths: canonical face.
- weaknesses: none of its own.
- style: canon.

#### `calculate_st_min_cut(source, sink, graph, caps)` -- line 541
- summary: range face; dummy event.
- complexity: O(V²E + E log E).
- strengths: canonical face.
- weaknesses: none of its own.
- style: canon.

#### `calculate_min_cost_flow(source, sink, graph, caps, costs, flow_limit)` -- line 556
- summary: range face; binds caps + costs iterators, forwards flow_limit, dummy event.
- complexity: O(F·E log V).
- strengths: canonical face; none_v default for flow_limit.
- weaknesses: none of its own.
- style: canon.

---

### opt/matching.hpp -- origin: fix
The matching set: Hopcroft-Karp and Kuhn share one policy-parametrized iterative augmenting walk (`descend` predicate -- an elegant factoring), König's cover read-off, Dilworth's minimum path cover over the split graph via callbacks (no copy), and Edmonds' blossoms contracted fully in place (base union-find + re-pointed parents, no rebuilds). The headline risk as read: the Hopcroft-Karp layered policy has no per-phase consumption marks, so the banner's O(E√V) is not enforced -- a failing phase can enumerate layered-DAG paths; the Kuhn sibling is safe (per-root visited). Also a dead +1 slot in Kuhn's visited, and a hand-rolled union-find in blossoms that dsu.hpp could grow into. By-value results only. (THE STANDALONE-INCLUDE FIX -- the diverse-round oncall user found the header used `none_v` 30 times but never included `graph/opt/base.hpp`, so a lone `#include "graph/opt/matching.hpp"` died inside the library; the include is added and the standalone TU verified.)

**codegen ( gcc-14 -O3 + clang-19 -O3 , the g5_combinatorics harness ) :** the k_match_bip kernel rides the hk + kuhn events faces ( hashing augment callbacks ) , their plain faces and koenig 's cover over a 512x512 relation seeded with none_v junk slots , and k_match_general rides the blossom events face over 384-node symmetric rows plus the dilworth path cover over a 160-node dag . the one-walk factoring survives codegen in the prettiest way : clang keeps `bipartite_augmenting_walk_` as a single 459-insn / 8-loop symbol called by both engines ( hk events 320 insns / 11 loops , kuhn events a 123-insn thin shell ) while gcc inlines the walk into each engine ( hk 651 insns / 24 loops , kuhn 502 / 22 ) -- same body , two shapes , both with the junk-skip compare folded into the walk 's heart and zero per-augment calls . the blossom contracts fully in place as advertised : gcc inlines the whole engine into a 2392-insn / 121-loop / 310-jcc kernel ( the in-place re-pointing is branchy by nature ) while clang keeps its `blossom_solve_` standalone ; the path cover rides the hk engine + the chain rebuild ( clang 's face 405 insns / 11 loops ) . verdict good : the policy predicate descends to plain compares and no seat anywhere shows as a call ; the branch density is the algorithms ' own .

**struct bipartite_matching_result_t** (line 72): right_of_left / left_of_right (none_v free) + size.
**struct maximum_matching_result_t** (line 77): mate vector (none_v unmatched) + size.
**struct min_path_cover_result_t** (line 501): succ_of + paths packed in a traversal_result_t CSR.

#### `detail::bipartite_augmenting_walk_(ret, root, right_count, right_of_slot, slot_count, descend, on_augment, frame_node, frame_cursor, trail)` -- line 91
- summary: the shared iterative (left, cursor) frame-stack alternating walk; on a free right it re-pairs the whole trail and fires on_augment per pair; frames/trail are caller scratch, reused across roots.
- complexity: O(V+E) per root when the policy consumes (Kuhn); with a non-consuming policy the walk can re-frame the same left via different parents -- bounded only by the policy (see HK entry).
- strengths: one walk serves both engines; junk slots skipped (`r >= right_count`); iterative (recursion kept explicit, per banner); trail re-pair + event reporting unified.
- weaknesses: no built-in re-frame guard -- correctness of the complexity rests entirely on the policy predicate; the backtrack's conditional trail pop (line 109-110) is subtle.
- style: canon.

#### `calculate_maximum_bipartite_matching_events(left_count, right_count, right_of_slot, slot_count, on_augment)` -- line 141
- summary: Hopcroft-Karp: BFS layers from free lefts over matched alternations, then one layered walk per free left per phase; repeat until a phase augments nothing.
- complexity: banner claims "O(E sqrt(V))" (lines 38-39). As read this is NOT enforced: `layered_descend` (line 193) only checks `dist[l2] == dist[l]+1` and marks nothing, so a left can be framed many times per phase and a failing root enumerates layered-DAG paths (worst-case super-linear, path-counting in the layers); the phase count itself stays O(√V). Uncertainty: derived from reading, not executed.
- strengths: layers shared with the walk through dist; queue/dist reused; events per re-pair; junk slots skipped in the BFS too.
- weaknesses: the missing consumption mark (the standard fix is `dist[l2] = -1` when a frame exhausts, or a per-phase visited on rights); bfs_layers builds the full alternation closure instead of stopping at the first layer holding a free right (wasted depth AND deeper walk targets).
- style: partial -- doc's complexity contract not enforced by the code.

#### `calculate_maximum_bipartite_matching_kuhn_events(left_count, right_count, right_of_slot, slot_count, on_augment)` -- line 218
- summary: Kuhn: per free left one walk with `once_descend` visited marks on rights (reset per root).
- complexity: "O(V*E)" (doc line 39) -- enforced: each right visited once per root.
- strengths: the visited marks ARE the consumption the HK face lacks; kept deliberately as the fuzzer's cross-check (banner).
- weaknesses: `visited(right_count + 1)` -- the +1 slot is dead (r >= right_count is skipped before any access).
- style: canon.
- verified: s83 ( the aaf57dd coverage round : the table twin + the augment-pair validity )

#### `calculate_bipartite_minimum_vertex_cover(left_rows, right_count, matching)` -- line 268
- summary: König read-off: alternating reachability Z from free lefts (zl/zr marks + stack), cover = (L \ Z_L) ∪ (Z_R) packed into one char vector.
- complexity: O(V+E) time, O(V) marks -- derived.
- strengths: reads the caller's rows directly (documented: the port's container copy is gone); |cover| == |matching| duality pinned (banner).
- weaknesses: hand-rolled stack + two mark vectors (a work+marks dance; dedup fits only one flag family, so partial); no events face (justified: a read-off, not a search).
- style: partial -- hand-rolled sweep; plain-range input otherwise canon.

#### `detail::blossom_solve_(graph, mate, on_augment)` -- line 331
- summary: Edmonds' general matching: per exposed root an alternating BFS; even-even arcs close blossoms contracted IN PLACE (base_ union-find, re-pointed p_ along the cycle, odds queued); token-marked LCA; augment re-pairs along p_ chains, firing on_augment per pair. (the free/unmatched sentinel is the family `none_v`.)
- complexity: "O(V^2 * E) worst case -- library scale by design" (doc line 326).
- strengths: no graph rebuilds ever (the banner's design goal); stable-pointer threading through nested blossoms (documented blossom lemma); mark_ token trick avoids clearing marks per LCA; queue reused across roots; junk slots and self loops handled (find_ equality and `w >= n`).
- weaknesses: hand-rolled union-find (base_/find_ with path halving) -- justified only by fold-into-specific-base semantics disjoint_set_union_t lacks; a ~130-line lambda nest (step_up_/lca_/melt_/augment_); lca_/melt_ re-walk chains (the V² factor).
- style: partial -- custom UF + monolithic body; naming, iterativeness, events all canon.

#### `calculate_maximum_matching_events(graph, on_augment)` -- line 468
- summary: wrapper: blossom_solve_ into mate, size = count/2.
- complexity: O(V²E).
- strengths: canonical assembly; requires-clause event contract.
- weaknesses: none of its own.
- style: canon.
- verified: s83 ( the aaf57dd coverage round : the mate/size twin on the undirected twin + the pair validity )

#### `calculate_minimum_path_cover_dag(graph)` -- line 508
- summary: Dilworth: bipartite matching over the split graph (tails x heads) via the callback face on the graph's own rows (self loops/junk answer none_v, skipped by the kernel's junk rule), then chains walked from headless nodes into a traversal_result_t two-arena CSR with a hops paranoia cap.
- complexity: the matching engine's bound + O(V+E) rebuild -- derived.
- strengths: zero-copy split relation (documented: the port's jagged copy is gone); canonical two-arena path pack (edges exactly n, reserve'd); deterministic ascending starts.
- weaknesses: rides the HK engine -- inherits the consumption-marks concern on dense DAG adjacency; DAG-ness is name-contract only (the hops cap is the admitted belt-and-braces).
- style: canon.

#### `calculate_maximum_bipartite_matching(left_rows, right_count)` -- line 563
- summary: plain face binding rows as the two callbacks, dummy event.
- complexity: HK engine's (see caveat there).
- strengths: canonical face.
- weaknesses: none of its own.
- style: canon.

#### `calculate_maximum_bipartite_matching_kuhn(left_rows, right_count)` -- line 581
- summary: plain face for Kuhn.
- complexity: O(V·E).
- strengths: canonical face.
- weaknesses: none of its own.
- style: canon.

#### `calculate_maximum_matching(graph)` -- line 599
- summary: plain face, dummy on_augment.
- complexity: O(V²E).
- strengths: canonical face.
- weaknesses: none of its own.
- style: canon.

---

### opt/mst.hpp -- origin: fix
Three MSF engines with three explicit determinism stories (kruskal: (weight,id) sort; prim: addition order with id tiebreaks; boruvka: rounds then an id sort that overrides the banner's own story). Clean dsu.hpp reuse and honest dense/sparse trade-offs. THE UNDIRECTED TWIN CONVENTION : rows carry every edge as BOTH arcs -- a one-arc row feeds the kernels a half-edge world ( prim counts the lone arc while kruskal / boruvka collapse the endpoint pair ) . THE WEIGHTED FACES : every lookup is `weight_of_edge ( edge_id )` -- the canonical triple , the same face the dijkstra family spells -- and every pick streams as `on_edge_picked ( weighted_edge_id )` with the weight the kernel already computed riding the id ; prim carries a one-word `best_from` row so its pick site owns the full triple without the upper_bound ( the zero-cost answer to its old from-less pick face ). from_of_edge is hand-duplicated between kruskal and boruvka. By-value results only.

**codegen ( gcc-14 -O3 + clang-19 -O3 , the g5_combinatorics harness ) :** three kernels ( k_mst_kruskal / k_mst_prim / k_mst_boruvka ) over 2048-node symmetric rows with pair-consistent weights , each riding its events face ( hashing the weighted pick id ) plus its range face . kruskal is the clean one : gcc inlines the whole engine into the kernel ( 1268 insns / 75 loops / 24 calls -- only the ( weight , id ) sort 's `__introsort_loop` + `__adjust_heap` stay out-of-line , the o ( e log e ) paid exactly once ) , clang 751 insns / 34 loops . prim 's o ( v² ) pick scan is a scalar compare-and-tiebreak sweep -- no simd is possible on a ( weight , id ) pair min -- gcc 's face 318 insns / 12 loops , clang 's kernel 569 insns / 15 loops / 0 vec . boruvka is the loop-heaviest of the three ( gcc 's face 490 insns / 30 loops vs prim 's 12 -- the `better` tie re-queries the weight lookup per comparison , so the pick sweep pays the double load the banner already flags ) . the weighted pick streams at zero extra lookups in all three ( the accept site 's single weight load , the id 's own fields ) ; verdict good -- the engines ' costs are their sorts and sweeps , not codegen .

**struct minimum_spanning_forest_result_t** (line 62): unique total + chosen input edge ids.

#### `calculate_minimum_spanning_forest_kruskal_events(graph, weight_of_edge, on_edge_picked)` -- line 71 ( the weighted face )
- summary: edge ids sorted by the (weight, id) pair projection ( the from_of_edge table now built BEFORE the sort so the projection 's weight lookups receive full ids -- `{ e , from_of_edge [ e ] , get_edge_to ( e ) }` , the canonical triple ) , DSU accept in that order; from_of_edge built by one linear row pass (documented: get_edge_from is an upper_bound per call); the accept site looks the weight up ONCE and streams `on_edge_picked ( eid.with_weight ( w ) )`.
- complexity: "O(E log E)" (doc line 40); O(E+V) extra space.
- strengths: (weight,id) projection = determinism by construction (the pair sort subsumes the tiebreak); dsu.hpp reuse; pick order streamed WITH the weight ( no second lookup , no re-walk ).
- weaknesses: NO `v >= n` junk-target guard: line 104 checks only `u == v`, then `dsu.find_and_unite_root(u, v)` indexes parent_then_rank (size n) with v -- out-of-bounds read/write on junk input; violates the junk-tolerance contract every sibling honors (prim line 146, boruvka line 222, biconnect, euler, matching, cut all skip). As-read finding, not executed.
- style: partial -- the junk-contract miss; everything else canon.
- verified: s83 ( the aaf57dd coverage round : the three totals vs the plain kruskal + the picked-weight sums close -- the undirected input contract ( pair weights ) )

- resolved: -- the `v >= n` junk guard joins prim 's and boruvka 's ( the family is uniformly junk-tolerant now ) ; s51 feeds none_v / past-the-end junk arcs and walks its oracles over the valid arcs only.
#### `calculate_minimum_spanning_forest_prim_events(graph, weight_of_edge, on_edge_picked)` -- line 118 ( the weighted face )
- summary: dense forest Prim: seed per unplanted node, min-unvisited sweep picks the cheapest attachment, growth loop relaxes best/best_edge/best_from with explicit (weight, id) tiebreak; the pick site answers the full triple `{ best_edge [ pick ] , best_from [ pick ] , pick }` at zero cost ( best_from stored on the relax -- one word per node ) and streams it as the weighted id.
- complexity: "O(V^2)" (doc line 43) -- the pick scan is the contract; O(V) extra space.
- strengths: parallel edges legal (documented); forest restarts for disconnected input; id tiebreak explicit in the growth loop; junk/self guarded; the pick face is fully canonical without any upper_bound.
- weaknesses: the seed scan (line 149) lacks the explicit `e < best_edge[v]` tiebreak the growth loop (lines 174-175) has -- equivalent only because rows are id-ascending; the asymmetry is a trap for future edits.
- style: canon.
- verified: s83 ( the aaf57dd coverage round : as kruskal_events -- the answer-equality + the picked sum )

#### `calculate_minimum_spanning_forest_boruvka_events(graph, weight_of_edge, on_edge_picked)` -- line 188 ( the weighted face )
- summary: rounds: reset per-root cheapest, one edge sweep fills cheapest[ru]/cheapest[rv] with (weight,id) `better` ties ( every lookup receives the full `{ e , u , v }` triple -- the sweep holds it in hand ), unite along chosen edges (idempotent second sighting -- documented), stop when no growth; the pick streams the weighted id ( one lookup , reused for the total ) ; final id sort of the picks.
- complexity: "O(E log V)" (doc line 47); O(E+V) extra space.
- strengths: junk + self guards present; the idempotent-unite argument documented; `better` ties by id; the pick event carries the weight at zero extra lookups.
- weaknesses: `better` re-queries weight_of_edge(cur) on every comparison (a table read for range faces, a repeated callback cost for expensive event faces -- the lookup now carries the triple but is still a call); from_of_edge duplicated from kruskal; the final `std::ranges::sort(ret.edges)` (line 260) contradicts the banner's "(round, component) order" story -- the comment admits the id-sorted list is the real contract.
- style: partial -- output-order doc vs code mismatch (acknowledged inline).
- verified: s83 ( the aaf57dd coverage round : as kruskal_events -- the answer-equality + the picked sum )

#### `calculate_minimum_spanning_forest_kruskal(graph, weights)` -- line 270
- summary: range face; iterator-bound weights, dummy event.
- complexity: O(E log E).
- strengths: canonical face; unsigned weight_t documented (totals must fit).
- weaknesses: none of its own.
- style: canon.

#### `calculate_minimum_spanning_forest_prim(graph, weights)` -- line 285
- summary: range face; dummy event.
- complexity: O(V²).
- strengths: canonical face.
- weaknesses: none of its own.
- style: canon.

#### `calculate_minimum_spanning_forest_boruvka(graph, weights)` -- line 300
- summary: range face; dummy event.
- complexity: O(E log V).
- strengths: canonical face.
- weaknesses: none of its own.
- style: canon.

---


## group 6 -- the fix-born misc family ( opt/ : distances / constraints / dependence / layoutb / lcm / lcssa / pressure / shrinkwrap / bits ) -- inverse RETIRED ( csr.hpp 's canonical members own the transpose , see its note )

### opt/distances.hpp -- origin: fix
Shortest-path family: Bellman-Ford (with negative-cycle poison flood), Floyd-Warshall all-pairs, one-pass DAG shortest paths, and all-node unweighted eccentricities (diameter/radius/center), each as an `*_events` kernel plus a thin range face. THE WEIGHTED FACE : every weight lookup is `weight_of_edge ( edge_id )` -- the canonical triple , the same face the dijkstra / mst families spell ( the walks already held the ids ; the banner now says so ). Verdict: solid, canon-shaped code with a real correctness risk in the DAG kernel (missing junk-target guard), a dead `dijkstra.hpp` include, a hand-rolled BFS/poison-flood, and hidden super-linear costs (double SCC + sort) under a doc banner that claims O(V+E).

**codegen ( gcc-14 -O3 + clang-19 -O3 , the g6_misc harness ) :** the four wrappers ( bellman-ford from every source on a 256-node digraph , floyd on 192 nodes x2 , dag paths from every source on a 512-node dag x2 , eccentricities x4 ) inline every weight/settle callback -- all surviving calls in both compilers are allocator/mem outlines ( bf : gcc 4041 bytes / 876 insns / 114 jcc / 95 vec ; clang 1262 / 282 / 27 / 57 ) . gcc flattens the plain faces into the events kernels and vectorizes exactly the floyd inner j-sweep ( avx-512 masked ymm : vpcmpneqq unreached-mask + vpaddq + masked vmovdqu64 store , 4 int64 lanes + xmm epilogue ) while the bf rounds , the poison flood and the ecc bfs stay scalar cmp/jle queues ; clang keeps the floyd / dag / ecc kernels OUTLINED behind one direct call each ( floyd 0x986 bytes / 612 insns / 66 ymm -- the same masked min shape ; dag 0x440 / 281 insns with 12 calls into the scc-sequencing-sort stack ; ecc 0x7b6 / 523 ) and inlines only bf . the dag wrapper is the honest outlier ( gcc 10323 / 2257 / 321 jcc plus one outlined introsort for the wave order ) -- the double scc + comparison sort the catalog flags lands as body size , not as missed vectorization . vs the stated bounds the codegen sits at the packed-int64 best for floyd and the scalar-queue best for bf/ecc ; verdict : good ( the dag kernel 's extra weight is the algorithm 's design , not a compiler miss ) .

**struct bellman_ford_result_t**: per-node int64 dist + `has_negative_cycle` flag (line 66).
**struct all_pairs_result_t**: n*n row-major dist + negative-cycle flag (line 158).
**struct eccentricity_result_t**: per-node eccentricity (none_v = unreachable pair), diameter, radius, center list (line 270).

#### `calculate_shortest_path_maybe_negative_events(entry, graph, weight_of_edge, on_settle)` -- line 80
- summary: plain-rounds Bellman-Ford; n-1 rounds with early exit, then a verdict round that poisons every node still relaxing and floods poison forward; poisoned distances return as unreached. The weight lookups receive the FULL edge id.
- complexity: O(V*E) time, O(V) extra space ("plain rounds , O ( V * E ) , deterministic edge order" -- doc).
- strengths: early-exit `changed` guard; poison flood makes negative-cycle semantics explicit; deterministic row-then-arc order documented; junk targets (`v >= n`) skipped; settle event streamed once per node.
- weaknesses: poison flood is a hand-rolled `stack` vector (lines 134-147) -- each node visited once, order irrelevant, so it is exactly a dedup flood; weights callback is re-invoked in the verdict round for edges that already relaxed (minor double-read).
- style: canon -- version_v first, MJZ_CX_FN, noexcept, requires-clause callback contract, events+plain split, doc banner with determinism note.
- verified: s83 ( the aaf57dd coverage round : the dist/cycle-flag twins + the settle bound )

#### `calculate_all_pairs_shortest_paths_events(graph, weight_of_edge, on_settle)` -- line 170
- summary: classic in-place Floyd-Warshall with unreached_v sentinels; diagonal < 0 detects a negative closed walk; parallel arcs collapse to the cheapest at load ( the load walk passes full edge ids to the lookup -- ).
- complexity: O(V^3) time, O(V^2) space ("the dense matrix ( O ( V^3 )... )" -- doc).
- strengths: skip-when-unreached inner guards; parallel-edge min at load; settle stream is per source row (n^2 events, documented); junk targets skipped via `get_edge_to` + `v >= n` check.
- weaknesses: `uintlen_t(n) * n` sizing can overflow the uintlen_t length for huge n (theoretical); no blocked/tiled variant; settle callback signature reuses `(node, distance)` so the source row index is implicit in call order (client must count).
- style: canon.
- verified: s83 ( the aaf57dd coverage round : the n*n dist twin )

#### `calculate_dag_shortest_paths_events(entry, graph, weight_of_edge, on_settle)` -- line 225
- summary: asserts acyclicity (via `calculate_cycle_nodes`), orders nodes by the wave index from `calculate_acyclic_graph_sequenced_components`, then one relaxation pass in that order ( full edge ids to the weight lookup -- ).
- complexity: derived O(V log V + E) -- SCC-based cycle check O(V+E), sequencing O(V+E), plus `std::ranges::sort` O(V log V); the banner's "the acyclic engine , O ( V + E )" is NOT achieved by this implementation.
- strengths: monotone single pass once ordered; unreachable-entry early-out still streams settles; junk edge ids fed to the weight callback by flat CSR index (canon edge identity).
- weaknesses: clean-rows CONTRACT kernel, not a missing guard ( the s63 round removed the dead guard : the `calculate_cycle_nodes` delegation meets junk first -- the scc walk indexes junk targets UB before the relaxation loop ever runs ) ; the banner does not SAY so at the signature ; pays two hidden full-graph passes (`calculate_cycle_nodes` runs SCC internally, the sequenced-components kernel runs its own) plus a comparison sort, for what should be one Kahn-order walk; sort comparator calls into a capture lambda per comparison (allocation-free but cache-unfriendly).
- style: partial -- canon shape, but the junk-tolerance contract that the rest of the family honors is violated, and the documented complexity is not the delivered one.

#### `calculate_eccentricities_unweighted_events(graph, on_settle)` -- line 284
- summary: BFS from every node over the CSR rows, tracking max level; any unreached node marks that source's eccentricity none_v; diameter/radius/center derived in linear sweeps.
- complexity: O(V*(V+E)) time, O(V) extra space ("BFS from every node ( O ( V * ( V + E ) ) )" -- doc).
- strengths: buffers (`level`, `queue`) hoisted and reused across sources -- no per-source allocation; junk targets skipped; none_v semantics documented.
- weaknesses: hand-rolled BFS (lines 292-311) duplicating search.hpp's `calculate_breadth_first_levels_no_parent` discipline; the `all` reachability check is a second O(n) scan per source (a reached-counter would fold it into the BFS); diameter/radius computed with verbose manual min/max chains instead of ranges algorithms.
- style: partial -- canon macro/structure, but the BFS should reuse the existing kernel and the min/max sprawl reads off-canon.
- verified: s83 ( the aaf57dd coverage round : the eccentricity table twin + the settle bound )

#### `calculate_shortest_path_maybe_negative(entry, graph, weights)` -- line 347
- summary: plain face; binds the weight range through a single-capture iterator lambda and dummies the settle event.
- complexity: same as the events kernel; O(1) face overhead.
- strengths: exactly the canon "thin plain face" pattern.
- weaknesses: none.
- style: canon.

#### `calculate_all_pairs_shortest_paths(graph, weights)` -- line 362
- summary: plain face for Floyd-Warshall; iterator-lambda weight binding, dummy settle.
- complexity: O(V^3) / O(V^2) (same kernel).
- strengths: thin, canonical.
- weaknesses: none.
- style: canon.

#### `calculate_dag_shortest_paths(entry, graph, weights)` -- line 376
- summary: plain face for the DAG kernel.
- complexity: same as the events kernel.
- strengths: thin, canonical.
- weaknesses: inherits the missing junk guard.
- style: canon (face itself).

#### `calculate_eccentricities_unweighted(graph)` -- line 382
- summary: plain face for the eccentricity sweep.
- complexity: O(V*(V+E)) (same kernel).
- strengths: thin, canonical.
- weaknesses: none.
- style: canon.

### opt/constraints.hpp -- origin: fix
Difference-constraint solver (greatest solution against a virtual zero root, with negative-cycle witness walk) built as condensation-walk + per-SCC-confined SPFA. Verdict: the most algorithmically sophisticated file of the group -- the two-phase design is genuinely good -- but the SPFA queue is a hand-rolled `queue + in_queue + head` trio that the library's own `dedup_worklist_t` exists to own, and the soft-inf (max/4) sentinel deserves a cleaner contract.

**codegen ( gcc-14 -O3 + clang-19 -O3 , the g6_misc harness ) :** the wrapper runs the feasible 512-node system x4 and the negative-cycle twin x4 , and both compilers inline the whole stack ( condensation , per-component spfa , the witness walk ) -- every surviving call is an allocator/mem outline ( gcc 18342 bytes / 3697 insns / 439 jcc / 151 loops / 396 vec ; clang 11336 / 2445 / 317 / 86 / 114 ) . the hot lines ( 107-146 , the relax loop + the parent-chain walk ) are scalar branchy loops in both ; the vec columns sit in the soft-inf dist fills and the component_of zero-init , not in the relax , and neither kernel contains one div ( the muldiv column is the harness 's hash multiplies ) . vs the spfa worst case ( O ( V * E ) ) the codegen pays nothing the algorithm did not ask for ; verdict : good .

#### `constraint_inf<version_v, dist_t>()` -- line 44
- summary: the soft infinity: `numeric_limits<dist_t>::max() / 4`.
- complexity: O(1).
- strengths: static_assert signed integral; far from overflow when added to a real weight.
- weaknesses: magic divisor 4; nothing documents what happens to legitimate weights within max/4 of the bound.
- style: canon.
- verified: s79h ( the aaf57dd coverage round : the sentinel values , int64 + int32 )

#### `calculate_difference_constraint_bounds(edge_of_node_, weight_of_edge)` -- line 72
- summary: returns (greatest bounds, negative-cycle witness). Builds the condensation (scc.hpp), walks components in topological order (descending row index), relaxes inter-component edges exactly once per component drain, and runs a queue-based SPFA confined to each nontrivial component; over-count relaxation triggers a verified parent-chain walk (`chain_closes_from`) that extracts a closed negative walk.
- complexity: derived: O(V+E) SCC + per-component SPFA; worst case O(V*E) (classic SPFA bound), near-linear on mostly-DAG inputs -- the doc argues the re-relaxation is "bounded to the cyclic core unconditionally" but states no total bound.
- strengths: inter-component edges fire exactly once with final seeds (clean two-phase proof in the banner); witness walk stays inside the live component and is verified closed before accepted; edge identity is the flat CSR index throughout (`edge_ids[node]` rows, `edges[edge_index]` targets); dist starts at 0 (implicit root) so no artificial super-node is built.
- weaknesses: `relaxed > -inf` guard interacts subtly with the max/4 inf; the worklist 's pending flags persist across components ( correct only because each component drains fully -- fragile invariant , unasserted ).
- style: canon ( since : the SPFA rides `dedup_worklist_t<version_v>` -- the queue + queue_head + in_queue trio retired , one zero-init store owning the flags AND the ring ; the RE-PUSH-AFTER-POP semantics the SPFA needs ( push on every relax ) are the kernel 's own documented face ).
- resolved: the queue-trio todo ( dedup_worklist_t ) -- delivered ; the drain assertion + the stated bound stand open.

#### `calculate_difference_constraint_bounds_checked(edge_of_node_, weight_of_edge, cycle_witness*)` -- line 230
- summary: convenience wrapper -- moves the witness out through an optional pointer and returns just the bounds.
- complexity: same as the core (plus a vector move).
- strengths: empty witness == feasible contract documented; no copy of the bounds.
- weaknesses: pointer-out parameter instead of the pair return is a style fork vs the core's face.
- style: canon (thin face).

### opt/dependence.hpp -- origin: fix
Two small dependence passes: the classic GCD direction test on affine subscripts, and minimal loop distribution via forbidden-cut interval stabbing. Verdict: tiny, clean, near-canon; both already carry their linearization fixes (difference array instead of quadratic span fill).

**codegen ( gcc-14 -O3 + clang-19 -O3 , the g6_misc harness ) :** the gcd predicate loops 8x4096 runtime coefficient pairs fully inlined and call-free ( gcc 456 bytes / 127 insns / 13 jcc ; clang 477 / 139 / 19 ) -- the body is a binary gcd ( three tzcnt in both ) plus one unsigned div for the delta % g divisibility test ( gcc 2 div sites , clang 4 ) and zero vector insns , which is what a scalar test should be . the distribution kernel ( 2048 statements , 8 reps ) inlines the whole stab/prefix/segment pass in both ( gcc 2300 / 542 / 66 jcc / 23 allocator calls / 59 vec ; clang 2272 / 532 / 61 / 23 / 57 ) , the vec insns living in the difference-array fills . vs the O ( L ) and O ( S + D ) floors both kernels are already there ; verdict : good .

#### `gcd_dependence_impossible(coefs_a, coefs_b, delta)` -- line 44
- summary: true when the GCD test PROVES no dependence: gcd of all coefficient differences must divide the constant difference; all-zero differences with nonzero delta also prove independence.
- complexity: O(L) time, O(1) space (L = loop nesting depth) -- derived.
- strengths: exact answer for the pure affine model, no search; documented model; handles the gcd==0 degenerate case correctly.
- weaknesses: sizes asserted (`asserts(...size==size)`) instead of a requires-clause contract; `int64_t(a[level])` casts can overflow/truncate if client coefficient types are wider or unsigned; the forward+rebind of `coefs_a`/`coefs_b` into local `a`/`b` references is noise.
- style: partial -- canon macros and noexcept, but the callback-contract discipline (requires-clause) is skipped for an assert.

#### `calculate_dependence_distribution(dependence_of_statement_)` -- line 77
- summary: minimal loop distribution: every backward edge (dep > statement) forbids cuts in (statement, dep]; a difference array stabs all spans in O(1) each, one prefix pass resolves forbidden cut positions, then segment ids assign by ascending non-forbidden cuts.
- complexity: O(S + D) time, O(S) space (S statements, D dependence edges) -- derived; the banner documents the old quadratic span fill it replaced.
- strengths: textbook-clean difference-array use; junk edges (dep >= statement_count) skipped; self/forward edges correctly ignored; deterministic, contiguous, ascending segment ids; single flat allocations (cut_delta/cut_forbidden).
- weaknesses: none of substance.
- style: canon.

### inverse.hpp -- origin: fix ( RETIRED , the file is gone from the tree )
The sixteen-axis inverse family (square/universe x backward/forward x plain/data/bijection/both, plus four graph-taking members) is GONE: nothing in either tree called it, the canonical transpose members are csr.hpp's own ( `make_basic_inv_forest_callbacked` -- the callback-driven kernel, `make_basic_inv_forest` , the `map_..._data` / `map_..._bijection` pair , the `make_inv` / `make_inv_bij` members -- forward-filled rows , ascending source order ) , and the backward-fill axis was not the author 's style . The file content is now empty ( the unreachable-file protocol : the file itself stays ) ; any future bipartite / payload-transpose need extends csr.hpp 's callbacked kernel , not this family .

**codegen ( the g6_misc harness ) :** nothing to compile -- no inverse.hpp exists anywhere in this tree , no face survives to name a kernel , and the transpose 's codegen story lives with csr.hpp 's own members .

### opt/layoutb.hpp -- origin: fix
Block-frequency saturating fixpoint and greedy weighted chain layout. Verdict: the fix-branch worklist conversion done right -- it rides `dedup_worklist_t` and `make_inverse_to_normal_bij` exactly as the canon asks -- with one doc/code mismatch in the layout's tie-break.

**codegen ( gcc-14 -O3 + clang-19 -O3 , the g6_misc harness ) :** the frequency fixpoint ( a 2048-block cfg , 8 reps ) inlines the dedup-worklist engine + the bijection walk whole in both compilers ( gcc 4315 bytes / 927 insns / 107 jcc / 93 vec / 35 allocator calls ; clang 3066 / 716 / 87 / 57 / 34 ) , but the hot loop pays the source 's own saturating guard -- one unsigned div per multiply ( layoutb.hpp:65 , saturation_cap / b ) , 2 div sites in gcc , 9 loop-rotated copies in clang , on top of the harness 's modulo masks . the chain layout ( 8 reps ) keeps the seed sort as the one outlined introsort in both ( gcc 7130 / 1698 / 256 jcc / 102 loops / 41 muldiv , most of them the harness 's weight-table masks ; clang 2631 / 618 / 81 / 14 ) with the heaviest-edge chain walk scalar . vs the O ( V log V + E ) bound nothing is wasted except the div-per-relax -- the source 's spelling , not a compiler miss ; verdict : good-enough .

#### `calculate_block_frequencies(entry_nodes, entry_weight, succs_of_node_, edge_multiplier, saturation_cap)` -- line 45
- summary: least fixpoint of "freq = saturating sum over preds of freq*multiplier + entry_weight", values only grow to the cap; pred forest + pred-edge->succ-edge bijection from `make_inverse_to_normal_bij`; recomputes a block only when a predecessor moved.
- complexity: derived: each pop costs in-degree word work; pushes are bounded by frequency-increase events -- worst case pseudo-polynomial in saturation_cap (each block can strictly increase at most cap times), typically a couple of passes; no bound is stated in the doc.
- strengths: rides `dedup_worklist_t` (no hand-rolled queue); edge identity preserved through `pred_edge_to_succ_edge[pred_edge]` (multiplier queried by SUCC edge id -- correct CSR discipline); saturating_mul guards b==0 before the division; unreachable blocks stay 0 naturally.
- weaknesses: worst-case iteration count is tied to the numeric lattice height, not the graph -- a pathological multiplier chain can re-relax many times; `is_entry` marks junk-filtered entries but entry_weight is added on every recompute (harmless, but the equation is re-derived per pop).
- style: canon -- the file is a model fix-branch conversion (the banner explicitly documents replacing the old Jacobi sweeps).

#### `calculate_block_layout(succs_of_node_, edge_weight, block_weight)` -- line 126
- summary: seeds sorted once by (weight desc, id asc); each chain extends along the heaviest edge to an unplaced successor until stuck; leftover/unreachable blocks land in seed order at the tail.
- complexity: derived O(V log V + E): one sort + each block's succ row scanned once when placed.
- strengths: the per-chain seed rescan (the old quadratic) is replaced by the precomputed sorted order with a monotone `next_seed` cursor -- clean linearization; deterministic; `order.reserve`.
- weaknesses: **doc/code mismatch**: banner promises ties break by "the heaviest ( edge weight , target id ) edge", but the loop (lines 171-176) compares only edge weights -- an equal-weight tie is broken by succ-row (edge index) order, not lower target id; the result is still deterministic, but not by the documented rule.
- style: canon.
- resolved: -- the doc/code mismatch died with the banner fix ( the tier-C round restated the delivered rules : the seeds by lower id , the chain step by the earliest CSR slot -- an equal weight never displaces the earlier arc ) .

### opt/lcm.hpp -- origin: fix
The monotone block-dataflow worklist engine plus full Knoop/Rueping/Stffen lazy code motion on packed uint64 bit rows. Verdict: excellent -- the engine is exactly the reusable callback-driven kernel the canon wants, the LCM arena is the bump-allocator discipline done right; only minor extraction/hygiene items remain.

**codegen ( gcc-14 -O3 + clang-19 -O3 , the g6_misc harness ) :** the shared engine ( forward + backward seats on the 2048-block cfg , 4 reps ) inlines the client run_block and the whole worklist discipline in both -- zero lib calls survive ( gcc 5606 bytes / 1225 insns / 135 jcc / 181 vec / 31 allocator calls ; clang 5491 / 1230 / 133 / 118 / 40 ) . the full lcm ( 130 expressions = 3 packed words , 4 reps ) inlines all four fixpoints + the emission ( gcc 13259 / 2739 / 271 jcc / 108 loops / 291 vec ; clang 4547 / 1006 / 100 / 29 / 61 ) ; the word meets are scalar gpr and/or/not ( gcc folds 12 vpternlogq ) , the vec bulk is the 13-row arena fill to -1 , and both keep the countr_zero emission ( 2 tzcnt ) . vs the iterations * ( V + E ) * ceil ( expr / 64 ) model the three-word rows are too short to vectorize and neither compiler tries -- the right call ; verdict : good .

#### `run_monotone_block_dataflow(succs_of_node, preds_of_node, is_backward, run_block)` -- line 51
- summary: generic worklist dataflow driver: seeds all blocks (descending for backward systems, ascending for forward), re-queues exactly the opposite-direction neighbors when `run_block` reports movement; uniqueness of the fixpoint rests on the client's monotone contract.
- complexity: derived O(V + E + re-runs) -- pops at least once per block; re-runs bounded by the client lattice height (the contract owns it); no bound stated in doc.
- strengths: rides `dedup_worklist_t`; one tiny callback contract; direction-symmetric; the doc banner states the old-sweeps-vs-worklist equivalence argument.
- weaknesses: none of substance.
- style: canon.

#### `calculate_lazy_code_motion(succs, preds, entry_nodes, expression_count, is_transparent, is_evaluated, on_insertion, on_deletion)` -- line 126
- summary: full LCM: antloc/transp packing from client callbacks, backward anticipation, forward availability, earliest, forward postponability, insert/delete, final availability -- four phases on `run_monotone_block_dataflow` -- then emits insertions/deletions ascending.
- complexity: derived O(iterations * (V + E) * ceil(expr/64)) across four monotone fixpoints; the banner documents the per-block-per-step word cost model but no total bound.
- strengths: ONE flat arena (13 rows x blocks x words, single allocation -- the documented bump discipline); tail_mask keeps phantom bits out of antin; four fixpoints reuse the shared engine instead of hand-rolling queues; the full equation set is written out in the banner; bit-scan emission with `countr_zero`; deterministic ascending plan documented.
- weaknesses: tail hygiene is asymmetric -- only antin is masked (line 244) while transp/laterout/finalin rows keep tail bits set; correctness then rests on antloc/antin tails being clean, which is true but proved nowhere (a comment-level proof or uniform tail zeroing would harden it); the laterin meet (lines 296-302, `earliest[pred] | laterout[pred]` per pred) is hand-inlined instead of reusing `meet_neighbors` -- a binary-op-over-rows meet variant is a missing sub-algorithm; `meet_neighbors` takes a raw `uint64_t*` instead of a span.
- style: canon.

### opt/lcssa.hpp -- origin: fix
Loop-exit LCSSA phi layer: exit-block collection + iterated dominance frontier closure, filtered outside the loop. Verdict: small, clean, correctly reuses the idf kernel; the sorted-rows merge trick is documented and sound.

**codegen ( gcc-14 -O3 + clang-19 -O3 , the g6_misc harness ) :** the wrapper ( a 1024-block cfg , 8 loop windows ) inlines the exits scan , the idf closure , the merge/unique and the outside filter whole in both -- the 88 gcc / 41 clang calls are all allocator/mem ( gcc 13646 bytes / 2846 insns / 346 jcc / 122 loops / 187 vec ; clang 3105 / 688 / 77 / 11 / 65 ) . gcc 's 4.4x body is unrolled copies of the same scalar closure/merge walks , not extra work , and the vec columns sit in row fills/copies . vs the O ( V + E ) + idf bound the codegen adds nothing ; verdict : good .

#### `calculate_loop_exit_phi_blocks(dominance_frontiers_, preds_of_node_, is_in_loop)` -- line 49
- summary: exits = outside blocks with an in-loop pred; answer = exits merged (sorted, unique) with the IDF closure of the exits, the closure filtered to outside blocks; ascending return.
- complexity: derived: O(V + E) exit scan + the cost of `calculate_iterated_dominance_frontiers_given_dominance_frontiers` (not re-derived here) + O(V) merge/unique; the doc notes the O(V) merge replaces a sort.
- strengths: reuse of the idf kernel instead of a hand-rolled frontier fixpoint; the exits arrive ascending so `std::ranges::merge` + `unique` is linear; Cytron placement-theorem argument in the banner; value-independence documented (client owns which values flow).
- weaknesses: `exits` gets no reserve (minor); the closure filter allocates `outside` then `filtered` (two vectors -- could fold the filter into the merge loop); `is_in_loop(+pred)` receives junk pred indices (>= n) per the junk-tolerated contract -- fine, but the burden is only implied.
- style: canon.

### opt/pressure.hpp -- origin: fix
Live-range pressure profile (difference array) and linear-scan-style splitting at over-pressure points (event sweep + max heap keyed by next use). Verdict: the sweep engine is the most intricate algorithm in the group and its amortized-cursor/rekey design is well argued; its one clear debt is the ~40-line hand-rolled binary heap that should be an extracted kernel.

**codegen ( gcc-14 -O3 + clang-19 -O3 , the g6_misc harness ) :** the profile kernel ( 8192 points x 1024 ranges , 8 reps ) is the textbook scalar difference array -- gcc 540 bytes / 137 insns / 19 jcc / 9 allocator calls / zero vector insns ( clang 854 / 267 / 40 / 16 ) , exactly the O ( R + P ) shape . the split kernel ( 4096 points , 512 ranges , 4 reps ) is the group 's biggest body ( gcc 21587 bytes / 4835 insns / 786 jcc / 311 loops ; clang 7694 / 1815 / 240 / 62 ) : the three event sorts are the only outlined lib work in both compilers ( gcc three introsort calls , clang three ranges::__sort calls ) while the hand-rolled heap + the rekey sweep inline whole ( the hot 201-238 heap lambdas ) ; gcc 's 526 vec insns ( clang 111 ) live in the event-arena builds and the replay fills , the sweep/heap core stays scalar branchy . vs the ( R + U + C ) log R bound the log lands in the outlined sorts and the rest is linear -- the codegen matches the design ; verdict : good .

#### `calculate_pressure_profile(point_count, range_count, range_begins, range_ends)` -- line 41
- summary: difference array: +1 at each begin, -1 at each (clamped) end, one prefix pass yields per-point covering count.
- complexity: O(R + P) time, O(P) space -- derived; banner documents the replaced per-point quadratic.
- strengths: textbook; end clamped to point_count; inverted/empty windows skipped; flat two-vector storage.
- weaknesses: none.
- style: canon.

#### `calculate_live_range_splits(point_count, range_begins, range_ends, uses_of_range_, register_count, on_split)` -- line 106
- summary: while some point exceeds register_count, pick the first over-pressure point, cut the covering range whose next use lies furthest away (ties by lower range id), splitting (resume = next use) or dead-tailing (resume = -1); the kernel replays every cut into its own profile; returns false when unhealable.
- complexity: "O ( ( R + U + C ) log R ) worst case" -- doc (R ranges, U uses, C cuts), O(R + U) extra space (flat use arena, event lists, heap, bookkeeping).
- strengths: the hand-rolled quadratic/Fenwick predecessors are dissolved into an event sweep with amortized per-use rekeying (each use rekeys once -- the argument is written out); sorted flat use arena replaces nested per-range vectors; heap entries self-heal via `current_key` staleness discards; the reload-holds-a-register false path is identified and argued; replay-into-own-profile guarantees the emitted plan matches the profile; deterministic pick order stated.
- weaknesses: the binary heap (heap_up/heap_down/entry_push/heap_pop lambdas, lines 202-238) is hand-rolled inline -- a reusable detail kernel (the same way dedup_worklist_t absorbed the FIFO dances) rather than 40 lines of per-call lambdas; seven parallel per-range vectors (resident_begin/end, use_ptr, current_key, awaiting_reentry, use_begin) -- several could share one arena; `entry_better` implements a max-heap through an inverted "better" relation (readable, but a named max-heap kernel would carry it).
- style: canon -- callback contract, flat arenas, doc banner with determinism; the inline heap is an extraction todo, not a style break.

### opt/shrinkwrap.hpp -- origin: fix
Shrink-wrapping save/restore placement: saves from LCM over the hold (plus uncovered-use entry saves), restores from a backward may-need flow and a forward may-hold fixpoint, all on packed resource bit rows. Verdict: strong composition -- it correctly reduces the placement problem to the LCM kernel and the shared dataflow engine -- with row-helper duplication and one bit-by-bit scan to clean up.

**codegen ( gcc-14 -O3 + clang-19 -O3 , the g6_misc harness ) :** the wrapper ( a 512-block cfg , 70 resources = 2 packed words , 4 reps ) inlines the whole composition -- the lcm ride plus the need and may-hold flows through the shared engine -- leaving only allocator calls in both ( gcc 15891 bytes / 3358 insns / 344 jcc / 144 loops / 302 vec / 92 calls ; clang 5542 / 1122 / 111 / 22 / 93 / 73 ) . the flagged bit-by-bit uncovered-use scan is visible as bt instructions ( gcc 4 bt against 4 tzcnt for the word-wise emission ; clang 1 + 2 ) , the packed meets are scalar gpr or/and , and the 8 clang div sites are the harness 's table masks . vs the iterations * ( V + E ) * ceil ( R / 64 ) model the two-word rows stay scalar -- correct for the width -- and nothing beyond the flagged bit-scan is paid ; verdict : good .

#### `calculate_shrink_wrapping(succs, preds, entry_nodes, resource_count, is_used, is_clobbered, on_save, on_restore)` -- line 60
- summary: packs used/clobbered rows once; runs LCM (transparent = !clobbered, evaluated = used) for saves plus entry saves for uncovered uses; backward need flow (clobber-masked); forward may-hold flow emitting entry-restores (arrive not needing) and exit-restores (leave with nothing below needing); emits ascending.
- complexity: derived O(iterations * (V + E) * ceil(R/64)) for each of the three fixpoints (LCM + need + may-hold), plus the O(V*R) uncovered-use scan; no total bound stated in doc.
- strengths: LCM reuse is the whole design -- the is_transparent/is_evaluated encoding of holds is exactly right and documented; `run_monotone_block_dataflow` for both new fixpoints (no hand-rolled queues anywhere); row packing done once and shared by all phases; guarded-emit client contract (push-if-not-held / pop-if-held) honestly documents block granularity's limits; back-edge re-entry of entries handled (entries keep no forced zero in the may-hold system).
- weaknesses: `row_of`/`row_of_const`/`set_bit`/`has_bit` lambdas re-implement lcm.hpp's row-of machinery (both files should share one bit-row matrix helper); the uncovered-save loop (lines 152-160) walks resources bit-by-bit through has_bit instead of the word-wise countr_zero scan used for emission; `entry_list` allocates a filtered copy of the entries where a view/filter would do.
- style: canon.

### opt/bits.hpp -- origin: fix
Known-bits (forward) and demanded-bits (backward) sparse dataflow engines over the SSA event bundle, both riding the shared use-list tables and the dedup worklist. Verdict: the exemplar of the fix branch -- the old full sweeps are converted to use-list-driven re-runs with two kernels shared between both engines; only the interface constraint on `events_of_block` is loose.

**codegen ( gcc-14 -O3 + clang-19 -O3 , the g6_misc harness ) :** both engines ride the same 1024-block cfg event ir ( 3 events per block , 3072 sources , 4 reps ) with every use-list walk and interpret callback inlined -- the 38/31 gcc and 23/22 clang calls are all allocator/mem ( known : gcc 7568 bytes / 1634 insns / 203 jcc / 147 vec ; clang 3602 / 849 / 124 / 26 . demanded : gcc 5463 / 1171 / 148 / 61 ; clang 3354 / 756 / 101 / 22 ) . the mask meets/transfers are scalar gpr or/and over the 64-bit words ( the vec insns are the bits_t row fills ) , the junk-source guards fold into plain compares , and gcc 's 2x body is unroll , not extra work . vs the O ( n_bits * U ) worst case the one-word masks cannot vectorize and nothing is missed ; verdict : good .

**struct basic_known_bits_t**: zero/one masks of n_bits_v width (provably-0 / provably-1 bits, always disjoint) (line 38).

#### `run_known_bits_analysis(preds_of_block, phis_of_block, events_of_block, source_count, read_source_of_event, write_source_of_event, phi_operand_source_of, interpret_event, on_source_bits)` -- line 64
- summary: forward least-fixpoint known-bits: phi meets AND operand knowledge (an undefined operand contributes empty knowledge and aborts the meet), events transfer via monotone `interpret_event`, knowledge only grows via OR-merge; growth of a source re-runs exactly its reader rows (event use lists) and operand phis (phi user lists). The phi seat rides the pred-side `edge_id_t` arc ( the kernel holds no bijection -- the NORMAL edge argument , O(1) from the row 's own walk ) .
- complexity: derived: seed sweep O(V + E + P) then each source grows at most 2*n_bits_v times (each zero/one bit flips once), each growth re-running its use row -- worst O(n_bits * U) where U = total use entries; not stated in doc.
- strengths: full reuse of `make_event_use_lists` + `make_phi_user_lists` + `dedup_worklist_t` (zero hand-rolled worklists); one vector of bits_t for sources+phis; monotone contract stated; junk sources (-1, >= count) guarded everywhere; ascending emission once per source.
- weaknesses: `events_of_block` is an unconstrained `const auto &` (needs size + random access but no requires-clause states it); the growth bound (and hence termination argument beyond "monotone") is implicit in bit counts; the seed pass runs events before any phi has knowledge (fine for least fixpoint, but the ordering argument lives only in the prose).
- style: canon.

#### `run_demanded_bits_analysis(preds_of_block, phis_of_block, events_of_block, source_count, read_source_of_event, write_source_of_event, phi_operand_source_of, interpret_demand, on_source_demanded)` -- line 197
- summary: backward least-fixpoint demanded masks: events' result demand (empty for result-less events -- the root-demand case is the client's transfer) flows back through `interpret_demand` to the read source; phi source demand scatters into all operand sources; growth re-runs exactly the events that WRITE the source. The phi seat rides the pred-side `edge_id_t` arc ( same ruling as the forward twin ) .
- complexity: derived O(n_bits_v * U) worst case, same shape as the forward engine; not stated in doc.
- strengths: the use-list kernel is re-keyed to the writer source with an inline guard lambda (invalid read/write never re-runs) -- a clean second consumer of the shared tables; descending seed sweep matches the backward direction; junk operands skipped in run_phi; same dedup worklist discipline.
- weaknesses: the writer-source re-key lambda duplicates the read/write validity logic already visible in `run_event` (two places to keep in sync); same unconstrained `events_of_block`; mask_t default-init `mask_t{}` relies on uintN_t zero-init being total (it is, but unchecked).
- style: canon.

---


## group 7 -- the fix-born heavy three ( opt/ : rmas / schedule / ssa_opt ) + opt/ssa_debug

### opt/rmas.hpp -- origin: fix

Minimum feedback arc sets (an exact exponential Held-Karp subset sweep + a polynomial reducible-flow-graph engine with a cycle-packing dual witness), DAG transitive reduction, general-digraph minimum equivalent arc set (exact between SCCs, honest 2-approx inside), and the cycle-node helper -- with callback "events" faces and thin range faces at the bottom. Verdict: algorithmically serious and unusually honest about what is exact vs. NP-hard, and the CSR/flat-arena/INPUT-arc-id discipline is mostly exemplary (guarded transpose, junk guards in both FAS kernels, ascending output ids); but the reducible engine is a ~530-line monolith whose internal pieces beg extraction, it violates its own "ONE flat CSR" banner in two places (`loads_raw` jagged rows, per-call `member_id_of` allocations), and two kernels (`calculate_minimum_equivalent_arc_set_events`, `calculate_transitive_reduction_dag_events`) are clean-rows CONTRACT kernels ( the s63 round ruled their guards provably dead -- the scc delegation meets junk first ; the partially-leftover guards inside min-equivalent are the one inconsistency to resolve ).

**codegen ( gcc-14 -O3 + clang-19 -O3 , the g7_heavy harness ) :** every kernel is the same access story -- CSR row walks over count-then-fill flat arenas , imul stride math only ( v*words in the reach rows , comp*ncomp in the seen table ) , zero division , all callbacks inlined both ways so the call columns are pure allocator/mem plumbing , and the vec columns are almost entirely vmovdqu/vmovdqa block moves with only a thin vpor/vpand slice ( the word-OR reach merges stay word-at-a-time ) . the compilers split exactly on the engine bodies : gcc 's flatten pastes the whole reducible engine into the wrapper ( 68028b / 13774 insns / 673 loops / 1902 jcc , 438 calls of which 161 delete + 136 new + 131 mem* -- the doc 's own per-build member_id_of / loads_raw allocation debt visible literally as allocator call density ) while clang keeps each engine as ONE shared comdat body behind a thin wrapper ( exact 3589b / 920 insns , transitive reduction 2455b / 621 , min-equivalent 8521b / 2187 , the reducible engine 19444b / 4975 insns / 216 calls ; the reducible wrapper 1487b / 336 ) , ~3x less total code for the same work . the exact Held-Karp kernel rides 42 allocator-only calls ( gcc 5676b / 1124 insns / 49 loops / 103 vec , clang wrapper 1890b / 440 / 57 vec ) , cycle_nodes is one scc row scan both ways ( gcc 4817 / 985 / 111 vec vs clang 2607 / 604 / 62 , fully inlined ) , and min-equivalent adds six introsort calls over the kept-pairs table ( gcc 38261b / 8563 insns / 518 loops / 566 vec ) . the transitive reduction is the branchiest kernel of the group ( gcc 18400b / 4156 insns / 673 jcc = 16% -- the per-arc coverage test is the data-dependent bound -- riding three introsort calls for the per-node arc sorts ) , the price of the incremental-merge formulation itself , not of the codegen . the verdict : good -- the flatten-vs-comdat gap is compiler taste , and the one real overhead ( the reducible engine 's allocator churn ) is the file 's own documented debt .

**struct minimum_feedback_arc_set_result_t** (l.98): removed INPUT arc ids (ascending) + survivors' topo order + total weight.
**struct reducible_fas_result_t** (l.328): FAS + order + total weight + packing_weight (dual witness, <= every FAS) + reducible verdict.
**struct transitive_reduction_result_t** (l.949): kept INPUT arc ids.
**struct minimum_equivalent_arc_set_result_t** (l.1023): kept INPUT arc ids + honesty labels (scc_count, approx_scc_arcs).

#### `calculate_minimum_feedback_arc_set_events(graph, weight_of_edge, on_remove)` -- line 106
- summary: exact minimum-weight feedback arc set on ANY digraph: self loops ride the answer outright, non-self arcs go into a per-head flat pool, then a Held-Karp sweep over subsets computes f[S] = least backward weight among the orders of S (choosing S's first vertex v pays the arcs the rest of S pours into v); replaying `choice` gives the survivors' topological order and the removed set.
- complexity: O(2^V + 2^V*E) time (each (subset, head) rescan re-walks the head's pool row; doc: "2^V words and 2^V pool scans"), O(2^V) extra space for f/choice (derived), O(V+E) pool.
- strengths: honest "exponential on purpose" doc with the topo-sort validity argument; junk slots and self loops handled per contract (l.139-144); flat count-then-fill pool; certificate order returned; deterministic ascending output; `asserts(n < 26)` holds the size class.
- weaknesses: `wof(e)` is re-invoked O(2^V * deg) times inside the DP (l.188) -- an expensive weight callback pays exponentially; the f/choice tables are two full 2^V allocations (choice fits in 5 bits for n<26); the DP's inner `for v` skips non-members by mask test instead of iterating the set bits.
- style: canon -- version_t first, MJZ_CX_FN, requires-clause callbacks, INPUT arc-id identity, flat arenas, junk guarded, honest determinism notes.
- verified: s83 ( the aaf57dd coverage round : the removed/order/weight twins + the remove stream == the removed list )

#### `detail::make_guarded_preds_(graph)` -- line 343
- summary: flat count-then-fill transpose CSR (preds) that SKIPS junk targets (v >= n), for the transpose kernels that index rows by target.
- complexity: O(V+E) time, O(V+E) space (derived).
- strengths: exactly the guarded twin of `make_inv` the reducible engine needs; detail ns + trailing underscore naming.
- weaknesses: none material.
- style: canon.

#### `calculate_minimum_feedback_arc_set_reducible_given_dominators_events(root, graph, weight_of_edge, idoms, on_remove)` -- line 363
- summary: the Ramachandran polynomial FAS for reducible flow graphs: contract check (strip dominator back arcs, Kahn must cover everything), natural loops per header (reverse flood from back-arc tails), region lattice (deepest region + parent loop via laminarity), then THE PACKING (innermost-first min-cost flows over shared capacities, arc price = number of enclosing loops whose header paths cross it) and THE CUTS (outermost-first max flows priced by inner packing loads), each committed cut filtered to arcs still on some h_out->h_in path; survivors' Kahn order is the certificate; irreducible inputs report themselves and answer nothing.
- complexity: no single doc figure; phase-wise (derived): reducibility check O(V*E) worst (idom-chain `dominates()` per arc), natural loops O(L*(E+V)) with an O(E) back-arc seed scan PER HEADER (l.506), mark arena O(L*n) bytes, on_path arena O(L*E) bytes, network rebuilds O(L*(V+E)) (3 builds/loop: l.756, 768, 842), plus L min-cost-flow and L max-flow calls whose internals live in flow.hpp (not re-derived here).
- strengths: the shared-capacity/loads ledger story is spelled out with counterexamples for both greedy directions; dual witness bounds the answer from below; `*_given_dominators` vs standalone split lets the compiler's An layer skip the idom rebuild; junk guards everywhere (`v >= n` at l.399, 453, 467, 547...); the DAG+self-loops fast path (l.535) avoids the whole engine.
- weaknesses: ~530 lines, the file's biggest monolith -- `build_network` (l.631), `net_paths` (l.689), the natural-loop layer (l.490), and the reachability check (l.412, a hand-rolled DFS) are all unextracted sub-algorithms; `loads_raw` is a jagged vector-of-vectors (l.765) against the file's own "ONE flat CSR" banner; `member_id_of` allocates a full n-word vector per call (l.617) and is called per network build (~3L allocations of O(n) each); `on_path` is L*E bytes (blowup risk on many-loop graphs); `dominates()` is an O(depth) idom-chain walk invoked per arc in O(E) places -- the code's own comment (l.435-436) says the interval table is the bulk answer; three separate inline Kahn loops (l.460, 540, 874); the network is rebuilt 3x per loop instead of cached across the packing/cuts phases; `wof(e)` re-invoked O(L*E) times.
- style: partial -- contracts/CSR/ids are canon, but the internal allocation discipline (jagged loads_raw, per-call member_id), the un-extracted lambdas, and the hand-rolled DFS/Kahn fall off the reuse canon (search.hpp, toposort.hpp, dom.hpp all exist).

#### `calculate_minimum_feedback_arc_set_reducible_events(root, graph, weight_of_edge, on_remove)` -- line 901
- summary: standalone sibling: builds the guarded preds CSR + `calculate_dominators_from_entry` idoms, forwards to the `*_given_dominators` form; empty-graph early-out forwards with an empty idom table.
- complexity: dominators + transpose, O(V+E)-class (dom.hpp's kernel, not re-derived) + the forward.
- strengths: exactly the thin "plain face" pattern; comment pins the two forms byte-for-byte equal via the component fuzzer.
- weaknesses: builds `preds` here AND AGAIN inside the callee (`make_guarded_preds_` at l.409) -- the transpose is computed twice.
- style: canon.
- verified: s83 ( the aaf57dd coverage round : the twins on the ancestor-rule reducible construction ( the back edges target dominators ) )

#### `calculate_cycle_nodes(graph)` -- line 921
- summary: nodes on some cycle = SCC size > 1 or a self loop; reuses `calculate_strongly_connected_components` then one row scan.
- complexity: O(V+E) time, O(V) extra space (derived; one SCC pass + edge scan).
- strengths: pure reuse of the scc kernel; the helper every client ends up writing.
- weaknesses: none material (junk targets only ever compared to `u`, safe).
- style: canon.

#### `calculate_transitive_reduction_dag_events(graph, on_keep)` -- line 945
- summary: unique minimum equivalent arc set of a DAG: per-node reach bitsets filled in descending topological (wave) order from `calculate_acyclic_graph_sequenced_components`; each node's successors are swept in ascending (wave, arc id) order and an arc survives iff its target is not yet covered by the reach accumulated from earlier siblings (parallel arcs collapse to the first); DAG contract asserted via `calculate_cycle_nodes`.
- complexity: O(E*V/64) word-ORs worst case (each kept arc merges a words-wide reach row) + O(E log E) sorts; O(V^2/64) extra space for the bitset table (all derived).
- strengths: correct Aho-Garey-Ullman incremental-merge formulation; sibling-sweep ordering makes parallel-arc collapse and determinism free; reuses the sequence kernel for the topo order; row sort of the condensed output rides the mutable span (l.1094-1100 comment explains the const-range trap).
- weaknesses: NO junk-target guard -- `target(e)` may be >= n, and the row merge at l.1012 (`reach[v*words + w]`) reads row v for any kept junk arc, which is out of bounds for EVERY v >= n (v*words >= n*words); the `e < nedges` filter at l.998 is vacuous (arc ids are ids by construction); per-node `arcs` vector allocation (l.996) is churn; reach table is O(V^2/64) regardless of sparsity.
- style: partial -- kernel reuse + determinism notes are canon; the missing junk guard breaks the contract every sibling kernel in this file honors.
- resolved: -- the junk-target guard landed at the arcs collection ( the target lambda hoisted above it , `e < nedges && target ( e ) < n` -- the family 's v >= n discipline ; the row-merge OOB died with it ) .

#### `calculate_minimum_equivalent_arc_set_events(graph, on_keep)` -- line 1031
- summary: minimum equivalent graph: SCC condensation de-paralleled via an ncomp^2 seen table, condensation's transitive reduction mapped back to the FIRST input arc per kept condensed arc (binary search over the sorted kept-pairs table), plus inside each SCC an in-tree + out-tree around the lowest-id member (<= 2*(|S|-1) arcs, at most twice optimal, honestly labeled because the exact answer is NP-hard).
- complexity: condensation O(V+E); seen table O(C^2) space (C = component count -- QUADRATIC on DAG-like inputs where C ~ n); TR of the condensation as above; first-input mapping O(E log K); in-tree per SCC O(|S|*(|S|+E_S)) worst (every pop rescans all members, l.1181-1193); out-tree O(E_S); all derived.
- strengths: exact/NP-hard split is documented and carried in the result struct (`approx_scc_arcs`); deterministic first-input-edge choice; the kept-pairs lookup carefully separates ARC IDS from TARGETS (l.1108-1110 comment flags the row/id trap).
- weaknesses: NO junk-target guard in the condensation count and fill passes -- `comp_of[v]` at l.1061/1084 is an OOB read for any junk target v >= n (the guard exists later at l.1136 and l.1217, so the hole is internal inconsistency, not a policy); the C^2 seen arena is a memory cliff (a 100k-node DAG pays 10^10 bytes); per-SCC `index_of`/`index_of2` are fresh n-word allocations inside the loop (l.1165, 1206) and the out-tree rebuilds what the in-tree just built; the in-tree BFS is quadratic in members (reverse adjacency is never materialized, unlike the out-tree's forward walk).
- style: partial -- reuse and honesty are canon; the junk hole, the quadratic arena, and the jagged per-SCC allocations are off the file's own discipline.
- resolved: -- the junk-endpoint guard rides BOTH condensation passes now ( the `e.from >= n || e.to >= n` skip , the keep pass 's own spelling -- the internal inconsistency died ) .

#### `calculate_minimum_feedback_arc_set(graph, weights)` -- line 1247
- summary: range face: binds the weights iterator, dummies on_remove, forwards to the events kernel.
- complexity: same as the events kernel.
- strengths: exact canon thin-face pattern (iterator-bound callback + no-op event).
- weaknesses: none.
- style: canon.

#### `calculate_minimum_feedback_arc_set_reducible_given_dominators(root, graph, weights, idoms)` -- line 1263
- summary: range face for the reducible kernel's given-dominators form (weights range -> weight_of_edge lambda, dummy on_remove).
- complexity: same as the events kernel.
- strengths: thin-face canon; unsigned-integral weight_t defaulted off the range's value type.
- weaknesses: none.
- style: canon.

#### `calculate_minimum_feedback_arc_set_reducible(root, graph, weights)` -- line 1279
- summary: range face for the standalone reducible kernel.
- complexity: same as the events kernel + dominators.
- strengths: thin-face canon.
- weaknesses: none.
- style: canon.

#### `calculate_transitive_reduction_dag(graph)` -- line 1292
- summary: plain face: no-arg on_keep, forwards to the events kernel.
- complexity: same as the events kernel.
- strengths: thin-face canon.
- weaknesses: none.
- style: canon.

#### `calculate_minimum_equivalent_arc_set(graph)` -- line 1300
- summary: plain face: no-arg on_keep, forwards to the events kernel.
- complexity: same as the events kernel.
- strengths: thin-face canon.
- weaknesses: none.
- style: canon.

### opt/schedule.hpp -- origin: fix

Two modulo-scheduling kernels: a resource-constrained critical-path LIST scheduler (SCC filter for unschedulable nodes, reverse-Kahn critical-path priorities, a hand-rolled binary heap ready list, one flat resource-unit arena, nth_element k-th-smallest free-time probe) and the recurrence MII (Karp's walk layer-DP inside a Dinkelbach ratio climb, restricted to the SCC core, with exact uint128 ratio comparisons). Verdict: both engines are carefully reasoned and unusually well documented (the MII banner's Karp-domination + splice-elimination argument is a proof sketch in comments), but the file is an unguarded clean-rows CONTRACT file ( junk deps flow raw into `make_inv` and the state arrays -- UB by contract, per the s63 two-tier junk discipline ; the signature does not SAY so ), and the hand-rolled heap is the one un-extracted sub-algorithm.

**codegen ( gcc-14 -O3 + clang-19 -O3 , the g7_heavy harness ) :** both schedulers walk the flat dep rows and the unit arenas with all callbacks inlined ( the list scheduler gcc 12955b / 2706 insns / 379 jcc / 134 loops vs clang 10668b / 2420 / 366 / 96 -- the hand-rolled heap sift and the nth_element free-time probe are fully inlined in both , the 85 vs 87 calls are allocator/mem plumbing only ) , jcc at 14-15% both ways , the data-dependent bound being the schedule order and the resource-freeing interleaving itself . the mii kernel carries the family 's only real arithmetic : the exact uint128 ratio discipline compiles to genuine 128-bit products plus divisions ( gcc 10615b / 2098 insns / 222 jcc / 83 loops / 175 vec with 32 muldiv -- mul pairs + div for the gcd/ceil steps ; clang 8966 / 2051 / 277 / 79 / 114 with 42 muldiv , 9 of them mulx ) and zero floating point anywhere , the (n+1)*n layer tables walked as flat stride-imul arrays . vs the stated bounds ( O(V+E) scans , O(V log V) heap work , "every pass O(V*E) exact" ) the codegen pays nothing beyond them -- the one unbounded corner ( the Dinkelbach climb 's pass count over distinct ratios ) is the doc 's own admitted hole , and the per-probe free_times row copies show up honestly as the memcpy density . the verdict : good -- both engines are textbook loop nests and the compilers only differ in unrolling taste .

#### `calculate_critical_path_list_schedule(deps_of_node_, latency_of, resource_class_count, resource_use_of, resource_capacity_of, on_schedule, on_unschedulable)` -- line 52
- summary: list scheduling: nodes on dependence cycles or self loops leave via on_unschedulable (ascending); priorities = longest latency path to a leaf via Kahn over the USER edges (leaves first); the ready list is a binary max heap keyed (priority desc, node id asc); the head starts at max(dep finishes, the k-th smallest unit free time per used class with k = use count); fires on_schedule(node, start) in schedule order; returns (order, start per node, makespan).
- complexity: derived: O(V+E) SCC + priority Kahn, O(V log V) total heap work, O(sum over (node, used class) of class-unit-count) for the free-time probes = O(V*U) worst (U = total units), O(V+E+R+U) extra space.
- strengths: the heap replaces a documented quadratic linear-scan-and-erase (l.134-138) with identical pick order (unique (priority,node) keys); the resource pool is ONE flat arena + per-class offsets (the scc/dominator bump discipline, l.182-194); nth_element replaces full copy+sort (l.207-209); scc filter reuses the lib kernel; determinism (tie by node id) is explicit.
- weaknesses: the clean-rows contract is undocumented at the signature ( junk deps = UB by contract , the s63 two-tier discipline ; see the ledger ) ; the binary heap is 40 lines of hand-rolled lambdas (heap_up/heap_down/ready_push/ready_pop, l.143-180) -- a reusable priority kernel wants extracting; output is a returned tuple of vectors (acceptable, but the canon's zero_init_/uninit_ client-storage faces are the established alternative); `free_times.assign` copies each used class's whole unit row per node per probe.
- style: partial -- requires-clause callback contract, flat arenas, scc reuse and doc banner are canon; the unguarded junk handling and the inline heap fall off it.

#### `calculate_recurrence_mii(deps_of_node_, latency_of_edge, distance_of_edge)` -- line 294
- summary: exact RecMII = ceil(max cycle ratio) over the dependence graph: restricts to the cyclic core (nontrivial SCCs + self loops, renumbered into ONE flat (target, latency, distance) arena with weight callbacks fired once per core edge at fill), then Karp's (k,node) layer DP (value-maximal exactly-k-edge walks, compared exactly via uint128 products at lam = p/q) inside a Dinkelbach climb through REAL cycle ratios: the n-layer domination test answers the sign question, the first repeated node on the reconstructed n-edge walk IS a positive cycle (the splice rescan the sketch carried provably cannot fire), its reduced ratio is the next lam; a zero-distance positive cycle answers the unbounded sentinel (max_latency * node_count).
- complexity: doc-quoted: "every pass is O ( V * E ) exact", layer table "O ( V ^ 2 ) cells", pass count = "the number of distinct ratios the iteration climbs, two or three on real dependence graphs"; V/E are the CORE's. Extra: O(core^2) space for the three layer tables, O(V+E) setup (derived).
- strengths: exact integer math (uint128 product comparisons, no floats, gcd-reduced ratios so the climb touches each ratio once); the core restriction means DAGs answer 0 without one dp cell; the domination/splice argument is written out and asserted (`asserts(value_positive(cyc_a, cyc_b))`); first-repeated-node cycle extraction with a stamping trick (one scan, one fresh stamp per extraction) instead of the classic splice loop; junk-free edge-id discipline via index_range (an edge IS its flat id here, canon).
- weaknesses: junk targets unguarded (`is_core[target]` at l.369, and deps feed both `calculate_strongly_connected_components` and `deps[node]` reads raw); three parallel (n+1)*n tables (walk_latency/walk_distance/walk_edge) instead of one cell struct (locality + one allocation); the worst-case pass count is not pinned by the doc (each pass strictly climbs through distinct cycle ratios -- fine in practice per doc, but a pathological ratio ladder is conceivable; unbounded_answer only covers the zero-distance case); `core_count` pass builds an scc_id->size vector via a full component rescan rather than node_to_scc_map-style reuse.
- style: partial -- the DP core, uint128 discipline and banner are exemplary; the missing junk guards are the contract break.
- resolved: -- the junk-target guards landed in the core scan and the fill walk ( `target < node_count && is_core [ target ]` / the `target >= node_count || ! is_core [ target ]` skip -- the two is_core OOB reads died ) .

### opt/ssa_debug.hpp -- origin: fix

Three small SSA bookkeeping kernels: debug-source-id compaction after deletions, remapping a row of debug references through the compaction map, and linear-scan live ranges of every SSA source over the reflow (linearized block/event) order, feeding color.hpp's timeline coloring. Verdict: clean, callback-driven, fully canon; the only notes are contract-shape ones (a deliberately unused uniformity param, and the reflow_plan layout reliance), nothing structural.

**codegen ( gcc-14 -O3 + clang-19 -O3 , the g7_heavy harness ) :** three pure linear row walks , fully inlined both ways ( the remap pair gcc 1350b / 314 insns / 11 calls vs clang 1527b / 380 / 18 -- nothing to vectorize , 0 vec on both , the imuls are the hash strides ) . the live-range kernel is the one with shape spread : gcc 2049b / 501 insns / 32 vec / 63 jcc vs clang 3077 / 756 / 0 vec / 127 jcc -- clang stays fully scalar and 50% bigger on the per-(phi,pred) operand re-walk where gcc pays the same work in block moves , and both walk the reflow positions and the succ/pred rows exactly once ( O(V + events + E + phi operands) , the stated bound itself ) . the bi-arc phi seat costs one inverse-table lookup per operand on both compilers -- no bijection walk survives inlining . the verdict : good -- the kernels are the bound and the gcc/clang spread is unrolling taste on a gather loop .

#### `remap_source_ids(source_count, keep_source, on_remap)` -- line 45
- summary: stable compaction map: survivors keep relative order, on_remap(old, new-or--1) fires for every old id ascending, returns survivor count.
- complexity: O(source_count) time, O(1) extra space (derived).
- strengths: the generic bookkeeping every deleting pass (DCE, phi replacement, coalescing) needs, stated once; exact requires-clause contract.
- weaknesses: none.
- style: canon.

#### `remap_debug_source_refs(source_refs, new_of_old, on_mapped, on_deleted)` -- line 74
- summary: walks a caller-defined row of debug references through new_of_old: on_mapped(row, old, new) for survivors, on_deleted(row, old) for dangling; returns dangling count; the row index passes through untouched so callers point at their own entries.
- complexity: O(rows) time, O(1) extra space (derived).
- strengths: the row-index-passthrough is a nice client-ownership touch; consistent sentinel discipline (-1).
- weaknesses: no bounds check that old_source < new_of_old.size() (contract-trusting; every sibling kernel asserts similar things).
- style: canon.
- resolved: -- the asserts landed ( `asserts ( old_source < uintlen_t ( std::ranges::size ( new_of_old ) ) )` , the house spelling ) .

#### `for_each_source_live_range(succs_of_block, preds_of_block, succ_edge_to_pred_bijective_map, phis_of_block, events_of_block, source_count, reflow_plan, read/write_source_of_event, phi_operand_source_of, on_source_live_range)` -- line 132
- summary: linear-scan live ranges over the reflow order: events define/use at their linear positions, a phi defines at its block's entry position and its operands are used at the END of the respective predecessor block (reflow_plan[from+1], the standard approximation); ranges reported as (first, span) via on_source_live_range, never-defined sources skipped, returns range count; sources and phis share one [0, source_count+phi_count) id space (rename_ssa's numbering). The phi seat rides the BI arc -- the kernel HOLDS the bijection ( the inverse is built once , O(E) , then O(1) per arc -- both sides ok to give ) .
- complexity: O(V + events + E + total phi operands) time, O(sources + phis) extra space (derived).
- strengths: reuses the ssa bundle's callback face (same contracts as run_constant_propagation), so a client implements read/write/phi-operand once and feeds every engine; flat first/last arrays; output shape (basic_index_range_t) plugs straight into color_timeline; the bijection param is CONSULTED (the inverse maps each pred arc to its succ id for the BI seat -- no bijection lookup demanded of the client).
- weaknesses: relies on reflow_plan having node_count+1 block slots then one slot per global event (first_section at l.160) -- the layout contract with calculate_reflow_plan lives only in the banner; `phi_operand_source_of` is invoked once per (phi, pred) and the pred rows are re-walked per block (fine, but the phi-user lists in use_lists.hpp already build this shape once for multiple engines).
- style: canon.

### opt/ssa_opt.hpp -- origin: fix

The SSA-frame optimization family: sparse conditional constant propagation (SCCP over event use lists with THREE dedup_worklist_t queues), mark-sweep dead code elimination, Briggs trivial-phi detection with memoized chain resolution, unreachable-block elimination, dead-block elimination to a worklist fixpoint, and straight-line block merging with a path-compressing alias walk. Verdict: the style exemplar of the whole group -- it rides make_event_use_lists/make_phi_user_lists, dedup_worklist_t, for_each_unreachable_block, compress_nodes, calculate_trivial_phi_picked and (as of the worklist round) dsu.hpp's disjoint_set_union_t instead of hand-rolling, and its banners document exactly which quadratic predecessor each worklist replaced; the two former lapses (eliminate_dead_code's hand-rolled dedup worklist, merge_straight_line_blocks' hand-rolled DSU) are both rides now.

**codegen ( gcc-14 -O3 + clang-19 -O3 , the g7_heavy harness ) :** the whole family is worklist/arena machines with every client interpreter callback inlined ( no indirect calls anywhere ; the call columns are allocator/mem plumbing plus , in clang 's sccp wrapper , ONE outlined call per shared table builder -- make_event_use_lists 2017b and make_phi_user_lists 2748b as shared comdat bodies -- where gcc 's flatten pastes them in ) . sccp is the heavy one : gcc 15195b / 3123 insns / 374 vec / 402 jcc / 97 loops vs clang 9976 / 2212 / 102 / 352 / 58 -- gcc vectorizes the lattice and state-array sweeps harder ( vmovdqu/vpaddq block fills and table walks ) while clang keeps them scalar , both inside the monotone-lattice amortized re-run bound and with 0 muldiv ( the lattice is pure compare/assign ) . dce ( gcc 5721 / 1189 / 48 vec vs clang 5307 / 1243 / 28 -- the packed definer decodes to shifts both ways ) and trivial phis ( gcc 3198 / 709 / 71 vec vs clang 2424 / 583 / 5 ) ride the same flat-arena shape , and the cfg trio ( unreachable + dead + merge in one wrapper ) shows the dsu path compression as plain find loops -- gcc 19825b / 4020 insns / 365 vec / 506 jcc vs clang 12033 / 2666 / 283 / 330 . vs the stated O(V+E)-class worklist bounds the codegen pays nothing extra -- the three-queue engine 's re-run rows ARE the amortization . the verdict : good -- the reuse architecture is visible in the machine code ( shared table builders , one allocation site per arena ) and the gcc/clang spread is sweep-vectorization taste , not a miss .

**struct const_prop_value_t** (l.90): 3-level lattice cell (kind: top/const/over + uint64 value), defaulted ==.
**inline constants const_prop_top_v/const_v/over_v** (l.96-98): lattice kind tags.
**struct const_prop_value_of_source_query_t** (l.104): requires-clause stand-in functor for the driver's value_of_source query (cl rejects closure types in requires parameter lists -- documented).

#### `out_degree_mask_truncated_(succs_of_block, block, mask)` -- line 80
- summary: helper: truncates a branch's out-edge bitmask to the block's out degree (bits past the out degree are ignored); out degrees >= 64 pass through.
- complexity: O(1).
- strengths: tiny, correct, keeps the 64-bit mask model explicit.
- weaknesses: for out_count >= 64 the mask silently cannot express all edges (inherent to the uintlen_t mask model).
- style: canon (trailing-_ internal helper).

#### `run_constant_propagation(succs_of_block, preds_of_block, succ_edge_to_pred_bijective_map, phis_of_block, events_of_block, source_count, entry_blocks, source_of_event, read_source_of_event, phi_operand_source_of, interpret_event, interpret_branch, on_source_value, on_block_state, on_edge_state)` -- line 114
- summary: Wegman-Zadeck SCCP: the pass owns lattices and control flow, the caller interprets single events and single branches; value moves re-run exactly the moved source's reader events (event use lists), its operand phis (phi user lists) and its defining block's branch; block execution flows from edge masks (OR-monotone, top condition = no edge yet); outputs the final lattice per source plus block/edge executability. BOTH edge seats ride the BI arc ( the kernel holds the bijection + the built inverse -- both sides ok to give ) : `phi_operand_source_of ( phi , bi_edge )` ( the phi user-list pass-through derives the arc O(1) from the pred-side arc + the inverse ) and `on_edge_state ( bi_edge , executable )` ( the final report walks the succ rows ' own edge_range , destroy_ssa 's discipline ) .
- complexity: derived: monotone 3-level lattice => each source value moves <= 2 times, each edge flips once => O(V + E + total phi operands) amortized re-evaluations of caller interpreters; setup builds the use lists O(same).
- strengths: THE reuse showcase -- make_event_use_lists + make_phi_user_lists built once and shared, three dedup_worklist_t queues (block/value/phi) instead of round-robin sweeps (the banner documents the old quadratic behavior); the value_of_source stand-in functor solves a real cl quirk and is explained; block_of_source built once from the shared tables.
- weaknesses: `block_mask` (l.157) is WRITE-ONLY dead state -- allocated n words, assigned at l.276, never read (leftover of the pre-worklist engine?); `source_of_ordinal` is rebuilt locally although the use-lists bundle already carries the ordinal<->block translation; the three queues are drained in fixed priority (blocks, then values, then phis) -- documented as fair/reach-same-fixpoint, but a single interleaved drain would need no justification.
- style: canon -- the file's high-water mark.

#### `eliminate_dead_code(succs_of_block, preds_of_block, phis_of_block, events_of_block, source_count, is_observable_event, read_source_of_event, write_source_of_event, phi_operand_source_of, on_dead_event, on_dead_phi, on_live_event)` -- line 328
- summary: mark-sweep DCE: the definer of each source as ONE packed word (none_v | event ordinal<<1|1 | phi id<<1), seeds = observable events' read sources, the dedup worklist marks transitively (a live source marks its defining event or phi; a live event marks its read source; a live phi marks all operand sources); reports dead/live events and dead phis, returns dead count.
- complexity: O(V + E + total phi operands) marks plus O(E log V) worst for the per-event `upper_bound` over event_begin (derived).
- strengths: clean reader-id space ([0,events) events, [events,+phi) phis); on_dead_phi passes the var id (phis_of_block.edges[phi]) so clients can find their rows; the worklist is dedup_worklist_t with live_source kept as the ever-marked guard (the s65 lesson spelled at the site -- a once-only mark-sweep keeps its own mask, the pending flag clears on pop); the packed definer row is one allocation and one decode shift; the pop of a never-defined source (a read-but-undefined var) is the explicit no-op branch.
- weaknesses: `upper_bound` recovers (block, event) from an ordinal (kept: the sccp.hpp precedent -- no extra row for a log factor).
- style: canon (the worklist ride, the packed definer, the stated ever-marked discipline).

#### `eliminate_trivial_phis(preds_of_block, phis_of_block, source_count, phi_operand_source_of, on_trivial_phi)` -- line 498
- summary: Briggs trivial-phi detection: per phi, `calculate_trivial_phi_picked` over its operand row with the phi itself as dst; picked == -1 is ambiguous (disagree vs all-self/undef) so a disambiguating rescan keeps only the all-self/undef case (replacement = undefined); chains then resolve via a memoized walk (resolve_state 0/1/2 + an explicit stack) -- following a resolved phi adopts its answer, cycles and non-trivial ends resolve to undefined; on_trivial_phi(block, phi, var, replacement) reports, returns trivial count.
- complexity: O(total phi operands) detection (each phi's operand row once via the reused kernel) + O(phi_count) resolution (each phi walked once globally) (derived; the banner documents the old quadratic per-phi chain walk).
- strengths: reuses ssa.hpp's calculate_trivial_phi_picked instead of re-deriving; the memoized chain resolution is a textbook iterative fixpoint with the cycle/non-trivial cases spelled out; only-reports contract (applying is the caller's job) keeps it composable with remap_source_ids.
- weaknesses: two sentinel schemes to keep straight (-2 none / -1 undefined in `replacement`, plus the picked-kernel's own -1 ambiguity) -- subtle and only the comments carry it.
- style: canon.

#### `eliminate_unreachable_blocks(succs_of_block, entries, edge_mapping)` -- line 616
- summary: drops every block not reachable from any entry: keep flags off `for_each_unreachable_block`, then ONE `compress_nodes` transform fires edge_mapping and returns {new forest, new_to_old} (invertible via range_bijective_inv for old->new).
- complexity: O(V+E) (reachability + compress, derived).
- strengths: pure composition of two existing kernels; multiple entries handled consistently with the dominator kernel's reachability (stated).
- weaknesses: none material.
- style: canon.
- verified: s82b ( the aaf57dd coverage round : the brute BFS keep-mask + the compress replay ( new-id targets ) )

#### `eliminate_dead_blocks(succs_of_block, entries, keep_block_callback, edge_mapping)` -- line 650
- summary: fixpoint drop of blocks with no kept predecessors that are neither entries nor observable (keep_block_callback): pending = pred-edge count via ONE make_inv transpose, dedup_worklist_t drives the cascade (a dying block decrements its successors' counts), then one compress_nodes.
- complexity: O(V+E) time, O(V+E) space (derived).
- strengths: the worklist discipline replaces documented quadratic full sweeps; dedup_worklist_t + make_inv + compress_nodes composition; keep_block_callback consulted at most once per block.
- weaknesses: a non-entry block whose only pred edge is a SELF loop never reaches pending 0 (its self edge counts), so self-loop-only dead blocks survive this pass -- unreachable elimination is the documented complement, but the interaction is only implicit.
- style: canon.
- verified: s82b ( the aaf57dd coverage round : the brute no-pred fixpoint + the compress replay )

#### `merge_straight_line_blocks(succs_of_block, entries, merge_allowed_callback, on_merge, block_map_callback)` -- line 729
- summary: merges child into parent when parent's single successor is child, child has exactly one pred (parent), child is not an entry, and the callback accepts; iterated to fixpoint: the candidate set is static (in-deg 1, non-entry), live rows are spans into an immutable edge copy, dying children alias to their merge root (dsu.hpp's disjoint_set_union_t, rankless -- find_and_cache_root IS the path-compressing walk, get_parent(b)==b is the live test), a merge re-queues the dying child's successors (the only blocks whose qualification can flip); the merged forest is built straight into the CSR (count pass then fill -- the filter_edges idiom), on_merge reports final roots and block_map gives every old block its live new id (children map to their root's new id).
- complexity: O(V+E) time with amortized path-compressed alias walks (the rankless unite keeps the live root the root -- the parent direction is the merge direction; derived), O(V+E) extra space (edge copy + rows + the DSU store).
- strengths: the static-candidate-set insight (a merge never changes live in-degrees) is correct and documented; direct CSR build avoids the staging copy; reporting order and returned forest are pinned against the old sweeps; edges_copy keeps the immutable rows stable while rows are re-pointed; the alias walk is the lib's own DSU (rankless_find_and_unite_root at the merge site -- the direction argument is spelled there).
- weaknesses: no edge_map is provided (documented as impossible -- parent rows are REPLACED, old edge ids die), which is honest but makes debug-info tracking genuinely harder; the `row_span_t` local struct duplicates what basic_index_range_t from csr.hpp spells (same {i,n} shape).
- style: canon (the dedup worklist, the DSU ride, the flat direct build).

---


## group 8 -- the opt family part 1 ( base / ai / alias / apply / census / cfg / cse / divcert / dse / edge / equi / escape / fix / hoist )

### opt/base.hpp -- origin: fix
The family banner + THE SHARED SCOPED DOMINATOR PREORDER. The banner includes `../csr.hpp`, declares `mjz::opt_ns`, and states the family conventions (uintlen_t ids, `version_t`-templated entries, CSR rows/event streams in, pure tables out, MJZ_CX_FN noexcept, none_v sentinel); the walk kernel below is the family's first shared algorithm -- vn.hpp and mem.hpp rode the same frame stack twice before it.

**codegen ( gcc-14 -O3 + clang-19 -O3 , the g8a_analysis / g8b_flow / g8c_transforms / g8_aes harness ) :** the walk is the iterative ( block , child-cursor , marks ) frame stack over the dom-children CSR rows , callbacks fully inlined both ways , the standalone kernel 951b / 228 insns / 7 loops on gcc and 685b / 170 on clang -- the only calls are the frame vector's grow / destroy ; in the real consumers the instantiations split by compiler ( gcc emits ONE shared comdat body of the walk , 603 insns / 19 loops , that value_number calls while inlining the mem.hpp twin into its caller ; clang inlines the walk into value_number outright ) . the by-value marks land in stack slots at every push exactly as the contract wants -- no indirection survives the frame push . the verdict : good -- the frame push / pop per block is the whole price over the stated O ( V + dom-tree edges ) , and it is the generic marks-type cost , not a codegen miss .

#### `for_each_dom_scoped_block<version_v, marks_t>(dom_rows, capture_marks, on_enter, on_leave)` -- line 61
- summary: the scoped-table engines' traversal, stated once: a preorder over the dominator-tree children rows with a client marks type captured at every frame push (the arena state before the child's entry -- the root included), on_enter(block) running the block's own scan at its first visit, on_leave(block, marks) truncating back; a junk child (out of range or none_v) is skipped (the family's junk rule).
- complexity: O(V) frames, one row walk per block -- O(V + dom-tree edges) time, O(depth) frames (derived).
- strengths: the marks travel BY VALUE inside the frame (the subtree's own pushes cannot corrupt them -- vn's four arena marks and mem's sequence watermark both rely on it); the capture/enter/leave contract is a requires-clause in the family form; the walk is iterative (no recursion); version_v + marks_t are the client's, the traversal is the kernel's.
- weaknesses: the root is hardcoded block 0 (the single-entry dominator-tree contract both clients assumed anyway -- a multi-root forest would need a seed loop at the caller); the enter callback cannot early-exit (the two clients never needed it).
- style: canon.

### aes.hpp ( the mjz_lib root ) -- origin: fix
The constexpr AES-256 single-block cipher, FIPS-197 exactly (Nk=8, Nb=4, Nr=14), as the author's own struct-driven redesign: `aes_state_t<version_v>` -- the explicit ctor takes the 32-byte `key_t` and expands the 240-byte schedule ONCE (the schedule-reuse contract the free-function faces never had), then the CONST public faces `encrypt_block` / `decrypt_block` take and return the 16-byte `state_t` byte arrays (the FIPS byte order IS the array index order -- no endianness, no wide integer carrier, anywhere), each delegating to its private mutating `*_impl` twin over a copy of the struct. The whole cipher is constexpr (the `MJZ_CX_AL_FN` always-inline flavor throughout) and spelled in the C++20 ranges voice (`std::views::iota` index walks, `std::ranges::transform` / `for_each` / `rotate` / `copy_n`); the S-box / inverse S-box / Rcon / column-mixing tables are COMPUTED by their constexpr factories -- nothing hand-copied. The file rides the mjz_lib root umbrella (`mjz_lib/alllib.hpp` -- the cipher is a byte-array consumer, not a graph kernel) and lives in plain `mjz`. Tested by its own standalone TU (graph/test/aes_test.hpp + scripts/aes_runner.cpp, linked -lcrypto -- NOT part of run_all_graph_tests: the battery stays OpenSSL-free), separate from the graph fuzzing by contract.

**codegen ( gcc-14 -O3 + clang-19 -O3 , the g8_aes harness , -lcrypto on both command lines ) :** the substitution stays a byte-wise s-box table walk on BOTH compilers ( 508 movzbl loads inside gcc's stream body , 41 in clang's -- no T-tables , no pshufb substitution , the FIPS byte order preserved exactly ) ; what differs is the round structure -- gcc flattens encrypt + decrypt + the 240-byte schedule expansion into straight-line sse code ( the stream kernel 14530b / 2995 insns / 64 loops , the ONLY call memmove@plt -- the 256-byte copy-per-call face -- and the rekey column 1650 insns of fully unrolled expansion ) while clang keeps tight round loops ( 1642b / 365 insns / 3 loops , the const wrappers calling the *_impl twins separately ) . zero div / zero libm anywhere , the gf arithmetic folded into the .rodata tables at compile time exactly as the banner claims . the verdict : good -- both shapes are table+alu bound within a small constant of the ~168-loads-a-block best , the 10x code-size gap is compiler taste ( gcc unrolls , clang loops ) , and the schedule-reuse contract is visible in the machine code ( the stream path never re-expands ) .

#### `aes_state_t<version_v>` (the shape constants + the five aliases) -- line 30
- summary: the cipher struct: the fixed shape constants (block 16 bytes, key 32, 14 rounds, 4-byte words, 8 key words, 60 expanded words = 240 bytes) and the type aliases that name every face the family speaks (state_t / key_t / schedule_t / word_t / matrix_t); the private members are the 16-byte state scratch and the 240-byte schedule, plus four `views::iota` index ranges the walks ride.
- complexity: O(1) everything (fixed sizes); the struct itself is 256 bytes of state (16 state + 240 schedule).
- strengths: every magic number the cipher speaks is named once at the top; the aliases keep every later signature in the file's own vocabulary.
- weaknesses: the `version_v` template parameter is currently unused inside (the faces are byte arrays -- no word-order plumbing).
- style: canon (the author's own file).
- verified: the AES test (every face + every constant through the KAT chain).

#### `multiply_by_x_in_gf256(v)` / `multiply_in_galois_field(a, b)` / `multiplicative_inverse_in_gf256(v)` / `rotate_byte_left_by_bits(v, n)` / `substitute_byte_with_s_box(v)` -- lines 59 / 63 / 76 / 91 / 95
- summary: the GF(2^8) arithmetic: the xtime step (the modulus x^8+x^4+x^3+x+1 folded into the carry xor), the bit-serial product over the 8 multiplier bits, the multiplicative inverse as the left-to-right square-and-multiply walk over the exponent 0xfe bits (0 maps to 0), the byte rotation, and the S-box entry as the inverse followed by the affine map in its rotation form (inv ^ rol1 ^ rol2 ^ rol3 ^ rol4 ^ 0x63).
- complexity: each O(8) fixed loops -- O(1), typical == worst == best (the inverse is 8 squarings + 7 muls, ~15 gf-mul steps, all at compile time for the tables).
- strengths: the entire table construction is derived from the FIPS definition -- a typo anywhere in the tables is impossible by construction; the rotation-form affine map is the textbook identity, verified by the KAT; the KAT + the live OpenSSL differential pin it end to end.
- weaknesses: the bit-serial product is the per-byte chain -- a T-table (or the log/antilog pair) would be faster per byte at the cost of two 256-entry tables (irrelevant at the current consumers: compile-time table builds and the test fuzz).
- style: canon.
- verified: the AES test (the FIPS C.3 KAT chain + every block).

#### `generate_forward_substitution_table()` / `generate_inverse_substitution_table(forward)` + `forward_substitution_table_v` / `inverse_substitution_table_v` / `round_constants_v` / `forward_column_mixing_matrix_v` / `inverse_column_mixing_matrix_v` -- lines 103 / 112 / 123-127 / 128 / 140 / 144
- summary: the compile-time table factories and their `MJZ_MCONSTANT` tables: the S-box over all 256 inputs, the inverse S-box as the inverse permutation, the Rcon doublings (an 8-slot table, rcon[i] = x^(i-1), indices 1..7 read by the AES-256 schedule), and the two column-mixing matrices spelled as `matrix_t` (the [2 3 1 1] forward circulant and the [14 11 13 9] inverse) -- constant-initialized, .rodata at runtime.
- complexity: O(256 x ~15 gf steps) build, each O(1) read -- zero runtime cost.
- strengths: no hand-copied byte anywhere in the lib; the matrices-as-data make apply_column_mixing one generic matrix walk instead of two hand-unrolled circulants.
- weaknesses: round_constants_v slot 0 is dead (the doubling chain seeds at 1) -- harmless, one byte of .rodata.
- style: canon.
- verified: the AES test (the published-table pins + the KAT chain + the differential).

#### `substitute_word_bytes(word)` / `rotate_word_left_by_one_byte(word)` / `substitute_state_bytes(table)` / `apply_round_key(round)` / `apply_row_shifts(inverse)` / `apply_column_mixing(matrix)` -- lines 148 / 156 / 159 / 166 / 175 / 196
- summary: the six round primitives: the word faces the schedule rides (SubWord, RotWord), the whole-state substitution through either table, the positional key XOR at `key_schedule + 16*round` (a `ranges::transform` over three iterators), the row shifts in both directions (row r rotates left/right by r -- ONE member, the direction is a bool), and the column mix as the generic matrix-vector product over `matrix_t`.
- complexity: each O(16) or O(16 x 4 gf-mul) fixed -- typical == worst.
- strengths: the both-directions row shift and the both-matrices column mix are ONE member each (the old design spelled four separate functions); every walk is a named range algorithm; the FIPS flat state order (byte i = state position i) is preserved.
- weaknesses: none.
- style: canon.
- verified: the AES test ( every round of every KAT + the differential ) .

#### `expand_key_schedule(cipher_key)` -- line 216
- summary: the 240-byte AES-256 key schedule (the 60 four-byte words, flat, FIPS order: word w's byte j at [4w+j], the master key's 32 bytes ARE words 0..7 positionally) with the AES-256 extra SubWord at word % 8 == 4 and the RotWord+SubWord+Rcon at word % 8 == 0; the per-word fold is a three-iterator `ranges::transform` writing the new word over the word 8 back.
- complexity: O(52) word steps, each O(4) -- fixed O(1) (typical == worst); O(240 bytes) space, expanded ONCE per struct.
- strengths: byte-serial (no 32-bit endianness anywhere -- the schedule bytes compare positionally against any reference); the once-per-key expansion is the struct's whole reason (the block faces ride it).
- weaknesses: none (the schedule-reuse contract answers the old design's per-call schedule note).
- style: canon.
- verified: the AES test ( the FIPS C.3 KAT chain + every fuzz key ) .

#### `encrypt_block_impl(plaintext)` / `decrypt_block_impl(ciphertext)` (the private mutating pair) -- lines 246 / 263
- summary: the round drivers over the struct's own state scratch: AddRoundKey(0), 13 x (SubBytes, ShiftRows, MixColumns, AddRoundKey), the final (SubBytes, ShiftRows, AddRoundKey(14)) -- and the InvCipher mirror (AddRoundKey(14), rounds 13..1 x (InvShiftRows, InvSubBytes, AddRoundKey, InvMixColumns), the final (InvShiftRows, InvSubBytes, AddRoundKey(0))); the answer is the exchanged-out scratch.
- complexity: O(1) fixed each (14 rounds x 16 bytes x O(1) primitives, no schedule work); O(1) scratch -- typical == worst.
- strengths: the exact FIPS round order both ways (the equivalent-inverse-cipher reordering is NOT taken); constexpr + noexcept end to end; the schedule rides the struct.
- weaknesses: they MUTATE the state scratch -- private by design, the const wrappers are the public contract.
- style: canon.
- verified: the AES test ( every KAT + the differential , through the public faces ) .

#### `aes_state_t<version_v>(key_t)` (the explicit ctor) -- line 281
- summary: constructs the cipher for one key: the 240-byte schedule expansion, nothing else -- the block faces then reuse it for the object's lifetime.
- complexity: O(1) fixed (52 word steps); the struct is 256 bytes.
- strengths: the schedule cost is paid once per key, not per block -- the multi-block consumer contract.
- weaknesses: none.
- style: canon.
- verified: the AES test ( the three-blocks-per-key fuzz rounds -- the reuse is pinned by construction ) .

#### `encrypt_block(plaintext)` / `decrypt_block(ciphertext)` (the const public faces) -- lines 284 / 287
- summary: the public contract: each copies the struct and runs its `*_impl` twin over the copy -- `encrypt_block` / `decrypt_block` are CONST and pure from the caller's view (two threads may share one cipher object; the answer is a fresh `state_t`).
- complexity: O(1) fixed (the impl pair + one 256-byte struct copy per call); O(1) space.
- strengths: const + noexcept + constexpr end to end (the static_assert KAT battery runs the const faces in the compiler); the schedule-reuse contract keeps its once-per-key cost while the faces stay shareable.
- weaknesses: the copy-per-call (256 bytes) is the price of the const face -- in-place callers have the private impl pair; no key-schedule exposure for consumers wanting raw round keys.
- style: canon.
- verified: the AES test ( FIPS-197 C.3 + 6 pinned vectors, compile time AND runtime, both version instantiations, three-blocks-per-key OpenSSL differentials + roundtrips ).

#### `decrypt_block(ciphertext)` -- line 287
- summary: the InvCipher over one block through the same const face (the decrypt mirror of the entry above).
- complexity: O(1) fixed (same shape as the encrypt face -- the inverse matrix walk is equally 16 gf-muls a round); O(1) space.
- strengths: the exact FIPS round order (the equivalent-inverse-cipher reordering is NOT taken -- the plain InvCipher keeps the audit trail straight); constexpr + const; decrypt(encrypt(k, b)) == b proven by the fuzz roundtrips.
- weaknesses: same copy-per-call note.
- style: canon.
- verified: the AES test ( every KAT + the live OpenSSL decrypt differentials + roundtrips, both version instantiations ).

### opt/ai.hpp -- origin: fix
Interval abstract-interpretation driver over iv_ns (interval.hpp carries the real doc banner): chaotic round-robin solve with client-chosen widening points, a patience cap, and post-fixpoint narrowing. Verdict: algorithmically sound and the callback policy split is exemplary; the driver mechanics are where the canon's worklist discipline is skipped.

**codegen ( gcc-14 -O3 + clang-19 -O3 , the g8a_analysis harness ) :** gcc inlines the whole driver into the pass wrapper ( 2462 insns / 61 loops / 593 vector insns -- the nv-row sweeps unrolled and sse-vectorized , 315 jcc , 16 calls for the two nb*nv tables ) while clang keeps solve_forward a separate 9402b body ( 1871 insns / 70 loops / 237 vec / 258 jcc ) under a 366-insn wrapper , with edge_state_at riding inside both . the four callbacks ( entry_top / refine_edge / phi_join / transfer ) inline to straight-line code on both compilers -- zero callback call density , the std::sort-comparator rule realized in the machine code . the full-re-sweep shape shows as the per-round nb x nv loop nest with no dirty-block shortcut ( the catalog's own note ) and the widening branch is the branchy corner . the verdict : good-enough -- bounds are client-capped and predictable , the vectorization of the tiny nv rows is where gcc pays code size for speed , and the chaotic-iteration cost is the algorithm's own price , not a codegen miss .

**struct ai_result_t<version_v>** (line 33): per-block entry/exit interval rows (nb*nv `iv_t`) + `converged`; exit table is the fixpoint's own working state exported (the B4 note). Naming slip: public member `exit_` carries the trailing-underscore (internal) convention while `entry` does not.

#### `edge_state_at(R, nv, p, b, cb)` -- line 51
- summary: post-fixpoint per-edge query: copies pred p's exit row into a fresh vector and applies the client's `refine_edge(p, b, edge)` fact; junk p returns a default row.
- complexity: O(nv) time, one heap vector per call (derived).
- strengths: pure read over the already-solved exit_ table (no re-run); the SAME callback object the driver used (one policy, two faces); junk guard `/(nv ? nv : 1)` avoids a zero divide.
- weaknesses: by-value vector return per call (off the client-storage canon); junk-p branch returns value-initialized `iv_t` rows, which are TOP ({INT64_MIN, INT64_MAX, bot=false}), while the comment says "junk : bottom" -- doc/code mismatch, and the solver's own uninitialized state is bottom {0,0,true}.
- style: partial -- version_v/MJZ_CX_FN/noexcept fine; no requires-clause for CB, per-call allocation, sentinel-comment bug.
- verified: s79f ( the aaf57dd coverage round : the B4 query twin + the junk-p TOP rows )

#### `solve_forward(nb, nv, preds, widen_at, entry_block, plain_cap, widen_cap, narrow_rounds, cb)` -- line 67
- summary: chaotic-iteration interval AI: ascending-block sweeps; entry = iv_join hull over per-pred exit rows each refined by `refine_edge`; `entry_top`/`phi_join`/`transfer` callbacks; plain rounds until `plain_cap`, then widening only at client `widen_at` points, give-up at `plain_cap + widen_cap` (converged=false, client falls back to sound TOP); then `narrow_rounds` narrowing sweeps (iv_narrow against the widened state).
- complexity: O((plain_cap + widen_cap) x nb x nv x (avg_preds + 1)) time before callback cost -- rounds are hard-capped (derived); O(nb*nv) extra space for the two tables moved into R.
- strengths: textbook Cousot widen-at-points-then-narrow; termination bounded by construction (cap), no lattice-chain argument needed; junk preds (p >= nb) and untouched preds skipped; unreachable blocks stay bottom; scratch rows (st/edge) hoisted out of the loops -- allocation-lean inner sweep; exit table exported instead of recomputed (B4).
- weaknesses: full re-sweep every round -- no dirty-block worklist (`touched` is a reachability mask, not a change mask, so one changed block re-dirties nothing and everything is rescanned); lines 100-102 re-store bottom into `st` that the loop top (86-87) already set to bottom -- dead code; the `st[v] = old` "paranoia" branch in widening is unreachable belt-and-braces; the CB contract (entry_top/refine_edge/phi_join/transfer) is prose in interval.hpp, not a requires-clause.
- style: partial -- version_v first, MJZ_CX_FN, noexcept, junk-tolerant rows; no worklist, no requires-clause, big by-value result, `exit_` naming slip.
- verified: s79f ( the aaf57dd coverage round : the fixpoint-is-a-fixpoint recompute off R 's own tables + the transfer twin + the junk edge face )

### opt/alias.hpp -- origin: fix
Allocation-identity resolution (copy/phi fixpoint) as one kernel. Verdict: right contract, naive engine -- round-robin rescans where a worklist or topo order makes it near-linear, and the record list carries a heap vector per phi.

**codegen ( gcc-14 -O3 + clang-19 -O3 , the g8a_analysis harness ) :** a record-list walk with per-phi arg vectors -- gcc 541 insns / 29 loops / 79 jcc , clang 421 insns / 63 jcc , both fully inlined into the wrapper , every call ( 16 / 16 ) allocation machinery for the def rows and the re-seeded single table . the copy branch is a compare-and-swap cell chain , the phi branch the per-arg same-id scan with the early bail . the verdict : good-enough -- the round-robin rescan shows as the outer round loop ( the O ( rounds x defs ) shape the catalog flags ) but the inner code is tight scalar table math well inside the stated bound ; the per-def heap arg vectors are the record-list input face's own generic-ness price , not a codegen miss .

**struct alias_def_t** (line 49): var/kind/src + `std::vector<uintlen_t> args` per phi def -- a per-record allocation where a CSR span into client storage would do.

#### `resolve_single_ids(defs, single, n_vars, max_rounds)` -- line 56
- summary: in-place fixpoint over the def list: copy propagates single[src] to single[dst]; phi resolves iff every arg is a valid var whose single is the same non-none id; rounds repeat until quiet or the client cap (historical 64).
- complexity: O(rounds x (defs + total phi args)) (derived); worst case O(D^2) -- a copy chain listed against its dataflow order propagates one hop per round.
- strengths: `single` mutated in place (client storage, pre-seeded by the wrapper's Alloc pass); quiet-round early exit; junk vars (>= n_vars) and none args skipped; cap is client policy and documented as such; contract prose is unusually complete (N-ary phi, absent-arg-obscure rule).
- weaknesses: naive chaotic iteration -- no worklist, no topological order, so the cap can silently truncate a legitimately long chain; phi args live in per-def heap vectors (record list should be CSR); the per-arg `ok &=` scan restarts nothing when one arg fails -- fine, but the whole inner check could be a single pass with an early bail idiom.
- style: partial -- version_v/MJZ_CX_FN/noexcept/in-place storage fine; vector-of-structs-with-vectors input, round-robin engine.
- verified: s79g ( the aaf57dd coverage round : the fixpoint verification -- every def 's rule holds on the final table )

### opt/apply.hpp -- origin: fix
The rewrite-commit spine shared by the five loop passes (mint/rekey/reflow) stated once as pure data. Verdict: good extraction with two contract bugs -- the "malformed -> empty plan" path returns a half-populated plan, and rekeys identify edges by (from, slot) instead of the flat CSR edge index.

**codegen ( gcc-14 -O3 + clang-19 -O3 , the g8a_analysis harness ) :** bijection validation , boundary rekey collection and the reflow spans as pure table walks -- gcc inlines the whole column ( 1257 insns / 58 loops / 171 jcc / 138 vec : the clone_of and row_of copies sse'd ) while clang splits the faces out ( wrapper 588 insns + calculate_apply_plan 467 + calculate_row_shifts 193 as separate bodies ) . loop bounds are client rows ( nb + slots ) , the growth-only clamp is one compare , the malformed-plan early return one branch ; the 40 calls gcc / 33 clang are the plan's own vector builds ( one allocation per output table , the pure-data contract ) . the verdict : good -- linear scans , no data-dependent corners , and the half-populated-plan contract note is invisible in codegen ( both compilers just return the partial struct ) .

**struct apply_plan_t** (line 69): clone_of bijection, rekeys as (from, slot, target) triples, row_of spans, fresh_count, tail.

#### `calculate_apply_plan(in_mask, clone_of_arg, clone_base, succs_rows, row_begin, row_end, extra_len)` -- line 80
- summary: validates mask <-> clone-map bijection (mismatch -> early return), collects boundary-edge rekeys into clones, states the site reflow as identity-on-live-rows + fresh tail span (max row_end + extra_len).
- complexity: O(nb + E) time, O(nb + E + fresh) space (derived).
- strengths: bijection validation up front; junk targets (t >= nb) never rekeyed; pure data out; the disjoint-union-embedding theory banner is honest about why reflow is the identity on live rows.
- weaknesses: the malformed path's `return P` fires AFTER `P.clone_of` was assigned and filled -- the "empty plan" actually carries a populated clone_of with fresh_count/rekeys/row_of empty, so the client gets an inconsistent recovery signal depending on which member it inspects; `std::ignore = clone_base` -- a parameter accepted and discarded (face debt); rekey rows identify an edge by (from, slot), forcing the client to re-scan its succ row to find the edge -- the flat CSR edge index is the canon identity; row_of is a vector of unnamed std::pairs.
- style: partial -- version_v/MJZ_CX_FN/noexcept/pure tables fine; (from,slot) edge identity is the {from,to}-pair deviation's cousin, and the malformed contract does not match the code.

#### `calculate_row_shifts(rows, at, removed, added)` -- line 147
- summary: one-edit reflow for the whole row table: rows below `at` untouched, at-or-above shift by delta -- with delta clamped to growth only (added >= removed).
- complexity: O(rows) time and space (derived).
- strengths: reserve()d single pass; the no-straddle guarantee is stated in the banner.
- weaknesses: half an algorithm -- when removed > added, delta is silently 0 and the comment delegates the negative shift to the client; a row straddling `at` (b < at <= e) is passed through unshifted and corrupts the client's table with no diagnostic.
- style: partial -- unversioned plain face is fine (the versioned twin below is the canon pattern), but the growth-only clamp is a semantic trap.

#### `calculate_row_shifts<version_v>(rows, at, removed, added)` -- line 173
- summary: versioned pure forward to the plain twin (the family convention: version stated first, body identical).
- complexity: O(rows) (derived).
- strengths: exactly the thin versioned-face pattern the canon asks for.
- weaknesses: none beyond the callee's.
- style: canon.

### opt/census.hpp -- origin: fix
The per-var def-site/const census + region masks + innermost-first header order, killing five documented re-rolls (licm build_fn, loop_scan, unroll UnrScan, rotate RotScan, shared readers). Verdict: canon -- the header order is the stable ( depth desc , id asc ) sort now ( the retired exchange sort carried the wrong determinism claim , the s70c oracle re-strengthened ) .

**codegen ( gcc-14 -O3 + clang-19 -O3 , the g8a_analysis harness ) :** one pass over the site stream writing four flat tables last-def-wins , plus the nv region-mask sweep , plus the header order -- gcc 995 insns / 38 loops / 49 calls for the whole column , clang splitting the faces out ( census tables 169 insns , the header sort 118 ) with std::stable_sort's merge machinery and its temp-buffer allocation on both compilers ( the O ( H log H ) discipline the retired exchange sort could not spell ) . the verdict : good -- the site sweep is a straight linear walk at the stated O ( sites + vars ) , the three row-size re-reads cost a few loads in-banner , and the sort's alloc is the honest price of the guaranteed tie order .

**struct census_t** (line 70): def_site/def_block/const_mask/const_value flat tables.

#### `calculate_census_tables(block_sites, def_of_site, const_of_site, value_of_site, n_vars)` -- line 77
- summary: one sweep over the block-ordered site stream; LAST def wins (single-def discipline); the const discipline is the client's per-site predicate row.
- complexity: O(total sites + n_vars) (derived; banner: "ONE pass").
- strengths: junk def ids (>= n_vars) skipped; short client rows bounds-checked per stream (def_of_site/const_of_site/value_of_site sizes); pure flat tables out; the fuzz plan (s70 differential) is named.
- weaknesses: three row sizes re-read inside the hot site loop instead of hoisted; const_value is written for non-const defs too (harmless but the mask must gate reads).
- style: canon (near-miss only on requires-clauses for the row faces).

#### `calculate_defs_in_region_mask(C, in_region)` -- line 109
- summary: nv sweep: var is region-defined iff def_block != none_v and its block carries the region mask.
- complexity: O(nv) (derived; banner: "one sweep").
- strengths: none_v rows skipped; in_region bounds-checked; pure char mask.
- weaknesses: none of substance.
- style: canon.

#### `calculate_innermost_first_headers(inner, nest)` -- line 132
- summary: collects headers (inner[h] == h) then sorts deepest-first with a hand-rolled exchange sort (swap headers[i]/headers[j] on strictly-greater depth).
- complexity: O(H^2) comparisons/swaps (derived).
- strengths: trivial contract; junk headers (out of nest range) never swap.
- weaknesses: O(H^2) where a sort on (depth desc, id asc) is O(H log H); the banner's stability claim -- "stable for equal depths... ids ascend within a depth" -- is FALSE: exchange sort's non-adjacent swaps reorder equal-depth headers (counterexample: ids [a,b,c,d] with depths [1,3,1,2] yields [b,d,c,a], flipping equal-depth a/c). The output is deterministic, but it is NOT the documented order.
- style: partial -- right shape (version_v, flat out), hand-rolled quadratic sort with a wrong determinism note.

- resolved: -- the exchange sort is RETIRED : the stable ( depth desc , id asc ) sort at O(H log H) delivers the banner 's promise ; s70c 's oracle is re-strengthened from permutation+monotone to the exact contract order and carries the retired sort 's counterexample class ( nest = [1,2,1,9] ) pinned.
### opt/cfg.hpp -- origin: fix
CFG splice pairing (matching-only single-succ absorption) + the region elbow-leak scan; the old reachability flood was already deleted in favor of search.hpp's BFS. THE CSR RE-FACE: both relations arrive as the lib's own `basic_forest_t` rows now -- the kernel's mutated pred copy is ONE flat edges buffer over the forest's own nodes_index (one allocation, the rekey rewrites the slots in place through the [begin, next-begin) windows; the last row's end is the edges count, the BEGIN-only discipline).

**codegen ( gcc-14 -O3 + clang-19 -O3 , the g8a_analysis harness ) :** the greedy pairing sweep over the succ rows with the ONE flat mutated pred copy -- gcc 948 insns / 105 jcc / 28 loops ( the rekey row-window rewrite partially vectorized , 20 vec ) , clang wrapper 454 insns + the splice body 232 insns / 32 jcc separate ; the escape twin is a linear args walk with the early return . the pairing test is the branchy corner ( the per-block four-guard test owns the 105 jcc ) but every loop bound is a row size . the verdict : good -- the one-pass discipline holds in the machine code ( one allocation for the mutated copy , visible as a single new / delete pair ) , and the jcc density is the matching discipline's own cost .

**struct splice_plan_t** (line 58): absorbed_of/merges_of flat tables.

#### `calculate_splice_plan<version_v>(succs_of_node, preds_of_node, entry, has_phi)` -- line 61
- summary: greedy ascending sweep: b absorbs its sole successor s when s is not b/entry/paired, entered only from b (on the kernel's own flat mutated copy), and phi-free; the pred slots of s's successors are rekeyed s -> b as the sweep goes so later "entered only from b'" checks see the rekeyed rows.
- complexity: O(nb + total preds) time -- best = typical = worst ( one sweep + the flat copy , both linear , no rescans ) ; memory O(total preds) for the one flat mutated copy ( the client 's rows are never touched ) .
- strengths: the rekey-as-you-go trick is what makes one-pass greedy correct; the mutated copy is ONE exact allocation in the lib's own CSR shape (not a per-node little-vector family); matching-only scope stated; dead blocks and junk successors skipped; the plan is pure data with the IR rebuild/phi rekeys explicitly left derivable.
- weaknesses: the by-value copy is inherent to the mutating sweep (the banner owns it); `region_uses_escape` still drops the version parameter.
- style: canon -- version_v, MJZ_CX_FN/noexcept/junk tolerance/pure plan, the CSR row inputs.
- verified: s80e ( the aaf57dd coverage round : the naive little-vector replay , the same pairing rules )

#### `region_uses_escape(def_site_of_var, args_of_site, lo, hi)` -- line 118
- summary: does any site outside [lo,hi) read a var defined inside it? Single order-free scan, boolean OR, early return.
- complexity: O(total args) -- best = typical = worst ( the early return only helps ; no allocations anywhere ) .
- strengths: zero allocation; junk operands (v >= n_vars) skipped; none_v defs invisible; the elbow-leak scan stated once for any IR.
- weaknesses: no version_v; scans all site rows with no def-range pruning (fine at this size).
- style: partial -- everything but the version parameter.

### opt/cse.hpp -- origin: fix
Dominator-scoped memo CSE plus the local-fold round driver. Verdict: the scoped-memo core is the best kernel in this set; the fixpoint-rounds twin is a duplicate of fix_ns with a contradictory banner.

**codegen ( gcc-14 -O3 + clang-19 -O3 , the g8a_analysis harness ) :** both compilers keep the memo engine a separate body -- gcc 5346b / 1067 insns / 35 loops / 223 vector insns ( the per-miss arg-row copies into the entries' heap vectors sse'd ) , clang 2099b / 497 insns / 16 loops , the wrappers carrying the forest build + the fixpoint-rounds face ( 190 insns on gcc , fully inlined ) . the per-miss push_back is the call density ( 19 / 21 calls inside the engines -- operator new for ent_t::args ) , the dfs frame stack is the hand-rolled ( block , cursor , mark ) walk the catalog notes , and the linear memo scan is the per-site inner loop over the live table ( the " tables stay tiny " hedge ) . the verdict : good-enough -- the watermark / truncate discipline compiles to tight loops and the stated O ( S x T x A ) worst is the loop shape ; the per-entry allocation is the generic-ness price of the vector-owned arg rows the catalog already flags .

**struct cse_query_t** (line 59): key_a/key_b/val/eligible policy row. **struct cse_hit_t** (line 65): found/val/site -- NOW with the defaulted `operator==` ( the TUI round 's vendomat user hit the gap : `no match for 'operator==' ( operand types are 'const cse_hit_t' and 'const cse_hit_t' )` -- every hit comparison had been hand-rolled fieldwise ; the defaulted member keeps the aggregate ) .

#### `calculate_dominator_scoped_memo_hits(dominator_tree, sites_of_block, key_args_of_site, queries_of_site)` -- line 72
- summary: iterative DFS over the dominator forest (`dominator_tree.range()` -- the basic_forest_t CSR face from graph/csr.hpp): entering a block scans its sites, leaving truncates the memo to the entry watermark (`table.resize(mark)`); per eligible site a first-match linear scan on (key_a, key_b, args row); a miss pushes a new entry; output is site-indexed so the walk order never leaks.
- complexity: O(S x T x A) worst (S sites, T live entries along the dom path, A args per key) (derived; banner hedges: "tables stay tiny"); O(T) table + DFS stack.
- strengths: the mark/truncate scoped memo is exactly the right dominator-visibility discipline; site-indexed output so unreached/junk blocks read as quiet misses; junk site ids skipped; the THEORY banner is honest (purity makes the redirect exact; DSE explicitly out of scope); reuses the dom.hpp forest face rather than restating dominators.
- weaknesses: every MISS copies the key's arg row into a fresh heap vector (`ent_t::args`) although the args already live in client storage (`key_args_of_site`); the DFS stack (frame_t{b, child_idx, mark}) is hand-rolled where the family owns forest-walk kernels; the linear memo scan is fine while tiny and silently quadratic when not -- no client escape hatch (hash/equality policy).
- style: partial -- strong CSR/version_v/noexcept/junk discipline; per-entry allocation and a restated tree walk sit off the reuse canon.

#### `calculate_fixpoint_rounds<version_v>(step_fn, max_rounds)` -- line 174
- summary: THE ONE DRIVER RIDDEN: fix_ns::run_fixpoint owns the loop body (the rounds that CHANGED something, the terminating quiet round excluded -- one count definition in-tree now); this face is the cse spelling of it, returning R.rounds.
- complexity: O(rounds x client step) (derived).
- strengths: the banner now states the delivered count discipline (the quiet first round answers zero) and names the owning driver; the s66 round-count pin stands unchanged (the value is identical).
- weaknesses: the weaker result (uintlen_t, no sweeps/changed_any) is the cse callers' own choice -- the fix face carries the full record.
- style: canon (the thin-face ride).

### opt/divcert.hpp -- origin: fix
The Granlund-Montgomery magic-number exactness certificate split out of the minijzc lowering pass. Verdict: clean, pure, canon-shaped; one junk-tolerance gap at the raw face.

**codegen ( gcc-14 -O3 + clang-19 -O3 , the g8a_analysis harness ) :** the certificate compiles small and call-free -- check_exactness is a 466b / 139-insn body on gcc and 456b / 134 on clang ( check_candidate's gate folds into the wrapper's guard chain ) , the 128-bit products riding mulx on gcc . the M' = ( 2^63 + 1 ) / D division is the u128 class's own SOFTWARE long division -- a lzcnt-seeded shift-subtract restore loop , no idiv and no __udivti3 anywhere -- so one call is two multiplies + the ~64-step division loop + compare chains . the verdict : good-enough -- o ( 1 ) per call as claimed and the mulhi window's bounds are compile-time constants both ways , but the software division is a real ~10x over a hardware 128/64 path : the constexpr-portable u128's own price , honest generic-ness , not a codegen miss .

#### `check_exactness(m, s, D)` -- line 61
- summary: 128-bit certificate: eps = m*D - 2^s must be >= 0 and M' * eps < m with M' = (2^63+1)/D; D == 0 -> false.
- complexity: O(1) (derived; the banner argues every term fits 128 bits: m < 2^64, D < 2^63, s <= 127).
- strengths: pure, allocation-free; version_v feeds uintN_t<version_v,128>; the bound argument and the lowering/certificate split are documented in-banner.
- weaknesses: no guard on s >= 128 -- `u128(1) << s` is UB for junk s at this public raw face (check_candidate gates it, but the family contract tolerates junk at every face).
- style: canon (one junk-tolerance gap).
- resolved: -- the s >= 128 rejection landed ( `if ( s >= 128 ) return false ;` -- no certificate over an overflowing shift ) ; the D >= 2^63 rejection stays open on the checklist .
- verified: s79e ( the aaf57dd coverage round : every certified ( m , s , D ) verified by the sampled boundary dividends ( the multiples +-1 ) in u128 math )

#### `check_candidate(m, s, D)` -- line 86
- summary: emission gate: m != 0, 64 <= s <= 127 (the mulhi discipline), then the exactness certificate; powers of two / tiny divisors stay caller paths.
- complexity: O(1).
- strengths: gates exactly what the raw face does not; scope explicitly left to the caller in-banner.
- weaknesses: none material.
- style: canon.

### opt/dse.hpp -- origin: fix
In-window dead-store kill table: per-block live (group,key) entries with a read flag; the soundness core (window breaks) is pushed entirely to client policy. Verdict: correct and allocation-lean, with the same unstated linear-scan hedge as cse and one junk-kind fall-through.

**codegen ( gcc-14 -O3 + clang-19 -O3 , the g8a_analysis harness ) :** the event sweep with the per-event linear ( group , key ) scan over the live window -- gcc keeps calculate_dead_stores a separate 1739b body ( 398 insns / 18 loops / 50 jcc / 41 vec : the table compaction and the row walks sse'd ) , clang a 1221b / 310-insn twin , both wrappers thin hash loops . the two rules are compare pairs over the entry cells , the break a capacity-keeping clear . the verdict : good-enough -- the window table stays register / cache resident at real sizes , the stated O ( events x live-table ) worst is exactly the loop shape , the junk-kind fall-through the catalog flags is a fall-through branch in the machine code too , and the reused scratch means one grow-then-free per call , nothing per row .

**struct dse_event_t** (line 78): kind/group/key/val. **struct dse_dead_t** (line 87): site/rule. Constants dse_store_v/dse_load_v/dse_break_v (84-86), dse_overwrite_v/dse_same_v (91-92).

#### `calculate_dead_stores(events_of_block)` -- line 95
- summary: sweeps rows in program order with a global event ordinal; break clears the table; load sets read; same-value store -> the new store dies (rule same, survivor stands); different-value store over an unread remembered one -> the remembered store dies (rule overwrite) and the entry is replaced.
- complexity: O(total events x live-table size) worst (derived -- the per-event linear (group,key) scan mirrors cse's linear memo); O(live table) reused scratch (clear() keeps capacity).
- strengths: the two rules are checked in a fixed order so a pair fires exactly once; the survivor-stands detail keeps kill chains alive (documented); table vector reused across rows/breaks -- no per-row allocation; the rules/order contract is written out in full.
- weaknesses: linear scan per event over the live window -- the "tables stay tiny" hedge is not even stated here; a junk kind (not 0/1/2) silently falls through to the STORE branch (no default-ignore -- junk-tolerance gap); group and key compared as two separate uintlen_t fields per entry per event.
- style: partial -- version_v/MJZ_CX_FN/noexcept/pure table out; linear scan + kind fall-through.

### opt/edge.hpp -- origin: fix
Per-edge state query over the solved interval domain (the jthread shape test stated once). Verdict: correct aliased-face handling; the state shape diverges from ai.hpp's.

**codegen ( gcc-14 -O3 + clang-19 -O3 , the g8a_analysis harness ) :** the copy sweep + the refine callback -- gcc 330 insns / 17 jcc / 84 vec insns ( the three-array member copies sse'd ) , clang 565 insns / 125 vec , the aliased-face identity test a pointer compare both ways and the callback fully inlined on both compilers . the assign-then-overwrite double pass the catalog flags is visible as TWO store sweeps per array -- neither compiler fuses it . the verdict : good-enough -- o ( nv ) as stated , the double store pass is the small real codegen miss the banner already owns , and the readable-mask twin is a one-scan branch-light table build .

**struct edge_state_t** (line 66): three parallel vectors lo/hi/bot -- SoA, where ai_result_t stores AoS iv_t rows; two shapes for the same domain in one family.

#### `calculate_edge_state(out, exit_st, nv, refine_fn)` -- line 80
- summary: out = refine(exit_state(a), edge fact): if out IS exit_st (aliased face) the callback refines in place with no copy sweep; otherwise out is member-wise copied from exit_st (missing ids default INT64_MIN/INT64_MAX, bot 0) and refine_fn edits in place.
- complexity: O(nv) (derived).
- strengths: the aliased-face check is documented and load-bearing (an assign-first sweep would wipe the state before the walk reads it back); out is client storage -- no per-call allocation; short rows default soundly to TOP boxes.
- weaknesses: SoA shape divergence from ai_result_t's iv_t rows; `assign(nv, 0)` then overwrite-every-element does two passes per array; each edge_state_t instance owns three heap vectors; banner calls the callback eligible_fn while the parameter is extra_fn (doc/signature drift).
- style: partial -- version_v/MJZ_CX_FN/noexcept/client-storage out; shape divergence + no requires-clause for Refine_fn.

#### `calculate_edge_readable(nv, def_site, window_lo, window_hi, extra_fn)` -- line 116
- summary: per-id mask: no def or defined outside [lo,hi) -> edge-readable (exit state IS the edge state); window-local ids ask the client predicate.
- complexity: O(nv + client predicate) (derived).
- strengths: turns the pass's v1 bail into a pure query (in-banner); short def_site rows read as none_v; pure mask out.
- weaknesses: none material.
- style: canon.

### opt/equi.hpp -- origin: fix
One class-refinement round for identical-code folding. Verdict: canon -- the RE-FACED round ( version_v , spans , the stable-sort O(n log n) with rep-of-first-equal semantics ) retired the off-canon set ( the quadratic core , the pointer-to-container input , the missing junk guards ) .

**codegen ( gcc-14 -O3 + clang-19 -O3 , the g8a_analysis harness ) :** the re-faced round is the stable sort + the run-head sweep -- gcc 594 insns / 25 calls in the wrapper ( the calls are the whole libstdc++ merge machinery : __inplace_stable_sort / __merge_sort_with_buffer / __merge_adaptive + the temp-buffer new / delete ) , clang keeps refine_by_keys a separate 1386b body ( 354 insns / 57 jcc / 11 calls ) over the same std:: machinery . the rep-of-first-equal run walk is a tight two-cursor loop , the changed pass one linear compare . the verdict : good -- the O ( n log n ) discipline is what the disassembly spells ( merge-sort calls , not the retired quadratic pairwise scan ) , and the alloc set is std::stable_sort's own price , not the kernel's .

#### `refine_by_keys(keys, cand, rep)` -- line 44
- summary ( RE-STATED over the re-faced engine -- the twinmenu user found this entry still describing the retired pairwise core ) : every candidate f joins the class of the FIRST candidate with an equal key -- ONE stable sort of the candidates by ( key , id ) , the run heads are the rep-of-first-equal classes ; nrep built fresh , rep updated in place , changed returned ; the caller re-serializes with the CURRENT representatives and repeats to the fixpoint / round cap ( the fold protocol ) .
- complexity: O ( n log n ) per round ( the stable sort ; n = rep.size ( ) ) , down from the retired pairwise O ( n ^ 2 x K ) .
- strengths: rep-of-first-equal is deterministic ( the stable sort keeps id order inside equal-key runs ) ; rep mutated in place ( client storage ) ; ` keys ` is ` std::span <const uint64_t> ` covering [ 0 , n ) .
- weaknesses: the keys-cover - [ 0 , n ) precondition is banner-prose only ( a short keys row is plain UB , no runtime guard ) ; `refine_by_keys` misses the calculate_*/make_*/run_* verb canon ; the round-driving protocol is one dense sentence with no worked example ( the twinmenu user 's 20-minute decode ) .
- style: canon ( the re-face : version_v first , spans , the O ( n log n ) stable-sort grouping ) .

- resolved: -- RE-FACED : version_v first , `std::span<const uint64_t> keys` covering [0,n) , the stable-sort grouping ( one sort of the candidates by (key,id) , the run heads are the rep-of-first-equal classes ) at O(n log n) ; the changed flag keeps the retired engine 's exact candidate-only comparison. fuzzed by s71b against the retired pairwise engine kept in the test as the reference , plus the idempotence face.
### opt/escape.hpp -- origin: fix
Copy-alias closure + positional escape scan (the stack-array analysis, stated client-agnostic). Verdict: sound and fail-closed -- and since now the closure IS the BFS its banner says it equals ( the rescan fixpoint retired , the todo 's own ask delivered ).

**codegen ( gcc-14 -O3 + clang-19 -O3 , the g8b_flow harness ) :** the closure is the flow column's heaviest body -- gcc 8631b / 1749 insns / 93 loops / 55 calls ( the named-edge builder + the lib BFS + the level / order / entries / mask rows ) , clang 5383b / 1272 insns / 38 loops with the SAME 55 calls ( the five-allocation price the banner owns , compiler-independent ) ; the positional scan twin inlines everywhere as a flat args walk with the fail-closed default branch . the BFS ride means the inner loops are the lib's own queue discipline -- linear , predictable bounds , all id / table math , no vectorization worth having . the verdict : good-enough -- the o ( V + C ) claim holds in the loop shapes and the allocation churn ( new / delete pairs dominate the 55 calls on both ) is the complexity-for-allocation trade the round chose , an honest generic-ness price .

#### `calculate_copy_closure<version_v>(copy_src, copy_dst, seeds, n_vars)` -- line 65 ( the BFS face )
- summary: THE COPY GRAPH AS A CSR , THE CLOSURE AS A BFS : the named-edge face builds the copy graph ( the edge ids ARE the copy ordinals , ` { i , src , dst } ` , junk endpoints dropped at the keep face ) , the seeds mark the mask and enter the graph 's node space ( a seed untouched by any copy stays a member ) , and search.hpp 's own `calculate_breadth_first_levels_no_parent` collects the least fixpoint -- level != 0 IS the closure , mapped back through `get_var_of`.
- complexity: O ( V + C ) time ( the named-edge sort pays C log C , the BFS linear ) , O ( V + C ) extra -- down from O ( rounds x C ) , worst O ( C^2 ) on the reverse-ordered chain ( the rescan fixpoint 's honest cost , now the DIFFERENTIAL ORACLE in the s73a round ).
- strengths: the banner 's own order-independence sentence is now the implementation ( the BFS face ) ; the named-edge builder is 's id-canonical face doing real work ; junk endpoints / junk seeds skipped per the old contract ; version_v joined the signature.
- weaknesses: five allocations where the rescan paid one ( graph + level + order + entries + mask -- the complexity-for-allocation trade the round chose , honest for the chain worst case ) ; copy_dst still indexed without a row-length check ( parallel-row trust , off the family 's bounds-check habit ).
- style: canon ( the BFS face , the named-edge ride )
- verified: the s73a round -- differential vs the rescan fixpoint verbatim ( the replaced engine as the oracle ) , the chain worst case , the degenerates ( no copies / seed-only / junk-only ).
- resolved: the todo ( build the adjacency once , run the lib 's BFS , add version_v ) -- delivered ; the parallel-row bounds check stands open.

#### `scan_position_escapes(args_of_site, arg_safe_of_site, alias)` -- line 106
- summary: any closure member at an UNSAFE argument position of any site? Single pass, early return; a missing safe flag counts as unsafe (fail closed).
- complexity: O(total args) (derived).
- strengths: fail-closed default is the right escape-analysis posture and is documented in-banner; positional bounds checked against the safe row; a missing safe ROW is all-unsafe (the same fail-closed posture at the row level); junk operands invisible; zero allocation.
- weaknesses: no version_v; nothing else material.
- style: partial (version_v only).

### opt/fix.hpp -- origin: fix
The bounded-round monotone fixpoint driver family (one- and two-callback faces). Verdict: the canonical statement of the round discipline; its existence is what makes cse.hpp's twin a duplication.

**codegen ( gcc-14 -O3 + clang-19 -O3 , the g8b_flow harness ) :** the driver is a counted loop plus the step call -- 338b / 96 insns / 7 jcc on gcc , 337b / 90 insns / 12 jcc on clang , both drivers fully inlined into the 128-rep harness wrapper , the step / rebuild lambdas straight-line code , zero calls at -O3 . nothing allocates , nothing branches but the quiet test and the cap . the verdict : good -- the theoretical best ( the loop body IS the client's step ) , the only observable codegen being the count discipline's compares .

**struct fix_result_t** (line 58): rounds (changed rounds) / sweeps (every round run, quiet one included) / changed_any.

#### `run_fixpoint(step_fn, max_rounds)` -- line 65
- summary: repeats step_fn(r) -> changed until a quiet round or the cap; counts pinned: rounds counts only changed rounds, sweeps counts every round including the terminating quiet one.
- complexity: O(rounds x client step) (derived; banner: monotone descent bounds rounds by the fact count).
- strengths: the driver owns only the loop -- rebuild, sweep order, and cap are parameters (the std::sort-comparator rule); count discipline pinned in prose AND code (the quiet round is excluded from rounds -- unambiguous here); the result struct separates the two observables the pipeline reports.
- weaknesses: Step_fn has no requires-clause (`{ fn(uintlen_t) } -> bool` noexcept); cse.hpp's calculate_fixpoint_rounds duplicates this with divergent banner wording (see cse entry).
- style: canon (requires-clause gap only).

#### `run_fixpoint_rebuild(rebuild_fn, step_fn, max_rounds)` -- line 89
- summary: the two-callback round shape: rebuild_fn(r) re-collects the client's seed table before every step_fn(r); same pinned counts.
- complexity: O(rounds x (rebuild + step)) (derived).
- strengths: states the fold's rebuild-before-step pattern once; same count discipline as run_fixpoint.
- weaknesses: expressible as run_fixpoint with a composed (rebuild+step) callback -- a thin redundancy; no requires-clauses.
- style: canon (thin).

### opt/hoist.hpp -- origin: fix
LICM as pure data: the plan kernel (sites + const-dup rows) plus the round driver layered over the invariant test. THE CSR RE-FACE: the block->sites and site->args relations arrive as the lib's own `basic_forest_t` rows (the same face the scan family and the census speak), and the plan's dup rows are a CSR too -- one nodes_index + one edges array built by the count-prefix-fill (BEGIN-only, the trailing total pops back), not a per-site little-vector family.

**codegen ( gcc-14 -O3 + clang-19 -O3 , the g8b_flow harness ) :** gcc keeps calculate_hoist_plan a separate 3475b body ( 811 insns / 25 loops / 26 calls : the per-site operand walks + the count-prefix-fill dup pack , 68 vec ) with the wrapper carrying the round driver ( 1246 insns , the build / apply lambdas inlined into the round loop ) ; clang splits the same way ( plan 2481b / 585 insns / 17 loops ) . the invariant test's dominance bracket is two compares per operand ( the superset-interval factory inlines to register math -- no calls ) , and the dup pack is the fill's two sweeps + one fill row exactly as the banner spells . the verdict : good -- one scan per round at the stated o ( sites-in-loop x args ) , the eleven-parameter face costs nothing in codegen ( everything inlines ) , and the calls are the plan's own output allocations .

**struct hoist_plan_t** (line 76): sites as (block, site) pairs in scan order + dup_args as a `traversal_result_t` (dup row i = planned site i). **struct hoist_result_t**: rounds/hoists.

#### `calculate_hoist_plan<version_v>(loop_row, header, preheader, in_loop, def_block_of_var, const_mask, dom_begin, dom_end, sites_of_block, args_of_site, eligible)` -- line 82
- summary: one round's plan: header first, then loop-row members (the duplicate header skipped so its sites are not planned twice); a site is planned when eligible and every operand is invariant (none / const / defined outside the loop by a def DOMINATING the preheader -- the O(1) interval bracket test); const operands defined INSIDE the loop go on the const-dup row (the preheader clone), packed flat-first then count-prefix-filled.
- complexity: O(sites-in-loop x avg args) time -- best = typical = worst ( one scan , no rescans ) ; memory O(planned dups) for the flat stream + the ONE CSR pack ( the old face allocated one heap vector per planned site -- amortized away entirely , not merely amortized ) .
- strengths: the batch-is-the-fixpoint argument (invariant monotonicity) stated and sound; the header-duplicate guard documents the exact failure it prevents; junk blocks skipped; the dup pack is one exact allocation, rows duplicate-free by construction (dups ride the success only -- a failed site owns no row); the CSR row inputs match the whole opt family's face.
- weaknesses: ELEVEN positional parameters (three consecutive uintlen_t-ish tables are easy to transpose); `eligible[s]` is not bounds-checked -- a junk site id in the sites rows is UB (the family's junk-row contract gap, unchanged).
- style: canon -- version_v, the typed forest rows, MJZ_CX_FN/noexcept, the CSR output discipline.

#### `run_hoist_rounds<version_v>(loop_row, header, preheader, in_loop, build_fn, apply_fn, max_rounds, dom_begin, dom_end, sites_of_block, args_of_site, eligible)` -- line 191
- summary: the pass driver: each round build_fn() returns (def_block_of_var, const_mask) from one scan, the plan is computed over them (reading the CSR rows through its const refs AFTER build_fn ran -- the mutation is the refresh channel), an empty plan is the quiet break, apply_fn(P) commits, counts mirror the fixpoint discipline.
- complexity: O(rounds x (build + plan)) time -- typical = worst ( the cap bounds the pathological shapes the monotone closure would otherwise stretch ) ; best O(build + plan) of ONE quiet round ; memory the plan per round ( freed between rounds ) .
- strengths: clean layering over calculate_hoist_plan; quiet-empty-plan exit; the structured-binding build contract packs both tables into one scan; the CSR rows make the client's per-round rescan a re-pack, not a rebuild of a vector-of-vectors.
- weaknesses: TWELVE parameters; Build_fn's pair-return contract is prose only.
- style: partial -- version_v/callbacks/count discipline fine; parameter mega-list, no requires-clauses.

## group 9 -- the opt family part 2 ( interval / inv / ipa / layout / liveness / linform / mark / mem / region / ren / route / sccp / semicolor / shape / split / structure / vn )

### opt/interval.hpp -- origin: fix
Interval lattice for range analysis (iv_ns), split from the abstract-interpretation driver per the "sccp precedent" (lattice vs policy). Pure, correct, tiny value-math; the wart is that the banner documents `ai_ns::solve_forward` (entry_top/refine_edge/phi_join/transfer callbacks, lines 42-56) that does NOT live in this file (the driver is ai.hpp, included via alllib.hpp) -- the banner/file split is confusing. Helpers are MJZ_CX_FN/noexcept but carry no `version_t` (defensible for pure int64 math, though the family banner in opt/base.hpp promises version_t-templated entry points).

**codegen ( gcc-14 -O3 + clang-19 -O3 , the g8b_flow harness ) :** the pure value ops -- 708b / 196 insns / 26 jcc / zero calls on gcc and 508b / 132 insns / 10 jcc on clang for the 8192-rep value-math loop , the hull core branch-free both ways ( the min / max spells land as cmov : 5 on gcc , 6 on clang ) with the bot short-circuits as early compares . the narrowing meet is the same cmov pattern behind the non-empty guard , the three trap predicates two compares each . the verdict : good -- the theoretical best ( o ( 1 ) register-resident value ops , the loop only exists because the harness repeats them ) ; nothing measurable to improve .

**struct iv_t**: lo/hi int64 bounds + `bot` empty flag (line 58).
#### `iv_equal(a, b)` -- line 62
- summary: three-field structural equality of two intervals.
- complexity: O(1) time, O(1) space (derived).
- strengths: bot compared first, cheap.
- weaknesses: none (trivial by design).
- style: canon -- MJZ_CX_FN noexcept value op; no version_v needed here.
- verified: s79a ( the aaf57dd coverage round : the brute field twin )
#### `iv_join(a, b)` -- line 65
- summary: the hull (lattice join); bot is identity.
- complexity: O(1) (derived).
- strengths: branch-free min/max core; bot handled exactly as the Cousot identity.
- weaknesses: none.
- style: canon.
- verified: s79a ( the aaf57dd coverage round : the brute hull twin , bot the identity )
#### `iv_narrow(old, st)` -- line 75
- summary: narrowing meet in place: intersect bounds, keep only when non-empty; bot operands are skipped (unreachable, not contradiction) -- documented deviation from a pure meet.
- complexity: O(1) (derived).
- strengths: in-place, the bot-skip rule is stated and deliberate (matches the historical compiler).
- weaknesses: silent no-op on contradiction (lo > hi keeps `old`) is correct for narrowing but undocumented in the signature -- only in comments.
- style: canon.
- verified: s79a ( the aaf57dd coverage round : the brute meet twin , the bot-skip rule )
#### `iv_excludes_zero(i)` -- line 85
- summary: trap-safety predicate: divisor cannot be 0 (bot counts as safe).
- complexity: O(1) (derived).
- style: canon. todo: none.
- verified: s79a ( the brute membership twins )
#### `iv_excludes_minus1(i)` -- line 88
- summary: divisor cannot be -1 (the INT64_MIN/-1 trap).
- complexity: O(1) (derived).
- style: canon. todo: none.
#### `iv_excludes_min(i)` -- line 91
- summary: dividend cannot be INT64_MIN (the /-1 and %-1 traps).
- complexity: O(1) (derived).
- style: canon. todo: none.

### opt/inv.hpp -- origin: fix
Loop-invariant selection: finds the FIRST hoistable site (header first, then the member row) under an eligibility mask + operand-invariance via dominance intervals. THE CSR RE-FACE: the block->sites and site->args relations arrive as the lib's own `basic_forest_t` rows (the same face calculate_hoist_plan speaks -- one row shape across the whole LICM family).

**codegen ( gcc-14 -O3 + clang-19 -O3 , the g8b_flow harness ) :** the header-first scan over the forest rows with the invariant test per operand -- gcc inlines the whole column into the wrapper ( 1272 insns / 43 loops / 133 vec : the operand walks and the dominance bracket register-math , 44 calls for the table / forest builds ) while clang keeps calculate_first_invariant_site a separate 941b / 255-insn body with ZERO calls ( the entire kernel is leaf code ) . the `ok &=` no-short-circuit the catalog flags compiles branchless on clang and to one predictable branch on gcc -- harmless as stated . the verdict : good -- one scan , no rescan , the o ( 1 ) interval test two compares , find_unique_outside_pred a five-insn row sweep inlined both ways .

#### `find_unique_outside_pred(preds_of_header, in_loop)` -- line 53
- summary: sweep the header's pred row; returns {last outside pred, outside count} for the "exactly one preheader" test (which stays client-side).
- complexity: O(|pred_row|) time -- best = typical = worst ; O(1) space .
- strengths: count+candidate in one pass; a short in_loop mask reads past its end as OUTSIDE (the family's short-mask convention); junk-free contract (row is caller's).
- weaknesses: LAST outside pred wins silently (matches shape.hpp's stated discipline but is not restated here); no version_t.
- style: canon (value-level helper).
- verified: s80f ( the aaf57dd coverage round : the brute last-outside + count )
#### `calculate_first_invariant_site<version_v>(loop_row, header, preheader, in_loop, def_block_of_var, const_mask, dom_begin, dom_end, sites_of_block, args_of_site, eligible)` -- line 63
- summary: scan header then member-row blocks; a site is hoistable when eligible and every operand is absent / const / defined outside the loop AND dominating the preheader (O(1) interval test). Returns {block, site} or {none_v, none_v}.
- complexity: O(Sigma |sites rows in loop| x (1 + avg |args|) + |loop_row|) time -- best = typical = worst ( one scan , no rescan ) ; O(1) extra space ( the dominance test is the begin/end interval compare ) .
- strengths: version_v first param, MJZ_CX_FN noexcept; junk-tolerant (n_blocks/n_vars bounds checks, none_v handling); the typed forest rows match the hoist plan's own face; the "header first" scan order is stated and load-bearing (unswitch enabler).
- weaknesses: `ok &= invariant(...)` does not short-circuit (harmless but wasteful); the `bi <= row_len` loop with the `bi == 0 ? header` special case is an off-by-one-looking idiom that needs its comment (it has one, barely).
- style: canon.

### opt/ipa.hpp -- origin: fix
Interprocedural liveness of params (dead-argument analysis) + the shared call-site census for the three IPA passes. THE CSR RE-FACE: the census's per-callee rows are `traversal_result_t` CSRs now (nodes_index + edges, BEGIN-only), built by the count-prefix-fill the banner always claimed -- the per-callee little-vector families are gone.

**codegen ( gcc-14 -O3 + clang-19 -O3 , the g8b_flow harness ) :** both compilers keep calculate_live_params a separate body ( gcc 1891b / 504 insns / 25 loops / 80 jcc / 18 calls , clang 2782b / 704 insns / 29 loops ) -- the two-pass caller-row build plus the worklist drain , the census twin riding the gcc wrapper ( the whole column 1154 insns ) and split out on clang ( 2886b / 701 insns / 62 vec : the triple copies and the two count-prefix-fills partially sse'd ) . the drain's pop / scan / wake loop is linear -- no whole-space sweep survives in the machine code ( the round-robin is gone in codegen too ) . the verdict : good -- the flip-event shape the complexity banner states IS the loop structure , the calls are the row / ring allocations , and the one wart is alive's nested vector<vector<char>> face paying an indirection per param read ( the client's own , kept by ruling ) .

**struct soft_edge_t**: forwarded (fn, argument) pair.
**struct ipa_census_t**: sites as (caller,site,callee) triples + sites_of/callers_of as CSR rows (one allocation each, census order preserved inside the rows).
#### `calculate_live_params<version_v>(eligible, softs, alive&)` -- line 56
- summary: least fixpoint: alive[g][p] grows through soft edges (g's param p forwarded to h's q is alive once h's q is alive or h is a non-candidate). THE WORKLIST DRIVER: the reverse caller rows (flat, built count-then-fill, the last-caller row deduping g per callee in both walks) plus dedup_worklist_t over the fn ids; every eligible fn is seeded once, a scan that flips any param re-queues its callers.
- complexity: time O(Sigma |softs| + n) to build + O(flip-events x |callers|) to converge -- TYPICAL barely above the build ( each fn flips few times ) , WORST the pathological re-queue chain ( still bounded : an alive param is never rescanned ) , BEST ( nothing flips ) the build alone ; memory 4 flat scratch rows linear in the softs -- the honest price of the sweep removal .
- strengths: alive stays the ever-marked face; client-owned alive storage; version_v; the junk-q rule and the non-candidate hard-alive default stated at the fire site; the caller rows are the census's own flat face.
- weaknesses: alive stays vector<vector<char>> (the client's own face -- the kernel cannot flatten client storage without breaking the root-seeding contract; kept by ruling).
- style: canon.
#### `calculate_call_site_census<version_v>(site_rows, n_callees)` -- line 146
- summary: one sweep copying site triples, then the count-prefix-fill packs per-callee site-index rows and the two-pass dedup packs per-callee caller rows (relies on census order = (caller,site) ascending).
- complexity: O(S + C) time -- best = typical = worst ( the counting-sort grouping over dense callee ids ) ; memory O(S + C) in TWO exact allocations ( one CSR per row family ) -- the old face allocated one heap vector per callee , AMORTIZED O(C) allocations that are now exactly two .
- strengths: the dedup-by-back-compare is O(1) and correct given the census order invariant (stated); the rows are the lib's own CSR shape (the consumer reads them through .range()); callee ids out of window dropped uniformly.
- weaknesses: sites triples as std::array<3> re-copied from the client rows (an extra S-sized allocation).
- style: canon -- the counting-sort claim now matches the build.

### opt/layout.hpp -- origin: fix
Reverse postorder + greedy trace-chain layout plan. Both kernels are clean iterative O(V+E) algorithms with good determinism docs, but neither carries `version_t` (family convention), and the RPO hand-rolls a private DFS-stack protocol where search.hpp already owns DFS machinery (calculate_depth_first_intervals).

**codegen ( gcc-14 -O3 + clang-19 -O3 , the g8b_flow harness ) :** the iterative dfs + the trace chains -- gcc keeps calculate_reverse_postorder a separate 2282b body ( 551 insns / 21 loops ) with the chains in the wrapper ( the column 452 insns at the harness level ) , clang splits both ( rpo 928b / 231 insns / 3 loops -- the leaner dfs , chains 1336b / 343 insns / 11 loops ) . the chain growth's per-step row scan is the inner loop with the placed-check guard chain ( 58 jcc on the gcc wrapper ) -- linear per placed block , no early-continue , the codegen note the catalog already owns . the verdict : good-enough -- both kernels are the stated o ( V + E ) iterative walks with row-bounded loops , and the rpo's second allocation ( the post + reversed assign copy ) is the source-level face the catalog already flags .

#### `calculate_reverse_postorder(succs_rows, reach, entry)` -- line 59
- summary: iterative DFS from entry (successors pushed in slot order), postorder emission, reversed = RPO; unreachable/invisible blocks excluded via `reach`.
- complexity: O(V + E) time, O(V) space (stack + seen + post; derived).
- strengths: iterative (no recursion), slot-order tiebreak documented as part of the input contract; junk/none_v holes in rows skipped; empty universe handled.
- weaknesses: private (block, child_idx) frame protocol duplicates search.hpp's DFS -- the lib's calculate_depth_first_intervals already produces the same traversal vocabulary; no version_t; `post` + `rpo` are two allocations where assign(rbegin,rend) forces the copy (std::ranges::reverse_view into one vector, or emit into rpo and reverse in place).
- style: partial -- algorithm canon, no version_v, no kernel reuse.
- verified: s80c ( the aaf57dd coverage round : the recursive postorder twin , slot order )
#### `calculate_trace_layout(succs_rows, reach, score_of_block, rpo)` -- line 98
- summary: walk the RPO; from each unplaced block grow a chain by repeatedly taking the unplaced reachable successor with the smallest score (ties -> earliest slot); output order[] + next[] (none_v at chain ends / unplaced).
- complexity: O(V + E) time (each block placed once, its row scanned once) + O(V) final pass, O(V) extra space (derived).
- strengths: the slot-order + fewest-preds policy is explained end-to-end (the binary-backend false-arm story); strict `<` keeps ties at the earliest slot (determinism); degenerate inputs (empty universe, unreachable-only) bail cleanly; `next` is a flat array -- the right shape.
- weaknesses: no version_t; chain growth is O(row) per step even when every candidate is placed (harmless but the placed-check could early-continue rows); order[]/next[] returned by value in a struct rather than the client-storage face (minor).
- style: partial.
- verified: s80c ( the aaf57dd coverage round : the naive replay twin + the next[] chain invariants )

### opt/liveness.hpp -- origin: fix
Backward block liveness (round-capped sweep) + the register-allocator interference rows. THE CSR RE-FACE: `calculate_interference_rows` RETURNS the lib's own CSR now (one nodes_index + one edges array) -- the consumer's make_basic_forest re-pack died with the shape (the coloring kernel takes the rows directly). The build is one flat pair stream, sort + unique (duplicate-free AND ascending rows), then the count-prefix-fill -- O(E log E), not the old per-insert linear dedup.

**codegen ( gcc-14 -O3 + clang-19 -O3 , the g8b_flow harness ) :** the byte-wise backward sweep + the pair pack -- gcc 1100 insns / 43 loops / 113 vec ( the char-matrix union and copy sweeps lifted into 16-byte xmm ops even though the storage is char-per-var ) , clang 1078 insns / 28 loops / 28 vec staying scalar ; the interference build's sort + unique + count-prefix-fill rides std::sort ( the 44 / 28 muldiv columns are the sort's compare math ) with the one exact allocation the banner claims . the verdict : good-enough -- the round-capped whole-universe sweep is the loop shape the catalog flags ( no worklist in the machine code either ) and the char-per-var matrices defeat full word vectorization ( gcc recovers xmm width on 16-char rows , clang does not try ) -- the client-storage face's own price , the o ( rounds x nb x nv ) bound honest in the code .

**struct block_liveness_t**: live_in/live_out as vector<vector<char>> matrices (the client's own dense face, kept by ruling).
#### `calculate_block_liveness<version_v>(succs_rows, block_sites, args_of_site, def_of_site, skip_site, n_vars, max_rounds)` -- line 67
- summary: live_out(b) = union of succ live_in; backward site scan with def-kill/use-gen; blocks swept in descending order, rounds until no change, capped at max_rounds (runaway guard, not precision).
- complexity: TYPICAL a few rounds past the block-chain depth ( the descending sweep feeds loop tails first ) so O((nb + Sigma |succs|) x n_vars x rounds-typical) ; WORST max_rounds x the full sweep ( the cap -- the sweep itself has no independent bound beyond it ) ; BEST one round on an acyclic chain in descending order . memory O(nb x n_vars) for the matrices ( dense , the client 's face ) .
- strengths: version_v + MJZ_CX_FN noexcept; junk (>= nb) and none_v preds skipped per the founding rule; skip_site invisibility; descending order is argued; change-detected early exit.
- weaknesses: byte-wise inner var loops instead of packed words (the canon's "packed words"); whole-universe rounds instead of a worklist; the max_rounds partial-fixpoint semantics (the banner warns; no flag returned). the sized-range contract rides the signature ( the trailing requires-clause : `succs_rows` answers `.size ( )` ) .
- style: partial -- right signatures, wrong data discipline (the client's own dense storage).
- verified: s80a ( the aaf57dd coverage round : the ascending-order brute fixpoint twin , junk-tolerant inputs )
#### `calculate_interference_rows<version_v>(block_sites, args_of_site, def_of_site, skip_site, liv, n_vars, entry, entry_defs)` -- line 119
- summary: builds the symmetric duplicate-free interference CSR: per def-site, edges to everything live; entry defs conflict with live-in at entry AND pairwise unconditionally (the regalloc founding-bug rule). The rows come out ASCENDING (the sort+unique pack) -- a stronger contract than the old push-order.
- complexity: O(P log P) time for the pair pack (P = interference pairs, both directions -- BOTH the best and typical case ; the old per-insert linear dedup paid O(P x avg degree) , CUBIC on dense graphs as the worst ) + O(defs x n_vars) per-block live scans ( unchanged , the byte-wise liveness face ) + O(D^2) pairwise entry defs ( inherent -- every pair really does conflict ) ; memory O(V + P) : the pair stream + the ONE CSR ( two exact allocations total ) .
- strengths: the entry-defs pairwise rule and the "earlier entry def no longer live-through" subtlety documented (fuzz seed cited); rows symmetric/dup-free/self-loop-free AND ascending by construction; ONE exact allocation, the consumer's re-pack gone; reuses the same backward scan as liveness.
- weaknesses: the per-def live sweep stays O(n_vars) byte-wise; `still` copies the whole live_in row. the sized-range contract rides the signature ( the trailing requires-clause : `entry_defs` answers `.size ( )` ) .
- style: canon (the CSR return, the count-prefix-fill, the sort+unique pack).
- verified: s80a ( the aaf57dd coverage round : the naive set-pair twin + the CSR discipline ( ascending / dedup / symmetric / self-loop-free ) )

### opt/linform.hpp -- origin: fix
Canonical linear forms (Σ coeff*v + K) in wrapping arithmetic, with a callback-driven expansion walk and an emission cost model. The collection algebra is right and the AWZ-canon theory note is good; the expansion walk is RECURSIVE where every other kernel in the family hand-rolls an explicit stack, and callbacks lack requires-clauses.

**codegen ( gcc-14 -O3 + clang-19 -O3 , the g8b_flow harness ) :** the value ops inline into the wrapper ( the whole column 1174 insns / 51 loops on gcc , 799 insns / 23 loops on clang ) but lin_expand keeps its RECURSION on both compilers -- gcc a 1894b body and clang a 170b twin , each with two real self-call sites ( the lhs / rhs recursive invocations ) : the family's one recursive kernel stays recursive in the machine code , stack depth = the client's chain depth , exactly the weakness the catalog states . the wrapping adds / muls fold to imul chains , the cost walk branch-light table math . the verdict : good-enough -- the collection algebra is o ( chain x form ) as claimed and the recursion is the stated generic-ness price ; a hand-rolled stack would remove the call sites , but the codegen honestly mirrors the source .

**struct lin_form_t**: sorted (id, coeff) terms + folded constant (line 64).
**struct lin_absorb_t**: the dissolve answer {lhs, rhs, neg_rhs, holds} (line 128).
#### `lin_term(L, k, v)` -- line 72
- summary: add k*v into L: same-id merge (wrapping add), zero-coefficient term deletion, sorted insertion otherwise.
- complexity: O(|L.t|) per call (linear find + insert shift; "the forms are tiny, the walk is the cost" -- doc).
- strengths: wrapping add spelled as uint64 casts (documented trap-free discipline); canonical sorted order maintained through merge and insert.
- weaknesses: linear find over a sorted range (binary search would keep the same complexity class and be cheaper); vector::erase mid-vector is another shift.
- style: canon (value op).
#### `lin_const(L, k, cv)` -- line 91
- summary: fold k*cv into the constant (wrapping multiply/add).
- complexity: O(1) (derived). style: canon. todo: none.
#### `lin_scale(L, k)` -- line 96
- summary: scale the whole form by k (k==0 clears); wrapping per-term.
- complexity: O(|L.t|) (derived).
- strengths: k==0 fast path clears terms AND constant (an empty form is the zero form).
- weaknesses: none material.
- style: canon. todo: none.
- verified: s79b ( the aaf57dd coverage round : the termwise wraparound twin )
#### `lin_equal(a, b)` -- line 110
- summary: canonical-shape equality: same constant, same sorted term list.
- complexity: O(|a.t|) (derived). style: canon. todo: none (could use std::ranges::equal, cosmetic).
#### `lin_expand<version_v>(L, k, v, const_fn, absorb_fn)` -- line 140
- summary: collect k*v into L: const-test first (consts fold, never dissolve), else absorb into (lhs, rhs) at the same coefficient (rhs negated per neg_rhs), else leaf term. Client records absorbed ids itself.
- complexity: O(chain depth x |L.t|) time via lin_term; recursion depth = client chain depth (derived).
- strengths: the two-callback contract is exactly the std::sort-comparator factoring the family banner preaches (opcode knowledge stays client-side); const-first ordering prevents dissolving known consts; version_v present.
- weaknesses: RECURSIVE on the client's chain shape -- every sibling kernel (mem.hpp, vn.hpp, sccp.hpp) iterates with an explicit frame stack; a long Add chain is a stack-overflow risk and the family's own determinism/boundedness discipline suffers; Const_fn/Absorb_fn have no requires-clause contracts (canon states `{ cb(...) } noexcept;`); no cycle/depth guard on absorb (a client bug returning a cyclic absorb recurses forever).
- style: partial -- right callback factoring, wrong traversal discipline, missing requires-clauses.
#### `lin_cost(L)` -- line 175
- summary: price the minimal client instruction count for L (seed term cost 0/2, later terms 1/3, constant 2, empty 1, lone +v 1).
- complexity: O(|L.t|) (derived).
- strengths: mirrors the emitter's real sequence exactly (the pricing table is fully stated); zero-coeff terms skipped defensively.
- weaknesses: the pricing magic numbers (0/1/2/3) are uncommented inline (the banner carries the rationale but not the code).
- style: canon (value op). todo: name the constants (seed_mul_cost etc.) or a small table.
- verified: s79b ( the aaf57dd coverage round : the emission-price contract , brute from the banner )

### opt/mark.hpp -- origin: fix
Mark-sweep liveness over the def/use bipartite graph (the DCE spine). Correct, order-independent, junk-tolerant -- and since now on the shared worklist ( the `wl` + `live`-as-flag pair the use_lists.hpp banner names retired ).

**codegen ( gcc-14 -O3 + clang-19 -O3 , the g8b_flow harness ) :** the worklist sweep -- gcc 387 insns / 17 loops / 50 jcc / 13 calls inlined into the wrapper , clang keeping the kernel a separate 753b / 209-insn body . the pop / scan / push loop is the dedup worklist's own ring discipline ( one zero-init store owns the flags AND the ring , the banner's claim visible as exactly two allocations among the calls ) , the ever-marked guard the extra compare per push the catalog owns . the verdict : good -- each site visited once , each args row walked once per visit , the o ( n_sites + total args ) bound exactly the loop structure ; nothing measurable beyond the source's own note .

#### `calculate_live_sites<version_v>(def_of_var, args_of_site, roots)` -- line 44 ( the worklist face )
- summary: the sweep rides `dedup_worklist_t<version_v>` ( sites as the id space ) : push dedups the PENDING set , `live [ ]` is the EVER-MARKED result -- the guard on it keeps a popped site out of the ring ( the flag clears on pop , the fixpoint visits each site once ). THE LESSON ( the s65 hang , fixed green ) : the worklist 's pending flag is NOT an ever-marked bit -- a re-push-after-pop is legal ( the SPFA in constraints.hpp NEEDS that face , pushing on every relax ) , so a once-only mark-sweep must keep its own ever-marked guard.
- complexity: O(n_sites + Σ|args_of_site| + |roots|) time, O(n_sites) extra ( the worklist 's single zero-init store owns the flags AND the ring -- two vectors became one ).
- strengths: version_v + MJZ_CX_FN noexcept; junk/none_v args and defs skipped per contract; order-independence argued (fixpoint a pure function of the tables -- the dce byte-identity claim); the wl+reserve allocation gone.
- weaknesses: the ever-marked guard + the pending flag carry the same bit twice on the first visit ( one redundant test per push -- the honest price of the once-only discipline on a re-entrant worklist ).
- style: canon ( the shared-kernel ride the banner demands )
- resolved: the todo ( dedup_worklist_t with live as the result ) -- delivered ; the callback face stands open.
- verified: the s73c round -- differential vs the plain-stack oracle ( an independent spelling of the same fixpoint ) ; the s65 round green on the fixed guard.

### opt/mem.hpp -- origin: fix
Dominator-scoped store-forwarding table (load elimination): scoped entries with creation-sequence watermarks, event-driven (store/load/clear), may-kill policy in a callback. The scoped-table discipline is exactly vn.hpp's -- and the traversal itself rides base.hpp's shared for_each_dom_scoped_block now (the twin frame stacks are one); the dead parameter is gone and MayKill carries a requires-clause.

**codegen ( gcc-14 -O3 + clang-19 -O3 , the g8b_flow harness ) :** both compilers inline the WHOLE engine into the pass wrapper -- gcc 1312 insns / 46 loops / 144 jcc / 118 vec , clang 1233 insns / 35 loops / 145 jcc -- the shared base.hpp walk , the store kill-filter , the load first-match and the seq-watermark compact all loop-local straight-line code , zero kernel calls ( the 27 / 57 calls are the hits / table / frame allocations ) . the watermark truncation is the two-cursor in-place compact , vectorized on gcc . the verdict : good -- the o ( ( nb + events ) x |table| ) worst is the honest loop shape , the table stays cache-resident at real sizes , and the may_kill callback inlines to a compare chain exactly as the policy split wants .

**struct mem_event_t**: kind + group + key tag/payload pair + val (line 60).
**struct mem_hit_t**: {found, val, from_store} per load event (line 68).
#### `run_dom_scoped_table<version_v, MayKill>(dominator_tree, drop_at, events_of_block, may_kill)` -- line 73
- summary: the shared scoped dom preorder (base.hpp's for_each_dom_scoped_block, the watermark = the marks) ; entering a block: drop_at clears the table, events apply (store: filter by may_kill then push; load: first-match lookup then re-record; clear: wipe); leaving: drop every entry with a younger seq (the survivors only compact -- regrowth garbage cannot appear). Returns one hit per load event, in event order.
- complexity: O((nb + total_events) x |table|) worst time (linear kill-filter, linear first-match lookup), O(|table| + depth) space (derived).
- strengths: sequence-watermark truncation instead of resize(mark) is argued (regrowth-garbage hazard) and correct; MayKill as a callback keeps the memory model client-side (canon) and now carries its requires-clause; the hits stay in event order (determinism); version_v + noexcept; the dead sites_of_block parameter is GONE (the signature states what the kernel reads).
- weaknesses: first-match lookup and kill-filter are O(|table|) linear scans (fine for tiny tables, no escape hatch); ent_t carries 6 fields + seq where a group-keyed index would cut compares.
- style: canon (the shared walk ride, the stated contract).

### opt/region.hpp -- origin: fix
The skip-mask forward flood (after-loop/false-path/reachable sets) + in-loop mask + dead-node remap. This file is the family's best citizen on kernel reuse -- it RIDES the lib's own BFS (level != 0 IS the mask) -- and since now the CSR build rides `make_basic_forest` too ( the hand-rolled count-prefix-fill retired , the standing rule honored ).

**codegen ( gcc-14 -O3 + clang-19 -O3 , the g8c_transforms harness ) :** the skip flood rides the canonical builder + the lib BFS -- gcc keeps calculate_skip_region a separate 3287b body ( 746 insns / 39 loops / 24 calls : the filtered-view forest build + the BFS + the five buffers the banner owns ) , clang 1598b / 378 insns / 21 calls ( the view pipeline folds leaner ) ; the loop-mask and remap twins are in-wrapper table sweeps . the verdict : good-enough -- the o ( V + E ) claim holds ( the BFS's own queue discipline ) , the five-buffer allocation set is the stated complexity-for-allocation trade ( the new / delete pairs among the 24 / 21 calls ) , and the level-as-mask copy loop is the one extra sweep the catalog already flags .

#### `calculate_skip_region<version_v>(succs_rows, seeds, skip)` -- line 58
- summary: build the cut-filtered CSR VIA `make_basic_forest` OVER FILTERED ROW VIEWS` , the empty slice keeps the node count while cutting the row ; an out-of-range or skip-marked target never passes the filter ) , dedup the in-range non-skipped seeds, run gns::calculate_breadth_first_levels_no_parent, and read level != 0 as the mask.
- complexity: O(V + E) time, O(V + E) extra (forest + level + order + took + mask) (derived; the `fill` row-cursor scratch is GONE -- the builder 's two sweeps replace the count-prefix-fill 's two sweeps , one vector fewer ).
- strengths: reuses the lib's BFS kernel AND the canonical CSR builder ( the standing rule finally honored at home ) ; the level-as-mask discipline is exactly the search.hpp canon; seed-on-skip-block subtlety (rotate/unswitch shape) handled and documented; duplicate seeds deduped; empty-entries early-out; the view pipeline spells the guards where they live ( the predicate IS the contract ).
- weaknesses: allocates five buffers (forest, level, order, took, mask) where the BFS's `level` could BE the returned mask (a final char-copy loop re-spells it); `order` is allocated but the caller never uses it (BFS byproduct); mask returned as a fresh vector<char> per call.
- style: canon ( both kernels ridden )
- resolved: the CSR-build todo ( the views::filter/transform over the raw rows , the make_basic_forest face ) -- delivered ; the level-as-mask + took-hoisting todos stand open.
- verified: the s66b round ( the mask differential vs the closure-by-definition reference ) still green on the builder ride.
#### `calculate_loop_member_flags<version_v>(n_blocks, header, loop_row)` -- line 136
- summary: in-loop mask: header forced in (self-loop header with empty body still in), row members marked, junk/out-of-range skipped.
- complexity: O(n_blocks + |loop_row|) time, O(n_blocks) space (derived).
- strengths: the header-even-when-row-empty rule is stated and load-bearing; junk tolerated.
- weaknesses: returns a fresh vector<char> per call (fine for the family).
- style: canon.
#### `calculate_dead_node_remap<version_v>(survivor_mask)` -- line 163
- summary: prefix scan: survivors -> dense ascending ids, dead -> none_v; returns {remap, count}.
- complexity: O(n) time, O(n) space (derived).
- strengths: ascending-source-order guarantee stated (rows move in source order -- the rebuild is a pure renumbering); caller owns the rewrites (right factoring).
- weaknesses: none material.
- style: canon.

### opt/ren.hpp -- origin: fix ( RETIRED : the content is empty )
The copy-rename pair ( build_copy_rename + resolve_capped ) is retired : the version-conflating contract ( the latest-transitive walk over the final map -- a var re-defined between two captures rewires history ) is the broken one , and the sole rename face is ssa.hpp 's make_copy_rename ( the version-honest capture-time tops , the value-table-oracle fuzz ) . The file content is empty ( the unreachable-file protocol ) .

**codegen ( gcc-14 -O3 + clang-19 -O3 , the g8c_transforms harness ) :** the build walk + the resolve chains -- gcc 227 insns / 14 loops / 34 jcc / 27 vec ( the pair table reads sse'd ) , clang 363 insns / 76 jcc fully scalar ; the harness's 32-resolve loop pays the o ( chain ) walk per call exactly as the catalog flags -- the while-walk is a bare load / jump loop , no path compression in the machine code either . the crossed-pair guard and the step cap are two compares . the verdict : good-enough -- the kernel is the theoretical best for its stated shape ( o ( pairs x chain ) ) and the codegen adds nothing ; the no-compression aggregate cost is the source's own note , not a compiler miss .

( the two retired entries -- build_copy_rename + resolve_capped -- leave the list ; their contract lives in the ssa.hpp make_copy_rename entry 's agreement-domain note and the retired sections ' records )

### opt/route.hpp -- origin: fix
Supplier routing for tail duplication (mini-SSA construction over two sources + born phis, generic over arity) + the need-closure. The fixpoint is the worklist driver; THE CSR RE-FACE: the born site's val rows (bvals) are a `traversal_result_t` now -- first-appearance order kept (the merge order the born site must merge in), the dedup a seen bitmatrix (O(1) per hit), the pack one count-prefix-fill.

**codegen ( gcc-14 -O3 + clang-19 -O3 , the g8c_transforms harness ) :** the transpose build + the worklist resolution + the need closure -- gcc keeps calculate_supplier_routes a separate 2922b body ( 714 insns / 43 loops / 132 jcc ) and calculate_route_needs another 3890b ( 926 insns / 46 loops / 53 calls : the per-read dfs stacks ) , clang 3208b / 807 insns / 24 loops and 1995b / 459 insns / 13 loops . the pending-count wake loop and the born-site csr appends are the flat streams the banner claims , the seen bitmatrix the shift / or pair . the verdict : good -- each block evaluated once ( the per-arc decrement wake replaces the round-robin's whole-space sweep , visible in the machine code ) , the o ( nb + E ) discipline holds , and the calls are the row / ring / stack allocations the driver price names .

**route_plan_t<version_v>**: route[] (dead | 0 | 1 | 2+site) + site_block[] + site_proutes (one flat CSR).
#### `calculate_supplier_routes<version_v>(preds, dead_blocks, dom0, dom1, max_join_arity)` -- line 70
- summary: init sources by exclusive dominance; THE WORKLIST DRIVER: the successor transpose rides the canonical inversion over the in-range-filtered pred row views, the pending-pred count per block, the dedup worklist seeded with the zero-count pending blocks -- a block is READY when its last pending pred resolves, the resolution wakes its successors. Ready block: no preds / dead pred / arity overflow -> dead; one pred or all-same -> inherit; else a phi is BORN (site id 2+k, the proutes row appended to the flat CSR in pred order). Trailing pending -> dead (cycles).
- complexity: O(nb + E) time -- best = typical = worst ( each block evaluated once , each arc walked once by the transpose build and once by the wake ; the old round-robin paid O(nb x E) worst ) ; memory O(nb + E) ( transpose + pending counts + worklist ) -- the honest price of the drop .
- strengths: the transpose rides the canonical inversion kernel over filtered views; the born-site proutes snapshot written straight into the flat CSR; version_v; the resolution order is the new determinism story, stated; a site's own pred list is the input row.
- weaknesses: 3 extra rows for the driver; the born ids number in RESOLUTION order, not (round, b) order -- both deterministic, no in-tree caller pinned the old order; the -2 sentinel vs none_v vs junk-pred triple stays as the banner's own note.
- style: canon.
#### `calculate_route_needs<version_v>(n_sources, n_vals, plan, reads, need&, bvals&)` -- line 182
- summary: per (route, value) read: DFS the born-site DAG -- a born site merges the value (the CSR row, first-appearance order), a source needs it (need). The seen bitmatrix makes the dedup O(1) per hit; the flat first-appearance stream packs once at the end.
- complexity: O(reads x closure size) walk + O(V_bits) memory for the seen matrix ( n_sites x n_vals BITS -- cheap ) -- the old linear bvals scans paid avg-row-length per hit as the WORST ( typical was near-O(1) , the rows were tiny ) ; BEST ( each read a fresh source ) the walk only ; the pack O(first-appearances) once .
- strengths: the first-appearance order is the merge contract, kept exactly; the bitmatrix dedup is O(1) per hit; ONE exact allocation for the rows; need stays client storage (canon); out-of-range route ids skipped; version_v.
- weaknesses: no memoization across reads of the same route (each read re-walks the whole closure); need stays the client's nested char matrix (client storage, kept by ruling).
- style: canon.

### opt/sccp.hpp -- origin: fix
The sparse conditional constant engine: engine owns worklists + executability, client owns transfer via one callback. This is the family's flagship and its most canon-adjacent file: edges are identified by FLAT CSR INDEX (edge_base[b] + slot) exactly per the canon. Remaining warts: a linear block-find per edge pop, per-phi pred-row rescans, no requires-clause on the eval callback, and a lower() that trusts the client's meet discipline.

**codegen ( gcc-14 -O3 + clang-19 -O3 , the g8c_transforms harness ) :** the group's deepest column -- gcc inlines visit_block / visit_site / eval_phi and pred_exec_into into the wrapper ( 2391 insns / 84 loops / 263 jcc / 104 calls , with run / push_edge / lower as small separate bodies of 275 / 93 / 43 insns ) while clang spreads the same engine across the wrapper ( 3451 insns / 420 jcc / 197 calls ) plus run ( 127 ) , eval_phi ( 128 ) , lower ( 83 ) and push_edge ( 91 ) . the upper_bound block-find is a short binary-search loop both ways ( the retired linear scan is gone from the machine code too ) and the eval callback inlines fully -- the harness's const / copy / add / branch vocabulary is straight-line code on both compilers . the verdict : good-enough -- the per-pop work is the claimed o ( log nb ) + site visits , the call counts are dominated by the worklists' grow paths in the drain loops ( the two-worklist shape's own allocation churn ) , and the branchy corner is the lattice-tag switch the algorithm itself owns .

**struct sccp_site_t<version_v>>**: {kind, dst, phi} per site.
THE CSR RE-FACE: the engine's three row families (the RAW succ rows, the block->sites rows, the var->uses rows) are `traversal_result_t` CSRs now -- the client fills them with the same make_basic_forest pack the rest of the tree builds rows by (the per-node little-vector families are gone from the engine's face).
#### `sccp_meet(a, av, b, bv, r&, rc&)` -- line 74
- summary: two-operand lattice meet (TOP identity; OVERDEF absorbing; CONST x CONST equal -> CONST else OVERDEF).
- complexity: O(1) (derived).
- strengths: the exact SCCP meet; out-param form avoids temporaries in the phi loop.
- weaknesses: none (a free function named as value op).
- style: canon. todo: none.
- verified: s79c ( the aaf57dd coverage round : the exhaustive 3x3 lattice table + the value split )
#### `sccp_engine_t<version_v>::edge_id(b, slot)` -- line 123
- summary: flat edge identity = edge_base[b] + slot (the prefix-sum CSR over slot rows).
- complexity: O(1).
- strengths: THE canon discipline -- an edge is its flat index, eexec is sized edge_base[nb]; no {from,to} structs anywhere.
- weaknesses: none.
- style: canon. todo: none.
#### `sccp_engine_t::n_blocks() / n_vars()` -- lines 126 / 129
- summary: size accessors. complexity: O(1). style: canon. todo: none.
#### `sccp_engine_t::pred_exec_into(p, target)` -- line 132
- summary: is any p->target edge executable? Scans p's succ row for target slots and tests eexec at the flat id (duplicate-pred rule: ANY slot reaching target).
- complexity: O(|succs[p]|) per call (derived).
- strengths: duplicate preds handled by the ANY-slot rule (N-ary correctness); flat eexec test is O(1) per slot.
- weaknesses: called per phi ENTRY -- a phi with k entries from the same pred rescans the pred row k times; no cached pred->(slot list) or per-(pred,target) first-hit table.
- style: partial (correct, but an avoidable rescan).
#### `sccp_engine_t::lower(v, tag, val)` -- line 150
- summary: monotone-descent enforcer: writes only when the tag genuinely changes, never onto TOP, never off OVERDEF; CONST/OVERDEF transitions feed the var worklist.
- complexity: O(1) (amortized per change).
- strengths: the refusal rule (no TOP writes, no OVERDEF escapes) is the uniqueness argument, and it is documented as such; pre-seeded lattices survive.
- weaknesses: a CONST x CONST VALUE conflict (client calls lower(CONST 6) while lat is CONST 5) is silently IGNORED (tag equal -> no write) instead of descending to OVERDEF -- correctness rests entirely on the client meeting values before lower(); that contract is nowhere stated at the signature. Potential latent soundness trap for future clients.
- style: partial -- the engine-callback contract has a hole.
#### `sccp_engine_t::push_edge(b, slot)` -- line 159
- summary: guarded edge worklist push by flat edge id. complexity: O(1).
- style: canon. todo: none (dupes are filtered at drain by the eexec test -- fine).
#### `sccp_engine_t::eval_phi(p)` -- line 163
- summary: meet over the phi's EXECUTABLE in-edges (per (pred,arg) entry), absent/junk args as OVERDEF, then lower the phi's dst.
- complexity: O(entries(p) x |succs[pred]|) via pred_exec_into (derived).
- strengths: junk/none_v arg -> OVERDEF is the sound default; the duplicate-pred rule is handled; re-eval on newly executable blocks comes from visit_block on edge pops.
- weaknesses: inherits pred_exec_into's rescan; no short-circuit once the meet hits OVERDEF (all entries still walked).
- style: partial.
#### `sccp_engine_t::run(eval, guard)` -- line 185
- summary: builds edge_base prefix sums + eexec/bexec/blkof, marks the entry executable, drains edge_wl (LIFO: pop edge, mark exec, find owning block, visit target block's sites) and ssa_wl (LIFO: pop var, revisit its use sites); returns false when the step guard trips.
- complexity: O(guard)-capped; ideal O(E + visits x site work) -- but the owning-block find for a popped edge is a LINEAR scan down edge_base (O(nb) per edge pop -> O(E x nb) worst) (derived).
- strengths: flat CSR edge identity throughout (edge_base/eexec) -- the canon's edge discipline done exactly; two-worklist SCCP shape is classic and correct; monotone descent + the guard make the fixpoint unique/order-free (argued in the banner); never evaluates code in non-executable blocks; junk targets (none_v / >= nb) dropped at edge drain; guard failure returns false for the caller's no-rewrite rule.
- weaknesses: the `while (b > 0 && edge_base[b] > e) --b;` block-find is linear -- edge_base is a sorted prefix-sum array begging for upper_bound (or a precomputed edge->block table); Eval has no requires-clause ({ eval(site, block) } noexcept); succs/sites_of_block/uses are nested vector-of-vectors inputs (flat CSR faces would match the family); edge_wl duplicates are only filtered at drain (push_edge does not test eexec -- harmless but the guard pays for them).
- style: partial (strongly canon-adjacent: one algorithmic wart + two contract gaps).

- resolved: -- the per-pop linear scan down edge_base is RETIRED : the `upper_bound` binary search answers the owning block ( no behavior change , the existing s65-s70 coverage stands ).
### opt/semicolor.hpp -- origin: fix ( over the 94731e8 paste )
The SDP coloring family, the fix-branch restyle of the author 's pasted KMS implementation: EVERY double the family evaluates is self-computed ( cx_sqrt_ by Newton off the exponent-halving seed , cx_exp_ by the 2^k-reduced 18-term Taylor pair , cx_floor_ by mantissa masks -- no libm face anywhere ) so the whole pipeline is constexpr on every box and BIT-IDENTICAL across boxes ( the same seed answers the same coloring -- the determinism gate rides exactly this ) . The input is the UNDIRECTED CSR ( the mst / cut / matching family 's contract ) : arcs with from < to are the edges , self loops and junk targets skipped outright , parallel arcs legal ( each pays its own constraint / potential term ) . The answer is ALWAYS legal ( the closing repair certifies it ) . Two relaxations live here :
  * the KMS face ( color_graph_sdp ) -- the Karger-Motwani-Sudan semicoloring : the vector ( 3 + eps ) -coloring SDP feasibility by over-relaxed alternating projections ( POCS ) over the cyclic Jacobi eigensolver , the Wigderson degree reduction , the random-center capture rounding , the Lemma-5.1 recursion .
  * the exponential face ( color_graph_sdp_exponential ) -- the exponential-potential relaxation : unit vectors x_v , minimize sum_edges exp ( alpha < x_u , x_v > ) ( alpha = 5 , the spec 's sharpness -- the -1 .. 1 dot range pays 0.0067 .. 148.4 ) by the tangent-projected gradient descent on the sphere , rounded by k random centers ( argmax < x_v , c_i > ) with the local first-fit repair . The Gram-matrix view ( min_X sum e^alpha*X_uv s.t. X psd , X_vv = 1 ) is the convex program the low-rank descent approximates . THE KNOBS ( the seeded-ramped experiment ) : the seed ( exp_init_e -- the random sphere at the full Gram rank n , or the graph 's own DSATUR one-hot at rank k_g where every edge dot starts EXACTLY zero , F0 = | E | , the optional Irwin-Hall noise dispersion ) and the schedule ( exp_alpha_schedule_e -- the fixed sharpness with the live quiet gate , or the two linear ramps blending alpha_low = 2 into alpha_high = 20 across the round cap , the ramped objective riding the full cap : the quiet gate is the fixed schedule 's own ) .
The progress contract : the *_events kernels take on_progress ( phase , index , value ) and stream every phase transition ( each POCS round with the min-eigenvalue violation , each exponential round with the potential F , each Wigderson split , each semicolor level , each singleton fallback , each repair pass ) ; the plain faces bind the dummy and answer the color.hpp pair . Tested by the battery ( the compile-time KAT : both pipelines run INSIDE the constant evaluation , the static_asserts pin legality + counts + tau + the descent 's monotone verdict + the seeded ramp 's F0 / cap / end-alpha / k_g verdicts ; the runtime shapes C5 / K4 / Petersen / K33 / K8 with the singleton-fallback pin and the single-edge convergence pin , the seeded-ramp knob faces with the F0 == | E | pin and the DSATUR kernel 's hand-traced labels ) and by the s84 fuzz round ( the degenerate + live + named-shape + junk-tolerance + knob faces on ONE instantiation , the determinism gate , the kernel faces directly , the seeded-ramp sweep with the one-hot F0 / ramp-cap / end-alpha / dimension pins ) . 96.5% line / 99.2% branch coverage in the fuzz TU alone ; the residual dark lines are the defensive guards ( nan / inf / denormal / the paranoia slot ) and the unaccepted-capture safety net ( a probabilistic tail no deterministic feed reaches -- the battery pins its sibling singleton site instead ) .

**codegen ( gcc-14 -O3 + clang-19 -O3 , the g8c_transforms harness ) :** the double column vectorizes for real -- the kms face's wrapper carries 6010 insns / 2196 vector insns / 199 loops on gcc ( the wigderson / capture / color_set engine bodies ~11.3kb / 2344 insns / 530 vec each , run_jacobi_eigen_ 4277b / 892 insns / 357 vec : the n^2 rotation sweeps sse'd ) and 2578 insns / 761 vec / 79 loops on clang ( engine 9999b / 2211 , eigensolver 3697b / 745 / 241 vec ) , the exponential descent riding inside the same column . the self-computed-math contract is verifiable in the call graph : ZERO libm calls on either compiler -- the only math calls are the family's own cx_sqrt_ ( 60 insns / 33 vec , the newton pair sse'd ) and cx_floor_ ( 31 insns ) , everything else allocation / memmove . the verdict : good -- the eigensolver loops vectorize , the integer rng folds to imul chains , the potential walks are bounded at the stated o ( rounds x ( V + E ) x d ) ; the call density ( 101 / 69 ) is the flat-arena allocation discipline's own price and the branchy corner is the wigderson / singleton safety ladder the algorithm owns .

#### `semicolor_detail_ns::cx_floor_ / cx_ceil_ / cx_sqrt_ / cx_exp_` -- lines 57 / 76 / 83 / 106
- summary: the self-computed double math : the exponent-masked floor ( the integral band answered as-is , the fractional band 's mantissa tail cleared , negatives truncate toward -inf ) ; the square root by exponent-parity rescaling into [ 1 , 4 ) then seven Newton pair steps off the exponent-halved bit seed ; the exponential by k = round ( x log2 e ) reduction with the two-part ln2 and the 18-term Taylor pair ( the 2^k factor by exponent bits , overflow / underflow guarded ) .
- complexity: each O ( 1 ) fixed loops ( the sqrt 's seven steps , the exp 's 18 terms ) -- typical == worst == best .
- strengths: bit-identical on every box ( the cross-platform determinism contract the seed rides , no libm ULP variance anywhere ) ; sqrt lands at 1 ulp ( the validation sweep vs libm : 2.2e-16 worst relative ) , exp at ~ 12 ulp worst ( 2.7e-15 , the boundary-straddling k picks |r| up to ln2 -- 18 terms cover the doubled window ) ; constexpr on every compiler that has C++20 bit_cast ( the standard spelling -- no builtins ) .
- weaknesses: the exp 's relative error is ~ 12 ulp at the worst boundary draws ( honest for a series -- documented ) ; the Irwin-Hall normal approximation below carries the kurtosis mismatch of twelve uniforms ( the capture wants only dispersed centers ) .
- style: canon ( the AES tables ' computed-not-copied discipline , applied to doubles ) .
- verified: the battery 's 2-ulp pins ( sqrt2 / exp ( +-5 ) / exp ( +-1 ) against the published constants ) + the fuzz determinism gate .

#### `semicolor_detail_ns::splitmix_rng_t` + `fill_unit_direction_` -- lines 134 / 157
- summary: the deterministic rng ( the splitmix64 state walk , the golden gamma ) with the two derived draws -- uniform01 ( the 53-bit mantissa ) and approx_normal01 ( the Irwin-Hall-12 sum minus six ) -- and the random unit direction ( d coordinates drawn , normalized , the all-zero draw answered by the first axis ) .
- complexity: uniform01 O ( 1 ) ; approx_normal01 O ( 12 ) ; the direction O ( d ) .
- strengths: integer ops only -- the constexpr + cross-box determinism story holds end to end ; one stream threads the whole pipeline ( the descent seeds it , the rounding centers continue it -- the rng passes BY REFERENCE through the kernel ) .
- weaknesses: the Irwin-Hall-12 normal is a moment-matched stand-in ( bounded support [ -6 , 6 ] , the tails are wrong ) -- honest for the capture 's " dispersed centers " need , stated in the banner , but NOT a true N ( 0 , 1 ) .
- style: canon.
- verified: the battery 's same-seed-same-bits pin + the fuzz determinism gate .

#### `semicolor_detail_ns::greedy_saturation_color_ ( graph )` -- line 219
- summary: the saturation-largest-first greedy ( DSATUR ) seed : each pick the uncolored vertex with the max ( saturation , clean degree ) , ties by the lowest id , colored with the smallest slot free of the neighbor colors . The saturation and the free slot read ONE presence-bit row per vertex ( word color / 64 , bit color % 64 -- parallel arcs idempotent on the bits , the row holds the neighborhood color SET ) maintained incrementally : coloring v with c sets the bit on every UNCOLORED clean neighbor 's row and counts it once . Junk targets and self loops are skipped outright ( color.hpp 's own greedy indexes colors [ j ] for the RAW row targets -- this face never touches an unfiltered id ) . The palette never exceeds maxdeg + 1 ( the first-fit ceiling ) , so the presence matrix is n x ceil ( ( maxdeg + 1 ) / 64 ) words sized once . ANSWERS { labels , count } , every vertex colored -- the greedy_one_hot seed 's own source and the k_g palette 's own answer .
- complexity: O ( n^2 + E ) time ( the pick scan pays n per pick , the incremental updates pay E across all picks ) ; O ( n x ceil ( ( maxdeg + 1 ) / 64 ) ) words of scratch .
- strengths: the idempotent presence bits make the parallel-arc rows free ( the neighborhood color set is what the bits hold -- no epoch stamps needed , the family 's parallel-arc lesson answered structurally ) ; the junk tolerance is in-kernel ( the OOB lesson the ASAN round taught ) ; the first-fit ceiling argument sizes the presence matrix exactly ( no defensive clamp , the free slot always waits below maxdeg + 1 ) ; the tie rule ( saturation , then clean degree , then lowest id ) is deterministic and stated where it lives .
- weaknesses: the pick scan is O ( n ) per pick ( a ( sat , deg , id ) heap with lazy deletion would answer O ( n log n + E ) -- the plain scan kept for the flat-arena discipline , the fuzz 's n <= 12 shapes never pay ) ; the static clean degree is the classic DSATUR tie-break ( not the uncolored-degree refinement some spellings carry -- the banner states the rule ) .
- style: canon ( flat arenas , the bits-dedup discipline , junk-tolerant rows ) .
- verified: the battery ( the hand-traced C5 labels { 0 , 1 , 0 , 1 , 2 } / count 3 , the K33 count 2 , the empty graph , the junk + parallel rows ) + the fuzz ( the labels oracle on every random shape , the empty guard , the junk rows , the k_g dimension differential -- the seeded descent 's d must equal the kernel 's count ) .

#### `semicolor_detail_ns::run_jacobi_eigen_ ( a , n )` -- line 440
- summary: the cyclic Jacobi eigensolver over ONE flat n*n arena ( the caller 's copy consumed ) : 60 sweeps of ( p , q ) rotations that zero A [ p ] [ q ] and carry the eigenvector pair through the second flat arena ; the eigenvalues stay in DISCOVERY order ( the factoring picks by value , not slot ) .
- complexity: O ( n^3 ) per sweep ( n^2 rotations x O ( n ) each ) x <= 60 sweeps -- O ( n^3 ) typical ( the off-diagonal Frobenius stop fires long before the cap on the POCS inputs ) , 60 x n^3 worst .
- strengths: two flat arenas ( no jagged vector-of-vector rows -- the allocation discipline the paste violated ) ; the negligible-entry and relative-magnitude guards skip the noise rotations .
- weaknesses: the full Q accumulation is the classic cost ( the eigenvalue-only consumers would not need it -- the factoring DOES ) ; no early eigenvalue clamping inside the sweep ( the PSD projection re-reads w after ) .
- style: canon ( flat + the guard discipline ) .

#### `find_vector_coloring ( graph , target_t , iter_cap , on_progress )` -- line 517
- summary: the SDP feasibility kernel ( the POCS face ) : { X psd , X_ii = 1 , X_ij <= t on edges } by alternating the exact linear projection ( the diagonal reset + the edge clamps ) with the PSD-cone projection ( the eigendecomposition , the negative eigenvalues clamped away ) , over-relaxed by gamma = 1.8 ( the Gubin-Polyak-Raik scheme ) ; the BEST iterate by min-eigenvalue violation is the one factored ( the kept positive eigendirections scaled by their sqrt eigenvalue , rows renormalized ) ; the achieved tau = the worst edge dot of the factoring . Converges whenever the sets intersect ( every 3-colorable graph at t = -1/2 + eps ) ; the cap ( min ( 400 , 2n + 120 ) default ) keeps it polynomial ; the stall counter ( 40 quiet iterations ) bails on infeasible targets .
- complexity: O ( iter_cap x n^3 ) time worst ( each iteration one eigensolve + the O ( n^3 ) PSD reconstruction ) , typically 1-3 iterations on sparse feasible inputs ( the identity-with-clamps Gram is PSD immediately -- the C5 / K33 / bipartite batteries converge in ONE round ) ; O ( n^2 ) space ( two flat arenas + the vector copy ) .
- strengths: the convergence story is stated where it belongs ( feasible targets converge , the cap keeps the infeasible ones polynomial ) ; the on_progress stream carries the min-eigenvalue violation per round ( the fuzz counts them ) ; the factoring 's rank keeps only the positive spectrum .
- weaknesses: the PSD reconstruction walks the full n^3 even when the iterate barely moved ( an incremental update or a sweep-skip would pay ) ; the best-iterate copy is a full n^2 clone per improvement ( the original 's shape , kept ) .
- style: canon.
- verified: the battery 's tau + converged pins ( C5 , the K33 bipartite ) + the fuzz kernel face ( the empty guard , the live Gram rounds , the tau contract on the 3-colorable C5 -- NOT on the clique : the 4-simplex bound -1/3 is above the target , the SDP is honestly infeasible there ) .

#### `repair_monochromatic_edges ( graph , colors , color_count& , on_progress )` -- line 632
- summary: the closing legality pass : ONE sequential first-fit sweep over the conflicted vertices ( every vertex whose color equals a neighbor 's ) -- the smallest color free w.r.t. the CURRENT neighbor colors , a fresh color past the palette when none is free ; the re-check loop is the belt-and-braces re-scan ( the sequential pass 's live-color argument makes one pass sufficient -- the second pass only verifies ) . the used-color row is ONE epoch-stamped scratch for the whole call -- stamp [ c ] == the bumping counter marks c taken by the in-flight vertex ( unique epochs across the belt-and-braces rounds , no clearing , the resize-only growth rides the palette 's own growth ) .
- complexity: O ( V + E ) time per pass ( 1-2 passes -- the second fires only on the hostile-row tail ) ; O ( V ) scratch ( ONE row per call -- the per-vertex allocation retired ) . amortized O ( V + E ) total .
- strengths: the order-deterministic repair ( the ascending walk -- the same answer bits every run ) ; the epoch-stamp row never clears ( the pick scan reads stale stamps as free -- the bumping counter 's uniqueness is the equivalence to the cleared bitmap ) ; the palette grows only when a vertex 's every color is neighbor-held ( the degree bound ) ; fires the repair_v event with the count .
- weaknesses: the scratch row allocates inside the kernel ( a client zero_init storage face would match the main-branch canon -- no such caller today ) .
- style: canon.
- verified: the fuzz 's broken-coloring oracle ( the deliberately mono edges are repaired legal + in range ) + the KMS safety net on every face ; the hoist re-verified byte-identical ( the 4-seed fuzz counts unchanged : 342,016 / 349,079 / 348,959 / 344,325 ) .

#### `kms_engine_t ( bipartite_two_color_ / capture_colors_ / color_set_ )` -- lines 700 / 714 / 754 / 780
- summary: the KMS pipeline driver : the Wigderson degree reduction ( the > n^3/4-degree hubs split off -- the neighborhood 2-colored by the parity DFS with a fresh color pair , an odd cycle recursing on the neighborhood instead ) , the survivor capture ( t Irwin-Hall unit centers , argmax < x_v , c_i > , ties to the lowest center , t ramping geometrically from ~ ( 4 Delta ) ^ 1/3 with 6 retries per t ) , the Lemma-5.1 recursion ( the clean keep , the bad-edge endpoints recurse -- at most half ) , and the safety bases ( a tiny set , a depth overrun , an unaccepted capture -- one fresh color per vertex ) . The degrees count DISTINCT in-S neighbors , maintained by epoch-stamped dedup walks ( the parallel-arc rows -- the neighborhood is a set , the arcs walk the epoch stamp ) .
- complexity: O ( V + E ) per color_set_ level ( the two-pass init + the splits ) ; the recursion is O ( V log V ) levels total ( Lemma 5.1 halves the set ) ; the capture is O ( |S| x t x d ) per draw with d <= n the Gram rank -- O ( V^2 ) per level worst ( t <= 2 |S| , d <= n ) , O ( V + E ) typical on the sparse fuzz shapes ; the Wigderson rounds are O ( splits x ( V + E ) ) amortized ( each split removes its neighborhood for good ) . space O ( V ) per level ( the inS / deg / hit / scratch rows ) , O ( V log V ) across the recursion .
- strengths: THE HANG FIXES the fuzz caught are documented in-code ( the two-pass degree init -- a one-pass merge under-counts then underflows ; the epoch-stamped distinct-neighbor walks -- a duplicate arc in Nv double-decremented the hub degree to uintlen_t-huge and the Wigderson loop never satisfied its break ) ; the scratch ( the bipartite marks , the capture centers ) hoisted per level ; the max-degree scan reads the MAINTAINED degrees ( no second O ( V + E ) recompute -- the paste 's double recompute dropped ) .
- weaknesses: the singleton safety path ( the unaccepted-capture base ) is a probabilistic tail ( the capture at t_cap = max ( 32 , 2 |S| ) separates everything -- no deterministic feed reaches the unaccepted branch ) ; the depth cap is the paper 's belt and braces ( the halving already bounds it ) ; the vectors ride the engine ( a client wanting them pays the report copy ) .
- style: canon.
- verified: the battery ( the K8 singleton pin , the Petersen / K4 / C5 / K33 legality + counts , the compile-time KAT ) + the fuzz ( the named shapes , the determinism gate , the events stream ) .

#### `descend_exponential_potential ( graph , alpha , eta , rounds , tol , rng& , on_progress , init , schedule , noise , alpha_low , alpha_high )` -- line 994
- summary: the exponential relaxation kernel : F = sum_edges exp ( alpha < x_u , x_v > ) minimized by the tangent-projected gradient descent on the unit sphere -- g_v = alpha * sum_u e^alpha<x_v,x_u> ( x_u - <x_v,x_u> x_v ) ( the Euclidean gradient with the radial component projected off ) , the step x_v <- normalize ( x_v - eta * g_v * min ( 1 , 1 / ||g_v|| ) ) ( the capped scale keeps the angular step <= eta radians while the small gradients ride unscaled -- the fixed-eta first-round overshoot the fuzz caught ) , one full sweep per round ( the newest vectors visible within the sweep ) . THE SEED ( init ) : sphere_v draws d = n random unit directions ( the full Gram rank ) ; greedy_one_hot_v colors the graph with the DSATUR kernel and plants one axis per greedy color ( d = k_g , the rank-k_g embedding -- every edge dot starts EXACTLY zero , F0 = | E | whatever the alpha , the optional Irwin-Hall noise dispersion drawing off the same stream with the rows renormalized , <= 0 noise draws nothing ) . THE SCHEDULE : fixed_v keeps one alpha with the live quiet-round gate ; low_to_high_v / high_to_low_v blend alpha_low ( 2 ) linearly into alpha_high ( 20 ) across the round cap ( round / max ( cap - 1 , 1 ) ) -- the objective is time-varying so the quiet gate is OFF ( the full cap runs , the ramps never report converged ) and the potential fields tell the story at each round 's own alpha ( the initial / final pair is apples-to-oranges across a ramp -- the monotone gates the callers pin ride the fixed schedule only ) . The report CARRIES the vectors ( n*d flat + the dimension ) for the caller 's rounding .
- complexity: O ( rounds x ( V + E ) x d ) time worst with d = n ( the sphere seed 's full Gram rank ) or d = k_g <= Delta + 1 ( the greedy seed 's rank -- a factor-n-smaller arena on bounded-degree graphs ) , typically the potential drops two orders of magnitude in ~ 20 rounds ( the seeded C5 walk : 5.0 -> 0.0004 in 12 ramped rounds ) ; O ( V x d ) space ( the vectors + the gradient scratch ) + the DSATUR seed 's O ( n^2 + E ) + the presence-bit words on the greedy path .
- strengths: the objective is the spec 's exact box ( exp ( alpha dot ) , alpha = 5 -- the -1 .. 1 range pays 0.0067 .. 148.4 , adjacent vertices strongly punished for pointing together ) ; the capped step keeps the descent non-exploding ( the monotone gate in the fuzz holds on the fixed schedule ) ; the Gram-matrix SDP view ( min_X sum e^alpha*X_uv s.t. X psd , X_vv = 1 ) is stated in the banner as the convex program the low-rank descent approximates ; the greedy seed's one-hot start is exact arithmetic ( F0 == | E | pinned at compile time ) and the ramped end-alpha lands exactly on the integral fracs ( pinned == 20.0 / == 2.0 ) ; the knobs are defaulted tail-params so every pre-existing call compiles and answers the SAME bits ( the differential against the pre-round tree : byte-identical colors / potentials / round counts ) .
- weaknesses: a fixed eta is a heuristic schedule ( the quiet-round exit fires late -- 505 rounds for the single edge 's 1e-6 tolerance , the antipodal optimum 's gradient decays exponentially ) ; the ramped schedules' potential story is not monotone-comparable across the rounds ( documented -- the apples-to-oranges note ) ; the nonconvex low-rank face has no global-optimum claim ( a local minimum is the honest answer , the repair certifies legality whatever it found ) .
- style: canon.
- verified: the battery 's single-edge convergence pin ( converged , the potential under 0.01 -- near the e^-5 floor ) + the compile-time KAT 's seeded verdicts ( F0 == 2.0 exactly , the 8-round cap , the end alpha == 20.0 , d == the DSATUR count ) + the fuzz 's monotone gate ( fixed schedule only ) + the seeded sweep 's F0 / cap / end-alpha / dimension pins .

#### `round_vectors_ ( graph , u , d , k , rng& , on_progress )` -- line 1136
- summary: the shared rounding tail : k random unit centers off the caller 's stream , every vertex takes its best-project center ( ties to the lowest id ) , then the repair pass certifies legality and the palette compacts to [ 0 , count ) .
- complexity: O ( V x k x d ) time ( the capture ) + O ( V + E ) ( the repair + the compaction ) ; O ( V + k x d ) space .
- strengths: one rounding + one repair for BOTH pipelines ( the KMS capture and the exponential centers ride the same tail -- the paste had two spellings ) ; the compaction is the color.hpp closing discipline ( the used palette to [ 0 , count ) ) .
- weaknesses: the centers arena allocates per call ( hoistable when a caller rounds repeatedly -- no such caller today ) .
- style: canon.
- verified: every public face 's legality oracle .

#### `color_graph_sdp_events ( graph , on_progress , seed )` + `color_graph_sdp ( graph , seed )` -- lines 1190 / 1253
- summary: the KMS pipeline 's public faces : the events kernel runs the SDP , builds the engine , colors the vertex set , repairs , compacts , and answers the report ( colors + count + the stats -- tau , iters , converged , the wigderson / level / draw / singleton / repair counters ) ; the plain face binds the dummy and answers the color.hpp pair . The empty graph and the no-edge graph shortcut to the one-palette answer before the SDP .
- complexity: the find_vector_coloring cost + the engine 's ( see above ) -- O ( iter_cap x n^3 ) worst , O ( V + E ) + one eigensolve typical .
- strengths: the pair/report split matches the family 's own conventions exactly ( color.hpp 's pair for the plain face , the fix-branch report struct for the events face ) ; the no-edges shortcut keeps the isolated answer deterministic ( all-0 , count 1 ) .
- weaknesses: the seed is the ONLY knob exposed ( the paper 's constants -- the target t , the caps -- stay internal ; a caller wanting t = -1/3 for a 4-coloring round pays the kernel face directly ) .
- style: canon.
- verified: the battery + the fuzz ( the degenerate / live / named / junk faces , the determinism gate , the events stream ) .

#### `color_graph_sdp_exponential_events ( graph , color_count , on_progress , seed , alpha , eta , max_rounds , tol , init , schedule , init_noise , alpha_low , alpha_high )` + `color_graph_sdp_exponential` -- lines 1275 / 1339
- summary: the exponential relaxation 's public faces : the descent kernel ( the same seed 's stream ) , then the rounding ( the centers CONTINUE the descent 's own stream -- the rng threads through ) , the repair , the compaction ; the report carries the potential story ( initial / final / converged / rounds , each at its own round 's alpha ) beside the colors + count . color_count = 0 derives the palette from the init 's own book : the greedy seed answers the DSATUR count ( the tight k_g <= maxdeg + 1 ceiling , already computed junk-tolerant ) , the sphere seed the degree upper bound ( max clean out-degree + 1 -- the first-fit ceiling , junk-tolerant in-kernel ) ; an explicit k overrides it . The experiment 's knobs ride the tail : init ( sphere / greedy one-hot ) , schedule ( fixed / the two ramps ) , init_noise , alpha_low / alpha_high ( 2 / 20 ) .
- complexity: the descent 's O ( rounds x ( V + E ) x d ) with d = n ( sphere ) or d = k_g ( greedy -- the factor-n-smaller arena ) + the DSATUR seed 's O ( n^2 + E ) + the rounding 's O ( V k d ) ; O ( V d ) space for the vectors .
- strengths: the knobs are exactly the experiment 's ( the ask 's low_to_high greedy-seeded face is one call : init = greedy_one_hot_v , schedule = low_to_high_v , the rest defaulted ) ; the palette default rides the seed 's own count on the greedy path ( tighter than the degree bound , no extra pass ) ; the potential story is observable ( the fuzz 's monotone gate reads it on the fixed schedule ) ; every defaulted call answers the pre-round bits ( the byte-identical differential ) .
- weaknesses: the low-rank nonconvexity is stated honestly but the local minimum is what it is ( the repair 's palette growth is the quality escape hatch ) ; the ramped faces run the full round cap ( no early exit -- the time-varying objective's own price , documented in the kernel ) .
- style: canon.
- verified: the battery ( the single-edge convergence , the compile-time KAT , the shape faces , the seeded-ramp knob faces with the F0 == | E | / end-alpha / k_g pins , the high_to_low walk and the noise face ) + the fuzz ( the k / alpha / init x schedule / noise knob sweep , the monotone gate on fixed , the determinism gate on the ask 's own face , the junk rows on the seeded face ) .

#### `semicolor_phase_e` + the report structs ( vector_coloring_t / sdp_coloring_report_t / exp_coloring_report_t ) + the knob enums ( exp_init_e / exp_alpha_schedule_e ) -- lines 336 / 345 / 354 / 367 / 403 / 417
- summary: the progress contract ( the six phases : pocs / exp rounds , the wigderson split , the semicolor level , the singleton fallback , the repair ) , the three answer carriers -- the SDP vectors + tau ( vector_coloring_t ) , the KMS stats ( sdp_coloring_report_t ) , the potential story + the vectors ( exp_coloring_report_t ) -- and the experiment 's two knob enums ( the seed mode and the alpha schedule ) .
- complexity: O ( 1 ) .
- strengths: the phase stream is the family 's events discipline ( the settle / pick / augment callbacks ' own pattern ) ; the reports carry what the doc claims ( no field is dead ) ; the knobs are defaulted-value enums ( every pre-existing call site compiles unchanged ) .
- weaknesses: none .
- style: canon.

### opt/shape.hpp -- origin: fix
Natural-loop shape as pure CFG math (header preds, the canonical test-first loop shape, exit-edge collection). The value kernels are fine; the exit-edge walk is the RE-FACED canon ( `for_each_exit_edge` -- the flat CSR edge id IS the identity , the callback emission face ; the retired `collect_exit_edges` out-param face was the flagged exemplar ) .

**codegen ( gcc-14 -O3 + clang-19 -O3 , the g8c_transforms harness ) :** the header / shape sweeps are leaf code inlined into the wrapper both ways ( the 8-rep harness column 527 insns / 74 jcc / 25 vec on gcc , 851 insns / 163 jcc fully scalar on clang ) and for_each_exit_edge walks the csr rows through the edge-id range with the degeneracy guard -- the callback ( the harness's counter lambda ) inlining to adds , one pass over the in-loop rows . the last-wins pred picks are compare / overwrite cells , the degeneracy and forbid tests the only branches beyond the slot guards . the verdict : good -- all three faces are o ( row ) with known bounds ; nothing here wants vectorization and nothing misses .

**struct header_preds_t**: {pre, latch, n_in, n_out} (line 52).
**struct loop_shape_t**: {pre, latch, body, X, ok} (line 71).
**struct exit_edge_t**: RETIRED by the for_each_exit_edge re-face ( the flat edge id is the identity now ) .
#### `calculate_header_preds(pred_row, in_loop)` -- line 56
- summary: one sweep of the header's pred row against the loop mask: LAST in-pred is the latch candidate, LAST out-pred the preheader candidate, with counts (the exactly-one test stays client-side).
- complexity: O(|pred_row|) time, O(1) space (derived).
- strengths: last-wins discipline documented (and matches inv.hpp's find_unique_outside_pred); out-of-range preds counted as outside via the else (junk tolerance is implicit, worth a note).
- weaknesses: last-wins silently picks an arbitrary pred when the count is > 1 (the caller's job to check counts first -- stated, fine); duplicated logic with inv.hpp's finder (two spellings of the same sweep).
- style: canon (value kernel; no version_t, consistent with the family's small free functions).
- verified: s80b ( the aaf57dd coverage round : the brute last-in/last-out + counts )
#### `calculate_loop_shape(pred_row, in_loop, arm0, arm1)` -- line 76
- summary: unique latch + unique preheader + exactly one arm in / one arm out (slot order preserved in body/X assignment); terminator KIND check stays client-side.
- complexity: O(|pred_row|) (derived).
- strengths: the arm-validity logic (v0/v1 vs nb, in_loop out-of-range tolerance) is careful; the policy split (which instr ends a block = IR knowledge) is the family's factoring rule.
- weaknesses: assumes the client passes the two VALID targets (arm0/arm1 pre-filtered) -- the raw-row face would be more in keeping (the kernel tolerates junk everywhere else but here).
- style: canon.
- verified: s80b ( the aaf57dd coverage round : the brute unique-in/out + the arm split , the failure KEEPS pre/latch )
#### `collect_exit_edges(succs_rows, in_loop, skip_from, skip_to, forbid0, forbid1, out&)` -- line 106
- summary: every in-loop -> outside edge except (skip_from -> skip_to); returns false on the degeneracy (all valid slots on one outside target) or a forbidden target; the caller discards the partial list either way.
- complexity: O(V + E) time with early exit, O(1) extra beyond `out` (derived).
- strengths: the degeneracy rule and the forbidden-target paranoia are well-motivated (bypass threading, versioned preds); none_v/>= nb holes skipped; early-out returns before wasted pushes.
- weaknesses: THE flagged deviation -- an edge is a `exit_edge_t{from,to}` STRUCT, not its flat CSR index (from-block + slot); out is a std::vector<exit_edge_t>& out-param rather than a callback face or client flat storage; duplicate {from,to} pairs CAN be pushed when a row has arity >= 3 with a repeated outside target ([A,B,A] passes the distinct==2 check and pushes A twice); no version_t; no dedup guarantee documented.
- style: off -- the named exemplar of non-CSR edge identity in this family.

- resolved: -- RE-FACED as `for_each_exit_edge(succs_of_node CSR, in_loop, skip_edge, forbid0, forbid1, on_exit_edge(edge_id_t))` : the flat CSR edge id IS the identity ( arity-3 rows answer distinct ids per slot , the {from,to} struct is gone ) , the emission is the callback face -- the callback takes the FULL ` graph_ns::edge_id_t ` BY VALUE ( its index / from / to , ONE argument ; the roundtrack user 's compile failure came from this line 's old ` on_exit_edge(from, edge, to) ` spelling ) -- the skip is by edge id , and the short in_loop mask is uniformly outside ( the old push loop read in_loop[s] unguarded ). fuzzed by s71a ( the contract walk oracle + the arity-3 / short-mask / degeneracy / forbid faces ).
### opt/split.hpp -- origin: fix
The versioned-region split plan for loop unswitching (false region, region-def mask, clone bijection) + boundary-edge classification + the outside-use safety scan. Good reuse of region.hpp's flood and proper client-storage out-params in the check -- but the clone map's banner says "arithmetic instead of the vector" while the code materializes the vector, classify never returns primary_v, and edge identity is endpoint pairs (the shape.hpp disease, milder here).

**codegen ( gcc-14 -O3 + clang-19 -O3 , the g8c_transforms harness ) :** the plan is region.hpp's flood plus two mask sweeps -- gcc inlines the whole column into the wrapper ( 731 insns / 31 loops , the flood dominating exactly as the banner says ) while clang keeps calculate_split_plan a separate 959b / 262-insn body ; classify_split_edge is the pure four-way branch the harness loops 512x ( folded into the hash mul chain ) and check_split_uses a single args walk with the hphi callback inlined . the verdict : good-enough -- the o ( V + E + n_ids ) bound is the flood's own ( measured under region.hpp ) , the dead primary arm costs nothing ( a three-way compare chain ) , and the per-call seed vector allocation the catalog flags is one new / delete pair in the machine code .

**struct split_plan_t**: f_region mask, region_def mask, clone_of row, clone_base (line 67).
**enum split_edge_kind_e**: internal/break/primary/entry/outside (line 118).
#### `calculate_split_plan<version_v>(succs_rows, in_mask, seed_x, def_block_of_id, n_ids)` -- line 75
- summary: F = calculate_skip_region(seeds={X}, skip=in_mask); region_def[v] = def block inside the region; clone_of = fresh-id bijection nb + position over in-mask blocks (clone_base = nb).
- complexity: O(V + E + n_ids) time (the flood dominates), O(V + E) extra (derived).
- strengths: REUSES region_ns::calculate_skip_region instead of re-flooding (the family's reuse rule followed); the clone-bijection arithmetic (base + position is injective and disjoint at base = nb) is proven in the banner; def-block junk (none_v/out-of-range) tolerated; version_v + noexcept.
- weaknesses: the banner claims the clone map is "stated as the arithmetic instead of the vector" yet the code MATERIALIZES clone_of as an nb-sized vector (doc/code mismatch -- either say it's materialized for the client's convenience or return the arithmetic); seed wrapped in a fresh std::vector{seed_x} allocation per call; region_def is a per-id mask sized n_ids even when few ids are region-defined (fine, it is a mask).
- style: partial.
#### `classify_split_edge(in_mask, from, to)` -- line 126
- summary: pure O(1) predicate on (from, to) against the mask: internal / break / entry / outside.
- complexity: O(1) (derived).
- strengths: the four-way classification is exactly the data the client's rewriter switches on; junk endpoints fall to outside_v by the bounds checks.
- weaknesses: primary_v is NEVER returned (a dead enum arm -- the caller alone knows which break edge is the versioning edge; the comment on break_v admits it but the enum lies); the edge is identified by its ENDPOINT PAIR (from, to) rather than (block, slot) -- a block with two slots to the same outside target classifies both identically and the client cannot tell them apart (the exact hazard shape.hpp's flat-index rule exists to prevent).
- style: partial.
#### `check_split_uses<version_v>(merge_mask&, bail_ids&, uses_of_site, site_block_of, in_mask, P, hphi_face_fn)` -- line 159
- summary: sweep outside-region read sites: in-F reads of region header phis -> merge_mask; in-F reads of other region-defined ids -> bail_ids + false; outside-F reads -> through-only (remap, no bail).
- complexity: O(Σ|uses_of_site|) time, client-storage outputs (derived).
- strengths: client-storage out-params (canon); the mergeable-vs-unsound distinction (phi sees preheader value; loop values do not exist pre-loop) is the correctness core and is documented; hphi policy stays in the callback (right factoring); junk blocks/uses tolerated.
- weaknesses: hphi_face_fn has no requires-clause; bail_ids can carry duplicates when one id is read on multiple F-sites (callers likely dedup or treat as a set -- undocumented); the through-only case silently skips (no record of WHICH ids need remapping -- the client re-derives them; a remap_mask twin of merge_mask would spare that).
- style: partial.

### opt/structure.hpp -- origin: fix
The CFG structure classification, restated as lib kernels: THE STRUCTURALIZER CORE (calculate_sese_structure -- the five-step non-SESE edge removal answering the sorted removed-edge list / goto territory, the dominance and post-dominance tables, the loop stack, the subgraph stack of nesting SESE regions and the cleaned SESE graph), the loop form ladder (rotated do / bottom-tested do / guarded / catch-all for) over a natural-loop row, the if/else diamond classification over a join + barrier, and the whole-plan assembly riding the existing kernels (dominators, dominance intervals, natural loops, post-dominators, THE STRUCTURED-EDGE CLASSIFIER -- both removal rounds now filter through calculate_depth_first_intervals_given_both_dominance_intervals off the CSR, the kernel round of the author's own 4f3e07c commit: no manual per-edge loops, no get_edge_from walks, one shared caller-scratch walk buffer; the sorted removed list is a two-cursor row-order MERGE and the parent scan the O(1) ENDPOINT TEST -- no sort copies, no mask rows, no member merges). THE SPEC is the author's own five-step direction (the post-dominance / dominance-frontier structuring: a dom b AND b pdom a => a->b is a fully structured subgraph on the subgraph stack; the irreducible edges and the cross edges are removed first, structural analysis runs on the cleaned graph, the removed edges re-enter as gotos) + the minijzc C backend's structured emitter (the other repo: back/structurize.hpp + the construct walk in emit_c_impl.hpp -- the author's task in bcf2e4f, "the algo should work on nodes and edges, the CFG should be all it needs" -- and the port now done the other way too: minijzc's structurize rides THIS engine, see the plan entry): what stayed client-side is exactly the IR policy (which instrs are dead, where the test sits -- the while-vs-for split, the dead diamond's deadness), what lives here is the CFG math (row shapes, loop membership, joins, arm regions, the join/barrier floods, the SESE regions). The theory basis is the boehm-jacopini structured-program theorem (the selection + iteration constructs own the arm / body edges -- a reducible CFG is FULLY structured, no gotos) + the DREAM NDSS-2015 SESE composition (the region (a,b) with a dom b and b pdom a, nested recursively) -- the cross-edge rule is exactly "an edge none of the three dom/pdom relations can own". The three miscompile classes the emitter's fuzz caught are answered in the contract itself: a table face cannot half-emit, the banned header is the caller's walk state, every implicit-fall gate is answered before the client writes a line.

**codegen ( gcc-14 -O3 + clang-19 -O3 , the g8c_transforms harness ) :** the heaviest call chain in the group -- the form faces are leaf bodies ( calculate_loop_form a separate 1432b / 360-insn / 94-jcc twin on gcc , 1081b / 307 on clang , make_branch_face folded into the wrapper's rep loop ) while the sese core and the whole plan stay separate bodies on both compilers : calculate_sese_structure 15819b / 3261 insns / 424 jcc / 147 loops / 179 calls on gcc , 16284b / 3609 insns / 529 jcc / 110 loops / 172 calls on clang , with calculate_structure_plan another 5206b / 1063 insns / 72 calls ( gcc ) and 3256b / 789 insns / 36 calls ( clang ) on top . the five-step removal's kernel rounds , the dominance / pdom recomputation , the loop stack and the pair / member / parent scans all inline INTO that one body , the sort-based packs riding std::sort with its _Temporary_buffer machinery ( present on both ) . the verdict : good-enough -- the codegen honestly mirrors the assembly-cost note ( the pair / member scans' quadratic-plus worst IS the loop structure ) , each table pass is o ( V + E ) but there are many passes , and the 179 / 172 call counts are the answer's own table allocations -- the generic-ness price of answering the whole structure in one struct , not a codegen miss .

**struct branch_face_t**: {arm0, arm1, n_valid} (line 182).
**enum loop_form_e**: none/rotated_do/bottom_tested_do/guarded/catch_all_for (line 213).
**struct loop_form_t**: {kind, nback, latch, stay, exit_arm} (line 221).
**enum if_form_e**: none/diamond/then_only/else_only/terminal_then/terminal_else (line 350).
**struct if_form_t**: {kind, join, face, n_arm0, n_arm1, arm0_terminal, arm1_terminal, arm0_single, arm1_single} (line 359).
**enum region_kind_e**: none/chain/if/loop (line 499) -- the ADVISORY kind of a SESE region: the entry IS a loop header (the while region), else the entry branches into the region (the if / merge region), else the chain.
**struct sese_region_t**: {entry, exit, kind, n_members, parent} (line 506) -- one SESE pair (a, b); parent = the smallest strictly-containing region (the nesting stack's links).
**struct sese_structure_t<version_v>** (line 513): the sorted removed-edge list + the reason row (input-graph flat CSR ids, ascending), the cleaned SESE graph + the id trace (cleaned_edge_of), the step-2 tables (dominance intervals, immediate post-dominators, pdom intervals), the loop stack (dense loop rows, the header nesting), the dominance / post-dominance frontiers (the merge map), and the subgraph stack (regions outermost-first + the member rows) -- with dominates()/post_dominates()/is_header() as interval reads.
**struct structure_plan_t<version_v>**: the SESE answer WHOLE (sese_structure_t -- the interval rows, the loop stack, the pdom row live ONCE in it, zero copies) + layout_pos, both form tables, the irreducible mask + dominates/is_header reading straight through to the sese tables.
#### `make_branch_face(row, node_count)` -- line 192
- summary: the raw-row branch face: the FIRST TWO DISTINCT VALID targets in slot order (junk = none_v/past-the-end is not an edge); n_valid caps at 2 (0 = an exit row, 1 = a jump, 2 = a two-arm branch; an arity > 2 row arms on its first two distinct targets -- the defined raw-rows policy).
- complexity: O(|row|) (derived).
- strengths: one spelling of the Cbr-vs-Br question as pure CFG math (the emitter's own policy, now answerable off raw rows); junk tolerance is the two-tier rule (the fuzzer feeds junk rows).
- weaknesses: the cap-at-2 policy silently ignores a third distinct target (defined, but a client wanting the full arity must count itself).
- style: canon -- small value kernel.
- verified: s80d ( the aaf57dd coverage round : the first-two-distinct-valid twin , junk rows included )
#### `calculate_loop_form<version_v>(succs_of_node, natural_loop_row, layout_pos)` -- line 238
- summary: the header's form by the ladder: rotated (nback==1, the latch IS a header branch arm, the other arm leaves), bottom-tested (nback==1, the latch's branch closes on the header, the latch is the layout-last member), guarded (one arm stays and IS the body's first layout member, one leaves -- the while-vs-for split is IR policy, the client's), catch-all (a row exists, no exact form; exit_arm answers none_v by contract), none (the row is empty: not a header, or an irreducible cycle -- no row exists for those at all). The self edge is a back edge for the row's existence (loop.hpp's own rule) but never a census member (the emitter's rule): a lone self-loop answers [h] with nback==0 -> catch-all.
- complexity: O(|L| x arity) for the census + O(|L|) per ladder test, O(1) space (derived).
- strengths: the exact-claim ladder of the reference consumer, one kernel; junk slots are not edges everywhere; layout_pos short-mask reads unplaced (the forms that need a position fall to catch-all); the row is loop.hpp's own face (the caller passes the existing kernel's output).
- weaknesses: the membership test is a linear row scan per query (a mask would be O(1); the caller usually HAS the mask); the row's header is trusted from row[0] (stated, but a header/row mismatch is silent UB).
- style: canon.
#### `calculate_if_form<version_v>(succs_of_node, guard, join, barrier, uninit_arm0, uninit_arm1)` -- line 378
- summary: the guard's diamond: both arm masks as forward floods avoiding the join (the immediate post-dominator, dom.hpp's output as a param) and the barrier (the enclosing loop headers -- a jump to an enclosing header is the loop's own restart, not part of either arm); none on <2 distinct arms / no join / self-join / arm overlap / guard wrap-around / both arms empty; terminal_then/else on a closed arm region (no valid edge leaves it); then_only/else_only on an empty arm (the implicit fall -- the client still gates that the construct's next text IS the join); diamond on both arms real and disjoint; the arm0/1_single flags answer the dead-diamond SKELETON (one member, every edge -> the join; the deadness is the client's). The masks are node_count-sized client storage, cleared then filled.
- complexity: O(V + E) time (two floods + the closed/single scans), the shared work stack O(V), client storage for the masks (derived).
- strengths: the arm flood is the region.hpp cut math (the same flood the skip-region kernel runs -- stated in the banner); the contract bakes the emitter's three miscompile lessons into answers (the implicit-fall gate is answered by the empty-arm kind BEFORE any client emission); junk slots are not edges.
- weaknesses: the arm flood is hand-rolled here (a private work-stack DFS) where region.hpp's calculate_skip_region is the same walk -- the ledger's tier-B hand-rolled-worklist disease, one more spelling; one vector allocation per call (the work stack); the masks stay filled on the overlap/wrap bails (documented, but the caller must not read them as classification).
- style: partial (the flood should ride region.hpp).
#### `calculate_sese_structure<version_v>(succs_of_node, entry_node)` -- line 587
- summary: THE STRUCTURALIZER CORE, the author's five-step non-SESE edge removal, every removed edge its OWN input-graph flat CSR id (the commit face), ALL the edge filtering THROUGH the structured-edge classifier kernel (calculate_depth_first_intervals_given_both_dominance_intervals -- the walk reads the CSR rows, every callback answers (from, edge, to, structured), no manual per-edge loops, no get_edge_from binary-search walks, ONE caller-owned walk scratch buffer re-zeroed between the rounds) : ( step 0 ) the clean CSR over the valid slots with the id trace (junk slots own their ids but are not edges) ; ( step 1 ) remove and log all irreducible edges from the func entry -- THE KERNEL ROUND over the FULL graph with its full-graph dominance AND post-dominance intervals (the honest full-graph pdom feeds the kernel even though the round consumes only the back-edge flag -- no lie in the API), entry-first (the never-reached nodes ride as secondary roots in id order), every back edge whose structured flag answers false (the DFS-ancestor target does not dominate its source) is removed by its cleaned id straight off the CSR callback ; ( step 2 ) identify dominance and post-dominance on the step-1-cleaned rows -- THE RECOMPUTATION IS THE POINT (the author's own question, ruled) : removing the irreducibles only GROWS the dominance (they are cycle edges -- no entry path rides them, so the dominance is monotone under the removal and edges the first tables called cross can answer a dom b on the cleaned tables -- one-shot removal with the first classification would OVER-REMOVE, more gotos than needed) while the post-dominance moves outright (a row emptied by step 1 IS a new exit, the join faces change) -- so the cross-edge round MUST read the recomputed tables, and the cleaned post-dominators root at the CLEANED exit rows (the two-entry irreducible cycle's repair depends on it), none_v = reaches no exit, an exit answers pdom[exit] = exit (the virtual-exit self-root convention) ; ( step 3 ) identify the natural loops -- the loop stack : loop.hpp's dense rows over the cleaned preds + the step-2 intervals, plus the header nesting ; ( step 4 ) remove and log all edges that violate the SESE condition -- THE KERNEL ROUND AGAIN, the same walk re-run over the CLEANED rows with the step-2 tables, every edge class (tree/back/cross/forward) read uniformly: the structured flag false = a cross edge answering NONE of the three relations (a dom b -- the forward edge: a chain step, a branch arm, a loop body entry; b dom a -- the back edge: the loop closure; b pdom a -- the join edge: the merge return) = the goto territory (after step 1 every back edge answers true -- the loop back edges -- the uniform read keeps the round honest) ; ( step 5 ) the outputs : the sorted removed list (input ids ascending, the reason row: 1 = step-1 irreducible, 0 = step-4 cross edge) -- the two removal masks walked in ROW order ( = flat id order, both traces monotone ) and MERGED in one pass (the ids pairwise distinct across the rounds -- no sort, no copies , replacing the previous idx-sort-rebuild three-copy dance) , the cleaned SESE graph (the node set unchanged, the valid slots minus the removed ids, cleaned_edge_of tracing every kept edge back to its input id -- both packing rounds BY ROWS, the row owns its `from` for free) and the SUBGRAPH STACK : the SESE regions (a, b) with a dom b and b pdom a -- the candidate pairs (a, pdom(a)) (the join table IS the structure source) plus every remaining edge's pair (subsumed, deduped), the members = every x with a dom x and b pdom x -- THE DOM-SUBTREE RUN , the kind row ADVISORY (the entry-is-a-loop-header -> loop_v, else the entry branching two distinct member targets -> if_v, else chain_v; a loop nested deeper does not claim the region -- the aa13 diamond wrapping the rotated loop answers if_v, its loop rides the LOOP stack), outermost-first (member count desc, (entry, exit) tiebreak) with the parent links (the smallest strictly-containing region -- THE ENDPOINT TEST 's fix : contains ( j , i ) iff a_j dom a_i AND b_j pdom b_i ( the OUTER exit post-dominates the INNER exit , transitivity both ways : the inner entry / exit are themselves members of both rows ) , two O(1) interval tests replacing the linear member-merge per candidate pair ).
- the cross-edge ruling (the references' face, standing): the literal per-edge reading (a dom b so b must pdom a, no exemptions) would gut every if-else (BOTH arm edges fail it) and every while (the body entry fails it) -- against the boehm-jacopini basis (selection + iteration own their arm / body edges; reducible flow is FULLY structured) and the DREAM NDSS-2015 SESE composition -- so the rule fires ONLY on the edges none of the three relations can own (the author's own "irreducible edges and cross edges" phrase, formalized); the kernel's is_structured predicate (search.hpp) now spells exactly this and NOTHING more -- the fourth face (u pdom v) was ruled out there, see the kernel's entry.
- complexity: O(V + E) per table pass ; the pair scan pays Σ subtree sizes + Σ m log m ( the dom-subtree runs -- worst a wrapping region still walks nb , typical CFGs walk arms and bodies , never the whole graph per pair ) ; the parent links O(regions^2) worst with O(1) endpoint tests ( was O(regions^2 x members) linear merges ) -- the honest remaining worst is the outermost-region member run , the fix 's own limit.
- strengths: the author's five steps verbatim as one kernel, BOTH removal rounds through the one family classifier off the CSR (the kernel's structured flag IS the three-relations rule and the back-edge split -- one predicate, one truth, the is_superset_interval_of_fn factory spelling it); the caller-scratch walk discipline (one 3n buffer re-zeroed between the rounds, the round-1 interval scratch one 4n buffer -- no per-round allocations, the sort's three copies and the parent-scan's mask rows deleted); the id trace (edge1_of / edge2_of / cleaned_edge_of) keeps the removed list in the INPUT graph's id space through both removal rounds -- parallel arcs answer their own ids; the step-1-created exits flow into the step-2 post-dominators (the two-entry irreducible cycle repairs into a diamond -- the goto list answers EXACTLY what could not be structured); reducible flow (the aa13 flagship, the guarded while) answers ZERO removed edges -- fully structured, no gotos, the boehm-jacopini face; the loop-vs-SESE stack split is stated (the SESE stack composes ifs and chains, the loop stack owns the whiles); THE RECOMPUTATION RULING is now baked into the banner (the step-2 monotone-dominance argument: one-shot removal over-removes).
- weaknesses: the pair/member scans are quadratic-plus in the worst case (the honest todo); the advisory kind reads the RAW rows for the branch test while the members read the step-2 tables (two table faces in one answer, stated but subtle); the pdom-interval singleton convention (a node that reaches no exit post-dominates only itself) is the no-exit ruling -- vacuous-truth semantics were rejected (a while(true) region would claim everything pdoms everything), the ruling is stated in the banner but it IS a ruling, not a theorem.
- style: partial (the assembly cost + the pair-scan worklist face).
- verified: s80d ( the aaf57dd coverage round : the removed-list discipline + the cleaned-vs-input multiset + the canonical reducible family 's empty goto list + the pdom table vs dom.hpp 's reference )
- resolved: the member-scan todo ( the dominator-forest preorder containment -- delivered as the entry-time run walk ) and the parent-scan cost ( the endpoint test ) -- the s72c oracle green on both , 200-iter two-seed rounds.
- verified: the s72c whole-plan differential over the brute five-step oracle (the entry-first brute DFS irreducibles, CHK dominators + reversed-fixpoint post-dominators on the cleaned rows, the brute loop rows, the brute cross-edge violators, the sorted removed list with reasons, the cleaned rows + the trace, the pair / member / parent / kind tables) + the pinned shapes (the aa13 fully-structured diamond+loop, the two-entry irreducible repair, the guarded while, the degenerates) -- the kernel-based rounds byte-identical to the manual loop they replaced ( 200+100+100 iters + a 30-iter ASAN round on the refactored core , ~2.7M checks ).
#### `calculate_structure_plan<version_v>(succs_of_node, entry_node, layout_order)` -- line 1083
- summary: THE FIX -- the structure comes from the SESE plan first: calculate_sese_structure answers the tables (the dominance and post-dominance of the step-1-cleaned graph, the loop stack, the subgraph stack, the sorted removed list), and the form tables ride on top of it -- the loop forms over the SESE loop rows (the census still reads the RAW rows: the removal never touches a natural-loop back edge, so the ladder's own reads stay true), the if forms over the RAW two-arm guards with the SESE join table (the step-2 pdom) and the SESE loop rows as the barrier (the enclosing-headers CSR built once, the per-guard mask copy), the layout positions (the client's emission order; unlisted blocks answer unplaced, the position-needing forms fall to catch-all), and the irreducible mask over the step-1 removed edges' endpoints (the blocks of the cycles no loop row covers -- the goto territory). NOTE the semantic shift vs the pre-SESE plan: interval_* is now the CLEANED graph's dominance (identical on reducible graphs, the SESE truth on the partial ones). THE CONSUMER (the minijzc port): the C backend's back/structurize.hpp rides THIS kernel -- see the minijzc note at the plan entry's verified line.
- complexity: the SESE core's own + O(V x arity) for the form tables; several vector allocations (derived).
- strengths: the assembly is a straight line of the lib's own kernels (the "use existing things" instruction followed literally); the raw-row junk discipline is packed ONCE at the SESE core's clean CSR; the irreducible face rides the step-1 classifier (no second DFS); the whole plan is differential-fuzzed against the brute five-step oracle.
- weaknesses: the if-form barrier is rebuilt per guard (an O(nb) clear-and-fill over a reusable vector -- fine for a table, a mask CSR would be tighter). THE COPIED-TABLE DEBT IS PAID: plan.interval_*/plan.loops/plan.pdom no longer exist -- the tables live once in the sese answer and the accessors read through (the four copies died with the fields).
- style: partial (assembly cost).
- verified: the s72c round () -- the whole-plan differential vs the brute five-step oracle, the junk rows through every classifier, the pinned shapes (the rotated aa13 diamond, the two-entry irreducible repair, the guarded while, the self-loop, the degenerates), battery 12 suites 0 failed, fuzz slices 0 fails ( 200 + 2x100 + 30 iters + a 30-iter ASAN round on the kernel-refactored core ), strict warnings 0 at -O2. THE MINIJZC PORT : back/structurize.hpp now rides THIS engine ( calculate_sese_structure -- the cleaned tables + the goto0/goto1 arm masks off the removed list , the whole sese answer moved onto the plan , zero copies ) and the emitter 's label precompute extends by the goto list ( a removed edge into a loop header is a second entry -- it demands the label or the audit falls back flat ) ; gates on the ported tree : units 6507/0 , selftest 208/0 , fuzz 100@601 + 200@801 + random-cfg 120@4101 + kernels 2500 all clean , the 9001 native window 's single seed-9020 mismatch pre-exists on the baseline binary ( a trap-order divergence , identical behavior ).

### opt/vn.hpp -- origin: fix
Dominator-scoped value numbering (const/phi/bin keys, scoped table with three flat payload stores, taint rule for phi congruence). The scoped-table engineering is the family's best flat-arena work, and the traversal itself rides base.hpp's shared for_each_dom_scoped_block (the frame stack and the four arena marks are the walk's); the costs are linear table scans, a taint rescan that is quadratic in phi-dense blocks, and a second spelling of the mixed sort key.

**codegen ( gcc-14 -O3 + clang-19 -O3 , the g8c_transforms harness ) :** both compilers keep value_number a separate body ( gcc 5305b / 1127 insns / 47 loops / 103 vec , clang 4618b / 1072 insns / 32 loops ) -- the four-arena scoped table with the linear first-match scans and the phi taint rescans all inline into it ; gcc calls the shared for_each_dom_scoped_block comdat ( the base.hpp entry's reuse realized as ONE called body ) while clang inlines the walk entirely . the taint rescan ( quadratic in phi-dense blocks , the catalog's flag ) is visible as the per-candidate sites-of-block re-walk loop , and mixed_sort_key folds to register math inside the wrapper's rep loop ( no call , no table ) . the verdict : good-enough -- the o ( S x |table| ) linear-scan cost is the loop shape , the arena truncations are the watermark resizes , and the absent hash key is the generic-ness price the banner owns ( no escape hatch compiled in on either compiler ) .

**struct vn_site_t<version_v>>**: {tag, dst, op, c, flags(comm)} per site (line 67).
**struct vn_result_t<version_v>>**: {ren, keep, hits} (line 76).
**struct vn_op_t**: keyed operand {is_const, val} + sort_key + == (line 85).
#### `value_number<version_v>(n_vars, dominator_tree, sites_of_block, site_info, args_of_site, preds_of_site, const_mask, const_val)` -- line 97
- summary: the shared scoped dom preorder (base.hpp's for_each_dom_scoped_block) with a watermark-scoped table (the marks = the four arena sizes, captured by the walk at every push, the leave resizing all four back); per site: const -> first-const-with-value match; phi -> resolved incoming map + pred row + taint rule (no mutual reference among the block's phi sites, hit-dropped included); bin -> keyed operands (const table, absent -> const 0 historical encoding), commutative pair swap by mixed sort key; hits rename onto the surviving def and drop the site.
- complexity: O(S x |table|) for the linear scans + taint rescans O(|table candidates| x |block's phi sites| x args) worst -- quadratic in phi-dense blocks; O(table + payloads) space, all flat (derived; banner states the discipline, not a bound).
- strengths: one flat arena per payload family (phi_args/phi_preds/keyed) truncated together by the walk's four frame marks -- the single-arena canon done properly, and the walk itself is shared with mem.hpp now; the taint rule's site-rows-not-table subtlety is documented with its reason; scratch resize-on-miss keeps payloads from leaking; resolve grows through ret.ren (canonical representative keying); absent-operand-as-const-0 is flagged as the historical bit-exact encoding; version_v + MJZ_CX_FN noexcept; iterative (no recursion).
- weaknesses: table lookups are LINEAR first-match scans (no hash/sorted key -- O(S x T) total, worst O(S^2)); the taint check re-scans sites_of_block[b] and its arg rows for EVERY candidate entry (quadratic when a block has many phis); vn_op_t::sort_key and mixed_sort_key are two spellings of one discipline -- drift risk; resolve has no path compression (chains are acyclic by the dom-preorder construction, but neither the invariant nor a guard is stated -- ren.hpp capped its twin); keep is char-per-site.
- style: partial -- strong data discipline and the shared walk; the scans stay hand-rolled.
#### `mixed_sort_key(n_vars, const_mask, const_val, v)` -- line 315
- summary: the orderable operand tag: absent -> 0; known const -> (1<<63) ^ value (consts sort after every var id, by value); else the var id.
- complexity: O(1) (derived).
- strengths: the discipline is documented as THE canonicalizer key shared with vn's bin keying; pure value function.
- weaknesses: duplicates vn_op_t::sort_key's arithmetic (line 88) -- two spellings, one meaning.
- style: partial (duplication).
- verified: s79d ( the aaf57dd coverage round : the absent/const/var triple , direct )

### opt/alllib.hpp -- origin: fix
The opt-family include aggregator: ~29 `#if __has_include(...)` guards over base/mark/vn/sccp/cfg/inv/ren/shape/route/alias/mem/interval/ai/ipa/equi/liveness/layout/escape/dse/cse/region/linform/divcert/census/edge/split/fix/hoist/apply. No functions, no style content beyond the guard pattern itself.

**codegen ( gcc-14 -O3 + clang-19 -O3 , the g8_alllib / g8_alllib_full probe ) :** the aggregator is compile-time cost only , and the standalone include WALLS on both compilers -- a TU with just opt/alllib.hpp + a no-op main dies at structure.hpp:779 / 782 ( calculate_dominance_frontiers_given_dominators lives in ../idf.hpp , which the aggregator's set never pulls : the include set is not self-contained , the same two errors on gcc and clang ) ; behind the graph umbrella's front matter ( graph/alllib.hpp , whose cd.hpp includes idf.hpp -- the frontier kernels' home ) the whole family compiles in 9.6 s wall on gcc and 5.6 s on clang ( vs 0.14 s for an empty baseline TU ) and the emitted code is baseline-identical -- .text 1326b ( gcc ) / 1344b ( clang ) against the empty TU's 1209b , the ~120-byte delta static guards , every template uninstantiated . the verdict : the aggregation price is parse / instantiate-on-demand wall time alone ( honest for an include-only face ) , but the standalone-include wall is a real miss -- the missing idf.hpp dependency is the one codegen-relevant defect this round found in the family .

- the files that originate IN FIX (don't exist in main) are:

biconnect.hpp, bits.hpp, constraints.hpp, cut.hpp, dependence.hpp, distances.hpp, euler.hpp, flow.hpp, inverse.hpp, layout.hpp, lcm.hpp, lcssa.hpp, matching.hpp, mst.hpp, opt/* (whole dir), pressure.hpp, rmas.hpp, schedule.hpp, shrinkwrap.hpp, ssa_debug.hpp, ssa_opt.hpp, ssa_rename.hpp, use_lists.hpp, test/*

- The files that originate in MAIN (author style, but may have been modified in fix):

algo.hpp, alllib.hpp, base.hpp, bdeps_query.hpp, bijective.hpp, cd.hpp, color.hpp, csr.hpp, deps_query.hpp, dijkstra.hpp, dom.hpp, dot.hpp, dsu.hpp, idf.hpp, loop.hpp, optimize.hpp, rdeps_query.hpp, reach.hpp, scc.hpp, search.hpp, toposort.hpp, ssa.hpp, ssa_destruct.hpp, stated_query.hpp, udeps_query.hpp

