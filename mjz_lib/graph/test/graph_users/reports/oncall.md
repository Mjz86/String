# UX report — usage scenario: hospital on-call roster (bipartite matching)

- **User persona**: competent C++20 developer, first-time user of `mjz::graph_ns`, building a night-roster tool (6 doctors × 8 nights, eligibility matrix).
- **Deliverable**: `graph_users/usage_oncall.hpp` (entry `run_oncall()`, hoisted to global scope for the TU; 17 pinned facts + my own brute-force oracle).
- **Build**: `g++ -std=c++2a -O0 -Wall -Wextra -I mjz_lib /tmp/ux_oncall_tu.cpp` — **zero warnings, exit 0, 17/17 [PASS]**.
- **Scenario result**: 5 of 8 nights staffed (hand-derived first: the four Mon–Wed doctors all fight over {S0,S1,S2}, so ≤3 of them + ≤2 of {D4,D5} ⇒ ≤5; 5 achievable). Both engines agree on 5 and on the identical roster {D0→S0, D1→S1, D2→S2, D4→S3, D5→S5}, leaving D3 Dan idle and S4/S6/S7 uncovered; my recursive-backtracking oracle independently confirms 5 ⇒ MAXIMUM; König cover = {D4 Erin, D5 Frank} + {S0,S1,S2}, size 5 = |matching|, touching all 15 eligibility pairs — exactly my hand derivation.

## How I found the faces (the actual discovery path)

1. **QUICKSTART.md first** (as instructed): 40 usable lines, but it only names `graph/csr.hpp`, `graph/scc.hpp`, `graph/toposort.hpp`, `graph/search.hpp`, `graph/alllib.hpp`. **No mention of `graph/opt/`, `opt_ns`, or any matching kernel.** Its one transferable gift was the callback rule ("kernels are callback-driven and the callbacks must be `noexcept`").
2. **Grepped ALGO.md** for `matching` → the index line, then `### opt/matching.hpp` at line 3142. The catalog entry names every kernel with **real line numbers into the header** (`calculate_maximum_bipartite_matching_events` -- line 141, `_kuhn_events` -- line 218, `calculate_bipartite_minimum_vertex_cover` -- line 268, plain faces -- lines 563/581) plus the result structs (`bipartite_matching_result_t`: `right_of_left` / `left_of_right`, none_v = free). Those anchors were the single most useful doc feature.
3. **The header's own doc banner** (matching.hpp lines 33–71) spells the input contract: "bipartite input : left_rows[l] lists right ids … right_count sizes the right space … the bipartite kernels take the relation as the two callbacks right_of_slot(+left_index, +slot_index) and slot_count(+left_index) … a slot answering none_v rides the junk rule … stream every newly paired (left, right) through on_augment". Reading that banner carefully was the whole "input contract" exercise — it is complete, but you must read every line of it.
4. **Tried the plain face first** (`calculate_maximum_bipartite_matching(elig_rows, 8)` — smallest signature), then the events face with my own `right_of_slot`/`slot_count` callbacks over the same matrix.

## Friction points (all of them)

1. **The first compile FAILED — inside the library, not my code.** `#include "graph/opt/matching.hpp"` alone does not compile:
   ```
   graph/opt/matching.hpp:116:15: error: 'none_v' was not declared in this scope
     116 |     if (l2 == none_v) {
   ```
   14 errors, all `none_v`. The header uses `none_v` (defined in `graph/opt/base.hpp` line 43) **without including the file that defines it**. Fix: `#include "graph/opt/base.hpp"` *before* matching.hpp. A header-only library whose standalone include is broken is the worst possible first impression; had I not known to grep for the constant's definition I'd have been stuck.
2. **The matching kernels are NOT in `mjz::graph_ns`** — they live in `mjz::graph_ns::opt_ns`. QUICKSTART's "whole preamble" (`using namespace mjz;` + `using namespace mjz::graph_ns;`) is therefore *not* the whole preamble: I needed a third `using namespace mjz::graph_ns::opt_ns;`, a fact I learned only from reading the header's `namespace` line, not from any doc.
3. **ALGO.md's honesty initially scared me off.** The catalog entry says of the Hopcroft-Karp face: "the banner's O(E sqrt(V)) is not enforced … a failing phase can enumerate layered-DAG paths". On first read I took that as a *correctness* risk; it is only a complexity concern, and the entry also says Kuhn is "kept deliberately as the fuzzer's cross-check" — which is exactly why the task's "both faces must agree" test works. A newcomer has to parse that distinction unaided.
4. **`on_augment` event semantics are only in the code.** "Stream every newly paired (left, right) as the augmenting paths land" does not tell you the count can *exceed* the matching size when a long trail re-pairs several pairs at once. I had to read the walk (lines 119–123) to learn the event stream is a re-pair trace, not a 1:1 roster feed. (On my instance it happened to be exactly 5 — all fresh pairs.)
5. **The König cover's output packing is documented only in the body** (lines 291–296): one `std::vector<char>` of size nl + right_count, doctors first, nights after, 1 = in the cover. I read the code before trusting `cover[d]` vs `cover[nl + s]`; ALGO.md's entry describes the algorithm, not the return layout.
6. Minor: the requires-clause dialect (`{ right_of_slot(+left_index, +slot_index) } noexcept -> std::same_as<uintlen_t>`) is slow to read (unary `+` idiom, parameter names as contract), though I got my callback signatures right on the first try; `slot` vocabulary ("left row l's slots list right ids") needs one re-read before "right_of_slot" clicks.

## What was pleasant

- **Zero warnings under `-Wall -Wextra`** (library headers included), fast compile (~3 s), header-only, no real `main()` needed.
- **Both engines agreed with my hand-derived 5 on the very first successful run**, and the roster, the idle doctor, the uncovered nights, and the *exact cover composition* matched my pencil derivation. Deterministic answers make exact-fact self-verification safe.
- **The plain faces bind my `std::vector<std::vector<uintlen_t>>` rows directly** — zero adapter code for the whole roster.
- **`bipartite_matching_result_t` is the roster**: `right_of_left` is the doctor→night assignment, `left_of_right` the night→doctor inverse, both needed for a roster anyway, and the `none_v = free` convention reads naturally as "idle / uncovered".
- **The banner's junk-slot rule is exactly true as written**: appending a `none_v` slot to a row changed nothing (pinned fact).
- Nice surprise: `calculate_bipartite_minimum_vertex_cover` *deduced* `version_v` from the matching argument — I had braced to spell `<version_t{}>` everywhere.
- The events face over my own callbacks reproduced the plain face bit-for-bit — a clean "same kernel, two faces" story.

## Dead ends

- **QUICKSTART as a cold-start path to matching: none.** No mention of `opt/` or `opt_ns`; only grep of the 4,500-line ALGO.md finds the family. A newcomer scanning `LS graph/` would see `opt/matching.hpp` by filename luck, then still hit the broken self-include (friction #1).
- Considered `calculate_maximum_matching` (Edmonds blossoms) for the roster; rejected it — the banner demands a *symmetric* CSR (both endpoint rows), i.e. a general-graph input my bipartite roster isn't. ALGO.md's entry made the split clean.
- The Dilworth path-cover face is unrelated to shift assignment; the catalog entry's "split graph (tails × heads)" phrasing is enough to rule it out without reading code.

## Verdict

After the first 20 minutes I was productive and never looked back: every pinned fact — including the König composition — matched my hand derivation on the first run, and the two-engine agreement plus my own backtracking oracle made the answer trustworthy without any library-faith. The cost of entry is real and *entirely front-loaded*: a broken standalone include (`matching.hpp` needs `opt/base.hpp` first — a genuine library bug), a third using-directive the docs never mention (`opt_ns`), event semantics readable only from the code, and a manual that is thorough but example-free. Would I use it again? Yes — the kernels are correct, deterministic, warning-clean, and the rows/callbacks input contract is genuinely nice once decoded — but I would first fix the missing include, put `opt_ns` in QUICKSTART's preamble note, and add one 15-line worked example per ALGO.md family; until then, every new user pays the same ~25-minute tax I did.

*Time-to-first-compiling-line: ~28 minutes — ~20 min reading (QUICKSTART, ALGO.md's matching entry, the header banner), first compile attempt at ~min 25 (failed on the library's missing `none_v` include, not my code), first compiling line at ~min 28 after grepping where `none_v` lives and adding `graph/opt/base.hpp`.*
