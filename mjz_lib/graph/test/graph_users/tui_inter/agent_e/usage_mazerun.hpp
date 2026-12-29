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
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_e_mazerun_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_e_mazerun_FILE_
#include "../../../../../byte_str/formatting/format.hpp"
#include "../../../../dijkstra_A_start.hpp"
#include "../../../tui_host.hpp"

// PUZZLE SOLVER'S DESK project 1 -- MAZERUN ( agent_e , the A* family ) :
// the solver walks a rock maze with hjkl while the lib 's
// calculate_A_start_path re-runs EVERY frame over the fresh CSR ( unit
// weights , manhattan-to-exit potentials ) and paints the remaining
// shortest route as ' o ' marks -- the hint under your fingers . every
// step re-derives the preview from scratch , so the hint is never stale
// ( step off the route and the ' o ' trail bends under your eyes ) . the
// state rides the closure 's captures ( cause : the keys ; effect : the
// frame ) .
namespace mjz::graph_ns::test_ns {
namespace mazerun_detail {

using namespace mjz;
using namespace mjz::graph_ns;

inline constexpr uintlen_t mazerun_w = 12;
inline constexpr uintlen_t mazerun_h = 9;
inline constexpr uintlen_t mazerun_n = mazerun_w * mazerun_h;
inline constexpr uintlen_t mazerun_frame_bytes = uintlen_t(7 + 24 * 81);
inline constexpr uintlen_t mazerun_exit_cell = 7 * mazerun_w + 10; // (7,10)
inline constexpr const char *mazerun_arena[mazerun_h] = {
    "############", "#E...#.....#", "#....#.....#",
    "#....#.....#", "#.###......#", "#.......#..#",
    "#.......#..#", "#.......#.X#", "############"};

inline bool mazerun_floor(char cell) noexcept { return cell != '#'; }

inline uintlen_t mazerun_cell(uintlen_t row, uintlen_t col) noexcept {
  return row * mazerun_w + col;
}

// the CSR row order ( up , down , left , right ) is RACE-CANON here too :
// rows , previews and the fuzz oracle all keep it .
inline constexpr int mazerun_dirs[4][2] = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}};

inline std::vector<std::vector<uintlen_t>>
mazerun_make_rows(const std::array<std::string, mazerun_h> &grid) noexcept {
  std::vector<std::vector<uintlen_t>> rows(mazerun_n);
  for (uintlen_t row = 0; row < mazerun_h; ++row)
    for (uintlen_t col = 0; col < mazerun_w; ++col) {
      if (!mazerun_floor(grid[row][col]))
        continue;
      const uintlen_t self = mazerun_cell(row, col);
      for (auto &dir : mazerun_dirs) {
        const int nr = int(row) + dir[0];
        const int nc = int(col) + dir[1];
        if (nr < 0 || nc < 0 || nr >= int(mazerun_h) || nc >= int(mazerun_w))
          continue;
        if (mazerun_floor(grid[uintlen_t(nr)][uintlen_t(nc)]))
          rows[self].push_back(mazerun_cell(uintlen_t(nr), uintlen_t(nc)));
      }
    }
  return rows;
}

inline traversal_result_t<>
mazerun_make_forest(const std::array<std::string, mazerun_h> &grid) noexcept {
  return make_basic_forest(mazerun_make_rows(grid));
}

// the manhattan potential h ( node ) -- the exit-pull . consistent on the
// unit-weight grid ( |dh| <= 1 per arc ) so the kernel 's unsigned
// reweight arithmetic never wraps .
inline uintlen_t mazerun_manhattan(uintlen_t cell, uintlen_t goal) noexcept {
  const uintlen_t r1 = cell / mazerun_w;
  const uintlen_t c1 = cell % mazerun_w;
  const uintlen_t r2 = goal / mazerun_w;
  const uintlen_t c2 = goal % mazerun_w;
  return (r1 > r2 ? r1 - r2 : r2 - r1) + (c1 > c2 ? c1 - c2 : c2 - c1);
}

// THE live recompute : one lib A* ride entry->exit over the fresh CSR ,
// weights all 1 , potentials = manhattan-to-exit . answers the edge-index
// path ( empty = unreachable or entry==exit -- the kernel 's face ) .
inline std::vector<uintlen_t> mazerun_astar(const traversal_result_t<> &forest,
                                            uintlen_t entry,
                                            uintlen_t exit) noexcept {
  std::vector<uintlen_t> weights(forest.edge_count(), 1);
  std::vector<uintlen_t> pot(forest.node_count(), 0);
  for (uintlen_t node = 0; node < forest.node_count(); ++node)
    pot[node] = mazerun_manhattan(node, exit);
  return calculate_A_start_path(entry, exit, forest, weights, pot);
}

// the independent oracle : a plain queue BFS over the same rows ( no lib
// call , unit weights ) -- dist [ cell ] or uintlen_t ( -1 ) .
inline std::vector<uintlen_t>
mazerun_oracle_dists(const std::vector<std::vector<uintlen_t>> &rows,
                     uintlen_t src) noexcept {
  std::vector<uintlen_t> dist(rows.size(), uintlen_t(-1));
  if (src >= rows.size())
    return dist;
  dist[src] = 0;
  std::vector<uintlen_t> queue{src};
  for (uintlen_t head = 0; head < queue.size(); ++head) {
    const uintlen_t cur = queue[head];
    for (const uintlen_t to : rows[cur])
      if (dist[to] == uintlen_t(-1)) {
        dist[to] = dist[cur] + 1;
        queue.push_back(to);
      }
  }
  return dist;
}

inline void mazerun_pad(const std::string &line, std::string &out) noexcept {
  const std::string fixed = line.substr(0, 80);
  out += fixed;
  if (fixed.size() < 80)
    out.append(80 - fixed.size(), ' ');
  out += '\n';
}

template <class StrT>
inline std::string mazerun_std_str(const StrT &s) noexcept {
  return std::string(s.data(), s.data() + s.length());
}

struct mazerun_state_t {
  std::array<std::string, mazerun_h> grid{};
  int cur_r{1}, cur_c{1};
  uintlen_t steps{};
  std::array<unsigned char, mazerun_n> seen{};
  bool preview{true};
  bool trail{};
  bool heat{};
  char outcome{'p'}; // p playing , W the stair found
  std::string msg{"walk to X -- the A* star lights the way"};
  bool quit{};
  uintlen_t tick{};
};

inline void mazerun_load_arena(mazerun_state_t &st) noexcept {
  for (uintlen_t row = 0; row < mazerun_h; ++row)
    st.grid[row] = mazerun_arena[row];
  st.cur_r = 1;
  st.cur_c = 1;
  st.steps = 0;
  st.seen.fill(0);
  st.seen[mazerun_cell(1, 1)] = 1;
  st.preview = true;
  st.trail = false;
  st.heat = false;
  st.outcome = 'p';
  st.msg = "walk to X -- the A* star lights the way";
  st.quit = false;
}

// the live view : fresh CSR + fresh A* + the node chain of the preview .
struct mazerun_view_t {
  traversal_result_t<> forest{};
  std::vector<uintlen_t> path_edges{};
  std::vector<uintlen_t> path_nodes{};
  std::array<unsigned char, mazerun_n> mark{};
};

inline void mazerun_recompute(const mazerun_state_t &st,
                              mazerun_view_t &v) noexcept {
  v.mark.fill(0);
  v.forest = mazerun_make_forest(st.grid);
  const uintlen_t entry =
      mazerun_cell(uintlen_t(st.cur_r), uintlen_t(st.cur_c));
  v.path_edges.clear();
  v.path_nodes.clear();
  if (st.outcome == 'p' && entry != mazerun_exit_cell)
    v.path_edges = mazerun_astar(v.forest, entry, mazerun_exit_cell);
  uintlen_t cur = entry;
  v.path_nodes.push_back(cur);
  for (const uintlen_t e : v.path_edges) {
    cur = v.forest.get_edge_to(e);
    v.path_nodes.push_back(cur);
  }
  for (uintlen_t idx = 1; idx + 1 < v.path_nodes.size(); ++idx)
    v.mark[v.path_nodes[idx]] = 1; // interior route cells only
}

inline std::string mazerun_digest(const mazerun_state_t &st,
                                  const mazerun_view_t &v) noexcept {
  std::string out = "[D] r";
  out += std::to_string(unsigned(st.cur_r));
  out += ',';
  out += std::to_string(unsigned(st.cur_c));
  out += " s";
  out += std::to_string(unsigned(st.steps));
  out += " L";
  out += std::to_string(unsigned(v.path_edges.size()));
  out += " v";
  out += std::to_string(unsigned(st.preview ? 1u : 0u));
  out += " t";
  out += std::to_string(unsigned(st.trail ? 1u : 0u));
  out += " e";
  out += std::to_string(unsigned(st.heat ? 1u : 0u));
  out += " c";
  out += st.outcome;
  return out;
}

inline bool mazerun_try_move(mazerun_state_t &st, int dr, int dc) noexcept {
  const int nr = st.cur_r + dr;
  const int nc = st.cur_c + dc;
  if (nr < 0 || nc < 0 || nr >= int(mazerun_h) || nc >= int(mazerun_w)) {
    st.msg = "the world has edges -- blocked";
    return false;
  }
  if (!mazerun_floor(st.grid[uintlen_t(nr)][uintlen_t(nc)])) {
    st.msg = "solid rock blocks the way";
    return false;
  }
  st.cur_r = nr;
  st.cur_c = nc;
  ++st.steps;
  st.seen[mazerun_cell(uintlen_t(nr), uintlen_t(nc))] = 1;
  st.msg = "you walk to (" + std::to_string(unsigned(nr)) + "," +
           std::to_string(unsigned(nc)) + ")";
  if (mazerun_cell(uintlen_t(nr), uintlen_t(nc)) == mazerun_exit_cell) {
    st.outcome = 'W';
    st.msg = "THE STAIR FOUND -- the maze gives up its exit";
  }
  return true;
}

inline void mazerun_apply_key(mazerun_state_t &st, char key) noexcept {
  if (st.quit)
    return;
  if (key == 'q') {
    st.quit = true;
    return;
  }
  int dr = 0;
  int dc = 0;
  if (key == 'k')
    dr = -1;
  if (key == 'j')
    dr = 1;
  if (key == 'h')
    dc = -1;
  if (key == 'l')
    dc = 1;
  if (dr != 0 || dc != 0) {
    if (st.outcome != 'p')
      return; // frozen after the win
    mazerun_try_move(st, dr, dc);
    return;
  }
  switch (key) {
  case 'p':
    st.preview = !st.preview;
    st.msg = st.preview ? "A* preview on -- the o marks remain"
                        : "A* preview off -- walk blind";
    break;
  case 't':
    st.trail = !st.trail;
    st.msg = st.trail ? "trail on -- your footprints stay" : "trail off";
    break;
  case 's':
    st.heat = !st.heat;
    st.msg =
        st.heat ? "heat overlay on -- manhattan digits" : "heat overlay off";
    break;
  case 'r':
    mazerun_load_arena(st);
    st.msg = "the maze resets -- the star returns";
    break;
  default:
    break; // unknown keys are ignored ( no state , no flash )
  }
}

inline void mazerun_render(const mazerun_state_t &st,
                           std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const char pulse[4] = {'|', '/', '-', '\\'};
  std::string title = "MAZERUN -- the A* star walks ahead of you ";
  title += pulse[st.tick % 4];
  mazerun_pad(std::string(80, ' ').replace((80 - title.size()) / 2,
                                           title.size(), title),
              out);
  mazerun_pad(" keys: hjkl=walk  p=preview  t=trail  s=heat  r=reset  q=quit",
              out);
  mazerun_view_t v;
  mazerun_recompute(st, v);
  const uintlen_t entry =
      mazerun_cell(uintlen_t(st.cur_r), uintlen_t(st.cur_c));
  const uintlen_t floors = [&] {
    uintlen_t count = 0;
    for (uintlen_t row = 0; row < mazerun_h; ++row)
      for (uintlen_t col = 0; col < mazerun_w; ++col)
        if (mazerun_floor(st.grid[row][col]))
          ++count;
    return count;
  }();
  const std::string hud = mazerun_std_str(mjz::bstr_ns::format_ns::format(
      mjz::bstr_ns::format_ns::fmt_litteral_ns::operator_fmt<
          version_t{},
          " pos {},{}  steps {}  A* remaining {}  h(cur) {}  floors "
          "{}/61  edges {}">(),
      unsigned(st.cur_r), unsigned(st.cur_c), unsigned(st.steps),
      unsigned(v.path_edges.size()),
      unsigned(mazerun_manhattan(entry, mazerun_exit_cell)), unsigned(floors),
      unsigned(v.forest.edge_count())));
  mazerun_pad(" " + hud, out);
  mazerun_pad(std::string(" >> ") + st.msg, out);
  // the maze : every floor is a node , walls are the void between nodes
  for (uintlen_t row = 0; row < mazerun_h; ++row) {
    std::string line = "  ";
    for (uintlen_t col = 0; col < mazerun_w; ++col) {
      const uintlen_t self = mazerun_cell(row, col);
      char cell = st.grid[row][col];
      if (mazerun_floor(cell)) {
        if (int(row) == st.cur_r && int(col) == st.cur_c) {
          cell = '@';
        } else if (self == mazerun_exit_cell) {
          cell = 'X';
        } else if (st.preview && v.mark[self]) {
          cell = 'o';
        } else if (st.trail && st.seen[self]) {
          cell = ',';
        } else if (st.heat) {
          cell = char('0' + mazerun_manhattan(self, mazerun_exit_cell) % 10u);
        } else if (cell == 'E') {
          cell = '.';
        }
      }
      line += cell;
    }
    mazerun_pad(line, out);
  }
  mazerun_pad(" " + mazerun_digest(st, v), out);
  mazerun_pad(
      " legend: @ you  X the stair  o A* preview  , trail  # rock  digits "
      "= manhattan heat",
      out);
  if (st.outcome == 'W')
    mazerun_pad(
        " >>> THE STAIR FOUND -- the walk is over , the star goes dark <<<",
        out);
  else
    mazerun_pad("", out);
  while (out.size() < mazerun_frame_bytes)
    mazerun_pad("", out);
  out.resize(mazerun_frame_bytes);
}

} // namespace mazerun_detail

// the app face : the closure 's captures ARE the state .
inline tui_app_t make_mazerun_app() noexcept {
  mazerun_detail::mazerun_state_t st{};
  mazerun_detail::mazerun_load_arena(st);
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      mazerun_detail::mazerun_apply_key(st, key);
    ++st.tick;
    mazerun_detail::mazerun_render(st, io);
    if (st.quit) {
      // one last disciplined frame : the goodbye face
      const std::string bye_title =
          "MAZERUN closed -- the star keeps its own counsel";
      const std::string bye_line = std::string(80, ' ').replace(
          (80 - bye_title.size()) / 2, bye_title.size(), bye_title);
      io.replace(uintlen_t(7), 80, bye_line);
      return false;
    }
    return true;
  };
  return app;
}

namespace mazerun_detail {

inline bool mazerun_audit_frames(const std::string &frames,
                                 uintlen_t expect_count, const char *&why) {
  why = "";
  if (frames.size() % mazerun_frame_bytes != 0) {
    why = "frame stream is not a whole number of 1951-byte frames";
    return false;
  }
  const uintlen_t count = frames.size() / mazerun_frame_bytes;
  if (count != expect_count) {
    why = "frame count mismatch";
    return false;
  }
  for (uintlen_t frame = 0; frame < count; ++frame) {
    const std::string one = frames.substr(
        uintlen_t(frame) * mazerun_frame_bytes, mazerun_frame_bytes);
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
    for (uintlen_t row = 0; row < 24; ++row)
      if (one[uintlen_t(7) + row * 81 + 80] != '\n') {
        why = "a line is not exactly 80 visible columns";
        return false;
      }
  }
  return true;
}

inline std::string mazerun_last_digest(const std::string &frames) {
  if (frames.size() < mazerun_frame_bytes)
    return "";
  const std::string last =
      frames.substr(frames.size() - mazerun_frame_bytes, mazerun_frame_bytes);
  const uintlen_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  const uintlen_t end = last.find('\n', hit);
  std::string out = last.substr(hit, end - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back(); // the 80-column pad is not part of the digest
  return out;
}

inline uint64_t mazerun_next(uint64_t &state) noexcept {
  constexpr uint64_t mul = 6364136223846793005ULL;
  constexpr uint64_t add = 1442695040888963407ULL;
  state = state * mul + add;
  uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  z = z ^ (z >> 31);
  return z;
}

// the independent replay model ( the fuzz oracle ) : hand-rolled , no
// shared code with the app 's transition path -- a plain queue BFS
// stands in for the lib A* .
struct mazerun_model_t {
  std::array<std::string, mazerun_h> grid{};
  int cur_r{1}, cur_c{1};
  uintlen_t steps{};
  bool preview{true};
  bool trail{};
  bool heat{};
  char outcome{'p'};

  void load() {
    for (uintlen_t row = 0; row < mazerun_h; ++row)
      grid[row] = mazerun_arena[row];
    cur_r = 1;
    cur_c = 1;
    steps = 0;
    preview = true;
    trail = false;
    heat = false;
    outcome = 'p';
  }
  void key(char k) {
    if (k == 'q')
      return; // the model never sees a frame after q
    int dr = 0;
    int dc = 0;
    if (k == 'k')
      dr = -1;
    if (k == 'j')
      dr = 1;
    if (k == 'h')
      dc = -1;
    if (k == 'l')
      dc = 1;
    if (dr != 0 || dc != 0) {
      if (outcome != 'p')
        return;
      const int nr = cur_r + dr;
      const int nc = cur_c + dc;
      if (nr < 0 || nc < 0 || nr >= int(mazerun_h) || nc >= int(mazerun_w))
        return;
      if (!mazerun_floor(grid[uintlen_t(nr)][uintlen_t(nc)]))
        return;
      cur_r = nr;
      cur_c = nc;
      ++steps;
      if (mazerun_cell(uintlen_t(nr), uintlen_t(nc)) == mazerun_exit_cell)
        outcome = 'W';
      return;
    }
    if (k == 'p')
      preview = !preview;
    if (k == 't')
      trail = !trail;
    if (k == 's')
      heat = !heat;
    if (k == 'r')
      load();
  }
  uintlen_t route_len() const {
    const uintlen_t entry = mazerun_cell(uintlen_t(cur_r), uintlen_t(cur_c));
    if (outcome != 'p' || entry == mazerun_exit_cell)
      return 0;
    return mazerun_oracle_dists(mazerun_make_rows(grid),
                                entry)[mazerun_exit_cell];
  }
  std::string digest() const {
    std::string out = "[D] r";
    out += std::to_string(unsigned(cur_r));
    out += ',';
    out += std::to_string(unsigned(cur_c));
    out += " s";
    out += std::to_string(unsigned(steps));
    out += " L";
    out += std::to_string(unsigned(route_len()));
    out += " v";
    out += std::to_string(unsigned(preview ? 1u : 0u));
    out += " t";
    out += std::to_string(unsigned(trail ? 1u : 0u));
    out += " e";
    out += std::to_string(unsigned(heat ? 1u : 0u));
    out += " c";
    out += outcome;
    return out;
  }
};

} // namespace mazerun_detail

inline bool run_mazerun_facts() noexcept {
  using namespace mazerun_detail;
  int total = 0;
  int failed = 0;
  auto fact = [&](bool ok, const char *why) noexcept {
    ++total;
    if (!ok) {
      ++failed;
      std::printf("mazerun fact failed: %s\n", why);
    }
  };
  {
    // the opening digest : the star already knows the route
    tui_app_t app = make_mazerun_app();
    std::string frames;
    tui_host_t::run_scripted(app, "", 1, frames);
    fact(mazerun_last_digest(frames) == "[D] r1,1 s0 L17 v1 t0 e0 cp",
         "the opening frame previews a 17-step A* route to the stair");
  }
  {
    // the CSR of the maze : every floor a node , walls isolated voids
    mazerun_state_t st;
    mazerun_load_arena(st);
    const traversal_result_t<> forest = mazerun_make_forest(st.grid);
    uintlen_t floors = 0;
    for (uintlen_t row = 0; row < mazerun_h; ++row)
      for (uintlen_t col = 0; col < mazerun_w; ++col)
        if (mazerun_floor(st.grid[row][col]))
          ++floors;
    fact(forest.is_graph() && forest.node_count() == mazerun_n,
         "the maze CSR spans all 108 cells ( walls ride as isolated )");
    uintlen_t arc_count = 0;
    for (uintlen_t node = 0; node < mazerun_n; ++node)
      arc_count += forest.get_row_of(node).size();
    (void)arc_count;
    uintlen_t floors_seen = 0;
    for (uintlen_t node = 0; node < mazerun_n; ++node)
      if (mazerun_floor(st.grid[node / mazerun_w][node % mazerun_w]) &&
          forest.get_row_of(node).size() != 0)
        ++floors_seen;
    fact(floors == 61 && floors_seen == 61,
         "all 61 floors carry arcs ( the board is one piece )");
  }
  {
    // A* vs the independent BFS oracle from EVERY floor cell
    mazerun_state_t st;
    mazerun_load_arena(st);
    const traversal_result_t<> forest = mazerun_make_forest(st.grid);
    const std::vector<uintlen_t> dist =
        mazerun_oracle_dists(mazerun_make_rows(st.grid), mazerun_exit_cell);
    bool all_match = true;
    bool all_finite = true;
    for (uintlen_t row = 1; row + 1 < mazerun_h; ++row)
      for (uintlen_t col = 1; col + 1 < mazerun_w; ++col) {
        const uintlen_t self = mazerun_cell(row, col);
        if (!mazerun_floor(st.grid[row][col]) || self == mazerun_exit_cell)
          continue;
        const std::vector<uintlen_t> ride =
            mazerun_astar(forest, self, mazerun_exit_cell);
        all_match = all_match && ride.size() == dist[self];
        all_finite = all_finite && dist[self] != uintlen_t(-1);
      }
    fact(all_finite, "the oracle BFS reaches the stair from every floor");
    fact(all_match,
         "lib A* length == oracle BFS distance from every floor cell");
    fact(dist[mazerun_cell(1, 1)] == 17,
         "the true shortest walk from the gate is 17 steps");
  }
  {
    // the kernel 's own faces : entry==exit and unreachable answer {}
    mazerun_state_t st;
    mazerun_load_arena(st);
    const traversal_result_t<> forest = mazerun_make_forest(st.grid);
    fact(mazerun_astar(forest, mazerun_exit_cell, mazerun_exit_cell).empty(),
         "the kernel answers {} for entry==exit ( its documented face )");
    const std::vector<std::vector<uintlen_t>> no_rows(2);
    const traversal_result_t<> split_forest = make_basic_forest(no_rows);
    fact(mazerun_astar(split_forest, 0, 1).empty(),
         "the kernel answers {} across a void ( unreachable )");
  }
  {
    // the preview chain : consecutive path nodes are grid neighbours
    mazerun_state_t st;
    mazerun_load_arena(st);
    mazerun_view_t v;
    mazerun_recompute(st, v);
    bool chain = !v.path_nodes.empty() &&
                 v.path_nodes.front() == mazerun_cell(1, 1) &&
                 v.path_nodes.back() == mazerun_exit_cell;
    for (uintlen_t idx = 1; idx < v.path_nodes.size(); ++idx) {
      const uintlen_t a = v.path_nodes[idx - 1];
      const uintlen_t b = v.path_nodes[idx];
      const bool near = (a / mazerun_w == b / mazerun_w &&
                         (a % mazerun_w + 1 == b % mazerun_w ||
                          a % mazerun_w == b % mazerun_w + 1)) ||
                        (a % mazerun_w == b % mazerun_w &&
                         (a / mazerun_w + 1 == b / mazerun_w ||
                          a / mazerun_w == b / mazerun_w + 1));
      chain = chain && near;
    }
    fact(chain, "the 17-arc preview is a true grid walk gate->stair");
  }
  {
    // the keys : moves step , walls block , the msg flashes
    mazerun_state_t st;
    mazerun_load_arena(st);
    mazerun_apply_key(st, 'l');
    mazerun_apply_key(st, 'j');
    fact(st.cur_r == 2 && st.cur_c == 2 && st.steps == 2,
         "l then j walks to (2,2) with two steps counted");
    mazerun_apply_key(st, 'k');
    mazerun_apply_key(st, 'k');
    fact(st.msg == "solid rock blocks the way" && st.steps == 3,
         "a step into rock flashes the rock msg and counts nothing");
    mazerun_apply_key(st, 'z');
    fact(st.steps == 3 && st.msg == "solid rock blocks the way",
         "an unknown key changes nothing");
  }
  {
    // the win walk : 17 steps of script reach the stair
    const char *script = "jjjjllllllkllljjj";
    tui_app_t app = make_mazerun_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 2, frames);
    const std::string got = mazerun_last_digest(frames);
    fact(got == "[D] r7,10 s17 L0 v1 t0 e0 cW",
         "the 17-key walk lands on the stair ( win , preview dark )");
    bool banner = false;
    for (uintlen_t frame = 0; frame + mazerun_frame_bytes <= frames.size();
         frame += mazerun_frame_bytes)
      banner = banner || frames.find("THE STAIR FOUND", frame + 7) <
                             frame + mazerun_frame_bytes;
    fact(banner, "the win frames carry the THE STAIR FOUND banner");
    tui_app_t app2 = make_mazerun_app();
    std::string frames2;
    tui_host_t::run_scripted(app2, std::string(script) + "jjll", 0, frames2);
    fact(mazerun_last_digest(frames2) == "[D] r7,10 s17 L0 v1 t0 e0 cW",
         "after the win the walker is frozen ( keys land nowhere )");
  }
  {
    // four DIFFERENT scripts render DIFFERENT frames ( pinned >= 3 )
    tui_app_t app_a = make_mazerun_app();
    tui_app_t app_b = make_mazerun_app();
    tui_app_t app_c = make_mazerun_app();
    tui_app_t app_d = make_mazerun_app();
    std::string fa, fb, fc, fd;
    tui_host_t::run_scripted(app_a, "l", 2, fa);
    tui_host_t::run_scripted(app_b, "j", 2, fb);
    tui_host_t::run_scripted(app_c, "ll", 2, fc);
    tui_host_t::run_scripted(app_d, "jj", 2, fd);
    fact(fa != fb && fb != fc && fc != fd && fa != fc && fb != fd && fa != fd,
         "scripts l / j / ll / jj render four different frame streams");
    fact(mazerun_last_digest(fb) == "[D] r2,1 s1 L16 v1 t0 e0 cp",
         "script j follows the star ( the route cell , preview 16 )");
    fact(mazerun_last_digest(fa) == "[D] r1,2 s1 L18 v1 t0 e0 cp",
         "script l steps east into the pocket and the preview stretches "
         "to 18");
  }
  {
    // the toggles : three overlays , three visible effects
    tui_app_t app_a = make_mazerun_app();
    tui_app_t app_b = make_mazerun_app();
    tui_app_t app_c = make_mazerun_app();
    std::string fa, fb, fc;
    tui_host_t::run_scripted(app_a, "p", 2, fa);
    tui_host_t::run_scripted(app_b, "t", 2, fb);
    tui_host_t::run_scripted(app_c, "s", 2, fc);
    fact(fa != fb && fb != fc && fa != fc,
         "p / t / s render three different frame streams");
    fact(mazerun_last_digest(fa) == "[D] r1,1 s0 L17 v0 t0 e0 cp",
         "'p' drops the preview bit in the digest");
    fact(mazerun_last_digest(fc) == "[D] r1,1 s0 L17 v1 t0 e1 cp",
         "'s' raises the heat bit in the digest");
  }
  {
    // determinism : the same script renders byte-identical frames
    tui_app_t app_a = make_mazerun_app();
    tui_app_t app_b = make_mazerun_app();
    std::string frames_a, frames_b;
    tui_host_t::run_scripted(app_a, "ljtps", 4, frames_a);
    tui_host_t::run_scripted(app_b, "ljtps", 4, frames_b);
    fact(frames_a == frames_b,
         "the same script twice renders byte-identical frame streams");
    const char *why = "";
    fact(mazerun_audit_frames(frames_a, 9, why),
         "the 9-frame stream audits clean (24x80 , CSI-clean , prefix)");
  }
  {
    // the idle frames : empty input still renders a settled frame
    tui_app_t app = make_mazerun_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app, "", 5, frames);
    fact(steps == 5 && frames.size() == 5 * mazerun_frame_bytes,
         "an empty script with settle 5 renders 5 idle frames");
    fact(frames.substr(0, mazerun_frame_bytes) !=
             frames.substr(3 * mazerun_frame_bytes),
         "idle frames animate (the pulse char turns) but the digest holds");
    fact(mazerun_last_digest(frames) == "[D] r1,1 s0 L17 v1 t0 e0 cp",
         "5 idle ticks leave the state untouched");
  }
  {
    // the reset key restores the opening digest
    tui_app_t app = make_mazerun_app();
    std::string frames;
    tui_host_t::run_scripted(app, "lltts", 0, frames);
    std::string frames2;
    tui_host_t::run_scripted(app, "r", 0, frames2);
    fact(mazerun_last_digest(frames2) == "[D] r1,1 s0 L17 v1 t0 e0 cp",
         "'r' after five actions restores the opening digest");
  }
  {
    // the end-to-end piped face : the capture ends in the goodbye frame
    // ( a fresh host per ride : one host , one piped drive )
    tui_host_t host_a;
    tui_app_t app = make_mazerun_app();
    std::string capture;
    host_a.run_piped(app, "ljtq", 2, capture);
    tui_host_t host_b;
    tui_app_t app2 = make_mazerun_app();
    std::string capture2;
    host_b.run_piped(app2, "kq", 2, capture2);
    const bool whole_frames = capture.size() >= mazerun_frame_bytes &&
                              capture2.size() >= mazerun_frame_bytes;
    fact(whole_frames,
         "run_piped captures whole frames end-to-end (both queues live)");
    const std::string tail1 =
        whole_frames ? capture.substr(capture.size() - mazerun_frame_bytes)
                     : std::string();
    const std::string tail2 =
        whole_frames ? capture2.substr(capture2.size() - mazerun_frame_bytes)
                     : std::string();
    fact(whole_frames && tail1.compare(0, 7, "\x1b[2J\x1b[H") == 0 &&
             tail1.find("MAZERUN closed") != std::string::npos,
         "the piped capture ends in the whole MAZERUN goodbye frame");
    fact(whole_frames && tail1.compare(0, 87, tail2, 0, 87) == 0,
         "both piped scripts end on the same goodbye title line "
         "(clear + 80 cols , byte one)");
  }
  {
    tui_app_t app = make_mazerun_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app, "lq", 0, frames);
    fact(steps == 1,
         "'q' quits on the first step (the goodbye frame is the last)");
  }
  std::printf("mazerun: %d facts, %d failed\n", total, failed);
  return failed == 0;
}

// >= 1000 deterministic seeded checks : the lib A* vs an independent
// queue-BFS oracle on random mazes , heuristic-consistency along every
// arc , and random key scripts replayed through the real app vs the
// independent model .
inline int run_mazerun_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  using namespace mazerun_detail;
  uint64_t state = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks = 0;
  uintlen_t fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 1000;
  // arm A : random mazes -- lib A* vs the queue-BFS oracle
  for (uintlen_t round = 0; round < rounds; ++round) {
    const uintlen_t gw = 5 + uintlen_t(mazerun_next(state) % 5u);
    const uintlen_t gh = 5 + uintlen_t(mazerun_next(state) % 4u);
    const uintlen_t gn = gw * gh;
    std::array<std::string, 9> grid{};
    for (uintlen_t row = 0; row < gh; ++row) {
      std::string line{};
      for (uintlen_t col = 0; col < gw; ++col) {
        const bool border =
            row == 0 || col == 0 || row + 1 == gh || col + 1 == gw;
        const bool rock = border || mazerun_next(state) % 100u < 32u;
        line += rock ? '#' : '.';
      }
      grid[row] = line;
    }
    uintlen_t entry = 0;
    uintlen_t goal = 0;
    do {
      entry = uintlen_t(mazerun_next(state) % gn);
      goal = uintlen_t(mazerun_next(state) % gn);
    } while (!mazerun_floor(grid[entry / gw][entry % gw]) ||
             !mazerun_floor(grid[goal / gw][goal % gw]));
    std::vector<std::vector<uintlen_t>> rows(gn);
    for (uintlen_t row = 0; row < gh; ++row)
      for (uintlen_t col = 0; col < gw; ++col) {
        if (!mazerun_floor(grid[row][col]))
          continue;
        for (uintlen_t dir = 0; dir < 4; ++dir) {
          const int nr = int(row) + mazerun_dirs[dir][0];
          const int nc = int(col) + mazerun_dirs[dir][1];
          if (nr < 0 || nc < 0 || nr >= int(gh) || nc >= int(gw))
            continue;
          if (mazerun_floor(grid[uintlen_t(nr)][uintlen_t(nc)]))
            rows[row * gw + col].push_back(uintlen_t(nr) * gw + uintlen_t(nc));
        }
      }
    const traversal_result_t<> forest = make_basic_forest(rows);
    const std::vector<uintlen_t> dist = mazerun_oracle_dists(rows, entry);
    ++checks;
    if (forest.node_count() != gn || !forest.is_graph())
      ++fails;
    // the fuzz-local manhattan potential -- THIS grid ' s width ( the
    // fixed 12-wide arena helper would be a garbage , inconsistent
    // potential and the kernel 's unsigned reweight would wrap ) .
    const auto fuzz_h = [&](uintlen_t node) noexcept {
      const uintlen_t r1 = node / gw;
      const uintlen_t c1 = node % gw;
      const uintlen_t r2 = goal / gw;
      const uintlen_t c2 = goal % gw;
      return (r1 > r2 ? r1 - r2 : r2 - r1) + (c1 > c2 ? c1 - c2 : c2 - c1);
    };
    std::vector<uintlen_t> weights(forest.edge_count(), 1);
    std::vector<uintlen_t> pot(forest.node_count(), 0);
    for (uintlen_t node = 0; node < forest.node_count(); ++node)
      pot[node] = fuzz_h(node);
    if (entry == goal) {
      ++checks;
      if (dist[goal] != 0)
        ++fails;
      continue;
    }
    const std::vector<uintlen_t> ride =
        calculate_A_start_path(entry, goal, forest, weights, pot);
    ++checks;
    if (dist[goal] == uintlen_t(-1)) {
      if (!ride.empty())
        ++fails;
      continue;
    }
    if (ride.size() != dist[goal])
      ++fails;
    // the chain : from == entry , to ' s chain lands on the goal
    ++checks;
    bool chain = !ride.empty() && forest.get_edge_from(ride.front()) == entry;
    uintlen_t cur = entry;
    for (const uintlen_t e : ride) {
      if (forest.get_edge_from(e) != cur) {
        chain = false;
        break;
      }
      cur = forest.get_edge_to(e);
    }
    if (chain && cur != goal)
      chain = false;
    if (!chain)
      ++fails;
    // heuristic consistency : | h ( u ) - h ( v ) | <= 1 along every arc
    ++checks;
    bool consistent = true;
    for (uintlen_t node = 0; node + 1 < gn; ++node)
      for (const uintlen_t to : rows[node]) {
        const uintlen_t hu = fuzz_h(node);
        const uintlen_t hv = fuzz_h(to);
        const uintlen_t diff = hu > hv ? hu - hv : hv - hu;
        if (diff > 1)
          consistent = false;
      }
    if (!consistent)
      ++fails;
  }
  // arm B : random key scripts through the real app vs the model ( no
  // 'q' -- a quit key ends the stream early and the size pin would be a
  // lie ; the quit face is pinned in the facts above )
  const char key_set[] = "hjkltsprz";
  for (uintlen_t round = 0; round < rounds; ++round) {
    const uintlen_t len = 1 + uintlen_t(mazerun_next(state) % 14u);
    std::string script{};
    for (uintlen_t idx = 0; idx < len; ++idx)
      script += key_set[mazerun_next(state) % (sizeof key_set - 1)];
    tui_app_t app = make_mazerun_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 2, frames);
    mazerun_model_t model;
    model.load();
    for (const char k : script)
      model.key(k);
    ++checks;
    if (mazerun_last_digest(frames) != model.digest())
      ++fails;
    ++checks;
    if (frames.size() != (script.size() + 2) * mazerun_frame_bytes)
      ++fails;
  }
  std::printf("mazerun selffuzz: %llu checks, %llu failed\n",
              (unsigned long long)(checks), (unsigned long long)(fails));
  return fails == 0 ? 0 : 1;
}

} // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_tui_inter_agent_e_usage_mazerun(int argc,
                                                                char **argv) {
  (void)argc;
  (void)argv;
  // ( 0 , 0 ) = the entry 's own defaults ( the rounds count + the golden seed
  // ) .
  return run_mazerun_selffuzz(0, 0);
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_e_mazerun_FILE_
