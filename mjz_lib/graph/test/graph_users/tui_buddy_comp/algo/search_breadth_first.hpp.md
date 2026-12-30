# search_breadth_first.hpp -- 3 main-born entries
### calculate_breadth_first_levels_and_parent  ( search_breadth_first.hpp:37 )
- task: Multi-root BFS with levels and parents — the reference implementation of the family's kernel+callbacks pattern (zero allocation, client-owned buffers).
- summary: zero_init_level doubles as the visited mark (0 = unvisited, levels 1-based); roots come from visit_order in order (duplicate roots absorbed by the level check); uninit_bfs_parent[root] = none_v. Events: entry(parent, node, level); tree and non-tree edges each receive the full edge_id_t (index = flat CSR slot, from, to). Returns {max_level, visited_count}.
- contract: Requires-clause pins the callback shapes ((parent, node, level) / (edge_id_t) / (edge_id_t), all noexcept). zero_init_level must be zero-initialized; bfs_order/bfs_parent sized >= n. Junk node ids in visit_order or adjacency rows index the client arrays unchecked (contract-by-naming only). Output: {max_level, head} — head is the enqueued (visited) count.
- weaknesses: Level numbering starts at 1 (0 reserved for unvisited) — a client-facing quirk, undocumented; junk ids unchecked; the per-slot .to lookup is a random access per arc (cache-unfriendly but O(1)).

### calculate_breadth_first_levels_no_parent  ( search_breadth_first.hpp:91 )
- task: Parentless BFS — levels and membership without parent tracking; the kernel for_each_unreachable_block rides.
- summary: Same BFS minus the parent row (the entry event is 2-arg (node, level); edge events carry edge_id_t). The body is a near-verbatim copy of the and_parent kernel with the parent stores deleted.
- contract: Requires-clause pins the (node, level) entry and (edge_id_t) edge callbacks; zero_init_level zero-initialized. Output: {max_level, visited_count}.
- weaknesses: Duplicated walk — the canon way would be one kernel plus an opt-out; the two bodies can drift (they already differ in callback arity). Multi-seed calls: the level row answers the FIRST seed's drain that reaches a node, not the distance-to-the-seed-set — members of a seeded cycle reach each other, so hop depths read wrong while membership reads right (distance-to-set needs one BFS per set or the condensation). Levels are 1-based, 0 = unvisited.

### for_each_unreachable_block  ( search_breadth_first.hpp:139 )
- task: Which nodes cannot be reached from the entries — dead-block detection.
- summary: Runs the parentless BFS with three dummies over entries_range in a 2n zero-init scratch vector, then scans node_index_range() firing the callback for every node whose level is still 0; returns the unreachable count.
- contract: Requires-clause: unreachable_block_callback(uintlen_t) noexcept. entries_range elements index the level row (junk entries unchecked). Output: the unreachable count, one callback per unreachable node.
- weaknesses: Allocates 2n internally — a zero_init_-style face would fit the canon better; junk entries unchecked.
