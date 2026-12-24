# UX usage — beltline: honest first-time-user report

**Who**: competent C++20 dev, using `mjz::graph_ns` for the FIRST time.
**Task**: a packaging line that runs a loop of 6 stations (s0..s5), two
product programs (day "twin belt" / night "night batch") with per-lot
array accesses with affine subscripts (i, i+1, 2i+1, 3i+1, 4i, 6i+2 …).
Question A: for chosen access pairs, does a loop-carried dependence exist
— the classic GCD test (`gcd_dependence_impossible`). Question B: from the
statement-order dependence graph I hand-derive (flow / output / carried
alike), run `calculate_dependence_distribution` and get the minimal
loop-distribution segments (a cut between adjacent statements is forbidden
iff a backward edge spans it). Hand-derive everything FIRST: my own GCD
arithmetic per pair, my own backward-edge list, my own segment assignment —
then pin. One pair provably INDEPENDENT (lanes can split), one genuinely
CARRIED pair (must stay together).
**Deliverable**: `../usage_beltline.hpp`, entry `run_beltline()`
(returns failure count; 0 = all pins verified).

**Build**: g++ (Debian 14.2.0-19) 14.2, `-std=c++2a -O1 -Wall -Wextra
-I …/mjz_lib`, TU = `#include "graph/test/graph_users/usage_beltline.hpp"`
+ trivial main. **Zero warnings** (build log: 0 bytes). Compile ~2.7 s.
Runs, exit 0, **13/13 facts [PASS]**, deterministic across repeated runs
(three runs byte-compared identical with `cmp`).

## The pinned facts (all PASS on the gate run)

| # | fact | status |
|---|---|---|
| G1 feed (s1 `feed[i]` write vs s2 `feed[i]` read, d=0) | kernel false == hand "0 = 0 every lot": a real every-lot flow — order s1 before s2 | PASS |
| G2 slot (s3 `slot[2i+1]` vs s4 `slot[2i+6]`, d=5) | kernel true == hand "0 = 5 never" — INDEPENDENT: the presses can take separate lanes | PASS |
| G3 box (s1 `box[3i+1]` vs s4 `box[6i+5]`, d=4) | kernel true == hand "−3i = 4 → i = −4/3, no integer lot" (gcd 3 ∤ 4; no cross-lot fix either) — INDEPENDENT | PASS |
| G4 tag (s2 `tag[4i]` vs s5 `tag[6i+2]`, d=2) | kernel false == hand "−2i = 2 → i = −1, outside the lot window" — conservative, not provably disjoint | PASS |
| G5 coat (s2 `coat[i]` vs s4 `coat[i+1]`, d=1) | kernel true (same-lot disjoint) — but the carry is CROSS-lot: my hand analysis forces the backward edge s4→s2 | PASS |
| A6 | my own `std::gcd` oracle agrees with the kernel on all five pairs — my hand table is the ground truth | PASS |
| B0 | build: 6 stations as 6 statements, 4 order edges, `is_graph()` | PASS |
| B1 | my own backward-edge scan: exactly one backward edge 4→2, forbidding cuts {3,4} | PASS |
| B2 | my lanes == hand assignment `[0,1,2,2,2,3]` = {s0}\|{s1}\|{s2,s3,s4}\|{s5} | PASS |
| B3 | my lanes valid AND maximal: carried pair s2,s4 whole, boundaries exactly at allowed cuts {1,2,5} | PASS |
| B4 | the kernel's literal output == my hand-trace of its source `[0,0,0,1,2,2]` (cuts at the FORBIDDEN {3,4}, glues the allowed {1,2,5}) | PASS |
| B5 | worry #1 CONFIRMED: the kernel's raw segments SPLIT the carried pair (s2 in seg 0 vs s4 in seg 2); my oracle is the answer of record | PASS |
| B6 | the G2-independent pair s3/s4 still shares a lane (glued by the belt recurrence) — independence necessary, not sufficient, for a split | PASS |

## What I tried first, and how I found the faces

1. **QUICKSTART.md first** (as instructed). The preamble, the
   rows-of-targets CSR builder, the honest-warnings list. Note: the
   `opt_ns` warning is in PROSE below the preamble code block — the
   two-line code block you actually copy does not include it. I still
   managed to miss it on my first probe (see confusing part 1).
2. **Grepped ALGO.md** for `### opt/dependence.hpp`: the catalog —
   `gcd_dependence_impossible(coefs_a, coefs_b, delta)` ("two ranges of
   coefficients (one per access) and the constant difference"), and
   `calculate_dependence_distribution` ("every backward edge (dep >
   statement) forbids cuts in (statement, dep] … then segment ids assign
   by ascending non-forbidden cuts"). ALGO.md is a reviewer's catalog,
   but for this file it gave the exact I/O contract in two sentences.
3. **Read `graph/opt/dependence.hpp` itself** (115 lines — the smallest
   family header here). The top banner is the real manual: the GCD model
   (two accesses `a·I + ca` / `b·I + cb`, ONE shared index vector, delta
   = cb − ca), and the distribution model (row s = prerequisites, client
   normalizes flow/anti/carried alike; backward edge forbids every cut
   strictly between; numbered points 1–3). I hand-derived the whole
   beltline table and segment assignment from this file BEFORE any call.
4. **Read `usage_mailroute.hpp`** as the worked sibling for the file
   shape (banner with trail notes, `pin` lambda, the unqualified
   `using` lift at the bottom) and its report for this report's shape.
5. **Wrote a /tmp probe** to check my hand verdicts against the library
   before writing the deliverable. This probe is where reality diverged
   from the docs: the GCD kernel matched my arithmetic **five for five**,
   but the distribution kernel returned `[0,0,0,1,2,2]` where its own
   contract demands `[0,1,2,2,2,3]` (confusing part 2 — the big one).
   Because I had hand-traced the kernel's source while predicting its
   output, I knew immediately WHY: the final loop's polarity is inverted.
6. Wrote the deliverable; it compiled clean on the first attempt (the
   probe had already proven the shape), gate green, three runs identical.

## Time-to-first-compiling-line

**~15 minutes of reading before typing** (QUICKSTART 2 min, ALGO.md grep
+ section 4 min, dependence.hpp end-to-end 5 min, mailroute sibling 4
min), then the probe: first compile attempt failed on the `opt_ns` wall
(below), one-line fix, second attempt compiled and ran (~19–20 min from
session start; the probe itself compiled in ~1.9 s). Total session to a
passing gate + this report: ~50 min — but a large share of that was not
"using the library", it was hand-tracing one 30-line kernel to prove a
suspected polarity inversion before I could responsibly pin anything.

## Smooth parts

- **The GCD kernel is exactly its banner.** Two stride vectors + delta,
  plain template deduction, no callbacks (the least ceremony of any
  family in this library — for this file not one `noexcept` lambda was
  needed). My hand arithmetic agreed **five for five**, including both
  degenerate branches (identical strides: gcd 0 → delta≠0 proves
  disjointness; identical forms with delta 0 → not impossible) and the
  conservative case (gcd 2 | 2 with the only solution outside the window).
- `make_basic_forest(vector<vector<uintlen_t>>)` + `is_graph()` — the
  free sanity check worked first try, same as mailroute reported.
- Determinism: both kernels' outputs pinned exactly, byte-identical
  across runs.
- The distribution kernel's INPUT contract (row s = prerequisites; the
  client normalizes carried/anti/output directions itself) is clearly
  stated in the banner — I only wish the output matched it.

## Confusing parts (chronological, with exact errors)

- **The `opt_ns` wall again** (my first compile, real error text):
  ```
  error: 'calculate_dependence_distribution' was not declared in this
  scope; did you mean
  'mjz::graph_ns::opt_ns::calculate_dependence_distribution'?
  error: 'gcd_dependence_impossible' was not declared in this scope; did
  you mean 'mjz::graph_ns::opt_ns::gcd_dependence_impossible'?
  ```
  Same wall mailroute hit; the warning exists in QUICKSTART prose but
  not in the preamble code block. Fix: one `using namespace
  mjz::graph_ns::opt_ns;`. g++'s "did you mean" saves you — again.
- **The big one: the distribution kernel inverts its own contract.**
  While hand-tracing the kernel source to predict its output BEFORE
  running it (I pin exact outputs, so I trace), the final loop
  (`graph/opt/dependence.hpp:108`) reads:
  ```cpp
  if (statement && cut_forbidden[statement])
    segment_id++;
  ```
  — it starts a new segment AT a forbidden cut position, the exact
  inverse of the banner's own point 1 ("every backward edge stays inside
  one segment") and of ALGO.md ("segment ids assign by ascending
  non-forbidden cuts"). The banner even contradicts itself: the sentence
  "cutting at every forbidden position is the classic minimal
  distribution" (above the numbered list) states the inverted rule that
  the code implements, while the numbered points below it state the
  correct one. On my rows the kernel returned `[0,0,0,1,2,2]` — which
  cuts exactly at the forbidden positions {3,4} and thereby SPLITS the
  carried pair (s2 in segment 0, s4 in segment 2), an invalid
  distribution under the documented rule (correct answer:
  `[0,1,2,2,2,3]`). Worse: the library's own fuzz
  (`graph/test/graph_fuzz/dependence/s17_gcd_distribution.hpp:93-101`)
  pins the INVERTED pole — its `distribution-unforced-cut` check fails
  unless every cut in the output IS spanned by a backward edge — so the
  campaign validates the bug, not the contract. I did NOT patch the
  library (hard rule); my workaround: my own 20-line `my_lanes()`
  implements the documented rule and is the answer of record, the
  kernel's raw output is pinned against my hand-trace of its literal
  algorithm instead (pin B4/B5), and this is worry #1. The fix is one
  character class (`!cut_forbidden[statement]`) — for the maintainers.
- **The "GCD direction test" name oversells the model.** The kernel
  solves `(a−b)·I = delta` with ONE shared index vector — a same-lot
  coincidence test. The classic direction test uses TWO iteration
  variables and answers carried/forward/backward. Consequence: my coat
  pair (s4 writes `coat[i+1]` in lot i, s2 reads `coat[i]` in lot i+1)
  is a REAL loop-carried dependence that this kernel reports as
  PROVABLY disjoint (true, in its same-lot model: 0 = 1 never) — the
  carry is invisible to it. I had to derive the backward edge by hand
  from cross-lot reasoning. The brief and ALGO.md both call it "the
  classic GCD direction test"; it is the GCD *independence* test.
  Worry #2.
- **My own taxonomy mistake** (caught by my own validity pin): I first
  equated "not proven independent" with "must stay together". A
  not-proven pair only forces ORDER; a forward edge can still cross
  lanes (my oracle legally puts s1 and s2 in different lanes, since the
  lane order preserves write-before-read). Only the BACKWARD carried
  edge (coat, s4→s2) truly forbids a cut. I noticed this while checking
  lane validity and re-derived the rule before finalizing the banner.
- **Minor, dodged by reading mailroute's report first**: `uintlen_t` is
  `uint64_t`, so raw `%u` printf would warn; I built strings via
  `std::to_string` + `%s` throughout (no `-Wformat` moment this time).

## Honest verdict — would I use this library again?

For the GCD kernel: yes, gladly — it is small, exact, matched my hand
arithmetic perfectly, and its model is honestly documented in the banner.
For the distribution kernel: **not as it stands** — it returns answers
that violate its own documented contract, and the failure mode is the
nasty kind: an invalid loop distribution silently computes wrong values
(splitting a carried recurrence across loops), no crash, no warning. I
only caught it because the study's discipline (hand-derive everything
first, pin exact outputs) forced me to trace the implementation; a user
who trusted the banner, or ran the library's own fuzz as ground truth,
would ship the bug. My workaround (my own lane oracle) is 20 lines and
fine for a demo, but at that point the library is earning its keep on
one of its two kernels.

The costs of entry are again documentation, not capability — but this
file's docs are worse than mailroute's: the banner contradicts ITSELF
(the "cutting at every forbidden position" sentence vs numbered point 1),
ALGO.md and the fuzz campaign disagree with each other and with the code,
and the QUICKSTART preamble trap (`opt_ns`) persists. Budget "read the
one header end-to-end AND trace the 30-line kernel you're about to trust"
before the first line of user code; having done that, the GCD face is a
pleasure, and I would still reach for this library for the families whose
kernels I've verified.

Score: **algorithms 6/10, API surface 8/10, docs/onboarding 3/10.**
