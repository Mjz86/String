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
// usage_dyeveil.hpp -- AGENT B / project 1 : DYEVEIL , the dyers ' guild
// vat law . the greedy coloring kernel ( color.hpp ) re-seats the eight
// feuding wards EVERY step ; the opening chord feuds 0 1 stand , the
// wind lights 2..7 one a day ; a seal only at the cap ( 12 W , 3 L ) .
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_b_dyeveil_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_b_dyeveil_FILE_
#include "../../../../color.hpp"
#include "../../../tui_host.hpp"
#include <cstdio>
#include <string>
#include <vector>

namespace mjz::graph_ns::test_ns {
namespace dyeveil_detail {

using namespace mjz;
using namespace mjz::graph_ns;

using dv_forest_t = traversal_result_t<version_t{}>;
inline constexpr uintlen_t dv_nodes = 8;
inline constexpr uintlen_t dv_frame_bytes = uintlen_t(7 + 24 * 81);
inline constexpr uintlen_t dv_chord_wind[6] = {2, 3, 4, 5, 6, 7};

// the live guild : one canonical arc a feud ( min->max ) , the builder
// symmetrizes . THE LIVE KERNEL : color_graph_greedy , every step .
inline std::vector<std::vector<uintlen_t>> dv_rows(const bool *ring,
                                                   const bool *chord) noexcept {
  std::vector<std::vector<uintlen_t>> rows(dv_nodes);
  const auto link = [&](uintlen_t i, uintlen_t j) noexcept {
    rows[i < j ? i : j].push_back(i < j ? j : i);
  };
  for (uintlen_t i{}; i < dv_nodes; ++i) {
    if (ring[i])
      link(i, (i + 1) % dv_nodes);
    if (chord[i])
      link(i, (i + 2) % dv_nodes);
  }
  return rows;
}

inline std::pair<std::vector<uintlen_t>, uintlen_t>
dv_price(const bool *ring, const bool *chord) noexcept {
  const dv_forest_t guild =
      make_basic_undirect_forest_from_directed<version_t{}>(
          dv_rows(ring, chord));
  auto [dyes, vats] = color_graph_greedy<version_t{}>(guild);
  return {std::move(dyes), vats};
}

inline std::string dv_digest_of(uintlen_t cursor, uintlen_t cap,
                                uintlen_t feuds, uintlen_t vats, uintlen_t days,
                                uintlen_t streak, uintlen_t tick,
                                char o) noexcept {
  return "[D] c" + std::to_string(unsigned(cursor)) + " k" +
         std::to_string(unsigned(cap)) + " q" +
         std::to_string(unsigned(feuds)) + " V" +
         std::to_string(unsigned(vats)) + " d" +
         std::to_string(unsigned(days)) + " s" +
         std::to_string(unsigned(streak)) + " t" +
         std::to_string(unsigned(tick)) + " o" + std::string(1, o);
}

struct dv_state_t {
  bool ring[8]{true, true, true, true, true, true, true, true};
  bool chord[8]{true, true, false, false, false, false, false, false};
  uintlen_t cursor{}, cap{3}, wind{}, days{}, streak{}, tick{};
  bool pane{false}, quit{false};
  uintlen_t feuds() const noexcept {
    uintlen_t n{};
    for (uintlen_t i{}; i < dv_nodes; ++i)
      n += uintlen_t(ring[i]) + uintlen_t(chord[i]);
    return n;
  }
  char outcome() const noexcept {
    return streak >= 3 ? 'L' : days >= 12 ? 'W' : 'p';
  }
};

inline void dv_load(dv_state_t &st) noexcept { st = dv_state_t{}; }

// the day : the wind lights the next chord feud , the fresh coloring answers .
inline void dv_day(dv_state_t &st) noexcept {
  if (st.outcome() != 'p')
    return;
  if (st.wind < 6)
    st.chord[dv_chord_wind[st.wind++]] = true;
  if (dv_price(st.ring, st.chord).second == st.cap) {
    ++st.days;
    st.streak = 0;
  } else
    ++st.streak;
}

inline void dv_apply_key(dv_state_t &st, char key) noexcept {
  switch (key) {
  case 'h':
  case 'a':
    st.cursor = (st.cursor + dv_nodes - 1) % dv_nodes;
    break;
  case 'l':
  case 'd':
    st.cursor = (st.cursor + 1) % dv_nodes;
    break;
  case 'f':
    st.ring[st.cursor] = !st.ring[st.cursor];
    break;
  case 'c':
    st.chord[st.cursor] = !st.chord[st.cursor];
    break;
  case 'g':
    st.pane = !st.pane;
    break;
  case 'r':
    dv_load(st);
    break;
  case 'q':
    st.quit = true;
    break;
  case 'v': {
    const uintlen_t cyc[4] = {3, 4, 5, 2};
    uintlen_t at{};
    while (cyc[at] != st.cap)
      ++at;
    st.cap = cyc[(at + 1) % 4];
    break;
  }
  default:
    break;
  }
}

inline void dv_pad(std::string &out, const std::string &text) noexcept {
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

inline void dv_render(const dv_state_t &st, std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const char pulse[4] = {'|', '/', '-', '\\'};
  std::string title = "DYEVEIL -- the dyers' guild vat law ";
  title += pulse[st.tick % 4];
  dv_pad(out, std::string(80, ' ').replace((80 - title.size()) / 2,
                                           title.size(), title));
  dv_pad(out, " keys: h/l=ward (a/d) f=ring feud c=chord feud v=cap g=pane "
              "r=reset q=quit");
  const auto [dyes, vats] = dv_price(st.ring, st.chord);
  std::string row = " wards ", rr = " ring  ", cr = " chord ", pn = " pane: ";
  for (uintlen_t i{}; i < dv_nodes; ++i) {
    row += st.cursor == i ? '[' : ' ';
    row += char('0' + i);
    row += char('A' + dyes[i]);
    row += st.cursor == i ? ']' : ' ';
    row += ' ';
    rr += st.ring[i] ? '=' : '.';
    rr += ' ';
    cr += st.chord[i] ? '=' : '.';
    cr += ' ';
    pn += char('A' + dyes[i]);
    pn += ' ';
  }
  dv_pad(out, row);
  dv_pad(out, rr);
  dv_pad(out, cr);
  std::string bar = " vats  [";
  for (uintlen_t k{1}; k <= 5; ++k)
    bar += k <= vats ? char('0' + k) : '.';
  bar += std::string("]  cap ") + char('0' + st.cap) +
         (vats == st.cap ? "  THE LAW HOLDS" : "  BREACH");
  dv_pad(out, bar);
  dv_pad(out, " seals " + std::to_string(unsigned(st.days)) + "/12 | streak " +
                  std::to_string(unsigned(st.streak)) + " | tick " +
                  std::to_string(unsigned(st.tick)) + " | feuds " +
                  std::to_string(unsigned(st.feuds())));
  dv_pad(out, st.wind < 6
                  ? std::string(" the quarrel wind: the next chord is ") +
                        char('0' + dv_chord_wind[st.wind])
                  : std::string(" the quarrel wind has blown out"));
  if (st.pane) {
    dv_pad(out, pn);
    dv_pad(out, " the kernel: color_graph_greedy over the symmetrized CSR");
  }
  if (st.outcome() == 'W')
    dv_pad(out, " THE GUILD SEATED -- 12 seal days , the vats hold");
  else if (st.outcome() == 'L')
    dv_pad(out, " THE GUILD DISSOLVES -- 3 breach days , 'r' resets");
  else
    dv_pad(out, " note: hold the vats at the cap -- a chord lights each day");
  dv_pad(out, dv_digest_of(st.cursor, st.cap, st.feuds(), vats, st.days,
                           st.streak, st.tick, st.outcome()));
  while (out.size() < dv_frame_bytes)
    dv_pad(out, "");
  out.resize(dv_frame_bytes);
}

inline bool dv_audit_frames(const std::string &frames, uintlen_t expect_count,
                            const char *&why) noexcept {
  why = "";
  if (frames.size() % dv_frame_bytes != 0 ||
      frames.size() / dv_frame_bytes != expect_count) {
    why = "bad frame count";
    return false;
  }
  for (uintlen_t frame = 0; frame < expect_count; ++frame) {
    const std::string one =
        frames.substr(uintlen_t(frame) * dv_frame_bytes, dv_frame_bytes);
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

inline std::string dv_last_digest(const std::string &frames) noexcept {
  if (frames.size() < dv_frame_bytes)
    return "";
  const std::string last =
      frames.substr(frames.size() - dv_frame_bytes, dv_frame_bytes);
  const uintlen_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  std::string out = last.substr(hit, last.find('\n', hit) - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}

inline uint64_t dv_next(uint64_t &state) noexcept {
  constexpr uint64_t mul = 6364136223846793005ULL, add = 1442695040888963407ULL;
  state = state * mul + add;
  uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  return z ^ (z >> 31);
}

// THE INDEPENDENT MODEL : the guild re-derived with the author 's own
// greedy seating ( no lib types , no lib calls ) .
struct dv_model_t {
  static constexpr uint64_t mwind[6] = {2, 3, 4, 5, 6, 7};
  bool mring[8]{true, true, true, true, true, true, true, true};
  bool mchord[8]{true, true, false, false, false, false, false, false};
  uintlen_t cursor{}, cap{3}, wind{}, days{}, streak{}, tick{};
  static uintlen_t m_vats(const bool *ring, const bool *chord) noexcept {
    bool adj[8][8] = {};
    for (uintlen_t i{}; i < 8; ++i) {
      if (ring[i])
        adj[i][(i + 1) % 8] = adj[(i + 1) % 8][i] = true;
      if (chord[i])
        adj[i][(i + 2) % 8] = adj[(i + 2) % 8][i] = true;
    }
    uintlen_t col[8]{}, count{};
    for (uintlen_t i{}; i < 8; ++i) {
      bool used[9]{};
      for (uintlen_t j{}; j < i; ++j)
        if (adj[i][j])
          used[col[j]] = true;
      uintlen_t c{};
      while (used[c])
        ++c;
      col[i] = c;
      if (c + 1 > count)
        count = c + 1;
    }
    return count;
  }
  uintlen_t m_feuds() const noexcept {
    uintlen_t n{};
    for (uintlen_t i{}; i < 8; ++i)
      n += uintlen_t(mring[i]) + uintlen_t(mchord[i]);
    return n;
  }
  char outcome() const noexcept {
    return streak >= 3 ? 'L' : days >= 12 ? 'W' : 'p';
  }
  void step(char k) noexcept {
    switch (k) {
    case 'h':
    case 'a':
      cursor = (cursor + 7) % 8;
      break;
    case 'l':
    case 'd':
      cursor = (cursor + 1) % 8;
      break;
    case 'f':
      mring[cursor] = !mring[cursor];
      break;
    case 'c':
      mchord[cursor] = !mchord[cursor];
      break;
    case 'r':
      *this = dv_model_t{};
      break;
    case 'v': {
      const uintlen_t cyc[4] = {3, 4, 5, 2};
      uintlen_t at{};
      while (cyc[at] != cap)
        ++at;
      cap = cyc[(at + 1) % 4];
      break;
    }
    default:
      break;
    }
    if (outcome() == 'p') {
      if (wind < 6)
        mchord[mwind[wind++]] = true;
      if (m_vats(mring, mchord) == cap) {
        ++days;
        streak = 0;
      } else
        ++streak;
    }
    ++tick;
  }
  std::string digest() const noexcept {
    return dv_digest_of(cursor, cap, m_feuds(), m_vats(mring, mchord), days,
                        streak, tick, outcome());
  }
};

} // namespace dyeveil_detail

// the app face : the closure 's captures ARE the guild state .
inline tui_app_t make_dyeveil_app() noexcept {
  dyeveil_detail::dv_state_t st{};
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      dyeveil_detail::dv_apply_key(st, key);
    ++st.tick;
    dyeveil_detail::dv_day(st);
    dyeveil_detail::dv_render(st, io);
    if (st.quit) {
      const std::string bye = "DYEVEIL closed -- the vats rest";
      io.replace(
          uintlen_t(7), 80,
          std::string(80, ' ').replace((80 - bye.size()) / 2, bye.size(), bye));
      return false;
    }
    return true;
  };
  return app;
}

namespace dyeveil_detail {

inline int dv_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  if (!ok)
    ++failed;
  std::printf("dyeveil: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  return ok ? 0 : 1;
}

inline int run_dyeveil_facts() noexcept {
  using namespace dyeveil_detail;
  int total = 0, failed = 0;
  const bool ring8[8] = {true, true, true, true, true, true, true, true};
  const bool zero[8] = {};
  const auto pin = [&](const char *script, const char *want, const char *banner,
                       const char *desc) noexcept {
    tui_app_t app = make_dyeveil_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 0, frames);
    const std::string last =
        frames.substr(frames.size() - dv_frame_bytes, dv_frame_bytes);
    dv_fact(dv_last_digest(frames) == want &&
                (!banner || last.find(banner) != std::string::npos),
            desc, total, failed);
  };
  {
    bool chord[8] = {};
    chord[0] = chord[1] = true;
    const auto [dyes, vats] = dv_price(ring8, chord);
    const auto [rd, rv] = dv_price(ring8, zero);
    const auto [nd, nv] = dv_price(zero, zero);
    const uintlen_t want[8] = {0, 1, 2, 0, 1, 0, 1, 2};
    bool ok = vats == 3 && rv == 2 && nv == 1;
    for (uintlen_t i{}; i < dv_nodes; ++i)
      ok = ok && dyes[i] == want[i] && rd[i] == i % 2 && nd[i] == 0;
    dv_fact(ok,
            "the pinned seatings: the load 3 vats ( A B C A B A B C ) , the"
            " bare ring 2 ( alternating ) , no feuds 1 ( all vat A )",
            total, failed);
  }
  pin(".", "[D] c0 k3 q11 V3 d1 s0 t1 op", nullptr,
      "one idle day: the wind lights chord 2 , 3 vats hold the cap");
  pin(".....", "[D] c0 k3 q15 V4 d4 s1 t5 op", nullptr,
      "five idle days: chord 6 breaches the cap ( 4 vats , streak 1 )");
  pin(".......", "[D] c0 k3 q16 V5 d4 s3 t7 oL", "THE GUILD DISSOLVES",
      "seven idle days: 3 breach days dissolve the guild ( L )");
  pin("....vv......", "[D] c0 k5 q16 V5 d12 s0 t12 oW", "THE GUILD SEATED",
      "the 12-key win script: ride cap 3 , raise the cap twice ( W )");
  pin("f.", "[D] c0 k3 q11 V3 d2 s0 t2 op", nullptr,
      "settle ring feud 0: the seating shifts but 3 vats still hold");
  pin("llcf.r", "[D] c0 k3 q11 V3 d1 s0 t1 op", nullptr,
      "'r' after five keys restores the opening day");
  {
    tui_app_t a = make_dyeveil_app(), b = make_dyeveil_app();
    std::string fa, fb;
    tui_host_t::run_scripted(a, "ffccllvg..", 3, fa);
    tui_host_t::run_scripted(b, "ffccllvg..", 3, fb);
    const std::string last =
        fa.substr(fa.size() - dv_frame_bytes, dv_frame_bytes);
    const char *why = "";
    dv_fact(fa == fb,
            "determinism: the same 10-key script twice is byte-identical",
            total, failed);
    dv_fact(
        dv_audit_frames(fa, 13, why) &&
            last.find("color_graph_greedy") != std::string::npos,
        "THE FRAME AUDIT: the 13-frame stream ( 10 keys + 3 settles ) audits"
        " clean and carries the kernel 's own name",
        total, failed);
  }
  {
    tui_host_t host;
    tui_app_t app = make_dyeveil_app();
    std::string capture;
    host.run_piped(app, "lq", 30, capture);
    tui_app_t app2 = make_dyeveil_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app2, "lq", 0, frames);
    dv_fact(capture.size() >= dv_frame_bytes &&
                capture.substr(capture.size() - dv_frame_bytes)
                        .compare(0, 7, "\x1b[2J\x1b[H") == 0 &&
                capture.find("DYEVEIL closed") != std::string::npos &&
                steps == 1,
            "the piped face ends in the whole goodbye frame , 'q' quits on lq",
            total, failed);
  }
  std::printf("dyeveil facts: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}

// >= 500 deterministic seeded checks : random key scripts through the
// real app ( the kernel re-runs every step ) vs the independent model .
inline int run_dyeveil_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  using namespace dyeveil_detail;
  uint64_t state = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks = 0, fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 300;
  const std::string bag = "hlfcvgr.d";
  for (uintlen_t round{}; round < rounds; ++round) {
    dv_model_t model;
    std::string script;
    const uintlen_t len = uintlen_t(6 + dv_next(state) % 25);
    for (uintlen_t idx = 0; idx < len; ++idx)
      script += bag[uintlen_t(dv_next(state) % bag.size())];
    tui_app_t app = make_dyeveil_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 3, frames);
    for (char k : script)
      model.step(k);
    for (uintlen_t i{}; i < 3; ++i)
      model.step(0);
    ++checks;
    if (dv_last_digest(frames) != model.digest())
      ++fails;
    const char *why = "";
    ++checks;
    if (!dv_audit_frames(frames, uintlen_t(script.size() + 3), why))
      ++fails;
  }
  std::printf("dyeveil self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(fails);
}

} // namespace dyeveil_detail

inline int run_dyeveil() noexcept {
  return dyeveil_detail::run_dyeveil_facts() |
         dyeveil_detail::run_dyeveil_selffuzz(300, 0x647965766531ULL);
}

} // namespace mjz::graph_ns::test_ns

// THE NORMALIZED MAIN : run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) .
namespace mjz::graph_ns::test_ns {
inline int
run_test_graph_users_tui_idea_comp_agent_b_usage_dyeveil(int argc,
                                                         char **argv) {
  (void)argc;
  (void)argv;
  return dyeveil_detail::run_dyeveil_facts();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_b_dyeveil_FILE_
