# UX usage — crowdlane: honest first-time-user report

**Who**: competent C++20 dev, using the `mjz::graph_ns` pressure family
(`graph/opt/pressure.hpp`) for the FIRST time.
**Task**: "crowdlane" — a bus line's day on one shared depot lane: 10 trips,
each a `[begin,end)` time window, plus each trip's pickup minutes. Find the
crush load (concurrent trips at the worst minute), where the peak sits, and
where the lane must be SPLIT when the crush exceeds the 3-bus limit — via
`calculate_pressure_profile` (difference array) and
`calculate_live_range_splits` (linear-scan-style splitting). Hand-derive the
whole day FIRST (my own per-minute occupancy scan is the oracle), pin every
fact; include an overlap-free gap, a boundary-touching case (end == begin),
the half-open contract, and the split kernel's dead-tail/unhealable paths.
**Deliverable**: `../usage_crowdlane.hpp`, entry `run_crowdlane()` (returns
failure count; 0 = all pins verified).

**Build**: g++ (Debian 14.2.0-19) 14.2, `-std=c++2a -O1 -Wall -Wextra
-I …/mjz_lib`, TU = `#include "graph/test/graph_users/usage_crowdlane.hpp"`
+ trivial main. **Zero warnings** (build log: 0 bytes). Compile ~3.0 s.
Runs, exit 0, **20/20 facts [PASS]**, byte-identical across repeated runs
(verified 2x consecutive + earlier runs; deterministic).

## The pinned facts (all PASS on the gate run)

| section | fact | status |
|---|---|---|
| H (oracle, own scan) | crush load 5 on minutes 6..9 (first crush minute 6) | PASS |
| H | midday lull 16..35 is 20 minutes of zero (load 1 either side) | PASS |
| H | evening wind-down 54..59 zero (6 minutes) | PASS |
| H | half-open hand rule: minute 8 (T1 end == T4 begin) 5 not 6; minute 44 (T6 end == T8 begin) 2 not 3 | PASS |
| P (profile kernel) | size 60 == point_count | PASS |
| P | difference array == my naive scan at ALL 60 minutes | PASS |
| P | profile == the banner's hand run-list (written before any call) | PASS |
| P | crush load 5, peak minutes {6,7,8,9} | PASS |
| P | lull 16..35 all zero (overlap-free gap) | PASS |
| P | boundary-touch contract: minute 8 == 5 not 6, minute 44 == 2 not 3 (end minute never counts) | PASS |
| S (split kernel, limit 3) | uses forest: 10 rows, 19 pickup entries, verbatim copy | PASS |
| S | healable: returns true | PASS |
| S | exact plan == hand trace: T1 off@6 (dead tail, resume == uintlen_t(-1)), T2 off@6 back@11, T3 off@8 back@15, in emission order | PASS |
| S | pick rule: every resume == the victim's next pickup after the cut; the boarders AT the cut minutes were never picked | PASS |
| S | replay: max load 3 == limit, no minute over (own re-scan oracle) | PASS |
| S | replay == hand table 2 (6..9 drop 5->3, minute 15 -> 1, lull stays 0) | PASS |
| U (micro-case) | unhealable night owl: 4 trips all boarding at minute 2 -> false | PASS |
| U | no partial plan: split stream empty on the false path | PASS |
| C (micro-case) | clamped end: [3,10) on 8-minute timeline -> {0,0,0,1,1,1,1,1}, size 8 | PASS |
| C | inverted [5,2) and empty [7,7) windows cover nothing | PASS |

The scenario deliberately carries both required edge cases: the midday lull
(minutes 16..35, nothing on the lane) and two boundary-touching pairs
(T1's end 8 == T4's begin 8, inside the crush; T6's end 44 == T8's begin 44,
in the afternoon) — the profile stays flat across both, which is exactly the
half-open `[b,e)` contract pinned in facts H3/P5.

## What I tried first, and how I found the faces

1. **QUICKSTART.md first** (as instructed). 40 lines. The preamble, the
   rows-of-targets CSR builder, the callback-noexcept warning, the lazy-view
   and copy-verbatim warnings — all useful. Crucially I read to the end,
   including the paragraph that says the `graph/opt/*.hpp` family lives ONE
   NAMESPACE DEEPER (`mjz::graph_ns::opt_ns`) — the plain preamble does NOT
   reach it.
2. **Grepped ALGO.md** for `### opt/pressure.hpp` (one grep, instant hit at
   the section). The catalog gave me the two kernels, their complexities,
   and the output contracts ("profile counts the ranges covering every
   point"; "while some point exceeds register_count … returns false when
   unhealable"). But the split kernel's INPUTS are not named in prose —
   only in the signature.
3. **Read `graph/opt/pressure.hpp`** (~320 lines). The banner IS the real
   manual: half-open `[begin,end)` windows, end clamped to point_count,
   inverted/empty windows skipped; the pick rule (furthest next use, ties
   by lower range id), the reload-holds-a-register rule ("a range whose
   only remaining use sits at p itself can never relieve p"), the dead-tail
   marker `resume == uintlen_t(-1)`, the replay promise, determinism. I
   hand-derived the full day from THIS file before running anything.
4. **Read the mailroute sibling** (`usage_mailroute.hpp`) for the file
   shape: banner-with-expectations, pin lambda, `[PASS]/[FAIL]` idiom,
   namespace + unqualified using-lift at the bottom.
5. **Hand-derived everything first** (this is where the real work was):
   my own per-minute occupancy scan of the 10 windows, the peak/minutes,
   the lulls, the boundary-touch readings; then a full by-hand simulation
   of the split kernel's event sweep for limit 3 — resident windows, heap
   keys, next-use rekeys, cut loop, re-entries — to predict the emission
   order `(T1,6,DEAD), (T2,6,11), (T3,8,15)` and the return `true`.
6. **Wrote a /tmp probe** with the raw prints — it compiled FIRST TRY with
   zero warnings and matched my hand trace exactly (profile, naive scan,
   split order, ok flag). Then the two documented walls were verified on
   purpose (see Confusing parts), then I wrote the deliverable.

## Time-to-first-compiling-line

~50 minutes before typing the probe: QUICKSTART 2 min, ALGO.md grep +
section 5 min, pressure.hpp end-to-end 15 min (it is dense), mailroute
shape 5 min, hand derivation + kernel simulation ~20 min, probe typing 5 min
— and the probe compiled and ran clean on the FIRST attempt, matching the
hand trace exactly. As with mailroute, the first-try success was paid for in
reading/deriving time, not in compile-error cycles. Total session to a
passing gate + this report: ~85 min.

## Smooth parts

- `calculate_pressure_profile(P, count, begins, ends)` is exactly the right
  shape: plain `std::vector<uintlen_t>` inputs, plain `std::vector` back,
  template deduction just works (no `<>`), and the O(R+P) answer matched my
  quadratic per-minute scan at all 60 minutes, first try.
- The split kernel's contract is honest and observable: `true`/`false`
  answer + a `(range, cut, resume)` callback stream; the false path emits
  NOTHING (no partial plan to second-guess), and the replay promise held —
  my own re-scan of the reshaped windows peaks exactly at the limit.
- Determinism is real: the pick order (furthest next use, ties by lower trip
  id) plus the event sweep gave my exact hand-predicted emission order,
  byte-identical across runs.
- The dead-tail / split distinction is well designed: a trip with no pickup
  left surrenders its tail outright (`resume == uintlen_t(-1)`), a trip
  with a future pickup re-enters exactly AT that pickup — my bus story maps
  onto it 1:1.
- `make_basic_forest(rows)` copies my pickup rows verbatim into the uses
  table; `node_count()`/`edge_count()` gave a free sanity pin (10 rows,
  19 entries).

## Confusing parts (chronological, with exact errors)

- **The QUICKSTART preamble does not reach this family** (the mailroute
  author's wall). I had read the opt_ns paragraph, so no error for me — but
  I verified the wall deliberately, compiling without the extra
  using-declaration:
  ```
  error: 'calculate_pressure_profile' was not declared in this scope; did
  you mean 'mjz::graph_ns::opt_ns::calculate_pressure_profile'?
  ```
  (g++'s "did you mean" saves you). One code-block change to QUICKSTART's
  "whole preamble" would remove this entirely — the warning exists but sits
  two paragraphs below the preamble people copy.
- **ALGO.md's split entry does not name its inputs in prose.** My first
  mental model was "pass the profile and a limit"; the kernel actually
  takes `point_count, begins, ends, uses-forest, register_count, on_split`
  and builds the profile internally. The truth is in the header banner,
  not the catalog.
- **My own hand-derivation was WRONG once** (no compiler involved): at
  minute 6 I first picked T3 as the victim — naive "furthest next use"
  reading says 15. But T3 boards AT minute 6 (its current key equals the
  crush minute), and the banner's rule "a range whose only remaining use
  sits at p itself can never relieve p" disqualifies it. Correct victims:
  T1 (dead tail), then T2. Reading the in-loop comments ("the reload case:
  read here, never a relief here") set me straight before I ran anything.
  Honest verdict: the rule IS documented — but it is stated three sentences
  after the "furthest next use" phrase that first sticks in your head.
- **The non-noexcept callback fails indirectly.** Verified deliberately
  (QUICKSTART warned; it is true). The top-line error is just:
  ```
  error: no matching function for call to 'calculate_live_range_splits(...,
  main()::<lambda(mjz::uintlen_t, mjz::uintlen_t, mjz::uintlen_t)>)'
  ```
  and only the deep constraint note says why:
  ```
  note: '(& on_split)->main()::<lambda(mjz::uintlen_t, mjz::uintlen_t,
  mjz::uintlen_t)>((+ range_index), (+ cut_point), (+ resume_point))' is
  not 'noexcept'
  ```
  The QUICKSTART warning made this a non-event, but the diagnostic itself
  buries the reason.
- **The uses table rides the CSR forest as a jagged row container.**
  `node_count()` IS the range count — the kernel reads `begins[r]` for
  every `r < node_count` with NO size guard (undersized begins arrays would
  read out of bounds silently; I kept them exactly equal, 10 = 10). And
  `is_graph()` is meaningless (and false) for this table since the "targets"
  are minutes (0..59), not node ids — nothing warns you not to sanity-check
  it that way.
- **Two faces for "how many ranges"**: the profile kernel takes `range_count`
  explicitly; the split kernel takes it from the forest's node_count. Easy
  to desync; keep them consistent by hand.
- **The dead-tail marker `uintlen_t(-1)`** has no named constant, so user
  code spells the sentinel exactly like the kernel does. Prints as
  18446744073709551615 if you are careless.
- **Minor printf dance**: `uintlen_t` is `uint64_t`, so `%llu` wants casts
  (same as mailroute hit); I print via `std::to_string` instead.

## Honest verdict — would I use this library again?

Yes, for exactly this class of problem (timeline pressure / interval
packing with a limit). The two kernels did precisely what the banner
promised, deterministically, on the first compile: the profile matched my
brute-force scan at all 60 minutes, the split plan matched my full
by-hand simulation of the event sweep down to the emission order, the
dead-tail and unhealable paths behaved exactly as documented (empty stream
on failure), and the replay promise survived my own re-scan oracle. That a
first-timer can hand-simulate a kernel from its header comment and get the
answer bit-for-bit is the strongest confidence signal a black-box user can
get.

The cost of entry is again documentation shape, not capability: the
namespace trap in QUICKSTART's copy-me preamble, the split kernel's inputs
living only in the signature + banner, the forest-as-jagged-rows convention
with its implied range count and no size guard, and the -1 sentinel. Budget
"read pressure.hpp end-to-end" (15 min) before the first line of user code;
having done that once, I would happily reach for this family again.

Score: **algorithms 9/10, API surface 7/10, docs/onboarding 5/10.**
