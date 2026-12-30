# optimize.hpp -- 7 main-born entries
### optimize_transformer_ordering_graph  ( optimize.hpp:37 )
- task: Relabels a graph's nodes by a transformer key (banding/locality renumbering) and rebuilds the CSR under the new labels. Returns {order, reindexed graph} for pipeline consumers.
- summary: Composes optimize_transformer_ordering (bijective.hpp — sorts the iota vector by the transformer key) with organize_graph_edges (per-row sort by transformed key) and .transform(order); returns {order, reindexed graph}.
- contract: Input: basic_forest_t rows of node ids; index_transformer(uintlen_t) noexcept returning a <-comparable key. Output: pair {order = the node permutation sorted by key, graph = basic_forest_t over vector with the same node/edge counts, rows sorted by transformed key then relabeled through order}.
- weaknesses: No doc banner; three allocations (order, organized CSR, transformed CSR); the header includes bijective.hpp directly for the ordering primitive.

### trim_to_directed_graph_edges  ( optimize.hpp:56 )
- task: Filters each row's outgoing arcs through a predicate and rebuilds the CSR — the default comp keeps only j > i, dropping back-edges (a forward/DAG-shaped view of any digraph). For acyclicity-oriented consumers.
- summary: Keeps only row entries j satisfying comp(i, j) (default less → j > i, the forward edges); rebuilds a tighter CSR with the node count preserved and entries in original row order.
- contract: Input: comp(node_index, target) noexcept → bool, called with the row owner and each entry. Output: traversal_result_t — same node_count, only the kept arcs, stable row order; junk arcs (target >= node_count) pass through comp unguarded into the output.
- weaknesses: No junk-target guard — arcs to v >= node_count ride comp into the output; the comp call shape (owner, target) differs from organize_graph_edges' (target, target), easy to mix up.

### organize_graph_edges  ( optimize.hpp:80 )
- task: Rebuilds the CSR with each adjacency row sorted by comp (default ascending target) — the canonical sorted-graph form for row binary search and canon-graph checks.
- summary: Per-row partial_sort_copy into an exactly-sized output span (n_out == n_in, so a full per-row sort), rebuilding a sorted-adjacency CSR; no arcs are dropped.
- contract: Input: comp(a, b) noexcept → bool — invoked with two row entries (targets), despite the requires-clause naming them (node_index, adj_index). Output: traversal_result_t — same node/edge counts, each row sorted by comp; order among equal targets unspecified.
- weaknesses: partial_sort_copy with equal sizes is an obscure spelling of 'sort each row'; the comp call shape contradicts the requires-clause naming.

### optimize_maximum_cardinality_search_ordering  ( optimize.hpp:103 )
- task: Maximum-cardinality-search ordering (Tarjan–Yannakakis): repeatedly take the vertex with the most already-selected neighbors. The ordering that makes greedy coloring exact on chordal graphs (feeds color_chordal_graph) and a general reordering heuristic.
- summary: MCS via doubly-linked bucket lists: the reversed given order seeds bucket 0; each step unlinks the head of the highest bucket, scans its row in reverse, and bumps each unselected neighbor up one bucket (capped at sz-1); the output is written into a 5N single arena (order + next + prev + head + complement-encoded priority), RAII-trimmed to N.
- contract: Input: basic_forest_t rows; order = an index range ranking the nodes (its reverse seeds the lists — earlier-in-order nodes sit at the bucket heads). Output: vector<uintlen_t> of N entries — a permutation of [0,N) (all nodes get selected); isolated nodes trail in seed order.
- weaknesses: Zero comments — the complement priority, the cap, and the reversed seeding are unexplained; priority_list_head doubles as the bucket-head array (sz entries, buckets 0..sz-1); the defensive early return can hand back a short vector if the seeding invariant ever breaks.

### optimize_maximum_cardinality_search_ordering  ( optimize.hpp:174 )
- task: MCS with the identity ranking — the common entry point when no caller seed order is needed.
- summary: Iota-order face of MCS — forwards std::views::iota(0, node_count()) as the seed order.
- contract: Input: graph rows. Output: the MCS permutation of [0,N).
- weaknesses: THE CAPPED ODD-CYCLE DROP ( a gdb find , the late bounds abort ' s own cause ) : the depth_cap guard stopped the unbounded recursion but the capped branch DROPPED the neighborhood uncolored -- the -1 sentinel then reached the compaction ' s remap ( the OOB abort ) ; the fix : the capped branch paints one-per-color ( the safety net ) . THE PARTIAL-SEED DROP ( the prior find , the ruling pending ) : SEEDED nodes silently lost when a popped row carries an unseeded neighbor ( the bucket-0 head clobber ) . else the prior weaknesses stand .

### optimize_maximum_bucket_ordering  ( optimize.hpp:182 )
- task: Generic descending bucket sort of the nodes by a client key bounded by bucket_max — the machinery under the degree orderings; useful whenever a bounded integer key needs a descending order in linear time.
- summary: Singly-linked bucket lists seeded from the REVERSED order (each node pushed at its bucket's head), then one monotone walk from max_deg down pops heads into the output; a (2N + 1 + bucket_max) single arena, RAII-trimmed.
- contract: Input: bucket_fn(node) → uintlen_t key with key <= bucket_max (asserted); order = an index range over [0,N). Output: vector<uintlen_t> — all N nodes in non-increasing key order, ties in order-sequence.
- weaknesses: No comments; bucket_max must bound every key — the degree face passes edge_count, a safe but oversized cap (the arena grows by E words); the assert fires otherwise.

### optimize_maximum_degree_ordering  ( optimize.hpp:222 )
- task: Orders nodes by descending degree (max-degree-first) — a cheap bandwidth/locality heuristic reordering; both the order-carrying and the iota face.
- summary: Degree-keyed faces of optimize_maximum_bucket_ordering: bucket_fn = the row size, bucket_max = edge_count.
- contract: Input: graph rows; the order face takes an index range over the nodes. Output: the nodes in non-increasing degree order, ties in order-sequence.
- weaknesses: The same uncommented arena as the bucket kernel; edge_count is a loose cap for low-degree graphs.
