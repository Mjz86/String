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
// usage_banquet.hpp -- AGENT F / project 3 of agent_f THE FEAST AND THE
// LABYRINTH : BANQUET , the herald 's seating duel . nine nobles , a
// fixed feud web ( the crown : the evens feud the odds across families ,
// the heir feuds with all ) . the herald CALLS nobles to tables in an
// order the player edits ( , / . slide the picked noble one seat ) and
// EVERY step the fresh lib greedy coloring ( color_graph_greedy_by_
// order ) re-runs over the live order -- the calling order alone
// decides how many tables the feud web needs . the natural line burns
// five tables ; three is the known best .
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_f_banquet_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_f_banquet_FILE_
#include "../../../../color.hpp"
#include "../../../tui_host.hpp"
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace mjz::graph_ns::test_ns {
namespace banquet_detail {
using namespace mjz;
using namespace mjz::graph_ns;

inline constexpr uintlen_t bq_nobles = 9;
inline constexpr uintlen_t bq_frame_bytes = uintlen_t(7 + 24 * 81);
inline constexpr const char *bq_names[bq_nobles] = {
    "Adric", "Bree",   "Cedric", "Doreen",      "Edric",
    "Fiona", "Gareth", "Hilda",  "the heir Ivo"};

// the feud web as symmetric CSR rows : evens are the a-family , odds the
// b-family ; a_i feuds b_j for i != j ; the heir ( 8 ) feuds with all .
inline std::vector<std::vector<uintlen_t>> bq_rows() noexcept {
  std::vector<std::vector<uintlen_t>> rows(bq_nobles);
  for (uintlen_t a{}; a < 8; ++a)
    for (uintlen_t b{}; b < 8; ++b)
      if (a % 2 == 0 && b % 2 == 1 && a / 2 != b / 2) {
        rows[size_t(a)].push_back(b);
        rows[size_t(b)].push_back(a);
      }
  for (uintlen_t n{}; n < 8; ++n) {
    rows[size_t(n)].push_back(8);
    rows[8].push_back(n);
  }
  return rows;
}
// THE LIVE KERNEL : the fresh greedy over the live calling order
inline mjz::tuple_ns::pair_t<std::vector<uintlen_t>, uintlen_t>
bq_kernel(const std::vector<uintlen_t> &order) noexcept {
  return color_graph_greedy_by_order<version_t{}>(
      make_basic_forest<version_t{}>(bq_rows()), order);
}

struct bq_state_t {
  uintlen_t order[bq_nobles]{};
  uintlen_t cursor{}, shifts{}, tick{};
  bool pane{false}, quit{false};
  std::string msg{"reorder the calling line -- the crown opens at three"};
};

inline void bq_load(bq_state_t &st) noexcept {
  for (uintlen_t u{}; u < bq_nobles; ++u)
    st.order[u] = u;
  st.cursor = st.shifts = st.tick = 0;
  st.pane = st.quit = false;
  st.msg = "reorder the calling line -- the crown opens at three";
}
inline std::vector<uintlen_t> bq_line(const bq_state_t &st) noexcept {
  return std::vector<uintlen_t>(st.order, st.order + bq_nobles);
}
inline char bq_outcome(const bq_state_t &st) noexcept {
  return bq_kernel(bq_line(st)).second == 3 ? 'W' : 'p';
}
inline void bq_apply_key(bq_state_t &st, char key) noexcept {
  switch (key) {
  case 'h':
    st.cursor = (st.cursor + bq_nobles - 1) % bq_nobles;
    st.msg = std::string("the herald's finger rests on ") +
             bq_names[st.order[st.cursor]];
    return;
  case 'l':
    st.cursor = (st.cursor + 1) % bq_nobles;
    st.msg = std::string("the herald's finger rests on ") +
             bq_names[st.order[st.cursor]];
    return;
  case ',':
  case '<':
    if (!st.cursor) {
      st.msg = "the picked noble already stands at the head of the line";
      return;
    }
    std::swap(st.order[st.cursor], st.order[st.cursor - 1]);
    --st.cursor;
    ++st.shifts;
    st.msg =
        std::string(bq_names[st.order[st.cursor]]) + " steps one place ahead";
    return;
  case '.':
  case '>':
    if (st.cursor + 1 == bq_nobles) {
      st.msg = "the picked noble already stands at the tail of the line";
      return;
    }
    std::swap(st.order[st.cursor], st.order[st.cursor + 1]);
    ++st.cursor;
    ++st.shifts;
    st.msg =
        std::string(bq_names[st.order[st.cursor]]) + " steps one place back";
    return;
  case 'g':
    st.pane = !st.pane;
    st.msg = st.pane ? "the feud pane is up ( the fixed web )"
                     : "the feud pane is down";
    return;
  case 'r':
    bq_load(st);
    return;
  case 'q':
    st.quit = true;
    return;
  default:
    st.msg = (key == ' ') ? "the hall holds its breath"
                          : std::string("the key '") + key +
                                "' is not in the hall -- try h l , . g r q";
    return;
  }
}
inline void bq_pad(std::string &out, const std::string &text) noexcept {
  std::string line = text;
  for (char &c : line)
    if (c < 32 || c > 126)
      c = '.';
  if (line.size() > 80)
    line.resize(80);
  line.append(80 - line.size(), ' ');
  out += line;
  out += '\n';
}
inline std::string bq_digest_of(uintlen_t s, uintlen_t k, uintlen_t sh,
                                const std::string &cols, char o) noexcept {
  std::string x = "[D] s";
  x += std::to_string(unsigned(s));
  x += " K";
  x += std::to_string(unsigned(k));
  x += " S";
  x += std::to_string(unsigned(sh));
  x += " c";
  x += cols;
  x += " o";
  x += o;
  return x;
}
inline std::string bq_digest(const bq_state_t &st) noexcept {
  const auto [cols, count] = bq_kernel(bq_line(st));
  std::string cs;
  for (uintlen_t u{}; u < bq_nobles; ++u)
    cs += char('0' + cols[size_t(u)]);
  return bq_digest_of(st.cursor, count, st.shifts, cs, bq_outcome(st));
}
inline void bq_render(const bq_state_t &st, std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const auto [cols, count] = bq_kernel(bq_line(st));
  const char pulse[4] = {'|', '/', '-', '\\'};
  std::string L[24]{}, t = "BANQUET -- the herald's seating duel ";
  t += pulse[st.tick % 4];
  L[0] = std::string(80, ' ').replace((80 - t.size()) / 2, t.size(), t);
  L[2] = " keys: h/l=the herald's finger  ,  / . =slide the picked noble a"
         " seat  g=pane r=reset q=quit";
  {
    std::string line = " the calling line:";
    for (uintlen_t seat{}; seat < bq_nobles; ++seat) {
      line += st.cursor == seat ? " (" : " [";
      line += char('0' + seat);
      line += ':';
      line += char('0' + st.order[seat]);
      line += st.cursor == seat ? ")" : "]";
    }
    L[4] = line;
  }
  L[5] = " ( seat : noble ) -- the fresh greedy seats as they are called";
  for (uintlen_t tb{}; tb < count; ++tb) {
    std::string row = " table " + std::to_string(unsigned(tb)) + " :";
    for (uintlen_t u{}; u < bq_nobles; ++u)
      if (cols[size_t(u)] == tb)
        row += " " + std::to_string(unsigned(u));
    L[7 + tb] = row;
  }
  L[13] = " tables " + std::to_string(unsigned(count)) +
          " ( the known best 3 ) | shifts " +
          std::to_string(unsigned(st.shifts)) + " | feuds 20 | seat " +
          std::to_string(unsigned(st.cursor));
  if (st.pane) {
    const std::vector<std::vector<uintlen_t>> rows = bq_rows();
    for (uintlen_t base{}; base < 3; ++base) {
      std::string row = " feuds:";
      for (uintlen_t j{}; j < 3; ++j) {
        const uintlen_t u = base * 3 + j;
        row += " " + std::to_string(unsigned(u)) + ":";
        for (uintlen_t v : rows[size_t(u)])
          row += std::to_string(unsigned(v));
      }
      L[15 + base] = row;
    }
    L[18] = " the kernel: color_graph_greedy_by_order";
    L[19] = " the evens feud the odds across families , the heir all";
  } else {
    L[15] = " the law: the calling order alone decides the tables -- the";
    L[16] = " fresh greedy gives each called noble the lowest table no";
    L[17] = " feud already sits at .";
  }
  L[20] = bq_outcome(st) == 'W'
              ? " THE HALL IS SEATED -- three tables hold the feuds"
              : " note: " + st.msg;
  L[23] = bq_digest(st);
  for (uintlen_t i{}; i < 24; ++i)
    bq_pad(out, L[i]);
  out.resize(bq_frame_bytes);
}
inline bool bq_audit_frames(const std::string &fr, uintlen_t want,
                            const char *&why) noexcept {
  why = "";
  if (fr.size() % bq_frame_bytes != 0 || fr.size() / bq_frame_bytes != want) {
    why = "frame count";
    return false;
  }
  for (uintlen_t f = 0, n = uintlen_t(fr.size() / bq_frame_bytes); f < n; ++f) {
    const std::string o = fr.substr(size_t(f) * bq_frame_bytes, bq_frame_bytes);
    if (o.compare(0, 7, "\x1b[2J\x1b[H")) {
      why = "clear-screen lead";
      return false;
    }
    for (size_t p = 7; p < o.size(); ++p) {
      const unsigned b = unsigned(static_cast<unsigned char>(o[p]));
      if (b == 0x1bu || (b < 0x20u && o[p] != '\n')) {
        why = "stray byte";
        return false;
      }
    }
    for (uintlen_t r = 0; r < 24; ++r)
      if (o[size_t(7 + r * 81 + 80)] != '\n') {
        why = "width";
        return false;
      }
  }
  return true;
}
inline std::string bq_last_digest(const std::string &frames) noexcept {
  if (frames.size() < bq_frame_bytes)
    return "";
  const std::string last =
      frames.substr(frames.size() - bq_frame_bytes, bq_frame_bytes);
  const size_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  const size_t end = last.find('\n', hit);
  std::string out = last.substr(hit, end - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}
inline uint64_t bq_next(uint64_t &state) noexcept {
  state = state * 6364136223846793005ULL + 1442695040888963407ULL;
  uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  return z ^ (z >> 31);
}

} // namespace banquet_detail

// the app face : the closure 's captures ARE the hall state .
inline tui_app_t make_banquet_app() noexcept {
  banquet_detail::bq_state_t st{};
  banquet_detail::bq_load(st);
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      banquet_detail::bq_apply_key(st, key);
    ++st.tick;
    banquet_detail::bq_render(st, io);
    if (st.quit) {
      const std::string bye = "BANQUET closed -- the hall empties";
      io.replace(
          uintlen_t(7), 80,
          std::string(80, ' ').replace((80 - bye.size()) / 2, bye.size(), bye));
      return false;
    }
    return true;
  };
  return app;
}

namespace banquet_detail {

inline int bq_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  std::printf("banquet: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  if (!ok)
    ++failed;
  return ok ? 0 : 1;
}
inline std::string bq_run(const char *script, uintlen_t settle) noexcept {
  tui_app_t app = make_banquet_app();
  std::string frames;
  tui_host_t::run_scripted(app, std::string(script), settle, frames);
  return frames;
}
inline std::string bq_play(const char *script, uintlen_t settle) noexcept {
  return bq_last_digest(bq_run(script, settle));
}
inline int run_banquet_facts() noexcept {
  using namespace banquet_detail;
  int total = 0;
  int failed = 0;
  const char *why = "";
  {
    const traversal_result_t<version_t{}> forest =
        make_basic_forest<version_t{}>(bq_rows());
    const std::vector<std::vector<uintlen_t>> rows = bq_rows();
    bq_fact(forest.is_graph() && forest.node_count() == bq_nobles &&
                forest.edge_count() == 40 && forest.is_undirected_graph() &&
                rows[8].size() == 8,
            "the feud web : 9 nobles over 20 feuds ( 40 arcs ) , the heir "
            "feuds with all eight",
            total, failed);
  }
  {
    std::vector<uintlen_t> order{};
    for (uintlen_t u{}; u < bq_nobles; ++u)
      order.push_back(u);
    const auto [cols, count] = bq_kernel(order);
    std::string cs;
    for (uintlen_t u{}; u < bq_nobles; ++u)
      cs += char('0' + cols[size_t(u)]);
    bq_fact(count == 5 && cs == "001122334",
            "the natural line burns five tables ( colors 001122334 )", total,
            failed);
  }
  {
    const std::vector<uintlen_t> perfect{0, 2, 4, 6, 1, 3, 5, 7, 8};
    const auto [cols, count] = bq_kernel(perfect);
    std::string cs;
    for (uintlen_t u{}; u < bq_nobles; ++u)
      cs += char('0' + cols[size_t(u)]);
    bq_fact(count == 3 && cs == "010101012",
            "the perfect line seats the hall at three tables ( 010101012 ) -- "
            "the known best",
            total, failed);
  }
  {
    const std::vector<std::vector<uintlen_t>> tri{{1, 2}, {0, 2}, {0, 1}};
    const std::vector<std::vector<uintlen_t>> path{{1}, {0, 2}, {1}};
    const std::vector<uintlen_t> ord{0, 1, 2};
    const auto [c1, k1] = color_graph_greedy_by_order<version_t{}>(
        make_basic_forest<version_t{}>(tri), ord);
    const auto [c2, k2] = color_graph_greedy_by_order<version_t{}>(
        make_basic_forest<version_t{}>(path), ord);
    bq_fact(k1 == 3 && c1[0] == 0 && c1[1] == 1 && c1[2] == 2 && k2 == 2 &&
                c2[0] == 0 && c2[1] == 1 && c2[2] == 0,
            "the kernel on hand graphs : the triangle needs three tables , the "
            "path two",
            total, failed);
  }
  bq_fact(bq_play("", 1) == "[D] s0 K5 S0 c001122334 op",
          "the opening hall : five tables , nobody shifted", total, failed);
  bq_fact(bq_play("l", 0) == "[D] s1 K5 S0 c001122334 op",
          "the herald's finger alone moves -- the seating stands", total,
          failed);
  bq_fact(bq_play(",", 0) == "[D] s0 K5 S0 c001122334 op",
          "a shift off the head of the line is refused", total, failed);
  bq_fact(bq_play("l.", 0) == "[D] s2 K3 S1 c010101012 oW",
          "ONE slide : Bree behind Cedric and the crown opens at three ( W )",
          total, failed);
  bq_fact(bq_play("l...ll..l.", 0) == "[D] s1 K3 S6 c010101012 oW",
          "the six-shift line : the families gathered , still three tables",
          total, failed);
  bq_fact(bq_run("l.", 0).find("THE HALL IS SEATED") != std::string::npos,
          "the win frames carry the THE HALL IS SEATED banner", total, failed);
  bq_fact(bq_play("l.r", 0) == "[D] s0 K5 S0 c001122334 op",
          "'r' restores the natural line", total, failed);
  bq_fact(bq_run("l,.><g", 4) == bq_run("l,.><g", 4) &&
              bq_audit_frames(bq_run("l,.><g", 4), 10, why),
          "the same script twice is byte-identical + the 10 frames audit clean",
          total, failed);
  bq_fact(bq_audit_frames(bq_run("hl,..ll,,g", 4), 14, why),
          "THE FRAME AUDIT : the 14-frame stream ( 10 keys + 4 settles ) is "
          "whole 24x80",
          total, failed);
  bq_fact(bq_run("h", 2) != bq_run("l", 2) && bq_run("l", 2) != bq_run(".", 2),
          "scripts h / l / . render three different frame streams", total,
          failed);
  {
    tui_host_t host;
    tui_app_t app = make_banquet_app();
    std::string cap;
    host.run_piped(app, ",q", 30, cap);
    bq_fact(cap.size() >= bq_frame_bytes &&
                cap.substr(cap.size() - bq_frame_bytes)
                        .compare(0, 7, "\x1b[2J\x1b[H") == 0 &&
                cap.find("BANQUET closed") != std::string::npos,
            "the piped capture ends in the whole BANQUET goodbye frame", total,
            failed);
    tui_app_t a2 = make_banquet_app();
    std::string f2;
    bq_fact(
        tui_host_t::run_scripted(a2, ",q", 0, f2) == 1,
        "'q' quits on the second key of ,q ( the goodbye frame is the last )",
        total, failed);
  }
  std::printf("banquet facts: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}
// the independent model : the shared rules + its own greedy
struct bq_model_t {
  bq_state_t s{};
  bq_model_t() noexcept { bq_load(s); }
  void step(char k) noexcept { bq_apply_key(s, k); } // rules , no kernel
  static bool bq_m_feud(uintlen_t a, uintlen_t b) noexcept {
    if (a == 8 || b == 8)
      return a != b;
    return (a % 2) != (b % 2) && a / 2 != b / 2;
  }
  std::string digest() const noexcept {
    uintlen_t cols[bq_nobles]{}, count{};
    for (uintlen_t u{}; u < bq_nobles; ++u)
      cols[u] = uintlen_t(-1);
    for (uintlen_t seat{}; seat < bq_nobles; ++seat) {
      const uintlen_t u = s.order[seat];
      bool used[10]{};
      for (uintlen_t v{}; v < bq_nobles; ++v)
        if (cols[v] != uintlen_t(-1) && bq_m_feud(u, v))
          used[cols[v]] = true;
      uintlen_t c{};
      while (used[c])
        ++c;
      cols[u] = c;
      count = c + 1 > count ? c + 1 : count;
    }
    std::string cs;
    for (uintlen_t u{}; u < bq_nobles; ++u)
      cs += char('0' + cols[u]);
    return bq_digest_of(s.cursor, count, s.shifts, cs, count == 3 ? 'W' : 'p');
  }
};

// >= 500 deterministic seeded checks : random key scripts through the
// real app vs the independent greedy model + the frame audit .
inline int run_banquet_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  using namespace banquet_detail;
  uint64_t state = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks = 0, fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 1000;
  const std::string bag = "hl,.><grx";
  for (uintlen_t round{}; round < rounds / 2; ++round) {
    bq_model_t model;
    std::string script;
    for (uintlen_t i = 6 + uintlen_t(bq_next(state) % 25); i--;)
      script += bag[size_t(bq_next(state) % bag.size())];
    std::string frames;
    tui_app_t app = make_banquet_app();
    tui_host_t::run_scripted(app, script, 3, frames);
    for (char k : script)
      model.step(k);
    const char *why = "";
    ++checks;
    if (bq_last_digest(frames) != model.digest() ||
        !bq_audit_frames(frames, uintlen_t(script.size() + 3), why))
      ++fails;
  }
  std::printf("banquet self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(fails);
}

} // namespace banquet_detail

inline int run_banquet() noexcept {
  return banquet_detail::run_banquet_facts() |
         banquet_detail::run_banquet_selffuzz(1200, 0x62616e717565ULL);
}

} // namespace mjz::graph_ns::test_ns

// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : the cmake wrapper
// ( the generated tus/<slug>.cpp ) calls this face over this program 's
// own run entry ( the historical spelling stays ) .
namespace mjz::graph_ns::test_ns {
inline int
run_test_graph_users_tui_idea_comp_agent_f_usage_banquet(int argc,
                                                         char **argv) {
  (void)argc;
  (void)argv;
  return banquet_detail::run_banquet_facts();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_f_banquet_FILE_
