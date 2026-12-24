# UX usage — waterworks: honest first-time-user report

**Who**: competent C++20 dev, using `mjz::graph_ns` for the FIRST time.
**Task**: the municipal water utility — (1) which pipe valves to shut,
cheapest, to isolate the treatment plant (node 0) from the city (node 6):
the GLOBAL undirected minimum cut (Stoer-Wagner) over my own 7-junction /
10-pipe / capacity-weighted network, hand-derived (both sides + total
weight) BEFORE any library call; (2) which pump stations must run when
stations carry signed profits and dependencies force their feedees: the
maximum-weight closure, hand-derived too. Bonus cross-check face (my
choice, as the brief allowed): the **gomory-hu tree + query** — its
tree-edge weights and two queries (0,6)=7 and (3,6)=8 were hand-derived.
**Deliverable**: `../usage_waterworks.hpp`, entry `run_waterworks()`
(returns failure count; 0 = all pins verified).

**Build**: g++ (Debian 14.2.0-19) 14.2, `-std=c++2a -O1 -Wall -Wextra
-I …/mjz_lib`, TU = `#include
"graph/test/graph_users/usage_waterworks.hpp"` + trivial main. **Zero
warnings** (build log: 0 bytes). Compile ~4.0 s. Runs, exit 0, **18/18
facts [PASS]**, deterministic (byte-identical output across two runs).

## The pinned facts (all PASS on the gate run)

| # | fact | status |
|---|---|---|
| P0 | build: 7 junctions, 20 arcs = 10 pipes × both directions, `is_graph()` | PASS |
| P1 | own 128-mask node-side sweep: global min cut == 7, unique plant side {0,1,2} (city {3,4,5,6}) | PASS |
| P2 | own 1024-mask valve sweep: cheapest plant-to-city isolation == pipes 1-3 (3) + 2-3 (4) = 7 (unique) | PASS |
| P3 | events kernel: global min cut weight == 7 | PASS |
| P4 | side == the CITY side {3,4,5,6} (complement {0,1,2}) — hand-traced phase 4 | PASS |
| P5 | own crossing scan of the reported side re-sums to 7 | PASS |
| P6 | the phase stream == hand trace {10,14,8,7,13,10} (n-1 = 6 phases) | PASS |
| P7 | range face agrees with the events face (weight + side) | PASS |
| G0 | gomory-hu tree streams n-1 = 6 tree edges | PASS |
| G1 | every tree edge carries the TRUE pair min cut (own pair oracle: (1,0)=10 (2,1)=13 (3,2)=7 (4,3)=8 (5,4)=14 (6,5)=10) | PASS |
| G2 | tree shape (determinism pin): parent == {0,0,1,2,3,4,4} | PASS |
| G3 | queries: min cut (plant 0, city 6) == 7 == the global cut; (3, 6) == 8 — both hand-derived | PASS |
| S0 | build: 6 stations, 4 dependency arcs, `is_graph()` | PASS |
| S1 | own 64-mask sweep: max closure == {0,1,2,5} weight 9, unique | PASS |
| S2 | events kernel: closure weight == 9 | PASS |
| S3 | the roster == {0,1,2,5}: booster 1 runs for the three intakes; west intake 3 + filter 4 stay off | PASS |
| S4 | own closure scan: reported roster is successor-closed, profit re-sums to 9 | PASS |
| S5 | range face agrees with the events face (weight + roster) | PASS |

The oracles are my OWN enumerations over my own tables (a node-side
sweep, a pipe-subset valve sweep with flood-fill, a closure sweep) —
never a re-implementation of Stoer-Wagner or Picard. The tree's SHAPE
(fact G2) is the algorithm's deterministic choice, not a mathematical
necessity (gomory-hu trees are not unique); each tree edge's WEIGHT is
checked against my own pair-cut oracle.

## What I tried first, and how I found the faces

1. **QUICKSTART.md first** (as instructed). 40 lines. This time it
   explicitly warns that the combinatorics family lives one namespace
   deeper (`mjz::graph_ns::opt_ns`) and that callbacks must be noexcept —
   both warnings saved me real compile errors. (The mailroute report
   says the opt_ns sentence wasn't there; it is now. Good fix.)
2. **Grepped ALGO.md** for `### opt/cut.hpp`: the catalog —
   `global_min_cut_result_t` ("cut weight + one side"), Stoer-Wagner's
   O(n³)/O(n²) contracts, `max_closure_result_t` (int64 weight +
   in_closure mask), the per-kernel "range face / events face" split.
   ALGO.md is a reviewer's catalog (with style verdicts), not a manual —
   but it pointed at exactly the right struct names and complexities.
3. **Read `graph/opt/cut.hpp` itself** (~720 lines). The top banner is
   the real manual: the undirected convention ("the rows are SYMMETRIC
   ... each undirected edge present as both arcs, ITS WEIGHT ON EACH")
   and the events-faces' callback shapes (`weight_of_edge(+edge_index)`,
   `node_weight_of(+node_index)` signed for the closure). I hand-derived
   everything from this file before running anything.
4. **Read the sibling** `usage_mailroute.hpp` for the file shape (pin
   lambda, `[PASS]/[FAIL]` idiom, the unqualified `using` lift) and its
   report for the report shape.
5. **Wrote a /tmp probe** with the pipe graph, closure graph and
   gomory-hu. It compiled and matched my hand traces (cut 7, side
   {3,4,5,6}, phase stream {10,14,8,7,13,10}, closure {0,1,2,5}=9,
   queries 7 and 8) — after the stumbles recorded below. Then I wrote
   the deliverable.

## Time-to-first-compiling-line

~20 minutes of reading before typing (QUICKSTART 2 min, ALGO grep +
section 5 min, cut.hpp 10 min, sibling 3 min), then the probe compiled
on the first attempt — modulo one `-Wformat` warning (my own). Paid in
reading time, not compile-error cycles. Total session to a passing gate
+ this report: ~75 min.

## Smooth parts

- Both faces of every kernel exist and agree: the events twin
  (callback-driven, streams the interesting moments) and the plain
  range face returned identical weights and sides for the min cut AND
  the closure — 2 facts each pinned for free.
- The events streams are genuinely useful: Stoer-Wagner's
  `on_phase_weight` let me pin the full hand-traced phase sequence
  {10,14,8,7,13,10} — a much stronger determinism check than the final
  number alone.
- The undirected convention is documented in one place and actually
  works: symmetric rows, weight on each arc, pairs counted once
  (parallel arcs would scale a cut exactly as intended).
- `make_basic_forest(rows)` + `is_graph()` + template deduction
  (`calculate_global_min_cut_undirected_events(net, cb, cb)` — no `<>`)
  — zero friction on the graph-building side.
- Determinism: hand-traced exact outputs (phase stream, side, closure
  mask) matched first try and never wobbled across runs.

## Confusing parts (chronological, with exact errors)

- **THE BIG ONE — the weight callback is indexed by FLAT CSR ARC ID,
  not by pipe number.** 10 pipes ⇒ 20 arcs, and the weights table needs
  20 entries (each pipe's capacity on BOTH arcs). My first probe fed the
  range face a natural 10-entry per-pipe table. No error. No warning. It
  read past the end of the weights vector and **answered 9 instead of
  7** — a perfectly plausible wrong answer. `is_graph()` does not catch
  it; nothing checks the table length. The banner's "its weight on each"
  line is the convention, but it only parses AFTER you've been bitten.
  This is my top worry below.
- **A captureless noexcept lambda cannot read a LOCAL constexpr table.**
  My first weight callback: `[](uintlen_t e) noexcept { return cap[e]; }`
  with `cap` declared inside `main()`:
  ```
  /tmp/waterworks_probe.cpp:8:46: error: 'cap' is not captured
      8 |       net, [](uintlen_t e) noexcept { return cap[e]; });
        |                                              ^~~
  note: the lambda has no capture-default
  ```
  Fix: hoist the table to namespace scope (or capture it). Not the
  library's fault, but the no-capture + noexcept + callback trio makes
  this an easy first-timer slip.
- **Forgetting the events twin's third argument** (on_phase_weight):
  ```
  error: no matching function for call to
  'calculate_global_min_cut_undirected_events(
     mjz::graph_ns::traversal_result_t<>&, main()::<lambda(mjz::uintlen_t)>)'
  note: candidate expects 3 arguments, 2 provided
  ```
  Readable, fixed in seconds.
- **The noexcept wall is real** (QUICKSTART warned me, and I still
  tripped it once with a plain collector lambda):
  ```
  error: no matching function for call to
  'calculate_global_min_cut_undirected_events(...)'
  note: constraints not satisfied
  note: '(& on_phase_weight)->main()::<lambda(unsigned int)>
         ((& weight_of_edge)->main()::<lambda(mjz::uintlen_t)>
         ((+ edge_index)))' is not 'noexcept'
  ```
  The "is not 'noexcept'" note is the useful line — buried under ~20
  lines of constraint noise. g++ spells it out eventually.
- **The -Wformat stumble** (`uintlen_t` is 64-bit; my probe printed a
  `tree.parent` entry with `%u`):
  ```
  warning: format '%u' expects argument of type 'unsigned int', but
  argument 2 has type 'long unsigned int' [-Wformat]
  ```
  My own bug; casts fixed it.
- **My own arithmetic slip while pinning** (not the library's): I wrote
  the closure mask as `0x39` / `0b111001` before remembering 0x39 is 57
  DECIMAL — the roster {0,1,2,5} is mask 39 = 0b100111. The gate's one
  [FAIL] caught it immediately; that is exactly what the pins are FOR.
- **Conceptual asymmetry, no error**: the cut faces take a per-ARC
  weight callback, the closure face a per-NODE SIGNED callback, and the
  closure result is int64 while the cut results are weight_t-generic.
  All documented; easy to conflate when switching kernels in one file.

## Honest verdict — would I use this library again?

Yes, for exactly this class of problem. The contracts are precise, both
answers were exactly my hand derivations (7 with both sides; 9 with the
unique roster), the events streams enabled phase-by-phase determinism
pins, and the gomory-hu bonus cross-check corroborated the global cut
from a completely different algorithm. The strongest confidence signal
a black-box user can get: my hand-traced Stoer-Wagner phase stream
{10,14,8,7,13,10} matched the kernel's stream digit for digit.

The cost of entry is documentation, not capability: the load-bearing
convention — weights indexed by flat CSR ARC id, 20 entries for a
10-pipe undirected graph — lives in one banner sentence, and violating
it fails SILENTLY with a plausible wrong answer. A one-line assert
(table length == edge count) in the range faces, or one sentence in
QUICKSTART, would remove my only real failure mode. I'd budget "read
the one header end-to-end" (10–15 min) before the first line of user
code; having done that once, I would reach for this library again.

Score: **algorithms 9/10, API surface 7/10, docs/onboarding 5/10.**
