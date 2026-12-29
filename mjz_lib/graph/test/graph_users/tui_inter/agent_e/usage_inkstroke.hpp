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
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_e_inkstroke_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_e_inkstroke_FILE_
#include "../../../../../byte_str/formatting/format.hpp"
#include "../../../../opt/euler.hpp"
#include "../../../tui_host.hpp"

// PUZZLE SOLVER'S DESK project 4 -- INKSTROKE ( agent_e , the euler
// family , opt_ns ) : the one-stroke drawing of the puzzle desk . twelve
// junctions , thirteen bridges ; the pen walks with hjkl and inks every
// bridge it crosses ( each bridge exactly once -- the Euler trail IS the
// puzzle ) . every frame the lib 's
// calculate_eulerian_path_undirected_events re-runs over the REMAINING
// bridges ( symmetric rows , the twin-consumption walk ) : the verdict
// answers whether the rest can still be one-stroked FROM THE PEN , and
// the tour overlay paints the lib 's own Hierholzer order as digits on
// the remaining bridges . the state rides the closure 's captures
// ( cause : the keys ; effect : the frame ) .
namespace mjz::graph_ns::test_ns {
namespace inkstroke_detail {

using namespace mjz;
using namespace mjz::graph_ns;
using namespace mjz::graph_ns::opt_ns;

inline constexpr uintlen_t inkstroke_nodes = 12;
inline constexpr uintlen_t inkstroke_edges = 13;
inline constexpr uintlen_t inkstroke_frame_bytes = uintlen_t(7 + 24 * 81);
// junction ( i , j ) has id i * 4 + j , rendered at col 3 * j , row 2 * i
inline constexpr uintlen_t inkstroke_pair_a[inkstroke_edges] = {
    0, 1, 0, 1, 2, 4, 5, 6, 6, 7, 8, 9, 10};
inline constexpr uintlen_t inkstroke_pair_b[inkstroke_edges] = {
    1, 2, 4, 5, 6, 8, 6, 10, 7, 11, 9, 10, 11};

inline uintlen_t inkstroke_node(uintlen_t i, uintlen_t j) noexcept {
  return i * 4 + j;
}

inline void inkstroke_pad(const std::string &line, std::string &out) noexcept {
  const std::string fixed = line.substr(0, 80);
  out += fixed;
  if (fixed.size() < 80)
    out.append(80 - fixed.size(), ' ');
  out += '\n';
}

template <class StrT>
inline std::string inkstroke_std_str(const StrT &s) noexcept {
  return std::string(s.data(), s.data() + s.length());
}

struct inkstroke_state_t {
  uintlen_t pen{1};
  std::array<unsigned char, inkstroke_edges> inked{};
  uintlen_t ink_count{};
  uintlen_t strokes{};
  bool tour{};
  char outcome{'p'}; // p playing , W every bridge inked
  std::string msg{"one stroke -- ink all 13 bridges , none twice"};
  bool quit{};
  uintlen_t tick{};
  std::vector<std::pair<uintlen_t, uintlen_t>> history{};
};

inline void inkstroke_load(inkstroke_state_t &st) noexcept {
  st.pen = 1;
  st.inked.fill(0);
  st.ink_count = 0;
  st.strokes = 0;
  st.tour = false;
  st.outcome = 'p';
  st.msg = "one stroke -- ink all 13 bridges , none twice";
  st.quit = false;
  st.history.clear();
}

// the live recompute : the REMAINING bridges as symmetric rows + one lib
// euler path ride . the verdict answers the one-stroke question from the
// pen 's seat : odd ends , split pieces , stranded pens .
struct inkstroke_view_t {
  traversal_result_t<> forest{};
  euler_result_t<> ride{};
  std::vector<uintlen_t> edge_map{}; // csr edge id -> app edge index
  std::vector<uintlen_t> tour_pos{}; // app edge index -> tour slot
  std::vector<uintlen_t> deg{};      // remaining degree per junction
  uintlen_t odd_count{};
  uintlen_t remaining{};
  char verdict{'p'}; // p can finish , X stuck , W done
};

inline void inkstroke_recompute(const inkstroke_state_t &st,
                                inkstroke_view_t &v) noexcept {
  std::vector<std::vector<uintlen_t>> rows(inkstroke_nodes);
  v.edge_map.clear();
  v.deg.assign(inkstroke_nodes, 0);
  v.remaining = 0;
  for (uintlen_t e = 0; e < inkstroke_edges; ++e) {
    if (st.inked[e])
      continue;
    const uintlen_t a = inkstroke_pair_a[e];
    const uintlen_t b = inkstroke_pair_b[e];
    v.edge_map.push_back(e);
    rows[a].push_back(b);
    rows[b].push_back(a);
    ++v.deg[a];
    ++v.deg[b];
    ++v.remaining;
  }
  v.forest = make_basic_forest(rows);
  v.ride = calculate_eulerian_path_undirected(v.forest);
  // the csr arcs are ordered row by row -- map EACH arc id back to the
  // app bridge it came from ( the walk order and the tour digits ride it )
  v.edge_map.assign(v.forest.edge_count(), uintlen_t(-1));
  for (uintlen_t k = 0; k < v.forest.edge_count(); ++k) {
    const uintlen_t fa = v.forest.get_edge_from(k);
    const uintlen_t fb = v.forest.get_edge_to(k);
    for (uintlen_t e = 0; e < inkstroke_edges; ++e)
      if (!st.inked[e] &&
          ((inkstroke_pair_a[e] == fa && inkstroke_pair_b[e] == fb) ||
           (inkstroke_pair_a[e] == fb && inkstroke_pair_b[e] == fa)))
        v.edge_map[k] = e;
  }
  v.tour_pos.assign(inkstroke_edges, uintlen_t(-1));
  for (uintlen_t slot = 0; slot < v.ride.edges.size(); ++slot)
    v.tour_pos[v.edge_map[v.ride.edges[slot]]] = slot;
  v.odd_count = 0;
  for (uintlen_t n = 0; n < inkstroke_nodes; ++n)
    v.odd_count += v.deg[n] % 2;
  v.verdict = 'p';
  if (v.remaining == 0) {
    v.verdict = 'W';
    return;
  }
  if (!v.ride.ok) {
    v.verdict = 'X'; // split pieces or wrong odd count
    return;
  }
  if (v.odd_count == 0) {
    // the circuit : the pen must sit on a bridge-carrying junction
    if (v.deg[st.pen] == 0)
      v.verdict = 'X'; // stranded on an inked island
    return;
  }
  // two odd ends : the pen must be one of them to finish the stroke
  if (v.deg[st.pen] % 2 == 0)
    v.verdict = 'X';
}

inline std::string inkstroke_digest(const inkstroke_state_t &st,
                                    const inkstroke_view_t &v) noexcept {
  std::string out = "[D] p";
  out += std::to_string(unsigned(st.pen));
  out += " s";
  out += std::to_string(unsigned(st.strokes));
  out += " i";
  out += std::to_string(unsigned(st.ink_count));
  out += " R";
  out += std::to_string(unsigned(v.remaining));
  out += " o";
  out += std::to_string(unsigned(v.odd_count));
  out += " t";
  out += std::to_string(unsigned(st.tour ? 1u : 0u));
  out += " c";
  out += st.outcome;
  return out;
}

inline void inkstroke_apply_key(inkstroke_state_t &st, char key) noexcept {
  if (st.quit)
    return;
  if (key == 'q') {
    st.quit = true;
    return;
  }
  if (st.outcome == 'W' && key != 't')
    return; // the drawing is done -- only the tour overlay still moves
  int di = 0;
  int dj = 0;
  if (key == 'k')
    di = -1;
  if (key == 'j')
    di = 1;
  if (key == 'h')
    dj = -1;
  if (key == 'l')
    dj = 1;
  if (di != 0 || dj != 0) {
    const int pi = int(st.pen / 4) + di;
    const int pj = int(st.pen % 4) + dj;
    if (pi < 0 || pj < 0 || pi >= 3 || pj >= 4) {
      st.msg = "the board has edges -- no bridge leads out";
      return;
    }
    const uintlen_t target = inkstroke_node(uintlen_t(pi), uintlen_t(pj));
    for (uintlen_t e = 0; e < inkstroke_edges; ++e) {
      if ((inkstroke_pair_a[e] == st.pen && inkstroke_pair_b[e] == target) ||
          (inkstroke_pair_a[e] == target && inkstroke_pair_b[e] == st.pen)) {
        if (st.inked[e]) {
          st.msg = "that bridge is already inked -- one stroke, one pass";
          return;
        }
        st.inked[e] = 1;
        ++st.ink_count;
        ++st.strokes;
        st.history.emplace_back(e, st.pen);
        st.pen = target;
        st.msg = "the pen crosses and the bridge stays inked";
        if (st.ink_count == inkstroke_edges) {
          st.outcome = 'W';
          st.msg = "ONE STROKE -- every bridge inked , the desk is drawn";
        }
        return;
      }
    }
    st.msg = "no bridge leads that way";
    return;
  }
  switch (key) {
  case 'u': {
    if (st.history.empty()) {
      st.msg = "nothing to un-ink -- the pen sits at the start";
      break;
    }
    const auto last = st.history.back();
    st.history.pop_back();
    st.inked[last.first] = 0;
    --st.ink_count;
    st.pen = last.second;
    --st.strokes;
    st.msg = "the pen retraces -- the ink dries up";
    break;
  }
  case 't':
    st.tour = !st.tour;
    st.msg = st.tour ? "tour overlay on -- the lib order digits"
                     : "tour overlay off";
    break;
  case 'r':
    inkstroke_load(st);
    st.msg = "the ink washes away -- the pen returns to the odd start";
    break;
  default:
    break; // unknown keys are ignored ( no state , no flash )
  }
}

inline void inkstroke_render(const inkstroke_state_t &st,
                             std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const char pulse[4] = {'|', '/', '-', '\\'};
  std::string title = "INKSTROKE -- the euler desk of one-stroke bridges ";
  title += pulse[st.tick % 4];
  inkstroke_pad(std::string(80, ' ').replace((80 - title.size()) / 2,
                                             title.size(), title),
                out);
  inkstroke_pad(
      " keys: hjkl=cross a bridge  u=un-ink  t=tour overlay  r=reset  "
      "q=quit",
      out);
  inkstroke_view_t v;
  inkstroke_recompute(st, v);
  const std::string hud = inkstroke_std_str(mjz::bstr_ns::format_ns::format(
      mjz::bstr_ns::format_ns::fmt_litteral_ns::operator_fmt<
          version_t{},
          " pen {}  strokes {}  inked {}/13  remaining {}  odd ends {}  "
          "euler ok {}  tour {}">(),
      unsigned(st.pen), unsigned(st.strokes), unsigned(st.ink_count),
      unsigned(v.remaining), unsigned(v.odd_count),
      unsigned(v.ride.ok ? 1u : 0u), unsigned(v.ride.edges.size())));
  inkstroke_pad(" " + hud, out);
  inkstroke_pad(std::string(" >> ") + st.msg, out);
  // the board : junctions , bridges , the pen and the ink
  std::array<std::string, 5> board{};
  for (auto &line : board)
    line.assign(16, ' ');
  for (uintlen_t n = 0; n < inkstroke_nodes; ++n) {
    const uintlen_t i = n / 4;
    const uintlen_t j = n % 4;
    char glyph = char('a' + n);
    if (n == st.pen)
      glyph = '@';
    board[i * 2][3 * j] = glyph;
  }
  for (uintlen_t e = 0; e < inkstroke_edges; ++e) {
    const uintlen_t a = inkstroke_pair_a[e];
    const uintlen_t b = inkstroke_pair_b[e];
    const bool hor = a / 4 == b / 4;
    const char fill = st.inked[e] ? '#' : '-';
    const char vfill = st.inked[e] ? 'H' : '|';
    if (hor) {
      const uintlen_t j = a % 4;
      const uintlen_t row = (a / 4) * 2;
      board[row][3 * j + 1] = fill;
      board[row][3 * j + 2] = fill;
    } else {
      const uintlen_t j = a % 4;
      const uintlen_t row = (a / 4) * 2 + 1;
      board[row][3 * j] = vfill;
    }
    if (st.tour && !st.inked[e] && v.tour_pos[e] != uintlen_t(-1)) {
      const char digit = char('0' + v.tour_pos[e] % 10u);
      if (hor) {
        const uintlen_t j = a % 4;
        board[(a / 4) * 2][3 * j + 2] = digit;
      } else {
        board[(a / 4) * 2 + 1][a % 4] = digit;
      }
    }
  }
  for (const auto &line : board)
    inkstroke_pad("   " + line, out);
  if (v.verdict == 'W')
    inkstroke_pad(" verdict: DONE -- no bridge remains un-inked", out);
  else if (v.verdict == 'X' && v.odd_count > 2)
    inkstroke_pad(" verdict: STUCK -- " +
                      std::to_string(unsigned(v.odd_count)) +
                      " odd ends , no one-stroke covers the rest",
                  out);
  else if (v.verdict == 'X' && !v.ride.ok && v.odd_count <= 2)
    inkstroke_pad(
        " verdict: STUCK -- the remaining bridges fall in split pieces", out);
  else if (v.verdict == 'X')
    inkstroke_pad(
        v.deg[st.pen] == 0 && v.odd_count == 0
            ? " verdict: STUCK -- the pen is stranded on an inked island"
            : " verdict: STUCK -- the pen is not at an odd end",
        out);
  else if (v.odd_count == 0)
    inkstroke_pad(" verdict: CIRCUIT -- every junction even , roam and "
                  "close the stroke",
                  out);
  else
    inkstroke_pad(" verdict: OPEN -- the pen sits at an odd end , the "
                  "stroke can finish",
                  out);
  inkstroke_pad(" " + inkstroke_digest(st, v), out);
  inkstroke_pad(
      " legend: @ pen  a-l junctions  -| open bridges  #H inked  0-9 the "
      "lib tour order",
      out);
  if (st.outcome == 'W')
    inkstroke_pad(
        " >>> ONE STROKE -- thirteen bridges , one pen , no lifts <<<", out);
  else
    inkstroke_pad("", out);
  while (out.size() < inkstroke_frame_bytes)
    inkstroke_pad("", out);
  out.resize(inkstroke_frame_bytes);
}

} // namespace inkstroke_detail

// the app face : the closure 's captures ARE the state .
inline tui_app_t make_inkstroke_app() noexcept {
  inkstroke_detail::inkstroke_state_t st{};
  inkstroke_detail::inkstroke_load(st);
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      inkstroke_detail::inkstroke_apply_key(st, key);
    ++st.tick;
    inkstroke_detail::inkstroke_render(st, io);
    if (st.quit) {
      // one last disciplined frame : the goodbye face
      const std::string bye_title =
          "INKSTROKE closed -- the ink keeps its own counsel";
      const std::string bye_line = std::string(80, ' ').replace(
          (80 - bye_title.size()) / 2, bye_title.size(), bye_title);
      io.replace(uintlen_t(7), 80, bye_line);
      return false;
    }
    return true;
  };
  return app;
}

namespace inkstroke_detail {

inline bool inkstroke_audit_frames(const std::string &frames,
                                   uintlen_t expect_count, const char *&why) {
  why = "";
  if (frames.size() % inkstroke_frame_bytes != 0) {
    why = "frame stream is not a whole number of 1951-byte frames";
    return false;
  }
  const uintlen_t count = frames.size() / inkstroke_frame_bytes;
  if (count != expect_count) {
    why = "frame count mismatch";
    return false;
  }
  for (uintlen_t frame = 0; frame < count; ++frame) {
    const std::string one = frames.substr(
        uintlen_t(frame) * inkstroke_frame_bytes, inkstroke_frame_bytes);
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

inline std::string inkstroke_last_digest(const std::string &frames) {
  if (frames.size() < inkstroke_frame_bytes)
    return "";
  const std::string last = frames.substr(frames.size() - inkstroke_frame_bytes,
                                         inkstroke_frame_bytes);
  const uintlen_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  const uintlen_t end = last.find('\n', hit);
  std::string out = last.substr(hit, end - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back(); // the 80-column pad is not part of the digest
  return out;
}

inline uint64_t inkstroke_next(uint64_t &state) noexcept {
  constexpr uint64_t mul = 6364136223846793005ULL;
  constexpr uint64_t add = 1442695040888963407ULL;
  state = state * mul + add;
  uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  z = z ^ (z >> 31);
  return z;
}

// the independent oracle : degrees , odd ends , one-piece over the
// bridge-carrying junctions -- hand-rolled , no lib call .
inline bool
inkstroke_oracle_ok(const std::array<unsigned char, inkstroke_edges> &inked,
                    uintlen_t &odd_count) noexcept {
  uintlen_t deg[inkstroke_nodes] = {};
  odd_count = 0;
  for (uintlen_t e = 0; e < inkstroke_edges; ++e)
    if (!inked[e]) {
      ++deg[inkstroke_pair_a[e]];
      ++deg[inkstroke_pair_b[e]];
    }
  for (uintlen_t n = 0; n < inkstroke_nodes; ++n)
    odd_count += deg[n] % 2;
  if (odd_count != 0 && odd_count != 2)
    return false;
  // one piece over the bridge-carrying junctions
  uintlen_t par[inkstroke_nodes];
  for (uintlen_t n = 0; n < inkstroke_nodes; ++n)
    par[n] = n;
  auto find = [&](uintlen_t x) noexcept {
    while (par[x] != x)
      x = par[x];
    return x;
  };
  for (uintlen_t e = 0; e < inkstroke_edges; ++e)
    if (!inked[e]) {
      const uintlen_t ra = find(inkstroke_pair_a[e]);
      const uintlen_t rb = find(inkstroke_pair_b[e]);
      if (ra != rb)
        par[ra] = rb;
    }
  uintlen_t anchor = uintlen_t(-1);
  for (uintlen_t e = 0; e < inkstroke_edges; ++e)
    if (!inked[e]) {
      const uintlen_t a = find(inkstroke_pair_a[e]);
      if (anchor == uintlen_t(-1))
        anchor = a;
      else if (anchor != a)
        return false;
    }
  return true;
}

// the independent replay model ( the fuzz oracle ) : hand-rolled , no
// shared code with the app 's transition path .
struct inkstroke_model_t {
  uintlen_t pen{1};
  std::array<unsigned char, inkstroke_edges> inked{};
  uintlen_t ink_count{};
  uintlen_t strokes{};
  bool tour{};
  char outcome{'p'};
  std::vector<std::pair<uintlen_t, uintlen_t>> history{};

  void load() {
    pen = 1;
    inked.fill(0);
    ink_count = 0;
    strokes = 0;
    tour = false;
    outcome = 'p';
    history.clear();
  }
  void key(char k) {
    if (k == 'q' || (outcome == 'W' && k != 't'))
      return;
    int di = 0;
    int dj = 0;
    if (k == 'k')
      di = -1;
    if (k == 'j')
      di = 1;
    if (k == 'h')
      dj = -1;
    if (k == 'l')
      dj = 1;
    if (di != 0 || dj != 0) {
      const int pi = int(pen / 4) + di;
      const int pj = int(pen % 4) + dj;
      if (pi < 0 || pj < 0 || pi >= 3 || pj >= 4)
        return;
      const uintlen_t target = uintlen_t(pi) * 4 + uintlen_t(pj);
      for (uintlen_t e = 0; e < inkstroke_edges; ++e)
        if ((inkstroke_pair_a[e] == pen && inkstroke_pair_b[e] == target) ||
            (inkstroke_pair_a[e] == target && inkstroke_pair_b[e] == pen)) {
          if (inked[e])
            return;
          inked[e] = 1;
          ++ink_count;
          ++strokes;
          history.emplace_back(e, pen);
          pen = target;
          if (ink_count == inkstroke_edges)
            outcome = 'W';
          return;
        }
      return;
    }
    if (k == 'u') {
      if (!history.empty()) {
        const auto last = history.back();
        history.pop_back();
        inked[last.first] = 0;
        --ink_count;
        pen = last.second;
        --strokes;
      }
      return;
    }
    if (k == 't') {
      tour = !tour;
      return;
    }
    if (k == 'r') {
      history.clear();
      load();
      return;
    }
  }
  std::string digest() const {
    uintlen_t odd = 0;
    const bool ok = inkstroke_oracle_ok(inked, odd);
    uintlen_t deg[inkstroke_nodes] = {};
    uintlen_t remaining = 0;
    for (uintlen_t e = 0; e < inkstroke_edges; ++e)
      if (!inked[e]) {
        ++deg[inkstroke_pair_a[e]];
        ++deg[inkstroke_pair_b[e]];
        ++remaining;
      }
    std::string out = "[D] p";
    out += std::to_string(unsigned(pen));
    out += " s";
    out += std::to_string(unsigned(strokes));
    out += " i";
    out += std::to_string(unsigned(ink_count));
    out += " R";
    out += std::to_string(unsigned(remaining));
    out += " o";
    out += std::to_string(unsigned(odd));
    out += " t";
    out += std::to_string(unsigned(tour ? 1u : 0u));
    out += " c";
    out += outcome;
    (void)ok;
    (void)deg;
    return out;
  }
};

} // namespace inkstroke_detail

inline bool run_inkstroke_facts() noexcept {
  using namespace inkstroke_detail;
  int total = 0;
  int failed = 0;
  auto fact = [&](bool ok, const char *why) noexcept {
    ++total;
    if (!ok) {
      ++failed;
      std::printf("inkstroke fact failed: %s\n", why);
    }
  };
  {
    // the opening digest : the pen on the odd start , the tour is real
    tui_app_t app = make_inkstroke_app();
    std::string frames;
    tui_host_t::run_scripted(app, "", 1, frames);
    fact(inkstroke_last_digest(frames) == "[D] p1 s0 i0 R13 o2 t0 cp",
         "the opening frame : 13 bridges remain , TWO odd ends ( 1 and "
         "10 )");
  }
  {
    // the euler ride on the opening board : ok , starts at 1 , 13 arcs
    inkstroke_state_t st;
    inkstroke_load(st);
    inkstroke_view_t v;
    inkstroke_recompute(st, v);
    fact(v.ride.ok && v.ride.first_node == 1 && v.ride.edges.size() == 13,
         "the lib euler path : ok , first_node 1 ( the odd start ) , 13 "
         "walked arcs");
    uintlen_t deg[inkstroke_nodes] = {};
    for (uintlen_t e = 0; e < inkstroke_edges; ++e) {
      ++deg[inkstroke_pair_a[e]];
      ++deg[inkstroke_pair_b[e]];
    }
    fact(deg[1] == 3 && deg[10] == 3 && deg[3] == 0,
         "the odd pair ( 1 , 10 ) carries degree 3 and junction 3 sits "
         "isolated ( degree 0 )");
    fact(v.forest.edge_count() == 2 * inkstroke_edges,
         "the symmetric-rows CSR : 26 arcs ( every bridge both ways )");
    // the walked chain : consecutive arcs share junctions end to end
    ++total;
    bool chain = true;
    uintlen_t cur = v.ride.first_node;
    for (const uintlen_t arc : v.ride.edges) {
      const uintlen_t from = v.forest.get_edge_from(arc);
      const uintlen_t to = v.forest.get_edge_to(arc);
      if (from != cur && to != cur)
        chain = false;
      cur = from == cur ? to : from;
    }
    if (!chain) {
      ++failed;
      std::printf("inkstroke fact failed: %s\n",
                  "the lib tour is a true walk ( consecutive arcs share "
                  "junctions )");
    }
  }
  {
    // crossing : east inks bridge (1,2) , the re-cross is refused
    inkstroke_state_t st;
    inkstroke_load(st);
    inkstroke_apply_key(st, 'l');
    fact(st.pen == 2 && st.ink_count == 1 && st.strokes == 1,
         "'l' crosses bridge (1,2) -- the pen lands on 2");
    inkstroke_apply_key(st, 'h');
    fact(st.pen == 2 && st.msg == "that bridge is already inked -- one "
                                  "stroke, one pass",
         "the re-cross is refused ( one stroke , one pass )");
    inkstroke_apply_key(st, 'k');
    fact(st.pen == 2 && st.msg == "the board has edges -- no bridge "
                                  "leads out",
         "'k' off the top edge flashes the edge msg");
    inkstroke_apply_key(st, 'j');
    fact(st.pen == 6 && st.ink_count == 2, "'j' crosses (2,6) to the "
                                           "middle row");
    inkstroke_apply_key(st, 'u');
    fact(st.pen == 2 && st.ink_count == 1 && st.strokes == 1,
         "'u' dries the last ink -- the pen returns to 2");
  }
  {
    // the verdicts : not at an odd end / stranded / three odd ends
    inkstroke_state_t st;
    inkstroke_load(st);
    st.pen = 6; // even junction , the odds stay { 1 , 10 }
    inkstroke_view_t v;
    inkstroke_recompute(st, v);
    fact(v.verdict == 'X' && v.odd_count == 2 && v.ride.ok,
         "the pen on an EVEN junction with two odd ends elsewhere : "
         "STUCK ( not at an odd end )");
    st.pen = 1;
    st.inked[1] = 1; // (1,2)
    st.inked[3] = 1; // (1,5)
    st.inked[0] = 1; // (0,1)
    st.pen = 2;
    inkstroke_view_t v2;
    inkstroke_recompute(st, v2);
    fact(v2.odd_count == 4 && !v2.ride.ok && v2.verdict == 'X',
         "four odd ends after closing the pen ' s junction : STUCK");
    st.inked[0] = 0;
    st.inked[3] = 0;
    st.pen = 2;
    st.inked[1] = 1;
    st.inked[4] = 1; // (2,6)
    st.inked[7] = 1; // (6,10)
    inkstroke_view_t v3;
    inkstroke_recompute(st, v3);
    fact(v3.odd_count == 0 && v3.ride.ok && v3.verdict == 'X',
         "the stranded pen : all remaining degrees even but the pen "
         "sits inked-in ( STUCK )");
  }
  {
    // the win walk : 13 keys , the full euler trail 1->2->6->10->11->7->
    // 6->5->1->0->4->8->9->10
    const char *script = "ljjlkhhkhjjll";
    tui_app_t app = make_inkstroke_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 2, frames);
    const std::string got = inkstroke_last_digest(frames);
    fact(got == "[D] p10 s13 i13 R0 o0 t0 cW",
         "the 13-key trail inks every bridge ( cW , the other odd end )");
    bool banner = false;
    for (uintlen_t frame = 0; frame + inkstroke_frame_bytes <= frames.size();
         frame += inkstroke_frame_bytes)
      banner = banner || frames.find("ONE STROKE", frame + 7) <
                             frame + inkstroke_frame_bytes;
    fact(banner, "the win frames carry the ONE STROKE banner");
    tui_app_t app2 = make_inkstroke_app();
    std::string frames2;
    tui_host_t::run_scripted(app2, std::string(script) + "ll", 0, frames2);
    fact(inkstroke_last_digest(frames2) == "[D] p10 s13 i13 R0 o0 t0 cW",
         "after the win the pen is frozen ( only 't' still moves )");
    tui_app_t app3 = make_inkstroke_app();
    std::string frames3;
    tui_host_t::run_scripted(app3, std::string(script) + "t", 0, frames3);
    fact(inkstroke_last_digest(frames3) == "[D] p10 s13 i13 R0 o0 t1 cW",
         "'t' still flips the overlay after the win ( t1 )");
  }
  {
    // four DIFFERENT scripts render DIFFERENT frames ( pinned >= 3 )
    tui_app_t app_a = make_inkstroke_app();
    tui_app_t app_b = make_inkstroke_app();
    tui_app_t app_c = make_inkstroke_app();
    tui_app_t app_d = make_inkstroke_app();
    std::string fa, fb, fc, fd;
    tui_host_t::run_scripted(app_a, "l", 2, fa);
    tui_host_t::run_scripted(app_b, "j", 2, fb);
    tui_host_t::run_scripted(app_c, "t", 2, fc);
    tui_host_t::run_scripted(app_d, "u", 2, fd);
    fact(fa != fb && fb != fc && fc != fd && fa != fc && fb != fd && fa != fd,
         "scripts l / j / t / u render four different frame streams");
    fact(inkstroke_last_digest(fa) == "[D] p2 s1 i1 R12 o2 t0 cp",
         "script l : one bridge inked , the odds become { 2 , 10 }");
    fact(inkstroke_last_digest(fc) == "[D] p1 s0 i0 R13 o2 t1 cp",
         "script t : the tour overlay bit t1 with 13 digits painted");
  }
  {
    // determinism : the same script renders byte-identical frames
    tui_app_t app_a = make_inkstroke_app();
    tui_app_t app_b = make_inkstroke_app();
    std::string frames_a, frames_b;
    tui_host_t::run_scripted(app_a, "ljtu", 4, frames_a);
    tui_host_t::run_scripted(app_b, "ljtu", 4, frames_b);
    fact(frames_a == frames_b,
         "the same script twice renders byte-identical frame streams");
    const char *why = "";
    fact(inkstroke_audit_frames(frames_a, 8, why),
         "the 8-frame stream audits clean (24x80 , CSI-clean , prefix)");
  }
  {
    // the idle frames : empty input still renders a settled frame
    tui_app_t app = make_inkstroke_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app, "", 5, frames);
    fact(steps == 5 && frames.size() == 5 * inkstroke_frame_bytes,
         "an empty script with settle 5 renders 5 idle frames");
    fact(frames.substr(0, inkstroke_frame_bytes) !=
             frames.substr(3 * inkstroke_frame_bytes),
         "idle frames animate (the pulse char turns) but the digest holds");
    fact(inkstroke_last_digest(frames) == "[D] p1 s0 i0 R13 o2 t0 cp",
         "5 idle ticks leave the state untouched");
  }
  {
    // the reset key restores the opening digest
    tui_app_t app = make_inkstroke_app();
    std::string frames;
    tui_host_t::run_scripted(app, "ljjlkhk", 0, frames);
    std::string frames2;
    tui_host_t::run_scripted(app, "r", 0, frames2);
    fact(inkstroke_last_digest(frames2) == "[D] p1 s0 i0 R13 o2 t0 cp",
         "'r' after seven crossings restores the opening digest");
  }
  {
    // the end-to-end piped face : the capture ends in the goodbye frame
    // ( a fresh host per ride : one host , one piped drive )
    tui_host_t host_a;
    tui_app_t app = make_inkstroke_app();
    std::string capture;
    host_a.run_piped(app, "ljjq", 2, capture);
    tui_host_t host_b;
    tui_app_t app2 = make_inkstroke_app();
    std::string capture2;
    host_b.run_piped(app2, "tq", 2, capture2);
    const bool whole_frames = capture.size() >= inkstroke_frame_bytes &&
                              capture2.size() >= inkstroke_frame_bytes;
    fact(whole_frames,
         "run_piped captures whole frames end-to-end (both queues live)");
    const std::string tail1 =
        whole_frames ? capture.substr(capture.size() - inkstroke_frame_bytes)
                     : std::string();
    const std::string tail2 =
        whole_frames ? capture2.substr(capture2.size() - inkstroke_frame_bytes)
                     : std::string();
    fact(whole_frames && tail1.compare(0, 7, "\x1b[2J\x1b[H") == 0 &&
             tail1.find("INKSTROKE closed") != std::string::npos,
         "the piped capture ends in the whole INKSTROKE goodbye frame");
    fact(whole_frames && tail1.compare(0, 87, tail2, 0, 87) == 0,
         "both piped scripts end on the same goodbye title line "
         "(clear + 80 cols , byte one)");
  }
  {
    tui_app_t app = make_inkstroke_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app, "lq", 0, frames);
    fact(steps == 1,
         "'q' quits on the first step (the goodbye frame is the last)");
  }
  std::printf("inkstroke: %d facts, %d failed\n", total, failed);
  return failed == 0;
}

// >= 1000 deterministic seeded checks : the lib euler path vs an
// independent degree + piece oracle on random bridge sets ( with full
// walk validation ) , plus random key scripts replayed through the real
// app vs the model .
inline int run_inkstroke_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  using namespace inkstroke_detail;
  uint64_t state = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks = 0;
  uintlen_t fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 1000;
  // arm A : random bridge sets -- lib euler ride vs the oracle + the
  // walk validation ( consecutive arcs , each bridge once , all covered )
  for (uintlen_t round = 0; round < rounds; ++round) {
    inkstroke_state_t st;
    inkstroke_load(st);
    for (uintlen_t e = 0; e < inkstroke_edges; ++e)
      st.inked[e] = static_cast<unsigned char>(
          inkstroke_next(state) % 100u < 40u ? 1u : 0u);
    uintlen_t inked_run = 0;
    for (uintlen_t e = 0; e < inkstroke_edges; ++e)
      inked_run += st.inked[e];
    inkstroke_view_t v;
    inkstroke_recompute(st, v);
    uintlen_t odd = 0;
    const bool oracle = inkstroke_oracle_ok(st.inked, odd);
    ++checks;
    if (v.ride.ok != oracle)
      ++fails;
    ++checks;
    if (v.odd_count != odd)
      ++fails;
    if (oracle) {
      // the walk : each remaining bridge exactly once , a true chain
      ++checks;
      std::vector<uintlen_t> want{};
      for (uintlen_t e = 0; e < inkstroke_edges; ++e)
        if (!st.inked[e])
          want.push_back(e);
      std::vector<uintlen_t> got{};
      for (const uintlen_t arc : v.ride.edges)
        got.push_back(v.edge_map[arc]);
      std::sort(want.begin(), want.end());
      std::sort(got.begin(), got.end());
      if (want != got)
        ++fails;
      ++checks;
      bool chain = true;
      uintlen_t cur = v.ride.first_node;
      for (const uintlen_t arc : v.ride.edges) {
        const uintlen_t from = v.forest.get_edge_from(arc);
        const uintlen_t to = v.forest.get_edge_to(arc);
        if (from != cur && to != cur)
          chain = false;
        cur = from == cur ? to : from;
      }
      if (!chain || v.ride.edges.size() != inkstroke_edges - inked_run)
        ++fails;
      ++checks;
      const uintlen_t odd_start = v.ride.first_node;
      if (odd == 2 && v.deg[odd_start] % 2 == 0)
        ++fails; // the lib starts the path at an ODD junction
    }
  }
  // arm B : random key scripts through the real app vs the model
  const char key_set[] = "hjklutr z";
  for (uintlen_t round = 0; round < rounds; ++round) {
    const uintlen_t len = 1 + uintlen_t(inkstroke_next(state) % 14u);
    std::string script{};
    for (uintlen_t idx = 0; idx < len; ++idx)
      script += key_set[inkstroke_next(state) % (sizeof key_set - 1)];
    tui_app_t app = make_inkstroke_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 2, frames);
    inkstroke_model_t model;
    model.load();
    for (const char k : script)
      model.key(k);
    ++checks;
    if (inkstroke_last_digest(frames) != model.digest())
      ++fails;
    ++checks;
    if (frames.size() != (script.size() + 2) * inkstroke_frame_bytes)
      ++fails;
  }
  std::printf("inkstroke selffuzz: %llu checks, %llu failed\n",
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
inline int run_test_graph_users_tui_inter_agent_e_usage_inkstroke(int argc,
                                                                  char **argv) {
  (void)argc;
  (void)argv;
  // ( 0 , 0 ) = the entry 's own defaults ( the rounds count + the golden seed
  // ) .
  return run_inkstroke_selffuzz(0, 0);
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_e_inkstroke_FILE_
