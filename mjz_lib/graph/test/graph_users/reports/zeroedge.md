TASK ID: edgeless-1/1 (the "zeroedge" usage, the csr.hpp edgeless family)

# First-time-user report: the maintenance-mode ops dashboard over the edgeless family

## The task I was given

Act as a senior C++ engineer who has never used this library. Build "zeroedge":
the on-call dashboard of a 6-service mesh. The live registry is the service
graph; maintenance mode severs every service-to-service link but KEEPS the
registry (the node set). The dashboard must answer over the severed mesh —
islands (SCC analysis), restart wave order (toposort orders/waves), who is
reachable from whom (BFS walks / unreachable scan), who is whose single point
of command (dominators) — identically over BOTH an owning edgeless build
(make_edgeless_graph, the registry copy the dashboard owns) AND an edgeless
VIEW of the live registry (make_edgeless_view_of, no re-copy, the O(1) seat),
plus the degenerate sizes 0 and 1. Every fact hand-derived on paper first,
exit 0 iff all pins pass.

## What I read, in order

1. `graph/test/QUICKSTART.md` — the preamble, the CSR build, the callback rule.
2. `graph/test/ALGO.md` — grepped `### csr.hpp`, `### scc.hpp`, `### toposort.hpp`,
   `### search.hpp`, `### dom.hpp` and read those sections only.
3. The five headers themselves: `csr.hpp` (the edgeless family: edgeless_view_t,
   make_edgeless_graph, make_edgeless_view_of), `scc.hpp` (the components +
   condensation faces), `toposort.hpp` (the waves + orders), `search.hpp`
   (the BFS faces), `dom.hpp` (the dominators-from-entries + the forest).

## Scenario -> library mapping

| scenario step | library face used |
| --- | --- |
| the owning severed registry | `csr.hpp`: `make_edgeless_graph` (n kept, m collapsed to 0) |
| the view of the live registry | `csr.hpp`: `make_edgeless_view_of` (O(1), no re-copy) |
| shape checks over both | `node_count` / `edge_count` / `invariant` / `is_graph` |
| islands after the sever | `scc.hpp`: the components family over the edgeless build |
| restart order + waves | `toposort.hpp`: the acyclic orders + the waves face |
| reachability + unreachable scan | `search.hpp`: the BFS levels/parents faces |
| command structure | `dom.hpp`: the dominators-from-entries + the dominator forest |
| degenerate sizes | the same faces at n = 0 and n = 1 |

## The pinned facts ( 106 total , all PASS )

- the live baseline ( before maintenance ): 4 islands, exactly one cyclic,
  the 3-member web/auth/cache circle; condensation = 4 nodes / 2 arcs.
- the owning build AND the view agree on every kernel: n = 6 / m = 0,
  every row empty, 6 singleton SCCs, order 0..5 in one wave, single-seed
  reach = the seed only, unreachable-from-web = the other five, idom from
  web = web alone ( the -1 sentinel elsewhere ), the all-entries idom = self.
- the condensation of the edgeless graph is the edgeless shape again
  ( 6 nodes, 0 arcs ) — the round-trip the dashboard leans on.
- the view preserves the registry ( node_count stays 6 ) while collapsing
  the arcs ( edge_count 6 -> 0 ) and never touches the live graph.
- constexpr replay: the same tables static_asserted at compile time.

## The honest frictions ( all three are doc-side, none is a bug )

1. `calculate_dominators_from_entries(iota-view, graph)` does NOT compile
   although the entries concept is satisfied — the kernel feeds the range
   straight into `std::vector::insert`, which wants legacy input iterators.
   Materialize the entries into a `std::vector` first (the workaround used).
   A requires-clause that passes while instantiation dies is the lying-
   clause shape the catalog already warns about elsewhere.
2. kernels whose parameters never mention `version_v` cannot deduce it —
   spell `<version_t{}>` at the call site (the BFS, the dominators, the
   forest builder). ALGO.md says this once; it should say it per family.
3. the BFS edge callbacks receive `edge_id_t<version_v>` which has NO
   default template argument — a generic lambda (`[](auto &&)`), not
   `edge_id_t<>`, is the spelling that survives.

## Verdict

Yes, I would use it again. The edgeless family is the smallest API in the
lib and it composed with every downstream kernel exactly as the catalog
promised — the owning build and the view answered identically down to the
condensation round-trip, the O(1) view really is allocation-free, and the
degenerate sizes were pinned without surprises. The frictions are the three
doc-side traps above; none of them cost more than a recompile.
