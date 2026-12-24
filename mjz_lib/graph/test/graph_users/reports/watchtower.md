TASK ID: watchtower (the graph-family round, search.hpp seat)

# First-time-user report: a ridge watchtower BFS-sightline + DFS-patrol survey over graph/search.hpp

## The task I was given

Act as a first-time user of this header-only C++20 graph library with no
prior context. Build "watchtower": a 10-tower ridge relay network (with one
deliberate duplicate relay, one self-loop relay, one unreachable fog
outpost), hand-derive on paper the BFS levels (1-based) and the DFS interval
brackets + parents from the dispatch tower BEFORE calling any kernel, pin
every derived fact against the kernels' answers at runtime, exit 0 iff all
pins pass — and also render the scenario as a deterministic 24x80 TUI
animation. Two files only: `usage_watchtower.hpp` + this report.

## What I read, in order

1. `graph/test/QUICKSTART.md` (the 40-line intro) — the preamble, the CSR
   build (`make_basic_forest`), the callback rule (noexcept lambdas, exact
   arity from the requires-clause, `dummy_lambda_t` as the no-op), and the
   honest-warnings list (BFS levels 1-based, lazy views capture the forest,
   `zero_init`/`uninit` storage is client-provided).
2. `graph/test/ALGO.md` — grepped `### search.hpp`. The catalog entry gave me
   the three kernel names (`calculate_breadth_first_levels_and_parent`,
   `calculate_breadth_first_levels_no_parent`,
   `calculate_depth_first_intervals`), the event arities, the 1-based level
   quirk, the `~--end` cursor trick, the edge-classification rules, and the
   warning that "the ~--end / sign-of-end overloading is nowhere explained".
3. `graph/search.hpp` (569 lines) — the real contract. The requires-clauses
   state the exact callback arities; the successor-order convention had to be
   DERIVED from the cursor arithmetic (`next = ~--end[node]`, end starts at
   0, so the first pop is slot 0: rows are descended in ascending slot order).
4. `graph/base.hpp` + `graph/csr.hpp` — only for `is_superset_interval_of_fn`,
   `dummy_lambda_t`, `make_basic_forest`, `edge_id_t{index, from, to}`.

## Walls I hit (exact error text)

1. **The "whole preamble" does not compile for a search-only user.**
   QUICKSTART says the preamble is three using-directives; the third is
   `using namespace mjz::graph_ns::opt_ns;`. With only search.hpp included:
   ```
   error: 'opt_ns' is not a namespace-name
     4 | using namespace mjz::graph_ns::opt_ns; // does this compile without an opt include?
   ```
   No opt header rides search.hpp's include graph, so the namespace is not
   declared. I dropped the third line for this seat (and noted it in the
   header). QUICKSTART does say the opt family "lives one namespace deeper"
   but presents all three lines as THE preamble, unconditionally.
2. **`none_v` is not reachable from the search family.** QUICKSTART says
   `none_v` "lives in graph/opt/base.hpp — spell it or take the third line
   above". My first scratch TU used `none_v` with only search.hpp included:
   ```
   /tmp/scratch_wt.cpp:25:62: error: 'none_v' was not declared in this scope
      25 |   std::vector<uintlen_t> level(n, 0), order(n, 0), parent(n, none_v);
   ```
   The search kernels themselves spell the root sentinel as `uintlen_t(-1)`,
   so I used that (and pinned that my prefill of the unvisited slot survives
   the kernels untouched — it does).
3. **Same-named events, different arity across twins.** The `entry` callback
   is `(parent, node, level)` on the parent-tracking BFS but `(node, level)`
   on the no-parent twin. Not a wall I hit at compile time (I read the
   requires-clauses first), but a genuine API surprise: the two "BFS kernels"
   are near-verbatim duplicated bodies (ALGO.md's own "weakness" note) with
   drifting callback faces.
4. **The DFS end-array double life.** `zero_init_interval_end` is both the
   output (positive exit time, after the walk) and the descent cursor
   (negative while exploring). The name `zero_init_` is the ONLY contract: a
   client that pre-fills it non-zero corrupts the walk. I zero-initialised as
   told and everything worked, but I had to read the source to understand
   WHY the array must be zeroed, and why a self-loop answers "back edge"
   (`~end[u] < size` while u is on the stack).
5. **`is_superset_interval_of_fn` must be given the version explicitly**
   (`is_superset_interval_of_fn<version_t{}>(b, e)`). ALGO.md warns "the
   version rides only the concept, it does not deduce" — it does not compile
   bare. Spelled out, it worked first try, and it cross-checked my
   bracket-nesting derivation (parent intervals contain children; T3's
   [15,16] is a sibling of T2's [3,14], not nested in it).

## What went smoothly

- `make_basic_forest(vector<vector<uintlen_t>>)` kept the duplicate arc AND
  the self-loop verbatim; `edge_count()` == 16 with no dedup, and every
  callback reports the flat CSR slot id, so the duplicate 1->3 answers two
  distinct ids (3 tree, 4 forward) — exactly what the "commit face" promised.
- The requires-clauses are the best contract documentation in the family:
  arity + noexcept in one readable line, per kernel.
- The fog outpost behaved exactly as documented: level 0, no bracket, parent
  slot untouched.
- Callback-driven kernels were genuinely pleasant with lambdas: reserve()
  before the call + noexcept lambdas captured my log vectors cleanly.

## Scores

- algorithms: 9/10 — textbook BFS/DFS with the elegant cursor trick; full
  4-class edge classification without recursion; the only deduction is the
  duplicated BFS pair.
- API design: 7/10 — the zero_init/uninit naming discipline is learnable and
  honest, but the sentinel split (`uintlen_t(-1)` in search vs `none_v` in
  opt), the preamble that needs an include the docs don't tie to it, and the
  dual-purpose end array cost me real time.
- documentation: 8/10 — ALGO.md's per-kernel entries are exceptional
  (complexities, contracts, quirks, weaknesses); QUICKSTART is honest; but
  the ~--end cursor and the successor-order convention are only in source.

## Verdict

Would use again: YES. The search family did exactly what its catalog
promised, the hand derivations matched the kernels 167/167 on the first
run, and the frictions were all discoverable in minutes, not hours. The
callback+requires-clause style is the kind of API I want more of.

## Facts ledger

167 facts derived before any kernel call; 167 passed; 0 failed; exit 0 under
gcc-14.2 and clang-19.1.7, both with `-Wall -Wextra -Wshadow -Wuninitialized
-Wsign-conversion` and zero warnings. TUI: 12 distinct frames, 24 lines x 80
visible columns, pure in `frame`, PASS badge on frame 11.
