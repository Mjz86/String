# UX report — opt "analysis family" (Task 2-a)

Tester: contextless first-time user. Only the six assigned headers (plus the
`mjz_lib/graph/**` headers their include chains pull in: `csr.hpp`,
`base.hpp`, `search.hpp`, `scc.hpp`, `constraints.hpp`, `use_lists.hpp`,
`uintN.hpp`, `versions.hpp`, `tuple.hpp`, `ring.hpp`, …) were read. No test/,
no web, no existing usages.

Driver: `/tmp/ux_opt_analysis.cpp` → `usage_opt_analysis.hpp`.
Result: **compiled and ran on the FIRST compile iteration; 56/56 checks
passed, 0 failed.** Follow-up probes: two-TU inclusion (ODR) OK; each of the
six headers also compiles **standalone** (solo-include probe OK for all six).

## Per-face UX table

| Face | Where found | Call spelling inferable from header? | Had to try before it compiled | Verdict |
|---|---|---|---|---|
| `none_v` | opt/base.hpp:43 | yes (inline constexpr) | nothing | easy |
| `for_each_dom_scoped_block` | opt/base.hpp:61-74 | partly: requires-clause shows callback shapes, but `marks_t` is an explicit template arg that is NOT deducible, and `version_v` must be passed too (it precedes `marks_t`) | worked first try only because I pre-figured `for_each_dom_scoped_block<version_t{}, uintlen_t>(...)`; a naive call without template args cannot compile | hard |
| `calculate_live_sites` | opt/mark.hpp:45-48 | yes — all `auto` params, default `version_t` | nothing (plain call) | easy |
| `block_liveness_t` (aggregate) | opt/liveness.hpp:63-65 | yes — public `live_in`/`live_out` vectors | hand-built `liv` for the interference tests, worked | easy |
| `calculate_block_liveness` | opt/liveness.hpp:67-73 | partly — `template <version_t version_v>` has NO default and nothing in the signature can deduce it → must write `<version_t{}>`; requires-clause only constrains `succs_rows.size()` | first try worked after deciding `<version_t{}>`; finding how to spell `version_t{}` (a class-type NTTP) took real reading | ok/hard |
| `calculate_interference_rows` | opt/liveness.hpp:130-136 | same `version_t{}` story; `nb` comes from `liv.live_out.size()` (body-only knowledge) | same; row extraction needed csr.hpp faces (`get_toes_of`) | ok |
| `calculate_pressure_profile` | opt/pressure.hpp:38-44 | yes — default `version_t`, constrained `begins_t/ends_t` (any sized random-access uintlen_t range; `std::vector<uintlen_t>` fine) | plain call with explicit `<version_t{}>` worked first try | easy |
| `calculate_live_range_splits` | opt/pressure.hpp:104-115 | hard to infer: `version_v` non-defaulted but co-deduced with `R` from the `basic_forest_t<version_v,R>&` argument; the uses table must be an actual CSR forest, and `R`'s declared default (`std::span<const uintlen_t>`) does not match the family canon type | plain call worked because both template args deduce from the forest; the real work was discovering I must build a `basic_forest_t` (via `make_basic_forest` in csr.hpp) for the uses | hard |
| `calculate_skip_region` | opt/region.hpp:55-58 | yes — all `auto`, default `version_t`, contract comment is explicit (junk/none_v/skip rules) | plain call | easy |
| `calculate_loop_member_flags` | opt/region.hpp:125-128 | yes | plain call | easy |
| `calculate_dead_node_remap` | opt/region.hpp:153-155 | yes — returns `std::pair`, contract in comment | plain call | easy |
| `calculate_critical_path_list_schedule` | opt/schedule.hpp:50-68 | partly: requires-clause fully spells the 5 callbacks (great), and `version_v`/`R` deduce from the forest; but the 7-arg order and "row n = the nodes n waits for" direction convention must be trusted | first try worked; the delicate part was ordering 7 parameters (3 callbacks, 2 tables, count, forest) correctly | ok |
| `calculate_recurrence_mii` | opt/schedule.hpp:293-301 | requires-clause spells `latency_of_edge`/`distance_of_edge` — but NOT that the edge index is the GLOBAL flat CSR edge id (body-only: `deps_of_node_.index_range()[node]`, line 309) | first try worked once I assumed flat edge ids (rows concatenate in row order) | ok/hard |
| `tuple_t` return destructuring | schedule.hpp:51 | not from the header — `tuple_t` is an mjz root type (tuple.hpp) with `std::tuple_size/element/get` injected into `std` | `auto [order, start_of, makespan] = ret;` worked first try (structured bindings supported) | ok |

## Pitfalls hit (the valuable output)

Honest frame: my final program compiled on iteration #1 — but only because
the pitfalls below were discovered and reasoned through BEFORE writing the
call. Each of them is a real trap for a user who writes the call first and
reads the body second. Recording them with the fix that worked:

1. **`marks_t` must be hand-fed as a template argument**
   (opt/base.hpp:61-63). `for_each_dom_scoped_block` cannot deduce `marks_t`
   (it appears only as a requires-clause type); you must write
   `for_each_dom_scoped_block<version_t{}, uintlen_t>(rows, cap, enter,
   leave)` — and because `version_v` is the FIRST template parameter you
   cannot skip it to name `marks_t`. Fix: pass both explicitly.
   Additionally the requires-clause (base.hpp:67-73) demands
   `{capture_marks()} noexcept -> std::same_as<marks_t>` — a lambda returning
   `int`/`size_t`/`auto` with an inferred type fails the concept even when
   numerically identical. Fix: `[]() noexcept -> uintlen_t { ... }`.
   All three callbacks must be `noexcept` lambdas or the concept rejects
   them; the error you'd get is a concept-failure pointing at the whole call.

2. **`version_t{}` as a class-type non-type template parameter.**
   liveness.hpp:67 (`template <version_t version_v>`) and
   liveness.hpp:130 have no default and nothing deducible → you must spell
   `<version_t{}>`. `version_t` is NOT in any graph/opt header — it is
   defined in `mjz_lib/versions.hpp` (found only by grepping the include
   chain) and re-exported by `mjz::graph_ns` via `using mjz::version_t;`
   (graph/base.hpp:37). A user who doesn't know that re-export will hunt for
   the type's home. Also `version_t` is NOT `{0}`-constructible — it's
   `explicit version_t(uint32_t = newest, uint32_t = 0)`; `version_t{}`
   works, `version_t{0}` also works, but `0` as a template argument does
   NOT (class NTTP). No hint of this exists in the opt headers themselves.

3. **The dominator walk silently assumes block 0 is the root**
   (opt/base.hpp:85 `frames.push_back({0, 0, capture_marks()})`). The header
   comments never state "root = index 0"; a dom tree rooted elsewhere is
   walked as if block 0 were the root (or barely walked). Discovery requires
   reading the body. My checks encode the block-0-root assumption.

4. **CSR forest inputs required by pressure/schedule.** `calculate_live_range_splits`
   (pressure.hpp:109) and both schedule faces take `const
   basic_forest_t<version_v, R>&` — not vector-of-vectors. There is no
   "builder" mentioned in pressure.hpp or schedule.hpp; I had to open
   graph/csr.hpp to find `make_basic_forest<version_v>(rows)` (csr.hpp:667)
   or hand-assemble `traversal_result_t` with `edges` + `nodes_index`. Naming
   trap: the `R` default in both headers is `std::span<const uintlen_t>`
   while the family's own canon type is the vector-backed
   `traversal_result_t` — no header tells you which one you're expected to
   build (both compile; I used the vector one).

5. **BEGIN-only CSR row discipline.** The interference rows
   (liveness.hpp:192-204) hand back a `traversal_result_t` whose
   `nodes_index` has exactly `n_vars` entries (the last prefix count is
   popped, comment "the lib's own BEGIN-only discipline"). Raw
   `nodes_index[v] .. nodes_index[v+1]` reasoning breaks on the last row;
   the safe spelling is the forest's own faces (`range()`, `get_toes_of(v)`).
   Reading rows of any returned forest = another csr.hpp dependency.

6. **Flat global edge ids for MII.** `calculate_recurrence_mii`'s
   `latency_of_edge(+edge_index)` is keyed by the edge's position in the
   CSR `edges` array (schedule.hpp:309-310 uses
   `deps_of_node_.index_range()[node]`), i.e. row-concatenation order — not
   by (node, dep) pair and not by per-row local index. Getting this wrong
   silently produces wrong MII values. Only the body reveals it.

7. **Dep-direction convention.** schedule.hpp:36-37 comment says "row n =
   the nodes n waits for" — the inverse of the usual successors-of-n
   intuition; neither concepts nor parameter names (`deps_of_node_`)
   enforce it. Easy to feed a transposed graph. (My checks bake in the
   waits-for reading: n1 waits for n0 → row n1 = {0}.)

8. **`nb` for interference comes from `liv.live_out.size()`**
   (liveness.hpp:138), NOT from `block_sites` or `succs_rows` — mismatched
   table lengths between the liveness pass and the interference pass are
   tolerated up to a point then read OOB. Body-only knowledge; I kept all
   tables consistent by construction.

9. **Namespace reach.** All six faces live in `mjz::graph_ns::opt_ns`; the
   vocabulary types (`uintlen_t`, `version_t`, `pair_t`, `tuple_t`)
   live one namespace up (`mjz::graph_ns` via using-declarations) with real
   definitions in mjz root headers (`versions.hpp`, `tuple.hpp`). Mixed
   spellings (`mjz::version_t{}` vs `mjz::graph_ns::version_t{}`) both work;
   nothing in the opt headers says where these names come from. `none_v`
   (opt_ns) vs `uintlen_t(-1)` (graph_ns) split the family vocabulary across
   two namespaces.

10. **Callback arity/count.** `calculate_critical_path_list_schedule` takes
    7 arguments, 5 of them callbacks with exact requires-clause shapes
    (`on_schedule(node, uintlen_t{})` → void; `resource_use_of(node,
    resource)` → uintlen_t; all `noexcept`). The requires-clause is genuinely
    helpful here — the one thing it cannot express is argument ORDER (I had
    to keep the header open while typing; easy to swap
    `resource_capacity_of` and `resource_use_of`, both `(uintlen_t)->uintlen_t`
    shaped when classes==1).

11. **Degenerate-behavior discoveries worth recording** (all verified PASS):
    - `for_each_dom_scoped_block` on empty rows fires nothing; junk/none_v
      children are skipped (base.hpp:94 `if (next < nb)`).
    - `calculate_block_liveness` with `max_rounds = 0` returns all-zero
      tables (the round cap is a guard, not a knob — liveness.hpp:81).
    - `calculate_live_range_splits`' false path: ranges whose next use is
      the over-pressure point itself can never relieve it (pressure.hpp:
      288-289) → returns false with ZERO on_split calls.
    - `calculate_skip_region` ignores a seed that sits on a skipped block
      (region.hpp:97 `!(s < skip.size() && skip[s])`) — despite the header
      comment at region.hpp:42-44 suggesting a seed "may sit on a skipped
      block", the CODE excludes it. Comment/body mismatch — the sharpest
      documentation trap I hit. Verified by check 38: skipped seed → empty
      mask.
    - `calculate_dead_node_remap` maps dead ids to `none_v` (not to
      garbage), survivors to ascending dense ids — exactly the contract.

12. **Include hygiene.** Every quoted include resolves true-relative; no
    `-I` needed. Solo-include probe: all six headers are self-contained
    (each compiles alone). schedule.hpp's chain is the heaviest
    (`../../uintN.hpp`, `../csr.hpp`, `../scc.hpp`, `constraints.hpp`) but
    still self-contained. No standalone-include gaps found — a genuine
    strength.

## Final compile/run result

- `g++ -std=c++2a -O2 -g -w /tmp/ux_opt_analysis.cpp -o /tmp/ux_opt_analysis`
  → clean, first iteration.
- Run: 56/56 `[PASS]`, final line `ux_opt_analysis: 56/56 checks passed, 0
  failed`, exit 0.
- Two-TU inclusion (header included from two TUs, linked together): OK,
  same 56/56, exit 0 → the inline-only deliverable is ODR-safe.
- Faces not driven: none — every public face in the six headers
  (2 in base.hpp, 1 in mark.hpp, 3 in liveness.hpp, 2 in pressure.hpp, 3 in
  region.hpp, 2 in schedule.hpp = 13 faces) is exercised, each with typical
  + degenerate scenarios.

### Verdict summary

- base.hpp: **hard** (marks_t/version_v explicit template args; same_as
  exactness; block-0 root assumption).
- mark.hpp: **easy** (cleanest face in the family).
- liveness.hpp: **ok/hard** (version_t{} mandatory; nb-from-liv; BEGIN-only
  rows).
- pressure.hpp: **hard** (forest construction + R-default naming trap;
  profile itself easy).
- region.hpp: **easy/ok** (best-documented contracts; one comment/body
  mismatch on skipped seeds).
- schedule.hpp: **ok** (excellent requires-clauses on callbacks, but 7-arg
  order, dep direction and flat edge ids are body-only knowledge).
