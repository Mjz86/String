# agent_e ( THE FOUR CONSOLES ) -- the lib post-mortem

## 1. THE EXPERIENCE
- smooth : one idiom carried all four consoles -- build vector<vector<uintlen_t>> rows , make_basic_forest<version_t{}>(rows) , call the kernel , structured-bind the pair_t . value returns everywhere , no out-params , one mental template reused four times .
- friction : every step re-derives rows from the dense matrix by hand ( ech_price / egl_price / epg_build / ect_price ) ; the lib HAS builders ( make_basic_undirect_forest_from_directed , build_interference_undirected_graph ) but nothing made them discoverable , so each game wrote its own adapter .
- conversion dances : A* answers in EDGE indices , so pigeon keeps a private et[] edge-to-to table to re-read its own route ; its weights must be hand-flattened into one CSR-ordered vector ; citadel must supply pred CSR , so it pays forest.make_inv() every keystroke .
- the event kernels ( 7 mandatory callbacks in toposort , 6 in dijkstra ) went untouched -- all four games retreated to the dummy-lambda wrappers . the callback contracts read author-facing ; the wrappers are the real user face .
- my own read of the headers : docs are near-zero . which half of the pair_t is the count , why "components" , what -1 means -- all learned from bodies ( toposort 's lone comment gives the -1 law ) . color.hpp 's in-band ( color<<1 | free-bit ) encoding and csr.hpp 's ~50 overlapping accessors ( range vs edge_range vs get_row_of vs toes_of_transform ) leave the front door unmarked .
- version_t{} is cargo-culted at every call site though it is the default -- nothing explains what a version IS , so users paste the incantation . A* 's empty return conflates "entry==exit" and "unreachable" ; the games had to pin that by experiment .
- citadel 's ect_depth guards its idom-chain walk ( d < n ) because no invariant ( "idom[v]==v only at the gate" ) is written down -- users defending against undocumented promises .

## 2. FIX-BORN vs MAIN-BORN
- modern ( fix-born ) : color.hpp + toposort_acyclic.hpp -- version_t leads every signature , requires-clauses spell out each callback contract via the +arg probe idiom , ranges/views pipelines ( build_interference_undirected_graph ) , order taken as a constrained R&& , value returns .
- older ( main-born ) : calculate_A_start_path -- a hand-rolled calloc + std::align arena , reinterpret_casts , an xor_inf proxy , CONSTEVAL-branched alloc/dealloc , and the name itself ( "A_start" , not A* ) . constexpr retrofit scars show , but the shape is memory-golf , not interface design .
- also older : dom_dominators.hpp 's core -- out-param ret bump-allocating 8n ints with "please_dont_emit_realloc" asserts , explicit-call-stack DFS , and a deprecated sibling ( calculate_dominators_given_sorted_sccs_from_entry ) ; though its _from_entries_pred / virtual-root views overloads are clearly later strata .
- the tells : requires-clauses + views + value semantics = new stratum ; raw arenas + out-params + deprecation markers = old .

## 3. MEMORY ACCESS
- per keystroke frame : n^2 matrix scan -> n heap rows ( vector<vector> is the anti-CSR : one block per node , pointer-chased ) -> make_basic_forest walks the rows twice ( sizes , fill ) and copies every edge into flat CSR -> citadel 's make_inv copies them again . kernels then allocate their own work : toposort one 2n+1 vector , dominators 8n reserved , color one vector , A* packs dist+path into a single calloc block .
- verdict at game scale : honestly fine . 12-64 nodes , <= ~224 edges , a few dozen small allocations and ~2-3x edge traffic per key -- microseconds , invisible next to a 2KB frame ; and the stateless recompute is exactly what made the oracle-vs-kernel fuzz harnesses trivial . a correctness win , not merely tolerable .
- what hurts at scale : the n^2 dense scan , the vector<vector> staging , the make_inv round-trip , and zero scratch reuse -- every call re-materializes the whole graph ( filter_edges / compress_nodes are copy-based too ) , so a 1e6-edge graph pays a full rebuild per update with no incremental toggle or in-place patch .

## 4. THE ONE ASK
- document the front door : one comment per kernel naming the returned pair , the uintlen_t(-1) sentinels and the input rules ( symmetric rows for color , a dominators entry that builds its own inverse ) -- this lane learned the library by reading its bodies , and that should not be the only tutorial .
