TASK ID: U2 (the "filmset" usage, toposort.hpp -- the toposort family, starring the tuple wrapper)

# First-time-user report: a film production scheduler over toposort.hpp

## The task I was given

Act as a senior C++ engineer who has never used this library. Build "filmset": a
film production scheduler. Scenes have prerequisite scenes (shoot the DAG in
dependency order); scenes that can shoot in parallel form SHOOT DAYS (waves); a
prereq cycle (circular script dependencies) blocks every scene in and below it.
The scheduler needs the full shoot order, the wave count and each wave's scenes,
the blocked set when a cycle exists, and the per-scene event stream (a scene
becomes READY when its last prereq finished). Feature the NEWEST wrapper --
`calculate_graph_sequenced_components_tuple` -- directly, pinning what each
tuple element holds, plus its pair-returning sibling, the events face, and the
acyclic faces. Every fact hand-derived first (a plain Kahn I wrote myself is
the oracle), exit 0 iff all pins pass.

## What I read, in order

1. `graph/test/QUICKSTART.md` (81 lines) -- the two-namespace preamble, the
   CSR build (rows = the nodes a node points at), the callback rule
   (callbacks must be `noexcept`), and the one paragraph that pre-answered my
   hardest contract: the toposort order array's `-1` padding is
   TAIL-positional -- "slot i holds the i-th ORDERED node, the -1s only ever
   trail".
2. `graph/test/ALGO.md` -- grepped `### toposort.hpp` and read the whole
   section (lines 2107-2180). It decoded the two kernels' packed arenas (the
   16-cb unit kernel's `[0,n)` waves / `[n,2n)` complemented map / `[2n,2n+s)`
   queue), named the tuple face's four regions, and honestly flagged the
   family's weak spots I then confirmed one by one ("16 arguments of noise",
   "the ONE packed arena ... has no plain-face doc line saying which span is
   which").
3. `graph/toposort.hpp` itself (549 lines) -- two Kahn engines (a 7-callback
   plain one, a 16-callback unit/SCC one) and the plain/waves/sequenced/
   components/tuple/composite faces riding them.
4. Glue/contract reading the family forced on me:
   `graph/csr.hpp` (`basic_forest_t`, `make_basic_forest`, `make_inv`,
   `get_row_of`, `transform_node_only`), `graph/base.hpp` (the scalar
   re-exports, `version_t`, `dummy_lambda_t`), `mjz_lib/tuple.hpp` (that
   `pair_t`/`tuple_t` carry the std structured-binding protocol),
   `mjz_lib/releasers.hpp` (`uintlen_t`/`intlen_t` are 64-bit here),
   `mjz_lib/versions.hpp` (`version_t{}` = newest), and
   `all_macors.hpp`/`asserts.hpp` only to answer one question: is
   `MJZ_CX_FN` constexpr? It is -- which made a `static_assert` replay of the
   whole family possible.

## Scenario -> library mapping

| filmset step | library face used |
| --- | --- |
| build the scene DAG (edge prereq -> dependent, row = dependents) | `csr.hpp`: `make_basic_forest`, `is_graph`, `node_count`, `edge_count` |
| the script supervisor's PREREQ listing -> the dependents CSR | `basic_forest_t::make_inv()` (the transpose) |
| the full shoot order + shoot-day count | `calculate_acyclic_graph_topological_sort_components` |
| each shoot day's scene set (the waves) | `calculate_acyclic_graph_topological_sort_waves` (rows ARE the days) |
| per-scene day number, signed flavor (0 = blocked) | `calculate_acyclic_graph_sequenced_components` |
| per-scene day number, unsigned flavor + order copy | `calculate_acyclic_graph_topological_sort_sequenced_components` |
| the per-scene event stream (ready = edge_remove degree 0, shot = node_entry, day boundaries = wave_entry/exit) | `calculate_acyclic_graph_topological_sort_events` (7 callbacks) |
| the blocked set (cycle members + everything below) | the `-1` TAIL of the components order + my own membership/reachability scan |
| the call-sheet UNIT schedule (the circular block as one negated day) | `calculate_graph_sequenced_components_tuple` (THE star) |
| the same answer as one packed arena | `calculate_graph_sequenced_components` (the pair sibling) |
| the unit-level event stream (dawn-ready, circle-internal edges, forgotten scenes) | `calculate_graph_sequenced_components_events` (16 callbacks) |
| the call sheet re-sorted into shooting order | `calculate_graph_topo_sequenced_components`, `calculate_graph_topo_scc_order` |
| raw scene -> unit ids (the OTHER map encoding) | `node_to_scc_map` |
| `-1` padding at UNIT level (a wrong call sheet whose unit graph is circular) | the tuple's order element |

## What was smooth

- The QUICKSTART's tail-positional claim is simply true, and it pins cleanly:
  on the circular script the order is `[0 1 2 3 5 | -1 -1 -1]` -- 3 trailing
  sentinels, never a hole in the middle (facts B04/B05), and the doc's own
  canonical circle (`order = {3,-1,-1,-1}`) reproduces exactly (C01).
- **The tuple face is the best contract in the file.** Four named regions
  instead of one arena to decode: per-scene days (negated on a multi-member or
  self-sequenced unit), the complemented scene->unit map (`~unit`, so 0 means
  "in no unit"), the unit topological order (`-1` padded past the sequenced
  prefix), and the wave count. Structured bindings work. And it is literally
  the pair face's arena carved up -- I verified region-by-region equality
  (B21), so a client can pick names or the arena without semantics changing.
- Every single hand-derived expectation matched on the first run: 110/110,
  including the intricate early-exit traces (the "healed" abort, the all-
  sentinel clobber) and the day-3 subtlety where The Betrayal (5) shoots
  BEFORE First Clash (4) because 5 was freed while shooting scene 2 but 4 only
  while shooting scene 3.
- The constexpr replay just worked. `MJZ_CX_FN` means the whole family (vector
  arenas and all) evaluates in constant expressions; my 9 `static_assert`s
  replay filmset A and the filmset B tuple at compile time and echo the
  runtime answers (G05/G06).
- The no-`-I` contract held: my usage header includes `"../../toposort.hpp"`
  and `"../../csr.hpp"` (true relative paths), the standalone `/tmp` TU
  includes the usage header by absolute path, and `g++ -std=c++2a -O1 -Wall
  -Wextra` compiles it with **zero warnings** in ~7.6 s.
- `make_inv()` of the script supervisor's prereq listing is byte-identical to
  the hand-built dependents CSR (A03) -- the flip a scheduler actually needs.

## What bit me (frictions, each reverse-engineered -- header + face named)

1. **The pair face's packed arena is undocumented in the header.**
   `toposort.hpp`, `calculate_graph_sequenced_components`: the answer is ONE
   `vector<intlen_t>` of `2n+s` words and the header never says which span is
   which. I had to read the events kernel's `subspan` arithmetic (and ALGO.md's
   arena description) to decode `[0,n)` days / `[n,2n)` complemented map /
   `[2n,2n+s)` unit order. This is exactly ALGO.md's own weakness note, and it
   is also the argument FOR the tuple face: there, the return type is the doc.
2. **Two encodings of scene->unit live in one file.** The kernels store the
   map COMPLEMENTED (`~unit`, 0 = "in no unit" -- a representable, tested
   state), while `node_to_scc_map` fills RAW ids and leaves absent scenes
   UNINITIALIZED. Same file, opposite conventions; my facts B22-B24 and B45
   pin both, but nothing warns a composer.
3. **The 16 callbacks are positional, in an anti-mnemonic order, and the
   requires-clause names some args in the OPPOSITE order from the call
   site.** `calculate_graph_sequenced_components_events` takes
   (wave_exit, wave_entry, scc_found, node_exit, node_entry, ...) -- exits
   before entries. Worse: the kernel calls `node_entry_event(+node, +i)` but
   the requires-clause spells it `(from_scc_index, node_index)`. Typed lambdas
   would compile and silently swap semantics; only generic `auto` lambdas are
   safe. The clause checks arity/noexcept, not meaning.
4. **The early-exit protocol is NOT sticky, and aborts clobber the tail.**
   Every callback's return REPLACES `early_exit`, so a `false` from the
   enclosing event heals an abort and the walk continues at the enclosing
   scope (E07: a per-scene veto still lets both seed units run their
   `scc_exit` and the wave count stays 1). And the final
   `fill(wave_que.subspan(tail, ...))` runs unconditionally: a `wave_entry`
   veto leaves the whole order as `-1` sentinels (E06/E10) -- partial-state
   semantics exist only in the source.
5. **Doc drift:** ALGO.md says the plain events kernel takes "8 callbacks";
   it takes 7 (the header's own dummy-ride passes 7). Also "wave count" means
   different things per face: filmset B has 3 plain shoot days but 5 UNIT
   days -- both correct, nowhere stated.
6. **`is_graph()` lies by design on the family's own outputs.** The waves CSR
   (rows hold GLOBAL scene ids while `node_count` counts days) and the unit
   forest (rows hold member ids >= row count) both answer `is_graph()==false`
   with `invariant()==true` (A13/B13). Legitimate, but a newcomer's first
   sanity check on a returned object would panic.
7. **The degree callbacks are asymmetric.** `edge_found` reports the
   PRE-increment degree, `edge_remove` the POST-decrement value (B43 pins the
   same number 2 arriving through both). Visible only in the kernel bodies.
8. **`calculate_graph_topo_sequenced_components` feeds the unit order into
   `transform_node_only` unchecked.** If the unit order carries `-1` padding
   (a call sheet whose unit graph is itself circular, my D03 shape), the
   transform reads `rows[(uint64_t)-1]` -- UB. I simply did not call it there
   (decoded from source); a guard or a header-side note is missing.
9. Minor: waves are 1-based (0 = blocked/never sequenced) -- consistent with
   the lib's BFS convention, still a trap for a 0-based schedule UI; and
   `node_entry` fires at DEQUEUE time, so an aborted walk's order can contain
   a scene that was dequeued but never exited (E02).

## Build

- `g++ (Debian 14.2.0-19) 14.2.0`, `-std=c++2a -O1 -Wall -Wextra`:
  **zero warnings**, clean exit, ~7.6 s for the standalone TU
  (`/tmp/tu_fs.cpp` = `#include "<abs>/usage_filmset.hpp"` +
  `int main(){return filmset_demo::run_filmset();}`, no `-I` flags).

## Pinned facts

110 numbered checks, every one pinned to a value hand-derived (in the file's
derivation block) before its code ran, and cross-checked against my own plain
FIFO Kahn oracle: A01-A30 (the clean 8-scene script: build, `make_inv` flip,
order `0 1 2 3 5 4 6 7`, 5 waves `{0,1}{2,3}{5,4}{6}{7}`, days
`1 1 2 2 3 3 4 5`, the full 7-cb event log, the ready stream 2,3@day1 /
5,4@day2 / 6@day3 / 7@day4); B01-B48 (the circular script: order
`[0 1 2 3 5 | -1 -1 -1]`, blocked `{4,6,7}`, the TUPLE
`([1 1 2 2 -4 3 -4 5], [-1 -2 -3 -4 -5 -6 -5 -7], [0 1 2 3 5 4 6], 5)` -- the
circular unit gets ONE negated day -4 while Credits still gets day +5 -- the
arena==tuple equality, both map encodings, the topo-ordered call sheet, the
16-cb unit event stream, and the forgotten-scene null path); E01-E10 (the
early-exit heal/clobber contracts); C01-C08 (the QUICKSTART circle);
D01-D08 (the bad call sheet: `-1` tail at unit level, and the true sheet
`[-1 -1 2 1]`); G01-G06 (degenerate shapes + the constexpr echo). Plus 9
compile-time `static_assert`s (the constexpr replay).

**Result: 110/110 PASS, 0 failed, exit code 0.**

## Mutation check (all in `/tmp` copies; no repo file touched)

- **A -- broke my own hand pin** (the filmset A order table): 3 FAIL
  (A06, A20, A24), exit 3. The oracle and the computation stay properly
  separated.
- **B -- dropped the cycle negation in the LIB copy** (`was_self_sequencal ?
  -w : w` -> `w`): caught **at compile time** -- the constexpr replay's
  `static_assert` "circular unit negated day" reduces to `4 == -4` and fails
  the build before a single runtime fact runs. The replay doubles as a
  compile-time regression net.
- **C -- broke the `-1` tail padding in the LIB copy** (fill 0 instead of
  -1): 9 FAIL (B02/B04/B05/B09/B10/E06/C01/C02/D01), exit 9.

## Verdict

Yes, I would schedule a film with it again. Once the two arenas are decoded
(one evening with ALGO.md and the kernel bodies -- the tuple face exists
precisely so you do not have to), every contract held byte-for-byte across 110
pinned facts, the `-1` tail-positional blocked-slot contract is exactly what
the QUICKSTART promises, the tuple wrapper is the face I would hand the next
newcomer first, and the family being `constexpr` gave me a compile-time
schedule check for free. The frictions are documentation-side, not
behavior-side: undocumented arena spans, two map encodings in one file,
positional callbacks whose requires-clause names lie about argument order,
non-sticky early exits, and one unchecked `-1`-into-`transform_node_only` path
a bad call sheet could trip.
