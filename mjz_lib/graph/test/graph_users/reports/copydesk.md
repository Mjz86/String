TASK: copydesk (TUI round, opt family: dse.hpp)

# copydesk — dead-store audit of a print-shop job sheet over `graph/opt/dse.hpp`

First-time-user report. The only spec was the task brief; every expected
fact was hand-derived on paper BEFORE the kernel ran (the full 21-event
sweep trace is a comment block at the top of `usage_copydesk.hpp`).

## the scenario

A print shop runs a job sheet as straight-line register code over 5
registers r0..r4: 12 lines of `reg[k] = reg[j] op const`, one self-copy,
and a final `print r0, r4` (the final read of exactly 2 registers). Every
write costs ink. The shop wants the dead-store pass: which WRITES are
overwritten before any read (wasted ink) and the pruned sheet that prints
the same result. The sheet deliberately contains: a genuinely dead write
(op9 `r0 = 99`, overwritten unread), a second dead-by-overwrite (op5
`r4 = r3 * 2`), a self-copy (op6 `r2 = r2`, dead by the same-value rule),
a write read twice then overwritten (op4, live), and a trailing store no
later op ever reads (op3 — the window cannot remove it).

## how I found things

1. `test/QUICKSTART.md` — the preamble (the opt family rides one
   namespace deeper: `mjz::graph_ns::opt_ns`, and `none_v` lives in
   `graph/opt/base.hpp`).
2. `test/ALGO.md` grep `dse.hpp` — the catalog entry:
   `calculate_dead_stores(events_of_block)`, the `dse_event_t` shape
   (kind/group/key/val), the three event kinds (`dse_store_v`,
   `dse_load_v`, `dse_break_v`), the two rules
   (`dse_overwrite_v`, `dse_same_v`), complexity
   O(events x live-table), plus the weaknesses (linear scan per event;
   junk kind silently falls through to the STORE branch).
3. `graph/opt/dse.hpp` itself (143 lines) — and here is the difference
   with the reach round: this header carries a genuinely excellent banner
   comment: THE MODEL (exact identities, window breaks, "Instrs that are
   provably pure and non-trapping ... emit no event"), THE RULES in
   firing order ("a pair fires exactly one", "the survivor keeps the kill
   chain alive below"), and THE OUTPUT (site = the store's GLOBAL event
   ordinal, paired to instruction indices through the client's own
   parallel row). I never had to guess the semantics.

## scenario -> library mapping

| need | face | what I pinned |
|---|---|---|
| the sheet | `copydesk_sheet_v` (12 ops) | replay semantics: final registers (40, 40, 13, 6, 38), print "40, 38" |
| the event stream | `dse_event_t{dse_load_v/dse_store_v, group=0, key=reg, val=SSA id}` — 21 events, one row (one block; nothing traps/calls mid-sheet so no `dse_break_v` is needed; the print is an EXACT read = 2 loads) | 1 row / 21 events / 11 stores / 10 loads |
| the dead-store pass | `calculate_dead_stores(events)` | exact sequence in DISCOVERY order: `{11, same}, {9, overwrite}, {16, overwrite}` -> ops {6, 5, 9}; 3 dead / 8 live, write-for-write verdicts for all 11 stores |
| the pruned sheet | replay dropping exactly the kernel's dead writes | IDENTICAL final registers and the same printed pair |
| window soundness | the same 2 stores in ONE row vs TWO rows | one row -> `{0, overwrite}`; two rows -> `[]` (a block boundary is a window break; the pass does NOT kill across it) |

Modeling notes I had to derive myself: a copy `r_a = r_b` stores the
CURRENT value id of r_b (the banner's "SSA: the id IS the value" is the
key sentence) — my builder runs a 4-line SSA-numbering pass
(`vid_of_reg`) to emit `val` correctly; that is what makes the self-copy
a same-value store that dies by rule `dse_same_v`. The self-copy's own
read (load of the source) also sets the remembered entry's read flag —
harmless here, but it means the last-read table for the TUI walk counts
it.

## walls I hit

1. **The output ORDER is undocumented.** The banner describes the *sites*
   but not the sequence order; ALGO.md neither. Hand-tracing the sweep I
   noticed the kernel pushes dead verdicts in DISCOVERY order: the
   self-copy verdict at event [11] is pushed BEFORE the overwrite verdict
   at event [13], even though its site (11) sorts after the killed
   store's site (9). So `dead[0] = {11, same}` and `dead[1] = {9,
   overwrite}`. My exact-sequence check pinned this and the kernel
   matched — but a first-timer who assumed site-ascending order would
   write the wrong expectation. One sentence in the banner would fix it.
2. **My own hand arithmetic was wrong once.** I first wrote "9 load
   events" in the fact table; the builder emits 10 (op2,3,4,5,6,7,8,10
   singles + the print's 2). The count check caught it; the derivation
   comment block now says 10. (Classic off-by-one on the print's second
   load.)
3. **The site (global event ordinal) numbering includes loads**, so the
   op-index -> site mapping shifts whenever a load is inserted. Not a
   bug, but the banner's phrase "GLOBAL event ordinal (ascending across
   the rows)" deserved a worked example: with my emission order, op5's
   store is site 9 and op6's is site 11, and any re-ordering of the
   emission silently re-numbers everything downstream. My builder keeps
   the parallel `store_site_of_op` row exactly as the banner instructs.
4. **No requires-clause / no input concept on the kernel** (`const auto
   &events_of_block`): anything range-of-ranges compiles, including
   shapes the model was never meant to see. ALGO.md's junk-kind
   fall-through weakness (a kind that is not 0/1/2 hits the STORE branch)
   is real but out of my scenario's scope — I only note it.
5. Zero compile friction otherwise: dse.hpp pulls opt/base.hpp, so the
   QUICKSTART preamble's `opt_ns` line works without extra includes
   (unlike the evacmap round, where the preamble broke), `none_v` is
   exactly where QUICKSTART says, and there are no callbacks at all in
   this kernel — no `noexcept`-lambda wall, no `dummy_lambda_t` needed.

## what was smooth

- The in-banner contract is the best documentation I met in this
  library: the two rules, their firing order, the survivor-stands detail
  and the window-break discipline are all in plain prose at the top of
  the file. I could hand-trace the entire 21-event sweep from the banner
  alone and got the kernel's answers right on the first run (after
  fixing MY load count, the kernel's verdicts matched the trace
  exactly).
- The kernel is a pure function returning `std::vector<dse_dead_t>`;
  client-side storage everywhere; zero allocation surprises; the
  rules/constants (`dse_store_v = 0`, `dse_load_v = 1`, `dse_break_v =
  2`, `dse_overwrite_v = 0`, `dse_same_v = 1`) are exactly as ALGO.md
  says.
- The window-break soundness demo (1 row vs 2 rows, same stores) worked
  exactly as the model promised — a genuinely nice contract to be able
  to verify as an outsider.

## TUI face

14 frames (>= 8 required), cycling `frame % 14`: frame 0 = the job sheet
as it arrives; frames 1-12 = the sweep walks op 0..op 11 (current op
highlighted with `=>`, each write's LAST READ marked in green the moment
the sweep passes it, dead writes struck through — SGR strikethrough
`\x1b[9m` + `~~code~~` + dim — the frame the killer runs); frame 13 = the
pruned sheet + PASS badge. Register snapshots per frame, fixed data
only, 24 lines x exactly 80 visible columns, pure string building, no
I/O. Verified by a scratch TU (24/80, per-frame determinism, f vs f+14
identical).

## verification

- gcc 14.2 `-std=c++2a -O2 -Wall -Wextra -Wshadow -Wuninitialized
  -Wsign-conversion`: **0 warnings, 0 errors, exit 0** — and, unlike
  the reach round, completely empty stderr (this include chain never
  touches uintN.hpp).
- clang 19 same flags: **0 warnings, 0 errors, exit 0**.
- Both binaries run twice, `cmp` clean; gcc and clang stdout
  byte-identical.
- **23 facts derived, 23 passed, 0 failed** (event shape, dead count,
  exact dead sequence, 11 write-for-write verdicts, dead-ops mapping,
  full replay, pruned replay identical, both window-break controls).

## scores

- algorithms: **9/10** — the two-rule in-window kill table is sound,
  order-of-rules handling is careful (a pair fires exactly once; the
  survivor keeps the kill chain alive), the window-break discipline is
  correct and conservative, and everything matched my hand trace. The
  linear per-event scan is an honest, stated hedge at my sizes (a
  hash/flat-map face would earn the 10).
- API design: **8/10** — pure function, client storage, no callback
  ceremony, `version_v` default template, constants named and public.
  Docked for the unstated output order (wall 1) and the untyped
  `const auto&` input with no requires-clause (wall 4).
- documentation: **8/10** — the banner is a model of what this family
  should look like (model / rules / output in prose), ALGO.md adds
  complexity and honest weaknesses. The two missing sentences (output
  order; a worked site-numbering example) cost the last two points.

**Would use again: yes — this is the friendliest face of the opt family
I have met so far.**
