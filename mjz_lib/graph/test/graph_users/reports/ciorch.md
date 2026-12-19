# UX report — `usage_ciorch.hpp` (CI pipeline orchestrator)

Written by a first-time user of the library, as a UX test. Program: builds the
8-stage CI graph, proves acyclicity via SCC, schedules it through the wave
toposort events face (live "stage started/finished" log), verifies waves /
enter-exit discipline / dep ordering, and prints serial (48s) vs critical-path
makespan (36s). Build: `g++ -std=c++2a -O0 -I .../mjz_lib` — compiles clean
**with zero warnings even at `-Wall -Wextra`**, no `-w` needed; runs, exit 0,
all pinned checks pass.

## How I found each API (actual discovery path)

1. **LS of `graph/`** — 49 root headers + `opt/` (32 more) + `test/`. No
   README at the root; the only docs are `test/ALGO.md` (the function catalog)
   and `scheduler.md`.
2. **`scheduler.md` first (name bait)** — it is NOT about scheduling with this
   library's toposort; it is the theory of the author's MCC compiler SEMA
   phase scheduler (S=(C,T) state space, ignite/defuse, OMEGA). It does point
   at Kahn's algorithm and a "deps family" of runtime dependency graphs.
   Mildly useful for concepts, useless as a how-to. Worked around by
   grepping the catalog instead.
3. **`test/ALGO.md` (169 KB — cannot read whole; grepped)** —
   `rg "toposort|wave|event"` surfaced the money quote: toposort.hpp =
   "Wave ('layered Kahn') topological sequencing … with a 16-callback events
   kernel for the condensed case", plus the CSR file blurb
   (`make_basic_forest`, `basic_forest_t`) and a whole "event/trigger
   dependency family" (deps_query & co: `run_resolution_queries`,
   `run_all_callback` — runtime incremental orchestrator machinery).
4. **`toposort.hpp` read in full (549 lines)** — found exactly what the
   scenario needs: `calculate_acyclic_graph_topological_sort_events`
   (8 callbacks: edge_found, node_found, node_entry, node_exit, edge_remove,
   wave_entry, wave_exit) — the plain-DAG events face I rode for the progress
   log. The 16-callback variant is for SCC-condensed graphs — overkill for a
   DAG CI graph, so I skipped it. Also found the plain
   `calculate_acyclic_graph_topological_sort_waves` face and cross-checked it
   against the events run.
5. **`csr.hpp` read partially** — `basic_forest_t` layout (`edges` +
   `nodes_index`), `make_basic_forest(range_of_range)` builder (a
   `vector<vector<uintlen_t>>` of successor rows just works),
   `joined_edge_range()` (edges as `edge_id_t{from,to,index}`),
   `get_toes_of(n)` (row = successors), `is_graph()` / `is_canon_graph()`
   (one-line CSR self-checks I used as user-side sanity assertions).
6. **`scc.hpp` read partially** — `calculate_strongly_connected_components_
   with_index` returns `{scc forest, node→scc map}`; `sccs.cyclic_range()`
   gives the non-singleton components in one call → one-line DAG proof.
7. **Scalar base**: `uintlen_t`/`intlen_t`/`version_t` live in the parent
   `mjz` namespace (`releasers.hpp`, `versions.hpp`); `pair_t`/`tuple_t` are
   CUSTOM types (`tuple.hpp`) — I verified they carry `std::tuple_size`
   specializations before trusting `auto [order, wave_count] = ...`. They do.
   As a user I never had to spell `version_t` (deduced from arguments /
   defaulted `= version_t{}`).
8. **`deps_query.hpp` skimmed (100 lines)** as the "real runtime orchestrator"
   alternative (asleep/triggered/complete state machine, ignite/defuse). Far
   heavier than a static CI DAG warrants — documented decision, not used.

## Friction points (all of them)

- **No entry document.** The "manual" is a reviewer-facing catalog (origin
  main/fix labels, style verdicts, canon talk), not a user guide. Everything
  had to be grepped. First 30 minutes = discovery tax.
- **`scheduler.md` is a red herring** for this library's toposort faces
  (it specs the author's compiler scheduler; see path above).
- **Naming: `basic_forest_t` is a general CSR graph, not a forest.** My DAG
  has `unittest` with two parents. Confirmed legal only by reading
  `is_graph()`/`graphize()` and the catalog's CSR blurb. The type name
  actively suggests the wrong model.
- **Positional callback wall.** The events face takes 7 callbacks by
  position; I had to keep a comment strip (`/*edge_found*/ dummy, …`) to stay
  sane. The condensed-graph variant takes **16** (ALGO.md itself calls it a
  "contract-explosion"). A grouped event-struct / named members would scale.
- **Callback contracts live only in requires-clauses.** No doc comments in
  `toposort.hpp` at all: exact arg counts/types/order/bool-return
  early-exit semantics all had to be inferred from the requires-clause and
  the kernel body. (It did compile first try once matched — the clauses are
  accurate — but writing them cost source reading.)
- **Undocumented return packing.** `..._topological_sort_waves` returns a
  "forest" whose *nodes are waves* and whose `edges` are the wave-ordered
  stage ids; `nodes_index` holds wave *begin offsets*. Decoding this cost a
  body read (15 lines). ALGO.md flags the same disease in the packed
  `sequenced_components` arena ("no plain-face doc line saying which span is
  which") — complement-encoded `~scc_id` sentinels, negated waves. The tuple
  face exists precisely to fix this; more faces need that treatment.
- **The `+arg` prvalue idiom** (`cb(+node, +deg)`) in every callback contract
  is novel — it means "callback gets a copy, never a reference into the
  walk's locals". Now that I know, it's fine; nothing told me.
- **`node_found_event` fires for every node, ready or not** (the kernel
  writes the queue slot then advances only if in-degree is 0) — puzzling
  until you read the body; the queue write for non-ready nodes is dead.
- **No weighted/critical-path face in the root lib** (checked: root has none;
  `opt/` is compiler-flavored; the `s18_critical_path_mii` hit in ALGO.md is
  fuzz-test material under test/, off-limits for reuse). I hand-rolled a
  3-line longest-path DP over the library's topological order — acceptable,
  but a scheduler-flavored graph lib should offer it.
- **Wave semantics nuance for real orchestrators:** within a wave, stages
  are emitted strictly sequentially (lint's `node_exit` fires before build's
  `node_entry`). True parallel runners want "all wave entries fire, then any
  exit". I logged batch composition at `wave_entry` to compensate; a
  `wave_batch_start`-style contract would match reality better. Wave
  numbering is 1-based (fine, just know it).
- **Cosmetic but real:** pervasive typos in comments/identifiers
  ("sequencal", "expantion", "bump", "includes") hurt greppability and
  confidence. (the misspelled ones -- sequencal/expantion -- were fixed
  in the 12-18 typo round; `includes` is the author's kept coinage.) The graph lib also is not standalone — it drags the parent
  `mjz` scalar/macro base (`all_macors.hpp` is 1391 lines) via relative
  includes; single `-I` works, but it is one big framework, not a drop-in
  graph header.
- My one compile error was my own (`auto a = …, b = …` with different types)
  — instant fix, not a library issue.

## What was pleasant

- **Compile experience:** two includes, one `-I`, zero warnings at
  `-Wall -Wextra` (gcc 14.2), 2.8 s for the whole TU, clean run. Best-in-class
  header hygiene for a header-only lib of this size.
- **The events face fit the scenario exactly**: `wave_entry` hands me the
  span of ready stages, `node_entry`/`node_exit` are the natural
  "started/finished" log points, and the bool-return early-exit protocol is
  trivial to satisfy (`return false`). The progress log IS the schedule run.
- **`make_basic_forest` from plain `std::vector`s** — the builder accepts
  exactly the container a normal user has; no adapters.
- **One-line self-checks**: `is_graph()`, `is_canon_graph()`,
  `empty(sccs.cyclic_range())` — I could assert my own inputs with the
  library's own predicates instead of writing validators.
- **Determinism by construction** (row-order Kahn) — output was stable across
  runs; for CI orchestration this matters.
- Custom `pair_t`/`tuple_t` actually support structured bindings — returned
  pairs destructure like std::pair.
- Index-based nodes (0..N-1) kept my stage table trivially mapped to rows.

## Verdict

**Would I use it again? Yes, for graph-shaped scheduling/analysis problems**
— the kernels are genuinely good, the events pattern is exactly what a
scheduler/orchestrator needs, and everything I used did precisely what the
code said. **What should change before I'd call it friendly:** (1) one page
of real user docs (build → schedule → log example) at the graph root;
(2) rename or alias `basic_forest_t` to `csr_graph_t` (it is not a forest);
(3) doc comments on the events faces (arg meaning, early-exit protocol,
`+arg` idiom) and on return packing, or replace packed returns with named
structs everywhere the tuple face already points the way; (4) group the
positional callbacks into a named event-struct face (16 positional lambdas is
a contract-explosion, as the catalog itself admits); (5) retitle `scheduler.md`
or add the missing "scheduling with toposort" companion note.
