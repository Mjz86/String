/*MIT License

Copyright (c) 2026 Mjz86

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
*/
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// filterworks -- the freight dispatcher's bridge-inspection week
// ( a first-time-user pinned-facts round for the graph lib 's NEWEST csr.hpp
//   faces : filtered_range_of_range / filtered_make_basic_forest /
//   filtered_make_basic_inv_forest / graphize / is_graph / get_toes_of /
//   graph_from_sparse_id_edges_t , plus the edgeless trio as the
//   all-bridges-closed contrast ; scc.hpp / toposort.hpp / search.hpp answer
//   the scenario questions on top of those builds )
//
// build ( standalone , NO -I flags -- the no-I contract ) :
//   g++ -std=c++2a -O1 -Wall -Wextra /tmp/tu_fw.cpp -o /tmp/tu_fw && /tmp/tu_fw
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
#include "../../csr.hpp"
#include "../../scc.hpp"
#include "../../search.hpp"
#include "../../toposort.hpp"

#ifndef MJZ_GUARD_test_graph_users_usage_filterworks_FILE_
#define MJZ_GUARD_test_graph_users_usage_filterworks_FILE_

using namespace mjz;
using namespace mjz::graph_ns;

namespace filterworks_demo {

// ---------------------------------------------------------------------------
// THE PAPER ( every expectation below was hand-derived BEFORE compiling ;
// the runtime oracle is plain loops over hand tables -- never another lib
// kernel )
//
// THE LIVE REGISTRY ( 9 cities , 11 roads , rows = "where does the road
// leaving this town go" ) :
//
//   city 0 "Depot"    : 1, 6     city 6 "Junction"  : 7
//   city 1 "RingS"    : 2        city 7 "EastPort"  : 8
//   city 2 "RingE"    : 3, 4     city 8 "FarPort"   : (none)
//   city 3 "RingW"    : 1, 6   <- 3->1 closes the ring circle
//   city 4 "MillN"    : 5
//   city 5 "MillS"    : 4      <- 5->4 closes the mill circle
//
// flat CSR of the live build ( row-major ) :
//   edges      = {1,6, 2, 3,4, 1,6, 5, 4, 7, 8}   ( 11 entries )
//   nodes_index= {0, 2, 3, 5, 7, 8, 9, 10, 11}
// The two CIRCLES ( mutually reachable sets ) : {1,2,3} ( 1->2->3->1 ) and
// {4,5} ( 4->5->4 ) ; the tail 6->7->8 is a plain DAG .
//
// THE INSPECTION WEEK ( the closed bridge SET = { 3->1 , 5->4 } ) :
// the registry marks the closed slots with the none_v sentinel
// ( uintlen_t(-1) , the padding the row-shaped APIs speak ) :
//
//   0: {1,6}     3: {npos, 6}     6: {7}
//   1: {2}       4: {5}           7: {8}
//   2: {3,4}     5: {npos}       8: {}
//
// hand-derived OPEN network ( none_v dropped ) :
//   edges      = {1,6, 2, 3,4, 6, 5, 7, 8}   ( 9 entries : 11 roads - 2 )
//   nodes_index= {0, 2, 3, 5, 6, 7, 7, 8, 9}  ( city 5 's row is EMPTY )
//   rows : 0:{1,6} 1:{2} 2:{3,4} 3:{6} 4:{5} 5:{} 6:{7} 7:{8} 8:{}
//   flat slot k -> (from,to) : 0:(0,1) 1:(0,6) 2:(1,2) 3:(2,3) 4:(2,4)
//                               5:(3,6) 6:(4,5) 7:(6,7) 8:(7,8)
// the open network is a DAG ( both circles broken ) .
//
// hand-derived OPEN TRANSPOSE ( who feeds me ) , by the plain rule
// " u sits in row(v) iff open row(u) contains v " :
//   0:{} 1:{0} 2:{1} 3:{2} 4:{2} 5:{4} 6:{0,3} 7:{6} 8:{7}
//   flat edges = {0, 1, 2, 2, 4, 0,3, 6, 7}   ( 9 entries )
//   nodes_index= {0, 0, 1, 2, 3, 4, 5, 7, 8}
// ( the counting-sort fill lands the two feeders of 6 in scan order : 0 then 3
// )
//
// THE JUNK EXPORT ( the legacy column still names retired city 77 in row 3 ) :
//   3: {npos, 6, 77}  -- none_v is dropped by the filtered builders , the
//   junk 77 RIDES ( the docs ' warning ) . hand-derived junk build :
//   edges = {1,6, 2, 3,4, 6,77, 5, 7, 8}  ( 10 entries )
//   nodes_index = {0,2,3,5,7,8,8,9,10} ; row 3 = {6,77} ; is_graph()==false
//   but invariant()==true ( invariant never looks at the targets -- the trap )
//   graphize() drops ONLY the junk , ORDER-PRESERVING :
//     kept = 9 , edges back to the OPEN table above , is_graph back to true
//
// THE DEGENERATE DAY ( all 11 bridges closed ) : every slot none_v :
//   edges = {} , nodes_index = {0 x 9} , all rows empty -- the exact graph
//   the edgeless trio answers ( owning graph + the two view makers ) .
//
// HAND-DERIVED SCC ( Tarjan , entry order 0..8 , rows in pop order -- the
// kernel documents " reverse topological partial order " ) :
//   LIVE  : rows {8} {7} {6} {4,5} {1,2,3} {0}
//           flat = {8,7,6,4,5,1,2,3,0} , nodes_index = {0,1,2,3,5,8}
//           node->row = {5,4,4,4,3,3,2,1,0}
//           the two circle rows : row3 = {4,5} , row4 = {1,2,3}
//           dag_of_sccs ( canon ) : row1:{0} row2:{1} row4:{2,3} row5:{2,4}
//           flat = {0,1,2,3,2,4} ; has_cycle = {F,F,F,T,T,F}
//           partial_node_order(node) = 6 - row(node) - 1 = {0,1,1,1,2,2,3,4,5}
//   OPEN  : rows {8} {7} {6} {3} {5} {4} {2} {1} {0}
//           flat = {8,7,6,3,5,4,2,1,0} , node->row = {8,7,6,3,5,4,2,1,0}
//
// HAND-DERIVED WAVES ( layered Kahn ) :
//   LIVE plain toposort : only the Depot is unblocked ( every other city is
//     in or downstream of a circle ) -> order = {0, npos x 8} , wave_count=1
//   OPEN plain toposort : in-degrees {0:0, 1:1, 2:1, 3:1, 4:1, 5:1, 6:2,
//     7:1, 8:1} ; hand trace of the queue ( seeding scans 0..8 ascending ,
//     a node enqueues the moment its in-degree hits 0 , in row-slot order ) :
//       w1 {0} -> w2 {1} -> w3 {2} -> w4 {3,4} -> w5 {6,5} -> w6 {7} -> w7 {8}
//     order ( queue drain ) = {0,1,2,3,4,6,5,7,8} , wave_count = 7
//     ( wave 5 reads {6,5} NOT {5,6} : node 3 was drained before node 4 in
//       wave 4 , so 6 was enqueued before 5 -- the drain-order fact )
//   CONDENSED live ( the circles ' legal order ) : condensation arcs
//     5->4, 5->2, 4->3, 4->2, 2->1, 1->0 ( scc row ids ) -> in-degrees
//     {4:1, 2:2, 3:1, 1:1, 0:1, 5:0} ; Kahn over the 6 scc rows :
//       w1 {5} -> w2 {4} -> w3 {3,2} -> w4 {1} -> w5 {0}  => wave_count = 5
//     scc topological order = {5,4,3,2,1,0}
//     per-node wave ( NEGATED for circle members ) :
//       {0:+1, 1:-2, 2:-2, 3:-2, 4:-3, 5:-3, 6:+3, 7:+4, 8:+5}
//
// HAND-DERIVED BFS LEGS FROM THE DEPOT ( levels are 1-based , 0=unvisited ) :
//   OPEN : pop 0 -> {1,6}@2 ; pop 1 -> 2@3 ; pop 6 -> 7@3 ; pop 2 -> {3,4}@4 ;
//          pop 7 -> 8@4 ; pop 4 -> 5@5
//          levels = {1,2,3,4,4,5,2,3,4} , max 5 , visited 9
//          parents: 5<-4 , 8<-7 , 0<-npos
//   LIVE : the two closed bridges are back-edges into already-seen cities ,
//          so the depot legs do NOT lengthen : levels are the SAME table
//   EDGELESS ( every city its own seed ) : levels all 1 , visited 9 , max 1
//
// THE NAMED-STATION REGISTRY ( sparse var ids , 8 arcs ) :
//   pair 0:(100,205) 1:(100,307) 2:(205,412) 3:(307,412) 4:(412,500)
//   pair 5:(500,611) 6:(611,412)  <- the station-circle bridge
//   pair 7:(100,205)              <- the legacy duplicate record
//   vars sorted+deduped = {100,205,307,412,500,611} ( compact ids 0..5 )
//   kept-pair sort key ( from , to , index ) :
//     (100,205,0) (100,205,7) (100,307,1) (205,412,2) (307,412,3)
//     (412,500,4) (500,611,5) (611,412,6)
//   CSR : rows 0:{1,1,2} 1:{3} 2:{3} 3:{4} 4:{5} 5:{3}
//         flat = {1,1,2,3,3,4,5,3} , nodes_index = {0,3,4,5,6,7} ( 8 edges )
//   with pair 6 CLOSED ( keep face ) : row 5 ( station 611 ) empties
//         flat = {1,1,2,3,3,4,5} , nodes_index = {0,3,4,5,6,7} ( 7 edges ,
//         row 5 's begin == edge_count -- 611 stays a node , the var
//         universe is built BEFORE the keep )
//   with the DEDUP knob : (100,205) keeps pair 0 ( lowest index wins ) :
//         row0 = {1,2} , flat = {1,2,3,3,4,5,3} ( 7 edges )
//   named SCC ( all arcs ) : circle {412,500,611} = compact {3,4,5} -> 4 rows
//         {3,4,5} {1} {2} {0} ; dag rows 0:{} 1:{0} 2:{0} 3:{1} ( canon )
// ---------------------------------------------------------------------------

inline constexpr uintlen_t NPOS = uintlen_t(-1);

// the hand tables ( the paper above , spelled as data )
inline const std::vector<std::vector<uintlen_t>> live_rows_v = {
    {1, 6}, {2}, {3, 4}, {1, 6}, {5}, {4}, {7}, {8}, {}};
inline const std::vector<std::vector<uintlen_t>> week_rows_v = {
    {1, 6}, {2}, {3, 4}, {NPOS, 6}, {5}, {NPOS}, {7}, {8}, {}};
inline const std::vector<std::vector<uintlen_t>> junk_rows_v = {
    {1, 6}, {2}, {3, 4}, {NPOS, 6, 77}, {5}, {NPOS}, {7}, {8}, {}};
inline const std::vector<std::vector<uintlen_t>> open_hand_v = {
    {1, 6}, {2}, {3, 4}, {6}, {5}, {}, {7}, {8}, {}};
inline const std::vector<std::vector<uintlen_t>> all_closed_rows_v = {
    {NPOS, NPOS}, {NPOS}, {NPOS, NPOS}, {NPOS, NPOS}, {NPOS}, {NPOS}, {NPOS},
    {NPOS},       {}};
inline const std::vector<std::vector<uintlen_t>> inv_hand_v = {
    {}, {0}, {1}, {2}, {2}, {4}, {0, 3}, {6}, {7}};

// ---------------------------------------------------------------------------
// plain-loop oracles ( independent of every lib kernel )
// ---------------------------------------------------------------------------
inline std::vector<std::vector<uintlen_t>>
oracle_transpose(const std::vector<std::vector<uintlen_t>> &rows) noexcept {
  std::vector<std::vector<uintlen_t>> pred(rows.size());
  for (uintlen_t u = 0; u < rows.size(); ++u)
    for (uintlen_t v : rows[u])
      pred[v].push_back(u); // row-scan order = u ascending , slot order
  return pred;
}

inline std::vector<std::vector<uintlen_t>>
oracle_scc_partition(const std::vector<std::vector<uintlen_t>> &rows) noexcept {
  const uintlen_t n = uintlen_t(rows.size());
  std::vector<std::vector<uint8_t>> reach(n, std::vector<uint8_t>(n, 0));
  for (uintlen_t u = 0; u < n; ++u) {
    reach[u][u] = 1;
    for (uintlen_t v : rows[u])
      reach[u][v] = 1;
  }
  for (uintlen_t k = 0; k < n; ++k) // plain Floyd-Warshall
    for (uintlen_t i = 0; i < n; ++i)
      if (reach[i][k])
        for (uintlen_t j = 0; j < n; ++j)
          if (reach[k][j])
            reach[i][j] = 1;
  std::vector<std::vector<uintlen_t>> comps;
  for (uintlen_t u = 0; u < n; ++u) {
    bool seen = false;
    for (const auto &c : comps)
      for (uintlen_t m : c)
        if (m == u)
          seen = true;
    if (seen)
      continue;
    comps.push_back({});
    for (uintlen_t v = u; v < n; ++v)
      if (reach[u][v] && reach[v][u])
        comps.back().push_back(v);
  }
  return comps;
}

// longest-path layering ( valid on DAGs ) : layer[v] = 1 + max(layer[u]) over
// in-edges -- exactly the Kahn wave index , computed by plain relaxation
inline std::vector<std::vector<uintlen_t>>
oracle_dag_waves(const std::vector<std::vector<uintlen_t>> &rows) noexcept {
  const uintlen_t n = uintlen_t(rows.size());
  std::vector<uintlen_t> layer(n, 0);
  for (uintlen_t it = 0; it <= n; ++it)
    for (uintlen_t u = 0; u < n; ++u)
      for (uintlen_t v : rows[u])
        if (layer[u] + 1 > layer[v])
          layer[v] = layer[u] + 1;
  std::vector<std::vector<uintlen_t>> waves;
  for (uintlen_t u = 0; u < n; ++u) {
    if (layer[u] + 1 > waves.size())
      waves.resize(layer[u] + 1);
    waves[layer[u]].push_back(u);
  }
  return waves;
}

inline std::vector<uintlen_t>
oracle_bfs_levels(const std::vector<std::vector<uintlen_t>> &rows,
                  uintlen_t src) noexcept {
  std::vector<uintlen_t> lvl(rows.size(), 0), q;
  q.reserve(rows.size());
  lvl[src] = 1;
  q.push_back(src);
  for (uintlen_t h = 0; h < q.size(); ++h)
    for (uintlen_t v : rows[q[h]])
      if (!lvl[v]) {
        lvl[v] = lvl[q[h]] + 1;
        q.push_back(v);
      }
  return lvl;
}

// ---------------------------------------------------------------------------
// tiny comparison helpers ( hand tables pinned element-wise ; all constexpr
// so the compile-time replay below can reuse them )
// ---------------------------------------------------------------------------
template <uintlen_t K>
inline constexpr bool row_is(const auto &g, uintlen_t i,
                             const uintlen_t (&want)[K]) noexcept {
  auto row = g.get_toes_of(i);
  if (uintlen_t(std::ranges::distance(row)) != K)
    return false;
  uintlen_t j = 0;
  for (uintlen_t t : row)
    if (t != want[j++])
      return false;
  return true;
}
inline constexpr bool row_is_empty(const auto &g, uintlen_t i) noexcept {
  return uintlen_t(std::ranges::distance(g.get_toes_of(i))) == 0;
}
template <uintlen_t K>
inline constexpr bool flat_is(const auto &g,
                              const uintlen_t (&want)[K]) noexcept {
  if (g.edge_count() != K || g.edges.size() != K)
    return false;
  for (uintlen_t i = 0; i < K; ++i)
    if (g.edges[i] != want[i])
      return false;
  return true;
}
template <uintlen_t K>
inline constexpr bool idx_is(const std::vector<uintlen_t> &got,
                             const uintlen_t (&want)[K]) noexcept {
  if (got.size() != K)
    return false;
  for (uintlen_t i = 0; i < K; ++i)
    if (got[i] != want[i])
      return false;
  return true;
}
inline constexpr bool same_flat(const auto &a, const auto &b) noexcept {
  return a.edges == b.edges && a.nodes_index == b.nodes_index;
}
inline constexpr bool
rows_match_hand(const auto &g,
                const std::vector<std::vector<uintlen_t>> &hand) noexcept {
  if (g.node_count() != hand.size())
    return false;
  for (uintlen_t i = 0; i < hand.size(); ++i) {
    auto row = g.get_toes_of(i);
    if (uintlen_t(std::ranges::distance(row)) != hand[i].size())
      return false;
    uintlen_t j = 0;
    for (uintlen_t t : row)
      if (t != hand[i][j++])
        return false;
  }
  return true;
}
// the partition compare : rows-as-sets vs oracle-as-sets ( order-free )
inline bool same_partition(const auto &part,
                           const std::vector<std::vector<uintlen_t>> &oracle) {
  if (part.node_count() != oracle.size())
    return false;
  std::vector<std::vector<uintlen_t>> a{}, b = oracle;
  for (uintlen_t r = 0; r < part.node_count(); ++r) {
    std::vector<uintlen_t> row;
    for (uintlen_t m : part.get_toes_of(r))
      row.push_back(m);
    std::sort(row.begin(), row.end());
    a.push_back(row);
  }
  for (auto &r : b)
    std::sort(r.begin(), r.end());
  std::sort(a.begin(), a.end());
  std::sort(b.begin(), b.end());
  return a == b;
}
template <uintlen_t K>
inline constexpr bool signed_is(const std::vector<intlen_t> &got,
                                const intlen_t (&want)[K]) noexcept {
  if (got.size() != K)
    return false;
  for (uintlen_t i = 0; i < K; ++i)
    if (got[i] != want[i])
      return false;
  return true;
}

// ---------------------------------------------------------------------------
// THE CONSTEXPR REPLAY ( the same tables , pinned at compile time -- the
// family is MJZ_CX_FN end-to-end , so the whole scenario replays )
// ---------------------------------------------------------------------------
namespace replay {
inline constexpr std::vector<std::vector<uintlen_t>> week_rows() {
  return {{1, 6}, {2}, {3, 4}, {uintlen_t(-1), 6}, {5}, {uintlen_t(-1)},
          {7},    {8}, {}};
}
inline constexpr std::vector<std::vector<uintlen_t>> live_rows() {
  return {{1, 6}, {2}, {3, 4}, {1, 6}, {5}, {4}, {7}, {8}, {}};
}
// the open network : filtered_make_basic_forest over the padded registry
inline constexpr bool open_build_ok() {
  auto g = filtered_make_basic_forest(week_rows());
  const uintlen_t want_edges[]{1, 6, 2, 3, 4, 6, 5, 7, 8};
  const uintlen_t want_nidx[]{0, 2, 3, 5, 6, 7, 7, 8, 9};
  if (g.node_count() != 9 || g.edge_count() != 9)
    return false;
  if (!g.invariant() || !g.is_graph())
    return false;
  for (uintlen_t i = 0; i < 9; ++i)
    if (g.edges[i] != want_edges[i] || g.nodes_index[i] != want_nidx[i])
      return false;
  // get_toes_of at compile time too
  if (uintlen_t(std::ranges::distance(g.get_toes_of(3))) != 1)
    return false;
  return *std::ranges::begin(g.get_toes_of(3)) == 6;
}
static_assert(open_build_ok(), "the open network table");

// the transpose : filtered_make_basic_inv_forest over the same registry
inline constexpr bool inv_build_ok() {
  auto g = filtered_make_basic_inv_forest(week_rows());
  const uintlen_t want_edges[]{0, 1, 2, 2, 4, 0, 3, 6, 7};
  const uintlen_t want_nidx[]{0, 0, 1, 2, 3, 4, 5, 7, 8};
  if (g.node_count() != 9 || g.edge_count() != 9 || !g.is_graph())
    return false;
  for (uintlen_t i = 0; i < 9; ++i)
    if (g.edges[i] != want_edges[i] || g.nodes_index[i] != want_nidx[i])
      return false;
  return true;
}
static_assert(inv_build_ok(), "the transpose table");

// the pred face IS the none_v face : same bytes
inline constexpr bool pred_face_ok() {
  auto a = filtered_make_basic_forest(week_rows());
  auto b = make_basic_forest(filtered_range_of_range(
      week_rows(), [](uintlen_t to) noexcept { return to != uintlen_t(-1); }));
  return a.edges == b.edges && a.nodes_index == b.nodes_index;
}
static_assert(pred_face_ok(), "filtered == pred-faced plain build");

// graphize at compile time : the junk export converges to the open network
inline constexpr bool graphize_ok() {
  std::vector<std::vector<uintlen_t>> junk{
      {1, 6}, {2}, {3, 4}, {uintlen_t(-1), 6, 77}, {5}, {uintlen_t(-1)},
      {7},    {8}, {}};
  auto g = filtered_make_basic_forest(junk);
  if (g.edge_count() != 10 || g.is_graph() || !g.invariant())
    return false;
  if (g.graphize() != 9)
    return false;
  auto open = filtered_make_basic_forest(week_rows());
  return g.is_graph() && g.edges == open.edges &&
         g.nodes_index == open.nodes_index;
}
static_assert(graphize_ok(), "graphize drops the junk , order-preserving");

// the edgeless trio at compile time
inline constexpr bool edgeless_trio_ok() {
  auto owning = make_edgeless_graph(uintlen_t(9));
  auto view = make_edgeless_view(uintlen_t(9));
  auto of_live = make_edgeless_view_of(make_basic_forest(live_rows()));
  if (owning.node_count() != 9 || owning.edge_count() != 0 ||
      !owning.is_graph() || !owning.invariant())
    return false;
  if (view.node_count() != 9 || view.edge_count() != 0 || !view.invariant() ||
      !view.is_graph())
    return false;
  if (of_live.node_count() != 9 || of_live.edge_count() != 0)
    return false;
  for (uintlen_t u = 0; u < 9; ++u) {
    if (owning.nodes_index[u] != 0 || view.begin_of_node(u) != 0)
      return false;
    if (uintlen_t(std::ranges::distance(view.get_toes_of(u))) != 0)
      return false;
  }
  return true;
}
static_assert(edgeless_trio_ok(),
              "the edgeless trio answers through the CSR face");

// the kernels answer THROUGH the edgeless view : the degenerate day replay
inline constexpr bool edgeless_kernels_ok() {
  auto view = make_edgeless_view(uintlen_t(9));
  auto sccs = calculate_strongly_connected_components(view);
  if (sccs.node_count() != 9 || sccs.edge_count() != 9)
    return false;
  for (uintlen_t i = 0; i < 9; ++i)
    if (!row_is(sccs, i, {i}))
      return false;
  auto [order, wc] = calculate_acyclic_graph_topological_sort_components(view);
  if (wc != 1 || order.size() != 9)
    return false;
  for (uintlen_t i = 0; i < 9; ++i)
    if (order[i] != i)
      return false;
  return true;
}
static_assert(edgeless_kernels_ok(),
              "SCC + toposort through the edgeless view");

// the SCC condensation replay on the live registry
inline constexpr bool live_scc_ok() {
  auto an = calculate_strongly_connected_components_canon_analysis(
      make_basic_forest(live_rows()));
  if (an.sccs.node_count() != 6 || an.dag_of_sccs.edge_count() != 6)
    return false;
  if (!row_is(an.sccs, 4, {1, 2, 3}) || !row_is(an.sccs, 3, {4, 5}))
    return false;
  if (!row_is(an.dag_of_sccs, 4, {2, 3}) || !row_is(an.dag_of_sccs, 5, {2, 4}))
    return false;
  if (!an.scc_has_cycle[3] || !an.scc_has_cycle[4] || an.scc_has_cycle[0] ||
      an.scc_has_cycle[5])
    return false;
  return an.partial_node_order(0) == 0 && an.partial_node_order(1) == 1 &&
         an.partial_node_order(4) == 2 && an.partial_node_order(8) == 5;
}
static_assert(live_scc_ok(), "the live SCC table");

// the open waves replay
inline constexpr bool open_waves_ok() {
  auto g = filtered_make_basic_forest(week_rows());
  auto [order, wc] = calculate_acyclic_graph_topological_sort_components(g);
  if (wc != 7 || order.size() != 9)
    return false;
  const uintlen_t want[]{0, 1, 2, 3, 4, 6, 5, 7, 8};
  for (uintlen_t i = 0; i < 9; ++i)
    if (order[i] != want[i])
      return false;
  auto waves = calculate_acyclic_graph_topological_sort_waves(g);
  if (waves.node_count() != 7 || !row_is(waves, 3, {3, 4}) ||
      !row_is(waves, 4, {6, 5}))
    return false;
  return true;
}
static_assert(open_waves_ok(), "the open waves table");

// the BFS replay through the search face
inline constexpr bool bfs_ok() {
  auto g = filtered_make_basic_forest(week_rows());
  std::array<uintlen_t, 9> lvl{}, ord{}, par{};
  auto r = calculate_breadth_first_levels_and_parent(
      lvl, ord, par, g, std::views::iota(uintlen_t(0), uintlen_t(1)),
      graph_ns::dummy_lambda_t{}, graph_ns::dummy_lambda_t{},
      graph_ns::dummy_lambda_t{});
  if (r.first != 5 || r.second != 9)
    return false;
  const uintlen_t want[]{1, 2, 3, 4, 4, 5, 2, 3, 4};
  for (uintlen_t i = 0; i < 9; ++i)
    if (lvl[i] != want[i])
      return false;
  return par[5] == 4 && par[8] == 7 && par[0] == uintlen_t(-1);
}
static_assert(bfs_ok(), "the depot legs table");
} // namespace replay

// ---------------------------------------------------------------------------
// THE PINNED FACTS
// ---------------------------------------------------------------------------
inline int run_filterworks() noexcept {
  int total = 0;
  int failed = 0;
  const auto check = [&total, &failed](bool ok, const char *name) noexcept {
    ++total;
    if (!ok)
      ++failed;
    printf("%s %s\n", ok ? "[PASS]" : "[FAIL]", name);
  };

  // -- the live registry ( the un-filtered build ) --------------------------
  const traversal_result_t<> live_g = make_basic_forest(live_rows_v);
  check(live_g.node_count() == 9 && live_g.edge_count() == 11,
        "L.01 live registry : 9 cities , 11 roads");
  check(live_g.invariant() && live_g.is_graph(),
        "L.02 live registry : invariant && is_graph");
  check(flat_is(live_g, {1, 6, 2, 3, 4, 1, 6, 5, 4, 7, 8}),
        "L.03 live flat edges == {1,6,2,3,4,1,6,5,4,7,8}");
  check(idx_is(live_g.nodes_index, {0, 2, 3, 5, 7, 8, 9, 10, 11}),
        "L.04 live nodes_index == {0,2,3,5,7,8,9,10,11}");
  const traversal_result_t<> live_inv = live_g.make_inv();
  check(live_inv.edge_count() == 11 && live_inv.is_graph(),
        "L.05 live transpose : 11 arcs , still a graph");
  check(row_is(live_inv, 1, {0, 3}),
        "L.06 live transpose : row(1) == {0,3} ( two inbound ring bridges )");
  check(row_is(live_inv, 6, {0, 3}),
        "L.07 live transpose : row(6) == {0,3} ( depot + ring-west feed the "
        "junction )");
  check(same_flat(live_inv.make_inv(), live_g),
        "L.08 transpose of transpose == the live registry ( byte-equal )");

  // -- the inspection week : the filtered-builder family -------------------
  const traversal_result_t<> open_g = filtered_make_basic_forest(week_rows_v);
  check(open_g.node_count() == 9 && open_g.edge_count() == 9,
        "W.01 filtered build : 9 cities , 9 roads ( 11 - 2 closed )");
  check(open_g.invariant() && open_g.is_graph(),
        "W.02 filtered build : invariant && is_graph");
  check(flat_is(open_g, {1, 6, 2, 3, 4, 6, 5, 7, 8}),
        "W.03 open flat edges == {1,6,2,3,4,6,5,7,8}");
  check(idx_is(open_g.nodes_index, {0, 2, 3, 5, 6, 7, 7, 8, 9}),
        "W.04 open nodes_index == {0,2,3,5,6,7,7,8,9}");
  check(row_is(open_g, 0, {1, 6}),
        "W.05 get_toes_of(0) == {1,6} ( depot keeps both roads )");
  check(row_is(open_g, 2, {3, 4}),
        "W.06 get_toes_of(2) == {3,4} ( the ring-east fork )");
  check(row_is(open_g, 3, {6}),
        "W.07 get_toes_of(3) == {6} ( the closed 3->1 slot is dropped )");
  check(row_is_empty(open_g, 5),
        "W.08 get_toes_of(5) == {} ( the closed 5->4 left mill-south "
        "landlocked )");
  check(row_is_empty(open_g, 8), "W.09 get_toes_of(8) == {} ( far port )");
  {
    const auto e5 = open_g.get_edge_from_to(5);
    const auto e6 = open_g.get_edge_from_to(6);
    check(e5.first == 3 && e5.second == 6 && e6.first == 4 && e6.second == 5,
          "W.10 get_edge_from_to : slot 5 == (3,6) , slot 6 == (4,5)");
  }
  check(rows_match_hand(open_g, open_hand_v) &&
            same_flat(open_g, make_basic_forest(open_hand_v)),
        "W.11 filtered build == plain build over the hand-cleaned rows ( the "
        "independent oracle )");
  {
    const auto pred_faced = make_basic_forest(filtered_range_of_range(
        week_rows_v, [](uintlen_t to) noexcept { return to != NPOS; }));
    check(same_flat(pred_faced, open_g),
          "W.12 the defaulted none_v face IS the pred face ( same bytes )");
  }
  {
    // the dispatcher 's own rule : no deliveries into city 6 ( junction )
    const auto no6 = make_basic_forest(
        filtered_range_of_range(week_rows_v, [](uintlen_t to) noexcept {
          return to != 6 && to != NPOS;
        }));
    check(no6.edge_count() == 7 && no6.is_graph(),
          "W.13 pred face ( drop into-6 + none_v ) : 7 roads left");
    check(row_is(no6, 0, {1}) && row_is_empty(no6, 3),
          "W.14 pred build : row(0)=={1} , row(3)=={} ( both 6-roads gone )");
  }
  {
    const traversal_result_t<> verbatim = make_basic_forest(week_rows_v);
    check(verbatim.edge_count() == 11 && !verbatim.is_graph(),
          "W.15 TRAP PIN : the plain builder copies rows verbatim -- the "
          "none_v padding rides as junk ( is_graph == false )");
  }

  // -- the transpose faces over the padded registry -------------------------
  const traversal_result_t<> inv_g =
      filtered_make_basic_inv_forest(week_rows_v);
  check(inv_g.node_count() == 9 && inv_g.edge_count() == 9 && inv_g.is_graph(),
        "T.01 filtered transpose : 9 rows , 9 arcs , a graph");
  check(flat_is(inv_g, {0, 1, 2, 2, 4, 0, 3, 6, 7}),
        "T.02 transpose flat edges == {0,1,2,2,4,0,3,6,7}");
  check(idx_is(inv_g.nodes_index, {0, 0, 1, 2, 3, 4, 5, 7, 8}),
        "T.03 transpose nodes_index == {0,0,1,2,3,4,5,7,8}");
  check(row_is_empty(inv_g, 0),
        "T.04 transpose row(0) == {} ( nobody delivers into the depot )");
  check(row_is(inv_g, 6, {0, 3}),
        "T.05 transpose row(6) == {0,3} ( scan-order feeders )");
  check(row_is(inv_g, 8, {7}), "T.06 transpose row(8) == {7}");
  check(rows_match_hand(inv_g, inv_hand_v) &&
            rows_match_hand(inv_g, oracle_transpose(open_hand_v)),
        "T.07 transpose == the plain-loop oracle ( every row )");
  check(same_flat(inv_g.make_inv(), open_g),
        "T.08 transpose of the transpose == the open network");
  {
    const traversal_result_t<> junk_inv =
        filtered_make_basic_inv_forest(junk_rows_v, 9);
    check(junk_inv.is_graph() && same_flat(junk_inv, inv_g),
          "T.09 the COUNTED face is the guarded transpose : junk 77 dropped , "
          "clean table out");
  }

  // -- the junk export ( is_graph / graphize ) ------------------------------
  traversal_result_t<> junk_g = filtered_make_basic_forest(junk_rows_v);
  check(junk_g.edge_count() == 10,
        "J.01 junk export : none_v dropped ( 10 slots ) but junk 77 RIDES");
  check(junk_g.invariant() && !junk_g.is_graph(),
        "J.02 TRAP PIN : invariant()==true ( never looks at targets ) yet "
        "is_graph()==false");
  check(row_is(junk_g, 3, {6, 77}),
        "J.03 junk row(3) == {6,77} ( the retired city rides )");
  const uintlen_t kept = junk_g.graphize();
  check(kept == 9,
        "J.04 graphize() returns the kept count : 9 ( the junk alone falls )");
  check(flat_is(junk_g, {1, 6, 2, 3, 4, 6, 5, 7, 8}),
        "J.05 after graphize : flat edges == the open table ( ORDER "
        "preserved )");
  check(idx_is(junk_g.nodes_index, {0, 2, 3, 5, 6, 7, 7, 8, 9}),
        "J.06 after graphize : nodes_index == {0,2,3,5,6,7,7,8,9}");
  check(junk_g.is_graph() && same_flat(junk_g, open_g),
        "J.07 after graphize : is_graph true , junk export == the clean "
        "open network");
  check(row_is(junk_g, 3, {6}), "J.08 after graphize : row(3) == {6}");

  // -- SCC circles ( scc.hpp over the filtered builds ) ---------------------
  const auto live_an =
      calculate_strongly_connected_components_canon_analysis(live_g);
  check(live_an.sccs.node_count() == 6,
        "C.01 live SCC : 6 components ( the two circles merge 5 cities )");
  check(flat_is(live_an.sccs, {8, 7, 6, 4, 5, 1, 2, 3, 0}),
        "C.02 live SCC flat == {8,7,6,4,5,1,2,3,0} ( pop order )");
  check(idx_is(live_an.sccs.nodes_index, {0, 1, 2, 3, 5, 8}),
        "C.03 live SCC nodes_index == {0,1,2,3,5,8}");
  check(row_is(live_an.sccs, 4, {1, 2, 3}),
        "C.04 circle row 4 == {1,2,3} ( the ring -- still mutually "
        "reachable )");
  check(row_is(live_an.sccs, 3, {4, 5}),
        "C.05 circle row 3 == {4,5} ( the mill loop )");
  {
    auto [sccs_f, node2row] =
        calculate_strongly_connected_components_with_index(live_g);
    check(idx_is(node2row, {5, 4, 4, 4, 3, 3, 2, 1, 0}),
          "C.06 node->scc map == {5,4,4,4,3,3,2,1,0}");
  }
  check(same_partition(live_an.sccs, oracle_scc_partition(live_rows_v)),
        "C.07 live SCC partition == the plain-loop mutual-reachability "
        "oracle");
  check(row_is(live_an.dag_of_sccs, 4, {2, 3}) &&
            row_is(live_an.dag_of_sccs, 5, {2, 4}),
        "C.08 condensation rows : row4=={2,3} , row5=={2,4} ( canonical "
        "sorted )");
  check(flat_is(live_an.dag_of_sccs, {0, 1, 2, 3, 2, 4}),
        "C.09 condensation flat == {0,1,2,3,2,4}");
  {
    bool hc_want[6] = {false, false, false, true, true, false};
    bool hc_ok = live_an.scc_has_cycle.size() == 6;
    for (uintlen_t i = 0; i < 6 && hc_ok; ++i)
      hc_ok = live_an.scc_has_cycle[i] == hc_want[i];
    check(hc_ok, "C.10 scc_has_cycle == {F,F,F,T,T,F} ( exactly the two "
                 "circles )");
  }
  {
    const uintlen_t want[]{0, 1, 1, 1, 2, 2, 3, 4, 5};
    bool ok = true;
    for (uintlen_t i = 0; i < 9; ++i)
      ok = ok && live_an.partial_node_order(i) == want[i];
    check(ok, "C.11 partial_node_order == {0,1,1,1,2,2,3,4,5}");
  }
  check(live_an.three_way_compare_order(0, 8) == std::partial_ordering::less,
        "C.12 three_way_compare_order(0,8) == less ( depot precedes far "
        "port )");
  check(live_an.three_way_compare_order(1, 2) ==
            std::partial_ordering::equivalent,
        "C.13 three_way_compare_order(1,2) == equivalent ( same circle )");
  {
    // " crossing " means the two scc ROWS differ ( an intra-circle arc is
    // from!=to as NODES but the same row -- the trap my first check hit )
    bool down = true;
    for (auto e : live_g.joined_edge_range()) {
      const uintlen_t fs = live_an.scc_indices_of_node[e.from];
      const uintlen_t ts = live_an.scc_indices_of_node[e.to];
      if (fs != ts)
        down = down && ts < fs;
    }
    check(down, "C.14 every CROSSING edge walks DOWN the condensation rows");
  }
  {
    const auto open_sccs = calculate_strongly_connected_components(open_g);
    check(open_sccs.node_count() == 9,
          "C.15 open SCC : 9 components ( every city on its own )");
    check(flat_is(open_sccs, {8, 7, 6, 3, 5, 4, 2, 1, 0}),
          "C.16 open SCC flat == {8,7,6,3,5,4,2,1,0}");
    check(same_partition(open_sccs, oracle_scc_partition(open_hand_v)),
          "C.17 open SCC partition == the oracle ( 9 singletons -- mutual "
          "reachability gone )");
    const auto open_an =
        calculate_strongly_connected_components_canon_analysis(open_g);
    bool none = open_an.scc_has_cycle.size() == 9;
    for (bool b : open_an.scc_has_cycle)
      none = none && !b;
    check(none, "C.18 open network : no component has a cycle bit");
  }

  // -- delivery waves ( toposort.hpp ) --------------------------------------
  {
    auto [order, wc] =
        calculate_acyclic_graph_topological_sort_components(live_g);
    bool ok = order.size() == 9 && wc == 1 && order[0] == 0;
    for (uintlen_t i = 1; i < 9; ++i)
      ok = ok && order[i] == NPOS;
    check(ok, "V.01 LIVE order == {0,-1 x 8} ( only the depot is "
              "orderable , the -1 padding trails )");
    const auto waves = calculate_acyclic_graph_topological_sort_waves(live_g);
    check(waves.node_count() == 1 && row_is(waves, 0, {0}),
          "V.02 LIVE waves : one wave , the depot alone");
  }
  {
    auto [order, wc] =
        calculate_acyclic_graph_topological_sort_components(open_g);
    bool ok = order.size() == 9 && wc == 7;
    const uintlen_t want[]{0, 1, 2, 3, 4, 6, 5, 7, 8};
    for (uintlen_t i = 0; i < 9; ++i)
      ok = ok && order[i] == want[i];
    check(ok, "V.03 OPEN order == {0,1,2,3,4,6,5,7,8} , wave_count == 7 , "
              "no -1 slots");
    const auto waves = calculate_acyclic_graph_topological_sort_waves(open_g);
    check(waves.node_count() == 7 && row_is(waves, 0, {0}) &&
              row_is(waves, 1, {1}) && row_is(waves, 2, {2}),
          "V.04 OPEN waves 1..3 == {0},{1},{2}");
    check(row_is(waves, 3, {3, 4}) && row_is(waves, 5, {7}) &&
              row_is(waves, 6, {8}),
          "V.05 OPEN waves 4,6,7 == {3,4},{7},{8}");
    check(row_is(waves, 4, {6, 5}),
          "V.06 wave 5 reads {6,5} -- the QUEUE drain order ( 3 drained "
          "before 4 in wave 4 ) , not id order");
    check(flat_is(waves, {0, 1, 2, 3, 4, 6, 5, 7, 8}) &&
              idx_is(waves.nodes_index, {0, 1, 2, 3, 5, 7, 8}),
          "V.07 waves CSR flat + nodes_index tables");
    check(same_partition(waves, oracle_dag_waves(open_hand_v)),
          "V.08 wave partition == the plain-loop longest-path layering "
          "oracle");
  }
  {
    // the circles ' legal order : the SCC-condensed sequencing
    const auto live_sccs = calculate_strongly_connected_components(live_g);
    auto [sn, wc] = calculate_graph_sequenced_components(live_sccs, live_g);
    const intlen_t want_waves[]{1, -2, -2, -2, -3, -3, 3, 4, 5};
    check(signed_is(std::vector<intlen_t>(sn.begin(), sn.begin() + intlen_t(9)),
                    want_waves),
          "V.09 condensed waves == {1,-2,-2,-2,-3,-3,3,4,5} ( circle "
          "members NEGATED )");
    check(wc == 5, "V.10 condensed wave_count == 5");
    {
      const intlen_t want_order[]{5, 4, 3, 2, 1, 0};
      check(signed_is(std::vector<intlen_t>(sn.begin() + intlen_t(18),
                                            sn.begin() + intlen_t(24)),
                      want_order),
            "V.11 scc topological order region == {5,4,3,2,1,0}");
    }
    const auto ordered = calculate_graph_topo_scc_order(live_sccs, live_g);
    check(ordered.node_count() == 6 && row_is(ordered, 0, {0}) &&
              row_is(ordered, 1, {1, 2, 3}) && row_is(ordered, 2, {4, 5}) &&
              row_is(ordered, 3, {6}) && row_is(ordered, 4, {7}) &&
              row_is(ordered, 5, {8}),
          "V.12 the ordered SCC forest : {0},{1,2,3},{4,5},{6},{7},{8} ( the "
          "circles ' legal order )");
    check(flat_is(ordered, {0, 1, 2, 3, 4, 5, 6, 7, 8}) &&
              idx_is(ordered.nodes_index, {0, 1, 4, 6, 7, 8}),
          "V.13 ordered forest tables ( flat + nodes_index )");
  }

  // -- legs from the depot ( search.hpp ) -----------------------------------
  {
    std::vector<uintlen_t> lvl(9, 0), ord(9, 0), par(9, 0);
    auto r = calculate_breadth_first_levels_and_parent(
        lvl, ord, par, open_g, std::views::iota(uintlen_t(0), uintlen_t(1)),
        graph_ns::dummy_lambda_t{}, graph_ns::dummy_lambda_t{},
        graph_ns::dummy_lambda_t{});
    check(r.first == 5 && r.second == 9,
          "B.01 open BFS from depot : max_level 5 , all 9 cities visited");
    {
      const uintlen_t want[]{1, 2, 3, 4, 4, 5, 2, 3, 4};
      bool ok = true;
      for (uintlen_t i = 0; i < 9; ++i)
        ok = ok && lvl[i] == want[i];
      ok = ok && lvl == oracle_bfs_levels(open_hand_v, 0);
      check(ok, "B.02 open levels == {1,2,3,4,4,5,2,3,4} == the plain-loop "
                "BFS oracle");
    }
    check(par[5] == 4 && par[8] == 7 && par[0] == NPOS,
          "B.03 parents : 5<-4 , 8<-7 , depot<-none");
  }
  {
    std::vector<uintlen_t> lvl(9, 0), ord(9, 0), par(9, 0);
    (void)calculate_breadth_first_levels_and_parent(
        lvl, ord, par, live_g, std::views::iota(uintlen_t(0), uintlen_t(1)),
        graph_ns::dummy_lambda_t{}, graph_ns::dummy_lambda_t{},
        graph_ns::dummy_lambda_t{});
    const uintlen_t want[]{1, 2, 3, 4, 4, 5, 2, 3, 4};
    bool ok = true;
    for (uintlen_t i = 0; i < 9; ++i)
      ok = ok && lvl[i] == want[i];
    check(ok, "B.04 LIVE depot legs == the same table ( closing the two "
              "back-bridges never lengthened them )");
  }

  // -- the named-station registry ( graph_from_sparse_id_edges_t ) ----------
  using eid_t = edge_id_t<version_t{}>;
  const std::vector<eid_t> named_arcs{eid_t{0, 100, 205}, eid_t{1, 100, 307},
                                      eid_t{2, 205, 412}, eid_t{3, 307, 412},
                                      eid_t{4, 412, 500}, eid_t{5, 500, 611},
                                      eid_t{6, 611, 412}, eid_t{7, 100, 205}};
  std::vector<uintlen_t> em_old, em_new, em_from, em_to, nm_var, nm_idx;
  const graph_from_sparse_id_edges_t<version_t{}> named_full{
      named_arcs, [](const eid_t &) noexcept { return true; },
      [&](const eid_t &old_e, const eid_t &new_e) noexcept {
        em_old.push_back(old_e.index);
        em_new.push_back(new_e.index);
        em_from.push_back(new_e.from);
        em_to.push_back(new_e.to);
      },
      [&](uintlen_t var, uintlen_t idx) noexcept {
        nm_var.push_back(var);
        nm_idx.push_back(idx);
      },
      false};
  check(idx_is(named_full.sorted_var_of_index, {100, 205, 307, 412, 500, 611}),
        "N.01 sorted_var_of_index == {100,205,307,412,500,611}");
  check(named_full.graph.node_count() == 6 &&
            named_full.graph.edge_count() == 8,
        "N.02 named build : 6 stations , 8 arcs");
  check(flat_is(named_full.graph, {1, 1, 2, 3, 3, 4, 5, 3}),
        "N.03 named flat edges == {1,1,2,3,3,4,5,3}");
  check(idx_is(named_full.graph.nodes_index, {0, 3, 4, 5, 6, 7}),
        "N.04 named nodes_index == {0,3,4,5,6,7}");
  check(row_is(named_full.graph, 0, {1, 1, 2}),
        "N.05 station 100 's row == {1,1,2} ( the parallel arc rides )");
  check(em_old.size() == 8 && em_old[7] == 6 && em_new[7] == 7 &&
            em_from[7] == 5 && em_to[7] == 3,
        "N.06 edge_maping pair 6 ( 611->412 ) lands as the LAST new edge "
        "{7,5,3}");
  check(em_old[1] == 7 && em_new[1] == 1 && em_from[1] == 0 && em_to[1] == 1,
        "N.07 edge_maping pair 7 ( the duplicate ) lands as new edge 1");
  {
    const uintlen_t want_vars[]{100, 205, 307, 412, 500, 611};
    bool ok = nm_var.size() == 6 && nm_idx.size() == 6;
    for (uintlen_t i = 0; i < 6 && ok; ++i)
      ok = nm_var[i] == want_vars[i] && nm_idx[i] == i;
    check(ok, "N.08 node_mapping fires ( var , new index ) in order : "
              "100->0 ... 611->5");
  }
  check(named_full.get_index_of(412) == 3 &&
            named_full.checked_get_index_of(412) == 3,
        "N.09 get_index_of(412) == checked == 3");
  check(named_full.checked_get_index_of(999) == NPOS,
        "N.10 checked_get_index_of(999) == none ( the absent station )");
  check(named_full.get_index_of(999) == 6,
        "N.11 TRAP PIN : plain get_index_of(999) answers SIZE ( 6 ) , not "
        "-1");
  check(named_full.get_var_of(3) == 412 && named_full.get_var_of(0) == 100,
        "N.12 get_var_of roundtrips ( 3->412 , 0->100 )");
  {
    const graph_from_sparse_id_edges_t<version_t{}> named_open{
        named_arcs, [](const eid_t &e) noexcept { return e.index != 6; },
        [](const eid_t &, const eid_t &) noexcept {},
        [](uintlen_t, uintlen_t) noexcept {}, false};
    check(named_open.graph.edge_count() == 7 && named_open.graph.is_graph(),
          "N.13 keep face ( close arc 6 ) : 7 arcs , still a graph");
    check(row_is_empty(named_open.graph, 5) &&
              idx_is(named_open.graph.nodes_index, {0, 3, 4, 5, 6, 7}) &&
              named_open.graph.nodes_index[5] == named_open.graph.edge_count(),
          "N.14 keep face : station 611 keeps an EMPTY row ( its begin == "
          "edge_count ; var universe built before the keep )");
  }
  {
    std::vector<uintlen_t> kept_pairs;
    const graph_from_sparse_id_edges_t<version_t{}> named_dedup{
        named_arcs, [](const eid_t &) noexcept { return true; },
        [&](const eid_t &old_e, const eid_t &) noexcept {
          kept_pairs.push_back(old_e.index);
        },
        [](uintlen_t, uintlen_t) noexcept {}, true};
    bool dropped7 = kept_pairs.size() == 7;
    for (uintlen_t p : kept_pairs)
      dropped7 = dropped7 && p != 7;
    check(named_dedup.graph.edge_count() == 7 && dropped7,
          "N.15 dedup knob : pair 0 survives ( lowest index ) , pair 7 never "
          "fires edge_maping");
    check(row_is(named_dedup.graph, 0, {1, 2}),
          "N.16 dedup knob : station 100 's row == {1,2}");
  }
  {
    auto g = named_full.graph;
    const bool canon_before = g.is_canon_graph();
    const bool strict_before = g.is_sorted_unique_graph(false);
    const uintlen_t gz = g.graphize();
    const uintlen_t cz = g.canonicalize();
    check(canon_before && !strict_before && gz == 8 && cz == 7 &&
              g.is_sorted_unique_graph(false) && row_is(g, 0, {1, 2}),
          "N.17 graphize keeps parallels ( 8 ) , canonicalize collapses "
          "them ( 7 ) -- the canon/strict flag pair points OPPOSITE ways");
  }
  {
    const auto named_an =
        calculate_strongly_connected_components_canon_analysis(
            named_full.graph);
    check(named_an.sccs.node_count() == 4,
          "N.18 named SCC : 4 components ( the station circle merges 3 )");
    check(row_is(named_an.sccs, 0, {3, 4, 5}) &&
              named_full.get_var_of(3) == 412 &&
              named_full.get_var_of(4) == 500 &&
              named_full.get_var_of(5) == 611,
          "N.19 the station circle row == {412,500,611} ( via get_var_of )");
  }
  {
    const graph_from_sparse_id_edges_t<version_t{}> named_open{
        named_arcs, [](const eid_t &e) noexcept { return e.index != 6; },
        [](const eid_t &, const eid_t &) noexcept {},
        [](uintlen_t, uintlen_t) noexcept {}, false};
    const auto an = calculate_strongly_connected_components_canon_analysis(
        named_open.graph);
    bool none = an.scc_has_cycle.size() == 6;
    for (bool b : an.scc_has_cycle)
      none = none && !b;
    check(an.sccs.node_count() == 6 && none,
          "N.20 with arc 6 closed : 6 singleton components , no station "
          "circle");
  }

  // -- the degenerate day : all bridges closed ( the edgeless trio ) --------
  {
    const traversal_result_t<> empty_filtered =
        filtered_make_basic_forest(all_closed_rows_v);
    bool rows_empty =
        empty_filtered.node_count() == 9 && empty_filtered.edge_count() == 0;
    for (uintlen_t u = 0; u < 9; ++u)
      rows_empty = rows_empty && row_is_empty(empty_filtered, u);
    check(rows_empty && empty_filtered.is_graph(),
          "E.01 all-closed registry filters to : 9 cities , 0 roads , every "
          "row empty");
    check(idx_is(empty_filtered.nodes_index, {0, 0, 0, 0, 0, 0, 0, 0, 0}),
          "E.02 the filtered-empty nodes_index == nine zeros");
    const traversal_result_t<> empty_owning = make_edgeless_graph(9);
    check(empty_owning.node_count() == 9 && empty_owning.edge_count() == 0 &&
              empty_owning.is_graph(),
          "E.03 make_edgeless_graph(9) : the owning zero-arc CSR");
    check(empty_owning.nodes_index == empty_filtered.nodes_index &&
              empty_owning.edges == empty_filtered.edges,
          "E.04 owning edgeless == the filtered-empty build ( byte-equal )");
    const auto empty_view = make_edgeless_view(9);
    check(empty_view.node_count() == 9 && empty_view.edge_count() == 0 &&
              empty_view.invariant() && empty_view.is_graph(),
          "E.05 make_edgeless_view(9) : the non-owning view answers the "
          "same shape");
    {
      bool zeros = empty_view.begin_of_node(4) == 0;
      for (uintlen_t u = 0; u < 9; ++u)
        zeros = zeros && row_is_empty(empty_view, u);
      check(zeros, "E.06 the view 's rows are all empty ( nothing allocates )");
    }
    check(make_edgeless_view_of(live_g).node_count() == 9 &&
              make_edgeless_view_of(open_g).node_count() == 9,
          "E.07 make_edgeless_view_of derives the bound : 9 off both "
          "registries");
    const auto view_sccs = calculate_strongly_connected_components(empty_view);
    check(view_sccs.node_count() == 9 &&
              flat_is(view_sccs, {0, 1, 2, 3, 4, 5, 6, 7, 8}),
          "E.08 SCC through the VIEW : 9 singleton rows {0},{1},...,{8}");
    {
      auto [order, wc] =
          calculate_acyclic_graph_topological_sort_components(empty_view);
      bool ok = wc == 1 && order.size() == 9;
      for (uintlen_t i = 0; i < 9; ++i)
        ok = ok && order[i] == i;
      check(ok, "E.09 toposort through the VIEW : order {0..8} , one wave");
    }
    {
      const auto an =
          calculate_strongly_connected_components_canon_analysis(empty_owning);
      bool dag_empty =
          an.dag_of_sccs.node_count() == 9 && an.dag_of_sccs.edge_count() == 0;
      for (uintlen_t r = 0; r < 9; ++r)
        dag_empty = dag_empty && row_is_empty(an.dag_of_sccs, r);
      bool hc = an.scc_has_cycle.size() == 9;
      for (bool b : an.scc_has_cycle)
        hc = hc && !b;
      check(dag_empty && hc,
            "E.10 edgeless condensation : 9 empty dag rows , no cycle bits");
      check(an.sccs.node_count() == calculate_strongly_connected_components(
                                        make_edgeless_view_of(live_g))
                                        .node_count(),
            "E.11 view vs owning differential : both answer 9 components");
    }
    {
      std::vector<uintlen_t> lvl(9, 0), ord(9, 0), par(9, 0);
      auto r = calculate_breadth_first_levels_and_parent(
          lvl, ord, par, empty_view,
          std::views::iota(uintlen_t(0), uintlen_t(9)),
          graph_ns::dummy_lambda_t{}, graph_ns::dummy_lambda_t{},
          graph_ns::dummy_lambda_t{});
      bool ok = r.first == 1 && r.second == 9;
      for (uintlen_t i = 0; i < 9; ++i)
        ok = ok && lvl[i] == 1;
      check(ok, "E.12 BFS through the VIEW ( every city its own seed ) : "
                "levels all 1 , 9 visited");
    }
  }

  printf("filterworks : %d facts , %d failed\n", total, failed);
  return failed;
}

} // namespace filterworks_demo

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_usage_filterworks(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return filterworks_demo::run_filterworks();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GUARD_test_graph_users_usage_filterworks_FILE_
