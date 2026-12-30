# search_unreducibles.hpp -- 3 main-born entries
### for_each_unreducibles_given_depth_first_and_dominance_intervals  ( search_unreducibles.hpp:39 )
- task: The irreducibility scan: which back edges are NOT loop closures — the classic reducibility criterion (an edge u->v is reducible iff v is not a DFS ancestor of u, or v dominates u).
- summary: Fires cb_unreducibles(edge_id_t) and counts each irreducible edge; cb_reducibles(edge_id_t, is_dfs_ancestor, is_dominator) receives the classification bits — the same kernel answers "why". Interval tests treat 0 as "no interval" (unreached nodes can neither dominate nor be dominated) — junk-tolerant. Returns the irreducible edge count.
- contract: Requires-clause documents the callback shapes: (edge_id_t) for unreducibles, (edge_id_t, bool, bool) for reducibles, noexcept. The dominance and DFS rows must come from the corresponding calculators (0 = unreached). Output: the irreducible count.
- weaknesses: Naming drift across the three siblings — DepthFirst vs Dfs vs depth_first.

### union_unreducibles_given_depth_first_and_dominance_intervals  ( search_unreducibles.hpp:93 )
- task: DSU partition of the nodes entangled by irreducible edges — the grouping face of the scan.
- summary: Inits the DSU to node_count, unites adj with node for every irreducible edge (cycle-entangled nodes land in one class), dummy reducibles callback.
- contract: ret is a disjoint_set_union_t<version_v, range_t>; re-inited on entry (prior unions discarded). Interval rows as in the kernel.
- weaknesses: None material.

### count_unreducibles_given_dfs_and_dominance_intervals  ( search_unreducibles.hpp:119 )
- task: The counting face — how many irreducible edges there are.
- summary: Both callbacks dummy; returns the kernel's count.
- contract: As the kernel.
- weaknesses: None material.
