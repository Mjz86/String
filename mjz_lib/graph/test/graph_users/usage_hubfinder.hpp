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
#ifndef MJZ_GRAPH_USERS_USAGE_HUBFINDER_FILE_
#define MJZ_GRAPH_USERS_USAGE_HUBFINDER_FILE_

/* UX-study file ( task "hubfinder" ) : placing a parcel hub on a small
   one-way campus with mjz::graph_ns 's distances family , written by a
   FIRST-TIME user of the library ( no session context , only
   QUICKSTART.md + ALGO.md + the headers ) . Plain user code on purpose
   -- no macros , no main() .

   The scenario : 7 buildings , 9 one-way footpaths with minute lengths ,
   ONE moving-walkway footpath with NEGATIVE time , ONE isolated
   portakabin ( the unreachable pair ) . The hub must be the building
   minimizing the worst delivery time -- the CENTER .
        0 Depot   1 Library   2 Cafeteria   3 Gym   4 Dorm   5 Lab
        6 Portakabin ( NO arcs )
        arc0 0->1 ( 4 )  arc1 1->2 ( 3 )  arc2 1->4 ( 6 )  arc3 2->3 ( 5 )
        arc4 2->5 ( 7 )  arc5 3->4 ( 2 )  arc6 3->5 ( -2 )  <- WALKWAY
        arc7 4->5 ( 3 )  arc8 5->0 ( 4 )
     the core 0..5 is one strongly-connected ring with chords ; the only
     simple cycle through the walkway is 3->5->0->1->2->3 =
     -2+4+4+3+5 = 14 > 0 , so NO negative closed walk exists .

   THE HAND ALL-PAIRS MATRIX ( source rows , minutes , "." = no path =
   the banner ' s unreached_v ) -- derived BEFORE any library call :

        0:     0     4     7    12    10    10     .
        1:    10     0     3     8     6     6     .
        2:     7    11     0     5     7     3     .
        3:     2     6     9     0     2    -2     .
        4:     7    11    14    19     0     3     .
        5:     4     8    11    16    14     0     .
        6:     .     .     .     .     .     .     0

     load-bearing derivations : every row back to 0 must pass 5->0 (
     the only arc into 0 ) ; the depot->lab route RIDES the walkway
     ( 0->1->2->3 = 12 , 12-2 = 10 , beating 13 via 1->4->5 and 14 via
     2->5 ) ; likewise 1->2->3->5 = 6 and 2->3->5 = 3 beat their
     detours ; row 3 holds the walkway itself ( -2 ) with 3->5->0 = 2 ;
     row 4 's only way out is 4->5->0 = 7 , so d(4,3) = 19 ; row 5 ' s
     5->0->1->4 = 14 beats the through-gym 18 ; row 6 has no arcs .

   THE WEIGHTED CENTER ( my own O(n^2) scan of the matrix above -- the
   oracle , never a re-run of Floyd-Warshall ) : worst delivery per
   building over the reachable CORE targets = row maxima =
        [ 12 , 10 , 11 , 9 , 19 , 16 , - ]
   ( the portakabin ' s row has no delivery facts -- not a hub
   candidate ) . -> the hub is node 3 , the GYM : weighted radius 9 ,
   weighted diameter 19 ( dorm->gym ) .

   THE HOP GRAPH ( same arcs , one hop each ) -- hand BFS levels ,
   core 0..5 :
        0:     0     1     2     3     2     3
        1:     3     0     1     2     1     2
        2:     2     3     0     1     2     1
        3:     2     3     4     0     1     1
        4:     2     3     4     5     0     1
        5:     1     2     3     4     3     0
   hop eccentricity = row max = [ 3,3,3,4,5,4 ] -> hop diameter 5 ,
   radius 3 , hop center { 0,1,2 } .
   CROSS-CHECK : the weighted center { 3 } is NOT in the hop center
   { 0,1,2 } -- the -2 walkway and the uneven minutes move the hub off
   the hop center ; but the diameter pair dorm->gym is the SAME under
   both metrics ( 19 minutes , 5 hops ) .

   BELLMAN-FORD : from the Depot ( 0 ) : [ 0,4,7,12,10,10,. ] , no
   negative cycle . From the hub ( 3 ) : [ 2,6,9,0,2,-2,. ] -- the hub '
   s walkway delivery to the lab arrives at -2 minutes . The POISON
   FLOOD demo ( bonus graph 0->1 ( 1 ) , 1->2 ( -3 ) , 2->1 ( 1 ) ,
   cycle 1->2->1 = -2 ) : from source 0 the verdict round poisons 1 and
   2 ( distances come back unreached ) while the source keeps 0 .

   First-timer trail notes ( kept where they were hit ) :
     * opt/distances.hpp did NOT compile standalone for me . the
       QUICKSTART promises " every header also compiles STANDALONE with
       NO -I flags " , but including ONLY graph/opt/distances.hpp dies
       at parse time ( g++ -std=c++2a ) :
         mjz_lib/graph/opt/distances.hpp:276:22: error: 'none_v' was not
         declared in this scope
       none_v lives in graph/opt/base.hpp : 43 , which distances.hpp
       never includes . WORKAROUND ( no library file touched ) : my
       header includes ../../opt/base.hpp FIRST , then
       ../../opt/distances.hpp .
     * the opt kernels live one namespace deeper ( QUICKSTART says so
       for the combinatorics family -- distances is one of them ) :
       mjz::graph_ns::opt_ns .
     * callbacks must be noexcept ( QUICKSTART warned ; the
       requires-clause states the arity ) .
     * the weighted face is weight_of_edge ( edge_id ) with the FULL
       canonical triple ( .index / .from / .to ) , returning int64 .
     * the Floyd settle stream is ( node , distance ) per source ROW ,
       the source implicit in call order -- the client counts ( the
       k-th call is row k/n , node k%n ) .
     * unreached_v ( 0x7fffffffffffffff ) is a LOCAL constexpr inside
       each kernel -- named in the banner , not exported -- so I pin it
       as plain INT64_MAX . */

#include "../../opt/base.hpp"      /* the trail-note workaround: none_v */
#include "../../opt/distances.hpp" /* the distances family: plain + events faces */

namespace hubfinder_usage {

namespace g = ::mjz::graph_ns;
using namespace mjz::graph_ns::opt_ns; /* the kernels live here */
using mjz::uintlen_t;                  /* the scalar lives in PARENT ns mjz */

/* ------------------------------ the campus ------------------------------- */

inline constexpr uintlen_t k_n = 7;
inline constexpr uintlen_t k_core_n = 6;
inline constexpr int64_t k_inf =
    0x7fffffffffffffff; /* unreached_v ( the banner's wording ) */

/* 0 Depot  1 Library  2 Cafeteria  3 Gym  4 Dorm  5 Lab  6 Portakabin */
inline constexpr std::array<const char *, k_n> k_bld{
    {"Depot", "Library", "Cafeteria", "Gym", "Dorm", "Lab", "Portakabin"}};

struct footpath_t {
  uintlen_t from, to;
  int64_t minutes;
};

/* the 9 one-way footpaths, flat CSR arc ids (row-major); arc 6 = walkway. */
inline constexpr std::array<footpath_t, 9> k_paths{
    {{0, 1, 4},
     {1, 2, 3},
     {1, 4, 6},
     {2, 3, 5},
     {2, 5, 7},
     {3, 4, 2},
     {3, 5, -2}, /* <- the WALKWAY: Gym -> Lab */
     {4, 5, 3},
     {5, 0, 4}}};

/* the hand-derived all-pairs matrix ( THE oracle, derived in the banner
   BEFORE any library call; the banner's "." is k_inf here). */
inline constexpr std::array<std::array<int64_t, k_n>, k_n> k_hand{{
    {{0, 4, 7, 12, 10, 10, k_inf}},
    {{10, 0, 3, 8, 6, 6, k_inf}},
    {{7, 11, 0, 5, 7, 3, k_inf}},
    {{2, 6, 9, 0, 2, -2, k_inf}},
    {{7, 11, 14, 19, 0, 3, k_inf}},
    {{4, 8, 11, 16, 14, 0, k_inf}},
    {{k_inf, k_inf, k_inf, k_inf, k_inf, k_inf, 0}},
}};

/* the hand hop table over the core (hand BFS levels, banner). */
inline constexpr std::array<std::array<uintlen_t, k_core_n>, k_core_n>
    k_hand_hops{{
        {{0, 1, 2, 3, 2, 3}},
        {{3, 0, 1, 2, 1, 2}},
        {{2, 3, 0, 1, 2, 1}},
        {{2, 3, 4, 0, 1, 1}},
        {{2, 3, 4, 5, 0, 1}},
        {{1, 2, 3, 4, 3, 0}},
    }};

/* the weighted face: weight_of_edge(edge_id) -- the canonical triple.
   My functor also AUDITS the triple ( index/from/to must match the
   forest's own rows ) and counts calls: the audit is MY check. */
struct weight_face_t {
  const std::vector<int64_t> *minutes{};
  const g::traversal_result_t<> *map{};
  uintlen_t calls{};
  uintlen_t bad_triples{};
  int64_t operator()(g::edge_id_t<> e) noexcept {
    ++calls;
    if (map->get_edge_from(e.index) != e.from ||
        map->get_edge_to(e.index) != e.to)
      ++bad_triples;
    return (*minutes)[e.index];
  }
};

/* "0  4  7  12  10  10  ." -- one matrix row, dots for unreached */
inline void print_row(const int64_t *row, uintlen_t n, const char *name) {
  std::printf("      %-10s", name);
  for (uintlen_t u = 0; u < n; ++u)
    if (row[u] == k_inf)
      std::printf("    . ");
    else
      std::printf("%4lld ", (long long)row[u]);
  std::printf("\n");
}

inline int run_hubfinder() {
  int failures = 0;
  const auto pin = [&failures](bool ok, const std::string &fact) {
    std::printf("  [%s] %s\n", ok ? "PASS" : "FAIL", fact.c_str());
    if (!ok)
      ++failures;
  };

  std::printf("=== hubfinder: a parcel hub for a 7-building one-way campus "
              "(first-time user of mjz::graph_ns) ===\n");

  /* the campus and the core ( node 6 = the isolated portakabin ) --
     row 6 was EMPTY , so the 9 flat arc ids stay IDENTICAL in both . */
  std::vector<std::vector<uintlen_t>> rows{{1}, {2, 4}, {3, 5}, {4, 5},
                                           {5}, {0},    {}};
  std::vector<std::vector<uintlen_t>> core_rows{{1},    {2, 4}, {3, 5},
                                                {4, 5}, {5},    {0}};
  std::vector<int64_t> minutes{4, 3, 6, 5, 7, 2, -2, 3, 4};
  const g::traversal_result_t<> campus = g::make_basic_forest(rows);
  const g::traversal_result_t<> core = g::make_basic_forest(core_rows);
  /* the bonus poison-flood graph: 0->1 (1), 1->2 (-3), 2->1 (1) */
  std::vector<std::vector<uintlen_t>> cycle_rows{{1}, {2}, {1}};
  std::vector<int64_t> cycle_minutes{1, -3, 1};
  const g::traversal_result_t<> tiny = g::make_basic_forest(cycle_rows);
  weight_face_t w_campus{&minutes, &campus, 0, 0}; /* the weighted face */
  weight_face_t w_core{&minutes, &core, 0, 0};
  weight_face_t w_tiny{&cycle_minutes, &tiny, 0, 0};

  std::printf("--- the campus: 7 buildings, 9 one-way footpaths, 1 walkway, "
              "1 isolated portakabin ---\n");
  {
    bool build_ok = campus.node_count() == k_n && campus.edge_count() == 9 &&
                    campus.is_graph();
    for (uintlen_t e = 0; e < 9; ++e)
      build_ok = build_ok && campus.get_edge_from(e) == k_paths[e].from &&
                 campus.get_edge_to(e) == k_paths[e].to;
    pin(build_ok, "H0 build: 7 nodes / 9 arcs / is_graph(), every arc's "
                  "(from,to) == my footpath table (own get_edge_from/to scan)");
    pin(minutes[6] == -2 && campus.get_edge_from(6) == 3 &&
            campus.get_edge_to(6) == 5,
        "H1 the walkway is arc 6: Gym(3)->Lab(5) at -2 minutes (the only "
        "negative arc)");
  }

  /* ---- Floyd-Warshall : the events face with MY weight_of_edge callback
     ; the settle stream is collected to pin its contract . */
  std::printf("--- Floyd-Warshall: the all-pairs minute matrix ---\n");
  std::vector<std::pair<uintlen_t, int64_t>> fw_stream{};
  const auto ap = calculate_all_pairs_shortest_paths_events(
      campus, w_campus, [&fw_stream](uintlen_t u, int64_t d) noexcept {
        fw_stream.emplace_back(u, d);
      });
  {
    bool eq = ap.dist.size() == k_n * k_n && !ap.has_negative_cycle;
    for (uintlen_t s = 0; s < k_n && eq; ++s)
      for (uintlen_t u = 0; u < k_n && eq; ++u)
        eq = eq && ap.dist[s * k_n + u] == k_hand[s][u];
    pin(eq, "F0 49 entries, no negative closed walk, and EVERY entry == my "
            "hand matrix (49/49, oracle = the hand table)");

    uintlen_t inf_entries = 0;
    for (int64_t d : ap.dist)
      inf_entries += uintlen_t(d == k_inf);
    pin(inf_entries == 12 && ap.dist[6 * k_n + 6] == 0,
        "F2 the infinity contract: exactly the 12 portakabin pairs (its row "
        "and column) read unreached_v 0x7fffffffffffffff; d(6,6)==0");

    pin(ap.dist[3 * k_n + 5] == -2 && ap.dist[5] == 10 &&
            ap.dist[5] == ap.dist[3] - 2,
        "F3 the walkway is on the map: d(Gym,Lab) == -2, and the depot->lab "
        "route rides it (12-2 == 10, beating the 13-minute detour)");

    bool stream_ok = fw_stream.size() == k_n * k_n;
    for (uintlen_t k = 0; k < fw_stream.size() && stream_ok; ++k)
      stream_ok = stream_ok && fw_stream[k].first == k % k_n &&
                  fw_stream[k].second == ap.dist[k];
    pin(stream_ok,
        "F4 the settle stream: 49 (node,distance) calls, the k-th carries node "
        "k%7 and dist[k] -- one row per source, the client counts");

    const auto ap_plain = calculate_all_pairs_shortest_paths(campus, minutes);
    pin(ap_plain.dist == ap.dist &&
            ap_plain.has_negative_cycle == ap.has_negative_cycle,
        "F5 the plain face (weights as the flat minute range) == the events "
        "face");

    const auto ap_core = calculate_all_pairs_shortest_paths_events(
        core, w_core, [](uintlen_t, int64_t) noexcept {});
    bool core_ok = ap_core.dist.size() == k_core_n * k_core_n &&
                   !ap_core.has_negative_cycle;
    for (uintlen_t s = 0; s < k_core_n && core_ok; ++s)
      for (uintlen_t u = 0; u < k_core_n && core_ok; ++u)
        core_ok = core_ok && ap_core.dist[s * k_core_n + u] == k_hand[s][u];
    pin(core_ok, "F6 the core subgraph run (6x6, same arc ids) == my hand core "
                 "block (36/36)");

    std::printf(
        "      the library's matrix (== the hand matrix; . = unreached):\n");
    for (uintlen_t s = 0; s < k_n; ++s)
      print_row(ap.dist.data() + s * k_n, k_n, k_bld[s]);
  }

  /* ---- the weighted center : MY OWN O(n^2) scan of MY hand matrix --
     worst delivery per building over the reachable CORE targets . */
  std::printf("--- the weighted center: my own O(n^2) scan of MY hand matrix "
              "---\n");
  uintlen_t hub = k_n;
  int64_t w_radius = k_inf;
  {
    std::array<int64_t, k_n> my_ecc{};
    for (uintlen_t s = 0; s < k_n; ++s) {
      my_ecc[s] = k_inf; /* no delivery facts until proven otherwise */
      bool all_finite = true;
      int64_t worst = 0;
      for (uintlen_t t = 0; t < k_core_n; ++t) {
        const int64_t d = k_hand[s][t];
        if (d == k_inf) {
          all_finite = false;
          break;
        }
        if (worst < d)
          worst = d;
      }
      if (all_finite)
        my_ecc[s] = worst;
    }
    pin(my_ecc[0] == 12 && my_ecc[1] == 10 && my_ecc[2] == 11 &&
            my_ecc[3] == 9 && my_ecc[4] == 19 && my_ecc[5] == 16 &&
            my_ecc[6] == k_inf,
        "C0 my own scan: worst deliveries [12,10,11,9,19,16]; the portakabin "
        "has no delivery facts");

    for (uintlen_t s = 0; s < k_n; ++s)
      if (my_ecc[s] < w_radius) {
        w_radius = my_ecc[s];
        hub = s;
      }
    int64_t w_diameter = 0;
    for (uintlen_t s = 0; s < k_n; ++s)
      if (my_ecc[s] != k_inf && w_diameter < my_ecc[s])
        w_diameter = my_ecc[s];
    pin(hub == 3 && w_radius == 9 && w_diameter == 19,
        "C1 the hub (weighted CENTER) == Gym(3): worst delivery 9 minutes; "
        "weighted radius 9, diameter 19");
    std::printf(
        "      the hub is the %s (node %llu): worst delivery %lld minutes\n",
        k_bld[hub], (unsigned long long)hub, (long long)w_radius);
  }

  /* ---- the hop face : the WHOLE campus first ( the none_v contract ) ,
     then the core . */
  std::printf("--- the hop face: eccentricities unweighted ---\n");
  {
    const auto ecc_all = calculate_eccentricities_unweighted(campus);
    bool none_ok = ecc_all.eccentricity.size() == k_n && ecc_all.center.empty();
    for (uintlen_t u = 0; u < k_n; ++u)
      none_ok = none_ok && ecc_all.eccentricity[u] == none_v;
    none_ok = none_ok && ecc_all.diameter == none_v &&
              ecc_all.radius == none_v && none_v == uintlen_t(-1);
    pin(none_ok,
        "E0 whole-campus hop face: every eccentricity none_v == uintlen_t(-1) "
        "(one isolated building -> no source reaches all), diameter/radius "
        "none_v, center empty -- the caller decides");

    std::vector<std::pair<uintlen_t, uintlen_t>> ecc_stream{};
    const auto ecc = calculate_eccentricities_unweighted_events(
        core, [&ecc_stream](uintlen_t u, uintlen_t e) noexcept {
          ecc_stream.emplace_back(u, e);
        });

    /* my OWN BFS over MY rows -- independent of the kernel under test */
    std::array<std::array<uintlen_t, k_core_n>, k_core_n> my_hops{};
    std::array<uintlen_t, k_core_n> my_bfs_ecc{};
    std::vector<uintlen_t> level(k_core_n), queue(k_core_n);
    for (uintlen_t s = 0; s < k_core_n; ++s) {
      std::fill(level.begin(), level.end(), uintlen_t(-1));
      level[s] = 0;
      queue[0] = s;
      uintlen_t qh = 0, qt = 1, far = 0;
      while (qh < qt) {
        const uintlen_t u = queue[qh++];
        for (uintlen_t v : core_rows[u])
          if (level[v] == uintlen_t(-1)) {
            level[v] = level[u] + 1;
            if (far < level[v])
              far = level[v];
            queue[qt++] = v;
          }
      }
      for (uintlen_t u = 0; u < k_core_n; ++u)
        my_hops[s][u] = level[u];
      my_bfs_ecc[s] = far;
    }
    bool hops_ok = true;
    for (uintlen_t s = 0; s < k_core_n; ++s)
      for (uintlen_t u = 0; u < k_core_n; ++u)
        hops_ok = hops_ok && my_hops[s][u] == k_hand_hops[s][u];
    pin(hops_ok, "E1a my own BFS over MY rows reproduces the hand hop table "
                 "(36/36 levels)");

    bool ecc_ok = ecc.eccentricity.size() == k_core_n;
    for (uintlen_t u = 0; u < k_core_n && ecc_ok; ++u)
      ecc_ok = ecc_ok && ecc.eccentricity[u] == my_bfs_ecc[u];
    pin(ecc_ok, "E1b the core eccentricities == my BFS max-levels == hand "
                "[3,3,3,4,5,4]");

    pin(ecc.diameter == 5 && ecc.radius == 3 && ecc.center.size() == 3 &&
            ecc.center[0] == 0 && ecc.center[1] == 1 && ecc.center[2] == 2,
        "E2 hop diameter 5, radius 3, hop center {0,1,2}");
    bool s_ok = ecc_stream.size() == k_core_n;
    for (uintlen_t u = 0; u < ecc_stream.size() && s_ok; ++u)
      s_ok = s_ok && ecc_stream[u].first == u &&
             ecc_stream[u].second == ecc.eccentricity[u];
    pin(s_ok, "E3 the eccentricity settle stream: 6 (node,ecc) calls in node "
              "order == the eccentricity row");

    /* the cross-check the task asks for */
    pin(hub == 3 && ecc.center.size() == 3 && ecc.center[0] == 0 &&
            ecc.center[1] == 1 && ecc.center[2] == 2 && hub != ecc.center[0],
        "X0 the centers DISAGREE: weighted center {Gym 3} vs hop center "
        "{0,1,2} -- the -2 walkway and the uneven minutes move the hub off the "
        "hop center");
    pin(k_hand[4][3] == 19 && k_hand_hops[4][3] == 5,
        "X1 one agreement: the diameter pair Dorm->Gym is 19 minutes AND 5 "
        "hops (both diameters share the pair)");
  }

  /* ---- Bellman-Ford : the depot route , the hub's sheet --------------- */
  std::printf("--- Bellman-Ford: the depot route and the hub's delivery "
              "sheet ---\n");
  std::vector<std::pair<uintlen_t, int64_t>> bf_stream{};
  const auto bf = calculate_shortest_path_maybe_negative_events(
      0, campus, w_campus, [&bf_stream](uintlen_t u, int64_t d) noexcept {
        bf_stream.emplace_back(u, d);
      });
  {
    bool row_ok = bf.dist.size() == k_n && !bf.has_negative_cycle;
    for (uintlen_t u = 0; u < k_n && row_ok; ++u)
      row_ok = row_ok && bf.dist[u] == k_hand[0][u];
    pin(row_ok, "B0 BF from the Depot: no negative cycle, dist == my hand "
                "matrix row 0 [0,4,7,12,10,10,.]");
    pin(bf.dist[6] == k_inf && bf.dist[0] == 0,
        "B1 the portakabin reads unreached_v 0x7fffffffffffffff; the depot "
        "itself 0");

    const auto hub_bf = calculate_shortest_path_maybe_negative_events(
        3, campus, w_campus, [](uintlen_t, int64_t) noexcept {});
    bool hub_ok = hub_bf.dist.size() == k_n && !hub_bf.has_negative_cycle;
    for (uintlen_t u = 0; u < k_n && hub_ok; ++u)
      hub_ok = hub_ok && hub_bf.dist[u] == k_hand[3][u];
    pin(hub_ok,
        "B2 BF from the hub (Gym 3): dist == my hand row 3 [2,6,9,0,2,-2,.] -- "
        "the walkway delivery to the Lab arrives at -2 minutes");

    const auto bf_plain =
        calculate_shortest_path_maybe_negative(0, campus, minutes);
    pin(bf_plain.dist == bf.dist &&
            bf_plain.has_negative_cycle == bf.has_negative_cycle,
        "B3 the plain face == the events face (depot run)");

    bool bs_ok = bf_stream.size() == k_n;
    for (uintlen_t u = 0; u < bf_stream.size() && bs_ok; ++u)
      bs_ok =
          bs_ok && bf_stream[u].first == u && bf_stream[u].second == bf.dist[u];
    pin(bs_ok, "B4 the settle stream: 7 (node,dist) calls in node order == the "
               "dist row");
  }

  /* ---- the poison flood : a genuine negative cycle ( bonus graph ) ------ */
  std::printf("--- the poison flood: a genuine negative cycle ---\n");
  {
    /* cycle 1->2->1 costs -2 */
    const auto poison = calculate_shortest_path_maybe_negative_events(
        0, tiny, w_tiny, [](uintlen_t, int64_t) noexcept {});
    pin(poison.has_negative_cycle && poison.dist.size() == 3,
        "P0 the verdict round fires: has_negative_cycle == true (the cycle "
        "1->2->1 costs -2)");
    pin(poison.dist[0] == 0 && poison.dist[1] == k_inf &&
            poison.dist[2] == k_inf,
        "P1 the poison flood: the source (not on the cycle) keeps 0; both "
        "victims read unreached_v -- 'distances of nodes reachable FROM a "
        "negative cycle are not facts'");
  }

  /* ---- the weighted-face audit ------------------------------------------ */
  std::printf("--- the weighted-face audit ---\n");
  {
    const uintlen_t total_calls = w_campus.calls + w_core.calls + w_tiny.calls;
    const uintlen_t total_bad =
        w_campus.bad_triples + w_core.bad_triples + w_tiny.bad_triples;
    pin(total_bad == 0 && total_calls > 0,
        "W0 weight_of_edge(edge_id) got the FULL canonical triple on every "
        "call (FW + BF + core + poison runs): (index,from,to) matched the "
        "forest's own rows, int64 return");
  }

  std::printf(failures ? "RESULT: %d FACT(S) FAILED\n"
                       : "RESULT: ALL FACTS VERIFIED (0 failures)\n",
              failures);
  return failures;
}

} // namespace hubfinder_usage

// the entry must also be visible UNQUALIFIED for a plain TU that just
// includes this header and calls run_hubfinder() ( the gate 's shape ) --
// the mailroute sibling documents the same lift .
using hubfinder_usage::run_hubfinder;

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_usage_hubfinder(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return run_hubfinder();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GRAPH_USERS_USAGE_HUBFINDER_FILE_
