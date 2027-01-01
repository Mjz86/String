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
// usage_snowmelt.hpp -- AGENT G / project 3 : SNOWMELT , the thaw wave
// bench . a 4x5 slope of twenty snow cells ; the player carves melt
// channels ( arrows to a neighbour , any direction ) and EVERY step the
// REAL lib toposort ( calculate_acyclic_graph_sequenced_components ,
// toposort_acyclic.hpp ) re-runs over the live CSR : wave 1 = the source
// cells , each wave melts what the last freed , a CYCLE freezes its
// cells at wave 0 ( the order tail reads -1 ) . the goal : fit the thaw
// into exactly 5 waves over at least 16 channels , nothing frozen .
// keys : hjkl move , wasd carve a channel cursor->neighbour , r , q .
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_g_snowmelt_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_g_snowmelt_FILE_
#include "../../../../toposort_acyclic.hpp"
#include "../../../tui_host.hpp"
#include <cstdio>
#include <string>
#include <vector>
namespace mjz::graph_ns::test_ns {
namespace snowmelt_detail {
using namespace mjz;
using namespace mjz::graph_ns;
using sm_forest_t = traversal_result_t<version_t{}>;
inline constexpr uintlen_t sm_rows_n = 4, sm_cols_n = 5, sm_nodes = 20;
inline constexpr uintlen_t sm_frame_bytes = uintlen_t(7 + 24 * 81);
struct sm_state_t {
  bool e[4][5]{}, w[4][5]{}, s[4][5]{}, n[4][5]{};
  uintlen_t row{}, col{}, tick{};
  bool quit{false};
  std::string msg{"carve the channels -- fit the thaw into 5 waves"};
  uintlen_t channels() const noexcept {
    uintlen_t k{};
    for (uintlen_t r{}; r < sm_rows_n; ++r)
      for (uintlen_t c{}; c < sm_cols_n; ++c)
        k += uintlen_t(e[r][c]) + uintlen_t(w[r][c]) + uintlen_t(s[r][c]) +
             uintlen_t(n[r][c]);
    return k;
  }
};
// the live CSR : one row per cell , the carved channels in e w s n order .
inline std::vector<std::vector<uintlen_t>>
sm_adj(const sm_state_t &st) noexcept {
  std::vector<std::vector<uintlen_t>> rows(sm_nodes);
  for (uintlen_t r{}; r < sm_rows_n; ++r)
    for (uintlen_t c{}; c < sm_cols_n; ++c) {
      const uintlen_t v = r * sm_cols_n + c;
      if (c + 1 < sm_cols_n && st.e[r][c])
        rows[size_t(v)].push_back(v + 1);
      if (c && st.w[r][c])
        rows[size_t(v)].push_back(v - 1);
      if (r + 1 < sm_rows_n && st.s[r][c])
        rows[size_t(v)].push_back(v + sm_cols_n);
      if (r && st.n[r][c])
        rows[size_t(v)].push_back(v - sm_cols_n);
    }
  return rows;
}
// THE LIVE KERNEL : the fresh sequenced toposort over the live channels ,
// answering { 2n : the wave per cell ( 0 = frozen ) + the order tail } .
inline std::pair<std::vector<intlen_t>, uintlen_t>
sm_sort(const sm_state_t &st) noexcept {
  const sm_forest_t forest = make_basic_forest<version_t{}>(sm_adj(st));
  auto r = calculate_acyclic_graph_sequenced_components<version_t{}>(forest);
  return {std::move(r.first), uintlen_t(r.second)};
}
inline std::string sm_digest_of(uintlen_t waves, uintlen_t chan,
                                uintlen_t blocked, uintlen_t streams,
                                uintlen_t tick) noexcept {
  return "[D] w" + std::to_string(unsigned(waves)) + " c" +
         std::to_string(unsigned(chan)) + " b" +
         std::to_string(unsigned(blocked)) + " s" +
         std::to_string(unsigned(streams)) + " t" +
         std::to_string(unsigned(tick));
}
inline void sm_apply_key(sm_state_t &st, char key) noexcept {
  int dr = 0, dc = 0;
  const uintlen_t r = st.row, c = st.col;
  if (key == 'h')
    dc = -1;
  else if (key == 'l')
    dc = 1;
  else if (key == 'k')
    dr = -1;
  else if (key == 'j')
    dr = 1;
  else if (key == 'w' && r) {
    st.n[r][c] = !st.n[r][c];
    st.msg = "the channel turns";
  } else if (key == 'a' && c) {
    st.w[r][c] = !st.w[r][c];
    st.msg = "the channel turns";
  } else if (key == 's' && r + 1 < sm_rows_n) {
    st.s[r][c] = !st.s[r][c];
    st.msg = "the channel turns";
  } else if (key == 'd' && c + 1 < sm_cols_n) {
    st.e[r][c] = !st.e[r][c];
    st.msg = "the channel turns";
  } else if (key == 'w' || key == 'a' || key == 's' || key == 'd')
    st.msg = "the melt cannot leave the slope there";
  else if (key == 'r')
    st = sm_state_t{};
  else if (key == 'q')
    st.quit = true;
  else
    st.msg = std::string("the key '") + key + "' is not on the slope";
  if (dr || dc) {
    if (unsigned(int(st.row) + dr) >= sm_rows_n ||
        unsigned(int(st.col) + dc) >= sm_cols_n)
      st.msg = "the edge of the slope -- the cursor stays";
    else {
      st.row = uintlen_t(int(st.row) + dr);
      st.col = uintlen_t(int(st.col) + dc);
      st.msg = "the cursor rides on";
    }
  }
}
inline void sm_pad(std::string &out, const std::string &text) noexcept {
  std::string line = text;
  for (char &c : line)
    if (c < 32 || c > 126)
      c = '.';
  line.resize(80, ' ');
  out += line;
  out += '\n';
}
inline void sm_render(const sm_state_t &st, std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const std::string title = "SNOWMELT -- the thaw wave bench";
  sm_pad(out, std::string(80, ' ').replace((80 - title.size()) / 2,
                                           title.size(), title));
  sm_pad(out, " keys: hjkl move wasd=channel cursor->neighbour r=reset q=quit");
  const auto sort = sm_sort(st);
  const auto &seq = sort.first;
  const uintlen_t waves = sort.second;
  uintlen_t blocked{}, streams{};
  for (uintlen_t v{}; v < sm_nodes; ++v)
    blocked += uintlen_t(!seq[size_t(v)]),
        streams += uintlen_t(seq[size_t(v)] == 1);
  for (uintlen_t r{}; r < sm_rows_n; ++r) {
    std::string line = "  ";
    for (uintlen_t c{}; c < sm_cols_n; ++c) {
      const uintlen_t v = r * sm_cols_n + c, wv = uintlen_t(seq[size_t(v)]);
      const char b = c ? (st.e[r][c - 1] ? (st.w[r][c] ? 'x' : '>')
                                         : (st.w[r][c] ? '<' : ' '))
                       : ' ';
      const char wc = wv ? char(wv < 10 ? '0' + wv : 'a' + wv - 10) : 'X';
      line += b;
      line += (st.row == r && st.col == c) ? std::string("[") + wc + "]"
                                           : std::string(" ") + wc + " ";
    }
    sm_pad(out, line);
    if (r + 1 < sm_rows_n) {
      std::string ar = "  ";
      for (uintlen_t c{}; c < sm_cols_n; ++c) {
        const char a = st.s[r][c] ? (st.n[r + 1][c] ? 'x' : 'v')
                                  : (st.n[r + 1][c] ? '^' : ' ');
        ar += std::string("  ") + a + " ";
      }
      sm_pad(out, ar);
    }
  }
  sm_pad(out, " map: [X]=frozen 1-9a-k=the wave , ><^v channels , x both ways");
  sm_pad(out, " waves " + std::to_string(unsigned(waves)) + " | channels " +
                  std::to_string(unsigned(st.channels())) + " | frozen " +
                  std::to_string(unsigned(blocked)) + " | sources " +
                  std::to_string(unsigned(streams)) + " | tick " +
                  std::to_string(unsigned(st.tick)));
  std::string ord = " order :";
  for (uintlen_t i = sm_nodes; i < 2 * sm_nodes; ++i)
    ord += seq[size_t(i)] < 0 ? std::string(" .")
                              : " " + std::to_string(unsigned(seq[size_t(i)]));
  sm_pad(out, ord);
  sm_pad(out, " note: " + st.msg);
  sm_pad(out, " the law: wave 1 melts the sources , each wave melts what the "
              "last freed");
  if (waves == 5 && st.channels() >= 16 && blocked == 0)
    sm_pad(out, " THE THAW FITS THE WINDOW -- 5 waves over 16 channels");
  sm_pad(out, sm_digest_of(waves, st.channels(), blocked, streams, st.tick));
  while (out.size() < sm_frame_bytes)
    sm_pad(out, "");
  out.resize(sm_frame_bytes);
}
inline bool sm_audit_frames(const std::string &frames, uintlen_t expect_count,
                            const char *&why) noexcept {
  why = "";
  if (frames.size() % sm_frame_bytes != 0 ||
      frames.size() / sm_frame_bytes != expect_count) {
    why = "bad frame count";
    return false;
  }
  for (uintlen_t frame = 0; frame < expect_count; ++frame) {
    const std::string one =
        frames.substr(uintlen_t(frame) * sm_frame_bytes, sm_frame_bytes);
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
inline std::string sm_last_digest(const std::string &frames) noexcept {
  if (frames.size() < sm_frame_bytes)
    return "";
  const std::string last =
      frames.substr(frames.size() - sm_frame_bytes, sm_frame_bytes);
  const uintlen_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  std::string out = last.substr(hit, last.find('\n', hit) - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}
inline uint64_t sm_next(uint64_t &state) noexcept {
  state = state * 6364136223846793005ULL + 1442695040888963407ULL;
  uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  return z ^ (z >> 31);
}
// THE INDEPENDENT MODEL : the author 's own Kahn waves + key handling ,
// no lib types , no lib calls .
struct sm_model_t {
  bool e[4][5]{}, w[4][5]{}, s[4][5]{}, n[4][5]{};
  uintlen_t row{}, col{}, tick{};
  void mkahn(uintlen_t seq[20], uintlen_t &waves) const noexcept {
    uintlen_t nb[20][4], nn[20]{}, indeg[20]{};
    for (uintlen_t r{}; r < 4; ++r)
      for (uintlen_t c{}; c < 5; ++c) {
        const uintlen_t v = r * 5 + c;
        if (c + 1 < 5 && e[r][c])
          nb[v][nn[v]++] = v + 1;
        if (c && w[r][c])
          nb[v][nn[v]++] = v - 1;
        if (r + 1 < 4 && s[r][c])
          nb[v][nn[v]++] = v + 5;
        if (r && n[r][c])
          nb[v][nn[v]++] = v - 5;
      }
    for (uintlen_t v{}; v < 20; ++v)
      for (uintlen_t i{}; i < nn[v]; ++i)
        indeg[nb[v][i]]++;
    for (uintlen_t v{}; v < 20; ++v)
      seq[v] = 0;
    uintlen_t q[20], head{};
    for (uintlen_t v{}; v < 20; ++v)
      if (!indeg[v]) {
        q[head++] = v;
        seq[v] = 1;
      }
    uintlen_t tail{};
    waves = head ? 1u : 0u;
    while (tail < head) {
      const uintlen_t nd = head;
      while (tail < nd) {
        const uintlen_t u = q[tail++];
        for (uintlen_t i{}; i < nn[u]; ++i)
          if (!--indeg[nb[u][i]]) {
            q[head++] = nb[u][i];
            seq[nb[u][i]] = waves + 1;
          }
      }
      if (tail < head)
        ++waves;
    }
  }
  void step(char k) noexcept {
    int dr = 0, dc = 0;
    if (k == 'h')
      dc = -1;
    else if (k == 'l')
      dc = 1;
    else if (k == 'k')
      dr = -1;
    else if (k == 'j')
      dr = 1;
    else if (k == 'w' && row)
      n[row][col] = !n[row][col];
    else if (k == 'a' && col)
      w[row][col] = !w[row][col];
    else if (k == 's' && row + 1 < 4)
      s[row][col] = !s[row][col];
    else if (k == 'd' && col + 1 < 5)
      e[row][col] = !e[row][col];
    else if (k == 'r')
      *this = sm_model_t{};
    if ((dr || dc) && unsigned(int(row) + dr) < 4 &&
        unsigned(int(col) + dc) < 5) {
      row = uintlen_t(int(row) + dr);
      col = uintlen_t(int(col) + dc);
    }
    ++tick;
  }
  std::string digest() const noexcept {
    uintlen_t seq[20], waves{}, chan{}, blocked{}, streams{};
    mkahn(seq, waves);
    for (uintlen_t r{}; r < 4; ++r)
      for (uintlen_t c{}; c < 5; ++c)
        chan += uintlen_t(e[r][c]) + uintlen_t(w[r][c]) + uintlen_t(s[r][c]) +
                uintlen_t(n[r][c]);
    for (uintlen_t v{}; v < 20; ++v) {
      blocked += uintlen_t(!seq[v]);
      streams += uintlen_t(seq[v] == 1);
    }
    return sm_digest_of(waves, chan, blocked, streams, tick);
  }
};
} // namespace snowmelt_detail
// the app face : the closure 's captures ARE the bench state .
inline tui_app_t make_snowmelt_app() noexcept {
  snowmelt_detail::sm_state_t st{};
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      snowmelt_detail::sm_apply_key(st, key);
    ++st.tick;
    snowmelt_detail::sm_render(st, io);
    if (st.quit) {
      const std::string bye = "SNOWMELT closed -- the slope rests";
      io.replace(
          uintlen_t(7), 80,
          std::string(80, ' ').replace((80 - bye.size()) / 2, bye.size(), bye));
      return false;
    }
    return true;
  };
  return app;
}
namespace snowmelt_detail {
inline int sm_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  if (!ok)
    ++failed;
  std::printf("snowmelt: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  return ok ? 0 : 1;
}
inline int run_snowmelt_facts() noexcept {
  int total = 0, failed = 0;
  const auto pin = [&](const char *script, uintlen_t settle, const char *want,
                       const char *banner, const char *desc) noexcept {
    tui_app_t app = make_snowmelt_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, settle, frames);
    const std::string last =
        frames.substr(frames.size() - sm_frame_bytes, sm_frame_bytes);
    sm_fact(sm_last_digest(frames) == want &&
                (!banner || last.find(banner) != std::string::npos),
            desc, total, failed);
  };
  auto topo = [](const std::vector<std::vector<uintlen_t>> &rows) {
    const sm_forest_t forest = make_basic_forest<version_t{}>(rows);
    auto r = calculate_acyclic_graph_topological_sort_components<version_t{}>(
        forest);
    return std::pair<std::vector<uintlen_t>, uintlen_t>(std::move(r.first),
                                                        uintlen_t(r.second));
  };
  {
    const auto chain = topo(std::vector<std::vector<uintlen_t>>{{1}, {2}, {}});
    const auto cyc = topo(std::vector<std::vector<uintlen_t>>{{1}, {0}});
    const auto mix = topo(std::vector<std::vector<uintlen_t>>{{1}, {0}, {}});
    sm_fact(chain.second == 3 && chain.first[0] == 0 && chain.first[1] == 1 &&
                chain.first[2] == 2 && cyc.second == 0 &&
                cyc.first[0] == uintlen_t(-1) &&
                cyc.first[1] == uintlen_t(-1) && mix.second == 1 &&
                mix.first[0] == 2 && mix.first[1] == uintlen_t(-1),
            "the tiny graphs: the chain runs 3 waves ( order 0 1 2 ) , the "
            "2-cycle freezes ( 0 waves , order -1 -1 ) , the mixed melts the "
            "free cell",
            total, failed);
  }
  {
    const sm_forest_t f = make_basic_forest<version_t{}>(
        std::vector<std::vector<uintlen_t>>{{1, 2}, {3}, {3}, {}});
    auto d =
        calculate_acyclic_graph_topological_sort_components<version_t{}>(f);
    auto q = calculate_acyclic_graph_sequenced_components<version_t{}>(f);
    sm_fact(uintlen_t(d.second) == 3 && d.first[0] == 0 && d.first[3] == 3 &&
                uintlen_t(q.second) == 3 && q.first[0] == 1 &&
                q.first[1] == 2 && q.first[2] == 2 && q.first[3] == 3,
            "the diamond: order 0 1 2 3 over 3 waves , the sequenced kernel "
            "numbers the waves 1 2 2 3",
            total, failed);
  }
  pin("", 1, "[D] w1 c0 b0 s20 t1", "order : 0 1 2 3 4 5",
      "the bare slope: one wave , 20 sources , the order is the index order");
  pin("s", 0, "[D] w2 c1 b0 s19 t1", nullptr,
      "a single south channel: 2 waves , 19 sources");
  pin("dldldld", 0, "[D] w5 c4 b0 s16 t7", nullptr,
      "one row chained: 5 waves already , but only 4 channels -- not the win");
  pin("dla", 0, "[D] w1 c2 b2 s18 t3", nullptr,
      "dla: the two-way channel is a cycle -- 2 cells frozen at wave 0");
  pin("dldldldjhhhhdldldldjhhhhdldldldjhhhhdldldld", 0, "[D] w5 c16 b0 s4 t43",
      "THE THAW FITS THE WINDOW",
      "the 43-key win script: four row chains , 5 waves , 16 channels");
  pin("dldr", 0, "[D] w1 c0 b0 s20 t1", nullptr,
      "'r' restores the bare slope ( the reset lands the tick back at 1 )");
  {
    tui_app_t a = make_snowmelt_app(), b = make_snowmelt_app(),
              c = make_snowmelt_app();
    std::string fa, fb, fc;
    tui_host_t::run_scripted(a, "dsldjk", 4, fa);
    tui_host_t::run_scripted(b, "dsldjk", 4, fb);
    tui_host_t::run_scripted(c, "wasd", 2, fc);
    const char *why = "";
    sm_fact(fa == fb && sm_audit_frames(fa, 10, why) && fa != fc,
            "THE FRAME AUDIT: the 10-frame stream ( 6 keys + 4 settles ) audits"
            " clean , byte-identical twice , different scripts differ",
            total, failed);
  }
  {
    tui_app_t app = make_snowmelt_app();
    std::string frames, capture;
    const uintlen_t steps = tui_host_t::run_scripted(app, "lq", 0, frames);
    const uintlen_t again = tui_host_t::run_scripted(app, "", 3, frames);
    sm_fact(steps == 1 && again == 0,
            "'q' quits on the second step , a previously-quit app returns 0 "
            "steps",
            total, failed);
    tui_host_t host;
    tui_app_t app2 = make_snowmelt_app();
    host.run_piped(app2, "lq", 30, capture);
    sm_fact(capture.size() >= sm_frame_bytes &&
                capture.find("SNOWMELT closed") != std::string::npos,
            "the piped face ends in the whole SNOWMELT goodbye", total, failed);
  }
  std::printf("snowmelt facts: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}
// >= 500 seeded checks : random key scripts vs the model + frame audit .
inline int run_snowmelt_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  uint64_t state = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks = 0, fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 300;
  const std::string bag = "hjklwasd.r";
  for (uintlen_t round{}; round < rounds; ++round) {
    sm_model_t model;
    std::string script;
    const uintlen_t len = uintlen_t(6 + sm_next(state) % 25);
    for (uintlen_t idx = 0; idx < len; ++idx)
      script += bag[uintlen_t(sm_next(state) % bag.size())];
    tui_app_t app = make_snowmelt_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 3, frames);
    for (char k : script)
      model.step(k);
    for (uintlen_t i{}; i < 3; ++i)
      model.step(0);
    const char *why = "";
    checks += 2;
    if (sm_last_digest(frames) != model.digest())
      ++fails;
    if (!sm_audit_frames(frames, uintlen_t(script.size() + 3), why))
      ++fails;
  }
  std::printf("snowmelt self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(fails);
}
} // namespace snowmelt_detail
inline int run_snowmelt() noexcept {
  return snowmelt_detail::run_snowmelt_facts() |
         snowmelt_detail::run_snowmelt_selffuzz(350, 0x736e6f776d656cULL);
}
} // namespace mjz::graph_ns::test_ns
// THE NORMALIZED MAIN : run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) .
namespace mjz::graph_ns::test_ns {
inline int
run_test_graph_users_tui_idea_comp_agent_g_usage_snowmelt(int argc,
                                                          char **argv) {
  (void)argc;
  (void)argv;
  return snowmelt_detail::run_snowmelt_facts();
}
} // namespace mjz::graph_ns::test_ns
#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_g_snowmelt_FILE_
