# ssa_edge_class.hpp -- 4 main-born entries
### edge_class_grouped_t::slot_in_class  ( ssa_edge_class.hpp:34 )
- task: The within-class ordinal of an edge in the regrouped CSR — the edge's position inside its (source, class) group; for consumers that need class-local slots.
- summary: Direct offset subtraction: edge_index minus class_start[edge_source · class_count + cls]; asserts cls < class_count and edge_index >= the class start.
- contract: Input: edge_index — a NEW (regrouped) edge index; cls — the class id; edge_source — the owning node. Output: the 0-based slot inside the class block; the asserts are the caller's preconditions.
- weaknesses: The caller must know the source node — the two-argument overloads fix that.

### edge_class_grouped_t::class_of_slot  ( ssa_edge_class.hpp:41 )
- task: Which class a regrouped edge belongs to — the inverse lookup of slot_in_class; for consumers walking the regrouped CSR.
- summary: Binary search — std::ranges::upper_bound over the lazily-transformed class-start view of the source's row — answering the class holding the edge index.
- contract: Input: a new edge index and its source node; class_count != 0 (asserted). Output: the class id in [0, class_count).
- weaknesses: Subtle for readers — the trailing minus one is the half-open convention.

### edge_class_grouped_t::slot_in_class(edge_index, cls) / class_of_slot  ( ssa_edge_class.hpp:53 )
- task: The source-resolving defaults of the two lookups — the caller knows only the edge index; for quick one-off queries over the regrouped CSR.
- summary: Convenience overloads resolving the edge's source node via result.get_edge_from(edge_index) — an upper_bound over the CSR's nodes_index — then the explicit-source faces.
- contract: Input: a new edge index present in the regrouped result. Output: the slot / the class, as the explicit-source faces.
- weaknesses: The extra binary search per call — prefer the explicit-source faces in hot loops.

### make_edge_class_grouped_forest  ( ssa_edge_class.hpp:65 )
- task: Regroups a forest's out-edges by a caller class function (edge kinds) into a class-sorted CSR plus the old-to-new edge permutation; for edge-partitioned traversals such as classified CFG edges in SSA passes.
- summary: Counting-sort of the edges into per-(node, class) groups — three passes: count per (block, cls); exclusive prefix over the node-major grid (std::exchange running total — begin offsets land in the first half of a doubled class_start arena, write cursors in the second); scatter writing the edge target and recording old_edge_to_new, with nodes_index[block] = the block's first class begin. The doubled arena is trimmed to the begin-offset half at the end.
- contract: Input: succ_of_block — a forward CSR; edge_class(edge_id_t) -> uintlen_t class < class_count_ (asserted); class_count_. Output: result — a forward CSR with each block's out-edges reordered by class; class_start — the node × class begin-offset grid (N·C entries); old_edge_to_new — the old-to-new edge permutation; class_count copied.
- weaknesses: The dense N·C grid is paid even when most (node, class) cells are empty — sparse groupings carry dead grid entries.
