# blastradius.md — UX report: first-time user of mjz::graph_ns (SRE blast-radius scenario)

**What I built:** `usage_blastradius.hpp` (~183 lines) — a 7-service cluster
(gateway/auth/search/users-db/cache/reports/billing, edge = "X calls Y") analyzed with:
CSR build (`make_basic_forest`) + transpose (`make_inv()`), BFS closures
(`calculate_breadth_first_levels_no_parent`), SCC (`calculate_strongly_connected_components`),
dominators (`calculate_dominators_from_entry`), and the `reachability_checker_t` oracle.
Builds with `g++ -std=c++2a -O0`, **0 errors / 0 warnings** (one benign ABI *note* from
`uintN.hpp`), runs, **exit 0**, 12/12 self-checks PASS.

## How I found each API (the discovery path)

1. `LS` on `graph/` → 49 root headers + `opt/`. No README; the only manual is
   `test/ALGO.md` (4515 lines). It is a **review catalog, not a tutorial** —
   each entry is a prose summary + strengths/weaknesses of a *reviewer*, with
   line refs. Good for discovering *what exists*, useless for call-ready
   signatures.
2. Grepped ALGO.md per need (`make_basic_forest`, `inv_forest`, breadth_first,
   `calculate_dominators`, `reachability`) — then read the real signatures in
   `csr.hpp`, `search.hpp`, `dom.hpp`, `scc.hpp`, `reach.hpp`. I had to open
   the header for every single call I made. `ALGO.md`'s section headings
   (group 1/2/3, per-file origin labels) were the one thing that made the
   grep loop tractable.
3. Scalar types are in the **parent** namespace: found `uintlen_t`
   (`releasers.hpp`), `version_t` (`versions.hpp`, a class-type NTTP with an
   explicit ctor + default `version_t{}` = newest), `pair_t` (`tuple.hpp`,
   structural, structured-bindable) — the hard way, via compile errors.

## Friction points (ordered by severity — my friction is data)

1. **The lazy-view lifetime trap — a runtime SIGABRT.** My first version had
   `for (auto&& row : calculate_strongly_connected_components<version_t{}>(calls).range())`.
   `range()` returns a `views::transform` pipeline that **captures the CSR's
   `this` by value (a raw pointer)**. The range-for lifetime-extends the
   *view*, not the prvalue forest it points into → dangling `this` →
   `terminate called without an active exception`, exit 134, no diagnostics
   (no gdb on the box; I bisected with a probe TU re-running each call).
   Fix: name the forest first, then take `.range()`. This is the single
   worst footgun I hit — a one-line lifetime-contract banner on `range()`
   would kill it. Nothing in ALGO.md warns about it (I only understood it
   after reading the `toes_of_transform` implementation).
2. **Namespace/template split.** `version_t` lives in `mjz`, not
   `mjz::graph_ns`, and most algorithm templates take it as the *first*
   template parameter **without a default** (must be deduced or spelled
   `<version_t{}>`), while builders (`make_basic_forest`) default it. My first
   compile died with `'version_t' is not a member of 'blast_radius_ns::gns'`
   — misleading, since graph_ns is nested inside mjz.
3. **No call-ready signatures anywhere.** Every API needed a header read;
   e.g. learning that `make_basic_forest` takes a range-of-ranges cost a
   40-line csr.hpp read. The requires-clauses saved me from *wrong guesses*
   (see wins), but discovery was grep + read, grep + read.
4. **BFS level quirk:** levels start at **1**, 0 = unvisited — documented only
   as a "weakness" aside in ALGO.md, not at the call site. Also the
   client-buffer discipline (`zero_init_*` / `uninit_*`): you size and zero
   three arrays yourself (`level`, `bfs_order`, optional `parent`); first
   guess of "is `uninit_bfs_order` written or read?" is a coin flip (answer:
   written, `node_count` slots, first `visited_count` entries valid).
5. **Dominators want both forests:** `calculate_dominators_from_entry(entry,
   succ, pred)` — you build the transpose yourself with `.make_inv()` (one
   line, fine) — but ALGO.md's summary made it sound like preds were internal.
   Sentinel contract (unreached = `-1`, entry self-parented) is nice *once
   known*; it's only in the catalog prose.
6. **`reach.hpp` is a heavyweight monolith.** Constructing
   `reachability_checker_t` pulls `algo.hpp` → the entire library, builds SCCs
   + waves + dominators + HLL sketches, for a 7-node graph where 4 BFS
   closures would do. Compile time at `-O0` is tens of seconds for the TU.
   The oracle answered all 7 of my spot checks (positives and negatives)
   correctly, but for a first-time user the "reachability" feature is the
   most expensive thing in the box relative to what I needed.
7. **Vocabulary:** `get_toes_of` (toes = out-neighbors), `traversal_result_t`
   (it's a CSR, not a traversal), `forest` for arbitrary graphs, `includes`/`maping`
   typos in public names. Amusing, not blocking.

## What was pleasant

- **The requires-clause contracts are real documentation.**
  `{ (void)entry_callback(+node, +entry_level) } noexcept;` told me the exact
  callback arity and that it must be noexcept — I got the 3-callback BFS call
  right on the first try purely from the clause. Best contract spelling I've
  seen in header-only C++.
- **One consistent idiom everywhere:** callback kernel + `dummy_lambda_t{}`
  plain faces. After two calls I could predict every other API's shape
  (SCC, dominators, reach all felt familiar immediately).
- **Building the graph was trivial:** `make_basic_forest(rows)` from a
  `vector<vector<uintlen_t>>`, `calls.make_inv()` for the reverse view,
  `calls.is_graph()` as a free sanity check. Exactly the ergonomics I wanted.
- **Results are plain vectors** — the idom array and BFS order are just read;
  no result-class gymnastics.
- Zero warnings without `-w`; deterministic output; everything
  `constexpr`/`noexcept`.

## Scenario findings (the analyzer's answers, pinned)

- **users-db fails → all 7 services** (billing IS affected — it calls
  users-db directly), matching the prompt's corrected expectation.
- **gateway fails →** the prompt's "everything except billing" matches
  **neither** closure for this edge data; the tool pins both directions:
  dependents (who transitively calls gateway) = **{gateway} alone**; gateway's
  own dependency tree = **{gateway, auth, search, users-db, cache}**. reports
  is an independent entry (calls search, never into gateway's tree) and
  survives both readings — a genuine data-implied correction of the brief.
- **Transitive callers of cache = {gateway, search, reports}** — as expected.
- **Dominators (SPOF):** chain of cache = cache → search → gateway; every
  gateway→cache path goes through **search** (and gateway itself); auth is NOT
  a dominator of cache; only gateway dominates users-db; reports/billing
  unreachable from gateway (idom = −1). Verified with the library's
  dominator face, not by hand-waving.
- Cross-checked the closures against `reachability_checker_t::can_reach` —
  7/7 agreement, including the negatives.

## Verdict

Usable, and at moments genuinely pleasant. The callback/requires-clause style
and the CSR ergonomics are excellent; discovery is grep-heavy but survivable
thanks to ALGO.md's structure. The one real landmine is the `range()` lifetime
trap (silent dangling `this`, abort at runtime) — fix the documentation or
return views that own a copy/reference of the forest. First-hour score:
**7/10** — I'd use it again, but I'd warn every new teammate about `.range()`.
