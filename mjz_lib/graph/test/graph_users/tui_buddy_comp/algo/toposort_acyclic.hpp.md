# toposort_acyclic.hpp -- 5 main-born entries
### calculate_acyclic_graph_sequenced_components  ( toposort_acyclic.hpp:145 )
- task: Per-node wave numbers plus the topological order for (nominally) acyclic graphs, degrading gracefully on cycles.
- summary: the events kernel ride: node_entry writes the int wave number (the current wave captured at wave_entry) into the pre-allocated [0,n) half, the returned order is copied into [n,2n) -- `{[0,n) waves, [n,2n) order}` (order = topo order + -1 padding). Cyclic nodes keep wave 0 (never processed); unconsumed queue slots padded -1.
- contract: requires: clean CSR rows (the kernel's asserts-only tolerance). Output: pair{`vector<intlen_t>` (2n: waves then order), wave count}; waves 0 for nodes never sequenced, order tail -1 for cycle-blocked nodes.
- weaknesses: the order copy into the tail is n words (the price of the packed two-region answer); the int lane halves the usable index range vs the uint twin.

### calculate_acyclic_graph_topological_sort_sequenced_components  ( toposort_acyclic.hpp:174 )
- task: The uintlen_t twin of the sequenced-components face: per-node waves plus topological order for acyclic graphs.
- summary: the events kernel ride (the uint twin): node_entry writes the wave number, the returned order lands in [n,2n) -- `{[0,n) waves, [n,2n) order}` as in the int face (order = topo order + uintlen_t(-1) padding).
- contract: requires: clean CSR rows. Output: pair{`vector<uintlen_t>` (2n: waves then order), wave count}; waves 0 for unprocessed nodes, all-ones padding for cycle-blocked ones.
- weaknesses: the order copy into the tail (the same packed-region price as the int face).

### calculate_acyclic_graph_topological_sort_components  ( toposort_acyclic.hpp:204 )
- task: Plain topological sort: the non-cycle-blocked nodes in topological order plus the wave count -- one call for the plain question.
- summary: the all-dummy ride of the events kernel: its return IS this face's return (the same arena, the same branch-free speculative enqueue, the same -1 padding) -- the order vector (2n+1 words) resized to n, -1 tail for cyclic leftovers.
- contract: requires: clean CSR rows (asserts on targets only). Output: pair{order (n words: the topological order of the processed prefix, uintlen_t(-1) padding for the cyclic leftovers), wave count}; the sentinel contract is stated by the comments above the face.
- weaknesses: the sentinel/wave contract lives in two comment lines above the face, not in a doc banner.

### calculate_acyclic_graph_topological_sort_events  ( toposort_acyclic.hpp:32 )
- task: THE plain-graph Kahn kernel (the file's one body): BFS-leveled topological sort with 7 event hooks; every plain face in the file rides it.
- summary: THE plain-graph Kahn kernel (the file's one body): edge_found (degree count), node_found (seeding), wave_entry/exit, node_entry/exit, edge_remove; same early-exit protocol; arena = one vector `[0,n]` queue | `[n]` sentinel | `[n+1,2n+1)` in_degree; branch-free speculative enqueue; every plain face in the file rides it. TWO DEGREE CONVENTIONS RIDE ONE RUN: `edge_found_event` reports the PRE-increment degree (the 0-based arrival ordinal of that arc) while `node_found_event` reports the FINAL total -- an oracle summing them must not mix the two.
- contract: requires: clean CSR rows (asserts(to_index < total_node_count) only -- junk targets are unchecked in release); the 7 callbacks invocable per the requires-clause, each returning bool where true = early exit. Output: pair{wave_que resized to n: the topological order of processed nodes with uintlen_t(-1) padding for cycle-blocked leftovers, wave_index_sequence}; on early exit the trailing fill clobbers from the in-flight tail.
- weaknesses: asserts(to_index < total_node_count) only; the two degree conventions (pre-increment vs final) are easy to mix in an oracle.

### calculate_acyclic_graph_topological_sort_waves  ( toposort_acyclic.hpp:214 )
- task: The waves answer: a CSR forest whose rows are the Kahn waves (topological levels), for level-parallel scheduling.
- summary: the events kernel ride: wave_entry pushes the running offset as the next row start (the wave spans ARE the rows), the returned order IS the arena -- resized to the processed count, so the rows are exactly the waves.
- contract: requires: clean CSR rows. Output: `traversal_result_t`: nodes_index = the wave-count row starts (the first is 0), edges = the processed nodes in wave order (the -1 padding beyond the processed prefix is dropped by the resize).
- weaknesses: the row count is not known before the run (nodes_index grows by push_back off a reserve); the MJZ_UNUSED structured binding reads odd (only the wave count is dead).
