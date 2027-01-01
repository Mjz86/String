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
// usage_pigeon.hpp -- AGENT E / project 3 : PIGEON , the rooftop courier
// console . an 8x8 city ( 64 nodes ) , the west wind prices east hops
// +1 and gusty roofs price landings +1 ; EVERY step re-runs the lib A*
// ( calculate_A_start_path ) with manhattan-to-perch potentials .
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_e_pigeon_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_e_pigeon_FILE_
#include "../../../../dijkstra_A_start.hpp"
#include "../../../tui_host.hpp"
#include <cstdio>
#include <string>
#include <vector>

namespace mjz::graph_ns::test_ns {
namespace pigeon_detail {
using namespace mjz;
using namespace mjz::graph_ns;

inline constexpr uintlen_t epg_frame_bytes = uintlen_t(7 + 24 * 81);
inline constexpr uintlen_t epg_perch[8] = {0, 7, 56, 63, 29, 42, 11, 54};

inline void epg_build(const uint8_t cell[64],
                      std::vector<std::vector<uintlen_t>> &rows,
                      std::vector<std::vector<uintlen_t>> &wrows,
                      std::vector<uintlen_t> &et) noexcept {
  rows.assign(64, {}), wrows.assign(64, {}), et.clear();
  const intlen_t dr[4] = {-1, 1, 0, 0}, dc[4] = {0, 0, -1, 1};
  for (uintlen_t u{}; u < 64; ++u) {
    if (cell[u] == 2)
      continue; // the broken roofs launch nothing
    const uintlen_t ur = u / 8, uc = u % 8;
    for (uintlen_t d{}; d < 4; ++d) {
      const intlen_t vr = intlen_t(ur) + dr[d], vc = intlen_t(uc) + dc[d];
      if (vr < 0 || vr > 7 || vc < 0 || vc > 7)
        continue;
      const uintlen_t v = uintlen_t(vr) * 8 + uintlen_t(vc);
      if (cell[v] == 2)
        continue;
      rows[u].push_back(v);
      et.push_back(v);
      wrows[u].push_back(
          uintlen_t(1 + (cell[v] == 1 ? 1 : 0) + (vc > intlen_t(uc) ? 1 : 0)));
    }
  }
}
// THE LIVE KERNEL : A* over the live rooftop CSR .
inline std::vector<uintlen_t>
epg_astar(const std::vector<std::vector<uintlen_t>> &rows,
          const std::vector<uintlen_t> &weights, uintlen_t entry,
          uintlen_t exit_node, const std::vector<uintlen_t> &pots) noexcept {
  return calculate_A_start_path<version_t{}>(
      entry, exit_node, make_basic_forest<version_t{}>(rows), weights, pots);
}
struct epg_route_t {
  std::vector<uintlen_t> path{}, nodes{};
  uintlen_t cost{};
};
inline epg_route_t epg_route(const uint8_t cell[64], uintlen_t entry,
                             uintlen_t exit_node) noexcept {
  std::vector<std::vector<uintlen_t>> rows, wrows;
  std::vector<uintlen_t> weights, et;
  epg_build(cell, rows, wrows, et);
  std::vector<uintlen_t> pots(64);
  const uintlen_t er = exit_node / 8, ec = exit_node % 8;
  for (uintlen_t n{}; n < 64; ++n)
    pots[n] = (n / 8 > er ? n / 8 - er : er - n / 8) +
              (n % 8 > ec ? n % 8 - ec : ec - n % 8);
  for (uintlen_t u{}; u < 64; ++u)
    weights.insert(weights.end(), wrows[u].begin(), wrows[u].end());
  epg_route_t rt;
  rt.path = epg_astar(rows, weights, entry, exit_node, pots);
  for (uintlen_t e : rt.path) {
    rt.cost += weights[e];
    rt.nodes.push_back(et[e]);
  }
  return rt;
}
// the independent dijkstra oracle ( no lib types , no lib calls ) .
inline std::vector<uintlen_t> epg_dist(const uint8_t cell[64],
                                       uintlen_t entry) noexcept {
  std::vector<std::vector<uintlen_t>> rows, wrows;
  std::vector<uintlen_t> et;
  epg_build(cell, rows, wrows, et);
  std::vector<uintlen_t> dist(64, uintlen_t(-1));
  std::vector<uint8_t> done(64, 0);
  if (cell[entry] != 2)
    dist[entry] = 0;
  for (;;) {
    uintlen_t bu = uintlen_t(-1);
    for (uintlen_t u{}; u < 64; ++u)
      if (!done[u] && dist[u] != uintlen_t(-1) &&
          (bu == uintlen_t(-1) || dist[u] < dist[bu]))
        bu = u;
    if (bu == uintlen_t(-1))
      break;
    done[bu] = 1;
    for (uintlen_t k{}; k < rows[bu].size(); ++k) {
      const uintlen_t v = rows[bu][k], cand = dist[bu] + wrows[bu][k];
      if (dist[v] == uintlen_t(-1) || cand < dist[v])
        dist[v] = cand;
    }
  }
  return dist;
}

struct epg_state_t {
  uint8_t cell[64]{};
  uintlen_t pigeon{36}, perch{0}, deliveries{}, tick{};
  bool quit{false};
  std::string msg{"fly the courier home -- the route re-prices every beat"};
};
inline void epg_load(epg_state_t &st) noexcept {
  for (auto &c : st.cell)
    c = 0;
  st.cell[19] = st.cell[38] = st.cell[45] = 1; // the gusty roofs
  st.cell[21] = 2;                             // the broken roof ( 2,5 )
  st.pigeon = 36, st.perch = 0, st.deliveries = 0, st.tick = 0;
  st.quit = false;
  st.msg = "fly the courier home -- the route re-prices every beat";
}

inline void epg_fly(epg_state_t &st, int dr, int dc) noexcept {
  const intlen_t r = intlen_t(st.pigeon / 8) + dr,
                 c = intlen_t(st.pigeon % 8) + dc;
  if (r < 0 || r > 7 || c < 0 || c > 7) {
    st.msg = "the flock turns back at the edge";
    return;
  }
  const uintlen_t n = uintlen_t(r) * 8 + uintlen_t(c);
  if (st.cell[n] == 2) {
    st.msg = std::string("the roof at ") + char('0' + int(r)) +
             char('0' + int(c)) + " is broken";
    return;
  }
  st.pigeon = n;
  st.msg = std::string("the pigeon flies to ") + char('0' + int(r)) +
           char('0' + int(c));
}

inline void epg_apply_key(epg_state_t &st, char key) noexcept {
  switch (key) {
  case 'h':
  case 'a':
    epg_fly(st, 0, -1);
    return;
  case 'l':
  case 'd':
    epg_fly(st, 0, 1);
    return;
  case 'k':
  case 'w':
    epg_fly(st, -1, 0);
    return;
  case 'j':
  case 's':
    epg_fly(st, 1, 0);
    return;
  case 'p':
    st.perch = (st.perch + 1) % 8;
    st.msg = "the perch hops on down the table";
    return;
  case 'b': {
    const uintlen_t pc = epg_perch[st.perch];
    if (pc == st.pigeon) {
      st.msg = "the pigeon 's own roof stays sound";
      return;
    }
    st.cell[pc] = uint8_t((st.cell[pc] + 1) % 3);
    st.msg =
        std::string("the perch roof turns ") + (st.cell[pc] == 0   ? "open"
                                                : st.cell[pc] == 1 ? "gusty"
                                                                   : "broken");
    return;
  }
  case 'r':
    epg_load(st);
    return;
  case 'q':
    st.quit = true;
    return;
  default:
    st.msg =
        std::string("the key '") + key + "' is off the wing -- hjkl p b r q";
    return;
  }
}

inline void epg_pad(std::string &out, const std::string &text) noexcept {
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

inline std::string epg_digest(const epg_state_t &st, uintlen_t cost,
                              bool none) noexcept {
  uintlen_t broken{}, gusty{};
  for (auto c : st.cell) {
    broken += c == 2;
    gusty += c == 1;
  }
  return std::string("[D] p") + std::to_string(unsigned(st.pigeon)) + " e" +
         std::to_string(unsigned(epg_perch[st.perch])) + " d" +
         std::to_string(unsigned(st.deliveries)) + " b" +
         std::to_string(unsigned(broken)) + " x" +
         std::to_string(unsigned(gusty)) +
         (none ? " c-" : " c" + std::to_string(unsigned(cost))) + " t" +
         std::to_string(unsigned(st.tick));
}

inline void epg_render(const epg_state_t &st, std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const std::string title = "PIGEON -- the rooftop courier";
  epg_pad(out, std::string(80, ' ').replace((80 - title.size()) / 2,
                                            title.size(), title));
  epg_pad(out, " keys: hjkl/adws fly p=perch b=roof r=reset q=quit");
  const uintlen_t perch_node = epg_perch[st.perch];
  const epg_route_t rt = epg_route(st.cell, st.pigeon, perch_node);
  bool onpath[64]{};
  for (uintlen_t n : rt.nodes)
    onpath[n] = true;
  onpath[st.pigeon] = onpath[perch_node] = false;
  for (uintlen_t r{}; r < 8; ++r) { // the eight rooftops
    std::string line = std::string(" ") + char('0' + int(r));
    for (uintlen_t c{}; c < 8; ++c) {
      const uintlen_t n = r * 8 + c;
      const char ch = st.pigeon == n    ? 'P'
                      : perch_node == n ? '@'
                      : onpath[n]       ? '*'
                      : st.cell[n] == 2 ? '#'
                      : st.cell[n] == 1 ? '~'
                                        : '.';
      line += std::string(" ") + ch + " ";
    }
    epg_pad(out, line);
  }
  uintlen_t broken{}, gusty{};
  for (auto c : st.cell) {
    broken += c == 2;
    gusty += c == 1;
  }
  const bool none = rt.path.empty();
  epg_pad(out, none
                   ? " no route -- the gust wall holds the courier"
                   : " the route: " + std::to_string(unsigned(rt.path.size())) +
                         " hops , cost " + std::to_string(unsigned(rt.cost)));
  epg_pad(out, " PIGEON hud: deliveries " +
                   std::to_string(unsigned(st.deliveries)) + " | broken " +
                   std::to_string(unsigned(broken)) + " | gusty " +
                   std::to_string(unsigned(gusty)) +
                   " | kernel calculate_A_start_path");
  epg_pad(out, st.deliveries >= 3
                   ? "THE LOFT 'S CHAMPION COURIER -- three banked"
                   : " bank " + std::to_string(unsigned(st.deliveries)) +
                         " deliveries -- three makes the champion");
  epg_pad(
      out,
      " the wind prices east hops +1 , gusty roofs +1 ; the potential is the");
  epg_pad(out, " manhattan crow-flight to the perch .  note: " + st.msg);
  epg_pad(out, epg_digest(st, rt.cost, none));
  while (out.size() < epg_frame_bytes)
    epg_pad(out, "");
  out.resize(epg_frame_bytes);
}

inline bool epg_audit_frames(const std::string &frames, uintlen_t expect,
                             const char *&why) noexcept {
  why = "";
  if (frames.size() % epg_frame_bytes != 0 ||
      frames.size() / epg_frame_bytes != expect) {
    why = "the stream is not the expected whole 24x80 frames";
    return false;
  }
  for (uintlen_t f{}, count = frames.size() / epg_frame_bytes; f < count; ++f) {
    const uintlen_t base = f * epg_frame_bytes;
    if (frames.compare(base, 7, "\x1b[2J\x1b[H") != 0) {
      why = "a frame misses the clear-screen lead";
      return false;
    }
    for (uintlen_t i = 7; i < epg_frame_bytes; ++i) {
      const uintlen_t b =
          uintlen_t(static_cast<unsigned char>(frames[base + i]));
      if (b == 0x1bu || (b < 0x20u && b != uintlen_t('\n'))) {
        why = "a stray escape or control byte";
        return false;
      }
    }
    for (uintlen_t r{}; r < 24; ++r)
      if (frames[base + 7 + r * 81 + 80] != '\n') {
        why = "a line is not 80 columns";
        return false;
      }
  }
  return true;
}

inline std::string epg_last_digest(const std::string &frames) noexcept {
  if (frames.size() < epg_frame_bytes)
    return "";
  const std::string last = frames.substr(frames.size() - epg_frame_bytes);
  const uintlen_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  std::string out = last.substr(hit, last.find('\n', hit) - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}

inline uint64_t epg_next(uint64_t &state) noexcept {
  state = state * 6364136223846793005ULL + 1442695040888963407ULL;
  return state ^ (state >> 29);
}

} // namespace pigeon_detail

// the app face : the closure 's captures ARE the courier state .
inline tui_app_t make_pigeon_app() noexcept {
  pigeon_detail::epg_state_t st{};
  pigeon_detail::epg_load(st);
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      pigeon_detail::epg_apply_key(st, key);
    if (st.pigeon == pigeon_detail::epg_perch[st.perch]) {
      ++st.deliveries;
      st.perch = (st.perch + 1) % 8;
      st.msg = "DELIVERED -- the loft banks it and the perch hops on";
    }
    ++st.tick;
    pigeon_detail::epg_render(st, io);
    if (st.quit) {
      const std::string bye_title = "PIGEON closed -- the loft roosts";
      const std::string bye_line = std::string(80, ' ').replace(
          (80 - bye_title.size()) / 2, bye_title.size(), bye_title);
      io.replace(uintlen_t(7), 80, bye_line);
      return false;
    }
    return true;
  };
  return app;
}

namespace pigeon_detail {

inline int epg_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  if (!ok)
    ++failed;
  std::printf("pigeon: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  return ok ? 0 : 1;
}
inline std::string epg_play(const char *script, uintlen_t settle) noexcept {
  tui_app_t app = make_pigeon_app();
  std::string f;
  tui_host_t::run_scripted(app, script, settle, f);
  return f.size() < epg_frame_bytes ? f : f.substr(f.size() - epg_frame_bytes);
}

inline int run_pigeon_facts() noexcept {
  int total = 0, failed = 0;
  {
    const std::vector<std::vector<uintlen_t>> rows{{1, 2}, {}, {1}};
    const std::vector<uintlen_t> w{3, 1, 1}, zero{0, 0, 0};
    const std::vector<uintlen_t> p = epg_astar(rows, w, 0, 1, zero);
    const std::vector<uintlen_t> want{1, 2};
    epg_fact(p == want,
             "the pinned A* : 0->1 rides the two-hop ( 1+1 beats 3 )", total,
             failed);
  }
  {
    const std::vector<std::vector<uintlen_t>> rows{{1, 2}, {}, {1}},
        r2{{2}, {}, {}};
    const std::vector<uintlen_t> w{2, 5, 9}, zero{0, 0, 0}, w2{1};
    const std::vector<uintlen_t> p1 = epg_astar(rows, w, 0, 1, zero);
    epg_fact(
        p1.size() == 1 && p1[0] == 0 && epg_astar(r2, w2, 0, 1, zero).empty() &&
            epg_astar(rows, w, 0, 0, zero).empty(),
        "the direct edge wins ; the walled exit and the home cell answer empty",
        total, failed);
  }
  {
    epg_fact(epg_last_digest(epg_play("", 1)) == "[D] p36 e0 d0 b1 x3 c8 t1",
             "the opening city : the route home costs 8 over the rooftops",
             total, failed);
  }
  {
    uint8_t cell[64]{};
    const bool wind =
        epg_route(cell, 0, 3).cost == 6 && epg_route(cell, 0, 18).cost == 6;
    cell[1] = 1; // the gusty roof at ( 0,1 )
    const uintlen_t cost = epg_route(cell, 0, 2).cost;
    for (uintlen_t r{}; r < 8; ++r)
      cell[r * 8 + 1] = 2; // the broken column
    epg_fact(wind && cost == 5 && epg_route(cell, 0, 2).path.empty(),
             "the wind law , the gusty landing +1 , the broken wall cuts",
             total, failed);
  }
  {
    epg_fact(epg_last_digest(epg_play("bb", 0)) == "[D] p36 e0 d0 b2 x3 c- t2",
             "two 'b' : the perch floats over a broken roof , no route", total,
             failed);
  }
  {
    epg_fact(epg_last_digest(epg_play("pppplk", 0)) ==
                 "[D] p29 e42 d1 b1 x3 c5 t6",
             "the delivery : four perch hops then two flights bank the first",
             total, failed);
  }
  {
    epg_fact(epg_last_digest(epg_play("hhhhh", 0)) ==
                 "[D] p32 e0 d0 b1 x3 c4 t5",
             "five west presses : four flights then the city 's edge holds",
             total, failed);
  }
  {
    tui_app_t a = make_pigeon_app(), b = make_pigeon_app(),
              c = make_pigeon_app();
    std::string fa, fb, fc, fd;
    tui_host_t::run_scripted(a, "plkbb", 2, fa);
    tui_host_t::run_scripted(b, "plkbb", 2, fb);
    tui_host_t::run_scripted(c, "plkbbphjkl", 2, fc);
    tui_host_t::run_scripted(a, "h", 2, fd);
    const char *why = "";
    epg_fact(fa == fb && epg_audit_frames(fa, 7, why),
             "the same script twice renders byte-identical clean frames", total,
             failed);
    epg_fact(epg_audit_frames(fc, 12, why) && fd != fc,
             "THE FRAME AUDIT : the 10-key play is clean , scripts differ",
             total, failed);
  }
  {
    tui_host_t host;
    tui_app_t app = make_pigeon_app(), app2 = make_pigeon_app(),
              app3 = make_pigeon_app();
    std::string cap, f2;
    host.run_piped(app, "pq", 30, cap);
    const uintlen_t steps = tui_host_t::run_scripted(app2, "pq", 0, f2);
    tui_host_t::run_scripted(app3, "plk", 0, f2);
    tui_host_t::run_scripted(app3, "r", 0, f2);
    epg_fact(cap.size() >= epg_frame_bytes &&
                 cap.find("PIGEON closed") != std::string::npos && steps == 1 &&
                 epg_last_digest(f2) == "[D] p36 e0 d0 b1 x3 c8 t1",
             "the piped goodbye , the quit step count , the reset", total,
             failed);
  }
  std::printf("pigeon facts: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}

// >= 500 checks over random key scripts : each play runs the real app ,
// the kernel digest is checked against the dijkstra oracle and the audit .
inline int run_pigeon_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  uint64_t state = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks = 0, fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 1000;
  const std::string bag = "hjkladwspbrx.";
  for (uintlen_t r{}; r < rounds; ++r) {
    epg_state_t model;
    epg_load(model);
    std::string script;
    for (uintlen_t i{}, len = uintlen_t(6 + epg_next(state) % 24); i < len; ++i)
      script += bag[uintlen_t(epg_next(state) % bag.size())];
    tui_app_t app = make_pigeon_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 3, frames);
    for (uintlen_t step{}, n = uintlen_t(script.size() + 3); step < n; ++step) {
      if (step < script.size())
        epg_apply_key(model, script[step]);
      if (model.pigeon == epg_perch[model.perch]) {
        ++model.deliveries;
        model.perch = (model.perch + 1) % 8;
      }
      ++model.tick;
    }
    const std::vector<uintlen_t> dist = epg_dist(model.cell, model.pigeon);
    const uintlen_t pn = epg_perch[model.perch];
    const bool none = dist[pn] == uintlen_t(-1);
    ++checks;
    if (epg_last_digest(frames) != epg_digest(model, dist[pn], none))
      ++fails;
    const char *why = "";
    ++checks;
    if (!epg_audit_frames(frames, uintlen_t(script.size() + 3), why))
      ++fails;
  }
  std::printf("pigeon self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(fails);
}

} // namespace pigeon_detail

inline int run_pigeon() noexcept {
  return pigeon_detail::run_pigeon_facts() |
         pigeon_detail::run_pigeon_selffuzz(260, 0x504947454f4e31ULL);
}
} // namespace mjz::graph_ns::test_ns

// THE NORMALIZED MAIN : run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this own entry .
namespace mjz::graph_ns::test_ns {
inline int
run_test_graph_users_tui_idea_comp_agent_e_usage_pigeon(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return pigeon_detail::run_pigeon_facts();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_e_pigeon_FILE_
