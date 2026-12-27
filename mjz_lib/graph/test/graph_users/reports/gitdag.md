# UX report — mini git commit-DAG analyzer (`usage_gitdag.hpp`)

First-time user of `mjz::graph_ns`. Task: 12 commits (main line c0..c4, branch
c5,c6 off c2, merge c7 with parents (c4,c6), c8,c9 after it, orphan line
c10→c11). Program answers ancestry, merge-base, generation numbers (longest
path from any root), first-parent history of c9, prints a report and
self-verifies every pinned fact. Build: `g++ 14.2, -std=c++2a -O0`, TU =
my header + `main`. Final state: **compiles, runs, exit 0, every pin ok**
(plus a 144-pair cross-check of the reachability face against BFS: 0
mismatches). Compile time ~3.0 s at -O0 (~2.3 s syntax-only) despite
`reach.hpp` pulling in the entire family via `algo.hpp`.

## How I found each API (what I actually read / grepped)

1. `LS` of `graph/` (49 root headers + `opt/`) — file names alone map well to
   tasks (`csr.hpp`, `search.hpp`, `reach.hpp`, `toposort.hpp`, `scc.hpp`,
   `dom.hpp`). Chose my four and read them.
2. `ALGO.md` (169 KB) is a *function catalog*, not a manual. First grep:
   `ancestor|merge.base|generation|longest path` → **one hit total**. Git
   vocabulary does not exist in this lib; I had to translate the problem into
   graph terms myself: ancestry→reachability, merge-base→deepest common
   ancestor, generation→longest path from a source = Kahn wave − 1.
3. Read `base.hpp`, `search.hpp`, `toposort.hpp`, `algo.hpp`, `reach.hpp`
   fully; `csr.hpp` by grep (`struct |MJZ_CX_FN auto |using |make_`) then
   targeted reads (`make_basic_forest`, `make_inv`, `make_forest_given_parents*`).
   Peeked at `versions.hpp` (what is `version_t{}` as an NTTP?),
   `releasers.hpp` (`uintlen_t`, `may_bool_t`), `tuple.hpp` (`pair_t`),
   `asserts.hpp` (does `asserts` abort in release? — only in debug).
4. `ALGO.md` entries that mattered: `calculate_breadth_first_levels_and_parent`
   ("levels start at 1, 0 = unvisited — client-facing quirk, undocumented" in
   the header, at least stated here), `calculate_depth_first_intervals`,
   the Kahn events kernel, `make_forest_given_parents_includes` ("junk parent
   (>= n) is an OOB write" — this warning saved me), and the whole
   `reachability_checker_t` section including `can_reach(u,v)` semantics.

## What I used and why (the mapping git → lib)

| git concept | library call |
| --- | --- |
| commit graph (edges parent→child) | `make_basic_forest(child_rows)` from `std::array<std::vector<uintlen_t>,12>` |
| `git merge-base --is-ancestor X Y` | `reachability_checker_t<>::can_reach(X, Y)` (`reach.hpp`) |
| ancestor sets | `calculate_breadth_first_levels_and_parent` on `dag.make_inv()` — `level[i] != 0` is the visited mask |
| merge-base | intersect the two ancestor masks, keep max-Kahn-wave node |
| generation numbers | `calculate_acyclic_graph_sequenced_components(dag)`, `gen[i] = waves[i] - 1` |
| first-parent history | `make_forest_given_parents_includes(fp, pred)` → `calculate_depth_first_intervals` → walk `dfs_parent` up from c9 |

## Friction (chronological, honest)

1. **Namespace split trips you on line 1.** `namespace g = mjz::graph_ns;`
   then `g::uintlen_t` / `g::version_t` → compile errors: scalars live in the
   *parent* `mjz` ns (`mjz::uintlen_t`, `mjz::version_t{}`). Same for
   `traversal_result_t<>` — **no default** for `version_v`, so `<>` is
   illegal; you either spell `traversal_result_t<mjz::version_t{}>` or use
   `auto`. Three error classes in my first compile. (Mitigation: all the
   `calculate_*` kernels *deduce* `version_v` from the CSR argument, so after
   the constructors I stopped writing angle brackets.)
2. **The natural API for a parents array is a trap.** A git user reaches for
   `make_forest_given_parents(parents)`. With root parents encoded as
   `uintlen_t(-1)` that is an **out-of-bounds write** (`nodes_index[parent]++`
   with parent = −1). You must know to use the predicate variant
   `make_forest_given_parents_includes` (typo in the name) and filter
   `p != none` yourself. The header says nothing; only `ALGO.md` warns. Also
   the only `none_v` constant lives in `opt/base.hpp` — not reachable from
   the root headers, so I defined my own sentinel.
3. **Off-by-one semantics are implicit.** Kahn waves are 1-based (0 = sentinel
   for "unsequenced"), BFS levels are 1-based (0 = unvisited). Generation =
   wave − 1. Neither header states this; `ALGO.md` mentions the BFS quirk as
   an "undocumented client-facing quirk". For a git tool this is exactly the
   kind of silent off-by-one that produces wrong-but-plausible output.
4. **Return layouts require trust or source reading.** `calculate_acyclic_
   graph_sequenced_components` returns a 2n vector: `[0,n)` per-node waves,
   `[n,2n)` a copy of the topological order. I confirmed the layout by
   reading the implementation first; the `ALGO.md` entry does document it —
   but the *meaning* "wave = longest path from any source + 1" I had to derive
   and verify against pinned generations myself.
5. **My own bug (data, not lib).** I botched the id↔name table twice (parents
   of c8/c9/c11 wrong, then the merge parents {3,4} instead of {4,5}).
   Symptom was subtle: generation pins off by one on a suffix, merge-base
   found a bogus common ancestor. The library was *consistent* the whole time
   (reach-vs-BFS cross-check: 0 mismatches even with my wrong data), so all
   debugging was on my side — the self-verification pins did their job, but
   note the lib gives no help diagnosing "wrong graph": **there are no names,
   only indices**; every user must maintain their own id↔name map.
6. **Minor**: one GCC informational ABI note from the lib's `uintN.hpp`
   (256-bit parameter) on every build — I did not need `-w`; my file itself
   is warning-clean.

## Dead ends

- Grepping `ALGO.md` for git vocabulary (merge-base/ancestor/generation):
  nothing — must translate to lib terms first.
- `dom.hpp` dominators for merge-base: dominance is an entry-rooted CFG
  notion, not DAG-LCA; wrong tool, abandoned for BFS-sets + max-wave.
- `graph_from_sparse_id_edges_t` for building the graph from (parent,child)
  pairs: powerful but built for sparse named ids; overkill here.
- `filtered_make_basic_forest` (drops −1 targets) — near-miss for the parents
  array problem, but it filters *successor rows*, not parent arrays.

## What was genuinely pleasant

- `make_basic_forest` accepted my `std::array<std::vector<uintlen_t>, 12>` as
  a range-of-range with zero ceremony; `dag.make_inv()` gives the reverse
  (child→parent) graph in one line. Two calls and the whole git domain is
  oriented either way.
- The callback contracts are *in the requires-clauses*: I wrote all BFS/DFS
  callbacks correctly on the first successful compile, and the public
  `dummy_lambda_t` means "I don't care about events" is one token per slot.
- Kahn waves doubling as **free longest-path generation numbers** — one call
  replaced a hand-rolled toposort+relaxation loop, and it degrades gracefully
  on cyclic input.
- `can_reach` was **exactly right on all 144 ordered pairs** (verified against
  BFS ground truth), including the unrelated-histories case (weak-component
  prefilter) — the fancy HLL/dominance/wave cascade is not approximate in
  practice on a DAG.
- `ALGO.md` is brutally honest — it documents the exact traps (OOB on junk
  parents, level-1 quirk) that a marketing-style manual would hide. Once you
  learn to grep it by *library* term, it's a genuinely good map.

## Verdict

Usable, and pleasant once oriented — but the first 20 minutes are a
vocabulary test. Two changes would remove most of the pain: (1) re-export
the scalars (`uintlen_t`, `version_t`, `none_v`, `pair_t`) from
`graph_ns` and give `traversal_result_t` its documented default; (2) a
10-line "concepts → calls" cheat-sheet at the top of `ALGO.md`
(ancestry→reach, levels/waves are 1-based, parents-array→`_includes` variant,
what each returned array layout is). A "git DAG" sized job took me 5 compile
iterations: 3 were library-ergonomics (namespace/default-arg/sentinel traps),
2 were my own data bugs that the pins caught immediately. Final binary:
all pinned facts verified, exit 0.
