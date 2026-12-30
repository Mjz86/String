# color.hpp -- 7 main-born entries
### color_graph_greedy_by_order  ( color.hpp:37 )
- task: Greedy first-fit graph coloring in a caller-supplied order — the interference-coloring workhorse for register allocation.
- summary: The color array doubles as the neighbor-used bitmap: a colored slot holds (color << 1) | 1, uncolored is none_v ((x | 1) == none_v skips); per node — clear the tag bits of the neighbors' colors, take the first still-tagged color (or mint color_count), restore the tags, store the packed color; a final pass divides the tag bit out. color_count is the running max.
- contract: Input: undirected_graph — a symmetric forest (each node's row = its neighbors; the mirror contract rides the family's names); order — a sequence over node ids. Output: {colors, color_count} — a proper coloring iff the graph is truly symmetric; every colored node's color < color_count.
- weaknesses: The O(color_count) scan per node can go quadratic on dense graphs; the shift/tag encoding is uncommented in code; no doc banner.

### color_graph_greedy  ( color.hpp:71 )
- task: The default-order face of the greedy colorer — natural node order; the no-frills entry point.
- summary: The iota-order face: forwards into color_graph_greedy_by_order with iota(0, node_count).
- contract: Input: a symmetric undirected forest. Output: as the by-order face.
- weaknesses: Identity order is arbitrary — color quality rides on callers choosing by_order or the chordal face.

### color_timeline  ( color.hpp:82 )
- task: Interval-graph coloring: the minimum number of lanes covering a set of half-open timelines plus a per-timeline lane id; the live-range allocator's core.
- summary: Endpoint sweep over 2 events per non-empty timeline: sort (ends before begins at equal bounds — half-open semantics, touching timelines share a lane), then a free-list stack of recycled colors — pop on begin or mint color_count when empty, push on end; the color count is the max overlap. packed_keys mode packs (bound, is-begin, id) into one 64-bit key (33/32/1 split) so the sort is plain — no projecting comparator; the default mode sorts with a bounds-projecting comparator over (i << 1) | bit keys. Empty timelines stay none_v.
- contract: Input: timelines — a range of rows shaped like basic_index_range_t (bounds() = the half-open [begin, end); empty rows allowed); packed_keys = true requires 64-bit uintlen_t, bounds < 2^31 and ids < 2^32 (asserted). Output: ret of tsize entries — the lane id per timeline (none_v for empty) — plus color_count = the max overlap = the optimum; both key spellings answer the same colors and count within the packed face's bound.
- weaknesses: The packed face's 2^31 legality ceiling is assert-level (UB past it in release); the 33/32/1 constants carry no explanation; the unpacked comparator recomputes bounds per comparison — the packed mode exists precisely to avoid that.

### color_chordal_graph  ( color.hpp:155 )
- task: Optimal coloring of a chordal graph via MCS order + greedy; for perfect-elimination-shaped interference graphs.
- summary: Maximum-cardinality-search ordering (optimize_maximum_cardinality_search_ordering) + greedy = the optimal coloring for chordal graphs; a one-line composition of two in-tree kernels.
- contract: Input: an undirected CHORDAL graph — no chordality check, the caller owns the contract. Output: {colors, color_count} = the optimal coloring.
- weaknesses: No chordality verification — non-chordal input silently answers a greedy coloring (still proper, possibly non-optimal).

### assign_locations_linear_scan  ( color.hpp:164 )
- task: Maps live ranges to locations — registers for the first register_count colors, spill slots for the rest; the regalloc landing face over color_timeline.
- summary: Interval coloring plus a threshold split (not the Poletto active-list algorithm despite the name): color_timeline over the {source, begin, span} ranges; colors < register_count become registers (flag true, location = the color), the rest become spill slots renumbered from 0 (flag false, location = color − register_count); returns {reg_count = min(color_count, register_count), spill_count = color_count − reg_count}.
- contract: Input: live_ranges — rows structured-binding to (source, begin, span); register_count; on_assignment(reg_count, spill_count, source, is_register, location) noexcept (requires-clause). Output: every range gets exactly one callback, inline in timeline order; the pair of counts.
- weaknesses: The name promises linear scan but the algorithm is a thresholded interval coloring — misleading in a register-allocation context; spill slot ids restart at 0 and collide with register ids in client bookkeeping unless the bool flag is respected; zero-span (never-live) ranges fall to the spill branch with a wrapped location (none_v − register_count).

### assign_locations_linear_scan_compact  ( color.hpp:205 )
- task: Same location assignment as the plain face but spilled ranges get a second coloring pass so non-overlapping spills share slots — compacted stack slots.
- summary: Like the plain face, but the spilled ranges get a second color_timeline pass so non-overlapping spills share slots; register callbacks fire first in timeline order, spill callbacks after them with the compacted slot ids; returns {used_registers, spilled_count}.
- contract: Input: same shape as the plain face; on_assignment(used_registers, spilled_count, source, false, slot). Output: caution — spilled_count is the first pass's (color_count − registers), not the compacted slot count (the second pass's slot_count is std::ignore'd).
- weaknesses: The reported spill count is the un-compacted one; zero-span ranges disagree with the plain face's location (the none_v sentinel vs the wrapped value); spill callbacks arrive after all register callbacks (out of timeline order); two arenas per call.

### build_interference_undirected_graph  ( color.hpp:257 )
- task: Builds the undirected interference graph (symmetric CSR) for register allocation: every pair of variables whose overlap predicate fires becomes an edge. Feeds the greedy/chordal coloring faces of color.hpp.
- summary: Undirected interference CSR over a caller-supplied overlap predicate: each pair (a,b) with a<b is kept when has_interference(a,b) — a nested iota|iota|filter|transform pipeline into make_basic_undirect_forest_from_directed; the requires-clause demands predicate symmetry.
- contract: Input: node_count = the number of variables; has_interference(a,b) noexcept, bool-returning, symmetric (contract only — the requires-clause checks invocability, not the values). Output: traversal_result_t — symmetric undirected CSR with node_count rows; each kept pair lands in both endpoint rows, row a ascending in b.
- weaknesses: Quadratic predicate calls by construction — interval-shaped interference should ride color_timeline directly (sweep-line); the symmetry requirement is contract-only, nothing checks the values agree.
