# idf_frontiers.hpp -- 6 main-born entries
### calculate_inverse_dominance_frontiers_given_dominators  ( idf_frontiers.hpp:33 )
- task: Inverse dominance frontiers (per y: the nodes whose DF contains y) from idoms plus preds; the kernel DF, PDF and phi placement build on.
- summary: Per node y: pred runners walk up the idom chain (stopping at idom(y), the -1 sentinel, or an already-marked runner); visited runners join y's IDF via an intrusive list threaded through a shared -1-filled marker array (-2 = tail). Materialization pops the list LIFO, filters through keep_idf, and resets each popped marker -- amortized cleanup.
- contract: Input: immediate_dominators sized n (idom[y] == y marks a root); preds forest rows = predecessor ids; keep_idf(node, stop_node, current_inverse_frontiers_head, offset_of_idf) -> bool (requires-clause); out-of-range ids index OOB. Output: traversal_result_t -- row y = kept IDF members in reverse discovery (LIFO) order; rows exist for every node, possibly empty.
- weaknesses: Rows materialize in reverse runner order -- deterministic but unsorted (only the iterated kernel canonicalizes); the filter receives raw internals (head node, row offset) instead of a clean pair.

### calculate_inverse_dominance_frontiers_given_dominators  ( idf_frontiers.hpp:98 )
- task: Keep-all face of the IDF kernel; the everyday call for full IDF forests.
- summary: Forwards to the filtered kernel with [](auto&&...) noexcept { return true; }.
- contract: Input: as the filtered kernel minus the filter. Output: full IDF rows (no member dropped).
- weaknesses: None beyond the kernel's own.

### calculate_dominance_frontiers_given_dominators  ( idf_frontiers.hpp:110 )
- task: Dominance frontiers (per x: the y where x dominates a pred but not y itself) -- the phi-placement input.
- summary: DF = inverse of IDF: runs the IDF kernel with a remapping filter (the kernel's head node is the DF owner, its y the frontier) and .make_inv()s the result. The user filter sees (df_owner, frontier).
- contract: Input: as the IDF kernel; keep_idf(df_owner, frontier) -> bool (requires-clause). Output: traversal_result_t -- row x = DF(x) members, produced by full CSR inversion (fresh allocation).
- weaknesses: make_inv is a full extra materialization a direct successor-runner variant would avoid; the argument relabeling forces the reader to track the inversion.

### calculate_dominance_frontiers_given_dominators  ( idf_frontiers.hpp:130 )
- task: Plain DF face -- full frontiers, no filter.
- summary: The IDF kernel with keep-all, then make_inv.
- contract: Input: as the filtered DF minus the filter. Output: full DF rows.
- weaknesses: None beyond the kernel's own.

### calculate_post_dominance_frontiers_given_post_dominators  ( idf_frontiers.hpp:143 )
- task: Post-dominance frontiers -- control-dependence style queries over the reversed problem.
- summary: PDF = DF of the reversed problem: forwards edges_of_node (the successor forest) into the DF kernel's preds slot -- successors play the predecessor role under post-dominance.
- contract: Input: immediate_post_dominators sized n (self marks exits); edges_of_node = successor forest rows. Output: traversal_result_t -- row y = PDF(y).
- weaknesses: The succ-into-preds swap is uncommented -- both forests are basic_forest_t, so passing the wrong one type-checks.

### calculate_post_dominance_frontiers_given_post_dominators  ( idf_frontiers.hpp:155 )
- task: Filtering face of the PDF computation.
- summary: Forwards to the DF kernel with keep_pdf(dest, src); the requires-clause fixes the filter's argument order.
- contract: Input: as plain PDF plus keep_pdf(dest, src) -> bool (requires-clause). Output: filtered PDF rows.
- weaknesses: None beyond the kernel's own.
