## THE ONE-COMMAND TEST DOOR ( the author 's own driver , the 50th session )

libtest/test.cpp -- the whole battery ( 18 suites , the kernel tests
+ the probes + the users ) + the full fuzz campaign ( the 156-seat
monolith , --iters/--seconds/--seed/--quiet the command line , the
debug + bounds lanes ON ) in ONE TU , ONE command :

  clang++ -std=c++2a -O2 -g -fconstexpr-steps=55555555 -march=native     -Wall -Wextra [ ...the warning list... ] -ferror-limit=30     -stdlib=libc++ -lstdc++ libtest/test.cpp -o libtest/test.exe

( the g++ spell : -fconstexpr-ops-limit , -fmax-errors , no -stdlib
faces . the memory notes : the one-TU face instantiates the whole lib
-- the author 's -O2 -g = a 162-MB binary , ~30min , 9.6GB peak ; -g1
( line tables only ) keeps the backtraces at a fraction of both . the
SPLIT door is the small-box lane : cmake -S mjz_lib/graph/test -B
mjz_lib/graph/test/build && cmake --build ... -j2 && ctest --test-dir
... -- 23 targets ( the fuzz seats in 4 chunks , the users root ,
each competition fleet , the suites in 4s , the knob-locked
test_users ) over THE STABLE PCH ( import_std_ + all_macors , the lib
NOT precompiled ) , the heavy TUs serialized behind each other ( the
chain -- -j2 never pairs two heavies ) ; measured on the 7-GB no-swap
box : the full clean build ~10min , the seat TUs under ~2GB each . )
the exit contract : 0 = the battery + the fuzz both clean .

# QUICKSTART -- the graph lib in 40 lines ( the eight-user round 's #1 ask )

the lib is header-only C++20 : ` g++ -std=c++2a -I <repo>/mjz_lib your.cpp ` .
every header also compiles STANDALONE with NO -I flags -- the includes
are true relative paths ( include what you need by its own path and any
TU anywhere sees it ) .
include what you need ( ` graph/csr.hpp` , ` graph/scc.hpp ` ,
` graph/toposort.hpp` , ` graph/search.hpp ` ... ) or the aggregate
` graph/alllib.hpp ` . the scalars ( ` uintlen_t` , ` version_t ` ,
` pair_t ` ) are re-exported into ` mjz::graph_ns ` , so this is the
whole preamble :

```cpp
using namespace mjz;          // the scalars
using namespace mjz::graph_ns; // the graph family
using namespace mjz::graph_ns::opt_ns; // the opt family (see below)
```

the LARGE headers are broken into composable family headers , each a
proper self-contained include : ssa.hpp is the aggregate of
` graph/ssa_phi_placement.hpp ` , ` graph/ssa_events.hpp ` ,
` graph/ssa_rename.hpp ` , ` graph/ssa_edge_class.hpp ` ,
` graph/ssa_copy_propagate.hpp ` and ` graph/ssa_live.hpp ` ;
the SAME pattern carries the other six parents ( search.hpp ->
search_breadth_first / search_depth_first / search_dominance_intervals
/ search_unreducibles ; toposort.hpp -> toposort_scc / toposort_acyclic
; dijkstra.hpp -> dijkstra_shortest_path / dijkstra_A_start ; idf.hpp
-> idf_frontiers / idf_iterated ; dom.hpp -> dom_dominators /
dom_forest ; scc.hpp -> scc_components / scc_analysis ) -- include the
aggregate or the one family you need , both faces compile the same .
reach.hpp keeps its whole body ( one struct , no split ) .

the OPTIMIZATION family ( ~29 headers : mst / flow / matching / euler /
biconnect / cut / distances / constraints / dependence / rmas / schedule /
pressure / liveness / mark / escape / equi / hoist / inv / region / shape /
layout / layoutb / ai / interval ... ) lives in ` graph/opt/*.hpp ` ONE
NAMESPACE DEEPER : ` mjz::graph_ns::opt_ns ` -- the first two lines alone do
NOT reach it ( the opt-round 's convergent complaint : the old preamble
promised " whole " and stopped short ) . the opt family 's own sentinel
` none_v ` ( uintlen_t ( -1 ) , the " no path / no id " mark ) lives there
too , in ` graph/opt/base.hpp ` -- spell it or take the third line above .

NOTE the third ` using ` line needs the opt namespace to EXIST first --
it is DECLARED by including any ` graph/opt/*.hpp ` header . a graph-only
include set that still wants the line adds the cheapest opt include :
` #include "../../opt/base.hpp" ` ( or from the repo root ,
` graph/opt/base.hpp ` ) -- otherwise spell the sentinel
` uintlen_t ( -1 ) ` as the graph headers themselves do .

NOTE the opt family is much wider than " combinatorics " -- the dataflow
and analysis passes ( liveness , pressure , mark , escape , region ... )
ride the same ` opt_ns ` ; do not infer from the name that only the classic
six live there .

## 1 -- build a graph ( the CSR ) , flip it , check it

```cpp
// rows = per-node targets ; a vector-of-vectors is fine ( node i 's
// row lists the nodes i points at ; nodes 0,1,2 form a circle , node 3 is free )
traversal_result_t<> g = make_basic_forest(
    std::vector<std::vector<uintlen_t>>{{1, 2}, {2}, {0}, {}});
traversal_result_t<> who_needs_me = g.make_inv(); // the transpose
bool ok = g.is_graph(); // invariant + every target < node_count
uintlen_t n = g.node_count(), m = g.edge_count();
```

## 2 -- circles and tiers ( the SCC condensation )

```cpp
// one call : the partition + the member rows + the condensation DAG +
// the per-component cycle bit + the order face
scc_analysis_t<> an = calculate_strongly_connected_components_canon_analysis(g);
for (uintlen_t c = 0; c < an.sccs.node_count(); ++c)
  if (an.scc_has_cycle[c]) { /* c 's members are one circle */ }
auto before = an.three_way_compare_fn(); // ( lhs , rhs ) : a tier order
```

## 3 -- orders , waves , the blocked set ( the toposort family )

```cpp
// every cycle member and everything downstream is blocked : the
// order array answers uintlen_t(-1) for EXACTLY those slots -- the
// padding is TAIL-positional ( slot i holds the i-th ORDERED node ,
// the -1 s only ever trail ) . this graph : order = { 3 , -1 , -1 , -1 }
auto [order, wave_count] =
    calculate_acyclic_graph_topological_sort_components(g);
auto waves = calculate_acyclic_graph_topological_sort_waves(g);
// waves . get_row_of ( k ) = the k-th parallel wave 's members
```

## the callback rule ( the one wall every newcomer hits )

kernels are callback-driven and the callbacks must be ` noexcept ` --
the requires-clause at every kernel states the exact arity . a no-op
is ` graph_ns::dummy_lambda_t{}` ( or ` [](auto&&...) noexcept {}` ).
note : `dummy_lambda_t` rides `graph/base.hpp` , which the
csr/search/bijective/dsu chains pull in -- the dependency-query family
( stated/deps/rdeps/udeps/bdeps ) keeps its own concept vocabulary and
does NOT reach it , spell the plain lambda there .

## the honest warnings

- the builders COPY rows verbatim : a ` ~0 ` sentinel you meant as
  padding is junk ( ` is_graph ` catches it ; the ` filtered_make_ * `
  builders drop it for you ) .
- ` .range ( ) ` and friends return lazy views that capture the
  forest -- never iterate the views of a TEMPORARY forest ( name it
  first ) .
- the undirected families ( mst / biconnect / euler / matching / the
  undirected cuts ) read SYMMETRIC rows -- an edge rides as BOTH arcs
  ( u in v 's row AND v in u 's row ) , the caller owns the mirror .
  a one-direction graph silently answers plausible-but-wrong ( the
  exams user pinned the failure mode ) .
- BFS levels are 1-based ( 0 = unvisited ) ; a multi-seed BFS walk
  answers the FIRST seed 's drain order , not distance-to-the-set .
- ` make_forest_given_parents_includes ` ( not the plain face ) is the
  guarded one for parent arrays with `-1` roots .

the full catalog ( every kernel , its complexity , its contracts ) is
` test/algo.json ` -- query it through cmd.py 's ` --algo-read ` / ` --algo-get ` / ` --algo-list ` seats , it is the manual .
