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
// usage_marionette.hpp -- group_d / b2 game 1 : MARIONETTE , the string
// theater . eight scenes off the opening 0 , the curtain at 7 ; the puppeteer
// rigs the play ( j/k scene , u/d rig , a tie , x cut , o lantern ) and EVERY
// step the real cd.hpp kernels re-derive the strings over the live rows .
// win : the live set == scenes 1..5 exactly -- every player scene pulls a
// lantern , directly or through another string , nothing else does .
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_buddy_comp_group_d_usage_marionette_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_buddy_comp_group_d_usage_marionette_FILE_
#include "../../../../cd.hpp"
#include "../../../tui_host.hpp"
namespace mjz::graph_ns::test_ns {
namespace marionette_detail {
using namespace mjz;
using namespace mjz::graph_ns;
using mrt_rows_t = std::vector<std::vector<uintlen_t>>;
inline constexpr uintlen_t mrt_nodes = 8,
                           mrt_frame_bytes = uintlen_t(7 + 24 * 81);
inline mrt_rows_t mrt_initial_rows() noexcept {
  mrt_rows_t r(mrt_nodes);
  r[0] = {1};
  r[1] = {2};
  r[2] = {3};
  r[3] = {4};
  r[4] = {5};
  r[5] = {6};
  r[6] = {7};
  return r;
}
inline std::vector<uintlen_t>
mrt_isect(const std::vector<uintlen_t> &a,
          const std::vector<uintlen_t> &b) noexcept {
  std::vector<uintlen_t> both;
  std::set_intersection(a.begin(), a.end(), b.begin(), b.end(),
                        std::back_inserter(both));
  return both;
}
// my post-dominator sets ( the input stage , the ferrante virtual exit ) :
// every scene that cannot reach the curtain gets a direct arc to E ( one
// past the last scene ) , so post-dominance is total and the ipdom input
// never reads -1 ( the raw -1 convention drops real strings into
// non-reaching dependents -- cd.hpp 's param comment says so ) .
struct mrt_pdoms_t {
  std::vector<std::vector<uintlen_t>> pdom{};
  std::vector<uintlen_t> ipdom{}; // E = n , never -1
};
inline mrt_pdoms_t mrt_pdoms(const mrt_rows_t &succ) noexcept {
  const uintlen_t n = uintlen_t(succ.size()); // the virtual exit E = n
  std::vector<uintlen_t> reach(n, 0), all;
  reach[n - 1] = 1;
  for (bool go{true}; go;) {
    go = false;
    for (uintlen_t u{}; u < n; ++u)
      if (!reach[u])
        for (uintlen_t v : succ[size_t(u)])
          if (reach[v]) {
            reach[u] = 1;
            go = true;
          }
  }
  for (uintlen_t v{}; v <= n; ++v)
    all.push_back(v);
  std::vector<std::vector<uintlen_t>> pdom(n + 1, all);
  pdom[size_t(n)] = std::vector<uintlen_t>{n};
  for (bool go{true}; go;) {
    go = false;
    for (uintlen_t u{}; u < n; ++u) {
      std::vector<uintlen_t> next = all;
      for (uintlen_t s : succ[size_t(u)])
        next = mrt_isect(next, pdom[size_t(s)]);
      if (u == n - 1 || !reach[u])
        next = mrt_isect(next, pdom[size_t(n)]);
      next.push_back(u);
      std::sort(next.begin(), next.end());
      if (next != pdom[size_t(u)]) {
        pdom[size_t(u)] = next;
        go = true;
      }
    }
  }
  std::vector<uintlen_t> ipdom(n, n);
  for (uintlen_t v{}; v < n; ++v) {
    uintlen_t pick = n, best{};
    for (uintlen_t x : pdom[size_t(v)])
      if (x != v && pdom[size_t(x)].size() > best)
        best = uintlen_t(pdom[size_t(x)].size()), pick = x;
    ipdom[size_t(v)] = pick;
  }
  return {std::move(pdom), std::move(ipdom)};
}
// THE LIVE PIPELINE : sets -> ipdoms -> the real cd forest -> the real live set
// .
struct mrt_analysis_t {
  mrt_rows_t cd_rows{};
  std::vector<uintlen_t> ipdom{}, live{};
  uintlen_t edges{}, lanterns{};
  char outcome() const noexcept {
    return (live.size() == 5 && live[0] == 1 && live[1] == 2 && live[2] == 3 &&
            live[3] == 4 && live[4] == 5)
               ? 'W'
               : 'p';
  }
};
inline mrt_analysis_t mrt_analyze(const mrt_rows_t &succ,
                                  uintlen_t mask) noexcept {
  const uintlen_t n = uintlen_t(succ.size());
  mrt_pdoms_t pd = mrt_pdoms(succ);
  mrt_analysis_t an;
  an.ipdom = pd.ipdom;
  const auto cd = make_control_dependence_forest<version_t{}>(
      pd.ipdom, make_basic_forest<version_t{}>(succ));
  an.cd_rows.assign(n, {});
  for (uintlen_t d{}; d < n; ++d) {
    const uintlen_t to = d + 1 < n ? uintlen_t(cd.nodes_index[d + 1])
                                   : uintlen_t(cd.edges.size());
    for (uintlen_t k = cd.nodes_index[d]; k < to; ++k)
      an.cd_rows[size_t(d)].push_back(cd.edges[k]);
    an.edges += uintlen_t(an.cd_rows[size_t(d)].size());
  }
  an.live = calculate_live_control_dependences<version_t{}>(
      cd, [mask](uintlen_t b) noexcept { return (mask >> b & 1) != 0; });
  for (uintlen_t b{}; b < n; ++b)
    if (mask >> b & 1)
      ++an.lanterns;
  return an;
}
struct mrt_state_t {
  mrt_rows_t rows{mrt_initial_rows()};
  uintlen_t cursor{}, target{1}, mask{}, steps{};
  bool quit{};
  std::string msg{"rig the strings -- the live set = scenes 1..5 exactly"};
  mrt_analysis_t an{mrt_analyze(mrt_initial_rows(), 0)};
};
inline void mrt_apply_key(mrt_state_t &st, char key) noexcept {
  auto &row = st.rows[size_t(st.cursor)];
  bool have{};
  for (uintlen_t v : row)
    have = have || v == st.target;
  switch (key) {
  case 'j':
  case 'k':
    st.cursor = (st.cursor + mrt_nodes + (key == 'j' ? 1 : -1)) % mrt_nodes;
    st.msg = "the scene cursor slides";
    break;
  case 'u':
  case 'd':
    st.target = (st.target + mrt_nodes + (key == 'u' ? 1 : -1)) % mrt_nodes;
    st.msg = "the rig target slides";
    break;
  case 'a':
    if (st.target == st.cursor)
      st.msg = "a string cannot fold into its own scene";
    else if (have)
      st.msg = "that string is already tied";
    else {
      row.push_back(st.target);
      st.msg = "a new string is tied";
    }
    break;
  case 'x':
    if (!row.empty()) {
      row.erase(row.begin());
      st.msg = "the front string is cut";
    } else
      st.msg = "nothing to cut";
    break;
  case 'o':
    st.mask ^= uintlen_t(1) << st.cursor;
    st.msg = (st.mask >> st.cursor & 1) ? "a lantern hangs on the scene"
                                        : "the lantern is taken down";
    break;
  case 'r':
    st = mrt_state_t{};
    break;
  case 'q':
    st.quit = true;
    break;
  default:
    st.msg = std::string("the key '") + key + "' is not in the theater";
    break;
  }
  ++st.steps;
  st.an = mrt_analyze(st.rows, st.mask);
}
inline void mrt_pad(std::string &out, std::string t) noexcept {
  for (char &c : t)
    if (c < 32 || c > 126)
      c = '.';
  if (t.size() > 80)
    t.resize(80);
  t.append(80 - t.size(), ' ');
  out += t;
  out += '\n';
}
inline std::string mrt_n(uintlen_t v) noexcept {
  return std::to_string(unsigned(v));
}
inline std::string mrt_hex2(uintlen_t v) noexcept {
  const char d[] = "0123456789abcdef";
  return std::string(1, d[(v >> 4) & 15]) + std::string(1, d[v & 15]);
}
inline std::string mrt_digest_of(uintlen_t c, uintlen_t t, uintlen_t m,
                                 const mrt_analysis_t &an,
                                 uintlen_t s) noexcept {
  return "[D] c" + mrt_n(c) + " t" + mrt_n(t) + " m" + mrt_hex2(m) + " e" +
         mrt_n(an.edges) + " l" + mrt_n(an.live.size()) + " s" + mrt_n(s) +
         " o" + std::string(1, an.outcome());
}
inline void mrt_render(const mrt_state_t &st, std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const char pulse[4] = {'/', '-', '\\', '|'};
  std::string title = "MARIONETTE -- the string theater ";
  title += pulse[st.steps % 4];
  mrt_pad(out, std::string(80, ' ').replace((80 - title.size()) / 2,
                                            title.size(), title));
  mrt_pad(
      out,
      " keys: j/k=scene u/d=rig a=tie x=cut front o=lantern r=reset q=quit");
  for (uintlen_t i{}; i < mrt_nodes; ++i) {
    std::string l = " scene ";
    l += i == st.cursor ? '>' : ' ';
    l += char('0' + i);
    l += " runs [";
    if (st.rows[size_t(i)].empty())
      l += '.';
    for (uintlen_t k{}; k < st.rows[size_t(i)].size(); ++k)
      l += (k ? " " : "") + std::string(1, char('0' + st.rows[size_t(i)][k]));
    l += "] pulled by [";
    if (st.an.cd_rows[i].empty())
      l += '.';
    for (uintlen_t k{}; k < st.an.cd_rows[i].size(); ++k)
      l += (k ? " " : "") + std::string(1, char('0' + st.an.cd_rows[i][k]));
    l += "]";
    if (st.mask >> i & 1)
      l += " *lantern*";
    if (i == 7)
      l += " curtain";
    if (i == st.target)
      l += " <=rig";
    mrt_pad(out, l);
  }
  mrt_pad(out, "");
  {
    std::string lv;
    for (uintlen_t v : st.an.live) {
      lv += char('0' + v);
      lv += ' ';
    }
    mrt_pad(out, " strings " + mrt_n(st.an.edges) + " , lanterns " +
                     mrt_n(st.an.lanterns) + " , live " +
                     mrt_n(st.an.live.size()) + "/8 : " + lv);
  }
  {
    std::string ip;
    for (uintlen_t v : st.an.ipdom) {
      if (v < 8)
        ip += char('0' + v);
      else
        ip += 'E';
      ip += ' ';
    }
    mrt_pad(out, " ipdom: " + ip + "-- the kernel 's live input");
  }
  mrt_pad(
      out,
      " the law: scene d hangs on c when c posts a run that d post-dominates");
  mrt_pad(out, " and d does not post-dominate c ; the live set = the scenes "
               "pulling lanterns .");
  mrt_pad(out, st.an.outcome() == 'W'
                   ? " THE TROUPE IS TAUT -- every player scene pulls a lantern"
                   : " note: " + st.msg);
  mrt_pad(out, mrt_digest_of(st.cursor, st.target, st.mask, st.an, st.steps));
  while (out.size() < mrt_frame_bytes)
    mrt_pad(out, "");
  out.resize(mrt_frame_bytes);
}
} // namespace marionette_detail

inline tui_app_t make_marionette_app() noexcept {
  marionette_detail::mrt_state_t st{};
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char k : io)
      marionette_detail::mrt_apply_key(st, k);
    marionette_detail::mrt_render(st, io);
    if (st.quit) {
      const std::string b = "MARIONETTE closed -- the curtain falls";
      io.replace(
          uintlen_t(7), 80,
          std::string(80, ' ').replace((80 - b.size()) / 2, b.size(), b));
      return false;
    }
    return true;
  };
  return app;
}

namespace marionette_detail {
inline int mrt_fact(bool ok, const char *d, int &total, int &failed) {
  ++total;
  std::printf("marionette: %s ... %s\n", d, ok ? "PASS" : "FAIL");
  if (!ok)
    ++failed;
  return ok ? 0 : 1;
}
inline bool mrt_audit(const std::string &fr, uintlen_t expect,
                      const char *&why) noexcept {
  why = "";
  if (fr.size() % mrt_frame_bytes || fr.size() / mrt_frame_bytes != expect) {
    why = "frame count mismatch";
    return false;
  }
  for (uintlen_t f{}; f < fr.size() / mrt_frame_bytes; ++f) {
    const std::string o = fr.substr(f * mrt_frame_bytes, mrt_frame_bytes);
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
inline std::string mrt_last_digest(const std::string &fr) noexcept {
  if (fr.size() < mrt_frame_bytes)
    return "";
  const std::string last = fr.substr(fr.size() - mrt_frame_bytes);
  const uintlen_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  std::string out = last.substr(hit, last.find('\n', hit) - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}
inline void mrt_sf(const char *script, uintlen_t settle,
                   const std::string &want, const char *d, int &t,
                   int &f) noexcept {
  tui_app_t app = make_marionette_app();
  std::string fr;
  tui_host_t::run_scripted(app, script, settle, fr);
  mrt_fact(mrt_last_digest(fr) == want, d, t, f);
}
inline int run_marionette_facts() noexcept {
  int total = 0, failed = 0;
  {
    const mrt_analysis_t an = mrt_analyze(mrt_initial_rows(), 0);
    mrt_fact(an.ipdom[0] == 1 && an.ipdom[1] == 2 && an.ipdom[2] == 3 &&
                 an.ipdom[3] == 4 && an.ipdom[4] == 5 && an.ipdom[5] == 6 &&
                 an.ipdom[6] == 7 && an.ipdom[7] == 8 && an.edges == 0 &&
                 an.live.empty(),
             "the opening run : the ipdom chain 1..7 then E , no strings , no "
             "live scenes",
             total, failed);
    mrt_rows_t r = mrt_initial_rows();
    for (uintlen_t v = 1; v < 6; ++v)
      r[size_t(v)].push_back(7);
    const mrt_analysis_t win = mrt_analyze(r, uintlen_t(1) << 6);
    mrt_fact(win.edges == 5 && win.live.size() == 5 && win.cd_rows[2][0] == 1 &&
                 win.cd_rows[6][0] == 5 && win.cd_rows[1].empty() &&
                 win.cd_rows[7].empty() && win.outcome() == 'W',
             "the ladder : five strings ( 2 on 1 .. 6 on 5 ) , lantern at 6 , "
             "live == 1..5",
             total, failed);
    const mrt_analysis_t seed = mrt_analyze(r, uintlen_t(1) << 5);
    mrt_fact(
        seed.live.size() == 4 && seed.live[0] == 1 && seed.live[3] == 4 &&
            seed.outcome() == 'p',
        "the seed is never live : lantern at 5 leaves scene 5 out -- no win",
        total, failed);
  }
  {
    mrt_rows_t s(3);
    s[0] = {1, 2};
    s[1] = {1};
    const mrt_analysis_t an = mrt_analyze(s, uintlen_t(1) << 2);
    mrt_fact(an.edges == 2 && an.cd_rows[1].size() == 1 &&
                 an.cd_rows[1][0] == 0 && an.cd_rows[2][0] == 0 &&
                 an.live.size() == 1 && an.live[0] == 0,
             "the infinite encore : scene 1 loops itself ( the self-string "
             "drops ) but hangs on 0",
             total, failed);
    mrt_rows_t c(6);
    c[0] = {1};
    c[1] = {2, 5};
    c[2] = {3};
    c[3] = {4, 5};
    c[4] = {1};
    const mrt_analysis_t cy = mrt_analyze(c, uintlen_t(1) << 1);
    mrt_fact(cy.edges == 4 && cy.cd_rows[1][0] == 3 && cy.cd_rows[3][0] == 1 &&
                 cy.live.size() == 2 && cy.live[0] == 1 && cy.live[1] == 3,
             "the string circle : 1 pulls 3 and 3 pulls 1 -- the seed itself "
             "turns live",
             total, failed);
  }
  mrt_sf("", 1, "[D] c0 t1 m00 e0 l0 s0 op",
         "the opening frame : no strings , no lanterns , no live scenes", total,
         failed);
  mrt_sf("jjjjjjo", 0, "[D] c6 t1 m40 e0 l0 s7 op",
         "seven keys : the lantern hangs at 6 ( mask 40 ) , the play still "
         "straight",
         total, failed);
  mrt_sf("ua", 0, "[D] c0 t2 m00 e1 l0 s2 op",
         "script ua : the opening branches to 2 , scene 1 now hangs on scene 0",
         total, failed);
  mrt_sf("jjjjjjojjjuuuuuuajajajaja", 0, "[D] c5 t7 m40 e5 l5 s25 oW",
         "THE WIN : the 25-key script rigs the ladder + the lantern , live == "
         "1..5",
         total, failed);
  {
    tui_app_t app = make_marionette_app();
    std::string a, b;
    tui_host_t::run_scripted(app, "jj", 0, a);
    tui_host_t::run_scripted(app, "r", 0, b);
    mrt_fact(mrt_last_digest(b) == "[D] c0 t1 m00 e0 l0 s1 op",
             "'r' restores the opening play ( one key in )", total, failed);
  }
  {
    tui_app_t app = make_marionette_app();
    std::string f, cap, none;
    const uintlen_t steps = tui_host_t::run_scripted(app, "hq", 0, f);
    mrt_fact(steps == 1 && f.size() == mrt_frame_bytes &&
                 f.find("MARIONETTE closed") == std::string::npos,
             "'hq' : the scripted face appends only the 'h' frame", total,
             failed);
    tui_host_t host;
    tui_app_t a2 = make_marionette_app();
    host.run_piped(a2, "hq", 30, cap);
    mrt_fact(cap.find("MARIONETTE closed") != std::string::npos,
             "the piped face carries the goodbye frame", total, failed);
    tui_app_t a3 = make_marionette_app();
    mrt_fact(tui_host_t::run_scripted(a3, "q", 0, none) == 0 && none.empty(),
             "the fresh-app lone 'q' : 0 steps , EMPTY frames", total, failed);
  }
  {
    mrt_rows_t r = mrt_initial_rows();
    r[1] = {2, 4};
    const mrt_analysis_t an = mrt_analyze(r, 0);
    mrt_fact(
        an.edges == 2 && r[1].size() == 2 && r[1][0] == 2 && r[1][1] == 4 &&
            an.cd_rows[2][0] == 1 && an.cd_rows[3][0] == 1,
        "the inputs stay untouched : the rows read the same after both kernels",
        total, failed);
    tui_app_t a = make_marionette_app(), b = make_marionette_app();
    std::string fa, fb;
    tui_host_t::run_scripted(a, "jakudxoar", 2, fa);
    tui_host_t::run_scripted(b, "jakudxoar", 2, fb);
    const char *why = "";
    mrt_fact(fa == fb && mrt_audit(fa, 11, why),
             "determinism + THE FRAME AUDIT : 9 keys + 2 settles , 11 clean "
             "frames twice",
             total, failed);
  }
  std::printf("marionette facts: %d facts, %d failed\n", total, failed);
  return failed ? 1 : 0;
}
inline uint64_t mrt_next(uint64_t &s) noexcept {
  uint64_t z = (s = s * 6364136223846793005ULL + 1442695040888963407ULL);
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  return z ^ (z >> 31);
}
// THE INDEPENDENT MODEL : the textbook control dependence straight off the
// post-dominator sets ( d hangs on c iff c posts a run that d post-dominates
// and d does not post-dominate c ) + the live set as a plain walk -- no
// ipdom walk , no work queue .
struct mrt_model_t {
  mrt_rows_t rows{};
  std::vector<uintlen_t> live{};
  static bool mrt_has(const std::vector<uintlen_t> &r, uintlen_t x) noexcept {
    return std::find(r.begin(), r.end(), x) != r.end();
  }
  void run(const mrt_rows_t &succ, uintlen_t mask) noexcept {
    const uintlen_t n = uintlen_t(succ.size());
    mrt_pdoms_t pd = mrt_pdoms(succ);
    rows.assign(n, {});
    for (uintlen_t d{}; d < n; ++d)
      for (uintlen_t c{}; c < n; ++c) {
        if (c == d)
          continue;
        bool hit{};
        for (uintlen_t s : succ[size_t(c)])
          hit = hit || mrt_has(pd.pdom[size_t(s)], d);
        if (hit && !mrt_has(pd.pdom[size_t(c)], d))
          rows[size_t(d)].push_back(c);
      }
    std::vector<uintlen_t> seen(n, 0), queue;
    for (uintlen_t b{}; b < n; ++b)
      if (mask >> b & 1)
        for (uintlen_t c : rows[size_t(b)])
          if (!seen[c]) {
            seen[c] = 1;
            queue.push_back(c);
          }
    for (uintlen_t it{}; it < queue.size(); ++it)
      for (uintlen_t c : rows[size_t(queue[it])])
        if (!seen[c]) {
          seen[c] = 1;
          queue.push_back(c);
        }
    for (uintlen_t b{}; b < n; ++b)
      if (seen[b])
        live.push_back(b);
  }
};
// >= 500 checks : random plays -- the real cd kernels vs the textbook model
// ( the forest rows + the live set ) over the shared pdom input stage .
inline int run_marionette_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  uint64_t s = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks = 0, fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 1000;
  for (uintlen_t r{}; r < rounds; ++r) {
    const uintlen_t n = 4 + uintlen_t(mrt_next(s) % 5);
    mrt_rows_t succ(n);
    for (uintlen_t u{}; u < n; ++u)
      for (uintlen_t a{}, k = uintlen_t(mrt_next(s) % 4); a < k; ++a)
        succ[size_t(u)].push_back(uintlen_t(mrt_next(s) % n));
    const uintlen_t mask = uintlen_t(mrt_next(s) % (uint64_t(1) << n));
    const mrt_analysis_t an = mrt_analyze(succ, mask);
    mrt_model_t model;
    model.run(succ, mask);
    uintlen_t medges = 0;
    for (const auto &row : model.rows)
      medges += uintlen_t(row.size());
    ++checks;
    if (an.edges != medges) {
      ++fails;
      continue;
    }
    bool same = true;
    for (uintlen_t d{}; d < n; ++d) {
      ++checks;
      std::vector<uintlen_t> a = an.cd_rows[size_t(d)];
      std::sort(a.begin(), a.end());
      if (a != model.rows[size_t(d)]) {
        same = false;
        ++fails;
        break;
      }
    }
    if (!same)
      continue;
    ++checks;
    if (an.live != model.live)
      ++fails;
  }
  std::printf("marionette self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(fails);
}
} // namespace marionette_detail

inline int run_marionette() noexcept {
  return marionette_detail::run_marionette_facts() |
         marionette_detail::run_marionette_selffuzz(350, 0x6d61727431ULL);
}

} // namespace mjz::graph_ns::test_ns

namespace mjz::graph_ns::test_ns {
inline int
run_test_graph_users_tui_buddy_comp_group_d_usage_marionette(int argc,
                                                             char **argv) {
  (void)argc;
  (void)argv;
  return marionette_detail::run_marionette_facts();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_buddy_comp_group_d_usage_marionette_FILE_
