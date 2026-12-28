TASK ID: other-components-7/8 (hotloops, loop.hpp + cd.hpp)

# First-time-user report: a profiler's loop-nesting + control-attribution analysis over loop.hpp + cd.hpp

## The task I was given

Act as a senior C++ engineer who has never used this library. Build "hotloops":
a profiler's loop-and-attribution analysis over one hardcoded 9-block CFG (a
two-level natural-loop nest plus a side branch), riding `graph/loop.hpp`
(natural loops + loop nesting) and `graph/cd.hpp` (control dependences + live
control), with dominator cross-checks from `graph/dom.hpp` — every fact
hand-derived on paper and pinned BEFORE the library answers were consulted,
exit 0 iff all pins pass. This session is a continuation: the usage program
(`/home/z/my-project/agents_stage/usage_hotloops.hpp`) was already written when
the previous session was cut off; what remained was the honest verification —
build, run, mutation check, standalone-header check — and this report.

## What I read, in order

Continuation session (this one):

1. `graph/test/QUICKSTART.md` — the preamble, the CSR build (`make_basic_forest`,
   `make_inv`, `is_graph`), the callback rule, the honest-warnings list (the
   `make_forest_given_parents_includes` spelling is even in there — see typos).
2. `graph/test/ALGO.md` — grepped `### loop.hpp` and `### cd.hpp`, read both
   sections. The loop.hpp verdict ("densest unreadable bit-packing of the
   family", the `[header | back-edge sources | rest]` layout, the `uninit_*`
   naming lie) and the cd.hpp verdict ("a model of restraint", the
   unreachable-successor filter) both predicted my friction exactly.
3. `graph/loop.hpp` (149 lines) and `graph/cd.hpp` (60 lines) — the components
   under test, read end to end this session so I could describe the friction
   myself rather than trust the earlier trail.
4. Glue/contract reading the components forced on me: `graph/dom.hpp`
   (`calculate_dominators_from_entry`, `calculate_post_dominators_from_exit` —
   and its internal forest swap at line 215, `make_dominator_forest_given_dominators`),
   `graph/search.hpp` (`calculate_dominance_intervals_given_dominators_and_forest`,
   the vector face at line 424 that produces the (begin,end) interval pair
   loop.hpp consumes), `graph/base.hpp` (`is_superset_interval_of_fn`, line 99:
   containment = domination, 0 = unset sentinel), `graph/idf.hpp` (the runner
   machinery cd.hpp delegates to), and `graph/csr.hpp` around
   `make_forest_given_parents_includes` (line 1020).

The usage file's own header comment records the earlier session's discovery
trail: the CFG, the hand-pinned expectations (back edges, loop member sets,
idom/ipdom arrays, both dominator matrices, the 5 CD pairs, nesting outputs,
live-control sets) all derived on paper first.

## Scenario -> library mapping

| scenario step | library face used |
| --- | --- |
| build the 9-block CFG + its transpose | `csr.hpp`: `make_basic_forest(cfg_rows)`, `make_inv()`, `is_graph()`, `node_count()`, `edge_count()` |
| forward dominators (idom array) | `dom.hpp`: `calculate_dominators_from_entry(ENTRY, g, preds)` |
| post-dominators (ipdom array) | `dom.hpp`: `calculate_post_dominators_from_exit(EXIT, g, preds)` |
| dominator forest -> dominance intervals | `dom.hpp`: `make_dominator_forest_given_dominators`; `search.hpp`: `calculate_dominance_intervals_given_dominators_and_forest(dom_forest, idoms)` |
| natural loops of both headers | `loop.hpp`: `calculate_natural_loops_with_header_given_dominance_intervals(ivs.first, ivs.second, preds, /*emit_empty=*/true)` |
| loop nesting (inner-most / outer-most / depth) | `loop.hpp`: `calculate_nesting_of_natural_loop_headers(loops, inner_most, outer_most, nest_of_loop)` |
| per-block loop depth (0,1,1,2,2,2,1,0,0) | my own walk of `outer_most` from `inner_most` (no library face) |
| control dependences (dependent -> controllers) | `cd.hpp`: `make_control_dependence_forest(ipdoms, g)` |
| attribution chain of a sample | my own walk up `cd` rows (single-controller scenario) |
| live control dependences (ADCE) | `cd.hpp`: `calculate_live_control_dependences(cd, is_observable)` |
| brute oracles (dom / pdom / CD / loops) | my own removal-based reachability written straight over `cfg_rows` |

## What was smooth

- The QUICKSTART preamble held: two using-declarations, no std includes needed,
  and the program compiles and runs untouched.
- `cd.hpp` is genuinely a model of restraint — 60 lines, both faces did exactly
  what the classic Ferrante–Ottenstein–Warren definition predicts. All 5 hand
  pairs (2->1, 3->1, 6->1, 4->3, 5->3) came back byte-exact on the first run,
  and my two designed traps (7 not dependent on 1; 6 not dependent on 3) were
  answered correctly.
- The `emit_the_empty_loop_for_non_header_block` knob does what its name says
  (true -> row index == node id, 9 rows; false -> 2 rows, headers only), and
  `calculate_nesting_of_natural_loop_headers` answered all three outputs
  (inner_most, outer_most, nest) matching my hand derivation, including the
  subtle `nest[inner=3]=1` / `outer_most[3]=1` pair.
- The live-control face is a one-liner from the caller's side: pass the CD
  forest + an `is_observable` lambda, get the sorted live set back. All three
  observable-set probes ({4,8} -> {1,3}; {7} -> {}; {4,5,6,8} -> {1,3}) matched.

## What bit me (or would have)

- **The edge-direction roulette.** The three kernels in the pipeline want
  *different orientations of the same graph*: `calculate_natural_loops_...`
  takes the **pred** forest (`preds_of_node`, loop.hpp:41 — the backward walk
  from back-edge sources), `make_control_dependence_forest` takes the **succ**
  forest (`succs_of_node`, cd.hpp:38), and `calculate_post_dominators_from_exit`
  takes **both** and swaps them internally (dom.hpp:215 passes `pred_of_node_`
  into the edges slot). Every one is `basic_forest_t`-typed, so a mis-pass
  compiles and silently computes nonsense. The usage file pins the direction
  explicitly (check 2: preds[1] holds {0,6}) before anything downstream.
- **The dominance-interval prerequisite is nowhere in loop.hpp.** The kernel
  name says "given dominance intervals" but loop.hpp neither builds nor
  references them — the answer is `search.hpp:424`
  (`calculate_dominance_intervals_given_dominators_and_forest`), which itself
  needs the dominator forest from `dom.hpp:274`. Assembling one natural-loop
  analysis touches four headers (dom -> forest -> intervals -> loops).
- **The row layout is a raw-string comment inside the function body**
  (loop.hpp:58-60): `[header | back-edge sources | rest]`. The "rest" order is
  worklist pop order — my outer loop came back `{1,6,3,2,5,4}` — deterministic
  but neither sorted nor discovery order. Only the prefix (header, then first
  back-edge source) is meaningfully ordered; the rest must be treated as a set.
- **The two faces of the loop builder have different index semantics for the
  nesting outputs.** With `emit_empty=true`, loop row index == node id, so
  `inner_most[block]` and `outer_most[loop]` land in node-id space. With
  `emit_empty=false` you get 2 rows and `inner_most[block]` would contain *row*
  indices (0/1), silently misaligned with node ids. Nothing documents this
  coupling; the usage file always passes the emit-empty face and pins
  `inner_most=[_,1,1,3,3,3,1,_,_]` in node-id space.
- **The `uninit_*` naming lie** (also flagged by ALGO.md): the nesting kernel's
  params claim "uninit" but it initializes everything itself (line 120 fills
  `inner_most` with -1, lines 123-124 set nest/outer per loop). Only the sizes
  matter; a caller who "helpfully" pre-fills gets their work overwritten.
- **The CD forest is transposed from the CDG.** `make_control_dependence_forest`
  returns rows indexed by **dependent**, members = **controllers** (row 4 =
  {3}), whereas the natural mental model of a control-dependence graph is
  controller -> dependents. The attribution walk (check 21: sample in block 4 ->
  chain [3,1]) only works with this orientation; getting it backwards silently
  yields nothing (rows 1 and 3 are the non-empty ones either way, so tests can
  half-pass before the mistake shows — I pinned total edge count == 5 to guard).
- **The cd.hpp filter contract** (cd.hpp:36, 41-44): entries with
  `dependent == controller` or `ipdom[dependent] == -1` are silently dropped.
  The param comment ("no unreachable-successor entries, use post dom of exits")
  is cryptic but honest: in a single-exit CFG where every block reaches the
  exit nothing is dropped, but a multi-exit ipdom array would self-filter here.
- **Root conventions**: idom[entry] = entry and ipdom[exit] = exit
  (self-parents, not -1), and the interval timer is 1-based with 0 = unset
  (base.hpp:103 treats a 0 begin as "never dominated") — consistent with the
  QUICKSTART's "BFS levels are 1-based" honesty note, but a silent junk-tolerance
  decision: unreachable nodes simply fail every dominance query.
- **The `is_observable` callback must be `noexcept` returning exactly `bool`**
  (`noexcept->std::same_as<bool>`, cd.hpp:49-52). A non-noexcept lambda is a
  hard concept error at the requires-clause — I got it right first try because
  the QUICKSTART's "callback rule" warned me.

## Compile time + warning status

- Driver build (`g++ -std=c++2a -O0 -Wall -Wextra -I .../mjz_lib`): **3.8 s,
  zero warnings, zero errors** (the warning log is empty, 0 lines).
- Run: exit 0, all 25 checks PASS.

## Pinned-fact count + PASS count

**25 pinned checks, 25 PASS, 0 FAIL.** Several checks pin 81-fact relations
(the dominance matrix, the post-dominance matrix, and the full CD relation each
pin all ordered pairs against hand sets AND against my independent brute-force
oracles), so the pinned-fact total is in the hundreds; the check count is 25.

## Mutation-check result

Copied the header to `/tmp`, flipped exactly one pinned expectation —
`pin_ipdom[3]`: 6 -> 1, which is precisely the naive "outer header" wrong
answer the file's header comment warns about — and rebuilt with the same
flags:

```
[FAIL] check 19 : dom.hpp ipdom array == hand-pinned [1,7,3,6,5,3,1,8,8]
RESULT: hotloops 25 checks, 1 failed -> FAILURE
```

Exit code 1 (non-zero), exactly one FAIL, everything else still green — the
harness genuinely gates the exit code on the pins and the mutation is isolated.

## Standalone-header result

Two TUs, each including exactly ONE library header plus an empty main, same
flags:

- `#include "graph/loop.hpp"` alone: **compiles clean, 0 errors / 0 warnings**
  (3.0 s), binary runs, exit 0.
- `#include "graph/cd.hpp"` alone: **compiles clean, 0 errors / 0 warnings**
  (2.7 s), binary runs, exit 0.

No standalone-include bug of the matching.hpp class here — both headers carry
their own dependencies (`csr.hpp` + `search.hpp` for loop.hpp, `csr.hpp` +
`idf.hpp` for cd.hpp).

## Typos noticed in graph/*.hpp (not fixed — the author collects these)

- `graph/loop.hpp:46` — `max_natual_loop_count`: "natual" -> "natural"
  (token reused at lines 47-48; a local variable, not API).
- `graph/idf.hpp:177,183` — `definion_range_t` / `definion_range`:
  "definion" -> "definition" (the parameter name throughout the whole iterated-DF
  family, ~20 occurrences; ALGO.md spells it the same way, so the typo is
  load-bearing in the docs too).
- `graph/csr.hpp:1020-1021` — `make_forest_given_parents_includes` /
  `includes_edge_fn`: "includes" -> "includes" (a PUBLIC API name; propagated to
  `graph/dom.hpp:276` and acknowledged verbatim in QUICKSTART.md:72, so every
  caller has to type it).
- `graph/dom.hpp:292,303` — `scc_forest_with_topological_sequnce`:
  "sequnce" -> "sequence" (parameter name).

## Verdict + would I use it again

Yes, I would use both again — with a checklist next to me. cd.hpp is the best
10 minutes I've spent in this library: two faces, zero surprises, textbook
answers on a scenario built to trap it. loop.hpp is correct and the
emit-empty/nesting pair is genuinely clever (the size-bucketed linked lists
answered nesting in one sweep), but it is the least self-explanatory kernel
I've met here: the dominance-interval prerequisite lives three headers away,
the row layout lives in an in-body raw string, the bit-packed dual-use
`work_stack` is impenetrable without ALGO.md, and the index-space coupling
between the two loop-builder faces is undocumented. The real risk in this
corner of the library is not correctness — every one of my 25 pins, including
the 81-pair brute cross-checks, held on the first verified run — it is silent
misuse: same-typed forests in either orientation, and row indices that change
meaning with a bool knob. Pin the direction and the index space explicitly
before you trust a run; the library will not tell you when you got them wrong.
