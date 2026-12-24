# UX report — opt layout family (task 2-g, contextless first-time user)

Headers under test: `mjz_lib/graph/opt/{semicolor,layout,layoutb,lcm,census,bits}.hpp`
Driver: `mjz_lib/test_users/ux/usage_opt_layout.hpp` → `ux_opt_layout()`
Final result: **43/43 checks passed, 0 failed** (single-TU `g++ -std=c++2a -O2 -g -w`, and again through a two-TU link).

The whole family lives in `mjz::graph_ns::opt_ns`; the graph inputs are
`mjz::graph_ns::make_basic_forest<version_t>` / `make_basic_inv_forest` /
`make_basic_undirect_forest_from_directed` from `graph/csr.hpp`.
Everything resolved as a true-relative quoted include with no `-I` flags — zero standalone-include gaps.

## Per-face UX table

| face | found at | inferable from header? | what I had to try | verdict |
|---|---|---|---|---|
| `calculate_reverse_postorder(succs_rows, reach, entry)` | layout.hpp:59 | yes — plain `auto` params, no version_t at all | nothing — first spelling compiled | easy |
| `trace_layout_t{order,next}` + `calculate_trace_layout(rows, reach, score_of_block, rpo)` | layout.hpp:92/98 | yes — struct fields documented in comments | feed RPO *from the other face*; score array indexed by block id | easy |
| `calculate_block_frequencies<version_v>(entry_nodes, entry_weight, succs forest, edge_multiplier, saturation_cap)` | layoutb.hpp:44 | signature yes; the callback receives `edge_id_t` (unary `+` spelled in the requires-clause) | key the multiplier on `edge_id_t::index`, not on a flat position; first try compiled | ok |
| `calculate_block_layout<version_v>(succs, edge_weight, block_weight)` | layoutb.hpp:131 | yes — two callbacks, `edge_id_t` vs bare block id | first try compiled | easy |
| `run_monotone_block_dataflow<version_v>(succs, preds, is_backward, run_block)` | lcm.hpp:50 | yes — `run_block(block)->bool` exact | must supply BOTH succ and pred forests (`make_basic_inv_forest`) even when the walk only needs one | ok |
| `calculate_lazy_code_motion<version_v>(succs, preds, entries, expression_count, 4 callbacks)` | lcm.hpp:126 | yes — requires-clause spells all four callbacks exactly | lambdas must be `noexcept` and return exactly `void`/`bool`-convertible; callbacks are per (block, expression) | ok |
| `census_t` + `calculate_census_tables(block_sites, def_of_site, const_of_site, value_of_site, n_vars)` | census.hpp:69/76 | yes — the only header whose `version_t` is DEFAULTED, callable with no `<...>` | `block_sites` is a span-of-`(first,second)` pairs — `std::pair` works | easy |
| `calculate_defs_in_region_mask(census_t, in_region)` | census.hpp:108 | yes | first try | easy |
| `calculate_innermost_first_headers(inner, nest)` | census.hpp:130 | yes — stable-sort deepest-first, comments give the tie rule | first try | easy |
| `basic_known_bits_t<version_v, n_bits>` | bits.hpp:37 | yes — `{zero, one}` of `uintN_t` | `uintN_t<version,64>` construction is `explicit` from integrals; read back through `.words[0]` | ok |
| `run_known_bits_analysis<version_v, 64>(preds, phis, events, source_count, 5 callbacks)` | bits.hpp:68 | mostly — requires-clause lists every callback and its exact return type | `version_v` has NO default here (must pass `<ux_v>`), `phi_operand_source_of(phi, edge_id_t)` gets the *pred-side arc*; events_of_block is a plain range-of-ranges | ok |
| `run_demanded_bits_analysis<version_v, 64>(...)` | bits.hpp:199 | same bundle | `interpret_demand` receives an EMPTY mask for write-less events — that IS the root demand channel | ok |
| `splitmix_rng_t` (next/uniform01/approx_normal01) | semicolor.hpp:279 (using from detail ns) | yes — re-exported by using-declaration | hand-computed splitmix64 to verify; exact doubles matched | easy |
| `find_vector_coloring<version_v>(graph, target_t, iter_cap, on_progress)` | semicolor.hpp:520 | yes — events callback `(semicolor_phase_e, uintlen_t, double)->void` | `iter_cap = 0` means "auto cap" (undocumented constant-tunnel) | ok |
| `repair_monochromatic_edges<version_v>(graph, colors&, count&, on_progress)` | semicolor.hpp:640 | yes — in/out refs | first try; hand-traced the first-fit repair [1,2,0]/2 repairs | easy |
| `descend_exponential_potential<version_v>(graph, alpha, eta, rounds, tol, rng&, cb, init, schedule, ...)` | semicolor.hpp:1011 | yes — 11 params, 4 defaulted | rng passed BY REFERENCE and threaded into the rounding; init/schedule enums spelled `exp_init_e::greedy_one_hot_v` etc. | ok |
| `color_graph_sdp_events<version_v>(graph, cb, seed)` / `color_graph_sdp<version_v>(graph, seed)` | semicolor.hpp:1205/1268 | yes — plain face answers the `color.hpp` pair `{colors, count}` | first try; K3 → exactly 3 colors | easy |
| `color_graph_sdp_exponential_events<version_v>(graph, color_count, cb, seed, ...)` / plain | semicolor.hpp:1291/1354 | yes — huge defaulted tail | `color_count=0` means "derive from the init mode" (greedy→DSATUR count, sphere→maxdeg+1) | ok |
| constants + enums (`semicolor_*_v`, `exp_init_e`, `exp_alpha_schedule_e`, `semicolor_phase_e`) | semicolor.hpp:339–425 | yes — all `inline constexpr` with comments | values match the documented numbers | easy |

Not driven: `kms_engine_t`, `round_vectors_`, `collect_edge_pairs_`, `greedy_saturation_color_`, `run_jacobi_eigen_` — reachable but trailing-underscore / detail-namespace spelling marks them internal-by-convention; they are exercised indirectly through the public faces. `semicolor_detail_ns` math (`cx_sqrt_` etc.) is not exported to `opt_ns`.

## Pitfalls hit (the valuable output)

1. **`version_t` template-arg roulette** (semicolor.hpp:519, layoutb.hpp:42/129, lcm.hpp:48/123, bits.hpp:65/196 vs census.hpp:75/107/129 and layout.hpp:59). Four of six headers require an explicit `<version_t{}>` on every call; census defaults it; layout.hpp doesn't take a version at all. Inconsistent but each is inferable from the template head. First call at each header needed one look.
2. **The undirected-twin double-edge trap** (semicolor.hpp:284–288). The contract says "feed the symmetric twin — make_basic_undirect_forest_from_directed". A first-time user naturally feeds *already-symmetric* rows `{{1,2},{0,2},{0,1}}` — the helper then mirrors every arc again and every edge becomes a parallel PAIR (`collect_edge_pairs_` treats each arc as its own term, semicolor.hpp:184–201). Symptom: `initial_potential == 6.0` where the doc string promised `F0 = |E|` = 3. Fix: feed the **directed** rows `{{1,2},{2},{}}` and let the helper build the twin. Legality/count checks tolerated the doubled graph, so this is a silent-semantics trap, not an error.
3. **`census_t::def_block` is the block of the LAST winning site, not "the block that owns the var's first def"** (census.hpp:61–68). With `block_sites={{0,3},{3,4}}` site 3 lives in block **1** — my first expectation (`def_block={0,0}`) was wrong, the library right. The `(begin,end)` span convention (half-open) must be read carefully; the header documents it but the half-open reading is easy to mis-apply.
4. **Callback exactness discipline (all lcm/bits/layoutb/semicolor requires-clauses).** Lambdas must be `noexcept` and the return types must be *exactly* the spelled types where `std::same_as` is demanded (`bool` for `run_block`, `void` for on_insertion/on_deletion, `uintlen_t` for read/write/phi-operand, `basic_known_bits_t<version_v,n_bits_v>` for interpret_event). A plain `auto`-returning lambda or a missing `noexcept` fails with a wall of requires-clause diagnostics. `edge_id_t` params are spelled `+edge_id` in the requires-clauses — the unary plus is just idiom; the callback takes `edge_id_t<version_v>` by value.
5. **`edge_multiplier` is keyed on the SUCC arc, delivered through the pred walk** (layoutb.hpp:98–105). Inside `calculate_block_frequencies` the pred forest's edge is translated via `make_inverse_to_normal_bij` into the succ `edge_id_t{index, source, block}`; the multiplier must therefore index the *succ* edge table by `.index`. Guessing "pred edge index" would silently read the wrong weight (no error — both forests have the same arity).
6. **`uintN_t<version_v, 64>` is `explicit`-constructible from integrals only** (uintN.hpp:247) and has no implicit conversion back — `.words[0]` is the cheap read. Aggregate `basic_known_bits_t{zero, one}` brace-inits fine once each member is an explicit `uintN_t` temporary.
7. **`find_vector_coloring`'s `iter_cap=0` sentinel** (semicolor.hpp:541–544) — zero means "auto" (min(400, 2n+120)); the public `color_graph_sdp_events` passes 0 itself. Harmless but only knowable by reading the body.
8. **Namespace reach is two-level** — `mjz::graph_ns::opt_ns` for every opt face, but the graph constructors (`make_basic_forest`, `make_basic_inv_forest`, `make_basic_undirect_forest_from_directed`, `edge_id_t`, `basic_forest_t`) sit one level up in `mjz::graph_ns`. A `using namespace mjz::graph_ns::opt_ns` does NOT make the CSR builders visible; you qualify through the parent.
9. **Naming consistency is good inside the family** (`calculate_*`, `run_*`, `MJZ_CX_FN`, `none_v`) and `pair_t{first,second}` answers are structured-bindable; the report structs (`sdp_coloring_report_t`, `exp_coloring_report_t`, `vector_coloring_t`) are all public data with the fields the comments name.

No compile-error iterations were needed on the library side (the driver compiled on the first spelling); all four initial check failures were **my own expectation bugs** (2, 3 above, one `&`/`|` slip in a check, and the double-edge input trap), which is itself the finding: the contracts in the comments are precise enough to hand-check against, and every failure had a comment in the header that explained the right answer.

## Compile / run

```
g++ -std=c++2a -O2 -g -w /tmp/ux_opt_layout.cpp -o /tmp/ux_opt_layout && /tmp/ux_opt_layout
→ ux_opt_layout: 43/43 checks passed, 0 failed   (exit 0)
```
Two-TU link check (header included from two translation units) also links and runs clean.
