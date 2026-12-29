/*MIT License

Copyright (c) 2026 Mjz86

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software") to deal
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
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_c_ringwar_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_c_ringwar_FILE_
#include "../../../../../byte_str/formatting/format.hpp"
#include "../../../../scc_components.hpp"
#include "../../../tui_host.hpp"

// TURN-BASED project 1 -- RINGWAR ( agent_c , the scc_components face ) :
// a territory duel on a 6x9 field . amber and cobalt alternate turns ,
// every turn places ONE directed arrow ( or shatters one ) , and the
// board IS the digraph : EVERY action re-runs the lib Tarjan SCC from
// scratch ( calculate_strongly_connected_components_with_index over the
// live arc set ) and the letters ARE the recomputed partition -- a cell
// is a player 's land exactly when it sits in the same strongly
// connected component as that player 's keep , so closing a ring
// re-labels a whole territory in one settle . first side to 12 land
// cells ( or the larger land at round 40 ) takes the field . the app
// state rides the std::function 's captures ( cause : the keys ;
// effect : the frame ) .
namespace mjz::graph_ns::test_ns {
namespace ringwar_detail {

using namespace mjz;
using namespace mjz::graph_ns;

inline constexpr uintlen_t rw_w = 9;
inline constexpr uintlen_t rw_h = 6;
inline constexpr uintlen_t rw_n = rw_w * rw_h;
inline constexpr uintlen_t rw_frame_bytes = uintlen_t(7 + 24 * 81);
inline constexpr uintlen_t rw_keep_a = rw_w + 1;     // (1,1) amber keep
inline constexpr uintlen_t rw_keep_b = 4 * rw_w + 7; // (4,7) cobalt keep
inline constexpr uintlen_t rw_win_land = 12;
inline constexpr uintlen_t rw_round_cap = 40;

struct rw_state_t {
  std::array<unsigned char, rw_n>
      he{}; // slot (r,c) : bit0 (r,c)->(r,c+1) , bit1 back
  std::array<unsigned char, rw_n>
      vs{}; // slot (r,c) : bit0 (r,c)->(r+1,c) , bit1 back
  int cur_r{1}, cur_c{1};
  char facing{'-'};
  uintlen_t turn{};
  char mover{'A'};
  bool overlay{};
  char outcome{'p'}; // p playing , A amber , B cobalt , D drawn
  std::string msg{"close a ring around your keep -- land is the scc"};
  bool quit{};
  uintlen_t tick{};
};

inline uintlen_t rw_cell(uintlen_t r, uintlen_t c) noexcept {
  return r * rw_w + c;
}

inline void rw_load(rw_state_t &st) noexcept {
  st.he.fill(0);
  st.vs.fill(0);
  st.cur_r = 1;
  st.cur_c = 1;
  st.facing = '-';
  st.turn = 0;
  st.mover = 'A';
  st.overlay = false;
  st.outcome = 'p';
  st.msg = "close a ring around your keep -- land is the scc";
  st.quit = false;
}

inline void rw_pad(const std::string &line, std::string &out) noexcept {
  const std::string fixed = line.substr(0, 80);
  out += fixed;
  if (fixed.size() < 80)
    out.append(80 - fixed.size(), ' ');
  out += '\n';
}

template <class StrT> inline std::string rw_std_str(const StrT &s) noexcept {
  return std::string(s.data(), s.data() + s.length());
}

// the live recompute : a FRESH lib Tarjan SCC over every arc of the
// current board -- the partition , the land counts , the arc census .
struct rw_view_t {
  std::array<uintlen_t, rw_n> comp{};
  std::array<uintlen_t, rw_n> size{};
  uintlen_t comps{};
  uintlen_t arcs{};
  uintlen_t land_a{};
  uintlen_t land_b{};
};

inline void rw_build_rows(const rw_state_t &st,
                          std::vector<std::vector<uintlen_t>> &rows) noexcept {
  rows.assign(rw_n, {});
  for (uintlen_t r = 0; r < rw_h; ++r)
    for (uintlen_t c = 0; c + 1 < rw_w; ++c) {
      const uintlen_t self = rw_cell(r, c);
      if (unsigned(st.he[self]) & 1u)
        rows[self].push_back(self + 1);
      if (unsigned(st.he[self]) & 2u)
        rows[self + 1].push_back(self);
    }
  for (uintlen_t r = 0; r + 1 < rw_h; ++r)
    for (uintlen_t c = 0; c < rw_w; ++c) {
      const uintlen_t self = rw_cell(r, c);
      if (unsigned(st.vs[self]) & 1u)
        rows[self].push_back(self + rw_w);
      if (unsigned(st.vs[self]) & 2u)
        rows[self + rw_w].push_back(self);
    }
}

inline void rw_recompute(const rw_state_t &st, rw_view_t &v) noexcept {
  std::vector<std::vector<uintlen_t>> rows;
  rw_build_rows(st, rows);
  const auto net = make_basic_forest(rows);
  const auto pr = calculate_strongly_connected_components_with_index(net);
  const auto &sccs = pr.first;
  const auto &idx = pr.second;
  v.comps = sccs.node_count();
  v.size.fill(0);
  v.arcs = 0;
  for (uintlen_t r = 0; r < rw_h; ++r)
    for (uintlen_t c = 0; c + 1 < rw_w; ++c) {
      const uintlen_t self = rw_cell(r, c);
      v.arcs += (unsigned(st.he[self]) & 1u) ? 1u : 0u;
      v.arcs += (unsigned(st.he[self]) & 2u) ? 1u : 0u;
    }
  for (uintlen_t r = 0; r + 1 < rw_h; ++r)
    for (uintlen_t c = 0; c < rw_w; ++c) {
      const uintlen_t self = rw_cell(r, c);
      v.arcs += (unsigned(st.vs[self]) & 1u) ? 1u : 0u;
      v.arcs += (unsigned(st.vs[self]) & 2u) ? 1u : 0u;
    }
  for (uintlen_t i = 0; i < rw_n; ++i) {
    v.comp[i] = idx[i];
    ++v.size[idx[i]];
  }
  v.land_a = 0;
  v.land_b = 0;
  for (uintlen_t i = 0; i < rw_n; ++i) {
    if (v.comp[i] == v.comp[rw_keep_a])
      ++v.land_a;
    if (v.comp[i] == v.comp[rw_keep_b])
      ++v.land_b;
  }
}

inline std::string rw_digest(const rw_state_t &st,
                             const rw_view_t &v) noexcept {
  std::string out = "[D] turn ";
  out += st.mover;
  out += " curs ";
  out += std::to_string(unsigned(st.cur_r));
  out += ',';
  out += std::to_string(unsigned(st.cur_c));
  out += " f";
  out += st.facing;
  out += " a";
  out += std::to_string(unsigned(v.arcs));
  out += " n";
  out += std::to_string(unsigned(v.comps));
  out += " la";
  out += std::to_string(unsigned(v.land_a));
  out += " lb";
  out += std::to_string(unsigned(v.land_b));
  out += " t";
  out += std::to_string(unsigned(st.turn));
  out += " o";
  out += std::to_string(unsigned(st.overlay ? 1u : 0u));
  out += " c";
  out += st.outcome;
  return out;
}

// the settle after every placement : recompute the scc partition and
// call the win / the round cap
inline void rw_settle(rw_state_t &st) noexcept {
  if (st.outcome != 'p')
    return;
  rw_view_t v;
  rw_recompute(st, v);
  if (v.land_a >= rw_win_land || v.land_b >= rw_win_land) {
    st.outcome = v.land_a == v.land_b  ? st.mover
                 : v.land_a > v.land_b ? 'A'
                                       : 'B';
    st.msg = "THE RING CLOSES -- the field is taken";
    return;
  }
  if (st.turn >= rw_round_cap) {
    st.outcome = v.land_a > v.land_b ? 'A' : v.land_b > v.land_a ? 'B' : 'D';
    st.msg = "round forty -- the horns call the field";
  }
}

// the facing slot : which pair-array cell + which bit the direction at
// ( r , c ) lives in ; false when the edge is off the board
inline bool rw_slot(rw_state_t &st, int r, int c, char dir,
                    unsigned char *&slot, unsigned &bit) noexcept {
  if (dir == 'd' && c + 1 < int(rw_w)) {
    slot = &st.he[rw_cell(uintlen_t(r), uintlen_t(c))];
    bit = 1u;
    return true;
  }
  if (dir == 'a' && c > 0) {
    slot = &st.he[rw_cell(uintlen_t(r), uintlen_t(c - 1))];
    bit = 2u;
    return true;
  }
  if (dir == 's' && r + 1 < int(rw_h)) {
    slot = &st.vs[rw_cell(uintlen_t(r), uintlen_t(c))];
    bit = 1u;
    return true;
  }
  if (dir == 'w' && r > 0) {
    slot = &st.vs[rw_cell(uintlen_t(r - 1), uintlen_t(c))];
    bit = 2u;
    return true;
  }
  return false;
}

inline bool rw_try_step(rw_state_t &st, int dr, int dc) noexcept {
  const int nr = st.cur_r + dr;
  const int nc = st.cur_c + dc;
  if (nr < 0 || nc < 0 || nr >= int(rw_h) || nc >= int(rw_w)) {
    st.msg = "the world has edges -- blocked";
    return false;
  }
  st.cur_r = nr;
  st.cur_c = nc;
  st.msg = "the bow rides to (" + std::to_string(unsigned(nr)) + "," +
           std::to_string(unsigned(nc)) + ")";
  return true;
}

inline void rw_apply_key(rw_state_t &st, char key) noexcept {
  if (st.quit)
    return;
  if (key == 'q') {
    st.quit = true;
    return;
  }
  if (st.outcome != 'p' && key != 'o' && key != 'r')
    return; // the field is called : only the overlays answer
  int dr = 0, dc = 0;
  if (key == 'h')
    dc = -1;
  if (key == 'l')
    dc = 1;
  if (key == 'k')
    dr = -1;
  if (key == 'j')
    dr = 1;
  if (dr != 0 || dc != 0) {
    rw_try_step(st, dr, dc);
    return;
  }
  if (key == 'w' || key == 'a' || key == 's' || key == 'd') {
    st.facing = key;
    unsigned char *slot = nullptr;
    unsigned bit = 0;
    if (!rw_slot(st, st.cur_r, st.cur_c, key, slot, bit)) {
      st.msg = "the world has edges -- nothing to crown";
      return;
    }
    if (unsigned(*slot) & bit) {
      st.msg = "an arrow already flies there";
      return;
    }
    *slot = static_cast<unsigned char>(unsigned(*slot) | bit);
    ++st.turn;
    st.msg = key == 'w'   ? "a northward arrow flies"
             : key == 'a' ? "a westward arrow flies"
             : key == 's' ? "a southward arrow flies"
                          : "an eastward arrow flies";
    rw_settle(st);
    st.mover = st.mover == 'A' ? 'B' : 'A';
    return;
  }
  switch (key) {
  case 'x': {
    if (st.facing == '-') {
      st.msg = "face a way first ( wasd )";
      break;
    }
    unsigned char *slot = nullptr;
    unsigned bit = 0;
    if (!rw_slot(st, st.cur_r, st.cur_c, st.facing, slot, bit)) {
      st.msg = "the world has edges -- nothing to shatter";
      break;
    }
    if (!(unsigned(*slot) & bit)) {
      st.msg = "no arrow there to shatter";
      break;
    }
    *slot = static_cast<unsigned char>(unsigned(*slot) & ~bit);
    ++st.turn;
    st.msg = "an arrow shatters";
    rw_settle(st);
    st.mover = st.mover == 'A' ? 'B' : 'A';
    break;
  }
  case 'o':
    st.overlay = !st.overlay;
    st.msg = st.overlay ? "scc overlay on -- the partition digits"
                        : "scc overlay off";
    break;
  case 'r':
    rw_load(st);
    st.msg = "the field resets -- the horns fall silent";
    break;
  default:
    break; // unknown keys are ignored
  }
}

inline void rw_render(const rw_state_t &st, std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const char pulse[4] = {'|', '/', '-', '\\'};
  std::string title = "RINGWAR -- the turn of arrows ";
  title += pulse[st.tick % 4];
  rw_pad(std::string(80, ' ').replace((80 - title.size()) / 2, title.size(),
                                      title),
         out);
  rw_pad(" keys: hjkl=curs  wasd=crown arrow  x=shatter  o=scc overlay  "
         " r=reset  q=quit",
         out);
  rw_view_t v;
  rw_recompute(st, v);
  std::string hud = " ";
  hud += st.mover;
  hud += " to move --";
  hud += rw_std_str(mjz::bstr_ns::format_ns::format(
      mjz::bstr_ns::format_ns::fmt_litteral_ns::operator_fmt<
          version_t{},
          " A-land {}/12  B-land {}/12  comps {}  arcs {}  round {}/40">(),
      unsigned(v.land_a), unsigned(v.land_b), unsigned(v.comps),
      unsigned(v.arcs), unsigned(st.turn)));
  rw_pad(hud, out);
  rw_pad(std::string(" >> ") + st.msg, out);
  // the board : every cell is a node of the live digraph
  for (uintlen_t r = 0; r < rw_h; ++r) {
    std::string line = "  ";
    for (uintlen_t c = 0; c < rw_w; ++c) {
      const uintlen_t self = rw_cell(r, c);
      char cell = '.';
      if (st.overlay) {
        cell = char('0' + (v.comp[self] % 10u));
      } else if (self == rw_keep_a) {
        cell = 'A';
      } else if (self == rw_keep_b) {
        cell = 'B';
      } else if (v.comp[self] == v.comp[rw_keep_a]) {
        cell = 'o';
      } else if (v.comp[self] == v.comp[rw_keep_b]) {
        cell = 'x';
      } else if (v.size[v.comp[self]] >= 2) {
        cell = char('a' + (v.comp[self] % 23u));
      }
      if (int(r) == st.cur_r && int(c) == st.cur_c) {
        if (st.overlay)
          cell = '*';
        else if (cell >= 'A' && cell <= 'Z')
          cell = char(cell + 32);
        else if (cell == '.')
          cell = '@';
      }
      line += cell;
      if (c + 1 < rw_w) {
        const unsigned bits = unsigned(st.he[self]);
        line += bits == 3u ? '=' : bits == 1u ? '>' : bits == 2u ? '<' : ' ';
      }
    }
    rw_pad(line, out);
    if (r + 1 < rw_h) {
      std::string slab = "  ";
      for (uintlen_t c = 0; c < rw_w; ++c) {
        const unsigned bits = unsigned(st.vs[rw_cell(r, c)]);
        slab += bits == 3u ? '|' : bits == 1u ? 'v' : bits == 2u ? '^' : ' ';
        if (c + 1 < rw_w)
          slab += ' ';
      }
      rw_pad(slab, out);
    }
  }
  rw_pad(" " + rw_digest(st, v), out);
  rw_pad(" legend: A B keeps  o x ring land  = v ^ < > arrows  a..w rings",
         out);
  if (st.outcome == 'A')
    rw_pad(" >>> AMBER TAKES THE FIELD -- the ring closes <<<", out);
  else if (st.outcome == 'B')
    rw_pad(" >>> COBALT TAKES THE FIELD -- the ring closes <<<", out);
  else if (st.outcome == 'D')
    rw_pad(" >>> FORTY ROUNDS -- the field is drawn <<<", out);
  else
    rw_pad("", out);
  while (out.size() < rw_frame_bytes)
    rw_pad("", out);
  out.resize(rw_frame_bytes);
}

} // namespace ringwar_detail

// the app face : the closure 's captures ARE the state .
inline tui_app_t make_ringwar_app() noexcept {
  ringwar_detail::rw_state_t st{};
  ringwar_detail::rw_load(st);
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      ringwar_detail::rw_apply_key(st, key);
    ++st.tick;
    ringwar_detail::rw_render(st, io);
    if (st.quit) {
      const std::string bye_title =
          "RINGWAR closed -- the arrows keep their own counsel";
      const std::string bye_line = std::string(80, ' ').replace(
          (80 - bye_title.size()) / 2, bye_title.size(), bye_title);
      io.replace(uintlen_t(7), 80, bye_line);
      return false;
    }
    return true;
  };
  return app;
}

namespace ringwar_detail {

inline bool rw_audit_frames(const std::string &frames, uintlen_t expect_count,
                            const char *&why) {
  why = "";
  if (frames.size() % rw_frame_bytes != 0) {
    why = "frame stream is not a whole number of 1951-byte frames";
    return false;
  }
  const uintlen_t count = frames.size() / rw_frame_bytes;
  if (count != expect_count) {
    why = "frame count mismatch";
    return false;
  }
  for (uintlen_t frame = 0; frame < count; ++frame) {
    const std::string one =
        frames.substr(uintlen_t(frame) * rw_frame_bytes, rw_frame_bytes);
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

inline std::string rw_last_digest(const std::string &frames) {
  if (frames.size() < rw_frame_bytes)
    return "";
  const std::string last =
      frames.substr(frames.size() - rw_frame_bytes, rw_frame_bytes);
  const uintlen_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  const uintlen_t end = last.find('\n', hit);
  std::string out = last.substr(hit, end - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}

inline uint64_t rw_next(uint64_t &state) noexcept {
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
// shared code with the app 's transition path -- mutual-reachability
// BFS stands in for the lib Tarjan
struct rw_model_t {
  std::array<unsigned char, rw_n> he{};
  std::array<unsigned char, rw_n> vs{};
  int cur_r{1}, cur_c{1};
  char facing{'-'};
  uintlen_t turn{};
  char mover{'A'};
  bool overlay{};
  char outcome{'p'};

  void load() {
    he.fill(0);
    vs.fill(0);
    cur_r = 1;
    cur_c = 1;
    facing = '-';
    turn = 0;
    mover = 'A';
    overlay = false;
    outcome = 'p';
  }
  std::vector<std::vector<uintlen_t>> rows() const {
    std::vector<std::vector<uintlen_t>> out(rw_n);
    for (uintlen_t r = 0; r < rw_h; ++r)
      for (uintlen_t c = 0; c + 1 < rw_w; ++c) {
        const uintlen_t self = r * rw_w + c;
        if (unsigned(he[self]) & 1u)
          out[self].push_back(self + 1);
        if (unsigned(he[self]) & 2u)
          out[self + 1].push_back(self);
      }
    for (uintlen_t r = 0; r + 1 < rw_h; ++r)
      for (uintlen_t c = 0; c < rw_w; ++c) {
        const uintlen_t self = r * rw_w + c;
        if (unsigned(vs[self]) & 1u)
          out[self].push_back(self + rw_w);
        if (unsigned(vs[self]) & 2u)
          out[self + rw_w].push_back(self);
      }
    return out;
  }
  void reach_from(uintlen_t src, const std::vector<std::vector<uintlen_t>> &adj,
                  std::array<char, rw_n> &mark) const {
    mark.fill(0);
    std::vector<uintlen_t> stack;
    mark[src] = 1;
    stack.push_back(src);
    while (!stack.empty()) {
      const uintlen_t cur = stack.back();
      stack.pop_back();
      for (uintlen_t to : adj[cur])
        if (!mark[to]) {
          mark[to] = 1;
          stack.push_back(to);
        }
    }
  }
  // comp[ i ] = the smallest member of i 's mutual class
  void partition(std::array<uintlen_t, rw_n> &comp, uintlen_t &comps) const {
    const auto adj = rows();
    std::vector<std::array<char, rw_n>> reach(rw_n);
    for (uintlen_t i = 0; i < rw_n; ++i)
      reach_from(i, adj, reach[i]);
    comps = 0;
    std::array<char, rw_n> done{};
    done.fill(0);
    for (uintlen_t i = 0; i < rw_n; ++i) {
      if (done[i])
        continue;
      ++comps;
      for (uintlen_t j = i; j < rw_n; ++j)
        if (!done[j] && reach[i][j] && reach[j][i]) {
          comp[j] = i;
          done[j] = 1;
        }
    }
  }
  uintlen_t arc_count() const {
    uintlen_t n = 0;
    for (uintlen_t i = 0; i < rw_n; ++i) {
      n += (unsigned(he[i]) & 1u) ? 1u : 0u;
      n += (unsigned(he[i]) & 2u) ? 1u : 0u;
      n += (unsigned(vs[i]) & 1u) ? 1u : 0u;
      n += (unsigned(vs[i]) & 2u) ? 1u : 0u;
    }
    return n;
  }
  std::string digest() const {
    std::array<uintlen_t, rw_n> comp{};
    uintlen_t comps = 0;
    partition(comp, comps);
    uintlen_t la = 0, lb = 0;
    for (uintlen_t i = 0; i < rw_n; ++i) {
      la += comp[i] == comp[rw_keep_a] ? 1u : 0u;
      lb += comp[i] == comp[rw_keep_b] ? 1u : 0u;
    }
    std::string out = "[D] turn ";
    out += mover;
    out += " curs ";
    out += std::to_string(unsigned(cur_r));
    out += ',';
    out += std::to_string(unsigned(cur_c));
    out += " f";
    out += facing;
    out += " a";
    out += std::to_string(unsigned(arc_count()));
    out += " n";
    out += std::to_string(unsigned(comps));
    out += " la";
    out += std::to_string(unsigned(la));
    out += " lb";
    out += std::to_string(unsigned(lb));
    out += " t";
    out += std::to_string(unsigned(turn));
    out += " o";
    out += std::to_string(unsigned(overlay ? 1u : 0u));
    out += " c";
    out += outcome;
    return out;
  }
  void settle() {
    if (outcome != 'p')
      return;
    std::array<uintlen_t, rw_n> comp{};
    uintlen_t comps = 0;
    partition(comp, comps);
    uintlen_t la = 0, lb = 0;
    for (uintlen_t i = 0; i < rw_n; ++i) {
      la += comp[i] == comp[rw_keep_a] ? 1u : 0u;
      lb += comp[i] == comp[rw_keep_b] ? 1u : 0u;
    }
    if (la >= rw_win_land || lb >= rw_win_land) {
      outcome = la == lb ? mover : (la > lb ? 'A' : 'B');
      return;
    }
    if (turn >= rw_round_cap)
      outcome = la > lb ? 'A' : (lb > la ? 'B' : 'D');
  }
  void key(char k) {
    if (outcome != 'p' && k != 'o' && k != 'r')
      return;
    int dr = 0, dc = 0;
    if (k == 'h')
      dc = -1;
    if (k == 'l')
      dc = 1;
    if (k == 'k')
      dr = -1;
    if (k == 'j')
      dr = 1;
    if (dr != 0 || dc != 0) {
      const int nr = cur_r + dr;
      const int nc = cur_c + dc;
      if (nr < 0 || nc < 0 || nr >= int(rw_h) || nc >= int(rw_w))
        return;
      cur_r = nr;
      cur_c = nc;
      return;
    }
    if (k == 'w' || k == 'a' || k == 's' || k == 'd') {
      facing = k;
      int sr = cur_r, sc = cur_c;
      unsigned char *slot = nullptr;
      unsigned bit = 0;
      if (k == 'd' && cur_c + 1 < int(rw_w)) {
        slot = &he[uintlen_t(sr) * rw_w + uintlen_t(sc)];
        bit = 1u;
      } else if (k == 'a' && cur_c > 0) {
        slot = &he[uintlen_t(sr) * rw_w + uintlen_t(sc - 1)];
        bit = 2u;
      } else if (k == 's' && cur_r + 1 < int(rw_h)) {
        slot = &vs[uintlen_t(sr) * rw_w + uintlen_t(sc)];
        bit = 1u;
      } else if (k == 'w' && cur_r > 0) {
        slot = &vs[uintlen_t(sr - 1) * rw_w + uintlen_t(sc)];
        bit = 2u;
      } else {
        return;
      }
      if (unsigned(*slot) & bit)
        return;
      *slot = static_cast<unsigned char>(unsigned(*slot) | bit);
      ++turn;
      settle();
      mover = mover == 'A' ? 'B' : 'A';
      return;
    }
    if (k == 'x') {
      if (facing == '-')
        return;
      int sr = cur_r, sc = cur_c;
      unsigned char *slot = nullptr;
      unsigned bit = 0;
      if (facing == 'd' && cur_c + 1 < int(rw_w)) {
        slot = &he[uintlen_t(sr) * rw_w + uintlen_t(sc)];
        bit = 1u;
      } else if (facing == 'a' && cur_c > 0) {
        slot = &he[uintlen_t(sr) * rw_w + uintlen_t(sc - 1)];
        bit = 2u;
      } else if (facing == 's' && cur_r + 1 < int(rw_h)) {
        slot = &vs[uintlen_t(sr) * rw_w + uintlen_t(sc)];
        bit = 1u;
      } else if (facing == 'w' && cur_r > 0) {
        slot = &vs[uintlen_t(sr - 1) * rw_w + uintlen_t(sc)];
        bit = 2u;
      } else {
        return;
      }
      if (!(unsigned(*slot) & bit))
        return;
      *slot = static_cast<unsigned char>(unsigned(*slot) & ~bit);
      ++turn;
      settle();
      mover = mover == 'A' ? 'B' : 'A';
      return;
    }
    if (k == 'o') {
      overlay = !overlay;
      return;
    }
    if (k == 'r')
      load();
  }
};

} // namespace ringwar_detail

// >= 1000 deterministic seeded checks : the lib Tarjan SCC vs a
// mutual-reachability BFS oracle on random digraphs , plus random key
// scripts replayed through the real app and the independent model .
inline int run_ringwar_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  using namespace ringwar_detail;
  uint64_t state = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks = 0;
  uintlen_t fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 1000;
  // arm A : the lib SCC partition vs the mutual-reachability oracle
  for (uintlen_t round = 0; round < rounds; ++round) {
    const uintlen_t sz = uintlen_t(3 + rw_next(state) % 12u);
    const uintlen_t ops = uintlen_t(rw_next(state) % (2u * sz + 1u));
    std::vector<std::vector<uintlen_t>> adj(sz);
    for (uintlen_t op = 0; op < ops; ++op) {
      const uintlen_t a = uintlen_t(rw_next(state) % sz);
      const uintlen_t b = uintlen_t(rw_next(state) % sz);
      adj[a].push_back(b); // duplicates and self loops ride verbatim
    }
    const auto net = make_basic_forest(adj);
    const auto pr = calculate_strongly_connected_components_with_index(net);
    const auto &sccs = pr.first;
    const auto &idx = pr.second;
    ++checks;
    if (sccs.node_count() == 0 || sccs.node_count() > sz)
      ++fails;
    // the oracle : reach tables both ways
    std::vector<std::vector<char>> reach(sz, std::vector<char>(sz, 0));
    for (uintlen_t src = 0; src < sz; ++src) {
      std::vector<uintlen_t> stack;
      reach[src][src] = 1;
      stack.push_back(src);
      while (!stack.empty()) {
        const uintlen_t cur = stack.back();
        stack.pop_back();
        for (uintlen_t to : adj[cur])
          if (!reach[src][to]) {
            reach[src][to] = 1;
            stack.push_back(to);
          }
      }
    }
    uintlen_t oracle_comps = 0;
    std::vector<char> done(sz, 0);
    for (uintlen_t i = 0; i < sz; ++i) {
      if (done[i])
        continue;
      ++oracle_comps;
      for (uintlen_t j = i; j < sz; ++j)
        if (!done[j] && reach[i][j] && reach[j][i])
          done[j] = 1;
    }
    ++checks;
    if (sccs.node_count() != oracle_comps)
      ++fails;
    for (uintlen_t u = 0; u < sz; ++u)
      for (uintlen_t w = u + 1; w < sz; ++w) {
        ++checks;
        if ((idx[u] == idx[w]) != bool(reach[u][w] && reach[w][u]))
          ++fails;
      }
    // every node lands in exactly one row
    std::vector<uintlen_t> members(sz, 0);
    for (uintlen_t i = 0; i < sz; ++i)
      ++members[idx[i]];
    for (uintlen_t i = 0; i < sz; ++i) {
      ++checks;
      if (members[idx[i]] == 0)
        ++fails;
    }
  }
  // arm B : random key scripts through the real app vs the model
  const std::string key_bag = "hjklwasdxor";
  for (uintlen_t round = 0; round < rounds; ++round) {
    rw_model_t model;
    model.load();
    std::string script;
    const uintlen_t len = uintlen_t(6 + rw_next(state) % 25);
    for (uintlen_t idx = 0; idx < len; ++idx)
      script += key_bag[uintlen_t(rw_next(state) % key_bag.size())];
    tui_app_t app = make_ringwar_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 3, frames);
    for (char k : script)
      model.key(k);
    ++checks;
    if (rw_last_digest(frames) != model.digest())
      ++fails;
    const char *why = "";
    ++checks;
    if (!rw_audit_frames(frames, uintlen_t(script.size() + 3), why))
      ++fails;
  }
  std::printf("ringwar self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(fails);
}

// 20+ hand-pinned deterministic facts : the lib SCC fields , the live
// partition , and the input-driven transitions ( scripts drive frames ) .
inline bool run_ringwar_facts() noexcept {
  using namespace ringwar_detail;
  int total = 0;
  int failed = 0;
  auto fact = [&](bool ok, const char *desc) {
    ++total;
    failed += !ok;
    std::printf("ringwar: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  };

  fact(rw_w == 9 && rw_h == 6 && rw_n == 54,
       "the duel field is 6 rows x 9 columns , 54 nodes");
  fact(rw_keep_a == rw_cell(1, 1) && rw_keep_b == rw_cell(4, 7),
       "the amber keep sits (1,1) , the cobalt keep (4,7)");
  // the lib Tarjan on a pinned scratch digraph
  {
    const auto net = make_basic_forest(
        std::vector<std::vector<uintlen_t>>{{1}, {2}, {0}, {2}, {}, {4}});
    const auto pr = calculate_strongly_connected_components_with_index(net);
    const auto &sccs = pr.first;
    const auto &idx = pr.second;
    fact(sccs.node_count() == 4, "the pinned 6-node digraph folds into 4 sccs");
    fact(idx[0] == idx[1] && idx[1] == idx[2] && idx[0] != idx[3] &&
             idx[4] != idx[5] && idx[5] != idx[2] && idx[3] != idx[5],
         "the 0-1-2 triangle is one scc , 3 / 4 / 5 three singletons");
    const auto plain = calculate_strongly_connected_components(net);
    fact(plain.node_count() == sccs.node_count(),
         "the plain face and the with_index face agree on the count");
  }
  // the opening board
  {
    tui_app_t app = make_ringwar_app();
    std::string frames;
    tui_host_t::run_scripted(app, "", 1, frames);
    fact(rw_last_digest(frames) ==
             "[D] turn A curs 1,1 f- a0 n54 la1 lb1 t0 o0 cp",
         "the opening board : 54 singleton sccs , one land each");
  }
  {
    tui_app_t app = make_ringwar_app();
    std::string frames;
    tui_host_t::run_scripted(app, "l", 0, frames);
    fact(rw_last_digest(frames) ==
             "[D] turn A curs 1,2 f- a0 n54 la1 lb1 t0 o0 cp",
         "a single 'l' : the bow rides east , no turn consumed");
  }
  {
    tui_app_t app = make_ringwar_app();
    std::string frames;
    tui_host_t::run_scripted(app, "d", 0, frames);
    fact(rw_last_digest(frames) ==
             "[D] turn B curs 1,1 fd a1 n54 la1 lb1 t1 o0 cp",
         "a single 'd' : one eastward arrow , the turn flips to cobalt");
  }
  {
    tui_app_t app = make_ringwar_app();
    std::string frames;
    tui_host_t::run_scripted(app, "dla", 0, frames);
    fact(rw_last_digest(frames) ==
             "[D] turn A curs 1,2 fa a2 n53 la2 lb1 t2 o0 cp",
         "'dla' closes a 2-cycle : 53 sccs , two amber land cells");
  }
  {
    tui_app_t app = make_ringwar_app();
    std::string frames;
    tui_host_t::run_scripted(app, "dlax", 0, frames);
    fact(rw_last_digest(frames) ==
             "[D] turn B curs 1,2 fa a1 n54 la1 lb1 t3 o0 cp",
         "'x' shatters the westward arrow : the pair splits back");
  }
  {
    rw_state_t st;
    rw_load(st);
    rw_apply_key(st, 'x');
    fact(st.msg == "face a way first ( wasd )",
         "'x' with no facing flashes 'face a way first'");
    rw_state_t st2;
    rw_load(st2);
    rw_apply_key(st2, 'h');
    rw_apply_key(st2, 'h');
    fact(st2.msg == "the world has edges -- blocked" && st2.cur_c == 0,
         "a blocked step holds the cursor and flashes the edge message");
    rw_state_t st3;
    rw_load(st3);
    rw_apply_key(st3, 'd');
    rw_apply_key(st3, 'd');
    fact(st3.msg == "an arrow already flies there" && st3.turn == 1,
         "a second crown on the same slot is refused ( no turn spent )");
    rw_state_t st4;
    rw_load(st4);
    rw_apply_key(st4, 'k');
    rw_apply_key(st4, 'w');
    fact(st4.msg == "the world has edges -- nothing to crown" && st4.turn == 0,
         "a crown off the board flashes and consumes nothing");
  }
  {
    // the lib recompute IS the board : a 2-cycle seen directly
    rw_state_t st;
    rw_load(st);
    rw_apply_key(st, 'd');
    rw_apply_key(st, 'l');
    rw_apply_key(st, 'a');
    rw_view_t v;
    rw_recompute(st, v);
    fact(v.comps == 53 && v.land_a == 2 && v.size[v.comp[rw_keep_a]] == 2,
         "the live recompute : the keep pair is one 2-cell scc");
  }
  {
    // the 12-arrow ring around the amber keep -- the scripted win
    const char *script = "dldldlsjsjsjahahahwkwkwk";
    tui_app_t app = make_ringwar_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 3, frames);
    const std::string got = rw_last_digest(frames);
    fact(got == "[D] turn A curs 2,1 fw a12 n43 la12 lb1 t12 o0 cA",
         "the 24-key ring script : 12 arrows , 43 sccs , AMBER takes the "
         "field");
    bool banner = false;
    for (uintlen_t frame = 0; frame + rw_frame_bytes <= frames.size();
         frame += rw_frame_bytes)
      banner = banner || frames.find("AMBER TAKES THE FIELD", frame + 7) <
                             frame + rw_frame_bytes;
    fact(banner, "the win frames carry the AMBER TAKES THE FIELD banner");
    rw_model_t model;
    model.load();
    for (const char *p = script; *p; ++p)
      model.key(*p);
    fact(model.digest() == got,
         "the independent mutual-reach model reproduces the win digest");
  }
  {
    tui_app_t app = make_ringwar_app();
    std::string frames;
    tui_host_t::run_scripted(app, "o", 0, frames);
    fact(rw_last_digest(frames) ==
             "[D] turn A curs 1,1 f- a0 n54 la1 lb1 t0 o1 cp",
         "a single 'o' lights the scc overlay ( digest o1 )");
  }
  {
    // determinism : the same script renders byte-identical frames
    tui_app_t app_a = make_ringwar_app();
    tui_app_t app_b = make_ringwar_app();
    std::string frames_a, frames_b;
    tui_host_t::run_scripted(app_a, "dlaaxos", 4, frames_a);
    tui_host_t::run_scripted(app_b, "dlaaxos", 4, frames_b);
    fact(frames_a == frames_b,
         "the same script twice renders byte-identical frame streams");
    const char *why = "";
    fact(rw_audit_frames(frames_a, 11, why),
         "the 11-frame stream audits clean (24x80 , CSI-clean , prefix)");
  }
  {
    // three DIFFERENT scripts render DIFFERENT frames
    tui_app_t app_a = make_ringwar_app();
    tui_app_t app_b = make_ringwar_app();
    tui_app_t app_c = make_ringwar_app();
    std::string fa, fb, fc;
    tui_host_t::run_scripted(app_a, "d", 2, fa);
    tui_host_t::run_scripted(app_b, "l", 2, fb);
    tui_host_t::run_scripted(app_c, "o", 2, fc);
    fact(fa != fb && fb != fc && fa != fc,
         "scripts d / l / o render three different frame streams");
    tui_app_t app_d = make_ringwar_app();
    tui_app_t app_e = make_ringwar_app();
    std::string fd, fe;
    tui_host_t::run_scripted(app_d, "k", 2, fd);
    tui_host_t::run_scripted(app_e, "j", 2, fe);
    fact(fd != fe, "script k vs script j differ (north ride vs south)");
  }
  {
    // the idle frames : empty input still renders a settled frame
    tui_app_t app = make_ringwar_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app, "", 5, frames);
    fact(steps == 5 && frames.size() == 5 * rw_frame_bytes,
         "an empty script with settle 5 renders 5 idle frames");
    fact(frames.substr(0, rw_frame_bytes) != frames.substr(3 * rw_frame_bytes),
         "idle frames animate (the pulse char turns) but the digest holds");
    fact(rw_last_digest(frames) ==
             "[D] turn A curs 1,1 f- a0 n54 la1 lb1 t0 o0 cp",
         "5 idle ticks leave the state untouched");
  }
  {
    // the reset key restores the opening digest
    tui_app_t app = make_ringwar_app();
    std::string frames;
    tui_host_t::run_scripted(app, "dlaax", 0, frames);
    std::string frames2;
    tui_host_t::run_scripted(app, "r", 0, frames2);
    fact(rw_last_digest(frames2) ==
             "[D] turn A curs 1,1 f- a0 n54 la1 lb1 t0 o0 cp",
         "'r' after five actions restores the opening digest");
  }
  {
    // the end-to-end piped face : the capture ends in the goodbye frame
    tui_host_t host_a;
    tui_app_t app = make_ringwar_app();
    std::string capture;
    host_a.run_piped(app, "dlq", 2, capture);
    tui_host_t host_b;
    tui_app_t app2 = make_ringwar_app();
    std::string capture2;
    host_b.run_piped(app2, "hhq", 2, capture2);
    const bool whole =
        capture.size() >= rw_frame_bytes && capture2.size() >= rw_frame_bytes;
    fact(whole,
         "run_piped captures whole frames end-to-end (both queues live)");
    const std::string tail1 =
        whole ? capture.substr(capture.size() - rw_frame_bytes) : std::string();
    const std::string tail2 =
        whole ? capture2.substr(capture2.size() - rw_frame_bytes)
              : std::string();
    fact(whole && tail1.compare(0, 7, "\x1b[2J\x1b[H") == 0 &&
             tail1.find("RINGWAR closed") != std::string::npos,
         "the piped capture ends in the whole RINGWAR goodbye frame");
    fact(whole && tail1.compare(0, 87, tail2, 0, 87) == 0,
         "both piped scripts end on the same goodbye title line "
         "(clear + 80 cols , byte one )");
  }
  {
    tui_app_t app = make_ringwar_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app, "dq", 0, frames);
    fact(steps == 1,
         "'q' after one action quits on the next step (steps==1, the "
         "goodbye frame is the last)");
  }
  std::printf("ringwar: %d facts, %d failed\n", total, failed);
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
inline int run_test_graph_users_tui_inter_agent_c_usage_ringwar(int argc,
                                                                char **argv) {
  (void)argc;
  (void)argv;
  // ( 0 , 0 ) = the entry 's own defaults ( the rounds count + the golden seed
  // ) .
  return run_ringwar_selffuzz(0, 0);
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_c_ringwar_FILE_
