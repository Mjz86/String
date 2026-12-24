# UX usage — gridfault: honest first-time-user report

**Who**: competent C++20 dev, using `mjz::graph_ns` for the FIRST time (no
session context; QUICKSTART.md + ALGO.md + the header were my only
sources; forbidden files untouched).
**Task "gridfault"** (graph family, `dom.hpp`): a city power-grid audit.
Node 0 is the substation; power flows along directed lines; a pole whose
failure cuts a neighborhood's power is exactly a strict dominator of it.
I invented a 10-node / 12-arc grid (SUB, BRIDGE, OLDTOWN, MILL, RINGN,
RINGS, HARBOR, CAMPUS, dead ISLAND, PORT) with a single-line bridge
chain, a two-feed ring, a harbor fed only through the ring, a district
(PORT) hanging off one ring pole, and one deliberately disconnected
node. Everything (idoms, chains, strict sets, pole rosters, both
dominator forests, the multi-entry storm drill) was derived BY HAND
first, double-checked by a /tmp path-enumeration oracle of my own, and
only then pinned against the kernels.
**Deliverable**: `../usage_gridfault.hpp` — `run_gridfault()` returns
the failed-fact count (0 = all verified); `tui_gridfault_frame()` walks
the audit as a 10-frame terminal animation (24 lines × 80 cols).

**Build**: g++ (Debian 14.2.0-19) 14.2 and clang 19.1.7, both
`-std=c++2a -O2 -Wall -Wextra -Wshadow -Wuninitialized
-Wsign-conversion`, NO -I flags, TU =
`#include ".../usage_gridfault.hpp"` + `int main(){return
run_gridfault();}`. **Zero warnings on both compilers** (build logs:
0 bytes), ~2.8 s (g++) / ~2.9 s (clang). Runs exit 0 on both;
**99/99 facts PASS**; two runs of each binary cmp byte-identical.

## Kernels called (exact names, all in mjz::graph_ns)

- `calculate_dominators_from_entry(entry, edge_of_node_, pred_of_node_)`
  — the by-value Lengauer–Tarjan face (graph/dom.hpp:221), run twice
  (determinism pin).
- `calculate_dominators_from_entries(entries_range, edge_of_node_)`
  — the multi-entry synthetic-root face (graph/dom.hpp:255), run for
  `{0}` (must reproduce the single-entry table verbatim) and for the
  storm drill `{0,5}` (run twice).
- `make_dominator_forest_given_dominators(idoms)` (graph/dom.hpp:276)
  — on both the audit table and the drill table.
- Support: `make_basic_forest`, `make_inv`, `is_graph`, `get_row_of`
  (graph/csr.hpp); `none_v` (graph/opt/base.hpp).

## The pinned facts (99 checks, all PASS)

| # | fact | status |
|---|---|---|
| A0 | grid: 10 nodes, 12 arcs, `is_graph()`, all 10 successor rows verbatim | PASS |
| A1 | `make_inv()` pred rows, all 10 (ascending-source order pinned, not assumed) | PASS |
| B | single-entry idoms == hand table `[0,0,1,2,0,0,0,0,none_v,4]` (10) | PASS |
| C | idom-parent chains of the 6 chosen districts (OLDTOWN 2<-1<-0, MILL 3<-2<-1<-0, PORT 9<-4<-0, HARBOR 6<-0, CAMPUS 7<-0, ISLAND dead {8}) | PASS |
| D | all 10 strict-dominator sets == hand sets | PASS |
| E | pole rosters: BRIDGE dominates exactly {2,3}, OLDTOWN {3}, RINGN {9}, SUB {1,2,3,4,5,6,7,9}; RINGS/HARBOR/CAMPUS/MILL/ISLAND dominate nothing | PASS |
| F | audit forest: 10 nodes, 8 edges, children rows 0:{1,4,5,6,7} 1:{2} 2:{3} 4:{9}, ISLAND row empty + never a child | PASS |
| G | `from_entries({0})` == single-entry table verbatim | PASS |
| H | storm drill `from_entries({0,5})`: idoms `[0,0,1,2,4,5,6,7,none_v,4]`; self-root roster {0,4,5,6,7}; drill forest 10 nodes / 4 edges / rows 0:{1} 1:{2} 2:{3} 4:{9} | PASS |
| I | unreachable contract: `idoms[8] == none_v` in BOTH the single-entry and the drill answers | PASS |
| J | pure double-run of both kernels: byte-identical answers | PASS |

Scenario answers verified: SPOF poles = BRIDGE (for OLDTOWN+MILL),
OLDTOWN (for MILL), RINGN (for PORT); districts with NO pole single
point of failure = HARBOR and CAMPUS (idom = SUB directly). The drill
shows RINGN/RINGS/HARBOR/CAMPUS lose every dominator (each becomes its
own forest root via the idom==root→self rewrite) while the bridge
chain keeps every SPOF and PORT still answers to RINGN.

## Walls I hit (exact texts)

1. **The preamble is not self-sufficient.** QUICKSTART.md sells the
   three `using` lines as "the whole preamble", but with only
   `dom.hpp` included, line three dies:
   `error: 'opt_ns' is not a namespace-name` (g++ 14.2; clang agrees).
   The namespace is *declared by the opt headers*, and `none_v` — the
   sentinel the dominator contracts themselves speak in — lives in
   `graph/opt/base.hpp`. Fix: include `../../opt/base.hpp` explicitly.
   The QUICKSTART's own next sentence ("spell it") does say where the
   sentinel lives, so this is friction, not a wrong doc — but a
   first-timer following the preamble verbatim hits a hard error.
2. **My own table typos, caught by the pins (this is the discipline
   working).** First run of the driver exited **2**: the gates flagged
   (a) the audit-forest row `children(4)` — I had written `{}` where
   PORT's 9 belongs under RINGN; (b) drill-forest `edge_count == 3` —
   four parent entries (1,2,3,9) plainly make 4. The kernels were
   right both times; my hand tables were wrong. That is what pins are
   for, and both slips are recorded in the header's trail notes.
3. **No callback wall here.** The QUICKSTART's "one wall every
   newcomer hits" (noexcept-lambda arities) does not apply: the whole
   dominator family is plain (edge, pred) forests in, vector out.
   Pleasant surprise — but it made me double-check I had the right
   overload: `calculate_dominators_from_entry` has a 4-arg append-face
   that carves an 8-words-per-node arena out of MY vector, and a 3-arg
   by-value face. Easy to conflate; the by-ref face would have left
   junk in a vector I reused.
4. **TUI-only (my code, not the lib):** my first footer read a global
   check-counter, so frame 13 ≠ frame 3 bytes — my own purity test
   caught it; and one footer string ran past column 80 and got
   truncated by my pad helper. Both fixed; frames verified 24×80.

## API/doc friction (smaller things)

- The dominator family has **zero comment banners** — the ALGO.md
  catalog entry is the only real doc. Luckily it is excellent: faces,
  line numbers, the synthetic-root trick, the `-1` contract, even the
  "always copies even when vector-backed" note. But the header alone
  would not have taught me the root-rewrite semantics
  (`idom==root → node`); I had to read the 8-line `_impl` to pin what
  "dominated only by the virtual root" answers.
- The unreachable contract is stated in the catalog, not the header;
  in the header it is implicit in the arena's `-1` initialization.
  Debug-only asserts mean junk rows are MY problem in release —
  `is_graph()` is the only guard. I called it first thing.
- `make_forest_given_parents_includes`'s predicate parameter is the
  only thing standing between `-1` parents and an OOB `nd[parent]++`;
  the dominator face passes that predicate for you. Fine, but it is a
  sharp edge one include away.

## Scores (1–10)

- **algorithms: 9** — real Lengauer–Tarjan with the arena-in-output
  trick; answers matched my brute-force path enumeration on every
  node, both graphs, first try; O(n + m·α) and it shows.
- **API design: 7** — thin faces in the family style, by-value +
  append pair, forests in/tables out; but the 4-arg arena append-face
  is a foot-gun for newcomers, the multi-entry rewrite-to-self is
  underdocumented, and the deprecated SCC variant still ships.
- **documentation: 6** — ALGO.md is a genuinely great catalog (the
  manual, as advertised), but the headers are comment-free, the
  preamble needs one more sentence, and the `-1`/root contracts live
  only in the catalog.

**Would I use it again?** Yes — for dominator queries I would happily
reach for this again: after the one include-order wall it was 30
minutes from zero to a verified audit with a brute-force oracle in
perfect agreement. The thing I would change first: make the QUICKSTART
preamble compile as written (mention the `opt/base.hpp` include), and
put the three contracts (entry self-idom, unreachable `-1`, root
rewrite) in a banner at the top of dom.hpp.
