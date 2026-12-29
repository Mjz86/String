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
// usage_fluegate.hpp -- FOUNDRY project 2 : THE FLUE GATE ( the
// dijkstra_shortest_path.hpp seat ) . the foundry 's flue run is a live
// weighted maze -- the hearth sits top-left , the chimney bottom-right , and
// the draft rides the SHORTEST POSITIVE PATH the lib 's dijkstra kernel
// answers . the keys move the stoker 's hand ( hjkl ) and every 'd' press
// CYCLES the damper under it : open ( cost 1 ) -> choke ( cost 4 ) -> brick
// ( no edge at all ) -- cause : the keys ; effect : the heat front
// re-routes through the maze on the very next frame ( the wave 's cost +
// the no-draft state both pinned ) .
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_live_comp_agent_f_fluegate_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_live_comp_agent_f_fluegate_FILE_
#include "../../../../dijkstra_shortest_path.hpp"
#include "../../../tui_host.hpp"

namespace mjz::graph_ns::test_ns {
namespace fluegate_detail {

using namespace mjz;
using namespace mjz::graph_ns;

inline constexpr uintlen_t fg_rows = 8;
inline constexpr uintlen_t fg_cols = 14;
inline constexpr uintlen_t fg_cells = fg_rows * fg_cols;
inline constexpr uintlen_t fg_frame_bytes = uintlen_t(7 + 24 * 81);
inline constexpr uintlen_t fg_inf = uintlen_t(-1);

// the damper wheel : OPEN cost 1 , CHOKE cost 4 , BRICK no edge at all .
inline constexpr uintlen_t fg_dampers = 3;
inline constexpr uintlen_t fg_cost[fg_dampers] = {1, 4, 0};
inline const char *fg_damper_name[fg_dampers] = {"OPEN", "CHOKE", "BRICK"};
inline const char fg_damper_glyph[fg_dampers] = {'.', '=', '#'};

inline uintlen_t fg_node(uintlen_t r, uintlen_t c) noexcept {
  return r * fg_cols + c;
}

struct fg_state_t {
  uintlen_t cr{};
  uintlen_t cc{};
  uintlen_t dampers[fg_rows][fg_cols]{};
  uintlen_t tick{};
  bool quit{};
  std::string msg{"cycle the dampers -- the draft re-routes"};
};

inline void fg_reset(fg_state_t &st) noexcept {
  st.cr = 0;
  st.cc = 0;
  for (uintlen_t r{}; r < fg_rows; ++r)
    for (uintlen_t c{}; c < fg_cols; ++c)
      st.dampers[r][c] = c == 3 && r != 0 && r != 6 ? 2
                         : c == 3 && r == 6         ? 1
                                                    : 0;
  st.msg = "the flue resets -- the wall gates at r0 + the r6 choke";
}

// the live draft : the CSR over the open cells + the lib dijkstra sweep .
struct fg_view_t {
  std::vector<std::vector<uintlen_t>> rows_list{};
  std::vector<uintlen_t> weights{};
  std::vector<uintlen_t> parents{};
  std::vector<uintlen_t> dist{};
  std::vector<uintlen_t> path{}; // hearth -> chimney ( path cells )
  uintlen_t open_count{};
  uintlen_t choke_count{};
  uintlen_t brick_count{};
  bool draft{};
};

inline void fg_recompute(const fg_state_t &st, fg_view_t &v) noexcept {
  v.rows_list.assign(fg_cells, {});
  v.open_count = v.choke_count = v.brick_count = 0;
  for (uintlen_t r{}; r < fg_rows; ++r)
    for (uintlen_t c{}; c < fg_cols; ++c) {
      const uintlen_t d = st.dampers[r][c];
      v.open_count += uintlen_t(d == 0);
      v.choke_count += uintlen_t(d == 1);
      v.brick_count += uintlen_t(d == 2);
    }
  std::vector<uintlen_t> edge_u{};
  std::vector<uintlen_t> edge_v{};
  for (uintlen_t r{}; r < fg_rows; ++r)
    for (uintlen_t c{}; c < fg_cols; ++c) {
      const uintlen_t u = fg_node(r, c);
      if (st.dampers[r][c] == 2)
        continue; // a bricked cell keeps no edge at all
      const uintlen_t dr[4] = {0u, 0u, 1u, uintlen_t(-1)};
      const uintlen_t dc[4] = {1u, uintlen_t(-1), 0u, 0u};
      for (uintlen_t k{}; k < 4; ++k) {
        const uintlen_t nr = r + dr[k];
        const uintlen_t nc = c + dc[k];
        if (nr >= fg_rows || nc >= fg_cols)
          continue;
        if (st.dampers[nr][nc] == 2)
          continue; // no draft enters a brick
        v.rows_list[size_t(u)].push_back(fg_node(nr, nc));
        edge_u.push_back(u);
        edge_v.push_back(fg_node(nr, nc));
      }
    }
  const auto forest = make_basic_forest<version_t{}>(v.rows_list);
  v.weights.assign(forest.edge_count(), 0);
  for (uintlen_t e{}; e < forest.edge_count(); ++e) {
    const uintlen_t to = edge_v[size_t(e)];
    const uintlen_t cost = fg_cost[st.dampers[to / fg_cols][to % fg_cols]];
    v.weights[size_t(e)] = cost;
  }
  auto [parents, dists] = calculate_shortest_positive_path_distanced<
      version_t{}, std::vector<uintlen_t>>(uintlen_t(0), forest, v.weights);
  v.parents = std::move(parents);
  v.dist.assign(dists.begin(), dists.begin() + fg_cells);
  // the heat front : walk the parents back from the chimney .
  v.draft = v.dist[fg_cells - 1] != fg_inf;
  v.path.clear();
  if (v.draft) {
    uintlen_t cur = fg_cells - 1;
    v.path.push_back(cur);
    while (cur != uintlen_t(0) && v.parents[size_t(cur)] != fg_inf) {
      cur = v.parents[size_t(cur)];
      v.path.push_back(cur);
    }
    std::reverse(v.path.begin(), v.path.end());
  }
}

inline void fg_apply_key(fg_state_t &st, char key) noexcept {
  if (st.quit)
    return;
  if (key == 'q') {
    st.quit = true;
    st.msg = "the stoker banks the fire -- the flue closes";
    return;
  }
  switch (key) {
  case 'h':
    if (st.cc == 0) {
      st.msg = "the hand rests on the west wall";
      return;
    }
    --st.cc;
    st.msg = "the hand steps west";
    return;
  case 'l':
    if (st.cc + 1 == fg_cols) {
      st.msg = "the hand rests on the east wall";
      return;
    }
    ++st.cc;
    st.msg = "the hand steps east";
    return;
  case 'k':
    if (st.cr == 0) {
      st.msg = "the hand rests on the roof";
      return;
    }
    --st.cr;
    st.msg = "the hand steps north";
    return;
  case 'j':
    if (st.cr + 1 == fg_rows) {
      st.msg = "the hand rests on the floor";
      return;
    }
    ++st.cr;
    st.msg = "the hand steps south";
    return;
  case 'd': {
    const uintlen_t was = st.dampers[st.cr][st.cc];
    st.dampers[st.cr][st.cc] = (was + 1) % fg_dampers;
    st.msg = std::string("the damper at r") + std::to_string(st.cr) + " c" +
             std::to_string(st.cc) + " cycles to " +
             fg_damper_name[st.dampers[st.cr][st.cc]] +
             " -- the draft re-routes";
    return;
  }
  case '0':
    fg_reset(st);
    return;
  default:
    return; // unknown keys : no state , no flash
  }
}

inline void fg_pad(const std::string &line, std::string &out) noexcept {
  const std::string fixed = line.substr(0, 80);
  out += fixed;
  if (fixed.size() < 80)
    out.append(80 - fixed.size(), ' ');
  out += '\n';
}

inline std::string fg_digest(const fg_state_t &st,
                             const fg_view_t &v) noexcept {
  std::string out = "[D] r";
  out += std::to_string(st.cr);
  out += "c";
  out += std::to_string(st.cc);
  out += " d";
  out += std::to_string(st.dampers[st.cr][st.cc]);
  out += v.draft ? " D" : " X";
  out += v.draft ? std::to_string(v.dist[fg_cells - 1]) : std::string("X");
  out += " L";
  out += v.draft ? std::to_string(v.path.size()) : std::string("X");
  out += " o";
  out += std::to_string(v.open_count);
  out += " k";
  out += std::to_string(v.choke_count);
  out += " b";
  out += std::to_string(v.brick_count);
  return out;
}

inline void fg_render(fg_state_t &st, std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  fg_view_t v;
  fg_recompute(st, v);
  const char pulse[4] = {'|', '/', '-', '\\'};
  std::string title = "FLUEGATE -- the heat-path desk ";
  title += pulse[st.tick % 4];
  fg_pad(title, out);
  fg_pad(" keys: hjkl=hand  d=cycle damper  0=reset  q=quit", out);
  {
    char buf[96];
    std::snprintf(buf, sizeof buf,
                  " hearth r0c0 -> chimney r%uc%u   hand r%uc%u %-5s  "
                  "open %u choke %u brick %u  tick %u",
                  unsigned(fg_rows - 1), unsigned(fg_cols - 1), unsigned(st.cr),
                  unsigned(st.cc), fg_damper_name[st.dampers[st.cr][st.cc]],
                  unsigned(v.open_count), unsigned(v.choke_count),
                  unsigned(v.brick_count), unsigned(st.tick));
    fg_pad(std::string(" ") + buf, out);
  }
  fg_pad(" >> " + st.msg, out);
  // the flue : 5-char cells , the wave rides the shortest path .
  std::vector<uint8_t> on_path(fg_cells, 0);
  for (uintlen_t cell : v.path)
    on_path[size_t(cell)] = 1;
  for (uintlen_t r{}; r < fg_rows; ++r) {
    std::string line = " r" + std::to_string(r) + "|";
    for (uintlen_t c{}; c < fg_cols; ++c) {
      const uintlen_t cell = fg_node(r, c);
      const bool cursor = r == st.cr && c == st.cc;
      char base = char(fg_damper_glyph[st.dampers[r][c]]);
      if (cell == 0)
        base = 'H';
      else if (cell == fg_cells - 1)
        base = 'C';
      else if (on_path[size_t(cell)])
        base = '~';
      const std::string glyph = cursor ? std::string("[") + base + "]"
                                       : std::string(" ") + base + " ";
      line += " " + glyph + " ";
    }
    fg_pad(line, out);
  }
  fg_pad(" legend: H hearth  C chimney  ~ the draft 's shortest path  . "
         "open  = choke ( cost 4 )  # brick",
         out);
  {
    std::string draft = " draft: ";
    if (v.draft) {
      draft += std::to_string(v.dist[fg_cells - 1]);
      draft += " heat-units over ";
      draft += std::to_string(v.path.size());
      draft += " cells";
    } else {
      draft += "NO DRAFT -- the bricks seal the flue";
    }
    fg_pad(" " + draft, out);
    std::string gauge = "heat [";
    for (uintlen_t i{}; i < 16; ++i)
      gauge += v.draft && i <= v.dist[fg_cells - 1] * 16 / 20 ? '#' : '.';
    gauge += "]";
    fg_pad(" " + gauge, out);
  }
  fg_pad(std::string(" the kernel : calculate_shortest_positive_path "
                     "_distanced over the CSR -- the parents walk is the "
                     "front"),
         out);
  fg_pad(" " + fg_digest(st, v), out);
  while (out.size() < fg_frame_bytes)
    fg_pad("", out);
  out.resize(fg_frame_bytes);
}

} // namespace fluegate_detail

// the app face : the closure 's captures ARE the state .
inline tui_app_t make_fluegate_app() noexcept {
  fluegate_detail::fg_state_t st{};
  fluegate_detail::fg_reset(st);
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      fluegate_detail::fg_apply_key(st, key);
    ++st.tick;
    fluegate_detail::fg_render(st, io);
    if (st.quit) {
      const std::string bye = "FLUEGATE closed -- the flue banks its fire ";
      io.replace(uintlen_t(7), 80, bye + std::string(80 - bye.size(), ' '));
      return false;
    }
    return true;
  };
  return app;
}

namespace fluegate_detail {

inline bool fg_audit_frames(const std::string &frames, uintlen_t expect_count,
                            const char *&why) noexcept {
  why = "";
  if (frames.size() % fg_frame_bytes != 0) {
    why = "the frame stream is not whole 1951-byte frames";
    return false;
  }
  const uintlen_t count = uintlen_t(frames.size() / fg_frame_bytes);
  if (count != expect_count) {
    why = "frame count mismatch";
    return false;
  }
  for (uintlen_t frame = 0; frame < count; ++frame) {
    const std::string one =
        frames.substr(size_t(frame) * fg_frame_bytes, fg_frame_bytes);
    if (one.compare(0, 7, "\x1b[2J\x1b[H") != 0) {
      why = "a frame misses the clear-screen prefix";
      return false;
    }
    for (uintlen_t pass = 7; pass < one.size(); ++pass) {
      const uintlen_t byte = uintlen_t(static_cast<unsigned char>(one[pass]));
      if (byte == 0x1bu) {
        why = "a stray escape inside a frame";
        return false;
      }
      if (byte < 0x20u && byte != uintlen_t('\n')) {
        why = "a control byte inside a frame";
        return false;
      }
    }
    for (uintlen_t row = 0; row < 24; ++row)
      if (one[uintlen_t(7) + row * 81 + 80] != '\n') {
        why = "a line is not exactly 80 columns";
        return false;
      }
  }
  return true;
}

inline std::string fg_last_digest(const std::string &frames) noexcept {
  if (frames.size() < fg_frame_bytes)
    return "";
  const std::string last =
      frames.substr(frames.size() - fg_frame_bytes, fg_frame_bytes);
  const uintlen_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  const uintlen_t end = last.find('\n', hit);
  std::string out = last.substr(hit, end - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}

// the independent brute : a plain priority-queue dijkstra over the same
// grid + weights -- no lib faces , just the textbook sweep .
inline std::vector<uintlen_t> fg_brute_dist(const fg_state_t &st) noexcept {
  std::vector<uintlen_t> dist(fg_cells, fg_inf);
  using item_t = std::pair<uintlen_t, uintlen_t>;
  std::priority_queue<item_t, std::vector<item_t>, std::greater<item_t>> heap;
  dist[0] = 0;
  heap.push({0, 0});
  while (!heap.empty()) {
    const auto [d, u] = heap.top();
    heap.pop();
    if (d != dist[size_t(u)])
      continue;
    const uintlen_t r = u / fg_cols;
    const uintlen_t c = u % fg_cols;
    if (st.dampers[r][c] == 2)
      continue;
    const uintlen_t dr[4] = {0u, 0u, 1u, uintlen_t(-1)};
    const uintlen_t dc[4] = {1u, uintlen_t(-1), 0u, 0u};
    for (uintlen_t k{}; k < 4; ++k) {
      const uintlen_t nr = r + dr[k];
      const uintlen_t nc = c + dc[k];
      if (nr >= fg_rows || nc >= fg_cols)
        continue;
      if (st.dampers[nr][nc] == 2)
        continue;
      const uintlen_t v = fg_node(nr, nc);
      const uintlen_t nd = d + fg_cost[st.dampers[nr][nc]];
      if (nd < dist[size_t(v)]) {
        dist[size_t(v)] = nd;
        heap.push({nd, v});
      }
    }
  }
  return dist;
}

// the lib path 's own validity : consecutive cells r adjacent + the cost
// sum equals the lib dist of the chimney .
inline bool fg_path_valid(const fg_state_t &st, const fg_view_t &v) noexcept {
  if (!v.draft)
    return v.path.empty();
  if (v.path.front() != 0 || v.path.back() != fg_cells - 1)
    return false;
  uintlen_t total{};
  for (uintlen_t i{}; i + 1 < v.path.size(); ++i) {
    const uintlen_t a = v.path[size_t(i)];
    const uintlen_t b = v.path[size_t(i + 1)];
    const uintlen_t ar = a / fg_cols, ac = a % fg_cols;
    const uintlen_t br = b / fg_cols, bc = b % fg_cols;
    const uintlen_t dr = ar > br ? ar - br : br - ar;
    const uintlen_t dc = ac > bc ? ac - bc : bc - ac;
    if (dr + dc != 1)
      return false;
    total += fg_cost[st.dampers[br][bc]];
  }
  return total == v.dist[fg_cells - 1];
}

inline int fg_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  if (!ok) {
    ++failed;
    std::printf("fluegate: %s ... FAIL\n", desc);
  } else {
    std::printf("fluegate: %s ... PASS\n", desc);
  }
  return ok ? 0 : 1;
}

inline int run_fluegate() {
  int total = 0;
  int failed = 0;
  fg_state_t st{};
  fg_reset(st);
  fg_view_t v;
  fg_recompute(st, v);

  // the pinned draft : the wall column c3 ( brick rows 1..7 except the
  // r6 choke ) + the open r0 gate -- the cheap route rides the roof .
  fg_fact(v.draft && v.dist[fg_cells - 1] == 20 && v.path.size() == 21,
          "the initial draft : 20 heat-units over 21 cells ( the roof gate )",
          total, failed);
  fg_fact(v.dist[0] == 0 && v.dist[fg_node(0, 13)] == 13,
          "the hearth answers 0 + the roof corner 13", total, failed);
  fg_fact(fg_path_valid(st, v), "the parents walk is a valid min-cost path",
          total, failed);
  fg_fact(fg_brute_dist(st) == v.dist,
          "the brute dijkstra answers the same distances", total, failed);

  // the damper cause-and-effect : bricking the roof gate reroutes the
  // draft through the r6 choke .
  {
    fg_state_t t{};
    fg_reset(t);
    t.dampers[0][3] = 2; // brick the r0c3 gate
    fg_view_t w;
    fg_recompute(t, w);
    fg_fact(w.draft && w.dist[fg_cells - 1] == 23,
            "bricking the roof gate reroutes : 23 heat-units ( every road "
            "now pays the r6 choke )",
            total, failed);
    fg_fact(w.path.size() == 21 && fg_path_valid(t, w),
            "the rerouted front still walks 21 cells", total, failed);
    // bricking the choke too : the flue seals .
    t.dampers[6][3] = 2;
    fg_view_t w2;
    fg_recompute(t, w2);
    fg_fact(!w2.draft && w2.dist[fg_cells - 1] == fg_inf,
            "bricking both gates seals the flue ( NO DRAFT )", total, failed);
    fg_fact(fg_brute_dist(t) == w2.dist,
            "the brute agrees on the sealed flue ( inf everywhere beyond )",
            total, failed);
  }
  // the choke detour cause-and-effect : choking the roof gate costs 3 more .
  {
    fg_state_t t{};
    fg_reset(t);
    t.dampers[0][3] = 1; // choke the r0c3 gate
    fg_view_t w;
    fg_recompute(t, w);
    fg_fact(w.draft && w.dist[fg_cells - 1] == 23 && w.path.size() == 21,
            "choking the roof gate : 23 heat-units over the same 21 cells",
            total, failed);
  }

  // the interactivity gate : the frames CHANGE under the keys .
  {
    tui_app_t app_a = make_fluegate_app();
    tui_app_t app_b = make_fluegate_app();
    std::string fa{}, fb{};
    tui_host_t::run_scripted(app_a, "llldd", 0, fa);
    tui_host_t::run_scripted(app_b, "llld", 0, fb);
    fg_fact(fa != fb, "one damper cycle apart answers different frames", total,
            failed);
    const std::string da = fg_last_digest(fa);
    fg_fact(da.find("D23") != std::string::npos,
            "the bricked-gate script ends at the 23-unit reroute", total,
            failed);
  }
  {
    tui_app_t app = make_fluegate_app();
    std::string f0{}, f1{};
    tui_host_t::run_scripted(app, "", 1, f0);
    tui_host_t::run_scripted(app, "d", 0, f1);
    fg_fact(f0 != f1,
            "the damper key changes the frame ( one key , one "
            "re-route )",
            total, failed);
  }

  // the frame audit : 12 frames , 24x80 , CSI-clean .
  {
    tui_app_t app = make_fluegate_app();
    std::string frames{};
    const uintlen_t steps =
        tui_host_t::run_scripted(app, "lllddjjjdd", 2, frames);
    const char *why = "";
    fg_fact(steps == 12 && fg_audit_frames(frames, 12, why),
            "the 12-frame audit ( 24x80 , clear-screen , CSI-clean )", total,
            failed);
    if (steps != 12 || !fg_audit_frames(frames, 12, why))
      std::printf("fluegate: audit why: %s ( steps %u )\n", why,
                  unsigned(steps));
    const std::string dig = fg_last_digest(frames);
    fg_fact(dig.find("b6") != std::string::npos &&
                dig.find("k2") != std::string::npos,
            "the last frame pins the 6 bricks + the 2 chokes ( the unbricked "
            "r3c3 gate )",
            total, failed);
  }

  // the self-fuzz : LCG flue runs -- random key scripts vs the state
  // model + the brute dijkstra differential + the frame law .
  {
    uintlen_t checks = 0;
    uintlen_t fails = 0;
    uint64_t state = 0x666c75656761ull;
    const auto next = [&state]() noexcept {
      state = state * 6364136223846793005ull + 1442695040888963407ull;
      return state >> 33;
    };
    for (uintlen_t round{}; round < 300; ++round) {
      std::string script;
      const uintlen_t n = 4 + uintlen_t(next() % 12);
      for (uintlen_t i{}; i < n; ++i) {
        static const char pool[8] = {'h', 'j', 'k', 'l', 'd', '0', 'z', 'q'};
        script += pool[next() % 8];
      }
      fg_state_t model{};
      fg_reset(model);
      uintlen_t applied{};
      for (char key : script) {
        if (key == 'q')
          break;
        fg_apply_key(model, key);
        ++applied;
      }
      tui_app_t app = make_fluegate_app();
      std::string frames{};
      tui_host_t::run_scripted(app, script, 0, frames);
      // arm A : the frame law ( count + 24x80 + CSI-clean ) .
      const char *why = "";
      ++checks;
      if (!fg_audit_frames(frames, applied, why))
        ++fails;
      // arm B : the app 's last digest vs the model 's fields .
      const std::string dig = fg_last_digest(frames);
      fg_view_t w;
      fg_recompute(model, w);
      const std::string want = fg_digest(model, w);
      ++checks;
      if (applied && dig != want)
        ++fails;
      // arm C : the brute dijkstra differential + the path validity .
      ++checks;
      if (fg_brute_dist(model) != w.dist)
        ++fails;
      ++checks;
      if (!fg_path_valid(model, w))
        ++fails;
    }
    std::printf("self-fuzz: %u checks, %u fails\n", unsigned(checks),
                unsigned(fails));
    if (fails)
      ++failed;
  }

  std::printf("fluegate: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}

} // namespace fluegate_detail

using fluegate_detail::run_fluegate;
} // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int
run_test_graph_users_tui_live_comp_agent_f_usage_fluegate(int argc,
                                                          char **argv) {
  (void)argc;
  (void)argv;
  return run_fluegate();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_live_comp_agent_f_fluegate_FILE_
