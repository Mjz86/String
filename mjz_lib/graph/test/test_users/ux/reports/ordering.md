# UX Report — ordering headers (`mjz_lib/graph/toposort.hpp` + `mjz_lib/graph/scc.hpp`)

Task ID 1-b. First-time user, contextless. API discovered ONLY from the two assigned
headers plus their include chain (`csr.hpp` → `base.hpp` → non-graph mjz headers,
unread). `mjz_lib/graph/QUICKSTART.md` (promised in the brief) does not exist at that
path — the only QUICKSTART lives under `graph/test/`, which is off-limits. So the test
ran with zero getting-started docs.

- Usage header: `mjz_lib/test_users/ux/usage_ordering.hpp` (48 checks).
- Driver: `/tmp/ux_ordering.cpp` → `g++ -std=c++2a -O2 -g -w` — **compiles clean,
  runs clean: 48/48 checks passed, 0 failed** (exit 0). A bonus two-TU include +
  link run also passed (no ODR problems: everything is `inline`).
- Compile iterations actually spent: 3 (details in pitfalls P0, P3).

## Per-face UX table

### scc.hpp

| Face | Where found | Spelling inferable? | What I had to try | Verdict |
|---|---|---|---|---|
| `calculate_strongly_connected_components` | scc.hpp:200 | Signature yes; `version_v` has NO default → must write `<version_t{}>` | Find `version_t{}` spelling (only via base.hpp:82 defaults) | ok |
| `..._with_index` | scc.hpp:210 | Yes; pair return destructures fine | nothing | easy |
| `..._with_entry` | scc.hpp:186 | Param order `(entry_node, graph)` — graph LAST, unlike siblings | none | ok |
| `..._with_order` | scc.hpp:168 | Yes; `index_range_of_c` accepts `views::iota` | none | ok |
| `..._with_order_get_scc_count` | scc.hpp:36 | Signature yes, contract NO (out-param packing) | hand-decode packed ret | hard |
| `..._with_order_iota` | scc.hpp:149 | Signature yes; returned forest views INTO `ret` (lifetime trap) | used `.bounds()` seen only in csr.hpp:189 | hard |
| `..._analysis` | scc.hpp:257 | Yes | none | ok |
| `..._canon_analysis` | scc.hpp:297 | "canon" = canonical (undocumented name) | guess | ok |
| `make_condensation_dag` | scc.hpp:307 | Yes | none | easy |
| `scc_analysis_t` (`canonicalize`, `partial_node_order`, `three_way_compare_order`, `three_way_compare_fn`, `compare_fn`) | scc.hpp:224–254 | Members/methods public, clean | none | ok |

### toposort.hpp

| Face | Where found | Spelling inferable? | What I had to try | Verdict |
|---|---|---|---|---|
| `calculate_acyclic_graph_topological_sort_components` | toposort.hpp:477 | Yes + comment documents `uintlen_t(-1)` leftovers | none | easy |
| `..._topological_sort_events` (7 callbacks) | toposort.hpp:307 | Requires-clause readable but `+x` idiom odd; every callback must be `noexcept` and return `bool`; parameter ORDER (found/node before entry) must be read off the param list | typed all 7 lambdas, `noexcept` each | hard |
| `calculate_acyclic_graph_sequenced_components` | toposort.hpp:420 | Return is a SECRET 2·n packing `[wave numbers | topo order]` — name doesn't hint the layout | decode by hand | hard |
| `..._topological_sort_sequenced_components` | toposort.hpp:448 | Same packing, `uintlen_t` flavor | near-duplicate name of previous | hard |
| `..._topological_sort_waves` | toposort.hpp:530 | Yes, but returned forest's "nodes" are WAVES (`nodes_index`=wave offsets) | none once re-read | ok |
| `calculate_graph_sequenced_components` | toposort.hpp:272 | Return packing `[node waves | ~scc map | scc topo]`, length `nc*2+scc_count`; complement encoding `~scc` only in body (line 139) | got waves 1-based wrong on 1st run | hard |
| `..._components_tuple` | toposort.hpp:285 | Same thing but split — friendlier | none | ok |
| `calculate_graph_sequenced_components_events` (16 callbacks!) | toposort.hpp:37 | 16 positional callbacks; requires-clause per callback; `wave_exit` comes BEFORE `wave_entry` | 16 lambdas, careful order | painful |
| `calculate_graph_topo_sequenced_components` | toposort.hpp:488 | Yes (3-tuple) | none | ok |
| `calculate_graph_topo_scc_order` | toposort.hpp:505 | Yes | none | ok |
| `node_to_scc_map` | toposort.hpp:516 | Yes; lvalue `vector<uintlen_t>` satisfies `mutable_index_range_c` | none | easy |

CSR input side (from include chain, needed by everything): `make_basic_forest` (csr.hpp:667)
rows-of-targets builder — genuinely easy and the single pleasant discovery; `range()`,
`node_count()`, `edge_count()` faces obvious.

## Pitfalls hit (the valuable output)

- **P0 (compile iteration 1):** my `ux_ordering()` sat inside a namespace, the fixed
  driver calls it unqualified. Fix: `using ux_ordering_ns::ux_ordering;` at global scope.
  My bug, not the library's — cost one iteration.
- **P3 (run 1, five [FAIL]s):** wave numbers are **1-based** (`wave_index_sequence++`
  before use, toposort.hpp:379/196) and the wave that early-exits is STILL counted. I
  predicted `[-1,-1,-1,1]` / `waves==1` for early exit; actual `[-1,-1,-1,2]` and
  `waves==2`. Also `calculate_graph_sequenced_components` returns length `nc*2+scc_count`
  (lone node → 3, not 2). Neither contract is stated anywhere outside the bodies.
- **P1:** every algorithm template takes `version_t version_v` as a class-type NTTP with
  **no default** (scc.hpp:33/146/165/184/199/208/256/295/306; toposort.hpp:34/269/281/305
  /418/446/475/484/503/513/528) while csr/base faces DO default it (csr.hpp:663). You
  must write `<version_t{}>` (spelling learned from base.hpp:82) on every call. No hint
  what other version values exist or what a "version" even selects.
- **P2:** the events faces require each callback to be `noexcept` (requires-clause
  `{...} noexcept;`) and use the unary-plus idiom (`+edge_id`, scc-side `+node_index`).
  A non-`noexcept` lambda → wall of constraint failure; wrong callback ORDER → silent
  wrong behavior when signatures overlap (dummies), constraint error otherwise. 16
  positional callbacks with `wave_exit` before `wave_entry` (toposort.hpp:37–45) is the
  single most painful call site in the library so far.
- **P4:** `calculate_strongly_connected_components_with_order_get_scc_count`
  (scc.hpp:36) treats `ret` as bump-allocated scratch (`total_node_count*7` slots,
  scc.hpp:44) and finally leaves packed `[scc starts | members]`. Nothing in the
  signature says this; the `asserts(...)` traps would fire on a wrong-sized ret.
- **P5:** `..._with_order_iota` returns a forest of iota RANGES OVER the user's `ret`
  vector (scc.hpp:158) — ret must outlive the returned forest, and its faces
  (`bounds()`, `from_the_iota_bounds`) are only visible in csr.hpp usage, not in any
  doc.
- **P6:** near-duplicate names `calculate_acyclic_graph_sequenced_components` vs
  `calculate_acyclic_graph_topological_sort_sequenced_components` (differ only in
  `intlen_t` vs `uintlen_t` result); "canon" is a made-up abbreviation;
  "sequenced components" semantics are only definable by reading the algorithm body.
- **P7:** `mjz_lib/graph/QUICKSTART.md` does not exist (only `graph/test/QUICKSTART.md`,
  forbidden). Zero reachable documentation for a newcomer.
- **P8:** `MJZ_CX_FN` / `MJZ_CX_AL_FN` / `MJZ_EXPORT` / `pair_t` / `tuple_t` /
  `version_t` / `uintlen_t` / `intlen_t` all come from mjz_lib root headers outside
  the allowed reading set — the graph headers are magic-symbol-heavy but DO compile
  self-contained (include chain `scc.hpp/toposort.hpp → csr.hpp → ../optional_ref.hpp,
  base.hpp → ../releasers.hpp, ../ring.hpp` resolves with true-relative quotes, no `-I`).
- **P9:** `calculate_strongly_connected_components_with_entry(entry, graph)` puts the
  graph second — inconsistent with all sibling faces.
- **P10 (nearly hit):** the CSR convention `nodes_index.size() == node_count` with the
  LAST node's row running to `edges.size()` (csr.hpp:165–176,309) — not the classic
  `nc+1` prefix array. I dodged it only by using `make_basic_forest`; hand-building CSR
  from rows would very plausibly be built wrong.

## Final compile/run result

`g++ -std=c++2a -O2 -g -w /tmp/ux_ordering.cpp -o /tmp/ux_ordering && /tmp/ux_ordering`
→ compiles clean (no warnings shown under `-w`; zero library errors),
runs and prints **48/48 checks passed, 0 failed**, exit code 0. Two-TU include+link
ODR sanity run: also clean.

Faces driven: 21 distinct public faces across both headers (10 scc + 11 toposort,
plus the `scc_analysis_t` method group), on DAG / cyclic / duplicate-edge / empty /
lone-node shapes.
