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
// usage_choir.hpp -- AGENT E / project 1 : CHOIR , the quarrelsome loft
// console . twelve singers , a struck quarrel bars two singers from the
// same voice section ; EVERY step re-runs the lib greedy coloring
// ( color_graph_greedy_by_order ) over the live quarrel CSR .
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_e_choir_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_e_choir_FILE_
#include "../../../../color.hpp"
#include "../../../tui_host.hpp"
#include <cstdio>
#include <string>
#include <vector>

namespace mjz::graph_ns::test_ns {
namespace choir_detail {
using namespace mjz;
using namespace mjz::graph_ns;

inline constexpr uintlen_t ech_nodes = 12;
inline constexpr uintlen_t ech_frame_bytes = uintlen_t(7 + 24 * 81);
inline const char *const ech_modes[4] = {"rank", "reverse", "weave", "spread"};
inline constexpr uintlen_t ech_orders[4][12] = {
    {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11},
    {11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0},
    {0, 6, 1, 7, 2, 8, 3, 9, 4, 10, 5, 11},
    {0, 2, 4, 6, 8, 10, 1, 3, 5, 7, 9, 11}};
inline char ech_id(uintlen_t i) noexcept {
  return char(i < 10 ? '0' + int(i) : 'A' + int(i) - 10);
}
inline std::vector<uintlen_t> ech_order(uintlen_t mode) noexcept {
  return std::vector<uintlen_t>(ech_orders[mode & 3],
                                ech_orders[mode & 3] + 12);
}
// THE LIVE KERNEL : the fresh greedy coloring over the live quarrels .
inline auto ech_price(const uint8_t q[ech_nodes][ech_nodes],
                      uintlen_t mode) noexcept {
  std::vector<std::vector<uintlen_t>> rows(ech_nodes);
  for (uintlen_t u{}; u < ech_nodes; ++u)
    for (uintlen_t v{}; v < ech_nodes; ++v)
      if (q[u][v])
        rows[u].push_back(v);
  return color_graph_greedy_by_order<version_t{}>(
      make_basic_forest<version_t{}>(rows), ech_order(mode));
}

struct ech_state_t {
  uint8_t q[ech_nodes][ech_nodes]{};
  uintlen_t cursor{}, partner{2}, mode{}, tick{};
  bool quit{false};
  std::string msg{"settle one quarrel and the loft sings in two stands"};
};
inline void ech_load(ech_state_t &st) noexcept {
  for (auto &row : st.q) // the whole quarrel board wipes clean
    for (auto &e : row)
      e = 0;
  st.cursor = 0, st.partner = 2, st.mode = 0, st.tick = 0;
  st.quit = false;
  st.msg = "settle one quarrel and the loft sings in two stands";
  const uintlen_t p[9][2] = {{0, 1}, {1, 2}, {0, 2}, {2, 3}, {0, 6},
                             {6, 7}, {7, 8}, {8, 9}, {3, 9}};
  for (const auto &e : p) {
    st.q[e[0]][e[1]] = 1;
    st.q[e[1]][e[0]] = 1;
  }
}

inline void ech_apply_key(ech_state_t &st, char key) noexcept {
  uintlen_t *who = nullptr;
  uintlen_t delta{};
  switch (key) {
  case 'h':
  case 'a':
    who = &st.cursor;
    delta = 11;
    break;
  case 'l':
  case 'd':
    who = &st.cursor;
    delta = 1;
    break;
  case 'j':
    who = &st.partner;
    delta = 1;
    break;
  case 'k':
    who = &st.partner;
    delta = 11;
    break;
  case 't': {
    if (st.cursor == st.partner) {
      st.msg = "a singer never quarrels with himself";
      return;
    }
    const uintlen_t a = st.cursor, b = st.partner;
    st.q[a][b] = st.q[b][a] = uint8_t(!st.q[a][b]);
    st.msg = std::string("the quarrel ") + ech_id(a) + "*" + ech_id(b) +
             (st.q[a][b] ? " is struck up" : " is settled");
    return;
  }
  case 'o':
    st.mode = (st.mode + 1) % 4;
    st.msg = std::string("the threading order is ") + ech_modes[st.mode];
    return;
  case 'r':
    ech_load(st);
    return;
  case 'q':
    st.quit = true;
    return;
  default:
    st.msg =
        std::string("the key '") + key + "' is off the loft -- hl jk t o r q";
    return;
  }
  *who = (*who + delta) % 12;
  st.msg = std::string(who == &st.cursor ? "the cursor rests on singer "
                                         : "the partner points at singer ") +
           ech_id(*who);
}

inline void ech_pad(std::string &out, const std::string &text) noexcept {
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

inline std::string ech_digest(const ech_state_t &st, const uintlen_t *colors,
                              uintlen_t count, uintlen_t pairs) noexcept {
  std::string d = std::string("[D] c") + ech_id(st.cursor) + " p" +
                  ech_id(st.partner) + " m" + char('0' + int(st.mode)) + " q" +
                  std::to_string(unsigned(pairs)) + " s" +
                  std::to_string(unsigned(count)) + " f";
  for (uintlen_t i{}; i < ech_nodes; ++i)
    d += char('a' + int(colors[i]));
  return d + " t" + std::to_string(unsigned(st.tick));
}

inline void ech_render(const ech_state_t &st, std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const std::string title = std::string("CHOIR -- the quarrelsome loft ( ") +
                            ech_modes[st.mode] + " )";
  ech_pad(out, std::string(80, ' ').replace((80 - title.size()) / 2,
                                            title.size(), title));
  ech_pad(out,
          " keys: h/l cursor j/k partner t=quarrel o=order r=reset q=quit");
  const auto [colors, count] = ech_price(st.q, st.mode);
  uintlen_t pairs{};
  for (uintlen_t u{}; u < ech_nodes; ++u)
    for (uintlen_t v = u + 1; v < ech_nodes; ++v)
      pairs += st.q[u][v];
  for (uintlen_t row{}; row < 2; ++row) { // the two stands of six singers
    std::string line = row ? " low " : " top ";
    for (uintlen_t c{}; c < 6; ++c) {
      const uintlen_t n = row * 6 + c;
      line += std::string(" ") + (st.cursor == n ? '[' : ' ') + ech_id(n) +
              (st.partner == n ? '>' : (st.cursor == n ? ']' : ' ')) +
              ((n != st.cursor && st.q[n][st.cursor]) ? '*' : ':') +
              char('a' + int(colors[n]));
    }
    ech_pad(out, line);
  }
  ech_pad(out, " * marks the cursor 's quarrels ; the letter is the section .");
  ech_pad(out, " CHOIR hud: sections " + std::to_string(unsigned(count)) +
                   " | quarrels " + std::to_string(unsigned(pairs)) +
                   " | order " + ech_modes[st.mode] +
                   " | kernel color_graph_greedy_by_order");
  ech_pad(out, count <= 2
                   ? " THE LOFT SINGS IN TWO STANDS -- two sections carry it"
                   : " the choirmaster wants two stands -- now " +
                         std::to_string(unsigned(count)) + " sections");
  ech_pad(out, " note: " + st.msg);
  ech_pad(out, ech_digest(st, colors.data(), count, pairs));
  while (out.size() < ech_frame_bytes)
    ech_pad(out, "");
  out.resize(ech_frame_bytes);
}

inline bool ech_audit_frames(const std::string &frames, uintlen_t expect,
                             const char *&why) noexcept {
  why = "";
  if (frames.size() % ech_frame_bytes != 0 ||
      frames.size() / ech_frame_bytes != expect) {
    why = "the stream is not the expected whole 24x80 frames";
    return false;
  }
  for (uintlen_t f{}, count = frames.size() / ech_frame_bytes; f < count; ++f) {
    const uintlen_t base = f * ech_frame_bytes;
    if (frames.compare(base, 7, "\x1b[2J\x1b[H") != 0) {
      why = "a frame misses the clear-screen lead";
      return false;
    }
    for (uintlen_t i = 7; i < ech_frame_bytes; ++i) {
      const uintlen_t b =
          uintlen_t(static_cast<unsigned char>(frames[base + i]));
      if (b == 0x1bu || (b < 0x20u && b != uintlen_t('\n'))) {
        why = "a stray escape or control byte";
        return false;
      }
    }
    for (uintlen_t r{}; r < 24; ++r)
      if (frames[base + 7 + r * 81 + 80] != '\n') {
        why = "a line is not 80 columns";
        return false;
      }
  }
  return true;
}

inline std::string ech_last_digest(const std::string &frames) noexcept {
  if (frames.size() < ech_frame_bytes)
    return "";
  const std::string last = frames.substr(frames.size() - ech_frame_bytes);
  const uintlen_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  std::string out = last.substr(hit, last.find('\n', hit) - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}

inline uint64_t ech_next(uint64_t &state) noexcept {
  state = state * 6364136223846793005ULL + 1442695040888963407ULL;
  return state ^ (state >> 29);
}

} // namespace choir_detail

// the app face : the closure 's captures ARE the loft state .
inline tui_app_t make_choir_app() noexcept {
  choir_detail::ech_state_t st{};
  choir_detail::ech_load(st);
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      choir_detail::ech_apply_key(st, key);
    ++st.tick;
    choir_detail::ech_render(st, io);
    if (st.quit) {
      const std::string bye_title = "CHOIR closed -- the loft falls silent";
      const std::string bye_line = std::string(80, ' ').replace(
          (80 - bye_title.size()) / 2, bye_title.size(), bye_title);
      io.replace(uintlen_t(7), 80, bye_line);
      return false;
    }
    return true;
  };
  return app;
}

namespace choir_detail {

inline int ech_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  if (!ok)
    ++failed;
  std::printf("choir: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  return ok ? 0 : 1;
}
inline std::string ech_play(const char *script, uintlen_t settle) noexcept {
  tui_app_t app = make_choir_app();
  std::string f;
  tui_host_t::run_scripted(app, script, settle, f);
  return f.size() < ech_frame_bytes ? f : f.substr(f.size() - ech_frame_bytes);
}

inline int run_choir_facts() noexcept {
  int total = 0, failed = 0;
  {
    uint8_t z[ech_nodes][ech_nodes]{};
    const auto [c0, n0] = ech_price(z, 0);
    bool ok = n0 == 1;
    for (uintlen_t i{}; i < ech_nodes; ++i)
      ok = ok && c0[i] == 0;
    for (uintlen_t u{}; u < 4; ++u)
      for (uintlen_t v{}; v < 4; ++v)
        if (u != v)
          z[u][v] = 1;
    const auto [c4, n4] = ech_price(z, 0);
    uint8_t y[ech_nodes][ech_nodes]{};
    const uintlen_t ring[5] = {0, 1, 2, 3, 4};
    for (uintlen_t i{}; i < 5; ++i)
      y[ring[i]][ring[(i + 1) % 5]] = y[ring[(i + 1) % 5]][ring[i]] = 1;
    const auto [c5, n5] = ech_price(y, 0);
    ech_fact(ok && n4 == 4 && n5 == 3 && c5[4] == 2,
             "the pins : empty loft 1 stand , K4 4 , the odd ring 0 1 0 1 2",
             total, failed);
  }
  { // the crown : the same quarrels , two threading orders , 2 vs 4 stands
    std::vector<std::vector<uintlen_t>> rows(8);
    for (uintlen_t i{}; i < 4; ++i)
      for (uintlen_t j{}; j < 4; ++j)
        if (i != j) {
          rows[i].push_back(j + 4);
          rows[j + 4].push_back(i);
        }
    const auto forest = make_basic_forest<version_t{}>(rows);
    const uintlen_t nat[8] = {0, 1, 2, 3, 4, 5, 6, 7},
                    wev[8] = {4, 0, 5, 1, 6, 2, 7, 3};
    const auto cn = color_graph_greedy_by_order<version_t{}>(
        forest, std::vector<uintlen_t>(nat, nat + 8));
    const auto cw = color_graph_greedy_by_order<version_t{}>(
        forest, std::vector<uintlen_t>(wev, wev + 8));
    ech_fact(cn.second == 2 && cw.second == 4,
             "the crown law : rank threads 2 stands , the weave 4", total,
             failed);
  }
  {
    ech_fact(ech_last_digest(ech_play("", 1)) ==
                 "[D] c0 p2 m0 q9 s3 fabcaaababcaa t1",
             "the opening loft : 9 quarrels , 3 stands under rank", total,
             failed);
  }
  {
    const std::string f = ech_play("t", 0);
    ech_fact(ech_last_digest(f) == "[D] c0 p2 m0 q8 s2 fababaababaaa t1",
             "one settled quarrel and the loft sings in two stands", total,
             failed);
    ech_fact(f.find("CHOIR hud: sections 2") != std::string::npos,
             "the settled loft carries the two-stand hud", total, failed);
  }
  {
    ech_fact(ech_last_digest(ech_play("ooo", 0)) ==
                 "[D] c0 p2 m3 q9 s3 facbaaabcabaa t3",
             "the spread order re-prices the same quarrels", total, failed);
  }
  {
    tui_app_t a = make_choir_app(), b = make_choir_app();
    std::string fa, fb;
    tui_host_t::run_scripted(a, "togo", 2, fa);
    tui_host_t::run_scripted(b, "togo", 2, fb);
    const char *why = "";
    ech_fact(fa == fb && ech_audit_frames(fa, 6, why),
             "the same script twice renders byte-identical clean frames", total,
             failed);
  }
  {
    tui_app_t a = make_choir_app(), b = make_choir_app(), c = make_choir_app();
    std::string fa, fb, fc;
    tui_host_t::run_scripted(a, "tohotjlkgo", 2, fa);
    tui_host_t::run_scripted(b, "h", 2, fb);
    tui_host_t::run_scripted(c, "o", 2, fc);
    const char *why = "";
    ech_fact(ech_audit_frames(fa, 12, why) && fa != fb && fb != fc && fc != fa,
             "THE FRAME AUDIT : the 10-key play is clean , scripts differ",
             total, failed);
  }
  {
    tui_host_t host;
    tui_app_t app = make_choir_app();
    std::string cap;
    host.run_piped(app, "tq", 30, cap);
    tui_app_t app2 = make_choir_app();
    std::string f2;
    const uintlen_t steps = tui_host_t::run_scripted(app2, "tq", 0, f2);
    ech_fact(cap.size() >= ech_frame_bytes &&
                 cap.find("CHOIR closed") != std::string::npos && steps == 1,
             "the piped goodbye and the quit step count", total, failed);
  }
  {
    tui_app_t app = make_choir_app();
    std::string f;
    tui_host_t::run_scripted(app, "thl", 0, f);
    tui_host_t::run_scripted(app, "r", 0, f);
    ech_fact(ech_last_digest(f) == "[D] c0 p2 m0 q9 s3 fabcaaababcaa t1",
             "'r' after three keys restores the opening loft", total, failed);
  }
  std::printf("choir facts: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}

// the independent greedy oracle ( no lib types , no lib calls ) .
inline uintlen_t ech_oracle(const uint8_t q[ech_nodes][ech_nodes],
                            uintlen_t mode, uintlen_t out[ech_nodes]) noexcept {
  for (uintlen_t i{}; i < ech_nodes; ++i)
    out[i] = uintlen_t(-1);
  uintlen_t count{};
  for (uintlen_t i : ech_order(mode)) {
    bool bad[ech_nodes]{};
    for (uintlen_t j{}; j < ech_nodes; ++j)
      if (q[i][j] && out[j] != uintlen_t(-1))
        bad[out[j]] = true;
    uintlen_t sel{};
    while (sel < count && bad[sel])
      ++sel;
    out[i] = sel;
    if (sel >= count)
      count = sel + 1;
  }
  return count;
}

// >= 500 checks over random key scripts : each play runs the real app ,
// the kernel-derived digest is checked against the oracle re-derivation
// and the frame stream against the 24x80 audit .
inline int run_choir_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  uint64_t state = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks = 0, fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 1000;
  const std::string bag = "hjkladtonmrx.";
  for (uintlen_t r{}; r < rounds; ++r) {
    ech_state_t model;
    ech_load(model);
    std::string script;
    for (uintlen_t i{}, len = uintlen_t(6 + ech_next(state) % 24); i < len; ++i)
      script += bag[uintlen_t(ech_next(state) % bag.size())];
    tui_app_t app = make_choir_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 3, frames);
    for (char k : script) {
      ech_apply_key(model, k);
      ++model.tick;
    }
    for (uintlen_t i{}; i < 3; ++i)
      ++model.tick;
    uintlen_t out[ech_nodes], pp{};
    const uintlen_t ocnt = ech_oracle(model.q, model.mode, out);
    for (uintlen_t u{}; u < ech_nodes; ++u)
      for (uintlen_t v = u + 1; v < ech_nodes; ++v)
        pp += model.q[u][v];
    ++checks;
    if (ech_last_digest(frames) != ech_digest(model, out, ocnt, pp))
      ++fails;
    const char *why = "";
    ++checks;
    if (!ech_audit_frames(frames, uintlen_t(script.size() + 3), why))
      ++fails;
  }
  std::printf("choir self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(fails);
}

} // namespace choir_detail

inline int run_choir() noexcept {
  return choir_detail::run_choir_facts() |
         choir_detail::run_choir_selffuzz(260, 0x43484f49523145ULL);
}

} // namespace mjz::graph_ns::test_ns

// THE NORMALIZED MAIN : run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this own entry .
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_tui_idea_comp_agent_e_usage_choir(int argc,
                                                                  char **argv) {
  (void)argc;
  (void)argv;
  return choir_detail::run_choir_facts();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_e_choir_FILE_
