# stockzone — first-timer UX report (task: TUI warehouse-stocktake census demo)

**Task**: a night-shift stocktake over a 3-level nested warehouse
(aisle > bay > shelf + a dock): 10 delivery slots grouped into 8 zone
rows; the census answers per SKU which slot holds its live stock (LAST
delivery wins), which zone owns it, whether it is a sealed pre-counted
pallet, which zone sub-trees currently define which SKUs (region
masks), and the innermost-first zone order.

**Kernels actually called** (found via QUICKSTART → `grep ALGO.md
"census.hpp"` → reading `graph/opt/census.hpp`):

| kernel | header | role |
|---|---|---|
| `calculate_census_tables` | `graph/opt/census.hpp` | def_site/def_block/const_mask/const_value tables (last def wins) |
| `calculate_defs_in_region_mask` | `graph/opt/census.hpp` | 6 region masks (whole warehouse, both aisle subtrees, Bay B.2 alone, the EMPTY shelf alone, dock alone) |
| `calculate_innermost_first_headers` | `graph/opt/census.hpp` | the [z2,z3,z6,z1,z5,z0,z4,z7] walk order (root excluded: `inner[w8]!=w8`) |
| `make_basic_forest` | `graph/csr.hpp` | the zone tree as a CSR (9 nodes, 8 edges, children rows pinned) |
| `none_v` | `graph/opt/base.hpp` | the no-delivery / never-arrived sentinel |

**Results**: 23 hand-derived facts, 23 passed, 0 failed. g++-14 and
clang++-19: `-Wall -Wextra -Wshadow -Wuninitialized -Wsign-conversion`,
**zero warnings**, exit 0; each binary run twice, `cmp` identical
(byte-deterministic; gcc output == clang output). TUI: 10 distinct
frames (24 lines x 80 visible cols, validated programmatically), frame
0 = the warehouse before the census, frames 1..8 fill the per-zone
census entries in the innermost-first walk order, frame 9 = full
stocktake tables + region summary + PASS badge.

## How I found things

ALGO.md's census entry is accurate and unusually complete: it names the
tables, the last-def-wins discipline, the region-mask contract, and —
in the "resolved" note — even the history of the header-order sort
(the retired O(H^2) exchange sort with its false stability claim, now
a stable (depth desc, id asc) O(H log H) sort). The source's banner
comment is the best documentation in the file: it states the entire
contract in prose ("ONE pass over the site stream ... the LAST def wins
... the const discipline is the client's predicate"). I mapped the IR
vocabulary to the warehouse by hand: blocks=zones, sites=shift slots,
vars=SKUs, defs=deliveries, const=sealed pre-counted pallets,
headers=census units, nest=zone depth — the kernel really is
index-math-only, so the mapping held perfectly.

## Walls I hit (exact text)

1. **The block_sites wording in ALGO.md sent me the wrong way**: "the
   client supplies rows as `(block, site)` pairs in block order" — I
   went looking for a flat (block,site) pair stream. The actual
   parameter is a per-block **span row**: `block_sites[b].first` /
   `.second` = the [begin, end) window into the flat site stream
   (`const uintlen_t begin = uintlen_t(block_sites[b].first);`). Ten
   lines of source settled it, but the catalog sentence and the code
   disagree in emphasis; a first-timer trusting the doc sentence
   designs the wrong input shape.
2. **The preamble asymmetry (cross-project finding)**: here the
   QUICKSTART's third line (`using namespace mjz::graph_ns::opt_ns;`)
   works — because `opt/census.hpp` declares `opt_ns`. In the sibling
   shaderjit project (graph-family seat) the same line is a hard
   compile error (`'opt_ns' is not a namespace-name`). The preamble is
   only as universal as your most opt-ish include.
3. **const_value writes through the mask.** The kernel writes
   `const_value[k] = value_of_site[def_site[k]]` even where
   `const_mask[k] == 0` — my hand table had to predict k0=50, k2=40,
   k4=55 *with mask 0* (ALGO.md calls this "harmless but the mask must
   gate reads"; it is harmless until a client forgets the gate). This
   is a real API wart: a table whose meaningful entries are not
   uniformly gated.
4. **The last-def-wins semantics drain zones silently.** Bay A.1 (z1)
   and Bay B.2 (z5) both HAD deliveries (s2, s6) but report EMPTY in
   the census because their SKUs were re-delivered elsewhere (s4 in
   z2, s8 in z6) — and Bay B.2's *sealed* pallet (manifest 7) vanishes
   entirely (k4's live def is the unsealed s8, value 55). Correct for
   the IR use case (single-def discipline), but a stocktake-domain
   reader must know the census answers "live stock", not "history".
   This is contract behavior, not a bug — I pinned it as three facts
   so it can never silently change.
5. **The header rule needs the banner twice.** `inner[h] == h` marks a
   census unit; everything else drops out of the innermost-first
   order. To model "the whole warehouse" as a depth-0 non-header I set
   `inner[ROOT]=0`, and the kernel excluded it exactly as promised —
   but "inner representative" is loop-CSSA vocabulary; a domain-neutral
   name (or one line in ALGO.md) would have saved a re-read.
6. **Self-inflicted fact bug (recorded for honesty)**: my per-zone
   grouping walked SKUs ascending, so zone z2's slot list printed
   {s4, s3} (k2 before k3) and failed my own ordered comparison
   against the hand sets {s3, s4}; fixed by sorting the gathered slots
   into timeline order. The *kernel* was right both times; the census
   tables carry no per-zone order, order is the consumer's job.

## API/doc friction, briefly

- GOOD: the three kernels are small, pure, table-in/table-out, and
  every junk-tolerance rule (def id >= n_vars skipped, none_v rows
  skipped, short rows bounds-checked) is real — I pinned the
  no-delivery slot s9 and the never-arrived SKU k6 against exactly
  those rules.
- GOOD: the innermost-first order is now the documented stable order —
  my 8-zone tie-heavy layout (three depth-3 zones, two depth-2, three
  depth-1) matched [z2,z3,z6,z1,z5,z0,z4,z7] to the byte, on both
  compilers.
- BAD: the `(block,site)` doc sentence (wall 1), the const_value
  write-through (wall 3), and the domain vocabulary being the only key
  to `inner`/`nest` (wall 5).

## Scores (1-10)

- **Algorithms: 9** — one honest linear pass over the site stream
  (O(sites+vars) as stated), a linear mask sweep, and a stable
  O(H log H) header sort with the tie order spelled and honored.
  Everything matched the hand derivation exactly.
- **API design: 7** — clean flat-table discipline, `version_v`
  everywhere, `noexcept`, trivially testable pure kernels; minus for
  the const_value write-through and the input-shape doc/code mismatch.
- **Documentation: 6** — the source banners are exemplary (best in
  the repo so far, for my money); ALGO.md is a genuinely honest
  catalog with a useful "resolved" history; but the block_sites
  sentence misled me once, and the inner/nest vocabulary is
  compiler-only with no domain-neutral translation.

**Would I use it again?** Yes — this trio is exactly the "state the
pass once" discipline it advertises, and the fact that five documented
re-rolls of the same tables were killed by one kernel is visible in
how little there is to get wrong. I would read the source banner first
and ALGO.md second, keep the region masks' "live stock, not history"
semantics in a comment at the call site, and gate every const_value
read behind const_mask.
