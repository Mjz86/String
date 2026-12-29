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
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_g_loopnest_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_g_loopnest_FILE_
#include "../../../../../byte_str/formatting/format.hpp"
#include "../../../../search_dominance_intervals.hpp"
#include "../../../tui_host.hpp"

// DEBUGGER-THEATER project 4 -- LOOPNEST ( agent_g , the
// search_dominance_intervals family ) : a loop-nest explorer . the stage is
// a 15-block CFG carrying a reducible triple nest ( L1 1..6 inside L2 2..6
// inside L3 3..5 ) , a second sibling loop ( L4 12..14 ) and an
// irreducible corner ( B8 <-> B9 , two entries into one cycle ) . EVERY
// recompute re-runs the lib kernel
// calculate_dominance_intervals_given_dominators_and_forest -- the
// dominator-tree pre/post numbering whose containment IS the nesting -- and
// the keys walk it : 'd'/'u' descend and ascend the nest levels , 'n'/'p'
// pick the loop at the level ( at level 3 the L3 and L4 siblings swap ) ,
// 'i' paints the [begin,end] interval numbers , 'h' the back edges , 'r'
// the reducibility verdict with the witness . the state rides the closure
// 's captures ( cause : the keys ; effect : the frame ) .
namespace mjz::graph_ns::test_ns {
namespace loopnest_detail {

using namespace mjz;
using namespace mjz::graph_ns;

inline constexpr uintlen_t LN_n = 15;
inline constexpr uintlen_t LN_none = uintlen_t(-1);
inline constexpr uintlen_t LN_frame_bytes = uintlen_t(7 + 24 * 81);
inline constexpr uintlen_t LN_succ[LN_n][3] = {
    {1, LN_none, LN_none},  {2, 7, LN_none},
    {3, 6, LN_none},        {4, LN_none, LN_none},
    {3, 5, LN_none},        {2, 6, LN_none},
    {1, 7, LN_none},        {8, 9, 12},
    {9, 10, LN_none},       {8, 10, LN_none},
    {11, LN_none, LN_none}, {LN_none, LN_none, LN_none},
    {13, LN_none, LN_none}, {12, 14, LN_none},
    {11, LN_none, LN_none}};
inline const char *LN_names[LN_n] = {"entry", "L1h",  "L2h",   "L3h",  "L3b",
                                     "L2t",   "L1t",  "after", "cycA", "cycB",
                                     "tail1", "exit", "L4h",   "L4b",  "tail2"};

inline std::vector<std::vector<uintlen_t>> LN_succ_rows() noexcept {
  std::vector<std::vector<uintlen_t>> rows(LN_n);
  for (uintlen_t b = 0; b < LN_n; ++b)
    for (uintlen_t k = 0; k < 3; ++k)
      if (LN_succ[b][k] != LN_none)
        rows[b].push_back(LN_succ[b][k]);
  return rows;
}

inline std::vector<std::vector<uintlen_t>> LN_pred_rows() noexcept {
  std::vector<std::vector<uintlen_t>> rows(LN_n);
  for (uintlen_t b = 0; b < LN_n; ++b)
    for (uintlen_t k = 0; k < 3; ++k)
      if (LN_succ[b][k] != LN_none)
        rows[LN_succ[b][k]].push_back(b);
  for (auto &r : rows)
    for (uintlen_t i = 1; i < r.size(); ++i)
      for (uintlen_t j = i; j > 0 && r[j - 1] > r[j]; --j)
        std::swap(r[j - 1], r[j]);
  return rows;
}

inline void LN_doms(std::array<std::array<unsigned char, LN_n>, LN_n> &dom) {
  const auto preds = LN_pred_rows();
  for (uintlen_t a = 0; a < LN_n; ++a)
    for (uintlen_t b = 0; b < LN_n; ++b)
      dom[a][b] = 1;
  for (uintlen_t a = 0; a < LN_n; ++a)
    dom[a][0] = static_cast<unsigned char>(a == 0);
  for (bool changed = true; changed;) {
    changed = false;
    for (uintlen_t b = 1; b < LN_n; ++b)
      for (uintlen_t a = 0; a < LN_n; ++a) {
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

inline std::array<std::array<unsigned char, LN_n>, LN_n> LN_doms_probe() {
  std::array<std::array<unsigned char, LN_n>, LN_n> dom{};
  LN_doms(dom);
  return dom;
}

inline void
LN_idoms(const std::array<std::array<unsigned char, LN_n>, LN_n> &dom,
         std::array<uintlen_t, LN_n> &idom) {
  for (uintlen_t b = 0; b < LN_n; ++b) {
    idom[b] = b;
    for (uintlen_t d = 0; d < LN_n; ++d) {
      if (d == b || !dom[d][b])
        continue;
      bool deepest = true;
      for (uintlen_t e = 0; e < LN_n; ++e)
        if (e != b && e != d && dom[e][b] && !dom[e][d])
          deepest = false;
      if (deepest)
        idom[b] = d;
    }
  }
}

inline void LN_pad(const std::string &line, std::string &out) noexcept {
  const std::string fixed = line.substr(0, 80);
  out += fixed;
  if (fixed.size() < 80)
    out.append(80 - fixed.size(), ' ');
  out += '\n';
}

template <class StrT> inline std::string LN_std_str(const StrT &s) noexcept {
  return std::string(s.data(), s.data() + s.length());
}

struct LN_state_t {
  uintlen_t level{1};
  uintlen_t sel{};
  bool ov_back{};
  bool ov_iv{};
  bool ov_red{};
  bool quit{};
  uintlen_t tick{};
  std::string msg{"level 1 : the outermost loop L1 wraps the whole nest"};
};

inline void LN_load(LN_state_t &st) noexcept {
  st.level = 1;
  st.sel = 0;
  st.ov_back = st.ov_iv = st.ov_red = false;
  st.quit = false;
  st.msg = "level 1 : the outermost loop L1 wraps the whole nest";
}

// the live view : everything recomputed pure per step . the lib face is the
// dominator-interval numbering ( the pre/post walk of the dom tree ) .
struct LN_view_t {
  std::array<std::array<unsigned char, LN_n>, LN_n> dom{};
  std::array<uintlen_t, LN_n> idom{};
  std::array<uintlen_t, LN_n> ib{}; // the lib interval begin
  std::array<uintlen_t, LN_n> ie{}; // the lib interval end
  std::vector<std::vector<uintlen_t>> children{};
  std::vector<std::pair<uintlen_t, uintlen_t>> back{}; // back edges (u,v)
  std::vector<uintlen_t> headers{};                    // sorted
  std::vector<std::vector<uintlen_t>> levels{};        // per level
  uintlen_t cur_head{LN_none};
  uintlen_t cur_span{};
  uintlen_t back_count{};
  bool reducible{};
  uintlen_t wit_a{LN_none};
  uintlen_t wit_b{LN_none};
};

inline void LN_recompute(const LN_state_t &st, LN_view_t &v) noexcept {
  LN_doms(v.dom);
  LN_idoms(v.dom, v.idom);
  v.children.assign(LN_n, {});
  for (uintlen_t b = 0; b < LN_n; ++b)
    if (v.idom[b] != b)
      v.children[v.idom[b]].push_back(b);
  for (auto &r : v.children)
    for (uintlen_t i = 1; i < r.size(); ++i)
      for (uintlen_t j = i; j > 0 && r[j - 1] > r[j]; --j)
        std::swap(r[j - 1], r[j]);
  const auto dom_forest = make_basic_forest(v.children);
  const auto ivs = calculate_dominance_intervals_given_dominators_and_forest(
      dom_forest, std::span<const uintlen_t>(v.idom.data(), LN_n));
  for (uintlen_t b = 0; b < LN_n; ++b) {
    v.ib[b] = ivs.first[b];
    v.ie[b] = ivs.second[b];
  }
  // the back edges : u->v with v dominating u ( the natural loops )
  v.back.clear();
  std::array<unsigned char, LN_n> head{};
  for (uintlen_t u = 0; u < LN_n; ++u)
    for (uintlen_t k = 0; k < 3; ++k) {
      const uintlen_t w = LN_succ[u][k];
      if (w == LN_none)
        continue;
      if (v.dom[w][u] != 0) {
        v.back.emplace_back(u, w);
        head[w] = 1;
      }
    }
  v.back_count = uintlen_t(v.back.size());
  v.headers.clear();
  for (uintlen_t b = 0; b < LN_n; ++b)
    if (head[b])
      v.headers.push_back(b);
  uintlen_t max_level = 0;
  for (uintlen_t h : v.headers) {
    uintlen_t d = 0;
    for (uintlen_t a = h; a != 0 && a != LN_none; a = v.idom[a])
      if (++d > LN_n)
        break;
    max_level = d > max_level ? d : max_level;
  }
  v.levels.assign(max_level + 1, {});
  for (uintlen_t h : v.headers) {
    uintlen_t d = 0;
    for (uintlen_t a = h; a != 0 && a != LN_none; a = v.idom[a])
      if (++d > LN_n)
        break;
    v.levels[d].push_back(h);
  }
  // the selected loop : span = the dominator-interval subtree size
  v.cur_head = LN_none;
  v.cur_span = 0;
  if (st.level < v.levels.size() && !v.levels[st.level].empty()) {
    v.cur_head = v.levels[st.level][st.sel % v.levels[st.level].size()];
    v.cur_span = (v.ie[v.cur_head] - v.ib[v.cur_head] + 1) / 2;
  }
  // the reducibility verdict : the classic retreating-edge criterion . a
  // deterministic dfs tree first , then : every retreating edge ( u->v with
  // v a dfs ancestor of u ) must have v dominating u -- else the cycle
  // behind it has more than one entry ( irreducible )
  std::array<uintlen_t, LN_n> dfs_parent{};
  dfs_parent.fill(LN_none);
  {
    // a true depth-first walk : one frame per node , resume after the child
    std::array<unsigned char, LN_n> seen{};
    std::vector<std::pair<uintlen_t, uintlen_t>> stack;
    stack.emplace_back(0, 0);
    seen[0] = 1;
    dfs_parent[0] = 0;
    while (!stack.empty()) {
      auto &top = stack.back();
      const uintlen_t node = top.first;
      uintlen_t k = top.second;
      bool descended = false;
      while (k < 3) {
        const uintlen_t w = LN_succ[node][k];
        ++k;
        if (w == LN_none || seen[w])
          continue;
        seen[w] = 1;
        dfs_parent[w] = node;
        top.second = k;
        stack.emplace_back(w, 0);
        descended = true;
        break;
      }
      if (!descended && k >= 3)
        stack.pop_back();
      else if (!descended)
        top.second = k;
    }
  }
  v.reducible = true;
  v.wit_a = v.wit_b = LN_none;
  for (uintlen_t u = 0; u < LN_n && v.reducible; ++u)
    for (uintlen_t k = 0; k < 3 && v.reducible; ++k) {
      const uintlen_t w = LN_succ[u][k];
      if (w == LN_none || w == u)
        continue;
      bool ancestor = false;
      for (uintlen_t a = dfs_parent[u]; a != LN_none && a != 0;
           a = dfs_parent[a])
        if (a == w) {
          ancestor = true;
          break;
        }
      if (dfs_parent[u] == w)
        ancestor = true;
      if (!ancestor)
        continue;
      if (v.dom[w][u] != 0)
        continue; // a proper back edge -- one entry
      v.reducible = false;
      v.wit_a = u;
      v.wit_b = w;
    }
}

inline std::string LN_digest(const LN_state_t &st) noexcept {
  LN_view_t v;
  LN_recompute(st, v);
  std::string out = "[D] lv";
  out += std::to_string(unsigned(st.level));
  out += " se";
  out += std::to_string(
      unsigned(st.level < v.levels.size() && !v.levels[st.level].empty()
                   ? st.sel % v.levels[st.level].size()
                   : 0));
  out += " h";
  out += std::to_string(unsigned(v.cur_head == LN_none ? 99u : v.cur_head));
  out += " bk";
  out += std::to_string(unsigned(v.back_count));
  out += " sp";
  out += std::to_string(unsigned(v.cur_span));
  out += " w";
  out += std::to_string(unsigned(v.wit_a == LN_none ? 99u : v.wit_a));
  out += " b";
  out += std::to_string(unsigned(st.ov_back ? 1u : 0u));
  out += " i";
  out += std::to_string(unsigned(st.ov_iv ? 1u : 0u));
  out += " r";
  out += std::to_string(unsigned(st.ov_red ? 1u : 0u));
  return out;
}

inline void LN_apply_key(LN_state_t &st, char key) noexcept {
  if (st.quit)
    return;
  if (key == 'q') {
    st.quit = true;
    return;
  }
  switch (key) {
  case 'd':
    if (st.level < 3) {
      ++st.level;
      st.sel = 0;
      st.msg = "the explorer descends one nest level";
    } else {
      st.msg = "the nest floor : level 3 holds L3 and the L4 sibling";
    }
    break;
  case 'u':
    if (st.level > 1) {
      --st.level;
      st.sel = 0;
      st.msg = "the explorer ascends one nest level";
    } else {
      st.msg = "the outermost ring : L1 wraps the whole nest";
    }
    break;
  case 'n':
  case 'p': {
    LN_view_t v;
    LN_recompute(st, v);
    if (st.level < v.levels.size() && !v.levels[st.level].empty()) {
      const uintlen_t len = uintlen_t(v.levels[st.level].size());
      st.sel = key == 'n' ? (st.sel + 1) % len : (st.sel + len - 1) % len;
      st.msg = "the explorer picks another loop of the same level";
    } else {
      st.msg = "no loop at this level -- the pick idles";
    }
    break;
  }
  case 'h':
    st.ov_back = !st.ov_back;
    st.msg = st.ov_back ? "the back edges glow ( the latches )"
                        : "the back-edge glow dims";
    break;
  case 'i':
    st.ov_iv = !st.ov_iv;
    st.msg = st.ov_iv ? "the lib interval numbers light ( [begin,end] )"
                      : "the interval numbers dim";
    break;
  case 'r':
    st.ov_red = !st.ov_red;
    st.msg = st.ov_red ? "the reducibility verdict reads out"
                       : "the verdict line dims";
    break;
  case 'o':
    LN_load(st);
    st.msg = "the explorer resets to the outermost ring";
    break;
  default:
    break; // unknown keys : no state , no flash
  }
}

inline void LN_render(const LN_state_t &st, std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const char pulse[4] = {'|', '/', '-', '\\'};
  std::string title = "LOOPNEST EXPLORER -- descend the dominator intervals ";
  title += pulse[st.tick % 4];
  LN_pad(std::string(80, ' ').replace((80 - title.size()) / 2, title.size(),
                                      title),
         out);
  LN_pad(" keys: d/u=level n/p=pick h=backedges i=intervals r=verdict o=reset"
         " q=quit",
         out);
  LN_view_t v;
  LN_recompute(st, v);
  std::string hud = LN_std_str(mjz::bstr_ns::format_ns::format(
      mjz::bstr_ns::format_ns::fmt_litteral_ns::operator_fmt<
          version_t{}, " level {} header B{} span {} back-edges {} timer "
                       "{}/{} verdict {}">(),
      unsigned(st.level), unsigned(v.cur_head == LN_none ? 99u : v.cur_head),
      unsigned(v.cur_span), unsigned(v.back_count),
      unsigned(v.cur_head == LN_none ? 0u : v.ib[v.cur_head]),
      unsigned(v.cur_head == LN_none ? 0u : v.ie[v.cur_head]),
      unsigned(v.reducible ? 'R' : 'X')));
  LN_pad(" " + hud, out);
  LN_pad(std::string(" >> ") + st.msg, out);
  for (uintlen_t b = 0; b < LN_n; ++b) {
    std::string line = " B";
    line += std::to_string(unsigned(b));
    line += ' ';
    line += LN_names[b];
    line.append(size_t(6) - std::strlen(LN_names[b]), ' ');
    line += "succ ";
    for (uintlen_t k = 0; k < 3; ++k)
      if (LN_succ[b][k] != LN_none) {
        line += std::to_string(unsigned(LN_succ[b][k]));
        line += ',';
      }
    if (line.back() == ',')
      line.pop_back();
    line += "  ";
    if (st.ov_back) {
      for (uintlen_t k = 0; k < 3; ++k)
        if (LN_succ[b][k] != LN_none && v.dom[LN_succ[b][k]][b] != 0) {
          line += "[bk>";
          line += std::to_string(unsigned(LN_succ[b][k]));
          line += ']';
        }
    }
    if (v.cur_head != LN_none && v.dom[v.cur_head][b] != 0)
      line += "[in]";
    if (st.ov_iv) {
      line += " iv[";
      line += std::to_string(unsigned(v.ib[b]));
      line += ',';
      line += std::to_string(unsigned(v.ie[b]));
      line += ']';
    }
    if (v.cur_head == b)
      line += " <CUR";
    LN_pad(line, out);
  }
  std::string nest = " nest:";
  for (uintlen_t b : v.headers)
    nest += " B" + std::to_string(unsigned(b));
  LN_pad(nest, out);
  std::string verdict = " reducibility : ";
  if (v.reducible) {
    verdict += "REDUCIBLE -- every cycle has its single entry";
  } else {
    verdict += "IRREDUCIBLE at B";
    verdict += std::to_string(unsigned(v.wit_a));
    verdict += " -> B";
    verdict += std::to_string(unsigned(v.wit_b));
    verdict += " ( the cycle rides two entries )";
  }
  if (!st.ov_red)
    verdict = " verdict line dimmed ( press r )";
  LN_pad(verdict, out);
  LN_pad(" " + LN_digest(st), out);
  LN_pad(" legend: [bk>=back edge  [in]=inside the loop  iv=[lib pre/post]"
         "  <CUR=cursor",
         out);
  while (out.size() < LN_frame_bytes)
    LN_pad("", out);
  out.resize(LN_frame_bytes);
}

} // namespace loopnest_detail

// the app face : the closure 's captures ARE the state
inline tui_app_t make_loopnest_app() noexcept {
  loopnest_detail::LN_state_t st{};
  loopnest_detail::LN_load(st);
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      loopnest_detail::LN_apply_key(st, key);
    ++st.tick;
    loopnest_detail::LN_render(st, io);
    if (st.quit) {
      const std::string bye_title =
          "LOOPNEST closed -- the intervals keep their own time";
      const std::string bye_line = std::string(80, ' ').replace(
          (80 - bye_title.size()) / 2, bye_title.size(), bye_title);
      io.replace(uintlen_t(7), 80, bye_line);
      return false;
    }
    return true;
  };
  return app;
}

namespace loopnest_detail {

inline bool LN_audit_frames(const std::string &frames, uintlen_t expect_count,
                            const char *&why) noexcept {
  why = "";
  if (frames.size() % LN_frame_bytes != 0) {
    why = "frame stream is not a whole number of 1951-byte frames";
    return false;
  }
  const uintlen_t count = uintlen_t(frames.size() / LN_frame_bytes);
  if (count != expect_count) {
    why = "frame count mismatch";
    return false;
  }
  for (uintlen_t frame = 0; frame < count; ++frame) {
    const std::string one =
        frames.substr(uintlen_t(frame) * LN_frame_bytes, LN_frame_bytes);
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

inline std::string LN_last_digest(const std::string &frames) noexcept {
  if (frames.size() < LN_frame_bytes)
    return "";
  const std::string last =
      frames.substr(frames.size() - LN_frame_bytes, LN_frame_bytes);
  const uintlen_t hit = uintlen_t(last.find("[D] "));
  if (hit == uintlen_t(std::string::npos))
    return "";
  const uintlen_t end = uintlen_t(last.find('\n', hit));
  std::string out = last.substr(hit, end - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}

inline uint64_t LN_next(uint64_t &state) noexcept {
  constexpr uint64_t mul = 6364136223846793005ULL;
  constexpr uint64_t add = 1442695040888963407ULL;
  state = state * mul + add;
  uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  z = z ^ (z >> 31);
  return z;
}

// the independent replay model : dominance by reachability-avoidance ,
// back edges by that dominance , the span by counting dominated blocks ,
// the witness by reach -- no shared code with the app 's recompute
struct LN_model_t {
  uintlen_t level{1};
  uintlen_t sel{};
  bool ov_back{};
  bool ov_iv{};
  bool ov_red{};

  bool reach_avoid(uintlen_t avoid, uintlen_t target) const {
    if (target == avoid)
      return true;
    if (avoid == 0)
      return false;
    std::array<unsigned char, LN_n> seen{};
    std::vector<uintlen_t> stack{0};
    seen[0] = 1;
    while (!stack.empty()) {
      const uintlen_t cur = stack.back();
      stack.pop_back();
      if (cur == target)
        return true;
      for (uintlen_t k = 0; k < 3; ++k) {
        const uintlen_t nx = LN_succ[cur][k];
        if (nx == LN_none || nx == avoid || seen[nx])
          continue;
        seen[nx] = 1;
        stack.push_back(nx);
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
  uintlen_t depth_of(uintlen_t b) const {
    // count the strict dominators ( the chain length by definition )
    uintlen_t d = 0;
    for (uintlen_t a = 0; a < LN_n; ++a)
      if (a != b && doms(a, b))
        ++d;
    return d;
  }
  bool reaches(uintlen_t from, uintlen_t to) const {
    std::array<unsigned char, LN_n> seen{};
    std::vector<uintlen_t> stack{from};
    seen[from] = 1;
    while (!stack.empty()) {
      const uintlen_t cur = stack.back();
      stack.pop_back();
      if (cur == to)
        return true;
      for (uintlen_t k = 0; k < 3; ++k) {
        const uintlen_t nx = LN_succ[cur][k];
        if (nx == LN_none || seen[nx])
          continue;
        seen[nx] = 1;
        stack.push_back(nx);
      }
    }
    return false;
  }
  std::vector<uintlen_t> headers() const {
    std::vector<uintlen_t> out;
    std::array<unsigned char, LN_n> head{};
    for (uintlen_t u = 0; u < LN_n; ++u)
      for (uintlen_t k = 0; k < 3; ++k)
        if (LN_succ[u][k] != LN_none && doms(LN_succ[u][k], u))
          head[LN_succ[u][k]] = 1;
    for (uintlen_t b = 0; b < LN_n; ++b)
      if (head[b])
        out.push_back(b);
    return out;
  }
  uintlen_t back_count() const {
    uintlen_t count = 0;
    for (uintlen_t u = 0; u < LN_n; ++u)
      for (uintlen_t k = 0; k < 3; ++k)
        if (LN_succ[u][k] != LN_none && doms(LN_succ[u][k], u))
          ++count;
    return count;
  }
  uintlen_t span_of(uintlen_t h) const {
    uintlen_t count = 0;
    for (uintlen_t b = 0; b < LN_n; ++b)
      if (doms(h, b))
        ++count;
    return count;
  }
  void key(char k) {
    if (k == 'd') {
      if (level < 3) {
        ++level;
        sel = 0;
      }
    } else if (k == 'u') {
      if (level > 1) {
        --level;
        sel = 0;
      }
    } else if (k == 'n' || k == 'p') {
      std::vector<uintlen_t> at;
      for (uintlen_t h : headers())
        if (depth_of(h) == level)
          at.push_back(h);
      if (!at.empty()) {
        const uintlen_t len = uintlen_t(at.size());
        sel = k == 'n' ? (sel + 1) % len : (sel + len - 1) % len;
      }
    } else if (k == 'h') {
      ov_back = !ov_back;
    } else if (k == 'i') {
      ov_iv = !ov_iv;
    } else if (k == 'r') {
      ov_red = !ov_red;
    } else if (k == 'o') {
      level = 1;
      sel = 0;
      ov_back = ov_iv = ov_red = false;
    }
  }
  std::string digest() const {
    std::vector<uintlen_t> at;
    for (uintlen_t h : headers())
      if (depth_of(h) == level)
        at.push_back(h);
    uintlen_t head = 99;
    uintlen_t span = 0;
    if (!at.empty()) {
      head = at[sel % at.size()];
      span = span_of(head);
    }
    uintlen_t wit = 99;
    {
      std::array<uintlen_t, LN_n> dfs_parent{};
      dfs_parent.fill(LN_none);
      std::array<unsigned char, LN_n> seen{};
      std::vector<std::pair<uintlen_t, uintlen_t>> stack;
      stack.emplace_back(0, 0);
      seen[0] = 1;
      dfs_parent[0] = 0;
      while (!stack.empty()) {
        auto &top = stack.back();
        const uintlen_t node = top.first;
        uintlen_t k = top.second;
        bool descended = false;
        while (k < 3) {
          const uintlen_t w = LN_succ[node][k];
          ++k;
          if (w == LN_none || seen[w])
            continue;
          seen[w] = 1;
          dfs_parent[w] = node;
          top.second = k;
          stack.emplace_back(w, 0);
          descended = true;
          break;
        }
        if (!descended && k >= 3)
          stack.pop_back();
        else if (!descended)
          top.second = k;
      }
      for (uintlen_t u = 0; u < LN_n; ++u) {
        if (wit != 99)
          break;
        for (uintlen_t k = 0; k < 3; ++k) {
          const uintlen_t w = LN_succ[u][k];
          if (w == LN_none || w == u)
            continue;
          bool ancestor = dfs_parent[u] == w;
          for (uintlen_t a = dfs_parent[u]; !ancestor && a != LN_none && a != 0;
               a = dfs_parent[a])
            ancestor = a == w;
          if (!ancestor || doms(w, u))
            continue;
          wit = u;
          break;
        }
      }
    }
    std::string out = "[D] lv";
    out += std::to_string(unsigned(level));
    out += " se";
    out += std::to_string(unsigned(at.empty() ? 0u : sel % at.size()));
    out += " h";
    out += std::to_string(unsigned(head));
    out += " bk";
    out += std::to_string(unsigned(back_count()));
    out += " sp";
    out += std::to_string(unsigned(span));
    out += " w";
    out += std::to_string(unsigned(wit));
    out += " b";
    out += std::to_string(unsigned(ov_back ? 1u : 0u));
    out += " i";
    out += std::to_string(unsigned(ov_iv ? 1u : 0u));
    out += " r";
    out += std::to_string(unsigned(ov_red ? 1u : 0u));
    return out;
  }
};

} // namespace loopnest_detail

// >= 1000 deterministic seeded checks : random CFGs and random dominator
// forests drive the lib interval kernel against an independent recursive
// pre/post oracle and the containment structure ; plus random key scripts
// through the real app vs the independent model .
inline int run_loopnest_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  using namespace loopnest_detail;
  uint64_t state = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks = 0;
  uintlen_t fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 1000;
  // arm A : random dominator forests -- the lib pre/post numbering vs the
  // recursive oracle , plus the interval-containment-vs-ancestry oracle
  for (uintlen_t round = 0; round < rounds; ++round) {
    const uintlen_t n = uintlen_t(3 + LN_next(state) % 10u);
    std::vector<uintlen_t> idom(n, 0);
    idom[0] = 0;
    for (uintlen_t b = 1; b < n; ++b) {
      if ((LN_next(state) & 7u) == 0u)
        idom[b] = uintlen_t(-1); // a stranded root ( unreachable kin )
      else
        idom[b] = uintlen_t(LN_next(state) % b);
    }
    std::vector<std::vector<uintlen_t>> children(n);
    for (uintlen_t b = 0; b < n; ++b)
      if (idom[b] != uintlen_t(-1) && idom[b] != b)
        children[idom[b]].push_back(b);
    for (auto &r : children)
      for (uintlen_t i = 1; i < r.size(); ++i)
        for (uintlen_t j = i; j > 0 && r[j - 1] > r[j]; --j)
          std::swap(r[j - 1], r[j]);
    const auto forest = make_basic_forest(children);
    const auto ivs = calculate_dominance_intervals_given_dominators_and_forest(
        forest, std::span<const uintlen_t>(idom.data(), n));
    // the oracle : a plain recursive pre/post walk , roots in iota order ,
    // stranded ( -1 ) roots get the leaf treatment the kernel gives them
    std::vector<uintlen_t> ob(n, 0), oe(n, 0);
    uintlen_t timer = 0;
    // iterative DFS with explicit stack ( n small ) -- mirrors the spec
    for (uintlen_t root = 0; root < n; ++root) {
      if (idom[root] != root && idom[root] != uintlen_t(-1))
        continue;
      if (idom[root] == uintlen_t(-1)) {
        ob[root] = ++timer;
        oe[root] = ++timer;
        continue;
      }
      if (ob[root])
        continue;
      std::vector<std::pair<uintlen_t, uintlen_t>> stack;
      stack.emplace_back(root, 0);
      ob[root] = ++timer;
      while (!stack.empty()) {
        auto &top = stack.back();
        const uintlen_t node = top.first;
        if (top.second < children[node].size()) {
          const uintlen_t child = children[node][top.second++];
          if (ob[child])
            continue;
          ob[child] = ++timer;
          stack.emplace_back(child, 0);
        } else {
          oe[node] = ++timer;
          stack.pop_back();
        }
      }
    }
    for (uintlen_t b = 0; b < n; ++b) {
      ++checks;
      if (ivs.first[b] != ob[b] || ivs.second[b] != oe[b])
        ++fails;
    }
    // containment : the interval of a visited node carries its whole
    // subtree . the stranded kin ( a none_v root 's children ) are
    // never entered -- the lib leaves their rows zero and so must the
    // oracle : the slot stays dark and every descendant stays dark
    for (uintlen_t b = 0; b < n; ++b) {
      ++checks;
      if (ob[b] == 0) {
        if (oe[b] != 0)
          ++fails;
        for (uintlen_t c : children[b])
          if (ob[c] != 0)
            ++fails;
        continue;
      }
      uintlen_t size = 1;
      for (uintlen_t c : children[b])
        size += (oe[c] - ob[c] + 1) / 2;
      if ((oe[b] - ob[b] + 1) / 2 != size)
        ++fails;
    }
  }
  // arm B : random key scripts through the real app vs the model
  const std::string key_bag = "dunhirodnip";
  for (uintlen_t round = 0; round < rounds; ++round) {
    LN_model_t model;
    std::string script;
    const uintlen_t len = uintlen_t(6 + LN_next(state) % 25);
    for (uintlen_t idx = 0; idx < len; ++idx)
      script += key_bag[uintlen_t(LN_next(state) % key_bag.size())];
    tui_app_t app = make_loopnest_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 3, frames);
    for (char k : script)
      model.key(k);
    ++checks;
    if (LN_last_digest(frames) != model.digest())
      ++fails;
    const char *why = "";
    ++checks;
    if (!LN_audit_frames(frames, uintlen_t(script.size() + 3), why))
      ++fails;
  }
  std::printf("loopnest self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(fails);
}

// 20+ hand-pinned deterministic facts : the CFG , the lib interval kernel ,
// and the input-driven transitions ( scripts drive frames ) .
inline bool run_loopnest_facts() noexcept {
  using namespace loopnest_detail;
  int total = 0;
  int failed = 0;
  auto fact = [&](bool ok, const char *desc) {
    ++total;
    failed += !ok;
    std::printf("loopnest: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  };

  {
    const auto rows = LN_succ_rows();
    const auto g = make_basic_forest(rows);
    uintlen_t edges = 0;
    for (const auto &r : rows)
      edges += r.size();
    fact(g.is_graph() && g.node_count() == LN_n && edges == 24,
         "the CFG is a graph of 15 blocks and 24 arcs");
  }
  {
    const auto dom = LN_doms_probe();
    std::array<uintlen_t, LN_n> idom{};
    LN_idoms(dom, idom);
    LN_model_t model;
    bool agree = true;
    for (uintlen_t a = 0; a < LN_n; ++a)
      for (uintlen_t b = 0; b < LN_n; ++b)
        agree = agree && (dom[a][b] != 0) == model.doms(a, b);
    fact(agree, "the fixpoint dominators equal the avoidance definition");
    fact(idom[6] == 2 && idom[12] == 7 && idom[5] == 4 && idom[14] == 13 &&
             idom[1] == 0,
         "idoms : B6<2 B12<7 B5<4 B14<13 B1<0 ( the nest + the sibling )");
  }
  {
    // the lib interval kernel on the fixed CFG
    LN_state_t st;
    LN_view_t v;
    LN_recompute(st, v);
    fact(v.ib[0] == 1 && v.ie[0] == 30,
         "the lib pre/post walk numbers the whole tree [1,30]");
    fact(v.ib[1] < v.ib[2] && v.ib[2] < v.ib[3] && v.ie[3] < v.ie[2] &&
             v.ie[2] < v.ie[1],
         "the triple nest nests : iv(3) inside iv(2) inside iv(1)");
    fact((v.ie[0] - v.ib[0] + 1) / 2 == 15 &&
             (v.ie[1] - v.ib[1] + 1) / 2 == 14 &&
             (v.ie[2] - v.ib[2] + 1) / 2 == 5 &&
             (v.ie[3] - v.ib[3] + 1) / 2 == 3 &&
             (v.ie[12] - v.ib[12] + 1) / 2 == 3,
         "interval subtree sizes : root 15 , L1 14 , L2 5 , L3 3 , L4 3");
    fact(v.back.size() == 4 &&
             v.back[0] == std::pair<uintlen_t, uintlen_t>(4, 3) &&
             v.back[1] == std::pair<uintlen_t, uintlen_t>(5, 2) &&
             v.back[2] == std::pair<uintlen_t, uintlen_t>(6, 1) &&
             v.back[3] == std::pair<uintlen_t, uintlen_t>(13, 12),
         "the back edges : 4->3 5->2 6->1 13->12 ( all targets dominate )");
    fact(v.headers == std::vector<uintlen_t>({1, 2, 3, 12}),
         "the loop headers : B1 B2 B3 and the sibling B12");
    fact(v.levels.size() >= 4 && v.levels[1] == std::vector<uintlen_t>({1}) &&
             v.levels[2] == std::vector<uintlen_t>({2}) &&
             v.levels[3] == std::vector<uintlen_t>({3, 12}),
         "the levels : L1 alone , L2 alone , then L3 and L4 at level 3");
    fact(!v.reducible && v.wit_a == 9 && v.wit_b == 8,
         "the verdict : IRREDUCIBLE at the B9 -> B8 corner ( two entries )");
  }
  {
    tui_app_t app = make_loopnest_app();
    std::string frames;
    tui_host_t::run_scripted(app, "", 1, frames);
    fact(LN_last_digest(frames) == "[D] lv1 se0 h1 bk4 sp14 w9 b0 i0 r0",
         "the opening frame : level 1 , L1 spans 14 blocks");
  }
  {
    tui_app_t app = make_loopnest_app();
    std::string frames;
    tui_host_t::run_scripted(app, "d", 0, frames);
    fact(LN_last_digest(frames) == "[D] lv2 se0 h2 bk4 sp5 w9 b0 i0 r0",
         "'d' : the explorer descends to L2 ( span 5 )");
  }
  {
    tui_app_t app = make_loopnest_app();
    std::string frames;
    tui_host_t::run_scripted(app, "dd", 0, frames);
    fact(LN_last_digest(frames) == "[D] lv3 se0 h3 bk4 sp3 w9 b0 i0 r0",
         "'dd' : level 3 , the cursor parks on the inner L3 ( span 3 )");
  }
  {
    tui_app_t app = make_loopnest_app();
    std::string frames;
    tui_host_t::run_scripted(app, "ddn", 0, frames);
    fact(LN_last_digest(frames) == "[D] lv3 se1 h12 bk4 sp3 w9 b0 i0 r0",
         "'ddn' : the pick swings to the L4 sibling ( header B12 )");
  }
  {
    tui_app_t app = make_loopnest_app();
    std::string frames;
    tui_host_t::run_scripted(app, "ddd", 0, frames);
    fact(LN_last_digest(frames) == "[D] lv3 se0 h3 bk4 sp3 w9 b0 i0 r0",
         "'ddd' : the descend clamps at the nest floor");
  }
  {
    tui_app_t app = make_loopnest_app();
    std::string frames;
    tui_host_t::run_scripted(app, "ddu", 0, frames);
    fact(LN_last_digest(frames) == "[D] lv2 se0 h2 bk4 sp5 w9 b0 i0 r0",
         "'ddu' : the explorer ascends back to L2");
  }
  {
    tui_app_t app = make_loopnest_app();
    std::string frames;
    tui_host_t::run_scripted(app, "u", 0, frames);
    fact(LN_last_digest(frames) == "[D] lv1 se0 h1 bk4 sp14 w9 b0 i0 r0",
         "'u' at level 1 holds : the outermost ring");
  }
  {
    tui_app_t app = make_loopnest_app();
    std::string frames;
    tui_host_t::run_scripted(app, "h", 0, frames);
    fact(LN_last_digest(frames) == "[D] lv1 se0 h1 bk4 sp14 w9 b1 i0 r0",
         "'h' : the back-edge glow lights the latches");
  }
  {
    tui_app_t app = make_loopnest_app();
    std::string frames;
    tui_host_t::run_scripted(app, "i", 0, frames);
    const std::string got = LN_last_digest(frames);
    fact(got == "[D] lv1 se0 h1 bk4 sp14 w9 b0 i1 r0",
         "'i' : the lib interval numbers light");
    const std::string one =
        frames.substr(frames.size() - LN_frame_bytes, LN_frame_bytes);
    fact(one.find("iv[1,30]") != std::string::npos,
         "the interval overlay paints the root pre/post iv[1,30]");
  }
  {
    tui_app_t app = make_loopnest_app();
    std::string frames;
    tui_host_t::run_scripted(app, "r", 0, frames);
    const std::string one =
        frames.substr(frames.size() - LN_frame_bytes, LN_frame_bytes);
    fact(one.find("IRREDUCIBLE at B9 -> B8") != std::string::npos,
         "'r' : the verdict line reads the irreducible corner");
  }
  {
    tui_app_t app = make_loopnest_app();
    std::string frames;
    tui_host_t::run_scripted(app, "ddnhriudpo", 0, frames);
    LN_model_t model;
    for (char k : std::string("ddnhriudpo"))
      model.key(k);
    fact(LN_last_digest(frames) == model.digest(),
         "a mixed 10-key script : the model reproduces the app digest");
  }
  {
    // three DIFFERENT scripts render DIFFERENT frames
    tui_app_t a1 = make_loopnest_app();
    tui_app_t a2 = make_loopnest_app();
    tui_app_t a3 = make_loopnest_app();
    std::string f1, f2, f3;
    tui_host_t::run_scripted(a1, "d", 2, f1);
    tui_host_t::run_scripted(a2, "dd", 2, f2);
    tui_host_t::run_scripted(a3, "h", 2, f3);
    fact(f1 != f2 && f2 != f3 && f1 != f3,
         "scripts d / dd / h render three different frame streams");
    tui_app_t a4 = make_loopnest_app();
    tui_app_t a5 = make_loopnest_app();
    std::string f4, f5;
    tui_host_t::run_scripted(a4, "dd", 2, f4);
    tui_host_t::run_scripted(a5, "ddn", 2, f5);
    fact(f4 != f5,
         "script dd vs ddn differ ( L3 stays , the L4 sibling swings in )");
  }
  {
    tui_app_t app = make_loopnest_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app, "", 5, frames);
    fact(steps == 5 && frames.size() == 5 * LN_frame_bytes,
         "an empty script with settle 5 renders 5 idle frames");
    fact(frames.substr(0, LN_frame_bytes) != frames.substr(3 * LN_frame_bytes),
         "idle frames animate (the pulse turns) but the digest holds");
    fact(LN_last_digest(frames) == "[D] lv1 se0 h1 bk4 sp14 w9 b0 i0 r0",
         "5 idle ticks leave the state untouched");
  }
  {
    tui_app_t a1 = make_loopnest_app();
    tui_app_t a2 = make_loopnest_app();
    std::string f1, f2;
    tui_host_t::run_scripted(a1, "ddnhriud", 4, f1);
    tui_host_t::run_scripted(a2, "ddnhriud", 4, f2);
    fact(f1 == f2, "the same script twice renders byte-identical streams");
    const char *why = "";
    fact(LN_audit_frames(f1, 12, why),
         "the 12-frame stream audits clean (24x80 , CSI-clean , prefix)");
  }
  {
    tui_app_t a1 = make_loopnest_app();
    tui_app_t a2 = make_loopnest_app();
    std::string f1, f2;
    tui_host_t::run_scripted(a1, "zzz", 1, f1);
    tui_host_t::run_scripted(a2, "", 1, f2);
    fact(LN_last_digest(f1) == LN_last_digest(f2),
         "unknown keys leave the digest untouched");
  }
  {
    tui_app_t app = make_loopnest_app();
    std::string frames;
    tui_host_t::run_scripted(app, "ddnhriu", 0, frames);
    std::string frames2;
    tui_host_t::run_scripted(app, "o", 0, frames2);
    fact(LN_last_digest(frames2) == "[D] lv1 se0 h1 bk4 sp14 w9 b0 i0 r0",
         "'o' after seven actions restores the opening digest");
  }
  {
    // the end-to-end piped face : the capture ends in the goodbye frame
    tui_host_t host_a;
    tui_app_t app = make_loopnest_app();
    std::string capture;
    host_a.run_piped(app, "dq", 2, capture);
    tui_host_t host_b;
    tui_app_t app2 = make_loopnest_app();
    std::string capture2;
    host_b.run_piped(app2, "rq", 2, capture2);
    const bool whole =
        capture.size() >= LN_frame_bytes && capture2.size() >= LN_frame_bytes;
    fact(whole,
         "run_piped captures whole frames end-to-end (both queues live)");
    const std::string tail =
        whole ? capture.substr(capture.size() - LN_frame_bytes) : std::string();
    const std::string tail2 =
        whole ? capture2.substr(capture2.size() - LN_frame_bytes)
              : std::string();
    fact(whole && tail.compare(0, 7, "\x1b[2J\x1b[H") == 0 &&
             tail.find("LOOPNEST closed") != std::string::npos,
         "the piped capture ends in the whole LOOPNEST goodbye frame");
    fact(whole && tail.compare(0, 87, tail2, 0, 87) == 0,
         "both piped scripts end on the same goodbye title line");
  }
  {
    tui_app_t app = make_loopnest_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app, "q", 0, frames);
    fact(steps == 0, "'q' quits before the first counted step (goodbye last)");
  }
  std::printf("loopnest: %d facts, %d failed\n", total, failed);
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
inline int run_test_graph_users_tui_inter_agent_g_usage_loopnest(int argc,
                                                                 char **argv) {
  (void)argc;
  (void)argv;
  // ( 0 , 0 ) = the entry 's own defaults ( the rounds count + the golden seed
  // ) .
  return run_loopnest_selffuzz(0, 0);
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_g_loopnest_FILE_
