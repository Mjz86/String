# UX usage — stagehand: honest first-time-user report

**Who**: competent C++20 dev, using `mjz::graph_ns` for the FIRST time.
**Task**: the opera's 5-scene night loop — hoist the loop-invariant "prep
sites" (set-dressing steps whose prop inputs come from outside the loop, or
are Consts) out to the preheader so they run ONCE before the night instead
of 5 times; keep the scene-local sites (props produced inside the loop) in;
one site ineligible by policy (the pyro). Kernels: `calculate_hoist_plan`
(opt/hoist.hpp — the LICM plan: sites + const-dup rows), 
`calculate_first_invariant_site` (opt/inv.hpp — the FIRST hoistable site
under the eligibility mask), plus the `run_hoist_rounds` driver and
`find_unique_outside_pred`. Hand-derive everything first (the prop/site
tables, the expected hoisted set, the first-site answer, the expected dup
rows), pin each against my own arg-scan oracle over my own tables.
**Deliverable**: `../usage_stagehand.hpp` (480 lines, banner-heavy), entry
`run_stagehand()` (returns failure count; 0 = all pins verified).

**Build**: g++ (Debian 14.2.0-19) 14.2, `-std=c++2a -O1 -Wall -Wextra
-I …/mjz_lib`, TU = `#include "graph/test/graph_users/usage_stagehand.hpp"`
+ trivial main. **Zero warnings** (build log: 0 bytes). Compile ~3.0 s.
Runs, exit 0, **19/19 facts [PASS]**, deterministic across repeated runs
(byte-identical output, run twice).

## The pinned facts (all PASS on the gate run)

| section | fact | status |
|---|---|---|
| my oracle (no library) | A0 arg-scan: invariant props {v0,v1,v3,v4,v6} / variant {v2,v5} | PASS |
| my oracle | A1 my scan-order walk plans exactly [(1,0),(2,2),(3,4)] | PASS |
| my oracle | A2 the three that stay: (1,1),(2,3) scene-local fail the scan; (3,5) ineligible by MY policy (arg invariant) | PASS |
| CFG + dominance | B0 build: 5 blocks / 5 edges, `is_graph()` | PASS |
| CFG + dominance | B1 `make_inv` pred row {0,3}; `find_unique_outside_pred` == {0,1} → preheader = 0, unique | PASS |
| CFG + dominance | B2 `calculate_dominators_from_entry` == hand table [0,0,1,2,1] | PASS |
| CFG + dominance | B3 dom_begin/dom_end interval pair answers my removal-based dominance, 25 ordered pairs | PASS |
| opt/inv.hpp | C0 the block→sites / site→args relations ride `basic_forest_t` rows verbatim | PASS |
| opt/inv.hpp | C1 `calculate_first_invariant_site` == (1,0) == my oracle's first (header-first scan) | PASS |
| opt/inv.hpp | C2 mask site 0 out → first becomes (2,2) (eligibility is client policy) | PASS |
| opt/hoist.hpp | D0 `calculate_hoist_plan.sites` == [(1,0),(2,2),(3,4)] exactly, == my oracle's plan | PASS |
| opt/hoist.hpp | D1 (1,1),(2,3),(3,5) NOT planned | PASS |
| opt/hoist.hpp | D2 dup CSR: 3 rows / 1 edge; nodes_index {0,0,1} (BEGIN-only, trailing total popped), edges {3}={v3} | PASS |
| opt/hoist.hpp | D3 dup rows read through the CSR face: row 1 == {v3}, rows 0 and 2 empty | PASS |
| opt/hoist.hpp | D4 the Const defined OUTSIDE (v4) rides NO dup row | PASS |
| run_hoist_rounds | E0 1 round, 3 hoists, quiet second round | PASS |
| run_hoist_rounds | E1 applied plan == my hand-derived set | PASS |
| run_hoist_rounds | E2 after the surgery the loop carries exactly the 3 un-hoistable sites | PASS |
| run_hoist_rounds | E3 the night's prep work: 30 step-runs → 18 (12 saved) | PASS |

## What I tried first, and how I found the faces

1. **QUICKSTART.md first** (as instructed). The 40 lines, the CSR builder,
   the callback-noexcept warning — and this time the `opt_ns` warning is
   right there ("the plain preamble does NOT reach it"), so the family
   namespace was a non-event for me (the mailroute report's #1 pain is
   fixed).
2. **Grepped ALGO.md** for `### opt/hoist.hpp` / `### opt/inv.hpp` — the
   catalog gave the eleven-parameter faces, the header-first scan order,
   the const-dup row contract (a Const defined INSIDE the loop gets a
   preheader clone), and the BEGIN-only dup CSR pack.
3. **Read the two family headers end-to-end** (hoist ~230 lines, inv ~125).
   The top banners are the real manual — the exact call shapes, the scan
   discipline, the dup-row meaning, the theory.
4. **Read `usage_mailroute.hpp`** for the file shape (banner / pin lambda /
   unqualified using-lift) and its report for the known traps (the
   `%u`-vs-uint64 printf trap — avoided from the start by casting to
   `unsigned long long`).
5. **The dominance hunt**: the LICM banners say "the dominance intervals"
   but never which kernel mints them. Grepped `dom_begin` across the tree →
   found the 3-kernel pipeline (`calculate_dominators_from_entry` →
   `make_dominator_forest_given_dominators` →
   `calculate_dominance_intervals_given_dominators_and_forest`) spelled out
   in the sibling `usage_hotloops.hpp` + dom.hpp/search.hpp.
6. **Wrote the whole header in one pass**, hand-deriving every expectation
   first (they are in the banner, written before any call), then compiled.
   **It compiled clean on the FIRST attempt** and every pin passed on the
   first run.

## Time-to-first-compiling-line

**~35 min of reading before typing anything** (QUICKSTART 3 min, ALGO.md
grep + the two sections 5 min, the two family banners 10 min, the mailroute
sibling + report 5 min, the dominance-pipeline hunt 10 min), then ~20 min
writing the header (including the oracle), and the FIRST compile was clean
(3.0 s). Zero compile-error cycles — the reading paid for itself. Total
session to a passing gate + this report: ~75 min.

## Smooth parts

- **One face across the family**: `calculate_hoist_plan` and
  `calculate_first_invariant_site` take the SAME eleven parameters in the
  same order — once the tables exist, both calls are one-liners, and
  template deduction is total (no `<>` anywhere in my code).
- **The CSR re-face is genuinely convenient**: my two relation tables
  (block→sites, site→args) build with the same `make_basic_forest` call
  the QUICKSTART §1 demo uses for graphs; reading the plan's dup rows works
  with the ordinary `.range()`/`get_row_of` face despite the BEGIN-only
  pack (the last row's end IS the edges count).
- **The whole pipeline matched my hand derivation on the first run**: the
  plan [(1,0),(2,2),(3,4)], the first site (1,0), the dup row {v3} on
  planned-site 1 only, and the const-outside-no-clone rule — every pin
  passed first try, deterministic across runs.
- **`run_hoist_rounds`' build/apply contract is as good as the banner
  says**: the structured-binding build (one scan returns both tables), the
  quiet-empty-plan exit, and the const-ref-mutation "refresh channel"
  (apply mutates the site rows the driver re-reads next round) — my
  one-round-then-quiet fixpoint came out exactly as hand-derived.

## Confusing parts (chronological, with exact errors)

**There were no compiler errors** — the first TU compiled clean with
`-Wall -Wextra`. Being honest: all my friction was on the reading side,
plus two wrong-expectation moments I caught BEFORE pinning (no error text
exists for them, and I won't invent any):

1. **The dominance-interval pipeline is undocumented at the point of use**
   (my biggest time sink, ~10 of the 35 reading minutes). The hoist/inv
   banners hand you two of the eleven seats (`dom_begin`, `dom_end`) and
   assume you already own a dominance pipeline; nothing in opt/ tells you
   it is `calculate_dominators_from_entry` (dom.hpp) →
   `make_dominator_forest_given_dominators` (dom.hpp) →
   `calculate_dominance_intervals_given_dominators_and_forest`
   (search.hpp). I found it by grepping `dom_begin` and reading a SIBLING
   USER FILE (usage_hotloops.hpp), not by any doc. A one-line "see
   search.hpp's interval face" in the banner would kill this.
2. **Where does `basic_forest_t` even live?** QUICKSTART §1 shows
   `make_basic_forest` with no include path; my first grep was in
   search.hpp (the header the opt family includes) and found nothing — the
   CSR lives in `graph/csr.hpp`. Harmless (the relative includes make
   everything work), but the quickstart's include list (`graph/csr.hpp`)
   is right there and I skipped it.
3. **The relation CSRs mix index spaces — `is_graph()` is FALSE and
   meaningless for them.** `sites_of_block`'s targets are SITE ids, and
   `args_of_site`'s targets are VAR ids, both ≥ their own row count, so the
   "every target < node_count" check fails. I had a `is_graph()` sanity
   pin drafted for both and caught it only because I re-read the check's
   meaning — a first-timer who copies the QUICKSTART §1 idiom
   (`ok = g.is_graph()`) into their sanity block would get a false FAIL
   against a perfectly good input. The row face is the contract here.
4. **The BEGIN-only dup CSR almost fooled me**: my first expectation for
   `P.dup_args.nodes_index` was `{0,0,1,1}` (the count-prefix-fill's
   +1-size intermediate); the banner's "BEGIN-only, the trailing total pops
   back" is what made me re-read the fill and pin `{0,0,1}` — which is what
   came out. Read-the-banner-or-be-wrong, again.
5. **The eleven/twelve positional parameters are transposition-prone**
   (ALGO.md flags this itself: "three consecutive uintlen_t-ish tables are
   easy to transpose"). `in_loop`, `def_block_of_var`, `const_mask`,
   `dom_begin`, `dom_end` are adjacent same-flavored tables; a swap of
   `dom_begin`/`dom_end` compiles silently (my intervals are
   near-symmetric `[1,2,3,4,7]/[10,9,6,5,8]`, so a swap would mostly
   still "work" — dominance answers would flip in hard-to-see ways). And
   `run_hoist_rounds` REORDERS the tail: build/apply/max_rounds come
   BEFORE dom_begin/dom_end — the driver's parameter order differs from the
   plan kernel's for the same tables. I triple-checked the call sites;
   nothing in the API catches a transpose.
6. **`pair_t` vs `std::pair` mixed return conventions**: the dominance
   intervals come back as the lib's own `pair_t`, the first-site kernel
   returns `std::pair`, `hoist_plan_t::sites` is `std::vector<std::pair>`;
   both speak `.first/.second` and structured bindings, so it is harmless
   — just noticeable.
7. **The oracle for the invariant test's dominance is removal-based** and
   the kernel's is the interval bracket; pinning them equal for all 25
   pairs was MY check (the lib's own fuzz suite does this, but a first
   timer cannot know that without reading graph_fuzz/). It passed, which
   is exactly the confidence signal I wanted.

## Honest verdict — would I use this library again?

Yes — for exactly this class of problem, and that verdict is stronger than
mailroute's because the output matched a FULL hand-derived semantic
expectation (a hoist PLAN, dup rows and all), not just a tour: my oracle,
the banners' contracts and the kernels agreed everywhere on the first run,
19/19 pins, zero warnings, deterministic. The LICM family itself is the
best-documented corner of the lib I have touched: the banner states the
face, the scan discipline, the dup-row meaning and even the CSR pack
discipline.

The costs of entry are all onboarding-adjacent, not capability: the
dominance-interval pipeline hunt (worry 1) is the one place I was genuinely
stuck without docs, the positional-table faces invite silent transposes
(worry 5), and the mixed index spaces make the usual CSR sanity idioms
(is_graph) actively misleading (worry 3). Budget "read the two family
headers end-to-end + one sibling usage file" (~25 min) before the first
line of user code; having done that, the code wrote itself in one clean
pass — I never opened a compiler-error loop at all, which for a first-time
user of any graph library is the first time that has ever happened to me.

Score: **algorithms 9/10, API surface 6/10, docs/onboarding 6/10.**
