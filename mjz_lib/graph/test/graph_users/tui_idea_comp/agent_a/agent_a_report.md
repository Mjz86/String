# agent_a -- THE FOUR FOLDS ( tui_idea_comp )
- dyeshed: the crown-moor dye queue -- reorder the rail so first-fit greedy coloring fits the crown graph into two vats.
  kernel color.hpp color_graph_greedy_by_order; keys h/j l/k walk, x swap, a turn the rail, r, q.
- cascade: the mountain relay -- re-point four cables so the topological wave walk falls all nine stations ( tightest echo 6 ).
  kernel toposort_acyclic.hpp calculate_acyclic_graph_topological_sort_events; keys h/l turn head, j/k take cable, r, q.
- wardkeep: the vault's ward -- drop portcullises so hall 5 dominates the treasury on the fresh chain, beacon lit.
  kernel dom_dominators.hpp calculate_dominators_from_entry; keys h/l walk gates, x raise/drop, r, q.
- firebreak: the backburn moor -- dig breaks so the BFS burn levels save the shrine with 45+ cells ablaze ( the ring ).
  kernel search_breadth_first.hpp calculate_breadth_first_levels_no_parent; keys hjkl walk, x dig/fill, s strike, r, q.
