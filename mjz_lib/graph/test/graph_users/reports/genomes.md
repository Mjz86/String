# UX report — usage: genomes (`usage_genomes.hpp`)

**Who wrote this:** a competent C++20 developer using `mjz::graph_ns` for the
first time, on the bijective/permutation family only. **Result up front:**

- `g++ -std=c++2a -O2 -Wall -Wextra -Wshadow -Wuninitialized -Wsign-conversion`
  — **zero warnings** (after one real fix, see wall #1); same for clang-19.
- Both binaries exit 0, all **115/115 pinned facts pass**, and two runs of each
  binary are byte-identical (`cmp` clean, both compilers).
- The TUI face: 11 frames, all distinct, every frame exactly 24 lines x 80
  visible columns, cycling is a pure function of the frame (validated by a
  scratch probe in /tmp, run twice, byte-identical).

```
== genomes: the assembly reorder map (graph/bijective.hpp) ==
  [PASS] raw rank sanity: catalog rank of A[0]=chr4 is 3        ... (x18)
  [PASS] D1 argsort: pos_in_b[0] (B position of catalog rank 0) == 3  ... (x10)
  [PASS] D2 reorder map: perm[0] (B home of A contig chr4) == 7  ... (x10)
  [PASS] D3 inverse: inv[0] (A index of B contig chrY) == 7       ... (x9)
  [PASS] D4 round trip: inv[perm[i]] == i                        ... (x9)
  [PASS] D4 round trip: perm[inv[j]] == j                        ... (x9)
  [PASS] D6 gather A through inv / inverse twin / round trip     ... (x27)
  [PASS] D8 in-place cycle chase + the destroyed map copy        ... (x18)
  [PASS] D9 sanity: perm as a functional graph is_graph() / hand bijection check
genomes facts: 115 derived, 115 passed, 0 FAILED
```

## What I built

Two assemblies of 9 contigs (chr1..chrY). B is A after exactly three
documented moves: block swap [1,2]<->[5,6], block swap [0]<->[7], reversal of
the 3-run [3,4,5]. Hand-derived BEFORE any kernel call (banner of the
header): the argsort `pos_in_b=[3,4,2,7,8,5,6,1,0]`, the reorder map
`perm=[7,3,6,5,4,1,2,0,8]`, the inverse `[7,5,6,1,4,3,2,0,8]`, both round
trips at every position, fixed points {4,8}, and the name-level gathers.
The kernel calls and their answers:

| need | API found | where | how |
|---|---|---|---|
| derive the map from raw lists | `optimize_transformer_ordering(sz, key)` (argsort) | bijective.hpp:41 | ALGO.md §bijective.hpp |
| the crosswalk view | `original_order_transform(range)` (an adaptor CLOSURE: pipe `iota` through it) | bijective.hpp:34 | read the source; ALGO.md flags the capture subtlety |
| the inverse | `range_bijective_inv(perm)` | base.hpp:83 (pulled by bijective.hpp) | ALGO.md line 779 |
| gather forward | `make_reorder_bijective_transform_indices(map, it)` | bijective.hpp:57 | ALGO.md |
| gather inverse twin | `make_reorder_inv_bijective_transform_indices(map, it)` | bijective.hpp:73 | ALGO.md |
| in-place pair | `reorder_range_bijective_transform_indices(map, it)` | bijective.hpp:82 | ALGO.md |
| the identity for comparison | `make_index_vector_range(9)` | base.hpp:136 | ALGO.md |
| sanity | `make_basic_forest(rows)` + `is_graph()` | csr.hpp:666/219 | QUICKSTART §1 |

## How I found things (the actual path)

1. **QUICKSTART.md (10 min).** Preamble, the callback rule, the honest
   warnings, "grep ALGO.md". Good and short.
2. **`grep "bijective" ALGO.md` (10 min).** The whole section (line 1073+)
   lists every face with arity, complexity, and — crucially — the
   "weaknesses" lines that pre-warned me about the map-destroying contract
   and the duplicate iterator twin.
3. **Read `graph/bijective.hpp` end-to-end (10 min).** 129 lines, readable;
   `original_order_transform`'s closure nature is only visible here.
4. **Hand derivation on paper (20 min)** — the banner's D1..D9 — then wrote
   the whole program in one pass.
5. Compile → wall #1 → fix → zero warnings, all facts green first try.

## Walls hit (all of them, exact text)

1. **The preamble does not compile out of the box.** Following QUICKSTART's
   "whole preamble" with only `bijective.hpp` + `csr.hpp` included:
   ```
   error: 'opt_ns' is not a namespace-name
     95 | using namespace mjz::graph_ns::opt_ns;
        |                                ^~~~~~~
   ```
   `opt_ns` only exists once some `graph/opt/*.hpp` has been included. Fix:
   include the lightweight `../../opt/base.hpp` (or drop the third line for
   a graph-only project). A first-timer copying the quickstart verbatim hits
   this on their first compile.
2. **`original_order_transform` returns an adaptor closure, not a range.**
   `iota | original_order_transform(p)` works; the return value itself has
   no `begin()`. Nothing in the header says "pipe me" — I only knew because
   ALGO.md flags the capture subtlety and the source shows
   `views::transform(lambda)`. (Avoided as a compile error by reading first;
   still a doc gap.)
3. **No bijection predicate anywhere in the family.** The task asked for
   "any sanity predicate the header exposes (a bijection check)" — the
   honest answer is: there is none. `range_bijective_inv` happily inverts a
   non-bijective map into junk (later writes win), and `is_graph()` only
   checks CSR invariants (I verified it answers true for the permutation
   viewed as a functional graph). I hand-rolled the seen-count check and
   pinned the gap as a fact.
4. **`reorder_range_bijective_transform_indices` destroys its map** (rewrites
   it to the identity). Undocumented in the header's requires/comments — I
   only knew from ALGO.md's weakness line: "**destroys the map** (rewrites to
   identity) — the input-mutation contract is not documented in any requires
   or comment". I copy the map first and pin the destruction afterwards.
5. **The argsort name and its tie behavior.** "optimize_transformer_ordering"
   is just argsort (ALGO.md admits the name is opaque), and it uses
   `std::ranges::sort` — unstable, so ties have unspecified order. Fine for
   my distinct keys; the determinism story for duplicate keys is not stated
   anywhere in the header.

## What was genuinely pleasant

- Every derivation held, first run: the argsort chain
  `b_rank -> pos_in_b -> perm` landed exactly; the inverse, both round trips
  (all 9 positions each way), the three name-level gathers, and the
  cycle-chase twin all matched the paper to the digit.
- The requires-clauses are honest: my `noexcept` lambdas (pre-warned by
  QUICKSTART) were accepted first try, and the concepts (`usable_index_range_c`,
  `random_access_iterator_c`) rejected nothing legitimate.
- True-relative includes are real: the driver compiles with NO `-I` flags from
  `/tmp`, exactly as the QUICKSTART promises.
- `make_reorder_inv_bijective_transform_indices` == gather through
  `range_bijective_inv(map)` — the composition is exactly the twin it claims.

## Scores (1-10) and verdict

- **algorithms: 8/10** — simple, composable, O(n) where they should be; minus
  for the near-duplicate iterator twin and no predicate face.
- **API design: 6/10** — workable but unwieldy names
  (`make_reorder_bijective_transform_indices`), a mutating kernel with a
  silent map contract, a view face that hides its closure nature.
- **documentation: 5/10** — QUICKSTART + ALGO.md carry the load; the shipped
  header has almost no contract comments, and the quickstart's own preamble
  is broken for graph-only users.
- **Would use again: YES** for any permutation/reindexing job — with the
  ALGO.md weaknesses column open on the second monitor.
