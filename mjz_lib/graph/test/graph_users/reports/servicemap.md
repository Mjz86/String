TASK ID: other-components-8/8 (the "servicemap" usage, dot.hpp + bijective.hpp)

# First-time-user report: an ops-dashboard exporter over dot.hpp + bijective.hpp

## The task I was given

Act as a senior C++ engineer who has never used this library. Build "servicemap":
an ops-dashboard exporter for a 9-service microservice call map, decommission two
services mid-session (legacy-audit, billing), compact the graph to dense ids 0..6
with the bijective reorder family doing the renumbering, and emit the compacted
map through dot.hpp — every fact hand-derived and pinned first, exit 0 iff all
pins pass.

## What I read, in order

1. `graph/test/QUICKSTART.md` (40 lines) — the preamble, the CSR build, the
   callback rule, the honest-warnings list. Exactly enough to start.
2. `graph/test/ALGO.md` — grepped `### dot.hpp` and `### bijective.hpp` and read
   both sections only. The catalog is genuinely greppable; the style verdicts and
   the "destroys the map" note on the in-place reorder both mattered later.
3. `graph/dot.hpp` (89 lines) and `graph/bijective.hpp` (154 lines) — the two
   components under test.
4. Glue/contract reading that the components forced on me:
   `graph/base.hpp` (range_bijective_inv, the index-range concepts),
   `graph/csr.hpp` (basic_forest_t, make_basic_forest),
   `byte_str/formatting/range_formatters.hpp` (what `s` in `{:s:s}` means),
   `byte_str/formatting/base.hpp` (escape rules, is_formatted_c),
   `byte_str/string.hpp` (what the returned basic_str_t offers: data(), size(),
   length(), operator[], ==, is_error, has_null — and, importantly, no
   null terminator).

## Scenario -> library mapping

| scenario step | library face used |
| --- | --- |
| build the 9-service call map | `csr.hpp`: `make_basic_forest`, `is_graph`, `node_count`, `edge_count` |
| keep-map: dead ids -> -1, survivors -> dense 0..6 | my own scan (the family has no compaction face; csr's `compress_nodes`/`transform_remap` exist but the task pins the bijective family) |
| new id -> old id (inverse reorder) | `bijective.hpp`/`base.hpp`: `range_bijective_inv` (via `make_reorder_inv_bijective_transform_indices` for the display order) |
| renumber the name rows | `make_reorder_bijective_transform_indices` (gather) |
| renumber each edge row's targets | `original_order_transform` (lazy permuting view piped over each row) |
| "who sits in compacted seat j" | `original_order_transform` piped over `iota(0,7)` |
| alphabetical dashboard display order | `optimize_transformer_ordering` (argsort by name, noexcept projection) |
| display-order names / restore original order | `make_reorder_bijective_transform_indices` / `make_reorder_inv_bijective_transform_indices` (roundtrip) |
| in-place row permutation for display | `reorder_range_bijective_transform_indices` (cycle chase) |
| in-place permutation via iterators | `reorder_range_bijective_transform_iterators` |
| id-space -> seat-space target remap | `range_bijective_inv` + `original_order_transform` |
| emit dot for compacted / plain / alphabetical views | `directed_graph_to_dot_styled`, `directed_graph_to_dot` |

## What was smooth

- The QUICKSTART preamble is honest: `using namespace mjz;` +
  `using namespace mjz::graph_ns;` and I never needed a std include — not even
  for `std::printf`/`std::vector`/`std::string_view`. That re-export promise held.
- `make_basic_forest` + `is_graph` + counts: zero friction, first try.
- Every face of the bijective family did exactly what I hand-predicted from the
  header: the gather `ret[i] = data[map[i]]`, the argsort projection, the
  inverse-gather roundtrip, and both in-place cycle chases. All of my
  hand-derived pins for those faces matched on the first run.
- The dot output format decoded cleanly from the source: the raw literal gives
  `digraph {name} {` / 12-space style line / 12-space glued `name;` node
  declarations / 12-space glued `src -> dest;` edge lines / 64-space `};`, and the
  `s` in `{:s:s}` means "no brackets, empty separator". All three emissions
  (styled id-order, plain iota-named, styled alphabetical) matched my hand-written
  expected strings byte-for-byte on the first run.
- The map-destruction contract of the in-place reorders (`map` rewritten to
  identity) is real and pin-able — ALGO.md's warning was exact.

## What bit me (exact diagnostics and traps)

1. **The wall: `graph/dot.hpp` does not compile from its own include set.** My
   first driver (only `graph/dot.hpp` + `graph/bijective.hpp` + `graph/csr.hpp`)
   failed with pages of
   `base.hpp:835:26: error: no matching function for call to '...format_to_pv(...)'`
   — even for the plain `directed_graph_to_dot(g)` face with all-default
   arguments. Static-assert probes isolated it: `is_formatted_c<tuple_t<uintlen_t,
   char>>` is false, because the tuple/range formatters live in
   `byte_str/formatting/range_formatters.hpp`, which dot.hpp never includes (it
   only pulls `basic_formatters.hpp` + `format.hpp`). The lib's own fuzz dot test
   only compiles because `ssa_pipeline.hpp` includes the full
   `alllib_import.hpp` aggregate first. So the QUICKSTART promise "include what
   you need" breaks on this header. I report this as a finding and include the
   one missing lib header in my usage header — that is the only non-`graph/*`
   include I have.
2. **Coordinate-space trap in the emitter (my bug, but the API invites it).**
   `directed_graph_to_dot_styled` labels node `i` with `edge_name_array[i]` and
   prints row `i`'s targets verbatim — it does NO remap. When I passed
   alphabetically reordered rows with alphabetically ordered names, node ids and
   name positions silently fell out of sync and the emission told a coherent-looking
   lie (`auth -> reports; ... gateway -> gateway;`). Symptom-free wrong output;
   I caught it only because the edge line differed from my hand-derived pin.
3. **`std::string_view` names format as char lists.** The styled face's
   requires-clause only checks `edge_name_array[+i]` — so a
   `std::array<std::string_view, 7>` name array happily compiles and emits
   `[e, d, g, e] -> [g, a, t, e, w, a, y]` — each name printed as a bracketed,
   comma-separated char range. Use the repo's own
   `bstr_ns::basic_string_view_t` for names; that renders correctly. Exactly the
   "indexability checked, formattability not" weakness ALGO notes.
4. **The returned `basic_str_t` is not NUL-terminated** (`has_null()==0`).
   `std::printf("%s", s.data())` would read past the buffer; I used
   `%.*s` with `s.size()` everywhere. `data()`/`size()`/`is_error()` are the
   useful faces I found; there is no `operator std::string_view`.
5. **`range_bijective_inv` writes `inverse[map[i]] = i` unchecked** — any value
   that is neither `-1` (skipped by contract) nor `< size(map)` is an
   out-of-bounds write. The compaction map's `-1` holes are safe; feeding the
   7-entry survivor map (whose values run up to 8) to it would not be. Decoded
   from base.hpp:83-93, not executed.
6. Minor: the emitted text embeds the raw literal's own indentation (12/64
  spaces) — graphviz does not care, but byte-exact tests must (and mine do).

## Build

- `g++ (Debian 14.2.0-19) 14.2.0`, `-std=c++2a -O0 -Wall -Wextra`:
  **zero warnings**, clean exit. Compile time of the driver TU: ~6.8-9.0 s
  (the formatting engine is heavy; dot.hpp pulls all of it).

## Pinned facts

28 numbered checks, every one pinned to a value hand-derived before its code
ran (compaction map `{0,1,-1,2,3,4,-1,5,6}`, its inverse `{0,1,3,4,5,7,8,-1,-1}`,
the double-inverse roundtrip, the compacted name list, the 7 compacted rows,
node/edge counts, the seat view, argsort `P = {2,5,0,1,6,3,4}`, `invP =
{2,3,0,5,6,1,4}`, the gather/inverse-gather roundtrip, the in-place rows and
both map-destruction contracts, the seat-space rows, and three exact dot texts).

**Result: 28/28 PASS, 0 failed, exit code 0.**

## Mutation check

Copied the header to `/tmp/servicemap/mutated.hpp` and broke exactly one
expectation — the argsort pin `k_pinned_P {2,5,0,1,6,3,4}` ->
`{2,5,1,0,6,3,4}`. Rebuilt, reran:

- check 13 (the argsort pin itself): **[FAIL]**
- the pin's downstream consumers also failed correctly (18: iterator-map face,
  20: invP, 21: seat-space rows, 25: alphabetical emission — note the mutated
  emission printed `edge -> edge; ... gateway -> gateway;`, a wrong but
  well-formed graph),
- checks that ride the library-derived `P` (14-17) stayed PASS — the oracle and
  the computation are properly separated,
- `RESULT: servicemap 23/28 checks passed, 5 failed`, **exit code 5** (non-zero,
  as required).

## Typos noticed in graph/*.hpp (not fixed, per instructions)

- `csr.hpp:1020,1021,1023,1032,1047,1058` — `make_forest_given_parents_includes`
  and the parameter `includes_edge_fn`: "includes" should be "includes" (also
  called at `dom.hpp:276`; the same spelling appears in QUICKSTART.md line 73).
- `csr.hpp:265`, `deps_query.hpp:94-371`, `udeps_query.hpp:91-103`,
  `bdeps_query.hpp:76,97` — `bit_branchless_teranary` should be
  `bit_branchless_ternary` (defined with the typo in `memories.hpp:635`, outside
  graph/, but every graph call site spells it too).
- `udeps_query.hpp:88,89,95,96` — parameter `exeute` should be "execute"
  (same local at `rdeps_query.hpp:154-159`).
- Not a typo but a hygiene note: `bijective.hpp` opens with a stray blank line
  (line 1), and the in-place kernels' map-destruction contract is documented
  only in ALGO.md, nowhere in the header.

## Verdict

Yes, I would use it again — with a bodyguard. Once the single missing include
is added, everything else did exactly what the catalog promised, the reorder
family's contracts decoded cleanly from requires-clauses plus ALGO.md, and the
dot emitter's output was predictable to the byte from reading the header. The
rough edges are concentrated and known: a broken self-contained include for
dot.hpp, an emitter that trusts you to keep names and rows in the same id space,
a formatter-dispatch that fails ~100 lines deep instead of at the call site, and
in-place kernels that eat their map without a header-side warning.
