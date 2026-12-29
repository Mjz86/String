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
#ifndef MJZ_GRAPH_USERS_USAGE_MAILROUTE_FILE_
#define MJZ_GRAPH_USERS_USAGE_MAILROUTE_FILE_

/* UX-study file ( task "mailroute" ) : a mail carrier covering three
   districts with mjz::graph_ns 's Euler family , written by a FIRST-TIME
   user of the library ( no session context , only QUICKSTART.md +
   ALGO.md + the headers ) . Plain user code on purpose -- no macros ,
   no main() .

   Districts ( all expectations hand-derived FIRST , below , before any
   library call was run -- the pins quote these derivations ) :
     A  OLD TOWN      directed , 9 one-way streets , in == out at every
                      node -> an Eulerian CIRCUIT must exist and close at
                      the depot .
     B  CUL-DE-SAC    directed , one-way street into a dead end -> NO
                      Eulerian circuit ( in != out ) ; the library must
                      answer NOT-OK with an empty tour . ( bonus : the
                      path face still rescues it -- see the derivation . )
     C  RIVER         undirected , 7 two-way streets between exactly two
                      odd-degree nodes -> an Eulerian PATH between them ,
                      not a circuit .

   The oracle for tours is MY OWN walk : every recorded arc id in range ,
   every street exactly once , consecutive arcs connect via the graph 's
   arc endpoints , start/end nodes as hand-derived . There is no simpler
   brute force for tours -- the walk IS the check .

   First-timer trail notes ( kept where they were hit ) :
     * the QUICKSTART preamble ( using namespace mjz + mjz::graph_ns ) is
       NOT enough for this family -- the Euler kernels live in
       mjz::graph_ns::opt_ns . g++ said so :
         error: 'calculate_eulerian_circuit_directed' was not declared
         in this scope; did you mean
         'mjz::graph_ns::opt_ns::calculate_eulerian_circuit_directed'?
     * callbacks must be noexcept ( the requires-clause states the arity
       ( +edge_index ) -- QUICKSTART warned me and it is true ) .
     * the tour entries are FLAT CSR ARC IDS ( row-major ) , and for the
       undirected pair representation each street appears ONCE in the
       tour ( the walked direction only -- the twin is consumed alongside
       but never recorded ) , so a district 's tour length is
       edge_count()/2 .
*/

#include "../../opt/euler.hpp" // the Euler family: plain + events faces

namespace mailroute_usage {

namespace g = ::mjz::graph_ns;
using namespace mjz::graph_ns::opt_ns; // see the trail note above
using mjz::uintlen_t;                  // the scalar lives in PARENT ns mjz

/* ---- the shared independent tour oracle ( my only ground truth ) ----
   Walks the recorded tour myself , strictly : arc k 's tail must equal
   the node arc k-1 left me at ( the arcs are recorded in their walked
   direction -- both walkers push e from the row they are standing in ) .
   full_cover is the DIRECTED circuit/path contract ( every arc exactly
   once ) ; for the undirected pair representation only ids_in_range +
   arcs_unique + chains are meaningful ( length/coverage facts are pinned
   separately via the street multiset ) . */
struct walk_report_t {
  bool ids_in_range{true};
  bool arcs_unique{true}; // no arc id recorded twice
  bool full_cover{true};  // every one of the m arcs recorded exactly once
  bool chains{true};      // consecutive arcs connect head-to-tail
  uintlen_t end_node{};
  bool ends_at_start{false};
};

template <class Forest, class Result>
inline walk_report_t walk_tour_strict(const Forest &graph, const Result &tour) {
  walk_report_t r{};
  const uintlen_t m = graph.edge_count();
  std::vector<uintlen_t> uses(m, 0);
  for (uintlen_t e : tour.edges) {
    if (m <= e) {
      r.ids_in_range = false;
      continue;
    }
    ++uses[e];
  }
  for (uintlen_t e = 0; e < m; ++e) {
    if (uses[e] > 1)
      r.arcs_unique = false;
    if (uses[e] != 1)
      r.full_cover = false;
  }
  uintlen_t at = tour.first_node;
  for (uintlen_t e : tour.edges) {
    if (m <= e) {
      r.chains = false;
      continue;
    }
    if (graph.get_edge_from(e) != at)
      r.chains = false;
    at = graph.get_edge_to(e);
  }
  r.end_node = at;
  r.ends_at_start = at == tour.first_node;
  return r;
}

// "[0 3 6 ...]" -- the recorded arc ids of a tour
template <class Result> inline std::string tour_str(const Result &tour) {
  std::string s{"["};
  for (uintlen_t i = 0; i < tour.edges.size(); ++i) {
    if (i)
      s += ' ';
    s += std::to_string(tour.edges[i]);
  }
  return s + "]";
}

// "0 1 3 4 ..." -- the node walk a tour implies ( my own replay )
template <class Forest, class Result>
inline std::string nodes_str(const Forest &graph, const Result &tour) {
  std::string s = std::to_string(tour.first_node);
  uintlen_t at = tour.first_node;
  for (uintlen_t e : tour.edges) {
    at = graph.get_edge_to(e);
    s += ' ';
    s += std::to_string(at);
  }
  return s;
}

inline int run_mailroute() {
  int failures = 0;
  const auto pin = [&failures](bool ok, const std::string &fact) {
    std::printf("  [%s] %s\n", ok ? "PASS" : "FAIL", fact.c_str());
    if (!ok)
      ++failures;
  };

  std::printf("=== mailroute: one carrier, three districts (first-time user of "
              "mjz::graph_ns) ===\n");

  /* ---- district A : OLD TOWN -- directed Eulerian CIRCUIT ------------
     6 intersections ( node 0 = the depot ) , 9 one-way streets . rows
     below -> CSR arc ids in row-major order :
        arc0 0->1   arc1 0->0   arc2 1->2   arc3 1->3   arc4 2->0
        arc5 2->5   arc6 3->4   arc7 4->1   arc8 5->2
     ( arc1 is the depot RING ROAD , a self loop . )
     hand degree table ( in == out everywhere , by design ) :
        node 0 : in {2->0, 0->0}=2   out {0->1, 0->0}=2  balanced
        node 1 : in {0->1, 4->1}=2   out {1->2, 1->3}=2  balanced
        node 2 : in {1->2, 5->2}=2   out {2->0, 2->5}=2  balanced
        node 3 : in {1->3}=1         out {3->4}=1        balanced
        node 4 : in {3->4}=1         out {4->1}=1        balanced
        node 5 : in {2->5}=1         out {5->2}=1        balanced
     -> an Eulerian circuit exists . the manual says the walk starts at
     the LOWEST-ID node with an out-arc : node 0 , the depot .
     hand-tracing the documented walker ( per-row cursors , row order ,
     pop-append-reverse ) gives the tour ( walk order )
        [ 0 , 3 , 6 , 7 , 2 , 5 , 8 , 4 , 1 ]
     i.e. 0->1 (arc0) , 1->3 (arc3) , 3->4 (arc6) , 4->1 (arc7) ,
     1->2 (arc2) , 2->5 (arc5) , 5->2 (arc8) , 2->0 (arc4) , and the
     ring 0->0 (arc1) : the node walk 0 1 3 4 1 2 5 2 0 0 -- all 9 arcs
     exactly once , ends where it started . */
  std::printf(
      "--- district A: old town, one-way streets, a closed round ---\n");
  const std::vector<std::vector<uintlen_t>> rows_a{{1, 0}, {2, 3}, {0, 5},
                                                   {4},    {1},    {2}};
  const g::traversal_result_t<> old_town = g::make_basic_forest(rows_a);
  {
    pin(old_town.node_count() == 6 && old_town.edge_count() == 9 &&
            old_town.is_graph(),
        "A0 build: 6 intersections, 9 one-way arcs (depot ring 0->0 "
        "included), is_graph()");

    // my own balance oracle over MY rows ( not the library 's check )
    std::vector<uintlen_t> indeg(6, 0), outdeg(6, 0);
    for (uintlen_t u = 0; u < rows_a.size(); ++u)
      for (uintlen_t v : rows_a[u]) {
        ++outdeg[u];
        ++indeg[v];
      }
    bool balanced = true;
    for (uintlen_t u = 0; u < 6; ++u)
      balanced = balanced && indeg[u] == outdeg[u];
    pin(balanced, "A1 hand table holds: in-deg == out-deg at all 6 nodes "
                  "(own scan of my rows)");

    const auto round_ = calculate_eulerian_circuit_directed(old_town);
    pin(round_.ok, "A2 an Eulerian circuit exists: ok == true");
    pin(round_.first_node == 0,
        "A3 the round starts at the depot: first_node == 0 (lowest-id node "
        "with an out-arc)");

    const walk_report_t w = walk_tour_strict(old_town, round_);
    pin(w.ids_in_range && w.full_cover,
        "A4 every one-way street traversed exactly once (9/9 arc ids, own "
        "multiset scan)");
    pin(w.chains,
        "A5 consecutive arcs connect head-to-tail (own strict walk via "
        "get_edge_from/get_edge_to)");
    pin(w.ends_at_start, "A6 the round closes: end == start == depot 0");

    const std::vector<uintlen_t> hand_a{0, 3, 6, 7, 2, 5, 8, 4, 1};
    pin(round_.edges.size() == hand_a.size() &&
            std::equal(round_.edges.begin(), round_.edges.end(),
                       hand_a.begin()),
        "A7 exact tour == hand trace [0,3,6,7,2,5,8,4,1]");
    std::printf("      tour: %s   node walk: %s\n", tour_str(round_).c_str(),
                nodes_str(old_town, round_).c_str());

    // the events face streams the same tour ( callback must be noexcept )
    std::vector<uintlen_t> stream{};
    const auto round_e = calculate_eulerian_circuit_directed_events(
        old_town, [&](uintlen_t e) noexcept { stream.push_back(e); });
    pin(round_e.ok && stream.size() == round_.edges.size() &&
            std::equal(stream.begin(), stream.end(), round_.edges.begin()),
        "A8 events face streams the same tour in walk order "
        "(on_edge_walked(+arc))");
  }

  /* ---- district B : THE CUL-DE-SAC -- impossible directed round -----
     3 nodes , rows {{1},{0,2},{}} :
        arc0 0->1   arc1 1->0   arc2 1->2
     ( arc2 is the one-way street INTO the dead end at node 2 . )
     hand degree table :
        node 0 : in 1 , out 1   balanced
        node 1 : in 1 , out 2   out - in = +1
        node 2 : in 1 , out 0   in  - out = +1
     NOTE : the brief said " one node with in-deg != out-deg " , but a
     district with EXACTLY one imbalanced node is arithmetically
     impossible ( sum(in) == sum(out) == arc count ) -- the minimal
     honest design carries TWO ( nodes 1 and 2 ) . Either way the
     circuit face must answer ok == false with an EMPTY tour ( the
     documented no-partial-tour contract ) .
     bonus hand derivation : the manual 's path face allows exactly one
     start ( out-in == +1 : node 1 ) and one end ( in-out == +1 : node 2 )
     -- so the carrier CAN still cover every street if she parks at 1
     and finishes at 2 . hand-tracing the same walker from node 1 :
        [ 1 , 0 , 2 ]  ==  1->0 (arc1) , 0->1 (arc0) , 1->2 (arc2) ,
     the node walk 1 0 1 2 . */
  std::printf("--- district B: the cul-de-sac, an impossible round ---\n");
  const std::vector<std::vector<uintlen_t>> rows_b{{1}, {0, 2}, {}};
  const g::traversal_result_t<> culdesac = g::make_basic_forest(rows_b);
  {
    std::vector<uintlen_t> indeg(3, 0), outdeg(3, 0);
    for (uintlen_t u = 0; u < rows_b.size(); ++u)
      for (uintlen_t v : rows_b[u]) {
        ++outdeg[u];
        ++indeg[v];
      }
    const bool table_ok = outdeg[0] == 1 && indeg[0] == 1 && // balanced
                          outdeg[1] == 2 && indeg[1] == 1 && // out-in = +1
                          outdeg[2] == 0 && indeg[2] == 1;   // in-out = +1
    pin(table_ok, "B0 hand table holds: imbalanced nodes are exactly 1 "
                  "(out 2, in 1) and 2 (out 0, in 1) -- a lone imbalanced "
                  "node is impossible (sum in == sum out)");

    const auto none_ = calculate_eulerian_circuit_directed(culdesac);
    pin(!none_.ok, "B1 no Eulerian circuit: ok == false (in != out)");
    pin(none_.edges.empty(),
        "B2 no partial tour: edges stay empty when ok == false");

    // the rescue: the path face ( bonus , also hand-derived above )
    const auto trail_ = calculate_eulerian_path_directed(culdesac);
    const walk_report_t wb = walk_tour_strict(culdesac, trail_);
    const std::vector<uintlen_t> hand_b{1, 0, 2};
    pin(trail_.ok && trail_.first_node == 1,
        "B3 (bonus) the path face rescues it: ok == true, starts at 1 (the "
        "out-in==+1 node)");
    pin(wb.chains && wb.full_cover && wb.end_node == 2 &&
            trail_.edges.size() == hand_b.size() &&
            std::equal(trail_.edges.begin(), trail_.edges.end(),
                       hand_b.begin()),
        "B4 (bonus) exact path tour == hand trace [1,0,2]: 1->0->1->2, "
        "ends at 2 (the in-out==+1 node)");
    std::printf("      path tour: %s   node walk: %s\n",
                tour_str(trail_).c_str(), nodes_str(culdesac, trail_).c_str());
  }

  /* ---- district C : RIVER DISTRICT -- undirected Eulerian PATH -------
     6 nodes , 7 two-way streets . the pair representation needs BOTH
     directions in the rows ( the manual 's contract ) -> 14 arcs :
        streets : 0-1 , 0-2 , 1-2 , 1-3 , 3-4 , 4-5 , 3-5
        rows    : 0:{1,2} 1:{0,2,3} 2:{0,1} 3:{1,4,5} 4:{3,5} 5:{3,4}
        arc ids ( row-major ) :
          0:0->1  1:0->2 | 2:1->0  3:1->2  4:1->3 | 5:2->0  6:2->1 |
          7:3->1  8:3->4  9:3->5 | 10:4->3 11:4->5 | 12:5->3 13:5->4
     hand degree table ( own-row count ; no self loops here ) :
        node 0 : 2   node 1 : 3 ( ODD )   node 2 : 2
        node 3 : 3 ( ODD )   node 4 : 2   node 5 : 2
     -> exactly two odd nodes ( 1 and 3 ) : an Eulerian PATH between them
     exists ; it is NOT a circuit ( 1 != 3 ) .
     the manual : start = odd_a = the LOWER-ID odd node = 1 .
     hand-tracing the undirected walker ( first unused arc in row order ;
     every walked arc also consumes its TWIN -- the first unused opposite
     arc -- so each street is recorded exactly once , in the walked
     direction ) :
        from 1 : arc2 (1->0) eats twin arc0 ; arc1 (0->2) eats twin arc5 ;
        arc6 (2->1) eats twin arc3 ; arc4 (1->3) eats twin arc7 ;
        arc8 (3->4) eats twin arc10 ; arc11 (4->5) eats twin arc13 ;
        arc12 (5->3) eats twin arc9
     tour ( walk order ) :  [ 2 , 1 , 6 , 4 , 8 , 11 , 12 ]
     the node walk 1 0 2 1 3 4 5 3 : starts at odd node 1 , ends at odd
     node 3 , 7 recorded arcs == 7 streets . */
  std::printf("--- district C: river district, two-way streets, an open "
              "trail ---\n");
  const std::vector<std::vector<uintlen_t>> rows_c{
      {1, 2}, {0, 2, 3}, {0, 1}, {1, 4, 5}, {3, 5}, {3, 4}};
  const g::traversal_result_t<> river = g::make_basic_forest(rows_c);
  {
    pin(river.node_count() == 6 && river.edge_count() == 14 && river.is_graph(),
        "C0 build: 6 nodes, 14 arcs = 7 streets x both directions, "
        "is_graph()");

    // my own degree oracle over MY rows ( own-row count , no self loops )
    std::vector<uintlen_t> deg(6, 0);
    for (uintlen_t u = 0; u < rows_c.size(); ++u)
      deg[u] = uintlen_t(rows_c[u].size());
    const bool table_ok = deg[0] == 2 && deg[1] == 3 && deg[2] == 2 &&
                          deg[3] == 3 && deg[4] == 2 && deg[5] == 2;
    pin(table_ok, "C1 hand table holds: odd-degree nodes are exactly 1 and "
                  "3 (deg 3 each), the rest even");

    // the events face as the primary call ( collects the walk stream )
    std::vector<uintlen_t> stream{};
    const auto trail = calculate_eulerian_path_undirected_events(
        river, [&](uintlen_t e) noexcept { stream.push_back(e); });
    pin(trail.ok, "C2 an Eulerian path exists: ok == true");
    pin(trail.first_node == 1,
        "C3 first_node == 1 (odd_a: the lower-id odd node, per the manual)");

    pin(trail.edges.size() == 7 && river.edge_count() / 2 == 7,
        "C4 tour length == 7 == edge_count()/2 (one recorded arc per "
        "street)");

    // every street exactly once : canonical {min,max} pair multiset
    std::vector<std::pair<uintlen_t, uintlen_t>> covered{};
    for (uintlen_t e : trail.edges) {
      const uintlen_t u = river.get_edge_from(e), v = river.get_edge_to(e);
      covered.push_back({u < v ? u : v, u < v ? v : u});
    }
    std::sort(covered.begin(), covered.end());
    const std::vector<std::pair<uintlen_t, uintlen_t>> designed{
        {0, 1}, {0, 2}, {1, 2}, {1, 3}, {3, 4}, {3, 5}, {4, 5}};
    pin(covered == designed,
        "C5 every street traversed exactly once (canonical pair multiset "
        "== the designed 7; twins never double-walked)");

    const walk_report_t wc = walk_tour_strict(river, trail);
    pin(wc.ids_in_range && wc.arcs_unique && wc.chains,
        "C6 consecutive arcs connect (own strict walk: each recorded "
        "arc's tail == previous head)");
    pin(wc.end_node == 3 && trail.first_node == 1 &&
            wc.end_node != trail.first_node,
        "C7 endpoints are the two odd nodes: 1 -> 3, start != end (an open "
        "trail, not a circuit)");

    const std::vector<uintlen_t> hand_c{2, 1, 6, 4, 8, 11, 12};
    pin(trail.edges.size() == hand_c.size() &&
            std::equal(trail.edges.begin(), trail.edges.end(), hand_c.begin()),
        "C8 exact tour == hand trace [2,1,6,4,8,11,12]");
    std::printf("      tour: %s   node walk: %s\n", tour_str(trail).c_str(),
                nodes_str(river, trail).c_str());

    const auto trail_plain = calculate_eulerian_path_undirected(river);
    pin(trail_plain.ok && stream.size() == trail_plain.edges.size() &&
            std::equal(stream.begin(), stream.end(), trail_plain.edges.begin()),
        "C9 events stream == plain-face tour (both faces agree)");
  }

  std::printf(failures ? "RESULT: %d FACT(S) FAILED\n"
                       : "RESULT: ALL FACTS VERIFIED (0 failures)\n",
              failures);
  return failures;
}

} // namespace mailroute_usage

// the entry must also be visible UNQUALIFIED for a plain TU that just
// includes this header and calls run_mailroute() ( the gate 's shape ) --
// a first-timer discovery : the sibling usage files tuck their entries
// into namespaces and their suite qualifies them , so a bare
// `run_mailroute()` in main() does not see this one without the lift .
using mailroute_usage::run_mailroute;

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_usage_mailroute(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return run_mailroute();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GRAPH_USERS_USAGE_MAILROUTE_FILE_
