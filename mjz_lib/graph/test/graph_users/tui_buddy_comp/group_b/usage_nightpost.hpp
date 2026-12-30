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
// usage_nightpost.hpp -- GROUP B / BUDDY 2 : NIGHTPOST , the relay lattice .
// every step REBUILTS the real deps_query graph by replaying the action log
// ( make_node / make_edge / query_forward / run_one_callback /
// defuse_forward ) ; a tie onto a FED tower latches it dead forever .
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_buddy_comp_group_b_nightpost_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_buddy_comp_group_b_nightpost_FILE_
#include "../../../../deps_query.hpp"
#include "../../../tui_host.hpp"
namespace mjz::graph_ns::test_ns {
namespace nightpost_detail {
using namespace mjz;
using namespace mjz::graph_ns;
inline constexpr uintlen_t np_towers = 8, np_night = 46;
inline constexpr uintlen_t np_frame_bytes = uintlen_t(7 + 24 * 81);
enum class np_states_e : uint8_t { np_dark = 0, np_gate = 1, np_faulted = 2 };
inline constexpr np_states_e np_max_v = np_states_e::np_faulted;
using np_graph_t = basic_dependency_graph_base_t<version_t{}, np_max_v>;
using np_space_t = np_graph_t::state_space_t;
using np_node_t = np_graph_t::node_id_t;
// THE LIVE KERNEL : the fresh graph rebuilt by replaying the log .
inline np_graph_t np_replay(const std::string &log,
                            uintlen_t &cursor) noexcept {
  np_graph_t g{};
  for (uintlen_t i{}; i < np_towers; ++i)
    std::ignore =
        g.make_node(np_space_t{np_states_e::np_dark, np_states_e::np_gate},
                    np_space_t{np_states_e::np_dark, np_states_e::np_gate});
  cursor = 0;
  for (char k : log)
    if (k == 'h')
      cursor = cursor ? cursor - 1 : cursor;
    else if (k == 'l')
      cursor = cursor + 1 < np_towers ? cursor + 1 : cursor;
    else if (k == 't' && cursor + 1 < np_towers) {
      std::ignore = g.make_edge(np_node_t(cursor), np_node_t(cursor + 1));
      ++cursor;
    } else if (k == 'y')
      std::ignore = g.query_forward(np_node_t(cursor));
    else if (k == 'w')
      std::ignore = g.run_one_callback([](auto &&) noexcept {});
    else if (k == 'f') {
      std::ignore = g.defuse_forward(np_node_t(cursor));
      cursor += cursor + 1 < np_towers ? 1 : 0;
    }
  return g;
}
struct np_scan_t {
  np_graph_t g{};
  uintlen_t resolved{}, dead{}, edges{}, pending{}, acts{}, waves{}, cursor{};
  bool won{}, lost{};
};
inline np_scan_t np_scan(const std::string &log) noexcept {
  np_scan_t s{};
  s.g = np_replay(log, s.cursor);
  for (uintlen_t i{}; i < np_towers; ++i) {
    const auto &d = s.g.dependency(np_node_t(i), true);
    s.resolved += !d.is_incomplete(), s.dead += d.is_unrecoverable(),
        s.edges += d.connection_count();
  }
  s.pending = s.g.m.m_apply_list.size();
  s.acts = uintlen_t(log.size());
  for (char k : log)
    s.waves += k == 'w';
  s.won = s.resolved == np_towers;
  s.lost = s.dead != 0 || s.acts >= np_night;
  return s;
}
struct np_state_t {
  std::string log{};
  uintlen_t tick{};
  bool quit{};
};
inline void np_apply_key(np_state_t &st, char key) noexcept {
  if (key == 'q')
    st.quit = true;
  else if (key == 'r') // after the night only 'r' still moves the wall
    st.log.clear();
  else if (!np_scan(st.log).won && !np_scan(st.log).lost &&
           std::string("hltywf").find(key) != std::string::npos)
    st.log += key;
}
inline void np_pad(std::string &out, const std::string &text) noexcept {
  std::string line = text;
  for (char &c : line)
    if (c < 32 || c > 126)
      c = '.';
  if (line.size() > 80)
    line.resize(80);
  out += line.append(80 - line.size(), ' ') += '\n';
}
inline std::string np_digest(const np_scan_t &s) noexcept {
  const uintlen_t f[7] = {s.resolved, s.dead, s.edges, s.waves,
                          s.pending,  s.acts, s.cursor};
  std::string d = "[D]";
  for (uintlen_t i{}; i < 7; ++i)
    (d += ' ') += "rdewpac"[i] + std::to_string(unsigned(f[i]));
  return d += s.won ? " oW" : s.lost ? " oL" : " op";
}
inline void np_render(const np_state_t &st, std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const np_scan_t s = np_scan(st.log);
  const std::string title =
      "NIGHTPOST -- the relay lattice " + std::string(1, "|/-\\"[st.tick % 4]);
  np_pad(out, std::string(80, ' ').replace((80 - title.size()) / 2,
                                           title.size(), title));
  np_pad(out, "");
  np_pad(out,
         " keys: h/l tower t tie y ignite w wave f feed+step r reset q quit");
  np_pad(out, "");
  std::string band(80, ' ');
  for (uintlen_t i{}; i < np_towers; ++i) {
    const auto &d = s.g.dependency(np_node_t(i), true);
    band[10 + i * 8] = d.is_unrecoverable()                    ? 'X'
                       : !d.is_incomplete()                    ? 'R'
                       : d.active_connections == uintlen_t(-2) ? '*'
                       : d.active_connections == uintlen_t(-1) ? '!'
                                                               : '.';
  }
  np_pad(out, band);
  np_pad(
      out,
      " the wall: . dark , ! queued , * ready-to-feed , R resolved , X dead");
  np_pad(out, "");
  std::string row = " relays " + std::to_string(unsigned(s.edges)) + "/7";
  row += " | waves " + std::to_string(unsigned(s.waves));
  row += " | resolved " + std::to_string(unsigned(s.resolved)) + "/8 | dead ";
  row += std::to_string(unsigned(s.dead)) + " | queued ";
  row += std::to_string(unsigned(s.pending)) + " | tower ";
  row += std::to_string(unsigned(s.cursor)) + " | night ";
  row += std::to_string(unsigned(s.acts)) + "/46";
  np_pad(out, row);
  np_pad(out,
         " feed a lit tower to resolve it ; a tie onto a FED tower kills it");
  np_pad(out,
         s.won ? " THE WHOLE WALL RESOLVED -- the night post rides home"
         : s.lost
             ? (s.dead ? " A TOWER LATCHED DEAD -- 'r' resets the wall"
                       : " DAWN BREAKS -- 'r' resets the wall")
             : " tie the seven relays , ignite tower 0 , ride the waves .");
  np_pad(out, np_digest(s));
  while (out.size() < np_frame_bytes)
    np_pad(out, "");
  out.resize(np_frame_bytes);
}
inline bool np_audit_frames(const std::string &frames,
                            uintlen_t expect) noexcept {
  if (frames.size() != expect * np_frame_bytes)
    return false;
  for (uintlen_t f{}; f < expect; ++f) {
    const std::string one = frames.substr(f * np_frame_bytes, np_frame_bytes);
    if (one.compare(0, 7, "\x1b[2J\x1b[H") != 0)
      return false;
    for (uintlen_t p = 7; p < one.size(); ++p)
      if (const uintlen_t b = uintlen_t(static_cast<unsigned char>(one[p]));
          b == 0x1bu || (b < 0x20u && b != uintlen_t('\n')))
        return false;
    for (uintlen_t r{}; r < 24; ++r)
      if (one[7 + r * 81 + 80] != '\n')
        return false;
  }
  return true;
}
inline std::string np_last_digest(const std::string &frames) noexcept {
  if (frames.size() < np_frame_bytes)
    return "";
  const std::string last = frames.substr(frames.size() - np_frame_bytes);
  const uintlen_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  std::string out = last.substr(hit, last.find('\n', hit) - hit);
  while (out.size() && out.back() == ' ')
    out.pop_back();
  return out;
}
} // namespace nightpost_detail
inline tui_app_t make_nightpost_app() noexcept {
  nightpost_detail::np_state_t st{};
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      nightpost_detail::np_apply_key(st, key);
    ++st.tick;
    nightpost_detail::np_render(st, io);
    if (!st.quit)
      return true;
    const std::string b = "NIGHTPOST closed -- the wall sleeps";
    io.replace(7, 80,
               std::string(80, ' ').replace((80 - b.size()) / 2, b.size(), b));
    return false;
  };
  return app;
}
namespace nightpost_detail {
inline int np_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  std::printf("nightpost: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  failed += !ok;
  return ok ? 0 : 1;
}
inline int np_script_fact(const char *script, uintlen_t settle,
                          const char *want, const char *desc, int &t, int &f) {
  tui_app_t app = make_nightpost_app();
  std::string s;
  tui_host_t::run_scripted(app, script, settle, s);
  return np_fact(np_last_digest(s) == want, desc, t, f);
}
inline int run_nightpost_facts() noexcept {
  int total = 0, failed = 0;
  np_script_fact(
      "", 3, "[D] r0 d0 e0 w0 p0 a0 c0 op",
      "the opening : eight dark towers , nothing tied , nothing queued", total,
      failed);
  np_script_fact(
      "thhywf", 0, "[D] r1 d0 e1 w1 p1 a6 c1 op",
      "the tie stays pending ; feeding tower 0 credits + queues tower 1", total,
      failed);
  np_script_fact("llywfhht", 0, "[D] r0 d1 e0 w1 p0 a8 c2 oL",
                 "the death : a tie onto a FED tower latches it unrecoverable",
                 total, failed);
  np_script_fact("ttttttthhhhhhhywfwfwfwfwfwfwfwf", 0,
                 "[D] r8 d0 e7 w8 p0 a31 c7 oW",
                 "THE WIN : tie all seven , ignite , wave+feed down the wall",
                 total, failed);
  np_script_fact("yyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyy", 0,
                 "[D] r0 d0 e0 w0 p1 a46 c0 oL",
                 "the dawn : 46 actions with the wall dark = the loss", total,
                 failed);
  { // the lattice table : nine canonical pairs , hand-derived
    const bool inc[9] = {1, 1, 1, 1, 1, 1, 1, 1, 0};
    const bool trg[9] = {1, 0, 0, 1, 1, 0, 0, 0, 0};
    const bool unr[9] = {0, 0, 0, 0, 0, 0, 1, 1, 0};
    const bool slp[9] = {0, 1, 1, 0, 0, 1, 0, 0, 0};
    bool ok = true;
    for (uintlen_t i{}; i < 9; ++i) {
      const np_space_t s{np_states_e(i / 3), np_states_e(i % 3)};
      ok = ok && s.is_incomplete() == inc[i] && s.is_triggered() == trg[i] &&
           s.is_unrecoverable() == unr[i] && s.is_asleep() == slp[i];
    }
    np_fact(ok,
            "the lattice : {1,2} asleep , {2,1} error-latch , {2,2} resolved",
            total, failed);
  }
  { // determinism + the frame audit + the fresh-app 'q'
    tui_app_t a = make_nightpost_app(), b = make_nightpost_app();
    std::string fa, fb;
    tui_host_t::run_scripted(a, "ttlywfhhtt", 2, fa);
    tui_host_t::run_scripted(b, "ttlywfhhtt", 2, fb);
    np_fact(fa == fb && np_audit_frames(fa, 12),
            "same script twice = byte-identical + the 12-frame audit", total,
            failed);
    tui_app_t app = make_nightpost_app();
    std::string s;
    np_fact(tui_host_t::run_scripted(app, "q", 0, s) == 0 && s.empty(),
            "the fresh 'q' : 0 steps + an EMPTY capture", total, failed);
  }
  std::printf("nightpost facts: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}
inline uint64_t np_next(uint64_t &state) noexcept {
  state = state * 6364136223846793005ULL + 1442695040888963407ULL;
  uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  return z ^ (z >> 31);
}
// THE INDEPENDENT MODEL : the relay protocol on plain arrays , no lib calls .
struct np_model_t {
  uintlen_t mcur[8]{}, mtrg[8]{}, mact[8]{}, mneed[8]{}, mtag[8]{}, mc{}, mw{},
      ma{};
  bool mdead[8]{};
  std::vector<uintlen_t> mcons[8]{}, mmaply{};
  void mreset() noexcept {
    for (uintlen_t i{}; i < np_towers; ++i)
      mcur[i] = 0, mtrg[i] = 1, mact[i] = mneed[i] = mtag[i] = 0,
      mdead[i] = false, mcons[i].clear();
    mmaply.clear(), mc = mw = ma = 0;
  }
  np_model_t() { mreset(); }
  bool mwon() const noexcept {
    for (uintlen_t i{}; i < np_towers; ++i)
      if (mtrg[i] != 2 || mcur[i] != 2)
        return false;
    return true;
  }
  bool mlost() const noexcept {
    for (uintlen_t i{}; i < np_towers; ++i)
      if (mdead[i])
        return true;
    return ma >= np_night;
  }
  void mfire(uintlen_t i) noexcept {
    mtrg[i] = mcur[i], mtag[i] = 1;
    mmaply.push_back(i);
  }
  bool mready(uintlen_t i) const noexcept {
    return mtag[i] == 0 && mtrg[i] > mcur[i] && mact[i] == mneed[i] &&
           (mtrg[i] < 2 || mcur[i] < 2);
  }
  void step(char k) noexcept {
    if (k == 'q')
      return;
    if (k == 'r') {
      mreset();
      return;
    }
    if (mwon() || mlost() || std::string("hltywf").find(k) == std::string::npos)
      return;
    ++ma;
    if (k == 'h' && mc)
      --mc;
    else if (k == 'l' && mc + 1 < np_towers)
      ++mc;
    else if (k == 't' && mc + 1 < np_towers) {
      const uintlen_t p = mc, c = mc + 1;
      if (!mdead[p] && mcur[p] < mcur[c]) { // the consumer 's error latch
        mdead[c] = true;
        mcur[c] = 2;
        mtrg[c] = 1;
      } else if (!mdead[p]) {
        mneed[c]++, mcons[p].push_back(c);
        if (mtag[c] == 0 && mtrg[c] > mcur[c] && mcur[p] >= mtrg[c])
          mact[c]++; // the tie-time credit ( refused on latched towers )
      }
      ++mc;
    } else if (k == 'y') {
      if (!mdead[mc] && mready(mc))
        mfire(mc);
    } else if (k == 'w') {
      ++mw;
      for (uintlen_t i : mmaply)
        if (mtag[i] == 1)
          mtag[i] = 2;
      mmaply.clear();
    } else if (k == 'f') {
      if (mtag[mc] == 2 && !mdead[mc]) {
        mtag[mc] = 0, mcur[mc] = 2, mtrg[mc] = 2, mact[mc] = 0;
        for (uintlen_t c : mcons[mc]) {
          if (mdead[c] || mtrg[c] == 0)
            continue; // latched : the transition is not clean
          ++mact[c];
          if (mready(c))
            mfire(c);
        }
      }
      if (mc + 1 < np_towers)
        ++mc;
    }
  }
  std::string mdigest() const noexcept {
    np_scan_t s{};
    for (uintlen_t i{}; i < np_towers; ++i)
      s.resolved += mtrg[i] == 2 && mcur[i] == 2, s.dead += mdead[i],
          s.edges += mneed[i];
    s.pending = mmaply.size(), s.acts = ma, s.waves = mw, s.cursor = mc;
    s.won = mwon(), s.lost = mlost();
    return np_digest(s);
  }
};
// seeded checks : random scripts through the app vs the model + the
// canonicalize contract over raw pairs .
inline int run_nightpost_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  uint64_t state = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks = 0, fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 350;
  const std::string bag = "lhtywf.r";
  for (uintlen_t round{}; round < rounds; ++round) {
    np_model_t model;
    std::string script;
    for (uintlen_t i{}, len = uintlen_t(8 + np_next(state) % 26); i < len; ++i)
      script += bag[np_next(state) % bag.size()];
    tui_app_t app = make_nightpost_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 3, frames);
    for (char k : script)
      model.step(k);
    for (uintlen_t i{}; i < 3; ++i)
      model.step(0);
    checks += 2;
    fails += np_last_digest(frames) != model.mdigest();
    fails += !np_audit_frames(frames, uintlen_t(script.size() + 3));
  }
  for (uintlen_t round{}; round < 200; ++round) { // the canonicalize contract
    np_space_t s{np_states_e(np_next(state) % 4u),
                 np_states_e(np_next(state) % 4u)};
    const bool was = s.is_unrecoverable();
    s.canonicalize();
    const np_space_t once = s;
    s.canonicalize();
    ++checks;
    if (!(s == once && uintlen_t(s.current) <= 2 && uintlen_t(s.trigger) <= 2 &&
          (was || uintlen_t(s.trigger) >= uintlen_t(s.current))))
      ++fails;
  }
  std::printf("nightpost self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(fails);
}
} // namespace nightpost_detail
inline int run_nightpost() noexcept {
  return nightpost_detail::run_nightpost_facts() |
         nightpost_detail::run_nightpost_selffuzz(350, 0x6e706f737431ULL);
}
} // namespace mjz::graph_ns::test_ns
// THE NORMALIZED MAIN ( the 1b49d0d ask ) : the wrapper calls run_{PATH} .
namespace mjz::graph_ns::test_ns {
inline int
run_test_graph_users_tui_buddy_comp_group_b_usage_nightpost(int argc,
                                                            char **argv) {
  (void)argc;
  (void)argv;
  return nightpost_detail::run_nightpost_facts();
}
} // namespace mjz::graph_ns::test_ns
#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_buddy_comp_group_b_nightpost_FILE_
