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
// usage_glasshouse.hpp -- AGENT C project 2 : GLASSHOUSE , the bloom bed
// scheduler ( the register allocator as a garden ) . a 24-week season ,
// the lib color_timeline ( color.hpp ) re-runs every step : first-fit
// beds , three of them , every bloom past the third bed lands in the
// cold frame ( the frost ) . the drill : ten thriving , none withered .
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_c_glasshouse_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_c_glasshouse_FILE_
#include "../../../../color.hpp"
#include "../../../tui_host.hpp"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
namespace mjz::graph_ns::test_ns {
namespace glasshouse_detail {
using namespace mjz;
using namespace mjz::graph_ns;
inline constexpr uintlen_t gh_weeks = 24, gh_beds = 3, gh_maxplants = 12;
inline constexpr uintlen_t gh_goal = 10;
inline constexpr uintlen_t gh_frame_bytes = uintlen_t(7 + 24 * 81);
// THE LIVE KERNEL : the fresh linear-scan bloom coloring .
inline void gh_price(const std::vector<uintlen_t> &pb,
                     const std::vector<uintlen_t> &ps,
                     std::vector<uintlen_t> &colors,
                     uintlen_t &count) noexcept {
  std::vector<basic_index_range_t<version_t{}>> tls;
  for (uintlen_t i{}; i < ps.size(); ++i)
    tls.push_back(
        basic_index_range_t<version_t{}>{pb[size_t(i)], ps[size_t(i)]});
  auto [c, n] = color_timeline<version_t{}>(tls);
  colors = std::move(c);
  count = n;
}
inline char gh_outcome(uintlen_t thriving, uintlen_t withered) noexcept {
  if (withered >= 4)
    return 'L';
  return thriving >= gh_goal && withered == 0 ? 'W' : 'p';
}
struct gh_state_t {
  std::vector<uintlen_t> pb{}, ps{};
  uintlen_t week{}, tick{};
  bool pane{false}, quit{false};
  std::string msg{"schedule the blooms -- ten thriving, three beds, no frost"};
  uintlen_t cover() const noexcept {
    for (uintlen_t i = pb.size(); i-- > 0;)
      if (pb[size_t(i)] <= week && week < pb[size_t(i)] + ps[size_t(i)])
        return i;
    return uintlen_t(-1);
  }
};
inline void gh_load(gh_state_t &st) noexcept { st = gh_state_t{}; }
inline void gh_uproot(gh_state_t &st, uintlen_t i) noexcept {
  st.pb.erase(st.pb.begin() + intlen_t(i));
  st.ps.erase(st.ps.begin() + intlen_t(i));
}
inline void gh_apply_key(gh_state_t &st, char key) noexcept {
  const uintlen_t i =
      key == 'e' || key == 's' || key == 'x' ? st.cover() : uintlen_t(0);
  switch (key) {
  case 'h':
    st.week = (st.week + gh_weeks - 1) % gh_weeks;
    st.msg = "week back";
    return;
  case 'l':
    st.week = (st.week + 1) % gh_weeks;
    st.msg = "week on";
    return;
  case 'p':
    if (st.pb.size() >= gh_maxplants) {
      st.msg = "the bench is full ( twelve )";
      return;
    }
    st.pb.push_back(st.week);
    st.ps.push_back(gh_weeks - st.week < 4 ? gh_weeks - st.week : 4);
    st.msg = "a bloom opens at week " + std::to_string(unsigned(st.week));
    return;
  case 'e':
    if (i == uintlen_t(-1))
      st.msg = "no bloom covers this week";
    else if (st.pb[size_t(i)] + st.ps[size_t(i)] >= gh_weeks)
      st.msg = "the season ends here";
    else {
      ++st.ps[size_t(i)];
      st.msg = "the bloom runs a week longer";
    }
    return;
  case 's':
    if (i == uintlen_t(-1))
      st.msg = "no bloom covers this week";
    else if (st.ps[size_t(i)] > 1) {
      --st.ps[size_t(i)];
      st.msg = "the bloom closes earlier";
    } else {
      gh_uproot(st, i);
      st.msg = "the last week closed -- gone";
    }
    return;
  case 'x':
    if (i == uintlen_t(-1))
      st.msg = "no bloom covers this week";
    else {
      gh_uproot(st, i);
      st.msg = "uprooted";
    }
    return;
  case 'g':
    st.pane = !st.pane;
    st.msg = st.pane ? "pane up" : "pane down";
    return;
  case 'r':
    gh_load(st);
    return;
  case 'q':
    st.quit = true;
    return;
  default:
    st.msg = key == '.' || key == ' '
                 ? std::string("the season stands still")
                 : std::string("the key '") + key + "' ? try hl p esx g r q";
    return;
  }
}
inline void gh_pad(std::string &out, const std::string &text) noexcept {
  std::string line = text.size() > 80 ? text.substr(0, 80) : text;
  for (char &c : line)
    if (c < 32 || c > 126)
      c = '.';
  line.append(80 - line.size(), ' ');
  out += line;
  out += '\n';
}
inline std::string gh_digest_of(uintlen_t week, uintlen_t plants,
                                uintlen_t thriving, uintlen_t withered,
                                uintlen_t peak, char o) noexcept {
  std::string d = "[D] w" + std::to_string(unsigned(week));
  d += " p" + std::to_string(unsigned(plants)) + " t" +
       std::to_string(unsigned(thriving));
  return d + " x" + std::to_string(unsigned(withered)) + " c" +
         std::to_string(unsigned(peak)) + " o" + o;
}
inline void gh_render(const gh_state_t &st, std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const char pulse[4] = {'|', '/', '-', '\\'};
  const std::string title =
      std::string("GLASSHOUSE -- the bloom bed scheduler ") +
      pulse[st.tick % 4];
  gh_pad(out, std::string(80, ' ').replace((80 - title.size()) / 2,
                                           title.size(), title));
  gh_pad(out, "");
  gh_pad(out, " keys: h/l=week p=plant e=extend s=shorten x=uproot g=pane "
              "r=reset q=quit");
  gh_pad(
      out,
      " the drill: ten thriving blooms , three beds , none in the cold frame");
  std::string ruler = " wk   ", mark = "      ";
  for (uintlen_t w{}; w < gh_weeks; ++w) {
    ruler += w < 10 ? std::string("  ") + char('0' + w)
                    : std::string("  ") + char('a' + (w - 10));
    mark += w == st.week ? "  ^" : "   ";
  }
  gh_pad(out, ruler);
  gh_pad(out, mark);
  std::vector<uintlen_t> col;
  uintlen_t cnt{}, thriving{}, withered{};
  gh_price(st.pb, st.ps, col, cnt);
  for (uintlen_t c : col) {
    if (c < gh_beds)
      ++thriving;
    else
      ++withered;
  }
  for (uintlen_t i{}; i < gh_maxplants; ++i) {
    if (i >= st.pb.size()) {
      gh_pad(out, "");
      continue;
    }
    const uintlen_t c = col.size() > i ? col[size_t(i)] : uintlen_t(0);
    const char bed = c < gh_beds ? char('a' + c) : '!';
    const char fill = c < gh_beds ? bed : 'x';
    std::string line = std::string("p") +
                       (i < 10 ? std::string("0") + char('0' + i)
                               : std::to_string(unsigned(i))) +
                       ' ' + bed + ' ';
    for (uintlen_t w{}; w < gh_weeks; ++w)
      line += st.pb[size_t(i)] <= w && w < st.pb[size_t(i)] + st.ps[size_t(i)]
                  ? std::string(3, fill)
                  : "   ";
    gh_pad(out, line);
  }
  gh_pad(out, " blooms " + std::to_string(unsigned(st.pb.size())) +
                  " | thriving " + std::to_string(unsigned(thriving)) +
                  " | withered " + std::to_string(unsigned(withered)) +
                  " | beds 3 | peak " + std::to_string(unsigned(cnt)) +
                  " | week " + std::to_string(unsigned(st.week)));
  gh_pad(out, std::string(" note: ") + st.msg);
  if (st.pane) {
    std::string t = " pane: beds ";
    for (uintlen_t i{}; i < col.size(); ++i)
      t += col[size_t(i)] < gh_beds ? char('0' + col[size_t(i)]) : '!';
    gh_pad(out, t + " ( color_timeline )");
  } else
    gh_pad(
        out,
        " the law: color_timeline sweeps first-fit -- past bed c is the frost");
  const char o = gh_outcome(thriving, withered);
  if (o == 'W')
    gh_pad(out, " THE GLASSHOUSE OVERFLOWS -- ten blooms thriving , no frost");
  else if (o == 'L')
    gh_pad(out, " THE COLD FRAME IS FULL -- the frost claims the garden");
  else
    gh_pad(out, " keep planting -- the beds want ten .");
  gh_pad(out, gh_digest_of(st.week, uintlen_t(st.pb.size()), thriving, withered,
                           cnt, o));
  while (out.size() < gh_frame_bytes)
    gh_pad(out, "");
  out.resize(gh_frame_bytes);
}
inline bool gh_audit_frames(const std::string &frames, uintlen_t expect,
                            const char *&why) noexcept {
  why = "";
  if (frames.size() % gh_frame_bytes ||
      frames.size() / gh_frame_bytes != expect) {
    why = "the stream is not the expected count of whole 1951-byte frames";
    return false;
  }
  for (uintlen_t f{}; f < expect; ++f) {
    const std::string one = frames.substr(f * gh_frame_bytes, gh_frame_bytes);
    if (one.compare(0, 7, "\x1b[2J\x1b[H")) {
      why = "a broken frame lead";
      return false;
    }
    for (uintlen_t p = 7; p < one.size(); ++p) {
      const uintlen_t b = uintlen_t(static_cast<unsigned char>(one[size_t(p)]));
      if (b == 0x1bu || (b < 0x20u && b != uintlen_t('\n')) ||
          ((p - 7) % 81 == 80 && b != uintlen_t('\n'))) {
        why = "a stray escape , control byte , or ragged line";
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
inline uint64_t gh_next(uint64_t &s) noexcept {
  s = s * 6364136223846793005ULL + 1442695040888963407ULL;
  uint64_t z = (s ^ (s >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  return z ^ (z >> 31);
}
} // namespace glasshouse_detail

// the app face : the closure 's captures ARE the garden state .
inline tui_app_t make_glasshouse_app() noexcept {
  glasshouse_detail::gh_state_t st{};
  glasshouse_detail::gh_load(st);
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      glasshouse_detail::gh_apply_key(st, key);
    ++st.tick;
    glasshouse_detail::gh_render(st, io);
    if (st.quit) {
      const std::string bye = "GLASSHOUSE closed -- the blooms rest";
      io.replace(
          uintlen_t(7), 80,
          std::string(80, ' ').replace((80 - bye.size()) / 2, bye.size(), bye));
      return false;
    }
    return true;
  };
  return app;
}
namespace glasshouse_detail {
// THE INDEPENDENT MODEL : my own sweep ( sort by ( key , index ) + LIFO
// free list ) -- no lib types , no lib calls .
inline void gh_model(const std::vector<uintlen_t> &pb,
                     const std::vector<uintlen_t> &ps,
                     std::vector<uintlen_t> &ret, uintlen_t &count) noexcept {
  const uintlen_t n = uintlen_t(pb.size());
  ret.assign(n, uintlen_t(-1));
  std::vector<std::pair<uintlen_t, uintlen_t>> ev;
  for (uintlen_t i{}; i < n; ++i)
    if (ps[size_t(i)]) {
      ev.push_back({pb[size_t(i)] * 2 + 1, i * 2 + 1});
      ev.push_back({(pb[size_t(i)] + ps[size_t(i)]) * 2, i * 2});
    }
  std::sort(ev.begin(), ev.end());
  std::vector<uintlen_t> free_list(n + 1, 0);
  uintlen_t ptr{};
  count = 0;
  for (const auto &e : ev) {
    const uintlen_t i = e.second >> 1;
    if (e.second & 1) {
      free_list[ptr] = count;
      if (!ptr) {
        ++count;
        ++ptr;
      }
      ret[size_t(i)] = free_list[--ptr];
    } else {
      free_list[ptr++] = ret[size_t(i)];
    }
  }
}
inline void gh_model_step(std::vector<uintlen_t> &pb,
                          std::vector<uintlen_t> &ps, uintlen_t &week,
                          char key) noexcept {
  auto cover = [&]() -> uintlen_t {
    for (uintlen_t i = pb.size(); i-- > 0;)
      if (pb[size_t(i)] <= week && week < pb[size_t(i)] + ps[size_t(i)])
        return i;
    return uintlen_t(-1);
  };
  const uintlen_t i =
      key == 'e' || key == 's' || key == 'x' ? cover() : uintlen_t(0);
  if (key == 'h')
    week = (week + gh_weeks - 1) % gh_weeks;
  else if (key == 'l')
    week = (week + 1) % gh_weeks;
  else if (key == 'p' && pb.size() < gh_maxplants) {
    pb.push_back(week);
    ps.push_back(gh_weeks - week < 4 ? gh_weeks - week : 4);
  } else if (key == 'e' && i != uintlen_t(-1) &&
             pb[size_t(i)] + ps[size_t(i)] < gh_weeks) {
    ++ps[size_t(i)];
  } else if (key == 's' && i != uintlen_t(-1)) {
    if (ps[size_t(i)] > 1)
      --ps[size_t(i)];
    else {
      pb.erase(pb.begin() + intlen_t(i));
      ps.erase(ps.begin() + intlen_t(i));
    }
  } else if (key == 'x' && i != uintlen_t(-1)) {
    pb.erase(pb.begin() + intlen_t(i));
    ps.erase(ps.begin() + intlen_t(i));
  } else if (key == 'r') {
    pb.clear();
    ps.clear();
    week = 0;
  }
}
inline std::string gh_model_digest(const std::vector<uintlen_t> &pb,
                                   const std::vector<uintlen_t> &ps,
                                   uintlen_t week) noexcept {
  std::vector<uintlen_t> col;
  uintlen_t cnt{}, t{}, x{};
  gh_model(pb, ps, col, cnt);
  for (uintlen_t c : col) {
    if (c < gh_beds)
      ++t;
    else
      ++x;
  }
  return gh_digest_of(week, uintlen_t(pb.size()), t, x, cnt, gh_outcome(t, x));
}
inline int gh_fact(bool ok, const char *d, int &t, int &f) {
  ++t;
  if (ok) {
    std::printf("glasshouse: %s ... PASS\n", d);
    return 0;
  }
  ++f;
  std::printf("glasshouse: %s ... FAIL\n", d);
  return 1;
}
inline int run_glasshouse_facts() noexcept {
  using namespace glasshouse_detail;
  int total = 0, failed = 0;
  std::vector<uintlen_t> col;
  uintlen_t cnt{};
  gh_price({0, 2}, {2, 2}, col, cnt);
  const bool t1 = cnt == 1 && col[0] == 0 && col[1] == 0;
  gh_price({0, 1}, {3, 3}, col, cnt);
  gh_fact(t1 && cnt == 2 && col[0] == 0 && col[1] == 1,
          "the sweep tables: disjoint blooms share a bed , overlapping do not",
          total, failed);
  gh_price({0, 1, 2}, {5, 4, 3}, col, cnt);
  const bool t2 = cnt == 3 && col[0] == 0 && col[1] == 1 && col[2] == 2;
  gh_price({0, 2, 4}, {8, 3, 2}, col, cnt);
  gh_fact(t2 && cnt == 3 && col[0] == 0 && col[1] == 1 && col[2] == 2,
          "a triple overlap and nested blooms both price three beds", total,
          failed);
  gh_price({0, 1, 5}, {3, 4, 2}, col, cnt);
  gh_fact(cnt == 2 && col[0] == 0 && col[1] == 1 && col[2] == 1,
          "bed reuse: [5,7) reclaims bed b", total, failed);
  gh_price({5}, {0}, col, cnt);
  gh_fact(cnt == 0 && col.size() == 1 && col[0] == uintlen_t(-1),
          "an empty timeline stays uncolored ( -1 )", total, failed);
  std::vector<std::vector<uintlen_t>> path(3), tri(3);
  path[0].push_back(1);
  path[1].push_back(0);
  path[1].push_back(2);
  path[2].push_back(1);
  tri[0].push_back(1);
  tri[0].push_back(2);
  tri[1].push_back(0);
  tri[1].push_back(2);
  tri[2].push_back(0);
  tri[2].push_back(1);
  const auto [cp, np] =
      color_graph_greedy<version_t{}>(make_basic_forest<version_t{}>(path));
  const auto [ct, nt] =
      color_graph_greedy<version_t{}>(make_basic_forest<version_t{}>(tri));
  gh_fact(np == 2 && cp[0] == 0 && cp[1] == 1 && cp[2] == 0 && nt == 3 &&
              ct[1] == 1,
          "the greedy face: a path takes 2 colors , a triangle 3", total,
          failed);
  tui_app_t app = make_glasshouse_app();
  std::string fr;
  tui_host_t::run_scripted(app, "", 5, fr);
  gh_fact(gh_last_digest(fr) == "[D] w0 p0 t0 x0 c0 op",
          "the opening garden: no blooms , no beds", total, failed);
  tui_host_t::run_scripted(app, "ppp", 0, fr);
  gh_fact(gh_last_digest(fr) == "[D] w0 p3 t3 x0 c3 op",
          "three blooms on week 0 fill beds a b c", total, failed);
  tui_app_t app2 = make_glasshouse_app();
  tui_host_t::run_scripted(app2, "pppppppp", 0, fr);
  gh_fact(gh_last_digest(fr) == "[D] w0 p8 t3 x5 c8 oL",
          "eight blooms on one week: five wither ( L )", total, failed);
  tui_app_t app3 = make_glasshouse_app();
  tui_host_t::run_scripted(app3, "pllllpe", 0, fr);
  gh_fact(gh_last_digest(fr) == "[D] w4 p2 t2 x0 c1 op",
          "script pllllpe: touching blooms share bed a", total, failed);
  tui_host_t::run_scripted(app3, "r", 0, fr);
  tui_host_t::run_scripted(app3, "ppss", 0, fr);
  gh_fact(gh_last_digest(fr) == "[D] w0 p2 t2 x0 c2 op",
          "script ppss: shortening keeps both thriving", total, failed);
  tui_app_t app4 = make_glasshouse_app();
  tui_host_t::run_scripted(app4, "pppllllpppllllpppllllp", 3, fr);
  gh_fact(gh_last_digest(fr) == "[D] w12 p10 t10 x0 c3 oW" &&
              fr.find("THE GLASSHOUSE OVERFLOWS") != std::string::npos,
          "THE WIN: the 22-key relay plants ten thriving blooms ( W )", total,
          failed);
  tui_app_t a2 = make_glasshouse_app(), a3 = make_glasshouse_app();
  std::string fa, fb;
  tui_host_t::run_scripted(a2, "plpepg.rh.", 4, fa);
  tui_host_t::run_scripted(a3, "plpepg.rh.", 4, fb);
  const char *why = "";
  gh_fact(fa == fb && gh_audit_frames(fa, 14, why),
          "the 10-key play twice: byte-identical , 14 frames audit clean",
          total, failed);
  tui_host_t host;
  tui_app_t a4 = make_glasshouse_app();
  std::string cap;
  host.run_piped(a4, "pq", 30, cap);
  gh_fact(cap.size() >= gh_frame_bytes &&
              cap.find("GLASSHOUSE closed") != std::string::npos &&
              cap.substr(cap.size() - gh_frame_bytes)
                      .compare(0, 7, "\x1b[2J\x1b[H") == 0,
          "the piped face: the capture ends in the whole goodbye frame", total,
          failed);
  std::printf("glasshouse facts: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}
// >= 500 deterministic seeded checks : the kernel colors vs my own sweep
// + the peak and clash laws , and key scripts vs the model .
inline int run_glasshouse_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  using namespace glasshouse_detail;
  uint64_t state = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks = 0, fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 1000;
  for (uintlen_t round{}; round < rounds; ++round) {
    const uintlen_t n = uintlen_t(1 + gh_next(state) % gh_maxplants);
    std::vector<uintlen_t> pb, ps;
    for (uintlen_t i{}; i < n; ++i) {
      pb.push_back(uintlen_t(gh_next(state) % gh_weeks));
      ps.push_back(uintlen_t(1 + gh_next(state) % 8));
    }
    std::vector<uintlen_t> col, mc;
    uintlen_t cnt{}, mn{};
    gh_price(pb, ps, col, cnt);
    gh_model(pb, ps, mc, mn);
    ++checks;
    bool ok = cnt == mn && col.size() == mc.size();
    for (uintlen_t i{}; i < n && ok; ++i)
      ok = col[size_t(i)] == mc[size_t(i)];
    uintlen_t peak{};
    for (uintlen_t w{}; w < gh_weeks + 8; ++w) {
      uintlen_t load{};
      for (uintlen_t i{}; i < n; ++i)
        if (pb[size_t(i)] <= w && w < pb[size_t(i)] + ps[size_t(i)])
          ++load;
      peak = peak > load ? peak : load;
    }
    ok = ok && cnt == peak;
    for (uintlen_t i{}; i < n && ok; ++i)
      for (uintlen_t j{}; j < n && ok; ++j)
        if (i != j && pb[size_t(i)] < pb[size_t(j)] + ps[size_t(j)] &&
            pb[size_t(j)] < pb[size_t(i)] + ps[size_t(i)])
          ok = col[size_t(i)] != col[size_t(j)];
    if (!ok)
      ++fails;
  }
  const std::string key_bag = "hlpesxgr.";
  for (uintlen_t round{}; round < 200; ++round) {
    std::vector<uintlen_t> pb, ps;
    uintlen_t week{};
    std::string script;
    const uintlen_t len = uintlen_t(6 + gh_next(state) % 25);
    for (uintlen_t idx{}; idx < len; ++idx)
      script += key_bag[size_t(gh_next(state) % key_bag.size())];
    tui_app_t app = make_glasshouse_app();
    std::string fr;
    tui_host_t::run_scripted(app, script, 3, fr);
    for (char k : script)
      gh_model_step(pb, ps, week, k);
    ++checks;
    if (gh_last_digest(fr) != gh_model_digest(pb, ps, week))
      ++fails;
    const char *why = "";
    ++checks;
    if (!gh_audit_frames(fr, uintlen_t(script.size() + 3), why))
      ++fails;
  }
  std::printf("glasshouse self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(fails);
}
} // namespace glasshouse_detail
inline int run_glasshouse() noexcept {
  return glasshouse_detail::run_glasshouse_facts() |
         glasshouse_detail::run_glasshouse_selffuzz(600, 0x676c6173733163ULL);
}
} // namespace mjz::graph_ns::test_ns
// THE NORMALIZED MAIN : the cmake wrapper ( tus/<slug>.cpp ) calls this face .
namespace mjz::graph_ns::test_ns {
inline int
run_test_graph_users_tui_idea_comp_agent_c_usage_glasshouse(int argc,
                                                            char **argv) {
  (void)argc;
  (void)argv;
  return glasshouse_detail::run_glasshouse_facts();
}
} // namespace mjz::graph_ns::test_ns
#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_c_glasshouse_FILE_
