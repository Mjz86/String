TASK ID: U4 (the "dishes" usage, color.hpp `color_timeline` + regalloc.hpp
`assign_locations_linear_scan_compact`)

# First-time-user report: a ground-station dish scheduler over color.hpp + regalloc.hpp

## The task I was given

Act as a senior C++ engineer who has never used this library. Build "dishes": a
ground-station operator scheduling satellite downlink passes — each pass a
timeline interval `[start, start+duration)`, K dishes as registers, overlapping
passes needing different dishes, passes beyond K spilling to recording slots,
and a zero-length pass never assigned a dish. Feature BOTH `color_timeline`
template faces (`packed_keys = false` default and `packed_keys = true`) and pin
that they agree; feature `assign_locations_linear_scan_compact` (the current
register-assignment face) — its returned pair, its
`(reg_count, spill_count, source_index, is_register, location_index)` callback
events, and the spill-slot reuse order. Every expectation hand-derived before
compiling, my own plain-loops interval partitioner as the independent oracle,
`color_graph_greedy` used as an oracle ONLY, exit 0 iff all pins pass.

## What I read, in order

1. `graph/test/QUICKSTART.md` (40 lines) — the preamble
   (`using namespace mjz; using namespace mjz::graph_ns;`), the callback rule
   (noexcept callbacks, `dummy_lambda_t`), the honest-warnings list.
2. `graph/test/ALGO.md` — grepped `### color.hpp` and `### regalloc.hpp` and
   read both sections only. The catalog entries that mattered: the
   `color_timeline` sweep description (2 endpoint events, free-list stack,
   empty timelines get `none_v`), the packed-key 33/32/1-bit split, the
   `assign_locations_linear_scan_compact` two-pass compaction, and the
   registers-user's prior findings (pair_t::second undercounts spilled ranges,
   spill callbacks out of timeline order) that I then re-derived and re-pinned
   myself.
3. `graph/color.hpp` (202 lines) and `graph/regalloc.hpp` (163 lines) — the two
   components under test, including `assign_locations_linear_scan` (color.hpp,
   the non-compact sibling — read, not featured) and the deprecated
   `build_interference_forest` / `assign_locations_greedy_coloring` faces.
4. Glue/contract reading the components forced on me: `versions.hpp`
   (`basic_index_range_t` — the `{i, n}` interval, `bounds()`, `overlaps()`,
   `from_the_iota_bounds`), `graph/base.hpp` (the `usable_type_range_c` /
   `usable_index_range_c` vocabulary), `graph/csr.hpp`
   (`make_basic_forest`, `traversal_result_t`, `get_row_of` — for the greedy
   oracle), `releasers.hpp` (`uintlen_t`, `pair_t`), `all_macors.hpp` /
   `asserts.hpp` (what `MJZ_CX_FN` and `asserts.assume_rn` mean — the
   constexpr-replay and the packed-ceiling questions), and one look at
   `usage_registers.hpp` (house style of an existing usage TU only).

## Scenario -> library mapping

| scenario step | library face used |
| --- | --- |
| a pass = interval `[start, start+duration)` | `versions.hpp`: `basic_index_range_t{.i=start, .n=duration}` (`{start, LENGTH}` — not `{start,end}`; `from_the_iota_bounds` converts) |
| dish assignment + dish count (the answer path) | `color.hpp`: `color_timeline<>` (default `packed_keys = false`) |
| same, packed-key face | `color.hpp`: `color_timeline<version_t{}, true>` — pinned to agree with the default face on every input |
| K dishes + recording-slot spill | `regalloc.hpp`: `assign_locations_linear_scan_compact(passes, K, on_assignment)` |
| the 5-tuple assignment events | the `on_assignment` callback: `(reg_count, spill_count, source_index, is_register, location_index)` |
| "a zero-length pass never gets a dish" | the `uintlen_t(-1)` none-sentinel contract of `color_timeline` (empty timelines colored none) + the allocator's spill-wave behavior |
| cross-check only: is 3 dishes really minimal? | my own plain-loops max-overlap counter + my own first-free partitioner (no lib kernel) |
| cross-check only: the old undirected face | `color.hpp`: `color_graph_greedy` over an interference graph I built myself with plain loops (`make_basic_forest` as the container builder) — ORACLE ONLY, never the answer path |

## What was smooth

- The QUICKSTART preamble is exactly right: two using-declarations, include the
  two graph headers, and I never wrote a std include — `std::printf`,
  `std::vector`, `std::array`, `std::views` all ride the lib's own import. The
  no-`-I` contract (relative `"../../color.hpp"` includes) just works.
- `color_timeline` is a genuinely beautiful kernel: one `MJZ_CX_FN` face,
  callable at compile time with `std::array`/`std::vector` inputs, returns
  `pair_t<std::vector<uintlen_t>, uintlen_t>` = (colors, count). My entire
  constexpr replay (~40 static_asserts over the trio, an LIFO probe, a tie
  probe, a touch probe, a degen set, big coordinates, a 12-pass cascade, and
  three full allocator runs) compiled on the first try.
- Both template faces agreed on EVERY input I threw at them — the main schedule,
  every probe, the cascade, big coordinates just under the packed ceiling, the
  reversed input. The agreement is structural (the packed key `(bound<<33) |
  (begin_bit<<32) | id` sorts identically to the unpacked projection
  `(bound*2+begin_bit, id)`), and my pins confirm it empirically.
- The sweep semantics decoded cleanly from the header and matched my paper on
  every case but one (see friction 8 — my paper's bug, not the lib's):
  ends-before-begins at equal bounds (half-open touching never conflicts),
  same-kind ties by array index, LIFO free-list recycling.
- `assign_locations_linear_scan_compact`'s requires-clause spells the whole
  callback contract, so the recorder was written blind and worked first try.
  The empty-pass contract (`uintlen_t(-1)`) held in every configuration,
  including K=0 and K=50.

## What bit me (exact traps, every contract reverse-engineered)

1. **The interval is `{start, length}`, NOT `{start, end}`.**
   `basic_index_range_t` (versions.hpp:165) is `{i, n}` with `ending() = i + n`
   and `bounds() = {i, i + n}`. A pass "[5, 15)" is `.i=5, .n=10`. The
   allocator faces destructure live ranges as `{source, begin, span}` — the
   third field is a LENGTH too. My `std::array<uintlen_t, 2>` `{start,end}`
   probe is rejected at compile time by `usable_type_range_c` (no conversion
   to `basic_index_range_t`), which is the right failure mode — but nothing in
   color.hpp/regalloc.hpp TELLS you the encoding; you learn it from
   versions.hpp or ALGO.md. (Pinned: the negative concept check, plus
   `from_the_iota_bounds(5,15) == {.i=5,.n=10}`.)
2. **`pair_t::second` of the compact allocator is the SURPLUS COLOR COUNT, not
   the spilled-pass count.** `spilled_count = color_count - min(color_count,
   K)` — for my K=2 run it reports 1 while THREE passes spilled (two color-2
   passes + the empty pass). If the operator books recording slots per the
   reported number they will under-provision passes, not slots. (The name says
   "spill count"; the truth is "colors beyond K".) Pinned, and matching ALGO's
   prior note.
3. **The second pass's compacted slot count is `std::ignore`d.** The lib throws
   away `slot_count` from the spill sweep. Amusingly, by a two-line argument
   (spilled ranges active at any time carry distinct colors ≥ K, and at the
   moment the top color is minted all of K..count-1 are simultaneously live)
   the compacted slot count ALWAYS equals the reported surplus — I proved it,
   then pinned it with my own partitioner at K=1 and K=2. So the number is
   right by accident of math, not by plumbing; a client must not rely on the
   code path, only on the invariant.
4. **The callbacks arrive in TWO WAVES, out of timeline order.** First the
   register wave (input order), then the spill wave (input order): my K=2
   sequence is P0,P1,P3,P5,P7,P8 then P2,P4,P6 — P8 ([10,20)) fires before P2
   ([8,12)) even though P2 rises earlier. Every event also repeats the same
   final (reg_count, spill_count) pair. An operator wanting timeline order must
   re-sort by start; nothing in the header warns you.
5. **A zero-length pass rides the SPILL wave, even with dishes to spare.** Its
   color is `uintlen_t(-1)`, which is never `< K`, so `is_register=false` and —
   because the second `color_timeline` pass colors empty timelines none again —
   it gets NO recording slot either: location `uintlen_t(-1)`. At K=3/K=50 all
   8 real passes sit in registers and the empty pass STILL spills, with
   `spilled_count==0` reported. The scenario contract "a zero-length pass is
   never assigned a dish" holds (good), but "it needs a recording slot" would
   be wrong, and the header documents none of this.
6. **The packed face has a silent 2^31 ceiling.** `color_timeline<version_t{},
   true>` asserts (assume-level, i.e. UB in release, not a clean failure)
   `end < 2^31` and index < 2^32, from the 33/32/1-bit key packing. The
   DEFAULT face has no such ceiling ([2^31, 2^31+5) colors fine). The two
   faces are interchangeable ONLY below the ceiling — I pinned agreement just
   under it and the default face above it, but a caller feeding epoch-scale
   nanoseconds to the packed face gets UB, not an error.
7. **`requires { color_timeline<>(x); }` with a non-dependent argument is a
   HARD ERROR on this g++ (14.2), not a false.** My first negative pin
   (`static_assert(!requires { color_timeline<>(raw_start_end); })`) failed to
   compile with "no matching function ... constraints not satisfied" as a
   diagnostic, not a boolean. The portable spelling is a dependent concept
   (`template <class T> concept colorable_timelines_c = requires(const T &t)
   { color_timeline<>(t); };`). A C++ wall, not a lib wall — but it cost me a
   compile cycle and is worth recording.
8. **My own paper was wrong once, and the pins caught it.** In the main
   schedule trace I fired `bP5@30` before `eP7@30` (both at bound 30) — wrong:
   ends fire before begins, so the free list was [1,0] and P5 popped dish 0,
   not dish 1. Three exact pins failed on the first run, I re-derived by hand,
   the lib was right, my comment block was wrong. This is exactly why the
   discipline demands exact-value pins rather than count-only checks: the
   count (3) was right all along; only the assignment pin exposed the error.
9. Minor: the LIFO free-list and the array-index tie-break mean the EXACT dish
   ids are implementation-defined behavior pinned to this build — a FIFO
   recycler would be equally valid. Input order matters when bounds tie (my
   reversed-input pin explicitly notes the no-tie precondition). Fine for an
   operator, but a client must not persist dish ids across lib versions.
10. Minor: `color_timeline` has no doc banner and its 33/32/1 magic constants
    carry asserts but no comments (ALGO says the same); the misnomer
    `assign_locations_linear_scan*` ("interval coloring", not linear scan) is
    still confusing in a register-allocation context.

## Build

- `g++ (Debian 14.2.0-19) 14.2.0`, `-std=c++2a -O1 -Wall -Wextra`:
  **zero warnings**, clean exit, driver TU ~5.0 s. Also clean at `-O2` (63/63
  again). Standalone TU is exactly
  `#include "<abs>/usage_dishes.hpp"` + `int main(){return
  dishes_demo::run_dishes();}` — no `-I` flags, the usage header reaches the lib
  with true relative paths `"../../color.hpp"` / `"../../color.hpp"`.

## Pinned facts

63 numbered checks, every one pinned to values hand-derived before its code ran,
plus ~40 static_asserts (the constexpr replay — the whole family is
`MJZ_CX_FN`/constexpr, so the trio, the LIFO/tie/touch/degen probes, big
coordinates, the 12-pass cascade (dish = k mod 4), AND three complete
`assign_locations_linear_scan_compact` runs ({used, spilled, callbacks} = 219 /
129 / 309) are compile-time facts; four of them are echoed as runtime checks).
The pins cover: the 9-pass schedule's exact dish assignment
`{0,1,2,1,2,0,none,0,0}` and count 3; the none sentinel; palette compactness;
feasibility over the 11 hand-listed interference pairs; half-open touching;
determinism; input-order independence (no-tie precondition); packed/unpacked
agreement on 10 inputs; the LIFO pop that a FIFO would answer differently
(colors[3]==2, and in the spill pass slot[3]==1); same-begin index-order ties;
identical intervals never sharing; the packed ceiling neighborhood; the
12-pass cascade periodicity; the exact two-wave callback sequences at K=0/1/2/
3/50 (with (reg_count, spill_count) verified on every event); the undercount
(1 reported vs 3 spilled) and the latent slot-count equality; the gapless dish
schedules (dish 0 = [0,35) through FOUR passes; dish 1 = [5,25)); slot reuse by
touching and disjoint spills; the empty-input / all-empty / singleton /
empty+identical-twins degen sets; and the empty-pass contract swept over K.

**Result: 63/63 PASS, 0 failed, exit code 0.**

## Mutation check

Copied the lib to /tmp, broke exactly one hand expectation — the schedule pin
`hand_colors {0,1,2,1,2,0,none,0,0}` -> `{0,1,2,1,2,1,none,0,0}` (the exact
mistake my paper originally made). Rebuilt, reran:

- the three checks that ride the hand table failed correctly (5: the assignment
  pin, 11: the delete-empty-pass pin, 21: the reversed-input pin),
- everything oracle-driven stayed PASS (4: the count, 12: the packed/unpacked
  agreement, 22-23: my partitioner, 24-26: the greedy oracle) — the oracle and
  the expectation tables are properly separated,
- `63 checks, 3 failed`, **exit code 3** (non-zero, as required).

## Verdict

Yes, I would use it again — this is the friendliest component pairing I have
met in this lib. `color_timeline` is a single constexpr face with clean interval
semantics, an optimal-by-construction answer (max overlap, confirmed by three
independents), two spellings that provably agree under the documented ceiling,
and a none-sentinel that maps perfectly onto "no dish". The compact allocator
does the right allocation. What you must bring yourself: the {start,length}
encoding is undocumented at the call sites, the reported "spilled" number is a
surplus-color count (undercounts spilled passes), the slot count is
mathematically-but-not-plumbingly equal to it, the event stream arrives in two
input-order waves rather than timeline order, an empty pass silently rides the
spill wave with location none however many dishes you have, and the packed face
turns into UB above 2^31. None of these are hard once pinned — and now they are.
