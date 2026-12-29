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
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_live_comp_agent_e_pollenguild_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_live_comp_agent_e_pollenguild_FILE_
#include "../../../../scc.hpp"
#include "../../../tui_host.hpp"

// THE GREENHOUSE CONSERVATORY , round two -- project 3 : THE POLLINATOR
// GUILD ( the clump wheel ) . nine plants trade pollen along a fixed
// arrow lattice ; the gardener walks the beds ( hjkl / wasd ) and toggles
// each plant into or out of the guild ( 'g' ) -- an arrow only carries
// pollen when BOTH its plants are in the guild . EVERY frame the lib 's
// calculate_strongly_connected_components_with_index re-runs over the
// live subgraph : the frame repaints every plant 's clump and the wheel
// verdict ( cause : the guild mask you toggle ; effect : the clumps ) .
// the guild wheel TURNS when every guilded plant trades pollen in ONE
// clump of seven or more -- the beetle and the moth feed the cycle but
// nothing ever returns to them .
namespace mjz::graph_ns::test_ns {
namespace pollenguild_detail {

using namespace mjz;
using namespace mjz::graph_ns;

inline constexpr uintlen_t pg_plants = 9;
inline constexpr uintlen_t pg_frame_bytes = uintlen_t(7 + 24 * 81);
inline constexpr uintlen_t pg_win_size = 7;

// the fixed arrow lattice : the big cycle through plants 0..6 , plus the
// beetle ( 7 ) and the moth ( 8 ) feeding into it -- never back .
inline std::vector<std::vector<uintlen_t>> pg_arrows() {
  std::vector<std::vector<uintlen_t>> rows(pg_plants);
  rows[0] = {1};
  rows[1] = {2};
  rows[2] = {3};
  rows[3] = {4};
  rows[4] = {5};
  rows[5] = {6};
  rows[6] = {0};
  rows[7] = {2};
  rows[8] = {5};
  return rows;
}

inline constexpr const char *pg_names[pg_plants] = {
    "spring", "summer", "autumn", "winter", "roses",
    "ferns",  "mosses", "beetle", "moth"};

inline uintlen_t pg_seat(int r, int c) noexcept { return uintlen_t(r * 3 + c); }

// the LIVE rows : an arrow carries pollen only when both ends are in the
// guild ( OFF plants ride as isolated nodes -- their clumps stay single ) .
inline std::vector<std::vector<uintlen_t>>
pg_live_rows(uintlen_t mask) noexcept {
  const auto arrows = pg_arrows();
  std::vector<std::vector<uintlen_t>> rows(pg_plants);
  for (uintlen_t u = 0; u < pg_plants; ++u) {
    if (!((mask >> u) & 1u))
      continue;
    for (uintlen_t v : arrows[u])
      if ((mask >> v) & 1u)
        rows[u].push_back(v);
  }
  return rows;
}

inline auto pg_forest(uintlen_t mask) noexcept {
  return make_basic_forest<version_t{}>(pg_live_rows(mask));
}

// the live verdict : the lib 's SCC over the fresh CSR -- answers the
// per-plant clump index .
inline std::vector<uintlen_t> pg_live(uintlen_t mask) noexcept {
  const auto [sccs, idx] =
      calculate_strongly_connected_components_with_index<version_t{}>(
          pg_forest(mask));
  std::ignore = sccs;
  return idx;
}

// the clump count / biggest clump among the ON plants ( the lib 's idx )
inline std::pair<uintlen_t, uintlen_t>
pg_verdict(uintlen_t mask, const std::vector<uintlen_t> &idx) noexcept {
  uintlen_t distinct{};
  uintlen_t biggest{};
  std::array<unsigned char, pg_plants> seen{};
  for (uintlen_t p = 0; p < pg_plants; ++p) {
    if (!((mask >> p) & 1u))
      continue;
    if (!seen[idx[p]]) {
      seen[idx[p]] = 1;
      ++distinct;
    }
  }
  for (uintlen_t p = 0; p < pg_plants; ++p) {
    if (!((mask >> p) & 1u))
      continue;
    uintlen_t size{};
    for (uintlen_t q = 0; q < pg_plants; ++q)
      if (((mask >> q) & 1u) && idx[q] == idx[p])
        ++size;
    biggest = size > biggest ? size : biggest;
  }
  return {distinct, biggest};
}

// the independent oracle : per-source flood fill ( mutual wet = one
// clump ) -- no lib call .
inline std::vector<std::vector<bool>> pg_flood(uintlen_t mask) noexcept {
  const auto rows = pg_live_rows(mask);
  std::vector<std::vector<bool>> wet(pg_plants,
                                     std::vector<bool>(pg_plants, false));
  for (uintlen_t u = 0; u < pg_plants; ++u) {
    wet[u][u] = true;
    std::vector<uintlen_t> stack{u};
    while (!stack.empty()) {
      const uintlen_t x = stack.back();
      stack.pop_back();
      for (uintlen_t v : rows[x])
        if (!wet[u][v]) {
          wet[u][v] = true;
          stack.push_back(v);
        }
    }
  }
  return wet;
}

inline std::pair<uintlen_t, uintlen_t> pg_oracle_verdict(uintlen_t mask) {
  const auto wet = pg_flood(mask);
  std::array<int, pg_plants> label{};
  for (uintlen_t u = 0; u < pg_plants; ++u)
    label[u] = -1;
  uintlen_t distinct{};
  uintlen_t biggest{};
  for (uintlen_t u = 0; u < pg_plants; ++u) {
    if (!((mask >> u) & 1u))
      continue;
    if (label[u] >= 0)
      continue;
    label[u] = int(distinct);
    uintlen_t size{};
    for (uintlen_t v = u; v < pg_plants; ++v)
      if (((mask >> v) & 1u) && wet[u][v] && wet[v][u]) {
        label[v] = int(distinct);
        ++size;
      }
    ++distinct;
    biggest = size > biggest ? size : biggest;
  }
  return {distinct, biggest};
}

inline void pg_pad(const std::string &line, std::string &out) noexcept {
  const std::string fixed = line.substr(0, 80);
  out += fixed;
  if (fixed.size() < 80)
    out.append(80 - fixed.size(), ' ');
  out += '\n';
}

struct pollenguild_core_t {
  uintlen_t mask{0x0Fu}; // the seasons 0..3 open the guild
  int cur_r{0}, cur_c{0};
  char last{'.'};
  char outcome{'p'}; // p playing , G the guild wheel turns
  std::string msg{"close the pollen wheel -- one clump of seven or more"};
  bool overlay{};
  bool quit{};
  uintlen_t tick{};
};

inline void pollenguild_load(pollenguild_core_t &st) noexcept {
  st.mask = 0x0Fu;
  st.cur_r = 0;
  st.cur_c = 0;
  st.last = '.';
  st.outcome = 'p';
  st.msg = "close the pollen wheel -- one clump of seven or more";
  st.overlay = false;
  st.quit = false;
}

inline void pollenguild_apply_key(pollenguild_core_t &st, char key) noexcept {
  if (st.quit)
    return;
  if (key == 'q') {
    st.quit = true;
    return;
  }
  if (st.outcome != 'p') { // frozen after the wheel turns ( r still works )
    if (key == 'r') {
      pollenguild_load(st);
      st.msg = "the guild disbands -- rebuild the wheel";
      st.last = 'r';
    }
    return;
  }
  int dr = 0;
  int dc = 0;
  switch (key) {
  case 'h':
  case 'a':
    dc = -1;
    break;
  case 'l':
  case 'd':
    dc = 1;
    break;
  case 'k':
  case 'w':
    dr = -1;
    break;
  case 'j':
  case 's':
    dr = 1;
    break;
  default:
    break;
  }
  if (dr != 0 || dc != 0) {
    const int nr = st.cur_r + dr;
    const int nc = st.cur_c + dc;
    st.last = key;
    if (nr < 0 || nc < 0 || nr > 2 || nc > 2) {
      st.msg = "the bed has edges -- clamped";
      return;
    }
    st.cur_r = nr;
    st.cur_c = nc;
    st.msg = std::string("the trowel sits on ") + pg_names[pg_seat(nr, nc)];
    return;
  }
  switch (key) {
  case 'g':
  case 'x': {
    const uintlen_t seat = pg_seat(st.cur_r, st.cur_c);
    st.mask ^= uintlen_t(1) << seat;
    st.last = key;
    st.msg =
        std::string(((st.mask >> seat) & 1u) ? "the " : "the ") +
        pg_names[seat] +
        (((st.mask >> seat) & 1u) ? " joins the guild" : " leaves the guild");
    break;
  }
  case 'm':
    st.overlay = !st.overlay;
    st.msg = st.overlay ? "clump-size overlay on -- the digits of the wheel"
                        : "clump-size overlay off";
    st.last = 'm';
    break;
  case 'r':
    pollenguild_load(st);
    st.msg = "the guild disbands -- rebuild the wheel";
    st.last = 'r';
    break;
  default:
    break; // unknown keys are ignored ( no state , no flash )
  }
}

inline std::string pollenguild_digest(const pollenguild_core_t &st,
                                      uintlen_t clumps,
                                      uintlen_t biggest) noexcept {
  std::string out = "[D] c";
  out += std::to_string(unsigned(st.cur_r));
  out += ',';
  out += std::to_string(unsigned(st.cur_c));
  out += " m";
  out += std::to_string(unsigned(st.mask));
  out += " s";
  out += std::to_string(unsigned(clumps));
  out += " b";
  out += std::to_string(unsigned(biggest));
  out += " k";
  out += st.last;
  out += " o";
  out += st.outcome;
  return out;
}

inline void pollenguild_render(pollenguild_core_t &st,
                               std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const char pulse[4] = {'|', '/', '-', '\\'};
  std::string title = "THE POLLINATOR GUILD -- the clump wheel ";
  title += pulse[st.tick % 4];
  pg_pad(std::string(80, ' ').replace((80 - title.size()) / 2, title.size(),
                                      title),
         out);
  pg_pad(" move hjkl/wasd  g/x guild  m sizes  r disband  q quit", out);
  const std::vector<uintlen_t> idx = pg_live(st.mask);
  const auto [clumps, biggest] = pg_verdict(st.mask, idx);
  {
    std::string hud = " trowel ";
    hud += std::to_string(unsigned(st.cur_r));
    hud += ",";
    hud += std::to_string(unsigned(st.cur_c));
    hud += " plant ";
    hud += pg_names[pg_seat(st.cur_r, st.cur_c)];
    hud += "  guild ";
    hud += ((st.mask >> pg_seat(st.cur_r, st.cur_c)) & 1u) ? "ON " : "off";
    hud += "  clumps ";
    hud += std::to_string(unsigned(clumps));
    hud += "  biggest ";
    hud += std::to_string(unsigned(biggest));
    pg_pad(" " + hud, out);
  }
  pg_pad(std::string(" >> ") + st.msg.substr(0, 76), out);
  pg_pad(" arrows: 0>1 1>2 2>3 3>4 4>5 5>6 6>0 -- the big cycle", out);
  pg_pad("         7>2 8>5 -- the beetle and the moth feed in , nothing "
         "returns",
         out);
  for (uintlen_t r = 0; r < 3; ++r) {
    std::string line = "  ";
    for (uintlen_t c = 0; c < 3; ++c) {
      const uintlen_t p = pg_seat(int(r), int(c));
      const bool held = int(r) == st.cur_r && int(c) == st.cur_c;
      const bool on = ((st.mask >> p) & 1u) != 0;
      std::string cell = held ? ">" : " ";
      cell += std::to_string(unsigned(p));
      cell += on ? "*" : ".";
      if (on) {
        uintlen_t size{};
        for (uintlen_t q = 0; q < pg_plants; ++q)
          if (((st.mask >> q) & 1u) && idx[q] == idx[p])
            ++size;
        cell += st.overlay
                    ? std::string(" sz") + std::to_string(unsigned(size))
                    : std::string(" c") + std::to_string(unsigned(idx[p]));
      } else {
        cell += " out";
      }
      line += cell.substr(0, 24);
      if (c < 2)
        line += " ";
    }
    pg_pad(line.substr(0, 80), out);
  }
  pg_pad(" " + pollenguild_digest(st, clumps, biggest), out);
  pg_pad(" legend: * in the guild  . out  clump = the lib SCC number "
         "( overlay m : size )",
         out);
  if (st.outcome == 'G')
    pg_pad(" >>> THE GUILD WHEEL TURNS -- one clump of seven or more , "
           "every bloom trades pollen <<<",
           out);
  else
    pg_pad("", out);
  uintlen_t lines = 0;
  for (char c : out)
    lines += uintlen_t(c == '\n');
  while (lines < 24) {
    pg_pad("", out);
    ++lines;
  }
  out.resize(pg_frame_bytes);
  // the wheel check rides the live SCC of THIS frame
  if (st.outcome == 'p' && clumps == 1 && biggest >= pg_win_size) {
    st.outcome = 'G';
    st.msg = "THE GUILD WHEEL TURNS -- one clump of seven";
  }
}

} // namespace pollenguild_detail

// the app face : the closure 's captures ARE the state .
inline tui_app_t make_pollenguild_app() noexcept {
  pollenguild_detail::pollenguild_core_t st{};
  pollenguild_detail::pollenguild_load(st);
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      pollenguild_detail::pollenguild_apply_key(st, key);
    ++st.tick;
    pollenguild_detail::pollenguild_render(st, io);
    if (st.quit) {
      const std::string bye =
          "THE POLLINATOR GUILD closed -- the pollen keeps its own counsel";
      const std::string line =
          std::string(80, ' ').replace((80 - bye.size()) / 2, bye.size(), bye);
      io.replace(uintlen_t(7), 80, line);
      return false;
    }
    return true;
  };
  return app;
}

namespace pollenguild_detail {

inline bool pollenguild_audit_frames(const std::string &frames,
                                     uintlen_t expect_count,
                                     const char *&why) noexcept {
  why = "";
  if (frames.size() % pg_frame_bytes != 0) {
    why = "frame stream is not a whole number of 1951-byte frames";
    return false;
  }
  const uintlen_t count = frames.size() / pg_frame_bytes;
  if (count != expect_count) {
    why = "frame count mismatch";
    return false;
  }
  for (uintlen_t frame = 0; frame < count; ++frame) {
    const std::string one =
        frames.substr(uintlen_t(frame) * pg_frame_bytes, pg_frame_bytes);
    if (one.compare(0, 7, "\x1b[2J\x1b[H") != 0) {
      why = "a frame misses the clear-screen prefix";
      return false;
    }
    for (uintlen_t pass = 7; pass < one.size(); ++pass) {
      const uintlen_t byte = uintlen_t(static_cast<unsigned char>(one[pass]));
      if (byte == 0x1bu) {
        why = "a stray escape sequence inside a frame";
        return false;
      }
      if (byte < 0x20u && byte != uintlen_t('\n')) {
        why = "a control byte inside a frame";
        return false;
      }
    }
    for (uintlen_t row = 0; row < 24; ++row)
      if (one[uintlen_t(7) + row * 81 + 80] != '\n') {
        why = "a line is not exactly 80 visible columns";
        return false;
      }
  }
  return true;
}

inline std::string pollenguild_last_digest(const std::string &frames) noexcept {
  if (frames.size() < pg_frame_bytes)
    return "";
  const std::string last =
      frames.substr(frames.size() - pg_frame_bytes, pg_frame_bytes);
  const uintlen_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  const uintlen_t end = last.find('\n', hit);
  std::string out = last.substr(hit, end - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}

inline uint64_t pollenguild_next(uint64_t &state) noexcept {
  constexpr uint64_t mul = 6364136223846793005ULL;
  constexpr uint64_t add = 1442695040888963407ULL;
  state = state * mul + add;
  uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  z = z ^ (z >> 31);
  return z;
}

// the independent replay model ( the fuzz oracle ) : hand-rolled , no
// shared code with the app 's transition path -- a per-source flood
// fill stands in for the lib SCC .
struct pollenguild_model_t {
  uintlen_t mask{0x0Fu};
  int cur_r{0}, cur_c{0};
  char last{'.'};
  char outcome{'p'};

  void load() {
    mask = 0x0Fu;
    cur_r = 0;
    cur_c = 0;
    last = '.';
    outcome = 'p';
  }
  void key(char k) {
    if (outcome != 'p') {
      if (k == 'r')
        load();
      return;
    }
    int dr = 0;
    int dc = 0;
    if (k == 'h' || k == 'a')
      dc = -1;
    if (k == 'l' || k == 'd')
      dc = 1;
    if (k == 'k' || k == 'w')
      dr = -1;
    if (k == 'j' || k == 's')
      dr = 1;
    if (dr != 0 || dc != 0) {
      const int nr = cur_r + dr;
      const int nc = cur_c + dc;
      last = k;
      if (nr < 0 || nc < 0 || nr > 2 || nc > 2)
        return;
      cur_r = nr;
      cur_c = nc;
      return;
    }
    if (k == 'g' || k == 'x') {
      mask ^= uintlen_t(1) << pg_seat(cur_r, cur_c);
      last = k;
      settle();
      return;
    }
    if (k == 'm') {
      last = 'm'; // the overlay is not part of the digest
      return;
    }
    if (k == 'r') {
      load();
      last = 'r';
      return;
    }
  }
  void settle() {
    if (outcome == 'p') {
      const auto [distinct, biggest] = pg_oracle_verdict(mask);
      if (distinct == 1 && biggest >= pg_win_size)
        outcome = 'G';
    }
  }
  std::string digest() const {
    const auto [distinct, biggest] = pg_oracle_verdict(mask);
    std::string out = "[D] c";
    out += std::to_string(unsigned(cur_r));
    out += ',';
    out += std::to_string(unsigned(cur_c));
    out += " m";
    out += std::to_string(unsigned(mask));
    out += " s";
    out += std::to_string(unsigned(distinct));
    out += " b";
    out += std::to_string(unsigned(biggest));
    out += " k";
    out += last;
    out += " o";
    out += outcome;
    return out;
  }
};

} // namespace pollenguild_detail

inline bool run_pollenguild_facts() noexcept {
  using namespace pollenguild_detail;
  int total = 0;
  int failed = 0;
  auto fact = [&](bool ok, const char *why) noexcept {
    ++total;
    if (!ok) {
      ++failed;
      std::printf("pollenguild fact failed: %s\n", why);
    }
  };
  {
    // the opening frame : the four seasons , four single clumps
    tui_app_t app = make_pollenguild_app();
    std::string frames;
    tui_host_t::run_scripted(app, "", 1, frames);
    fact(pollenguild_last_digest(frames) == "[D] c0,0 m15 s4 b1 k. op",
         "the opening digest pins the seasons guild , four single clumps");
  }
  {
    // the clump law over EVERY guild mask ( lib SCC vs the flood oracle )
    bool law = true;
    for (uintlen_t mask = 0; mask < 512; ++mask) {
      const std::vector<uintlen_t> idx = pg_live(mask);
      const auto [d_lib, b_lib] = pg_verdict(mask, idx);
      const auto [d_or, b_or] = pg_oracle_verdict(mask);
      law = law && d_lib == d_or && b_lib == b_or;
    }
    fact(law, "the lib SCC and the flood oracle agree on all 512 guilds");
    const auto [d_full, b_full] = pg_verdict(511, pg_live(511));
    fact(d_full == 3 && b_full == 7,
         "the full guild answers THREE clumps , the biggest the big cycle "
         "of 7");
    const auto [d_cycle, b_cycle] = pg_oracle_verdict(127);
    fact(d_cycle == 1 && b_cycle == 7,
         "the seven seasons close ONE clump of 7 ( the flood oracle )");
  }
  {
    // the reverse-topological law : every live cross-clump arrow climbs
    const std::vector<uintlen_t> idx = pg_live(511);
    const auto arrows = pg_arrows();
    bool topo = true;
    for (uintlen_t u = 0; u < pg_plants; ++u)
      for (uintlen_t v : arrows[u])
        if (idx[u] != idx[v])
          topo = topo && idx[v] < idx[u];
    fact(topo, "every cross-clump arrow climbs to a LOWER clump number");
  }
  {
    // the keys : the trowel walks , the guild toggles
    tui_app_t app = make_pollenguild_app();
    std::string frames;
    tui_host_t::run_scripted(app, "l", 1, frames);
    fact(pollenguild_last_digest(frames) == "[D] c0,1 m15 s4 b1 kl op",
         "'l' walks the trowel to the summer bed");
    tui_app_t app2 = make_pollenguild_app();
    std::string frames2;
    tui_host_t::run_scripted(app2, "g", 1, frames2);
    fact(pollenguild_last_digest(frames2) == "[D] c0,0 m14 s3 b1 kg op",
         "'g' strikes spring from the guild ( three single clumps )");
    tui_app_t app3 = make_pollenguild_app();
    std::string frames3;
    tui_host_t::run_scripted(app3, "jj", 1, frames3);
    fact(pollenguild_last_digest(frames3) == "[D] c2,0 m15 s4 b1 kj op",
         "'jj' walks the trowel to the mosses bed");
  }
  {
    // four DIFFERENT scripts render DIFFERENT frames
    tui_app_t a = make_pollenguild_app();
    tui_app_t b = make_pollenguild_app();
    tui_app_t c = make_pollenguild_app();
    tui_app_t d = make_pollenguild_app();
    std::string fa, fb, fc, fd;
    tui_host_t::run_scripted(a, "l", 2, fa);
    tui_host_t::run_scripted(b, "j", 2, fb);
    tui_host_t::run_scripted(c, "g", 2, fc);
    tui_host_t::run_scripted(d, "m", 2, fd);
    fact(fa != fb && fb != fc && fc != fd && fa != fc && fb != fd && fa != fd,
         "scripts l / j / g / m render four different frame streams");
  }
  {
    // the size overlay paints the clump sizes
    tui_app_t a = make_pollenguild_app();
    tui_app_t b = make_pollenguild_app();
    std::string fa, fb;
    tui_host_t::run_scripted(a, "m", 1, fa);
    tui_host_t::run_scripted(b, "", 1, fb);
    fact(fa != fb, "'m' paints the clump sizes over the clump numbers");
  }
  {
    // the winning guild : the seven seasons close the wheel
    const char *script = "jlglgjhhg";
    tui_app_t app = make_pollenguild_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 2, frames);
    fact(pollenguild_last_digest(frames) == "[D] c2,0 m127 s1 b7 kg oG",
         "the seven-season guild turns the wheel ( one clump of 7 )");
    bool banner = false;
    for (uintlen_t frame = 0; frame + pg_frame_bytes <= frames.size();
         frame += pg_frame_bytes)
      banner = banner || frames.find("THE GUILD WHEEL TURNS", frame + 7) <
                             frame + pg_frame_bytes;
    fact(banner, "the turning frames carry the GUILD WHEEL TURNS banner");
    tui_app_t app2 = make_pollenguild_app();
    std::string frames2;
    tui_host_t::run_scripted(app2, std::string(script) + "lg", 0, frames2);
    fact(pollenguild_last_digest(frames2) == "[D] c2,0 m127 s1 b7 kg oG",
         "after the wheel turns the guild is frozen ( keys land nowhere )");
  }
  {
    // the beetle joins nobody : the eighth plant splits the wheel
    const char *script = "jjlgkglgjhhg";
    tui_app_t app = make_pollenguild_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 2, frames);
    fact(pollenguild_last_digest(frames) == "[D] c2,0 m255 s2 b7 kg op",
         "the beetle feeds the cycle but joins no clump ( two clumps )");
  }
  {
    // determinism : the same script renders byte-identical frames
    tui_app_t a = make_pollenguild_app();
    tui_app_t b = make_pollenguild_app();
    std::string fa, fb;
    tui_host_t::run_scripted(a, "lgmgr", 4, fa);
    tui_host_t::run_scripted(b, "lgmgr", 4, fb);
    fact(fa == fb, "the same script twice renders byte-identical streams");
    const char *why = "";
    fact(pollenguild_audit_frames(fa, 9, why),
         "the 9-frame stream audits clean (24x80 , CSI-clean , prefix)");
  }
  {
    // the frame audit : 12 frames via run_scripted
    tui_app_t app = make_pollenguild_app();
    std::string frames;
    tui_host_t::run_scripted(app, "gmg7", 8, frames);
    const char *why = "";
    fact(pollenguild_audit_frames(frames, 12, why),
         "the 12-frame stream audits clean (24x80 , CSI-clean , prefix)");
  }
  {
    // the idle frames : empty input still renders a settled frame
    tui_app_t app = make_pollenguild_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app, "", 5, frames);
    fact(steps == 5 && frames.size() == 5 * pg_frame_bytes,
         "an empty script with settle 5 renders 5 idle frames");
    fact(frames.substr(0, pg_frame_bytes) != frames.substr(3 * pg_frame_bytes),
         "idle frames animate ( the pulse char turns ) but the digest holds");
    fact(pollenguild_last_digest(frames) == "[D] c0,0 m15 s4 b1 k. op",
         "5 idle ticks leave the state untouched");
  }
  {
    // the disband key restores the opening digest
    tui_app_t app = make_pollenguild_app();
    std::string frames;
    tui_host_t::run_scripted(app, "lgjgkr", 0, frames);
    fact(pollenguild_last_digest(frames) == "[D] c0,0 m15 s4 b1 kr op",
         "'r' after six actions restores the seasons guild");
  }
  {
    // unknown keys are ignored ( no state , no flash )
    tui_app_t app = make_pollenguild_app();
    std::string frames;
    tui_host_t::run_scripted(app, "zzz", 1, frames);
    fact(pollenguild_last_digest(frames) == "[D] c0,0 m15 s4 b1 k. op",
         "unknown keys change nothing");
  }
  {
    // 'q' quits after one kept frame
    tui_app_t app = make_pollenguild_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app, "lq", 0, frames);
    fact(steps == 1 && frames.size() == 1 * pg_frame_bytes,
         "'q' quits after one kept frame ( the goodbye frame is dropped )");
  }
  {
    // the end-to-end piped face : the capture ends in the goodbye frame
    tui_host_t host_a;
    tui_app_t app = make_pollenguild_app();
    std::string capture;
    host_a.run_piped(app, "lgq", 2, capture);
    tui_host_t host_b;
    tui_app_t app2 = make_pollenguild_app();
    std::string capture2;
    host_b.run_piped(app2, "kq", 2, capture2);
    const bool whole =
        capture.size() >= pg_frame_bytes && capture2.size() >= pg_frame_bytes;
    fact(whole, "run_piped captures whole frames end-to-end ( both queues )");
    const std::string tail =
        whole ? capture.substr(capture.size() - pg_frame_bytes) : std::string();
    fact(whole && tail.compare(0, 7, "\x1b[2J\x1b[H") == 0 &&
             tail.find("THE POLLINATOR GUILD closed") != std::string::npos,
         "the piped capture ends in the whole goodbye frame");
  }
  std::printf("pollenguild: %d facts, %d failed\n", total, failed);
  return failed == 0;
}

// >= 1000 deterministic seeded checks : random pollen lattices + random
// guild masks ( lib SCC vs the flood oracle : the clump law , the
// reverse-topo law , the partition law ) , then random key scripts
// replayed through the real app vs the independent model .
inline int run_pollenguild_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  using namespace pollenguild_detail;
  uint64_t state = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks = 0;
  uintlen_t fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 1000;
  // arm A : random lattices + random masks -- the SCC laws
  for (uintlen_t round = 0; round < rounds; ++round) {
    const uintlen_t n = 3 + uintlen_t(pollenguild_next(state) % 10u);
    std::vector<std::vector<uintlen_t>> rows_all(n);
    for (uintlen_t u = 0; u < n; ++u)
      for (uintlen_t v = 0; v < n; ++v)
        if (pollenguild_next(state) % 3u == 0u)
          rows_all[u].push_back(v);
    uintlen_t mask = 0;
    for (uintlen_t b = 0; b < n && b < 32; ++b)
      if (pollenguild_next(state) & 1u)
        mask |= uintlen_t(1) << b;
    // the live rows : arcs among guild plants only
    std::vector<std::vector<uintlen_t>> rows(n);
    for (uintlen_t u = 0; u < n; ++u) {
      if (u >= 32 || !((mask >> u) & 1u))
        continue;
      for (uintlen_t v : rows_all[u])
        if (v < 32 && ((mask >> v) & 1u))
          rows[u].push_back(v);
    }
    const auto forest = make_basic_forest<version_t{}>(rows);
    const auto [sccs, idx] =
        calculate_strongly_connected_components_with_index<version_t{}>(forest);
    // the flood oracle
    std::vector<std::vector<bool>> wet(n, std::vector<bool>(n, false));
    for (uintlen_t u = 0; u < n; ++u) {
      wet[u][u] = true;
      std::vector<uintlen_t> stack{u};
      while (!stack.empty()) {
        const uintlen_t x = stack.back();
        stack.pop_back();
        for (uintlen_t v : rows[x])
          if (!wet[u][v]) {
            wet[u][v] = true;
            stack.push_back(v);
          }
      }
    }
    uintlen_t on = 0;
    for (uintlen_t u = 0; u < n && u < 32; ++u)
      on += uintlen_t((mask >> u) & 1u);
    // the clump law : same clump iff mutual wet ( over ON plants )
    for (uintlen_t u = 0; u < n && u < 32; ++u) {
      if (!((mask >> u) & 1u))
        continue;
      for (uintlen_t v = 0; v < n && v < 32; ++v) {
        if (!((mask >> v) & 1u))
          continue;
        ++checks;
        if ((idx[u] == idx[v]) != (wet[u][v] && wet[v][u]))
          ++fails;
      }
    }
    // the partition law : the ON plants sit in clumps summing to ON count
    {
      uintlen_t sum{};
      for (uintlen_t c = 0; c < sccs.node_count(); ++c) {
        uintlen_t on_in_clump{};
        for (uintlen_t m : sccs.get_row_of(c))
          on_in_clump += uintlen_t(m < 32 && ((mask >> m) & 1u));
        sum += on_in_clump;
      }
      ++checks;
      if (sum != on)
        ++fails;
      // the reverse-topo law over live arcs
      bool topo = true;
      for (uintlen_t u = 0; u < n; ++u)
        for (uintlen_t v : rows[u])
          if (idx[u] != idx[v])
            topo = topo && idx[v] < idx[u];
      ++checks;
      if (!topo)
        ++fails;
    }
  }
  // arm B : random key scripts through the real app vs the model ( no
  // 'q' -- the quit face is pinned in the facts above )
  const char key_set[] = "hjklwasdgmxr";
  for (uintlen_t round = 0; round < rounds; ++round) {
    const uintlen_t len = 1 + uintlen_t(pollenguild_next(state) % 14u);
    std::string script;
    for (uintlen_t idx = 0; idx < len; ++idx)
      script += key_set[pollenguild_next(state) % (sizeof key_set - 1)];
    tui_app_t app = make_pollenguild_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 2, frames);
    pollenguild_model_t model;
    model.load();
    for (char k : script)
      model.key(k);
    model.settle();
    ++checks;
    if (pollenguild_last_digest(frames) != model.digest())
      ++fails;
    ++checks;
    if (frames.size() != (script.size() + 2) * pg_frame_bytes)
      ++fails;
  }
  std::printf("pollenguild selffuzz: %llu checks, %llu failed\n",
              (unsigned long long)(checks), (unsigned long long)(fails));
  return fails == 0 ? 0 : 1;
}

} // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int
run_test_graph_users_tui_live_comp_agent_e_usage_pollenguild(int argc,
                                                             char **argv) {
  (void)argc;
  (void)argv;
  // ( 0 , 0 ) = the entry 's own defaults ( the rounds count + the golden seed
  // ) .
  return run_pollenguild_selffuzz(0, 0);
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_live_comp_agent_e_pollenguild_FILE_
