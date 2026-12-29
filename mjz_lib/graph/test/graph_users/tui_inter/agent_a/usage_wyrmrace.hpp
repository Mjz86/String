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
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_a_wyrmrace_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_a_wyrmrace_FILE_
#include "../../../../../byte_str/formatting/format.hpp"
#include "../../../../dijkstra_A_start.hpp"
#include "../../../tui_host.hpp"

// LIVE-ARCADE project 3 -- WYRMRACE ( agent_a , the A* goal-seeker face ) :
// the lamplighter is steered by wasd through a cold crypt . three braziers
// stand unlit ; the emberwyrm breaks from its nest and hunts the NEAREST
// unlit brazier -- EVERY player move re-runs the lib A* kernel
// ( calculate_A_start_path ) once per unlit brazier ( the wyrm 's target
// is the argmin over the fresh A* path sizes ) , then the wyrm walks ONE
// hop along its chosen route : the hunt IS a live A* with a MOVING goal .
// raising a fuse-stone ( x ) rewrites the CSR mid-hunt so every field
// re-routes around the new wall -- the raise is even REFUSED when it
// would strand the hunt ( no unlit brazier reachable ) . the overlays
// ( the wyrm 's A* line , the manhattan heat digits , the trail crumbs )
// are pure renders of the recomputed fields . the app state rides the
// std::function 's captures ( cause : the keys ; effect : the frame ) .
namespace mjz::graph_ns::test_ns {
namespace wyrmrace_detail {

using namespace mjz;
using namespace mjz::graph_ns;

inline constexpr uintlen_t wyrmrace_w = 12;
inline constexpr uintlen_t wyrmrace_h = 9;
inline constexpr uintlen_t wyrmrace_n = wyrmrace_w * wyrmrace_h;
inline constexpr uintlen_t wyrmrace_frame_bytes = uintlen_t(7 + 24 * 81);
inline constexpr uintlen_t wyrmrace_braziers = 3;
inline constexpr uintlen_t wyrmrace_stones = 4;
inline constexpr const char *wyrmrace_arena[wyrmrace_h] = {
    "############", "#y.......#B#", "#.##.###.#.#",
    "#.......#..#", "#.#.###.#.##", "#....l..#..#",
    "#.#.###.#.##", "#.....B...B#", "############"};

inline bool wyrmrace_floor(char cell) noexcept { return cell != '#'; }

inline uintlen_t wyrmrace_cell(uintlen_t row, uintlen_t col) noexcept {
  return row * wyrmrace_w + col;
}

// the neighbor order ( down , up , right , left ) is RACE-CANON : the CSR
// row order , the wyrm tie-breaks and the fuzz model all keep it .
inline constexpr int wyrmrace_dirs[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};

inline std::vector<std::vector<uintlen_t>>
wyrmrace_make_rows(const std::array<std::string, wyrmrace_h> &grid) noexcept {
  std::vector<std::vector<uintlen_t>> rows(wyrmrace_n);
  for (uintlen_t row = 0; row < wyrmrace_h; ++row)
    for (uintlen_t col = 0; col < wyrmrace_w; ++col) {
      if (!wyrmrace_floor(grid[row][col]))
        continue;
      const uintlen_t self = wyrmrace_cell(row, col);
      for (auto &dir : wyrmrace_dirs) {
        const int nr = int(row) + dir[0];
        const int nc = int(col) + dir[1];
        if (nr < 0 || nc < 0 || nr >= int(wyrmrace_h) || nc >= int(wyrmrace_w))
          continue;
        if (wyrmrace_floor(grid[uintlen_t(nr)][uintlen_t(nc)]))
          rows[self].push_back(wyrmrace_cell(uintlen_t(nr), uintlen_t(nc)));
      }
    }
  return rows;
}

inline traversal_result_t<>
wyrmrace_make_forest(const std::array<std::string, wyrmrace_h> &grid) noexcept {
  return make_basic_forest(wyrmrace_make_rows(grid));
}

// the manhattan potential h ( node ) -- the A* goal-pull . consistent on
// the unit-weight grid ( |dh| <= 1 per arc ) so the unsigned reweight
// arithmetic in the kernel never wraps .
inline uintlen_t wyrmrace_manhattan(uintlen_t cell, uintlen_t goal) noexcept {
  const uintlen_t r1 = cell / wyrmrace_w;
  const uintlen_t c1 = cell % wyrmrace_w;
  const uintlen_t r2 = goal / wyrmrace_w;
  const uintlen_t c2 = goal % wyrmrace_w;
  return (r1 > r2 ? r1 - r2 : r2 - r1) + (c1 > c2 ? c1 - c2 : c2 - c1);
}

// THE live recompute : one lib A* ride entry->goal over the fresh CSR ,
// weights all 1 , potentials = manhattan-to-goal . answers the edge-index
// path ( empty = unreachable or entry==goal -- the kernel 's face ) .
inline std::vector<uintlen_t> wyrmrace_astar(const traversal_result_t<> &forest,
                                             uintlen_t entry,
                                             uintlen_t goal) noexcept {
  std::vector<uintlen_t> weights(forest.edge_count(), 1);
  std::vector<uintlen_t> pot(forest.node_count(), 0);
  for (uintlen_t node = 0; node < forest.node_count(); ++node)
    pot[node] = wyrmrace_manhattan(node, goal);
  return calculate_A_start_path(entry, goal, forest, weights, pot);
}

inline void wyrmrace_pad(const std::string &line, std::string &out) noexcept {
  const std::string fixed = line.substr(0, 80);
  out += fixed;
  if (fixed.size() < 80)
    out.append(80 - fixed.size(), ' ');
  out += '\n';
}

template <class StrT>
inline std::string wyrmrace_std_str(const StrT &s) noexcept {
  return std::string(s.data(), s.data() + s.length());
}

struct wyrmrace_state_t {
  std::array<std::string, wyrmrace_h> grid{};
  int lamp_r{5}, lamp_c{5};
  int wyrm_r{1}, wyrm_c{1};
  uintlen_t lit{};
  uintlen_t charges{wyrmrace_stones};
  uintlen_t raised{};
  uintlen_t turn{};
  uintlen_t tick{};
  uintlen_t moves{};
  std::array<char, wyrmrace_n> trail{};
  uintlen_t trail_count{1};
  std::array<char, wyrmrace_n> fused{};
  int dig_dr{0}, dig_dc{0};
  char dig_key{'-'};
  bool show_route{};
  bool show_heat{};
  bool show_trail{};
  char outcome{'p'}; // p playing , W all lit , L the wyrm drank
  std::string msg{"the wyrm stirs in its nest -- light the braziers"};
  bool quit{};
};

inline void wyrmrace_load_arena(wyrmrace_state_t &st) noexcept {
  for (uintlen_t row = 0; row < wyrmrace_h; ++row)
    st.grid[row] = wyrmrace_arena[row];
  st.lamp_r = 5;
  st.lamp_c = 5;
  st.wyrm_r = 1;
  st.wyrm_c = 1;
  st.lit = 0;
  st.charges = wyrmrace_stones;
  st.raised = 0;
  st.turn = 0;
  st.moves = 0;
  st.trail.fill(0);
  st.trail_count = 1;
  st.trail[wyrmrace_cell(5, 5)] = 1;
  st.fused.fill(0);
  st.dig_dr = 0;
  st.dig_dc = 0;
  st.dig_key = '-';
  st.show_route = false;
  st.show_heat = false;
  st.show_trail = false;
  st.outcome = 'p';
  st.msg = "the wyrm stirs in its nest -- light the braziers";
  st.quit = false;
}

// the telemetry digest line : the fuzz oracle rebuilds this string from
// its own independent model and the two must match byte-for-byte
inline std::string wyrmrace_digest(const wyrmrace_state_t &st) noexcept {
  std::string out = "[D] l";
  out += std::to_string(unsigned(st.lamp_r));
  out += ',';
  out += std::to_string(unsigned(st.lamp_c));
  out += " y";
  out += std::to_string(unsigned(st.wyrm_r));
  out += ',';
  out += std::to_string(unsigned(st.wyrm_c));
  out += " z";
  out += std::to_string(unsigned(st.charges));
  out += " R";
  out += std::to_string(unsigned(st.raised));
  out += " b";
  out += std::to_string(unsigned(st.lit));
  out += " g";
  out += std::to_string(unsigned(st.turn));
  out += " o";
  out += std::to_string(unsigned(st.show_route ? 1u : 0u));
  out += std::to_string(unsigned(st.show_heat ? 1u : 0u));
  out += std::to_string(unsigned(st.show_trail ? 1u : 0u));
  out += " c";
  out += st.outcome;
  return out;
}

// one lamplighter attempt : mutates the state , answers whether the move
// actually happened ( the wyrm only answers real moves )
inline bool wyrmrace_try_move(wyrmrace_state_t &st, int dr, int dc) noexcept {
  const int nr = st.lamp_r + dr;
  const int nc = st.lamp_c + dc;
  st.dig_dr = dr;
  st.dig_dc = dc;
  st.dig_key = dr == -1 ? 'w' : dr == 1 ? 's' : dc == 1 ? 'd' : 'a';
  if (nr < 0 || nc < 0 || nr >= int(wyrmrace_h) || nc >= int(wyrmrace_w)) {
    st.msg = "the crypt has edges -- blocked";
    return false;
  }
  if (!wyrmrace_floor(st.grid[uintlen_t(nr)][uintlen_t(nc)])) {
    st.msg = "solid stone blocks the way";
    return false;
  }
  if (nr == st.wyrm_r && nc == st.wyrm_c) {
    st.msg = "the wyrm 's coils bar the way";
    return false;
  }
  st.lamp_r = nr;
  st.lamp_c = nc;
  const uintlen_t cell = wyrmrace_cell(uintlen_t(nr), uintlen_t(nc));
  if (!st.trail[cell]) {
    st.trail[cell] = 1;
    ++st.trail_count;
  }
  ++st.moves;
  ++st.turn;
  const char spot = st.grid[uintlen_t(nr)][uintlen_t(nc)];
  if (spot == 'B') {
    st.grid[uintlen_t(nr)][uintlen_t(nc)] = 'O';
    ++st.lit;
    if (st.lit == wyrmrace_braziers) {
      st.outcome = 'W';
      st.msg = "ALL THREE BURN -- the wyrm flees the light !";
    } else {
      st.msg = "a brazier roars -- " + std::to_string(unsigned(st.lit)) +
               " of 3 lit";
    }
  }
  return true;
}

// the wyrm 's target pick over the fresh fields : argmin of the A* path
// sizes to every unlit brazier , ties by the smallest cell id . answers
// the target cell or uintlen_t ( -1 ) when the hunt is stalled .
inline uintlen_t
wyrmrace_pick_target(const std::array<std::string, wyrmrace_h> &grid,
                     uintlen_t wyrm_cell, uintlen_t &path_len) noexcept {
  path_len = ~uintlen_t(0);
  uintlen_t target = ~uintlen_t(0);
  const traversal_result_t<> forest = wyrmrace_make_forest(grid);
  for (uintlen_t row = 0; row < wyrmrace_h; ++row)
    for (uintlen_t col = 0; col < wyrmrace_w; ++col) {
      if (grid[row][col] != 'B')
        continue;
      const uintlen_t cell = wyrmrace_cell(row, col);
      if (cell == wyrm_cell)
        continue;
      const std::vector<uintlen_t> path =
          wyrmrace_astar(forest, wyrm_cell, cell);
      if (path.empty())
        continue; // unreachable -- not a target
      if (path.size() < path_len) {
        path_len = path.size();
        target = cell;
      }
    }
  return target;
}

// the live reply after every real move : a fresh lib A* per unlit
// brazier ( the retarget ) , then ONE hop along the chosen route . the
// wyrm recoils from the lamplighter 's own cell ( it circles , hisses )
// and a fully walled-off hunt stalls .
inline void wyrmrace_advance(wyrmrace_state_t &st) noexcept {
  if (st.outcome != 'p')
    return;
  uintlen_t path_len = 0;
  const uintlen_t wyrm_cell =
      wyrmrace_cell(uintlen_t(st.wyrm_r), uintlen_t(st.wyrm_c));
  const uintlen_t target = wyrmrace_pick_target(st.grid, wyrm_cell, path_len);
  if (target == ~uintlen_t(0)) {
    st.msg = "the wyrm claws at the stone -- the hunt is stalled";
    return;
  }
  const traversal_result_t<> forest = wyrmrace_make_forest(st.grid);
  const std::vector<uintlen_t> path = wyrmrace_astar(forest, wyrm_cell, target);
  if (path.empty()) {
    st.msg = "the wyrm claws at the stone -- the hunt is stalled";
    return;
  }
  const uintlen_t hop = forest.get_edge_to(path[0]);
  if (hop == wyrmrace_cell(uintlen_t(st.lamp_r), uintlen_t(st.lamp_c))) {
    st.msg = "the wyrm circles your lantern , hissing";
    return;
  }
  st.wyrm_r = int(hop / wyrmrace_w);
  st.wyrm_c = int(hop % wyrmrace_w);
  if (hop == target) {
    st.outcome = 'L';
    st.msg = "the emberwyrm drinks the brazier -- the crypt goes cold";
  }
}

inline void wyrmrace_apply_key(wyrmrace_state_t &st, char key) noexcept {
  if (st.quit)
    return;
  if (key == 'q') {
    st.quit = true;
    return;
  }
  int dr = 0;
  int dc = 0;
  if (key == 'w')
    dr = -1;
  if (key == 'a')
    dc = -1;
  if (key == 's')
    dr = 1;
  if (key == 'd')
    dc = 1;
  if (dr != 0 || dc != 0) {
    if (st.outcome == 'p' && wyrmrace_try_move(st, dr, dc))
      wyrmrace_advance(st);
    return;
  }
  switch (key) {
  case 'h':
    st.show_route = !st.show_route;
    st.msg = st.show_route ? "line overlay on -- the wyrm 's fresh A* route"
                           : "line overlay off";
    break;
  case 'v':
    st.show_heat = !st.show_heat;
    st.msg = st.show_heat
                 ? "heat overlay on -- the manhattan goal-pull as digits"
                 : "heat overlay off";
    break;
  case 't':
    st.show_trail = !st.show_trail;
    st.msg = st.show_trail ? "trail overlay on -- every cell you touched"
                           : "trail overlay off";
    break;
  case 'x': {
    if (st.outcome != 'p')
      break;
    if (st.dig_dr == 0 && st.dig_dc == 0) {
      st.msg = "fuse where ? move once to face a hall";
      break;
    }
    if (st.charges == 0) {
      st.msg = "no lamp-oil left -- the stones stay loose";
      break;
    }
    const int nr = st.lamp_r + st.dig_dr;
    const int nc = st.lamp_c + st.dig_dc;
    if (nr < 0 || nc < 0 || nr >= int(wyrmrace_h) || nc >= int(wyrmrace_w)) {
      st.msg = "the crypt has edges -- nothing to fuse";
      break;
    }
    char &tile = st.grid[uintlen_t(nr)][uintlen_t(nc)];
    if (tile != '.') {
      st.msg = tile == 'B' ? "the unlit brazier refuses the stone"
                           : "no bare hall there to fuse";
      break;
    }
    if (nr == st.wyrm_r && nc == st.wyrm_c) {
      st.msg = "the wyrm 's coils refuse the stone";
      break;
    }
    tile = '#';
    uintlen_t probe_len = 0;
    const uintlen_t wyrm_cell =
        wyrmrace_cell(uintlen_t(st.wyrm_r), uintlen_t(st.wyrm_c));
    if (wyrmrace_pick_target(st.grid, wyrm_cell, probe_len) == ~uintlen_t(0)) {
      tile = '.';
      st.msg = "the hunt must keep a line -- the brazier refuses the wall";
      break;
    }
    st.fused[wyrmrace_cell(uintlen_t(nr), uintlen_t(nc))] = 1;
    ++st.raised;
    --st.charges;
    st.msg = "HISS -- a fuse-stone stands , every field re-routes";
    break;
  }
  case 'z': {
    if (st.dig_dr == 0 && st.dig_dc == 0) {
      st.msg = "reclaim which ? move once to face a stone";
      break;
    }
    const int nr = st.lamp_r + st.dig_dr;
    const int nc = st.lamp_c + st.dig_dc;
    if (nr < 0 || nc < 0 || nr >= int(wyrmrace_h) || nc >= int(wyrmrace_w)) {
      st.msg = "the crypt has edges -- nothing to reclaim";
      break;
    }
    char &tile = st.grid[uintlen_t(nr)][uintlen_t(nc)];
    const uintlen_t cell = wyrmrace_cell(uintlen_t(nr), uintlen_t(nc));
    if (tile != '#' || !st.fused[cell]) {
      st.msg = "that stone is the crypt 's own";
      break;
    }
    tile = '.';
    st.fused[cell] = 0;
    --st.raised;
    ++st.charges;
    st.msg = "you reclaim the fuse-stone -- the halls breathe again";
    break;
  }
  case 'r':
    wyrmrace_load_arena(st);
    st.tick = 0; // the pulse restarts with the arena
    st.msg = "the crypt resets -- the wyrm returns to its nest";
    break;
  default:
    break; // unknown keys are ignored ( no state , no flash )
  }
}

inline void wyrmrace_render(const wyrmrace_state_t &st,
                            std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const char pulse[4] = {'|', '/', '-', '\\'};
  std::string title = "WYRMRACE -- outrun the emberwyrm to the braziers ";
  title += pulse[st.tick % 4];
  wyrmrace_pad(std::string(80, ' ').replace((80 - title.size()) / 2,
                                            title.size(), title),
               out);
  wyrmrace_pad("", out);
  wyrmrace_pad(" keys: wasd=run  x=stone  z=reclaim  h=line  v=heat  t=trail"
               "  r=reset  q=quit",
               out);
  const traversal_result_t<> forest = wyrmrace_make_forest(st.grid);
  const uintlen_t wyrm_cell =
      wyrmrace_cell(uintlen_t(st.wyrm_r), uintlen_t(st.wyrm_c));
  uintlen_t path_len = 0;
  uintlen_t target = ~uintlen_t(0);
  if (st.outcome == 'p') {
    target = wyrmrace_pick_target(st.grid, wyrm_cell, path_len);
    if (target != ~uintlen_t(0))
      path_len = wyrmrace_astar(forest, wyrm_cell, target).size();
  }
  const uintlen_t lamp_cell =
      wyrmrace_cell(uintlen_t(st.lamp_r), uintlen_t(st.lamp_c));
  std::vector<uintlen_t> route{};
  if (target != ~uintlen_t(0))
    route = wyrmrace_astar(forest, wyrm_cell, target);
  std::string hud = wyrmrace_std_str(mjz::bstr_ns::format_ns::format(
      mjz::bstr_ns::format_ns::fmt_litteral_ns::operator_fmt<
          version_t{},
          " turn {} braziers {}/3 stones {} wyrm-route {} target {} "
          "line~{} heat~{} trail~{}">(),
      unsigned(st.turn), unsigned(st.lit), unsigned(st.charges),
      unsigned(path_len), unsigned(target == ~uintlen_t(0) ? 9u : target % 10u),
      unsigned(st.show_route ? 1u : 0u), unsigned(st.show_heat ? 1u : 0u),
      unsigned(st.show_trail ? 1u : 0u)));
  wyrmrace_pad(" " + hud, out);
  wyrmrace_pad(std::string(" >> ") + st.msg, out);
  // the board : every floor cell is a node of the live CSR
  for (uintlen_t row = 0; row < wyrmrace_h; ++row) {
    std::string line = "  ";
    for (uintlen_t col = 0; col < wyrmrace_w; ++col) {
      const uintlen_t self = wyrmrace_cell(row, col);
      char cell = st.grid[row][col];
      if (cell == 'y')
        cell = '.';
      if (st.show_trail && st.trail[self] && cell == '.')
        cell = ',';
      if (st.show_heat && target != ~uintlen_t(0) && cell == '.')
        cell = char('0' + wyrmrace_manhattan(self, target) % 10u);
      if (st.show_route) {
        bool on_line = false;
        uintlen_t walker = wyrm_cell;
        if (walker == self && walker != target)
          on_line = true;
        for (uintlen_t edge : route) {
          walker = forest.get_edge_to(edge);
          if (walker == self && walker != target)
            on_line = true;
        }
        if (on_line && (cell == '.' || cell == ','))
          cell = 'o';
      }
      if (self == wyrm_cell && st.outcome != 'L')
        cell = 'y';
      if (self == lamp_cell && st.outcome != 'L')
        cell = 'l';
      if (st.outcome == 'L' && (self == wyrm_cell || self == lamp_cell))
        cell = '@';
      line += cell;
      line += "  ";
    }
    wyrmrace_pad(line, out);
  }
  wyrmrace_pad("", out);
  wyrmrace_pad(" " + wyrmrace_digest(st), out);
  wyrmrace_pad(" legend: l lamplighter  y wyrm  B brazier  O lit  # stone"
               "  o route  , trail",
               out);
  if (st.outcome == 'W') {
    wyrmrace_pad(" +--------------------------------------+", out);
    wyrmrace_pad(" |   ALL THREE BRAZIERS BURN -- VICTORY |", out);
    wyrmrace_pad(" +--------------------------------------+", out);
  }
  if (st.outcome == 'L') {
    wyrmrace_pad(" +--------------------------------------+", out);
    wyrmrace_pad(" |      THE WYRM DRANK THE FLAME        |", out);
    wyrmrace_pad(" +--------------------------------------+", out);
  }
  while (out.size() < wyrmrace_frame_bytes)
    wyrmrace_pad("", out);
  out.resize(wyrmrace_frame_bytes);
}

} // namespace wyrmrace_detail

// the app face : the closure 's captures ARE the state .
inline tui_app_t make_wyrmrace_app() noexcept {
  wyrmrace_detail::wyrmrace_state_t st{};
  wyrmrace_detail::wyrmrace_load_arena(st);
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      wyrmrace_detail::wyrmrace_apply_key(st, key);
    ++st.tick;
    wyrmrace_detail::wyrmrace_render(st, io);
    if (st.quit) {
      // one last disciplined frame : the goodbye face
      const std::string bye_title = "WYRMRACE closed -- the crypt cools";
      const std::string bye_line = std::string(80, ' ').replace(
          (80 - bye_title.size()) / 2, bye_title.size(), bye_title);
      io.replace(uintlen_t(7), 80, bye_line);
      return false;
    }
    return true;
  };
  return app;
}

namespace wyrmrace_detail {

inline bool wyrmrace_audit_frames(const std::string &frames,
                                  uintlen_t expect_count, const char *&why) {
  why = "";
  if (frames.size() % wyrmrace_frame_bytes != 0) {
    why = "frame stream is not a whole number of 1951-byte frames";
    return false;
  }
  const uintlen_t count = frames.size() / wyrmrace_frame_bytes;
  if (count != expect_count) {
    why = "frame count mismatch";
    return false;
  }
  for (uintlen_t frame = 0; frame < count; ++frame) {
    const std::string one = frames.substr(
        uintlen_t(frame) * wyrmrace_frame_bytes, wyrmrace_frame_bytes);
    if (one.compare(0, 7, "\x1b[2J\x1b[H") != 0) {
      why = "a frame misses the clear-screen prefix";
      return false;
    }
    for (uintlen_t pass = 7; pass < one.size(); ++pass) {
      const uintlen_t byte = uintlen_t(static_cast<unsigned char>(one[pass]));
      if (byte == 0x1bu) {
        why = "a stray escape sequence inside a frame";
        return false;
      }
      if (byte < 0x20u && byte != uintlen_t('\n')) {
        why = "a control byte inside a frame";
        return false;
      }
    }
    for (uintlen_t row = 0; row < 24; ++row) {
      if (one[uintlen_t(7) + row * 81 + 80] != '\n') {
        why = "a line is not exactly 80 visible columns";
        return false;
      }
    }
  }
  return true;
}

inline std::string wyrmrace_last_digest(const std::string &frames) {
  if (frames.size() < wyrmrace_frame_bytes)
    return "";
  const std::string last =
      frames.substr(frames.size() - wyrmrace_frame_bytes, wyrmrace_frame_bytes);
  const uintlen_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  const uintlen_t end = last.find('\n', hit);
  std::string out = last.substr(hit, end - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back(); // the 80-column pad is not part of the digest
  return out;
}

inline uint64_t wyrmrace_next(uint64_t &state) noexcept {
  constexpr uint64_t mul = 6364136223846793005ULL;
  constexpr uint64_t add = 1442695040888963407ULL;
  state = state * mul + add;
  uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  z = z ^ (z >> 31);
  return z;
}

// ---------------------------------------------------------------------
// the independent replay model ( the fuzz oracle ) : hand-rolled , no
// shared code with the app 's transition path , same rules -- a plain
// queue BFS answers distances , and the wyrm 's exact step is mirrored
// by a hand-written copy of the kernel 's documented discipline ( the
// edge-keyed lazy-deletion binary heap with push_heap / pop_heap and
// the drop / select / stale rules ) so the replay is bit-faithful .
struct wyrmrace_model_t {
  std::array<std::string, wyrmrace_h> grid{};
  int lr{5}, lc{5}, yr{1}, yc{1};
  uintlen_t lit{}, charges{wyrmrace_stones}, raised{}, turn{}, moves{};
  uintlen_t trail_count{1};
  std::array<char, wyrmrace_n> seen{};
  std::array<char, wyrmrace_n> fused{};
  int ddr{0}, ddc{0};
  char dkey{'-'};
  bool route{}, heat{}, trail{};
  char outcome{'p'};

  void load() {
    for (uintlen_t row = 0; row < wyrmrace_h; ++row)
      grid[row] = wyrmrace_arena[row];
    lr = 5;
    lc = 5;
    yr = 1;
    yc = 1;
    lit = 0;
    charges = wyrmrace_stones;
    raised = turn = moves = 0;
    seen.fill(0);
    seen[wyrmrace_cell(5, 5)] = 1;
    trail_count = 1;
    fused.fill(0);
    ddr = ddc = 0;
    dkey = '-';
    route = heat = trail = false;
    outcome = 'p';
  }
  static bool open(const std::array<std::string, wyrmrace_h> &g, uintlen_t r,
                   uintlen_t c) {
    return r < wyrmrace_h && c < wyrmrace_w && g[r][c] != '#';
  }
  // the adjacency rows in the canon order ( down , up , right , left )
  static std::vector<std::vector<uintlen_t>>
  rows_of(const std::array<std::string, wyrmrace_h> &g) {
    std::vector<std::vector<uintlen_t>> rows(wyrmrace_n);
    for (uintlen_t r = 0; r < wyrmrace_h; ++r)
      for (uintlen_t c = 0; c < wyrmrace_w; ++c) {
        if (!open(g, r, c))
          continue;
        const uintlen_t self = wyrmrace_cell(r, c);
        for (auto &dir : wyrmrace_dirs) {
          const uintlen_t nr = uintlen_t(int(r) + dir[0]);
          const uintlen_t nc = uintlen_t(int(c) + dir[1]);
          if (open(g, nr, nc))
            rows[self].push_back(wyrmrace_cell(nr, nc));
        }
      }
    return rows;
  }
  static uintlen_t mh(uintlen_t cell, uintlen_t goal) {
    return wyrmrace_manhattan(cell, goal);
  }
  // the hand-rolled mirror of the lib kernel 's documented discipline :
  // node/edge distance words , edge-index heap ordered by +dist , the
  // drop ( <= ) / select ( < ) rules , the stale-pop loop , the early
  // exit on the goal 's settle . answers the edge list entry -> goal .
  static std::vector<uintlen_t>
  a_star(const std::vector<std::vector<uintlen_t>> &rows, uintlen_t entry,
         uintlen_t goal) {
    if (entry == goal)
      return {};
    const uintlen_t n = wyrmrace_n;
    uintlen_t esz = 0;
    for (auto &row : rows)
      esz += uintlen_t(row.size());
    std::vector<uintlen_t> edge_to;
    edge_to.reserve(esz);
    std::vector<uintlen_t> row_begin(n + 1, 0);
    for (uintlen_t node = 0; node < n; ++node) {
      row_begin[node] = uintlen_t(edge_to.size());
      for (uintlen_t toe : rows[node])
        edge_to.push_back(toe);
    }
    row_begin[n] = uintlen_t(edge_to.size());
    const uintlen_t inf = ~uintlen_t(0);
    std::vector<uintlen_t> node_dist(n, inf);
    std::vector<uintlen_t> edge_dist(esz, 0);
    std::vector<uintlen_t> parent_edge(n, 0);
    std::vector<uintlen_t> parent_from(n, 0);
    std::vector<uintlen_t> heap;
    heap.reserve(esz);
    const auto comp = [&edge_dist](uintlen_t lhs, uintlen_t rhs) noexcept {
      return edge_dist[lhs] > edge_dist[rhs];
    };
    node_dist[entry] = 0;
    uintlen_t node = entry;
    bool hit = false;
    bool stuck = false;
    for (;;) {
      if (node == goal) {
        hit = true;
        break;
      }
      for (uintlen_t slot = row_begin[node]; slot < row_begin[node + 1];
           ++slot) {
        const uintlen_t to = edge_to[slot];
        const uintlen_t w = uintlen_t(1) + mh(to, goal) - mh(node, goal);
        const uintlen_t cand = w + node_dist[node];
        edge_dist[slot] = cand;
        if (node_dist[to] <= cand)
          continue; // the drop rule
        parent_edge[to] = slot;
        parent_from[to] = node;
        node_dist[to] = cand;
        heap.push_back(slot);
        std::push_heap(heap.begin(), heap.end(), comp);
      }
      if (heap.empty()) {
        stuck = true;
        break;
      }
      bool stale = false;
      do {
        std::pop_heap(heap.begin(), heap.end(), comp);
        const uintlen_t e = heap.back();
        heap.pop_back();
        node = edge_to[e];
        stale = edge_dist[e] != node_dist[node];
      } while (stale && !heap.empty());
      if (stale) {
        stuck = true;
        break;
      }
    }
    if (!hit || stuck)
      return {};
    std::vector<uintlen_t> path;
    uintlen_t walker = goal;
    while (walker != entry) {
      path.push_back(parent_edge[walker]);
      walker = parent_from[walker];
    }
    std::reverse(path.begin(), path.end());
    return path;
  }
  uintlen_t pick_target(const std::vector<std::vector<uintlen_t>> &rows,
                        uintlen_t wyrm_cell) const {
    uintlen_t best = ~uintlen_t(0);
    uintlen_t target = ~uintlen_t(0);
    for (uintlen_t r = 0; r < wyrmrace_h; ++r)
      for (uintlen_t c = 0; c < wyrmrace_w; ++c) {
        if (grid[r][c] != 'B')
          continue;
        const uintlen_t cell = wyrmrace_cell(r, c);
        if (cell == wyrm_cell)
          continue;
        const std::vector<uintlen_t> path = a_star(rows, wyrm_cell, cell);
        if (path.empty())
          continue;
        if (path.size() < best) {
          best = path.size();
          target = cell;
        }
      }
    return target;
  }
  // the first hop 's head from the mirrored row-major edge index
  static uintlen_t first_hop(const std::vector<std::vector<uintlen_t>> &rows,
                             uintlen_t edge_index) {
    uintlen_t slot = 0;
    for (uintlen_t node = 0; node < wyrmrace_n; ++node) {
      for (uintlen_t toe : rows[node]) {
        if (slot == edge_index)
          return toe;
        ++slot;
      }
    }
    return ~uintlen_t(0);
  }
  void reply() {
    if (outcome != 'p')
      return;
    const std::vector<std::vector<uintlen_t>> rows = rows_of(grid);
    const uintlen_t wyrm_cell = wyrmrace_cell(uintlen_t(yr), uintlen_t(yc));
    const uintlen_t target = pick_target(rows, wyrm_cell);
    if (target == ~uintlen_t(0))
      return; // the stall
    const std::vector<uintlen_t> path = a_star(rows, wyrm_cell, target);
    if (path.empty())
      return;
    const uintlen_t hop = first_hop(rows, path[0]);
    if (hop == wyrmrace_cell(uintlen_t(lr), uintlen_t(lc)))
      return; // the recoil from the lantern
    yr = int(hop / wyrmrace_w);
    yc = int(hop % wyrmrace_w);
    if (hop == target)
      outcome = 'L';
  }
  void key(char k) {
    if (k == 'h') {
      route = !route;
      return;
    }
    if (k == 'v') {
      heat = !heat;
      return;
    }
    if (k == 't') {
      trail = !trail;
      return;
    }
    if (k == 'r') {
      load();
      return;
    }
    if (outcome == 'p') {
      int dr = 0;
      int dc = 0;
      if (k == 'w')
        dr = -1;
      if (k == 'a')
        dc = -1;
      if (k == 's')
        dr = 1;
      if (k == 'd')
        dc = 1;
      if (dr != 0 || dc != 0) {
        ddr = dr;
        ddc = dc;
        dkey = k;
        const int nr = lr + dr;
        const int nc = lc + dc;
        if (nr < 0 || nc < 0 || nr >= int(wyrmrace_h) || nc >= int(wyrmrace_w))
          return;
        if (grid[uintlen_t(nr)][uintlen_t(nc)] == '#')
          return;
        if (nr == yr && nc == yc)
          return; // the coils
        lr = nr;
        lc = nc;
        const uintlen_t cell = wyrmrace_cell(uintlen_t(nr), uintlen_t(nc));
        if (!seen[cell]) {
          seen[cell] = 1;
          ++trail_count;
        }
        ++turn;
        if (grid[uintlen_t(nr)][uintlen_t(nc)] == 'B') {
          grid[uintlen_t(nr)][uintlen_t(nc)] = 'O';
          ++lit;
          if (lit == wyrmrace_braziers)
            outcome = 'W';
        }
        reply();
        return;
      }
    }
    if (k == 'x') {
      if (outcome != 'p')
        return;
      if (ddr == 0 && ddc == 0)
        return;
      if (charges == 0)
        return;
      const int nr = lr + ddr;
      const int nc = lc + ddc;
      if (nr < 0 || nc < 0 || nr >= int(wyrmrace_h) || nc >= int(wyrmrace_w))
        return;
      char &tile = grid[uintlen_t(nr)][uintlen_t(nc)];
      if (tile != '.')
        return;
      if (nr == yr && nc == yc)
        return;
      tile = '#';
      const std::vector<std::vector<uintlen_t>> rows = rows_of(grid);
      if (pick_target(rows, wyrmrace_cell(uintlen_t(yr), uintlen_t(yc))) ==
          ~uintlen_t(0)) {
        tile = '.'; // the brazier refuses a stranding wall
        return;
      }
      fused[wyrmrace_cell(uintlen_t(nr), uintlen_t(nc))] = 1;
      ++raised;
      --charges;
      return;
    }
    if (k == 'z') {
      if (ddr == 0 && ddc == 0)
        return;
      const int nr = lr + ddr;
      const int nc = lc + ddc;
      if (nr < 0 || nc < 0 || nr >= int(wyrmrace_h) || nc >= int(wyrmrace_w))
        return;
      char &tile = grid[uintlen_t(nr)][uintlen_t(nc)];
      const uintlen_t cell = wyrmrace_cell(uintlen_t(nr), uintlen_t(nc));
      if (tile != '#' || !fused[cell])
        return;
      tile = '.';
      fused[cell] = 0;
      --raised;
      ++charges;
    }
  }
  std::string digest() const {
    std::string out = "[D] l";
    out += std::to_string(unsigned(lr));
    out += ',';
    out += std::to_string(unsigned(lc));
    out += " y";
    out += std::to_string(unsigned(yr));
    out += ',';
    out += std::to_string(unsigned(yc));
    out += " z";
    out += std::to_string(unsigned(charges));
    out += " R";
    out += std::to_string(unsigned(raised));
    out += " b";
    out += std::to_string(unsigned(lit));
    out += " g";
    out += std::to_string(unsigned(turn));
    out += " o";
    out += std::to_string(unsigned(route ? 1u : 0u));
    out += std::to_string(unsigned(heat ? 1u : 0u));
    out += std::to_string(unsigned(trail ? 1u : 0u));
    out += " c";
    out += outcome;
    return out;
  }
};

} // namespace wyrmrace_detail

// >= 1000 deterministic seeded checks : the lib A* kernel vs a plain
// queue-BFS oracle on random crypts ( optimality , chain validity ,
// the unreachable and entry==goal faces ) , plus random key scripts
// replayed through the real app and the independent model .
inline int run_wyrmrace_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  using namespace wyrmrace_detail;
  uint64_t state = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks = 0;
  uintlen_t fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 1000;
  // arm A : the kernel vs the queue-BFS oracle on random crypts
  for (uintlen_t round = 0; round < rounds; ++round) {
    constexpr uintlen_t fw = 8, fh = 6;
    std::array<std::string, fh> grid{};
    for (uintlen_t row = 0; row < fh; ++row)
      for (uintlen_t col = 0; col < fw; ++col)
        grid[row] += char((wyrmrace_next(state) % 5 == 0) ? '#' : '.');
    grid[0][0] = '#';
    grid[0][fw - 1] = '#';
    grid[fh - 1][0] = '#';
    grid[fh - 1][fw - 1] = '#';
    std::vector<std::vector<uintlen_t>> rows(fw * fh);
    for (uintlen_t row = 0; row < fh; ++row)
      for (uintlen_t col = 0; col < fw; ++col) {
        if (grid[row][col] == '#')
          continue;
        const uintlen_t self = row * fw + col;
        for (auto &dir : wyrmrace_dirs) {
          const int nr = int(row) + dir[0];
          const int nc = int(col) + dir[1];
          if (nr < 0 || nc < 0 || nr >= int(fh) || nc >= int(fw))
            continue;
          if (grid[uintlen_t(nr)][uintlen_t(nc)] != '#')
            rows[self].push_back(uintlen_t(nr) * fw + uintlen_t(nc));
        }
      }
    const traversal_result_t<> forest = make_basic_forest(rows);
    const uintlen_t n = fw * fh;
    uintlen_t entry = uintlen_t(wyrmrace_next(state) % n);
    uintlen_t goal = uintlen_t(wyrmrace_next(state) % n);
    if (grid[entry / fw][entry % fw] == '#' ||
        grid[goal / fw][goal % fw] == '#') {
      ++checks; // the rock seats : an entry/goal on rock is a free check
      continue;
    }
    // the oracle : a plain queue BFS from entry
    std::vector<uintlen_t> dist(n, ~uintlen_t(0));
    std::vector<uintlen_t> queue{entry};
    dist[entry] = 0;
    for (uintlen_t head = 0; head < queue.size(); ++head) {
      const uintlen_t cur = queue[head];
      for (uintlen_t toe : rows[cur])
        if (dist[toe] == ~uintlen_t(0)) {
          dist[toe] = dist[cur] + 1;
          queue.push_back(toe);
        }
    }
    // the kernel : potentials = the 8-wide-grid manhattan pull
    std::vector<uintlen_t> weights(forest.edge_count(), 1);
    std::vector<uintlen_t> pot(n, 0);
    for (uintlen_t node = 0; node < n; ++node) {
      const uintlen_t r1 = node / fw;
      const uintlen_t c1 = node % fw;
      const uintlen_t r2 = goal / fw;
      const uintlen_t c2 = goal % fw;
      pot[node] = (r1 > r2 ? r1 - r2 : r2 - r1) + (c1 > c2 ? c1 - c2 : c2 - c1);
    }
    const std::vector<uintlen_t> path =
        calculate_A_start_path(entry, goal, forest, weights, pot);
    ++checks;
    if (entry == goal) {
      fails += !path.empty(); // the entry==goal face answers {}
      continue;
    }
    if (dist[goal] == ~uintlen_t(0)) {
      fails += !path.empty(); // the unreachable face answers {}
      continue;
    }
    fails += path.size() != dist[goal]; // A* hops == BFS hops ( w = 1 )
    // the chain validity : edge-to-edge walking entry -> goal
    bool chain_ok = !path.empty();
    uintlen_t walker = entry;
    for (uintlen_t edge : path) {
      const auto ft = forest.get_edge_from_to(edge);
      chain_ok = chain_ok && ft.first == walker;
      walker = ft.second;
    }
    chain_ok = chain_ok && walker == goal;
    ++checks;
    fails += !chain_ok;
  }
  // arm B : random key scripts through the real app vs the model
  const std::string key_bag = "wasdwasdxzhvtvtxzr";
  for (uintlen_t round = 0; round < rounds; ++round) {
    wyrmrace_model_t model;
    model.load();
    std::string script;
    const uintlen_t len = uintlen_t(6 + wyrmrace_next(state) % 25);
    for (uintlen_t idx = 0; idx < len; ++idx)
      script += key_bag[uintlen_t(wyrmrace_next(state) % key_bag.size())];
    tui_app_t app = make_wyrmrace_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 3, frames);
    for (char k : script)
      model.key(k);
    ++checks;
    if (wyrmrace_last_digest(frames) != model.digest())
      ++fails;
    const char *why = "";
    ++checks;
    if (!wyrmrace_audit_frames(frames, uintlen_t(script.size() + 3), why))
      ++fails;
  }
  std::printf("wyrmrace self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(fails);
}

// 20+ hand-pinned deterministic facts : the A* fields , the retarget ,
// and the input-driven transitions ( scripts drive frames ) .
inline bool run_wyrmrace_facts() noexcept {
  using namespace wyrmrace_detail;
  int total = 0;
  int failed = 0;
  auto fact = [&](bool ok, const char *desc) {
    ++total;
    failed += !ok;
    std::printf("wyrmrace: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  };

  std::array<std::string, wyrmrace_h> grid{};
  for (uintlen_t row = 0; row < wyrmrace_h; ++row)
    grid[row] = wyrmrace_arena[row];
  bool rows_ok = true;
  for (uintlen_t row = 0; row < wyrmrace_h; ++row)
    rows_ok = rows_ok && grid[row].size() == wyrmrace_w;
  fact(rows_ok, "the arena rows are all 12 columns ( the 12x9 crypt )");
  const traversal_result_t<> forest = wyrmrace_make_forest(grid);
  fact(forest.is_graph(), "the crypt CSR is a graph (108 cells)");
  fact(forest.node_count() == wyrmrace_n,
       "node count is 108 (9x12 grid , rock rides as isolated nodes)");
  uintlen_t floors = 0;
  for (uintlen_t row = 0; row < wyrmrace_h; ++row)
    for (uintlen_t col = 0; col < wyrmrace_w; ++col)
      floors += wyrmrace_floor(grid[row][col]);
  const uintlen_t edges = forest.edge_count();
  fact(floors == 49 && edges == 106,
       "49 floor cells , 53 shared halls , 106 mirrored arcs");
  const uintlen_t brazier_cells[wyrmrace_braziers] = {
      wyrmrace_cell(1, 10), wyrmrace_cell(7, 6), wyrmrace_cell(7, 10)};
  const uintlen_t wyrm_home = wyrmrace_cell(1, 1);
  const uintlen_t lamp_home = wyrmrace_cell(5, 5);
  // the A* hops vs the maze 's known lanes ( all equal to the BFS
  // distance : weights 1 + the consistent manhattan pull )
  const std::vector<uintlen_t> w_to_b0 =
      wyrmrace_astar(forest, wyrm_home, brazier_cells[0]);
  const std::vector<uintlen_t> w_to_b1 =
      wyrmrace_astar(forest, wyrm_home, brazier_cells[1]);
  const std::vector<uintlen_t> w_to_b2 =
      wyrmrace_astar(forest, wyrm_home, brazier_cells[2]);
  fact(w_to_b0.size() == 21, "the wyrm 's nest-to-brazier-0 A* route is 21 "
                             "hops ( the long east run )");
  fact(w_to_b1.size() == 11,
       "the wyrm 's nest-to-brazier-1 A* route is 11 hops ( its first "
       "target : the nearest unlit )");
  fact(w_to_b2.size() == 15,
       "the wyrm 's nest-to-brazier-2 A* route is 15 hops");
  const std::vector<uintlen_t> l_to_b1 =
      wyrmrace_astar(forest, lamp_home, brazier_cells[1]);
  const std::vector<uintlen_t> l_to_b2 =
      wyrmrace_astar(forest, lamp_home, brazier_cells[2]);
  const std::vector<uintlen_t> l_to_b0 =
      wyrmrace_astar(forest, lamp_home, brazier_cells[0]);
  fact(l_to_b1.size() == 5, "the lamplighter opens 5 hops from brazier 1");
  fact(l_to_b2.size() == 7, "the lamplighter opens 7 hops from brazier 2");
  fact(l_to_b0.size() == 13,
       "the lamplighter opens 13 hops from brazier 0 ( the far duel )");
  {
    // the chain validity of the wyrm 's opening route : every edge
    // follows the previous one , entry to goal -- the pure A* contract
    bool chain_ok = true;
    uintlen_t walker = wyrm_home;
    for (uintlen_t edge : w_to_b1) {
      const auto ft = forest.get_edge_from_to(edge);
      chain_ok = chain_ok && ft.first == walker;
      walker = ft.second;
    }
    fact(chain_ok && walker == brazier_cells[1],
         "the wyrm 's route is an edge-chained walk nest -> brazier 1");
    const uintlen_t first_hop = forest.get_edge_to(w_to_b1[0]);
    bool hop_ok = false;
    for (uintlen_t toe : forest.get_row_of(wyrm_home))
      hop_ok = hop_ok || toe == first_hop;
    fact(hop_ok, "the route 's first hop is a real neighbor of the nest");
  }
  {
    // the degenerate faces : entry==goal and the unreachable seat
    std::vector<uintlen_t> weights(forest.edge_count(), 1);
    std::vector<uintlen_t> pot(forest.node_count(), 0);
    const std::vector<uintlen_t> same =
        wyrmrace_astar(forest, wyrm_home, wyrm_home);
    fact(same.empty(), "entry==goal answers the empty path ( the face )");
    // wall BOTH nest doors with probe stones : unreachable
    std::array<std::string, wyrmrace_h> sealed = grid;
    sealed[1][2] = '#';
    sealed[2][1] = '#';
    const traversal_result_t<> sealed_forest = wyrmrace_make_forest(sealed);
    const std::vector<uintlen_t> cut =
        wyrmrace_astar(sealed_forest, wyrm_home, brazier_cells[1]);
    fact(cut.empty(), "stones across both nest doors answer the empty path "
                      "( unreachable )");
  }
  {
    // the retarget : the wyrm always walks at the nearest unlit brazier
    // -- lighting brazier 1 flips its target mid-hunt
    wyrmrace_state_t st;
    wyrmrace_load_arena(st);
    uintlen_t path_len = 0;
    const uintlen_t wyrm_cell = wyrmrace_cell(1, 1);
    fact(wyrmrace_pick_target(st.grid, wyrm_cell, path_len) == brazier_cells[1],
         "the opening target is brazier 1 ( the argmin of the A* sizes )");
    st.grid[7][6] = 'O'; // brazier 1 lit by hand
    const uintlen_t retarget =
        wyrmrace_pick_target(st.grid, wyrm_cell, path_len);
    fact(retarget == brazier_cells[2],
         "lighting brazier 1 retargets the wyrm at brazier 2");
    fact(path_len == 15, "the retargeted route is 15 hops ( fresh A* )");
    st.grid[7][10] = 'O';
    const uintlen_t retarget2 =
        wyrmrace_pick_target(st.grid, wyrm_cell, path_len);
    fact(retarget2 == brazier_cells[0],
         "lighting brazier 2 retargets the wyrm at brazier 0");
    st.grid[1][10] = 'O';
    fact(wyrmrace_pick_target(st.grid, wyrm_cell, path_len) == ~uintlen_t(0),
         "all three lit : no target , the hunt is over");
  }
  {
    // a scripted chase : one key , one fresh retarget + one hop
    tui_app_t app = make_wyrmrace_app();
    std::string frames;
    tui_host_t::run_scripted(app, "d", 0, frames);
    fact(wyrmrace_last_digest(frames) == "[D] l5,6 y2,1 z4 R0 b0 g1 o000 cp",
         "a single 'd' : the lamplighter steps east , the wyrm replies "
         "south");
  }
  {
    tui_app_t app = make_wyrmrace_app();
    std::string frames;
    tui_host_t::run_scripted(app, "w", 0, frames);
    fact(wyrmrace_last_digest(frames) == "[D] l5,5 y1,1 z4 R0 b0 g0 o000 cp",
         "a blocked 'w' : position held , turn held ( a free stall )");
  }
  {
    tui_app_t app = make_wyrmrace_app();
    std::string frames;
    tui_host_t::run_scripted(app, "ddssaddddawwwwdww", 3, frames);
    const std::string got = wyrmrace_last_digest(frames);
    fact(got == "[D] l1,10 y5,9 z4 R0 b3 g17 o000 cW",
         "the 17-key duel script : all three braziers lit at turn 17");
    bool banner = false;
    for (uintlen_t frame = 0; frame + wyrmrace_frame_bytes <= frames.size();
         frame += wyrmrace_frame_bytes)
      banner = banner || frames.find("ALL THREE BRAZIERS BURN", frame + 7) <
                             frame + wyrmrace_frame_bytes;
    fact(banner, "the win frames carry the ALL THREE BRAZIERS BURN banner");
  }
  {
    // the losing lane : dawdle east-west and the wyrm drinks brazier 1
    tui_app_t app = make_wyrmrace_app();
    std::string frames;
    tui_host_t::run_scripted(app, "adadadadadadadadadad", 3, frames);
    const std::string got = wyrmrace_last_digest(frames);
    fact(got == "[D] l5,4 y7,6 z4 R0 b0 g11 o000 cL",
         "the 20-key blunder script : the wyrm drinks brazier 1 at turn 11");
  }
  {
    // the fuse-stones : raise , reclaim , and the stranding refusal
    wyrmrace_state_t st;
    wyrmrace_load_arena(st);
    wyrmrace_apply_key(st, 'd');
    wyrmrace_apply_key(st, 'x');
    fact(st.grid[5][7] == '#' && st.charges == 3 && st.raised == 1,
         "'d' then 'x' fuses the facing east hall at (5,7) ( one stone "
         "spent )");
    const traversal_result_t<> fused_forest = wyrmrace_make_forest(st.grid);
    fact(fused_forest.edge_count() == edges - 6,
         "the fuse at the 3-door hall removes three halls (6 arcs gone)");
    wyrmrace_apply_key(st, 'z');
    fact(st.grid[5][7] == '.' && st.charges == 4 && st.raised == 0,
         "facing the same hall , 'z' reclaims the stone ( the charge "
         "refunds )");
    wyrmrace_state_t fresh;
    wyrmrace_load_arena(fresh);
    wyrmrace_apply_key(fresh, 'w');
    wyrmrace_apply_key(fresh, 'x');
    fact(fresh.grid[4][5] == '#' && fresh.charges == 4 &&
             fresh.msg == "no bare hall there to fuse",
         "'w' then 'x' faces solid rock : the raise refuses ( charge kept )");
    wyrmrace_apply_key(fresh, 'z');
    fact(fresh.charges == 4 && fresh.msg == "that stone is the crypt 's own",
         "'z' against the crypt 's own rock refuses ( no refund )");
    wyrmrace_state_t cold;
    wyrmrace_load_arena(cold);
    wyrmrace_apply_key(cold, 'x');
    fact(cold.msg == "fuse where ? move once to face a hall",
         "'x' with no facing yet flashes 'fuse where ?'");
  }
  {
    // the stranding refusal : a wall that would cut EVERY unlit brazier
    // from the wyrm is refused by the brazier itself . seal the nest 's
    // north door by hand , then try to fuse its last hall .
    wyrmrace_state_t strand;
    wyrmrace_load_arena(strand);
    strand.grid[2][1] = '#'; // the south door closed by hand
    strand.lamp_r = 1;
    strand.lamp_c = 1;
    strand.dig_dr = 0;
    strand.dig_dc = 1;
    strand.dig_key = 'd';
    strand.charges = 1;
    wyrmrace_apply_key(strand, 'x');
    fact(strand.grid[1][2] == '.' && strand.charges == 1,
         "a stone that would seal the nest is refused ( the hunt must "
         "keep a line )");
    // the same raise with the door open : the stone spends normally
    wyrmrace_state_t open_hall;
    wyrmrace_load_arena(open_hall);
    open_hall.lamp_r = 1;
    open_hall.lamp_c = 1;
    open_hall.dig_dr = 0;
    open_hall.dig_dc = 1;
    open_hall.dig_key = 'd';
    open_hall.charges = 1;
    wyrmrace_apply_key(open_hall, 'x');
    fact(open_hall.grid[1][2] == '#' && open_hall.charges == 0,
         "with the south door open the same raise spends its stone");
  }
  {
    // the overlays : h / v / t and the double-toggle
    tui_app_t app = make_wyrmrace_app();
    std::string frames;
    tui_host_t::run_scripted(app, "h", 0, frames);
    fact(wyrmrace_last_digest(frames) == "[D] l5,5 y1,1 z4 R0 b0 g0 o100 cp",
         "a single 'h' lights the route overlay ( digest o100 )");
    tui_app_t app2 = make_wyrmrace_app();
    std::string frames2;
    tui_host_t::run_scripted(app2, "hh", 0, frames2);
    fact(wyrmrace_last_digest(frames2) == "[D] l5,5 y1,1 z4 R0 b0 g0 o000 cp",
         "'h' twice toggles the route overlay back off");
    tui_app_t app3 = make_wyrmrace_app();
    std::string frames3;
    tui_host_t::run_scripted(app3, "v", 0, frames3);
    fact(wyrmrace_last_digest(frames3) == "[D] l5,5 y1,1 z4 R0 b0 g0 o010 cp",
         "a single 'v' lights the heat overlay ( digest o010 )");
    tui_app_t app4 = make_wyrmrace_app();
    std::string frames4;
    tui_host_t::run_scripted(app4, "t", 0, frames4);
    fact(wyrmrace_last_digest(frames4) == "[D] l5,5 y1,1 z4 R0 b0 g0 o001 cp",
         "a single 't' lights the trail overlay ( digest o001 )");
  }
  {
    // determinism : the same script renders byte-identical frames
    tui_app_t app_a = make_wyrmrace_app();
    tui_app_t app_b = make_wyrmrace_app();
    std::string frames_a, frames_b;
    tui_host_t::run_scripted(app_a, "dwdwhvt", 4, frames_a);
    tui_host_t::run_scripted(app_b, "dwdwhvt", 4, frames_b);
    fact(frames_a == frames_b,
         "the same script twice renders byte-identical frame streams");
    const char *why = "";
    fact(wyrmrace_audit_frames(frames_a, 11, why),
         "the 11-frame stream audits clean (24x80 , CSI-clean , prefix)");
  }
  {
    // three DIFFERENT scripts render DIFFERENT frames
    tui_app_t app_a = make_wyrmrace_app();
    tui_app_t app_b = make_wyrmrace_app();
    tui_app_t app_c = make_wyrmrace_app();
    std::string fa, fb, fc;
    tui_host_t::run_scripted(app_a, "d", 2, fa);
    tui_host_t::run_scripted(app_b, "a", 2, fb);
    tui_host_t::run_scripted(app_c, "w", 2, fc);
    fact(fa != fb && fb != fc && fa != fc,
         "scripts d / a / w render three different frame streams");
    tui_app_t app_d = make_wyrmrace_app();
    tui_app_t app_e = make_wyrmrace_app();
    std::string fd, fe;
    tui_host_t::run_scripted(app_d, "h", 2, fd);
    tui_host_t::run_scripted(app_e, "v", 2, fe);
    fact(fd != fe, "script h vs script v differ ( the overlays diverge )");
    tui_app_t app_f = make_wyrmrace_app();
    tui_app_t app_g = make_wyrmrace_app();
    std::string ff, fg;
    tui_host_t::run_scripted(app_f, "dxd", 2, ff);
    tui_host_t::run_scripted(app_g, "dzd", 2, fg);
    fact(ff != fg, "script dxd vs dzd differ ( the stone facing diverges )");
  }
  {
    // the idle frames : empty input still renders a settled frame
    tui_app_t app = make_wyrmrace_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app, "", 5, frames);
    fact(steps == 5 && frames.size() == 5 * wyrmrace_frame_bytes,
         "an empty script with settle 5 renders 5 idle frames");
    const std::string first = frames.substr(0, wyrmrace_frame_bytes);
    fact(first != frames.substr(3 * wyrmrace_frame_bytes),
         "idle frames animate (the pulse char turns) but the digest holds");
    fact(wyrmrace_last_digest(frames) == "[D] l5,5 y1,1 z4 R0 b0 g0 o000 cp",
         "5 idle ticks leave the state untouched");
  }
  {
    // the reset key restores the opening digest
    tui_app_t app = make_wyrmrace_app();
    std::string frames;
    tui_host_t::run_scripted(app, "wdd", 0, frames);
    std::string frames2;
    tui_host_t::run_scripted(app, "r", 0, frames2);
    fact(wyrmrace_last_digest(frames2) == "[D] l5,5 y1,1 z4 R0 b0 g0 o000 cp",
         "'r' after three moves restores the opening digest");
  }
  {
    // the end-to-end piped face : the capture ends in the goodbye frame
    // ( a fresh host per ride : the host 's stop flags stay set after a
    // shutdown , so a second ride on the same host would idle both
    // threads -- one host , one piped drive )
    tui_host_t host_a;
    tui_app_t app = make_wyrmrace_app();
    std::string capture;
    host_a.run_piped(app, "dq", 2, capture);
    tui_host_t host_b;
    tui_app_t app2 = make_wyrmrace_app();
    std::string capture2;
    host_b.run_piped(app2, "hhq", 2, capture2);
    const bool whole_frames = capture.size() >= wyrmrace_frame_bytes &&
                              capture2.size() >= wyrmrace_frame_bytes;
    fact(whole_frames,
         "run_piped captures whole frames end-to-end (both queues live)");
    const std::string tail1 =
        whole_frames ? capture.substr(capture.size() - wyrmrace_frame_bytes)
                     : std::string();
    const std::string tail2 =
        whole_frames ? capture2.substr(capture2.size() - wyrmrace_frame_bytes)
                     : std::string();
    fact(whole_frames && tail1.compare(0, 7, "\x1b[2J\x1b[H") == 0 &&
             tail1.find("WYRMRACE closed") != std::string::npos,
         "the piped capture ends in the whole WYRMRACE goodbye frame");
    fact(whole_frames && tail1.compare(0, 87, tail2, 0, 87) == 0,
         "both piped scripts end on the same goodbye title line "
         "(clear + 80 cols , byte one )");
  }
  {
    tui_app_t app = make_wyrmrace_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app, "dq", 0, frames);
    fact(steps == 1,
         "'q' quits on the first step (the goodbye frame is the last)");
  }
  std::printf("wyrmrace: %d facts, %d failed\n", total, failed);
  return failed == 0;
}

} // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_tui_inter_agent_a_usage_wyrmrace(int argc,
                                                                 char **argv) {
  (void)argc;
  (void)argv;
  // ( 0 , 0 ) = the entry 's own defaults ( the rounds count + the golden seed
  // ) .
  return run_wyrmrace_selffuzz(0, 0);
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_a_wyrmrace_FILE_
