# UX substrate report — Task 1-a: `graph/base.hpp` + `graph/csr.hpp`

Tester: contextless first-time user. Nothing but the two assigned headers (+ the headers
their include chains pull in) was opened. No tests, no usages, no other docs were read.

**Setup.** `mjz_lib/graph/QUICKSTART.md` (the documented entry doc) **does not exist** —
the only QUICKSTART.md in the repo lives under `graph/test/`, which is off-limits.
A first-time user therefore starts with **zero documentation**; everything below was
discovered by reading the two headers only. Include path from
`mjz_lib/test_users/ux/usage_substrate.hpp` had to be spelled
`#include "../../graph/base.hpp"` / `"../../graph/csr.hpp"` (true relative, no `-I`).

**Program**: `mjz_lib/test_users/ux/usage_substrate.hpp`, entry `inline int ux_substrate()`.
**Result: `g++ -std=c++2a -O2 -g -w` compiles; 126/126 checks pass, exit 0.**
ASan build also clean (that clean run is how pitfall #7 below was diagnosed).
Iterations: 2 compile-fix rounds + 1 runtime-debug round (3 total).

## Per-face UX table (main public faces actually driven)

### base.hpp
| Face (line) | Where found / inferable? | What I had to try | Verdict |
|---|---|---|---|
| `range_bijective_inv` (82) | signature + defaulted `version_v` plain | nothing — works with plain vector | easy |
| `make_view_vector_range` (95/123), `to_index_vec` (130), `make_index_vector_range` (135) | obvious | nothing | easy |
| `is_superset_interval_of_fn` (141) | lambda factory, two lvalue range args | first expectation WRONG: begin==0 is "empty" sentinel (see pitfall 6) | ok |
| `basic_iota_forest_t` (156) | aggregate, 2 members | `basic_index_range_t` is NOT in `graph_ns` → needed `using mjz::basic_index_range_t;` (pitfall 2) | ok |
| `word_call_stack_t` push/pop/sized_*/abs_*/frame/object APIs (164-290) | all members public, comments minimal | hand-traced rel-vs-abs offsets; `push_frame` returns relative, `abs_push_frame` absolute | ok/hard |
| `basic_dedup_worklist_t` (292) | obvious push/pop_next/size | both template args must be spelled: `<ver_t{}, vector<u_t>>`; then assign `.data` | ok |
| `basic_once_worklist_t` (343) | obvious | `push` never checks `is_full` (pitfall 12) | ok |
| `make_zeros_view` (378) | obvious | nothing | easy |
| `generic_index_range_placeholder_t` (384) | alias with comment "NOT A REAL TYPE ARG" | deliberately not driven — documented trap | n/a |
| concepts (`usable_*_range_c` etc.) | readable, version param is a phantom | noted that they force random-access+sized ranges | info |

### csr.hpp
| Face (line) | Inferable? | What I had to try | Verdict |
|---|---|---|---|
| `edge_id_t`/`bi_edge_id_t`/`weighted_edge_id_t`/`weighted_bi_edge_id_t` + `with_pred`/`with_weight`/`succ`/`pred`/`bi`/`weighted`/conversions (36-140) | aggregates, fields obvious | every use needs `<ver_t{}>` (and `<ver_t{}, T>`); conversions are `explicit` → `static_cast` | easy once seen |
| `basic_forest_t` core: counts, `edges`/`nodes_index`, `begin_of_node(_range)`, `node_index_range`, `get_toes_of(_index_range)`, `get_node_basic_index_range`, `get_row_of`, `*_transform` adaptors, `basic_index_range()`, `index_range()`, `edge_range`, `joined_edge_range`, `get_edge_of`, `range`/`rrange`/`range_re`/`rrange_re` (158-379) | names mostly guessable after you accept "toes"=targets | template args `<ver_t{}, T>` have NO defaults (only alias `traversal_result_t<>` does) | ok |
| lookups `get_edge_to/_from/_from_to` + `_opt` guarded versions (381-414) | `_opt` suffix clear | `_opt` variants guard junk; plain `get_edge_from_to` is an unchecked deref | ok |
| predicates `invariant`, `is_graph`, `is_canon_graph`, `is_sorted_unique_graph`, `is_undirected_graph`, `is_canon_undirected_graph` (206-301) | semantics from names only partially | `is_canon_graph` defaults `can_have_equal_edges=true` but `is_sorted_unique_graph` defaults false — aliases disagree (pitfall 19) | ok |
| `batchy_range`/`cyclic_range`/`acyclic_range` + static `batchy_range_filter` (416-431) | filter semantics `[min,max)` inferable | I first miscomputed half-open bounds myself | easy |
| `make_inv`/`make_inv_bij`/`make_inverse_to_normal_bij`/`make_normal_to_inverse_bij` (433-466, 1007-1030) | "inv" = transpose, guessable | bool flag direction needed hand-trace | ok |
| transform family: `transform`, `inv_transform`, `*_node_only`, `*_edge_only`, `transform_remap`, `compress_nodes`, `filter_edges` (468-620) | requires-clauses actually list the callback shapes — helpful | `transform_node_only` does NOT remap targets (pitfall 9); `compress_nodes` keep-none → 1 node (pitfall 8) | ok/hard |
| `canonicalize`/`graphize` (622-660) | requires-clause tells you T must be vector-like | mutating member functions — surprise for a "const-looking" API | ok |
| free builders `make_basic_forest`, `filtered_range_of_range`, `filtered_make_basic_forest`, `make_edgeless_view/graph/view_of` (666-744) | obvious | `make_edgeless_view` returns a view-backed forest — nice | easy |
| `make_basic_inv_forest_callbacked` (746) | requires-clause enumerates all 5 callbacks exactly | 7 positional args, all void-noexcept callbacks; order only from the declaration | ok |
| `make_basic_undirect_forest_from_directed` 3 arities + full callbacks (799-867) | overloads resolve by arity | doubling semantics + `(old,new,inv)` triple needs tracing | ok |
| `make_basic_inv_forest`/`filtered_make_basic_inv_forest` both arities (868-898) | obvious wrappers | filtered variant exists precisely because the plain one is unguarded (pitfall 7) | easy |
| `map_basic_forest_edges_data` / `map_make_basic_inv_forest_edges_data` (905-978) | `<version, T>` order readable | must spell BOTH template args explicitly (pitfall 4); silent OOB (pitfall 7) | hard |
| `map_make_basic_inv_forest_edges_bijection` both arities (980-1039) | readable | 3-arg overload has NO default version, 2-arg one does — must write `<ver_t{}>` for one and not the other (pitfall 3) | hard |
| `make_forest_given_parents` / `_includes` (was `_inludes` , renamed this round) (1063-1105) | clear | **compile fail**: leading non-defaulted, non-deducible `version_v` → `<ver_t{}>` mandatory (pitfall 3); children come out in reverse order (quirk) | hard |
| `graph_from_sparse_id_edges_t` ctor + `get_index_of`/`checked_get_index_of`/`get_var_of` (1107-1190) | requires-clause lists the 4 callbacks | 5 positional args incl. 2 callbacks you may not want; `get_index_of` returns `size()` on miss (pitfall 10) | ok |

Degenerate shapes driven: empty forest, `traversal_result_t<>` default, edgeless 0/1/3
nodes, lone-node self-loop (counts as undirected!), junk edge indices (999), malformed
`nodes_index`, keep-none compression, out-of-range targets, -1 mapping holes.

## Pitfalls (the valuable output)

1. **Missing quickstart.** `mjz_lib/graph/QUICKSTART.md` promised by the docs does not
   exist; only `graph/test/QUICKSTART.md` (forbidden). First-time UX starts at zero.
2. **`basic_index_range_t` is not in `mjz::graph_ns`** (base.hpp:157, 188; csr.hpp
   everywhere). It lives in `mjz` via `../ring.hpp`→`versions.hpp`, outside the graph
   directory, and `base.hpp` imports `uintlen_t`/`version_t`/… (base.hpp:32-37) but NOT
   it. The library's own unqualified uses only resolve through instantiation-time ADL, so
   it *looks* local but a user's unqualified use fails: `'basic_index_range_t' was not
   declared … did you mean 'mjz::basic_index_range_t'?`. Fix: `using mjz::basic_index_range_t;`.
3. **Non-deducible leading `version_v` without default** — `make_forest_given_parents`
   (csr.hpp:1100), `make_forest_given_parents_includes` (csr.hpp:1063),
   `map_make_basic_inv_forest_edges_bijection` 3-arg (csr.hpp:981): every call needs
   `<version_t{}>` or deduction fails with `couldn't deduce template parameter 'version_v'`.
   Inconsistent: the 2-arg bijection overload (csr.hpp:1032) DOES default it.
4. **`<version, T>` both-explicit trap** — `map_basic_forest_edges_data` (csr.hpp:905),
   `map_make_basic_inv_forest_edges_data` (csr.hpp:935): because `version_v` is defaulted
   *ahead* of a real type param, `f<int>(...)` misbinds; must write
   `f<version_t{}, int>(...)`.
5. **Class templates have no defaults**: `basic_forest_t<ver_t{}, T>`, worklists,
   `graph_from_sparse_id_edges_t<ver_t{}>` — only the alias `traversal_result_t<>`
   (csr.hpp:663) is defaulted. Version spelling `version_t{}` is a guess that works.
6. **`is_superset_interval_of_fn` begin==0 sentinel** (base.hpp:149-150): intervals
   legitimately starting at 0 read as "empty". Undocumented; my first check failed on it.
7. **Silent heap corruption in `map_make_basic_inv_forest_edges_data`** (csr.hpp:770-773):
   `nds[edge]++` with `edge >= node_count` writes past `nodes_index` (span OOB). No
   requires-clause, no assert, no filter — unlike its sibling
   `filtered_make_basic_inv_forest` (csr.hpp:883) which filters first. My first run
   aborted with `munmap_chunk(): invalid pointer` (delayed detection — buffered stdout
   made it look like an unrelated check). Diagnosed and proven with `-fsanitize=address`.
   Same unguarded pattern also in `make_basic_inv_forest_callbacked`/`make_inv` if fed
   out-of-range targets.
8. **`compress_nodes` keep-none → ONE empty node, not zero** (csr.hpp:553
   `new_to_old = vector(++new_count, -1)`): `++` runs even when nothing was kept.
9. **`transform_node_only` does not remap targets** (csr.hpp:474-487): name suggests
   "just permute nodes" but target ids keep OLD numbering — result can be a non-graph.
10. **`get_index_of` returns `size()` on miss** (csr.hpp:1174-1177), not a sentinel;
    `checked_get_index_of` is the guarded twin with `-1`. Misleading pair.
11. **`get_edge_from_to` is an unchecked deref** of `get_edge_from_to_opt` (csr.hpp:390):
    junk index → UB, while the `_opt` twin is guarded.
12. **`basic_once_worklist_t::push` never checks `is_full`/bounds** (base.hpp:350-355):
    `at_(tail++)` and `at_(index)` silently go OOB; `is_full()` exists but the caller
    must remember to ask.
13. **Naming hazards**: "toes" = row targets; `make_inv` = transpose; `basic_forest_t`
    is a general CSR *graph* (comment "the densest way i know to pack a graph");
    `make_forest_given_parents_inludes` — public API misspelled "includes" (renamed to `_includes` this round);
    trailing-underscore members (`transform_impl_`, `at_`, `ring_`) are effectively
    internal but public.
14. **Unary-plus idiom in contracts**: requires-clauses invoke callbacks as
    `edge_mapping(+old_edge, +new_edge)` — callbacks must take `edge_id_t` **by value**;
    taking `const&` also works, but the idiom is undiscoverable without parsing `operator+()`.
15. **Include chain escapes the public dir**: `base.hpp` pulls `../releasers.hpp`,
    `../ring.hpp`; `csr.hpp` pulls `../optional_ref.hpp` — all outside `mjz_lib/graph/`,
    where the `MJZ_CX_FN`/`MJZ_EXPORT` macros and `version_t`/`basic_index_range_t` live.
    The graph headers are not self-contained as a directory and the macro meanings are
    invisible to a header-only reader.
16. **`make_forest_given_parents` children land in reverse order** (csr.hpp:1091-1096,
    pre-decrement fill) — output order quirk, easy to mis-verify by hand.
17. **`is_canon_graph` vs `is_sorted_unique_graph` opposite defaults** (csr.hpp:232 vs
    236: `can_have_equal_edges` true vs false) — two names for the same predicate with
    contradictory defaults.

Positives worth keeping: requires-clauses on callback-taking faces enumerate exact
callback shapes and made the callbacked builders usable; concepts rejected wrong range
categories loudly; guard faces (`*_opt`, `checked_*`, `filtered_*`) are consistently
suffixed; aggregates + designated init make constructing graphs straightforward.

## Final compile/run result

```
g++ -std=c++2a -O2 -g -w /tmp/ux_substrate.cpp -o /tmp/ux_substrate && /tmp/ux_substrate
→ 126/126 checks PASS, 0 FAIL, exit 0   (ASan build: clean, exit 0)
```
