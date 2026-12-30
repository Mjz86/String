# stated_query.hpp -- 10 main-born entries
### ignite_join_defuse_all_impl<version_v, event_t>  ( stated_query.hpp:200 )
- task: Runs the three event phases (ignite, join, defuse) for a whole wave, adapting to whichever API shape event_t provides; the customization seam between the graph and user event types.
- summary: constexpr-if ladder: static event_t::ignite_join_defuse_all(self_, ev, param...) when present; else ignite via ignite_all or per-e e.ignite; then join via join_all or per-e e.join; then defuse via defuse_all or per-e std::move(e).defuse(self_, param...) — the per-e join and defuse run in REVERSE order (LIFO against ignite).
- contract: IN: event_t provides ignite_join_defuse_all, or each of the three phases as either a batch member (_all) or a per-event member (static_asserts fire at the fallback rungs); the per-e defuse may be rvalue-qualified. OUT: every event ignited, joined and defused exactly once per wave; noexcept throughout.
- weaknesses: Four nested constexpr-if ladders in one function; the rvalue-qualified defuse contract (std::move(e).defuse) is subtle and undocumented at the call site; no per-event error channel.

### basic_dependency_graph_t::execute_resolution_wave  ( stated_query.hpp:257 )
- task: Materializes one wave's events — each carrying the node's latched previous states as its signal — and runs ignite/join/defuse over them; the engine under run_one/run_all for the state-lattice graph. Protected; reachable via the public run faces.
- summary: Inside run_one_callback: RAII clears event_list; event_list.reserve(size(id_range)); per id, signal = base::passive_trigger(id) (a previous_states_t latching both directions' triggers) then emplace_back(signal[, param...]) with a constexpr-selected ctor; finally ignite_join_defuse_all_impl(*this, event_list, param...).
- contract: IN: run via run_one_callback's contract (fn noexcept, not mid-wave); event_t constructible from previous_states_t, optionally plus param.... OUT: returns whether the wave was non-empty; event_list cleared on exit; each event receives its node's pre-defuse states.
- weaknesses: `please_optimize_emplaceback` misspells emplace_back; near-duplicate of basic_uni_dependency_graph_of_t::execute_resolution_wave (line 347) differing only in the event payload (previous_states_t vs node id); both must be edited in lockstep.

### basic_dependency_graph_t::reserve / run_one / run_all  ( stated_query.hpp:284 )
- task: Public driver faces of the event graph: preallocate (adding the event list to the base reservation), run one wave, or run waves until quiescence under a limit.
- summary: reserve additionally reserves event_list (node_estimate) on top of base::reserve; run_one (MJZ_CX_ND_FN — nodiscard) forwards to execute_resolution_wave; run_all loops 'while (limit && execute_resolution_wave(param...)) limit--' and returns the remaining limit.
- contract: IN: limit > 0 to run at all; param... forwarded to event construction and the phase members. OUT: run_one = 'a wave ran'; run_all returns limit minus waves executed — 0 means stopped by the limit, not necessarily quiescence.
- weaknesses: The remaining-limit convention ('0 = limit hit') is easy to misread as '0 = done'; run_one's result is nodiscard-forced while run_all's equally meaningful remainder is not.

### signal_dependency_graph_t::execute_resolution_wave  ( stated_query.hpp:306 )
- task: Runs one wave without materializing events: each armed id's previous-states signal streams straight to the user callback; the engine under the signal graph's run_one/run_all. Protected; reachable via the public run faces.
- summary: static_asserts the callback contract (resolve_one_callback(*this, previous_states_t) noexcept), then inside run_one_callback iterates the id view calling (void)resolve_one_callback(*this, base::passive_trigger(id)). No event_list — zero event-vector traffic.
- contract: IN: callback invocable (graph&, previous_states_t) noexcept — enforced by static_assert (hard compile error, not SFINAE). OUT: returns whether the wave was non-empty; each signal carries the node's latched pre-defuse states.
- weaknesses: No batch phases — ignite/join/defuse customization is unavailable (the callback does all work inline); the (void) cast discards the callback's return, so per-signal verdicts cannot steer the engine.

### signal_dependency_graph_t::run_one / run_all  ( stated_query.hpp:319 )
- task: Public faces of the signal graph: run one wave, or waves until limit, through the per-signal callback.
- summary: run_one carries the callback contract as a function-level requires-clause (cb(*this, previous_states_t) noexcept) and forwards to execute_resolution_wave; run_all loops the countdown and returns the remaining limit.
- contract: IN: cb noexcept-invocable with (graph, previous_states_t) — requires-clause checked at compile time; limit > 0 to run. OUT: run_one = 'a wave ran' (nodiscard); run_all returns limit minus waves executed.
- weaknesses: Same remaining-limit convention as the event variant ('0 = limit exhausted' vs quiescence is indistinguishable); only one callback shape is accepted — no per-direction split.

### basic_uni_dependency_graph_of_t<base,version_v,event_t>::execute_resolution_wave  ( stated_query.hpp:347 )
- task: Runs one resolution wave of the event-buffered uni dependency graph: drains the ready-node id range into an event_list of event_t built from bare node ids, then ignites/joins/defuses the events. The execution engine of the uni `*_of_t` facade family for events that carry a node id instead of a states snapshot.
- summary: Same control flow as basic_dependency_graph_t::execute_resolution_wave (lines 257-281) but the signals are bare base_node_id_t instead of previous_states_t — a near-duplicate body the two templates could share via a CRTP base. Per the file banner a wave costs O(K+E_K).
- contract: Requires: base provides run_one_callback; event_t constructible from (base_node_id_t) or (base_node_id_t, param...) noexcept; event_list empty on entry (asserted — the previous wave's RAII clear guarantees it). Output: the wave's resolution progress as bool; event_list cleared again at scope exit (MJZ_RAII_RELEASE), capacity kept.
- weaknesses: Near-verbatim clone of the states_t wave — the two templates can drift apart; the capacity assert fires in debug whenever reserve underestimated the wave.

### basic_uni_dependency_graph_of_t::run_one / run_all  ( stated_query.hpp:373 )
- task: Capacity and driver faces of the event-buffered uni graph: preallocate graph plus event storage, run one wave, or loop waves under a limit.
- summary: Clones of the bidirectional (states-carrying) faces at 284-297: reserve forwards to base::reserve plus event_list.reserve(node_estimate); run_one forwards to execute_resolution_wave; run_all loops while waves resolve, decrementing the limit.
- contract: Input: estimates for reserve (amortizes away later growth of both base storage and event_list); run_all's limit bounds the wave count. Output: run_all returns the unused remainder of limit — nonzero means a wave stalled (resolved nothing) before the limit ran out; zero means the limit was exhausted.
- weaknesses: Clone trio of the states_t faces — duplication risk.

### signal_uni_dependency_graph_of_t::run_one / run_all  ( stated_query.hpp:393 )
- task: Callback-streaming wave over the uni graph: instead of materializing events, invokes resolve_one_callback(*this, base_node_id_t(id)) per ready node. For resolutions cheaper than an event object.
- summary: Uni streaming variant with no event buffer; contract styles are mixed in one struct — static_assert inside execute_resolution_wave (394-398) vs requires-clauses on the run_one/run_all faces (408-412, 419-423). File-level furniture: aliases at 431-445 (basic_uni_dependency_graph_t, signal_uni_dependency_graph_t, basic_unsafe_uni_dependency_graph_t, signal_unsafe_uni_dependency_graph_t bind the uni/unsafe-uni bases into the event/signal facades) and states_ns at 447-465 (X-macro states_e {none, AST_v, type_check_v, codegen_v, eval_v, max_invalid_v} on uint8_t; inf_states_e {invalid = uint32_t(-1)} on uint32_t) — compiler-SEMA vocabulary shipped in the core library, with the banner recommending basic_dependency_graph_t outside mcc.
- contract: Requires: the callback invocable as (*this, base_node_id_t) noexcept — static_assert inside the wave, requires-clauses on the public faces; no event_t involved. Output: the wave's progress bool (run_one) or the remaining limit (run_all).
- weaknesses: The static_assert hides the wave's contract until the protected member is instantiated; on the unsafe-uni aliases the base deletes a dead node from the edge list, so an "unrecoverable" node would be a use-after-free — the unrecoverable/death distinction is meaningless on that base and no such face exists.

### state_to_str  ( stated_query.hpp:470 )
- task: Names a states_e enumerator for debug printing — the string face of the compiler-SEMA state vocabulary.
- summary: X-macro switch returning the enumerator name as a static_string_view_t, "unknown" default for out-of-range values. It lives inside states_ns with the enum it names: the associated namespace of a scoped enum is its innermost enclosing one, so co-location is exactly what makes ADL find the overload.
- contract: Input: any states_e value — no range requirement (the default arm covers junk). Output: a static string view — no allocation, no throw.
- weaknesses: The "unknown" default silently masks junk values; per-enum boilerplate — every state space repeats the pattern.

### state_to_str  ( stated_query.hpp:482 )
- task: Formats the numeric ("infinite") state space — the inf_states_e overload of the naming hook.
- summary: Returns int32_t(state) — the infinite/numeric state space formats as a number, not a string. Aliases at 486-492: stated_dependency_graph_t binds states_e::max_invalid_v and infinite_dependency_graph_t binds inf_states_e::invalid as the graphs' state-space bounds.
- contract: Input: any inf_states_e (only invalid is a named enumerator). Output: the integer value — the number IS the format.
- weaknesses: Same function name, two different return kinds across the two overloads (string view vs integer) — intentional for the numeric space but the asymmetry is undocumented at call sites.
