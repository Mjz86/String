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
// usage_cascade.hpp -- TUI IDEA COMP / project 2 of agent_a : CASCADE , the
// mountain relay . nine stations ; the masonry ( the north shelf 0>1>2>3>7>8
// and the west stair 0>4>5>6>7 ) plus four cables the player re-points .
// EVERY step re-runs the lib topological wave walk over the live graph .
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_a_cascade_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_a_cascade_FILE_
#include "../../../../toposort_acyclic.hpp"
#include "../../../tui_host.hpp"

namespace mjz::graph_ns::test_ns {
namespace cascade_detail {

using namespace mjz;
using namespace mjz::graph_ns;

inline constexpr uintlen_t ca_n = 9;
inline constexpr uintlen_t ca_cables = 4;
inline constexpr uintlen_t ca_frame_bytes = uintlen_t(7 + 24 * 81);
inline constexpr uintlen_t ca_stone[9][2] = {{0, 1}, {1, 2}, {2, 3}, {3, 7},
                                             {0, 4}, {4, 5}, {5, 6}, {6, 7},
                                             {7, 8}};
inline constexpr uintlen_t ca_tail[ca_cables] = {2, 5, 6, 3};
inline constexpr uintlen_t ca_head[ca_cables][4] = {
    {1, 4, 5, 6}, {1, 2, 8, 6}, {2, 3, 7, 8}, {4, 5, 6, 8}};

inline std::vector<std::vector<uintlen_t>> ca_rows(const uintlen_t *off) noexcept {
  std::vector<std::vector<uintlen_t>> rows(ca_n);
  for (uintlen_t e{}; e < 9; ++e)
    rows[size_t(ca_stone[e][0])].push_back(ca_stone[e][1]);
  for (uintlen_t c{}; c < ca_cables; ++c)
    rows[size_t(ca_tail[c])].push_back(ca_head[c][off[c] & 3]);
  return rows;
}

struct ca_answer_t {
  std::vector<uintlen_t> order{}, wave_of{};
  uintlen_t waves{}, fallen{};
}; // order : fallen stations then -1s ; wave_of : 0 = jammed

// THE LIVE KERNEL : the fresh topological wave walk ( the lib ) over the
// live cable graph -- wave_of [ i ] = the wave station i falls ( 0 = jammed )
inline ca_answer_t ca_sort(const std::vector<std::vector<uintlen_t>> &rows) noexcept {
  const auto forest = make_basic_forest<version_t{}>(rows);
  ca_answer_t ans;
  ans.wave_of.assign(ca_n, 0);
  uintlen_t waveno{};
  auto dummy = [](auto &&...) noexcept -> bool { return false; };
  auto on_entry = [&](uintlen_t i) noexcept -> bool { ans.wave_of[i] = waveno; return false; };
  auto on_wave = [&](uintlen_t w, std::span<const uintlen_t>) noexcept -> bool { waveno = w; return false; };
  auto [order, waves] =
      calculate_acyclic_graph_topological_sort_events<version_t{}>(
          forest, dummy, dummy, on_entry, dummy, dummy, on_wave, dummy);
  ans.order = std::move(order);
  ans.waves = waves;
  for (uintlen_t i{}; i < ca_n; ++i)
    ans.fallen += ans.wave_of[i] != 0;
  return ans;
}

struct ca_state_t {
  uintlen_t off[ca_cables]{0, 2, 0, 3};
  uintlen_t sel{};
  uintlen_t beats{};
  uintlen_t tick{};
  bool quit{false};
  std::string msg{"the mountain is jammed -- re-point the cables"};
  ca_answer_t sort() const noexcept { return ca_sort(ca_rows(off)); }
  char outcome() const noexcept { return sort().fallen == ca_n ? 'W' : 'p'; }
};

inline void ca_load(ca_state_t &st) noexcept { st = ca_state_t{}; }
inline void ca_apply_key(ca_state_t &st, char key) noexcept {
  if (st.quit)
    return;
  if (st.outcome() != 'p' && key != 'r' && key != 'q') {
    st.msg = "the mountain sings -- 'r' resets the relay";
    return;
  }
  switch (key) {
  case 'h':
    st.off[st.sel] = (st.off[st.sel] + 3) & 3;
    st.beats = 0;
    st.msg = "the cable turns one head west";
    return;
  case 'l':
    st.off[st.sel] = (st.off[st.sel] + 1) & 3;
    st.beats = 0;
    st.msg = "the cable turns one head east";
    return;
  case 'j':
    st.sel = (st.sel + ca_cables - 1) % ca_cables;
    st.msg = "the hand takes the next cable down";
    return;
  case 'k':
    st.sel = (st.sel + 1) % ca_cables;
    st.msg = "the hand takes the next cable up";
    return;
  case 'r':
    ca_load(st);
    return;
  case 'q':
    st.quit = true;
    return;
  default:
    st.msg = key == '.' || key == ' ' ? "the beat passes" : "try hl jk r q";
    return;
  }
}

inline void ca_beat(ca_state_t &st) noexcept { ++st.beats; }

inline std::string ca_digest(const ca_state_t &st) noexcept {
  const ca_answer_t a = st.sort();
  std::string out = "[D] c";
  out += char('0' + st.sel);
  out += " o";
  for (uintlen_t c{}; c < ca_cables; ++c)
    out += char('0' + st.off[c]);
  out += std::string(" f") + char('0' + a.fallen) + " w" + char('0' + a.waves) +
         " b" + std::to_string(unsigned(st.beats)) + " o" + st.outcome();
  return out;
}

inline void ca_pad(std::string &out, const std::string &text) noexcept {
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

inline void ca_render(const ca_state_t &st, std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const char pulse[4] = {'|', '/', '-', '\\'};
  std::string title = std::string("CASCADE -- the mountain relay ") + pulse[st.tick % 4];
  ca_pad(out, std::string(80, ' ').replace((80 - title.size()) / 2,
                                           title.size(), title));
  ca_pad(out, "");
  ca_pad(out, " keys: h/l=turn the cable 's head j/k=take a cable r=reset"
              " q=quit");
  const ca_answer_t a = st.sort();
  std::string cables;
  for (uintlen_t c{}; c < ca_cables; ++c)
    cables += std::string(c == st.sel ? "[" : " ") + char('0' + c) + ':' +
              char('0' + ca_tail[c]) + '>' +
              char('0' + ca_head[c][st.off[c] & 3]) +
              (c == st.sel ? "]" : " ");
  ca_pad(out, " cables:" + cables);
  ca_pad(out, " [n] the hand 's cable , t>h = the tail feeds the head");
  std::string nums, fall;
  for (uintlen_t i{}; i < ca_n; ++i) {
    const uintlen_t w = a.wave_of[size_t(i)];
    nums += std::string(" ") + char('0' + i) + " ";
    fall += std::string(" ") + (w ? (w <= st.beats ? char('0' + w) : '.')
                                  : '#') + " ";
  }
  ca_pad(out, " stations:" + nums);
  ca_pad(out, " their fall:" + fall);
  ca_pad(out, " digits = the wave a station falls , . standing , # jammed");
  ca_pad(out, " fallen " + std::to_string(unsigned(a.fallen)) + "/9 | the echo "
              + std::to_string(unsigned(a.waves)) + " waves | beat " +
              std::to_string(unsigned(st.beats)));
  ca_pad(out, " the echo law: a station falls the wave after all its feeders");
  ca_pad(out, " fall ; a loop jams everything downstream -- re-point it .");
  ca_pad(out, " the kernel: calculate_acyclic_graph_topological_sort_events");
  ca_pad(out, " the bare masonry falls in six waves -- the tightest echo .");
  if (st.outcome() == 'W')
    ca_pad(out, " THE MOUNTAIN SINGS -- every station falls ( 'r' resets )");
  else
    ca_pad(out, " note: " + st.msg);
  ca_pad(out, ca_digest(st));
  while (out.size() < ca_frame_bytes)
    ca_pad(out, "");
  out.resize(ca_frame_bytes);
}

inline bool ca_audit(const std::string &fr, uintlen_t want,
                     const char *&why) noexcept {
  why = "";
  if (fr.size() % ca_frame_bytes || fr.size() / ca_frame_bytes != want)
    return why = "not the wanted whole 1951-byte frames", false;
  for (uintlen_t f{}; f < want; ++f) {
    const std::string one = fr.substr(f * ca_frame_bytes, ca_frame_bytes);
    if (one.compare(0, 7, "\x1b[2J\x1b[H"))
      return why = "a frame misses the clear-screen lead", false;
    for (uintlen_t i{7}; i < one.size(); ++i) {
      const unsigned char c = static_cast<unsigned char>(one[i]);
      if (c == 0x1b || (c < 0x20 && c != '\n'))
        return why = "a stray escape or control byte", false;
      if ((i - 7) % 81 == 80 && one[i] != '\n')
        return why = "a line is not 80 visible columns", false;
    }
  }
  return true;
}

inline std::string ca_last_digest(const std::string &fr) noexcept {
  if (fr.size() < ca_frame_bytes)
    return "";
  const std::string last = fr.substr(fr.size() - ca_frame_bytes);
  const uintlen_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  std::string out = last.substr(hit, last.find('\n', hit) - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}

inline uint64_t ca_next(uint64_t &s) noexcept {
  s = s * 6364136223846793005ULL + 1442695040888963407ULL;
  uint64_t z = (s ^ (s >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  return z ^ (z >> 31);
}

} // namespace cascade_detail

// the app face : the closure 's captures ARE the mountain relay .
inline tui_app_t make_cascade_app() noexcept {
  cascade_detail::ca_state_t st{};
  cascade_detail::ca_load(st);
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      cascade_detail::ca_apply_key(st, key);
    ++st.tick;
    cascade_detail::ca_beat(st);
    cascade_detail::ca_render(st, io);
    if (st.quit) {
      const std::string bye = "CASCADE closed -- the mountain rests";
      io.replace(uintlen_t(7), 80,
                 std::string(80, ' ').replace((80 - bye.size()) / 2,
                                              bye.size(), bye));
      return false;
    }
    return true;
  };
  return app;
}

namespace cascade_detail {

inline int ca_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  failed += ok ? 0 : 1;
  std::printf("cascade: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  return ok ? 0 : 1;
}

// the scripted-play helpers : a fresh app per call , the frames back .
inline std::string ca_frames(const std::string &script,
                             uintlen_t settle) noexcept {
  tui_app_t app = make_cascade_app();
  std::string frames;
  tui_host_t::run_scripted(app, script, settle, frames);
  return frames;
}
inline std::string ca_play(const std::string &s, uintlen_t n) noexcept {
  return ca_last_digest(ca_frames(s, n));
}
inline int run_cascade_facts() noexcept {
  using namespace cascade_detail;
  int total = 0;
  int failed = 0;
  { // the jammed opening + the bare masonry + the monotone law
    const ca_answer_t a = ca_sort(ca_rows(ca_state_t{}.off));
    std::vector<std::vector<uintlen_t>> rows(ca_n);
    for (uintlen_t e{}; e < 9; ++e)
      rows[size_t(ca_stone[e][0])].push_back(ca_stone[e][1]);
    const ca_answer_t m = ca_sort(rows);
    const uintlen_t o0[ca_cables] = {0, 0, 0, 3};
    const ca_answer_t x = ca_sort(ca_rows(o0));
    ca_fact(a.fallen == 4 && a.waves == 4 && a.wave_of[0] == 1 &&
                a.wave_of[4] == 2 && a.wave_of[5] == 3 && a.wave_of[6] == 4 &&
                a.wave_of[1] == 0 && a.order[0] == 0 && a.order[4] ==
                    uintlen_t(-1) && m.fallen == 9 && m.waves == 6 &&
                m.wave_of[8] == 6 && x.fallen == 4 && x.waves == 4,
            "the jammed opening ( only 0 4 5 6 fall ) ; the bare masonry ( "
            "all nine , six waves ) ; the monotone law ( extra cables never"
            " unjam )",
            total, failed);
  }
  ca_fact(ca_play("", 1) == "[D] c0 o0203 f4 w4 b1 op",
          "the opening echo: four stations fall in four waves", total, failed);
  ca_fact(ca_play("l", 0) == "[D] c0 o1203 f2 w2 b1 op" &&
              ca_play("h", 0) == "[D] c0 o3203 f4 w3 b1 op",
          "one turn of cable 0 : the 4-road jams the west stair too ( 2"
          " fall ) , the 6-road leaves four standing",
          total, failed);
  ca_fact(ca_play("kklljjl", 0) == "[D] c0 o1223 f9 w8 b1 oW" &&
              ca_frames("kklljjl", 0).find("THE MOUNTAIN SINGS") !=
                  std::string::npos,
          "the fix : cable 2 to the join ( 6>7 ) first , then cable 0 off"
          " the 2>1 cycle ( 2>4 ) -- all nine fall in 8 waves",
          total, failed);
  ca_fact(ca_play("lllkkl", 0) == "[D] c2 o3213 f9 w7 b1 oW",
          "the tight echo : cable 0 to the west stair ( 2>6 ) + cable 2 to"
          " the crossroad ( 6>3 ) -- seven waves flat",
          total, failed);
  ca_fact(ca_play("lllkkllr", 0) == "[D] c0 o0203 f4 w4 b1 op",
          "'r' restores the jammed opening ( one beat in )", total, failed);
  ca_fact(ca_play("lllkklxxxx", 0) == "[D] c2 o3213 f9 w7 b5 oW",
          "the won relay freezes: the extra keys only pass the beats", total,
          failed);
  ca_fact(ca_frames("", 1).find("calculate_acyclic_graph_topological_sort_"
                                "events") != std::string::npos,
          "the kernel 's own name rides every frame", total, failed);
  {
    const char *why = "";
    ca_fact(ca_audit(ca_frames("lkkllhjkrl", 2), 12, why),
            "THE FRAME AUDIT: the 12-frame stream ( 10 keys + 2 settles ) is"
            " clean",
            total, failed);
  }
  ca_fact(ca_frames("lkkla.", 3) == ca_frames("lkkla.", 3) &&
              ca_frames("h", 2) != ca_frames("j", 2),
          "the same script twice is byte-identical ; another key differs",
          total, failed);
  {
    tui_host_t host;
    std::string capture;
    mjz::graph_ns::test_ns::tui_app_t app_lval0_v = make_cascade_app();
    host.run_piped(app_lval0_v, "lq", 30, capture);
    std::string frames;
    mjz::graph_ns::test_ns::tui_app_t app_lval1_v = make_cascade_app();
    const uintlen_t steps = tui_host_t::run_scripted(app_lval1_v, "lq", 0, frames);
    ca_fact(capture.size() >= ca_frame_bytes &&
                capture.find("CASCADE closed") != std::string::npos &&
                steps == 1,
            "the piped face ends in the goodbye frame ; lq quits at step 1",
            total, failed);
  }
  std::printf("cascade facts: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}

// the mini self-fuzz ( >= 500 checks ) : random key scripts vs the cheaply
// recomputed invariants -- the frame audit , the offsets ' bounds , the echo
// law ( waves <= fallen ) , the win law , the byte-identical replay .
inline int run_cascade_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  using namespace cascade_detail;
  uint64_t state = seed ? seed : 0x6ca63616461631ULL;
  uintlen_t checks = 0;
  uintlen_t fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 1000;
  const std::string key_bag = "hjkladr.";
  for (uintlen_t round{}; round < rounds; ++round) {
    std::string script;
    const uintlen_t len = uintlen_t(6 + ca_next(state) % 25);
    for (uintlen_t i{}; i < len; ++i)
      script += key_bag[size_t(ca_next(state) % key_bag.size())];
    const std::string frames = ca_frames(script, 3);
    const std::string dig = ca_last_digest(frames);
    const char *why = "";
    ++checks;
    if (!ca_audit(frames, uintlen_t(script.size() + 3), why))
      ++fails;
    ++checks; // the offsets parse + the echo law + the win law
    const uintlen_t oh = uintlen_t(dig.find('o') + 1);
    bool ok = dig.compare(0, 5, "[D] c") == 0;
    for (uintlen_t c{}; c < ca_cables; ++c)
      ok = ok && dig[size_t(oh + c)] >= '0' && dig[size_t(oh + c)] < '4';
    const uintlen_t fallen = uintlen_t(dig[size_t(dig.find('f') + 1)] - '0');
    const uintlen_t waves = uintlen_t(dig[size_t(dig.find('w') + 1)] - '0');
    ok = ok && fallen <= 9 && waves <= fallen &&
         dig[dig.size() - 1] == (fallen == 9 ? 'W' : 'p');
    if (!ok)
      ++fails;
    ++checks; // determinism : the same script replays byte-identical
    if (ca_frames(script, 3) != frames)
      ++fails;
  }
  std::printf("cascade self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(fails);
}

} // namespace cascade_detail

inline int run_cascade() noexcept {
  return cascade_detail::run_cascade_facts() |
         cascade_detail::run_cascade_selffuzz(600, 0x6ca63616461632ULL);
}

} // namespace mjz::graph_ns::test_ns

// THE NORMALIZED MAIN : the cmake wrapper 's face over the run entry .
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_tui_idea_comp_agent_a_usage_cascade(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return cascade_detail::run_cascade_facts();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_a_cascade_FILE_
