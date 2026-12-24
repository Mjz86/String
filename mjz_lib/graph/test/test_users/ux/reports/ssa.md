# UX report — `mjz_lib/graph/ssa.hpp` + `ssa_destruct.hpp` (Task 1-e)

Tester: contextless first-time user. Only the two assigned headers, their include-chain
headers (`csr.hpp`, `base.hpp`, `dom.hpp`, `idf.hpp`, `scc.hpp`, and the `mjz_lib/*`
core they pull in), and `mjz_lib/graph/QUICKSTART.md` were consulted.
**`mjz_lib/graph/QUICKSTART.md` does not exist** (a copy lives only under `graph/test/`,
out of bounds) — there is no entry doc next to the public headers. Every contract below was
reverse-engineered from signatures, `requires`-clauses and function bodies.

Build: `g++ -std=c++2a -O2 -g -w` — no `-I` flags; both headers include standalone via
true-relative paths (`../../graph/ssa.hpp` from `test_users/ux/`). Include chains
(`csr→base→releasers→tuple→asserts→traits→memories→packings…`) resolve completely.
Usage: `mjz_lib/test_users/ux/usage_ssa.hpp`, entry `ux_ssa()`.

## Per-face UX table

| Face (header:line) | Call spelling inferable? | What I had to try | Verdict |
|---|---|---|---|
| `for_each_phi_blocks_of_var` (ssa.hpp:37) | yes — requires-clause gives `(var_index, span<uintlen_t>)` | nothing; first call compiled | easy |
| `for_each_phi_block_of_var` (ssa.hpp:70) | yes — `(var_index, block_index)` | nothing | easy |
| `calculate_blocks_of_phis` (ssa.hpp:102) | yes, 3 forests in/out | had to infer var→blocks direction from `.make_inv()` use elsewhere | ok |
| `calculate_blocks_of_phis_scc_condensed` (ssa.hpp:131) | yes | observable result equals plain version on acyclic DF; SCC semantics opaque | ok |
| `calculate_phis_of_block(_scc_condensed)` (ssa.hpp:165/177) | yes | inverse direction; verified block 3 → vars [x,y] | ok |
| `calculate_pred_blocks_of_var` + 6 read/write/noop/… variants (ssa.hpp:186–253) | yes — `(var_count, events_of_block, rw_pred(read,write)->bool)` | events rows must be structured-bindable `[source, var, reads, writes]`; `std::array<uintlen_t,4>` works | easy |
| `rename_ssa` (ssa.hpp:646) / `rename_ssa_callbacks` (ssa.hpp:271) | mostly — 17 positional params, requires-clause fully types all 14 callbacks | first compile OK, but *predicting* outputs took a redo: phi defs get `source_count + phi`; slots are emitted from predecessor blocks; DFS order is not what you guess | **hard** |
| `for_each_maybe_uninitialized_read`, both overloads (ssa.hpp:524/601) | yes | scratch-vector overload puts `std::vector&` FIRST — unusual; semantics of entry vs operand vs read reports had to be probed | ok |
| `calculate_reflow_plan` (ssa.hpp:476) | signature yes, data model **no** | the 2nd arg is a forest whose edge *targets* are the "after counts" while iteration is over edge *indices* (`index_range()` vs `range()`) | **hard** |
| `calculate_trivial_phi_picked` (ssa.hpp:501) | yes, `dst = -1` default | nothing | easy |
| `make_edge_class_grouped_forest` + `edge_class_grouped_t` queries (ssa.hpp:716–797) | yes — `class_start`, `old_edge_to_new` field meanings clear-ish | verified queries by hand (`class_of_slot`, `slot_in_class`) | ok |
| `make_copy_rename` (ssa.hpp:800) | call easy, semantics hidden | DSU root-of-def semantics reverse-engineered from body (ssa.hpp:804–839); `src >= var_count` ⇒ root `-1` | **hard** |
| `calculate_live_defs` (ssa.hpp:845) | yes if you know the IDF idiom | it is literally `IDF(args_of_def, defs={}, roots)` = reachable closure from live roots | ok |
| `has_many_valid_indices` (ssa_destruct.hpp:35) | yes — body is 14 lines | nothing; `-1` entries skipped | easy |
| `resolve_parallel_copies` (ssa_destruct.hpp:51) | yes — `(pair_count, get_dst, get_src, alloc_temp, emit_move)` | semantics verified by simulating the emitted moves; `edge_id_t{-1, head, temp}` marker for the temp-save move | ok |
| `destroy_ssa` (ssa_destruct.hpp:141) | mostly — 4 graphs + 6 callbacks, requires-clause types them | the requires-clause *misdescribes* `copy_callback` (see pitfall 3); actual order is `(dst, src, edge, phi, var, seq)` | ok |
| `calculate_edge_splits` / `calculate_edge_split_graph` (ssa_destruct.hpp:220/248) | yes — callbacks + `has_phi` indexable | nothing; degenerate shapes behaved | easy |

Scaffolding faces needed to *build inputs* (all in the include chain, all findable):
`make_basic_forest`, `make_basic_inv_forest_callbacked` (the only in-chain producer of the
`succ_edge_to_pred_bijective_map` required by rename/destroy), `calculate_dominators_from_entry`,
`make_dominator_forest_given_dominators`, `calculate_dominance_frontiers_given_dominators`,
`dummy_lambda_t` (base.hpp:39 — the library’s own "ignore" callback).

## Pitfalls hit (the valuable output)

1. **Dominator-forest children come out REVERSED** — `make_dominator_forest_given_dominators`
   (dom.hpp:273) → `make_forest_given_parents_includes` fills `edges[--nodes_index[parent]]`
   (csr.hpp:1093), so root 0’s children row is `[3,2,1]`, not `[1,2,3]`. `rename_ssa` walks
   children in row order ⇒ block visit order was `[0,3,2,1]` (check 23). My first hand-model
   (`[0,1,2,3]`) was wrong and every expected callback order had to be recomputed.
   Nothing in any header warns about this.
2. **`for_each_phi_blocks_of_var` fires the callback for EVERY var, even with an empty IDF**
   (ssa.hpp:61 — unconditional call, span may be size 0). I initially asserted "callback count 0"
   for a single-block CFG — FAIL, fixed to "1 callback with empty span, return count 0"
   (check 10). Return value counts pairs; callback count counts vars. Near-identical name
   `for_each_phi_block_of_var` (singular "block") does fire only per actual pair.
3. **`destroy_ssa` requires-clause misdescribes `copy_callback`** — ssa_destruct.hpp:161-164
   writes `copy_callback(+location_index, +location_index, edge, +phi_index, +var_index,
   +sequence_index)` (first two args named identically), but the real call (line 209-210)
   passes `(dst, src, edge, phi_index, phi_var, seq)`. Only reading the *body* gave the arg
   meanings; the requires-clause is actively misleading here.
4. **`rename_ssa`’s 14 callbacks + 11 leading parameters** — all noexcept, all positional,
   no struct/bundle. The requires-clause (ssa.hpp:284–330) does type them, and names like
   `+reach`, `+pred_slot`, `+event_index` carry meaning — but you must count arguments
   against the call site one by one. `set_phi_slot` is invoked while walking each block’s
   *successor* edges (ssa.hpp:450–463), i.e. operands for B3’s phis are reported from B1/B2 —
   a mental-model trap (check 22 order: B2-edge slots before B1-edge slots).
5. **`calculate_reflow_plan`’s second parameter data model** (ssa.hpp:476-496): the loop
   iterates `index_range()` (edge indices) yet reads the payload via `get_edge_to(i)` — the
   forest’s edge *targets* double as the "after counts". Building a correct input requires
   understanding `index_range()` vs `range()` (csr.hpp:351/366) — undocumented, discovered
   by cross-reading csr.hpp.
6. **`version_t` template argument**: most faces have no default for `version_v`
   (`for_each_phi_blocks_of_var`, `rename_ssa`, `destroy_ssa`, …) so every call needs
   `<mjz::version_t{}>`; a few (`make_copy_rename`, `calculate_trivial_phi_picked`, the
   `calculate_*_blocks_of_var` family) do default it. Inconsistent — easy to trip on.
7. **The `succ_edge_to_pred_bijective_map` input** demanded by `rename_ssa`/`destroy_ssa`
   has no helper in the ssa headers; the in-chain way to build it is
   `make_basic_inv_forest_callbacked`’s `edge_map_callback` (csr.hpp:746-797). A
   `bijective.hpp` exists in graph/ but is *not* in the include chain of the ssa headers,
   so a user of just these two headers cannot find it without opening more files.
8. **`-1` sentinels are pervasive and load-bearing** (`uintlen_t` is 64-bit): uninitialized
   reaching def = `-1` (rename check 21), uninitialized phi operand slot = `-1` (check 22),
   `make_copy_rename` external source ⇒ root `-1` (check 34), `calculate_trivial_phi_picked`
   skips `-1` args, `has_many_valid_indices` skips `-1` entries, `emit_move`’s `arc.index ==
   -1` marks the temp-save move (ssa_destruct.hpp:125). Expectations must use
   `uintlen_t(-1)` literally.
9. **`phis_of_block` is a forest where node = block, edge = phi, and the edge *target*
   doubles as the phi’s variable** — the var payload rides on `get_edge_to(phi)` (ssa.hpp:428,
   ssa_destruct.hpp:208/215). Elegant, but the "one forest, two payloads" trick is only
   visible in call sites. `phi_source_of`/`phi_operand_source_of` in `destroy_ssa` are pure
   user-data lookup callbacks — the library never stores phi sources itself.
10. **My own compile iterations (honest log)**: iter 1 failed on *my* C++ mistake
    (`using g = mjz::graph_ns;` instead of `namespace g = mjz::graph_ns;`); iter 2 compiled
    the whole 17-parameter `rename_ssa` call clean — zero library-induced compile errors,
    every requires-clause was satisfiable by reading it. Iter 3 run: 43/44 (pitfall 2);
    after fixing my expectation, iter 4: **44/44**. A header included from two TUs links and
    runs cleanly (all `inline`).

## Final result

`g++ -std=c++2a -O2 -g -w /tmp/ux_ssa.cpp -o /tmp/ux_ssa && /tmp/ux_ssa` →

```
ux_ssa: 44/44 checks passed, 0 failed   (exit code 0)
```

Faces driven: 27 distinct public faces of ssa.hpp + 5 of ssa_destruct (plus 6 include-chain
scaffolding faces). Overall: the API is *drivable* from headers alone — requires-clauses are
unusually complete — but output *prediction* requires reading function bodies (visit order,
source numbering, data-model overloads), and `QUICKSTART.md` is missing at its documented
location.
