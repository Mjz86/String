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
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_g_calldom_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_g_calldom_FILE_
#include "../../../../../byte_str/formatting/format.hpp"
#include "../../../../dom_dominators.hpp"
#include "../../../tui_host.hpp"

// DEBUGGER-THEATER project 2 -- CALLDOM ( agent_g , the dom_dominators
// family ) : a call-graph profiler you fold with the keyboard . the program
// is a 15-function call tree with shared callees ( two roads to F4 , two
// roads to F11 ... ) . EVERY fold re-runs the lib kernel
// calculate_dominators_from_entry over the LIVE call graph ( a fresh CSR +
// transpose per recompute ) and the dominator overlay repaints -- collapse
// F1 and the two-path callees of F2 re-root : idom(F4) slides from F0 to F2
// under your eyes . 'x'/'c' fold one call site , 'e'/'C' the whole tree ,
// 'a' the dominator overlay , j/k the cursor . the state rides the closure
// 's captures ( cause : the keys ; effect : the frame ) .
namespace mjz::graph_ns::test_ns {
namespace calldom_detail {

using namespace mjz;
using namespace mjz::graph_ns;

inline constexpr uintlen_t CD_n = 15;
inline constexpr uintlen_t CD_none = uintlen_t(-1);
inline constexpr uintlen_t CD_frame_bytes = uintlen_t(7 + 24 * 81);
inline constexpr uintlen_t CD_costs[CD_n] = {1, 5, 3, 7, 2, 6, 4, 8,
                                             3, 5, 2, 9, 4, 6, 1};
inline const char *CD_names[CD_n] = {"main", "parse", "emit", "lex",   "alloc",
                                     "io",   "hash",  "sync", "table", "scan",
                                     "sort", "merge", "pack", "final", "done"};
inline constexpr uintlen_t CD_succ[CD_n][3] = {{1, 2, CD_none},
                                               {3, 4, CD_none},
                                               {4, 5, 13},
                                               {6, 7, CD_none},
                                               {7, 8, CD_none},
                                               {7, 9, CD_none},
                                               {8, CD_none, CD_none},
                                               {10, CD_none, CD_none},
                                               {11, CD_none, CD_none},
                                               {10, 12, CD_none},
                                               {11, CD_none, CD_none},
                                               {CD_none, CD_none, CD_none},
                                               {13, CD_none, CD_none},
                                               {14, CD_none, CD_none},
                                               {CD_none, CD_none, CD_none}};

inline std::vector<std::vector<uintlen_t>> CD_full_rows() noexcept {
  std::vector<std::vector<uintlen_t>> rows(CD_n);
  for (uintlen_t b = 0; b < CD_n; ++b)
    for (uintlen_t k = 0; k < 3; ++k)
      if (CD_succ[b][k] != CD_none)
        rows[b].push_back(CD_succ[b][k]);
  return rows;
}

inline void CD_pad(const std::string &line, std::string &out) noexcept {
  const std::string fixed = line.substr(0, 80);
  out += fixed;
  if (fixed.size() < 80)
    out.append(80 - fixed.size(), ' ');
  out += '\n';
}

template <class StrT> inline std::string CD_std_str(const StrT &s) noexcept {
  return std::string(s.data(), s.data() + s.length());
}

struct CD_state_t {
  uintlen_t cursor{};
  std::array<unsigned char, CD_n> expanded{};
  bool ov_dom{};
  bool quit{};
  uintlen_t tick{};
  std::string msg{"the whole tree is on stage -- fold a call site"};
};

inline void CD_load(CD_state_t &st) noexcept {
  st.cursor = 0;
  st.expanded.fill(1);
  st.ov_dom = false;
  st.quit = false;
  st.msg = "the whole tree is on stage -- fold a call site";
}

struct CD_view_t {
  std::vector<std::vector<uintlen_t>> rows{}; // the live call rows
  std::array<unsigned char, CD_n> reach{};
  uintlen_t reach_count{};
  uintlen_t total{};
  std::array<uintlen_t, CD_n> idom{};  // the lib dominators
  std::array<uintlen_t, CD_n> depth{}; // 99 for the dormant
};

// the live recompute : fresh CSR + transpose , then the lib kernel
inline void CD_recompute(const CD_state_t &st, CD_view_t &v) noexcept {
  v.rows.assign(CD_n, {});
  for (uintlen_t b = 0; b < CD_n; ++b)
    if (st.expanded[b])
      for (uintlen_t k = 0; k < 3; ++k)
        if (CD_succ[b][k] != CD_none)
          v.rows[b].push_back(CD_succ[b][k]);
  v.reach.fill(0);
  v.reach[0] = 1;
  for (bool changed = true; changed;) {
    changed = false;
    for (uintlen_t b = 0; b < CD_n; ++b)
      if (v.reach[b])
        for (uintlen_t s : v.rows[b])
          if (!v.reach[s]) {
            v.reach[s] = 1;
            changed = true;
          }
  }
  v.reach_count = 0;
  v.total = 0;
  for (uintlen_t b = 0; b < CD_n; ++b)
    if (v.reach[b]) {
      ++v.reach_count;
      v.total += CD_costs[b];
    }
  const auto forest = make_basic_forest(v.rows);
  const auto preds = forest.make_inv();
  const std::vector<uintlen_t> idoms =
      calculate_dominators_from_entry(uintlen_t(0), forest, preds);
  for (uintlen_t b = 0; b < CD_n; ++b) {
    v.idom[b] = idoms[b];
    v.depth[b] = 99;
    if (v.reach[b]) {
      uintlen_t d = 0;
      uintlen_t cur = b;
      for (uintlen_t guard = 0; guard < CD_n + 1; ++guard) {
        if (v.idom[cur] == cur)
          break;
        cur = v.idom[cur];
        ++d;
      }
      v.depth[b] = d;
    }
  }
}

inline std::string CD_digest(const CD_state_t &st) noexcept {
  CD_view_t v;
  CD_recompute(st, v);
  uintlen_t mask = 0;
  for (uintlen_t b = 0; b < CD_n; ++b)
    mask += st.expanded[b] ? (uintlen_t(1) << b) : 0;
  std::string out = "[D] cu";
  out += std::to_string(unsigned(st.cursor));
  out += " x";
  out += std::to_string(unsigned(mask));
  out += " r";
  out += std::to_string(unsigned(v.reach_count));
  out += " t";
  out += std::to_string(unsigned(v.total));
  out += " i";
  out += std::to_string(unsigned(v.reach[st.cursor] ? v.idom[st.cursor] : 99u));
  out += " d";
  out += std::to_string(unsigned(v.depth[st.cursor]));
  out += " a";
  out += std::to_string(unsigned(st.ov_dom ? 1u : 0u));
  return out;
}

inline void CD_apply_key(CD_state_t &st, char key) noexcept {
  if (st.quit)
    return;
  if (key == 'q') {
    st.quit = true;
    return;
  }
  switch (key) {
  case 'j':
    st.cursor = (st.cursor + 1) % CD_n;
    st.msg = "the cursor walks down the call list";
    break;
  case 'k':
    st.cursor = (st.cursor + CD_n - 1) % CD_n;
    st.msg = "the cursor walks up the call list";
    break;
  case 'x':
    if (st.expanded[st.cursor]) {
      st.msg = "already on stage";
      break;
    }
    st.expanded[st.cursor] = 1;
    st.msg = "the call site opens -- dominators recompute";
    break;
  case 'c':
    if (st.cursor == 0) {
      st.msg = "main can not fold -- the stage needs its entry";
      break;
    }
    st.expanded[st.cursor] = 0;
    st.msg = "the call site folds -- a subtree goes dark";
    break;
  case 'e':
    st.expanded.fill(1);
    st.msg = "the whole call tree bursts open";
    break;
  case 'C':
    st.expanded.fill(0);
    st.expanded[0] = 1;
    st.msg = "everything but main folds away";
    break;
  case 'a':
    st.ov_dom = !st.ov_dom;
    st.msg = st.ov_dom ? "the dominator overlay lights ( idoms repaint )"
                       : "the dominator overlay dims";
    break;
  case 'o':
    CD_load(st);
    st.msg = "the profiler resets -- the full tree returns";
    break;
  default:
    break; // unknown keys : no state , no flash
  }
}

inline void CD_render(const CD_state_t &st, std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const char pulse[4] = {'|', '/', '-', '\\'};
  std::string title = "CALLDOM PROFILER -- fold the call tree ";
  title += pulse[st.tick % 4];
  CD_pad(std::string(80, ' ').replace((80 - title.size()) / 2, title.size(),
                                      title),
         out);
  CD_pad(" keys: j/k=cursor x=open c=fold e=open-all C=fold-all a=dom-overlay"
         "  o=reset  q=quit",
         out);
  CD_view_t v;
  CD_recompute(st, v);
  std::string hud = CD_std_str(mjz::bstr_ns::format_ns::format(
      mjz::bstr_ns::format_ns::fmt_litteral_ns::operator_fmt<
          version_t{}, " cursor F{} cost {} live {}/{} total {} dominators "
                       "recomputed live">(),
      unsigned(st.cursor), unsigned(CD_costs[st.cursor]),
      unsigned(v.reach_count), unsigned(CD_n), unsigned(v.total)));
  CD_pad(" " + hud, out);
  CD_pad(std::string(" >> ") + st.msg, out);
  for (uintlen_t b = 0; b < CD_n; ++b) {
    std::string line = " F";
    line += std::to_string(unsigned(b));
    line += ' ';
    line += CD_names[b];
    line.append(size_t(8) - std::strlen(CD_names[b]), ' ');
    line += "cost ";
    line += std::to_string(unsigned(CD_costs[b]));
    line += "  ";
    if (!st.expanded[b]) {
      line += "[folded]";
    } else if (v.rows[b].empty()) {
      line += "[leaf]  ";
    } else {
      line += "calls ";
      for (uintlen_t k = 0; k < 3; ++k)
        if (CD_succ[b][k] != CD_none) {
          line += std::to_string(unsigned(CD_succ[b][k]));
          line += ',';
        }
      if (line.back() == ',')
        line.pop_back();
    }
    while (line.size() < 44)
      line += ' ';
    if (!v.reach[b]) {
      line += "dorm";
    } else if (st.ov_dom) {
      line += "idom F";
      line += std::to_string(unsigned(v.idom[b]));
      line += " d";
      line += std::to_string(unsigned(v.depth[b]));
    } else {
      line += "live";
    }
    if (st.cursor == b)
      line += " <CUR";
    CD_pad(line, out);
  }
  std::string stats = " the live call graph : ";
  stats += std::to_string(unsigned(v.reach_count));
  stats += '/';
  stats += std::to_string(unsigned(CD_n));
  stats += " functions , total cost ";
  stats += std::to_string(unsigned(v.total));
  stats += " , cursor idom ";
  stats += v.reach[st.cursor] ? "F" : "-";
  if (v.reach[st.cursor])
    stats += std::to_string(unsigned(v.idom[st.cursor]));
  else
    stats += '?';
  CD_pad(stats, out);
  CD_pad(" " + CD_digest(st), out);
  CD_pad(" legend: [folded]=call site closed  dorm=unreachable  idom=the lib"
         " dominators  d=depth",
         out);
  while (out.size() < CD_frame_bytes)
    CD_pad("", out);
  out.resize(CD_frame_bytes);
}

} // namespace calldom_detail

// the app face : the closure 's captures ARE the state
inline tui_app_t make_calldom_app() noexcept {
  calldom_detail::CD_state_t st{};
  calldom_detail::CD_load(st);
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      calldom_detail::CD_apply_key(st, key);
    ++st.tick;
    calldom_detail::CD_render(st, io);
    if (st.quit) {
      const std::string bye_title =
          "CALLDOM closed -- the call tree keeps its own counsel";
      const std::string bye_line = std::string(80, ' ').replace(
          (80 - bye_title.size()) / 2, bye_title.size(), bye_title);
      io.replace(uintlen_t(7), 80, bye_line);
      return false;
    }
    return true;
  };
  return app;
}

namespace calldom_detail {

inline bool CD_audit_frames(const std::string &frames, uintlen_t expect_count,
                            const char *&why) noexcept {
  why = "";
  if (frames.size() % CD_frame_bytes != 0) {
    why = "frame stream is not a whole number of 1951-byte frames";
    return false;
  }
  const uintlen_t count = uintlen_t(frames.size() / CD_frame_bytes);
  if (count != expect_count) {
    why = "frame count mismatch";
    return false;
  }
  for (uintlen_t frame = 0; frame < count; ++frame) {
    const std::string one =
        frames.substr(uintlen_t(frame) * CD_frame_bytes, CD_frame_bytes);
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

inline std::string CD_last_digest(const std::string &frames) noexcept {
  if (frames.size() < CD_frame_bytes)
    return "";
  const std::string last =
      frames.substr(frames.size() - CD_frame_bytes, CD_frame_bytes);
  const uintlen_t hit = uintlen_t(last.find("[D] "));
  if (hit == uintlen_t(std::string::npos))
    return "";
  const uintlen_t end = uintlen_t(last.find('\n', hit));
  std::string out = last.substr(hit, end - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}

inline uint64_t CD_next(uint64_t &state) noexcept {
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
// definition ) , reachability by marker sweeps -- no shared code with the
// app 's transition path
struct CD_model_t {
  uintlen_t cursor{};
  std::array<unsigned char, CD_n> expanded{};
  bool ov_dom{};

  void load() {
    cursor = 0;
    expanded.fill(1);
    ov_dom = false;
  }
  std::vector<std::vector<uintlen_t>> rows() const {
    std::vector<std::vector<uintlen_t>> r(CD_n);
    for (uintlen_t b = 0; b < CD_n; ++b)
      if (expanded[b])
        for (uintlen_t k = 0; k < 3; ++k)
          if (CD_succ[b][k] != CD_none)
            r[b].push_back(CD_succ[b][k]);
    return r;
  }
  bool reach_avoid(const std::vector<std::vector<uintlen_t>> &rows,
                   uintlen_t avoid, uintlen_t target) const {
    if (target == avoid)
      return true;
    if (avoid == 0)
      return false;
    std::array<unsigned char, CD_n> seen{};
    std::vector<uintlen_t> stack{0};
    seen[0] = 1;
    while (!stack.empty()) {
      const uintlen_t cur = stack.back();
      stack.pop_back();
      if (cur == target)
        return true;
      for (uintlen_t nxt : rows[cur]) {
        if (nxt == avoid || seen[nxt])
          continue;
        seen[nxt] = 1;
        stack.push_back(nxt);
      }
    }
    return false;
  }
  bool doms(const std::vector<std::vector<uintlen_t>> &rows, uintlen_t a,
            uintlen_t b) const {
    if (b == 0)
      return a == 0;
    if (a == b)
      return true;
    return !reach_avoid(rows, a, b);
  }
  void key(char k) {
    if (k == 'j')
      cursor = (cursor + 1) % CD_n;
    else if (k == 'k')
      cursor = (cursor + CD_n - 1) % CD_n;
    else if (k == 'x')
      expanded[cursor] = 1;
    else if (k == 'c')
      if (cursor != 0)
        expanded[cursor] = 0;
    if (k == 'e')
      expanded.fill(1);
    if (k == 'C') {
      expanded.fill(0);
      expanded[0] = 1;
    }
    if (k == 'a')
      ov_dom = !ov_dom;
    if (k == 'o')
      load();
  }
  std::string digest() const {
    const auto r = rows();
    std::array<unsigned char, CD_n> reach{};
    reach[0] = 1;
    for (bool changed = true; changed;) {
      changed = false;
      for (uintlen_t b = 0; b < CD_n; ++b)
        if (reach[b])
          for (uintlen_t s : r[b])
            if (!reach[s]) {
              reach[s] = 1;
              changed = true;
            }
    }
    uintlen_t rc = 0, total = 0;
    for (uintlen_t b = 0; b < CD_n; ++b)
      if (reach[b]) {
        ++rc;
        total += CD_costs[b];
      }
    uintlen_t idom = 99;
    uintlen_t depth = 99;
    if (reach[cursor]) {
      depth = 0;
      std::vector<uintlen_t> strict;
      for (uintlen_t d = 0; d < CD_n; ++d)
        if (d != cursor && doms(r, d, cursor)) {
          strict.push_back(d);
          ++depth;
        }
      idom = cursor;
      if (!strict.empty()) {
        for (uintlen_t cand : strict) {
          bool deepest = true;
          for (uintlen_t e : strict)
            if (e != cand && !doms(r, e, cand))
              deepest = false;
          if (deepest) {
            idom = cand;
            break;
          }
        }
      } else {
        idom = cursor;
      }
    }
    uintlen_t mask = 0;
    for (uintlen_t b = 0; b < CD_n; ++b)
      mask += expanded[b] ? (uintlen_t(1) << b) : 0;
    std::string out = "[D] cu";
    out += std::to_string(unsigned(cursor));
    out += " x";
    out += std::to_string(unsigned(mask));
    out += " r";
    out += std::to_string(unsigned(rc));
    out += " t";
    out += std::to_string(unsigned(total));
    out += " i";
    out += std::to_string(unsigned(idom));
    out += " d";
    out += std::to_string(unsigned(depth));
    out += " a";
    out += std::to_string(unsigned(ov_dom ? 1u : 0u));
    return out;
  }
};

} // namespace calldom_detail

// >= 1000 deterministic seeded checks : random call graphs + random fold
// masks drive the lib dominators vs the reachability-avoidance definition ,
// plus random key scripts through the real app vs the independent model .
inline int run_calldom_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  using namespace calldom_detail;
  uint64_t state = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks = 0;
  uintlen_t fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 1000;
  // arm A : random graphs + fold masks , lib dominators vs the definition
  for (uintlen_t round = 0; round < rounds; ++round) {
    const uintlen_t n = uintlen_t(3 + CD_next(state) % 12u);
    std::vector<std::vector<uintlen_t>> rows(n);
    for (uintlen_t b = 1; b < n; ++b) {
      const uintlen_t deg = uintlen_t(CD_next(state) % 3u);
      for (uintlen_t d = 0; d < deg; ++d)
        rows[uintlen_t(CD_next(state) % b)].push_back(b);
      if (b > 2 && (CD_next(state) & 3u) == 0u) // a shared-callee join
        rows[uintlen_t(CD_next(state) % (b - 1))].push_back(b);
    }
    for (auto &r : rows)
      for (uintlen_t i = 1; i < r.size(); ++i)
        for (uintlen_t j = i; j > 0 && r[j - 1] > r[j]; --j)
          std::swap(r[j - 1], r[j]);
    const uintlen_t mask =
        uintlen_t(CD_next(state) & ((uintlen_t(1) << n) - 1));
    std::vector<std::vector<uintlen_t>> live(n);
    for (uintlen_t b = 0; b < n; ++b)
      if (b == 0 || (mask >> b) & 1)
        live[b] = rows[b];
    const auto forest = make_basic_forest(live);
    const auto preds = forest.make_inv();
    const std::vector<uintlen_t> idoms =
        calculate_dominators_from_entry(uintlen_t(0), forest, preds);
    // the avoidance definition of dominance over the live graph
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
          for (uintlen_t nxt : live[cur]) {
            if (nxt == a || seen[nxt])
              continue;
            seen[nxt] = 1;
            stack.push_back(nxt);
          }
        }
        dom[a][b] = static_cast<unsigned char>(!reaches);
      }
    std::vector<unsigned char> reach(n, 0);
    reach[0] = 1;
    for (bool changed = true; changed;) {
      changed = false;
      for (uintlen_t b = 0; b < n; ++b)
        if (reach[b])
          for (uintlen_t s : live[b])
            if (!reach[s]) {
              reach[s] = 1;
              changed = true;
            }
    }
    for (uintlen_t b = 0; b < n; ++b) {
      if (!reach[b] || b == 0)
        continue;
      ++checks;
      uintlen_t want = b;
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
            want = cand;
            break;
          }
        }
      }
      if (idoms[b] != want)
        ++fails;
    }
  }
  // arm B : random key scripts through the real app vs the model
  const std::string key_bag = "jkxcCeaojkx";
  for (uintlen_t round = 0; round < rounds; ++round) {
    CD_model_t model;
    model.load();
    std::string script;
    const uintlen_t len = uintlen_t(6 + CD_next(state) % 25);
    for (uintlen_t idx = 0; idx < len; ++idx)
      script += key_bag[uintlen_t(CD_next(state) % key_bag.size())];
    tui_app_t app = make_calldom_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 3, frames);
    for (char k : script)
      model.key(k);
    ++checks;
    if (CD_last_digest(frames) != model.digest())
      ++fails;
    const char *why = "";
    ++checks;
    if (!CD_audit_frames(frames, uintlen_t(script.size() + 3), why))
      ++fails;
  }
  std::printf("calldom self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(fails);
}

// 20+ hand-pinned deterministic facts : the call graph , the lib
// dominators , and the input-driven transitions ( scripts drive frames ) .
inline bool run_calldom_facts() noexcept {
  using namespace calldom_detail;
  int total = 0;
  int failed = 0;
  auto fact = [&](bool ok, const char *desc) {
    ++total;
    failed += !ok;
    std::printf("calldom: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  };

  {
    const auto rows = CD_full_rows();
    const auto g = make_basic_forest(rows);
    uintlen_t edges = 0;
    for (const auto &r : rows)
      edges += r.size();
    fact(g.is_graph() && g.node_count() == CD_n && edges == 21,
         "the call graph is a graph of 15 functions and 21 call sites");
  }
  {
    // the all-open dominators ( the lib kernel on the full tree )
    CD_state_t st;
    CD_load(st);
    CD_view_t v;
    CD_recompute(st, v);
    fact(v.reach_count == CD_n && v.total == 66,
         "the full tree : 15 live functions , total cost 66");
    fact(v.idom[4] == 0 && v.idom[7] == 0 && v.idom[11] == 0 &&
             v.idom[10] == 0 && v.idom[8] == 0,
         "the two-path callees F4,F7,F8,F10,F11 all answer idom F0");
    fact(v.idom[3] == 1 && v.idom[5] == 2 && v.idom[12] == 9 &&
             v.idom[13] == 2 && v.idom[14] == 13,
         "single-path callees : F3<1 F5<2 F12<9 F13<2 F14<13");
    bool agree = true;
    for (uintlen_t b = 0; b < CD_n; ++b)
      agree = agree && (v.reach[b] != 0);
    fact(agree, "every function is live with the whole tree open");
  }
  {
    // fold F1 : the two-path callees re-root under F2
    CD_state_t st;
    CD_load(st);
    CD_apply_key(st, 'j');
    CD_apply_key(st, 'c');
    CD_view_t v;
    CD_recompute(st, v);
    fact(v.reach_count == 13 && v.total == 55,
         "folding parse : 13 live functions , total cost 55");
    fact(v.idom[4] == 2 && v.idom[7] == 2 && v.idom[11] == 2 &&
             v.idom[8] == 4 && !v.reach[3] && !v.reach[6],
         "after the fold : idom(F4)=idom(F7)=idom(F11)=F2 , F3/F6 dormant");
  }
  {
    // fold F2 the other way : the parse side takes the whole stage
    CD_state_t st;
    CD_load(st);
    CD_apply_key(st, 'j');
    CD_apply_key(st, 'j');
    CD_apply_key(st, 'c');
    CD_view_t v;
    CD_recompute(st, v);
    fact(v.reach_count == 10 && v.total == 44,
         "folding emit : 10 live functions , total cost 44");
    fact(v.idom[4] == 1 && v.idom[8] == 1 && v.idom[11] == 1 && v.reach[2] &&
             !v.reach[5] && !v.reach[13] && !v.reach[9],
         "after folding emit : F4/F8/F11 re-root under F1 , F9/F13 dormant");
  }
  {
    // fold-all : only main remains
    CD_state_t st;
    CD_load(st);
    CD_apply_key(st, 'C');
    CD_view_t v;
    CD_recompute(st, v);
    fact(v.reach_count == 3 && v.total == 9 && !v.reach[7] && !v.reach[11],
         "fold-all : only main and its two calls live ( cost 9 )");
  }
  {
    tui_app_t app = make_calldom_app();
    std::string frames;
    tui_host_t::run_scripted(app, "", 1, frames);
    fact(CD_last_digest(frames) == "[D] cu0 x32767 r15 t66 i0 d0 a0",
         "the opening frame : the full tree , cursor at main");
  }
  {
    tui_app_t app = make_calldom_app();
    std::string frames;
    tui_host_t::run_scripted(app, "j", 0, frames);
    fact(CD_last_digest(frames) == "[D] cu1 x32767 r15 t66 i0 d1 a0",
         "one 'j' : the cursor steps to parse ( depth 1 )");
  }
  {
    tui_app_t app = make_calldom_app();
    std::string frames;
    tui_host_t::run_scripted(app, "jc", 0, frames);
    fact(CD_last_digest(frames) == "[D] cu1 x32765 r13 t55 i0 d1 a0",
         "'jc' : parse folds -- the folded site stays live at depth 1");
  }
  {
    tui_app_t app = make_calldom_app();
    std::string frames;
    tui_host_t::run_scripted(app, "jjc", 0, frames);
    fact(CD_last_digest(frames) == "[D] cu2 x32763 r10 t44 i0 d1 a0",
         "'jjc' : emit folds -- 10 functions live , cost 44");
  }
  {
    tui_app_t app = make_calldom_app();
    std::string frames;
    tui_host_t::run_scripted(app, "jjca", 0, frames);
    const std::string got = CD_last_digest(frames);
    fact(got == "[D] cu2 x32763 r10 t44 i0 d1 a1",
         "'jjca' : the dominator overlay lights on the folded cursor");
    const std::string one =
        frames.substr(frames.size() - CD_frame_bytes, CD_frame_bytes);
    fact(one.find("dorm") != std::string::npos,
         "the dormant row paints 'dorm' under the overlay");
  }
  {
    tui_app_t app = make_calldom_app();
    std::string frames;
    tui_host_t::run_scripted(app, "a", 0, frames);
    fact(CD_last_digest(frames) == "[D] cu0 x32767 r15 t66 i0 d0 a1",
         "'a' at main : the overlay lights , idom F0");
  }
  {
    tui_app_t app = make_calldom_app();
    std::string frames;
    tui_host_t::run_scripted(app, "jkk", 0, frames);
    fact(CD_last_digest(frames) == "[D] cu14 x32767 r15 t66 i13 d3 a0",
         "'jkk' : the cursor wraps past the list onto done ( depth 3 )");
  }
  {
    tui_app_t app = make_calldom_app();
    std::string frames;
    tui_host_t::run_scripted(app, "jcjxc", 0, frames);
    CD_model_t model;
    model.load();
    for (char k : std::string("jcjxc"))
      model.key(k);
    fact(CD_last_digest(frames) == model.digest(),
         "a mixed 5-key script : the model reproduces the app digest");
  }
  {
    // three DIFFERENT scripts render DIFFERENT frames
    tui_app_t a1 = make_calldom_app();
    tui_app_t a2 = make_calldom_app();
    tui_app_t a3 = make_calldom_app();
    std::string f1, f2, f3;
    tui_host_t::run_scripted(a1, "j", 2, f1);
    tui_host_t::run_scripted(a2, "C", 2, f2);
    tui_host_t::run_scripted(a3, "a", 2, f3);
    fact(f1 != f2 && f2 != f3 && f1 != f3,
         "scripts j / C / a render three different frame streams");
    tui_app_t a4 = make_calldom_app();
    tui_app_t a5 = make_calldom_app();
    std::string f4, f5;
    tui_host_t::run_scripted(a4, "jjc", 2, f4);
    tui_host_t::run_scripted(a5, "jc", 2, f5);
    fact(f4 != f5, "script jjc vs jc differ ( emit vs parse folded )");
  }
  {
    tui_app_t app = make_calldom_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app, "", 5, frames);
    fact(steps == 5 && frames.size() == 5 * CD_frame_bytes,
         "an empty script with settle 5 renders 5 idle frames");
    fact(frames.substr(0, CD_frame_bytes) != frames.substr(3 * CD_frame_bytes),
         "idle frames animate (the pulse turns) but the digest holds");
    fact(CD_last_digest(frames) == "[D] cu0 x32767 r15 t66 i0 d0 a0",
         "5 idle ticks leave the state untouched");
  }
  {
    tui_app_t a1 = make_calldom_app();
    tui_app_t a2 = make_calldom_app();
    std::string f1, f2;
    tui_host_t::run_scripted(a1, "jjCajkx", 4, f1);
    tui_host_t::run_scripted(a2, "jjCajkx", 4, f2);
    fact(f1 == f2, "the same script twice renders byte-identical streams");
    const char *why = "";
    fact(CD_audit_frames(f1, 11, why),
         "the 11-frame stream audits clean (24x80 , CSI-clean , prefix)");
  }
  {
    tui_app_t a1 = make_calldom_app();
    tui_app_t a2 = make_calldom_app();
    std::string f1, f2;
    tui_host_t::run_scripted(a1, "zzz", 1, f1);
    tui_host_t::run_scripted(a2, "", 1, f2);
    fact(CD_last_digest(f1) == CD_last_digest(f2),
         "unknown keys leave the digest untouched");
  }
  {
    tui_app_t app = make_calldom_app();
    std::string frames;
    tui_host_t::run_scripted(app, "jjCajk", 0, frames);
    std::string frames2;
    tui_host_t::run_scripted(app, "o", 0, frames2);
    fact(CD_last_digest(frames2) == "[D] cu0 x32767 r15 t66 i0 d0 a0",
         "'o' after six actions restores the opening digest");
  }
  {
    // the end-to-end piped face : the capture ends in the goodbye frame
    tui_host_t host_a;
    tui_app_t app = make_calldom_app();
    std::string capture;
    host_a.run_piped(app, "jq", 2, capture);
    tui_host_t host_b;
    tui_app_t app2 = make_calldom_app();
    std::string capture2;
    host_b.run_piped(app2, "aq", 2, capture2);
    const bool whole =
        capture.size() >= CD_frame_bytes && capture2.size() >= CD_frame_bytes;
    fact(whole,
         "run_piped captures whole frames end-to-end (both queues live)");
    const std::string tail =
        whole ? capture.substr(capture.size() - CD_frame_bytes) : std::string();
    const std::string tail2 =
        whole ? capture2.substr(capture2.size() - CD_frame_bytes)
              : std::string();
    fact(whole && tail.compare(0, 7, "\x1b[2J\x1b[H") == 0 &&
             tail.find("CALLDOM closed") != std::string::npos,
         "the piped capture ends in the whole CALLDOM goodbye frame");
    fact(whole && tail.compare(0, 87, tail2, 0, 87) == 0,
         "both piped scripts end on the same goodbye title line");
  }
  {
    tui_app_t app = make_calldom_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app, "q", 0, frames);
    fact(steps == 0, "'q' quits before the first counted step (goodbye last)");
  }
  {
    // the fold guard : main can not fold
    CD_state_t st;
    CD_load(st);
    CD_apply_key(st, 'c');
    fact(st.expanded[0] &&
             st.msg == "main can not fold -- the stage needs its entry",
         "'c' at main is refused with the guard message");
  }
  std::printf("calldom: %d facts, %d failed\n", total, failed);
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
inline int run_test_graph_users_tui_inter_agent_g_usage_calldom(int argc,
                                                                char **argv) {
  (void)argc;
  (void)argv;
  // ( 0 , 0 ) = the entry 's own defaults ( the rounds count + the golden seed
  // ) .
  return run_calldom_selffuzz(0, 0);
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_g_calldom_FILE_
