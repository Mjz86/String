# UX report — usage 5: spreadsheet recalculation engine (`usage_sheet.hpp`)

**Who wrote this:** a competent C++20 developer using `mjz::graph_ns` for the
first time. **Result up front:** the program (`sheet_recalc_entry()`) built and
ran on the *first* compile — `g++ -std=c++2a -O0`, zero errors, **zero
warnings (no `-w` needed)** — and passed all 19 of its self-checks, exit 0:

```
1) circular references: 1 group(s) { F1(601) H1(801) } -> left in ERR state
2) recalculation order (5 of 7 cells, 5 waves): A1=5 B2=10 C5=15 D7=16 E9=31
3) edit A1 -> must recalc: A1 B2 C5 D7 E9  (5 cells, BFS depth 3)
4) cells feeding D7: direct: C5 ; direct+transitive: C5 A1 B2  (3 cells)
self-checks: 19/19 passed
```

## What I built

A tiny recalc engine over 7 cells with sparse integer ids (101..801).
Edge semantics (documented in the header, per the task): arc `Y -> X` means
**"Y feeds X"** / "X's formula reads Y". Consequences: Kahn on this graph *is*
the recalc order; "what must recalc when A1 changes" = forward BFS from A1;
"what feeds D7" = BFS from D7 on `make_inv()`. APIs actually used:

| need | API found | how |
|---|---|---|
| sparse ids → CSR | `graph_from_sparse_id_edges_t` (csr.hpp:1055) | grep "sparse" in csr.hpp, then read the ctor's requires-clause |
| id ↔ index | `checked_get_index_of` / `get_var_of` / `get_index_of` | same struct |
| circular refs | `calculate_strongly_connected_components_analysis` → `scc_has_cycle` bit | read scc.hpp end-to-end |
| recalc order | `calculate_acyclic_graph_topological_sort_components` (−1 padding for cycle members) | read toposort.hpp end-to-end |
| recalc/feeder sets | `calculate_breadth_first_levels_no_parent` (+ `make_inv()` for the transpose) | read search.hpp end-to-end |
| graph sanity | `is_canon_graph()` | csr.hpp member |

## How I found things (actual path)

1. `LS graph/` → ~50 headers, no README. The task pointed at
   `test/ALGO.md` (4515 lines) — that *is* the manual, and it's written as a
   review-style per-function catalog (summary/complexity/strengths/weaknesses),
   not a tutorial.
2. Read `base.hpp` + `algo.hpp` fully (concepts, worklists, `calculate_too_much_t`)
   — gave me the house style (callback kernels, `MJZ_CX_FN`, `version_t` first).
3. Grep'd `csr.hpp` for `sparse` → the named-id builder. Deciphered its 4
   callbacks (`keep_edge_i`, `edge_maping`, `node_mapping`) purely from the
   `requires`-clause; there is no usage example anywhere.
4. Read `scc.hpp`, `toposort.hpp`, `search.hpp`, `reach.hpp` fully; skimmed
   `versions.hpp`/`releasers.hpp`/`tuple.hpp` for `version_t`, `uintlen_t`,
   `pair_t` (structured bindings confirmed by the lib's own code).
5. Read the ALGO.md sections for csr/scc/toposort/search/reach *after* reading
   the source — ALGO.md confirmed several semantic quirks I'd only inferred.

## Friction (all of it, honestly)

1. **No entry point / no quickstart.** Discovery is grep + read-the-requires-
   clauses. The scenario told me where to look; a cold user would need a day.
2. **Typos are load-bearing API names.** `edge_maping`, `traversal_result_t`
   ("traversal"?), `includes`, `maping`. I had to *type* `edge_maping` correctly
   — as a first-timer you keep second-guessing your own spelling.
3. **Five near-identical Kahn faces** (`..._components`, `..._sequenced_components`
   (int and uint twins), `..._events`, `..._waves`, plus the SCC-condensed
   `calculate_graph_topo_scc_order`). Choosing took reading all of them +
   ALGO.md's own admission that the file ships "five near-identical Kahn bodies".
4. **Template-arg footgun:** faces like `calculate_..._analysis<version_v, R =
   std::span<const uintlen_t>>` *deduce* fine when called bare, but if you pass
   the version explicitly (natural after seeing `version_t` first everywhere),
   the defaulted `R = span` collides with your `vector`-backed forest and you
   get a wall of concept diagnostics. Calling with no explicit args is the only
   ergonomic spelling — nothing tells you that.
5. **Client-owned storage with naming contracts:** the BFS kernel wants
   `zero_init_level` (must be pre-zeroed!), `uninit_bfs_order`, and levels start
   at **1** (0 = unvisited) — that quirk is documented in ALGO.md but *not* in
   the header. Miss it and your visited-set logic silently changes meaning.
   Reusing buffers between the two BFS calls means re-zeroing yourself.
6. **reach.hpp is not "reachability"** as a spreadsheet dev expects: it's an
   approximate *point-query* oracle (`may_bool_t` yes/no/**idk**, HyperLogLog
   sketches + dominators). I wanted "the set of cells fed by A1" — dead end;
   fell back to `make_inv()` + BFS. (ALGO.md itself calls it "the family's
   outlier".)
7. **The deps family is a trap for this scenario:** `deps_query/bdeps/udeps/
   rdeps/stated_query` sound perfect for spreadsheets but are stateful
   trigger/defuse event machines (incremental re-evaluation, Kahn-propagation
   with sentinel bit-packing). I read the ALGO.md intros and 120 lines of
   `rdeps_query.hpp` and nope'd out — right tool for an *incremental* engine,
   overkill for four batch questions.
8. **`+arg` prvalue idiom** (`keep_edge_i(+edge_id)`, `entry_callback(+node,
   +entry_level)`) inside every requires-clause — unusual, must be decoded
   before you can read any contract.
9. `version_t` NTTP ceremony: the deprecation on `operator uint32_t` ("create a
   named variable first!") is good guidance, but you must absorb the whole
   versioning concept before your first call compiles. (Mitigation: every
   forest-taking call deduces it.)

## What was genuinely pleasant

- **The sparse-id builder is exactly the spreadsheet shape.** Arbitrary cell
  ids in, dense CSR + id↔index translation out. I wrote *zero* id-compaction
  code — the thing every real recalc engine hand-rolls.
- **The requires-clauses are hard but honest.** I wrote ~25 library calls
  (builder callbacks, SCC analysis, Kahn, two BFS runs) and the *first* compile
  was clean. The contracts caught my lambda signatures before runtime.
- **Graceful degradation as design:** Kahn returns the sorted prefix and pads
  cycle members with `uintlen_t(-1)` — precisely the "ERR cells" report a
  spreadsheet wants, no exceptions, no bool+out-param dance.
- **`scc_analysis_t` is a one-call answer**: partition + per-component
  `scc_has_cycle` bit (which also covers self-referencing singletons — a real
  spreadsheet case the plain `cyclic_range()` route would miss) + condensation
  DAG.
- **`make_inv()`** — one-liner transpose; `is_canon_graph()` — one-call
  invariant self-check I put in my own asserts.
- constexpr discipline let me `static_assert` my arc table well-formedness
  (`arcs_only_use_known_ids()`) with plain constexpr functions.

## Verdict

The core slice (csr / scc / toposort / search) is complete and correct for a
dependency-driven recalculation engine, and the compile-time contracts are
strong enough that careful first-use succeeded in one shot — that is rare and
to the library's credit. But it is a **compiler writer's toolkit wearing a
graph-library coat**: discovery is grep-and-read, names are long/typo'd/similar,
storage contracts are implicit, and two of its most "spreadsheet-sounding"
families (reach, deps_query) are the wrong tools for a spreadsheet's batch
questions. A 30-line QUICKSTART ("build from sparse ids → SCC → topo → BFS",
with one runnable example and the level-1 / −1-padding / explicit-template-arg
gotchas) would remove most of the friction. **I'd use it again for the core
four headers; I'd budget a morning, not minutes, for the next new subsystem.**
