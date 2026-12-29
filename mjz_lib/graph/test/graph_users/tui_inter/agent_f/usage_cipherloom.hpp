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
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_f_cipherloom_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_f_cipherloom_FILE_
#include "../../../../../byte_str/formatting/format.hpp"
#include "../../../../scc_analysis.hpp"
#include "../../../tui_host.hpp"

// TEXT-WORKBENCH project 4 -- CIPHERLOOM ( agent_f , the SCC family
// face ) : a live substitution-cipher bench . the workbench text is the
// ciphertext ( a ROT13 scramble of "the slow brown fox jumps over the
// lazy dog" ) and the graph IS the evolving key : one node per alphabet
// letter , one arc cipher -> plain per binding , so the key is a
// functional graph the keyboard edits letter by letter . every keystroke
// re-runs calculate_strongly_connected_components_canon_analysis over
// the whole key graph -- the SCC rows with scc_has_cycle ARE the key 's
// closed orbits ( solve a reciprocal ROT13 pair and the orbit panel
// lights a 2-loop ; bind a letter to itself and a 1-loop burns in ) ,
// the condensation DAG is the chain forest the key carries , and the
// decoded line re-letters live ( '?' for the silent seats ) . collisions
// ( two cipher seats claiming one plain ) are counted live too . the app
// state rides the std::function 's captures ( cause : the keys ; effect :
// the frame ) .
namespace mjz::graph_ns::test_ns {
namespace cipherloom_detail {

using namespace mjz;
using namespace mjz::graph_ns;

inline constexpr uintlen_t cl_frame_bytes = uintlen_t(7 + 24 * 81);
inline constexpr uintlen_t cl_alpha_n = 26;
using cl_key_t = std::array<uintlen_t, cl_alpha_n>; // 0 = silent , else 1+plain

inline const std::string &cl_plain_text() noexcept {
  static const std::string s{"the slow brown fox jumps over the lazy dog"};
  return s;
}

inline const std::string &cl_cipher_text() noexcept {
  static const std::string s{"gur fybj oebja sbk whzcf bire gur ynml qbt"};
  return s;
}

inline char cl_rot13(char c) noexcept {
  if (c >= 'a' && c <= 'm')
    return char(int(c) + 13);
  if (c >= 'n' && c <= 'z')
    return char(int(c) - 13);
  return c;
}

// the seats : the distinct cipher letters , ascending -- the workbench
// row order the focus walks
inline const std::vector<uintlen_t> &cl_seats() noexcept {
  static const std::vector<uintlen_t> seats = [] {
    std::vector<uintlen_t> seats;
    bool seen[cl_alpha_n] = {};
    for (const char c : cl_cipher_text())
      if (c >= 'a' && c <= 'z' && !seen[unsigned(c - 'a')]) {
        seen[unsigned(c - 'a')] = true;
        seats.push_back(uintlen_t(c - 'a'));
      }
    std::sort(seats.begin(), seats.end());
    return seats;
  }();
  return seats;
}

template <class StrT> inline std::string cl_std_str(const StrT &s) noexcept {
  return std::string(s.data(), s.data() + s.length());
}

inline void cl_pad(const std::string &line, std::string &out) noexcept {
  const std::string fixed = line.substr(0, 80);
  out += fixed;
  if (fixed.size() < 80)
    out.append(80 - fixed.size(), ' ');
  out += '\n';
}

// the live recompute : a fresh functional-graph CSR + a fresh lib SCC
// canon pass . pure function of the state .
struct cl_view_t {
  uintlen_t bound{};
  uintlen_t loops{};   // the scc_has_cycle rows ( the closed orbits )
  uintlen_t clashes{}; // plain letters claimed by >= 2 cipher seats
  uintlen_t biggest{}; // the largest scc row
  uintlen_t groups{};  // the row count ( the chain + orbit partition )
  std::vector<std::vector<uintlen_t>> orbit_rows{}; // the cycle rows ,
                                                    // members ascending
};

inline void cl_recompute(const cl_key_t &key, cl_view_t &v) noexcept {
  std::vector<std::vector<uintlen_t>> rows(cl_alpha_n);
  v.bound = 0;
  for (uintlen_t u = 0; u < cl_alpha_n; ++u)
    if (key[u]) {
      rows[u].push_back(key[u] - 1); // the arc cipher -> plain
      ++v.bound;
    }
  const auto forest = make_basic_forest<version_t{}>(rows);
  const auto an =
      calculate_strongly_connected_components_canon_analysis<version_t{}>(
          forest);
  v.loops = 0;
  v.clashes = 0;
  v.biggest = 0;
  v.groups = an.sccs.node_count();
  v.orbit_rows.clear();
  uintlen_t claims[cl_alpha_n] = {};
  for (uintlen_t u = 0; u < cl_alpha_n; ++u)
    if (key[u])
      ++claims[key[u] - 1];
  for (uintlen_t p = 0; p < cl_alpha_n; ++p)
    if (claims[p] >= 2)
      ++v.clashes;
  for (uintlen_t r = 0; r < an.sccs.node_count(); ++r) {
    const uintlen_t begin = an.sccs.nodes_index[r];
    const uintlen_t end = (r + 1 < an.sccs.node_count())
                              ? an.sccs.nodes_index[r + 1]
                              : uintlen_t(an.sccs.edges.size());
    const uintlen_t size = end - begin;
    if (size > v.biggest)
      v.biggest = size;
    if (an.scc_has_cycle[r]) {
      ++v.loops;
      std::vector<uintlen_t> members(an.sccs.edges.begin() + long(begin),
                                     an.sccs.edges.begin() + long(end));
      std::sort(members.begin(), members.end());
      v.orbit_rows.push_back(std::move(members));
    }
  }
  std::sort(v.orbit_rows.begin(), v.orbit_rows.end());
  if (v.biggest == 0)
    v.biggest = 1; // the empty key still owns 26 singleton rows
}

inline std::string cl_decode(const cl_key_t &key) noexcept {
  std::string out;
  for (const char c : cl_cipher_text()) {
    if (c == ' ') {
      out += ' ';
      continue;
    }
    const uintlen_t id = uintlen_t(c - 'a');
    out += key[id] ? char('a' + int(key[id] - 1)) : '?';
  }
  return out;
}

struct cl_state_t {
  cl_key_t key{};
  uintlen_t focus{};
  bool overlay{};
  bool quit{};
  uintlen_t tick{};
  std::string msg{"bind the seats -- every letter rewires the key graph"};
};

inline void cl_apply_key(cl_state_t &st, char key) noexcept {
  if (st.quit)
    return;
  const std::vector<uintlen_t> &seats = cl_seats();
  const uintlen_t seat = seats[st.focus < seats.size() ? st.focus : 0];
  if (key == 'q') {
    st.quit = true;
    return;
  }
  if (key >= 'a' && key <= 'z' && key != 'q') {
    const uintlen_t plain = uintlen_t(key - 'a');
    if (st.key[seat] == plain + 1) {
      st.msg = "the seat already speaks that plain letter";
      return;
    }
    st.key[seat] = plain + 1;
    st.msg = "the seat rewires -- the key graph re-folds";
    return;
  }
  switch (key) {
  case '-':
    if (!st.key[seat]) {
      st.msg = "the seat is already silent";
      return;
    }
    st.key[seat] = 0;
    st.msg = "the binding falls off -- the orbit may dissolve";
    return;
  case ',':
    st.focus = (st.focus + (seats.empty() ? 0 : seats.size()) - 1) %
               uintlen_t(seats.size());
    st.msg = "the focus steps back a seat";
    return;
  case '.':
    st.focus = (st.focus + 1) % uintlen_t(seats.size());
    st.msg = "the focus steps on a seat";
    return;
  case 'I': {
    const uintlen_t plain = uintlen_t(cl_rot13(char('a' + int(seat))) - 'a');
    if (st.key[seat] == plain + 1) {
      st.msg = "the oracle repeats what the seat already says";
      return;
    }
    st.key[seat] = plain + 1;
    st.msg = "the oracle whispers the seat 's true letter";
    return;
  }
  case '/':
    st.overlay = !st.overlay;
    st.msg = st.overlay ? "the orbit panel lights up" : "the key list returns";
    return;
  case '0':
    st.key = cl_key_t{};
    st.focus = 0;
    st.overlay = false;
    st.msg = "the bench resets -- every seat falls silent";
    return;
  default:
    return; // unknown keys are ignored ( no state , no flash )
  }
}

inline std::string cl_digest(const cl_state_t &st,
                             const cl_view_t &v) noexcept {
  std::string out = "[D] b";
  out += std::to_string(unsigned(v.bound));
  out += " s";
  out += std::to_string(unsigned(st.focus));
  out += " L";
  out += std::to_string(unsigned(v.loops));
  out += " C";
  out += std::to_string(unsigned(v.clashes));
  out += " m";
  out += std::to_string(unsigned(v.biggest));
  out += " o";
  out += std::to_string(unsigned(st.overlay ? 1u : 0u));
  return out;
}

inline void cl_render(const cl_state_t &st, std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const char pulse[4] = {'|', '/', '-', '\\'};
  std::string title = "CIPHERLOOM -- every binding rewires the key graph ";
  title += pulse[st.tick % 4];
  cl_pad(std::string(80, ' ').replace((80 - title.size()) / 2, title.size(),
                                      title),
         out);
  cl_pad(" keys: a-z=bind plain  - =unbind  , .=focus  I=solve seat  "
         "/=orbits  0=reset  q=quit",
         out);
  cl_view_t v;
  cl_recompute(st.key, v);
  std::string hud = cl_std_str(mjz::bstr_ns::format_ns::format(
      mjz::bstr_ns::format_ns::fmt_litteral_ns::operator_fmt<
          version_t{},
          " seats {} bound {} orbits {} clashes {} biggest {} rows {}">(),
      unsigned(cl_seats().size()), unsigned(v.bound), unsigned(v.loops),
      unsigned(v.clashes), unsigned(v.biggest), unsigned(v.groups)));
  cl_pad(" " + hud, out);
  cl_pad(std::string(" >> ") + st.msg, out);
  cl_pad(" cipher: " + cl_cipher_text(), out);
  cl_pad(" plain?: " + cl_decode(st.key), out);
  // the seats : the focused one in brackets
  const std::vector<uintlen_t> &seats = cl_seats();
  for (uintlen_t half = 0; half < 2; ++half) {
    std::string line = half == 0 ? " seats: " : "        ";
    for (uintlen_t i = half * 11; i < seats.size() && i < (half + 1) * 11;
         ++i) {
      const char c = char('a' + int(seats[i]));
      const char p =
          st.key[seats[i]] ? char('a' + int(st.key[seats[i]] - 1)) : '?';
      if (i == st.focus) {
        line += '[';
        line += c;
        line += '>';
        line += p;
        line += ']';
      } else {
        line += ' ';
        line += c;
        line += '>';
        line += p;
        line += ' ';
      }
    }
    cl_pad(line, out);
  }
  if (st.overlay) {
    cl_pad(" the orbits ( the key graph 's closed loops ) :", out);
    if (v.orbit_rows.empty())
      cl_pad("  ( no closed loops -- the key is a pure chain forest )", out);
    for (uintlen_t r = 0; r < v.orbit_rows.size() && r < 8; ++r) {
      std::string line = "  orbit:";
      for (const uintlen_t m : v.orbit_rows[r]) {
        line += ' ';
        line += char('a' + int(m));
      }
      line += "  ( the ";
      line += std::to_string(unsigned(v.orbit_rows[r].size()));
      line += "-loop )";
      cl_pad(line, out);
    }
  } else {
    cl_pad(" the key so far ( cipher > plain ) :", out);
    uintlen_t shown = 0;
    for (uintlen_t u = 0; u < cl_alpha_n && shown < 11; ++u)
      if (st.key[u]) {
        std::string line = "  ";
        line += char('a' + int(u));
        line += '>';
        line += char('a' + int(st.key[u] - 1));
        cl_pad(line, out);
        ++shown;
      }
    if (v.bound > shown) {
      std::string line = "  ... plus ";
      line += std::to_string(unsigned(v.bound - shown));
      line += " more bindings ( the digest keeps the true count )";
      cl_pad(line, out);
    }
    if (v.bound == 0)
      cl_pad("  ( every seat is silent -- the cipher holds )", out);
  }
  while (out.size() < cl_frame_bytes - 4 * uintlen_t(81) - 7)
    cl_pad("", out);
  cl_pad(" " + cl_digest(st, v), out);
  cl_pad(" legend: [ ] the focused seat  c>p = the cipher c speaks plain p  "
         "? = silent",
         out);
  while (out.size() < cl_frame_bytes)
    cl_pad("", out);
  out.resize(cl_frame_bytes);
}

} // namespace cipherloom_detail

// the app face : the closure 's captures ARE the state .
inline tui_app_t make_cipherloom_app() noexcept {
  cipherloom_detail::cl_state_t st{};
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      cipherloom_detail::cl_apply_key(st, key);
    ++st.tick;
    cipherloom_detail::cl_render(st, io);
    if (st.quit) {
      const std::string bye_title =
          "CIPHERLOOM closed -- the cipher keeps its secret";
      const std::string bye_line = std::string(80, ' ').replace(
          (80 - bye_title.size()) / 2, bye_title.size(), bye_title);
      io.replace(uintlen_t(7), 80, bye_line);
      return false;
    }
    return true;
  };
  return app;
}

namespace cipherloom_detail {

inline bool cl_audit_frames(const std::string &frames, uintlen_t expect_count,
                            const char *&why) noexcept {
  why = "";
  if (frames.size() % cl_frame_bytes != 0) {
    why = "frame stream is not a whole number of 1951-byte frames";
    return false;
  }
  const uintlen_t count = uintlen_t(frames.size() / cl_frame_bytes);
  if (count != expect_count) {
    why = "frame count mismatch";
    return false;
  }
  for (uintlen_t frame = 0; frame < count; ++frame) {
    const std::string one =
        frames.substr(uintlen_t(frame) * cl_frame_bytes, cl_frame_bytes);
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

inline std::string cl_last_digest(const std::string &frames) noexcept {
  if (frames.size() < cl_frame_bytes)
    return "";
  const std::string last =
      frames.substr(frames.size() - cl_frame_bytes, cl_frame_bytes);
  const uintlen_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  const uintlen_t end = last.find('\n', hit);
  std::string out = last.substr(hit, end - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}

inline uint64_t cl_next(uint64_t &state) noexcept {
  constexpr uint64_t mul = 6364136223846793005ULL;
  constexpr uint64_t add = 1442695040888963407ULL;
  state = state * mul + add;
  uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  z = z ^ (z >> 31);
  return z;
}

// the independent model : the brute SCC oracle ( plain BFS reachability
// per node , classes by mutual reach , no Tarjan anywhere ) , its own
// collision count , and the same key semantics -- the fuzz oracle behind
// the app 's every rendered digest .
struct cl_model_t {
  cl_key_t map{};
  uintlen_t focus{};
  bool overlay{};
  bool quit{};

  struct answer_t {
    uintlen_t bound{};
    uintlen_t loops{};
    uintlen_t clashes{};
    uintlen_t biggest{};
  };

  static void compute(const cl_key_t &key, answer_t &a) noexcept {
    std::vector<std::vector<uintlen_t>> rows(cl_alpha_n);
    a.bound = 0;
    for (uintlen_t u = 0; u < cl_alpha_n; ++u)
      if (key[u]) {
        rows[u].push_back(key[u] - 1);
        ++a.bound;
      }
    // reach[s][t] : a walk of length >= 0 from s to t ( plain BFS )
    std::vector<std::vector<char>> reach(cl_alpha_n,
                                         std::vector<char>(cl_alpha_n, 0));
    for (uintlen_t s = 0; s < cl_alpha_n; ++s) {
      reach[s][s] = 1;
      std::vector<uintlen_t> stack{s};
      while (!stack.empty()) {
        const uintlen_t u = stack.back();
        stack.pop_back();
        for (const uintlen_t w : rows[u])
          if (!reach[s][w]) {
            reach[s][w] = 1;
            stack.push_back(w);
          }
      }
    }
    // classes by mutual reach ; loops by an internal arc
    std::vector<uintlen_t> rep(cl_alpha_n, uintlen_t(-1));
    std::vector<uintlen_t> class_size;
    std::vector<char> has_cycle;
    a.loops = 0;
    a.biggest = 0;
    for (uintlen_t u = 0; u < cl_alpha_n; ++u) {
      if (rep[u] != uintlen_t(-1))
        continue;
      const uintlen_t id = uintlen_t(class_size.size());
      uintlen_t size = 0;
      for (uintlen_t v2 = 0; v2 < cl_alpha_n; ++v2)
        if (reach[u][v2] && reach[v2][u]) {
          rep[v2] = id;
          ++size;
        }
      class_size.push_back(size);
      if (size > a.biggest)
        a.biggest = size;
      has_cycle.push_back(0);
      for (uintlen_t x = 0; x < cl_alpha_n && !has_cycle[id]; ++x)
        for (const uintlen_t y : rows[x])
          if (rep[x] == id && rep[y] == id) {
            has_cycle[id] = 1;
            break;
          }
      if (has_cycle[id])
        ++a.loops;
    }
    a.clashes = 0;
    uintlen_t claims[cl_alpha_n] = {};
    for (uintlen_t u = 0; u < cl_alpha_n; ++u)
      if (key[u])
        ++claims[key[u] - 1];
    for (uintlen_t p = 0; p < cl_alpha_n; ++p)
      if (claims[p] >= 2)
        ++a.clashes;
    if (a.biggest == 0)
      a.biggest = 1;
  }

  void key(char k, answer_t &a) noexcept {
    if (quit)
      return;
    const std::vector<uintlen_t> &seats = cl_seats();
    const uintlen_t seat = seats[focus < seats.size() ? focus : 0];
    if (k == 'q') {
      quit = true;
      return;
    }
    if (k >= 'a' && k <= 'z' && k != 'q') {
      const uintlen_t plain = uintlen_t(k - 'a');
      if (map[seat] == plain + 1)
        return;
      map[seat] = plain + 1;
      compute(map, a);
      return;
    }
    if (k == '-') {
      if (!map[seat])
        return;
      map[seat] = 0;
      compute(map, a);
      return;
    }
    if (k == ',') {
      focus = (focus + seats.size() - 1) % uintlen_t(seats.size());
      return;
    }
    if (k == '.') {
      focus = (focus + 1) % uintlen_t(seats.size());
      return;
    }
    if (k == 'I') {
      const uintlen_t plain = uintlen_t(cl_rot13(char('a' + int(seat))) - 'a');
      if (map[seat] == plain + 1)
        return;
      map[seat] = plain + 1;
      compute(map, a);
      return;
    }
    if (k == '/') {
      overlay = !overlay;
      return;
    }
    if (k == '0') {
      map = cl_key_t{};
      focus = 0;
      overlay = false;
      compute(map, a);
      return;
    }
  }

  std::string digest(const answer_t &a) const noexcept {
    std::string out = "[D] b";
    out += std::to_string(unsigned(a.bound));
    out += " s";
    out += std::to_string(unsigned(focus));
    out += " L";
    out += std::to_string(unsigned(a.loops));
    out += " C";
    out += std::to_string(unsigned(a.clashes));
    out += " m";
    out += std::to_string(unsigned(a.biggest));
    out += " o";
    out += std::to_string(unsigned(overlay ? 1u : 0u));
    return out;
  }
};

} // namespace cipherloom_detail

// >= 1000 deterministic seeded checks : arm A random functional + general
// digraphs through the lib SCC canon analysis vs the brute BFS
// mutual-reach oracle ( the partition , the cycle bits , the
// condensation arcs ) ; arm B the degenerate key shapes ; arm C random
// key scripts through the real app vs the independent model + the frame
// audit .
inline int run_cipherloom_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  using namespace cipherloom_detail;
  uint64_t state = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks = 0;
  uintlen_t fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 1000;
  // arm A : the lib canon SCC vs the brute mutual-reach oracle
  for (uintlen_t round = 0; round < rounds; ++round) {
    const uintlen_t n = 4 + uintlen_t(cl_next(state) % 9u);
    const bool functional = (cl_next(state) & 1u) != 0;
    std::vector<std::vector<uintlen_t>> rows(n);
    for (uintlen_t u = 0; u < n; ++u) {
      if (functional) {
        if ((cl_next(state) & 1u) != 0)
          rows[u].push_back(uintlen_t(cl_next(state) % n));
      } else {
        const uintlen_t deg = uintlen_t(cl_next(state) % 4u);
        for (uintlen_t d = 0; d < deg; ++d)
          rows[u].push_back(uintlen_t(cl_next(state) % n));
      }
    }
    const auto forest = make_basic_forest<version_t{}>(rows);
    const auto an =
        calculate_strongly_connected_components_canon_analysis<version_t{}>(
            forest);
    // the brute classes : mutual reach over plain BFS
    std::vector<std::vector<char>> reach(n, std::vector<char>(n, 0));
    for (uintlen_t s = 0; s < n; ++s) {
      reach[s][s] = 1;
      std::vector<uintlen_t> stack{s};
      while (!stack.empty()) {
        const uintlen_t u = stack.back();
        stack.pop_back();
        for (const uintlen_t w : rows[u])
          if (!reach[s][w]) {
            reach[s][w] = 1;
            stack.push_back(w);
          }
      }
    }
    std::set<std::vector<uintlen_t>> brute_classes;
    std::vector<uintlen_t> rep(n, uintlen_t(-1));
    for (uintlen_t u = 0; u < n; ++u) {
      if (rep[u] != uintlen_t(-1))
        continue;
      std::vector<uintlen_t> members;
      for (uintlen_t v2 = 0; v2 < n; ++v2)
        if (reach[u][v2] && reach[v2][u]) {
          rep[v2] = u;
          members.push_back(v2);
        }
      brute_classes.insert(members);
    }
    // the lib partition as a set of sorted member rows
    std::set<std::vector<uintlen_t>> lib_classes;
    for (uintlen_t r = 0; r < an.sccs.node_count(); ++r) {
      const uintlen_t begin = an.sccs.nodes_index[r];
      const uintlen_t end = (r + 1 < an.sccs.node_count())
                                ? an.sccs.nodes_index[r + 1]
                                : uintlen_t(an.sccs.edges.size());
      std::vector<uintlen_t> members(an.sccs.edges.begin() + long(begin),
                                     an.sccs.edges.begin() + long(end));
      std::sort(members.begin(), members.end());
      lib_classes.insert(members);
    }
    ++checks;
    if (lib_classes != brute_classes)
      ++fails;
    // the cycle bits vs the brute internal-arc rule
    ++checks;
    {
      bool ok = true;
      for (uintlen_t r = 0; r < an.sccs.node_count() && ok; ++r) {
        const uintlen_t begin = an.sccs.nodes_index[r];
        const uintlen_t end = (r + 1 < an.sccs.node_count())
                                  ? an.sccs.nodes_index[r + 1]
                                  : uintlen_t(an.sccs.edges.size());
        bool internal = false;
        for (uintlen_t k = begin; k < end && !internal; ++k) {
          const uintlen_t x = an.sccs.edges[k];
          for (const uintlen_t y : rows[x])
            if (rep[y] == rep[x])
              internal = true;
        }
        ok = internal == bool(an.scc_has_cycle[r]);
      }
      if (!ok)
        ++fails;
    }
    // the condensation arcs vs the brute crossing-arc set ( canon : sorted
    // unique , self-loop-free , strictly increasing rows ) -- the lib
    // rows speak ROW IDS , the brute speaks MEMBER IDS , so the lib arcs
    // ride the row->rep translation first
    ++checks;
    {
      std::set<std::pair<uintlen_t, uintlen_t>> brute_arcs;
      for (uintlen_t u = 0; u < n; ++u)
        for (const uintlen_t w : rows[u])
          if (rep[u] != rep[w])
            brute_arcs.insert({rep[u], rep[w]});
      std::vector<uintlen_t> row_rep(an.sccs.node_count(), uintlen_t(-1));
      for (uintlen_t r = 0; r < an.sccs.node_count(); ++r) {
        const uintlen_t begin = an.sccs.nodes_index[r];
        const uintlen_t end = (r + 1 < an.sccs.node_count())
                                  ? an.sccs.nodes_index[r + 1]
                                  : uintlen_t(an.sccs.edges.size());
        uintlen_t best = uintlen_t(-1);
        for (uintlen_t k = begin; k < end; ++k)
          if (best == uintlen_t(-1) || an.sccs.edges[k] < best)
            best = an.sccs.edges[k];
        row_rep[r] = best;
      }
      std::set<std::pair<uintlen_t, uintlen_t>> lib_arcs;
      bool canon_ok = true;
      for (uintlen_t r = 0; r < an.dag_of_sccs.node_count(); ++r) {
        const uintlen_t begin = an.dag_of_sccs.nodes_index[r];
        const uintlen_t end = (r + 1 < an.dag_of_sccs.node_count())
                                  ? an.dag_of_sccs.nodes_index[r + 1]
                                  : uintlen_t(an.dag_of_sccs.edges.size());
        for (uintlen_t k = begin; k < end; ++k) {
          lib_arcs.insert({row_rep[r], row_rep[an.dag_of_sccs.edges[k]]});
          if (an.dag_of_sccs.edges[k] == r)
            canon_ok = false;
          if (k + 1 < end &&
              an.dag_of_sccs.edges[k] >= an.dag_of_sccs.edges[k + 1])
            canon_ok = false;
        }
      }
      if (lib_arcs != brute_arcs || !canon_ok)
        ++fails;
    }
  }
  // arm B : the degenerate key shapes
  for (uintlen_t round = 0; round < rounds; ++round) {
    const uintlen_t kind = uintlen_t(cl_next(state) % 4u);
    std::vector<std::vector<uintlen_t>> rows;
    uintlen_t want_rows{};
    uintlen_t want_cycles{};
    uintlen_t want_biggest{};
    if (kind == 0) { // the empty graph
      want_rows = 0;
      want_cycles = 0;
      want_biggest = 0;
    } else if (kind == 1) { // the identity permutation : 26 one-loops
      rows.assign(cl_alpha_n, {});
      for (uintlen_t u = 0; u < cl_alpha_n; ++u)
        rows[u].push_back(u);
      want_rows = cl_alpha_n;
      want_cycles = cl_alpha_n;
      want_biggest = 1;
    } else if (kind == 2) { // the one big orbit : the 26-letter cycle
      rows.assign(cl_alpha_n, {});
      for (uintlen_t u = 0; u < cl_alpha_n; ++u)
        rows[u].push_back((u + 1) % cl_alpha_n);
      want_rows = 1;
      want_cycles = 1;
      want_biggest = cl_alpha_n;
    } else { // three 3-cycles + chains
      rows.assign(cl_alpha_n, {});
      for (uintlen_t base = 0; base < 24; base += 8) {
        rows[base + 0].push_back(base + 1);
        rows[base + 1].push_back(base + 2);
        rows[base + 2].push_back(base + 0);
      }
      for (uintlen_t base = 0; base < 24; base += 8)
        rows[base + 3].push_back(base + 0); // a tail into each orbit
      want_rows = cl_alpha_n - 6; // the 9 orbit members fold to 3 rows
      want_cycles = 3;
      want_biggest = 3;
    }
    const auto forest = make_basic_forest<version_t{}>(rows);
    const auto an =
        calculate_strongly_connected_components_canon_analysis<version_t{}>(
            forest);
    ++checks;
    if (an.sccs.node_count() != want_rows)
      ++fails;
    ++checks;
    {
      uintlen_t cycles = 0;
      for (uintlen_t r = 0; r < an.sccs.node_count(); ++r)
        cycles += an.scc_has_cycle[r] ? 1u : 0u;
      if (cycles != want_cycles)
        ++fails;
    }
    ++checks;
    {
      uintlen_t biggest = 0;
      for (uintlen_t r = 0; r < an.sccs.node_count(); ++r) {
        const uintlen_t begin = an.sccs.nodes_index[r];
        const uintlen_t end = (r + 1 < an.sccs.node_count())
                                  ? an.sccs.nodes_index[r + 1]
                                  : uintlen_t(an.sccs.edges.size());
        if (end - begin > biggest)
          biggest = end - begin;
      }
      if (biggest != want_biggest)
        ++fails;
    }
  }
  // arm C : random key scripts through the real app vs the model
  const std::string key_bag = "abnziI-,./0ex";
  for (uintlen_t round = 0; round < rounds; ++round) {
    cl_model_t model;
    cl_model_t::answer_t a;
    model.compute(model.map, a);
    std::string script;
    const uintlen_t len = 6 + uintlen_t(cl_next(state) % 25u);
    for (uintlen_t idx = 0; idx < len; ++idx)
      script += key_bag[uintlen_t(cl_next(state) % key_bag.size())];
    tui_app_t app = make_cipherloom_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 3, frames);
    for (char k : script)
      model.key(k, a);
    ++checks;
    if (cl_last_digest(frames) != model.digest(a))
      ++fails;
    const char *why = "";
    ++checks;
    if (!cl_audit_frames(frames, uintlen_t(script.size() + 3), why))
      ++fails;
  }
  std::printf("cipherloom self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(fails);
}

// 20+ hand-pinned deterministic facts : the lib SCC contracts , the key
// graph 's orbits , and the input-driven digests .
inline bool run_cipherloom_facts() noexcept {
  using namespace cipherloom_detail;
  int total = 0;
  int failed = 0;
  auto fact = [&](bool ok, const char *desc) {
    ++total;
    failed += !ok;
    std::printf("cipherloom: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  };
  {
    // the bench text pinned : the cipher IS the ROT13 of the plaintext
    std::string rot;
    for (const char c : cl_plain_text())
      rot += cl_rot13(c);
    bool ok = rot == cl_cipher_text() &&
              cl_cipher_text() == "gur fybj oebja sbk whzcf bire gur ynml qbt";
    ok = ok && cl_seats().size() == 22 && cl_frame_bytes == uintlen_t(1951);
    fact(ok,
         "the cipher text is the ROT13 of the pangram , 22 seats , a frame is "
         "1951 bytes");
  }
  {
    // the lib SCC canon pinned on the hand fixture : the 2-cycle + the
    // self-loop + two chains
    std::vector<std::vector<uintlen_t>> rows{{1}, {0}, {0}, {3}, {5}, {}};
    const auto forest = make_basic_forest<version_t{}>(rows);
    const auto an =
        calculate_strongly_connected_components_canon_analysis<version_t{}>(
            forest);
    uintlen_t cycles = 0;
    uintlen_t biggest = 0;
    uintlen_t dag_arcs = 0;
    for (uintlen_t r = 0; r < an.sccs.node_count(); ++r) {
      const uintlen_t begin = an.sccs.nodes_index[r];
      const uintlen_t end = (r + 1 < an.sccs.node_count())
                                ? an.sccs.nodes_index[r + 1]
                                : uintlen_t(an.sccs.edges.size());
      if (end - begin > biggest)
        biggest = end - begin;
      if (an.scc_has_cycle[r])
        ++cycles;
    }
    for (uintlen_t r = 0; r < an.dag_of_sccs.node_count(); ++r) {
      const uintlen_t begin = an.dag_of_sccs.nodes_index[r];
      const uintlen_t end = (r + 1 < an.dag_of_sccs.node_count())
                                ? an.dag_of_sccs.nodes_index[r + 1]
                                : uintlen_t(an.dag_of_sccs.edges.size());
      dag_arcs += end - begin;
    }
    fact(an.sccs.node_count() == 5 && cycles == 2 && biggest == 2 &&
             dag_arcs == 2,
         "the hand fixture : 5 rows , 2 cycle bits ( the pair + the "
         "self-loop ) , 2 crossing arcs");
    const auto bare =
        make_basic_forest<version_t{}>(std::vector<std::vector<uintlen_t>>{});
    const auto an0 =
        calculate_strongly_connected_components_canon_analysis<version_t{}>(
            bare);
    fact(an0.sccs.node_count() == 0 && an0.dag_of_sccs.node_count() == 0,
         "the empty graph owns no row and no condensation node");
  }
  {
    // the degenerate permutations
    std::vector<std::vector<uintlen_t>> id_rows(cl_alpha_n);
    for (uintlen_t u = 0; u < cl_alpha_n; ++u)
      id_rows[u].push_back(u);
    const auto id_forest = make_basic_forest<version_t{}>(id_rows);
    const auto id_an =
        calculate_strongly_connected_components_canon_analysis<version_t{}>(
            id_forest);
    uintlen_t id_cycles = 0;
    for (uintlen_t r = 0; r < id_an.sccs.node_count(); ++r)
      id_cycles += id_an.scc_has_cycle[r] ? 1u : 0u;
    fact(id_an.sccs.node_count() == 26 && id_cycles == 26,
         "the identity key : 26 one-letter orbits ( every self-loop is a "
         "cycle bit )");
    std::vector<std::vector<uintlen_t>> cyc_rows(cl_alpha_n);
    for (uintlen_t u = 0; u < cl_alpha_n; ++u)
      cyc_rows[u].push_back((u + 1) % cl_alpha_n);
    const auto cyc_forest = make_basic_forest<version_t{}>(cyc_rows);
    const auto cyc_an =
        calculate_strongly_connected_components_canon_analysis<version_t{}>(
            cyc_forest);
    fact(cyc_an.sccs.node_count() == 1 && cyc_an.sccs.edges.size() == 26 &&
             cyc_an.scc_has_cycle[0] && cyc_an.dag_of_sccs.edge_count() == 0,
         "the 26-letter rotation : one orbit of every letter , a bare "
         "condensation");
  }
  {
    // the opening board
    tui_app_t app = make_cipherloom_app();
    std::string frames;
    tui_host_t::run_scripted(app, "", 1, frames);
    fact(cl_last_digest(frames) == "[D] b0 s0 L0 C0 m1 o0",
         "the opening board : every seat silent , the cipher holds");
    const std::string last =
        frames.substr(frames.size() - cl_frame_bytes, cl_frame_bytes);
    std::string want = " plain?: ";
    for (const char c : cl_cipher_text())
      want += (c == ' ') ? ' ' : '?';
    fact(last.find(want) != std::string::npos,
         "the opening decode line is all question marks ( 42 glyphs )");
  }
  {
    // one typed binding : seat 'a' speaks plain 'n'
    tui_app_t app = make_cipherloom_app();
    std::string frames;
    tui_host_t::run_scripted(app, "n", 0, frames);
    fact(cl_last_digest(frames) == "[D] b1 s0 L0 C0 m1 o0",
         "typing 'n' binds the 'a' seat : one binding , still a chain "
         "forest");
    const std::string last =
        frames.substr(frames.size() - cl_frame_bytes, cl_frame_bytes);
    std::string want = " plain?: ";
    for (const char c : cl_cipher_text())
      want += c == ' ' ? ' ' : (c == 'a' ? 'n' : '?');
    fact(last.find(want) != std::string::npos,
         "the decode line shows the one bound letter in place");
  }
  {
    // the reciprocal pair : the first 2-loop orbit lights up
    tui_app_t app = make_cipherloom_app();
    std::string frames;
    tui_host_t::run_scripted(app, "n............a/", 0, frames);
    fact(cl_last_digest(frames) == "[D] b2 s12 L1 C0 m2 o1",
         "binding 'a'->n and 'n'->a closes the first 2-loop orbit");
    const std::string last =
        frames.substr(frames.size() - cl_frame_bytes, cl_frame_bytes);
    fact(last.find("orbit: a n") != std::string::npos,
         "the orbit panel spells the reciprocal pair 'a n'");
  }
  {
    // the self-binding : a one-letter orbit
    tui_app_t app = make_cipherloom_app();
    std::string frames;
    tui_host_t::run_scripted(app, "a", 0, frames);
    fact(cl_last_digest(frames) == "[D] b1 s0 L1 C0 m1 o0",
         "binding 'a' to itself burns a one-letter orbit in ( L1 m1 )");
  }
  {
    // the collision : two seats claim one plain letter
    tui_app_t app = make_cipherloom_app();
    std::string frames;
    tui_host_t::run_scripted(app, "n.n", 0, frames);
    fact(cl_last_digest(frames) == "[D] b2 s1 L0 C1 m1 o0",
         "seats 'a' and 'b' both claiming plain 'n' is a live clash ( C1 )");
  }
  {
    // the refused rebind and the erase
    tui_app_t app = make_cipherloom_app();
    std::string frames;
    tui_host_t::run_scripted(app, "nn", 0, frames);
    fact(cl_last_digest(frames) == "[D] b1 s0 L0 C0 m1 o0",
         "retyping the same plain letter changes nothing");
    tui_host_t::run_scripted(app, "-", 0, frames);
    fact(cl_last_digest(frames) == "[D] b0 s0 L0 C0 m1 o0",
         "'-' silences the seat and the orbit dissolves");
    tui_host_t::run_scripted(app, "-", 0, frames);
    fact(cl_last_digest(frames) == "[D] b0 s0 L0 C0 m1 o0",
         "'-' on a silent seat changes nothing");
  }
  {
    // the oracle key : 'I' solves one seat the true way
    tui_app_t app = make_cipherloom_app();
    std::string frames;
    tui_host_t::run_scripted(app, "I", 0, frames);
    fact(cl_last_digest(frames) == "[D] b1 s0 L0 C0 m1 o0",
         "'I' whispers seat 'a' 's true letter ( n , the same binding )");
  }
  {
    // the full solve : the whole key folds into 9 reciprocal orbits and
    // the plain text falls out
    tui_app_t app = make_cipherloom_app();
    std::string frames;
    std::string solve_script = "I";
    for (uintlen_t i = 1; i < cl_seats().size(); ++i)
      solve_script += ".I";
    tui_host_t::run_scripted(app, solve_script, 0, frames);
    fact(cl_last_digest(frames) == "[D] b22 s21 L9 C0 m2 o0",
         "solving all 22 seats : nine 2-loop orbits ( the ROT13 pairs )");
    const std::string last =
        frames.substr(frames.size() - cl_frame_bytes, cl_frame_bytes);
    fact(last.find(std::string(" plain?: ") + cl_plain_text()) !=
             std::string::npos,
         "the fully-solved key decodes the cipher to the plain sentence");
  }
  {
    // the overlay , the focus walk , the unknown keys
    tui_app_t app = make_cipherloom_app();
    std::string frames;
    tui_host_t::run_scripted(app, "/", 0, frames);
    fact(cl_last_digest(frames) == "[D] b0 s0 L0 C0 m1 o1",
         "'/' lights the orbit panel ( digest o1 )");
    tui_host_t::run_scripted(app, ",", 0, frames);
    fact(cl_last_digest(frames) == "[D] b0 s21 L0 C0 m1 o1",
         "',' wraps the focus to the last seat");
    tui_host_t::run_scripted(app, ".", 0, frames);
    fact(cl_last_digest(frames) == "[D] b0 s0 L0 C0 m1 o1",
         "'.' wraps the focus home");
    tui_host_t::run_scripted(app, "123", 0, frames);
    fact(cl_last_digest(frames) == "[D] b0 s0 L0 C0 m1 o1",
         "unknown keys are ignored ( no state , no flash )");
  }
  {
    // the independent model over a fixed batch of scripts
    bool ok = true;
    const char *bag_scripts[] = {"",    "n",  "n.a", "I.I",  "n.n-",
                                 "n.n", "I/", "a",   "I.I.I"};
    for (const char *s : bag_scripts) {
      cl_model_t model;
      cl_model_t::answer_t a;
      model.compute(model.map, a);
      tui_app_t app = make_cipherloom_app();
      std::string frames;
      tui_host_t::run_scripted(app, s, 1, frames);
      for (char k : std::string(s))
        model.key(k, a);
      ok = ok && cl_last_digest(frames) == model.digest(a);
    }
    fact(ok, "the independent brute-oracle model reproduces 9 fixed scripts");
  }
  {
    // determinism : the same script twice renders byte-identical frames
    tui_app_t app_a = make_cipherloom_app();
    tui_app_t app_b = make_cipherloom_app();
    std::string frames_a, frames_b;
    tui_host_t::run_scripted(app_a, "n.a,.-]/0", 4, frames_a);
    tui_host_t::run_scripted(app_b, "n.a,.-]/0", 4, frames_b);
    fact(frames_a == frames_b,
         "the same script twice renders byte-identical frame streams");
    const char *why = "";
    fact(cl_audit_frames(frames_a, 13, why),
         "the 13-frame stream audits clean (24x80 , CSI-clean , prefix)");
  }
  {
    // three DIFFERENT scripts render DIFFERENT frames
    tui_app_t app_a = make_cipherloom_app();
    tui_app_t app_b = make_cipherloom_app();
    tui_app_t app_c = make_cipherloom_app();
    std::string fa, fb, fc;
    tui_host_t::run_scripted(app_a, ",", 2, fa);
    tui_host_t::run_scripted(app_b, ".", 2, fb);
    tui_host_t::run_scripted(app_c, "I", 2, fc);
    fact(fa != fb && fb != fc && fa != fc,
         "scripts , vs . vs I render three different frame streams");
    tui_app_t app_d = make_cipherloom_app();
    tui_app_t app_e = make_cipherloom_app();
    std::string fd, fe;
    tui_host_t::run_scripted(app_d, "n", 2, fd);
    tui_host_t::run_scripted(app_e, "a", 2, fe);
    fact(fd != fe, "script n vs script a differ ( chain vs self-loop )");
  }
  {
    // the idle frames : empty input still renders a settled frame
    tui_app_t app = make_cipherloom_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app, "", 5, frames);
    fact(steps == 5 && frames.size() == 5 * cl_frame_bytes,
         "an empty script with settle 5 renders 5 idle frames");
    const std::string first = frames.substr(0, cl_frame_bytes);
    fact(first != frames.substr(3 * cl_frame_bytes),
         "idle frames animate (the pulse char turns) but the digest holds");
    fact(cl_last_digest(frames) == "[D] b0 s0 L0 C0 m1 o0",
         "5 idle ticks leave the state untouched");
  }
  {
    // the reset key restores the opening digest
    tui_app_t app = make_cipherloom_app();
    std::string frames;
    tui_host_t::run_scripted(app, "n.a,i/,,", 0, frames);
    std::string frames2;
    tui_host_t::run_scripted(app, "0", 0, frames2);
    fact(cl_last_digest(frames2) == "[D] b0 s0 L0 C0 m1 o0",
         "'0' after eight actions restores the opening digest");
  }
  {
    // the end-to-end piped face : the capture ends in the goodbye frame
    tui_host_t host_a;
    tui_app_t app = make_cipherloom_app();
    std::string capture;
    host_a.run_piped(app, "nq", 2, capture);
    tui_host_t host_b;
    tui_app_t app2 = make_cipherloom_app();
    std::string capture2;
    host_b.run_piped(app2, ",q", 2, capture2);
    const bool whole =
        capture.size() >= cl_frame_bytes && capture2.size() >= cl_frame_bytes;
    fact(whole,
         "run_piped captures whole frames end-to-end (both queues live)");
    const std::string tail1 =
        whole ? capture.substr(capture.size() - cl_frame_bytes) : std::string();
    const std::string tail2 =
        whole ? capture2.substr(capture2.size() - cl_frame_bytes)
              : std::string();
    fact(whole && tail1.compare(0, 7, "\x1b[2J\x1b[H") == 0 &&
             tail1.find("CIPHERLOOM closed") != std::string::npos,
         "the piped capture ends in the whole CIPHERLOOM goodbye frame");
    fact(whole && tail1.compare(0, 87, tail2, 0, 87) == 0,
         "both piped scripts end on the same goodbye title line");
  }
  {
    tui_app_t app = make_cipherloom_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app, "Iq", 0, frames);
    fact(steps == 1,
         "'q' quits on the first step (the goodbye frame is the last)");
  }
  std::printf("cipherloom: %d facts, %d failed\n", total, failed);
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
run_test_graph_users_tui_inter_agent_f_usage_cipherloom(int argc, char **argv) {
  (void)argc;
  (void)argv;
  // ( 0 , 0 ) = the entry 's own defaults ( the rounds count + the golden seed
  // ) .
  return run_cipherloom_selffuzz(0, 0);
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_f_cipherloom_FILE_
