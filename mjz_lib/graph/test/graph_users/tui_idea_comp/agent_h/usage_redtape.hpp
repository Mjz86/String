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
SOFTWARE.*/
// usage_redtape.hpp -- AGENT H project 3 : REDTAPE , the records-office
// stamp desk . eight forms and directed feeds ( t ) -- every step re-runs the
// lib toposort ( calculate_acyclic_graph_sequenced_components , toposort.hpp )
// over the live CSR : the forms ride out in kahn COHORTS ( wave 1 = the forms
// with no unstamped feeds ) , a cycle sticks itself AND everything behind it
// ( wave 0 , order - ) . x reverses every arrow , s lifts the order pane .
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_h_redtape_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_h_redtape_FILE_
#include "../../../../toposort.hpp"
#include "../../../tui_host.hpp"
#include <array>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace mjz::graph_ns::test_ns {
namespace redtape_detail {

using namespace mjz;
using namespace mjz::graph_ns;

inline constexpr uintlen_t rt_n = 8;
inline constexpr uintlen_t rt_frame_bytes = uintlen_t(7 + 24 * 81);
// the opening feeds : the 0->1->2->3 chain + the 4->5 pair .
inline constexpr std::array<char, 64> rt_default_edges{[] {
  std::array<char, 64> e{};
  const uintlen_t pairs[4][2] = {{0, 1}, {1, 2}, {2, 3}, {4, 5}};
  for (uintlen_t p{}; p < 4; ++p)
    e[pairs[p][0] * 8 + pairs[p][1]] = char(1);
  return e;
}()};

// THE LIVE KERNEL : the fresh cohort toposort over the live feed CSR .
// seq [ i ] = the wave of form i ( 0 = stuck ) , seq [ n + i ] = the order
// slot ( -1 = stuck ) , wc = the cohort count .
inline std::pair<std::vector<intlen_t>, intlen_t>
rt_run(const std::array<char, 64> &edge, uintlen_t n) noexcept {
  std::vector<std::vector<uintlen_t>> rows(n);
  for (uintlen_t u{}; u < n; ++u)
    for (uintlen_t v{}; v < n; ++v)
      if (edge[u * 8 + v])
        rows[u].push_back(v);
  const traversal_result_t<version_t{}> forest =
      make_basic_forest<version_t{}>(rows);
  const auto [seq, wc] =
      calculate_acyclic_graph_sequenced_components<version_t{}>(forest);
  return {std::move(seq), wc};
}

struct rt_state_t {
  uintlen_t r{}, c{};
  std::array<char, 64> edge{rt_default_edges};
  bool pane{false};
  uintlen_t tick{};
  bool quit{false};
  std::string msg{"the stamp desk wakes -- feed a form with t"};
};

inline void rt_apply_key(rt_state_t &st, char key) noexcept {
  const uintlen_t i = st.r * rt_n + st.c;
  if (key == 'h') {
    if (st.c) {
      --st.c;
      st.msg = "the desk light moves west";
    } else
      st.msg = "the west shelf ends";
  } else if (key == 'l') {
    if (st.c + 1 < rt_n) {
      ++st.c;
      st.msg = "the desk light moves east";
    } else
      st.msg = "the east shelf ends";
  } else if (key == 'k') {
    if (st.r) {
      --st.r;
      st.msg = "the desk light moves north";
    } else
      st.msg = "the north shelf ends";
  } else if (key == 'j') {
    if (st.r + 1 < rt_n) {
      ++st.r;
      st.msg = "the desk light moves south";
    } else
      st.msg = "the south shelf ends";
  } else if (key == 't') {
    if (st.r == st.c) {
      st.msg = "a form never feeds itself";
      return;
    }
    st.edge[i] = char(st.edge[i] ? 0 : 1);
    st.msg = st.edge[i] ? "the feed opens" : "the feed closes";
  } else if (key == 'x') {
    std::array<char, 64> rev{};
    for (uintlen_t u{}; u < rt_n * rt_n; ++u)
      rev[u] = st.edge[(u % 8) * 8 + u / 8];
    st.edge = rev;
    st.msg = "the flow reverses -- every arrow turns about";
  } else if (key == 's') {
    st.pane = !st.pane;
    st.msg = st.pane ? "the order pane is up" : "the order pane is down";
  } else if (key == 'r') {
    st = rt_state_t{};
  } else if (key == 'q') {
    st.quit = true;
  } else {
    st.msg = (key == '.' || key == ' ')
                 ? "the desk waits"
                 : std::string("the key '") + key +
                       "' is not on the desk -- try hjkl t x s r q";
  }
}

inline void rt_pad(std::string &out, const std::string &text) noexcept {
  std::string line = text.size() > 80 ? text.substr(0, 80) : text;
  for (char &ch : line)
    if (ch < 32 || ch > 126)
      ch = '.';
  (out += line).append(80 - line.size(), ' ') += '\n';
}

inline std::string rt_digest_str(uintlen_t r, uintlen_t c, uintlen_t edge_n,
                                 uintlen_t wc,
                                 const std::vector<intlen_t> &waves,
                                 const std::vector<uintlen_t> &order) noexcept {
  char buf[48];
  std::snprintf(buf, sizeof buf, "[D] c%u,%u e%u w%u W", unsigned(r),
                unsigned(c), unsigned(edge_n), unsigned(wc));
  std::string d = buf;
  for (uintlen_t i{}; i < waves.size(); ++i)
    d += char('0' + waves[i]);
  d += " o";
  for (uintlen_t i{}; i < order.size(); ++i)
    d += order[i] == uintlen_t(-1) ? '-' : char('0' + order[i]);
  return d;
}

// the whole app view of the fresh kernel : the feed census + the digest .
inline std::string rt_kernel_digest(const rt_state_t &st) noexcept {
  const auto [seq, wc] = rt_run(st.edge, rt_n);
  std::vector<intlen_t> waves(seq.begin(), seq.begin() + intlen_t(rt_n));
  std::vector<uintlen_t> order(rt_n);
  uintlen_t edge_n{};
  for (uintlen_t u{}; u < rt_n * rt_n; ++u)
    edge_n += st.edge[u] ? 1u : 0u;
  for (uintlen_t i{}; i < rt_n; ++i)
    order[i] = uintlen_t(seq[rt_n + i]);
  return rt_digest_str(st.r, st.c, edge_n, uintlen_t(wc), waves, order);
}

inline void rt_render(const rt_state_t &st, std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const char pulse[4] = {'|', '/', '-', '\\'};
  std::string title = std::string("REDTAPE -- the records-office stamp desk ") +
                      pulse[st.tick % 4];
  rt_pad(out, std::string(80, ' ').replace((80 - title.size()) / 2,
                                           title.size(), title));
  rt_pad(out, " keys: hjkl=desk light  t=feed  x=reverse all  s=order pane  "
              "r=reset  q=quit");
  rt_pad(out, " wave 1 = no unstamped feeds -- a cycle sticks itself and "
              "everything behind it");
  const auto [seq, wc] = rt_run(st.edge, rt_n);
  for (uintlen_t r{}; r < rt_n; ++r) {
    std::string line = " f";
    line += char('0' + r);
    line += ' ';
    for (uintlen_t c{}; c < rt_n; ++c) {
      line += r == c ? '#' : st.edge[r * rt_n + c] ? '>' : '.';
      line += (st.r == r && st.c == c) ? '^' : ' ';
      line += ' ';
    }
    rt_pad(out, line);
  }
  std::string wline = " waves:";
  for (uintlen_t i{}; i < rt_n; ++i) {
    wline += ' ';
    wline += char('0' + seq[i]);
  }
  wline += "   cohorts " + std::to_string(unsigned(wc));
  rt_pad(out, wline);
  if (st.pane) {
    std::string oline = " order:";
    for (uintlen_t i{}; i < rt_n; ++i)
      oline += std::string(" ") +
               (seq[rt_n + i] < 0 ? char('-') : char('0' + seq[rt_n + i]));
    rt_pad(out, oline);
    rt_pad(out, " ( - = stuck in or behind a cycle )");
  } else {
    rt_pad(out, " feeds > row-form feeds the column-form , # the mirror , ^ "
                "the desk light");
    rt_pad(out, " kernel calculate_acyclic_graph_sequenced_components");
  }
  rt_pad(out, std::string(" note: ") + st.msg);
  rt_pad(out, rt_kernel_digest(st));
  while (out.size() < rt_frame_bytes)
    rt_pad(out, "");
  out.resize(rt_frame_bytes);
}

inline bool rt_audit(const std::string &frames, uintlen_t expect,
                     const char *&why) noexcept {
  why = "";
  if (frames.size() % rt_frame_bytes != 0 ||
      frames.size() / rt_frame_bytes != expect) {
    why = "the frame stream is not the expected count of whole frames";
    return false;
  }
  for (uintlen_t fr{}; fr < expect; ++fr) {
    const std::string one = frames.substr(fr * rt_frame_bytes, rt_frame_bytes);
    bool ok = one.compare(0, 7, "\x1b[2J\x1b[H") == 0;
    for (uintlen_t i{7}; ok && i < one.size(); ++i)
      ok = ok && unsigned(one[i] & 0xffu) != 0x1bu &&
           (unsigned(one[i] & 0xffu) >= 0x20u || one[i] == '\n');
    for (uintlen_t row{}; ok && row < 24; ++row)
      ok = ok && one[7 + row * 81 + 80] == '\n';
    if (!ok) {
      why = "a frame fails the 24x80 CSI-clean audit";
      return false;
    }
  }
  return true;
}

inline std::string rt_last_digest(const std::string &frames) noexcept {
  if (frames.size() < rt_frame_bytes)
    return "";
  const std::string last =
      frames.substr(frames.size() - rt_frame_bytes, rt_frame_bytes);
  const uintlen_t hit = uintlen_t(last.find("[D] "));
  if (hit == uintlen_t(std::string::npos))
    return "";
  std::string out = last.substr(hit, last.find('\n', hit) - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}

inline uint64_t rt_next(uint64_t &state) noexcept {
  state = state * 6364136223846793005ULL + 1442695040888963407ULL;
  uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  return z ^ (z >> 31);
}
} // namespace redtape_detail
inline tui_app_t make_redtape_app() noexcept {
  redtape_detail::rt_state_t st{};
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      redtape_detail::rt_apply_key(st, key);
    ++st.tick;
    redtape_detail::rt_render(st, io);
    if (st.quit) {
      const std::string bye = "REDTAPE closed -- the desk goes dark";
      io.replace(
          uintlen_t(7), 80,
          std::string(80, ' ').replace((80 - bye.size()) / 2, bye.size(), bye));
      return false;
    }
    return true;
  };
  return app;
}
namespace redtape_detail {

inline int rt_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  if (!ok)
    ++failed;
  std::printf("redtape: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  return ok ? 0 : 1;
}

inline int run_redtape_facts() noexcept {
  using namespace redtape_detail;
  int total = 0;
  int failed = 0;
  { // the empty desk : every form rides wave 1 in index order
    std::array<char, 64> none{};
    const auto [seq, wc] = rt_run(none, 8);
    bool one = wc == 1;
    for (uintlen_t i{}; i < 8; ++i)
      one = one && seq[i] == 1 && seq[8 + i] == intlen_t(i);
    rt_fact(
        one,
        "no feeds : all eight forms ride wave 1 in index order ( one cohort )",
        total, failed);
  }
  { // the chain + the diamond
    std::array<char, 64> chain{}, diamond{};
    chain[0 * 8 + 1] = chain[1 * 8 + 2] = chain[2 * 8 + 3] = char(1);
    const auto [cseq, cwc] = rt_run(chain, 4);
    rt_fact(
        cwc == 4 && cseq[0] == 1 && cseq[1] == 2 && cseq[2] == 3 &&
            cseq[3] == 4 && cseq[4] == 0 && cseq[5] == 1 && cseq[6] == 2 &&
            cseq[7] == 3,
        "the chain 0->1->2->3 : four cohorts ( waves 1 2 3 4 , order 0 1 2 3 )",
        total, failed);
    diamond[0 * 8 + 1] = diamond[0 * 8 + 2] = diamond[1 * 8 + 3] =
        diamond[2 * 8 + 3] = char(1);
    const auto [dseq, dwc] = rt_run(diamond, 4);
    rt_fact(dwc == 3 && dseq[0] == 1 && dseq[1] == 2 && dseq[2] == 2 &&
                dseq[3] == 3 && dseq[4] == 0 && dseq[5] == 1 && dseq[6] == 2 &&
                dseq[7] == 3,
            "the diamond : forms 1 and 2 share wave 2 , form 3 rides wave 3",
            total, failed);
  }
  { // THE CYCLE LAW : a cycle sticks itself and everything behind it
    std::array<char, 64> cyc{}, cyc2{};
    cyc[0 * 8 + 1] = cyc[1 * 8 + 0] = char(1);
    const auto [pseq, pwc] = rt_run(cyc, 2);
    rt_fact(pwc == 0 && pseq[0] == 0 && pseq[1] == 0 && pseq[2] == -1 &&
                pseq[3] == -1,
            "the pure 2-cycle : zero cohorts , both forms stuck ( order - - )",
            total, failed);
    cyc2[0 * 8 + 1] = cyc2[1 * 8 + 0] = cyc2[1 * 8 + 2] = char(1);
    const auto [d2seq, d2wc] = rt_run(cyc2, 3);
    rt_fact(
        d2wc == 0 && d2seq[0] == 0 && d2seq[1] == 0 && d2seq[2] == 0 &&
            d2seq[3] == -1 && d2seq[4] == -1 && d2seq[5] == -1,
        "the 2-cycle feeding form 2 : form 2 is stuck too ( behind the cycle )",
        total, failed);
  }
  { // the wave-1 census law : wave 1 holds the zero-in-degree forms in index
    // order
    std::array<char, 64> one{};
    one[5 * 8 + 0] = char(1);
    const auto [seq, wc] = rt_run(one, 8);
    rt_fact(wc == 2 && seq[0] == 2 && seq[1] == 1 && seq[2] == 1 &&
                seq[3] == 1 && seq[4] == 1 && seq[5] == 1 && seq[6] == 1 &&
                seq[7] == 1 && seq[8] == 1 && seq[15] == 0,
            "the single feed 5->0 : wave 1 = 1 2 3 4 5 6 7 ( index order ) , "
            "form 0 rides wave 2 last",
            total, failed);
  }
  { // the scripted digests
    std::string frames;
    tui_app_t app = make_redtape_app();
    tui_host_t::run_scripted(app, "llt", 0, frames);
    rt_fact(
        rt_last_digest(frames) == "[D] c0,2 e5 w4 W12341211 o04671523",
        "script llt : the feed 0->2 opens ( the chain rides later cohorts )",
        total, failed);
    tui_app_t app2 = make_redtape_app();
    tui_host_t::run_scripted(app2, "jjt", 0, frames);
    rt_fact(
        rt_last_digest(frames) == "[D] c2,0 e5 w2 W00001211 o4675----",
        "script jjt : the feed 2->0 closes the 0-1-2 cycle ( 4 forms stuck )",
        total, failed);
    tui_app_t app3 = make_redtape_app();
    tui_host_t::run_scripted(app3, "x", 0, frames);
    rt_fact(rt_last_digest(frames) == "[D] c0,0 e4 w4 W43212111 o35672410",
            "script x : every arrow turns about ( the cohorts invert )", total,
            failed);
    tui_app_t app4 = make_redtape_app();
    tui_host_t::run_scripted(app4, "s", 0, frames);
    rt_fact(frames.find("order:") != std::string::npos &&
                rt_last_digest(frames) == "[D] c0,0 e4 w4 W12341211 o04671523",
            "script s : the order pane lifts over the untouched desk", total,
            failed);
  }
  { // THE FRAME AUDIT on a ten-key play
    tui_app_t app = make_redtape_app();
    std::string frames;
    tui_host_t::run_scripted(app, "jjttxxlljj", 2, frames);
    rt_fact(rt_last_digest(frames) == "[D] c4,2 e4 w4 W12341211 o04671523",
            "the 10-key play : feed on + off , reverse + reverse back -- the "
            "desk returns to default",
            total, failed);
    const char *why = "";
    rt_fact(rt_audit(frames, 12, why),
            "THE FRAME AUDIT : the 12-frame stream ( 10 keys + 2 settles ) "
            "audits clean",
            total, failed);
  }
  { // determinism + three scripts differ + 8 vs 16 presses
    tui_app_t a1 = make_redtape_app(), a2 = make_redtape_app();
    std::string f1, f2;
    tui_host_t::run_scripted(a1, "txsx..", 3, f1);
    tui_host_t::run_scripted(a2, "txsx..", 3, f2);
    rt_fact(f1 == f2, "the same script twice renders byte-identical frames",
            total, failed);
    tui_app_t b1 = make_redtape_app(), b2 = make_redtape_app(),
              b3 = make_redtape_app();
    std::string g1, g2, g3;
    tui_host_t::run_scripted(b1, "h", 1, g1);
    tui_host_t::run_scripted(b2, "t", 1, g2);
    tui_host_t::run_scripted(b3, "x", 1, g3);
    rt_fact(g1 != g2 && g2 != g3 && g1 != g3,
            "scripts h / t / x render three different frame streams", total,
            failed);
    tui_app_t c1 = make_redtape_app(), c2 = make_redtape_app();
    std::string h1, h2;
    tui_host_t::run_scripted(c1, "llllllll", 0, h1);
    tui_host_t::run_scripted(c2, "llllllllllllllll", 0, h2);
    rt_fact(h1 != h2, "8 presses vs 16 presses render different streams", total,
            failed);
  }
  { // the reset
    tui_app_t app = make_redtape_app();
    std::string frames;
    tui_host_t::run_scripted(app, "jjtxxs", 0, frames);
    tui_host_t::run_scripted(app, "r", 0, frames);
    rt_fact(rt_last_digest(frames) == "[D] c0,0 e4 w4 W12341211 o04671523",
            "'r' restores the opening desk", total, failed);
  }
  { // THE Q FACT : a previously-quit app answers 0 steps
    tui_app_t app = make_redtape_app();
    std::string frames, frames2;
    const uintlen_t steps = tui_host_t::run_scripted(app, "q", 0, frames);
    const uintlen_t steps2 = tui_host_t::run_scripted(app, "llttx", 1, frames2);
    rt_fact(steps == 0 && steps2 == 0 && frames.empty() && frames2.empty(),
            "'q' quits at once ( 0 steps ) and the quit app answers 0 steps to "
            "a fresh script",
            total, failed);
  }
  std::printf("redtape facts: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}

// THE INDEPENDENT MODEL : the author 's own cohort kahn ( no lib types , no
// lib calls ) over the same state .
inline std::string rt_model_digest(const rt_state_t &st) noexcept {
  std::vector<uintlen_t> indeg(rt_n, 0);
  uintlen_t edge_n{};
  for (uintlen_t u{}; u < rt_n; ++u)
    for (uintlen_t v{}; v < rt_n; ++v)
      if (st.edge[u * rt_n + v]) {
        indeg[v]++;
        edge_n++;
      }
  std::vector<intlen_t> wave(rt_n, 0);
  std::vector<uintlen_t> order, q;
  for (uintlen_t v{}; v < rt_n; ++v)
    if (!indeg[v])
      q.push_back(v);
  uintlen_t pos{};
  intlen_t w{1};
  while (pos < q.size()) {
    const uintlen_t end = uintlen_t(q.size());
    for (uintlen_t i{pos}; i < end; ++i) {
      const uintlen_t u = q[i];
      wave[u] = w;
      order.push_back(u);
      for (uintlen_t v{}; v < rt_n; ++v)
        if (st.edge[u * rt_n + v] && --indeg[v] == 0)
          q.push_back(v);
    }
    pos = end;
    ++w;
  }
  const intlen_t wc = intlen_t(q.empty() ? 0 : w - 1);
  while (order.size() < rt_n)
    order.push_back(uintlen_t(-1));
  return rt_digest_str(st.r, st.c, edge_n, uintlen_t(wc), wave, order);
}

inline int run_redtape_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  using namespace redtape_detail;
  uint64_t state = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks{}, fails{};
  const uintlen_t rounds = iters ? uintlen_t(iters) : 300;
  for (uintlen_t round{}; round < rounds; ++round) { // arm A : kernel vs model
    rt_state_t st;
    for (uintlen_t u{}; u < rt_n * rt_n; ++u)
      st.edge[u] = char(rt_next(state) % 6 == 0 ? 1 : 0);
    ++checks;
    if (rt_kernel_digest(st) != rt_model_digest(st))
      ++fails;
  }
  const std::string bag = "hjkltxsr."; // arm B : the app vs the model
  for (uintlen_t round{}; round < 200; ++round) {
    std::string script;
    const uintlen_t len = 6 + uintlen_t(rt_next(state) % 20);
    for (uintlen_t i{}; i < len; ++i)
      script += bag[uintlen_t(rt_next(state) % bag.size())];
    tui_app_t app = make_redtape_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 3, frames);
    rt_state_t st;
    for (char k : script)
      rt_apply_key(st, k);
    ++checks;
    if (rt_last_digest(frames) != rt_model_digest(st))
      ++fails;
    const char *why = "";
    ++checks;
    if (!rt_audit(frames, uintlen_t(script.size() + 3), why))
      ++fails;
  }
  std::printf("redtape self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(fails);
}
} // namespace redtape_detail

inline int run_redtape() noexcept {
  return redtape_detail::run_redtape_facts() |
         redtape_detail::run_redtape_selffuzz(300, 0x7265647431ULL);
}
} // namespace mjz::graph_ns::test_ns

// THE NORMALIZED MAIN : the cmake wrapper ( the generated tus/<slug>.cpp )
// calls this face .
namespace mjz::graph_ns::test_ns {
inline int
run_test_graph_users_tui_idea_comp_agent_h_usage_redtape(int argc,
                                                         char **argv) {
  (void)argc;
  (void)argv;
  return redtape_detail::run_redtape_facts();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_h_redtape_FILE_
