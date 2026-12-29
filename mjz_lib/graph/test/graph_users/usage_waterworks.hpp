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
#ifndef MJZ_GRAPH_USERS_USAGE_WATERWORKS_FILE_
#define MJZ_GRAPH_USERS_USAGE_WATERWORKS_FILE_

/* UX-study file ( task "waterworks" ) : the municipal water utility ,
   written by a FIRST-TIME user of the library ( no session context ,
   only QUICKSTART.md + ALGO.md + the headers ) . Plain user code on
   purpose -- no macros , no main() .

   Scenario : an undirected pipe network of 7 junctions ( 0 = the
   treatment plant , 6 = the city ) , 10 capacity-carrying pipes .
   Which valves to shut , cheapest , to isolate the plant from the city
   -- the GLOBAL undirected minimum cut ( Stoer-Wagner ) . Second face ,
   the pump stations : which stations must run when stations carry
   signed profits and dependencies force their feedees -- the maximum-
   weight closure ( Picard ) .

   THE PIPE NETWORK ( hand-designed FIRST ; every expectation below was
   derived BEFORE any library call was run -- the pins quote these ) :
     pipes ( u - v : capacity ) : plant triangle 0-1:5 0-2:5 1-2:5 ;
     hillside trunks 1-3:3 2-3:4 ; transfer trunks 3-4:4 3-5:4 ;
     city triangle 4-5:5 4-6:5 5-6:5 .
     hand cut table ( informative rows ; the full 126-side sweep is
     pinned by my own oracle , not by hand ) :
       {0}: 10  {6}: 10  {3}: 15  {4}: 14  {5}: 14  {0,1}: 13 ...
       {4,5,6}: 3-4 + 3-5 = 8     {0,1,2,3}: 3-4 + 3-5 = 8
       {0,1,2}: 1-3 + 2-3 = 7  <-- the MINIMUM , unique up to complement
     => GLOBAL MIN CUT = 7 , sides { plant 0 , boosters 1 2 } | { transfer
        3 , city cluster 4 5 6 } : shut the hillside trunks 1-3 ( 3 ) +
        2-3 ( 4 ) -- also the cheapest valve set cutting plant 0 from
        city 6 ( every pipe lies on a ring , so one valve never
        disconnects ) .
     hand-traced Stoer-Wagner ( maximum-adjacency order , first pick =
     lowest live id , ties to the lower id ) :
       ph1 0,1,2,3,4,5,6     isolates {6}       cut 10
       ph2 0,1,2,3,4,{5,6}   isolates {5,6}    cut 14
       ph3 0,1,2,3,{4,5,6}   isolates {4,5,6}  cut 8
       ph4 0,1,2,{3,4,5,6}   isolates {3..6}   cut 7 <- best
       ph5 0,1,{2,3,4,5,6}   isolates {2..6}   cut 13
       ph6 0,{1..6}          isolates {1..6}   cut 10
     => phase stream {10,14,8,7,13,10} ( n-1 = 6 phases ) , best at phase
        4 , reported side = the isolated supernode = the CITY side
        {3,4,5,6} ( complement {0,1,2} ) .
     hand cross-checks for the gomory-hu ride : min cut ( 0,6 ) = 7 ( the
     global cut already separates plant from city ) ; min cut ( 3,6 ) = 8
     ( the {4,5,6} side ) .

   THE PUMP STATIONS ( second graph , hand-derived FIRST ) :
     6 stations , signed profit : 0 intake +6 , 1 old booster -4 , 2 east
     intake +5 , 3 west intake +5 , 4 filter gallery -10 , 5 city
     pressure +2 . dependencies ( running u forces running v ) : 0->1 ,
     2->1 , 5->1 ( three intakes push through the old booster ) and
     3->4 ( the west intake needs the filter gallery ) .
     hand reasoning : any closure containing 0 , 2 or 5 must carry the
     booster 1 ; all three amortize it : 6 + 5 + 2 - 4 = 9 . The west
     package is 5 - 10 = -5 , so it stays off ( filter and all ) . The
     empty closure is the floor at 0 . => MAX CLOSURE = {0,1,2,5} ,
     weight 9 ( unique ; the full 64-side enumeration is pinned by my
     own oracle below ) .

   The oracles are MY OWN enumerations over MY OWN tables ( never a
   re-implementation of Stoer-Wagner or Picard ) : a 128-mask node-side
   sweep for the global and pair cuts , a 1024-mask valve sweep (
   flood-fill reachability ) , a 64-mask successor-closed sweep .

   First-timer trail notes ( kept where they were hit ) :
     * the QUICKSTART 's opt_ns warning is accurate and saved me a
       compile error : the cut kernels live in mjz::graph_ns::opt_ns ,
       one namespace deeper than the plain preamble reaches .
     * THE BIG TRAP : the weight callback is indexed by FLAT CSR ARC ID
       ( 20 arcs -- both directions of every pipe ) , NOT by pipe number
       ( 10 ) . My first /tmp probe fed the range face a 10-entry
       per-pipe table ; it read past the vector 's end SILENTLY and
       answered 9 instead of 7 -- no assert , no crash , a plausible
       wrong answer . The banner 's " its weight on each " line is the
       convention ; nothing checks the table length .
     * a captureless noexcept lambda cannot read a LOCAL constexpr table
       ( g++ : error: 'cap' is not captured ) -- the table must live at
       namespace scope or ride a capture .
     * the closure 's weight face is per NODE ( signed ) , a different
       arity than the cut faces ' per-ARC callback -- easy to conflate .
     * uintlen_t is 64-bit : my probe hit -Wformat once ( %u vs the
       64-bit value ) ; casts fixed it ( my own bug , not the lib 's ) .
     * my own arithmetic slip while pinning : I wrote the closure mask
       as 0x39 / 0b111001 before remembering 0x39 is 57 DECIMAL -- the
       roster {0,1,2,5} is mask 39 = 0b100111 . the gate 's [FAIL]
       caught it ( that is what pins are FOR ) .
*/

#include "../../opt/cut.hpp" // the cut family: plain + events faces

namespace waterworks_usage {

namespace g = ::mjz::graph_ns;
using namespace mjz::graph_ns::opt_ns; // see the trail note above
using mjz::uintlen_t;                  // the scalar lives in PARENT ns mjz

/* ---- my own hand-designed tables ( the only ground truth ) ---- */
struct pipe_t {
  uintlen_t u, v;
  unsigned cap;
};
constexpr pipe_t k_pipes[10] = {
    {0, 1, 5}, {0, 2, 5}, {1, 2, 5},  // plant triangle
    {1, 3, 3}, {2, 3, 4},             // the two hillside trunks
    {3, 4, 4}, {3, 5, 4},             // transfer junction 3's trunks
    {4, 5, 5}, {4, 6, 5}, {5, 6, 5}}; // city triangle
// pipe capacities by FLAT CSR ARC ID ( both directions of a pipe carry
// the pipe 's capacity -- see the trail note about this trap )
constexpr unsigned k_arc_cap[20] = {5, 5,    // row 0 : 0->1 , 0->2
                                    5, 5, 3, // row 1 : 1->0 , 1->2 , 1->3
                                    5, 5, 4, // row 2 : 2->0 , 2->1 , 2->3
                                    3, 4, 4,
                                    4, // row 3 : 3->1 , 3->2 , 3->4 , 3->5
                                    4, 5, 5, // row 4 : 4->3 , 4->5 , 4->6
                                    4, 5, 5, // row 5 : 5->3 , 5->4 , 5->6
                                    5, 5};   // row 6 : 6->4 , 6->5
// the pump stations : signed profit + dependencies ( u -> v = running u
// forces running v )
constexpr int64_t k_station_w[6] = {6, -4, 5, 5, -10, 2};
struct dep_t {
  uintlen_t u, v;
};
constexpr dep_t k_deps[4] = {{0, 1}, {2, 1}, {5, 1}, {3, 4}};

/* oracle 1 : the global cut by node-side enumeration ( MY OWN ) -- all
   126 nontrivial sides over MY pipe table , canonical argmins . */
struct brute_global_t {
  unsigned best{};
  std::vector<unsigned> plant_sides{}; // masks of the argmin sides holding 0
};
inline brute_global_t brute_global_min_cut() {
  brute_global_t r{};
  r.best = ~0u;
  for (unsigned mask = 1; mask + 1 < (1u << 7); ++mask) {
    unsigned cut = 0;
    for (const pipe_t &p : k_pipes)
      if (((mask >> p.u) & 1u) != ((mask >> p.v) & 1u))
        cut += p.cap;
    if (cut > r.best)
      continue;
    if (cut < r.best)
      r.best = cut, r.plant_sides.clear();
    if (mask & 1u) // canonical orientation : this side holds the plant
      r.plant_sides.push_back(mask);
  }
  return r;
}

/* oracle 2 : pair min cut ( u , v ) , same enumeration */
inline unsigned brute_pair_min_cut(unsigned a, unsigned b) {
  unsigned best = ~0u;
  for (unsigned mask = 1; mask + 1 < (1u << 7); ++mask) {
    if (((mask >> a) & 1u) == ((mask >> b) & 1u))
      continue; // must separate a and b
    unsigned cut = 0;
    for (const pipe_t &p : k_pipes)
      if (((mask >> p.u) & 1u) != ((mask >> p.v) & 1u))
        cut += p.cap;
    if (cut < best)
      best = cut;
  }
  return best;
}

/* oracle 3 : cheapest valve set cutting plant 0 from city 6 ( MY OWN ) --
   all 1024 pipe subsets , flood-fill reachability over the survivors . */
struct brute_valves_t {
  unsigned best{};
  std::vector<uintlen_t> valves{}; // k_pipes indices shut
  uintlen_t argmins{};
};
inline brute_valves_t brute_valve_set() {
  brute_valves_t r{};
  r.best = ~0u;
  for (unsigned shut = 0; shut < (1u << 10); ++shut) {
    unsigned weight = 0;
    for (unsigned i = 0; i < 10; ++i)
      if ((shut >> i) & 1u)
        weight += k_pipes[i].cap;
    if (weight > r.best)
      continue;
    bool seen[7]{}; // my own flood fill ( no queue needed at n = 7 )
    seen[0] = true;
    for (bool grew = true; grew;) {
      grew = false;
      for (unsigned i = 0; i < 10; ++i) {
        if ((shut >> i) & 1u)
          continue; // this valve is shut
        const pipe_t &p = k_pipes[i];
        if (seen[p.u] != seen[p.v])
          seen[p.u] = seen[p.v] = true, grew = true;
      }
    }
    if (seen[6]) // the city still drinks -- not a cut
      continue;
    if (weight < r.best)
      r.best = weight, r.valves.clear(), r.argmins = 0;
    if (r.best == weight) {
      if (r.argmins == 0) // keep the deterministic first witness
        for (unsigned i = 0; i < 10; ++i)
          if ((shut >> i) & 1u)
            r.valves.push_back(i);
      ++r.argmins;
    }
  }
  return r;
}

/* oracle 4 : the maximum closure ( MY OWN ) -- all 64 station subsets
   over MY dependency table . */
struct brute_closure_t {
  int64_t best{};
  unsigned mask{};
  uintlen_t argmaxes{};
};
inline brute_closure_t brute_max_closure() {
  brute_closure_t r{};
  r.best = -1000; // the empty closure ( weight 0 ) clears this floor
  for (unsigned mask = 0; mask < (1u << 6); ++mask) {
    bool closed = true;
    for (const dep_t &d : k_deps)
      if (((mask >> d.u) & 1u) && !((mask >> d.v) & 1u))
        closed = false; // u runs but its feedee v does not
    if (!closed)
      continue;
    int64_t w = 0;
    for (unsigned u = 0; u < 6; ++u)
      if ((mask >> u) & 1u)
        w += k_station_w[u];
    if (w > r.best)
      r.best = w, r.mask = mask, r.argmaxes = 0;
    if (w == r.best)
      ++r.argmaxes;
  }
  return r;
}

// "10 14 8 7 13 10"
inline std::string nums_str(const std::vector<unsigned> &v) {
  std::string s;
  for (unsigned x : v)
    s += ' ' + std::to_string(x);
  return s;
}

inline int run_waterworks() {
  int failures = 0;
  const auto pin = [&failures](bool ok, const std::string &fact) {
    std::printf("  [%s] %s\n", ok ? "PASS" : "FAIL", fact.c_str());
    if (!ok)
      ++failures;
  };

  std::printf("=== waterworks: one utility, one cut, one duty roster "
              "(first-time user of mjz::graph_ns) ===\n");

  /* section 1 : THE PIPE NETWORK -- the global undirected min cut .
     7 junctions , 10 pipes , SYMMETRIC rows -> 20 flat CSR arcs ( the
     manual 's undirected convention ) . */
  std::printf("--- section 1: the pipes, the cheapest valve shut "
              "(Stoer-Wagner global min cut) ---\n");
  const std::vector<std::vector<uintlen_t>> pipe_rows{
      {1, 2}, {0, 2, 3}, {0, 1, 3}, {1, 2, 4, 5}, {3, 5, 6}, {3, 4, 6}, {4, 5}};
  const g::traversal_result_t<> net = g::make_basic_forest(pipe_rows);
  {
    pin(net.node_count() == 7 && net.edge_count() == 20 && net.is_graph(),
        "P0 build: 7 junctions, 20 arcs = 10 pipes x both directions, "
        "is_graph()");

    const brute_global_t bg = brute_global_min_cut();
    pin(bg.best == 7 && bg.plant_sides.size() == 1 && bg.plant_sides[0] == 7u,
        "P1 own 128-side sweep: global min cut == 7, unique plant side "
        "{0,1,2} (city {3,4,5,6})");

    const brute_valves_t bv = brute_valve_set();
    pin(bv.best == 7 && bv.argmins == 1 && bv.valves.size() == 2 &&
            bv.valves[0] == 3 && bv.valves[1] == 4,
        "P2 own 1024-valve sweep: cheapest plant-to-city isolation == "
        "pipes 1-3 (3) + 2-3 (4) = 7 (unique)");

    // the events face : my own noexcept per-ARC capacity callback
    std::vector<unsigned> phases{};
    const auto cut_e = calculate_global_min_cut_undirected_events(
        net, [](uintlen_t e) noexcept { return k_arc_cap[e]; },
        [&](unsigned w) noexcept { phases.push_back(w); });
    pin(cut_e.weight == 7, "P3 events kernel: the global min cut weight == 7");

    const std::vector<char> city_side{0, 0, 0, 1, 1, 1, 1};
    pin(cut_e.side == city_side,
        "P4 events kernel: side == the CITY side {3,4,5,6} (complement "
        "{0,1,2}) -- hand-traced phase 4 isolates the city supernode");
    // both sides of the cut derived from the result ( reported = city )
    std::string plant, city;
    for (uintlen_t u = 0; u < cut_e.side.size(); ++u)
      (cut_e.side[u] ? city : plant) +=
          std::string(" ") + std::to_string(unsigned(u));
    std::printf("      plant side:%s | city side:%s   cheapest shut: %u\n",
                plant.c_str(), city.c_str(), cut_e.weight);

    // my own crossing scan of the reported side ( independent re-check )
    unsigned cross = 0;
    for (const pipe_t &p : k_pipes)
      if (cut_e.side[p.u] != cut_e.side[p.v])
        cross += p.cap;
    pin(cross == cut_e.weight,
        "P5 own crossing scan: pipes crossing the reported side sum to "
        "the same 7");

    const std::vector<unsigned> hand_phases{10, 14, 8, 7, 13, 10};
    pin(phases.size() == 6 && phases == hand_phases,
        "P6 the phase stream == hand trace {10,14,8,7,13,10} (n-1 = 6 "
        "phases; min at phase 4)");
    std::printf("      phase cuts (on_phase_weight):%s\n",
                nums_str(phases).c_str());

    // the plain range face -- weights indexed by ARC id ( 20 entries )
    const std::vector<unsigned> w20(std::begin(k_arc_cap), std::end(k_arc_cap));
    const auto cut_r = calculate_global_min_cut_undirected(net, w20);
    pin(cut_r.weight == cut_e.weight && cut_r.side == cut_e.side,
        "P7 range face agrees with the events face: weight 7, same side");
  }

  /* section 2 : THE CITY CROSS-CHECK -- the gomory-hu ride ( bonus ) .
     The tree 's SHAPE is the algorithm 's deterministic choice , but
     every tree edge 's weight is the TRUE pair min cut ( pinned against
     my own pair oracle ) , and the two pinned queries were hand-derived
     first ( see the banner ) . */
  std::printf("--- section 2: the city cross-check (gomory-hu tree + "
              "query, the bonus ride) ---\n");
  {
    uintlen_t tree_edges = 0;
    const auto tree = calculate_gomory_hu_tree_events(
        net, [](uintlen_t e) noexcept { return k_arc_cap[e]; },
        [&](uintlen_t, uintlen_t, unsigned) noexcept { ++tree_edges; });
    pin(tree_edges == 6 && tree.parent.size() == 7,
        "G0 the tree streams n-1 = 6 tree edges (on_tree_edge)");

    unsigned mismatches = 0;
    for (uintlen_t i = 1; i < 7; ++i)
      if (tree.weight[i] !=
          brute_pair_min_cut(unsigned(i), unsigned(tree.parent[i])))
        ++mismatches;
    pin(mismatches == 0,
        "G1 every tree edge carries the TRUE pair min cut (own pair "
        "oracle: (1,0)=10 (2,1)=13 (3,2)=7 (4,3)=8 (5,4)=14 (6,5)=10)");
    const std::vector<uintlen_t> hand_parent{0, 0, 1, 2, 3, 4, 4};
    pin(tree.parent == hand_parent,
        "G2 tree shape (determinism pin): parent == {0,0,1,2,3,4,4} "
        "rooted at node 0");

    pin(gomory_hu_query(tree, uintlen_t(0), uintlen_t(6)) == 7 &&
            gomory_hu_query(tree, uintlen_t(3), uintlen_t(6)) == 8,
        "G3 queries: min cut (plant 0, city 6) == 7 == the global min "
        "cut; min cut (3, 6) == 8 -- both hand-derived");
  }

  /* section 3 : THE PUMP STATIONS -- the maximum-weight closure . 6
     stations , signed node weights , 4 dependency arcs ( successor
     closure : running u forces running v ) . */
  std::printf("--- section 3: the pump stations, who must run "
              "(maximum-weight closure) ---\n");
  const std::vector<std::vector<uintlen_t>> station_rows{{1}, {}, {1},
                                                         {4}, {}, {1}};
  const g::traversal_result_t<> stations = g::make_basic_forest(station_rows);
  {
    pin(stations.node_count() == 6 && stations.edge_count() == 4 &&
            stations.is_graph(),
        "S0 build: 6 stations, 4 dependency arcs (0->1, 2->1, 5->1, "
        "3->4), is_graph()");

    const brute_closure_t bc = brute_max_closure();
    pin(bc.best == 9 && bc.argmaxes == 1 && bc.mask == 39u,
        "S1 own 64-side sweep: max closure == {0,1,2,5} (mask 0b100111) "
        "weight 9, unique");

    // the events face : the per-NODE signed weight callback
    const auto roster_e = calculate_maximum_weight_closure_events(
        stations, [](uintlen_t u) noexcept { return k_station_w[u]; });
    pin(roster_e.weight == 9,
        "S2 events kernel: closure weight == 9 (three intakes amortize "
        "the booster; the west package is 5-10<0)");

    const std::vector<char> hand_roster{1, 1, 1, 0, 0, 1};
    pin(roster_e.in_closure == hand_roster,
        "S3 the roster == {0,1,2,5}: booster 1 runs for the three "
        "intakes; west intake 3 + filter 4 stay off");
    std::string running;
    for (uintlen_t u = 0; u < roster_e.in_closure.size(); ++u)
      if (roster_e.in_closure[u])
        running += ' ' + std::to_string(unsigned(u));
    std::printf("      stations running:%s   profit: %lld\n", running.c_str(),
                (long long)roster_e.weight);

    // my own closure scan ( independent re-check )
    bool closed = true;
    int64_t w = 0;
    for (const dep_t &d : k_deps)
      if (roster_e.in_closure[d.u] && !roster_e.in_closure[d.v])
        closed = false;
    for (uintlen_t u = 0; u < 6; ++u)
      if (roster_e.in_closure[u])
        w += k_station_w[u];
    pin(closed && w == roster_e.weight,
        "S4 own closure scan: the reported roster is successor-closed "
        "and its signed profit re-sums to 9");

    // the plain range face -- per-NODE weights ( signed )
    const std::vector<int64_t> sw(std::begin(k_station_w),
                                  std::end(k_station_w));
    const auto roster_r = calculate_maximum_weight_closure(stations, sw);
    pin(roster_r.weight == roster_e.weight &&
            roster_r.in_closure == roster_e.in_closure,
        "S5 range face agrees with the events face: weight 9, same "
        "roster");
  }

  std::printf(failures ? "RESULT: %d FACT(S) FAILED\n"
                       : "RESULT: ALL FACTS VERIFIED (0 failures)\n",
              failures);
  return failures;
}

} // namespace waterworks_usage

// the entry must also be visible UNQUALIFIED for a plain TU that just
// includes this header and calls run_waterworks() ( the gate 's shape ) .
using waterworks_usage::run_waterworks;

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_usage_waterworks(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return run_waterworks();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GRAPH_USERS_USAGE_WATERWORKS_FILE_
