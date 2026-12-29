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
// usage_syzygy.hpp -- ROUND 2 / project 4 of agent_a THE CLOCKWORK ORRERY :
// SYZYGY , the eclipse train . the dial carries eight wheels on the ecliptic
// ring joined by TEN seats ( the eight rim arcs + the two crossing wires
// venus<->jove ) , every seat a three-phase mesh : none , cw ( a->b ) ,
// ccw ( b->a ) . EVERY step re-runs the lib SCC kernel
// ( calculate_strongly_connected_components_with_index over the live CSR )
// -- the wheels of one closed circuit turn together ( one SCC ) , the
// scattered singles stand still . THE SYZYGY : close ONE grand mesh over all
// eight wheels before the shadow ( 20 beats ) swallows the dial . the keys
// walk the cursor over the seats ( h/l the neighbor seat , j/k the seat
// across the dial ) , 'x' rotates the seat 's phase ( none->cw->ccw->none )
// , 'g' lifts the component pane , 'r' resets , 'q' quits . cause : the
// keys rotate the seat phases ; effect : the fresh SCC re-partitions the
// wheels , the dial re-draws who turns and who stands .
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_live_comp_agent_a_syzygy_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_live_comp_agent_a_syzygy_FILE_
#include "../../../../scc_components.hpp"
#include "../../../tui_host.hpp"

namespace mjz::graph_ns::test_ns {
namespace syzygy_detail {

using namespace mjz;
using namespace mjz::graph_ns;

using sz_forest_t = traversal_result_t<version_t{}>;

inline constexpr uintlen_t sz_wheels = 8;
inline constexpr uintlen_t sz_seats = 10;  // the rim s0..s7 + the wires s8,s9
inline constexpr uintlen_t sz_shadow = 20; // the moon window in beats
inline constexpr uintlen_t sz_frame_bytes = uintlen_t(7 + 24 * 81);

// the seat table : seat s joins wheel a to wheel b . the rim seats ride the
// ecliptic ring ( wheel i -> wheel i+1 ) ; the two crossing wires join venus
// ( 2 ) and jove ( 5 ) across the dial 's middle .
inline constexpr uintlen_t sz_seat_a[sz_seats] = {0, 1, 2, 3, 4, 5, 6, 7, 2, 5};
inline constexpr uintlen_t sz_seat_b[sz_seats] = {1, 2, 3, 4, 5, 6, 7, 0, 5, 2};

inline constexpr const char *sz_wheel_name[sz_wheels] = {
    "the sun", "mercury", "venus", "luna", "mars", "jove", "saturn", "neptune"};

// the opening phases : none 0 , cw 1 , ccw 2 . the rim carries the venus-side
// break ( s3 + s4 reversed ) , the first crossing wire is engaged -- the
// half-train { sun mercury venus jove saturn neptune } turns as ONE body ,
// luna + mars stand still .
inline constexpr uint8_t sz_open[sz_seats] = {1, 1, 1, 2, 2, 1, 1, 1, 1, 0};

// THE LIVE KERNEL : the fresh SCC over the live seat arcs . comps = the
// component count , largest = the biggest body , id = the wheel 's component
struct sz_answer_t {
  uintlen_t comps{};
  uintlen_t largest{};
  uintlen_t arcs{};
  std::vector<uintlen_t> id{};
};

inline sz_answer_t sz_scc(const uint8_t *phase) noexcept {
  std::vector<std::vector<uintlen_t>> rows(sz_wheels);
  uintlen_t arcs{};
  for (uintlen_t s{}; s < sz_seats; ++s) {
    if (phase[s] == 1)
      rows[size_t(sz_seat_a[s])].push_back(sz_seat_b[s]);
    else if (phase[s] == 2)
      rows[size_t(sz_seat_b[s])].push_back(sz_seat_a[s]);
    else
      continue;
    ++arcs;
  }
  const sz_forest_t forest = make_basic_forest<version_t{}>(rows);
  const auto pr = calculate_strongly_connected_components_with_index(forest);
  const auto &sccs = pr.first;
  const auto &idx = pr.second;
  sz_answer_t a{};
  a.comps = sccs.node_count();
  a.arcs = arcs;
  a.id = idx;
  std::vector<uintlen_t> census(a.comps, 0);
  for (uintlen_t w{}; w < sz_wheels; ++w)
    ++census[size_t(a.id[size_t(w)])];
  for (uintlen_t c{}; c < a.comps; ++c)
    a.largest = a.largest > census[size_t(c)] ? a.largest : census[size_t(c)];
  return a;
}

// the body helpers : the size of wheel w 's component , and whether it
// turns ( a body of two or more wheels spins , a single stands still ) .
inline uintlen_t sz_body_of(const sz_answer_t &a, uintlen_t w) noexcept {
  uintlen_t body{};
  for (uintlen_t u{}; u < sz_wheels; ++u)
    body += uintlen_t(a.id[size_t(u)] == a.id[size_t(w)]);
  return body;
}

inline bool sz_spins(const sz_answer_t &a, uintlen_t w) noexcept {
  return sz_body_of(a, w) >= 2;
}

struct sz_state_t {
  uintlen_t seat{}; // the cursor seat 0..9
  uint8_t phase[sz_seats]{};
  uintlen_t tick{}; // the shadow 's crawl
  char verdict{};   // 0 pending , 'W' the syzygy holds , 'L' the shadow won
  bool pane{false};
  bool quit{false};
  std::string msg{"close ONE grand mesh -- the dial wants one body"};
};

inline void sz_load(sz_state_t &st) noexcept {
  st.seat = 0;
  for (uintlen_t s{}; s < sz_seats; ++s)
    st.phase[s] = sz_open[s];
  st.tick = 0;
  st.verdict = 0;
  st.pane = false;
  st.quit = false;
  st.msg = "close ONE grand mesh -- the dial wants one body";
}

inline void sz_beat(sz_state_t &st) noexcept {
  if (st.verdict)
    return; // the shadow froze on a finished dial
  ++st.tick;
  const sz_answer_t a = sz_scc(st.phase);
  st.verdict = a.comps == 1 ? 'W' : (st.tick >= sz_shadow ? 'L' : char{});
}

inline void sz_apply_key(sz_state_t &st, char key) noexcept {
  const bool live = st.verdict == 0;
  switch (key) {
  case 'h':
    st.seat = (st.seat + sz_seats - 1) % sz_seats;
    st.msg = "the cursor walks to the neighbor seat";
    return;
  case 'l':
    st.seat = (st.seat + 1) % sz_seats;
    st.msg = "the cursor walks to the neighbor seat";
    return;
  case 'j':
  case 'k':
    st.seat = (st.seat + 5) % sz_seats;
    st.msg = "the cursor jumps across the dial";
    return;
  case 'g':
    st.pane = !st.pane;
    st.msg = st.pane ? "the component pane is up ( the live SCC )"
                     : "the component pane is down";
    return;
  case 'r':
    sz_load(st);
    return;
  case 'q':
    st.quit = true;
    return;
  case 'x': {
    if (!live) {
      st.msg = "the dial is frozen -- 'r' resets the train";
      return;
    }
    st.phase[st.seat] = uint8_t((st.phase[st.seat] + 1) % 3);
    static const char *names[3] = {"freed", "engaged cw", "engaged ccw"};
    st.msg = std::string("seat x") + char('0' + st.seat) + " is " +
             names[st.phase[st.seat]];
    return;
  }
  default:
    st.msg = std::string("the key '") + key +
             "' is not on the dial -- try hjkl x g r q";
    return;
  }
}

inline void sz_pad(std::string &out, const std::string &text) noexcept {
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

// the seat glyph : the arrow points the way the power flows . cursor seats
// print brackets instead . the bottom row reads W7..W4 ( the mirror of the
// ring 's circulation ) so its cw arrows point left .
inline std::string sz_seat_glyph(uintlen_t s, const sz_state_t &st, bool rim,
                                 bool mirrored) noexcept {
  const uint8_t p = st.phase[s];
  const bool cur = st.seat == s;
  const uint8_t cw = mirrored ? 2 : 1;
  const uint8_t ccw = mirrored ? 1 : 2;
  if (rim) { // the rim seats : a 3-wide arrow between the wheels
    if (cur)
      return p == cw ? "[>]" : (p == ccw ? "[<]" : "[.]");
    return p == cw ? "-->" : (p == ccw ? "<--" : " . ");
  }
  // the wires : a 2-wide arrow in the wire row
  if (cur)
    return p == cw ? "[=>]" : (p == ccw ? "[<=]" : "[..]");
  return p == cw ? "=>" : (p == ccw ? "<=" : "..");
}

// the side seats ( s3 right , s7 left ) : one glyph on the mid row
inline std::string sz_side_glyph(uintlen_t s, const sz_state_t &st,
                                 bool right) noexcept {
  const uint8_t p = st.phase[s];
  const bool cur = st.seat == s;
  const char flow = p == 0 ? 'o' : ((p == 1) == right ? 'v' : '^');
  if (cur)
    return std::string("[") + flow + "]";
  return std::string(" ") + flow + " ";
}

inline void sz_render(const sz_state_t &st, std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const char pulse[4] = {'|', '/', '-', '\\'};
  std::string title = "SYZYGY -- the eclipse train ";
  title += pulse[st.tick % 4];
  sz_pad(out, std::string(80, ' ').replace((80 - title.size()) / 2,
                                           title.size(), title));
  sz_pad(out, "");
  sz_pad(out, " keys: h/l=neighbor seat j/k=across x=rotate mesh g=scc pane"
              " r=reset q=quit");
  sz_pad(out, "");
  const sz_answer_t a = sz_scc(st.phase);
  // the dial : the top row W0..W3 , the mid row the two side seats + the
  // shadow bar , the bottom row W7..W4 ( the rim reads clockwise ) .
  {
    std::string top = "  ";
    for (uintlen_t w{}; w < 4; ++w) {
      std::string cell = "[W";
      cell += char('0' + w);
      cell += ':';
      cell += char('0' + a.id[size_t(w)]);
      cell += sz_spins(a, w) ? '*' : 'o';
      top += cell + "]";
      if (w < 3)
        top += sz_seat_glyph(w, st, true, false);
    }
    sz_pad(out, top);
  }
  {
    std::string mid = " ";
    mid += sz_side_glyph(7, st, false);
    mid += "      the shadow ";
    for (uintlen_t i{}; i < sz_shadow; ++i)
      mid += i < st.tick ? '#' : '.';
    mid += " " + std::to_string(unsigned(st.tick)) + "/" +
           std::to_string(unsigned(sz_shadow));
    mid += "     ";
    mid += sz_side_glyph(3, st, true);
    sz_pad(out, mid);
  }
  {
    std::string bottom = "  ";
    const uintlen_t order[4] = {7, 6, 5, 4};
    for (uintlen_t i{}; i < 4; ++i) {
      const uintlen_t w = order[i];
      std::string cell = "[W";
      cell += char('0' + w);
      cell += ':';
      cell += char('0' + a.id[size_t(w)]);
      cell += sz_spins(a, w) ? '*' : 'o';
      bottom += cell + "]";
      if (i < 3)
        bottom += sz_seat_glyph(uintlen_t(6 - i), st, true, true);
    }
    sz_pad(out, bottom);
  }
  {
    // the crossing wires row : venus ( 2 ) and jove ( 5 ) across the middle
    std::string wires = "  wires: x8 ";
    wires += sz_seat_glyph(8, st, false, false);
    wires += " ( venus->jove )   x9 ";
    wires += sz_seat_glyph(9, st, false, false);
    wires += " ( jove->venus )";
    sz_pad(out, wires);
  }
  sz_pad(out, " the mesh: " + std::to_string(unsigned(a.arcs)) + " arcs , " +
                  std::to_string(unsigned(a.comps)) + " comps , the largest " +
                  std::to_string(unsigned(a.largest)) +
                  " -- the grand mesh wants ONE");
  sz_pad(out, "");
  // the wheel table
  for (uintlen_t w{}; w < sz_wheels; ++w) {
    std::string line = " W";
    line += char('0' + w);
    line += ' ';
    line += sz_wheel_name[w];
    line.append(uintlen_t(12 - std::string(sz_wheel_name[w]).size() < 1
                              ? 1
                              : 12 - std::string(sz_wheel_name[w]).size()),
                ' ');
    line += "comp ";
    line += char('0' + a.id[size_t(w)]);
    line += "  rides ";
    line += std::to_string(unsigned(sz_body_of(a, w)));
    line += sz_spins(a, w) ? "  turning" : "  still";
    sz_pad(out, line);
  }
  sz_pad(out, "");
  if (st.pane) {
    sz_pad(out, " pane: the kernel answers comps " +
                    std::to_string(unsigned(a.comps)) + " , largest " +
                    std::to_string(unsigned(a.largest)) + " , arcs " +
                    std::to_string(unsigned(a.arcs)) + " live");
    sz_pad(out, " the kernel: calculate_strongly_connected_components_"
                "with_index");
    sz_pad(out, " ( over make_basic_forest -- the seat arcs , rebuilt every "
                "step )");
  } else {
    sz_pad(out, " the dial rides scc_components.hpp -- every step re-runs the "
                "SCC");
    sz_pad(out, " over the live seat arcs ; 'g' lifts the component pane .");
    sz_pad(out, " a closed circuit turns its wheels -- ONE body is the "
                "SYZYGY .");
  }
  if (st.verdict == 'W')
    sz_pad(out, " THE SYZYGY HOLDS -- the dial turns as one body");
  else if (st.verdict == 'L')
    sz_pad(out, " THE SHADOW SWALLOWED THE DIAL -- the syzygy failed");
  else
    sz_pad(out, std::string(" note: ") + st.msg);
  std::string digest = "[D] s";
  digest += char('0' + st.seat);
  digest += " m";
  for (uintlen_t s{}; s < sz_seats; ++s)
    digest += char('0' + st.phase[s]);
  digest += " c";
  digest += std::to_string(unsigned(a.comps));
  digest += " k";
  digest += std::to_string(unsigned(a.largest));
  digest += " t";
  digest += std::to_string(unsigned(st.tick));
  digest += " o";
  digest += st.verdict ? st.verdict : 'p';
  digest += " p";
  digest += char('0' + (st.pane ? 1 : 0));
  sz_pad(out, digest);
  while (out.size() < sz_frame_bytes)
    sz_pad(out, "");
  out.resize(sz_frame_bytes);
}

inline bool sz_audit_frames(const std::string &frames, uintlen_t expect_count,
                            const char *&why) noexcept {
  why = "";
  if (frames.size() % sz_frame_bytes != 0) {
    why = "frame stream is not a whole number of 1951-byte frames";
    return false;
  }
  const uintlen_t count = frames.size() / sz_frame_bytes;
  if (count != expect_count) {
    why = "frame count mismatch";
    return false;
  }
  for (uintlen_t frame = 0; frame < count; ++frame) {
    const std::string one =
        frames.substr(uintlen_t(frame) * sz_frame_bytes, sz_frame_bytes);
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

inline std::string sz_last_digest(const std::string &frames) noexcept {
  if (frames.size() < sz_frame_bytes)
    return "";
  const std::string last =
      frames.substr(frames.size() - sz_frame_bytes, sz_frame_bytes);
  const uintlen_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  const uintlen_t end = last.find('\n', hit);
  std::string out = last.substr(hit, end - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}

inline uint64_t sz_next(uint64_t &state) noexcept {
  constexpr uint64_t mul = 6364136223846793005ULL;
  constexpr uint64_t add = 1442695040888963407ULL;
  state = state * mul + add;
  uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  z = z ^ (z >> 31);
  return z;
}

} // namespace syzygy_detail

// the app face : the closure 's captures ARE the dial state .
inline tui_app_t make_syzygy_app() noexcept {
  syzygy_detail::sz_state_t st{};
  syzygy_detail::sz_load(st);
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      syzygy_detail::sz_apply_key(st, key);
    syzygy_detail::sz_beat(st);
    syzygy_detail::sz_render(st, io);
    if (st.quit) {
      const std::string bye_title = "SYZYGY closed -- the dial rests";
      const std::string bye_line = std::string(80, ' ').replace(
          (80 - bye_title.size()) / 2, bye_title.size(), bye_title);
      io.replace(uintlen_t(7), 80, bye_line);
      return false;
    }
    return true;
  };
  return app;
}

namespace syzygy_detail {

// THE INDEPENDENT MODEL : the author 's own closure ( the plain 8x8
// reachability warshall -- no lib types ) + the same verdict laws , step for
// step .
struct sz_model_t {
  uintlen_t seat{};
  uint8_t phase[sz_seats]{};
  uintlen_t tick{};
  char verdict{};
  bool pane{};

  void load() noexcept {
    seat = 0;
    for (uintlen_t s{}; s < sz_seats; ++s)
      phase[s] = sz_open[s];
    tick = 0;
    verdict = 0;
    pane = false;
  }
  static void mreach(const uint8_t *ph,
                     bool reach[sz_wheels][sz_wheels]) noexcept {
    for (uintlen_t i{}; i < sz_wheels; ++i)
      for (uintlen_t j{}; j < sz_wheels; ++j)
        reach[i][j] = i == j;
    for (uintlen_t s{}; s < sz_seats; ++s) {
      const uintlen_t u = ph[s] == 1 ? sz_seat_a[s] : sz_seat_b[s];
      const uintlen_t v = ph[s] == 1 ? sz_seat_b[s] : sz_seat_a[s];
      if (ph[s])
        reach[u][v] = true;
    }
    for (uintlen_t k{}; k < sz_wheels; ++k)
      for (uintlen_t i{}; i < sz_wheels; ++i)
        for (uintlen_t j{}; j < sz_wheels; ++j)
          if (reach[i][k] && reach[k][j])
            reach[i][j] = true;
  }
  void mcensus(uintlen_t &comps, uintlen_t &largest) const noexcept {
    bool reach[sz_wheels][sz_wheels]{};
    mreach(phase, reach);
    uintlen_t class_of[sz_wheels]{};
    for (uintlen_t i{}; i < sz_wheels; ++i)
      class_of[i] = uintlen_t(-1);
    uintlen_t ncomp{};
    for (uintlen_t i{}; i < sz_wheels; ++i) {
      if (class_of[i] != uintlen_t(-1))
        continue;
      for (uintlen_t j{i}; j < sz_wheels; ++j)
        if (class_of[j] == uintlen_t(-1) && reach[i][j] && reach[j][i])
          class_of[j] = ncomp;
      ++ncomp;
    }
    comps = ncomp;
    uintlen_t census[sz_wheels]{};
    for (uintlen_t i{}; i < sz_wheels; ++i)
      ++census[class_of[i]];
    largest = 0;
    for (uintlen_t c{}; c < comps; ++c)
      largest = largest > census[c] ? largest : census[c];
  }
  void step(char k) noexcept {
    const bool live = verdict == 0;
    switch (k) {
    case 'h':
      seat = (seat + sz_seats - 1) % sz_seats;
      break;
    case 'l':
      seat = (seat + 1) % sz_seats;
      break;
    case 'j':
    case 'k':
      seat = (seat + 5) % sz_seats;
      break;
    case 'g':
      pane = !pane; // the pane bit rides the digest , no dial state
      break;
    case 'r':
      load();
      break;
    case 'x':
      if (live)
        phase[seat] = uint8_t((phase[seat] + 1) % 3);
      break;
    default:
      break;
    }
    if (verdict)
      return;
    ++tick;
    uintlen_t comps{}, largest{};
    mcensus(comps, largest);
    verdict = comps == 1 ? 'W' : (tick >= sz_shadow ? 'L' : char{});
  }
  std::string digest() const noexcept {
    uintlen_t comps{}, largest{};
    mcensus(comps, largest);
    std::string out = "[D] s";
    out += char('0' + seat);
    out += " m";
    for (uintlen_t s{}; s < sz_seats; ++s)
      out += char('0' + phase[s]);
    out += " c";
    out += std::to_string(unsigned(comps));
    out += " k";
    out += std::to_string(unsigned(largest));
    out += " t";
    out += std::to_string(unsigned(tick));
    out += " o";
    out += verdict ? verdict : 'p';
    out += " p";
    out += char('0' + (pane ? 1 : 0));
    return out;
  }
};

inline int sz_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  if (!ok) {
    ++failed;
    std::printf("syzygy: %s ... FAIL\n", desc);
  } else {
    std::printf("syzygy: %s ... PASS\n", desc);
  }
  return ok ? 0 : 1;
}

inline int run_syzygy_facts() noexcept {
  using namespace syzygy_detail;
  int total = 0;
  int failed = 0;
  // the census
  {
    uintlen_t rim{}, wires{};
    for (uintlen_t s{}; s < sz_seats; ++s)
      (s < 8 ? rim : wires) += 1;
    sz_fact(rim == 8 && wires == 2 && sz_seat_a[8] == 2 && sz_seat_b[8] == 5 &&
                sz_seat_a[9] == 5 && sz_seat_b[9] == 2,
            "the dial : 8 rim seats on the ecliptic + 2 crossing wires "
            "( venus<->jove )",
            total, failed);
  }
  // the opening : the half-train turns as one body
  {
    uint8_t ph[sz_seats]{};
    for (uintlen_t s{}; s < sz_seats; ++s)
      ph[s] = sz_open[s];
    const sz_answer_t a = sz_scc(ph);
    sz_fact(a.comps == 3 && a.largest == 6 && a.arcs == 9,
            "the opening dial : 9 arcs fold into 3 bodies , the largest 6 "
            "( the half-train sun..neptune turns , luna + mars stand )",
            total, failed);
    sz_fact(a.id[0] == a.id[1] && a.id[1] == a.id[2] && a.id[2] == a.id[5] &&
                a.id[5] == a.id[6] && a.id[6] == a.id[7] &&
                a.id[3] != a.id[0] && a.id[4] != a.id[0] && a.id[3] != a.id[4],
            "the opening partition : { sun mercury venus jove saturn "
            "neptune } one body , luna + mars two singles",
            total, failed);
  }
  // the grand mesh cw : one body over all eight
  {
    uint8_t ph[sz_seats]{};
    for (uintlen_t s{}; s < 8; ++s)
      ph[s] = 1;
    const sz_answer_t a = sz_scc(ph);
    sz_fact(a.comps == 1 && a.largest == 8,
            "the grand mesh cw : all eight rim seats clockwise fold ONE body",
            total, failed);
  }
  // the grand mesh ccw
  {
    uint8_t ph[sz_seats]{};
    for (uintlen_t s{}; s < 8; ++s)
      ph[s] = 2;
    const sz_answer_t a = sz_scc(ph);
    sz_fact(a.comps == 1 && a.largest == 8,
            "the grand mesh ccw : the counterclockwise ring folds ONE body "
            "too",
            total, failed);
  }
  // the shatter law : one flipped seat
  {
    uint8_t ph[sz_seats]{};
    for (uintlen_t s{}; s < 8; ++s)
      ph[s] = 1;
    ph[0] = 2;
    const sz_answer_t a = sz_scc(ph);
    sz_fact(a.comps == 8 && a.largest == 1,
            "THE SHATTER LAW : one flipped rim seat shatters the whole mesh "
            "into eight singles ( a run dead-ends , nothing returns )",
            total, failed);
  }
  // the dropped seat : no circuit closes at all
  {
    uint8_t ph[sz_seats]{};
    for (uintlen_t s{}; s < 8; ++s)
      ph[s] = 1;
    ph[5] = 0;
    const sz_answer_t a = sz_scc(ph);
    sz_fact(a.comps == 8 && a.largest == 1,
            "a dropped rim seat leaves no circuit at all ( eight singles , "
            "no wheel turns )",
            total, failed);
  }
  // the wires never break the body
  {
    uint8_t ph[sz_seats]{};
    for (uintlen_t s{}; s < 8; ++s)
      ph[s] = 1;
    ph[8] = 1;
    ph[9] = 2;
    const sz_answer_t a = sz_scc(ph);
    sz_fact(a.comps == 1 && a.largest == 8 && a.arcs == 10,
            "both wires engaged over the grand mesh : still ONE body ( the "
            "crossing wires never break the dial )",
            total, failed);
  }
  // THE SPLIT RIM : the alternative syzygy over the crossing wire
  {
    uint8_t ph[sz_seats]{1, 1, 2, 2, 2, 1, 1, 1, 1, 0};
    const sz_answer_t a = sz_scc(ph);
    sz_fact(a.comps == 1 && a.largest == 8 && a.arcs == 9,
            "THE SPLIT RIM : a non-uniform rim { cw cw ccw ccw ccw cw cw cw } "
            "+ the venus->jove wire folds ONE body over nine arcs ( the "
            "ccw run rides the wire home )",
            total, failed);
  }
  // the wires alone : the two-wheel body
  {
    uint8_t ph[sz_seats]{};
    ph[8] = 1;
    ph[9] = 1;
    const sz_answer_t a = sz_scc(ph);
    sz_fact(a.comps == 7 && a.largest == 2,
            "the wires alone : venus<->jove turn as a two-wheel body , the "
            "other six stand ( 7 comps )",
            total, failed);
  }
  // the kernel classic : a hand-made digraph
  {
    std::vector<std::vector<uintlen_t>> rows(8);
    rows[0].push_back(1);
    rows[1].push_back(2);
    rows[2].push_back(0); // the triangle
    rows[3].push_back(4);
    rows[4].push_back(3); // the 2-cycle
    const sz_forest_t forest = make_basic_forest<version_t{}>(rows);
    const auto pr = calculate_strongly_connected_components_with_index(forest);
    const auto &sccs = pr.first;
    const auto &idx = pr.second;
    sz_fact(sccs.node_count() == 5 && idx[0] == idx[1] && idx[1] == idx[2] &&
                idx[3] == idx[4] && idx[0] != idx[3] && idx[0] != idx[5] &&
                idx[5] != idx[6] && idx[6] != idx[7],
            "the kernel classic : the triangle + the 2-cycle + three "
            "singletons fold into 5 comps",
            total, failed);
  }
  // the empty dial : no arcs , all singles
  {
    uint8_t ph[sz_seats]{};
    const sz_answer_t a = sz_scc(ph);
    sz_fact(a.comps == 8 && a.largest == 1 && a.arcs == 0,
            "the empty dial : zero arcs , the kernel answers eight singles",
            total, failed);
  }
  // the idle dial : 5 idle steps hold the mesh , the shadow crawls
  {
    tui_app_t app = make_syzygy_app();
    std::string frames;
    tui_host_t::run_scripted(app, "", 5, frames);
    sz_fact(sz_last_digest(frames) == "[D] s0 m1112211110 c3 k6 t5 op p0",
            "5 idle steps : the half-train holds ( c3 k6 ) , only the shadow "
            "crawls to 5",
            total, failed);
  }
  // the cursor walk + the across jump
  {
    tui_app_t app = make_syzygy_app();
    std::string frames;
    tui_host_t::run_scripted(app, "lll", 0, frames);
    sz_fact(sz_last_digest(frames) == "[D] s3 m1112211110 c3 k6 t3 op p0",
            "script lll : the cursor walks to seat x3 ( the right side )",
            total, failed);
    tui_app_t app2 = make_syzygy_app();
    std::string frames2;
    tui_host_t::run_scripted(app2, "jj", 0, frames2);
    sz_fact(sz_last_digest(frames2) == "[D] s0 m1112211110 c3 k6 t2 op p0",
            "script jj : the across jump bounces 0 -> 5 -> 0 ( mod 10 )", total,
            failed);
    tui_app_t app3 = make_syzygy_app();
    std::string frames3;
    tui_host_t::run_scripted(app3, "k", 0, frames3);
    sz_fact(sz_last_digest(frames3) == "[D] s5 m1112211110 c3 k6 t1 op p0",
            "script k : one across jump lands the cursor on seat x5 ( the "
            "bottom venus-side rim )",
            total, failed);
  }
  // THE SPLIT-RIM WIN : the three-key syzygy
  {
    tui_app_t app = make_syzygy_app();
    std::string frames;
    tui_host_t::run_scripted(app, "llx", 0, frames);
    sz_fact(sz_last_digest(frames) == "[D] s2 m1122211110 c1 k8 t3 oW p0",
            "THE SPLIT-RIM WIN ( three keys ) : s2 rotated once rides the "
            "ccw run home over the wire -- ONE body at beat 3",
            total, failed);
    const std::string last =
        frames.substr(frames.size() - sz_frame_bytes, sz_frame_bytes);
    sz_fact(last.find("THE SYZYGY HOLDS") != std::string::npos,
            "the split-rim win frame carries the THE SYZYGY HOLDS banner",
            total, failed);
  }
  // THE GRAND WIN : the eight-key syzygy over the uniform rim
  {
    tui_app_t app = make_syzygy_app();
    std::string frames;
    tui_host_t::run_scripted(app, "lllxxlxx", 0, frames);
    sz_fact(sz_last_digest(frames) == "[D] s4 m1111111110 c1 k8 t8 oW p0",
            "THE GRAND WIN ( eight keys ) : s3 + s4 rotated twice each -- the "
            "uniform clockwise rim folds ONE body at beat 8",
            total, failed);
  }
  // the shadow loss
  {
    tui_app_t app = make_syzygy_app();
    std::string frames;
    tui_host_t::run_scripted(app, "", 20, frames);
    sz_fact(sz_last_digest(frames) == "[D] s0 m1112211110 c3 k6 t20 oL p0",
            "20 idle steps : the shadow swallows the dial ( c3 still 3 , oL )",
            total, failed);
    const std::string last =
        frames.substr(frames.size() - sz_frame_bytes, sz_frame_bytes);
    sz_fact(last.find("THE SHADOW SWALLOWED") != std::string::npos,
            "the loss frame carries the THE SHADOW SWALLOWED banner", total,
            failed);
  }
  // the frozen dial : 'x' after the verdict changes nothing
  {
    tui_app_t app = make_syzygy_app();
    std::string frames;
    tui_host_t::run_scripted(app, "llxxxxxxx", 0, frames);
    sz_fact(sz_last_digest(frames) == "[D] s2 m1122211110 c1 k8 t3 oW p0",
            "six extra 'x' after the win change nothing ( the dial froze at "
            "beat 3 )",
            total, failed);
  }
  // the pane
  {
    tui_app_t app = make_syzygy_app();
    std::string frames;
    tui_host_t::run_scripted(app, "g", 0, frames);
    const std::string last =
        frames.substr(frames.size() - sz_frame_bytes, sz_frame_bytes);
    sz_fact(last.find("calculate_strongly_connected_components_with_index") !=
                    std::string::npos &&
                sz_last_digest(frames) == "[D] s0 m1112211110 c3 k6 t1 op p1",
            "a single 'g' lifts the SCC pane ( the kernel 's own name )", total,
            failed);
  }
  // the unknown key
  {
    tui_app_t app = make_syzygy_app();
    std::string frames;
    tui_host_t::run_scripted(app, "z", 0, frames);
    sz_fact(sz_last_digest(frames) == "[D] s0 m1112211110 c3 k6 t1 op p0",
            "an unknown key still crawls the shadow ( the dial ignores it )",
            total, failed);
  }
  // determinism
  {
    tui_app_t app_a = make_syzygy_app();
    tui_app_t app_b = make_syzygy_app();
    std::string fa, fb;
    tui_host_t::run_scripted(app_a, "xlxg.rh", 4, fa);
    tui_host_t::run_scripted(app_b, "xlxg.rh", 4, fb);
    sz_fact(fa == fb, "the same script twice renders byte-identical streams",
            total, failed);
    const char *why = "";
    sz_fact(sz_audit_frames(fa, 11, why),
            "the 11-frame stream audits clean ( 24x80 , CSI-clean )", total,
            failed);
  }
  // three DIFFERENT scripts render DIFFERENT frames
  {
    tui_app_t a = make_syzygy_app();
    tui_app_t b = make_syzygy_app();
    tui_app_t c = make_syzygy_app();
    std::string fa, fb, fc;
    tui_host_t::run_scripted(a, "h", 2, fa);
    tui_host_t::run_scripted(b, "l", 2, fb);
    tui_host_t::run_scripted(c, "x", 2, fc);
    sz_fact(fa != fb && fb != fc && fa != fc,
            "scripts h / l / x render three different frame streams", total,
            failed);
  }
  // the reset
  {
    tui_app_t app = make_syzygy_app();
    std::string frames;
    tui_host_t::run_scripted(app, "llx", 0, frames);
    std::string frames2;
    tui_host_t::run_scripted(app, "r", 0, frames2);
    sz_fact(sz_last_digest(frames2) == "[D] s0 m1112211110 c3 k6 t1 op p0",
            "'r' after a win restores the opening dial", total, failed);
  }
  // THE FRAME AUDIT : 12 frames , 24x80 , via run_scripted
  {
    tui_app_t app = make_syzygy_app();
    std::string frames;
    tui_host_t::run_scripted(app, "llxxg.rh", 4, frames);
    const char *why = "";
    sz_fact(sz_audit_frames(frames, 12, why),
            "THE FRAME AUDIT : the 12-frame stream ( 8 keys + 4 settles ) "
            "audits clean",
            total, failed);
  }
  // the end-to-end piped face
  {
    tui_host_t host;
    tui_app_t app = make_syzygy_app();
    std::string capture;
    host.run_piped(app, "xq", 30, capture);
    const bool whole = capture.size() >= sz_frame_bytes;
    sz_fact(whole &&
                capture.substr(capture.size() - sz_frame_bytes)
                        .compare(0, 7, "\x1b[2J\x1b[H") == 0 &&
                capture.find("SYZYGY closed") != std::string::npos,
            "the piped capture ends in the whole SYZYGY goodbye frame", total,
            failed);
  }
  {
    tui_app_t app = make_syzygy_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app, "lq", 0, frames);
    sz_fact(steps == 1,
            "'q' quits on the second step of lq ( the goodbye frame is the "
            "last )",
            total, failed);
  }
  std::printf("syzygy facts: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}

// >= 1000 deterministic seeded checks : the SCC kernel vs the brute closure
// on random digraphs + random key scripts replayed through the real app vs
// the independent model .
inline int run_syzygy_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  using namespace syzygy_detail;
  uint64_t state = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks = 0;
  uintlen_t fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 1000;
  // arm A : random digraphs -- the SCC partition vs the brute closure
  for (uintlen_t round{}; round < rounds; ++round) {
    const uintlen_t n = 4 + uintlen_t(sz_next(state) % 9);
    std::vector<std::vector<uintlen_t>> rows(n);
    bool reach[13][13]{};
    for (uintlen_t i{}; i < n; ++i)
      reach[i][i] = true;
    for (uintlen_t u{}; u < n; ++u)
      for (uintlen_t v{}; v < n; ++v)
        if (u != v && (sz_next(state) % 4) == 0) {
          rows[size_t(u)].push_back(v);
          reach[u][v] = true;
        }
    const sz_forest_t forest = make_basic_forest<version_t{}>(rows);
    const auto pr = calculate_strongly_connected_components_with_index(forest);
    const auto &sccs = pr.first;
    const auto &idx = pr.second;
    // the brute closure ( the warshall over the same arcs )
    for (uintlen_t k{}; k < n; ++k)
      for (uintlen_t i{}; i < n; ++i)
        for (uintlen_t j{}; j < n; ++j)
          if (reach[i][k] && reach[k][j])
            reach[i][j] = true;
    // the partition law : idx equal <=> mutual reach
    bool partition = true;
    uintlen_t classes{};
    uintlen_t class_of[13]{};
    for (uintlen_t i{}; i < n; ++i)
      class_of[i] = uintlen_t(-1);
    for (uintlen_t i{}; i < n; ++i) {
      if (class_of[i] != uintlen_t(-1))
        continue;
      for (uintlen_t j{i}; j < n; ++j)
        if (class_of[j] == uintlen_t(-1) && reach[i][j] && reach[j][i])
          class_of[j] = classes;
      ++classes;
    }
    for (uintlen_t i{}; i < n; ++i)
      for (uintlen_t j{}; j < n; ++j)
        partition = partition && ((idx[size_t(i)] == idx[size_t(j)]) ==
                                  (reach[i][j] && reach[j][i]));
    ++checks;
    if (!partition)
      ++fails;
    ++checks;
    if (sccs.node_count() != classes)
      ++fails;
  }
  // arm B : random key scripts through the real app vs the shadow model
  const std::string key_bag = "hjklxgrz";
  for (uintlen_t round{}; round < 400; ++round) {
    sz_model_t model;
    model.load();
    std::string script;
    const uintlen_t len = uintlen_t(6 + sz_next(state) % 25);
    for (uintlen_t idx = 0; idx < len; ++idx)
      script += key_bag[uintlen_t(sz_next(state) % key_bag.size())];
    tui_app_t app = make_syzygy_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 3, frames);
    for (char k : script)
      model.step(k);
    for (uintlen_t i{}; i < 3; ++i)
      model.step(0); // the settle steps carry no key
    ++checks;
    if (sz_last_digest(frames) != model.digest())
      ++fails;
    const char *why = "";
    ++checks;
    if (!sz_audit_frames(frames, uintlen_t(script.size() + 3), why))
      ++fails;
  }
  std::printf("syzygy self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(fails);
}

} // namespace syzygy_detail

inline int run_syzygy() noexcept {
  return syzygy_detail::run_syzygy_facts() |
         syzygy_detail::run_syzygy_selffuzz(1500, 0x73797a7931ULL);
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
run_test_graph_users_tui_live_comp_agent_a_usage_syzygy(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return syzygy_detail::run_syzygy_facts();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_live_comp_agent_a_syzygy_FILE_
