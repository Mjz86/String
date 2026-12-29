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
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_a_lavachase_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_a_lavachase_FILE_
#include "../../../../../byte_str/formatting/format.hpp"
#include "../../../../search_breadth_first.hpp"
#include "../../../tui_host.hpp"

// LIVE-ARCADE project 1 -- LAVACHASE ( agent_a , the pursuit face ) :
// the mole is steered by wasd through a volcanic burrow . EVERY player
// move re-runs the lib BFS twice -- once seeded at the mole ( the
// ember hound re-routes downhill on the fresh field : the chase IS a
// live breadth-first search ) , once seeded at the vent ( the lava
// clock is the BFS level field ; a cell burns when its level falls
// under the turn counter ) . digging ( x ) rewrites the CSR mid-chase
// so both fields re-route around the new tunnel . the overlays ( the
// route dots , the wave digits , the trail crumbs ) are pure renders
// of the recomputed fields . the app state rides the std::function 's
// captures ( cause : the keys ; effect : the frame ) .
namespace mjz::graph_ns::test_ns {
namespace lavachase_detail {

using namespace mjz;
using namespace mjz::graph_ns;

inline constexpr uintlen_t lavachase_w = 12;
inline constexpr uintlen_t lavachase_h = 9;
inline constexpr uintlen_t lavachase_n = lavachase_w * lavachase_h;
inline constexpr uintlen_t lavachase_frame_bytes = uintlen_t(7 + 24 * 81);
inline constexpr const char *lavachase_arena[lavachase_h] = {
    "############", "#V........L#", "#.##.#.###.#",
    "#..........#", "#.###.#.##.#", "#...#.L.H..#",
    "#.#.#####..#", "#m...#..L.E#", "############"};

inline bool lavachase_floor(char cell) noexcept { return cell != '#'; }

inline uintlen_t lavachase_cell(uintlen_t row, uintlen_t col) noexcept {
  return row * lavachase_w + col;
}

// the neighbor order ( down , up , right , left ) is CHASE-CANON : the
// CSR row order , the hound tie-break and the fuzz model all keep it .
inline constexpr int lavachase_dirs[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};

inline std::vector<std::vector<uintlen_t>>
lavachase_make_rows(const std::array<std::string, lavachase_h> &grid) noexcept {
  std::vector<std::vector<uintlen_t>> rows(lavachase_n);
  for (uintlen_t row = 0; row < lavachase_h; ++row)
    for (uintlen_t col = 0; col < lavachase_w; ++col) {
      if (!lavachase_floor(grid[row][col]))
        continue;
      const uintlen_t self = lavachase_cell(row, col);
      for (auto &dir : lavachase_dirs) {
        const int nr = int(row) + dir[0];
        const int nc = int(col) + dir[1];
        if (nr < 0 || nc < 0 || nr >= int(lavachase_h) ||
            nc >= int(lavachase_w))
          continue;
        if (lavachase_floor(grid[uintlen_t(nr)][uintlen_t(nc)]))
          rows[self].push_back(lavachase_cell(uintlen_t(nr), uintlen_t(nc)));
      }
    }
  return rows;
}

inline traversal_result_t<> lavachase_make_forest(
    const std::array<std::string, lavachase_h> &grid) noexcept {
  return make_basic_forest(lavachase_make_rows(grid));
}

inline pair_t<uintlen_t, uintlen_t>
lavachase_bfs(const traversal_result_t<> &forest, uintlen_t seed,
              std::vector<uintlen_t> &level, std::vector<uintlen_t> &order,
              std::vector<uintlen_t> &parent) noexcept {
  level.assign(lavachase_n, 0);
  order.assign(lavachase_n, 0);
  parent.assign(lavachase_n, 0);
  auto dumb_entry = [](uintlen_t, uintlen_t, uintlen_t) noexcept {};
  auto dumb_edge = [](edge_id_t<>) noexcept {};
  return calculate_breadth_first_levels_and_parent(
      level, order, parent, forest, std::vector<uintlen_t>{seed}, dumb_entry,
      dumb_edge, dumb_edge);
}

inline void lavachase_pad(const std::string &line, std::string &out) noexcept {
  const std::string fixed = line.substr(0, 80);
  out += fixed;
  if (fixed.size() < 80)
    out.append(80 - fixed.size(), ' ');
  out += '\n';
}

template <class StrT>
inline std::string lavachase_std_str(const StrT &s) noexcept {
  return std::string(s.data(), s.data() + s.length());
}

struct lavachase_state_t {
  std::array<std::string, lavachase_h> grid{};
  int mole_r{7}, mole_c{1};
  int hound_r{3}, hound_c{5};
  uintlen_t lanterns{};
  uintlen_t turn{};
  uintlen_t tick{};
  uintlen_t moves{};
  std::array<char, lavachase_n> trail{};
  uintlen_t trail_count{1};
  int dig_dr{0}, dig_dc{0};
  char dig_key{'-'};
  bool show_route{};
  bool show_wave{};
  bool show_trail{};
  char outcome{'p'}; // p playing , W escaped , C caught , B burned
  std::string msg{"the vent stirs -- run little mole"};
  bool quit{};
};

inline void lavachase_load_arena(lavachase_state_t &st) noexcept {
  for (uintlen_t row = 0; row < lavachase_h; ++row)
    st.grid[row] = lavachase_arena[row];
  st.mole_r = 7;
  st.mole_c = 1;
  st.hound_r = 3;
  st.hound_c = 5;
  st.lanterns = 0;
  st.turn = 0;
  st.moves = 0;
  st.trail.fill(0);
  st.trail_count = 1;
  st.trail[lavachase_cell(7, 1)] = 1;
  st.dig_dr = 0;
  st.dig_dc = 0;
  st.dig_key = '-';
  st.show_route = false;
  st.show_wave = false;
  st.show_trail = false;
  st.outcome = 'p';
  st.msg = "the vent stirs -- run little mole";
  st.quit = false;
}

// the telemetry digest line : the fuzz oracle rebuilds this string
// from its own independent model and the two must match byte-for-byte
inline std::string lavachase_digest(const lavachase_state_t &st) noexcept {
  std::string out = "[D] m";
  out += std::to_string(unsigned(st.mole_r));
  out += ',';
  out += std::to_string(unsigned(st.mole_c));
  out += " h";
  out += std::to_string(unsigned(st.hound_r));
  out += ',';
  out += std::to_string(unsigned(st.hound_c));
  out += " L";
  out += std::to_string(unsigned(st.lanterns));
  out += " T";
  out += std::to_string(unsigned(st.trail_count));
  out += " x";
  out += st.dig_key;
  out += " g";
  out += std::to_string(unsigned(st.turn));
  out += " o";
  out += std::to_string(unsigned(st.show_route ? 1u : 0u));
  out += std::to_string(unsigned(st.show_wave ? 1u : 0u));
  out += std::to_string(unsigned(st.show_trail ? 1u : 0u));
  out += " c";
  out += st.outcome;
  return out;
}

// one mole attempt : mutates the state , answers whether the mole
// actually moved ( the lava and the hound only answer real moves )
inline bool lavachase_try_move(lavachase_state_t &st, int dr, int dc) noexcept {
  const int nr = st.mole_r + dr;
  const int nc = st.mole_c + dc;
  st.dig_dr = dr;
  st.dig_dc = dc;
  st.dig_key = dr == -1 ? 'w' : dr == 1 ? 's' : dc == 1 ? 'd' : 'a';
  if (nr < 0 || nc < 0 || nr >= int(lavachase_h) || nc >= int(lavachase_w)) {
    st.msg = "the world has edges -- blocked";
    return false;
  }
  if (!lavachase_floor(st.grid[uintlen_t(nr)][uintlen_t(nc)])) {
    st.msg = "solid rock blocks the way";
    return false;
  }
  st.mole_r = nr;
  st.mole_c = nc;
  const uintlen_t cell = lavachase_cell(uintlen_t(nr), uintlen_t(nc));
  if (!st.trail[cell]) {
    st.trail[cell] = 1;
    ++st.trail_count;
  }
  ++st.moves;
  ++st.turn;
  const char spot = st.grid[uintlen_t(nr)][uintlen_t(nc)];
  if (spot == 'L') {
    st.grid[uintlen_t(nr)][uintlen_t(nc)] = '.';
    ++st.lanterns;
    st.msg = "a lantern glows -- " + std::to_string(unsigned(st.lanterns)) +
             " of 3 lit";
    return true;
  }
  if (nr == st.hound_r && nc == st.hound_c) {
    st.outcome = 'C';
    st.msg = "the mole walked straight into the hound";
    return true;
  }
  if (spot == 'E') {
    if (st.lanterns == 3) {
      st.outcome = 'W';
      st.msg = "the exit opens -- the mole is out !";
    } else {
      st.msg = "the exit is sealed -- light all 3 lanterns first";
    }
  }
  return true;
}

// the live recompute after every real move : a fresh lib BFS seeded at
// the mole ( the hound 's new field ) and at the vent ( the lava
// field ) , then the burn check and the hound 's reply step .
inline void lavachase_advance(lavachase_state_t &st) noexcept {
  if (st.outcome != 'p')
    return;
  const traversal_result_t<> forest = lavachase_make_forest(st.grid);
  std::vector<uintlen_t> mole_level, mole_order, mole_parent;
  lavachase_bfs(forest,
                lavachase_cell(uintlen_t(st.mole_r), uintlen_t(st.mole_c)),
                mole_level, mole_order, mole_parent);
  std::vector<uintlen_t> lava_level, lava_order, lava_parent;
  lavachase_bfs(forest, lavachase_cell(1, 1), lava_level, lava_order,
                lava_parent);
  const uintlen_t mole_cell =
      lavachase_cell(uintlen_t(st.mole_r), uintlen_t(st.mole_c));
  if (st.outcome == 'p' && lava_level[mole_cell] != 0 &&
      3 * (lava_level[mole_cell] - 1) <= st.turn) {
    st.outcome = 'B';
    st.msg = "the lava swallows the tunnel -- BURNED";
    return;
  }
  const uintlen_t hcell =
      lavachase_cell(uintlen_t(st.hound_r), uintlen_t(st.hound_c));
  // a flooded hound is stalled : the reply move is skipped ( the magma
  // crawls one level per three turns : the magma clock )
  if (lava_level[hcell] != 0 && 3 * (lava_level[hcell] - 1) <= st.turn) {
    st.msg = "the hound snarls , stuck behind the lava";
    return;
  }
  if (mole_level[hcell] == 0)
    return; // the mole is unreachable from the hound 's seat
  uintlen_t best = hcell;
  uintlen_t best_level = mole_level[hcell];
  for (uintlen_t toe : forest.get_row_of(hcell))
    if (mole_level[toe] != 0 && mole_level[toe] < best_level) {
      best_level = mole_level[toe];
      best = toe;
    }
  st.hound_r = int(best / lavachase_w);
  st.hound_c = int(best % lavachase_w);
  if (best == mole_cell) {
    st.outcome = 'C';
    st.msg = "the ember hound closes the gap -- CAUGHT";
  }
}

inline void lavachase_apply_key(lavachase_state_t &st, char key) noexcept {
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
    if (st.outcome == 'p' && lavachase_try_move(st, dr, dc))
      lavachase_advance(st);
    return;
  }
  switch (key) {
  case 'h':
    st.show_route = !st.show_route;
    st.msg = st.show_route ? "route overlay on -- the hound 's fresh BFS line"
                           : "route overlay off";
    break;
  case 'v':
    st.show_wave = !st.show_wave;
    st.msg = st.show_wave ? "wave overlay on -- vent BFS levels as digits"
                          : "wave overlay off";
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
      st.msg = "dig where ? move once to face a wall";
      break;
    }
    const int nr = st.mole_r + st.dig_dr;
    const int nc = st.mole_c + st.dig_dc;
    if (nr < 0 || nc < 0 || nr >= int(lavachase_h) || nc >= int(lavachase_w)) {
      st.msg = "the world has edges -- nothing to dig";
      break;
    }
    if (st.grid[uintlen_t(nr)][uintlen_t(nc)] != '#') {
      st.msg = "no rock there to bite";
      break;
    }
    st.grid[uintlen_t(nr)][uintlen_t(nc)] = '.';
    st.msg = "CRUNCH -- a fresh tunnel opens , both fields re-route";
    break;
  }
  case 'r':
    lavachase_load_arena(st);
    st.tick = 0; // the pulse restarts with the arena
    st.msg = "the burrow resets -- round again";
    break;
  default:
    break; // unknown keys are ignored ( no state , no flash )
  }
}

inline void lavachase_render(const lavachase_state_t &st,
                             std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const char pulse[4] = {'|', '/', '-', '\\'};
  std::string title = "LAVACHASE -- outrun the ember hound ";
  title += pulse[st.tick % 4];
  lavachase_pad(std::string(80, ' ').replace((80 - title.size()) / 2,
                                             title.size(), title),
                out);
  lavachase_pad("", out);
  lavachase_pad(" keys: wasd=run  h=route  v=wave  t=trail  x=dig  r=reset"
                "  q=quit",
                out);
  const traversal_result_t<> forest = lavachase_make_forest(st.grid);
  std::vector<uintlen_t> mole_level, mole_order, mole_parent;
  lavachase_bfs(forest,
                lavachase_cell(uintlen_t(st.mole_r), uintlen_t(st.mole_c)),
                mole_level, mole_order, mole_parent);
  std::vector<uintlen_t> lava_level, lava_order, lava_parent;
  lavachase_bfs(forest, lavachase_cell(1, 1), lava_level, lava_order,
                lava_parent);
  const uintlen_t hcell =
      lavachase_cell(uintlen_t(st.hound_r), uintlen_t(st.hound_c));
  const uintlen_t gap = mole_level[hcell] ? mole_level[hcell] - 1 : 0;
  const uintlen_t mole_cell =
      lavachase_cell(uintlen_t(st.mole_r), uintlen_t(st.mole_c));
  const uintlen_t mole_lava = lava_level[mole_cell];
  std::string hud = lavachase_std_str(mjz::bstr_ns::format_ns::format(
      mjz::bstr_ns::format_ns::fmt_litteral_ns::operator_fmt<
          version_t{}, " turn {} lanterns {}/3 hound-gap {} lava-at-hole {} "
                       "route~{} wave~{} trail~{}">(),
      unsigned(st.turn), unsigned(st.lanterns), unsigned(gap),
      unsigned(mole_lava), unsigned(st.show_route ? 1u : 0u),
      unsigned(st.show_wave ? 1u : 0u), unsigned(st.show_trail ? 1u : 0u)));
  lavachase_pad(" " + hud, out);
  lavachase_pad(std::string(" >> ") + st.msg, out);
  // the board : every floor cell is a node of the live CSR
  for (uintlen_t row = 0; row < lavachase_h; ++row) {
    std::string line = "  ";
    for (uintlen_t col = 0; col < lavachase_w; ++col) {
      const uintlen_t self = lavachase_cell(row, col);
      char cell = st.grid[row][col];
      if (cell == 'm' || cell == 'H')
        cell = '.';
      if (st.show_trail && st.trail[self] && cell == '.')
        cell = ',';
      if (st.show_wave && lava_level[self] && cell == '.')
        cell = char('0' + (lava_level[self] - 1) % 10);
      if (lava_level[self] && 3 * (lava_level[self] - 1) <= st.turn &&
          (cell == '.' || cell == ',' || cell == 'L'))
        cell = '*';
      if (st.show_route) {
        // the hound 's line : the parent chain hound -> mole
        uintlen_t walker = hcell;
        bool on_line = walker == self;
        while (mole_level[walker] > 1) {
          walker = mole_parent[walker];
          if (walker == self)
            on_line = true;
        }
        if (on_line && cell == '.')
          cell = 'o';
      }
      if (self == mole_cell && st.outcome != 'C')
        cell = 'm';
      if (self == hcell && st.outcome != 'C')
        cell = 'H';
      if (st.outcome == 'C' && (self == mole_cell || self == hcell))
        cell = 'X';
      line += cell;
      line += "  ";
    }
    lavachase_pad(line, out);
  }
  lavachase_pad("", out);
  lavachase_pad(" " + lavachase_digest(st), out);
  lavachase_pad(" legend: m mole  H hound  L lantern  E exit  V vent  * lava"
                "  o route  , trail",
                out);
  if (st.outcome == 'W') {
    lavachase_pad(" +--------------------------------------+", out);
    lavachase_pad(" |  ALL LANTERNS LIT -- THE MOLE IS OUT |", out);
    lavachase_pad(" +--------------------------------------+", out);
  }
  if (st.outcome == 'C') {
    lavachase_pad(" +--------------------------------------+", out);
    lavachase_pad(" |        THE HOUND MADE ITS MOVE       |", out);
    lavachase_pad(" +--------------------------------------+", out);
  }
  if (st.outcome == 'B') {
    lavachase_pad(" +--------------------------------------+", out);
    lavachase_pad(" |             THE LAVA WINS            |", out);
    lavachase_pad(" +--------------------------------------+", out);
  }
  while (out.size() < lavachase_frame_bytes)
    lavachase_pad("", out);
  out.resize(lavachase_frame_bytes);
}

} // namespace lavachase_detail

// the app face : the closure 's captures ARE the state .
inline tui_app_t make_lavachase_app() noexcept {
  lavachase_detail::lavachase_state_t st{};
  lavachase_detail::lavachase_load_arena(st);
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      lavachase_detail::lavachase_apply_key(st, key);
    ++st.tick;
    lavachase_detail::lavachase_render(st, io);
    if (st.quit) {
      // one last disciplined frame : the goodbye face
      const std::string bye_title = "LAVACHASE closed -- hiss of cooling rock";
      const std::string bye_line = std::string(80, ' ').replace(
          (80 - bye_title.size()) / 2, bye_title.size(), bye_title);
      io.replace(uintlen_t(7), 80, bye_line);
      return false;
    }
    return true;
  };
  return app;
}

namespace lavachase_detail {

inline bool lavachase_audit_frames(const std::string &frames,
                                   uintlen_t expect_count, const char *&why) {
  why = "";
  if (frames.size() % lavachase_frame_bytes != 0) {
    why = "frame stream is not a whole number of 1951-byte frames";
    return false;
  }
  const uintlen_t count = frames.size() / lavachase_frame_bytes;
  if (count != expect_count) {
    why = "frame count mismatch";
    return false;
  }
  for (uintlen_t frame = 0; frame < count; ++frame) {
    const std::string one = frames.substr(
        uintlen_t(frame) * lavachase_frame_bytes, lavachase_frame_bytes);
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

inline std::string lavachase_last_digest(const std::string &frames) {
  if (frames.size() < lavachase_frame_bytes)
    return "";
  const std::string last = frames.substr(frames.size() - lavachase_frame_bytes,
                                         lavachase_frame_bytes);
  const uintlen_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  const uintlen_t end = last.find('\n', hit);
  std::string out = last.substr(hit, end - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back(); // the 80-column pad is not part of the digest
  return out;
}

inline uint64_t lavachase_next(uint64_t &state) noexcept {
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
// queue BFS , the same canon neighbor order , the same tie-break
struct lavachase_model_t {
  std::array<std::string, lavachase_h> grid{};
  int mr{7}, mc{1}, hr{3}, hc{5};
  uintlen_t lanterns{}, turn{}, trail_count{1};
  std::array<char, lavachase_n> seen{};
  int ddr{0}, ddc{0};
  char dkey{'-'};
  bool route{}, wave{}, trail{};
  char outcome{'p'};

  void load() {
    for (uintlen_t row = 0; row < lavachase_h; ++row)
      grid[row] = lavachase_arena[row];
    mr = 7;
    mc = 1;
    hr = 3;
    hc = 5;
    lanterns = turn = 0;
    seen.fill(0);
    seen[lavachase_cell(7, 1)] = 1;
    trail_count = 1;
    ddr = ddc = 0;
    dkey = '-';
    route = wave = trail = false;
    outcome = 'p';
  }
  bool open(uintlen_t r, uintlen_t c) const {
    return r < lavachase_h && c < lavachase_w && grid[r][c] != '#';
  }
  // a plain queue BFS from ( sr , sc ) : level[ i ] = 1-based hops
  void bfs(uintlen_t sr, uintlen_t sc, std::vector<uintlen_t> &lvl,
           std::vector<uintlen_t> &par) const {
    lvl.assign(lavachase_n, 0);
    par.assign(lavachase_n, 0);
    std::vector<uintlen_t> queue{lavachase_cell(sr, sc)};
    lvl[queue[0]] = 1;
    for (uintlen_t head = 0; head < queue.size(); ++head) {
      const uintlen_t cur = queue[head];
      const uintlen_t r = cur / lavachase_w;
      const uintlen_t c = cur % lavachase_w;
      for (auto &dir : lavachase_dirs) { // down , up , right , left
        const uintlen_t nr = uintlen_t(int(r) + dir[0]);
        const uintlen_t nc = uintlen_t(int(c) + dir[1]);
        if (!open(nr, nc))
          continue;
        const uintlen_t nxt = lavachase_cell(nr, nc);
        if (lvl[nxt])
          continue;
        lvl[nxt] = lvl[cur] + 1;
        par[nxt] = cur;
        queue.push_back(nxt);
      }
    }
  }
  void lava_check() {
    std::vector<uintlen_t> lvl, par;
    bfs(1, 1, lvl, par);
    const uintlen_t cell = lavachase_cell(uintlen_t(mr), uintlen_t(mc));
    if (lvl[cell] != 0 && 3 * (lvl[cell] - 1) <= turn)
      outcome = 'B';
  }
  void hound_reply() {
    if (outcome != 'p')
      return;
    std::vector<uintlen_t> lvl, par, llvl, lpar;
    bfs(uintlen_t(mr), uintlen_t(mc), lvl, par);
    bfs(1, 1, llvl, lpar);
    const uintlen_t hcell = lavachase_cell(uintlen_t(hr), uintlen_t(hc));
    if (llvl[hcell] != 0 && 3 * (llvl[hcell] - 1) <= turn)
      return; // stalled by lava
    if (lvl[hcell] == 0)
      return;
    uintlen_t best = hcell;
    uintlen_t best_level = lvl[hcell];
    const uintlen_t r = hcell / lavachase_w;
    const uintlen_t c = hcell % lavachase_w;
    for (auto &dir : lavachase_dirs) { // down , up , right , left
      const uintlen_t nr = uintlen_t(int(r) + dir[0]);
      const uintlen_t nc = uintlen_t(int(c) + dir[1]);
      if (!open(nr, nc))
        continue;
      const uintlen_t nxt = lavachase_cell(nr, nc);
      if (lvl[nxt] != 0 && lvl[nxt] < best_level) {
        best_level = lvl[nxt];
        best = nxt;
      }
    }
    hr = int(best / lavachase_w);
    hc = int(best % lavachase_w);
    if (best == lavachase_cell(uintlen_t(mr), uintlen_t(mc)))
      outcome = 'C';
  }
  void key(char k) {
    if (k == 'h') {
      route = !route;
      return;
    }
    if (k == 'v') {
      wave = !wave;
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
    if (outcome != 'p')
      return;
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
      const int nr = mr + dr;
      const int nc = mc + dc;
      if (nr < 0 || nc < 0 || nr >= int(lavachase_h) || nc >= int(lavachase_w))
        return;
      if (grid[uintlen_t(nr)][uintlen_t(nc)] == '#')
        return;
      mr = nr;
      mc = nc;
      const uintlen_t cell = lavachase_cell(uintlen_t(nr), uintlen_t(nc));
      if (!seen[cell]) {
        seen[cell] = 1;
        ++trail_count;
      }
      ++turn;
      if (grid[uintlen_t(nr)][uintlen_t(nc)] == 'L') {
        grid[uintlen_t(nr)][uintlen_t(nc)] = '.';
        ++lanterns;
        lava_check();
        hound_reply();
        return;
      }
      if (nr == hr && nc == hc) {
        outcome = 'C';
        return;
      }
      if (grid[uintlen_t(nr)][uintlen_t(nc)] == 'E' && lanterns == 3) {
        outcome = 'W';
        return;
      }
      lava_check();
      hound_reply();
      return;
    }
    if (k == 'x') {
      if (ddr == 0 && ddc == 0)
        return;
      const int nr = mr + ddr;
      const int nc = mc + ddc;
      if (nr < 0 || nc < 0 || nr >= int(lavachase_h) || nc >= int(lavachase_w))
        return;
      if (grid[uintlen_t(nr)][uintlen_t(nc)] == '#')
        grid[uintlen_t(nr)][uintlen_t(nc)] = '.';
    }
  }
  std::string digest() const {
    std::string out = "[D] m";
    out += std::to_string(unsigned(mr));
    out += ',';
    out += std::to_string(unsigned(mc));
    out += " h";
    out += std::to_string(unsigned(hr));
    out += ',';
    out += std::to_string(unsigned(hc));
    out += " L";
    out += std::to_string(unsigned(lanterns));
    out += " T";
    out += std::to_string(unsigned(trail_count));
    out += " x";
    out += dkey;
    out += " g";
    out += std::to_string(unsigned(turn));
    out += " o";
    out += std::to_string(unsigned(route ? 1u : 0u));
    out += std::to_string(unsigned(wave ? 1u : 0u));
    out += std::to_string(unsigned(trail ? 1u : 0u));
    out += " c";
    out += outcome;
    return out;
  }
};

} // namespace lavachase_detail

// >= 1000 deterministic seeded checks : the lib BFS vs a queue oracle
// on random mazes , plus random key scripts replayed through the real
// app and the independent model .
inline int run_lavachase_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  using namespace lavachase_detail;
  uint64_t state = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks = 0;
  uintlen_t fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 1000;
  // arm A : the kernel vs the queue oracle on random mazes
  for (uintlen_t round = 0; round < rounds; ++round) {
    constexpr uintlen_t fw = 8, fh = 6;
    std::array<std::string, fh> grid{};
    for (uintlen_t row = 0; row < fh; ++row)
      for (uintlen_t col = 0; col < fw; ++col)
        grid[row] += char((lavachase_next(state) % 5 == 0) ? '#' : '.');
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
        for (auto &dir : lavachase_dirs) {
          const int nr = int(row) + dir[0];
          const int nc = int(col) + dir[1];
          if (nr < 0 || nc < 0 || nr >= int(fh) || nc >= int(fw))
            continue;
          if (grid[uintlen_t(nr)][uintlen_t(nc)] != '#')
            rows[self].push_back(uintlen_t(nr) * fw + uintlen_t(nc));
        }
      }
    const traversal_result_t<> forest = make_basic_forest(rows);
    const uintlen_t seed_cell = uintlen_t(lavachase_next(state) % (fw * fh));
    std::vector<uintlen_t> level, order, parent;
    const pair_t<uintlen_t, uintlen_t> ans =
        lavachase_bfs(forest, seed_cell, level, order, parent);
    std::vector<uintlen_t> mine(fw * fh, 0), mpar(fw * fh, 0), queue{seed_cell};
    mine[seed_cell] = 1;
    for (uintlen_t head = 0; head < queue.size(); ++head) {
      const uintlen_t cur = queue[head];
      for (uintlen_t toe : forest.get_row_of(cur))
        if (!mine[toe]) {
          mine[toe] = mine[cur] + 1;
          mpar[toe] = cur;
          queue.push_back(toe);
        }
    }
    uintlen_t mine_max = 0, mine_vis = 0;
    for (uintlen_t idx = 0; idx < fw * fh; ++idx) {
      if (!mine[idx])
        continue;
      mine_max = std::max(mine_max, mine[idx]);
      ++mine_vis;
      ++checks;
      if (mine[idx] != level[idx])
        ++fails;
      if (mine[idx] > 1 && level[mpar[idx]] != level[idx] - 1)
        ++fails;
    }
    ++checks;
    if (ans.first != mine_max || ans.second != mine_vis)
      ++fails;
  }
  // arm B : random key scripts through the real app vs the model
  const std::string key_bag = "wasdwasdhvtvtxxrhud";
  for (uintlen_t round = 0; round < rounds; ++round) {
    lavachase_model_t model;
    model.load();
    std::string script;
    const uintlen_t len = uintlen_t(6 + lavachase_next(state) % 25);
    for (uintlen_t idx = 0; idx < len; ++idx)
      script += key_bag[uintlen_t(lavachase_next(state) % key_bag.size())];
    tui_app_t app = make_lavachase_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 3, frames);
    for (char k : script)
      model.key(k);
    ++checks;
    if (lavachase_last_digest(frames) != model.digest())
      ++fails;
    const char *why = "";
    ++checks;
    if (!lavachase_audit_frames(frames, uintlen_t(script.size() + 3), why))
      ++fails;
  }
  std::printf("lavachase self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(fails);
}

// 20+ hand-pinned deterministic facts : the BFS fields , the chase ,
// and the input-driven transitions ( scripts drive frames ) .
inline bool run_lavachase_facts() noexcept {
  using namespace lavachase_detail;
  int total = 0;
  int failed = 0;
  auto fact = [&](bool ok, const char *desc) {
    ++total;
    failed += !ok;
    std::printf("lavachase: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  };

  std::array<std::string, lavachase_h> grid{};
  for (uintlen_t row = 0; row < lavachase_h; ++row)
    grid[row] = lavachase_arena[row];
  const traversal_result_t<> forest = lavachase_make_forest(grid);
  fact(forest.is_graph(), "the burrow CSR is a graph (108 cells)");
  fact(forest.node_count() == lavachase_n,
       "node count is 108 (9x12 grid , rock rides as isolated nodes)");
  uintlen_t floors = 0;
  for (uintlen_t row = 0; row < lavachase_h; ++row)
    for (uintlen_t col = 0; col < lavachase_w; ++col)
      floors += lavachase_floor(grid[row][col]);
  const uintlen_t edges = forest.edge_count();
  fact(floors == 50 && edges == 114,
       "50 floor cells , 57 shared tunnels , 114 mirrored arcs");
  std::vector<uintlen_t> lava_level, lava_order, lava_parent;
  lavachase_bfs(forest, lavachase_cell(1, 1), lava_level, lava_order,
                lava_parent);
  fact(lava_level[lavachase_cell(1, 1)] == 1,
       "the vent sits at level 1 (BFS levels are 1-based)");
  uintlen_t vis = 0;
  uintlen_t max_level = 0;
  for (uintlen_t lvl : lava_level) {
    vis += lvl != 0;
    max_level = std::max(max_level, lvl);
  }
  fact(vis == 50 && max_level == 18,
       "the vent flood touches all 50 floors , deepest level 18");
  fact(lava_level[lavachase_cell(7, 1)] == 7,
       "the mole 's start sits at vent-level 7 (6 turns of lava margin)");
  fact(lava_level[lavachase_cell(7, 10)] == 16,
       "the exit hole sits at vent-level 16");
  fact(lava_level[lavachase_cell(5, 6)] == 10,
       "the pocket lantern sits at vent-level 10");
  fact(lava_level[lavachase_cell(1, 10)] == 10,
       "the top lantern sits at vent-level 10");
  fact(lava_level[lavachase_cell(7, 8)] == 16,
       "the near-exit lantern sits at vent-level 16");
  fact(lava_parent[lavachase_cell(7, 10)] == lavachase_cell(7, 9),
       "the lava tree drips into the exit from (7,9)");
  fact(lava_parent[lavachase_cell(5, 8)] == lavachase_cell(5, 7),
       "the lava tree reaches the hound 's start from (5,7)");
  std::vector<uintlen_t> mole_level, mole_order, mole_parent;
  lavachase_bfs(forest, lavachase_cell(7, 1), mole_level, mole_order,
                mole_parent);
  fact(mole_level[lavachase_cell(5, 8)] - 1 == 13,
       "the hound 's start is 13 hops from the mole (a fair opening gap)");
  {
    // the chase trace : one key per step , the hound re-routes through
    // a fresh lib BFS after EVERY keypress
    tui_app_t app = make_lavachase_app();
    std::string frames;
    tui_host_t::run_scripted(app, "w", 0, frames);
    fact(lavachase_last_digest(frames) == "[D] m6,1 h3,4 L0 T2 xw g1 o000 cp",
         "a single 'w' : the mole climbs to (6,1) , the hound replies (3,4)");
  }
  {
    tui_app_t app = make_lavachase_app();
    std::string frames;
    tui_host_t::run_scripted(app, "a", 0, frames);
    fact(lavachase_last_digest(frames) == "[D] m7,1 h3,5 L0 T1 xa g0 o000 cp",
         "a blocked 'a' : position held , turn held (a free stall)");
  }
  {
    tui_app_t app = make_lavachase_app();
    std::string frames;
    tui_host_t::run_scripted(app, "wwwddd", 0, frames);
    fact(lavachase_last_digest(frames) == "[D] m4,1 h3,2 L0 T4 xd g3 o000 cp",
         "script wwwddd : the mole climbs to (4,1) , the hound cuts to "
         "(3,2)");
  }
  {
    tui_app_t app = make_lavachase_app();
    std::string frames;
    tui_host_t::run_scripted(app, "wwawwwwaaaw", 0, frames);
    const std::string got = lavachase_last_digest(frames);
    fact(got == "[D] m3,1 h3,1 L0 T5 xw g4 o000 cC",
         "climbing into the hound 's descent ends CAUGHT at (3,1) turn 4");
  }
  {
    // the full arcade win : two tunnels dug , three lanterns , escape
    tui_app_t app = make_lavachase_app();
    std::string frames;
    tui_host_t::run_scripted(app, "ddddxdddddwdaxwdwwwwssaaassaddssdd", 3,
                             frames);
    const std::string got = lavachase_last_digest(frames);
    fact(got == "[D] m7,10 h3,7 L3 T26 xd g31 o000 cW",
         "the 33-key win script : 3 lanterns , escaped at turn 31");
    bool banner = false;
    for (uintlen_t frame = 0; frame + lavachase_frame_bytes <= frames.size();
         frame += lavachase_frame_bytes)
      banner = banner || frames.find("ALL LANTERNS LIT", frame + 7) <
                             frame + lavachase_frame_bytes;
    fact(banner, "the win frames carry the ALL LANTERNS LIT banner");
  }
  {
    // the dig : facing west after 'a' , 'x' opens a fresh tunnel
    lavachase_state_t st;
    lavachase_load_arena(st);
    lavachase_apply_key(st, 'a');
    lavachase_apply_key(st, 'x');
    fact(st.grid[7][0] == '.', "'a' then 'x' digs the west wall open at (7,0)");
    const traversal_result_t<> dug = lavachase_make_forest(st.grid);
    fact(dug.edge_count() == forest.edge_count() + 2,
         "the dig adds exactly one mirrored tunnel (2 fresh arcs)");
    lavachase_apply_key(st, 'd');
    lavachase_apply_key(st, 'x');
    fact(st.msg == "no rock there to bite",
         "'x' with open floor ahead flashes 'no rock there to bite'");
    lavachase_state_t fresh;
    lavachase_load_arena(fresh);
    lavachase_apply_key(fresh, 'x');
    fact(fresh.msg == "dig where ? move once to face a wall",
         "'x' with no facing yet flashes 'dig where ?'");
  }
  {
    tui_app_t app = make_lavachase_app();
    std::string frames;
    tui_host_t::run_scripted(app, "hh", 0, frames);
    fact(lavachase_last_digest(frames) == "[D] m7,1 h3,5 L0 T1 x- g0 o000 cp",
         "'h' twice toggles the route overlay back off");
    tui_app_t app2 = make_lavachase_app();
    std::string frames2;
    tui_host_t::run_scripted(app2, "h", 0, frames2);
    fact(lavachase_last_digest(frames2) == "[D] m7,1 h3,5 L0 T1 x- g0 o100 cp",
         "a single 'h' lights the route overlay (digest o100)");
  }
  {
    // determinism : the same script renders byte-identical frames
    tui_app_t app_a = make_lavachase_app();
    tui_app_t app_b = make_lavachase_app();
    std::string frames_a, frames_b;
    tui_host_t::run_scripted(app_a, "dwdwhvt", 4, frames_a);
    tui_host_t::run_scripted(app_b, "dwdwhvt", 4, frames_b);
    fact(frames_a == frames_b,
         "the same script twice renders byte-identical frame streams");
    const char *why = "";
    fact(lavachase_audit_frames(frames_a, 11, why),
         "the 11-frame stream audits clean (24x80 , CSI-clean , prefix)");
  }
  {
    // three DIFFERENT scripts render DIFFERENT frames
    tui_app_t app_a = make_lavachase_app();
    tui_app_t app_b = make_lavachase_app();
    tui_app_t app_c = make_lavachase_app();
    std::string fa, fb, fc;
    tui_host_t::run_scripted(app_a, "w", 2, fa);
    tui_host_t::run_scripted(app_b, "s", 2, fb);
    tui_host_t::run_scripted(app_c, "d", 2, fc);
    fact(fa != fb && fb != fc && fa != fc,
         "scripts w / s / d render three different frame streams");
    tui_app_t app_d = make_lavachase_app();
    tui_app_t app_e = make_lavachase_app();
    std::string fd, fe;
    tui_host_t::run_scripted(app_d, "h", 2, fd);
    tui_host_t::run_scripted(app_e, "v", 2, fe);
    fact(fd != fe, "script h vs script v differ (the overlays diverge)");
    tui_app_t app_f = make_lavachase_app();
    tui_app_t app_g = make_lavachase_app();
    std::string ff, fg;
    tui_host_t::run_scripted(app_f, "wdwd", 2, ff);
    tui_host_t::run_scripted(app_g, "wawd", 2, fg);
    fact(ff != fg, "script wdwd vs wawd differ (the dig facing diverges)");
  }
  {
    // the idle frames : empty input still renders a settled frame
    tui_app_t app = make_lavachase_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app, "", 5, frames);
    fact(steps == 5 && frames.size() == 5 * lavachase_frame_bytes,
         "an empty script with settle 5 renders 5 idle frames");
    const std::string first = frames.substr(0, lavachase_frame_bytes);
    fact(first != frames.substr(3 * lavachase_frame_bytes),
         "idle frames animate (the pulse char turns) but the digest holds");
    fact(lavachase_last_digest(frames) == "[D] m7,1 h3,5 L0 T1 x- g0 o000 cp",
         "5 idle ticks leave the state untouched");
  }
  {
    // the reset key restores the opening digest
    tui_app_t app = make_lavachase_app();
    std::string frames;
    tui_host_t::run_scripted(app, "wdd", 0, frames);
    std::string frames2;
    tui_host_t::run_scripted(app, "r", 0, frames2);
    fact(lavachase_last_digest(frames2) == "[D] m7,1 h3,5 L0 T1 x- g0 o000 cp",
         "'r' after three moves restores the opening digest");
  }
  {
    // the end-to-end piped face : the capture ends in the goodbye frame
    // ( a fresh host per ride : the host 's stop flags stay set after a
    // shutdown , so a second ride on the same host would idle both
    // threads -- one host , one piped drive )
    tui_host_t host_a;
    tui_app_t app = make_lavachase_app();
    std::string capture;
    host_a.run_piped(app, "wdq", 2, capture);
    tui_host_t host_b;
    tui_app_t app2 = make_lavachase_app();
    std::string capture2;
    host_b.run_piped(app2, "hhq", 2, capture2);
    const bool whole_frames = capture.size() >= lavachase_frame_bytes &&
                              capture2.size() >= lavachase_frame_bytes;
    fact(whole_frames,
         "run_piped captures whole frames end-to-end (both queues live)");
    const std::string tail1 =
        whole_frames ? capture.substr(capture.size() - lavachase_frame_bytes)
                     : std::string();
    const std::string tail2 =
        whole_frames ? capture2.substr(capture2.size() - lavachase_frame_bytes)
                     : std::string();
    fact(whole_frames && tail1.compare(0, 7, "\x1b[2J\x1b[H") == 0 &&
             tail1.find("LAVACHASE closed") != std::string::npos,
         "the piped capture ends in the whole LAVACHASE goodbye frame");
    fact(whole_frames && tail1.compare(0, 87, tail2, 0, 87) == 0,
         "both piped scripts end on the same goodbye title line "
         "(clear + 80 cols , byte one )");
  }
  {
    tui_app_t app = make_lavachase_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app, "dq", 0, frames);
    fact(steps == 1,
         "'q' quits on the first step (the goodbye frame is the last)");
  }
  std::printf("lavachase: %d facts, %d failed\n", total, failed);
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
inline int run_test_graph_users_tui_inter_agent_a_usage_lavachase(int argc,
                                                                  char **argv) {
  (void)argc;
  (void)argv;
  // ( 0 , 0 ) = the entry 's own defaults ( the rounds count + the golden seed
  // ) .
  return run_lavachase_selffuzz(0, 0);
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_a_lavachase_FILE_
