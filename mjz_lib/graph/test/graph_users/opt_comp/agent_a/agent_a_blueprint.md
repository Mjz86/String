# agent A (oc_a) — THE CLASSICAL PIPELINE — context / resumption notes

Seat: /home/z/my-project/String/agents/oc_a ; worktree wt (branch sub/oc_a).
Wrapper: `cd /home/z/my-project/String/agents/oc_a && python3 cmd.py --run "<cmd>" --cwd=wt`.
Compiler: g++ 14.2, `-std=c++2a -O2 -Wall -Wextra -Wshadow`, ZERO warnings, no -I.
Driver TU in /tmp: `printf '#include "/abs/path.hpp"\nint main(){return mjz::graph_ns::test_ns::run_agent_a_comp_test();}\n' > /tmp/a.cpp`.

## Deliverable target
mjz_lib/graph/test/graph_users/opt_comp/agent_a/
- usage_agent_a.hpp   (the compiler + run_agent_a_comp_test)
- usage_agent_a_fuzz.hpp (random program generator + fuzz gate run_agent_a_comp_fuzz)
- agent_a_all.hpp (includes both)
- agent_a_report.md
Entry: `int run_agent_a_comp_test()` returns 0 on pass. Deterministic seeds.

## Library facts (read once, notes)
- def_linear_analysis_result_t (mjz_lib/graph/ssa_linear_analysis.hpp):
  - `make(forest_of_rows, seeds)` = copy targets + update_operations; `update_all_copy_targets()` = COPYPROP (mandate);
    words: is_alias() (target = root), is_const() (target=const idx+1, op=impure), is_constlike(),
    is_uninitialized(), impure = input(). get_def_alias(d).
  - seeds: make_const(v+1) for v>=0 (uintlen_t(-v)+1 for negatives), make_impure(), make_value_alias(a),
    make_args_only_added(), make_args_mult_by_consts(), make_select_merge() (phi),
    make_general_pure_function(), make_polynomial().
- opt/ssa_opt.hpp kernels (IR semantics caller-supplied):
  - run_constant_propagation(succs, preds, succ_to_pred_bij, phis_of_block, events_of_block, source_count, entries,
    source_of_event, read_source_of_event, phi_operand_source_of(BI arc), interpret_event, interpret_branch,
    on_source_value, on_block_state, on_edge_state).
    * ONE read source per event (single-read event IR!). Source ids: events' own [0..source_count), phis source_count+phi.
    * branch mask discipline (from stonegaze user): cond const -> 1<<(v!=0?0:1) (minijz succ[0]=TRUE side);
      top -> 0; over -> ~0 (all out edges). Blocks/edges false = statically dead (sound WZ).
  - eliminate_dead_code(succs, preds, phis_of_block, events_of_block, source_count, is_observable_event,
    read_source_of_event, write_source_of_event, phi_operand_source_of(PRED edge id), on_dead_event, on_dead_phi, on_live_event)
    -> mark-sweep from observable events; phi liveness marks ALL operands per pred row.
  - eliminate_trivial_phis(preds, phis_of_block, source_count, phi_operand_source_of(PRED edge id), on_trivial_phi)
    -> Briggs trivial phis, reports (block, phi, var, replacement_or_-1).
  - eliminate_unreachable_blocks(succs, entries, edge_mapping) -> {new forest, new_to_old}.
  - eliminate_dead_blocks(succs, entries, keep_block_callback, edge_mapping).
  - merge_straight_line_blocks(succs, entries, merge_allowed(child,parent), on_merge(child,root), block_map(old,new))
    -> new succs forest; content rides on_merge/block_map (NO edge map).
  - bi_edge_id_t = {succ_index, pred_index, from, to} ALL GLOBAL edge ids (pred_index = GLOBAL pred edge id, not row pos).
    edge_id_t{index, from, to}.
- ssa_live.hpp: calculate_live_defs(args_of_def forest, root_defs) == brute BFS closure of roots over rows
  (s94 fuzz pins it). Use as INDEPENDENT oracle vs eliminate_dead_code verdict.
- csr: make_basic_forest(rows), succs_f.make_inv() (preds), make_inv_bij(node_count, false) -> {preds, succ_to_pred};
  preds.index_range()[b] = global pred edge ids row; get_row_of; edge_range().
- minijz front-end (test/minijz_compiler.hpp): parse_program -> lower_program -> build_def_graph.
  def_rec_t eval kinds: ev_const/ev_input/ev_copy/ev_add/ev_sub/ev_mul/ev_div/ev_mod/ev_neg/ev_phi/ev_bool(boole sub-kind).
  defs' args: phi args indexed by PRED ROW POSITION; block = home; sites = prints; cond_sites; assign_sites.
  interp_t: div/mod guard 0; land/lor/NOT short-circuit (both evaluated); uninit vars read 0; succ[0] TRUE side.
  compiled_t compile(src) also checks eager==fixpoint (ok false if mismatch).
- Fold walk discipline (optz): gray/black memo walk over resolved (repl) graph; fold_impl mirrors interp semantics.

## MY PIPELINE (agent A) — kernel-staged
Front-end: minijz (include). Optimizer (mine) over def graph + CFG:
Rounds (<=8, until quiet):
 A1 classification sweep: la_draft_t::make(forest, seeds refined with consts+redirects) -> words (copyprop = update_all_copy_targets inside).
 A2 copyprop adoption (alias words -> repl).
 A3 const folding (my gray/black value walk, interp semantics).
 A4 algebraic peephole (x+0,0+x,x-0,x-x,x*1,1*x,x*0,0*x,x/1,--x,same-arg cmps) -> repl/const/fold.
 A5 SCCP KERNEL on the event view (frozen immediates from A3 const table):
    - event per non-phi def in home block; source = def id; read = the varying arg (resolved); imm = frozen const arg.
    - identities ride the interpreter (add0/mul1/mul0/div1/sub0 return read_value or const; and/or with 0/1 const).
    - both-varying args -> over. inputs -> over. uninit def0 -> const 0 event at block 0.
    - real phis = kernel phis at home blocks (phi_operand_source_of = args[pred row pos] resolved).
    - interpret_branch: cond def's source value; const -> 1<<((v!=0)?0:1); top->0; over->~0; no-cond block -> ~0.
    - outputs: source lattice values (adopt NEW consts into A3 table => cascades next round), block/edge exec
      (cond const => CFG fold data).
B (after rounds):
 B1 trivial-phi KERNEL -> apply replacements into repl (phi(a,a)->a mandate).
 B2 DCE KERNEL with dummy-phi multi-arg encoding: synthetic gatherer block G appended (succ row [G,G] => 2 pred edges);
    each >=2-arg def gets dummy phi at G, phi_operand = its args; def's event read = dummy phi source.
    is_observable: prints, conds, inputs. dead defs dropped.
    CROSS-GATE: kernel live set == calculate_live_defs closure (ssa_live face as oracle).
 B3 CFG rewrite: folded conds dropped, succ rows restricted to live targets; eliminate_unreachable_blocks;
    eliminate_dead_blocks(keep = has observable content); merge_straight_line_blocks; rebuild program_t:
    final block content = ops of old blocks mapped to it, in OLD BLOCK ID order (forward chains ascending).
    Emission: input temps at head (def-id order); carrier assigns (feed surviving phis); prints/conds exprs inlined.
 Rebuild exprs: leaves = folded literals, input temp vars, phi -> source var name, carrier/live var reads.
 Differential: interp(original) == interp(optimized) on samples; pinned facts; stats ledgers.

## Status / log
- [x] read library headers, design done (see above)
- [ ] implement usage_agent_a.hpp + fuzz
- [ ] build + zero warnings, gates pass
- [ ] report + commit + finish
bisect-ok
