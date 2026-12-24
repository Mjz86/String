TASK: evacmap (TUI round, graph family: reach.hpp)

# evacmap — office fire-safety smoke audit over `graph/reach.hpp` + `graph/search.hpp`

First-time-user report. The only spec was the task brief; every expected
fact was hand-derived on paper BEFORE any kernel ran, and the derivations
live as comments at the top of `usage_evacmap.hpp`.

## the scenario

A fire-safety audit of a 12-room office floor. Rooms are nodes, open
doorways are directed edges (smoke spreads along them, one way per
doorway). The smoke source is the LOBBY. The auditor wants: which rooms
the smoke can reach (`can_reach`), the BFS wave distance of each room
(1-based levels, 0 = unvisited), and the rooms that stay safe. The plan
deliberately contains a corridor loop (HALL-A -> HALL-B -> HALL-C ->
HALL-A), a dead-end wing, a room reachable only through a ONE-WAY fire
door (SERVER), plus 3 junk arcs (a duplicate 0->1, a duplicate 3->4, a
self loop 4->4) that must change no answer.

## how I found things

1. `test/QUICKSTART.md` (the 40-line intro) — build line, the namespace
   preamble, the callback wall (`noexcept` callbacks, `dummy_lambda_t`),
   the honest warnings (BFS levels 1-based, builders copy rows verbatim,
   lazy views of temporaries).
2. `test/ALGO.md` grep `reach.hpp` — the full catalog entry:
   `reachability_checker_t` is a heuristic oracle (SCC condensation,
   waves, dominator/DFS intervals, HLL sketches, representative chaining)
   with an exact DFS fallback; `can_reach(u, v, extra=true)` is the public
   sound oracle. Grep `calculate_breadth_first_levels` — the BFS kernels
   with the `{ (void)cb(...) } noexcept;` requires-clause contracts.
3. The headers themselves: `reach.hpp` (563 lines, **no MIT banner, not a
   single comment** — ALGO.md's "the family's outlier" verdict is
   accurate), `search.hpp` (the BFS kernel bodies + requires-clauses).

**Reach across headers, as asked:** `reach.hpp` does NOT expose BFS
levels. The wave distances come from `graph/search.hpp`'s
`calculate_breadth_first_levels_no_parent` — the kernel the escape.hpp
and cut family entries in ALGO.md also ride. So the audit genuinely spans
two headers.

## scenario -> library mapping

| need | face | what I pinned |
|---|---|---|
| smoke spread | `make_basic_forest(rows)` (csr.hpp) | 12 nodes / 13 arcs (10 distinct), `is_graph()` |
| wave distance | `calculate_breadth_first_levels_no_parent(level, order, g, views::single(0), entry, dummy, dummy)` (search.hpp) | all 12 hand levels {1,2,3,4,5,6,5,4,5,6,0,0}, max 6, visited 10, drain order 0,1,2,3,7,4,6,8,5,9 (via the 2-arg `noexcept` entry callback) |
| can-reach | `reachability_checker_t<>(rows).can_reach(u,v)` (reach.hpp) | the full hand-derived 12x12 closure matrix, 144 pairs, on BOTH the dirty and the clean graph |
| inert dupes | clean graph control | identical levels, identical 144 pairs |

## walls I hit (exact texts)

1. **The QUICKSTART preamble does not compile out of the box.** The
   documented preamble ends with `using namespace mjz::graph_ns::opt_ns;`,
   but no graph header defines `opt_ns` — it only exists once some
   `graph/opt/*.hpp` is included. First error, verbatim:
   `error: 'opt_ns' is not a namespace-name` (at the third using line).
   Fix: `#include "../../opt/base.hpp"` (the smallest opt header — also
   where `none_v` lives). QUICKSTART should say the third line needs an
   opt-family include first; copydesk (which includes dse.hpp) never hit
   this, so the trap is specific to pure graph-side users.
2. **`can_reach` is a non-const member.** I wrote
   `const reachability_checker_t<> oracle(rows);` and every query failed
   with: `error: passing 'const mjz::graph_ns::reachability_checker_t<>'
   as 'this' argument discards qualifiers [-fpermissive]` (note: in call
   to `constexpr bool ... can_reach(...)`). Understandable — the oracle
   mutates its pair cache and traversed-root bits — but with zero comments
   in the file there is no way to know the const story without tripping.
3. **A gcc ABI *note* (not a warning) from a library header chain.**
   Compiling anything that pulls `reach.hpp` (-> unordered_vector.hpp ->
   byte_str -> uintN.hpp) makes gcc emit:
   `note: the ABI for passing parameters with 32-byte alignment has
   changed in GCC 4.6` (at uintN.hpp:79, `countr_zero(auto v, ...)`).
   Zero `warning:` lines under `-Wall -Wextra -Wshadow -Wuninitialized
   -Wsign-conversion`, both compilers — but the stderr is not silent.
   Clang compiles the same TU with completely empty stderr.
4. **My own hand derivation was wrong, and the kernel caught it.** The
   144-pair matrix check flagged 4 wrong pairs; my paper masks for
   KITCHEN/COPYRM were bit-slips (`0x180`/`0x100` instead of `0x300`/
   `0x200` — 1<<8 vs 1<<9). The spot facts all agreed with the kernel, so
   I re-derived by hand and the kernel was right. This is the honest-
   derivation discipline working as intended; kept as a comment in the
   file.
5. **The BFS requires-clause's parameter NAMES are misleading.** The
   requires-clause reads `requires(uintlen_t entry_level, uintlen_t
   node, ...)` but the kernel calls `entry_callback(+graph_node,
   +level)` — first argument is the NODE, second the level. Only the
   arity is contractual; reading the names I first expected (level,
   node). No documentation of the argument order anywhere.
6. `reach.hpp` itself is a 550-line stateful monolith with **no MIT
   banner and zero comments** (ALGO.md says the same). As a first-timer I
   did not need to understand the 14-rule inference cascade, but the only
   reason I trusted `can_reach`'s soundness was ALGO.md's contract
   paragraph, not the header.

## what was smooth

- `make_basic_forest(vector<vector<uintlen_t>>)` + `node_count()` /
  `edge_count()` / `is_graph()` worked exactly as QUICKSTART promised;
  the "builders COPY rows verbatim" warning meant my deliberate
  duplicate/self arcs survived intact (13 stored arcs, `is_graph()` true).
- The BFS contract in QUICKSTART is exactly right: levels 1-based, 0 =
  unvisited; single-seed drain order matched my hand queue trace to the
  digit; `dummy_lambda_t{}` is the right no-op; my 2-arg `noexcept` entry
  lambda passed the requires-clause first try.
- The whole preamble + true-relative includes compiled my header from a
  driver TU with NO `-I` flags, as promised.

## TUI face

10 frames (>= 8 required), cycling `frame % 10`: frame 0 = starting
picture (source marked), frames 1-6 = the smoke front sweeping wave by
wave (wave-k rooms bright, older waves dim, arrows heat up as smoke
passes), frame 7 = safe rooms, frame 8 = fully colored map + PASS badge,
frame 9 = wave table + badge. 24 lines x exactly 80 visible columns per
frame, ANSI SGR colors (`\x1b[91m`-family + `\x1b[2;..` dim + reset),
verified by a scratch TU (24/80 contract, per-frame byte determinism,
f and f+10 identical).

## verification

- gcc 14.2 `-std=c++2a -O2 -Wall -Wextra -Wshadow -Wuninitialized
  -Wsign-conversion`: **0 warnings, 0 errors, exit 0**.
- clang 19 same flags: **0 warnings, 0 errors, exit 0** (empty stderr).
- Both binaries run twice, `cmp` clean: byte-deterministic; gcc and
  clang stdout byte-identical.
- **38 facts derived, 38 passed, 0 failed** (144-pair matrix x2 graphs,
  12 levels, drain order, dupes-inert, fire door, sealed rooms, dead
  ends, the loop/shortest-path surprise).

## scores

- algorithms: **9/10** — the reach oracle's architecture (family kernels
  reused: SCC, dominators, intervals, sketches, exact fallback) answered
  288 pair queries on my graphs instantly and soundly; BFS matched
  theory to the last detail. Docked for reach.hpp's "no" soundness being
  debug-assert-guarded only.
- API design: **7/10** — make_basic_forest + levels + can_reach are clean
  and composable, but: no const face for read-only queries (wall 2), the
  requires-clause names mislead about argument order (wall 5), and the
  documented preamble needs an extra include to compile (wall 1).
- documentation: **6/10** — QUICKSTART is genuinely great for BFS/CSR,
  ALGO.md's catalog is the real manual (excellent once found), but
  reach.hpp itself has zero comments/no license banner, argument orders
  are undocumented, and the preamble gap cost me a compile round.

**Would use again: yes.** The friction was all discoverable in one
compile-fix cycle, and the kernels answered everything my audit asked
exactly as the catalog promised.
