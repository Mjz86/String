# UX usage — hubfinder: honest first-time-user report

**Who**: competent C++20 dev, using `mjz::graph_ns` for the FIRST time.
**Task**: place a parcel hub on a 7-building one-way campus (9 footpaths
with minute lengths, one moving-walkway arc with NEGATIVE time, one
isolated portakabin = the unreachable pair). The hub must be the building
minimizing the worst delivery time — the CENTER. Hand-derive the full
7×7 all-pairs matrix BEFORE any call, pin diameter/radius/center,
cross-check the weighted center vs the hop center with my own O(n²)
scan of my OWN matrix (the oracle is the hand matrix, never a re-run of
Floyd-Warshall), pin the infinity contract for the unreachable pair,
and exercise Bellman-Ford's negative-cycle poison flood.
**Deliverable**: `../usage_hubfinder.hpp`, entry `run_hubfinder()`
(returns failure count; 0 = all pins verified).

**Build**: g++ (Debian 14.2.0-19) 14.2, `-std=c++2a -O1 -Wall -Wextra
-I …/mjz_lib`, TU = `#include "graph/test/graph_users/usage_hubfinder.hpp"`
+ trivial main. **Zero warnings** (build log: 0 bytes). Compile ~2.8 s.
Runs, exit 0, **25/25 facts [PASS]**, deterministic across repeated
runs (byte-identical outputs). Header is 450 lines — slightly over the
~400 guideline; the mandated banner content (7×7 hand matrix + 6×6 hop
table + centers + trail notes) is ~115 lines of it.

## The pinned facts (all PASS on the gate run)

| section | fact | status |
|---|---|---|
| H build | 7 nodes / 9 arcs / `is_graph()`, every arc's (from,to) == my table (own `get_edge_from/to` scan) | PASS |
| H | walkway is arc 6: Gym(3)→Lab(5) at −2 minutes (the only negative arc) | PASS |
| F Floyd | 49 entries, no negative closed walk, EVERY entry == my hand matrix (49/49) | PASS |
| F | infinity contract: exactly the 12 portakabin pairs read unreached_v 0x7fffffffffffffff; d(6,6)==0 | PASS |
| F | d(Gym,Lab) == −2 and the depot→lab route rides the walkway (12−2 == 10, beats the 13-min detour) | PASS |
| F | settle stream: 49 (node,distance) calls, k-th carries node k%7 and dist[k] — one row per source, the client counts | PASS |
| F | plain face (weights as flat minute range) == events face | PASS |
| F | core subgraph run (6×6, same arc ids) == my hand core block (36/36) | PASS |
| C center | my own O(n²) scan of MY hand matrix: worst deliveries [12,10,11,9,19,16]; portakabin has no facts | PASS |
| C | the hub (weighted CENTER) == Gym(3): worst delivery 9 min; weighted radius 9, diameter 19 | PASS |
| E hop | whole-campus: every eccentricity none_v == uintlen_t(-1), diameter/radius none_v, center empty — the caller decides | PASS |
| E | my own BFS over MY rows reproduces the hand hop table (36/36 levels) | PASS |
| E | core eccentricities == my BFS max-levels == hand [3,3,3,4,5,4] | PASS |
| E | hop diameter 5, radius 3, hop center {0,1,2} | PASS |
| E | eccentricity settle stream: 6 (node,ecc) calls in node order | PASS |
| X cross | centers DISAGREE: weighted {Gym 3} vs hop {0,1,2} — the −2 walkway moves the hub off the hop center | PASS |
| X | one agreement: diameter pair Dorm→Gym is 19 minutes AND 5 hops | PASS |
| B BF | from the Depot: no negative cycle, dist == hand row 0 [0,4,7,12,10,10,.] | PASS |
| B | portakabin reads unreached_v 0x7fffffffffffffff; depot itself 0 | PASS |
| B | from the hub (Gym 3): dist == hand row 3 [2,6,9,0,2,−2,.] — walkway delivery arrives at −2 minutes | PASS |
| B | plain face == events face (depot run) | PASS |
| B | settle stream: 7 (node,dist) calls in node order == the dist row | PASS |
| P poison | verdict round fires: has_negative_cycle == true (cycle 1→2→1 costs −2) | PASS |
| P | poison flood: the source keeps 0; both victims read unreached_v — "not facts" | PASS |
| W face | weight_of_edge(edge_id) got the FULL canonical triple on every call (index/from/to matched the forest's own rows), int64 return | PASS |

## What I tried first, and how I found the faces

1. **QUICKSTART.md first** (as instructed). 40 lines: the preamble
   (`using namespace mjz; using namespace mjz::graph_ns;` + the
   opt_ns clause), the rows-of-targets CSR builder, the
   callback-must-be-noexcept warning, and the promise "every header
   also compiles STANDALONE with NO -I flags".
2. **Grepped ALGO.md** for `### opt/distances.hpp`: the kernel catalog —
   Floyd (unreached_v sentinels, parallel-arc min at load), Bellman-Ford
   (poison flood semantics: "distances of nodes reachable FROM a negative
   cycle are not facts"), eccentricities (none_v for unreachable pairs,
   diameter/radius/center derived in the same sweep).
3. **Read `graph/opt/distances.hpp` end-to-end** (~395 lines). The top
   banner is the real manual: `weight_of_edge(edge_id)` on every kernel
   (the canonical triple), `none_v (uintlen_t(-1))` for the unweighted
   answers, `unreached_v` for the signed ones, the settle-stream shape.
   I hand-derived the full 7×7 matrix, the hop table, both centers and
   both BF rows BEFORE running anything.
4. **Read `usage_mailroute.hpp`** for the file shape (banner/guard/
   namespace/pin-lambda/using-lift) and `usage_fiber.hpp` for the
   weighted-callback idiom (`weight_of_edge` taking `edge_id_t`).
5. **Wrote a /tmp probe** — and here the honest trail starts: the
   probe's FIRST compile FAILED (see confusing part #1). After the
   workaround include, the probe compiled and ran — and every number
   matched my hand derivations exactly, first time. Then I wrote the
   deliverable.

## Time-to-first-compiling-line

~25 minutes of reading (QUICKSTART 3, ALGO.md section 6,
distances.hpp 12, sibling shapes 4), ~8 minutes writing the probe, then
the probe FAILED to compile — ~10 more minutes diagnosing the `none_v`
parse error (grep: defined at `graph/opt/base.hpp:43`, never included by
distances.hpp; workaround = include base.hpp first). **Time to the
first compiling line: ~45 minutes** — and roughly 40 of those were
reading, with the only compile failure being the library's own missing
include, not my code. Total session to a passing gate + this report:
~90 min.

## Smooth parts

- `make_basic_forest(vector<vector<uintlen_t>>)` + `is_graph()` + the
  `get_edge_from/get_edge_to` members: I audited every arc myself and
  the build came out exactly as designed, first time.
- The events/plain split is exactly right: plain faces take the weights
  as a FLAT range (`std::vector<int64_t>` — "the range faces bind one
  iterator walk"), events faces take the `weight_of_edge(edge_id)`
  callback with the full `(index, from, to)` triple. My triple audit
  (every callback's from/to vs the forest's own rows) passed on every
  call of every kernel.
- Determinism: BF's "row-then-arc order" and the settle streams are
  documented and exact — I pinned the Floyd stream positionally (the
  k-th call carries node k%7 and dist[k]) and it held perfectly.
- The poison flood behaves exactly like the banner says: source keeps
  0, everything reachable FROM the cycle comes back unreached_v,
  `has_negative_cycle == true`. A clean, honest failure contract.
- Every kernel matched my hand-derived oracle (49/49 matrix entries,
  both BF rows, both ecc tables) on the first run after the workaround —
  the strongest confidence signal a black-box user can get.

## Confusing parts (chronological, with exact errors)

- **THE one: `opt/distances.hpp` does NOT compile standalone.** My
  probe's first compile (including ONLY `graph/opt/distances.hpp`) died
  at parse time:
  ```
  mjz_lib/graph/opt/distances.hpp:276:22: error: 'none_v' was not declared in this scope
  ```
  (followed by the same error at lines 277, 318, 323, 330, 335 and
  `cannot convert '<brace-enclosed initializer list>' to
  'mjz::uintlen_t'`). `none_v` lives in `graph/opt/base.hpp:43`, which
  `distances.hpp` never includes — its includes are csr/dijkstra/
  toposort/rmas only. This directly contradicts QUICKSTART's promise
  ("every header also compiles STANDALONE with NO -I flags"). Workaround
  in MY code (library untouched): include `../../opt/base.hpp` FIRST,
  then `../../opt/distances.hpp`. Reported as worry #1; not patched.
- **The eccentricity none_v collapse is a semantic trap for
  center-finding.** With the isolated portakabin in the graph, the
  kernel returns none_v for EVERY node's eccentricity (not just the
  unreachable node), so diameter/radius go none_v and **center comes
  back empty** — "the graph may be a forest ... the caller decides"
  says the banner, but the delivered answer to "where is the hop
  center?" is silence. I had to call the kernel a second time on the
  6-building core subgraph to get a real hop center — and noted that
  the two center calls then need care because arc ids coincide only
  because the empty row was last. A `reachability-aware` center (center
  over reachable targets) or a documented "restricted face" would have
  saved me the double call.
- **`unreached_v` is named in the docs but not exported.** It's a LOCAL
  `constexpr int64_t unreached_v = 0x7fffffffffffffff;` inside each
  kernel — so to pin the infinity contract I re-spelled it as plain
  INT64_MAX. Same story for `none_v`: I only see it because my
  workaround includes opt/base.hpp; a user following only the
  distances.hpp banner has to grep the tree to find where `none_v`
  even lives.
- **The Floyd settle stream makes the client count.** The callback is
  `(node, distance)` with the source row implicit in call order —
  ALGO.md itself flags this ("client must count"). I pinned the
  positional stream (k-th call = row k/n, node k%n), which worked, but a
  `(source, node, distance)` signature would be self-describing.
- **Two different weight faces for the same kernels.** The plain face
  takes a flat range indexed by edge id; the events face takes the
  callback. Discoverable from the header, but I double-took at
  `calculate_all_pairs_shortest_paths(campus, minutes)` — "weights" as
  a bare vector next to a "weights" callback elsewhere.
- **My own mistake (not the library's):** my first center-scan idea
  would have crowned the PORTAKABIN as a perfect hub — its row max is
  the trivial diagonal 0 ("it delivers to itself in 0 minutes"). I
  caught it and defined the scan over reachable CORE targets only, with
  "no finite row ⇒ not a candidate". The diagonal-vs-reachability trap
  deserves a comment in any center scan.
- **Minor printf dance** (the mailroute sibling hit it too):
  `uintlen_t` is `uint64_t`, so `%u` would warn under `-Wformat`; I
  cast everything to `unsigned long long`/`long long` up front.

## Honest verdict — would I use this library again?

Yes — with one standing caveat: include `opt/base.hpp` before
`opt/distances.hpp`, or your first line of user code won't compile.
Past that wall, this family is genuinely good: every kernel (Floyd,
Bellman-Ford with the poison flood, the eccentricity sweep, both plain
and events faces) matched my hand-derived 7×7 oracle exactly and
deterministically on the first run; the callback triple discipline is
real (I audited it); and the negative-cycle failure contract is the
cleanest I've seen ("those distances are not facts" — so they come back
unreached). For a task that is literally "find the center of a small
weighted graph, including a negative arc", this library answered in 25
pinned facts with zero surprises after the include fix.

The costs of entry are documentation, not capability: a header that
violates the standalone-compile promise on day one, sentinels named in
prose but not exported, an eccentricity semantics that answers "no
center" exactly when a naive user most wants one, and a settle stream
that makes you count. Read the one header end-to-end first (~10–15
min); having done that, I would happily reach for this family again.

Score: **algorithms 9/10, API surface 7/10, docs/onboarding 3/10.**
