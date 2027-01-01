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
// usage_theseus.hpp -- AGENT F / project 4 of agent_f THE FEAST AND THE
// LABYRINTH : THESEUS , the labyrinth gradient . a 6x4 cavern of 24
// rooms with pre-sealed tunnels ; theseus ( <> ) flees toward the gate
// E5 while the beast ( {} ) walks the fresh lib BFS tree
// ( calculate_breadth_first_levels_and_parent ) toward him EVERY OTHER
// beat -- the kernel re-runs over the live maze each step , the parent
// field IS the beast 's path . theseus may spend a beat sealing the
// tunnel he stands in ( HJKL ) to bend the gradient ; step on the gate
// to win .
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_f_theseus_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_f_theseus_FILE_
#include "../../../../search_breadth_first.hpp"
#include "../../../tui_host.hpp"
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace mjz::graph_ns::test_ns {
namespace theseus_detail {
using namespace mjz;
using namespace mjz::graph_ns;

inline constexpr uintlen_t th_rooms = 24;
inline constexpr uintlen_t th_gate = 5;
inline constexpr uintlen_t th_frame_bytes = uintlen_t(7 + 24 * 81);
inline constexpr uintlen_t th_seals0[8][2] = {
    {2, 3}, {7, 8}, {16, 17}, {20, 21}, {3, 9}, {10, 16}, {12, 18}, {17, 23}};

// the opening maze : the full grid minus the pre-sealed tunnels
inline void th_maze_init(bool (&adj)[th_rooms][th_rooms]) noexcept {
  for (uintlen_t u{}; u < th_rooms; ++u)
    for (uintlen_t v{}; v < th_rooms; ++v)
      adj[u][v] = u / 6 == v / 6 && (u + 1 == v || v + 1 == u);
  for (uintlen_t u{}; u + 6 < th_rooms; ++u)
    adj[u][u + 6] = adj[u + 6][u] = true;
  for (const auto &s : th_seals0)
    adj[s[0]][s[1]] = adj[s[1]][s[0]] = false;
}

struct th_bfs_t {
  uintlen_t level[th_rooms]{}, parent[th_rooms]{}, max_level{}, visited{};
};

// THE LIVE KERNEL : the fresh BFS field over the live maze from src
inline th_bfs_t th_kernel(const bool (&adj)[th_rooms][th_rooms],
                          uintlen_t src) noexcept {
  std::vector<std::vector<uintlen_t>> rows(th_rooms);
  for (uintlen_t u{}; u < th_rooms; ++u)
    for (uintlen_t v = u + 1; v < th_rooms; ++v)
      if (adj[u][v]) {
        rows[size_t(u)].push_back(v);
        rows[size_t(v)].push_back(u);
      }
  std::vector<uintlen_t> lv(th_rooms, 0), ord(th_rooms), par(th_rooms);
  const std::vector<uintlen_t> visit{src};
  auto ecb = [](uintlen_t, uintlen_t, uintlen_t) noexcept {};
  auto tcb = [](edge_id_t<version_t{}>) noexcept {};
  const auto [mx, vis] = calculate_breadth_first_levels_and_parent<version_t{}>(
      lv, ord, par, make_basic_forest<version_t{}>(rows), visit, ecb, tcb, tcb);
  th_bfs_t r{};
  for (uintlen_t i{}; i < th_rooms; ++i) {
    r.level[i] = lv[size_t(i)];
    r.parent[i] = par[size_t(i)];
  }
  r.max_level = mx;
  r.visited = vis;
  return r;
}
// the model 's own FIFO BFS ( no lib types ) , same tie-breaking
inline void th_own_bfs(const bool (&adj)[th_rooms][th_rooms], uintlen_t src,
                       uintlen_t (&lv)[th_rooms],
                       uintlen_t (&par)[th_rooms]) noexcept {
  for (uintlen_t i{}; i < th_rooms; ++i)
    lv[i] = 0;
  uintlen_t que[th_rooms]{}, head{}, tail{};
  lv[src] = 1;
  par[src] = uintlen_t(-1);
  que[tail++] = src;
  while (head != tail) {
    const uintlen_t u = que[head++];
    for (uintlen_t v{}; v < th_rooms; ++v)
      if (adj[u][v] && !lv[v]) {
        lv[v] = lv[u] + 1;
        par[v] = u;
        que[tail++] = v;
      }
  }
}

struct th_state_t {
  bool adj[th_rooms][th_rooms]{};
  uintlen_t t{}, m{}; // theseus , the beast
  uintlen_t tick{}, seals{};
  bool pane{false}, quit{false};
  std::string msg{"flee to the gate E5 -- the beast hunts every other beat"};
};

inline void th_load(th_state_t &st) noexcept {
  th_maze_init(st.adj);
  st.t = 18;
  st.m = 8;
  st.tick = st.seals = 0;
  st.pane = st.quit = false;
  st.msg = "flee to the gate E5 -- the beast hunts every other beat";
}
inline char th_outcome(const th_state_t &st) noexcept {
  return st.t == th_gate ? 'W' : st.t == st.m ? 'L' : 'p';
}
// the neighbor of room u in direction dir ( 0 w , 1 e , 2 n , 3 s )
inline uintlen_t th_neighbor(uintlen_t u, uintlen_t dir) noexcept {
  if (dir == 0 && u % 6)
    return u - 1;
  if (dir == 1 && u % 6 != 5)
    return u + 1;
  if (dir == 2 && u >= 6)
    return u - 6;
  if (dir == 3 && u + 6 < th_rooms)
    return u + 6;
  return th_rooms;
}
// the lowercase h l k j flee west east north south ; the uppercase
// twins spend the beat SEALING that tunnel instead
inline void th_apply_key(th_state_t &st, char key) noexcept {
  const bool seal = key >= 'A' && key <= 'Z';
  const char k = seal ? char(key - 'A' + 'a') : key;
  uintlen_t dir = th_rooms;
  if (k == 'h')
    dir = 0;
  else if (k == 'l')
    dir = 1;
  else if (k == 'k')
    dir = 2;
  else if (k == 'j')
    dir = 3;
  else if (key == 'g') {
    st.pane = !st.pane;
    st.msg = st.pane ? "the dread field is up ( the fresh BFS levels )"
                     : "the dread field is down";
    return;
  } else if (key == 'r') {
    th_load(st);
    return;
  } else if (key == 'q') {
    st.quit = true;
    return;
  } else {
    st.msg = (key == '.' || key == ' ')
                 ? "theseus holds his breath in the dark"
                 : std::string("the key '") + key +
                       "' is not in the labyrinth -- try hjkl HJKL g . r q";
    return;
  }
  const uintlen_t n = th_neighbor(st.t, dir);
  if (n == th_rooms) {
    st.msg = "the outer wall of the labyrinth stands";
    return;
  }
  if (seal) {
    if (!st.adj[st.t][n]) {
      st.msg = "that tunnel is already sealed stone";
      return;
    }
    st.adj[st.t][n] = st.adj[n][st.t] = false;
    ++st.seals;
    st.msg = "theseus seals a tunnel behind him";
    return;
  }
  if (th_outcome(st) != 'p') {
    st.msg = "the thread is spent -- 'r' resets the labyrinth";
    return;
  }
  if (!st.adj[st.t][n]) {
    st.msg = "the tunnel is sealed stone";
    return;
  }
  if (n == st.m) {
    st.msg = "the beast stands in that room";
    return;
  }
  st.t = n;
  st.msg = "theseus slips through the dark";
}
// one beat : on odd beats the beast walks its own fresh BFS tree one
// step toward theseus
inline void th_beat(th_state_t &st) noexcept {
  ++st.tick;
  if (th_outcome(st) != 'p' || st.tick % 2 == 0)
    return;
  const th_bfs_t b = th_kernel(st.adj, st.m);
  if (b.level[st.t] == 0) {
    st.msg = "the beast paces -- theseus is sealed off from it";
    return;
  }
  uintlen_t c = st.t;
  while (b.parent[c] != st.m)
    c = b.parent[c];
  st.m = c;
  if (st.m == st.t)
    st.msg = "THE BEAST FEASTS -- 'r' resets the labyrinth";
}
inline void th_pad(std::string &out, const std::string &text) noexcept {
  std::string line = text;
  for (char &ch : line)
    if (ch < 32 || ch > 126)
      ch = '.';
  if (line.size() > 80)
    line.resize(80);
  line.append(80 - line.size(), ' ');
  out += line;
  out += '\n';
}
inline std::string th_cell(const th_state_t &st, uintlen_t u) noexcept {
  std::string id = u == th_gate ? "E5" : std::to_string(unsigned(u));
  if (u != th_gate && id.size() < 2)
    id = "0" + id;
  if (u == st.t && u == st.m)
    return "{XX}";
  if (u == st.t)
    return "<" + id + ">";
  if (u == st.m)
    return "{" + id + "}";
  return "[" + id + "]";
}
inline std::string th_digest_of(uintlen_t t, uintlen_t m, uintlen_t d,
                                uintlen_t x, uintlen_t tk, char o) noexcept {
  std::string s = "[D] T";
  s += std::to_string(unsigned(t));
  s += " M";
  s += std::to_string(unsigned(m));
  s += " d";
  s += std::to_string(unsigned(d));
  s += " x";
  s += std::to_string(unsigned(x));
  s += " t";
  s += std::to_string(unsigned(tk));
  s += " o";
  s += o;
  return s;
}
inline std::string th_digest(const th_state_t &st) noexcept {
  const th_bfs_t b = th_kernel(st.adj, st.m);
  return th_digest_of(st.t, st.m, b.level[st.t] ? b.level[st.t] - 1 : 9,
                      st.seals, st.tick, th_outcome(st));
}
inline void th_render(const th_state_t &st, std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const th_bfs_t b = th_kernel(st.adj, st.m);
  const char pulse[4] = {'|', '/', '-', '\\'};
  std::string L[24]{}, t = "THESEUS -- the labyrinth gradient ";
  t += pulse[st.tick % 4];
  L[0] = std::string(80, ' ').replace((80 - t.size()) / 2, t.size(), t);
  L[2] = " keys: hjkl=flee  HJKL=seal the tunnel you stand in  g=field"
         "  .=hold  r=reset q=quit";
  for (uintlen_t row{}; row < 4; ++row) {
    std::string line = "   ";
    for (uintlen_t col{}; col < 6; ++col) {
      const uintlen_t u = row * 6 + col;
      line += th_cell(st, u);
      if (col < 5)
        line += st.adj[u][u + 1] ? '-' : 'x';
    }
    L[4 + row * 2] = line;
    if (row < 3) {
      std::string south(80, ' ');
      for (uintlen_t col{}; col < 6; ++col)
        south[4 + col * 5] =
            st.adj[row * 6 + col][row * 6 + col + 6] ? '|' : 'x';
      L[5 + row * 2] = south;
    }
  }
  if (b.level[st.t] == 0) {
    L[12] = " the beast's path: the scent is lost ( theseus is sealed off )";
  } else {
    L[12] = " the beast's path: T=" + std::to_string(unsigned(st.t));
    uintlen_t c = st.t, hops{};
    while (c != st.m && hops < 7) {
      c = b.parent[c];
      ++hops;
      L[12] += " " + std::to_string(unsigned(c));
    }
    L[12] += " ( " + std::to_string(unsigned(b.level[st.t] - 1)) + " hops )";
  }
  L[14] = " beat " + std::to_string(unsigned(st.tick)) + " ( " +
          (st.tick % 2 ? "hunt" : "rest") + " ) | scent " +
          std::to_string(unsigned(b.level[st.t] ? b.level[st.t] - 1 : 9)) +
          " | seals " + std::to_string(unsigned(st.seals)) +
          " | the gate is E5";
  if (st.pane) {
    L[16] = " field:";
    for (uintlen_t u{}; u < th_rooms; ++u)
      L[16] += " " + std::to_string(unsigned(b.level[u]));
    L[17] = " the kernel: calculate_breadth_first_levels_and_parent";
    L[18] = " each number = the beast 's hops to that room ( the BFS )";
  } else {
    L[16] = " the gradient: every room's BFS parent points one step closer";
    L[17] = " to the beast -- the beast walks its own tree every other";
    L[18] = " beat ; seal tunnels to bend the field .";
  }
  L[21] = th_outcome(st) == 'W'
              ? " THESEUS ESCAPES THE LABYRINTH -- the thread runs out at"
                " the gate"
          : th_outcome(st) == 'L'
              ? " THE BEAST FEASTS -- 'r' resets the labyrinth"
              : " note: " + st.msg;
  L[23] = th_digest(st);
  for (uintlen_t i{}; i < 24; ++i)
    th_pad(out, L[i]);
  out.resize(th_frame_bytes);
}
inline bool th_audit_frames(const std::string &fr, uintlen_t want,
                            const char *&why) noexcept {
  why = "";
  if (fr.size() % th_frame_bytes != 0 || fr.size() / th_frame_bytes != want) {
    why = "frame count";
    return false;
  }
  for (uintlen_t f = 0, n = uintlen_t(fr.size() / th_frame_bytes); f < n; ++f) {
    const std::string o = fr.substr(size_t(f) * th_frame_bytes, th_frame_bytes);
    if (o.compare(0, 7, "\x1b[2J\x1b[H")) {
      why = "clear-screen lead";
      return false;
    }
    for (size_t p = 7; p < o.size(); ++p) {
      const unsigned b = unsigned(static_cast<unsigned char>(o[p]));
      if (b == 0x1bu || (b < 0x20u && o[p] != '\n')) {
        why = "stray byte";
        return false;
      }
    }
    for (uintlen_t r = 0; r < 24; ++r)
      if (o[size_t(7 + r * 81 + 80)] != '\n') {
        why = "width";
        return false;
      }
  }
  return true;
}
inline std::string th_last_digest(const std::string &frames) noexcept {
  if (frames.size() < th_frame_bytes)
    return "";
  const std::string last =
      frames.substr(frames.size() - th_frame_bytes, th_frame_bytes);
  const size_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  const size_t end = last.find('\n', hit);
  std::string out = last.substr(hit, end - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}
inline uint64_t th_next(uint64_t &state) noexcept {
  state = state * 6364136223846793005ULL + 1442695040888963407ULL;
  uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  return z ^ (z >> 31);
}

} // namespace theseus_detail

// the app face : every key ( and every empty settle chunk ) spends one
// beat of the hunt .
inline tui_app_t make_theseus_app() noexcept {
  theseus_detail::th_state_t st{};
  theseus_detail::th_load(st);
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    if (io.empty())
      theseus_detail::th_beat(st);
    for (char key : io) {
      theseus_detail::th_apply_key(st, key);
      theseus_detail::th_beat(st);
    }
    theseus_detail::th_render(st, io);
    if (st.quit) {
      const std::string bye = "THESEUS closed -- the thread runs out";
      io.replace(
          uintlen_t(7), 80,
          std::string(80, ' ').replace((80 - bye.size()) / 2, bye.size(), bye));
      return false;
    }
    return true;
  };
  return app;
}

namespace theseus_detail {

inline int th_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  std::printf("theseus: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  if (!ok)
    ++failed;
  return ok ? 0 : 1;
}
inline std::string th_run(const char *script, uintlen_t settle) noexcept {
  tui_app_t app = make_theseus_app();
  std::string frames;
  tui_host_t::run_scripted(app, std::string(script), settle, frames);
  return frames;
}
inline std::string th_play(const char *script, uintlen_t settle) noexcept {
  return th_last_digest(th_run(script, settle));
}
inline int run_theseus_facts() noexcept {
  using namespace theseus_detail;
  int total = 0;
  int failed = 0;
  const char *why = "";
  {
    th_state_t st;
    th_load(st);
    const th_bfs_t b = th_kernel(st.adj, 8);
    th_fact(b.level[8] == 1 && b.level[2] == 2 && b.level[14] == 2 &&
                b.level[19] == 4 && b.level[18] == 5 && b.level[5] == 5 &&
                b.parent[18] == 19 && b.max_level == 6 && b.visited == 24,
            "the opening field : the beast at 8 one hop from 2 9 14 , theseus "
            "at 18 four hops out , the gate four hops out",
            total, failed);
  }
  {
    bool a[th_rooms][th_rooms]{};
    a[0][1] = a[1][0] = a[1][2] = a[2][1] = a[2][3] = a[3][2] = true;
    const th_bfs_t b = th_kernel(a, 0);
    th_fact(b.level[0] == 1 && b.level[1] == 2 && b.level[3] == 4 &&
                b.level[4] == 0 && b.parent[3] == 2 && b.visited == 4 &&
                b.max_level == 4,
            "the kernel on a hand path : levels 1 2 3 4 , the isolated room "
            "stays 0",
            total, failed);
  }
  th_fact(th_play("", 1) == "[D] T18 M14 d3 x0 t1 op",
          "one idle beat opens the hunt : the beast walks 8 -> 14", total,
          failed);
  th_fact(th_play("l", 0) == "[D] T19 M14 d2 x0 t1 op",
          "theseus east to 19 ; the beast cuts to 14 , the scent 2", total,
          failed);
  th_fact(th_play("lk", 0) == "[D] T13 M14 d1 x0 t2 op",
          "the second beat is a rest -- the beast paws the ground", total,
          failed);
  th_fact(th_play("L", 0) == "[D] T18 M8 d9 x1 t1 op",
          "'L' seals the 18-19 tunnel : theseus walls himself in , the scent "
          "is lost",
          total, failed);
  th_fact(th_play("llhhl", 0) == "[D] T19 M19 d0 x0 t5 oL",
          "the foolish dance : the beast corners theseus at 19 ( L )", total,
          failed);
  th_fact(th_play("lkkhklljlllk", 0) == "[D] T5 M8 d4 x0 t12 oW",
          "the 12-key escape : the west wing loop to the gate ( W )", total,
          failed);
  th_fact(th_run("lkkhklljlllk", 0).find("THESEUS ESCAPES THE LABYRINTH") !=
              std::string::npos,
          "the win frames carry the THESEUS ESCAPES THE LABYRINTH banner",
          total, failed);
  th_fact(th_run("llhhl", 0).find("THE BEAST FEASTS") != std::string::npos,
          "the loss frames carry the THE BEAST FEASTS banner", total, failed);
  th_fact(th_play("lr", 0) == "[D] T18 M14 d3 x0 t1 op",
          "'r' restores the opening labyrinth ( the hunt re-opens )", total,
          failed);
  th_fact(th_run("lLKg", 4) == th_run("lLKg", 4) &&
              th_audit_frames(th_run("lLKg", 4), 8, why),
          "the same script twice is byte-identical + the 8 frames audit clean",
          total, failed);
  th_fact(th_audit_frames(th_run("llhkhklljL", 4), 14, why),
          "THE FRAME AUDIT : the 14-frame stream ( 10 keys + 4 settles ) is "
          "whole 24x80",
          total, failed);
  {
    tui_host_t host;
    tui_app_t app = make_theseus_app();
    std::string cap;
    host.run_piped(app, "lq", 30, cap);
    th_fact(cap.size() >= th_frame_bytes &&
                cap.substr(cap.size() - th_frame_bytes)
                        .compare(0, 7, "\x1b[2J\x1b[H") == 0 &&
                cap.find("THESEUS closed") != std::string::npos,
            "the piped capture ends in the whole THESEUS goodbye frame", total,
            failed);
    tui_app_t a2 = make_theseus_app();
    std::string f2;
    th_fact(
        tui_host_t::run_scripted(a2, "lq", 0, f2) == 1,
        "'q' quits on the second key of lq ( the goodbye frame is the last )",
        total, failed);
  }
  std::printf("theseus facts: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}
// the independent model : the shared rules + its own FIFO BFS beat
struct th_model_t {
  th_state_t s{};
  th_model_t() noexcept { th_load(s); }
  void step(char k) noexcept {
    if (k)
      th_apply_key(s, k); // the rules only -- never the kernel
    ++s.tick;
    if (th_outcome(s) != 'p' || s.tick % 2 == 0)
      return;
    uintlen_t lv[th_rooms]{}, par[th_rooms]{};
    th_own_bfs(s.adj, s.m, lv, par);
    if (!lv[s.t])
      return;
    uintlen_t c = s.t;
    while (par[c] != s.m)
      c = par[c];
    s.m = c;
  }
  std::string digest() const noexcept {
    uintlen_t lv[th_rooms]{}, par[th_rooms]{};
    th_own_bfs(s.adj, s.m, lv, par);
    return th_digest_of(s.t, s.m, lv[s.t] ? lv[s.t] - 1 : 9, s.seals, s.tick,
                        th_outcome(s));
  }
};

// >= 500 deterministic seeded checks : random key scripts through the
// real app vs the independent BFS model + the frame audit .
inline int run_theseus_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  using namespace theseus_detail;
  uint64_t state = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks = 0, fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 1000;
  const std::string bag = "hjklHJKLg.r";
  for (uintlen_t round{}; round < rounds / 2; ++round) {
    th_model_t model;
    std::string script;
    for (uintlen_t i = 6 + uintlen_t(th_next(state) % 25); i--;)
      script += bag[size_t(th_next(state) % bag.size())];
    std::string frames;
    tui_app_t app = make_theseus_app();
    tui_host_t::run_scripted(app, script, 3, frames);
    for (char k : script)
      model.step(k);
    for (uintlen_t i{}; i < 3; ++i)
      model.step(0);
    const char *why = "";
    ++checks;
    if (th_last_digest(frames) != model.digest() ||
        !th_audit_frames(frames, uintlen_t(script.size() + 3), why))
      ++fails;
  }
  std::printf("theseus self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(fails);
}

} // namespace theseus_detail

inline int run_theseus() noexcept {
  return theseus_detail::run_theseus_facts() |
         theseus_detail::run_theseus_selffuzz(1200, 0x746865736575ULL);
}

} // namespace mjz::graph_ns::test_ns

// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : the cmake wrapper
// ( the generated tus/<slug>.cpp ) calls this face over this program 's
// own run entry ( the historical spelling stays ) .
namespace mjz::graph_ns::test_ns {
inline int
run_test_graph_users_tui_idea_comp_agent_f_usage_theseus(int argc,
                                                         char **argv) {
  (void)argc;
  (void)argv;
  return theseus_detail::run_theseus_facts();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_f_theseus_FILE_
