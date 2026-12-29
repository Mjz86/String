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
// usage_zeroedge.hpp -- the edgeless-family usage round ( ops dashboard ,
// maintenance mode ) .
//
// SCENARIO : the on-call ops dashboard of a 6-service mesh . the live
// registry is the service graph ; maintenance mode severs EVERY
// service-to-service link but KEEPS the registry ( the node set ) . the
// dashboard must still answer over the severed mesh :
//   * how many islands are we now ( SCC analysis )
//   * what restart wave order ( toposort orders / waves )
//   * who is reachable from whom ( BFS walks / unreachable scan )
//   * who is whose single point of command ( dominators )
// and it must answer identically over BOTH an OWNING edgeless build
// ( make_edgeless_graph -- the registry copy the dashboard owns ) AND an
// EDGELESS VIEW of the live registry ( make_edgeless_view_of -- no
// re-copy , the O(1) seat ) , plus the degenerate sizes 0 and 1 .
//
// HAND DERIVATION ( done on paper BEFORE any compile ) :
//
// the live registry ( 6 services , 6 arcs ) :
//   0 web     -> 1 auth , 2 cache
//   1 auth    -> 2 cache
//   2 cache   -> 0 web            ( web/auth/cache form a 3-cycle )
//   3 billing -> 1 auth
//   4 cron    -> 3 billing
//   5 mail    -> ( none )
//
// A. live baseline ( BEFORE maintenance ) , by hand :
//   web -> auth -> cache -> web is a mutual-reachability circle : one
//   3-member SCC ; billing , cron , mail are singletons . islands = 4 ,
//   exactly one of them cyclic . condensation : the crossing arcs are
//   only billing->auth ( singleton -> the circle ) and cron->billing
//   ( singleton -> singleton ) : 4 dag nodes , 2 dag edges .
//
// B. maintenance mode ( every link severed , registry kept ) -- derived
//   for the owning build AND the view ( they must agree ) :
//   * shape : n = 6 , m = 0 , invariant + is_graph hold ( row 0 begins
//     0 , the begin row is sorted ) , begin_of_node ( u ) = 0 for every
//     u , every lazy row reads empty , the owning nodes_index is six
//     zeros .
//   * islands : an arc is the only way to reach another node , so every
//     service is its own SCC : 6 components , row c = { c } , starts
//     [ 0..5 ] , members [ 0..5 ] , scc_of [ i ] = i . a cycle needs an
//     arc , so scc_has_cycle is all false . the condensation is 6 nodes
//     with 0 edges ( the edgeless shape again ) .
//   * restart order : every in-degree is 0 , so Kahn seeds all six in
//     index order in wave 1 and no edge is ever removed : order =
//     0,1,2,3,4,5 , wave_count = 1 , no -1 slots ( nothing is
//     cycle-blocked ) . the waves CSR is ONE row holding all six .
//   * reachability : from a single seed only the seed itself is
//     reachable ( BFS : visited = 1 , level 1 ) . from all six seeds :
//     every node level 1 , zero tree edges , zero visited edges , every
//     parent the none sentinel ( -1 ) , walk order = registry order .
//     unreachable-from-{ web } is exactly { auth , cache , billing ,
//     cron , mail } ( 5 services ) ; unreachable-from-all : none .
//   * dominators : from entry web : only web is reachable , so
//     idom [ web ] = web and the other five keep the -1 unreachable
//     sentinel . from ALL entries : every service is its own dominator
//     ( idom [ i ] = i ) . the dominator forest over the all-entries
//     table drops every self edge : 6 rows , 0 edges . the transpose of
//     nothing is nothing : make_inv keeps n = 6 , m = 0 .
//   * the order face of the condensation : the scc row ids come out in
//     reverse entry order here , so partial_node_order ( 0 ) = 5 ,
//     partial_node_order ( 5 ) = 0 and compare ( a , b ) reads " b > a " .
//
// C. the view-of-live preservation : make_edgeless_view_of ( live )
//   answers node_count ( ) = live.node_count ( ) = 6 ( the registry is
//   the preserved part ) while edge_count ( ) collapses 6 -> 0 ( the
//   arcs are the dropped part ) ; the live graph itself is untouched ;
//   the view reads identically to the owning build through every
//   kernel above .
//
// D. degenerate sizes : n = 0 -- invariant holds ( 0 nodes , 0 edges ) ,
//   zero islands , zero waves , empty order . n = 1 -- one singleton
//   island , order { 0 } , one wave of one , idom { 0 } .
//
// INDEPENDENT ORACLE : plain loops over the node list build every
// expected table by hand ( the singleton partition CSR , the identity
// order , the one-wave row , the single-seed reach set , the idom
// tables ) -- no lib kernel is used to build an expectation .
//
// CONSTEXPR : the family and every kernel ridden here are
// constexpr-capable -- a compile-time replay with static_asserts pins
// the same facts ( see cx_replay below ) .
//
// FRICTION NOTE ( honest , discovered during this round ) :
//   * calculate_dominators_from_entries ( iota-view , graph ) does NOT
//     compile although the entries concept is satisfied -- the kernel
//     feeds the range straight into std::vector::insert , which wants
//     legacy input iterators . materialize the entries into a
//     std::vector first ( the workaround used below ) .
//   * kernels whose parameters never mention version_v ( the BFS , the
//     dominators-from-entries , the dominator-forest builder ) cannot
//     deduce it : spell <version_t{}> at the call site .
//   * the BFS edge callbacks receive edge_id_t<version_v> , which has
//     NO default template argument -- spell a generic lambda (
//     [] ( auto && ) noexcept ) instead of edge_id_t<> .

#ifndef MJZ_GRAPH_USERS_USAGE_ZEROEDGE_FILE_
#define MJZ_GRAPH_USERS_USAGE_ZEROEDGE_FILE_

#include "../../csr.hpp"
#include "../../dom.hpp"
#include "../../scc.hpp"
#include "../../search.hpp"
#include "../../toposort.hpp"

namespace zeroedge_demo {
using namespace mjz;
using namespace mjz::graph_ns;

// ---------------------------------------------------------------
// the harness : one [PASS]/[FAIL] line per pinned fact
// ---------------------------------------------------------------
struct checker_t {
  int failed{0};
  int total{0};
  void operator()(const bool cond, const char *where,
                  const char *name) noexcept {
    ++total;
    std::printf("[%s] #%02d (%s) %s\n", cond ? "PASS" : "FAIL", total, where,
                name);
    if (!cond) {
      ++failed;
    }
  }
};

// ---------------------------------------------------------------
// the independent oracles ( plain loops , no lib kernel )
// ---------------------------------------------------------------
// the singleton partition CSR : row c = { c } , starts [0..n-1] ,
// members [0..n-1] ( derived : with no arcs every node is its own
// component and Tarjan pops them in entry order ) .
inline traversal_result_t<> oracle_singleton_sccs(const uintlen_t n) noexcept {
  traversal_result_t<> ret{};
  ret.nodes_index.reserve(n);
  ret.edges.reserve(n);
  for (uintlen_t i = 0; i < n; ++i) {
    ret.nodes_index.push_back(ret.edges.size());
    ret.edges.push_back(i);
  }
  return ret;
}
// the restart order / the wave row / the all-entries idom table /
// the scc labels : every in-degree 0 -> the identity .
inline std::vector<uintlen_t> oracle_identity(const uintlen_t n) noexcept {
  std::vector<uintlen_t> ret{};
  ret.reserve(n);
  for (uintlen_t i = 0; i < n; ++i) {
    ret.push_back(i);
  }
  return ret;
}
// the unreachable-from-web set : every service except the entry .
inline std::vector<uintlen_t> oracle_all_but_first(const uintlen_t n) noexcept {
  std::vector<uintlen_t> ret{};
  ret.reserve(n ? n - 1 : 0);
  for (uintlen_t i = 1; i < n; ++i) {
    ret.push_back(i);
  }
  return ret;
}
// the idom table from one entry : the entry is its own dominator ,
// every other service is unreachable ( -1 sentinel ) .
inline std::vector<uintlen_t>
oracle_idoms_one_entry(const uintlen_t n, const uintlen_t entry) noexcept {
  std::vector<uintlen_t> ret{};
  ret.reserve(n);
  for (uintlen_t i = 0; i < n; ++i) {
    ret.push_back(i == entry ? i : uintlen_t(-1));
  }
  return ret;
}
// the multi-seed BFS expectation : every level 1 , every parent none .
inline bool oracle_bfs_all_seeds(const std::vector<uintlen_t> &level,
                                 const std::vector<uintlen_t> &parent,
                                 const uintlen_t n) noexcept {
  for (uintlen_t i = 0; i < n; ++i) {
    if (level[i] != 1 || parent[i] != uintlen_t(-1)) {
      return false;
    }
  }
  return true;
}
// the two forests read the same through the CSR face ( works across
// owning and view storage : only public reads are used ) .
inline bool same_forest(const auto &a, const auto &b) noexcept {
  if (a.node_count() != b.node_count() || a.edge_count() != b.edge_count()) {
    return false;
  }
  for (uintlen_t i = 0; i < a.node_count(); ++i) {
    if (a.begin_of_node(i) != b.begin_of_node(i)) {
      return false;
    }
  }
  for (uintlen_t e = 0; e < a.edge_count(); ++e) {
    if (a.get_edge_to(e) != b.get_edge_to(e)) {
      return false;
    }
  }
  return true;
}

// ---------------------------------------------------------------
// the constexpr replay : the same facts pinned at compile time
// ---------------------------------------------------------------
constexpr bool cx_replay() noexcept {
  bool ok = true;
  {
    // the makers themselves , on all three faces + degenerate sizes
    const auto own = make_edgeless_graph(6);
    const auto vw = make_edgeless_view(6);
    const auto vw0 = make_edgeless_view(0);
    const auto vw1 = make_edgeless_view(1);
    ok &= own.node_count() == 6 && own.edge_count() == 0;
    ok &= vw.node_count() == 6 && vw.edge_count() == 0;
    ok &= vw0.node_count() == 0 && vw0.edge_count() == 0 && vw0.invariant();
    ok &= vw1.node_count() == 1 && vw1.edge_count() == 0 && vw1.invariant();
    ok &= own.invariant() && own.is_graph() && vw.invariant() && vw.is_graph();
    ok &= vw.begin_of_node(0) == 0 && vw.begin_of_node(5) == 0;
    ok &= std::ranges::empty(vw.get_row_of(0)) &&
          std::ranges::empty(vw.get_row_of(5));
    ok &= own.nodes_index.size() == 6 && own.edges.empty();
    ok &= vw.nodes_index[3] == 0; // the zeros view reads 0 through []
  }
  {
    // view-of-live preserves the node count , drops the arcs
    const auto live = make_basic_forest(
        std::vector<std::vector<uintlen_t>>{{1, 2}, {2}, {0}, {1}, {3}, {}});
    const auto vwl = make_edgeless_view_of(live);
    ok &= vwl.node_count() == live.node_count() && vwl.node_count() == 6;
    ok &= vwl.edge_count() == 0 && live.edge_count() == 6;
  }
  {
    // the kernels at compile time , over the VIEW ( the weaker seat )
    const auto vw = make_edgeless_view(6);
    const auto an =
        calculate_strongly_connected_components_canon_analysis<>(vw);
    ok &= an.sccs.node_count() == 6 && an.sccs.edge_count() == 6;
    ok &= an.sccs.nodes_index[3] == 3 && an.sccs.edges[3] == 3;
    ok &= an.dag_of_sccs.node_count() == 6 && an.dag_of_sccs.edge_count() == 0;
    ok &= !an.scc_has_cycle[0] && !an.scc_has_cycle[5];
    ok &= an.scc_indices_of_node[4] == 4;
    ok &= an.partial_node_order(0) == 5 && an.partial_node_order(5) == 0;
    ok &= an.compare_fn()(5, 0) && !an.compare_fn()(0, 5) &&
          !an.compare_fn()(3, 3);
    const auto [order, wc] =
        calculate_acyclic_graph_topological_sort_components<>(vw);
    ok &= wc == 1 && order.size() == 6 && order[5] == 5;
    const auto waves = calculate_acyclic_graph_topological_sort_waves<>(vw);
    ok &= waves.node_count() == 1 && waves.edge_count() == 6;
    ok &= waves.get_row_of(0)[2] == 2;
    const auto idoms = calculate_dominators_from_entry<>(0, vw, vw.make_inv());
    ok &= idoms.size() == 6 && idoms[0] == 0 && idoms[4] == uintlen_t(-1);
    std::vector<uintlen_t> level(6, 0), order_b(6, 77), parent(6, 77);
    uintlen_t tree_edges = 0, visited_edges = 0;
    const auto [maxl, vis] = calculate_breadth_first_levels_and_parent<>(
        level, order_b, parent, vw,
        std::views::iota(uintlen_t(0), uintlen_t(6)), dummy_lambda_t{},
        [&](auto &&) noexcept { ++tree_edges; },
        [&](auto &&) noexcept { ++visited_edges; });
    ok &= maxl == 1 && vis == 6 && tree_edges == 0 && visited_edges == 0;
    ok &= level[5] == 1 && parent[5] == uintlen_t(-1);
  }
  return ok;
}
static_assert(cx_replay(),
              "the edgeless family + kernels disagree at compile time with "
              "the hand derivation");

// ---------------------------------------------------------------
// the runtime replay : every fact printed , the count of FAILED
// returned ( 0 = all verified )
// ---------------------------------------------------------------
inline int run_zeroedge() noexcept {
  checker_t chk{};

  // -- the live registry ( the mesh BEFORE maintenance ) ------------
  const auto live = make_basic_forest(
      std::vector<std::vector<uintlen_t>>{{1, 2}, {2}, {0}, {1}, {3}, {}});
  chk(live.node_count() == 6, "live", "the live registry holds 6 services");
  chk(live.edge_count() == 6, "live", "the live registry holds 6 links");
  chk(live.is_graph(), "live", "the live registry is a well-formed graph");

  // -- A. the live baseline ( before maintenance ) ------------------
  const auto an_live =
      calculate_strongly_connected_components_canon_analysis<>(live);
  chk(an_live.sccs.node_count() == 4, "live",
      "4 islands (the 3-cycle + 3 singletons)");
  chk(uintlen_t(std::ranges::count(an_live.scc_has_cycle, true)) == 1, "live",
      "exactly 1 cyclic island");
  chk(std::ranges::size(an_live.sccs.get_row_of(0)) == 3, "live",
      "the cyclic island has 3 members");
  chk(an_live.dag_of_sccs.node_count() == 4 &&
          an_live.dag_of_sccs.edge_count() == 2,
      "live", "the condensation is 4 nodes / 2 crossing arcs");

  // -- the three edgeless seats -------------------------------------
  const auto own = make_edgeless_graph(6);      // the owning build
  const auto vw = make_edgeless_view(6);        // the standalone view
  const auto vwl = make_edgeless_view_of(live); // the edgeless view of live

  // -- B1. shape : every fact on EACH of the three faces ------------
  const auto shape_facts = [&](const auto &g, const char *w) noexcept {
    chk(g.node_count() == 6, w, "node_count is the registry size (6)");
    chk(g.edge_count() == 0, w, "edge_count is 0");
    chk(g.invariant(), w, "invariant holds");
    chk(g.is_graph(), w, "is_graph holds");
    chk(g.is_canon_graph(), w, "is_canon_graph holds");
    chk(g.begin_of_node(0) == 0 && g.begin_of_node(3) == 0 &&
            g.begin_of_node(5) == 0,
        w, "begin_of_node is 0 for every node");
    bool rows_empty = true;
    for (uintlen_t i = 0; i < 6; ++i) {
      rows_empty &= std::ranges::empty(g.get_row_of(i));
    }
    chk(rows_empty, w, "every get_row_of is the empty span");
    uintlen_t row_count = 0, any_member = 0;
    for (auto &&row : g.range()) {
      ++row_count;
      any_member += uintlen_t(!std::ranges::empty(row));
    }
    chk(row_count == 6 && any_member == 0, w,
        "range() iterates exactly 6 empty rows");
  };
  shape_facts(own, "owning");
  shape_facts(vw, "view");
  shape_facts(vwl, "view-of-live");
  chk(own.nodes_index.size() == 6 &&
          std::ranges::all_of(own.nodes_index,
                              [](uintlen_t v) noexcept { return v == 0; }),
      "owning", "nodes_index is six zeros");
  chk(std::ranges::size(vw.nodes_index) == 6 && vw.nodes_index[3] == 0, "view",
      "nodes_index is a 6-bound zeros view (reads 0 through [])");
  chk(same_forest(own, vw), "differential",
      "the owning build and the view read identical through the CSR face");
  chk(same_forest(vw, vwl), "differential",
      "the standalone view and the view-of-live read identical");

  // -- C. what the view-of-live preserves ---------------------------
  chk(vwl.node_count() == live.node_count(), "view-of-live",
      "the primary's node_count is preserved (6)");
  chk(vwl.edge_count() == 0 && live.edge_count() == 6, "view-of-live",
      "all 6 primary arcs are dropped (edge_count 6 -> 0)");
  chk(live.edge_count() == 6 && live.is_graph(), "view-of-live",
      "the primary itself is untouched (no copy, no mutation)");

  // -- B2. islands ( SCC analysis ) on BOTH seats -------------------
  const auto scc_facts = [&](const scc_analysis_t<> &an,
                             const char *w) noexcept {
    chk(an.sccs.node_count() == 6, w, "6 islands (every service its own SCC)");
    chk(an.sccs.edge_count() == 6, w, "the member rows hold all 6 nodes");
    chk(an.sccs.nodes_index == oracle_singleton_sccs(6).nodes_index, w,
        "scc starts match the hand oracle [0..5]");
    chk(an.sccs.edges == oracle_singleton_sccs(6).edges, w,
        "scc members match the hand oracle [0..5]");
    bool rows_singleton = true;
    for (uintlen_t c = 0; c < 6; ++c) {
      const auto row = an.sccs.get_row_of(c);
      rows_singleton &= std::ranges::size(row) == 1 &&
                        uintlen_t(*std::ranges::begin(row)) == c;
    }
    chk(rows_singleton, w, "every island row is the singleton {c}");
    chk(an.scc_indices_of_node == oracle_identity(6), w,
        "scc_indices_of_node is the identity");
    chk(std::ranges::none_of(an.scc_has_cycle,
                             [](bool b) noexcept { return b; }),
        w, "no island is cyclic");
    chk(an.dag_of_sccs.node_count() == 6 && an.dag_of_sccs.edge_count() == 0, w,
        "the condensation is 6 nodes / 0 edges");
    chk(an.dag_of_sccs.invariant(), w, "the condensation invariant holds");
  };
  const auto an_own =
      calculate_strongly_connected_components_canon_analysis<>(own);
  const auto an_vw =
      calculate_strongly_connected_components_canon_analysis<>(vw);
  scc_facts(an_own, "owning");
  scc_facts(an_vw, "view");
  chk(an_own.sccs.nodes_index == an_vw.sccs.nodes_index &&
          an_own.sccs.edges == an_vw.sccs.edges,
      "differential", "view and owning answer the SAME scc forest");
  chk(an_own.dag_of_sccs.nodes_index == an_vw.dag_of_sccs.nodes_index &&
          an_own.dag_of_sccs.edges == an_vw.dag_of_sccs.edges,
      "differential", "view and owning answer the SAME condensation");
  chk(an_own.scc_indices_of_node == an_vw.scc_indices_of_node &&
          an_own.scc_has_cycle == an_vw.scc_has_cycle,
      "differential", "view and owning answer the SAME labels + cycle bits");
  chk(an_own.partial_node_order(0) == 5 && an_own.partial_node_order(5) == 0,
      "order face", "partial_node_order is the flipped identity (5,0)");
  chk(an_own.compare_fn()(5, 0) && !an_own.compare_fn()(0, 5) &&
          !an_own.compare_fn()(3, 3),
      "order face", "compare is irreflexive + anti-symmetric (reads b>a)");

  // -- B3. restart order ( toposort ) on BOTH seats -----------------
  const auto topo_facts = [&](const auto &g, const char *w) noexcept {
    const auto [order, wc] =
        calculate_acyclic_graph_topological_sort_components<>(g);
    chk(order == oracle_identity(6), w,
        "the restart order is the identity [0..5]");
    chk(wc == 1, w, "exactly ONE restart wave");
    chk(std::ranges::find(order, uintlen_t(-1)) == order.end(), w,
        "no -1 slots (nothing is cycle-blocked)");
    const auto waves = calculate_acyclic_graph_topological_sort_waves<>(g);
    chk(waves.node_count() == 1, w, "the waves CSR has 1 row");
    chk(waves.edge_count() == 6, w, "the wave holds all 6 services");
    chk(std::ranges::equal(waves.get_row_of(0), oracle_identity(6)), w,
        "the wave row is [0..5] (the oracle row)");
  };
  topo_facts(own, "owning");
  topo_facts(vw, "view");
  {
    const auto [order_o, wc_o] =
        calculate_acyclic_graph_topological_sort_components<>(own);
    const auto [order_v, wc_v] =
        calculate_acyclic_graph_topological_sort_components<>(vw);
    const auto waves_o = calculate_acyclic_graph_topological_sort_waves<>(own);
    const auto waves_v = calculate_acyclic_graph_topological_sort_waves<>(vw);
    chk(order_o == order_v && wc_o == wc_v, "differential",
        "view and owning answer the SAME order + wave count");
    chk(waves_o.nodes_index == waves_v.nodes_index &&
            waves_o.edges == waves_v.edges,
        "differential", "view and owning answer the SAME waves CSR");
  }

  // -- B4. reachability ( walks ) on BOTH seats ----------------------
  const auto walk_facts = [&](const auto &g, const char *w) noexcept {
    std::vector<uintlen_t> level(6, 0), order_b(6, 77), parent(6, 77);
    uintlen_t tree_edges = 0, visited_edges = 0;
    const auto [maxl, vis] = calculate_breadth_first_levels_and_parent<>(
        level, order_b, parent, g, std::views::iota(uintlen_t(0), uintlen_t(6)),
        dummy_lambda_t{}, [&](auto &&) noexcept { ++tree_edges; },
        [&](auto &&) noexcept { ++visited_edges; });
    chk(maxl == 1 && vis == 6, w, "all-seeds BFS reaches all 6 at level 1");
    chk(oracle_bfs_all_seeds(level, parent, 6), w,
        "every level is 1, every parent is none(-1)");
    chk(tree_edges == 0 && visited_edges == 0, w,
        "zero tree edges and zero visited edges");
    chk(order_b == oracle_identity(6), w,
        "the walk order is the registry order");
    return pair_t{std::move(level), std::move(parent)};
  };
  const auto [lvl_o, par_o] = walk_facts(own, "owning");
  const auto [lvl_v, par_v] = walk_facts(vw, "view");
  {
    std::vector<uintlen_t> level(6, 0), order_b(6, 77), parent(6, 77);
    const auto [maxl, vis] = calculate_breadth_first_levels_and_parent<>(
        level, order_b, parent, vw,
        std::views::iota(uintlen_t(0), uintlen_t(1)), dummy_lambda_t{},
        dummy_lambda_t{}, dummy_lambda_t{});
    bool only_seed = level[0] == 1;
    for (uintlen_t i = 1; i < 6; ++i) {
      only_seed &= level[i] == 0;
    }
    chk(maxl == 1 && vis == 1 && only_seed, "view",
        "from seed web only web is reachable (1 node, level 1)");
  }
  {
    std::vector<uintlen_t> reported{};
    const uintlen_t unreachable = for_each_unreachable_block<>(
        vwl, std::views::iota(uintlen_t(0), uintlen_t(1)),
        [&](uintlen_t node) noexcept { reported.push_back(node); });
    chk(unreachable == 5 && reported == oracle_all_but_first(6), "view-of-live",
        "unreachable-from-web is exactly {1,2,3,4,5}");
    const uintlen_t none_unreachable = for_each_unreachable_block<>(
        vwl, std::views::iota(uintlen_t(0), uintlen_t(6)), dummy_lambda_t{});
    chk(none_unreachable == 0, "view-of-live",
        "unreachable-from-everybody is empty");
  }
  chk(lvl_o == lvl_v && par_o == par_v, "differential",
      "view and owning answer the SAME BFS levels + parents");

  // -- B5. dominators on BOTH seats ----------------------------------
  const auto idom_own =
      calculate_dominators_from_entry<>(0, own, own.make_inv());
  const auto idom_vw = calculate_dominators_from_entry<>(0, vw, vw.make_inv());
  chk(idom_own == oracle_idoms_one_entry(6, 0), "owning",
      "idoms from web = [0,-1,-1,-1,-1,-1]");
  chk(idom_vw == oracle_idoms_one_entry(6, 0), "view",
      "idoms from web = [0,-1,-1,-1,-1,-1]");
  // the entries MUST be materialized : an iota-view satisfies the
  // concept but breaks inside std::vector::insert ( see friction note )
  const std::vector<uintlen_t> all_entries = oracle_identity(6);
  const auto idom_all_own =
      calculate_dominators_from_entries<>(all_entries, own);
  const auto idom_all_vw = calculate_dominators_from_entries<>(all_entries, vw);
  chk(idom_all_own == oracle_identity(6), "owning",
      "idoms from all entries = the identity (every service its own boss)");
  chk(idom_all_vw == oracle_identity(6), "view",
      "idoms from all entries = the identity (every service its own boss)");
  chk(idom_own == idom_vw && idom_all_own == idom_all_vw, "differential",
      "view and owning answer the SAME dominator tables");
  const auto dom_forest =
      make_dominator_forest_given_dominators<version_t{}>(idom_all_own);
  chk(dom_forest.node_count() == 6 && dom_forest.edge_count() == 0, "owning",
      "the dominator forest of the all-entries table is the edgeless shape "
      "(6/0)");
  const auto inv_own = own.make_inv();
  const auto inv_vw = vw.make_inv();
  chk(inv_own.node_count() == 6 && inv_own.edge_count() == 0 &&
          inv_own.is_graph(),
      "owning", "the transpose of nothing is nothing (make_inv 6/0)");
  chk(same_forest(inv_vw, own), "view",
      "make_inv answers the owning edgeless graph itself");
  chk(same_forest(dom_forest, vw), "fixed point",
      "the dominator forest reads as the edgeless view");

  // -- D. degenerate sizes -------------------------------------------
  const auto own0 = make_edgeless_graph(0);
  const auto vw0 = make_edgeless_view(0);
  const auto vw1 = make_edgeless_view(1);
  chk(own0.node_count() == 0 && own0.edge_count() == 0 && own0.invariant() &&
          own0.is_graph(),
      "n=0", "0 nodes, 0 edges, invariant + is_graph hold");
  chk(vw0.node_count() == 0 && vw0.edge_count() == 0 && vw0.invariant(), "n=0",
      "the view: 0 nodes, 0 edges, invariant holds");
  {
    const auto an0 =
        calculate_strongly_connected_components_canon_analysis<>(own0);
    const auto [order0, wc0] =
        calculate_acyclic_graph_topological_sort_components<>(own0);
    const auto waves0 = calculate_acyclic_graph_topological_sort_waves<>(vw0);
    chk(an0.sccs.node_count() == 0 && an0.dag_of_sccs.node_count() == 0, "n=0",
        "zero islands, empty condensation");
    chk(order0.empty() && wc0 == 0 && waves0.node_count() == 0, "n=0",
        "empty order, zero waves, empty waves-CSR");
  }
  {
    const auto an1 =
        calculate_strongly_connected_components_canon_analysis<>(vw1);
    const auto [order1, wc1] =
        calculate_acyclic_graph_topological_sort_components<>(vw1);
    const auto waves1 = calculate_acyclic_graph_topological_sort_waves<>(vw1);
    const auto idoms1 =
        calculate_dominators_from_entry<>(0, vw1, vw1.make_inv());
    chk(vw1.node_count() == 1 && vw1.edge_count() == 0 && vw1.invariant() &&
            std::ranges::empty(vw1.get_row_of(0)),
        "n=1", "1 node, 0 edges, invariant holds, the row is empty");
    chk(an1.sccs.node_count() == 1 && an1.sccs.edge_count() == 1 &&
            an1.sccs.edges == std::vector<uintlen_t>{0},
        "n=1", "exactly one singleton island {0}");
    chk(order1 == std::vector<uintlen_t>{0} && wc1 == 1, "n=1",
        "the order is {0}, exactly one wave");
    chk(waves1.node_count() == 1 && waves1.edge_count() == 1 &&
            waves1.edges == std::vector<uintlen_t>{0},
        "n=1", "the single wave row is {0}");
    chk(idoms1 == std::vector<uintlen_t>{0}, "n=1",
        "the entry is its own dominator");
  }

  // -- the compile-time replay , rechecked at runtime ----------------
  chk(cx_replay(), "constexpr",
      "the compile-time replay (static_asserts) also holds at runtime");

  std::printf("zeroedge usage: %d facts, %d FAILED\n", chk.total, chk.failed);
  return chk.failed;
}

} // namespace zeroedge_demo

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_usage_zeroedge(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return zeroedge_demo::run_zeroedge();
}
} // namespace mjz::graph_ns::test_ns

#endif
