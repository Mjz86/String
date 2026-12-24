# UX report — usage: liftcab (`usage_liftcab.hpp`)

**Who wrote this:** a competent C++20 developer using `mjz::graph_ns::opt_ns`
for the first time, on the routing family only. **Result up front:**

- `g++ -std=c++2a -O2 -Wall -Wextra -Wshadow -Wuninitialized -Wsign-conversion`
  — **zero warnings** (after one real fix, see wall #1); same for clang-19.
- Both binaries exit 0, all **44/44 pinned facts pass**, two runs of each
  binary byte-identical (`cmp` clean, both compilers).
- TUI face: 9 frames, all distinct, every frame exactly 24 lines x 80 visible
  columns, pure cycling (validated by the /tmp probe, twice, byte-identical).

```
== liftcab: twin-cab dispatch (graph/opt/route.hpp) ==
  [PASS] D6 route[7] (DN@F4) == 2          ... all 11 stops position-for-position
  [PASS] D7 mint order #0 == block 7 (DN@F4), call-for-call
  [PASS] D7 mint order #1 == block 8 (DOCK), call-for-call
  [PASS] site 0 pred route [0]==0 [1]==1 / site 1 [0]==2 [1]==1
  [PASS] D10 surprise: is_graph() answers FALSE on the well-formed plan
  [PASS] D8 all 6 calls served exactly once; first served == UP@F2 (route 0)
  [PASS] cancelled UP@F8 -> none_v; freight junction (3 preds > arity 2) -> none_v
  [PASS] D9 need[cab A]=[1,1,1] need[cab B]=[0,1,1] bvals rows [1,2] / [2]
liftcab facts: 44 derived, 44 passed, 0 FAILED
```

## The honest contract read (this was the whole game)

The task said: read what route.hpp ACTUALLY computes and design around it.
It is not a scan-order/shortest-path elevator algorithm: the banner says
"supplier-routing fixpoint (tail duplication's mini SSA construction)": two
SOURCE regions supply a value; every block reads it from the source that
dominates it or from a phi BORN at a join; ready = last pending pred
resolved; dead = no preds / dead pred / arity overflow; one-pred or
all-one-route = inherit; else a phi is BORN (site id 2+k) — and the born
sites come out in creation order, "the order the client must mint their
phis". So the elevator story became: two cabs (sources), stops (blocks),
served-before arcs (preds), a born site = a HANDOFF decision the dispatcher
mints, and the kernel's exposed routing order = the mint order. The header
banner is genuinely good — the contract is spelled out; the discovery cost is
only that the file is named "route".

## What I built

9 floors; cab A at F0 heading up, cab B at F8 heading down; 6 pending hall
calls (UP@F2, UP@F7 | DN@F6, DN@F3, DN@F1 | DN@F4 the overlap either cab
could take); 1 cancelled call (UP@F8, dead); 1 freight junction with THREE
preds (the IR's arity bound is 2, so the arity rule must kill it). The
request DAG + dom masks are in the header banner; the hand derivation D1..D10
walks the fixpoint on paper: seed {7}, mint site 0 at DN@F4 (routes {0,1}),
mint site 1 at DOCK (routes {2,1}), freight dies by arity, final route
`[0,1,0,0,1,1,1,2,3,none_v,none_v]`, needs `need[A]=[1,1,1]`,
`need[B]=[0,1,1]`, bvals rows `[1,2]`/`[2]`. APIs used:

| need | API found | where | how |
|---|---|---|---|
| the dispatcher | `calculate_supplier_routes(preds, dead_blocks, dom0, dom1, max_join_arity)` | opt/route.hpp:74 | ALGO.md §opt/route.hpp + the banner |
| the needs closure | `calculate_route_needs(n_sources, n_vals, plan, reads, need&, bvals&)` | opt/route.hpp:186 | same |
| row reads | `plan.site_proutes.get_row_of(k)` / `bvals.get_row_of(k)` (subrange views) | csr.hpp:320 via the plan | QUICKSTART's `.range()` warning + grep |

## How I found things

1. QUICKSTART (5 min): the preamble, opt_ns one-deeper, none_v in
   opt/base.hpp, "grep ALGO.md".
2. `grep "route" ALGO.md` (5 min): section at line 4424 — summary,
   strengths/weaknesses, codegen verdict; it names the two kernels and the
   fixpoint story.
3. Read opt/route.hpp end-to-end (20 min): THE CONTRACT banner is one of the
   best I saw in this lib; the code matched it line for line when I traced
   my scenario by hand.
4. Hand-walked the worklist on paper (20 min) — that is where D1..D10 came
   from, including the FIFO wake-order reading of `dedup_worklist_t`
   (confirmed in use_lists.hpp/base.hpp source: ring + head/tail).
5. Wrote the program; one compile round (wall #1), then all green.

## Walls hit (all of them, exact text)

1. **The CSR row views index with a SIGNED type — `uintlen_t` trips
   -Wsign-conversion.** `plan.site_proutes.get_row_of(k)` returns a
   `std::ranges::subrange` whose `operator[]` takes `range_difference_t`
   (`long int`); indexing with the lib's own `uintlen_t` under the
   lib-recommended flag set gives:
   ```
   warning: conversion to 'std::ranges::range_difference_t<std::ranges::subrange<
   __gnu_cxx::__normal_iterator<const long unsigned int*, std::vector<long
   unsigned int> >, ..., std::ranges::subrange_kind::sized> >' {aka 'long int'}
   from 'mjz::uintlen_t' {aka 'long unsigned int'} may change the sign of the
   result [-Wsign-conversion]
   ```
   at `row[e] == lb::k_proutes[...]`. Fix: explicit `std::ptrdiff_t(e)` casts.
   The lib's own row shape fights the lib's own warning set.
2. **`is_graph()` answers FALSE on the kernel's own output.** The born
   sites' pred-route rows and `bvals` ride the CSR shape
   (`traversal_result_t`) but hold ROUTE ids (2+site) / VALUE ids — not node
   ids. Site row 1 holds the id `2 >= node_count 2`, so the CSR family's
   sanity predicate rejects the perfectly well-formed plan (same for
   bvals, id 2 >= 2 rows). I derived this from the header and pinned BOTH
   answers as facts rather than treating them as failures — but a first
   timer who reaches for `is_graph()` as a self-check on the plan will think
   their run is broken.
3. **The family name is a discovery tax.** "route.hpp" + task language
   ("elevator routing order") collides with what it computes (SSA-style
   supplier routing). ALGO.md's summary and the banner tell the truth, but
   the load-bearing discovery is realizing "routing order" here = the born
   site mint order (`site_block`), not any traversal of floors.
4. **Determinism required reading two more headers.** My mint-order
   derivation ([DN@F4, then DOCK]) hinges on the worklist being FIFO with an
   ascending transpose wake row. The banner says "the resolution order is
   the new determinism story" (ALGO.md repeats it) but the FIFO property
   itself lives in `basic_dedup_worklist_t` (base.hpp) and the row-order
   property in the `make_basic_inv_forest_callbacked` notes. I had to read
   both to trust the order — and to the lib's credit, the source matched
   the derivation exactly.
5. **`reads` is duck-typed with zero contract in the requires** — any range
   of `{first, second}` pairs; the banner explains it well, but nothing
   type-checks the pair shape (my `vector<pair<uintlen_t,uintlen_t>>` was a
   guess that happened to be the intended one).

## What was genuinely pleasant

- The fixpoint did EXACTLY what the banner said, on the first run: every one
  of the 11 route entries, both mint sites, their pred routes, the
  cancelled-call `none_v`, and the freight junction's arity death matched my
  paper walk with zero surprises in the answer itself.
- `calculate_route_needs`'s first-appearance merge order is real: bvals row
  `[1,2]` vs `[2]` matched my DFS trace exactly, including the "LAST pred's
  closure processed first" subtlety.
- Inputs are refreshingly simple: raw `vector<vector<uintlen_t>>` pred rows
  + three plain masks + one arity number. No callbacks at all in this
  family — a nice change from the rest of the lib.
- `none_v` (opt/base.hpp:43) is exactly where QUICKSTART said, and the
  cancelled/arity-dead stops both answer it cleanly.

## Scores (1-10) and verdict

- **algorithms: 8/10** — an elegant, arity-generic, genuinely deterministic
  fixpoint + a correct needs closure; minus for no memoization across reads
  (ALGO.md's own weakness, irrelevant at this size).
- **API design: 6/10** — simple callables-in, plan-out (good), but the
  route/value ids riding a CSR shape make `is_graph()` a trap and the
  duck-typed `reads` is unguarded.
- **documentation: 6/10** — the in-header contract banner is excellent and
  honest; ALGO.md's section matches; the determinism story still forces
  source reads of the worklist to actually trust it.
- **Would use again: YES, with the banner read first** — the answers are
  trustworthy and the contracts are honest; the cost is that "route" is not
  routing, and the output shape borrows a CSR it must not be checked with.
