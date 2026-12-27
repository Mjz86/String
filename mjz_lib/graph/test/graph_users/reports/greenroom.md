# UX usage — greenroom: honest first-time-user report

**Who**: competent C++20 dev, using `mjz::graph_ns` for the FIRST time.
**Task**: a film set's gear across five scenes (blocks) — each scene
uses/returns props (use-sites and def-sites per scene). Gear not needed
between two scenes can go back to the shared locker; two pieces of gear
live at the same time can NOT share one locker. Two kernels:
`calculate_block_liveness` (backward block liveness, live-in/live-out per
scene) and `calculate_interference_rows` (the interference CSR over the
gear vars — the graph a coloring kernel takes). Hand-derive FIRST: I
walked my own scene table backwards (live-in/live-out per scene), built
my own pairwise interference table, and derived which gear pairs may
share a locker — all BEFORE any library call, all transcribed into the
header banner. The scenario includes one prop used only in scene 1
(CLAP), one prop live across all scenes (LANT, the always-live extreme),
and one pair live in disjoint scenes (FOG/MIST — they must share a
locker).
**Deliverable**: `../usage_greenroom.hpp`, entry `run_greenroom()`
(returns failure count; 0 = all pins verified).

**Build**: g++ (Debian 14.2.0-19) 14.2, `-std=c++2a -O1 -Wall -Wextra
-I …/mjz_lib`, TU = `#include "graph/test/graph_users/usage_greenroom.hpp"`
+ trivial main. **Zero warnings** (build log: 0 bytes). Compile ~2.9 s.
Runs, exit 0, **21/21 facts [PASS]**, deterministic across repeated runs
(byte-identical output, also byte-identical across rebuilds of the same
source).

## The pinned facts (all PASS on the gate run)

| group | fact | status |
|---|---|---|
| liveness S0 | `block_liveness_t` is a 5x5 dense char matrix pair (live_in + live_out) | PASS |
| liveness S1 | scene 1 == hand: in {CLAP LANT BOOM} out {LANT FOG BOOM} (kill FOG at s1, gen CLAP at s0) | PASS |
| liveness S2 | scene 2 == hand: in {LANT FOG BOOM} out {LANT BOOM} | PASS |
| liveness S3 | scene 3 == hand: in {LANT BOOM} out {LANT MIST BOOM} | PASS |
| liveness S4 | scene 4 == hand: in {LANT MIST BOOM} out {LANT} | PASS |
| liveness S5 | scene 5 == hand: in {LANT} out {} (the day ends) | PASS |
| extremes X1 | CLAP lives ONLY into scene 1 (its one use is s0) | PASS |
| extremes X2 | LANT is live across ALL five scenes — the always-live extreme | PASS |
| extremes X3 | FOG lives scenes 1->2 only (def s1 kill, use s2 gen) | PASS |
| extremes X4 | MIST lives scenes 3->4 only; the CUT beat s9 (skip_site=1) keeps it dead in scene 5 — the invisible-site rule | PASS |
| extremes X5 | BOOM lives scenes 1-4, dead entering scene 5 (live_out[3] has no BOOM) | PASS |
| interference I0 | CSR has 5 gear nodes, 14 directed edges (7 pairs x both directions), is_graph() | PASS |
| interference I1 | exact rows == my hand pairwise table: CLAP[1 4] LANT[0 2 3 4] FOG[1 4] MIST[1 4] BOOM[0 1 2 3] | PASS |
| interference I2 | own scan: every row strictly ASCENDING and duplicate-free (the catalog's contract) | PASS |
| interference I3 | own scan: rows SYMMETRIC and self-loop-free | PASS |
| interference I4 | the lib's own strict checker agrees: is_canon_graph(false) | PASS |
| interference I5 | entry-defs pairwise rule fires: CLAP-LANT, CLAP-BOOM, LANT-BOOM all conflict | PASS |
| locker L1 | the disjoint pair: NO FOG-MIST edge — they MUST share one locker | PASS |
| locker L2 | shareable set == hand: exactly {CLAP-FOG, CLAP-MIST, FOG-MIST}, 3 of 10 pairs | PASS |
| locker L3 | LANT (always live) interferes with ALL four others — shares with nobody | PASS |
| locker L4 | arithmetic closes: 7 conflicting + 3 shareable == 10 pairs (14 == 2 x 7) | PASS |

## What I tried first, and how I found the faces

1. **QUICKSTART.md first** (as instructed). The preamble, the
   standalone-relative-include promise, the honest-warnings list —
   all useful immediately.
2. **Grepped ALGO.md** for `### opt/liveness.hpp`: the catalog gave the
   two kernels, the output contracts (live_in/live_out dense matrices;
   the interference rows "ascending + duplicate-free per the catalog"),
   and the "CSR RE-FACE" note (the kernel RETURNS the lib's own CSR —
   the consumer's re-pack is gone). ALGO.md is a reviewer's catalog
   (complexity/style verdicts), not a manual — but it pointed at
   exactly the right facts.
3. **Read `graph/opt/liveness.hpp` itself** (~210 lines). The banner
   comment is the real manual: THE MODEL (block_sites ranges,
   args/def/skip per site, none_v = no def), THE FIXPOINT (backward
   sweep, descending blocks, def-kills/use-gens, the round cap as a
   runaway guard), THE ROWS (the def-where-other-is-live rule, the
   entry-defs founding rule, symmetric/dup-free/self-loop-free rows).
4. **Read the sibling** `usage_mailroute.hpp` + its report for the file
   shape: banner-with-derivation, the `pin` lambda, the `[PASS]/[FAIL]`
   idiom, the unqualified using-lift at the bottom, the
   no-main-in-a-header rule.
5. **Wrote the hand derivation into my banner BEFORE any library call**
   (the scene table walked backwards, the pairwise interference table,
   the locker verdicts), then a /tmp probe: probe v1 with ONLY the
   QUICKSTART preamble failed (the opt_ns wall, exact error below);
   probe v2 with one extra `using namespace mjz::graph_ns::opt_ns;`
   compiled clean and matched my hand tables EXACTLY — every live set
   and every CSR row, first compiling attempt.

## Time-to-first-compiling-line

**~26 minutes of reading before typing** (QUICKSTART 2 min, ALGO.md
grep + section 4 min, liveness.hpp 8 min, csr.hpp spelunking — where
is `traversal_result_t`, where does `none_v` live, what does
`is_canon_graph` mean — 8 min, sibling + report 4 min). Probe v1
(written in ~3 min) then failed to compile on the opt_ns wall; fixing
the namespace and printing the full tables took another ~5 min — first
compiling line at **~32 min**, and that first run already matched the
hand-derived oracle exactly. Total session to a passing gate + this
report: **~75 min** (including my own X3-oracle-bug detour, see
confusing part 8).

## Smooth parts

- **The dataflow kernel is textbook-exact.** My hand walk of my own
  scene table matched the machine output on the first compiling run —
  all ten live sets AND all five interference rows. The strongest
  confidence signal a black-box user can get.
- **No callbacks in this family.** The QUICKSTART's
  callback-must-be-noexcept wall (the one wall every newcomer hits)
  does not apply here: two plain function calls, zero lambdas.
- **The interference return is the lib's own CSR** (`traversal_result_t`)
  with free checkers (`is_graph()`, `is_canon_graph()`); nothing to
  re-pack on my side, and the rows come out ascending by construction.
- **skip_site is honored identically by both kernels** — my CUT beat
  (a mist use scheduled in scene 5 but struck from the script) stayed
  invisible to the liveness sweep and to the interference build alike.
- **Standalone relative includes really work**: my header includes
  `../../opt/liveness.hpp`; the gate TU sees my header through
  `-I mjz_lib` and everything resolves, exactly as the quickstart
  promises.
- **Determinism**: byte-identical output across runs and across
  rebuilds of the same source.

## Confusing parts (chronological, with exact errors)

- **The QUICKSTART preamble does not reach this family — and the
  quickstart text actively misled me.** It says "the combinatorics
  family (mst / flow / matching / euler / biconnect / cut ...) lives in
  `graph/opt/*.hpp` ONE NAMESPACE DEEPER" — an enumerated list that
  does NOT include liveness, while opt/base.hpp's own banner calls
  these "the optimization kernels". A first-timer cannot tell whether
  the opt_ns lift applies. Compiling the plain-preamble probe:
  ```
  error: 'calculate_block_liveness' was not declared in this scope; did
  you mean 'mjz::graph_ns::opt_ns::calculate_block_liveness'?
  ```
  (g++'s "did you mean" saves you — a lucky break, same as mailroute's
  author). Fix: one extra `using namespace mjz::graph_ns::opt_ns;`.
  One sentence in QUICKSTART ("everything under graph/opt/ rides opt_ns")
  would remove this entirely.
- **`none_v`'s home is undocumented.** The liveness banner says
  "def_of_site[i] = the var site i defines (none_v when none)" but
  never says where none_v lives — it rides `opt/base.hpp`
  (`mjz::graph_ns::opt_ns`), a THIRD location: the quickstart's scalars
  note covers `uintlen_t`/`version_t` in the parent mjz namespace,
  none_v is neither there nor in the liveness header. I first spelled
  `uintlen_t(-1)` in the probe, then grepped.
- **The two kernels' signatures are asymmetric.**
  `calculate_block_liveness` takes the successor rows FIRST;
  `calculate_interference_rows` takes NO successor rows at all (it
  reuses the liveness result — the fixpoint IS the input). Both
  parameter lists are table-shaped but in different orders; I re-read
  the banner twice to be sure I was not mis-passing. No compiler help
  here — the `const auto&` parameters accept anything.
- **The sized-range contracts ride the signature, not the docs.**
  The trailing `requires` clauses (`succs_rows.size()`,
  `entry_defs.size()`) are only visible in the source; the banner never
  states that the site tables must be indexable by GLOBAL site id and
  `block_sites` must be a pair-like with `.first/.second`. A
  `std::vector<std::pair<uintlen_t,uintlen_t>>` works; guessing the
  shape took a moment (there is no named "scene table" type).
- **`block_liveness_t` is a `vector<vector<char>>`** — the "client's
  own dense face" per ALGO.md. Reading liveness as chars
  (`[b][v] != 0`) rather than bools or a set API was mild culture
  shock; fine, but a first-timer's eye stops on it.
- **`is_canon_graph(can_have_equal_edges)` nearly got filed as a
  library bug — by me.** Reading csr.hpp I concluded the parameter was
  inverted (std::is_sorted's comparator direction fooled my eye: true
  runs the `std::less{}` check, false the `std::less_equal{}` one).
  A 3-line probe (rows `{1,1}` vs strictly-ascending rows) settled it:
  **the name is honest** — true tolerates duplicate targets, false
  demands strictly-ascending rows; `is_sorted(r, less{})` is
  non-descending, not strictly-ascending. My misreading, not the lib's
  — but the semantics cost a probe to trust. I pinned the strict
  variant (`is_canon_graph(false)`) since my rows are duplicate-free.
- **`max_rounds` has no convergence flag.** The banner admits it ("the
  max_rounds partial-fixpoint semantics ... no flag returned") — the
  fixpoint-vs-cap question is unobservable from the result. I worked
  around it by pinning the exact fixpoint tables (which I had derived
  by hand: one informative sweep + one no-change sweep on a linear
  chain), and noted the worry in the banner.
- **My own oracle bug — caught by my own gate.** While trimming the
  header to size I compacted the X3 scan and clobbered its own
  live-in test with the live-out test one line later; the gate run
  flipped X3 to `[FAIL]` and the output diff pointed at exactly my
  line. The kernel was right; MY oracle was wrong. The episode is
  recorded in the header's trail note where it happened. (An earlier
  draft of the same scan had the same class of sloppiness and passed
  only by overwrite luck — the byte-diff discipline caught it.)
- **`-Wformat` danger with `uintlen_t`** (= `uint64_t`): mailroute's
  report warned me; I cast to `unsigned long long` / built strings
  everywhere and never hit the warning. Not the library's fault.

## Honest verdict — would I use this library again?

Yes, for exactly this class of problem — dataflow over tabular
schedules feeding a coloring-style consumer. The liveness family is
textbook-exact, deterministic, and honest about its own weaknesses
(the banner TELLS you the round cap is a guard, not a precision knob);
my hand-derived oracle matched the kernel output exactly on the first
compiling run, which is the strongest trust signal a black-box user can
get, and the interference CSR comes back in the lib's own row shape with
ascending duplicate-free rows — I did not re-pack anything.

The costs of entry are documentation and discoverability, not
capability: the quickstart's family enumeration does not tell a
first-timer that liveness rides `opt_ns` (my only real compile failure
against the documented path), `none_v` lives in a third namespace the
docs never name, the site-table input shapes are only readable from
the `requires` clauses, and the two kernels' parameter lists are
asymmetric in a way that only the banner clarifies. Budget one
end-to-end read of the 210-line header (10–15 min) before the first
line of user code; having done that once, I would happily reach for
this family again.

Score: **algorithms 9/10, API surface 8/10, docs/onboarding 5/10.**
