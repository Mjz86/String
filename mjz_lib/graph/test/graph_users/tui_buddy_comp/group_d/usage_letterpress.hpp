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
// usage_letterpress.hpp -- group_d / b2 game 2 : LETTERPRESS , the print
// shop . eight woodblocks hold one glyph each from the six-letter type case
// eginrt ; the compositor sets type ( h/l turn the glyph wheel , j/k block ,
// u/d quoin , a ties a rule cursor->quoin , x cuts the front rule , p flips
// the glyph print vs the numeric print -- both kernel faces ) and EVERY
// step the real dot.hpp kernels print the page : the dot text IS the ink .
// win : the page spells the motto GREETING and every block touches a rule .
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_buddy_comp_group_d_usage_letterpress_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_buddy_comp_group_d_usage_letterpress_FILE_
#include "../../../../dot.hpp"
#include "../../../tui_host.hpp"
namespace mjz::graph_ns::test_ns {
namespace letterpress_detail {
using namespace mjz;
using namespace mjz::graph_ns;
using ltp_rows_t = std::vector<std::vector<uintlen_t>>;
using ltp_sview_t = mjz::bstr_ns::static_string_view_t<version_t{}>;
inline constexpr uintlen_t ltp_blocks = 8,
                           ltp_frame_bytes = uintlen_t(7 + 24 * 81);
inline constexpr char ltp_palette[] = "eginrt";
inline constexpr char ltp_name_lit[] = "card";
inline constexpr char ltp_style_lit[] = "node [shape=box];";
inline ltp_rows_t ltp_initial_rows() noexcept {
  ltp_rows_t r(ltp_blocks);
  r[0] = {1};
  r[1] = {2};
  r[2] = {3};
  r[3] = {4};
  return r;
}
// THE LIVE PRESS : the real dot kernels over the live rows + glyphs .
inline std::string ltp_press(const ltp_rows_t &rows, const std::string &glyphs,
                             bool face) noexcept {
  const auto forest = make_basic_forest<version_t{}>(rows);
  if (face) {
    const auto s = directed_graph_to_dot_styled<version_t{}>(
        forest, glyphs, ltp_sview_t(ltp_name_lit), ltp_sview_t(ltp_style_lit));
    return std::string(s.data(), s.length());
  }
  const auto p = directed_graph_to_dot<version_t{}>(
      forest, ltp_sview_t(ltp_name_lit), ltp_sview_t(ltp_style_lit));
  return std::string(p.data(), p.length());
}
struct ltp_state_t {
  ltp_rows_t rows{ltp_initial_rows()};
  std::string glyphs{"tinrgeng"},
      text{ltp_press(ltp_initial_rows(), "tinrgeng", true)},
      msg{"set the type"};
  uintlen_t cursor{}, target{1}, rules{}, cov{}, bytes{}, obytes{}, steps{};
  bool face{true}, quit{};
  char outcome() const noexcept {
    return (glyphs == "greeting" && cov == 0xFFu) ? 'W' : 'p';
  }
};
inline void ltp_refresh(ltp_state_t &st) noexcept {
  st.rules = 0;
  st.cov = 0;
  for (uintlen_t u{}; u < ltp_blocks; ++u) {
    st.rules += uintlen_t(st.rows[size_t(u)].size());
    if (!st.rows[size_t(u)].empty())
      st.cov |= uintlen_t(1) << u;
    for (uintlen_t c : st.rows[size_t(u)])
      st.cov |= uintlen_t(1) << c;
  }
  st.text = ltp_press(st.rows, st.glyphs, st.face);
  st.bytes = uintlen_t(st.text.size());
  st.obytes = uintlen_t(ltp_press(st.rows, st.glyphs, !st.face).size());
}
// the born-consistent state : a fresh shop still answers the press ( the
// keyless opening frame must show the real rules + byte count ) .
inline ltp_state_t ltp_fresh_state() noexcept {
  ltp_state_t st{};
  ltp_refresh(st);
  return st;
}
inline void ltp_apply_key(ltp_state_t &st, char key) noexcept {
  auto &row = st.rows[size_t(st.cursor)];
  bool have{};
  for (uintlen_t v : row)
    have = have || v == st.target;
  switch (key) {
  case 'j':
  case 'k':
    st.cursor = (st.cursor + ltp_blocks + (key == 'j' ? 1 : -1)) % ltp_blocks;
    st.msg = "the block cursor slides";
    break;
  case 'u':
  case 'd':
    st.target = (st.target + ltp_blocks + (key == 'u' ? 1 : -1)) % ltp_blocks;
    st.msg = "the quoin slides";
    break;
  case 'a':
    if (st.target == st.cursor)
      st.msg = "a rule cannot fold into its own block";
    else if (have)
      st.msg = "that rule is already tied";
    else {
      row.push_back(st.target);
      st.msg = "a new rule is tied";
    }
    break;
  case 'x':
    if (!row.empty()) {
      row.erase(row.begin());
      st.msg = "the front rule is cut";
    } else
      st.msg = "nothing to cut";
    break;
  case 'h':
  case 'l': {
    uintlen_t p{};
    while (ltp_palette[p] != st.glyphs[size_t(st.cursor)])
      ++p;
    st.glyphs[size_t(st.cursor)] =
        ltp_palette[(p + 6 + (key == 'l' ? 1 : -1)) % 6];
    st.msg = "the type turns on the wheel";
    break;
  }
  case 'p':
    st.face = !st.face;
    st.msg =
        st.face ? "the glyph print faces up" : "the numeric print faces up";
    break;
  case 'r':
    st = ltp_fresh_state();
    break;
  case 'q':
    st.quit = true;
    break;
  default:
    st.msg = std::string("the key '") + key + "' is not in the shop";
    break;
  }
  ++st.steps;
  ltp_refresh(st);
}
inline void ltp_pad(std::string &out, std::string t) noexcept {
  for (char &c : t)
    if (c < 32 || c > 126)
      c = '.';
  if (t.size() > 80)
    t.resize(80);
  t.append(80 - t.size(), ' ');
  out += t;
  out += '\n';
}
inline std::string ltp_n(uintlen_t v) noexcept {
  return std::to_string(unsigned(v));
}
inline std::string ltp_digest_of(const ltp_state_t &st) noexcept {
  return "[D] c" + ltp_n(st.cursor) + " t" + ltp_n(st.target) + " w" +
         st.glyphs + " r" + ltp_n(st.rules) + " B" + ltp_n(st.bytes) + " f" +
         (st.face ? "g" : "n") + " s" + ltp_n(st.steps) + " o" +
         std::string(1, st.outcome());
}
inline void ltp_render(const ltp_state_t &st, std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const char pulse[4] = {'|', '/', '-', '\\'};
  std::string title = "LETTERPRESS -- the print shop ";
  title += pulse[st.steps % 4];
  ltp_pad(out, std::string(80, ' ').replace((80 - title.size()) / 2,
                                            title.size(), title));
  ltp_pad(
      out,
      " keys: j/k=block u/d=quoin a=tie x=cut h/l=type p=face r=reset q=quit");
  {
    std::string tray = " tray ";
    for (uintlen_t i{}; i < ltp_blocks; ++i) {
      tray += i == st.cursor ? '>' : ' ';
      tray += char('0' + i);
      tray += '[';
      tray += st.glyphs[size_t(i)];
      tray += ']';
      if (!(st.cov >> i & 1))
        tray += '!';
      tray += ' ';
    }
    ltp_pad(out, tray);
  }
  {
    std::string rl = " rules :";
    for (uintlen_t i{}; i < ltp_blocks; ++i)
      for (uintlen_t c : st.rows[size_t(i)])
        rl += " " + std::string(1, char('0' + i)) + "->" +
              std::string(1, char('0' + c));
    ltp_pad(out, rl);
  }
  ltp_pad(out, " the press ( " + ltp_n(st.bytes) +
                   " bytes of real dot text , 80-col window ) :");
  {
    const std::string &t = st.text;
    uintlen_t pos{};
    for (uintlen_t line{}; line < 5; ++line) {
      const uintlen_t nl = t.find('\n', pos);
      ltp_pad(out, t.substr(pos, nl - pos));
      pos = nl + 1;
    }
  }
  ltp_pad(out, " face " + std::string(st.face ? "g" : "n") +
                   " ( p flips ) -- the glyph print " + ltp_n(st.bytes) +
                   " bytes , the numeric print " + ltp_n(st.obytes) + " bytes");
  ltp_pad(out, " the law: the kernel prints one label; per block then label -> "
               "label; per");
  ltp_pad(out, " rule , row order -- the page below is the kernel 's own text "
               ", verbatim .");
  ltp_pad(out, " the motto: GREETING -- spell it with the wheel + ink every "
               "block into a rule .");
  ltp_pad(out, st.outcome() == 'W' ? " THE CARD IS CUT -- the motto prints and "
                                     "every block touches a rule"
                                   : " note: " + st.msg);
  ltp_pad(out, ltp_digest_of(st));
  while (out.size() < ltp_frame_bytes)
    ltp_pad(out, "");
  out.resize(ltp_frame_bytes);
}
} // namespace letterpress_detail

inline tui_app_t make_letterpress_app() noexcept {
  letterpress_detail::ltp_state_t st = letterpress_detail::ltp_fresh_state();
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char k : io)
      letterpress_detail::ltp_apply_key(st, k);
    letterpress_detail::ltp_render(st, io);
    if (st.quit) {
      const std::string b = "LETTERPRESS closed -- the shop goes dark";
      io.replace(
          uintlen_t(7), 80,
          std::string(80, ' ').replace((80 - b.size()) / 2, b.size(), b));
      return false;
    }
    return true;
  };
  return app;
}

namespace letterpress_detail {
inline int ltp_fact(bool ok, const char *d, int &total, int &failed) {
  ++total;
  std::printf("letterpress: %s ... %s\n", d, ok ? "PASS" : "FAIL");
  if (!ok)
    ++failed;
  return ok ? 0 : 1;
}
inline bool ltp_audit(const std::string &fr, uintlen_t expect,
                      const char *&why) noexcept {
  why = "";
  if (fr.size() % ltp_frame_bytes || fr.size() / ltp_frame_bytes != expect) {
    why = "frame count mismatch";
    return false;
  }
  for (uintlen_t f{}; f < fr.size() / ltp_frame_bytes; ++f) {
    const std::string o = fr.substr(f * ltp_frame_bytes, ltp_frame_bytes);
    if (o.compare(0, 7, "\x1b[2J\x1b[H")) {
      why = "a frame misses the clear-screen lead";
      return false;
    }
    for (uintlen_t i = 7; i < o.size(); ++i) {
      const uintlen_t b = uintlen_t(static_cast<unsigned char>(o[i]));
      if (b == 0x1bu || (b < 0x20u && b != '\n')) {
        why = "a stray byte";
        return false;
      }
    }
    for (uintlen_t r{}; r < 24; ++r)
      if (o[7 + r * 81 + 80] != '\n') {
        why = "a line is not 80 columns";
        return false;
      }
  }
  return true;
}
inline std::string ltp_last_digest(const std::string &fr) noexcept {
  if (fr.size() < ltp_frame_bytes)
    return "";
  const std::string last = fr.substr(fr.size() - ltp_frame_bytes);
  const uintlen_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  std::string out = last.substr(hit, last.find('\n', hit) - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}
inline void ltp_sf(const char *script, uintlen_t settle,
                   const std::string &want, const char *d, int &t,
                   int &f) noexcept {
  tui_app_t app = make_letterpress_app();
  std::string fr;
  tui_host_t::run_scripted(app, script, settle, fr);
  ltp_fact(ltp_last_digest(fr) == want, d, t, f);
}
// THE INDEPENDENT MODEL : the page built by hand -- header , 12 spaces +
// style , 12 spaces + label; per block , 12 spaces + label -> label; per
// rule , 64 spaces + }; -- no format machinery , no views , no tuples .
inline std::string ltp_model_dot(const ltp_rows_t &rows,
                                 const std::string &labels,
                                 const std::string &name,
                                 const std::string &style) noexcept {
  std::string t = "digraph " + name + " {\n";
  t += std::string(12, ' ') + style + "\n" + std::string(12, ' ');
  for (uintlen_t i{}; i < rows.size(); ++i) {
    t += labels[size_t(i)];
    t += ';';
  }
  t += "\n" + std::string(12, ' ');
  for (uintlen_t i{}; i < rows.size(); ++i)
    for (uintlen_t c : rows[size_t(i)]) {
      t += labels[size_t(i)];
      t += " -> ";
      t += labels[size_t(c)];
      t += ';';
    }
  t += "\n" + std::string(64, ' ') + "};";
  return t;
}
inline int run_letterpress_facts() noexcept {
  int total = 0, failed = 0;
  {
    ltp_rows_t r(3);
    r[0] = {1};
    r[1] = {2};
    const auto forest = make_basic_forest<version_t{}>(r);
    const auto s = directed_graph_to_dot_styled<version_t{}>(
        forest, std::string("abc"), ltp_sview_t("T"), ltp_sview_t("S"));
    ltp_fact(std::string(s.data(), s.length()) ==
                 ltp_model_dot(r, "abc", "T", "S"),
             "the exact page : the styled kernel prints the modeled text word "
             "for word",
             total, failed);
    r[0] = {1, 1};
    const auto d = directed_graph_to_dot_styled<version_t{}>(
        make_basic_forest<version_t{}>(r), std::string("ab"), ltp_sview_t("T"),
        ltp_sview_t(""));
    ltp_fact(std::string(d.data(), d.length()) ==
                     ltp_model_dot(r, "ab", "T", "") &&
                 std::string(d.data(), d.length()).find("a -> b;a -> b;") !=
                     std::string::npos,
             "the doubled rule prints twice + the empty style line holds -- "
             "the edge multiset round-trips",
             total, failed);
    ltp_rows_t e(1);
    const auto one = directed_graph_to_dot_styled<version_t{}>(
        make_basic_forest<version_t{}>(e), std::string("x"), ltp_sview_t("T"),
        ltp_sview_t("S"));
    ltp_fact(std::string(one.data(), one.length()) ==
                 ltp_model_dot(e, "x", "T", "S"),
             "the single block : one label , an empty rules line , the page "
             "still whole",
             total, failed);
    ltp_rows_t g(3);
    g[0] = {2};
    g[2] = {1, 1};
    const auto def =
        directed_graph_to_dot<version_t{}>(make_basic_forest<version_t{}>(g));
    const auto iota = directed_graph_to_dot_styled<version_t{}>(
        make_basic_forest<version_t{}>(g), std::views::iota(uintlen_t()));
    const std::string dt(def.data(), def.length()),
        it(iota.data(), iota.length());
    ltp_fact(dt == it && dt.find("digraph G {") == 0 &&
                 dt.find("fillcolor=lightblue") != std::string::npos,
             "the plain face delegates : numeric labels == the styled face "
             "over iota , defaults G + lightblue",
             total, failed);
  }
  {
    ltp_rows_t r(4);
    r[0] = {1, 2};
    r[2] = {3};
    r[3] = {3, 0};
    const std::string txt = ltp_press(r, "wxyz", true);
    const uintlen_t l1 = txt.find('\n'), l2 = txt.find('\n', l1 + 1),
                    l3 = txt.find('\n', l2 + 1);
    const uintlen_t l4 = txt.find('\n', l3 + 1);
    const std::string decls = txt.substr(l2 + 13, l3 - l2 - 13),
                      edges = txt.substr(l3 + 13, l4 - l3 - 13);
    bool ok =
        decls == "w;x;y;z;" && edges == "w -> x;w -> y;y -> z;z -> z;z -> w;";
    ltp_fact(ok,
             "the page parses back : the label block + the rule block "
             "round-trip the rows",
             total, failed);
    const std::string num = ltp_press(r, "wxyz", false);
    const uintlen_t m1 = num.find('\n'), m2 = num.find('\n', m1 + 1),
                    m3 = num.find('\n', m2 + 1);
    const uintlen_t m4 = num.find('\n', m3 + 1);
    const std::string ndecls = num.substr(m2 + 13, m3 - m2 - 13),
                      nedges = num.substr(m3 + 13, m4 - m3 - 13);
    ltp_fact(ndecls == "0;1;2;3;" &&
                 nedges == "0 -> 1;0 -> 2;2 -> 3;3 -> 3;3 -> 0;",
             "the numeric face : the plain kernel labels every block with its "
             "own index",
             total, failed);
  }
  ltp_sf("", 1, "[D] c0 t1 wtinrgeng r4 B181 fg s0 op",
         "the opening page : four rules , 181 bytes , blocks 5-7 still outside "
         "the verse",
         total, failed);
  ltp_sf("h", 0, "[D] c0 t1 wrinrgeng r4 B181 fg s1 op",
         "one h : block 0 turns t->r on the wheel , the page re-inks", total,
         failed);
  ltp_sf("p", 0, "[D] c0 t1 wtinrgeng r4 B181 fn s1 op",
         "one p : the numeric print faces up , the byte count holds ( 1-char "
         "labels )",
         total, failed);
  ltp_sf("lljlljhhhjlljhhjllkuuuuajuajua", 0,
         "[D] c6 t7 wgreeting r7 B202 fg s30 oW",
         "THE WIN : the 30-key script spells the motto + inks blocks 5-7 into "
         "the verse",
         total, failed);
  {
    tui_app_t app = make_letterpress_app();
    std::string a, b;
    tui_host_t::run_scripted(app, "jj", 0, a);
    tui_host_t::run_scripted(app, "r", 0, b);
    ltp_fact(ltp_last_digest(b) == "[D] c0 t1 wtinrgeng r4 B181 fg s1 op",
             "'r' restores the opening page ( one key in )", total, failed);
  }
  {
    tui_app_t app = make_letterpress_app();
    std::string f, cap, none;
    const uintlen_t steps = tui_host_t::run_scripted(app, "hq", 0, f);
    ltp_fact(steps == 1 && f.size() == ltp_frame_bytes &&
                 f.find("LETTERPRESS closed") == std::string::npos,
             "'hq' : the scripted face appends only the 'h' frame", total,
             failed);
    tui_host_t host;
    tui_app_t a2 = make_letterpress_app();
    host.run_piped(a2, "hq", 30, cap);
    ltp_fact(cap.find("LETTERPRESS closed") != std::string::npos,
             "the piped face carries the goodbye frame", total, failed);
    tui_app_t a3 = make_letterpress_app();
    ltp_fact(tui_host_t::run_scripted(a3, "q", 0, none) == 0 && none.empty(),
             "the fresh-app lone 'q' : 0 steps , EMPTY frames", total, failed);
  }
  {
    ltp_state_t st{};
    ltp_rows_t keep = st.rows;
    const std::string kg = st.glyphs;
    ltp_apply_key(st, 'a');
    ltp_apply_key(st, 'p');
    ltp_fact(keep == st.rows && kg == st.glyphs && st.text.size() == st.bytes,
             "the inputs stay untouched : rows + glyphs read the same after "
             "the press",
             total, failed);
    tui_app_t a = make_letterpress_app(), b = make_letterpress_app();
    std::string fa, fb;
    tui_host_t::run_scripted(a, "jahlpxar", 2, fa);
    tui_host_t::run_scripted(b, "jahlpxar", 2, fb);
    const char *why = "";
    ltp_fact(fa == fb && ltp_audit(fa, 10, why),
             "determinism + THE FRAME AUDIT : 8 keys + 2 settles , 10 clean "
             "frames twice",
             total, failed);
  }
  std::printf("letterpress facts: %d facts, %d failed\n", total, failed);
  return failed ? 1 : 0;
}
inline uint64_t ltp_next(uint64_t &s) noexcept {
  uint64_t z = (s = s * 6364136223846793005ULL + 1442695040888963407ULL);
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  return z ^ (z >> 31);
}
// >= 500 checks : random formes -- ( A ) the styled kernel vs the hand-built
// model byte for byte , ( B ) the plain page parsed back : the label block
// + the rule block round-trip the rows , ( C ) the plain face == the styled
// face over iota ( the delegation ) , all over the default-args path too .
inline int run_letterpress_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  uint64_t s = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks = 0, fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 1000;
  for (uintlen_t r{}; r < rounds; ++r) {
    const uintlen_t n = 2 + uintlen_t(ltp_next(s) % 7);
    ltp_rows_t rows(n);
    std::string glyphs;
    for (uintlen_t u{}; u < n; ++u) {
      glyphs += char('a' + ltp_next(s) % 5);
      for (uintlen_t a{}, k = uintlen_t(ltp_next(s) % 4); a < k; ++a)
        rows[size_t(u)].push_back(uintlen_t(ltp_next(s) % n));
    }
    ++checks;
    if (ltp_press(rows, glyphs, true) !=
        ltp_model_dot(rows, glyphs, ltp_name_lit, ltp_style_lit))
      ++fails;
    const std::string num = ltp_press(rows, glyphs, false);
    std::string digits;
    for (uintlen_t u{}; u < n; ++u)
      digits += char('0' + u);
    ++checks;
    if (num != ltp_model_dot(rows, digits, ltp_name_lit, ltp_style_lit))
      ++fails;
    const auto forest = make_basic_forest<version_t{}>(rows);
    const auto dv = directed_graph_to_dot<version_t{}>(forest);
    const auto sv = directed_graph_to_dot_styled<version_t{}>(
        forest, std::views::iota(uintlen_t()));
    ++checks;
    if (std::string(dv.data(), dv.length()) !=
        std::string(sv.data(), sv.length()))
      ++fails;
    const uintlen_t p1 = num.find('\n'), p2 = num.find('\n', p1 + 1),
                    p3 = num.find('\n', p2 + 1);
    const uintlen_t p4 = num.find('\n', p3 + 1);
    const std::string decls = num.substr(p2 + 13, p3 - p2 - 13),
                      edges = num.substr(p3 + 13, p4 - p3 - 13);
    ++checks;
    bool ok = decls == [&] {
      std::string d;
      for (uintlen_t u{}; u < n; ++u) {
        d += char('0' + u);
        d += ';';
      }
      return d;
    }();
    std::string want;
    for (uintlen_t u{}; u < n; ++u)
      for (uintlen_t c : rows[size_t(u)]) {
        want += char('0' + u);
        want += " -> ";
        want += char('0' + c);
        want += ';';
      }
    ok = ok && edges == want;
    if (!ok)
      ++fails;
  }
  std::printf("letterpress self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(fails);
}
} // namespace letterpress_detail

inline int run_letterpress() noexcept {
  return letterpress_detail::run_letterpress_facts() |
         letterpress_detail::run_letterpress_selffuzz(250, 0x6c657431ULL);
}

} // namespace mjz::graph_ns::test_ns

namespace mjz::graph_ns::test_ns {
inline int
run_test_graph_users_tui_buddy_comp_group_d_usage_letterpress(int argc,
                                                              char **argv) {
  (void)argc;
  (void)argv;
  return letterpress_detail::run_letterpress_facts();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_buddy_comp_group_d_usage_letterpress_FILE_
