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
// usage_galley.hpp -- AGENT E / project 2 : GALLEY , the cook 's pass
// board . twelve prep tasks ( nodes ) , an arrow u->v means u must be
// done before v ; EVERY step re-runs the lib kahn toposort
// ( calculate_acyclic_graph_topological_sort_components ) .
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_e_galley_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_e_galley_FILE_
#include "../../../../toposort_acyclic.hpp"
#include "../../../tui_host.hpp"
#include <cstdio>
#include <string>
#include <vector>

namespace mjz::graph_ns::test_ns {
namespace galley_detail {
using namespace mjz;
using namespace mjz::graph_ns;

inline constexpr uintlen_t egl_nodes = 12;
inline constexpr uintlen_t egl_frame_bytes = uintlen_t(7 + 24 * 81);
inline char egl_id(uintlen_t i) noexcept {
  return char(i < 10 ? '0' + int(i) : 'A' + int(i) - 10);
}
// THE LIVE KERNEL : the fresh kahn toposort over the live arrows .
inline auto egl_price(const uint8_t a[egl_nodes][egl_nodes]) noexcept {
  std::vector<std::vector<uintlen_t>> rows(egl_nodes);
  for (uintlen_t u{}; u < egl_nodes; ++u)
    for (uintlen_t v{}; v < egl_nodes; ++v)
      if (a[u][v])
        rows[u].push_back(v);
  return calculate_acyclic_graph_topological_sort_components<version_t{}>(
      make_basic_forest<version_t{}>(rows));
}
inline uintlen_t egl_done_of(const std::vector<uintlen_t> &order) noexcept {
  uintlen_t done{};
  for (uintlen_t x : order)
    done += x != uintlen_t(-1);
  return done;
}

struct egl_state_t {
  uint8_t a[egl_nodes][egl_nodes]{};
  uintlen_t cursor{}, pan{1}, tick{};
  bool quit{false};
  std::string msg{"rewire the bench -- the pass re-orders every beat"};
};
inline void egl_load(egl_state_t &st) noexcept {
  for (auto &row : st.a) // the whole arrow board wipes clean
    for (auto &e : row)
      e = 0;
  st.cursor = 0, st.pan = 1, st.tick = 0;
  st.quit = false;
  st.msg = "rewire the bench -- the pass re-orders every beat";
  const uintlen_t p[6][2] = {{0, 1}, {1, 2}, {2, 3}, {0, 4}, {4, 3}, {5, 6}};
  for (const auto &e : p)
    st.a[e[0]][e[1]] = 1;
}

inline void egl_apply_key(egl_state_t &st, char key) noexcept {
  uintlen_t *who = nullptr;
  uintlen_t delta{};
  switch (key) {
  case 'h':
    who = &st.cursor;
    delta = 11;
    break;
  case 'l':
    who = &st.cursor;
    delta = 1;
    break;
  case 'j':
    who = &st.pan;
    delta = 1;
    break;
  case 'k':
    who = &st.pan;
    delta = 11;
    break;
  case 'a': {
    if (st.cursor == st.pan) {
      st.msg = "a station never precedes itself";
      return;
    }
    st.a[st.cursor][st.pan] = uint8_t(!st.a[st.cursor][st.pan]);
    st.msg =
        std::string("the arrow ") + egl_id(st.cursor) + ">" + egl_id(st.pan) +
        (st.a[st.cursor][st.pan] ? " is struck" : " is struck from the board");
    return;
  }
  case 's': { // the pot inversion : every arrow turns about
    uint8_t t[egl_nodes][egl_nodes]{};
    for (uintlen_t u{}; u < egl_nodes; ++u)
      for (uintlen_t v{}; v < egl_nodes; ++v)
        t[u][v] = st.a[v][u];
    for (uintlen_t u{}; u < egl_nodes; ++u)
      for (uintlen_t v{}; v < egl_nodes; ++v)
        st.a[u][v] = t[u][v];
    st.msg = "the pot is inverted";
    return;
  }
  case 'r':
    egl_load(st);
    return;
  case 'q':
    st.quit = true;
    return;
  default:
    st.msg =
        std::string("the key '") + key + "' is off the bench -- hl jk a s r q";
    return;
  }
  *who = (*who + delta) % 12;
  st.msg = std::string(who == &st.cursor ? "the cursor rests on station "
                                         : "the pan points at station ") +
           egl_id(*who);
}

inline void egl_pad(std::string &out, const std::string &text) noexcept {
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

inline std::string egl_digest(const egl_state_t &st, uintlen_t done,
                              uintlen_t waves, uintlen_t arrows) noexcept {
  return std::string("[D] c") + egl_id(st.cursor) + " n" + egl_id(st.pan) +
         " e" + std::to_string(unsigned(arrows)) + " d" +
         std::to_string(unsigned(done)) + " w" +
         std::to_string(unsigned(waves)) + " b" +
         std::to_string(unsigned(12 - done)) + " t" +
         std::to_string(unsigned(st.tick));
}

inline void egl_render(const egl_state_t &st, std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const std::string title = "GALLEY -- the cook 's pass board";
  egl_pad(out, std::string(80, ' ').replace((80 - title.size()) / 2,
                                            title.size(), title));
  egl_pad(out, " keys: h/l cursor j/k pan a=arrow s=invert r=reset q=quit");
  const auto [order, waves] = egl_price(st.a);
  const uintlen_t done = egl_done_of(order);
  bool onpass[egl_nodes]{};
  for (uintlen_t x : order)
    if (x != uintlen_t(-1))
      onpass[x] = true;
  uintlen_t arrows{}, shown{};
  std::string led;
  for (uintlen_t u{}; u < egl_nodes; ++u)
    for (uintlen_t v{}; v < egl_nodes; ++v)
      if (st.a[u][v]) {
        ++arrows;
        if (shown < 13) {
          led += std::string() + egl_id(u) + ">" + egl_id(v) + " ";
          ++shown;
        }
      }
  for (uintlen_t row{}; row < 2;
       ++row) { // the bench : two rows of six stations
    std::string line = row ? " aft " : " fore ";
    for (uintlen_t c{}; c < 6; ++c) {
      const uintlen_t n = row * 6 + c;
      line += std::string(" ") + (st.cursor == n ? '[' : ' ') + egl_id(n) +
              (onpass[n] ? '.' : 'x') +
              (st.pan == n ? '>' : (st.cursor == n ? ']' : ' '));
    }
    egl_pad(out, line);
  }
  egl_pad(out, " . = on the pass , x = blocked behind a cycle ; the ledger : " +
                   led);
  egl_pad(out, " the pass: waves " + std::to_string(unsigned(waves)) + " -- " +
                   std::to_string(unsigned(done)) + "/12 tasks through");
  egl_pad(out, " GALLEY hud: arrows " + std::to_string(unsigned(arrows)) +
                   " | pass " + std::to_string(unsigned(done)) +
                   "/12 | waves " + std::to_string(unsigned(waves)) +
                   " | blocked " + std::to_string(unsigned(12 - done)) +
                   " | toposort_acyclic");
  egl_pad(out, done == 12 ? " SERVICE UP -- the whole bench passes in order"
                          : " THE GALLEY IS JAMMED -- " +
                                std::to_string(unsigned(12 - done)) +
                                " tasks behind a cycle");
  egl_pad(out,
          " the kernel: calculate_acyclic_graph_topological_sort_components");
  egl_pad(out, " note: " + st.msg);
  egl_pad(out, egl_digest(st, done, waves, arrows));
  while (out.size() < egl_frame_bytes)
    egl_pad(out, "");
  out.resize(egl_frame_bytes);
}

inline bool egl_audit_frames(const std::string &frames, uintlen_t expect,
                             const char *&why) noexcept {
  why = "";
  if (frames.size() % egl_frame_bytes != 0 ||
      frames.size() / egl_frame_bytes != expect) {
    why = "the stream is not the expected whole 24x80 frames";
    return false;
  }
  for (uintlen_t f{}, count = frames.size() / egl_frame_bytes; f < count; ++f) {
    const uintlen_t base = f * egl_frame_bytes;
    if (frames.compare(base, 7, "\x1b[2J\x1b[H") != 0) {
      why = "a frame misses the clear-screen lead";
      return false;
    }
    for (uintlen_t i = 7; i < egl_frame_bytes; ++i) {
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

inline std::string egl_last_digest(const std::string &frames) noexcept {
  if (frames.size() < egl_frame_bytes)
    return "";
  const std::string last = frames.substr(frames.size() - egl_frame_bytes);
  const uintlen_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  std::string out = last.substr(hit, last.find('\n', hit) - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}

inline uint64_t egl_next(uint64_t &state) noexcept {
  state = state * 6364136223846793005ULL + 1442695040888963407ULL;
  return state ^ (state >> 29);
}

} // namespace galley_detail

// the app face : the closure 's captures ARE the bench state .
inline tui_app_t make_galley_app() noexcept {
  galley_detail::egl_state_t st{};
  galley_detail::egl_load(st);
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      galley_detail::egl_apply_key(st, key);
    ++st.tick;
    galley_detail::egl_render(st, io);
    if (st.quit) {
      const std::string bye_title = "GALLEY closed -- the range goes cold";
      const std::string bye_line = std::string(80, ' ').replace(
          (80 - bye_title.size()) / 2, bye_title.size(), bye_title);
      io.replace(uintlen_t(7), 80, bye_line);
      return false;
    }
    return true;
  };
  return app;
}

namespace galley_detail {

inline int egl_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  if (!ok)
    ++failed;
  std::printf("galley: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  return ok ? 0 : 1;
}
inline std::string egl_play(const char *script, uintlen_t settle) noexcept {
  tui_app_t app = make_galley_app();
  std::string f;
  tui_host_t::run_scripted(app, script, settle, f);
  return f.size() < egl_frame_bytes ? f : f.substr(f.size() - egl_frame_bytes);
}

inline int run_galley_facts() noexcept {
  int total = 0, failed = 0;
  {
    uint8_t z[egl_nodes][egl_nodes]{};
    const auto [ord, wav] = egl_price(z);
    const uintlen_t want[12] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11};
    egl_fact(ord == std::vector<uintlen_t>(want, want + 12) && wav == 1 &&
                 egl_done_of(ord) == 12,
             "the empty bench : the whole pass in one wave", total, failed);
  }
  {
    uint8_t z[egl_nodes][egl_nodes]{};
    z[0][1] = z[1][2] = z[2][3] = 1;
    const auto [ord, wav] = egl_price(z);
    const uintlen_t want[12] = {0, 4, 5, 6, 7, 8, 9, 10, 11, 1, 2, 3};
    egl_fact(ord == std::vector<uintlen_t>(want, want + 12) && wav == 4 &&
                 egl_done_of(ord) == 12,
             "the chain 0>1>2>3 rides four waves behind the idle seeds", total,
             failed);
  }
  {
    uint8_t z[egl_nodes][egl_nodes]{};
    z[0][1] = z[1][2] = z[2][0] = 1; // the pot never boils ( a 3-cycle )
    const auto [o3, w3] = egl_price(z);
    uint8_t y[egl_nodes][egl_nodes]{};
    y[0][1] = y[1][0] = y[5][6] = 1; // the pair-loop and its kin
    const auto [o4, w4] = egl_price(y);
    egl_fact(egl_done_of(o3) == 9 && w3 == 1 && o3[9] == uintlen_t(-1) &&
                 egl_done_of(o4) == 10 && w4 == 2,
             "the jam law : the 3-cycle blocks 3 , the 2-cycle only its kin",
             total, failed);
  }
  {
    uint8_t z[egl_nodes][egl_nodes]{};
    z[0][1] = z[0][2] = z[1][3] = z[2][3] = 1;
    const auto [ord, wav] = egl_price(z);
    egl_fact(wav == 3 && ord[9] == 1 && ord[10] == 2 && ord[11] == 3,
             "the diamond : the join waits for both branches ( waves 3 )",
             total, failed);
  }
  {
    egl_fact(egl_last_digest(egl_play("", 1)) == "[D] c0 n1 e6 d12 w4 b0 t1",
             "the opening bench : 6 arrows , 12 through , 4 waves", total,
             failed);
  }
  {
    egl_fact(egl_last_digest(egl_play("a", 0)) == "[D] c0 n1 e5 d12 w3 b0 t1",
             "striking 0>1 shortens the pass to 3 waves", total, failed);
  }
  {
    egl_fact(egl_last_digest(egl_play("s", 0)) == "[D] c0 n1 e6 d12 w4 b0 t1",
             "the pot inversion preserves the counts ( waves 4 )", total,
             failed);
  }
  {
    egl_fact(egl_last_digest(egl_play("lka", 0)) == "[D] c1 n0 e7 d7 w2 b5 t3",
             "the arrow 1>0 jams the galley : 5 tasks blocked", total, failed);
  }
  {
    tui_app_t a = make_galley_app(), b = make_galley_app();
    std::string fa, fb;
    tui_host_t::run_scripted(a, "asak", 2, fa);
    tui_host_t::run_scripted(b, "asak", 2, fb);
    const char *why = "";
    egl_fact(fa == fb && egl_audit_frames(fa, 6, why),
             "the same script twice renders byte-identical clean frames", total,
             failed);
  }
  {
    tui_app_t a = make_galley_app(), b = make_galley_app(),
              c = make_galley_app();
    std::string fa, fb, fc;
    tui_host_t::run_scripted(a, "hjlkaaslkg", 2, fa);
    tui_host_t::run_scripted(b, "a", 2, fb);
    tui_host_t::run_scripted(c, "s", 2, fc);
    const char *why = "";
    egl_fact(egl_audit_frames(fa, 12, why) && fa != fb && fb != fc && fc != fa,
             "THE FRAME AUDIT : the 10-key play is clean , scripts differ",
             total, failed);
  }
  {
    tui_host_t host;
    tui_app_t app = make_galley_app(), app2 = make_galley_app(),
              app3 = make_galley_app();
    std::string cap, f2;
    host.run_piped(app, "aq", 30, cap);
    const uintlen_t steps = tui_host_t::run_scripted(app2, "aq", 0, f2);
    tui_host_t::run_scripted(app3, "las", 0, f2);
    tui_host_t::run_scripted(app3, "r", 0, f2);
    egl_fact(cap.size() >= egl_frame_bytes &&
                 cap.find("GALLEY closed") != std::string::npos && steps == 1 &&
                 egl_last_digest(f2) == "[D] c0 n1 e6 d12 w4 b0 t1",
             "the piped goodbye , the quit step count , the reset", total,
             failed);
  }
  std::printf("galley facts: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}

// the independent kahn oracle ( no lib types , no lib calls ) .
inline std::pair<std::vector<uintlen_t>, uintlen_t>
egl_oracle(const uint8_t a[egl_nodes][egl_nodes]) noexcept {
  std::vector<uintlen_t> indeg(egl_nodes), order, que;
  for (uintlen_t u{}; u < egl_nodes; ++u)
    for (uintlen_t v{}; v < egl_nodes; ++v)
      indeg[v] += a[u][v];
  for (uintlen_t u{}; u < egl_nodes; ++u)
    if (!indeg[u])
      que.push_back(u);
  uintlen_t waves{};
  while (!que.empty()) {
    ++waves;
    const std::vector<uintlen_t> span = que;
    que.clear();
    for (uintlen_t u : span) {
      order.push_back(u);
      for (uintlen_t v{}; v < egl_nodes; ++v)
        if (a[u][v] && --indeg[v] == 0)
          que.push_back(v);
    }
  }
  order.resize(egl_nodes, uintlen_t(-1));
  return {order, waves};
}

// >= 500 checks over random key scripts : each play runs the real app ,
// the kernel-derived digest is checked against the oracle re-derivation
// and the frame stream against the 24x80 audit .
inline int run_galley_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  uint64_t state = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks = 0, fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 1000;
  const std::string bag = "hjklasrnx.";
  for (uintlen_t r{}; r < rounds; ++r) {
    egl_state_t model;
    egl_load(model);
    std::string script;
    for (uintlen_t i{}, len = uintlen_t(6 + egl_next(state) % 24); i < len; ++i)
      script += bag[uintlen_t(egl_next(state) % bag.size())];
    tui_app_t app = make_galley_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 3, frames);
    for (char k : script) {
      egl_apply_key(model, k);
      ++model.tick;
    }
    for (uintlen_t i{}; i < 3; ++i)
      ++model.tick;
    const auto [ord, wav] = egl_oracle(model.a);
    uintlen_t arrows{};
    for (uintlen_t u{}; u < egl_nodes; ++u)
      for (uintlen_t v{}; v < egl_nodes; ++v)
        arrows += model.a[u][v];
    ++checks;
    if (egl_last_digest(frames) !=
        egl_digest(model, egl_done_of(ord), wav, arrows))
      ++fails;
    const char *why = "";
    ++checks;
    if (!egl_audit_frames(frames, uintlen_t(script.size() + 3), why))
      ++fails;
  }
  std::printf("galley self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(fails);
}

} // namespace galley_detail

inline int run_galley() noexcept {
  return galley_detail::run_galley_facts() |
         galley_detail::run_galley_selffuzz(260, 0x47414c4c455931ULL);
}

} // namespace mjz::graph_ns::test_ns

// THE NORMALIZED MAIN : run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this own entry .
namespace mjz::graph_ns::test_ns {
inline int
run_test_graph_users_tui_idea_comp_agent_e_usage_galley(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return galley_detail::run_galley_facts();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_e_galley_FILE_
