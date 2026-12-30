# search_depth_first.hpp -- 3 main-born entries
### calculate_depth_first_intervals  ( search_depth_first.hpp:36 )
- task: Iterative DFS computing preorder/postorder interval times with full edge classification — the walk the reach caches and the structuralizer ride.
- summary: Both times are ++timer from 1 (0 = unvisited — begin doubles as the visited mark); returns the final timer (= 2 x visited). The child cursor is stored INSIDE zero_init_interval_end: next = ~--end[node] (end runs 0,-1,-2,... while exploring, positive exit time on finish). Classification: the target's end still negative means back edge; else begin[u] <= begin[v] means forward, else cross. Events: entry/exit (parent, node, time); the four edge classes each receive the full edge_id_t (index/from/to).
- contract: Requires-clause pins (parent, node, time) entry/exit and (edge_id_t) per edge class, all noexcept. begin/end rows must be zero-init — a client pre-filling end corrupts the cursor. Output: intervals such that u is an ancestor of v iff begin[u] <= begin[v] and end[u] >= end[v]; the dfs_parent row; the timer return.
- weaknesses: The ~--end / sign-of-end overloading is nowhere explained in code; per-edge random access into begin/end (cache-unfriendly but O(1)); junk adjacency ids index client rows unchecked.

### calculate_depth_first_intervals  ( search_depth_first.hpp:113 )
- task: The callback-free face of the DFS walk — intervals and parents only.
- summary: Forwards to the events kernel with one dummy_lambda_t instance passed six times (base.hpp:40 — decltype([](auto&&...) noexcept{}), the library's uniform no-op sink).
- contract: As the kernel; the callbacks are discarded.
- weaknesses: None material.

### calculate_depth_first_intervals_given_both_dominance_intervals<version_v>  ( search_depth_first.hpp:137 )
- task: The structured-edge classifier: the DFS walk reporting every edge's class AND a `structured` flag read off the caller's dominance/post-dominance intervals — the irreducibility-removal probe.
- summary: Runs calculate_depth_first_intervals on the caller's scratch interval rows (zero allocation inside, re-zero between runs). The flag is u dom v || v dom u || v pdom u for tree/cross/forward edges, and exactly v dom u for back edges — so a false-flagged back edge is an IRREDUCIBLE back edge (a second entry into a cycle); an edge answering none of the three relations is a cross-edge goto.
- contract: Requires-clause carries the bool: tree/back/cross/forward callbacks take (edge_id_t, bool) noexcept; entry/exit are unchanged. The dominance and post-dominance rows must be full-graph interval pairs (0 = no interval, tolerated). Scratch begin/end/parent zero-init per run.
- weaknesses: The back-edge flag reads only dominance — a caller wanting honest tree/cross/forward flags on the full graph must pass full-graph pdom intervals too (one extra post-dominator pass).
