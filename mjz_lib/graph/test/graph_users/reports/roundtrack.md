# UX usage — roundtrack: honest first-time-user report

**Who**: competent C++20 dev, using `mjz::graph_ns` for the FIRST time.
**Task**: kart-track telemetry as a CFG — each lap is a natural loop; the
analysis wants, per lap, the loop HEADER, the header's predecessors (which
corners feed the start line), the canonical test-first shape verdict of the
loop body, and the exit edge list. One ~8-node circuit CFG with the pit lane
as an exit and a second loop (the chicane shortcut) with TWO exits. Kernels:
`calculate_header_preds`, `calculate_loop_shape`, `for_each_exit_edge` from
`graph/opt/shape.hpp`. Hand-derive everything FIRST (preds, masks, shapes,
exit ids), oracle = my own row-table enumeration.
**Deliverable**: `../usage_roundtrack.hpp`, entry `run_roundtrack()`
(returns failure count; 0 = all pins verified).

**Build**: g++ (Debian 14.2.0-19) 14.2, `-std=c++2a -O1 -Wall -Wextra
-I mjz_lib`, TU = `#include "graph/test/graph_users/usage_roundtrack.hpp"`
+ trivial main. **Zero warnings** (build log: 0 bytes). Compile ~2.9 s.
Runs, exit 0, **13/13 facts [PASS]**, deterministic across repeated runs
(byte-identical output, `cmp`-verified).

## The pinned facts (all PASS on the gate run)

| loop | fact | status |
|---|---|---|
| build | 8 blocks (grid, start line, T1, T2, T3, pit lane, chicane, kerb run), 12 arcs, `is_graph()` | PASS |
| build | flat arc ids e0..e11 == hand table (row-major 0->1, 1->2, 1->5, 2->3, 2->6, 3->4, 4->1, 5->0, 6->7, 6->5, 7->6, 7->3) | PASS |
| build | `make_inv()` pred rows == my own pred scan: start line <- {0,4}, chicane <- {2,7} | PASS |
| L1 lap {1,2,3,4,6,7} (back edge e6: 4->1) | header preds: pre == 0 (GRID, outside), latch == 4 (T3, inside), n_in == n_out == 1 | PASS |
| L1 | shape verdict ok == true: canonical test-first — pre 0 -> header 1, latch 4, body 2 (T1 stays) / X 5 (PIT LANE leaves) | PASS |
| L1 | exits minus the primary (skip e2 = 1->5 by edge id): exactly {e9}, e9 == 6->5 (chicane bail-out); walk ok | PASS |
| L1 | full exit set == {e2, e9} == MY own row-table enumeration — two exit arcs, both into the pit lane | PASS |
| L2 chicane {6,7} (back edge e10: 7->6) | header preds: pre == 2 (T1 feeds the chicane), latch == 7 (kerb run), 1/1 | PASS |
| L2 | shape verdict ok == true: pre 2 -> header 6, latch 7, body 7 / X 5 | PASS |
| L2 | exits minus the primary (skip e9 = 6->5): exactly {e11}, e11 == 7->3 (the T2 rejoin); walk ok | PASS |
| L2 | full exit set == {e9, e11} == MY enumeration — the chicane has TWO exits by design | PASS |
| D overrun (2-node CFG, row {1,1}) | build: 2 blocks, 2 parallel arcs, `is_graph()` | PASS |
| D | degeneracy verdict: both valid slots on ONE outside target -> walk answers FALSE, zero edges recorded | PASS |

The scenario asked for a second loop with two exits: the chicane
({6,7}) exits through the pit bail-out (primary, skipped by its own edge
id) and the T2 rejoin (collected) — pinned from my own enumeration. A THIRD
natural loop exists in the CFG (e7, 5->0, closes the whole stint over all
8 nodes); noted in the banner, deliberately not pinned — only the two lap
loops are the ask.

## What I tried first, and how I found the faces

1. **QUICKSTART.md first** (as instructed). 40 lines: preamble, the
   rows-of-targets CSR builder, `make_inv()` in section 1 (this becomes
   load-bearing later), the callback-noexcept warning, and — in fine print
   — the note that the `graph/opt/*` families live one namespace deeper.
2. **Grepped ALGO.md** for `### opt/shape.hpp`: the catalog gave
   `header_preds_t{pre,latch,n_in,n_out}`, `loop_shape_t{pre,latch,body,X,ok}`,
   the last-wins discipline, the arm0/arm1 contract, and the re-face note
   for `for_each_exit_edge` — whose text spells the callback
   `on_exit_edge(from, edge, to)`. (That text is stale; see below.)
3. **Read `graph/opt/shape.hpp` end-to-end** (~160 lines). The top banner
   is the real manual: the last-wins sweep, the two-arm test-first ladder,
   the skip-by-own-flat-edge-id rule, the degeneracy rule, the forbid
   paranoia. The requires-clause spells the true callback:
   `{ on_exit_edge(+edge_id) }` — ONE argument, the `edge_id_t`
   {index, from, to} triple.
4. **Read the mailroute sibling + its report** for the file shape and the
   known contracts (opt_ns lift, unqualified-using lift at the bottom).
5. **Hand-derived on paper** (before any library call): drew the 8-node
   circuit, counted the flat arc ids, walked preds from each latch to get
   the natural loops, derived header preds / shapes / exit id sets. My own
   mistake caught HERE, on paper: my first sketch had the chicane OUTSIDE
   the lap loop — but the pred-walk from latch 4 pulls 7 (7->3->4) and 6
   into the lap, so L1 = {1,2,3,4,6,7} with the chicane NESTED. The
   re-derived masks are what the pins quote.
6. **Wrote a /tmp probe** — following ALGO.md's 3-arg callback FIRST
   (honest mistake: I trusted the catalog over the header's
   requires-clause). It did NOT compile; one arity fix later it compiled
   and ran clean, matching every hand derivation exactly, first time.
   Then I wrote the deliverable, which passed its gate first try.

## Time-to-first-compiling-line

~35 minutes: ~20 of reading (QUICKSTART 3, ALGO.md shape section 5,
shape.hpp 7, mailroute + report 5), ~12 of hand derivation on paper, then
the probe — whose FIRST attempt failed on the stale ALGO.md callback
signature; the fixed probe compiled and ran clean. The whole session to a
passing gate + this report: ~65 min. Reading time again bought the first
run's correctness; the one compile cycle I lost was paid to documentation,
not to the library.

## Smooth parts

- `make_basic_forest(rows)` + `is_graph()` is the right builder shape; the
  flat row-major edge ids let me predict `get_edge_from/get_edge_to` for
  every arc before running anything — my hand table matched e0..e11 exactly.
- `make_inv()` is a clean one-call transpose, and the pred row for the
  header came out in increasing-pred order — exactly what my own scan
  produced, so feeding `calculate_header_preds` was trivial.
- The three value kernels are small, order-deterministic, and matched all
  hand derivations exactly (header preds, canonical test-first verdicts,
  exit sets), first run, no surprises.
- The skip-by-OWN-edge-id contract is genuinely good: skipping e2 removed
  exactly e2 from the emission set ({e2,e9} -> {e9}) — parallel-arc-safe
  identity, as the banner promises.
- The degeneracy verdict honored its contract precisely: false, nothing
  recorded, matching my derivation.

## Confusing parts (chronological, with exact errors)

1. **ALGO.md's callback signature for `for_each_exit_edge` is stale — my
   only compile failure.** The catalog's re-face note says
   `on_exit_edge(from, edge, to)` (three arguments); the header's real face
   is ONE argument (`edge_id_t` — whose fields carry from/to/index).
   Following the catalog first:
   ```
   error: no matching function for call to 'for_each_exit_edge(...)'
   note: constraints not satisfied
   note: the required expression 'on_exit_edge((+ edge_id))' is invalid
   ```
   Fix: one argument (`[&](g::edge_id_t<> e) noexcept {...}`). Nothing is
   lost (the triple carries everything), but the catalog text and the
   header disagree, and the header wins.
2. **The pred-row provenance is undocumented in the family.** Both value
   kernels take "the header's pred row", but neither ALGO.md nor the
   shape.hpp banner says where a pred row COMES FROM. The hand-off is
   QUICKSTART #1's `make_inv()`; I only knew because the quickstart
   happened to demo it. A newcomer grepping the shape catalog alone has
   no path to the transpose.
3. **The page-one preamble is (still) not enough for opt families.** The
   kernels live in `mjz::graph_ns::opt_ns`; QUICKSTART does say so, but in
   fine print on page 2 — the page-one preamble reads as the whole story.
   I added the using-directive up front (warned by the mailroute report's
   identical trail note), so I dodged the `'...' was not declared in this
   scope` error this time.
4. **`none_v`'s namespace is nowhere stated.** The shape.hpp banner uses
   `none_v` freely ("none_v = skip nothing"), but the constant lives in
   `opt_ns` (not re-exported into `graph_ns`). It arrives with the opt_ns
   using-directive or not at all; with only the graph_ns preamble it would
   be an undeclared name.
5. **Transitive std includes worked, but by luck.** My header spells no
   `<cstdio>/<string>/<vector>` (mirroring the mailroute sibling's
   single-include shape) — the shape.hpp chain supplies them unasked.
   It compiles today; nothing promises it tomorrow.
6. **The last-wins latch pick is order-sensitive, and the pred-row order
   is only knowable from the code.** `calculate_header_preds` takes the
   LAST in-pred as the latch; the inv row order (increasing pred id) comes
   from reading `make_basic_inv_forest_callbacked`. Harmless when
   n_in == 1 (my loops), but a silent arbitrary pick if the mask is sloppy
   and n_in > 1.
7. **gcc constraint diagnostics are noisy.** The failed probe rendered
   the auto-typed parameters as `auto:135, auto:136` and the version as
   `mjz::version_t{3}`; the load-bearing line (`the required expression
   'on_exit_edge((+ edge_id))' is invalid`) is three notes deep.
8. (Code-reading findings, not stumbles: ALGO.md's verified note "the
   failure KEEPS pre/latch" is only true of the arm-degeneracy path — the
   n_in/n_out path returns all-none; and in the forbid path the callback
   fires BEFORE the false return — partial emission + discard, consistent
   with "the caller discards the walk either way", but only the code says
   so.)

## Honest verdict — would I use this library again?

Yes, for this class of problem. The three kernels answered exactly the
questions my telemetry scenario asked, every hand-derived number matched on
the first run after one arity fix, the exit identity (flat CSR edge id)
handled my parallel-arc-free design cleanly and would handle parallels,
and the failure contract (degeneracy -> false, nothing recorded) behaved
as documented. The banner in shape.hpp is a genuinely good manual — it
states the loop-form ladder, the skip rule and the degeneracy rule
precisely; I could hand-derive everything from it.

The cost of entry is again documentation, not capability: ALGO.md's stale
callback arity cost me my only compile cycle (the one place the catalog
and the header disagree), the pred-row provenance is a QUICKSTART-only
fact, `none_v`'s namespace is unstated, and the page-one preamble still
oversells itself. Budget one end-to-end read of the 160-line header
(~10 min) before the first line of user code; having done that, the family
is small, precise and predictable — I would happily reach for it again.

Score: **algorithms 9/10, API surface 7/10, docs/onboarding 5/10.**
