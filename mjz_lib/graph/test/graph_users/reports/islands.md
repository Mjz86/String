# islands.md — UX report: first-time user builds an archipelago survey on the DSU

**Who I pretended to be:** a competent C++20 developer who has never touched
`mjz::graph_ns` and wants a real thing, fast: replay a 10-event land-raise
log over a 4x3 grid and, after each event, know how many islands exist and
whether the NW and SE corners are on the same island.

**What I wrote:** `usage_islands.hpp` (452 lines, entry point
`islands_demo::run_islands()`, no `main`). The log was designed by hand for
a peak, a checkpoint, a bridge and a duplicate survey entry; every expected
number was derived on paper **before** the program ran (the full trace is a
comment block in the file). The same log is ridden three ways: a ranked DSU
(`std::vector` storage, `2n` words), a rankless DSU (`n` words,
`rankless_find_and_unite_root`), and a compile-time replay over
`std::array` storage pinned by `static_assert` — the DSU turns out to be
fully `constexpr`. A brute-force flood-fill oracle (DFS over a hand-written
adjacency table, no DSU involved) recomputes every per-event answer and is
compared against both DSU rides after **every** event. 19 pinned facts,
all `[PASS]`, exit 0, **zero warnings** with
`g++ -std=c++2a -O0 -Wall -Wextra`.

Pinned facts (hand-derived): island series `1,2,3,2,2,2,2,1,1,1`;
NW–SE united series `F,F,F,F,F,F,F,T,T,T`; merge series
`0,0,0,2,1,1,1,2,1,0` (8 merges = 9 land cells − 1 island); final state:
1 island over 9 land cells, cells 2, 4, 10 stay sea; the surviving root's
rank is 2 (two rank-1 ties forced it); duplicate re-raise merges nothing.

## Time-to-first-compiling-line (measured, honestly)

- `t ≈ 0` — opened `QUICKSTART.md`. It is genuinely ~40 lines and told me
  the preamble (`using namespace mjz; using namespace mjz::graph_ns;`),
  the include style, and — usefully — that the scalars are re-exported.
- `t ≈ +2 min` — QUICKSTART **never mentions dsu.hpp**; grepped `ALGO.md`
  for `### dsu.hpp`, read the catalog entry (~120 lines: every face, its
  complexity, the storage contract), then the header itself (125 lines).
  Also peeked at one in-repo caller (`graph/opt/mst.hpp`) and the fuzz
  harness (`s29_disjoint_set_union.hpp`) to see the blessed storage idiom.
- `t ≈ +3 min` — wrote my first snippet. **Compile error**:
  ```
  error: wrong number of template arguments (0, should be 2)
    disjoint_set_union_t<> dsu{};
  ```
  Every other header in this lib writes `version_v = version_t{}` as a
  default template argument; `dsu.hpp` has no defaults, so the bare type
  name that the manual's prose implies doesn't exist. Spelling
  `disjoint_set_union_t<version_t{}, std::vector<uintlen_t>>` compiled
  **clean** ~20 s later (zero warnings on that probe too).
- So: **time-to-first-compiling-line ≈ 3–4 minutes**, one failed compile in
  between. Time to a *correct* first snippet: +1 more minute — see friction
  #1. Full program (452 lines, oracle, 19 facts): done and green ~7 minutes
  after opening QUICKSTART, with one more compile error that was **my**
  test bug (see friction #4).

## What was smooth

- `dsu.hpp` is 125 lines with a tiny face: `init`, `find_and_unite_root`,
  `find_and_cache_root`, `find_no_cache_root`, `is_united`,
  `rankless_find_and_unite_root`. The ranked/rankless split via storage
  size (≥ 2n words ⇒ ranks in the back half) is unusual but the catalog
  entry states it plainly, and `has_ranks()` / `get_range_size()` make the
  mode observable, which I pinned as a fact.
- **The DSU is fully `constexpr`.** Nothing in the docs advertises this; I
  noticed every method is `MJZ_CX_FN`, tried it, and the entire 10-event
  replay — unions, path compression, `is_united` — runs inside
  `static_assert`. My whole hand-derived series is now a compile-time
  fact. This is the single best surprise of the session.
- `find_no_cache_root` being `const` let me verify water-cell roots through
  a `const&` — a nice touch that most DSU APIs don't give you.
- Storage types are unconstrained in practice: `std::vector`,
  `std::array`, `std::span` all satisfied `mutable_index_range_c` on the
  first try; `-Wall -Wextra` stayed silent throughout (the lib compiles
  clean under a strict gate, which is rare and appreciated).

## What was confusing (exact behavior, no varnish)

1. **The bool return of `find_and_unite_root` bit me.** I first read it as
   an "are united?" query and wrote `ok &= !dsu.find_and_unite_root(0,1)`
   — the probe compiled but returned exit 1. The name sits right next to
   `is_united`, and the header itself has **no comment** on the return.
   `ALGO.md` does document it correctly ("if equal returns false; else
   links by rank ... and returns true") — I had skimmed past it. Lesson:
   with this lib, read the catalog entry, not the header. (Fair's fair:
   the fuzz harness confirms the semantics, and my final program pins
   the merge counts, which forced me to understand it.)
2. **No default template arguments.** The `disjoint_set_union_t<>` error
   above, plus the cascade
   `error: request for member 'init' in 'dsu', which is of non-class type 'int'`
   (GCC's recovery treats the failed template as `int` — more noise than
   signal). Inconsistent with the rest of the lib, where `version_v =
   version_t{}` defaults are everywhere.
3. **The storage contract is a one-line joke in the header.** The only in-
   source hint that giving it `2n` words turns on union-by-rank is
   `// 2x the size of this bad boy and it will give you ranking`.
   Worse, `init`'s size check goes through `asserts`, which is a **no-op
   outside debug mode** — size the storage wrong in release and you get
   silent OOB, no diagnostic. The catalog also warns the rank half beyond
   `n` is never zeroed by `init` if you reuse dirty storage. I sized it
   exactly `2n` and moved on, but a first-time user who only reads the
   header will get burned.
4. **My own test bug, reported for balance:** my first `static_assert`
   compared my hand adjacency table against `neighbors_of()` in *order*,
   and failed at compile time — my table lists neighbors in ascending id
   order, the function emits up/down/left/right. Content agreed; the
   check didn't. Fixed by comparing order-insensitively. The fast, loud
   compile-time failure actually helped here.

## Findings on the DSU face (things I had to work around)

- **No component-count or set-size face.** For an *islands* program this
  is the one API I wanted and it isn't there: I count islands by scanning
  land cells and counting self-roots (`find_and_cache_root(c) == c`).
  Correct and O(n), but every caller of this DSU re-implements the same
  loop. `graph/search.hpp` seems to wrap weak connectivity, but nothing
  gives a live count. A `set_count()` or `size_of_set()` would remove the
  most common hand-rolled code around any DSU.
- **No undo/rollback**, no detach. Land reclamation is monotone so I
  didn't need it — but any "what if the sea takes it back" scenario is
  off the table. (Noted, not worked around silently.)
- **`is_united` is non-const** (it compresses paths as it queries). The
  const face exists (`find_no_cache_root`), so the workaround is easy,
  but `is_united` on a `const&` won't compile and the error is not
  obvious from the name.
- The public `parent_then_rank` member + manual `init` is a low-level
  contract; it's honest about what it is, and the catalog says so
  ("style verdict: canon (low-level)").

## How I found the right faces

QUICKSTART → (grep) `ALGO.md` `### dsu.hpp` → the entry lists every method
with a one-line summary, which was enough to pick `find_and_unite_root`
for unions, `find_and_cache_root` for counting, `find_no_cache_root` for
const queries, `is_united` for the corner question. For the storage idiom
I did NOT trust the docs alone — one grep for `disjoint_set_union_t` in
the repo gave me `mst.hpp` (`parent_then_rank.assign(n,0); init(n);`) and
the fuzz harness (both the ranked and rankless storage sizes, and the
return-value semantics). Reading one real caller was worth more than the
catalog entry.

## Verdict — would I use it again?

Yes, with a reading ritual. The DSU itself is a small, fast, fully
`constexpr`, dual-mode union-find that survived my flood-fill oracle on
every event and made my whole scenario a `static_assert`; for embedding in
a compiler or a survey tool I'd take it over rolling my own. But the
experience is "read the catalog entry and one real caller first" — the
header alone under-documents the storage contract and the return value,
there are no default template args, and the missing component-count face
means the most natural island query still costs you a hand-written loop.
Good substrate, mediocre first-contact; the manual is what makes it
usable, so ship the two together.
