TASK: mazeguard ( graph family : dijkstra.hpp )

# mazeguard -- a security team's grid-maze escape, solved with the A* family
# of mjz_lib/graph/dijkstra.hpp

An honest first-timer UX report. I had NO session context: my inputs were
QUICKSTART.md, the ALGO.md catalog, and the header sources themselves. Every
expected answer below was hand-derived on paper BEFORE any kernel ran; the
fact run then checked each one at runtime. **42 derived facts, 42 passed,
0 failed -- no expectation turned out wrong.**

## the scenario

A 6x5 grid maze (cell id = row*6+col), 9 walls, a guard trapped at cell 12
(r2c0), the exit door at cell 5 (r0c5), and a HEAVY DOOR at cell 8: any move
whose target is 8 costs 2, all other moves cost 1. The open cells form one
big ring around the map with three spurs (the exit chain and two dead-end
pockets), so the shortest escape (cost 11, unique) goes the long way around
the ring and the tempting top route through the heavy door loses 12 to 11.
The team wants the shortest escape path, cross-checked two ways.

## the library mapping

| need | kernel | header |
|---|---|---|
| the shortest escape path | `calculate_A_start_path(entry, exit, graph, weights, potential)` | dijkstra.hpp:332 |
| independent distance cross-check | `calculate_shortest_positive_path_entry_edge_distance(entry, graph, weights)` | dijkstra.hpp:233 |
| the unreachable sentinel | `distance_inf<version_t{}, dist_t>()` | dijkstra.hpp:34 |
| the CSR itself | `make_basic_forest(vector<vector<uintlen_t>>)` / `traversal_result_t<>` | csr.hpp |

Heuristic: Manhattan distance to the exit, admissible (weights >= 1) and
consistent (adjacent cells differ by 1), which is exactly what the kernel's
Johnson reweighting `w + p(v) - p(u)` wants.

## the discovery path

1. QUICKSTART.md (the promised 40 lines) -- build line, the three-namespace
   preamble, the callback rule, and the honest-warnings list.
2. `grep dijkstra test/ALGO.md` -- the whole catalog section, including the
   verdict line that pre-answers three of my later worries (the `A_start`
   spelling, the `{}` ambiguity, the undocumented N+E layout).
3. `graph/dijkstra.hpp` itself -- all 453 lines; it has **zero comments**,
   so every contract had to be read out of the code.
4. `graph/csr.hpp` -- `make_basic_forest`'s row-copy order (this is what
   makes my hand edge-id table checkable at all), `get_edge_to/from_to`,
   `get_row_of`.

## what was smooth

- The A* answer was EXACTLY my hand path on the first run: the same 11 edge
  ids, the same 12 cells, real weight 11 == plain dijkstra dist[5]. The
  xor-inf calloc arena and the early-exit-at-settle are as clever as ALGO.md
  claims, and it shows: the call is one line, no scratch arrays of my own.
- The all-zero potential run (plain dijkstra in A* clothing) returned the
  byte-identical edge sequence -- a strong check that the reweight adapter
  is the same kernel underneath.
- Weighted edge ids (`edge_id_t.with_weight`) and `get_edge_from_to` made
  the "is the returned path a legal orthogonal walk" fact a 15-line check.
- Zero-warning builds under `-Wall -Wextra -Wshadow -Wuninitialized
  -Wsign-conversion` with **both** gcc 14.2 and clang 19.1 on the FIRST
  full attempt; exit 0; two-run `cmp` byte-identical; gcc output ==
  clang output.

## every wall I hit ( numbered , with exact surprises )

1. **Finding the A* entry point by name.** My first grep was
   `A_star_path` / `AStar` -- zero hits (the grep answered nothing, there
   was no compiler error yet). ALGO.md records it as the author's
   asterisk-free spelling: **`calculate_A_start_path`**. Any grep for "A*"
   in symbol form fails; you must read the prose.
2. **The returned path is a list of EDGE ids, not cells -- undocumented.**
   The return type is `std::vector<uintlen_t>` and the header has no
   comment; only reading dijkstra.hpp:441-449 (`path_vec.push_back(
   edge_index)`) shows the elements are edge indices in entry->exit order.
   A first-timer treating them as cells gets numbers that ALMOST look like
   cells (small uints) -- silent nonsense until checked. I rebuilt the cell
   path with `get_edge_to` and pinned the exact edge-id sequence as a fact.
3. **`entry == exit` and `unreachable` both answer `{}`** (dijkstra.hpp:335
   and :438-439). ALGO.md honestly flags this ("ambiguous"), but the API
   gives you no way to tell "you are already there" from "there is no way
   out" -- I had to pin both behaviors as separate facts and note the
   ambiguity in my fact text (facts E6/E7).
4. **The plain face returns the N+E vector** -- 72 slots for my 30-node /
   42-arc graph, `[0,30)` node distances, `[30,72)` per-edge tentatives.
   This layout is documented NOWHERE at the call site; ALGO.md lists it as
   a weakness of the thin face. I derived `dist[N+e] == dist[from]+w(e)`
   from the events kernel and pinned the two door-arc slots (6 and 9).
5. **Unsigned potential arithmetic.** The reweight is
   `w + p(v) - p(u)` in `uintlen_t` with NO precondition on the potential;
   with an inconsistent heuristic `p(u) - p(v)` can exceed `w` and the
   unsigned subtraction wraps silently (the kernel's non-overflow assert
   would fire only afterwards). Nothing in dijkstra.hpp states the
   admissible/consistent requirement -- I had to prove my Manhattan
   potential satisfies `w + p(v) >= p(u)` by hand before trusting it.
6. **No callback gotcha here** (QUICKSTART's warning doesn't bite on these
   two faces: they wire their own events) -- but the stale/hit
   requires-disjunction (1-arg index OR 3-arg id) I saw in the events
   kernel is genuinely hard to read; the thin faces hide it, thankfully.

## compile + run + determinism

- `g++ -std=c++2a -O2 -Wall -Wextra -Wshadow -Wuninitialized
  -Wsign-conversion /tmp/mazeguard_driver.cpp -o /tmp/mazeguard_g`:
  **zero warnings, zero errors**. Run: exit 0, all 42 facts verified.
- clang 19.1.7, same flags: **zero warnings**, exit 0, 42/42.
- Each binary run twice, `cmp`: **byte-identical** (no randomness, no time,
  no locale). gcc's fact output == clang's fact output byte-for-byte.
- The TUI: 14 frames, every frame EXACTLY 24 lines x 80 visible columns
  (checked programmatically for frames 0..27, including purity and the
  `frame % 14` cycle), all 14 distinct.

## scores ( 1-10 , first-timer 's gut )

- **algorithms: 9** -- both kernels were exactly right on every query I
  threw (42 facts incl. two extra A* runs to different targets), and the
  allocation discipline is genuinely state-of-the-art for a header-only lib.
- **API design: 7** -- the faces are small and compose, but the edge-id
  path return (#2), the `{}` ambiguity (#3) and the undocumented N+E
  layout (#4) are all answer-reading traps.
- **documentation: 6** -- QUICKSTART + ALGO.md pre-answered several traps,
  which is more than most libs do, but dijkstra.hpp itself is
  comment-free and the face-level contracts live only in the source.

## verdict + would I use it again

Yes. This is a fast, correct, allocation-obsessed shortest-path family that
answered every hand-derived question first try, on both compilers, with a
deterministic, byte-stable interface. Before shipping I would write my own
10-line wrapper that (a) converts edge paths to cell paths, (b) disambiguates
`{}` into `already_there` vs `unreachable`, and (c) documents the N+E layout
-- all three are one-afternoon fixes on the library side too, and ALGO.md
already knows about all three. Would use again: yes, with those footnotes.
