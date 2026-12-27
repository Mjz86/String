TASK ID: metroload (graph family: loop.hpp)

# First-time-user report: METROLOAD -- a metro line's natural circuits, as a TUI demo

## The task I was given

Act as a first-time user of the header-only C++20 graph library with no prior
context. Build "metroload": a metro line map with express shortcuts; the line's
"circuits" (natural loops) tell the operations desk where closing one shortcut
traps which stations (every station in the loop must pass the header). Ride
`mjz_lib/graph/loop.hpp` (natural-loop + nesting faces), hand-derive every fact
BEFORE any kernel call, pin each derived fact at runtime, render the scenario
as a deterministic 24x80 TUI animation, compile zero-warning under the
five-flag battery on two compilers, exit 0.

## What I read, in order

1. `graph/test/QUICKSTART.md` -- the 40-line intro. The three-line preamble,
   the CSR build (`make_basic_forest`, `make_inv`, `is_graph`), the callback
   rule (not needed here: loop.hpp's kernels take no callbacks), the
   honest-warnings list.
2. `graph/test/ALGO.md` -- grepped "loop.hpp": got both kernel names,
   `calculate_natural_loops_with_header_given_dominance_intervals` (line 37)
   and `calculate_nesting_of_natural_loop_headers` (line 107), plus the row
   layout `[header | back-edge sources | rest]` (which ALGO.md itself only
   quotes from an in-body raw-string pseudo-comment in the kernel).
3. `graph/loop.hpp` (151 lines, read end to end) and then the glue it forces:
   `graph/dom.hpp` (`calculate_dominators_from_entry`,
   `make_dominator_forest_given_dominators`), `graph/search.hpp`
   (`calculate_dominance_intervals_given_dominators_and_forest`, the 2-arg
   face at line 427 that produces the (begin,end) pair loop.hpp consumes),
   `graph/base.hpp` (`is_superset_interval_of_fn`, line 146: containment ==
   domination, begin==0 is the unset sentinel).
4. The sibling `graph_users/usage_hotloops.hpp` -- looked at ONLY for the
   calling pattern of the glue chain after ALGO.md's loop.hpp section left
   the interval-prep unstated. All derivations below are mine, on paper,
   before running anything.

## Scenario -> library mapping

| scenario step | library face used |
| --- | --- |
| build the 11-station track graph + transpose | `csr.hpp`: `make_basic_forest(track_rows)`, `make_inv()`, `is_graph()` |
| immediate dominators | `dom.hpp`: `calculate_dominators_from_entry(ENTRY, g, preds)` |
| dominator forest -> dominance intervals | `dom.hpp` + `search.hpp`: `make_dominator_forest_given_dominators`, `calculate_dominance_intervals_given_dominators_and_forest` |
| natural loops of the two headers | `loop.hpp`: `calculate_natural_loops_with_header_given_dominance_intervals(ivs.first, ivs.second, preds, /*emit_empty=*/true)` and the `false` knob face |
| loop nesting (innermost / nest depth / outermost) | `loop.hpp`: `calculate_nesting_of_natural_loop_headers(loops, inner_most, outer_most, nest_of_loop)` |
| dominance spot checks | `base.hpp`: `is_superset_interval_of_fn<version_t{}>(ivs.first, ivs.second)` |
| brute oracle (reachability, dominance, back edges) | my own removal-based BFS straight over `track_rows` |

## The graph and the hand pins (all derived first, all verified)

11 stations, 12 directed tracks: Depot(0)->Northgate(1)->Riverside(2)->
HUB(3)->Market(4)->South Pier(5)->back to 1 (MAIN-RING back edge 5->1);
HUB->Yards(6)->HUB (EXPRESS back edge 6->3, the "second smaller nested loop
sharing the hub"); HUB->Westgate(7)->Airport Jn(8)->Airport Tm(9)->Cargo(10)
(the loop-free branch).

Hand-derived and pinned: idoms [0,0,1,2,3,4,3,3,7,8,9]; the full 11x11
dominance matrix (121 ordered pairs, checked against BOTH my brute oracle and
the kernel's interval predicate); back edges exactly {(5,1),(6,3)}; ring =
{1,2,3,4,5,6} (six stations, header Northgate 1, prefix [1|5]); express
circuit = {3,6} (header = the HUB, prefix [3|6]); nesting innermost =
[-,1,1,3,1,1,3,-,-,-,-], nest[3]=1, nest[1]=0, outermost[3]=1, depths
[0,1,1,2,1,1,2,0,0,0,0]; depot + branch in NO row; the only ring-exit track
is 3->7. 23 checks, 23 pass, first run, both compilers.

## Verification (done myself)

- `g++ -std=c++2a -O2 -Wall -Wextra -Wshadow -Wuninitialized -Wsign-conversion
  /tmp/metroload_driver.cpp -o /tmp/metroload_g` -> zero warnings (0 bytes of
  diagnostics), run exit 0, 23/23 PASS.
- clang-19 same flags -> zero warnings, exit 0, 23/23 PASS.
- Each binary run twice, `cmp` identical; g++ vs clang outputs identical.
- TUI: scratch TU renders frames 0..15, counts lines/visible widths: all
  frames exactly 24 lines x 80 visible columns, frame f and f+8 byte-identical
  (8-frame cycle), eyeballed the map art.

## What was smooth

- The QUICKSTART preamble held exactly: three using-lines, true-relative
  includes from `graph_users/`, my header compiles standalone with no -I
  flags (the driver uses an absolute include of MY header only).
- Both loop.hpp kernels answered every subtle nesting question first try,
  matching my paper derivation exactly -- including the bits I was least sure
  of: `nest_of_loop[3] == 1` (bumped exactly once, not once per shared
  member), `outer_most[3] == 1`, and the hub's depth-2 membership in both
  loops.
- The `emit_the_empty_loop_for_non_header_block` knob does what its long name
  says (true -> 11 rows, row id == station id, the index-space coupling the
  nesting call needs; false -> 2 header rows), and the documented row prefix
  [header | back-edge source] held for both circuits.
- `is_superset_interval_of_fn` is a delight: two compares, junk-tolerant
  (begin==0 dominates nothing), and it agreed with my brute oracle on all 121
  pairs.

## Every wall I hit (exact text, ordered)

1. **The interval-prep chain is nowhere in the loop.hpp entry.** ALGO.md's
   loop.hpp section gives the signature (interval_begin, interval_end,
   preds_of_node, knob) but never says how a first-time user PRODUCES
   dominance intervals. I grepped `is_superset_interval_of_fn`, found it in
   `graph/base.hpp:146`, then had to walk `dom.hpp` -> `search.hpp` to find
   `calculate_dominance_intervals_given_dominators_and_forest` (whose 2-arg
   face is catalogued ~350 lines away under search.hpp). Three headers of
   glue for one kernel call; I only confirmed the chain by finding the
   sibling usage file. (ALGO.md's own note that a previous user pinned "the
   from-three-headers-away intervals" is accurate.)
2. **loop.hpp is completely unbannered.** No contract comment above either
   kernel; the row layout `[header | back-edge sources | rest]` lives in an
   in-body raw-string pseudo-comment (line 59) that ALGO.md quotes. I read
   the kernel body to be sure empty rows are emitted per node when the knob
   is true. Fine for me, hostile to a true first-timer.
3. **`uninit_*` parameter names lie.** `calculate_nesting_of_natural_loop_
   headers(natural_loops_, uninit_inner_most_loops, uninit_outer_most_loop_
   of_loop, uninit_nest_of_loop)`: the outputs are fully initialized
   internally; only the STORAGE is caller-owned. I hesitated on whether to
   pre-fill the vectors (the name suggests my contents survive). ALGO.md
   flags this; the header says nothing.
4. **`uintlen_t` is not visible at global scope.** My first TUI scratch TU
   declared `static uintlen_t visible_len(...)` before the header's using-
   hoists: `error: 'uintlen_t' does not name a type; did you mean 'uintptr_t'?`
   (g++ 14). My scratch file's bug, but it pins a real asymmetry: the header
   hoists `run_*`/`tui_*` to global scope while the scalar names stay inside
   `mjz`/`metroload_demo`. I used `std::size_t` in the scratch TU.
5. **My own TUI row builder accumulated lines** (the builder object was
   reused without reset between the 24 `fin()` calls), so the first render
   was `frame 0 line 3 width 134`, `frame 0 line 4 width 148`, `frame 0
   line 5 width 150` per my scratch width-probe. Self-inflicted; the width
   probe caught it. No library involvement.
6. No compile errors or warnings from the library headers themselves on
   either compiler; nothing in the honest-warnings list bit me (I kept all
   forests named locals, no `~0` padding).

## API/doc friction, honestly

- The kernel is fine; the ONBOARDING is the friction: loop.hpp assumes you
  already have dominance intervals, and the docs never show the one-paragraph
  recipe (dominators -> forest -> intervals -> loops) in one place.
- The row TAIL order (after [header | back-edge sources]) is deterministic
  (worklist order) but undocumented as a contract -- I pinned only the
  documented prefix plus the member set, which is exactly as much as the
  docs license.
- The begin==0 sentinel in the interval predicate is documented only in
  source comments; an unreachable node silently "dominates nothing" (fine,
  but a one-line banner would help).

## Scores (1-10)

- **algorithms: 9** -- both kernels did the classic thing, first try, on a
  hand-verified 11-node nest, including the subtle one-bump nest counting
  and the hub's dual membership.
- **API design: 7** -- clean faces, honest knob names, client CSR in/out;
  docked for the three-header prep chain, the lying `uninit_*` names, and a
  row layout whose contract lives in a pseudo-comment.
- **documentation: 6** -- QUICKSTART is genuinely great, ALGO.md's catalog
  entries are rich and honest (it even predicts the unbannered verdict), but
  the end-to-end recipe for loop.hpp is scattered across three sections plus
  a sibling user's file; loop.hpp itself carries no contract text at all.

## Would I use it again?

Yes, gladly -- with a printed glue-chain card (dom.hpp -> search.hpp ->
base.hpp -> loop.hpp) next to me. The kernels are correct and fast to trust
once fed; the cost is all in the first hour of discovering what to feed them.
