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
// usage_sparkfall.hpp -- AGENT B / project 3 : SPARKFALL , the relay
// spark crawl . the BFS kernel ( search_breadth_first.hpp ) re-levels
// the nine relay towers EVERY beat ; the spark must reach every tower
// within 5 beats ( W ) , 3 dark beats put out the town ( L ) .
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_b_sparkfall_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_b_sparkfall_FILE_
#include "../../../../search_breadth_first.hpp"
#include "../../../tui_host.hpp"
#include <cstdio>
#include <string>
#include <vector>

namespace mjz::graph_ns::test_ns {
namespace sparkfall_detail {

using namespace mjz;
using namespace mjz::graph_ns;

using sf_forest_t = traversal_result_t<version_t{}>;
inline constexpr uintlen_t sf_nodes = 9;
inline constexpr uintlen_t sf_frame_bytes = uintlen_t(7 + 24 * 81);

// the live grid : the ring wire i->i+1 and the jump wire i->i+4 ( mod 9 ) .
// THE LIVE KERNEL : the leveled BFS , every beat .
inline std::vector<std::vector<uintlen_t>> sf_rows(const bool *ring,
                                                   const bool *far) noexcept {
  std::vector<std::vector<uintlen_t>> rows(sf_nodes);
  for (uintlen_t i{}; i < sf_nodes; ++i) {
    if (ring[i])
      rows[i].push_back((i + 1) % sf_nodes);
    if (far[i])
      rows[i].push_back((i + 4) % sf_nodes);
  }
  return rows;
}

inline void sf_span_rows(const std::vector<std::vector<uintlen_t>> &rows,
                         uintlen_t entry, std::vector<uintlen_t> &level,
                         std::vector<uintlen_t> &parent, uintlen_t &span,
                         uintlen_t &visited) noexcept {
  const sf_forest_t grid = make_basic_forest<version_t{}>(rows);
  level.assign(sf_nodes, 0);
  parent.assign(sf_nodes, 0);
  std::vector<uintlen_t> order(sf_nodes, 0), entries{entry};
  auto noop = [](auto &&...) noexcept {};
  const auto [m, h] = calculate_breadth_first_levels_and_parent<version_t{}>(
      level, order, parent, grid, entries, noop, noop, noop);
  span = m;
  visited = h;
}

inline std::string sf_digest_of(uintlen_t cursor, uintlen_t entry,
                                uintlen_t arcs, uintlen_t span,
                                uintlen_t visited, uintlen_t streak,
                                uintlen_t tick, char o) noexcept {
  return "[D] c" + std::to_string(unsigned(cursor)) + " e" +
         std::to_string(unsigned(entry)) + " a" +
         std::to_string(unsigned(arcs)) + " L" +
         std::to_string(unsigned(span)) + " V" +
         std::to_string(unsigned(visited)) + " s" +
         std::to_string(unsigned(streak)) + " t" +
         std::to_string(unsigned(tick)) + " o" + std::string(1, o);
}

struct sf_state_t {
  bool ring[9]{true, true, true, true, true, true, true, true, true};
  bool far[9]{};
  uintlen_t cursor{}, entry{}, streak{}, tick{};
  bool won{false}, pane{false}, quit{false};
  uintlen_t arcs() const noexcept {
    uintlen_t n{};
    for (uintlen_t i{}; i < sf_nodes; ++i)
      n += uintlen_t(ring[i]) + uintlen_t(far[i]);
    return n;
  }
  char outcome() const noexcept { return streak >= 3 ? 'L' : won ? 'W' : 'p'; }
};
inline void sf_load(sf_state_t &st) noexcept { st = sf_state_t{}; }
// the beat : the fresh BFS answers the spark 's span and catch .
inline void sf_beat(sf_state_t &st) noexcept {
  if (st.outcome() != 'p')
    return;
  std::vector<uintlen_t> level, parent;
  uintlen_t span{}, visited{};
  sf_span_rows(sf_rows(st.ring, st.far), st.entry, level, parent, span,
               visited);
  if (visited < sf_nodes)
    ++st.streak;
  else
    st.streak = 0;
  if (span <= 5 && visited == sf_nodes)
    st.won = true;
}

inline void sf_apply_key(sf_state_t &st, char key) noexcept {
  switch (key) {
  case 'h':
  case 'a':
    st.cursor = (st.cursor + sf_nodes - 1) % sf_nodes;
    break;
  case 'l':
  case 'd':
    st.cursor = (st.cursor + 1) % sf_nodes;
    break;
  case 'x':
    st.ring[st.cursor] = !st.ring[st.cursor];
    break;
  case 'j':
    st.far[st.cursor] = !st.far[st.cursor];
    break;
  case 's':
    st.entry = (st.entry + 1) % sf_nodes;
    break;
  case 'g':
    st.pane = !st.pane;
    break;
  case 'r':
    sf_load(st);
    break;
  case 'q':
    st.quit = true;
    break;
  default:
    break;
  }
}
inline void sf_pad(std::string &out, const std::string &text) noexcept {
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
inline void sf_render(const sf_state_t &st, std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const char pulse[4] = {'|', '/', '-', '\\'};
  std::string title = "SPARKFALL -- the relay spark crawl ";
  title += pulse[st.tick % 4];
  sf_pad(out, std::string(80, ' ').replace((80 - title.size()) / 2,
                                           title.size(), title));
  sf_pad(out, " keys: h/l=tower (a/d) x=ring wire j=jump wire s=strike g=pane "
              "r=reset q=quit");
  std::vector<uintlen_t> level, parent;
  uintlen_t span{}, visited{};
  sf_span_rows(sf_rows(st.ring, st.far), st.entry, level, parent, span,
               visited);
  std::string row = " towers", rr = " ring  ", jr = " jump  ", lv = " level ",
              pn = " pane: ";
  for (uintlen_t i{}; i < sf_nodes; ++i) {
    row += st.cursor == i ? " [" : "  ";
    row += char('0' + i);
    row += st.cursor == i ? ']' : ' ';
    if (st.entry == i)
      row += '*';
    else
      row += ' ';
    rr += st.ring[i] ? '=' : '.';
    rr += ' ';
    jr += st.far[i] ? '=' : '.';
    jr += ' ';
    lv += level[i] ? char('0' + level[i]) : 'X';
    lv += ' ';
    pn += i == st.entry ? 'R' : (level[i] ? char('0' + parent[i]) : 'X');
    pn += ' ';
  }
  sf_pad(out, row);
  sf_pad(out, rr);
  sf_pad(out, jr);
  sf_pad(out, " span " + std::to_string(unsigned(span)) + " | lit " +
                  std::to_string(unsigned(visited)) + "/9 | arcs " +
                  std::to_string(unsigned(st.arcs())) + " | tick " +
                  std::to_string(unsigned(st.tick)) + " | strike *");
  sf_pad(out, " the law: the spark must light all 9 towers within 5 beats");
  if (st.pane) {
    sf_pad(out, lv);
    sf_pad(out, pn);
    sf_pad(out, " the kernel: calculate_breadth_first_levels_and_parent");
  }
  if (st.outcome() == 'W')
    sf_pad(out, " THE SPARK IS CAUGHT -- every tower lit within 5 beats");
  else if (st.outcome() == 'L')
    sf_pad(out, " THE TOWN GOES DARK -- 3 dark beats , 'r' resets the grid");
  else
    sf_pad(out, " note: wire jump cables so the crawl spans only 5 beats");
  sf_pad(out, sf_digest_of(st.cursor, st.entry, st.arcs(), span, visited,
                           st.streak, st.tick, st.outcome()));
  while (out.size() < sf_frame_bytes)
    sf_pad(out, "");
  out.resize(sf_frame_bytes);
}
inline bool sf_audit_frames(const std::string &frames, uintlen_t expect_count,
                            const char *&why) noexcept {
  why = "";
  if (frames.size() % sf_frame_bytes != 0 ||
      frames.size() / sf_frame_bytes != expect_count) {
    why = "bad frame count";
    return false;
  }
  for (uintlen_t frame = 0; frame < expect_count; ++frame) {
    const std::string one =
        frames.substr(uintlen_t(frame) * sf_frame_bytes, sf_frame_bytes);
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
inline std::string sf_last_digest(const std::string &frames) noexcept {
  if (frames.size() < sf_frame_bytes)
    return "";
  const std::string last =
      frames.substr(frames.size() - sf_frame_bytes, sf_frame_bytes);
  const uintlen_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  std::string out = last.substr(hit, last.find('\n', hit) - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}
inline uint64_t sf_next(uint64_t &state) noexcept {
  constexpr uint64_t mul = 6364136223846793005ULL, add = 1442695040888963407ULL;
  state = state * mul + add;
  uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  return z ^ (z >> 31);
}
// THE INDEPENDENT MODEL : the grid re-derived with the author 's own
// queue crawl ( no lib types , no lib calls ) .
struct sf_model_t {
  bool mring[9]{true, true, true, true, true, true, true, true, true};
  bool mfar[9]{};
  uintlen_t cursor{}, entry{}, streak{}, tick{};
  bool won{false};
  static void m_span(const bool *ring, const bool *far, uintlen_t entry,
                     uintlen_t &span, uintlen_t &visited) noexcept {
    uintlen_t tg[9][2], tn[9]{}, level[9]{}, q[9]{}, head{}, tail{};
    for (uintlen_t i{}; i < 9; ++i) {
      if (ring[i])
        tg[i][tn[i]++] = (i + 1) % 9;
      if (far[i])
        tg[i][tn[i]++] = (i + 4) % 9;
    }
    level[entry] = 1;
    q[head++] = entry;
    span = 1;
    while (head != tail) {
      const uintlen_t u = q[tail++];
      for (uintlen_t e{}; e < tn[u]; ++e) {
        const uintlen_t v = tg[u][e];
        if (level[v])
          continue;
        level[v] = level[u] + 1;
        if (level[v] > span)
          span = level[v];
        q[head++] = v;
      }
    }
    visited = 0;
    for (uintlen_t i{}; i < 9; ++i)
      visited += uintlen_t(level[i] != 0);
  }
  uintlen_t m_arcs() const noexcept {
    uintlen_t n{};
    for (uintlen_t i{}; i < 9; ++i)
      n += uintlen_t(mring[i]) + uintlen_t(mfar[i]);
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
    case 'j':
      mfar[cursor] = !mfar[cursor];
      break;
    case 's':
      entry = (entry + 1) % 9;
      break;
    case 'r':
      *this = sf_model_t{};
      break;
    default:
      break;
    }
    if (outcome() == 'p') {
      uintlen_t span{}, visited{};
      m_span(mring, mfar, entry, span, visited);
      if (visited < 9)
        ++streak;
      else
        streak = 0;
      if (span <= 5 && visited == 9)
        won = true;
    }
    ++tick;
  }
  std::string digest() const noexcept {
    uintlen_t span{}, visited{};
    m_span(mring, mfar, entry, span, visited);
    return sf_digest_of(cursor, entry, m_arcs(), span, visited, streak, tick,
                        outcome());
  }
};
} // namespace sparkfall_detail

// the app face : the closure 's captures ARE the grid state .
inline tui_app_t make_sparkfall_app() noexcept {
  sparkfall_detail::sf_state_t st{};
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      sparkfall_detail::sf_apply_key(st, key);
    ++st.tick;
    sparkfall_detail::sf_beat(st);
    sparkfall_detail::sf_render(st, io);
    if (st.quit) {
      const std::string bye = "SPARKFALL closed -- the storm passes";
      io.replace(
          uintlen_t(7), 80,
          std::string(80, ' ').replace((80 - bye.size()) / 2, bye.size(), bye));
      return false;
    }
    return true;
  };
  return app;
}
namespace sparkfall_detail {

inline int sf_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  if (!ok)
    ++failed;
  std::printf("sparkfall: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  return ok ? 0 : 1;
}

inline int run_sparkfall_facts() noexcept {
  using namespace sparkfall_detail;
  int total = 0, failed = 0;
  const bool ringing[9] = {true, true, true, true, true,
                           true, true, true, true};
  const bool nofar[9] = {};
  const auto pin = [&](const char *script, const char *want, const char *banner,
                       const char *desc) noexcept {
    tui_app_t app = make_sparkfall_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 0, frames);
    const std::string last =
        frames.substr(frames.size() - sf_frame_bytes, sf_frame_bytes);
    sf_fact(sf_last_digest(frames) == want &&
                (!banner || last.find(banner) != std::string::npos),
            desc, total, failed);
  };
  {
    std::vector<uintlen_t> level, parent;
    uintlen_t span{}, visited{};
    sf_span_rows(sf_rows(ringing, nofar), 0, level, parent, span, visited);
    bool ok = span == 9 && visited == 9 && parent[0] == uintlen_t(~uintlen_t());
    for (uintlen_t i{}; i < sf_nodes; ++i)
      ok = ok && level[i] == i + 1 && (i == 0 || parent[i] == i - 1);
    sf_fact(ok,
            "the load grid: the ring crawl levels the towers 1..9 off the"
            " strike and the parent chain walks the ring backwards",
            total, failed);
  }
  {
    bool faring[9] = {};
    faring[0] = true;
    std::vector<uintlen_t> level, parent;
    uintlen_t span{}, visited{};
    sf_span_rows(sf_rows(ringing, faring), 0, level, parent, span, visited);
    const uintlen_t want[9] = {1, 2, 3, 4, 2, 3, 4, 5, 6};
    bool ok = span == 6 && visited == 9 && parent[4] == 0;
    for (uintlen_t i{}; i < sf_nodes; ++i)
      ok = ok && level[i] == want[i];
    sf_fact(ok,
            "one jump wire ( 0->4 ): the crawl re-levels to 1 2 3 4 2 3 4 5 6"
            " ( span 6 )",
            total, failed);
  }
  {
    std::vector<std::vector<uintlen_t>> star(sf_nodes);
    for (uintlen_t i{1}; i < sf_nodes; ++i)
      star[0].push_back(i);
    std::vector<uintlen_t> level, parent;
    uintlen_t span{}, visited{};
    sf_span_rows(star, 0, level, parent, span, visited);
    bool ok = span == 2 && visited == 9;
    for (uintlen_t i{1}; i < sf_nodes; ++i)
      ok = ok && level[i] == 2 && parent[i] == 0;
    sf_fact(ok,
            "the star: every tower lights at level 2 off the strike ( span 2 )",
            total, failed);
  }
  pin(".", "[D] c0 e0 a9 L9 V9 s0 t1 op", nullptr,
      "one idle beat: the ring crawl spans 9 beats , all 9 towers lit");
  pin("j", "[D] c0 e0 a10 L6 V9 s0 t1 op", nullptr,
      "a lone 'j' wires the jump 0->4 and the span drops to 6");
  pin("jllllj", "[D] c4 e0 a11 L5 V9 s0 t6 oW", "THE SPARK IS CAUGHT",
      "the 6-key win script: jump wires 0->4 and 4->8 hold the span at 5 ( W "
      ")");
  pin("x..", "[D] c0 e0 a8 L1 V1 s3 t3 oL", "THE TOWN GOES DARK",
      "cutting the ring wire 0->1 strands the strike ( 1 lit , 3 dark beats , "
      "L )");
  pin("s", "[D] c0 e1 a9 L9 V9 s0 t1 op", nullptr,
      "a lone 's' moves the strike to tower 1 ( the ring still spans 9 )");
  {
    tui_app_t a = make_sparkfall_app(), b = make_sparkfall_app();
    std::string fa, fb;
    tui_host_t::run_scripted(a, "xjjsllgj..", 3, fa);
    tui_host_t::run_scripted(b, "xjjsllgj..", 3, fb);
    const std::string last =
        fa.substr(fa.size() - sf_frame_bytes, sf_frame_bytes);
    const char *why = "";
    sf_fact(fa == fb,
            "determinism: the same 10-key script twice is byte-identical",
            total, failed);
    sf_fact(
        sf_audit_frames(fa, 13, why) &&
            last.find("calculate_breadth_first_levels_and_parent") !=
                std::string::npos,
        "THE FRAME AUDIT: the 13-frame stream ( 10 keys + 3 settles ) audits"
        " clean and carries the kernel 's own name",
        total, failed);
  }
  {
    tui_host_t host;
    tui_app_t app = make_sparkfall_app();
    std::string capture;
    host.run_piped(app, "lq", 30, capture);
    tui_app_t app2 = make_sparkfall_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app2, "lq", 0, frames);
    sf_fact(capture.size() >= sf_frame_bytes &&
                capture.substr(capture.size() - sf_frame_bytes)
                        .compare(0, 7, "\x1b[2J\x1b[H") == 0 &&
                capture.find("SPARKFALL closed") != std::string::npos &&
                steps == 1,
            "the piped face ends in the whole goodbye frame , 'q' quits on lq",
            total, failed);
  }
  std::printf("sparkfall facts: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}
// >= 500 deterministic seeded checks : random key scripts through the
// real app ( the kernel re-runs every beat ) vs the independent model .
inline int run_sparkfall_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  using namespace sparkfall_detail;
  uint64_t state = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks = 0, fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 300;
  const std::string bag = "hlxjsgr.d";
  for (uintlen_t round{}; round < rounds; ++round) {
    sf_model_t model;
    std::string script;
    const uintlen_t len = uintlen_t(6 + sf_next(state) % 25);
    for (uintlen_t idx = 0; idx < len; ++idx)
      script += bag[uintlen_t(sf_next(state) % bag.size())];
    tui_app_t app = make_sparkfall_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 3, frames);
    for (char k : script)
      model.step(k);
    for (uintlen_t i{}; i < 3; ++i)
      model.step(0);
    ++checks;
    if (sf_last_digest(frames) != model.digest())
      ++fails;
    const char *why = "";
    ++checks;
    if (!sf_audit_frames(frames, uintlen_t(script.size() + 3), why))
      ++fails;
  }
  std::printf("sparkfall self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(fails);
}
} // namespace sparkfall_detail

inline int run_sparkfall() noexcept {
  return sparkfall_detail::run_sparkfall_facts() |
         sparkfall_detail::run_sparkfall_selffuzz(300, 0x73706131ULL);
}
} // namespace mjz::graph_ns::test_ns

// THE NORMALIZED MAIN : run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) .
namespace mjz::graph_ns::test_ns {
inline int
run_test_graph_users_tui_idea_comp_agent_b_usage_sparkfall(int argc,
                                                           char **argv) {
  (void)argc;
  (void)argv;
  return sparkfall_detail::run_sparkfall_facts();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_b_sparkfall_FILE_
