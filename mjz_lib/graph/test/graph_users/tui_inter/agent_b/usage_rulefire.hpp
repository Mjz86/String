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
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_b_rulefire_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_b_rulefire_FILE_
#include "../../../../../byte_str/formatting/format.hpp"
#include "../../../../toposort.hpp"
#include "../../../tui_host.hpp"

// LIVE COMPILER REPL project 4 -- RULEFIRE ( agent_b , the toposort
// family face : the layered Kahn of toposort_acyclic ) : a rule-typing
// automaton . typing "a->b" teaches the automaton that the rule a
// fires only after b 's inputs are fed -- every committed rule joins a
// growing production graph and EVERY commit re-runs the whole family
// stack live : lib topological order
// ( calculate_acyclic_graph_topological_sort_components -- the firing
// queue , tail-padded with -1 for the cycle members and everyone
// downstream ) and the lib parallel tiers
// ( calculate_acyclic_graph_topological_sort_waves -- the waves a
// dataflow machine could fire together ) -- the frame shows the
// automaton 's answer refreshed per keystroke . the app state rides
// the std::function 's captures ( cause : the typed keys ; effect :
// the frame ) .
namespace mjz::graph_ns::test_ns {
namespace rulefire_detail {

using namespace mjz;
using namespace mjz::graph_ns;

inline constexpr uintlen_t rulefire_frame_bytes = uintlen_t(7 + 24 * 81);
inline constexpr uintlen_t rulefire_max_nodes = 26;
inline constexpr uintlen_t rulefire_max_arcs = 32;
inline constexpr uintlen_t rulefire_buf_max = 12;
inline constexpr uintlen_t rulefire_hist_max = 24;

inline void rulefire_pad(const std::string &line, std::string &out) noexcept {
  const std::string fixed = line.substr(0, 80);
  out += fixed;
  if (fixed.size() < 80)
    out.append(80 - fixed.size(), ' ');
  out += '\n';
}

template <class StrT>
inline std::string rulefire_std_str(const StrT &s) noexcept {
  return std::string(s.data(), s.data() + s.length());
}

// the automaton 's memory : one committed line "x->y" ( or "x>y" ) adds
// the arc x->y ( deduplicated ) . letters become nodes in
// first-appearance order . both the app and the fuzz model parse with
// the SAME rules ( the model reimplements them over its own
// structures ) .
struct rulefire_state_t {
  std::string names{};                        // letters , first seen order
  std::vector<std::vector<uintlen_t>> succ{}; // node -> the rules it feeds
  std::vector<std::string> hist{};            // committed lines
  std::string buffer{};
  std::string msg{"type a rule like a->b , ENTER re-fires the automaton"};
  bool overlay{}; // '#' : the fanout rows vs the wave seats
  bool quit{};
  uintlen_t tick{};
  uintlen_t arcs{};

  uintlen_t node_of(char c) noexcept {
    for (uintlen_t i = 0; i < names.size(); ++i)
      if (names[i] == c)
        return i;
    names.push_back(c);
    succ.push_back({});
    return uintlen_t(names.size() - 1);
  }
  bool has_node(char c) const noexcept {
    return names.find(c) != std::string::npos;
  }
  bool add_edge(uintlen_t a, uintlen_t b) noexcept {
    for (uintlen_t t : succ[a])
      if (t == b)
        return false;
    succ[a].push_back(b);
    ++arcs;
    return true;
  }
  void load_fresh() noexcept {
    names.clear();
    succ.clear();
    hist.clear();
    buffer.clear();
    msg = "type a rule like a->b , ENTER re-fires the automaton";
    overlay = false;
    quit = false;
    arcs = 0;
  }
  bool commit(const std::string &line) noexcept {
    uintlen_t lo = 0;
    uintlen_t hi = uintlen_t(line.size());
    while (lo < hi && line[lo] == ' ')
      ++lo;
    while (hi > lo && line[hi - 1] == ' ')
      --hi;
    if (lo >= hi) {
      msg = "an empty line -- the automaton waits";
      return false;
    }
    uintlen_t arrow = uintlen_t(std::string::npos);
    for (uintlen_t i = lo; i < hi; ++i)
      if (line[i] == '>') {
        arrow = i;
        break;
      }
    if (arrow == uintlen_t(std::string::npos) || arrow == lo) {
      msg = "a rule needs '->' ( like a->b )";
      return false;
    }
    if (arrow + 2 != hi || line[arrow + 1] < 'a' || line[arrow + 1] > 'z') {
      msg = "the right side must be one letter a..z";
      return false;
    }
    uintlen_t lh = arrow - 1;
    if (lh > lo && line[lh] == '-')
      --lh;
    if (lh != lo || line[lo] < 'a' || line[lo] > 'z') {
      msg = "the left side must be one letter a..z";
      return false;
    }
    if (arcs >= rulefire_max_arcs) {
      msg = "the rule arena is full -- 32 arcs";
      return false;
    }
    const uintlen_t a = node_of(line[lo]);
    const uintlen_t b = node_of(line[arrow + 1]);
    if (!add_edge(a, b)) {
      msg = "duplicate rule -- the automaton already knows it";
      return false;
    }
    if (a == b) {
      msg = "ok -- '";
      msg += line[lo];
      msg += "' feeds itself : the automaton will refuse it";
    } else {
      msg = "ok -- '";
      msg += line[lo];
      msg += "' fires before '";
      msg += line[arrow + 1];
      msg += "'";
    }
    return true;
  }
};

// the live recompute : the lib family stack over the CURRENT rules .
struct rulefire_view_t {
  std::vector<uintlen_t> order{}; // the firing queue ( -1 tail = refused )
  uintlen_t waves{};              // the parallel tier count
  uintlen_t fired{};              // nodes that can fire
  uintlen_t refused{};            // blocked ( cycles + downstream )
  traversal_result_t<> tiers{};   // one row per wave
};

inline void rulefire_recompute(const rulefire_state_t &st,
                               rulefire_view_t &v) noexcept {
  v = rulefire_view_t{};
  const uintlen_t n = uintlen_t(st.names.size());
  if (!n)
    return;
  const traversal_result_t<> f = make_basic_forest(st.succ);
  const auto res = calculate_acyclic_graph_topological_sort_components(f);
  v.order = res.first;
  v.waves = res.second;
  for (uintlen_t i = 0; i < v.order.size(); ++i) {
    if (v.order[i] == uintlen_t(-1))
      ++v.refused;
    else
      ++v.fired;
  }
  v.tiers = calculate_acyclic_graph_topological_sort_waves(f);
}

inline std::string rulefire_digest(const rulefire_state_t &st,
                                   const rulefire_view_t &v) noexcept {
  std::string out = "[D] n";
  out += std::to_string(unsigned(st.names.size()));
  out += " r";
  out += std::to_string(unsigned(st.arcs));
  out += " f";
  out += std::to_string(unsigned(v.fired));
  out += " b";
  out += std::to_string(unsigned(v.refused));
  out += " w";
  out += std::to_string(unsigned(v.waves));
  out += " x";
  if (v.fired)
    out += std::to_string(unsigned(v.order[0]));
  else
    out += '-';
  out += " y";
  if (v.fired)
    out += std::to_string(unsigned(v.order[v.fired - 1]));
  else
    out += '-';
  out += " h";
  out += std::to_string(unsigned(st.hist.size()));
  out += " i";
  out += std::to_string(unsigned(st.buffer.size()));
  out += " v";
  out += std::to_string(unsigned(st.overlay ? 1u : 0u));
  return out;
}

inline void rulefire_apply_key(rulefire_state_t &st, char key) noexcept {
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
      st.msg = "empty line -- the automaton waits";
      return;
    }
    if (st.hist.size() >= rulefire_hist_max) {
      st.msg = "history full -- 24 lines";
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
    st.msg = "the automaton forgets every rule -- empty memory";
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
    st.msg = "undo -- the last rule vanishes , the automaton re-fires";
    return;
  }
  if (key == '#') {
    st.overlay = !st.overlay;
    st.msg =
        st.overlay ? "overlay : the wave seats" : "overlay : the fanout rows";
    return;
  }
  if (key >= 0x20 && key < 0x7f) {
    if (st.buffer.size() >= rulefire_buf_max) {
      st.msg = "line cap -- 12 chars";
      return;
    }
    st.buffer.push_back(key);
    st.msg = "typing ...";
    return;
  }
}

inline void rulefire_render(const rulefire_state_t &st,
                            std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const char pulse[4] = {'|', '/', '-', '\\'};
  std::string title = "RULEFIRE -- the live rule automaton ";
  title += pulse[st.tick % 4];
  rulefire_pad(std::string(80, ' ').replace((80 - title.size()) / 2,
                                            title.size(), title),
               out);
  rulefire_pad(" a->b ENTER | !=reset @=undo #=fire/waves q=quit", out);
  rulefire_view_t v;
  rulefire_recompute(st, v);
  std::string hud = rulefire_std_str(mjz::bstr_ns::format_ns::format(
      mjz::bstr_ns::format_ns::fmt_litteral_ns::operator_fmt<
          version_t{}, " nodes {}/26 rules {}/32 waves {} fired {} "
                       "blocked {}">(),
      unsigned(st.names.size()), unsigned(st.arcs), unsigned(v.waves),
      unsigned(v.fired), unsigned(v.refused)));
  rulefire_pad(" " + hud, out);
  rulefire_pad(" >> " + st.buffer + "_", out);
  rulefire_pad(" " + st.msg, out);
  // the rules : the last 12 committed lines
  const uintlen_t shown = uintlen_t(st.hist.size());
  const uintlen_t first = shown > 12 ? shown - 12 : 0;
  for (uintlen_t i = first; i < shown; ++i)
    rulefire_pad(std::string("  ") + std::to_string(unsigned(i)) + ": " +
                     st.hist[i],
                 out);
  for (uintlen_t i = shown > 12 ? uintlen_t(12) : shown; i < 12; ++i)
    rulefire_pad("", out);
  // the firing queue : ordered letters , then the refused letters
  std::string fire = " fire:";
  for (uintlen_t i = 0; i < v.fired && fire.size() < 70; ++i) {
    fire += ' ';
    fire += st.names[v.order[i]];
  }
  if (!v.fired)
    fire += " ( nothing fires )";
  rulefire_pad(fire, out);
  std::string refuse = " refuse:";
  uintlen_t refcount = 0;
  for (uintlen_t i = 0; i < st.names.size() && refuse.size() < 70; ++i) {
    bool fired = false;
    for (uintlen_t j = 0; j < v.fired; ++j)
      if (v.order[j] == i)
        fired = true;
    if (!fired) {
      refuse += ' ';
      refuse += st.names[i];
      ++refcount;
    }
  }
  if (!refcount)
    refuse += " none -- every rule fires";
  rulefire_pad(refuse, out);
  // the parallel tiers : wave k fires together
  std::string waves = " waves:";
  auto tiers = v.tiers.range();
  for (uintlen_t w = 0; w < v.tiers.node_count() && waves.size() < 72; ++w) {
    waves += ' ';
    waves += std::to_string(unsigned(w + 1));
    waves += ':';
    for (uintlen_t member : tiers[w])
      waves += st.names[member];
  }
  if (!v.waves)
    waves += " none -- the arcs never go quiet";
  rulefire_pad(waves, out);
  // the overlay row : the fanout per node , or the wave seat per node
  std::string ov;
  if (st.overlay) {
    ov = " seats:";
    for (uintlen_t i = 0; i < st.names.size() && ov.size() < 70; ++i) {
      ov += " ";
      ov += st.names[i];
      ov += ":w";
      uintlen_t seat = uintlen_t(-1);
      for (uintlen_t w = 0; w < v.tiers.node_count(); ++w)
        for (uintlen_t member : tiers[w])
          if (member == i)
            seat = w + 1;
      if (seat == uintlen_t(-1))
        ov += '-';
      else
        ov += std::to_string(unsigned(seat));
    }
  } else {
    ov = " fanout:";
    for (uintlen_t i = 0; i < st.names.size() && ov.size() < 70; ++i) {
      ov += " ";
      ov += st.names[i];
      ov += '>';
      if (st.succ[i].empty())
        ov += '-';
      for (uintlen_t t : st.succ[i])
        ov += st.names[t];
    }
  }
  rulefire_pad(ov, out);
  rulefire_pad(" " + rulefire_digest(st, v), out);
  rulefire_pad(" the automaton fires a rule only after everything it "
               "needs fired",
               out);
  rulefire_pad("", out);
  while (out.size() < rulefire_frame_bytes)
    rulefire_pad("", out);
  out.resize(rulefire_frame_bytes);
}

} // namespace rulefire_detail

// the app face : the closure 's captures ARE the state .
inline tui_app_t make_rulefire_app() noexcept {
  rulefire_detail::rulefire_state_t st{};
  st.load_fresh();
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      rulefire_detail::rulefire_apply_key(st, key);
    ++st.tick;
    rulefire_detail::rulefire_render(st, io);
    if (st.quit) {
      const std::string bye_title = "RULEFIRE closed -- the order holds";
      const std::string bye_line = std::string(80, ' ').replace(
          (80 - bye_title.size()) / 2, bye_title.size(), bye_title);
      io.replace(uintlen_t(7), 80, bye_line);
      return false;
    }
    return true;
  };
  return app;
}

namespace rulefire_detail {

inline bool rulefire_audit_frames(const std::string &frames,
                                  uintlen_t expect_count, const char *&why) {
  why = "";
  if (frames.size() % rulefire_frame_bytes != 0) {
    why = "frame stream is not a whole number of 1951-byte frames";
    return false;
  }
  const uintlen_t count = frames.size() / rulefire_frame_bytes;
  if (count != expect_count) {
    why = "frame count mismatch";
    return false;
  }
  for (uintlen_t frame = 0; frame < count; ++frame) {
    const std::string one = frames.substr(
        uintlen_t(frame) * rulefire_frame_bytes, rulefire_frame_bytes);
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

inline std::string rulefire_last_digest(const std::string &frames) {
  if (frames.size() < rulefire_frame_bytes)
    return "";
  const std::string last =
      frames.substr(frames.size() - rulefire_frame_bytes, rulefire_frame_bytes);
  const uintlen_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  const uintlen_t end = last.find('\n', hit);
  std::string out = last.substr(hit, end - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}

inline uint64_t rulefire_next(uint64_t &state) noexcept {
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
// layered Kahn ( its own indegree rows , its own wave queue , a plain
// vector instead of the kernel 's packed arena ) -- no shared code
// with the app 's transition path , the same documented semantics .
struct rulefire_model_t {
  std::string names{};
  std::vector<std::vector<uintlen_t>> succ{};
  std::vector<std::string> hist{};
  std::string buffer{};
  bool overlay{};

  void load_fresh() {
    names.clear();
    succ.clear();
    hist.clear();
    buffer.clear();
    overlay = false;
  }
  uintlen_t node_of(char c) {
    for (uintlen_t i = 0; i < names.size(); ++i)
      if (names[i] == c)
        return i;
    names.push_back(c);
    succ.push_back({});
    return uintlen_t(names.size() - 1);
  }
  bool add_edge(uintlen_t a, uintlen_t b) {
    for (uintlen_t t : succ[a])
      if (t == b)
        return false;
    succ[a].push_back(b);
    return true;
  }
  bool commit(const std::string &line) {
    uintlen_t lo = 0;
    uintlen_t hi = uintlen_t(line.size());
    while (lo < hi && line[lo] == ' ')
      ++lo;
    while (hi > lo && line[hi - 1] == ' ')
      --hi;
    if (lo >= hi)
      return false;
    uintlen_t arrow = uintlen_t(std::string::npos);
    for (uintlen_t i = lo; i < hi; ++i)
      if (line[i] == '>') {
        arrow = i;
        break;
      }
    if (arrow == uintlen_t(std::string::npos) || arrow == lo ||
        arrow + 2 != hi || line[arrow + 1] < 'a' || line[arrow + 1] > 'z')
      return false;
    uintlen_t lh = arrow - 1;
    if (lh > lo && line[lh] == '-')
      --lh;
    if (lh != lo || line[lo] < 'a' || line[lo] > 'z')
      return false;
    if (arc_count() >= rulefire_max_arcs)
      return false;
    const uintlen_t a = node_of(line[lo]);
    const uintlen_t b = node_of(line[arrow + 1]);
    return add_edge(a, b);
  }
  uintlen_t arc_count() const {
    uintlen_t n = 0;
    for (const auto &row : succ)
      n += uintlen_t(row.size());
    return n;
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
      if (hist.size() < rulefire_hist_max && commit(buffer))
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
      return;
    }
    if (k == '#') {
      overlay = !overlay;
      return;
    }
    if (k >= 0x20 && k < 0x7f && buffer.size() < rulefire_buf_max)
      buffer.push_back(k);
  }
  // its own layered Kahn : seeds in id order , waves in queue order .
  void kahn(std::vector<uintlen_t> &order, uintlen_t &wave_count,
            std::vector<std::vector<uintlen_t>> &layers) const {
    const uintlen_t n = uintlen_t(succ.size());
    order.clear();
    layers.clear();
    wave_count = 0;
    if (!n)
      return;
    std::vector<uintlen_t> indeg(n, 0);
    for (uintlen_t i = 0; i < n; ++i)
      for (uintlen_t to : succ[i])
        ++indeg[to];
    std::vector<uintlen_t> cur;
    for (uintlen_t i = 0; i < n; ++i)
      if (!indeg[i])
        cur.push_back(i);
    while (!cur.empty()) {
      layers.push_back(cur);
      ++wave_count;
      std::vector<uintlen_t> next;
      for (uintlen_t u : cur) {
        order.push_back(u);
        for (uintlen_t to : succ[u])
          if (!--indeg[to])
            next.push_back(to);
      }
      cur.swap(next);
    }
  }
  std::string digest() const {
    std::vector<uintlen_t> order;
    std::vector<std::vector<uintlen_t>> layers;
    uintlen_t wave_count = 0;
    kahn(order, wave_count, layers);
    const uintlen_t n = uintlen_t(names.size());
    const uintlen_t fired = uintlen_t(order.size());
    const uintlen_t refused = n - fired;
    std::string out = "[D] n";
    out += std::to_string(unsigned(n));
    out += " r";
    out += std::to_string(unsigned(arc_count()));
    out += " f";
    out += std::to_string(unsigned(fired));
    out += " b";
    out += std::to_string(unsigned(refused));
    out += " w";
    out += std::to_string(unsigned(wave_count));
    out += " x";
    if (fired)
      out += std::to_string(unsigned(order[0]));
    else
      out += '-';
    out += " y";
    if (fired)
      out += std::to_string(unsigned(order[fired - 1]));
    else
      out += '-';
    out += " h";
    out += std::to_string(unsigned(hist.size()));
    out += " i";
    out += std::to_string(unsigned(buffer.size()));
    out += " v";
    out += std::to_string(unsigned(overlay ? 1u : 0u));
    return out;
  }
};

} // namespace rulefire_detail

// >= 1000 deterministic seeded checks : the lib toposort stack vs the
// replay oracle ( order , wave tiers , blocked set ) on random rule
// graphs , plus random key scripts replayed app-vs-model .
inline int run_rulefire_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  using namespace rulefire_detail;
  uint64_t state = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks = 0;
  uintlen_t fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 1000;
  // arm A : random rule graphs -- the lib stack vs the oracle
  for (uintlen_t round = 0; round < rounds; ++round) {
    const uintlen_t n = uintlen_t(1 + rulefire_next(state) % 12u);
    const uintlen_t m = uintlen_t(rulefire_next(state) % 24u);
    std::vector<std::vector<uintlen_t>> succ(n);
    for (uintlen_t k = 0; k < m; ++k) {
      const uintlen_t a = uintlen_t(rulefire_next(state) % n);
      const uintlen_t b = uintlen_t(rulefire_next(state) % n);
      bool dup = false;
      for (uintlen_t t : succ[a])
        if (t == b)
          dup = true;
      if (!dup)
        succ[a].push_back(b);
    }
    rulefire_state_t st;
    st.load_fresh();
    for (uintlen_t i = 0; i < n; ++i) {
      st.node_of(char('a' + int(i % rulefire_max_nodes)));
      st.succ[i] = succ[i];
      st.arcs += uintlen_t(succ[i].size());
    }
    if (st.names.size() != n)
      continue;
    rulefire_view_t v;
    rulefire_recompute(st, v);
    rulefire_model_t m2;
    m2.load_fresh();
    for (uintlen_t i = 0; i < n; ++i) {
      m2.node_of(st.names[i]);
      m2.succ[i] = succ[i];
    }
    std::vector<uintlen_t> morder;
    std::vector<std::vector<uintlen_t>> layers;
    uintlen_t mwave = 0;
    m2.kahn(morder, mwave, layers);
    ++checks;
    if (mwave != v.waves)
      ++fails;
    ++checks;
    {
      bool order_ok = morder.size() <= v.order.size();
      for (uintlen_t j = 0; j < morder.size(); ++j)
        if (morder[j] != v.order[j])
          order_ok = false;
      for (uintlen_t j = morder.size(); j < v.order.size(); ++j)
        if (v.order[j] != uintlen_t(-1))
          order_ok = false;
      if (!order_ok)
        ++fails;
    }
    ++checks;
    if (uintlen_t(morder.size()) != v.fired ||
        n - uintlen_t(morder.size()) != v.refused)
      ++fails;
    // the tiers : lib rows vs oracle layers
    auto trows = v.tiers.range();
    ++checks;
    if (v.tiers.node_count() != layers.size())
      ++fails;
    for (uintlen_t w = 0; w < layers.size(); ++w) {
      ++checks;
      if (uintlen_t(trows[w].size()) != layers[w].size())
        ++fails;
      uintlen_t e = 0;
      for (uintlen_t member : trows[w]) {
        ++checks;
        if (member != layers[w][e])
          ++fails;
        ++e;
      }
    }
    // every fired node 's preds fired earlier ( the order is legal )
    for (uintlen_t i = 0; i < n; ++i) {
      std::vector<uintlen_t> pos(n, uintlen_t(-1));
      for (uintlen_t j = 0; j < morder.size(); ++j)
        pos[morder[j]] = j;
      ++checks;
      bool legal = true;
      for (uintlen_t j = 0; j < n; ++j)
        if (pos[j] == uintlen_t(-1) && pos[i] != uintlen_t(-1))
          for (uintlen_t to : succ[j])
            if (to == i)
              legal = false; // a blocked pred cannot feed a fired node
      if (!legal)
        ++fails;
    }
    // the digest strings agree
    ++checks;
    if (m2.digest() != rulefire_digest(st, v))
      ++fails;
  }
  // arm B : random key scripts through the real app vs the model
  const std::string key_bag = "abc->\n!@#xyz-";
  for (uintlen_t round = 0; round < rounds; ++round) {
    rulefire_model_t model;
    model.load_fresh();
    std::string script;
    const uintlen_t len = uintlen_t(5 + rulefire_next(state) % 22u);
    for (uintlen_t idx = 0; idx < len; ++idx)
      script += key_bag[uintlen_t(rulefire_next(state) % key_bag.size())];
    tui_app_t app = make_rulefire_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 3, frames);
    for (char k : script)
      model.key(k);
    ++checks;
    if (rulefire_last_digest(frames) != model.digest())
      ++fails;
    const char *why = "";
    ++checks;
    if (!rulefire_audit_frames(frames, uintlen_t(script.size() + 3), why))
      ++fails;
  }
  std::printf("rulefire self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(fails);
}

// 20+ hand-pinned deterministic facts : the family contracts , the
// rule language , and the input-driven transitions ( scripts drive
// frames ) .
inline bool run_rulefire_facts() noexcept {
  using namespace rulefire_detail;
  int total = 0;
  int failed = 0;
  auto fact = [&](bool ok, const char *desc) {
    ++total;
    failed += !ok;
    std::printf("rulefire: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  };
  {
    // the family contracts on the hand shapes
    std::vector<std::vector<uintlen_t>> dag{{1, 2}, {3}, {3}, {}};
    const auto res = calculate_acyclic_graph_topological_sort_components(
        make_basic_forest(dag));
    fact(res.second == 3 && res.first.size() == 4 && res.first[0] == 0 &&
             res.first[1] == 1 && res.first[2] == 2 && res.first[3] == 3,
         "the diamond DAG : order 0 1 2 3 over three waves");
    const auto tiers =
        calculate_acyclic_graph_topological_sort_waves(make_basic_forest(dag));
    fact(tiers.node_count() == 3 && tiers.edge_count() == 4 &&
             tiers.get_row_of(0).size() == 1 && tiers.get_row_of(1).size() == 2,
         "the diamond DAG : wave 1 = {a} , wave 2 = {b,c} , wave 3 = {d}");
    std::vector<std::vector<uintlen_t>> cyc{{1}, {0}, {}};
    const auto cres = calculate_acyclic_graph_topological_sort_components(
        make_basic_forest(cyc));
    fact(cres.second == 1 && cres.first.size() == 3 && cres.first[0] == 2 &&
             cres.first[1] == uintlen_t(-1) && cres.first[2] == uintlen_t(-1),
         "the two-rule cycle : only the outsider fires , -1s trail");
    std::vector<std::vector<uintlen_t>> self1{{0}, {}};
    const auto sres = calculate_acyclic_graph_topological_sort_components(
        make_basic_forest(self1));
    fact(sres.second == 1 && sres.first[0] == 1 &&
             sres.first[1] == uintlen_t(-1),
         "the self-feeding rule : the automaton refuses it ( -1 )");
    std::vector<std::vector<uintlen_t>> lone{{}};
    const auto lres = calculate_acyclic_graph_topological_sort_components(
        make_basic_forest(lone));
    fact(lres.second == 1 && lres.first.size() == 1 && lres.first[0] == 0,
         "a lone letter fires in wave 1");
    std::vector<std::vector<uintlen_t>> down{{1}, {2}, {1}, {}};
    const auto dres = calculate_acyclic_graph_topological_sort_components(
        make_basic_forest(down));
    fact(dres.first.size() == 4 && dres.first[0] == 0 && dres.first[1] == 3 &&
             dres.first[2] == uintlen_t(-1) && dres.first[3] == uintlen_t(-1),
         "downstream of a cycle : the free pair fires , the ring never does");
    std::vector<std::vector<uintlen_t>> empty;
    const auto eres = calculate_acyclic_graph_topological_sort_components(
        make_basic_forest(empty));
    fact(eres.first.empty() && eres.second == 0,
         "an empty memory : the empty order , zero waves");
  }
  {
    tui_app_t app = make_rulefire_app();
    std::string frames;
    tui_host_t::run_scripted(app, "", 1, frames);
    fact(rulefire_last_digest(frames) == "[D] n0 r0 f0 b0 w0 x- y- h0 i0 v0",
         "the opening memory : no rules , nothing to fire");
  }
  {
    tui_app_t app = make_rulefire_app();
    std::string frames;
    tui_host_t::run_scripted(app, "a->b\n", 1, frames);
    fact(rulefire_last_digest(frames) == "[D] n2 r1 f2 b0 w2 x0 y1 h1 i0 v0",
         "'a->b' : two letters , two waves , a fires first");
  }
  {
    tui_app_t app = make_rulefire_app();
    std::string frames;
    tui_host_t::run_scripted(app, "a->a\n", 1, frames);
    fact(rulefire_last_digest(frames) == "[D] n1 r1 f0 b1 w0 x- y- h1 i0 v0",
         "'a->a' : the self-feeding rule never fires ( blocked 1 )");
    const std::string frame = frames.substr(
        frames.size() - rulefire_frame_bytes, rulefire_frame_bytes);
    fact(frame.find(" refuse: a") != std::string::npos,
         "the refuse row names the blocked letter");
  }
  {
    tui_app_t app = make_rulefire_app();
    std::string frames;
    tui_host_t::run_scripted(app, "a->b\na->c\nb->d\nc->d\n", 1, frames);
    fact(rulefire_last_digest(frames) == "[D] n4 r4 f4 b0 w3 x0 y3 h4 i0 v0",
         "the diamond program : four rules fire over three waves");
  }
  {
    tui_app_t app = make_rulefire_app();
    std::string frames;
    tui_host_t::run_scripted(app, "a->b\nb->a\nc->b\n", 1, frames);
    fact(rulefire_last_digest(frames) == "[D] n3 r3 f1 b2 w1 x2 y2 h3 i0 v0",
         "the cycle program : only c fires ( x2 ) , a and b refuse");
  }
  {
    tui_app_t app = make_rulefire_app();
    std::string frames;
    tui_host_t::run_scripted(app, "a->b\nb->c\nc->a\nd->c\n", 1, frames);
    fact(rulefire_last_digest(frames) == "[D] n4 r4 f1 b3 w1 x3 y3 h4 i0 v0",
         "the ring with a feeder : only d fires , the ring never quiets");
  }
  {
    // typing alone : the buffer grows , the memory holds
    tui_app_t app = make_rulefire_app();
    std::string frames;
    tui_host_t::run_scripted(app, "a->", 1, frames);
    fact(rulefire_last_digest(frames) == "[D] n0 r0 f0 b0 w0 x- y- h0 i3 v0",
         "three keystrokes type 'a->' -- nothing committed yet");
  }
  {
    // the short form and the rubout
    tui_app_t app = make_rulefire_app();
    std::string frames;
    tui_host_t::run_scripted(app, "a>b\n", 1, frames);
    fact(rulefire_last_digest(frames) == "[D] n2 r1 f2 b0 w2 x0 y1 h1 i0 v0",
         "'a>b' ( no dash ) parses -- the same two-wave order");
    tui_app_t app2 = make_rulefire_app();
    std::string frames2;
    tui_host_t::run_scripted(app2,
                             "a-\x7f"
                             ">b\n",
                             1, frames2);
    fact(rulefire_last_digest(frames2) == "[D] n2 r1 f2 b0 w2 x0 y1 h1 i0 v0",
         "a rubout turns 'a-' into 'a>b' before the commit");
  }
  {
    // the overlay and the wave seats
    tui_app_t app = make_rulefire_app();
    std::string frames;
    tui_host_t::run_scripted(app, "a->b\na->c\n#", 1, frames);
    fact(rulefire_last_digest(frames) == "[D] n3 r2 f3 b0 w2 x0 y2 h2 i0 v1",
         "'#' flips the overlay ( digest v1 )");
    const std::string frame = frames.substr(
        frames.size() - rulefire_frame_bytes, rulefire_frame_bytes);
    fact(frame.find(" seats: a:w1 b:w2 c:w2") != std::string::npos,
         "the overlay row shows the wave seat per letter");
    tui_app_t app2 = make_rulefire_app();
    std::string frames2;
    tui_host_t::run_scripted(app2, "a->b\na->c\n", 1, frames2);
    const std::string frame2 = frames2.substr(
        frames2.size() - rulefire_frame_bytes, rulefire_frame_bytes);
    fact(frame2.find(" fanout: a>bc b>- c>-") != std::string::npos,
         "the fanout overlay shows a feeding b and c");
  }
  {
    // the undo and the reset
    tui_app_t app_a = make_rulefire_app();
    std::string frames_a;
    tui_host_t::run_scripted(app_a, "a->b\n", 2, frames_a);
    tui_app_t app_b = make_rulefire_app();
    std::string frames_b;
    tui_host_t::run_scripted(app_b, "a->b\na->c\n@", 2, frames_b);
    fact(rulefire_last_digest(frames_a) == rulefire_last_digest(frames_b) &&
             rulefire_last_digest(frames_a) ==
                 "[D] n2 r1 f2 b0 w2 x0 y1 h1 i0 v0",
         "'@' after two rules answers the one-rule digest");
    tui_app_t app_c = make_rulefire_app();
    std::string frames_c;
    tui_host_t::run_scripted(app_c, "a->b\nb->c\n#!\n", 2, frames_c);
    fact(rulefire_last_digest(frames_c) == "[D] n0 r0 f0 b0 w0 x- y- h0 i0 v0",
         "'!' wipes the memory -- the overlay resets too");
  }
  {
    // illegal lines flash and change nothing
    rulefire_state_t st;
    st.load_fresh();
    st.commit("ab");
    fact(st.msg == "a rule needs '->' ( like a->b )",
         "'ab' flashes -- no arrow");
    rulefire_state_t st2;
    st2.load_fresh();
    st2.commit("a->bb");
    fact(st2.msg == "the right side must be one letter a..z",
         "'a->bb' flashes -- one letter on the right");
    rulefire_state_t st3;
    st3.load_fresh();
    st3.commit("ab->c");
    fact(st3.msg == "the left side must be one letter a..z",
         "'ab->c' flashes -- one letter on the left");
    rulefire_state_t st4;
    st4.load_fresh();
    st4.commit("A->b");
    fact(st4.msg == "the left side must be one letter a..z",
         "'A->b' flashes -- lowercase letters only");
    rulefire_state_t st5;
    st5.load_fresh();
    st5.commit("a->B");
    fact(st5.msg == "the right side must be one letter a..z",
         "'a->B' flashes -- lowercase letters only");
    rulefire_state_t st6;
    st6.load_fresh();
    st6.commit("a->b");
    st6.commit("a->b");
    fact(st6.msg == "duplicate rule -- the automaton already knows it" &&
             st6.arcs == 1 && st6.names.size() == 2,
         "a repeated rule flashes -- the automaton keeps one copy");
    rulefire_state_t st7;
    st7.load_fresh();
    for (uintlen_t src = 0; src < 8; ++src)
      for (uintlen_t off = 0; off < 4; ++off) {
        std::string line(1, char('a' + int(src)));
        line += "->";
        line += char('a' + int((src + off + 1) % 8u));
        st7.commit(line);
      }
    st7.commit("z->y");
    fact(st7.msg == "the rule arena is full -- 32 arcs" && st7.arcs == 32 &&
             st7.names.size() == 8,
         "the 33rd rule flashes -- the arena holds 32 arcs");
  }
  {
    // 'q' only quits on an empty line
    tui_app_t app = make_rulefire_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app, "aq", 0, frames);
    fact(steps == 2, "'q' after 'a' just types -- no quit");
    tui_app_t app2 = make_rulefire_app();
    std::string frames2;
    const uintlen_t steps2 = tui_host_t::run_scripted(app2, "q", 0, frames2);
    fact(steps2 == 0, "'q' on an empty line quits without a settled frame");
  }
  {
    // three DIFFERENT scripts render DIFFERENT frames
    tui_app_t app_a = make_rulefire_app();
    tui_app_t app_b = make_rulefire_app();
    tui_app_t app_c = make_rulefire_app();
    std::string fa, fb, fc;
    tui_host_t::run_scripted(app_a, "a->b\n", 2, fa);
    tui_host_t::run_scripted(app_b, "b->a\n", 2, fb);
    tui_host_t::run_scripted(app_c, "a->a\n", 2, fc);
    fact(fa != fb && fb != fc && fa != fc,
         "scripts 'a->b' / 'b->a' / 'a->a' render three different streams");
    tui_app_t app_d = make_rulefire_app();
    tui_app_t app_e = make_rulefire_app();
    std::string fd, fe;
    tui_host_t::run_scripted(app_d, "a->b\n#", 2, fd);
    tui_host_t::run_scripted(app_e, "a->b\n@", 2, fe);
    fact(fd != fe, "script '#' vs '@' differ ( overlay vs undo flash )");
    tui_app_t app_f = make_rulefire_app();
    tui_app_t app_g = make_rulefire_app();
    std::string ff, fg;
    tui_host_t::run_scripted(app_f, "a->b\nc->a\n", 2, ff);
    tui_host_t::run_scripted(app_g, "a->b\na->c\n", 2, fg);
    fact(ff != fg,
         "script 'c->a' vs 'a->c' differ ( the arc lands elsewhere )");
  }
  {
    // determinism + the frame audit
    tui_app_t app_a = make_rulefire_app();
    tui_app_t app_b = make_rulefire_app();
    std::string frames_a, frames_b;
    tui_host_t::run_scripted(app_a, "a->b\nb->c\nc->a\n#", 4, frames_a);
    tui_host_t::run_scripted(app_b, "a->b\nb->c\nc->a\n#", 4, frames_b);
    fact(frames_a == frames_b,
         "the same script twice renders byte-identical frame streams");
    const char *why = "";
    fact(rulefire_audit_frames(
             frames_a, uintlen_t(std::string("a->b\nb->c\nc->a\n#").size() + 4),
             why),
         "the 20-frame stream audits clean (24x80 , CSI-clean , prefix)");
  }
  {
    // idle frames : the pulse turns , the digest holds
    tui_app_t app = make_rulefire_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app, "", 5, frames);
    fact(steps == 5 && frames.size() == 5 * rulefire_frame_bytes,
         "an empty script with settle 5 renders 5 idle frames");
    const std::string first = frames.substr(0, rulefire_frame_bytes);
    fact(first != frames.substr(3 * rulefire_frame_bytes),
         "idle frames animate (the pulse char turns) but the digest holds");
    fact(rulefire_last_digest(frames) == "[D] n0 r0 f0 b0 w0 x- y- h0 i0 v0",
         "5 idle ticks leave the state untouched");
  }
  {
    // the end-to-end piped face ( a fresh host per ride )
    tui_host_t host_a;
    tui_app_t app = make_rulefire_app();
    std::string capture;
    host_a.run_piped(app, "a->b\nq", 2, capture);
    tui_host_t host_b;
    tui_app_t app2 = make_rulefire_app();
    std::string capture2;
    host_b.run_piped(app2, "q", 2, capture2);
    const bool whole = capture.size() >= rulefire_frame_bytes &&
                       capture2.size() >= rulefire_frame_bytes;
    fact(whole,
         "run_piped captures whole frames end-to-end (both queues live)");
    const std::string tail1 =
        whole ? capture.substr(capture.size() - rulefire_frame_bytes)
              : std::string();
    const std::string tail2 =
        whole ? capture2.substr(capture2.size() - rulefire_frame_bytes)
              : std::string();
    fact(whole && tail1.compare(0, 7, "\x1b[2J\x1b[H") == 0 &&
             tail1.find("RULEFIRE closed") != std::string::npos,
         "the piped capture ends in the whole RULEFIRE goodbye frame");
    fact(whole && tail2.compare(0, 87, tail1, 0, 87) == 0,
         "both piped scripts end on the same goodbye title line");
  }
  std::printf("rulefire: %d facts, %d failed\n", total, failed);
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
inline int run_test_graph_users_tui_inter_agent_b_usage_rulefire(int argc,
                                                                 char **argv) {
  (void)argc;
  (void)argv;
  // ( 0 , 0 ) = the entry 's own defaults ( the rounds count + the golden seed
  // ) .
  return run_rulefire_selffuzz(0, 0);
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_b_rulefire_FILE_
