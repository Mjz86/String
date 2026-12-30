# cd.hpp -- 2 main-born entries
### make_control_dependence_forest  ( cd.hpp:35 )
- task: The control-dependence forest of a CFG — the post-dominance-frontier view of who controls whom; for control-dependence queries and ADCE seeding.
- summary: Delegates to calculate_post_dominance_frontiers_given_post_dominators with a keep filter — keep (dependent != controller && ipdom[dependent] != none_v): self-edges and unreachable dependents are dropped; the param comment carries the contract — ipdom none_v entries take no unreachable-successor role, use the post-dominator of exits.
- contract: Input: immediate_post_dominators — an index range over nodes (none_v = no post-dominator); succs_of_node — the CFG's successor forest. Output: traversal_result_t — rows = dependents, edges = controllers; unreachable dependents carry no edges.
- weaknesses: None — a two-function header.

### calculate_live_control_dependences  ( cd.hpp:48 )
- task: The live control dependences — which control conditions transitively guard observable blocks; the ADCE face over the CD forest.
- summary: Iterated dominance frontiers over the control-dependence forest, seeded only from observable blocks (node_index_range | filter(is_observable)); answers the strict closure — the live control-dependence set — as an ascending vector.
- contract: Input: control_dependence_of_block_ — the CD forest; is_observable(block_index) -> bool, noexcept (requires-clause). Output: the closure vector; seeds enter the result only if control-reachable from another seed.
- weaknesses: The trailing-underscore param name is the only wrinkle.
