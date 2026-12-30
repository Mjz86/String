# deps_query.hpp -- 54 main-born entries
### state_to_str_impl_  ( deps_query.hpp:38 )
- task: Uniform name source for dependency states in debug output — prefer the ADL hook, fall back to the raw number; the hook every deps formatter rides.
- summary: constexpr if-constexpr dispatch: when `state_to_str(e)` is valid and returns a basic_format_specs_formatted_c, return it; otherwise return to_underlying(e) — the integer.
- contract: Input: e satisfies dependency_state_c — an enum whose to_underlying is noexcept and unsigned. Output: decltype(auto) — the hook's formatted value or the underlying integer; pure, noexcept.
- weaknesses: A hook returning a non-formatted type silently falls back to the number — no diagnostic.

### base_state_space_t::is_asleep  ( deps_query.hpp:58 )
- task: Classifies the state pair as the quiescent waiting class — the leftover bucket of the four-way state partition.
- summary: !( !is_incomplete() || is_triggered() || is_unrecoverable() ) — by De Morgan: incomplete && !triggered && !unrecoverable; the inline comment documents the full lattice (unrecoverable = error latch, !incomplete = success latch, triggered active = in-degree-zero fire, triggered passive = defuse-pending, asleep = none of the above).
- contract: Pure field read against max_invalid_state_v. Output: true iff the node still waits — incomplete, no latch fired.
- weaknesses: The comment's 'non of the above' typo is the only blemish; the class is a derived leftover — reading the formula is mandatory, not the name alone.

### base_state_space_t::is_unrecoverable  ( deps_query.hpp:68 )
- task: Fatal-latch test — the fail-fast guard of the whole deps family.
- summary: (max_invalid_state_v <= current || max_invalid_state_v < trigger) && is_incomplete() — an invalid current or an out-of-range trigger, while still incomplete, latches forever as error.
- contract: Pure read. Output: true = latched fatal — distinct from the resolved terminal {M, M} pair, which is inert, not failed; no state change.
- weaknesses: The trigger > M arm is subtle: a trigger beyond the invalid boundary alone poisons an otherwise-valid pair.

### base_state_space_t::is_incomplete  ( deps_query.hpp:73 )
- task: Liveness test — can the state still move; the engines' not-done-yet bit.
- summary: std::min(trigger, current) < max_invalid_state_v — true while either field sits below the invalid boundary; false is the 'latch forever success' terminal.
- contract: Pure read. Output: true = the value can still change.
- weaknesses: none material.

### base_state_space_t::is_triggered  ( deps_query.hpp:77 )
- task: Gate-reached test — did the progress level pass the node's trigger.
- summary: trigger <= current && current < max_invalid_state_v — the latch the inline comment names 'a latch state': the trigger level was reached while the value stayed valid.
- contract: Pure read. Output: true = the gate latched reached; the active/passive flavor is the directed subclass's tag business, not this predicate's.
- weaknesses: No active/passive flavor here — the base space carries no tag.

### base_state_space_t::canonicalize  ( deps_query.hpp:80 )
- task: Repairs an out-of-range pair into a representable one — for loading raw or merged state values.
- summary: current = min(M, current); trigger = min(unrecoverable ? trigger : max(trigger, current), M) — a pair past M collapses toward the resolved terminal, a passed gate raises trigger to current, an already-unrecoverable node keeps its trigger (clamp only).
- contract: Input: any states_e values — junk tolerated, silently repaired. Output: current <= M and trigger <= M; trigger >= current unless the node was unrecoverable before the call; idempotent with {M, M} as the fixed point.
- weaknesses: Silent repair instead of a report — junk input leaves no trace; a trigger above M survives as M rather than fully normalizing.

### base_state_space_t::operator==  ( deps_query.hpp:88 )
- task: Value equality for the two-field state pair — for tests, lookups, and the copy-compare idiom the branchless selects rely on.
- summary: Defaulted operator== — memberwise comparison of current and trigger.
- contract: Pure. Output: true iff both fields equal; no hidden state.
- weaknesses: none material.

### base_state_space_t::refresh  ( deps_query.hpp:89 )
- task: Monotone merge of a provider's new state into this record — the progress gate every directed update rides.
- summary: Adopts fresh whole when fresh.current >= me.current; a regression (fresh.current < me.current) selects the error-latched copy; an already-unrecoverable me stays unchanged — the latch. Returns !is_unrecoverable() of the committed state.
- contract: Input: fresh — the provider's new pair (any values; junk tolerated). Output: *this = fresh on no-regression; = {trigger = M-1, current = M} on regression; unchanged if already unrecoverable. Return false iff the result is unrecoverable.
- weaknesses: The bad branch's value is produced by std::ignore = cpy.error('...') on a throwaway copy — hard to read, and the message argument is dead in every use; the error copy is built unconditionally.

### base_state_space_t::error  ( deps_query.hpp:98 )
- task: The fatal latch setter — poisons the node forever; every protocol violation routes here.
- summary: Writes trigger = M-1 and current = M, returns false; the comment spells the hazard — A then B solved, then A changed under B's feet after the readiness signal was already sent.
- contract: Input: the message argument is read by nobody — documentation only. Output: post-state is_unrecoverable() == true; returns false; idempotent.
- weaknesses: The always-false return and the dead message parameter invite misuse as a diagnostic that never diagnoses.

### base_state_space_t::basic_format_specs_formatted_pv_fn_  ( deps_query.hpp:107 )
- task: The formatted-protocol hook — lets any base_state_space_t print through the repo-wide format machinery.
- summary: Returns state_to_str_impl_<version_v>(current) — the ADL hook's name or the number; the specs argument is ignored.
- contract: Input: the ignored formatting-specs protocol argument. Output: the printable form of current; pure.
- weaknesses: Prints only current — trigger and the directed fields need the subclass's formatter.

### directed_state_space_t::refresh_dependency_triggers  ( deps_query.hpp:130 )
- task: Dependent-side update on a provider's state growth — the per-edge step of the in-degree propagation the resolution waves run (Kahn-style).
- summary: Validates the provider's old-to-fresh transition on a throwaway copy (bad = that refresh fails), ORs in the regressions fresh.current < me.trigger || me.trigger <= old.current, then decs the in-degree on the good copy; bad shapes leave *this untouched (cme). Returns !bad && good — the transition stayed legal and the in-degree just completed.
- contract: Input: old/fresh — the provider's before/after base states; *this holds consistent in-degree bookkeeping. Output: on the legal path active_connections advances (good = it reached connection_count); on any bad shape the node is unchanged; return false on either failure.
- weaknesses: The refreshed value t is computed then discarded — reads like a missing store until the failure-bit role is seen; the OR-chain correctness is non-obvious; several whole-node copies per call.

### directed_state_space_t::can_trigger  ( deps_query.hpp:140 )
- task: The wave admission test — may this node actively fire now.
- summary: operator_and chain: !unrecoverable && !triggered && active_connections == connection_count && is_incomplete() — all dependencies arrived and no latch blocks.
- contract: Pure read. Output: true iff every connection is active and the node is still movable.
- weaknesses: Trusts the active_connections bookkeeping — no internal consistency check against connection_count.

### directed_state_space_t::refresh_dependency_defuse  ( deps_query.hpp:147 )
- task: Dependent-side update when a provider defuses — pays back the finished edge's in-degree credit; the defuse wave's per-edge step.
- summary: Three-way branchless merge over precomputed copies: bad = fresh.is_unrecoverable() (keep cme); lessme = the in-degree-decremented copy; badme = the error-latched copy; selects — fresh.current < me.trigger ? me : lessme, then baded (fresh.current < me.current) ? badme, then !fresh.is_incomplete() ? lessme. Returns !(bad || baded).
- contract: Input: fresh — the provider's post-defuse base state. Output: an unrecoverable fresh leaves the node untouched and answers false; a regression latches the error and answers false; a complete fresh advances the in-degree; return false only on bad or baded.
- weaknesses: Four node copies per call; dec_zero_in_degree's return on lessme is discarded — its triggered flag is silently dropped in that arm; the select chain must be read thrice to trust.

### directed_state_space_t::make_dependency  ( deps_query.hpp:164 )
- task: The state-space half of edge creation — the contract check the directed graph's make_edge_impl2 routes through before pushing the edge.
- summary: Ladder: unrecoverable provider -> false (MJZ_MOSTLY_UNLIKELY); complete provider -> dec in-degree, true; provider behind the consumer's current -> error latch, false; provider below trigger -> true (edge stays pending, no dec); otherwise dec and true.
- contract: Input: fresh — the provider's base state at edge time. Output: true = edge accepted with the in-degree bookkeeping updated when owed; false = rejected — the provider was unrecoverable, or this node is now error-latched.
- weaknesses: The family is asymmetric — the uni variant's edge creation has no state-space gate, so error contracts differ per variant; the pending-vs-satisfied dec split must be memorized.

### directed_state_space_t::is_actively_triggered / is_passively_triggered  ( deps_query.hpp:183 )
- task: Flavor test on the trigger tag — distinguishes the in-degree-zero fire from the defuse-pending latch; the wave bookkeeping reads it.
- summary: active_connections == active_trigger_tag_v (uintlen_t(-1)) for the active flavor, == passive_trigger_tag_v (-2) for the passive one — each with a comma-and-true asserts(this->is_triggered()) consistency check.
- contract: Pure read. Output: true iff the tag is latched; the assert cross-checks the state predicate in debug builds.
- weaknesses: Sentinel values smuggled through a counter field — a corrupted count aliases a tag; the comma-and-true assert-as-expression idiom is unusual.

### directed_state_space_t::actively_trigger  ( deps_query.hpp:191 )
- task: Latches the fired-by-in-degree-zero flavor — the resolution query engine's ignite step.
- summary: Writes the active tag (active_connections = -1) and raises trigger to current — two stores, unconditional.
- contract: Input: none. Output: is_actively_triggered() true and is_triggered() true (trigger == current); no internal guard — correctness rides the caller's can_trigger gate.
- weaknesses: No internal guard — calling it on an unrecoverable node still overwrites the fields.

### directed_state_space_t::passively_trigger  ( deps_query.hpp:196 )
- task: Demotes active to passive before the user callback runs — the wave step of run_resolution_queries.
- summary: If the node is actively tagged, swaps the tag to passive; returns whether it was active.
- contract: Input: none. Output: active_connections = -2 iff it was -1 (a non-active node is untouched); return = was-active.
- weaknesses: A sleeping node is a silent no-op returning false — callers must not read that as an error.

### directed_state_space_t::get_passive_trigger  ( deps_query.hpp:203 )
- task: Reads the latched trigger of a passive node — what it waits to defuse on.
- summary: optional<states_e>: the trigger value iff passively tagged, else nullopt — via a typed bit_branchless_teranary select.
- contract: Pure read. Output: engaged only in the passive flavor.
- weaknesses: none material.

### directed_state_space_t::defuse  ( deps_query.hpp:208 )
- task: Closes one event round on the node and re-arms it — the defuse wave's post-callback step.
- summary: bad = fresh.is_triggered() — defusing an ignited provider is the protocol error the comment spells (an ignite must call defuse before the node or its dependencies update); the good copy resets active_connections = 0 then refreshes by fresh (the regression rule still latches); the error copy (mer) is built unconditionally; the select commits. Returns !bad && good.
- contract: Input: fresh — the new base state to adopt. Output: on !bad the in-degree credit is returned (active_connections 0) and the state merged; on bad the node is unchanged; return false iff fresh was triggered or the refresh latched.
- weaknesses: The error copy and its long dead message string are built on every call, good path included.

### dec_zero_in_degree  ( deps_query.hpp:222 )
- task: Advances one node direction's in-degree count toward the Kahn-style readiness test; called by dependency registration and defuse propagation to decide that a node can trigger.
- summary: Increments active_connections and returns true iff the node was not already triggered and the counter reached connection_count() (in-degree zero, all dependencies satisfied). A triggered node is left bit-identical (branchless select restores the copy).
- contract: Requires the node not be triggered (else no-op, false) and the counter not hold the latch tags uintlen_t(-1)/(-2) that triggered nodes carry. Output: active_connections grows by one and is reset only by defuse; the return value is the in-degree-zero verdict.
- weaknesses: Name says dec but the counter increments — readers from counting-down conventions misread it. Silently no-ops on triggered nodes instead of asserting.

### format_node_state_direct / format_node_state_direct_dot  ( deps_query.hpp:230 )
- task: Builds a per-direction debug string for one node state, for humans inspecting a wave; used by the graph-level node printers.
- summary: Formats 'current({}),trigger({}),active({}),needed({}),connections({})' via fmt_litteral_ns::operator_fmt; the connections field renders from the caller-supplied span. The dot variant prints current/trigger/active/needed newline-separated, without connections.
- contract: Requires the span be this node's connection slice (or empty). States print through the state_to_str ADL hook when found, else the underlying integer. Output: a basic_str_t; no mutation.
- weaknesses: Near-verbatim sibling copies in udeps_query.hpp and rdeps_query.hpp must be edited in lockstep.

### basic_format_specs_formatted_pv_fn_  ( deps_query.hpp:254 )
- task: Formatting-protocol hook so a node direction satisfies basic_format_specs_formatted_c and prints inside any library format call, for users embedding states in messages.
- summary: Ignores its argument and delegates to format_node_state_direct({}) — the connections field prints from an empty span.
- contract: Input: any single argument, ignored. Output: identical to format_node_state_direct on an empty span.
- weaknesses: The ignored argument makes the hook's arity look meaningful when it is not.

### format_node_state / format_node_state_dot  ( deps_query.hpp:305 )
- task: Whole-node debug printer covering both directions at once, for snapshot debugging of the bidirectional state pair.
- summary: Prints '[id(i),forward:(...),backward:(...)]' by calling format_node_state_direct(m.m_connections_list) on dependency(me,true) and dependency(me,false). The dot variant quotes the pair into a graphviz label.
- contract: Requires me inbounds — m.m_nodes[me.index()] is dereferenced unchecked. Output: one string covering both directions with live arena connections.
- weaknesses: Unchecked id; near-verbatim copies across the sibling graph headers.

### dependency_node(me) const; dependency(me, direction) x2  ( deps_query.hpp:322 )
- task: Raw access to a node's two-direction state array — the hottest data path of the engine; used by all internal state reads and writes.
- summary: Returns the std::array<node_direction_t,2>& through assume_aligned<std::bit_floor(sizeof(...))>; nodes are stored alignas(bit_floor) so the flat vector stays alignment-dense. dependency(me,direction) selects [!direction]: true(forward) -> element 0, false(backward) -> element 1.
- contract: Requires me inbounds — raw &m.m_nodes[me.index()] deref, no bounds check. Output: mutable and const references into the node slot.
- weaknesses: [!direction] is a double negation — the wrong bool silently selects the opposite direction, and the element order (0=forward) must be memorized. Unchecked index.

### make_resolution_query_impl_  ( deps_query.hpp:342 )
- task: Speculative event-ignition step: test-and-actively-trigger one node direction without committing on failure; serves query_bimpl and the defuse kernel.
- summary: ANDs can_trigger_ into node_dependency.can_trigger(), applies actively_trigger() to a working copy, flags a duplicate event when the opposite direction is already actively triggered, and commits the copy only while can_trigger_ holds (branchless select).
- contract: Input: can_trigger_ is an in/out gate; node_opposite_ is read-only. Output: node_dependency_ mutated only when can_trigger_ held; returns can_trigger_ && !duplicate_event_request — false leaves the stored node untouched.
- weaknesses: The trigger is applied to the copy before the commit decision, so the mutation flow reads non-obviously.

### defuse_resolution_impl1  ( deps_query.hpp:355 )
- task: The engine kernel: defuses one ignited node, refreshes it from its dependencies, and Kahn-propagates in-degree changes to dependents while enqueueing follow-up events into the apply list; underlies every defuse face.
- summary: Working copy of the node with RAII write-back on every exit; batch-of-4 prefetch over both connection spans with a clamp fallback that prefetches the node's own slot; defuse(space), then a refresh loop over the node's own dependencies, then a speculative apply-list resize (query_me + query_deps*|opposite span| + 1) with committed-only writes and shrink-at-exit, and a final loop over the opposite span doing refresh_dependency_triggers + speculative triggers per dependent — the Kahn in-degree-0 propagation.
- contract: Requires the node passively triggered in the selected direction and fresh not triggered (else false; a failed defuse leaves the node in defuse's error state via the RAII write-back). Connection-span ids must be valid node ids. Output: node defused and refreshed from its dependencies; dependents' trigger counters updated; apply list gains 0..1+|opposite| committed ids; false iff the node ends unrecoverable.
- weaknesses: Three nested scopes plus two RAII releases make the committed-size bookkeeping hard to audit — one wrong increment silently corrupts the wave. Contracts are asserts (asserts(please_optimize_)) rather than requires-clauses; the determinism note lives only in stated_query.hpp.

### events_running  ( deps_query.hpp:443 )
- task: Tells whether a resolution wave is currently executing — the reentrancy guard for mutating operations such as clear().
- summary: Exactly !!m.m_applied_list.size(): true only between run_resolution_queries' list swap and its RAII clear, i.e. inside the user's wave callback; false at all other times.
- contract: No inputs. Output: true means a wave callback is on the stack and graph mutation should be deferred.
- weaknesses: Reports list state, not stack state — an empty wave's callback body also reads false, so reentrancy is caught only while the applied list is non-empty.

### run_resolution_queries  ( deps_query.hpp:447 )
- task: Runs exactly one resolution wave: drains the pending apply list through the user callback — the primitive under run_one_callback/run_all_callback.
- summary: Asserts !events_running() (no reentrancy); swaps the applied/apply lists (double buffering — steady state allocates nothing); passively latches every applied id in both directions (assert: at least one latched); builds id_view = applied list | views::transform(to_node_id_fn_); static_asserts the invocation expression is well-formed and noexcept; invokes; RAII-clears the applied list; returns events_running() — true iff this wave had events.
- contract: Requires no wave in progress and the callback invocable with node_id_view_t_<version_v> (a transform view over std::vector<uintlen_t>), noexcept. Output: applied list cleared; apply list reuses the swapped-out buffer; return true = a non-empty wave ran, so more work may remain.
- weaknesses: Near-verbatim duplicate in udeps_query.hpp and rdeps_query.hpp (only the passive-latch loop differs); std::move(id_view) on a view is a no-op move that looks load-bearing.

### make_edge_impl2  ( deps_query.hpp:475 )
- task: Commits one half of an edge in one direction: registers the dependency into the dependent's state and appends the dependency id to its connection list; the building block of make_edge_impl's mirrored pair.
- summary: Calls dependency(dependent_i,direction).make_dependency(dependency(dependency_i,direction)); on false the edge is skipped. On true, edge_list_push_back appends dependency_i.index() into the shared arena with extra_later as growth hint and the dependent state is written back.
- contract: Requires both ids inbounds (unchecked) and the dependency's state acceptable — make_dependency rejects unrecoverable providers and consumer-current-above-provider orderings. Output: on false nothing is appended; on true the dependent's direction state and its arena slot are updated.
- weaknesses: Unchecked ids; a rejected half leaves a mirrored half (if already pushed) dangling — pairing is the caller's job.

### make_edge_impl  ( deps_query.hpp:488 )
- task: Full bidirectional edge: two mirrored single-direction pushes keeping both endpoints' states and connection lists consistent; underlies the make_edge/make_edges faces.
- summary: Rejects self-loops (dependent_i == dependency_i -> false). Under mjz_do_prefetch_v, prefetches both endpoints' both-direction states and the one-past-end of their four connection spans, then calls impl2(direction, dependency_i, dependent_i, extra_later_dependent) && impl2(!direction, dependent_i, dependency_i, extra_later_dependency).
- contract: Requires distinct, inbounds ids. Output: false on self-loop or rejection — the pair is not transactional: if the first half commits and the mirrored half rejects, the first half stays committed. The two hints are positional (the dependent's hint comes first).
- weaknesses: The positional hint params are easy to swap; a half-edge leaks on asymmetric rejection; the one-past-end prefetch (data()+size()) is legal but reads like an off-by-one.

### make_node_temp_impl / make_nodes_impl / reserve_impl  ( deps_query.hpp:515 )
- task: Capacity and bulk-node allocation primitives: arena reservation, node prototype, contiguous node-block creation, whole-graph presize; under the public reserve/make_node faces.
- summary: edge_reserve_impl forwards to reserve_edge_list, which reserves extra*2+2 arena slots because every edge is stored in two direction lists. make_node_temp_impl defuse-initializes a two-direction node from both spaces. make_nodes_impl resizes m_nodes by count and returns the first new id. reserve_impl reserves 1+node_estimate in the nodes/applied/apply lists and 2*(node+edge) arena slots.
- contract: Estimates only — no node/edge upper bound is enforced; make_nodes_impl requires its resize to succeed (noexcept face). Output: new node ids form the contiguous range [pre-call node_count, pre-call node_count + count).
- weaknesses: noexcept on allocating faces turns a failed allocation into termination; the 2x arena factor assumes every edge is mirrored.

### query_bimpl  ( deps_query.hpp:546 )
- task: Unchecked one-direction event ignition request — the raw face under query(); for the internal flag dispatch.
- summary: Runs make_resolution_query_impl_ with can_trigger_ = true on the node; if it returns true (committed, no duplicate) the id is appended to m_apply_list. Returns the final can_trigger_.
- contract: Requires id inbounds (unchecked). Output: the apply list gains the id only when the event was accepted; false = not triggerable now or duplicate event.
- weaknesses: Unchecked id — an OOB index dereferences m_m_nodes directly; the apply-list enqueue is a side effect easy to overlook.

### defuse_bimpl  ( deps_query.hpp:556 )
- task: Unchecked one-direction defuse forwarder packing the three flags into the kernel's tuple; used by defuse()'s flag dispatch.
- summary: Calls defuse_resolution_impl1(id, tuple_t{direction, query_me, query_deps}, fresh) verbatim.
- contract: Requires id inbounds (unchecked) and the node passively triggered in that direction. Output: as the kernel — node defused, dependents propagated, events enqueued.
- weaknesses: Unchecked id; the bool trio (direction, query_me, query_deps) is positional and easy to transpose.

### is_unresolved_bimpl / is_failed_bimpl  ( deps_query.hpp:563 )
- task: Direction-masked node state predicates — fatal, unfinished, and their union; serve the public is_* faces and the fail-id view.
- summary: unrecoverable = any selected direction fatal; unresolved = any selected direction incomplete; failed = unrecoverable || (unresolved_fail_ && unresolved). Index mapping: [0]=forward, [1]=backward.
- contract: Requires i inbounds (unchecked — raw dependency_node deref). Output: pure predicates, no mutation.
- weaknesses: Unchecked id — raw dependency_node deref; the forward_/backward_ bool pair is positional.

### view_all_fail_ids_bimpl  ( deps_query.hpp:579 )
- task: Lazy view of every failing node id, parameterized by direction mask and whether unresolved counts as failure; the engine behind view_all_fail_ids.
- summary: iota(0, node_count()) | transform(to node_id_t) | filter(is_failed_bimpl with the masks) — a C++20 pipeline; nothing is evaluated at construction.
- contract: The view captures this and the masks; iteration is valid while the graph is unchanged. Output: node_id_t elements in ascending index order.
- weaknesses: Each pass re-runs the predicate per node — repeated sweeps cost O(V) every time.

### operator<< / reserve_per_node / reserve / get_node / get_node_cref  ( deps_query.hpp:590 )
- task: Size query, reserve presets, and the two bounds-checked node accessors, plus the iostream printer; for callers inspecting or presizing the graph.
- summary: node_count = m_nodes.size(). operator<< (guarded by MJZ_WITH_iostream) prints format_graph_dot. reserve_per_node sets the arena's per-node edge growth target; reserve(n,e) forwards to reserve_impl. get_node returns optional<dependency_node_t> by value after is_inbounds; get_node_cref returns optional_ref_t without copying.
- contract: get_node/get_node_cref: an out-of-bounds id yields the empty optional. Output: get_node copies the two-direction node; get_node_cref borrows it; operator<< requires iostream support compiled in.
- weaknesses: get_node returns by value — the whole two-direction node copies even when one field is read.

### format_graph_state / format_graph_dot  ( deps_query.hpp:623 )
- task: Whole-graph printers: concatenated per-node state text and a full graphviz digraph, for snapshot debugging of the entire graph.
- summary: format_graph_state formats '{}' over iota | transform(format_node_state) — every node block concatenated. format_graph_dot wraps a digraph header (default name 'G' plus a default node/edge style) and per node emits its dot label plus 'label -> child;' tuples built from dependency(i,false) — the node's backward-direction connection list.
- contract: Traverses all V nodes and their connection lists; no mutation. Output: format_graph_dot renders forward edges as dependency->dependent through each node's backward list; backward-flavored edges render reversed (dependent->dependency), since both flavors land in a backward list of one endpoint.
- weaknesses: Allocation churn per call (no arena for the built strings); a near-verbatim state printer is duplicated in udeps_query.hpp; rdeps has no counterpart.

### make_edges(ids, child_i) / make_edge(id, child_i)  ( deps_query.hpp:671 )
- task: Batch edge builders: fan-out (one node -> many children), fan-in (many parents -> one child), and the single edge, for bulk graph construction.
- summary: Fan-out: edge_reserve_impl(child_is.size()) runs before the id bounds check; per child: bounds-check then make_edge_impl(true, id, child_i, extra_later, 0) with extra_later decrementing per edge. Fan-in: bounds-checks the child first, reserves, then per id make_edge_impl(false, child_i, id, extra_later, 0). Single: bounds-checks both, reserves 1, then make_edge_impl(true, id, child_i, 0, 0).
- contract: Every id must be inbounds; false on the first violation with earlier edges of the batch already committed. extra_later pre-sizes the arena slab that accumulates the edges (the dependent's direction list).
- weaknesses: Fan-in passes (false, child_i, id, ...) where fan-out passes (true, id, child_i, ...) — the argument roles swap per overload; fan-out reserves before validating id; partial failure leaves earlier edges committed.

### make_nodes_get_first / make_nodes  ( deps_query.hpp:709 )
- task: Node creation with state initialization: single, contiguous block returning the first id, and block writing ids into a caller span — all graph growth funnels here.
- summary: All three canonicalize() both by-value spaces first, then make_nodes_impl: single -> the new id; get_first(count) -> the block's first id; make_nodes(out_is) fills the span with the consecutive new ids.
- contract: The spaces are by-value copies — the caller's values are unaffected. Output: new ids are consecutive [pre-call count, pre-call count + n); out_is must be sized to the wanted count.
- weaknesses: make_nodes_get_first and make_nodes overlap in role (count+first versus span) — two spellings for one bulk op.

### is_inbounds  ( deps_query.hpp:736 )
- task: The single bounds gate for node ids, shared by every checked public face.
- summary: id.index() < node_count() — one unsigned compare.
- contract: No prerequisites. Output: true iff the index addresses an existing node.
- weaknesses: Range-only check — ids carry no provenance, so an index from a different graph instance passes freely.

### defuse(id, fresh, direction)  ( deps_query.hpp:739 )
- task: The flag-dispatching public faces: ignite events (query) and resolve nodes (defuse) across the selected directions — the primary per-node entry points.
- summary: query: bounds-check, then query_bimpl per selected direction bit (forward_bit/backward_bit), ANDing successes. defuse: canonicalize fresh, bounds-check, extract the query_me/query_deps bits, then defuse_bimpl per selected direction, ANDing successes.
- contract: query: OOB id -> false. defuse: OOB -> false (fresh is still canonicalized); a fresh that violates the consumer/provider ordering errors the node. Output: AND of the per-direction results; defuse may enqueue events into the apply list.
- weaknesses: ANDs the per-direction results — one failed direction hides whether the other direction's events enqueued; no per-bit diagnostics.

### query_backward / query_bidirectional  ( deps_query.hpp:772 )
- task: Direction presets for query(), for readable ignition call sites.
- summary: Each forwards to query(id, flags_e::forward | backward | bidirectional); bidirectional ANDs both directions' results.
- contract: As query(): OOB id -> false. Output: per-direction success, ANDed for the bidirectional preset.
- weaknesses: Presets bake in the full flag_all mask (query_me, query_deps, unresolved_fail) — a thin query without propagation is unreachable through them.

### defuse_backward / defuse_bidirectional  ( deps_query.hpp:784 )
- task: Convenience defuse faces: one direction with a default fully-resolved fresh state, or both directions with per-direction fresh states — the wave-callback idiom for marking nodes done.
- summary: resolved_state_v = {max_invalid_state_v, max_invalid_state_v} — the complete state. defuse_forward/backward default fresh to it. defuse_bidirectional ORs defuse_forward(fresh_forward) with defuse_backward(fresh_backward).
- contract: As defuse(): OOB -> false; fresh passes through defuse's canonicalize. Output: bidirectional ORs the two results, while defuse(id, fresh, bidirectional) ANDs and takes a single fresh — the two spellings have different truth tables.
- weaknesses: Combine semantics differ between defuse_bidirectional (OR) and defuse(id,fresh,bidirectional) (AND) — easy to pick the wrong one.

### seed_all_nodes  ( deps_query.hpp:800 )
- task: Bulk ignition bootstrap: queries every node in the selected directions, counting seeds and invalid states — the step before run_one_callback/run_all_callback that populates the first wave.
- summary: One sweep over all nodes; per selected direction it counts query_backward/query_forward successes (accepted seeds land in the apply list) and counts unrecoverable nodes via is_unrecoverable_bimpl; returns {forward_seeds, backward_seeds, invalid_states}.
- contract: Direction defaults to bidirectional. Output: the three counts as tuple_t<uintlen_t,uintlen_t,uintlen_t>; the apply list holds every accepted seed, ready for the first wave.
- weaknesses: Returns a tuple while udeps/rdeps seed_all_nodes return a scalar — family API asymmetry that forces destructuring at call sites.

### is_failed / is_unresolved / view_all_fail_ids / previous_states_t  ( deps_query.hpp:820 )
- task: Public state predicates and the lazy fail-id view, all sharing one flags_e direction mask — post-run failure inspection. Also declares previous_states_t, the event signal payload.
- summary: Each masks the corresponding bimpl (default bidirectional); an OOB id returns true — an invalid id reads as failed. view_all_fail_ids returns the filtered lazy view. previous_states_t is data-only: {node_id_t id; optional<states_e> forward; optional<states_e> backward}.
- contract: The direction mask selects which direction counts. Output: pure predicates; the view stays valid while the graph is unchanged; previous_states_t is trivially relocatable.
- weaknesses: OOB-true conflates a bad id with a failed node — is_unresolved also answers true for a missing node, easy to misread as a state result.

### passive_trigger  ( deps_query.hpp:860 )
- task: Converts an applied id into the previous_states_t signal payload for the wave callback — for event consumers that need the pre-defuse trigger states.
- summary: Asserts inbounds, reads get_passive_trigger() of both directions (nullopt unless that direction passively latched), and packs previous_states_t{id, forward, backward}. Does not mutate the node.
- contract: Requires id inbounds (asserted); meaningful inside the wave callback for an id just latched. Output: the optionals engage only for directions that latched this wave.
- weaknesses: Bounds are asserted, not checked — a release build with asserts off accepts OOB ids; both directions are read even when only one latched.

### run_all_callback  ( deps_query.hpp:869 )
- task: Callback faces over the wave runner: one wave, or all waves bounded by a limit — the primary user entry points for driving resolution.
- summary: Both carry a requires-clause: fn(std::move(id_range)) must be well-formed and noexcept with node_id_view_t_<version_v> — the exact to_node_id_fn_ transform-view type run_resolution_queries passes. run_one_callback returns the wave's events_running(); run_all_callback loops while (limit && run_resolution_queries(fn)) limit--; and returns the remaining limit (0 = drained or cap hit).
- contract: The clause's argument type is the runner's actual argument — a span-typed callback is rejected at overload resolution instead of failing the runner's static_assert. limit bounds the number of waves. Output: run_one returns whether the wave had events; run_all returns the leftover limit.
- weaknesses: Near-verbatim duplicates in udeps_query.hpp and rdeps_query.hpp; run_all's uintlen_t return (remaining) differs from run_one's bool — easy to mix up at call sites.

### get_range_index_view / get_range_id_view / clear / previous_states_t alias  ( deps_query.hpp:891 )
- task: Read-only structural views over the flat connection arena plus the whole-graph reset — introspection of edge storage and teardown.
- summary: get_connections_view() yields the span<const uintlen_t> over the entire arena (implicit conversion). get_range_index_view() yields per node the span of its backward-direction connections (dependency(i,false)); get_range_id_view() transforms the same to node_id_t. basic_format_specs_formatted_pv_fn_ prints format_graph_state. clear() asserts !events_running(), then clears m_nodes, both event lists, and the arena (capacities retained). The template alias previous_states_t re-exports the nested signal type.
- contract: Views are valid until the next arena mutation (an edge push or clear can realloc); clear requires no wave in progress. Output: the raw arena span includes internal bookkeeping slots (capacity fields, free-list links), not only live edge ids; clear leaves the vectors' capacities intact.
- weaknesses: The raw arena span is not a pure edge list — internal slots interleave with live ids; the views dangle silently after any edge insertion.

### directed_state_space_t::format_node_state_direct_dot  ( deps_query.hpp:242 )
- task: Renders one direction's node state as the four-line dot label body — current, trigger, active, needed, newline-separated — the per-direction kernel format_node_state_dot embeds when a graph goes to Graphviz. For humans diffing a wave's live states.
- summary: One format call over the literal current:{}\ntrigger:{}\nactive:{}\nneeded:{} — args state_to_str_impl_(current), state_to_str_impl_(trigger), intlen_t(active_connections), connection_count(). The dot face drops the connections field the span-taking format_node_state_direct renders from a caller-supplied slice, so it takes no arena argument at all. States print through the ADL state_to_str hook when found, else to_underlying.
- contract: Input: nothing beyond the node itself — the base-state pair plus connection_count() from the edges-ids base; no connections span needed. Output: a basic_str_t of exactly four newline-separated lines (K4 pins 'current:unresolved\ntrigger:placed\nactive:0\nneeded:0'); pure, no mutation; constexpr and noexcept.
- weaknesses: No connections rendering — the span face is the fuller diagnostic; unquoted and unescaped, so standalone use in raw dot source outside format_node_state_dot's quotes risks a parse error.

### basic_dependency_graph_base_t::format_node_state_dot  ( deps_query.hpp:313 )
- task: Prints one node's both-direction states as a single quoted Graphviz label — the per-node row format_graph_dot splices into every vertex and edge declaration. For dot-rendered post-mortems of a run.
- summary: One format call over a literal baked with surrounding double quotes — id, then the forward and backward blocks, each rendered by the direction's format_node_state_direct_dot() face. The quote wrapping is the function's actual job: the whole both-direction block becomes a legal dot attribute value. Forward rides slot [0] (dependency_node(me)[!direction]), backward slot [1].
- contract: Input: me must be in-bounds — dependency_node indexes m.m_nodes[me.index()] unchecked (OOB is UB here, unlike the checked get_node faces). Output: a basic_str_t holding the quoted label with the id as its raw index; pure; constexpr and noexcept.
- weaknesses: No bounds gate — an OOB id dereferences where the failure predicates answer true (J2); the label embeds newlines dot accepts but terminal logs print multi-line.

### basic_dependency_graph_base_t::get_node_cref  ( deps_query.hpp:615 )
- task: Bounds-checked borrow of a node's both-direction data — the non-copying twin of get_node for reading live state (connection spans, wave-time inspection) without snapshotting two directed_state_space_t's. For hot paths where the copy is waste.
- summary: is_inbounds gate first: an OOB or sentinel id yields an empty optional_ref_t<const dependency_node_t>; in-bounds it wraps a reference to m.m_nodes[i.index()]. The handle is live storage — growth of m_nodes (any make_nodes-family call) reallocates the vector and detaches the borrow. Truthiness rides optional_ref_t's explicit operator bool / has_value; access via operator* / operator-> (asserted non-null).
- contract: Input: any node_id_t — an OOB id answers the empty optional, never UB (index() < node_count() is the whole gate). Output: engaged optional_ref_t iff in-bounds; no copy, no mutation; the reference aliases the vector slot and moves with the container, never across reallocation.
- weaknesses: The borrow dangles after m_nodes reallocation (make_nodes_get_first / make_node growth) or clear(); it reads via plain vector indexing — dependency_node's assume_aligned access path is not taken.

### basic_dependency_graph_base_t::make_nodes_get_first  ( deps_query.hpp:716 )
- task: Bulk-creates count nodes sharing one canonicalized (forward, backward) state pair and returns the FIRST id — the batch-spawn face when a caller wants consecutive ids without an output span. For seeding job arrays and cell grids.
- summary: canonicalize() both spaces, then make_nodes_impl: capture i = node_count(), m.m_nodes.resize(i + count, make_node_temp_impl(forward_space, backward_space)), return node_id_t(i). The temp node defuse-initializes slot [0] from the forward space and slot [1] from the backward one, so every new node enters the full wave protocol (active_connections reset, states from the canonicalized spaces) rather than a raw field copy. Sibling ids are first + k for k in [0, count) — the caller derives them; filling a caller span is make_nodes' job.
- contract: Input: count any uintlen_t (0 appends nothing but still returns the would-be first index); the spaces are arbitrary state_space_t — canonicalize clamps current and trigger to at most max_invalid_state_v before use. Output: the node_id_t of the first created node (the pre-call node_count); node_count() grows by count; both directions of every new node defuse-initialized; creation cannot fail.
- weaknesses: resize may reallocate m_nodes — existing node references and get_node_cref borrows detach unless reserve ran; sibling ids are implicit (the first+k convention lives in the docs/tests, not the API); overlaps in role with make_nodes (span) — two spellings for one bulk op.

### basic_dependency_graph_base_t::is_failed  ( deps_query.hpp:828 )
- task: The failure verdict for one node — unrecoverable in a selected direction, or additionally unresolved when the flags say so — the predicate consumers gate diagnostics on. For post-run sweeps separating what died from what is merely stuck.
- summary: OOB first: !is_inbounds answers true — an invalid id reads as failed. In-bounds the flags_e is split into forward_/backward_/unresolved_fail_ booleans and is_failed_bimpl composes: unrecoverable in a selected slot ([0] forward, [1] backward) OR (unresolved_fail_ and incomplete in a selected slot). The default direction is flags_e::bidirectional, and every named preset (forward/backward/bidirectional) bundles unresolved_fail_bit through flag_all — so the DEFAULT counts a merely-unresolved node as failed; passing the bare forward_bit restricts the verdict to unrecoverable.
- contract: Input: any node_id_t plus an optional flags_e (defaults bidirectional). Output: true iff OOB, or a selected direction slot is unrecoverable, or unresolved_fail_bit is set and a selected slot is incomplete; pure. A mask with neither direction bit (none or the query bits alone) answers false for every in-bounds node — the vacuous face.
- weaknesses: The default silently includes unresolved_fail_bit — is_failed(i) and is_failed(i, flags_e::forward_bit) disagree on unresolved nodes (the I6 contrast: {REG, LATE} versus {REG}); the name answers different predicates across sibling headers (rdeps aliases is_failed to is_unresolved), a cross-file naming trap.

### basic_dependency_graph_base_t::view_all_fail_ids  ( deps_query.hpp:847 )
- task: Lazy view of every node id failing the is_failed verdict under a direction mask — the sweep face for reporting the stuck/failed set after a run. For consumers that range-for a diagnostic instead of scanning by hand.
- summary: Splits the flags into forward_/backward_/unresolved_fail_ and returns view_all_fail_ids_bimpl's pipeline: iota over [0, node_count()) | transform into node_id_t | filter on is_failed_bimpl. Nothing is materialized — each dereference re-runs the verdict against live node state. The default bidirectional bundles unresolved_fail_bit so unresolved nodes appear; the bare forward_bit shows only unrecoverable ones (I6: 2 versus 1).
- contract: Input: an optional flags_e (defaults bidirectional). Output: a lazy view yielding node_id_t in index order; construction is O(1) and allocation-free; iterating evaluates is_failed_bimpl per node — mutating the graph under the view changes membership mid-iteration. No OOB id can appear (the iota is bounded by node_count), so is_failed's OOB face is unreachable here.
- weaknesses: Verdicts are re-evaluated per iteration — no snapshot, so a wave run between derefs changes membership; the default mask's unresolved_fail_bit surprises exactly as in is_failed; no size()/count face — counting pays the walk.
