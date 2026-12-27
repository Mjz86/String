# UX report — Task 1-d: `loop.hpp` + `cd.hpp`

Tester: contextless first-time user. Read ONLY: the two assigned headers, the
graph headers their include chains pull in (`csr.hpp`, `base.hpp`, `search.hpp`,
`idf.hpp`, `scc.hpp`, `dsu.hpp`), and `mjz_lib/graph/QUICKSTART.md` (which does
not exist — see Pitfall P0). No tests/fuzz/usages were opened, no web searches,
no library header modified.

Deliverable driver: `mjz_lib/test_users/ux/usage_loops.hpp`
Build: `g++ -std=c++2a -O2 -g -w /tmp/ux_loops.cpp -o /tmp/ux_loops && /tmp/ux_loops`
Includes from the ux dir: `"../../graph/loop.hpp"`, `"../../graph/cd.hpp"`,
`"../../graph/csr.hpp"` — all true-relative quoted, no `-I` flags needed.

## Per-face UX table

| Face | Where found | Call spelling inferable from the header? | What I had to try before it compiled | Verdict |
|---|---|---|---|---|
| `calculate_natural_loops_with_header_given_dominance_intervals` | `loop.hpp:38-42` | Signature & arg count yes; `version_v` NTTP has **no default** so you must spell `mjz::graph_ns::version_t{}`; the *encoding* of the two "interval" args is **not** inferable from this header at all | 1 compile attempt (zero compile errors); ~30 min reading `base.hpp` + `search.hpp` first to learn the interval encoding | ok (contract-hard) |
| `calculate_nesting_of_natural_loop_headers` | `loop.hpp:105-109` | Yes, once you accept three out-param ranges; their required sizes are implicit (body reads `size(inner_most)` as node count, `size(outer_most)` as loop count) | 1 compile attempt; hand-simulation of the body to learn what "nest" means before daring to assert anything | ok |
| `make_control_dependence_forest` | `cd.hpp:35-38` | Trivial call; the **result orientation** (row = block, entries = its controllers) is only derivable by tracing cd→idf→`make_inv()` and the internal callback's `(dependent, controller)` names | 1 compile attempt; longest derivation of the session (3 hops through `idf.hpp`) | ok (orientation-hard) |
| `calculate_live_control_dependences` | `cd.hpp:47-52` | Requires-clause is explicit and readable (`{ is_observable(+b) } noexcept -> bool`); lambda must be `noexcept` | 1 compile attempt | easy |

All four faces of the two headers were driven to PASS; no face was abandoned.

## Result

```
ux_loops: 34/34 checks passed, 0 failed   (exit 0)
```

Compile iterations of the *driver*: **1 of 12 used** — the usage header
compiled on the first try. That is not because the API is friction-free, but
because all the friction happens **before** the compiler is ever invoked:
input encodings, result orientation, and out-param sizing are undocumented
contracts that a wrong guess would satisfy *silently* (no concept, no
requires-clause, no assert catches a wrong dominance interval table or a
transposed control-dependence forest). The compiler gives zero help here; the
real test harness is hand-computation, which is the actual UX cost.

Checks cover: loop discovery (6-node while-loop CFG), emit-empty true/false
row-count semantics, empty graph / lone node / self-loop degenerates, nested
loops (outer {1..6} / inner {3,4,5}), nesting table (innermost per block,
depth, outermost), CD forest on a diamond and on an if-inside-a-loop CFG,
`ipdom == -1` filtering, CD degenerates, and live control dependences
(observable sets → transitive controllers, incl. empty/nothing-observable).
A two-TU build (`ux_tu1.cpp` + `ux_tu2.cpp`, both including the header) links
cleanly and runs — the all-`inline` shape is ODR-safe.

## Pitfalls hit (the valuable output)

- **P0 — the promised QUICKSTART.md is not where it should be.** The reading
  list points at `mjz_lib/graph/QUICKSTART.md`; that file does not exist. The
  only `QUICKSTART.md` in the repo lives under `mjz_lib/graph/test/`, which is
  off-limits (and would be off-limits for any real user too, since it sits
  inside the test tree). Net effect: a first-time user has **no documentation
  at all** and must reverse-engineer everything from the headers.
- **P1 — `version_t version_v` has no default on every face of both headers**
  (`loop.hpp:35`, `loop.hpp:100`, `cd.hpp:32`, `cd.hpp:46`). Every call must
  carry `<mjz::graph_ns::version_t{}>`. The only hint is that *other* headers
  (`csr.hpp:663`, `search.hpp`) use `version_t{}` as the default. Fix that
  worked: `inline constexpr mjz::graph_ns::version_t ux_v{};` and pass
  `<ux_v>` everywhere. Missable, invisible, and repeated on every call.
- **P2 — "dominance intervals" encoding is undiscoverable in `loop.hpp`.**
  `loop.hpp:39-42` takes `interval_begin`/`interval_end` but never says what
  the numbers mean. The answer is hidden in `base.hpp:144-154`
  (`is_superset_interval_of_fn`): `dominates(dom, sub) ⟺ begin[dom] <=
  begin[sub] && end[dom] >= end[sub]`, with `begin[x] == 0` meaning
  unreachable — i.e. an Euler pre/post numbering of the dominator tree,
  confirmed by `search.hpp`'s `calculate_dominance_intervals_given_dominators_
  and_forest`. A wrong guess (e.g. DFS pre-order only) compiles and runs, and
  gives garbage loops. Fix: hand-computed `++timer` on dom-tree enter/exit.
- **P3 — rows-vs-nodes identity of the loops forest depends on a bool.**
  With `emit_the_empty_loop_for_non_header_block = true` (`loop.hpp:42`) the
  returned forest has one row per node; with `false` (`loop.hpp:88-91`) it has
  one row per *loop*, so row `i` is *not* node `i` (checks 5/6 and 16-18
  demonstrate both). Nothing in the header warns you; the header is the only
  spec. Same trap feeds `calculate_nesting_of_natural_loop_headers`, where the
  meaning of "loop index" silently flips (nesting outputs then index rows, not
  headers).
- **P4 — out-param sizing contract of the nesting face is enforced by
  nothing.** `loop.hpp:110-111` derives `node_count` and `loop_count` from
  `std::ranges::size(...)` of the caller's ranges; if the forest's row count
  differs from `size(outer_most_loop_of_loop)` you get silent OOB writes
  (`outer_most_loop_of_loop[loop_index]` etc. at `loop.hpp:123-126`). No
  `asserts()`, no concept. I sized them by reading the body; a real user's
  first crash would be a heap corruption far from the cause.
- **P5 — result orientation of `make_control_dependence_forest` requires a
  three-hop derivation.** cd.hpp:39-44 calls
  `calculate_post_dominance_frontiers_given_post_dominators` (idf.hpp:148)
  → `calculate_dominance_frontiers_given_dominators` (idf.hpp:115)
  → `calculate_inverse_dominance_frontiers_given_dominators` (idf.hpp:37)
  → `.make_inv()` (idf.hpp:129). The intermediate forest is keyed by
  *controller*, the final one by *dependent* (row = block, entries = blocks it
  is control-dependent ON). The only naming hints are the internal callback's
  `(dependent, controller)` at cd.hpp:41-43 — which the user never passes — and
  the *other* function's parameter name `control_dependence_of_block_`
  (cd.hpp:48). Flip the orientation mentally and `calculate_live_control_
  dependences` still compiles and quietly returns the wrong closure.
- **P6 — the `uintlen_t(-1)` comment is cryptic.** cd.hpp:36:
  `/*uintlen_t(-1) no unreachable-successor entries, use post dom of exits*/`.
  It took experiment (check 23) to pin the operative rule: a dependent whose
  `ipdom == -1` is dropped entirely; a `-1` never surfaces as a controller
  because the runner-walk stops at `-1` (idf.hpp:69). Also unwritten: the
  pdom-tree root convention (`ipdom[exit] == exit` triggers the
  `idom[y] == y` stop-node rule at idf.hpp:63); I used self-ipdom for exits and
  it worked, but the header does not tell you that is expected.
- **P7 — `uninit_nest_of_loop` does not mean "nesting depth" by its name.**
  From the body (`loop.hpp:131-146`, loops processed smallest-first) it
  counts, per loop, the number of *distinct enclosing loops that share a block*
  — which for natural loops equals nesting depth (outer = 0, inner = 1,
  verified checks 14/18). The name forced me to hand-simulate 20 lines of
  linked-list bucketing before I trusted my own expectations. Ditto
  `outer_most_loop_of_loop` ("outermost *enclosing* loop of this loop", not
  "outermost loop overall").
- **P8 — generic row access on the result.** The loops/CD results are just
  `basic_forest_t` (`traversal_result_t`, csr.hpp:663-664 is an alias); there
  is no `loop_of(header)` or `controllers_of(block)`. You use
  `get_toes_of(i)` (csr.hpp:202) / `range()` (csr.hpp:366) — discoverable but
  generic-sounding ("toes"). Also read the code first:
  `begin_of_node`/`get_toes_of` are **OOB-unsafe for `i >= node_count()`**
  (csr.hpp:176-178 dereferences `nodes_index + i` unguarded).
- **P9 — names are enormous.** The shortest face name is
  `make_control_dependence_forest` (32 chars); the longest driven is
  `calculate_natural_loops_with_header_given_dominance_intervals` (62). In
  `idf.hpp` cousins reach 100+ chars. Consistent and descriptive, but without
  an IDE completion this is typo territory, and the prefix
  family (`calculate_..._given_...`) is hard to recall exactly.
- **P10 — build cost.** One 111-byte TU including just these two headers:
  ~9.2 s wall / ~3.9 s user at `-O2`, 2.4 MB `.o`. `loop.hpp` unconditionally
  drags in `search.hpp` although its own two faces never use it; `cd.hpp`
  drags `scc.hpp` similarly. Heavy for a "tiny" two-function header.
- **P11 — constexpr-everything is a pleasant surprise.** Every face is
  `MJZ_CX_FN` (constexpr), so the whole driver is constexpr-capable. Nice,
  but only learnable by decoding the macro.
- **What did NOT bite (honest positives):** standalone includes — `loop.hpp`
  and `cd.hpp` compile with zero `-I` flags via their own quoted relative
  chains (they correctly reach `../releasers.hpp`, `../ring.hpp`,
  `../optional_ref.hpp`); concepts (`usable_index_range_c`,
  `mutable_index_range_c`) accept plain `std::vector`/`std::span` without
  ceremony; degenerate shapes (empty graph, lone node, self-loop) all behave
  sanely with no crashes; the two-TU ODR test links and runs clean.

## Final compile/run result

```
$ g++ -std=c++2a -O2 -g -w /tmp/ux_loops.cpp -o /tmp/ux_loops && /tmp/ux_loops
[PASS] check 1 … [PASS] check 34]
ux_loops: 34/34 checks passed, 0 failed
exit=0
```

1 compile iteration used of the ~12 budget; 0 failed checks; 0 faces
abandoned. The cost of this API is measured in reading time (≈1 h of chain
archaeology: `loop.hpp`→`csr.hpp`/`base.hpp`/`search.hpp`,
`cd.hpp`→`idf.hpp`→`scc.hpp`) and in silent-contract risk (P2, P3, P4, P5,
P6), not in compiler iterations.
