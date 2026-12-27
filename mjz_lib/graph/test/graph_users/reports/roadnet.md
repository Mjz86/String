# UX report — delivery road-network router (`usage_roadnet.hpp`)

First-time user of `mjz::graph_ns`. Task: a 9-intersection one-way city
(depot, airport, docks, mall, stadium, uni, railhub, oldtown, landfill),
13 roads with positive integer minute weights. From the depot: fastest time
to the airport, the fastest node route, the farthest reachable intersection,
an unreachable-intersection fact. Hand-derived every answer on paper first,
then wrote my own Bellman-Ford oracle over the raw road list and a
consistency-checked A* run into the program. Build:
`g++ 14.2 -std=c++2a -O0 -Wall -Wextra`, TU = the header + `main`.
Final state: **compiles with zero warnings, runs, exit 0, 14/14 pins PASS**,
first compile of the full program (~300 lines) needed **zero iterations**.
Compile time 2.5 s at -O0. A mutation check (broke the expected airport
time in a /tmp copy of the header) produced 5 FAILs and exit 1 — the pins
are not vacuous.

## How I found the faces (what I actually read, in order)

1. `QUICKSTART.md` first, as instructed — this was genuinely the right entry:
   the two `using` lines, `make_basic_forest(vector-of-vectors)`, `make_inv`,
   `is_graph`, the callback rule (noexcept, `dummy_lambda_t`), and the
   lazy-view rule (name the forest) are all there. 5 minutes and I could
   build and flip a CSR.
2. Grepped `ALGO.md` for the dijkstra section (`### dijkstra.hpp`, line 2726):
   8 catalog entries. This told me the family shape (events kernel + thin
   faces), the N+E distance layout, "parent = FROM node, not the edge id",
   and the honest A* caveats.
3. The catalog alone was **not** enough to write the calls. Parameter ORDER
   (entry, graph, weights), the exact return of each face, and which face
   returns parents vs distances had to be read from `graph/dijkstra.hpp`
   itself (~450 lines, half license) plus targeted reads of `csr.hpp`
   (`edge_id_t`, `get_edge_of`, `get_edge_from_to`, `make_inv`).
4. Peeked at one in-tree usage (`test/graph_fuzz/dijkstra/s12e_...hpp`) to
   confirm idiomatic call syntax (they pass explicit `version_v`; I relied on
   deduction from the graph argument and it worked everywhere).

## The scenario → library mapping

| roadnet concept | library call |
| --- | --- |
| city (one-way roads) | `make_basic_forest(rows)`, weights flattened per-edge in CSR order |
| fastest time to airport | `calculate_shortest_positive_path_distanced` → distance vector, `[0,N)` slot |
| fastest route | same call → `parents` array (parent = from-node), walked back by me |
| farthest intersection | argmax over the `[0,N)` distance slots |
| unreachable landfill | distance stays at `distance_inf<>`, parent = `uintlen_t(-1)`, and `city.make_inv()` row is empty |
| A* | `calculate_A_start_path(depot, airport, city, w, h)` with hand-made consistent `h` |
| "stop when the airport is done" | the events kernel, `node_entry_event` returns true at the airport |

## What was smooth

- `make_basic_forest(vector<vector<uintlen_t>>)` → CSR in one line; `is_graph()`
  and `make_inv()` are one call each. The transpose instantly answered the
  structural "nothing routes into the landfill" fact.
- `auto [parents, dists] = calculate_shortest_positive_path_distanced(...)` —
  `mjz::tuple_t` has the std tuple protocol, so structured bindings just work.
  I did not have to learn `pair_t`/`tuple_t` details.
- I never wrote a `version_t` anywhere except `distance_inf` — every face
  deduces it from the graph argument. The version machinery never got in my way.
- **All 14 pins matched my hand derivation on the first run**, including the
  subtle ones: the N+E settling-edge slot (index 9+8 holds 7), the
  deterministic parent chain (I designed the city so every final distance has
  exactly one last improver, avoiding tie ambiguity), and the early-exit
  events run (airport settles at 7, railhub never settles).
- The early-exit surface is genuinely good: one bool returned from
  `node_entry_event` = "the route is done, cancel the walk". That is exactly
  the API a delivery planner wants, and it matches the catalog's claim
  ("any callback returning true = early exit").
- `ALGO.md` is honest in the places that mattered to me: it admits the
  edge-section layout is undocumented at the thin face, that the A* face
  returns `{}` for both entry==exit and unreachable, and that parents are
  from-nodes not edge-ids. Every admission matched the code.

## Friction (chronological, honest)

1. **Face-name disambiguation is a reading comprehension test.** Three
   near-identical 40+-character names: `..._path` (parents only — it computes
   distances and *discards them*), `..._entry_edge_distance` (distances only),
   `..._distanced` (both, as a tuple). A newcomer grabs
   `calculate_shortest_positive_path` first (shortest name!) and gets a parent
   array when they wanted times. The names carry no signal of which returns
   what; I needed three ALGO.md entries + the header bodies.
2. **Per-edge weights keyed by CSR flat edge id — the real silent-wrong-answer
   hazard.** No builder takes (from, to, weight) triples. My weights live on
   *roads*; the library wants them indexed by the CSR flattening order
   (node-major, then row order). If your road list is not already grouped by
   source node, a straight copy of your weight array silently pairs weights
   with the wrong edges. I dodged it by construction (flattening in the same
   nested loop pattern `make_basic_forest` uses), but nothing validates
   alignment — no size check, no assertion, nothing. For a routing user this
   is the #1 trap.
3. **`distance_inf` template argument order.** Signature is
   `distance_inf<version_t version_v, class dist_t>` — version FIRST. The
   natural `distance_inf<uint32_t>()` puts `uint32_t` into the version slot
   and explodes. You must write `distance_inf<version_t{}, uint32_t>()`.
   (Only place I had to spell a version.)
4. **A* is spelled `calculate_A_start_path`.** Grepping for `A*`, `astar`,
   `A_star` finds nothing. I found the face only because I read the whole
   dijkstra section of ALGO.md, which documents the "asterisk-free spelling"
   honestly. Without that serendipity the grep-first user assumes there is
   no A*.
5. **`dummy_lambda_t` is not the no-op for these events.** Dijkstra's event
   slots are bool-returning predicates; the void `dummy_lambda_t` fails the
   requires-clause. QUICKSTART does state this ("the BOOL-returning
   predicates ... are a different kind"), so it is documented — but a skimmer
   hits a wall of concept errors. The working no-op is
   `[](auto&&...) noexcept { return false; }`.
6. **No face returns a node path directly.** The parents face gives
   from-nodes; the A* face gives edge ids. Both times I reconstructed the
   node sequence myself (trivial, but "give me the route" is always two
   steps). Minor.
7. No name/label support anywhere — I kept my own `names[]` table
   (expected for a CSR library, but worth stating: every output is indices).

None of these cost me a compile iteration (I read before writing), but items
1–4 each cost 5–15 minutes of reading, and item 2 would have cost a wrong
answer, not an error message, if I had been careless.

## Verdict

Yes — for one-source Dijkstra/A* over a CSR I control I would use it again:
the numbers were right against my hand derivation and my own Bellman-Ford,
the parent chain was deterministic, the early-exit surface is a real
feature, and the whole thing compiles clean in 2.5 s. The recurring tax is
discipline rather than difficulty: per-edge weight alignment (silent
mispairing), a 40-character face-name vocabulary you learn by reading three
catalog entries, and a couple of grep-hostile spellings (`A_start`,
`distanced` vs `entry_edge_distance`). I would want a small "weights are
per-edge, flattened in CSR order — align them yourself" warning at the
first face that takes a weight vector, and ideally a builder that accepts
(from,to,weight) triples for route-planning users. Everything else the
docs promised, the code did.
