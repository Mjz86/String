# UX report — opt "memory" family (Task 2-c)

Tester: contextless first-time user. Read ONLY the six assigned headers plus what their
include chains pulled in (`opt/base.hpp`, `opt/fix.hpp`, `graph/csr.hpp`, `graph/base.hpp`,
`graph/search.hpp`, and the `mjz` core headers behind those).
Usage header: `mjz_lib/test_users/ux/usage_opt_memory.hpp` (38 checks).
Driver: `g++ -std=c++2a -O2 -g -w /tmp/ux_opt_memory.cpp -o /tmp/ux_opt_memory && /tmp/ux_opt_memory`.

Result: **38/38 checks passed, 0 failed** (also included from two TUs and linked — ODR-clean).

## Per-face UX table

| Face (header) | Where found | Call spelling inferable from header? | What I had to try | Verdict |
|---|---|---|---|---|
| `resolve_single_ids` (alias.hpp:56) | namespace banner names it directly | yes — plain `vector&` args, version defaulted | nothing; compiled 1st shot | **easy** |
| `alias_def_t` + `alias_copy_v/alias_phi_v/alias_other_v` (alias.hpp:46-54) | struct right above | yes, aggregate + designated init | nothing | **easy** |
| `run_dom_scoped_table` (mem.hpp:74) | banner | **no** — 3 of 4 params are `const auto&`; only the `requires`-clause types `may_kill` | had to read the body to learn: `dominator_tree` = a `basic_forest_t` (uses `.range()`), `drop_at[b]` mask, `may_kill(entry.group, entry.key_tag, entry.key_a, entry.key_b, new_ev) -> bool noexcept` | **hard** |
| `calculate_copy_closure` (escape.hpp:66) | banner | mostly — 3 `auto&` rows + `n_vars`; direction src→dst from the model text | reading only | **ok** |
| `scan_position_escapes` (escape.hpp:106) | banner | yes, but has **no `version_v`** template param (only face in the family without one) | nothing | **easy** |
| `calculate_dominator_scoped_memo_hits` (cse.hpp:73) | banner | **no** — 4 parallel rows with *mixed indexing*: `sites_of_block` per-block, `queries_of_site`/`key_args_of_site` per-site | read the loop body to see `queries_of_site[s]` is one `cse_query_t`, not a row | **hard** |
| `calculate_fixpoint_rounds` (cse.hpp:175) | banner | yes | predicting `rounds` (changed-rounds-only, quiet excluded) took a re-read of `run_fixpoint` in fix.hpp | **ok** |
| `calculate_dead_stores` (dse.hpp:95) | banner | yes — events rows in/out; `site` = global event ordinal stated in banner | nothing; the rule order (same-value before overwrite) is stated | **easy** |
| `dedup_worklist_t<V>` ctor+push/pop/size/… (use_lists.hpp:51-75) | struct block | yes — but `version_v` has **no default** here, unlike alias/mem/cse/dse | must declare `inline constexpr version_t V{}` and spell `dedup_worklist_t<V>` | **ok** |
| `event_use_lists_t<V>` (use_lists.hpp:95-101) | struct | yes — 5 public vectors, plain reads | nothing | **easy** |
| `make_event_use_lists` (use_lists.hpp:108) | struct block above it | **no** — `Rph` forest param, `auto&&` key callback; requires-clause gives `(block,event)->uintlen_t` only | had to work out that `phis_of_block` rows must be phi-*ids* and that ids are global edge ordinals | **hard** |
| `make_phi_user_lists` (use_lists.hpp:185) | struct block | **no** — the "pred-arc seat" (`edge_id_t{index, from=block, to=pred}`) is prose only | read `edge_range()` in csr.hpp to learn the arc fields; `+phi_index` unary-plus style in requires | **hard** |
| *(chain-pulled)* `for_each_dom_scoped_block` (opt/base.hpp:63) | referenced from mem.hpp comment "base.hpp's walk" | **no** — must pass `forest.range()` (a views pipeline), not the forest (forest has no `operator[]`); `marks_t` explicit template arg | mirrored mem.hpp's internal call shape | **hard** |
| *(chain-pulled)* `run_fixpoint` / `run_fixpoint_rebuild` (opt/fix.hpp:64, 88) | pulled by cse.hpp | yes — small structs, full banners | nothing | **easy** |

## Pitfalls hit (the valuable output)

1. **`drop_at` mask semantics inverted on first try** (mem.hpp:51-56). I placed the `1`
   on the *other* join arm (block 3, never even walked) instead of on the arm whose
   dominator-continuation is being entered (block 2). The banner ("names the blocks whose
   ENTRY state the client cannot treat as the dominator's continuation") is accurate but
   took one failed check to decode. Fix: mask the block you *enter* with the poisoned
   state. Compile was clean; only my expectation was wrong.
2. **Real segfault: `scan_position_escapes` indexes `arg_safe_of_site[s]` unguarded**
   (escape.hpp:113). I passed an empty outer flag vector (sites=1, flag rows=0) as a
   "degenerate" case → out-of-bounds vector access → SIGSEGV, no diagnostic. The *inner*
   row is guarded (`j < size(safe)` → missing flag = unsafe, check 17), the *outer* row is
   not — the parallel-rows contract is only in prose ("the parallel 0/1 row"). Fix: keep
   the outer rows parallel (empty inner row). A guard or `min(sites, flags)` bound would
   have saved the crash.
3. **`may_kill` argument meaning is body-only knowledge** (mem.hpp:77-82 vs 115). The
   requires-clause types the callable but not the *semantics*: the first four arguments
   are the TABLE ENTRY's (group, tag, key_a, key_b) and the fifth is the incoming
   `mem_event_t`. I had to read the kill loop to write a correct exact-slot predicate.
4. **The load "re-record" is shadowed by first-match** (mem.hpp:46-48 vs 128-141). The
   banner says a load hit "re-records the slot as holding THIS value", but the older
   store entry stays first in the table and first-match returns it — my second load still
   reported `from_store=true`, `val=100`. The re-record only becomes visible after a
   `may_kill` store removes the store entry. Behavior verified (checks 7/13); wording
   over-promises.
5. **`dominator_tree` parameter type is invisible.** `const auto&` + `.range()` (mem.hpp:75,
   cse.hpp:100). A first-time user must (a) guess `basic_forest_t`, (b) find
   `make_basic_forest<V>(rows_of_rows)` in graph/csr.hpp because there is no obvious plain
   constructor, and (c) realize the children-rows CSR *is* the dom tree. Also note
   `dom_rows[b]` inside the walk relies on libstdc++'s C++23-ish `view_interface::operator[]`
   being available in C++2a mode — it is on GCC 14, but that's an implicit toolchain bet.
6. **Inconsistent `version_v` defaulting across one family.** alias/mem/cse/dse/escape
   faces default it (`resolve_single_ids(defs, single, 6, 8)` compiles), but
   `dedup_worklist_t`, `make_event_use_lists`, `make_phi_user_lists` do NOT — you must
   write `dedup_worklist_t<V>` with a named `inline constexpr version_t V{}`. I hit this
   by writing the no-brackets spelling first and adding the argument after.
   (`version_t` itself is constructible as `version_t{}` — used as an NTTP default in the
   headers, so a named constant is safe.)
7. **Misleading include pointers in comments.** use_lists.hpp:43 says the worklist kernel
   lives in "base.hpp" — it means `graph/base.hpp` (reached via `../csr.hpp`), not
   `opt/base.hpp` which is what "base.hpp" resolves to *inside opt/*. Cost me a grep round.
8. **`none` spelling varies by header.** opt/base.hpp exports `none_v` (used by
   alias/mem), but use_lists.hpp docs/callbacks talk `uintlen_t(-1)`. Same value, two
   spellings — I used both and they interoperate, but a newcomer greps twice.
9. **`sites_of_block` vs `queries_of_site` indexing direction flip** (cse.hpp:75). One
   row family is per-block, the other two per-site; only the loop body reveals that
   `queries_of_site[s]` is a single `cse_query_t` (not a row). Junk site ids are skipped
   (check 24) and untouched sites read as a quiet miss `{false,0,0}` — that quiet-miss
   default is also only visible in the body.
10. **Round-count discipline needs the pinned definition** (fix.hpp banner + cse.hpp:175).
    "rounds counts the rounds that CHANGED something; the quiet round that terminates
    runs but does not count" — precise, but I initially mis-predicted `run_fixpoint_rebuild`'s
    rebuild-call count (1, not 2: one sweep ran). My arithmetic, not the library's.
11. **Prose density.** Every kernel's contract lives in long banner comments (e.g.
    escape.hpp's 60-line model). Nothing false found in them (items 4 and 1 aside), but
    the signal-to-noise for a first-time caller is low — the signatures/concepts carry
    almost no parameter names of consequence (`const auto&` everywhere), so the bodies are
    the real API docs.
12. **No standalone-include gaps.** All six headers compiled through their own quoted
    chains with no `-I` flags — every include is a true relative path. Good news, verified.

## Compile/run iterations

- Iteration 1: clean compile, run → checks 1-9 pass, check 10 FAIL + SIGSEGV at check 19
  (pitfalls 1 and 2).
- Iteration 2 (fix drop_at placement + parallel flag row): 37/38, check 38 FAIL (pitfall 10,
  my arithmetic on rebuild count).
- Iteration 3: **38/38 passed, exit 0.** Extra: two-TU include + link = clean.

## Faces driven / coverage

- alias.hpp: `resolve_single_ids` (typical, round-capped, zero-capped, empty defs,
  empty-args phi, junk rows) — 6 checks.
- mem.hpp: `run_dom_scoped_table` (hit/re-record, may_kill replace, subtree scope death,
  drop_at join, kill-only store + clear, key_tag match axis, never-kill first-match,
  empty run) — 7 checks.
- escape.hpp: `calculate_copy_closure` (chain, lone seed, junk edges/seeds) +
  `scan_position_escapes` (unsafe, safe, none_v-invisible, empty) — 7 checks.
- cse.hpp: `calculate_dominator_scoped_memo_hits` (hit/miss, subtree death, ineligible,
  junk site) + `calculate_fixpoint_rounds` (2/quiet-first/cap/zero) — 7 checks.
- dse.hpp: `calculate_dead_stores` (same/overwrite with read veto, break window, row
  independence, group/key exactness, degenerates) — 4 checks.
- use_lists.hpp: `dedup_worklist_t` full method set, `make_event_use_lists` (full +
  degenerate), `make_phi_user_lists` (full + degenerate, pred-arc identity) — 5 checks.
- Chain-pulled: `for_each_dom_scoped_block`, `run_fixpoint`, `run_fixpoint_rebuild` — 2 checks.
