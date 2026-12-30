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
// usage_bailiwick.hpp -- group_c / b2 : BAILIWICK , the survey of the marches
// ( idf_frontiers.hpp ) . every step re-runs b1 's
// calculate_dominators_from_entry for the idoms over the live roads , then the
// DF face re-draws every march ( row x = the towers where x 's writ escapes x )
// + the IDF face ( the foyers , 'i' ) . the player walks the cursor ( hjkl ) ,
// issues writs ( 'f' : the frontier lights for good ) , cuts or lays roads (
// n/p + 'x' -- the marches MOVE ) and must light every rebel tower ( lowercase
// ) with the fewest writs . r resets , q quits .
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_buddy_comp_group_c_bailiwick_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_buddy_comp_group_c_bailiwick_FILE_
#include "../../../../dom_dominators.hpp"
#include "../../../../idf_frontiers.hpp"
#include "../../../tui_host.hpp"

namespace mjz::graph_ns::test_ns {
namespace bailiwick_detail {

using namespace mjz;
using namespace mjz::graph_ns;
inline constexpr uintlen_t blw_nodes = 12; // A..L , A the capital
inline constexpr uintlen_t blw_roads = 21;
inline constexpr uintlen_t blw_frame_bytes = uintlen_t(7 + 24 * 81);
// road i : ru->rv , its map glyph cell ( rr , rc ) , rd = laid at open .
inline constexpr uintlen_t blw_ru[blw_roads] = {
    0, 1, 2, 0, 1, 2, 3, 4, 5, 6, 4, 5, 6, 7, 8, 9, 10, 1, 5, 10, 11};
inline constexpr uintlen_t blw_rv[blw_roads] = {
    1, 2, 3, 4, 5, 6, 7, 5, 6, 7, 8, 9, 10, 11, 9, 10, 11, 6, 10, 1, 6};
inline constexpr uintlen_t blw_rr[blw_roads] = {5, 5, 5, 6, 6, 6, 6, 7, 7, 7, 8,
                                                8, 8, 8, 9, 9, 9, 6, 8, 6, 8};
inline constexpr uintlen_t blw_rc[blw_roads] = {10, 22, 34, 5,  17, 29, 41,
                                                10, 22, 34, 5,  17, 29, 41,
                                                10, 22, 34, 23, 23, 24, 24};
inline constexpr bool blw_rd[blw_roads] = {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
                                           1, 1, 1, 1, 1, 1, 0, 0, 0, 0};
inline constexpr uintlen_t blw_cr[blw_nodes] = {5, 5, 5, 5, 7, 7,
                                                7, 7, 9, 9, 9, 9};
inline constexpr uintlen_t blw_cc[blw_nodes] = {4,  16, 28, 40, 4,  16,
                                                28, 40, 4,  16, 28, 40};
// the rebels : the six contested towers ( >= 2 foyers at open ) , bits 5-7 9-11
// .
inline constexpr uintlen_t blw_rebels = uintlen_t(0xEE0u);
// THE LIVE KERNELS : the fresh idom feed ( b1 's focus kernel ) + this game 's
// two faces .
struct blw_survey_t {
  std::vector<uintlen_t> idoms{};
  traversal_result_t<version_t{}> df{}, idf{};
};
inline blw_survey_t blw_survey(const bool *live) noexcept {
  std::vector<std::vector<uintlen_t>> rows(blw_nodes);
  for (uintlen_t i{}; i < blw_roads; ++i)
    if (live[i])
      rows[size_t(blw_ru[i])].push_back(blw_rv[i]);
  const auto succs = make_basic_forest<version_t{}>(rows),
             preds = succs.make_inv();
  blw_survey_t s{};
  s.idoms =
      calculate_dominators_from_entry<version_t{}>(uintlen_t(0), succs, preds);
  s.df = calculate_dominance_frontiers_given_dominators<version_t{}>(s.idoms,
                                                                     preds);
  s.idf = calculate_inverse_dominance_frontiers_given_dominators<version_t{}>(
      s.idoms, preds);
  return s;
}
inline uintlen_t blw_popc(uintlen_t m) noexcept {
  return uintlen_t(__builtin_popcountll(m));
}
inline uintlen_t blw_march_of(const blw_survey_t &s, uintlen_t c) noexcept {
  uintlen_t m{};
  for (uintlen_t y : s.df.get_toes_of(c))
    m |= uintlen_t(1) << y;
  return m;
}
// the greedy par : fewest marches covering the dark rebels ( ties to the
// smallest castle ) .
inline uintlen_t blw_par(const blw_survey_t &s) noexcept {
  uintlen_t want = blw_rebels, par{};
  for (;;) {
    uintlen_t best{}, pick = blw_nodes;
    for (uintlen_t c{}; c < blw_nodes; ++c) {
      const uintlen_t gain = blw_popc(blw_march_of(s, c) & want);
      if (gain > best) {
        best = gain;
        pick = c;
      }
    }
    if (!best)
      return par;
    ++par;
    want &= ~blw_march_of(s, pick);
  }
}
struct blw_state_t {
  uintlen_t cursor{1}, sel{}, writs{}, tick{}, lit{};
  bool live[blw_roads]{}, invrt{}, quit{};
  std::string msg{"issue writs -- light every rebel tower"};
  char outcome() const noexcept {
    return (lit & blw_rebels) == blw_rebels ? 'W' : 'p';
  }
};
inline void blw_load(blw_state_t &st) noexcept {
  st = blw_state_t{};
  for (uintlen_t i{}; i < blw_roads; ++i)
    st.live[i] = blw_rd[i];
}
inline bool blw_move(uintlen_t &v, int d, uintlen_t max) noexcept {
  if ((d < 0 && v >= uintlen_t(-d)) || (d > 0 && v + uintlen_t(d) < max))
    return v = uintlen_t(int(v) + d), true;
  return false;
}
inline void blw_apply_key(blw_state_t &st, char key) noexcept {
  const int d = key == 'l' || key == 'j' || key == 'n' ? 1 : -1;
  switch (key) {
  case 'h':
  case 'l':
    st.msg = blw_move(st.cursor, d, blw_nodes) ? "the cursor walks"
                                               : "the cursor rides the edge";
    return;
  case 'j':
  case 'k':
    st.msg = blw_move(st.cursor, 4 * d, blw_nodes)
                 ? "the cursor walks"
                 : "the cursor rides the edge";
    return;
  case 'n':
  case 'p':
    st.msg = blw_move(st.sel, d, blw_roads) ? "the road hand moves"
                                            : "the road roster 's end";
    return;
  case 'x':
    st.live[st.sel] = !st.live[st.sel],
    st.msg = st.live[st.sel] ? "LAID -- the marches move"
                             : "CUT -- the road is dust";
    return;
  case 'f': {
    if (st.outcome() == 'W') {
      st.msg = "the realm is surveyed -- 'r' resets";
      return;
    }
    const uintlen_t m = blw_march_of(blw_survey(st.live), st.cursor);
    ++st.writs, st.lit |= m;
    st.msg = m ? std::string("WRIT -- castle ") + char('A' + st.cursor) +
                     " lights its march"
               : std::string("the writ of ") + char('A' + st.cursor) +
                     " escapes nothing";
    if (st.outcome() == 'W')
      st.msg = "THE REALM IS SURVEYED";
    return;
  }
  case 'i':
    st.invrt = !st.invrt;
    st.msg =
        st.invrt ? "the foyers pane ( the inverse face )" : "the march pane";
    return;
  case 'r':
    blw_load(st);
    return;
  case 'q':
    st.quit = true;
    return;
  default:
    st.msg = std::string("the key '") + key + "' is not in the realm";
    return;
  }
}
inline void blw_pad(std::string &out, const std::string &text) noexcept {
  std::string line = text;
  for (char &ch : line)
    if (ch < 32 || ch > 126)
      ch = '.';
  if (line.size() > 80)
    line.resize(80);
  (out += line.append(80 - line.size(), ' ')) += '\n';
}
inline char blw_rglyph(uintlen_t i) noexcept {
  return char(i < 10 ? '0' + i : 'a' + i - 10);
}
inline void blw_render(const blw_state_t &st, std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const blw_survey_t s = blw_survey(st.live);
  const uintlen_t march = blw_march_of(s, st.cursor);
  uintlen_t edges{}, nlive{};
  for (uintlen_t x{}; x < blw_nodes; ++x)
    edges += blw_popc(blw_march_of(s, x));
  for (uintlen_t i{}; i < blw_roads; ++i)
    nlive += st.live[i] ? 1 : 0;
  const uintlen_t par = blw_par(s), litr = blw_popc(st.lit & blw_rebels);
  blw_pad(out, std::string(80, ' ').replace(
                   21, 38, "BAILIWICK -- the survey of the marches"));
  blw_pad(out, "");
  blw_pad(out, " keys: h/j/k/l cursor f writ n/p road x cut/lay i foyers r "
               "reset q quit");
  blw_pad(out, "");
  char b[96]; // the realm map : castles + road glyphs , the live march lighting
  std::string map[5];
  for (auto &line : map)
    line = std::string(80, ' ');
  for (uintlen_t i{}; i < blw_roads; ++i) {
    const uintlen_t r = blw_rr[i] - 5, cc = blw_rc[i];
    map[r][cc] = st.live[i] ? blw_rglyph(i) : '.';
    if (i == st.sel) {
      map[r][cc - 1] = '<';
      map[r][cc + 1] = '>';
    }
  }
  for (uintlen_t x{}; x < blw_nodes; ++x) {
    const uintlen_t r = blw_cr[x] - 5, cc = blw_cc[x];
    const bool reb = (blw_rebels >> x) & 1;
    map[r][cc] = char(reb ? 'a' + x : 'A' + x);
    map[r][cc + 1] =
        (march >> x) & 1 ? '#' : ((st.lit >> x) & 1 ? '*' : (reb ? '!' : ' '));
    if (x == st.cursor) {
      map[r][cc - 1] = '[';
      map[r][cc + 2] = ']';
    }
  }
  for (auto &line : map)
    blw_pad(out, line);
  blw_pad(out, " == cursor , # the march , * writ-lit , ! dark rebel , lc = "
               "rebels , <> road hand");
  blw_pad(out,
          std::string(" the road hand: ") + blw_rglyph(st.sel) + " " +
              char('A' + blw_ru[st.sel]) + ">" + char('A' + blw_rv[st.sel]) +
              (st.live[st.sel] ? " live" : " dead") + " -- x cuts or lays");
  blw_pad(out, "");
  { // the live pane : the march or the foyers of the cursor ( raw kernel rows )
    std::string row = st.invrt ? " foyers of " : " march of ";
    row += char('A' + st.cursor), row += st.invrt ? " ( idf ):" : " ( df ):";
    const auto r = (st.invrt ? s.idf : s.df).get_toes_of(st.cursor);
    if (std::ranges::empty(r))
      row += " none";
    for (uintlen_t x : r) {
      row += ' ';
      row += char('A' + x);
    }
    blw_pad(out, row);
  }
  std::snprintf(b, sizeof b,
                " cap A | cur %c | roads %u/21 | marches %u | writs %u | lit "
                "%u/6 | par %u",
                char('A' + st.cursor), unsigned(nlive), unsigned(edges),
                unsigned(st.writs), unsigned(litr), unsigned(par));
  blw_pad(out, b);
  std::snprintf(b, sizeof b, "[D] c%c r%u s%u L%u W%u l%u p%u o%c t%u",
                char('A' + st.cursor), unsigned(st.sel), unsigned(nlive),
                unsigned(edges), unsigned(st.writs), unsigned(litr),
                unsigned(par), st.outcome(), unsigned(st.tick));
  blw_pad(out, b);
  blw_pad(out, "");
  if (st.outcome() == 'W')
    blw_pad(out, " THE REALM IS SURVEYED -- every rebel tower stands lit");
  else
    blw_pad(out, " note: " + st.msg);
  while (out.size() < blw_frame_bytes)
    blw_pad(out, "");
  out.resize(blw_frame_bytes);
}
inline std::string blw_last_digest(const std::string &frames) noexcept {
  if (frames.size() < blw_frame_bytes)
    return "";
  const std::string last =
      frames.substr(frames.size() - blw_frame_bytes, blw_frame_bytes);
  const uintlen_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  std::string out = last.substr(hit, last.find('\n', hit) - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}
inline uint64_t blw_next(uint64_t &state) noexcept {
  state = state * 6364136223846793005ULL + 1442695040888963407ULL;
  uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  return z ^ (z >> 31);
}

} // namespace bailiwick_detail
// the app face : the closure 's captures ARE the survey state .
inline tui_app_t make_bailiwick_app() noexcept {
  bailiwick_detail::blw_state_t st{};
  bailiwick_detail::blw_load(st);
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      bailiwick_detail::blw_apply_key(st, key);
    ++st.tick;
    bailiwick_detail::blw_render(st, io);
    if (st.quit) {
      io.replace(uintlen_t(7), 80,
                 std::string(80, ' ').replace(32, 16, "BAILIWICK closed"));
      return false;
    }
    return true;
  };
  return app;
}

namespace bailiwick_detail {
inline int blw_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total, failed += ok ? 0 : 1;
  std::printf("bailiwick: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  return ok ? 0 : 1;
}
// a script pin : the last digest must match + EVERY frame audits clean + the
// needle .
inline void blw_pin(const char *desc, const char *script, uintlen_t settle,
                    const char *want, const char *needle, int &total,
                    int &failed) {
  tui_app_t app = make_bailiwick_app();
  std::string frames;
  const std::string scr = script;
  tui_host_t::run_scripted(app, scr, settle, frames);
  bool ok = frames.size() == (scr.size() + settle) * blw_frame_bytes &&
            blw_last_digest(frames) == want &&
            (!needle || frames.find(needle) != std::string::npos);
  for (uintlen_t f = 0; ok && f < scr.size() + settle; ++f) {
    const std::string one = frames.substr(f * blw_frame_bytes, blw_frame_bytes);
    ok = one.compare(0, 7, "\x1b[2J\x1b[H") == 0;
    for (uintlen_t row = 0; ok && row < 24; ++row)
      ok = one[size_t(7 + row * 81 + 80)] == '\n';
    for (uintlen_t i = 7; ok && i < one.size(); ++i)
      ok = !((static_cast<unsigned char>(one[size_t(i)])) == 0x1bu ||
             ((static_cast<unsigned char>(one[size_t(i)])) < 0x20u &&
              one[size_t(i)] != '\n'));
  }
  blw_fact(ok, desc, total, failed);
}
inline bool blw_row_is(const traversal_result_t<version_t{}> &g, uintlen_t x,
                       std::initializer_list<uintlen_t> want) noexcept {
  const auto row = g.get_toes_of(x);
  if (std::ranges::size(row) != want.size())
    return false;
  auto it = want.begin();
  for (uintlen_t y : row)
    if (y != *it++)
      return false;
  return true;
}
inline int run_bailiwick_facts() noexcept {
  int total = 0, failed = 0;
  bool live[blw_roads];
  const auto open = [&](bool *lv) {
    for (uintlen_t i{}; i < blw_roads; ++i)
      lv[i] = blw_rd[i];
  };
  {
    open(live);
    const blw_survey_t s = blw_survey(live);
    const uintlen_t want[12] = {0, 0, 1, 2, 0, 0, 0, 0, 4, 0, 0, 0};
    bool ok = s.idoms.size() == blw_nodes;
    for (uintlen_t i{}; i < blw_nodes; ++i)
      ok = ok && s.idoms[size_t(i)] == want[i];
    blw_fact(ok, "the idom feed ( b1 's kernel ) : A A B C A A A A E A A A",
             total, failed);
    blw_fact(blw_row_is(s.df, 1, {5, 6, 7}) && blw_row_is(s.df, 4, {5, 9}) &&
                 blw_row_is(s.df, 5, {6, 9}) && blw_row_is(s.df, 6, {7, 10}) &&
                 blw_row_is(s.df, 0, {}) && blw_row_is(s.df, 11, {}) &&
                 s.df.edge_count() == 16,
             "the march table : B=FGH C=GH D=H E=FJ F=GJ G=HK H=L I=J J=K K=L "
             ", A + L none , 16 edges",
             total, failed);
    blw_fact(blw_row_is(s.idf, 7, {6, 1, 2, 3}) && blw_par(s) == 4,
             "the foyers of H pop LIFO ( G B C D ) + the greedy par 4 ( writs "
             "B E G H )",
             total, failed);
  }
  {
    open(live), live[18] = true; // the moor road F->K
    const blw_survey_t moor = blw_survey(live);
    open(live), live[0] = false; // cut the crown road A->B
    const blw_survey_t cut = blw_survey(live);
    blw_fact(
        blw_row_is(moor.df, 5, {6, 9, 10}) && moor.df.edge_count() == 17 &&
            blw_par(moor) == 3,
        "laying the moor road F->K : DF(F)=GJK , 17 edges , the par drops to 3",
        total, failed);
    blw_fact(cut.idoms[1] == uintlen_t(-1) && cut.idoms[2] == uintlen_t(-1) &&
                 cut.idoms[3] == uintlen_t(-1) && blw_row_is(cut.df, 1, {2, 5}),
             "cutting A->B : B C D turn orphan ( idom none ) yet orphan B "
             "still marches on C F",
             total, failed);
  }
  blw_pin(
      "the opening frame : 17 roads , 16 march edges , 6 dark rebels , par 4",
      "", 1, "[D] cB r0 s17 L16 W0 l0 p4 op t1", nullptr, total, failed);
  blw_pin("the par-4 survey : writs at B E G H light all six rebels",
          "fjhfllflf", 0, "[D] cH r0 s17 L16 W4 l6 p4 oW t9",
          "THE REALM IS SURVEYED", total, failed);
  blw_pin("the foyers pane ( 'i' ) : H 's foyers in the kernel 's own LIFO row "
          "order",
          "lllllli", 0, "[D] cH r0 s17 L16 W0 l0 p4 op t7", "G B C D", total,
          failed);
  blw_pin("THE FRAME AUDIT : 10 keys ( incl. the empty-writ trap at A ) audit "
          "clean",
          "hfjkllgihl", 0, "[D] cC r0 s17 L16 W1 l0 p4 op t10", nullptr, total,
          failed);
  {
    tui_app_t a = make_bailiwick_app(), b = make_bailiwick_app();
    std::string fa, fb;
    tui_host_t::run_scripted(a, "fxlig.h", 2, fa);
    tui_host_t::run_scripted(b, "fxlig.h", 2, fb);
    blw_fact(fa == fb, "the same script twice renders byte-identical streams",
             total, failed);
  }
  {
    tui_app_t app = make_bailiwick_app(), app2 = make_bailiwick_app(),
              app3 = make_bailiwick_app();
    std::string frames, frames2, capture;
    const uintlen_t steps = tui_host_t::run_scripted(app, "q", 0, frames);
    tui_host_t::run_scripted(app2, "fq", 0, frames2);
    tui_host_t{}.run_piped(app3, "fq", 30, capture);
    blw_fact(steps == 0 && frames.empty() &&
                 frames2.size() == blw_frame_bytes &&
                 capture.find("BAILIWICK closed") != std::string::npos,
             "the fresh app quits on 'q' ( lone q = 0 steps + empty frames , "
             "piped goodbye )",
             total, failed);
  }
  std::printf("bailiwick facts: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}
// THE INDEPENDENT MODEL ( no lib calls ) : the frontier definition over the
// idom chains -- x dom p iff x rides p 's idom chain ( incl p ) , and x is a
// foyer of y iff x dominates a pred of y but is no strict dominator of y .
inline void blw_midf(const std::vector<uintlen_t> &idom,
                     const std::vector<std::vector<uintlen_t>> &rows,
                     std::vector<uint32_t> &idfm,
                     std::vector<uint32_t> &dfm) noexcept {
  const uintlen_t n = uintlen_t(idom.size());
  std::vector<std::vector<uintlen_t>> preds(n);
  for (uintlen_t u{}; u < n; ++u)
    for (uintlen_t v : rows[size_t(u)])
      preds[size_t(v)].push_back(u);
  std::vector<uint32_t> domm(n, 0); // the dom sets straight off the idom chains
  for (uintlen_t v{}; v < n; ++v)
    for (uintlen_t x = v;;) {
      domm[size_t(v)] |= uint32_t(1) << x;
      const uintlen_t up = idom[size_t(x)];
      if (up == x || up == uintlen_t(-1))
        break; // the root or an orphan
      x = up;
    }
  idfm.assign(n, 0), dfm.assign(n, 0);
  for (uintlen_t y{}; y < n; ++y) {
    uint32_t un = 0;
    for (uintlen_t p : preds[size_t(y)])
      un |= domm[size_t(p)];
    idfm[size_t(y)] = un & ~(domm[size_t(y)] & ~uint32_t(uint32_t(1) << y));
    for (uintlen_t x{}; x < n; ++x)
      if (idfm[size_t(y)] >> x & 1)
        dfm[size_t(x)] |= uint32_t(1) << y;
  }
}
// >= 500 checks : random digraphs ( self loops + duplicate arcs + orphans
// welcome )
// -- the DF rows vs the model ( + the ascending-row law ) + the IDF rows .
inline int run_bailiwick_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  uint64_t state = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks{}, fails{};
  const uintlen_t rounds = iters ? uintlen_t(iters) : 260;
  for (uintlen_t round{}; round < rounds; ++round) {
    const uintlen_t n = 4 + uintlen_t(blw_next(state) % 9);
    std::vector<std::vector<uintlen_t>> rows(n);
    for (uintlen_t u{}; u < n; ++u)
      for (uintlen_t a = uintlen_t(blw_next(state) % 4); a--;)
        rows[size_t(u)].push_back(uintlen_t(blw_next(state) % n));
    const auto succs = make_basic_forest<version_t{}>(rows),
               preds = succs.make_inv();
    const std::vector<uintlen_t> idk =
        calculate_dominators_from_entry<version_t{}>(uintlen_t(0), succs,
                                                     preds);
    std::vector<uint32_t> midf, mdf;
    blw_midf(idk, rows, midf, mdf);
    const traversal_result_t<version_t{}> dfk =
        calculate_dominance_frontiers_given_dominators<version_t{}>(idk, preds);
    ++checks;
    bool rows_ok = dfk.node_count() == n;
    for (uintlen_t x{}; x < n; ++x) {
      uintlen_t mask{};
      int64_t prev = -1;
      for (uintlen_t y : dfk.get_toes_of(x))
        rows_ok = rows_ok && int64_t(y) > prev, prev = int64_t(y),
        mask |= uintlen_t(1) << y;
      rows_ok = rows_ok && mask == mdf[size_t(x)];
    }
    if (!rows_ok) {
      ++fails;
      std::printf("bailiwick FIND: a DF row disagrees with the model\n");
    }
    const traversal_result_t<version_t{}> idfk =
        calculate_inverse_dominance_frontiers_given_dominators<version_t{}>(
            idk, preds);
    ++checks;
    bool sets_ok = idfk.node_count() == n;
    for (uintlen_t y{}; y < n; ++y) {
      uintlen_t mask{};
      for (uintlen_t x : idfk.get_toes_of(y))
        mask |= uintlen_t(1) << x;
      sets_ok = sets_ok && mask == midf[size_t(y)];
    }
    if (!sets_ok) {
      ++fails;
      std::printf("bailiwick FIND: an IDF row disagrees with the model\n");
    }
  }
  std::printf("bailiwick self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(fails);
}
} // namespace bailiwick_detail
inline int run_bailiwick() noexcept {
  return bailiwick_detail::run_bailiwick_facts() |
         bailiwick_detail::run_bailiwick_selffuzz(260, 0x626169c6c931ULL);
}
} // namespace mjz::graph_ns::test_ns
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : the cmake wrapper calls
// this face over the program 's own run entry ( the historical spelling ) .
namespace mjz::graph_ns::test_ns {
inline int
run_test_graph_users_tui_buddy_comp_group_c_usage_bailiwick(int argc,
                                                            char **argv) {
  (void)argc, (void)argv;
  return bailiwick_detail::run_bailiwick_facts();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_buddy_comp_group_c_bailiwick_FILE_
