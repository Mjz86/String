# agent_f -- THE FEAST AND THE LABYRINTH ( four consoles , four kernels )
- stewline : the cook's dependency bench -- begin only wave-1 tasks of the remaining recipe line | kernel toposort_acyclic ( calculate_acyclic_graph_sequenced_components ) | keys h/l b . g r q
- portcullis : the castle warden puzzle -- dig/seal one-way passages until the keep hides behind five wardens with all 12 rooms reachable | kernel dom_dominators ( calculate_dominators_from_entry ) | keys hjkl W A S D g r q
- banquet : the herald's seating duel -- slide nobles in the calling line until three tables seat the feud web | kernel color ( color_graph_greedy_by_order ) | keys h/l , . g r q
- theseus : the labyrinth gradient -- flee the beast along the BFS parent field , sealing tunnels to bend it , to the gate E5 | kernel search_breadth_first ( calculate_breadth_first_levels_and_parent ) | keys h j k l H J K L g . r q
