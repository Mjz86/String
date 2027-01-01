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
// usage_spillway.hpp -- AGENT C project 1 : SPILLWAY , the terrace
// cascade song . 16 ponds , 48 candidate channels , the lib toposort
// ( calculate_acyclic_graph_topological_sort_waves ) re-runs every step :
// a pond fills one wave after its slowest feeder , a whirlpool never
// fills . the drill : every pond wet AND the lantern pond [15] singing
// at wave 9 . keys hl jk df g r q .
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_c_spillway_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_c_spillway_FILE_
#include "../../../../toposort_acyclic.hpp"
#include "../../../tui_host.hpp"
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace mjz::graph_ns::test_ns {
namespace spillway_detail {
using namespace mjz;
using namespace mjz::graph_ns;
inline constexpr uintlen_t swl_nodes = 16, swl_chans = 48, swl_lantern = 15;
inline constexpr uintlen_t swl_song = 9;
inline constexpr uintlen_t swl_frame_bytes = uintlen_t(7 + 24 * 81);
inline constexpr uint64_t swl_init_mask = uint64_t(1) << 0 | uint64_t(1) << 2 |
                                          uint64_t(1) << 5 | uint64_t(1) << 8 |
                                          uint64_t(1) << 21;
// the channel table : per pond ( id order ) the slots run right down left up
inline void swl_chan(uintlen_t idx, uintlen_t &u, uintlen_t &v) noexcept {
  uintlen_t k{};
  for (uintlen_t n{}; n < swl_nodes; ++n) {
    const uintlen_t cand[4] = {n + 1, n + 4, n - 1, n - 4};
    const bool ok[4] = {(n & 3u) < 3u, (n >> 2) < 3u, (n & 3u) > 0u,
                        (n >> 2) > 0u};
    for (uintlen_t d{}; d < 4; ++d) {
      if (!ok[d])
        continue;
      if (k == idx) {
        u = n;
        v = cand[d];
        return;
      }
      ++k;
    }
  }
  u = v = 0;
}
inline uintlen_t swl_open_of(uint64_t m) noexcept {
  uintlen_t n{};
  for (uintlen_t i{}; i < swl_chans; ++i)
    n += uintlen_t(((m >> i) & 1) != 0);
  return n;
}
// THE LIVE KERNEL : the fresh kahn-wave toposort over the live CSR .
inline std::vector<uintlen_t> swl_price(uint64_t mask, uintlen_t &waves,
                                        uintlen_t &wet) noexcept {
  std::vector<std::vector<uintlen_t>> rows(swl_nodes);
  for (uintlen_t i{}; i < swl_chans; ++i) {
    if (!((mask >> i) & uint64_t(1)))
      continue;
    uintlen_t u{}, v{};
    swl_chan(i, u, v);
    rows[size_t(u)].push_back(v);
  }
  const traversal_result_t<version_t{}> w =
      calculate_acyclic_graph_topological_sort_waves<version_t{}>(
          make_basic_forest<version_t{}>(rows));
  std::vector<uintlen_t> wo(swl_nodes, 0);
  for (uintlen_t k{}; k < w.node_count(); ++k)
    for (uintlen_t n : w.get_toes_of(k))
      wo[size_t(n)] = k + 1;
  waves = w.node_count();
  wet = 0;
  for (uintlen_t n{}; n < swl_nodes; ++n)
    wet += uintlen_t(wo[size_t(n)] != 0);
  return wo;
}
struct swl_state_t {
  uint64_t mask{swl_init_mask};
  uintlen_t cur{}, tick{};
  bool pane{false}, quit{false};
  std::string msg{"dig the cascade -- the lantern pond must sing at wave 9"};
  char outcome() const noexcept {
    uintlen_t waves{}, wet{};
    const std::vector<uintlen_t> wo = swl_price(mask, waves, wet);
    return wet == swl_nodes && wo[swl_lantern] == swl_song ? 'W' : 'p';
  }
};
inline void swl_load(swl_state_t &st) noexcept { st = swl_state_t{}; }
inline void swl_apply_key(swl_state_t &st, char key) noexcept {
  switch (key) {
  case 'h':
    st.cur = (st.cur + swl_chans - 1) % swl_chans;
    st.msg = "back one";
    return;
  case 'l':
    st.cur = (st.cur + 1) % swl_chans;
    st.msg = "on one";
    return;
  case 'j':
    st.cur = (st.cur + swl_chans - 8) % swl_chans;
    st.msg = "back eight";
    return;
  case 'k':
    st.cur = (st.cur + 8) % swl_chans;
    st.msg = "on eight";
    return;
  case 'd':
  case 'f': {
    const bool open = ((st.mask >> st.cur) & uint64_t(1)) != 0,
               dig = key == 'd';
    if (open == dig) {
      st.msg = open ? "already dug" : "already filled";
      return;
    }
    st.mask = dig ? st.mask | uint64_t(1) << st.cur
                  : st.mask & ~(uint64_t(1) << st.cur);
    st.msg = dig ? "dug -- a new way" : "filled -- another way";
    return;
  }
  case 'g':
    st.pane = !st.pane;
    st.msg = st.pane ? "pane up" : "pane down";
    return;
  case 'r':
    swl_load(st);
    return;
  case 'q':
    st.quit = true;
    return;
  default:
    st.msg = key == '.' || key == ' '
                 ? std::string("the water settles")
                 : std::string("the key '") + key + "' ? try hl jk df g r q";
    return;
  }
}
inline void swl_pad(std::string &out, const std::string &text) noexcept {
  std::string line = text.size() > 80 ? text.substr(0, 80) : text;
  for (char &c : line)
    if (c < 32 || c > 126)
      c = '.';
  line.append(80 - line.size(), ' ');
  out += line;
  out += '\n';
}
inline std::string swl_wave2(uintlen_t w) noexcept {
  if (!w)
    return "x ";
  return w < 10 ? std::string(" ") + char('0' + w)
                : std::to_string(unsigned(w));
}
inline std::string swl_digest_of(uintlen_t cur, uintlen_t open, uintlen_t wet,
                                 uintlen_t waves, uintlen_t lantern,
                                 char o) noexcept {
  std::string d = "[D] k" + std::to_string(unsigned(cur));
  d += " c" + std::to_string(unsigned(open)) + " n" +
       std::to_string(unsigned(wet));
  d += " W" + std::to_string(unsigned(waves)) + " l" +
       std::to_string(unsigned(lantern));
  return d + " x" + std::to_string(unsigned(swl_nodes - wet)) + " o" + o;
}
inline void swl_render(const swl_state_t &st, std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const auto bit = [&st](uintlen_t i) noexcept {
    return ((st.mask >> i) & 1) != 0;
  };
  const char pulse[4] = {'|', '/', '-', '\\'};
  const std::string title =
      std::string("SPILLWAY -- the terrace cascade song ") + pulse[st.tick % 4];
  swl_pad(out, std::string(80, ' ').replace((80 - title.size()) / 2,
                                            title.size(), title));
  swl_pad(out, "");
  swl_pad(out, " keys: h/l=slide j/k=jump d=dig f=fill g=pane r=reset q=quit");
  swl_pad(out,
          " the drill: every pond wet AND the lantern pond [15] at wave 9");
  swl_pad(out, "");
  uintlen_t waves{}, wet{};
  const std::vector<uintlen_t> wo = swl_price(st.mask, waves, wet);
  const uintlen_t lantern = wo[swl_lantern];
  uintlen_t cu{}, cv{};
  swl_chan(st.cur, cu, cv);
  for (uintlen_t r{}; r < 4; ++r) { // the pond grid : the live wave numbers
    std::string row = "  ";
    for (uintlen_t c{}; c < 4; ++c) {
      const uintlen_t n = r * 4 + c, e = uintlen_t(n == cu || n == cv);
      row += std::string(e ? "{ " : "[ ") + swl_wave2(wo[size_t(n)]) +
             (e ? "}  " : "]  ");
    }
    swl_pad(out, row);
  }
  for (uintlen_t g{}; g < 4; ++g) { // the channel board : all 48 channels
    std::string row = std::string("  ch") + char('0' + g) + "  ";
    for (uintlen_t i = g * 12; i < (g + 1) * 12 && i < swl_chans; ++i)
      row += st.cur == i ? (bit(i) ? '*' : 'o') : (bit(i) ? '-' : '.');
    swl_pad(out, row);
  }
  swl_pad(out, " cursor #" + std::to_string(unsigned(st.cur)) + ": pond " +
                   std::to_string(unsigned(cu)) + "->" +
                   std::to_string(unsigned(cv)) +
                   (bit(st.cur) ? " OPEN |" : " dry |") +
                   " board: - open . dry , o / * cursor | open " +
                   std::to_string(unsigned(swl_open_of(st.mask))) +
                   "/48 | wet " + std::to_string(unsigned(wet)) + " | waves " +
                   std::to_string(unsigned(waves)) + " | lantern " +
                   std::to_string(unsigned(lantern)) + "/9 | whirl " +
                   std::to_string(unsigned(swl_nodes - wet)));
  swl_pad(out, std::string(" note: ") + st.msg);
  if (st.pane) {
    std::string t = " pane: waves ";
    for (uintlen_t n{}; n < swl_nodes; ++n)
      t += wo[size_t(n)] ? std::to_string(unsigned(wo[size_t(n)])) + " " : "- ";
    swl_pad(out, t + "( toposort waves )");
  } else {
    swl_pad(out, " the law: a pond fills one wave after its slowest feeder --");
    swl_pad(out, " a whirlpool never fills .");
  }
  if (st.outcome() == 'W')
    swl_pad(out, " THE LANTERN POND SINGS AT WAVE 9 -- the cascade is built");
  else
    swl_pad(out, " the song so far: keep digging .");
  swl_pad(out,
          swl_digest_of(st.cur, swl_open_of(st.mask), wet, waves, lantern,
                        wet == swl_nodes && lantern == swl_song ? 'W' : 'p'));
  while (out.size() < swl_frame_bytes)
    swl_pad(out, "");
  out.resize(swl_frame_bytes);
}
inline bool swl_audit_frames(const std::string &frames, uintlen_t expect,
                             const char *&why) noexcept {
  why = "";
  if (frames.size() % swl_frame_bytes ||
      frames.size() / swl_frame_bytes != expect) {
    why = "the stream is not the expected count of whole 1951-byte frames";
    return false;
  }
  for (uintlen_t f{}; f < expect; ++f) {
    const std::string one = frames.substr(f * swl_frame_bytes, swl_frame_bytes);
    if (one.compare(0, 7, "\x1b[2J\x1b[H")) {
      why = "a broken frame lead";
      return false;
    }
    for (uintlen_t p = 7; p < one.size(); ++p) {
      const uintlen_t b = uintlen_t(static_cast<unsigned char>(one[size_t(p)]));
      if (b == 0x1bu || (b < 0x20u && b != uintlen_t('\n')) ||
          ((p - 7) % 81 == 80 && b != uintlen_t('\n'))) {
        why = "a stray escape , control byte , or ragged line";
        return false;
      }
    }
  }
  return true;
}
inline std::string swl_last_digest(const std::string &frames) noexcept {
  if (frames.size() < swl_frame_bytes)
    return "";
  const std::string last =
      frames.substr(frames.size() - swl_frame_bytes, swl_frame_bytes);
  const uintlen_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  std::string out = last.substr(hit, last.find('\n', hit) - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}
inline uint64_t swl_next(uint64_t &s) noexcept {
  s = s * 6364136223846793005ULL + 1442695040888963407ULL;
  uint64_t z = (s ^ (s >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  return z ^ (z >> 31);
}
} // namespace spillway_detail

// the app face : the closure 's captures ARE the cascade state .
inline tui_app_t make_spillway_app() noexcept {
  spillway_detail::swl_state_t st{};
  spillway_detail::swl_load(st);
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      spillway_detail::swl_apply_key(st, key);
    ++st.tick;
    spillway_detail::swl_render(st, io);
    if (st.quit) {
      const std::string bye = "SPILLWAY closed -- the water rests";
      io.replace(
          uintlen_t(7), 80,
          std::string(80, ' ').replace((80 - bye.size()) / 2, bye.size(), bye));
      return false;
    }
    return true;
  };
  return app;
}
namespace spillway_detail {
// THE INDEPENDENT MODEL : my own layer-peeling kahn ( no lib types ) .
inline std::vector<uintlen_t> swl_peel(uint64_t mask, uintlen_t &waves,
                                       uintlen_t &wet) noexcept {
  std::vector<std::vector<uintlen_t>> adj(swl_nodes);
  std::vector<uintlen_t> indeg(swl_nodes, 0), wo(swl_nodes, 0), q, nxt;
  for (uintlen_t i{}; i < swl_chans; ++i) {
    if (!((mask >> i) & uint64_t(1)))
      continue;
    uintlen_t u{}, v{};
    swl_chan(i, u, v);
    adj[size_t(u)].push_back(v);
    ++indeg[size_t(v)];
  }
  for (uintlen_t n{}; n < swl_nodes; ++n)
    if (!indeg[size_t(n)])
      q.push_back(n);
  for (waves = 0; !q.empty(); q.swap(nxt)) {
    ++waves;
    for (uintlen_t v : q)
      wo[size_t(v)] = waves;
    nxt.clear();
    for (uintlen_t v : q)
      for (uintlen_t w : adj[size_t(v)])
        if (--indeg[size_t(w)] == 0)
          nxt.push_back(w);
  }
  wet = 0;
  for (uintlen_t n{}; n < swl_nodes; ++n)
    wet += uintlen_t(wo[size_t(n)] != 0);
  return wo;
}
inline void swl_model_step(uint64_t &mask, uintlen_t &cur, char key) noexcept {
  switch (key) {
  case 'h':
    cur = (cur + swl_chans - 1) % swl_chans;
    return;
  case 'l':
    cur = (cur + 1) % swl_chans;
    return;
  case 'j':
    cur = (cur + swl_chans - 8) % swl_chans;
    return;
  case 'k':
    cur = (cur + 8) % swl_chans;
    return;
  case 'd':
    mask |= uint64_t(1) << cur;
    return;
  case 'f':
    mask &= ~(uint64_t(1) << cur);
    return;
  case 'r':
    mask = swl_init_mask;
    cur = 0;
    return;
  default:
    return;
  }
}
inline std::string swl_model_digest(uint64_t mask, uintlen_t cur) noexcept {
  uintlen_t waves{}, wet{};
  const std::vector<uintlen_t> wo = swl_peel(mask, waves, wet);
  const uintlen_t lantern = wo[swl_lantern];
  return swl_digest_of(cur, swl_open_of(mask), wet, waves, lantern,
                       wet == swl_nodes && lantern == swl_song ? 'W' : 'p');
}
inline int swl_fact(bool ok, const char *d, int &t, int &f) {
  ++t;
  if (ok) {
    std::printf("spillway: %s ... PASS\n", d);
    return 0;
  }
  ++f;
  std::printf("spillway: %s ... FAIL\n", d);
  return 1;
}
inline int run_spillway_facts() noexcept {
  using namespace spillway_detail;
  int total = 0, failed = 0;
  uintlen_t waves{}, wet{};
  const std::vector<uintlen_t> a = swl_price(swl_init_mask, waves, wet);
  swl_fact(waves == 6 && wet == 16 && a[0] == 1 && a[1] == 2 && a[2] == 3 &&
               a[3] == 4 && a[7] == 5 && a[11] == 6 && a[15] == 1,
           "the starter spine: waves 1..6 , all wet , lantern rain-fed", total,
           failed);
  const std::vector<uintlen_t> b = swl_price(0, waves, wet);
  bool all1 = waves == 1 && wet == 16;
  for (uintlen_t n{}; n < swl_nodes; ++n)
    all1 = all1 && b[size_t(n)] == 1;
  swl_fact(all1, "the dry terrace: sixteen rain pools at wave 1", total,
           failed);
  const uint64_t song = uint64_t(1) << 0 | uint64_t(1) << 2 | uint64_t(1) << 5 |
                        uint64_t(1) << 8 | uint64_t(1) << 21 |
                        uint64_t(1) << 32 | uint64_t(1) << 36 |
                        uint64_t(1) << 43;
  const std::vector<uintlen_t> c = swl_price(song, waves, wet);
  swl_state_t st;
  st.mask = song;
  swl_fact(waves == 9 && wet == 16 && c[10] == 7 && c[14] == 8 && c[15] == 9 &&
               st.outcome() == 'W',
           "the eight-channel snake: the lantern sings at wave 9 ( W )", total,
           failed);
  const std::vector<uintlen_t> d =
      swl_price(uint64_t(1) << 0 | uint64_t(1) << 4, waves, wet);
  swl_fact(wet == 14 && waves == 1 && d[0] == 0 && d[1] == 0 && d[15] == 1,
           "the whirlpool: ponds 0 and 1 never fill", total, failed);
  std::vector<std::vector<uintlen_t>> rows(swl_nodes);
  uintlen_t u{}, v{};
  swl_chan(0, u, v);
  rows[size_t(u)].push_back(v);
  swl_chan(4, u, v);
  rows[size_t(u)].push_back(v);
  const auto [order, wc] =
      calculate_acyclic_graph_topological_sort_components<version_t{}>(
          make_basic_forest<version_t{}>(rows));
  swl_fact(order.size() == swl_nodes && order[14] == uintlen_t(-1) &&
               order[15] == uintlen_t(-1) && wc == 1,
           "the components face: the whirlpool ponds land as -1 leftovers",
           total, failed);
  const std::vector<uintlen_t> e =
      swl_price(uint64_t(1) << 0 | uint64_t(1) << 1 | uint64_t(1) << 3 |
                    uint64_t(1) << 10,
                waves, wet);
  swl_fact(e[5] == 3 && e[1] == 2 && e[4] == 2 && waves == 3,
           "the slowest-feeder law: pond 5 waits for both feeders", total,
           failed);
  tui_app_t app = make_spillway_app();
  std::string fr;
  tui_host_t::run_scripted(app, "ld", 0, fr);
  swl_fact(swl_last_digest(fr) == "[D] k1 c6 n16 W6 l1 x0 op",
           "script ld: digging 0->4 lifts pond 4 to wave 2", total, failed);
  tui_host_t::run_scripted(app, "r", 0, fr);
  swl_fact(swl_last_digest(fr) == "[D] k0 c5 n16 W6 l1 x0 op",
           "'r' restores the opening cascade", total, failed);
  tui_app_t a2 = make_spillway_app(), a3 = make_spillway_app();
  std::string fa, fb;
  tui_host_t::run_scripted(a2, "lkdgfrhlh.", 4, fa);
  tui_host_t::run_scripted(a3, "lkdgfrhlh.", 4, fb);
  const char *why = "";
  swl_fact(fa == fb && swl_audit_frames(fa, 14, why),
           "the 10-key play twice: byte-identical , 14 frames audit clean",
           total, failed);
  tui_host_t host;
  tui_app_t a4 = make_spillway_app();
  std::string cap;
  host.run_piped(a4, "lq", 30, cap);
  swl_fact(cap.size() >= swl_frame_bytes &&
               cap.find("SPILLWAY closed") != std::string::npos &&
               cap.substr(cap.size() - swl_frame_bytes)
                       .compare(0, 7, "\x1b[2J\x1b[H") == 0,
           "the piped face: the capture ends in the whole goodbye frame", total,
           failed);
  std::printf("spillway facts: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}
// >= 500 deterministic seeded checks : the kernel waves vs my own peeling
// kahn + the feeder law over random channel masks , and random key
// scripts replayed through the real app vs the independent model .
inline int run_spillway_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  using namespace spillway_detail;
  uint64_t state = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks = 0, fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 1000;
  for (uintlen_t round{}; round < rounds; ++round) {
    const uintlen_t need = uintlen_t(1 + swl_next(state) % 3 * 3);
    uint64_t mask{};
    for (uintlen_t i{}; i < swl_chans; ++i)
      if (swl_next(state) % 8 < need)
        mask |= uint64_t(1) << i;
    uintlen_t waves{}, wet{}, mw{}, mn{};
    const std::vector<uintlen_t> wo = swl_price(mask, waves, wet);
    const std::vector<uintlen_t> mo = swl_peel(mask, mw, mn);
    ++checks;
    bool ok = waves == mw && wet == mn;
    for (uintlen_t n{}; n < swl_nodes && ok; ++n)
      ok = wo[size_t(n)] == mo[size_t(n)];
    for (uintlen_t i{}; i < swl_chans;
         ++i) { // the feeder law , whirlpool-aware
      uintlen_t mu{}, mv{};
      swl_chan(i, mu, mv);
      if (!((mask >> i) & uint64_t(1)))
        continue;
      const bool dryu = mo[size_t(mu)] == 0, dryv = mo[size_t(mv)] == 0;
      if (dryu ? !dryv : (!dryv && !(mo[size_t(mv)] > mo[size_t(mu)])))
        ok = false;
    }
    if (!ok)
      ++fails;
  }
  const std::string key_bag = "hjkl dfrg.";
  for (uintlen_t round{}; round < 200; ++round) {
    uint64_t mask = swl_init_mask;
    uintlen_t cur{};
    std::string script;
    const uintlen_t len = uintlen_t(6 + swl_next(state) % 25);
    for (uintlen_t idx{}; idx < len; ++idx)
      script += key_bag[size_t(swl_next(state) % key_bag.size())];
    tui_app_t app = make_spillway_app();
    std::string fr;
    tui_host_t::run_scripted(app, script, 3, fr);
    for (char k : script)
      swl_model_step(mask, cur, k);
    ++checks;
    if (swl_last_digest(fr) != swl_model_digest(mask, cur))
      ++fails;
    const char *why = "";
    ++checks;
    if (!swl_audit_frames(fr, uintlen_t(script.size() + 3), why))
      ++fails;
  }
  std::printf("spillway self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(fails);
}
} // namespace spillway_detail

inline int run_spillway() noexcept {
  return spillway_detail::run_spillway_facts() |
         spillway_detail::run_spillway_selffuzz(600, 0x7370696c6c3161ULL);
}
} // namespace mjz::graph_ns::test_ns
// THE NORMALIZED MAIN : run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) --
// the cmake wrapper ( the generated tus/<slug>.cpp ) calls this face .
namespace mjz::graph_ns::test_ns {
inline int
run_test_graph_users_tui_idea_comp_agent_c_usage_spillway(int argc,
                                                          char **argv) {
  (void)argc;
  (void)argv;
  return spillway_detail::run_spillway_facts();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_c_spillway_FILE_
