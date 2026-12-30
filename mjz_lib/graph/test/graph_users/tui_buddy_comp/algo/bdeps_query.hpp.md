# bdeps_query.hpp -- 24 main-born entries
### base_edges_ids_t::connection_count  ( bdeps_query.hpp:67 )
- task: Reports how many edge ids are live in a node's slab; every consumer that walks a row needs |length| because the sign carries the capacity encoding.
- summary: Returns |m_connections_length| via std::max(l, -l); a negative length encodes implicit capacity, so the count is the absolute value. O(1).
- contract: requires: any descriptor state — fresh (0/0), explicit (positive length), implicit (negative length). guarantees: the live element count, never the capacity; no state change.
- weaknesses: Count and capacity share one field; without the sign convention internalized the two are indistinguishable at the call site.

### base_edges_ids_t::connection_index_ids  ( bdeps_query.hpp:70 )
- task: Yields the node's row as a plain index range so callers can index the arena directly without materializing a span.
- summary: Returns basic_index_range_t{.i=|begin|,.n=connection_count()}; the abs() unwraps both sign encodings into one data range. O(1).
- contract: requires: any descriptor state. guarantees: .i is the first data slot (the capacity field is skipped when begin<0); .n is the live count; ending() asserts i+n does not wrap.
- weaknesses: The abs() hides that a negative begin means a capacity field precedes the data — nothing flags the two layouts at the use site.

### expand_valid_impl / emplace_back_valid_impl  ( bdeps_query.hpp:76 )
- task: Grows the slab's live length by count (or 1) and returns the first newly valid slot index — the write-site primitive for both push paths.
- summary: expand_valid_impl(count) returns the old ending index and grows |length| by count — negative lengths subtract count, positive add. emplace_back_valid_impl() = expand_valid_impl(1). O(1).
- contract: requires: the slab has capacity for count more elements (enforced by edge_list_expand/edge_list_push_back, not here); the length cannot wrap. guarantees: returns the pre-extension end index; the length sign — hence the implicit/explicit encoding — is preserved.
- weaknesses: No capacity or overflow assert lives in this layer — overflow is silent UB; the subtract-on-negative reads as a decrement until the encoding is internalized.

### has_capacity_field / capacity_field_index / has_implicit_capacity / implicit_capacity  ( bdeps_query.hpp:88 )
- task: Decodes the descriptor's two sign bits into the capacity representation: which encoding a slab uses, where the field sits, and what an implicit slab's capacity is — the decoder every allocator entry point branches on.
- summary: begin<0 → capacity field at slot ~begin holding the usable capacity (footprint-1); length<=0 → implicit capacity = bit_ceil(-length), 0 when length==0. All four O(1).
- contract: requires: any descriptor; capacity_field_index() only meaningful with begin<0. guarantees: has_capacity_field ⇔ begin<0; has_implicit_capacity ⇔ length<=0 (a fresh slab reads implicit-0, a full explicit slab reads positive); implicit_capacity is 0 or a power of two; get_capacity prioritizes the length sign — a field slab with negative length ignores its field.
- weaknesses: Triple-duty sign encoding (begin sign = field present, length sign = implicit capacity, |length| = count) documented only by the file's one 'not a CSR' comment; the stored-value-is-footprint-minus-1 convention pairs allocate_connections (line 215) with deallocate_connections (line 169) and is stated nowhere.

### get_connections  ( bdeps_query.hpp:105 )
- task: Materializes a node's edge row as a read-only span over the shared arena — the user-facing read face for inspection, formatting, and defuse sweeps.
- summary: Bounds-checked subspan: returns the row [begin, begin+count) only if it lies fully inside [0, size], else an empty span. O(1).
- contract: requires: any descriptor and any arena (including empty). guarantees: the result is exactly the live row or empty — never dangling; junk ids inside a live row (poisoned/completed nodes) pass through by contract.
- weaknesses: An out-of-bounds row is silently indistinguishable from a genuine empty row at the call site.

### get_capacity  ( bdeps_query.hpp:114 )
- task: Reports the slab's total usable capacity — the number every growth decision (expand, push, promotion check) reads.
- summary: Implicit slabs → bit_ceil(|length|); explicit slabs → the stored field value; a field index outside the arena → connection_count() fallback. O(1).
- contract: requires: any descriptor. guarantees: for well-formed slabs the granted usable capacity (>= count); the degenerate fallback never exceeds the count.
- weaknesses: The OOB fallback silently under-reports (forcing a realloc instead of an error); the stored-vs-usable value convention is implicit in allocate/deallocate.

### base_edge_connections_list_t::connections_free_list_pop_impl  ( bdeps_query.hpp:145 )
- task: Pops the head slab of size bucket free_index for reuse — the supply side of allocate_connections' free-list path.
- summary: Positive head = 1-based data start (decremented to 0-based); negative head = a raw negative begin (field slab, usable capacity stored at slot ~head). The next link lives inside the popped slab; the bucket mask bit clears when the chain reads 0. O(1).
- contract: requires: bucket free_index nonempty (asserts head != 0); free_index within the heads array. guarantees: the returned index is a valid begin encoding — 0-based field-less start (positive) or negative explicit begin whose field slot holds the usable capacity.
- weaknesses: The 1-based/negative dual encoding is off-by-one territory; the head-nonzero assert is the only guard against popping an empty bucket.

### connections_free_list_push_impl  ( bdeps_query.hpp:158 )
- task: Returns a slab to bucket free_index, linked at the head — the free side of the recycling protocol paired with pop.
- summary: Writes the old head into the pushed slab's first data slot (max(index, -index)); stores the head as index+1 (positive, 1-based) or the raw negative begin; sets the bucket mask bit. O(1).
- contract: requires: the slab's total footprint is 2^free_index (the caller computes the bucket); index encodes a field-less slab (positive 0-based) or a field slab (negative begin). guarantees: a subsequent pop returns the same index; the bucket bit is set.
- weaknesses: Encoding mirrored from pop with no shared comment; a wrong free_index silently files the slab into the wrong size class.

### deallocate_connections  ( bdeps_query.hpp:165 )
- task: Returns a slab to the size-class free list — the recycling step behind edge_list_delete and slab relocation.
- summary: index<0 (field slab): index=~index and capacity++ converts usable→footprint. Non-pow2 footprint: re-stores the usable capacity at the field slot and re-negates (the bucket head carries the field marker); pow2 footprint: the field slot recycles as data. Push to bucket floor(log2(footprint)). O(1).
- contract: requires: capacity is what get_capacity reported (usable) and index is the raw begin; capacity 0 early-returns. guarantees: the slab lands in the bucket of its total footprint; any kept field value is the usable capacity (footprint-1).
- weaknesses: The ++/-- bookkeeping is exactly the undocumented stored-value-is-footprint-minus-1 convention; double-free of the same slab corrupts the bucket chain (no guard).

### allocate_connections  ( bdeps_query.hpp:183 )
- task: Produces a slab of at least capacity usable slots — the engine behind every push, expand, and reserve; capacity returns by reference as the granted value.
- summary: Bump path (mask < bit_ceil(exact_cap), no fitting bucket): resize by exact_cap, write the field, return ~uindex (explicit) or uindex (implicit pow2). Free-list path: pop the smallest fitting bucket (countr_zero(mask & ~(cap_ceil-1))); a negative pop keeps its field with capacity=stored value; a positive pop yields a pow2 slab returned implicit only on exact fit, else a field storing footprint-1 is prepended.
- contract: requires: capacity != 0 (assert) and exact_cap <= 2^63 (assert — beyond it the bucket index walks the heads array OOB and the signed index wraps). guarantees: the returned index is a valid begin encoding; capacity (by-ref) ends as the granted usable value; an implicit request is honored only when the grant is exactly the requested pow2.
- weaknesses: The assert pair is the only guard — the 2^63 ceiling protects both the heads array and the signed index encoding; three return paths with two sign conventions on one screen.

### reserve_edge_list / reserve_connections_list / edge_reserve_all / get_expected_edges_per_node  ( bdeps_query.hpp:219 )
- task: Pre-buys arena headroom so later pushes stay off the vector realloc path, and sets the per-node growth heuristic that shapes future slabs.
- summary: reserve_edge_list: extra_later*2+2, early-out if vector capacity suffices, else reserve(size+max(capacity, extra_later)). reserve_connections_list: reserve(32+val). edge_reserve_all / get_expected_edges_per_node: set/get expected_edges_per_node_v. O(1) accessors; reserves as priced.
- contract: requires: nothing — idempotent and order-free. guarantees: after reserve_edge_list, at least doubled+2 headroom in vector capacity; the heuristic persists until changed or clear().
- weaknesses: The *2+2 and +32 constants are magic numbers tied to nothing documented; the heuristic is global state shared by all nodes.

### reserve_edge_list_impl  ( bdeps_query.hpp:237 )
- task: Relocates a slab to a bigger footprint when capacity is insufficient: allocate, copy the row, free the old slab — the realloc core under edge_list_expand.
- summary: new_capacity <= old_capacity: early-return with implicit_field=false — the caller's tail negation is then skipped, so a slab keeping its standing capacity is never re-encoded (a live positive length cannot flip negative). Otherwise allocate (the free list may re-grant a different capacity through the by-ref parameter), reset length to 0, copy the row element-wise through emplace_back_valid_impl, then implicit_field &= (requested == granted) and deallocate the old slab.
- contract: requires: implicit_field in = the caller's encoding intent; work happens only when new_capacity > old capacity. guarantees: on the no-alloc return, implicit_field=false and the descriptor is untouched; on realloc, the new slab holds exactly the old elements and the old footprint returns to its bucket.
- weaknesses: The granted-vs-requested conjunction is one uncommented line standing between an implicit request and a wrong length-sign; the copy loop is element-wise rather than memcpy.

### edge_list_expand  ( bdeps_query.hpp:259 )
- task: Guarantees room for add_count more elements, growing geometrically when the slab is tight — the growth brain behind every push.
- summary: Capacity suffices and !force_realloc → expand_valid_impl(add_count) in place. Else geo_cap=bit_ceil(count+add); extra_later=max(expected_edges_per_node_v, geo_cap); implicit_field=(geo_cap==extra_later) — geometric growth only, a dominating heuristic forces an explicit field. Relocate via reserve_edge_list_impl, expand, negate the length when implicit.
- contract: requires: any descriptor. guarantees: the row keeps its elements plus add_count live slots; capacity >= count+add; the encoding is implicit (negative length, pow2 capacity) iff the geometric need dominated the heuristic.
- weaknesses: Two growth knobs (global heuristic vs bit_ceil) interact through one equality test; force_realloc bypasses the capacity check entirely.

### edge_list_push_back  ( bdeps_query.hpp:276 )
- task: Appends one edge id to a node's slab — the hot path of edge insertion; includes an in-place promotion for exactly-full explicit slabs.
- summary: Fast path (explicit slab, exactly full, count+1 a single bit, !force_realloc): promote in place — begin=~begin (the field slot becomes data[0]), length grows then negates; the pushed value lands at the FRONT of the row, order [new, old...]. Else edge_list_expand(1, force). O(1) amortized.
- contract: requires: any descriptor; rows are unordered sets, so the front-insert order change is legal. guarantees: push_val is in the row; after a promotion the slab reads implicit with capacity bit_ceil(count+1) — exactly the old footprint, no realloc.
- weaknesses: The promotion is one uncommented line pair (284-287) — the front-insertion order change is invisible unless the encoding is internalized; the pow2-only condition is subtle.

### edge_list_delete  ( bdeps_query.hpp:294 )
- task: Frees a node's slab and nulls the descriptor in the same breath — the teardown and recycling primitive.
- summary: Computes old capacity, deallocate_connections(std::exchange(begin, 0), old_capacity), then length=0. The descriptor is taken by reference and reset, so a stale caller alias cannot point at the recycled slab.
- contract: requires: old_direct is a live slab (a second delete on the nulled descriptor hits the capacity-0 early-return, not a guard). guarantees: after return begin=0, length=0 — the descriptor reads as a fresh empty slab; the footprint returned to its bucket.
- weaknesses: None material — the 0/0 descriptor safely reads as empty capacity through every accessor.

### edge_list_push_back  ( bdeps_query.hpp:302 )
- task: Heuristic push overload: hints extra_later further insertions so the growth decision shapes the slab ahead of a batch.
- summary: force_realloc = (remaining capacity < extra_later && 2 < extra_later); temporarily raises expected_edges_per_node_v via std::exchange to max(old, count+extra_later), delegates to the bool overload, restores. The trailing force_realloc &= !!old-expectation suppresses a forced realloc when no expectation was ever set.
- contract: requires: extra_later is a genuine forward-looking hint. guarantees: the heuristic is restored on exit (noexcept, no throw paths); the push lands.
- weaknesses: Mutates and restores shared heuristic state per push — re-entrancy hazard and invisible coupling between pushes; the overload pair is ambiguous on an integer literal (push_back(node, v, 7) — bool vs uintlen_t is a compile error, not silent): spell false or a typed count.

### clear / operator std::span<const uintlen_t>  ( bdeps_query.hpp:318 )
- task: Returns the arena to fresh state (no live slabs, no free buckets, no heuristic) for container reuse; the span operator is the read-only arena view.
- summary: clear(): connections_list.clear(), mask=0, heuristic=0, all bit_width(uintlen_t(-1)) heads zeroed. operator span: hands the arena out as a span. O(1)/O(1) — the vector clear keeps its capacity.
- contract: requires: nothing. guarantees: the free-list world reads empty (the first allocate takes the bump path); the arena buffer is retained for the next build; descriptors copied out by value describe dead rows that read as empty spans through get_connections.
- weaknesses: External node copies outlive clear and alias recycled slots — their rows read as whatever the next build writes.

### base_node_id_t::operator bool  ( bdeps_query.hpp:43 )
- task: The validity probe of the node handle — real index or sentinel — the guard every bounds-checked face (get_node, get_node_cref, query, the is_inbounds-backed predicates) effectively sits behind. For callers testing an id before touching a graph.
- summary: Explicit conversion: true iff value != sentinel_v (uintlen_t(-1)) — the default-constructed id answers false. The negation face is operator! (value == sentinel_v). Because the conversion is explicit, if (id) and !id compile while a bare bool b = id does not — no accidental truthiness in APIs.
- contract: Pure, constexpr, noexcept. Input: nothing beyond the handle. Output: true iff the handle is not the sentinel; note index 0 answers true — zero is a valid id, only uintlen_t(-1) is the null marker.
- weaknesses: Sentinel-only discrimination — an out-of-range but non-sentinel id (node_id_t(99) on a 5-node graph) answers true; graph-relative validity is is_inbounds' question, so this probe alone never proves indexability.

### base_node_id_t::base_node_id_t  ( bdeps_query.hpp:51 )
- task: Manufactures the node handle — the default face mints the sentinel (invalid) id, the explicit face wraps a raw index; every id in the library enters through one of these two faces. For callers seeding ids from apply-list slots or iota views.
- summary: Default ctor: value keeps its member initializer sentinel_v = uintlen_t(-1) — the null handle, no user-written body. Explicit ctor base_node_id_t(uintlen_t i): value{i} — wraps the index with zero range knowledge. One word, MJZ_trivially_relocatable, both faces constexpr and noexcept; to_node_id_fn_ applies the explicit face elementwise, turning the uintlen_t vector into the id view the wave callbacks consume.
- contract: Input: i is any uintlen_t — unchecked; the id knows nothing of any graph's node_count. Output: a handle whose index() is i (the default face: the sentinel); explicit blocks implicit conversion from integers and everything else — every boxing site is visible at the call site.
- weaknesses: No validation — a stray uintlen_t(-1) from elsewhere aliases 'invalid', and every other out-of-range value is UB once ungated; the default and explicit faces share one name, so overload resolution between them is invisible in generic code.

### base_node_id_t::index  ( bdeps_query.hpp:52 )
- task: The raw-index accessor of the node handle — the integer the arena actually stores (vector slots, connection entries, apply-list words); the one seam between the typed id world and the uintlen_t storage. For every consumer that must index.
- summary: Returns the stored word verbatim — for a real handle the node's index into m.m_nodes; for a default/sentinel handle sentinel_v (uintlen_t(-1)), NOT 0. No validation, no clamping: the companion guard is is_inbounds (index() < node_count()), and dependency_node / format_node_state_dot index m.m_nodes[index()] directly on it.
- contract: Pure, constexpr, noexcept. Input: none. Output: exactly the stored word — the sentinel for a default-constructed handle, otherwise what the explicit ctor received. NOT guaranteed < node_count() for any graph; the caller gates.
- weaknesses: The sentinel leaks through — index() on a null handle yields uintlen_t(-1), which quietly indexes any vector out of bounds when ungated; nothing at this layer distinguishes sentinel from a bad-but-real index.

### base_edges_ids_t::emplace_back_valid_impl  ( bdeps_query.hpp:84 )
- task: The one-slot growth face of the connection list -- the push-back twin every dynamic edge append rides ( for callers appending exactly one connection ).
- summary: Literally expand_valid_impl(1) -- the count-1 face of the sign-encoded length arithmetic.
- contract: Input: the list in any state ( negative or nonnegative length ). Output: the slot index the new connection may take; the length moved by one toward the requested direction.
- weaknesses: None material -- the one-slot sugar of the expand face.

### base_edges_ids_t::capacity_field_index  ( bdeps_query.hpp:91 )
- task: Decodes where the capacity word sits when the begin index doubles as the capacity sentinel -- the reader for the negative-encoded begin face ( the arena views + the recycling sweeps ).
- summary: Answers ~m_connections_begin_index -- the one-complement of the stored begin. A negative begin means "the capacity word lives at ~begin", so the returned index is the slot the capacity occupies.
- contract: Input: nothing. Output: the capacity word slot iff has_capacity_field() -- a nonnegative begin complements to a huge index ( call only behind has_capacity_field() ).
- weaknesses: Meaningful only behind has_capacity_field() -- no assert.

### base_edges_ids_t::implicit_capacity  ( bdeps_query.hpp:98 )
- task: Answers how many more connections the current arena span can take without a re-reserve -- the grow-or-not gate for the edge append paths.
- summary: bit_branchless_teranary over the length sign: a nonpositive length ( the implicit-capacity face ) answers the spare count; a positive length answers 0 ( the span is exactly full in that direction ).
- contract: Input: nothing. Output: the count of further connections appendable before the next reserve; 0 when the length is positive.
- weaknesses: The two faces ( length sign ) mean the caller must know which regime it is in to interpret a nonzero answer.

### base_node_id_t::basic_format_specs_formatted_pv_fn_  ( bdeps_query.hpp:56 )
- task: The presentation-value hook for the node id -- what the byte_str formatting machinery calls to print a base_node_id_t.
- summary: Returns the id word ( this->value ) -- the sentinel answers its own word, a live id its index.
- contract: Input: the formatting context ( ignored ). Output: the raw value word for the formatter.
- weaknesses: The sentinel value prints as its huge word -- callers wanting "none" must pre-check operator bool.
