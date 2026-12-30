# search_dominance_intervals.hpp -- 5 main-born entries
### calculate_dominance_intervals_given_dominators_and_forest  ( search_dominance_intervals.hpp:36 )
- task: Preorder/postorder intervals over the DOMINATOR forest with an entry/exit event stream — the rows the dominance test u dom v iff [begin_u,end_u] contains [begin_v,end_v] needs.
- summary: Roots are filtered from visit_order by idom==i || idom==-1; -1 roots get a singleton [t, t+1] interval (node_entry/node_exit both fire at depth 0); children are walked via the forest CSR with end again doubling as cursor (next = end++), parent from the idom array. node_entry(+node, +depth, +timer) fires when a node's interval opens, node_exit(+node, +depth, +timer) when it closes; the timer values are exactly the ones written into the begin/end rows, and the depth counts 1 + the strict-dominator chain length (0 for the -1 singles).
- contract: Requires-clause probes (uintlen_t, uintlen_t, uintlen_t) with + copies, noexcept. begin/end zero-init (end is the walk cursor). visit_order may list all nodes — only idom-self/-1 roots start walks. Output: the intervals plus the paired event stream; returns the final timer.
- weaknesses: The singleton-interval reasoning (why a root cannot spuriously dominate) is left to the reader; the end-cursor discipline differs from the DFS version's (~pre-decrement vs post-increment) — two spellings of one trick; the depth is walk-local bookkeeping — a persistent row needs the depth variant.

### calculate_dominance_intervals_given_dominators_and_forest  ( search_dominance_intervals.hpp:100 )
- task: The plain five-argument face — dominator-forest intervals only, no event stream.
- summary: Forwards to the events kernel with two dummy_lambda_t{} callbacks — identical walk, no observable stream.
- contract: As the kernel; zero-init rows.
- weaknesses: None material.

### calculate_dominance_intervals_and_depth_given_dominators_and_forest  ( search_dominance_intervals.hpp:119 )
- task: The depth face — dominator-forest intervals plus a per-node dominator-depth row.
- summary: The same walk with node_entry capturing (node, depth) into zero_init_depth[node] — the entry-time depth (1 + the strict-dominator chain, 0 for the -1 singles and every never-entered row slot) — and a dummy exit callback.
- contract: As the kernel; zero_init_depth zero-init. Output: a depth row where 0 means both "no depth" and "unreachable".
- weaknesses: None material.

### calculate_dominance_intervals_given_dominators_and_forest  ( search_dominance_intervals.hpp:139 )
- task: The vector-returning face — both interval rows allocated for you.
- summary: Allocates both interval arrays zero-init (std::vector<uintlen_t>(sz)), drives the kernel with views::iota, returns the {begin, end} pair.
- contract: Input: a dominator forest consistent with the idoms row (make_dominator_forest_given_dominators output). Output: two length-n rows, zero where never entered.
- weaknesses: None material.

### calculate_depth_given_immediate_dominators  ( search_dominance_intervals.hpp:154 )
- task: Fills a zeroed depth buffer from an immediate-dominators array — 1-based node depths in the dominator forest (root = 1) plus the max. For callers holding idoms and wanting the depth column (the ssa_linear_analysis max-depth field, the wellsdeep differential re-derivation).
- summary: For each node — skipping idom == none_v nodes and already-memoized slots — the measure loop walks the idom chain upward counting steps until it reaches a node with a known depth; a self-idom node is the ROOT and gets depth 1 on contact. The backfill loop then walks from the leaf again writing the running count with post-decrement (each chain node one less) and stops at the first nonzero slot — every node on the walked prefix lands its own depth, memoized for later leaves. Depth is the node count of the idom chain to the root inclusive (root 1); the max over all nodes is returned.
- contract: Input: `zero_init_depth` ZERO-initialized at the idoms' size (the 0 slot IS the memoization sentinel); `immediate_dominators` read-only, where every chain TERMINATES — at a self-idom root (`idom[r] == r`) or an already-memoized node; `idom == none_v` marks excluded nodes (they keep depth 0), but a chain RUNNING INTO a none_v node is assert-only UB. Output: `depth[node]` = the chain length in nodes (root 1), 0 for excluded nodes; the max depth returned.
- weaknesses: Termination is an input assumption — a cyclic idom chain with no self-root spins forever in release (the `depth <= sz` assert is the only witness); idom == none_v mid-chain is UB, not an error return; depth 0 is ambiguous between excluded and unvisited; none_v-rooted conventions get no depths at all.
