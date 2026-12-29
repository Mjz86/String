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
// =============================================================================
// usage_filmset.hpp -- the "filmset" scenario : a film production scheduler .
//
// SCENARIO ( the employer 's product ) :
//   * scenes have prerequisite scenes -- the scene DAG must be shot in
//     dependency order ;
//   * scenes whose prereqs are all finished can shoot in PARALLEL -- a
//     parallel block is a SHOOT DAY ( a wave ) ;
//   * a prereq cycle ( circular script dependencies ) blocks every scene in
//     and below it ;
//   * the scheduler wants : the full shoot order , the wave count and each
//     wave 's scenes , the blocked set when a cycle exists , and the
//     per-scene event stream ( a scene becomes READY when its last prereq
//     finished ) .
//
// TARGET : mjz_lib/graph/toposort.hpp -- the toposort family .
//   the star : calculate_graph_sequenced_components_tuple  ( the tuple face )
//   plus : calculate_graph_sequenced_components           ( the pair face )
//           calculate_graph_sequenced_components_events    ( the 16-cb face )
//           calculate_acyclic_graph_topological_sort_components
//           calculate_acyclic_graph_topological_sort_waves
//           calculate_acyclic_graph_topological_sort_sequenced_components
//           calculate_acyclic_graph_sequenced_components
//           calculate_acyclic_graph_topological_sort_events ( the 7-cb face )
//           calculate_graph_topo_scc_order
//           calculate_graph_topo_sequenced_components
//           node_to_scc_map
//
// EDGE ORIENTATION ( decided before any code ) :
//   the lib 's CSR rows list the nodes a node POINTS AT , and the Kahn counts
//   IN-degree = unmet incoming prereqs .  so an edge A->B means
//   " A is a prereq of B " : row of scene A lists its DEPENDENTS .
//
// THE ORACLE ( independent , mine -- plain loops only ) :
//   run_my_kahn() below is a hand-written FIFO Kahn : degrees from the rows ,
//   seeds in ascending node order , FIFO queue , a node appended the moment
//   its degree hits 0 while the CURRENT wave is being drained .  every order
//   / wave / day expectation below is FIRST hand-derived on paper ( see the
//   derivation block ) and then cross-checked against run_my_kahn() .
//
// =============================================================================
// HAND DERIVATIONS ( the paper work -- written BEFORE compiling anything )
// =============================================================================
//
// FILMSET A -- " the clean 8-scene script " ( acyclic )
//   scene : 0 Cold Open , 1 Title Card , 2 Meet Hero , 3 Meet Villain ,
//           4 First Clash , 5 The Betrayal , 6 Finale , 7 Credits
//   prereqs ( the script supervisor 's list ) :
//     2 needs 0 ; 3 needs 1 ; 4 needs 2,3 ; 5 needs 2 ; 6 needs 4,5 ; 7 needs 6
//   dependents CSR ( edge prereq->dependent ) :
//     row0 {2} row1 {3} row2 {4,5} row3 {4} row4 {6} row5 {6} row6 {7} row7 {}
//   n=8 , m=8 .  in-degrees : [0,0,1,1,2,1,2,1]
//
//   plain Kahn ( hand ) :  seeds {0,1}
//     W1 : shoot 0 -> 0->2 frees 2 ; shoot 1 -> 1->3 frees 3   queue [2,3]
//     W2 : shoot 2 -> 2->4 (deg4 2->1) ; 2->5 frees 5 ;
//          shoot 3 -> 3->4 frees 4                            queue [5,4]
//     W3 : shoot 5 -> 5->6 (deg6 2->1) ; shoot 4 -> 4->6 frees 6   queue [6]
//     W4 : shoot 6 -> 6->7 frees 7                            queue [7]
//     W5 : shoot 7 ( no dependents )
//   => order [0 1 2 3 5 4 6 7] , wave count 5 , no blocked scenes .
//   => shoot days ( scene->day ) [1 1 2 2 3 3 4 5]
//   => waves {0,1} {2,3} {5,4} {6} {7}   ( note day 3 shoots 5 BEFORE 4 :
//        5 was freed while shooting 2 , 4 only while shooting 3 )
//   => ready stream ( deg hits 0 ) : 2@W1 3@W1 5@W2 4@W2 6@W3 7@W4
//   => edge_found pre-degrees ( node order then row order ) :
//        (0->2,0) (1->3,0) (2->4,0) (2->5,0) (3->4,1) (4->6,0) (5->6,1)
//        (6->7,0)
//   => node_found degrees [0,0,1,1,2,1,2,1] ( = prereq counts )
//
// FILMSET B -- " the circular script " : A + edge 6->4 ( the script doctor
//   demands Finale BEFORE First Clash -> 4 and 6 depend on each other )
//   rows : row0 {2} row1 {3} row2 {4,5} row3 {4} row4 {6} row5 {6}
//          row6 {7,4} row7 {}      n=8 , m=9
//   in-degrees : [0,0,1,1,3,1,2,1]
//
//   plain Kahn ( hand ) :  seeds {0,1}
//     W1 : shoot 0 ( frees 2 ) ; shoot 1 ( frees 3 )     queue [2,3]
//     W2 : shoot 2 -> 2->4 (deg4 3->2) ; 2->5 frees 5 ;
//          shoot 3 -> 3->4 (deg4 2->1)                    queue [5]
//     W3 : shoot 5 -> 5->6 (deg6 2->1)                    queue []
//   => order [0 1 2 3 5 | -1 -1 -1] , wave count 3 , blocked {4,6,7}
//      ( the -1 padding is TAIL-positional : slot i holds the i-th ordered
//        scene , the -1 s only ever trail -- 3 trailing sentinels here )
//   => days [1 1 2 2 0 3 0 0]   ( 0 = never sequenced = blocked )
//
//   SCCs ( hand ) : singletons {0} {1} {2} {3} {5} {7} and the circle {4,6}
//   call-sheet rows ( row = one shooting unit , row holds its member scenes ) :
//     row0 {0} row1 {1} row2 {2} row3 {3} row4 {4,6} row5 {5} row6 {7}   s=7
//   complemented map ( node -> ~row ) :
//     0:-1 1:-2 2:-3 3:-4 4:-5 5:-6 6:-5 ( shares row 4 with scene 4 ) 7:-7
//   condensation ( inter-unit edges ) :
//     s0->s2 ( 0->2 ) ; s1->s3 ( 1->3 ) ; s2->s4 ( 2->4 ) ; s2->s5 ( 2->5 ) ;
//     s3->s4 ( 3->4 ) ; s5->s4 ( 5->6 ) ; s4->s6 ( 6->7 )
//     intra : 4->6 and 6->4 ( both inside row 4 )
//   condensation in-degrees : s0:0 s1:0 s2:1 s3:1 s4:3 s5:1 s6:1
//
//   scc Kahn ( hand ) :  seeds {s0,s1}
//     W1 : s0 ( frees s2 ) ; s1 ( frees s3 )
//     W2 : s2 -> s4 deg 3->2 , frees s5 ; s3 -> s4 deg 2->1
//     W3 : s5 -> 5->6 frees s4
//     W4 : s4 = the circular unit {4,6} -- multi-member -> NEGATED day :
//          members in row order : scene 4 ( intra 4->6 ) , scene 6
//          ( 6->7 frees s6 ; intra 6->4 )  => days -4 for BOTH 4 and 6
//     W5 : s6 = credits unit {7} -> day +5
//   => tuple : ( waves [1 1 2 2 -4 3 -4 5] ,
//                compl map [-1 -2 -3 -4 -5 -6 -5 -7] ,
//                scc order [0 1 2 3 5 4 6]  ( no -1 : a condensation is a DAG )
//                , wave count 5 )
//   => the plain scheduler BLOCKS 4,6,7 ; the unit scheduler SEQUENCES the
//      circular block as one negated day-4 unit and still gives Credits
//      ( 7 ) day +5 .  two different answers , both correct for their face .
//   => raw map ( node_to_scc_map ) [0 1 2 3 4 5 4 6] ( NOT complemented )
//   => topo-ordered unit rows : [{0},{1},{2},{3},{5},{4,6},{7}]
//      ( row starts [0 1 2 3 4 5 7] , flat members [0 1 2 3 5 4 6 7] )
//
// FILMSET B-missing -- the call sheet FORGOT scene 7 ( rows drop row6 {7} ):
//   node 7 is in no row -> the " null scc " path : node 7 skipped in the
//   degree pass ( null_scc_node_found ) , edge 6->7 skipped both passes
//   ( null_scc_edge_found at the degree pass , null_scc_edge_remove at W4 ) ,
//   compl map[7] stays 0 ( the " 0 means in-no-scc " encoding ) , day 0 .
//   scc waves : W1 {s0,s1} W2 {s2,s3} W3 {s5} W4 {s4}  => wave count 4 ,
//   scc order [0 1 2 3 5 4] , waves [1 1 2 2 -4 3 -4 0] .
//
// EARLY EXIT ( hand , the callback contract -- a false return HEALS the
//   walk , the enclosing scope just carries on ) :
//   plain , veto at node 2 ( node_entry returns true ) :
//     W1 drains fully ( 2 and 3 get freed ) ; W2 starts , dequeues 2 ,
//     node_entry(2) vetoes -> break ; wave_exit returns false -> head==tail
//     -> stop .  => 2 wave_entry events ( the ABORTED day 2 counts ) ,
//     order [0 1 2 3 | -1 x4] ( 2 was dequeued before the abort ) ,
//     node_entry 3x , node_exit 2x , edge_remove 2x ,
//     captured days [1 1 2 0 0 0 0 0] .
//   plain , veto every wave_entry : stop before any dequeue ; the final fill
//     clobbers from tail=0 -> order ALL -1 , 1 wave counted , node_entry 0x .
//   scc , veto every node_entry : W1 dequeues s0 then s1 ; each vetoes at
//     its first member ; scc_exit returns false -> the for CONTINUES to the
//     next unit ( healed ) -> both units exit , wave_exit ends the loop ->
//     wave count 1 , scc order [0 1 | -1 x5] , all days 0 , node_entry 2x .
//   scc , veto every wave_entry : the fill clobbers from tail=0 -> the whole
//     unit order becomes -1 ( 7 sentinels ) , wave count 1 .
//
// FILMSET C -- the QUICKSTART 's canonical circle : rows {1} {2} {0} {} :
//   plain : only scene 3 is free -> order [3 -1 -1 -1] , wave count 1 ,
//   blocked {0,1,2} , days [0 0 0 1] , waves {3} .
//   units [{0,1,2},{3}] : the condensation has no inter edges , both units
//     seed : W1 shoots the circle as ONE negated unit ( days [-1 -1 -1 1] )
//     plus free 3 ( +1 ) -> scc order [0 1] , wave count 1 ,
//     compl map [-1 -1 -1 -2] , raw map [0 0 0 1] .
//
// FILMSET D -- the BAD call sheet : rows {1} {0,2} {} {} ( n=4 ) :
//   edges 0->1 1->0 ( the circle 0<->1 ) and 1->2 ( 2 waits on 1 ) , 3 free .
//   plain : order [3 -1 -1 -1] , wave count 1 , blocked {0,1,2} .
//   WRONG units ( each scene alone -- rows {0},{1},{2},{3} ) : the unit graph
//     itself is circular ( s0<->s1 , s1->s2 ) -> only s3 seeds ->
//     scc order [3 | -1 -1 -1] ( the -1 TAIL at unit level ) , wave count 1 ,
//     days [0 0 0 1] , compl map [-1 -2 -3 -4] .
//   TRUE units [{0,1},{2},{3}] : condensation s0->s1 ; seeds {s0,s2} ->
//     W1 the circle unit {0,1} ( negated day -1 ) + free {3} ( day +1 ) ,
//     W2 {2} ( day +2 ) -> waves [-1 -1 2 1] , scc order [0 2 1] ,
//     wave count 2 , topo rows [{0,1},{3},{2}] .
//
// DEGENERATE : empty graph -> order [] wave count 0 ; single scene -> order
//   [0] wave count 1 , waves {0} , days [1] .
//
// =============================================================================

#include "../../csr.hpp"      // make_basic_forest / make_inv ( guarded twice )
#include "../../toposort.hpp" // the family under test ( pulls csr.hpp itself )

#ifndef MJZ_GUARD_test_graph_users_usage_filmset_FILE_
#define MJZ_GUARD_test_graph_users_usage_filmset_FILE_

using namespace mjz;           // the scalars
using namespace mjz::graph_ns; // the graph family

namespace filmset_demo {
namespace {

// ---------------------------------------------------------------------------
// THE INDEPENDENT ORACLE : my own FIFO Kahn , plain vectors and loops only .
// seeds in ascending node order , FIFO queue , append a node the moment its
// in-degree hits 0 while draining the current wave .  nothing from the lib .
// ---------------------------------------------------------------------------
struct oracle_t {
  std::vector<uintlen_t> order{};   // position -> scene ( processed only )
  std::vector<uintlen_t> wave_of{}; // scene -> 1-based day , 0 = blocked
  uintlen_t waves{};
};

oracle_t run_my_kahn(const std::vector<std::vector<uintlen_t>> &rows) noexcept {
  oracle_t o{};
  const uintlen_t n = uintlen_t(rows.size());
  std::vector<uintlen_t> deg(n, 0);
  for (uintlen_t u = 0; u < n; ++u)
    for (uintlen_t v : rows[u])
      ++deg[v];
  std::vector<uintlen_t> que{};
  for (uintlen_t u = 0; u < n; ++u)
    if (!deg[u])
      que.push_back(u);
  o.wave_of.assign(n, 0);
  uintlen_t tail = 0;
  while (tail != que.size()) {
    ++o.waves;
    const uintlen_t head = uintlen_t(que.size());
    for (uintlen_t k = tail; k < head; ++k) {
      const uintlen_t u = que[k];
      o.order.push_back(u);
      o.wave_of[u] = o.waves;
      for (uintlen_t v : rows[u])
        if (!--deg[v])
          que.push_back(v);
    }
    tail = head;
  }
  return o;
}

// blocked = every scene absent from the oracle 's processed order ( plain
// loops , independent of the lib 's -1 encoding )
std::vector<uintlen_t> blocked_of(const oracle_t &o) noexcept {
  std::vector<uintlen_t> seen(o.wave_of.size(), 0), blocked{};
  for (uintlen_t v : o.order)
    seen[v] = 1;
  for (uintlen_t v = 0; v < seen.size(); ++v)
    if (!seen[v])
      blocked.push_back(v);
  return blocked;
}

// my own reachability closure ( for " blocked BELOW the cycle " )
std::vector<uintlen_t>
reachable_from(const std::vector<std::vector<uintlen_t>> &rows,
               const std::vector<uintlen_t> &seeds) noexcept {
  const uintlen_t n = uintlen_t(rows.size());
  std::vector<uintlen_t> mark(n, 0), out{};
  for (uintlen_t s : seeds)
    mark[s] = 1;
  bool grew = true;
  while (grew) {
    grew = false;
    for (uintlen_t u = 0; u < n; ++u)
      if (mark[u])
        for (uintlen_t v : rows[u])
          if (!mark[v]) {
            mark[v] = 1;
            grew = true;
          }
  }
  for (uintlen_t v = 0; v < n; ++v)
    if (mark[v])
      out.push_back(v);
  return out;
}

// a CSR row as a plain vector
std::vector<uintlen_t> row_vec(const auto &g, uintlen_t i) noexcept {
  auto r = g.get_row_of(i);
  return std::vector<uintlen_t>(r.begin(), r.end());
}
// every CSR row as a plain table
std::vector<std::vector<uintlen_t>> rows_of(const auto &g) noexcept {
  std::vector<std::vector<uintlen_t>> out{};
  out.reserve(g.node_count());
  for (uintlen_t i = 0; i < g.node_count(); ++i)
    out.push_back(row_vec(g, i));
  return out;
}

// the TAIL-POSITIONAL -1 contract : slot i holds the i-th ordered scene ,
// the sentinels only ever trail .  processed = the oracle 's count .
bool tail_contract_ok(const std::vector<uintlen_t> &order,
                      uintlen_t processed) noexcept {
  if (order.size() < processed)
    return false;
  for (uintlen_t i = 0; i < processed; ++i)
    if (order[i] == uintlen_t(-1))
      return false;
  for (uintlen_t i = processed; i < order.size(); ++i)
    if (order[i] != uintlen_t(-1))
      return false;
  return true;
}

// ---------------------------------------------------------------------------
// the captured event stream of the plain 7-callback kernel
// ---------------------------------------------------------------------------
struct plain_log_t {
  std::vector<std::array<uintlen_t, 3>> edge_found{}; // ( from , to , pre-deg )
  std::vector<std::array<uintlen_t, 2>> node_found{}; // ( node , degree )
  std::vector<uintlen_t> node_entry{};                // dequeue order
  std::vector<uintlen_t> node_exit{};
  std::vector<std::array<uintlen_t, 3>>
      edge_removed{}; // ( from , to , post-deg )
  std::vector<std::pair<uintlen_t, std::vector<uintlen_t>>> wave_entry{};
  std::vector<std::pair<uintlen_t, std::vector<uintlen_t>>> wave_exit{};
  std::vector<uintlen_t> day_of{}; // MY capture : day at node_entry ( shoot )
  uintlen_t now{};                 // running wave ( set at wave_entry )
};

// drive the plain events kernel with full capture ; entry_veto says whether
// node_entry vetoes ( the early-exit protocol ) -- always false for normal
void drive_plain(const traversal_result_t<> &g, plain_log_t &log,
                 auto &&entry_veto) noexcept {
  calculate_acyclic_graph_topological_sort_events<>(
      g,
      /* edge_found  */
      [&](auto e, auto d) noexcept -> bool {
        log.edge_found.push_back({e.from, e.to, d});
        return false;
      },
      /* node_found  */
      [&](auto nd, auto d) noexcept -> bool {
        log.node_found.push_back({nd, d});
        return false;
      },
      /* node_entry  */
      [&](auto nd) noexcept -> bool {
        log.node_entry.push_back(nd);
        log.day_of[nd] = log.now;
        return bool(entry_veto(nd));
      },
      /* node_exit   */
      [&](auto nd, auto) noexcept -> bool {
        log.node_exit.push_back(nd);
        return false;
      },
      /* edge_remove */
      [&](auto e, auto d) noexcept -> bool {
        log.edge_removed.push_back({e.from, e.to, d});
        return false;
      },
      /* wave_entry  */
      [&](auto w, auto sp) noexcept -> bool {
        log.now = w;
        log.wave_entry.push_back(
            {w, std::vector<uintlen_t>(sp.begin(), sp.end())});
        return false;
      },
      /* wave_exit   */
      [&](auto w, auto sp, auto) noexcept -> bool {
        log.wave_exit.push_back(
            {w, std::vector<uintlen_t>(sp.begin(), sp.end())});
        return false; // returning false HEALS an early exit
      });
}

// ---------------------------------------------------------------------------
// the captured event stream of the 16-callback unit kernel .
// NOTE : the requires-clause names some callbacks ' args in the OPPOSITE
// order from the real call site ( e.g. node_entry is called ( node , scc )
// though the clause names ( from_scc , node ) ) -- generic lambdas dodge it .
// ---------------------------------------------------------------------------
struct scc_log_t {
  std::vector<std::array<uintlen_t, 2>> scc_found{}; // ( unit , degree )
  std::vector<std::array<uintlen_t, 5>>
      edge_found{}; // ( f , t , fu , tu , pre-deg )
  std::vector<std::array<uintlen_t, 3>> same_found{}; // ( f , t , unit )
  std::vector<std::array<uintlen_t, 3>> null_found{}; // ( f , t , unit )
  std::vector<uintlen_t> null_node{};                 // ( node )
  std::vector<std::array<uintlen_t, 2>> node_entry{}; // ( scene , unit )
  std::vector<std::array<uintlen_t, 4>>
      node_exit{}; // ( scene , unit , early , self_seq )
  std::vector<std::array<uintlen_t, 6>>
      edge_removed{}; // ( f , t , fu , tu , post-deg , day )
  std::vector<std::array<uintlen_t, 3>> same_removed{}; // ( f , t , unit )
  std::vector<std::array<uintlen_t, 3>> null_removed{}; // ( f , t , unit )
  std::vector<std::pair<uintlen_t, std::vector<intlen_t>>> wave_entry{};
  std::vector<std::pair<uintlen_t, std::vector<intlen_t>>> wave_exit{};
  uintlen_t now{};
  uintlen_t scc_node_entry_cnt{}, scc_node_exit_cnt{};
  uintlen_t scc_entry_cnt{}, scc_exit_cnt{};
};

void drive_scc(const traversal_result_t<> &units, const traversal_result_t<> &g,
               scc_log_t &log) noexcept {
  calculate_graph_sequenced_components_events<>(
      units, g,
      /*  1 wave_exit  */
      [&](auto w, auto sp, auto) noexcept -> bool {
        log.wave_exit.push_back(
            {w, std::vector<intlen_t>(sp.begin(), sp.end())});
        return false;
      },
      /*  2 wave_entry */
      [&](auto w, auto sp) noexcept -> bool {
        log.now = w;
        log.wave_entry.push_back(
            {w, std::vector<intlen_t>(sp.begin(), sp.end())});
        return false;
      },
      /*  3 scc_found  */
      [&](auto u, auto d) noexcept -> bool {
        log.scc_found.push_back({u, d});
        return false;
      },
      /*  4 node_exit  */
      [&](auto nd, auto u, auto early, auto self_seq) noexcept -> bool {
        log.node_exit.push_back({nd, u, early ? 1u : 0u, self_seq ? 1u : 0u});
        return false;
      },
      /*  5 node_entry */
      [&](auto nd, auto u) noexcept -> bool {
        log.node_entry.push_back({nd, u});
        return false;
      },
      /*  6 scc_entry */
      [&](auto) noexcept -> bool {
        ++log.scc_entry_cnt;
        return false;
      },
      /*  7 scc_exit  */
      [&](auto, auto) noexcept -> bool {
        ++log.scc_exit_cnt;
        return false;
      },
      /*  8 edge_remove ( inter-unit ) */
      [&](auto e, auto fu, auto tu, auto d) noexcept -> bool {
        log.edge_removed.push_back({e.from, e.to, fu, tu, d, log.now});
        return false;
      },
      /*  9 same_scc_edge_remove */
      [&](auto e, auto u) noexcept -> bool {
        log.same_removed.push_back({e.from, e.to, u});
        return false;
      },
      /* 10 null_scc_edge_remove */
      [&](auto e, auto u) noexcept -> bool {
        log.null_removed.push_back({e.from, e.to, u});
        return false;
      },
      /* 11 edge_found ( inter-unit ) */
      [&](auto e, auto fu, auto tu, auto d) noexcept -> bool {
        log.edge_found.push_back({e.from, e.to, fu, tu, d});
        return false;
      },
      /* 12 same_scc_edge_found */
      [&](auto e, auto u) noexcept -> bool {
        log.same_found.push_back({e.from, e.to, u});
        return false;
      },
      /* 13 null_scc_edge_found */
      [&](auto e, auto u) noexcept -> bool {
        log.null_found.push_back({e.from, e.to, u});
        return false;
      },
      /* 14 null_scc_node_found */
      [&](auto nd) noexcept -> bool {
        log.null_node.push_back(nd);
        return false;
      },
      /* 15 scc_node_found_entry */
      [&](auto, auto) noexcept -> bool {
        ++log.scc_node_entry_cnt;
        return false;
      },
      /* 16 scc_node_found_exit  */
      [&](auto, auto, auto) noexcept -> bool {
        ++log.scc_node_exit_cnt;
        return false;
      });
}

// ---------------------------------------------------------------------------
// the constexpr replay ( the whole family is MJZ_CX_FN == constexpr )
// ---------------------------------------------------------------------------
namespace cx_replay_ {
constexpr auto plain_a() noexcept {
  auto g = make_basic_forest<>(std::vector<std::vector<uintlen_t>>{
      {2}, {3}, {4, 5}, {4}, {6}, {6}, {7}, {}});
  return calculate_acyclic_graph_topological_sort_components<>(g);
}
constexpr auto tuple_b() noexcept {
  auto g = make_basic_forest<>(std::vector<std::vector<uintlen_t>>{
      {2}, {3}, {4, 5}, {4}, {6}, {6}, {7, 4}, {}});
  auto s = make_basic_forest<>(std::vector<std::vector<uintlen_t>>{
      {0}, {1}, {2}, {3}, {4, 6}, {5}, {7}});
  return calculate_graph_sequenced_components_tuple<>(s, g);
}
static_assert(plain_a().second == 5, "cx : filmset A wave count");
static_assert(plain_a().first.size() == 8, "cx : filmset A order size");
static_assert(plain_a().first[4] == 5 && plain_a().first[5] == 4,
              "cx : filmset A day-3 order ( 5 before 4 )");
static_assert(tuple_b().get<3>() == 5, "cx : filmset B tuple wave count");
static_assert(tuple_b().get<0>().size() == 8,
              "cx : filmset B tuple waves size");
static_assert(tuple_b().get<0>()[4] == intlen_t(-4) &&
                  tuple_b().get<0>()[6] == intlen_t(-4),
              "cx : filmset B circular unit negated day");
static_assert(tuple_b().get<1>()[6] == intlen_t(-5),
              "cx : filmset B scene 6 shares unit 4");
static_assert(tuple_b().get<2>().size() == 7, "cx : filmset B unit order size");
static_assert(tuple_b().get<2>()[5] == 4, "cx : filmset B unit order slot 5");
} // namespace cx_replay_

// small literal builders ( to keep each check one line )
std::vector<intlen_t> iv(std::initializer_list<int64_t> l) noexcept {
  std::vector<intlen_t> out{};
  for (int64_t v : l)
    out.push_back(intlen_t(v));
  return out;
}
std::vector<uintlen_t> uv(std::initializer_list<uint64_t> l) noexcept {
  std::vector<uintlen_t> out{};
  for (uint64_t v : l)
    out.push_back(uintlen_t(v));
  return out;
}

} // namespace
} // namespace filmset_demo

namespace filmset_demo {

inline int run_filmset() noexcept {
  int failed = 0;
  uintlen_t total = 0;
  auto check = [&failed, &total](bool ok, const char *name) noexcept {
    std::printf("[%s] %s\n", ok ? "PASS" : "FAIL", name);
    ++total;
    if (!ok)
      ++failed;
  };

  // =====================================================================
  // FILMSET A -- the clean 8-scene script
  // =====================================================================
  const std::vector<std::vector<uintlen_t>> a_rows{{2}, {3}, {4, 5}, {4},
                                                   {6}, {6}, {7},    {}};
  const traversal_result_t<> filmset_a = make_basic_forest<>(a_rows);
  const oracle_t ora = run_my_kahn(a_rows);

  check(filmset_a.is_graph() && filmset_a.node_count() == 8 &&
            filmset_a.edge_count() == 8,
        "A01 the dependents CSR is a graph : 8 scenes , 8 prereq edges");
  check(rows_of(filmset_a) == a_rows,
        "A02 rows read back == the hand table {2}{3}{4,5}{4}{6}{6}{7}{}");

  // the script supervisor 's list is PREREQS ( the inverse view ) : row of
  // scene = its prereqs .  make_inv() must give exactly the dependents CSR .
  const std::vector<std::vector<uintlen_t>> a_prereq_rows{
      {}, {}, {0}, {1}, {2, 3}, {2}, {4, 5}, {6}};
  const traversal_result_t<> prereq_view = make_basic_forest<>(a_prereq_rows);
  const traversal_result_t<> flipped = prereq_view.make_inv();
  check(flipped.edges == filmset_a.edges &&
            flipped.nodes_index == filmset_a.nodes_index,
        "A03 make_inv() of the prereq listing == the dependents CSR");

  // --- the full shoot order ( components face ) ---
  auto [order_a, wc_a] =
      calculate_acyclic_graph_topological_sort_components<>(filmset_a);
  check(wc_a == 5, "A04 components wave count == 5 ( hand : 5 shoot days )");
  check(order_a.size() == 8 && std::find(order_a.begin(), order_a.end(),
                                         uintlen_t(-1)) == order_a.end(),
        "A05 clean script : order has 8 real slots , zero sentinels");
  check(order_a == uv({0, 1, 2, 3, 5, 4, 6, 7}),
        "A06 order == hand table 0 1 2 3 5 4 6 7");
  check(order_a == ora.order, "A07 order == my independent Kahn oracle");
  check(order_a[4] == 5 && order_a[5] == 4,
        "A08 day 3 shoots 5 BEFORE 4 ( freed while shooting 2 resp . 3 )");

  // --- shoot days ( the waves face ) ---
  const traversal_result_t<> days_a =
      calculate_acyclic_graph_topological_sort_waves<>(filmset_a);
  check(days_a.node_count() == 5 && days_a.edge_count() == 8,
        "A09 waves CSR : 5 rows ( days ) , 8 member slots");
  const std::vector<std::vector<uintlen_t>> a_days = rows_of(days_a);
  check(a_days == (std::vector<std::vector<uintlen_t>>{
                      {0, 1}, {2, 3}, {5, 4}, {6}, {7}}),
        "A10 the 5 shoot days == hand waves {0,1}{2,3}{5,4}{6}{7}");
  check(days_a.nodes_index == uv({0, 2, 4, 6, 7}),
        "A11 day rows start at CSR offsets 0 2 4 6 7");
  {
    std::vector<uintlen_t> flat{};
    for (const auto &d : a_days)
      flat.insert(flat.end(), d.begin(), d.end());
    check(flat == order_a, "A12 the waves face is the order carved into rows");
    check(!days_a.is_graph() && days_a.invariant(),
          "A13 waves rows hold GLOBAL scene ids : is_graph()==false , "
          "invariant()==true");
  }
  check(tail_contract_ok(order_a, uintlen_t(ora.order.size())),
        "A14 tail contract holds trivially ( zero sentinels on A )");

  // --- per-scene shoot day ( the sequenced faces ) ---
  auto [seq_a, seq_wc_a] =
      calculate_acyclic_graph_sequenced_components<>(filmset_a);
  check(seq_wc_a == 5, "A15 int-sequenced wave count == 5");
  check(std::vector<intlen_t>(seq_a.begin(), seq_a.begin() + 8) ==
            iv({1, 1, 2, 2, 3, 3, 4, 5}),
        "A16 per-scene days == hand [1 1 2 2 3 3 4 5]");
  check(std::vector<uintlen_t>(seq_a.begin(), seq_a.begin() + 8) == ora.wave_of,
        "A17 days == my Kahn oracle 's days");
  check(std::vector<intlen_t>(seq_a.begin() + 8, seq_a.end()) ==
            iv({0, 1, 2, 3, 5, 4, 6, 7}),
        "A18 the int flavor packs the order at [n,2n) : same 8 scenes");
  auto [useq_a, useq_wc_a] =
      calculate_acyclic_graph_topological_sort_sequenced_components<>(
          filmset_a);
  check(useq_wc_a == 5 && useq_a.size() == 16,
        "A19 uint twin : 2n=16 slots , wave count 5");
  check(std::vector<uintlen_t>(useq_a.begin(), useq_a.begin() + 8) ==
                uv({1, 1, 2, 2, 3, 3, 4, 5}) &&
            std::vector<uintlen_t>(useq_a.begin() + 8, useq_a.end()) ==
                uv({0, 1, 2, 3, 5, 4, 6, 7}),
        "A20 uint twin days + order copy == the int flavor ( no sentinels )");
  check(seq_a[6] == 4 && seq_a[7] == 5,
        "A21 spot : Finale ( 6 ) day 4 , Credits ( 7 ) day 5");

  // --- the per-scene event stream ( the 7-callback events face ) ---
  plain_log_t log_a{};
  log_a.day_of.assign(8, 0);
  drive_plain(filmset_a, log_a, [](uintlen_t) noexcept { return false; });
  check(log_a.edge_found == (std::vector<std::array<uintlen_t, 3>>{{0, 2, 0},
                                                                   {1, 3, 0},
                                                                   {2, 4, 0},
                                                                   {2, 5, 0},
                                                                   {3, 4, 1},
                                                                   {4, 6, 0},
                                                                   {5, 6, 1},
                                                                   {6, 7, 0}}),
        "A22 edge_found : 8 events with PRE-increment degrees ( hand )");
  check(
      log_a.node_found ==
          (std::vector<std::array<uintlen_t, 2>>{
              {0, 0}, {1, 0}, {2, 1}, {3, 1}, {4, 2}, {5, 1}, {6, 2}, {7, 1}}),
      "A23 node_found : every scene fires with its prereq count");
  check(log_a.node_entry == uv({0, 1, 2, 3, 5, 4, 6, 7}),
        "A24 node_entry fires in the shoot order");
  check(log_a.node_exit.size() == 8 && log_a.edge_removed.size() == 8,
        "A25 node_exit 8x , edge_remove 8x ( every scene , every edge )");
  check(log_a.wave_entry.size() == 5 && log_a.wave_exit.size() == 5,
        "A26 5 wave_entry + 5 wave_exit events");
  check(log_a.wave_entry ==
            (std::vector<std::pair<uintlen_t, std::vector<uintlen_t>>>{
                {1, {0, 1}}, {2, {2, 3}}, {3, {5, 4}}, {4, {6}}, {5, {7}}}),
        "A27 wave_entry spans == hand days , 1-based indexes");
  {
    // the READY stream : a scene becomes ready when its LAST prereq edge is
    // removed ( post-degree 0 ) -- ready DURING the day its last prereq shot
    std::vector<std::array<uintlen_t, 2>> ready{};
    for (const auto &e : log_a.edge_removed)
      if (e[2] == 0) {
        uintlen_t day = 0;
        for (const auto &w : log_a.wave_entry)
          if (std::find(w.second.begin(), w.second.end(), e[0]) !=
              w.second.end())
            day = w.first;
        ready.push_back({e[1], day});
      }
    check(ready == (std::vector<std::array<uintlen_t, 2>>{
                       {2, 1}, {3, 1}, {5, 2}, {4, 2}, {6, 3}, {7, 4}}),
          "A28 ready stream : 2,3 ready day1 ; 5,4 day2 ; 6 day3 ; 7 day4");
    check(log_a.day_of == uv({1, 1, 2, 2, 3, 3, 4, 5}),
          "A29 my own event-captured days == the sequenced face 's days");
    check(ready[3][0] == 4 && ready[3][1] == 2 && log_a.day_of[4] == 3,
          "A30 First Clash ( 4 ) ready day 2 , shoots day 3 ( one-day gap )");
  }

  // =====================================================================
  // FILMSET B -- the circular script ( edge 6->4 added )
  // =====================================================================
  const std::vector<std::vector<uintlen_t>> b_rows{{2}, {3}, {4, 5}, {4},
                                                   {6}, {6}, {7, 4}, {}};
  const traversal_result_t<> filmset_b = make_basic_forest<>(b_rows);
  const oracle_t orb = run_my_kahn(b_rows);
  auto [order_b, wc_b] =
      calculate_acyclic_graph_topological_sort_components<>(filmset_b);

  check(wc_b == 3, "B01 circular script : wave count == 3 ( hand )");
  check(order_b ==
            uv({0, 1, 2, 3, 5, uint64_t(-1), uint64_t(-1), uint64_t(-1)}),
        "B02 order == [0 1 2 3 5 | -1 -1 -1] ( hand )");
  check(std::vector<uintlen_t>(order_b.begin(), order_b.begin() + 5) ==
            orb.order,
        "B03 the 5 real slots == my Kahn oracle 's order");
  check(tail_contract_ok(order_b, 5),
        "B04 tail contract : slots 0..4 real , slots 5..7 all sentinel");
  check(std::count(order_b.begin(), order_b.end(), uintlen_t(-1)) == 3,
        "B05 exactly 3 trailing sentinels ( == the blocked count )");
  {
    // blocked set = complement of the order prefix ( my membership scan )
    std::vector<uintlen_t> seen(8, 0), blocked{};
    for (uintlen_t i = 0; i < 5; ++i)
      seen[order_b[i]] = 1;
    for (uintlen_t v = 0; v < 8; ++v)
      if (!seen[v])
        blocked.push_back(v);
    check(blocked == uv({4, 6, 7}) && blocked == blocked_of(orb),
          "B06 blocked set == {4,6,7} == my oracle 's complement");
    // the circle itself + everything BELOW it : my own reachability closure
    check(reachable_from(b_rows, {4, 6}) == uv({4, 6, 7}),
          "B07 the circle {4,6} blocks exactly itself + Credits 7 below it");
  }
  auto [seq_b, seq_wc_b] =
      calculate_acyclic_graph_sequenced_components<>(filmset_b);
  check(seq_wc_b == 3 &&
            std::vector<intlen_t>(seq_b.begin(), seq_b.begin() + 8) ==
                iv({1, 1, 2, 2, 0, 3, 0, 0}),
        "B08 int-sequenced days == [1 1 2 2 0 3 0 0] ( 0 = blocked )");
  check(std::vector<intlen_t>(seq_b.begin() + 8, seq_b.end()) ==
            iv({0, 1, 2, 3, 5, -1, -1, -1}),
        "B09 the int order copy keeps -1 sentinels ( signed flavor )");
  auto [useq_b, useq_wc_b] =
      calculate_acyclic_graph_topological_sort_sequenced_components<>(
          filmset_b);
  check(std::vector<uintlen_t>(useq_b.begin() + 8, useq_b.end()) ==
            uv({0, 1, 2, 3, 5, uint64_t(-1), uint64_t(-1), uint64_t(-1)}),
        "B10 uint twin order copy : the same tail as uintlen_t(-1)");
  const traversal_result_t<> days_b =
      calculate_acyclic_graph_topological_sort_waves<>(filmset_b);
  check(rows_of(days_b) ==
            (std::vector<std::vector<uintlen_t>>{{0, 1}, {2, 3}, {5}}),
        "B11 waves face : 3 days {0,1}{2,3}{5} -- blocked scenes just absent");
  check(days_b.node_count() == 3 && days_b.edge_count() == 5 &&
            days_b.nodes_index == uv({0, 2, 4}),
        "B12 waves CSR drops the padding : 3 rows , 5 members");

  // =====================================================================
  // FILMSET B -- the STAR : the tuple wrapper ( the call-sheet unit view )
  // =====================================================================
  const traversal_result_t<> units_b =
      make_basic_forest<>(std::vector<std::vector<uintlen_t>>{
          {0}, {1}, {2}, {3}, {4, 6}, {5}, {7}});
  check(!units_b.is_graph() && units_b.invariant(),
        "B13 the unit forest is a partition table , not a graph "
        "( member 7 >= 7 rows : is_graph false )");
  auto [waves_b, map_b, unit_order_b, unit_wc_b] =
      calculate_graph_sequenced_components_tuple<>(units_b, filmset_b);
  check(unit_wc_b == 5, "B14 TUPLE wave count == 5 ( unit view )");
  check(waves_b == iv({1, 1, 2, 2, -4, 3, -4, 5}),
        "B15 TUPLE[0] per-scene days : the circular unit NEGATED ( -4 )");
  check(waves_b.size() == 8 && map_b.size() == 8 && unit_order_b.size() == 7,
        "B16 TUPLE sizes : 8 days , 8 map slots , 7 unit-order slots");
  check(map_b == iv({-1, -2, -3, -4, -5, -6, -5, -7}),
        "B17 TUPLE[1] complemented map ~unit : scenes 4,6 share ~4");
  check(unit_order_b == iv({0, 1, 2, 3, 5, 4, 6}),
        "B18 TUPLE[2] unit order [0 1 2 3 5 4 6] , no sentinels ( DAG )");
  check(std::find(unit_order_b.begin(), unit_order_b.end(), intlen_t(-1)) ==
            unit_order_b.end(),
        "B19 a true condensation sequences every unit ( zero -1 padding )");

  // the pair face 's packed arena == the tuple 's three named regions
  auto [arena_b, arena_wc_b] =
      calculate_graph_sequenced_components<>(units_b, filmset_b);
  check(arena_b.size() == 23 && arena_wc_b == unit_wc_b,
        "B20 pair face : one packed arena of 2n+s=23 words , same count");
  check(std::vector<intlen_t>(arena_b.begin(), arena_b.begin() + 8) ==
                waves_b &&
            std::vector<intlen_t>(arena_b.begin() + 8, arena_b.begin() + 16) ==
                map_b &&
            std::vector<intlen_t>(arena_b.begin() + 16, arena_b.end()) ==
                unit_order_b,
        "B21 the tuple IS the arena carved into [0,n) [n,2n) [2n,2n+s)");

  // the raw map face ( the OTHER encoding of the same fact )
  {
    std::vector<uintlen_t> raw(9, 9999);
    node_to_scc_map(raw, units_b);
    check(
        std::vector<uintlen_t>(raw.begin(), raw.begin() + 8) ==
            uv({0, 1, 2, 3, 4, 5, 4, 6}),
        "B22 node_to_scc_map raw fill [0 1 2 3 4 5 4 6] ( NOT complemented )");
    check(raw[8] == 9999, "B23 node_to_scc_map leaves absent scenes UNTOUCHED "
                          "( uninit contract )");
    bool agree = true;
    for (uintlen_t v = 0; v < 8; ++v)
      if (intlen_t(~raw[v]) != map_b[v])
        agree = false;
    check(agree, "B24 the two encodings agree : ~raw == complemented map");
  }

  // the composite faces
  auto [ordered_units, topo_days, topo_wc] =
      calculate_graph_topo_sequenced_components<>(units_b, filmset_b);
  check(ordered_units.node_count() == 7 && ordered_units.edge_count() == 8 &&
            ordered_units.nodes_index == uv({0, 1, 2, 3, 4, 5, 7}),
        "B25 topo_sequenced : unit forest reordered , 7 rows , 8 members");
  check(rows_of(ordered_units) == (std::vector<std::vector<uintlen_t>>{
                                      {0}, {1}, {2}, {3}, {5}, {4, 6}, {7}}),
        "B26 topo rows == hand [{0},{1},{2},{3},{5},{4,6},{7}]");
  check(topo_days == waves_b && topo_wc == 5,
        "B27 topo_sequenced days+count == the tuple 's ( same engine )");
  const traversal_result_t<> just_order =
      calculate_graph_topo_scc_order<>(units_b, filmset_b);
  check(just_order.edges == ordered_units.edges &&
            just_order.nodes_index == ordered_units.nodes_index,
        "B28 topo_scc_order == the reordered forest alone");
  check(row_vec(just_order, 5) == uv({4, 6}),
        "B29 the circular unit sits at position 5 ( the day-4 slot )");

  // =====================================================================
  // FILMSET B -- the 16-callback unit event stream
  // =====================================================================
  scc_log_t slog{};
  drive_scc(units_b, filmset_b, slog);
  check(slog.scc_found ==
            (std::vector<std::array<uintlen_t, 2>>{
                {0, 0}, {1, 0}, {2, 1}, {3, 1}, {4, 3}, {5, 1}, {6, 1}}),
        "B30 scc_found : every unit with its condensation in-degree ( hand )");
  check(slog.scc_found[0][1] == 0 && slog.scc_found[1][1] == 0,
        "B31 units 0 and 1 are DAWN-ready ( in-degree 0 at seed time )");
  check(slog.edge_found ==
            (std::vector<std::array<uintlen_t, 5>>{{0, 2, 0, 2, 0},
                                                   {1, 3, 1, 3, 0},
                                                   {2, 4, 2, 4, 0},
                                                   {2, 5, 2, 5, 0},
                                                   {3, 4, 3, 4, 1},
                                                   {5, 6, 5, 4, 2},
                                                   {6, 7, 4, 6, 0}}),
        "B32 inter-unit edge_found : 7 events with PRE-increment degrees");
  check(
      slog.same_found ==
          (std::vector<std::array<uintlen_t, 3>>{{4, 6, 4}, {6, 4, 4}}),
      "B33 same_scc_edge_found fires exactly for the circle 's 2 inner edges");
  check(slog.same_removed ==
            (std::vector<std::array<uintlen_t, 3>>{{4, 6, 4}, {6, 4, 4}}),
        "B34 same_scc_edge_remove fires exactly twice ( at day 4 )");
  check(
      slog.node_entry ==
          (std::vector<std::array<uintlen_t, 2>>{
              {0, 0}, {1, 1}, {2, 2}, {3, 3}, {5, 5}, {4, 4}, {6, 4}, {7, 6}}),
      "B35 unit node_entry order 0 1 2 3 5 4 6 7 ( row order inside unit 4 )");
  {
    std::vector<uintlen_t> self_seq{};
    for (const auto &ne : slog.node_exit)
      if (ne[3])
        self_seq.push_back(ne[0]);
    check(self_seq == uv({4, 6}) && slog.node_exit.size() == 8,
          "B36 node_exit self-sequenced flag set exactly for scenes 4 and 6");
  }
  check(slog.wave_entry ==
            (std::vector<std::pair<uintlen_t, std::vector<intlen_t>>>{
                {1, {0, 1}}, {2, {2, 3}}, {3, {5}}, {4, {4}}, {5, {6}}}),
        "B37 unit wave_entry spans {0,1}{2,3}{5}{4}{6} ( hand )");
  {
    // the unit READY stream : edge_remove with post-degree 0
    std::vector<std::array<uintlen_t, 4>> ready{};
    for (const auto &e : slog.edge_removed)
      if (e[4] == 0)
        ready.push_back({e[3], e[5], e[0], e[1]});
    check(ready == (std::vector<std::array<uintlen_t, 4>>{{2, 1, 0, 2},
                                                          {3, 1, 1, 3},
                                                          {5, 2, 2, 5},
                                                          {4, 3, 5, 6},
                                                          {6, 4, 6, 7}}),
          "B38 unit ready stream : u2,u3 day1 ; u5 day2 ; the circle u4 day3 ; "
          "u6 day4");
    check(
        slog.edge_removed.size() == 7,
        "B39 inter-unit edge_remove : 7 events ( the 2 inner edges excluded )");
  }
  check(slog.null_node.empty() && slog.null_found.empty() &&
            slog.null_removed.empty(),
        "B40 zero null events ( every scene is on the call sheet )");
  check(slog.scc_node_entry_cnt == 8 && slog.scc_node_exit_cnt == 8,
        "B41 the degree pass visits every scene ( entry+exit 8x each )");
  check(slog.scc_entry_cnt == 7 && slog.scc_exit_cnt == 7 &&
            slog.wave_exit.size() == 5,
        "B42 7 unit entries+exits inside 5 unit waves");
  {
    // the pre/post degree asymmetry : the SAME value 2 seen as edge_found 's
    // pre-count ( 5->6 ) and edge_remove 's post-count ( 2->4 )
    bool seen_pre = false, seen_post = false;
    for (const auto &e : slog.edge_found)
      if (e[0] == 5 && e[1] == 6 && e[4] == 2)
        seen_pre = true;
    for (const auto &e : slog.edge_removed)
      if (e[0] == 2 && e[1] == 4 && e[4] == 2)
        seen_post = true;
    check(
        seen_pre && seen_post,
        "B43 edge_found reports PRE-count , edge_remove POST-count ( both 2 )");
  }

  // =====================================================================
  // FILMSET B -- the call sheet FORGOT scene 7 ( the null-unit path )
  // =====================================================================
  const traversal_result_t<> units_no7 = make_basic_forest<>(
      std::vector<std::vector<uintlen_t>>{{0}, {1}, {2}, {3}, {4, 6}, {5}});
  auto [waves_no7, map_no7, order_no7, wc_no7] =
      calculate_graph_sequenced_components_tuple<>(units_no7, filmset_b);
  check(wc_no7 == 4 && order_no7 == iv({0, 1, 2, 3, 5, 4}),
        "B44 forgotten scene : the last unit wave disappears -> count 4 , 6 "
        "units");
  check(map_no7[7] == 0,
        "B45 the forgotten scene 's map slot stays 0 ( 0 == in-no-unit )");
  check(waves_no7 == iv({1, 1, 2, 2, -4, 3, -4, 0}),
        "B46 the forgotten scene gets day 0 ( never sequenced )");
  scc_log_t slog_no7{};
  drive_scc(units_no7, filmset_b, slog_no7);
  check(slog_no7.null_node == uv({7}) && slog_no7.null_found.size() == 1 &&
            slog_no7.null_removed.size() == 1,
        "B47 null events : scene 7 at the degree pass + edge 6->7 twice");
  check(slog_no7.null_found[0][0] == 6 && slog_no7.null_found[0][1] == 7,
        "B48 the null edge found is exactly 6->7 ( the forgotten Credits )");

  // =====================================================================
  // EARLY EXIT -- the callback veto contract ( a false return HEALS )
  // =====================================================================
  {
    plain_log_t lg{};
    lg.day_of.assign(8, 0);
    drive_plain(filmset_a, lg, [](uintlen_t nd) noexcept { return nd == 2; });
    check(lg.wave_entry.size() == 2,
          "E01 veto at scene 2 : 2 days entered ( the ABORTED day 2 counts )");
    check(lg.node_entry == uv({0, 1, 2}),
          "E02 node_entry fired 0,1 then the vetoed 2 ( dequeued first )");
    check(lg.node_exit == uv({0, 1}) && lg.edge_removed.size() == 2,
          "E03 the vetoed scene never exits , its edges never remove");
    check(lg.day_of == uv({1, 1, 2, 0, 0, 0, 0, 0}),
          "E04 my captured days : scene 2 recorded day 2 , the rest 0");
  }
  {
    // veto EVERY wave_entry on the plain kernel
    std::vector<uintlen_t> node_entries{};
    auto res = calculate_acyclic_graph_topological_sort_events<>(
        filmset_a, [](auto &&...) noexcept -> bool { return false; },
        [](auto &&...) noexcept -> bool { return false; },
        [&](auto nd) noexcept -> bool {
          node_entries.push_back(nd);
          return false;
        },
        [](auto &&...) noexcept -> bool { return false; },
        [](auto &&...) noexcept -> bool { return false; },
        [&](auto, auto &&) noexcept -> bool { return true; }, // wave_entry
        [](auto &&...) noexcept -> bool { return false; });
    check(res.second == 1 && node_entries.empty(),
          "E05 wave_entry veto : day count 1 , zero scenes dequeued");
    check(res.first ==
              uv({uint64_t(-1), uint64_t(-1), uint64_t(-1), uint64_t(-1),
                  uint64_t(-1), uint64_t(-1), uint64_t(-1), uint64_t(-1)}),
          "E06 the post-exit fill clobbers the whole order -> all sentinels");
  }
  {
    // veto every node_entry on the 16-cb unit kernel
    std::vector<uintlen_t> entries{}, unit_exits{};
    auto res = calculate_graph_sequenced_components_events<>(
        units_b, filmset_b,
        [](auto &&...) noexcept -> bool { return false; }, // wave_exit
        [](auto &&...) noexcept -> bool { return false; }, // wave_entry
        [](auto &&...) noexcept -> bool { return false; }, // scc_found
        [](auto &&...) noexcept -> bool { return false; }, // node_exit
        [&](auto nd, auto) noexcept -> bool {
          entries.push_back(nd);
          return true;                                     // veto every scene
        },                                                 // node_entry
        [](auto &&...) noexcept -> bool { return false; }, // scc_entry
        [&](auto, auto) noexcept -> bool {
          unit_exits.push_back(1);
          return false; // heals -> the for moves on to the next unit
        },              // scc_exit
        [](auto &&...) noexcept -> bool { return false; }, // edge_remove
        [](auto &&...) noexcept -> bool {
          return false;
        }, // same_scc_edge_remove
        [](auto &&...) noexcept -> bool {
          return false;
        }, // null_scc_edge_remove
        [](auto &&...) noexcept -> bool { return false; }, // edge_found
        [](auto &&...) noexcept -> bool {
          return false;
        }, // same_scc_edge_found
        [](auto &&...) noexcept -> bool {
          return false;
        }, // null_scc_edge_found
        [](auto &&...) noexcept -> bool {
          return false;
        }, // null_scc_node_found
        [](auto &&...) noexcept -> bool {
          return false;
        }, // scc_node_found_entry
        [](auto &&...) noexcept -> bool {
          return false;
        }); // scc_node_found_exit
    check(res.second == 1 && entries == uv({0, 1}) && unit_exits.size() == 2,
          "E07 unit node_entry veto : 1 day , both seeds vetoed , 2 healed "
          "exits");
    check(std::vector<intlen_t>(res.first.begin() + 16, res.first.end()) ==
              iv({0, 1, -1, -1, -1, -1, -1}),
          "E08 unit order [0 1 | -1 -1 -1 -1 -1] ( seeds kept , 5 sentinels )");
    bool all_zero = true;
    for (uintlen_t i = 0; i < 8; ++i)
      if (res.first[i] != 0)
        all_zero = false;
    check(all_zero, "E09 no scene ever sequenced : all per-scene days stay 0");
  }
  {
    // veto every wave_entry on the unit kernel
    auto res = calculate_graph_sequenced_components_events<>(
        units_b, filmset_b,
        [](auto &&...) noexcept -> bool { return false; }, // wave_exit
        [](auto &&...) noexcept -> bool { return true; },  // wave_entry
        [](auto &&...) noexcept -> bool { return false; }, // scc_found
        [](auto &&...) noexcept -> bool { return false; }, // node_exit
        [](auto &&...) noexcept -> bool { return false; }, // node_entry
        [](auto &&...) noexcept -> bool { return false; }, // scc_entry
        [](auto &&...) noexcept -> bool { return false; }, // scc_exit
        [](auto &&...) noexcept -> bool { return false; }, // edge_remove
        [](auto &&...) noexcept -> bool {
          return false;
        }, // same_scc_edge_remove
        [](auto &&...) noexcept -> bool {
          return false;
        }, // null_scc_edge_remove
        [](auto &&...) noexcept -> bool { return false; }, // edge_found
        [](auto &&...) noexcept -> bool {
          return false;
        }, // same_scc_edge_found
        [](auto &&...) noexcept -> bool {
          return false;
        }, // null_scc_edge_found
        [](auto &&...) noexcept -> bool {
          return false;
        }, // null_scc_node_found
        [](auto &&...) noexcept -> bool {
          return false;
        }, // scc_node_found_entry
        [](auto &&...) noexcept -> bool {
          return false;
        }); // scc_node_found_exit
    check(std::vector<intlen_t>(res.first.begin() + 16, res.first.end()) ==
              iv({-1, -1, -1, -1, -1, -1, -1}),
          "E10 unit wave_entry veto : the fill clobbers EVERYTHING ( 7 "
          "sentinels )");
  }

  // =====================================================================
  // FILMSET C -- the QUICKSTART 's canonical circle
  // =====================================================================
  const std::vector<std::vector<uintlen_t>> c_rows{{1}, {2}, {0}, {}};
  const traversal_result_t<> filmset_c = make_basic_forest<>(c_rows);
  const oracle_t orc = run_my_kahn(c_rows);
  auto [order_c, wc_c] =
      calculate_acyclic_graph_topological_sort_components<>(filmset_c);
  check(order_c == uv({3, uint64_t(-1), uint64_t(-1), uint64_t(-1)}) &&
            wc_c == 1,
        "C01 the doc 's circle : order [3 -1 -1 -1] , wave count 1");
  check(blocked_of(orc) == uv({0, 1, 2}) && tail_contract_ok(order_c, 1),
        "C02 blocked {0,1,2} , the single real slot first ( tail contract )");
  auto [seq_c, seq_wc_c] =
      calculate_acyclic_graph_sequenced_components<>(filmset_c);
  check(std::vector<intlen_t>(seq_c.begin(), seq_c.begin() + 4) ==
            iv({0, 0, 0, 1}),
        "C03 per-scene days [0 0 0 1] ( blocked scenes stay 0 )");
  check(rows_of(calculate_acyclic_graph_topological_sort_waves<>(filmset_c)) ==
            (std::vector<std::vector<uintlen_t>>{{3}}),
        "C04 one shoot day {3}");
  const traversal_result_t<> units_c =
      make_basic_forest<>(std::vector<std::vector<uintlen_t>>{{0, 1, 2}, {3}});
  auto [waves_c, map_c, order_units_c, wc_units_c] =
      calculate_graph_sequenced_components_tuple<>(units_c, filmset_c);
  check(waves_c == iv({-1, -1, -1, 1}) && wc_units_c == 1,
        "C05 the circle shoots as ONE negated day-1 unit ; free 3 gets +1");
  check(map_c == iv({-1, -1, -1, -2}) && order_units_c == iv({0, 1}),
        "C06 compl map [-1 -1 -1 -2] , unit order [0 1]");
  {
    std::vector<uintlen_t> raw(4, 9999);
    node_to_scc_map(raw, units_c);
    check(raw == uv({0, 0, 0, 1}),
          "C07 raw map [0 0 0 1] ( all three circle scenes in unit 0 )");
  }
  check(rows_of(calculate_graph_topo_scc_order<>(units_c, filmset_c)) ==
            (std::vector<std::vector<uintlen_t>>{{0, 1, 2}, {3}}),
        "C08 topo unit rows keep the call-sheet order ( both units seed )");

  // =====================================================================
  // FILMSET D -- the BAD call sheet ( -1 padding at unit level )
  // =====================================================================
  const std::vector<std::vector<uintlen_t>> d_rows{{1}, {0, 2}, {}, {}};
  const traversal_result_t<> filmset_d = make_basic_forest<>(d_rows);
  auto [order_d, wc_d] =
      calculate_acyclic_graph_topological_sort_components<>(filmset_d);
  check(order_d == uv({3, uint64_t(-1), uint64_t(-1), uint64_t(-1)}) &&
            wc_d == 1,
        "D01 plain : order [3 -1 -1 -1] , wave count 1");
  check(rows_of(calculate_acyclic_graph_topological_sort_waves<>(filmset_d)) ==
            (std::vector<std::vector<uintlen_t>>{{3}}),
        "D02 plain waves : one day {3}");
  const traversal_result_t<> bad_units = make_basic_forest<>(
      std::vector<std::vector<uintlen_t>>{{0}, {1}, {2}, {3}});
  auto [waves_bad, map_bad, order_bad, wc_bad] =
      calculate_graph_sequenced_components_tuple<>(bad_units, filmset_d);
  check(order_bad == iv({3, -1, -1, -1}) && wc_bad == 1,
        "D03 WRONG call sheet : unit order [3 | -1 -1 -1] ( -1 tail at unit "
        "level )");
  check(waves_bad == iv({0, 0, 0, 1}) && map_bad == iv({-1, -2, -3, -4}),
        "D04 wrong sheet : days [0 0 0 1] , compl map [-1 -2 -3 -4]");
  const traversal_result_t<> true_units = make_basic_forest<>(
      std::vector<std::vector<uintlen_t>>{{0, 1}, {2}, {3}});
  auto [waves_true, map_true, order_true, wc_true] =
      calculate_graph_sequenced_components_tuple<>(true_units, filmset_d);
  check(waves_true == iv({-1, -1, 2, 1}) && order_true == iv({0, 2, 1}) &&
            wc_true == 2,
        "D05 TRUE call sheet : circle unit day -1 , free 3 day +1 , scene 2 "
        "day +2");
  check(map_true == iv({-1, -1, -2, -3}),
        "D06 true sheet compl map [-1 -1 -2 -3] ( scenes 0,1 share unit 0 )");
  auto [topo_u, topo_w, topo_c_] =
      calculate_graph_topo_sequenced_components<>(true_units, filmset_d);
  check(rows_of(topo_u) ==
            (std::vector<std::vector<uintlen_t>>{{0, 1}, {3}, {2}}),
        "D07 topo rows [{0,1},{3},{2}] : unit order [0 2 1] applied to rows");
  check(topo_w == iv({-1, -1, 2, 1}) && topo_c_ == 2,
        "D08 topo_sequenced agrees with the tuple face");

  // =====================================================================
  // DEGENERATE + the constexpr echo
  // =====================================================================
  const traversal_result_t<> empty_g =
      make_basic_forest<>(std::vector<std::vector<uintlen_t>>{});
  auto [order_e, wc_e] =
      calculate_acyclic_graph_topological_sort_components<>(empty_g);
  check(order_e.empty() && wc_e == 0,
        "G01 empty filmset : empty order , wave count 0");
  check(
      calculate_acyclic_graph_topological_sort_waves<>(empty_g).node_count() ==
          0,
      "G02 empty filmset : zero shoot days");
  const traversal_result_t<> one_g =
      make_basic_forest<>(std::vector<std::vector<uintlen_t>>{{}});
  auto [order_1, wc_1] =
      calculate_acyclic_graph_topological_sort_components<>(one_g);
  check(order_1 == uv({0}) && wc_1 == 1 &&
            rows_of(calculate_acyclic_graph_topological_sort_waves<>(one_g)) ==
                (std::vector<std::vector<uintlen_t>>{{0}}),
        "G03 single scene : order [0] , one day {0}");
  auto [seq_1, seq_wc_1] =
      calculate_acyclic_graph_sequenced_components<>(one_g);
  check(seq_1 == iv({1, 0}) && seq_wc_1 == 1,
        "G04 single scene days [1] + order copy [0] in 2 slots");

  check(cx_replay_::plain_a().second == wc_a &&
            cx_replay_::plain_a().first == order_a,
        "G05 constexpr replay == the runtime answer ( order + count )");
  check(cx_replay_::tuple_b().get<3>() == unit_wc_b &&
            cx_replay_::tuple_b().get<0>() == waves_b,
        "G06 constexpr tuple replay == the runtime tuple ( waves + count )");

  std::printf("=== filmset : %llu facts , %d failed ===\n",
              (unsigned long long)total, failed);
  return failed;
}

} // namespace filmset_demo

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_usage_filmset(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return filmset_demo::run_filmset();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GUARD_test_graph_users_usage_filmset_FILE_
