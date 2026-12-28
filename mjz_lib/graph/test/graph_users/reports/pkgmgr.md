# pkgmgr.md — UX report: first-time user builds a package-manager dependency solver

**Who I pretended to be:** a competent C++20 developer who has never touched
`mjz::graph_ns` and wants a real thing, fast: find circular dependency
groups, an install order, the blocked set, and parallel download waves for a
12-package repo.

**What I wrote:** `usage_pkgmgr.hpp` (~275 lines, entry point
`pkgmgr_demo::run_pkgmgr()`, no `main`). The repo is declared as
`{package, dependency}` name pairs; the program builds the CSR graph with
`make_basic_forest`, gets SCCs + condensation with `make_condensation_dag`,
flips direction with `basic_forest_t::make_inv`, gets install order + blocked
set from `calculate_acyclic_graph_topological_sort_components` (the
`uintlen_t(-1)` padding tail *is* the blocked set), waves from
`calculate_acyclic_graph_topological_sort_waves`, and cross-checks the
blocked set with `calculate_breadth_first_levels_no_parent` (BFS from the
cycle) plus a std-only fixpoint oracle. The whole pipeline also runs inside a
`constexpr` function, so the scenario is pinned by 7 `static_assert`s at
compile time. Result: **one** circular group `{appB, pluginB, pluginA}`,
**7** installable, **5** blocked (incl. `tools -> appC -> appB`), **4**
waves. Build: `g++ -std=c++2a -O0 -I mjz_lib pkgmgr_tu.cpp` — 2.6 s, **zero
warnings without `-w`**, runs, exit 0.

## How I found each API (the actual path)

1. `ls graph/` — 20+ root headers, no README. The brief pointed at
   `test/ALGO.md` as the only manual.
2. Read `base.hpp` first (bad guess — see friction #2): it's internal
   substrate (call stacks, worklists), not the graph container.
3. Grep'd `ALGO.md` for section headers (`^###`) — it is a 4,515-line
   per-file function *review catalog*, not a manual, but the file map +
   "canon" section at the top told me the shape of the library in ~10
   minutes: CSR = `basic_forest_t` in `csr.hpp`, SCC in `scc.hpp`, Kahn
   family in `toposort.hpp`.
4. Read the actual headers for signatures (ALGO.md gives prose, not
   signatures): `scc.hpp` (313 lines, whole file), `toposort.hpp` (549,
   whole file), `csr.hpp` (~600 of 1,140 — the struct + builders),
   `search.hpp` (the BFS face only).
5. `deps_query.hpp` looked like my exact domain by name — read its ALGO.md
   section, discovered it's a stateful trigger/defuse incremental engine
   with a 5-state lattice, not a static solver. Wrong tool; skipped.
6. Before writing the real program I compiled 3 throwaway probes in `/tmp`
   (4-node graph) to confirm semantics: which direction Kahn waves flow,
   whether `pair_t` structured bindings work (they do), and whether the whole
   chain is `constexpr` (it is).

**Time to first compiling line of the real program: ~1 h of reading.**
Everything after that: ~30 min, including one real compile error (friction
#4).

## Friction points (honest, ranked)

1. **The only manual is a review catalog.** ALGO.md is 4,515 lines of
   style-review prose ("origin: main", "style: partial", verdicts per
   function). It's genuinely useful *once you know what you're looking for*
   (it documents return layouts and contracts the headers don't), but there
   is no "read this first", no 20-line quickstart, no example. Discovery is
   grep-or-die.
2. **`base.hpp` is a trap name.** The graph container (`basic_forest_t`,
   `make_basic_forest`, `make_inv`, `edge_id_t`) lives in **`csr.hpp`**. I
   lost ~15 minutes in the wrong file. Similarly `basic_forest_t` sounds
   like "trees only" but is the general CSR graph.
3. **Scalar types live in the parent namespace.** `uintlen_t`, `version_t`,
   `pair_t` are in `mjz`, not `mjz::graph_ns`. My *first* compile error was
   `'uintlen_t' was not declared` despite `using namespace
   mjz::graph_ns;` — a using-directive for a nested namespace doesn't import
   the enclosing one. You need `mjz::uintlen_t` or a second
   `using namespace mjz;`.
4. **Every callback must be `noexcept`.** My BFS no-op lambdas
   `[](auto&&...){}` produced a ~40-line concept-diagnostic wall. The actual
   reason was one missing word: "…is not `noexcept`", buried at the very
   end. Fix: `[](auto&&...) noexcept {}` — or the library's ready-made
   `graph_ns::dummy_lambda_t`, which I only found afterwards by grepping
   base.hpp. The requires-clauses enforcing this are good design, but the
   *error experience* is terrible.
5. **Result-struct fields are undocumented in the headers.** What does
   `scc_analysis_t::dag_of_sccs` point at (successor or predecessor
   components)? What exactly means `scc_has_cycle`? (Answer: the SCC
   contains an internal arc, so |C|>=2 or a self-loop — exactly
   "circular dependency group", but I confirmed it by reading the kernel
   body + ALGO.md prose, not from a doc comment.) The header has zero
   comments on the struct.
6. **Output-order contracts are one-line comments in the wrong place.** The
   SCC rows come in "reverse topological partial order" — the only mention
   is a comment attached to the *plain face*, not the kernel that produces
   the contract. I didn't depend on it, but only because I noticed the
   comment and avoided it.
7. **`dot.hpp` is unusable from outside without extra study** — the pretty
   printer returns the internal string type
   (`mjz::bstr_ns::basic_str_t`), so printing a graph means learning the
   `byte_str` formatting subsystem too. I printf'd my own report instead.
8. **`deps_query.hpp` is a false friend by name.** For a package-manager
   use case it *sounds* like the entry point; it is an incremental
   query-state machine. Fine once read, but the name overpromises.
9. Papercuts: `uintlen_t(-1)` sentinel tails are documented by comment only;
   the topological-sort `pair_t` return has unnamed halves (structured
   bindings help locally, but at a distance you must remember which half is
   the order); typos in identifiers (`sucsuss`, `dgree` — both since fixed in the
12-18 typo round — visible even from
   ALGO.md) don't inspire confidence.

## What was pleasant

- **Everything is `constexpr`.** This is the standout. My entire solver —
  CSR build, SCC, condensation, inverse graph, Kahn waves, BFS — runs in
  constant evaluation. I shipped a compile-time known-answer test of a
  *package manager* with `static_assert` and it worked on the first serious
  attempt. That is genuinely rare.
- **One call answers three questions.** `calculate_acyclic_graph_
  topological_sort_components` on the inverted graph returns the install
  order, the wave count, and (via the `-1` padding tail) the exact blocked
  set. The "blocked by cycles" encoding is exactly the semantics a package
  manager needs.
- **`make_inv()` and `make_condensation_dag()`** are named in my
  vocabulary. Flipping "depends-on" into "who-needs-me" is a one-liner; the
  condensation face's name says what it returns.
- **Zero warnings at `-Wall -Wextra`**, header-only, no build config beyond
  `-std=c++2a` and an include path. 2.6 s compile for the whole chain.
- **Deterministic output** (documented in ALGO.md, observed in practice).
- `dummy_lambda_t`, `pair_t`/`tuple_t` with working structured bindings,
  and the callback/events design (I used the dummy faces, but early-exit
  hooks are there if I wanted progress reporting).

## Scenario-data note (not a library issue)

The brief guessed "8 installable / 4 blocked". The repo data it specifies
implies **7 / 5**: `tools` depends on `appC`, which depends on the cycle
member `appB`, so `tools` is transitively blocked too. My program pins 7/5
and verifies it three independent ways (Kahn leftovers, BFS from the cycle,
std-only fixpoint oracle) plus the compile-time KAT.

## Verdict

**Would I use it again? Yes** — for anything graph-shaped where I want the
answer checkable at compile time, this is a compelling tool, and the core
pipeline (build CSR → SCC/condensation → Kahn waves) is clean and fast.
**What should change:** (1) a one-page quickstart with three live examples
(build → condensation → waves); (2) doc comments on the result structs and
return layouts where the data lives, not in a 4.5k-line catalog; (3) friendlier
failure for non-`noexcept` callbacks; (4) rename or re-export `base.hpp`'s
contents and the `mjz`-namespace scalars so `graph_ns` is self-sufficient;
(5) make `dot.hpp` return something std-shaped. None of these blocked me —
they were discovery cost, and the discovery cost was the only real cost.
