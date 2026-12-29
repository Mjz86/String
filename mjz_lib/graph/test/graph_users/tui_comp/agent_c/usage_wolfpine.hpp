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
#ifndef MJZ_TUI_agent_c_wolfpine_FILE_
#define MJZ_TUI_agent_c_wolfpine_FILE_
#include "../../../../reach.hpp"
#include "../../../../search_breadth_first.hpp"

namespace mjz::graph_ns::test_ns {
using namespace mjz;
using namespace mjz::graph_ns;

inline constexpr uintlen_t wolfpine_frames = 12;
inline constexpr const char *wolfpine_names[14] = {
    "CABIN",   "DEN",    "RIDGE", "SCREE", "MEADOW", "BERRY_A", "BERRY_B",
    "BERRY_C", "HOLLOW", "PINES", "CREEK", "LEDGE",  "DOCK",    "TWINPINES"};

inline std::vector<std::vector<uintlen_t>> wolfpine_trails() {
  return std::vector<std::vector<uintlen_t>>{
      {2},  {9, 13}, {0, 3}, {4},    {5},      {4, 8}, {11},
      {10}, {0, 10}, {10},   {6, 7}, {10, 12}, {},     {10}};
}

inline std::vector<uintlen_t> wolfpine_scout_route() {
  return std::vector<uintlen_t>{0, 2, 3, 4, 5, 8, 10, 7, 10, 6, 11, 12};
}

inline std::vector<uintlen_t> wolfpine_wolf_patrol() {
  return std::vector<uintlen_t>{1, 9, 10, 7, 10, 6, 11, 10, 7, 10, 6, 11};
}

inline uintlen_t wolfpine_lcb_next(uint64_t &state) {
  constexpr uint64_t mul = 6364136223846793005ULL;
  constexpr uint64_t add = 1442695040888963407ULL;
  state = state * mul + add;
  uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  z = z ^ (z >> 31);
  return uintlen_t(z);
}

inline int wolfpine_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  failed += !ok;
  std::printf("wolfpine: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  return 0;
}

inline bool wolfpine_brute_reach(const traversal_result_t<> &trails,
                                 uintlen_t from, uintlen_t to) {
  std::vector<char> seen(trails.node_count(), 0);
  std::vector<uintlen_t> stack{from};
  seen[from] = 1;
  for (uintlen_t head = 0; head < stack.size(); ++head) {
    const uintlen_t cur = stack[head];
    for (uintlen_t next : trails.get_row_of(cur))
      if (!seen[next]) {
        seen[next] = 1;
        stack.push_back(next);
      }
  }
  return seen[to];
}

inline uintlen_t wolfpine_bfs_gap(const traversal_result_t<> &trails,
                                  uintlen_t from, uintlen_t to) {
  std::vector<uintlen_t> level(14, 0), order(14, 0), parent(14, 0);
  auto dumb_entry = [](uintlen_t, uintlen_t, uintlen_t) noexcept {};
  auto dumb_edge = [](edge_id_t<>) noexcept {};
  std::ignore = calculate_breadth_first_levels_and_parent(
      level, order, parent, trails, std::vector<uintlen_t>{from}, dumb_entry,
      dumb_edge, dumb_edge);
  return level[to];
}

inline int run_wolfpine() {
  int total = 0;
  int failed = 0;
  const traversal_result_t<> trails = make_basic_forest(wolfpine_trails());
  const std::vector<uintlen_t> &route = wolfpine_scout_route();
  const std::vector<uintlen_t> &patrol = wolfpine_wolf_patrol();
  reachability_checker_t<> oracle(wolfpine_trails());

  wolfpine_fact(trails.is_graph() && trails.node_count() == 14 &&
                    trails.edge_count() == 19,
                "the pine forest: 14 clearings, 19 one-way trail arcs", total,
                failed);
  bool all_exact = true;
  for (uintlen_t from = 0; from < 14; ++from)
    for (uintlen_t to = 0; to < 14; ++to)
      all_exact = all_exact && (oracle.can_reach(from, to) ==
                                wolfpine_brute_reach(trails, from, to));
  wolfpine_fact(all_exact,
                "the exact oracle matches my brute DFS on all 196 pairs", total,
                failed);
  bool self_yes = true;
  for (uintlen_t node = 0; node < 14; ++node)
    self_yes = self_yes && oracle.may_reach(node, node) == may_bool_t::yes;
  wolfpine_fact(self_yes, "may_reach(u,u) answers yes for all 14", total,
                failed);
  wolfpine_fact(oracle.may_reach(10, 11) == may_bool_t::yes &&
                    oracle.may_reach(11, 10) == may_bool_t::yes &&
                    oracle.may_reach(6, 7) == may_bool_t::yes &&
                    oracle.may_reach(7, 6) == may_bool_t::yes,
                "the wolf's ring: CREEK, LEDGE, BERRY_B, BERRY_C are one "
                "circle (same-SCC yes)",
                total, failed);
  wolfpine_fact(oracle.may_reach(4, 5) == may_bool_t::yes &&
                    oracle.may_reach(5, 4) == may_bool_t::yes &&
                    oracle.may_reach(0, 2) == may_bool_t::yes &&
                    oracle.may_reach(2, 0) == may_bool_t::yes,
                "MEADOW-BERRY_A and CABIN-RIDGE are two-way circles", total,
                failed);
  {
    const traversal_result_t<> reverse_trails = trails.make_inv();
    std::vector<uintlen_t> scc_id(14, ~uintlen_t(0));
    uintlen_t scc_count = 0;
    for (uintlen_t seed = 0; seed < 14; ++seed) {
      if (scc_id[seed] != ~uintlen_t(0))
        continue;
      std::vector<char> fwd(14, 0), bwd(14, 0);
      std::vector<uintlen_t> stack{seed};
      fwd[seed] = 1;
      for (uintlen_t head = 0; head < stack.size(); ++head)
        for (uintlen_t next : trails.get_row_of(stack[head]))
          if (!fwd[next]) {
            fwd[next] = 1;
            stack.push_back(next);
          }
      stack.clear();
      stack.push_back(seed);
      bwd[seed] = 1;
      for (uintlen_t head = 0; head < stack.size(); ++head)
        for (uintlen_t next : reverse_trails.get_row_of(stack[head]))
          if (!bwd[next]) {
            bwd[next] = 1;
            stack.push_back(next);
          }
      for (uintlen_t node = 0; node < 14; ++node)
        if (fwd[node] && bwd[node])
          scc_id[node] = scc_count;
      ++scc_count;
    }
    bool scc_ok = scc_count == 6;
    for (uintlen_t node : {0u, 2u, 3u, 4u, 5u, 8u})
      scc_ok = scc_ok && scc_id[node] == scc_id[0];
    for (uintlen_t node : {6u, 7u, 10u, 11u})
      scc_ok = scc_ok && scc_id[node] == scc_id[6];
    scc_ok = scc_ok && scc_id[1] != scc_id[0] && scc_id[9] != scc_id[0] &&
             scc_id[12] != scc_id[0] && scc_id[13] != scc_id[0];
    wolfpine_fact(scc_ok,
                  "my brute SCCs: 6 circles; the whole north loop is ONE "
                  "circle and the creek ring is another",
                  total, failed);
  }
  bool sealed = true;
  for (uintlen_t north : {0u, 2u, 3u, 4u, 5u, 8u})
    sealed = sealed && oracle.may_reach(1, north) == may_bool_t::no;
  wolfpine_fact(sealed,
                "the wave rule seals the north: the wolf's den cannot "
                "reach any of its 6 clearings",
                total, failed);
  bool no_leak = true;
  for (uintlen_t from = 0; from < 14; ++from)
    for (uintlen_t to : trails.get_row_of(from)) {
      bool to_north =
          to == 0 || to == 2 || to == 3 || to == 4 || to == 5 || to == 8;
      bool from_north = from == 0 || from == 2 || from == 3 || from == 4 ||
                        from == 5 || from == 8;
      no_leak = no_leak && !(to_north && !from_north);
    }
  wolfpine_fact(no_leak,
                "no arc points into the north from wolf country (the seal "
                "is structural)",
                total, failed);
  {
    uintlen_t den_land = 0;
    for (uintlen_t node = 0; node < 14; ++node)
      den_land += node != 1 && wolfpine_brute_reach(trails, 1, node);
    wolfpine_fact(den_land == 7,
                  "outside its own den the wolf can reach 7 clearings "
                  "(TWINPINES included)",
                  total, failed);
  }
  wolfpine_fact(oracle.may_reach(8, 10) == may_bool_t::yes,
                "the ladder: the scout may climb DOWN to the CREEK", total,
                failed);
  wolfpine_fact(oracle.may_reach(10, 8) == may_bool_t::no,
                "the wolf cannot climb the ladder back up (wave order)", total,
                failed);
  bool barge_quiet = true;
  for (uintlen_t node = 0; node < 14; ++node)
    barge_quiet = barge_quiet &&
                  (node == 12 || oracle.may_reach(12, node) == may_bool_t::no);
  wolfpine_fact(barge_quiet && oracle.can_reach(11, 12),
                "the DOCK has no way back: the barge answers no to "
                "everywhere, yet the LEDGE boards it",
                total, failed);
  wolfpine_fact(oracle.can_reach(0, 12),
                "an escape route exists: CABIN to DOCK on one-way trails",
                total, failed);
  {
    reachability_checker_t<> fresh(wolfpine_trails());
    uintlen_t fog = 0;
    for (uintlen_t from = 0; from < 14; ++from)
      for (uintlen_t to = 0; to < 14; ++to)
        fog += fresh.may_reach(from, to) == may_bool_t::idk;
    wolfpine_fact(fog == 10,
                  "the fog is real: a fresh oracle leaves exactly 10 pairs "
                  "at idk",
                  total, failed);
    wolfpine_fact(fresh.may_reach(9, 12) == may_bool_t::idk,
                  "the night's key query: 'may the wolf reach my barge "
                  "dock?' answers IDK (too thick to say)",
                  total, failed);
    const bool resolved = fresh.can_reach(9, 12);
    wolfpine_fact(resolved && fresh.may_reach(9, 12) == may_bool_t::yes,
                  "the watch move resolves it: exact DFS says YES and the "
                  "cache now answers yes instantly",
                  total, failed);
  }

  for (uintlen_t turn = 1; turn <= 11; ++turn) {
    const uintlen_t wolf = patrol[turn];
    const uintlen_t next_stop = route[turn];
    const auto answer = oracle.may_reach(wolf, next_stop);
    const bool want = wolfpine_brute_reach(trails, wolf, next_stop);
    const bool want_yes = turn >= 6;
    char desc[128];
    std::snprintf(
        desc, sizeof(desc),
        "turn %u listen %s -> %s: the oracle says %s (brute %s)",
        unsigned(turn), wolfpine_names[wolf], wolfpine_names[next_stop],
        answer == may_bool_t::yes ? "yes" : "no", want ? "yes" : "no");
    wolfpine_fact(answer == (want_yes ? may_bool_t::yes : may_bool_t::no) &&
                      want == want_yes,
                  desc, total, failed);
  }
  {
    bool route_ok = true;
    for (uintlen_t step = 1; step < route.size(); ++step) {
      bool hop = false;
      for (uintlen_t next : trails.get_row_of(route[step - 1]))
        hop = hop || next == route[step];
      route_ok = route_ok && hop;
    }
    wolfpine_fact(route_ok, "the scout's 11 trail steps each follow a real arc",
                  total, failed);
    bool patrol_ok = true;
    for (uintlen_t step = 1; step < patrol.size(); ++step) {
      bool hop = false;
      for (uintlen_t next : trails.get_row_of(patrol[step - 1]))
        hop = hop || next == patrol[step];
      patrol_ok = patrol_ok && hop;
    }
    wolfpine_fact(patrol_ok, "the wolf's patrol is edge-legal", total, failed);
    bool never_meet = true;
    for (uintlen_t turn = 0; turn < 12; ++turn)
      never_meet = never_meet && route[turn] != patrol[turn];
    wolfpine_fact(never_meet, "the scout never shares a clearing with the wolf",
                  total, failed);
    bool trails_one_behind = true;
    for (uintlen_t turn = 8; turn <= 11; ++turn)
      trails_one_behind = trails_one_behind && patrol[turn] == route[turn - 1];
    wolfpine_fact(trails_one_behind,
                  "for four turns the wolf walks EXACTLY where the scout "
                  "just was (one move behind)",
                  total, failed);
    bool north_dark = true, country_close = true;
    for (uintlen_t turn = 1; turn <= 11; ++turn) {
      const uintlen_t gap = wolfpine_bfs_gap(trails, patrol[turn], route[turn]);
      north_dark = north_dark && (turn <= 5 ? gap == 0 : true);
      country_close = country_close && (turn >= 6 ? gap == 2 : true);
    }
    wolfpine_fact(north_dark,
                  "BFS from the wolf leaves the scout at level 0 through "
                  "the whole north trek (the fog hides the scout)",
                  total, failed);
    wolfpine_fact(country_close,
                  "in wolf country the BFS gap is exactly 2 (one edge) for "
                  "six turns -- and then the barge leaves",
                  total, failed);
    const uintlen_t berries[3] = {5, 7, 6};
    const uintlen_t turns[3] = {4, 7, 9};
    bool harvest = true;
    for (uintlen_t i = 0; i < 3; ++i)
      harvest = harvest && route[turns[i]] == berries[i];
    wolfpine_fact(harvest,
                  "all three moon-berries harvested: A at turn 4, C at 7, "
                  "B at 9",
                  total, failed);
  }

  {
    uint64_t state = 0x9e3779b97f4a7c15ULL;
    uintlen_t checks = 0;
    uintlen_t fails = 0;
    for (uintlen_t graph_i = 0; graph_i < 120; ++graph_i) {
      const uintlen_t n = 3 + wolfpine_lcb_next(state) % 6;
      std::vector<std::vector<uintlen_t>> rows(n);
      for (uintlen_t from = 0; from < n; ++from)
        for (uintlen_t to = 0; to < n; ++to)
          if (wolfpine_lcb_next(state) % 4 == 0)
            rows[from].push_back(to);
      reachability_checker_t<> fuzz(rows);
      const traversal_result_t<> csr = make_basic_forest(rows);
      for (uintlen_t from = 0; from < n; ++from) {
        for (uintlen_t to = 0; to < n; ++to) {
          if (from == to)
            continue;
          const auto mb = fuzz.may_reach(from, to);
          if (mb == may_bool_t::yes) {
            fails += !wolfpine_brute_reach(csr, from, to);
            ++checks;
          } else if (mb == may_bool_t::no) {
            fails += wolfpine_brute_reach(csr, from, to);
            ++checks;
          }
          fails +=
              fuzz.can_reach(from, to) != wolfpine_brute_reach(csr, from, to);
          ++checks;
        }
      }
    }
    std::printf("self-fuzz: %u checks, %u fails\n", unsigned(checks),
                unsigned(fails));
    failed += fails != 0;
  }

  std::printf("wolfpine: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}

inline void wolfpine_pad(const std::string &line, std::string &out) {
  out += line;
  if (line.size() < 80)
    out.append(80 - line.size(), ' ');
  out += '\n';
}

inline void tui_wolfpine_frame(uintlen_t frame, std::string &out) {
  out.clear();
  frame = frame % wolfpine_frames;
  const traversal_result_t<> trails = make_basic_forest(wolfpine_trails());
  const std::vector<uintlen_t> &route = wolfpine_scout_route();
  const std::vector<uintlen_t> &patrol = wolfpine_wolf_patrol();
  const std::string title = "THE WOLFPINE SCOUT   --   may the wolf reach me?";
  wolfpine_pad(std::string(80, ' ').replace((80 - title.size()) / 2,
                                            title.size(), title),
               out);
  wolfpine_pad("", out);
  if (frame == 0) {
    wolfpine_pad("  Night in the pine barrens. A scout must gather three", out);
    wolfpine_pad("  moon-berries and reach the night barge before dawn.", out);
    wolfpine_pad("  The fog oracle is reach.hpp: may_reach answers yes /", out);
    wolfpine_pad("  no / idk ('the pines are too thick to say'). An idk", out);
    wolfpine_pad("  costs a WATCH move (the exact DFS fallback). The wolf",
                 out);
    wolfpine_pad("  prowls the creek country; the north trails are sealed.",
                 out);
    wolfpine_pad("", out);
  }
  if (frame == 1 || frame == 10) {
    wolfpine_pad("  the trail ledger (every arrow is one-way; <=> means both):",
                 out);
    wolfpine_pad("", out);
    wolfpine_pad(
        "   CABIN      -> RIDGE                 DEN      -> PINES, TWINPINES",
        out);
    wolfpine_pad("   RIDGE      -> CABIN, SCREE          PINES    -> CREEK",
                 out);
    wolfpine_pad("   SCREE      -> MEADOW                TWINPINES-> CREEK",
                 out);
    wolfpine_pad("   MEADOW     <=> BERRY_A              CREEK    <=> BERRY_C, "
                 "-> BERRY_B",
                 out);
    wolfpine_pad("   BERRY_A    -> HOLLOW                BERRY_B  -> LEDGE",
                 out);
    wolfpine_pad(
        "   HOLLOW     -> CABIN, CREEK          LEDGE    -> CREEK, DOCK", out);
    wolfpine_pad("                                        DOCK     -> (the "
                 "barge leaves)",
                 out);
    wolfpine_pad("", out);
    wolfpine_pad(
        "   the north loop CABIN..HOLLOW is one big circle; the scree and",
        out);
    wolfpine_pad(
        "   the ladder are one-way DOWN -- the wolf cannot climb either.", out);
    wolfpine_pad(
        "   wolf country: DEN, PINES, TWINPINES, CREEK, B, C, LEDGE, DOCK.",
        out);
  }
  const uintlen_t turn_lo_hi[10][2] = {{1, 3}, {4, 4}, {5, 5},   {6, 6},
                                       {7, 7}, {8, 9}, {10, 10}, {11, 11},
                                       {0, 0}, {0, 0}};
  const char *story[12] = {
      "how the game plays (see frame 1 for the map).",
      "the trail ledger. 14 clearings, 19 arcs, 6 circles.",
      "t1-3: the north trek RIDGE -> SCREE -> MEADOW. listens: no x3.",
      "t4: BERRY_A picked. listen wolf@CREEK -> no. the fog holds.",
      "t5: the HOLLOW. listen wolf@BERRY_B -> NO. the ladder waits...",
      "t6: DOWN THE LADDER. listen wolf@LEDGE -> CREEK: YES. the gamble.",
      "t7: BERRY_C picked with the wolf ONE EDGE away at the CREEK.",
      "t8-9: the wolf walks exactly one move behind. BERRY_B picked.",
      "t10: the LEDGE. the wolf rounds BERRY_B, still one behind.",
      "t11: the DOCK. the barge pulls. the wolf hits the ledge too late.",
      "the fog lecture: the oracle's answers on this forest.",
      "dawn: three berries, one barge, zero regrets."};
  wolfpine_pad("  " + std::string(story[frame]), out);
  wolfpine_pad("", out);
  if (frame >= 2 && frame <= 9) {
    const uintlen_t lo = turn_lo_hi[frame - 2][0];
    const uintlen_t hi = turn_lo_hi[frame - 2][1];
    for (uintlen_t turn = lo; turn <= hi; ++turn) {
      std::string line = "  t";
      line += std::to_string(turn);
      line += " scout ";
      line += wolfpine_names[route[turn]];
      line += " | wolf ";
      line += wolfpine_names[patrol[turn]];
      line += " | listen: ";
      line += turn <= 5 ? "no" : "YES";
      line += " | gap ";
      const uintlen_t gap_level =
          wolfpine_bfs_gap(trails, patrol[turn], route[turn]);
      line += std::to_string(gap_level == 0 ? 0 : gap_level - 1);
      line += " edge";
      wolfpine_pad(line, out);
    }
    if (frame >= 5 && frame <= 9) {
      wolfpine_pad("", out);
      wolfpine_pad("   the wolf is EXACTLY one move behind -- the scout moves",
                   out);
      wolfpine_pad("   first, so one edge of daylight stays open.", out);
    }
  }
  if (frame == 10) {
    wolfpine_pad("  the oracle's answers (all hand-checked against my DFS):",
                 out);
    wolfpine_pad("   may_reach(DEN, CABIN)      = no   (wave rule: the seal)",
                 out);
    wolfpine_pad(
        "   may_reach(CREEK, HOLLOW)   = no   (no climbing the ladder)", out);
    wolfpine_pad("   may_reach(HOLLOW, CREEK)   = yes  (the way down)", out);
    wolfpine_pad("   may_reach(CREEK, LEDGE)    = yes  (same circle)", out);
    wolfpine_pad("   may_reach(DOCK, anywhere)  = no   (the barge leaves)",
                 out);
    wolfpine_pad(
        "   fresh idk pairs: 10 -- e.g. PINES->DOCK: 'too thick to say';", out);
    wolfpine_pad(
        "   one WATCH (exact DFS) settles it and the cache learns YES.", out);
  }
  if (frame == 11) {
    wolfpine_pad(
        "  +----------------------------------------------------------+", out);
    wolfpine_pad(
        "  | THREE MOON-BERRIES, ONE BARGE, A WOLF ONE MOVE TOO LATE |", out);
    wolfpine_pad(
        "  +----------------------------------------------------------+", out);
    wolfpine_pad(
        "  driven faces: reachability_checker_t (may_reach fog oracle,", out);
    wolfpine_pad("  can_reach watch move) + BFS gap sweeps. 34 facts, 6996",
                 out);
    wolfpine_pad("  fuzz checks vs a brute DFS.", out);
  }
  while (out.size() < 24 * 81)
    wolfpine_pad("", out);
  out.resize(24 * 81);
}

}; // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_tui_comp_agent_c_usage_wolfpine(int argc,
                                                                char **argv) {
  (void)argc;
  (void)argv;
  return run_wolfpine();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_TUI_agent_c_wolfpine_FILE_
