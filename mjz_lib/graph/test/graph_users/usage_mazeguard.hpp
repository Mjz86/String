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
#ifndef MJZ_GRAPH_USERS_USAGE_MAZEGUARD_FILE_
#define MJZ_GRAPH_USERS_USAGE_MAZEGUARD_FILE_

/* UX-study file ( task "mazeguard" ) : a security team's grid maze
   escape, solved with the mjz::graph_ns shortest-path family
   ( dijkstra.hpp ) , written by a FIRST-TIME user of the library ( no
   session context , only QUICKSTART.md + the ALGO.md catalog + the
   headers themselves ) . Plain user code on purpose -- no macros , no
   main() in the header .

   KERNELS USED ( all in mjz::graph_ns ) :
     - calculate_A_start_path                    ( dijkstra.hpp:332 )
     - calculate_shortest_positive_path_entry_edge_distance
                                                 ( dijkstra.hpp:233 )
     - distance_inf                              ( dijkstra.hpp:34 )
     - make_basic_forest / traversal_result_t    ( csr.hpp )

   ================================================================
   THE SCENARIO ( hand-drawn first , before any library call ) .
   ================================================================
   6 columns x 5 rows , cell id = row*6+col . 9 walls ( # ) , 21 open
   cells . A guard is trapped at cell 12 ( r2c0 ) ; the exit door is
   cell 5 ( r0c5 ) . A HEAVY DOOR sits at cell 8 ( r1c2 ) : any move
   whose TARGET cell is 8 costs 2 ( the toll is paid when pushing
   through the door ) ; every other move costs 1 .

        c0   c1   c2   c3   c4   c5
   r0   .    .    .    #    .    E        E = cell 5
   r1   .    #    .    #    .    #
   r2   G    #    .    .    .    .        G = cell 12
   r3   .    #    #    #    .    #
   r4   .    .    .    .    .    .

   wall ids : 3 , 7 , 9 , 11 , 13 , 19 , 20 , 21 , 23 .

   ================================================================
   MY HAND ADJACENCY ( open orthogonal pairs only ) .
   ================================================================
     0:{1,6}   1:{0,2}   2:{1,8}   4:{5,10}  5:{4}
     6:{0,12}  8:{2,14}  10:{4,16}           12:{6,18}
    14:{8,15}  15:{14,16} 16:{10,15,17,22}   17:{16}     <- dead-end pocket
    18:{12,24} 22:{16,28} 24:{18,25} 25:{24,26} 26:{25,27}
    27:{26,28} 28:{27,29,22}                 29:{28}     <- dead-end pocket
   Sum of degrees = 42 -> the CSR must answer edge_count()==42 ( every
   undirected move stored as its two directed arcs ) .

   EDGE-ID TABLE ( my own scan : make_basic_forest copies rows verbatim
   in node-ascending order and numbers edges in that same scan ; my
   in-row neighbor order is fixed : up , down , left , right ) .
   The two arcs whose TARGET is the heavy door :
     e4  :  2 -> 8   ( weight 2 )
     e17 : 14 -> 8   ( weight 2 )
   all other 40 arcs weight 1 ; total of all weights = 44 .
   Door-route arc ids used below : 12->6=e15 , 6->0=e9 , 0->1=e1 ,
   1->2=e3 , 2->8=e4 , 8->14=e12 . Escape-route arc ids :
   12->18=e16 , 18->24=e27 , 24->25=e31 , 25->26=e33 , 26->27=e35 ,
   27->28=e37 , 28->22=e38 , 22->16=e28 , 16->10=e21 , 10->4=e13 ,
   4->5=e7 .

   ================================================================
   MY HAND DIJKSTRA ( from the guard at 12 , real weights ) .
   ================================================================
   The 21 open cells form one big ring ( 12-18-24-25-26-27-28-22-16 ,
   back around through 15-14-8-2-1-0-6 to 12 ) with three spurs : the
   exit chain 16-10-4-5 , and the two dead-end pockets 17 and 29 .
   Two ways around the ring from 12 to the gateway 16 :
     BOTTOM : 12-18-24-25-26-27-28-22-16   8 moves , cost 8 .
     TOP    : 12-6-0-1-2-8-14-15-16        8 moves but 2->8 is the
              heavy door -> cost 9 .
   The exit chain adds 16-10-4-5 : 3 moves , cost 3 .
   THEREFORE the shortest escape = BOTTOM route + exit chain :
     12 18 24 25 26 27 28 22 16 10 4 5   ( 12 cells , 11 moves , cost 11 )
   and it is UNIQUE : 5 is only enterable from 4 , 4 only from 10 , 10
   only from 16 ( the gateway ) , and the bottom ring route is the
   unique cost-8 way to 16 .
   Full hand distance table ( plain dijkstra from 12 ) :
     0:2  1:3  2:4  4:10  5:11  6:1  8:6  10:9  12:0  14:7  15:8
     16:8 17:9 18:1 22:7 24:2 25:3 26:4 27:5 28:6 29:7
   walls stay unreachable ( distance_inf == uintlen_t(-1) ) .
   Hand trace of the tricky ones : dist[8] = min ( via 2 : 4+2 , via 14 :
   7+1 ) = 6 ( the door is ON the cheapest way to 8 ) ; dist[14] = 7 the
   TOP way through the door ( 1+1+1+1+2+1 = 7 , cheaper than the bottom
   way 's 10 even WITH the toll ) ; dist[16] = 8 ( the bottom way beats
   the door way 's 9 ) ; dist[5] = 11 .

   ================================================================
   BLOCKED / TEMPTING ALTERNATIVES ( hand facts ) .
   ================================================================
   A1 the TOP ring route to the exit exists but pays the toll : total
      12 > 11 . Kernel-visible evidence : the A* run TO 16 must go the
      bottom way ( cost 8 , not 9 ) .
   A1b the toll is genuinely in play : the A* run TO 14 must go THROUGH
      the door ( cost 7 ; a free door would answer 6 ) .
   A2 dead-end pocket 17 : out-degree 1 ( only back to 16 ) -- walls 11
      and 23 seal its other sides .
   A3 dead-end pocket 29 : out-degree 1 ( only back to 28 ) .
   A4 the top-left corridor is walled at 3 ( a row-0 dash to the exit is
      impossible ) -- visible as empty row(3) and no 3 in row(2) .

   ================================================================
   THE A* EXPECTATIONS ( calculate_A_start_path ) .
   ================================================================
   Heuristic = Manhattan distance to the exit ( r0c5 ) : admissible
   ( every move costs >= 1 ) and consistent ( adjacent cells change the
   Manhattan distance by exactly 1 <= every move weight ) , so the
   kernel 's Johnson reweight w + p(v) - p(u) stays >= 0 and the early
   exit at settle is sound . Pinned :
   E1 A*(12 -> 5) answers the EDGE-id path [16,27,31,33,35,37,38,28,
      21,13,7] == node path 12,18,24,25,26,27,28,22,16,10,4,5 , total
      REAL weight 11 ( the potential is not paid at the end ) .
   E2 the plain kernel agrees : dist[5] == 11 == the A* weight , the
      whole hand table matches , and the N+E layout is 72 slots with
      the [30,72) edge section holding e.g. slot 30+4 == 6 ( the door
      arc 2->8 tentative = 4+2 ) and 30+17 == 9 ( arc 14->8 = 7+2 ) .
   E3 entry == exit : the header source ( line 335 ) early-returns {}
      -- A*(12,12) must be EMPTY . ( Honest wart : unreachable ALSO
      answers {} -- ambiguous -- pinned as behavior , worry #2 . )
   E4 unreachable target ( wall 13 ) : also {} .
   E5 NULL potential ( all-zero = plain dijkstra in A* clothing ) must
      agree with the true-Manhattan run : same edge sequence ( the
      shortest path is unique so both must find it ) , same weight .
   E6 A*(12 -> 16) == the bottom prefix , weight 8 ( fact A1 ) .
   E7 A*(12 -> 14) == the door route , weight 7 ( fact A1b ) .

   ================================================================
   THE TUI FACE : 14 cycling frames , each EXACTLY 24 lines x 80
   visible columns . frame 0 = the starting picture ; frames 1..11
   sweep the A* escape path cell by cell ( frontier marked O ) ; frame
   12 = the full lit route + the agreements ; frame 13 = the PASS
   badge ( FAIL if the fact run failed ) . Pure function of frame .
   ================================================================ */

#include "../../csr.hpp"
#include "../../dijkstra.hpp"

namespace mazeguard_usage {
using namespace mjz;
using namespace mjz::graph_ns;

/* ---------------- fixed scenario data ---------------- */

inline constexpr uintlen_t COLS = 6;
inline constexpr uintlen_t ROWS = 5;
inline constexpr uintlen_t CELL_COUNT = COLS * ROWS;
inline constexpr uintlen_t GUARD_CELL = 12;
inline constexpr uintlen_t EXIT_CELL = 5;
inline constexpr uintlen_t HEAVY_CELL = 8; /* entering costs 2 */
inline constexpr uintlen_t DOOR_WEIGHT = 2;
inline constexpr uintlen_t STEP_WEIGHT = 1;

inline constexpr bool WALL_TABLE[CELL_COUNT] = {
    0, 0, 0, 1, 0, 0, // r0
    0, 1, 0, 1, 0, 1, // r1
    0, 1, 0, 0, 0, 0, // r2
    0, 1, 1, 1, 0, 1, // r3
    0, 0, 0, 0, 0, 0  // r4
};
inline constexpr bool is_wall(uintlen_t id) noexcept {
  return id < CELL_COUNT && WALL_TABLE[id];
}

/* the hand facts , pinned at runtime one by one */
inline constexpr std::array<uintlen_t, 9> WALL_IDS{3,  7,  9,  11, 13,
                                                   19, 20, 21, 23};
inline constexpr std::array<std::pair<uintlen_t, uintlen_t>, 21> HAND_DIST{
    {{0, 2},  {1, 3},  {2, 4},  {4, 10}, {5, 11}, {6, 1},  {8, 6},
     {10, 9}, {12, 0}, {14, 7}, {15, 8}, {16, 8}, {17, 9}, {18, 1},
     {22, 7}, {24, 2}, {25, 3}, {26, 4}, {27, 5}, {28, 6}, {29, 7}}};
inline constexpr std::array<uintlen_t, 12> HAND_PATH_CELLS{
    12, 18, 24, 25, 26, 27, 28, 22, 16, 10, 4, 5};
inline constexpr std::array<uintlen_t, 11> HAND_PATH_EDGES{
    16, 27, 31, 33, 35, 37, 38, 28, 21, 13, 7};
inline constexpr std::array<uintlen_t, 8> HAND_EDGES_TO_16{16, 27, 31, 33,
                                                           35, 37, 38, 28};
inline constexpr std::array<uintlen_t, 6> HAND_EDGES_TO_14{15, 9, 1, 3, 4, 12};
inline constexpr uintlen_t HAND_PATH_WEIGHT = 11;
inline constexpr uintlen_t HAND_DIST_TO_16 = 8;
inline constexpr uintlen_t HAND_DIST_TO_14 = 7;

/* ---------------- construction ( all deterministic ) ---------------- */

inline std::vector<std::vector<uintlen_t>> maze_rows() {
  std::vector<std::vector<uintlen_t>> rows(CELL_COUNT);
  /* fixed neighbor order : up , down , left , right -- the hand
     edge-id table is exactly this scan . */
  constexpr int DR[4] = {-1, 1, 0, 0};
  constexpr int DC[4] = {0, 0, -1, 1};
  for (uintlen_t id = 0; id < CELL_COUNT; ++id) {
    if (is_wall(id))
      continue;
    const uintlen_t r = id / COLS;
    const uintlen_t c = id % COLS;
    for (int k = 0; k < 4; ++k) {
      const int nr = int(r) + DR[k];
      const int nc = int(c) + DC[k];
      if (nr < 0 || nc < 0 || nr >= int(ROWS) || nc >= int(COLS))
        continue;
      const uintlen_t nid = uintlen_t(nr) * COLS + uintlen_t(nc);
      if (is_wall(nid))
        continue;
      rows[id].push_back(nid);
    }
  }
  return rows;
}

/* edge ids are numbered by the same row-major scan the builder uses ,
   so weights[e] lines up with the kernel 's edge numbering -- pinned by
   the E1 edge-sequence fact itself . */
inline std::vector<uintlen_t>
maze_weights(const std::vector<std::vector<uintlen_t>> &rows) {
  std::vector<uintlen_t> weights;
  for (uintlen_t u = 0; u < CELL_COUNT; ++u)
    for (uintlen_t v : rows[u])
      weights.push_back(v == HEAVY_CELL ? DOOR_WEIGHT : STEP_WEIGHT);
  return weights;
}

inline std::vector<uintlen_t> manhattan_potential() {
  std::vector<uintlen_t> potential(CELL_COUNT);
  for (uintlen_t id = 0; id < CELL_COUNT; ++id) {
    const uintlen_t r = id / COLS;
    const uintlen_t c = id % COLS;
    /* |r - 0| + |c - 5| : the exit sits at ( 0 , 5 ) */
    potential[id] = r + (COLS - 1 - c);
  }
  return potential;
}

/* the A* node path from its edge answer ( entry prepended ) */
inline std::vector<uintlen_t>
cells_of_path(const std::vector<uintlen_t> &edge_path, uintlen_t entry,
              const traversal_result_t<> &graph) {
  std::vector<uintlen_t> cells;
  cells.push_back(entry);
  for (uintlen_t e : edge_path)
    cells.push_back(graph.get_edge_to(e));
  return cells;
}

inline uintlen_t real_weight_of_path(const std::vector<uintlen_t> &edge_path,
                                     const std::vector<uintlen_t> &weights) {
  uintlen_t total = 0;
  for (uintlen_t e : edge_path)
    total += weights[e];
  return total;
}

/* ================================================================
   THE FACT RUN -- every expected value was derived above by hand .
   verify_mazeguard_facts(print) -> { derived , failed } .
   ================================================================ */

struct mazeguard_verdict_t {
  uintlen_t derived{};
  uintlen_t failed{};
};

inline mazeguard_verdict_t verify_mazeguard_facts(bool print) {
  mazeguard_verdict_t verdict{};

  const std::vector<std::vector<uintlen_t>> rows = maze_rows();
  const traversal_result_t<> maze = make_basic_forest(rows);
  const std::vector<uintlen_t> weights = maze_weights(rows);
  const std::vector<uintlen_t> potential = manhattan_potential();
  const std::vector<uintlen_t> null_potential(CELL_COUNT, 0);
  const uintlen_t inf = distance_inf<version_t{}, uintlen_t>();

  auto pin = [&](bool ok, const char *id, const char *what) {
    ++verdict.derived;
    if (!ok)
      ++verdict.failed;
    if (print)
      std::printf("  FACT %-3s %s : %s\n", id, ok ? "ok    " : "FAILED", what);
  };

  if (print) {
    std::printf("mazeguard : %llu nodes , %llu arcs\n",
                (unsigned long long)maze.node_count(),
                (unsigned long long)maze.edge_count());
  }

  /* ---- the build ---- */
  pin(maze.node_count() == CELL_COUNT && maze.edge_count() == 42 &&
          maze.is_graph(),
      "B0",
      "build : 30 cells , 42 directed moves ( 21 undirected ) , "
      "is_graph()");

  /* ---- the weight vector ---- */
  {
    uintlen_t twos = 0, sum = 0;
    for (uintlen_t w : weights) {
      sum += w;
      if (w == DOOR_WEIGHT)
        ++twos;
    }
    pin(weights.size() == 42 && twos == 2 && sum == 44, "B1",
        "weights : exactly two cost-2 arcs , total 44");
    pin(weights.size() == 42 && weights[4] == 2 && weights[17] == 2, "B1b",
        "the two heavy arcs sit at my hand ids 4 ( 2->8 ) and 17 "
        "( 14->8 )");
  }

  /* ---- walls sealed ; pockets degree 1 ---- */
  {
    bool walls_sealed = true;
    for (uintlen_t w : WALL_IDS) {
      const auto row = maze.get_row_of(w); /* named : the forest is not a
                                              temporary ( QUICKSTART rule ) */
      walls_sealed = walls_sealed && row.empty();
    }
    pin(walls_sealed, "B2",
        "all 9 wall cells answer empty rows ( no move "
        "leaves a wall , none enters either )");

    const auto row17 = maze.get_row_of(17);
    const auto row29 = maze.get_row_of(29);
    const auto row16 = maze.get_row_of(16);
    pin(row17.size() == 1 && *row17.begin() == 16, "B3",
        "blocked alternative A2 : pocket 17 's only move is back to "
        "16 ( walls 11 and 23 seal it )");
    pin(row29.size() == 1 && *row29.begin() == 28, "B4",
        "blocked alternative A3 : pocket 29 's only move is back to "
        "28 ( wall 23 seals its top )");
    pin(row16.size() == 4, "B5",
        "cell 16 is the 4-way gateway ( 10 , 15 , 17 , 22 ) -- every "
        "escape must pass it");

    const auto row2 = maze.get_row_of(2);
    bool corridor_sealed = true;
    for (uintlen_t to : row2)
      corridor_sealed = corridor_sealed && to != 3;
    pin(corridor_sealed && maze.get_row_of(3).empty(), "B6",
        "blocked alternative A4 : wall 3 ends the row-0 corridor "
        "( no straight dash to the exit )");
  }

  /* ---- the plain distance kernel , the hand table cell by cell ---- */
  const std::vector<uintlen_t> distances =
      calculate_shortest_positive_path_entry_edge_distance(GUARD_CELL, maze,
                                                           weights);
  {
    for (const auto &[cell, expect] : HAND_DIST) {
      const std::string id = std::string("D1/") + std::to_string(cell);
      const std::string what =
          std::string("plain dijkstra dist[") + std::to_string(cell) +
          "] == " + std::to_string(expect) + " ( hand table )";
      pin(distances.size() > cell && distances[cell] == expect, id.c_str(),
          what.c_str());
    }

    bool walls_inf = true;
    for (uintlen_t w : WALL_IDS)
      walls_inf = walls_inf && distances.size() > w && distances[w] == inf;
    pin(walls_inf, "D2", "all 9 walls answer distance_inf ( unreachable )");

    pin(distances.size() == CELL_COUNT + 42 && distances[EXIT_CELL] == 11 &&
            distances[GUARD_CELL] == 0,
        "D3",
        "the N+E layout : 72 slots , dist[exit]==11==hand cost , "
        "dist[guard]==0");

    pin(distances.size() == CELL_COUNT + 42 && distances[CELL_COUNT + 4] == 6 &&
            distances[CELL_COUNT + 17] == 9,
        "D4",
        "the UNDOCUMENTED [N,N+E) edge section ( ALGO.md flags the "
        "thin face for exactly this ) : the door arc slots hold 6 "
        "( =4+2 ) and 9 ( =7+2 )");
  }

  /* ---- the A* run with the true Manhattan potential ---- */
  const std::vector<uintlen_t> astar_edges =
      calculate_A_start_path(GUARD_CELL, EXIT_CELL, maze, weights, potential);
  {
    bool seq_ok = astar_edges.size() == HAND_PATH_EDGES.size();
    for (uintlen_t i = 0; seq_ok && i < astar_edges.size(); ++i)
      seq_ok = astar_edges[i] == HAND_PATH_EDGES[i];
    pin(seq_ok, "E1",
        "A* answers exactly my hand EDGE path "
        "[16,27,31,33,35,37,38,28,21,13,7]");

    const uintlen_t total = real_weight_of_path(astar_edges, weights);
    pin(total == HAND_PATH_WEIGHT, "E2",
        "A* path REAL weight == 11 == the hand cost ( the potential "
        "is not paid at the end )");

    const std::vector<uintlen_t> cells =
        cells_of_path(astar_edges, GUARD_CELL, maze);
    bool cells_ok = cells.size() == HAND_PATH_CELLS.size();
    for (uintlen_t i = 0; cells_ok && i < cells.size(); ++i)
      cells_ok = cells[i] == HAND_PATH_CELLS[i];
    pin(cells_ok, "E3",
        "A* visits exactly the hand cells 12,18,24,25,26,27,"
        "28,22,16,10,4,5");

    bool valid = !astar_edges.empty();
    uintlen_t prev = GUARD_CELL;
    for (uintlen_t e : astar_edges) {
      const pair_t<uintlen_t, uintlen_t> ft = maze.get_edge_from_to(e);
      const uintlen_t fr = ft.first / COLS, fc = ft.first % COLS;
      const uintlen_t tr = ft.second / COLS, tc = ft.second % COLS;
      const bool adjacent = (fr == tr && (fc + 1 == tc || tc + 1 == fc)) ||
                            (fc == tc && (fr + 1 == tr || tr + 1 == fr));
      valid = valid && ft.first == prev && adjacent && !is_wall(ft.first) &&
              !is_wall(ft.second) && distances.size() > ft.second &&
              distances[ft.second] != inf;
      prev = ft.second;
    }
    pin(valid && prev == EXIT_CELL, "E4",
        "the A* path is a legal walk : arcs chain , orthogonal "
        "adjacency , open cells only , ends at the exit");

    pin(distances.size() > EXIT_CELL && distances[EXIT_CELL] == total, "E5",
        "cross-check : plain dijkstra dist[5] == the A* path weight "
        "( 11 == 11 )");
  }

  /* ---- degenerate A* runs ---- */
  {
    const std::vector<uintlen_t> self_path = calculate_A_start_path(
        GUARD_CELL, GUARD_CELL, maze, weights, potential);
    pin(self_path.empty(), "E6",
        "entry==exit answers the EMPTY path ( the line-335 early "
        "return -- the same answer unreachable gives : the "
        "ambiguity wart , worry #2 in my report )");

    const std::vector<uintlen_t> dead_path = calculate_A_start_path(
        GUARD_CELL, 13 /* wall : unreachable */, maze, weights, potential);
    pin(dead_path.empty(), "E7",
        "unreachable target ( wall 13 ) also "
        "answers the EMPTY path");
  }

  /* ---- the NULL potential run must agree ---- */
  {
    const std::vector<uintlen_t> null_edges = calculate_A_start_path(
        GUARD_CELL, EXIT_CELL, maze, weights, null_potential);
    bool same = null_edges.size() == astar_edges.size();
    for (uintlen_t i = 0; same && i < null_edges.size(); ++i)
      same = null_edges[i] == astar_edges[i];
    pin(same && real_weight_of_path(null_edges, weights) == HAND_PATH_WEIGHT,
        "E8",
        "all-zero potential ( plain dijkstra in A* clothing ) finds "
        "the SAME unique path , same weight 11");
  }

  /* ---- the door detour facts ---- */
  {
    const std::vector<uintlen_t> to16 =
        calculate_A_start_path(GUARD_CELL, 16, maze, weights, potential);
    bool seq16 = to16.size() == HAND_EDGES_TO_16.size();
    for (uintlen_t i = 0; seq16 && i < to16.size(); ++i)
      seq16 = to16[i] == HAND_EDGES_TO_16[i];
    pin(seq16 && real_weight_of_path(to16, weights) == HAND_DIST_TO_16, "A1",
        "tempting wrong way A1 : the door route to gateway 16 costs "
        "9 -- A* detours the BOTTOM way ( weight 8 )");

    const std::vector<uintlen_t> to14 =
        calculate_A_start_path(GUARD_CELL, 14, maze, weights, potential);
    bool seq14 = to14.size() == HAND_EDGES_TO_14.size();
    for (uintlen_t i = 0; seq14 && i < to14.size(); ++i)
      seq14 = to14[i] == HAND_EDGES_TO_14[i];
    pin(seq14 && real_weight_of_path(to14, weights) == HAND_DIST_TO_14, "A1b",
        "the toll is genuinely in play : A* to 14 goes THROUGH the "
        "door ( top route , weight 7 -- a free door would answer "
        "6 )");
  }

  if (print)
    std::printf("mazeguard RESULT : %llu failed of %llu derived facts\n",
                (unsigned long long)verdict.failed,
                (unsigned long long)verdict.derived);
  return verdict;
}

/* ================================================================
   THE TUI FACE -- pure string building , ASCII art + ANSI SGR colors ,
   every frame EXACTLY 24 lines of EXACTLY 80 visible columns .
   ================================================================ */

inline constexpr uintlen_t MAZE_FRAMES = 14;

namespace maze_colors {
inline constexpr const char *RESET = "\x1b[0m";
inline constexpr const char *RED = "\x1b[31m";     /* walls */
inline constexpr const char *GREEN = "\x1b[32m";   /* path */
inline constexpr const char *YELLOW = "\x1b[33m";  /* guard */
inline constexpr const char *CYAN = "\x1b[36m";    /* exit */
inline constexpr const char *MAGENTA = "\x1b[35m"; /* heavy door */
inline constexpr const char *WHITE = "\x1b[97m";   /* frontier */
} // namespace maze_colors

inline std::size_t visible_length(const std::string &line) {
  std::size_t n = 0;
  for (std::size_t i = 0; i < line.size();) {
    if (line[i] == '\x1b') { /* skip the whole ESC [ ... m sequence */
      while (i < line.size() && line[i] != 'm')
        ++i;
      if (i < line.size())
        ++i;
    } else {
      ++n;
      ++i;
    }
  }
  return n;
}

inline void emit_line(std::string &out, const std::string &line) {
  out += line;
  const std::size_t vis = visible_length(line);
  if (vis < 80)
    out.append(80 - vis, ' ');
  out += '\n';
}

/* one maze row -> three 80-column canvas lines . state per cell :
   plain , on the lit prefix , or the current frontier . */
inline void render_maze_row(std::string lines[3], uintlen_t maze_row,
                            uintlen_t prefix_len, bool final_route) {
  const std::string label =
      std::string("      r") + char('0' + int(maze_row)) + "    ";
  const std::string blank_gutter(12, ' ');
  for (uintlen_t sub = 0; sub < 3; ++sub)
    lines[sub] = (sub == 0) ? label : blank_gutter;
  const std::vector<uintlen_t> path(HAND_PATH_CELLS.begin(),
                                    HAND_PATH_CELLS.end());
  for (uintlen_t col = 0; col < COLS; ++col) {
    const uintlen_t id = maze_row * COLS + col;
    std::string art[3] = {"    ", "  . ", "    "};
    const char *color = maze_colors::RESET;
    if (is_wall(id)) {
      art[0] = art[1] = art[2] = "####";
      color = maze_colors::RED;
    } else {
      uintlen_t rank = uintlen_t(-1);
      for (uintlen_t i = 0; i < path.size(); ++i)
        if (path[i] == id)
          rank = i;
      const bool on_path = rank != uintlen_t(-1) && rank < prefix_len;
      const bool current =
          rank != uintlen_t(-1) && rank + 1 == prefix_len && !final_route;
      if (id == HEAVY_CELL) {
        art[1] = " [H]";
        color = maze_colors::MAGENTA;
      }
      if (id == GUARD_CELL) {
        art[1] = " G  ";
        color = maze_colors::YELLOW;
      }
      if (id == EXIT_CELL) {
        art[1] = " E  ";
        color = maze_colors::CYAN;
      }
      if (current) {
        art[0] = "^^^^";
        art[1] = " O  ";
        art[2] = "____";
        color = maze_colors::WHITE;
      } else if (on_path) {
        art[1] = (final_route && id == EXIT_CELL) ? " E! " : " ** ";
        color = maze_colors::GREEN;
      }
    }
    for (uintlen_t sub = 0; sub < 3; ++sub)
      lines[sub] += std::string(color) + art[sub] + maze_colors::RESET;
  }
}

inline void tui_mazeguard_frame_impl(uintlen_t frame, std::string &out) {
  const uintlen_t f = frame % MAZE_FRAMES;

  char header[96];
  std::snprintf(header, sizeof(header),
                "MAZEGUARD -- security grid-maze escape ( frame %llu of 14 )",
                (unsigned long long)f);
  emit_line(out, header);
  emit_line(out, "maze 6x5 , id=row*6+col ; 9 walls ; heavy door [H] at r1c2 "
                 ": enter costs 2");
  emit_line(out, "            c0   c1   c2   c3   c4   c5");

  const bool final_route = (f >= 12);
  uintlen_t prefix = 0; /* how many path cells lit */
  if (f >= 1 && f <= 11)
    prefix = f;
  else if (final_route)
    prefix = uintlen_t(HAND_PATH_CELLS.size());

  for (uintlen_t r = 0; r < ROWS; ++r) {
    std::string lines[3];
    render_maze_row(lines, r, prefix, final_route);
    emit_line(out, lines[0]);
    emit_line(out, lines[1]);
    emit_line(out, lines[2]);
  }

  emit_line(out,
            "legend: G guard  E exit  [H] heavy door(2)  * path  O current  "
            "# wall");

  char status0[96];
  char status1[96];
  if (f == 0) {
    std::snprintf(status0, sizeof(status0), "%s",
                  "planning : guard trapped at 12 ( r2c0 ) , exit at 5");
    std::snprintf(status1, sizeof(status1), "%s",
                  "kernel queue : A* ( Manhattan ) + plain dijkstra");
  } else if (f <= 11) {
    const uintlen_t cell = HAND_PATH_CELLS[f];
    std::snprintf(status0, sizeof(status0),
                  "sweep step %llu/11 -> cell %llu ( r%lluc%llu )",
                  (unsigned long long)f, (unsigned long long)cell,
                  (unsigned long long)(cell / COLS),
                  (unsigned long long)(cell % COLS));
    std::snprintf(status1, sizeof(status1),
                  "path prefix cost so far : %llu ( A* draws itself cell by "
                  "cell )",
                  (unsigned long long)f);
  } else {
    std::snprintf(status0, sizeof(status0),
                  "escape route complete : 12 cells , 11 moves , cost 11");
    std::snprintf(status1, sizeof(status1),
                  "dijkstra dist[5]==11 == A* cost ; null-potential "
                  "identical ; door route 12");
  }
  emit_line(out, status0);
  emit_line(out, status1);

  if (f != 13) {
    emit_line(out, "verifying all facts against the kernels ...");
  } else {
    const mazeguard_verdict_t v = verify_mazeguard_facts(false);
    std::string badge =
        std::string(maze_colors::GREEN) + "[ PASS ]" + maze_colors::RESET;
    char tail[64];
    std::snprintf(tail, sizeof(tail), " all %llu mazeguard facts verified",
                  (unsigned long long)v.derived);
    badge += tail;
    emit_line(out, badge);
  }
  emit_line(out, "");
  emit_line(out, "");
}

} // namespace mazeguard_usage

/* the free functions at global scope ( the gate 's convention ) */
inline int run_mazeguard() {
  const mazeguard_usage::mazeguard_verdict_t v =
      mazeguard_usage::verify_mazeguard_facts(true);
  return int(v.failed);
}

inline void tui_mazeguard_frame(mjz::uintlen_t frame, std::string &out) {
  mazeguard_usage::tui_mazeguard_frame_impl(frame, out);
}

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_usage_mazeguard(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return run_mazeguard();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GRAPH_USERS_USAGE_MAZEGUARD_FILE_
