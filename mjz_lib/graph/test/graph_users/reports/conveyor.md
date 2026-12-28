TASK ID: conveyor (the opt-family round, opt/apply.hpp seat)

# First-time-user report: a bottling-belt re-index on the row-shift spine of graph/opt/apply.hpp

## The task I was given

Act as a first-time user of this header-only C++20 graph library with no
prior context. Build "conveyor": a 3-lane bottling belt (8 items with slot
spans over a flat 0..29 slot space) whose lane closure plan removes a 2-slot
segment at slot 18 and opens a 5-slot bypass; hand-derive every item's new
span, the vacated holes, and what happens past the old belt end BEFORE
calling the kernel, pin every derived fact at runtime (including the
shift-by-zero plan and the inverse-plan question), exit 0 iff all pins pass
— and render the walk as a deterministic 24x80 TUI animation. Two files
only: `usage_conveyor.hpp` + this report.

## What I read, in order

1. `graph/test/QUICKSTART.md` — the three-line preamble (this seat is the
   opt family, so all three lines are legal here), the callback rule, and
   the note that `none_v` lives in `graph/opt/base.hpp`.
2. `graph/test/ALGO.md` — grepped `### opt/apply.hpp`. It names the two
   faces (`calculate_apply_plan`, `calculate_row_shifts` + its versioned
   twin) and its "weaknesses" column already flagged the exact traps I was
   told to mind: "half an algorithm — when removed > added, delta is
   silently 0 and the comment delegates the negative shift to the client;
   a row straddling `at` ... is passed through unshifted and corrupts the
   client's table with no diagnostic."
3. `graph/opt/apply.hpp` (179 lines) — read in full, twice. The banner
   prose is the real contract: rows below `at` untouched, at-or-above shift
   by (added - removed), GROWTH-ONLY clamp, the client guarantees no row
   straddles the edit site, "the client's own row (the edit site) is its
   own business". There is no row-end concept anywhere.

## The ambiguity caution (probed first, as instructed)

The task brief warned that `calculate_row_shifts` has a versioned twin
facing an unversioned abbreviated twin, so a BARE call "may be ambiguous",
and told me to spell `calculate_row_shifts<mjz::version_t{}>(...)` if I hit
it. I probed both spellings in a scratch TU BEFORE writing the header:

- bare `calculate_row_shifts(rows, 18, 2, 5)` — compiled clean.
- explicit `calculate_row_shifts<version_t{}>(rows, 18, 2, 5)` — compiled
  clean, identical output.
- fully qualified `mjz::graph_ns::opt_ns::calculate_row_shifts(...)` — clean.
- All three under gcc-14.2 AND clang-19.1.7, zero warnings.

The promised ambiguity did NOT materialize. Reading the declarations makes
it clear why: the versioned twin's `version_v` appears in no parameter type
and has no default, so a bare call drops it from the candidate set (it
cannot deduce), and an explicit `<version_t{}>` deduces the unversioned
twin's first `auto` parameter just fine but the versioned twin is the
better/exact match — no clash either way. The caution describes what WOULD
happen if the versioned twin gained a default. My header uses the bare
spelling everywhere and the explicit-version spelling once, pinning that
both twins answer identically (facts 48..56).

## Walls and surprises (exact behavior, since none of them printed an error)

1. **The growth-only clamp silently no-ops a shrink.** The inverse of my
   growth plan (+3) needs a -3 shift; the mirror plan `(at=18, rm=5,
   add=2)` returns the table UNCHANGED — not the original layout, the
   SHIFTED one. No error, no warning, no bool in the return type: the only
   trace is a source comment ("growth only: a shrink is a negative shift
   the client applies itself"). The inverse-plan round trip therefore
   CANNOT be stated through the kernel at all; I pinned the clamp (facts
   58..66) and completed the round trip with the documented client half
   (apply -3 myself; facts 67..69). This is the single biggest first-timer
   surprise of the seat: the function is named like a shift calculator but
   computes only half of the shift algebra.
2. **No belt-end / row-end concept.** Item H [25,30) shifted to [28,33)
   runs past my old belt end (30) and the kernel happily returns it — pure
   span arithmetic, exactly as the (absent) contract implies. The task
   asked "the items that fall off the row end (if the kernel defines
   that)": it does not define it. Pinned verbatim (fact 75).
3. **The no-straddle guarantee is prose-only.** A row with `b < at <= e`
   would be passed through unshifted, silently corrupting my table. I
   designed the belt so the one-slot gap at 17 sits strictly below the edit
   (E ends at 17 < 18; F starts at 18 == at) and pinned the guarantee as a
   fact (76). Nothing in the API checks it for you.
4. **`rows` is `const auto&` with `.first/.second` access.** std::pair works
   (and the return type is `std::vector<std::pair<uintlen_t,uintlen_t>>`,
   which makes == comparison easy), but std::array would NOT (no .first).
   Contract-by-source-reading, not by concept: no concept here at all,
   unlike the search family's requires-clauses.
5. **`at == 0` and `at == huge` boundary semantics had to be derived from
   the comparison direction.** The code branches on `b < at` (below),
   meaning a row STARTING exactly at `at` shifts (at-or-above), and
   `at=0` shifts everything. I pinned both (facts 30..38, 39..47). The
   banner says "rows below `at` keep their coordinates; rows above shift"
   — the banner's prose and the code's `b < at` boundary disagree by one
   row (the row AT the site); the code is the truth, and the task brief's
   "read the contract" instruction was the right call.

## What went smoothly

- The kernel is pure, allocation-light (one reserve + one pass), fully
  deterministic, and the output table maps 1:1 to input rows — the
  element-wise pins were trivial to write.
- `version_t{}` is easy to spell; the versioned twin being a pure forward
  meant both spellings agreeing was checkable in one line.
- The shift-by-zero plan `(18,5,5)` being an exact identity (facts 12..20)
  and the empty-table edge case (fact 57) both behaved as expected.

## Scores

- algorithms: 6/10 — what is there is correct and linear, but it is "half
  an algorithm" by the catalog's own admission: no shrink arm, no inverse
  face, no straddle detection. As a shift calculator it is the growth half
  of the story only.
- API design: 6/10 — plain `auto` parameters instead of the family's
  concepts, a `std::pair`-of-unnamed-pairs table, the (from,slot) rekey
  identity deviation next door in `calculate_apply_plan` (why I stayed on
  the row-shift face), and the silent clamp.
- documentation: 7/10 — the in-file banner is unusually good prose (the
  theory section actually explains the surgery), and ALGO.md's weaknesses
  column predicted every trap above; but the clamp and the straddle ban
  live in comments/catalog text, not in the type system or return values.

## Verdict

Would use again: YES, WITH A NOTE. I would happily ride this spine again
for growth edits — it is tiny, pure, and did exactly what its banner says —
but I would write the shrink/inverse half myself and add my own straddle
assert, and I would tell every new teammate the one sentence the source
comment already knows: a shrink clamps to zero, silently.

## Facts ledger

76 facts derived before any kernel call; 76 passed; 0 failed; exit 0 under
gcc-14.2 and clang-19.1.7, both with `-Wall -Wextra -Wshadow -Wuninitialized
-Wsign-conversion` and zero warnings. TUI: 10 distinct frames, 24 lines x 80
visible columns, pure in `frame`, PASS badge on frame 9.
