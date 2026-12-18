# UX usage — mailroute: honest first-time-user report

**Who**: competent C++20 dev, using `mjz::graph_ns` for the FIRST time.
**Task**: a mail carrier covering three districts — (A) a one-way
district that must admit a closed Eulerian circuit (in-deg == out-deg
everywhere, designed by hand), (B) an impossible district (in != out)
where the library must report NOT-OK with no tour, (C) an undirected
district with exactly two odd-degree nodes, where an Eulerian PATH (not
a circuit) must exist between them. Hand-derive everything first, verify
the tours with my own walk, pin every fact.
**Deliverable**: `../usage_mailroute.hpp`, entry `run_mailroute()`
(returns failure count; 0 = all pins verified).

**Build**: g++ (Debian 14.2.0-19) 14.2, `-std=c++2a -O0 -Wall -Wextra
-I …/mjz_lib`, TU = `#include "graph/test/graph_users/usage_mailroute.hpp"`
+ trivial main. **Zero warnings** (build log: 0 bytes). Compile ~3.2 s.
Runs, exit 0, **24/24 facts [PASS]**, deterministic across repeated runs.

## The pinned facts (all PASS on the gate run)

| district | fact | status |
|---|---|---|
| A old town (directed, 9 arcs incl. a depot self-loop) | build 6 nodes/9 arcs, `is_graph()` | PASS |
| A | own scan: in == out at all 6 nodes | PASS |
| A | circuit ok == true; `first_node == 0` (lowest-id node with an out-arc) | PASS |
| A | every arc used exactly once; strict head-to-tail chain; end == start == 0 | PASS |
| A | exact tour == hand trace `[0,3,6,7,2,5,8,4,1]` | PASS |
| A | events stream == plain-face tour | PASS |
| B cul-de-sac (directed, dead-end street) | own scan: imbalanced nodes exactly {1, 2} | PASS |
| B | circuit `ok == false`; `edges` empty (no partial tour) | PASS |
| B (bonus) | path face rescues it: ok, starts at 1 (out-in==+1), ends at 2 (in-out==+1), exact hand trace `[1,0,2]` | PASS |
| C river (undirected, 7 streets, both directions = 14 arcs) | build 6 nodes/14 arcs, `is_graph()` | PASS |
| C | own scan: odd nodes exactly {1, 3} (deg 3 each) | PASS |
| C | path ok == true; `first_node == 1` (odd_a, the lower-id odd node) | PASS |
| C | tour length == 7 == `edge_count()/2`; every street exactly once (canonical-pair multiset); strict chain | PASS |
| C | endpoints 1 -> 3, start != end (open trail); exact tour == hand trace `[2,1,6,4,8,11,12]`; events == plain | PASS |

The scenario said district B should have "one node with in-deg !=
out-deg". A district with **exactly one** imbalanced node is
arithmetically impossible (sum(in) == sum(out) == arc count), so the
minimal honest design carries two (1 and 2) — noted in the code
comments. The NOT-OK contract is pinned regardless, and the imbalance
table is pinned from my own scan.

## What I tried first, and how I found the faces

1. **QUICKSTART.md first** (as instructed). 40 lines, fine. The preamble
   (`using namespace mjz; using namespace mjz::graph_ns;`), the
   rows-of-targets CSR builder, the callback-must-be-noexcept warning —
   all useful immediately.
2. **Grepped ALGO.md** for the Euler manual: `### opt/euler.hpp` gave the
   catalog — `euler_result_t` ("ok flag, first_node, tour arcs in walk
   order"), the four kernels' degree contracts, the start rules
   ("lowest-id node with an out-arc"; undirected path "start = odd_a"),
   and the twin-consumption discipline. ALGO.md is a reviewer's catalog
   (complexity + style verdicts), not a manual — but it pointed at
   exactly the right facts.
3. **Read `graph/opt/euler.hpp` itself** (~430 lines). The banner comment
   at the top is the real manual: pair representation (each undirected
   street = TWO arcs, twins), "the edge list is the tour's arcs in walk
   order", "ok is false when the degree conditions fail or the edges are
   not in one piece … a failed walk never returns a partial tour". I
   hand-traced the walker from this file (per-row cursors, row order,
   pop-append-reverse) and predicted all three tours BEFORE running
   anything.
4. **Read the fuzz round** `graph_fuzz/euler/s53_euler_family.hpp` as a
   worked example: it taught me the verification idiom
   (`get_edge_from`/`get_edge_to` chain check; undirected tours are half
   the arcs). Its undirected chain check allows either endpoint; after
   reading the walker I pinned the STRICTER version (each recorded arc's
   tail == previous head) — it held, because arcs are recorded in their
   walked direction.
5. **Wrote a /tmp probe** (all three districts, raw prints) — it compiled
   FIRST TRY and matched my hand traces exactly. Then I wrote the
   deliverable.

## Time-to-first-compiling-line

**~20 minutes of reading before typing** (QUICKSTART 2 min, ALGO.md
grep + section 5 min, euler.hpp 10 min, probe 3 min), then the probe
compiled and ran clean on the first attempt. That first-try success is
entirely because the header banner is good documentation — I paid for it
in reading time, not in compile-error cycles. Total session to a passing
gate + this report: ~55 min.

## Smooth parts

- `make_basic_forest(rows)` from a `vector<vector<uintlen_t>>` is exactly
  the right shape; `is_graph()` gives a free sanity check.
- `euler_result_t{ok, first_node, edges}` is minimal and enough; plain
  faces exist (no callback needed), and the events face streams exactly
  the tour (`stream == tour` pinned for two districts).
- Template deduction works: `calculate_eulerian_circuit_directed(g)` —
  no `<>` needed. I never had to write `euler_result_t<...>` (plain
  `auto` everywhere).
- **Determinism**: row order fixes the tour order, so my hand traces
  (`[0,3,6,7,2,5,8,4,1]`, `[1,0,2]`, `[2,1,6,4,8,11,12]`) pinned
  exactly. Both probes and the gate agreed, first time, every time.
- The undirected walker's twin discipline really does handle the pair
  representation: every street recorded exactly once, in the walked
  direction (verified by my canonical-pair multiset check).
- Honest failure contract: `ok == false` comes with an EMPTY tour — no
  partial garbage to second-guess.

## Confusing parts (chronological, with exact errors)

- **The QUICKSTART preamble is not enough for this family.** The Euler
  kernels live in `mjz::graph_ns::opt_ns`, and QUICKSTART never mentions
  `opt_ns`. Compiling with only the documented preamble:
  ```
  error: 'calculate_eulerian_circuit_directed' was not declared in this
  scope; did you mean
  'mjz::graph_ns::opt_ns::calculate_eulerian_circuit_directed'?
  ```
  (g++'s "did you mean" saves you here — a lucky break). Fix: one extra
  `using namespace mjz::graph_ns::opt_ns;`. One sentence in QUICKSTART
  would remove this entirely.
- **The gate TU couldn't see my entry point.** I wrapped the program in
  a namespace like the sibling usage files; the plain
  `int main() { return run_mailroute(); }` TU then failed:
  ```
  error: 'run_mailroute' was not declared in this scope; did you mean
  'mailroute_usage::run_mailroute'?
  ```
  Fix: a global `using mailroute_usage::run_mailroute;` lift. My own
  convention mismatch, but the sibling files never show the standalone-TU
  pattern — I had to invent it.
- **The callback-noexcept wall is real** (QUICKSTART warns; I verified).
  A plain lambda fails with a constraints error, e.g.
  ```
  note: '(& on_edge_walked)->main()::<lambda(mjz::uintlen_t)>'
  ((+ edge_index))' is not 'noexcept'
  ```
  from a `requires requires(...) {{on_edge_walked(+edge_index)} noexcept;}`
  clause. Readable once you know the idiom; noisy if you don't. The doc
  warning made this a non-event for me.
- **Tour entries are FLAT CSR ARC IDS, not street indices.** For the
  undirected district, a 7-street tour has 7 arc ids in 0..13, one per
  street (the twin is consumed but never recorded), so
  `edge_count()/2` is the expected tour length. ALGO.md's one-liner
  ("tour arcs in walk order") doesn't say this; the header banner does.
  If you naively expect 14 entries (or street numbers), you'll misread
  the result. This was my biggest "read the header or be wrong" moment.
- **The undirected degree convention** (own-row counting, self loops
  degree-neutral, loop-only start nodes) is only fully explained by the
  in-kernel bug-story comments. Correct and well-documented — in the
  implementation. My oracle (`deg[u] = rows[u].size()`) matched, but a
  first-timer cross-incrementing degrees would silently double-count in
  the pair representation (the exact bug the comments describe).
- **Minor printf dance**: `uintlen_t` is `uint64_t`, so my probe hit
  `-Wformat` (`%u` vs `unsigned long long`) once. Casts fixed it; not
  the library's fault.

## Honest verdict — would I use this library again?

Yes, for exactly this class of problem. The Euler family's contracts are
precise, the failure path is clean (ok=false with an empty tour), the
tours are deterministic, and the pair-representation/twin discipline
handled my undirected district correctly on the first try — including a
self-loop in district A, which I only trusted because the header
documents the twin rules. All 24 pinned facts passed with zero warnings,
and my hand-traced exact tours matched the library's output exactly,
which is the strongest confidence signal a black-box user can get.

The costs of entry are documentation, not capability: the QUICKSTART
preamble silently omits `opt_ns` (my only real compile failure against
the documented path), and the load-bearing conventions — flat CSR arc
ids, half-length undirected tours, arc-recorded-in-walk-direction — live
in header banners and bug-story comments rather than a manual. I'd
budget "read the one header end-to-end" (10–15 min) before the first
line of user code; having done that once, I would happily reach for this
library again.

Score: **algorithms 9/10, API surface 7/10, docs/onboarding 4/10.**
