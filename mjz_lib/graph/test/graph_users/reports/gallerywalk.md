# UX usage — gallerywalk: honest first-time-user report

**Who**: competent C++20 dev, using `mjz::graph_ns` for the FIRST time.
**Task**: the museum redesign — 8 halls (one entrance, one exit, one
staff-only unreachable hall, and a popular pair `2 <-> 5` wired as a
x9 feedback loop), visitor counts per hall and per transition. The
audio tour must lay out the halls HOT-FIRST in trace chains.
Kernels: `calculate_block_frequencies` (the saturating fixpoint — pin
that the popular pair's frequency stops growing AT the cap),
`calculate_block_layout` (greedy weighted chains, hot-first),
`calculate_reverse_postorder` (RPO of the corridor graph, hand-walked
DFS), `calculate_trace_layout` (the trace chains). Hand-derive
everything FIRST, cross-check with my own naive capped propagation,
pin every fact.
**Deliverable**: `../usage_gallerywalk.hpp`, entry `run_gallerywalk()`
(returns failure count; 0 = all pins verified).

**Build**: g++ (Debian 14.2.0-19) 14.2, `-std=c++2a -O1 -Wall -Wextra
-I mjz_lib`, TU = `#include "graph/test/graph_users/usage_gallerywalk.hpp"`
+ trivial main. **Zero warnings** (stderr log: 0 bytes). Compile ~3.2 s.
Runs, exit 0, **24/24 facts [PASS]**, deterministic across repeated
runs (byte-identical).

## The pinned facts (all PASS on the gate run)

| # | fact | status |
|---|---|---|
| G0 | build: 8 halls, 11 corridors, `is_graph()` | PASS |
| G1 | own arc scan: flat arc id lands row-major, endpoints == my design (so my multiplier/transition tables are keyed correctly) | PASS |
| F1 | exact frequencies == hand table `[100,100,4000,100,200,4000,0,4000]` | PASS |
| F2 | library fixpoint == my own capped Jacobi rounds (own saturating add/mul) | PASS |
| F3 | my rounds ratchet hall 2: 0,100,200,1100,2000,4000,... — grows past 200 and 2000 BELOW the cap, then STOPS AT the cap (8 rounds) | PASS |
| F4 | saturation pinned: the popular pair lands exactly at cap 4000, no hall exceeds it | PASS |
| F5 | the unreachable staff hall stays 0 | PASS |
| F6 | the cool branch stays exact below the cap (Sculpture 100, Cafe 200) | PASS |
| L0 | exact hot-first layout == hand trace `[2,5,7,4,0,1,3,6]` | PASS |
| L1 | the layout places all 8 halls exactly once | PASS |
| L2 | hot-first: the popular pair opens the floor plan (`[2,5,7]` first) | PASS |
| L3 | the tail keeps seed order (0,1,3 ascending; unreachable hall last) | PASS |
| L4 | library layout == my own greedy replay | PASS |
| R0 | exact RPO == hand-walked DFS `[0,1,3,4,2,5,7]` | PASS |
| R1 | RPO covers exactly the 7 reachable halls, starts at the entrance | PASS |
| R2 | library RPO == my own recursive postorder replay | PASS |
| R3 | loop-header-first: 2 precedes 5, back edge 5->2 points backward | PASS |
| T0 | exact trace order == hand trace `[0,2,5,7,1,4,3]` | PASS |
| T1 | exact next[] == `[2,4,5,none,3,7,none,1]` (emission-successor rule), `none_v == uintlen_t(-1)` | PASS |
| T2 | hot-first chains: GrandHall→Impressionists→Modern→GiftShop; Picasso→Cafe | PASS |
| T3 | **the banner's "none_v at every chain end" does NOT hold delivered** — chain ends 7 and 4 carry next 1 and 3 | PASS |
| T4 | library order+next == my own replay | PASS |
| T5 | the score tiebreak at Picasso: Cafe (3800) beats Sculpture (3900) | PASS |
| T6 | trace order is a permutation of the RPO (same 7 halls, different walk) | PASS |

The saturation design worked exactly as intended: the pair `{2,5}` is
a x9 loop, so the unsaturated fixpoint is infinite — my own capped
rounds show hall 2 ratcheting 0→100→200→1100→2000→4000 and stopping
AT the cap, and the library's worklist fixpoint lands on the same
table. The library and my naive oracle agreed on every byte.

## What I tried first, and how I found the faces

1. **QUICKSTART.md first** (as instructed): the preamble, the CSR
   builder, the opt-namespace warning, the callback-noexcept rule.
   All immediately useful.
2. **Grepped ALGO.md** for `### opt/layout.hpp` and
   `### opt/layoutb.hpp`: per-kernel summaries, the fixpoint equation
   ("least fixpoint of freq = saturating sum over preds of
   freq*multiplier + entry_weight"), the layout tie-break rules, the
   RPO's slot-order contract, the trace-chain smallest-score rule.
   It's a reviewer's catalog, not a manual — but dense and accurate.
3. **Read the two headers themselves** (~200 lines each with
   banners): the real manuals. layoutb.hpp's banner states the
   saturation semantics ("values only grow and the cap bounds them")
   and the SUCC-arc keying of `edge_multiplier`; layout.hpp's banner
   states the RPO/trace contracts and — importantly — the `next[]`
   rule I later found to be wrong (see confusing parts).
4. **Read the sibling `usage_mailroute.hpp`** for the file shape:
   header guard, banner with hand-derived expectations, pin lambda,
   the unqualified using-lift at the bottom.
5. **Wrote a /tmp probe** and ran it BEFORE writing the deliverable:
   hand-derived everything first (frequencies with the ratchet, the
   chain layout, the RPO stack walk, the trace chains), then compared.
   Everything matched except `next[]` — the one genuine doc/code
   mismatch (below). Then I wrote the deliverable around the probe's
   verified behavior.

## Time-to-first-compiling-line

~15 minutes of reading before typing (QUICKSTART 2 min, ALGO.md
grep+sections 5 min, the two layout headers 5 min, mailroute + the CSR
`edge_id_t`/`make_basic_forest` digging 3 min). Probe take-1 hit the
missing `calculate_reachable_mask` wall (~4 min of typing). Probe
take-2 (own flood + all four kernels) **compiled and ran clean on the
first full attempt** and matched every hand derivation except `next[]`.
So ~22 minutes to the first compiling+running line. Total session to
a passing gate + this report: ~60 min.

## Smooth parts

- `make_basic_forest(rows)` + `is_graph()` is exactly the right build
  face; `get_edge_from/get_edge_to` let me pin the row-major arc-id
  alignment of my weight tables before trusting any keyed weight.
- **Template deduction everywhere**: `calculate_block_frequencies(...)`
  with a plain `std::vector<uintlen_t>` entry list and a `[&](const
  g::edge_id_t<> &e) noexcept -> uintlen_t` lambda — no `<>`, no
  explicit template arguments, nothing to spell out. The requires
  clauses even told me the callback arity.
- The **saturation contract is exactly as documented**: the cap stopped
  the x9 loop exactly where I hand-computed it (product cap then sum
  cap), and the worklist fixpoint == my naive Jacobi rounds to the byte.
- Determinism: the two tie-break rules (seeds by lower id, chain step
  by earliest CSR slot / smallest score with earliest slot) are stated
  in the banners and held exactly — my exact hand traces
  (`[2,5,7,4,0,1,3,6]`, `[0,1,3,4,2,5,7]`, `[0,2,5,7,1,4,3]`) pinned.
- `trace_layout_t{order, next}` returning flat vectors is the right
  shape; `none_v` is visible from `opt_ns` with the family using-line.

## Confusing parts (chronological, with exact errors)

- **The documented reach-mask builder does not exist.** layout.hpp's
  banner says `reach` is "cfg_ns::calculate_reachable_mask's output".
  I grepped: that kernel exists NOWHERE in the library (only the two
  banner mentions; opt/cfg.hpp's own banner says the flood was removed
  and "became a thin adapter ... living in the compiler tree").
  Compiling the probe as the banner suggests:
  ```
  error: 'calculate_reachable_mask' was not declared in this scope
  ```
  (no g++ "did you mean" rescue either). Workaround: my own flood fill
  — which conveniently doubles as my oracle. A one-line doc fix in the
  banner (point at the BFS kernel or say "client-supplied mask") would
  remove this entirely.
- **The one real doc/code mismatch — `next[]` at chain ends** (my only
  hand-derivation that FAILED). The banner of layout.hpp (and ALGO.md's
  summary) both say next[] is "none_v at every chain end". My
  hand-derived next from that reading was
  `[2,4,5,none,none,7,none,none]`. The delivered answer was
  `[2,4,5,none,3,7,none,1]`: the tail pass
  (`t.next[t.order[k]] = t.order[k+1]` for EVERY consecutive k) links
  chain ends to the NEXT CHAIN'S HEAD — 7 and 4 are chain ends yet
  carry next 1 and 3. Only the global tail and unreachable blocks get
  none_v. I re-read the code, re-derived, and pinned the delivered
  rule (T1/T3/T4 — my replay follows the code). It is deterministic
  and arguably useful ("where the tape continues"), but the banner and
  the catalog both state a rule the code does not implement.
- **Two input faces in one family**: `calculate_reverse_postorder` /
  `calculate_trace_layout` take raw rows (`const auto &succs_rows` —
  my `vector<vector<uintlen_t>>`), while
  `calculate_block_frequencies` / `calculate_block_layout` take the CSR
  forest (`const basic_forest_t<...> &`). Both worked, but as a
  first-timer I had to discover by reading signatures which "graph"
  object each kernel wants — an easy silent-wrong-shape hazard.
- **`edge_multiplier` is keyed on the SUCC arc id**, delivered through
  the pred walk + the bijection — the banner says so ("the multiplier
  is a SUCC edge id"), but a newcomer keying on pred arc ids would be
  silently wrong (both forests have the same arity). I pinned the
  row-major alignment via my own endpoint scan (G1) before trusting
  any keyed weight.
- **My own mistakes** (not the library's): the deliverable's first
  compile failed on a scoping slip of mine:
  ```
  error: 'reach_sorted' was not declared in this scope
  ```
  and my first chains display mis-aligned a chain-head flag (fixed;
  display-only, no pinned fact affected).
- Minor: ALGO.md flags "no version_t" for the two layout.hpp kernels
  while layoutb.hpp carries it — an inconsistency I noticed only
  because I read both banners side by side; no user-facing friction.
- Minor: `uintlen_t` is `uint64_t`, so printf needs `%llu` casts —
  I pre-cast from the start; not the library's fault.

## Honest verdict — would I use this library again?

Yes, for this class of problem. All four kernels matched my
hand-derived expectations exactly — the saturating fixpoint stopped
the x9 feedback loop precisely at the cap (the strongest check: my own
capped rounds and the library's worklist fixpoint agreed on every
value), the greedy chain layout put the popular pair first exactly as
traced, and the RPO matched my hand-walked DFS. The one broken promise
(`next[]` at chain ends) is real but bounded — a deterministic rule,
just not the documented one — and I only found it BECAUSE the
hand-derive-first discipline forced a concrete expectation. The costs
of entry are documentation, not capability: a dangling kernel
reference (`calculate_reachable_mask`) that sent me to g++ before
grep, the next[] mismatch, and the rows-vs-forest split input face.
I'd budget "read both headers end-to-end" (~10 min) before the first
line of user code; having done that, I would reach for this family
again without hesitation.

Score: **algorithms 9/10, API surface 7/10, docs/onboarding 5/10.**
