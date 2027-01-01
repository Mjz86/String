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
// usage_gatehold.hpp -- AGENT B / project 4 : GATEHOLD , the keep of
// gates . the dominator kernel ( dom_dominators.hpp ) re-chains the nine
// chambers EVERY watch ; seal every door while 3+ gates hold the vault
// ( W ) ; a dark vault for 3 watches fells the keep ( L ) .
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_b_gatehold_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_b_gatehold_FILE_
#include "../../../../dom_dominators.hpp"
#include "../../../tui_host.hpp"
#include <cstdio>
#include <string>
#include <vector>

namespace mjz::graph_ns::test_ns {
namespace gatehold_detail {

using namespace mjz;
using namespace mjz::graph_ns;
using gh_forest_t = traversal_result_t<version_t{}>;
inline constexpr uintlen_t gh_nodes = 9;
inline constexpr uintlen_t gh_dark = uintlen_t(~uintlen_t());
inline constexpr uintlen_t gh_frame_bytes = uintlen_t(7 + 24 * 81);
// the live keep : the corridor i->i+1 and the back door i->i-1 ( mod 9 )
// . THE LIVE KERNEL : the immediate dominators , every watch .
inline std::vector<std::vector<uintlen_t>> gh_rows(const bool *ring,
                                                   const bool *far) noexcept {
  std::vector<std::vector<uintlen_t>> rows(gh_nodes);
  for (uintlen_t i{}; i < gh_nodes; ++i) {
    if (ring[i])
      rows[i].push_back((i + 1) % gh_nodes);
    if (far[i])
      rows[i].push_back((i + 8) % gh_nodes);
  }
  return rows;
}
inline std::vector<uintlen_t> gh_idoms(const bool *ring,
                                       const bool *far) noexcept {
  const std::vector<std::vector<uintlen_t>> rows = gh_rows(ring, far);
  return calculate_dominators_from_entry<version_t{}>(
      uintlen_t(0), make_basic_forest<version_t{}>(rows),
      make_basic_inv_forest<version_t{}>(rows));
}
inline uintlen_t gh_gates_of(const std::vector<uintlen_t> &idom,
                             uintlen_t vault) noexcept {
  uintlen_t gates{}, v = vault;
  while (idom[v] != gh_dark && idom[v] != 0) {
    v = idom[v];
    ++gates;
  }
  return gates;
}
inline std::string gh_digest_of(uintlen_t cursor, uintlen_t arcs,
                                uintlen_t gates, uintlen_t reach,
                                uintlen_t streak, uintlen_t tick,
                                char o) noexcept {
  return "[D] c" + std::to_string(unsigned(cursor)) + " a" +
         std::to_string(unsigned(arcs)) + " G" +
         std::to_string(unsigned(gates)) + " R" +
         std::to_string(unsigned(reach)) + " s" +
         std::to_string(unsigned(streak)) + " t" +
         std::to_string(unsigned(tick)) + " o" + std::string(1, o);
}
struct gh_state_t {
  bool ring[9]{true, true, true, true, true, true, true, true, false};
  bool far[9]{true, false, false, false, true, false, true, false, false};
  uintlen_t cursor{}, streak{}, tick{};
  bool won{false}, pane{false}, quit{false};
  uintlen_t arcs() const noexcept {
    uintlen_t n{};
    for (uintlen_t i{}; i < gh_nodes; ++i)
      n += uintlen_t(ring[i]) + uintlen_t(far[i]);
    return n;
  }
  uintlen_t farcount() const noexcept {
    uintlen_t n = arcs();
    for (uintlen_t i{}; i < gh_nodes; ++i)
      n -= uintlen_t(ring[i]);
    return n;
  }
  char outcome() const noexcept { return streak >= 3 ? 'L' : won ? 'W' : 'p'; }
};
inline void gh_load(gh_state_t &st) noexcept { st = gh_state_t{}; }
inline void gh_watch(gh_state_t &st) noexcept {
  if (st.outcome() != 'p')
    return;
  const std::vector<uintlen_t> idom = gh_idoms(st.ring, st.far);
  uintlen_t reach{};
  for (uintlen_t i{}; i < gh_nodes; ++i)
    reach += uintlen_t(idom[i] != gh_dark);
  if (idom[8] == gh_dark)
    ++st.streak;
  else
    st.streak = 0;
  if (idom[8] != gh_dark && reach == gh_nodes && gh_gates_of(idom, 8) >= 3 &&
      st.farcount() == 0)
    st.won = true;
}
inline void gh_apply_key(gh_state_t &st, char key) noexcept {
  switch (key) {
  case 'h':
  case 'a':
    st.cursor = (st.cursor + gh_nodes - 1) % gh_nodes;
    break;
  case 'l':
  case 'd':
    st.cursor = (st.cursor + 1) % gh_nodes;
    break;
  case 'x':
    st.ring[st.cursor] = !st.ring[st.cursor];
    break;
  case 'z':
    st.far[st.cursor] = !st.far[st.cursor];
    break;
  case 'g':
    st.pane = !st.pane;
    break;
  case 'r':
    gh_load(st);
    break;
  case 'q':
    st.quit = true;
    break;
  default:
    break;
  }
}
inline void gh_pad(std::string &out, const std::string &text) noexcept {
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
inline void gh_render(const gh_state_t &st, std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const char pulse[4] = {'|', '/', '-', '\\'};
  std::string title = "GATEHOLD -- the keep of gates ";
  title += pulse[st.tick % 4];
  gh_pad(out, std::string(80, ' ').replace((80 - title.size()) / 2,
                                           title.size(), title));
  gh_pad(
      out,
      " keys: h/l=chamber (a/d) x=corridor z=back door g=pane r=reset q=quit");
  const std::vector<uintlen_t> idom = gh_idoms(st.ring, st.far);
  const uintlen_t gates = gh_gates_of(idom, 8);
  uintlen_t reach{};
  for (uintlen_t i{}; i < gh_nodes; ++i)
    reach += uintlen_t(idom[i] != gh_dark);
  std::string row = " chambers", rr = " corr  ", fr = " doors ", im = " idom  ";
  for (uintlen_t i{}; i < gh_nodes; ++i) {
    row += st.cursor == i ? " [" : "  ";
    row += char('0' + i);
    row += st.cursor == i ? ']' : ' ';
    rr += st.ring[i] ? '=' : '.';
    rr += ' ';
    fr += st.far[i] ? '=' : '.';
    fr += ' ';
    im += idom[i] == gh_dark ? 'X' : char('0' + idom[i]);
    im += ' ';
  }
  gh_pad(out, row);
  gh_pad(out, rr);
  gh_pad(out, fr);
  gh_pad(out, " gates " + std::to_string(unsigned(gates)) + " | lit " +
                  std::to_string(unsigned(reach)) + "/9 | doors " +
                  std::to_string(unsigned(st.farcount())) + " | tick " +
                  std::to_string(unsigned(st.tick)));
  gh_pad(out, " the law: 3+ gates on the vault 's chain and every door sealed");
  if (st.pane) {
    gh_pad(out, im);
    gh_pad(out, " the kernel: calculate_dominators_from_entry");
  }
  if (st.outcome() == 'W')
    gh_pad(out, " THE PROCESSION RIDES -- 3+ gates hold , every door sealed");
  else if (st.outcome() == 'L')
    gh_pad(out, " THE KEEP FALLS -- the vault dark 3 watches , 'r' resets");
  else
    gh_pad(out, " note: seal the traitor doors , keep the vault 's chain long");
  gh_pad(out, gh_digest_of(st.cursor, st.arcs(), gates, reach, st.streak,
                           st.tick, st.outcome()));
  while (out.size() < gh_frame_bytes)
    gh_pad(out, "");
  out.resize(gh_frame_bytes);
}
inline bool gh_audit_frames(const std::string &frames, uintlen_t expect_count,
                            const char *&why) noexcept {
  why = "";
  if (frames.size() % gh_frame_bytes != 0 ||
      frames.size() / gh_frame_bytes != expect_count) {
    why = "bad frame count";
    return false;
  }
  for (uintlen_t frame = 0; frame < expect_count; ++frame) {
    const std::string one =
        frames.substr(uintlen_t(frame) * gh_frame_bytes, gh_frame_bytes);
    if (one.compare(0, 7, "\x1b[2J\x1b[H") != 0) {
      why = "no clear-screen lead";
      return false;
    }
    for (uintlen_t row = 0; row < 24; ++row)
      if (one[uintlen_t(7) + row * 81 + 80] != '\n') {
        why = "not 80 columns";
        return false;
      }
    for (uintlen_t pass = 7; pass < one.size(); ++pass) {
      const uintlen_t byte = uintlen_t(static_cast<unsigned char>(one[pass]));
      if (byte == 0x1bu || (byte < 0x20u && byte != uintlen_t('\n'))) {
        why = "a stray escape or control byte inside a frame";
        return false;
      }
    }
  }
  return true;
}
inline std::string gh_last_digest(const std::string &frames) noexcept {
  if (frames.size() < gh_frame_bytes)
    return "";
  const std::string last =
      frames.substr(frames.size() - gh_frame_bytes, gh_frame_bytes);
  const uintlen_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  std::string out = last.substr(hit, last.find('\n', hit) - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}
inline uint64_t gh_next(uint64_t &state) noexcept {
  constexpr uint64_t mul = 6364136223846793005ULL, add = 1442695040888963407ULL;
  state = state * mul + add;
  uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  return z ^ (z >> 31);
}
// THE INDEPENDENT MODEL : the keep re-derived with the author 's own
// reachability dominators ( no lib types , no lib calls ) .
struct gh_model_t {
  bool mring[9]{true, true, true, true, true, true, true, true, false};
  bool mfar[9]{true, false, false, false, true, false, true, false, false};
  uintlen_t cursor{}, streak{}, tick{};
  bool won{false};
  static void m_idoms(const bool *ring, const bool *far,
                      uintlen_t *out) noexcept {
    uintlen_t tg[9][2], tn[9]{};
    for (uintlen_t i{}; i < 9; ++i) {
      if (ring[i])
        tg[i][tn[i]++] = (i + 1) % 9;
      if (far[i])
        tg[i][tn[i]++] = (i + 8) % 9;
    }
    bool reach[10][9] = {}; // reach[d][v] : v lit from the barbican with d gone
    for (uintlen_t d{}; d <= 9; ++d) {
      uintlen_t q[9]{}, head{}, tail{};
      if (d != 0) {
        reach[d][0] = true;
        q[head++] = 0;
      }
      while (head != tail) {
        const uintlen_t u = q[tail++];
        for (uintlen_t e{}; e < tn[u]; ++e)
          if (tg[u][e] != d && !reach[d][tg[u][e]]) {
            reach[d][tg[u][e]] = true;
            q[head++] = tg[u][e];
          }
      }
    }
    for (uintlen_t v{1}; v < 9; ++v) {
      out[v] = reach[9][v] ? 0 : gh_dark;
      if (!reach[9][v])
        continue;
      for (uintlen_t d{1}; d < 9; ++d) {
        if (d == v || !reach[9][d] || reach[d][v])
          continue;
        bool deepest = true;
        for (uintlen_t e{1}; e < 9; ++e)
          if (e != d && e != v && reach[9][e] && !reach[e][v] && reach[e][d])
            deepest = false;
        if (deepest)
          out[v] = d;
      }
    }
    out[0] = 0;
  }
  static uintlen_t m_gates(const uintlen_t *idom) noexcept {
    uintlen_t gates{}, v = 8;
    while (idom[v] != gh_dark && idom[v] != 0) {
      v = idom[v];
      ++gates;
    }
    return gates;
  }
  uintlen_t m_arcs() const noexcept {
    uintlen_t n{};
    for (uintlen_t i{}; i < 9; ++i)
      n += uintlen_t(mring[i]) + uintlen_t(mfar[i]);
    return n;
  }
  uintlen_t m_farcount() const noexcept {
    uintlen_t n = m_arcs();
    for (uintlen_t i{}; i < 9; ++i)
      n -= uintlen_t(mring[i]);
    return n;
  }
  char outcome() const noexcept { return streak >= 3 ? 'L' : won ? 'W' : 'p'; }
  void step(char k) noexcept {
    switch (k) {
    case 'h':
    case 'a':
      cursor = (cursor + 8) % 9;
      break;
    case 'l':
    case 'd':
      cursor = (cursor + 1) % 9;
      break;
    case 'x':
      mring[cursor] = !mring[cursor];
      break;
    case 'z':
      mfar[cursor] = !mfar[cursor];
      break;
    case 'r':
      *this = gh_model_t{};
      break;
    default:
      break;
    }
    if (outcome() == 'p') {
      uintlen_t idom[9];
      m_idoms(mring, mfar, idom);
      uintlen_t reach{};
      for (uintlen_t i{}; i < 9; ++i)
        reach += uintlen_t(idom[i] != gh_dark);
      if (idom[8] == gh_dark)
        ++streak;
      else
        streak = 0;
      if (idom[8] != gh_dark && reach == 9 && m_gates(idom) >= 3 &&
          m_farcount() == 0)
        won = true;
    }
    ++tick;
  }
  std::string digest() const noexcept {
    uintlen_t idom[9], reach{};
    m_idoms(mring, mfar, idom);
    for (uintlen_t i{}; i < 9; ++i)
      reach += uintlen_t(idom[i] != gh_dark);
    return gh_digest_of(cursor, m_arcs(), m_gates(idom), reach, streak, tick,
                        outcome());
  }
};
} // namespace gatehold_detail
// the app face : the closure 's captures ARE the keep state .
inline tui_app_t make_gatehold_app() noexcept {
  gatehold_detail::gh_state_t st{};
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      gatehold_detail::gh_apply_key(st, key);
    ++st.tick;
    gatehold_detail::gh_watch(st);
    gatehold_detail::gh_render(st, io);
    if (st.quit) {
      const std::string bye = "GATEHOLD closed -- the keep sleeps";
      io.replace(
          uintlen_t(7), 80,
          std::string(80, ' ').replace((80 - bye.size()) / 2, bye.size(), bye));
      return false;
    }
    return true;
  };
  return app;
}
namespace gatehold_detail {

inline int gh_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  if (!ok)
    ++failed;
  std::printf("gatehold: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  return ok ? 0 : 1;
}
inline int run_gatehold_facts() noexcept {
  using namespace gatehold_detail;
  int total = 0, failed = 0;
  const bool loadring[9] = {true, true, true, true, true,
                            true, true, true, false};
  const bool loadfar[9] = {true,  false, false, false, true,
                           false, true,  false, false};
  const auto pin = [&](const char *script, const char *want, const char *banner,
                       const char *desc) noexcept {
    tui_app_t app = make_gatehold_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 0, frames);
    const std::string last =
        frames.substr(frames.size() - gh_frame_bytes, gh_frame_bytes);
    gh_fact(gh_last_digest(frames) == want &&
                (!banner || last.find(banner) != std::string::npos),
            desc, total, failed);
  };
  {
    const auto idom = gh_idoms(loadring, loadfar);
    const uintlen_t want[9] = {0, 0, 1, 2, 3, 4, 5, 6, 0};
    bool ok = gh_gates_of(idom, 8) == 0;
    for (uintlen_t i{}; i < 9; ++i)
      ok = ok && idom[i] == want[i];
    gh_fact(ok,
            "the load keep: the traitor door 0->8 stands in front of the"
            " vault , so the barbican holds it ( 0 gates )",
            total, failed);
  }
  {
    std::vector<std::vector<uintlen_t>> dia(4);
    dia[0] = {1, 2};
    dia[1] = {3};
    dia[2] = {3};
    const auto idom = calculate_dominators_from_entry<version_t{}>(
        uintlen_t(0), make_basic_forest<version_t{}>(dia),
        make_basic_inv_forest<version_t{}>(dia));
    std::vector<std::vector<uintlen_t>> lost(4);
    lost[0] = {1};
    lost[2] = {3};
    const auto idom2 = calculate_dominators_from_entry<version_t{}>(
        uintlen_t(0), make_basic_forest<version_t{}>(lost),
        make_basic_inv_forest<version_t{}>(lost));
    gh_fact(idom[0] == 0 && idom[1] == 0 && idom[2] == 0 && idom[3] == 0 &&
                idom2[0] == 0 && idom2[1] == 0 && idom2[2] == gh_dark &&
                idom2[3] == gh_dark,
            "the kernel census: the diamond holds only the barbican over the"
            " far chamber , the lost chambers sit at the dark sentinel",
            total, failed);
  }
  pin(".", "[D] c0 a11 G0 R9 s0 t1 op", nullptr,
      "one idle watch: the traitor door keeps the vault at 0 gates");
  pin("z", "[D] c0 a10 G7 R9 s0 t1 op", nullptr,
      "seal door 0 ( 0->8 ): the vault 's chain grows to 7 gates");
  pin("zllllzllz", "[D] c6 a8 G7 R9 s0 t9 oW", "THE PROCESSION RIDES",
      "the 9-key win script: seal doors 0 4 6 ( 7 gates , every door shut , W "
      ")");
  pin("zlllllllx..", "[D] c7 a9 G0 R8 s3 t11 oL", "THE KEEP FALLS",
      "seal door 0 then cut the corridor 7->8: the vault goes dark ( L )");
  pin("xzzllr", "[D] c0 a11 G0 R9 s0 t1 op", nullptr,
      "'r' after five keys restores the opening watch");
  {
    tui_app_t a = make_gatehold_app(), b = make_gatehold_app();
    std::string fa, fb;
    tui_host_t::run_scripted(a, "zxxzzllg..", 3, fa);
    tui_host_t::run_scripted(b, "zxxzzllg..", 3, fb);
    const std::string last =
        fa.substr(fa.size() - gh_frame_bytes, gh_frame_bytes);
    const char *why = "";
    gh_fact(fa == fb,
            "determinism: the same 10-key script twice is byte-identical",
            total, failed);
    gh_fact(
        gh_audit_frames(fa, 13, why) &&
            last.find("calculate_dominators_from_entry") != std::string::npos,
        "THE FRAME AUDIT: the 13-frame stream ( 10 keys + 3 settles ) audits"
        " clean and carries the kernel 's own name",
        total, failed);
  }
  {
    tui_host_t host;
    tui_app_t app = make_gatehold_app();
    std::string capture;
    host.run_piped(app, "lq", 30, capture);
    tui_app_t app2 = make_gatehold_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app2, "lq", 0, frames);
    gh_fact(capture.size() >= gh_frame_bytes &&
                capture.substr(capture.size() - gh_frame_bytes)
                        .compare(0, 7, "\x1b[2J\x1b[H") == 0 &&
                capture.find("GATEHOLD closed") != std::string::npos &&
                steps == 1,
            "the piped face ends in the whole goodbye frame , 'q' quits on lq",
            total, failed);
  }
  std::printf("gatehold facts: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}
// >= 500 deterministic seeded checks : random key scripts through the
// real app ( the kernel re-runs every watch ) vs the independent model .
inline int run_gatehold_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  using namespace gatehold_detail;
  uint64_t state = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks = 0, fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 300;
  const std::string bag = "hlxzgr.d";
  for (uintlen_t round{}; round < rounds; ++round) {
    gh_model_t model;
    std::string script;
    const uintlen_t len = uintlen_t(6 + gh_next(state) % 25);
    for (uintlen_t idx = 0; idx < len; ++idx)
      script += bag[uintlen_t(gh_next(state) % bag.size())];
    tui_app_t app = make_gatehold_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 3, frames);
    for (char k : script)
      model.step(k);
    for (uintlen_t i{}; i < 3; ++i)
      model.step(0);
    ++checks;
    if (gh_last_digest(frames) != model.digest())
      ++fails;
    const char *why = "";
    ++checks;
    if (!gh_audit_frames(frames, uintlen_t(script.size() + 3), why))
      ++fails;
  }
  std::printf("gatehold self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(fails);
}
} // namespace gatehold_detail
inline int run_gatehold() noexcept {
  return gatehold_detail::run_gatehold_facts() |
         gatehold_detail::run_gatehold_selffuzz(300, 0x67617431ULL);
}
} // namespace mjz::graph_ns::test_ns
// THE NORMALIZED MAIN : run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) .
namespace mjz::graph_ns::test_ns {
inline int
run_test_graph_users_tui_idea_comp_agent_b_usage_gatehold(int argc,
                                                          char **argv) {
  (void)argc;
  (void)argv;
  return gatehold_detail::run_gatehold_facts();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_b_gatehold_FILE_
