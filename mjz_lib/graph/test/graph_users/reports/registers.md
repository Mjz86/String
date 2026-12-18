TASK ID: other-components-6/8 (registers, regalloc.hpp)

# registers — a bytecode interpreter's register allocator over `graph/regalloc.hpp`

An honest first-person report. My earlier self (this same task, cut off mid-session)
wrote `/home/z/my-project/agents_stage/usage_registers.hpp` — a usage program whose
every expected answer was hand-derived on paper before the library ran. This
continuation session did the honest part: I re-read the component myself (so the
friction described below is mine, not inherited hearsay), rebuilt, ran, mutated,
and standalone-checked. **No pinned expectation turned out wrong; nothing in the
usage file needed fixing.**

## the task

A register allocator for a straight-line bytecode interpreter: 14 instructions over
virtual registers v0..v8, each with a live range [def, last_use]. The library work is:
build the interference graph over live ranges, allocate physical registers, and
survive starvation (too few registers → spill to packed stack slots), including
degenerate ranges. The brief asked for 33 pinned checks, zero-warning compile, a
mutation check, and a standalone-header check of `regalloc.hpp`.

## what was read (the discovery path)

Earlier session (recorded in the usage file's comments — I re-verified each claim
against the code this session):

1. `test/QUICKSTART.md` (40 lines) — the build line, the namespace preamble, the
   callback wall (`noexcept` callbacks, `dummy_lambda_t`), and the "honest warnings"
   (builders copy rows verbatim; lazy views of temporaries; the guarded
   `make_forest_given_parents_inludes` spelling).
2. `test/ALGO.md` grep `### regalloc.hpp` — the three-face catalog: the verdict
   ("mixed — the two timeline-based allocators are canon, but
   `build_interference_forest` is O(T²) brute force and greedy ignores the in-tree
   orderings") and the per-face contracts.
3. `graph/regalloc.hpp` itself — 157 lines, **zero comments** (license only). Every
   contract had to be read out of the code.
4. `graph/color.hpp` (the dependency regalloc builds on): `color_timeline`'s event
   sweep and free-list, `color_graph_greedy`'s iota order, and
   `assign_locations_linear_scan` (the non-compact oracle).
5. `mjz_lib/versions.hpp:211-227` — `basic_index_range_t::{has_inside, overlaps}`:
   span-0 ranges never overlap anything; equal starts always do; boundaries are
   half-open.

This continuation session: re-read all of the above, then the four verification
steps (build/run, mutation, standalone, typo sweep over `graph/*.hpp`).

## scenario -> library mapping

| scenario need | library face | what I pinned |
|---|---|---|
| interference over live ranges | `build_interference_forest(live_ranges)` | exact CSR: 34 slots / 17 undirected edges, per-row adjacency, symmetric, K4 clique {v2,v3,v4,v5} |
| register assignment, plenty of registers | `assign_locations_linear_scan_compact(ranges, K=5, cb)` | pair_t {4,0}; the full hand-traced sweep assignment |
| starvation / spilling | `..._compact(ranges, K=2, cb)` | pair_t {2,2}; spilled set {v2,v5,v7}; slot compaction (disjoint pair shares slot 1) |
| graph-coloring allocator | `assign_locations_greedy_coloring(ranges, K, cb)` | K=5 and K=2 hand-traced colorings; reversed-vector order sensitivity |
| degenerate ranges | all three faces | span-0, single-instruction, two identical ranges |
| independent oracle | `color.hpp::assign_locations_linear_scan` (non-compact) | same answers; inline-vs-deferred spill callbacks |
| my own oracle | hand pressure table + backtracking k-colorability + half-open overlap math | min k = 4 == library count in all four no-spill runs |

## what was smooth

- The three faces compose exactly as ALGO.md advertises: compact scan = pass-1
  `color_timeline` + a second `color_timeline` over the spilled ranges; greedy =
  `build_interference_forest` + `color_graph_greedy` + the same spill pass. I could
  predict every answer on paper from that structure — and all 33 predictions held.
- `build_interference_forest` is a pure views pipeline (`iota | transform | filter |
  transform` into `make_basic_forest`); rows come out ascending, no dedup needed,
  `is_graph()` clean.
- The requires-clauses state the callback arity exactly
  (`on_assignment(reg_count, spill_count, source, bool, location)` — `noexcept`),
  so a wrong callback signature is a hard compile error, not a mystery.
- The oracle agreement: compact vs non-compact linear scan gave identical
  assignments at K=5, and identical spilled locations at K=2 (naive `color-K`
  coincided with the compacted packing on my instance — pinned as a check, not
  assumed).

## what bit me (traps, in the order they bite)

1. **`basic_index_range_t` is `{i, n}` = start + LENGTH, not `{begin, end}`.**
   A live range [def, last_use] must be encoded `{def, last_use-def+1}` — half-open
   `[def, last_use+1)`. Get `n` wrong and nothing complains; you just get a
   different interval graph. (QUICKSTART's "builders COPY rows verbatim" warning is
   the same family of silent-trap.)
2. **`build_interference_forest` answers in range-POSITION space, not source space.**
   CSR node i = the i-th range of the input vector; the `source` field does not ride
   into the forest. In my main scenario vreg ids happened to equal positions — a
   coincidence that would silently mislead if vregs were numbered sparsely. My
   degenerate section deliberately uses sources 20..23 to pin this: row 2 holds `3`,
   not `23`.
3. **The return contract of the allocator's `pair_t`.** `.first` is fine
   (registers actually used = `min(color_count, K)`). `.second` is
   `color_count - used_registers` from pass ONE — surplus COLORS, not spilled
   ranges. At K=2 my run spills three ranges (v2,v5,v7) while reporting 2, because
   colors 2 and 3 (not ranges) are what's counted. Worse, the second pass computes
   the true packed `slot_count` and then literally does `std::ignore = slot_count;`
   (regalloc.hpp:80 and :151) — the API cannot report the number of spill slots it
   just built. This is a genuine library wart (ALGO.md flags it too) and it is the
   single most misleading number in the file.
4. **Callback stream is two-phase, not a sweep.** In the compact/greedy faces all
   register callbacks fire first (vector order), then all spill callbacks fire after
   (vector order, from the second pass). My K=2 pins: v2's ordinal is 6 while the
   oracle's is 2. If you consume the stream as a timeline you will misassemble.
5. **The two faces DISAGREE on span-0 (never-used) ranges.** Compact: `color_timeline`
   initializes colors to `uintlen_t(-1)` and skips span-0 ranges in the event
   generation, so a dead def answers `is_reg=false, location=uintlen_t(-1)` (and its
   callback is deferred to the spill batch, firing last). Greedy: `color_graph_greedy`
   happily gives the isolated node color 0 → "register 0". Same input, two different
   truths. Neither is wrong; both are un-announced. Also pinned: every callback
   reports `spill_count=0` even while a range takes the spill path (it's the surplus-
   color number again).
6. **Greedy order sensitivity.** `color_graph_greedy` feeds iota, so reversing the
   input vector produces a different (still valid, still 4-register) assignment.
   ALGO.md's complaint that `optimize_maximum_degree_ordering` exists in-tree and is
   not used is visible from the call site (regalloc.hpp:130).
7. **`edge_count()` counts DIRECTED slots** — 17 undirected interference edges answer
   34. Same for `traversal_result_t` everywhere; my checks pin both numbers.
8. `color_timeline`'s tie-break (ends before begins at equal positions: sort keys
   `endi*2` vs `begi*2+1`) and free-list LIFO discipline — both needed for the exact
   hand trace; neither is documented in the header.

Friction from THIS session (small, honest): quoted-include resolution means a
mutated header copy must live in a copied `mjz_lib` tree (`-I` order alone doesn't
redirect `#include "color.hpp"`); and my first typo-sweep regex was too noisy
(`inser` matching every `insert`) — redone with word boundaries.

## compile time + warning status

- Driver TU (`/tmp/regcheck/drv.cpp`: include usage + `int main(){return
  run_registers();}`), `g++ -std=c++2a -O0 -Wall -Wextra -I .../mjz_lib`:
  **zero warnings, zero errors, ~3.0 s wall** (user 2.9 s).
- Standalone TU (`#include "graph/regalloc.hpp"` + empty main), same flags:
  **zero warnings, ~1.9 s wall**.

## pinned-fact count + PASS count

**33 pinned checks. 33 PASS, 0 FAIL.** Program exit code 0.
(`RESULT: 33/33 checks passed, 0 failed`.) No expectation was wrong, so the usage
file was not modified in this continuation.

## mutation-check result

Copied `mjz_lib` to `/tmp/mut`, mutated ONE predicate in the copy —
`build_interference_forest`, `a != b` → `a < b` (regalloc.hpp copy, line 103) —
making the interference CSR upper-triangular (asymmetric). Rebuilt the same driver
against the copy: **13/33 checks FAIL** (checks 6,7,8 — forest shape/adjacency;
20-26 — greedy face; 27,30,31 — degenerate forest/greedy) and the **exit code goes
to 13**. The compact-scan checks (9-19, 28-29) still pass, exactly as they should —
that face never touches the interference builder. The harness catches mutations.

## standalone-header result

`#include "graph/regalloc.hpp"` + empty `main`, `-I .../mjz_lib`, same flags:
**compiles and links clean, zero warnings, exit 0.** `regalloc.hpp` does NOT have
the standalone-include bug class that a previous round found in `matching.hpp`
(that one reportedly dragged in unresolved includes; here `color.hpp` → `csr.hpp` →
`optimize.hpp` is a self-contained chain).

## typos noticed in graph/*.hpp (NOT fixed — the author collects these)

- `graph/csr.hpp:1020` — **`make_forest_given_parents_inludes`** ("inludes" for
  "includes"). This is the real exported API name, also visible at `csr.hpp:1058`,
  `dom.hpp:276`, and spelled the same way in QUICKSTART.md — a load-bearing typo
  every caller must reproduce.
- `graph/dijkstra.hpp:335` — **`calculate_A_start_path`** ("A_start" for A\*).
  ALGO.md records this as the author's deliberate asterisk-free spelling ("stays"),
  so I list it as intentional, but it is still a spelling a first-time reader trips
  on.
- Verified-absent (fixed in the earlier "12-18 typo round" per ALGO.md, and I
  confirmed by scan): `heap_strotage`, `inf_initilized`, `distance_metic_`,
  `edge_wight_` — no hits in `graph/*.hpp` today.
- `regalloc.hpp` and `color.hpp` themselves: no misspellings found — regalloc.hpp
  has no comments to misspell (its own honest problem).

## verdict + would I use it again

Yes, with two reservations I'd want pinned down before shipping. The allocation
*answers* were correct on every instance I threw at them — 33/33 against
hand-derivations, a brute-force k-coloring oracle, and an independent
implementation in `color.hpp` — and the callback contract is enforced at compile
time. But this is a component where the sharp edges are in what it does NOT tell
you: `pair_t::second` undercounts spilled ranges (it counts surplus colors and
discards the real slot count with a literal `std::ignore`), the two faces answer
differently on never-used ranges, the spill callbacks arrive out of timeline order,
and the interference build is O(T²) with an in-tree linear-time ordering helper
sitting unused next to the greedy face. For a toy interpreter (my ~9 vregs) none of
that costs anything; for a real backend with thousands of vregs I'd measure the
O(T²) build first and decode `pair_t` myself rather than trust its second element.
Would I use it again: yes — it's three small composable faces over a coloring core
that has never given me a wrong answer, and now I know exactly which footguns to
step around.
