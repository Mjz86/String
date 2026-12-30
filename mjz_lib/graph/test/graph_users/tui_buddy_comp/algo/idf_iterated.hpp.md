# idf_iterated.hpp -- 6 main-born entries
### calculate_iterated_dominance_frontiers_given_dominance_frontiers  ( idf_iterated.hpp:37 )
- task: Iterated dominance frontiers (Cytron worklist closure) with caller-owned scratch; the phi-placement core.
- summary: Cytron worklist over DF rows with the n-array serving as queue, marks and output at once (bit 0 enqueued, bit 1 included, bits 2+ payload); the result is compacted in-place in ascending node order. The unpack range seeds members that both walk and join the answer -- IDF(D u U) u U, the forced-phi face.
- contract: Input: zero_init_arg_ret_zero_append = mutable range sized exactly n, all zero on entry (asserted, including the <<2 payload round-trip); DF forest sized n; definition and unpack ranges of node ids, junk ids (>= n) silently dropped; unpack defaults empty. Output: member count; the buffer's [0, count) prefix holds the answer sorted, the rest re-zeroed by the sweep.
- weaknesses: Caller must supply an exactly-n zeroed array (asserted); the bit layout is guarded only by an overflow assert; the in-place output-over-sweep aliasing is safe but unexplained.

### calculate_iterated_dominance_frontiers_given_dominance_frontiers  ( idf_iterated.hpp:187 )
- task: Vector-returning face of the iterated-DF kernel; the convenient call for one-off closures.
- summary: Allocates the n-array, drives the in-place kernel, resizes to count, returns the sorted IDF node list; forwards the unpack range verbatim.
- contract: Input: DF forest plus seed ranges (junk ids dropped). Output: vector of members, ascending; no scratch leaks to the caller.
- weaknesses: None beyond the kernel's own.

### calculate_iterated_dominance_frontiers_given_dominance_frontiers_callbacked  ( idf_iterated.hpp:83 )
- task: Streamed iterated-DF for row-heavy callers (the ssa phi-block family): emits members as discovered and self-cleans the buffer for row-after-row reuse.
- summary: Same bit-packed arena and worklist, but emission happens at enqueue: found_idf(node, index) fires once per member in discovery order (unpack seeds first, then frontier hits in FIFO walk order); the indices biject onto [0, count). The buffer is fully zeroed on return -- one n-array rides every row without caller clears.
- contract: Input: zero_init_zero_out_buf sized n, zero on entry (asserted); DF forest; definition and unpack ranges (junk dropped); found_idf(node, emission_index) noexcept callable -- no requires-clause states it. Output: member count; emission order deterministic; buffer zero on return.
- weaknesses: Discovery order is not the plain kernel's sorted order -- canonical-row callers must sort themselves; found_idf lacks the requires-clause the family's other callbacks carry.

### calculate_iterated_dominance_frontiers_given_dominance_frontiers_callbacked  ( idf_iterated.hpp:205 )
- task: One-range face of the callbacked iterated-DF kernel.
- summary: Forwards with an empty unpack span -- identical behavior for callers not using the unpack parameter.
- contract: Input: as the two-range body minus unpack. Output: as the body.
- weaknesses: None beyond the body's own.

### calculate_iterated_dominance_frontiers_given_dominance_frontiers_callbacked_scc_condensed  ( idf_iterated.hpp:132 )
- task: Condensation-walk iterated-DF: the closure runs over SCCs of the DF forest -- fewer queue steps per row when DF rows share large components.
- summary: Seeds map through scc_indices_of_node to components; the FIFO runs over dag_of_sccs rows on the same bit-packed buffer; every relaxed dag edge carries included = true, and a cyclic component self-includes via scc_has_cycle (acyclic seed components emit nothing on their own). found_idf fires per component -- the caller expands members; the returned count is the component count. Unpack seeds map with included = true: they walk and emit, giving IDF(D u U) u U on the condensation.
- contract: Input: scc_analysis_t over the DF forest (dag_of_sccs, scc_indices_of_node, scc_has_cycle); buffer sized >= component count (an n-array works -- the assert allows it); definition and unpack ranges of node ids (ids >= scc_indices_of_node.size() skipped); found_idf(component, index) noexcept -- no requires-clause. Output: component-emission count, NOT member count; buffer zeroed on return.
- weaknesses: The count is component emissions -- pair counters must expand members themselves; emission order is FIFO record order (the SET is the contract); found_idf lacks a requires-clause.

### calculate_iterated_dominance_frontiers_given_dominance_frontiers_callbacked_scc_condensed  ( idf_iterated.hpp:222 )
- task: One-range face of the condensed kernel.
- summary: Forwards with an empty unpack span -- identical behavior for callers not using the unpack parameter.
- contract: Input: as the two-range body minus unpack. Output: as the body.
- weaknesses: None beyond the body's own.
