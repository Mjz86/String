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
// usage_citadel.hpp -- AGENT E / project 4 : CITADEL , the dominion
// keep console . twelve chambers ( nodes ) , one-way passages , every
// approach runs from the gate . EVERY step re-runs the lib lengauer-
// tarjan dominators ( calculate_dominators_from_entry ) over the live
// passage CSR -- who holds the key to whom ( the idom tree ) .
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_e_citadel_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_e_citadel_FILE_
#include "../../../../dom_dominators.hpp"
#include "../../../tui_host.hpp"
#include <cstdio>
#include <string>
#include <vector>

namespace mjz::graph_ns::test_ns {
namespace citadel_detail {
using namespace mjz;
using namespace mjz::graph_ns;

inline constexpr uintlen_t ect_nodes = 12;
inline constexpr uintlen_t ect_frame_bytes = uintlen_t(7 + 24 * 81);
inline char ect_id(uintlen_t i) noexcept {
  return char(i < 10 ? '0' + int(i) : 'A' + int(i) - 10);
}
// THE LIVE KERNEL : the fresh dominator tree from the live gate .
inline std::vector<uintlen_t> ect_price(const uint8_t a[ect_nodes][ect_nodes],
                                        uintlen_t gate) noexcept {
  std::vector<std::vector<uintlen_t>> rows(ect_nodes);
  for (uintlen_t u{}; u < ect_nodes; ++u)
    for (uintlen_t v{}; v < ect_nodes; ++v)
      if (a[u][v])
        rows[u].push_back(v);
  const auto forest = make_basic_forest<version_t{}>(rows);
  return calculate_dominators_from_entry<version_t{}>(gate, forest,
                                                      forest.make_inv());
}
inline uintlen_t ect_depth(const std::vector<uintlen_t> &idom,
                           uintlen_t v) noexcept {
  uintlen_t d{};
  while (d < ect_nodes && idom[v] < ect_nodes && idom[v] != v) {
    v = idom[v];
    ++d;
  }
  return d;
}
inline uintlen_t ect_reached(const std::vector<uintlen_t> &idom) noexcept {
  uintlen_t r{};
  for (uintlen_t x : idom)
    r += x != uintlen_t(-1);
  return r;
}
inline uintlen_t ect_deepest(const std::vector<uintlen_t> &idom) noexcept {
  uintlen_t best{};
  for (uintlen_t v{}; v < ect_nodes; ++v)
    if (idom[v] != uintlen_t(-1) && ect_depth(idom, v) > best)
      best = ect_depth(idom, v);
  return best;
}

struct ect_state_t {
  uint8_t a[ect_nodes][ect_nodes]{};
  uintlen_t cursor{}, target{1}, gate{}, tick{};
  bool quit{false};
  std::string msg{"raise the deep keep -- chain five wards from the gate"};
};
inline void ect_load(ect_state_t &st) noexcept {
  for (auto &row : st.a) // the whole passage board wipes clean
    for (auto &e : row)
      e = 0;
  st.cursor = 0, st.target = 1, st.gate = 0, st.tick = 0;
  st.quit = false;
  st.msg = "raise the deep keep -- chain five wards from the gate";
  const uintlen_t p[6][2] = {{0, 1}, {0, 2}, {1, 3}, {2, 3}, {0, 4}, {4, 5}};
  for (const auto &e : p)
    st.a[e[0]][e[1]] = 1;
}

inline void ect_apply_key(ect_state_t &st, char key) noexcept {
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
    who = &st.target;
    delta = 1;
    break;
  case 'k':
    who = &st.target;
    delta = 11;
    break;
  case 'a': {
    if (st.cursor == st.target) {
      st.msg = "a chamber never leads to itself";
      return;
    }
    st.a[st.cursor][st.target] = uint8_t(!st.a[st.cursor][st.target]);
    st.msg = std::string("the passage ") + ect_id(st.cursor) + ">" +
             ect_id(st.target) +
             (st.a[st.cursor][st.target] ? " is cut" : " is sealed");
    return;
  }
  case 'e':
    st.gate = (st.gate + 1) % 12;
    st.msg = std::string("the gate moves to chamber ") + ect_id(st.gate);
    return;
  case 'r':
    ect_load(st);
    return;
  case 'q':
    st.quit = true;
    return;
  default:
    st.msg =
        std::string("the key '") + key + "' is off the keep -- hl jk a e r q";
    return;
  }
  *who = (*who + delta) % 12;
  st.msg = std::string(who == &st.cursor ? "the cursor rests on chamber "
                                         : "the target points at chamber ") +
           ect_id(*who);
}

inline void ect_pad(std::string &out, const std::string &text) noexcept {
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

inline std::string ect_digest(const ect_state_t &st,
                              const std::vector<uintlen_t> &idom,
                              uintlen_t arrows) noexcept {
  return std::string("[D] c") + ect_id(st.cursor) + " n" + ect_id(st.target) +
         " g" + ect_id(st.gate) + " a" + std::to_string(unsigned(arrows)) +
         " r" + std::to_string(unsigned(ect_reached(idom))) + " d" +
         std::to_string(unsigned(ect_deepest(idom))) + " t" +
         std::to_string(unsigned(st.tick));
}

inline void ect_render(const ect_state_t &st, std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const std::string title = "CITADEL -- the dominion keep";
  ect_pad(out, std::string(80, ' ').replace((80 - title.size()) / 2,
                                            title.size(), title));
  ect_pad(out, " keys: h/l cursor j/k target a=passage e=gate r=reset q=quit");
  const std::vector<uintlen_t> idom = ect_price(st.a, st.gate);
  uintlen_t arrows{}, shown{};
  std::string led;
  for (uintlen_t u{}; u < ect_nodes; ++u)
    for (uintlen_t v{}; v < ect_nodes; ++v)
      if (st.a[u][v]) {
        ++arrows;
        if (shown < 13) {
          led += std::string() + ect_id(u) + ">" + ect_id(v) + " ";
          ++shown;
        }
      }
  for (uintlen_t row{}; row < 2; ++row) { // the two wards of six chambers
    std::string line = row ? " low " : " top ";
    for (uintlen_t c{}; c < 6; ++c) {
      const uintlen_t n = row * 6 + c;
      const char hold = n == st.gate               ? 'G'
                        : idom[n] == uintlen_t(-1) ? '-'
                        : idom[n] == st.gate       ? 'G'
                                                   : ect_id(idom[n]);
      line += std::string(" ") + (st.cursor == n ? '[' : ' ') + ect_id(n) +
              hold + (st.target == n ? '>' : (st.cursor == n ? ']' : ' '));
    }
    ect_pad(out, line);
  }
  ect_pad(out, " the holder letter is the immediate dominator ; - lies outside "
               "the gate .");
  ect_pad(out, " the ledger : " + led);
  ect_pad(out, " CITADEL hud: arrows " + std::to_string(unsigned(arrows)) +
                   " | gate " + ect_id(st.gate) + " | held " +
                   std::to_string(unsigned(ect_reached(idom))) +
                   "/12 | deepest " +
                   std::to_string(unsigned(ect_deepest(idom))) +
                   " | dom_dominators");
  ect_pad(out, ect_deepest(idom) >= 5
                   ? " THE DEEP KEEP STANDS -- five wards deep from the gate"
                   : " " + std::to_string(unsigned(12 - ect_reached(idom))) +
                         " chambers lie outside -- raise the keep");
  ect_pad(
      out,
      " the kernel: calculate_dominators_from_entry ( dom_dominators.hpp )");
  ect_pad(out, " note: " + st.msg);
  ect_pad(out, ect_digest(st, idom, arrows));
  while (out.size() < ect_frame_bytes)
    ect_pad(out, "");
  out.resize(ect_frame_bytes);
}

inline bool ect_audit_frames(const std::string &frames, uintlen_t expect,
                             const char *&why) noexcept {
  why = "";
  if (frames.size() % ect_frame_bytes != 0 ||
      frames.size() / ect_frame_bytes != expect) {
    why = "the stream is not the expected whole 24x80 frames";
    return false;
  }
  for (uintlen_t f{}, count = frames.size() / ect_frame_bytes; f < count; ++f) {
    const uintlen_t base = f * ect_frame_bytes;
    if (frames.compare(base, 7, "\x1b[2J\x1b[H") != 0) {
      why = "a frame misses the clear-screen lead";
      return false;
    }
    for (uintlen_t i = 7; i < ect_frame_bytes; ++i) {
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

inline std::string ect_last_digest(const std::string &frames) noexcept {
  if (frames.size() < ect_frame_bytes)
    return "";
  const std::string last = frames.substr(frames.size() - ect_frame_bytes);
  const uintlen_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  std::string out = last.substr(hit, last.find('\n', hit) - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}

inline uint64_t ect_next(uint64_t &state) noexcept {
  state = state * 6364136223846793005ULL + 1442695040888963407ULL;
  return state ^ (state >> 29);
}

} // namespace citadel_detail

// the app face : the closure 's captures ARE the keep state .
inline tui_app_t make_citadel_app() noexcept {
  citadel_detail::ect_state_t st{};
  citadel_detail::ect_load(st);
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      citadel_detail::ect_apply_key(st, key);
    ++st.tick;
    citadel_detail::ect_render(st, io);
    if (st.quit) {
      const std::string bye_title = "CITADEL closed -- the portcullis falls";
      const std::string bye_line = std::string(80, ' ').replace(
          (80 - bye_title.size()) / 2, bye_title.size(), bye_title);
      io.replace(uintlen_t(7), 80, bye_line);
      return false;
    }
    return true;
  };
  return app;
}

namespace citadel_detail {

inline int ect_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  if (!ok)
    ++failed;
  std::printf("citadel: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  return ok ? 0 : 1;
}
inline std::string ect_play(const char *script, uintlen_t settle) noexcept {
  tui_app_t app = make_citadel_app();
  std::string f;
  tui_host_t::run_scripted(app, script, settle, f);
  return f.size() < ect_frame_bytes ? f : f.substr(f.size() - ect_frame_bytes);
}

inline int run_citadel_facts() noexcept {
  int total = 0, failed = 0;
  {
    uint8_t z[ect_nodes][ect_nodes]{};
    z[0][1] = z[1][2] = z[2][3] = 1;
    const std::vector<uintlen_t> idom = ect_price(z, 0);
    ect_fact(idom[0] == 0 && idom[1] == 0 && idom[2] == 1 && idom[3] == 2 &&
                 idom[4] == uintlen_t(-1) && ect_reached(idom) == 4 &&
                 ect_deepest(idom) == 3,
             "the chain : each chamber holds through its predecessor", total,
             failed);
  }
  {
    uint8_t z[ect_nodes][ect_nodes]{};
    z[0][1] = z[0][2] = z[1][3] = z[2][3] = 1;
    const std::vector<uintlen_t> d0 = ect_price(z, 0);
    const std::vector<uintlen_t> d1 = ect_price(z, 1);
    ect_fact(d0[3] == 0 && ect_deepest(d0) == 1 && d1[3] == 1 &&
                 d1[0] == uintlen_t(-1) && ect_reached(d1) == 2 && d1[1] == 1,
             "the diamond joins at the gate ; the moved gate re-dominates",
             total, failed);
  }
  {
    uint8_t z[ect_nodes][ect_nodes]{};
    z[0][1] = z[1][2] = z[0][2] = 1; // the shortcut leaves the chain holding
    const std::vector<uintlen_t> idom = ect_price(z, 0);
    uint8_t y[ect_nodes][ect_nodes]{};
    y[0][1] = y[1][2] = y[2][1] = 1; // the loop 1<->2
    const std::vector<uintlen_t> lo = ect_price(y, 0);
    ect_fact(idom[2] == 0 && lo[1] == 0 && lo[2] == 1 && ect_reached(lo) == 3 &&
                 ect_deepest(lo) == 2,
             "the shortcut law and the loop : the idom tree still stands",
             total, failed);
  }
  {
    ect_fact(ect_last_digest(ect_play("", 1)) == "[D] c0 n1 g0 a6 r6 d2 t1",
             "the opening keep : 6 passages , 6 held , deepest 2", total,
             failed);
  }
  {
    ect_fact(ect_last_digest(ect_play("e", 0)) == "[D] c0 n1 g1 a6 r2 d1 t1",
             "one 'e' : the gate moves to 1 and only 3 answers", total, failed);
  }
  {
    ect_fact(ect_last_digest(ect_play("a", 0)) == "[D] c0 n1 g0 a5 r5 d2 t1",
             "one 'a' : sealing 0>1 cuts chamber 1 off from the gate", total,
             failed);
  }
  {
    const std::string f = ect_play("llllljjjjjajlajla", 0);
    ect_fact(ect_last_digest(f) == "[D] c7 n8 g0 a9 r9 d5 t17" &&
                 f.find("THE DEEP KEEP STANDS") != std::string::npos,
             "the 17-key build : the deep keep stands ( depth 5 )", total,
             failed);
  }
  {
    tui_app_t a = make_citadel_app(), b = make_citadel_app(),
              c = make_citadel_app();
    std::string fa, fb, fc, fd;
    tui_host_t::run_scripted(a, "eaka", 2, fa);
    tui_host_t::run_scripted(b, "eaka", 2, fb);
    tui_host_t::run_scripted(c, "hjlkaeelkg", 2, fc);
    tui_host_t::run_scripted(a, "e", 2, fd);
    const char *why = "";
    ect_fact(fa == fb && ect_audit_frames(fa, 6, why),
             "the same script twice renders byte-identical clean frames", total,
             failed);
    ect_fact(ect_audit_frames(fc, 12, why) && fd != fc,
             "THE FRAME AUDIT : the 10-key play is clean , scripts differ",
             total, failed);
  }
  {
    tui_host_t host;
    tui_app_t app = make_citadel_app(), app2 = make_citadel_app(),
              app3 = make_citadel_app();
    std::string cap, f2;
    host.run_piped(app, "eq", 30, cap);
    const uintlen_t steps = tui_host_t::run_scripted(app2, "eq", 0, f2);
    tui_host_t::run_scripted(app3, "eak", 0, f2);
    tui_host_t::run_scripted(app3, "r", 0, f2);
    ect_fact(
        cap.size() >= ect_frame_bytes &&
            cap.find("CITADEL closed") != std::string::npos && steps == 1 &&
            ect_last_digest(f2) == "[D] c0 n1 g0 a6 r6 d2 t1",
        "the piped goodbye , the quit step count , the reset", total, failed);
  }
  std::printf("citadel facts: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}

// the independent dataflow oracle ( no lib types , no lib calls ) .
inline std::vector<uintlen_t> ect_oracle(const uint8_t a[ect_nodes][ect_nodes],
                                         uintlen_t gate) noexcept {
  const uintlen_t n = ect_nodes;
  const uint16_t all = uint16_t((1u << n) - 1);
  std::vector<uint16_t> dom(n, 0);
  std::vector<uint8_t> seen(n, 0);
  std::vector<uintlen_t> stack{gate};
  seen[gate] = 1;
  while (!stack.empty()) {
    const uintlen_t u = stack.back();
    stack.pop_back();
    for (uintlen_t v{}; v < n; ++v)
      if (a[u][v] && !seen[v]) {
        seen[v] = 1;
        stack.push_back(v);
      }
  }
  for (uintlen_t v{}; v < n; ++v)
    dom[v] = seen[v] ? (v == gate ? uint16_t(1u << gate) : all) : uint16_t(0);
  for (bool changed = true; changed;) {
    changed = false;
    for (uintlen_t v{}; v < n; ++v) {
      if (!seen[v] || v == gate)
        continue;
      uint16_t inter = all;
      for (uintlen_t p{}; p < n; ++p)
        if (a[p][v] && seen[p])
          inter &= dom[p];
      const uint16_t next = uint16_t(inter | uint16_t(1u << v));
      if (next != dom[v]) {
        dom[v] = next;
        changed = true;
      }
    }
  }
  std::vector<uintlen_t> idom(n, uintlen_t(-1));
  idom[gate] = gate;
  for (uintlen_t v{}; v < n; ++v) {
    if (!seen[v] || v == gate)
      continue;
    uintlen_t best = gate, bestsz{};
    for (uintlen_t d{}; d < n; ++d) {
      if (d == v || !((dom[v] >> d) & 1))
        continue;
      uintlen_t sz{};
      for (uintlen_t b{}; b < n; ++b)
        sz += (dom[d] >> b) & 1;
      if (sz > bestsz) {
        bestsz = sz;
        best = d;
      }
    }
    idom[v] = best;
  }
  return idom;
}

// >= 500 checks over random key scripts : each play runs the real app ,
// the kernel digest is checked against the dataflow oracle and the audit .
inline int run_citadel_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  uint64_t state = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks = 0, fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 1000;
  const std::string bag = "hjklaernx.";
  for (uintlen_t r{}; r < rounds; ++r) {
    ect_state_t model;
    ect_load(model);
    std::string script;
    for (uintlen_t i{}, len = uintlen_t(6 + ect_next(state) % 24); i < len; ++i)
      script += bag[uintlen_t(ect_next(state) % bag.size())];
    tui_app_t app = make_citadel_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 3, frames);
    for (char k : script) {
      ect_apply_key(model, k);
      ++model.tick;
    }
    for (uintlen_t i{}; i < 3; ++i)
      ++model.tick;
    const std::vector<uintlen_t> idom = ect_oracle(model.a, model.gate);
    uintlen_t arrows{};
    for (uintlen_t u{}; u < ect_nodes; ++u)
      for (uintlen_t v{}; v < ect_nodes; ++v)
        arrows += model.a[u][v];
    ++checks;
    if (ect_last_digest(frames) != ect_digest(model, idom, arrows))
      ++fails;
    const char *why = "";
    ++checks;
    if (!ect_audit_frames(frames, uintlen_t(script.size() + 3), why))
      ++fails;
  }
  std::printf("citadel self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(fails);
}

} // namespace citadel_detail

inline int run_citadel() noexcept {
  return citadel_detail::run_citadel_facts() |
         citadel_detail::run_citadel_selffuzz(260, 0x43495441444531ULL);
}
} // namespace mjz::graph_ns::test_ns
// THE NORMALIZED MAIN : run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this own entry .
namespace mjz::graph_ns::test_ns {
inline int
run_test_graph_users_tui_idea_comp_agent_e_usage_citadel(int argc,
                                                         char **argv) {
  (void)argc;
  (void)argv;
  return citadel_detail::run_citadel_facts();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_e_citadel_FILE_
