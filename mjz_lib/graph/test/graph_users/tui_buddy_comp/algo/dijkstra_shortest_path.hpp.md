# dijkstra_shortest_path.hpp -- 6 main-born entries
### distance_inf  ( dijkstra_shortest_path.hpp:30 )
- task: The infinity sentinel of the distance type — the init value for every dijkstra-family distance buffer and the unreached marker.
- summary: constexpr infinity: floating-point → std::numeric_limits<dist_t>::infinity(); otherwise all-ones (~dist_t()); the library's wide-uint types are admitted via the mjz_uintN id-member concept.
- contract: Input: the dist_t type parameter only — floating point, unsigned integral, or a uintN-style type (static_asserted; floating types must have_infinity). Output: the sentinel value (integral: the all-ones max).
- weaknesses: The all-ones convention aliases any legitimately maximal distance — an overflowed uint distance would read as unreached (the kernel asserts no overflow instead of checking this).

### calculate_shortest_positive_path_entry_edge_distance_events  ( dijkstra_shortest_path.hpp:44 )
- task: THE positive-weight single-source shortest-path kernel with a full cancellable event surface: distances live in a client-provided buffer, every stage is observable and abortable. Every plain face (entry_edge_distance / distanced / shortest path / A*) forwards here.
- summary: Distances live client-side in the [0,N) node + [N,N+E) edge layout (edge_distance[e] = the tentative dist of e's target when scanned); a binary heap of EDGE ids (raw std::allocator, capacity E — pushes bounded by the arena, each requiring a strict target improvement); pop → stale iff bitcast(edge_distance[e]) != bitcast(node_distance[v]); any callback returning true = early exit. The weighted drop/select events carry weighted_edge_id_t<version_v, dist_t> — the weight the kernel already paid for rides the id (edge_id.with_weight at the fire site, zero extra work). The stale/hit pair keeps the requires-disjunction: the cheap 1-arg index face OR the full edge_id (only the index is at hand on the popped arc — get_edge_from is an upper_bound walk).
- contract: Input: inf_initialized_distance_range — a random-access range of length N+E pre-filled with distance_inf (client-owned, mutated in place); entry_index < N (asserted); weight_of_edge(edge_id) → non-negative dist_t (asserted: floats no negative/NAN, uints no overflow); all eight callbacks noexcept, bool-returning (true = early exit). Output: the buffer itself, void return — settled nodes hold final distances; the edge section holds last-tentative values; on early exit the unsettled entries keep stale tentatives, not inf.
- weaknesses: Raw std::allocator + manual deallocate instead of a scratch utility; the bit-identity stale check — NaN distances would mis-stale (NaN weights are asserted at scan, the staleness compare itself is not); the requires-disjunction on stale/hit callbacks is hard to read; unsettled entries keep stale tentatives after an early exit (oracle hazard).

### calculate_shortest_positive_path_distanced_impl_  ( dijkstra_shortest_path.hpp:185 )
- task: Internal adapter that owns the distance vector — the shared body of the plain distance faces, with the select event forwarded so callers can observe improvements.
- summary: Allocates the N+E inf-initialized distance vector, dummies the unused events, forwards weight probes (an iterator-lambda binding weight_of_adjust to edge ids) and edge_select_event to the kernel.
- contract: Input: entry_index < N; weight_of_adjust — a random-access range over E weights; edge_select_event(weighted_edge) noexcept → bool. Output: vector<dist_t> of size N+E — node distances (inf when unreached) then per-edge tentative distances.
- weaknesses: The trailing underscore marks it internal; no banner; every plain face re-routes through it with dummies.

### calculate_shortest_positive_path_entry_edge_distance  ( dijkstra_shortest_path.hpp:219 )
- task: Distances-only face — node distances plus per-edge tentative distances in one vector, for oracles and consumers that read the edge section.
- summary: Thin face — returns the whole N+E distance vector (nodes first, then edges).
- contract: Input: entry < N, weights range of size E (no early exit — the dummy select always returns false). Output: vector<dist_t> N+E — [v] = the settled node distance (distance_inf when unreached), [N+e] = the tentative dist computed when e's source row was last scanned (inf when e's source was never settled).
- weaknesses: The [N, N+E) edge-section layout is undocumented at the site; the edge entries are tentatives, not finals.

### calculate_shortest_positive_path_distanced  ( dijkstra_shortest_path.hpp:232 )
- task: Distances plus the shortest-path parent forest (per node, the from-node of its settling edge) — the face for path reconstruction and distance reporting.
- summary: Adds node_parents (uintlen_t(-1)-init) recorded inside edge_select — each improvement overwrites, so the last write is the settling edge (distances only improve until settle).
- contract: Input: entry < N, weights size E. Output: tuple {node_parents, distances} — parents[v] = the FROM node of the edge that settled v (-1 for the entry and for unreached nodes); distances = the N+E vector.
- weaknesses: Parent = the from-NODE, not the edge id (the id rides the event and is dropped — an edge-id face would be trivial); -1 means both entry and unreached.

### calculate_shortest_positive_path  ( dijkstra_shortest_path.hpp:251 )
- task: Parents-only face — the shortest-path tree as a from-node array; the most common consumer shape.
- summary: Parents-only face — moves node_parents out, discards the distances.
- contract: Input: entry < N, weights size E. Output: vector<uintlen_t> parents (entry and unreached = -1).
- weaknesses: Pays for the distance vector it discards.
