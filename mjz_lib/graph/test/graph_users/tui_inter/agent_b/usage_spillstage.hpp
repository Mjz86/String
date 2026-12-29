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
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_b_spillstage_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_b_spillstage_FILE_
#include "../../../../../byte_str/formatting/format.hpp"
#include "../../../../color.hpp"
#include "../../../tui_host.hpp"

// LIVE COMPILER REPL project 3 -- SPILLSTAGE ( agent_b , the color.hpp
// face -- regalloc retired , the coloring family ) : the spill-cost
// coloring theater . typing "a=2..7" seats a virtual register on the
// live timeline ; EVERY commit re-runs the whole family stack live :
// lib interference ( build_interference_undirected_graph , the overlap
// predicate ) , lib greedy coloring in the spill-cost order
// ( color_graph_greedy_by_order -- the costly vregs pick their register
// first ) and the lib interval scan
// ( assign_locations_linear_scan over color_timeline ) -- the gantt-ish
// stage shows who holds a register , who spills , refreshed per
// keystroke . the app state rides the std::function 's captures
// ( cause : the typed keys ; effect : the frame ) .
namespace mjz::graph_ns::test_ns {
namespace spillstage_detail {

using namespace mjz;
using namespace mjz::graph_ns;

inline constexpr uintlen_t spillstage_frame_bytes = uintlen_t(7 + 24 * 81);
inline constexpr uintlen_t spillstage_max_vars = 26;
inline constexpr uintlen_t spillstage_max_point = 40;
inline constexpr uintlen_t spillstage_buf_max = 16;
inline constexpr uintlen_t spillstage_hist_max = 64;
inline constexpr uintlen_t spillstage_max_budget = 8;
inline constexpr uintlen_t spillstage_max_cost = 9;

inline void spillstage_pad(const std::string &line, std::string &out) noexcept {
  const std::string fixed = line.substr(0, 80);
  out += fixed;
  if (fixed.size() < 80)
    out.append(80 - fixed.size(), ' ');
  out += '\n';
}

template <class StrT>
inline std::string spillstage_std_str(const StrT &s) noexcept {
  return std::string(s.data(), s.data() + s.length());
}

// the bench : one committed line "x=B..E" seats ( or moves ) the vreg
// x on the half-open timeline [B,E) . both the app and the fuzz model
// parse with the SAME rules ( the model reimplements them over its
// own structures ) .
struct spillstage_state_t {
  std::string names{};             // vreg letters , first-appearance order
  std::vector<uintlen_t> beg{};    // per vreg : timeline begin
  std::vector<uintlen_t> span{};   // per vreg : live span ( >= 1 )
  std::vector<uintlen_t> cost{};   // per vreg : spill cost 1..9
  std::vector<std::string> hist{}; // committed lines
  std::string buffer{};
  std::string msg{"type a live range , ENTER recolors the stage"};
  uintlen_t budget{3}; // the register palette 1..8
  uintlen_t cursor{};  // the vreg the cost key ' * ' aims at
  bool overlay{};      // '#' : neighbor rows vs the cost-order row
  bool quit{};
  uintlen_t tick{};

  uintlen_t var_of(char c) noexcept {
    for (uintlen_t i = 0; i < names.size(); ++i)
      if (names[i] == c)
        return i;
    names.push_back(c);
    beg.push_back(0);
    span.push_back(1);
    cost.push_back(1);
    return uintlen_t(names.size() - 1);
  }
  bool has_var(char c) const noexcept {
    return names.find(c) != std::string::npos;
  }
  void clamp_cursor() noexcept {
    if (names.size())
      cursor = cursor % uintlen_t(names.size());
    else
      cursor = 0;
  }
  void load_fresh() noexcept {
    names.clear();
    beg.clear();
    span.clear();
    cost.clear();
    hist.clear();
    buffer.clear();
    msg = "type a live range , ENTER recolors the stage";
    budget = 3;
    cursor = 0;
    overlay = false;
    quit = false;
  }
  bool commit(const std::string &line) noexcept {
    const uintlen_t eq = uintlen_t(line.find('='));
    if (eq == uintlen_t(std::string::npos)) {
      msg = "a range line needs '=' ( like a=2..7 )";
      return false;
    }
    uintlen_t lhs = 0;
    while (lhs < eq && line[lhs] == ' ')
      ++lhs;
    if (lhs + 1 != eq || line[lhs] < 'a' || line[lhs] > 'z') {
      msg = "the left of '=' must be one letter a..z";
      return false;
    }
    const uintlen_t dots = uintlen_t(line.find("..", eq + 1));
    if (dots == uintlen_t(std::string::npos) || dots == eq + 1) {
      msg = "a range needs digits..digits ( like a=2..7 )";
      return false;
    }
    uintlen_t b = 0;
    for (uintlen_t i = eq + 1; i < dots; ++i) {
      if (line[i] < '0' || line[i] > '9') {
        msg = "the right of '=' needs digits..digits";
        return false;
      }
      b = b * 10u + uintlen_t(line[i] - '0');
      if (b > 999u) {
        msg = "the begin is absurd -- keep it under 40";
        return false;
      }
    }
    if (dots + 2 >= line.size()) {
      msg = "a range needs digits..digits ( like a=2..7 )";
      return false;
    }
    uintlen_t e = 0;
    for (uintlen_t i = dots + 2; i < line.size(); ++i) {
      if (line[i] < '0' || line[i] > '9') {
        msg = "the right of '=' needs digits..digits";
        return false;
      }
      e = e * 10u + uintlen_t(line[i] - '0');
      if (e > 999u) {
        msg = "the end is absurd -- keep it at most 40";
        return false;
      }
    }
    if (b >= e) {
      msg = "the range must be non-empty -- end after begin";
      return false;
    }
    if (e > spillstage_max_point) {
      msg = "the timeline is 40 wide -- end at most 40";
      return false;
    }
    if (!has_var(line[lhs]) && names.size() >= spillstage_max_vars) {
      msg = "the vreg bench is full -- 26 letters";
      return false;
    }
    const uintlen_t v = var_of(line[lhs]);
    beg[v] = b;
    span[v] = e - b;
    clamp_cursor();
    msg = "ok -- '";
    msg += line[lhs];
    msg += "' lives ";
    msg += std::to_string(unsigned(b));
    msg += "..";
    msg += std::to_string(unsigned(e));
    return true;
  }
};

// the live recompute : the lib family stack over the CURRENT bench .
struct spillstage_view_t {
  std::vector<uintlen_t> order{};    // spill-cost order ( var ids )
  std::vector<uintlen_t> greedy{};   // per var : greedy color
  uintlen_t colors{};                // greedy color count
  uintlen_t pairs{};                 // unordered interference pairs
  uintlen_t spills{};                // greedy colors >= the budget
  std::vector<uintlen_t> scan_loc{}; // per var : the scan location
  std::vector<char> scan_reg{};      // per var : register or slot
  uintlen_t scan_spills{};           // count of scan slot holders
  uintlen_t used{};                  // lib scan : registers used
  uintlen_t slots{};                 // lib scan : slots opened
  uintlen_t pressure{};              // used + slots ( the timeline width )
  std::vector<uintlen_t> degree{};   // per var : interference degree
  std::vector<std::vector<uintlen_t>> nbrs{}; // per var : neighbor ids
};

inline void spillstage_recompute(const spillstage_state_t &st,
                                 spillstage_view_t &v) noexcept {
  v = spillstage_view_t{};
  const uintlen_t n = uintlen_t(st.names.size());
  if (!n)
    return;
  v.order.resize(n);
  for (uintlen_t i = 0; i < n; ++i)
    v.order[i] = i;
  std::sort(v.order.begin(), v.order.end(),
            [&st](uintlen_t a, uintlen_t b) noexcept {
              if (st.cost[a] != st.cost[b])
                return st.cost[a] > st.cost[b];
              return a < b;
            });
  const auto interference = build_interference_undirected_graph(
      n, [&st](uintlen_t a, uintlen_t b) noexcept {
        return basic_index_range_t<>{.i = st.beg[a], .n = st.span[a]}.overlaps(
            basic_index_range_t<>{.i = st.beg[b], .n = st.span[b]});
      });
  v.pairs = interference.edge_count() / 2;
  v.nbrs.assign(n, {});
  v.degree.assign(n, 0);
  auto rows = interference.range();
  for (uintlen_t i = 0; i < n; ++i) {
    for (uintlen_t j : rows[i]) {
      v.nbrs[i].push_back(j);
      ++v.degree[i];
    }
    std::sort(v.nbrs[i].begin(), v.nbrs[i].end());
  }
  const auto colored = color_graph_greedy_by_order(interference, v.order);
  v.greedy = colored.first;
  v.colors = colored.second;
  v.spills = 0;
  for (uintlen_t i = 0; i < n; ++i)
    if (v.greedy[i] >= st.budget)
      ++v.spills;
  // the lib interval scan over the SAME bench ( sources = var ids )
  std::vector<std::array<uintlen_t, 3>> live(n);
  for (uintlen_t i = 0; i < n; ++i) {
    live[i][0] = i;
    live[i][1] = st.beg[i];
    live[i][2] = st.span[i];
  }
  v.scan_loc.assign(n, uintlen_t(-1));
  v.scan_reg.assign(n, 0);
  v.scan_spills = 0;
  const auto scanned =
      assign_locations_linear_scan(live, st.budget,
                                   [&v](uintlen_t, uintlen_t, uintlen_t source,
                                        bool is_reg, uintlen_t loc) noexcept {
                                     if (source < v.scan_loc.size()) {
                                       v.scan_loc[source] = loc;
                                       v.scan_reg[source] = is_reg ? 1 : 0;
                                     }
                                   });
  v.used = scanned.first;
  v.slots = scanned.second;
  v.pressure = v.used + v.slots;
  for (uintlen_t i = 0; i < n; ++i)
    if (!v.scan_reg[i])
      ++v.scan_spills;
}

inline std::string spillstage_digest(const spillstage_state_t &st,
                                     const spillstage_view_t &v) noexcept {
  uintlen_t cost_sum = 0;
  for (uintlen_t i = 0; i < st.cost.size(); ++i)
    cost_sum += st.cost[i];
  std::string out = "[D] v";
  out += std::to_string(unsigned(st.names.size()));
  out += " e";
  out += std::to_string(unsigned(v.pairs));
  out += " g";
  out += std::to_string(unsigned(v.colors));
  out += " s";
  out += std::to_string(unsigned(v.spills));
  out += " l";
  out += std::to_string(unsigned(v.scan_spills));
  out += " k";
  out += std::to_string(unsigned(st.budget));
  out += " p";
  out += std::to_string(unsigned(v.pressure));
  out += " u";
  out += std::to_string(unsigned(v.used));
  out += " c";
  out += std::to_string(unsigned(cost_sum));
  out += " i";
  out += std::to_string(unsigned(st.cursor));
  out += " o";
  out += std::to_string(unsigned(st.overlay ? 1u : 0u));
  out += " h";
  out += std::to_string(unsigned(st.hist.size()));
  out += " b";
  out += std::to_string(unsigned(st.buffer.size()));
  return out;
}

inline void spillstage_apply_key(spillstage_state_t &st, char key) noexcept {
  if (st.quit)
    return;
  if (key == 'q') {
    if (st.buffer.empty()) {
      st.quit = true;
      return;
    }
    st.buffer.push_back('q');
    st.msg = "'q' typed -- it quits only on an empty line";
    return;
  }
  if (key == '\n') {
    if (st.buffer.empty()) {
      st.msg = "empty line -- nothing to recolor";
      return;
    }
    if (st.hist.size() >= spillstage_hist_max) {
      st.msg = "history full -- 64 lines";
      st.buffer.clear();
      return;
    }
    if (st.commit(st.buffer))
      st.hist.push_back(st.buffer);
    st.buffer.clear();
    return;
  }
  if (key == 0x7f || key == 0x08) {
    if (!st.buffer.empty()) {
      st.buffer.pop_back();
      st.msg = "rub out";
    }
    return;
  }
  if (key == '!') {
    const uintlen_t tick_keep = st.tick;
    st.load_fresh();
    st.tick = tick_keep;
    st.msg = "the stage resets -- an empty bench";
    return;
  }
  if (key == '@') {
    if (st.hist.empty()) {
      st.msg = "nothing to undo";
      return;
    }
    const std::vector<std::string> keep = st.hist;
    const uintlen_t tick_keep = st.tick;
    const bool overlay_keep = st.overlay;
    st.load_fresh();
    st.tick = tick_keep;
    st.overlay = overlay_keep;
    for (uintlen_t i = 0; i + 1 < keep.size(); ++i)
      if (st.commit(keep[i]))
        st.hist.push_back(keep[i]);
    st.clamp_cursor();
    st.msg = "undo -- the last range vanishes , the stage recolors";
    return;
  }
  if (key == '#') {
    st.overlay = !st.overlay;
    st.msg = st.overlay ? "overlay : the spill-cost order"
                        : "overlay : the interference rows";
    return;
  }
  if (key == '+') {
    if (st.budget >= spillstage_max_budget) {
      st.msg = "budget ceiling -- 8 registers";
      return;
    }
    ++st.budget;
    st.msg = "register budget " + std::to_string(unsigned(st.budget));
    return;
  }
  if (key == '-') {
    if (st.budget <= 1) {
      st.msg = "budget floor -- 1 register";
      return;
    }
    --st.budget;
    st.msg = "register budget " + std::to_string(unsigned(st.budget));
    return;
  }
  if (key == '<' || key == '>') {
    if (st.names.empty()) {
      st.msg = "the bench is empty -- type a=0..9 first";
      return;
    }
    const uintlen_t n = uintlen_t(st.names.size());
    st.cursor = (st.cursor + (key == '>' ? 1u : n - 1u)) % n;
    st.msg = "cursor on '";
    st.msg += st.names[st.cursor];
    st.msg += "'";
    return;
  }
  if (key == '*') {
    if (st.names.empty()) {
      st.msg = "the bench is empty -- type a=0..9 first";
      return;
    }
    if (st.cost[st.cursor] >= spillstage_max_cost) {
      st.msg = "spill-cost ceiling -- 9";
      return;
    }
    ++st.cost[st.cursor];
    st.msg = "'";
    st.msg += st.names[st.cursor];
    st.msg += "' spill cost ";
    st.msg += std::to_string(unsigned(st.cost[st.cursor]));
    return;
  }
  if (key >= 0x20 && key < 0x7f) {
    if (st.buffer.size() >= spillstage_buf_max) {
      st.msg = "line cap -- 16 chars";
      return;
    }
    st.buffer.push_back(key);
    st.msg = "typing ...";
    return;
  }
}

inline void spillstage_render(const spillstage_state_t &st,
                              std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const char pulse[4] = {'|', '/', '-', '\\'};
  std::string title = "SPILLSTAGE -- the live spill-cost colorer ";
  title += pulse[st.tick % 4];
  spillstage_pad(std::string(80, ' ').replace((80 - title.size()) / 2,
                                              title.size(), title),
                 out);
  spillstage_pad(" a=2..7 ENTER | +/-=budget <> =cursor *=cost #=rows "
                 "@=undo !=reset q=quit",
                 out);
  spillstage_view_t v;
  spillstage_recompute(st, v);
  std::string hud = spillstage_std_str(mjz::bstr_ns::format_ns::format(
      mjz::bstr_ns::format_ns::fmt_litteral_ns::operator_fmt<
          version_t{}, " vregs {}/26 pairs {} colors {} spills {} budget {} "
                       "pressure {}">(),
      unsigned(st.names.size()), unsigned(v.pairs), unsigned(v.colors),
      unsigned(v.spills), unsigned(st.budget), unsigned(v.pressure)));
  spillstage_pad(" " + hud, out);
  spillstage_pad(" >> " + st.buffer + "_", out);
  spillstage_pad(" " + st.msg, out);
  // the bench : the last 12 seated vregs
  const uintlen_t n = uintlen_t(st.names.size());
  const uintlen_t first = n > 12 ? n - 12 : 0;
  if (!n)
    spillstage_pad(" ( the bench is empty -- type a=0..9 )", out);
  const uintlen_t blank_from =
      n == 0 ? uintlen_t(1) : (n > 12 ? uintlen_t(12) : n);
  for (uintlen_t i = first; i < n; ++i) {
    std::string line = " ";
    line += (st.cursor == i) ? '>' : ' ';
    line += st.names[i];
    line += "  ";
    line += std::to_string(unsigned(st.beg[i]));
    line += "..";
    line += std::to_string(unsigned(st.beg[i] + st.span[i]));
    while (line.size() < 16)
      line += ' ';
    line += " c";
    line += std::to_string(unsigned(st.cost[i]));
    if (v.greedy[i] < st.budget) {
      line += " g:r";
      line += std::to_string(unsigned(v.greedy[i]));
    } else {
      line += " g:SPILL";
    }
    if (v.scan_reg[i]) {
      line += " s:r";
      line += std::to_string(unsigned(v.scan_loc[i]));
    } else if (v.scan_loc[i] != uintlen_t(-1)) {
      line += " s:slot";
      line += std::to_string(unsigned(v.scan_loc[i]));
    } else {
      line += " s:-";
    }
    line += " d";
    line += std::to_string(unsigned(v.degree[i]));
    spillstage_pad(line, out);
  }
  for (uintlen_t i = blank_from; i < 12; ++i)
    spillstage_pad("", out);
  // the overlay row : the interference neighbors or the cost order
  std::string ov;
  if (st.overlay) {
    ov = " costs:";
    for (uintlen_t idx = 0; idx < v.order.size() && ov.size() < 70; ++idx) {
      ov += " ";
      ov += st.names[v.order[idx]];
      ov += "*";
      ov += std::to_string(unsigned(st.cost[v.order[idx]]));
    }
  } else {
    ov = " nbrs:";
    for (uintlen_t i = 0; i < n && ov.size() < 70; ++i) {
      ov += " ";
      ov += st.names[i];
      ov += ':';
      if (v.nbrs[i].empty())
        ov += '-';
      for (uintlen_t j : v.nbrs[i])
        ov += st.names[j];
    }
  }
  spillstage_pad(ov, out);
  // the scan row : the interval assignment per vreg
  std::string sc = " scan:";
  for (uintlen_t i = 0; i < n && sc.size() < 74; ++i) {
    sc += " ";
    sc += st.names[i];
    sc += '=';
    if (v.scan_reg[i]) {
      sc += 'r';
      sc += std::to_string(unsigned(v.scan_loc[i]));
    } else {
      sc += 's';
      sc += std::to_string(unsigned(v.scan_loc[i]));
    }
  }
  spillstage_pad(sc, out);
  // the spill row
  std::string sp = " spills:";
  uintlen_t count = 0;
  for (uintlen_t i = 0; i < n; ++i)
    if (v.greedy[i] >= st.budget) {
      sp += " ";
      sp += st.names[i];
      ++count;
    }
  if (!count)
    sp += " none -- the palette holds";
  spillstage_pad(sp, out);
  spillstage_pad(" " + spillstage_digest(st, v), out);
  spillstage_pad(" ranges are half-open [begin,end) -- touching vregs "
                 "share a register",
                 out);
  spillstage_pad("", out);
  spillstage_pad("", out);
  while (out.size() < spillstage_frame_bytes)
    spillstage_pad("", out);
  out.resize(spillstage_frame_bytes);
}

} // namespace spillstage_detail

// the app face : the closure 's captures ARE the state .
inline tui_app_t make_spillstage_app() noexcept {
  spillstage_detail::spillstage_state_t st{};
  st.load_fresh();
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      spillstage_detail::spillstage_apply_key(st, key);
    ++st.tick;
    spillstage_detail::spillstage_render(st, io);
    if (st.quit) {
      const std::string bye_title = "SPILLSTAGE closed -- the colors hold";
      const std::string bye_line = std::string(80, ' ').replace(
          (80 - bye_title.size()) / 2, bye_title.size(), bye_title);
      io.replace(uintlen_t(7), 80, bye_line);
      return false;
    }
    return true;
  };
  return app;
}

namespace spillstage_detail {

inline bool spillstage_audit_frames(const std::string &frames,
                                    uintlen_t expect_count, const char *&why) {
  why = "";
  if (frames.size() % spillstage_frame_bytes != 0) {
    why = "frame stream is not a whole number of 1951-byte frames";
    return false;
  }
  const uintlen_t count = frames.size() / spillstage_frame_bytes;
  if (count != expect_count) {
    why = "frame count mismatch";
    return false;
  }
  for (uintlen_t frame = 0; frame < count; ++frame) {
    const std::string one = frames.substr(
        uintlen_t(frame) * spillstage_frame_bytes, spillstage_frame_bytes);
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

inline std::string spillstage_last_digest(const std::string &frames) {
  if (frames.size() < spillstage_frame_bytes)
    return "";
  const std::string last = frames.substr(frames.size() - spillstage_frame_bytes,
                                         spillstage_frame_bytes);
  const uintlen_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  const uintlen_t end = last.find('\n', hit);
  std::string out = last.substr(hit, end - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}

inline uint64_t spillstage_next(uint64_t &state) noexcept {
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
// the independent replay model ( the fuzz oracle ) : hand-rolled
// overlap ( half-open , no lib types ) , its own first-fit greedy in
// the same cost order , its own event-sweep interval scan ( the same
// documented semantics as color_timeline : ends before begins at a
// tie , LIFO free list ) -- zero shared code with the app 's
// transition path , the same rules .
struct spillstage_model_t {
  std::string names{};
  std::vector<uintlen_t> beg{};
  std::vector<uintlen_t> span{};
  std::vector<uintlen_t> cost{};
  std::vector<std::string> hist{};
  std::string buffer{};
  uintlen_t budget{3};
  uintlen_t cursor{};
  bool overlay{};

  void load_fresh() {
    names.clear();
    beg.clear();
    span.clear();
    cost.clear();
    hist.clear();
    buffer.clear();
    budget = 3;
    cursor = 0;
    overlay = false;
  }
  uintlen_t var_of(char c) {
    for (uintlen_t i = 0; i < names.size(); ++i)
      if (names[i] == c)
        return i;
    names.push_back(c);
    beg.push_back(0);
    span.push_back(1);
    cost.push_back(1);
    return uintlen_t(names.size() - 1);
  }
  bool has_var(char c) const { return names.find(c) != std::string::npos; }
  void clamp_cursor() {
    if (names.size())
      cursor = cursor % uintlen_t(names.size());
    else
      cursor = 0;
  }
  static bool digits_only(const std::string &s, uintlen_t lo, uintlen_t hi) {
    if (lo >= hi)
      return false;
    for (uintlen_t i = lo; i < hi; ++i)
      if (s[i] < '0' || s[i] > '9')
        return false;
    return true;
  }
  bool commit(const std::string &line) {
    const uintlen_t eq = uintlen_t(line.find('='));
    if (eq == uintlen_t(std::string::npos) || eq == 0)
      return false;
    uintlen_t lhs = 0;
    while (lhs < eq && line[lhs] == ' ')
      ++lhs;
    if (lhs + 1 != eq || line[lhs] < 'a' || line[lhs] > 'z')
      return false;
    const uintlen_t dots = uintlen_t(line.find("..", eq + 1));
    if (dots == uintlen_t(std::string::npos) || dots == eq + 1 ||
        dots + 2 >= line.size())
      return false;
    if (!digits_only(line, eq + 1, dots) ||
        !digits_only(line, dots + 2, uintlen_t(line.size())))
      return false;
    uintlen_t b = 0;
    for (uintlen_t i = eq + 1; i < dots; ++i)
      b = b * 10u + uintlen_t(line[i] - '0');
    uintlen_t e = 0;
    for (uintlen_t i = dots + 2; i < line.size(); ++i)
      e = e * 10u + uintlen_t(line[i] - '0');
    if (b >= e || b > 999u || e > 999u || e > spillstage_max_point)
      return false;
    if (!has_var(line[lhs]) && names.size() >= spillstage_max_vars)
      return false;
    const uintlen_t var = var_of(line[lhs]);
    beg[var] = b;
    span[var] = e - b;
    clamp_cursor();
    return true;
  }
  void key(char k) {
    if (k == 'q') {
      if (!buffer.empty())
        buffer.push_back('q');
      return;
    }
    if (k == '\n') {
      if (buffer.empty())
        return;
      if (hist.size() < spillstage_hist_max && commit(buffer))
        hist.push_back(buffer);
      buffer.clear();
      return;
    }
    if (k == 0x7f || k == 0x08) {
      if (!buffer.empty())
        buffer.pop_back();
      return;
    }
    if (k == '!') {
      load_fresh();
      return;
    }
    if (k == '@') {
      if (hist.empty())
        return;
      const bool keep_overlay = overlay;
      const std::vector<std::string> keep = hist;
      load_fresh();
      overlay = keep_overlay;
      for (uintlen_t i = 0; i + 1 < keep.size(); ++i)
        if (commit(keep[i]))
          hist.push_back(keep[i]);
      clamp_cursor();
      return;
    }
    if (k == '#') {
      overlay = !overlay;
      return;
    }
    if (k == '+') {
      if (budget < spillstage_max_budget)
        ++budget;
      return;
    }
    if (k == '-') {
      if (budget > 1)
        --budget;
      return;
    }
    if (k == '<' || k == '>') {
      if (names.empty())
        return;
      const uintlen_t n = uintlen_t(names.size());
      cursor = (cursor + (k == '>' ? 1u : n - 1u)) % n;
      return;
    }
    if (k == '*') {
      if (names.empty() || cost[cursor] >= spillstage_max_cost)
        return;
      ++cost[cursor];
      return;
    }
    if (k >= 0x20 && k < 0x7f && buffer.size() < spillstage_buf_max)
      buffer.push_back(k);
  }
  bool overlaps(uintlen_t a, uintlen_t b) const {
    return beg[a] < beg[b] + span[b] && beg[b] < beg[a] + span[a];
  }
  // its own neighbor rows ( ascending , both directions )
  std::vector<std::vector<uintlen_t>> neighbors() const {
    const uintlen_t n = uintlen_t(names.size());
    std::vector<std::vector<uintlen_t>> rows(n);
    for (uintlen_t i = 0; i < n; ++i)
      for (uintlen_t j = 0; j < n; ++j)
        if (i != j && overlaps(i, j))
          rows[i].push_back(j);
    return rows;
  }
  // its own first-fit greedy in the spill-cost order
  std::vector<uintlen_t> greedy(uintlen_t &color_count) const {
    const uintlen_t n = uintlen_t(names.size());
    std::vector<uintlen_t> order(n);
    for (uintlen_t i = 0; i < n; ++i)
      order[i] = i;
    std::sort(order.begin(), order.end(), [this](uintlen_t a, uintlen_t b) {
      if (cost[a] != cost[b])
        return cost[a] > cost[b];
      return a < b;
    });
    const auto rows = neighbors();
    std::vector<uintlen_t> col(n, uintlen_t(-1));
    color_count = 0;
    for (uintlen_t i : order) {
      std::vector<char> taken(color_count + 1, 0);
      for (uintlen_t j : rows[i])
        if (col[j] != uintlen_t(-1) && col[j] < taken.size())
          taken[col[j]] = 1;
      uintlen_t pick = color_count;
      for (uintlen_t c = 0; c < color_count; ++c)
        if (!taken[c]) {
          pick = c;
          break;
        }
      col[i] = pick;
      if (pick >= color_count)
        color_count = pick + 1;
    }
    return col;
  }
  // its own interval sweep : ends before begins at a tie , LIFO free
  // list -- the same semantics color_timeline documents .
  std::vector<uintlen_t> scan(uintlen_t &used, uintlen_t &slots,
                              std::vector<char> &is_reg) const {
    const uintlen_t n = uintlen_t(names.size());
    std::vector<uintlen_t> col(n, uintlen_t(-1));
    used = 0;
    slots = 0;
    is_reg.assign(n, 0);
    if (!n)
      return col;
    std::vector<std::pair<uintlen_t, uintlen_t>> evs;
    for (uintlen_t i = 0; i < n; ++i) {
      if (!span[i])
        continue;
      evs.push_back({beg[i] * 2u + 1u, (i << 1) | 1u});
      evs.push_back({(beg[i] + span[i]) * 2u, i << 1});
    }
    std::sort(evs.begin(), evs.end());
    std::vector<uintlen_t> free_list;
    uintlen_t color_count = 0;
    for (const auto &ev : evs) {
      const uintlen_t index = ev.second >> 1;
      const bool is_end = (ev.second & 1u) == 0u;
      if (is_end) {
        free_list.push_back(col[index]);
        continue;
      }
      if (free_list.empty()) {
        free_list.push_back(color_count);
        ++color_count;
      }
      col[index] = free_list.back();
      free_list.pop_back();
    }
    used = color_count < budget ? color_count : budget;
    slots = color_count - used;
    for (uintlen_t i = 0; i < n; ++i) {
      if (col[i] == uintlen_t(-1))
        continue;
      if (col[i] < budget) {
        is_reg[i] = 1;
      } else {
        col[i] = col[i] - budget;
      }
    }
    return col;
  }
  std::string digest() const {
    const uintlen_t n = uintlen_t(names.size());
    uintlen_t color_count = 0;
    const std::vector<uintlen_t> col = greedy(color_count);
    uintlen_t used = 0;
    uintlen_t slots = 0;
    std::vector<char> is_reg;
    const std::vector<uintlen_t> loc = scan(used, slots, is_reg);
    uintlen_t pairs = 0;
    uintlen_t spills = 0;
    uintlen_t scan_spills = 0;
    uintlen_t cost_sum = 0;
    for (uintlen_t i = 0; i < n; ++i) {
      cost_sum += cost[i];
      if (col[i] != uintlen_t(-1) && col[i] >= budget)
        ++spills;
      if (!is_reg[i])
        ++scan_spills;
      for (uintlen_t j = i + 1; j < n; ++j)
        if (overlaps(i, j))
          ++pairs;
    }
    std::string out = "[D] v";
    out += std::to_string(unsigned(n));
    out += " e";
    out += std::to_string(unsigned(pairs));
    out += " g";
    out += std::to_string(unsigned(color_count));
    out += " s";
    out += std::to_string(unsigned(spills));
    out += " l";
    out += std::to_string(unsigned(scan_spills));
    out += " k";
    out += std::to_string(unsigned(budget));
    out += " p";
    out += std::to_string(unsigned(used + slots));
    out += " u";
    out += std::to_string(unsigned(used));
    out += " c";
    out += std::to_string(unsigned(cost_sum));
    out += " i";
    out += std::to_string(unsigned(cursor));
    out += " o";
    out += std::to_string(unsigned(overlay ? 1u : 0u));
    out += " h";
    out += std::to_string(unsigned(hist.size()));
    out += " b";
    out += std::to_string(unsigned(buffer.size()));
    return out;
  }
};

} // namespace spillstage_detail

// >= 1000 deterministic seeded checks : the lib family stack vs the
// replay oracle ( interference rows , greedy colors , scan assignment ,
// legality ) on random benches , plus random key scripts replayed
// app-vs-model .
inline int run_spillstage_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  using namespace spillstage_detail;
  uint64_t state = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks = 0;
  uintlen_t fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 1000;
  // arm A : random benches -- the lib stack vs the oracle
  for (uintlen_t round = 0; round < rounds; ++round) {
    spillstage_state_t st;
    st.load_fresh();
    const uintlen_t want = uintlen_t(1 + spillstage_next(state) % 10u);
    for (uintlen_t k = 0; k < want; ++k) {
      const char c = char('a' + int(spillstage_next(state) % 26u));
      if (st.has_var(c))
        continue;
      const uintlen_t b = uintlen_t(spillstage_next(state) % 30u);
      const uintlen_t span = uintlen_t(1 + spillstage_next(state) % 9u);
      std::string line(1, c);
      line += '=';
      line += std::to_string(unsigned(b));
      line += "..";
      line += std::to_string(unsigned(b + span));
      st.commit(line);
    }
    if (st.names.empty())
      continue;
    const uintlen_t n = uintlen_t(st.names.size());
    for (uintlen_t i = 0; i < n; ++i)
      st.cost[i] = uintlen_t(1 + spillstage_next(state) % 9u);
    st.budget = uintlen_t(1 + spillstage_next(state) % 8u);
    st.cursor = uintlen_t(spillstage_next(state) % 32u);
    st.clamp_cursor();
    st.overlay = (spillstage_next(state) % 2u) != 0u;
    spillstage_view_t v;
    spillstage_recompute(st, v);
    spillstage_model_t m;
    m.load_fresh();
    for (uintlen_t i = 0; i < n; ++i) {
      m.var_of(st.names[i]);
      m.beg[i] = st.beg[i];
      m.span[i] = st.span[i];
      m.cost[i] = st.cost[i];
    }
    m.budget = st.budget;
    m.cursor = st.cursor;
    m.overlay = st.overlay;
    ++checks;
    if (m.names != st.names)
      ++fails;
    // the interference rows : lib vs oracle
    const auto mrows = m.neighbors();
    for (uintlen_t i = 0; i < n; ++i) {
      ++checks;
      if (mrows[i] != v.nbrs[i])
        ++fails;
      ++checks;
      if (mrows[i].size() != uintlen_t(v.degree[i]))
        ++fails;
    }
    // the greedy coloring : colors , count , legality
    uintlen_t mcolor_count = 0;
    const std::vector<uintlen_t> mcol = m.greedy(mcolor_count);
    ++checks;
    if (mcolor_count != v.colors)
      ++fails;
    uintlen_t mspills = 0;
    for (uintlen_t i = 0; i < n; ++i) {
      ++checks;
      if (mcol[i] != v.greedy[i])
        ++fails;
      if (mcol[i] >= st.budget)
        ++mspills;
    }
    ++checks;
    if (mspills != v.spills)
      ++fails;
    for (uintlen_t i = 0; i < n; ++i) {
      ++checks;
      bool legal = v.greedy[i] < v.colors + 1u;
      for (uintlen_t j : v.nbrs[i])
        if (v.greedy[i] == v.greedy[j])
          legal = false;
      if (!legal)
        ++fails;
    }
    // the interval scan : lib vs oracle + legality
    uintlen_t mused = 0;
    uintlen_t mslots = 0;
    std::vector<char> mis_reg;
    const std::vector<uintlen_t> mloc = m.scan(mused, mslots, mis_reg);
    ++checks;
    if (mused != v.used || mslots != v.slots)
      ++fails;
    ++checks;
    if (mused + mslots != v.pressure)
      ++fails;
    uintlen_t mscan_spills = 0;
    for (uintlen_t i = 0; i < n; ++i) {
      ++checks;
      if (mis_reg[i] != (v.scan_reg[i] != 0))
        ++fails;
      ++checks;
      if (mloc[i] != v.scan_loc[i])
        ++fails;
      if (!mis_reg[i])
        ++mscan_spills;
    }
    ++checks;
    if (mscan_spills != v.scan_spills)
      ++fails;
    ++checks;
    bool scan_legal = true;
    for (uintlen_t i = 0; i < n; ++i)
      for (uintlen_t j = i + 1; j < n; ++j)
        if (m.overlaps(i, j) && mis_reg[i] == mis_reg[j] && mloc[i] == mloc[j])
          scan_legal = false;
    if (!scan_legal)
      ++fails;
    // the digest strings agree
    ++checks;
    if (m.digest() != spillstage_digest(st, v))
      ++fails;
  }
  // arm B : random key scripts through the real app vs the model
  const std::string key_bag = "ab=.1234567890\n<>+*#-@!zx";
  for (uintlen_t round = 0; round < rounds; ++round) {
    spillstage_model_t model;
    model.load_fresh();
    std::string script;
    const uintlen_t len = uintlen_t(6 + spillstage_next(state) % 26u);
    for (uintlen_t idx = 0; idx < len; ++idx)
      script += key_bag[uintlen_t(spillstage_next(state) % key_bag.size())];
    tui_app_t app = make_spillstage_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 3, frames);
    for (char k : script)
      model.key(k);
    ++checks;
    if (spillstage_last_digest(frames) != model.digest())
      ++fails;
    const char *why = "";
    ++checks;
    if (!spillstage_audit_frames(frames, uintlen_t(script.size() + 3), why))
      ++fails;
  }
  std::printf("spillstage self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(fails);
}

// 20+ hand-pinned deterministic facts : the family contracts , the
// line language , and the input-driven transitions ( scripts drive
// frames ) .
inline bool run_spillstage_facts() noexcept {
  using namespace spillstage_detail;
  int total = 0;
  int failed = 0;
  auto fact = [&](bool ok, const char *desc) {
    ++total;
    failed += !ok;
    std::printf("spillstage: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  };
  {
    // the family contracts on the hand shapes
    std::vector<std::array<uintlen_t, 3>> tri{{0, 0, 6}, {1, 2, 6}, {2, 4, 5}};
    const auto ig = build_interference_undirected_graph(
        uintlen_t(tri.size()), [&tri](uintlen_t a, uintlen_t b) noexcept {
          return basic_index_range_t<>{.i = tri[a][1], .n = tri[a][2]}.overlaps(
              basic_index_range_t<>{.i = tri[b][1], .n = tri[b][2]});
        });
    fact(ig.edge_count() == 6, "three mutually overlapping ranges : "
                               "6 arcs = 3 interference pairs");
    const auto [col, cnt] = color_graph_greedy(ig);
    fact(cnt == 3 && col[0] == 0 && col[1] == 1 && col[2] == 2,
         "greedy on the triangle : three distinct colors");
    std::vector<std::array<uintlen_t, 3>> touch{{0, 0, 5}, {1, 5, 3}};
    const auto tg = build_interference_undirected_graph(
        uintlen_t(touch.size()), [&touch](uintlen_t a, uintlen_t b) noexcept {
          return basic_index_range_t<>{.i = touch[a][1], .n = touch[a][2]}
              .overlaps(
                  basic_index_range_t<>{.i = touch[b][1], .n = touch[b][2]});
        });
    fact(tg.edge_count() == 0,
         "touching ranges [0,5) and [5,8) : half-open -- no interference");
    std::vector<std::array<uintlen_t, 3>> chain{
        {0, 0, 4}, {1, 3, 2}, {2, 4, 3}};
    const auto cg = build_interference_undirected_graph(
        uintlen_t(chain.size()), [&chain](uintlen_t a, uintlen_t b) noexcept {
          return basic_index_range_t<>{.i = chain[a][1], .n = chain[a][2]}
              .overlaps(
                  basic_index_range_t<>{.i = chain[b][1], .n = chain[b][2]});
        });
    const auto [c1, k1] = color_graph_greedy(cg);
    const std::vector<uintlen_t> reversed{uintlen_t(1), uintlen_t(0),
                                          uintlen_t(2)};
    const auto [c2, k2] = color_graph_greedy_by_order(cg, reversed);
    fact(k1 == 2 && c1[0] == 0 && c1[1] == 1 && c1[2] == 0,
         "the chain colored in id order : a=0 b=1 c=0");
    fact(k2 == 2 && c2[0] == 1 && c2[1] == 0 && c2[2] == 1,
         "the chain colored b-first : the middle seat flips the ends");
    std::vector<char> treg(2, 0);
    std::vector<uintlen_t> locs(2, uintlen_t(-1));
    const auto [u1, s1] =
        assign_locations_linear_scan(touch, uintlen_t(2),
                                     [&](uintlen_t, uintlen_t, uintlen_t src,
                                         bool is_reg, uintlen_t loc) noexcept {
                                       treg[src] = is_reg ? 1 : 0;
                                       locs[src] = loc;
                                     });
    fact(u1 == 1 && s1 == 0 && treg[0] == 1 && treg[1] == 1 && locs[0] == 0 &&
             locs[1] == 0,
         "the lib scan seats both touching ranges in register 0");
    const auto [u2, s2] =
        assign_locations_linear_scan(touch, uintlen_t(1),
                                     [&](uintlen_t, uintlen_t, uintlen_t src,
                                         bool is_reg, uintlen_t loc) noexcept {
                                       treg[src] = is_reg ? 1 : 0;
                                       locs[src] = loc;
                                     });
    fact(u2 == 1 && s2 == 0 && treg[0] == 1 && treg[1] == 1 && locs[0] == 0 &&
             locs[1] == 0,
         "the same pair under budget 1 : one color , still both registers");
    std::vector<std::array<uintlen_t, 3>> over{{0, 0, 4}, {1, 1, 4}};
    std::vector<char> kind(2, 0);
    std::vector<uintlen_t> at(2, uintlen_t(-1));
    const auto [u3, s3] =
        assign_locations_linear_scan(over, uintlen_t(1),
                                     [&](uintlen_t, uintlen_t, uintlen_t src,
                                         bool is_reg, uintlen_t loc) noexcept {
                                       kind[src] = is_reg ? 1 : 0;
                                       at[src] = loc;
                                     });
    fact(u3 == 1 && s3 == 1 && kind[0] == 1 && at[0] == 0 && kind[1] == 0 &&
             at[1] == 0,
         "two overlapping ranges under budget 1 : one register , one "
         "slot 0");
    std::vector<std::array<uintlen_t, 3>> same{{0, 0, 4}, {1, 0, 4}, {2, 0, 4}};
    std::vector<uintlen_t> at3(3, uintlen_t(-1));
    std::ignore =
        assign_locations_linear_scan(same, uintlen_t(3),
                                     [&](uintlen_t, uintlen_t, uintlen_t src,
                                         bool is_reg, uintlen_t loc) noexcept {
                                       std::ignore = is_reg;
                                       at3[src] = loc;
                                     });
    fact(at3[0] == 0 && at3[1] == 1 && at3[2] == 2,
         "three same-begin ranges : the sweep seats them in id order 0,1,2");
  }
  {
    tui_app_t app = make_spillstage_app();
    std::string frames;
    tui_host_t::run_scripted(app, "", 1, frames);
    fact(spillstage_last_digest(frames) ==
             "[D] v0 e0 g0 s0 l0 k3 p0 u0 c0 i0 o0 h0 b0",
         "the opening stage : an empty bench , budget 3");
  }
  {
    tui_app_t app = make_spillstage_app();
    std::string frames;
    tui_host_t::run_scripted(app, "a=0..5\n", 1, frames);
    fact(spillstage_last_digest(frames) ==
             "[D] v1 e0 g1 s0 l0 k3 p1 u1 c1 i0 o0 h1 b0",
         "'a=0..5' seats one vreg : one color , one register");
  }
  {
    tui_app_t app = make_spillstage_app();
    std::string frames;
    tui_host_t::run_scripted(app, "a=0..4", 1, frames);
    fact(spillstage_last_digest(frames) ==
             "[D] v0 e0 g0 s0 l0 k3 p0 u0 c0 i0 o0 h0 b6",
         "six keystrokes type 'a=0..4' -- the buffer holds them live");
  }
  {
    tui_app_t app = make_spillstage_app();
    std::string frames;
    tui_host_t::run_scripted(app, "a=0..4\nb=1..5\n", 1, frames);
    fact(spillstage_last_digest(frames) ==
             "[D] v2 e1 g2 s0 l0 k3 p2 u2 c2 i0 o0 h2 b0",
         "two overlapping vregs : one pair , two colors , pressure 2");
  }
  {
    // the budget keys bend the palette live
    tui_app_t app = make_spillstage_app();
    std::string frames;
    tui_host_t::run_scripted(app, "a=0..4\nb=1..5\n-", 1, frames);
    fact(spillstage_last_digest(frames) ==
             "[D] v2 e1 g2 s0 l0 k2 p2 u2 c2 i0 o0 h2 b0",
         "'-' narrows the palette to 2 : both vregs still hold registers");
    tui_app_t app2 = make_spillstage_app();
    std::string frames2;
    tui_host_t::run_scripted(app2, "a=0..4\nb=1..5\n--", 1, frames2);
    fact(spillstage_last_digest(frames2) ==
             "[D] v2 e1 g2 s1 l1 k1 p2 u1 c2 i0 o0 h2 b0",
         "the second '-' : budget 1 -- the second vreg spills");
  }
  {
    // the cost theater : the costly vreg picks its register first
    tui_app_t app = make_spillstage_app();
    std::string frames;
    tui_host_t::run_scripted(app, "a=0..4\nb=1..5\n-->*", 1, frames);
    fact(spillstage_last_digest(frames) ==
             "[D] v2 e1 g2 s1 l1 k1 p2 u1 c3 i1 o0 h2 b0",
         "'>' then '*' : b costs 2 , takes r0 -- the cheap a spills");
    const std::string frame = frames.substr(
        frames.size() - spillstage_frame_bytes, spillstage_frame_bytes);
    fact(frame.find("a  0..4") != std::string::npos &&
             frame.find("c1 g:SPILL") != std::string::npos,
         "the spilled a renders the SPILL tag on its stage row");
  }
  {
    tui_app_t app = make_spillstage_app();
    std::string frames;
    tui_host_t::run_scripted(app, "a=0..4\nb=1..5\n-->*#", 1, frames);
    fact(spillstage_last_digest(frames) ==
             "[D] v2 e1 g2 s1 l1 k1 p2 u1 c3 i1 o1 h2 b0",
         "'#' flips the overlay ( digest o1 )");
    const std::string frame = frames.substr(
        frames.size() - spillstage_frame_bytes, spillstage_frame_bytes);
    fact(frame.find(" costs: b*2 a*1") != std::string::npos,
         "the overlay row lists the spill-cost order");
  }
  {
    // the undo : '@' rebuilds from the prefix lines
    tui_app_t app_a = make_spillstage_app();
    std::string frames_a;
    tui_host_t::run_scripted(app_a, "a=0..4\n", 2, frames_a);
    tui_app_t app_b = make_spillstage_app();
    std::string frames_b;
    tui_host_t::run_scripted(app_b, "a=0..4\nb=1..5\n@", 2, frames_b);
    fact(spillstage_last_digest(frames_a) ==
                 "[D] v1 e0 g1 s0 l0 k3 p1 u1 c1 i0 o0 h1 b0" &&
             spillstage_last_digest(frames_b) ==
                 spillstage_last_digest(frames_a),
         "'@' after two lines answers the one-line digest");
    tui_app_t app_c = make_spillstage_app();
    std::string frames_c;
    tui_host_t::run_scripted(app_c, "a=0..4\nb=1..5\n-->*#@\n", 2, frames_c);
    fact(spillstage_last_digest(frames_c) ==
             "[D] v1 e0 g1 s0 l0 k3 p1 u1 c1 i0 o1 h1 b0",
         "'@' rebuilds the prefix -- the palette resets , the overlay stays");
  }
  {
    // the reset and the rubout
    tui_app_t app = make_spillstage_app();
    std::string frames;
    tui_host_t::run_scripted(app, "a=0..4\nb=1..5\n!", 2, frames);
    fact(spillstage_last_digest(frames) ==
             "[D] v0 e0 g0 s0 l0 k3 p0 u0 c0 i0 o0 h0 b0",
         "'!' resets the stage -- empty bench , default budget");
    tui_app_t app2 = make_spillstage_app();
    std::string frames2;
    tui_host_t::run_scripted(app2,
                             "a=9\x7f"
                             "0..5\n",
                             1, frames2);
    fact(spillstage_last_digest(frames2) ==
             "[D] v1 e0 g1 s0 l0 k3 p1 u1 c1 i0 o0 h1 b0",
         "a rubout turns 'a=9' into 'a=0..5' before the commit");
  }
  {
    // illegal lines flash and change nothing
    spillstage_state_t st;
    st.load_fresh();
    st.commit("a=5..5");
    fact(st.msg == "the range must be non-empty -- end after begin",
         "'a=5..5' flashes -- the range must be non-empty");
    spillstage_state_t st2;
    st2.load_fresh();
    st2.commit("a=1..41");
    fact(st2.msg == "the timeline is 40 wide -- end at most 40",
         "'a=1..41' flashes -- the timeline is 40 wide");
    spillstage_state_t st3;
    st3.load_fresh();
    st3.commit("ab=1..2");
    fact(st3.msg == "the left of '=' must be one letter a..z",
         "'ab=1..2' flashes -- one letter on the left");
    spillstage_state_t st4;
    st4.load_fresh();
    st4.commit("a=1..2x");
    fact(st4.msg == "the right of '=' needs digits..digits",
         "'a=1..2x' flashes -- the end must be digits");
    spillstage_state_t st5;
    st5.load_fresh();
    st5.commit("a=1");
    fact(st5.msg == "a range needs digits..digits ( like a=2..7 )",
         "'a=1' flashes -- no '..'");
    spillstage_state_t st6;
    st6.load_fresh();
    for (uintlen_t i = 0; i < 26; ++i) {
      std::string line(1, char('a' + int(i)));
      line += "=0..1";
      st6.commit(line);
    }
    fact(st6.names.size() == 26 && st6.beg.size() == 26 && st6.span[25] == 1,
         "all 26 letters seat on the bench -- the 26th ( z ) holds");
    st6.commit("z=2..3");
    fact(st6.msg == "ok -- 'z' lives 2..3" && st6.beg[25] == 2 &&
             st6.span[25] == 1 && st6.names.size() == 26,
         "re-seating an existing vreg moves it -- no new letter needed");
  }
  {
    // 'q' only quits on an empty line
    tui_app_t app = make_spillstage_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app, "aq", 0, frames);
    fact(steps == 2, "'q' after 'a' just types -- no quit");
    tui_app_t app2 = make_spillstage_app();
    std::string frames2;
    const uintlen_t steps2 = tui_host_t::run_scripted(app2, "q", 0, frames2);
    fact(steps2 == 0, "'q' on an empty line quits without a settled frame");
  }
  {
    // three DIFFERENT scripts render DIFFERENT frames
    tui_app_t app_a = make_spillstage_app();
    tui_app_t app_b = make_spillstage_app();
    tui_app_t app_c = make_spillstage_app();
    std::string fa, fb, fc;
    tui_host_t::run_scripted(app_a, "a=0..4\n", 2, fa);
    tui_host_t::run_scripted(app_b, "b=0..4\n", 2, fb);
    tui_host_t::run_scripted(app_c, "+", 2, fc);
    fact(fa != fb && fb != fc && fa != fc,
         "scripts 'a=..' / 'b=..' / '+' render three different streams");
    tui_app_t app_d = make_spillstage_app();
    tui_app_t app_e = make_spillstage_app();
    std::string fd, fe;
    tui_host_t::run_scripted(app_d, "a=0..4\nb=1..5\nc=2..9\n<", 2, fd);
    tui_host_t::run_scripted(app_e, "a=0..4\nb=1..5\nc=2..9\n>", 2, fe);
    fact(fd != fe, "script '<' vs '>' differ ( the cursor lands elsewhere )");
    tui_app_t app_f = make_spillstage_app();
    tui_app_t app_g = make_spillstage_app();
    std::string ff, fg;
    tui_host_t::run_scripted(app_f, "a=0..4\n*", 2, ff);
    tui_host_t::run_scripted(app_g, "a=0..4\n#", 2, fg);
    fact(ff != fg, "script '*' vs '#' differ ( cost vs overlay )");
  }
  {
    // determinism + the frame audit
    tui_app_t app_a = make_spillstage_app();
    tui_app_t app_b = make_spillstage_app();
    std::string frames_a, frames_b;
    tui_host_t::run_scripted(app_a, "a=0..4\nb=1..5\n-->*#", 4, frames_a);
    tui_host_t::run_scripted(app_b, "a=0..4\nb=1..5\n-->*#", 4, frames_b);
    fact(frames_a == frames_b,
         "the same script twice renders byte-identical frame streams");
    const char *why = "";
    fact(spillstage_audit_frames(
             frames_a,
             uintlen_t(std::string("a=0..4\nb=1..5\n-->*#").size() + 4), why),
         "the 23-frame stream audits clean (24x80 , CSI-clean , prefix)");
  }
  {
    // idle frames : the pulse turns , the digest holds
    tui_app_t app = make_spillstage_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app, "", 5, frames);
    fact(steps == 5 && frames.size() == 5 * spillstage_frame_bytes,
         "an empty script with settle 5 renders 5 idle frames");
    const std::string first = frames.substr(0, spillstage_frame_bytes);
    fact(first != frames.substr(3 * spillstage_frame_bytes),
         "idle frames animate (the pulse char turns) but the digest holds");
    fact(spillstage_last_digest(frames) ==
             "[D] v0 e0 g0 s0 l0 k3 p0 u0 c0 i0 o0 h0 b0",
         "5 idle ticks leave the state untouched");
  }
  {
    // the end-to-end piped face ( a fresh host per ride )
    tui_host_t host_a;
    tui_app_t app = make_spillstage_app();
    std::string capture;
    host_a.run_piped(app, "a=0..4\n-*q", 2, capture);
    tui_host_t host_b;
    tui_app_t app2 = make_spillstage_app();
    std::string capture2;
    host_b.run_piped(app2, "q", 2, capture2);
    const bool whole = capture.size() >= spillstage_frame_bytes &&
                       capture2.size() >= spillstage_frame_bytes;
    fact(whole,
         "run_piped captures whole frames end-to-end (both queues live)");
    const std::string tail1 =
        whole ? capture.substr(capture.size() - spillstage_frame_bytes)
              : std::string();
    const std::string tail2 =
        whole ? capture2.substr(capture2.size() - spillstage_frame_bytes)
              : std::string();
    fact(whole && tail1.compare(0, 7, "\x1b[2J\x1b[H") == 0 &&
             tail1.find("SPILLSTAGE closed") != std::string::npos,
         "the piped capture ends in the whole SPILLSTAGE goodbye frame");
    fact(whole && tail2.compare(0, 87, tail1, 0, 87) == 0,
         "both piped scripts end on the same goodbye title line");
  }
  std::printf("spillstage: %d facts, %d failed\n", total, failed);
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
inline int
run_test_graph_users_tui_inter_agent_b_usage_spillstage(int argc, char **argv) {
  (void)argc;
  (void)argv;
  // ( 0 , 0 ) = the entry 's own defaults ( the rounds count + the golden seed
  // ) .
  return run_spillstage_selffuzz(0, 0);
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_b_spillstage_FILE_
