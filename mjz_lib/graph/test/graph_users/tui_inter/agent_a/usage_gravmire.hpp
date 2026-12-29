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
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_a_gravmire_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_a_gravmire_FILE_
#include "../../../../../byte_str/formatting/format.hpp"
#include "../../../../dijkstra_shortest_path.hpp"
#include "../../../tui_host.hpp"

// LIVE-ARCADE project 2 -- GRAVMIRE ( agent_a , the weighted pursuit face ) :
// the lamp wisp is steered by wasd through a sinking bog . EVERY player
// move re-runs the lib dijkstra once -- seeded at the wisp over the
// terrain-weighted CSR ( arc weight = max of the two cells ' heights : moss
// 1 , peat 2 , bog 3 ) -- and the bog wraith glides one arc downhill on
// that fresh cost field ( the chase IS a live shortest-positive-path ) .
// the wisp SLOGS : every step winds the clock by the entered cell 's
// height , so the moss detour often beats the bog short-cut -- that is
// the whole game . drying ( x ) rewrites a facing tile one grade down
// so the cost field re-routes without touching the topology . the
// overlays ( the wraith 's descent line , the cost digits ) are pure
// renders of the recomputed field . the app state rides the closure 's
// captures ( cause : the keys ; effect : the frame ) .
namespace mjz::graph_ns::test_ns {
namespace gravmire_detail {

using namespace mjz;
using namespace mjz::graph_ns;

inline constexpr uintlen_t gravmire_w = 12;
inline constexpr uintlen_t gravmire_h = 9;
inline constexpr uintlen_t gravmire_n = gravmire_w * gravmire_h;
inline constexpr uintlen_t gravmire_frame_bytes = uintlen_t(7 + 24 * 81);
inline constexpr uintlen_t gravmire_inf = ~uintlen_t(0);
inline constexpr const char *gravmire_arena[gravmire_h] = {
    "############", "#m..,~..,.F#", "#.#~.#.##,~#",
    "#,..,..~.F.#", "#.#,#.#~##.#", "#W.,~#..F,.#",
    "#.#,##.#~#.#", "#...,..~..E#", "############"};

inline bool gravmire_floor(char cell) noexcept { return cell != '#'; }

inline uintlen_t gravmire_height(char cell) noexcept {
  if (cell == ',' || cell == '~')
    return cell == ',' ? uintlen_t(2) : uintlen_t(3);
  return uintlen_t(1); // moss , the specials , the rock answer 1 ( unused )
}

// the neighbor order ( down , up , right , left ) is CHASE-CANON : the
// CSR row order , the wraith tie-break and the fuzz model all keep it .
inline constexpr int gravmire_dirs[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};

inline std::vector<std::vector<uintlen_t>>
gravmire_make_rows(const std::array<std::string, gravmire_h> &grid) noexcept {
  std::vector<std::vector<uintlen_t>> rows(gravmire_n);
  for (uintlen_t row = 0; row < gravmire_h; ++row)
    for (uintlen_t col = 0; col < gravmire_w; ++col) {
      if (!gravmire_floor(grid[row][col]))
        continue;
      const uintlen_t self = row * gravmire_w + col;
      for (auto &dir : gravmire_dirs) {
        const int nr = int(row) + dir[0];
        const int nc = int(col) + dir[1];
        if (nr < 0 || nc < 0 || nr >= int(gravmire_h) || nc >= int(gravmire_w))
          continue;
        if (gravmire_floor(grid[uintlen_t(nr)][uintlen_t(nc)]))
          rows[self].push_back(uintlen_t(nr) * gravmire_w + uintlen_t(nc));
      }
    }
  return rows;
}

inline traversal_result_t<>
gravmire_make_forest(const std::array<std::string, gravmire_h> &grid) noexcept {
  return make_basic_forest(gravmire_make_rows(grid));
}

// one weight word per ARC ( the canonical triple face ) : max of the
// endpoint heights , so the matrix is symmetric and the wisp-field IS
// the wraith-field .
inline std::vector<uintlen_t>
gravmire_make_weights(const std::array<std::string, gravmire_h> &grid,
                      const traversal_result_t<> &forest) noexcept {
  std::vector<uintlen_t> weights(forest.edge_count(), 1);
  auto eids = forest.edge_range();
  for (uintlen_t node = 0; node < forest.node_count(); ++node)
    for (auto eid : eids[node]) {
      const uintlen_t other = eid.to;
      weights[eid.index] = std::max(
          gravmire_height(grid[node / gravmire_w][node % gravmire_w]),
          gravmire_height(grid[other / gravmire_w][other % gravmire_w]));
    }
  return weights;
}

// THE live recompute : the lib dijkstra face , parents + the distance
// row ( node slots first , the arc slots trail ) .
inline void gravmire_dijkstra(const traversal_result_t<> &forest,
                              const std::vector<uintlen_t> &weights,
                              uintlen_t seed, std::vector<uintlen_t> &parent,
                              std::vector<uintlen_t> &dist) noexcept {
  auto [par, d] =
      calculate_shortest_positive_path_distanced(seed, forest, weights);
  parent = std::move(par);
  dist = std::move(d);
}

inline void gravmire_pad(const std::string &line, std::string &out) noexcept {
  const std::string fixed = line.substr(0, 80);
  out += fixed;
  if (fixed.size() < 80)
    out.append(80 - fixed.size(), ' ');
  out += '\n';
}

template <class StrT>
inline std::string gravmire_std_str(const StrT &s) noexcept {
  return std::string(s.data(), s.data() + s.length());
}

struct gravmire_state_t {
  std::array<std::string, gravmire_h> grid{};
  int wisp_r{1}, wisp_c{1};
  int wraith_r{5}, wraith_c{1};
  uintlen_t flies{};
  uintlen_t turn{};
  uintlen_t tick{};
  uintlen_t moves{};
  std::array<char, gravmire_n> trail{};
  uintlen_t trail_count{1};
  int dry_dr{0}, dry_dc{0};
  char dry_key{'-'};
  bool show_route{};
  bool show_cost{};
  char outcome{'p'}; // p playing , W escaped , C caught
  std::string msg{"the wraith stirs below -- stay on the moss"};
  bool quit{};
};

inline void gravmire_load_arena(gravmire_state_t &st) noexcept {
  for (uintlen_t row = 0; row < gravmire_h; ++row)
    st.grid[row] = gravmire_arena[row];
  st.wisp_r = 1;
  st.wisp_c = 1;
  st.wraith_r = 5;
  st.wraith_c = 1;
  st.flies = 0;
  st.turn = 0;
  st.moves = 0;
  st.trail.fill(0);
  st.trail_count = 1;
  st.trail[uintlen_t(st.wisp_r) * gravmire_w + uintlen_t(st.wisp_c)] = 1;
  st.dry_dr = 0;
  st.dry_dc = 0;
  st.dry_key = '-';
  st.show_route = false;
  st.show_cost = false;
  st.outcome = 'p';
  st.msg = "the wraith stirs below -- stay on the moss";
  st.quit = false;
}

// the telemetry digest line : the fuzz oracle rebuilds this string from
// its own independent model and the two must match byte-for-byte
inline std::string gravmire_digest(const gravmire_state_t &st) noexcept {
  std::string out = "[D] m";
  out += std::to_string(unsigned(st.wisp_r));
  out += ',';
  out += std::to_string(unsigned(st.wisp_c));
  out += " W";
  out += std::to_string(unsigned(st.wraith_r));
  out += ',';
  out += std::to_string(unsigned(st.wraith_c));
  out += " F";
  out += std::to_string(unsigned(st.flies));
  out += " T";
  out += std::to_string(unsigned(st.trail_count));
  out += " x";
  out += st.dry_key;
  out += " g";
  out += std::to_string(unsigned(st.turn));
  out += " o";
  out += std::to_string(unsigned(st.show_route ? 1u : 0u));
  out += std::to_string(unsigned(st.show_cost ? 1u : 0u));
  out += " c";
  out += st.outcome;
  return out;
}

// one wisp attempt : mutates the state , answers whether the wisp
// actually moved ( the wraith only answers real moves )
inline bool gravmire_try_move(gravmire_state_t &st, int dr, int dc) noexcept {
  const int nr = st.wisp_r + dr;
  const int nc = st.wisp_c + dc;
  st.dry_dr = dr;
  st.dry_dc = dc;
  st.dry_key = dr == -1 ? 'w' : dr == 1 ? 's' : dc == 1 ? 'd' : 'a';
  if (nr < 0 || nc < 0 || nr >= int(gravmire_h) || nc >= int(gravmire_w)) {
    st.msg = "the world has edges -- blocked";
    return false;
  }
  if (!gravmire_floor(st.grid[uintlen_t(nr)][uintlen_t(nc)])) {
    st.msg = "solid rock blocks the way";
    return false;
  }
  if (nr == st.wraith_r && nc == st.wraith_c) {
    st.wisp_r = nr;
    st.wisp_c = nc;
    st.outcome = 'C';
    st.msg = "the wisp drifted straight into the wraith";
    return true;
  }
  st.wisp_r = nr;
  st.wisp_c = nc;
  const uintlen_t cell = uintlen_t(nr) * gravmire_w + uintlen_t(nc);
  if (!st.trail[cell]) {
    st.trail[cell] = 1;
    ++st.trail_count;
  }
  ++st.moves;
  // the slog : the clock winds by the entered cell 's height
  st.turn += gravmire_height(st.grid[uintlen_t(nr)][uintlen_t(nc)]);
  const char spot = st.grid[uintlen_t(nr)][uintlen_t(nc)];
  if (spot == 'F') {
    st.grid[uintlen_t(nr)][uintlen_t(nc)] = '.';
    ++st.flies;
    st.msg = "an emberfly joins the lamp -- " +
             std::to_string(unsigned(st.flies)) + " of 3 caught";
    return true;
  }
  if (spot == 'E') {
    if (st.flies == 3) {
      st.outcome = 'W';
      st.msg = "the exit opens -- the wisp is out !";
    } else {
      st.msg = "the exit is sealed -- catch all 3 emberflies first";
    }
  }
  return true;
}

// the live recompute after every real move : a fresh lib dijkstra over
// the terrain-weighted CSR seeded at the wisp , then the wraith 's
// downhill reply ( the fresh field , canon tie-break ) . the wraith is
// HEAVY -- it pays one reply per TWO of the wisp 's steps -- and it
// BALKS at the deep bog : if its best descent arc weighs 3 the reply
// is skipped ( cross the bog and it loses you ) .
inline void gravmire_advance(gravmire_state_t &st) noexcept {
  if (st.outcome != 'p')
    return;
  if ((st.moves % 2u) != 0u)
    return; // the wraith 's mass : every other real move
  const traversal_result_t<> forest = gravmire_make_forest(st.grid);
  const std::vector<uintlen_t> weights = gravmire_make_weights(st.grid, forest);
  std::vector<uintlen_t> parent, dist;
  gravmire_dijkstra(forest, weights,
                    uintlen_t(st.wisp_r) * gravmire_w + uintlen_t(st.wisp_c),
                    parent, dist);
  const uintlen_t wcell =
      uintlen_t(st.wraith_r) * gravmire_w + uintlen_t(st.wraith_c);
  if (dist[wcell] == gravmire_inf) {
    st.msg = "the wraith sifts through the rock , baffled";
    return;
  }
  uintlen_t best = wcell;
  uintlen_t best_dist = dist[wcell];
  uintlen_t best_arc = gravmire_inf;
  auto eids = forest.edge_range();
  for (auto eid : eids[wcell])
    if (dist[eid.to] != gravmire_inf && dist[eid.to] < best_dist) {
      best_dist = dist[eid.to];
      best = eid.to;
      best_arc = eid.index;
    }
  if (best_arc != gravmire_inf && weights[best_arc] == 3) {
    st.msg = "the wraith balks at the deep bog -- you gain an exchange";
    return;
  }
  st.wraith_r = int(best / gravmire_w);
  st.wraith_c = int(best % gravmire_w);
  if (best == uintlen_t(st.wisp_r) * gravmire_w + uintlen_t(st.wisp_c)) {
    st.outcome = 'C';
    st.msg = "the bog wraith closes the gap -- CAUGHT";
  }
}

inline void gravmire_apply_key(gravmire_state_t &st, char key) noexcept {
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
    if (st.outcome == 'p' && gravmire_try_move(st, dr, dc))
      gravmire_advance(st);
    return;
  }
  switch (key) {
  case 'p':
    st.show_route = !st.show_route;
    st.msg = st.show_route
                 ? "route overlay on -- the wraith 's fresh dijkstra line"
                 : "route overlay off";
    break;
  case 'c':
    st.show_cost = !st.show_cost;
    st.msg = st.show_cost ? "cost overlay on -- terrain costs as digits"
                          : "cost overlay off";
    break;
  case 'x': {
    if (st.outcome != 'p')
      break;
    if (st.dry_dr == 0 && st.dry_dc == 0) {
      st.msg = "dry where ? move once to face the mire";
      break;
    }
    const int nr = st.wisp_r + st.dry_dr;
    const int nc = st.wisp_c + st.dry_dc;
    if (nr < 0 || nc < 0 || nr >= int(gravmire_h) || nc >= int(gravmire_w)) {
      st.msg = "the world has edges -- nothing to dry";
      break;
    }
    char &tile = st.grid[uintlen_t(nr)][uintlen_t(nc)];
    if (tile == '~') {
      tile = ',';
      st.msg = "the bog boils off into peat -- the field re-weighs";
    } else if (tile == ',') {
      tile = '.';
      st.msg = "the peat bakes into moss -- the field re-weighs";
    } else {
      st.msg = "no mire there to dry";
      break;
    }
    break;
  }
  case 'r':
    gravmire_load_arena(st);
    st.tick = 0; // the pulse restarts with the arena
    st.msg = "the bog resets -- round again";
    break;
  default:
    break; // unknown keys are ignored ( no state , no flash )
  }
}

inline void gravmire_render(const gravmire_state_t &st,
                            std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const char pulse[4] = {'|', '/', '-', '\\'};
  std::string title = "GRAVMIRE -- the wraith weighs every step ";
  title += pulse[st.tick % 4];
  gravmire_pad(std::string(80, ' ').replace((80 - title.size()) / 2,
                                            title.size(), title),
               out);
  gravmire_pad("", out);
  gravmire_pad(" keys: wasd=run  p=route  c=cost  x=dry  r=reset  q=quit", out);
  const traversal_result_t<> forest = gravmire_make_forest(st.grid);
  const std::vector<uintlen_t> weights = gravmire_make_weights(st.grid, forest);
  std::vector<uintlen_t> parent, dist;
  gravmire_dijkstra(forest, weights,
                    uintlen_t(st.wisp_r) * gravmire_w + uintlen_t(st.wisp_c),
                    parent, dist);
  const uintlen_t wcell =
      uintlen_t(st.wraith_r) * gravmire_w + uintlen_t(st.wraith_c);
  const uintlen_t gap = dist[wcell] == gravmire_inf ? 0 : dist[wcell];
  const uintlen_t exit_cell = 7 * gravmire_w + 10;
  const uintlen_t exit_cost =
      dist[exit_cell] == gravmire_inf ? 0 : dist[exit_cell];
  std::string hud = gravmire_std_str(mjz::bstr_ns::format_ns::format(
      mjz::bstr_ns::format_ns::fmt_litteral_ns::operator_fmt<
          version_t{},
          " turn {} flies {}/3 wraith-gap {} exit-cost {} route~{} "
          "cost~{}">(),
      unsigned(st.turn), unsigned(st.flies), unsigned(gap), unsigned(exit_cost),
      unsigned(st.show_route ? 1u : 0u), unsigned(st.show_cost ? 1u : 0u)));
  gravmire_pad(" " + hud, out);
  gravmire_pad(std::string(" >> ") + st.msg, out);
  // the board : every floor cell is a node of the live weighted CSR
  const uintlen_t wisp_cell =
      uintlen_t(st.wisp_r) * gravmire_w + uintlen_t(st.wisp_c);
  for (uintlen_t row = 0; row < gravmire_h; ++row) {
    std::string line = "  ";
    for (uintlen_t col = 0; col < gravmire_w; ++col) {
      const uintlen_t self = row * gravmire_w + col;
      char cell = st.grid[row][col];
      if (cell == 'm' || cell == 'W')
        cell = '.';
      if (gravmire_floor(cell) && dist[self] != gravmire_inf) {
        if (st.show_cost && (cell == '.' || cell == ',' || cell == '~'))
          cell = char('0' + dist[self] % 10);
      }
      if (st.show_route) {
        // the wraith 's line : the parent chain wraith -> wisp
        uintlen_t walker = wcell;
        bool on_line = walker == self && walker != wisp_cell;
        while (walker != gravmire_inf && walker != wisp_cell) {
          walker = parent[walker];
          if (walker == self && walker != wisp_cell)
            on_line = true;
        }
        if (on_line && (cell == '.' || cell == ',' || cell == '~'))
          cell = 'o';
      }
      if (self == wisp_cell && st.outcome != 'C')
        cell = 'm';
      if (self == wcell && st.outcome != 'C')
        cell = 'W';
      if (st.outcome == 'C' && (self == wisp_cell || self == wcell))
        cell = 'X';
      line += cell;
      line += "  ";
    }
    gravmire_pad(line, out);
  }
  gravmire_pad("", out);
  gravmire_pad(" " + gravmire_digest(st), out);
  gravmire_pad(" legend: m wisp  W wraith  F emberfly  E exit  . moss  , "
               "peat  ~ bog  o route",
               out);
  if (st.outcome == 'W') {
    gravmire_pad(" +--------------------------------------+", out);
    gravmire_pad(" |    ALL EMBERFLIES LIT -- WISP OUT   |", out);
    gravmire_pad(" +--------------------------------------+", out);
  }
  if (st.outcome == 'C') {
    gravmire_pad(" +--------------------------------------+", out);
    gravmire_pad(" |        THE WRAITH MADE ITS MOVE     |", out);
    gravmire_pad(" +--------------------------------------+", out);
  }
  while (out.size() < gravmire_frame_bytes)
    gravmire_pad("", out);
  out.resize(gravmire_frame_bytes);
}

} // namespace gravmire_detail

// the app face : the closure 's captures ARE the state .
inline tui_app_t make_gravmire_app() noexcept {
  gravmire_detail::gravmire_state_t st{};
  gravmire_detail::gravmire_load_arena(st);
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      gravmire_detail::gravmire_apply_key(st, key);
    ++st.tick;
    gravmire_detail::gravmire_render(st, io);
    if (st.quit) {
      // one last disciplined frame : the goodbye face
      const std::string bye_title = "GRAVMIRE closed -- the bog settles";
      const std::string bye_line = std::string(80, ' ').replace(
          (80 - bye_title.size()) / 2, bye_title.size(), bye_title);
      io.replace(uintlen_t(7), 80, bye_line);
      return false;
    }
    return true;
  };
  return app;
}

namespace gravmire_detail {

inline bool gravmire_audit_frames(const std::string &frames,
                                  uintlen_t expect_count, const char *&why) {
  why = "";
  if (frames.size() % gravmire_frame_bytes != 0) {
    why = "frame stream is not a whole number of 1951-byte frames";
    return false;
  }
  const uintlen_t count = frames.size() / gravmire_frame_bytes;
  if (count != expect_count) {
    why = "frame count mismatch";
    return false;
  }
  for (uintlen_t frame = 0; frame < count; ++frame) {
    const std::string one = frames.substr(
        uintlen_t(frame) * gravmire_frame_bytes, gravmire_frame_bytes);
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

inline std::string gravmire_last_digest(const std::string &frames) {
  if (frames.size() < gravmire_frame_bytes)
    return "";
  const std::string last =
      frames.substr(frames.size() - gravmire_frame_bytes, gravmire_frame_bytes);
  const uintlen_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  const uintlen_t end = last.find('\n', hit);
  std::string out = last.substr(hit, end - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back(); // the 80-column pad is not part of the digest
  return out;
}

inline uint64_t gravmire_next(uint64_t &state) noexcept {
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
// Bellman-Ford cost field , the same canon tie-break
struct gravmire_model_t {
  std::array<std::string, gravmire_h> grid{};
  int wr{1}, wc{1}, hr{5}, hc{1};
  uintlen_t flies{}, turn{}, trail_count{1};
  std::array<char, gravmire_n> seen{};
  int ddr{0}, ddc{0};
  char dkey{'-'};
  bool route{}, cost{};
  char outcome{'p'};
  uintlen_t moves{};

  void load() {
    for (uintlen_t row = 0; row < gravmire_h; ++row)
      grid[row] = gravmire_arena[row];
    wr = 1;
    wc = 1;
    hr = 5;
    hc = 1;
    flies = turn = 0;
    moves = 0;
    seen.fill(0);
    seen[uintlen_t(wr) * gravmire_w + uintlen_t(wc)] = 1;
    trail_count = 1;
    ddr = ddc = 0;
    dkey = '-';
    route = cost = false;
    outcome = 'p';
  }
  bool open(uintlen_t r, uintlen_t c) const {
    return r < gravmire_h && c < gravmire_w && grid[r][c] != '#';
  }
  uintlen_t hop(uintlen_t r, uintlen_t c, int dr, int dc) const {
    const int nr = int(r) + dr;
    const int nc = int(c) + dc;
    if (nr < 0 || nc < 0 || nr >= int(gravmire_h) || nc >= int(gravmire_w))
      return gravmire_inf;
    if (!open(uintlen_t(nr), uintlen_t(nc)))
      return gravmire_inf;
    const char a = grid[r][c];
    const char b = grid[uintlen_t(nr)][uintlen_t(nc)];
    return std::max(gravmire_height(a), gravmire_height(b));
  }
  // a plain Bellman-Ford from ( sr , sc ) : d[ i ] = min terrain cost
  void field(uintlen_t sr, uintlen_t sc, std::vector<uintlen_t> &d) const {
    d.assign(gravmire_n, gravmire_inf);
    d[sr * gravmire_w + sc] = 0;
    bool again = true;
    while (again) {
      again = false;
      for (uintlen_t r = 0; r < gravmire_h; ++r)
        for (uintlen_t c = 0; c < gravmire_w; ++c) {
          if (d[r * gravmire_w + c] == gravmire_inf)
            continue;
          for (auto &dir : gravmire_dirs) {
            const uintlen_t w = hop(r, c, dir[0], dir[1]);
            if (w == gravmire_inf)
              continue;
            const uintlen_t nr = uintlen_t(int(r) + dir[0]);
            const uintlen_t nc = uintlen_t(int(c) + dir[1]);
            const uintlen_t cand = d[r * gravmire_w + c] + w;
            if (cand < d[nr * gravmire_w + nc]) {
              d[nr * gravmire_w + nc] = cand;
              again = true;
            }
          }
        }
    }
  }
  void wraith_reply(uintlen_t wisp_moves) {
    if (outcome != 'p')
      return;
    if ((wisp_moves % 2u) != 0u)
      return; // the wraith 's mass : every other real move
    std::vector<uintlen_t> d;
    field(uintlen_t(wr), uintlen_t(wc), d);
    const uintlen_t hcell = uintlen_t(hr) * gravmire_w + uintlen_t(hc);
    if (d[hcell] == gravmire_inf)
      return;
    uintlen_t best = hcell;
    uintlen_t best_d = d[hcell];
    int best_dr = 0;
    int best_dc = 0;
    const uintlen_t r = hcell / gravmire_w;
    const uintlen_t c = hcell % gravmire_w;
    for (auto &dir : gravmire_dirs) { // down , up , right , left
      const int nr = int(r) + dir[0];
      const int nc = int(c) + dir[1];
      if (nr < 0 || nc < 0 || nr >= int(gravmire_h) || nc >= int(gravmire_w))
        continue;
      const uintlen_t nxt = uintlen_t(nr) * gravmire_w + uintlen_t(nc);
      if (d[nxt] == gravmire_inf || d[nxt] >= best_d)
        continue;
      best_d = d[nxt];
      best = nxt;
      best_dr = dir[0];
      best_dc = dir[1];
    }
    if ((best_dr != 0 || best_dc != 0) && hop(r, c, best_dr, best_dc) == 3)
      return; // the wraith balks at the deep bog
    hr = int(best / gravmire_w);
    hc = int(best % gravmire_w);
    if (best == uintlen_t(wr) * gravmire_w + uintlen_t(wc))
      outcome = 'C';
  }
  void key(char k) {
    if (k == 'p') {
      route = !route;
      return;
    }
    if (k == 'c') {
      cost = !cost;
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
      const int nr = wr + dr;
      const int nc = wc + dc;
      if (nr < 0 || nc < 0 || nr >= int(gravmire_h) || nc >= int(gravmire_w))
        return;
      if (grid[uintlen_t(nr)][uintlen_t(nc)] == '#')
        return;
      if (nr == hr && nc == hc) {
        wr = nr;
        wc = nc;
        outcome = 'C';
        ++moves;
        return;
      }
      wr = nr;
      wc = nc;
      const uintlen_t cell = uintlen_t(nr) * gravmire_w + uintlen_t(nc);
      if (!seen[cell]) {
        seen[cell] = 1;
        ++trail_count;
      }
      turn += gravmire_height(grid[uintlen_t(nr)][uintlen_t(nc)]);
      if (grid[uintlen_t(nr)][uintlen_t(nc)] == 'F') {
        grid[uintlen_t(nr)][uintlen_t(nc)] = '.';
        ++flies;
        ++moves;
        wraith_reply(moves);
        return;
      }
      if (grid[uintlen_t(nr)][uintlen_t(nc)] == 'E' && flies == 3) {
        outcome = 'W';
        ++moves;
        return;
      }
      ++moves;
      wraith_reply(moves);
      return;
    }
    if (k == 'x') {
      if (ddr == 0 && ddc == 0)
        return;
      const int nr = wr + ddr;
      const int nc = wc + ddc;
      if (nr < 0 || nc < 0 || nr >= int(gravmire_h) || nc >= int(gravmire_w))
        return;
      char &tile = grid[uintlen_t(nr)][uintlen_t(nc)];
      if (tile == '~')
        tile = ',';
      else if (tile == ',')
        tile = '.';
      else
        return;
    }
  }
  std::string digest() const {
    std::string out = "[D] m";
    out += std::to_string(unsigned(wr));
    out += ',';
    out += std::to_string(unsigned(wc));
    out += " W";
    out += std::to_string(unsigned(hr));
    out += ',';
    out += std::to_string(unsigned(hc));
    out += " F";
    out += std::to_string(unsigned(flies));
    out += " T";
    out += std::to_string(unsigned(trail_count));
    out += " x";
    out += dkey;
    out += " g";
    out += std::to_string(unsigned(turn));
    out += " o";
    out += std::to_string(unsigned(route ? 1u : 0u));
    out += std::to_string(unsigned(cost ? 1u : 0u));
    out += " c";
    out += outcome;
    return out;
  }
};

} // namespace gravmire_detail

// >= 1000 deterministic seeded checks : the lib dijkstra vs a
// Bellman-Ford oracle on random weighted mazes , plus random key
// scripts replayed through the real app and the independent model .
inline int run_gravmire_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  using namespace gravmire_detail;
  uint64_t state = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks = 0;
  uintlen_t fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 1000;
  // arm A : the lib dijkstra vs a Bellman-Ford oracle on random mazes
  for (uintlen_t round = 0; round < rounds; ++round) {
    constexpr uintlen_t fw = 8, fh = 6;
    std::array<std::string, fh> grid{};
    for (uintlen_t row = 0; row < fh; ++row)
      for (uintlen_t col = 0; col < fw; ++col) {
        const uintlen_t pick = uintlen_t(gravmire_next(state) % 7);
        grid[row] += pick == 0 ? '#' : pick <= 2 ? ',' : pick == 3 ? '~' : '.';
      }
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
        for (auto &dir : gravmire_dirs) {
          const int nr = int(row) + dir[0];
          const int nc = int(col) + dir[1];
          if (nr < 0 || nc < 0 || nr >= int(fh) || nc >= int(fw))
            continue;
          if (grid[uintlen_t(nr)][uintlen_t(nc)] != '#')
            rows[self].push_back(uintlen_t(nr) * fw + uintlen_t(nc));
        }
      }
    const traversal_result_t<> forest = make_basic_forest(rows);
    std::vector<uintlen_t> weights(forest.edge_count(), 1);
    {
      auto eids = forest.edge_range();
      for (uintlen_t node = 0; node < forest.node_count(); ++node)
        for (auto eid : eids[node]) {
          const uintlen_t w =
              std::max(gravmire_height(grid[node / fw][node % fw]),
                       gravmire_height(grid[eid.to / fw][eid.to % fw]));
          weights[eid.index] = w;
        }
    }
    const uintlen_t seed_cell = uintlen_t(gravmire_next(state) % (fw * fh));
    std::vector<uintlen_t> parent, dist;
    gravmire_dijkstra(forest, weights, seed_cell, parent, dist);
    // the oracle : Bellman-Ford over the same weights
    std::vector<uintlen_t> mine(fw * fh, gravmire_inf);
    mine[seed_cell] = 0;
    auto fuzz_eids = forest.edge_range();
    bool again = true;
    while (again) {
      again = false;
      for (uintlen_t node = 0; node < fw * fh; ++node) {
        if (mine[node] == gravmire_inf)
          continue;
        for (auto eid : fuzz_eids[node]) {
          const uintlen_t cand = mine[node] + weights[eid.index];
          if (cand < mine[eid.to]) {
            mine[eid.to] = cand;
            again = true;
          }
        }
      }
    }
    for (uintlen_t idx = 0; idx < fw * fh; ++idx) {
      ++checks;
      if (mine[idx] != dist[idx])
        ++fails;
      if (mine[idx] != gravmire_inf && idx != seed_cell) {
        // the parent chain must be a real min-cost predecessor arc
        uintlen_t pw = gravmire_inf;
        bool arc = false;
        for (auto eid : fuzz_eids[parent[idx]]) {
          if (eid.to != idx)
            continue;
          arc = true;
          pw = std::min(pw, weights[eid.index]);
        }
        ++checks;
        if (!arc || mine[parent[idx]] == gravmire_inf ||
            mine[parent[idx]] + pw != mine[idx])
          ++fails;
      }
    }
  }
  // arm B : random key scripts through the real app vs the model
  const std::string key_bag = "wasdwasdpcctxrhud";
  for (uintlen_t round = 0; round < rounds; ++round) {
    gravmire_model_t model;
    model.load();
    std::string script;
    const uintlen_t len = uintlen_t(6 + gravmire_next(state) % 25);
    for (uintlen_t idx = 0; idx < len; ++idx)
      script += key_bag[uintlen_t(gravmire_next(state) % key_bag.size())];
    tui_app_t app = make_gravmire_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 3, frames);
    for (char k : script)
      model.key(k);
    ++checks;
    if (gravmire_last_digest(frames) != model.digest())
      ++fails;
    const char *why = "";
    ++checks;
    if (!gravmire_audit_frames(frames, uintlen_t(script.size() + 3), why))
      ++fails;
  }
  std::printf("gravmire self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(fails);
}

// 20+ hand-pinned deterministic facts : the dijkstra cost field , the
// weighted chase , and the input-driven transitions ( scripts drive
// frames ) .
inline bool run_gravmire_facts() noexcept {
  using namespace gravmire_detail;
  int total = 0;
  int failed = 0;
  auto fact = [&](bool ok, const char *desc) {
    ++total;
    failed += !ok;
    std::printf("gravmire: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  };

  std::array<std::string, gravmire_h> grid{};
  for (uintlen_t row = 0; row < gravmire_h; ++row)
    grid[row] = gravmire_arena[row];
  const traversal_result_t<> forest = gravmire_make_forest(grid);
  const std::vector<uintlen_t> weights = gravmire_make_weights(grid, forest);
  fact(forest.is_graph(), "the bog CSR is a graph (108 cells)");
  fact(forest.node_count() == gravmire_n,
       "node count is 108 (9x12 grid , rock rides as isolated nodes)");
  uintlen_t floors = 0;
  for (uintlen_t row = 0; row < gravmire_h; ++row)
    for (uintlen_t col = 0; col < gravmire_w; ++col)
      floors += gravmire_floor(grid[row][col]);
  fact(floors == 55 && forest.edge_count() == 134,
       "55 floor cells , 67 shared tunnels , 134 mirrored arcs");
  {
    uintlen_t mism = 0;
    auto fact_eids = forest.edge_range();
    for (uintlen_t node = 0; node < forest.node_count(); ++node)
      for (auto eid : fact_eids[node]) {
        const uintlen_t want = std::max(
            gravmire_height(grid[node / gravmire_w][node % gravmire_w]),
            gravmire_height(grid[eid.to / gravmire_w][eid.to % gravmire_w]));
        mism += weights[eid.index] != want;
      }
    fact(mism == 0, "every arc weight is max ( endpoint heights )");
  }
  std::vector<uintlen_t> parent, dist;
  gravmire_dijkstra(forest, weights, 1 * gravmire_w + 1, parent, dist);
  fact(dist[1 * gravmire_w + 1] == 0, "the wisp 's seat sits at cost 0");
  fact(dist[5 * gravmire_w + 1] == 6,
       "the wraith 's den sits at cost 6 ( the opening gap )");
  fact(dist[7 * gravmire_w + 10] == 23,
       "the exit costs 23 from the wisp ( the south-east run )");
  fact(dist[3 * gravmire_w + 9] == 18,
       "emberfly 1 ( the mid-east seat ) costs 18");
  fact(dist[5 * gravmire_w + 8] == 19,
       "emberfly 2 ( the south pocket ) costs 19");
  fact(dist[1 * gravmire_w + 10] == 16,
       "emberfly 3 ( the north-east perch ) costs 16");
  fact(parent[5 * gravmire_w + 8] == 5 * gravmire_w + 7,
       "the dijkstra tree drips into emberfly 2 from (5,7)");
  fact(parent[7 * gravmire_w + 10] == 7 * gravmire_w + 9,
       "the dijkstra tree drips into the exit from (7,9)");
  fact(parent[5 * gravmire_w + 1] == 4 * gravmire_w + 1,
       "the tree reaches the wraith 's den down the west shaft (4,1)");
  uintlen_t vis = 0;
  for (uintlen_t idx = 0; idx < gravmire_n; ++idx)
    vis += dist[idx] != gravmire_inf;
  fact(vis == 55, "the wisp field reaches all 55 floor cells");
  fact(dist[1 * gravmire_w + 5] == 7 && dist[3 * gravmire_w + 5] == 10,
       "the bog pinch (1,5) at 7 beats the row-3 detour (3,5) at 10 "
       "( crossing the bog IS worth it here )");
  {
    // the row-3 lane field : a second fresh dijkstra from another seat
    std::vector<uintlen_t> p2, d2;
    gravmire_dijkstra(forest, weights, 3 * gravmire_w + 1, p2, d2);
    fact(d2[3 * gravmire_w + 9] == 15 && d2[1 * gravmire_w + 10] == 16,
         "seeded at (3,1) : fly 1 costs 15 , the shelf fly 16");
    fact(d2[7 * gravmire_w + 10] == 20,
         "seeded at (3,1) : the exit costs 20 ( the lane beats the shelf )");
  }
  {
    // the chase trace : one key per step , the wraith re-descends the
    // fresh lib dijkstra field after every second keypress ( the mass )
    tui_app_t app = make_gravmire_app();
    std::string frames;
    tui_host_t::run_scripted(app, "s", 0, frames);
    fact(gravmire_last_digest(frames) == "[D] m2,1 W5,1 F0 T2 xs g1 o00 cp",
         "a single 's' : the wisp slogs to (2,1) , the wraith holds ( mass )");
  }
  {
    tui_app_t app = make_gravmire_app();
    std::string frames;
    tui_host_t::run_scripted(app, "d", 0, frames);
    fact(gravmire_last_digest(frames) == "[D] m1,2 W5,1 F0 T2 xd g1 o00 cp",
         "a single 'd' : the wisp sidesteps east , the wraith holds");
  }
  {
    tui_app_t app = make_gravmire_app();
    std::string frames;
    tui_host_t::run_scripted(app, "a", 0, frames);
    fact(gravmire_last_digest(frames) == "[D] m1,1 W5,1 F0 T1 xa g0 o00 cp",
         "a blocked 'a' : position held , clock held ( a free stall )");
  }
  {
    tui_app_t app = make_gravmire_app();
    std::string frames;
    tui_host_t::run_scripted(app, "ssdddd", 0, frames);
    const std::string got = gravmire_last_digest(frames);
    fact(got == "[D] m3,5 W3,2 F0 T7 xd g8 o00 cp",
         "script ssdddd : the wraith 's three replies climb to (3,2)");
  }
  {
    // the dry : the facing peat bakes into moss and the field re-weighs
    gravmire_state_t st;
    gravmire_load_arena(st);
    gravmire_apply_key(st, 'a'); // face west ( rock -- nothing to dry )
    gravmire_apply_key(st, 'x');
    fact(st.msg == "no mire there to dry",
         "'x' facing rock flashes 'no mire there to dry'");
    gravmire_apply_key(st, 's'); // now facing (3,1) peat
    gravmire_apply_key(st, 'x');
    fact(st.grid[3][1] == '.',
         "'s','x' bakes the facing peat into moss at (3,1)");
    gravmire_state_t fresh;
    gravmire_load_arena(fresh);
    gravmire_apply_key(fresh, 'x');
    fact(fresh.msg == "dry where ? move once to face the mire",
         "'x' with no facing yet flashes 'dry where ?'");
  }
  {
    // the dry re-weighs the field without touching the topology
    gravmire_state_t st;
    gravmire_load_arena(st);
    gravmire_apply_key(st, 's');
    gravmire_apply_key(st, 'x'); // (3,1) peat -> moss
    const traversal_result_t<> dried = gravmire_make_forest(st.grid);
    const std::vector<uintlen_t> w2 = gravmire_make_weights(st.grid, dried);
    std::vector<uintlen_t> p2, d2;
    gravmire_dijkstra(dried, w2, 1 * gravmire_w + 1, p2, d2);
    fact(d2[7 * gravmire_w + 10] == 21,
         "drying one peat tile drops the exit cost 23 -> 21 ( the re-weigh )");
    fact(dried.edge_count() == forest.edge_count(),
         "drying re-weighs but never rewires ( the arc count holds )");
  }
  {
    // the overlays : the digest bits flip and the overlays diverge
    tui_app_t app = make_gravmire_app();
    std::string frames;
    tui_host_t::run_scripted(app, "pc", 0, frames);
    fact(gravmire_last_digest(frames) == "[D] m1,1 W5,1 F0 T1 x- g0 o11 cp",
         "'p' then 'c' lights both overlays ( digest o11)");
    tui_app_t app2 = make_gravmire_app();
    std::string frames2;
    tui_host_t::run_scripted(app2, "pcp", 0, frames2);
    fact(gravmire_last_digest(frames2) == "[D] m1,1 W5,1 F0 T1 x- g0 o01 cp",
         "'p','c','p' toggles the route overlay back off ( o01)");
  }
  {
    // three DIFFERENT scripts render DIFFERENT frames
    tui_app_t app_a = make_gravmire_app();
    tui_app_t app_b = make_gravmire_app();
    tui_app_t app_c = make_gravmire_app();
    std::string fa, fb, fc;
    tui_host_t::run_scripted(app_a, "s", 2, fa);
    tui_host_t::run_scripted(app_b, "d", 2, fb);
    tui_host_t::run_scripted(app_c, "w", 2, fc);
    fact(fa != fb && fb != fc && fa != fc,
         "scripts s / d / w render three different frame streams");
    tui_app_t app_d = make_gravmire_app();
    tui_app_t app_e = make_gravmire_app();
    std::string fd, fe;
    tui_host_t::run_scripted(app_d, "p", 2, fd);
    tui_host_t::run_scripted(app_e, "c", 2, fe);
    fact(fd != fe, "script p vs script c differ ( the overlays diverge)");
    tui_app_t app_f = make_gravmire_app();
    tui_app_t app_g = make_gravmire_app();
    std::string ff, fg;
    tui_host_t::run_scripted(app_f, "sdxx", 2, ff);
    tui_host_t::run_scripted(app_g, "dsxx", 2, fg);
    fact(ff != fg, "script sdxx vs dsxx differ ( the dry facing diverges)");
  }
  {
    // determinism : the same script renders byte-identical frames
    tui_app_t app_a = make_gravmire_app();
    tui_app_t app_b = make_gravmire_app();
    std::string frames_a, frames_b;
    tui_host_t::run_scripted(app_a, "sdpctx", 4, frames_a);
    tui_host_t::run_scripted(app_b, "sdpctx", 4, frames_b);
    fact(frames_a == frames_b,
         "the same script twice renders byte-identical frame streams");
    const char *why = "";
    fact(gravmire_audit_frames(frames_a, 10, why),
         "the 10-frame stream audits clean (24x80 , CSI-clean , prefix)");
  }
  {
    // the idle frames : empty input still renders a settled frame
    tui_app_t app = make_gravmire_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app, "", 5, frames);
    fact(steps == 5 && frames.size() == 5 * gravmire_frame_bytes,
         "an empty script with settle 5 renders 5 idle frames");
    const std::string first = frames.substr(0, gravmire_frame_bytes);
    fact(first != frames.substr(3 * gravmire_frame_bytes),
         "idle frames animate ( the pulse char turns) but the digest holds");
    fact(gravmire_last_digest(frames) == "[D] m1,1 W5,1 F0 T1 x- g0 o00 cp",
         "5 idle ticks leave the state untouched");
  }
  {
    // the reset key restores the opening digest
    tui_app_t app = make_gravmire_app();
    std::string frames;
    tui_host_t::run_scripted(app, "sdds", 0, frames);
    std::string frames2;
    tui_host_t::run_scripted(app, "r", 0, frames2);
    fact(gravmire_last_digest(frames2) == "[D] m1,1 W5,1 F0 T1 x- g0 o00 cp",
         "'r' after four moves restores the opening digest");
  }
  {
    // the full arcade win : the shelf run , the bog curtain , the pocket
    tui_app_t app = make_gravmire_app();
    std::string frames;
    tui_host_t::run_scripted(app, "dddddddddssaaassdddss", 3, frames);
    const std::string got = gravmire_last_digest(frames);
    fact(got == "[D] m7,10 W3,6 F3 T22 xs g32 o00 cW",
         "the 21-key win script : 3 flies , escaped at turn 32");
    bool banner = false;
    for (uintlen_t frame = 0; frame + gravmire_frame_bytes <= frames.size();
         frame += gravmire_frame_bytes)
      banner = banner || frames.find("ALL EMBERFLIES LIT", frame + 7) <
                             frame + gravmire_frame_bytes;
    fact(banner, "the win frames carry the ALL EMBERFLIES LIT banner");
  }
  {
    // the caught face : diving down the west shaft into the den
    tui_app_t app = make_gravmire_app();
    std::string frames;
    tui_host_t::run_scripted(app, "ssss", 3, frames);
    const std::string got = gravmire_last_digest(frames);
    fact(got == "[D] m4,1 W4,1 F0 T3 xs g3 o00 cC",
         "the 4-key blunder script ends CAUGHT on the den 's mouth");
  }
  {
    // the balk : the wraith 's own best arc weighs 3 ( the deep bog at
    // (3,7) ) , so the reply is skipped and the wisp banks an exchange
    gravmire_state_t st;
    gravmire_load_arena(st);
    const char *balk_script = "dddddddddssaaass";
    for (const char *p = balk_script; *p; ++p)
      gravmire_apply_key(st, *p);
    fact(st.msg == "the wraith balks at the deep bog -- you gain an exchange",
         "the wraith 's best arc weighs 3 : the reply balks at the bog");
    fact(st.wraith_r == 3 && st.wraith_c == 6,
         "the stalled wraith holds (3,6) while the wisp banks the exchange");
  }
  {
    // the end-to-end piped face : the capture ends in the goodbye frame
    // ( a fresh host per ride : the host 's stop flags stay set after
    // a shutdown , so a second ride on the same host would idle both
    // threads -- one host , one piped drive )
    tui_host_t host_a;
    tui_app_t app = make_gravmire_app();
    std::string capture;
    host_a.run_piped(app, "sdq", 2, capture);
    tui_host_t host_b;
    tui_app_t app2 = make_gravmire_app();
    std::string capture2;
    host_b.run_piped(app2, "pq", 2, capture2);
    const bool whole_frames = capture.size() >= gravmire_frame_bytes &&
                              capture2.size() >= gravmire_frame_bytes;
    fact(whole_frames,
         "run_piped captures whole frames end-to-end (both queues live)");
    const std::string tail1 =
        whole_frames ? capture.substr(capture.size() - gravmire_frame_bytes)
                     : std::string();
    const std::string tail2 =
        whole_frames ? capture2.substr(capture2.size() - gravmire_frame_bytes)
                     : std::string();
    fact(whole_frames && tail1.compare(0, 7, "\x1b[2J\x1b[H") == 0 &&
             tail1.find("GRAVMIRE closed") != std::string::npos,
         "the piped capture ends in the whole GRAVMIRE goodbye frame");
    fact(whole_frames && tail1.compare(0, 87, tail2, 0, 87) == 0,
         "both piped scripts end on the same goodbye title line "
         "(clear + 80 cols , byte one )");
  }
  {
    tui_app_t app = make_gravmire_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app, "dq", 0, frames);
    fact(steps == 1,
         "'q' quits on the first step (the goodbye frame is the last)");
  }
  std::printf("gravmire: %d facts, %d failed\n", total, failed);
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
inline int run_test_graph_users_tui_inter_agent_a_usage_gravmire(int argc,
                                                                 char **argv) {
  (void)argc;
  (void)argv;
  // ( 0 , 0 ) = the entry 's own defaults ( the rounds count + the golden seed
  // ) .
  return run_gravmire_selffuzz(0, 0);
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_a_gravmire_FILE_
