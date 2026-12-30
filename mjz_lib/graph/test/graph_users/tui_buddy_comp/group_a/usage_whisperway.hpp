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
// usage_whisperway.hpp -- group_a / b2 : WHISPERWAY , the bone oracle 's
// exam . the court asks " can the whisper travel u to v ? " over the
// palace 's one-way passages , the augur answers y/n , the FRESH
// reachability_checker_t re-answers via can_reach EVERY step .
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_buddy_comp_group_a_whisperway_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_buddy_comp_group_a_whisperway_FILE_
#include "../../../../reach.hpp"
#include "../../../tui_host.hpp"

namespace mjz::graph_ns::test_ns {
namespace whisperway_detail {
using namespace mjz;
using namespace mjz::graph_ns;
inline constexpr uintlen_t wkw_nodes = 10;
inline constexpr uintlen_t wkw_frame_bytes = uintlen_t(7 + 24 * 81);
inline constexpr uintlen_t wkw_asks = 12;
inline constexpr uintlen_t wkw_patience = 16;
// the opening palace ( rings 2-3-4-5 + 6-7-8-9 , bridge 3->7 ) , the
// court 's schedule ( from , to ) + the hand-BFS pinned truths .
inline constexpr uintlen_t wkw_of[12] = {0, 1, 2, 3, 4, 5, 0, 6, 7, 8, 9, 3};
inline constexpr uintlen_t wkw_ot[12] = {1, 2, 3, 4, 5, 2, 6, 7, 8, 9, 6, 7};
inline constexpr uintlen_t wkw_af[wkw_asks] = {0, 9, 2, 6, 5, 8,
                                               1, 4, 7, 3, 0, 9};
inline constexpr uintlen_t wkw_at[wkw_asks] = {9, 0, 9, 2, 6, 3,
                                               4, 1, 7, 8, 5, 5};
inline constexpr bool wkw_ay[wkw_asks] = {1, 0, 1, 0, 1, 0, 1, 0, 1, 1, 1, 0};

// THE LIVE KERNEL : the fresh checker over the live passages -- the census
// ( the checker 's own scc dsu roots ) , the cascade 's structured verdict ,
// then the exact can_reach answer to ( u , v ) .
struct wkw_answer_t {
  uintlen_t arcs{}, comps{};
  bool reach{};
  char structured{};
};

inline wkw_answer_t wkw_consult(const bool (&arcs)[wkw_nodes][wkw_nodes],
                                uintlen_t u, uintlen_t v) noexcept {
  std::vector<std::vector<uintlen_t>> rows(wkw_nodes);
  wkw_answer_t a{};
  for (uintlen_t x{}; x < wkw_nodes; ++x)
    for (uintlen_t y{}; y < wkw_nodes; ++y)
      if (arcs[x][y]) {
        rows[size_t(x)].push_back(y);
        a.arcs++;
      }
  reachability_checker_t<version_t{}> checker{rows};
  bool mark[wkw_nodes]{};
  for (uintlen_t x{}; x < wkw_nodes; ++x) {
    const uintlen_t r = checker.scc_dsu.find_and_cache_root(x);
    if (!mark[r])
      a.comps++, mark[r] = true;
  }
  const may_bool_t mb = checker.structured_may_reach(u, v);
  a.structured =
      mb == may_bool_t::yes ? 'y' : (mb == may_bool_t::no ? 'n' : '?');
  a.reach = checker.can_reach(u, v);
  return a;
}

inline void wkw_open_arcs(bool (&arcs)[wkw_nodes][wkw_nodes]) noexcept {
  for (auto &row : arcs)
    for (auto &a : row)
      a = false;
  for (uintlen_t e{}; e < 12; ++e)
    arcs[wkw_of[e]][wkw_ot[e]] = true;
}

struct wkw_state_t {
  uintlen_t near_{}, far_{}, answers{}, favors{}, doubts{}, tick{};
  uintlen_t patience{wkw_patience};
  char verdict{};
  bool pane{}, quit{};
  bool arcs[wkw_nodes][wkw_nodes]{};
  std::string msg{"the bone oracle waits -- answer the court well"};
  char outcome() const noexcept {
    return favors >= 10 ? 'W' : (doubts >= 3 ? 'L' : 'p');
  }
};

inline void wkw_apply_key(wkw_state_t &st, char key) noexcept {
  const uintlen_t qi = st.answers % wkw_asks;
  const uintlen_t u = wkw_af[qi], v = wkw_at[qi];
  switch (key) {
  case 'h':
  case 'l':
    st.near_ = (st.near_ + (key == 'l' ? 1 : wkw_nodes - 1)) % wkw_nodes;
    st.msg = "the cursor walks";
    return;
  case 'j':
  case 'k':
    st.far_ = (st.far_ + (key == 'k' ? 1 : wkw_nodes - 1)) % wkw_nodes;
    st.msg = "the cursor walks";
    return;
  case 'a':
  case 'x': {
    const bool carve = key == 'a';
    if (st.outcome() != 'p')
      st.msg = "the palace is settled -- 'r' resets the court";
    else if (st.near_ == st.far_)
      st.msg = "a passage needs two different ends";
    else if (st.arcs[st.near_][st.far_] == carve)
      st.msg = carve ? "that passage is already carved"
                     : "no such passage to collapse";
    else if (!st.patience)
      st.msg = "the court 's patience is spent";
    else {
      st.arcs[st.near_][st.far_] = carve;
      --st.patience;
      st.msg = carve ? "CARVED -- a new whisper road"
                     : "COLLAPSED -- the road is dust";
    }
    return;
  }
  case 'y':
  case 'n':
    if (st.outcome() != 'p') {
      st.msg = "the court has adjourned -- 'r' resets";
      return;
    }
    {
      const bool truth = wkw_consult(st.arcs, u, v).reach;
      const char *spoken = truth ? "YES" : "NO";
      st.verdict = truth ? 'y' : 'n';
      if ((key == 'y') == truth) {
        ++st.favors;
        st.msg = std::string("the oracle speaks ") + spoken +
                 " -- the court favors you";
      } else {
        ++st.doubts;
        st.msg = std::string("the oracle speaks ") + spoken +
                 " -- the court doubts you";
      }
      ++st.answers;
    }
    return;
  case 'g':
    st.pane = !st.pane;
    st.msg = st.pane ? "the entrails are open ( the cascade 's words )"
                     : "the entrails are closed";
    return;
  case 'r':
    st = wkw_state_t{};
    wkw_open_arcs(st.arcs);
    return;
  case 'q':
    st.quit = true;
    return;
  default:
    st.msg = std::string("the key '") + key + "' is not in the palace";
    return;
  }
}

inline void wkw_pad(std::string &out, const std::string &text) noexcept {
  std::string line = text;
  for (char &c : line)
    if (c < 32 || c > 126)
      c = '.';
  if (line.size() > 80)
    line.resize(80);
  (out += line.append(80 - line.size(), ' ')) += '\n';
}

inline std::string wkw_digest(uintlen_t qi, uintlen_t u, uintlen_t v,
                              uintlen_t arcs, uintlen_t comps, uintlen_t favors,
                              uintlen_t doubts, uintlen_t patience,
                              char verdict, char outcome,
                              uintlen_t tick) noexcept {
  char b[96];
  std::snprintf(b, sizeof b, "[D] q%u %u->%u a%u c%u f%u d%u p%u v%c o%c t%u",
                unsigned(qi), unsigned(u), unsigned(v), unsigned(arcs),
                unsigned(comps), unsigned(favors), unsigned(doubts),
                unsigned(patience), verdict, outcome, unsigned(tick));
  return std::string(b);
}

inline void wkw_render(const wkw_state_t &st, std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const uintlen_t qi = st.answers % wkw_asks;
  const uintlen_t u = wkw_af[qi], v = wkw_at[qi];
  const wkw_answer_t a = wkw_consult(st.arcs, u, v);
  char b[96];
  wkw_pad(out, std::string(80, ' ').replace(
                   21, 37, "WHISPERWAY -- the bone oracle 's exam"));
  wkw_pad(out, "");
  wkw_pad(out, " keys: h/l near end j/k far end a carve x collapse y/n answer "
               "g pane r reset q quit");
  wkw_pad(out, "");
  {
    std::string band(80, ' ');
    for (uintlen_t x{}; x < wkw_nodes; ++x) {
      band[size_t(2 + x * 7)] = char('0' + x);
      band[size_t(3 + x * 7)] = st.near_ == x ? 'N' : ' ';
      band[size_t(4 + x * 7)] = st.far_ == x ? 'F' : ' ';
    }
    wkw_pad(out, band);
  }
  wkw_pad(out,
          " the palace: 0..9 the chambers , N the near end , F the far end");
  wkw_pad(out, "");
  std::snprintf(b, sizeof b,
                " the court asks: can the whisper travel %u -> %u ?",
                unsigned(u), unsigned(v));
  wkw_pad(out, b);
  wkw_pad(out, st.verdict ? std::string(" the oracle last spoke: ") +
                                (st.verdict == 'y' ? "YES" : "NO")
                          : std::string(" the oracle has not spoken yet"));
  std::snprintf(b, sizeof b,
                " the builder: passage %u -> %u ( a carves , x collapses )",
                unsigned(st.near_), unsigned(st.far_));
  wkw_pad(out, b);
  wkw_pad(out, "");
  std::snprintf(
      b, sizeof b,
      " chambers 10 | passages %u | bodies %u ( the oracle 's census )",
      unsigned(a.arcs), unsigned(a.comps));
  wkw_pad(out, b);
  std::snprintf(b, sizeof b,
                " favors %u/10 | doubts %u/3 | patience %u | ask %u | tick %u",
                unsigned(st.favors), unsigned(st.doubts), unsigned(st.patience),
                unsigned(qi), unsigned(st.tick));
  wkw_pad(out, b);
  wkw_pad(out, "");
  if (st.pane) {
    wkw_pad(out, std::string(" entrails: the cascade says ") + a.structured +
                     " ( the structured verdict )");
    wkw_pad(out,
            " the kernel: reachability_checker_t::can_reach ( reach.hpp )");
  } else {
    wkw_pad(out,
            " the oracle 's law: one body => the whisper travels both ways ;");
    wkw_pad(out, " between bodies it rides the one-way roads -- read + "
                 "re-shape the palace .");
  }
  wkw_pad(out, "");
  if (st.outcome() == 'W')
    wkw_pad(out, " THE PALACE IS YOURS -- ten favors , the oracle rests");
  else if (st.outcome() == 'L')
    wkw_pad(out, " THE COURT DISMISSES YOU -- three doubts , 'r' resets");
  else
    wkw_pad(out, " note: " + st.msg);
  wkw_pad(out, wkw_digest(qi, u, v, a.arcs, a.comps, st.favors, st.doubts,
                          st.patience, st.verdict ? st.verdict : '-',
                          st.outcome(), st.tick));
  while (out.size() < wkw_frame_bytes)
    wkw_pad(out, "");
  out.resize(wkw_frame_bytes);
}

inline bool wkw_audit_frames(const std::string &frames, uintlen_t expect_count,
                             const char *&why) noexcept {
  why = "";
  if (frames.size() % wkw_frame_bytes != 0 ||
      frames.size() / wkw_frame_bytes != expect_count) {
    why = "the frame stream is not the expected count of 1951-byte frames";
    return false;
  }
  for (uintlen_t frame = 0; frame < expect_count; ++frame) {
    const std::string one =
        frames.substr(uintlen_t(frame) * wkw_frame_bytes, wkw_frame_bytes);
    if (one.compare(0, 7, "\x1b[2J\x1b[H") != 0) {
      why = "a frame misses the clear-screen prefix";
      return false;
    }
    for (uintlen_t i = 7; i < one.size(); ++i) {
      const unsigned byte = static_cast<unsigned char>(one[size_t(i)]);
      if (byte == 0x1bu || (byte < 0x20u && byte != '\n')) {
        why = "a stray byte inside a frame";
        return false;
      }
    }
    for (uintlen_t row = 0; row < 24; ++row)
      if (one[size_t(7 + row * 81 + 80)] != '\n') {
        why = "a line is not exactly 80 visible columns";
        return false;
      }
  }
  return true;
}

inline std::string wkw_last_digest(const std::string &frames) noexcept {
  if (frames.size() < wkw_frame_bytes)
    return "";
  const std::string last =
      frames.substr(frames.size() - wkw_frame_bytes, wkw_frame_bytes);
  const uintlen_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  std::string out = last.substr(hit, last.find('\n', hit) - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}

inline uint64_t wkw_next(uint64_t &state) noexcept {
  state = state * 6364136223846793005ULL + 1442695040888963407ULL;
  uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  return z ^ (z >> 31);
}

} // namespace whisperway_detail

// the app face : the closure 's captures ARE the exam state .
inline tui_app_t make_whisperway_app() noexcept {
  whisperway_detail::wkw_state_t st{};
  whisperway_detail::wkw_open_arcs(st.arcs);
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      whisperway_detail::wkw_apply_key(st, key);
    ++st.tick;
    whisperway_detail::wkw_render(st, io);
    if (st.quit) {
      io.replace(uintlen_t(7), 80,
                 std::string(80, ' ').replace(
                     21, 37, "WHISPERWAY closed -- the oracle sleeps"));
      return false;
    }
    return true;
  };
  return app;
}

namespace whisperway_detail {

inline int wkw_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  failed += ok ? 0 : 1;
  std::printf("whisperway: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  return ok ? 0 : 1;
}

// a script pin : the fresh app runs the script + settles , the last digest
// must match + the frames audit clean + the optional needle shows .
inline void wkw_pin(const char *desc, const char *script, uintlen_t settle,
                    const char *want, const char *needle, int &total,
                    int &failed) {
  tui_app_t app = make_whisperway_app();
  std::string frames;
  tui_host_t::run_scripted(app, std::string(script), settle, frames);
  const char *why = "";
  const bool ok =
      wkw_last_digest(frames) == want &&
      wkw_audit_frames(frames, uintlen_t(std::string(script).size() + settle),
                       why) &&
      (!needle || frames.find(needle) != std::string::npos);
  wkw_fact(ok, desc, total, failed);
}

inline int run_whisperway_facts() noexcept {
  int total = 0, failed = 0;
  {
    bool arcs[wkw_nodes][wkw_nodes];
    wkw_open_arcs(arcs);
    bool table = true;
    for (uintlen_t i{}; i < wkw_asks; ++i)
      table =
          table && wkw_consult(arcs, wkw_af[i], wkw_at[i]).reach == wkw_ay[i];
    const wkw_answer_t a = wkw_consult(arcs, 0, 9);
    wkw_fact(table && a.arcs == 12 && a.comps == 4,
             "the oracle table : the 12 scheduled questions answer y n y n y n "
             "y n y y y n ( hand BFS ) , 12 passages , 4 bodies",
             total, failed);
  }
  wkw_pin("the opening frame : the census answers 4 bodies over 12 passages",
          "", 1, "[D] q0 0->9 a12 c4 f0 d0 p16 v- op t1", nullptr, total,
          failed);
  wkw_pin("carving 9->0 : the whole palace becomes ONE body", "llllllllla", 0,
          "[D] q0 0->9 a13 c1 f0 d0 p15 v- op t10", nullptr, total, failed);
  wkw_pin("collapsing 5->2 breaks the ring : seven bodies", "lllllkkx", 0,
          "[D] q0 0->9 a11 c7 f0 d0 p15 v- op t8", nullptr, total, failed);
  wkw_pin("the 10-answer win script : ten favors , the palace is yours",
          "ynynynynyy", 0, "[D] q10 0->5 a12 c4 f10 d0 p16 vy oW t10",
          "THE PALACE IS YOURS", total, failed);
  wkw_pin("three wrong answers : the court dismisses the augur", "nyn", 0,
          "[D] q3 6->2 a12 c4 f0 d3 p16 vy oL t3", "THE COURT DISMISSES YOU",
          total, failed);
  wkw_pin("a single 'g' lifts the entrails pane ( the kernel named on frame )",
          "g", 0, "[D] q0 0->9 a12 c4 f0 d0 p16 v- op t1",
          "reachability_checker_t::can_reach", total, failed);
  wkw_pin(
      "THE FRAME AUDIT : 10 keys + 2 settles audit clean ( 24x80 , CSI-clean )",
      "hklayngxkk", 2, "[D] q2 2->9 a11 c4 f2 d0 p15 vn op t12", nullptr, total,
      failed);
  {
    tui_app_t app = make_whisperway_app();
    std::string frames;
    tui_host_t::run_scripted(app, "kx", 0, frames);
    tui_host_t::run_scripted(app, "r", 0, frames);
    wkw_fact(wkw_last_digest(frames) == "[D] q0 0->9 a12 c4 f0 d0 p16 v- op t1",
             "'r' restores the opening palace", total, failed);
  }
  {
    tui_app_t app_a = make_whisperway_app();
    tui_app_t app_b = make_whisperway_app();
    std::string fa, fb;
    tui_host_t::run_scripted(app_a, "layng.", 2, fa);
    tui_host_t::run_scripted(app_b, "layng.", 2, fb);
    wkw_fact(fa == fb, "the same script twice renders byte-identical streams",
             total, failed);
  }
  {
    tui_app_t app = make_whisperway_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app, "yq", 0, frames);
    tui_host_t host;
    tui_app_t app2 = make_whisperway_app();
    std::string capture;
    host.run_piped(app2, "yq", 30, capture);
    wkw_fact(steps == 1 && frames.size() == wkw_frame_bytes &&
                 capture.find("WHISPERWAY closed") != std::string::npos,
             "the fresh app quits on 'q' ( scripted stops at the quitter , "
             "piped shows the goodbye )",
             total, failed);
  }
  std::printf("whisperway facts: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}

// THE SELF-FUZZ ( the bug hunt ) : random palaces , the fresh checker vs the
// independent BFS oracle on EVERY ordered pair -- can_reach must be exact +
// structured_may_reach sound ( yes => reachable , no => unreachable ) .
inline int run_whisperway_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  uint64_t state = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks{}, fails{};
  const uintlen_t rounds = iters ? uintlen_t(iters) : 400;
  for (uintlen_t round{}; round < rounds; ++round) {
    const uintlen_t n = 4 + uintlen_t(wkw_next(state) % 9);
    const uintlen_t pct = uintlen_t(6 + wkw_next(state) % 30);
    std::vector<std::vector<uintlen_t>> rows(n);
    for (uintlen_t x{}; x < n; ++x)
      for (uintlen_t y{}; y < n; ++y)
        if (x != y && uintlen_t(wkw_next(state) % 100) < pct)
          rows[size_t(x)].push_back(y);
    std::vector<uint8_t> rp(n * n, 0);
    for (uintlen_t s{}; s < n; ++s) {
      std::vector<uintlen_t> que{s};
      rp[size_t(s) * n + s] = 1;
      for (uintlen_t qi{}; qi < que.size(); ++qi)
        for (uintlen_t y : rows[size_t(que[qi])])
          if (!rp[size_t(s) * n + y]) {
            rp[size_t(s) * n + y] = 1;
            que.push_back(y);
          }
    }
    reachability_checker_t<version_t{}> exact{rows}, cascade{rows};
    for (uintlen_t x{}; x < n; ++x)
      for (uintlen_t y{}; y < n; ++y) {
        const bool want = rp[size_t(x) * n + y] != 0;
        ++checks;
        const bool kr = exact.can_reach(x, y);
        if (kr != want) {
          ++fails;
          std::printf("whisperway FIND: can_reach(%u,%u) kernel %s bfs %s\n",
                      unsigned(x), unsigned(y), kr ? "yes" : "no",
                      want ? "yes" : "no");
        }
        const may_bool_t mb = cascade.structured_may_reach(x, y);
        ++checks;
        if (mb != may_bool_t::idk && (mb == may_bool_t::yes) != want) {
          ++fails;
          std::printf("whisperway FIND: structured(%u,%u) unsound vs bfs\n",
                      unsigned(x), unsigned(y));
        }
      }
  }
  std::printf("whisperway self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(fails);
}

} // namespace whisperway_detail

inline int run_whisperway() noexcept {
  return whisperway_detail::run_whisperway_facts() |
         whisperway_detail::run_whisperway_selffuzz(400, 0x77697370683131ULL);
}

} // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) , over the run entry .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int
run_test_graph_users_tui_buddy_comp_group_a_usage_whisperway(int argc,
                                                             char **argv) {
  (void)argc;
  (void)argv;
  return whisperway_detail::run_whisperway_facts();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_buddy_comp_group_a_whisperway_FILE_
