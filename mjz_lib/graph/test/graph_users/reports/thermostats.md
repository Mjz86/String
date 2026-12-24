# UX usage — thermostats: honest first-time-user report

**Who**: competent C++20 dev, using `mjz::graph_ns` for the FIRST time.
**Task**: the smart-home heating audit — 4 rooms' control programs
(clamp[lo,hi] / +k / *k on a temperature interval), the corridor's
manifold mixing the two room ducts, and a stuck recirculation damper
that feeds the corridor's own exhaust back through the crawl space
(-4° per pass). No concrete input: the weather is the interval
[10,26]°C. Prove the MIN/MAX possible temperature per room —
interval abstract interpretation with widening on the feedback loop,
hand-derived expectations first: (a) the straight chain (damper
closed) exact by hand arithmetic, (b) the feedback loop's widened
bounds (and the manual iterations showing where it would diverge
without widening).
**Deliverable**: `../usage_thermostats.hpp`, entry `run_thermostats()`
(returns failure count; 0 = all pins verified).

**Build**: g++ (Debian 14.2.0-19) 14.2, `-std=c++2a -O1 -Wall -Wextra
-I …/mjz_lib`, TU = `#include "graph/test/graph_users/usage_thermostats.hpp"`
+ trivial main. **Zero warnings** (build log: 0 bytes). Compile ~2.3 s.
Runs, exit 0, **20/20 facts [PASS]**, deterministic across repeated runs
(byte-identical output files).

## The pinned facts (all PASS on the gate run)

| audit | fact | status |
|---|---|---|
| A0 chain (damper closed, 6 blocks x 4 vars) | `solve_forward` converged == true, plain rounds only | PASS |
| A1 living room | exit == [20,23] == hand clamp[18,24] -> +2 -> clamp[19,23] on [10,26] | PASS |
| A2 bedroom | exit == [16,21] == hand clamp[16,22] -> -1 -> clamp[16,21] | PASS |
| A3 kitchen | exit == **[30,30] exactly** — clamp[17,27] -> *2 -> clamp[20,30]: every value lands on 30 (a point) | PASS |
| A4 manifold mix | == [18,22] == hand ([20,23]+[16,21])/2 = [36,44]/2 (even sums) | PASS |
| A5 reported corridor | == [14,18] == mix one crawl-space transit later | PASS |
| A6 the report reads the rooms intact | living [20,23], bedroom [16,21] arrive at the junction unchanged | PASS |
| A7 kitchen at manifold/junction | `bot == true` (BOTTOM, the extractor vents outside — not top) | PASS |
| B0 my own divergence oracle | plain recurrence walks lo 18>14>10>6>2, hi pinned 22 — no fixpoint | PASS |
| B1 give-up face | no widen points + patience 3+0 -> `converged == false` | PASS |
| B2 pre-widening witnessed | driver's last plain state == my manual E2 [10,22] | PASS |
| B3 widened run | `converged == true` | PASS |
| B4 widened loop-header entry | lo == INT64_MIN (the TOP sentinel's lo, bot FALSE), hi == 22 EXACT (per-side widening) | PASS |
| B5 junction exit | == {INT64_MIN,18} (the -4 leak, saturating) | PASS |
| B6 rooms unchanged vs audit 1 | living [20,23], bedroom [16,21], kitchen [30,30] — the loop blows up only the corridor var | PASS |
| B7 narrowing (2 rounds) | keeps {INT64_MIN,22}: no spurious tightening of a genuinely divergent side | PASS |
| B8 soundness containment | my manual E4 [2,22] ⊆ the widened entry {INT64_MIN,22} | PASS |
| C0 living duct 1->4 (`edge_state_at`) | carries ONLY [20,23], the other three cells bottom | PASS |
| C1 return duct 5->5 | carries ONLY corridor air {INT64_MIN,18}, rooms bottom | PASS |
| C2 junk pred p=999 | answers TOP rows {INT64_MIN,INT64_MAX} with bot FALSE (the default `iv_t`, not bottom) | PASS |

## What I tried first, and how I found the faces

1. **QUICKSTART.md first** (as instructed). The preamble, the
   `opt_ns` one-namespace-deeper note (the combinatorics family lives
   in `mjz::graph_ns::opt_ns`), and the callback-noexcept warning —
   all load-bearing for this family.
2. **Grepped ALGO.md** for `### opt/ai.hpp` and `### opt/interval.hpp`:
   the catalog — `solve_forward`'s shape (nb, nv, preds, widen_at,
   entry_block, plain_cap, widen_cap, narrow_rounds, cb), the
   give-up contract ("converged=false, client falls back to sound
   TOP"), `ai_result_t` ("per-block entry/exit rows, nb*nv iv_t +
   converged", with the `exit_` naming slip flagged), and the four
   callbacks' NAMES. ALGO.md is a reviewer's catalog, not a manual.
3. **Read `graph/opt/interval.hpp` (~96 lines) end-to-end.** The
   banner is the real manual: the callback protocol prose
   (entry_top / refine_edge / phi_join / transfer), the lattice
   conventions — `iv_t{lo,hi,bot}` with the DEFAULT being TOP
   ({INT64_MIN,INT64_MAX,false}) and bot={0,0,true} meaning
   unreachable — `iv_join` (hull, bot is identity), `iv_narrow` (the
   meet that skips bot operands and keeps only non-empty results).
4. **Read `graph/opt/ai.hpp` (190 lines) end-to-end**, especially the
   driver body: the widening rule (`st.lo < old.lo -> INT64_MIN`,
   `st.hi > old.hi -> INT64_MAX` — PER-SIDE), the round/patience
   bookkeeping, and the exact call sites of the four callbacks (the
   only place the signatures exist). This is where I hand-traced the
   whole audit before running anything.
5. **Read the sibling `usage_mailroute.hpp`** for the file shape
   (guard, banner-with-trail-notes, `pin` lambda, the unqualified
   using-lift at the bottom).
6. **Hand-derived everything on paper first** (in the deliverable's
   banner): the chain's exact per-room bounds, the manual iterations
   E0..E4 of the loop recurrence `E' = hull([18,22], E-4)`, the
   predicted widened fixpoint {INT64_MIN,22}, the narrowed prediction
   (unchanged), and the give-up prediction ([10,22] == E2).
7. **Wrote a /tmp probe** (the full house, raw prints). It compiled
   FIRST TRY and matched every hand number exactly — including the
   widened {INT64_MIN,22} and the junk-pred TOP rows. Then I wrote
   the deliverable (one self-inflicted scoping error, see below).

## Time-to-first-compiling-line

**~35 minutes of reading + hand derivation before typing the first
line** (QUICKSTART 2 min, ALGO.md grep + the two sections 6 min,
interval.hpp + ai.hpp end-to-end 10 min, mailroute shape 5 min, the
hand derivations on paper ~12 min). The /tmp probe then compiled and
ran clean on the FIRST attempt — again bought with reading time, not
compile-error cycles. Total session to a passing gate + this report:
~75 min.

## Smooth parts

- **`solve_forward`'s nine parameters are all plain values** and the
  pred rows are accepted verbatim (`vector<vector<uintlen_t>>`) — no
  CSR builder needed for this family. Template deduction worked; I
  never wrote a `<>` or a `ai_result_t<...>` (plain `auto`).
- **The widening is per-side and textbook-clean**: only the GROWING
  side is sent to the sentinel. My loop's lo diverged, hi was stable —
  and the driver left hi EXACTLY 22 while sending lo to INT64_MIN.
  My hand prediction matched the library bit-for-bit.
- **The give-up face is honest and inspectable**: with no widening
  points and patience 3+0 it reports `converged == false` while still
  exporting the last state — which equaled my manual third iteration
  E2=[10,22] exactly. That is the strongest black-box confirmation
  available that the driver's plain phase runs MY recurrence.
- **`edge_state_at` reuses the same callback object** the driver ran
  — one policy, two faces — and the junk-p guard answers the
  documented TOP rows, which I pinned.
- **Determinism**: the visit order (blocks ascending, preds in row
  order) is stated in the interval.hpp banner, and both gate runs were
  byte-identical.
- My oracle could be built FROM the library's own lattice ops
  (`iv_join` for the hull) — the split (lattice in the lib, op
  semantics with me) is genuinely clean.

## Confusing parts (chronological, with exact errors)

- **Neither `ai_ns` nor `iv_ns` exists as a C++ namespace.** The
  interval.hpp banner itself opens "iv_ns: the interval lattice … the
  ai_ns DRIVER lives in ai.hpp", ALGO.md says the driver is "over
  iv_ns", and my task brief said the lattice lives in
  `mjz::graph_ns::opt_ns::iv_ns` — none of those namespaces exist;
  EVERYTHING is flat in `mjz::graph_ns::opt_ns`. A first-timer greps
  for `namespace iv_ns`, finds nothing, and has to read the actual
  namespace blocks. I aliased the one real namespace under the
  banner's own name (`namespace ai_ns = ::mjz::graph_ns::opt_ns;`).
- **The callbacks must be CONST — documented nowhere.** The driver
  holds the callback as `const CB&`, so all four methods must be
  const-qualified. I probed a non-const callback deliberately:
  ```
  error: passing 'const bad_cb_t' as 'this' argument discards
  qualifiers [-fpermissive]
    cb.refine_edge(p, b, edge); // the fact the edge carries
  ```
  QUICKSTART's callback section warns about `noexcept` but never
  mentions `const`. This is the error every first-timer typing a
  plain struct WILL see.
- **The noexcept rule is doc-only in THIS family.** Unlike the search
  family (requires-clauses, noisy constraint errors), `solve_forward`
  has NO requires-clause on CB — I compiled and RAN a const-but-not-
  noexcept callback (probe). It would just terminate inside the
  noexcept driver if it ever threw. The doc's word is the only guard.
- **The callback protocol is prose, not types.** The four signatures
  exist nowhere as code: I reverse-engineered
  `entry_top(st)`, `refine_edge(p, b, st)`,
  `phi_join(b, st, exits /*iv_t*!*/, nv)`, `transfer(b, st)` from the
  driver's call sites — e.g. only line 106 tells you phi_join's third
  parameter is a raw `iv_t*` (the exit table's `.data()`), and that
  `widen_at` needs `.size()` + `operator[]` (a `vector<char>` works).
  The ALGO.md itself calls this out ("the CB contract … is prose in
  interval.hpp, not a requires-clause") — accurate.
- **`exit_` vs `entry`.** The result's two public members are named
  inconsistently (`R.entry`, `R.exit_` — trailing underscore on one).
  Typing `R.exit` is an error; ALGO.md flags it as a naming slip.
- **My own transfer-math trap (client-side, but the library's
  convention sets it up): the interval clamp is NOT
  [max(lo,L), min(hi,H)].** The clamp image of a monotone x↦clamp(x)
  is [f(lo), f(hi)]; the naive intersect goes EMPTY (not to a point)
  when the interval straddles a narrower window. The kitchen's oven
  ([34,54] -> clamp[20,30]) exposed it on paper: the true image is the
  POINT [30,30]. And once widening can hand you a bound AT
  INT64_MIN/INT64_MAX, every op must SATURATE (plain int64 arithmetic
  on the sentinel is UB) — the library offers no interval-arithmetic
  helpers beyond join/meet/equal; add/mul/clamp semantics are
  entirely "your policy", sentinel-safety included.
- **My one real compile error in the deliverable was my own** (kept
  honest for the record): I declared the widened result inside a
  brace block but queried it in the edge-query block below:
  ```
  error: 'R2' was not declared in this scope; did you mean 'R1'?
  ```
  Not the library's fault — but it cost a cycle, so it belongs here.
- **ALGO.md's junk-p note is stale**: it claims edge_state_at's junk
  comment says "bottom" while the code returns TOP; the code's inline
  comment actually says TOP correctly. Minor docs lag; the behavior
  (default `iv_t` rows = TOP) is what the pin C2 verified.

## Honest verdict — would I use this library again?

Yes — for abstract-interpretation-shaped problems I would reach for
this family again without hesitation. The algorithm is a faithful
textbook Cousot widen-at-points-then-narrow: per-side widening kept my
stable bound EXACT, the give-up face is honest (and inspectable enough
that I could PIN the driver's pre-widening state against my own manual
iteration), the lattice ops are tiny and correct, and the callback
policy split (lattice = library, op semantics = me) is the right
design. All 20 pinned facts passed, zero warnings, byte-identical
repeated runs, and every hand-derived number — including the widened
{INT64_MIN,22} — matched the library first try.

The costs of entry are types and docs, not capability: the callback
protocol is prose you must reverse-engineer from call sites (the
const-requirement error is the one EVERY first-timer will hit), the
noexcept rule is unenforced here, the `ai_ns`/`iv_ns` names in the
banners don't exist as namespaces, and `exit_`'s underscore is a
face-typo that costs a compile cycle. I'd budget a full end-to-end
read of interval.hpp + ai.hpp (both are short — 10–15 min) before the
first line of user code; having done that once, the driver is a
pleasure and the results are exactly the textbook's.

Score: **algorithms 9/10, API surface 6/10, docs/onboarding 4/10.**
