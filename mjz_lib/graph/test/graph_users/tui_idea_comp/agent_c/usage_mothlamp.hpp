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
// usage_mothlamp.hpp -- AGENT C project 3 : MOTHLAMP , the hedge-run of
// the pollen moth . an 8x8 night garden , six shrines , and the lib
// breadth-first search ( calculate_breadth_first_levels_and_parent )
// re-runs from the lamp every step : the level field pulls the moth one
// ring down a beat . the drill : every shrine sipped before the lamp .
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_c_mothlamp_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_c_mothlamp_FILE_
#include "../../../../search_breadth_first.hpp"
#include "../../../tui_host.hpp"
#include <array>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
namespace mjz::graph_ns::test_ns {
namespace mothlamp_detail {
using namespace mjz;
using namespace mjz::graph_ns;
inline constexpr uintlen_t ml_cells = 64, ml_lamp = 0, ml_beatcap = 72;
inline constexpr uintlen_t ml_frame_bytes = uintlen_t(7 + 24 * 81);
inline void ml_rows(uint64_t hedge,
                    std::vector<std::vector<uintlen_t>> &rows) noexcept {
  rows.assign(ml_cells, {});
  for (uintlen_t u{}; u < ml_cells; ++u) {
    if ((hedge >> u) & uint64_t(1))
      continue;
    const uintlen_t r = u >> 3, c = u & uintlen_t(7);
    const uintlen_t cand[4] = {u - 8, u + 8, u - 1, u + 1};
    const bool ok[4] = {r > 0, r < 7, c > 0, c < 7};
    for (uintlen_t d{}; d < 4; ++d)
      if (ok[d] && !((hedge >> cand[d]) & uint64_t(1)))
        rows[size_t(u)].push_back(cand[d]);
  }
}
// THE LIVE KERNEL : the fresh breadth-first level field from the lamp .
struct ml_scan_t {
  std::vector<uintlen_t> level{}, order{}, parent{};
  uintlen_t maxlvl{}, seen{};
};
inline ml_scan_t ml_scan(uint64_t hedge) noexcept {
  std::vector<std::vector<uintlen_t>> rows;
  ml_rows(hedge, rows);
  traversal_result_t<version_t{}> forest = make_basic_forest<version_t{}>(rows);
  ml_scan_t s;
  s.level.assign(ml_cells, 0);
  s.order.assign(ml_cells, 0);
  s.parent.assign(ml_cells, 0);
  const auto dummy = [](auto &&...) noexcept {};
  const std::array<uintlen_t, 1> entry{uintlen_t(ml_lamp)};
  const auto [mx, seen] =
      calculate_breadth_first_levels_and_parent<version_t{}>(
          s.level, s.order, s.parent, forest, entry, dummy, dummy, dummy);
  s.maxlvl = mx;
  s.seen = seen;
  return s;
}
inline uintlen_t ml_hedgecount(uint64_t h) noexcept {
  uintlen_t n{};
  for (uintlen_t i{}; i < ml_cells; ++i)
    n += uintlen_t(((h >> i) & 1) != 0);
  return n;
}
inline uintlen_t ml_gotcount(const bool got[6]) noexcept {
  uintlen_t n{};
  for (uintlen_t i = 0; i < 6; ++i)
    n += uintlen_t(got[i]);
  return n;
}
inline char ml_outcome(uintlen_t moth, uintlen_t beats, uintlen_t gc) noexcept {
  if (moth == ml_lamp)
    return gc == 6 ? 'W' : 'L';
  return beats >= ml_beatcap ? 'L' : 'p';
}
// the descent rule : one ring down the given level field , ties low id .
inline uintlen_t ml_descend(uintlen_t moth,
                            const std::vector<uintlen_t> &lvl) noexcept {
  const uintlen_t own = lvl[size_t(moth)];
  if (own <= 1)
    return moth;
  const uintlen_t r = moth >> 3, c = moth & uintlen_t(7);
  const uintlen_t cand[4] = {moth - 8, moth + 8, moth - 1, moth + 1};
  const bool ok[4] = {r > 0, r < 7, c > 0, c < 7};
  uintlen_t best = uintlen_t(-1);
  for (uintlen_t d{}; d < 4; ++d)
    if (ok[d] && lvl[size_t(cand[d])] == own - 1 &&
        (best == uintlen_t(-1) || cand[d] < best))
      best = cand[d];
  return best == uintlen_t(-1) ? moth : best;
}
struct ml_state_t {
  uint64_t hedge{};
  uintlen_t moth{63}, beats{}, cur_r{}, cur_c{}, tick{};
  uintlen_t shrine[6]{45, 27, 50, 20, 33, 13};
  bool got[6]{}, pane{false}, quit{false};
  std::string msg{"hedge the run -- the moth must sip every shrine"};
};
inline void ml_load(ml_state_t &st) noexcept { st = ml_state_t{}; }
// the beat : the moth rides the fresh level field one ring down .
inline void ml_beat(ml_state_t &st) noexcept {
  if (ml_outcome(st.moth, st.beats, ml_gotcount(st.got)) != 'p')
    return;
  ++st.beats;
  st.moth = ml_descend(st.moth, ml_scan(st.hedge).level);
  for (uintlen_t i{}; i < 6; ++i)
    if (st.shrine[i] == st.moth)
      st.got[i] = true;
}
inline void ml_apply_key(ml_state_t &st, char key) noexcept {
  switch (key) {
  case 'h':
    if (st.cur_c) {
      --st.cur_c;
      st.msg = "west";
    } else
      st.msg = "the west wall";
    return;
  case 'l':
    if (st.cur_c < 7) {
      ++st.cur_c;
      st.msg = "east";
    } else
      st.msg = "the east wall";
    return;
  case 'k':
    if (st.cur_r) {
      --st.cur_r;
      st.msg = "north";
    } else
      st.msg = "the north wall";
    return;
  case 'j':
    if (st.cur_r < 7) {
      ++st.cur_r;
      st.msg = "south";
    } else
      st.msg = "the south wall";
    return;
  case 't': {
    const uintlen_t cell = st.cur_r * 8 + st.cur_c;
    if (cell == st.moth) {
      st.msg = "no hedge on the moth";
      return;
    }
    if (cell == ml_lamp) {
      st.msg = "no hedge on the lamp";
      return;
    }
    st.hedge ^= uint64_t(1) << cell;
    st.msg =
        ((st.hedge >> cell) & uint64_t(1)) ? "a hedge grows" : "a hedge falls";
    return;
  }
  case 'g':
    st.pane = !st.pane;
    st.msg = st.pane ? "pane up" : "pane down";
    return;
  case 'r':
    ml_load(st);
    return;
  case 'q':
    st.quit = true;
    return;
  default:
    st.msg = key == '.' || key == ' '
                 ? std::string("the moth beats on")
                 : std::string("the key '") + key + "' ? try hjkl t g r q";
    return;
  }
}
inline void ml_pad(std::string &out, const std::string &text) noexcept {
  std::string line = text.size() > 80 ? text.substr(0, 80) : text;
  for (char &c : line)
    if (c < 32 || c > 126)
      c = '.';
  line.append(80 - line.size(), ' ');
  out += line;
  out += '\n';
}
inline std::string ml_digest_of(uintlen_t moth, uintlen_t beats,
                                uintlen_t shrines, uintlen_t hedges,
                                char o) noexcept {
  std::string d = "[D] m" + std::to_string(unsigned(moth));
  d += " b" + std::to_string(unsigned(beats)) + " s" +
       std::to_string(unsigned(shrines));
  return d + " h" + std::to_string(unsigned(hedges)) + " o" + o;
}
inline void ml_render(const ml_state_t &st, std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const char pulse[4] = {'|', '/', '-', '\\'};
  const std::string title =
      std::string("MOTHLAMP -- the hedge-run of the pollen moth ") +
      pulse[st.tick % 4];
  ml_pad(out, std::string(80, ' ').replace((80 - title.size()) / 2,
                                           title.size(), title));
  ml_pad(out, "");
  ml_pad(out, " keys: hjkl=hedge cursor t=toggle hedge g=pane r=reset q=quit");
  ml_pad(out,
         " the drill: sip all six shrines * before the lamp L ( m = moth )");
  const ml_scan_t s = ml_scan(st.hedge);
  const uintlen_t gc = ml_gotcount(st.got);
  for (uintlen_t r{}; r < 8; ++r) { // the night garden : the live level field
    std::string row;
    for (uintlen_t c{}; c < 8; ++c) {
      const uintlen_t cell = r * 8 + c;
      if ((st.hedge >> cell) & uint64_t(1)) {
        row += "##########";
        continue;
      }
      const uintlen_t lv = s.level[size_t(cell)];
      char shr = ' ';
      for (uintlen_t i{}; i < 6; ++i)
        if (st.shrine[i] == cell)
          shr = st.got[i] ? 'o' : '*';
      row += "[";
      row += lv ? (lv - 1 < 10 ? std::string("0") + char('0' + lv - 1)
                               : std::to_string(unsigned(lv - 1)))
                : std::string("??");
      row += std::string("] ") +
             (cell == st.moth ? 'm' : (cell == ml_lamp ? 'L' : ' ')) + shr +
             ' ' + (cell == st.cur_r * 8 + st.cur_c ? "<<" : "  ");
    }
    ml_pad(out, row);
  }
  ml_pad(out,
         " moth (" + std::to_string(unsigned(st.moth / 8)) + "," +
             std::to_string(unsigned(st.moth % 8)) + ") lvl " +
             std::to_string(unsigned(
                 s.level[size_t(st.moth)] ? s.level[size_t(st.moth)] - 1 : 0)) +
             " | beats " + std::to_string(unsigned(st.beats)) +
             "/72 | shrines " + std::to_string(unsigned(gc)) + "/6 | hedges " +
             std::to_string(unsigned(ml_hedgecount(st.hedge))) + " | cursor (" +
             std::to_string(unsigned(st.cur_r)) + "," +
             std::to_string(unsigned(st.cur_c)) + ")");
  ml_pad(out, std::string(" note: ") + st.msg);
  if (st.pane) {
    const uintlen_t r = st.moth >> 3;
    std::string t = " pane: levels row " + std::string(1, char('0' + r)) + " :";
    for (uintlen_t c{}; c < 8; ++c)
      t += s.level[size_t(r * 8 + c)]
               ? std::string(" ") +
                     char('0' + (s.level[size_t(r * 8 + c)] - 1) % 10)
               : " ?";
    ml_pad(out, t + " ( breadth-first )");
  } else
    ml_pad(out, " the law: the lamp's breadth-first field pulls the moth one "
                "ring a beat");
  const char o = ml_outcome(st.moth, st.beats, gc);
  if (o == 'W')
    ml_pad(out, " THE MOTH DRINKS THE LANTERN LIGHT -- every shrine sipped");
  else if (o == 'L')
    ml_pad(out, " THE NIGHT FAILS -- the moth rests , the shrines stay dark");
  else
    ml_pad(out, " keep hedging -- the field re-runs every beat .");
  ml_pad(out, ml_digest_of(st.moth, st.beats, gc, ml_hedgecount(st.hedge), o));
  while (out.size() < ml_frame_bytes)
    ml_pad(out, "");
  out.resize(ml_frame_bytes);
}
inline bool ml_audit_frames(const std::string &frames, uintlen_t expect,
                            const char *&why) noexcept {
  why = "";
  if (frames.size() % ml_frame_bytes ||
      frames.size() / ml_frame_bytes != expect) {
    why = "the stream is not the expected count of whole 1951-byte frames";
    return false;
  }
  for (uintlen_t f{}; f < expect; ++f) {
    const std::string one = frames.substr(f * ml_frame_bytes, ml_frame_bytes);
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
inline std::string ml_last_digest(const std::string &frames) noexcept {
  if (frames.size() < ml_frame_bytes)
    return "";
  const std::string last =
      frames.substr(frames.size() - ml_frame_bytes, ml_frame_bytes);
  const uintlen_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  std::string out = last.substr(hit, last.find('\n', hit) - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}
inline uint64_t ml_next(uint64_t &s) noexcept {
  s = s * 6364136223846793005ULL + 1442695040888963407ULL;
  uint64_t z = (s ^ (s >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  return z ^ (z >> 31);
}
} // namespace mothlamp_detail

// the app face : the closure 's captures ARE the garden state .
inline tui_app_t make_mothlamp_app() noexcept {
  mothlamp_detail::ml_state_t st{};
  mothlamp_detail::ml_load(st);
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      mothlamp_detail::ml_apply_key(st, key);
    ++st.tick;
    mothlamp_detail::ml_beat(st);
    mothlamp_detail::ml_render(st, io);
    if (st.quit) {
      const std::string bye = "MOTHLAMP closed -- the night is still";
      io.replace(
          uintlen_t(7), 80,
          std::string(80, ' ').replace((80 - bye.size()) / 2, bye.size(), bye));
      return false;
    }
    return true;
  };
  return app;
}
namespace mothlamp_detail {
// THE INDEPENDENT MODEL : my own queue bfs + the shared descent rule .
inline std::vector<uintlen_t> ml_model_levels(uint64_t hedge) noexcept {
  std::vector<uintlen_t> lvl(ml_cells, 0), q;
  if (!((hedge >> ml_lamp) & uint64_t(1))) {
    lvl[0] = 1;
    q.push_back(0);
  }
  for (uintlen_t head{}; head < q.size(); ++head) {
    const uintlen_t u = q[head], r = u >> 3, c = u & uintlen_t(7);
    const uintlen_t cand[4] = {u - 8, u + 8, u - 1, u + 1};
    const bool ok[4] = {r > 0, r < 7, c > 0, c < 7};
    for (uintlen_t d{}; d < 4; ++d)
      if (ok[d] && !lvl[size_t(cand[d])] &&
          !((hedge >> cand[d]) & uint64_t(1))) {
        lvl[size_t(cand[d])] = lvl[size_t(u)] + 1;
        q.push_back(cand[d]);
      }
  }
  return lvl;
}
struct ml_model_t {
  uint64_t hedge{};
  uintlen_t moth{63}, beats{}, cur_r{}, cur_c{};
  uintlen_t shrine[6]{45, 27, 50, 20, 33, 13};
  bool got[6]{};
  void step(char k) noexcept {
    if (k == 'h') {
      if (cur_c)
        --cur_c;
    } else if (k == 'l') {
      if (cur_c < 7)
        ++cur_c;
    } else if (k == 'k') {
      if (cur_r)
        --cur_r;
    } else if (k == 'j') {
      if (cur_r < 7)
        ++cur_r;
    } else if (k == 't') {
      const uintlen_t cell = cur_r * 8 + cur_c;
      if (cell != moth && cell != ml_lamp)
        hedge ^= uint64_t(1) << cell;
    } else if (k == 'r') {
      hedge = 0;
      moth = 63;
      beats = 0;
      cur_r = 0;
      cur_c = 0;
      for (uintlen_t i{}; i < 6; ++i)
        got[i] = false;
    }
    if (ml_outcome(moth, beats, ml_gotcount(got)) != 'p')
      return;
    ++beats;
    moth = ml_descend(moth, ml_model_levels(hedge));
    for (uintlen_t i{}; i < 6; ++i)
      if (shrine[i] == moth)
        got[i] = true;
  }
  std::string digest() const noexcept {
    const uintlen_t gc = ml_gotcount(got);
    return ml_digest_of(moth, beats, gc, ml_hedgecount(hedge),
                        ml_outcome(moth, beats, gc));
  }
};
inline int ml_fact(bool ok, const char *d, int &t, int &f) {
  ++t;
  if (ok) {
    std::printf("mothlamp: %s ... PASS\n", d);
    return 0;
  }
  ++f;
  std::printf("mothlamp: %s ... FAIL\n", d);
  return 1;
}
inline int run_mothlamp_facts() noexcept {
  using namespace mothlamp_detail;
  int total = 0, failed = 0;
  const ml_scan_t s0 = ml_scan(0);
  ml_fact(s0.level[63] == 15 && s0.level[0] == 1 && s0.level[22] == 9 &&
              s0.maxlvl == 15 && s0.seen == 64 && s0.parent[0] == uintlen_t(-1),
          "the open garden: the level field is the manhattan distance ( 14 at "
          "the far corner )",
          total, failed);
  uint64_t open = 0;
  const uintlen_t corr[15] = {0,  8,  16, 24, 32, 40, 48, 56,
                              57, 58, 59, 60, 61, 62, 63};
  for (uintlen_t c : corr)
    open |= uint64_t(1) << c;
  const ml_scan_t sc = ml_scan(~open);
  ml_fact(sc.level[63] == 15 && sc.level[56] == 8 && sc.seen == 15 &&
              sc.parent[63] == 62 && sc.parent[8] == 0,
          "the L-corridor: only column 0 and row 7 open , parents walk the "
          "corridor",
          total, failed);
  const ml_scan_t sw = ml_scan((uint64_t(1) << 55) | (uint64_t(1) << 62));
  ml_fact(sw.level[63] == 0 && sw.seen == 61,
          "the walled moth: hedges at (6,7) and (7,6) strand the corner", total,
          failed);
  tui_app_t app = make_mothlamp_app();
  std::string fr;
  tui_host_t::run_scripted(app, "", 16, fr);
  ml_fact(ml_last_digest(fr) == "[D] m0 b14 s0 h0 oL" &&
              fr.find("THE NIGHT FAILS") != std::string::npos,
          "the untouched run: the moth beelines to the lamp in 14 beats ( L )",
          total, failed);
  tui_app_t app2 = make_mothlamp_app();
  tui_host_t::run_scripted(app2, "t", 0, fr);
  ml_fact(ml_last_digest(fr) == "[D] m55 b1 s0 h0 op",
          "a hedge on the lamp is refused -- the moth still flies", total,
          failed);
  tui_app_t app3 = make_mothlamp_app();
  tui_host_t::run_scripted(app3, "jtlkt", 8, fr);
  ml_fact(ml_last_digest(fr) == "[D] m31 b13 s0 h2 op",
          "the sealed lamp: door hedges at (0,1) and (1,0) freeze the moth at "
          "(3,7)",
          total, failed);
  ml_state_t st;
  const uintlen_t path[6] = {39, 31, 15, 6, 5, 3};
  for (uintlen_t i{}; i < 6; ++i)
    st.shrine[i] = path[i];
  for (uintlen_t i{}; i < 20; ++i)
    ml_beat(st);
  std::string buf;
  ml_render(st, buf);
  ml_fact(st.moth == 0 && st.beats == 14 && ml_gotcount(st.got) == 6 &&
              buf.find("THE MOTH DRINKS") != std::string::npos,
          "THE WIN: shrines on the beeline -- all six sipped , the light at "
          "beat 14",
          total, failed);
  tui_app_t app4 = make_mothlamp_app();
  tui_host_t::run_scripted(app4, "g", 0, fr);
  ml_fact(fr.find("pane: levels row") != std::string::npos &&
              ml_last_digest(fr) == "[D] m55 b1 s0 h0 op",
          "a single 'g' lifts the level pane ( the kernel 's own row )", total,
          failed);
  tui_app_t a2 = make_mothlamp_app(), a3 = make_mothlamp_app();
  std::string fa, fb;
  tui_host_t::run_scripted(a2, "hjtthlkgr.", 4, fa);
  tui_host_t::run_scripted(a3, "hjtthlkgr.", 4, fb);
  const char *why = "";
  ml_fact(fa == fb && ml_audit_frames(fa, 14, why),
          "the 10-key play twice: byte-identical , 14 frames audit clean",
          total, failed);
  tui_app_t app5 = make_mothlamp_app();
  tui_host_t::run_scripted(app5, "jjtt", 0, fr);
  tui_host_t::run_scripted(app5, "r", 0, fr);
  ml_fact(ml_last_digest(fr) == "[D] m55 b1 s0 h0 op",
          "'r' restores the opening night after four keys", total, failed);
  tui_host_t host;
  tui_app_t a4 = make_mothlamp_app();
  std::string cap;
  host.run_piped(a4, "lq", 30, cap);
  ml_fact(cap.size() >= ml_frame_bytes &&
              cap.find("MOTHLAMP closed") != std::string::npos &&
              cap.substr(cap.size() - ml_frame_bytes)
                      .compare(0, 7, "\x1b[2J\x1b[H") == 0,
          "the piped face: the capture ends in the whole goodbye frame", total,
          failed);
  std::printf("mothlamp facts: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}
// >= 500 deterministic seeded checks : the kernel level field vs my own
// queue bfs + the ring law over random hedge masks , and random key
// scripts replayed through the real app vs the independent model .
inline int run_mothlamp_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  using namespace mothlamp_detail;
  uint64_t state = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks = 0, fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 1000;
  for (uintlen_t round{}; round < rounds; ++round) {
    const uint64_t hedge = ml_next(state) & ~uint64_t(1);
    const ml_scan_t s = ml_scan(hedge);
    const std::vector<uintlen_t> lvl = ml_model_levels(hedge);
    ++checks;
    bool ok = true;
    uintlen_t seen{};
    for (uintlen_t u{}; u < ml_cells; ++u) {
      ok = ok && s.level[size_t(u)] == lvl[size_t(u)];
      seen += uintlen_t(lvl[size_t(u)] != 0);
      if ((hedge >> u) & uint64_t(1))
        continue;
      const uintlen_t r = u >> 3, c = u & uintlen_t(7);
      const uintlen_t cand[4] = {u - 8, u + 8, u - 1, u + 1};
      const bool okn[4] = {r > 0, r < 7, c > 0, c < 7};
      for (uintlen_t d{}; d < 4; ++d)
        if (okn[d] && !((hedge >> cand[d]) & uint64_t(1)))
          ok = ok && (lvl[size_t(u)] == 0 ||
                      (lvl[size_t(cand[d])] != 0 &&
                       lvl[size_t(cand[d])] <= lvl[size_t(u)] + 1));
    }
    ok = ok && s.seen == seen;
    if (!ok)
      ++fails;
  }
  const std::string key_bag = "hjkltgr.";
  for (uintlen_t round{}; round < 200; ++round) {
    ml_model_t model;
    std::string script;
    const uintlen_t len = uintlen_t(6 + ml_next(state) % 25);
    for (uintlen_t idx{}; idx < len; ++idx)
      script += key_bag[size_t(ml_next(state) % key_bag.size())];
    tui_app_t app = make_mothlamp_app();
    std::string fr;
    tui_host_t::run_scripted(app, script, 3, fr);
    for (char k : script)
      model.step(k);
    for (uintlen_t i{}; i < 3; ++i)
      model.step(0);
    ++checks;
    if (ml_last_digest(fr) != model.digest())
      ++fails;
    const char *why = "";
    ++checks;
    if (!ml_audit_frames(fr, uintlen_t(script.size() + 3), why))
      ++fails;
  }
  std::printf("mothlamp self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(fails);
}
} // namespace mothlamp_detail
inline int run_mothlamp() noexcept {
  return mothlamp_detail::run_mothlamp_facts() |
         mothlamp_detail::run_mothlamp_selffuzz(600, 0x6d6f7468316c61ULL);
}
} // namespace mjz::graph_ns::test_ns
// THE NORMALIZED MAIN : the cmake wrapper ( tus/<slug>.cpp ) calls this face .
namespace mjz::graph_ns::test_ns {
inline int
run_test_graph_users_tui_idea_comp_agent_c_usage_mothlamp(int argc,
                                                          char **argv) {
  (void)argc;
  (void)argv;
  return mothlamp_detail::run_mothlamp_facts();
}
} // namespace mjz::graph_ns::test_ns
#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_c_mothlamp_FILE_
