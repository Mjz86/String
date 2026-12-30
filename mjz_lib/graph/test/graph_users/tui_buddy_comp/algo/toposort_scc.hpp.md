# toposort_scc.hpp -- 6 main-born entries
### calculate_graph_sequenced_components_events  ( toposort_scc.hpp:33 )
- task: Layered (wave) topological sequencing of the SCC condensation with 16 event hooks: the Kahn walk over the component graph, for callers instrumenting or consuming the level structure.
- summary: layered topological sequencing of the SCC condensation. Arena = the returned `std::vector<intlen_t> sequence_number`, size (2n+2s), split into: `[0,n)` per-node wave (negated if the node sits in a multi-node/self-sequenced SCC), `[n,2n)` node->SCC map stored complemented (`~scc_id`, so 0 = none -- the junk sentinel), `[2n,2n+s)` wave queue (later: SCC topological order, tail padded with -1), plus an in-degree scratch region `[2n+s,2n+2s)` the final resize drops. Phases: map build; degree-count pass firing node/scc/edge-found events (each returns bool = early exit); zero-in-degree seeding (a discovery-phase early exit stops the seeding loop -- the wave phase never runs on partial in-degrees); Kahn waves firing wave/scc/node entry+exit and edge-remove events. Every callback result ORs into an `early_exit` protocol. The `node_entry`/`node_exit` callbacks receive (node_index, from_scc_index) -- node FIRST, the scc second; the wave callbacks receive `std::span<const intlen_t>` of the live wave row.
- contract: requires: scc_forest_ rows hold node ids < node_count (asserted) and need not cover all nodes -- uncovered nodes trip the null_* events via the complemented map's 0; edge targets < node_count (asserted); all 16 callbacks invocable per the requires-clause, each returning bool where true = early exit. Output: pair{sequence_number resized to 2n+s, wave_index_sequence}: the waves (negated on multi/self-sequenced components, 0 for never-processed nodes), the complemented map, the SCC topological order with -1 padding past the sequenced prefix; on early exit the trailing fill clobbers from the in-flight tail -- partial state.
- weaknesses: 16 callbacks is a contract explosion -- the plain face must pass 16 dummies; the requires-clause deviates from the family's `{ cb(+a,+b) } noexcept;` canon form (the `early_exit == bool(cb(...))` spelling); the queue's slack sizing is implicit in the 2s region, uncommented; on early exit the final fill clobbers the in-flight wave from tail onward, so partial-state semantics are implicit.

### calculate_graph_sequenced_components  ( toposort_scc.hpp:269 )
- task: The no-callback face of the condensation sequencer: the packed arena plus the wave count, for plain consumers.
- summary: plain face -- 16 `dummy` callbacks returning false (the all-dummy ride of the events kernel).
- contract: requires: the kernel's contract (forest rows + clean edges, asserts-only guards). Output: pair{sequence_number (2n+s ints), wave count} with the packed regions -- no doc line says which span is which.
- weaknesses: 16 arguments of noise (a tagged/event-struct or grouped callbacks would scale better); the one packed arena (2n + s words: waves, complemented map, order) has no plain-face doc line naming the spans.

### calculate_graph_sequenced_components_tuple  ( toposort_scc.hpp:283 )
- task: The parts-as-vectors face: the packed arena answered as three named regions plus the wave count, for structured-bindings callers.
- summary: THE TUPLE FACE: the plain pair's packed arena answered as its three named regions plus the wave count -- `tuple_t` of (the per-node wave numbers, negated on a multi-node or self-sequenced component; the complemented node -> scc map, `~scc_id` so 0 means in-no-scc; the scc topological order, -1 padded past the sequenced prefix; the wave count) -- a caller structured-binds the parts instead of decoding the packing. The arena's first region moves into the answer (one resize), the two tail regions copy out.
- contract: requires: the kernel's contract. Output: 4-tuple of owning vectors -- each span's meaning is its member's name; no aliasing onto the arena.
- weaknesses: two region copies vs holding the arena (the price of the parts-as-vectors shape).

### calculate_graph_topo_sequenced_components  ( toposort_scc.hpp:308 )
- task: Composite face: the SCC forest rows reordered topologically, plus the per-node waves and the wave count, for consumers wanting the ordered partition with its level structure.
- summary: composite face: sequenced components, then `transform_node_only(scc_order)` -- reorders the SCC forest rows into topological order; returns `{ordered forest, per-node waves, wave_count}`.
- contract: requires: the kernel's contract; scc_order's length equals the forest's row count (asserted inside transform_node_only). Output: `tuple_t{traversal_result_t` with rows topologically permuted, `vector<intlen_t>` waves (n), wave count`}`.
- weaknesses: the forest rebuild is a full O(n + m) row-and-member copy (transform_node_only re-copies both halves).

### calculate_graph_topo_scc_order  ( toposort_scc.hpp:326 )
- task: Face returning only the topologically ordered SCC forest -- the minimal spelling over the composite.
- summary: face returning only the topologically ordered SCC forest -- binds the composite's tuple and moves out the first member.
- contract: requires: the composite's contract. Output: `traversal_result_t` with rows in topological order; the waves and the count are discarded.
- weaknesses: pays the composite's wave arena although only the forest is answered.

### node_to_scc_map  ( toposort_scc.hpp:338 )
- task: Fills the node -> SCC-row-id map from a forest into caller storage -- the manual twin of the faces that build the map for you.
- summary: fills node->scc-id by iterating forest rows; nodes absent from every row are left untouched (the `uninit_` contract), and there is no none_v encoding -- unlike the complemented map in the events kernel.
- contract: requires: `uninit_scc_indices` a mutable index range covering every node id the forest carries -- junk row ids write OOB unchecked (no asserts at all); pre-initialize whatever absent should mean. Output: covered nodes get their row id (rows numbered in iteration order); absent nodes keep their prior bytes.
- weaknesses: two encodings of the same map in one file (complemented-with-none vs raw-uninit) -- a footgun when composing; junk node ids write OOB unchecked.
