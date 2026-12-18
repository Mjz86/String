# UX report — usage scenario 4: runtime deadlock detector (lock monitor)

- **User persona**: competent C++20 developer, first-time user of `mjz::graph_ns`.
- **Deliverable**: `graph_users/usage_deadlock.hpp` (entry `mjz_usage_deadlock_ns::deadlock_monitor_run()`, 211 lines).
- **Build**: `g++ -std=c++2a -O0 -I mjz_lib /tmp/deadlock_tu.cpp` — compiled clean, ran clean, **exit 0, 13/13 self-checks PASS**. Zero warnings even with `-Wall -Wextra` (no `-w` needed).
- **Scenario result**: exactly one deadlock cycle {T0,T1,T2} found; T3/T4 stalled but not deadlocked (T3 behind T1 at 1 hop, T4 behind T3 at 2 hops); victim T0; after virtually killing T0 the graph drains with completion order T2, T1, T3, T4.

## How I found each API (the actual discovery path)

1. **No README at `graph/` level.** `LS graph/` showed 26 root headers + `opt/` (~50 more). The task sheet said the only manual is `test/ALGO.md`, so I went there.
2. **ALGO.md is 4,516 lines / ~169 KB of dense lowercase prose.** Raw reads overflowed my tooling; I grep'd for section anchors (`^### (csr|search|scc|toposort|reach)\.hpp` → lines 110, 1920, 2016, 2093, 2167) and for `make_basic_forest|make_basic_inv_forest`. The `#### entry -- line N` format with real line numbers turned out to be the single most useful doc feature: it let me jump straight into the headers.
3. **Graph build**: ALGO.md's `csr.hpp` section named `make_basic_forest<version_v>(range_of_range)` and `traversal_result_t` = `basic_forest_t<version_v, std::vector<uintlen_t>>`. Verified in `csr.hpp` (lines 611–651, 614–616). Also learned the row accessor `get_toes_of(node)` and the `make_inv()` member (line 384) there.
4. **Deadlock = cyclic SCC**: the ALGO.md `scc.hpp` entry for `scc_analysis_t` (line 2064) documents the jackpot field: `scc_has_cycle` is set for "a |C| >= 2 component or a self-looped trivial one". That is *literally* the wait-for-graph deadlock predicate. Verified in `scc.hpp` lines 224–293 (`calculate_strongly_connected_components_analysis` fills `sccs`, `dag_of_sccs`, `scc_indexies_of_node`, `scc_has_cycle`).
5. **Stall set**: wanted exact "can X reach the cycle" answers. `reach.hpp`'s ALGO.md banner says it is a *heuristic approximate* oracle (`may_bool_t` yes/no/**idk**, soundness enforced only by debug asserts) — unusable for a lock monitor, so I skipped it (see dead ends). Went instead with `make_inv()` + the BFS kernel `calculate_breadth_first_levels_no_parent` from `search.hpp` (lines 96–142). Found `dummy_lambda_t` (a take-anything lambda) by noticing `search.hpp`'s own `for_each_unreachable_block` (line 539) dummies all three BFS callbacks with it.
6. **Recovery drain**: `calculate_acyclic_graph_topological_sort_components` from `toposort.hpp` (line 473); the `-1` padding for "blocked by leftover cycles" is documented in a comment at line 469 and in ALGO.md. Ran it on the *inverse* post-kill graph so the order reads as completion order.
7. **Scalar types**: `uintlen_t`/`intlen_t` live in `mjz` (`releasers.hpp` lines 85–94); `pair_t` in `tuple.hpp` line 217 (has `.first/.second` + structured-binding support). The graph namespace is nested inside `mjz`, so one `using namespace mjz;` covers both.

## Friction points (all of them)

1. **The one real bug bite — multi-seed BFS levels are NOT distance-to-the-seed-set.** I seeded `calculate_breadth_first_levels_no_parent` with all three cycle members {T0,T1,T2} and read `level - 1` as "stall depth". Runtime FAIL: the kernel drains each seed's full BFS before later seeds are seeded (`search.hpp` lines 62–68), and cycle members reach each other, so T1/T2 got *assigned levels by T0's drain* (levels 3, 2 instead of 1, 1) and T3/T4 read 3/4 hops instead of 1/2. Membership was correct; the hop counts were not. Fix: a second, single-seed BFS on the **inverse condensation** (`scc.dag_of_sccs.make_inv()` seeded with the cyclic component — a DAG, so no seed interference) for exact hop depth. Cost: one failed run + one rework. Nothing in ALGO.md or the headers warns that multi-seed levels mean "level of the first seed that reaches you".
2. **Callback-contract requires-clauses are an acquired taste.** e.g. `toposort.hpp`'s `{ early_exit == bool(node_entry_event(+node_index)) } noexcept;`. Parseable, but the first read takes real effort; and the condensed plain face takes **16 dummy callbacks** (I avoided that family entirely). The 3-callback BFS was manageable.
3. **Undocumented return-tuple semantics.** The BFS returns `pair_t{max_level, head}` where `head` = number of visited nodes — I only know that because I read the loop body (line 89) and ALGO.md's search entry. Same for the SCC kernel's packed `[row-starts][members]` flat output layout (I used the unpacking `analysis` struct instead — the right face exists, but you must know to prefer it).
4. **`traversal_result_t` has no default on its `version_v` template parameter**, so the natural `traversal_result_t<>` spelling is an error; you write `auto wf = make_basic_forest(rows)` (deduction works fine — pleasant) or `traversal_result_t<version_t{}>`. Inconsistent with the functions, which all carry `version_t{}` defaults.
5. **A shipped typo in the API surface**: `calculate_strongly_connected_components_cacon_analysis` (`scc.hpp` line 296) — ALGO.md's own entry says this is the *canonical* condensation analysis; "cacon" is the typo that made it into the shipped name. (There's a clean alias, `make_condensation_dag`, line 307.) I didn't need either face, but it's the first thing a reviewer stumbles on.
6. **ALGO.md is thorough but hostile to skim.** Idiosyncratic vocabulary ("mechanical" vs "cacon" faces, "junk guards", "batchy ranges", "the tows/toes"), no signatures, no quick-start, no example calls. The headers were *more* readable than the manual. Line-number anchors were the saving grace.
7. **Minor**: `zero_init_level`'s "0 means unvisited, levels start at 1" contract is implied by the parameter name only; the SCC rows come out in reverse topological order (documented in a single comment); `basic_iota_forest_t`'s field names look inverted per ALGO.md (didn't use it).

## What was pleasant

- **First `-fsyntax-only` passed with zero errors** — no compile-iterate loop at all for a first-time user. Template deduction worked everywhere without a single explicit `<>`.
- **`calculate_strongly_connected_components_analysis(wf)` is the whole deadlock detector in one call**: partition + member forest + condensation DAG + node→component map + per-component cycle bit. The deadlock classification, victim selection, and "waiting but not deadlocked" triage took ~15 lines total.
- **`make_basic_forest(vector-of-rows)`** is exactly the builder a user wants; **`wf.make_inv()`** gives the transpose in one member call.
- **`dummy_lambda_t`** — one name that satisfies every callback slot; finding the library itself use it that way was a nice self-documenting touch.
- **The `-1` padding contract of the toposort** ("cyclic leftovers") made the recovery check a one-liner: no `-1` in the output ⇒ everything drains.
- Deterministic outputs (ALGO.md pins this repeatedly) made exact-fact self-verification safe.
- Clean under `-Wall -Wextra` — both my code and the library headers.

## Dead ends

- **`reach.hpp`**: by name the obvious tool for "is X transitively stalled behind the deadlock" — but it is a heuristic yes/no/**idk** oracle (HLL sketches, fixed-seed PRNG, debug-only soundness checks per ALGO.md). A lock monitor must never guess; skipped for exact `make_inv()` + BFS. This is the one place the library's naming actively misleads (a file called "reach" that may answer "idk").
- **`cyclic_range()`** on the SCC result (`batchy_range(2, …)`) is a cute shorthand for |C|≥2 rows, but it misses self-loop singletons that `scc_has_cycle` correctly flags — used the bit, not the range.
- **`opt/distances.hpp`** (Floyd-Warshall all-pairs) was considered for exact hop counts before I landed on the single-seed condensation BFS; heavyweight for the need, and ALGO.md flags a junk-target correctness risk in its DAG kernel.
- Low-level SCC faces (packed `[starts][members]` vector, `basic_iota_forest_t`) — usable but the struct-of-arrays analysis face is strictly nicer for a user.

## Design note (scenario interpretation)

"Virtually kill the victim" is modeled as: the victim's *waits disappear* **and** *its held locks are released* (no one keeps waiting on a dead thread). Dropping only the outgoing waits would leave the graph acyclic but never draining — T2 would wait forever on dead T0, so "T1 proceeds" would be false. The recovery self-checks pin the drain: zero cyclic components remain, toposort covers all 5 nodes with no `-1`, and the completion order satisfies T2 < T1 < T3 < T4.

## Verdict

The library's algorithm core is genuinely strong and the "analysis struct" faces (`scc_analysis_t`) show real API-design maturity: one call answered my whole domain question. The cost of entry is high — the manual is a 169 KB prose catalog, the callback contracts and return-tuple semantics must be read out of header bodies, and I hit one real semantic footgun (multi-seed BFS levels) that no doc warns about. After the first hour the idiom clicks and things move fast. Would use again for graph-shaped problems; would want (a) distance-to-seed-set BFS semantics documented or fixed, (b) a 20-line example-driven quick-start, (c) the `cacon` typo fixed, and (d) a plain non-heuristic exact-reachability face.
