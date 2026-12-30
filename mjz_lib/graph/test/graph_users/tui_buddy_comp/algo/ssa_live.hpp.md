# ssa_live.hpp -- 1 main-born entries
### calculate_live_defs  ( ssa_live.hpp:33 )
- task: The transitive dependency closure of root defs over the args forest — which defs the roots actually use; for liveness and DCE over the def-use graph.
- summary: Two-line forwarding face over calculate_iterated_dominance_frontiers_given_dominance_frontiers with an empty unpack range: seeds = root_defs over the args forest; the answer is the strict transitive closure — every def reachable by at least one args edge from the seed set, emitted ascending. The same closure opt/mark.hpp's calculate_live_sites answers as a char mask, through the def_of_var indirection and per-site rows.
- contract: Input: args_of_def — a basic_forest_t (a def's row = its args); root_defs — an index range of seed defs (out-of-range entries are skipped by the kernel). Output: a sorted vector<uintlen_t> — the strict closure; roots enter the result only if reachable from another root.
- weaknesses: None beyond the kernel's; the face takes defs directly — callers migrating from the var-indirect opt face pre-resolve their vars.
