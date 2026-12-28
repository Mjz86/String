# UX usage — detourmap: honest first-time-user report

**Who**: competent C++20 dev, using `mjz::graph_ns` for the FIRST time.
**Task**: parade day — some streets close. The city needs the detour map:
which blocks remain reachable from the depot given the closed parade
loop, which blocks sit inside the closed loop, and the compacted map
after the dead blocks drop. Kernels: `calculate_skip_region` (skip-mask
flood), `calculate_loop_member_flags` (in-loop mask),
`calculate_dead_node_remap` (compaction map). Hand-derive everything
FIRST on a ~9-block street graph, oracle = my own BFS over my own
adjacency table with the closed set removed, pin every fact.
**Deliverable**: `../usage_detourmap.hpp`, entry `run_detourmap()`
(returns failure count; 0 = all pins verified).

**Build**: g++ (Debian 14.2.0-19) 14.2, `-std=c++2a -O1 -Wall -Wextra
-I …/mjz_lib`, TU = `#include "graph/test/graph_users/usage_detourmap.hpp"`
+ trivial main. **Zero warnings** (build log: 0 bytes). Compile ~2.7 s.
Runs, exit 0, **14/14 facts [PASS]**, byte-identical output across three
runs.

## The pinned facts (all PASS on the gate run)

| # | fact | status |
|---|---|---|
| D0 | build: 9 blocks, 10 successor entries = 9 one-way streets + 1 torn `none_v` entry in block 4's row (own scan) | PASS |
| D1 | oracle: my own BFS (closed {1,2,3} removed) marks exactly {0,4,5,6,7} — the ground truth | PASS |
| D2 | `calculate_skip_region` == my oracle byte-for-byte (9-entry mask) | PASS |
| D3 | exact mask == hand derivation `[1 0 0 0 1 1 1 1 0]` | PASS |
| D4 | the torn `none_v` entry in block 4's row is not stepped into (junk tolerated, block 6 still reached) | PASS |
| D5 | the depot itself survives its own flood (entry seed marked) | PASS |
| D6 | `calculate_loop_member_flags(9, hdr=1, body={2,3})` == `[0 1 1 1 0 0 0 0 0]`; header flagged though the body row excludes it | PASS |
| D7 | required inclusion: block 2 inside the closed loop — loop-flagged AND unreachable from the depot | PASS |
| D8 | required inclusion: block 8 the fully dead spur — unreachable, not in loop, not closed (only in-street is 2->8) | PASS |
| D9 | dead set (complement of the flood) == {1,2,3,8} | PASS |
| D10 | `calculate_dead_node_remap` == `[0,-1,-1,-1,1,2,3,4,-1]`, count 5 (ascending source order) | PASS |
| D11 | every dead block maps to `none_v == uintlen_t(-1)` | PASS |
| D12 | caller-owned rewrite lands: compacted map `depot'{1',2'}, north'{3'}, south'{1',4'}, far'{}, spur'{}` — every retargeted id < 5 | PASS |
| D13 (bonus) | a closed seed floods nothing: all-zero mask (skip-marked seeds never enter the walk) | PASS |

## What I tried first, and how I found the faces

1. **QUICKSTART.md first** (as instructed). 40 lines. The preamble, the
   `opt_ns` one-namespace-deeper warning, the raw-rows / junk warning —
   all read before typing.
2. **Grepped ALGO.md** for `### opt/region.hpp` (line 4391): the catalog
   gave the three kernels' summaries, the complexity claims
   (O(V+E) / O(n+|row|) / O(n)), and the output contracts
   ("level != 0 IS the mask", "survivors -> dense ascending ids, dead ->
   none_v"). The weaknesses column (five buffers, unused `order`
   byproduct) is unusual candor for a manual.
3. **Read `graph/opt/region.hpp` itself** (~170 lines, the real manual).
   The banner spells the skip flood contract: successors that are
   out-of-range / `none_v` / SKIP-marked are not stepped into, rows are
   RAW (junk tolerated), the loop-mask contract (body row WITHOUT the
   header + header id), and the remap contract (caller owns the
   rewrites). I hand-derived the 9-block grid and all three expected
   outputs from this file before running anything.
4. **Read `usage_mailroute.hpp`** as the file-shape sibling: banner with
   hand-derivations + trail notes, `pin` lambda, `auto [failures]` return
   count, the unqualified `using` lift at the bottom. Copied the shape.
5. **Wrote /tmp probes** — two of them FAILED before the third compiled
   (the exact errors are below, both kept as trail notes in the
   deliverable's banner). Probe C then matched every hand derivation on
   the first semantic run. Then I wrote the deliverable, which compiled
   with zero warnings on the first attempt.

## Time-to-first-compiling-line

~25 minutes of reading and stumbling before a compiling line: QUICKSTART
2 min, ALGO.md grep + section 4 min, region.hpp end-to-end 6 min,
mailroute sibling 3 min, then probe A (failed), probe B (failed), probe
C compiled clean. Total session to a passing gate + this report: ~50 min.

## Smooth parts

- **Raw successor rows go straight in** — `calculate_skip_region(rows,
  seeds, closed)` over my `vector<vector<uintlen_t>>`; no CSR build, no
  callback, no `noexcept` wall. The "callback rule" that dominated
  mailroute's report simply never appears in this family.
- **My oracle matched byte-for-byte**: the flood's mask == my own BFS
  over my own rows with the closed set removed — including the junk
  `none_v` entry, which the kernel filters exactly the way my guard
  does. Strongest confidence signal available to a black-box user.
- **Determinism everywhere**: all three kernels answered the hand-derived
  arrays exactly (`[1 0 0 0 1 1 1 1 0]`, `[0 1 1 1 0 0 0 0 0]`,
  `[0,-1,-1,-1,1,2,3,4,-1]`), three runs byte-identical.
- The loop-mask contract (body row without the header, header forced in)
  and the remap contract (ascending source order, dead -> `none_v`,
  caller owns the rewrites) are each one readable paragraph in the
  banner — I designed my demo around both on the first read.

## Confusing parts (chronological, with exact errors)

- **The QUICKSTART preamble is not enough for this family** — but this
  time it is MY fault, not the doc's: QUICKSTART does say the opt family
  lives one namespace deeper and the plain preamble does not reach it. I
  wrote the preamble from muscle memory anyway, and g++ said:
  ```
  error: 'calculate_skip_region' was not declared in this scope; did you
  mean 'mjz::graph_ns::opt_ns::calculate_skip_region'?
  ```
  (g++'s "did you mean" is the lucky break again.)
- **Braced seeds do not deduce.** The signature is
  `calculate_skip_region(const auto&, const auto&, const auto&)` —
  fully generic, no named parameter types, no requires-clause. Passing
  the seeds as `{0}` felt natural and detonated:
  ```
  error: no matching function for call to 'calculate_skip_region(
  std::vector<std::vector<long unsigned int> >&,
  <brace-enclosed initializer list>, std::vector<char>&)'
  note: couldn't deduce template parameter 'auto:155'
  ```
  Fix: a real range (`std::vector<uintlen_t>`). But note: NOTHING at the
  signature level tells a first-timer what each of the three `auto&`
  parameters wants (rows / a seed range / an indexable skip mask) — I
  learned the shapes by reading the kernel BODY, because ALGO.md's
  one-liner summary doesn't spell them either. Sibling families state
  arity in requires-clauses; this one is a three-way guessing game
  saved only by the banner prose.
- **ALGO.md's line anchors drifted**: the catalog cites the three
  kernels at lines 58 / 136 / 163; the header has them at 56 / 126 /
  154. Small, but it broke my "jump to line" habit from other families'
  reports.
- **The banner's seed-on-skip sentence is ambiguous**: "the flood's own
  seed may sit on a skipped block — the rotate/unswitch shape" reads as
  if the flood still starts there; the CODE drops a skip-marked seed
  (it never enters; all-zero mask). I pinned the code behavior as the
  bonus fact (D13) rather than trust either reading of the prose.
- **The skip mask's partial-size semantics are code-only**: `b <
  skip.size() && !!skip[b]` — a skip mask SHORTER than the node count
  silently reads the tail as "not closed". Undocumented convention; a
  short mask would mis-answer without a whisper. I noticed it reading
  the body; I did not pin it.
- **`none_v` discoverability**: the remap answers `none_v` for dead
  nodes, but its value lives only in `opt/base.hpp:43`
  (`inline constexpr uintlen_t none_v = uintlen_t(-1)`) — ALGO.md's
  region section never spells it. I had to grep the tree to know what
  "dead" would look like in the returned array.
- Minor printf dance: `uintlen_t` is 64-bit, so `%u` prints would warn;
  I copied mailroute's `(unsigned long long)` casts and
  `std::to_string` idiom from the start, so no `-Wformat` stumble this
  time — my own lesson learned from a sibling, not the lib's fault.

## Honest verdict — would I use this library again?

Yes — for exactly this class of problem (reachability under a cut, loop
membership, compaction plans) this family is about as good as a
header-only library gets: three kernels, three readable contracts, zero
callbacks, and all three matched my independent hand derivations and my
own BFS oracle on the first semantic run, with zero warnings and
byte-identical reruns. The raw-rows tolerance is genuinely pleasant —
junk and torn entries are filtered inside the kernel, exactly where the
banner says they are.

The costs are again documentation and API surface, not capability: the
three `const auto&` parameters carry no type guidance (I found the
shapes in the implementation, and the braced-seeds detonation is the
proof), ALGO.md's line anchors have drifted, the seed-on-skip prose
contradicts a naive reading of the code, and `none_v`'s value hides one
include away. Read the one header end-to-end (~6 minutes) before the
first line of user code and all of this evaporates; I would happily
reach for this family again, and I would trust its masks enough to pin
them byte-for-byte.

Score: **algorithms 9/10, API surface 6/10, docs/onboarding 5/10.**
