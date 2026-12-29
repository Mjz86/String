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
// usage_roadnet.hpp -- a first-time user's city road-network router
// built on mjz::graph_ns (CSR graphs + dijkstra.hpp's Dijkstra/A* family).
//
// Scenario: a delivery company plans routes through a 9-intersection city.
// Roads are ONE-WAY with positive integer travel times (minutes). From the
// depot the program answers: the fastest time to the airport, the fastest
// ROUTE (node sequence), the farthest reachable intersection's time, and one
// unreachable-intersection fact (the landfill). A hand-written Bellman-Ford
// oracle over the same road list re-derives every distance, and the A* face
// must agree with Dijkstra on the route and the time.
//
// THE CITY (designed by hand), node ids:
//   0 depot, 1 airport, 2 docks, 3 mall, 4 stadium, 5 uni, 6 railhub,
//   7 oldtown, 8 landfill.
// One-way roads (minutes):
//   depot->mall 4        depot->oldtown 2     oldtown->mall 3
//   oldtown->stadium 5   mall->docks 3        mall->uni 6
//   mall->stadium 1      docks->airport 7     stadium->airport 2
//   stadium->uni 2       uni->railhub 3       railhub->airport 1
//   landfill->docks 9   (outbound only: nothing routes INTO the landfill)
//
// HAND DERIVATION (Dijkstra from depot, settle order, done on paper):
//   settle depot=0    : push mall 4 (depot->mall), oldtown 2 (depot->oldtown)
//   settle oldtown=2  : mall 2+3=5 >= 4 -> dropped;
//                       stadium 2+5=7 -> selected (tentative 7)
//   settle mall=4     : docks 4+3=7 (selected), uni 4+6=10 (selected),
//                       stadium 4+1=5 (improves 7 -> 5)
//   settle stadium=5  : airport 5+2=7 (selected),
//                       uni 5+2=7 (improves 10 -> 7)
//   settle airport=7  : FINAL 7, via stadium
//   settle docks=7    : airport 7+7=14 -> dropped
//   settle uni=7       : railhub 7+3=10 (selected)
//   settle railhub=10 : airport 10+1=11 -> dropped
//   landfill          : never settled -- no inbound road at all -> inf
// Final one-source distances:
//   depot 0, oldtown 2, mall 4, stadium 5, airport 7, docks 7, uni 7,
//   railhub 10, landfill inf.
// => fastest depot->airport  = 7 minutes
//    fastest route           = depot -> mall -> stadium -> airport
//       (4 + 1 + 2 = 7; unique: every final distance has exactly one last
//        improver, so the parent chain is deterministic)
//    farthest reachable      = railhub, 10 minutes (runners-up 7)
//    unreachable             = landfill (inf distance, no parent, and the
//                               transpose graph has an empty row for it)
//
// A* HEURISTIC (for calculate_A_start_path): h(v) = at-best minutes remaining
//   to the airport. h must be CONSISTENT: h(u) <= w(u,v) + h(v) on every road
//   (exactly the Johnson-reweight non-negativity the face needs). Hand check:
//     h(depot)=7, h(airport)=0, h(docks)=7, h(mall)=3, h(stadium)=2,
//     h(uni)=4, h(railhub)=1, h(oldtown)=6, h(landfill)=16.
//   depot->mall: 7<=4+3; depot->oldtown: 7<=2+6; oldtown->mall: 6<=3+3;
//   oldtown->stadium: 6<=5+2; mall->docks: 3<=3+7; mall->uni: 3<=6+4;
//   mall->stadium: 3<=1+2; docks->airport: 7<=7+0; stadium->airport: 2<=2+0;
//   stadium->uni: 2<=2+4; uni->railhub: 4<=3+1; railhub->airport: 1<=1+0;
//   landfill->docks: 16<=9+7.  All 13 roads consistent.

#ifndef MJZ_GRAPH_USERS_USAGE_ROADNET_FILE_
#define MJZ_GRAPH_USERS_USAGE_ROADNET_FILE_

#include "../../csr.hpp"
#include "../../dijkstra.hpp"

namespace roadnet_demo {
using namespace mjz;           // the scalars (uintlen_t, version_t, ...)
using namespace mjz::graph_ns; // the graph family

using dist_t = uint32_t; // travel minutes; unsigned integral per lib contract

// ------------------------------------------------------------------ city data
inline constexpr uintlen_t depot = 0, airport = 1, docks = 2, mall = 3,
                           stadium = 4, uni = 5, railhub = 6, oldtown = 7,
                           landfill = 8, n_nodes = 9, n_roads = 13;
inline constexpr const char *names[n_nodes] = {
    "depot", "airport", "docks",   "mall",    "stadium",
    "uni",   "railhub", "oldtown", "landfill"};
struct road_t {
  uintlen_t from, to;
  dist_t minutes;
};
// The road order inside a from-node's row IS the CSR edge order; the weight
// vector below is flattened the same way, because dijkstra.hpp's faces take
// PER-EDGE weights indexed by the CSR flat edge id.
inline constexpr road_t roads[n_roads] = {
    {depot, mall, 4},      {depot, oldtown, 2}, {oldtown, mall, 3},
    {oldtown, stadium, 5}, {mall, docks, 3},    {mall, uni, 6},
    {mall, stadium, 1},    {docks, airport, 7}, {stadium, airport, 2},
    {stadium, uni, 2},     {uni, railhub, 3},   {railhub, airport, 1},
    {landfill, docks, 9}};

// ------------------------------------------------- hand-derived expectations
inline constexpr dist_t want_airport_minutes = 7;
inline constexpr dist_t want_far_minutes = 10;
inline constexpr uintlen_t want_far_node = railhub;
inline constexpr uintlen_t want_route_len = 4;
inline constexpr uintlen_t want_route[want_route_len] = {depot, mall, stadium,
                                                         airport};

static void check(int &failures, bool ok, const char *fact) noexcept {
  std::printf("  [%s] %s\n", ok ? "PASS" : "FAIL", fact);
  if (!ok)
    ++failures;
}

inline int run_roadnet() noexcept {
  int failures = 0;
  const dist_t inf = distance_inf<version_t{}, dist_t>();
  const uint64_t oracle_inf = uint64_t(1) << 63; // my own, not the lib's

  // rows[u] = the one-way targets of u, in road-list order
  std::vector<std::vector<uintlen_t>> rows(n_nodes);
  for (const auto &r : roads)
    rows[r.from].push_back(r.to);
  // edge weights flattened in exactly the order make_basic_forest numbers
  // edges (node order, then road order inside the row)
  std::vector<dist_t> edge_weights;
  edge_weights.reserve(n_roads);
  uintlen_t settle_edge = uintlen_t(-1); // stadium->airport's CSR edge id
  for (uintlen_t u = 0; u < n_nodes; ++u)
    for (const auto &r : roads)
      if (r.from == u) {
        if (u == stadium && r.to == airport)
          settle_edge = uintlen_t(edge_weights.size());
        edge_weights.push_back(r.minutes);
      }

  // named forests: the lazy views below capture them (never a temporary)
  const auto city = make_basic_forest(rows); // u -> {one-way targets}
  const auto inbound = city.make_inv();      // who routes INTO u

  std::printf("== mjz::graph_ns roadnet demo (delivery routing) ==\n");
  check(failures,
        city.is_graph() && city.node_count() == n_nodes &&
            city.edge_count() == n_roads,
        "road table: 9 intersections, 13 one-way roads, CSR checks pass");

  // the library faces
  auto [parents, dists] = calculate_shortest_positive_path_distanced(
      depot, city, edge_weights); // parents + [0,N)+[N,N+E) distance vector

  // [fact] fastest travel time to the airport
  check(failures, dists[airport] == want_airport_minutes,
        "fastest depot->airport travel time is 7 min");

  // [fact] the fastest route, walked back from the parents array
  std::vector<uintlen_t> route;
  for (uintlen_t v = airport; v != uintlen_t(-1); v = parents[v])
    route.push_back(v);
  std::ranges::reverse(route);
  bool route_ok = route.size() == want_route_len;
  for (uintlen_t i = 0; route_ok && i < route.size(); ++i)
    route_ok = route[i] == want_route[i];
  check(failures, route_ok,
        "fastest route: depot -> mall -> stadium -> airport (parents face)");
  if (route_ok) {
    std::printf("      route:");
    for (auto v : route)
      std::printf(" %s", names[v]);
    std::printf(" (%u min)\n", unsigned(dists[airport]));
  }

  // [fact] every leg of that route is a real one-way road, and the leg
  //        weights sum to the same 7 minutes
  uint64_t route_minutes = 0;
  bool legs_ok = route_ok;
  for (uintlen_t i = 0; legs_ok && i + 1 < route.size(); ++i) {
    bool leg = false;
    for (auto e : city.get_edge_of(route[i])) // a view of the named forest
      if (e.to == route[i + 1]) {
        route_minutes += edge_weights[e.index];
        leg = true;
        break;
      }
    legs_ok = leg;
  }
  check(failures, legs_ok && route_minutes == want_airport_minutes,
        "route legs are real one-way roads; leg weights 4+1+2 sum to 7 min");

  // [fact] the farthest reachable intersection
  uintlen_t reached = 0;
  uintlen_t far_node = depot; // depot's own distance (0) is never inf
  for (uintlen_t v = 0; v < n_nodes; ++v)
    if (dists[v] != inf) {
      ++reached;
      if (dists[v] > dists[far_node])
        far_node = v;
    }
  check(failures,
        far_node == want_far_node && dists[far_node] == want_far_minutes &&
            reached == n_nodes - 1,
        "farthest intersection: railhub, 10 min (8 of 9 reachable)");

  // [facts] the unreachable intersection: distance + parent sentinels, and
  //         the structural fact in the transpose graph (no inbound roads)
  check(failures, dists[landfill] == inf && parents[landfill] == uintlen_t(-1),
        "landfill unreachable: distance stays at the inf sentinel, no parent");
  check(failures, std::ranges::empty(inbound.get_row_of(landfill)),
        "structural: the transpose graph's inbound row for the landfill is "
        "empty (nothing routes into it)");
  check(failures, parents[depot] == uintlen_t(-1),
        "depot's parent is the none sentinel (the source has no parent)");

  // [fact] my own Bellman-Ford oracle (over my own road list, no lib types)
  std::vector<uint64_t> od(n_nodes, oracle_inf);
  od[depot] = 0;
  for (bool changed = true; changed;) {
    changed = false;
    for (const auto &r : roads)
      if (od[r.from] != oracle_inf && od[r.from] + r.minutes < od[r.to]) {
        od[r.to] = od[r.from] + r.minutes;
        changed = true;
      }
  }
  bool oracle_ok = true;
  for (uintlen_t v = 0; v < n_nodes; ++v)
    oracle_ok = oracle_ok && ((dists[v] == inf) == (od[v] == oracle_inf)) &&
                (dists[v] == inf || uint64_t(dists[v]) == od[v]);
  check(failures, oracle_ok,
        "hand-written Bellman-Ford oracle agrees on all 9 distances "
        "(finite values and the unreachable sentinel)");

  // [fact] the thin distance face and the distanced face agree
  auto dists_only = calculate_shortest_positive_path_entry_edge_distance(
      depot, city, edge_weights);
  bool faces_ok = dists_only.size() == n_nodes + n_roads &&
                  dists.size() == n_nodes + n_roads;
  for (uintlen_t v = 0; faces_ok && v < n_nodes; ++v)
    faces_ok = dists_only[v] == dists[v];
  check(failures, faces_ok,
        "thin distance face and distanced face agree on all 9 node slots");

  // [fact] the documented N+E distance-vector layout: the settling edge's
  //        slot (N + its edge id) holds the settled node's final distance
  check(failures,
        dists.size() == n_nodes + n_roads &&
            dists[n_nodes + settle_edge] == want_airport_minutes,
        "N+E layout: 22 slots; the airport's settling-edge slot 9+8 holds 7");

  // [fact] the A* heuristic is consistent on every road (the face's reweight
  //        needs w'(u,v) = w + h(v) - h(u) >= 0)
  constexpr std::array<dist_t, n_nodes> potential{7, 0, 7, 3, 2, 4, 1, 6, 16};
  bool consistent = true;
  for (const auto &r : roads)
    consistent = consistent && potential[r.from] <= r.minutes + potential[r.to];
  check(failures, consistent,
        "A* heuristic consistent on all 13 roads (h(u) <= w + h(v))");

  // [fact] A* depot->airport: same route, same time
  const auto astar =
      calculate_A_start_path(depot, airport, city, edge_weights, potential);
  std::vector<uintlen_t> a_seq{depot};
  bool astar_ok = astar.size() + 1 == want_route_len;
  uint64_t a_minutes = 0;
  for (uintlen_t e : astar) {
    auto ft = city.get_edge_from_to(e);
    astar_ok = astar_ok && ft.first == a_seq.back();
    a_seq.push_back(ft.second);
    a_minutes += edge_weights[e];
  }
  for (uintlen_t i = 0; astar_ok && i < a_seq.size(); ++i)
    astar_ok = a_seq[i] == want_route[i];
  check(failures, astar_ok && a_minutes == want_airport_minutes,
        "A* depot->airport finds the same route, total 7 min");

  // [fact] the events kernel with a cancellable early exit: stop the walk
  //        the moment the airport settles (the "route is done" shortcut)
  std::vector<dist_t> early(n_nodes + city.edge_count(), inf);
  bool railhub_settled = false, airport_settled = false;
  auto on_settle = [&](uintlen_t v) noexcept {
    railhub_settled |= v == railhub;
    airport_settled |= v == airport;
    return v == airport; // true = cancel the whole walk
  };
  auto keep_going = [](auto &&...) noexcept { return false; };
  calculate_shortest_positive_path_entry_edge_distance_events(
      early, depot, city,
      [&](auto e) noexcept { return edge_weights[e.index]; }, on_settle,
      keep_going, keep_going, keep_going, keep_going, keep_going);
  check(failures,
        early[depot] == 0 && early[airport] == want_airport_minutes &&
            airport_settled && !railhub_settled,
        "events kernel: early exit right at the airport's settle (7); "
        "railhub never settled");

  std::printf("%s\n", failures ? "RESULT: FAILED" : "RESULT: ALL PINS PASSED");
  return failures ? 1 : 0;
}
} // namespace roadnet_demo

// keep the demo in its namespace, but let the plain `run_roadnet()` spelling
// work from a TU that only includes this header
using roadnet_demo::run_roadnet;

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_usage_roadnet(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return run_roadnet();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GRAPH_USERS_USAGE_ROADNET_FILE_
