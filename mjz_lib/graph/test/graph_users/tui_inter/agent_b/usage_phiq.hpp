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
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_b_phiq_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_b_phiq_FILE_
#include "../../../../../byte_str/formatting/format.hpp"
#include "../../../../dom_dominators.hpp"
#include "../../../../idf_frontiers.hpp"
#include "../../../../ssa_phi_placement.hpp"
#include "../../../tui_host.hpp"

// LIVE COMPILER REPL project 1 -- PHIQ ( agent_b , the ssa_phi_placement +
// idf_frontiers + dom_dominators face ) : an expression REPL where every
// typed line lands in a block of a growing CFG . typing "x=a+b" defines x in
// the current block ; "if / else / fi" splits a diamond ; "do / od" opens a
// loop with a back edge -- and EVERY commit re-runs the whole family stack
// live : lib dominators ( calculate_dominators_from_entry ) , lib dominance
// frontiers ( calculate_dominance_frontiers_given_dominators ) and lib phi
// placement ( calculate_blocks_of_phis ) -- the frame shows the phis the SSA
// form will need , refreshed per keystroke . the app state rides the
// std::function 's captures ( cause : the typed keys ; effect : the frame ) .
namespace mjz::graph_ns::test_ns {
namespace phiq_detail {

using namespace mjz;
using namespace mjz::graph_ns;

inline constexpr uintlen_t phiq_frame_bytes = uintlen_t(7 + 24 * 81);
inline constexpr uintlen_t phiq_max_blocks = 20;
inline constexpr uintlen_t phiq_max_vars = 26;
inline constexpr uintlen_t phiq_max_ctrl = 8;
inline constexpr uintlen_t phiq_buf_max = 40;
inline constexpr uintlen_t phiq_hist_max = 64;

inline void phiq_pad(const std::string &line, std::string &out) noexcept {
  const std::string fixed = line.substr(0, 80);
  out += fixed;
  if (fixed.size() < 80)
    out.append(80 - fixed.size(), ' ');
  out += '\n';
}

template <class StrT> inline std::string phiq_std_str(const StrT &s) noexcept {
  return std::string(s.data(), s.data() + s.length());
}

// the growing program : one committed line -> block edits . both the app
// and the fuzz model parse with the SAME rules ( the model reimplements
// them over its own structures ) .
struct phiq_frame_t {
  char kind{}; // 'i' then-side open , 'e' else-side open , 'o' loop body
  uintlen_t t{};
  uintlen_t e{};
};

struct phiq_state_t {
  std::vector<char> tag{};                      // per block kind glyph
  std::vector<std::vector<uintlen_t>> succ{};   // block -> succ blocks
  std::vector<std::vector<uintlen_t>> defs{};   // block -> var ids
  std::vector<std::vector<uintlen_t>> reads{};  // block -> var ids
  std::vector<std::vector<uintlen_t>> writes{}; // var -> def blocks
  std::string names{};                          // var id -> letter
  std::vector<phiq_frame_t> ctrl{};
  std::vector<std::string> hist{}; // committed lines
  std::string buffer{};
  std::string msg{"type a line , ENTER rebuilds the SSA live"};
  bool overlay{}; // '#' : show the DF rows instead of the block reads
  bool quit{};
  uintlen_t tick{};
  uintlen_t cur_{}; // the block where the next line lands

  uintlen_t var_of(char c) noexcept {
    for (uintlen_t i = 0; i < names.size(); ++i)
      if (names[i] == c)
        return i;
    names.push_back(c);
    writes.push_back({});
    return uintlen_t(names.size() - 1);
  }
  bool has_var(char c) const noexcept {
    return names.find(c) != std::string::npos;
  }
  uintlen_t new_block(char k) noexcept {
    tag.push_back(k);
    succ.push_back({});
    defs.push_back({});
    reads.push_back({});
    return uintlen_t(tag.size() - 1);
  }
  bool add_edge(uintlen_t a, uintlen_t b) noexcept {
    for (uintlen_t t : succ[a])
      if (t == b)
        return false;
    succ[a].push_back(b);
    return true;
  }
  void push_read(uintlen_t blk, uintlen_t v) noexcept {
    for (uintlen_t r : reads[blk])
      if (r == v)
        return;
    reads[blk].push_back(v);
  }
  void load_fresh() noexcept {
    tag.clear();
    succ.clear();
    defs.clear();
    reads.clear();
    writes.clear();
    names.clear();
    ctrl.clear();
    hist.clear();
    buffer.clear();
    overlay = false;
    quit = false;
    msg = "type a line , ENTER rebuilds the SSA live";
    new_block('s');
    cur_ = 0;
  }
  bool commit(const std::string &line) noexcept {
    if (line == "if" || line == "do") {
      if (ctrl.size() >= phiq_max_ctrl) {
        msg = "the region stack is 8 deep -- close one first";
        return false;
      }
      if (line == "if") {
        if (tag.size() + 2 > phiq_max_blocks) {
          msg = "block arena full -- 20 blocks";
          return false;
        }
        const uintlen_t t = new_block('t');
        const uintlen_t e = new_block('e');
        add_edge(cur_, t);
        add_edge(cur_, e);
        ctrl.push_back(phiq_frame_t{'i', t, e});
        cur_ = t;
        msg = "diamond open -- typing lands in the then-block";
        return true;
      }
      if (tag.size() + 1 > phiq_max_blocks) {
        msg = "block arena full -- 20 blocks";
        return false;
      }
      const uintlen_t b = new_block('w');
      add_edge(cur_, b);
      ctrl.push_back(phiq_frame_t{'o', b, b});
      cur_ = b;
      msg = "loop open -- the back edge lands at 'od'";
      return true;
    }
    if (line == "else" || line == "fi" || line == "od") {
      if (ctrl.empty()) {
        msg = "no open region -- 'else' 'fi' 'od' need one";
        return false;
      }
      const phiq_frame_t top = ctrl.back();
      if (line == "else") {
        if (top.kind != 'i') {
          msg = "'else' needs the then side open";
          return false;
        }
        ctrl.back() = phiq_frame_t{'e', top.t, top.e};
        cur_ = top.e;
        msg = "else side -- typing lands there now";
        return true;
      }
      if (line == "fi") {
        if (top.kind != 'i' && top.kind != 'e') {
          msg = "'fi' needs an open diamond";
          return false;
        }
        if (tag.size() + 1 > phiq_max_blocks) {
          msg = "block arena full -- 20 blocks";
          return false;
        }
        const uintlen_t j = new_block('j');
        add_edge(top.t, j);
        add_edge(top.e, j);
        ctrl.pop_back();
        cur_ = j;
        msg = "diamond closed -- the join needs its phis";
        return true;
      }
      if (top.kind != 'o') {
        msg = "'od' needs an open loop";
        return false;
      }
      if (tag.size() + 1 > phiq_max_blocks) {
        msg = "block arena full -- 20 blocks";
        return false;
      }
      const uintlen_t a = new_block('l');
      add_edge(cur_, top.t); // the back edge
      add_edge(cur_, a);
      ctrl.pop_back();
      cur_ = a;
      msg = "loop closed -- the header now holds a phi";
      return true;
    }
    // assignment : "<var> = <rhs>" -- every lowercase letter of rhs reads
    const uintlen_t eq = uintlen_t(line.find('='));
    if (eq == uintlen_t(std::string::npos)) {
      msg = "a line needs '=' ( or if/else/fi/do/od )";
      return false;
    }
    uintlen_t lhs_pos = 0;
    while (lhs_pos < eq && line[lhs_pos] == ' ')
      ++lhs_pos;
    if (lhs_pos + 1 != eq || line[lhs_pos] < 'a' || line[lhs_pos] > 'z') {
      msg = "the left of '=' must be one letter a..z";
      return false;
    }
    // pre-collect the rhs letters so a full var arena rejects whole
    std::string rhs_letters;
    for (uintlen_t pos = eq + 1; pos < line.size(); ++pos)
      if (line[pos] >= 'a' && line[pos] <= 'z')
        rhs_letters.push_back(line[pos]);
    if (names.size() + (has_var(line[lhs_pos]) ? 0u : 1u) +
            uintlen_t(rhs_letters.size()) >
        phiq_max_vars) {
      msg = "var arena full -- 26 letters";
      return false;
    }
    const uintlen_t dst = var_of(line[lhs_pos]);
    for (char c : rhs_letters)
      push_read(cur_, var_of(c));
    bool wrote = false;
    for (uintlen_t d : defs[cur_])
      if (d == dst)
        wrote = true;
    if (!wrote)
      defs[cur_].push_back(dst);
    bool listed = false;
    for (uintlen_t w : writes[dst])
      if (w == cur_)
        listed = true;
    if (!listed)
      writes[dst].push_back(cur_);
    msg = "ok -- '";
    msg += line[lhs_pos];
    msg += "' defined in B";
    msg += std::to_string(unsigned(cur_));
    return true;
  }
};

// the live recompute : the lib family stack over the CURRENT program .
struct phiq_view_t {
  std::vector<uintlen_t> idom{};
  traversal_result_t<> df{};
  traversal_result_t<> phis{}; // var -> phi blocks
  uintlen_t phi_pairs{};
  uintlen_t df_entries{};
  bool well{true};
};

inline void phiq_recompute(const phiq_state_t &st, phiq_view_t &v) noexcept {
  v = phiq_view_t{};
  const uintlen_t n = uintlen_t(st.tag.size());
  if (!n)
    return;
  const traversal_result_t<> sf = make_basic_forest(st.succ);
  const traversal_result_t<> pf = sf.make_inv();
  v.well = sf.is_graph();
  v.idom = calculate_dominators_from_entry(uintlen_t(0), sf, pf);
  v.df = calculate_dominance_frontiers_given_dominators(v.idom, pf);
  v.df_entries = v.df.edge_count();
  const traversal_result_t<> wf = make_basic_forest(st.writes);
  v.phis = calculate_blocks_of_phis(
      v.df, wf, make_edgeless_graph(uintlen_t(st.writes.size())));
  v.phi_pairs = v.phis.edge_count();
}

inline std::string phiq_digest(const phiq_state_t &st,
                               const phiq_view_t &v) noexcept {
  std::string out = "[D] b";
  out += std::to_string(unsigned(st.tag.size()));
  out += " e";
  uintlen_t edges = 0;
  for (const auto &row : st.succ)
    edges += uintlen_t(row.size());
  out += std::to_string(unsigned(edges));
  out += " v";
  out += std::to_string(unsigned(st.names.size()));
  out += " p";
  out += std::to_string(unsigned(v.phi_pairs));
  out += " d";
  out += std::to_string(unsigned(v.df_entries));
  out += " n";
  out += std::to_string(unsigned(st.hist.size()));
  out += " i";
  out += std::to_string(unsigned(st.buffer.size()));
  out += " o";
  out += std::to_string(unsigned(st.overlay ? 1u : 0u));
  out += " w";
  out += std::to_string(unsigned(v.well ? 1u : 0u));
  return out;
}

inline void phiq_apply_key(phiq_state_t &st, char key) noexcept {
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
      st.msg = "empty line -- nothing to rebuild";
      return;
    }
    const std::string line = st.buffer;
    if (st.hist.size() >= phiq_hist_max) {
      st.msg = "history full -- 64 lines";
      st.buffer.clear();
      return;
    }
    if (st.commit(line))
      st.hist.push_back(line);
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
    st.msg = "the program resets -- entry block only";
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
    st.msg = "undo -- the last line vanishes , the SSA rebuilds";
    return;
  }
  if (key == '#') {
    st.overlay = !st.overlay;
    st.msg = st.overlay ? "DF overlay on -- the frontiers per block"
                        : "DF overlay off -- per-block reads";
    return;
  }
  if (key >= 0x20 && key < 0x7f) {
    if (st.buffer.size() >= phiq_buf_max) {
      st.msg = "line cap -- 40 chars";
      return;
    }
    st.buffer.push_back(key);
    st.msg = "typing ...";
    return;
  }
}

inline void phiq_render(const phiq_state_t &st, std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const char pulse[4] = {'|', '/', '-', '\\'};
  std::string title = "PHIQ -- the live SSA phi REPL ";
  title += pulse[st.tick % 4];
  phiq_pad(std::string(80, ' ').replace((80 - title.size()) / 2, title.size(),
                                        title),
           out);
  phiq_pad(" x=a+b ENTER | if else fi do od | !=reset @=undo #=DF q=quit", out);
  phiq_view_t v;
  phiq_recompute(st, v);
  std::string hud = phiq_std_str(mjz::bstr_ns::format_ns::format(
      mjz::bstr_ns::format_ns::fmt_litteral_ns::operator_fmt<
          version_t{}, " blocks {}/20 vars {}/26 phis {} DF {} ok {}">(),
      unsigned(st.tag.size()), unsigned(st.names.size()), unsigned(v.phi_pairs),
      unsigned(v.df_entries), unsigned(v.well ? 1u : 0u)));
  phiq_pad(" " + hud, out);
  phiq_pad(" >> " + st.buffer + "_", out);
  phiq_pad(" " + st.msg, out);
  // the program : the last 12 committed lines
  const uintlen_t first = st.hist.size() > 12 ? st.hist.size() - 12 : 0;
  for (uintlen_t i = first; i < st.hist.size(); ++i)
    phiq_pad(std::string("  ") + std::to_string(unsigned(i)) + ": " +
                 st.hist[i],
             out);
  for (uintlen_t i = st.hist.size(); i < 12; ++i)
    phiq_pad("", out);
  // the phi table : two rows of "<var>@<blocks>"
  std::string row_a = " phis:";
  std::string row_b = "      ";
  auto rows = v.phis.range();
  for (uintlen_t var = 0; var < st.names.size() && var < 14; ++var) {
    std::string cell(1, ' ');
    cell += st.names[var];
    cell += '@';
    if (rows[var].size() == 0)
      cell += '-';
    for (uintlen_t b : rows[var])
      cell += "B" + std::to_string(unsigned(b));
    if ((var & 1u) != 0u)
      row_b += cell;
    else
      row_a += cell;
  }
  phiq_pad(row_a, out);
  phiq_pad(row_b, out);
  // the writes table : "<var>:<blocks>"
  std::string wr = " defs:";
  for (uintlen_t var = 0; var < st.names.size() && var < 10; ++var) {
    wr += ' ';
    wr += st.names[var];
    wr += ':';
    if (st.writes[var].empty())
      wr += '-';
    for (uintlen_t b : st.writes[var])
      wr += "B" + std::to_string(unsigned(b));
  }
  phiq_pad(wr, out);
  // overlay row : DF rows or per-block reads
  std::string ov;
  if (st.overlay) {
    ov = " DF:";
    auto drows = v.df.range();
    for (uintlen_t b = 0; b < st.tag.size() && ov.size() < 70; ++b) {
      ov += " B";
      ov += std::to_string(unsigned(b));
      ov += '>';
      if (drows[b].size() == 0)
        ov += '-';
      for (uintlen_t f : drows[b])
        ov += std::to_string(unsigned(f)) + ",";
    }
  } else {
    ov = " blocks:";
    for (uintlen_t b = 0; b < st.tag.size() && ov.size() < 68; ++b) {
      ov += ' ';
      ov += "B";
      ov += std::to_string(unsigned(b));
      ov += st.tag[b];
      ov += "d";
      for (uintlen_t var : st.defs[b])
        ov += std::string(1, st.names[var]);
      ov += "u";
      for (uintlen_t var : st.reads[b])
        ov += std::string(1, st.names[var]);
    }
  }
  phiq_pad(ov, out);
  phiq_pad(" " + phiq_digest(st, v), out);
  phiq_pad(" B# kinds: s straight t then e else j join w loop l after", out);
  while (out.size() < phiq_frame_bytes)
    phiq_pad("", out);
  out.resize(phiq_frame_bytes);
}

} // namespace phiq_detail

// the app face : the closure 's captures ARE the state .
inline tui_app_t make_phiq_app() noexcept {
  phiq_detail::phiq_state_t st{};
  st.load_fresh();
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      phiq_detail::phiq_apply_key(st, key);
    ++st.tick;
    phiq_detail::phiq_render(st, io);
    if (st.quit) {
      const std::string bye_title = "PHIQ closed -- the phis keep merging";
      const std::string bye_line = std::string(80, ' ').replace(
          (80 - bye_title.size()) / 2, bye_title.size(), bye_title);
      io.replace(uintlen_t(7), 80, bye_line);
      return false;
    }
    return true;
  };
  return app;
}

namespace phiq_detail {

inline bool phiq_audit_frames(const std::string &frames, uintlen_t expect_count,
                              const char *&why) {
  why = "";
  if (frames.size() % phiq_frame_bytes != 0) {
    why = "frame stream is not a whole number of 1951-byte frames";
    return false;
  }
  const uintlen_t count = frames.size() / phiq_frame_bytes;
  if (count != expect_count) {
    why = "frame count mismatch";
    return false;
  }
  for (uintlen_t frame = 0; frame < count; ++frame) {
    const std::string one =
        frames.substr(uintlen_t(frame) * phiq_frame_bytes, phiq_frame_bytes);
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

inline std::string phiq_last_digest(const std::string &frames) {
  if (frames.size() < phiq_frame_bytes)
    return "";
  const std::string last =
      frames.substr(frames.size() - phiq_frame_bytes, phiq_frame_bytes);
  const uintlen_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  const uintlen_t end = last.find('\n', hit);
  std::string out = last.substr(hit, end - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}

inline uint64_t phiq_next(uint64_t &state) noexcept {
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
// structures and brute dominance ( reachability by removal ) -- no
// shared code with the app 's transition path , the same rules .
struct phiq_model_t {
  std::vector<std::vector<uintlen_t>> succ{};
  std::vector<std::vector<uintlen_t>> defs{};
  std::vector<std::vector<uintlen_t>> reads{};
  std::vector<std::vector<uintlen_t>> writes{};
  std::string names{};
  std::vector<std::array<uintlen_t, 3>> ctrl{};
  std::vector<std::string> hist{};
  std::string buffer{};
  bool overlay{};
  uintlen_t cur_{};

  void load_fresh() {
    succ.clear();
    defs.clear();
    reads.clear();
    writes.clear();
    names.clear();
    ctrl.clear();
    hist.clear();
    buffer.clear();
    overlay = false;
    cur_ = 0;
    succ.push_back({});
    defs.push_back({});
    reads.push_back({});
  }
  uintlen_t var_of(char c) {
    for (uintlen_t i = 0; i < names.size(); ++i)
      if (names[i] == c)
        return i;
    names.push_back(c);
    writes.push_back({});
    return uintlen_t(names.size() - 1);
  }
  bool has_var(char c) const { return names.find(c) != std::string::npos; }
  uintlen_t new_block() {
    succ.push_back({});
    defs.push_back({});
    reads.push_back({});
    return uintlen_t(succ.size() - 1);
  }
  bool add_edge(uintlen_t a, uintlen_t b) {
    for (uintlen_t t : succ[a])
      if (t == b)
        return false;
    succ[a].push_back(b);
    return true;
  }
  bool commit(const std::string &line) {
    if (line == "if" || line == "do") {
      if (ctrl.size() >= phiq_max_ctrl)
        return false;
      if (line == "if") {
        if (succ.size() + 2 > phiq_max_blocks)
          return false;
        const uintlen_t t = new_block();
        const uintlen_t e = new_block();
        add_edge(cur_, t);
        add_edge(cur_, e);
        ctrl.push_back({{'i', t, e}});
        cur_ = t;
        return true;
      }
      if (succ.size() + 1 > phiq_max_blocks)
        return false;
      const uintlen_t b = new_block();
      add_edge(cur_, b);
      ctrl.push_back({{'o', b, b}});
      cur_ = b;
      return true;
    }
    if (line == "else" || line == "fi" || line == "od") {
      if (ctrl.empty())
        return false;
      const std::array<uintlen_t, 3> top = ctrl.back();
      if (line == "else") {
        if (top[0] != 'i')
          return false;
        ctrl.back() = {{'e', top[1], top[2]}};
        cur_ = top[2];
        return true;
      }
      if (line == "fi") {
        if (top[0] != 'i' && top[0] != 'e')
          return false;
        if (succ.size() + 1 > phiq_max_blocks)
          return false;
        const uintlen_t j = new_block();
        add_edge(top[1], j);
        add_edge(top[2], j);
        ctrl.pop_back();
        cur_ = j;
        return true;
      }
      if (top[0] != 'o')
        return false;
      if (succ.size() + 1 > phiq_max_blocks)
        return false;
      const uintlen_t a = new_block();
      add_edge(cur_, top[1]);
      add_edge(cur_, a);
      ctrl.pop_back();
      cur_ = a;
      return true;
    }
    const uintlen_t eq = uintlen_t(line.find('='));
    if (eq == uintlen_t(std::string::npos))
      return false;
    uintlen_t lhs_pos = 0;
    while (lhs_pos < eq && line[lhs_pos] == ' ')
      ++lhs_pos;
    if (lhs_pos + 1 != eq || line[lhs_pos] < 'a' || line[lhs_pos] > 'z')
      return false;
    std::string rhs_letters;
    for (uintlen_t pos = eq + 1; pos < line.size(); ++pos)
      if (line[pos] >= 'a' && line[pos] <= 'z')
        rhs_letters.push_back(line[pos]);
    if (names.size() + (has_var(line[lhs_pos]) ? 0u : 1u) +
            uintlen_t(rhs_letters.size()) >
        phiq_max_vars)
      return false;
    const uintlen_t dst = var_of(line[lhs_pos]);
    for (char c : rhs_letters) {
      const uintlen_t v = var_of(c);
      bool seen = false;
      for (uintlen_t r : reads[cur_])
        if (r == v)
          seen = true;
      if (!seen)
        reads[cur_].push_back(v);
    }
    bool wrote = false;
    for (uintlen_t d : defs[cur_])
      if (d == dst)
        wrote = true;
    if (!wrote)
      defs[cur_].push_back(dst);
    bool listed = false;
    for (uintlen_t w : writes[dst])
      if (w == cur_)
        listed = true;
    if (!listed)
      writes[dst].push_back(cur_);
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
      if (hist.size() < phiq_hist_max && commit(buffer))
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
    if (k >= 0x20 && k < 0x7f && buffer.size() < phiq_buf_max)
      buffer.push_back(k);
  }
  // brute dominance : u dominates v iff v is unreachable from entry
  // once u is removed . every block is reachable by construction .
  std::vector<std::vector<char>> dom_sets() const {
    const uintlen_t n = uintlen_t(succ.size());
    std::vector<std::vector<char>> dom(n, std::vector<char>(n, 0));
    std::vector<char> seen(n, 0);
    for (uintlen_t u = 0; u < n; ++u) {
      std::vector<uintlen_t> stack;
      for (uintlen_t i = 0; i < n; ++i)
        seen[i] = 0;
      seen[0] = 1; // the entry is always reachable
      if (u != 0) {
        stack.push_back(0);
        while (!stack.empty()) {
          const uintlen_t c = stack.back();
          stack.pop_back();
          for (uintlen_t t : succ[c])
            if (t != u && !seen[t]) {
              seen[t] = 1;
              stack.push_back(t);
            }
        }
      }
      for (uintlen_t v = 0; v < n; ++v)
        dom[v][u] = char(seen[v] ? 0 : 1); // u dominates v when v died
      dom[0][0] = 1;                       // the entry dominates itself
    }
    return dom;
  }
  std::vector<uintlen_t> idoms() const {
    const uintlen_t n = uintlen_t(succ.size());
    std::vector<uintlen_t> ret(n, uintlen_t(-1));
    const auto dom = dom_sets();
    for (uintlen_t v = 0; v < n; ++v) {
      if (v == 0) {
        ret[v] = 0;
        continue;
      }
      uintlen_t best = uintlen_t(-1);
      uintlen_t best_count = 0;
      for (uintlen_t u = 0; u < n; ++u) {
        if (u == v || !dom[v][u])
          continue;
        uintlen_t count = 0;
        for (uintlen_t w = 0; w < n; ++w)
          if (w != u && dom[u][w])
            ++count;
        if (count >= best_count) {
          best = u;
          best_count = count;
        }
      }
      ret[v] = best;
    }
    return ret;
  }
  // y in DF(n) iff n dominates a pred of y and does NOT strictly dominate y
  std::vector<std::vector<uintlen_t>>
  dfs(const std::vector<std::vector<uintlen_t>> &preds,
      const std::vector<std::vector<char>> &dom) const {
    const uintlen_t n = uintlen_t(succ.size());
    std::vector<std::vector<uintlen_t>> ret(n);
    for (uintlen_t y = 0; y < n; ++y)
      for (uintlen_t pred : preds[y])
        for (uintlen_t cand = 0; cand < n; ++cand) {
          if (!dom[pred][cand])
            continue;
          if (cand != y && dom[y][cand])
            continue;
          bool there = false;
          for (uintlen_t m : ret[cand])
            if (m == y)
              there = true;
          if (!there)
            ret[cand].push_back(y);
        }
    return ret;
  }
  // the IDF walk with the seed rule : defs walk but join the answer
  // only when a frontier edge re-hits them
  std::vector<uintlen_t> idf(const std::vector<std::vector<uintlen_t>> &dfrows,
                             const std::vector<uintlen_t> &def_seeds) const {
    const uintlen_t n = uintlen_t(succ.size());
    std::vector<char> in(n, 0);
    std::vector<uintlen_t> work;
    for (uintlen_t d : def_seeds)
      work.push_back(d);
    while (!work.empty()) {
      const uintlen_t c = work.back();
      work.pop_back();
      for (uintlen_t f : dfrows[c])
        if (!in[f]) {
          in[f] = 1;
          work.push_back(f);
        }
    }
    std::vector<uintlen_t> out;
    for (uintlen_t i = 0; i < n; ++i)
      if (in[i])
        out.push_back(i);
    return out;
  }
  std::string digest() const {
    const uintlen_t n = uintlen_t(succ.size());
    uintlen_t pairs = 0;
    uintlen_t dfent = 0;
    if (n) {
      std::vector<std::vector<uintlen_t>> pr(n);
      for (uintlen_t b = 0; b < n; ++b)
        for (uintlen_t t : succ[b])
          pr[t].push_back(b);
      const auto dom = dom_sets();
      const auto dfrows = dfs(pr, dom);
      for (uintlen_t b = 0; b < n; ++b)
        dfent += uintlen_t(dfrows[b].size());
      for (uintlen_t var = 0; var < names.size(); ++var)
        pairs += uintlen_t(idf(dfrows, writes[var]).size());
    }
    uintlen_t edges = 0;
    for (const auto &row : succ)
      edges += uintlen_t(row.size());
    std::string out = "[D] b";
    out += std::to_string(unsigned(succ.size()));
    out += " e";
    out += std::to_string(unsigned(edges));
    out += " v";
    out += std::to_string(unsigned(names.size()));
    out += " p";
    out += std::to_string(unsigned(pairs));
    out += " d";
    out += std::to_string(unsigned(dfent));
    out += " n";
    out += std::to_string(unsigned(hist.size()));
    out += " i";
    out += std::to_string(unsigned(buffer.size()));
    out += " o";
    out += std::to_string(unsigned(overlay ? 1u : 0u));
    out += " w1";
    return out;
  }
};

} // namespace phiq_detail

// >= 1000 deterministic seeded checks : the lib family stack vs the
// brute oracle on random structured programs ( dominators , DF , IDF
// phi placement ) plus random key scripts replayed app-vs-model .
inline int run_phiq_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  using namespace phiq_detail;
  uint64_t state = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks = 0;
  uintlen_t fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 1000;
  // arm A : random structured programs -- the lib stack vs the oracle
  const char *const words[] = {"if",    "else",  "fi",    "do",   "od",
                               "a=b+c", "b=a+1", "c=c+d", "x=y+z"};
  for (uintlen_t round = 0; round < rounds; ++round) {
    phiq_model_t m;
    m.load_fresh();
    const uintlen_t count = uintlen_t(1 + phiq_next(state) % 10u);
    for (uintlen_t i = 0; i < count; ++i)
      m.commit(words[uintlen_t(phiq_next(state) % 9u)]);
    if (m.succ.size() < 2)
      continue;
    const uintlen_t n = uintlen_t(m.succ.size());
    const traversal_result_t<> sf = make_basic_forest(m.succ);
    const traversal_result_t<> pf = sf.make_inv();
    ++checks;
    if (!sf.is_graph())
      ++fails;
    const auto lidom = calculate_dominators_from_entry(uintlen_t(0), sf, pf);
    const auto oidom = m.idoms();
    ++checks;
    if (lidom.size() != oidom.size())
      ++fails;
    for (uintlen_t b = 0; b < n && b < lidom.size(); ++b) {
      ++checks;
      if (lidom[b] != oidom[b])
        ++fails;
    }
    const traversal_result_t<> ldf =
        calculate_dominance_frontiers_given_dominators(lidom, pf);
    std::vector<std::vector<uintlen_t>> pr(n);
    for (uintlen_t b = 0; b < n; ++b)
      for (uintlen_t t : m.succ[b])
        pr[t].push_back(b);
    const auto dom = m.dom_sets();
    const auto odf = m.dfs(pr, dom);
    auto lrows = ldf.range();
    for (uintlen_t b = 0; b < n; ++b) {
      std::vector<uintlen_t> a(lrows[b].begin(), lrows[b].end());
      std::vector<uintlen_t> b2 = odf[b];
      std::sort(a.begin(), a.end());
      std::sort(b2.begin(), b2.end());
      ++checks;
      if (a != b2)
        ++fails;
    }
    // the phi placement : lib rows vs the oracle IDF sets
    const traversal_result_t<> wf = make_basic_forest(m.writes);
    const traversal_result_t<> phis = calculate_blocks_of_phis(
        ldf, wf, make_edgeless_graph(uintlen_t(m.writes.size())));
    auto prows = phis.range();
    uintlen_t pairs = 0;
    for (uintlen_t var = 0; var < m.names.size(); ++var) {
      std::vector<uintlen_t> a(prows[var].begin(), prows[var].end());
      const std::vector<uintlen_t> b2 = m.idf(odf, m.writes[var]);
      std::sort(a.begin(), a.end());
      ++checks;
      if (a != b2)
        ++fails;
      pairs += uintlen_t(a.size());
    }
    ++checks;
    if (pairs != phis.edge_count())
      ++fails;
  }
  // arm B : random key scripts through the real app vs the model
  const std::string key_bag = "xyza=+1 \nifdole";
  for (uintlen_t round = 0; round < rounds; ++round) {
    phiq_model_t model;
    model.load_fresh();
    std::string script;
    const uintlen_t len = uintlen_t(6 + phiq_next(state) % 30u);
    for (uintlen_t idx = 0; idx < len; ++idx)
      script += key_bag[uintlen_t(phiq_next(state) % key_bag.size())];
    tui_app_t app = make_phiq_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 3, frames);
    for (char k : script)
      model.key(k);
    ++checks;
    if (phiq_last_digest(frames) != model.digest())
      ++fails;
    const char *why = "";
    ++checks;
    if (!phiq_audit_frames(frames, uintlen_t(script.size() + 3), why))
      ++fails;
  }
  std::printf("phiq self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(fails);
}

// 20+ hand-pinned deterministic facts : the family contracts , the
// language , and the input-driven transitions ( scripts drive frames ) .
inline bool run_phiq_facts() noexcept {
  using namespace phiq_detail;
  int total = 0;
  int failed = 0;
  auto fact = [&](bool ok, const char *desc) {
    ++total;
    failed += !ok;
    std::printf("phiq: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  };
  {
    // the family contracts on the hand shapes
    std::vector<std::vector<uintlen_t>> succ{{1, 2}, {3}, {3}, {}};
    const traversal_result_t<> sf = make_basic_forest(succ);
    const traversal_result_t<> pf = sf.make_inv();
    const auto idom = calculate_dominators_from_entry(uintlen_t(0), sf, pf);
    fact(idom.size() == 4 && idom[0] == 0 && idom[1] == 0 && idom[2] == 0 &&
             idom[3] == 0,
         "diamond idoms : entry dominates all , the join ' s idom is entry");
    const traversal_result_t<> df =
        calculate_dominance_frontiers_given_dominators(idom, pf);
    fact(df.edge_count() == 2 && df.get_row_of(1).size() == 1 &&
             df.get_row_of(1)[0] == 3 && df.get_row_of(2)[0] == 3,
         "diamond DF : both branch arms carry the join in their frontier");
    std::vector<std::vector<uintlen_t>> writes{{}, {1, 2}, {}, {}};
    const traversal_result_t<> phis = calculate_blocks_of_phis(
        df, make_basic_forest(writes), make_edgeless_graph(uintlen_t(4)));
    fact(phis.edge_count() == 1 && phis.get_row_of(1).size() == 1 &&
             phis.get_row_of(1)[0] == 3,
         "phi placement : x written in both arms -> one phi at the join");
    std::vector<std::vector<uintlen_t>> lsucc{{1}, {2}, {1, 3}, {}};
    const traversal_result_t<> lf = make_basic_forest(lsucc);
    const traversal_result_t<> lp = lf.make_inv();
    const traversal_result_t<> ldf =
        calculate_dominance_frontiers_given_dominators(
            calculate_dominators_from_entry(uintlen_t(0), lf, lp), lp);
    std::vector<std::vector<uintlen_t>> lwrites{{}, {}, {2}, {}};
    const traversal_result_t<> lph = calculate_blocks_of_phis(
        ldf, make_basic_forest(lwrites), make_edgeless_graph(uintlen_t(4)));
    fact(
        lph.get_row_of(2).size() == 1 && lph.get_row_of(2)[0] == 1,
        "loop phi : x written in the body only -> the phi lands at the header");
  }
  {
    tui_app_t app = make_phiq_app();
    std::string frames;
    tui_host_t::run_scripted(app, "", 1, frames);
    fact(phiq_last_digest(frames) == "[D] b1 e0 v0 p0 d0 n0 i0 o0 w1",
         "the opening board : one entry block , no vars , no phis");
  }
  {
    tui_app_t app = make_phiq_app();
    std::string frames;
    tui_host_t::run_scripted(app, "x=a+b\n", 1, frames);
    fact(phiq_last_digest(frames) == "[D] b1 e0 v3 p0 d0 n1 i0 o0 w1",
         "'x=a+b' : three vars register , a straight line needs no phi");
  }
  {
    tui_app_t app = make_phiq_app();
    std::string frames;
    tui_host_t::run_scripted(app, "x=a", 1, frames);
    fact(phiq_last_digest(frames) == "[D] b1 e0 v0 p0 d0 n0 i3 o0 w1",
         "three keystrokes type 'x=a' -- the buffer holds them live");
  }
  {
    tui_app_t app = make_phiq_app();
    std::string frames;
    tui_host_t::run_scripted(app, "x=a\nif\ny=x+1\nelse\ny=x+2\nfi\nz=y+1\n", 2,
                             frames);
    fact(phiq_last_digest(frames) == "[D] b4 e4 v4 p1 d2 n7 i0 o0 w1",
         "the diamond program : y carries one phi at the join");
  }
  {
    tui_app_t app = make_phiq_app();
    std::string frames;
    tui_host_t::run_scripted(app, "x=a\ndo\nx=x+1\nod\ny=x\n", 2, frames);
    fact(phiq_last_digest(frames) == "[D] b3 e3 v3 p1 d1 n5 i0 o0 w1",
         "the loop program : x carries one phi at the loop header");
  }
  {
    tui_app_t app = make_phiq_app();
    std::string frames;
    tui_host_t::run_scripted(app, "x=a\ndo\nx=x+1\nod\ndo\nx=x+2\nod\n", 2,
                             frames);
    fact(phiq_last_digest(frames) == "[D] b5 e6 v2 p2 d2 n7 i0 o0 w1",
         "two loops in sequence : x carries phis at both headers");
  }
  {
    // the model reproduces the diamond digest independently
    phiq_model_t model;
    model.load_fresh();
    const char *const lines[] = {"x=a",   "if", "y=x+1", "else",
                                 "y=x+2", "fi", "z=y+1"};
    for (const char *l : lines)
      if (model.commit(l))
        model.hist.push_back(l);
    fact(model.digest() == "[D] b4 e4 v4 p1 d2 n7 i0 o0 w1",
         "the brute oracle reproduces the diamond digest");
  }
  {
    // illegal lines flash and change nothing
    phiq_state_t st;
    st.load_fresh();
    st.commit("fi");
    fact(st.msg == "no open region -- 'else' 'fi' 'od' need one",
         "'fi' with no open region flashes and holds");
    phiq_state_t st2;
    st2.load_fresh();
    st2.commit("ab=c");
    fact(st2.msg == "the left of '=' must be one letter a..z",
         "'ab=c' flashes -- the lhs must be one letter");
    phiq_state_t st3;
    st3.load_fresh();
    st3.commit("plain");
    fact(st3.msg == "a line needs '=' ( or if/else/fi/do/od )",
         "'plain' flashes -- no '=' and no region word");
    phiq_state_t st4;
    st4.load_fresh();
    st4.commit("do");
    st4.commit("else");
    fact(st4.msg == "'else' needs the then side open",
         "'else' inside a loop flashes -- wrong region kind");
  }
  {
    // the undo : '@' rebuilds from the prefix lines
    tui_app_t app_a = make_phiq_app();
    std::string frames_a;
    tui_host_t::run_scripted(app_a, "x=a\nif\n", 2, frames_a);
    tui_app_t app_b = make_phiq_app();
    std::string frames_b;
    tui_host_t::run_scripted(app_b, "x=a\nif\ny=x+1\n@\n", 2, frames_b);
    fact(phiq_last_digest(frames_a) == "[D] b3 e2 v2 p0 d0 n2 i0 o0 w1" &&
             phiq_last_digest(frames_b) == phiq_last_digest(frames_a),
         "'@' after three lines answers the two-line digest");
    tui_app_t app_c = make_phiq_app();
    std::string frames_c;
    tui_host_t::run_scripted(app_c, "x=a\nif\ny=x+1\n@\n#\n", 2, frames_c);
    fact(phiq_last_digest(frames_c) == "[D] b3 e2 v2 p0 d0 n2 i0 o1 w1",
         "'#' after the undo lights the overlay on the rebuilt program");
  }
  {
    // backspace rubs out the buffer
    tui_app_t app = make_phiq_app();
    std::string frames;
    tui_host_t::run_scripted(app,
                             "x=a\x7f\x7f\x7f"
                             "b=1\n",
                             1, frames);
    fact(phiq_last_digest(frames) == "[D] b1 e0 v1 p0 d0 n1 i0 o0 w1",
         "three rubouts turn 'x=a' into 'b=1' before the commit");
  }
  {
    // the DF overlay and the '!' reset
    tui_app_t app = make_phiq_app();
    std::string frames;
    tui_host_t::run_scripted(app, "x=a\nif\ny=x+1\nelse\ny=x+2\nfi\n#", 2,
                             frames);
    fact(phiq_last_digest(frames) == "[D] b4 e4 v3 p1 d2 n6 i0 o1 w1",
         "'#' lights the DF overlay ( digest o1 )");
    const std::string frame =
        frames.substr(frames.size() - phiq_frame_bytes, phiq_frame_bytes);
    fact(frame.find("B1>3,") != std::string::npos &&
             frame.find("B2>3,") != std::string::npos,
         "the overlay row shows the two diamond frontiers");
    tui_app_t app2 = make_phiq_app();
    std::string frames2;
    tui_host_t::run_scripted(app2, "x=a\nif\n!", 2, frames2);
    fact(phiq_last_digest(frames2) == "[D] b1 e0 v0 p0 d0 n0 i0 o0 w1",
         "'!' resets the program to the bare entry block");
  }
  {
    // 'q' only quits on an empty line
    tui_app_t app = make_phiq_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app, "xq", 0, frames);
    fact(steps == 2, "'q' after 'x' just types -- no quit");
    tui_app_t app2 = make_phiq_app();
    std::string frames2;
    const uintlen_t steps2 = tui_host_t::run_scripted(app2, "q", 0, frames2);
    fact(steps2 == 0, "'q' on an empty line quits without a settled frame");
  }
  {
    // three DIFFERENT scripts render DIFFERENT frames
    tui_app_t app_a = make_phiq_app();
    tui_app_t app_b = make_phiq_app();
    tui_app_t app_c = make_phiq_app();
    std::string fa, fb, fc;
    tui_host_t::run_scripted(app_a, "if c\n", 2, fa);
    tui_host_t::run_scripted(app_b, "do\n", 2, fb);
    tui_host_t::run_scripted(app_c, "x=y\n", 2, fc);
    fact(fa != fb && fb != fc && fa != fc,
         "scripts 'if' / 'do' / 'x=y' render three different streams");
    tui_app_t app_d = make_phiq_app();
    tui_app_t app_e = make_phiq_app();
    std::string fd, fe;
    tui_host_t::run_scripted(app_d, "x=a\n", 2, fd);
    tui_host_t::run_scripted(app_e, "y=a\n", 2, fe);
    fact(fd != fe, "script 'x=a' vs 'y=a' differ ( the def letter shows )");
    tui_app_t app_f = make_phiq_app();
    tui_app_t app_g = make_phiq_app();
    std::string ff, fg;
    tui_host_t::run_scripted(app_f, "x=a+b\n", 2, ff);
    tui_host_t::run_scripted(app_g, "x=a-b\n", 2, fg);
    fact(ff != fg && phiq_last_digest(ff) == phiq_last_digest(fg),
         "'x=a+b' vs 'x=a-b' : different frames , the same digest");
  }
  {
    // determinism + the frame audit
    tui_app_t app_a = make_phiq_app();
    tui_app_t app_b = make_phiq_app();
    std::string frames_a, frames_b;
    tui_host_t::run_scripted(app_a, "x=a\nif\ndo\nz=z+1\nod\n", 4, frames_a);
    tui_host_t::run_scripted(app_b, "x=a\nif\ndo\nz=z+1\nod\n", 4, frames_b);
    fact(frames_a == frames_b,
         "the same script twice renders byte-identical frame streams");
    const char *why = "";
    fact(phiq_audit_frames(
             frames_a,
             uintlen_t(std::string("x=a\nif\ndo\nz=z+1\nod\n").size() + 4),
             why),
         "the 25-frame stream audits clean (24x80 , CSI-clean , prefix)");
  }
  {
    // idle frames : the pulse turns , the digest holds
    tui_app_t app = make_phiq_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app, "", 5, frames);
    fact(steps == 5 && frames.size() == 5 * phiq_frame_bytes,
         "an empty script with settle 5 renders 5 idle frames");
    const std::string first = frames.substr(0, phiq_frame_bytes);
    fact(first != frames.substr(3 * phiq_frame_bytes),
         "idle frames animate (the pulse char turns) but the digest holds");
    fact(phiq_last_digest(frames) == "[D] b1 e0 v0 p0 d0 n0 i0 o0 w1",
         "5 idle ticks leave the state untouched");
  }
  {
    // the end-to-end piped face ( a fresh host per ride )
    tui_host_t host_a;
    tui_app_t app = make_phiq_app();
    std::string capture;
    host_a.run_piped(app, "x=a\nq", 2, capture);
    tui_host_t host_b;
    tui_app_t app2 = make_phiq_app();
    std::string capture2;
    host_b.run_piped(app2, "q", 2, capture2);
    const bool whole = capture.size() >= phiq_frame_bytes &&
                       capture2.size() >= phiq_frame_bytes;
    fact(whole,
         "run_piped captures whole frames end-to-end (both queues live)");
    const std::string tail1 =
        whole ? capture.substr(capture.size() - phiq_frame_bytes)
              : std::string();
    const std::string tail2 =
        whole ? capture2.substr(capture2.size() - phiq_frame_bytes)
              : std::string();
    fact(whole && tail1.compare(0, 7, "\x1b[2J\x1b[H") == 0 &&
             tail1.find("PHIQ closed") != std::string::npos,
         "the piped capture ends in the whole PHIQ goodbye frame");
    fact(whole && tail2.compare(0, 87, tail1, 0, 87) == 0,
         "both piped scripts end on the same goodbye title line");
  }
  std::printf("phiq: %d facts, %d failed\n", total, failed);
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
inline int run_test_graph_users_tui_inter_agent_b_usage_phiq(int argc,
                                                             char **argv) {
  (void)argc;
  (void)argv;
  // ( 0 , 0 ) = the entry 's own defaults ( the rounds count + the golden seed
  // ) .
  return run_phiq_selffuzz(0, 0);
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_b_phiq_FILE_
