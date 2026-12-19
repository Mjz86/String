# UX report — color.hpp / dot.hpp / bijective.hpp (Task 1-h, "color misc")

Tester context: first-time user, only the three assigned headers + their
`mjz_lib/graph/*.hpp` include chain (csr.hpp, base.hpp, optimize.hpp, algo.hpp
and its chain) were read. No tests, no QUICKSTART (see pitfall #1), no web.

- usage file: `mjz_lib/test_users/ux/usage_color_misc.hpp`
- entry: `inline int ux_color_misc()` (in `ux_color_misc_ns`)
- driver: `/tmp/ux_color_misc.cpp` → `g++ -std=c++2a -O2 -g -w … && run`
- final result: **26/26 checks passed, 0 failed, exit code 0**
  (also linked from two TUs to prove ODR-safety of the all-inline header).
- compile iterations used: ~9 of the 12 budget (2 of them deliberate
  compile-error "probing" of the opaque string type).

## Per-face UX table

| Face (header:line) | Found how | Call inferable? | What I tried before it compiled | Verdict |
|---|---|---|---|---|
| `color_graph_greedy` (color.hpp:70) | scan of the namespace body | yes — `const basic_forest_t<version_v,T>&`; **version_v deduces** from the graph type, no explicit template arg needed | nothing — first spelling compiled | easy |
| `color_graph_greedy_by_order` (color.hpp:36) | same scan | yes; `order` = any sized random-access range of uint | nothing | easy |
| `color_chordal_graph` (color.hpp:154) | same scan | yes; MCS ordering comes transitively via optimize.hpp | nothing | easy |
| `color_timeline` (color.hpp:81) | same scan | **hard**: element type is `mjz::basic_index_range_t` (lives in versions.hpp, *not* re-exported into `graph_ns`); `.i`/`.n` fields only documented by color.hpp's own internals | 1) `g::basic_index_range_t<...>` → compile error; 2) `mjz::basic_index_range_t<g::version_t{}>` works | hard |
| `color_timeline<packed_keys=true>` (color.hpp:77) | template head | ok once the element type is known — `packed_keys` is the **2nd** template param so you must also write the version: `<g::version_t{}, true>` | worked first try after the type fix | ok |
| `assign_locations_linear_scan` (color.hpp:163) | same scan | callback shape only readable inside the `requires` clause: `(reg_count, spill_count, source_index, bool is_reg, location_index)`, must be `noexcept`; live-range element must be a `[source,i,n]` structured-bindable aggregate — no concept names it | custom 3-field struct + 5-arg noexcept lambda worked first try | ok |
| `assign_locations_linear_scan_compact` (color.hpp:204) | same scan | same as above | nothing extra | ok |
| `build_interference_undirected_graph` (color.hpp:257) | same scan | `noexcept` symmetric binary predicate; returns a CSR `traversal_result_t` | nothing extra (symmetry is trivially satisfied at the requires probe values) | ok |
| `directed_graph_to_dot` (dot.hpp:79) | same scan | call is easy; **consuming the result is not** (see pitfall #4) | 4 attempts to get printable bytes | hard |
| `directed_graph_to_dot_styled` (dot.hpp:43) | same scan | `edge_name_array` = anything with `operator[](uintlen_t)`; name/style are `basic_string_view_t` — constructible via `static_string_view_t<version_t{}>("T")` exactly as the default args show | vector<uintlen_t> names + `static_string_view_t` worked first try | ok |
| `range_bijective_inv` (base.hpp:83, pulled by bijective.hpp) | include chain | plain range → inverse; `-1` entries are "holes" both ways | nothing | easy |
| `original_order_transform` (bijective.hpp:34) | scan | **no** — returns a `views::_Partial` adaptor closure, not a range; nothing in the header says "pipe me" | 1) iterate the return value → "has no member named 'begin'"; 2) `iota | original_order_transform(p)` works; 3) `std::vector(v.begin(), v.end())` on the piped view then failed (non-C++17 iterators) → range-for | hard |
| `optimize_transformer_ordering` (bijective.hpp:41) | scan | sz + `noexcept` key callable | nothing | easy |
| `make_reorder_bijective_transform_indices` (bijective.hpp:58) | scan | (map, iterator) → gather vector | nothing | easy |
| `make_reorder_inv_bijective_transform_indices` (bijective.hpp:74) | scan | (map, iterator) → scatter via inverse | nothing | easy |
| `reorder_range_bijective_transform_indices` (bijective.hpp:83) | scan | in-place; **silently consumes the map** (see pitfall #8) | nothing (map must be a *mutable* range) | ok |
| `reorder_range_bijective_transform_iterators` (bijective.hpp:105) | scan | map is a range **of iterators** + `beginning` iterator by value | nothing | ok |

## Pitfalls hit (the valuable output)

1. **QUICKSTART.md does not exist** at `mjz_lib/graph/QUICKSTART.md` (the only
   copy in the repo lives under `graph/test/`, off-limits for this exercise).
   A first-time user has zero onboarding docs. (doc gap, not code)
2. `mjz::graph_ns` **does not re-export `basic_index_range_t`** (defined in
   `mjz_lib/versions.hpp`), yet color.hpp/csr.hpp use it unqualified by riding
   enclosing-namespace lookup. From user code `g::basic_index_range_t<...>`
   is a compile error — fix: `mjz::basic_index_range_t<g::version_t{}>`.
   Same for anything else only `using mjz::…`-ed in base.hpp: intlen_t,
   pair_t, tuple_t, uintlen_t, version_t ARE re-exported; the rest is not.
3. The **default version is invisible**: error diagnostics revealed
   `version_t{}` == `version_t{3}`. color.hpp's coloring entry points declare
   `template <version_t version_v, …>` **without a default** (color.hpp:69,
   :153, :35), so a naive `color_graph_greedy<…>(g)` needs the magic value —
   but plain deduction from `basic_forest_t<version_v,T>` worked, so the
   natural call `g::color_graph_greedy(graph)` compiles. dot.hpp:42/:77 are
   the same shape and also deduce. Good — but nothing tells you that.
4. **Consuming dot.hpp's output took 4 attempts.** The return type
   `mjz::bstr_ns::basic_str_t<version_v>` is opaque from the allowed headers:
   - `.view()` → no member; GCC hinted `'bview'`.
   - `bview()` → `bview` is a **nested type alias**
     (`base_string_view_t<version>`), not a function.
   - `basic_str_t::bview sv{str}` constructs fine, but that view has **no
     `begin/end/data/size/c_str/bytes`** — dead end.
   - probing (deliberate bogus-member compiles) finally showed the STRING
     itself has `.data()` + `.size()` (GCC "did you mean" hints). That is the
     only way I found to print a dot graph: `str.data(), str.size()`.
5. `original_order_transform` (bijective.hpp:34) **returns a partially-applied
   adaptor**, not a view; must be used as `range | original_order_transform(p)`.
   And the resulting piped view's iterators are not C++17-input-iterators, so
   `std::vector(v.begin(), v.end())` fails with a wall of SFINAE errors;
   a range-for over the view works. Net: 2 surprises for a 3-line function.
6. Timeline coloring contracts are only in comments/behavior:
   half-open `[i, i+n)`; an **empty timeline keeps color `uintlen_t(-1)`**
   (comment at color.hpp:83); and the free list is **LIFO** — a freed color is
   reused most-recently-freed-first, not lowest-index-first. My hand-expected
   "A@slot0 B@slot1 C@slot0" was wrong; actual "…C@slot1". Nobody would
   guess that without reading the sweep loop.
7. `color_graph_greedy_by_order` order-dependence: colors differ by order, but
   on small bipartite-ish inputs the count often does not — my first
   expectation ({2,1,0}, count 3 for order {2,1,0}) was wrong; the correct
   result is {0,1,0}, count 2 (first-free-color scan hits the -1 sentinel
   slots). Behavior is fine; the mental model of "first-fit over availability
   bits overloaded into the color array" (color.hpp:41-62 packs color<<1|1 and
   overloads bit0 as both "node colored" and "color available") is genuinely
   hard to reverse-engineer.
8. `reorder_range_bijective_transform_indices` (bijective.hpp:83) **destroys
   its `map` argument** — after the call the map is the identity permutation.
   Undocumented side effect (the cycle-chasing loop rewrites `*(mp+old_i)`).
   `reorder_range_bijective_transform_iterators` (bijective.hpp:105) likewise
   rewrites the map to identity *iterators*. Verified by checks 25/26.
9. `build_interference_undirected_graph`'s requires-clause "symmetry check"
   (`bool(has_interference(a,b)) == bool(has_interference(b,a))`,
   color.hpp:260-263) only ever evaluates at value-initialized probe values
   (0,0), so it is really a signature/duck-typing check, not a symmetry
   guarantee. Harmless, but misleading to read as a contract.
10. Include weight: `dot.hpp` (2 functions) drags in `algo.hpp` →
    dijkstra/dom/dsu/idf/loop/scc/search/toposort + the byte_str formatting
    stack. Compile cost for printing a graph is large.
11. House style speed bumps (mine, but representative): a namespace must be
    aliased as `namespace g = mjz::graph_ns;` (not `using g =`), and
    `MJZ_CX_FN`/`MJZ_EXPORT`/`pair_t` macros/aliases are opaque but harmless —
    `pair_t` returns structured-bind fine.

## Final compile/run

`g++ -std=c++2a -O2 -g -w /tmp/ux_color_misc.cpp -o /tmp/ux_color_misc &&
/tmp/ux_color_misc` → exit 0,
`ux_color_misc: 26/26 checks passed, 0 failed`.
Dot output sanity (actually printed by the run):
`digraph G { node[shape=circle…]; 0;1;2; 0 -> 1;0 -> 2;1 -> 2; };`
and for the styled face with names 10/11/12 and name "T":
`digraph T { … 10;11;12; 10 -> 11;10 -> 12;11 -> 12; };`.
