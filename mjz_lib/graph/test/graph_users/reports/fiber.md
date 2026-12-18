# UX report — usage: fiber (`usage_fiber.hpp`)

**Who wrote this:** a competent C++20 developer using `mjz::graph_ns` for the
first time, on the MST family only. **Result up front:** the finished program
(`run_fiber()`) compiled on the **first attempt** —
`g++ -std=c++2a -O0 -Wall -Wextra -I <repo>/mjz_lib`, zero errors, **zero
warnings** — and passed all 28 pinned facts, exit 0:

```
== fiber: the 7-neighborhood minimum-cost layout (mjz::graph_ns opt/mst.hpp) ==

  [PASS] built CSR: 7 nodes, 22 arcs (11 links x both directions), is_graph() holds
  [PASS] the input is honestly undirected: every link = exactly 2 mirror arcs (u->v and v->u) with the same cost
  [PASS] kruskal face total == 35 (the hand-derived cost)
  [PASS] prim face total == 35
  [PASS] boruvka face total == 35
  [PASS] all three engines agree on the total
  [PASS] kruskal/prim/boruvka: the chosen links connect all 7 neighborhoods (no leftover component)   [x3]
  [PASS] kruskal/prim/boruvka: edge count == n - components (6 == 7 - 1)                                [x3]
  [PASS] kruskal/prim/boruvka: riding the picks -- streamed on_edge_picked weights sum to the total     [x3]
  [PASS] kruskal/prim/boruvka: the streamed picks are exactly the result's edge list                   [x3]
  [PASS] kruskal/prim/boruvka: every streamed pick carries the truthful (from, to, weight) triple       [x3]
  [PASS] kruskal/prim/boruvka: the parallel pair resolves -- cheap Birch-Dell (4) chosen, (9) untouched  [x3]
  [PASS] all three pick the same link set == hand-derived {Alder-Cedar, Birch-Cedar, Birch-Dell(cheap), Cedar-Fir, Elm-Fir, Elm-Grove}
  [PASS] brute-force oracle: best total over all 2^11 link subsets (spanning trees only) == 35
  [PASS] my own Prim (seeded at Grove, ties by highest node id) also totals 35 -- the total is tie-break invariant
  [PASS] the range faces (kruskal/prim/boruvka over a plain weight vector) also total 35

fiber self-checks: 28/28 passed
```

## What I built

7 neighborhoods, 11 candidate fiber links (positive integer costs), one
PARALLEL pair (Birch–Dell twice: cost 4 and cost 9). The task: minimum-cost
connected layout = minimum spanning forest, from all three engines, verified
against two oracles I wrote myself. The hand derivation (done on paper first,
in the file header) pins the answer at **35** via links
{Alder-Cedar 5, Birch-Cedar 6, Birch-Dell 4, Cedar-Fir 7, Elm-Fir 3, Elm-Grove 10},
6 edges = 7 nodes − 1 component, and a swap argument (the only same-weight
swap disconnects the graph) shows the tree is unique — so all engines must pick
the same link set. APIs actually used:

| need | API found | how |
|---|---|---|
| build the CSR | `make_basic_forest<ver>(rows)` → `traversal_result_t<ver>` (csr.hpp:612) | QUICKSTART's own example |
| MSF × 3, with picks | `calculate_minimum_spanning_forest_{kruskal,prim,boruvka}_events(graph, weight_of_edge, on_edge_picked)` (mst.hpp:72/130/212) | grepped `### opt/mst.hpp` in ALGO.md, then read mst.hpp end-to-end |
| MSF × 3, plain | `calculate_minimum_spanning_forest_{kruskal,prim,boruvka}(graph, weights)` (mst.hpp:303/319/335) | same file |
| the callback shapes | `edge_id_t<ver>{index,from,to}` (csr.hpp:36), `weighted_edge_id_t<ver,T>` + `.with_weight` (csr.hpp:70) | grepped `edge_id_t` — it is NOT in `graph/opt/edge.hpp` |
| sanity | `is_graph()` (csr.hpp:219) | QUICKSTART's §1 |

## How I found things (actual path, with honest timings)

1. **QUICKSTART.md first (5 min).** Short, real. Gave me the include style,
   `make_basic_forest`, the two "honest warnings" (`.range()` views capture
   the forest — name it first; callbacks are `noexcept`), and the pointer
   "the full catalog is `test/ALGO.md` — grep it".
2. **`grep "### opt/mst.hpp" ALGO.md` (10 min).** Line 3223. The section
   lists all six faces, and the banner line gave me the one contract I could
   not have guessed: *"THE WEIGHTED FACES: every lookup is
   `weight_of_edge(edge_id)` … every pick streams as
   `on_edge_picked(weighted_edge_id)`"*. That told me events/streaming
   existed — exactly what the "ride them" ask wanted.
3. **Read `graph/opt/mst.hpp` end-to-end (20 min).** 350 lines, readable.
   The doc banner answers disconnectedness (forest per component), self
   loops (skipped), parallel edges ("legal … the cheapest wins"), and that
   `weight_t` must be unsigned with a fitting total.
4. **Targeted csr.hpp reading (15 min).** `edge_id_t` /
   `weighted_edge_id_t` fields (`.index/.from/.to/.weight`), that
   `make_basic_forest` copies rows VERBATIM (so my parallel twins survive),
   and `is_graph()` vs `is_canon_graph()`.
5. **Hand-derivation on paper (15 min)**, then wrote the whole program in one
   pass (~45 min) — including the 2^11 brute-force subset oracle and my own
   reversed-tie-break Prim — and compiled it. Clean first try.

**Time-to-first-compiling-line:** ~50 minutes from a cold start would have
been the earliest moment I could have written a *minimal* compiling MST call
(read QUICKSTART → ALGO.md section → mst.hpp → the edge-id grep). In practice
my first actual compile was the complete program at ~95 minutes, and it
compiled warning-free on the first shot — the requires-clauses caught nothing
because I had read them first, which is the one luxury a first-timer gets to
keep here.

## Friction (all of it, honestly)

1. **The namespace wall.** The MST faces live in `mjz::graph_ns::opt_ns`,
   not `mjz::graph_ns`. QUICKSTART's recommended preamble
   (`using namespace mjz; using namespace mjz::graph_ns;`) does **not** make
   them visible. I had read mst.hpp's namespace line before writing code, so
   I dodged it — but I probed the trap afterwards to quote it exactly:
   `error: 'calculate_minimum_spanning_forest_kruskal_events' was not
   declared in this scope; did you mean
   'mjz::graph_ns::opt_ns::calculate_minimum_spanning_forest_kruskal_events'?`
   ALGO.md's mst entry never mentions `opt_ns` either.
2. **The edge-id family is not where its name points.** `graph/opt/edge.hpp`
   sounds like the edge-id header and is something else entirely (abstract-
   interpretation edge states). The ids live in `graph/csr.hpp`. My grep hit
   `edge_id_t` in another user's file first — a cold user following file
   names would waste a read.
3. **The undirected convention is documented in the wrong place.** Nowhere in
   mst.hpp's banner does it say "put every link in BOTH rows". I learned it
   from ALGO.md's `verified:` line ("the undirected input contract (pair
   weights)") and, decisively, from the s51 fuzz test's comment: *"the
   SYMMETRIC weights: one weight per undirected pair, on BOTH of its arcs
   (the family's convention …)"* — i.e. a comment inside the library's own
   test, not in the shipped header or the manual's contract section.
4. **The parallel-pair weight trap.** s51's pattern — assign arc weights
   through a map keyed by the sorted node pair — silently gives BOTH twins
   of my parallel pair the SAME weight (second insert overwrites; their
   generator never creates genuine parallel pairs, only junk duplicates, so
   the pattern is never exercised). With twins of different costs I had to
   build the flat weight table myself, in row-major order, mirroring the
   CSR flattening. No example in the tree shows this.
5. **`is_canon_graph()` rejects parallel arcs.** My input (row 1 contains
   target 3 twice) passes `is_graph()` but fails `is_canon_graph()` (it
   demands sorted-UNIQUE rows). I verified this in isolation:
   `is_graph()=1 is_canon_graph()=0 nodes=7 arcs=22`. A first-timer who
   reaches for the more official-sounding "canon" check will conclude their
   perfectly good input is malformed. Nothing warns you which to use.
6. **Undocumented "rows are id-ascending" assumption.** ALGO.md's prim
   weakness admits the seed scan's tie-break is "equivalent only because
   rows are id-ascending". The API does not require sorted rows; I chose to
   stable-sort each row (keeping the twins in link order) to stay inside the
   documented determinism story. A contract that only lives in a
   weakness note.
7. **`edge_id_t<>` has no default version** — my probe's first-timer guess
   `[](edge_id_t<> e)` dies with `error: wrong number of template arguments
   (0, should be 1)`. You must carry a named `version_t` (QUICKSTART does
   say "create a named variable first" for versions, to be fair).
8. **The `+arg` prvalue idiom** (`{ weight_of_edge(+edge_id) } noexcept;`)
   in every requires-clause — decode it once and the contracts read fine,
   but the first read costs you a pause.

## What was genuinely pleasant

- **The three engines just agree.** 35 / 35 / 35, same link set, same 6 arcs
  per link, first run. The banner's promise that "the WEIGHT of the answer is
  the unique minimum" held exactly — my brute-force subset oracle (2^11
  masks) and my own Prim (seeded at the last node, ties by HIGHEST node id,
  links scanned in reverse) both landed on 35, and the plain range faces
  (weights as a plain `std::vector<uint32_t>`) too.
- **The streaming picks are first-class.** `on_edge_picked` receives the full
  `(index, from, to, weight)` triple with the weight riding the id — I summed
  the streamed weights per engine and they matched `result.total` exactly,
  and every streamed triple was truthful against the CSR and my weight
  table. Riding the events for the total is not just possible, it is the
  pleasant spelling.
- **Parallel links "just work"** — the doc banner explicitly says "parallel
  edges are legal (each is its own candidate, the cheapest wins)" for prim,
  and the (weight, id) sort subsumes it for kruskal/boruvka. The cheap twin
  won in all three engines; the expensive twin was never touched; no engine
  double-picked a direction or formed a twin-cycle.
- **The requires-clauses are honest contracts.** I wrote three callbacks
  (weight lookup, pick stream) with exact types read off the clause, and the
  whole file compiled clean on the first attempt. The `noexcept` requirement
  was pre-announced by QUICKSTART, which saved me the one wall every
  newcomer hits.
- **`make_basic_forest` copying rows verbatim was exactly right for me** —
  my parallel twins survived untouched, and `is_graph()` was a one-call
  sanity check.
- **Verifiability:** I mutation-tested my own program (in /tmp, not the
  tree): a wrong hand-total made 6 facts FAIL; swapping the twins' costs
  made exactly the 3 parallel-pair facts + the link-set fact FAIL (totals
  still 35 — correct, a different twin gives the same total). The pinned
  facts are live, not vacuous.

## Verdict

For the MST slice the answer is **yes, I would use this library again** —
three agreeing engines with documented determinism stories, a streaming pick
face that is genuinely nicer than post-hoc inspection, and callback contracts
strong enough that a careful first use compiled clean in one shot. The cost
is discovery, not correctness: the faces hide one namespace deeper than the
quickstart promises, the undirected convention and the "rows ascending"
assumption live in a fuzz test's comments rather than the header, the natural
pair-keyed weight pattern is a trap for parallel links, and `is_canon_graph()`
falsely rejects legitimate parallel arcs. I'd budget about an hour to learn
the next opt/ family the same way — read ALGO.md's section, read the header,
write to the requires-clauses — and I'd trust the answers that come out.
