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
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_c_matchlock_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_c_matchlock_FILE_
#include "../../../../../byte_str/formatting/format.hpp"
#include "../../../../opt/matching.hpp"
#include "../../../tui_host.hpp"

// TURN-BASED project 4 -- MATCHLOCK ( agent_c , the matching face ) :
// the dancefloor is a 6x7 bipartite board -- six houses ( the left
// posts ) against seven guilds ( the right posts ) -- and the board IS
// the bipartite graph : every cell is one potential staple-thread .
// amber and cobalt alternate turns , every turn staples ONE thread ( or
// cuts one ) , and EVERY action re-runs the lib Kuhn maximum
// bipartite matching from scratch ( calculate_maximum_bipartite_
// matching_kuhn over the live thread set ) -- a pair BELONGS to the
// house whose thread the recompute picks , so a late staple can rip
// the whole pairing apart and re-form it in one settle . first side to
// own FOUR of the live matched pairs ( or the larger share at round
// forty ) locks the match . konig 's minimum vertex cover re-reads the
// same matching for the overlay . the app state rides the
// std::function 's captures ( cause : the keys ; effect : the frame ) .
namespace mjz::graph_ns::test_ns {
namespace matchlock_detail {

using namespace mjz;
using namespace mjz::graph_ns;
using namespace mjz::graph_ns::opt_ns;

inline constexpr uintlen_t mk_l = 6; // the houses ( left posts , rows )
inline constexpr uintlen_t mk_r = 7; // the guilds ( right posts , cols )
inline constexpr uintlen_t mk_cells = mk_l * mk_r;
inline constexpr uintlen_t mk_frame_bytes = uintlen_t(7 + 24 * 81);
inline constexpr uintlen_t mk_win_pairs = 4;
inline constexpr uintlen_t mk_round_cap = 40;

struct mk_state_t {
  std::array<unsigned char, mk_cells> grid{}; // 0 empty , 1 amber , 2 cobalt
  int cur_r{0}, cur_c{0};
  uintlen_t round{};
  char mover{'A'};
  uintlen_t overlay{}; // 0 plain , 1 the matching trace , 2 the konig cover
  char outcome{'p'};   // p playing , A amber , B cobalt , D drawn
  std::string msg{"staple the pairs -- every move re-runs the matching"};
  bool quit{};
  uintlen_t tick{};
};

inline uintlen_t mk_cell(uintlen_t r, uintlen_t c) noexcept {
  return r * mk_r + c;
}

inline void mk_load(mk_state_t &st) noexcept {
  st.grid.fill(0);
  st.cur_r = 0;
  st.cur_c = 0;
  st.round = 0;
  st.mover = 'A';
  st.overlay = 0;
  st.outcome = 'p';
  st.msg = "staple the pairs -- every move re-runs the matching";
  st.quit = false;
}

inline void mk_pad(const std::string &line, std::string &out) noexcept {
  const std::string fixed = line.substr(0, 80);
  out += fixed;
  if (fixed.size() < 80)
    out.append(80 - fixed.size(), ' ');
  out += '\n';
}

template <class StrT> inline std::string mk_std_str(const StrT &s) noexcept {
  return std::string(s.data(), s.data() + s.length());
}

// the live recompute : a FRESH lib Kuhn matching over every thread on
// the board -- the picked pairs , the owner shares , the konig cover
struct mk_view_t {
  std::vector<uintlen_t> right_of_left{};
  std::vector<char> cover{};
  uintlen_t size{};
  uintlen_t tA{};
  uintlen_t tB{};
  uintlen_t sa{};
  uintlen_t sb{};
  uintlen_t k{};
};

inline void mk_build_rows(const mk_state_t &st,
                          std::vector<std::vector<uintlen_t>> &rows) noexcept {
  rows.assign(mk_l, {});
  for (uintlen_t r = 0; r < mk_l; ++r)
    for (uintlen_t c = 0; c < mk_r; ++c)
      if (st.grid[mk_cell(r, c)])
        rows[r].push_back(c); // ascending : the slot order kuhn walks
}

inline void mk_recompute(const mk_state_t &st, mk_view_t &v) noexcept {
  std::vector<std::vector<uintlen_t>> rows;
  mk_build_rows(st, rows);
  const auto match = calculate_maximum_bipartite_matching_kuhn(rows, mk_r);
  v.right_of_left = match.right_of_left;
  v.size = match.size;
  v.cover = calculate_bipartite_minimum_vertex_cover(rows, mk_r, match);
  v.tA = 0;
  v.tB = 0;
  v.sa = 0;
  v.sb = 0;
  v.k = 0;
  for (uintlen_t i = 0; i < mk_cells; ++i) {
    v.tA += st.grid[i] == 1u ? 1u : 0u;
    v.tB += st.grid[i] == 2u ? 1u : 0u;
  }
  for (uintlen_t l = 0; l < mk_l; ++l) {
    const uintlen_t r =
        l < v.right_of_left.size() ? v.right_of_left[l] : uintlen_t(none_v);
    if (r == none_v || r >= mk_r)
      continue;
    const unsigned char owner = st.grid[mk_cell(l, r)];
    v.sa += owner == 1u ? 1u : 0u;
    v.sb += owner == 2u ? 1u : 0u;
  }
  for (char ch : v.cover)
    v.k += ch ? 1u : 0u;
}

inline std::string mk_digest(const mk_state_t &st,
                             const mk_view_t &v) noexcept {
  std::string out = "[D] turn ";
  out += st.mover;
  out += " curs ";
  out += std::to_string(unsigned(st.cur_r));
  out += ',';
  out += std::to_string(unsigned(st.cur_c));
  out += " tA";
  out += std::to_string(unsigned(v.tA));
  out += " tB";
  out += std::to_string(unsigned(v.tB));
  out += " m";
  out += std::to_string(unsigned(v.size));
  out += " sa";
  out += std::to_string(unsigned(v.sa));
  out += " sb";
  out += std::to_string(unsigned(v.sb));
  out += " k";
  out += std::to_string(unsigned(v.k));
  out += " r";
  out += std::to_string(unsigned(st.round));
  out += " o";
  out += std::to_string(unsigned(st.overlay));
  out += " c";
  out += st.outcome;
  return out;
}

// the settle after every staple / cut : recompute the live matching and
// call the lock / the round cap
inline void mk_settle(mk_state_t &st) noexcept {
  if (st.outcome != 'p')
    return;
  mk_view_t v;
  mk_recompute(st, v);
  if (v.sa >= mk_win_pairs || v.sb >= mk_win_pairs) {
    st.outcome = v.sa > v.sb ? 'A' : 'B';
    st.msg = "THE MATCH LOCKS -- four pairs ride one banner";
    return;
  }
  if (st.round >= mk_round_cap) {
    st.outcome = v.sa > v.sb ? 'A' : v.sb > v.sa ? 'B' : 'D';
    st.msg = "forty rounds -- the floor is called";
  }
}

inline void mk_apply_key(mk_state_t &st, char key) noexcept {
  if (st.quit)
    return;
  if (key == 'q') {
    st.quit = true;
    return;
  }
  if (st.outcome != 'p' && key != 'o' && key != 'r')
    return; // the match is called : only the overlays answer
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
    const int nr = st.cur_r + dr;
    const int nc = st.cur_c + dc;
    if (nr < 0 || nc < 0 || nr >= int(mk_l) || nc >= int(mk_r)) {
      st.msg = "the floor has edges -- blocked";
      return;
    }
    st.cur_r = nr;
    st.cur_c = nc;
    st.msg = "the cursor rides to (" + std::to_string(unsigned(nr)) + "," +
             std::to_string(unsigned(nc)) + ")";
    return;
  }
  const uintlen_t self = mk_cell(uintlen_t(st.cur_r), uintlen_t(st.cur_c));
  if (key == 'm') {
    if (st.grid[self] != 0) {
      st.msg = "a thread already staples that pair";
      return;
    }
    st.grid[self] = st.mover == 'A' ? 1u : 2u;
    ++st.round;
    st.msg =
        st.mover == 'A' ? "an amber thread staples" : "a cobalt thread staples";
    mk_settle(st);
    st.mover = st.mover == 'A' ? 'B' : 'A';
    return;
  }
  if (key == 'x') {
    if (st.grid[self] == 0) {
      st.msg = "no thread there to cut";
      return;
    }
    st.grid[self] = 0;
    ++st.round;
    st.msg = "a thread is cut -- the pairs re-form";
    mk_settle(st);
    st.mover = st.mover == 'A' ? 'B' : 'A';
    return;
  }
  switch (key) {
  case 'o':
    st.overlay = (st.overlay + 1u) % 3u;
    st.msg = st.overlay == 1u ? "trace overlay on -- the matched pairs ride <>"
             : st.overlay == 2u ? "konig overlay on -- the cover posts star"
                                : "overlay off -- the plain floor";
    break;
  case 'r':
    mk_load(st);
    st.msg = "the floor resets -- the threads unravel";
    break;
  default:
    break; // unknown keys are ignored
  }
}

inline void mk_render(const mk_state_t &st, std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const char pulse[4] = {'|', '/', '-', '\\'};
  std::string title = "MATCHLOCK -- the turn of threads ";
  title += pulse[st.tick % 4];
  mk_pad(std::string(80, ' ').replace((80 - title.size()) / 2, title.size(),
                                      title),
         out);
  mk_pad(" keys: hjkl=curs  m=staple  x=cut  o=overlay  r=reset  q=quit", out);
  mk_view_t v;
  mk_recompute(st, v);
  std::string hud = " ";
  hud += st.mover;
  hud += mk_std_str(mjz::bstr_ns::format_ns::format(
      mjz::bstr_ns::format_ns::fmt_litteral_ns::operator_fmt<
          version_t{},
          " to move -- A-pairs {}/4  B-pairs {}/4  match {}/6  A-th {}  "
          "B-th {}  round {}/40">(),
      unsigned(v.sa), unsigned(v.sb), unsigned(v.size), unsigned(v.tA),
      unsigned(v.tB), unsigned(st.round)));
  mk_pad(hud, out);
  mk_pad(std::string(" >> ") + st.msg, out);
  // the column heads : the guild posts ( starred in the konig overlay )
  std::string head = "     ";
  for (uintlen_t c = 0; c < mk_r; ++c) {
    head += st.overlay == 2u && v.cover[mk_l + c] ? "*" : " ";
    head += 'R';
    head += char('0' + c);
  }
  mk_pad(head, out);
  // the board : every cell is one potential edge of the live bipartite
  for (uintlen_t r = 0; r < mk_l; ++r) {
    std::string line = st.overlay == 2u && v.cover[r] ? "*L" : " L";
    line += char('0' + r);
    line += ' ';
    line += '|';
    for (uintlen_t c = 0; c < mk_r; ++c) {
      const unsigned char g = st.grid[mk_cell(r, c)];
      const char th = g == 0u ? '.' : (g == 1u ? 'o' : 'x');
      char cell[3] = {' ', th, ' '};
      if (st.overlay == 1u && r < v.right_of_left.size() &&
          v.right_of_left[r] == c) {
        cell[0] = '<';
        cell[2] = '>';
      }
      if (int(r) == st.cur_r && int(c) == st.cur_c) {
        cell[0] = '[';
        cell[2] = ']';
      }
      line.append(cell, 3);
    }
    line += '|';
    const uintlen_t mate =
        r < v.right_of_left.size() ? v.right_of_left[r] : uintlen_t(none_v);
    line += "   L";
    line += char('0' + r);
    if (mate == none_v || mate >= mk_r) {
      line += " = -- free";
    } else {
      line += " = R";
      line += char('0' + mate);
      line += st.grid[mk_cell(r, mate)] == 1u ? " amber" : " cobalt";
    }
    mk_pad(line, out);
  }
  mk_pad(st.overlay == 2u
             ? " konig: the starred posts are the minimum vertex cover"
         : st.overlay == 1u
             ? " trace: the <>-bracketed pairs are the live "
               "maximum matching"
             : " floor: every staple re-runs kuhn -- the board IS "
               "the bipartite graph",
         out);
  mk_pad(" " + mk_digest(st, v), out);
  mk_pad(" legend: o amber  x cobalt  . empty  [] cursor  <> matched  "
         " * cover post",
         out);
  if (st.outcome == 'A')
    mk_pad(" >>> AMBER LOCKS THE MATCH -- four pairs ride <<<", out);
  else if (st.outcome == 'B')
    mk_pad(" >>> COBALT LOCKS THE MATCH -- four pairs ride <<<", out);
  else if (st.outcome == 'D')
    mk_pad(" >>> FORTY ROUNDS -- the dancefloor is drawn <<<", out);
  else
    mk_pad("", out);
  while (out.size() < mk_frame_bytes)
    mk_pad("", out);
  out.resize(mk_frame_bytes);
}

} // namespace matchlock_detail

// the app face : the closure 's captures ARE the state .
inline tui_app_t make_matchlock_app() noexcept {
  matchlock_detail::mk_state_t st{};
  matchlock_detail::mk_load(st);
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      matchlock_detail::mk_apply_key(st, key);
    ++st.tick;
    matchlock_detail::mk_render(st, io);
    if (st.quit) {
      const std::string bye_title =
          "MATCHLOCK closed -- the houses keep their own counsel";
      const std::string bye_line = std::string(80, ' ').replace(
          (80 - bye_title.size()) / 2, bye_title.size(), bye_title);
      io.replace(uintlen_t(7), 80, bye_line);
      return false;
    }
    return true;
  };
  return app;
}

namespace matchlock_detail {

inline bool mk_audit_frames(const std::string &frames, uintlen_t expect_count,
                            const char *&why) {
  why = "";
  if (frames.size() % mk_frame_bytes != 0) {
    why = "frame stream is not a whole number of 1951-byte frames";
    return false;
  }
  const uintlen_t count = frames.size() / mk_frame_bytes;
  if (count != expect_count) {
    why = "frame count mismatch";
    return false;
  }
  for (uintlen_t frame = 0; frame < count; ++frame) {
    const std::string one =
        frames.substr(uintlen_t(frame) * mk_frame_bytes, mk_frame_bytes);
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

inline std::string mk_last_digest(const std::string &frames) {
  if (frames.size() < mk_frame_bytes)
    return "";
  const std::string last =
      frames.substr(frames.size() - mk_frame_bytes, mk_frame_bytes);
  const uintlen_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  const uintlen_t end = last.find('\n', hit);
  std::string out = last.substr(hit, end - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}

inline uint64_t mk_next(uint64_t &state) noexcept {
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
// shared code with the app 's transition path -- a recursive
// augmenting-path pairing stands in for the lib Kuhn walk , and a
// hand-rolled Z-sweep stands in for the konig read-off
struct mk_model_t {
  std::array<unsigned char, mk_cells> grid{};
  int cur_r{0}, cur_c{0};
  uintlen_t round{};
  char mover{'A'};
  uintlen_t overlay{};
  char outcome{'p'};

  void load() {
    grid.fill(0);
    cur_r = 0;
    cur_c = 0;
    round = 0;
    mover = 'A';
    overlay = 0;
    outcome = 'p';
  }
  std::vector<std::vector<uintlen_t>> rows() const {
    std::vector<std::vector<uintlen_t>> out(mk_l);
    for (uintlen_t r = 0; r < mk_l; ++r)
      for (uintlen_t c = 0; c < mk_r; ++c)
        if (grid[r * mk_r + c])
          out[r].push_back(c);
    return out;
  }
  // the recursive first-fit pairing ( ascending slots , rights seen
  // once per root -- the same contract the lib walk enforces )
  bool aug(uintlen_t l, const std::vector<std::vector<uintlen_t>> &adj,
           std::vector<uintlen_t> &left_of_right,
           std::vector<char> &visited) const {
    for (uintlen_t r : adj[l]) {
      if (r >= mk_r || visited[r])
        continue;
      visited[r] = 1;
      const uintlen_t owner = left_of_right[r];
      if (owner == none_v || aug(owner, adj, left_of_right, visited)) {
        left_of_right[r] = l;
        return true;
      }
    }
    return false;
  }
  void solve(std::vector<uintlen_t> &right_of_left, uintlen_t &size,
             std::vector<char> &cover) const {
    const auto adj = rows();
    std::vector<uintlen_t> left_of_right(mk_r, none_v);
    size = 0;
    for (uintlen_t l = 0; l < mk_l; ++l) {
      std::vector<char> visited(mk_r, 0);
      if (aug(l, adj, left_of_right, visited))
        ++size;
    }
    right_of_left.assign(mk_l, none_v);
    for (uintlen_t r = 0; r < mk_r; ++r)
      if (left_of_right[r] != none_v && left_of_right[r] < mk_l)
        right_of_left[left_of_right[r]] = r;
    // my own konig read-off : the alternating Z closure from free lefts
    std::vector<char> zl(mk_l, 0), zr(mk_r, 0);
    std::vector<uintlen_t> stack;
    for (uintlen_t l = 0; l < mk_l; ++l)
      if (right_of_left[l] == none_v) {
        zl[l] = 1;
        stack.push_back(l);
      }
    while (!stack.empty()) {
      const uintlen_t l = stack.back();
      stack.pop_back();
      for (uintlen_t r : adj[l]) {
        if (r >= mk_r || zr[r])
          continue;
        zr[r] = 1;
        const uintlen_t l2 = left_of_right[r];
        if (l2 != none_v && l2 < mk_l && !zl[l2]) {
          zl[l2] = 1;
          stack.push_back(l2);
        }
      }
    }
    cover.assign(mk_l + mk_r, 0);
    for (uintlen_t l = 0; l < mk_l; ++l)
      cover[l] = char(!zl[l]);
    for (uintlen_t r = 0; r < mk_r; ++r)
      cover[mk_l + r] = zr[r];
  }
  std::string digest() const {
    std::vector<uintlen_t> rol;
    std::vector<char> cover;
    uintlen_t m = 0;
    solve(rol, m, cover);
    uintlen_t tA = 0, tB = 0, sa = 0, sb = 0, k = 0;
    for (uintlen_t i = 0; i < mk_cells; ++i) {
      tA += grid[i] == 1u ? 1u : 0u;
      tB += grid[i] == 2u ? 1u : 0u;
    }
    for (uintlen_t l = 0; l < mk_l; ++l) {
      const uintlen_t r = rol[l];
      if (r == none_v || r >= mk_r)
        continue;
      sa += grid[l * mk_r + r] == 1u ? 1u : 0u;
      sb += grid[l * mk_r + r] == 2u ? 1u : 0u;
    }
    for (char ch : cover)
      k += ch ? 1u : 0u;
    std::string out = "[D] turn ";
    out += mover;
    out += " curs ";
    out += std::to_string(unsigned(cur_r));
    out += ',';
    out += std::to_string(unsigned(cur_c));
    out += " tA";
    out += std::to_string(unsigned(tA));
    out += " tB";
    out += std::to_string(unsigned(tB));
    out += " m";
    out += std::to_string(unsigned(m));
    out += " sa";
    out += std::to_string(unsigned(sa));
    out += " sb";
    out += std::to_string(unsigned(sb));
    out += " k";
    out += std::to_string(unsigned(k));
    out += " r";
    out += std::to_string(unsigned(round));
    out += " o";
    out += std::to_string(unsigned(overlay));
    out += " c";
    out += outcome;
    return out;
  }
  void settle() {
    if (outcome != 'p')
      return;
    std::vector<uintlen_t> rol;
    std::vector<char> cover;
    uintlen_t m = 0;
    solve(rol, m, cover);
    uintlen_t sa = 0, sb = 0;
    for (uintlen_t l = 0; l < mk_l; ++l) {
      const uintlen_t r = rol[l];
      if (r == none_v || r >= mk_r)
        continue;
      sa += grid[l * mk_r + r] == 1u ? 1u : 0u;
      sb += grid[l * mk_r + r] == 2u ? 1u : 0u;
    }
    if (sa >= mk_win_pairs || sb >= mk_win_pairs)
      outcome = sa > sb ? 'A' : 'B';
    else if (round >= mk_round_cap)
      outcome = sa > sb ? 'A' : (sb > sa ? 'B' : 'D');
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
      if (nr < 0 || nc < 0 || nr >= int(mk_l) || nc >= int(mk_r))
        return;
      cur_r = nr;
      cur_c = nc;
      return;
    }
    const uintlen_t self = uintlen_t(cur_r) * mk_r + uintlen_t(cur_c);
    if (k == 'm') {
      if (grid[self] != 0)
        return;
      grid[self] = mover == 'A' ? 1u : 2u;
      ++round;
      settle();
      mover = mover == 'A' ? 'B' : 'A';
      return;
    }
    if (k == 'x') {
      if (grid[self] == 0)
        return;
      grid[self] = 0;
      ++round;
      settle();
      mover = mover == 'A' ? 'B' : 'A';
      return;
    }
    if (k == 'o') {
      overlay = (overlay + 1u) % 3u;
      return;
    }
    if (k == 'r')
      load();
  }
};

} // namespace matchlock_detail

namespace matchlock_detail {

// the standalone recursive pairing oracle ( the fuzz arms ) : the
// first-fit augmenting walk with ascending slots -- hand-rolled , no
// shared code with the lib 's iterative frame-stack walk
struct mk_oracle_t {
  std::vector<std::vector<uintlen_t>> rows{};
  uintlen_t nl{};
  uintlen_t nr{};
  std::vector<uintlen_t> left_of_right{};
  std::vector<char> visited{};
  uintlen_t size{};
  bool aug(uintlen_t l) noexcept {
    for (uintlen_t r : rows[l]) {
      if (r >= nr || visited[r])
        continue;
      visited[r] = 1;
      const uintlen_t owner = left_of_right[r];
      if (owner == none_v || aug(owner)) {
        left_of_right[r] = l;
        return true;
      }
    }
    return false;
  }
  void run() noexcept {
    left_of_right.assign(nr, none_v);
    size = 0;
    for (uintlen_t l = 0; l < nl; ++l) {
      visited.assign(nr, 0);
      if (aug(l))
        ++size;
    }
  }
  std::vector<uintlen_t> right_of_left() const noexcept {
    std::vector<uintlen_t> out(nl, none_v);
    for (uintlen_t r = 0; r < nr; ++r)
      if (left_of_right[r] != none_v && left_of_right[r] < nl)
        out[left_of_right[r]] = r;
    return out;
  }
  // the hand-rolled konig read-off ( the Z closure is unique given the
  // matching )
  std::vector<char> cover() const noexcept {
    std::vector<char> zl(nl, 0), zr(nr, 0);
    std::vector<uintlen_t> stack;
    const auto rol = right_of_left();
    for (uintlen_t l = 0; l < nl; ++l)
      if (rol[l] == none_v) {
        zl[l] = 1;
        stack.push_back(l);
      }
    while (!stack.empty()) {
      const uintlen_t l = stack.back();
      stack.pop_back();
      for (uintlen_t r : rows[l]) {
        if (r >= nr || zr[r])
          continue;
        zr[r] = 1;
        const uintlen_t l2 = left_of_right[r];
        if (l2 != none_v && l2 < nl && !zl[l2]) {
          zl[l2] = 1;
          stack.push_back(l2);
        }
      }
    }
    std::vector<char> cover(nl + nr, 0);
    for (uintlen_t l = 0; l < nl; ++l)
      cover[l] = char(!zl[l]);
    for (uintlen_t r = 0; r < nr; ++r)
      cover[nl + r] = zr[r];
    return cover;
  }
};

// the general-matching brute force ( arm B ) : recursion over the
// lowest free node -- skip it or pair it
inline uintlen_t
mk_brute_general(uintlen_t n,
                 const std::vector<std::vector<char>> &adj) noexcept {
  struct rec_t {
    uintlen_t n{};
    const std::vector<std::vector<char>> *adj{};
    uintlen_t go(uintlen_t mask) const noexcept {
      uintlen_t i = 0;
      while (i < n && (mask & (uintlen_t(1) << i)))
        ++i;
      if (i == n)
        return 0;
      uintlen_t best = go(mask | (uintlen_t(1) << i));
      for (uintlen_t j = i + 1; j < n; ++j) {
        if (mask & (uintlen_t(1) << j))
          continue;
        if (!(*adj)[i][j])
          continue;
        const uintlen_t sub =
            go(mask | (uintlen_t(1) << i) | (uintlen_t(1) << j));
        if (sub + 1 > best)
          best = sub + 1;
      }
      return best;
    }
  };
  return rec_t{n, &adj}.go(0);
}

} // namespace matchlock_detail

// >= 1000 deterministic seeded checks : the lib matching family vs
// hand-rolled oracles on random bipartite / general / dag graphs ,
// plus random key scripts replayed through the real app and the
// independent model .
inline int run_matchlock_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  using namespace matchlock_detail;
  uint64_t state = seed ? seed : 0x6d6b6c6b31ULL;
  uintlen_t checks = 0;
  uintlen_t fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 1000;
  // arm A : the lib bipartite set vs the recursive pairing oracle --
  // sizes , full assignments , the hk twin , the konig duality +
  // validity + identity
  for (uintlen_t round = 0; round < rounds; ++round) {
    const uintlen_t nl = uintlen_t(1 + mk_next(state) % 9u);
    const uintlen_t nr = uintlen_t(1 + mk_next(state) % 9u);
    std::vector<std::vector<uintlen_t>> rows(nl);
    for (uintlen_t l = 0; l < nl; ++l) {
      const uintlen_t deg = uintlen_t(mk_next(state) % (nr + 1u));
      uintlen_t last = 0;
      for (uintlen_t d = 0; d < deg; ++d) {
        last += uintlen_t(mk_next(state) % (nr - last + 1u));
        if (last >= nr)
          break;
        rows[l].push_back(last); // ascending slots
      }
      if (nr && mk_next(state) % 7u == 0u)
        rows[l].push_back(
            uintlen_t(mk_next(state) % nr)); // a duplicate slot rides
      if (rows[l].size() > 1)
        std::sort(rows[l].begin(), rows[l].end());
    }
    mk_oracle_t orc;
    orc.nl = nl;
    orc.nr = nr;
    orc.rows = rows;
    orc.run();
    const auto kuh = calculate_maximum_bipartite_matching_kuhn(rows, nr);
    ++checks;
    if (kuh.size != orc.size)
      ++fails;
    ++checks;
    if (kuh.right_of_left != orc.right_of_left())
      ++fails;
    const auto hk = calculate_maximum_bipartite_matching(rows, nr);
    ++checks;
    if (hk.size != kuh.size)
      ++fails;
    const auto cov = calculate_bipartite_minimum_vertex_cover(rows, nr, kuh);
    uintlen_t csz = 0;
    for (char ch : cov)
      csz += ch ? 1u : 0u;
    ++checks;
    if (csz != kuh.size)
      ++fails;
    for (uintlen_t l = 0; l < nl; ++l)
      for (uintlen_t r : rows[l]) {
        if (r >= nr)
          continue;
        ++checks;
        if (!(cov[l] || cov[nl + r]))
          ++fails;
      }
    ++checks;
    if (cov != orc.cover())
      ++fails;
    // every matched pair is a real edge of the relation
    for (uintlen_t l = 0; l < nl; ++l) {
      ++checks;
      const uintlen_t r = kuh.right_of_left[l];
      bool found = r == none_v;
      for (uintlen_t t : rows[l])
        if (t == r)
          found = true;
      if (!found)
        ++fails;
    }
    // arm B : the lib blossoms vs the bitmask brute force
    const uintlen_t n = uintlen_t(2 + mk_next(state) % 8u);
    std::vector<std::vector<char>> adj(n, std::vector<char>(n, 0));
    std::vector<std::vector<uintlen_t>> sym(n);
    for (uintlen_t u = 0; u < n; ++u)
      for (uintlen_t v = u + 1; v < n; ++v)
        if (mk_next(state) % 3u == 0u) {
          adj[u][v] = 1;
          adj[v][u] = 1;
          sym[u].push_back(v);
          sym[v].push_back(u);
        }
    const auto net = make_basic_forest(sym);
    const auto mm = calculate_maximum_matching(net);
    ++checks;
    if (mm.size != mk_brute_general(n, adj))
      ++fails;
    for (uintlen_t u = 0; u < n; ++u) {
      ++checks;
      const uintlen_t w = u < mm.mate.size() ? mm.mate[u] : uintlen_t(none_v);
      if (w != none_v && (w >= n || mm.mate[w] != u))
        ++fails;
    }
    // arm C : the lib dag path cover vs the dilworth oracle
    const uintlen_t pn = uintlen_t(2 + mk_next(state) % 9u);
    std::vector<std::vector<uintlen_t>> dag(pn);
    mk_oracle_t split;
    split.nl = pn;
    split.nr = pn;
    split.rows.assign(pn, {});
    for (uintlen_t u = 0; u < pn; ++u)
      for (uintlen_t v = u + 1; v < pn; ++v)
        if (mk_next(state) % 2u == 0u) {
          dag[u].push_back(v);
          split.rows[u].push_back(v);
        }
    split.run();
    const auto pnet = make_basic_forest(dag);
    const auto pc = calculate_minimum_path_cover_dag(pnet);
    ++checks;
    if (pc.paths.node_count() != pn - split.size)
      ++fails;
    uintlen_t walked = 0;
    for (uintlen_t p = 0; p < pc.paths.node_count(); ++p)
      walked += uintlen_t(pc.paths.get_row_of(p).size());
    ++checks;
    if (walked != pn)
      ++fails;
  }
  // arm D : random key scripts through the real app vs the model
  const std::string key_bag = "hjklmxor";
  for (uintlen_t round = 0; round < rounds; ++round) {
    mk_model_t model;
    model.load();
    std::string script;
    const uintlen_t len = uintlen_t(6 + mk_next(state) % 25);
    for (uintlen_t idx = 0; idx < len; ++idx)
      script += key_bag[uintlen_t(mk_next(state) % key_bag.size())];
    tui_app_t app = make_matchlock_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 3, frames);
    for (char k : script)
      model.key(k);
    ++checks;
    if (mk_last_digest(frames) != model.digest())
      ++fails;
    const char *why = "";
    ++checks;
    if (!mk_audit_frames(frames, uintlen_t(script.size() + 3), why))
      ++fails;
  }
  std::printf("matchlock self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(fails);
}

// 20+ hand-pinned deterministic facts : the lib matching fields , the
// live pairing , and the input-driven transitions ( scripts drive
// frames ) .
inline bool run_matchlock_facts() noexcept {
  using namespace matchlock_detail;
  int total = 0;
  int failed = 0;
  auto fact = [&](bool ok, const char *desc) {
    ++total;
    failed += !ok;
    std::printf("matchlock: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  };

  fact(mk_l == 6 && mk_r == 7 && mk_cells == 42,
       "the dancefloor is 6 houses x 7 guilds , 42 potential threads");
  fact(mk_frame_bytes == uintlen_t(7 + 24 * 81),
       "the frame is the 1951-byte 24x80 contract");
  // the lib kuhn + hk + konig on a pinned scratch bipartite relation
  {
    const std::vector<std::vector<uintlen_t>> rows{{0}, {0, 1}, {1}};
    const auto kuh = calculate_maximum_bipartite_matching_kuhn(rows, 2);
    fact(kuh.size == 2, "the pinned 3x2 relation pairs to 2");
    fact(kuh.right_of_left[0] == 0 && kuh.right_of_left[1] == 1 &&
             kuh.right_of_left[2] == none_v,
         "L0-R0 and L1-R1 pair , L2 stays free");
    const auto hk = calculate_maximum_bipartite_matching(rows, 2);
    fact(hk.size == kuh.size, "the hopcroft-karp twin agrees on the size");
    const auto cov = calculate_bipartite_minimum_vertex_cover(rows, 2, kuh);
    uintlen_t csz = 0;
    for (char ch : cov)
      csz += ch ? 1u : 0u;
    fact(csz == kuh.size && cov[3] && cov[4] && !cov[0] && !cov[1] && !cov[2],
         "konig: the cover is the two right posts ( duality 2 == 2 )");
    bool covers = true;
    for (uintlen_t l = 0; l < 3; ++l)
      for (uintlen_t r : rows[l])
        covers = covers && bool(cov[l] || cov[3 + r]);
    fact(covers, "the konig cover touches every pinned edge");
  }
  // the lib blossoms on pinned general graphs
  {
    const auto cyc5 = make_basic_forest(std::vector<std::vector<uintlen_t>>{
        {1, 4}, {0, 2}, {1, 3}, {2, 4}, {3, 0}});
    const auto mm5 = calculate_maximum_matching(cyc5);
    fact(mm5.size == 2, "the odd five-cycle matches 2 ( the blossom bites )");
    const auto tri = make_basic_forest(
        std::vector<std::vector<uintlen_t>>{{1, 2}, {0, 2}, {0, 1}});
    fact(calculate_maximum_matching(tri).size == 1, "the triangle matches 1");
    const auto c4 = make_basic_forest(
        std::vector<std::vector<uintlen_t>>{{1, 3}, {0, 2}, {1, 3}, {0, 2}});
    const auto mm4 = calculate_maximum_matching(c4);
    fact(mm4.size == 2 && mm4.mate[0] != none_v && mm4.mate[mm4.mate[0]] == 0 &&
             mm4.mate[2] != none_v && mm4.mate[mm4.mate[2]] == 2,
         "the four-cycle matches 2 with a symmetric mate table");
  }
  // the lib dag path cover on pinned dags
  {
    const auto chain = make_basic_forest(
        std::vector<std::vector<uintlen_t>>{{1}, {2}, {3}, {}});
    const auto pc = calculate_minimum_path_cover_dag(chain);
    fact(pc.paths.node_count() == 1 && pc.succ_of[0] == 1 &&
             pc.succ_of[1] == 2 && pc.succ_of[2] == 3 &&
             pc.succ_of[3] == none_v,
         "the four-link chain is one path");
    const auto bare =
        make_basic_forest(std::vector<std::vector<uintlen_t>>{{}, {}, {}});
    fact(calculate_minimum_path_cover_dag(bare).paths.node_count() == 3,
         "three bare nodes need three paths");
    const auto diam = make_basic_forest(
        std::vector<std::vector<uintlen_t>>{{1, 2}, {3}, {3}, {}});
    fact(calculate_minimum_path_cover_dag(diam).paths.node_count() == 2,
         "the diamond dag folds into two paths");
  }
  // the opening board
  {
    tui_app_t app = make_matchlock_app();
    std::string frames;
    tui_host_t::run_scripted(app, "", 1, frames);
    fact(mk_last_digest(frames) ==
             "[D] turn A curs 0,0 tA0 tB0 m0 sa0 sb0 k0 r0 o0 cp",
         "the opening floor : no threads , an empty matching");
  }
  {
    tui_app_t app = make_matchlock_app();
    std::string frames;
    tui_host_t::run_scripted(app, "l", 0, frames);
    fact(mk_last_digest(frames) ==
             "[D] turn A curs 0,1 tA0 tB0 m0 sa0 sb0 k0 r0 o0 cp",
         "a single 'l' : the cursor rides east , no round consumed");
  }
  {
    tui_app_t app = make_matchlock_app();
    std::string frames;
    tui_host_t::run_scripted(app, "m", 0, frames);
    fact(mk_last_digest(frames) ==
             "[D] turn B curs 0,0 tA1 tB0 m1 sa1 sb0 k1 r1 o0 cp",
         "a single 'm' : one amber thread , the pair forms , turn flips");
  }
  {
    mk_state_t st;
    mk_load(st);
    mk_apply_key(st, 'm');
    mk_apply_key(st, 'm');
    fact(st.msg == "a thread already staples that pair" && st.round == 1 &&
             st.mover == 'B',
         "a second staple on the same pair is refused ( no round spent )");
    mk_state_t st2;
    mk_load(st2);
    mk_apply_key(st2, 'x');
    fact(st2.msg == "no thread there to cut" && st2.round == 0,
         "'x' on an empty pair flashes and consumes nothing");
    mk_state_t st3;
    mk_load(st3);
    mk_apply_key(st3, 'h');
    mk_apply_key(st3, 'k');
    fact(st3.msg == "the floor has edges -- blocked" && st3.cur_r == 0 &&
             st3.cur_c == 0,
         "a blocked ride holds the cursor and flashes the edge message");
  }
  {
    tui_app_t app = make_matchlock_app();
    std::string frames;
    tui_host_t::run_scripted(app, "mljm", 0, frames);
    fact(mk_last_digest(frames) ==
             "[D] turn A curs 1,1 tA1 tB1 m2 sa1 sb1 k2 r2 o0 cp",
         "'mljm' : one amber and one cobalt thread , two pairs");
  }
  {
    tui_app_t app = make_matchlock_app();
    std::string frames;
    tui_host_t::run_scripted(app, "mljmx", 0, frames);
    fact(mk_last_digest(frames) ==
             "[D] turn B curs 1,1 tA1 tB0 m1 sa1 sb0 k1 r3 o0 cp",
         "'x' cuts the cobalt thread : the pairing shrinks back ( a cut "
         "spends a round too )");
  }
  {
    // the lib recompute IS the board : the augmenting rip-and-reform
    tui_app_t app = make_matchlock_app();
    std::string frames;
    tui_host_t::run_scripted(app, "mlmhjm", 0, frames);
    fact(mk_last_digest(frames) ==
             "[D] turn B curs 1,0 tA2 tB1 m2 sa1 sb1 k2 r3 o0 cp",
         "the rip : amber 's third staple re-routes L0 to R1 and hands "
         "cobalt a pair");
    mk_state_t st;
    mk_load(st);
    for (char k : std::string("mlmhjm"))
      mk_apply_key(st, k);
    mk_view_t v;
    mk_recompute(st, v);
    fact(v.right_of_left[0] == 1 && v.right_of_left[1] == 0 &&
             v.right_of_left[2] == none_v,
         "the live recompute pairs L0-R1 and L1-R0 ( the reroute )");
  }
  {
    // the scripted lock : four amber pairs close the match
    const char *script = "mjjjjllllmkkkkhhhhljmjjjllllmkkkhhhhljmjjllllm"
                         "khhhm";
    tui_app_t app = make_matchlock_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 3, frames);
    const std::string got = mk_last_digest(frames);
    fact(got == "[D] turn B curs 3,3 tA4 tB3 m5 sa4 sb1 k5 r7 o0 cA",
         "the 51-key lock script : 7 rounds , 5 pairs , AMBER locks the "
         "match");
    bool banner = false;
    for (uintlen_t frame = 0; frame + mk_frame_bytes <= frames.size();
         frame += mk_frame_bytes)
      banner = banner || frames.find("AMBER LOCKS THE MATCH", frame + 7) <
                             frame + mk_frame_bytes;
    fact(banner, "the lock frames carry the AMBER LOCKS THE MATCH banner");
    mk_model_t model;
    model.load();
    for (const char *p = script; *p; ++p)
      model.key(*p);
    fact(model.digest() == got,
         "the independent replay model reproduces the lock digest");
  }
  {
    tui_app_t app = make_matchlock_app();
    std::string frames;
    tui_host_t::run_scripted(app, "o", 0, frames);
    fact(mk_last_digest(frames) ==
             "[D] turn A curs 0,0 tA0 tB0 m0 sa0 sb0 k0 r0 o1 cp",
         "a single 'o' lights the trace overlay ( digest o1 )");
    tui_app_t app2 = make_matchlock_app();
    std::string frames2;
    tui_host_t::run_scripted(app2, "oo", 0, frames2);
    fact(mk_last_digest(frames2) ==
             "[D] turn A curs 0,0 tA0 tB0 m0 sa0 sb0 k0 r0 o2 cp",
         "'oo' rides on to the konig overlay ( digest o2 )");
    tui_app_t app3 = make_matchlock_app();
    std::string frames3;
    tui_host_t::run_scripted(app3, "ooo", 0, frames3);
    fact(mk_last_digest(frames3) ==
             "[D] turn A curs 0,0 tA0 tB0 m0 sa0 sb0 k0 r0 o0 cp",
         "'ooo' cycles the overlay back to the plain floor");
  }
  {
    // determinism : the same script renders byte-identical frames
    tui_app_t app_a = make_matchlock_app();
    tui_app_t app_b = make_matchlock_app();
    std::string frames_a, frames_b;
    tui_host_t::run_scripted(app_a, "mlmxos", 4, frames_a);
    tui_host_t::run_scripted(app_b, "mlmxos", 4, frames_b);
    fact(frames_a == frames_b,
         "the same script twice renders byte-identical frame streams");
    const char *why = "";
    fact(mk_audit_frames(frames_a, 10, why),
         "the 10-frame stream audits clean (24x80 , CSI-clean , prefix)");
  }
  {
    // three DIFFERENT scripts render DIFFERENT frames
    tui_app_t app_a = make_matchlock_app();
    tui_app_t app_b = make_matchlock_app();
    tui_app_t app_c = make_matchlock_app();
    std::string fa, fb, fc;
    tui_host_t::run_scripted(app_a, "m", 2, fa);
    tui_host_t::run_scripted(app_b, "l", 2, fb);
    tui_host_t::run_scripted(app_c, "o", 2, fc);
    fact(fa != fb && fb != fc && fa != fc,
         "scripts m / l / o render three different frame streams");
    tui_app_t app_d = make_matchlock_app();
    tui_app_t app_e = make_matchlock_app();
    std::string fd, fe;
    tui_host_t::run_scripted(app_d, "k", 2, fd);
    tui_host_t::run_scripted(app_e, "j", 2, fe);
    fact(fd != fe, "script k vs script j differ (north ride vs south)");
  }
  {
    // the idle frames : empty input still renders a settled frame
    tui_app_t app = make_matchlock_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app, "", 5, frames);
    fact(steps == 5 && frames.size() == 5 * mk_frame_bytes,
         "an empty script with settle 5 renders 5 idle frames");
    fact(frames.substr(0, mk_frame_bytes) != frames.substr(3 * mk_frame_bytes),
         "idle frames animate (the pulse char turns) but the digest holds");
    fact(mk_last_digest(frames) ==
             "[D] turn A curs 0,0 tA0 tB0 m0 sa0 sb0 k0 r0 o0 cp",
         "5 idle ticks leave the state untouched");
  }
  {
    // the reset key restores the opening digest
    tui_app_t app = make_matchlock_app();
    std::string frames;
    tui_host_t::run_scripted(app, "mlmx", 0, frames);
    std::string frames2;
    tui_host_t::run_scripted(app, "r", 0, frames2);
    fact(mk_last_digest(frames2) ==
             "[D] turn A curs 0,0 tA0 tB0 m0 sa0 sb0 k0 r0 o0 cp",
         "'r' after four actions restores the opening digest");
  }
  {
    // the end-to-end piped face : the capture ends in the goodbye frame
    tui_host_t host_a;
    tui_app_t app = make_matchlock_app();
    std::string capture;
    host_a.run_piped(app, "mq", 2, capture);
    tui_host_t host_b;
    tui_app_t app2 = make_matchlock_app();
    std::string capture2;
    host_b.run_piped(app2, "hhq", 2, capture2);
    const bool whole =
        capture.size() >= mk_frame_bytes && capture2.size() >= mk_frame_bytes;
    fact(whole,
         "run_piped captures whole frames end-to-end (both queues live)");
    const std::string tail1 =
        whole ? capture.substr(capture.size() - mk_frame_bytes) : std::string();
    const std::string tail2 =
        whole ? capture2.substr(capture2.size() - mk_frame_bytes)
              : std::string();
    fact(whole && tail1.compare(0, 7, "\x1b[2J\x1b[H") == 0 &&
             tail1.find("MATCHLOCK closed") != std::string::npos,
         "the piped capture ends in the whole MATCHLOCK goodbye frame");
    fact(whole && tail1.compare(0, 87, tail2, 0, 87) == 0,
         "both piped scripts end on the same goodbye title line "
         "(clear + 80 cols , byte one )");
  }
  {
    tui_app_t app = make_matchlock_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app, "mq", 0, frames);
    fact(steps == 1,
         "'q' after one action quits on the next step (steps==1, the "
         "goodbye frame is the last)");
  }
  std::printf("matchlock: %d facts, %d failed\n", total, failed);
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
inline int run_test_graph_users_tui_inter_agent_c_usage_matchlock(int argc,
                                                                  char **argv) {
  (void)argc;
  (void)argv;
  // ( 0 , 0 ) = the entry 's own defaults ( the rounds count + the golden seed
  // ) .
  return run_matchlock_selffuzz(0, 0);
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_c_matchlock_FILE_
