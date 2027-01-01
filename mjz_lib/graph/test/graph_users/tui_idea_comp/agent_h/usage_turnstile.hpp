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
// usage_turnstile.hpp -- AGENT H project 4 : TURNSTILE , the night metro
// choke map . sixteen stations ( 2x8 ) , one-way tracks ( wasd from the map
// light ) and a movable depot ( e ) -- every step re-runs the lib dominators
// ( calculate_dominators_from_entry , dom.hpp ) over the live CSR : a GATE
// ( * ) is a station every path from the depot passes through , unreachable
// stations read x , and the frame walks the lit station 's idom chain home .
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_h_turnstile_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_h_turnstile_FILE_
#include "../../../../dom.hpp"
#include "../../../tui_host.hpp"
#include <array>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
namespace mjz::graph_ns::test_ns {
namespace turnstile_detail {

using namespace mjz;
using namespace mjz::graph_ns;

inline constexpr uintlen_t ts_frame_bytes = uintlen_t(7 + 24 * 81);
inline constexpr char ts_hex[] = "0123456789abcdef";
// the opening service : the snake 0->1 .. 6->7 -> 15 -> 14 .. -> 8 .
inline constexpr std::array<char, 256> ts_default_tracks{[] {
  std::array<char, 256> t{};
  for (uintlen_t c{}; c < 7; ++c)
    t[c * 16 + c + 1] = char(1);
  t[7 * 16 + 15] = char(1);
  for (uintlen_t c{1}; c < 8; ++c)
    t[(8 + c) * 16 + 8 + c - 1] = char(1);
  return t;
}()};
struct ts_solve_t {
  std::vector<uintlen_t> idom{}, depth{}, subtree{};
  uintlen_t unreachable{}, gates{}, maxdepth{}, edges{};
};

// the derived census : hop depth to the depot + the gate subtree sizes .
inline ts_solve_t ts_derive(std::vector<uintlen_t> idom, uintlen_t n,
                            uintlen_t depot, uintlen_t edges) noexcept {
  ts_solve_t s;
  s.idom = std::move(idom);
  s.edges = edges;
  s.depth.assign(n, 0);
  s.subtree.assign(n, 0);
  for (uintlen_t v{}; v < n; ++v) {
    if (s.idom[v] == uintlen_t(-1)) {
      s.depth[v] = uintlen_t(-1);
      ++s.unreachable;
      continue;
    }
    uintlen_t at = v, hops{};
    while (at != depot) {
      at = s.idom[at];
      ++hops;
      ++s.subtree[at];
    }
    s.depth[v] = hops;
    if (hops > s.maxdepth)
      s.maxdepth = hops;
  }
  for (uintlen_t v{}; v < n; ++v)
    if (s.idom[v] != uintlen_t(-1) && s.subtree[v] >= 2)
      ++s.gates;
  return s;
}

// THE LIVE KERNEL : the fresh dominators over the live track CSR .
inline ts_solve_t ts_run(const std::array<char, 256> &track, uintlen_t n,
                         uintlen_t depot) noexcept {
  std::vector<std::vector<uintlen_t>> rows(n);
  uintlen_t edges{};
  for (uintlen_t u{}; u < n; ++u)
    for (uintlen_t v{}; v < n; ++v)
      if (track[u * 16 + v]) {
        rows[u].push_back(v);
        ++edges;
      }
  const traversal_result_t<version_t{}> forest =
      make_basic_forest<version_t{}>(rows);
  std::vector<uintlen_t> idom = calculate_dominators_from_entry<version_t{}>(
      depot, forest, forest.make_inv());
  return ts_derive(std::move(idom), n, depot, edges);
}
struct ts_state_t {
  uintlen_t r{}, c{};
  std::array<char, 256> track{ts_default_tracks};
  uintlen_t depot{};
  uintlen_t tick{};
  bool quit{false};
  std::string msg{"lay tracks with wasd , move the depot with e"};
};

inline void ts_apply_key(ts_state_t &st, char key) noexcept {
  const uintlen_t id = st.r * 8 + st.c;
  if (key == 'h' || key == 'l' || key == 'k' || key == 'j') {
    if ((key == 'h' && st.c) || (key == 'l' && st.c + 1 < 8) ||
        (key == 'k' && st.r) || (key == 'j' && st.r + 1 < 2)) {
      st.c = key == 'h' ? st.c - 1 : key == 'l' ? st.c + 1 : st.c;
      st.r = key == 'k' ? st.r - 1 : key == 'j' ? st.r + 1 : st.r;
      st.msg = "the map light slides";
    } else
      st.msg = "the rim of the map";
    return;
  }
  if (key == 'w' || key == 'a' || key == 's' || key == 'd') {
    uintlen_t to = 16;
    if (key == 'w' && st.r)
      to = id - 8;
    else if (key == 's' && st.r + 1 < 2)
      to = id + 8;
    else if (key == 'a' && st.c)
      to = id - 1;
    else if (key == 'd' && st.c + 1 < 8)
      to = id + 1;
    if (to == 16) {
      st.msg = "no track leaves the map that way";
      return;
    }
    st.track[id * 16 + to] = char(st.track[id * 16 + to] ? 0 : 1);
    st.msg =
        st.track[id * 16 + to] ? "a one-way track opens" : "the track lifts";
    return;
  }
  if (key == 'e') {
    st.depot = id;
    st.msg = "the night service now starts here";
    return;
  }
  if (key == 'r') {
    st = ts_state_t{};
    return;
  }
  if (key == 'q') {
    st.quit = true;
    return;
  }
  st.msg = (key == '.' || key == ' ')
               ? "the grid hums"
               : std::string("the key '") + key +
                     "' is not a track -- try hjkl wasd e r q";
}
inline void ts_pad(std::string &out, const std::string &text) noexcept {
  std::string line = text.size() > 80 ? text.substr(0, 80) : text;
  for (char &ch : line)
    if (ch < 32 || ch > 126)
      ch = '.';
  (out += line).append(80 - line.size(), ' ') += '\n';
}
inline std::string ts_digest_str(uintlen_t r, uintlen_t c, uintlen_t depot,
                                 const ts_solve_t &s) noexcept {
  const uintlen_t cur = r * 8 + c;
  const char p = s.depth[cur] == uintlen_t(-1) ? 'x' : ts_hex[s.depth[cur]];
  const char i = s.idom[cur] == uintlen_t(-1) ? '-' : ts_hex[s.idom[cur]];
  char buf[80];
  std::snprintf(buf, sizeof buf, "[D] c%u,%u d%c e%u u%u g%u m%u p%c i%c",
                unsigned(r), unsigned(c), ts_hex[depot], unsigned(s.edges),
                unsigned(s.unreachable), unsigned(s.gates),
                unsigned(s.maxdepth), p, i);
  return std::string(buf);
}
inline std::string ts_kernel_digest(const ts_state_t &st) noexcept {
  const ts_solve_t s = ts_run(st.track, 16, st.depot);
  return ts_digest_str(st.r, st.c, st.depot, s);
}
inline void ts_render(const ts_state_t &st, std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const char pulse[4] = {'|', '/', '-', '\\'};
  std::string title = std::string("TURNSTILE -- the night metro choke map ") +
                      pulse[st.tick % 4];
  ts_pad(out, std::string(80, ' ').replace((80 - title.size()) / 2,
                                           title.size(), title));
  ts_pad(out,
         " keys: hjkl=map light  wasd=lay track  e=depot  r=reset  q=quit");
  ts_pad(out, " cell = station , dom-tree depth , * GATE ( subtree >= 3 ) ; x "
              "= unreachable");
  const ts_solve_t s = ts_run(st.track, 16, st.depot);
  for (uintlen_t rr{}; rr < 2; ++rr) {
    std::string line = " ";
    line += char('0' + rr);
    line += ' ';
    for (uintlen_t cc{}; cc < 8; ++cc) {
      const uintlen_t id = rr * 8 + cc;
      line += ts_hex[id];
      line += s.depth[id] == uintlen_t(-1) ? 'x' : ts_hex[s.depth[id]];
      line += (s.idom[id] != uintlen_t(-1) && s.subtree[id] >= 2) ? '*' : ' ';
      line += (st.r == rr && st.c == cc) ? '^' : (id == st.depot ? 'D' : ' ');
      if (cc + 1 < 8) {
        line += st.track[id * 16 + id + 1] ? '>' : ' ';
        line += st.track[(id + 1) * 16 + id] ? '<' : ' ';
      }
    }
    ts_pad(out, line);
    if (!rr) {
      std::string vert(80, ' ');
      for (uintlen_t cc{}; cc < 8; ++cc) {
        const bool down = st.track[cc * 16 + 8 + cc],
                   up = st.track[(8 + cc) * 16 + cc];
        vert[4 + 6 * cc] = down && up ? 'X' : down ? 'v' : up ? '^' : '.';
      }
      ts_pad(out, vert);
    }
  }
  const uintlen_t cur = st.r * 8 + st.c;
  std::string row = " idom chain of ";
  row += ts_hex[cur];
  row += ":";
  uintlen_t at = cur;
  row += std::string(" ") + ts_hex[at];
  while (s.idom[at] != uintlen_t(-1) && s.idom[at] != at) {
    at = s.idom[at];
    row += std::string(" <- ") + ts_hex[at];
  }
  if (s.idom[cur] == uintlen_t(-1))
    row += "  ( unreachable )";
  ts_pad(out, row);
  ts_pad(out, " depot " + std::string(1, ts_hex[st.depot]) + "  tracks " +
                  std::to_string(unsigned(s.edges)) + "  gates " +
                  std::to_string(unsigned(s.gates)) +
                  " -- kernel calculate_dominators_from_entry");
  ts_pad(out, std::string(" note: ") + st.msg);
  ts_pad(out, ts_kernel_digest(st));
  while (out.size() < ts_frame_bytes)
    ts_pad(out, "");
  out.resize(ts_frame_bytes);
}
inline bool ts_audit(const std::string &frames, uintlen_t expect,
                     const char *&why) noexcept {
  why = "";
  if (frames.size() % ts_frame_bytes != 0 ||
      frames.size() / ts_frame_bytes != expect) {
    why = "the frame stream is not the expected count of whole frames";
    return false;
  }
  for (uintlen_t fr{}; fr < expect; ++fr) {
    const std::string one = frames.substr(fr * ts_frame_bytes, ts_frame_bytes);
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
inline std::string ts_last_digest(const std::string &frames) noexcept {
  if (frames.size() < ts_frame_bytes)
    return "";
  const std::string last =
      frames.substr(frames.size() - ts_frame_bytes, ts_frame_bytes);
  const uintlen_t hit = uintlen_t(last.find("[D] "));
  if (hit == uintlen_t(std::string::npos))
    return "";
  std::string out = last.substr(hit, last.find('\n', hit) - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}
inline uint64_t ts_next(uint64_t &state) noexcept {
  state = state * 6364136223846793005ULL + 1442695040888963407ULL;
  uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  return z ^ (z >> 31);
}
} // namespace turnstile_detail
inline tui_app_t make_turnstile_app() noexcept {
  turnstile_detail::ts_state_t st{};
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      turnstile_detail::ts_apply_key(st, key);
    ++st.tick;
    turnstile_detail::ts_render(st, io);
    if (st.quit) {
      const std::string bye = "TURNSTILE closed -- the last train homes";
      io.replace(
          uintlen_t(7), 80,
          std::string(80, ' ').replace((80 - bye.size()) / 2, bye.size(), bye));
      return false;
    }
    return true;
  };
  return app;
}
namespace turnstile_detail {
inline int ts_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  if (!ok)
    ++failed;
  std::printf("turnstile: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  return ok ? 0 : 1;
}
inline int run_turnstile_facts() noexcept {
  using namespace turnstile_detail;
  int total = 0;
  int failed = 0;
  { // the line : idom [ i ] = i - 1 and the depot is its own idom
    std::array<char, 256> chain{};
    for (uintlen_t i{}; i < 7; ++i)
      chain[i * 16 + i + 1] = char(1);
    const ts_solve_t s = ts_run(chain, 8, 0);
    bool line = s.idom[0] == 0 && s.edges == 7 && s.unreachable == 0 &&
                s.maxdepth == 7 && s.gates == 6;
    for (uintlen_t i{1}; i < 8; ++i)
      line = line && s.idom[i] == i - 1;
    ts_fact(line,
            "the line 0->1 .. ->7 : every idom is the predecessor , the depot "
            "its own idom ( 6 gates )",
            total, failed);
  }
  { // the diamond + the choke + the cycle
    std::array<char, 256> diamond{}, choke{}, cyc{};
    diamond[0 * 16 + 1] = diamond[0 * 16 + 2] = diamond[1 * 16 + 3] =
        diamond[2 * 16 + 3] = char(1);
    const ts_solve_t d = ts_run(diamond, 4, 0);
    ts_fact(
        d.idom[0] == 0 && d.idom[1] == 0 && d.idom[2] == 0 && d.idom[3] == 0,
        "the diamond : only the depot dominates the far side ( idom 3 = 0 )",
        total, failed);
    choke[0 * 16 + 1] = choke[1 * 16 + 2] = choke[1 * 16 + 3] =
        choke[2 * 16 + 4] = choke[3 * 16 + 4] = char(1);
    const ts_solve_t k = ts_run(choke, 5, 0);
    ts_fact(
        k.idom[1] == 0 && k.idom[2] == 1 && k.idom[3] == 1 && k.idom[4] == 1,
        "the choke : station 1 carries every path to 2 3 and 4 ( idom 4 = 1 )",
        total, failed);
    cyc[0 * 16 + 1] = cyc[1 * 16 + 2] = cyc[2 * 16 + 1] = char(1);
    ts_fact(ts_run(cyc, 3, 0).idom[2] == 1 && ts_run(cyc, 3, 0).idom[1] == 0,
            "the 2-cycle 1<->2 : every path to 2 still passes 1 ( idom 2 = 1 )",
            total, failed);
  }
  { // the unreachable + THE DOMINATOR FOREST
    std::array<char, 256> far{}, diamond2{};
    far[0 * 16 + 1] = char(1);
    const ts_solve_t s = ts_run(far, 6, 0);
    ts_fact(s.idom[0] == 0 && s.idom[1] == 0 && s.idom[2] == uintlen_t(-1) &&
                s.idom[5] == uintlen_t(-1) && s.unreachable == 4,
            "the stranded stations : no path from the depot , idom stays the "
            "-1 sentinel",
            total, failed);
    diamond2[0 * 16 + 1] = diamond2[0 * 16 + 2] = diamond2[1 * 16 + 3] =
        diamond2[2 * 16 + 3] = char(1);
    const ts_solve_t sd = ts_run(diamond2, 4, 0);
    const auto domf =
        make_dominator_forest_given_dominators<version_t{}>(sd.idom);
    uintlen_t kids{}, kid_sum{};
    for (uintlen_t v : domf.get_toes_of(0)) {
      kids++;
      kid_sum += v;
    }
    ts_fact(kids == 3 && kid_sum == 6 && sd.subtree[0] == 3 && sd.gates == 1 &&
                sd.maxdepth == 1,
            "the diamond 's dominator forest : depot 0 owns children 1 2 3 ( "
            "one gate of 4 )",
            total, failed);
  }
  { // the scripted digests over the default snake ( r re-seats each play )
    tui_app_t app = make_turnstile_app();
    std::string frames, d1, d2, d3;
    tui_host_t::run_scripted(app, "l", 0, frames);
    d1 = ts_last_digest(frames);
    tui_host_t::run_scripted(app, "rljj", 0, frames);
    d2 = ts_last_digest(frames);
    tui_host_t::run_scripted(app, "rla", 0, frames);
    d3 = ts_last_digest(frames);
    tui_host_t::run_scripted(app, "rljje", 0, frames);
    ts_fact(d1 == "[D] c0,1 d0 e15 u0 g14 m15 p1 i0" &&
                d2 == "[D] c1,1 d0 e15 u0 g14 m15 pe ia" &&
                d3 == "[D] c0,1 d0 e16 u0 g14 m15 p1 i0" &&
                ts_last_digest(frames) == "[D] c1,1 d9 e15 u14 g0 m1 p0 i9",
            "scripts l / ljj / la / ljje : the pinned depths , the idle "
            "back-edge , the depot move",
            total, failed);
  }
  { // THE FRAME AUDIT on a ten-key play
    tui_app_t app = make_turnstile_app();
    std::string frames;
    tui_host_t::run_scripted(app, "lajjedwwhl", 2, frames);
    ts_fact(ts_last_digest(frames) == "[D] c1,1 d9 e17 u13 g1 m1 p0 i9",
            "the 10-key play : depot 9 with a fresh track 9->10 ( station 9 "
            "gates 8 and 10 )",
            total, failed);
    const char *why = "";
    ts_fact(ts_audit(frames, 12, why),
            "THE FRAME AUDIT : the 12-frame stream ( 10 keys + 2 settles ) "
            "audits clean",
            total, failed);
  }
  { // determinism + three scripts differ + 8 vs 16 presses
    tui_app_t a1 = make_turnstile_app(), a2 = make_turnstile_app();
    std::string f1, f2;
    tui_host_t::run_scripted(a1, "wasdehlk.", 3, f1);
    tui_host_t::run_scripted(a2, "wasdehlk.", 3, f2);
    ts_fact(f1 == f2, "the same script twice renders byte-identical frames",
            total, failed);
    tui_app_t b1 = make_turnstile_app(), b2 = make_turnstile_app(),
              b3 = make_turnstile_app();
    std::string g1, g2, g3;
    tui_host_t::run_scripted(b1, "h", 1, g1);
    tui_host_t::run_scripted(b2, "w", 1, g2);
    tui_host_t::run_scripted(b3, "e", 1, g3);
    ts_fact(g1 != g2 && g2 != g3 && g1 != g3,
            "scripts h / w / e render three different frame streams", total,
            failed);
    tui_app_t c1 = make_turnstile_app(), c2 = make_turnstile_app();
    std::string h1, h2;
    tui_host_t::run_scripted(c1, "llllllll", 0, h1);
    tui_host_t::run_scripted(c2, "llllllllllllllll", 0, h2);
    ts_fact(h1 != h2, "8 presses vs 16 presses render different streams", total,
            failed);
  }
  { // the reset
    tui_app_t app = make_turnstile_app();
    std::string frames;
    tui_host_t::run_scripted(app, "lajjedwwhl", 0, frames);
    tui_host_t::run_scripted(app, "r", 0, frames);
    ts_fact(ts_last_digest(frames) == "[D] c0,0 d0 e15 u0 g14 m15 p0 i0",
            "'r' restores the opening snake service", total, failed);
  }
  { // THE Q FACT : a previously-quit app answers 0 steps
    tui_app_t app = make_turnstile_app();
    std::string frames, frames2;
    const uintlen_t steps = tui_host_t::run_scripted(app, "q", 0, frames);
    const uintlen_t steps2 = tui_host_t::run_scripted(app, "llwwd", 1, frames2);
    ts_fact(steps == 0 && steps2 == 0 && frames.empty() && frames2.empty(),
            "'q' quits at once ( 0 steps ) and the quit app answers 0 steps to "
            "a fresh script",
            total, failed);
  }
  std::printf("turnstile facts: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}
// THE INDEPENDENT MODEL : brute-force dominators by deletion ( no lib types
// , no lib calls ) -- v dominates w iff cutting v strands w .
inline bool ts_m_reach(const std::array<char, 256> &tr, uintlen_t a,
                       uintlen_t b, uintlen_t banned) noexcept {
  if (a == banned || b == banned)
    return false;
  std::vector<char> seen(16, 0);
  std::vector<uintlen_t> q;
  q.push_back(a);
  seen[a] = 1;
  for (uintlen_t h{}; h < q.size(); ++h) {
    if (q[h] == b)
      return true;
    for (uintlen_t v{}; v < 16; ++v)
      if (tr[q[h] * 16 + v] && v != banned && !seen[v]) {
        seen[v] = 1;
        q.push_back(v);
      }
  }
  return false;
}
inline std::vector<uintlen_t> ts_model_idoms(const std::array<char, 256> &tr,
                                             uintlen_t depot) noexcept {
  std::vector<uintlen_t> idom(16, 0);
  for (uintlen_t w{}; w < 16; ++w) {
    if (!ts_m_reach(tr, depot, w, 16)) {
      idom[w] = uintlen_t(-1);
      continue;
    }
    std::vector<uintlen_t> strict;
    for (uintlen_t v{}; v < 16; ++v)
      if (v != w && !ts_m_reach(tr, depot, w, v))
        strict.push_back(v);
    if (strict.empty()) {
      idom[w] = w;
      continue;
    }
    for (uintlen_t d : strict) {
      bool closest = true;
      for (uintlen_t u : strict)
        closest = closest && (u == d || !ts_m_reach(tr, depot, d, u));
      if (closest) {
        idom[w] = d;
        break;
      }
    }
  }
  return idom;
}
inline std::string ts_model_digest(const ts_state_t &st) noexcept {
  uintlen_t edges{};
  for (uintlen_t u{}; u < 256; ++u)
    edges += st.track[u] ? 1u : 0u;
  const ts_solve_t s =
      ts_derive(ts_model_idoms(st.track, st.depot), 16, st.depot, edges);
  return ts_digest_str(st.r, st.c, st.depot, s);
}
inline int run_turnstile_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  using namespace turnstile_detail;
  uint64_t state = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks{}, fails{};
  const uintlen_t rounds = iters ? uintlen_t(iters) : 300;
  for (uintlen_t round{}; round < rounds; ++round) { // arm A : kernel vs model
    ts_state_t st;
    st.track.fill(char(0)); // the whole board : no default-snake leak back in
    const uintlen_t n = 2 + uintlen_t(ts_next(state) % 8);
    for (uintlen_t u{}; u < n; ++u)
      for (uintlen_t v{}; v < n; ++v)
        st.track[u * 16 + v] = char(ts_next(state) % 5 == 0 ? 1 : 0);
    st.depot = uintlen_t(ts_next(state) % n);
    const ts_solve_t s = ts_run(st.track, n, st.depot);
    const std::vector<uintlen_t> mid = ts_model_idoms(st.track, st.depot);
    bool same = true;
    for (uintlen_t v{}; v < n; ++v)
      same = same && s.idom[v] == mid[v];
    ++checks;
    if (!same)
      ++fails;
  }
  const std::string bag = "hjklwasder."; // arm B : the app vs the model
  for (uintlen_t round{}; round < 200; ++round) {
    std::string script;
    const uintlen_t len = 6 + uintlen_t(ts_next(state) % 20);
    for (uintlen_t i{}; i < len; ++i)
      script += bag[uintlen_t(ts_next(state) % bag.size())];
    tui_app_t app = make_turnstile_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 3, frames);
    ts_state_t st;
    for (char k : script)
      ts_apply_key(st, k);
    ++checks;
    if (ts_last_digest(frames) != ts_model_digest(st))
      ++fails;
    const char *why = "";
    ++checks;
    if (!ts_audit(frames, uintlen_t(script.size() + 3), why))
      ++fails;
  }
  std::printf("turnstile self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(fails);
}
} // namespace turnstile_detail
inline int run_turnstile() noexcept {
  return turnstile_detail::run_turnstile_facts() |
         turnstile_detail::run_turnstile_selffuzz(300, 0x7475726e3132ULL);
}
} // namespace mjz::graph_ns::test_ns

// THE NORMALIZED MAIN : the cmake wrapper ( the generated tus/<slug>.cpp )
// calls this face .
namespace mjz::graph_ns::test_ns {
inline int
run_test_graph_users_tui_idea_comp_agent_h_usage_turnstile(int argc,
                                                           char **argv) {
  (void)argc;
  (void)argv;
  return turnstile_detail::run_turnstile_facts();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_h_turnstile_FILE_
