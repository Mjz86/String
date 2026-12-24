# UX usage — rankday: honest first-time-user report

**Who**: competent C++20 dev, using `mjz::graph_ns` for the FIRST time.
**Task**: the photo desk — 7 photos, 10 pairwise editor votes ("photo A
before photo B"), two deadlocked trios of votes (two edge-disjoint
3-cycles). Find the MINIMUM FEEDBACK ARC SET: the fewest votes to
discount so the surviving preference graph is a consistent (acyclic)
ranking. Hand-derive first (including the exact Held-Karp certificate
replay), verify with my own oracles (naive Kahn peeling, naive BFS
reachability, exhaustive 1024-mask brute force), pin every fact.
**Deliverable**: `../usage_rankday.hpp`, entry `run_rankday()`
(returns failure count; 0 = all pins verified).

**Build**: g++ (Debian 14.2.0-19) 14.2.0, `-std=c++2a -O1 -Wall -Wextra
-I …/mjz_lib`, TU = `#include "graph/test/graph_users/usage_rankday.hpp"`
+ trivial main. **Zero warnings** (build log: 0 bytes). Compile ~3.7 s.
Runs, exit 0, **18/18 facts [PASS]**, byte-identical across two runs.

## The pinned facts (all PASS on the gate run)

| section | fact | status |
|---|---|---|
| desk | build 7 photos / 10 votes, `is_graph()`; my vote table == the CSR arc list (own `get_edge_from/get_edge_to` scan, all 10 ids) | PASS |
| desk | no single-vote discount helps: all 10 single removals leave a cycle (own Kahn peeling) | PASS |
| desk | my brute force over all 1024 masks: minimum FAS is exactly 2 votes, exactly 9 two-vote solutions, `{2,4}` among them | PASS |
| kernel | discounted votes == hand trace `[2,4]` (INPUT arc ids, ascending) — portrait>street, dusk>macro | PASS |
| kernel | total weight == 2 (one vote per trio, weight 1 each) | PASS |
| kernel | surviving ranking == hand-held-karp replay `[2,4,5,6,0,1,3]` (street > macro > night > crowd > dawn > portrait > dusk) | PASS |
| kernel | the 8 survivors peel to a DAG (own peeling, on the kernel's own answer); certificate order is a true topo order (all survivors forward); both discounted votes backward | PASS |
| kernel | `on_remove` stream == `removed_arcs`, same ascending order (events face) | PASS |
| kernel | range face (weights = ten 1s) agrees: same removed set, weight, order | PASS |
| kernel | the two discounts hit exactly one vote of each trio (own table lookup) | PASS |
| bonus TR | survivor rebuild: 8 votes, `is_graph()`, acyclic by my own peeling (the TR contract) | PASS |
| bonus TR | TR keeps exactly `[0,1,2,3,4,5]` of the survivor ids == the hand sweep; the two dropped ids are crowd>portrait and crowd>dusk (own endpoint read); `on_keep` stream == `keep_edges` | PASS |
| bonus TR | reduction loses no information: all 49 pairs, my own BFS reach on the 6 kept votes == on all 8 survivors | PASS |

## What I tried first, and how I found the faces

1. **QUICKSTART.md first** (as instructed). This time it *does* name the
   one-deeper namespace for the combinatorics families (`opt_ns`) — the
   exact gap the mailroute report complained about — so the preamble
   trouble was pre-warned (I still reproduced the error for the record,
   see Confusing parts).
2. **Grepped ALGO.md** for `### opt/rmas.hpp`: the catalog entry gave the
   result-struct contract ("removed INPUT arc ids (ascending) +
   survivors' topo order + total weight"), the exact-exponential honesty
   ("exponential on purpose"), the weight-face convention (unsigned,
   per INPUT arc id), and the events/range/plain face split.
3. **Read `graph/opt/rmas.hpp` itself** (~1310 lines; I read the banner
   + the exact kernel body + the TR kernel + the range faces). The top
   banner is the real manual: the minimum-removal-equals-least-backward-
   weight argument, the self-loop rule, the INPUT-arc-id discipline.
4. **Read the sibling example** `usage_mailroute.hpp` for the file shape
   (banner with trail notes, `pin` lambda, no main, the unqualified
   using-lift at the bottom).
5. **Hand-derived everything BEFORE any library call**: the cycle census
   (exactly two edge-disjoint 3-cycles, why no cross-cycles exist), the
   minimality argument (≥2 votes, 9 two-vote solutions), then the full
   Held-Karp replay with the tie rule read from the DP loop (`v`
   ascending, strict `<` keeps the lowest vertex) — predicting removed
   `[2,4]`, order `[2,4,5,6,0,1,3]`, weight 2 — plus the bonus TR sweep
   prediction.
6. **Wrote a /tmp probe** (raw prints, all three calls: events face,
   range face, TR): it compiled FIRST TRY and matched every hand
   derivation exactly. Then I wrote the deliverable with my own oracles
   (peeling, BFS, 1024-mask brute force) around the pins.

## Time-to-first-compiling-line

**~30 minutes before the first compiling line**: QUICKSTART 2 min,
ALGO.md grep + section 4 min, rmas.hpp banner + kernel bodies 12 min,
mailroute shape 5 min, then the hand derivations (cycle census 10 min,
the 7-step Held-Karp replay 25 min — the longest single piece, see
Confusing parts) interleaved, probe written and compiled first try.
Total session to a passing gate + this report: ~105 min.

## Smooth parts

- **The exact kernel is exact and carries a certificate.** My full
  hand-replay (removed `[2,4]`, order `[2,4,5,6,0,1,3]`, weight 2)
  matched the library's output on the first run — the strongest
  black-box confidence signal there is, and exactly what ALGO.md's
  "verified: s83" promised.
- **The banner is a real manual.** The weight face is spelled out
  (weights arrive as `weight_of_edge(+edge_index)`, unsigned, `weight_t`
  deduced off the callback's return), self loops ride the answer
  outright, junk slots are skipped, kept/removed are INPUT arc ids
  ascending. I predicted the result shape before ever calling it.
- **`make_basic_forest(rows)` + `is_graph()` + `get_edge_from/to`** gave
  a free cross-check that my vote table and the CSR agree id-for-id
  (pinned R1) — cheap and reassuring.
- **Honest exact/NP-hard split.** The banner says plainly that the sweep
  is 2^V on purpose, points at the reducible special case and the
  2-approx min-equivalent sibling — a first-timer knows *which* tool to
  reach for and why. Rare and valuable.
- **Determinism**: byte-identical output across runs; row order + the
  tie rule fix everything.

## Confusing parts (chronological, with exact errors)

- **The `opt_ns` wall (pre-warned this time — still a wall).** I
  deliberately compiled with only the QUICKSTART preamble:
  ```
  error: 'calculate_minimum_feedback_arc_set_events' was not declared
  in this scope; did you mean
  'mjz::graph_ns::opt_ns::calculate_minimum_feedback_arc_set_events'?
  ```
  QUICKSTART now covers it (improvement since the mailroute round), but
  ALGO.md's `### opt/rmas.hpp` entry — the "manual" I was told to grep —
  never spells the namespace. Fix is one `using namespace
  mjz::graph_ns::opt_ns;`.
- **The `+edge_index` idiom reads like a typo.** The requires clause
  `{ weight_of_edge(+edge_index) } noexcept;` uses unary `+` to force a
  value (not a declaration) — cryptic until you squint. And the wall is
  real: a plain non-`noexcept` lambda dies with
  ```
  note: '(& weight_of_edge)->main()::<lambda(mjz::uintlen_t)>'
  '((+ edge_index))' is not 'noexcept'
  ```
  (constraints-not-satisfied, ~30 lines of substitution noise before
  that note). QUICKSTART's warning made it a non-event for me.
- **The exact-order tie rule is NOT in the banner.** The banner + ALGO
  let me predict the removed ids and the weight by hand; WHICH topo
  order rides home as the certificate required reading the DP loop's
  tie-break (`cost < best`, `v` ascending — lowest vertex wins ties).
  My 7-step hand replay stood or fell on that rule; it is the one load-
  bearing convention documented only in code. "Deterministic" is stated;
  what the determinism *is* is not.
- **The `asserts(n < 26)` size-class gate lives in the code.** The
  banner says 2^V honestly, but the actual cap on node count is a
  runtime assert I found by reading the kernel. With 30 photos I'd have
  learned it by detonation, not by doc.
- **TR's ids are per-graph, and I changed the graph.** The bonus runs TR
  on the REBUILT survivor CSR — its "INPUT arc ids" are the survivor's
  own row-major ids, not my original vote ids. My rows kept relative
  order so the mapping was stable, but a user who rebuilds rows in a
  different order gets silently renumbered ids back. Correct per the
  contract ("INPUT arc ids" of the graph passed in); trap for anyone
  holding ids across two graphs — I pinned the mapping by an endpoint
  read (T2).
- **`weight_of_edge` is re-invoked O(2^V · deg) times inside the DP**
  (ALGO.md's own weakness note, not in the banner). Harmless for my
  `return 1` lambda; an expensive or stateful weight callback would pay
  exponentially. A one-line banner warning would help.
- **Minor printf dance**: `uintlen_t` is `uint64_t`; I dodged `-Wformat`
  with `std::to_string` helpers (mailroute hit this one with `%u`).
  Not the library's fault.

No library file was touched; nothing in it misbehaved — every surprise
above is a docs/ergonomics gap, not a correctness one. Both my oracles
(peeling + 1024-mask brute force) and the kernel agreed everywhere.

## Honest verdict — would I use this library again?

Yes — for exactly this class of problem (small, exact combinatorics
with a certificate: ≤25-node FAS, transitive reduction, and friends).
The kernel matched my complete hand-derived Held-Karp replay on the
first run — removed ids, weight, AND the exact certificate order — and
my own brute force independently confirmed minimality. That level of
predictability is what I want from a library I can't audit line-by-line.

The cost of entry is again documentation-shaped: the one-deeper
namespace (better documented now, but still an error you hit once),
the tie rule that governs the exact certificate order (only in code),
the n<26 size gate (only in code), and the per-graph id spaces when you
feed kernels a rebuilt graph. Read the one header end-to-end (15 min)
and hand-trace one small case before trusting the output; having done
that, I'd reach for this family again without hesitation.

Score: **algorithms 9/10, API surface 8/10, docs/onboarding 6/10.**
