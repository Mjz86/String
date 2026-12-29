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
// usage_firebreak.hpp -- TUI IDEA COMP / project 4 of agent_a : FIREBREAK ,
// the backburn of the open moor ( 10x7 cells ) . EVERY step re-runs the lib
// breadth-first levels over the live walls ; save the shrine , 45+ ablaze .
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_a_firebreak_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_a_firebreak_FILE_
#include "../../../../search_breadth_first.hpp"
#include "../../../tui_host.hpp"

namespace mjz::graph_ns::test_ns {
namespace firebreak_detail {

using namespace mjz;
using namespace mjz::graph_ns;

inline constexpr uintlen_t fb_w = 10;
inline constexpr uintlen_t fb_h = 7;
inline constexpr uintlen_t fb_n = fb_w * fb_h;
inline constexpr uintlen_t fb_frame_bytes = uintlen_t(7 + 24 * 81);
inline constexpr uintlen_t fb_shrine = 38; // ( 3 , 8 ) the shrine hall
inline constexpr uintlen_t fb_target = 45; // the clearing the patron demands
struct fb_answer_t { // level [ u ] = the wave u alights ( 0 = safe )
  std::vector<uintlen_t> level{};
  uintlen_t burnt{}, waves{};
};

// THE LIVE KERNEL : the fresh breadth-first levels ( the lib ) from the
// strike over the live walls ( level 0 = the cell stays safe ) .
inline fb_answer_t fb_spread(const std::vector<unsigned char> &walls,
                             uintlen_t strike) noexcept {
  std::vector<std::vector<uintlen_t>> rows(fb_n);
  for (uintlen_t u{}; u < fb_n; ++u) {
    if (walls[size_t(u)])
      continue;
    const uintlen_t nb[4] = {u >= fb_w ? u - fb_w : fb_n,
                             u + fb_w < fb_n ? u + fb_w : fb_n,
                             u % fb_w ? u - 1 : fb_n,
                             u % fb_w + 1 < fb_w ? u + 1 : fb_n};
    for (uintlen_t k{}; k < 4; ++k)
      if (nb[k] < fb_n && !walls[size_t(nb[k])])
        rows[size_t(u)].push_back(nb[k]);
  }
  const auto forest = make_basic_forest<version_t{}>(rows);
  fb_answer_t ans;
  ans.level.assign(fb_n, 0);
  std::vector<uintlen_t> order(fb_n, 0), visit(1, strike);
  auto dummy = [](auto &&...) noexcept -> void {};
  auto [waves, burnt] = calculate_breadth_first_levels_no_parent<version_t{}>(
      ans.level, order, forest, visit, dummy, dummy, dummy);
  ans.waves = waves, ans.burnt = burnt;
  return ans;
}

struct fb_state_t {
  uintlen_t row{3}, col{2};
  uintlen_t strike{32};
  std::vector<unsigned char> walls =
      std::vector<unsigned char>(fb_n, 0);
  uintlen_t beats{};
  uintlen_t tick{};
  bool quit{false};
  std::string msg{"dig the ring -- the shrine must stand in the open"};
  uintlen_t node() const noexcept { return row * fb_w + col; }
  fb_answer_t spread() const noexcept { return fb_spread(walls, strike); }
  char outcome() const noexcept {
    const fb_answer_t a = spread();
    return a.level[fb_shrine] ? 'B' : (a.burnt >= fb_target ? 'W' : 'S');
  }
};

inline void fb_load(fb_state_t &st) noexcept { st = fb_state_t{}; }
inline void fb_apply_key(fb_state_t &st, char key) noexcept {
  if (st.quit)
    return;
  if (st.outcome() == 'W' && key != 'r' && key != 'q') {
    st.msg = "the moor is won -- 'r' strikes anew";
    return;
  }
  switch (key) {
  case 'h': case 'l':
    st.col = key == 'l' ? st.col + (st.col + 1 < fb_w) : st.col - (st.col > 0);
    st.msg = "the hand walks the moor";
    return;
  case 'k': case 'j':
    st.row = key == 'j' ? st.row + (st.row + 1 < fb_h) : st.row - (st.row > 0);
    st.msg = "the hand walks the moor";
    return;
  case 'x': case 's': {
    const uintlen_t at = st.node();
    if (at == fb_shrine || at == st.strike ||
        (key == 's' && st.walls[size_t(at)])) {
      st.msg = at == fb_shrine ? "the shrine may not be touched"
                               : "that cell keeps its fire";
      return;
    }
    if (key == 'x') {
      st.walls[size_t(at)] =
          static_cast<unsigned char>(st.walls[size_t(at)] ^ 1);
      st.msg = st.walls[size_t(at)] ? "a break is dug" : "the break is filled";
    } else {
      st.strike = at;
      st.msg = "the lightning strikes anew";
    }
    st.beats = 0;
    return;
  }
  case 'r':
    fb_load(st);
    return;
  case 'q':
    st.quit = true;
    return;
  default:
    st.msg = key == '.' || key == ' ' ? "the wind stirs" : "try hjkl x s r q";
    return;
  }
}

inline void fb_beat(fb_state_t &st) noexcept { ++st.beats; }
inline std::string fb_digest(const fb_state_t &st) noexcept {
  const fb_answer_t a = st.spread();
  std::string out = "[D] r";
  out += char('0' + st.row);
  out += " c";
  out += char('0' + st.col);
  out += std::string(" s") + std::to_string(unsigned(st.strike)) + " b" +
         std::to_string(unsigned(a.burnt)) + " m" +
         std::to_string(unsigned(a.waves)) + " h" +
         std::to_string(unsigned(a.level[fb_shrine])) + " v" +
         std::to_string(unsigned(st.beats)) + " o" + st.outcome();
  return out;
}

inline void fb_pad(std::string &out, const std::string &text) noexcept {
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

inline void fb_render(const fb_state_t &st, std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const char pulse[4] = {'|', '/', '-', '\\'};
  std::string title = std::string("FIREBREAK -- the backburn moor ") + pulse[st.tick % 4];
  fb_pad(out, std::string(80, ' ').replace((80 - title.size()) / 2,
                                           title.size(), title));
  fb_pad(out, " keys: hjkl=walk x=dig/fill a break s=strike anew r q");
  const fb_answer_t a = st.spread();
  for (uintlen_t r{}; r < fb_h; ++r) { // the moor , three columns a cell
    std::string line = " ";
    for (uintlen_t c{}; c < fb_w; ++c) {
      const uintlen_t u = r * fb_w + c;
      const uintlen_t lv = a.level[size_t(u)];
      const char ch = st.walls[size_t(u)] ? '#' : u == st.strike ? '@'
                    : u == fb_shrine ? '*'
                    : lv && lv <= st.beats
                          ? (lv < 11 ? char('0' + lv - 1) : 'A')
                    : '.';
      line += std::string(u == st.node() ? "[" : " ") + ch +
              (u == st.node() ? "]" : " ");
    }
    fb_pad(out, line);
  }
  fb_pad(out, " @ the strike * the shrine # a break ; digits = the burn wave");
  fb_pad(out, " ablaze " + std::to_string(unsigned(a.burnt)) + "/70 | waves " +
              std::to_string(unsigned(a.waves)) + " | beat " +
              std::to_string(unsigned(st.beats)) + " | shrine " +
              (a.level[fb_shrine]
                   ? std::string("wave ") +
                         std::to_string(unsigned(a.level[fb_shrine] - 1))
                   : std::string("SAVED")));
  fb_pad(out, " the kernel: calculate_breadth_first_levels_no_parent .");
  if (st.outcome() == 'W')
    fb_pad(out, " THE SHRINE STANDS -- the moor is cleared , the ring held");
  else
    fb_pad(out, " note: " + st.msg);
  fb_pad(out, fb_digest(st));
  while (out.size() < fb_frame_bytes)
    fb_pad(out, "");
  out.resize(fb_frame_bytes);
}

inline bool fb_audit(const std::string &fr, uintlen_t want,
                     const char *&why) noexcept {
  why = "";
  if (fr.size() % fb_frame_bytes || fr.size() / fb_frame_bytes != want)
    return why = "not the wanted whole 1951-byte frames", false;
  for (uintlen_t f{}; f < want; ++f) {
    const std::string one = fr.substr(f * fb_frame_bytes, fb_frame_bytes);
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

inline std::string fb_last_digest(const std::string &fr) noexcept {
  if (fr.size() < fb_frame_bytes)
    return "";
  const std::string last = fr.substr(fr.size() - fb_frame_bytes);
  const uintlen_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  std::string out = last.substr(hit, last.find('\n', hit) - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back(); // strip the digest 's trailing spaces
  return out;
}

inline uint64_t fb_next(uint64_t &s) noexcept {
  s = s * 6364136223846793005ULL + 1442695040888963407ULL;
  uint64_t z = (s ^ (s >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  return z ^ (z >> 31);
}

} // namespace firebreak_detail

inline tui_app_t make_firebreak_app() noexcept {
  firebreak_detail::fb_state_t st{};
  firebreak_detail::fb_load(st);
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      firebreak_detail::fb_apply_key(st, key);
    ++st.tick;
    firebreak_detail::fb_beat(st);
    firebreak_detail::fb_render(st, io);
    if (st.quit) {
      const std::string bye = "FIREBREAK closed -- the embers rest";
      io.replace(uintlen_t(7), 80,
                 std::string(80, ' ').replace((80 - bye.size()) / 2,
                                              bye.size(), bye));
      return false;
    }
    return true;
  };
  return app;
}

namespace firebreak_detail {

inline int fb_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  failed += ok ? 0 : 1;
  std::printf("firebreak: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  return ok ? 0 : 1;
}

inline std::string fb_frames(const std::string &script,
                             uintlen_t settle) noexcept {
  tui_app_t app = make_firebreak_app();
  std::string frames;
  tui_host_t::run_scripted(app, script, settle, frames);
  return frames;
}
inline std::string fb_play(const std::string &s, uintlen_t n) noexcept {
  return fb_last_digest(fb_frames(s, n));
}
inline int run_firebreak_facts() noexcept {
  using namespace firebreak_detail;
  int total = 0;
  int failed = 0;
  { // the manhattan law + the two classic wards ( hand-known answers )
    std::vector<unsigned char> colw(fb_n, 0), ringw(fb_n, 0);
    for (uintlen_t r{}; r < fb_h; ++r)
      colw[size_t(r * fb_w + 5)] = 1;
    for (const uintlen_t c : {27, 28, 29, 37, 39, 47, 48, 49})
      ringw[size_t(c)] = 1;
    const fb_answer_t a = fb_spread(std::vector<unsigned char>(fb_n, 0), 32);
    const fb_answer_t w = fb_spread(colw, 32);
    const fb_answer_t g = fb_spread(ringw, 32);
    fb_fact(a.burnt == 70 && a.waves == 11 && a.level[fb_shrine] == 7 &&
                a.level[0] == 6 && w.burnt == 35 && w.waves == 6 &&
                w.level[fb_shrine] == 0 && g.burnt == 61 && g.waves == 11 &&
                g.level[fb_shrine] == 0,
            "the manhattan law ( 70/11/7 ) ; the column ( 35/6/saved ) ;"
            " the ring ( 61/11/saved )",
            total, failed);
  }
  fb_fact(fb_play("", 1) == "[D] r3 c2 s32 b70 m11 h7 v1 oB",
          "the opening moor: the shrine burns at wave 6", total, failed);
  fb_fact(fb_play("lx", 0) == "[D] r3 c3 s32 b69 m11 h9 v1 oB" &&
              fb_play("ls", 0) == "[D] r3 c3 s33 b70 m10 h6 v1 oB",
          "one break at (3,3) detours the shrine to wave 8 ; a new strike"
          " there runs 9 waves",
          total, failed);
  fb_fact(fb_play("x", 0) == "[D] r3 c2 s32 b70 m11 h7 v1 oB" &&
              fb_play("llllllx", 0) == "[D] r3 c8 s32 b70 m11 h7 v7 oB",
          "the refused digs: the strike cell and the shrine stay open",
          total, failed);
  fb_fact(fb_play("kkklllxjxjxjxjxjxjx", 0) == "[D] r6 c5 s32 b35 m6 h0 v1 oS",
          "the column wall ( 19 keys ) : saved but only 35 ablaze", total,
          failed);
  fb_fact(fb_play("klllllxlxlxjhhxllxjhhxlxlx", 0) ==
              "[D] r4 c8 s32 b62 m11 h0 v3 oW" &&
              fb_frames("klllllxlxlxjhhxllxjhhxlxlx", 0)
                      .find("THE SHRINE STANDS") != std::string::npos,
          "THE RING ( the win lands at the 24th key , 7 breaks ) : the"
          " shrine stands -- the win",
          total, failed);
  fb_fact(fb_play("klllllxlxlxjhhxllxjhhxlxlxxxx", 0) ==
              "[D] r4 c8 s32 b62 m11 h0 v6 oW" &&
              fb_play("lxr", 0) == "[D] r3 c2 s32 b70 m11 h7 v1 oB",
          "the won moor freezes ; 'r' restores the open moor", total, failed);
  {
    const char *why = "";
    fb_fact(fb_audit(fb_frames("hjklxshjkl", 2), 12, why) &&
                fb_frames("", 1).find(
                    "calculate_breadth_first_levels_no_parent") !=
                    std::string::npos,
            "THE FRAME AUDIT: 12 frames clean ( 10 keys + 2 settles ) , the"
            " kernel 's name rides the frame",
            total, failed);
  }
  fb_fact(fb_frames("hjklxs.", 3) == fb_frames("hjklxs.", 3) &&
              fb_frames("h", 2) != fb_frames("x", 2),
          "the same script twice is byte-identical ; another key differs",
          total, failed);
  {
    tui_host_t host;
    std::string capture;
    mjz::graph_ns::test_ns::tui_app_t app_lval0_v = make_firebreak_app();
    host.run_piped(app_lval0_v, "lq", 30, capture);
    std::string frames;
    mjz::graph_ns::test_ns::tui_app_t app_lval1_v = make_firebreak_app();
    const uintlen_t steps = tui_host_t::run_scripted(app_lval1_v, "lq", 0, frames);
    fb_fact(capture.size() >= fb_frame_bytes &&
                capture.find("FIREBREAK closed") != std::string::npos &&
                steps == 1,
            "the piped face ends in the goodbye frame ; lq quits at step 1",
            total, failed);
  }
  std::printf("firebreak facts: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}

// the mini self-fuzz ( >= 500 checks ) : random key scripts vs the frame
// audit , the cursor bounds , the byte-identical replay of the same script .
inline int run_firebreak_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  using namespace firebreak_detail;
  uint64_t state = seed ? seed : 0x66697265627231ULL;
  uintlen_t checks = 0;
  uintlen_t fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 1000;
  const std::string key_bag = "hjklsxr.";
  for (uintlen_t round{}; round < rounds; ++round) {
    std::string script;
    const uintlen_t len = uintlen_t(6 + fb_next(state) % 25);
    for (uintlen_t i{}; i < len; ++i)
      script += key_bag[size_t(fb_next(state) % key_bag.size())];
    const std::string frames = fb_frames(script, 3);
    const std::string dig = fb_last_digest(frames);
    const char *why = "";
    ++checks;
    if (!fb_audit(frames, uintlen_t(script.size() + 3), why))
      ++fails;
    ++checks; // the cursor bounds ( the hand stays on the moor )
    if (dig.compare(0, 5, "[D] r") != 0 || dig[5] >= fb_h + '0' ||
        dig[dig.find('c') + 1] >= fb_w + '0')
      ++fails;
    ++checks; // determinism : the same script replays byte-identical
    if (fb_frames(script, 3) != frames)
      ++fails;
  }
  std::printf("firebreak self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(fails);
}

} // namespace firebreak_detail

inline int run_firebreak() noexcept {
  return firebreak_detail::run_firebreak_facts() |
         firebreak_detail::run_firebreak_selffuzz(600, 0x66697265627232ULL);
}

} // namespace mjz::graph_ns::test_ns

// THE NORMALIZED MAIN : the cmake wrapper 's face over the run entry .
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_tui_idea_comp_agent_a_usage_firebreak(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return firebreak_detail::run_firebreak_facts();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_a_firebreak_FILE_
