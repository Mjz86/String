# UX usage — metrotimes: honest first-time-user report

**Who**: competent C++20 dev, using `mjz::graph_ns` for the FIRST time.
**Task**: a single-track metro line's timetable — six departure events
whose times must satisfy headway/spacing constraints of the form
x_j - x_i <= c (or its negation), solved as a difference-constraint
system with `calculate_difference_constraint_bounds` — the LATEST
feasible timetable (the greatest solution against the virtual zero
root), plus a second, infeasible system (a negative cycle) whose
failure contract (bounds + negative-cycle witness walk) had to be
pinned. Everything hand-solved BEFORE any library call; my own naive
Bellman-Ford oracle over my own constraint table is the ground truth.
**Deliverable**: `../usage_metrotimes.hpp`, entry `run_metrotimes()`
(returns failure count; 0 = all pins verified). Both faces used on
purpose: the **core** kernel (the pair return: bounds + witness) for
the feasible system, the **`_checked` twin** (witness out through the
pointer, bounds back) for the infeasible one — the twin is the
convenience face when you only care "is it feasible + what broke",
and its empty-witness==feasible doc is the cleanest feasibility query;
each face's answer was cross-pinned against the other's (M10, M19).

**Build**: g++ (Debian 14.2.0-19) 14.2, `-std=c++2a -O1 -Wall
-Wextra -I mjz_lib`, TU = `#include
"graph/test/graph_users/usage_metrotimes.hpp"` + trivial main (the
brief's exact gate shape). **Zero warnings** (build log: 0 bytes).
Compile ~3.3 s. Runs, exit 0, **20/20 facts [PASS]**, deterministic
across repeated runs (byte-identical output). Bonus check: the header
also compiles from a foreign directory by its own path with **no -I
flags** (QUICKSTART's standalone promise — it held), same 20/20.

## The pinned facts (all PASS on the gate run)

| system | fact | status |
|---|---|---|
| 1 evening procession (6 events, 12 constraints) | build: 6 events / 12 edges, `is_graph()` | PASS |
| 1 | CSR edge set == my 12 designed (from,to) pairs (own scan) | PASS |
| 1 | witness empty == feasible | PASS |
| 1 | latest timetable == hand-solved greatest solution `[-33,-26,-21,-16,-5,0]` | PASS |
| 1 | all 12 constraints satisfied (0 violations, own scan) | PASS |
| 1 | every bound <= 0 (the virtual root's x_i <= 0) | PASS |
| 1 | maximality: every nonzero bound tight on an in-edge; D5's 0 is the root's own edge | PASS |
| 1 | induced headways == hand table `[7,5,5,11,5]`, each >= the 5-min floor | PASS |
| 1 | my naive Bellman-Ford oracle: feasible, bounds IDENTICAL to the library's | PASS |
| 1 | `_checked` twin: same bounds + same (empty) witness | PASS |
| 2 impossible stretch (3 events) | build: 3 events / 3 edges, `is_graph()` | PASS |
| 2 | witness non-empty == infeasible (hand: x0 <= x0 - 4) | PASS |
| 2 | witness == my hand trace of the kernel's SPFA: walk `[1 -> 2 -> 0]` | PASS |
| 2 | witness is a real closed walk (every step + closing step are edges, own scan) | PASS |
| 2 | walk weight sum == -4 < 0 | PASS |
| 2 | witness covers exactly the live component {0,1,2} | PASS |
| 2 | returned bounds are NOT a timetable (>= 1 violated constraint — forced by the negative cycle) | PASS |
| 2 | my oracle agrees: relaxation still moves after n rounds == infeasible | PASS |
| 2 | core face == checked twin (bounds + witness identical) | PASS |
| bonus | empty forest answers empty bounds, callback never touched | PASS |

Design honesty note: the brief phrased constraints as "x_j - x_i <= c
(event j at least c minutes after event i, or bounded before)". Those
are the two directions of one encoding: `x_j - x_i <= c` is a plain
edge i->j weight c, while "at least c after" (>=) arrives as the
reversed edge j->i with weight -c. Both appear in my table, and the
direction convention was derived by hand from the header banner before
any call. One first-timer surprise worth flagging: the virtual root
pins x_i <= 0, so the GREATEST solution is always non-positive —
"latest" is measured against a reference the solver itself introduces.
I framed it as minutes before the maintenance-window start so the
negative times read naturally.

## What I tried first, and how I found the faces

1. **QUICKSTART.md first** (as instructed). The preamble, the rows CSR
   builder, the callback-noexcept warning, and (this time) an explicit
   heads-up that the opt kernels live one namespace deeper in
   `mjz::graph_ns::opt_ns` — pre-announced, so no surprise there.
2. **Grepped ALGO.md** for `### opt/constraints.hpp`: the catalog gave
   the kernel summaries (core + `_checked` twin, "empty witness ==
   feasible contract documented"), complexity notes (condensation walk
   + per-SCC-confined SPFA), and the reviewer's verdicts. It is a
   reviewer's catalog, not a manual — but it pointed exactly at the
   right contracts.
3. **Read `graph/opt/constraints.hpp` itself** (239 lines, the real
   manual). The banner states the model precisely: edge j -> i with
   weight w carries x[i] <= x[j] + w; virtual root x_root = 0 carries
   x[i] <= 0 for every i; the returned vector is the GREATEST solution;
   a negative cycle means infeasible and the witness is the cycle's
   node walk. I derived my edge table from this by hand and
   hand-solved the 6-variable system on paper (latest-first chain
   reasoning: x5 = 0, x4 = -5, x3 = -16, x2 = -21, x1 = -26,
   x0 = -33, with the window/slot constraints slack) before any call.
4. **Read the sibling `usage_mailroute.hpp` + its report** for the file
   shape (guard, banner with trail notes, pin lambda, the unqualified
   using-lift at the bottom). Its report also warned me about -Wformat
   with uint64_t — pre-empted with casts.
5. **Wrote a /tmp probe with my natural first-guess call** —
   `calculate_difference_constraint_bounds<int64_t>(g, cb)` — which
   FAILED to compile (the trap below). Grepped the repo for the kernel
   name, found the library's own fuzz round
   `graph_fuzz/constraints/s19_difference_constraints.hpp`, and read
   off the correct shape: `<version_t{}, int64_t>` — BOTH template
   arguments spelled.
6. **Probe #2**: the corrected call, both systems, both faces. It
   compiled clean first try and matched my hand derivations EXACTLY:
   bounds `[-33,-26,-21,-16,-5,0]` (witness empty), and for the
   infeasible triangle witness `[1,2,0]` with break-time bounds
   `[-24,-16,-12]` — the exact values my SPFA hand-trace predicted.
   Then I wrote the deliverable.

## Time-to-first-compiling-line

**~40 minutes before the first compiling line** (QUICKSTART 2 min,
ALGO.md grep 4 min, constraints.hpp read 10 min, mailroute + report
6 min, hand-solve of both systems ~15 min including the SPFA trace,
the failed probe + fuzz-round lookup ~5 min). The first compiling
line was the corrected probe — my very first attempt at calling the
kernel was the only thing that ever failed to compile. Total session
to a passing gate + this report: ~80 min.

## Smooth parts

- The banner in `constraints.hpp` is a genuinely good manual: the
  edge convention (u->v weight w ⟺ x_v <= x_u + w), the virtual root,
  and "greatest solution" are each stated in one sentence, and I got
  the direction right on the FIRST hand-derivation — my hand-solved
  timetable matched the solver exactly, to the minute.
- `make_basic_forest(rows)` + `is_graph()` is the same instant shape
  mailroute had; my constraint table derives the CSR, and the
  edge-set cross-check (M2) validated the build for free.
- Determinism is real: exact bounds, exact witness `[1 -> 2 -> 0]`,
  byte-identical across runs — I pinned internals-level facts (the
  SPFA's own witness rotation) without fear.
- The failure contract is clean: empty witness == feasible,
  non-empty == infeasible with a REAL closed negative walk (my own
  checker verified every step + the closing step + the sum), and both
  faces (core pair return, checked out-param twin) agreed exactly.
- The math is solid: the library's bounds were identical to my naive
  n+1-round Bellman-Ford oracle on a feasible system, and the
  infeasible case agreed on the verdict.

## Confusing parts (chronological, with exact errors)

- **THE TEMPLATE-ARG TRAP (my one real compile failure).** `dist_t`
  never appears in the kernel's parameter list — only in the return
  type and the requires-clause — so it CANNOT be deduced and must be
  spelled as an explicit template argument. But the FIRST slot of
  `template <version_t version_v = ..., class dist_t, class R ...>`
  is `version_t`, so my natural first guess
  `calculate_difference_constraint_bounds<int64_t>(g, cb)` failed:
  ```
  error: no matching function for call to
  'calculate_difference_constraint_bounds<int64_t>(
  mjz::graph_ns::traversal_result_t<>&, main()::<lambda(mjz::uintlen_t)>)'
  ...
  note: type/value mismatch at argument 1 in template parameter list
  for 'template<mjz::version_t version_v, class dist_t, class R, class auto:134> ...'
  note:   expected a constant of type 'mjz::version_t', got 'int64_t'
  ```
  The call must spell BOTH: `<version_t{}, int64_t>`. Nothing
  user-facing documents this — I found the shape in the library's own
  fuzz round (s19). One example line in the banner (or QUICKSTART)
  would remove the only wall I hit.
- **The noexcept callback wall** (pre-warned by QUICKSTART, verified
  deliberately): dropping `noexcept` from the weight lambda fails with
  ```
  note: '(& weight_of_edge)->main()::<lambda(mjz::uintlen_t)>(
  (+ edge_index))' is not 'noexcept'
  ```
  Readable once you know the idiom; noisy if you don't.
- **The witness ORDER convention is under-documented.** The banner
  says "the witness is the cycle's node walk"; the walk ORDER (walk
  direction, and that the LAST node closes back to the FIRST) is only
  derivable by reading the `chain_closes_from` + `std::ranges::reverse`
  code. I hand-traced the SPFA (FIFO dedup worklist) to predict
  `[1,2,0]` and it held exactly — but a first-timer who guesses the
  wrong rotation order has no doc to appeal to.
- **The infeasible-case bounds have no stated contract.** The banner
  says the greatest solution does not exist; it never says what the
  returned bounds contain then. (They are mid-flight SPFA values —
  mine happened to be `[-24,-16,-12]`, matching my trace, but I
  deliberately pinned only the mathematically-forced property "at
  least one constraint is violated", not the values.) A sentence
  "bounds are undefined when the witness is non-empty" would be
  honest and cheap.
- **uintlen_t is uint64_t** — `-Wformat` territory; pre-empted by
  mailroute's report (`(unsigned long long)` casts everywhere).
- **The standalone-TU entry lift**: the sibling usage files tuck
  their entries into namespaces, so the plain `int main(){ return
  run_metrotimes(); }` TU needs the `using metrotimes_usage::run_metrotimes;`
  lift — same first-timer discovery mailroute recorded.

## Honest verdict — would I use this library again?

Yes — for exactly this class of problem (timetables, scheduling,
anything that reduces to x_j - x_i <= c). The core algorithm is
excellent: condensation walk + per-SCC SPFA beats my naive n-round
Bellman-Ford handily on structure while returning the identical
answer; the failure path (empty witness == feasible, real closed
negative walk otherwise) is the cleanest infeasibility contract I
have used; and every internals-level prediction I made from reading
the code (bounds, witness rotation, even the break-time values)
matched byte-for-byte. The costs of entry are one API trap (the
positional version_t/dist_t template arguments — my only compile
failure, and its fix lives in a fuzz file, not in user docs) and
conventions that live in the header banner rather than a manual.
Budget 15 minutes to read the one header end-to-end first; having
done that, I would reach for this family again without hesitation.

Score: **algorithms 9/10, API surface 6/10, docs/onboarding 5/10.**
