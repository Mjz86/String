# backbone.md — UX report: first-time user of mjz::graph_ns (regional backbone scenario)

**What I built:** `usage_backbone.hpp` (389 lines) — a 9-router regional
backbone (4-router core ring, a redundant parallel link pair into an
aggregation router, a bridge tail ending in a small ring, a degree-1 leaf)
audited for single points of failure with the biconnectivity layer:
`calculate_biconnectivity`, `calculate_bridges`, `calculate_articulation_points`,
plus one `calculate_biconnectivity_events` callback ride. Pinned against
20 hand-derived facts and verified against removal oracles I wrote myself
(cut each of the 11 link instances / remove each of the 9 routers, count
components with my own BFS — no library code in the oracles).
Builds with `g++ -std=c++2a -O0 -Wall -Wextra`, **0 errors / 0 warnings**
(2.7 s compile), runs, **exit 0, 20/20 [PASS]**.

## Timeline (honest accounting)

- **min 0–3** — read `QUICKSTART.md` (genuinely 40 lines, did what it
  promised: preamble, `make_basic_forest`, the callback-noexcept rule, the
  three "honest warnings").
- **min 3–7** — grepped `ALGO.md` for `biconnect` → section
  `### opt/biconnect.hpp` (line 2790). Gave me the face names, the result
  struct fields, the "flat CSR arc id" edge identity, and the fact that a
  bridge flags BOTH arcs. Told me to include `graph/opt/biconnect.hpp`.
- **min 7–16** — read `opt/biconnect.hpp` (357 lines) and the CSR faces in
  `csr.hpp` (`make_basic_forest`, `edge_range`, `is_graph`, `get_edge_from_to`).
  The header was necessary: ALGO.md is a reviewer's catalog, not a call
  reference — no signatures, no namespace.
- **min 16–17** — **first compile attempt failed** (see friction #1);
  one-line fix → **first compiling library call at ~minute 17**.
- **min 17–35** — hand-derived the topology answers in comments, wrote the
  oracles + the 20 pinned facts. The full 389-line program then compiled
  **first try** at the gate and passed **20/20 on the first run**.

## How I found the faces

QUICKSTART → `ALGO.md` grep (`biconnect`) → the section named exactly the
four faces I needed and their result struct. Everything call-ready
(signatures, the `opt_ns` namespace, the single-argument `noexcept`
callbacks, `biconnect_result_t`'s per-ARC flags) came from reading the
header — the requires-clause
`{ on_bridge_edge(+edge_index) } noexcept;` was the exact contract, and it
meant the events ride compiled on the first attempt with zero guessing.

## Friction points (ordered by severity — my friction is data)

1. **The `opt_ns` namespace gap.** Following QUICKSTART's blessed preamble
   (`using namespace mjz; using namespace mjz::graph_ns;`) I compiled a
   2-node probe calling `calculate_bridges`:
   ```
   error: 'calculate_bridges' was not declared in this scope; did you mean
          'mjz::graph_ns::opt_ns::calculate_bridges'?
   ```
   Neither QUICKSTART nor ALGO.md mentions that the whole `opt/` group
   lives in a nested `opt_ns` — only the include path hints at it. GCC's
   "did you mean" fixed it in one line, but a first-timer who skips that
   hint will bounce. **The fix:** `using namespace mjz::graph_ns::opt_ns;`.
2. **The symmetric-input requirement is silent.** `opt/biconnect.hpp`'s
   banner says "the undirected classics over a SYMMETRIC CSR graph", but
   nothing enforces or checks it: `is_graph()` only checks the invariant +
   targets-in-range. Feed it one-directional rows and you get wrong
   answers with no diagnostic. I protected myself with an `edge_range()`
   verbatim-copy check plus the pairing check (22/22 arcs paired) — that
   guard should live in the library.
3. **`is_bridge_edge` is per-ARC despite the name.** Each bridge flags
   BOTH arcs of the edge (my 2 bridges → 4 flagged arcs, list
   `{2, 13, 14, 21}`). Counting "bridge links" therefore needs a dedup
   (or a divide-by-two you must *know* to do). Documented only in a
   comment + one ALGO.md aside ("both arcs of each bridge edge").
4. **Arc-id arithmetic is on you.** The flat CSR arc id is the only edge
   identity — mapping my 11 undirected links onto arc *pairs* (including
   pairing the k-th parallel occurrence with the k-th reverse occurrence
   so the redundant pair is cuttable one instance at a time) was my own
   ~30 lines. The library then agreed arc-for-arc with my oracle, which
   is the strongest part of the experience.
5. **ALGO.md is grep-only.** 4,500 lines of reviewer prose with line
   refs: great for discovering *what exists* and its complexity, useless
   for call-ready signatures. Every call needed a header read.

## What was smooth

- **The graph build was 3 lines:** rows as `vector<vector<uintlen_t>>` +
  `make_basic_forest(rows)` + `is_graph()`. Parallel links and both
  directions just work (rows copied verbatim — pinned by my walk).
- **The callback contract style is excellent.** The requires-clause told
  me the exact arity and the `noexcept` rule; the events ride
  (`on_bridge_edge` / `on_articulation_node`, single `uintlen_t` arg)
  compiled first try. Events fire ascending after the verdicts settle —
  exactly what the header comment promised, and exactly what I observed.
- **Answers are plain vectors / a plain struct.** `is_bridge_edge`,
  `is_articulation`, `bcc_of_edge`, `bcc_count` — no result-class
  gymnastics, no client buffers to pre-size (unlike the search faces).
- **Correctness on the hard case:** the parallel-edge safety (a redundant
  pair is NOT a bridge) and the bridge-twin mirroring (both arcs share a
  bcc id) matched my removal oracle on every one of the 11 links and 9
  routers — 20/20, including `bcc_count == 5` hand-derived.
- QUICKSTART's warnings section saved me twice up front: I named the
  forest before touching `.edge_range()` (the view captures the CSR), and
  my callbacks were `noexcept` from line one.

## Scenario findings (pinned)

- **Bridges (2):** `agg-1--dist-1` (the only path into the tail ring
  {dist-1, leaf-a, leaf-b}) and `core-a--metro-edge` (the degree-1 leaf).
  Arcs `{2, 13, 14, 21}` from all three faces + the events stream.
- **Articulation points (4):** `core-a` (strands the leaf), `core-b`
  (splits ring side from tail side), `agg-1` (strands the whole tail),
  `dist-1` (strands the leaf pair). All three faces + the events stream
  agree with the remove-each-router oracle.
- **biconnected pieces (5):** core ring | redundant pair | bridge | tail
  ring | leaf bridge; both directions of every link share one bcc id.
- The redundant pair behaves exactly as designed: cutting ONE of its two
  instances keeps the network at one component (oracle-verified).

## Verdict

Yes, I'd use it again — for this scenario it's an **8/10**. The
biconnectivity layer itself is accurate on the cases that are easy to get
wrong (parallel edges, bridge twins, articulation via bcc touches), the
callback/requires-clause idiom makes the events API guessable on the
first compile, and results are plain vectors. The deductions are all
curbside: the undocumented `opt_ns` hop from the QUICKSTART preamble, the
silent symmetry requirement, and per-arc bridge flags needing a dedup to
count links. If those three got one sentence each in QUICKSTART, this
would be a 9.
