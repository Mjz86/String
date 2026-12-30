# ssa_rename.hpp -- 6 main-born entries
### rename_ssa_callbacks  ( ssa_rename.hpp:36 )
- task: The Cytron SSA rename engine as a callback kernel — walks the dominator forest streaming defs, uses and phi-slot seeds into 12 client hooks; for SSA construction, source numbering and derived diagnostics.
- summary: Iterative DFS over the dominator forest with explicit `word_call_stack_t` frames (no recursion). Per block: phi defs pushed first (their source ids start at source_count), the event stream scanned — reads see the current var top, writes push new defs — and each successor edge seeds the successor's phi slots with the end-of-block tops via the succ-edge-to-pred-edge bijection. Frame exit unwinds the frame's write log, restoring tops. Var tops live in the zero-init scratch complement-encoded (~x) so a zero word reads as none_v; push_log fires before the top flips and pop_log after the restore.
- contract: Input: idom_of_block[b] == b exactly at the dominator-forest roots (the walk starts there; blocks with idom none_v are never visited — idoms and dom_forest must agree); the scratch callbacks must return a zero-initialized mutable range of exactly the requested word count — the budget is computed inside: 2N frame words + 2(write_count + phi edge count) log words + var_count top words; events rows are random-access per block and structured-bind to (source, var, reads, writes); the bijection maps each succ edge index to its pred edge index. Callbacks: write them auto&& — the requires-clause's generic_index_range_placeholder_t view stand-in is a nameable representative, a callback concretely typed to it passes the clause then fails instantiation. Output: none — all effects ride the callbacks; the live var-top view handed to the hooks is a random-access uintlen_t range valid during the call; the scratch is fully returned via the deallocator.
- weaknesses: 12 positional callbacks make call sites unreadable without slot-label comments; the placeholder-typed callback trap (auto&& is the safe spelling); the complement encoding is implicit in the ~x arithmetic and the frame-size arithmetic mixes sizeof ratios with word counts (correct but unit-dense).

### calculate_reflow_plan  ( ssa_rename.hpp:236 )
- task: Reflow plan for code layout after instruction deletion: maps every block and every surviving instruction to its new linear offset; for lowering passes that compact the instruction stream.
- summary: One packed vector: first section = per-block new-begin offsets plus the final total at slot node_count; second section = per-edge (per-instruction) offset just past each instruction. A none_v edge count marks a deleted instruction — 1 + none_v wraps to 0, so deleted instructions advance the plan by zero.
- contract: Input: head_count_of_block — an index range of per-block leading instruction counts; inst_after_count_of_block — a basic_forest_t whose edge i of block b carries the count of kept instructions after instruction i, none_v = deleted. Output: a vector of node_count + 1 + edge_count entries — ret[b] = the first new offset of block b's head, ret[node_count] = the total new instruction count, ret[node_count + 1 + i] = the new offset just past instruction i.
- weaknesses: The none_v-deleted convention lives only in a source comment; the final-total sentinel is positional (ret[node_count]) rather than named.

### calculate_trivial_phi_picked  ( ssa_rename.hpp:261 )
- task: Trivial-phi test for phi elimination: does the phi have a single distinct effective incoming value; for identity-phi removal.
- summary: Scans the args ignoring none_v and the phi's own dst; answers the unique distinct arg, or none_v when 0 or >= 2 distinct remain.
- contract: Input: phi_args — an index range of incoming source ids; dst — the phi's own source id (defaults to none_v). Output: the picked arg, or none_v — none_v args and dst are transparent to the choice.
- weaknesses: None.

### for_each_maybe_uninitialized_read  ( ssa_rename.hpp:284 )
- task: Reports every use site whose reaching def is none — reads of undefined vars, phi entries on undefined vars, phi operands arriving undefined — by riding the rename engine; for uninitialized-use diagnostics.
- summary: Adapter over rename_ssa_callbacks: guards each reach == none_v site and forwards to the three report callbacks — on_uninitialized_read (source, event, block, var), on_uninitialized_phi_entry (phi, block, var), on_uninitialized_phi_operand (phi, bi edge, pred slot, var — the operand report rides the engine's bi_edge_id_t); returns the report count; every other hook is a dummy.
- contract: Input: the engine's forests, bijection and events under the same invariants; the scratch callbacks per the engine's word budget; the three report callbacks noexcept (requires-clause). Output: the count of reported sites; a callback fires only when the reaching def is none_v.
- weaknesses: Always pays the full walk even with zero reports — uninit detection needs the walk anyway.

### for_each_maybe_uninitialized_read  ( ssa_rename.hpp:364 )
- task: The same uninitialized-read report with the scratch arena backed by a caller-owned vector; for callers that keep and reuse one scratch buffer.
- summary: Arena adapter over a caller-owned vector: allocate = resize(+sz) returning the new tail, deallocate = resize(-sz); the report semantics and count return are the arena face's.
- contract: Input: scratch_buffer — a caller-owned vector<uintlen_t> (the resize value-initializes the growth, so the zero-init contract holds); the rest as the arena face. Output: the report count; the buffer ends at its pre-call size, its capacity retained.
- weaknesses: Growth may reallocate (no reserve) — churn on the first call per fresh buffer.

### rename_ssa  ( ssa_rename.hpp:412 )
- task: The plain face of the rename engine — the same 12 callbacks with the scratch arena backed by a caller-owned vector; for ordinary SSA construction calls.
- summary: Thin forwarder into rename_ssa_callbacks: allocate = resize(+sz) tail, deallocate = resize(-sz); the walk, hooks and word budget are the engine's own.
- contract: Input: the engine's full argument set with scratch_buffer as the arena (resize value-initializes the growth). Output: none — effects ride the callbacks; the buffer ends at its pre-call size with capacity retained.
- weaknesses: Inherits the resize churn (no reserve).
