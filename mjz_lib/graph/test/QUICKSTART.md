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
```

the combinatorics family ( mst / flow / matching / euler / biconnect /
cut ... ) lives in ` graph/opt/*.hpp ` ONE NAMESPACE DEEPER :
` mjz::graph_ns::opt_ns ` -- the plain preamble above does NOT reach it
, spell it or add ` using namespace mjz::graph_ns::opt_ns ; ` .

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
- BFS levels are 1-based ( 0 = unvisited ) ; a multi-seed BFS walk
  answers the FIRST seed 's drain order , not distance-to-the-set .
- ` make_forest_given_parents_includes ` ( not the plain face ) is the
  guarded one for parent arrays with `-1` roots .

the full catalog ( every kernel , its complexity , its contracts ) is
` test/ALGO.md ` -- grep it , it is the manual .
