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
// usage_hearsay.hpp -- AGENT H project 1 : RUMORMILL , the court rumor flood .
// a 9x16 hall , pillars ( t ) and up to four RANKED gossips ( g ) -- every step
// re-runs the lib multi-source BFS ( calculate_breadth_first_levels_and_parent
// , search.hpp ) over the live CSR : the gossips seed in rank order and each
// flood DRAINS FULLY before the next seeds ( rank 1 owns the open hall ) .
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_h_hearsay_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_h_hearsay_FILE_
#include "../../../../search.hpp"
#include "../../../tui_host.hpp"
#include <array>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace mjz::graph_ns::test_ns {
namespace hearsay_detail {

using namespace mjz;
using namespace mjz::graph_ns;

using rm_forest_t = traversal_result_t<version_t{}>;
inline constexpr uintlen_t rm_rows_n = 9;
inline constexpr uintlen_t rm_cols_n = 16;
inline constexpr uintlen_t rm_nodes = rm_rows_n * rm_cols_n;
inline constexpr uintlen_t rm_frame_bytes = uintlen_t(7 + 24 * 81);
inline constexpr uintlen_t rm_max_gossips = 4;
inline constexpr char rm_b36[] = "0123456789abcdefghijklmnopqrstuvwxyz";

struct rm_flood_t {
  std::vector<uintlen_t> level{}, parent{};
  uintlen_t max_level{}, visited{};
};

// THE LIVE KERNEL : the fresh multi-source BFS over the live grid CSR .
inline rm_flood_t rm_flood(const std::vector<char> &walls,
                           const std::vector<uintlen_t> &seats) noexcept {
  std::vector<std::vector<uintlen_t>> rows(rm_nodes);
  for (uintlen_t r{}; r < rm_rows_n; ++r)
    for (uintlen_t c{}; c < rm_cols_n; ++c) {
      const uintlen_t id = r * rm_cols_n + c;
      if (walls[id])
        continue;
      if (r && !walls[id - rm_cols_n])
        rows[id].push_back(id - rm_cols_n);
      if (r + 1 < rm_rows_n && !walls[id + rm_cols_n])
        rows[id].push_back(id + rm_cols_n);
      if (c && !walls[id - 1])
        rows[id].push_back(id - 1);
      if (c + 1 < rm_cols_n && !walls[id + 1])
        rows[id].push_back(id + 1);
    }
  const rm_forest_t forest = make_basic_forest<version_t{}>(rows);
  rm_flood_t out{};
  out.level.assign(rm_nodes, 0);
  out.parent.assign(rm_nodes, 0);
  std::vector<uintlen_t> order(rm_nodes, 0);
  auto [maxl, vis] = calculate_breadth_first_levels_and_parent<version_t{}>(
      out.level, order, out.parent, forest, seats,
      [](uintlen_t, uintlen_t, uintlen_t) noexcept {},
      [](edge_id_t<version_t{}>) noexcept {},
      [](edge_id_t<version_t{}>) noexcept {});
  out.max_level = maxl;
  out.visited = vis;
  return out;
}

// the owner rank ( 1..4 ) of a claimed cell : walk the parent chain home .
inline uintlen_t rm_rank_of(const rm_flood_t &f,
                            const std::vector<uintlen_t> &seats,
                            uintlen_t v) noexcept {
  uintlen_t at = v;
  while (f.parent[at] != uintlen_t(-1))
    at = f.parent[at];
  for (uintlen_t g{}; g < seats.size(); ++g)
    if (seats[g] == at)
      return g + 1;
  return 0;
}

struct rm_state_t {
  uintlen_t r{4}, c{8};
  std::vector<char> walls{std::vector<char>(rm_nodes, 0)};
  std::vector<uintlen_t> seats{};
  uintlen_t tick{};
  bool quit{false};
  std::string msg{"plant a gossip with g -- rank 1 floods first"};
};

inline void rm_apply_key(rm_state_t &st, char key) noexcept {
  const uintlen_t id = st.r * rm_cols_n + st.c;
  uintlen_t seat_at{rm_max_gossips};
  for (uintlen_t g{}; g < st.seats.size(); ++g)
    if (st.seats[g] == id)
      seat_at = g;
  if (key == 'h') {
    if (st.c) {
      --st.c;
      st.msg = "the ear slides west";
    } else
      st.msg = "the west edge of the hall";
  } else if (key == 'l') {
    if (st.c + 1 < rm_cols_n) {
      ++st.c;
      st.msg = "the ear slides east";
    } else
      st.msg = "the east edge of the hall";
  } else if (key == 'k') {
    if (st.r) {
      --st.r;
      st.msg = "the ear slides north";
    } else
      st.msg = "the north edge of the hall";
  } else if (key == 'j') {
    if (st.r + 1 < rm_rows_n) {
      ++st.r;
      st.msg = "the ear slides south";
    } else
      st.msg = "the south edge of the hall";
  } else if (key == 't') {
    if (seat_at != rm_max_gossips) {
      st.msg = "a gossip sits there -- move them with g first";
      return;
    }
    st.walls[id] = char(st.walls[id] ? 0 : 1);
    st.msg = st.walls[id] ? "a pillar rises" : "the pillar falls";
  } else if (key == 'g') {
    if (seat_at != rm_max_gossips) {
      st.seats.erase(st.seats.begin() + intlen_t(seat_at));
      st.msg = "the gossip departs";
    } else if (st.walls[id])
      st.msg = "no gossip may stand on a pillar";
    else if (st.seats.size() >= rm_max_gossips)
      st.msg = "four gossips already whisper";
    else {
      st.seats.push_back(id);
      st.msg = std::string("a gossip takes the seat ( rank ") +
               std::to_string(unsigned(st.seats.size())) + " )";
    }
  } else if (key == 'r') {
    st = rm_state_t{};
  } else if (key == 'q') {
    st.quit = true;
  } else {
    st.msg = (key == '.' || key == ' ')
                 ? "the court waits"
                 : std::string("the key '") + key +
                       "' is not in the hall -- try hjkl t g r q";
  }
}

inline void rm_pad(std::string &out, const std::string &text) noexcept {
  std::string line = text.size() > 80 ? text.substr(0, 80) : text;
  for (char &ch : line)
    if (ch < 32 || ch > 126)
      ch = '.';
  (out += line).append(80 - line.size(), ' ') += '\n';
}

inline std::string
rm_digest_str(uintlen_t r, uintlen_t c, uintlen_t walls_n,
              const std::vector<uintlen_t> &seats,
              const std::array<uintlen_t, rm_max_gossips> &claims,
              uintlen_t open_un, uintlen_t max_level) noexcept {
  char buf[64];
  std::snprintf(buf, sizeof buf, "[D] c%u,%u w%u g%u s", unsigned(r),
                unsigned(c), unsigned(walls_n), unsigned(seats.size()));
  std::string d = buf;
  for (uintlen_t g{}; g < seats.size(); ++g)
    d += std::string(g ? ";" : "") + char('0' + seats[g] / rm_cols_n) + ',' +
         char('0' + seats[g] % rm_cols_n);
  const char tag[4] = {'a', 'b', 'c', 'd'};
  for (uintlen_t g{}; g < rm_max_gossips; ++g)
    d += std::string(" ") + tag[g] + std::to_string(unsigned(claims[g]));
  return d + " u" + std::to_string(unsigned(open_un)) + " L" +
         std::to_string(unsigned(max_level));
}

// the whole app view of the fresh kernel : the claims census + the digest .
inline std::string rm_kernel_digest(const rm_state_t &st) noexcept {
  const rm_flood_t f = rm_flood(st.walls, st.seats);
  std::array<uintlen_t, rm_max_gossips> claims{};
  uintlen_t open_un{}, walls_n{};
  for (uintlen_t v{}; v < rm_nodes; ++v) {
    if (st.walls[v]) {
      walls_n++;
      continue;
    }
    if (f.level[v])
      claims[rm_rank_of(f, st.seats, v) - 1]++;
    else
      open_un++;
  }
  return rm_digest_str(st.r, st.c, walls_n, st.seats, claims, open_un,
                       f.max_level);
}

inline void rm_render(const rm_state_t &st, std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const char pulse[4] = {'|', '/', '-', '\\'};
  std::string title =
      std::string("RUMORMILL -- the court rumor flood ") + pulse[st.tick % 4];
  rm_pad(out, std::string(80, ' ').replace((80 - title.size()) / 2,
                                           title.size(), title));
  rm_pad(out, " keys: hjkl=ear  t=pillar  g=gossip ( rank )  r=reset  q=quit");
  rm_pad(out, " rank 1 floods first -- later ranks win only walled-off halls");
  const rm_flood_t f = rm_flood(st.walls, st.seats);
  for (uintlen_t r{}; r < rm_rows_n; ++r) {
    std::string line = " ";
    line += char('0' + r);
    line += "  ";
    for (uintlen_t c{}; c < rm_cols_n; ++c) {
      const uintlen_t id = r * rm_cols_n + c;
      const char a = st.walls[id]  ? '#'
                     : f.level[id] ? char('0' + rm_rank_of(f, st.seats, id))
                                   : '.';
      const char b = st.walls[id] ? '#'
                     : f.level[id]
                         ? (f.level[id] < 36 ? rm_b36[f.level[id]] : '+')
                         : ' ';
      line += a;
      line += b;
      line += (st.r == r && st.c == c) ? '^' : ' ';
    }
    rm_pad(out, line);
  }
  rm_pad(out, " cell = rank + level ( base36 ) : ## pillar , . open unclaimed "
              ", ^ the ear");
  rm_pad(out, " visited " + std::to_string(unsigned(f.visited)) +
                  "  max level " + std::to_string(unsigned(f.max_level)) +
                  "  kernel calculate_breadth_first_levels_and_parent");
  rm_pad(out, std::string(" note: ") + st.msg);
  rm_pad(out, rm_kernel_digest(st));
  while (out.size() < rm_frame_bytes)
    rm_pad(out, "");
  out.resize(rm_frame_bytes);
}

inline bool rm_audit(const std::string &frames, uintlen_t expect,
                     const char *&why) noexcept {
  why = "";
  if (frames.size() % rm_frame_bytes != 0 ||
      frames.size() / rm_frame_bytes != expect) {
    why = "the frame stream is not the expected count of whole frames";
    return false;
  }
  for (uintlen_t fr{}; fr < expect; ++fr) {
    const std::string one = frames.substr(fr * rm_frame_bytes, rm_frame_bytes);
    bool ok = one.compare(0, 7, "\x1b[2J\x1b[H") == 0;
    for (uintlen_t i{7}; ok && i < one.size(); ++i)
      ok = ok && unsigned(one[i] & 0xffu) != 0x1bu &&
           (unsigned(one[i] & 0xffu) >= 0x20u || one[i] == '\n');
    for (uintlen_t row{}; ok && row < 24; ++row)
      ok = ok && one[7 + row * 81 + 80] == '\n';
    if (!ok) {
      why = "a frame fails the 24x80 CSI-clean audit";
      return false;
    }
  }
  return true;
}

inline std::string rm_last_digest(const std::string &frames) noexcept {
  if (frames.size() < rm_frame_bytes)
    return "";
  const std::string last =
      frames.substr(frames.size() - rm_frame_bytes, rm_frame_bytes);
  const uintlen_t hit = uintlen_t(last.find("[D] "));
  if (hit == uintlen_t(std::string::npos))
    return "";
  std::string out = last.substr(hit, last.find('\n', hit) - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}

inline uint64_t rm_next(uint64_t &state) noexcept {
  state = state * 6364136223846793005ULL + 1442695040888963407ULL;
  uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  return z ^ (z >> 31);
}
} // namespace hearsay_detail

inline tui_app_t make_hearsay_app() noexcept {
  hearsay_detail::rm_state_t st{};
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      hearsay_detail::rm_apply_key(st, key);
    ++st.tick;
    hearsay_detail::rm_render(st, io);
    if (st.quit) {
      const std::string bye = "RUMORMILL closed -- the hall falls silent";
      io.replace(
          uintlen_t(7), 80,
          std::string(80, ' ').replace((80 - bye.size()) / 2, bye.size(), bye));
      return false;
    }
    return true;
  };
  return app;
}

namespace hearsay_detail {

inline int rm_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  if (!ok)
    ++failed;
  std::printf("hearsay: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  return ok ? 0 : 1;
}

inline int run_hearsay_facts() noexcept {
  using namespace hearsay_detail;
  int total = 0;
  int failed = 0;
  const uintlen_t mid = 4 * rm_cols_n + 8;
  const std::vector<char> empty_walls(rm_nodes, 0);
  { // the open hall : the levels + the parent law
    const rm_flood_t f = rm_flood(empty_walls, {mid});
    rm_fact(f.visited == rm_nodes && f.max_level == 13 && f.level[mid] == 1 &&
                f.level[mid - 1] == 2 && f.parent[mid] == uintlen_t(-1) &&
                f.parent[mid - 1] == mid,
            "one gossip at r4c8 floods all 144 : max level 13 , seat level 1 "
            "parent -1 , first hop home",
            total, failed);
  }
  { // THE DRAIN LAW : rank 1 's flood drains fully before rank 2 seeds
    rm_state_t st;
    st.seats = {1, 0};
    const rm_flood_t f = rm_flood(st.walls, st.seats);
    rm_fact(rm_kernel_digest(st) ==
                    "[D] c4,8 w0 g2 s0,1;0,0 a144 b0 c0 d0 u0 L23" &&
                f.level[0] == 2,
            "the drain law : rank 1 at r0c1 claims all 144 cells , rank 2 "
            "nothing ( its own seat reads level 2 )",
            total, failed);
  }
  { // the walled chamber + the sealed corner
    rm_state_t st;
    st.walls[3 * rm_cols_n + 8] = st.walls[5 * rm_cols_n + 8] = char(1);
    st.walls[4 * rm_cols_n + 7] = st.walls[4 * rm_cols_n + 9] = char(1);
    st.seats = {mid, 0};
    rm_fact(rm_kernel_digest(st) ==
                "[D] c4,8 w4 g2 s4,8;0,0 a1 b139 c0 d0 u0 L24",
            "the chamber : four pillars pen rank 1 into its seat and rank 2 "
            "takes the other 139 cells ( max level 24 )",
            total, failed);
    rm_state_t st2;
    st2.walls[1] = st2.walls[rm_cols_n] = char(1);
    st2.seats = {mid};
    rm_fact(rm_kernel_digest(st2) == "[D] c4,8 w2 g1 s4,8 a141 b0 c0 d0 u1 L13",
            "the sealed corner : r0c0 stays level 0 -- open but unclaimed",
            total, failed);
  }
  { // scripted plays : the pinned digests
    std::string frames;
    tui_app_t app = make_hearsay_app();
    tui_host_t::run_scripted(app, "g", 0, frames);
    rm_fact(rm_last_digest(frames) ==
                "[D] c4,8 w0 g1 s4,8 a144 b0 c0 d0 u0 L13",
            "script g : one gossip at r4c8 owns the hall", total, failed);
    tui_app_t app2 = make_hearsay_app();
    tui_host_t::run_scripted(app2, "glg", 0, frames);
    rm_fact(rm_last_digest(frames) ==
                "[D] c4,9 w0 g2 s4,8;4,9 a144 b0 c0 d0 u0 L13",
            "script glg : rank 2 plants beside rank 1 and drains nothing",
            total, failed);
  }
  { // THE FRAME AUDIT on a ten-key play
    tui_app_t app = make_hearsay_app();
    std::string frames;
    tui_host_t::run_scripted(app, "gllttjjhhg", 2, frames);
    rm_fact(rm_last_digest(frames) ==
                "[D] c6,8 w0 g2 s4,8;6,8 a144 b0 c0 d0 u0 L13",
            "the 10-key play : a pillar raised + dropped , two gossips , rank "
            "1 keeps the hall",
            total, failed);
    const char *why = "";
    rm_fact(rm_audit(frames, 12, why),
            "THE FRAME AUDIT : the 12-frame stream ( 10 keys + 2 settles ) "
            "audits clean",
            total, failed);
  }
  { // determinism + different scripts differ
    tui_app_t a1 = make_hearsay_app(), a2 = make_hearsay_app();
    std::string f1, f2;
    tui_host_t::run_scripted(a1, "lgltg.", 3, f1);
    tui_host_t::run_scripted(a2, "lgltg.", 3, f2);
    rm_fact(f1 == f2, "the same script twice renders byte-identical frames",
            total, failed);
    tui_app_t b1 = make_hearsay_app(), b2 = make_hearsay_app(),
              b3 = make_hearsay_app();
    std::string g1, g2, g3;
    tui_host_t::run_scripted(b1, "h", 1, g1);
    tui_host_t::run_scripted(b2, "l", 1, g2);
    tui_host_t::run_scripted(b3, "t", 1, g3);
    rm_fact(g1 != g2 && g2 != g3 && g1 != g3,
            "scripts h / l / t render three different frame streams", total,
            failed);
    tui_app_t c1 = make_hearsay_app(), c2 = make_hearsay_app();
    std::string h1, h2;
    tui_host_t::run_scripted(c1, "llllllll", 0, h1);
    tui_host_t::run_scripted(c2, "llllllllllllllll", 0, h2);
    rm_fact(h1 != h2, "8 presses vs 16 presses render different streams", total,
            failed);
  }
  { // the reset
    tui_app_t app = make_hearsay_app();
    std::string frames;
    tui_host_t::run_scripted(app, "lltg", 0, frames);
    tui_host_t::run_scripted(app, "r", 0, frames);
    rm_fact(rm_last_digest(frames) == "[D] c4,8 w0 g0 s a0 b0 c0 d0 u144 L0",
            "'r' restores the empty opening hall ( every open cell unclaimed )",
            total, failed);
  }
  { // THE Q FACT : a previously-quit app answers 0 steps
    tui_app_t app = make_hearsay_app();
    std::string frames, frames2;
    const uintlen_t steps = tui_host_t::run_scripted(app, "q", 0, frames);
    const uintlen_t steps2 = tui_host_t::run_scripted(app, "llgg", 1, frames2);
    rm_fact(steps == 0 && steps2 == 0 && frames.empty() && frames2.empty(),
            "'q' quits at once ( 0 steps ) and the quit app answers 0 steps to "
            "a fresh script",
            total, failed);
  }
  std::printf("hearsay facts: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}

// THE INDEPENDENT MODEL : the author 's own queue flood over the same state
// ( no lib types , no lib calls ) , the drain-order semantics re-derived .
inline std::string rm_model_digest(const rm_state_t &st) noexcept {
  std::vector<uintlen_t> lv(rm_nodes, 0), own(rm_nodes, 0), queue;
  for (uintlen_t g{}; g < st.seats.size(); ++g) {
    if (lv[st.seats[g]])
      continue;
    lv[st.seats[g]] = 1;
    own[st.seats[g]] = g + 1;
    queue.assign(1, st.seats[g]);
    for (uintlen_t head{}; head < queue.size(); ++head) {
      const uintlen_t u = queue[head];
      const uintlen_t rr = u / rm_cols_n, cc = u % rm_cols_n;
      const uintlen_t nb[4] = {rr ? u - rm_cols_n : rm_nodes,
                               rr + 1 < rm_rows_n ? u + rm_cols_n : rm_nodes,
                               cc ? u - 1 : rm_nodes,
                               cc + 1 < rm_cols_n ? u + 1 : rm_nodes};
      for (uintlen_t k{}; k < 4; ++k) {
        const uintlen_t v = nb[k];
        if (v == rm_nodes || st.walls[v] || lv[v])
          continue;
        lv[v] = lv[u] + 1;
        own[v] = g + 1;
        queue.push_back(v);
      }
    }
  }
  std::array<uintlen_t, rm_max_gossips> claims{};
  uintlen_t open_un{}, walls_n{}, maxlv{};
  for (uintlen_t v{}; v < rm_nodes; ++v) {
    if (st.walls[v]) {
      walls_n++;
      continue;
    }
    if (!lv[v]) {
      open_un++;
      continue;
    }
    claims[own[v] - 1]++;
    if (lv[v] > maxlv)
      maxlv = lv[v];
  }
  return rm_digest_str(st.r, st.c, walls_n, st.seats, claims, open_un, maxlv);
}

inline int run_hearsay_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  using namespace hearsay_detail;
  uint64_t state = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks{}, fails{};
  const uintlen_t rounds = iters ? uintlen_t(iters) : 300;
  for (uintlen_t round{}; round < rounds; ++round) { // arm A : kernel vs model
    rm_state_t st;
    for (uintlen_t v{}; v < rm_nodes; ++v)
      st.walls[v] = char(rm_next(state) % 100 < 30 ? 1 : 0);
    for (uintlen_t guard{};
         st.seats.size() < 1 + rm_next(state) % 3 && guard < 64; ++guard) {
      const uintlen_t s = uintlen_t(rm_next(state) % rm_nodes);
      bool dup{};
      for (uintlen_t g{}; g < st.seats.size(); ++g)
        dup = dup || st.seats[g] == s;
      if (!st.walls[s] && !dup)
        st.seats.push_back(s);
    }
    if (st.seats.empty())
      continue;
    ++checks;
    if (rm_kernel_digest(st) != rm_model_digest(st))
      ++fails;
  }
  const std::string bag = "hjklgtr."; // arm B : the app vs the model
  for (uintlen_t round{}; round < 200; ++round) {
    std::string script;
    const uintlen_t len = 6 + uintlen_t(rm_next(state) % 20);
    for (uintlen_t i{}; i < len; ++i)
      script += bag[uintlen_t(rm_next(state) % bag.size())];
    tui_app_t app = make_hearsay_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 3, frames);
    rm_state_t st;
    for (char k : script)
      rm_apply_key(st, k);
    ++checks;
    if (rm_last_digest(frames) != rm_model_digest(st))
      ++fails;
    const char *why = "";
    ++checks;
    if (!rm_audit(frames, uintlen_t(script.size() + 3), why))
      ++fails;
  }
  std::printf("hearsay self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(fails);
}

} // namespace hearsay_detail

inline int run_hearsay() noexcept {
  return hearsay_detail::run_hearsay_facts() |
         hearsay_detail::run_hearsay_selffuzz(300, 0x72756d6f7231ULL);
}
} // namespace mjz::graph_ns::test_ns

// THE NORMALIZED MAIN : the cmake wrapper ( the generated tus/<slug>.cpp )
// calls this face .
namespace mjz::graph_ns::test_ns {
inline int
run_test_graph_users_tui_idea_comp_agent_h_usage_hearsay(int argc,
                                                         char **argv) {
  (void)argc;
  (void)argv;
  return hearsay_detail::run_hearsay_facts();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_h_hearsay_FILE_
