# UX report — exam-week scheduling (coloring) on the mjz graph library (first-time user)

**Deliverable:** `graph/test/graph_users/usage_exams.hpp` (337 lines, entry
`run_exams()`, returns 0 iff all 16 self-checks pass).
**Build (the gate, verbatim):**
`g++ -std=c++2a -O0 -Wall -Wextra -I mjz_lib /tmp/ux_exams_tu.cpp -o /tmp/ux_exams`
→ clean, **0 warnings** (0 bytes of compiler output), ~3.2 s, header-only,
nothing to link. Run: **exit 0, all 16 facts PASS**, output identical on
re-run (deterministic).

**The scenario as built.** (a) 8 courses / 6 students; conflicts derived
from shared enrolment (Ada {ALG,BIO,CHE}, Bo {CHE,DRA}, Cy {DRA,ECO,FRE},
Dee {ALG,GEO}, Eve {BIO,FRE}, Fay {GEO,HIS}) → 10 conflict edges, 20 CSR
slots. Greedy first-fit → **3 slots**, exactly the hand-found max-clique
lower bound ({ALG,BIO,CHE} — Ada's three pairwise-conflicting courses; no
4-clique exists), so greedy is provably optimal here. (b) 6 exams on one
day, [start,end) hours after 8:00: CALC [0,4), PHYS [2,5), CS [1,3),
BIO [4,8), CHEM [2,6), STAT [5,7) → 10 overlapping pairs (hand-listed),
max overlap 4 (attained on [2,3)). `color_timeline` → **4 rooms** = the max
overlap, rooms {0,2,1,0,3,2} matching my hand-traced sweep exactly
(half-open semantics: BIO reuses CALC's room at 12:00, STAT reuses PHYS'
at 13:00). Every hand value was traced in comments *before* running, and
brute-force oracles (my own first-fit over two orders, pairwise overlap
checks, a max-overlap sweep) re-verified the library. I also rode three
bonus faces: `color_chordal_graph` (hand-traced the MCS order
{0,1,2,3,5,4,6,7} from the source — matched; my graph is *not* chordal, the
4-cycle BIO-CHE-DRA-FRE has no chord, and the face happily still returned
the optimal 3 with no chordality check), the mirror builder
`make_basic_undirect_forest_from_directed` (one direction per conflict →
same 20 slots, same colors), and `assign_locations_linear_scan` with 3 main
halls (returns {3 halls, 1 overflow}, CHEM → overflow room 0).

---

## How I found the faces (the discovery path)

1. **QUICKSTART.md first** (72 lines, accurate): include-what-you-need or
   `graph/alllib.hpp`, the two-namespace preamble, and — crucially — the
   three warnings (noexcept callbacks, don't iterate `.range()` of a
   temporary, builders copy rows verbatim). It demos build/SCC/toposort
   but **not coloring**; it ends by pointing at `test/ALGO.md` as "the
   manual — grep it".
2. **Grepped ALGO.md** for the coloring section header (`### color.hpp`)
   → 5 entries: `color_graph_greedy_by_order` (line 37), `color_graph_greedy`
   (72, "iota-order face"), `color_timeline` (81, "colors = max overlap",
   "empty timelines get none_v"), `color_chordal_graph` (155, "MCS + greedy,
   no chordality check"), `assign_locations_linear_scan` (162). Return
   shapes ("colors + count") came from these entries.
3. **Read `graph/color.hpp` itself** (201 lines — the whole family in one
   read). Signatures + requires-clauses are unambiguous; the greedy
   kernel's shift/tag bit-encoding has zero comments, so I decided to
   trust it only via an oracle (good call, see below).
4. **The timeline input type** (`usable_type_range_c<basic_index_range_t,
   version_v>`) sent me to `graph/base.hpp` (concept = random-access +
   sized + convertible-to) and then to `versions.hpp` for
   `basic_index_range_t` itself — `{i, n}` = **start + length**, with
   helpers `from_iota_bounds` / `from_the_iota_bounds`.
5. **Existing usages as examples** — grepping the repo for
   `color_timeline(` found the fuzzer round
   `test/graph_fuzz/color/s44_coloring_round.hpp` (input shapes: rows as
   `vector<vector<uintlen_t>>` with **both directions pushed**, timelines
   as `vector<basic_index_range_t<v>>` designated-init `{.i, .n}`) and
   `test/graph_fuzz/regalloc/s10a_live_range_scan.hpp` (live ranges as
   `array<uintlen_t,3>`, the 5-arg noexcept callback). These two files
   were worth more than any prose doc.

## Friction points (all of them, honestly)

1. **The interval type is a silent-wrong-answer trap.**
   `basic_index_range_t` is `{i, n}` (start, **length**), not (start, end).
   Feed it `{start, end}` pairs and it compiles and quietly colors the
   wrong intervals. The header's only comment about timelines is
   `// empty timelines get colored with  uintlen_t(-1)`; I had to read
   `versions.hpp` to learn `ending() = i + n`. (`from_iota_bounds(i, j)`
   exists but is undiscoverable unless you read that struct.)
2. **`basic_index_range_t` has no default template argument** and lives in
   the root namespace. My first spelling `g::basic_index_range_t` died
   with
   `error: 'basic_index_range_t' is not a member of 'g'; did you mean 'usable_index_range_c'?`
   and `basic_index_range_t<>` with
   `error: wrong number of template arguments (0, should be 1)`.
   The QUICKSTART says scalars are re-exported into `mjz::graph_ns` — this
   *input* type is not; you must write `mjz::basic_index_range_t<
   mjz::version_t{}>`.
3. **Undirectedness is a caller-only contract.** `color_graph_greedy` just
   iterates each node's row; if you list a conflict once, the other
   endpoint never sees it and you get a plausible, *wrong* coloring with
   no diagnostic. Nothing in color.hpp or the ALGO.md coloring entries
   says "provide both directions"; I learned it from the s44 fuzzer and
   the mirror-builder entry. This is the sharpest edge for a newcomer.
4. **`assign_locations_linear_scan` is a misnomer** (ALGO.md admits it:
   "NAME IS WRONG — this is interval coloring with a threshold split, not
   Poletto linear scan"). Usable for "halls + overflow rooms", but its
   contract exists only as the requires-clause
   (`on_assignment(+reg_count, +spill_count, +source_index, true,
   +location_index)`, must be `noexcept`), and spill ids restart at 0 —
   they collide with hall ids unless you respect the bool flag (my oracle
   compares (flag, index) pairs, which ALGO.md's weakness note says is
   required).
5. **Docs are a grep-only review ledger.** ALGO.md's coloring entries mix
   the contract with complexity analysis and style verdicts ("the canon's
   allocation optimization done right"); no face has a 3-line usage
   snippet. For coloring specifically, QUICKSTART has zero examples, so a
   first-timer's fastest path is reading the fuzzer files — which is not
   something QUICKSTART advertises.
6. **The greedy kernel is un-commented bit-craft.** `graph_color[j] >> 1`,
   the tag bit, `(x|1)==uintlen_t(-1)` — zero comments in the header.
   I could not *read* my way to confidence; my independent first-fit
   oracle over two different orders (plus the s44 round's reference
   first-fit, which I mirrored) is what earned the trust. All matched, so
   the trick is correct — it's just undocumented.
7. **`version_t` is opaque but load-bearing.** Timeline calls work without
   it (`color_timeline(tls)`), but the packed mode needs
   `color_timeline<mjz::version_t{}, true>(...)` — you must know to pass
   the default version first because `packed_keys` is the second template
   parameter. Discovered from the fuzzer, not from docs.
8. **My own bug, not the library's:** my first scratch run spammed
   `-Wmisleading-indentation` warnings because I crammed a second
   statement after a one-line `for` loop. Fixing my formatting, not the
   library, got the build to 0 warnings.

## What was pleasant

- **The coloring family is small and complete for scheduling**: greedy by
  order, an optimal interval colorer, a chordal composition, and a
  threshold-split assigner — all in 201 readable lines, all returning
  `pair_t` that binds cleanly with structured bindings.
- **`color_timeline` is genuinely optimal and honest about it**: rooms ==
  max overlap exactly as ALGO.md promised; empty timelines report -1; the
  packed-keys mode is a free constant-factor win that answered
  byte-identically.
- **Every single hand trace matched on the first full run** — iota greedy
  colors {0,1,2,0,1,2,1,0}, custom-order colors {1,0,2,0,2,1,0,1}, the
  MCS order {0,1,2,3,5,4,6,7} (traced through bucket lists by hand), the
  sweep LIFO room assignment {0,2,1,0,3,2}, the {3 halls, 1 overflow}
  split. Deterministic, tie-breaks and all.
- **`requires`-clauses as the manual**: the 5-arg noexcept callback for
  the linear-scan face was writable without any prose; the compiler
  pointed exactly at the arity/noexcept requirements.
- **Zero warnings with `-Wall -Wextra`, ~3 s full builds**, no link step,
  no config. The QUICKSTART preamble worked exactly as printed (my probe
  — a triangle + 3 intervals — compiled on the first attempt ~2.2 s and
  printed correct answers immediately).
- **Sanity faces**: `is_graph()`/`node_count()`/`edge_count()` made the
  "did I build what I think I built?" check one line; the mirror builder
  `make_basic_undirect_forest_from_directed` is the library's own answer
  to the both-directions trap (I verified it produces the same coloring).

## Verdict

Yes — for exam/schedule/interval-flavored graph work I would use this
library again without hesitation: the coloring faces are small, fast
(3 s builds, sub-millisecond runs), deterministic, and matched every
hand-derived expectation including exact tie-breaking, which is the
strongest correctness signal a first-time user can get. The price of
admission is reading `color.hpp` plus one fuzzer example before trusting
anything, because the real contracts (both-directions rows, the `{i, n}`
interval encoding, the no-default `version_t` template parameter) live in
code and fuzz files rather than in any tutorial. My honest recommendation
to the author: a 20-line coloring snippet in QUICKSTART (rows with both
directions, a `{.i, .n}` timeline vector, the three gotchas above) would
remove nearly all the friction I hit. As it stands, bookmark `csr.hpp`,
`color.hpp`, and `s44_coloring_round.hpp`, and the library earns its keep.
