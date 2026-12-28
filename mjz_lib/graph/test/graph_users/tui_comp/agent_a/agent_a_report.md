# agent_a -- the four TUI projects (rumormill / bridgekeepers / wayshrines / nightrun)

driver: `agent_a_all.hpp` -> `run_agent_a()`; compile any single project with
`g++ -std=c++2a -O1 -Wall -Wextra -Wshadow` + a 2-line main, no -I flags.
state: all four run green -- 142 pinned facts, 0 failed; 2,463 self-fuzz checks,
0 fails. the three predecessor projects (rumormill, bridgekeepers, wayshrines)
were re-verified this session end-to-end (compile + run + 24x80 frame audit);
nightrun is new work.

---

## 1. usage_rumormill.hpp -- the playground echo-hunt (scc + toposort waves)

PITCH: a rumor is planted at L and the player watches it sweep the Millbrook
playground. the scc family first splits the 12 kids into 8 cliques and flags
the 3 echo chambers (ABC, FG, JK) where the rumor never dies; then the toposort
wave family lights the condensation wave by wave, so the screen reads like a
cascade of gossip igniting across a campus map. the fun hook is the two
coexisting stories on one small graph -- the SAME 15 one-way links answer both
"who passes it in a circle" and "who hears it first" -- and every frame's
bracketed kids match a fact the run just pinned. it is the friendliest possible
introduction to why condensation matters: the wave digits above the kids ARE the
topological order of the SCC DAG, drawn where the kids stand.

LIB FACES: `calculate_strongly_connected_components_canon_analysis` (member
rows, `scc_has_cycle`, `scc_indices_of_node`, `dag_of_sccs`, `compare_fn`,
`partial_node_order`), `calculate_strongly_connected_components_with_index`
(scc_components.hpp), `calculate_graph_sequenced_components_tuple`
(toposort_scc.hpp), `calculate_acyclic_graph_topological_sort_components` and
`_waves` (toposort_acyclic.hpp), `make_basic_forest` (csr.hpp); non-graph:
`mjz::tuple_t` (mjz_lib/tuple.hpp).

FACTS/FUZZ: 30 facts, 0 failed; self-fuzz 120 towns x 4 invariants = 480
checks, 0 fails (partition vs mutual-reachability oracle, wave count vs brute
Kahn, blocked-set vs downstream-of-cycle oracle, complemented-map decode).
TUI: 13 frames, 24x80.

FRICTIONS: F1 none new this session -- the verification pass (compile, run,
frame audit) came back clean, and the predecessor's pinned surprises (negated
waves, complemented node->scc map, tail-positional -1 padding) are all
ALGO-documented quirks and therefore excluded.

## 2. usage_bridgekeepers.hpp -- the Ten-Span Sea triage (opt/biconnect)

PITCH: a storm hits a ten-island archipelago and the keeper must triage: which
single rope span cut strands a fleet, which single island evacuated splits the
sea, which islands survive the k=3 peel. one Tarjan sweep answers all three
games on the SAME symmetric table, and the frames escalate the stakes -- span
scan, island scan, the five pieces, then the k=2 and k=3 peels washing hamlets
away while the keep (D-E-F-G) holds. the arcade hook is the closing cut-triage
move: burn both bridges and watch three fleets strand on the same map the
player just learned to read. every bracketed island and every '='-burned span on
screen is one of the 30 pinned facts, so the game and the proof stay in lockstep.

LIB FACES: `opt_ns::calculate_biconnectivity_events` (`is_bridge_edge`,
`is_articulation`, `bcc_of_edge`, `bcc_count` + the two event streams),
`opt_ns::calculate_bridges`, `opt_ns::calculate_articulation_points`,
`opt_ns::calculate_k_cores_events`, `opt_ns::calculate_k_cores`
(opt/biconnect.hpp), `make_basic_forest`, `is_undirected_graph` (csr.hpp).

FACTS/FUZZ: 30 facts, 0 failed; self-fuzz 150 seas x 4 invariants = 600
checks, 0 fails (bridge arcs vs component-count oracle, articulation vs
evacuation oracle, k-cores vs 2^n mask brute, bcc partition vs union of
cycle-edge classes). TUI: 12 frames, 24x80.

FRICTIONS: F1 none new this session -- verification clean; the per-arc result
identity, both-halves-of-a-bridge and the symmetric-rows caller-owned-mirror
rule are ALGO-documented and excluded.

## 3. usage_wayshrines.hpp -- the pilgrim ancestry scroll (dom_dominators + dom_forest)

PITCH: a pilgrim asks which waystations EVERY Gate-to-Shrine road shares, and
the dominator chain spells the answer site by site -- S,H,P,K,A,G -- up the
screen like a family tree lighting its ancestors. the game escalates the
question: drop the Keep and no pilgrim ever arrives (gate toll); open a second
gate and the Abbey, chapel B and the Keep each become their own roots (the
two-gate regime); flip every road and the post-dominators walk the pilgrim home
along the same six stations spelled backwards. the scroll conceit -- every
answer is literally spelled out in lamp letters -- makes the hardest idea in
the family (idom vs dominance) self-evident: digits above lamps ARE tree rank.

LIB FACES: `calculate_dominators_from_entry`, `calculate_dominators_from_entries`
(multi-entry synthetic root), `calculate_post_dominators_from_exit`
(dom_dominators.hpp), `make_dominator_forest_given_dominators` (dom_forest.hpp),
`make_inv`, `joined_edge_range` (csr.hpp).

FACTS/FUZZ: 39 facts, 0 failed; self-fuzz 150 kingdoms x 4 invariants = 600
checks, 0 fails (idoms vs removal-set oracle, forest parent rows vs oracle
idoms, multi-entry face vs plain face, post-dominators vs reversed-road oracle).
TUI: 12 frames, 24x80.

FRICTIONS: F1 none new this session -- verification clean; the uint32(-1)
unreachable sentinel and the synthetic multi-entry root are documented faces
and excluded.

## 4. usage_nightrun.hpp -- the lamplit courier race (dijkstra + A* reweight)

PITCH: two couriers race the dawn parcel across a 13-lamp one-way town: you are
the plain Dijkstra sweep, the rival carries a map of exact remaining fares
(the Johnson potential). the town is rigged with a 9-minute bypass that LOSES
to a 4+2 mill shortcut, a tie the Inn offers the Spring one settle too late,
and a Hermit lamp no road can reach -- so the player watches the sweep drop,
stale-pop and adopt its way to the Beacon at 18, then watches the rival's map
reweight the whole winning road to fare zero and walk 5 lamps instead of 12.
the race frame is the payoff: same parcel, same 18 minutes, one-fifth the
steps, and the A* path spelled in edge ids (2, 8, 15, 20) that the player just
saw the plain sweep discover. the final ledger line is printed by byte_str
formatting, the non-graph lib seat of this portfolio.

LIB FACES: `calculate_shortest_positive_path_distanced` (parents + the N+E
distance ledger), the full six-seat
`calculate_shortest_positive_path_entry_edge_distance_events`,
`calculate_shortest_positive_path_entry_edge_distance_reweight` (Johnson
adapter), `calculate_A_start_path` (xor-inf calloc arena), `distance_inf`
(dijkstra_shortest_path.hpp / dijkstra_A_start.hpp), `get_edge_from_to`,
`get_edge_to` (csr.hpp); non-graph: `mjz::bstr_ns::format_ns::format` with the
`_fmt` literal via the shared `mjz_format_line` helper (byte_str/formatting).

FACTS/FUZZ: 43 facts, 0 failed; self-fuzz 150 towns x ~5-7 invariants = 783
checks, 0 fails (node distances vs Bellman-Ford oracle, per-edge tail slots vs
dist+w identity, parent-chain reconstruction cost vs oracle fare, A* with zero
and with perfect potentials vs oracle, A*-settled lamps are exactly the
zero-key set at fare zero, rival settles <= plain). TUI: 12 frames, 24x80.

FRICTIONS:
- F1: with an early exit at the target, the reweight face's distance buffer
  keeps the last TENTATIVE reweighted fare for every unsettled lamp -- not inf,
  not the Johnson-shifted true fare -- while every settled lamp sits at exactly
  0 (consistent potential). neither the ALGO entry nor the existing caller pins
  state this buffer semantics; two fuzz oracle designs died on it (38 then 41
  fails) before the real contract was pinned and turned into the zero-key
  invariant.
- F2: the events surface states arity, not firing semantics -- node_entry fires
  once per FRESH settle (a stale pop never re-enters), stale/hit fire per pop,
  and there is NO dedicated scan seat: the only per-scan hook is the
  weight_of_edge callback, so scan counting and settle counting each ride an
  undocumented idiom that has to be read out of the kernel body.
- F3: byte_str formatting has no top-level literal -- the `_fmt` suffix lives
  three namespaces deep (`mjz::bstr_ns::format_ns::fmt_litteral_ns`), `format()`
  wants an invocable fmt object, and std::string / std::string_view are NOT
  formattable by default (integrals only); three probe programs to get one
  ledger line.
- F4 (minor): `calculate_shortest_positive_path_distanced` returns (parents,
  distances) -- parents FIRST; the ALGO summary frames the parents as an
  addition to the distance face, so a structured binding by memory is easy to
  attach backwards.

---

## closing argument

one folder, four games, four families, zero failures: 142 hand-derived facts
checked in code, 2,463 randomized oracle checks, and 49 deterministic 24x80
frames that draw exactly what the facts prove. the portfolio deliberately shows
four different moods of the same library -- gossip cascades (condensation
waves), a storm triage (biconnectivity), an ancestry scroll (dominators) and a
streetlight race (dijkstra vs A*) -- and each game pins its own surprises as
facts instead of hand-waving them, including the one genuinely undocumented
contract found this session (the early-exit reweight buffer, F1 above). the
cross-family evidence is the point: a newcomer can watch a wave number, a
bridge burn, a dominator chain and a reweighted zero-fare all land on screen
with the same certainty the proofs carry, and the one non-graph seat
(byte_str formatting) folds in without ceremony. pick any of the four, run it,
and the screen, the ledger and the oracle all agree.
