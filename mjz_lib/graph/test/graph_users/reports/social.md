# UX report — social-network analytics on the mjz graph library (first-time user)

**Deliverable:** `graph/test/graph_users/usage_social.hpp` (224 lines, entry
`social_follow_graph_demo()`, returns 0 iff all 17 self-checks pass).
**Build:** `g++ -std=c++2a -O0 -I mjz_lib /tmp/social_tu.cpp -o /tmp/social_run`
→ clean, **0 warnings even with `-Wall`** (no `-w` needed). Run: **exit 0,
all 17 checks PASS**. Full build takes ~3 s, header-only, no lib to link.

**The scenario as built.** 10 users, 10 follow arcs: `ana→bea, bea→ced,
ced→ana` (circle), `dee↔eli` (pair), `ana→fay, fay→ivan, bea→ivan, ivan→gus,
gus→hana`, jonas isolated. *Data adjustment:* the task's `fay→gus` arc is
re-routed as `fay→ivan→gus` (kept `bea→ivan`) so the pinned distances hold —
with `fay→gus` directly, `ana→gus` would be 2 hops, not 3. Pins verified:
exactly two circles `{ana,bea,ced}` / `{dee,eli}`; `ana→gus` = 3 hops,
`ana→hana` = 4, `ana→dee` unreachable; tier ordering for ana/gus, ana/hana,
ana/bea (same tier), ana/ivan; undirected mutual-follow mirror holds exactly
the 5 circle arcs both ways (10 slots; 8 after dedup) and nothing else.

---

## How I found each API (the discovery path)

There is no manual except `graph/test/ALGO.md`, so my process was:

1. **Read `ALGO.md` first.** It is a 4,500-line *review ledger* (per-function
   summary / complexity / "style verdict" / "verified-by round"), not a
   tutorial. Grepping it for `make_basic_forest|undirect|mirror|BFS|can_reach`
   was far more effective than reading it linearly.
2. **`make_basic_forest` (csr.hpp)** — found via the ALGO.md grep; read the
   struct `basic_forest_t` + the builder in `graph/csr.hpp` (1,140 lines; I
   read the struct and the builder family, skipped the permutation family).
   Contract is readable from the code: range-of-range in, `{edges,
   nodes_index}` CSR out; `invariant()`/`is_graph()` sanity faces included.
3. **SCC / condensation / order face (scc.hpp)** — read the whole file (313
   lines). `make_condensation_dag()` returns `scc_analysis_t` with everything
   I needed: `sccs` (component→members forest), `scc_indexies_of_node`,
   `dag_of_sccs`, `partial_node_order()`, `three_way_compare_order()`.
   Cross-checked semantics with the ALGO.md `scc_analysis_t` entry ("the
   ORDER FACE", reverse-topological row ids flipped into an ascending rank).
4. **Non-trivial SCC rows** — `sccs.cyclic_range()`, discovered by reading
   `basic_forest_t` members: `cyclic_range()` is literally commented
   "meaningful on SCC return value" — it's the "rows of size ≥ 2" filter.
   That one comment is what made the circles a one-liner.
5. **BFS (search.hpp)** — read the whole file (564 lines). The
   caller-storage + callbacks contract is fully expressed in the
   `requires`-clause, so I could write the call without any prose docs.
6. **Undirected mirror (csr.hpp)** — `make_basic_undirect_forest_from_directed`
   found via the ALGO.md grep (`undirect`); three overloads (callbacked /
   with node_count / sized-range), plain 2-arg face is the easy one.
7. **Reachability oracle (reach.hpp)** — read the struct head + `can_reach` +
   `traverse` + the ALGO.md `can_reach` entry. Expected it to be heavyweight
   (it includes `algo.hpp` = the whole library, builds dominators, waves,
   128-bit HLL sketches) — used it as an independent cross-check anyway.
8. **Scalars** — `uintlen_t`/`version_t` are in the *parent* namespace
   `mjz` (graph code is `mjz::graph_ns`): found by grepping
   `using uintlen_t|struct version_t` after the graph headers referenced
   them unqualified.

## Friction points (all of them, honestly)

1. **No plain BFS face.** `calculate_breadth_first_levels_and_parent` is
   callback-driven only; there is no allocating convenience face, so I pass
   three dummy `[](auto&&...) noexcept {}` lambdas plus three caller buffers
   (`zero_init_level`, `uninit_order`, `uninit_parent`). The `zero_init_*` /
   `uninit_*` naming convention *is* the contract — but note `std::vector`
   zero-initializes anyway, so "uninit" buffers are also zero; the naming
   had me second-guessing whether plain `vector<uint64_t>(n)` was allowed
   (it is). A `levels_from(graph, root)` plain face would be the 90% case.
2. **`version_t` template parameter is not deducible for the kernels.**
   Builders like `make_basic_forest(rows)` deduce everything; the BFS kernel
   does not (its `version_v` only appears in constraints), so you must spell
   `calculate_breadth_first_levels_and_parent<mjz::version_t{}>(...)`.
   Nothing tells a first-timer what `version_t{}` *means* (it turns out to
   be "the newest API version", value 3) — I only trusted it because the
   library itself uses it as the default template argument everywhere.
3. **"partial_ordering" that is never `unordered`.**
   `three_way_compare_order` returns `std::partial_ordering`, but for
   distinct components it always answers `less`/`greater` — it is a *total*
   preorder (a linear extension of the condensation), not the partial order.
   My pin pair `ana` vs `dee` (mutually unreachable) comes back `greater`
   both ways consistently, never `unordered`. For *tier ranking* this is
   exactly what you want (consistent, deterministic), but the return type
   actively suggests it can report incomparability, and it cannot. A user
   who wants "are these incomparable?" still needs reachability.
4. **The undirected mirror is multiset-correct.** The 2-cycle `dee↔eli`
   lands *twice per row* (4 slots) because both directed arcs are mirrored.
   ALGO.md lists this as a known weakness; the header itself doesn't. The
   cure is `canonicalize()` (in-place per-row sort + dedup), which I run and
   verify (10 → 8 slots). Fine once known; surprising on first printout.
5. **`forest` naming for a cyclic graph.** `basic_forest_t` is the general
   CSR *graph* type; I initially hesitated to hand it a follow graph with
   cycles because "forest" suggests acyclicity. `is_graph()` (no acyclicity
   check) and the SCC machinery made it clear, but the name costs a
   first-timer a double-take. Similarly `traversal_result_t` is just "the
   owning CSR type", not a traversal output.
6. **Namespace split.** Graph API in `mjz::graph_ns`, scalars (`uintlen_t`,
   `version_t`, `pair_t`) in `mjz`. Harmless, but the first `mjz::uintlen_t`
   in my code required a grep to discover.
7. **Heavyweight reachability.** `reachability_checker_t` rebuilds the CSR,
   inverse, SCCs, wave sequencing and dominators internally from raw rows
   (its constructor takes `range_of_range`, not my already-built CSR), and
   `can_reach(u, v, bool extra = true)`'s `extra` parameter is opaque until
   you read the implementation. That said: it answered all 8 probed pairs
   correctly, and including it (which drags in the entire library) still
   compiled in ~3 s — my "this will be slow" fear was wrong.
8. **BFS levels start at 1** (0 = unvisited), so hops = level − 1. The quirk
   is documented in ALGO.md but not in the header; I only avoided an
   off-by-one because ALGO.md said it explicitly.
9. **Include-order ABI note.** Including `graph/reach.hpp` makes GCC emit one
   `note: the ABI for passing parameters with 32-byte alignment has changed
   in GCC 4.6` from deep inside `uintN.hpp`. It is a note, not a warning
   (still 0 warnings with `-Wall`), just stderr noise on every compile.
10. **My two dead ends that were *my* bugs, not the library's** (worth
    recording because the library behaved well while I flailed):
    - First TU had `for (bool first = true; u64 u = 0; ...)` — plain C++
      error, instant fix.
    - Scarier: the first run showed `gus`/`hana` "unreachable" and I
      suspected the BFS kernel for ~15 minutes. I wrote a 30-line probe with
      the `entry_callback` logging every visited node; the log showed the
      kernel faithfully exploring exactly the graph I gave it — I had
      simply forgotten the `ivan→gus` row in my own data. The
      callback-driven design made the diagnosis almost fun.

## What was pleasant

- **`requires`-clauses as the manual.** Every callback contract is spelled
  out in the constraint (`entry_callback(+parent, +node, +level)` etc.), so
  writing no-op or logging callbacks needs zero prose docs. When my probe
  lambda forgot `noexcept`, the compiler pointed at the exact requirement.
- **`scc_analysis_t` is a one-stop shop**: members forest, node→component
  map, condensation DAG, per-component cycle bit, and two order faces
  (`partial_node_order` for ranks, `three_way_compare_order` +
  `compare_fn()` for sorts). The tier feature was ~10 lines including
  printing.
- **`make_condensation_dag`** — a name that says what you get; finding this
  alias saved me the long spelling of the analysis function.
- **`cyclic_range()`** on the SCC answer: "give me the non-trivial rows" as
  a single call.
- **`edge_id_t` everywhere** (`{index, from, to}`): printing arcs and
  filtering intra-circle arcs read like prose via `get_edge_of()` /
  `joined_edge_range()`.
- **Quality signals**: `invariant()` / `is_graph()` sanity faces,
  `canonicalize()`, zero warnings with `-Wall`, ~3 s full builds of a
  header-only library that transitively includes ~80 headers.
- **ALGO.md, once grepped, is genuinely useful** — per-function contracts,
  complexity, and known quirks (level-1, multiset mirror, reverse-topo
  order) were all there. As a *user* doc it needs a "start here" page and a
  style-commentary filter, but it saved me from several traps.

## Verdict

A capable, fast, correct library for exactly this kind of index-based graph
analytics, with an idiosyncratic but learnable API surface. All five scenario
features (circles, separations, tiers, mutual mirror, self-verified report)
were implementable with library faces only — no hand-rolled algorithms
beyond name↔index bookkeeping. The recurring cost is the *callback-kernel
with no plain face* pattern (BFS) plus implicit contracts carried by naming
conventions (`zero_init_*`, `uninit_*`) and a catalog instead of a manual.
Nothing was broken; the one behavioral surprise (the "partial_ordering" that
is really a total preorder) is a documentation gap, not a bug. I would use
it again for graph work at this scale — after bookmarking csr.hpp, scc.hpp
and search.hpp.
