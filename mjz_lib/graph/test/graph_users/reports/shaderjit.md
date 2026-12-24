# shaderjit — first-timer UX report (task: TUI register-allocation demo)

**Task**: a tiny shader JIT allocates 3 physical registers for 7 virtual
register intervals live on half-open instruction ranges, using the
"compact linear scan" family from `graph/color.hpp`.

**Kernels actually called** (all found via QUICKSTART → `grep ALGO.md
"compact linear scan"` → reading `graph/color.hpp`):

| kernel | header | role |
|---|---|---|
| `assign_locations_linear_scan_compact` | `graph/color.hpp` | THE answer path (registers wave + compacted spill-slot wave) |
| `assign_locations_linear_scan` | `graph/color.hpp` | the plain twin, inline spill wave (differential oracle) |
| `color_timeline` (default + `packed_keys=true`) | `graph/color.hpp` | the underlying sweep, pinned directly |
| `build_interference_undirected_graph` | `graph/color.hpp` | the all-pairs conflict check (9 hand-listed overlap pairs) |
| `basic_index_range_t::overlaps / has_inside / bounds` | `versions.hpp` | the interval semantics |

**Results**: 23 hand-derived facts, 23 passed, 0 failed. g++-14 and
clang++-19: `-Wall -Wextra -Wshadow -Wuninitialized -Wsign-conversion`,
**zero warnings**, exit 0; each binary run twice, `cmp` identical
(byte-deterministic; gcc output == clang output too). TUI: 9 distinct
frames (24 lines x 80 visible cols, validated programmatically), frame 0
= unassigned intervals, frames 1..7 walk the callback wave one interval
at a time (v0 v2 v3 v4 v5 v6, then the deferred spill v1), frame 8 =
full assignment + conflict tally + PASS badge.

## How I found things

QUICKSTART.md's 40 lines were genuinely enough to start (relative
includes, CSR idiom, callback rule). ALGO.md's `color.hpp` section is the
real manual — it gave the exact callback arity, the spill/split rules,
and even the *known weaknesses* (which later turned out to be accurate
warnings, see walls 3-4). The final source of truth was `color.hpp`
itself (284 lines, readable in one sitting); the sweep's event keys
(`begin*2+1` vs `end*2`, LIFO free list) had to be read from the source
to hand-derive the exact color trace — ALGO.md gives complexity, not the
deterministic tie order.

## Walls I hit (exact text)

1. **The QUICKSTART preamble does not compile from a graph-family seat.**
   `using namespace mjz::graph_ns::opt_ns;` →
   `error: 'opt_ns' is not a namespace-name`
   (g++ 14.2). `opt_ns` only exists once an `opt/*.hpp` header is
   included; `color.hpp` never reaches it. I dropped the third line (this
   task needs no opt kernel) rather than include a header I don't use.
   The "whole preamble" promise is header-dependent, not universal.
2. **Passing the kernel into a generic lambda parameter** (I wanted one
   recorder for both assigners) →
   `error: no match for call to '(const ...::<lambda(auto:147&&)>) (<unresolved overloaded function type>)'`
   / `couldn't deduce template parameter 'auto:147'` — `assign_locations_
   linear_scan_compact<>` as an argument to an `auto&&` parameter. I
   rewrote to direct calls (one shared callback lambda, two call sites).
3. **The register/spill id collision bit my own fact code.** My first
   "no two overlapping intervals share a location" check compared raw
   location ids; v0 (register 0) vs v1 (spill SLOT 0) compared equal and
   the check FAILED even though the allocation was right. ALGO.md
   documents this exactly ("spill slot ids restart at 0 per pass ... unless
   the bool flag is respected") — the API makes kind+id a client-side
   pair, and the failure mode is a silent false negative.
4. **The misnomer is real.** `assign_locations_linear_scan*` is NOT a
   Poletto linear scan (no active list, no per-interval spill decision);
   it is an *optimal interval coloring* followed by a budget split. I
   designed my scenario expecting a scan and had to re-derive against
   the sweep instead. The algorithm is better than the name; the name is
   still wrong (ALGO.md agrees with itself here, which is unusual and
   welcome).
5. **The `{source, begin, span}` contract is only in the kernel body** —
   the signature says `const auto &live_ranges`; the destructuring
   `const auto &[source, i, n]` (member ORDER matters, third field is a
   LENGTH not an end) is discoverable only by reading the source. I
   got it right because a prior report (dishes) called it out; a
   first-time user without that luck gets silent garbage.
6. **Deferred spill wave ordering** (documented, but a surprise when you
   print it): the compact face fires ALL register callbacks in index
   order and only then the spill wave, so the spill of v1 (index 1)
   arrives LAST — the plain twin fires it INLINE at position 2. Both
   faces answered identical locations, {used=3, spilled=1}.
7. (Self-inflicted, TUI-side, recorded for honesty): my first line
   builder counted ANSI SGR bytes toward the 80-column budget, so frames
   came out 71/22/50 visible chars wide; fixed by separating `esc()`
   (bytes only) from `txt()` (bytes + visible width).

## API/doc friction, briefly

- GOOD: requires-clauses state the exact callback arity; `pair_t`
  returns; `dummy_lambda_t`; packed/unpacked `color_timeline` faces
  answered byte-identical tables (a nice free differential); the
  interference builder over a predicate is a lovely composition.
- GOOD: the sweep is *optimal* — my hand max-overlap (4) equaled
  color_count exactly, and every color class was pairwise disjoint by
  construction. The LIFO free list is the only determinism-critical
  detail and it is faithful to read.
- BAD: the name (`linear_scan`), the spilled-count semantics (surplus
  color count, not spilled-range count — latent here since both are 1,
  but see dishes.md for the general case), the kind+id collision (wall
  3), the un-documented live-range shape (wall 5).

## Scores (1-10)

- **Algorithms: 9** — optimal interval coloring with single-arena
  allocation discipline, an honest two-pass compaction, and a correct
  packed-keys fast path. Minus 1 for nothing here; the ceiling is the
  budget-split bluntness (no re-run after spill).
- **API design: 6** — clean kernel shapes, good requires-clauses; but
  the misnomer, the id-collision foot-gun, the deferred-wave ordering,
  and the anonymous live-range struct cost real debugging time.
- **Documentation: 5** — ALGO.md as a catalog is unusually honest
  (weaknesses stated, complexities derivable), but QUICKSTART's
  preamble is wrong in the graph seat, the live-range contract lives
  nowhere, and the sweep's deterministic tie order (needed for ANY
  hand-derivation discipline) must be extracted from source.

**Would I use it again?** Yes — for interval-shaped allocation
(registers, dishes/schedules, lanes) `color_timeline` +
`assign_locations_linear_scan_compact` are genuinely good and I trust
them more after this round; but I would wrap the callback myself into
(kind, id) pairs on day one, and I would keep ALGO.md open beside the
source, because the source is the only complete contract.
