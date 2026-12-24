# UX report — opt graph family (Task 2-f)

Tester: contextless first-time user. Only the eight assigned headers (plus the
graph headers their include chains pull in: `graph/csr.hpp`, `graph/base.hpp`,
`graph/dsu.hpp`, `graph/dijkstra.hpp`, `graph/toposort.hpp`, `graph/opt/base.hpp`,
`graph/opt/rmas.hpp`, `graph/opt/flow.hpp`) were read. No tests, no fuzz, no web.

Deliverable: `mjz_lib/test_users/ux/usage_opt_graphs.hpp` — 104 PASS/FAIL checks,
all passing. Two-TU include + link check also clean (208/208, no ODR errors).

Compile iterations: 1 deliberate error-harvest probe (namespace guesses + signed
weights), then the usage program compiled **clean on the first attempt** and has
needed zero compile fixes since; the only two runtime FAILs (checks 4, 27) were
my own hand-trace/brace mistakes, fixed and re-verified.

## Per-face UX table

Legend: found = where the face is declared; infer = could the call spelling be
reconstructed from the header alone; verdict: easy / ok / hard / painful.

### mst.hpp (6 faces, 11 checks)
| face | found | infer | what I tried | verdict |
|---|---|---|---|---|
| `calculate_minimum_spanning_forest_kruskal(_events)` | mst.hpp:71 / 304 | yes — comment + requires-clause spell the callbacks | unqualified + `mjz::graph_ns::` both fail; `mjz::graph_ns::opt_ns::` works | ok |
| `calculate_minimum_spanning_forest_prim(_events)` | mst.hpp:130 / 319 | yes | same | ok |
| `calculate_minimum_spanning_forest_boruvka(_events)` | mst.hpp:212 / 336 | yes | same | ok |
| `minimum_spanning_forest_result_t` | mst.hpp:64 | fields `.total` `.edges` commented | `auto` everywhere | easy |

version_v deduces from the `basic_forest_t` argument on all six; never had to
spell `version_t`. Weights: `edge_id_t` callback (events) / sized range (range).

### flow.hpp (6 faces, 9 checks)
| face | found | infer | tried | verdict |
|---|---|---|---|---|
| `calculate_maximum_flow(_events)` | flow.hpp:282 / 524 | mostly; `(source, sink, graph, …)` — graph is NOT first | started writing `graph` first | ok |
| `calculate_st_min_cut(_events)` | flow.hpp:314 / 538 | yes | — | easy |
| `calculate_min_cost_flow(_events)` | flow.hpp:362 / 553 | yes; `flow_limit` sentinel `uintlen_t(-1)` must be passed explicitly on the events face | `none_v` for the limit | ok |
| `max_flow_result_t` / `st_min_cut_result_t` / `min_cost_flow_result_t` | 59 / 308 / 356 | fields commented | — | easy |

### matching.hpp (10 faces, 18 checks)
| face | found | infer | tried | verdict |
|---|---|---|---|---|
| `calculate_maximum_bipartite_matching(_events)` | 556 / 139 | requires-clause is explicit **but** demands exact `uintlen_t` returns | lambda returning `size_t`-ish would fail `std::same_as<uintlen_t>` | hard-ish → ok once `-> uintlen_t` added |
| `calculate_maximum_bipartite_matching_kuhn(_events)` | 574 / 215 | same shape | same | ok |
| `calculate_bipartite_minimum_vertex_cover` | 265 | yes; rows as a plain range | — | easy |
| `calculate_maximum_matching(_events)` (blossoms) | 592 / 462 | yes; “graph must be symmetric” stated at 321 | built symmetric rows | easy |
| `calculate_minimum_path_cover_dag` | 503 | mostly; the `paths` field is a `traversal_result_t` — needed csr.hpp to read it (`node_count()`, `get_toes_of`) | — | ok |

### cut.hpp (12 faces, 22 checks)
| face | found | infer | tried | verdict |
|---|---|---|---|---|
| `calculate_global_min_cut_undirected(_events)` | 94 / 653 | yes; symmetric-rows convention stated at 58-65 | signed weights rejected (`std::unsigned_integral`) | ok |
| `calculate_global_min_cut_directed(_events)` | 204 / 666 | yes | — | easy |
| `calculate_max_cut_bruteforce` | 261 | yes; `std::integral` — signed allowed here (only face in the family) | — | easy |
| `calculate_max_cut_greedy(_events)` | 311 / 680 | yes | — | easy |
| `calculate_gomory_hu_tree(_events)` + `gomory_hu_query` | 422 / 502 | yes; query asserts `u<n && v<n` | — | ok |
| `calculate_maximum_weight_closure(_events)` | 707 / 567 | name does NOT say the weights are **node** weights (indexed by node, not edge) — comment does | — | ok |

### biconnect.hpp (6 faces, 10 checks)
All easy — the header states the symmetric-CSR contract up front
(biconnect.hpp:33-37). `calculate_bridges` returns **arc** ids (both arcs of a
bridge), stated at 265-267.

### euler.hpp (8 faces, 11 checks)
All easy. The `ok=false` discipline (no partial tour) is stated at 50-53 and
held on every failure input I drove.

### distances.hpp (10 faces, 16 checks)
| face | found | infer | tried | verdict |
|---|---|---|---|---|
| `calculate_shortest_path_maybe_negative(_events)` | 78 / 345 | yes — except the unreached sentinel | had to read the body for `0x7fffffffffffffff` | ok |
| `calculate_all_pairs_shortest_paths(_events)` | 168 / 360 | row-major n*n, same sentinel issue | same | ok |
| `calculate_dag_shortest_paths(_events)` | 224 / 374 | yes; DAG asserted, negative arcs legal | — | easy |
| `calculate_eccentricities_unweighted(_events)` | 281 / 388 | yes; `none_v` documented | — | easy |

### edge.hpp (2 faces, 7 checks)
| face | found | infer | tried | verdict |
|---|---|---|---|---|
| `calculate_edge_state` | 79 | yes; aliased `out==exit_st` face documented at 74-77 | — | easy |
| `calculate_edge_readable` | 114 | yes | — | easy |

## Pitfalls (the valuable output)

1. **Namespace reach (hit first).** Kernels live in `mjz::graph_ns::opt_ns`, but
   the graph substrate (`basic_forest_t`, `make_basic_forest`,
   `traversal_result_t`, `edge_id_t`) lives in `mjz::graph_ns`. Unqualified
   calls do NOT find the kernels — ADL looks in `graph_ns` (the argument’s
   associated namespace), never in `opt_ns`. Probe errors:
   `‘calculate_minimum_spanning_forest_kruskal’ was not declared in this scope`,
   `‘…’ is not a member of ‘mjz::graph_ns’`, `‘mjz::opt_ns’ has not been declared`.
   GCC’s “did you mean mjz::graph_ns::opt_ns::…” note saved a iteration. Fix:
   `namespace og = mjz::graph_ns::opt_ns;` once.

2. **mst.hpp never states its edge-symmetry expectation — and prim disagrees
   with kruskal/boruvka on non-symmetric rows.** mst.hpp:34-63 (the whole layer
   comment) says nothing about symmetric rows, while cut.hpp:58-65,
   biconnect.hpp:33-37, euler.hpp:42-49 and matching.hpp:57-63 all STATE theirs.
   Empirically (usage checks 1-3): with one CSR arc per undirected edge
   (0-1 w1, 0-3 w4, 1-2 w2, 3-2 w3), kruskal and boruvka return the true MST
   (total 6) but **prim returns 7** — prim only relaxes out-arcs of picked
   nodes (mst.hpp:193-204), so the 3→2 arc sitting in row 3 is never seen
   before 3 itself is picked. That violates the layer’s own promise “the WEIGHT
   of the answer is the unique minimum” (mst.hpp:35-38) on that input. With
   symmetric rows all three agree (6, identical edge sets). Recorded as
   checks 1-4; the safe reading is “give mst symmetric rows”, but a first-time
   user has to discover that by experiment or by reading prim’s body.

3. **Weight-sign conventions differ face-by-face inside the opt family.**
   `std::vector<int>` weights are rejected by mst range faces
   (`std::unsigned_integral weight_t`, mst.hpp:301-302 — probe error
   `constraints not satisfied … unsigned_integral<weight_t> [with _Tp = int]`),
   by flow range faces (`detail::flow_cap_c`, flow.hpp:523, 537, 552), by
   stoer-wagner/gomory-hu range faces (cut.hpp:651-652, 692-693) — but ACCEPTED
   by `calculate_max_cut_bruteforce/greedy` (`std::integral`, cut.hpp:259-260,
   678-679), by distances (int64 conversion) and by closure (int64 node
   weights). The layer comments do say “weight_t is an unsigned integer”
   (mst.hpp:53-55, flow.hpp:47-51) — but max-cut sitting in the same file
   happily takes signed, so the rule must be re-derived per face.

4. **Sentinel values not in the interface docs.** bellman-ford / floyd-warshall
   “no path” is `0x7fffffffffffffff`, a value that appears only inside the
   function bodies (distances.hpp:91, 181, 236) — the struct comment says
   “unreached_v = no path” without the value, so testing “unreachable” required
   reading implementation bodies. Eccentricity by contrast documents `none_v`
   (distances.hpp:58-60, 274-279). Mixed discipline inside one header.

5. **Callback signatures alternate between two dialects with no cross-reference.**
   mst/distances events faces hand `edge_id_t<version_v>{index,from,to}` to the
   weight callback (mst.hpp:73-84), while flow/cut events faces hand a bare
   `uintlen_t` edge index (flow.hpp:281-290). Same family, same job (“the
   canonical triple” vs “+edge_index”) — each requires-clause must be read
   individually. All events lambdas must be `noexcept`; a plain lambda fails
   every `{ f(…) } noexcept;` clause in the family.

6. **Bipartite events faces demand exact `uintlen_t` returns.**
   `right_of_slot`/`slot_count` are constrained `noexcept->std::same_as<uintlen_t>`
   (matching.hpp:148-153, 222-227) — any near-miss return type (`unsigned`,
   `size_t`) fails; I wrote explicit `-> uintlen_t` lambdas. Junk slots
   (`r >= right_count`, none_v included) are tolerated and skipped — nice,
   and documented (matching.hpp:64-68).

7. **Empty-graph safety is per-family and undocumented.** Reading bodies to
   pick which degenerates were safe to drive: flow’s `reachable_side(entry)`
   writes `side[entry]` before any bounds check (flow.hpp:147-152) — an n=0
   graph with `source=0` is an out-of-bounds write; euler’s walkers index
   `cursors[start]` with `start=0` on n=0 (euler.hpp:111-113, 163-166). So I
   drove flow’s degenerate as two isolated nodes and euler’s as a lone node.
   mst / biconnect / matching / cut / distances degenerates are guarded by
   early returns. Nothing in any header says which is which.

8. **Naming/argument-order surprises.** flow/cut kernels take
   `(source, sink, graph, …)` — the graph is not first (flow.hpp:282,
   314, 362); bipartite takes `(left_count, right_count, …)`.
   `calculate_maximum_weight_closure` is indexed by **node** weight, not edge
   weight (cut.hpp:558-561, 705-714) — the comment says so, the name does not.

9. **(My own C++ trap, honestly not the library’s.)** Building bipartite rows
   as `std::vector<uvec>{{{}, {0}}}` (single-element nested braces) does NOT
   make two rows — brace elision built ONE row of two garbage slots, which
   drove the bipartite kernel into garbage and segfaulted the debug probe.
   Fix: spell the elements (`std::vector<uvec>{uvec{}, uvec{0}}`). First
   FAIL at runtime was this, not a library bug. Same trap lured me into a wrong
   boruvka hand-trace (check 4): on symmetric rows all three mst engines pick
   the identical set {0,3,5}.

10. **Small good things worth recording**: `version_v` always deduces or
    defaults (never had to spell it); result structs are field-commented;
    junk-slot and twin-skip rules are stated; euler’s `ok=false, no partial
    tour` held on every failure input; `none_v` is one well-defined constant
    in `opt/base.hpp:43` (note: mst/flow/cut/biconnect/euler do not include
    `opt/base.hpp` — they spell `uintlen_t(-1)` inline instead; harmless but
    two dialects for the same idea).

## Final compile/run result

```
g++ -std=c++2a -O2 -g -w /tmp/ux_opt_graphs.cpp -o /tmp/ux_opt_graphs && /tmp/ux_opt_graphs
…
ux_opt_graphs: 104/104 checks passed, 0 failed     (exit code 0)
```

Two-TU ODR check (both TUs include the usage header, linked together):
`208/208 checks passed, 0 failed`, no duplicate symbols.

60 public function faces driven across the eight headers (mst 6, flow 6,
matching 10, cut 12 incl. `gomory_hu_query`, biconnect 6, euler 8,
distances 10, edge 2), plus every public result struct, each on hand-checkable
inputs with degenerates (empty graph, lone node, two-node shapes, self loops,
disconnected inputs, negative cycles, flow limits).
