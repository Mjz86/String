# UX test report — query headers (task 1-f)

Tester context: first-time user, no prior knowledge. Only the six assigned headers,
their include chains (`base.hpp`, `csr.hpp`, `scc.hpp`, `toposort.hpp`, `dom.hpp`,
`search.hpp`, `dijkstra.hpp`, `dsu.hpp`), and (per the rules) `mjz_lib/graph/QUICKSTART.md`
were consulted. **`mjz_lib/graph/QUICKSTART.md` does not exist** (the only copy lives in the
forbidden `mjz_lib/graph/test/` dir), so no quickstart aid was available.

Usage header: `mjz_lib/test_users/ux/usage_queries.hpp` — 159 checks, all passing
(driver: `/tmp/ux_queries.cpp`, `g++ -std=c++2a -O2 -g -w`, single-TU **and** two-TU builds).

## Per-face UX table

### bdeps_query.hpp (the substrate types)
| Face | Found at | Call inferable? | What I tried | Verdict |
|---|---|---|---|---|
| `base_node_id_t` default/explicit ctor, `index`, `operator bool/!/==/<=>` | struct at top | yes — small class, self-explanatory | worked first try | easy |
| `base_edges_ids_t::connection_count`, `get_connections(span)`, `get_capacity`, `has_implicit_capacity` | public struct | mostly; "connections" naming clear, the signed bit-packing behind them is opaque but not needed | worked first try | easy |
| `base_edge_connections_list_t::edge_list_push_back(edges,val,extra_later)`, `edge_list_delete`, `edge_reserve_all`/`get_expected_edges_per_node`, `reserve_edge_list`, `reserve_connections_list`, `clear` | public struct | partially — **two `edge_list_push_back` overloads differ only in 3rd arg type (`bool force_realloc` vs `uintlen_t extra_later`)**; a literal `0` as 3rd arg is ambiguous → must cast | used explicit `uintlen_t(n)` casts | ok |

### deps_query.hpp (stated bidirectional dependency graph)
| Face | Found at | Call inferable? | What I tried | Verdict |
|---|---|---|---|---|
| `dependency_state_c` concept / `base_state_space_t{current,trigger}` + predicates (`is_incomplete/is_triggered/is_unrecoverable/is_asleep`), `canonicalize`, `refresh`, `error` | top of file | predicates inferable from the comment block; **the {current,trigger} ordering/encoding (current grows toward `max_invalid`, `{max,max}` = resolved) had to be reverse-engineered** | hand-computed truth table, worked first try | ok |
| `directed_state_space_t::can_trigger/actively_trigger/passively_trigger/get_passive_trigger/defuse/make_dependency` | mid file | `make_dependency` contract ("consumer must not exceed provider") only from an error-string literal | direct drive + graph flow | ok |
| `basic_dependency_graph_base_t::make_node/make_nodes/make_nodes_get_first` | bottom third | need TWO `state_space_t` args (forward+backward) — surprising at first | first try | ok |
| `make_edge(id, child_i)` / `make_edges` ×2 | bottom third | **`child_i` is the DEPENDENT** (`make_edge(A,B)` = B depends on A) — name suggests the opposite; the mirrored `make_edges(span, child)` means "child depends on every id in span" | verified by inspecting `dependency()` lists | hard |
| `query/query_forward/query_backward/query_bidirectional(id[, flags])` | bottom third | yes | first try | easy |
| `defuse/defuse_forward/defuse_backward` (`resolved_state_v` default arg) | bottom | yes, but the fresh-state validity rule ("fresh must not be triggered") is only in an error string | used resolved + mid states | ok |
| `seed_all_nodes` → `{fwd_seeds, bwd_seeds, invalid}` | bottom | tuple return, structured bindings; **side effect: actively triggers BOTH directions** — driving only forward afterwards leaves backward nodes latched | used on throwaway graph | ok |
| `run_one_callback/run_all_callback(fn)` | bottom | requires-clause (`noexcept` callback taking `node_id_view_t_`) readable; **return value = remaining limit, not waves**; callback gets one final EMPTY view | counted calls (4 for 3 waves) | ok |
| `is_unresolved/is_unrecoverable/is_failed/view_all_fail_ids(id, flags_e)` | bottom | yes; `flags_e::forward` already includes `unresolved_fail_bit` | first try | easy |
| `get_node/get_node_cref/dependency/node_count/is_inbounds/get_connections_view/get_range_id_view/events_running/reserve*/clear` | scattered | yes | first try | easy |
| `passive_trigger(id)` → `previous_states_t{id, forward, backward}` | mid | yes (optionals per direction) | first try | easy |
| `format_node_state/format_graph_state/format_graph_dot` | mid | **could not drive at all** (see pitfalls) | 2 compile attempts | painful |

### udeps_query.hpp (unidirectional dependency graph)
| Face | Verdict | Notes |
|---|---|---|
| `make_node(bool complete=false)`, `make_nodes`, `make_edges` ×2, `make_edge(dependency_i, dependent_i)` | easy | param names here ARE explicit (`dependency_i/dependent_i`) — unlike deps' `child_i` |
| `query(id)`, `defuse(id, as_complete=true, query_me=false, query_deps=true)` | ok | tri-bool defaults; `query_me=true` re-triggers the node itself |
| `seed_all_nodes`, `is_complete/is_unresolved/is_unrecoverable/is_failed/view_all_fail_ids` | ok | **`is_failed` = unrecoverable ONLY** (an unresolved node is NOT "failed") — naming trap |
| `get_node` (optional) / `get_node_cref` (optional ref) / `dependency(id)` / `get_range_id_view` / `get_connections_view` / `run_one_callback`/`run_all_callback` / `reserve*`/`clear`/`events_running` | easy | |
| `format_*` faces | not drivable | same unformattable-span issue as deps |

### rdeps_query.hpp (unsafe recycling variant)
| Face | Verdict | Notes |
|---|---|---|
| `make_node` (recycles free list), `make_edge`, `query` | ok | **unsafe: self-edge/OOB are `assert`s (release-UB), not `false` returns** |
| `defuse_and_free(id)` / `defuse_and_yield(id)` | ok | free = complete+recycle (node_count→0, `node_size_limit` keeps slots; `make_node` returns a recycled id); yield = re-trigger loop ("spin until bored" quirk from stated_query's notes) |
| `seed_all_nodes`, `node_count` vs `node_size_limit`, `get_node` (**bare copy, no bounds check** — same name as udeps' optional-returning face), `is_unresolved/view_all_fail_ids/run_one_callback/run_all_callback/clear` | easy | |

### stated_query.hpp (event/signal wrappers)
| Face | Verdict | Notes |
|---|---|---|
| `basic_dependency_graph_t<ver, event_t, max_invalid>::run_one/run_all` | ok | event dispatch order in `ignite_join_defuse_all_impl` (static `ignite_join_defuse_all` → `ignite_all/join_all/defuse_all` → per-event `ignite/join/defuse(reverse order, `std::move(e).defuse(graph)`) is inferable but took a careful read; event must be constructible from `previous_states_t` |
| `signal_dependency_graph_t<ver, max_invalid>::run_one/run_all(cb)` | easy | `cb(graph, previous_states_t)` |
| `basic_uni_dependency_graph_t`, `signal_uni_dependency_graph_t`, `basic_unsafe_uni_dependency_graph_t` (+ signal variant) aliases | ok | each needs its own event/callback shape; aliases listed at file bottom |
| `states_ns::states_e`/`state_to_str`/`inf_states_e`/`stated_dependency_graph_t`/`infinite_dependency_graph_t` | easy | `state_to_str` overloads are inconsistent (string view vs `int32_t`) but both drivable |

### algo.hpp (umbrella + `calculate_too_much_t::make`)
| Face | Verdict | Notes |
|---|---|---|
| `calculate_too_much_t<ver>::make(range_of_range)` | ok | the only face *defined in* algo.hpp; returns idoms/forest/scc/sequenced-components; input is any range-of-ranges |
| via includes: `make_basic_forest`, `basic_forest_t` (`node_count/edge_count/get_toes_of/get_edge_from_to/is_graph/invariant/range`), `make_inv`, `make_edgeless_graph` | easy | CSR model is clean |
| `calculate_strongly_connected_components` (+`_with_index`) | ok | **rows come in REVERSE topological order** (hinted only by a one-line comment "// the SSC order is in reverse topological partial order") |
| `calculate_acyclic_graph_topological_sort_components` | easy | cycle nodes become `uintlen_t(-1)` placeholders + 0 waves (nice cycle detection) |
| `calculate_graph_sequenced_components` | ok | cyclic-SCC members get NEGATIVE wave numbers — must read the code to know |
| `calculate_dominators_from_entry(entry, forest, inv)` | ok | needs the inverse forest as 3rd arg (or you get pred=successors) |
| `calculate_shortest_positive_path` (+ `_entry_edge_distance`) | easy | weights indexed by global edge id |
| `calculate_breadth_first_levels_no_parent` | ok | 3 callbacks + 2 output spans + visit order; requires-clause readable |
| `disjoint_set_union_t::init/find_and_unite_root/is_united` | easy | aggregate: must assign `parent_then_rank` then `init(n)` |

## Pitfalls hit (the valuable output)

1. **`format_*` faces are broken for every graph variant** (deps/udeps/rdeps
   `format_node_state`, `format_graph_state`, `format_graph_dot`, `format_node_state_dot`).
   - Symptom: instantiating `format_node_state(A)` dies *deep inside byte_str*
   (`formatting_object_t::format_to_pv` — `is_formatted_c<Ts...>` false), ~60 lines of
   template backtrace, nothing pointing back at the graph header.
   - Root cause (probed directly): `is_formatted_c<std::span<const uintlen_t>, version_t>`
     is **false** — `format_node_state_direct` (deps_query.hpp:240, udeps equivalent) formats
     `get_connections(...)`, a span. Probes confirmed `long`, `unsigned long`, `int`,
     `unsigned char`, string views ARE formatted; the span is the sole failing arg.
   - Verified it fails identically with the library's OWN `states_ns::states_e`
     (probe: `basic_dependency_graph_base_t<version_t{}, states_e::max_invalid_v>` +
     `format_node_state`), i.e. **no user can drive these faces in this build**.
   - Also tried providing the ADL hook `state_to_str(my_enum)` returning
     `static_string_view_t` (that half worked — args became string views) — span still kills it.
   - Fix that worked: none; dropped the faces (recorded as not drivable).

2. **`basic_forest_t::range()` view ergonomics** (csr.hpp): `scc.range()` returns a
   `transform_view` that is (a) **not borrowed** → `std::ranges::begin(scc.range())` on the
   temporary is a hard error (must name the view first), and (b) its iterators are
   **input-only** (category shows `output_iterator_tag`; `std::next`/`std::advance` are
   deleted) → no iterator arithmetic; range-`for` only. Cost: one compile iteration.

3. **State enum must live in a namespace where ADL finds `mjz::to_underlying`**
   (deps_query.hpp:30-35 concept `dependency_state_c` requires unqualified
   `to_underlying(s) noexcept -> unsigned_integral`). A global-namespace enum fails the
   concept with no hint; define it in `mjz::graph_ns` (or `mjz`). Underlying type must be
   unsigned and the max-invalid enumerator non-zero (`static_assert(!!to_underlying(...))`,
   deps_query.hpp:55).

4. **`make_edge` argument semantics differ across variants**: deps names them
   `(id, child_i)` where **`child_i` is the dependent**; udeps/rdeps name them
   `(dependency_i, dependent_i)`. Easy to get backwards in deps. The mirrored
   `make_edges(span, node)` overload means "node depends on every id in span" —
   positionally mirrored but semantically reversed vs the primary overload.

5. **`dec_zero_in_degree()` INCREMENTS `active_connections`** (deps_query.hpp:222-229) —
   the name says "dec", the body does `++me.active_connections`. Purely cosmetic until you
   hand-verify progress states, then it costs minutes.

6. **Failed `make_edge` still mutates**: udeps `make_edge` into a completed node returns
   `false` **but the edge is already registered in the provider's list** and the completed
   dependent is poisoned to *unrecoverable* (udeps_query.hpp:316-323). A's connections
   ended up `[D,B]` after the "failed" call — observable via `get_connections_view`.

7. **`is_failed` ≠ unresolved** (udeps/deps): `is_failed` means *fatal/unrecoverable only*
   (`unresolved_fail` flag opt-in via `flags_e::unresolved_fail_bit`). A fresh unrun node is
   unresolved but **not** failed.

8. **SCC row order is reverse-topological** (scc.hpp:198-206): first row is the
   *last*-popped SCC ({3} singleton first, cycle second). Only hinted by a one-line comment.
   My first expectations were inverted → 2 FAILs, fixed after a debug probe.

9. **Mid-state `defuse` re-triggers immediately** ("trigger freedom" quirk, stated_query.hpp
   notes): `defuse(P, {done, invalid}, forward)` on a dependency-less node latches
   `{done,done}` *triggered* (not asleep) and re-queues P for the next wave. Expected
   "asleep", got the documented-but-buried spin quirk.

10. **`seed_all_nodes` (deps) triggers both directions** — calling it and then driving only
    forward leaves backward states latched passively-triggered forever (harmless but
    surprising). Its return `{fwd_seeds, bwd_seeds, invalid}` required reading the loop body.

11. **`run_all_callback`/`run_all` return the REMAINING limit** (not the number of waves),
    and the wave callback is invoked one extra time with an **empty** view after the last
    event wave (4 invocations for a 3-wave chain). Verified by counting.

12. **`version_t` is a hidden global constant** — every algo/scc/toposort/dom/dijkstra
    template takes `version_t version_v` as FIRST template arg with (mostly) no default;
    you must write `calculate_scc<mjz::version_t{}>(...)` while `make_basic_forest` has a
    default. `version_t{}` is `{3}` — a value you never choose.

13. **Two same-named `get_node` faces with different safety contracts**: deps/udeps return
    `std::optional` (bounds-checked, missing node → nullopt); rdeps (unsafe variant)
    returns a bare copy with no check.

14. **Ambiguous `edge_list_push_back` overloads** (bdeps_query.hpp:274/300): third param
    `bool force_realloc` vs `uintlen_t extra_later` — a literal `0`/`2` third argument is
    ambiguous; needs explicit `uintlen_t(n)`.

15. **QUICKSTART.md advertised in the reading list does not exist** at
    `mjz_lib/graph/QUICKSTART.md` (only inside the forbidden `mjz_lib/graph/test/`) —
    first-time users get zero onboarding text from the allowed surface.

Minor (my own slips, listed for honesty): a 4th empty row in the toposort test input
silently became an isolated 4th node (forest faces do zero shape validation — garbage rows
are just nodes); an OOB `n[4]` read in a filler check (removed).

## Final compile/run result

- `g++ -std=c++2a -O2 -g -w /tmp/ux_queries.cpp -o /tmp/ux_queries` → **compiles clean**.
- Run: **`ux_queries: 159/159 checks passed, 0 failed`**, exit 0.
- Two-TU link (both TUs include the header): identical result, no ODR/multiple-definition issues.
- Compile iterations used: 4 (2 for the format-face failure + view ergonomics, 2 for
  expectation fixes after runs). Faces not drivable: all `format_*` faces of
  deps/udeps/rdeps (broken formatter span arg, verified unfixable from the user side).
