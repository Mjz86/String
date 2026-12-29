# agent_a ( THE FOUR FOLDS ) -- the lib post-mortem
## 1. THE EXPERIENCE
- smooth: the happy path is three lines -- make_basic_forest(rows), one kernel call, structured bindings on the pair_t returns (no std::pair conversion dance; they destructure identically) -- and pure deterministic kernels made the byte-identical replay facts free.
- smooth: kernel outputs were predictable enough that every game pins "hand-known kernel answers"; those facts now carry the contracts the headers never state.
- friction: each game hand-rolls a *_rows() vector<vector> from its own flat state every step (state -> ragged rows -> CSR, three representations); dyeshed even hand-symmetrizes the crown graph rather than dig make_basic_undirect_forest_from_directed out of csr.hpp's overload pile.
- friction: the dummy-lambda dance -- cascade feeds 7 callbacks (5 dummy), firebreak 3/3 dummy; the lib itself re-declares its own `auto dummy = [](auto&&...)...` four separate times in toposort_acyclic.hpp instead of exporting one.
- friction: the contracts live in the games, not the headers -- -1 = jammed, level 0 = safe, entry idom == entry, unreachable idom == -1 are all pinned by tests; my fresh read found one terse inline comment per header at best, and wardkeep's succ/pred forests share a type, so swapping them compiles and lies.
- friction: the callback protocol shifts per kernel (bool early-exit vs void vs none), and all four games spell `<version_t{}>` explicitly though every default covers it -- confidence noise from an alien parameter.
- my own header read: csr.hpp is ~1350 lines of view-piping with near-zero prose; get_row_of / get_toes_of / range() are three names for one thing; the requires-clauses (`{ early_exit == bool(node_entry_event(+node_index)) } noexcept`) take real decoding to learn a callback's shape.

## 2. FIX-BORN vs MAIN-BORN
- toposort_acyclic: the main line, newest feel -- a 7-callback early-exit protocol with a requires-block spelling out every contract, span-typed wave views, and a convenience layer stacked on top; its single wave_que (2n+1) sliced into in_degree scratch is fix-era polish.
- color: modern and the cleanest face -- concepts on the order range, an iota default, pair_t return, no callbacks; the color<<1|availability bit-packing is a performance-fix rewrite wearing zero comments.
- search_breadth_first: the oldest protocol -- void callbacks (no early exit), zero_init_/uninit_ parameter naming, caller allocates all scratch, and no levels-only convenience wrapper.
- dom_dominators: oldest core in modern dress -- void out-param + return-value overload pair, an MJZ_DEPRECATED_R SCC relic, the defensive `please_dont_emit_realloc` block; dressed up by one-vector bump allocation (8n in a single ret) and ranges-built virtual roots.

## 3. MEMORY ACCESS
- per step the games pay: V small heap vectors for rows (push_back regrowth, up to 3 allocs each), make_basic_forest's sizes-pass plus two fresh allocations, then kernel scratch (1-3 more); wardkeep pays double -- forest.make_inv() rebuilds a second CSR every call.
- the CSR core itself is exemplary once built: contiguous edges + nodes_index, toposort carving in_degree from one allocation, dominators bump-allocating eight arrays into one -- locality is not the problem.
- the games even re-run the identical call 3-7x per frame (outcome / render / digest) with zero caching -- a fair verdict on perceived cost, and correct at this scale.
- verdict: fine for small live graphs (V <= ~100, keypress cadence) -- the rebuild is O(V+E) like the kernel itself, microseconds absolute. What hurts at scale: V allocations per step, the triple representation change, no builder or incremental rebind (one wall toggle rebuilds firebreak's whole 70-node graph); fill_basic_forest and span-backed basic_forest_t could reuse buffers zero-copy, but nothing surfaces them to a row-builder.

## 4. THE ONE ASK
- a documented convenience tier over the four kernels: rows-or-builder in, results out, no dummy callbacks, make_inv hidden, and the sentinel contracts written down.
