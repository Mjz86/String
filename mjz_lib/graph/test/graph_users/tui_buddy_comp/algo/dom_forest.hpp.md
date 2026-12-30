# dom_forest.hpp -- 1 main-born entries
### make_dominator_forest_given_dominators  ( dom_forest.hpp:32 )
- task: Turns an idom array into the dominator-forest CSR — the input the dominance-interval walkers need.
- summary: Delegates to make_forest_given_parents_includes with predicate idom != node && idom != none_v — drops self-roots and unreached (-1) rows from the edge set.
- contract: Input: an idoms row of length n; values may be self or -1 (roots / unreached) — those parent edges are dropped. Output: a vector-backed basic_forest_t whose rows are each dominator's children.
- weaknesses: None material.
