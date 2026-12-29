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
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_g_phiwalk_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_g_phiwalk_FILE_
#include "../../../../../byte_str/formatting/format.hpp"
#include "../../../../idf.hpp"
#include "../../../tui_host.hpp"

// DEBUGGER-THEATER project 3 -- PHIWALK ( agent_g , the idf family ) : a
// phi-node inspector . the stage is a 13-block CFG whose branches stack
// three joins deep ( B1/B2 into B4 , B5/B6 into B7 , the B10 loop join ) .
// the def sites are the scenery and the keys switch them : 'a' defs only at
// entry ( no phi anywhere ) , 'b' defs at B3 and B6 ( phis at B4 and B7 ) ,
// 'c' defs inside the loop ( the loop-head phi at B10 ) , 'd' mixes a
// branch def with the loop def . EVERY recompute re-runs the lib faces --
// calculate_dominance_frontiers_given_dominators builds the frontier
// forest , calculate_iterated_dominance_frontiers... replays the phi
// placement -- and n/p walk the replayed phi list , f/i light the direct
// frontier and the iterated phi glow . the state rides the closure 's
// captures ( cause : the keys ; effect : the frame ) .
namespace mjz::graph_ns::test_ns {
namespace phiwalk_detail {

using namespace mjz;
using namespace mjz::graph_ns;

inline constexpr uintlen_t PW_n = 13;
inline constexpr uintlen_t PW_none = uintlen_t(-1);
inline constexpr uintlen_t PW_frame_bytes = uintlen_t(7 + 24 * 81);
inline constexpr uintlen_t PW_succ[PW_n][2] = {{1, 2},
                                               {3, 4},
                                               {4, PW_none},
                                               {4, PW_none},
                                               {5, 6},
                                               {7, PW_none},
                                               {7, PW_none},
                                               {8, 9},
                                               {10, PW_none},
                                               {10, PW_none},
                                               {11, 12},
                                               {10, PW_none},
                                               {PW_none, PW_none}};
inline const char *PW_names[PW_n] = {
    "entry", "left",  "right", "left2", "join1", "pathA", "pathB",
    "join2", "brOne", "brTwo", "ljoin", "back",  "exit"};

inline std::vector<std::vector<uintlen_t>> PW_succ_rows() noexcept {
  std::vector<std::vector<uintlen_t>> rows(PW_n);
  for (uintlen_t b = 0; b < PW_n; ++b)
    for (uintlen_t k = 0; k < 2; ++k)
      if (PW_succ[b][k] != PW_none)
        rows[b].push_back(PW_succ[b][k]);
  return rows;
}

inline std::vector<std::vector<uintlen_t>> PW_pred_rows() noexcept {
  std::vector<std::vector<uintlen_t>> rows(PW_n);
  for (uintlen_t b = 0; b < PW_n; ++b)
    for (uintlen_t k = 0; k < 2; ++k)
      if (PW_succ[b][k] != PW_none)
        rows[PW_succ[b][k]].push_back(b);
  for (auto &r : rows)
    for (uintlen_t i = 1; i < r.size(); ++i)
      for (uintlen_t j = i; j > 0 && r[j - 1] > r[j]; --j)
        std::swap(r[j - 1], r[j]);
  return rows;
}

inline std::vector<uintlen_t> PW_defs(uintlen_t scenario) noexcept {
  if (scenario == 0)
    return std::vector<uintlen_t>{0};
  if (scenario == 1)
    return std::vector<uintlen_t>{3, 6};
  if (scenario == 2)
    return std::vector<uintlen_t>{11};
  return std::vector<uintlen_t>{1, 11};
}

inline const char *PW_scn_char(uintlen_t scenario) noexcept {
  static const char ch[4] = {'a', 'b', 'c', 'd'};
  return &ch[scenario % 4];
}

inline void PW_doms(std::array<std::array<unsigned char, PW_n>, PW_n> &dom) {
  const auto preds = PW_pred_rows();
  for (uintlen_t a = 0; a < PW_n; ++a)
    for (uintlen_t b = 0; b < PW_n; ++b)
      dom[a][b] = 1;
  for (uintlen_t a = 0; a < PW_n; ++a)
    dom[a][0] = static_cast<unsigned char>(a == 0);
  for (bool changed = true; changed;) {
    changed = false;
    for (uintlen_t b = 1; b < PW_n; ++b)
      for (uintlen_t a = 0; a < PW_n; ++a) {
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

inline std::array<std::array<unsigned char, PW_n>, PW_n> PW_doms_probe() {
  std::array<std::array<unsigned char, PW_n>, PW_n> dom{};
  PW_doms(dom);
  return dom;
}

inline void PW_pad(const std::string &line, std::string &out) noexcept {
  const std::string fixed = line.substr(0, 80);
  out += fixed;
  if (fixed.size() < 80)
    out.append(80 - fixed.size(), ' ');
  out += '\n';
}

template <class StrT> inline std::string PW_std_str(const StrT &s) noexcept {
  return std::string(s.data(), s.data() + s.length());
}

struct PW_state_t {
  uintlen_t scenario{};
  uintlen_t cursor{};
  bool ov_df{};
  bool ov_idf{};
  bool quit{};
  uintlen_t tick{};
  std::string msg{"scenario a : the def at entry needs no phi anywhere"};
};

inline void PW_load(PW_state_t &st) noexcept {
  st.scenario = 0;
  st.cursor = 0;
  st.ov_df = st.ov_idf = false;
  st.quit = false;
  st.msg = "scenario a : the def at entry needs no phi anywhere";
}

// the live view : the lib faces re-run per step
struct PW_view_t {
  std::array<std::array<unsigned char, PW_n>, PW_n> dom{};
  std::array<uintlen_t, PW_n> idom{};
  std::vector<uintlen_t> defs{};
  std::vector<std::vector<uintlen_t>> df{}; // the lib frontier rows
  std::vector<uintlen_t> df_union{};        // direct frontier union
  std::vector<uintlen_t> phis{};            // the lib IDF : the phis
};

inline void PW_recompute(const PW_state_t &st, PW_view_t &v) noexcept {
  PW_doms(v.dom);
  const auto preds_rows = PW_pred_rows();
  for (uintlen_t b = 0; b < PW_n; ++b) {
    v.idom[b] = b;
    for (uintlen_t d = 0; d < PW_n; ++d) {
      if (d == b || !v.dom[d][b])
        continue;
      bool deepest = true;
      for (uintlen_t e = 0; e < PW_n; ++e)
        if (e != b && e != d && v.dom[e][b] && !v.dom[e][d])
          deepest = false;
      if (deepest)
        v.idom[b] = d;
    }
  }
  v.defs = PW_defs(st.scenario);
  const auto preds = make_basic_forest(preds_rows);
  const auto df_forest = calculate_dominance_frontiers_given_dominators(
      std::span<const uintlen_t>(v.idom.data(), PW_n), preds);
  v.df.assign(PW_n, {});
  std::array<unsigned char, PW_n> union_hit{};
  for (uintlen_t x = 0; x < PW_n; ++x) {
    for (uintlen_t y : df_forest.range()[x])
      v.df[x].push_back(y);
    for (uintlen_t i = 1; i < v.df[x].size(); ++i)
      for (uintlen_t j = i; j > 0 && v.df[j - 1] > v.df[j]; --j)
        std::swap(v.df[j - 1], v.df[j]);
  }
  for (uintlen_t d : v.defs)
    for (uintlen_t y : v.df[d])
      union_hit[y] = 1;
  for (uintlen_t y = 0; y < PW_n; ++y)
    if (union_hit[y])
      v.df_union.push_back(y);
  // the lib IDF face : the replayed phi placement ( sorted by the kernel )
  v.phis = calculate_iterated_dominance_frontiers_given_dominance_frontiers(
      df_forest, std::span<const uintlen_t>(v.defs.data(), v.defs.size()));
}

inline std::string PW_digest(const PW_state_t &st) noexcept {
  PW_view_t v;
  PW_recompute(st, v);
  const uintlen_t len = v.phis.empty() ? 1u : uintlen_t(v.phis.size());
  std::string out = "[D] sc";
  out += *PW_scn_char(st.scenario);
  out += " c";
  out += std::to_string(unsigned(st.cursor % len));
  out += "/";
  out += std::to_string(unsigned(v.phis.size()));
  out += " w";
  out +=
      std::to_string(unsigned(v.phis.empty() ? 99u : v.phis[st.cursor % len]));
  out += " ph";
  out += std::to_string(unsigned(v.phis.size()));
  out += " df";
  out += std::to_string(unsigned(v.df_union.size()));
  out += " f";
  out += std::to_string(unsigned(st.ov_df ? 1u : 0u));
  out += " i";
  out += std::to_string(unsigned(st.ov_idf ? 1u : 0u));
  return out;
}

inline void PW_apply_key(PW_state_t &st, char key) noexcept {
  if (st.quit)
    return;
  if (key == 'q') {
    st.quit = true;
    return;
  }
  switch (key) {
  case 'a':
  case 'b':
  case 'c':
  case 'd':
    st.scenario = uintlen_t(key - 'a');
    st.cursor = 0;
    st.msg = "scenario ";
    st.msg += key;
    st.msg += " : the def sites move and the phi replay re-answers";
    break;
  case 'n': {
    PW_view_t v;
    PW_recompute(st, v);
    if (!v.phis.empty()) {
      st.cursor = (st.cursor + 1) % uintlen_t(v.phis.size());
      st.msg = "the inspector steps to the next replayed phi";
    } else {
      st.msg = "no phi in this scenario -- the walk idles";
    }
    break;
  }
  case 'p': {
    PW_view_t v;
    PW_recompute(st, v);
    if (!v.phis.empty()) {
      st.cursor =
          (st.cursor + uintlen_t(v.phis.size()) - 1) % uintlen_t(v.phis.size());
      st.msg = "the inspector steps back one replayed phi";
    } else {
      st.msg = "no phi in this scenario -- the walk idles";
    }
    break;
  }
  case 'f':
    st.ov_df = !st.ov_df;
    st.msg = st.ov_df ? "the direct frontier of the def sites glows"
                      : "the direct frontier glow dims";
    break;
  case 'i':
    st.ov_idf = !st.ov_idf;
    st.msg = st.ov_idf ? "the iterated frontier -- the phis -- glow"
                       : "the phi glow dims";
    break;
  case 'o':
    PW_load(st);
    st.msg = "the inspector resets to scenario a";
    break;
  default:
    break; // unknown keys : no state , no flash
  }
}

inline void PW_render(const PW_state_t &st, std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const char pulse[4] = {'|', '/', '-', '\\'};
  std::string title = "PHIWALK INSPECTOR -- replay the phi placement ";
  title += pulse[st.tick % 4];
  PW_pad(std::string(80, ' ').replace((80 - title.size()) / 2, title.size(),
                                      title),
         out);
  PW_pad(" keys: a/b/c/d=scenario n/p=walk f=frontier i=phi-glow  o=reset"
         "  q=quit",
         out);
  PW_view_t v;
  PW_recompute(st, v);
  std::string hud = PW_std_str(mjz::bstr_ns::format_ns::format(
      mjz::bstr_ns::format_ns::fmt_litteral_ns::operator_fmt<
          version_t{}, " scenario {} defs {} phis {} frontiers {} cursor "
                       "phi B{}">(),
      unsigned(*PW_scn_char(st.scenario)), unsigned(v.defs.size()),
      unsigned(v.phis.size()), unsigned(v.df_union.size()),
      unsigned(v.phis.empty() ? 99u : v.phis[st.cursor % v.phis.size()])));
  PW_pad(" " + hud, out);
  PW_pad(std::string(" >> ") + st.msg, out);
  for (uintlen_t b = 0; b < PW_n; ++b) {
    std::string line = " B";
    line += std::to_string(unsigned(b));
    line += ' ';
    line += PW_names[b];
    line.append(size_t(8) - std::strlen(PW_names[b]), ' ');
    line += "succ ";
    for (uintlen_t k = 0; k < 2; ++k)
      if (PW_succ[b][k] != PW_none) {
        line += std::to_string(unsigned(PW_succ[b][k]));
        line += ',';
      }
    if (line.back() == ',')
      line.pop_back();
    line += "  ";
    bool is_def = false;
    for (uintlen_t d : v.defs)
      is_def = is_def || d == b;
    if (is_def)
      line += "[def]";
    bool is_df = false;
    for (uintlen_t y : v.df_union)
      is_df = is_df || y == b;
    if (st.ov_df && is_df)
      line += "[DF]";
    bool is_phi = false;
    for (uintlen_t p : v.phis)
      is_phi = is_phi || p == b;
    if (st.ov_idf && is_phi)
      line += "[phi]";
    if (!v.phis.empty() && v.phis[st.cursor % v.phis.size()] == b)
      line += " <CUR";
    PW_pad(line, out);
  }
  std::string walk = " replayed phis :";
  if (v.phis.empty())
    walk += " (none)";
  for (uintlen_t i = 0; i < v.phis.size(); ++i) {
    walk += " B";
    walk += std::to_string(unsigned(v.phis[i]));
    if (i == st.cursor % (v.phis.empty() ? 1u : v.phis.size()))
      walk += '*';
  }
  PW_pad(walk, out);
  PW_pad(" " + PW_digest(st), out);
  PW_pad(" legend: [def]=def site  [DF]=direct frontier  [phi]=iterated"
         " frontier ( the lib IDF )",
         out);
  while (out.size() < PW_frame_bytes)
    PW_pad("", out);
  out.resize(PW_frame_bytes);
}

} // namespace phiwalk_detail

// the app face : the closure 's captures ARE the state
inline tui_app_t make_phiwalk_app() noexcept {
  phiwalk_detail::PW_state_t st{};
  phiwalk_detail::PW_load(st);
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      phiwalk_detail::PW_apply_key(st, key);
    ++st.tick;
    phiwalk_detail::PW_render(st, io);
    if (st.quit) {
      const std::string bye_title =
          "PHIWALK closed -- the renamer keeps its own registers";
      const std::string bye_line = std::string(80, ' ').replace(
          (80 - bye_title.size()) / 2, bye_title.size(), bye_title);
      io.replace(uintlen_t(7), 80, bye_line);
      return false;
    }
    return true;
  };
  return app;
}

namespace phiwalk_detail {

inline bool PW_audit_frames(const std::string &frames, uintlen_t expect_count,
                            const char *&why) noexcept {
  why = "";
  if (frames.size() % PW_frame_bytes != 0) {
    why = "frame stream is not a whole number of 1951-byte frames";
    return false;
  }
  const uintlen_t count = uintlen_t(frames.size() / PW_frame_bytes);
  if (count != expect_count) {
    why = "frame count mismatch";
    return false;
  }
  for (uintlen_t frame = 0; frame < count; ++frame) {
    const std::string one =
        frames.substr(uintlen_t(frame) * PW_frame_bytes, PW_frame_bytes);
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

inline std::string PW_last_digest(const std::string &frames) noexcept {
  if (frames.size() < PW_frame_bytes)
    return "";
  const std::string last =
      frames.substr(frames.size() - PW_frame_bytes, PW_frame_bytes);
  const uintlen_t hit = uintlen_t(last.find("[D] "));
  if (hit == uintlen_t(std::string::npos))
    return "";
  const uintlen_t end = uintlen_t(last.find('\n', hit));
  std::string out = last.substr(hit, end - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}

inline uint64_t PW_next(uint64_t &state) noexcept {
  constexpr uint64_t mul = 6364136223846793005ULL;
  constexpr uint64_t add = 1442695040888963407ULL;
  state = state * mul + add;
  uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  z = z ^ (z >> 31);
  return z;
}

// the independent replay model : dominance by reachability-avoidance , DF
// by definition , IDF by set fixpoint -- no shared code with the app
struct PW_model_t {
  uintlen_t scenario{};
  uintlen_t cursor{};
  bool ov_df{};
  bool ov_idf{};

  bool reach_avoid(uintlen_t avoid, uintlen_t target) const {
    if (target == avoid)
      return true;
    if (avoid == 0)
      return false;
    std::array<unsigned char, PW_n> seen{};
    std::vector<uintlen_t> stack{0};
    seen[0] = 1;
    while (!stack.empty()) {
      const uintlen_t cur = stack.back();
      stack.pop_back();
      if (cur == target)
        return true;
      for (uintlen_t k = 0; k < 2; ++k) {
        const uintlen_t nxt = PW_succ[cur][k];
        if (nxt == PW_none || nxt == avoid || seen[nxt])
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
    const auto preds = PW_pred_rows();
    for (uintlen_t y = 0; y < PW_n; ++y) {
      const bool strict = doms(x, y) && x != y;
      for (uintlen_t p : preds[y])
        if (doms(x, p) && !strict) {
          out.push_back(y);
          break;
        }
    }
    return out;
  }
  std::vector<uintlen_t> idf(const std::vector<uintlen_t> &defs) const {
    std::vector<uintlen_t> cur = defs;
    std::array<unsigned char, PW_n> visited{};
    for (uintlen_t d : defs)
      visited[d] = 1;
    std::vector<uintlen_t> out;
    std::array<unsigned char, PW_n> out_hit{};
    for (uintlen_t i = 0; i < cur.size(); ++i) {
      for (uintlen_t f : df_of(cur[i])) {
        if (!out_hit[f]) {
          out_hit[f] = 1;
          out.push_back(f);
        }
        if (!visited[f]) {
          visited[f] = 1;
          cur.push_back(f);
        }
      }
    }
    for (uintlen_t i = 1; i < out.size(); ++i)
      for (uintlen_t j = i; j > 0 && out[j - 1] > out[j]; --j)
        std::swap(out[j - 1], out[j]);
    return out;
  }
  uintlen_t df_union_count() const {
    std::array<unsigned char, PW_n> hit{};
    for (uintlen_t d : PW_defs(scenario))
      for (uintlen_t y : df_of(d))
        hit[y] = 1;
    uintlen_t count = 0;
    for (uintlen_t b = 0; b < PW_n; ++b)
      count += hit[b] ? 1u : 0u;
    return count;
  }
  void key(char k) {
    if (k >= 'a' && k <= 'd') {
      scenario = uintlen_t(k - 'a');
      cursor = 0;
    } else if (k == 'n' || k == 'p') {
      const std::vector<uintlen_t> phis = idf(PW_defs(scenario));
      if (!phis.empty()) {
        const uintlen_t len = uintlen_t(phis.size());
        cursor = k == 'n' ? (cursor + 1) % len : (cursor + len - 1) % len;
      }
    } else if (k == 'f') {
      ov_df = !ov_df;
    } else if (k == 'i') {
      ov_idf = !ov_idf;
    } else if (k == 'o') {
      scenario = 0;
      cursor = 0;
      ov_df = ov_idf = false;
    }
  }
  std::string digest() const {
    const std::vector<uintlen_t> phis = idf(PW_defs(scenario));
    const uintlen_t len = phis.empty() ? 1u : uintlen_t(phis.size());
    std::string out = "[D] sc";
    out += *PW_scn_char(scenario);
    out += " c";
    out += std::to_string(unsigned(cursor % len));
    out += "/";
    out += std::to_string(unsigned(phis.size()));
    out += " w";
    out += std::to_string(unsigned(phis.empty() ? 99u : phis[cursor % len]));
    out += " ph";
    out += std::to_string(unsigned(phis.size()));
    out += " df";
    out += std::to_string(unsigned(df_union_count()));
    out += " f";
    out += std::to_string(unsigned(ov_df ? 1u : 0u));
    out += " i";
    out += std::to_string(unsigned(ov_idf ? 1u : 0u));
    return out;
  }
};

} // namespace phiwalk_detail

// >= 1000 deterministic seeded checks : random CFGs drive the lib frontier
// forest + the lib IDF against the definition oracles , plus random key
// scripts through the real app vs the independent model .
inline int run_phiwalk_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  using namespace phiwalk_detail;
  uint64_t state = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks = 0;
  uintlen_t fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 1000;
  // arm A : random CFGs -- the lib DF forest and the lib IDF vs the
  // definition oracles ( avoidance dominance + set fixpoint )
  for (uintlen_t round = 0; round < rounds; ++round) {
    const uintlen_t n = uintlen_t(4 + PW_next(state) % 9u);
    std::vector<std::vector<uintlen_t>> rows(n);
    std::vector<std::vector<uintlen_t>> preds(n);
    for (uintlen_t b = 1; b < n; ++b) {
      const uintlen_t deg = uintlen_t(1 + PW_next(state) % 3u);
      for (uintlen_t d = 0; d < deg; ++d) {
        const uintlen_t p = uintlen_t(PW_next(state) % b);
        rows[p].push_back(b);
        preds[b].push_back(p);
      }
      if (b >= 3 && (PW_next(state) & 3u) == 0u) {
        const uintlen_t t = uintlen_t(PW_next(state) % (b - 1));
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
    // avoidance dominance ( the definition )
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
        std::vector<unsigned char> seen(n, 0);
        std::vector<uintlen_t> stack;
        if (a != 0) {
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
    // idoms from the definition matrix ( the lib DF face needs idoms )
    std::vector<uintlen_t> idoms(n, 0);
    for (uintlen_t b = 0; b < n; ++b) {
      idoms[b] = b;
      std::vector<uintlen_t> strict;
      for (uintlen_t d = 0; d < n; ++d)
        if (d != b && dom[d][b])
          strict.push_back(d);
      if (!strict.empty()) {
        for (uintlen_t cand : strict) {
          bool deepest = true;
          for (uintlen_t e : strict)
            if (e != cand && !dom[e][cand])
              deepest = false;
          if (deepest) {
            idoms[b] = cand;
            break;
          }
        }
      }
    }
    const auto g = make_basic_forest(rows);
    const auto pred_forest = make_basic_forest(preds);
    const auto df_forest = calculate_dominance_frontiers_given_dominators(
        std::span<const uintlen_t>(idoms.data(), n), pred_forest);
    // DF rows vs the definition
    for (uintlen_t x = 0; x < n; ++x) {
      ++checks;
      std::vector<uintlen_t> want;
      std::vector<unsigned char> hit(n, 0);
      for (uintlen_t y = 0; y < n; ++y) {
        const bool strict = dom[x][y] != 0 && x != y;
        for (uintlen_t p : preds[y])
          if (dom[x][p] != 0 && !strict)
            hit[y] = 1;
      }
      for (uintlen_t y = 0; y < n; ++y)
        if (hit[y])
          want.push_back(y);
      std::vector<uintlen_t> got;
      for (uintlen_t y : df_forest.range()[x])
        got.push_back(y);
      for (uintlen_t i = 1; i < got.size(); ++i)
        for (uintlen_t j = i; j > 0 && got[j - 1] > got[j]; --j)
          std::swap(got[j - 1], got[j]);
      if (got != want)
        ++fails;
    }
    // the lib IDF vs the set fixpoint , on a random def set
    std::vector<uintlen_t> defs;
    for (uintlen_t b = 0; b < n; ++b)
      if (PW_next(state) & 1u)
        defs.push_back(b);
    if (defs.empty())
      defs.push_back(0);
    const std::vector<uintlen_t> lib_phis =
        calculate_iterated_dominance_frontiers_given_dominance_frontiers(
            df_forest, std::span<const uintlen_t>(defs.data(), defs.size()));
    // a phi site : any node reached from a def through >=1 DF edge ( the
    // lib marks only the seed defs themselves as not-included )
    std::vector<uintlen_t> closure = defs;
    std::vector<unsigned char> in_closure(n, 0);
    std::vector<unsigned char> out_hit(n, 0);
    std::vector<uintlen_t> idf_oracle;
    for (uintlen_t d : defs)
      in_closure[d] = 1;
    for (uintlen_t i = 0; i < closure.size(); ++i) {
      const uintlen_t b = closure[i];
      for (uintlen_t y = 0; y < n; ++y) {
        const bool strict = dom[b][y] != 0 && b != y;
        for (uintlen_t p : preds[y])
          if (dom[b][p] != 0 && !strict) {
            if (!out_hit[y]) {
              out_hit[y] = 1;
              idf_oracle.push_back(y);
            }
            if (!in_closure[y]) {
              in_closure[y] = 1;
              closure.push_back(y);
            }
          }
      }
    }
    for (uintlen_t i = 1; i < idf_oracle.size(); ++i)
      for (uintlen_t j = i; j > 0 && idf_oracle[j - 1] > idf_oracle[j]; --j)
        std::swap(idf_oracle[j - 1], idf_oracle[j]);
    ++checks;
    if (lib_phis != idf_oracle)
      ++fails;
  }
  // arm B : random key scripts through the real app vs the model
  const std::string key_bag = "abcdfinponpa";
  for (uintlen_t round = 0; round < rounds; ++round) {
    PW_model_t model;
    std::string script;
    const uintlen_t len = uintlen_t(6 + PW_next(state) % 25);
    for (uintlen_t idx = 0; idx < len; ++idx)
      script += key_bag[uintlen_t(PW_next(state) % key_bag.size())];
    tui_app_t app = make_phiwalk_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 3, frames);
    for (char k : script)
      model.key(k);
    ++checks;
    if (PW_last_digest(frames) != model.digest())
      ++fails;
    const char *why = "";
    ++checks;
    if (!PW_audit_frames(frames, uintlen_t(script.size() + 3), why))
      ++fails;
  }
  std::printf("phiwalk self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(fails);
}

// 20+ hand-pinned deterministic facts : the CFG , the lib frontier/IDF
// faces , and the input-driven transitions ( scripts drive frames ) .
inline bool run_phiwalk_facts() noexcept {
  using namespace phiwalk_detail;
  int total = 0;
  int failed = 0;
  auto fact = [&](bool ok, const char *desc) {
    ++total;
    failed += !ok;
    std::printf("phiwalk: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  };

  {
    const auto rows = PW_succ_rows();
    const auto g = make_basic_forest(rows);
    uintlen_t edges = 0;
    for (const auto &r : rows)
      edges += r.size();
    fact(g.is_graph() && g.node_count() == PW_n && edges == 17,
         "the CFG is a graph of 13 blocks and 17 arcs");
  }
  {
    const auto dom = PW_doms_probe();
    std::array<uintlen_t, PW_n> idom{};
    for (uintlen_t b = 0; b < PW_n; ++b) {
      idom[b] = b;
      for (uintlen_t d = 0; d < PW_n; ++d) {
        if (d == b || !dom[d][b])
          continue;
        bool deepest = true;
        for (uintlen_t e = 0; e < PW_n; ++e)
          if (e != b && e != d && dom[e][b] && !dom[e][d])
            deepest = false;
        if (deepest)
          idom[b] = d;
      }
    }
    PW_model_t model;
    bool agree = true;
    for (uintlen_t a = 0; a < PW_n; ++a)
      for (uintlen_t b = 0; b < PW_n; ++b)
        agree = agree && (dom[a][b] != 0) == model.doms(a, b);
    fact(agree, "the fixpoint dominators equal the avoidance definition");
    fact(idom[4] == 0 && idom[7] == 4 && idom[10] == 7 && idom[11] == 10 &&
             idom[3] == 1,
         "idoms : B4<0 B7<4 B10<7 B11<10 B3<1 ( the three join tiers )");
  }
  {
    // the lib frontier forest on the fixed CFG
    const auto dom = PW_doms_probe();
    std::array<uintlen_t, PW_n> idom{};
    for (uintlen_t b = 0; b < PW_n; ++b) {
      idom[b] = b;
      for (uintlen_t d = 0; d < PW_n; ++d) {
        if (d == b || !dom[d][b])
          continue;
        bool deepest = true;
        for (uintlen_t e = 0; e < PW_n; ++e)
          if (e != b && e != d && dom[e][b] && !dom[e][d])
            deepest = false;
        if (deepest)
          idom[b] = d;
      }
    }
    const auto pred_forest = make_basic_forest(PW_pred_rows());
    const auto df_forest = calculate_dominance_frontiers_given_dominators(
        std::span<const uintlen_t>(idom.data(), PW_n), pred_forest);
    auto row_of = [&](uintlen_t x) {
      std::vector<uintlen_t> r;
      for (uintlen_t y : df_forest.range()[x])
        r.push_back(y);
      for (uintlen_t i = 1; i < r.size(); ++i)
        for (uintlen_t j = i; j > 0 && r[j - 1] > r[j]; --j)
          std::swap(r[j - 1], r[j]);
      return r;
    };
    fact(row_of(0).empty() && row_of(4).empty() && row_of(7).empty(),
         "frontiers : DF(0)=DF(4)=DF(7)={} ( the joins are covered above )");
    fact(row_of(1) == std::vector<uintlen_t>({4}) &&
             row_of(3) == std::vector<uintlen_t>({4}) &&
             row_of(6) == std::vector<uintlen_t>({7}) &&
             row_of(11) == std::vector<uintlen_t>({10}) &&
             row_of(10) == std::vector<uintlen_t>({10}),
         "frontiers : DF(1)=DF(3)={4} DF(6)={7} DF(11)={10} DF(10)={10}");
  }
  {
    // the lib IDF for each scenario
    PW_state_t st;
    PW_view_t v;
    st.scenario = 0;
    PW_recompute(st, v);
    fact(v.phis.empty(),
         "scenario a ( def at entry ) : the lib IDF answers no phi");
    st.scenario = 1;
    PW_recompute(st, v);
    fact(v.phis == std::vector<uintlen_t>({4, 7}),
         "scenario b ( defs at B3,B6 ) : the lib IDF replays phis at B4,B7");
    st.scenario = 2;
    PW_recompute(st, v);
    fact(v.phis == std::vector<uintlen_t>({10}),
         "scenario c ( def in the loop ) : the phi lands at the loop join"
         " B10");
    st.scenario = 3;
    PW_recompute(st, v);
    fact(v.phis == std::vector<uintlen_t>({4, 10}),
         "scenario d ( branch def + loop def ) : phis at B4 and B10");
    PW_model_t model;
    bool agree = true;
    for (uintlen_t sc = 0; sc < 4; ++sc) {
      st.scenario = sc;
      PW_recompute(st, v);
      agree = agree && model.idf(PW_defs(sc)) == v.phis;
    }
    fact(agree, "the independent fixpoint model reproduces all four IDF"
                " walks");
  }
  {
    tui_app_t app = make_phiwalk_app();
    std::string frames;
    tui_host_t::run_scripted(app, "", 1, frames);
    fact(PW_last_digest(frames) == "[D] sca c0/0 w99 ph0 df0 f0 i0",
         "the opening frame : scenario a , no phi , no frontier");
  }
  {
    tui_app_t app = make_phiwalk_app();
    std::string frames;
    tui_host_t::run_scripted(app, "b", 0, frames);
    fact(PW_last_digest(frames) == "[D] scb c0/2 w4 ph2 df2 f0 i0",
         "'b' : the branch scenario lights 2 phis , cursor at B4");
  }
  {
    tui_app_t app = make_phiwalk_app();
    std::string frames;
    tui_host_t::run_scripted(app, "bn", 0, frames);
    fact(PW_last_digest(frames) == "[D] scb c1/2 w7 ph2 df2 f0 i0",
         "'bn' : the inspector steps onto the B7 phi");
  }
  {
    tui_app_t app = make_phiwalk_app();
    std::string frames;
    tui_host_t::run_scripted(app, "bnn", 0, frames);
    fact(PW_last_digest(frames) == "[D] scb c0/2 w4 ph2 df2 f0 i0",
         "'bnn' : the phi walk wraps back to B4");
  }
  {
    tui_app_t app = make_phiwalk_app();
    std::string frames;
    tui_host_t::run_scripted(app, "c", 0, frames);
    fact(PW_last_digest(frames) == "[D] scc c0/1 w10 ph1 df1 f0 i0",
         "'c' : the loop scenario lights the single B10 phi");
  }
  {
    tui_app_t app = make_phiwalk_app();
    std::string frames;
    tui_host_t::run_scripted(app, "d", 0, frames);
    fact(PW_last_digest(frames) == "[D] scd c0/2 w4 ph2 df2 f0 i0",
         "'d' : the mixed scenario lights phis at B4 and B10");
  }
  {
    tui_app_t app = make_phiwalk_app();
    std::string frames;
    tui_host_t::run_scripted(app, "cn", 0, frames);
    fact(PW_last_digest(frames) == "[D] scc c0/1 w10 ph1 df1 f0 i0",
         "'cn' : the single-phi walk stays put ( wrap on one )");
  }
  {
    tui_app_t app = make_phiwalk_app();
    std::string frames;
    tui_host_t::run_scripted(app, "bi", 0, frames);
    const std::string got = PW_last_digest(frames);
    fact(got == "[D] scb c0/2 w4 ph2 df2 f0 i1",
         "'bi' : the phi glow lights the iterated frontier");
    const std::string one =
        frames.substr(frames.size() - PW_frame_bytes, PW_frame_bytes);
    fact(one.find("[phi]") != std::string::npos,
         "the phi overlay paints [phi] cells on B4 and B7");
  }
  {
    tui_app_t app = make_phiwalk_app();
    std::string frames;
    tui_host_t::run_scripted(app, "bf", 0, frames);
    fact(PW_last_digest(frames) == "[D] scb c0/2 w4 ph2 df2 f1 i0",
         "'bf' : the direct frontier glow lights");
  }
  {
    tui_app_t app = make_phiwalk_app();
    std::string frames;
    tui_host_t::run_scripted(app, "bdinfbn", 0, frames);
    PW_model_t model;
    for (char k : std::string("bdinfbn"))
      model.key(k);
    fact(PW_last_digest(frames) == model.digest(),
         "a mixed 7-key script : the model reproduces the app digest");
  }
  {
    // three DIFFERENT scripts render DIFFERENT frames
    tui_app_t a1 = make_phiwalk_app();
    tui_app_t a2 = make_phiwalk_app();
    tui_app_t a3 = make_phiwalk_app();
    std::string f1, f2, f3;
    tui_host_t::run_scripted(a1, "b", 2, f1);
    tui_host_t::run_scripted(a2, "c", 2, f2);
    tui_host_t::run_scripted(a3, "d", 2, f3);
    fact(f1 != f2 && f2 != f3 && f1 != f3,
         "scripts b / c / d render three different frame streams");
    tui_app_t a4 = make_phiwalk_app();
    tui_app_t a5 = make_phiwalk_app();
    std::string f4, f5;
    tui_host_t::run_scripted(a4, "bn", 2, f4);
    tui_host_t::run_scripted(a5, "bp", 2, f5);
    fact(f4 != f5, "script bn vs bp differ ( the cursor sits on B7 vs B4 )");
  }
  {
    tui_app_t app = make_phiwalk_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app, "", 5, frames);
    fact(steps == 5 && frames.size() == 5 * PW_frame_bytes,
         "an empty script with settle 5 renders 5 idle frames");
    fact(frames.substr(0, PW_frame_bytes) != frames.substr(3 * PW_frame_bytes),
         "idle frames animate (the pulse turns) but the digest holds");
    fact(PW_last_digest(frames) == "[D] sca c0/0 w99 ph0 df0 f0 i0",
         "5 idle ticks leave the state untouched");
  }
  {
    tui_app_t a1 = make_phiwalk_app();
    tui_app_t a2 = make_phiwalk_app();
    std::string f1, f2;
    tui_host_t::run_scripted(a1, "bdnifo", 4, f1);
    tui_host_t::run_scripted(a2, "bdnifo", 4, f2);
    fact(f1 == f2, "the same script twice renders byte-identical streams");
    const char *why = "";
    fact(PW_audit_frames(f1, 10, why),
         "the 10-frame stream audits clean (24x80 , CSI-clean , prefix)");
  }
  {
    tui_app_t a1 = make_phiwalk_app();
    tui_app_t a2 = make_phiwalk_app();
    std::string f1, f2;
    tui_host_t::run_scripted(a1, "zzz", 1, f1);
    tui_host_t::run_scripted(a2, "", 1, f2);
    fact(PW_last_digest(f1) == PW_last_digest(f2),
         "unknown keys leave the digest untouched");
  }
  {
    tui_app_t app = make_phiwalk_app();
    std::string frames;
    tui_host_t::run_scripted(app, "bdnfip", 0, frames);
    std::string frames2;
    tui_host_t::run_scripted(app, "o", 0, frames2);
    fact(PW_last_digest(frames2) == "[D] sca c0/0 w99 ph0 df0 f0 i0",
         "'o' after six actions restores the opening digest");
  }
  {
    // the end-to-end piped face : the capture ends in the goodbye frame
    tui_host_t host_a;
    tui_app_t app = make_phiwalk_app();
    std::string capture;
    host_a.run_piped(app, "bq", 2, capture);
    tui_host_t host_b;
    tui_app_t app2 = make_phiwalk_app();
    std::string capture2;
    host_b.run_piped(app2, "cq", 2, capture2);
    const bool whole =
        capture.size() >= PW_frame_bytes && capture2.size() >= PW_frame_bytes;
    fact(whole,
         "run_piped captures whole frames end-to-end (both queues live)");
    const std::string tail =
        whole ? capture.substr(capture.size() - PW_frame_bytes) : std::string();
    const std::string tail2 =
        whole ? capture2.substr(capture2.size() - PW_frame_bytes)
              : std::string();
    fact(whole && tail.compare(0, 7, "\x1b[2J\x1b[H") == 0 &&
             tail.find("PHIWALK closed") != std::string::npos,
         "the piped capture ends in the whole PHIWALK goodbye frame");
    fact(whole && tail.compare(0, 87, tail2, 0, 87) == 0,
         "both piped scripts end on the same goodbye title line");
  }
  {
    tui_app_t app = make_phiwalk_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app, "q", 0, frames);
    fact(steps == 0, "'q' quits before the first counted step (goodbye last)");
  }
  {
    // the n/p idle guard : scenario a has no phis to walk
    PW_state_t st;
    PW_load(st);
    PW_apply_key(st, 'n');
    fact(st.msg == "no phi in this scenario -- the walk idles",
         "'n' with no phis flashes the idle-walk message");
  }
  std::printf("phiwalk: %d facts, %d failed\n", total, failed);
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
inline int run_test_graph_users_tui_inter_agent_g_usage_phiwalk(int argc,
                                                                char **argv) {
  (void)argc;
  (void)argv;
  // ( 0 , 0 ) = the entry 's own defaults ( the rounds count + the golden seed
  // ) .
  return run_phiwalk_selffuzz(0, 0);
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_g_phiwalk_FILE_
