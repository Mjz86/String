# agent_b ( THE GUILD ALMANAC ) -- the lib post-mortem

## THE EXPERIENCE
- Smooth: the three-beat rows -> make_basic_forest -> kernel -> structured-binding pair_t (`auto [dyes, vats]`, `auto [order, waves]`) held in all four games; make_basic_forest swallowed vector<vector> with zero ceremony; toposort's `_components` wrapper hid its 7-callback `_events` core entirely; the uintlen_t(-1) sentinel (toposort-blocked, dominator-dark, BFS root-parent) was consistent across headers, so lore learned once transferred -- though kilnorder's blocked-count leans on a one-line comment inside the kernel ("uintlen_t(-1) for leftover cycles") that is the only doc of that contract.
- Friction, sparkfall: one hand-rolled `noop` lambda passed to all three callback slots, plus four pre-init buffers (`level.assign(n,0)`, `parent.assign(n,0)`, `order(n,0)`, `entries{entry}`) whose contracts live only in parameter prefixes (zero_init_/uninit_) -- miss the zeroing and level!=0 silently doubles as the visited bit.
- Friction, gatehold: the single-entry dominator overload demands a caller-built inverse forest (`make_basic_forest` + `make_basic_inv_forest` by hand); the one-forest variant (from_entries) hides inside a virtual-root remap; dyeveil pre-normalized every arc to min->max so `make_basic_undirect_forest_from_directed` would not double it -- "the builder symmetrizes" is the missing doc reappearing as a call-site comment.
- My own read: signatures inferable, docs essentially absent -- the requires-clauses are the only statement of callback contracts (genuinely informative once you know to look there); BFS's zero_init_/uninit_ prefixes were the best self-documenting names in the lib; every call site carries `<version_t{}>`, never explained in the five headers this lane rode.
- csr.hpp is the hardest read: playful dense naming (get_toes_of, batchy_range, cyclic_range) and ~40 members burying the three a user needs (edges, nodes_index, range()); each game opened with its own "lib lore" header comment -- the users became the docs.
- All four re-run the kernel twice per frame (step, then render) rather than cache -- cheap enough that re-deriving beat plumbing, the right call at this scale.

## FIX-BORN vs MAIN-BORN
- color.hpp reads main-born modern: version_t + usable_index_range_c concepts, views-composed builders (build_interference_undirected_graph is pure std::views), requires-clause callbacks, color_graph_greedy as a thin iota-order wrapper.
- toposort_acyclic.hpp: a modern 7-callback events core, but the `_components`/`_waves` wrappers exist only to stuff dummies -- an ergonomic-retrofit tell; wave_que moonlighting as in-degree storage via subspan is dense hand-optimization.
- search_breadth_first.hpp is transitional: modern mutable_index_range_c constraints draped over an older caller-owned-buffer kernel shape (pre-init contracts, lib-internal dummy_lambda_t, and no callback-free overload -- so sparkfall wrote its own).
- dom_dominators.hpp wears modern clothes over the oldest heart: an MJZ_DEPRECATED_R SCC-fixpoint ancestor kept in-file, hand-rolled iterative DFS with the call stack aliased onto the DSU label array ("lifetimes dont overlap"), ret grown to 8N then shrunk, 10+ accreted overloads.

## MEMORY ACCESS
- Per frame each game walks: bool arrays -> vector<vector> rows (N heap blocks plus per-edge push_backs) -> make_basic_forest (a sizes pass then a fill pass, two fresh vectors) -> kernel result vectors (dominators peaks at 8N inside ret; toposort allocates 2N+1) -- and the whole chain runs twice per frame.
- At N=8..9 that is a few dozen tiny mallocs per frame -- noise beside the ~10 std::string rows the renderer concatenates; the lane was right to lean on "just re-run it", and it kept state trivially copyable and the 300-script fuzz honest.
- What hurts at scale: the vector<vector> staging (N allocations before the CSR even exists) and its double walk; a full CSR rebuild on every single edge toggle with no incremental or splice path; no scratch reuse across calls (kernels re-malloc their own buffers every call -- ironically BFS's caller-owned buffers are the reuse-friendly shape); dominators' 8N peak.
- The CSR substrate itself is the part that already scales: one flat edges array plus one offsets array, kernels iterating contiguous subranges.
- Verdict: fine, honestly fine, at guild scale; the first wall is rows-staging plus full rebuild, not any inner loop.

**THE ASK:** give every kernel the toposort treatment -- a no-callback, no-pre-init convenience overload that owns its buffers (BFS returning levels/parents outright, dominators building its own inverse forest), so no call site ever writes a noop lambda, a .assign(n,0) dance, or a double-forest build again.
