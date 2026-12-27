# First-time-user report: a freight dispatcher's bridge-inspection week over
csr.hpp's filtered-builder family

## The task I was given

Act as a senior C++ engineer who has never used this library. Build
"filterworks": a dispatcher's 9-city road registry during a bridge-inspection
week. The closed bridge SET is marked in the registry rows with the `none_v`
sentinel; the filtered-builder family must rebuild the open network
(`filtered_range_of_range`, `filtered_make_basic_forest`,
`filtered_make_basic_inv_forest`), the junk discipline must be pinned
(`is_graph` / `graphize`), a named-station registry rides
`graph_from_sparse_id_edges_t`, and on the degenerate day (ALL bridges
closed) the network must still answer through the edgeless trio
(`make_edgeless_graph` / `make_edgeless_view` / `make_edgeless_view_of`).
scc.hpp answers which cities stay mutually reachable (the circles),
toposort.hpp what delivery order stays legal (the waves), search.hpp the
depot's legs. Every fact hand-derived first, plain-loop oracles only,
exit 0 iff every pin passes, standalone build with NO `-I` flags.

## What I read, in order

1. `graph/test/QUICKSTART.md` (80 lines) — the preamble, the
   build->condensation->waves walk, the callback rule, the honest-warnings
   list. The warnings list is genuinely load-bearing (see below: I pinned
   three of its four items).
2. `graph/test/ALGO.md` — grepped my target faces
   (`filtered_range_of_range`, `filtered_make_basic_forest`,
   `filtered_make_basic_inv_forest`, `graphize`, `is_graph`, `get_toes_of`,
   `graph_from_sparse_id_edges_t`, `make_edgeless_*`) plus the `### scc.hpp`
   and `### toposort.hpp` and `### search.hpp` sections only. The catalog
   really is the manual; the "weaknesses" fields are where the traps live —
   I would have hit at least two walls blind without them (the no-count
   transpose's missing junk guard, `get_index_of` answering SIZE).
3. The headers themselves: `graph/csr.hpp` (1192 lines — the star),
   `graph/scc.hpp`, `graph/toposort.hpp`, `graph/search.hpp`.
4. Glue/contract reading the components forced on me: `graph/base.hpp`
   (the scalar re-export block, `zeros_view_t`, the concepts,
   `dummy_lambda_t`), `versions.hpp` (`basic_index_range_t`, `version_t`),
   `releasers.hpp` (`uintlen_t`/`intlen_t`), `tuple.hpp` (`pair_t` —
   `.first/.second` and structured bindings), and a peek at
   `asserts.hpp` to confirm the kernels' asserts are constexpr-transparent
   (they are — which is why the whole family replays at compile time).

## Scenario -> library mapping

| scenario step | library face used |
| --- | --- |
| build the live 9-city registry | `csr.hpp`: `make_basic_forest`, `is_graph`, `invariant` |
| mark the closed bridge SET in the rows | my own `uintlen_t(-1)` sentinel slots (the QUICKSTART's padding rule) |
| rebuild the open network | `filtered_make_basic_forest` (drops `none_v` only) |
| the dispatcher's own extra rule (no into-city-6) | `filtered_range_of_range(rows, pred)` piped into `make_basic_forest` — the pred face |
| who still feeds each city | `filtered_make_basic_inv_forest` (no-count face) / the counted face as the junk-guarded transpose |
| the legacy junk export (retired city 77 rides) | `is_graph` (the catch), `graphize` (the in-place order-preserving drop) |
| row reads for every table pin | `get_toes_of`, `get_row_of`'s vocabulary cousin, `get_edge_from_to` |
| the named-station registry (sparse ids 100..611) | `graph_from_sparse_id_edges_t` ctor + `keep_edge_i` (close a bridge by pair index) + `edge_maping` / `node_mapping` captures + `remove_duplicate_edges` knob |
| station id <-> compact id | `get_index_of` / `checked_get_index_of` / `get_var_of` |
| which cities stay mutually reachable (circles) | `scc.hpp`: `calculate_strongly_connected_components[_with_index]`, `..._canon_analysis` (`sccs` rows, `scc_has_cycle`, `dag_of_sccs`, `partial_node_order`, `three_way_compare_order`) |
| what delivery order stays legal | `toposort.hpp`: `calculate_acyclic_graph_topological_sort_components` (the -1-padded order), `..._sort_waves` (the wave CSR) |
| the circles' own legal order | `calculate_graph_sequenced_components` (negated circle waves + the scc order region), `calculate_graph_topo_scc_order` (the ordered forest) |
| the depot's legs from the open network | `search.hpp`: `calculate_breadth_first_levels_and_parent` (1-based levels) |
| the degenerate day (all bridges closed) | `filtered_make_basic_forest` over an all-`none_v` registry, compared byte-for-byte against `make_edgeless_graph(9)`; `make_edgeless_view(9)` / `make_edgeless_view_of(primary)` answering SCC + toposort + BFS THROUGH the view |
| every expectation | plain-loop oracles: push_back transpose, Floyd-Warshall mutual reachability, longest-path wave layering, hand BFS — never another lib kernel |

## What was smooth

- The QUICKSTART preamble is honest: `using namespace mjz;` + `using
  namespace mjz::graph_ns;` and I needed zero std includes — not even for
  `printf` or `std::vector` (the lib's own import chain carries them). The
  no-I contract (relative `"../../csr.hpp"` includes) works verbatim.
- The whole family is `MJZ_CX_FN`, and it is not a paper promise: my ENTIRE
  scenario — the filtered build, the transpose, `graphize`, the edgeless
  trio, SCC + toposort + BFS, even Tarjan THROUGH the zero-arc VIEW —
  replays in 8 `static_assert`s. I negative-checked one (`static_assert(!
  replay::open_build_ok())` refuses to compile), so the replay is not
  vacuous.
- The honest-warnings list is accurate, and I pinned three of its four
  items: the verbatim-copy trap (fact W.15: a plain `make_basic_forest` over
  the padded registry answers `is_graph()==false`), the `-1` TAIL-positional
  padding (V.01), the 1-based BFS levels (B.02). The fourth (never iterate a
  temporary forest's views) I obeyed by naming every graph before use.
- The `filtered_make_*` builders do exactly what the catalog says:
  `none_v`-dropped rows, byte-identical to `make_basic_forest` over my
  hand-cleaned rows (W.11/W.12), and the counted transpose face IS the
  guarded transpose — it swallowed my junk 77 where the no-count face would
  have written out of bounds (T.09).
- `graph_from_sparse_id_edges_t`'s three callbacks decoded cleanly from the
  requires-clauses, and the dedup knob's "lowest pair index wins" rule was
  exactly as documented (N.15) — `keep_edge_i` closing a bridge by pair
  index is a genuinely pleasant way to spell the scenario.
- `graphize()` on the junk export converged back to the clean open network
  byte-for-byte (J.05/J.07) — the junk-discipline story (is_graph catches,
  graphize drops, order preserved, parallels kept vs `canonicalize` which
  also sorts+dedups) is fully pin-able and fully documented.

## What bit me (exact frictions and traps)

1. **`none_v` is not reachable from the plain preamble.** QUICKSTART sells
   it as "the sentinel the row-shaped APIs already speak", but it lives in
   `graph/opt/base.hpp` inside `mjz::graph_ns::opt_ns` — one namespace
   DEEPER than the preamble reaches. csr.hpp itself spells `uintlen_t(-1)`.
   I aliased my own `NPOS = uintlen_t(-1)`; a fresh user who believes
   QUICKSTART gets a compile error. Either the doc or the namespace owes
   you one.
2. **The edgeless view is a different TYPE, and every helper must be
   generic.** My first compile died with
   `invalid initialization of reference of type 'traversal_result_t<>&'
   from ... basic_forest_t<..., transform_view<...>>`
   because my comparison helpers took `const traversal_result_t<> &`. The
   view family instantiates `basic_forest_t` with `zeros_view_t` storage;
   `traversal_result_t` is only the owning alias. Nothing in the docs says
   "write your client helpers against the template, not the alias" — but
   any first user who touches a view will hit this on day one.
3. **"Crossing edge" is YOUR vocabulary, not the API's.** My check "every
   crossing edge walks DOWN the condensation rows" first tested
   `edge.from != edge.to` — but that distinguishes NODES. An intra-circle
   arc (1->2) has different endpoints and the SAME component; the test must
   be `scc[from] != scc[to]`. My paper was right, my check was wrong, and
   the failure output looked like a lib bug until I printed the walk. The
   "crossing vs intra" discipline exists only in ALGO.md prose
   (`calculate_strongly_connected_components_analysis`'s entry).
4. **`get_index_of(absent)` answers SIZE, not -1** — pinned as N.11
   (6, not `none`). `checked_get_index_of` is the guarded twin. The names
   do not tell you which is which; ALGO's "weaknesses" field does.
5. **The id-family callbacks fire in SORTED-pair order, not input order.**
   My first N.06 pin assumed pair 6 fires the 7th `edge_maping` call; it
   fires the 8th (LAST), because the duplicate (pair 7) sorts second
   (key: from, to, index). The sort is documented, the callback ORDER
   implication is only in the ctor body. One FAIL on the first run.
6. **The no-count transpose face has NO junk guard — and says so nowhere in
   the header.** `filtered_make_basic_inv_forest(rows)` drops `none_v` only;
   a junk target is an out-of-bounds WRITE (`nds[edge]++` past the row
   arena). I could not pin that behavior (it is UB) — I pinned the counted
   face swallowing the junk instead (T.09) and learned the contract from
   ALGO's weakness note. A banner or assert in the header would have
   converted a silent-corruption trap into a loud one.
7. **The pred face does NOT drop `none_v` for you.**
   `filtered_range_of_range(rows, pred)` applies ONLY your pred; rows that
   still carry sentinel padding need the pred to fold the none-drop itself
   (`to != 6 && to != uintlen_t(-1)`). The defaulted face does it; the pred
   face silently doesn't. I pinned both sides (W.12 vs W.13) — the
   asymmetry is mine to document here.
8. **The condensed-sequencing arena packing is documented only in ALGO.**
   `calculate_graph_sequenced_components` returns ONE flat vector whose
   regions are [0,n) waves (negated on multi-node/self-sequenced
   components), [n,2n) the complemented node->scc map, [2n,2n+s) the scc
   order. ALGO itself flags "no plain-face doc line saying which span is
   which" as the face's weakness — I hand-decoded it from the events kernel
   and pinned all three regions (V.09/V.11). Two encodings of the same
   node->scc map live in one file (complemented vs raw); composing them is
   a footgun.
9. **Version-argument inconsistency in the id family.** The free functions
   default their `version_v` (`filtered_make_basic_forest(rows)` just
   works), and `make_edgeless_view_of` DEDUCES it from the forest argument
   — but `graph_from_sparse_id_edges_t`'s ctor params are all `auto&&`, so
   CTAD cannot see `version_v` and the struct must be spelled
   `graph_from_sparse_id_edges_t<version_t{}>`. There is no defaulted
   template argument and no guide. Easy to trip on; the error message
   ("no matching function") points nowhere near the cause.
10. **My own paper slip, but the doc invites it:** the SCC forest's
   `nodes_index` holds row BEGINS ({0,1,2,3,5,8}), not cumulative ends —
   I first wrote ends and C.03 FAILED. The begin-only discipline is stated
   only in `make_edgeless_graph`'s ALGO entry ("the N-entry BEGIN-only
   discipline"); the general rule lives in csr.hpp's two-word field
   comment. Similarly `is_canon_graph`'s and `is_sorted_unique_graph`'s
   defaults point OPPOSITE ways (parallels allowed vs rejected — pinned
   as N.17): the header alone does not warn you.

## Build

- `g++ (Debian 14.2.0-19) 14.2.0`, exactly
  `g++ -std=c++2a -O1 -Wall -Wextra /tmp/tu_fw.cpp -o /tmp/tu_fw && /tmp/tu_fw`
  (no `-I` flags, true relative includes inside the usage file):
  **zero warnings**, ~4.6 s, exit code 0.

## Pinned facts

107 numbered runtime checks (L.01-08 live registry, W.01-15 the filtered
week, T.01-09 transposes, J.01-08 the junk export, C.01-18 SCC circles,
V.01-13 delivery waves, B.01-04 depot legs, N.01-20 the named registry,
E.01-12 the degenerate day) plus 8 compile-time `static_assert`s replaying
the same tables at compile time. Every expectation hand-derived in the
file's header comment (the "paper") before compiling, cross-checked at
runtime against plain-loop oracles (push_back transpose, Floyd-Warshall
mutual reachability, longest-path wave layering, hand BFS).

**Result: 107/107 PASS, 0 failed, exit code 0.**

## Mutation check

Shadow-copied the usage header into a symlink tree (`cp -rs`), broke exactly
one hand-table pin (the open flat edges `{1,6,2,3,4,6,5,7,8}` ->
`{...7,9}`), rebuilt, reran:

- W.03 (the mutated pin): **[FAIL]**
- every other fact stayed PASS — the pins are independent tables, so the
  oracle and the computation are properly separated (mutating one
  expectation cannot poison its neighbors);
- `filterworks : 107 facts , 1 failed`, **exit code 1** (non-zero, as
  required).
- separately negated one constexpr replay (`static_assert(!
  replay::open_build_ok())`) and the TU refused to compile — the
  compile-time tables are genuinely evaluated, not vacuous.

## Typos noticed in graph/*.hpp (not fixed, per instructions)

- `csr.hpp` — the ruled coinages ride on: `edge_maping` (the ctor param),
  `make_forest_given_parents_includes` / `includes_edge_fn`,
  `bit_branchless_teranary` (defined outside graph/, every graph call site
  spells it too), `param_callback`.
- `scc.hpp:198` — the comment reads "the SSC order is in reverse
  topological partial order": SSC should be SCC (the acronym is correct
  everywhere else in the file).
- `calculate_strongly_connected_components_canon_analysis` — "canon" (the
  canonical-analysis spelling QUICKSTART itself carries); the alias face
  `make_condensation_dag` is the fresh-user-friendly one.
- `toposort.hpp`'s `calculate_acyclic_graph_topological_sort_events` and
  the whole 16-callback `calculate_graph_sequenced_components_events`
  family document the arena packing only in ALGO.md (see friction 8) —
  not a typo, but the sharpest doc gap I hit.

## Verdict

Yes, I would use it again — the filtered-builder family is a genuinely
good answer to the exact scenario I had: sentinel-padded rows in, a clean
CSR out, one face per discipline (drop-padding, drop-junk, transpose with
or without the guard), and the whole thing constexpr down to Tarjan on a
zero-arc view. The rough edges are concentrated and mostly knowable in
advance IF you read ALGO.md's weaknesses fields: `none_v` living one
namespace deeper than the advertised preamble, the view type breaking
`traversal_result_t<>`-typed client helpers, the unguarded no-count
transpose, the pred face not folding the none-drop, and the
`get_index_of`-answers-SIZE trap. With the catalog open in a second
window, every trap was a one-liner to route around, and 107/107 pins
passing on the second run (after one honest off-by-one and one
crossing-vs-intra bug of my own) is a better first-date result than I
have had with most graph libraries.
