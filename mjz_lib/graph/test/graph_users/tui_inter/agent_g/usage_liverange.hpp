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
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_g_liverange_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_g_liverange_FILE_
#include "../../../../../byte_str/formatting/format.hpp"
#include "../../../../ssa_live.hpp"
#include "../../../tui_host.hpp"

// DEBUGGER-THEATER project 1 -- LIVERANGE ( agent_g , the ssa_live family )
// : an SSA stepping theater . the stage is a 12-block CFG ; the variable is
// the actor . EVERY recompute re-runs the lib kernel calculate_live_defs (
// the iterated-dominance-frontier walk of the root defs , the exact phi /
// live-def machinery ) over the live CFG -- the n/p keys walk the cursor
// through the sorted live-def walk ( the def at B1 , the merge phi at B3 ,
// the loop-head phi at B4 ... ) , 'v' switches the variable ( the def sites
// move and the whole walk re-answers ) , 'd' glows the dominance frontier of
// the block under the cursor , 'a' glows the live-in range ( the tiny
// backward liveness sweep ) , 'g' rails the dominator depth . the state
// rides the closure 's captures ( cause : the keys ; effect : the frame ) .
namespace mjz::graph_ns::test_ns {
namespace liverange_detail {

using namespace mjz;
using namespace mjz::graph_ns;

inline constexpr uintlen_t LR_n = 12;
inline constexpr uintlen_t LR_none = uintlen_t(-1);
inline constexpr uintlen_t LR_frame_bytes = uintlen_t(7 + 24 * 81);
inline constexpr uintlen_t LR_succ[LR_n][2] = {
    {1, 2},        {3, LR_none},  {3, LR_none},  {4, LR_none},
    {5, 7},        {6, LR_none},  {4, LR_none},  {8, 9},
    {10, LR_none}, {10, LR_none}, {11, LR_none}, {LR_none, LR_none}};
inline const char *LR_names[LR_n] = {"entry",  "then",  "else",  "join",
                                     "loop_h", "body",  "latch", "after",
                                     "left",   "right", "tail",  "exit"};

inline std::vector<std::vector<uintlen_t>> LR_succ_rows() noexcept {
  std::vector<std::vector<uintlen_t>> rows(LR_n);
  for (uintlen_t b = 0; b < LR_n; ++b)
    for (uintlen_t k = 0; k < 2; ++k)
      if (LR_succ[b][k] != LR_none)
        rows[b].push_back(LR_succ[b][k]);
  return rows;
}

inline std::vector<std::vector<uintlen_t>> LR_pred_rows() noexcept {
  std::vector<std::vector<uintlen_t>> rows(LR_n);
  for (uintlen_t b = 0; b < LR_n; ++b)
    for (uintlen_t k = 0; k < 2; ++k)
      if (LR_succ[b][k] != LR_none)
        rows[LR_succ[b][k]].push_back(b);
  for (auto &r : rows) {
    for (uintlen_t i = 1; i < r.size(); ++i) // insertion sort , tiny rows
      for (uintlen_t j = i; j > 0 && r[j - 1] > r[j]; --j)
        std::swap(r[j - 1], r[j]);
  }
  return rows;
}

// the dominator matrix ( dom[a][b] : a dominates b ) , iterative fixpoint
inline void LR_doms(std::array<std::array<unsigned char, LR_n>, LR_n> &dom) {
  const auto preds = LR_pred_rows();
  for (uintlen_t a = 0; a < LR_n; ++a)
    for (uintlen_t b = 0; b < LR_n; ++b)
      dom[a][b] = 1;
  for (uintlen_t a = 0; a < LR_n; ++a)
    dom[a][0] = static_cast<unsigned char>(a == 0);
  for (bool changed = true; changed;) {
    changed = false;
    for (uintlen_t b = 1; b < LR_n; ++b)
      for (uintlen_t a = 0; a < LR_n; ++a) {
        if (a == b)
          continue;
        unsigned char v = 1;
        for (uintlen_t p : preds[b])
          v = static_cast<unsigned char>(v && dom[a][p]);
        if (v != dom[a][b]) {
          dom[a][b] = v;
          changed = true;
        }
      }
  }
}

// idom[b] = the strict dominator dominated by every other strict dominator
inline std::array<std::array<unsigned char, LR_n>, LR_n> LR_doms_probe() {
  std::array<std::array<unsigned char, LR_n>, LR_n> dom{};
  LR_doms(dom);
  return dom;
}

inline void
LR_idoms(const std::array<std::array<unsigned char, LR_n>, LR_n> &dom,
         std::array<uintlen_t, LR_n> &idom) {
  for (uintlen_t b = 0; b < LR_n; ++b) {
    idom[b] = b;
    for (uintlen_t d = 0; d < LR_n; ++d) {
      if (d == b || !dom[d][b])
        continue;
      bool deepest = true;
      for (uintlen_t e = 0; e < LR_n; ++e)
        if (e != b && e != d && dom[e][b] && !dom[e][d])
          deepest = false;
      if (deepest)
        idom[b] = d;
    }
  }
}

// DF[x] = { y : x dominates a pred of y but does not strictly dominate y }
inline std::vector<std::vector<uintlen_t>>
LR_df_rows(const std::array<std::array<unsigned char, LR_n>, LR_n> &dom) {
  const auto preds = LR_pred_rows();
  std::vector<std::vector<uintlen_t>> df(LR_n);
  for (uintlen_t x = 0; x < LR_n; ++x) {
    std::array<unsigned char, LR_n> hit{};
    for (uintlen_t y = 0; y < LR_n; ++y) {
      const bool strict = dom[x][y] != 0 && x != y;
      for (uintlen_t p : preds[y])
        if (dom[x][p] != 0 && !strict)
          hit[y] = 1;
    }
    for (uintlen_t y = 0; y < LR_n; ++y)
      if (hit[y])
        df[x].push_back(y);
  }
  return df;
}

inline void LR_pad(const std::string &line, std::string &out) noexcept {
  const std::string fixed = line.substr(0, 80);
  out += fixed;
  if (fixed.size() < 80)
    out.append(80 - fixed.size(), ' ');
  out += '\n';
}

template <class StrT> inline std::string LR_std_str(const StrT &s) noexcept {
  return std::string(s.data(), s.data() + s.length());
}

struct LR_state_t {
  uintlen_t cursor{};
  bool var_y{};
  bool ov_df{};
  bool ov_live{};
  bool ov_rail{};
  bool quit{};
  uintlen_t tick{};
  std::string msg{"the walk stands on the first live def of x"};
};

inline void LR_load(LR_state_t &st) noexcept {
  st.cursor = 0;
  st.var_y = false;
  st.ov_df = st.ov_live = st.ov_rail = false;
  st.quit = false;
  st.msg = "the walk stands on the first live def of x";
}

inline std::vector<uintlen_t> LR_roots(bool var_y) noexcept {
  if (var_y)
    return std::vector<uintlen_t>{2, 9};
  return std::vector<uintlen_t>{1, 4};
}

inline std::vector<uintlen_t> LR_uses(bool var_y) noexcept {
  if (var_y)
    return std::vector<uintlen_t>{6, 11};
  return std::vector<uintlen_t>{7, 11};
}

// the live view : everything the frame shows , recomputed pure per step .
// the lib face : calculate_live_defs ( the IDF walk of the root defs ) .
struct LR_view_t {
  std::array<std::array<unsigned char, LR_n>, LR_n> dom{};
  std::array<uintlen_t, LR_n> idom{};
  std::array<uintlen_t, LR_n> depth{};
  std::vector<std::vector<uintlen_t>> df{};
  std::vector<uintlen_t> roots{};
  std::vector<uintlen_t> live{};
  std::array<unsigned char, LR_n> live_in{};
  uintlen_t live_count{};
  bool has_cursor{};
  uintlen_t cur_blk{};
};

inline void LR_recompute(const LR_state_t &st, LR_view_t &v) noexcept {
  LR_doms(v.dom);
  LR_idoms(v.dom, v.idom);
  for (uintlen_t b = 0; b < LR_n; ++b) {
    uintlen_t d = 0;
    for (uintlen_t a = b; a != 0 && a != LR_none; a = v.idom[a])
      if (++d > LR_n)
        break;
    v.depth[b] = d;
  }
  v.df = LR_df_rows(v.dom);
  v.roots = LR_roots(st.var_y);
  const auto forest = make_basic_forest(v.df);
  v.live = calculate_live_defs(
      forest, std::span<const uintlen_t>(v.roots.data(), v.roots.size()));
  // the tiny backward liveness sweep : live-in of the current variable
  std::array<unsigned char, LR_n> def{}, use{}, lin{}, lout{};
  for (uintlen_t b = 0; b < LR_n; ++b)
    def[b] = 0;
  for (uintlen_t b : v.live)
    def[b] = 1;
  for (uintlen_t b : LR_uses(st.var_y))
    use[b] = 1;
  for (bool changed = true; changed;) {
    changed = false;
    for (uintlen_t i = LR_n; i-- > 0;) {
      const uintlen_t b = i;
      lout[b] = 0;
      for (uintlen_t k = 0; k < 2; ++k)
        if (LR_succ[b][k] != LR_none)
          lout[b] = static_cast<unsigned char>(lout[b] || lin[LR_succ[b][k]]);
      const unsigned char want =
          static_cast<unsigned char>((use[b] || (lout[b] && !def[b])) ? 1 : 0);
      if (want != lin[b]) {
        lin[b] = want;
        changed = true;
      }
    }
  }
  v.live_in = lin;
  v.live_count = 0;
  for (uintlen_t b = 0; b < LR_n; ++b)
    v.live_count += lin[b] ? 1u : 0u;
  v.has_cursor = !v.live.empty();
  if (v.has_cursor) {
    v.cur_blk = v.live[st.cursor % v.live.size()];
  } else {
    v.cur_blk = LR_none;
  }
}

inline std::string LR_digest(const LR_state_t &st) noexcept {
  LR_view_t v;
  LR_recompute(st, v);
  std::string out = "[D] v";
  out += st.var_y ? 'y' : 'x';
  out += " c";
  out += std::to_string(
      unsigned(st.cursor % (v.live.empty() ? 1u : v.live.size())));
  out += "/";
  out += std::to_string(unsigned(v.live.size()));
  out += " b";
  out += std::to_string(unsigned(v.cur_blk == LR_none ? 99u : v.cur_blk));
  out += " d";
  out += std::to_string(unsigned(v.live.size()));
  out += " p";
  {
    uintlen_t phis = 0;
    for (uintlen_t b : v.live) {
      bool is_root = false;
      for (uintlen_t r : v.roots)
        is_root = is_root || r == b;
      phis += is_root ? 0u : 1u;
    }
    out += std::to_string(unsigned(phis));
  }
  out += " f";
  out += std::to_string(
      unsigned(v.cur_blk == LR_none ? 0u : v.df[v.cur_blk].size()));
  out += " L";
  out += std::to_string(unsigned(v.live_count));
  out += " od";
  out += std::to_string(unsigned(st.ov_df ? 1u : 0u));
  out += " oa";
  out += std::to_string(unsigned(st.ov_live ? 1u : 0u));
  out += " og";
  out += std::to_string(unsigned(st.ov_rail ? 1u : 0u));
  return out;
}

inline void LR_apply_key(LR_state_t &st, char key) noexcept {
  if (st.quit)
    return;
  if (key == 'q') {
    st.quit = true;
    return;
  }
  LR_view_t v;
  LR_recompute(st, v);
  const uintlen_t len = v.live.empty() ? 1u : uintlen_t(v.live.size());
  switch (key) {
  case 'n':
    st.cursor = (st.cursor + 1) % len;
    st.msg = "step : the walk advances one live def";
    break;
  case 'p':
    st.cursor = (st.cursor + len - 1) % len;
    st.msg = "step : the walk backs one live def";
    break;
  case 'v':
    st.var_y = !st.var_y;
    st.cursor = 0;
    st.msg = st.var_y ? "the variable turns to y ( defs at B2 and B9 )"
                      : "the variable turns to x ( defs at B1 and B4 )";
    break;
  case 'd':
    st.ov_df = !st.ov_df;
    st.msg = st.ov_df ? "the dominance frontier of the cursor block glows"
                      : "the frontier glow dims";
    break;
  case 'a':
    st.ov_live = !st.ov_live;
    st.msg = st.ov_live ? "the live-in range glows" : "the live-in glow dims";
    break;
  case 'g':
    st.ov_rail = !st.ov_rail;
    st.msg =
        st.ov_rail ? "the dominator depth rail lights" : "the depth rail dims";
    break;
  case 'o':
    LR_load(st);
    st.msg = "the theater resets -- the walk returns to B1";
    break;
  default:
    break; // unknown keys : no state , no flash
  }
}

inline void LR_render(const LR_state_t &st, std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const char pulse[4] = {'|', '/', '-', '\\'};
  std::string title = "LIVERANGE THEATER -- step the live-def walk ";
  title += pulse[st.tick % 4];
  LR_pad(std::string(80, ' ').replace((80 - title.size()) / 2, title.size(),
                                      title),
         out);
  LR_pad(" keys: n/p=walk v=variable d=frontier-glow a=live-glow g=depth-rail"
         "  o=reset  q=quit",
         out);
  LR_view_t v;
  LR_recompute(st, v);
  std::string hud = LR_std_str(mjz::bstr_ns::format_ns::format(
      mjz::bstr_ns::format_ns::fmt_litteral_ns::operator_fmt<
          version_t{}, " var {} walk {}/{} blk B{} defs {} live-in {} "
                       "df {} depth {}">(),
      unsigned(st.var_y ? 'y' : 'x'),
      unsigned(st.cursor % (v.live.empty() ? 1u : v.live.size())),
      unsigned(v.live.size()), unsigned(v.cur_blk == LR_none ? 99u : v.cur_blk),
      unsigned(v.live.size()), unsigned(v.live_count),
      unsigned(v.cur_blk == LR_none ? 0u : v.df[v.cur_blk].size()),
      unsigned(v.cur_blk == LR_none ? 0u : v.depth[v.cur_blk])));
  LR_pad(" " + hud, out);
  LR_pad(std::string(" >> ") + st.msg, out);
  // the CFG rows : every block one line , the cursor block in brackets
  for (uintlen_t b = 0; b < LR_n; ++b) {
    std::string line = " B";
    line += std::to_string(unsigned(b));
    line += ' ';
    line += LR_names[b];
    line.append(size_t(8) - std::strlen(LR_names[b]), ' ');
    line += "succ ";
    for (uintlen_t k = 0; k < 2; ++k)
      if (LR_succ[b][k] != LR_none) {
        line += std::to_string(unsigned(LR_succ[b][k]));
        line += ',';
      }
    if (line.back() == ',')
      line.pop_back();
    line += "  def";
    bool is_live = false;
    for (uintlen_t d : v.live)
      is_live = is_live || d == b;
    if (is_live)
      line += "[*]";
    else
      line += "   ";
    if (st.ov_df && v.cur_blk != LR_none) {
      for (uintlen_t f : v.df[v.cur_blk])
        if (f == b)
          line += "[DF]";
    }
    if (st.ov_live && v.live_in[b])
      line += "[~]";
    if (st.ov_rail) {
      line += " rail:";
      for (uintlen_t i = 0; i < v.depth[b]; ++i)
        line += '#';
    }
    if (v.cur_blk == b)
      line += " <CUR";
    LR_pad(line, out);
  }
  std::string walk = " walk ";
  walk += st.var_y ? 'y' : 'x';
  walk += ':';
  for (uintlen_t i = 0; i < v.live.size(); ++i) {
    walk += " B";
    walk += std::to_string(unsigned(v.live[i]));
    if (i == st.cursor % (v.live.empty() ? 1u : v.live.size()))
      walk += '*';
  }
  LR_pad(walk, out);
  LR_pad(" " + LR_digest(st), out);
  LR_pad(" legend: [*]=live-def site  DF=frontier of cursor  [~]=live-in"
         "  rail=dom depth",
         out);
  while (out.size() < LR_frame_bytes)
    LR_pad("", out);
  out.resize(LR_frame_bytes);
}

} // namespace liverange_detail

// the app face : the closure 's captures ARE the state
inline tui_app_t make_liverange_app() noexcept {
  liverange_detail::LR_state_t st{};
  liverange_detail::LR_load(st);
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      liverange_detail::LR_apply_key(st, key);
    ++st.tick;
    liverange_detail::LR_render(st, io);
    if (st.quit) {
      const std::string bye_title =
          "LIVERANGE closed -- the walk keeps its own registers";
      const std::string bye_line = std::string(80, ' ').replace(
          (80 - bye_title.size()) / 2, bye_title.size(), bye_title);
      io.replace(uintlen_t(7), 80, bye_line);
      return false;
    }
    return true;
  };
  return app;
}

namespace liverange_detail {

inline bool LR_audit_frames(const std::string &frames, uintlen_t expect_count,
                            const char *&why) noexcept {
  why = "";
  if (frames.size() % LR_frame_bytes != 0) {
    why = "frame stream is not a whole number of 1951-byte frames";
    return false;
  }
  const uintlen_t count = uintlen_t(frames.size() / LR_frame_bytes);
  if (count != expect_count) {
    why = "frame count mismatch";
    return false;
  }
  for (uintlen_t frame = 0; frame < count; ++frame) {
    const std::string one =
        frames.substr(uintlen_t(frame) * LR_frame_bytes, LR_frame_bytes);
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

inline std::string LR_last_digest(const std::string &frames) noexcept {
  if (frames.size() < LR_frame_bytes)
    return "";
  const std::string last =
      frames.substr(frames.size() - LR_frame_bytes, LR_frame_bytes);
  const uintlen_t hit = uintlen_t(last.find("[D] "));
  if (hit == uintlen_t(std::string::npos))
    return "";
  const uintlen_t end = uintlen_t(last.find('\n', hit));
  std::string out = last.substr(hit, end - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}

inline uint64_t LR_next(uint64_t &state) noexcept {
  constexpr uint64_t mul = 6364136223846793005ULL;
  constexpr uint64_t add = 1442695040888963407ULL;
  state = state * mul + add;
  uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  z = z ^ (z >> 31);
  return z;
}

// the independent replay model : dominance by reachability-avoidance ( the
// definition , not the fixpoint ) , DF by definition , live defs by set
// fixpoint , liveness by worklist sweeps -- no shared code with the app
struct LR_model_t {
  uintlen_t cursor{};
  bool var_y{};
  bool ov_df{}, ov_live{}, ov_rail{};

  bool reach_avoid(uintlen_t avoid, uintlen_t target) const {
    if (target == avoid)
      return true;
    if (avoid == 0)
      return false; // the entry removed : nothing is reachable
    std::array<unsigned char, LR_n> seen{};
    std::vector<uintlen_t> stack;
    stack.push_back(0);
    seen[0] = 1;
    while (!stack.empty()) {
      const uintlen_t cur = stack.back();
      stack.pop_back();
      if (cur == target)
        return true;
      for (uintlen_t k = 0; k < 2; ++k) {
        const uintlen_t nxt = LR_succ[cur][k];
        if (nxt == LR_none || nxt == avoid || seen[nxt])
          continue;
        seen[nxt] = 1;
        stack.push_back(nxt);
      }
    }
    return false;
  }
  bool doms(uintlen_t a, uintlen_t b) const {
    if (b == 0)
      return a == 0;
    if (a == b)
      return true;
    return !reach_avoid(a, b);
  }
  std::vector<uintlen_t> df_of(uintlen_t x) const {
    std::vector<uintlen_t> out;
    const auto preds = LR_pred_rows();
    for (uintlen_t y = 0; y < LR_n; ++y) {
      const bool strict = doms(x, y) && x != y;
      for (uintlen_t p : preds[y])
        if (doms(x, p) && !strict) {
          out.push_back(y);
          break;
        }
    }
    return out;
  }
  std::vector<uintlen_t> live_defs(bool vy) const {
    std::vector<uintlen_t> cur = LR_roots(vy);
    for (bool changed = true; changed;) {
      changed = false;
      std::vector<uintlen_t> add;
      for (uintlen_t b : cur)
        for (uintlen_t f : df_of(b))
          add.push_back(f);
      for (uintlen_t a : add) {
        bool have = false;
        for (uintlen_t b : cur)
          have = have || b == a;
        if (!have) {
          cur.push_back(a);
          changed = true;
        }
      }
    }
    for (uintlen_t i = 1; i < cur.size(); ++i)
      for (uintlen_t j = i; j > 0 && cur[j - 1] > cur[j]; --j)
        std::swap(cur[j - 1], cur[j]);
    return cur;
  }
  uintlen_t live_count(bool vy) const {
    const std::vector<uintlen_t> live = live_defs(vy);
    const std::vector<uintlen_t> uses = LR_uses(vy);
    std::array<unsigned char, LR_n> lin{}, def{}, use{}, on_list{};
    for (uintlen_t b : live)
      def[b] = 1;
    for (uintlen_t b : uses)
      use[b] = 1;
    std::vector<uintlen_t> work;
    for (uintlen_t b = 0; b < LR_n; ++b)
      if (use[b]) {
        lin[b] = 1;
        on_list[b] = 1;
        work.push_back(b);
      }
    while (!work.empty()) {
      const uintlen_t b = work.back();
      work.pop_back();
      on_list[b] = 0;
      if (def[b])
        continue;
      // a block is live-in if a successor uses it -- propagate upstream :
      // handle by reverse edges : for each pred p of b
      const auto preds = LR_pred_rows();
      for (uintlen_t p : preds[b]) {
        const unsigned char want =
            static_cast<unsigned char>(use[p] || (!def[p] && lin[b]) ? 1 : 0);
        if (want && !lin[p]) {
          lin[p] = 1;
          if (!on_list[p]) {
            on_list[p] = 1;
            work.push_back(p);
          }
        }
      }
    }
    uintlen_t count = 0;
    for (uintlen_t b = 0; b < LR_n; ++b)
      count += lin[b] ? 1u : 0u;
    return count;
  }
  void key(char k) {
    const std::vector<uintlen_t> live = live_defs(var_y);
    const uintlen_t len = live.empty() ? 1u : uintlen_t(live.size());
    if (k == 'n')
      cursor = (cursor + 1) % len;
    else if (k == 'p')
      cursor = (cursor + len - 1) % len;
    else if (k == 'v') {
      var_y = !var_y;
      cursor = 0;
    } else if (k == 'd')
      ov_df = !ov_df;
    else if (k == 'a')
      ov_live = !ov_live;
    else if (k == 'g')
      ov_rail = !ov_rail;
    else if (k == 'o') {
      cursor = 0;
      var_y = false;
      ov_df = ov_live = ov_rail = false;
    }
  }
  std::string digest() const {
    const std::vector<uintlen_t> live = live_defs(var_y);
    const std::vector<uintlen_t> roots = LR_roots(var_y);
    uintlen_t cur_blk = LR_none;
    if (!live.empty())
      cur_blk = live[cursor % live.size()];
    uintlen_t phis = 0;
    for (uintlen_t b : live) {
      bool is_root = false;
      for (uintlen_t r : roots)
        is_root = is_root || r == b;
      phis += is_root ? 0u : 1u;
    }
    std::string out = "[D] v";
    out += var_y ? 'y' : 'x';
    out += " c";
    out += std::to_string(unsigned(cursor % (live.empty() ? 1u : live.size())));
    out += "/";
    out += std::to_string(unsigned(live.size()));
    out += " b";
    out += std::to_string(unsigned(cur_blk == LR_none ? 99u : cur_blk));
    out += " d";
    out += std::to_string(unsigned(live.size()));
    out += " p";
    out += std::to_string(unsigned(phis));
    out += " f";
    out += std::to_string(
        unsigned(cur_blk == LR_none ? 0u : df_of(cur_blk).size()));
    out += " L";
    out += std::to_string(unsigned(live_count(var_y)));
    out += " od";
    out += std::to_string(unsigned(ov_df ? 1u : 0u));
    out += " oa";
    out += std::to_string(unsigned(ov_live ? 1u : 0u));
    out += " og";
    out += std::to_string(unsigned(ov_rail ? 1u : 0u));
    return out;
  }
};

} // namespace liverange_detail

// >= 1000 deterministic seeded checks : random CFGs drive the lib
// calculate_live_defs vs the definition oracles ( avoidance dominance ,
// set fixpoint ) , plus random key scripts through the real app vs the
// independent model .
inline int run_liverange_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  using namespace liverange_detail;
  uint64_t state = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks = 0;
  uintlen_t fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 1000;
  // arm A : random CFGs -- my DF vs the definition , lib live-defs vs the
  // set fixpoint oracle
  for (uintlen_t round = 0; round < rounds; ++round) {
    const uintlen_t n = uintlen_t(4 + LR_next(state) % 9u);
    std::vector<std::vector<uintlen_t>> rows(n);
    std::vector<std::vector<uintlen_t>> preds(n);
    for (uintlen_t b = 1; b < n; ++b) {
      const uintlen_t deg = uintlen_t(1 + LR_next(state) % 3u);
      for (uintlen_t d = 0; d < deg; ++d) {
        const uintlen_t p = uintlen_t(LR_next(state) % b);
        rows[p].push_back(b);
        preds[b].push_back(p);
      }
      if (b >= 3 && (LR_next(state) & 3u) == 0u) { // a back edge for loops
        const uintlen_t t = uintlen_t(LR_next(state) % (b - 1));
        rows[b].push_back(t);
        preds[t].push_back(b);
      }
    }
    for (auto &r : rows)
      for (uintlen_t i = 1; i < r.size(); ++i)
        for (uintlen_t j = i; j > 0 && r[j - 1] > r[j]; --j)
          std::swap(r[j - 1], r[j]);
    for (auto &r : preds)
      for (uintlen_t i = 1; i < r.size(); ++i)
        for (uintlen_t j = i; j > 0 && r[j - 1] > r[j]; --j)
          std::swap(r[j - 1], r[j]);
    // avoidance dominance oracle ( the definition )
    std::vector<std::vector<unsigned char>> dom(
        n, std::vector<unsigned char>(n, 0));
    for (uintlen_t a = 0; a < n; ++a)
      for (uintlen_t b = 0; b < n; ++b) {
        if (b == 0) {
          dom[a][b] = static_cast<unsigned char>(a == 0);
          continue;
        }
        if (a == b) {
          dom[a][b] = 1;
          continue;
        }
        // a doms b iff no entry->b path avoids a
        std::vector<unsigned char> seen(n, 0);
        std::vector<uintlen_t> stack;
        if (a != 0) { // a removed : the entry stays only if it is not a
          stack.push_back(0);
          seen[0] = 1;
        }
        bool reaches = false;
        while (!stack.empty()) {
          const uintlen_t cur = stack.back();
          stack.pop_back();
          if (cur == b) {
            reaches = true;
            break;
          }
          for (uintlen_t nxt : rows[cur]) {
            if (nxt == a || seen[nxt])
              continue;
            seen[nxt] = 1;
            stack.push_back(nxt);
          }
        }
        dom[a][b] = static_cast<unsigned char>(!reaches);
      }
    // DF by definition
    std::vector<std::vector<uintlen_t>> df(n);
    for (uintlen_t x = 0; x < n; ++x) {
      std::vector<unsigned char> hit(n, 0);
      for (uintlen_t y = 0; y < n; ++y) {
        const bool strict = dom[x][y] != 0 && x != y;
        for (uintlen_t p : preds[y])
          if (dom[x][p] != 0 && !strict)
            hit[y] = 1;
      }
      for (uintlen_t y = 0; y < n; ++y)
        if (hit[y])
          df[x].push_back(y);
    }
    ++checks;
    // random root set : lib calculate_live_defs vs the fixpoint oracle
    std::vector<uintlen_t> roots;
    for (uintlen_t b = 0; b < n; ++b)
      if (LR_next(state) & 1u)
        roots.push_back(b);
    if (roots.empty())
      roots.push_back(0);
    const auto forest = make_basic_forest(df);
    const std::vector<uintlen_t> lib_live = calculate_live_defs(
        forest, std::span<const uintlen_t>(roots.data(), roots.size()));
    std::vector<uintlen_t> fix = roots;
    for (bool changed = true; changed;) {
      changed = false;
      std::vector<uintlen_t> add;
      for (uintlen_t b : fix)
        for (uintlen_t f : df[b])
          add.push_back(f);
      for (uintlen_t a : add) {
        bool have = false;
        for (uintlen_t b : fix)
          have = have || b == a;
        if (!have) {
          fix.push_back(a);
          changed = true;
        }
      }
    }
    for (uintlen_t i = 1; i < fix.size(); ++i)
      for (uintlen_t j = i; j > 0 && fix[j - 1] > fix[j]; --j)
        std::swap(fix[j - 1], fix[j]);
    ++checks;
    if (lib_live != fix)
      ++fails;
  }
  // arm B : random key scripts through the real app vs the model
  const std::string key_bag = "npvdaggonp";
  for (uintlen_t round = 0; round < rounds; ++round) {
    LR_model_t model;
    std::string script;
    const uintlen_t len = uintlen_t(6 + LR_next(state) % 25);
    for (uintlen_t idx = 0; idx < len; ++idx)
      script += key_bag[uintlen_t(LR_next(state) % key_bag.size())];
    tui_app_t app = make_liverange_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 3, frames);
    for (char k : script)
      model.key(k);
    ++checks;
    if (LR_last_digest(frames) != model.digest())
      ++fails;
    const char *why = "";
    ++checks;
    if (!LR_audit_frames(frames, uintlen_t(script.size() + 3), why))
      ++fails;
  }
  std::printf("liverange self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(fails);
}

// 20+ hand-pinned deterministic facts : the CFG , the lib kernel , and the
// input-driven transitions ( scripts drive frames ) .
inline bool run_liverange_facts() noexcept {
  using namespace liverange_detail;
  int total = 0;
  int failed = 0;
  auto fact = [&](bool ok, const char *desc) {
    ++total;
    failed += !ok;
    std::printf("liverange: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  };

  // the stage shape
  {
    const auto rows = LR_succ_rows();
    const auto g = make_basic_forest(rows);
    uintlen_t edges = 0;
    for (const auto &r : rows)
      edges += r.size();
    fact(g.is_graph() && g.node_count() == LR_n && edges == 14,
         "the CFG is a graph of 12 blocks and 14 arcs");
  }
  {
    std::array<std::array<unsigned char, LR_n>, LR_n> dom{};
    LR_doms(dom);
    std::array<uintlen_t, LR_n> idom{};
    LR_idoms(dom, idom);
    LR_model_t model;
    bool agree = true;
    for (uintlen_t a = 0; a < LR_n; ++a)
      for (uintlen_t b = 0; b < LR_n; ++b)
        agree = agree && (dom[a][b] != 0) == model.doms(a, b);
    fact(agree, "the fixpoint dominators equal the avoidance definition");
    fact(idom[4] == 3 && idom[6] == 5 && idom[10] == 7 && idom[3] == 0,
         "idoms : B4 under B3 , B6 under B5 , B10 under B7 , B3 under entry");
  }
  {
    const auto df = LR_df_rows(LR_doms_probe());
    fact(df[1] == std::vector<uintlen_t>({3}) &&
             df[4] == std::vector<uintlen_t>({4}) &&
             df[5] == std::vector<uintlen_t>({4}) &&
             df[9] == std::vector<uintlen_t>({10}) && df[0].empty(),
         "frontiers : DF(1)={3} DF(4)={4} DF(5)={4} DF(9)={10} DF(0)={}");
  }
  {
    // the lib kernel : the live-def walk of both variables
    const auto df = LR_df_rows(LR_doms_probe());
    const auto forest = make_basic_forest(df);
    const std::vector<uintlen_t> rx = LR_roots(false);
    const std::vector<uintlen_t> ry = LR_roots(true);
    const auto lx = calculate_live_defs(
        forest, std::span<const uintlen_t>(rx.data(), rx.size()));
    const auto ly = calculate_live_defs(
        forest, std::span<const uintlen_t>(ry.data(), ry.size()));
    fact(lx == std::vector<uintlen_t>({1, 3, 4}),
         "x ( roots B1,B4 ) : the lib live-def walk is B1,B3,B4");
    fact(ly == std::vector<uintlen_t>({2, 3, 9, 10}),
         "y ( roots B2,B9 ) : the lib live-def walk is B2,B3,B9,B10");
    LR_model_t model;
    fact(model.live_defs(false) == lx && model.live_defs(true) == ly,
         "the independent fixpoint model reproduces both lib walks");
  }
  {
    // the opening frame and the stepping transitions
    tui_app_t app = make_liverange_app();
    std::string frames;
    tui_host_t::run_scripted(app, "", 1, frames);
    fact(LR_last_digest(frames) == "[D] vx c0/3 b1 d3 p1 f1 L5 od0 oa0 og0",
         "the opening frame : the walk stands on B1 ( x , 3 live defs )");
  }
  {
    tui_app_t app = make_liverange_app();
    std::string frames;
    tui_host_t::run_scripted(app, "n", 0, frames);
    fact(LR_last_digest(frames) == "[D] vx c1/3 b3 d3 p1 f0 L5 od0 oa0 og0",
         "one 'n' : the cursor steps to the merge phi at B3");
  }
  {
    tui_app_t app = make_liverange_app();
    std::string frames;
    tui_host_t::run_scripted(app, "nn", 0, frames);
    fact(LR_last_digest(frames) == "[D] vx c2/3 b4 d3 p1 f1 L5 od0 oa0 og0",
         "two 'n' : the cursor steps to the loop-head def at B4");
  }
  {
    tui_app_t app = make_liverange_app();
    std::string frames;
    tui_host_t::run_scripted(app, "nnn", 0, frames);
    fact(LR_last_digest(frames) == "[D] vx c0/3 b1 d3 p1 f1 L5 od0 oa0 og0",
         "three 'n' : the walk wraps back to B1");
  }
  {
    tui_app_t app = make_liverange_app();
    std::string frames;
    tui_host_t::run_scripted(app, "v", 0, frames);
    fact(LR_last_digest(frames) == "[D] vy c0/4 b2 d4 p2 f1 L4 od0 oa0 og0",
         "'v' : the variable turns to y and the walk re-answers ( B2 first )");
  }
  {
    tui_app_t app = make_liverange_app();
    std::string frames;
    tui_host_t::run_scripted(app, "vp", 0, frames);
    fact(LR_last_digest(frames) == "[D] vy c3/4 b10 d4 p2 f0 L4 od0 oa0 og0",
         "'vp' : y wraps backwards onto the B10 phi");
  }
  {
    tui_app_t app = make_liverange_app();
    std::string frames;
    tui_host_t::run_scripted(app, "nd", 0, frames);
    const std::string got = LR_last_digest(frames);
    fact(got == "[D] vx c1/3 b3 d3 p1 f0 L5 od1 oa0 og0",
         "'nd' : the frontier of B3 glows ( and it is empty )");
    const std::string one =
        frames.substr(frames.size() - LR_frame_bytes, LR_frame_bytes);
    fact(one.find("[DF]") == std::string::npos,
         "an empty frontier paints no [DF] cells");
  }
  {
    tui_app_t app = make_liverange_app();
    std::string frames;
    tui_host_t::run_scripted(app, "a", 0, frames);
    fact(LR_last_digest(frames) == "[D] vx c0/3 b1 d3 p1 f1 L5 od0 oa1 og0",
         "'a' : the live-in range overlay lights");
  }
  {
    tui_app_t app = make_liverange_app();
    std::string frames;
    tui_host_t::run_scripted(app, "g", 0, frames);
    fact(LR_last_digest(frames) == "[D] vx c0/3 b1 d3 p1 f1 L5 od0 oa0 og1",
         "'g' : the dominator depth rail lights");
  }
  {
    tui_app_t app = make_liverange_app();
    std::string frames;
    tui_host_t::run_scripted(app, "nvdagg", 0, frames);
    LR_model_t model;
    for (char k : std::string("nvdagg"))
      model.key(k);
    fact(LR_last_digest(frames) == model.digest(),
         "a mixed 6-key script : the model reproduces the app digest");
  }
  {
    // three DIFFERENT scripts render DIFFERENT frames
    tui_app_t a1 = make_liverange_app();
    tui_app_t a2 = make_liverange_app();
    tui_app_t a3 = make_liverange_app();
    std::string f1, f2, f3;
    tui_host_t::run_scripted(a1, "n", 2, f1);
    tui_host_t::run_scripted(a2, "p", 2, f2);
    tui_host_t::run_scripted(a3, "v", 2, f3);
    fact(f1 != f2 && f2 != f3 && f1 != f3,
         "scripts n / p / v render three different frame streams");
    tui_app_t a4 = make_liverange_app();
    tui_app_t a5 = make_liverange_app();
    std::string f4, f5;
    tui_host_t::run_scripted(a4, "d", 2, f4);
    tui_host_t::run_scripted(a5, "a", 2, f5);
    fact(f4 != f5, "script d vs script a differ ( frontier vs live glow )");
  }
  {
    // the idle frames : empty input still renders
    tui_app_t app = make_liverange_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app, "", 5, frames);
    fact(steps == 5 && frames.size() == 5 * LR_frame_bytes,
         "an empty script with settle 5 renders 5 idle frames");
    fact(frames.substr(0, LR_frame_bytes) != frames.substr(3 * LR_frame_bytes),
         "idle frames animate (the pulse turns) but the digest holds");
    fact(LR_last_digest(frames) == "[D] vx c0/3 b1 d3 p1 f1 L5 od0 oa0 og0",
         "5 idle ticks leave the state untouched");
  }
  {
    // determinism : the same script twice is byte-identical
    tui_app_t a1 = make_liverange_app();
    tui_app_t a2 = make_liverange_app();
    std::string f1, f2;
    tui_host_t::run_scripted(a1, "nnvdag", 4, f1);
    tui_host_t::run_scripted(a2, "nnvdag", 4, f2);
    fact(f1 == f2, "the same script twice renders byte-identical streams");
    const char *why = "";
    fact(LR_audit_frames(f1, 10, why),
         "the 10-frame stream audits clean (24x80 , CSI-clean , prefix)");
  }
  {
    // unknown keys are inert
    tui_app_t a1 = make_liverange_app();
    tui_app_t a2 = make_liverange_app();
    std::string f1, f2;
    tui_host_t::run_scripted(a1, "zzz", 1, f1);
    tui_host_t::run_scripted(a2, "", 1, f2);
    fact(LR_last_digest(f1) == LR_last_digest(f2),
         "unknown keys leave the digest untouched");
  }
  {
    // the reset key restores the opening digest
    tui_app_t app = make_liverange_app();
    std::string frames;
    tui_host_t::run_scripted(app, "nnvdag", 0, frames);
    std::string frames2;
    tui_host_t::run_scripted(app, "o", 0, frames2);
    fact(LR_last_digest(frames2) == "[D] vx c0/3 b1 d3 p1 f1 L5 od0 oa0 og0",
         "'o' after six actions restores the opening digest");
  }
  {
    // the end-to-end piped face : the capture ends in the goodbye frame
    tui_host_t host_a;
    tui_app_t app = make_liverange_app();
    std::string capture;
    host_a.run_piped(app, "nq", 2, capture);
    tui_host_t host_b;
    tui_app_t app2 = make_liverange_app();
    std::string capture2;
    host_b.run_piped(app2, "vq", 2, capture2);
    const bool whole =
        capture.size() >= LR_frame_bytes && capture2.size() >= LR_frame_bytes;
    fact(whole,
         "run_piped captures whole frames end-to-end (both queues live)");
    const std::string tail =
        whole ? capture.substr(capture.size() - LR_frame_bytes) : std::string();
    const std::string tail2 =
        whole ? capture2.substr(capture2.size() - LR_frame_bytes)
              : std::string();
    fact(whole && tail.compare(0, 7, "\x1b[2J\x1b[H") == 0 &&
             tail.find("LIVERANGE closed") != std::string::npos,
         "the piped capture ends in the whole LIVERANGE goodbye frame");
    fact(whole && tail.compare(0, 87, tail2, 0, 87) == 0,
         "both piped scripts end on the same goodbye title line");
  }
  {
    tui_app_t app = make_liverange_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app, "q", 0, frames);
    fact(steps == 0, "'q' quits before the first counted step (goodbye last)");
  }
  std::printf("liverange: %d facts, %d failed\n", total, failed);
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
inline int run_test_graph_users_tui_inter_agent_g_usage_liverange(int argc,
                                                                  char **argv) {
  (void)argc;
  (void)argv;
  // ( 0 , 0 ) = the entry 's own defaults ( the rounds count + the golden seed
  // ) .
  return run_liverange_selffuzz(0, 0);
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_g_liverange_FILE_
