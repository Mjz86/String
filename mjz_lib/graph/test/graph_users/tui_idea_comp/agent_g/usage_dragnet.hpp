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
// usage_dragnet.hpp -- AGENT G / project 4 : DRAGNET , the escape-route
// checkpoints . a 3x5 gallery of fifteen one-way rooms , the vault at
// 00 , the exit at 14 , the watch room at 07 . the player opens and
// closes doors and EVERY step the REAL lib kernel
// ( calculate_post_dominators_from_exit , dom_dominators.hpp ) re-runs
// over the live CSR : each room 's next checkpoint is the FIRST room
// every escape path shares ( -1 = no way to the exit ) . the goal :
// every room alive and the dragnet on the watch room . keys : hjkl
// move , wasd door cursor->neighbour , r reset , q quit .
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_g_dragnet_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_g_dragnet_FILE_
#include "../../../../dom_dominators.hpp"
#include "../../../tui_host.hpp"
#include <cstdio>
#include <string>
#include <vector>
namespace mjz::graph_ns::test_ns {
namespace dragnet_detail {
using namespace mjz;
using namespace mjz::graph_ns;
using dg_forest_t = traversal_result_t<version_t{}>;
inline constexpr uintlen_t dg_rooms = 15, dg_exit = 14, dg_watch = 7;
inline constexpr uintlen_t dg_frame_bytes = uintlen_t(7 + 24 * 81);
struct dg_state_t {
  bool e[3][5]{{1, 1, 1, 1, 0}, {1, 1, 1, 1, 0}, {1, 1, 1, 1, 0}};
  bool w[3][5]{}, s[3][5]{{1, 1, 1, 1, 1}, {1, 1, 1, 1, 1}, {}}, n[3][5]{};
  uintlen_t row{}, col{}, tick{};
  bool quit{false};
  std::string msg{"every escape path must cross room 07"};
  uintlen_t doors() const noexcept {
    uintlen_t k{};
    for (uintlen_t r{}; r < 3; ++r)
      for (uintlen_t c{}; c < 5; ++c)
        k += uintlen_t(e[r][c]) + uintlen_t(w[r][c]) + uintlen_t(s[r][c]) +
             uintlen_t(n[r][c]);
    return k;
  }
};
// the live CSR : one row per room , the open doors in e w s n order .
inline std::vector<std::vector<uintlen_t>>
dg_adj(const dg_state_t &st) noexcept {
  std::vector<std::vector<uintlen_t>> rows(dg_rooms);
  for (uintlen_t r{}; r < 3; ++r)
    for (uintlen_t c{}; c < 5; ++c) {
      const uintlen_t v = r * 5 + c;
      if (c + 1 < 5 && st.e[r][c])
        rows[size_t(v)].push_back(v + 1);
      if (c && st.w[r][c])
        rows[size_t(v)].push_back(v - 1);
      if (r + 1 < 3 && st.s[r][c])
        rows[size_t(v)].push_back(v + 5);
      if (r && st.n[r][c])
        rows[size_t(v)].push_back(v - 5);
    }
  return rows;
}
// THE LIVE KERNEL : the fresh post-dominators from the exit over the
// live doors . pd [ v ] = the first room every v-to-exit path shares .
inline std::vector<uintlen_t> dg_pdom_of(const dg_state_t &st) noexcept {
  const dg_forest_t forest = make_basic_forest<version_t{}>(dg_adj(st));
  return calculate_post_dominators_from_exit<version_t{}>(dg_exit, forest,
                                                          forest.make_inv());
}
inline std::string dg_digest_of(uintlen_t pd0, uintlen_t dead, uintlen_t doors,
                                uintlen_t tick) noexcept {
  return "[D] p" +
         (pd0 == uintlen_t(-1) ? std::string("x")
                               : std::to_string(unsigned(pd0))) +
         " d" + std::to_string(unsigned(dead)) + " c" +
         std::to_string(unsigned(doors)) + " t" +
         std::to_string(unsigned(tick));
}
inline void dg_apply_key(dg_state_t &st, char key) noexcept {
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
    st.msg = "the door turns";
  } else if (key == 'a' && c) {
    st.w[r][c] = !st.w[r][c];
    st.msg = "the door turns";
  } else if (key == 's' && r + 1 < 3) {
    st.s[r][c] = !st.s[r][c];
    st.msg = "the door turns";
  } else if (key == 'd' && c + 1 < 5) {
    st.e[r][c] = !st.e[r][c];
    st.msg = "the door turns";
  } else if (key == 'w' || key == 'a' || key == 's' || key == 'd')
    st.msg = "no door off the gallery";
  else if (key == 'r')
    st = dg_state_t{};
  else if (key == 'q')
    st.quit = true;
  else
    st.msg = std::string("the key '") + key + "' is not in the gallery";
  if (dr || dc) {
    if (unsigned(int(st.row) + dr) >= 3 || unsigned(int(st.col) + dc) >= 5)
      st.msg = "the edge of the gallery -- the cursor stays";
    else {
      st.row = uintlen_t(int(st.row) + dr);
      st.col = uintlen_t(int(st.col) + dc);
      st.msg = "the cursor rides on";
    }
  }
}
inline void dg_pad(std::string &out, const std::string &text) noexcept {
  std::string line = text;
  for (char &c : line)
    if (c < 32 || c > 126)
      c = '.';
  line.resize(80, ' ');
  out += line;
  out += '\n';
}
inline void dg_render(const dg_state_t &st, std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const std::string title = "DRAGNET -- the escape-route checkpoints";
  dg_pad(out, std::string(80, ' ').replace((80 - title.size()) / 2,
                                           title.size(), title));
  dg_pad(out, " keys: hjkl move wasd=door cursor->neighbour r=reset q=quit");
  const auto pd = dg_pdom_of(st);
  uintlen_t dead{};
  for (uintlen_t v{}; v < dg_rooms; ++v)
    dead += uintlen_t(pd[size_t(v)] == uintlen_t(-1));
  for (uintlen_t r{}; r < 3; ++r) {
    std::string line = " ";
    for (uintlen_t c{}; c < 5; ++c) {
      const uintlen_t v = r * 5 + c, p = pd[size_t(v)];
      std::string body = (v < 10 ? "0" : "") + std::to_string(unsigned(v));
      body += char(v == dg_exit ? '=' : (p == uintlen_t(-1) ? '!' : '>'));
      body += p == uintlen_t(-1)
                  ? std::string("!!")
                  : (v == dg_exit
                         ? std::string("  ")
                         : (p < 10 ? "0" : "") + std::to_string(unsigned(p)));
      line +=
          (st.row == r && st.col == c) ? "[" + body + "]" : " " + body + " ";
      const char d = c + 1 < 5 ? (st.e[r][c] ? (st.w[r][c + 1] ? 'x' : '>')
                                             : (st.w[r][c + 1] ? '<' : ' '))
                               : ' ';
      line += d;
    }
    dg_pad(out, line);
    if (r + 1 < 3) {
      std::string ar;
      for (uintlen_t c{}; c < 5; ++c) {
        const char a = st.s[r][c] ? (st.n[r + 1][c] ? 'x' : 'v')
                                  : (st.n[r + 1][c] ? '^' : ' ');
        ar += std::string("    ") + a + "   ";
      }
      dg_pad(out, ar);
    }
  }
  dg_pad(out,
         " rooms: 00 the vault , 07 the watch room , 14 the exit , !! dead");
  std::string ch = " dragnet: 00";
  for (uintlen_t v = 0, guard{}; guard < 15; ++guard) {
    const uintlen_t nx = pd[size_t(v)];
    if (nx == uintlen_t(-1)) {
      ch += ">!!";
      break;
    }
    ch += ">";
    ch += nx < 10 ? "0" : "";
    ch += std::to_string(unsigned(nx));
    if (nx == dg_exit)
      break;
    v = nx;
  }
  dg_pad(out, ch);
  dg_pad(out, " dead " + std::to_string(unsigned(dead)) + " | doors " +
                  std::to_string(unsigned(st.doors())) + " | cursor " +
                  std::to_string(unsigned(st.row * 5 + st.col)) + " | tick " +
                  std::to_string(unsigned(st.tick)));
  dg_pad(out, " note: " + st.msg);
  dg_pad(out,
         " the law: every path to the exit crosses each checkpoint in turn");
  if (pd[0] == dg_watch && dead == 0)
    dg_pad(out,
           " THE DRAGNET CLOSES -- every escape crosses the watch room 07");
  dg_pad(out, dg_digest_of(pd[0], dead, st.doors(), st.tick));
  while (out.size() < dg_frame_bytes)
    dg_pad(out, "");
  out.resize(dg_frame_bytes);
}
inline bool dg_audit_frames(const std::string &frames, uintlen_t expect_count,
                            const char *&why) noexcept {
  why = "";
  if (frames.size() % dg_frame_bytes != 0 ||
      frames.size() / dg_frame_bytes != expect_count) {
    why = "bad frame count";
    return false;
  }
  for (uintlen_t frame = 0; frame < expect_count; ++frame) {
    const std::string one =
        frames.substr(uintlen_t(frame) * dg_frame_bytes, dg_frame_bytes);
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
inline std::string dg_last_digest(const std::string &frames) noexcept {
  if (frames.size() < dg_frame_bytes)
    return "";
  const std::string last =
      frames.substr(frames.size() - dg_frame_bytes, dg_frame_bytes);
  const uintlen_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  std::string out = last.substr(hit, last.find('\n', hit) - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}
inline uint64_t dg_next(uint64_t &state) noexcept {
  state = state * 6364136223846793005ULL + 1442695040888963407ULL;
  uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  return z ^ (z >> 31);
}
// THE INDEPENDENT MODEL : the author 's own iterative post-dominator
// sets ( bitmasks , greatest fixpoint ) + key handling , no lib calls .
struct dg_model_t {
  bool e[3][5]{{1, 1, 1, 1, 0}, {1, 1, 1, 1, 0}, {1, 1, 1, 1, 0}};
  bool w[3][5]{}, s[3][5]{{1, 1, 1, 1, 1}, {1, 1, 1, 1, 1}, {}}, n[3][5]{};
  uintlen_t row{}, col{}, tick{};
  void mcount(uintlen_t &pd0, uintlen_t &dead) const noexcept {
    uintlen_t nb[15][4], nn[15]{};
    for (uintlen_t r{}; r < 3; ++r)
      for (uintlen_t c{}; c < 5; ++c) {
        const uintlen_t v = r * 5 + c;
        if (c + 1 < 5 && e[r][c])
          nb[v][nn[v]++] = v + 1;
        if (c && w[r][c])
          nb[v][nn[v]++] = v - 1;
        if (r + 1 < 3 && s[r][c])
          nb[v][nn[v]++] = v + 5;
        if (r && n[r][c])
          nb[v][nn[v]++] = v - 5;
      }
    bool reach[15]{};
    for (uintlen_t v{}; v < 15; ++v) {
      bool seen[15]{};
      uintlen_t q[15], head{};
      q[head++] = v, seen[v] = true;
      for (uintlen_t h{}; h < head; ++h)
        for (uintlen_t i{}; i < nn[q[h]]; ++i)
          if (!seen[nb[q[h]][i]]) {
            seen[nb[q[h]][i]] = true;
            q[head++] = nb[q[h]][i];
          }
      reach[v] = seen[14];
    }
    const uint32_t all = (1u << 15) - 1;
    uint32_t R[15];
    for (uintlen_t v{}; v < 15; ++v)
      R[v] = all;
    R[14] = 1u << 14;
    for (bool changed = true; changed;) {
      changed = false;
      for (uintlen_t v{}; v < 15; ++v) {
        if (v == 14 || !reach[v])
          continue;
        uint32_t acc = all;
        for (uintlen_t i{}; i < nn[v]; ++i)
          if (reach[nb[v][i]])
            acc &= R[nb[v][i]];
        if ((acc | (1u << v)) != R[v]) {
          R[v] = acc | (1u << v);
          changed = true;
        }
      }
    }
    dead = 0;
    for (uintlen_t v{}; v < 15; ++v)
      dead += uintlen_t(!reach[v]);
    if (!reach[0]) {
      pd0 = uintlen_t(-1);
      return;
    }
    const uint32_t strict = R[0] & ~1u;
    uintlen_t best = 14, bestsz = 0;
    for (uintlen_t w{}; w < 15; ++w)
      if ((strict >> w) & 1u)
        if (uintlen_t(__builtin_popcount(R[w])) > bestsz) {
          bestsz = uintlen_t(__builtin_popcount(R[w]));
          best = w;
        }
    pd0 = best;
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
    else if (k == 's' && row + 1 < 3)
      s[row][col] = !s[row][col];
    else if (k == 'd' && col + 1 < 5)
      e[row][col] = !e[row][col];
    else if (k == 'r')
      *this = dg_model_t{};
    if ((dr || dc) && unsigned(int(row) + dr) < 3 &&
        unsigned(int(col) + dc) < 5) {
      row = uintlen_t(int(row) + dr);
      col = uintlen_t(int(col) + dc);
    }
    ++tick;
  }
  std::string digest() const noexcept {
    uintlen_t pd0{}, dead{}, doors{};
    mcount(pd0, dead);
    for (uintlen_t r{}; r < 3; ++r)
      for (uintlen_t c{}; c < 5; ++c)
        doors += uintlen_t(e[r][c]) + uintlen_t(w[r][c]) + uintlen_t(s[r][c]) +
                 uintlen_t(n[r][c]);
    return dg_digest_of(pd0, dead, doors, tick);
  }
};
} // namespace dragnet_detail
// the app face : the closure 's captures ARE the gallery state .
inline tui_app_t make_dragnet_app() noexcept {
  dragnet_detail::dg_state_t st{};
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      dragnet_detail::dg_apply_key(st, key);
    ++st.tick;
    dragnet_detail::dg_render(st, io);
    if (st.quit) {
      const std::string bye = "DRAGNET closed -- the gallery rests";
      io.replace(
          uintlen_t(7), 80,
          std::string(80, ' ').replace((80 - bye.size()) / 2, bye.size(), bye));
      return false;
    }
    return true;
  };
  return app;
}
namespace dragnet_detail {
inline int dg_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  if (!ok)
    ++failed;
  std::printf("dragnet: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  return ok ? 0 : 1;
}
inline int run_dragnet_facts() noexcept {
  int total = 0, failed = 0;
  const auto pin = [&](const char *script, uintlen_t settle, const char *want,
                       const char *banner, const char *desc) noexcept {
    tui_app_t app = make_dragnet_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, settle, frames);
    const std::string last =
        frames.substr(frames.size() - dg_frame_bytes, dg_frame_bytes);
    dg_fact(dg_last_digest(frames) == want &&
                (!banner || last.find(banner) != std::string::npos),
            desc, total, failed);
  };
  auto run = [](const std::vector<std::vector<uintlen_t>> &rows,
                uintlen_t exit) {
    const dg_forest_t forest = make_basic_forest<version_t{}>(rows);
    return calculate_post_dominators_from_exit<version_t{}>(exit, forest,
                                                            forest.make_inv());
  };
  {
    const auto chain =
        run(std::vector<std::vector<uintlen_t>>{{1}, {2}, {3}, {}}, 3);
    const auto dia =
        run(std::vector<std::vector<uintlen_t>>{{1, 2}, {3}, {3}, {}}, 3);
    dg_fact(chain[0] == 1 && chain[1] == 2 && chain[2] == 3 && chain[3] == 3 &&
                dia[0] == 3 && dia[1] == 3 && dia[2] == 3 && dia[3] == 3,
            "the tiny graphs: the chain 's checkpoints step 1 2 3 3 , the "
            "diamond 's paths first share the exit",
            total, failed);
    const auto dead = run(std::vector<std::vector<uintlen_t>>{{1}, {}, {}}, 1);
    const auto cyc = run(std::vector<std::vector<uintlen_t>>{{1}, {0}}, 1);
    dg_fact(dead[0] == 1 && dead[2] == uintlen_t(-1) && cyc[0] == 1 &&
                cyc[1] == 1,
            "the dead room reads -1 ( no way to the exit ) , the 2-cycle 's "
            "checkpoint is the exit",
            total, failed);
  }
  {
    const dg_state_t st{};
    const auto pd = dg_pdom_of(st);
    dg_fact(pd[0] == 14 && pd[4] == 9 && pd[7] == 14 && pd[13] == 14 &&
                pd[14] == 14 && st.doors() == 22,
            "the opening mesh ( 22 doors ): the vault first shares only the "
            "exit , 04 is forced onto 09 , 13 onto 14",
            total, failed);
  }
  pin("", 1, "[D] p14 d0 c22 t1", "dragnet: 00>14",
      "the opening frame: the dragnet runs 00>14 over 22 doors");
  pin("jjllldhd", 0, "[D] p9 d4 c20 t8", nullptr,
      "jjllldhd: the east wing sealed -- 4 dead rooms , every path crosses 09");
  pin("lsldhhjsls", 0, "[D] p7 d0 c18 t10", "THE DRAGNET CLOSES",
      "the 10-key win script: the vault 's dragnet lands on the watch room");
  pin("jslsr", 0, "[D] p14 d0 c22 t1", nullptr,
      "'r' restores the whole mesh ( the reset lands the tick back at 1 )");
  {
    tui_app_t a = make_dragnet_app(), b = make_dragnet_app(),
              c = make_dragnet_app();
    std::string fa, fb, fc;
    tui_host_t::run_scripted(a, "jskdhj", 4, fa);
    tui_host_t::run_scripted(b, "jskdhj", 4, fb);
    tui_host_t::run_scripted(c, "wasd", 2, fc);
    const char *why = "";
    dg_fact(
        fa == fb && dg_audit_frames(fa, 10, why) && fa != fc,
        "THE FRAME AUDIT: the 10-frame stream audits clean , byte-identical "
        "twice , different scripts differ",
        total, failed);
  }
  {
    tui_app_t app = make_dragnet_app();
    std::string frames, capture;
    const uintlen_t steps = tui_host_t::run_scripted(app, "lq", 0, frames);
    const uintlen_t again = tui_host_t::run_scripted(app, "", 3, frames);
    dg_fact(steps == 1 && again == 0,
            "'q' quits on the second step , a previously-quit app returns 0 "
            "steps",
            total, failed);
    tui_host_t host;
    tui_app_t app2 = make_dragnet_app();
    host.run_piped(app2, "lq", 30, capture);
    dg_fact(capture.size() >= dg_frame_bytes &&
                capture.find("DRAGNET closed") != std::string::npos,
            "the piped face ends in the whole DRAGNET goodbye", total, failed);
  }
  std::printf("dragnet facts: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}
// >= 500 seeded checks : random key scripts vs the model + frame audit .
inline int run_dragnet_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  uint64_t state = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks = 0, fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 300;
  const std::string bag = "hjklwasd.r";
  for (uintlen_t round{}; round < rounds; ++round) {
    dg_model_t model;
    std::string script;
    const uintlen_t len = uintlen_t(6 + dg_next(state) % 25);
    for (uintlen_t idx = 0; idx < len; ++idx)
      script += bag[uintlen_t(dg_next(state) % bag.size())];
    tui_app_t app = make_dragnet_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 3, frames);
    for (char k : script)
      model.step(k);
    for (uintlen_t i{}; i < 3; ++i)
      model.step(0);
    const char *why = "";
    checks += 2;
    if (dg_last_digest(frames) != model.digest())
      ++fails;
    if (!dg_audit_frames(frames, uintlen_t(script.size() + 3), why))
      ++fails;
  }
  std::printf("dragnet self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(fails);
}
} // namespace dragnet_detail
inline int run_dragnet() noexcept {
  return dragnet_detail::run_dragnet_facts() |
         dragnet_detail::run_dragnet_selffuzz(350, 0x647261676e6574ULL);
}
} // namespace mjz::graph_ns::test_ns
// THE NORMALIZED MAIN : run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) .
namespace mjz::graph_ns::test_ns {
inline int
run_test_graph_users_tui_idea_comp_agent_g_usage_dragnet(int argc,
                                                         char **argv) {
  (void)argc;
  (void)argv;
  return dragnet_detail::run_dragnet_facts();
}
} // namespace mjz::graph_ns::test_ns
#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_g_dragnet_FILE_
