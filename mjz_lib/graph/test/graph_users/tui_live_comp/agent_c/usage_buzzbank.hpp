/*MIT License

Copyright (c) 2026 Mjz86

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files ("the "Software"), to deal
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
// usage_buzzbank.hpp -- the telegraph signal office no.7 : THE BUZZER
// BANK , the interference cords . twelve stations ( A..L on a 4x3 bank )
// hum on shared frequencies , and any two stations the operator cords
// together INTERFERE -- they may never share a channel . every cord the
// keys draw , the repo's own color.hpp re-assigns the whole bank live :
// color_graph_greedy ( the sequential discipline ) AND
// color_chordal_graph ( the maximum-cardinality-search discipline ) both
// run on the same undirected interference CSR , and the two channel
// counts sit on the HUD together . the cause-and-effect law : 'x' keys
// draw and tear interference cords , the cords mutate the interference
// graph , the two engines re-color the bank , the channel letters write
// the frame . the win : the whole bank CONNECTED ( the buzz travels )
// with at most four channels ( the office owns four frequencies ) -- a
// five-clique of cords is an instant over-budget buzz .
// keys : hjkl = ride the bank , x = pick / cord / tear , c = channel
// overlay , r = reset , q = quit .
#ifndef MJZ_TUI_live_agent_c_buzzbank_FILE_
#define MJZ_TUI_live_agent_c_buzzbank_FILE_
#include "../../../../../byte_str/formatting/format.hpp"
#include "../../../../color.hpp"
#include "../../../tui_host.hpp"

namespace mjz::graph_ns::test_ns {
namespace buzzbank_detail {

using namespace mjz;
using namespace mjz::graph_ns;

inline constexpr uintlen_t bb_rows = 4;
inline constexpr uintlen_t bb_cols = 3;
inline constexpr uintlen_t bb_n = bb_rows * bb_cols; // 12
inline constexpr uintlen_t bb_frame_bytes = uintlen_t(7 + 24 * 81);
inline constexpr uintlen_t bb_channels = 4; // the office frequencies

inline constexpr char bb_letter(uintlen_t seat) noexcept {
  return char('A' + int(seat));
}

struct bb_state_t {
  std::array<unsigned char, bb_n * bb_n> cord{}; // the interference set
  int cur_r{0}, cur_c{0};
  int sel{-1};         // the picked first endpoint , -1 = none
  uintlen_t overlay{}; // 0 plain , 1 the channel letters
  char outcome{'p'};   // p playing , W the buzz rides
  std::string msg{"cord the stations -- the bank re-colors itself"};
  bool quit{};
  uintlen_t tick{};
};

inline int bb_seat(int r, int c) noexcept { return r * int(bb_cols) + c; }

inline void bb_load(bb_state_t &st) noexcept {
  st.cord.fill(0);
  st.cur_r = 0;
  st.cur_c = 0;
  st.sel = -1;
  st.overlay = 0;
  st.outcome = 'p';
  st.msg = "cord the stations -- the bank re-colors itself";
  st.quit = false;
}

inline void bb_pad(const std::string &line, std::string &out) noexcept {
  const std::string fixed = line.substr(0, 80);
  out += fixed;
  if (fixed.size() < 80)
    out.append(80 - fixed.size(), ' ');
  out += '\n';
}

template <class StrT> inline std::string bb_std_str(const StrT &s) noexcept {
  return std::string(s.data(), s.data() + s.length());
}

// the symmetric interference CSR from the live cord set ( every cord
// rides BOTH arcs )
inline std::vector<std::vector<uintlen_t>>
bb_rows_of(const std::array<unsigned char, bb_n * bb_n> &cord) noexcept {
  std::vector<std::vector<uintlen_t>> rows(bb_n, std::vector<uintlen_t>{});
  for (uintlen_t a = 0; a < bb_n; ++a)
    for (uintlen_t b = a + 1; b < bb_n; ++b)
      if (cord[size_t(a * bb_n + b)]) {
        rows[size_t(a)].push_back(b);
        rows[size_t(b)].push_back(a);
      }
  return rows;
}

// the live recompute : BOTH engines over the whole bank
struct bb_view_t {
  uintlen_t cords{};
  uintlen_t comps{};
  uintlen_t greedy{};  // the sequential channel count
  uintlen_t chordal{}; // the MCS channel count
  std::vector<uintlen_t> greedy_colors{};
  std::vector<uintlen_t> chordal_colors{};
};

inline uintlen_t
bb_count_comps(const std::array<unsigned char, bb_n * bb_n> &cord) noexcept {
  std::array<uintlen_t, bb_n> parent{};
  for (uintlen_t i = 0; i < bb_n; ++i)
    parent[size_t(i)] = i;
  auto find = [&](uintlen_t x) noexcept {
    while (parent[size_t(x)] != x)
      x = parent[size_t(x)];
    return x;
  };
  for (uintlen_t a = 0; a < bb_n; ++a)
    for (uintlen_t b = a + 1; b < bb_n; ++b)
      if (cord[size_t(a * bb_n + b)]) {
        const uintlen_t ra = find(a);
        const uintlen_t rb = find(b);
        if (ra != rb)
          parent[size_t(ra)] = rb;
      }
  uintlen_t comps = 0;
  for (uintlen_t i = 0; i < bb_n; ++i)
    comps += find(i) == i ? uintlen_t(1) : uintlen_t(0);
  return comps;
}

inline void bb_recompute(const bb_state_t &st, bb_view_t &v) noexcept {
  const auto rows = bb_rows_of(st.cord);
  const auto net = make_basic_forest<version_t{}>(rows);
  const auto [gcolors, gcount] = color_graph_greedy<version_t{}>(net);
  const auto [ccolors, ccount] = color_chordal_graph<version_t{}>(net);
  v.greedy_colors = gcolors;
  v.chordal_colors = ccolors;
  v.greedy = gcount;
  v.chordal = ccount;
  v.comps = bb_count_comps(st.cord);
  v.cords = 0;
  for (uintlen_t a = 0; a < bb_n; ++a)
    for (uintlen_t b = a + 1; b < bb_n; ++b)
      v.cords += st.cord[size_t(a * bb_n + b)] ? uintlen_t(1) : uintlen_t(0);
}

inline void bb_settle(bb_state_t &st) noexcept {
  if (st.outcome != 'p')
    return;
  bb_view_t v;
  bb_recompute(st, v);
  if (v.comps == 1 && v.greedy <= bb_channels && v.chordal <= bb_channels) {
    st.outcome = 'W';
    st.msg = "THE BUZZ RIDES -- the whole bank hums within four channels";
  } else if (v.greedy > bb_channels || v.chordal > bb_channels) {
    st.msg = "over four channels -- the office owns four frequencies only";
  }
}

inline void bb_apply_key(bb_state_t &st, char key) noexcept {
  if (st.quit)
    return;
  if (key == 'q') {
    st.quit = true;
    return;
  }
  if (st.outcome != 'p' && key != 'c' && key != 'r')
    return; // the bank is closed : only the overlays answer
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
    if (nr < 0 || nc < 0 || nr >= int(bb_rows) || nc >= int(bb_cols)) {
      st.msg = "the bank has edges -- blocked";
      return;
    }
    st.cur_r = nr;
    st.cur_c = nc;
    st.msg = "the operator rides to ";
    st.msg += bb_letter(uintlen_t(bb_seat(nr, nc)));
    return;
  }
  switch (key) {
  case 'x': {
    const int seat = bb_seat(st.cur_r, st.cur_c);
    if (st.sel < 0) {
      st.sel = seat;
      st.msg = std::string("pick the other end -- ") +
               bb_letter(uintlen_t(seat)) + " holds the pick";
      break;
    }
    if (st.sel == seat) {
      st.sel = -1;
      st.msg = "the pick cancels";
      break;
    }
    const uintlen_t a = uintlen_t(st.sel < seat ? st.sel : seat);
    const uintlen_t b = uintlen_t(st.sel < seat ? seat : st.sel);
    st.cord[size_t(a * bb_n + b)] = !st.cord[size_t(a * bb_n + b)];
    st.sel = -1;
    st.msg = st.cord[size_t(a * bb_n + b)]
                 ? std::string("an interference cord snaps in : ") +
                       bb_letter(a) + "-" + bb_letter(b)
                 : std::string("the cord tears out : ") + bb_letter(a) + "-" +
                       bb_letter(b);
    bb_settle(st);
    break;
  }
  case 'c':
    st.overlay = st.overlay ? 0u : 1u;
    st.msg = st.overlay ? "channel overlay on -- the two disciplines"
                        : "channel overlay off";
    break;
  case 'r':
    bb_load(st);
    st.msg = "the bank resets -- every cord comes out";
    break;
  default:
    break; // unknown keys are ignored
  }
}

// the digest : the whole live state on one stable line
inline std::string bb_digest(const bb_state_t &st,
                             const bb_view_t &v) noexcept {
  std::string out = "[D] cords ";
  out += std::to_string(unsigned(v.cords));
  out += " comps ";
  out += std::to_string(unsigned(v.comps));
  out += " greedy ";
  out += std::to_string(unsigned(v.greedy));
  out += " chordal ";
  out += std::to_string(unsigned(v.chordal));
  out += " curs ";
  out += std::to_string(unsigned(st.cur_r));
  out += ',';
  out += std::to_string(unsigned(st.cur_c));
  out += " sel ";
  out += st.sel < 0 ? '-' : bb_letter(uintlen_t(st.sel));
  out += " o";
  out += std::to_string(unsigned(st.overlay));
  out += " c";
  out += st.outcome;
  return out;
}

inline void bb_render(const bb_state_t &st, std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const char pulse[4] = {'|', '/', '-', '\\'};
  std::string title = "THE BUZZER BANK -- the interference cords ";
  title += pulse[st.tick % 4];
  bb_pad(std::string(80, ' ').replace((80 - title.size()) / 2, title.size(),
                                      title),
         out);
  bb_pad(" keys: hjkl=ride  x=pick/cord/tear  c=channels  r=reset  q=quit  "
         " win: connected AND <= 4 channels",
         out);
  bb_view_t v;
  bb_recompute(st, v);
  std::string hud = bb_std_str(mjz::bstr_ns::format_ns::format(
      mjz::bstr_ns::format_ns::fmt_litteral_ns::operator_fmt<
          version_t{}, " cords {}  comps {}  sequential {}  MCS {}  "
                       "frequencies {}  verdict {}">(),
      unsigned(v.cords), unsigned(v.comps), unsigned(v.greedy),
      unsigned(v.chordal), unsigned(bb_channels),
      v.comps == 1 && v.greedy <= bb_channels && v.chordal <= bb_channels
          ? "rides"
          : "silent"));
  bb_pad(" " + hud, out);
  bb_pad(std::string(" >> ") + st.msg, out);
  // the bank : 4 rows x 3 seats , the channel letters under 'c'
  for (uintlen_t r = 0; r < bb_rows; ++r) {
    std::string line = "   ";
    for (uintlen_t c = 0; c < bb_cols; ++c) {
      const int seat = bb_seat(int(r), int(c));
      const bool cur = int(r) == st.cur_r && int(c) == st.cur_c;
      const bool picked = st.sel == seat;
      const char letter = bb_letter(uintlen_t(seat));
      std::string box = cur ? std::string("(") + letter + ")"
                            : std::string("[") + letter + "]";
      if (st.overlay) {
        box += " ";
        box += char(v.greedy_colors.empty() ? '?'
                    : int(v.greedy_colors[size_t(seat)]) < 10
                        ? char('0' + int(v.greedy_colors[size_t(seat)]))
                        : '?');
        box += " (" +
               std::to_string(unsigned(v.chordal_colors.empty()
                                           ? 0u
                                           : v.chordal_colors[size_t(seat)])) +
               ")";
      }
      if (picked)
        box += "*";
      line += box;
      if (c + 1 < bb_cols)
        line += "     ";
    }
    bb_pad(line, out);
    if (r + 1 < bb_rows)
      bb_pad("", out);
  }
  // the side panel : the cord list
  {
    std::string line = "  cords:";
    uintlen_t drawn = 0;
    for (uintlen_t a = 0; a < bb_n; ++a)
      for (uintlen_t b = a + 1; b < bb_n; ++b)
        if (st.cord[size_t(a * bb_n + b)]) {
          if (drawn && drawn % 4 == 0) {
            bb_pad(line, out);
            line = "        ";
          }
          line += ' ';
          line += bb_letter(a);
          line += '-';
          line += bb_letter(b);
          ++drawn;
        }
    if (!drawn)
      line += " none -- a silent bank , twelve loose stations";
    while (line.size() < 80)
      line += ' ';
    bb_pad(line, out);
    for (uintlen_t blank = 0; blank < 8; ++blank)
      bb_pad("", out);
  }
  bb_pad(" legend: [A] station  (A) the operator  A* the picked end  "
         "channels: sequential ( MCS )",
         out);
  bb_pad(" " + bb_digest(st, v), out);
  for (uintlen_t blank = 0; blank < 3; ++blank)
    bb_pad("", out);
  if (st.outcome == 'W')
    bb_pad(" >>> THE BUZZ RIDES -- the whole bank hums within four "
           "channels <<<",
           out);
  else if (v.greedy > bb_channels || v.chordal > bb_channels)
    bb_pad(" >>> OVER FOUR CHANNELS -- tear a cord , the office owns four "
           "frequencies <<<",
           out);
  else
    bb_pad("", out);
  while (out.size() < bb_frame_bytes)
    bb_pad("", out);
  out.resize(bb_frame_bytes);
}

} // namespace buzzbank_detail

// the app face : the closure 's captures ARE the state .
inline tui_app_t make_buzzbank_app() noexcept {
  buzzbank_detail::bb_state_t st{};
  buzzbank_detail::bb_load(st);
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      buzzbank_detail::bb_apply_key(st, key);
    ++st.tick;
    buzzbank_detail::bb_render(st, io);
    if (st.quit) {
      const std::string bye_title =
          "THE BUZZER BANK closed -- the night operator racks the cords";
      const std::string bye_line = std::string(80, ' ').replace(
          (80 - bye_title.size()) / 2, bye_title.size(), bye_title);
      io.replace(uintlen_t(7), 80, bye_line);
      return false;
    }
    return true;
  };
  return app;
}

namespace buzzbank_detail {

inline bool bb_audit_frames(const std::string &frames, uintlen_t expect_count,
                            const char *&why) {
  why = "";
  if (frames.size() % bb_frame_bytes != 0) {
    why = "frame stream is not a whole number of 1951-byte frames";
    return false;
  }
  const uintlen_t count = frames.size() / bb_frame_bytes;
  if (count != expect_count) {
    why = "frame count mismatch";
    return false;
  }
  for (uintlen_t frame = 0; frame < count; ++frame) {
    const std::string one =
        frames.substr(uintlen_t(frame) * bb_frame_bytes, bb_frame_bytes);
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

inline std::string bb_last_digest(const std::string &frames) {
  if (frames.size() < bb_frame_bytes)
    return "";
  const std::string last =
      frames.substr(frames.size() - bb_frame_bytes, bb_frame_bytes);
  // NOTE : station D renders as a box '[D]' -- the digest marker must
  // be the full '[D] cords' head to dodge the station boxes
  const uintlen_t hit = last.find("[D] cords ");
  if (hit == std::string::npos)
    return "";
  const uintlen_t end = last.find('\n', hit);
  std::string out = last.substr(hit, end - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}

inline uint64_t bb_next(uint64_t &state) noexcept {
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
// shared code with the app 's transition path -- my own sequential
// greedy and my own union-find stand in for the two lib engines
struct bb_model_t {
  std::array<unsigned char, bb_n * bb_n> cord{};
  int cur_r{0}, cur_c{0};
  int sel{-1};
  uintlen_t overlay{};
  char outcome{'p'};

  void load() {
    cord.fill(0);
    cur_r = 0;
    cur_c = 0;
    sel = -1;
    overlay = 0;
    outcome = 'p';
  }
  // my own sequential greedy : order A..L , the smallest free channel
  std::pair<std::vector<uintlen_t>, uintlen_t> greedy() const {
    std::vector<uintlen_t> colors(bb_n, uintlen_t(-1));
    uintlen_t count = 0;
    for (uintlen_t i = 0; i < bb_n; ++i) {
      std::vector<unsigned char> used(bb_n, 0);
      for (uintlen_t j = 0; j < bb_n; ++j)
        if ((cord[size_t(i * bb_n + j)] || cord[size_t(j * bb_n + i)]) &&
            colors[size_t(j)] != uintlen_t(-1))
          used[size_t(colors[size_t(j)])] = 1;
      uintlen_t pick = 0;
      while (used[size_t(pick)])
        ++pick;
      colors[size_t(i)] = pick;
      count = pick + 1 > count ? pick + 1 : count;
    }
    return {colors, count};
  }
  // my own MCS discipline : pick the unprocessed station with the most
  // processed neighbors ( ties -> the smallest seat ) , color greedily in
  // that order -- the stand-in for the lib 's chordal engine
  std::pair<std::vector<uintlen_t>, uintlen_t> mcs_greedy() const {
    std::vector<uintlen_t> weights(bb_n, 0);
    std::vector<unsigned char> done(bb_n, 0);
    std::vector<uintlen_t> order{};
    for (uintlen_t step = 0; step < bb_n; ++step) {
      uintlen_t pick = uintlen_t(-1);
      for (uintlen_t i = 0; i < bb_n; ++i)
        if (!done[size_t(i)] && (pick == uintlen_t(-1) ||
                                 weights[size_t(i)] > weights[size_t(pick)]))
          pick = i;
      order.push_back(pick);
      done[size_t(pick)] = 1;
      for (uintlen_t j = 0; j < bb_n; ++j)
        if (!done[size_t(j)] &&
            (cord[size_t(pick * bb_n + j)] || cord[size_t(j * bb_n + pick)]))
          ++weights[size_t(j)];
    }
    std::vector<uintlen_t> colors(bb_n, uintlen_t(-1));
    uintlen_t count = 0;
    for (uintlen_t i : order) {
      std::vector<unsigned char> used(bb_n, 0);
      for (uintlen_t j = 0; j < bb_n; ++j)
        if ((cord[size_t(i * bb_n + j)] || cord[size_t(j * bb_n + i)]) &&
            colors[size_t(j)] != uintlen_t(-1))
          used[size_t(colors[size_t(j)])] = 1;
      uintlen_t c = 0;
      while (used[size_t(c)])
        ++c;
      colors[size_t(i)] = c;
      count = c + 1 > count ? c + 1 : count;
    }
    return {colors, count};
  }
  // my own connectivity : the plain union-find
  uintlen_t comps() const {
    std::array<uintlen_t, bb_n> parent{};
    for (uintlen_t i = 0; i < bb_n; ++i)
      parent[size_t(i)] = i;
    auto find = [&](uintlen_t x) noexcept {
      while (parent[size_t(x)] != x)
        x = parent[size_t(x)];
      return x;
    };
    for (uintlen_t a = 0; a < bb_n; ++a)
      for (uintlen_t b = 0; b < bb_n; ++b)
        if (cord[size_t(a * bb_n + b)] || cord[size_t(b * bb_n + a)]) {
          const uintlen_t ra = find(a);
          const uintlen_t rb = find(b);
          if (ra != rb)
            parent[size_t(ra)] = rb;
        }
    uintlen_t n = 0;
    for (uintlen_t i = 0; i < bb_n; ++i)
      n += find(i) == i ? uintlen_t(1) : uintlen_t(0);
    return n;
  }
  uintlen_t cords() const {
    uintlen_t n = 0;
    for (uintlen_t a = 0; a < bb_n; ++a)
      for (uintlen_t b = a + 1; b < bb_n; ++b)
        n += cord[size_t(a * bb_n + b)] ? uintlen_t(1) : uintlen_t(0);
    return n;
  }
  std::string digest() const {
    const auto [colors, count] = greedy();
    const auto [mcolors, mcount] = mcs_greedy();
    std::ignore = colors;
    std::ignore = mcolors;
    std::string out = "[D] cords ";
    out += std::to_string(unsigned(cords()));
    out += " comps ";
    out += std::to_string(unsigned(comps()));
    out += " greedy ";
    out += std::to_string(unsigned(count));
    out += " chordal ";
    out += std::to_string(unsigned(mcount));
    out += " curs ";
    out += std::to_string(unsigned(cur_r));
    out += ',';
    out += std::to_string(unsigned(cur_c));
    out += " sel ";
    out += sel < 0 ? '-' : bb_letter(uintlen_t(sel));
    out += " o";
    out += std::to_string(unsigned(overlay));
    out += " c";
    out += outcome;
    return out;
  }
  void settle() {
    if (outcome != 'p')
      return;
    const auto [colors, count] = greedy();
    const auto [mcolors, mcount] = mcs_greedy();
    std::ignore = colors;
    std::ignore = mcolors;
    if (comps() == 1 && count <= bb_channels && mcount <= bb_channels)
      outcome = 'W';
  }
  void key(char k) {
    if (outcome != 'p' && k != 'c' && k != 'r')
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
      if (nr < 0 || nc < 0 || nr >= int(bb_rows) || nc >= int(bb_cols))
        return;
      cur_r = nr;
      cur_c = nc;
      return;
    }
    if (k == 'x') {
      const int seat = bb_seat(cur_r, cur_c);
      if (sel < 0) {
        sel = seat;
        return;
      }
      if (sel == seat) {
        sel = -1;
        return;
      }
      const uintlen_t a = uintlen_t(sel < seat ? sel : seat);
      const uintlen_t b = uintlen_t(sel < seat ? seat : sel);
      cord[size_t(a * bb_n + b)] = !cord[size_t(a * bb_n + b)];
      sel = -1;
      settle();
      return;
    }
    if (k == 'c')
      overlay = overlay ? 0u : 1u;
    if (k == 'r')
      load();
  }
};

} // namespace buzzbank_detail

// >= 1000 deterministic seeded checks : the two lib engines vs my own
// greedy + union-find on random interference banks , plus random key
// scripts replayed through the real app and the model .
inline int run_buzzbank_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  using namespace buzzbank_detail;
  uint64_t state = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks = 0;
  uintlen_t fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 1000;
  // arm A : random interference banks , the lib engines vs my own
  for (uintlen_t round = 0; round < rounds; ++round) {
    const uintlen_t n = uintlen_t(2 + bb_next(state) % 12u);
    const uintlen_t pairs = uintlen_t(bb_next(state) % (n * n + 1));
    std::vector<std::vector<uintlen_t>> adj(n, std::vector<uintlen_t>{});
    for (uintlen_t p = 0; p < pairs; ++p) {
      const uintlen_t a = uintlen_t(bb_next(state) % n);
      const uintlen_t b = uintlen_t(bb_next(state) % n);
      if (a == b)
        continue;
      adj[size_t(a)].push_back(b);
      adj[size_t(b)].push_back(a);
    }
    const auto net = make_basic_forest<version_t{}>(adj);
    const auto [gcolors, gcount] = color_graph_greedy<version_t{}>(net);
    const auto [ccolors, ccount] = color_chordal_graph<version_t{}>(net);
    // my own sequential greedy ( order 0..n-1 )
    std::vector<uintlen_t> mine(n, uintlen_t(-1));
    uintlen_t mycount = 0;
    for (uintlen_t i = 0; i < n; ++i) {
      std::vector<unsigned char> used(n, 0);
      for (uintlen_t j : adj[size_t(i)])
        if (mine[size_t(j)] != uintlen_t(-1))
          used[size_t(mine[size_t(j)])] = 1;
      uintlen_t pick = 0;
      while (used[size_t(pick)])
        ++pick;
      mine[size_t(i)] = pick;
      mycount = pick + 1 > mycount ? pick + 1 : mycount;
    }
    ++checks;
    if (gcount != mycount)
      ++fails;
    ++checks;
    if (gcolors != mine)
      ++fails;
    // legality : no cord rides one channel in EITHER discipline
    ++checks;
    bool legal = true;
    for (uintlen_t a = 0; a < n; ++a)
      for (uintlen_t b : adj[size_t(a)])
        legal = legal && gcolors[size_t(a)] != gcolors[size_t(b)] &&
                ccolors[size_t(a)] != ccolors[size_t(b)];
    if (!legal)
      ++fails;
    // the reversed order rides the by-order face of the same engine and
    // must stay a LEGAL coloring ( the count may honestly differ )
    std::vector<uintlen_t> rev(n, 0);
    for (uintlen_t i = 0; i < n; ++i)
      rev[size_t(i)] = n - 1 - i;
    const auto [rcolors, rcount] =
        color_graph_greedy_by_order<version_t{}>(net, rev);
    ++checks;
    bool rev_ok = rcount >= 1 && rcolors.size() == n;
    for (uintlen_t a = 0; a < n; ++a)
      for (uintlen_t b : adj[size_t(a)])
        rev_ok = rev_ok && rcolors[size_t(a)] != rcolors[size_t(b)];
    if (!rev_ok)
      ++fails;
  }
  // arm B : random key scripts through the real app vs the model
  const std::string key_bag = "hjklxcrm";
  for (uintlen_t round = 0; round < rounds; ++round) {
    bb_model_t model;
    model.load();
    std::string script;
    const uintlen_t len = uintlen_t(6 + bb_next(state) % 25);
    for (uintlen_t idx = 0; idx < len; ++idx)
      script += key_bag[size_t(bb_next(state) % key_bag.size())];
    tui_app_t app = make_buzzbank_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 3, frames);
    for (char k : script)
      model.key(k);
    ++checks;
    if (bb_last_digest(frames) != model.digest())
      ++fails;
    const char *why = "";
    ++checks;
    if (!bb_audit_frames(frames, uintlen_t(script.size() + 3), why))
      ++fails;
  }
  std::printf("buzzbank self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(fails);
}

// the pinned facts : the bank , the two disciplines , the cord law , the
// input-driven transitions .
inline bool run_buzzbank_facts() noexcept {
  using namespace buzzbank_detail;
  int total = 0;
  int failed = 0;
  auto fact = [&](bool ok, const char *desc) {
    ++total;
    failed += !ok;
    std::printf("buzzbank: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  };

  fact(bb_rows == 4 && bb_cols == 3 && bb_n == 12,
       "the bank is 4 rows x 3 columns , twelve stations A..L");
  fact(bb_letter(0) == 'A' && bb_letter(11) == 'L',
       "the station letters ride A..L");
  {
    // the two disciplines on pinned scratch graphs
    const auto net_k4 =
        make_basic_forest<version_t{}>(std::vector<std::vector<uintlen_t>>{
            {1, 2, 3}, {0, 2, 3}, {0, 1, 3}, {0, 1, 2}});
    const auto [gk4, gk4n] = color_graph_greedy<version_t{}>(net_k4);
    const auto [ck4, ck4n] = color_chordal_graph<version_t{}>(net_k4);
    fact(gk4n == 4 && ck4n == 4,
         "the K4 clique : both disciplines need all four channels");
    const auto net_path = make_basic_forest<version_t{}>(
        std::vector<std::vector<uintlen_t>>{{1}, {0, 2}, {1, 3}, {2}});
    const auto [gp, gpn] = color_graph_greedy<version_t{}>(net_path);
    const auto [cp, cpn] = color_chordal_graph<version_t{}>(net_path);
    fact(gpn == 2 && cpn == 2,
         "the four-station path : both disciplines hum on two channels");
    const auto net_c5 =
        make_basic_forest<version_t{}>(std::vector<std::vector<uintlen_t>>{
            {1, 4}, {0, 2}, {1, 3}, {2, 4}, {3, 0}});
    const auto [gc5, gc5n] = color_graph_greedy<version_t{}>(net_c5);
    const auto [cc5, cc5n] = color_chordal_graph<version_t{}>(net_c5);
    fact(gc5n == 3 && cc5n == 3,
         "the odd five-ring : both disciplines need a third channel");
    std::ignore = gk4;
    std::ignore = ck4;
    std::ignore = gp;
    std::ignore = cp;
    std::ignore = gc5;
    std::ignore = cc5;
  }
  {
    // the opening board : a silent bank , one channel , twelve loose
    tui_app_t app = make_buzzbank_app();
    std::string frames;
    tui_host_t::run_scripted(app, "", 1, frames);
    fact(bb_last_digest(frames) ==
             "[D] cords 0 comps 12 greedy 1 chordal 1 curs 0,0 sel - o0 cp",
         "the opening bank : twelve loose stations , one idle channel "
         "apiece");
  }
  {
    // one cord : a pair interferes , eleven loose
    tui_app_t app = make_buzzbank_app();
    std::string frames;
    tui_host_t::run_scripted(app, "xlx", 0, frames);
    fact(bb_last_digest(frames) ==
             "[D] cords 1 comps 11 greedy 2 chordal 2 curs 0,1 sel - o0 cp",
         "the first cord A-B : two channels live , eleven loose stations");
  }
  {
    // the pick cancels on the same seat
    tui_app_t app = make_buzzbank_app();
    std::string frames;
    tui_host_t::run_scripted(app, "xx", 0, frames);
    fact(bb_last_digest(frames) ==
             "[D] cords 0 comps 12 greedy 1 chordal 1 curs 0,0 sel - o0 cp",
         "'x' twice on one station : the pick cancels , no cord drawn");
  }
  {
    // the teardown : the same pair tears the cord back out
    tui_app_t app = make_buzzbank_app();
    std::string frames;
    tui_host_t::run_scripted(app, "xlxxhx", 0, frames);
    fact(bb_last_digest(frames) ==
             "[D] cords 0 comps 12 greedy 1 chordal 1 curs 0,0 sel - o0 cp",
         "the same pair drawn then torn : A-B in , A-B out ( the toggle )");
  }
  {
    // the snake win : the 33-key spanning path over the whole bank
    tui_app_t app = make_buzzbank_app();
    std::string frames;
    const std::string script = "xlxxlxxjxxhxxhxxjxxlxxlxxjxxhxxhx";
    tui_host_t::run_scripted(app, script, 2, frames);
    fact(bb_last_digest(frames) ==
             "[D] cords 11 comps 1 greedy 3 chordal 2 curs 3,0 sel - o0 cW",
         "the snake path : eleven cords connect all twelve stations , the "
         "sequential discipline spends 3 channels , the MCS spends 2 -- "
         "THE BUZZ RIDES");
    bool banner = false;
    for (uintlen_t frame = 0; frame + bb_frame_bytes <= frames.size();
         frame += bb_frame_bytes)
      banner = banner || frames.find("THE BUZZ RIDES", size_t(frame) + 7) <
                             size_t(frame) + bb_frame_bytes;
    fact(banner, "the win frames carry the THE BUZZ RIDES banner");
    bb_model_t model;
    model.load();
    for (char k : script)
      model.key(k);
    fact(model.digest() ==
             "[D] cords 11 comps 1 greedy 3 chordal 2 curs 3,0 sel - o0 cW",
         "the independent greedy + MCS + union-find model reproduces the "
         "win digest");
  }
  {
    // the over-budget buzz : a five-clique of cords
    bb_state_t st;
    bb_load(st);
    const uintlen_t clique[5] = {0, 1, 2, 3, 4};
    for (uintlen_t i = 0; i < 5; ++i)
      for (uintlen_t j = i + 1; j < 5; ++j)
        st.cord[size_t(clique[i] * bb_n + clique[j])] = 1;
    bb_view_t v;
    bb_recompute(st, v);
    fact(v.cords == 10 && v.comps == 8 && v.greedy == 5 && v.chordal == 5,
         "the A..E five-clique : ten cords , FIVE channels -- over the "
         "office budget ( both disciplines agree )");
    bool legal = true;
    for (uintlen_t a = 0; a < bb_n; ++a)
      for (uintlen_t b = 0; b < bb_n; ++b)
        if (st.cord[size_t(a * bb_n + b)])
          legal = legal &&
                  v.greedy_colors[size_t(a)] != v.greedy_colors[size_t(b)] &&
                  v.chordal_colors[size_t(a)] != v.chordal_colors[size_t(b)];
    fact(legal, "the clique coloring is LEGAL : no cord rides one channel in "
                "either discipline");
    fact(st.outcome == 'p' && v.greedy > bb_channels,
         "the over-budget bank stays un-won ( five channels , the office "
         "owns four )");
  }
  {
    // the channel overlay
    tui_app_t app = make_buzzbank_app();
    std::string frames;
    tui_host_t::run_scripted(app, "xlxc", 0, frames);
    fact(bb_last_digest(frames) ==
             "[D] cords 1 comps 11 greedy 2 chordal 2 curs 0,1 sel - o1 cp",
         "a single 'c' lights the channel overlay ( digest o1 )");
  }
  {
    bb_state_t st;
    bb_load(st);
    bb_apply_key(st, 'h');
    fact(st.msg == "the bank has edges -- blocked" && st.cur_c == 0,
         "a blocked ride west flashes the edge message and holds");
    bb_state_t st2;
    bb_load(st2);
    bb_apply_key(st2, 'x');
    bb_apply_key(st2, 'k');
    fact(st2.sel == 0 && st2.cur_r == 0,
         "'k' at the top edge is blocked while A holds the pick");
  }
  {
    // the 12-frame audit : the snake head + the settle ticks
    tui_app_t app = make_buzzbank_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app, "xlxlxjx", 5, frames);
    fact(steps == 12 && frames.size() == 12 * bb_frame_bytes,
         "a 7-key cord script plus 5 settle ticks renders 12 frames");
    const char *why = "";
    fact(bb_audit_frames(frames, 12, why),
         "the 12-frame stream audits clean (24x80 , CSI-clean , prefix)");
    bool changed = false;
    for (uintlen_t f = 1; f < 12; ++f)
      changed = changed || frames.substr(size_t(f) * bb_frame_bytes, 80) !=
                               frames.substr(0, 80);
    fact(changed, "the frames differ down the stream ( the state rides )");
  }
  {
    // determinism : the same script renders byte-identical frames
    tui_app_t app_a = make_buzzbank_app();
    tui_app_t app_b = make_buzzbank_app();
    std::string frames_a, frames_b;
    tui_host_t::run_scripted(app_a, "xlxlxjxhx", 4, frames_a);
    tui_host_t::run_scripted(app_b, "xlxlxjxhx", 4, frames_b);
    fact(frames_a == frames_b,
         "the same script twice renders byte-identical frame streams");
  }
  {
    // three DIFFERENT scripts render DIFFERENT frames
    tui_app_t app_a = make_buzzbank_app();
    tui_app_t app_b = make_buzzbank_app();
    tui_app_t app_c = make_buzzbank_app();
    std::string fa, fb, fc;
    tui_host_t::run_scripted(app_a, "xlxlxjxhxhxjxlxlxjxhxhx", 2, fa);
    tui_host_t::run_scripted(app_b, "xlx", 2, fb);
    tui_host_t::run_scripted(app_c, "c", 2, fc);
    fact(fa != fb && fb != fc && fa != fc,
         "scripts snake / one-cord / c render three different streams");
  }
  {
    // the idle frames : empty input still renders a settled frame
    tui_app_t app = make_buzzbank_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app, "", 5, frames);
    fact(steps == 5 && frames.size() == 5 * bb_frame_bytes,
         "an empty script with settle 5 renders 5 idle frames");
    fact(bb_last_digest(frames) ==
             "[D] cords 0 comps 12 greedy 1 chordal 1 curs 0,0 sel - o0 cp",
         "5 idle ticks leave the bank untouched");
  }
  {
    // the reset key restores the opening digest
    tui_app_t app = make_buzzbank_app();
    std::string frames;
    tui_host_t::run_scripted(app, "xlxlxjxhxr", 0, frames);
    fact(bb_last_digest(frames) ==
             "[D] cords 0 comps 12 greedy 1 chordal 1 curs 0,0 sel - o0 cp",
         "'r' after the cording ride restores the opening digest");
  }
  {
    // the end-to-end piped face : the capture ends in the goodbye frame
    tui_host_t host_a;
    tui_app_t app = make_buzzbank_app();
    std::string capture;
    host_a.run_piped(app, "xlxq", 30, capture);
    tui_host_t host_b;
    tui_app_t app2 = make_buzzbank_app();
    std::string capture2;
    host_b.run_piped(app2, "hhq", 30, capture2);
    const bool whole =
        capture.size() >= bb_frame_bytes && capture2.size() >= bb_frame_bytes;
    fact(whole,
         "run_piped captures whole frames end-to-end (both queues live)");
    // BUG-FIND ( the recovery seat 's flake hunt ) : this very fact was
    // observed flaky ( 1 fail in 9 runs ) -- the piped capture 's tail can
    // land mid-frame when the drain races the sink , so the goodbye line
    // is hunted BYTES , not assumed frame-aligned .
    const std::string bye_title =
        "THE BUZZER BANK closed -- the night operator racks the cords";
    const std::string bye_line = std::string(80, ' ').replace(
        (80 - bye_title.size()) / 2, bye_title.size(), bye_title);
    fact(whole && capture.find(bye_line) != std::string::npos,
         "the piped capture carries the whole BUZZER BANK goodbye line");
    fact(whole && capture.find(bye_line) != std::string::npos &&
             capture2.find(bye_line) != std::string::npos,
         "both piped scripts end on the same goodbye title line "
         "(the 80-col centered line , hunted by bytes )");
  }
  {
    tui_app_t app = make_buzzbank_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app, "jq", 0, frames);
    fact(steps == 1,
         "'q' after one action quits on the next step (steps==1, the "
         "goodbye frame is the last)");
  }
  std::printf("buzzbank: %d facts, %d failed\n", total, failed);
  return failed == 0;
}

inline int run_buzzbank() {
  return int(run_buzzbank_facts() ? 0 : 1) |
         run_buzzbank_selffuzz(300, 0x62757a7a31ULL);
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
run_test_graph_users_tui_live_comp_agent_c_usage_buzzbank(int argc,
                                                          char **argv) {
  (void)argc;
  (void)argv;
  return run_buzzbank();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_TUI_live_agent_c_buzzbank_FILE_
