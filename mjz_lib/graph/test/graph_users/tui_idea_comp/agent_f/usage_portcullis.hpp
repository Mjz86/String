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
// usage_portcullis.hpp -- AGENT F / project 2 of agent_f THE FEAST AND
// THE LABYRINTH : PORTCULLIS , the castle warden puzzle . twelve rooms
// on a 4x3 plan , one-way passages , the sally gate 0 , the keep 11 .
// the mason ( hjkl ) digs and seals directed passages ( W/A/S/D from
// the focus room ) and EVERY step the fresh lib dominator tree
// ( calculate_dominators_from_entry ) re-runs over the live CSR -- the
// keep 's warden chain ( its strict dominators ) is the lock 's depth .
// cut the bypasses until five wardens stand while all rooms stay
// reachable .
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_f_portcullis_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_f_portcullis_FILE_
#include "../../../../dom_dominators.hpp"
#include "../../../tui_host.hpp"
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace mjz::graph_ns::test_ns {
namespace portcullis_detail {
using namespace mjz;
using namespace mjz::graph_ns;

inline constexpr uintlen_t pc_rooms = 12;
inline constexpr uintlen_t pc_keep = 11;
inline constexpr uintlen_t pc_frame_bytes = uintlen_t(7 + 24 * 81);
inline constexpr uintlen_t pc_arcs0[17][2] = {
    {0, 1}, {1, 2}, {2, 3}, {0, 4},  {1, 5},  {2, 6}, {3, 7},  {4, 5},  {5, 6},
    {6, 7}, {4, 8}, {5, 9}, {6, 10}, {7, 11}, {8, 9}, {9, 10}, {10, 11}};

inline void pc_arcs_init(bool (&arc)[pc_rooms][pc_rooms]) noexcept {
  for (uintlen_t u{}; u < pc_rooms; ++u)
    for (uintlen_t v{}; v < pc_rooms; ++v)
      arc[u][v] = false;
  for (const auto &a : pc_arcs0)
    arc[a[0]][a[1]] = true;
}
// THE LIVE KERNEL : the fresh lengauer-tarjan idoms from the entry
inline std::vector<uintlen_t>
pc_idoms_of(const std::vector<std::vector<uintlen_t>> &succ,
            uintlen_t entry) noexcept {
  const uintlen_t n = uintlen_t(succ.size());
  std::vector<std::vector<uintlen_t>> pred(n);
  for (uintlen_t u{}; u < n; ++u)
    for (uintlen_t v : succ[size_t(u)])
      pred[size_t(v)].push_back(u);
  return calculate_dominators_from_entry<version_t{}>(
      entry, make_basic_forest<version_t{}>(succ),
      make_basic_forest<version_t{}>(pred));
}

struct pc_state_t {
  uintlen_t focus{};
  bool arc[pc_rooms][pc_rooms]{};
  uintlen_t tick{};
  bool pane{false}, quit{false};
  std::string msg{"cut the bypasses -- five wardens , twelve rooms"};
};

inline void pc_load(pc_state_t &st) noexcept {
  st.focus = 0;
  pc_arcs_init(st.arc);
  st.tick = 0;
  st.pane = st.quit = false;
  st.msg = "cut the bypasses -- five wardens , twelve rooms";
}
inline std::vector<uintlen_t> pc_idoms(const pc_state_t &st) noexcept {
  std::vector<std::vector<uintlen_t>> succ(pc_rooms);
  for (uintlen_t u{}; u < pc_rooms; ++u)
    for (uintlen_t v{}; v < pc_rooms; ++v)
      if (st.arc[u][v])
        succ[size_t(u)].push_back(v);
  return pc_idoms_of(succ, uintlen_t(0));
}
inline uintlen_t pc_reach(const pc_state_t &st) noexcept {
  const std::vector<uintlen_t> idom = pc_idoms(st);
  uintlen_t r{};
  for (uintlen_t u{}; u < pc_rooms; ++u)
    r += uintlen_t(idom[size_t(u)] != uintlen_t(-1));
  return r;
}
// the keep 's strict dominators ( the warden chain 's length )
inline uintlen_t pc_wardens(const pc_state_t &st) noexcept {
  const std::vector<uintlen_t> idom = pc_idoms(st);
  uintlen_t c = idom[pc_keep], w{};
  if (c == uintlen_t(-1))
    return 0;
  for (;;) {
    ++w;
    if (c == 0)
      return w;
    c = idom[size_t(c)];
  }
}
inline uintlen_t pc_arcs(const pc_state_t &st) noexcept {
  uintlen_t p{};
  for (uintlen_t u{}; u < pc_rooms; ++u)
    for (uintlen_t v{}; v < pc_rooms; ++v)
      p += uintlen_t(st.arc[u][v]);
  return p;
}
inline char pc_outcome(const pc_state_t &st) noexcept {
  return (pc_wardens(st) == 5 && pc_reach(st) == pc_rooms) ? 'W' : 'p';
}
inline void pc_apply_key(pc_state_t &st, char key) noexcept {
  const uintlen_t r = st.focus / 4, c = st.focus % 4;
  const auto toggle = [&](uintlen_t nr, uintlen_t nc, const char *dir) {
    if (nr > 2 || nc > 3) {
      st.msg = "the mason stands at the outer wall";
      return;
    }
    const uintlen_t n = nr * 4 + nc;
    st.arc[st.focus][n] = !st.arc[st.focus][n];
    st.msg = std::string(st.arc[st.focus][n] ? "the mason digs "
                                             : "the mason seals ") +
             std::to_string(unsigned(st.focus)) + "->" +
             std::to_string(unsigned(n)) + " ( " + dir + " )";
  };
  switch (key) {
  case 'h':
    if (c)
      --st.focus;
    else
      st.msg = "the mason stands at the west wall";
    return;
  case 'l':
    if (c < 3)
      ++st.focus;
    else
      st.msg = "the mason stands at the east wall";
    return;
  case 'k':
    if (r)
      st.focus -= 4;
    else
      st.msg = "the mason stands at the north wall";
    return;
  case 'j':
    if (r < 2)
      st.focus += 4;
    else
      st.msg = "the mason stands at the south wall";
    return;
  case 'W':
    toggle(r - 1, c, "north");
    return;
  case 'S':
    toggle(r + 1, c, "south");
    return;
  case 'A':
    toggle(r, c - 1, "west");
    return;
  case 'D':
    toggle(r, c + 1, "east");
    return;
  case 'g':
    st.pane = !st.pane;
    st.msg = st.pane ? "the idom pane is up ( the fresh tree )"
                     : "the idom pane is down";
    return;
  case 'r':
    pc_load(st);
    return;
  case 'q':
    st.quit = true;
    return;
  default:
    st.msg = (key == '.' || key == ' ')
                 ? "the plan rests on the table"
                 : std::string("the key '") + key +
                       "' is not on the plan -- try hjkl WASD g r q";
    return;
  }
}
inline void pc_pad(std::string &out, const std::string &text) noexcept {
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
inline std::string pc_digest_of(uintlen_t f, uintlen_t p, uintlen_t r,
                                uintlen_t w, char o) noexcept {
  std::string x = "[D] f";
  x += std::to_string(unsigned(f));
  x += " p";
  x += std::to_string(unsigned(p));
  x += " r";
  x += std::to_string(unsigned(r));
  x += " w";
  x += std::to_string(unsigned(w));
  x += " o";
  x += o;
  return x;
}
inline std::string pc_digest(const pc_state_t &st) noexcept {
  return pc_digest_of(st.focus, pc_arcs(st), pc_reach(st), pc_wardens(st),
                      pc_outcome(st));
}
inline void pc_render(const pc_state_t &st, std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const std::vector<uintlen_t> idom = pc_idoms(st);
  const char pulse[4] = {'|', '/', '-', '\\'};
  std::string L[24]{}, t = "PORTCULLIS -- the castle warden puzzle ";
  t += pulse[st.tick % 4];
  L[0] = std::string(80, ' ').replace((80 - t.size()) / 2, t.size(), t);
  L[2] = " keys: hjkl=the mason's focus  W/A/S/D=dig or seal the passage"
         " from the focus  g=pane r=reset q=quit";
  for (uintlen_t row{}; row < 3; ++row) {
    std::string line = "   ";
    for (uintlen_t col{}; col < 4; ++col) {
      const uintlen_t u = row * 4 + col;
      line += st.focus == u ? "(" : "[";
      line += u < 10 ? ' ' : '1';
      line += char('0' + u % 10);
      line += st.focus == u ? ")" : "]";
      if (col < 3)
        line += st.arc[u][u + 1] ? (st.arc[u + 1][u] ? '=' : '>')
                                 : (st.arc[u + 1][u] ? '<' : 'x');
    }
    L[4 + row * 2] = line;
    if (row < 2) {
      std::string south(80, ' ');
      for (uintlen_t col{}; col < 4; ++col) {
        const uintlen_t u = row * 4 + col;
        south[5 + col * 5] = st.arc[u][u + 4] ? (st.arc[u + 4][u] ? '*' : 'v')
                                              : (st.arc[u + 4][u] ? '^' : 'x');
      }
      L[5 + row * 2] = south;
    }
  }
  L[10] = " 00 the sally gate ( the entry ) ... 11 the keep ( the relic )"
          " -- ( ) the mason";
  {
    uintlen_t c = idom[pc_keep];
    if (c == uintlen_t(-1)) {
      L[11] = " the keep is cut off from the sally ( no wardens )";
    } else {
      L[11] = " the keep's wardens: 11";
      for (;;) {
        L[11] += " <- " + std::to_string(unsigned(c));
        if (c == 0)
          break;
        c = idom[size_t(c)];
      }
      L[11] += "  ( wardens " + std::to_string(unsigned(pc_wardens(st))) + " )";
    }
  }
  L[13] = " passages " + std::to_string(unsigned(pc_arcs(st))) + " | reach " +
          std::to_string(unsigned(pc_reach(st))) + "/12 | wardens " +
          std::to_string(unsigned(pc_wardens(st))) + "/5 | tick " +
          std::to_string(unsigned(st.tick));
  if (st.pane) {
    L[15] = " pane: idoms";
    for (uintlen_t u{}; u < pc_rooms; ++u)
      L[15] += idom[size_t(u)] == uintlen_t(-1)
                   ? std::string(" -")
                   : " " + std::to_string(unsigned(idom[size_t(u)]));
    L[16] = " the kernel: calculate_dominators_from_entry";
    L[17] = " the warden chain walks idoms from the keep to the sally";
  } else {
    L[15] = " the law: a warden is a room EVERY path from the sally to the";
    L[16] = " keep passes through -- the idom chain counts them .";
    L[17] = " seal a bypass and a deep ward rises ; strand a room and the";
    L[18] = " plan fails its census .";
  }
  L[20] = pc_outcome(st) == 'W'
              ? " THE KEEP STANDS GUARDED -- five wardens , twelve rooms"
              : " note: " + st.msg;
  L[23] = pc_digest(st);
  for (uintlen_t i{}; i < 24; ++i)
    pc_pad(out, L[i]);
  out.resize(pc_frame_bytes);
}
inline bool pc_audit_frames(const std::string &fr, uintlen_t want,
                            const char *&why) noexcept {
  why = "";
  if (fr.size() % pc_frame_bytes != 0 || fr.size() / pc_frame_bytes != want) {
    why = "frame count";
    return false;
  }
  for (uintlen_t f = 0, n = uintlen_t(fr.size() / pc_frame_bytes); f < n; ++f) {
    const std::string o = fr.substr(size_t(f) * pc_frame_bytes, pc_frame_bytes);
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
inline std::string pc_last_digest(const std::string &frames) noexcept {
  if (frames.size() < pc_frame_bytes)
    return "";
  const std::string last =
      frames.substr(frames.size() - pc_frame_bytes, pc_frame_bytes);
  const size_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  const size_t end = last.find('\n', hit);
  std::string out = last.substr(hit, end - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}
inline uint64_t pc_next(uint64_t &state) noexcept {
  state = state * 6364136223846793005ULL + 1442695040888963407ULL;
  uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  return z ^ (z >> 31);
}

} // namespace portcullis_detail

// the app face : the closure 's captures ARE the plan state .
inline tui_app_t make_portcullis_app() noexcept {
  portcullis_detail::pc_state_t st{};
  portcullis_detail::pc_load(st);
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      portcullis_detail::pc_apply_key(st, key);
    ++st.tick;
    portcullis_detail::pc_render(st, io);
    if (st.quit) {
      const std::string bye = "PORTCULLIS closed -- the wards sleep";
      io.replace(
          uintlen_t(7), 80,
          std::string(80, ' ').replace((80 - bye.size()) / 2, bye.size(), bye));
      return false;
    }
    return true;
  };
  return app;
}

namespace portcullis_detail {

inline int pc_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  std::printf("portcullis: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  if (!ok)
    ++failed;
  return ok ? 0 : 1;
}
inline std::string pc_run(const char *script, uintlen_t settle) noexcept {
  tui_app_t app = make_portcullis_app();
  std::string frames;
  tui_host_t::run_scripted(app, std::string(script), settle, frames);
  return frames;
}
inline std::string pc_play(const char *script, uintlen_t settle) noexcept {
  return pc_last_digest(pc_run(script, settle));
}
inline int run_portcullis_facts() noexcept {
  using namespace portcullis_detail;
  int total = 0;
  int failed = 0;
  const char *why = "";
  {
    pc_state_t st;
    pc_load(st);
    const uintlen_t want[pc_rooms] = {0, 0, 1, 2, 0, 0, 0, 0, 4, 0, 0, 0};
    const std::vector<uintlen_t> idom = pc_idoms(st);
    bool ok = idom[0] == 0;
    for (uintlen_t u{}; u < pc_rooms; ++u)
      ok = ok && idom[size_t(u)] == want[u];
    pc_fact(ok,
            "the opening plan : idoms 0 0 1 2 0 0 0 0 4 0 0 0 ( only the sally "
            "wards the keep )",
            total, failed);
  }
  {
    const std::vector<std::vector<uintlen_t>> diamond{{1, 2}, {3}, {3}, {}};
    const std::vector<std::vector<uintlen_t>> chain{{1}, {2}, {3}, {}};
    const std::vector<uintlen_t> d = pc_idoms_of(diamond, 0);
    const std::vector<uintlen_t> c = pc_idoms_of(chain, 0);
    pc_fact(d[0] == 0 && d[1] == 0 && d[2] == 0 && d[3] == 0 && c[1] == 0 &&
                c[2] == 1 && c[3] == 2,
            "the kernel on hand graphs : the diamond 's idoms are the entry , "
            "the chain 's are its own chain",
            total, failed);
  }
  pc_fact(pc_play("", 1) == "[D] f0 p17 r12 w1 op",
          "the opening bench : 17 passages , 12 rooms , 1 warden", total,
          failed);
  pc_fact(pc_play("D", 0) == "[D] f0 p16 r9 w2 op",
          "sealing the sally's only east arc strands rooms 1 2 3 ( r9 ) -- two "
          "wardens stand",
          total, failed);
  pc_fact(pc_play("jlW", 0) == "[D] f5 p18 r12 w1 op",
          "digging 5->1 changes nothing the tree cares for ( r12 w1 )", total,
          failed);
  pc_fact(pc_play("llljSjhhDkD", 0) == "[D] f5 p14 r12 w5 oW",
          "the 11-key solution : seal 7->11 , 9->10 , 5->6 -- five wardens "
          "stand ( W )",
          total, failed);
  {
    pc_state_t st;
    pc_load(st);
    for (char k : std::string("llljSjhhDkD"))
      pc_apply_key(st, k);
    const uintlen_t want[pc_rooms] = {0, 0, 1, 2, 0, 0, 2, 2, 4, 0, 6, 10};
    const std::vector<uintlen_t> idom = pc_idoms(st);
    bool ok = pc_wardens(st) == 5 && pc_reach(st) == 12;
    for (uintlen_t u{}; u < pc_rooms; ++u)
      ok = ok && idom[size_t(u)] == want[u];
    pc_fact(ok,
            "the solved plan 's idoms 0 0 1 2 0 0 2 2 4 0 6 10 -- the chain 11 "
            "10 6 2 1 0",
            total, failed);
  }
  pc_fact(pc_run("llljSjhhDkD", 0).find("THE KEEP STANDS GUARDED") !=
              std::string::npos,
          "the win frames carry the THE KEEP STANDS GUARDED banner", total,
          failed);
  pc_fact(pc_play("llljSjhhDkDr", 0) == "[D] f0 p17 r12 w1 op",
          "'r' after the win restores the opening plan", total, failed);
  {
    const std::vector<std::vector<uintlen_t>> empty(4);
    const std::vector<uintlen_t> e = pc_idoms_of(empty, 0);
    pc_fact(e[0] == 0 && e[1] == uintlen_t(-1) && e[2] == uintlen_t(-1) &&
                e[3] == uintlen_t(-1),
            "the kernel 's guard : with no arcs only the entry dominates "
            "itself , the rest read -1",
            total, failed);
  }
  pc_fact(pc_run("lDSWg", 4) == pc_run("lDSWg", 4) &&
              pc_audit_frames(pc_run("lDSWg", 4), 9, why),
          "the same script twice is byte-identical + the 9 frames audit clean",
          total, failed);
  pc_fact(pc_audit_frames(pc_run("hjklWASDg.", 4), 14, why),
          "THE FRAME AUDIT : the 14-frame stream ( 10 keys + 4 settles ) is "
          "whole 24x80",
          total, failed);
  {
    tui_host_t host;
    tui_app_t app = make_portcullis_app();
    std::string cap;
    host.run_piped(app, "Dq", 30, cap);
    pc_fact(cap.size() >= pc_frame_bytes &&
                cap.substr(cap.size() - pc_frame_bytes)
                        .compare(0, 7, "\x1b[2J\x1b[H") == 0 &&
                cap.find("PORTCULLIS closed") != std::string::npos,
            "the piped capture ends in the whole PORTCULLIS goodbye frame",
            total, failed);
    tui_app_t a2 = make_portcullis_app();
    std::string f2;
    pc_fact(
        tui_host_t::run_scripted(a2, "Dq", 0, f2) == 1,
        "'q' quits on the second key of Dq ( the goodbye frame is the last )",
        total, failed);
  }
  std::printf("portcullis facts: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}
// the independent model : the shared rules + its own brute-force DFS
struct pc_model_t {
  pc_state_t s{};
  pc_model_t() noexcept { pc_load(s); }
  void step(char k) noexcept { pc_apply_key(s, k); } // rules , no kernel
  void dfs(uintlen_t avoid, uintlen_t at,
           bool (&seen)[pc_rooms]) const noexcept {
    if (at == avoid || seen[at])
      return;
    seen[at] = true;
    for (uintlen_t v{}; v < pc_rooms; ++v)
      if (s.arc[at][v])
        dfs(avoid, v, seen);
  }
  uintlen_t reach() const noexcept {
    bool seen[pc_rooms]{};
    dfs(uintlen_t(-1), 0, seen);
    uintlen_t r{};
    for (uintlen_t u{}; u < pc_rooms; ++u)
      r += uintlen_t(seen[u]);
    return r;
  }
  uintlen_t wardens() const noexcept {
    bool live[pc_rooms]{};
    dfs(uintlen_t(-1), 0, live);
    if (!live[pc_keep])
      return 0;
    uintlen_t w{};
    for (uintlen_t d{}; d < pc_rooms; ++d)
      if (d != pc_keep) {
        bool seen[pc_rooms]{};
        dfs(d, 0, seen);
        w += uintlen_t(!seen[pc_keep]);
      }
    return w;
  }
  std::string digest() const noexcept {
    const uintlen_t r = reach(), w = wardens();
    return pc_digest_of(s.focus, pc_arcs(s), r, w,
                        w == 5 && r == pc_rooms ? 'W' : 'p');
  }
};

// >= 500 deterministic seeded checks : random key scripts through the
// real app vs the independent brute-force model + the frame audit .
inline int run_portcullis_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  using namespace portcullis_detail;
  uint64_t state = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks = 0, fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 1000;
  const std::string bag = "hjklWASDgrx";
  for (uintlen_t round{}; round < rounds / 2; ++round) {
    pc_model_t model;
    std::string script;
    for (uintlen_t i = 6 + uintlen_t(pc_next(state) % 25); i--;)
      script += bag[size_t(pc_next(state) % bag.size())];
    std::string frames;
    tui_app_t app = make_portcullis_app();
    tui_host_t::run_scripted(app, script, 3, frames);
    for (char k : script)
      model.step(k);
    const char *why = "";
    ++checks;
    if (pc_last_digest(frames) != model.digest() ||
        !pc_audit_frames(frames, uintlen_t(script.size() + 3), why))
      ++fails;
  }
  std::printf("portcullis self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(fails);
}

} // namespace portcullis_detail

inline int run_portcullis() noexcept {
  return portcullis_detail::run_portcullis_facts() |
         portcullis_detail::run_portcullis_selffuzz(1200, 0x706f72743133ULL);
}

} // namespace mjz::graph_ns::test_ns

// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : the cmake wrapper
// ( the generated tus/<slug>.cpp ) calls this face over this program 's
// own run entry ( the historical spelling stays ) .
namespace mjz::graph_ns::test_ns {
inline int
run_test_graph_users_tui_idea_comp_agent_f_usage_portcullis(int argc,
                                                            char **argv) {
  (void)argc;
  (void)argv;
  return portcullis_detail::run_portcullis_facts();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_f_portcullis_FILE_
