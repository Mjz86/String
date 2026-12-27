# UX usage — stockroom: honest first-time-user report

**Who**: competent C++20 dev, using `mjz::graph_ns` for the FIRST time.
**Task**: a warehouse of 8 stock lines (vars) and 6 pick stations (sites);
some stations' outputs become stock lines consumed by other stations; the
live order desk is the root. Which stations are actually LIVE (reachable
from the roots through the def/use bipartite graph)? Kernel:
`calculate_live_sites(def_of_var, args_of_site, roots)`. Hand-derive
FIRST with my own BFS over my own bipartite table (that walk is the
oracle), pin the live set {ORDER, PACK, LABEL} and the dead set {VICTIM,
STALE, ORPHAN}, including one station live only THROUGH another (LABEL
via PACK), one whose feeder is itself dead (VICTIM via STALE), and one
isolated station (ORPHAN).
**Deliverable**: `../usage_stockroom.hpp`, entry `run_stockroom()`
(returns failure count; 0 = all pins verified).

**Build**: g++ (Debian 14.2.0-19) 14.2, `-std=c++2a -O1 -Wall -Wextra
-I …/mjz_lib`, TU = `#include "graph/test/graph_users/usage_stockroom.hpp"`
+ trivial main. **Zero warnings** (build log: 0 bytes). Compile ~2.2 s.
Runs, exit 0, **14/14 facts [PASS]**, deterministic across repeated runs
(byte-identical output, verified with diff).

## The pinned facts (all PASS on the gate run)

| id | fact | status |
|---|---|---|
| T0 | tables hold: 8 stock lines, 6 stations, 1 root | PASS |
| T1 | my own BFS marks exactly ORDER -> PACK -> LABEL (external none_v lines never queue a site) | PASS |
| T2 | oracle mask: live = {ORDER, PACK, LABEL}, dead = {VICTIM, STALE, ORPHAN} | PASS |
| L0 | library mask covers exactly the 6 sites (n_sites entries) | PASS |
| L1 | library live set == {sites 0,1,2}: the pinned live/dead split | PASS |
| L2 | library mask == my independent BFS mask, entry for entry | PASS |
| S1 | transitivity: LABEL live though no root consumes v1 — live only THROUGH PACK, two hops upstream | PASS |
| S2 | reverse face: STALE is FED by the LIVE label line v1 yet stays dead — liveness flows consumer -> producer only | PASS |
| S3 | THE SUBTLETY: VICTIM's feeder is STALE (dead); every material-flow path from the live world into VICTIM runs through that dead station; reachability says DEAD | PASS |
| S4 | VICTIM's own output v5 consumed by NOBODY — the no-live-consumer rule | PASS |
| S5 | ORPHAN isolated (external tag in, unused v4 out): dead | PASS |
| S6 | dead stock motion is exactly 3 stations (3 live / 3 dead) | PASS |
| J1 | junk replay (dup args, junk var id, junk root id, reordered rows) answers the IDENTICAL mask | PASS |
| J2 | my oracle agrees with the library on the junk tables too | PASS |

The brief asked the classic mark-sweep question for the transitively
dead station: "is it live or dead?" Hand-derivation BEFORE any library
call: the upstream walk from the roots pops ORDER -> PACK -> LABEL and
drains; STALE is never popped (no live site consumes its v6 — its only
consumer is the dead VICTIM), so VICTIM is never marked, and VICTIM's
own output v5 has no consumer at all. Reachability says **DEAD**, even
though VICTIM is material-flow-connected to the live world (the path
ORDER -> ... -> LABEL -v1-> STALE -v6-> VICTIM exists) — but only
THROUGH the dead station STALE. Fed-by-dead does not make you live, and
(bonus face, S2) even fed-by-LIVE does not make STALE live. Both pinned;
the library agreed with my hand walk on every entry.

## What I tried first, and how I found the faces

1. **QUICKSTART.md first** (as instructed). The preamble
   (`using namespace mjz; using namespace mjz::graph_ns;`), the
   rows-of-targets CSR builder, the callback-noexcept warning. Note: the
   callback warning turned out to be irrelevant here — this kernel takes
   no callback at all, and no CSR builder either: plain `vector` tables
   in, a char mask out.
2. **Grepped ALGO.md** for `### opt/mark.hpp`: the catalog entry gave the
   exact name and shape — `calculate_live_sites<version_v>(def_of_var,
   args_of_site, roots)` — plus complexity O(n_sites + Σ|args| + |roots|),
   "junk/none_v args and defs skipped per contract", and
   "order-independence ... the fixpoint a pure function of the tables".
   Dense (reviewer's catalog, not a manual) but it pointed at exactly the
   right facts.
3. **Read `graph/opt/mark.hpp` itself** (79 lines). The banner comment is
   the real manual: `def_of_var[v]` = the site defining v (none_v when
   none); `args_of_site[s]` = vars site s reads (any order, duplicates
   and out-of-range tolerated); roots = observable sites; "a site is
   live iff it is a root or transitively feeds one"; the mask is the
   ever-marked site set. From this one banner I hand-derived everything
   before calling anything.
4. **Read the mailroute sibling** (`usage_mailroute.hpp` + its report)
   for the file shape: banner with trail notes, namespace, `pin` lambda
   printf idiom, the unqualified using-lift at the bottom, no main().
5. **Hand-derived the walk on paper** (mark ORDER; v0's definer PACK;
   v1's definer LABEL; v2/v3 external none_v -> skip; queue drains ->
   LIVE = {0,1,2}), then wrote a /tmp probe with the QUICKSTART preamble
   verbatim. It failed with three real errors (recorded below, in
   chronological order); fixing them (one `using namespace
   mjz::graph_ns::opt_ns;` + a named `std::vector` for roots instead of
   a braced list) produced the first compiling line — and the mask
   `[1 1 1 0 0 0]` matched my hand walk exactly, first try. Then I wrote
   the deliverable, and the gate compiled clean on the first attempt.

## Time-to-first-compiling-line

**~13 minutes of reading before typing** (QUICKSTART 2 min, ALGO.md
grep + section 3 min, mark.hpp 3 min, mailroute shape 5 min), then a
44-second three-error probe cycle (two compiles failing, one clean).
The first compiling line printed the exact mask I had hand-derived —
paid in reading time, not compile-error cycles. Total session to a
passing gate: ~20 min; with this report: ~40 min.

## Smooth parts

- **Plain tables in, mask out**: `calculate_live_sites(defs, args, roots)`
  with `std::vector<uintlen_t>` / `std::vector<std::vector<uintlen_t>>` —
  no CSR builder, no callback, no concept vocabulary to satisfy. The
  simplest entry point I saw anywhere in the library.
- **The header banner is a complete contract.** def/use/none_v/roots,
  junk tolerance, order-independence, ever-marked semantics — everything
  I needed to hand-derive the answer BEFORE the first call, and every
  derived fact held.
- **My independent BFS (a different spelling of the same fixpoint)
  matched the library entry-for-entry**, including on the junk replay —
  the strongest confidence signal a black-box user can get.
- **Junk tolerance is real, not just claimed**: duplicated args, a junk
  var id (9999), a junk root id (9999), reordered rows — byte-identical
  mask. I pinned that as a fact, and it passed.
- **Deterministic**: two runs, `diff` says byte-identical; the gate
  compiled with ZERO warnings on `-Wall -Wextra` first try.

## Confusing parts (chronological, with exact errors)

- **The QUICKSTART preamble does not reach this family — and the
  quickstart calls itself "the whole preamble".** I wrote the probe with
  exactly the documented `using namespace mjz; using namespace
  mjz::graph_ns;` and got TWO real errors, because both the kernel and
  the `none_v` sentinel (which the kernel's own contract tells you to
  use) live in `mjz::graph_ns::opt_ns`:
  ```
  error: 'none_v' was not declared in this scope; did you mean
  'mjz::graph_ns::opt_ns::none_v'?
  error: 'calculate_live_sites' was not declared in this scope; did you
  mean 'mjz::graph_ns::opt_ns::calculate_live_sites'?
  ```
  QUICKSTART mentions `opt_ns` only for "the combinatorics family (mst /
  flow / matching / euler / biconnect / cut...)" — nothing signals that
  mark.hpp (a liveness kernel, not combinatorics) rides the same extra
  namespace until the compiler says so.
- **A noisy candidate cascade from the none_v failure.** The undeclared
  `none_v` inside my `vector` initializer produced ~40 lines of
  ```
  error: no matching function for call to
  'std::vector<long unsigned int>::vector(<brace-enclosed initializer
  list>)' ... candidate expects 2 arguments, 8 provided ...
  ```
  before the real "not declared" diagnosis registered. Intimidating for
  a newcomer; entirely a knock-on of the namespace gap.
- **Braced roots cannot deduce.** After fixing the namespace I still
  passed `{0}` for roots; the kernel takes `const auto &` per argument
  and g++ refuses to deduce from a braced list:
  ```
  error: no matching function for call to 'calculate_live_sites(const
  std::vector<long unsigned int>&, const std::vector<std::vector<long
  unsigned int> >&, <brace-enclosed initializer list>)'
  note: couldn't deduce template parameter 'auto:136'
  ```
  Nothing user-facing warns that roots must be a NAMED range; the fix
  (`std::vector<uintlen_t> roots{0};`) is trivial once you know.
- **ALGO.md's section for this family is insider jargon**: "the s65
  hang", "the g8b_flow harness", "dce byte-identity", "the
  dedup_worklist's own ring discipline". As a manual it is nearly
  useless; as a catalog of complexity/contracts it is fine. Also a
  small drift: it cites the kernel at "line 44" while the file has it at
  line 46.
- **`noexcept` on an allocating kernel.** `calculate_live_sites` is
  declared `noexcept` but builds a `std::vector<char>` and an internal
  worklist — a `bad_alloc` in there would `std::terminate` instead of
  throwing. Fine as the family's invariant style, surprising to a caller
  who expects to catch allocation failure.
- **The mask is `std::vector<char>`, values nonzero-on-live.** In
  practice entries are 0/1, but only the banner's "ever-marked set"
  wording says nonzero is the contract — I pinned nonzero-ness, not
  `== 1`, to stay contract-faithful.
- **`version_v` machinery is never explained user-facing.** I ignored
  the default template argument entirely and it worked; a one-liner in
  QUICKSTART ("the version_v param is a default you can ignore") would
  remove the mystery.

## Honest verdict — would I use this library again?

Yes, for exactly this class of problem — any "which of these are
reachable through a def/use bipartite table" question (dead-code
elimination, dead stock motion, live files in a build graph) maps
directly onto one three-table call with zero ceremony. The contracts
were precise enough that my hand walk predicted the library's answer on
every entry, including the designed trap cases (the transitively dead
station, the live-fed-but-dead station, the junk replay). Zero warnings,
deterministic, 14/14 pinned facts on the first gate run.

The cost of entry is again documentation, not capability: the
QUICKSTART's "whole preamble" claim is wrong for every `opt/` family
(kernel AND sentinel), the ALGO.md section is written for a reviewer
not a newcomer, and the one real manual is the header's own banner —
which, to its credit, is complete. Budget "read the one header end to
end" (10 min here; it is only 79 lines) before the first line of user
code; having done that, I would happily reach for this kernel again.

Score: **algorithms 9/10, API surface 8/10, docs/onboarding 4/10.**
