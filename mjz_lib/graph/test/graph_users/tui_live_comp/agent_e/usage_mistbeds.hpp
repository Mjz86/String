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
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_live_comp_agent_e_mistbeds_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_live_comp_agent_e_mistbeds_FILE_
#include "../../../../dijkstra_shortest_path.hpp"
#include "../../../tui_host.hpp"

// THE GREENHOUSE CONSERVATORY , round two -- project 2 : THE MIST BEDS
// ( the valve grid ) . a 12x9 bed of soil starts clogged ; the gardener
// walks the valve wrench ( hjkl / wasd ) and toggles valves ( o / x ) to
// dig pipe corridors from the tank T to the five flower beds . EVERY frame
// the lib 's calculate_shortest_positive_path_distanced re-runs over the
// fresh CSR ( unit weights ) and repaints the moisture map -- wet cells
// glow '~' , the pressure overlay paints the distance digits ( cause :
// the valves you toggle ; effect : the moisture map ) . the mist is
// CROWNED when every flower drinks and the open count sits under the par .
namespace mjz::graph_ns::test_ns {
namespace mistbeds_detail {

using namespace mjz;
using namespace mjz::graph_ns;

inline constexpr uintlen_t mist_w = 12;
inline constexpr uintlen_t mist_h = 9;
inline constexpr uintlen_t mist_n = mist_w * mist_h;
inline constexpr uintlen_t mist_tank_cell = 1 * mist_w + 1;
inline constexpr uintlen_t mist_flowers = 5;
inline constexpr uintlen_t mist_frame_bytes = uintlen_t(7 + 24 * 81);
inline constexpr uintlen_t mist_inf = uintlen_t(-1);

// the five flower beds ( row , col ) -- fixed plantings
inline constexpr uintlen_t mist_flower_rc[mist_flowers][2] = {
    {2, 4}, {4, 8}, {6, 2}, {5, 6}, {7, 10}};

inline constexpr int mist_dirs[4][2] = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}};

inline uintlen_t mist_cell(uintlen_t r, uintlen_t c) noexcept {
  return r * mist_w + c;
}

inline bool mist_interior(int r, int c) noexcept {
  return r >= 1 && r <= 7 && c >= 1 && c <= 10;
}

inline bool mist_is_flower(int r, int c) noexcept {
  for (uintlen_t f = 0; f < mist_flowers; ++f)
    if (int(mist_flower_rc[f][0]) == r && int(mist_flower_rc[f][1]) == c)
      return true;
  return false;
}

// traversable cell : open soil , the tank , a flower ( walls and clogged
// valves are not )
inline bool mist_walk(char cell) noexcept {
  return cell == '.' || cell == 'T' || cell == 'f';
}

// the rows of the LIVE CSR : both directions between adjacent traversable
// cells ( the race-canon order up , down , left , right ) .
inline std::vector<std::vector<uintlen_t>>
mist_rows(const std::array<std::string, mist_h> &grid) noexcept {
  std::vector<std::vector<uintlen_t>> rows(mist_n);
  for (uintlen_t r = 0; r < mist_h; ++r)
    for (uintlen_t c = 0; c < mist_w; ++c) {
      if (!mist_walk(grid[r][c]))
        continue;
      const uintlen_t self = mist_cell(r, c);
      for (uintlen_t d = 0; d < 4; ++d) {
        const int nr = int(r) + mist_dirs[d][0];
        const int nc = int(c) + mist_dirs[d][1];
        if (nr < 0 || nc < 0 || nr >= int(mist_h) || nc >= int(mist_w))
          continue;
        if (mist_walk(grid[uintlen_t(nr)][uintlen_t(nc)]))
          rows[self].push_back(mist_cell(uintlen_t(nr), uintlen_t(nc)));
      }
    }
  return rows;
}

inline auto mist_forest(const std::array<std::string, mist_h> &grid) noexcept {
  return make_basic_forest<version_t{}>(mist_rows(grid));
}

// the independent oracle : a plain queue BFS over the same rows ( no lib
// call , unit weights ) -- dist [ cell ] or inf .
inline std::vector<uintlen_t>
mist_oracle_dists(const std::array<std::string, mist_h> &grid) noexcept {
  const auto rows = mist_rows(grid);
  std::vector<uintlen_t> dist(mist_n, mist_inf);
  if (!mist_walk(grid[1][1]))
    return dist;
  dist[mist_tank_cell] = 0;
  std::vector<uintlen_t> queue{mist_tank_cell};
  for (uintlen_t head = 0; head < queue.size(); ++head) {
    const uintlen_t cur = queue[head];
    for (const uintlen_t to : rows[cur]) {
      if (dist[to] == mist_inf) {
        dist[to] = dist[cur] + 1;
        queue.push_back(to);
      }
    }
  }
  return dist;
}

// THE live recompute : the lib 's dijkstra ( unit weights ) from the tank
// over the fresh CSR -- answers ( parents , dists ) , node dists first .
inline std::pair<std::vector<uintlen_t>, std::vector<uintlen_t>>
mist_live(const std::array<std::string, mist_h> &grid) noexcept {
  const auto forest = mist_forest(grid);
  const std::vector<uintlen_t> weights(forest.edge_count(), 1);
  const auto [parents, dist] =
      calculate_shortest_positive_path_distanced<version_t{}>(mist_tank_cell,
                                                              forest, weights);
  return {parents, dist};
}

// the designed corridor : the union of the five shortest tank->flower
// paths over the all-open bed , interior valves only .
inline std::array<unsigned char, mist_n> mist_corridor() noexcept {
  static const std::array<unsigned char, mist_n> pinned = [] {
    std::array<std::string, mist_h> grid{};
    for (uintlen_t r = 0; r < mist_h; ++r)
      grid[r] = std::string(mist_w, '.');
    grid[1][1] = 'T';
    for (uintlen_t f = 0; f < mist_flowers; ++f)
      grid[mist_flower_rc[f][0]][mist_flower_rc[f][1]] = 'f';
    const auto rows = mist_rows(grid);
    std::vector<uintlen_t> dist(mist_n, mist_inf);
    dist[mist_tank_cell] = 0;
    std::vector<uintlen_t> queue{mist_tank_cell};
    for (uintlen_t head = 0; head < queue.size(); ++head) {
      const uintlen_t cur = queue[head];
      for (const uintlen_t to : rows[cur])
        if (dist[to] == mist_inf) {
          dist[to] = dist[cur] + 1;
          queue.push_back(to);
        }
    }
    std::array<unsigned char, mist_n> on{};
    for (uintlen_t f = 0; f < mist_flowers; ++f) {
      uintlen_t cur = mist_cell(mist_flower_rc[f][0], mist_flower_rc[f][1]);
      on[cur] = 1;
      for (;;) {
        if (cur == mist_tank_cell)
          break;
        uintlen_t next = mist_inf;
        for (uintlen_t d = 0; d < 4; ++d) {
          const int nr = int(cur / mist_w) + mist_dirs[d][0];
          const int nc = int(cur % mist_w) + mist_dirs[d][1];
          if (nr < 0 || nc < 0 || nr >= int(mist_h) || nc >= int(mist_w))
            continue;
          const uintlen_t cand = mist_cell(uintlen_t(nr), uintlen_t(nc));
          if (dist[cand] + 1 == dist[cur])
            next = cand;
        }
        if (next == mist_inf)
          break; // the guard : the all-open bed always walks home to the tank
        cur = next;
        on[cur] = 1;
      }
    }
    return on;
  }();
  return pinned;
}

inline uintlen_t mist_corridor_size() noexcept {
  const auto on = mist_corridor();
  uintlen_t opens{};
  for (uintlen_t r = 1; r + 1 < mist_h; ++r)
    for (uintlen_t c = 1; c + 1 < mist_w; ++c)
      if (on[mist_cell(r, c)] && !(r == 1 && c == 1) &&
          !mist_is_flower(int(r), int(c)))
        ++opens; // the tank and the flowers are open by their own nature
  return opens;
}

inline uintlen_t mist_par() noexcept { return mist_corridor_size() + 8; }

inline void mistbeds_pad(const std::string &line, std::string &out) noexcept {
  const std::string fixed = line.substr(0, 80);
  out += fixed;
  if (fixed.size() < 80)
    out.append(80 - fixed.size(), ' ');
  out += '\n';
}

// the ONE game core : every field the keys touch ( shared by the app and
// the fuzz model -- the transition code is single-sourced , the WET
// arithmetic is where the app ( lib dijkstra ) and the model ( BFS )
// diverge ) .
struct mistbeds_core_t {
  std::array<std::string, mist_h> grid{};
  int cur_r{1}, cur_c{2};
  uintlen_t opens{};
  bool pressure{};
  char last{'.'};
  char outcome{'p'}; // p playing , M the mist crowned
  std::string msg{"dig pipes from the tank -- five flowers must drink"};
  bool quit{};
  uintlen_t tick{};
};

inline void mistbeds_load(mistbeds_core_t &st) noexcept {
  for (uintlen_t r = 0; r < mist_h; ++r)
    st.grid[r] = std::string(mist_w, '#');
  st.grid[1][1] = 'T'; // the tank
  for (uintlen_t f = 0; f < mist_flowers; ++f)
    st.grid[mist_flower_rc[f][0]][mist_flower_rc[f][1]] = 'f';
  st.cur_r = 1;
  st.cur_c = 2;
  st.opens = 0;
  st.pressure = false;
  st.last = '.';
  st.outcome = 'p';
  st.msg = "dig pipes from the tank -- five flowers must drink";
  st.quit = false;
}

inline void mistbeds_apply_key(mistbeds_core_t &st, char key) noexcept {
  if (st.quit)
    return;
  if (key == 'q') {
    st.quit = true;
    return;
  }
  if (st.outcome != 'p') { // frozen after the crowning ( r still works )
    if (key == 'r') {
      mistbeds_load(st);
      st.msg = "the beds are packed shut -- dig anew";
      st.last = 'r';
    }
    return;
  }
  int dr = 0;
  int dc = 0;
  switch (key) {
  case 'h':
  case 'a':
    dc = -1;
    break;
  case 'l':
  case 'd':
    dc = 1;
    break;
  case 'k':
  case 'w':
    dr = -1;
    break;
  case 'j':
  case 's':
    dr = 1;
    break;
  default:
    break;
  }
  if (dr != 0 || dc != 0) {
    const int nr = st.cur_r + dr;
    const int nc = st.cur_c + dc;
    st.last = key;
    if (!mist_interior(nr, nc)) {
      st.msg = "the wrench reaches no further -- clamped";
      return;
    }
    st.cur_r = nr;
    st.cur_c = nc;
    st.msg = std::string("the wrench sits at ") + std::to_string(unsigned(nr)) +
             "," + std::to_string(unsigned(nc));
    return;
  }
  switch (key) {
  case 'o':
  case 'x':
    if (mist_is_flower(st.cur_r, st.cur_c)) {
      st.msg = "the flower bed is planted -- no valve there";
      st.last = key;
      break;
    }
    if (st.cur_r == 1 && st.cur_c == 1) {
      st.msg = "the tank is bolted down -- no valve there";
      st.last = key;
      break;
    }
    if (st.grid[uintlen_t(st.cur_r)][uintlen_t(st.cur_c)] == '#') {
      st.grid[uintlen_t(st.cur_r)][uintlen_t(st.cur_c)] = '.';
      ++st.opens;
      st.msg = "a valve opens -- the water speaks";
    } else {
      st.grid[uintlen_t(st.cur_r)][uintlen_t(st.cur_c)] = '#';
      --st.opens;
      st.msg = "a valve clogs -- the water stops";
    }
    st.last = key;
    break;
  case 'p':
    st.pressure = !st.pressure;
    st.msg = st.pressure ? "pressure overlay on -- the digits of distance"
                         : "pressure overlay off";
    st.last = 'p';
    break;
  case 'r':
    mistbeds_load(st);
    st.msg = "the beds are packed shut -- dig anew";
    st.last = 'r';
    break;
  default:
    break; // unknown keys are ignored ( no state , no flash )
  }
}

inline uintlen_t mist_wet_of(const std::array<std::string, mist_h> &g,
                             const std::vector<uintlen_t> &dist) noexcept {
  uintlen_t wet{};
  for (uintlen_t r = 0; r < mist_h; ++r)
    for (uintlen_t c = 0; c < mist_w; ++c)
      if (mist_walk(g[r][c]) && dist[mist_cell(r, c)] != mist_inf)
        ++wet;
  return wet;
}

inline uintlen_t mist_flowers_wet(const std::vector<uintlen_t> &dist) noexcept {
  uintlen_t wet{};
  for (uintlen_t f = 0; f < mist_flowers; ++f)
    wet +=
        uintlen_t(dist[mist_cell(mist_flower_rc[f][0], mist_flower_rc[f][1])] !=
                  mist_inf);
  return wet;
}

inline std::string
mistbeds_digest(const mistbeds_core_t &st,
                const std::vector<uintlen_t> &dist) noexcept {
  std::string out = "[D] c";
  out += std::to_string(unsigned(st.cur_r));
  out += ',';
  out += std::to_string(unsigned(st.cur_c));
  out += " o";
  out += std::to_string(unsigned(st.opens));
  out += " w";
  out += std::to_string(unsigned(mist_wet_of(st.grid, dist)));
  out += " f";
  out += std::to_string(unsigned(mist_flowers_wet(dist)));
  out += "/";
  out += std::to_string(unsigned(mist_flowers));
  out += " k";
  out += st.last;
  out += " m";
  out += st.outcome;
  return out;
}

inline void mistbeds_render(mistbeds_core_t &st, std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const char pulse[4] = {'|', '/', '-', '\\'};
  std::string title = "THE MIST BEDS -- the valve grid ";
  title += pulse[st.tick % 4];
  mistbeds_pad(std::string(80, ' ').replace((80 - title.size()) / 2,
                                            title.size(), title),
               out);
  mistbeds_pad(" move hjkl/wasd  o/x valve  p pressure  r repack  q quit", out);
  const std::pair<std::vector<uintlen_t>, std::vector<uintlen_t>> live =
      mist_live(st.grid);
  const std::vector<uintlen_t> &dist = live.second;
  {
    std::string hud = " wrench ";
    hud += std::to_string(unsigned(st.cur_r));
    hud += ",";
    hud += std::to_string(unsigned(st.cur_c));
    hud += "  opens ";
    hud += std::to_string(unsigned(st.opens));
    hud += "/";
    hud += std::to_string(unsigned(mist_par()));
    hud += "  wet ";
    hud += std::to_string(unsigned(mist_wet_of(st.grid, dist)));
    hud += "  flowers ";
    hud += std::to_string(unsigned(mist_flowers_wet(dist)));
    hud += "/";
    hud += std::to_string(unsigned(mist_flowers));
    mistbeds_pad(" " + hud, out);
  }
  mistbeds_pad(std::string(" >> ") + st.msg.substr(0, 76), out);
  for (uintlen_t r = 0; r < mist_h; ++r) {
    std::string line = "  ";
    for (uintlen_t c = 0; c < mist_w; ++c) {
      char cell = st.grid[r][c];
      const uintlen_t d = dist[mist_cell(r, c)];
      const bool wet = d != mist_inf;
      if (int(r) == st.cur_r && int(c) == st.cur_c) {
        cell = '@';
      } else if (cell == 'f') {
        cell = wet ? 'F' : 'f';
      } else if (cell == '.') {
        cell = wet ? (st.pressure ? char('0' + d % 10u) : '~') : '.';
      }
      line += cell;
    }
    mistbeds_pad(line, out);
  }
  mistbeds_pad(" " + mistbeds_digest(st, dist), out);
  mistbeds_pad(" legend: @ wrench  T tank  f/F flower dry/wet  ~ wet pipe  "
               ". open dry  # clogged  digits = pressure",
               out);
  if (st.outcome == 'M')
    mistbeds_pad(" >>> THE MIST CROWNED -- every flower drinks within par "
                 "<<<",
                 out);
  else
    mistbeds_pad("", out);
  uintlen_t lines = 0;
  for (char c : out)
    lines += uintlen_t(c == '\n');
  while (lines < 24) {
    mistbeds_pad("", out);
    ++lines;
  }
  out.resize(mist_frame_bytes);
  // the crowning check rides the live dijkstra of THIS frame
  if (st.outcome == 'p' && mist_flowers_wet(dist) == mist_flowers &&
      st.opens <= mist_par()) {
    st.outcome = 'M';
    st.msg = "THE MIST CROWNED -- every flower drinks";
  }
}

} // namespace mistbeds_detail

// the app face : the closure 's captures ARE the state .
inline tui_app_t make_mistbeds_app() noexcept {
  mistbeds_detail::mistbeds_core_t st{};
  mistbeds_detail::mistbeds_load(st);
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      mistbeds_detail::mistbeds_apply_key(st, key);
    ++st.tick;
    mistbeds_detail::mistbeds_render(st, io);
    if (st.quit) {
      const std::string bye =
          "THE MIST BEDS closed -- the water keeps its own counsel";
      const std::string line =
          std::string(80, ' ').replace((80 - bye.size()) / 2, bye.size(), bye);
      io.replace(uintlen_t(7), 80, line);
      return false;
    }
    return true;
  };
  return app;
}

namespace mistbeds_detail {

inline bool mistbeds_audit_frames(const std::string &frames,
                                  uintlen_t expect_count,
                                  const char *&why) noexcept {
  why = "";
  if (frames.size() % mist_frame_bytes != 0) {
    why = "frame stream is not a whole number of 1951-byte frames";
    return false;
  }
  const uintlen_t count = frames.size() / mist_frame_bytes;
  if (count != expect_count) {
    why = "frame count mismatch";
    return false;
  }
  for (uintlen_t frame = 0; frame < count; ++frame) {
    const std::string one =
        frames.substr(uintlen_t(frame) * mist_frame_bytes, mist_frame_bytes);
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

inline std::string mistbeds_last_digest(const std::string &frames) noexcept {
  if (frames.size() < mist_frame_bytes)
    return "";
  const std::string last =
      frames.substr(frames.size() - mist_frame_bytes, mist_frame_bytes);
  const uintlen_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  const uintlen_t end = last.find('\n', hit);
  std::string out = last.substr(hit, end - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}

inline uint64_t mistbeds_next(uint64_t &state) noexcept {
  constexpr uint64_t mul = 6364136223846793005ULL;
  constexpr uint64_t add = 1442695040888963407ULL;
  state = state * mul + add;
  uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  z = z ^ (z >> 31);
  return z;
}

// the independent replay model ( the fuzz oracle ) : the shell replays
// through the SAME single-sourced transition core , but every wet count
// in its digest rides the model 's OWN queue-BFS -- the differential vs
// the app 's lib-dijkstra frames .
struct mistbeds_model_t {
  mistbeds_core_t core{};

  void load() { mistbeds_load(core); }
  void key(char k) {
    mistbeds_apply_key(core, k);
    if (core.outcome == 'p') {
      const std::vector<uintlen_t> d = mist_oracle_dists(core.grid);
      if (mist_flowers_wet(d) == mist_flowers && core.opens <= mist_par())
        core.outcome = 'M';
    }
  }
  std::string digest() const {
    const std::vector<uintlen_t> d = mist_oracle_dists(core.grid);
    return mistbeds_digest(core, d);
  }
};

} // namespace mistbeds_detail

// the winning corridor script : the wrench walks the designed corridor
// ( row-major ) and opens every valve on it -- pasted from the generator
// probe ( the union of the five shortest tank->flower paths ) .
inline const char *mist_win_script() noexcept {
  return "hojolololojhhhojolololololololojhhhhhhholololololojhhhhholojholol"
         "ololololololololo";
}

inline bool run_mistbeds_facts() noexcept {
  using namespace mistbeds_detail;
  int total = 0;
  int failed = 0;
  auto fact = [&](bool ok, const char *why) noexcept {
    ++total;
    if (!ok) {
      ++failed;
      std::printf("mistbeds fact failed: %s\n", why);
    }
  };
  {
    // the opening frame : everything clogged , the tank alone is wet
    tui_app_t app = make_mistbeds_app();
    std::string frames;
    tui_host_t::run_scripted(app, "", 1, frames);
    fact(mistbeds_last_digest(frames) == "[D] c1,2 o0 w1 f0/5 k. mp",
         "the opening digest pins the wrench , zero opens , tank-only wet");
  }
  {
    // the packed bed : the CSR has no pipes at all
    mistbeds_core_t st;
    mistbeds_load(st);
    const auto forest = mist_forest(st.grid);
    fact(forest.node_count() == mist_n && forest.edge_count() == 0,
         "the packed bed spans 108 cells with ZERO pipe arcs");
    const auto [parents, dist] = mist_live(st.grid);
    const std::vector<uintlen_t> od = mist_oracle_dists(st.grid);
    bool same = true;
    for (uintlen_t i = 0; i < mist_n; ++i)
      same = same && dist[i] == od[i];
    fact(same && dist[mist_tank_cell] == 0 && mist_wet_of(st.grid, dist) == 1,
         "the lib dijkstra and the BFS oracle agree on the packed bed");
  }
  {
    // the all-open bed : lib dijkstra == BFS over all 108 cells
    std::array<std::string, mist_h> grid{};
    for (uintlen_t r = 0; r < mist_h; ++r)
      grid[r] = std::string(mist_w, '#');
    for (uintlen_t r = 1; r + 1 < mist_h; ++r)
      for (uintlen_t c = 1; c + 1 < mist_w; ++c)
        grid[r][c] = '.';
    grid[1][1] = 'T';
    for (uintlen_t f = 0; f < mist_flowers; ++f)
      grid[mist_flower_rc[f][0]][mist_flower_rc[f][1]] = 'f';
    const auto forest = mist_forest(grid);
    const std::vector<uintlen_t> weights(forest.edge_count(), 1);
    const auto [parents, dist] =
        calculate_shortest_positive_path_distanced<version_t{}>(
            mist_tank_cell, forest, weights);
    const std::vector<uintlen_t> od = mist_oracle_dists(grid);
    bool same = true;
    for (uintlen_t i = 0; i < mist_n; ++i)
      same = same && dist[i] == od[i];
    fact(same && mist_wet_of(grid, dist) == 70,
         "on the all-open bed the lib dijkstra == BFS , all 70 cells wet");
    fact(forest.edge_count() == 246,
         "the all-open bed carries 246 arcs ( 123 adjacent pairs , both "
         "ways )");
    // the parents are true neighbours along the settled tree
    bool tree = true;
    for (uintlen_t r = 0; r < mist_h; ++r)
      for (uintlen_t c = 0; c < mist_w; ++c) {
        const uintlen_t cell = mist_cell(r, c);
        if (dist[cell] == mist_inf || cell == mist_tank_cell)
          continue;
        const uintlen_t par = parents[cell];
        bool near = false;
        for (uintlen_t d = 0; d < 4; ++d) {
          const int nr = int(r) + mist_dirs[d][0];
          const int nc = int(c) + mist_dirs[d][1];
          if (nr < 0 || nc < 0 || nr >= int(mist_h) || nc >= int(mist_w))
            continue;
          if (mist_cell(uintlen_t(nr), uintlen_t(nc)) == par)
            near = true;
        }
        tree = tree && near && dist[par] + 1 == dist[cell];
      }
    fact(tree, "every wet cell hangs off a true neighbour ( parents law )");
  }
  {
    // the corridor + the par
    fact(mist_corridor_size() == 26 && mist_par() == 34,
         "the designed corridor is 26 valves , the par 34 ( pinned )");
  }
  {
    // 'o' opens the valve under the wrench
    tui_app_t app = make_mistbeds_app();
    std::string frames;
    tui_host_t::run_scripted(app, "o", 1, frames);
    fact(mistbeds_last_digest(frames) == "[D] c1,2 o1 w2 f0/5 ko mp",
         "'o' opens the first valve -- the tank and it are wet");
    tui_app_t app2 = make_mistbeds_app();
    std::string frames2;
    tui_host_t::run_scripted(app2, "ox", 1, frames2);
    fact(mistbeds_last_digest(frames2) == "[D] c1,2 o0 w1 f0/5 kx mp",
         "'x' clogs the valve back shut");
  }
  {
    // the wrench walks : four different keys , four different streams
    tui_app_t a = make_mistbeds_app();
    tui_app_t b = make_mistbeds_app();
    tui_app_t c = make_mistbeds_app();
    tui_app_t d = make_mistbeds_app();
    std::string fa, fb, fc, fd;
    tui_host_t::run_scripted(a, "l", 2, fa);
    tui_host_t::run_scripted(b, "j", 2, fb);
    tui_host_t::run_scripted(c, "o", 2, fc);
    tui_host_t::run_scripted(d, "p", 2, fd);
    fact(fa != fb && fb != fc && fc != fd && fa != fc && fb != fd && fa != fd,
         "scripts l / j / o / p render four different frame streams");
  }
  {
    // the pressure overlay paints digits on the wet pipe
    tui_app_t a = make_mistbeds_app();
    tui_app_t b = make_mistbeds_app();
    std::string fa, fb;
    tui_host_t::run_scripted(a, "op", 2, fa);
    tui_host_t::run_scripted(b, "o", 2, fb);
    fact(fa != fb, "'p' paints the pressure digits over the wet pipe");
  }
  {
    // a clamped wrench : the border refuses
    tui_app_t app = make_mistbeds_app();
    std::string frames;
    tui_host_t::run_scripted(app, "hh", 1, frames);
    fact(mistbeds_last_digest(frames) == "[D] c1,1 o0 w1 f0/5 kh mp",
         "'hh' walks the wrench onto the tank column ( clamped at the wall )");
  }
  {
    // the flower refuses a valve
    tui_app_t app = make_mistbeds_app();
    std::string frames;
    tui_host_t::run_scripted(app, "jllo", 1, frames);
    fact(mistbeds_last_digest(frames) == "[D] c2,4 o0 w1 f0/5 ko mp",
         "the wrench on a flower bed refuses a valve ( no state change )");
  }
  {
    // determinism + the audit
    tui_app_t a = make_mistbeds_app();
    tui_app_t b = make_mistbeds_app();
    std::string fa, fb;
    tui_host_t::run_scripted(a, "loxr", 4, fa);
    tui_host_t::run_scripted(b, "loxr", 4, fb);
    fact(fa == fb, "the same script twice renders byte-identical streams");
    const char *why = "";
    fact(mistbeds_audit_frames(fa, 8, why),
         "the 8-frame stream audits clean (24x80 , CSI-clean , prefix)");
  }
  {
    // the frame audit : 12 frames via run_scripted
    tui_app_t app = make_mistbeds_app();
    std::string frames;
    tui_host_t::run_scripted(app, "opxp", 8, frames);
    const char *why = "";
    fact(mistbeds_audit_frames(frames, 12, why),
         "the 12-frame stream audits clean (24x80 , CSI-clean , prefix)");
  }
  {
    // the idle frames : empty input still renders a settled frame
    tui_app_t app = make_mistbeds_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app, "", 5, frames);
    fact(steps == 5 && frames.size() == 5 * mist_frame_bytes,
         "an empty script with settle 5 renders 5 idle frames");
    fact(frames.substr(0, mist_frame_bytes) !=
             frames.substr(3 * mist_frame_bytes),
         "idle frames animate ( the pulse char turns ) but the digest holds");
    fact(mistbeds_last_digest(frames) == "[D] c1,2 o0 w1 f0/5 k. mp",
         "5 idle ticks leave the state untouched");
  }
  {
    // the repack key restores the opening digest
    tui_app_t app = make_mistbeds_app();
    std::string frames;
    tui_host_t::run_scripted(app, "lojpr", 0, frames);
    fact(mistbeds_last_digest(frames) == "[D] c1,2 o0 w1 f0/5 kr mp",
         "'r' after five actions restores the packed bed");
  }
  {
    // unknown keys are ignored ( no state , no flash )
    tui_app_t app = make_mistbeds_app();
    std::string frames;
    tui_host_t::run_scripted(app, "zzz", 1, frames);
    fact(mistbeds_last_digest(frames) == "[D] c1,2 o0 w1 f0/5 k. mp",
         "unknown keys change nothing");
  }
  {
    // 'q' quits after one kept frame
    tui_app_t app = make_mistbeds_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app, "lq", 0, frames);
    fact(steps == 1 && frames.size() == 1 * mist_frame_bytes,
         "'q' quits after one kept frame ( the goodbye frame is dropped )");
  }
  {
    // the winning corridor : every flower drinks within par
    tui_app_t app = make_mistbeds_app();
    std::string frames;
    tui_host_t::run_scripted(app, mist_win_script(), 2, frames);
    fact(mistbeds_last_digest(frames) == "[D] c7,9 o26 w32 f5/5 ko mM",
         "the corridor script crowns the mist ( every flower drinks )");
    bool banner = false;
    for (uintlen_t frame = 0; frame + mist_frame_bytes <= frames.size();
         frame += mist_frame_bytes)
      banner = banner || frames.find("THE MIST CROWNED", frame + 7) <
                             frame + mist_frame_bytes;
    fact(banner, "the crowning frames carry the THE MIST CROWNED banner");
  }
  {
    // the end-to-end piped face : the capture ends in the goodbye frame
    tui_host_t host_a;
    tui_app_t app = make_mistbeds_app();
    std::string capture;
    host_a.run_piped(app, "loq", 2, capture);
    tui_host_t host_b;
    tui_app_t app2 = make_mistbeds_app();
    std::string capture2;
    host_b.run_piped(app2, "kq", 2, capture2);
    const bool whole = capture.size() >= mist_frame_bytes &&
                       capture2.size() >= mist_frame_bytes;
    fact(whole, "run_piped captures whole frames end-to-end ( both queues )");
    const std::string tail =
        whole ? capture.substr(capture.size() - mist_frame_bytes)
              : std::string();
    fact(whole && tail.compare(0, 7, "\x1b[2J\x1b[H") == 0 &&
             tail.find("THE MIST BEDS closed") != std::string::npos,
         "the piped capture ends in the whole goodbye frame");
  }
  std::printf("mistbeds: %d facts, %d failed\n", total, failed);
  return failed == 0;
}

// >= 1000 deterministic seeded checks : random valve beds ( lib
// dijkstra vs the queue-BFS oracle over every cell + the parent law )
// , then random key scripts replayed through the real app vs the
// independent model .
inline int run_mistbeds_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  using namespace mistbeds_detail;
  uint64_t state = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks = 0;
  uintlen_t fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 1000;
  // arm A : random beds -- lib dijkstra vs the BFS oracle
  for (uintlen_t round = 0; round < rounds; ++round) {
    std::array<std::string, mist_h> grid{};
    for (uintlen_t r = 0; r < mist_h; ++r) {
      std::string line(mist_w, '#');
      if (r >= 1 && r + 1 < mist_h)
        for (uintlen_t c = 1; c + 1 < mist_w; ++c)
          if (mistbeds_next(state) % 100u < 55u)
            line[c] = '.';
      grid[r] = line;
    }
    grid[1][1] = 'T';
    for (uintlen_t f = 0; f < mist_flowers; ++f)
      grid[mist_flower_rc[f][0]][mist_flower_rc[f][1]] = 'f';
    const auto forest = mist_forest(grid);
    const std::vector<uintlen_t> weights(forest.edge_count(), 1);
    const auto [parents, dist] =
        calculate_shortest_positive_path_distanced<version_t{}>(
            mist_tank_cell, forest, weights);
    const std::vector<uintlen_t> od = mist_oracle_dists(grid);
    bool same = true;
    for (uintlen_t i = 0; i < mist_n; ++i)
      same = same && dist[i] == od[i];
    ++checks;
    if (!same)
      ++fails;
    bool tree = true;
    for (uintlen_t r = 0; r < mist_h; ++r)
      for (uintlen_t c = 0; c < mist_w; ++c) {
        const uintlen_t cell = mist_cell(r, c);
        if (od[cell] == mist_inf || cell == mist_tank_cell)
          continue;
        const uintlen_t par = parents[cell];
        bool near = false;
        for (uintlen_t d = 0; d < 4; ++d) {
          const int nr = int(r) + mist_dirs[d][0];
          const int nc = int(c) + mist_dirs[d][1];
          if (nr < 0 || nc < 0 || nr >= int(mist_h) || nc >= int(mist_w))
            continue;
          if (mist_cell(uintlen_t(nr), uintlen_t(nc)) == par)
            near = true;
        }
        tree = tree && near && od[par] + 1 == od[cell] && dist[par] != mist_inf;
      }
    ++checks;
    if (!tree)
      ++fails;
  }
  // arm B : random key scripts through the real app vs the model ( no
  // 'q' -- a quit key ends the stream early and the size pin would be a
  // lie ; the quit face is pinned in the facts above )
  const char key_set[] = "hjklwasdoxpr";
  for (uintlen_t round = 0; round < rounds; ++round) {
    const uintlen_t len = 1 + uintlen_t(mistbeds_next(state) % 14u);
    std::string script;
    for (uintlen_t idx = 0; idx < len; ++idx)
      script += key_set[mistbeds_next(state) % (sizeof key_set - 1)];
    tui_app_t app = make_mistbeds_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 2, frames);
    mistbeds_model_t model;
    model.load();
    for (char k : script)
      model.key(k);
    ++checks;
    if (mistbeds_last_digest(frames) != model.digest())
      ++fails;
    ++checks;
    if (frames.size() != (script.size() + 2) * mist_frame_bytes)
      ++fails;
  }
  std::printf("mistbeds selffuzz: %llu checks, %llu failed\n",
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
inline int
run_test_graph_users_tui_live_comp_agent_e_usage_mistbeds(int argc,
                                                          char **argv) {
  (void)argc;
  (void)argv;
  // ( 0 , 0 ) = the entry 's own defaults ( the rounds count + the golden seed
  // ) .
  return run_mistbeds_selffuzz(0, 0);
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_live_comp_agent_e_mistbeds_FILE_
