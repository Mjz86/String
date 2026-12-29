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
#ifndef MJZ_GRAPH_USERS_USAGE_EXAMS_FILE_
#define MJZ_GRAPH_USERS_USAGE_EXAMS_FILE_

// UX-test user program: exam-week planning at a small college, riding the
// mjz graph library's coloring family (graph/color.hpp, learned from
// QUICKSTART.md + the "### color.hpp" section of ALGO.md).
// Written by a first-time user of the lib.
//
// (a) TIME SLOTS -- 8 courses, 6 students; two courses conflict iff they
//     share a student. The conflict graph (undirected, both directions in
//     the rows) is colored by greedy first-fit -> time slots.
// (b) ROOMS -- 6 exams with [start,end) intervals on one day; overlapping
//     exams need different rooms. The timeline face color_timeline assigns
//     rooms (interval-graph coloring).
//
// Every expectation below was hand-derived BEFORE running (see comments);
// brute-force oracles (my own first-fit, pairwise overlap checks, a
// max-overlap sweep) re-verify the library's answers. The entry returns 0
// iff every pinned fact holds.

#include "../../color.hpp"
#include "../../csr.hpp"

inline int run_exams() {
  namespace g = mjz::graph_ns;
  using u64 = mjz::uintlen_t;

  int fails = 0;
  const auto check = [&fails](bool ok, std::string_view what) {
    std::cout << "  [" << (ok ? "PASS" : "FAIL") << "] " << what << '\n';
    fails += !ok;
  };

  // ===================(a) the conflict graph ==================
  // Courses: 0=ALG 1=BIO 2=CHE 3=DRA 4=ECO 5=FRE 6=GEO 7=HIS.
  // Enrolment (the raw data; conflicts are derived from it):
  //   Ada {ALG,BIO,CHE}  Bo {CHE,DRA}     Cy {DRA,ECO,FRE}
  //   Dee {ALG,GEO}       Eve {BIO,FRE}   Fay {GEO,HIS}
  // Hand-derived conflicts (10 edges):
  //   Ada: ALG-BIO, ALG-CHE, BIO-CHE      Bo: CHE-DRA
  //   Cy : DRA-ECO, DRA-FRE, ECO-FRE      Dee: ALG-GEO
  //   Eve: BIO-FRE                        Fay: GEO-HIS
  // Hand-derived adjacency (both directions -> 20 slots):
  //   ALG{BIO,CHE,GEO} BIO{ALG,CHE,FRE} CHE{ALG,BIO,DRA} DRA{CHE,ECO,FRE}
  //   ECO{DRA,FRE}     FRE{BIO,DRA,ECO} GEO{ALG,HIS}     HIS{GEO}
  enum : u64 { ALG, BIO, CHE, DRA, ECO, FRE, GEO, HIS, course_count };
  static constexpr std::array<std::string_view, course_count> course_name{
      "ALG", "BIO", "CHE", "DRA", "ECO", "FRE", "GEO", "HIS"};

  const std::vector<std::vector<u64>> enrolment{{ALG, BIO, CHE}, {CHE, DRA},
                                                {DRA, ECO, FRE}, {ALG, GEO},
                                                {BIO, FRE},      {GEO, HIS}};
  std::vector<std::vector<u64>> conflict(course_count);
  for (const auto &list : enrolment) {
    for (u64 a = 0; a + 1 < list.size(); ++a) {
      for (u64 b = a + 1; b < list.size(); ++b) {
        conflict[list[a]].push_back(list[b]);
        conflict[list[b]].push_back(list[a]);
      }
    }
  }
  // the hand table above, as data (rows sorted before comparing)
  const std::vector<std::vector<u64>> hand_conflict{
      {BIO, CHE, GEO}, {ALG, CHE, FRE}, {ALG, BIO, DRA}, {CHE, ECO, FRE},
      {DRA, FRE},      {BIO, DRA, ECO}, {ALG, HIS},      {GEO}};
  bool rows_match = true;
  for (u64 u = 0; u < course_count; ++u) {
    std::vector<u64> row = conflict[u];
    std::ranges::sort(row);
    rows_match = rows_match && row == hand_conflict[u];
  }
  check(rows_match,
        "built conflict rows == hand table (10 conflicts, 20 slots)");

  // CSR storage. Named (not a temporary): .range() views capture the CSR.
  const auto graph = g::make_basic_forest(conflict);
  const auto rows = graph.range();
  bool csr_rows_match = true;
  for (u64 u = 0; u < course_count; ++u) {
    std::vector<u64> row(rows[u].begin(), rows[u].end());
    std::ranges::sort(row);
    csr_rows_match = csr_rows_match && row == hand_conflict[u];
  }
  std::cout << "== conflict graph == " << graph.node_count() << " courses / "
            << graph.edge_count() << " slots\n";
  check(graph.is_graph() && graph.node_count() == course_count &&
            graph.edge_count() == 20 && csr_rows_match,
        "CSR from the rows: 8 nodes, 20 slots, invariant ok, rows verbatim");

  // ============= (a) greedy coloring -> time slots =============
  // Hand derivation of the LOWER BOUND: Ada takes ALG, BIO and CHE, which
  // conflict pairwise ({ALG,BIO}, {ALG,CHE}, {BIO,CHE}) -- a 3-clique, so
  // any proper schedule needs >= 3 slots. No 4-clique exists: the only
  // candidate 4th nodes adjacent to all of {ALG,BIO,CHE} would need edges
  // to all three (DRA is only on CHE, FRE only on BIO, GEO only on ALG).
  //   => maximum clique (found by hand) = 3 = {ALG,BIO,CHE}.
  // Hand trace of greedy first-fit in iota order 0..7:
  //   ALG -> 0; BIO nbrs{ALG:0} -> 1; CHE nbrs{ALG:0,BIO:1} -> 2;
  //   DRA nbrs{CHE:2} -> 0; ECO nbrs{DRA:0} -> 1;
  //   FRE nbrs{BIO:1,DRA:0,ECO:1} -> 2; GEO nbrs{ALG:0} -> 1;
  //   HIS nbrs{GEO:1} -> 0.
  //   => colors by course [ALG..HIS] = {0,1,2,0,1,2,1,0}, count = 3.
  const std::vector<u64> hand_slots{0, 1, 2, 0, 1, 2, 1, 0};
  const auto [slots, slot_count] = g::color_graph_greedy(graph);

  std::cout << "\n== time slots (greedy first-fit) ==\n";
  for (u64 s = 0; s < slot_count; ++s) {
    std::cout << "  slot " << s << ':';
    for (u64 u = 0; u < course_count; ++u) {
      if (slots[u] == s)
        std::cout << ' ' << course_name[u];
    }
    std::cout << '\n';
  }
  check(slot_count == 3,
        "slot count == 3 (hand-derived; >= 3 from the {ALG,BIO,CHE} clique, "
        "3 achievable by the hand schedule)");
  check(slots == hand_slots,
        "slots == hand-traced iota first-fit {0,1,2,0,1,2,1,0}");
  bool no_shared_slot = true;
  for (u64 u = 0; u < course_count; ++u) {
    for (u64 v : conflict[u])
      no_shared_slot = no_shared_slot && slots[u] != slots[v];
  }
  check(no_shared_slot, "no conflicting pair shares a slot (all 10 edges)");
  const u64 clique_bound = 3; // max clique {ALG,BIO,CHE}, found by hand above
  check(slot_count == clique_bound,
        "slot count == max-clique lower bound 3 -> greedy is optimal here");

  // My own brute-force oracle: plain first-fit over the same rows/order.
  const auto first_fit = [](const std::vector<std::vector<u64>> &adj,
                            const std::vector<u64> &order) {
    std::vector<u64> colors(adj.size(), u64(-1));
    u64 count = 0;
    for (u64 i : order) {
      std::vector<char> used(count + 1, 0);
      for (u64 j : adj[i]) {
        if (colors[j] != u64(-1))
          used[colors[j]] = 1;
      }
      u64 pick = count;
      for (u64 c = 0; c < count; ++c) {
        if (!used[c]) {
          pick = c;
          break;
        }
      }
      colors[i] = pick;
      count = std::max(count, pick + 1);
    }
    return std::pair{colors, count};
  };
  {
    const auto oracle = first_fit(conflict, {0, 1, 2, 3, 4, 5, 6, 7});
    check(slots == oracle.first && slot_count == oracle.second,
          "my first-fit oracle (iota order) == library color_graph_greedy");
  }
  // A hand-picked order, traced by hand before running:
  //   order DRA,FRE,BIO,ALG,CHE,ECO,GEO,HIS:
  //   DRA -> 0; FRE nbrs{DRA:0} -> 1; BIO nbrs{FRE:1} -> 0;
  //   ALG nbrs{BIO:0} -> 1; CHE nbrs{ALG:1,BIO:0,DRA:0} -> 2;
  //   ECO nbrs{DRA:0,FRE:1} -> 2; GEO nbrs{ALG:1} -> 0; HIS nbrs{GEO:0} -> 1
  //   => colors by course = {1,0,2,0,2,1,0,1}, count = 3.
  {
    const std::vector<u64> order{DRA, FRE, BIO, ALG, CHE, ECO, GEO, HIS};
    const std::vector<u64> hand_custom{1, 0, 2, 0, 2, 1, 0, 1};
    const auto [colors, count] = g::color_graph_greedy_by_order(graph, order);
    const auto oracle = first_fit(conflict, order);
    check(colors == hand_custom && count == 3 && colors == oracle.first &&
              count == oracle.second,
          "custom order via color_graph_greedy_by_order: == hand trace "
          "{1,0,2,0,2,1,0,1} and == my oracle, still 3 slots");
  }
  // The chordal composition (MCS ordering + greedy). My graph is NOT chordal
  // (the 4-cycle BIO-CHE-DRA-FRE-BIO has no chord: BIO-DRA and CHE-FRE are
  // non-edges), and the face does no chordality check, so optimality is not
  // guaranteed by theory -- but I traced MCS by hand from the source
  // (buckets seeded 7..0, head-of-highest-bucket picks, reverse-row bumps):
  //   MCS order = ALG,BIO,CHE,DRA,FRE,ECO,GEO,HIS = {0,1,2,3,5,4,6,7};
  //   first-fit over that order = {0,1,2,0,1,2,1,0}, count = 3.
  {
    const auto mcs = g::optimize_maximum_cardinality_search_ordering(graph);
    const std::vector<u64> hand_mcs{0, 1, 2, 3, 5, 4, 6, 7};
    const auto [colors, count] = g::color_chordal_graph(graph);
    const auto oracle = first_fit(conflict, hand_mcs);
    bool chordal_valid = true;
    for (u64 u = 0; u < course_count; ++u) {
      for (u64 v : conflict[u]) {
        chordal_valid = chordal_valid && colors[u] != colors[v];
      }
    }
    check(mcs == hand_mcs && colors == oracle.first && colors == hand_slots &&
              count == 3 && chordal_valid,
          "color_chordal_graph: MCS order == hand trace, valid, 3 slots "
          "(graph is NOT chordal -- no chordality check, as ALGO.md says)");
  }
  // The mirror builder face: give each conflict ONCE (one direction) and
  // let the library symmetrize; greedy must answer the same (first-fit only
  // depends on neighbor SETS, not row order).
  {
    const std::vector<std::vector<u64>> once{
        {BIO, CHE, GEO}, {CHE, FRE}, {DRA}, {ECO, FRE}, {FRE}, {}, {HIS}, {}};
    const auto mirror = g::make_basic_undirect_forest_from_directed(once);
    const auto [colors, count] = g::color_graph_greedy(mirror);
    check(mirror.is_graph() && mirror.edge_count() == 20 &&
              colors == hand_slots && count == 3,
          "mirror builder (one direction per conflict) -> same 20 slots, "
          "same colors, same 3 slots");
  }

  // ===================(b) rooms via the timeline face ====================
  // 6 exams, one day, times as half-open [start,end) hours after 8:00:
  //   E0 CALC 8-12 -> [0,4)   E1 PHYS 10-13 -> [2,5)   E2 CS 9-11 -> [1,3)
  //   E3 BIO 12-16 -> [4,8)   E4 CHEM 10-14 -> [2,6)   E5 STAT 13-15 -> [5,7)
  // Hand-derived overlaps (10 pairs; the 5 others do NOT overlap):
  //   E0-E1, E0-E2, E0-E4, E1-E2, E1-E3, E1-E4, E2-E4, E3-E4, E3-E5, E4-E5.
  //   (E0-E3 touch at 12 and E1-E5 touch at 13 -- half-open, so NO overlap;
  //    E2-E3 and E2-E5 and E0-E5 are disjoint.)
  // Hand-derived MAXIMUM OVERLAP = 4, attained on [2,3): E0, E1, E2 and E4
  // are all live at t in [2,3). (t=4: E1,E3,E4 = 3; t=5: E3,E4,E5 = 3.)
  // Hand trace of the sweep (events sorted by (time*2+is_begin, id); ends
  // before begins at equal times; free-list is LIFO):
  //   E0b->room0, E2b->room1, E1b->room2, E4b->room3,
  //   E2e frees 1, E0e frees 0, E3b pops 0 (E0 ended), E1e frees 2,
  //   E5b pops 2 (E1 ended), E4e frees 3, E5e frees 2, E3e frees 0.
  //   => rooms by exam [E0..E5] = {0,2,1,0,3,2}, count = 4.
  struct exam_t {
    std::string_view name;
    u64 start, end; // [start, end), hours after 8:00
  };
  const std::array<exam_t, 6> exams{{
      {"CALC", 0, 4},
      {"PHYS", 2, 5},
      {"CS", 1, 3},
      {"BIO", 4, 8},
      {"CHEM", 2, 6},
      {"STAT", 5, 7},
  }};
  const auto overlaps = [](const exam_t &a, const exam_t &b) {
    return a.start < b.end && b.start < a.end;
  };
  std::vector<mjz::basic_index_range_t<mjz::version_t{}>> timelines;
  for (const auto &e : exams) {
    timelines.push_back({.i = e.start, .n = e.end - e.start});
  }
  const std::vector<u64> hand_rooms{0, 2, 1, 0, 3, 2};
  const auto [rooms, room_count] = g::color_timeline(timelines);

  std::cout << "\n== rooms (timeline coloring) ==\n";
  for (u64 r = 0; r < room_count; ++r) {
    std::cout << "  room " << r << ':';
    for (u64 e = 0; e < exams.size(); ++e) {
      if (rooms[e] == r)
        std::cout << ' ' << exams[e].name;
    }
    std::cout << '\n';
  }
  check(room_count == 4,
        "room count == 4 == hand-derived max overlap ([2,3): CALC,PHYS,CS,"
        "CHEM all live)");
  check(rooms == hand_rooms,
        "rooms == hand-traced sweep {0,2,1,0,3,2} (half-open: BIO reuses "
        "CALC's room at 12, STAT reuses PHYS' at 13)");
  {
    bool no_shared_room = true;
    u64 overlapping_pairs = 0;
    for (u64 a = 0; a < exams.size(); ++a) {
      for (u64 b = a + 1; b < exams.size(); ++b) {
        if (overlaps(exams[a], exams[b])) {
          ++overlapping_pairs;
          no_shared_room = no_shared_room && rooms[a] != rooms[b];
        }
      }
    }
    check(no_shared_room && overlapping_pairs == 10,
          "every one of the 10 overlapping pairs gets different rooms "
          "(pairwise oracle)");
  }
  {
    // brute-force max-overlap oracle: the max is attained at some begin
    u64 max_overlap = 0;
    for (const auto &a : exams) {
      u64 live = 0;
      for (const auto &b : exams) {
        live += (b.start <= a.start && a.start < b.end);
      }
      max_overlap = std::max(max_overlap, live);
    }
    check(max_overlap == 4 && room_count == max_overlap,
          "my sweep oracle: max overlap == 4 == room count (the timeline "
          "face is optimal on interval graphs)");
  }
  { // the packed_keys mode must answer the same as the default mode
    const auto [packed_rooms, packed_count] =
        g::color_timeline<mjz::version_t{}, true>(timelines);
    check(packed_rooms == rooms && packed_count == room_count,
          "color_timeline packed_keys mode == default mode");
  }
  {
    // 3 main halls + overflow rooms via assign_locations_linear_scan:
    // hand-derived: rooms {0,2,1,0,3,2} with threshold 3 -> CALC/PHYS/CS/
    // BIO/STAT get halls 0/2/1/0/2, CHEM (color 3) spills to overflow room 0;
    // returns {3 halls, 1 overflow room}. Callback must be noexcept.
    const std::vector<std::array<u64, 3>> live_ranges{{
        {0, 0, 4},
        {1, 2, 3},
        {2, 1, 2},
        {3, 4, 4},
        {4, 2, 4},
        {5, 5, 2},
    }};
    std::vector<bool> in_hall(6, false);
    std::vector<u64> location(6, u64(-1));
    const auto [halls, overflow] = g::assign_locations_linear_scan(
        live_ranges, 3,
        [&](u64, u64, u64 source, bool is_hall, u64 index) noexcept {
          in_hall[source] = is_hall;
          location[source] = index;
        });
    const bool assignment_ok =
        halls == 3 && overflow == 1 && in_hall[4] == false &&
        location[4] == 0 && in_hall[0] && location[0] == 0 && in_hall[1] &&
        location[1] == 2 && in_hall[2] && location[2] == 1 && in_hall[3] &&
        location[3] == 0 && in_hall[5] && location[5] == 2;
    bool hall_conflict_free = true;
    for (u64 a = 0; a < exams.size(); ++a) {
      for (u64 b = a + 1; b < exams.size(); ++b) {
        if (overlaps(exams[a], exams[b])) {
          hall_conflict_free =
              hall_conflict_free &&
              (in_hall[a] != in_hall[b] || location[a] != location[b]);
        }
      }
    }
    check(assignment_ok && hall_conflict_free,
          "assign_locations_linear_scan with 3 halls: {3 halls, 1 overflow}, "
          "CHEM -> overflow room 0, overlapping exams never share a room");
  }

  return fails;
}

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_usage_exams(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return run_exams();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GRAPH_USERS_USAGE_EXAMS_FILE_
