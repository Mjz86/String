# UX report — "shipnet", a shipping-day max-flow/min-cut analyzer (`usage_shipnet.hpp`)

First-time user of `mjz::graph_ns`. Task: one warehouse (source), 2 hubs,
4 retailers (one of them the single exit/sink), 9 capacitated daily arcs.
Compute the max daily flow, verify per-arc capacities + flow conservation at
every interior node (my own check), the minimum s-t cut — verified against
max-flow/min-cut duality AND against my own brute-force enumeration of all
2^(7−2) = 32 small s-t cuts — plus a storm configuration (one arc's capacity
cut, WH→HubA 20 → 6) with the new max flow. Both expected values were
hand-derived in comments BEFORE any library call. Build: the exact gate line
`g++ -std=c++2a -O0 -Wall -Wextra -I <repo>/mjz_lib /tmp/ux_shipnet_tu.cpp
-o /tmp/ux_shipnet` (g++ 14.2, TU = my header + `int main(){return
run_shipnet();}`). Final state: **compiles with 0 bytes on stderr (zero
warnings), exit 0, 21 [PASS] / 0 [FAIL]** — and it did so on the **first**
compile attempt (~2.4 s at -O0; the `flow.hpp` chain is light:
`csr.hpp → base.hpp → releasers.hpp/ring.hpp/optional_ref.hpp`, no
`algo.hpp` mega-pull and none of the `uintN.hpp` ABI notes the gitdag round
hit).

## How I found the faces (what I actually read, in order)

1. `QUICKSTART.md` (the instructed entry, 72 lines): preamble
   (`using namespace mjz; using namespace mjz::graph_ns;`), the
   rows-of-successors → `make_basic_forest` model, the callback rule
   ("kernels are callback-driven and the callbacks must be noexcept"), and
   the honest warnings (`.range()` views capture the CSR → name the
   variable; builders copy rows verbatim).
2. Grepped `ALGO.md` for the flow section (`### opt/flow.hpp`, line 3045).
   It is a *catalog*, not a manual — but a good one: it named the two
   result structs with their line numbers and contents
   (`max_flow_result_t` (line 59): flow value, per-input-edge **net** flow,
   min-cut source side; `st_min_cut_result_t` (line 309): cut weight,
   source side, sorted crossing input edge ids), the `flow_cap_c` concept
   (line 68: unsigned integral or the fixed-width uintN types), the four
   kernel faces (`calculate_maximum_flow_events`, `calculate_st_min_cut_events`
   and their range twins), and the semantics that mattered for verification
   ("net per-edge flow = capacity(i) − headroom(2i)", value derived
   independently from the residual, `weight == flow` pinned by the fuzzer).
3. Read `graph/opt/flow.hpp` in full (570 lines) — unavoidable, because
   ALGO.md gives no signatures: argument order `(source, sink, graph,
   caps)`, the `version_v` NTTP, and the namespace all live only there.
4. Targeted reads around the family: `csr.hpp` (`make_basic_forest`,
   `edge_id_t{index,from,to}`, `get_edge_from/get_edge_to`, `edge_range`),
   `base.hpp` (`usable_range_exact_c` = random-access + sized, so
   `std::vector<uint32_t>` caps qualify), `versions.hpp` (what `version_t{}`
   is), plus `graph_fuzz/flow/s48_flow_family.hpp` (the idiomatic call
   spelling — it passes the version NTTP explicitly, e.g.
   `calculate_maximum_flow<pi_version_v>(s, t, g, caps)`) and one prior user
   file for style.

## Friction (chronological, honest)

1. **The QUICKSTART preamble does not reach the flow faces.** Following the
   entry doc verbatim (`using namespace mjz::graph_ns;`) and calling
   `calculate_maximum_flow(...)` does not compile. I probed exactly that:
   ```
   probe1.cpp:9:12: error: 'calculate_maximum_flow' was not declared in this
   scope; did you mean 'mjz::graph_ns::opt_ns::calculate_maximum_flow'?
   ```
   The whole `opt/` family (~55 headers: flow, mst, matching, dijkstra…)
   hides in the nested `mjz::graph_ns::opt_ns`, and neither QUICKSTART nor
   the ALGO.md section header says so. To the compiler's credit the "did
   you mean" hint names the right thing — one alias
   (`namespace go = mjz::graph_ns::opt_ns;`) fixes it. This is the single
   biggest gap between the 40-line entry doc and first use.
2. **ALGO.md has no signatures.** Argument order, the `auto&&` callback
   positions, the explicit-NTTP spelling, and the include path all had to be
   read out of `flow.hpp`. The catalog entry even documents struct members
   by *line number* ("line 59", "line 309") — useful as a map, useless as
   an API reference. (The include is `#include "graph/opt/flow.hpp"`,
   inferred from the `### opt/flow.hpp` heading + the repo layout.)
3. **The `version_t` NTTP is undocumented in the entry doc.** QUICKSTART
   never mentions it; I copied `calculate_maximum_flow_events<mjz::version_t{}>`
   from the fuzzer. Later probe: the version **is deducible** from the CSR
   argument (`go::calculate_maximum_flow(0, 6, net, caps)` compiles), and
   `traversal_result_t<>` now has its default back — but a first-timer has
   no way to know either without opening headers.
4. **The noexcept wall.** QUICKSTART's callback rule warned me, so my
   capacity/augmentation lambdas were `noexcept` on the first try. I probed
   the failure anyway — dropping `noexcept` gives:
   ```
   error: no matching function for call to
   'calculate_maximum_flow_events<mjz::version_t(...)>'
   ... note: candidate: ... requires requires(mjz::uintlen_t edge_index)
   {{(capacity_of_edge)(+edge_index)}noexcept; ...}
   ```
   i.e. the reason is buried inside a re-printed requires-clause; nothing
   says "your callback must be noexcept" in plain words. Without the
   QUICKSTART warning this would have cost me 10+ minutes of template
   archaeology.
5. **Small vocab wobble:** the same thing is called `cut_side` in
   `max_flow_result_t` but `source_side` in `st_min_cut_result_t` (two
   structs, one header); and the requires-clause's `capacity_of_edge(+edge_index)`
   unary `+` is cryptic until you read `edge_id_t::operator+` and realize
   it is a normalization no-op for the index type. Neither cost real time.

## What was genuinely smooth

- `make_basic_forest` took my `std::vector<std::vector<uintlen_t>>` rows
  with zero ceremony, and `is_graph()`/`is_canon_graph()` let the program
  prove its own input before computing — I also pinned the edge-id ↔ table
  mapping via `get_edge_from/get_edge_to`, which the per-edge results make
  essential (all outputs are by *input edge id*, and ids are row-major).
- The 25-line banner comment at the top of `flow.hpp` is a real spec: the
  2i/2i^1 residual arc-pair model, "the client's graph is the CAPACITY
  graph", parallel arcs legal, undirected convention, and the width
  warning ("flow VALUE is at most the sum of capacities leaving the
  source — pick a width where that sum fits").
- The **result structs carry everything an independent verifier needs**:
  per-input-edge net flow (my conservation + capacity audit ran straight
  off it), the min-cut source side (my saturated-crossing / no-back-flow
  certificate), and a sorted cut-edge id list. I wrote my conservation
  check, my cut certificate, and the full 32-cut brute force without ever
  touching library internals — exactly the right boundary.
- **Every prediction held on the first run.** Hand-derived 28 (config A)
  and 21 (config B) both matched; the deterministic cut sides
  ({WH,HubA,HubB,Depot} and {WH,HubB}) matched the saturation argument
  exactly, cut arc sums 8+9+11=28 and 6+6+9=21 matched, the duality held,
  and my brute force agreed on the min value *and* the tie count (2
  min cuts in both configs). The augmentation-event stream summing to the
  flow value is a nice free invariant (it is Dinic's blocking-flow paths).
- All four public faces (events + range × flow + cut) compiled and agreed
  with each other and with my hand math — one program, no inconsistencies.

## Dead ends

- None serious. I skimmed `calculate_min_cost_flow*` (same header) — not
  needed for this scenario. Worth noting for the next user: ALGO.md honestly
  flags that the residual build has **no junk-target guard** (a
  `get_edge_to(e) >= n` edge indexes out of bounds) — my graph is clean so
  it cannot bite here, but it is a real contract the docs ask you to keep.

## Time accounting (honest)

~20 minutes of reading before writing a line (QUICKSTART 2 min, ALGO.md
flow section 3 min, `flow.hpp` full read 8–10 min, targeted `csr.hpp`/
`base.hpp`/`versions.hpp` greps 5 min), then the program — with the
hand-derivation comments — compiled clean on the **first** attempt and
passed all 21 facts on the first run. Estimated for a docs-only user who
skips the header read: 30–45 min and 3–5 compile iterations (namespace
error, argument order, version NTTP, the noexcept wall).

## Verdict

Yes — I would use this library again for flow work, and I would trust its
answers: the two faces, the result payloads, and the determinism story were
exactly what a verification-minded user needs, and everything it reported
was independently reproducible by hand and by brute force. The entry-point
docs are the weak layer: the QUICKSTART namespace preamble is wrong-by-
omission for the entire `opt_ns` family, and ALGO.md documents signatures
by line number instead of writing them out, so the real manual is the
header's own (excellent) banner comment. Fix the preamble to mention
`mjz::graph_ns::opt_ns` and paste the four flow-face signatures into the
catalog entry, and the first 30 minutes of my session would have been
about 5.
