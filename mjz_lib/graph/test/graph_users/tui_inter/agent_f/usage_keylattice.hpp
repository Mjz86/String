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
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_f_keylattice_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_f_keylattice_FILE_
#include "../../../../../byte_str/formatting/format.hpp"
#include "../../../../search_depth_first.hpp"
#include "../../../tui_host.hpp"

// TEXT-WORKBENCH project 1 -- KEYLATTICE ( agent_f , the depth-first
// family face ) : a live edit-distance lattice walker . the target word
// is "lattice" , the query is TYPED -- and every keystroke re-prices the
// whole ( n+1 ) x ( m+1 ) cell DAG with a fresh Wagner-Fischer pass ,
// then the lib 's calculate_depth_first_intervals kernel RE-WALKS the
// lattice from the source cell : the DFS tree edges ARE the greedy
// edit script ( diag-first rows : match preferred over insert/delete ) ,
// every lattice arc is classified live ( tree / forward / cross , a DAG
// answers zero back edges -- pinned ) and the pre-order the walk answers
// IS the desk 's walk -- ',' and '.' step the cursor along it . the app
// state rides the std::function 's captures ( cause : the keys ; effect
// : the frame ) .
namespace mjz::graph_ns::test_ns {
namespace keylattice_detail {

using namespace mjz;
using namespace mjz::graph_ns;

inline constexpr uintlen_t kl_target_n = 7;
inline constexpr const char *kl_target = "lattice";
inline constexpr uintlen_t kl_query_cap = 12;
inline constexpr uintlen_t kl_frame_bytes = uintlen_t(7 + 24 * 81);

template <class StrT> inline std::string kl_std_str(const StrT &s) noexcept {
  return std::string(s.data(), s.data() + s.length());
}

inline void kl_pad(const std::string &line, std::string &out) noexcept {
  const std::string fixed = line.substr(0, 80);
  out += fixed;
  if (fixed.size() < 80)
    out.append(80 - fixed.size(), ' ');
  out += '\n';
}

inline char kl_price_char(uintlen_t price) noexcept {
  return char(price < 10 ? '0' + price : 'a' + (price - 10));
}

inline const std::string &kl_target_word() noexcept {
  static const std::string word{"lattice"};
  return word;
}

// the Wagner-Fischer core , shared by the recompute and the fuzz 's arm A
inline uintlen_t kl_dp(const std::string &target, const std::string &query,
                       std::vector<uintlen_t> &dist) noexcept {
  const uintlen_t rows = uintlen_t(target.size()) + 1;
  const uintlen_t cols = uintlen_t(query.size()) + 1;
  dist.assign(rows * cols, 0);
  for (uintlen_t i = 0; i < rows; ++i)
    dist[i * cols] = i;
  for (uintlen_t j = 0; j < cols; ++j)
    dist[j] = j;
  for (uintlen_t i = 1; i < rows; ++i)
    for (uintlen_t j = 1; j < cols; ++j) {
      const uintlen_t sub =
          dist[(i - 1) * cols + (j - 1)] +
          (uintlen_t(target[i - 1]) != uintlen_t(query[j - 1]) ? 1u : 0u);
      const uintlen_t del = dist[(i - 1) * cols + j] + 1;
      const uintlen_t ins = dist[i * cols + (j - 1)] + 1;
      dist[i * cols + j] =
          sub < del ? (sub < ins ? sub : ins) : (del < ins ? del : ins);
    }
  return dist.back();
}

// the live recompute : a fresh DP + a fresh lib DFS walk over the
// rebuilt lattice CSR . pure function of the state .
struct kl_view_t {
  std::vector<uintlen_t> dist{};
  std::vector<uintlen_t> order{};     // the DFS pre-order ( the walk )
  std::vector<uintlen_t> rank{};      // node -> walk rank
  std::vector<uintlen_t> parent{};    // the DFS tree parents
  std::array<uintlen_t, 4> classes{}; // tree / forward / cross / back
  uintlen_t width{};                  // m+1
  uintlen_t nodes{};
  uintlen_t edges{};
  uintlen_t edit_distance{};
};

inline uintlen_t kl_node(uintlen_t row, uintlen_t col,
                         const kl_view_t &v) noexcept {
  return row * v.width + col;
}

inline void kl_recompute(const std::string &query, kl_view_t &v) noexcept {
  const uintlen_t m = uintlen_t(query.size());
  const uintlen_t rows = kl_target_n + 1;
  const uintlen_t cols = m + 1;
  v.width = cols;
  v.nodes = rows * cols;
  v.edit_distance = kl_dp(kl_target_word(), query, v.dist);
  // the lattice CSR : diag ( match / substitute ) first , then the
  // delete ( down ) , then the insert ( right ) -- the walk 's order .
  v.edges = 0;
  std::vector<std::vector<uintlen_t>> rows_list(v.nodes);
  for (uintlen_t i = 0; i < rows; ++i)
    for (uintlen_t j = 0; j < cols; ++j) {
      const uintlen_t self = i * cols + j;
      if (i + 1 < rows && j + 1 < cols) {
        rows_list[self].push_back((i + 1) * cols + (j + 1));
        ++v.edges;
      }
      if (i + 1 < rows) {
        rows_list[self].push_back((i + 1) * cols + j);
        ++v.edges;
      }
      if (j + 1 < cols) {
        rows_list[self].push_back(i * cols + (j + 1));
        ++v.edges;
      }
    }
  const auto forest = make_basic_forest<version_t{}>(rows_list);
  v.classes = {};
  v.order.clear();
  v.rank.assign(v.nodes, 0);
  v.parent.assign(v.nodes, uintlen_t(-1));
  std::vector<uintlen_t> b(v.nodes, 0);
  std::vector<uintlen_t> e(v.nodes, 0);
  std::vector<uintlen_t> p(v.nodes, 0);
  std::vector<uintlen_t> visit{0};
  const auto on_entry = [&v](uintlen_t, uintlen_t node, uintlen_t) noexcept {
    v.rank[node] = uintlen_t(v.order.size());
    v.order.push_back(node);
  };
  const auto on_tree = [&v](edge_id_t<version_t{}>) noexcept {
    ++v.classes[0];
  };
  const auto on_fwd = [&v](edge_id_t<version_t{}>) noexcept { ++v.classes[1]; };
  const auto on_cross = [&v](edge_id_t<version_t{}>) noexcept {
    ++v.classes[2];
  };
  const auto on_back = [&v](edge_id_t<version_t{}>) noexcept {
    ++v.classes[3];
  };
  const auto on_exit = [](uintlen_t, uintlen_t, uintlen_t) noexcept {};
  calculate_depth_first_intervals<version_t{}>(b, e, p, forest, visit, on_entry,
                                               on_tree, on_back, on_cross,
                                               on_fwd, on_exit);
  v.parent = p;
}

struct kl_state_t {
  std::string query{};
  uintlen_t cur_rank{};
  bool overlay{};
  bool quit{};
  uintlen_t tick{};
  std::string msg{"type to re-price the lattice"};
};

inline void kl_settle_cursor(kl_state_t &st, const kl_view_t &v) noexcept {
  if (v.order.empty()) {
    st.cur_rank = 0;
    return;
  }
  if (st.cur_rank >= v.order.size())
    st.cur_rank = v.order.size() - 1;
}

inline std::string kl_digest(const kl_state_t &st,
                             const kl_view_t &v) noexcept {
  const uintlen_t node =
      v.order.empty()
          ? 0
          : v.order[st.cur_rank < v.order.size() ? st.cur_rank
                                                 : v.order.size() - 1];
  std::string out = "[D] d";
  out += std::to_string(unsigned(v.edit_distance));
  out += " q'";
  out += st.query;
  out += "' t";
  out += std::to_string(unsigned(v.classes[0]));
  out += " f";
  out += std::to_string(unsigned(v.classes[1]));
  out += " c";
  out += std::to_string(unsigned(v.classes[2]));
  out += " b";
  out += std::to_string(unsigned(v.classes[3]));
  out += " h";
  out += std::to_string(unsigned(node / v.width));
  out += ",";
  out += std::to_string(unsigned(node % v.width));
  out += " u";
  out += std::to_string(unsigned(st.cur_rank));
  out += " o";
  out += std::to_string(unsigned(st.overlay ? 1u : 0u));
  return out;
}

inline bool kl_is_script_cell(uintlen_t node, const kl_view_t &v) noexcept {
  uintlen_t cur = v.nodes - 1; // the sink
  while (cur != uintlen_t(-1)) {
    if (cur == node)
      return true;
    cur = v.parent[cur];
  }
  return false;
}

inline void kl_apply_key(kl_state_t &st, char key) noexcept {
  if (st.quit)
    return;
  if (key == 'q') {
    st.quit = true;
    return;
  }
  if (key >= 'a' && key <= 'z' && key != 'q') {
    if (st.query.size() < kl_query_cap) {
      st.query += key;
      st.msg = "a typed letter re-prices every DAG path";
      kl_view_t v;
      kl_recompute(st.query, v);
      kl_settle_cursor(st, v);
    } else {
      st.msg = "the query seat is full ( 12 letters )";
    }
    return;
  }
  switch (key) {
  case '-':
    if (st.query.empty()) {
      st.msg = "nothing to erase";
      return;
    }
    st.query.pop_back();
    st.msg = "the last letter falls off the lattice";
    {
      kl_view_t v;
      kl_recompute(st.query, v);
      kl_settle_cursor(st, v);
    }
    return;
  case ',':
  case '.':
  case '[':
  case ']': {
    kl_view_t v;
    kl_recompute(st.query, v);
    kl_settle_cursor(st, v);
    const uintlen_t rank_count = uintlen_t(v.order.size());
    if (key == ',') {
      if (st.cur_rank > 0) {
        --st.cur_rank;
        st.msg = "the walker steps back along the DFS walk";
      } else {
        st.msg = "the walk starts here";
      }
    } else if (key == '.') {
      if (st.cur_rank + 1 < rank_count) {
        ++st.cur_rank;
        st.msg = "the walker steps on along the DFS walk";
      } else {
        st.msg = "the walk ends here";
      }
    } else if (key == '[') {
      st.cur_rank = 0;
      st.msg = "the walker teleports to the source cell";
    } else {
      st.cur_rank = v.rank[v.nodes - 1];
      st.msg = "the walker teleports to the sink cell";
    }
    return;
  }
  case '/':
    st.overlay = !st.overlay;
    st.msg = st.overlay ? "the script-path overlay burns in"
                        : "the overlay fades out";
    return;
  case '0':
    st.query.clear();
    st.cur_rank = 0;
    st.overlay = false;
    st.msg = "the desk resets -- the lattice is bare";
    return;
  default:
    return; // unknown keys are ignored ( no state , no flash )
  }
}

inline void kl_render(const kl_state_t &st, std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const char pulse[4] = {'|', '/', '-', '\\'};
  std::string title = "KEYLATTICE -- every typed letter re-prices the DAG ";
  title += pulse[st.tick % 4];
  kl_pad(std::string(80, ' ').replace((80 - title.size()) / 2, title.size(),
                                      title),
         out);
  kl_pad(" keys: a-z=type  - =erase  , .=walk  [ ]=home/end  /=overlay  "
         "0=reset  q=quit",
         out);
  kl_view_t v;
  kl_recompute(st.query, v);
  std::string hud = kl_std_str(mjz::bstr_ns::format_ns::format(
      mjz::bstr_ns::format_ns::fmt_litteral_ns::operator_fmt<
          version_t{},
          " dist {} cells {} arcs {} tree {} fwd {} cross {} back {} "
          "walk {}">(),
      unsigned(v.edit_distance), unsigned(v.nodes), unsigned(v.edges),
      unsigned(v.classes[0]), unsigned(v.classes[1]), unsigned(v.classes[2]),
      unsigned(v.classes[3]), unsigned(v.order.size())));
  kl_pad(" " + hud, out);
  kl_pad(std::string(" >> ") + st.msg, out);
  // the lattice : one glyph row per target row , the price chars
  const uintlen_t rows = kl_target_n + 1;
  const uintlen_t cols = v.width;
  for (uintlen_t i = 0; i < rows; ++i) {
    std::string line = "  ";
    if (i == 0)
      line += "  #";
    else
      line += "  ", line += kl_target[i - 1];
    for (uintlen_t j = 0; j < cols; ++j) {
      const uintlen_t self = i * cols + j;
      const bool cursor =
          !v.order.empty() &&
          v.order[st.cur_rank < v.order.size() ? st.cur_rank
                                               : v.order.size() - 1] == self;
      const bool script = kl_is_script_cell(self, v);
      const char price = kl_price_char(v.dist[self]);
      if (cursor)
        line += " (@)";
      else if (script && st.overlay)
        line += " [", line += price, line += "]";
      else
        line += "  ", line += price, line += " ";
    }
    kl_pad(line, out);
  }
  kl_pad(" top row: the empty prefix -- prices grow right ( insert ) and "
         "down ( delete )",
         out);
  kl_pad(" legend: (@) walker  [x] on the greedy script path  x = hex "
         "price of the cell",
         out);
  kl_pad(" " + kl_digest(st, v), out);
  kl_pad(" the DFS tree IS the greedy edit script : follow the tree edges "
         "source -> sink",
         out);
  kl_pad("", out);
  kl_pad("", out);
  while (out.size() < kl_frame_bytes)
    kl_pad("", out);
  out.resize(kl_frame_bytes);
}

} // namespace keylattice_detail

// the app face : the closure 's captures ARE the state .
inline tui_app_t make_keylattice_app() noexcept {
  keylattice_detail::kl_state_t st{};
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      keylattice_detail::kl_apply_key(st, key);
    ++st.tick;
    keylattice_detail::kl_render(st, io);
    if (st.quit) {
      const std::string bye_title =
          "KEYLATTICE closed -- the lattice keeps its prices";
      const std::string bye_line = std::string(80, ' ').replace(
          (80 - bye_title.size()) / 2, bye_title.size(), bye_title);
      io.replace(uintlen_t(7), 80, bye_line);
      return false;
    }
    return true;
  };
  return app;
}

namespace keylattice_detail {

inline bool kl_audit_frames(const std::string &frames, uintlen_t expect_count,
                            const char *&why) noexcept {
  why = "";
  if (frames.size() % kl_frame_bytes != 0) {
    why = "frame stream is not a whole number of 1951-byte frames";
    return false;
  }
  const uintlen_t count = uintlen_t(frames.size() / kl_frame_bytes);
  if (count != expect_count) {
    why = "frame count mismatch";
    return false;
  }
  for (uintlen_t frame = 0; frame < count; ++frame) {
    const std::string one =
        frames.substr(uintlen_t(frame) * kl_frame_bytes, kl_frame_bytes);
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

inline std::string kl_last_digest(const std::string &frames) noexcept {
  if (frames.size() < kl_frame_bytes)
    return "";
  const std::string last =
      frames.substr(frames.size() - kl_frame_bytes, kl_frame_bytes);
  const uintlen_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  const uintlen_t end = last.find('\n', hit);
  std::string out = last.substr(hit, end - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}

inline uint64_t kl_next(uint64_t &state) noexcept {
  constexpr uint64_t mul = 6364136223846793005ULL;
  constexpr uint64_t add = 1442695040888963407ULL;
  state = state * mul + add;
  uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  z = z ^ (z >> 31);
  return z;
}

// the independent recursive Levenshtein oracle ( memo table spelled the
// classic top-down way -- no shared code with the iterative DP ) .
inline uintlen_t kl_lev_rec(const std::string &a, const std::string &b,
                            std::vector<uintlen_t> &memo,
                            uintlen_t stride) noexcept {
  if (a.empty())
    return uintlen_t(b.size());
  if (b.empty())
    return uintlen_t(a.size());
  const uintlen_t key = uintlen_t(a.size()) * stride + uintlen_t(b.size());
  if (memo[key] != uintlen_t(-1))
    return memo[key];
  const char ac = a.back();
  const std::string ax = a.substr(0, a.size() - 1);
  const std::string bx = b.substr(0, b.size() - 1);
  const uintlen_t sub =
      kl_lev_rec(ax, bx, memo, stride) + uintlen_t(ac != b.back());
  const uintlen_t del = kl_lev_rec(ax, b, memo, stride) + 1;
  const uintlen_t ins = kl_lev_rec(a, bx, memo, stride) + 1;
  const uintlen_t best =
      sub < del ? (sub < ins ? sub : ins) : (del < ins ? del : ins);
  memo[key] = best;
  return best;
}

// the independent DFS model : a classic RECURSIVE depth-first walk with
// the same row order , its own classification rules , its own cursor --
// the fuzz oracle behind the app 's every rendered digest .
struct kl_model_t {
  std::string query{};
  uintlen_t cur_rank{};
  bool overlay{};
  bool quit{};

  struct walk_t {
    std::vector<uintlen_t> begin{};
    std::vector<uintlen_t> end{};
    std::vector<uintlen_t> order{};
    std::vector<uintlen_t> parent{};
    std::array<uintlen_t, 4> classes{};
    uintlen_t timer{};
    std::vector<uintlen_t> dist{};
    uintlen_t width{};
    uintlen_t nodes{};
  };

  static void dfs_rec(uintlen_t u,
                      const std::vector<std::vector<uintlen_t>> &rows,
                      walk_t &w) noexcept {
    w.begin[u] = ++w.timer;
    w.order.push_back(u);
    for (uintlen_t v : rows[u]) {
      if (w.begin[v] == 0) {
        ++w.classes[0];
        w.parent[v] = u;
        dfs_rec(v, rows, w);
      } else if (w.end[v] == 0) {
        ++w.classes[3];
      } else if (w.begin[u] <= w.begin[v]) {
        ++w.classes[1];
      } else {
        ++w.classes[2];
      }
    }
    w.end[u] = ++w.timer;
  }

  static void compute(const std::string &query, walk_t &w,
                      std::vector<std::vector<uintlen_t>> &rows) noexcept {
    const uintlen_t m = uintlen_t(query.size());
    const uintlen_t r = kl_target_n + 1;
    const uintlen_t c = m + 1;
    w.width = c;
    w.nodes = r * c;
    w.dist.assign(w.nodes, 0);
    for (uintlen_t i = 0; i < r; ++i)
      w.dist[i * c] = i;
    for (uintlen_t j = 0; j < c; ++j)
      w.dist[j] = j;
    for (uintlen_t i = 1; i < r; ++i)
      for (uintlen_t j = 1; j < c; ++j) {
        const uintlen_t s =
            w.dist[(i - 1) * c + (j - 1)] +
            (uintlen_t(kl_target[i - 1]) != uintlen_t(query[j - 1]) ? 1u : 0u);
        const uintlen_t d = w.dist[(i - 1) * c + j] + 1;
        const uintlen_t n2 = w.dist[i * c + (j - 1)] + 1;
        w.dist[i * c + j] = s < d ? (s < n2 ? s : n2) : (d < n2 ? d : n2);
      }
    rows.assign(w.nodes, {});
    for (uintlen_t i = 0; i < r; ++i)
      for (uintlen_t j = 0; j < c; ++j) {
        const uintlen_t self = i * c + j;
        if (i + 1 < r && j + 1 < c)
          rows[self].push_back((i + 1) * c + (j + 1));
        if (i + 1 < r)
          rows[self].push_back((i + 1) * c + j);
        if (j + 1 < c)
          rows[self].push_back(i * c + (j + 1));
      }
    w.begin.assign(w.nodes, 0);
    w.end.assign(w.nodes, 0);
    w.parent.assign(w.nodes, uintlen_t(-1));
    w.order.clear();
    w.classes = {};
    w.timer = 0;
    dfs_rec(0, rows, w);
  }

  void key(char k, walk_t &w,
           std::vector<std::vector<uintlen_t>> &rows) noexcept {
    if (quit)
      return;
    if (k == 'q') {
      quit = true;
      return;
    }
    compute(query, w, rows);
    if (cur_rank >= w.order.size())
      cur_rank = w.order.size() - 1;
    const uintlen_t rank_count = uintlen_t(w.order.size());
    if (k >= 'a' && k <= 'z' && k != 'q') {
      if (query.size() < kl_query_cap)
        query += k;
      compute(query, w, rows);
      if (cur_rank >= w.order.size())
        cur_rank = w.order.size() - 1;
      return;
    }
    if (k == '-') {
      if (!query.empty())
        query.pop_back();
      compute(query, w, rows);
      if (cur_rank >= w.order.size())
        cur_rank = w.order.size() - 1;
      return;
    }
    if (k == ',') {
      if (cur_rank > 0)
        --cur_rank;
      return;
    }
    if (k == '.') {
      if (cur_rank + 1 < rank_count)
        ++cur_rank;
      return;
    }
    if (k == '[') {
      cur_rank = 0;
      return;
    }
    if (k == ']') {
      const auto it = std::find(w.order.begin(), w.order.end(),
                                w.order.empty() ? 0u : w.nodes - 1);
      cur_rank = uintlen_t(it - w.order.begin());
      return;
    }
    if (k == '/') {
      overlay = !overlay;
      return;
    }
    if (k == '0') {
      query.clear();
      cur_rank = 0;
      overlay = false;
      compute(query, w, rows);
      return;
    }
  }

  std::string digest(const walk_t &w) const noexcept {
    const uintlen_t node =
        w.order.empty()
            ? 0
            : w.order[cur_rank < w.order.size() ? cur_rank
                                                : w.order.size() - 1];
    std::string out = "[D] d";
    out += std::to_string(unsigned(w.dist[w.nodes - 1]));
    out += " q'";
    out += query;
    out += "' t";
    out += std::to_string(unsigned(w.classes[0]));
    out += " f";
    out += std::to_string(unsigned(w.classes[1]));
    out += " c";
    out += std::to_string(unsigned(w.classes[2]));
    out += " b";
    out += std::to_string(unsigned(w.classes[3]));
    out += " h";
    out += std::to_string(unsigned(node / w.width));
    out += ",";
    out += std::to_string(unsigned(node % w.width));
    out += " u";
    out += std::to_string(unsigned(cur_rank));
    out += " o";
    out += std::to_string(unsigned(overlay ? 1u : 0u));
    return out;
  }
};

} // namespace keylattice_detail

// >= 1000 deterministic seeded checks : arm A the iterative lattice DP
// vs the recursive Levenshtein oracle ; arm B the lib DFS kernel 's
// classification / intervals vs the naive recursive DFS oracle on
// random digraphs ; arm C random key scripts replayed through the real
// app vs the independent model + the frame audit .
inline int run_keylattice_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  using namespace keylattice_detail;
  uint64_t state = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks = 0;
  uintlen_t fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 1000;
  // arm A : the DP vs the recursive Levenshtein oracle
  for (uintlen_t round = 0; round < rounds; ++round) {
    std::string target;
    const uintlen_t tn = 1 + uintlen_t(kl_next(state) % 8u);
    for (uintlen_t i = 0; i < tn; ++i)
      target += char('a' + uintlen_t(kl_next(state) % 3u));
    std::string query;
    const uintlen_t qn = uintlen_t(kl_next(state) % 8u);
    for (uintlen_t i = 0; i < qn; ++i)
      query += char('a' + uintlen_t(kl_next(state) % 3u));
    kl_view_t v;
    kl_recompute(query, v);
    std::vector<uintlen_t> dist{};
    const uintlen_t got = kl_dp(target, query, dist);
    const uintlen_t stride = qn + 1;
    std::vector<uintlen_t> memo((tn + 1) * stride, uintlen_t(-1));
    const uintlen_t want = kl_lev_rec(target, query, memo, stride);
    ++checks;
    if (got != want)
      ++fails;
    ++checks;
    if (v.edit_distance != v.dist[v.nodes - 1])
      ++fails;
    ++checks;
    {
      std::vector<uintlen_t> lattice_dist{};
      if (v.edit_distance != kl_dp(kl_target_word(), query, lattice_dist))
        ++fails;
    }
  }
  // arm B : the lib DFS kernel vs the naive recursive DFS oracle
  for (uintlen_t round = 0; round < rounds; ++round) {
    const uintlen_t n = 4 + uintlen_t(kl_next(state) % 7u);
    std::vector<std::vector<uintlen_t>> rows(n);
    for (uintlen_t u = 0; u < n; ++u) {
      const uintlen_t deg = uintlen_t(kl_next(state) % 4u);
      for (uintlen_t d = 0; d < deg; ++d)
        rows[u].push_back(uintlen_t(kl_next(state) % n));
    }
    std::vector<uintlen_t> visit(n);
    for (uintlen_t i = 0; i < n; ++i)
      visit[i] = i;
    for (uintlen_t i = 1; i < n; ++i) {
      const uintlen_t j = uintlen_t(kl_next(state) % (i + 1));
      const uintlen_t tmp = visit[i];
      visit[i] = visit[j];
      visit[j] = tmp;
    }
    const auto forest = make_basic_forest<version_t{}>(rows);
    std::vector<uintlen_t> b(n, 0), e(n, 0), p(n, 0);
    std::vector<uintlen_t> lib_order;
    std::array<uintlen_t, 4> lib_classes{};
    std::vector<std::pair<uintlen_t, uintlen_t>> lib_tree;
    const auto on_entry = [&lib_order](uintlen_t, uintlen_t node,
                                       uintlen_t) noexcept {
      lib_order.push_back(node);
    };
    const auto on_tree = [&lib_classes,
                          &lib_tree](edge_id_t<version_t{}> ed) noexcept {
      ++lib_classes[0];
      lib_tree.emplace_back(ed.from, ed.to);
    };
    const auto on_fwd = [&lib_classes](edge_id_t<version_t{}>) noexcept {
      ++lib_classes[1];
    };
    const auto on_cross = [&lib_classes](edge_id_t<version_t{}>) noexcept {
      ++lib_classes[2];
    };
    const auto on_back = [&lib_classes](edge_id_t<version_t{}>) noexcept {
      ++lib_classes[3];
    };
    const auto on_exit = [](uintlen_t, uintlen_t, uintlen_t) noexcept {};
    calculate_depth_first_intervals<version_t{}>(b, e, p, forest, visit,
                                                 on_entry, on_tree, on_back,
                                                 on_cross, on_fwd, on_exit);
    kl_model_t::walk_t w;
    w.begin.assign(n, 0);
    w.end.assign(n, 0);
    w.parent.assign(n, uintlen_t(-1));
    w.timer = 0;
    for (uintlen_t root : visit)
      if (w.begin[root] == 0)
        kl_model_t::dfs_rec(root, rows, w);
    ++checks;
    if (lib_order != w.order)
      ++fails;
    ++checks;
    if (lib_classes != w.classes)
      ++fails;
    ++checks;
    if (b != w.begin)
      ++fails;
    ++checks;
    if (e != w.end)
      ++fails;
    ++checks;
    if (p != w.parent)
      ++fails;
  }
  // arm C : random key scripts through the real app vs the model
  const std::string key_bag = "abcdeflatice-,.[]/0z";
  for (uintlen_t round = 0; round < rounds; ++round) {
    kl_model_t model;
    kl_model_t::walk_t w;
    std::vector<std::vector<uintlen_t>> rows;
    std::string script;
    const uintlen_t len = 6 + uintlen_t(kl_next(state) % 25u);
    for (uintlen_t idx = 0; idx < len; ++idx)
      script += key_bag[uintlen_t(kl_next(state) % key_bag.size())];
    tui_app_t app = make_keylattice_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 3, frames);
    for (char k : script)
      model.key(k, w, rows);
    ++checks;
    if (kl_last_digest(frames) != model.digest(w))
      ++fails;
    const char *why = "";
    ++checks;
    if (!kl_audit_frames(frames, uintlen_t(script.size() + 3), why))
      ++fails;
  }
  std::printf("keylattice self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(fails);
}

// 20+ hand-pinned deterministic facts : the lattice prices , the lib DFS
// classification , and the input-driven transitions .
inline bool run_keylattice_facts() noexcept {
  using namespace keylattice_detail;
  int total = 0;
  int failed = 0;
  auto fact = [&](bool ok, const char *desc) {
    ++total;
    failed += !ok;
    std::printf("keylattice: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  };
  fact(std::string(kl_target).size() == kl_target_n &&
           kl_frame_bytes == uintlen_t(1951),
       "the target word is 'lattice' ( 7 letters ) and a frame is 1951 bytes");
  {
    kl_view_t v;
    kl_recompute("", v);
    fact(v.edit_distance == 7 && v.nodes == 8 && v.edges == 7 &&
             v.classes[0] == 7 && v.classes[1] == 0 && v.classes[2] == 0 &&
             v.classes[3] == 0,
         "the bare lattice : 7 deletes , the 8-cell column is one pure "
         "DFS chain");
  }
  {
    kl_view_t v;
    kl_recompute("l", v);
    fact(v.edit_distance == 6 && v.nodes == 16 && v.edges == 29 &&
             v.classes[0] == 15 && v.classes[1] == 0 && v.classes[2] == 14 &&
             v.classes[3] == 0,
         "query 'l' : the 16-cell DAG walks 15 tree + 14 cross + 0 forward "
         "+ 0 back");
  }
  {
    kl_view_t v;
    kl_recompute("latt", v);
    fact(v.edit_distance == 3,
         "query 'latt' : the lattice prices the three tail deletes");
    kl_view_t v2;
    kl_recompute("lattice", v2);
    fact(v2.edit_distance == 0 && v2.classes[3] == 0 &&
             v2.classes[0] == v2.nodes - 1,
         "query 'lattice' : distance 0 , the DFS tree spans all 64 cells , "
         "still zero back edges");
    kl_view_t v3;
    kl_recompute("latxice", v3);
    fact(v3.edit_distance == 1,
         "query 'latxice' : exactly one substitution off the target");
  }
  {
    // the lib DFS kernel pinned on a tiny hand-derived digraph
    std::vector<std::vector<uintlen_t>> rows{{1, 2}, {2}, {}, {2, 3, 4}, {}};
    const auto forest = make_basic_forest<version_t{}>(rows);
    std::vector<uintlen_t> b(5, 0), e(5, 0), p(5, 0);
    std::vector<uintlen_t> visit{0, 3};
    std::array<uintlen_t, 4> cls{};
    std::vector<uintlen_t> order;
    calculate_depth_first_intervals<version_t{}>(
        b, e, p, forest, visit,
        [&order](uintlen_t, uintlen_t node, uintlen_t) noexcept {
          order.push_back(node);
        },
        [&cls](edge_id_t<version_t{}>) noexcept { ++cls[0]; },
        [&cls](edge_id_t<version_t{}>) noexcept { ++cls[3]; },
        [&cls](edge_id_t<version_t{}>) noexcept { ++cls[2]; },
        [&cls](edge_id_t<version_t{}>) noexcept { ++cls[1]; },
        [](uintlen_t, uintlen_t, uintlen_t) noexcept {});
    fact(cls[0] == 3 && cls[1] == 1 && cls[2] == 1 && cls[3] == 1 &&
             order.size() == 5 && b[2] == 3 && e[2] == 4,
         "the lib DFS on the 5-node fixture : 3 tree + 1 forward + 1 cross "
         "+ 1 back ( the self-loop )");
  }
  {
    // the opening board
    tui_app_t app = make_keylattice_app();
    std::string frames;
    tui_host_t::run_scripted(app, "", 1, frames);
    fact(kl_last_digest(frames) == "[D] d7 q'' t7 f0 c0 b0 h0,0 u0 o0",
         "the opening board : bare , walker at the source , walk rank 0");
  }
  {
    tui_app_t app = make_keylattice_app();
    std::string frames;
    tui_host_t::run_scripted(app, "l", 0, frames);
    fact(kl_last_digest(frames) == "[D] d6 q'l' t15 f0 c14 b0 h0,0 u0 o0",
         "one typed 'l' : the 16-cell lattice re-prices to distance 6");
  }
  {
    tui_app_t app = make_keylattice_app();
    std::string frames;
    tui_host_t::run_scripted(app, "lattice", 0, frames);
    fact(kl_last_digest(frames) == "[D] d0 q'lattice' t63 f0 c98 b0 h0,0 u0 o0",
         "typing 'lattice' letter by letter : the distance drains to 0");
  }
  {
    tui_app_t app = make_keylattice_app();
    std::string frames;
    tui_host_t::run_scripted(app, "latxice", 0, frames);
    fact(kl_last_digest(frames) == "[D] d1 q'latxice' t63 f0 c98 b0 h0,0 u0 o0",
         "typing 'latxice' : the single substitution prices distance 1");
  }
  {
    tui_app_t app = make_keylattice_app();
    std::string frames;
    tui_host_t::run_scripted(app, "lattice-", 0, frames);
    fact(kl_last_digest(frames) == "[D] d1 q'lattic' t55 f0 c84 b0 h0,0 u0 "
                                   "o0",
         "'-' erases the last typed letter ( the query falls back a column "
         ")");
  }
  {
    tui_app_t app = make_keylattice_app();
    std::string frames;
    tui_host_t::run_scripted(app, "latticextraz", 0, frames);
    const std::string full = kl_last_digest(frames);
    tui_host_t::run_scripted(app, "z", 0, frames);
    fact(full == "[D] d5 q'latticextraz' t103 f0 c168 b0 h0,0 u0 o0" &&
             kl_last_digest(frames) == full,
         "the 12-letter seat is full : the 13th letter changes nothing");
  }
  {
    tui_app_t app = make_keylattice_app();
    std::string frames;
    tui_host_t::run_scripted(app, "lattice", 0, frames);
    tui_host_t::run_scripted(app, ".", 0, frames);
    fact(kl_last_digest(frames) == "[D] d0 q'lattice' t63 f0 c98 b0 h1,1 u1 o0",
         "'.' steps the walker one cell along the DFS walk ( the diagonal "
         "dive )");
    tui_host_t::run_scripted(app, ",", 0, frames);
    fact(kl_last_digest(frames) == "[D] d0 q'lattice' t63 f0 c98 b0 h0,0 u0 o0",
         "',' steps the walker back to the source cell");
    tui_host_t::run_scripted(app, "]", 0, frames);
    fact(kl_last_digest(frames) == "[D] d0 q'lattice' t63 f0 c98 b0 h7,7 u7 o0",
         "']' teleports the walker to the sink cell ( rank 7 on the "
         "diagonal dive )");
    tui_host_t::run_scripted(app, "[", 0, frames);
    fact(kl_last_digest(frames) == "[D] d0 q'lattice' t63 f0 c98 b0 h0,0 u0 o0",
         "'[' teleports the walker home");
  }
  {
    tui_app_t app = make_keylattice_app();
    std::string frames;
    tui_host_t::run_scripted(app, "/", 0, frames);
    fact(kl_last_digest(frames) == "[D] d7 q'' t7 f0 c0 b0 h0,0 u0 o1",
         "'/' burns the script-path overlay into the digest ( o1 )");
  }
  {
    tui_app_t app = make_keylattice_app();
    std::string frames;
    tui_host_t::run_scripted(app, "123", 0, frames);
    fact(kl_last_digest(frames) == "[D] d7 q'' t7 f0 c0 b0 h0,0 u0 o0",
         "unknown keys are ignored ( no state , no flash )");
  }
  {
    // the tree chain : the DFS tree path from the sink to the source
    kl_view_t v;
    kl_recompute("lattice", v);
    uintlen_t chain = 0;
    uintlen_t cur = v.nodes - 1;
    while (cur != uintlen_t(-1)) {
      ++chain;
      cur = v.parent[cur];
    }
    fact(chain == 8 && v.rank[v.nodes - 1] == 7,
         "the greedy script path for 'lattice' is the pure diagonal : 8 "
         "cells source -> sink");
  }
  {
    // the tree invariant : a child 's walk rank always follows its parent 's
    kl_view_t v;
    kl_recompute("latti", v);
    bool ok = v.classes[0] == v.nodes - 1;
    for (uintlen_t node = 0; node < v.nodes && ok; ++node)
      if (v.parent[node] != uintlen_t(-1))
        ok = ok && v.rank[v.parent[node]] < v.rank[node];
    fact(ok, "every tree edge walks forward : a child 's rank follows its "
             "parent 's");
  }
  {
    // the DP vs the recursive oracle over a fixed batch
    bool ok = true;
    const char *queries[] = {"",      "l",      "a",       "lt",    "lat",
                             "latt",  "lattic", "lattice", "latte", "tical",
                             "attic", "cattle", "t",       "e",     "tac",
                             "cit",   "el",     "eel",     "late",  "lately"};
    for (const char *q : queries) {
      kl_view_t v;
      kl_recompute(q, v);
      const uintlen_t stride = uintlen_t(std::string(q).size()) + 1;
      std::vector<uintlen_t> memo((kl_target_n + 1) * stride, uintlen_t(-1));
      ok = ok && v.edit_distance == kl_lev_rec(kl_target, q, memo, stride);
    }
    fact(ok, "the lattice DP equals the recursive Levenshtein on 20 fixed "
             "queries");
  }
  {
    // determinism : the same script twice renders byte-identical frames
    tui_app_t app_a = make_keylattice_app();
    tui_app_t app_b = make_keylattice_app();
    std::string frames_a, frames_b;
    tui_host_t::run_scripted(app_a, "latti,.]//", 4, frames_a);
    tui_host_t::run_scripted(app_b, "latti,.]//", 4, frames_b);
    fact(frames_a == frames_b,
         "the same script twice renders byte-identical frame streams");
    const char *why = "";
    fact(kl_audit_frames(frames_a, 14, why),
         "the 14-frame stream audits clean (24x80 , CSI-clean , prefix)");
  }
  {
    // three DIFFERENT scripts render DIFFERENT frames
    tui_app_t app_a = make_keylattice_app();
    tui_app_t app_b = make_keylattice_app();
    tui_app_t app_c = make_keylattice_app();
    std::string fa, fb, fc;
    tui_host_t::run_scripted(app_a, "l", 2, fa);
    tui_host_t::run_scripted(app_b, "z", 2, fb);
    tui_host_t::run_scripted(app_c, "]", 2, fc);
    fact(fa != fb && fb != fc && fa != fc,
         "scripts l / z / ] render three different frame streams");
    tui_app_t app_d = make_keylattice_app();
    tui_app_t app_e = make_keylattice_app();
    std::string fd, fe;
    tui_host_t::run_scripted(app_d, ",", 2, fd);
    tui_host_t::run_scripted(app_e, ".", 2, fe);
    fact(fd != fe, "script , vs script . differ (the walker diverges)");
  }
  {
    // the idle frames : empty input still renders a settled frame
    tui_app_t app = make_keylattice_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app, "", 5, frames);
    fact(steps == 5 && frames.size() == 5 * kl_frame_bytes,
         "an empty script with settle 5 renders 5 idle frames");
    const std::string first = frames.substr(0, kl_frame_bytes);
    fact(first != frames.substr(3 * kl_frame_bytes),
         "idle frames animate (the pulse char turns) but the digest holds");
    fact(kl_last_digest(frames) == "[D] d7 q'' t7 f0 c0 b0 h0,0 u0 o0",
         "5 idle ticks leave the state untouched");
  }
  {
    // the reset key restores the opening digest
    tui_app_t app = make_keylattice_app();
    std::string frames;
    tui_host_t::run_scripted(app, "lattice]//", 0, frames);
    std::string frames2;
    tui_host_t::run_scripted(app, "0", 0, frames2);
    fact(kl_last_digest(frames2) == "[D] d7 q'' t7 f0 c0 b0 h0,0 u0 o0",
         "'0' after nine actions restores the opening digest");
  }
  {
    // the end-to-end piped face : the capture ends in the goodbye frame
    tui_host_t host_a;
    tui_app_t app = make_keylattice_app();
    std::string capture;
    host_a.run_piped(app, "lattq", 2, capture);
    tui_host_t host_b;
    tui_app_t app2 = make_keylattice_app();
    std::string capture2;
    host_b.run_piped(app2, "zzzq", 2, capture2);
    const bool whole =
        capture.size() >= kl_frame_bytes && capture2.size() >= kl_frame_bytes;
    fact(whole,
         "run_piped captures whole frames end-to-end (both queues live)");
    const std::string tail1 =
        whole ? capture.substr(capture.size() - kl_frame_bytes) : std::string();
    const std::string tail2 =
        whole ? capture2.substr(capture2.size() - kl_frame_bytes)
              : std::string();
    fact(whole && tail1.compare(0, 7, "\x1b[2J\x1b[H") == 0 &&
             tail1.find("KEYLATTICE closed") != std::string::npos,
         "the piped capture ends in the whole KEYLATTICE goodbye frame");
    fact(whole && tail1.compare(0, 87, tail2, 0, 87) == 0,
         "both piped scripts end on the same goodbye title line");
  }
  {
    tui_app_t app = make_keylattice_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app, "lq", 0, frames);
    fact(steps == 1,
         "'q' quits on the first step (the goodbye frame is the last)");
  }
  std::printf("keylattice: %d facts, %d failed\n", total, failed);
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
run_test_graph_users_tui_inter_agent_f_usage_keylattice(int argc, char **argv) {
  (void)argc;
  (void)argv;
  // ( 0 , 0 ) = the entry 's own defaults ( the rounds count + the golden seed
  // ) .
  return run_keylattice_selffuzz(0, 0);
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_f_keylattice_FILE_
