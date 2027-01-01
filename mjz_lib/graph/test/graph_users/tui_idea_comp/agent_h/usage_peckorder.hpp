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
// usage_peckorder.hpp -- AGENT H project 2 : PECKORDER , the aviary coop
// painter . eight birds , symmetric feuds ( t ) and a live PECK ORDER ( the
// permutation the player rewires with p / d ) -- every step re-runs the lib
// greedy painter ( color_graph_greedy_by_order , color.hpp ) over the live
// undirected CSR : walking the order , each bird takes the LOWEST coop no
// earlier feuding bird already holds , so the same feud graph needs more or
// fewer coops under different peck orders .
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_h_peckorder_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_h_peckorder_FILE_
#include "../../../../color.hpp"
#include "../../../tui_host.hpp"
#include <array>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace mjz::graph_ns::test_ns {
namespace peckorder_detail {

using namespace mjz;
using namespace mjz::graph_ns;

inline constexpr uintlen_t po_n = 8;
inline constexpr uintlen_t po_frame_bytes = uintlen_t(7 + 24 * 81);
// the opening feud set : the 0-1-2 triangle + the 2-3-4 tail + 5-6-7 .
inline constexpr std::array<char, 64> po_default_feuds{[] {
  std::array<char, 64> f{};
  const uintlen_t pairs[7][2] = {{0, 1}, {1, 2}, {2, 0}, {2, 3},
                                 {3, 4}, {5, 6}, {6, 7}};
  for (uintlen_t p{}; p < 7; ++p) {
    f[pairs[p][0] * 8 + pairs[p][1]] = char(1);
    f[pairs[p][1] * 8 + pairs[p][0]] = char(1);
  }
  return f;
}()};

// THE LIVE KERNEL : the fresh greedy painter over the live feud CSR .
inline std::pair<std::vector<uintlen_t>, uintlen_t>
po_run(const std::array<char, 64> &feuds, const std::vector<uintlen_t> &order,
       uintlen_t n) noexcept {
  std::vector<std::vector<uintlen_t>> rows(n);
  for (uintlen_t u{}; u < n; ++u)
    for (uintlen_t v{}; v < n; ++v)
      if (feuds[u * po_n + v])
        rows[u].push_back(v);
  const traversal_result_t<version_t{}> forest =
      make_basic_forest<version_t{}>(rows);
  const auto [colors, count] =
      color_graph_greedy_by_order<version_t{}>(forest, order);
  return {std::move(colors), count};
}

struct po_state_t {
  uintlen_t r{}, c{};
  std::array<char, 64> feud{po_default_feuds};
  std::vector<uintlen_t> order{std::vector<uintlen_t>{0, 1, 2, 3, 4, 5, 6, 7}};
  uintlen_t tick{};
  bool quit{false};
  std::string msg{"the peck order paints the coops -- try t p d"};
};

inline void po_apply_key(po_state_t &st, char key) noexcept {
  const uintlen_t i = st.r * po_n + st.c;
  if (key == 'h') {
    if (st.c) {
      --st.c;
      st.msg = "the pair-glass moves west";
    } else
      st.msg = "the west perch ends";
  } else if (key == 'l') {
    if (st.c + 1 < po_n) {
      ++st.c;
      st.msg = "the pair-glass moves east";
    } else
      st.msg = "the east perch ends";
  } else if (key == 'k') {
    if (st.r) {
      --st.r;
      st.msg = "the pair-glass moves north";
    } else
      st.msg = "the north perch ends";
  } else if (key == 'j') {
    if (st.r + 1 < po_n) {
      ++st.r;
      st.msg = "the pair-glass moves south";
    } else
      st.msg = "the south perch ends";
  } else if (key == 't') {
    if (st.r == st.c) {
      st.msg = "a bird never feuds with itself";
      return;
    }
    st.feud[i] = char(st.feud[i] ? 0 : 1);
    st.feud[st.c * po_n + st.r] = st.feud[i];
    st.msg = st.feud[i] ? "the feud burns" : "the feud ends";
  } else if (key == 'p' || key == 'd') {
    for (uintlen_t b{}; b < st.order.size(); ++b)
      if (st.order[b] == st.r) {
        st.order.erase(st.order.begin() + intlen_t(b));
        break;
      }
    if (key == 'p') {
      st.order.insert(st.order.begin(), st.r);
      st.msg = "the bird takes the head of the peck order";
    } else {
      st.order.push_back(st.r);
      st.msg = "the bird drops to the tail of the peck order";
    }
  } else if (key == 'r') {
    st = po_state_t{};
  } else if (key == 'q') {
    st.quit = true;
  } else {
    st.msg = (key == '.' || key == ' ')
                 ? "the aviary waits"
                 : std::string("the key '") + key +
                       "' is not a perch -- try hjkl t p d r q";
  }
}

inline void po_pad(std::string &out, const std::string &text) noexcept {
  std::string line = text.size() > 80 ? text.substr(0, 80) : text;
  for (char &ch : line)
    if (ch < 32 || ch > 126)
      ch = '.';
  (out += line).append(80 - line.size(), ' ') += '\n';
}

inline std::string po_digest_str(uintlen_t r, uintlen_t c, uintlen_t feud_n,
                                 const std::vector<uintlen_t> &order,
                                 const std::vector<uintlen_t> &colors,
                                 uintlen_t count) noexcept {
  char buf[48];
  std::snprintf(buf, sizeof buf, "[D] c%u,%u f%u o", unsigned(r), unsigned(c),
                unsigned(feud_n));
  std::string d = buf;
  for (uintlen_t b{}; b < order.size(); ++b)
    d += char('0' + order[b]);
  d += " k" + std::to_string(unsigned(count)) + " C";
  for (uintlen_t b{}; b < colors.size(); ++b)
    d += char('0' + colors[b]);
  return d;
}

// the whole app view of the fresh kernel : the feud census + the digest .
inline std::string po_kernel_digest(const po_state_t &st) noexcept {
  uintlen_t feud_n{};
  for (uintlen_t u{}; u < po_n; ++u)
    for (uintlen_t v(u + 1); v < po_n; ++v)
      feud_n += st.feud[u * po_n + v] ? 1u : 0u;
  const auto [colors, count] = po_run(st.feud, st.order, po_n);
  return po_digest_str(st.r, st.c, feud_n, st.order, colors, count);
}

inline void po_render(const po_state_t &st, std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const char pulse[4] = {'|', '/', '-', '\\'};
  std::string title =
      std::string("PECKORDER -- the aviary coop painter ") + pulse[st.tick % 4];
  po_pad(out, std::string(80, ' ').replace((80 - title.size()) / 2,
                                           title.size(), title));
  po_pad(out,
         " keys: hjkl=glass  t=feud  p=promote  d=demote  r=reset  q=quit");
  po_pad(out, " the greedy painter walks the peck order -- each bird takes the "
              "lowest free coop");
  const auto [colors, count] = po_run(st.feud, st.order, po_n);
  for (uintlen_t r{}; r < po_n; ++r) {
    std::string line = " b";
    line += char('0' + r);
    line += ' ';
    for (uintlen_t c{}; c < po_n; ++c) {
      line += r == c ? '#' : st.feud[r * po_n + c] ? 'X' : '.';
      line += (st.r == r && st.c == c) ? '^' : ' ';
      line += ' ';
    }
    po_pad(out, line);
  }
  std::string order_line = " peck order:";
  for (uintlen_t b{}; b < st.order.size(); ++b) {
    order_line += ' ';
    order_line += char('0' + st.order[b]);
  }
  po_pad(out, order_line);
  std::string coop_line = " coops:";
  for (uintlen_t b{}; b < po_n; ++b) {
    coop_line += ' ';
    coop_line += char('0' + colors[b]);
  }
  coop_line += "  --  coops needed " + std::to_string(unsigned(count));
  po_pad(out, coop_line);
  po_pad(out, " feud X , # the mirror , ^ the pair-glass -- kernel "
              "color_graph_greedy_by_order");
  po_pad(out, std::string(" note: ") + st.msg);
  po_pad(out, po_kernel_digest(st));
  while (out.size() < po_frame_bytes)
    po_pad(out, "");
  out.resize(po_frame_bytes);
}

inline bool po_audit(const std::string &frames, uintlen_t expect,
                     const char *&why) noexcept {
  why = "";
  if (frames.size() % po_frame_bytes != 0 ||
      frames.size() / po_frame_bytes != expect) {
    why = "the frame stream is not the expected count of whole frames";
    return false;
  }
  for (uintlen_t fr{}; fr < expect; ++fr) {
    const std::string one = frames.substr(fr * po_frame_bytes, po_frame_bytes);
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

inline std::string po_last_digest(const std::string &frames) noexcept {
  if (frames.size() < po_frame_bytes)
    return "";
  const std::string last =
      frames.substr(frames.size() - po_frame_bytes, po_frame_bytes);
  const uintlen_t hit = uintlen_t(last.find("[D] "));
  if (hit == uintlen_t(std::string::npos))
    return "";
  std::string out = last.substr(hit, last.find('\n', hit) - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}

inline uint64_t po_next(uint64_t &state) noexcept {
  state = state * 6364136223846793005ULL + 1442695040888963407ULL;
  uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  return z ^ (z >> 31);
}
} // namespace peckorder_detail

inline tui_app_t make_peckorder_app() noexcept {
  peckorder_detail::po_state_t st{};
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      peckorder_detail::po_apply_key(st, key);
    ++st.tick;
    peckorder_detail::po_render(st, io);
    if (st.quit) {
      const std::string bye = "PECKORDER closed -- the aviary roosts";
      io.replace(
          uintlen_t(7), 80,
          std::string(80, ' ').replace((80 - bye.size()) / 2, bye.size(), bye));
      return false;
    }
    return true;
  };
  return app;
}

namespace peckorder_detail {

inline int po_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  if (!ok)
    ++failed;
  std::printf("peckorder: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  return ok ? 0 : 1;
}

inline int run_peckorder_facts() noexcept {
  using namespace peckorder_detail;
  int total = 0;
  int failed = 0;
  { // the empty aviary + the triangle
    std::array<char, 64> none{}, tri{};
    const auto [ncols, ncnt] = po_run(none, {0, 1, 2, 3, 4, 5, 6, 7}, 8);
    bool all0 = ncnt == 1;
    for (uintlen_t b{}; b < 8; ++b)
      all0 = all0 && ncols[b] == 0;
    po_fact(all0, "no feuds : every bird takes coop 0 ( one coop )", total,
            failed);
    tri[0 * 8 + 1] = tri[1 * 8 + 0] = tri[1 * 8 + 2] = tri[2 * 8 + 1] =
        tri[2 * 8 + 0] = tri[0 * 8 + 2] = char(1);
    const auto [tcols, tcnt] = po_run(tri, {0, 1, 2}, 3);
    po_fact(tcnt == 3 && tcols[0] == 0 && tcols[1] == 1 && tcols[2] == 2,
            "the triangle : natural order paints 0 1 2 ( three coops )", total,
            failed);
  }
  { // THE ORDER LAW : the same path under two peck orders
    std::array<char, 64> path{};
    path[0 * 8 + 1] = path[1 * 8 + 0] = path[1 * 8 + 2] = path[2 * 8 + 1] =
        char(1);
    path[2 * 8 + 3] = path[3 * 8 + 2] = path[3 * 8 + 4] = path[4 * 8 + 3] =
        char(1);
    const auto [pcols, pcnt] = po_run(path, {0, 1, 2, 3, 4}, 5);
    const auto [bcols, bcnt] = po_run(path, {1, 4, 3, 2, 0}, 5);
    po_fact(pcnt == 2 && pcols[0] == 0 && pcols[1] == 1 && pcols[2] == 0 &&
                pcols[3] == 1 && pcols[4] == 0 && bcnt == 3 && bcols[0] == 1 &&
                bcols[1] == 0 && bcols[2] == 2 && bcols[3] == 1 &&
                bcols[4] == 0,
            "the path a-b-c-d-e : natural order 2 coops , the order 1-4-3-2-0 "
            "needs 3 -- the peck order matters",
            total, failed);
  }
  { // the 4-clique + the star both ways
    std::array<char, 64> clique{}, star{};
    for (uintlen_t u{}; u < 4; ++u)
      for (uintlen_t v{}; v < 4; ++v)
        if (u != v)
          clique[u * 8 + v] = char(1);
    const auto [ccols, ccnt] = po_run(clique, {2, 0, 3, 1}, 4);
    po_fact(ccnt == 4 && ccols[0] == 1 && ccols[1] == 3 && ccols[2] == 0 &&
                ccols[3] == 2,
            "the 4-clique : order 2-0-3-1 paints 1 3 0 2 ( greedy stays "
            "optimal on cliques )",
            total, failed);
    for (uintlen_t v{1}; v < po_n; ++v) {
      star[v * 8] = char(1);
      star[v] = char(1);
    }
    const auto [scols, scnt] = po_run(star, {0, 1, 2, 3, 4, 5, 6, 7}, 8);
    const auto [bcols, bcnt] = po_run(star, {1, 2, 3, 4, 5, 6, 7, 0}, 8);
    po_fact(scnt == 2 && scols[0] == 0 && scols[1] == 1 && bcnt == 2 &&
                bcols[0] == 1 && bcols[1] == 0,
            "the star : center-first paints center 0 leaves 1 ; center-last "
            "paints leaves 0 center 1 ( both 2 coops )",
            total, failed);
  }
  { // the scripted digests
    std::string frames;
    tui_app_t app = make_peckorder_app();
    tui_host_t::run_scripted(app, "jjjp", 0, frames);
    po_fact(po_last_digest(frames) == "[D] c3,0 f7 o30124567 k3 C01201010",
            "script jjjp : bird 3 promoted to the head of the peck order",
            total, failed);
    tui_app_t app2 = make_peckorder_app();
    tui_host_t::run_scripted(app2, "jd", 0, frames);
    po_fact(po_last_digest(frames) == "[D] c1,0 f7 o02345671 k3 C02101010",
            "script jd : bird 1 demoted to the tail ( it now needs coop 2 )",
            total, failed);
    tui_app_t app3 = make_peckorder_app();
    tui_host_t::run_scripted(app3, "lllt", 0, frames);
    po_fact(po_last_digest(frames) == "[D] c0,3 f8 o01234567 k3 C01210010",
            "script lllt : the feud 0-3 lights and bird 3 moves to coop 1",
            total, failed);
  }
  { // THE FRAME AUDIT on a ten-key play
    tui_app_t app = make_peckorder_app();
    std::string frames;
    tui_host_t::run_scripted(app, "jjtlltppdd", 2, frames);
    po_fact(
        po_last_digest(frames) == "[D] c2,2 f6 o01345672 k3 C01201010",
        "the 10-key play : the feud 2-0 dropped , bird 2 promoted then demoted",
        total, failed);
    const char *why = "";
    po_fact(po_audit(frames, 12, why),
            "THE FRAME AUDIT : the 12-frame stream ( 10 keys + 2 settles ) "
            "audits clean",
            total, failed);
  }
  { // determinism + three scripts differ + 8 vs 16 presses
    tui_app_t a1 = make_peckorder_app(), a2 = make_peckorder_app();
    std::string f1, f2;
    tui_host_t::run_scripted(a1, "tpdtpd.", 3, f1);
    tui_host_t::run_scripted(a2, "tpdtpd.", 3, f2);
    po_fact(f1 == f2, "the same script twice renders byte-identical frames",
            total, failed);
    tui_app_t b1 = make_peckorder_app(), b2 = make_peckorder_app(),
              b3 = make_peckorder_app();
    std::string g1, g2, g3;
    tui_host_t::run_scripted(b1, "h", 1, g1);
    tui_host_t::run_scripted(b2, "t", 1, g2);
    tui_host_t::run_scripted(b3, "p", 1, g3);
    po_fact(g1 != g2 && g2 != g3 && g1 != g3,
            "scripts h / t / p render three different frame streams", total,
            failed);
    tui_app_t c1 = make_peckorder_app(), c2 = make_peckorder_app();
    std::string h1, h2;
    tui_host_t::run_scripted(c1, "llllllll", 0, h1);
    tui_host_t::run_scripted(c2, "llllllllllllllll", 0, h2);
    po_fact(h1 != h2, "8 presses vs 16 presses render different streams", total,
            failed);
  }
  { // the reset
    tui_app_t app = make_peckorder_app();
    std::string frames;
    tui_host_t::run_scripted(app, "llltpp", 0, frames);
    tui_host_t::run_scripted(app, "r", 0, frames);
    po_fact(po_last_digest(frames) == "[D] c0,0 f7 o01234567 k3 C01201010",
            "'r' restores the opening aviary", total, failed);
  }
  { // THE Q FACT : a previously-quit app answers 0 steps
    tui_app_t app = make_peckorder_app();
    std::string frames, frames2;
    const uintlen_t steps = tui_host_t::run_scripted(app, "q", 0, frames);
    const uintlen_t steps2 = tui_host_t::run_scripted(app, "lltpp", 1, frames2);
    po_fact(steps == 0 && steps2 == 0 && frames.empty() && frames2.empty(),
            "'q' quits at once ( 0 steps , no frames kept ) and the quit app "
            "answers 0 steps to a fresh script",
            total, failed);
  }
  std::printf("peckorder facts: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}

// THE INDEPENDENT MODEL : the author 's own first-fit painter ( no lib types
// , no lib calls ) over the same state .
inline std::string po_model_digest(const po_state_t &st) noexcept {
  std::vector<uintlen_t> col(po_n, 0);
  std::vector<char> done(po_n, 0);
  uintlen_t count{};
  for (uintlen_t b : st.order) {
    std::vector<char> used(po_n + 1, 0);
    for (uintlen_t v{}; v < po_n; ++v)
      if (done[v] && st.feud[b * po_n + v])
        used[col[v]] = char(1);
    uintlen_t pick{};
    while (used[pick])
      ++pick;
    col[b] = pick;
    done[b] = char(1);
    if (pick + 1 > count)
      count = pick + 1;
  }
  uintlen_t feud_n{};
  for (uintlen_t u{}; u < po_n; ++u)
    for (uintlen_t v(u + 1); v < po_n; ++v)
      feud_n += st.feud[u * po_n + v] ? 1u : 0u;
  return po_digest_str(st.r, st.c, feud_n, st.order, col, count);
}

inline int run_peckorder_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  using namespace peckorder_detail;
  uint64_t state = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks{}, fails{};
  const uintlen_t rounds = iters ? uintlen_t(iters) : 300;
  for (uintlen_t round{}; round < rounds; ++round) { // arm A : kernel vs model
    po_state_t st;
    for (uintlen_t u{}; u < po_n; ++u)
      for (uintlen_t v(u + 1); v < po_n; ++v)
        if (po_next(state) % 3 == 0) {
          st.feud[u * po_n + v] = char(1);
          st.feud[v * po_n + u] = char(1);
        }
    for (uintlen_t b{}; b < po_n; ++b)
      st.order[b] = b;
    for (uintlen_t b{po_n}; b > 1; --b) {
      const uintlen_t i = uintlen_t(po_next(state) % b);
      const uintlen_t t = st.order[i];
      st.order[i] = st.order[b - 1];
      st.order[b - 1] = t;
    }
    ++checks;
    if (po_kernel_digest(st) != po_model_digest(st))
      ++fails;
  }
  const std::string bag = "hjkltpdr."; // arm B : the app vs the model
  for (uintlen_t round{}; round < 200; ++round) {
    std::string script;
    const uintlen_t len = 6 + uintlen_t(po_next(state) % 20);
    for (uintlen_t i{}; i < len; ++i)
      script += bag[uintlen_t(po_next(state) % bag.size())];
    tui_app_t app = make_peckorder_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 3, frames);
    po_state_t st;
    for (char k : script)
      po_apply_key(st, k);
    ++checks;
    if (po_last_digest(frames) != po_model_digest(st))
      ++fails;
    const char *why = "";
    ++checks;
    if (!po_audit(frames, uintlen_t(script.size() + 3), why))
      ++fails;
  }
  std::printf("peckorder self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(fails);
}

} // namespace peckorder_detail

inline int run_peckorder() noexcept {
  return peckorder_detail::run_peckorder_facts() |
         peckorder_detail::run_peckorder_selffuzz(300, 0x7065636b3132ULL);
}
} // namespace mjz::graph_ns::test_ns

// THE NORMALIZED MAIN : the cmake wrapper ( the generated tus/<slug>.cpp )
// calls this face .
namespace mjz::graph_ns::test_ns {
inline int
run_test_graph_users_tui_idea_comp_agent_h_usage_peckorder(int argc,
                                                           char **argv) {
  (void)argc;
  (void)argv;
  return peckorder_detail::run_peckorder_facts();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_h_peckorder_FILE_
