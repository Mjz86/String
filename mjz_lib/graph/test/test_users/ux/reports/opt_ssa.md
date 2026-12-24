# UX report — opt/ssa family (Task 2-h)

First-time, contextless user. Everything below was derived **only** from the
assigned headers and the include chains they pull (`graph/*.hpp`,
`graph/opt/*.hpp`). No tests, no docs, no web.

Driver: `mjz_lib/test_users/ux/usage_opt_ssa.hpp` (97 checks, all passing).
Compile: `g++ -std=c++2a -O2 -g -w /tmp/ux_opt_ssa.cpp -o /tmp/ux_opt_ssa` —
true-relative quoted includes only, no `-I`. Two-TU include + link also
verified (194/194 across the double run, exit 0).

Namespace map discovered by reading: opt passes → `mjz::graph_ns::opt_ns`;
`optimize.hpp` → `mjz::graph_ns` (split!); scalars `uintlen_t/version_t`
reach `graph_ns` via `graph/base.hpp` aliases. A lone
`inline constexpr g::version_t VX{}` NTTP is all the versioning a caller needs.

---

## 1. Per-face UX table

| Face | Where found | Inferable from the header? | What I had to try | Verdict |
|---|---|---|---|---|
| `const_prop_value_t` + `const_prop_top_v/const_v/over_v` | ssa_opt.hpp:93-101 | yes, plain struct + constants | nothing | easy |
| `run_constant_propagation` | ssa_opt.hpp:117 | mostly: banner lists every callback's return contract; requires-clause gives exact call shapes | build `preds` + succ→pred bijection myself (`succs.make_normal_to_inverse_bij()`, found in csr.hpp); 15 positional args in one order I guessed once and won | ok (heavy) |
| `eliminate_dead_code` | ssa_opt.hpp:350 | yes: banner + requires-clause; event/phi numbering spelled out | nothing beyond callback signatures | ok |
| `eliminate_trivial_phis` | ssa_opt.hpp:522 | yes; Briggs rule in banner | pred-edge-id seat differs from run_constant_propagation (uintlen_t vs bi_edge_id_t) — noticed from requires | ok |
| `eliminate_unreachable_blocks` | ssa_opt.hpp:639 | yes: return shape documented ("{new succs, new_to_old}") | find `for_each_unreachable_block` in search.hpp to trust it | easy |
| `eliminate_dead_blocks` | ssa_opt.hpp:669 | mostly — the banner oversells (see pitfall 4) | re-read the worklist body to learn the real contract | ok |
| `merge_straight_line_blocks` | ssa_opt.hpp:744 | yes: on_merge/block_map reporting documented | nothing | ok |
| `out_degree_mask_truncated_` | ssa_opt.hpp:82 | trailing-underscore = private convention | not driven (private) | n/a |
| `remap_source_ids` | ssa_debug.hpp:45 | yes: keep/on_remap contract in comment | nothing | easy |
| `remap_debug_source_refs` | ssa_debug.hpp:74 | yes | nothing | easy |
| `for_each_source_live_range` | ssa_debug.hpp:134 | signature yes, data model **no**: needs `calculate_reflow_plan` output (ssa.hpp:476) whose head/after-count model lives only in comments | one wrong reflow shape (pitfall 6), then exact | hard |
| `sccp_meet` | sccp.hpp:74 | yes | nothing | easy |
| `sccp_engine_t` + `run/lower/push_edge/eval_phi` | sccp.hpp:104-278 | mostly: the CONTRACT banner is unusually good; field list is long but each row family is named | worked first try after reading the banner; run() state-reset semantics (lat not reset) learned empirically | ok |
| `sccp_site_t`, kind constants | sccp.hpp:59-71 | yes | nothing | easy |
| `make_branch_face` | structure.hpp:205 | yes: raw-row/junk rules spelled out | nothing | easy |
| `calculate_loop_form` | structure.hpp:251 | signature yes; the ladder's *interplay* is subtle (pitfall 5) | two CFG reshapes before the forms matched the ladder | hard |
| `calculate_if_form` | structure.hpp:390 | yes: join/barrier/arm contract in banner | join must come from the pdom table — the param echo makes sense only after reading | ok |
| `calculate_sese_structure` | structure.hpp:582 | yes: the five-step spec is verbatim and honest; outputs field-by-field on the struct | hand-computed dominator/pdom intervals to verify | ok (long read) |
| `calculate_structure_plan` | structure.hpp:1074 | yes: plan-face banner explains composition | nothing beyond sese | ok |
| `organize_graph_edges` | optimize.hpp:81 | signature yes — **but the default comparator is a trap** (pitfall 2) | had to pass `std::ranges::less{}` explicitly | painful |
| `trim_to_directed_graph_edges` | optimize.hpp:55 | same trap | same fix | painful |
| `optimize_maximum_degree_ordering` (1-arg; 2-arg overload exists) | optimize.hpp:222/232 | yes | bucket semantics inferred from a trace | ok |
| `optimize_maximum_cardinality_search_ordering` (1- & 2-arg) | optimize.hpp:104/175 | partially: complement bit-trick internals take a careful read; the seed `order` param's role is undocumented | traced the algorithm by hand | ok |
| `optimize_maximum_bucket_ordering` | optimize.hpp:182 | yes (wrapped by degree ordering) | not directly driven (driven through `optimize_maximum_degree_ordering`) | table entry |
| `optimize_transformer_ordering_graph` | optimize.hpp:34 | **no** — does not even compile standalone (pitfall 1) | include bijective.hpp *before* optimize.hpp | painful |
| `ren.hpp` | ren.hpp | **empty file (0 bytes)** — nothing at all | n/a | finding |
| `opt/alllib.hpp` (aggregator) | alllib.hpp | yes | lone-include probe compiled clean | easy |
| `graph/optimize.hpp` (aggregator) | optimize.hpp | partially | lone include compiles; its own face does not (pitfall 1) | painful |

Aggregator UX, honestly recorded: `opt/alllib.hpp` is a pure `__has_include`
fan-in of every opt header (including the empty `ren.hpp`, silently). What it
adds: one-stop opt reach. What it costs: the whole opt family + graph headers
land in your TU (this TU's compile is the slowest of the session), and it
*transitively includes* `graph/optimize.hpp` (via color.hpp/semicolor.hpp) —
which is exactly how pitfall 1's ordering trap got armed. `graph/optimize.hpp`
itself is not an aggregator at all — it is six standalone ordering/edge-reorg
utilities, misleadingly named next to the opt family.

## 2. Pitfalls (the valuable output)

1. **`optimize.hpp` standalone-include gap, order-sensitive** (optimize.hpp:43).
   `optimize_transformer_ordering_graph` calls `optimize_transformer_ordering`,
   which lives in `bijective.hpp` — never included by optimize.hpp. Lone
   include + call → `'optimize_transformer_ordering' was not declared in this
   scope`. Worse: including `bijective.hpp` **after** optimize.hpp in the same
   TU does NOT fix it (definition-context lookup; ADL did not rescue it —
   probes p4/p5: bijective-before = compiles, optimize-before = fails). Fix
   that worked: `#include "../../graph/bijective.hpp"` before anything that
   pulls optimize.hpp — note `opt/alllib.hpp` pulls it via color.hpp, so
   bijective must precede alllib too.
2. **Documented default argument that cannot be used** (optimize.hpp:57, 81).
   `organize_graph_edges(graph, auto &&comp = std::ranges::less{})` /
   `trim_to_directed_graph_edges(...)`: the `auto&&` parameter default is
   undeducible at a call site — `organize_graph_edges<VX>(f)` fails with
   "couldn't deduce template parameter". The signature *promises* a default
   that does not exist. Fix: pass `std::ranges::less{}` explicitly.
3. **Segfault from a shape rule that is nowhere stated** (ssa_opt.hpp:191 vs
   use_lists.hpp:123). `run_constant_propagation`'s `phis_of_block` must carry
   the CFG's node count even with **zero phis**: the engine sizes its event
   tables from `phis_of_block.node_count()`. I passed a fully-empty forest
   for a 1-block CFG → out-of-bounds read → SIGSEGV. Fix:
   `make_edgeless_graph(node_count)`. No assert, no banner line, no concept
   guards this — the most dangerous trap in the family for a first-timer.
4. **`eliminate_dead_blocks` banner vs body** (ssa_opt.hpp:658-669). The
   comment reads like reachability ("a pred only counts when it is itself
   kept"), but the cascade starts **only at blocks with zero preds**: an
   unreachable predecessor *cycle* is never dropped (pending never hits 0).
   Dead cycles need `eliminate_unreachable_blocks` — two passes, a
   discipline the header never states.
5. **Loop-ladder interplay** (structure.hpp:289-354). A while-shaped CFG
   `0:[1,2]; 1:[0]` answers `rotated_do`, **not** `guarded`: the latch is
   arm0 of the header branch, so the rotated rule fires first. `guarded`
   requires the latch *not* to be a direct branch arm (`0:[1,3]; 1:[2];
   2:[0]`). The ladder is first-match-wins — the doc lists the rungs but
   not this shadowing.
6. **`calculate_reflow_plan` data model** (ssa.hpp:476-496, consumed by
   ssa_debug.hpp:134). Second arg is a forest with **one row per block**
   whose edge values are after-counts; I first passed one flat row of both
   counts — accepted silently, wrong positions, only detectable downstream.
   Plus the layout contract (node_count+1 block slots then one per global
   event) lives only in a comment at ssa_debug.hpp:159.
7. **Exit's pdom is itself, not none_v** (structure.hpp:753-758). Banner:
   "none_v = reaches no exit" — true for unreachable nodes, but an exit
   node's pdom row answers *itself* (probe: diamond → pdom `[3,3,3,3]`).
   Harmless downstream (the pair scan skips b==a) but it falsified my first
   check.
8. **Cross-pass id-discipline whiplash inside one header** (ssa_opt.hpp:135
   vs 367 vs 528). `phi_operand_source_of` rides a `bi_edge_id_t` in
   `run_constant_propagation`, but a plain global **pred edge id** (uintlen_t)
   in `eliminate_dead_code` and `eliminate_trivial_phis`. Three seat types
   for the same conceptual query in ~400 lines.
9. **Empty `ren.hpp`** (0 bytes). Assigned, opened, nothing there: no stub,
   no "retired, see X" note. `opt/alllib.hpp:22-24` includes it behind
   `__has_include` — so the aggregator silently contributes nothing. A
   first-timer cannot tell "retired" from "placeholder" from "my editor
   truncated the file".
10. **Namespace split for the aggregator-adjacent face**: `optimize.hpp` is
    `mjz::graph_ns` while every opt header is `mjz::graph_ns::opt_ns`. Two
    `using` lines, but the first guess (`o::organize_graph_edges`) fails.
11. Callback exactness (good, but sharp): every callback is checked with
    `noexcept` + exact return type (`std::same_as`); an `auto`-returning or
    non-noexcept lambda is rejected with a long constraint dump. The
    requires-clauses *do* make the shapes reconstructible — the best-documented
    part of the family.
12. `sccp_engine_t::run` re-invocation resets internals (edge_base/eexec/
    bexec) but **not** `lat/cval` (client-prefilled) — a second `run` on the
    same engine is legal and re-fixpoints from the old lattice. Undocumented;
    discovered while testing the zero-guard trip (a guard of 0 only trips if
    the eval actually produces work — a no-op eval returns `true` even with
    guard 0).

## 3. Compile/run ledger

- Iteration 1 (compile): 3 errors — the unusable comparator defaults ×2 and
  `optimize_transformer_ordering` unresolved ×1 (pitfalls 2, 1).
- Iteration 2 (compile ✓, run): SIGSEGV in the lone-block SCCP degenerate
  (pitfall 3).
- Iteration 3 (run): 85/96 — expectation errors on my side (dead-block cycle
  semantics, reflow row shape, dummy guard eval, rotated/guarded CFG shapes,
  then_only join id, exit pdom) — each re-derived by hand from the headers.
- Iteration 4: **97/97 checks passed, 0 failed**, exit code 0. Two-TU include
  + link: clean (194/194, exit 0).
- Lone-include probes: `opt/alllib.hpp` alone ✓; `graph/optimize.hpp` alone ✓;
  `graph/optimize.hpp` + its own transformer face ✗ (fails).

## 4. Bottom line

The opt/ssa family's *contracts are unusually well-documented in-banner*
(callbacks, lattices, id disciplines, five-step spec) and every driven face
did what the banner promised once the inputs were shaped right — but the
edges of the family bite: a crashing shape rule (empty-phis forest), a
default argument that cannot be defaulted, an aggregator face that cannot
compile standalone and is include-order-sensitive, an empty assigned header,
and a pass whose banner oversells its cascade. Budget for reading, not
fighting the typesystem: ~12 face-discovery reads, 4 compile/run iterations,
2 of them caused by my own wrong data models and 2 by genuine library gaps.
