# udeps_query.hpp -- 45 main-born entries
### dependency / dependency_base (const and non-const each)  ( udeps_query.hpp:172 )
- task: Raw node-table access for the hot kernel paths; the bounds-checked faces (get_node) layer above it.
- summary: dependency(me) returns m_nodes[me.index()] as dependency_node_t& (const and non-const); dependency_base(me) reinterprets the same slot as the base subobject (×2). O(1), unchecked.
- contract: requires: me is a live in-bounds node id — operator[] with an invalid id is UB; a default (sentinel) node_id_t indexes at uintlen_t(-1). guarantees: the reference aliases the vector slot; base and derived views address the same node.
- weaknesses: Unchecked by design — every safe face must gate through is_inbounds first; no debug-mode bounds guard.

### prefetch_dependency / prefetch_dependency_base  ( udeps_query.hpp:187 )
- task: Warms a node's cache lines ahead of defuse/query sweeps over the node table.
- summary: Both no-op unless mjz_do_prefetch_v (if constexpr early-return). prefetch_dependency prefetches the base subobject then the derived node; prefetch_dependency_base only the base. O(1). Verbatim duplicated in rdeps_query.hpp:67/75.
- contract: requires: me in bounds. guarantees: no state change; compile-time elimination when prefetch is off.
- weaknesses: None functional; the cross-file duplication is the family copy-paste tax.

### make_resolution_query  ( udeps_query.hpp:201 )
- task: Registers a node for the next resolution wave: flips it to actively-triggered and appends its id to the apply list — the seeding primitive for wave drivers.
- summary: can_trigger() (in-degree 0 and ready) → actively_trigger() + m_apply_list.emplace_back(id.index()), return true; else false with no change. O(1) amortized.
- contract: requires: id in bounds. guarantees: true ⇒ the node is active and has exactly one apply-list entry; false ⇒ untouched; a repeat query on an active node returns false (can_trigger fails).
- weaknesses: None material — the gate itself dedups active nodes.

### defuse_resolution(id, (as_complete, query_me, query_deps))  ( udeps_query.hpp:210 )
- task: The completion kernel: defuses node id, and when as_complete decrements each dependant's in-degree and speculatively triggers the ones reaching zero — the wave engine's inner step.
- summary: Speculatively resizes the apply list (span+1 room when query_deps && as_complete, 220-224) with an RAII shrink to the written prefix (226-234); prefetch batch 8 ahead (235-244); defuse under copy-restore RAII with early-return false on bad state (245-253); then the dependant loop: sentinel dependants take speculative_error('premature completion') (268-269), speculative_dec_degree gates speculative_actively_trigger plus the apply-list commit when query_deps. Apply-list writes ride a raw pointer captured before the resize.
- contract: requires: id in bounds; the node is passively triggered (asserted); dependant ids in the row are valid node indices — junk rows on poisoned nodes break the loop. guarantees: false ⇒ the defuse failed and the node's base state is restored (RAII) with no dependants touched; true ⇒ every ready dependant whose degree hit zero is actively triggered and enqueued, the node itself enqueued iff query_me.
- weaknesses: ~95% duplicated in rdeps_query.hpp:90 with a different failure policy — rdeps asserts false and continues where this early-returns, so the same contract break yields two behaviors; raw-pointer arithmetic into m_nodes.data() (214) where the dependency_base accessor already exists.

### make_node_temp_impl / node_count / make_nodes_impl  ( udeps_query.hpp:281 )
- task: Produces fresh node records (optionally pre-completed sentinels) and the batch resize that plants them — the node allocation path behind make_node/make_nodes.
- summary: make_node_temp_impl: a default node, as_sentinel() when complete. make_nodes_impl: m_nodes.resize(i+count, temp), returns node_id_t(i) — the first new id. node_count: m_nodes.size(). O(k) for the resize.
- contract: requires: nothing. guarantees: new ids occupy [i, i+count); existing nodes and their ids are untouched; pre-completed nodes start as in-degree-0 sentinels (is_complete true).
- weaknesses: Only the first id is returned — the span variant must re-derive the range.

### make_edge_impl2  ( udeps_query.hpp:298 )
- task: The single edge-store primitive: pushes the dependent's id onto the dependency's slab and returns the pre-computed carry flag.
- summary: Copies the dependency node, edge_list_push_back(dep_node, dependent_i.index(), extra_later_dependent), writes the copy back into m_nodes, returns ret untouched — the success/error flag is a parameter computed before the call. O(1) amortized.
- contract: requires: dependency_i in bounds (unchecked operator[]); the flag's meaning is the caller's. guarantees: the edge id lands in the dependency's row unconditionally — a false return does NOT mean the store failed.
- weaknesses: The carry-flag API reads backwards — success is decided before the store is attempted; the unconditional store on error paths is invisible at this layer.

### make_edge_impl  ( udeps_query.hpp:307 )
- task: The edge-contract gate: rejects self-loops, routes the in-degree bump, and poisons premature-completion dependants — the semantics every make_edge/make_edges face rides.
- summary: Self-loop → false. Provider (dependency) sentinel → plain edge, no in-degree bump (already satisfied). Dependent live → inc_degree + edge, true. Dependent sentinel → error('premature completion') returns false BUT the edge is still stored (321-323).
- contract: requires: both ids in bounds. guarantees: true ⇔ the dependent was live and its in-degree bumped; a completed provider's edge is stored but never counts toward resolution; a sentinel dependent is poisoned unrecoverable AND keeps the edge as a junk row.
- weaknesses: Storing the edge on an already-poisoned node is defensible but undocumented; the family contract is asymmetric — rdeps asserts where this returns false.

### edge_reserve_impl / reserve_impl / reserve_per_node / reserve  ( udeps_query.hpp:326 )
- task: Capacity faces for pre-sized graphs: arena headroom per upcoming edge batch, node/apply vector capacity, and the per-node growth heuristic.
- summary: edge_reserve_impl → reserve_edge_list (the *2+2 arena heuristic). reserve_impl: nodes/applied/apply reserve(1+node_estimate), arena reserve_connections_list(node_estimate+edge_estimate) — NO doubling, one stored row per edge. reserve_per_node → edge_reserve_all; reserve → reserve_impl. O(n) vector reserves.
- contract: requires: estimates are hints, not caps. guarantees: after reserve, inserting node_estimate nodes and node_estimate+edge_estimate edge slots stays off realloc; the heuristic persists until changed or clear().
- weaknesses: Nothing functional — thin delegation faces; the estimate arithmetic differs from the bidirectional twin and is easy to mis-copy.

### format_node_state / format_node_state_dot / events_running  ( udeps_query.hpp:339 )
- task: Renders one node's state for debugging (plain and dot dialects) and reports whether a resolution wave is mid-flight.
- summary: format_node_state: '[id({}),{}]' + 'state({}),in_degree({}),connections({})' carrying the live connections span. format_node_state_dot: id/state/in_degree only. events_running: !m_applied_list.empty(). O(deg)/O(1)/O(1).
- contract: requires: me in bounds (unchecked — dependency(me)). guarantees: fresh basic_str_t allocations; junk rows render whatever ids they hold; events_running is one load with no side effects.
- weaknesses: The format family is cloned across deps/udeps — two copies of the same literals; O(deg) allocations per call make it debug-only material.

### run_resolution_queries  ( udeps_query.hpp:359 )
- task: Drives one resolution wave: passively latches the executed ids, hands the wave view to the callback, reports whether another wave is pending — the outer loop of event-driven resolution.
- summary: Asserts !events_running; RAII-clears m_applied_list on exit; swap(applied, apply); passively_trigger every latched id; invoke fn over the id view; return events_running(). Same driver as deps_query.hpp:447 minus its both-directions assert.
- contract: requires: no wave in flight (asserted — waves do not nest); fn accepts node_id_view_t_ by value and is noexcept (static_assert'd). guarantees: latched ids are passive while fn runs; the applied list is empty on return; the return value says whether fn queued another wave.
- weaknesses: Third near-verbatim copy of the driver across the family (deps:447, rdeps:226) — a dedup miss; an empty fn turns every wave into a no-op the caller must break.

### operator<<  ( udeps_query.hpp:389 )
- task: Prints the whole graph as dot to an iostream — the quick-inspection face for debug builds.
- summary: Exists only under #if MJZ_WITH_iostream; streams obj.format_graph_dot() with the default name and style. O(V+E).
- contract: requires: nothing beyond the dot formatter's own contract (nodes addressable). guarantees: output identical to format_graph_dot()'s default-arguments call.
- weaknesses: Pulls iostream into the TU when the macro is on — compile-time cost; no stream state handling.

### get_node / get_node_cref  ( udeps_query.hpp:405 )
- task: Safe node reads for external inspection: an optional by-value copy or an optional const-reference view, empty on out-of-bounds ids.
- summary: get_node: std::optional<dependency_node_t> — is_inbounds gate then m_nodes[i.index()] by value (the slab descriptor travels with the copy, aliasing the live arena). get_node_cref: optional_ref_t — same gate, no copy. O(1).
- contract: requires: nothing — the gate handles any id, including the default sentinel. guarantees: empty ⇔ the id is out of bounds; a by-value copy's descriptor stays meaningful only until that node's slab is deleted/recycled — slot recycling then reads junk.
- weaknesses: The by-value face copies the whole node per call; a copied descriptor aliases the arena and goes stale after the node's slab is recycled.

### format_graph_state / format_graph_dot ×2  ( udeps_query.hpp:419 )
- task: Whole-graph rendering: one state block per node, plus dot output (default or caller style) for visualization.
- summary: format_graph_state: format over iota | transform(format_node_state) — one block per node. format_graph_dot(name) defaults the style; format_graph_dot(name, style) emits 'digraph name { style nodes+edges }' with per-connection 'itxt -> dependent;' lines. Near-verbatim of deps_query.hpp:623-669 — only the direction indexing differs (uni has one).
- contract: requires: nodes addressable by construction (dependency() is unchecked inside the transforms). guarantees: every node in [0, node_count) renders exactly once; edges render only for live rows — junk rows render junk ids.
- weaknesses: The pair is a clone of deps_query.hpp:623-669 — family duplication; per-node allocations make it debug-only material at scale.

### make_edges / make_edge  ( udeps_query.hpp:470 )
- task: Inserts one-to-many, many-to-one, or single dependency-to-dependent edges for callers building a DAG incrementally; reports invalid input by return value, never by exception.
- summary: Fan-out decrements the `extra_later` reservation hint per pushed edge so the dependency's slab is sized once; fan-in passes constant 0; single reserves 1. All funnel into `make_edge_impl`'s three dynamic cases: sentinel dependency -> edge stored without an in-degree bump (inert), live dependent -> in-degree incremented, sentinel dependent -> node poisoned unrecoverable and false returned.
- contract: IN: every id in-bounds (per-id check), dependency != dependent (self-loop -> false, no mutation), dependent live or sentinel. OUT: true iff all k edges inserted; on false the already-inserted prefix stays (no rollback); a sentinel dependent is driven unrecoverable via error('premature completion') while its edge is still recorded.
- weaknesses: Mid-batch failure leaves partial mutation — false means 'graph changed anyway'; the boolean conflates out-of-bounds, self-loop and premature-completion; edges accepted from completed dependencies never fire (inert rows in the arena).

### make_node / make_nodes_get_first / make_nodes  ( udeps_query.hpp:508 )
- task: Creates one, a counted run, or a span's worth of nodes and hands back their ids; the append-only counterpart of rdeps' recycling constructors.
- summary: All three delegate to `make_nodes_impl`: default nodes are ready with in-degree 0 (immediately seed-able); `complete=true` marks sentinel, i.e. already `is_complete`. `make_nodes` fills out_is with consecutive ids starting at the old node_count.
- contract: IN: out_is writable, length k. OUT: k nodes appended, ids consecutive [first, first+k); fresh nodes default-ready (state ready_v, in-degree 0, empty edge slab) or complete; slots are never reused or freed in this variant.
- weaknesses: No growth control — resize can reallocate the node arena unless reserve() ran first; make_nodes_get_first forces callers to derive sibling ids themselves.

### query / defuse  ( udeps_query.hpp:528 )
- task: Arms a node into the next resolution wave (query) and settles an armed node, optionally completing it and cascading to dependents (defuse); the public bounds-checked faces of the wave engine.
- summary: `query` = is_inbounds + make_resolution_query: can_trigger -> actively_trigger + apply-list append. `defuse` = is_inbounds + defuse_resolution with the (as_complete, query_me, query_deps) tuple; the defaults complete the node and walk its dependents.
- contract: IN: id in-bounds (else false); query needs can_trigger (in-degree 0 and ready) else false with no mutation; defuse needs the node passively_triggered (post-wave). OUT: query true -> id armed in m_apply_list; defuse true -> node sentinel-or-ready per as_complete, zero-degree dependents actively triggered and armed, sentinel dependents marked unrecoverable.
- weaknesses: Three positional defaulted bools are easy to mis-order; the same names in rdeps_query are unchecked — cross-variant muscle memory invites misuse.

### seed_all_nodes  ( udeps_query.hpp:543 )
- task: Arms every currently-triggerable node into the next wave; the bootstrap for 'run the whole graph' after building or after edits.
- summary: Loops all node ids calling query() and returns the count actually triggered — only ready, in-degree-0 nodes qualify; completed, poisoned or dependency-blocked nodes are skipped silently.
- contract: IN: none. OUT: return = number of nodes now armed in m_apply_list, each actively_triggered; non-eligible nodes unchanged.
- weaknesses: Scalar count only — deps_query's variant returns a 3-tuple (forward/backward/invalid seeds); repeated calls re-scan the whole node arena.

### is_unrecoverable / is_complete / is_unresolved / is_failed / view_all_fail_ids  ( udeps_query.hpp:551 )
- task: Read-only node health for post-run diagnostics and assertions: which nodes are poisoned, fully resolved, still pending, or in the aggregate fail view.
- summary: Predicates over the packed state word: unrecoverable = in-degree>0 and sentinel; complete = in-degree=0 and sentinel; unresolved = not complete; failed = unrecoverable or (unresolved_fail and unresolved). `view_all_fail_ids` is a lazy iota|transform|filter pipeline.
- contract: IN: any id — out-of-bounds maps to unrecoverable=true, complete=false, unresolved=true (fail-safe defaults). OUT: no mutation; predicates read one packed word; the view constructs O(1) and evaluates lazily per traversal.
- weaknesses: OOB inputs fail-safe to true/false instead of erroring — a stale id looks like graph failure, not an id bug; each view dereference re-runs is_failed.

### run_one_callback / run_all_callback  ( udeps_query.hpp:585 )
- task: Drives the wave engine through a user callback that receives the wave's node-id view: one wave, or waves until quiescence under a limit.
- summary: Both forward to run_resolution_queries behind a requires-clause that fn(node_id_view_t_) be noexcept. run_one returns whether the wave was non-empty; run_all decrements limit per executed wave and returns the remainder. The bodies are character-identical in deps_query, udeps_query and rdeps_query.
- contract: IN: fn invocable with the id view, noexcept; graph not mid-wave (asserted !events_running). OUT: one call processes exactly the armed ids — latching them active->passive and invoking fn once — and returns whether any id was armed; run_all returns limit minus waves executed.
- weaknesses: Three family copies must be edited in lockstep; the return value means 'a wave ran', easily misread as 'work remains'.

### get_range_index_view / get_range_id_view / get_connections_view / clear  ( udeps_query.hpp:607 )
- task: Read-only adjacency access for inspection, printing, asserts or CSR conversion: per-node rows of dependent indices or node ids, the raw arena span, and a full reset.
- summary: get_range_index_view yields one span of dependent indices per node; get_range_id_view nests a node_id_t transform per row; get_connections_view returns the whole flat arena; clear asserts !events_running() and empties nodes, both wave lists and the arena. The format hook forwards to format_graph_state().
- contract: IN: clear requires no wave in flight (asserted). OUT: views construct O(1) and stay valid until any mutation (make_edge, make_node, defuse, clear); traversal costs O(V + total row length); clear leaves all vectors empty with capacity retained.
- weaknesses: No generation guard — views dangle silently after arena growth; iterating while mutating is UB by contract, unchecked at runtime.

### uni_dependency_node_base_t::in_degree  ( udeps_query.hpp:44 )
- task: Reads the unsatisfied-provider count — the number every readiness and health predicate on the node consults (can_trigger, is_complete, the speculative kernels). For the wave engine and every state-predicate user.
- summary: The packed word node_in_degree_and_mask carries the in-degree in its high bits and the 2-bit state tag below — in_degree() is the right shift by mask_width_v (2). The count is of unsatisfied dependencies: fresh nodes read 0; make_edge on a live dependent bumps it; the defuse kernel decrements it; an error() poison bumps a complete node's zero up to one so it stops reading complete.
- contract: Input: nothing — any packed word reads, poisoned or mid-flight included. Output: the degree lane as uintlen_t; the tag bits are dropped, never leaked; no state changed.
- weaknesses: The packing is invisible to the reader — degree 0 with tag ready and degree 0 with tag sentinel are different nodes (triggerable vs complete); in_degree alone classifies neither.

### uni_dependency_node_base_t::inc_degree  ( udeps_query.hpp:47 )
- task: Registers one new unsatisfied provider on the node — the bump every make_edge into a live dependent rides. For the edge-build phase before any wave runs.
- summary: Asserts !is_sentinel() (assume-mode — terminal nodes never take degree changes), then adds mask_v+1 (4) to the packed word — exactly one unit in the degree lane — and returns the new in_degree(). make_edge_impl's live-dependent arm is the in-tree caller: the provider edge lands, the dependent's count grows.
- contract: Input: the node must NOT be sentinel — the assert is an assume (release builds trust it); the degree must sit below the lane's top. Output: degree + 1 with the tag lane bit-identical (the addend is lane-aligned, no carry reaches the low bits); returns the new count.
- weaknesses: No cap — a degree at the lane's top wraps the word with the tag intact and the count back at zero; the sentinel ban is an assume, not a check.

### uni_dependency_node_base_t::dec_degree  ( udeps_query.hpp:52 )
- task: Retires one satisfied provider — the plain decrement twin of inc_degree for hand-rolled walkers; the wave kernel itself rides the speculative face. For manual degree arithmetic and the API pair's symmetry.
- summary: Asserts !is_sentinel(), subtracts mask_v+1 (4) from the packed word — one degree unit off, the tag lane untouched — and returns the new in_degree(). No in-tree caller: defuse_resolution decrements through speculative_dec_degree on working copies; this is the direct-mutation face.
- contract: Input: the node must not be sentinel (assume) and must have in_degree() > 0 — nothing floors the count. Output: degree − 1, tag preserved, the new count returned.
- weaknesses: No zero floor — decrementing a degree-0 node wraps the count huge (the node then reads blocked, not crashed); zero call sites in-tree, so drift against the speculative twin would go unnoticed.

### uni_dependency_node_base_t::state  ( udeps_query.hpp:57 )
- task: Reads the 2-bit lifecycle tag — the flavor every predicate on the node is a compare against. For the tag predicates, the printers, and debug.
- summary: node_in_degree_and_mask & mask_v (0b11) cast back to state_mask_e — the four-value lifecycle: sentinel_v (0, terminal), ready_v (1, fresh/waiting — the default init), active_v (2, queued in the apply list), passive_v (3, mid-wave, defuse-able). The degree lane above never bleeds into the tag, and set_state is the only writer, so the cast always lands in the four-value space.
- contract: Input: nothing. Output: one of the four enum values — always well-formed; pure.
- weaknesses: The raw enum integer — the printers render intlen_t(state()), a number the reader maps by hand; the deps family has a state_to_str hook, this header does not.

### uni_dependency_node_base_t::set_state  ( udeps_query.hpp:60 )
- task: Overwrites the lifecycle tag without disturbing the degree — the primitive every state transition (trigger, demote, poison, complete) routes through. For the transition methods and the completion factory.
- summary: Clears the tag lane (word &= ~mask_v) then ORs the new tag in — two masks, one OR; the degree lane rides untouched. The callers cross-check with the tag predicates — actively_trigger asserts can_trigger before and is_actively_triggered after; passively_trigger and as_sentinel carry the same assert pair.
- contract: Input: s must be one of the four state_mask_e values — nothing validates it; the parameter type trusts the caller, and a cast carrying bits above mask_v smears them into the degree lane. Output: tag == s, degree unchanged; void.
- weaknesses: No transition validation — set_state(ready_v) on a poisoned node launders it back to waiting; the guard duty sits with the callers' asserts, not the primitive.

### uni_dependency_node_base_t::is_sentinel  ( udeps_query.hpp:65 )
- task: The terminal-tag test — one compare splitting finished-or-poisoned from in-flight. For the health predicates and make_edge_impl's edge gates.
- summary: state() == sentinel_v — the tag's zero value. Terminal is two different nodes: degree 0 → complete, degree > 0 → unrecoverable; is_sentinel is the shared tag test and the degree does the split. Fresh nodes are never sentinel (default {ready_v}); the tag is entered only by as_sentinel, error(), and defuse's completed arm.
- contract: Input: nothing. Output: true iff the tag is sentinel; pure.
- weaknesses: Terminal alone is ambiguous — callers wanting the complete/unrecoverable split must add the degree leg (is_complete / is_unrecoverable own that).

### uni_dependency_node_base_t::is_ready  ( udeps_query.hpp:66 )
- task: The fresh/waiting tag test — can_trigger's second leg and the make-node default's signature. For query gates and builder assertions.
- summary: state() == ready_v — the state every node is born with (node_in_degree_and_mask{ready_v}: degree 0, tag ready) and the state an incomplete defuse restores (the node-level defuse(false) flips passive back to ready). A ready node with degree 0 is immediately triggerable; a ready node with degree > 0 is waiting on providers — both are waiting-face nodes, only the count differs.
- contract: Input: nothing. Output: true iff the tag is ready; pure.
- weaknesses: Ready says nothing about the degree — the two-leg gate (can_trigger) is the one that classifies; a laundered node (unguarded set_state) would read ready too.

### uni_dependency_node_base_t::is_passively_triggered  ( udeps_query.hpp:67 )
- task: The mid-wave tag test — the defuse precondition's predicate. For the wave contract checks and fuzz assertions.
- summary: state() == passive_v — set by run_resolution_queries on every queued id (the demote loop, active → passive, line 370) before the user callback runs; the node-level defuse asserts is_passively_triggered — only passive nodes defuse (the s35 fuzz comment spells the contract). After the callback, a completed defuse leaves sentinel; an incomplete one leaves ready.
- contract: Input: nothing. Output: true iff the tag is passive; pure.
- weaknesses: The tag cannot say which wave queued it or whether the callback already observed it — that bookkeeping lives in the graph's applied/apply lists, not the node.

### uni_dependency_node_base_t::is_actively_triggered  ( udeps_query.hpp:70 )
- task: The queued tag test — the node's half of the in-the-apply-list handshake. For the wave driver and duplicate-query rejection.
- summary: state() == active_v — latched by actively_trigger when a query is accepted; the node sits in m_apply_list awaiting the wave's demote. A second can_trigger on an active node fails (the gate demands ready), so the tag itself is the re-query lockout; the assert pair in actively_trigger and passively_trigger cross-checks it in debug.
- contract: Input: nothing. Output: true iff the tag is active; pure.
- weaknesses: The tag says queued but not where — the id's slot in the apply list is the graph's record; an ungated re-latch through actively_trigger would queue the id twice under one tag.

### uni_dependency_node_base_t::can_trigger  ( udeps_query.hpp:73 )
- task: The query gate — the yes/no every query(id) / seed_all_nodes() consults before latching active. For the resolution engine's entry step and the speculative trigger's gate.
- summary: operator_and(!in_degree(), is_ready()) — the branchless AND (bool(int(a) & int(b)), both operands always evaluated, no short-circuit): true iff the unsatisfied-provider count is zero AND the tag is ready. Degree-0 ready nodes pass immediately (the fresh no-provider face); degree > 0 or any non-ready tag fails — waiting, already queued (active/passive), or terminal (sentinel, either flavor).
- contract: Input: nothing. Output: the conjunction; pure — the trigger writes live in actively_trigger, never here.
- weaknesses: Evaluate-both would price a side-effecting operand — the operands are pure reads here, so the idiom only reads odd; a degree-0 passive node mid-wave is not triggerable through this face by design.

### uni_dependency_node_base_t::is_complete  ( udeps_query.hpp:76 )
- task: The fully-resolved predicate — the success face of the whole protocol. For post-run audits (graph-level is_complete(i)) and the fuzz completion rounds.
- summary: operator_and(!in_degree(), is_sentinel()) — terminal tag AND zero degree: every provider defused, the node retired. The dual of is_unrecoverable (degree > 0 sentinel — the poison face); together the two split the sentinel tag by degree. Entered by the completion factory (make_node(true) → fresh sentinel, degree 0) and defuse's completed arm (passive → sentinel with the count already at zero).
- contract: Input: nothing. Output: true iff degree-0 sentinel; pure.
- weaknesses: A zero-degree sentinel is trusted — error() deliberately bumps a complete node's degree to one so this predicate flips false; any path that landed sentinel without the degree bookkeeping would read complete spuriously.

### uni_dependency_node_base_t::actively_trigger  ( udeps_query.hpp:83 )
- task: The ignite step — latches active on a triggerable node; make_resolution_query's second act after the can_trigger gate. For the query engine.
- summary: Asserts can_trigger() (assume-mode), set_state(active_v), asserts the new tag — one word write wrapped in an invariant pair. The tag moves ready → active; the caller separately appends the id to m_apply_list (make_resolution_query, line 206) — the tag and the list slot are the two halves of the queue handshake.
- contract: Input: can_trigger() must hold — the assert is an assume; triggering a waiting, queued, or terminal node is UB by contract. Output: tag == active_v, degree untouched (zero by the gate); void.
- weaknesses: No internal gate — correctness rides the caller's can_trigger check (the engine always pays it first); a re-trigger on an active node would silently re-latch, double-queueing the id in the apply list.

### uni_dependency_node_base_t::speculative_dec_degree  ( udeps_query.hpp:88 )
- task: The gated decrement — retires one satisfied provider on a working copy with the execute flag as write-back gate. For defuse_resolution's dependant sweep (the copy-modify-commit pipeline).
- summary: execute &= !is_sentinel() — terminal dependants kill the run; then the packed word loses mask_v+1 (4) iff execute — bit_branchless_teranary(execute, mask_v+1, uintlen_t()) — a branchless subtract-by-select; returns in_degree() — the post-decrement count when the gate held, the untouched count when it did not (the caller folds the return with &=, so the inert face never propagates). defuse_resolution chains it: execute &= speculative_dec_degree(execute) == 0 — the zero-crossing test that arms the trigger.
- contract: Input: execute — the run flag, passed by reference and ANDed with !is_sentinel(); the node is the caller's working copy (the live node is written back only on commit). Output: degree − 1 iff the gate held, the gate flag updated in place, the return the current degree either way.
- weaknesses: The return is the un-decremented degree when the gate killed the run — a caller reading it as the new count without folding the flag lies to itself; no zero floor — the gate chain, not this primitive, owns the underflow discipline.

### uni_dependency_node_base_t::speculative_actively_trigger  ( udeps_query.hpp:95 )
- task: The gated ignite — flips the node (the defused node under query_me, each dependant under query_deps) to active iff the caller's flag and can_trigger both hold; the return is the commit count. For defuse_resolution's apply-list bump pointer.
- summary: execute &= can_trigger() — the gate; set_state(bit_branchless_teranary(execute, active_v, state())) — the branchless flip: active when the gate held, the tag unchanged otherwise; returns execute. Both call sites use the return as the bump-pointer step — the id slot pre-written at *apply_list_ptr is counted (apply_list_ptr += …) only when the flip actually landed: reserve the slot, pay for it iff the enqueue happened.
- contract: Input: execute — the caller's run flag; the node is a working copy. Output: tag == active_v iff execute-in AND can_trigger; the return is the conjunction — true ⇔ the flip landed and the slot is committed.
- weaknesses: A false return leaves the pre-written id slot sitting in the reserved apply-list storage — only the bump pointer's discipline and the RAII shrink keep it from leaking into the next wave; the ungated re-latch hazard of actively_trigger applies equally when execute misreports.

### uni_dependency_node_base_t::speculative_error  ( udeps_query.hpp:100 )
- task: The gated premature-completion poison — marks a dependant that cannot legitimately take the defuse as unrecoverable, on a working copy. For defuse_resolution's dependant sweep.
- summary: The packed word gains mask_v+1 (4) iff operator_and(execute, !in_degree()) — a complete-looking degree-0 node gets bumped to one so it stops reading complete; the tag goes sentinel iff execute — bit_branchless_teranary both times; returns !execute — the inverted continuation flag (true = no error, the sweep carries on). The second parameter is a dead tag — the call site passes "premature completion" — read by nobody. defuse_resolution arms it with the dependant's is_sentinel(): a dependant already terminal when its provider completes ends unrecoverable.
- contract: Input: execute — the run flag (the call site passes the dependant's own is_sentinel()); the tag parameter is documentation-only. Output: sentinel tag + degree ≥ 1 (is_unrecoverable) iff execute held, the copy otherwise; the return is the NEGATION of the gate — an ok flag, not the execute flag.
- weaknesses: The dead message parameter and the inverted return (true = fine) — the sibling error(auto&&) answers false-always instead, so the family's two poison faces disagree on polarity; the caller must remember the flip.

### uni_dependency_node_base_t::passively_trigger  ( udeps_query.hpp:107 )
- task: The wave demote — moves every queued node active → passive before the user callback runs; run_resolution_queries' pre-callback step. For the wave engine.
- summary: Asserts is_actively_triggered() (assume-mode), set_state(passive_v), asserts the new tag — the mirror of actively_trigger's assert pair. The driver applies it to every id in the swapped applied list (line 370), unfiltered — every applied id is active by construction; the protocol reads query latches active, the wave demotes to passive, defuse accepts only passive (the node-level defuse asserts it).
- contract: Input: the node must be actively triggered — an assume; demoting a ready or terminal node is UB by contract. Output: tag == passive_v, degree untouched; void.
- weaknesses: No was-active report — the deps twin (directed_state_space_t::passively_trigger) hands back the demote-happened bit; this one is void, so a corrupted list entry's state goes unseen.

### uni_dependency_node_base_t::as_sentinel  ( udeps_query.hpp:112 )
- task: The healthy retirement flip — lands the sentinel tag on a non-poisoned node; the completion factory's one step. For make_node(true)/make_nodes(complete) and the recycling variant's node factories.
- summary: Asserts !is_unrecoverable() (assume — the poisoned face, degree > 0 sentinel, must not be laundered back through here), then set_state(sentinel_v) — the degree lane rides untouched. make_node_temp_impl calls it on a fresh degree-0 node: born sentinel + zero = complete; make_nodes_impl stamps whole batches that way (the pre-resolved nodes incremental graphs seed with).
- contract: Input: the node must not be unrecoverable — an assume; a ready or passive node with live degree is NOT banned by the assert — flipping it lands sentinel + degree > 0 = unrecoverable, the caller's responsibility. Output: tag == sentinel_v, degree unchanged; void.
- weaknesses: The gate bans only the unrecoverable face — a live-degree node flips to unrecoverable silently (no can-trigger or zero-degree check); no return — success is silent.

### uni_dependency_node_base_t::error  ( udeps_query.hpp:116 )
- task: The unconditional poison — retires a node as unrecoverable and answers false; make_edge_impl's premature-completion arm. For the edge gates.
- summary: If the degree is zero the packed word gains mask_v+1 — one — the bump that stops a complete node from reading complete; then set_state(sentinel_v); returns false — always, the failure convention (make_edge_impl propagates the bool straight out as its own). Post-state: sentinel + degree ≥ 1 = is_unrecoverable. The parameter is a dead message tag — the call site passes "premature completion" — read by nobody.
- contract: Input: the message argument is documentation-only; any node state is accepted — no gate, this is the unconditional face next to speculative_error's gated one. Output: tag == sentinel_v, degree + 1 iff it was zero; the return is false — every call.
- weaknesses: The always-false return and the dead message parameter invite misuse as a diagnostic that never diagnoses (the family's voice — base_state_space_t::error carries the same judgment); not idempotent in degree — a node already at degree > 0 keeps its count.

### uni_dependency_node_t::format_node_state_direct  ( udeps_query.hpp:134 )
- task: Renders one node's plain debug line — state, degree, and the dependent-id row against a caller-supplied arena span. For the graph-level format_node_state(me) and the node's own {} format face.
- summary: One format call over the compile-time literal "state({}),in_degree({}),connections({})" — intlen_t(state()) (the raw tag number), in_degree(), and this->get_connections(connections_list_) — the base_edges_ids_t slab descriptor resolves the dependent-id row against the passed span; a junk or out-of-arena descriptor answers the empty span (get_connections' has_inside guard) and the field prints empty. The span parameter decouples the printer from the graph: format_node_state passes the live arena (m.m_connections_list converts to the span through base_edge_connections_list_t's conversion operator), the node's basic_format_specs_formatted_pv_fn_ passes {} — the connections field prints from an empty span.
- contract: Input: connections_list_ — the caller's arena view (the graph's, or empty); a descriptor outside the span's bounds degrades to the empty row, never an OOB read. Output: a fresh basic_str_t<version_v>; no mutation; constexpr and noexcept.
- weaknesses: Near-verbatim sibling copies (deps_query.hpp's five-field directed variant, the rdeps twin) must be edited in lockstep; the state prints as a bare number — no state_to_str face in this header, unlike the deps family's printers.

### uni_dependency_node_t::format_node_state_direct_dot  ( udeps_query.hpp:142 )
- task: The graphviz label body — the two-field, row-free node line for dot dumps. For format_node_state_dot(me), which quotes it with the id.
- summary: One format call over "state:{}\nin_degree:{}" — intlen_t(state()) and in_degree() — a two-line label; the connections row is deliberately absent (the graph's dot face composes '"id:{}\n{}"' around it, and format_graph_dot chains the per-node ' -> ' edge tuples off the same fields). Every field is O(1) — the dot dialect never walks the row.
- contract: Input: nothing beyond the node word — the method takes no span at all. Output: a fresh basic_str_t<version_v>, unquoted (the caller adds the quotes); no mutation; constexpr and noexcept.
- weaknesses: The bare-number state face again — a dot reader maps 0..3 to sentinel/ready/active/passive by hand; the two-line label is fixed, no field selection.

### basic_uni_dependency_graph_base_t::get_node_cref  ( udeps_query.hpp:411 )
- task: The non-copying bounds-checked node read — an optional const reference into the node table. For scan loops and external inspection next to the copying get_node.
- summary: optional_ref_t<const dependency_node_t> — the is_inbounds gate, then a reference into m.m_nodes[i.index()]; an out-of-bounds id (including the default sentinel id, value uintlen_t(-1)) answers the empty jack. The caller reads the node in place — usage_recycle greps rows as get_node_cref(id).get_connections(get_connections_view()), the slab descriptor resolving against the live arena without copying the node record.
- contract: Input: any id — the gate is the point. Output: empty ⇔ out of bounds; a non-empty jack aliases the live table — the reference dangles on the next m_nodes growth (make_nodes_impl's resize relocates the vector) or clear(); no state changed.
- weaknesses: The jack's lifetime is the table's — holding it across make_node/make_nodes growth is dangling UB; the empty jack's dereference is asserted (optional_ref_t's value/operator* assume), not checked.

### basic_uni_dependency_graph_base_t::view_all_fail_ids  ( udeps_query.hpp:574 )
- task: The post-run failure view — every failing node id, lazily; the report sweep over a finished graph. For user-facing fail dumps (usage_recycle's fail loops) and completion audits.
- summary: A C++20 pipeline: std::views::iota(0, node_count()) | transform(to node_id_t) | filter(is_failed(i, unresolved_fail)) — is_failed = is_unrecoverable(i) || (unresolved_fail && is_unresolved(i)), each leg a fail-safe bounds check plus one packed-word read. The default (false) lists only poisoned nodes; true adds every not-yet-complete node — the unresolved-counts-as-failure audit mode. Nothing evaluates at construction — the ids stream in ascending index order when iterated.
- contract: Input: unresolved_fail — the audit flag (default false). Output: a lazy view capturing this and the flag; elements are node_id_t in ascending index order; the view is valid while the graph is unchanged — no make_node/make_edges/clear mid-iteration.
- weaknesses: Each traversal re-runs the predicate per node — repeated sweeps pay O(V) every time; the iota bound snapshots node_count() at construction while the filter re-reads the live count — a graph that shrinks mid-iteration (the recycling variant frees nodes) leaves stale ids classifying through the fail-safe true arm.

### uni_dependency_node_t::basic_format_specs_formatted_pv_fn_  ( udeps_query.hpp:54 )
- task: The presentation-value hook for the unidirectional dependency node -- what the byte_str formatting machinery calls to print one.
- summary: Returns the node word ( the packed degree/state view ) for the formatter.
- contract: Input: the formatting context ( ignored ). Output: the packed node word.
- weaknesses: The packed word prints raw -- decoding is the reader job.

### basic_uni_dependency_graph_base_t::format_graph_state  ( udeps_query.hpp:419 )
- task: The whole-graph state string -- every node line formatted and joined ( the state dumps + the dot bodies ).
- summary: Folds format_node_state over the node ids and joins the lines.
- contract: Input: the graph. Output: the joined node-state text.
- weaknesses: Linear in nodes with the format cost dominating.

### basic_uni_dependency_graph_base_t::format_node_state  ( udeps_query.hpp:340 )
- task: The one-node state line -- the state + the degree words the format_graph_state fold rides ( for the dumps ).
- summary: Formats the node id line with its state words through the operator_fmt literals.
- contract: Input: the node id. Output: the one-node state text.
- weaknesses: The format machinery cost dominates at scale.
