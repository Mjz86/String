# AGENT-E -- the algorithm-puzzle round: four playable classics

`mjz_lib/graph/test/graph_users/tui_comp/agent_e/` -- 4 usage headers + 1 aggregate.
Every file: 22-line MIT banner verbatim, `namespace mjz::graph_ns::test_ns`, true
relative includes only (4 x `../` for graph headers, 5 x `../` for the non-graph
bonus libs), no `-I` flags anywhere. Gates: `/tmp/agent_e_<proj>.cpp` with
`g++ -std=c++2a -O1 -Wall -Wextra -Wshadow` -- **0 warnings, 0 fails, all four
standalone** and the aggregate `agent_e_all.hpp` (118 facts total).

Totals: **118 pinned facts, 0 failed. self-fuzz: 2881 checks, 0 fails** (632 + 720
+ 449 + 1080). Deterministic LCG `0x9e3779b97f4a7c15`, 120-130 random small
graphs per project, each invariant checked against a hand-written brute oracle.
44 TUI frames, each exactly 24 lines x 80 visible columns, CSI-clean ASCII,
pure in `frame` (verified by repeat + interleaved-render facts in every project).

---

## 1. bridgenight -- the night lantern walk (opt/euler.hpp)

**PITCH.** The city of Hafenlicht is the Koenigsberg class made playable: seven
bridges, four districts, degrees 5-3-3-3 -- the famously impossible shape, drawn
live with its parity ledger. The player is the engineer with a bridge budget:
adding one bridge drops the odd count to two (the lib flips from "no walk" to
"trail, one-way"), adding a second finishes the parity repair and the lib walks
the full round trip -- 9 streamed crossings, every arc certified closed,
distinct, cover-exact. The fun is watching a verdict table change its mind as
you build: the same call that refused the map now hands you the route, and the
teach screens make the handshake lemma the punchline ("an odd degree is a dead
end"). This is the purest teach-through-play shape in the set: the puzzle IS
the lib's two rules, nothing else.

**Faces.** `calculate_eulerian_circuit_undirected`, `calculate_eulerian_path_undirected`,
`calculate_eulerian_circuit_undirected_events` (`on_edge_walked`), plain-face cross-checks;
`make_basic_forest`, `get_edge_to/get_edge_from`, `traversal_result_t` rows.
**BONUS (non-graph):** `mjz_lib/byte_str/formatting/format.hpp` -- fact descriptions
and dynamic TUI rows are built with `format_to(basic_str_t, "...{}..."_fmt, n)`.

**Numbers.** 33 facts, 0 failed; self-fuzz 632 checks, 0 fails; 11 frames.
Fuzz oracle: parity (own-row degree rule) + DSU one-piece + tour validation
(closed walk, arc-distinct, endpoint multiset == the bridge multiset) over 120
random multigraphs (n<=6, loops + parallels included).

## 2. dancecard -- the ballroom pairing (opt/matching.hpp + fold.hpp)

**PITCH.** Eight dancers, a wish grid, and the card that greedy cannot fill:
Ade takes Fay, so Basil stands alone -- yet a perfect pairing exists. The
animation is the whole show: Kuhn's engine replays its actual `on_augment`
event stream frame by frame, and the BUMP (Basil claims Fay, Ade steps to Gwen:
one trail, two re-pairs, pinned as the exact event sequence) teaches
augmenting paths better than any lecture. Act 2 brings the understudy night:
identical wish cards folded into one pool by `fold.hpp` (Ade+Basil in one
group), a Hall violation you can see, and Konig's mixed chaperone cover
{Cy, Fay} read straight off the duality. Blossoms close it: triangle 1,
pentagon 2, Petersen perfect 5.

**Faces.** `calculate_maximum_bipartite_matching` (HK), `calculate_maximum_bipartite_matching_kuhn`,
`calculate_maximum_bipartite_matching_kuhn_events` (`on_augment`, both callback
faces for the relation), `calculate_bipartite_minimum_vertex_cover`,
`calculate_maximum_matching` (Edmonds); **second required family:**
`graph/fold.hpp calculate_equal_expression_gropus` as the twin-card mechanic
(wish rows are the compared expressions).

**Numbers.** 30 facts, 0 failed; self-fuzz 720 checks, 0 fails; 11 frames.
Fuzz oracle: exhaustive backtracking max-matching over 120 random relations
(HK == Kuhn == brute, |cover| == |matching|, cover validity, table-invertibility).

## 3. nightbus -- the timetable that must settle (opt/constraints.hpp)

**PITCH.** Difference constraints finally get a story a dispatcher can feel:
four night routes, windowed headways ("at least 5, at most 12 later"), times
counted before midnight. The player hand-places a timetable, the lib re-checks
every edge and flags the broken one; then the solver reveals the GREATEST
schedule -- Quay anchored at midnight, every earlier route backed off by its
minimum gap, every min-gap edge tight, deadlines slack. The dispatcher's
impossible window [10, 9] turns infeasible, and the lib hands over a
certificate, not an error message: the witness walk Heights -10-> Market +9->
Heights, a closed negative cycle the facts re-sum to -1 edge by edge. The fix
([10, 20]) ripples exactly 3 minutes down the chain -- pointwise greatness made
watchable. It is the only puzzle where the machine gets to say NO and prove it.

**Faces.** `calculate_difference_constraint_bounds<version_t{}, int64_t>` and
`<..., int32_t>` (the explicit-arg face), `calculate_difference_constraint_bounds_checked`.

**Numbers.** 27 facts, 0 failed; self-fuzz 449 checks, 0 fails; 10 frames.
Fuzz oracle: my virtual-root Bellman-Ford (init all-zero, n+1 passes) over 130
random systems -- feasibility flag, exact bound equality, and closed-negative-walk
validation of every returned witness.

## 4. gridfeed -- cable the archipelago (opt/mst.hpp)

**PITCH.** Six islands, nine cables, one tempting wrong answer: star the hub
of Dell for 34 -- connected, plausible, six megawatts of fat. Then three
engines sweep the same board three different ways: Kruskal's (cost, id)
sort streams its accepts and rejections (twin arcs, loop closers), Prim grows
from Beacon in addition order, Boruvka's two rounds show why component-greed
needs a second lap -- all three land on 28, and the scoreboard IS the MST
weight. The tie experiment (a rival 7-cost cable) teaches the unique-total
theorem; the cut-property screen shows why greedy is a theorem here; and the
megaproject act (cables at 2^62) makes the uint64 total wrap while the uintN
128-bit lifetime score prints all 20 digits -- the documented "totals must
fit" contract turned into a feature.

**Faces.** `calculate_minimum_spanning_forest_kruskal_events`, `_prim_events`,
`_boruvka_events` (`on_edge_picked`, weighted picks), range face
`calculate_minimum_spanning_forest_kruskal`. **BONUS (non-graph):**
`mjz_lib/uintN.hpp` -- `uintN_t<version_t{}, 128>` as the wide score
accumulator (`+=`, `to_ascii`, `nth_word`).

**Numbers.** 28 facts, 0 failed; self-fuzz 1080 checks, 0 fails; 12 frames.
Fuzz oracle: all-spanning-forests brute (2^m subsets, m<=10) over 120 random
boards -- all three engine totals == brute, picks are forests, boruvka's list
id-sorted.

---

## UX frictions met (F1..F11) -- documented quirks and honest notes, not complaints

- **F1** The undirected mirror is the caller's (QUICKSTART). My first "start
  rule" fact drafted a one-direction row; the lib's own-row degree check
  correctly refused it. Every row in all four projects is symmetric, and the
  fuzz generator builds mirrors by construction.
- **F2** `euler_result_t` carries arc ids + `first_node` only; the node
  sequence must be rebuilt via `get_edge_to` per arc. Mild ceremony, cleanly
  documented in the header (the tour IS the event stream).
- **F3** `byte_str` `format_to` formats integrals but rejects `const char*`
  args (`is_formatted_c` says no), so text rows are concatenations and the
  formatter is used for the numbers it is good at. Cost one compile round.
- **F4** The bipartite events face takes the relation as two callbacks
  (`right_of_slot`, `slot_count`) -- flexible (containers never materialize)
  but heavier than the plain rows face, which cannot stream events.
- **F5** Hopcroft-Karp's layered policy has no per-phase consumption marks
  (ALGO's own entry); at puzzle scale it never bites, and the Kuhn sibling is
  the documented cross-check. My facts pin HK == Kuhn == brute rather than timing.
- **F6** THE EXPLICIT-ARG TRAP: `dist_t` never deduces, the first template seat
  is `version_t` -- the constraints call must spell `<version_t{}, int64_t>`.
  The header documents it; ALGO's entry saved me the compile round.
- **F7** On infeasible systems the bounds vector holds partial relaxations
  (the bad layout answered -20 -15 -5 0 mid-detection); feasibility lives in
  the witness, full stop. My facts check the empty-witness contract first.
- **F8** Pair-weight consistency: my first fuzz generator misaligned arc-id
  weights and the three MST engines disagreed (28 vs 27) exactly as the s83
  note warns. Fixed by building weights row-major (mirrors by construction);
  the pinned facts now include the twin-arc story (kruskal's arc 3 vs prim's
  arc 6 for the same Crag-Dell cable).
- **F9** Boruvka's banner tells a "(round, component)" order story but the
  code id-sorts the picks (the header's own comment calls the id-sorted list
  the stable contract). I pinned the id-sorted list -- the two-round drama is
  told in the frame, not in the vector.
- **F10** The QUICKSTART's "never iterate the views of a TEMPORARY forest"
  hazard extends to plain `board_rows()[u]` ranges (CWG 1696): one segfault
  and one debug round before naming every intermediate. All frames and facts
  name their vectors.
- **F11** The euler path face guards "three or more odd degrees," but the
  handshake lemma makes odd-count-3 unreachable; my fuzz pins the parity
  corollary (odd count always even) instead of building an impossible case.

## Closing argument

Four puzzles, four required families, all really driven: euler verdicts that
flip as the player builds, an augmenting-path bump replayed from the lib's own
event stream, a negative cycle handed over as a checkable certificate, three
MST engines out-cabling the player's hand -- plus `fold.hpp` as a second family
and two non-graph bonus libs (byte_str formatting, uintN big-number scores)
used where they earn their keep. 118 pinned hand-derived facts, 2881
brute-oracle fuzz checks, 44 pure deterministic 24x80 frames, zero warnings,
zero fails. The teach-through-play shape: every frame's verdict line is a live
lib call -- the machine is the other player, and it is always right.
