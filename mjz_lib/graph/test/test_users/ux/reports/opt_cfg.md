# UX report — opt-family, task 2-b: cfg / inv / shape / fix / split / apply

Tester: contextless first-time user. Discovery by reading ONLY the six assigned
headers plus the include chain they pull in (`opt/base.hpp`, `opt/region.hpp`,
`graph/csr.hpp`, `graph/base.hpp`, `graph/search.hpp`, `mjz_lib/*` macros).
Compiler: g++ 14.2, `-std=c++2a -O2 -g -w`. Usage header:
`mjz_lib/test_users/ux/usage_opt_cfg.hpp` (71 checks), driver `/tmp/ux_opt_cfg.cpp`.

## What a first-time user must discover before any face works

- All faces live in `mjz::graph_ns::opt_ns` — nested two levels deep.
- Three faces (cfg/inv/shape) take **CSR rows** (`basic_forest_t<version_v, R>`)
  as arguments, but the factory `make_basic_forest` and the type itself live in
  the **parent** namespace `mjz::graph_ns` (graph/csr.hpp:666). No assigned
  header says this; you only learn it by opening the include chain.
  With `using namespace ...::opt_ns;` alone, `make_basic_forest` is NOT found
  (enclosing-namespace lookup does not apply from outside). Fix that worked:
  both `using namespace mjz::graph_ns;` and `using namespace mjz::graph_ns::opt_ns;`.
- The sentinel is `none_v = uintlen_t(-1)` (opt/base.hpp:43) — opt_ns only.
- `version_t` is a literal class NTTP (mjz_lib/versions.hpp); every face is
  `template <version_t version_v, ...>` but the deduction story differs per
  header (see table).

## Per-face UX table

| Face | Found at | Spelling inferable from header? | What I had to try | Verdict |
|---|---|---|---|---|
| `splice_plan_t` + `calculate_splice_plan` | cfg.hpp:54,62-67 | Yes: two CSR rows + entry + `has_phi` mask; version_v deduced from the forest type | Build rows via `make_basic_forest` (found in graph/csr.hpp, not in cfg.hpp) | ok |
| `region_uses_escape` | cfg.hpp:127-129 | Yes: def-site table + per-site arg rows + [lo,hi) | nothing | easy |
| `find_unique_outside_pred` | inv.hpp:50-52 | Yes: pred row + in_loop mask → pair | nothing (but see UB pitfall P3) | easy |
| `calculate_first_invariant_site` | inv.hpp:68-76 | Mostly: 11 duck-typed params; the **dominance-interval contract is only understandable by opening `is_superset_interval_of_fn` in graph/base.hpp:144-154** (begin==0 means unreachable) | read graph/base.hpp to place interval values; keep `def_block_of_var`/`const_mask`/`dom_begin`/`dom_end` in exactly the header's order | hard |
| `header_preds_t` + `calculate_header_preds` | shape.hpp:55,59-60 | Yes | nothing | easy |
| `loop_shape_t` + `calculate_loop_shape` | shape.hpp:74,79-81 | Yes: pred row + mask + arm0/arm1 | nothing; arm classification (body vs X) readable from body | ok |
| `for_each_exit_edge` | shape.hpp:112-119 | Signature yes; **callback contract only via requires-clause** `{ on_exit_edge(+edge_id) } noexcept` | generic lambda `(auto e) noexcept` first try; spelling the param type would need the deduced `version_v` | ok |
| `fix_result_t` + `run_fixpoint` | fix.hpp:57,63-65 | Yes: step_fn(round)->bool + cap | nothing; counts discipline (rounds vs sweeps) needed the THEORY comment | easy |
| `run_fixpoint_rebuild` | fix.hpp:87-90 | Yes | nothing | easy |
| `split_plan_t` + `calculate_split_plan` | split.hpp:66,74-79 | Yes: raw rows (NOT CSR) + in_mask + seed_x + def table + n_ids | `succs_rows` is a plain vector-of-vectors here (contrast with cfg/inv/shape) — noticed from the body | ok |
| `split_edge_kind_e` + `classify_split_edge` | split.hpp:117,125-127 | Yes | nothing | easy |
| `check_split_uses` | split.hpp:158-163 | Mostly; **out-params are concretely `std::vector<char>&` and `std::vector<uintlen_t>&`** while everything else is `auto` | declare exactly those two lvalue types | ok |
| `apply_plan_t` + `calculate_apply_plan` | apply.hpp:68,78-82 | Yes (7 params) | nothing; `clone_base` is accepted and ignored (apply.hpp:103 `std::ignore`) — must still pass it | ok |
| `calculate_row_shifts` (unversioned) | apply.hpp:146-148 | Yes | nothing | easy |
| `calculate_row_shifts<version_v>` (versioned twin) | apply.hpp:171-176 | **No** — version_v is not deducible and the twin is only distinguishable by an explicit template arg | had to write `calculate_row_shifts<version_t{}>(...)`; a bare call silently binds the unversioned overload | ok |
| `for_each_dom_scoped_block` (include-chain face, opt/base.hpp) | base.hpp:61-74 | **No** — `marks_t` is a template param positioned BEFORE the deducible ones and appears only in the requires-clause | only `for_each_dom_scoped_block<version_t{}, uintlen_t>(...)` compiles; omitting marks_t fails, skipping version_v is impossible | hard |
| `calculate_skip_region` (region.hpp, via split.hpp) | region.hpp:55-58 | Yes: rows + seeds + skip mask | nothing | easy |
| `calculate_loop_member_flags` | region.hpp:125-128 | Yes | nothing | easy |
| `calculate_dead_node_remap` | region.hpp:153-155 | Yes | nothing | easy |

## Pitfalls hit (the valuable output)

1. **Namespace reach split across two namespaces.** opt/base.hpp:31 puts the
   family in `mjz::graph_ns::opt_ns`, but `make_basic_forest` /
   `basic_forest_t` / `uintlen_t` / `version_t` resolve from the parent
   `graph_ns`. A using-directive for opt_ns alone does not reach them. Fix:
   two using-directives. Cost: ~15 min of includes/namespace archaeology.
2. **CSR inputs are mandatory but their factory is invisible.** cfg.hpp:65-66,
   inv.hpp:74-75, shape.hpp:114 demand `basic_forest_t` values; the first-time
   user must guess that `graph/csr.hpp:666 make_basic_forest(range_of_range)`
   is the constructor face. Nothing in the six headers names it.
3. **`find_unique_outside_pred` does not bounds-check the mask** (inv.hpp:56
   `in_loop[p]`), while the sibling `calculate_header_preds` (shape.hpp:64)
   does (`p < in_loop.size() && in_loop[p]`). Same family, same kind of input,
   two junk disciplines. A pred id ≥ mask size with a short mask is silent UB
   here but merely "outside" one header over. I avoided triggering it; the
   inconsistency is the trap.
4. **My three failing checks were contract-subtlety misreads, not bugs:**
   - cfg.hpp:95 `if (has_phi[s])` — the phi veto applies to the ABSORBED block
     `s`, not the absorber. I expected "a phi block joins no pair at all";
     actually the phi block still absorbs its own successor (check 3).
   - "the LAST inside/outside pred wins" (shape.hpp:62-71, inv.hpp:53-60) — I
     initially hand-computed FIRST-wins. LAST is stated only in the comment.
   - Short masks: my two-latch mask had size 5, so pred id 4 read as "outside"
     (the documented "in_loop past its end reads as outside",
     shape.hpp:108-110) and the loop looked well-formed. Silent data-shape trap.
5. **`for_each_dom_scoped_block`'s `marks_t`** (base.hpp:61-67) is
   non-deducible and sits before `DomRows/FCapture/FEnter/FLeave`; you must
   spell `<version_t{}, uintlen_t>` and cannot skip the defaulted `version_v`.
   Also its requires-clause demands the callbacks be `noexcept`.
6. **`for_each_exit_edge` emits, then bails** (shape.hpp:151-153): the
   forbidden-target edge is delivered to the callback BEFORE `return false`.
   Also the degeneracy test (shape.hpp:143-144) fires before any emission of
   that row. Correct per comments, surprising per name.
7. **`calculate_loop_shape` returns partial results on failure**
   (shape.hpp:84-98): with bad arms, `ok=false` but `pre`/`latch` are already
   populated; with n_in≠1 nothing is. Two different "failed" shapes.
8. **`run_fixpoint` counts** (fix.hpp:49-56): `rounds` counts only rounds that
   changed something; the quiet round runs and is counted only in `sweeps`.
   Getting 2/3 (rounds/sweeps) right required the THEORY paragraph.
9. **`calculate_row_shifts` shrink is a no-op** (apply.hpp:159-162, delta
   clamped to 0, "growth only") — documented in a comment, invisible in the
   signature. My check 57 pins it.
10. **`calculate_apply_plan` takes `clone_base` and ignores it**
    (apply.hpp:103-104 `std::ignore = clone_base;`). You must supply a
    parameter that does nothing.
11. **`classify_split_edge` junk endpoints** (split.hpp:129-137):
    out-of-range `from` classifies as `entry_v`; `to = none_v` classifies as
    `break_v`. Defensible arithmetic, odd names.
12. **11 positional duck-typed parameters** in `calculate_first_invariant_site`
    (inv.hpp:70-76): `in_loop`, `def_block_of_var`, `const_mask`, `dom_begin`,
    `dom_end` are adjacent tables that differ only by contract; a swap
    compiles and mis-answers. No concepts/requires distinguish them.
13. **Callback requires-clauses are terse**: `{ on_exit_edge(+edge_id) } noexcept;`
    (shape.hpp:117-119), `{ on_enter(+block_index) } noexcept;` (base.hpp:66-73).
    A non-noexcept lambda fails deep inside instantiation, far from the call.
14. **Entry-point discoverability**: nothing tells the consumer which function
    to call first, and my own driver's first compile failed on the unqualified
    entry name (my namespacing choice, but the family has no `run()` spine).

No missing-include gaps: all six headers standalone-compiled with zero `-I`
flags; every quoted include resolved as a true relative path. I only had to
add `<cstdio>/<vector>/<utility>/<array>` for my own code.

## Iterations

1. compile: driver error — entry function is inside my namespace (unqualified
   call). Fix: qualify `mjz_ux_opt_cfg::ux_opt_cfg()`. Library chain compiled
   clean on the FIRST try.
2. run: 68/71 — three expectation fixes (P4 above), all my hand-math vs
   documented subtleties.
3. run: **71/71, exit 0**. Two-TU link check also clean (no ODR issues).

## Final result

`g++ -std=c++2a -O2 -g -w /tmp/ux_opt_cfg.cpp -o /tmp/ux_opt_cfg && /tmp/ux_opt_cfg`
→ `ux_opt_cfg: 71/71 checks passed, 0 failed`, exit code 0.
Every public face of the six assigned headers was driven, plus the four
include-chain faces the six headers expose (opt/base.hpp::for_each_dom_scoped_block,
opt/region.hpp::calculate_skip_region / calculate_loop_member_flags /
calculate_dead_node_remap).
