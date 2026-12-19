# UX report — dominance headers (Task 1-c)

Tester profile: **contextless first-time user**. Only `dom.hpp`, `idf.hpp` and their
include chain (`csr.hpp`, `scc.hpp`, `base.hpp` → `releasers.hpp`/`versions.hpp`)
were read. No tests, no web, no library modifications.

- Usage file: `mjz_lib/test_users/ux/usage_dominance.hpp` (27 checks, all inline/constexpr-friendly, global entry `ux_dominance()`).
- Driver: `g++ -std=c++2a -O2 -g -w` on `/tmp/ux_dominance.cpp`, no `-I` flags; quoted includes resolve true-relative (`"../../graph/dom.hpp"`, `"../../graph/idf.hpp"` from the ux dir).
- Hand-checked graph: `0→1; 1→{2,3}; 2→4; 3→4; 4→{5,1}(back edge); 5→{6,7}; 6→8; 7→8`
  (contains multi-node SCC `{1,2,3,4}`), plus degenerates: empty graph, lone node, unreachable node, multi-entry `0→2←1`.

## Per-face UX table

| # | Face (as declared) | Found at | Spelling inferable from header? | What I had to try | Verdict |
|---|---|---|---|---|---|
| 1 | `calculate_dominators_from_entry(entry,edges,preds)` → vector | dom.hpp:221 | Signature yes; `version_v` first template arg **must be supplied** | Wrote `constexpr mjz::version_t V{};` locally after seeing the default-arg pattern in csr.hpp:663 | ok |
| 2 | `calculate_dominators_from_entry(ret,entry,edges,preds)` (void, 4-arg) | dom.hpp:36 | Signature yes; **append** contract only in body (`ret_append_intact_sz = ret.size()`, dom.hpp:42) | Read body, pre-filled `{42}` and verified append | ok |
| 3 | `calculate_post_dominators_from_exit(exit,edges,preds)` | dom.hpp:211 | Yes, but params named `edge_of_node_/pred_of_node_` are **swapped internally** (dom.hpp:215) — pass *forward* edges/preds | Almost pre-reversed the graphs myself; the header body showed the swap | ok |
| 4 | `calculate_dominators_from_entries(entries,edges)` | dom.hpp:252 | Yes; `Rt` concept `index_range_of_c` readable | None — first-try | easy |
| 5 | `calculate_post_dominators_from_exits(exits,edges)` | dom.hpp:263 | Yes | None | easy |
| 6 | `make_dominator_forest_given_dominators(idoms)` | dom.hpp:274 | Yes; predicate is hidden inside | First run **FAILED** my check: children rows come out in **DESCENDING** order (csr.hpp:1093 `edges[--nodes_index[parent]] = child`) | hard |
| 7 | `calculate_dominators_given_sorted_sccs_from_entry(entry,scc_forest,preds)` (deprecated) | dom.hpp:289 | Requires-clause none; deprecation message names unstated “SCC entry and order requirements” | Guessed SCC forest = `calculate_strongly_connected_components_with_entry` (scc.hpp:186); needs scc.hpp which dom.hpp does **not** include | hard |
| 8 | `calculate_inverse_dominance_frontiers_given_dominators(idoms,preds)` | idf.hpp:103 | Yes | None; rows = per-y lists of dominating x's, **reverse-linked-list order** (e.g. `[3,2]`,`[7,6]`) | ok |
| 9 | same + `keep_idf(y,stop,x,offset)` 4-arg callback | idf.hpp:37 | Yes — requires-clause gives arity/types (idf.hpp:41-49); param *names* in clause are misleading | Filtered on 3rd arg (= x) after reading call site idf.hpp:86 | ok |
| 10 | `calculate_dominance_frontiers_given_dominators(idoms,preds)` | idf.hpp:136 | Yes (wrapper = inverse `.make_inv()`) | None; rows ascending | easy |
| 11 | same + `keep_idf(dest,src)` | idf.hpp:115 | Requires-clause calls them `(dest,src)` but wrapper invokes `keep_idf(+src,+dest)` (idf.hpp:126-127) — **names inverted vs values** | Wrote a filter test to pin which value is which (first = DF-owner x, second = frontier member y) | hard |
| 12 | `calculate_post_dominance_frontiers_given_post_dominators(pdoms,edges)` | idf.hpp:149 | Yes — successors play the role preds played in DF | None | easy |
| 13 | same + `keep_pdf(dest,src)` | idf.hpp:161 | Same inverted `(dest,src)` trap as #11 | Filter test again | hard |
| 14 | IDF raw-buffer `...given_dominance_frontiers(buf,df,defs[,unpack])` | idf.hpp:180 | Param name `zero_init_arg_ret_zero_append` hints; **exact size == node_count** only in `asserts` (idf.hpp:188-189) | Sized buffer to `df.node_count()`, zero-filled; result packed into buffer, count returned | hard |
| 15 | IDF vector-returning `...(df,defs[,unpack])` | idf.hpp:328 | Yes | None — cleanest face in idf.hpp | easy |
| 16 | IDF `..._callbacked(buf,df,defs,unpack,found_idf)` (5-arg) | idf.hpp:225 | No requires-clause on `found_idf`; contract `(node, ordinal)` only from body (idf.hpp:246) | Callback records discovery order (unsorted) — verified | ok |
| 17 | IDF `..._callbacked(buf,df,defs,found_idf)` (4-arg wrapper) | idf.hpp:345 | Yes | None | ok |
| 18 | IDF `..._callbacked_scc_condensed(buf,scc_analysis,defs[,unpack],found)` | idf.hpp:273 | Input must be an `scc_analysis_t` **of the DF forest** — nowhere stated; buffer `>=` scc-count (idf.hpp:281-282, inconsistent with #14's `==`) | Built `make_condensation_dag<V>(df)` from scc.hpp:307; result is SCC indices, definitions are node indices mapped internally | hard |
| 19 | scc_condensed 4-arg wrapper | idf.hpp:361 | Yes | None | ok |

## Pitfalls hit (the valuable output)

1. **`version_v` NTTP with no default on every dom/idf face** (dom.hpp:34, 209, 219, 229, 249, 260, 271, 284; idf.hpp:34, 99, 111, 132, 145, 157, 174, 220, 268, 323, 341, 357).
   First call must be `f<mjz::version_t{}>(...)`. Nothing in these two headers says what a legal
   `version_t` value is; I only found the pattern `template <version_t version_v = version_t{}>`
   in csr.hpp:663/715. Fix: local `constexpr mjz::version_t V{};` + `<V>` on every call.
2. **Entry function namespace** (my own file): driver expects global `ux_dominance()`; my first
   compile failed (`not declared in this scope`, iteration 1). Fix: moved the entry out of my namespace.
3. **Children rows are DESCENDING in `make_dominator_forest_given_dominators`** — iteration 2 run
   FAILed check 7 with my ascending expectation `[2,3,4]`; actual `[4,3,2]` (csr.hpp:1093 fills rows
   right-to-left). Inconsistent with DF/PDF/inverse-DF rows, which are ascending. Fix: flip the expectation; flagged as API inconsistency.
4. **`keep_idf(dest, src)` parameter names are inverted w.r.t. the values delivered**
   (idf.hpp:118-121 vs 126-127). The requires-clause names them `(dest,src)`; the call site passes
   `(x = DF-set owner, y = frontier member)`. I pinned the real semantics with a filter predicate
   (checks 15/17) rather than trusting the names.
5. **Post-dominator argument swap** (dom.hpp:215): the face takes *forward* `edges,preds` and
   swaps them internally; the parameter names suggest you should pass reversed data. Guessing wrong
   here silently yields wrong answers (it's not an arity/type error).
6. **Deprecated SCC dominator contract is unguessable** (dom.hpp:286-293): needs an SCC forest whose
   row order is the library's *reverse-topological* order (scc.hpp:198 comment) — the parameter name
   says “topological_sequence” while the face internally re-reverses (dom.hpp:303). My guess
   (`calculate_strongly_connected_components_with_entry`, scc.hpp:186) reproduced Lengauer–Tarjan
   idoms on a graph whose SCC `{1,2,3,4}` is multi-node — but a different guess would have produced
   silently wrong data. Bonus gap: **dom.hpp does not include scc.hpp**, so the SCC forest type comes
   only via idf.hpp's include chain.
7. **Raw IDF buffer contract lives only in `asserts`** (idf.hpp:188-189): buffer must be exactly
   `node_count` and zero-initialized; the sibling `_scc_condensed` face uses `>=` (idf.hpp:281-282).
   Also the buffer doubles as a bit-packed queue (`node<<2 | flags`) — you must not peek at it
   mid-call, and only slots `[0,count)` are meaningful afterwards.
8. **Silent semantics of `unpack_range`** (idf.hpp:204-207): definitions are enqueued but *not*
   included in the result; unpack seeds are included **and** expanded. Verified by checks 19/22.
9. **Overload navigation across 5 iterated-DF faces sharing 3 names**: a 4-arg call with a *range*
   4th arg selects the raw unpack face; with a *callable* 4th arg selects the `_callbacked` wrapper
   (idf.hpp:174-218 vs 341-371). Compiled first try here, but only because I read all five bodies.
10. **Doc gap**: `mjz_lib/graph/QUICKSTART.md` does not exist (only a copy under the off-limits
    `mjz_lib/graph/test/`), so the advertised quickstart is unavailable to a cleanroom user.
11. Minor: dependency face name typo `make_forest_given_parents_inludes` (csr.hpp:1065) — fixed to `_includes` this round.
12. Minor: deprecated face emits `[[deprecated]]` warnings unless `-w`; first-timers will likely
    abandon the face before learning it works.

## Final compile/run result

```
g++ -std=c++2a -O2 -g -w /tmp/ux_dominance.cpp -o /tmp/ux_dominance && /tmp/ux_dominance
ux_dominance: 27/27 checks passed, 0 failed   (exit code 0)
```

Iterations to green: 3 compile/run rounds (1 = entry-namespace fix, 1 = descending-row expectation
fix, 1 = clean). Two-TU include/link check (header included from two TUs, linked together): passes,
27/27 in both TUs — header is ODR-safe as written (inline/constexpr only, no external-linkage objects).
