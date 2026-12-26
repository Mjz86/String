# AGENT-H -- THE MUSEUM OF SMALL MACHINES: the automata gallery

`mjz_lib/graph/test/graph_users/tui_wonder_comp/agent_h/` -- 4 usage headers +
1 aggregate (`agent_h_all.hpp`). Every file: 22-line MIT banner verbatim,
`namespace mjz::graph_ns::test_ns`, unique helper prefixes (`mf_` / `dl_` /
`sw_` / `cb_`) so every header is ONE-TU safe, true-relative includes only
(4 x `../../../../` from `agent_h/`), no `-I` anywhere. Gates (seat drivers,
`clang++ -std=c++2a -O3 -Wall -Wextra -Wshadow -Wsign-conversion -Wformat=2
-Wvla -Wcast-qual -Wrange-loop-construct`): each machine standalone **and**
the judge TU -- all five headers in ONE translation unit via
`agent_h_all.hpp` -- **0 warnings, 0 fails, exit 0** under `MALLOC_CHECK_=3`.

Totals: **60 pinned facts, 0 failed. self-fuzz: 4860 checks, 0 fails**
(1680 + 1200 + 780 + 1200). Deterministic LCGs per machine, random small
machines per round, every invariant checked against a hand-written brute
oracle independent of the library. 48 TUI frames (12 per machine, idx 0..11),
each exactly 24 lines x 80 visible columns, all distinct (audited in-suite).

---

## 1. usage_marblefall.hpp -- THE MARBLE ADDER (ssa_linear_analysis.hpp)

**PITCH.** The museum's gravity computer: a hopper of 22 marbles, brass rails
(RAIL_A/RAIL_B), adding gates, a doubling gear, a chooser, a spring, and a
dead rail -- 14 parts, and the whole works is one def-use lattice. The
library's `def_linear_analysis_result_t` reads every part's dependence word
off a single fixpoint sweep: rails become aliases riding the fire, GATE_A
keeps its ADD, GEAR_2 keeps its MULC *in GATE_A* (the arg rides the target),
GATE_B folds ADDxMULC into LINEAR, TOP crowns PURE, and the dead rail answers
the UNINIT barrier while the LEDGER closes around it to the PURE crown.
Thirteen marbles plus nine: the counter tray sums by gravity alone, and the
criterion line is the exhibit -- sweep == oracle == hand-cranked brute, one
image, second pass moves nothing.

**Faces.** `make` / `make_oracle` / `make_copy_targets`,
`update_operations` / `update_operation_oracle` (the count criterion: sweep
count == oracle count == #re-dyed defs, 2 == 2, idempotent), `def_t`
(`make_impure` / `make_value_alias` / `make_def` / `make_const` /
`make_uninitialized`), `op_flag_e` + `join_op` (associativity over all 512
triples, alias = identity, fire = bottom), `get_def_alias`,
`total_nonconst_count` (13), `dominance_max_depth` (4); `make_basic_forest`.

**Numbers.** 21 facts, 0 failed; self-fuzz 1680 checks, 0 fails (420 rounds,
each: make vs oracle, make vs the independent dom-dataflow + closure-join
brute, count criterion, staged == settled); 12 frames (REST, DROP, GEAR,
CARRY, TALLY, VERDICT) -- the cutaway words table, the falling trays, the
brass counter. Fuzz oracle: my own dom-set dataflow over the *reversed*
use graph (succ = users, entries = impure seeds) + closure join with the
diving-min depth rule.

## 2. usage_delayline.hpp -- THE DOMINO DELAY-LINE (toposort + scc + bfs)

**PITCH.** Eight dominoes wired as a topple graph: a PUSH trigger, the fork
to two arms, the merge gate, the straight run -- then the eternal serpent,
SERP head chasing SERP tail, with the shadow tile waiting past it. The wave
scheduler rings the fall: order [PUSH, ARM, ARM, GATE, RUN, -1, -1, -1], four
waves, rows [0] / [1 2] / [3] / [4]; the event stream hands the same ticks
over callbacks. The exhibit's taught moment: past the gate the wave scheduler
says NEVER while the impatient BFS ripple still counts hops through the
serpent (levels 5, 6, 7) -- two clocks, both right by their own contracts,
and the SCC sweep names why: the serpent is the one 2-tile cyclic component
the wave can never settle. The frames show the serpent spinning forever.

**Faces.** `calculate_acyclic_graph_topological_sort_components`,
`_waves`, `_sequenced_components`, `_events` (the `wave_entry` callback
stream), `calculate_strongly_connected_components_with_index` +
`cyclic_range`, `calculate_breadth_first_levels_and_parent` (levels + parents
pinned), `make_basic_forest`.

**Numbers.** 13 facts, 0 failed; self-fuzz 1200 checks, 0 fails (300 rounds,
each: sequenced ticks vs hand-turned Kahn waves, SCC vs transitive-closure
co-membership, multi-root BFS levels vs index-order queue brute, topo order
inversion + settled/cyclic agreement); 12 frames (PLAQUE, SWEEP, SERPENT,
TAIL, LEDGER, TWO CLOCKS, VERDICT) -- the standing/falling board, the wire
map, the brass timer with X/o/~ per tick.

## 3. usage_semaphoreworks.hpp -- THE SEMAPHORE CPU (dom.hpp + idf_frontiers.hpp)

**PITCH.** A brass tower of nine flag stages plus one ghost offstage: FETCH
cranks, DECODE wheels, the west/east arms, the loop head, the body, the
raise arm, the lower rest, the HALT tray. The dominator ladder names the
stations every signal must pass (idoms [0 0 1 1 1 4 5 6 7 -1] -- the ghost
answers -1); the post-dominator funnel names what every signal must reach
(pdoms pin the arms into LOOPHD then BODY RAISE LOWER HALT, and the ghost
funnels through DECODE on its way to the tray). The flags themselves must
MERGE where the frontiers say: both arms, the loop body, and the backedge
tail all demand the merge at the loop head, the loop head is its OWN frontier
(the header quirk), and the iterated frontier of the head closes the whole
phi ladder IDF(4) = [4 5 6 3 2]. That ladder IS the semaphore story.

**Faces.** `calculate_dominators_from_entries`,
`calculate_post_dominators_from_exits`,
`calculate_dominance_frontiers_given_dominators`,
`calculate_inverse_dominance_frontiers_given_dominators` (over `make_inv()`),
`make_basic_forest`.

**Numbers.** 15 facts, 0 failed; self-fuzz 780 checks, 0 fails (260 rounds,
each: lib idoms vs brute dom-set dataflow, lib pdoms vs the same dataflow on
the reversed tower, lib DF rows vs the X-in-DF(Y) iff Y dominates a pred of
X and not strictly X brute); 12 frames (PLAQUE, SIGNAL, BACKEDGE, LOWER,
LOOP, HALTED, VERDICT) -- the tower with flags up/down, the phi ladder rows,
the funnel verdict.

## 4. usage_coinbrass.hpp -- THE COIN-SORTING BRASS WORKS (opt/flow.hpp + bfs)

**PITCH.** A hopper, two rollers, three sorters, two purses, one tray -- and
eleven brass chutes with capacities. The crank turns: eight coins per pass,
and the ledger pins the exact per-chute flow (5,3,5,0,0,3,5,0,3,5,3) with
every sorter and purse conserving (one sorter idles at 0). The verdict
exhibit: max-flow == min-cut, the bottleneck pair is {SORTER5->PURSE7 cap 3,
PURSE6->TRAY cap 5}, the cut chutes run full, the source side holds the
hopper and the fivep sorter sits on the sink side because its chute IS the
cut. The events face streams the augmentations piling into the same eight,
and BFS says the tray sits four hops down the two-hop roller shelf.

**Faces.** `calculate_maximum_flow`, `calculate_st_min_cut` (`cut_edges`,
`cut_side`/`source_side`, weight), `calculate_maximum_flow_events` (the
augment callback), `calculate_breadth_first_levels_and_parent`,
`make_basic_forest`, `get_edge_from/to`.

**Numbers.** 11 facts, 0 failed; self-fuzz 1200 checks, 0 fails (300 rounds,
each: lib flow vs my queue-per-augmentation Edmonds-Karp brute, conservation
at every interior node, cut weight == flow == caps-sum with S/T sides sane,
BFS levels vs index-order brute); 12 frames (PLAQUE, CRANK, STREAM, CUT,
VERDICT) -- the chute table with flow/cap and the bottleneck marks, the
station ledger with in/out conserved.

---

## Bug finds / things that looked wrong (library untouched -- no fixes in this branch)

- **Zero behavior bugs**: 4860/4860 differential checks green across the
  four surfaces (`ssa_linear_analysis`, `toposort`+`scc`+`search`, `dom`+
  `idf_frontiers`, `opt/flow`). No mismatch ever survived a probe.
- **The `operations` spelling** (`ssa_linear_analysis.hpp`):
  `update_operations` / `update_operation_oracle` misspell "operations".
  Every caller inherits the wart; my headers call it as spelled (not fixed
  here -- library headers are off-limits in this branch).
- **Two encodings of "no idom"** in the lattice: unreachable-from-fires ->
  idom -1, but reachable-with-no-strict-dominator (a def linear in two
  separate impure roots) -> idom SELF. Looked like a bug; brute-forced to be
  deliberate: phase A keeps op and drops the target on idom-self, while -1
  routes to the constlike/uninit seed rules. Pinned as facts.
- **"The arg rides the target"** in phase B: the def itself and its TARGET
  are excluded from the closure join (GEAR_2 keeps MULC while GATE_A holds
  the ADD). Looks wrong until the criterion make() == make_oracle() explains
  it -- the exclusion is *why* the oracle agrees.
- **Two clocks past the cycle** (delayline): toposort waves answer NEVER
  for the serpent's shadow while BFS counts hops through it. Both correct,
  the divergence pinned as the exhibit rather than reported as a bug.
- Prior-session context: the packed-lattice shift UB (found + fixed by the
  author, 055f78f) predates this fleet; this branch re-verified the
  recovered tree green rather than re-finding it.

## What I wondered about most (the honest line)

What "immediate dominator" even *means* on a def-use lattice. The header
gives you `make()` and an oracle, but the semantics -- succ = users, the
impure seeds are the entries, idom = the most-rooted def the value is linear
in, phase A retargeting copies onto idoms (constlike/uninit seed rules,
alias-chain compression), phase B joining the closure of args strictly
deeper than the target -- none of it is spelled out, so I derived it
backwards from the brute (3000 probe rounds, 0 mismatches) until the two
phases and the count criterion closed. The marble adder is that derivation
wearing brass: every fact on the wall is a line of the proof, and the proof
took longer than the machine.

## the aggregate

`agent_h_all.hpp` -> `run_agent_h_all()`: the one ticket -- the four
machines in one TU (judge driver includes all five headers, exits 0),
60 facts + 4860 fuzz checks + 48 plaques, `agent_h: 4 machines, 0 failed`.
