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
// usage_dyeshed.hpp -- TUI IDEA COMP / project 1 of agent_a : DYESHED , the
// crown-moor dye queue . eight fabrics ( warps 0..3 , wefts 4..7 ) ride the
// rail ; warp i clashes with weft j unless i == j ( the crown graph ) . the
// vats fill FIRST-FIT down the rail : EVERY step re-runs the lib greedy
// ( color_graph_greedy_by_order ) over the live forest + the queue .
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_a_dyeshed_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_a_dyeshed_FILE_
#include "../../../../color.hpp"
#include "../../../tui_host.hpp"

namespace mjz::graph_ns::test_ns {
namespace dyeshed_detail {

using namespace mjz;
using namespace mjz::graph_ns;

inline constexpr uintlen_t dy_n = 8;
inline constexpr uintlen_t dy_frame_bytes = uintlen_t(7 + 24 * 81);
inline constexpr uintlen_t dy_spoil = 40;
inline constexpr uintlen_t dy_adj[dy_n][3] = {{5, 6, 7}, {4, 6, 7}, {4, 5, 7},
                                              {4, 5, 6}, {1, 2, 3}, {0, 2, 3},
                                              {0, 1, 3}, {0, 1, 2}};

inline std::vector<std::vector<uintlen_t>> dy_rows() noexcept {
  std::vector<std::vector<uintlen_t>> rows(dy_n);
  for (uintlen_t u{}; u < dy_n; ++u)
    for (uintlen_t k{}; k < 3; ++k)
      rows[size_t(u)].push_back(dy_adj[u][k]);
  return rows;
}

// THE LIVE KERNEL : the fresh first-fit greedy ( the lib ) over the live
// clash forest , the player 's queue as the dyeing order .
inline auto dy_price(const uintlen_t *queue) noexcept {
  const auto forest = make_basic_forest<version_t{}>(dy_rows());
  const std::vector<uintlen_t> order(queue, queue + dy_n);
  return color_graph_greedy_by_order<version_t{}>(forest, order);
}

struct dy_state_t {
  uintlen_t queue[dy_n]{0, 4, 1, 5, 2, 6, 3, 7};
  uintlen_t cur{};
  uintlen_t day{};
  uintlen_t tick{};
  bool quit{false};
  std::string msg{"queue the warps together -- two vats suffice"};
  uintlen_t vats() const noexcept {
    const auto [c, v] = dy_price(queue);
    (void)c;
    return v;
  }
  char outcome() const noexcept {
    return vats() == 2 ? 'W' : (day >= dy_spoil ? 'L' : 'p');
  }
};

inline void dy_load(dy_state_t &st) noexcept { st = dy_state_t{}; }

inline void dy_apply_key(dy_state_t &st, char key) noexcept {
  if (st.quit)
    return;
  if (st.outcome() != 'p' && key != 'r' && key != 'q') {
    st.msg = "the day is closed -- 'r' reopens the shop";
    return;
  }
  switch (key) {
  case 'h':
  case 'j':
    st.cur = (st.cur + dy_n - 1) % dy_n;
    st.msg = "the hand walks left";
    return;
  case 'l':
  case 'k':
    st.cur = (st.cur + 1) % dy_n;
    st.msg = "the hand walks right";
    return;
  case 'x':
    std::swap(st.queue[st.cur], st.queue[(st.cur + 1) % dy_n]);
    st.msg = "the fabrics at the hand trade slots";
    return;
  case 'a':
    std::rotate(st.queue, st.queue + 1, st.queue + dy_n);
    st.msg = "the rail turns -- the front fabric goes to the back";
    return;
  case 'r':
    dy_load(st);
    return;
  case 'q':
    st.quit = true;
    return;
  default:
    st.msg = key == '.' || key == ' ' ? "the beat passes" : "try hjkl x a r q";
    return;
  }
}

inline void dy_beat(dy_state_t &st) noexcept {
  if (st.outcome() == 'p')
    ++st.day;
}

inline std::string dy_digest(const dy_state_t &st) noexcept {
  std::string out = "[D] c";
  out += char('0' + st.cur);
  out += " q";
  for (uintlen_t i{}; i < dy_n; ++i)
    out += char('0' + st.queue[i]);
  out += std::string(" v") + char('0' + st.vats()) + " d" +
         std::to_string(unsigned(st.day)) + " o" + st.outcome();
  return out;
}

inline void dy_pad(std::string &out, const std::string &text) noexcept {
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

inline void dy_render(const dy_state_t &st, std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const char pulse[4] = {'|', '/', '-', '\\'};
  std::string title = "DYESHED -- the crown-moor dye queue ";
  title += pulse[st.tick % 4];
  dy_pad(out, std::string(80, ' ').replace((80 - title.size()) / 2,
                                           title.size(), title));
  dy_pad(out, "");
  dy_pad(out, " keys: h/j l/k=walk x=swap at the hand a=turn the rail"
              " r=reset q=quit");
  dy_pad(out, "");
  const auto [colors, vats] = dy_price(st.queue);
  std::string rail;
  for (uintlen_t i{}; i < dy_n; ++i) {
    rail += i == st.cur ? '[' : ' ';
    rail += char('0' + st.queue[i]);
    rail += i == st.cur ? ']' : ' ';
  }
  dy_pad(out, " " + rail);
  dy_pad(out, " the rail: the dyeing order , [n] the hand ; 0-3 warp 4-7 weft");
  dy_pad(out, "");
  for (uintlen_t v{}; v < vats && v < 4; ++v) { // the vat lanes
    std::string lane = " vat ";
    lane += char('0' + v);
    lane += ":";
    for (uintlen_t f{}; f < dy_n; ++f)
      if (colors[size_t(f)] == v)
        lane += std::string(" ") + (f < 4 ? 'w' : 'v') + char('0' + (f & 3));
    dy_pad(out, lane);
  }
  dy_pad(out, "");
  dy_pad(out, " vats " + std::to_string(unsigned(vats)) + " of 2 | day " +
                  std::to_string(unsigned(st.day)) + "/" +
                  std::to_string(unsigned(dy_spoil)));
  dy_pad(out, " the kernel: color_graph_greedy_by_order -- regroup the warps");
  dy_pad(out, " ahead of the wefts and the two vats carry the day .");
  if (st.outcome() == 'W')
    dy_pad(out,
           " THE TWO-VAT DAY -- the shop closes early , the patron smiles");
  else if (st.outcome() == 'L')
    dy_pad(out, " THE BATCH SPOILED -- the day ran out , 'r' reopens the shop");
  else
    dy_pad(out, " note: " + st.msg);
  dy_pad(out, dy_digest(st));
  while (out.size() < dy_frame_bytes)
    dy_pad(out, "");
  out.resize(dy_frame_bytes);
}

inline bool dy_audit(const std::string &fr, uintlen_t want,
                     const char *&why) noexcept {
  why = "";
  if (fr.size() % dy_frame_bytes || fr.size() / dy_frame_bytes != want) {
    why = "not the wanted whole 1951-byte frames";
    return false;
  }
  for (uintlen_t f{}; f < want; ++f) {
    const std::string one = fr.substr(f * dy_frame_bytes, dy_frame_bytes);
    if (one.compare(0, 7, "\x1b[2J\x1b[H")) {
      why = "a frame misses the clear-screen lead";
      return false;
    }
    for (uintlen_t i{7}; i < one.size(); ++i) {
      const unsigned char c = static_cast<unsigned char>(one[i]);
      if (c == 0x1b || (c < 0x20 && c != '\n')) {
        why = "a stray escape or control byte";
        return false;
      }
      if ((i - 7) % 81 == 80 && one[i] != '\n') {
        why = "a line is not 80 visible columns";
        return false;
      }
    }
  }
  return true;
}

inline std::string dy_last_digest(const std::string &fr) noexcept {
  if (fr.size() < dy_frame_bytes)
    return "";
  const std::string last = fr.substr(fr.size() - dy_frame_bytes);
  const uintlen_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  std::string out = last.substr(hit, last.find('\n', hit) - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}

inline uint64_t dy_next(uint64_t &s) noexcept {
  s = s * 6364136223846793005ULL + 1442695040888963407ULL;
  uint64_t z = (s ^ (s >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  return z ^ (z >> 31);
}

} // namespace dyeshed_detail

// the app face : the closure 's captures ARE the dye shop .
inline tui_app_t make_dyeshed_app() noexcept {
  dyeshed_detail::dy_state_t st{};
  dyeshed_detail::dy_load(st);
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      dyeshed_detail::dy_apply_key(st, key);
    ++st.tick;
    dyeshed_detail::dy_beat(st);
    dyeshed_detail::dy_render(st, io);
    if (st.quit) {
      const std::string bye = "DYESHED closed -- the vats rest";
      io.replace(
          uintlen_t(7), 80,
          std::string(80, ' ').replace((80 - bye.size()) / 2, bye.size(), bye));
      return false;
    }
    return true;
  };
  return app;
}

namespace dyeshed_detail {

inline int dy_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  failed += ok ? 0 : 1;
  std::printf("dyeshed: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  return ok ? 0 : 1;
}

// the scripted-play helpers : a fresh app per call , the frames back .
inline std::string dy_frames(const std::string &script,
                             uintlen_t settle) noexcept {
  tui_app_t app = make_dyeshed_app();
  std::string frames;
  tui_host_t::run_scripted(app, script, settle, frames);
  return frames;
}
inline std::string dy_play(const std::string &s, uintlen_t n) noexcept {
  return dy_last_digest(dy_frames(s, n));
}

inline int run_dyeshed_facts() noexcept {
  using namespace dyeshed_detail;
  int total = 0;
  int failed = 0;
  { // the census + the pinned prices ( hand-known kernel answers )
    const auto forest = make_basic_forest<version_t{}>(dy_rows());
    const uintlen_t ident[dy_n] = {0, 1, 2, 3, 4, 5, 6, 7};
    const auto [ci, vi] = dy_price(ident);
    const uintlen_t bad[dy_n] = {0, 4, 1, 5, 2, 6, 3, 7};
    const auto [cb, vb] = dy_price(bad);
    dy_fact(forest.node_count() == dy_n && forest.edge_count() == 24 &&
                forest.is_undirected_graph() && vi == 2 && ci[0] == 0 &&
                vb == 4 && cb[0] == 0 && cb[3] == 3 && cb[6] == 2 && cb[7] == 3,
            "the census + pinned prices: 8 fabrics over 24 arcs ( 12 clash"
            " pairs ) ; identity 2 vats , the default 4 ( colors 0123 0123 )",
            total, failed);
  }
  dy_fact(dy_play("", 1) == "[D] c0 q04152637 v4 d1 op",
          "the opening rail prices at four vats ( one beat in )", total,
          failed);
  dy_fact(dy_play("a", 0) == "[D] c0 q41526370 v2 d0 oW" &&
              dy_frames("a", 0).find("THE TWO-VAT DAY") != std::string::npos,
          "a single 'a' turns the rail -- the two-vat win banner ( the day"
          " stops on the win )",
          total, failed);
  dy_fact(dy_play("x", 0) == "[D] c0 q40152637 v4 d1 op" &&
              dy_play("xx", 0) == "[D] c0 q04152637 v4 d2 op" &&
              dy_play("lx", 0) == "[D] c1 q01452637 v2 d1 oW",
          "the swap at the head burns four , the second undoes it ; one"
          " swap deeper ( the first two warps together ) wins",
          total, failed);
  dy_fact(dy_play(std::string(40, '.'), 0) == "[D] c0 q04152637 v4 d40 oL",
          "forty idle steps spoil the batch ( outcome L )", total, failed);
  dy_fact(dy_play("axxxx", 0) == "[D] c0 q41526370 v2 d0 oW" &&
              dy_play("aar", 0) == "[D] c0 q04152637 v4 d1 op",
          "the won day freezes ; 'r' restores the opening rail", total, failed);
  dy_fact(dy_frames("", 1).find("color_graph_greedy_by_order") !=
              std::string::npos,
          "the kernel 's own name rides every frame ( the fresh greedy )",
          total, failed);
  {
    const char *why = "";
    dy_fact(dy_audit(dy_frames("hxaxlxaar.", 2), 12, why),
            "THE FRAME AUDIT: the 12-frame stream ( 10 keys + 2 settles ) is"
            " clean",
            total, failed);
  }
  dy_fact(dy_frames("axlga.", 3) == dy_frames("axlga.", 3) &&
              dy_frames("h", 2) != dy_frames("x", 2),
          "the same script twice is byte-identical ; another key differs",
          total, failed);
  {
    tui_host_t host;
    std::string capture;
    mjz::graph_ns::test_ns::tui_app_t app_lval0_v = make_dyeshed_app();
    host.run_piped(app_lval0_v, "lq", 30, capture);
    std::string frames;
    mjz::graph_ns::test_ns::tui_app_t app_lval1_v = make_dyeshed_app();
    const uintlen_t steps =
        tui_host_t::run_scripted(app_lval1_v, "lq", 0, frames);
    dy_fact(capture.size() >= dy_frame_bytes &&
                capture.find("DYESHED closed") != std::string::npos &&
                steps == 1,
            "the piped face ends in the goodbye frame ; lq quits at step 1",
            total, failed);
  }
  std::printf("dyeshed facts: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}

// the mini self-fuzz ( >= 500 checks ) : random key scripts vs the cheaply
// recomputed invariants -- the frame audit , the rail 's permutation law ,
// the vat bounds , and the byte-identical replay of the same script .
inline int run_dyeshed_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  using namespace dyeshed_detail;
  uint64_t state = seed ? seed : 0x64796573686531ULL;
  uintlen_t checks = 0;
  uintlen_t fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 1000;
  const std::string key_bag = "hjklxagr.";
  for (uintlen_t round{}; round < rounds; ++round) {
    std::string script;
    const uintlen_t len = uintlen_t(6 + dy_next(state) % 25);
    for (uintlen_t i{}; i < len; ++i)
      script += key_bag[size_t(dy_next(state) % key_bag.size())];
    const std::string frames = dy_frames(script, 3);
    const std::string dig = dy_last_digest(frames);
    const char *why = "";
    ++checks;
    if (!dy_audit(frames, uintlen_t(script.size() + 3), why))
      ++fails;
    ++checks; // the rail stays a permutation of 0..7 + the vat bounds
    bool perm = dig.compare(0, 5, "[D] c") == 0;
    bool seen[dy_n] = {};
    const uintlen_t qh = uintlen_t(dig.find('q') + 1);
    for (uintlen_t i{}; i < dy_n; ++i) {
      const int d = dig[size_t(qh + i)] - '0';
      perm = perm && 0 <= d && d < 8 && !seen[size_t(d)];
      if (0 <= d && d < 8)
        seen[size_t(d)] = true;
    }
    const uintlen_t v = uintlen_t(dig[size_t(dig.find(" v") + 2)] - '0');
    if (!perm || v < 2 || v > 4)
      ++fails;
    ++checks; // determinism : the same script replays byte-identical
    if (dy_frames(script, 3) != frames)
      ++fails;
  }
  std::printf("dyeshed self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(fails);
}

} // namespace dyeshed_detail

inline int run_dyeshed() noexcept {
  return dyeshed_detail::run_dyeshed_facts() |
         dyeshed_detail::run_dyeshed_selffuzz(600, 0x64796573686532ULL);
}

} // namespace mjz::graph_ns::test_ns

// THE NORMALIZED MAIN : the cmake wrapper 's face over the run entry .
namespace mjz::graph_ns::test_ns {
inline int
run_test_graph_users_tui_idea_comp_agent_a_usage_dyeshed(int argc,
                                                         char **argv) {
  (void)argc;
  (void)argv;
  return dyeshed_detail::run_dyeshed_facts();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_a_dyeshed_FILE_
