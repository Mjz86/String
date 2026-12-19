# UX report — opt "abstract family" (task 2-d)

Tester: contextless first-time user. Only the six assigned headers (+ the
include chains they pull in: `opt/base.hpp`, `opt/use_lists.hpp`,
`graph/csr.hpp`, `graph/scc.hpp`, `mjz_lib/uintN.hpp`, `releasers.hpp`,
`versions.hpp`, …) were read. No tests, no docs, no web.

Driver: `/tmp/ux_opt_abstract.cpp` → `#include
"…/mjz_lib/test_users/ux/usage_opt_abstract.hpp"` + `int main(){return
ux_opt_abstract();}`. Command: `g++ -std=c++2a -O2 -g -w /tmp/ux_opt_abstract.cpp
-o /tmp/ux_opt_abstract && /tmp/ux_opt_abstract`.

**Final result: 85/85 checks passed, 0 failed, exit code 0.** (~7.4 s
compile.) Two-TU safety also verified (header included from two TUs in one
binary, links, both run 85/85). The usage header compiled on the FIRST
attempt — but only after pre-tracing the callback contracts on paper (see
pitfall P1/P2 below); three deliberate wrong-spelling probes afterwards
confirmed the traps that would have cost a real first-timer iterations.

## Per-face UX table

| Face (header) | Where found | Call spelling inferable from header? | Had to try | Verdict |
|---|---|---|---|---|
| `iv_t` + default TOP shape (interval.hpp:57) | top of file | yes — aggregate `{lo,hi,bot}` with the field comments right there | nothing | easy |
| `iv_equal` (interval.hpp:61) | free fns below struct | yes, plain `(const iv_t&, const iv_t&)` | nothing | easy |
| `iv_join` hull (interval.hpp:64) | same | yes | nothing | easy |
| `iv_narrow` in-place meet (interval.hpp:74) | same | yes — but MUTATES `old` (in-out param); the "keeps old on empty / skips bot operands" contract is in prose only | read prose twice to hand-compute expectations | ok |
| `iv_excludes_zero/-1/min` (interval.hpp:84-92) | same | yes | nothing | easy |
| `ai_result_t<version_v>` (ai.hpp:32) | top of file | struct is self-describing EXCEPT the `entry` vs `exit_` asymmetry | guessed `.exit` first on paper, corrected by re-reading | ok |
| `solve_forward<ver,CB>(nb,nv,preds,widen_at,entry_block,plain_cap,widen_cap,narrow_rounds,cb)` (ai.hpp:66) | one declaration, 9 positional params | partially: param list explicit; the **CB contract is prose-only** (interval.hpp:47-53), no concepts/requires on CB | hand-traced the driver loop to learn `phi_join` receives `exit_.data()` as `iv_t*`, `st` as `std::vector<iv_t>&`; callback methods must be `const` (see P5) | hard |
| `edge_state_at<ver,CB>(R,nv,p,b,cb)` (ai.hpp:49) | next to `ai_result_t` | yes; `version_v` is deduced from `R` so plain call works (verified) | nothing | easy |
| `soft_edge_t{h,q}` (ipa.hpp:43) | top of file | yes | nothing | easy |
| `calculate_live_params(eligible,softs,alive)` (ipa.hpp:54) | after the prose | yes-ish: `eligible`/`softs` are generic `auto&`, the row shapes only from comments | container shape is a guess: `vector<vector<vector<soft_edge_t>>>` for softs, `alive` is an IN-OUT param seeded with hard roots | ok |
| `calculate_call_site_census(site_rows, n_callees)` → `ipa_census_t` (ipa.hpp:141-151) | after prose | yes; result rows read via `.range()[g]` (CSR view) | had to trust "BEGIN offsets only" note (nodes_index had its sentinel popped) | ok |
| `refine_by_keys(span<const uint64_t>, cand, rep&)` (equi.hpp:50) | the only face in the file | yes; pleasant surprise: a raw `std::vector<uint64_t>` converts implicitly to the span param (verified) | nothing | easy |
| `constraint_inf<ver,dist_t>()` (constraints.hpp:44) | top | yes — but `dist_t` has no default, both template args must be spelled | nothing | easy |
| `calculate_difference_constraint_bounds<ver,dist_t>(forest, weight_of_edge)` (constraints.hpp:70) | middle of file | partially: requires-clause IS written (noexcept + convertible_to + signed_integral) but `version_v` has **no default here** (unlike siblings) and `dist_t` is not deducible; forest builder lives in the PARENT namespace | `<mjz::version_t{}, int64_t>` must be written by hand; `noexcept` on the weight lambda is mandatory; `make_basic_forest` had to be hunted in graph/csr.hpp | painful |
| `calculate_difference_constraint_bounds_checked<ver,dist_t>(forest, wcb, wit*)` (constraints.hpp:221) | right below | yes (3rd param default nullptr) | nothing once the main face worked | easy |
| `check_exactness(m,s,D)` / `check_candidate(m,s,D)` (divcert.hpp:60/87) | top | yes — plain values in, bool out; version default present | nothing (hand-derived the Granlund-Montgomery numbers `0xAAAA..AB/s=65/D=3`, `0x6666..67/s=65/D=5` from the stated theorem) | easy |

## Pitfalls hit (the valuable output)

- **P1 — the callback contract is prose, not code (ai.hpp / interval.hpp:47-53).**
  `solve_forward` accepts any `CB`; the four required methods
  (`entry_top(st)`, `refine_edge(p,b,st)`, `phi_join(b,st,exits,nv)`,
  `transfer(b,st)`) exist only in a comment block in *interval.hpp*, a file
  you might not even open if you started from ai.hpp. Signatures had to be
  reverse-engineered from the driver body (ai.hpp:96/104-106/137). Wrong
  guesses surface as deep template errors, not concept failures. Fix that
  worked: implement all four as `const` members taking
  `std::vector<iv_t>&` / `const iv_t*`.
- **P2 — comment namespaces do not exist.** Every header's prose refers to
  `iv_ns`, `ai_ns`, `ipa_ns`, `equi_ns`, `divcert_ns` (interval.hpp:33-34,
  ipa.hpp:34, equi.hpp:33-34, divcert.hpp:34) but the real namespace is flat
  `mjz::graph_ns::opt_ns`. Probe `mjz::graph_ns::opt_ns::iv_ns::iv_join` →
  `'iv_ns' has not been declared`. Fix: ignore the prose namespaces.
- **P3 — `uintlen_t` is not visible through the opt_ns using-directive.**
  `using namespace mjz::graph_ns::opt_ns;` then `std::vector<uintlen_t>` →
  `'uintlen_t' was not declared in this scope` (it lives in `mjz`,
  releasers.hpp:88; using-directives are not transitive). Fix: spell
  `mjz::uintlen_t` (or also `using namespace mjz;`).
- **P4 — `calculate_difference_constraint_bounds` takes TWO explicit template
  args (constraints.hpp:70-71).** Unlike `solve_forward`/`refine_by_keys`/
  `check_exactness` (defaulted version) it has **no default `version_v`**,
  and `dist_t` appears only in the return type so it is never deduced.
  Probe without args → `no matching function`. Fix:
  `calculate_difference_constraint_bounds<mjz::version_t{}, int64_t>(…)`.
- **P5 — the weight callback must be `noexcept` (constraints.hpp:75-77).**
  A plain lambda `[](mjz::uintlen_t i){ return w[i]; }` fails the
  requires-clause with a long "constraints not satisfied" note that never
  says the word *noexcept*. Fix: `[](mjz::uintlen_t i) noexcept -> int64_t`.
- **P6 — driver callbacks run on a `const CB&` (ai.hpp:52/70).** Non-const
  member functions fail at ai.hpp:104 with `passing 'const t::cb_t' as
  'this' argument discards qualifiers`. Fix: every callback method `const`.
- **P7 — `ai_result_t` field-name asymmetry: `.entry` vs `.exit_`**
  (ai.hpp:33-34). Trailing underscore on exactly one of the twin tables;
  guessing `.exit` costs one compile. Fix: read the struct literally.
- **P8 — the constraint forest builder is a cross-namespace hop.**
  constraints.hpp consumes `basic_forest_t` but exports no builder; the
  maker (`make_basic_forest`, graph/csr.hpp:667) lives in the PARENT
  namespace `mjz::graph_ns`. It IS reachable through constraints.hpp's own
  include chain (csr.hpp:26 via base.hpp), but only if you know to hunt for
  it there. Edge weights are keyed by the flat edge INDEX in row-major order
  — the row order you feed `make_basic_forest` defines the callback's indices.
- **P9 — CSR result rows are BEGIN-offsets-only** (ipa.hpp:173/204
  `nodes_index.pop_back()`). Any manual `nodes_index[g+1]` arithmetic on
  `sites_of`/`callers_of` is wrong at the last row; `.range()[g]` handles
  it. Fix: always read rows through `.range()`.
- **P10 — `version_t{}` as a class-type NTTP.** The family passes versions
  pervasively (e.g. ipa.hpp:145 `traversal_result_t<version_t{}>`); a
  first-timer must discover that the way to name a version is writing
  `mjz::version_t{}` (or a `constexpr` variable) inside the angle brackets.
  Not painful once known, undiscoverable from the headers alone.

## What went smoothly

- Standalone includes are TRUE relative paths — including any one of the six
  headers from an arbitrary directory works with **zero -I flags** (verified
  from `/tmp`).
- `pair_t` results behave like `std::pair` (`.first/.second` +
  structured bindings) — used for `(bounds, witness)`.
- equi's `std::span<const uint64_t>` param accepts a raw vector implicitly.
- `edge_state_at`'s `version_v` deduces from the result argument — plain
  call compiles.
- Junk tolerance is real and observable: `edge_state_at` junk `p` → TOP row
  (bot stays false); census out-of-window callee grouped nowhere; ipa junk
  soft-edge target treated as non-candidate (alive).

## Compile/run ledger

1. `g++ -std=c++2a -O2 -g -w /tmp/ux_opt_abstract.cpp -o /tmp/ux_opt_abstract
   && /tmp/ux_opt_abstract` → **compile OK, 85/85 PASS, 0 FAIL, exit 0**.
2. Two-TU link check (header included from 2 TUs) → OK, 170 PASS lines, no ODR.
3. Probe builds (deliberate wrong spellings) recorded above as P2-P6.

Check inventory: interval 25, ai/solve_forward+edge_state_at 12 (incl. nb=0
degenerate + junk-p degenerate), ai widening/give-up 5, ipa live-params 6
(incl. empty program, junk target, non-callee), ipa census 8 (incl. empty +
junk callee), equi 5 (incl. empty + all-retired), constraints 9 (incl. empty
forest, singleton, self-loop, 2-cycle, checked variant), divcert 15
(incl. D=0, s=128, under-shoot, m=0, s<64, semantic spot-checks vs native
128-bit division incl. n=2^63-1).
