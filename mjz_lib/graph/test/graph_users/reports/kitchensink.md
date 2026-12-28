# UX usage — kitchensink: honest first-time-user report

**Who**: competent C++20 dev, using `mjz::graph_ns` for the FIRST time.
**Task**: the food truck's dinner rush — (R) an 8-prep-step,
2-station-slot resource-constrained critical-path LIST schedule
(hand-derived priorities, hand-traced greedy schedule, makespan
cross-checked against my OWN work-conserving two-station time-stepped
simulation and the critical-path bound), (C) a forgotten mutual
dependency plus a self dependency — pinning the SCC filter's
unschedulable contract, (M) the recurrence MII of a repeatable order
line — hand-derived steady-state interval with the exact rational
22/3. Hand-derive everything first, pin every fact.
**Deliverable**: `../usage_kitchensink.hpp`, entry `run_kitchensink()`
(returns failure count; 0 = all pins verified).

**Build**: g++ (Debian 14.2.0-19) 14.2, `-std=c++2a -O1 -Wall -Wextra
-I …/mjz_lib`, TU = `#include "graph/test/graph_users/usage_kitchensink.hpp"`
+ trivial main. **Zero warnings** (build log: 0 bytes). Compile ~3.5 s.
Runs, exit 0, **25/25 facts [PASS]**, deterministic across repeated runs
(byte-identical). Bonus check: the header also compiles STANDALONE — a
TU including it by full path with NO `-I` flags (QUICKSTART's claim,
verified). The header is 551 lines — above the ~150–400 target: ~90 of
them are the required hand-derivation banner, ~80 more are
comments/blanks; the executable statements are ~380. Two kernels ×
three scenarios × three oracles did not fit in 400 lines at this
formatting, and I preferred complete derivations over hitting the
number.

## The pinned facts (all PASS on the gate run)

| case | fact | status |
|---|---|---|
| R rush (8 steps, 2 station slots, 8 dep arcs) | build 8 nodes/8 arcs, `is_graph()` | PASS |
| R | own leaf-first DP == hand priorities `[21,12,17,13,9,11,6,2]` (critical path 0-2-5-6-7 = 21) | PASS |
| R | exact schedule order == hand trace `[0,2,3,1,5,4,6,7]` | PASS |
| R | exact starts == hand table `[0,6,4,4,9,10,15,19]` (the greedy is NOT work-conserving: unit B idles [0,4) though step 1 is ready) | PASS |
| R | makespan == 21 | PASS |
| R | own two-station time-stepped simulation == makespan 21 (oracle cross-check) | PASS |
| R | makespan 21 == critical-path bound → the 2-station greedy schedule is optimal (resource bound never binds) | PASS |
| R | strict replay: every step starts at/after every dep's finish | PASS |
| R | strict replay: 2 stations never double-booked (own greedy interval packing) | PASS |
| R | strict replay: all 8 steps scheduled exactly once | PASS |
| R | replay span == returned makespan == max(start+lat) | PASS |
| R | events face == plain face: `on_schedule(node,start)` == (order, starts) in schedule order | PASS |
| C cycle (mutual dep 1<->2, self dep 3->3, downstream 4->1) | build 5 nodes/4 arcs, `is_graph()` | PASS |
| C | `on_unschedulable` fires for exactly the cyclic trio, ASCENDING `[1,2,3]` (nontrivial SCC {1,2} + self-dep 3) | PASS |
| C | the trio keeps the start sentinel `uintlen_t(-1)` | PASS |
| C | order == `[4,0]`: the cyclic trio never enters the schedule | PASS |
| C | makespan == 5 (both survivors start 0) | PASS |
| C | step 4 — waiting on the CYCLIC step 1 — still runs at start 0: an unschedulable dep is DROPPED, not awaited | PASS |
| C | on_schedule stream == `(4,0),(0,0)` (events == plain face) | PASS |
| M MII (line loop + fryer loop, 5 stages, 5 arcs) | build + flat edge ids row-major, my (u,v,lat,dist) fill aligns (own `get_edge_from/get_edge_to` check) | PASS |
| M | combined MII == 8 == ceil(22/3): the line loop binds; the exact max cycle ratio is the rational 22/3 | PASS |
| M | line loop alone == 8 (22/3) | PASS |
| M | fryer loop alone == 6 (11/2 = 5.5) | PASS |
| M | the 8-step rush DAG answers 0 (no cycle → no recurrence bound) | PASS |
| M | zero-distance self recurrence answers the unbounded sentinel max_latency × node_count = 5×1 = 5 | PASS |

## What I tried first, and how I found the faces

1. **QUICKSTART.md first** (as instructed). The preamble, the
   rows-of-targets CSR builder, the callback-noexcept rule, and the
   note that the `graph/opt/*.hpp` family lives one namespace deeper —
   all useful (I still tripped the namespace, see below: reading too
   fast is a first-timer constant).
2. **Grepped ALGO.md** for `### opt/schedule.hpp`: the two-kernel
   catalog — per-kernel summary, complexity, output contracts, and the
   verdict line "an unguarded clean-rows CONTRACT file (junk deps are
   UB by contract; the signature does not SAY so)". ALGO.md is a
   reviewer's catalog, not a manual — but it pointed at exactly the
   right facts and at the one contract I had to respect.
3. **Read `graph/opt/schedule.hpp`** (549 lines) end-to-end. The top
   banner is the real manual: for the list scheduler — "row n = the
   nodes n waits for", latencies/resource uses/capacities, the
   unschedulable contract (nontrivial SCC or self edge →
   `on_unschedulable` ascending), priorities = longest latency path to
   a leaf (ties by node id), the head starts at max(dep finishes, the
   k-th smallest unit free time, k = use count), returns (order, start
   per node, makespan); for the MII — RecMII = ceil(max cycle ratio),
   the Karp/Dinkelbach sketch, no cycle → 0, the unbounded sentinel
   max_latency × node_count. I hand-traced BOTH kernels on paper from
   the banner + code BEFORE running anything, including the pop-by-pop
   unit arithmetic for all 8 steps.
4. **Read `usage_mailroute.hpp`** for the file shape (banner with trail
   notes, pin lambda, unqualified using-lift) and its report for this
   report's shape. Its trail notes (flat CSR arc ids, no-callback
   plain faces, printf casts) saved me two stumbles.
5. **Wrote a /tmp probe** (all three scenarios, raw prints). The first
   compile FAILED — the `opt_ns` namespace, the exact error below.
   One `using namespace mjz::graph_ns::opt_ns;` later it compiled
   clean, and on the FIRST run every hand number matched: the order,
   the start table, the makespan, the unschedulable trio, all six MII
   answers. Then I wrote the deliverable.

## Time-to-first-compiling-line

**~22 minutes**: ~13 of reading (QUICKSTART 2, ALGO.md section 4,
schedule.hpp 5, mailroute shape 2), ~7 writing the probe; the first
compile attempt failed on the namespace (real error, quoted below);
the one-line fix compiled clean ~2 minutes later and every hand
derivation matched on the first execution. Total session to a passing
gate + this report: **~75 min**.

## Smooth parts

- The list scheduler's banner states the whole contract; my end-to-end
  paper trace (pop order, per-pop start arithmetic, which unit takes
  the step) matched the kernel EXACTLY — order `[0,2,3,1,5,4,6,7]`,
  starts `{0,6,4,4,9,10,15,19}`, makespan 21 — on the first run.
  Determinism is explicit (ties by node id), so exact pinning works.
- Two independent engines agreed: the kernel's event-driven greedy and
  my own work-conserving time-stepped simulation both landed on the
  makespan 21, which equals the hand critical-path bound — so the
  2-station schedule is provably optimal, and the kernel's answer is
  cross-checked, not just trusted.
- `auto [order, start_of, makespan] = calculate_…(…)` just works —
  `mjz::tuple_t` carries the structured-binding faces. Template
  deduction everywhere; I never wrote `<>` or a result type.
- The MII kernel is genuinely exact: hand rational 22/3 → 8, 11/2 → 6,
  DAG → 0, zero-distance cycle → the documented sentinel 5×1 = 5. No
  floats anywhere, and every one of the six answers matched the
  hand derivation first try.
- The events face streams exactly `(node, start)` pairs in schedule
  order — one pinned identity with the plain face, no surprises.
- `g::dummy_lambda_t{}` (QUICKSTART's no-op) works for the scheduler's
  event callbacks — I used it where I didn't need the stream.

## Confusing parts (chronological, with exact errors)

- **The QUICKSTART preamble does not reach this family.** The schedule
  kernels live in `mjz::graph_ns::opt_ns`; the documented preamble
  silently misses them. Compiling with only the preamble:
  ```
  error: 'calculate_critical_path_list_schedule' was not declared
  in this scope; did you mean
  'mjz::graph_ns::opt_ns::calculate_critical_path_list_schedule'?
  ```
  (My own fault too — the QUICKSTART combinatorics paragraph DOES
  warn "one namespace deeper". g++'s "did you mean" bailed me out.
  One sentence in the preamble section would kill this wall for good;
  mailroute hit the identical one.)
- **The MII weight callbacks are keyed by FLAT CSR EDGE IDS
  (row-major), not by (node, dep) pairs.** The banner never says
  "row-major" and shows no example; `latency_of_edge(edge_index)` takes
  the flat id. I filled my per-edge tables through `index_range()` and
  verified every id's (from, to) with `get_edge_from/get_edge_to` before
  trusting any number (pinned as M0). A wrong assumption here (e.g.
  per-node keying) would produce silently wrong answers, not an error.
- **The greedy is NOT work-conserving — nowhere documented in so many
  words.** The ready list's priority order rules, not the clock: unit B
  idles [0,4) although step 1 is ready from cycle 0, because pops 2 and
  3 outrank it. My first paper instinct was a clock-driven greedy; I
  only got the exact start table after re-tracing the code's pop loop.
  (The behavior is standard list scheduling — but a "the list rules,
  stations may idle" sentence would have saved a re-derivation.)
- **A node downstream of a CYCLE still runs.** My first paper pass
  blocked step 4 (it waits on the cyclic step 1 — forever); the
  banner's exact wording "the ready nodes (every SCHEDULABLE dep
  done)" says otherwise, and the kernel confirmed: unschedulable deps
  are DROPPED from the readiness and start accounting, not awaited.
  Surprising-but-documented-in-four-words semantics — I'd have
  preferred an explicit sentence in the unschedulable contract.
- **Which STATION serves a step is not in the answer.** The tuple
  carries start cycles only, no unit identity; I reconstructed a
  feasible 2-station packing myself (and pinned it). Fine for
  makespan questions, thin for "print the staff schedule".
- **The 7-parameter signature with no default no-op callbacks.** Every
  call must spell all five callbacks (latency, use, capacity,
  on_schedule, on_unschedulable) even when two are dummies — the
  requires-clause states the arity, but a plain face returning the
  tuple would be friendlier (the events face is the only way to watch
  the schedule, yet the tuple already carries the same facts).
- **The answer vectors use two different index conventions.**
  `start_of` is NODE-indexed with `uintlen_t(-1)` sentinels for
  unscheduled nodes, while `order` is by schedule POSITION. Conflating
  them is the easy first-timer mistake (I double-checked every use).
- **The clean-rows contract is not stated at the signature** (it is
  ALGO.md's own verdict line): junk deps flow raw into `make_inv` and
  the state arrays — UB by contract. I fed exact rows only, but the
  signature does not warn; a ` MJZ_NODISCRAD `-style doc comment or an
  `is_graph()`-style guard idea at least documented in the banner
  would help.
- **Minor printf dance**: `uintlen_t` is `uint64_t`, so `%llu` +
  casts everywhere (no `-Wformat` hit for me — mailroute's report
  warned me in advance).

## Honest verdict — would I use this library again?

Yes, for exactly this class of problem. The scheduling kernels' model
is precisely stated in the banner, the answers are deterministic
enough to pin to the last cycle (my exact hand traces — order, start
table, makespan — matched on the first run), the SCC filter's
unschedulable contract is honest and exactly as documented, and the
MII's exact-integer math answered every hand rational (22/3 → 8,
11/2 → 6, the unbounded sentinel) first try. The oracle discipline
(the work-conserving simulation + the strict replay) independently
confirmed everything the kernel said, which is the strongest confidence
signal a black-box user can get: 25/25 facts, zero warnings,
deterministic.

The costs of entry are documentation and API shape, not capability:
the QUICKSTART preamble still omits `opt_ns` (the one real compile
error against the documented path), the MII's flat edge-id keying is
an undocumented-in-one-place convention, the not-work-conserving
greedy and the dropped-dep semantics live in banner wording rather
than explicit contract sentences, and the 7-callback surface has no
plain face. I'd budget "read the one header end-to-end" (~10 min)
before the first line of user code — having done that once, I would
happily reach for this family again for any resource-constrained
scheduling or recurrence-bound question.

Score: **algorithms 9/10, API surface 6/10, docs/onboarding 5/10.**
