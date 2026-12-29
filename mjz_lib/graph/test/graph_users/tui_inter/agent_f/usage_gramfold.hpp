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
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_f_gramfold_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_f_gramfold_FILE_
#include "../../../../../byte_str/formatting/format.hpp"
#include "../../../../fold.hpp"
#include "../../../tui_host.hpp"

// TEXT-WORKBENCH project 2 -- GRAMFOLD ( agent_f , the equal-expression
// fold family face ) : a live n-gram match desk over a fixed corpus .
// the expressions ARE strings : every window of the corpus is an
// expression , the TYPED pattern rides as one more expression , and every
// keystroke re-runs calculate_equal_expression_gropus over the whole
// window set -- the comparator is a plain lexicographic string compare (
// the fold 's documented sweet spot : identities that do NOT fit 64
// bits ) . the fold 's CSR IS the suffix-ish graph : one node per equal
// window class , the pattern 's row IS the match list , and the repeat
// rows ( size >= 2 ) are the corpus 's repeated n-grams . typing grows
// the pattern , the window length follows the pattern , the classes
// re-fold live . the app state rides the std::function 's captures .
namespace mjz::graph_ns::test_ns {
namespace gramfold_detail {

using namespace mjz;
using namespace mjz::graph_ns;

inline constexpr uintlen_t gf_frame_bytes = uintlen_t(7 + 24 * 81);
inline constexpr uintlen_t gf_pattern_cap = 8;
inline constexpr uintlen_t gf_browse_min = 1;
inline constexpr uintlen_t gf_browse_max = 8;
inline const std::string &gf_corpus() noexcept {
  static const std::string corpus{"mississippi"};
  return corpus;
}

template <class StrT> inline std::string gf_std_str(const StrT &s) noexcept {
  return std::string(s.data(), s.data() + s.length());
}

inline void gf_pad(const std::string &line, std::string &out) noexcept {
  const std::string fixed = line.substr(0, 80);
  out += fixed;
  if (fixed.size() < 80)
    out.append(80 - fixed.size(), ' ');
  out += '\n';
}

// the noexcept lexicographic comparator over the expression strings
inline std::strong_ordering gf_str_cmp(const std::string &x,
                                       const std::string &y) noexcept {
  const uintlen_t n =
      x.size() < y.size() ? uintlen_t(x.size()) : uintlen_t(y.size());
  for (uintlen_t i = 0; i < n; ++i)
    if (x[i] != y[i])
      return x[i] < y[i] ? std::strong_ordering::less
                         : std::strong_ordering::greater;
  if (x.size() == y.size())
    return std::strong_ordering::equivalent;
  return x.size() < y.size() ? std::strong_ordering::less
                             : std::strong_ordering::greater;
}

struct gf_view_t {
  std::vector<std::string> exprs{}; // the windows , then the pattern
  uintlen_t window_count{};
  uintlen_t width{};                  // the live window length
  uintlen_t groups{};                 // the fold 's node count
  std::vector<uintlen_t> row_begin{}; // nodes_index ( the BEGINs canon )
  std::vector<uintlen_t> members{};   // edges ( the sorted member ids )
  std::vector<uintlen_t> matches{};   // the pattern 's corpus positions
  uintlen_t pattern_expr{};
  bool pattern_present{}; // the pattern rides as an expression
};

inline uintlen_t gf_row_end(const gf_view_t &v, uintlen_t g) noexcept {
  return g + 1 < v.row_begin.size() ? v.row_begin[g + 1]
                                    : uintlen_t(v.members.size());
}

// does the g-th fold row hold this expression id ? ( the members ride
// ascending by id , so the pattern -- the LAST expression -- is never
// the row 's first member ; the membership scan is the honest question )
inline bool gf_row_holds(const gf_view_t &v, uintlen_t g,
                         uintlen_t expr) noexcept {
  for (uintlen_t k = v.row_begin[g]; k < gf_row_end(v, g); ++k)
    if (v.members[k] == expr)
      return true;
  return false;
}

inline void gf_recompute(const std::string &pattern, uintlen_t browse_w,
                         gf_view_t &v) noexcept {
  const std::string &corpus = gf_corpus();
  v.width = pattern.empty() ? browse_w : uintlen_t(pattern.size());
  v.window_count = v.width <= corpus.size() ? corpus.size() - v.width + 1 : 0;
  v.exprs.clear();
  for (uintlen_t p = 0; p + v.width <= corpus.size(); ++p)
    v.exprs.push_back(corpus.substr(size_t(p), size_t(v.width)));
  v.pattern_present = !pattern.empty();
  v.pattern_expr = uintlen_t(v.exprs.size());
  if (v.pattern_present)
    v.exprs.push_back(pattern);
  const auto groups = calculate_equal_expression_gropus<version_t{}>(
      uintlen_t(v.exprs.size()),
      [&v](uintlen_t a, uintlen_t b) noexcept -> std::strong_ordering {
        return gf_str_cmp(v.exprs[a], v.exprs[b]);
      });
  v.groups = uintlen_t(groups.nodes_index.size());
  v.row_begin = groups.nodes_index;
  v.members = groups.edges;
  v.matches.clear();
  if (v.pattern_present)
    for (uintlen_t g = 0; g < v.groups; ++g) {
      if (!gf_row_holds(v, g, v.pattern_expr))
        continue;
      for (uintlen_t k = v.row_begin[g]; k < gf_row_end(v, g); ++k)
        if (v.members[k] < v.window_count)
          v.matches.push_back(v.members[k]); // ascending inside the row
    }
}

struct gf_state_t {
  std::string pattern{};
  uintlen_t browse_w{2};
  uintlen_t cur_match{};
  bool overlay{};
  bool quit{};
  uintlen_t tick{};
  std::string msg{"type a pattern -- the fold re-runs per letter"};
};

inline void gf_settle(gf_state_t &st, const gf_view_t &v) noexcept {
  st.cur_match =
      v.matches.empty() ? 0 : st.cur_match % uintlen_t(v.matches.size());
}

inline std::string gf_digest(const gf_state_t &st,
                             const gf_view_t &v) noexcept {
  const uintlen_t pos = v.matches.empty() ? 0 : v.matches[st.cur_match];
  std::string out = "[D] w";
  out += std::to_string(unsigned(v.width));
  out += " p'";
  out += st.pattern;
  out += "' g";
  out += std::to_string(unsigned(v.groups));
  out += " m";
  out += std::to_string(unsigned(v.matches.size()));
  out += " c";
  out += std::to_string(unsigned(pos));
  out += " o";
  out += std::to_string(unsigned(st.overlay ? 1u : 0u));
  out += " b";
  out += std::to_string(unsigned(st.browse_w));
  return out;
}

inline void gf_apply_key(gf_state_t &st, char key) noexcept {
  if (st.quit)
    return;
  if (key == 'q') {
    st.quit = true;
    return;
  }
  if (key >= 'a' && key <= 'z' && key != 'q') {
    if (st.pattern.size() < gf_pattern_cap) {
      st.pattern += key;
      st.msg = "the pattern grows -- the whole window set re-folds";
      gf_view_t v;
      gf_recompute(st.pattern, st.browse_w, v);
      gf_settle(st, v);
    } else {
      st.msg = "the pattern seat is full ( 8 letters )";
    }
    return;
  }
  switch (key) {
  case '-':
    if (st.pattern.empty()) {
      st.msg = "the pattern is already bare";
      return;
    }
    st.pattern.pop_back();
    st.msg = "the last pattern letter falls off";
    {
      gf_view_t v;
      gf_recompute(st.pattern, st.browse_w, v);
      gf_settle(st, v);
    }
    return;
  case ',':
  case '.': {
    gf_view_t v;
    gf_recompute(st.pattern, st.browse_w, v);
    gf_settle(st, v);
    if (v.matches.empty()) {
      st.msg = st.pattern.empty() ? "no pattern -- the desk browses"
                                  : "no match for the pattern";
      return;
    }
    const uintlen_t n = uintlen_t(v.matches.size());
    st.cur_match =
        (key == ',') ? (st.cur_match + n - 1) % n : (st.cur_match + 1) % n;
    st.msg = "the desk jumps between matches";
    return;
  }
  case '[':
  case ']':
    if (!st.pattern.empty()) {
      st.msg = "the pattern owns the window ( erase it first )";
      return;
    }
    if (key == '[' && st.browse_w > gf_browse_min) {
      --st.browse_w;
      st.msg = "the browse window shrinks";
    } else if (key == ']' && st.browse_w < gf_browse_max) {
      ++st.browse_w;
      st.msg = "the browse window grows";
    } else {
      st.msg = "the browse window sits at its bound";
      return;
    }
    st.cur_match = 0;
    return;
  case '/':
    st.overlay = !st.overlay;
    st.msg = st.overlay ? "the whole group table lights up"
                        : "only the pattern 's row stays lit";
    return;
  case '0':
    st.pattern.clear();
    st.browse_w = 2;
    st.cur_match = 0;
    st.overlay = false;
    st.msg = "the desk resets -- the fold starts bare";
    return;
  default:
    return; // unknown keys are ignored ( no state , no flash )
  }
}

inline void gf_render(const gf_state_t &st, std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const char pulse[4] = {'|', '/', '-', '\\'};
  std::string title = "GRAMFOLD -- typing re-folds the n-gram graph ";
  title += pulse[st.tick % 4];
  gf_pad(std::string(80, ' ').replace((80 - title.size()) / 2, title.size(),
                                      title),
         out);
  gf_pad(" keys: a-z=type  - =erase  , .=jump matches  [ ]=browse window  "
         "/=table  0=reset  q=quit",
         out);
  gf_view_t v;
  gf_recompute(st.pattern, st.browse_w, v);
  uintlen_t repeat_groups = 0;
  for (uintlen_t g = 0; g < v.groups; ++g)
    if (gf_row_end(v, g) - v.row_begin[g] >= 2)
      ++repeat_groups;
  std::string hud = gf_std_str(mjz::bstr_ns::format_ns::format(
      mjz::bstr_ns::format_ns::fmt_litteral_ns::operator_fmt<
          version_t{}, " corpus '{}' window {} groups {} repeats {} matches {} "
                       "expressions {}">(),
      gf_corpus(), unsigned(v.width), unsigned(v.groups),
      unsigned(repeat_groups), unsigned(v.matches.size()),
      unsigned(v.exprs.size())));
  gf_pad(" " + hud, out);
  gf_pad(std::string(" >> ") + st.msg, out);
  // the corpus line with the current match bracketed
  const std::string &corpus = gf_corpus();
  std::string line = " corpus ";
  for (uintlen_t i = 0; i < corpus.size(); ++i) {
    const bool at_match = !v.matches.empty() && i >= v.matches[st.cur_match] &&
                          i < v.matches[st.cur_match] + v.width;
    if (at_match && i == v.matches[st.cur_match])
      line += '[';
    line += corpus[size_t(i)];
    if (at_match && i + 1 == v.matches[st.cur_match] + v.width)
      line += ']';
  }
  gf_pad(line, out);
  gf_pad(std::string(" pattern '") + st.pattern +
             "'  ( the pattern rides "
             "as one more expression of the fold )",
         out);
  gf_pad("", out);
  // the group table : the fold 's rows , biggest first ( size , then
  // spelling ) -- the suffix-ish graph on display
  std::vector<uintlen_t> table;
  for (uintlen_t g = 0; g < v.groups; ++g) {
    const uintlen_t size = gf_row_end(v, g) - v.row_begin[g];
    if (size >= 2 ||
        (st.overlay && v.pattern_present && gf_row_holds(v, g, v.pattern_expr)))
      table.push_back(g);
  }
  std::stable_sort(table.begin(), table.end(),
                   [&v](uintlen_t a, uintlen_t b) noexcept {
                     const uintlen_t sa = gf_row_end(v, a) - v.row_begin[a];
                     const uintlen_t sb = gf_row_end(v, b) - v.row_begin[b];
                     if (sa != sb)
                       return sa > sb;
                     return gf_str_cmp(v.exprs[v.members[v.row_begin[a]]],
                                       v.exprs[v.members[v.row_begin[b]]]) < 0;
                   });
  gf_pad(" the live fold ( one row per equal window class ) :", out);
  for (uintlen_t idx = 0; idx < table.size() && idx < 7; ++idx) {
    const uintlen_t g = table[idx];
    std::string row = "   '";
    row += v.exprs[size_t(v.members[v.row_begin[g]])];
    row += "' x";
    row += std::to_string(unsigned(gf_row_end(v, g) - v.row_begin[g]));
    row += " @";
    for (uintlen_t k = v.row_begin[g]; k < gf_row_end(v, g); ++k) {
      if (v.members[k] < v.window_count) {
        row += std::to_string(unsigned(v.members[k]));
        row += ',';
      }
    }
    if (row.back() == ',')
      row.pop_back();
    gf_pad(row, out);
  }
  while (uintlen_t(out.size()) < gf_frame_bytes - 4 * uintlen_t(81) - 7)
    gf_pad("", out);
  gf_pad(" " + gf_digest(st, v), out);
  gf_pad(" legend: [x] the current match  @ the window seats  the rows "
         "are the fold 's classes",
         out);
  while (out.size() < gf_frame_bytes)
    gf_pad("", out);
  out.resize(gf_frame_bytes);
}

} // namespace gramfold_detail

// the app face : the closure 's captures ARE the state .
inline tui_app_t make_gramfold_app() noexcept {
  gramfold_detail::gf_state_t st{};
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      gramfold_detail::gf_apply_key(st, key);
    ++st.tick;
    gramfold_detail::gf_render(st, io);
    if (st.quit) {
      const std::string bye_title =
          "GRAMFOLD closed -- the classes keep their own counsel";
      const std::string bye_line = std::string(80, ' ').replace(
          (80 - bye_title.size()) / 2, bye_title.size(), bye_title);
      io.replace(uintlen_t(7), 80, bye_line);
      return false;
    }
    return true;
  };
  return app;
}

namespace gramfold_detail {

inline bool gf_audit_frames(const std::string &frames, uintlen_t expect_count,
                            const char *&why) noexcept {
  why = "";
  if (frames.size() % gf_frame_bytes != 0) {
    why = "frame stream is not a whole number of 1951-byte frames";
    return false;
  }
  const uintlen_t count = uintlen_t(frames.size() / gf_frame_bytes);
  if (count != expect_count) {
    why = "frame count mismatch";
    return false;
  }
  for (uintlen_t frame = 0; frame < count; ++frame) {
    const std::string one =
        frames.substr(uintlen_t(frame) * gf_frame_bytes, gf_frame_bytes);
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

inline std::string gf_last_digest(const std::string &frames) noexcept {
  if (frames.size() < gf_frame_bytes)
    return "";
  const std::string last =
      frames.substr(frames.size() - gf_frame_bytes, gf_frame_bytes);
  const uintlen_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  const uintlen_t end = last.find('\n', hit);
  std::string out = last.substr(hit, end - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}

inline uint64_t gf_next(uint64_t &state) noexcept {
  constexpr uint64_t mul = 6364136223846793005ULL;
  constexpr uint64_t add = 1442695040888963407ULL;
  state = state * mul + add;
  uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  z = z ^ (z >> 31);
  return z;
}

// the independent model : a std::map brute grouping -- no shared code
// with the fold path , its own digest spelling of the same contract .
struct gf_model_t {
  std::string pattern{};
  uintlen_t browse_w{2};
  uintlen_t cur_match{};
  bool overlay{};
  bool quit{};

  struct answer_t {
    uintlen_t width{};
    uintlen_t groups{};
    std::vector<uintlen_t> matches{};
  };

  static void compute(const std::string &pattern_in, uintlen_t browse_w_in,
                      answer_t &a) noexcept {
    const std::string &corpus = gf_corpus();
    a.width = pattern_in.empty() ? browse_w_in : uintlen_t(pattern_in.size());
    std::map<std::string, std::vector<uintlen_t>> table;
    for (uintlen_t p = 0; p + a.width <= corpus.size(); ++p)
      table[corpus.substr(size_t(p), size_t(a.width))].push_back(p);
    a.groups = uintlen_t(table.size());
    a.matches.clear();
    if (pattern_in.empty())
      return;
    const auto it = table.find(pattern_in);
    if (it != table.end())
      a.matches = it->second;
    else
      ++a.groups; // the pattern 's own singleton class
  }

  void key(char k, answer_t &a) noexcept {
    if (quit)
      return;
    if (k == 'q') {
      quit = true;
      return;
    }
    if (k >= 'a' && k <= 'z' && k != 'q') {
      if (pattern.size() < gf_pattern_cap) {
        pattern += k;
        compute(pattern, browse_w, a);
        cur_match = a.matches.empty() ? 0 : cur_match % a.matches.size();
      }
      return;
    }
    if (k == '-') {
      if (!pattern.empty()) {
        pattern.pop_back();
        compute(pattern, browse_w, a);
        cur_match = a.matches.empty() ? 0 : cur_match % a.matches.size();
      }
      return;
    }
    if (k == ',' || k == '.') {
      compute(pattern, browse_w, a);
      if (a.matches.empty()) {
        return;
      }
      const uintlen_t n = uintlen_t(a.matches.size());
      cur_match = (k == ',') ? (cur_match + n - 1) % n : (cur_match + 1) % n;
      return;
    }
    if (k == '[' || k == ']') {
      if (!pattern.empty())
        return;
      if (k == '[' && browse_w > gf_browse_min)
        --browse_w;
      else if (k == ']' && browse_w < gf_browse_max)
        ++browse_w;
      else
        return;
      cur_match = 0;
      compute(pattern, browse_w, a);
      return;
    }
    if (k == '/') {
      overlay = !overlay;
      return;
    }
    if (k == '0') {
      pattern.clear();
      browse_w = 2;
      cur_match = 0;
      overlay = false;
      compute(pattern, browse_w, a);
      return;
    }
  }

  std::string digest(const answer_t &a) const noexcept {
    const uintlen_t pos = a.matches.empty() ? 0 : a.matches[cur_match];
    std::string out = "[D] w";
    out += std::to_string(unsigned(a.width));
    out += " p'";
    out += pattern;
    out += "' g";
    out += std::to_string(unsigned(a.groups));
    out += " m";
    out += std::to_string(unsigned(a.matches.size()));
    out += " c";
    out += std::to_string(unsigned(pos));
    out += " o";
    out += std::to_string(unsigned(overlay ? 1u : 0u));
    out += " b";
    out += std::to_string(unsigned(browse_w));
    return out;
  }
};

} // namespace gramfold_detail

// >= 1000 deterministic seeded checks : arm A random corpora 's windows
// through the fold vs the std::map brute ( the class sets + the CSR row
// invariants ) ; arm B the degenerate fold shapes ; arm C random key
// scripts through the real app vs the independent model + the frame
// audit .
inline int run_gramfold_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  using namespace gramfold_detail;
  uint64_t state = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks = 0;
  uintlen_t fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 1000;
  // arm A : the fold vs the std::map brute over random corpora
  for (uintlen_t round = 0; round < rounds; ++round) {
    std::string corpus;
    const uintlen_t cn = 4 + uintlen_t(gf_next(state) % 9u);
    for (uintlen_t i = 0; i < cn; ++i)
      corpus += char('a' + uintlen_t(gf_next(state) % 4u));
    const uintlen_t w = 1 + uintlen_t(gf_next(state) % 5u);
    std::vector<std::string> exprs;
    for (uintlen_t p = 0; p + w <= corpus.size(); ++p)
      exprs.push_back(corpus.substr(size_t(p), size_t(w)));
    const uintlen_t n = uintlen_t(exprs.size());
    const auto groups = calculate_equal_expression_gropus<version_t{}>(
        n, [&exprs](uintlen_t a, uintlen_t b) noexcept {
          return gf_str_cmp(exprs[a], exprs[b]);
        });
    std::map<std::string, std::vector<uintlen_t>> brute;
    for (uintlen_t e = 0; e < n; ++e)
      brute[exprs[e]].push_back(e);
    ++checks;
    if (groups.nodes_index.size() != brute.size())
      ++fails;
    // the CSR row invariants + the membership bridge
    bool invariants = groups.nodes_index.empty() || groups.nodes_index[0] == 0;
    for (uintlen_t g = 0; g + 1 < groups.nodes_index.size(); ++g)
      invariants =
          invariants && groups.nodes_index[g] < groups.nodes_index[g + 1];
    std::vector<char> seen(n, 0);
    bool perm = uintlen_t(groups.edges.size()) == n;
    std::vector<uintlen_t> owner(n, 0);
    for (uintlen_t g = 0; g < groups.nodes_index.size(); ++g) {
      const uintlen_t begin = groups.nodes_index[g];
      const uintlen_t end =
          (g + 1 < groups.nodes_index.size()) ? groups.nodes_index[g + 1] : n;
      invariants = invariants && begin < end;
      for (uintlen_t k = begin; k < end; ++k) {
        const uintlen_t e = groups.edges[k];
        perm = perm && e < n && !std::exchange(seen[e], 1);
        if (k + 1 < end)
          invariants = invariants && e < groups.edges[k + 1];
        owner[e] = g;
      }
    }
    ++checks;
    if (!invariants)
      ++fails;
    ++checks;
    if (!perm)
      ++fails;
    // every member of a row shares the row 's spelling ; the rows are in
    // comparator order ; the owner matches the brute 's class rep
    bool bridge = true;
    for (uintlen_t g = 0; g < groups.nodes_index.size(); ++g) {
      const uintlen_t begin = groups.nodes_index[g];
      const uintlen_t end =
          (g + 1 < groups.nodes_index.size()) ? groups.nodes_index[g + 1] : n;
      for (uintlen_t k = begin; k < end; ++k)
        bridge = bridge && gf_str_cmp(exprs[groups.edges[begin]],
                                      exprs[groups.edges[k]]) ==
                               std::strong_ordering::equivalent;
      if (g + 1 < groups.nodes_index.size()) {
        const uintlen_t nbegin = groups.nodes_index[g + 1];
        bridge = bridge && gf_str_cmp(exprs[groups.edges[begin]],
                                      exprs[groups.edges[nbegin]]) < 0;
      }
    }
    for (uintlen_t e = 0; e < n; ++e) {
      const auto it = brute.find(exprs[e]);
      uintlen_t rep = it->second.front();
      bridge = bridge && owner[e] == owner[rep];
    }
    ++checks;
    if (!bridge)
      ++fails;
  }
  // arm B : the degenerate fold shapes
  for (uintlen_t round = 0; round < rounds; ++round) {
    const uintlen_t kind = uintlen_t(gf_next(state) % 4u);
    std::vector<std::string> exprs;
    uintlen_t want_groups{};
    if (kind == 0) { // the empty domain
      want_groups = 0;
    } else if (kind == 1) { // the lone expression
      exprs.push_back("solo");
      want_groups = 1;
    } else if (kind == 2) { // the all-equal fold
      exprs.push_back("same");
      exprs.push_back("same");
      exprs.push_back("same");
      want_groups = 1;
    } else { // the all-distinct fold
      exprs.push_back("aa");
      exprs.push_back("ab");
      exprs.push_back("ba");
      want_groups = 3;
    }
    const auto groups = calculate_equal_expression_gropus<version_t{}>(
        uintlen_t(exprs.size()), [&exprs](uintlen_t a, uintlen_t b) noexcept {
          return gf_str_cmp(exprs[a], exprs[b]);
        });
    ++checks;
    if (groups.nodes_index.size() != want_groups)
      ++fails;
    ++checks;
    if (groups.edges.size() != exprs.size())
      ++fails;
  }
  // arm C : random key scripts through the real app vs the model
  const std::string key_bag = "abcismp-,.[]/0tze";
  for (uintlen_t round = 0; round < rounds; ++round) {
    gf_model_t model;
    gf_model_t::answer_t a;
    model.compute(model.pattern, model.browse_w, a);
    std::string script;
    const uintlen_t len = 6 + uintlen_t(gf_next(state) % 25u);
    for (uintlen_t idx = 0; idx < len; ++idx)
      script += key_bag[uintlen_t(gf_next(state) % key_bag.size())];
    tui_app_t app = make_gramfold_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 3, frames);
    for (char k : script)
      model.key(k, a);
    ++checks;
    if (gf_last_digest(frames) != model.digest(a))
      ++fails;
    const char *why = "";
    ++checks;
    if (!gf_audit_frames(frames, uintlen_t(script.size() + 3), why))
      ++fails;
  }
  std::printf("gramfold self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(fails);
}

// 20+ hand-pinned deterministic facts : the fold contracts , the window
// classes , and the input-driven transitions .
inline bool run_gramfold_facts() noexcept {
  using namespace gramfold_detail;
  int total = 0;
  int failed = 0;
  auto fact = [&](bool ok, const char *desc) {
    ++total;
    failed += !ok;
    std::printf("gramfold: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  };
  fact(gf_corpus().size() == 11 && gf_frame_bytes == uintlen_t(1951),
       "the corpus is 'mississippi' ( 11 letters ) and a frame is 1951 bytes");
  {
    // the bare degenerate fold contracts , straight from the catalog
    const auto empty = calculate_equal_expression_gropus<version_t{}>(
        0, [](uintlen_t, uintlen_t) noexcept {
          return std::strong_ordering::equivalent;
        });
    fact(empty.nodes_index.empty() && empty.edges.empty(),
         "the empty domain folds to the empty forest ( no row , no member )");
    const auto lone = calculate_equal_expression_gropus<version_t{}>(
        1, [](uintlen_t, uintlen_t) noexcept {
          return std::strong_ordering::equivalent;
        });
    fact(lone.nodes_index.size() == 1 && lone.edges.size() == 1 &&
             lone.edges[0] == 0 && lone.nodes_index[0] == 0,
         "the lone expression folds to one row { 0 }");
    const auto equal3 = calculate_equal_expression_gropus<version_t{}>(
        3, [](uintlen_t, uintlen_t) noexcept {
          return std::strong_ordering::equivalent;
        });
    fact(equal3.nodes_index.size() == 1 && equal3.edges.size() == 3 &&
             equal3.edges[0] == 0 && equal3.edges[1] == 1 &&
             equal3.edges[2] == 2,
         "the all-equal fold : one row , the members ascending 0 , 1 , 2");
    std::vector<std::string> distinct{"aa", "ab", "ba"};
    const auto sep = calculate_equal_expression_gropus<version_t{}>(
        3, [&distinct](uintlen_t a, uintlen_t b) noexcept {
          return gf_str_cmp(distinct[a], distinct[b]);
        });
    fact(sep.nodes_index.size() == 3 && sep.edges.size() == 3 &&
             sep.edges[0] == 0 && sep.edges[1] == 1 && sep.edges[2] == 2,
         "the all-distinct fold : three singleton rows in comparator order");
  }
  {
    gf_view_t v;
    gf_recompute("", 2, v);
    fact(v.width == 2 && v.window_count == 10 && v.groups == 7 &&
             v.matches.empty(),
         "the bare desk : ten bigram windows over 'mississippi' fold to "
         "7 classes");
  }
  {
    // the opening board
    tui_app_t app = make_gramfold_app();
    std::string frames;
    tui_host_t::run_scripted(app, "", 1, frames);
    fact(gf_last_digest(frames) == "[D] w2 p'' g7 m0 c0 o0 b2",
         "the opening board : window 2 , seven bigram classes , no match");
  }
  {
    tui_app_t app = make_gramfold_app();
    std::string frames;
    tui_host_t::run_scripted(app, "ss", 0, frames);
    fact(gf_last_digest(frames) == "[D] w2 p'ss' g7 m2 c2 o0 b2",
         "typing 'ss' : the pattern joins the ss class at seats 2 and 5");
  }
  {
    tui_app_t app = make_gramfold_app();
    std::string frames;
    tui_host_t::run_scripted(app, "issi", 0, frames);
    fact(gf_last_digest(frames) == "[D] w4 p'issi' g7 m2 c1 o0 b2",
         "typing 'issi' : the 4-window pattern matches at seats 1 and 4");
  }
  {
    tui_app_t app = make_gramfold_app();
    std::string frames;
    tui_host_t::run_scripted(app, "ss.", 0, frames);
    fact(gf_last_digest(frames) == "[D] w2 p'ss' g7 m2 c5 o0 b2",
         "'.' jumps the match desk to the second ss seat ( 5 )");
    tui_host_t::run_scripted(app, ".", 0, frames);
    fact(gf_last_digest(frames) == "[D] w2 p'ss' g7 m2 c2 o0 b2",
         "'.' again wraps the desk back to the first seat ( 2 )");
    tui_host_t::run_scripted(app, ",", 0, frames);
    fact(gf_last_digest(frames) == "[D] w2 p'ss' g7 m2 c5 o0 b2",
         "',' wraps the desk backward to seat 5");
  }
  {
    tui_app_t app = make_gramfold_app();
    std::string frames;
    tui_host_t::run_scripted(app, "ss-", 0, frames);
    fact(gf_last_digest(frames) == "[D] w1 p's' g4 m4 c2 o0 b2",
         "'-' erases a pattern letter : the 's' unigram matches 4 seats");
  }
  {
    tui_app_t app = make_gramfold_app();
    std::string frames;
    tui_host_t::run_scripted(app, "ss[", 0, frames);
    fact(gf_last_digest(frames) == "[D] w2 p'ss' g7 m2 c2 o0 b2",
         "'[' is refused while the pattern owns the window");
    tui_host_t::run_scripted(app, "-", 0, frames);
    tui_host_t::run_scripted(app, "-", 0, frames);
    tui_host_t::run_scripted(app, "[", 0, frames);
    fact(gf_last_digest(frames) == "[D] w1 p'' g4 m0 c0 o0 b1",
         "with the pattern bare , '[' shrinks the browse window to 1 "
         "( four unigram classes )");
    tui_host_t::run_scripted(app, "]]", 0, frames);
    fact(gf_last_digest(frames) == "[D] w3 p'' g7 m0 c0 o0 b3",
         "']] grows the browse window to 3 ( seven trigram classes )");
  }
  {
    tui_app_t app = make_gramfold_app();
    std::string frames;
    tui_host_t::run_scripted(app, "x", 0, frames);
    fact(gf_last_digest(frames) == "[D] w1 p'x' g5 m0 c0 o0 b2",
         "typing 'x' : no seat matches , the pattern folds to its own "
         "singleton class ( g5 )");
    tui_host_t::run_scripted(app, "y", 0, frames);
    fact(gf_last_digest(frames) == "[D] w2 p'xy' g8 m0 c0 o0 b2",
         "typing 'y' : the two-letter miss folds alone again ( g8 )");
  }
  {
    tui_app_t app = make_gramfold_app();
    std::string frames;
    tui_host_t::run_scripted(app, "/", 0, frames);
    fact(gf_last_digest(frames) == "[D] w2 p'' g7 m0 c0 o1 b2",
         "'/' lights the whole group table ( digest o1 )");
  }
  {
    tui_app_t app = make_gramfold_app();
    std::string frames;
    tui_host_t::run_scripted(app, "ss/123", 0, frames);
    fact(gf_last_digest(frames) == "[D] w2 p'ss' g7 m2 c2 o1 b2",
         "unknown keys are ignored ( no state , no flash )");
  }
  {
    // the pattern cap : the 9th letter is refused
    tui_app_t app = make_gramfold_app();
    std::string frames;
    tui_host_t::run_scripted(app, "mississippi", 0, frames);
    const std::string full = gf_last_digest(frames);
    fact(full == "[D] w8 p'mississi' g4 m1 c0 o0 b2",
         "the 8-letter seat is full : the pattern caps at 'mississi' and "
         "matches seat 0");
    tui_host_t::run_scripted(app, "p", 0, frames);
    fact(gf_last_digest(frames) == full,
         "the 9th letter changes nothing ( the seat is full )");
  }
  {
    // the fold-vs-map bridge on a fixed draw
    std::vector<std::string> exprs{"mi", "is", "ss", "si", "ss",
                                   "ip", "pp", "pi", "pi", "pi"};
    std::map<std::string, std::vector<uintlen_t>> brute;
    for (uintlen_t e = 0; e < exprs.size(); ++e)
      brute[exprs[e]].push_back(e);
    const auto groups = calculate_equal_expression_gropus<version_t{}>(
        uintlen_t(exprs.size()), [&exprs](uintlen_t a, uintlen_t b) noexcept {
          return gf_str_cmp(exprs[a], exprs[b]);
        });
    bool ok = groups.nodes_index.size() == brute.size();
    for (const auto &kv : brute) {
      // the first seat of the brute class must head some fold row
      bool found = false;
      for (uintlen_t g = 0; g < groups.nodes_index.size(); ++g) {
        const uintlen_t begin = groups.nodes_index[g];
        const uintlen_t end = (g + 1 < groups.nodes_index.size())
                                  ? groups.nodes_index[g + 1]
                                  : uintlen_t(exprs.size());
        if (groups.edges[begin] == kv.second.front()) {
          found = end - begin == kv.second.size();
          for (uintlen_t k = 0; k + 1 < kv.second.size(); ++k)
            found = found &&
                    groups.edges[size_t(begin + 1 + k)] == kv.second[k + 1];
        }
      }
      ok = ok && found;
    }
    fact(ok, "the fold 's rows equal the std::map brute classes on the "
             "ten-bigram draw");
  }
  {
    // determinism : the same script twice renders byte-identical frames
    tui_app_t app_a = make_gramfold_app();
    tui_app_t app_b = make_gramfold_app();
    std::string frames_a, frames_b;
    tui_host_t::run_scripted(app_a, "issi,./0", 4, frames_a);
    tui_host_t::run_scripted(app_b, "issi,./0", 4, frames_b);
    fact(frames_a == frames_b,
         "the same script twice renders byte-identical frame streams");
    const char *why = "";
    fact(gf_audit_frames(frames_a, 12, why),
         "the 12-frame stream audits clean (24x80 , CSI-clean , prefix)");
  }
  {
    // three DIFFERENT scripts render DIFFERENT frames
    tui_app_t app_a = make_gramfold_app();
    tui_app_t app_b = make_gramfold_app();
    tui_app_t app_c = make_gramfold_app();
    std::string fa, fb, fc;
    tui_host_t::run_scripted(app_a, "ss", 2, fa);
    tui_host_t::run_scripted(app_b, "pp", 2, fb);
    tui_host_t::run_scripted(app_c, "]]", 2, fc);
    fact(fa != fb && fb != fc && fa != fc,
         "scripts ss / pp / ]] render three different frame streams");
    tui_app_t app_d = make_gramfold_app();
    tui_app_t app_e = make_gramfold_app();
    std::string fd, fe;
    tui_host_t::run_scripted(app_d, ".", 2, fd);
    tui_host_t::run_scripted(app_e, "/", 2, fe);
    fact(fd != fe, "script . vs script / differ ( jump vs overlay )");
  }
  {
    // the idle frames : empty input still renders a settled frame
    tui_app_t app = make_gramfold_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app, "", 5, frames);
    fact(steps == 5 && frames.size() == 5 * gf_frame_bytes,
         "an empty script with settle 5 renders 5 idle frames");
    const std::string first = frames.substr(0, gf_frame_bytes);
    fact(first != frames.substr(3 * gf_frame_bytes),
         "idle frames animate (the pulse char turns) but the digest holds");
    fact(gf_last_digest(frames) == "[D] w2 p'' g7 m0 c0 o0 b2",
         "5 idle ticks leave the state untouched");
  }
  {
    // the reset key restores the opening digest
    tui_app_t app = make_gramfold_app();
    std::string frames;
    tui_host_t::run_scripted(app, "issi]/,", 0, frames);
    std::string frames2;
    tui_host_t::run_scripted(app, "0", 0, frames2);
    fact(gf_last_digest(frames2) == "[D] w2 p'' g7 m0 c0 o0 b2",
         "'0' after seven actions restores the opening digest");
  }
  {
    // the independent model bridge on a fixed script
    tui_app_t app = make_gramfold_app();
    std::string frames;
    tui_host_t::run_scripted(app, "isip,.-]/0", 3, frames);
    gf_model_t model;
    gf_model_t::answer_t a;
    model.compute(model.pattern, model.browse_w, a);
    for (char k : std::string("isip,.-]/0"))
      model.key(k, a);
    fact(gf_last_digest(frames) == model.digest(a),
         "the independent std::map model reproduces the script digest");
  }
  {
    // the end-to-end piped face : the capture ends in the goodbye frame
    tui_host_t host_a;
    tui_app_t app = make_gramfold_app();
    std::string capture;
    host_a.run_piped(app, "ssq", 2, capture);
    tui_host_t host_b;
    tui_app_t app2 = make_gramfold_app();
    std::string capture2;
    host_b.run_piped(app2, "]]q", 2, capture2);
    const bool whole =
        capture.size() >= gf_frame_bytes && capture2.size() >= gf_frame_bytes;
    fact(whole,
         "run_piped captures whole frames end-to-end (both queues live)");
    const std::string tail1 =
        whole ? capture.substr(capture.size() - gf_frame_bytes) : std::string();
    const std::string tail2 =
        whole ? capture2.substr(capture2.size() - gf_frame_bytes)
              : std::string();
    fact(whole && tail1.compare(0, 7, "\x1b[2J\x1b[H") == 0 &&
             tail1.find("GRAMFOLD closed") != std::string::npos,
         "the piped capture ends in the whole GRAMFOLD goodbye frame");
    fact(whole && tail1.compare(0, 87, tail2, 0, 87) == 0,
         "both piped scripts end on the same goodbye title line");
  }
  {
    tui_app_t app = make_gramfold_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app, "sq", 0, frames);
    fact(steps == 1,
         "'q' quits on the first step (the goodbye frame is the last)");
  }
  std::printf("gramfold: %d facts, %d failed\n", total, failed);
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
inline int run_test_graph_users_tui_inter_agent_f_usage_gramfold(int argc,
                                                                 char **argv) {
  (void)argc;
  (void)argv;
  // ( 0 , 0 ) = the entry 's own defaults ( the rounds count + the golden seed
  // ) .
  return run_gramfold_selffuzz(0, 0);
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_f_gramfold_FILE_
