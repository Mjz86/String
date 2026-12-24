# UX Report — Task 1-g: Traversal Headers (search / reach / dijkstra / dsu)

Tester: contextless first-time user. Rules honored: read ONLY the four assigned
headers, their include chains (`base.hpp`, `csr.hpp`, `algo.hpp`, and the
graph/*.hpp those pull in), and the promised `mjz_lib/graph/QUICKSTART.md`.
Nothing under `graph/test/` or `test_users/` was opened; no library header was
modified; the usage header uses only true-relative quoted includes (from
`test_users/ux/` that is `"../../graph/*.hpp"`) and compiles with **no -I flags**.

- Usage header: `mjz_lib/test_users/ux/usage_traversal.hpp` (all `inline`, one
  `inline int ux_traversal()` entry, 58 checks, PASS/FAIL printf per check).
- Driver: `/tmp/ux_traversal.cpp` → `g++ -std=c++2a -O2 -g -w … && run`.
- Result: **58/58 checks passed, 0 failed, exit 0** (after fixing 2 of *my own*
  hand-trace errors). Two-TU include test also links and runs clean.

A note up front: `mjz_lib/graph/QUICKSTART.md` **does not exist** — the only
QUICKSTART in the repo lives under the forbidden `graph/test/` directory. All
API knowledge below came from the headers themselves.

---

## 1. Per-face UX table

### search.hpp (13 faces driven)

| Face | Where found | Call spelling inferable? | What I had to try | Verdict |
|---|---|---|---|---|
| `calculate_breadth_first_levels_and_parent` | search.hpp:35–90 | Yes — requires-clause spells the 3-arg entry cb `(parent, node, level)` and 1-arg edge cbs | First try. Wrote `mjz::version_t{}` as explicit first template arg | **easy** |
| `calculate_breadth_first_levels_no_parent` | search.hpp:92–142 | Mostly — entry cb is now **2-arg** `(node, level)` (arity differs from sibling face!) | Had to re-read the requires-clause to catch the arity change | ok |
| `calculate_depth_first_intervals` (callback face) | search.hpp:144–226 | Yes — 6 callbacks listed in requires (entry/tree/back/cross/forward/exit) | First try; hand-checking the timer/interval semantics took the effort | ok |
| `calculate_depth_first_intervals` (no-callback overload) | search.hpp:227–244 | Yes — overload with `dummy_lambda_t` internally | First try | **easy** |
| `calculate_depth_first_intervals_given_both_dominance_intervals` | search.hpp:246–312 | Barely — requires shows `(edge_id, bool structured)` 2-arg edge cbs, but you must already *possess* dominance + post-dominance interval arrays from elsewhere | Had to hand-build 4 interval arrays (only the header's own `reach.hpp` usage shows how such arrays are produced) | **hard** |
| `calculate_dominance_intervals_given_dominators_and_forest` (7-arg callback face) | search.hpp:314–378 | Yes — requires spells `(node, depth, timer)` cbs | First try; contract "roots = idom[i]==i or -1" read from the filter lambda | ok |
| same (5-arg no-callback overload) | search.hpp:380–395 | Yes | First try | **easy** |
| same (2-arg allocating overload) | search.hpp:421–433 | Yes — returns `pair_t<vector,vector>` | First try; structured bindings on `pair_t` work | **easy** |
| `calculate_dominance_intervals_and_depth_given_dominators_and_forest` | search.hpp:397–419 | Yes — extra zero-init depth out-array | First try | **easy** |
| `for_each_unreducibles_given_depth_first_and_dominance_intervals` | search.hpp:435–489 | Yes — 2 callbacks `(edge_id)` / `(edge_id, bool, bool)` | First try; needed pre-computed DFS+dominance interval arrays | ok |
| `count_unreducibles_given_dfs_and_dominance_intervals` | search.hpp:517–535 | Yes | First try | **easy** |
| `union_unreducibles_given_depth_first_and_dominance_intervals` | search.hpp:491–515 | Yes — takes `disjoint_set_union_t&` (ties to dsu.hpp) | First try; had to pre-size the DSU's storage before passing | ok |
| `for_each_unreachable_block` | search.hpp:537–563 | Yes | First try | **easy** |

### dsu.hpp (10 method faces driven)

| Face | Where found | Spelling inferable? | What I had to try | Verdict |
|---|---|---|---|---|
| `disjoint_set_union_t` + `parent_then_rank` member | dsu.hpp:10–14 | Partly — "2x the size of this bad boy and it will give you ranking" is the only doc of the size contract | Guessed storage must be **pre-sized before `init`** from reading `init`'s body; correct | ok |
| `init(n)` | dsu.hpp:45–54 | Yes | First try | **easy** |
| `find_no_cache_root` / `find_and_cache_root` | dsu.hpp:56–81 | Yes | First try | **easy** |
| `find_and_unite_root` | dsu.hpp:83–106 | Yes — returns bool "actually merged" | First try | **easy** |
| `rankless_find_and_unite_root` | dsu.hpp:108–118 | Yes — asserts `!has_ranks()` (rankless mode needs n-sized storage) | First try | ok |
| `is_united`, `get_rank`, `get_parent`, `has_ranks`, `get_range_size` | dsu.hpp:120–122, 31–35, 17–21 | Yes | First try | **easy** |

### dijkstra.hpp (7 faces driven)

| Face | Where found | Spelling inferable? | What I had to try | Verdict |
|---|---|---|---|---|
| `distance_inf<dist_t>()` | dijkstra.hpp:33–45 | Yes | First try | **easy** |
| `calculate_shortest_positive_path_entry_edge_distance` | dijkstra.hpp:230–240 | Partly — *layout* of the returned vector (node block then edge block, size `edge_count+node_count`) had to be reverse-engineered from the `iota|dv_` views at lines 97–113 | First compile try; layout verified by probing values | ok |
| `calculate_shortest_positive_path_distanced` | dijkstra.hpp:242–261 | Yes — returns `{parents, distances}` tuple | First try; structured binding works | **easy** |
| `calculate_shortest_positive_path` | dijkstra.hpp:263–272 | Yes | First try | **easy** |
| `calculate_shortest_positive_path_entry_edge_distance_events` | dijkstra.hpp:47–193 | Barely — 7 callbacks; disjunctive requires lets `edge_stale/edge_hit_event` take **either** `edge_index` **or** `edge_id`; `weight_of_edge` must be a callable returning the dist type | Chose the `edge_index` flavor for stale/hit; `noexcept` on every lambda is mandatory | **hard** |
| `calculate_shortest_positive_path_entry_edge_distance_reweight` | dijkstra.hpp:274–329 | Same style as the events face + a `potential_nodes` row | First try once the events face worked | ok |
| `calculate_A_start_path` (yes: "A_start", not A*) | dijkstra.hpp:331–454 | Partly — takes `(entry, exit, graph, weights, potentials)`; returns edge-index path, `{}` when unreachable | First try; zero potentials = plain Dijkstra confirmed | ok |

### reach.hpp (4 faces driven)

| Face | Where found | Spelling inferable? | What I had to try | Verdict |
|---|---|---|---|---|
| `reachability_checker_t` ctor from rows-of-targets | reach.hpp:163–165 | Partly — `explicit` templated ctor; what `range_of_range` must satisfy is only implicit (a vector<vector<uintlen_t>> worked) | First try | ok |
| `can_reach(u, v)` | reach.hpp:482–500 | Yes (third `extra` arg has a default) | First try | **easy** |
| `may_reach` / `structured_may_reach` (tri-state) | reach.hpp:334–473 | Partly — returns `may_bool_t` whose definition is **not in any graph header** (it comes from far up the include chain); I avoided naming the type via `decltype(mb)::yes` | One dodge needed | ok |
| (implicit) `traverse`/cache machinery | reach.hpp:475–552 | Not needed by users — `can_reach` drives it | — | — |

---

## 2. Pitfalls hit (the valuable output)

1. **Promised QUICKSTART missing.** `mjz_lib/graph/QUICKSTART.md` does not
   exist (the only one is in the forbidden `graph/test/`). There is no
   entry-point doc, no "start here" face list, no example of building a graph.
   Fix: reverse-engineered everything from headers; found `make_basic_forest`
   (csr.hpp:666–703) by grep, since **none of the four assigned headers names
   the function that constructs the CSR graph they all consume**. A first-time
   user's actual step 0 is "discover csr.hpp".

2. **reach.hpp is an include bomb.** reach.hpp:3–4 pulls `../unordered_vector.hpp`
   and `algo.hpp`; algo.hpp:26–36 then pulls bijective, color, csr, dijkstra,
   dom, dsu, idf, loop, optimize, scc, search, toposort — and the chain
   continues outside `mjz_lib/graph/` (byte_str, maths, uintN). Single-TU
   compile ≈ 12 s at -O2 and every compile emits GCC ABI notes for
   `uintN_t<version_t{3}, 256>` parameters (harmless, but noisy stderr).
   Cost of touching reach.hpp ≈ cost of the whole library.

3. **`version_v` must be spelled explicitly on nearly every call.** Only
   `distance_inf` and `make_basic_forest` default it; the search.hpp faces
   require `calculate_...<mjz::version_t{}>(...)`. The type is a structural
   NTTP class (its default value prints as `version_t{3}` in the ABI note) —
   not documented anywhere. Mitigation I used: one
   `inline constexpr mjz::version_t V = mjz::version_t{};` alias.

4. **BFS sibling faces disagree on entry-callback arity.** The parent face
   (search.hpp:46–49) wants `entry(parent, node, level)`; the no-parent face
   (search.hpp:100–103) wants `entry(node, level)`. Easy to write the wrong
   arity; the requires-clause is the only place that distinguishes them.

5. **Every callback must be `noexcept`.** All requires-clauses demand
   `noexcept` call expressions. A plain lambda fails the concept, and the
   resulting error is a deep substitution failure naming the library's
   internals, not "your lambda isn't noexcept".

6. **DSU storage contract is implicit.** dsu.hpp:45–54: `init(n)` *reads the
   current size* of your `parent_then_rank` storage; you must size it first
   (≥ 2n for the ranked flavor — hinted only by the comment at dsu.hpp:13 —
   n for rankless; the sign trick at dsu.hpp:48–49 selects the flavor).
   Nothing asserts "resize before init" if you get it wrong; it just silently
   picks rankless.

7. **Dijkstra output layout is reverse-engineered, not documented.** The
   returned/`inf_initialized` range has size `edge_count + node_count`,
   node block first (dijkstra.hpp:97–113, 217). The face name
   (`..._entry_edge_distance`) never says "two blocks". Also the
   "inf_initialized" contract means *you* must pre-fill with
   `distance_inf<dist_t>()` — there is no helper that does it for you.

8. **Weights row layout discovered by code-reading.** `weight_of_adjust` is
   indexed by `edge_id.index`, i.e. one weight per CSR edge in row-major
   target order (dijkstra.hpp:221–224). Nothing in a signature says "edge-
   major, not node-major".

9. **Disjunctive callback protocols.** dijkstra.hpp:78–90 lets stale/hit
   events take `edge_index` or `edge_id`; pick one per lambda set. The
   requires-clause is a 40-line `requires(...) { ... }` block — readable but
   laborious.

10. **Naming oddities.** `calculate_A_start_path` (A* spelled "A_start",
    dijkstra.hpp:335); `for_each_unreachable_block`; the DFS face is named
    "intervals" although it is the classic edge-classifying DFS;
    `may_bool_t` lives outside graph/ but is the return type of public
    reach faces.

11. **`zero_init_*` / `uninit_*` naming convention is load-bearing.** 0 is
    the "unvisited" sentinel in the interval arrays, and `end[]` doubles as
    the DFS child-cursor via the `~--end[node]` bit-trick (search.hpp:183).
    Pass non-zeroed arrays and the algorithm silently misbehaves — the names
    hint at it, but only after you've read the bodies.

12. **My own two runtime failures (honest record — not library bugs):**
    - dominance-callback face: I predicted exit order `[1,2,3,4,0,5]`;
      actual is `[1,2,4,3,0,5]` (4 exits before its parent 3). Fixed the
      expectation.
    - both-dominance DFS face: I predicted edge 3 (2→3) as *forward*;
      the library classifies it as *cross* because its forward test is
      `begin[current] <= begin[target]` (search.hpp:201–205) and node 2 was
      entered after node 3. Fixed the expectation (cross, structured flag 1).

13. **Boundary worth knowing:** `asserts(entry_index < nsz)`
    (dijkstra.hpp:104) — running Dijkstra on an *empty* graph from entry 0
    would trip it; I used the 1-node/0-edge graph as the degenerate shape
    instead. BFS/DFS handle the empty graph gracefully ({0,0} / timer 0).

---

## 3. Final compile/run result

```
g++ -std=c++2a -O2 -g -w /tmp/ux_traversal.cpp -o /tmp/ux_traversal && /tmp/ux_traversal
ux_traversal: 58/58 checks passed, 0 failed   (exit 0)
```

- 4 headers, 34 public faces exercised (13 search + 10 dsu + 7 dijkstra +
  4 reach), 58 hand-computed checks, degenerate shapes included (empty graph,
  unreachable target, self-loop, isolated node, self-union, entry==exit).
- Compile iterations spent: **1** successful compile on the first attempt
  (the requires-clauses are verbose but deterministic); 2 further rebuilds
  only to debug/fix my own wrong hand-expectations above. Two-TU inclusion
  verified (no ODR/link errors, exit 0).
