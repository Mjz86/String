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
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_f_wordloom_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_f_wordloom_FILE_
#include "../../../../../byte_str/formatting/format.hpp"
#include "../../../../toposort_acyclic.hpp"
#include "../../../tui_host.hpp"

// TEXT-WORKBENCH project 3 -- WORDLOOM ( agent_f , the toposort family
// face ) : a live sentence-assembly constraint desk . the graph IS made
// of strings : the nodes are the eight WORDS of a scrambled pangram bag ,
// the arcs are TYPED precedence constraints ( word a must step before
// word b ) , and every keystroke re-runs the lib 's layered Kahn kernel
// over the whole word graph -- calculate_acyclic_graph_topological_sort
// _components answers the drain order ( the sentence the desk "says" )
// with uintlen_t ( -1 ) padding for EXACTLY the cycle members and their
// downstream ( the honest -1 tail the catalog pins ) , and the waves face
// partitions the same drain into parallel tiers . a cycle anywhere on
// the sentence 's head and the whole line falls off the desk -- live .
// the app state rides the std::function 's captures ( cause : the keys ;
// effect : the frame ) .
namespace mjz::graph_ns::test_ns {
namespace wordloom_detail {

using namespace mjz;
using namespace mjz::graph_ns;

inline constexpr uintlen_t wl_word_n = 8;
inline constexpr uintlen_t wl_frame_bytes = uintlen_t(7 + 24 * 81);
using wl_adj_t = std::array<std::array<bool, wl_word_n>, wl_word_n>;

inline const std::vector<std::string> &wl_words() noexcept {
  static const std::vector<std::string> words{"the",   "quick", "brown", "fox",
                                              "jumps", "over",  "lazy",  "dog"};
  return words;
}

template <class StrT> inline std::string wl_std_str(const StrT &s) noexcept {
  return std::string(s.data(), s.data() + s.length());
}

inline void wl_pad(const std::string &line, std::string &out) noexcept {
  const std::string fixed = line.substr(0, 80);
  out += fixed;
  if (fixed.size() < 80)
    out.append(80 - fixed.size(), ' ');
  out += '\n';
}

// the live recompute : a fresh CSR + a fresh lib Kahn pass over the word
// graph + a fresh waves partition . pure function of the state .
struct wl_view_t {
  std::vector<uintlen_t> order{}; // the Kahn drain ( -1 padded tail )
  uintlen_t waves{};              // the wave count the kernel answers
  uintlen_t ordered{};            // the drained prefix length
  uintlen_t edges{};
  bool blocked{};
  std::vector<uintlen_t> wave_begin{}; // the waves face rows
  std::vector<uintlen_t> wave_members{};
};

inline void wl_recompute(const wl_adj_t &adj, wl_view_t &v) noexcept {
  std::vector<std::vector<uintlen_t>> rows(wl_word_n);
  v.edges = 0;
  for (uintlen_t u = 0; u < wl_word_n; ++u)
    for (uintlen_t w = 0; w < wl_word_n; ++w)
      if (adj[u][w]) {
        rows[u].push_back(w); // ascending : the CSR order the kernel sees
        ++v.edges;
      }
  const auto forest = make_basic_forest<version_t{}>(rows);
  auto [order, wave_count] =
      calculate_acyclic_graph_topological_sort_components<version_t{}>(forest);
  v.order = std::move(order);
  v.waves = wave_count;
  v.ordered = 0;
  for (uintlen_t i = 0; i < v.order.size(); ++i)
    if (v.order[i] != uintlen_t(-1))
      ++v.ordered;
  v.blocked = v.ordered != wl_word_n;
  const auto wave_forest =
      calculate_acyclic_graph_topological_sort_waves<version_t{}>(forest);
  v.wave_begin = wave_forest.nodes_index;
  v.wave_members = wave_forest.edges;
}

inline uintlen_t wl_wave_end(const wl_view_t &v, uintlen_t w) noexcept {
  return w + 1 < v.wave_begin.size() ? v.wave_begin[w + 1]
                                     : uintlen_t(v.wave_members.size());
}

struct wl_state_t {
  wl_adj_t adj{};
  uintlen_t from_cur{};
  uintlen_t to_cur{};
  bool overlay{};
  bool quit{};
  uintlen_t tick{};
  std::string msg{"type precedence -- the desk re-sorts per keystroke"};
};

inline void wl_apply_key(wl_state_t &st, char key) noexcept {
  if (st.quit)
    return;
  if (key == 'q') {
    st.quit = true;
    return;
  }
  switch (key) {
  case ',':
    st.from_cur = (st.from_cur + wl_word_n - 1) % wl_word_n;
    st.msg = "the from-cursor steps back a word";
    return;
  case '.':
    st.from_cur = (st.from_cur + 1) % wl_word_n;
    st.msg = "the from-cursor steps on a word";
    return;
  case '[':
    st.to_cur = (st.to_cur + wl_word_n - 1) % wl_word_n;
    st.msg = "the to-cursor steps back a word";
    return;
  case ']':
    st.to_cur = (st.to_cur + 1) % wl_word_n;
    st.msg = "the to-cursor steps on a word";
    return;
  case 'i':
    if (st.from_cur == st.to_cur) {
      st.msg = "a word cannot step ahead of itself";
      return;
    }
    if (st.adj[st.from_cur][st.to_cur]) {
      st.msg = "that constraint already rides the desk";
      return;
    }
    st.adj[st.from_cur][st.to_cur] = true;
    st.msg = "the constraint lands -- the whole desk re-sorts";
    return;
  case 'x':
    if (st.adj[st.from_cur][st.to_cur]) {
      st.adj[st.from_cur][st.to_cur] = false;
      st.msg = "the constraint falls off the desk";
      return;
    }
    st.msg = "no such constraint to erase";
    return;
  case '/':
    st.overlay = !st.overlay;
    st.msg =
        st.overlay ? "the wave tiers light up" : "the constraint list returns";
    return;
  case '0':
    st.adj = wl_adj_t{};
    st.from_cur = 0;
    st.to_cur = 0;
    st.overlay = false;
    st.msg = "the desk resets -- the bag is unordered";
    return;
  default:
    return; // unknown keys are ignored ( no state , no flash )
  }
}

inline std::string wl_digest(const wl_state_t &st,
                             const wl_view_t &v) noexcept {
  std::string out = "[D] e";
  out += std::to_string(unsigned(v.edges));
  out += " k";
  out += std::to_string(unsigned(v.ordered));
  out += " w";
  out += std::to_string(unsigned(v.waves));
  out += " a";
  out += std::to_string(unsigned(st.from_cur));
  out += " b";
  out += std::to_string(unsigned(st.to_cur));
  out += " c";
  out += std::to_string(unsigned(v.blocked ? 1u : 0u));
  out += " o";
  out += std::to_string(unsigned(st.overlay ? 1u : 0u));
  return out;
}

inline void wl_render(const wl_state_t &st, std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const char pulse[4] = {'|', '/', '-', '\\'};
  std::string title = "WORDLOOM -- typed precedence re-sorts the sentence ";
  title += pulse[st.tick % 4];
  wl_pad(std::string(80, ' ').replace((80 - title.size()) / 2, title.size(),
                                      title),
         out);
  wl_pad(" keys: , .=from cursor  [ ]=to cursor  i=impose  x=erase  /=waves  "
         "0=reset  q=quit",
         out);
  wl_view_t v;
  wl_recompute(st.adj, v);
  std::string hud = wl_std_str(mjz::bstr_ns::format_ns::format(
      mjz::bstr_ns::format_ns::fmt_litteral_ns::operator_fmt<
          version_t{},
          " edges {} ordered {} waves {} blocked {} from {} to {}">(),
      unsigned(v.edges), unsigned(v.ordered), unsigned(v.waves),
      unsigned(wl_word_n - v.ordered), unsigned(st.from_cur),
      unsigned(st.to_cur)));
  wl_pad(" " + hud, out);
  wl_pad(std::string(" >> ") + st.msg, out);
  // the two cursor seats over the word bag
  const std::vector<std::string> &words = wl_words();
  for (uintlen_t which = 0; which < 2; ++which) {
    const uintlen_t seat = which == 0 ? st.from_cur : st.to_cur;
    std::string line = which == 0 ? " from: " : " to:   ";
    for (uintlen_t w = 0; w < wl_word_n; ++w) {
      if (w == seat && which == 0)
        line += '(';
      if (w == seat && which == 1)
        line += '[';
      line += words[w];
      if (w == seat && which == 0)
        line += ')';
      if (w == seat && which == 1)
        line += ']';
      line += ' ';
    }
    wl_pad(line, out);
  }
  // the sentence the desk says : the drained order , the blocked tail
  std::string says = " says: ";
  std::vector<char> placed(wl_word_n, 0);
  for (uintlen_t i = 0; i < v.order.size(); ++i)
    if (v.order[i] != uintlen_t(-1)) {
      says += words[v.order[i]];
      says += ' ';
      placed[v.order[i]] = 1;
    }
  if (v.ordered == 0)
    says += "( the desk is blocked -- no word drains )";
  for (uintlen_t w = 0; w < wl_word_n; ++w)
    if (!placed[w]) {
      says += '[';
      says += words[w];
      says += "] ";
    }
  wl_pad(says, out);
  // the tiers ( overlay ) or the constraint list
  if (st.overlay) {
    wl_pad(" the wave tiers ( the parallel steps of the assembly ) :", out);
    for (uintlen_t w = 0; w < v.wave_begin.size() && w < 9; ++w) {
      std::string line = "  wave ";
      line += std::to_string(unsigned(w + 1));
      line += ':';
      for (uintlen_t k = v.wave_begin[w]; k < wl_wave_end(v, w); ++k) {
        line += ' ';
        line += words[v.wave_members[k]];
      }
      wl_pad(line, out);
    }
  } else {
    wl_pad(" the live constraint set ( word a must step before word b ) :",
           out);
    uintlen_t shown = 0;
    for (uintlen_t u = 0; u < wl_word_n && shown < 9; ++u)
      for (uintlen_t w = 0; w < wl_word_n && shown < 9; ++w)
        if (st.adj[u][w]) {
          std::string line = "  '";
          line += words[u];
          line += "' -> '";
          line += words[w];
          line += "'";
          wl_pad(line, out);
          ++shown;
        }
    if (v.edges > shown) {
      std::string line = "  ... plus ";
      line += std::to_string(unsigned(v.edges - shown));
      line += " more constraints ( the digest keeps the true count )";
      wl_pad(line, out);
    }
  }
  while (out.size() < wl_frame_bytes - 4 * uintlen_t(81) - 7)
    wl_pad("", out);
  wl_pad(" " + wl_digest(st, v), out);
  wl_pad(" legend: ( ) the from-word  [ ] the to-word  [word] blocked by a "
         "cycle",
         out);
  while (out.size() < wl_frame_bytes)
    wl_pad("", out);
  out.resize(wl_frame_bytes);
}

} // namespace wordloom_detail

// the app face : the closure 's captures ARE the state .
inline tui_app_t make_wordloom_app() noexcept {
  wordloom_detail::wl_state_t st{};
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      wordloom_detail::wl_apply_key(st, key);
    ++st.tick;
    wordloom_detail::wl_render(st, io);
    if (st.quit) {
      const std::string bye_title =
          "WORDLOOM closed -- the bag keeps its own order";
      const std::string bye_line = std::string(80, ' ').replace(
          (80 - bye_title.size()) / 2, bye_title.size(), bye_title);
      io.replace(uintlen_t(7), 80, bye_line);
      return false;
    }
    return true;
  };
  return app;
}

namespace wordloom_detail {

inline bool wl_audit_frames(const std::string &frames, uintlen_t expect_count,
                            const char *&why) noexcept {
  why = "";
  if (frames.size() % wl_frame_bytes != 0) {
    why = "frame stream is not a whole number of 1951-byte frames";
    return false;
  }
  const uintlen_t count = uintlen_t(frames.size() / wl_frame_bytes);
  if (count != expect_count) {
    why = "frame count mismatch";
    return false;
  }
  for (uintlen_t frame = 0; frame < count; ++frame) {
    const std::string one =
        frames.substr(uintlen_t(frame) * wl_frame_bytes, wl_frame_bytes);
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

inline std::string wl_last_digest(const std::string &frames) noexcept {
  if (frames.size() < wl_frame_bytes)
    return "";
  const std::string last =
      frames.substr(frames.size() - wl_frame_bytes, wl_frame_bytes);
  const uintlen_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  const uintlen_t end = last.find('\n', hit);
  std::string out = last.substr(hit, end - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}

inline uint64_t wl_next(uint64_t &state) noexcept {
  constexpr uint64_t mul = 6364136223846793005ULL;
  constexpr uint64_t add = 1442695040888963407ULL;
  state = state * mul + add;
  uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  z = z ^ (z >> 31);
  return z;
}

// the independent model : a plain textbook Kahn ( degrees , a FIFO queue ,
// round counting -- zero lib types on this path ) , its own brute
// blocked-set oracle , and the same key semantics -- the fuzz oracle
// behind the app 's every rendered digest .
struct wl_model_t {
  wl_adj_t adj{};
  uintlen_t from_cur{};
  uintlen_t to_cur{};
  bool overlay{};
  bool quit{};

  struct answer_t {
    std::vector<uintlen_t> order{}; // the drained prefix
    uintlen_t waves{};
    uintlen_t ordered{};
    uintlen_t edges{};
    bool blocked{};
  };

  static void compute(const wl_adj_t &adj, answer_t &a) noexcept {
    std::vector<uintlen_t> indeg(wl_word_n, 0);
    a.edges = 0;
    for (uintlen_t u = 0; u < wl_word_n; ++u)
      for (uintlen_t w = 0; w < wl_word_n; ++w)
        if (adj[u][w]) {
          ++indeg[w];
          ++a.edges;
        }
    std::vector<uintlen_t> queue;
    for (uintlen_t i = 0; i < wl_word_n; ++i)
      if (indeg[i] == 0)
        queue.push_back(i);
    a.order.clear();
    a.waves = 0;
    uintlen_t tail = 0;
    while (tail < queue.size()) {
      ++a.waves;
      const uintlen_t wave_end = uintlen_t(queue.size());
      for (uintlen_t idx = tail; idx < wave_end; ++idx) {
        const uintlen_t u = queue[idx];
        a.order.push_back(u);
        for (uintlen_t w = 0; w < wl_word_n; ++w)
          if (adj[u][w] && --indeg[w] == 0)
            queue.push_back(w);
      }
      tail = wave_end;
    }
    a.ordered = uintlen_t(a.order.size());
    a.blocked = a.ordered != wl_word_n;
  }

  // the brute blocked-set oracle : v is blocked exactly when some cycle
  // member walks to v ( cycle membership = a length >= 1 walk back to
  // itself ) . independent of the lib 's Kahn entirely .
  static void brute_blocked(const wl_adj_t &adj,
                            std::vector<char> &blocked) noexcept {
    std::vector<std::vector<char>> reach1(wl_word_n,
                                          std::vector<char>(wl_word_n, 0));
    for (uintlen_t s = 0; s < wl_word_n; ++s) {
      std::vector<uintlen_t> stack;
      for (uintlen_t w = 0; w < wl_word_n; ++w)
        if (adj[s][w]) {
          reach1[s][w] = 1;
          stack.push_back(w);
        }
      while (!stack.empty()) {
        const uintlen_t u = stack.back();
        stack.pop_back();
        for (uintlen_t w = 0; w < wl_word_n; ++w)
          if (adj[u][w] && !reach1[s][w]) {
            reach1[s][w] = 1;
            stack.push_back(w);
          }
      }
    }
    blocked.assign(wl_word_n, 0);
    for (uintlen_t v = 0; v < wl_word_n; ++v)
      for (uintlen_t u = 0; u < wl_word_n; ++u)
        if (reach1[u][u] && reach1[u][v]) // u sits on a cycle and walks to v
          blocked[v] = 1;
  }

  void key(char k, answer_t &a) noexcept {
    if (quit)
      return;
    if (k == 'q') {
      quit = true;
      return;
    }
    if (k == ',') {
      from_cur = (from_cur + wl_word_n - 1) % wl_word_n;
      return;
    }
    if (k == '.') {
      from_cur = (from_cur + 1) % wl_word_n;
      return;
    }
    if (k == '[') {
      to_cur = (to_cur + wl_word_n - 1) % wl_word_n;
      return;
    }
    if (k == ']') {
      to_cur = (to_cur + 1) % wl_word_n;
      return;
    }
    if (k == 'i') {
      if (from_cur == to_cur || adj[from_cur][to_cur])
        return;
      adj[from_cur][to_cur] = true;
      compute(adj, a);
      return;
    }
    if (k == 'x') {
      if (!adj[from_cur][to_cur])
        return;
      adj[from_cur][to_cur] = false;
      compute(adj, a);
      return;
    }
    if (k == '/') {
      overlay = !overlay;
      return;
    }
    if (k == '0') {
      adj = wl_adj_t{};
      from_cur = 0;
      to_cur = 0;
      overlay = false;
      compute(adj, a);
      return;
    }
  }

  std::string digest(const answer_t &a) const noexcept {
    std::string out = "[D] e";
    out += std::to_string(unsigned(a.edges));
    out += " k";
    out += std::to_string(unsigned(a.ordered));
    out += " w";
    out += std::to_string(unsigned(a.waves));
    out += " a";
    out += std::to_string(unsigned(from_cur));
    out += " b";
    out += std::to_string(unsigned(to_cur));
    out += " c";
    out += std::to_string(unsigned(a.blocked ? 1u : 0u));
    out += " o";
    out += std::to_string(unsigned(overlay ? 1u : 0u));
    return out;
  }
};

} // namespace wordloom_detail

// >= 1000 deterministic seeded checks : arm A random digraphs through
// the lib Kahn kernel vs the independent FIFO oracle + the brute
// blocked-set ; arm B the -1 padding / permutation invariants + the
// waves-vs-order partition ; arm C random key scripts through the real
// app vs the independent model + the frame audit .
inline int run_wordloom_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  using namespace wordloom_detail;
  uint64_t state = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks = 0;
  uintlen_t fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 1000;
  // arm A : the lib kernel vs the independent FIFO Kahn + the brute set
  for (uintlen_t round = 0; round < rounds; ++round) {
    const uintlen_t n = 4 + uintlen_t(wl_next(state) % 9u);
    std::vector<std::vector<uintlen_t>> rows(n);
    for (uintlen_t u = 0; u < n; ++u) {
      const uintlen_t deg = uintlen_t(wl_next(state) % 4u);
      for (uintlen_t d = 0; d < deg; ++d)
        rows[u].push_back(uintlen_t(wl_next(state) % n));
    }
    const auto forest = make_basic_forest<version_t{}>(rows);
    auto [order, wc] =
        calculate_acyclic_graph_topological_sort_components<version_t{}>(
            forest);
    ++checks;
    if (order.size() != n)
      ++fails;
    // the independent FIFO Kahn over the same rows
    std::vector<uintlen_t> indeg(n, 0);
    for (uintlen_t u = 0; u < n; ++u)
      for (const uintlen_t w : rows[u])
        ++indeg[w];
    std::vector<uintlen_t> queue;
    for (uintlen_t i = 0; i < n; ++i)
      if (indeg[i] == 0)
        queue.push_back(i);
    std::vector<uintlen_t> drained;
    uintlen_t rounds_ran = 0;
    uintlen_t tail = 0;
    while (tail < queue.size()) {
      ++rounds_ran;
      const uintlen_t wave_end = uintlen_t(queue.size());
      for (uintlen_t idx = tail; idx < wave_end; ++idx) {
        const uintlen_t u = queue[idx];
        drained.push_back(u);
        for (const uintlen_t w : rows[u])
          if (--indeg[w] == 0)
            queue.push_back(w);
      }
      tail = wave_end;
    }
    ++checks;
    if (wc != rounds_ran)
      ++fails;
    ++checks;
    {
      bool same = true;
      for (uintlen_t i = 0; i < n && same; ++i) {
        const uintlen_t got = order[i];
        const uintlen_t want = i < drained.size() ? drained[i] : uintlen_t(-1);
        same = got == want;
      }
      if (!same)
        ++fails;
    }
    // the brute blocked set agrees with the -1 tail
    ++checks;
    {
      std::vector<std::vector<char>> reach1(n, std::vector<char>(n, 0));
      for (uintlen_t s = 0; s < n; ++s) {
        std::vector<uintlen_t> stack;
        for (const uintlen_t w : rows[s]) {
          reach1[s][w] = 1;
          stack.push_back(w);
        }
        while (!stack.empty()) {
          const uintlen_t u = stack.back();
          stack.pop_back();
          for (const uintlen_t w : rows[u])
            if (!reach1[s][w]) {
              reach1[s][w] = 1;
              stack.push_back(w);
            }
        }
      }
      bool ok = true;
      std::vector<char> drained_flag(n, 0);
      for (uintlen_t i = 0; i < n; ++i)
        if (order[i] != uintlen_t(-1) && order[i] < n)
          drained_flag[order[i]] = 1;
      for (uintlen_t v = 0; v < n && ok; ++v) {
        bool brute = false;
        for (uintlen_t u = 0; u < n; ++u)
          if (reach1[u][u] && reach1[u][v]) // u rides a cycle and walks to v
            brute = true;
        ok = brute == !drained_flag[v]; // blocked node == never-drained node
      }
      if (!ok)
        ++fails;
    }
  }
  // arm B : the padding invariants + the waves-vs-order partition
  for (uintlen_t round = 0; round < rounds; ++round) {
    const uintlen_t n = 4 + uintlen_t(wl_next(state) % 9u);
    std::vector<std::vector<uintlen_t>> rows(n);
    for (uintlen_t u = 0; u < n; ++u) {
      const uintlen_t deg = uintlen_t(wl_next(state) % 4u);
      for (uintlen_t d = 0; d < deg; ++d)
        rows[u].push_back(uintlen_t(wl_next(state) % n));
    }
    const auto forest = make_basic_forest<version_t{}>(rows);
    auto [order, wc] =
        calculate_acyclic_graph_topological_sort_components<version_t{}>(
            forest);
    ++checks;
    {
      // the -1 padding is TAIL-positional and the prefix is unique
      bool tail_ok = true;
      bool seen_pad = false;
      std::vector<char> seen(n, 0);
      for (uintlen_t i = 0; i < n; ++i) {
        if (order[i] == uintlen_t(-1)) {
          seen_pad = true;
        } else {
          tail_ok = tail_ok && !seen_pad;
          if (order[i] < n)
            seen[order[i]] = 1;
        }
      }
      uintlen_t uniq = 0;
      for (uintlen_t i = 0; i < n; ++i)
        uniq += seen[i] ? 1u : 0u;
      uintlen_t want = 0;
      for (uintlen_t i = 0; i < n; ++i)
        want += order[i] != uintlen_t(-1) ? 1u : 0u;
      if (!tail_ok || uniq != want)
        ++fails;
    }
    ++checks;
    {
      // every drained arc respects the order , every blocked one does
      // not have to -- and the prefix IS a topological order
      std::vector<uintlen_t> pos(n, uintlen_t(-1));
      for (uintlen_t i = 0; i < n; ++i)
        if (order[i] != uintlen_t(-1))
          pos[order[i]] = i;
      bool ok = true;
      for (uintlen_t u = 0; u < n && ok; ++u)
        for (const uintlen_t w : rows[u])
          if (pos[u] != uintlen_t(-1) && pos[w] != uintlen_t(-1))
            ok = pos[u] < pos[w];
      if (!ok)
        ++fails;
    }
    ++checks;
    {
      // the waves face rows partition the drained prefix exactly
      const auto wave_forest =
          calculate_acyclic_graph_topological_sort_waves<version_t{}>(forest);
      std::vector<uintlen_t> flat;
      for (uintlen_t r = 0; r < wave_forest.nodes_index.size(); ++r) {
        const uintlen_t begin = wave_forest.nodes_index[r];
        const uintlen_t end = (r + 1 < wave_forest.nodes_index.size())
                                  ? wave_forest.nodes_index[r + 1]
                                  : uintlen_t(wave_forest.edges.size());
        for (uintlen_t k = begin; k < end; ++k)
          flat.push_back(wave_forest.edges[k]);
      }
      std::vector<uintlen_t> want;
      for (uintlen_t i = 0; i < n; ++i)
        if (order[i] != uintlen_t(-1))
          want.push_back(order[i]);
      if (flat != want || wave_forest.nodes_index.size() != wc)
        ++fails;
    }
  }
  // arm C : random key scripts through the real app vs the model
  const std::string key_bag = ",.[]ix/0az";
  for (uintlen_t round = 0; round < rounds; ++round) {
    wl_model_t model;
    wl_model_t::answer_t a;
    model.compute(model.adj, a);
    std::string script;
    const uintlen_t len = 6 + uintlen_t(wl_next(state) % 25u);
    for (uintlen_t idx = 0; idx < len; ++idx)
      script += key_bag[uintlen_t(wl_next(state) % key_bag.size())];
    tui_app_t app = make_wordloom_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 3, frames);
    for (char k : script)
      model.key(k, a);
    ++checks;
    if (wl_last_digest(frames) != model.digest(a))
      ++fails;
    const char *why = "";
    ++checks;
    if (!wl_audit_frames(frames, uintlen_t(script.size() + 3), why))
      ++fails;
  }
  std::printf("wordloom self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(fails);
}

// 20+ hand-pinned deterministic facts : the lib Kahn contracts , the
// constraint desk transitions , and the input-driven digests .
inline bool run_wordloom_facts() noexcept {
  using namespace wordloom_detail;
  int total = 0;
  int failed = 0;
  auto fact = [&](bool ok, const char *desc) {
    ++total;
    failed += !ok;
    std::printf("wordloom: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  };
  {
    const std::vector<std::string> &words = wl_words();
    bool ok = words.size() == wl_word_n && words[0] == "the" &&
              words[1] == "quick" && words[2] == "brown" && words[3] == "fox" &&
              words[4] == "jumps" && words[5] == "over" && words[6] == "lazy" &&
              words[7] == "dog";
    fact(ok && wl_frame_bytes == uintlen_t(1951),
         "the word bag is the eight-word pangram and a frame is 1951 bytes");
  }
  {
    // the lib Kahn pinned on the QUICKSTART fixture : the 3-circle + a
    // free node -- only the free node drains
    std::vector<std::vector<uintlen_t>> rows{{1, 2}, {2}, {0}, {}};
    const auto forest = make_basic_forest<version_t{}>(rows);
    auto [order, wc] =
        calculate_acyclic_graph_topological_sort_components<version_t{}>(
            forest);
    fact(order.size() == 4 && order[0] == 3 && order[1] == uintlen_t(-1) &&
             order[2] == uintlen_t(-1) && order[3] == uintlen_t(-1) && wc == 1,
         "the lib Kahn on the QUICKSTART circle : order { 3 , -1 , -1 , -1 } "
         "in one wave");
    const auto wave_forest =
        calculate_acyclic_graph_topological_sort_waves<version_t{}>(forest);
    fact(wave_forest.nodes_index.size() == 1 && wave_forest.edges.size() == 1 &&
             wave_forest.edges[0] == 3,
         "the waves face partitions the same drain : one wave , one word");
    const auto bare =
        make_basic_forest<version_t{}>(std::vector<std::vector<uintlen_t>>{});
    auto [b_order, b_wc] =
        calculate_acyclic_graph_topological_sort_components<version_t{}>(bare);
    fact(b_order.empty() && b_wc == 0,
         "the empty graph drains to the empty order ( zero waves )");
  }
  {
    // the bare desk
    tui_app_t app = make_wordloom_app();
    std::string frames;
    tui_host_t::run_scripted(app, "", 1, frames);
    fact(wl_last_digest(frames) == "[D] e0 k8 w1 a0 b0 c0 o0",
         "the opening board : no constraints , all eight words drain in one "
         "wave");
  }
  {
    // one typed constraint : the ( 0 -> 1 ) pair
    tui_app_t app = make_wordloom_app();
    std::string frames;
    tui_host_t::run_scripted(app, "]i", 0, frames);
    fact(wl_last_digest(frames) == "[D] e1 k8 w2 a0 b1 c0 o0",
         "']i' imposes the -> quick : two waves , still all drained");
    const std::string last =
        frames.substr(frames.size() - wl_frame_bytes, wl_frame_bytes);
    fact(last.find("the brown fox jumps over lazy dog quick") !=
             std::string::npos,
         "the FIFO drain walks 'the' first and parks 'quick' at the tail");
  }
  {
    // the full sentence chain : seven constraints , the drain IS the
    // pangram sentence
    tui_app_t app = make_wordloom_app();
    std::string frames;
    tui_host_t::run_scripted(app, "]i.]i.]i.]i.]i.]i.]i", 0, frames);
    fact(wl_last_digest(frames) == "[D] e7 k8 w8 a6 b7 c0 o0",
         "the seven-step chain sorts the whole bag in eight waves");
    const std::string last =
        frames.substr(frames.size() - wl_frame_bytes, wl_frame_bytes);
    fact(last.find("the quick brown fox jumps over lazy dog") !=
             std::string::npos,
         "the desk says the pangram sentence top to bottom");
  }
  {
    // the cycle kills the head : the whole sentence falls off
    tui_app_t app = make_wordloom_app();
    std::string frames;
    tui_host_t::run_scripted(app, "]i.]i.]i.]i.]i.]i.]i...[[[[[[[i", 0, frames);
    fact(wl_last_digest(frames) == "[D] e8 k0 w0 a1 b0 c1 o0",
         "quick -> the closes the loop : zero waves , zero drained words");
    const std::string last =
        frames.substr(frames.size() - wl_frame_bytes, wl_frame_bytes);
    fact(last.find("( the desk is blocked -- no word drains )") !=
             std::string::npos,
         "the blocked desk says nothing");
  }
  {
    // a two-word loop lets the rest survive
    tui_app_t app = make_wordloom_app();
    std::string frames;
    tui_host_t::run_scripted(app, "]i.[i", 0, frames);
    fact(wl_last_digest(frames) == "[D] e2 k6 w1 a1 b0 c1 o0",
         "the <-> quick loop blocks only the pair : six words drain in one "
         "wave");
  }
  {
    // the refused seats : self and duplicate
    tui_app_t app = make_wordloom_app();
    std::string frames;
    tui_host_t::run_scripted(app, "ii", 0, frames);
    fact(wl_last_digest(frames) == "[D] e0 k8 w1 a0 b0 c0 o0",
         "'i' with both cursors on one word is refused ( no self-arc )");
    tui_host_t::run_scripted(app, "]i", 0, frames);
    tui_host_t::run_scripted(app, "i", 0, frames);
    fact(wl_last_digest(frames) == "[D] e1 k8 w2 a0 b1 c0 o0",
         "'i' on the same pair again is refused ( no duplicate arc )");
  }
  {
    // 'x' erases , and erasing the missing one is refused
    tui_app_t app = make_wordloom_app();
    std::string frames;
    tui_host_t::run_scripted(app, "]ix", 0, frames);
    fact(wl_last_digest(frames) == "[D] e0 k8 w1 a0 b1 c0 o0",
         "'x' pulls the constraint back off the desk");
    tui_host_t::run_scripted(app, "x", 0, frames);
    fact(wl_last_digest(frames) == "[D] e0 k8 w1 a0 b1 c0 o0",
         "'x' with no such constraint changes nothing");
  }
  {
    // the cursors walk with wrap
    tui_app_t app = make_wordloom_app();
    std::string frames;
    tui_host_t::run_scripted(app, ",[", 0, frames);
    fact(wl_last_digest(frames) == "[D] e0 k8 w1 a7 b7 c0 o0",
         "',' and '[' wrap both cursors back to the last word");
    tui_host_t::run_scripted(app, ".]", 0, frames);
    fact(wl_last_digest(frames) == "[D] e0 k8 w1 a0 b0 c0 o0",
         "'.' and ']' wrap both cursors home");
  }
  {
    // the overlay and the unknown keys
    tui_app_t app = make_wordloom_app();
    std::string frames;
    tui_host_t::run_scripted(app, "/", 0, frames);
    fact(wl_last_digest(frames) == "[D] e0 k8 w1 a0 b0 c0 o1",
         "'/' lights the wave tiers ( digest o1 )");
    tui_host_t::run_scripted(app, "123", 0, frames);
    fact(wl_last_digest(frames) == "[D] e0 k8 w1 a0 b0 c0 o1",
         "unknown keys are ignored ( no state , no flash )");
  }
  {
    // the wave tiers render on the full chain
    tui_app_t app = make_wordloom_app();
    std::string frames;
    tui_host_t::run_scripted(app, "]i.]i.]i.]i.]i.]i.]i/", 0, frames);
    const std::string last =
        frames.substr(frames.size() - wl_frame_bytes, wl_frame_bytes);
    fact(last.find("wave 8:") != std::string::npos &&
             last.find("dog") != std::string::npos,
         "the overlay renders the eight wave tiers down to 'dog'");
  }
  {
    // the independent FIFO model over a fixed batch of graphs
    bool ok = true;
    const char *bag_scripts[] = {"",        "]i",         "]i.]i", "]i[i",
                                 "]i.]i[i", "]i.]i.]i[i", "]]i",   "]i]i]i"};
    for (const char *s : bag_scripts) {
      wl_model_t model;
      wl_model_t::answer_t a;
      model.compute(model.adj, a);
      tui_app_t app = make_wordloom_app();
      std::string frames;
      tui_host_t::run_scripted(app, s, 1, frames);
      for (char k : std::string(s))
        model.key(k, a);
      ok = ok && wl_last_digest(frames) == model.digest(a);
      // the brute blocked set vs the digest 'c' bit
      std::vector<char> blocked;
      wl_model_t::brute_blocked(model.adj, blocked);
      uintlen_t blocked_n = 0;
      for (char b : blocked)
        blocked_n += b ? 1u : 0u;
      ok = ok && (a.blocked == (blocked_n != 0)) &&
           (blocked_n == wl_word_n - a.ordered);
    }
    fact(ok, "the independent FIFO + brute oracles reproduce 8 fixed scripts");
  }
  {
    // determinism : the same script twice renders byte-identical frames
    tui_app_t app_a = make_wordloom_app();
    tui_app_t app_b = make_wordloom_app();
    std::string frames_a, frames_b;
    tui_host_t::run_scripted(app_a, "]i.]i[ix/0", 4, frames_a);
    tui_host_t::run_scripted(app_b, "]i.]i[ix/0", 4, frames_b);
    fact(frames_a == frames_b,
         "the same script twice renders byte-identical frame streams");
    const char *why = "";
    fact(wl_audit_frames(frames_a, 14, why),
         "the 14-frame stream audits clean (24x80 , CSI-clean , prefix)");
  }
  {
    // three DIFFERENT scripts render DIFFERENT frames
    tui_app_t app_a = make_wordloom_app();
    tui_app_t app_b = make_wordloom_app();
    tui_app_t app_c = make_wordloom_app();
    std::string fa, fb, fc;
    tui_host_t::run_scripted(app_a, "]i", 2, fa);
    tui_host_t::run_scripted(app_b, "[i", 2, fb);
    tui_host_t::run_scripted(app_c, "/", 2, fc);
    fact(fa != fb && fb != fc && fa != fc,
         "scripts ]i / [i / / render three different frame streams");
    tui_app_t app_d = make_wordloom_app();
    tui_app_t app_e = make_wordloom_app();
    std::string fd, fe;
    tui_host_t::run_scripted(app_d, ",", 2, fd);
    tui_host_t::run_scripted(app_e, ".", 2, fe);
    fact(fd != fe, "script , vs script . differ ( the from-cursor parts )");
  }
  {
    // the idle frames : empty input still renders a settled frame
    tui_app_t app = make_wordloom_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app, "", 5, frames);
    fact(steps == 5 && frames.size() == 5 * wl_frame_bytes,
         "an empty script with settle 5 renders 5 idle frames");
    const std::string first = frames.substr(0, wl_frame_bytes);
    fact(first != frames.substr(3 * wl_frame_bytes),
         "idle frames animate (the pulse char turns) but the digest holds");
    fact(wl_last_digest(frames) == "[D] e0 k8 w1 a0 b0 c0 o0",
         "5 idle ticks leave the state untouched");
  }
  {
    // the reset key restores the opening digest
    tui_app_t app = make_wordloom_app();
    std::string frames;
    tui_host_t::run_scripted(app, "]i.]i[i/,,", 0, frames);
    std::string frames2;
    tui_host_t::run_scripted(app, "0", 0, frames2);
    fact(wl_last_digest(frames2) == "[D] e0 k8 w1 a0 b0 c0 o0",
         "'0' after ten actions restores the opening digest");
  }
  {
    // the end-to-end piped face : the capture ends in the goodbye frame
    tui_host_t host_a;
    tui_app_t app = make_wordloom_app();
    std::string capture;
    host_a.run_piped(app, "]iq", 2, capture);
    tui_host_t host_b;
    tui_app_t app2 = make_wordloom_app();
    std::string capture2;
    host_b.run_piped(app2, ",q", 2, capture2);
    const bool whole =
        capture.size() >= wl_frame_bytes && capture2.size() >= wl_frame_bytes;
    fact(whole,
         "run_piped captures whole frames end-to-end (both queues live)");
    const std::string tail1 =
        whole ? capture.substr(capture.size() - wl_frame_bytes) : std::string();
    const std::string tail2 =
        whole ? capture2.substr(capture2.size() - wl_frame_bytes)
              : std::string();
    fact(whole && tail1.compare(0, 7, "\x1b[2J\x1b[H") == 0 &&
             tail1.find("WORDLOOM closed") != std::string::npos,
         "the piped capture ends in the whole WORDLOOM goodbye frame");
    fact(whole && tail1.compare(0, 87, tail2, 0, 87) == 0,
         "both piped scripts end on the same goodbye title line");
  }
  {
    tui_app_t app = make_wordloom_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app, ",q", 0, frames);
    fact(steps == 1,
         "'q' quits on the first step (the goodbye frame is the last)");
  }
  std::printf("wordloom: %d facts, %d failed\n", total, failed);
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
inline int run_test_graph_users_tui_inter_agent_f_usage_wordloom(int argc,
                                                                 char **argv) {
  (void)argc;
  (void)argv;
  // ( 0 , 0 ) = the entry 's own defaults ( the rounds count + the golden seed
  // ) .
  return run_wordloom_selffuzz(0, 0);
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_f_wordloom_FILE_
