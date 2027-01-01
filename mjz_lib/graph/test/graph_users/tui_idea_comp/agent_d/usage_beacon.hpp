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
// usage_beacon.hpp -- AGENT D / project 4 : BEACON , the fog relay .
// twenty-four watchtowers ( 4x6 ) ; the flame rides the passes one league
// per level from the KEEP ( 00 ) , but FOG walls the map 's middle : the
// east passes at column 2 and the south passes at row 1 start shut . the
// keys open / close passes ( x / z ) , strike or douse the fire ( f ) and
// turn the budget ( m ) . EVERY step re-runs the lib BFS
// ( calculate_breadth_first_levels_and_parent ) over the live CSR ; the
// commission : the WARD tower ( 23 ) lit within the budget 's leagues .
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_d_beacon_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_d_beacon_FILE_
#include "../../../../search_breadth_first.hpp"
#include "../../../tui_host.hpp"
#include <cstdio>
#include <string>
#include <vector>

namespace mjz::graph_ns::test_ns {
namespace beacon_detail {

using namespace mjz;
using namespace mjz::graph_ns;

using bc_rows_t = std::vector<std::vector<uintlen_t>>;
inline constexpr uintlen_t bc_towers = 24; // 4 rows x 6 cols , k = row*6+col
inline constexpr uintlen_t bc_ward = 23, bc_npos = uintlen_t(-1);
inline constexpr uintlen_t bc_frame_bytes = uintlen_t(7 + 24 * 81);

// the fog : every pass starts open EXCEPT the east wall at column 2 and the
// south wall at row 1 ( the two fog walls across the relay 's way )
inline uint32_t bc_east_init() noexcept {
  uint32_t m{};
  for (uintlen_t r{}; r < 4; ++r)
    for (uintlen_t c{}; c < 5; ++c)
      if (c != 2)
        m |= uint32_t(1u << (r * 6 + c));
  return m;
}
inline uint32_t bc_south_init() noexcept {
  uint32_t m{};
  for (uintlen_t r{}; r < 3; ++r)
    for (uintlen_t c{}; c < 6; ++c)
      if (r != 1)
        m |= uint32_t(1u << (r * 6 + c));
  return m;
}
// the live CSR : the open passes as symmetric rows
inline bc_rows_t bc_rows(uint32_t east, uint32_t south) noexcept {
  bc_rows_t rows(bc_towers);
  const auto link = [&](uintlen_t a, uintlen_t b) noexcept {
    rows[size_t(a)].push_back(b);
    rows[size_t(b)].push_back(a);
  };
  for (uintlen_t r{}; r < 4; ++r)
    for (uintlen_t c{}; c < 6; ++c) {
      const uintlen_t k = r * 6 + c;
      if (c + 1 < 6 && ((east >> k) & 1u) != 0u)
        link(k, k + 1);
      if (r + 1 < 4 && ((south >> k) & 1u) != 0u)
        link(k, k + 6);
    }
  return rows;
}
// THE LIVE KERNEL : the fresh BFS over the live passes ( level = leagues+1 )
struct bc_bfs_t {
  std::vector<uintlen_t> level{};
  uintlen_t max{}, visited{};
};
inline bc_bfs_t bc_bfs(const bc_rows_t &rows,
                       const std::vector<uintlen_t> &sources) noexcept {
  bc_bfs_t r{};
  const traversal_result_t<version_t{}> forest =
      make_basic_forest<version_t{}>(rows);
  r.level.assign(size_t(rows.size()), 0);
  std::vector<uintlen_t> order(size_t(rows.size()), 0),
      parent(size_t(rows.size()), bc_npos);
  const auto cb = [](auto &&...) noexcept {};
  const auto [mx, visited] =
      calculate_breadth_first_levels_and_parent<version_t{}>(
          r.level, order, parent, forest, sources, cb, cb, cb);
  r.max = mx;
  r.visited = visited;
  return r;
}
// the derived board : the kernel 's answers + the census
struct bc_view_t {
  std::vector<uintlen_t> level{};
  uintlen_t max{}, lit{}, ward{};
  char outcome{'p'};
};
inline bc_view_t bc_view(bool on, uint32_t east, uint32_t south,
                         uintlen_t budget) noexcept {
  bc_view_t v{};
  std::vector<uintlen_t> sources;
  if (on)
    sources.push_back(0);
  const bc_bfs_t r = bc_bfs(bc_rows(east, south), sources);
  v.level = r.level;
  v.max = r.max;
  v.lit = r.visited;
  v.ward = v.level[bc_ward];
  v.outcome = (on && v.ward >= 1 && v.ward <= budget) ? 'W' : 'p';
  return v;
}
struct bc_state_t {
  uintlen_t cur{}, budget{9}, tick{};
  bool on{true}, quit{false};
  uint32_t east{bc_east_init()}, south{bc_south_init()};
  std::string msg{"open the fog walls -- the ward tower must see the flame"};
};
inline void bc_apply_key(bc_state_t &st, char key) noexcept {
  const uint32_t bit = uint32_t(1u << st.cur);
  const std::string tower = std::to_string(unsigned(st.cur));
  switch (key) {
  case 'h':
    if (st.cur % 6)
      --st.cur;
    else
      st.msg = "the surveyor already stands at the west edge";
    return;
  case 'l':
    if (st.cur % 6 != 5)
      ++st.cur;
    else
      st.msg = "the surveyor already stands at the east edge";
    return;
  case 'k':
    if (st.cur >= 6)
      st.cur -= 6;
    else
      st.msg = "the surveyor already stands at the north edge";
    return;
  case 'j':
    if (st.cur + 6 < bc_towers)
      st.cur += 6;
    else
      st.msg = "the surveyor already stands at the south edge";
    return;
  case 'x':
    if (st.cur % 6 != 5) {
      st.east ^= bit;
      st.msg = "pass " + tower + "--" + std::to_string(unsigned(st.cur + 1)) +
               (((st.east & bit) != 0u) ? " opens" : " fogs");
    } else
      st.msg = "no pass leads off the east edge";
    return;
  case 'z':
    if (st.cur / 6 != 3) {
      st.south ^= bit;
      st.msg = "pass " + tower + "--" + std::to_string(unsigned(st.cur + 6)) +
               (((st.south & bit) != 0u) ? " opens" : " fogs");
    } else
      st.msg = "no pass leads off the south edge";
    return;
  case 'f':
    st.on = !st.on;
    st.msg = st.on ? "the flint strikes at the keep"
                   : "the fire is out -- the whole map goes dark";
    return;
  case 'm':
    st.budget = st.budget == 9 ? 10 : st.budget == 10 ? 12 : 9;
    st.msg =
        "the league budget turns to " + std::to_string(unsigned(st.budget));
    return;
  case 'r':
    st = bc_state_t{};
    return;
  case 'q':
    st.quit = true;
    return;
  default:
    st.msg = std::string("the key '") + key +
             "' is not on the bench -- try hjkl xz f m r q";
    return;
  }
}
inline void bc_pad(std::string &out, const std::string &text) noexcept {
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
inline std::string bc_lvl2(uintlen_t v) noexcept {
  return v == 0
             ? std::string(" .")
             : (v < 10
                    ? std::string(" ") + char('0' + v)
                    : std::string(1, char('0' + v / 10)) + char('0' + v % 10));
}
inline void bc_render(const bc_state_t &st, std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const char pulse[4] = {'|', '/', '-', '\\'};
  const bc_view_t v = bc_view(st.on, st.east, st.south, st.budget);
  std::string title = "BEACON -- the fog relay ";
  title += pulse[st.tick % 4];
  bc_pad(out, std::string(80, ' ').replace((80 - title.size()) / 2,
                                           title.size(), title));
  bc_pad(out, "");
  bc_pad(
      out,
      " keys: h/j/k/l cursor x pass e z pass s f fire m budget r reset q quit");
  for (uintlen_t r{}; r < 4; ++r) { // the ridge , four rows of six
    std::string line(80, ' ');
    for (uintlen_t c{}; c < 6; ++c) {
      const uintlen_t k = r * 6 + c;
      const std::string core = std::string(1, char('0' + k / 10)) +
                               char('0' + k % 10) + ':' +
                               bc_lvl2(v.level[size_t(k)]);
      line.replace(size_t(3 + c * 10), 7,
                   (st.cur == k ? "{" : " ") + core +
                       (st.cur == k ? "}" : " "));
      if (c + 1 < 6)
        line.replace(size_t(3 + c * 10 + 7), 2,
                     ((st.east >> k) & 1u) ? "--" : "..");
    }
    bc_pad(out, line);
    if (r + 1 < 4) {
      std::string gap(80, ' ');
      for (uintlen_t c{}; c < 6; ++c)
        gap[size_t(3 + c * 10 + 2)] =
            ((st.south >> (r * 6 + c)) & 1u) ? '|' : '.';
      bc_pad(out, gap);
    }
  }
  bc_pad(out, " towers nn:ll ( the tower : its level , . dark ) , -- and | the "
              "open passes");
  bc_pad(out, " cursor " + std::to_string(unsigned(st.cur)) + " | fire " +
                  std::string(st.on ? "ON" : "OFF") + " | ward level " +
                  std::to_string(unsigned(v.ward)) + " | budget " +
                  std::to_string(unsigned(st.budget)) + " | max " +
                  std::to_string(unsigned(v.max)) + " | lit " +
                  std::to_string(unsigned(v.lit)));
  bc_pad(out, " the kernel: calculate_breadth_first_levels_and_parent ( "
              "search_breadth_first.hpp )");
  bc_pad(out, " the commission: the WARD tower ( 23 ) lit within the budget 's "
              "leagues");
  if (v.outcome == 'W')
    bc_pad(out,
           " THE RELAY IS COMPLETE -- the ward tower sees the flame in time");
  else
    bc_pad(out, " note: " + st.msg);
  bc_pad(out, std::string("[D] c") + std::to_string(unsigned(st.cur)) + " f" +
                  std::to_string(unsigned(st.on ? 1 : 0)) + " b" +
                  std::to_string(unsigned(st.budget)) + " L" +
                  std::to_string(unsigned(v.ward)) + " M" +
                  std::to_string(unsigned(v.max)) + " V" +
                  std::to_string(unsigned(v.lit)) + " o" +
                  std::string(1, v.outcome));
  while (out.size() < bc_frame_bytes)
    bc_pad(out, "");
  out.resize(bc_frame_bytes);
}
inline bool bc_audit_frames(const std::string &frames, uintlen_t expect_count,
                            const char *&why) noexcept {
  why = "";
  if (frames.size() % bc_frame_bytes != 0) {
    why = "not whole 1951-byte frames";
    return false;
  }
  if (frames.size() / bc_frame_bytes != expect_count) {
    why = "frame count mismatch";
    return false;
  }
  for (uintlen_t frame{}; frame < expect_count; ++frame) {
    const std::string one =
        frames.substr(frame * bc_frame_bytes, bc_frame_bytes);
    if (one.compare(0, 7, "\x1b[2J\x1b[H") != 0) {
      why = "a frame misses the clear-screen lead";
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
    for (uintlen_t row{}; row < 24; ++row)
      if (one[uintlen_t(7) + row * 81 + 80] != '\n') {
        why = "a line is not 80 columns";
        return false;
      }
  }
  return true;
}
inline std::string bc_last_digest(const std::string &frames) noexcept {
  if (frames.size() < bc_frame_bytes)
    return "";
  const std::string last =
      frames.substr(frames.size() - bc_frame_bytes, bc_frame_bytes);
  const uintlen_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  std::string out = last.substr(hit, last.find('\n', hit) - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}
inline uint64_t bc_next(uint64_t &state) noexcept {
  constexpr uint64_t mul = 6364136223846793005ULL, add = 1442695040888963407ULL;
  state = state * mul + add;
  uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  return z ^ (z >> 31);
}
// THE INDEPENDENT MODEL : the board re-derived with the author 's own BFS
// ( no lib types , no lib calls ) .
struct bc_model_t {
  uintlen_t cur{}, budget{9};
  uint32_t east{bc_east_init()}, south{bc_south_init()};
  bool on{true};
  void step(char key) noexcept {
    switch (key) {
    case 'h':
      if (cur % 6)
        --cur;
      return;
    case 'l':
      if (cur % 6 != 5)
        ++cur;
      return;
    case 'k':
      if (cur >= 6)
        cur -= 6;
      return;
    case 'j':
      if (cur + 6 < bc_towers)
        cur += 6;
      return;
    case 'x':
      if (cur % 6 != 5)
        east ^= uint32_t(1u << cur);
      return;
    case 'z':
      if (cur / 6 != 3)
        south ^= uint32_t(1u << cur);
      return;
    case 'f':
      on = !on;
      return;
    case 'm':
      budget = budget == 9 ? 10 : budget == 10 ? 12 : 9;
      return;
    case 'r':
      *this = bc_model_t{};
      return;
    default:
      return; // q carries no board state
    }
  }
  std::string digest() const noexcept {
    uint64_t lvl[bc_towers]{};
    uintlen_t queue[bc_towers]{}, qh{};
    if (on) {
      lvl[0] = 1;
      queue[qh++] = 0;
    }
    const auto each = [&](uintlen_t u, auto &&fn) noexcept {
      const uintlen_t r = u / 6, c = u % 6;
      if (c + 1 < 6 && ((east >> u) & 1u) != 0u)
        fn(u + 1);
      if (c > 0 && ((east >> (u - 1)) & 1u) != 0u)
        fn(u - 1);
      if (r + 1 < 4 && ((south >> u) & 1u) != 0u)
        fn(u + 6);
      if (r > 0 && ((south >> (u - 6)) & 1u) != 0u)
        fn(u - 6);
    };
    for (uintlen_t head{}; head < qh; ++head) {
      const uintlen_t u = queue[head];
      each(u, [&](uintlen_t t) noexcept {
        if (!lvl[t]) {
          lvl[t] = lvl[u] + 1;
          queue[qh++] = t;
        }
      });
    }
    uint64_t maxl{};
    for (uintlen_t t{}; t < bc_towers; ++t)
      maxl = maxl < lvl[t] ? lvl[t] : maxl;
    const uint64_t ward = lvl[bc_ward];
    const char outcome = (on && ward >= 1 && ward <= budget) ? 'W' : 'p';
    return std::string("[D] c") + std::to_string(unsigned(cur)) + " f" +
           std::to_string(unsigned(on ? 1 : 0)) + " b" +
           std::to_string(unsigned(budget)) + " L" +
           std::to_string(unsigned(ward)) + " M" +
           std::to_string(unsigned(maxl)) + " V" +
           std::to_string(unsigned(qh)) + " o" + std::string(1, outcome);
  }
};
// the kernel probe : the fresh BFS over hand rows ( max/visited : levels ) .
inline std::string bc_probe(const bc_rows_t &rows,
                            const std::vector<uintlen_t> &sources) noexcept {
  const bc_bfs_t r = bc_bfs(rows, sources);
  std::string out = std::to_string(unsigned(r.max)) + "/" +
                    std::to_string(unsigned(r.visited)) + " :";
  for (uintlen_t u{}; u < rows.size(); ++u)
    out += " " + std::to_string(unsigned(r.level[size_t(u)]));
  return out;
}
} // namespace beacon_detail
// the app face : the closure 's captures ARE the board .
inline tui_app_t make_beacon_app() noexcept {
  beacon_detail::bc_state_t st{};
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      beacon_detail::bc_apply_key(st, key);
    ++st.tick;
    beacon_detail::bc_render(st, io);
    if (st.quit) {
      const std::string bye = "BEACON closed -- the watch sleeps";
      io.replace(
          uintlen_t(7), 80,
          std::string(80, ' ').replace((80 - bye.size()) / 2, bye.size(), bye));
      return false;
    }
    return true;
  };
  return app;
}
namespace beacon_detail {
inline std::string bc_play(const std::string &keys, uintlen_t settle) noexcept {
  tui_app_t app = make_beacon_app();
  std::string frames;
  tui_host_t::run_scripted(app, keys, settle, frames);
  return frames;
}
inline int bc_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  if (!ok)
    ++failed;
  std::printf("beacon: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  return ok ? 0 : 1;
}
inline int run_beacon_facts() noexcept {
  using namespace beacon_detail;
  int total = 0, failed = 0;
  {
    bc_rows_t rows(4);
    rows[0].push_back(1);
    rows[0].push_back(2);
    rows[0].push_back(3);
    rows[1].push_back(0);
    rows[2].push_back(0);
    rows[3].push_back(0);
    bc_fact(bc_probe(rows, {0}) == "2/4 : 1 2 2 2",
            "the star : the three arms light at level two", total, failed);
  }
  {
    bc_rows_t rows(2);
    bc_fact(bc_probe(rows, {}) == "0/0 : 0 0",
            "no fire : nothing lights , max level 0", total, failed);
  }
  {
    bc_rows_t rows(4);
    rows[0].push_back(1);
    rows[1].push_back(0);
    rows[1].push_back(2);
    rows[2].push_back(1);
    rows[2].push_back(3);
    rows[3].push_back(2);
    bc_fact(bc_probe(rows, {1, 3}) == "3/4 : 2 1 2 3",
            "two flints : the later source rides the earlier 's light", total,
            failed);
  }
  bc_fact(bc_last_digest(bc_play("", 1)) == "[D] c0 f1 b9 L0 M4 V6 op",
          "the fog map : the walls hold the flame to six towers , max level 4",
          total, failed);
  bc_fact(bc_last_digest(bc_play("jllxlz", 0)) == "[D] c9 f1 b9 L9 M9 V18 oW",
          "the two-wall opening : the ward lights at level nine ( W )", total,
          failed);
  bc_fact(bc_last_digest(bc_play("f", 0)) == "[D] c0 f0 b9 L0 M0 V0 op",
          "a single 'f' : the fire dies , the whole ridge goes dark", total,
          failed);
  {
    const std::string fa = bc_play("lxfzmjhl", 4), fb = bc_play("lxfzmjhl", 4);
    const char *why = "";
    bc_fact(fa == fb && bc_audit_frames(fa, 12, why),
            "the same script twice is byte-identical + the 12-frame audit",
            total, failed);
    bc_fact(bc_play("h", 2) != bc_play("l", 2) &&
                bc_play("l", 2) != bc_play("x", 2),
            "scripts h / l / x render three different frame streams", total,
            failed);
  }
  bc_fact(bc_last_digest(bc_play("xz.r", 0)) == "[D] c0 f1 b9 L0 M4 V6 op" &&
              bc_last_digest(bc_play("xz.", 0)) != "[D] c0 f1 b9 L0 M4 V6 op",
          "'r' restores the fog map after two passes shut", total, failed);
  {
    tui_host_t host;
    tui_app_t app = make_beacon_app();
    std::string capture;
    std::string frames;
    host.run_piped(app, "lq", 30, capture);
    bc_fact(capture.size() >= bc_frame_bytes &&
                capture.substr(capture.size() - bc_frame_bytes)
                        .compare(0, 7, "\x1b[2J\x1b[H") == 0 &&
                capture.find("BEACON closed") != std::string::npos,
            "the piped capture ends in the whole BEACON goodbye frame", total,
            failed);
    tui_app_t app2 =
        make_beacon_app(); // a FRESH app : the piped one already quit
    bc_fact(
        tui_host_t::run_scripted(app2, "lq", 0, frames) == 1,
        "'q' quits on the second step of lq ( steps == 1 on the fresh app )",
        total, failed);
  }
  std::printf("beacon facts: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}
// >= 500 seeded checks : arm A random graphs + random flints -- the kernel vs
// the author 's own BFS + the neighbor law ; arm B scripts vs the model .
inline int run_beacon_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  using namespace beacon_detail;
  uint64_t state = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks = 0, fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 700;
  for (uintlen_t round{}; round < rounds; ++round) {
    const uintlen_t n = 3 + uintlen_t(bc_next(state) % 8);
    bc_rows_t rows(n);
    for (uintlen_t e{}, pairs = uintlen_t(bc_next(state) % (n * 2)); e < pairs;
         ++e) {
      const uintlen_t a = uintlen_t(bc_next(state) % n),
                      b = uintlen_t(bc_next(state) % n);
      if (a == b)
        continue;
      bool have{};
      for (uintlen_t t : rows[size_t(a)])
        have = have || t == b;
      if (!have) {
        rows[size_t(a)].push_back(b);
        rows[size_t(b)].push_back(a);
      }
    }
    std::vector<uintlen_t> sources;
    for (uintlen_t u{}; u < n; ++u)
      if (bc_next(state) % 3 == 0)
        sources.push_back(u);
    const bc_bfs_t k = bc_bfs(rows, sources);
    // the author 's own BFS , seeded per source IN ORDER like the kernel
    // ( each flood drains fully ; a lit later source keeps its level )
    std::vector<uint64_t> lvl(size_t(n), 0);
    std::vector<uintlen_t> queue;
    uintlen_t qh{};
    for (uintlen_t s : sources)
      if (!lvl[size_t(s)]) {
        lvl[size_t(s)] = 1;
        queue.push_back(s);
        for (; qh < queue.size(); ++qh) {
          const uintlen_t u = queue[size_t(qh)];
          for (uintlen_t t : rows[size_t(u)])
            if (!lvl[size_t(t)]) {
              lvl[size_t(t)] = lvl[size_t(u)] + 1;
              queue.push_back(t);
            }
        }
      }
    uint64_t maxl{};
    for (uintlen_t u{}; u < n; ++u)
      maxl = maxl < lvl[size_t(u)] ? lvl[size_t(u)] : maxl;
    ++checks;
    bool same = k.max == maxl && k.visited == queue.size();
    for (uintlen_t u{}; u < n; ++u)
      same = same && k.level[size_t(u)] == lvl[size_t(u)];
    if (!same)
      ++fails;
    ++checks; // the neighbor law : lit neighbors differ by <= 1 , dark have no
              // lit neighbor
    bool law = true;
    for (uintlen_t u{}; u < n; ++u)
      for (uintlen_t t : rows[size_t(u)]) {
        if (lvl[size_t(u)] && lvl[size_t(t)])
          law = law && lvl[size_t(u)] + 1 >= lvl[size_t(t)] &&
                lvl[size_t(t)] + 1 >= lvl[size_t(u)];
        if (!lvl[size_t(u)] && lvl[size_t(t)])
          law = false;
      }
    if (!law)
      ++fails;
  }
  const std::string key_bag = "hjklxzfmr";
  for (uintlen_t round{}; round < 350; ++round) {
    bc_model_t model;
    std::string script;
    const uintlen_t len = uintlen_t(6 + bc_next(state) % 25);
    for (uintlen_t idx = 0; idx < len; ++idx)
      script += key_bag[uintlen_t(bc_next(state) % key_bag.size())];
    tui_app_t app = make_beacon_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 3, frames);
    for (char k : script)
      model.step(k);
    ++checks;
    if (bc_last_digest(frames) != model.digest())
      ++fails;
    const char *why = "";
    ++checks;
    if (!bc_audit_frames(frames, uintlen_t(script.size() + 3), why))
      ++fails;
  }
  std::printf("beacon self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(fails);
}
} // namespace beacon_detail
inline int run_beacon() noexcept {
  return beacon_detail::run_beacon_facts() |
         beacon_detail::run_beacon_selffuzz(700, 0x626561636f6e31ULL);
}
} // namespace mjz::graph_ns::test_ns
// THE NORMALIZED MAIN : int run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv)
// with _ being / -- the cmake wrapper calls this face over the run entry .
namespace mjz::graph_ns::test_ns {
inline int
run_test_graph_users_tui_idea_comp_agent_d_usage_beacon(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return beacon_detail::run_beacon_facts();
}
} // namespace mjz::graph_ns::test_ns
#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_d_beacon_FILE_
