# dom_dominators.hpp -- 10 main-born entries
### calculate_dominators_from_entry_and_ranges (the row-range kernel)  ( dom_dominators.hpp:32 )
- task: Computes the immediate-dominator array for one entry over a successor+predecessor row pair — the kernel every dom face rides, for control-flow and dependency analyses that need "who dominates whom".
- summary: Appends n idoms to ret (unreached nodes keep uintlen_t(-1)). ret itself is grown to 8n and used as a bump arena: eight n-spans — idom, bucket head/next, sdom-ordinal, idfs, dfs-parent, DSU label/parent — with a two-phase fill (first 4n slots -1, second 4n zero) so every consumer's sentinel is right. Junk ids (>= n or -1) are skipped in both sweeps — the DFS skip advances the cursor, the pred loop continues.
- contract: Requires: rows indexable for [0,n); entry_node < n is assert-only (release OOB); garbage edge ids tolerated (skipped). ret may be pre-filled — the prefix is preserved, idoms land after it. Guarantees: final size prefix+n; idom[entry]=entry; unreached nodes -1; the final resize never reallocates (assert + MJZ_JUST_ASSUME_).
- weaknesses: entry_node bound is assert-only; total_node_count*8 overflow assert-only; zero comments on the ~-sentinel and eval trickery; identifier typos throughout (immediate*, ordinal*, intact).

### calculate_post_dominators_from_exit  ( dom_dominators.hpp:220 )
- task: Post-dominators from a single exit — "what must every path to the exit pass through".
- summary: Thin face — swaps the succ/pred forests into the kernel: post-dominators are dominators of the reversed graph.
- contract: Kernel contract with the forests swapped and exit_node as entry; exit_node < n assert-only. Output: a fresh vector of n idoms; nodes that cannot reach the exit keep -1.
- weaknesses: None material (allocates where a by-ref caller could reuse).

### calculate_dominators_from_entry(entry_node, edge_of_node_, pred_of_node_) -> std::vector<uintlen_t>  ( dom_dominators.hpp:231 )
- task: By-value face of the dominator kernel — the convenient one-shot form.
- summary: Empty vector + kernel; returns n idoms (-1 for unreached).
- contract: Kernel contract; entry_node bound assert-only. Output: a fresh vector of exactly n.
- weaknesses: None material.

### calculate_dominators_from_entries_impl  ( dom_dominators.hpp:387 )
- task: Multi-entry dominators via a synthetic root — the shared engine of the from_entries family.
- summary: Appends a new root node (root_node = node_count) whose edge row is the entries, runs the single-entry kernel with edge_of_node_.make_inv() as preds, then rewrites idoms[node]==root to node and truncates to n. The forest is taken by value and mutated in place.
- contract: Input: any index range of entries; the forest is consumed by value. Entries with junk ids >= n are NOT guarded (the root row feeds the DFS unchecked). Output: n idoms, entry roots point at themselves.
- weaknesses: Junk entries unguarded; make_inv() is an O(n+m) inversion the pred faces avoid entirely.

### calculate_dominators_from_entries  ( dom_dominators.hpp:407 )
- task: Multi-entry dominators face over any forest row type.
- summary: Materializes make_basic_forest(edge_of_node_.range()) — one O(n+m) copy into vector-backed storage — and forwards to _impl.
- contract: Input: any basic_forest_t row type plus an entries index range. Output: n idoms; entries are self-rooted.
- weaknesses: Always copies, even when the input is already vector-backed.

### calculate_post_dominators_from_exits  ( dom_dominators.hpp:418 )
- task: Multi-exit post-dominators — "what must every path to any exit pass through".
- summary: Face: inverts the graph once (make_basic_inv_forest), then runs the entries machinery on the inverse — post-dominators from exits equal dominators from entries on the reversed graph.
- contract: Input: exits index range plus any forest row type. Output: n idoms; nodes reaching no exit keep -1.
- weaknesses: Double inversion — the face inverts and _impl's make_inv re-inverts to recover "preds"; the duality is uncommented.

### calculate_dominators_from_vroot_pred_impl  ( dom_dominators.hpp:243 )
- task: Multi-entry dominators driven by an entry PREDICATE — the entries set never materializes; the zero-copy alternative to _impl for callers that already hold both forests.
- summary: Wraps both graphs in lazy extended views over iota(0, root+1): the virtual root's edge row is [0,root) mapped through is_entry_node (entry becomes the node id, else -1 garbage the kernel skips), and every real node's pred row gets one appended virtual slot (is_entry_node(node) ? root : -1). Runs the unmodified kernel with entry = root, then rewrites idom==root to node and truncates to n.
- contract: Requires-clause: bool(is_entry_node(+node)) noexcept. Rows may carry garbage >= total_node_count — skipped by the kernel in both sweeps. ret may be pre-filled: the prefix survives (ret_offset = ret.size()), idoms land after it. Output: n idoms; predicate-true roots self-rooted.
- weaknesses: The root row always has n slots — n predicate calls even for a single entry; the predicate must be noexcept.

### calculate_dominators_from_entries_pred(ret, is_entry_node, edge_of_node_, pred_of_node_) -> {void ror / void CSR / vector CSR}  ( dom_dominators.hpp:299 )
- task: The predicate-driven from_entries family in the library's two storage conventions — for callers whose entry set is a predicate (flag boards, masks), not a list.
- summary: Three forms: the ror face (any indexable row containers — a one-line forwarder into the vroot impl); the CSR face re-points through .range() (the family's convention: CSR uses ror under the hood); the value face is the empty-vector + void-face convenience.
- contract: All three carry the requires-clause bool(is_entry_node(+node)) noexcept. The CSR faces take basic_forest_t; the value face returns a fresh vector. Output: n idoms appended to ret (or returned), predicate-true roots self-rooted.
- weaknesses: None material.

### calculate_post_dominators_from_exits_pred(ret, is_exit_node, edge_of_node_, pred_of_node_) -> {void ror / void CSR / vector CSR}  ( dom_dominators.hpp:343 )
- task: The exit-predicate twin: post-dominators for callers whose exit set is a predicate.
- summary: The same pred machinery over the REVERSED graph — the two forests are swapped at the call, the mirror of calculate_post_dominators_from_exit's swap: post-dominators from exits equal dominators from entries on the reversed graph where the "entries" are the exits.
- contract: Requires-clause bool(is_exit_node(+node)) noexcept on all three forms; the ret prefix survives, n idoms appended (or returned fresh).
- weaknesses: None material.

### calculate_dominators_given_sorted_sccs_from_entry  ( dom_dominators.hpp:432 )
- task: Pre-LT dominators for callers that already hold SCCs in topological order — deprecated (MJZ_DEPRECATED_R: "SCC entry and order requirements that are not required in calculate_dominators_from_entry").
- summary: Assigns a frozen ordinal by walking SCCs in reverse topological sequence (entry first), then fixpoint-iterates per SCC: each node's dominator-ordinal is an LCA-by-climbing over its reached preds, repeating until stable.
- contract: Input: scc_forest_with_topological_sequence — SCCs in topological order (walked reversed); preds_of_node defines n; the entry must lead the frozen ordering. Output: monotonic_dominator_ordinal truncated to n (the first half of a 2n scratch vector).
- weaknesses: Worst-case super-linear and undocumented; the convergence gate is subtle and uncommented; superseded by the LT kernel.
