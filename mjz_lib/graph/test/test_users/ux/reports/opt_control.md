# UX report — the opt control family (`mjz_lib/graph/opt/`)

Task ID 2-e. Tester profile: **contextless first-time user**; I read ONLY the six
assigned headers plus the `mjz_lib/graph/**` headers their include chains pull in
(`csr.hpp`, `base.hpp`, `dom.hpp`, `idf.hpp`, `toposort.hpp`, `opt/base.hpp`,
`opt/use_lists.hpp`, …). No tests, no usages, no web. Driver:
`mjz_lib/test_users/ux/usage_opt_control.hpp` → `/tmp/ux_opt_control.cpp`,
`g++ -std=c++2a -O2 -g -w`, no `-I` flags; all quoted includes are true-relative
from the ux dir (`../../graph/opt/*.hpp`). The six headers each compile
standalone through their own include chains — no missing-include gaps found.

**Final result: `ux_opt_control: 66/66 checks passed, 0 failed` (exit 0),
4 compile iterations, and the header links cleanly when included from two TUs.**

## Per-face UX table

### route.hpp (supplier routing fixpoint + need closure)
| face (file:line) | call spelling inferable? | what I tried before it compiled | verdict |
|---|---|---|---|
| `route_pending_v` / `route_born_base_v` (61–62) | yes, named constants | nothing | easy |
| `calculate_supplier_routes` (74) | mostly: 5 positional `const auto&` params in the banner order; arity last | first call `preds, {}, {}, {}, 2` failed (see P1); typed masks fixed it | ok |
| `route_plan_t` (63) + result fields `.route/.site_block/.site_proutes` | yes, struct is public, CSR fields documented in comments | nothing (used `auto`) | easy |
| `calculate_route_needs` (186) | yes: `n_sources, n_vals, plan, reads(pair range), need&, bvals&` | `{}` for reads failed (P1) | ok |

### rmas.hpp (FAS / reducible FAS / TR / min-equivalent / cycle nodes)
| face | inferable? | tried | verdict |
|---|---|---|---|
| `calculate_minimum_feedback_arc_set_events` (106) | yes: requires-clause spells the two noexcept callbacks (`weight_of_edge(+e)`, `on_remove(+e)`) | wrote `noexcept` lambdas right away after reading the clause | ok |
| `calculate_minimum_feedback_arc_set` range face (1246) | yes: graph + weights range | nothing; `weights` must be a sized random-access range of unsigned | easy |
| `calculate_minimum_feedback_arc_set_reducible_events` (895) | yes (root first) | nothing | easy |
| `calculate_minimum_feedback_arc_set_reducible_given_dominators_events` (362) | yes, but the `idoms` contract (dom.hpp output shape, size == n, idoms[entry]==entry) must be read from the banner | had to mirror the kernel's own `preds = transpose; calculate_dominators_from_entry(root, graph, preds)` to build it | ok |
| `calculate_minimum_feedback_arc_set_reducible(_given_dominators)` range faces (1263/1278) | yes | nothing | easy |
| `calculate_cycle_nodes` (920) | yes | nothing | easy |
| `calculate_transitive_reduction_dag(_events)` (945/1292) | yes; DAG contract is asserted, banner says so | nothing | easy |
| `calculate_minimum_equivalent_arc_set(_events)` (1030/1299) | yes; honesty labels `scc_count/approx_scc_arcs` public | nothing | easy |
| result structs (98/324/939/1013) | yes, public fields | nothing | easy |

Finding the faces inside the 1308-line file took deliberate scanning: the
family is split top (exact sweep), middle (reducible engine, ~lines 220–916),
tail (TR, min-equiv, all range faces). Only the names kept me oriented.

### hoist.hpp (LICM plan + round driver)
| face | inferable? | tried | verdict |
|---|---|---|---|
| `calculate_hoist_plan` (85) | signature readable but **11 positional params, seven of them plain `const auto&` masks/tables** | first call compiled (version deduced from the two forest params); the danger is silent transposition of `def_block_of_var` vs `const_mask` (both vectors) | hard |
| `run_hoist_rounds` (204) | yes; `build_fn` must return a pair (def table + const mask) — discoverable from the body | pair-returning lambda; mutating my own CSR inside `apply_fn` to make round 2 quiet | ok |
| `hoist_plan_t` / `hoist_result_t` (74/193) | yes | nothing | easy |

The dominance input is `dom_begin/dom_end` interval arrays with a **0-sentinel
rule** (`interval_begin[x]==0` dominates nothing) enforced by
`is_superset_interval_of_fn` (graph/base.hpp:145), which the header *calls in
its body* but never names in its interface. A first-time user must hand-craft
consistent DFS interval numbers or the invariant test silently answers false.

### lcssa.hpp (loop-closed SSA exit phi blocks)
| face | inferable? | tried | verdict |
|---|---|---|---|
| `calculate_loop_exit_phi_blocks` (49) | yes: two CSR forests + `is_in_loop` callback whose requires-clause is visible | nothing | easy |

Note: the client supplies the **dominance frontier forest itself** — no DF
builder ships in this header; the banner says so plainly.

### linform.hpp (linear form collection)
| face | inferable? | tried | verdict |
|---|---|---|---|
| `lin_term/lin_const/lin_scale/lin_equal` (71–116) | yes, trivial | nothing | easy |
| `lin_form_t` / `lin_absorb_t` (63/127) | yes | nothing | easy |
| `lin_expand` (140) | yes once you accept `const_fn -> pair<bool,int64_t>` and `absorb_fn -> lin_absorb_t`; banner spells it | returning `std::pair<bool,int64_t>` worked first try | easy |
| `lin_cost` (174) | pricing table readable from banner/comments | nothing | easy |

### vn.hpp (dominator-scoped value numbering)
| face | inferable? | tried | verdict |
|---|---|---|---|
| tag constants + `vn_comm_v` (62–74) | yes | nothing | easy |
| `vn_site_t` (67) | **no default on `version_v`** — must spell `vn_site_t<mjz::graph_ns::version_t{}>` to build the site-info vector | alias `using uxvsite = vn_site_t<version_t{}>` + designated initializers | ok (annoying) |
| `vn_op_t` `.sort_key()/operator==` (85–95) | yes | nothing | easy |
| `value_number` (98) | 8 positional params; row params want **`operator[]`-indexable jagged rows** (`vector<vector<uintlen_t>>`), unlike hoist/rmas CSRs | nothing — compiled first try; but building `site_info` needed the templated-site alias | ok |
| `mixed_sort_key` (311) | yes | nothing | easy |

## Pitfalls hit (the valuable output)

1. **P1 — `{}` cannot be passed to the `const auto&` parameters** (route.hpp:75,
   route.hpp:188, vn.hpp:99). `calculate_supplier_routes(preds, {}, {}, {}, 2)`
   and `value_number(0, forest, {}, {}, {}, {}, {}, {})` both fail with GCC's
   `couldn't deduce template parameter 'auto:N'`. The untyped-parameter style
   makes the natural "empty mask/list" spelling impossible: you must invent
   typed empties (`std::vector<char>{}`, `std::vector<std::pair<...>>{}`).
   Cost me most of compile iteration 2.
2. **P2 — namespaces need `namespace x = …` aliases** (my own C++ slip, not the
   library's): `using uxg = mjz::graph_ns;` is ill-formed. Iteration 1.
3. **P3 — the dom masks resolve BEFORE the pred routing** (route.hpp:81–92). I
   expected a block with an out-of-range pred to die via its pred row, but had
   set `dom1={0,1}`: block 1 was *dominated by source 1* and never consulted
   preds at all. Hand-check failure, fixed by clearing the dom mask. The
   precedence is implicit in code order, not stated in the banner.
4. **P4 — `nb` is `preds.size()` only** (route.hpp:79): my 3-row `preds` with
   4-entry `dead/dom` arrays produced `route.size()==3`; the extra mask
   entries are silently ignored (the code guards `b < dead_blocks.size()`,
   never the reverse). Check-expectation fix on my side.
5. **P5 — VN's dominator tree must be rooted at block 0.**
   `for_each_dom_scoped_block` (opt/base.hpp:85) hardcodes `frames.push_back({0,…})`.
   vn.hpp's banner never says "entry = block 0"; a client whose dom-tree root
   is any other id silently visits nothing. Hidden contract, only visible in a
   dependency's implementation. (My CFG used entry 0, so it passed; recorded
   because it *will* bite a real client.)
6. **P6 — row-container conventions are inconsistent across one family**:
   rmas/hoist/lcssa want CSR `basic_forest_t` (built via `make_basic_forest`),
   vn wants `operator[]`-jagged `vector<vector<uintlen_t>>`, route wants
   `preds.size()`-jagged vectors. Same-named concepts, three shapes; I built
   both shapes by hand and could not reuse one builder across headers.
7. **P7 — `vn_site_t`/`vn_result_t`/`route_plan_t` carry no default `version_v`**,
   so naming the type at all forces the `mjz::graph_ns::version_t{}`
   NTTP spelling (vn.hpp:67, vn.hpp:76, route.hpp:63), even though the
   *functions* all default or deduce it. Only `auto` saves you.
8. **P8 — the events faces' callbacks must be `noexcept` lambdas** (rmas.hpp
   requires-clauses, e.g. 108–113, 897–903): a plain capturing lambda is
   noexcept(false) and fails the constraint with "no matching function". The
   clause itself makes the requirement visible, so this is fair — but the
   error message does not point at the missing `noexcept`.
9. **P9 — hoist's `dom_begin/dom_end` 0-sentinel interval discipline** (hoist.hpp:97
   → graph/base.hpp:145): `interval_begin[x]==0` means "dominates nothing";
   hand-crafting intervals that both are consistent and avoid 0 is the
   caller's job, and nothing in the signature hints at it.
10. **P10 — `calculate_hoist_plan`'s 11 params, seven untyped**: `in_loop`,
    `def_block_of_var`, `const_mask`, `dom_begin`, `dom_end`, `eligible` are
    all `const auto&`; transposing two vectors compiles and misbehaves
    silently. Positional-only, no named-parameter relief.

Positive surprises worth recording:
- **Version deduction just works.** Every defaulted-or-deducible face
  (`calculate_minimum_feedback_arc_set_events`, `calculate_hoist_plan`,
  `calculate_loop_exit_phi_blocks`, `value_number`, `calculate_route_needs`)
  deduced the class-type NTTP `version_v` from its `basic_forest_t` /
  `route_plan_t` parameter — no explicit `<version_t{}>` needed anywhere in
  the final driver except `calculate_dominators_from_entry` (a graph_ns
  dependency, where I chose the explicit spelling defensively).
- All contracts I could see were honest: irreducible input returns
  `reducible=false` + empty answer (no pretending); the 2^V sweep's `n < 26`
  assert is stated; the min-equivalent SCC part is labeled an approximation.
- Uniform namespace `mjz::graph_ns::opt_ns` across all six headers; uniform
  `none_v`/`uintlen_t`/CSR conventions once you know them.

## Final compile/run

```
g++ -std=c++2a -O2 -g -w /tmp/ux_opt_control.cpp -o /tmp/ux_opt_control && /tmp/ux_opt_control
ux_opt_control: 66/66 checks passed, 0 failed    (exit code 0)
```
66 checks: 12 route, 24 rmas, 7 hoist, 3 lcssa (5 sub-asserts), 11 linform,
9 vn — every public face of the six headers driven, each against a
hand-computed expectation, including the degenerate shapes (empty CFG, lone
node, straight line, self loops, arity overflow, junk preds, out-of-scope
VN entries). Two-TU inclusion links cleanly (no external-linkage definitions
in the usage header).
