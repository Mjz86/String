# rdeps_query.hpp -- 19 main-born entries
### dependency / dependency_base  ( rdeps_query.hpp:52 )
- task: Direct node access by id inside the unsafe variant: the full node (edge slab header + state word) or only the base subobject (state word) for hot loops.
- summary: Four overloads — dependency returns dependency_node_t& (mutable and const), dependency_base returns dependency_base_t& — the same storage viewed through its base subobject. No bounds check; bodies identical to udeps_query 172-186.
- contract: IN: me.index() < m_nodes.size() — unchecked; a bad id indexes the vector (UB). OUT: an O(1) reference into the node arena; no copy; const overloads read-only.
- weaknesses: Unchecked in a variant whose banner says 'unsafe' — misuse is silent UB; duplicated across the family so fixes must be triplicated.

### prefetch_dependency / prefetch_dependency_base  ( rdeps_query.hpp:67 )
- task: Warms a node's cache lines ahead of a defuse/dependency walk; a manual latency-optimization hook for large node arenas.
- summary: The dependency variant prefetches both the full node and its base subobject (two mjz_prefetch calls); the base variant prefetches only the base view. Both compile away when mjz_do_prefetch_v is false. No callers inside the library.
- contract: IN: id valid (unchecked). OUT: no state change; at most cache-line touches; fully disabled by build configuration.
- weaknesses: Dead API in-tree — nothing invokes it, so the hint shape is exercised by no seat; unchecked ids prefetch garbage addresses.

### query  ( rdeps_query.hpp:81 )
- task: Arms a node into the next wave in the recycling variant, for callers that already guarantee id validity.
- summary: Unchecked (no is_inbounds — the struct banner is the only 'unsafe' documentation): can_trigger -> actively_trigger + m_apply_list append, else false. Same shape as udeps' make_resolution_query minus the bounds check.
- contract: IN: id in-bounds and node can_trigger (in-degree 0 and ready) — the bounds part is unchecked. OUT: true -> id actively_triggered and armed in the apply list; false leaves the graph untouched.
- weaknesses: No bounds check while udeps::query has one — same name, different contract; only the banner comment marks the variant unsafe.

### defuse_resolution  ( rdeps_query.hpp:90 )
- task: Settles an armed node in the recycling variant and, when freeing, completes it, cascades to dependents and returns the slot plus edge slab to the pools; the engine behind defuse_and_free/defuse_and_yield.
- summary: and_free selects the flag tuple: true -> (as_complete, query_me, query_deps) = (true, false, true) — complete, walk dependents, recycle the slot; false -> (false, true, false) — defuse to ready and re-arm self (yield/spin). A failed base defuse asserts (debug panic / release UB) instead of returning false. Freed nodes do NOT re-enter the wave (query_me false) — only their triggered dependents do.
- contract: IN: id in-bounds, node passively_triggered, no dependent sentinel or unrecoverable — all assume_rn-asserted (debug panic, release UB when violated). OUT: void, no failure channel; on success the node is sentinel-complete (free) or ready-and-requeued (yield), zero-degree dependents armed for the next wave, the slot and slab reusable.
- weaknesses: assume_rn asserts make contract violations terminate or UB in release — the same violation udeps answers with return false; freed slots orphan stale node ids and arena rows (no generation marker); the raw dependency_ptrs + static_cast walk is fragile to node-type layout changes.

### make_nodes_impl  ( rdeps_query.hpp:172 )
- task: Grows the node arena by count_nodes default (ready) nodes and returns the first new id; the allocation primitive under make_node/make_nodes.
- summary: resize(old + count) with default dependency_node_t (ready, in-degree 0, empty slab); returns node_id_t(old). Unlike udeps' twin there is no `complete` flag — nodes are always born ready.
- contract: IN: none. OUT: ids [old, old+count) valid and default-ready; node_size_limit grows, the free list is untouched.
- weaknesses: No complete-node creation (pre-resolved nodes impossible in this variant); resize may reallocate the node arena.

### make_edge_impl  ( rdeps_query.hpp:178 )
- task: Records one dependency-to-dependent edge in the unsafe variant: increments the dependent's in-degree and appends to the dependency's slab.
- summary: Guards are asserts only (assume_rn): dependent != dependency, neither endpoint sentinel; then inc_degree(dependent) and edge_list_push_back into the dependency's slab. void return — no failure channel; udeps' soft paths (inert edge from a completed dependency, premature-completion poisoning) are contract violations here.
- contract: IN: distinct in-bounds ids, both endpoints non-sentinel (asserted — debug panic / release UB). OUT: edge recorded and dependent in-degree +1; no return value.
- weaknesses: Contract asymmetry with udeps for the identical operation — sentinel-dependent and self-loop become UB instead of return false; no way to probe rejection programmatically.

### edge_reserve_impl / reserve_impl / reserve_per_node / reserve  ( rdeps_query.hpp:191 )
- task: Preallocation for the unsafe variant: arena slack for pending edges, full node/wave/free-list capacity, and the per-node slab growth granularity.
- summary: edge_reserve_impl adds x2+2 slack to the flat arena when needed; reserve_impl reserves nodes (1+n), the free list (1+n — the rdeps addition), both wave lists and the arena (n+e); reserve_per_node sets expected_edges_per_node_v, the growth quantum used by edge_list_expand; reserve is the public face.
- contract: IN: nonnegative estimates. OUT: capacities >= requests; expected_edges_per_node_v persists as the slab growth granularity; node states untouched.
- weaknesses: Over-reserving the free list by node_estimate is a guess (recycling workloads may never free); no shrink face.

### format_node_state / format_node_state_dot  ( rdeps_query.hpp:206 )
- task: Renders one node as text — '[id(i),state(s),in_degree(d),connections(row)]' — or as a quoted dot-graph label; for debugging dumps.
- summary: Both forward to uni_dependency_node_t::format_node_state_direct / _dot over the node's connections row from the arena. Character-identical to the udeps printer; the dot variant wraps the two-line label in quotes.
- contract: IN: me in-bounds (unchecked). OUT: a basic_str_t carrying id, state enum value, in-degree and the connection row; no graph mutation.
- weaknesses: Fails to instantiate in current byte_str builds — format_node_state_direct formats a std::span<const uintlen_t> and is_formatted_c<span> is false (any state enum); third family copy to keep in sync.

### events_running / run_resolution_queries / run_one_callback / run_all_callback  ( rdeps_query.hpp:221 )
- task: The unsafe variant's wave engine: reports whether a wave is pending, and drains armed nodes through a user callback — once or until quiescence under a limit.
- summary: events_running = !m_applied_list.empty(). run_resolution_queries swaps applied<->apply, latches the wave's ids active->passive, builds the node-id view, invokes fn, returns whether the wave was non-empty, and RAII-clears applied. run_one_callback/run_all_callback are the requires-clause faces over it — bodies character-identical to udeps_query and deps_query (the node_id_view_t_ clause spelled identically in all three).
- contract: IN: fn(node_id_view_t_) noexcept (requires-clause); graph not mid-wave (asserted !events_running). OUT: one run processes exactly the armed ids; returns 'wave was non-empty'; run_all returns the remaining limit; freed/sentinel slots never appear in a wave.
- weaknesses: Three family copies of the same engine; the return value 'a wave ran' is easily misread; the free list plays no role here so recycling callers must not confuse freed ids with wave ids.

### get_node / get_node_cref  ( rdeps_query.hpp:263 )
- task: Fetches a node by id — by value (whole node including slab header) or by const reference — for inspection in the unsafe variant.
- summary: get_node returns dependency_node_t by copy; get_node_cref returns a const reference. Neither wraps in optional nor checks bounds — udeps' same-named faces return optional / optional_ref_t after is_inbounds.
- contract: IN: i in-bounds — unchecked; OOB indexes the vector (UB). OUT: get_node yields a snapshot copy (immune to later mutation); get_node_cref binds to live storage (invalidated by node-arena growth or slot recycling).
- weaknesses: No optional and no bounds check vs udeps' checked faces — same names, weaker contract; get_node_cref dangles after make_nodes growth or slot recycling.

### node_size_limit / node_count  ( rdeps_query.hpp:267 )
- task: Distinguishes allocated slots (node_size_limit) from live nodes (node_count = slots minus free list) in the recycling variant; loop bounds and capacity checks.
- summary: node_size_limit = m_nodes.size() — every allocated slot including freed ones; node_count = size - m_free_list.size() — live nodes only. udeps' single node_count equals the size; the extra name exists because recycling splits the notions.
- contract: IN: none. OUT: both O(1) reads; node_count <= node_size_limit; freed slots count toward the limit only.
- weaknesses: Two names where sibling variants have one — easy to grab the wrong loop bound; seed_all_nodes walks slots (m_nodes.size()), not live nodes.

### make_edges / make_edge  ( rdeps_query.hpp:279 )
- task: Bulk-inserts fan-out, fan-in, or single edges in the unsafe variant with no failure reporting — contract violations hit the asserts inside make_edge_impl.
- summary: Fan-out keeps udeps' decrementing extra_later hint; fan-in passes constant 0; single reserves 1. All are void and unchecked (no is_inbounds) — udeps' per-id checks and boolean returns are gone.
- contract: IN: every id in-bounds, endpoints non-sentinel, no self-loops (asserted downstream — debug panic / release UB). OUT: k edges recorded and dependents' in-degrees raised; no success signal.
- weaknesses: No return value — callers cannot detect rejection, only crash on the assert; unchecked ids are vector UB.

### make_node  ( rdeps_query.hpp:303 )
- task: Creates one node, reusing a freed slot when available; the workhorse of long-running recycling workloads.
- summary: Pops m_free_list.back(), value-resets that node (default ready, in-degree 0, empty slab) and returns the id; otherwise appends via make_nodes_impl(1). No `complete` flag — always born ready.
- contract: IN: none. OUT: a default-ready node; node_count +1 either way; node_size_limit grows only on the append path; the recycled id equals a previously freed one.
- weaknesses: Recycled ids resurrect previously-seen values — callers holding old node_id_ts see them 'alive' again with no generation marker; no complete-node creation.

### make_nodes  ( rdeps_query.hpp:313 )
- task: Bulk-creates |out_is| nodes mixing fresh appends and recycled slots and reports every id; the batch face of the recycling constructor.
- summary: alloc_size = k - min(free_list, k): the first alloc_size entries of out_is get fresh consecutive ids [old, old+alloc_size); the remainder pop ids from the free list (LIFO) with each node value-reset. Fresh first, then recycled — different from udeps' purely sequential fill.
- contract: IN: out_is writable, length k. OUT: k valid default-ready nodes; out_is fully overwritten; node_count += k; node_size_limit grows by alloc_size only; recycled ids are not consecutive.
- weaknesses: Callers assuming contiguous id ranges break silently on the recycled suffix; LIFO popping emits recycled ids in reverse-of-free order; no complete flag.

### defuse_and_free / defuse_and_yield  ( rdeps_query.hpp:328 )
- task: The two recycling-variant defuse faces: complete-and-recycle a node, or settle it without completing and re-arm it for the next wave.
- summary: defuse_and_free -> defuse_resolution(id, true): complete, walk dependents, return slot+slab to the pools. defuse_and_yield -> defuse_resolution(id, false): defuse to ready and re-arm self into the next wave — the node spins re-triggering until its state changes or the wave limit stops it.
- contract: IN: id armed (passively_triggered) and in-bounds — unchecked; all preconditions of defuse_resolution. OUT: free -> node sentinel-complete and recycled with dependents cascaded; yield -> node ready and queued again, nothing freed.
- weaknesses: and_free collapses udeps' (as_complete, query_me, query_deps) triple into one bool — no independent control; yield can burn a wave limit on an unchanged node; the 'yield' naming is ad hoc vs udeps' flag names.

### seed_all_nodes  ( rdeps_query.hpp:336 )
- task: Arms every currently-triggerable node in the unsafe variant; the bootstrap that starts recycling runs.
- summary: Loops m_nodes.size() (ALL slots, freed included) calling the unchecked query; freed slots are sentinel (not ready) so can_trigger fails — skipped by the encoding, not by special-casing. Returns the seed count.
- contract: IN: none. OUT: the armed count; each armed node actively_triggered and in the apply list; freed, complete and blocked slots untouched.
- weaknesses: The bound is the slot count, so heavy recycling makes the sweep pay for dead slots; the unchecked query inherits its OOB contract.

### is_unresolved / is_failed / view_all_fail_ids  ( rdeps_query.hpp:344 )
- task: Health predicates for the unsafe variant: which nodes are not complete, plus the aggregate fail view over all slots.
- summary: is_unresolved = !is_complete — unchecked. is_failed is a pure alias of is_unresolved (line 349), whereas udeps' is_failed means unrecoverable-or-optional-unresolved — same name, different semantics across sibling variants. view_all_fail_ids is the lazy iota|transform|filter over m_nodes.size() (all slots).
- contract: IN: i in-bounds — unchecked (OOB = vector UB, unlike udeps' fail-safe defaults). OUT: freed slots read complete (sentinel, in-degree 0) so they are excluded; every not-yet-complete live node counts as failed here.
- weaknesses: is_failed silently means 'not done' in this file but 'poisoned' in udeps — the worst kind of cross-variant name reuse; no bounds check.

### get_connections_view / clear  ( rdeps_query.hpp:384 )
- task: Exposes the flat connections arena for inspection, and resets the whole graph — nodes, wave lists, free list and arena — for reuse.
- summary: get_connections_view returns the arena as span<const uintlen_t>; clear asserts !events_running() and empties m_nodes, both wave lists, m_free_list (the rdeps addition) and the connections arena — capacities retained.
- contract: IN: clear requires no wave in flight (asserted). OUT: after clear, node_count = node_size_limit = 0, the free list is gone and the arena empty; all prior node ids and rows invalid.
- weaknesses: Views over the arena dangle after clear; no partial reset (cannot drop just the free list).

### basic_unsafe_uni_dependency_graph_base_t::format_node_state_dot  ( rdeps_query.hpp:214 )
- task: Formats one node's state as a quoted DOT label -- the graphviz dump face of the unsafe unidirectional dependency graph (the recycling variant, node ids reused off a free list). For debug and test output that pastes straight into a dot file.
- summary: Formats the literal "id:{}\n{}": the node's id index and format_node_state_direct_dot()'s state:{}\nin_degree:{} -- the 2-bit state mask printed as its int (0 sentinel, 1 ready, 2 active, 3 passively-triggered) and in_degree, the count of not-yet-defused dependencies -- all wrapped in literal double quotes, the DOT label quoting. Connections are omitted: the DOT edges carry adjacency, where the plain format_node_state twin prints the node's connections span.
- contract: Input: me = a node id; the m_nodes index is read unchecked -- a freed (recycled, sentinel) node still formats, printing state 0. Output: a basic_str_t<version_v> carrying the quoted label; no state changed; const.
- weaknesses: No escaping beyond the wrapper quotes -- a payload that ever grows quote characters would need the caller's escape; state prints as the raw enum int, so the reader must know the mask; a freed node formats happily (its state is sentinel), which can read as a live node in a dump unless state is checked.
