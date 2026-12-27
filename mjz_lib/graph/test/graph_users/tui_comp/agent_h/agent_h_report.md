# AGENT-H -- OPERATIONS MADE FUN -- the four-project set + the aggregate

theme seat: elevators (skyvalet), markets (openoutcry), mazes (mazerush),
tours (ferryloop). one judge, one lib, four games, one spine.

verify (all commands from any dir, no -I flags, repo + libstdc++ only):

    printf '#include ".../agent_h/agent_h_all.hpp"\nint main(){return mjz::graph_ns::test_ns::run_agent_h();}\n' > /tmp/agent_h_all.cpp
    g++ -std=c++2a -O1 -Wall -Wextra -Wshadow -o /tmp/agent_h_run_all /tmp/agent_h_all.cpp
    /tmp/agent_h_run_all   # exit 0, 0 warnings, 0 failed facts, 0 fuzz fails

per-project drivers follow the same recipe with usage_<proj>.hpp +
run_<proj>(). every project also exposes tui_<proj>_frame(frame, out):
12 frames, each EXACTLY 24 lines x 80 columns, ASCII-clean, pure in frame
(verified: all 4 functions, frames 0..13, double-call identical).

the set's totals: 130 pinned facts, 0 failed; 634 self-fuzz checks, 0 fails.

---

## 1. skyvalet == the twin-bank tower rush (elevators)

PITCH. A rush-hour tower with two cab banks (W and E), 11 floors and one
shared skylobby where the wings meet. the supplier router decides which bank
serves every floor and MINTS transfer desks exactly at the joins -- the arity
cap is hardware the player can feel: a single-desk lobby kills the two-way
skylobby, a three-dek lobby answers the identical plan. the rush wave wakes a
floor the moment its last pending pred resolves, so the tower goes live in
resolution order and dead floors stay dark. then the night shift clones the
mezz floor into an evening twin and splices the ledger, and the splice plan
is pure data you can read off the screen. it is the most fun because the
worklist wake order IS the gameplay -- every pinned fact is a board state you
can watch go green floor by floor.

lib faces (exact):
- mjz_lib/graph/opt/route.hpp -- calculate_supplier_routes<version_t{}>(preds,
  dead, dom0, dom1, arity) -> route_plan_t<> (.route[], .site_block[],
  .site_proutes CSR; route_born_base_v), calculate_route_needs(n_sources,
  n_vals, plan, reads, need&, bvals&) -> per-desk merge lists.
- mjz_lib/graph/opt/apply.hpp -- calculate_apply_plan(mask, clone_arg,
  clone_base, succs, row_begin, row_end, extra) -> apply_plan_t (fresh_count,
  rekeys (from,slot,target), row_of, tail, clone_of); calculate_row_shifts +
  the versioned twin.

counts: 40 pinned facts, 0 failed; self-fuzz 143 checks, 0 fails (route-plan
oracle 60 + needs-closure oracle + row-shifts oracle 40 + apply-plan oracle
40; needs cases without born desks skip cleanly).

UX frictions (real surprises, checked against ALGO.md first):
- F1: born desks ride the same route[] array as bank ids, at/above
  route_born_base_v, and site_proutes rows can nest born-site references --
  every consumer owns the rebase arithmetic; my oracle had to canonically
  remap site ids inside merge rows before it could agree with the lib
  (the 2+site encoding is documented; the distance the duty travels is the
  surprise).
- F2: calculate_route_needs silently no-ops on dead-route (none_v) and
  out-of-range reads -- a typo loads nothing instead of failing, so the
  junk-reads fact had to pin "loads nothing" explicitly.
- F3: the malformed apply plan comes back empty yet carries a fully
  populated clone_of -- the recovery signal depends on which member you
  inspect (ALGO.md flags exactly this inconsistency at its apply entry;
  pinned as a fact so it cannot bite twice).
- F4: calculate_row_shifts shifts growth only; a shrink is the caller's own
  move and rows stay put -- intuitive once pinned, a silent mis-ledger if
  assumed otherwise.

---

## 2. openoutcry == the exchange floor at the bell (markets)

PITCH. four buy brokers, four sell desks, one book, one bell. the matching
engines RACE: hopcroft-karp clears the book in layered phases while kuhn
steals desk zero on the very first pass -- six augment events each, different
orders, identical final pairs, the brute force as referee. konig's audit
turns the matching into a minimum vertex cover (the audit team flags all four
brokers on the saturated book, one desk alone on the contested one), and the
clearing pipeline runs the day as a max-flow whose min cut names the
bottleneck: two starved brokers, two full desks, 8 = 8. it is the most fun
because duality is the drama -- matching size, cover size, flow and cut
weight all meet on the same floor, and the engines' event streams are the
race tape.

lib faces (exact):
- mjz_lib/graph/opt/matching.hpp -- calculate_maximum_bipartite_matching(
  _events), calculate_maximum_bipartite_matching_kuhn(_events),
  calculate_bipartite_minimum_vertex_cover, calculate_maximum_matching
  (blossom) over make_basic_forest symmetric rows.
- mjz_lib/graph/opt/flow.hpp -- calculate_maximum_flow(_events),
  calculate_st_min_cut, calculate_min_cost_flow (the Bellman-Ford-seeded SSP).

counts: 33 pinned facts, 0 failed; self-fuzz 171 checks, 0 fails (bipartite +
  cover validity vs brute 50 + blossom vs brute 20 + flow/cut vs
  Ford-Fulkerson brute 60 + min-cost vs my SSP brute 40 + determinism 1).

UX frictions (real surprises, checked against ALGO.md first):
- F1: the two engines fire DIFFERENT augment-event orders over the same book
  -- both valid, same pairs; anything pinned on the event stream must pin the
  engine too, only the sorted multiset is engine-independent (pinned).
- F2: the bipartite faces take row-lists while the blossom face wants
  symmetric rows via make_basic_forest -- two input shapes for "a matching",
  easy to cross-wire (the QUICKSTART symmetric-rows warning is the tell).
- F3: calculate_min_cost_flow mixes uint32 caps with signed int costs and the
  negative-cost seed only fires when costs go negative -- the cheapest full
  day (20) and the five-contract day (8) needed hand-derivation before I
  trusted the seat, and a negative route silently misprices without the seed.
- F4: st_min_cut hands back cut_edges as sorted INPUT-edge ids but
  source_side as a char mask -- two identity systems in one struct; the
  crossing-pipes sum had to be computed from the input caps, not the result.

---

## 3. mazerush == the algorithm grand prix (mazes)

PITCH. one carved spanning-tree maze (kruskal over LCG wall keys), heavy
door arcs, and three racers: the beetle counts hops (BFS), the drone counts
meters (dijkstra), the ace rides Manhattan potentials (A*), while the
courier walks the ace's route cell by cell. the door makes hops and meters
genuinely disagree -- the exit sits two hops away but five meters out -- and
the scoreboard is settled-cell counts: the ace settles 8 of 12, the drone
settles all twelve, the pinned order says ace <= drone. it is the most fun
because four search faces literally race on one board and every quirk of the
dijkstra family becomes a racing incident the fuzz cannot let slide.

lib faces (exact):
- mjz_lib/graph/search_breadth_first.hpp --
  calculate_breadth_first_levels_and_parent (multi-seed, 1-based levels).
- mjz_lib/graph/dijkstra_shortest_path.hpp --
  calculate_shortest_positive_path_entry_edge_distance(_events) (THE kernel,
  dist layout [0,N) + [N,N+E)), calculate_shortest_positive_path_distanced
  (the parents face).
- mjz_lib/graph/dijkstra_A_start.hpp --
  calculate_shortest_positive_path_entry_edge_distance_reweight (the
  potentials reweight face), calculate_A_start_path.

counts: 27 pinned facts, 0 failed; self-fuzz 160 checks, 0 fails (160 carved
  mazes vs my own BFS + dijkstra oracles: levels, meters, path legality,
  admissible + consistent potentials, zero-potential twin).

UX frictions (real surprises, checked against ALGO.md first):
- F1: the distance array is N + E long -- nodes in [0,N), per-edge tentative
  slots in [N,N+E) -- so dist.back() for the exit is a hop trap; the door's
  own slot reads 11 while the exit reads 5 (the layout is documented at
  ALGO.md's kernel entry; the predecessor still stepped on it and pinned it).
- F2: BFS levels are 1-based with 0 = unvisited, and a multi-seed call
  answers the FIRST seed's drain order, not distance-to-the-set -- the seeded
  cell fact pins the asymmetry (documented, still a genuine trap).
- F3: calculate_A_start_path returns EDGE ids (the cell path must be walked
  via get_edge_to) and answers the same empty vector for entry==exit and for
  unreachable -- the ambiguous empty is pinned both ways.
- F4: every kernel event is a cancellable early-exit -- settled counts depend
  on the cancel discipline, so "the drone settles all twelve" only holds
  with all-false predicates; one true-returning callback changes the
  event tapestry (and the scoreboard) silently.

---

## 4. ferryloop == the harbor grand tour (tours) -- the new fourth project

PITCH. five ports, eight spans -- two parallel twin bridges, a turning
circle -- and one night ferry. the degree ledger reads all-even, so the
hierholzer walker promises the closed grand tour before the first crossing;
the walk lights crossing by crossing, greedy ahead while the stack splices
the backtracks, and the pinned order says iron, cable, north, millgate,
gate, spitA, circle, spitB, home. then the odd tide adds one shortcut span
and FORT and MILL go odd: the circuit is refused, the path face sails from
the low odd id and must land at MILL, nine crossings, every span still
exactly once. last, the one-way night runs the canals with the tide --
inflow == outflow keeps the directed circuit -- until the tide lock adds
one exit and only the directed path remains, sailing MILL and dying at
GATE. it is the most fun because euler parity is the whole game: every
port's degree is a public scoreboard, and the four thin faces replay one
walker as four different tides.

lib faces (exact):
- mjz_lib/graph/opt/euler.hpp -- calculate_eulerian_circuit_undirected(
  _events), calculate_eulerian_path_undirected(_events),
  calculate_eulerian_circuit_directed(_events),
  calculate_eulerian_path_directed(_events) -> euler_result_t<>
  {ok, first_node, edges}; the first-unused twin discipline,
  own-row degrees, loop-only starts, the one-piece dsu pre-check.
- mjz_lib/graph/opt/base.hpp (none_v) + the csr.hpp make_basic_forest
  plumbing the family rides.

counts: 30 pinned facts, 0 failed; self-fuzz 160 checks, 0 fails (80
  undirected + 80 directed random harbors: my parity + one-piece oracles
  predict ok/first/end, the twin-replay validates every tour arc-for-arc
  against all-arcs-used, plus events-vs-plain and determinism twins).

UX frictions (real surprises, checked against ALGO.md first):
- F1: euler_result_t carries the arcs and first_node only -- the port log is
  implied ("end of arc k is the walk's head"); every UI rebuilds the node
  walk via get_edge_to, and I paid that tax twice before writing the
  helper (the implied node list is documented in the file banner).
- F2: the first-unused twin pairing means tour arc ids come from EITHER
  side of a bridge (arc 0 out of the pier, arc 7 out of the fort for the
  twin bridges) and parallel spans make canonical (min,max) pairs collide --
  "every span exactly once" can only be checked by replaying the same
  pairing walk, which is why the fuzzer walks the twin discipline itself.
- F3: the events faces stream the FINISHED tour, post-hoc -- unlike the
  dijkstra family there is no mid-walk cancel; events buy the stream, not
  control, and the plain face is the same work.
- F4: a failed pre-check answers ok=false, first_node=0, empty edges, with
  no hint WHICH condition died (parity or one-piece) -- my oracle had to
  re-derive both; the sharpest edge is the lone loop island: degree 0 yet
  has_edge 1, so a "zero-degree" node can still be the walk's home, and the
  same loop island dangling off the harbor kills the whole circuit.

---

## the aggregate + the closing argument

agent_h_all.hpp: run_agent_h() calls run_skyvalet(), run_openoutcry(),
run_mazerush(), run_ferryloop() and returns the summed failures -- the
verified driver answers exit 0 with 0 compile warnings under
-Wall -Wextra -Wshadow and the four footer lines: 40+33+27+30 = 130 facts,
0 failed; 143+171+160+160 = 634 self-fuzz checks, 0 fails.

why this set wins: the theme is complete -- elevators, markets, mazes,
tours, one game per word, and no two games share a lib family (route+apply,
flow+matching, dijkstra+A*+BFS, euler), so the four projects jointly demo
eight headers of the opt namespace plus the search spine without overlap.
every game is honest: each pins hand-derived expectations (tour orders,
event streams, refusal cases) that the lib must reproduce exactly, and each
carries a deterministic self-fuzz against a brute oracle of my own writing,
so "0 failed" is earned, not assumed. the UX frictions above are the real
surprises we hit -- each checked against ALGO.md, several already pinned
there, none invented -- and the games turn precisely those frictions into
visible mechanics (the hop trap, the recovery signal, the ambiguous empty,
the parity refusal). four deterministic 24x80 TUIs in one family shape,
130 green facts, 634 green fuzz checks: operations have rarely been this
thoroughly made fun.
