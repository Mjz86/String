# scc_components.hpp -- 6 main-born entries
### calculate_strongly_connected_components_with_order_get_scc_count  ( scc_components.hpp:33 )
- task: The iterative Tarjan SCC kernel the whole family rides: partitions the nodes into strongly connected components inside the caller's vector and returns the component count.
- summary: iterative Tarjan: `frozen_ordinal` is a 3-state per-node word (0 = unvisited, positive = on-stack discovery ordinal, negative = finalized via `frozen = 1 + ~frozen`), `monotone_lowest_ahead` = lowlink, explicit two-word call stack (node, edge index), active stack holds the current SCC path; on lowlink == ordinal it pops the SCC row and records its start. `ret` doubles as the whole arena: 7n words (2n answer, 5n scratch) bump-allocated as subspans of the appended region; members are copied up by `scc_count` slots at the end so the flat layout is `[starts][members]`.
- contract: requires: `edge_of_node_` a well-formed CSR forest; `entry_node_order` yields node ids < node_count (asserted); edge targets valid node ids -- only asserts guard the entry ids, a junk target indexes the scratch arena OOB in release; `n*7 + ret.size()` must not overflow uintlen_t (asserted); `ret`'s prior content is preserved, the answer is appended. Output: `ret` resized to old size + scc_count + member count, layout `[starts][members]`; returns scc_count; every node lands in exactly one row; rows come out in reverse topological order.
- weaknesses: `asserts(parent_node_i < total_node_count)` is the only junk guard -- a junk edge target indexes `frozen_ordinal` OOB in release; no callbacks (the family's event pattern is absent); no doc banner; `ret_reserve_span` naming is opaque.

### calculate_strongly_connected_components_with_order_iota  ( scc_components.hpp:147 )
- task: Zero-copy SCC face: runs the kernel over the caller's `ret` and answers two index windows (an implicit CSR skeleton) instead of copying members.
- summary: zero-copy face: runs the kernel, then returns `basic_iota_forest_t{edges_index = iota(base, base+scc_count), nodes_index_index = iota(base+scc_count, ret.size())}` -- two `basic_index_range_t` windows over the caller's `ret` storage: the row-starts region and the members region.
- contract: requires: the kernel's contract on `edge_of_node_` and `entry_node_order`; `ret` is caller storage whose prior content is preserved and appended to. Output: the windows reference `[base, base+scc_count)` and `[base+scc_count, ret.size())` with `ret` holding `[starts][members]`; keep `ret` alive for the windows to stay valid.
- weaknesses: field naming looks inverted -- `edges_index` points at the row-boundary (nodes_index) region and `nodes_index_index` at the element (edges) region, opposite of `basic_forest_t{edges, nodes_index}`; `basic_iota_forest_t` is a bare aggregate with no methods and no other producer, so the intended reading is unverifiable from the repo.

### calculate_strongly_connected_components_with_order  ( scc_components.hpp:167 )
- task: The copying SCC face: the partition as a standard `traversal_result_t` CSR forest (one row per SCC), for callers that want the family's usual answer type.
- summary: copying face: kernel into `ret.nodes_index`, then members copied into `ret.edges`, starts kept as `nodes_index` (resized to base+scc_count).
- contract: requires: the kernel's clean-CSR and entry-order contract. Output: `traversal_result_t` with `nodes_index` = the scc_count row starts and `edges` = the member nodes; a well-formed CSR forest (first row starts at 0, sorted starts); rows in reverse topological order.
- weaknesses: one extra O(n) copy vs the iota face.

### calculate_strongly_connected_components_with_entry  ( scc_components.hpp:186 )
- task: SCC partition anchored at a chosen entry node: the DFS visit starts there then wraps through the rest, for callers needing entry-anchored determinism.
- summary: face: `views::iota(entry, entry+n) | transform(wrap)` -- starts the DFS at `entry_node` then wraps to 0..entry-1 so every node is visited even if unreachable from the entry.
- contract: requires: entry_node <= node_count for the wrap to yield valid ids (not asserted); the kernel's clean-CSR contract. Output: same `traversal_result_t` as with_order; the entry's DFS subtree is walked first.
- weaknesses: entry_node > node_count silently yields junk entry ids (the wrap unwraps to values >= n); the entry's own SCC is not necessarily the first row -- Tarjan emits the DFS's sink components first.

### calculate_strongly_connected_components  ( scc_components.hpp:201 )
- task: The default SCC face: the full partition with nodes visited in id order -- one call for the plain question.
- summary: plain face: `views::iota(n ^ n, n)` (the xor-zero idiom) over all nodes -- a one-line forward to with_order.
- contract: requires: clean CSR rows (the kernel's asserts-only tolerance). Output: `traversal_result_t` forest, rows = SCCs in reverse topological order; the file's only comment, sitting above this face, states that order.
- weaknesses: the family's output-order contract is stated by the one comment above this face, nowhere else.

### calculate_strongly_connected_components_with_index  ( scc_components.hpp:212 )
- task: The two-answer face: the SCC forest plus the node -> SCC-row map, one call for partition and labeling.
- summary: the convenience pair: the plain iota-entry forest PLUS the node -> scc row map in one answer -- the map filled off `sccs.joined_edge_range()` (one `edge_id_t` per member, from = the component's row id, to = the member node), folded into the pair's struct-of-arrays instead of a client-allocated row.
- contract: requires: clean CSR rows (the map indexes the raw edge targets). Output: pair_t{`sccs` forest, `scc_indices` vector}: the map zero-initialized then fully overwritten (every node lands in exactly one row, so it is total); rows in reverse topological order.
- weaknesses: the pair build materializes the map even for consumers wanting only the forest (the plain face stays the lighter spelling).
