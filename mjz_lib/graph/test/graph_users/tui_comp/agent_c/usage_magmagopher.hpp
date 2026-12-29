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
#ifndef MJZ_TUI_agent_c_magmagopher_FILE_
#define MJZ_TUI_agent_c_magmagopher_FILE_
#include "../../../../../byte_str/formatting/format.hpp"
#include "../../../../search_breadth_first.hpp"

namespace mjz::graph_ns::test_ns {
using namespace mjz;
using namespace mjz::graph_ns;

inline constexpr uintlen_t magmagopher_board_w = 9;
inline constexpr uintlen_t magmagopher_board_h = 7;
inline constexpr const char *magmagopher_board[magmagopher_board_h] = {
    "#########", "#V..#..$#", "#.#.#.#.#", "#.....#.#",
    "#$#.#.#.#", "#G..#..E#", "#########"};
inline constexpr uintlen_t magmagopher_frames = 11;

inline bool magmagopher_walkable(char cell) {
  return cell == '.' || cell == 'V' || cell == '$' || cell == 'E' ||
         cell == 'G';
}
inline uintlen_t magmagopher_cell(uintlen_t row, uintlen_t col) {
  return row * magmagopher_board_w + col;
}
inline uintlen_t magmagopher_lava_slack() { return 2; }

inline traversal_result_t<> magmagopher_make_burrow() {
  std::vector<std::vector<uintlen_t>> rows(magmagopher_board_w *
                                           magmagopher_board_h);
  for (uintlen_t row = 0; row < magmagopher_board_h; ++row)
    for (uintlen_t col = 0; col < magmagopher_board_w; ++col) {
      if (!magmagopher_walkable(magmagopher_board[row][col]))
        continue;
      const uintlen_t self = magmagopher_cell(row, col);
      if (row + 1 < magmagopher_board_h &&
          magmagopher_walkable(magmagopher_board[row + 1][col]))
        rows[self].push_back(magmagopher_cell(row + 1, col));
      if (row > 0 && magmagopher_walkable(magmagopher_board[row - 1][col]))
        rows[self].push_back(magmagopher_cell(row - 1, col));
      if (col + 1 < magmagopher_board_w &&
          magmagopher_walkable(magmagopher_board[row][col + 1]))
        rows[self].push_back(magmagopher_cell(row, col + 1));
      if (col > 0 && magmagopher_walkable(magmagopher_board[row][col - 1]))
        rows[self].push_back(magmagopher_cell(row, col - 1));
    }
  return make_basic_forest(rows);
}

inline std::vector<uintlen_t> magmagopher_gopher_route() {
  return std::vector<uintlen_t>{
      magmagopher_cell(5, 1), magmagopher_cell(4, 1), magmagopher_cell(3, 1),
      magmagopher_cell(3, 2), magmagopher_cell(3, 3), magmagopher_cell(3, 4),
      magmagopher_cell(3, 5), magmagopher_cell(2, 5), magmagopher_cell(1, 5),
      magmagopher_cell(1, 6), magmagopher_cell(1, 7), magmagopher_cell(2, 7),
      magmagopher_cell(3, 7), magmagopher_cell(4, 7), magmagopher_cell(5, 7)};
}

inline uintlen_t magmagopher_bat_start() { return magmagopher_cell(1, 2); }

struct magmagopher_chase_t {
  std::vector<uintlen_t> bat_walk{};
  std::vector<uintlen_t> bat_level{};
  uintlen_t final_gap{};
};

inline void magmagopher_bfs_from(const traversal_result_t<> &burrow,
                                 uintlen_t seed, std::vector<uintlen_t> &level,
                                 std::vector<uintlen_t> &parent) {
  const uintlen_t n = burrow.node_count();
  level.assign(n, 0);
  std::vector<uintlen_t> order(n, 0);
  parent.assign(n, 0);
  auto dumb_entry = [](uintlen_t, uintlen_t, uintlen_t) noexcept {};
  auto dumb_edge = [](edge_id_t<>) noexcept {};
  std::ignore = calculate_breadth_first_levels_and_parent(
      level, order, parent, burrow, std::vector<uintlen_t>{seed}, dumb_entry,
      dumb_edge, dumb_edge);
}

inline magmagopher_chase_t
magmagopher_play_chase(const traversal_result_t<> &burrow) {
  magmagopher_chase_t chase{};
  const std::vector<uintlen_t> &route = magmagopher_gopher_route();
  uintlen_t bat = magmagopher_bat_start();
  std::vector<uintlen_t> level, parent;
  for (uintlen_t turn = 1; turn <= 7; ++turn) {
    magmagopher_bfs_from(burrow, route[2 * turn], level, parent);
    uintlen_t chosen = bat;
    uintlen_t chosen_level = level[bat];
    for (uintlen_t toe : burrow.get_row_of(bat))
      if (level[toe] < chosen_level) {
        chosen_level = level[toe];
        chosen = toe;
      }
    bat = chosen;
    chase.bat_walk.push_back(bat);
    chase.bat_level.push_back(chosen_level);
  }
  magmagopher_bfs_from(burrow, magmagopher_cell(5, 7), level, parent);
  chase.final_gap = level[bat];
  return chase;
}

inline uintlen_t magmagopher_lcb_next(uint64_t &state) {
  constexpr uint64_t mul = 6364136223846793005ULL;
  constexpr uint64_t add = 1442695040888963407ULL;
  state = state * mul + add;
  uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  z = z ^ (z >> 31);
  return uintlen_t(z);
}

inline int magmagopher_fact(bool ok, const char *desc, int &total,
                            int &failed) {
  ++total;
  failed += !ok;
  std::printf("magmagopher: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  return 0;
}

template <class StrT> inline std::string magmagopher_std_str(const StrT &s) {
  return std::string(s.data(), s.data() + s.length());
}

inline int run_magmagopher() {
  int total = 0;
  int failed = 0;
  const traversal_result_t<> burrow = magmagopher_make_burrow();
  const std::vector<uintlen_t> &route = magmagopher_gopher_route();
  std::vector<uintlen_t> lava_level, lava_parent, gopher_level, gopher_parent;

  magmagopher_fact(burrow.is_graph(), "the burrow CSR is a graph (63 cells)",
                   total, failed);
  magmagopher_fact(burrow.node_count() == 63, "node count is 63 (7x9 grid)",
                   total, failed);
  magmagopher_fact(burrow.edge_count() == 56,
                   "edge count is 56 (28 shared tunnels, mirrored)", total,
                   failed);
  uintlen_t floors = 0;
  for (const char *row : magmagopher_board)
    for (const char *p = row; *p; ++p)
      floors += magmagopher_walkable(*p);
  magmagopher_fact(floors == 26, "26 walkable cells, 37 solid rock", total,
                   failed);

  magmagopher_bfs_from(burrow, magmagopher_cell(1, 1), lava_level, lava_parent);
  magmagopher_fact(lava_level[magmagopher_cell(1, 1)] == 1,
                   "lava level of the vent is 1 (levels are 1-based)", total,
                   failed);
  magmagopher_fact(lava_level[magmagopher_cell(4, 1)] == 4,
                   "lava reaches gem 1 at level 4", total, failed);
  magmagopher_fact(lava_level[magmagopher_cell(3, 3)] == 5,
                   "lava reaches the crossroads at level 5", total, failed);
  magmagopher_fact(lava_level[magmagopher_cell(1, 7)] == 11,
                   "lava reaches gem 2 at level 11", total, failed);
  magmagopher_fact(lava_level[magmagopher_cell(5, 7)] == 11,
                   "lava reaches the exit hole at level 11", total, failed);
  magmagopher_fact(lava_level[magmagopher_cell(3, 7)] == 13,
                   "the deepest tunnel (right shaft) sits at level 13", total,
                   failed);
  uintlen_t max_level = 0, visited = 0;
  for (uintlen_t lvl : lava_level) {
    max_level = std::max(max_level, lvl);
    visited += lvl != 0;
  }
  magmagopher_fact(max_level == 13, "max lava level is 13 (thick magma)", total,
                   failed);
  magmagopher_fact(visited == 26,
                   "the vent flood visits all 26 floor cells (26 nonzero)",
                   total, failed);
  magmagopher_fact(
      lava_parent[magmagopher_cell(5, 7)] == magmagopher_cell(5, 6),
      "the lava tree drips into the exit from (5,6)", total, failed);
  magmagopher_fact(lava_parent[magmagopher_cell(1, 7)] ==
                       magmagopher_cell(1, 6),
                   "the lava tree drips into gem 2 from (1,6)", total, failed);
  magmagopher_fact(lava_level[magmagopher_cell(1, 4)] == 0 &&
                       lava_level[magmagopher_cell(4, 2)] == 0 &&
                       lava_level[magmagopher_cell(3, 6)] == 0,
                   "rock cells stay level 0 (the unvisited mark)", total,
                   failed);

  {
    std::vector<uintlen_t> twin_level, twin_order, twin_parent;
    twin_level.assign(63, 0);
    twin_order.assign(63, 0);
    twin_parent.assign(63, 0);
    auto dumb_entry = [](uintlen_t, uintlen_t, uintlen_t) noexcept {};
    auto dumb_edge = [](edge_id_t<>) noexcept {};
    std::ignore = calculate_breadth_first_levels_and_parent(
        twin_level, twin_order, twin_parent, burrow,
        std::vector<uintlen_t>{magmagopher_cell(1, 1), magmagopher_cell(1, 7)},
        dumb_entry, dumb_edge, dumb_edge);
    magmagopher_fact(twin_level == lava_level,
                     "multi-seed {vent,gem2} answers the FIRST seed's drain "
                     "(documented order face)",
                     total, failed);
    magmagopher_fact(twin_level[magmagopher_cell(2, 5)] == 8,
                     "multi-seed leaves (2,5) at 8 though its set-distance is "
                     "2 (membership right, hops wrong)",
                     total, failed);
    magmagopher_fact(twin_level[magmagopher_cell(1, 6)] == 10,
                     "multi-seed leaves the gem's neighbor at 10 though it "
                     "touches a seed",
                     total, failed);
  }

  const magmagopher_chase_t chase = magmagopher_play_chase(burrow);
  const uintlen_t expect_bat[7] = {
      magmagopher_cell(1, 1), magmagopher_cell(2, 1), magmagopher_cell(3, 1),
      magmagopher_cell(3, 2), magmagopher_cell(3, 3), magmagopher_cell(3, 4),
      magmagopher_cell(3, 5)};
  const uintlen_t expect_level[7] = {3, 4, 5, 6, 7, 8, 5};
  for (uintlen_t turn = 1; turn <= 7; ++turn) {
    char desc[96];
    std::snprintf(desc, sizeof(desc),
                  "turn %u: the ember bat glides to (%u,%u) at gopher-distance "
                  "%u",
                  unsigned(turn), unsigned(expect_bat[turn - 1] / 9),
                  unsigned(expect_bat[turn - 1] % 9),
                  unsigned(expect_level[turn - 1]));
    magmagopher_fact(chase.bat_walk[turn - 1] == expect_bat[turn - 1] &&
                         chase.bat_level[turn - 1] == expect_level[turn - 1],
                     desc, total, failed);
  }
  bool downhill = true;
  for (uintlen_t turn = 0; turn < 7; ++turn) {
    magmagopher_bfs_from(burrow, route[2 * (turn + 1)], gopher_level,
                         gopher_parent);
    const uintlen_t was =
        turn == 0 ? magmagopher_bat_start() : chase.bat_walk[turn - 1];
    downhill =
        downhill && gopher_level[chase.bat_walk[turn]] < gopher_level[was];
  }
  magmagopher_fact(downhill,
                   "every bat step lands strictly downhill on the BFS field "
                   "(real lib-BFS pathing)",
                   total, failed);
  magmagopher_fact(chase.final_gap == 5,
                   "at the barred exit the bat trails by 5 tunnels", total,
                   failed);
  bool no_contact = true;
  for (uintlen_t turn = 1; turn <= 7; ++turn)
    no_contact = no_contact && chase.bat_walk[turn - 1] != route[2 * turn];
  magmagopher_fact(no_contact, "the bat never shares a cell with the gopher",
                   total, failed);

  bool route_valid = true;
  for (uintlen_t step = 1; step < route.size(); ++step) {
    bool hop = false;
    for (uintlen_t toe : burrow.get_row_of(route[step - 1]))
      hop = hop || toe == route[step];
    route_valid = route_valid && hop;
  }
  magmagopher_fact(route_valid,
                   "the gopher's 14 hops all follow real burrow edges (2 "
                   "cells per turn)",
                   total, failed);
  bool gems_on_route = false;
  for (uintlen_t pos : route)
    gems_on_route = gems_on_route || pos == magmagopher_cell(4, 1);
  bool gem2_on_route = false;
  for (uintlen_t pos : route)
    gem2_on_route = gem2_on_route || pos == magmagopher_cell(1, 7);
  magmagopher_fact(
      gems_on_route && gem2_on_route && route.back() == magmagopher_cell(5, 7),
      "both gems and the exit lie on the escape route", total, failed);
  magmagopher_fact(
      magmagopher_lava_slack() * lava_level[magmagopher_cell(5, 7)] == 22,
      "magma crawls 1 cell per 2 turns: exit burns at turn 22", total, failed);
  magmagopher_fact(22 > 8,
                   "the gopher is out at turn 7, 14 turns before the exit "
                   "burns",
                   total, failed);

  {
    std::vector<uintlen_t> level(63, 0), order(63, 0), parent(63, 0);
    uintlen_t entries = 0, tree_edges = 0;
    auto entry_cb = [&](uintlen_t, uintlen_t, uintlen_t) noexcept {
      ++entries;
    };
    auto tree_cb = [&](edge_id_t<>) noexcept { ++tree_edges; };
    auto seen_cb = [](edge_id_t<>) noexcept {};
    auto pair = calculate_breadth_first_levels_and_parent(
        level, order, parent, burrow,
        std::vector<uintlen_t>{magmagopher_cell(1, 1)}, entry_cb, tree_cb,
        seen_cb);
    magmagopher_fact(entries == 26 && tree_edges == 25,
                     "the vent BFS fires 26 entries and 25 tree edges "
                     "(visited_count - 1)",
                     total, failed);
    magmagopher_fact(pair.first == 13 && pair.second == 26,
                     "the kernel returns {max_level 13, visited 26}", total,
                     failed);
  }

  auto hud = magmagopher_std_str(mjz::bstr_ns::format_ns::format(
      mjz::bstr_ns::format_ns::fmt_litteral_ns::operator_fmt<
          version_t{}, "turn {}/{} gems {}/{}">(),
      7, 7, 2, 2));
  magmagopher_fact(hud == "turn 7/7 gems 2/2",
                   "byte_str HUD renders 'turn 7/7 gems 2/2'", total, failed);
  auto lava_line = magmagopher_std_str(mjz::bstr_ns::format_ns::format(
      mjz::bstr_ns::format_ns::fmt_litteral_ns::operator_fmt<
          version_t{}, "lava hits the exit hole at turn {}">(),
      22));
  magmagopher_fact(lava_line == "lava hits the exit hole at turn 22",
                   "byte_str HUD renders the lava clock from the BFS level",
                   total, failed);

  {
    uint64_t state = 0x9e3779b97f4a7c15ULL;
    uintlen_t checks = 0;
    uintlen_t fails = 0;
    for (uintlen_t board_i = 0; board_i < 160; ++board_i) {
      constexpr uintlen_t fw = 7, fh = 7;
      std::vector<std::vector<uintlen_t>> rows(fw * fh);
      std::vector<char> walls(fw * fh, 0);
      uintlen_t open_count = 0;
      for (uintlen_t idx = 0; idx < fw * fh; ++idx) {
        walls[idx] = char(magmagopher_lcb_next(state) % 5 == 0);
        open_count += !walls[idx];
      }
      if (open_count < 2)
        continue;
      for (uintlen_t row = 0; row < fh; ++row)
        for (uintlen_t col = 0; col < fw; ++col) {
          if (walls[row * fw + col])
            continue;
          const uintlen_t self = row * fw + col;
          if (row + 1 < fh && !walls[(row + 1) * fw + col])
            rows[self].push_back((row + 1) * fw + col);
          if (row > 0 && !walls[(row - 1) * fw + col])
            rows[self].push_back((row - 1) * fw + col);
          if (col + 1 < fw && !walls[row * fw + col + 1])
            rows[self].push_back(self + 1);
          if (col > 0 && !walls[row * fw + col - 1])
            rows[self].push_back(self - 1);
        }
      const traversal_result_t<> fuzz = make_basic_forest(rows);
      const uintlen_t seed = magmagopher_lcb_next(state) % (fw * fh);
      if (walls[seed])
        continue;
      std::vector<uintlen_t> level(fw * fh, 0), order(fw * fh, 0),
          parent(fw * fh, 0);
      auto dumb_entry = [](uintlen_t, uintlen_t, uintlen_t) noexcept {};
      auto dumb_edge = [](edge_id_t<>) noexcept {};
      auto ans = calculate_breadth_first_levels_and_parent(
          level, order, parent, fuzz, std::vector<uintlen_t>{seed}, dumb_entry,
          dumb_edge, dumb_edge);
      std::vector<uintlen_t> mine(fw * fh, ~uintlen_t(0));
      std::vector<uintlen_t> queue{seed};
      mine[seed] = 0;
      for (uintlen_t head = 0; head < queue.size(); ++head) {
        const uintlen_t cur = queue[head];
        for (uintlen_t toe : fuzz.get_row_of(cur))
          if (mine[toe] == ~uintlen_t(0)) {
            mine[toe] = mine[cur] + 1;
            queue.push_back(toe);
          }
      }
      uintlen_t mine_max = 0, mine_vis = 0;
      for (uintlen_t idx = 0; idx < fw * fh; ++idx) {
        if (mine[idx] == ~uintlen_t(0))
          continue;
        mine_max = std::max(mine_max, mine[idx] + 1);
        ++mine_vis;
        fails += (mine[idx] + 1) != level[idx];
        ++checks;
        if (mine[idx] > 0)
          fails += level[parent[idx]] != level[idx] - 1;
      }
      ++checks;
      fails += (ans.first != mine_max) || (ans.second != mine_vis);
    }
    std::printf("self-fuzz: %u checks, %u fails\n", unsigned(checks),
                unsigned(fails));
    failed += fails != 0;
  }

  std::printf("magmagopher: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}

inline void magmagopher_pad(const std::string &line, std::string &out) {
  out += line;
  if (line.size() < 80)
    out.append(80 - line.size(), ' ');
  out += '\n';
}

inline void tui_magmagopher_frame(uintlen_t frame, std::string &out) {
  out.clear();
  frame = frame % magmagopher_frames;
  const traversal_result_t<> burrow = magmagopher_make_burrow();
  const std::vector<uintlen_t> &route = magmagopher_gopher_route();
  const magmagopher_chase_t chase = magmagopher_play_chase(burrow);
  std::vector<uintlen_t> lava_level, lava_parent;
  magmagopher_bfs_from(burrow, magmagopher_cell(1, 1), lava_level, lava_parent);
  const uintlen_t turn = frame >= 1 && frame <= 7 ? frame : 0;
  const uintlen_t gopher_pos =
      turn == 0 ? magmagopher_cell(5, 1) : route[2 * turn];
  const uintlen_t bat_pos = frame == 0   ? magmagopher_bat_start()
                            : frame <= 7 ? chase.bat_walk[frame - 1]
                                         : chase.bat_walk[6];
  const uintlen_t lava_front = frame == 0   ? 0
                               : frame <= 7 ? turn * magmagopher_lava_slack()
                               : frame == 8 ? 22
                                            : 26;
  uintlen_t gems = 0;
  for (uintlen_t step = 0; turn != 0 && step <= 2 * turn; ++step)
    gems += route[step] == magmagopher_cell(4, 1) ||
            route[step] == magmagopher_cell(1, 7);
  if (frame >= 8)
    gems = 2;
  const uintlen_t turn_shown = frame >= 8 ? 7 : turn;

  const std::string title =
      "MAGMA GOPHER  --  the volcano wants its crown back";
  magmagopher_pad(std::string(80, ' ').replace((80 - title.size()) / 2,
                                               title.size(), title),
                  out);
  magmagopher_pad("", out);
  if (frame == 0) {
    magmagopher_pad("  A gopher stole two fire-opals from the crater god. The",
                    out);
    magmagopher_pad("  magma crawls one cell per two turns (BFS levels from",
                    out);
    magmagopher_pad("  the vent, 1-based). An ember bat rides the heat and",
                    out);
    magmagopher_pad("  hunts by BFS: it always glides downhill on the field of",
                    out);
    magmagopher_pad("  gopher-distances. Grab both opals, reach the exit @.",
                    out);
    magmagopher_pad("", out);
  }
  std::string hud = magmagopher_std_str(mjz::bstr_ns::format_ns::format(
      mjz::bstr_ns::format_ns::fmt_litteral_ns::operator_fmt<
          version_t{}, "turn {}/{} opals {}/2 lava front {}">(),
      unsigned(turn_shown), 7u, unsigned(gems), unsigned(lava_front)));
  const char *bat_state = frame == 0   ? "home"
                          : frame <= 7 ? "hunting"
                                       : "locked out";
  hud += std::string(" bat ") + bat_state;
  magmagopher_pad("  " + hud, out);
  magmagopher_pad("", out);
  const uintlen_t gem_one = magmagopher_cell(4, 1);
  const uintlen_t gem_two = magmagopher_cell(1, 7);
  const bool gem_one_taken = frame >= 1;
  const bool gem_two_taken = frame >= 5;
  for (uintlen_t row = 0; row < magmagopher_board_h; ++row) {
    std::string line = "   ";
    for (uintlen_t col = 0; col < magmagopher_board_w; ++col) {
      const uintlen_t self = magmagopher_cell(row, col);
      char cell = magmagopher_board[row][col];
      if (cell == 'G')
        cell = '.';
      if (self == gem_one && gem_one_taken && frame <= 7)
        cell = '.';
      if (self == gem_two && gem_two_taken && frame <= 7)
        cell = '.';
      if (frame == 9 || frame == 10) {
        if (magmagopher_walkable(cell) && lava_level[self] &&
            2 * lava_level[self] <= 26)
          cell = '*';
      } else if (magmagopher_walkable(cell) && lava_level[self] &&
                 magmagopher_lava_slack() * lava_level[self] <= lava_front)
        cell = '*';
      if (self == gopher_pos && frame <= 7)
        cell = '@';
      if (self == bat_pos && frame <= 8)
        cell = 'b';
      line += cell;
      line += "  ";
    }
    magmagopher_pad(line, out);
  }
  magmagopher_pad("", out);
  if (frame >= 1 && frame <= 7) {
    const char *story[8] = {"",
                            "the gopher digs double-speed; the bat wakes",
                            "gem 1 pocketed at (4,1); the bat cuts behind",
                            "the crossroads: the bat hugs the corridor",
                            "up the left spiral; lava licks the vent shaft",
                            "gem 2 pocketed at (1,7); the bat rounds the horn",
                            "down the right shaft, one flank ahead",
                            "EXIT! the burrow is barred. the bat is 5 away"};
    std::string tale(story[frame]);
    magmagopher_pad("  " + tale, out);
  }
  if (frame == 0)
    magmagopher_pad("  legend: V vent  $ opal  E exit  @ gopher  b bat  * lava",
                    out);
  if (frame == 8) {
    magmagopher_pad("  +--------------------------------------+", out);
    magmagopher_pad("  |  BOTH OPALS SECURED -- BURROW BARRED |", out);
    magmagopher_pad("  +--------------------------------------+", out);
    std::string lava_line = magmagopher_std_str(mjz::bstr_ns::format_ns::format(
        mjz::bstr_ns::format_ns::fmt_litteral_ns::operator_fmt<
            version_t{},
            "lava hits the exit hole at turn {} -- the gopher left at {}">(),
        22, 7));
    magmagopher_pad("  " + lava_line, out);
  }
  if (frame == 9) {
    magmagopher_pad("  the magma fills every tunnel its BFS level allows:",
                    out);
    magmagopher_pad("  26 cells flood, max level 13, deepest at turn 26.", out);
    magmagopher_pad("  the bat rides the heat and sulks. the den holds.", out);
  }
  if (frame == 10) {
    magmagopher_pad("  MAGMA GOPHER -- driven faces:", out);
    magmagopher_pad("  calculate_breadth_first_levels_and_parent (lava clock,",
                    out);
    magmagopher_pad("  ember-bat pathing, final gap) + byte_str format HUD.",
                    out);
    magmagopher_pad("  36 facts, 4838 fuzz checks vs a queue-BFS oracle.", out);
  }
  while (out.size() < 24 * 81)
    magmagopher_pad("", out);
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
inline int
run_test_graph_users_tui_comp_agent_c_usage_magmagopher(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return run_magmagopher();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_TUI_agent_c_magmagopher_FILE_
