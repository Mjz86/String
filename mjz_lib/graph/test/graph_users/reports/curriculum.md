# UX usage 8 — curriculum planner: honest developer report

**Who**: competent C++20 dev, using `mjz::graph_ns` for the FIRST time.
**Task**: 11-course catalog with a deliberate circular pair
(colloquium ⇄ capstone). Find circular groups, min-semester schedule for the
non-circular courses, longest prereq chain, and the fallout of deferring
`alg`. Self-verify everything.
**Deliverable**: `../usage_curriculum.hpp`, entry
`curriculum_usage::run_curriculum_planner()` → returns failure count (0).

**Build**: g++ (Debian 14.2.0-19) 14.2, `-std=c++2a -O0 -I …/mjz_lib`,
TU = `#include usage_curriculum.hpp` + trivial main. **Zero warnings without
`-w`** (never needed it). Compile ~2.5 s. Runs, exit 0, 10/10 checks pass.

## What the program computes (all pinned by data, all verified)

| fact | answer | how |
|---|---|---|
| circular groups | exactly 1: `{colloquium, capstone}` | `calculate_strongly_connected_components_analysis` (`sccs` rows ≥2 members or `scc_has_cycle`) + mutual-reachability oracle + `static_assert` at compile time |
| min semesters, non-circular courses | **4** — {calc1,intro},{calc2,prog1,phys1},{lin-alg,ds},{alg,theo} | `calculate_graph_sequenced_components` (wave == semester) + unlimited-load DP oracle |
| condensation wave count | 5 (the circular pair is the unschedulable 5th wave; its nodes get wave **-5**) | same call; asserted `seq[colloq]==seq[capstone]==-wave_count` |
| longest non-circular chain | 4 (intro→prog1→ds→theo; also calc1→calc2→lin-alg→alg) | max positive wave + oracle DP + arc-by-arc chain check |
| deferring `alg` | exactly `{alg, capstone, colloquium}` | `calculate_breadth_first_levels_and_parent` closure of `alg` in the prereq→dependent graph + transitive-prereq oracle |
| cycle-repaired catalog (waive "colloquium needs capstone") | **6** semesters: …, {alg,theo}, {colloquium}, {capstone} | `calculate_acyclic_graph_topological_sort_waves` (rows = semesters) + oracle |

### The "expected 6 semesters" note
The brief said "exactly 6 semesters" for the NON-circular courses but then
listed only four waves of membership ("…{alg,theo}, and the circular pair's
feeders finish here") and told me to "pin the wave count your data implies".
My data is unambiguous: non-circular courses finish in **4** semesters (three
independent computations agree). "6" is the number for the whole catalog after
an advisor waives one direction of the circular pair — which my program also
computes and verifies. I pinned 4 / 5 / 6 for the three distinct readings
rather than asserting the stated 6 against my own data.

## How I found each API (real discovery trail)

1. **ALGO.md first** (as instructed). It's ~169 KB — I grepped it for
   `scc`, `wave|toposort|kahn`, `longest|critical`, `reach|rdeps`. That gave
   me the face names in `scc.hpp` / `toposort.hpp` / `search.hpp`, plus
   warnings that saved me time: `reach.hpp` is described as a "heuristic
   approximate-reachability oracle… 550-line stateful monolith" — rejected
   for an 11-node closure; the `*_query` deps family is compiler-def-use
   machinery — rejected for a static catalog.
2. **Read the headers themselves** for signatures and output layouts:
   `csr.hpp` (`basic_forest_t`: `edges`+`nodes_index`, `get_toes_of`,
   `make_basic_forest`, `make_basic_inv_forest`), `scc.hpp` (whole file),
   `toposort.hpp` (whole file), `search.hpp` (BFS faces only),
   `base.hpp` (worklists, iota forests).
3. **Grepped for the scalar vocabulary** (`uintlen_t`, `pair_t`, `version_t`,
   `asserts`) into `releasers.hpp`, `tuple.hpp`, `versions.hpp`,
   `asserts.hpp`.
4. **Wrote a /tmp probe** (catalog + 6 library calls, printed raw) before the
   real file — validated every signature and the wave/cycle encoding once,
   then wrote the deliverable. This is where I learned the packed-output
   layout of `calculate_graph_sequenced_components` first-hand.

## Friction (chronological, honest)

- **No manual.** ALGO.md is a code-review catalog (complexity, style
  verdicts, author commentary), not a manual; every call-site question
  ("what exactly is in the return?") had to be answered by reading headers.
  Workable, but it front-loads ~40 min of reading for a first-timer.
- **Long, inconsistent, misspelled names.**
  `calculate_strongly_connected_components_cacon_analysis` ("cacon" =
  canonical condensation, allegedly). ALGO.md itself notes the
  partition-vs-condensation naming trap. Misspellings ("cacon",
  "sequencedal") actively break grep-discovery — I missed the canonical face
  on my first `grep canonical`.
- **Packed return layouts, undocumented at the plain faces.**
  `calculate_graph_sequenced_components` returns one vector holding
  `[0,n)` per-node waves (NEGATED if the node sits on a cycle — nowhere
  stated at the call site; I confirmed from the kernel and empirically),
  `[n,2n)` a complemented node→SCC map, `[2n,…)` the SCC order. I only
  consumed `[0,n)` after reading the events kernel to be sure which half
  was which. The `_tuple` face fixes this (named members) — I found it only
  after ALGO.md told me it existed; I'd have used it first if the plain face
  had a one-line layout comment.
- **1-based waves + negated-cycle encoding** is a fine convention, but it is
  a convention you must discover by experiment or deep reading. My first
  probe printed `seq` and I reverse-engineered it (then found the same fact
  buried in ALGO.md's events-kernel entry).
- **Two callback conventions in one session**: toposort callbacks return
  `bool` (early-exit OR-protocol), search.hpp BFS callbacks return `void`.
  Neither is hard, but switching gears mid-session is. The requires-clauses
  use the cryptic `early_exit == bool(cb(...)) noexcept;` idiom to "document"
  the contract — I needed ALGO.md's gloss to parse it.
- **16-callback events kernel** (`…_sequenced_components_events`): contract
  explosion; the plain face passing 16 dummies is silly. I avoided it
  entirely and lost nothing.
- **`version_v` template parameter everywhere.** Once you know the canon
  ("no-CSR faces carry `= version_t{}`, the caller may drop the angle
  brackets") it's fine; before that, the compile errors are confusing. Both
  `f(x)` and `f<>(x)` worked for my calls, which is nice.
- **Scalar types live in the parent namespace** (`mjz::uintlen_t`), not in
  `mjz::graph_ns` — my first probe died on `intlen_t` until I qualified it.
  One-line fix; a `using namespace mjz;` settles it.
- **`node_to_scc_map` leaves absent nodes UNINITIALIZED** (the `uninit_`
  contract) while the events kernel uses a complemented none-encoding —
  three different sentinel disciplines for the same idea across the family.
  I sidestepped via `_with_index` / `_analysis`, which fully initialize.
- **Orientation is your problem.** Nothing says whether row `u` is "u is a
  prereq of v" or the reverse; and the task's "reverse dependency closure"
  is FORWARD reachability under my prereq→dependent orientation. I had to
  stop and think — correct, but each new user pays the same toll.
- **`make_basic_inv_forest(rows)`** infers node count via
  `ranges::distance(rows)` — needs a sized outer range (my `vector<vector>`
  was fine); an unsized view silently fails to match. The `(rows, n)`
  overload is the escape hatch.

## Dead ends I actually hit

- Considered `reach.hpp` (reachability oracle) for the deferred-`alg`
  question: rejected after ~2 min — HLL sketches + PRNG + `may_bool_t`
  yes/no/**idk** for a deterministic 11-node closure is the wrong tool.
- Considered the `deps_query`/`rdeps_query`/`stated_query` family: built
  for compiler def-use waves; ALGO.md flags assert-traps and
  misspellings; plain BFS on a CSR is smaller and total.
- Looked for a "longest path" kernel and didn't find one by that name (a
  `scheduler.md` and opt/schedule kernels exist; I didn't read them).
  Turned out the Kahn wave number IS the longest-path layer — no extra API
  needed. Mild "did I miss the intended function?" doubt remains.
- My ONE real bug all session: I compared a wave's node list against an
  unsorted expected vector (`vector==` is element-wise, not set equality)
  and got one FAIL — my bug, instantly caught by my own check harness, not
  a library issue. Noting it because a first-time UX pass should include
  the user's own stupid mistakes.

## What was pleasant

- **`make_basic_inv_forest(rows)`**: my catalog rows (course→prereqs) became
  the prereq→dependents CSR in one call. The inversion I'd have hand-rolled
  is free, and it's correct.
- **`scc_analysis_t` is exactly the domain answer**: components + node→scc
  map + condensation DAG + `scc_has_cycle` bit, where the has-cycle bit IS
  "circular prerequisite group" in domain terms. One struct, zero decoding.
- **Waves ARE semesters.** `calculate_graph_sequenced_components` hands me
  per-course semester numbers with cyclic courses auto-flagged negative;
  `calculate_acyclic_graph_topological_sort_waves` returns the schedule as
  CSR ROWS (row = semester, members = courses). For a curriculum planner
  this is an embarrassingly good fit — I wrote ~10 lines per domain
  question.
- **constexpr is real.** My `static_assert` builds a vector-backed CSR,
  inverts it, and runs Tarjan SCC — all at compile time — and it compiled
  FIRST TRY on g++ 14 with `-std=c++2a`. That's rare and delightful.
- `pair_t` structured bindings (`auto [seq, wave_count] = …`) just worked.
- Zero warnings, ~2.5 s compile, deterministic outputs, no -w needed.
- Plain "dummy-callback" faces exist for every events kernel — I never
  wrote a real callback I didn't want.

## Verdict

**Would use again for exactly this class of problem** (scheduling,
topology, dependency analysis over index-based graphs): the algorithm
faces are well-chosen, compose cleanly (`analysis.sccs` feeds straight into
wave sequencing), and the kernel quality shows — everything worked,
including compile-time evaluation, on the first real attempt.

**The cost of entry is documentation, not capability.** No manual; ALGO.md
is a reviewer's notebook; the load-bearing conventions (negated cycle
waves, packed arenas, complemented maps, 1-based waves, uninit-vs-none
sentinels) are only visible by reading kernels or experimenting. Misspelled
names slow discovery. A 15-line "calling conventions" cheat-sheet — or a
dozen one-line layout comments on the plain faces — would have cut my
ramp-up roughly in half.

Score: **algorithms 9/10, API surface 6/10, docs/onboarding 3/10.**
