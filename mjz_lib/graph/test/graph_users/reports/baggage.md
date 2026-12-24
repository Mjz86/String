# UX usage — baggage: honest first-time-user report

**Who**: competent C++20 dev, using `mjz::graph_ns::opt_ns` for the
FIRST time (no session context; QUICKSTART.md + ALGO.md + the headers
were my only sources; forbidden files untouched).
**Task "baggage"** (opt family, `vn.hpp`): an airport carousel dedup.
12 bags arrive at one desk; each carries a 64-bit content fingerprint
`F = (weight << 40) | (route << 16) | tag prefix`. The value-numbering
pass must assign each bag the number of the FIRST bag with an identical
fingerprint; the desk then prints one label per distinct fingerprint.
I designed the stream by hand: 5 distinct fingerprints (A/B/C/D/E)
with collisions by design, one bag (b08, class E) whose fingerprint is
FA with ONE bit flipped (the tag parity bit — same weight class, same
route, not a duplicate), plus a two-block follow-up that exercises the
dominator-SCOPED table: a trolley rescan (a CHILD of the belt block)
and a bay-B counter (a SIBLING) that re-keys a torn-tag bag whose
fingerprint was first keyed at the trolley — the sibling must MISS it.
Every table (ren, rep, keep, hits, groups, mixed keys, fixpoint) was
derived by hand first, double-checked by a /tmp simulation of my own,
then pinned.
**Deliverable**: `../usage_baggage.hpp` — `run_baggage()` returns the
failed-fact count (0 = all verified); `tui_baggage_frame()` walks the
dedup as an 11-frame terminal animation (24 lines × 80 cols).

**Build**: g++ (Debian 14.2.0-19) 14.2 and clang 19.1.7, both
`-std=c++2a -O2 -Wall -Wextra -Wshadow -Wuninitialized
-Wsign-conversion`, NO -I flags, TU = `#include ".../usage_baggage.hpp"`
+ `int main(){return run_baggage();}`. **Zero warnings on both
compilers** (build logs: 0 bytes), ~5.2 s (g++) / ~6.5 s (clang).
Runs exit 0 on both; **85/85 facts PASS**; two runs of each binary cmp
byte-identical.

## Kernels called (exact names, all in mjz::graph_ns::opt_ns)

- `value_number(n_vars, dominator_tree, sites_of_block, site_info,
  args_of_site, preds_of_site, const_mask, const_val)` — the scoped
  value-numbering kernel (graph/opt/vn.hpp:97), the whole dedup rides
  its `vn_const_v` face keyed by `c`, first-match-wins. Called on the
  full stream (twice — purity), and once on the pass's own output
  (the fixpoint).
- `mixed_sort_key(n_vars, const_mask, const_val, v)` — the orderable
  operand tag (graph/opt/vn.hpp:311), pinned directly for the label
  print order (a const-only stream never exercises it inside the
  kernel).
- Support: `make_basic_forest` (the dominator-tree children rows,
  graph/csr.hpp); types `vn_site_t<>`, `vn_result_t<>`, `vn_const_v`,
  `none_v`.

## The pinned facts (85 checks, all PASS)

| # | fact | status |
|---|---|---|
| 0 | my own tables agree: FE == FA ^ 1 (the one-bit story) | PASS |
| 1 | block structure: dom-tree children 0:{1,2}; sites per block 12/4/2 | PASS |
| 2 | ren for all 18 vars == hand table (belt dups + trolley + bay B) | PASS |
| 3 | rep ( printed number ) for the 12 bags == `00 01 00 03 01 00 06 03 08 06 01 00` | PASS |
| 4 | keep for all 18 sites: 1 exactly at the 5 leaders + 2 torn first-keyings | PASS |
| 5 | hits == 11 (belt 7 + trolley 3 + bay B 1) | PASS |
| 6 | distinct fingerprints == 5, two ways (belt keep-count, unique reps) | PASS |
| 7 | label groups partition the stream: A{0,2,5,11} B{1,4,10} C{3,7} D{6,9} E{8}; every bag in exactly one group | PASS |
| 8 | scoping: trolley re-keys hit leaders 1/6/0; torn FT keyed at the trolley MISSES (keep); bay B re-key hits 3; torn re-key MISSES (B1's entry died on leave) | PASS |
| 9 | mixed_sort_key: absent->0; plain var -> raw id (12); leader keys exact (0x8000000000337c7c etc.); 0 < 12 < key(C); key(E) < key(A); label order == C,E,A,B,D | PASS |
| 10 | fixpoint: re-run on the 7 kept sites -> 0 hits, all keep, all ren none, label table IDENTICAL | PASS |
| 11 | pure double-run: ren/keep/hits byte-identical | PASS |

## Walls I hit (exact texts)

1. **A segfault of my own making (exit 139).** The label-table frame
   pushed more log lines than the 12-slot array had; `log[li++] =
   ...` ran off the end. My guard (`push_log`) and dropping the belt
   rows on late frames fixed it. NOT a library bug — but worth
   recording because the crash looked like a kernel problem for a
   minute before I localized it to the TUI code.
2. **The kernel is 8 positional parameters; a const-only stream uses
   4 of them.** `args_of_site`, `preds_of_site`, `const_mask`,
   `const_val` are dead weight for a fingerprint-keyed dedup, but I
   still had to size them correctly (any phi/bin site would index
   them, and the walk indexes `sites_of_block` per block). A
   `value_number_consts` thin face would have made the dedup use-case
   discoverable; instead I had to read the banner twice to trust that
   `tag = vn_const_v` keys by `c` ALONE.
3. **The dominator_tree parameter wants CHILDREN rows, and block 0 is
   the root whether you like it or not.** `value_number` passes
   `dominator_tree.range()` to `for_each_dom_scoped_block`
   (graph/opt/base.hpp:63), whose first act is
   `frames.push_back({0, 0, capture_marks()})` — the walk ALWAYS
   starts at block 0; a block not under 0 is never scanned. Nothing in
   ALGO.md or the banner states this; I found it reading the shared
   walk. My belt makes block 0 the root anyway, so no damage — but a
   CFG whose entry is not block 0 would silently scan the wrong root.
4. **ren == none_v reads like "unreachable".** A leader's ren is the
   none sentinel exactly like an untouched var; the "number of the
   first bag" must be derived (`rep(v) = ren[v] == none_v ? v :
   ren[v]`). The struct comment says "var -> surviving defining var /
   none_v", which is honest, but I pinned BOTH readings (ren and rep)
   so the table can't be misread later.
5. **The scoping rule is prose, not contract.** "an entry is in scope
   exactly at the blocks its defining site dominates" is in the
   banner — good — but there is no requires-clause or callback that
   exposes the truncation; my sibling-miss fact is the only way to
   verify it from outside. It verified exactly as derived (both torn
   sites keep, two separate labels).
6. **mixed_sort_key is never exercised by a const-only call.** ALGO.md
   calls it "THE canonicalizer key" shared with the kernel's bin
   keying — but with no bin sites the kernel never calls it; the
   label print order is client-side. Fine (it is a public free
   function and pinned beautifully — the one-bit flip orders E before
   A), just surprising given the catalog's framing.
7. **-Wsign-conversion vs uintlen_t(64-bit)** forced casts around
   every `.size()` and `std::to_string` — my noise, not the lib's.

## API/doc friction (smaller things)

- The GOOD surprise: with `vn.hpp` included, the full three-line
  preamble compiles as QUICKSTART promises (opt/base.hpp rides the
  include) — the exact wall my gridfault project hit does not exist
  here. The QUICKSTART's opt_ns warning is accurate and useful.
- The banner in vn.hpp is genuinely excellent (the contract, the
  taint rule, the historical const-0 encoding) — the best-documented
  header I touched this round. The catalog entry complements it with
  honest costs (linear first-match scans, quadratic phi taint).
- The const face's first-match-wins IS the "first bag with the same
  fingerprint" — but nothing documents that reading; a dedup user must
  derive it from the scan order. One example in the banner would seal
  it.

## Scores (1–10)

- **algorithms: 8** — the scoped-table discipline did exactly what
  the contract says, on the first correct-input run: belt leaders,
  dup suppression, child visibility, sibling blindness, fixpoint, all
  matching my simulation; only docked because a linear-scan table is
  O(S×T) worst case and the catalog admits it.
- **API design: 6** — the 8-positional-parameter kernel with 4 dead
  params for the flagship use-case, children-rows-only dominator
  input, the hardcoded block-0 root, and no const-only thin face add
  up to real first-timer drag.
- **documentation: 8** — the in-header banner is a model for the
  family (contract + taint + encodings + reasons); ALGO.md adds costs
  and the shared-walk history. Loses points only for the unstated
  block-0-root rule and the missing dedup example.

**Would I use it again?** Yes, with a crib note taped to the monitor:
"children rows, block 0 is the root, none_v = leader." The kernel
answered every hand-derived fact correctly and the scoped table is
exactly the right shape for hierarchical dedup/CSE-like passes. What I
would change first: a const-only face (or a dedup example in the
banner), and one sentence in ALGO.md stating the walk starts at
block 0.
