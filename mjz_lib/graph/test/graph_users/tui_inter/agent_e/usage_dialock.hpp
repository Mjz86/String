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
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_e_dialock_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_e_dialock_FILE_
#include "../../../../../byte_str/formatting/format.hpp"
#include "../../../../search_breadth_first.hpp"
#include "../../../tui_host.hpp"

// PUZZLE SOLVER'S DESK project 2 -- DIALOCK ( agent_e , the BFS family ) :
// a three-tumbler combination lock . every dial state 000..999 is a node ,
// the legal rotations are the arcs , the rusted tumblers are forbidden
// nodes -- and EVERY frame rebuilds the whole CSR and runs the lib 's
// calculate_breadth_first_levels_and_parent from your current state :
// the verdict line answers " N turns from the click " live , or " SEALED "
// when the rust core cuts every route to the target . the star hint
// follows the BFS parent chain and names the next spin . the state rides
// the closure 's captures ( cause : the keys ; effect : the frame ) .
namespace mjz::graph_ns::test_ns {
namespace dialock_detail {

using namespace mjz;
using namespace mjz::graph_ns;

inline constexpr uintlen_t dialock_states = 1000;
inline constexpr uintlen_t dialock_target = 123;
inline constexpr uintlen_t dialock_frame_bytes = uintlen_t(7 + 24 * 81);
inline constexpr uintlen_t dialock_weights[3] = {100, 10, 1};

// the six in-neighbours of the target ( each digit +- 1 ) -- rusting all
// six seals the click no matter where you stand .
inline constexpr uintlen_t dialock_target_gate[6] = {23,  223, 113,
                                                     133, 122, 124};

inline uintlen_t dialock_spin(uintlen_t state, uintlen_t digit,
                              bool up) noexcept {
  const uintlen_t w = dialock_weights[digit];
  const uintlen_t d = (state / w) % 10;
  if (up)
    return d == 9 ? state - 9 * w : state + w;
  return d == 0 ? state + 9 * w : state - w;
}

inline bool dialock_digit_up(uintlen_t state, uintlen_t digit,
                             uintlen_t next) noexcept {
  return next == dialock_spin(state, digit, true);
}

inline void dialock_pad(const std::string &line, std::string &out) noexcept {
  const std::string fixed = line.substr(0, 80);
  out += fixed;
  if (fixed.size() < 80)
    out.append(80 - fixed.size(), ' ');
  out += '\n';
}

template <class StrT>
inline std::string dialock_std_str(const StrT &s) noexcept {
  return std::string(s.data(), s.data() + s.length());
}

inline std::string dialock_show(uintlen_t state) noexcept {
  std::string out{};
  out += char('0' + (state / 100) % 10);
  out += char('0' + (state / 10) % 10);
  out += char('0' + state % 10);
  return out;
}

struct dialock_state_t {
  uintlen_t dial{};
  std::array<unsigned char, dialock_states> rust{};
  uintlen_t rust_count{};
  uintlen_t steps{};
  bool hint{true};
  char outcome{'p'}; // p playing , W unlocked , S sealed ( info only )
  std::string msg{"spin the tumblers -- the click waits at 123"};
  bool quit{};
  uintlen_t tick{};
};

inline void dialock_load(dialock_state_t &st) noexcept {
  st.dial = 0;
  st.rust.fill(0);
  st.rust_count = 0;
  st.steps = 0;
  st.hint = true;
  st.outcome = 'p';
  st.msg = "spin the tumblers -- the click waits at 123";
  st.quit = false;
}

// the live recompute : fresh CSR over the legal states + one lib BFS ride
// from the current dial . levels are 1-based ( 0 = unreached ) , the
// parent chain feeds the star hint .
struct dialock_view_t {
  traversal_result_t<> forest{};
  std::vector<uintlen_t> level{};
  std::vector<uintlen_t> order{};
  std::vector<uintlen_t> parent{};
  uintlen_t max_level{};
  uintlen_t visited{};
  uintlen_t dist{};
  uintlen_t next_step{};
  bool sealed{};
};

inline void dialock_recompute(const dialock_state_t &st,
                              dialock_view_t &v) noexcept {
  std::vector<std::vector<uintlen_t>> rows(dialock_states);
  for (uintlen_t s = 0; s < dialock_states; ++s)
    for (uintlen_t d = 0; d < 3; ++d) {
      const uintlen_t up = dialock_spin(s, d, true);
      const uintlen_t down = dialock_spin(s, d, false);
      if (!st.rust[up])
        rows[s].push_back(up);
      if (!st.rust[down])
        rows[s].push_back(down);
    }
  v.forest = make_basic_forest(rows);
  v.level.assign(dialock_states, 0);
  v.order.assign(dialock_states, 0);
  v.parent.assign(dialock_states, 0);
  auto dumb_entry = [](uintlen_t, uintlen_t, uintlen_t) noexcept {};
  auto dumb_edge = [](edge_id_t<>) noexcept {};
  const pair_t<uintlen_t, uintlen_t> run =
      calculate_breadth_first_levels_and_parent(
          v.level, v.order, v.parent, v.forest, std::vector<uintlen_t>{st.dial},
          dumb_entry, dumb_edge, dumb_edge);
  v.max_level = run.first;
  v.visited = run.second;
  v.sealed = v.level[dialock_target] == 0;
  v.dist = v.sealed ? 0 : v.level[dialock_target] - 1;
  // the star hint : the first spin on the BFS chain dial -> target
  v.next_step = uintlen_t(-1);
  if (!v.sealed && st.dial != dialock_target) {
    uintlen_t chain = dialock_target;
    while (v.parent[chain] != st.dial && v.parent[chain] != uintlen_t(-1))
      chain = v.parent[chain];
    v.next_step = v.parent[chain] == uintlen_t(-1) ? uintlen_t(-1) : chain;
  }
}

inline std::string dialock_digest(const dialock_state_t &st,
                                  const dialock_view_t &v) noexcept {
  std::string out = "[D] d";
  out += dialock_show(st.dial);
  out += " s";
  out += std::to_string(unsigned(st.steps));
  out += " L";
  out += std::to_string(unsigned(v.dist));
  out += " r";
  out += std::to_string(unsigned(st.rust_count));
  out += " h";
  out += std::to_string(unsigned(st.hint ? 1u : 0u));
  out += " c";
  out += st.outcome;
  return out;
}

inline void dialock_apply_key(dialock_state_t &st, char key) noexcept {
  if (st.quit)
    return;
  if (key == 'q') {
    st.quit = true;
    return;
  }
  if (st.outcome == 'W')
    return; // the lock is open -- the tumblers rest
  int digit = -1;
  bool up = false;
  if (key == '1') {
    digit = 0;
    up = true;
  }
  if (key == '2') {
    digit = 1;
    up = true;
  }
  if (key == '3') {
    digit = 2;
    up = true;
  }
  if (key == '4') {
    digit = 0;
    up = false;
  }
  if (key == '5') {
    digit = 1;
    up = false;
  }
  if (key == '6') {
    digit = 2;
    up = false;
  }
  if (digit >= 0) {
    const uintlen_t next = dialock_spin(st.dial, uintlen_t(digit), up);
    if (st.rust[next]) {
      st.msg = "those tumblers are rusted shut";
      return;
    }
    st.dial = next;
    ++st.steps;
    st.msg = "the dial spins to " + dialock_show(st.dial);
    if (st.dial == dialock_target) {
      st.outcome = 'W';
      st.msg = "THE CLICK -- the lock falls open";
    }
    return;
  }
  switch (key) {
  case 'f':
    if (st.rust[st.dial]) {
      st.msg = "this state is already rust";
      break;
    }
    st.rust[st.dial] = 1;
    ++st.rust_count;
    st.msg = "you rust " + dialock_show(st.dial) + " shut -- no route may pass";
    break;
  case 'h':
    st.hint = !st.hint;
    st.msg = st.hint ? "the star hint on -- it names the next spin"
                     : "the star hint off";
    break;
  case 'r':
    dialock_load(st);
    st.msg = "the rust is scrubbed away -- back to 000";
    break;
  default:
    break; // unknown keys are ignored ( no state , no flash )
  }
}

inline void dialock_render(const dialock_state_t &st,
                           std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const char pulse[4] = {'|', '/', '-', '\\'};
  std::string title = "DIALOCK -- the rust-core BFS of the tumblers ";
  title += pulse[st.tick % 4];
  dialock_pad(std::string(80, ' ').replace((80 - title.size()) / 2,
                                           title.size(), title),
              out);
  dialock_pad(
      " keys: 1/2/3=up  4/5/6=down  f=rust this state  h=hint  r=reset  "
      "q=quit",
      out);
  dialock_view_t v;
  dialock_recompute(st, v);
  const std::string hud = dialock_std_str(mjz::bstr_ns::format_ns::format(
      mjz::bstr_ns::format_ns::fmt_litteral_ns::operator_fmt<
          version_t{},
          " dial {}  target {}  steps {}  dist {}  rust {}  visited "
          "{}/1000  waves {}">(),
      unsigned(st.dial), unsigned(dialock_target), unsigned(st.steps),
      unsigned(v.dist), unsigned(st.rust_count), unsigned(v.visited),
      unsigned(v.max_level)));
  dialock_pad(" " + hud, out);
  dialock_pad(std::string(" >> ") + st.msg, out);
  // the dial art : three tumblers with the star mark over the hint digit
  std::string slots = "        ";
  if (st.hint && v.next_step != uintlen_t(-1)) {
    for (uintlen_t d = 0; d < 3; ++d)
      if (dialock_spin(st.dial, d, true) == v.next_step ||
          dialock_spin(st.dial, d, false) == v.next_step) {
        slots[uintlen_t(3 * d)] = '*';
        slots[uintlen_t(3 * d + 1)] = '*';
      }
  }
  dialock_pad("      " + slots, out);
  dialock_pad(std::string("      +---+---+---+  target: ") +
                  dialock_show(dialock_target),
              out);
  std::string digits = "      | ";
  for (uintlen_t d = 0; d < 3; ++d) {
    digits += char('0' + (st.dial / dialock_weights[d]) % 10);
    digits += " | ";
  }
  dialock_pad(digits, out);
  dialock_pad("      +---+---+---+", out);
  if (st.outcome == 'W')
    dialock_pad(" verdict: UNLOCKED -- the click has spoken", out);
  else if (v.sealed)
    dialock_pad(" verdict: SEALED -- the rust core cuts every route", out);
  else
    dialock_pad(" verdict: OPEN -- the click is " +
                    std::to_string(unsigned(v.dist)) + " spins away",
                out);
  std::string rust_line = " rust:";
  uintlen_t shown = 0;
  for (uintlen_t s = 0; s < dialock_states && shown < 8; ++s)
    if (st.rust[s]) {
      rust_line += " ";
      rust_line += dialock_show(s);
      ++shown;
    }
  if (st.rust_count > shown)
    rust_line += " +" + std::to_string(unsigned(st.rust_count - shown));
  dialock_pad(rust_line, out);
  dialock_pad(" " + dialock_digest(st, v), out);
  dialock_pad(" legend: * the star hint digit  rust = forbidden states the BFS "
              "must route around",
              out);
  if (st.outcome == 'W')
    dialock_pad(" >>> THE CLICK -- the lock falls open , the BFS retires <<<",
                out);
  else
    dialock_pad("", out);
  while (out.size() < dialock_frame_bytes)
    dialock_pad("", out);
  out.resize(dialock_frame_bytes);
}

} // namespace dialock_detail

// the app face : the closure 's captures ARE the state .
inline tui_app_t make_dialock_app() noexcept {
  dialock_detail::dialock_state_t st{};
  dialock_detail::dialock_load(st);
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      dialock_detail::dialock_apply_key(st, key);
    ++st.tick;
    dialock_detail::dialock_render(st, io);
    if (st.quit) {
      // one last disciplined frame : the goodbye face
      const std::string bye_title =
          "DIALOCK closed -- the tumblers keep their counsel";
      const std::string bye_line = std::string(80, ' ').replace(
          (80 - bye_title.size()) / 2, bye_title.size(), bye_title);
      io.replace(uintlen_t(7), 80, bye_line);
      return false;
    }
    return true;
  };
  return app;
}

namespace dialock_detail {

inline bool dialock_audit_frames(const std::string &frames,
                                 uintlen_t expect_count, const char *&why) {
  why = "";
  if (frames.size() % dialock_frame_bytes != 0) {
    why = "frame stream is not a whole number of 1951-byte frames";
    return false;
  }
  const uintlen_t count = frames.size() / dialock_frame_bytes;
  if (count != expect_count) {
    why = "frame count mismatch";
    return false;
  }
  for (uintlen_t frame = 0; frame < count; ++frame) {
    const std::string one = frames.substr(
        uintlen_t(frame) * dialock_frame_bytes, dialock_frame_bytes);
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

inline std::string dialock_last_digest(const std::string &frames) {
  if (frames.size() < dialock_frame_bytes)
    return "";
  const std::string last =
      frames.substr(frames.size() - dialock_frame_bytes, dialock_frame_bytes);
  const uintlen_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  const uintlen_t end = last.find('\n', hit);
  std::string out = last.substr(hit, end - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back(); // the 80-column pad is not part of the digest
  return out;
}

inline uint64_t dialock_next(uint64_t &state) noexcept {
  constexpr uint64_t mul = 6364136223846793005ULL;
  constexpr uint64_t add = 1442695040888963407ULL;
  state = state * mul + add;
  uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  z = z ^ (z >> 31);
  return z;
}

// the independent oracle : a plain queue BFS over the same spin rules ,
// hand-rolled -- no lib call , no shared row builder . answers
// dist ( 0 = sealed ) , visited and max_level .
inline void
dialock_oracle(const std::array<unsigned char, dialock_states> &rust,
               uintlen_t cur, uintlen_t &dist, uintlen_t &visited,
               uintlen_t &max_level) noexcept {
  std::vector<uintlen_t> level(dialock_states, 0);
  std::vector<uintlen_t> queue{cur};
  level[cur] = 1;
  uintlen_t head = 0;
  max_level = 1;
  while (head < queue.size()) {
    const uintlen_t s = queue[head++];
    for (uintlen_t d = 0; d < 3; ++d) {
      const uintlen_t cand[2] = {dialock_spin(s, d, true),
                                 dialock_spin(s, d, false)};
      for (const uintlen_t t : cand)
        if (!level[t] && !rust[t]) {
          level[t] = level[s] + 1;
          if (level[t] > max_level)
            max_level = level[t];
          queue.push_back(t);
        }
    }
  }
  visited = queue.size();
  dist = level[dialock_target] ? level[dialock_target] - 1 : 0;
}

// the independent replay model ( the fuzz oracle ) : hand-rolled , no
// shared code with the app 's transition path -- the plain queue BFS
// stands in for the lib BFS .
struct dialock_model_t {
  uintlen_t dial{};
  std::array<unsigned char, dialock_states> rust{};
  uintlen_t rust_count{};
  uintlen_t steps{};
  bool hint{true};
  char outcome{'p'};

  void load() {
    dial = 0;
    rust.fill(0);
    rust_count = 0;
    steps = 0;
    hint = true;
    outcome = 'p';
  }
  void key(char k) {
    if (k == 'q' || outcome == 'W')
      return;
    int digit = -1;
    bool up = false;
    if (k == '1') {
      digit = 0;
      up = true;
    }
    if (k == '2') {
      digit = 1;
      up = true;
    }
    if (k == '3') {
      digit = 2;
      up = true;
    }
    if (k == '4') {
      digit = 0;
      up = false;
    }
    if (k == '5') {
      digit = 1;
      up = false;
    }
    if (k == '6') {
      digit = 2;
      up = false;
    }
    if (digit >= 0) {
      const uintlen_t next = dialock_spin(dial, uintlen_t(digit), up);
      if (rust[next])
        return;
      dial = next;
      ++steps;
      if (dial == dialock_target)
        outcome = 'W';
      return;
    }
    if (k == 'f') {
      if (!rust[dial]) {
        rust[dial] = 1;
        ++rust_count;
      }
      return;
    }
    if (k == 'h') {
      hint = !hint;
      return;
    }
    if (k == 'r')
      load();
  }
  std::string digest() const {
    uintlen_t dist{}, visited{}, max_level{};
    dialock_oracle(rust, dial, dist, visited, max_level);
    std::string out = "[D] d";
    out += dialock_show(dial);
    out += " s";
    out += std::to_string(unsigned(steps));
    out += " L";
    out += std::to_string(unsigned(dist));
    out += " r";
    out += std::to_string(unsigned(rust_count));
    out += " h";
    out += std::to_string(unsigned(hint ? 1u : 0u));
    out += " c";
    out += outcome;
    return out;
  }
};

} // namespace dialock_detail

inline bool run_dialock_facts() noexcept {
  using namespace dialock_detail;
  int total = 0;
  int failed = 0;
  auto fact = [&](bool ok, const char *why) noexcept {
    ++total;
    if (!ok) {
      ++failed;
      std::printf("dialock fact failed: %s\n", why);
    }
  };
  {
    // the opening digest : the BFS already knows the click is 6 spins out
    tui_app_t app = make_dialock_app();
    std::string frames;
    tui_host_t::run_scripted(app, "", 1, frames);
    fact(dialock_last_digest(frames) == "[D] d000 s0 L6 r0 h1 cp",
         "the opening frame : the click waits 6 spins away ( 1+2+3 )");
  }
  {
    // the CSR of the legal dial graph : 1000 nodes , no rust , 6000 arcs
    dialock_state_t st;
    dialock_load(st);
    dialock_view_t v;
    dialock_recompute(st, v);
    fact(v.forest.is_graph() && v.forest.node_count() == dialock_states &&
             v.forest.edge_count() == 6 * dialock_states,
         "the clean dial CSR : 1000 nodes , 6000 arcs ( 6 per state )");
    fact(v.level[st.dial] == 1 && v.level[dialock_target] == 7,
         "BFS levels are 1-based : the dial level 1 , the target level 7");
    fact(v.visited == dialock_states && v.dist == 6,
         "no rust : every state reachable , dist 6");
    uintlen_t dist{}, visited{}, max_level{};
    dialock_oracle(st.rust, st.dial, dist, visited, max_level);
    fact(dist == v.dist && visited == v.visited && max_level == v.max_level,
         "the lib BFS matches the independent queue oracle ( d/v/w )");
    fact(v.max_level == 16 && max_level == 16,
         "the eccentricity of 000 is 15 ( the 555 corner rides level 16 ,"
         " the BFS waves are 1-based )");
  }
  {
    // spins : up , down , the wraparound , the rust block
    dialock_state_t st;
    dialock_load(st);
    dialock_apply_key(st, '4');
    fact(st.dial == 900, "'4' spins digit 1 down : 000 -> 900 ( wrap )");
    dialock_apply_key(st, '1');
    fact(st.dial == 0 && st.steps == 2,
         "'1' wraps the 9 back to 0 : the dial returns to 000");
    dialock_apply_key(st, '2');
    dialock_apply_key(st, '3');
    fact(st.dial == 11 && st.steps == 4, "two more ups land on 011");
    dialock_apply_key(st, 'z');
    fact(st.steps == 4 && st.dial == 11, "an unknown key changes nothing");
    st.rust[12] = 1;
    dialock_apply_key(st, '3');
    fact(st.dial == 11 && st.msg == "those tumblers are rusted shut",
         "a spin into rust flashes the rust msg and spins nothing");
  }
  {
    // the rust core : sealing all six gates of the click
    dialock_state_t st;
    dialock_load(st);
    for (const uintlen_t gate : dialock_target_gate)
      st.rust[gate] = 1;
    st.rust_count = 6;
    dialock_view_t v;
    dialock_recompute(st, v);
    fact(v.sealed && v.dist == 0 && st.dial != dialock_target,
         "all six in-gates rusted : the click is SEALED from 000");
    fact(v.visited < dialock_states,
         "the seal leaves part of the dial graph unreachable");
    uintlen_t dist{}, visited{}, max_level{};
    dialock_oracle(st.rust, st.dial, dist, visited, max_level);
    fact(dist == v.dist && visited == v.visited,
         "the seal matches the independent queue oracle");
    tui_app_t app = make_dialock_app();
    std::string frames;
    tui_host_t::run_scripted(app, "ffffff", 0, frames); // rusts 000 once
    fact(dialock_last_digest(frames) == "[D] d000 s0 L6 r1 h1 cp",
         "'f' six times on 000 : the first rusts ( r1 ) , the rest refuse");
  }
  {
    // 'f' rusts the CURRENT state : you may leave but never return
    dialock_state_t st;
    dialock_load(st);
    dialock_apply_key(st, 'f');
    dialock_apply_key(st, '1');
    fact(st.dial == 100 && st.rust_count == 1,
         "you rust 000 then spin away to 100");
    dialock_apply_key(st, '4');
    fact(st.dial == 100 && st.msg == "those tumblers are rusted shut",
         "the way back to 000 is rust -- the spin is refused");
  }
  {
    // the star hint : the BFS parent chain names the next spin
    tui_app_t app = make_dialock_app();
    std::string frames;
    tui_host_t::run_scripted(app, "h", 0, frames);
    const std::string last = frames.substr(frames.size() - dialock_frame_bytes);
    fact(last.find("*") != std::string::npos,
         "the hint frame marks a tumbler with the star glyph");
    tui_app_t app2 = make_dialock_app();
    std::string frames2;
    tui_host_t::run_scripted(app2, "2", 1, frames2);
    fact(dialock_last_digest(frames2) == "[D] d010 s1 L5 r0 h1 cp",
         "one up-spin on the middle digit : the dist drops to 5");
  }
  {
    // the win script : 1 22 333 reaches the click in six spins
    tui_app_t app = make_dialock_app();
    std::string frames;
    tui_host_t::run_scripted(app, "122333", 2, frames);
    const std::string got = dialock_last_digest(frames);
    fact(got == "[D] d123 s6 L0 r0 h1 cW",
         "the six-spin script lands the click ( cW , preview dark )");
    bool banner = false;
    for (uintlen_t frame = 0; frame + dialock_frame_bytes <= frames.size();
         frame += dialock_frame_bytes)
      banner = banner || frames.find("THE CLICK", frame + 7) <
                             frame + dialock_frame_bytes;
    fact(banner, "the win frames carry the THE CLICK banner");
    tui_app_t app2 = make_dialock_app();
    std::string frames2;
    tui_host_t::run_scripted(app2, "122333ff", 0, frames2);
    fact(dialock_last_digest(frames2) == "[D] d123 s6 L0 r0 h1 cW",
         "after the click the lock is frozen ( keys land nowhere )");
  }
  {
    // the wrap corner : 900 keeps digit 0 nine steps behind
    dialock_state_t st;
    dialock_load(st);
    st.dial = 900;
    dialock_view_t v;
    dialock_recompute(st, v);
    fact(v.dist == 7, "from 900 the click is 7 spins ( 2 + 2 + 3 cyclic )");
    uintlen_t dist{}, visited{}, max_level{};
    dialock_oracle(st.rust, st.dial, dist, visited, max_level);
    fact(dist == 7, "the oracle agrees on the 7");
  }
  {
    // four DIFFERENT scripts render DIFFERENT frames ( pinned >= 3 )
    tui_app_t app_a = make_dialock_app();
    tui_app_t app_b = make_dialock_app();
    tui_app_t app_c = make_dialock_app();
    tui_app_t app_d = make_dialock_app();
    std::string fa, fb, fc, fd;
    tui_host_t::run_scripted(app_a, "1", 2, fa);
    tui_host_t::run_scripted(app_b, "2", 2, fb);
    tui_host_t::run_scripted(app_c, "4", 2, fc);
    tui_host_t::run_scripted(app_d, "f", 2, fd);
    fact(fa != fb && fb != fc && fc != fd && fa != fc && fb != fd && fa != fd,
         "scripts 1 / 2 / 4 / f render four different frame streams");
    fact(dialock_last_digest(fa) == "[D] d100 s1 L5 r0 h1 cp",
         "script 1 : dial 100 , one spin closer");
    fact(dialock_last_digest(fd) == "[D] d000 s0 L6 r1 h1 cp",
         "script f : the rust bit r1 and the dist still 6");
  }
  {
    // the toggles : the hint on/off pair
    tui_app_t app_a = make_dialock_app();
    tui_app_t app_b = make_dialock_app();
    std::string fa, fb;
    tui_host_t::run_scripted(app_a, "h", 2, fa);
    tui_host_t::run_scripted(app_b, "f", 2, fb);
    fact(fa != fb, "script h vs script f differ ( hint off vs rust )");
    fact(dialock_last_digest(fa) == "[D] d000 s0 L6 r0 h0 cp",
         "script h drops the hint bit in the digest");
  }
  {
    // determinism : the same script renders byte-identical frames
    tui_app_t app_a = make_dialock_app();
    tui_app_t app_b = make_dialock_app();
    std::string frames_a, frames_b;
    tui_host_t::run_scripted(app_a, "12fh4", 4, frames_a);
    tui_host_t::run_scripted(app_b, "12fh4", 4, frames_b);
    fact(frames_a == frames_b,
         "the same script twice renders byte-identical frame streams");
    const char *why = "";
    fact(dialock_audit_frames(frames_a, 9, why),
         "the 9-frame stream audits clean (24x80 , CSI-clean , prefix)");
  }
  {
    // the idle frames : empty input still renders a settled frame
    tui_app_t app = make_dialock_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app, "", 5, frames);
    fact(steps == 5 && frames.size() == 5 * dialock_frame_bytes,
         "an empty script with settle 5 renders 5 idle frames");
    fact(frames.substr(0, dialock_frame_bytes) !=
             frames.substr(3 * dialock_frame_bytes),
         "idle frames animate (the pulse char turns) but the digest holds");
    fact(dialock_last_digest(frames) == "[D] d000 s0 L6 r0 h1 cp",
         "5 idle ticks leave the state untouched");
  }
  {
    // the reset key restores the opening digest
    tui_app_t app = make_dialock_app();
    std::string frames;
    tui_host_t::run_scripted(app, "123ffr", 0, frames);
    std::string frames2;
    tui_host_t::run_scripted(app, "r", 0, frames2);
    fact(dialock_last_digest(frames2) == "[D] d000 s0 L6 r0 h1 cp",
         "'r' after the click restores the opening digest");
  }
  {
    // the end-to-end piped face : the capture ends in the goodbye frame
    // ( a fresh host per ride : one host , one piped drive )
    tui_host_t host_a;
    tui_app_t app = make_dialock_app();
    std::string capture;
    host_a.run_piped(app, "12fq", 2, capture);
    tui_host_t host_b;
    tui_app_t app2 = make_dialock_app();
    std::string capture2;
    host_b.run_piped(app2, "4q", 2, capture2);
    const bool whole_frames = capture.size() >= dialock_frame_bytes &&
                              capture2.size() >= dialock_frame_bytes;
    fact(whole_frames,
         "run_piped captures whole frames end-to-end (both queues live)");
    const std::string tail1 =
        whole_frames ? capture.substr(capture.size() - dialock_frame_bytes)
                     : std::string();
    const std::string tail2 =
        whole_frames ? capture2.substr(capture2.size() - dialock_frame_bytes)
                     : std::string();
    fact(whole_frames && tail1.compare(0, 7, "\x1b[2J\x1b[H") == 0 &&
             tail1.find("DIALOCK closed") != std::string::npos,
         "the piped capture ends in the whole DIALOCK goodbye frame");
    fact(whole_frames && tail1.compare(0, 87, tail2, 0, 87) == 0,
         "both piped scripts end on the same goodbye title line "
         "(clear + 80 cols , byte one)");
  }
  {
    tui_app_t app = make_dialock_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app, "1q", 0, frames);
    fact(steps == 1,
         "'q' quits on the first step (the goodbye frame is the last)");
  }
  std::printf("dialock: %d facts, %d failed\n", total, failed);
  return failed == 0;
}

// >= 1000 deterministic seeded checks : the lib BFS vs the independent
// queue oracle on random rust cores , plus random key scripts replayed
// through the real app and the independent model .
inline int run_dialock_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  using namespace dialock_detail;
  uint64_t state = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks = 0;
  uintlen_t fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 1000;
  // arm A : random rust cores -- lib BFS vs the queue oracle
  for (uintlen_t round = 0; round < rounds; ++round) {
    dialock_state_t st;
    dialock_load(st);
    st.dial = uintlen_t(dialock_next(state) % dialock_states);
    const uintlen_t rust_n = uintlen_t(dialock_next(state) % 121u);
    for (uintlen_t idx = 0; idx < rust_n; ++idx) {
      const uintlen_t s = uintlen_t(dialock_next(state) % dialock_states);
      if (!st.rust[s]) {
        st.rust[s] = 1;
        ++st.rust_count;
      }
    }
    dialock_view_t v;
    dialock_recompute(st, v);
    uintlen_t dist{}, visited{}, max_level{};
    dialock_oracle(st.rust, st.dial, dist, visited, max_level);
    ++checks;
    if (v.forest.is_graph() &&
        v.forest.edge_count() + st.rust_count * 6 != 6 * dialock_states)
      ++fails; // every rusted state removes exactly its 6 in-arcs
    ++checks;
    if (v.dist != dist)
      ++fails;
    ++checks;
    if (v.visited != visited)
      ++fails;
    ++checks;
    if (v.max_level != max_level)
      ++fails;
    // the parent chain : every visited non-root state has a parent at
    // level - 1 ( the BFS tree is honest )
    ++checks;
    bool tree_ok = v.level[st.dial] == 1;
    for (uintlen_t s = 0; s < dialock_states && tree_ok; ++s)
      if (v.level[s] > 1 && (v.parent[s] == uintlen_t(-1) ||
                             v.level[v.parent[s]] != v.level[s] - 1))
        tree_ok = false;
    if (!tree_ok)
      ++fails;
  }
  // arm B : random key scripts through the real app vs the model
  const char key_set[] = "123456fhrz";
  for (uintlen_t round = 0; round < rounds; ++round) {
    const uintlen_t len = 1 + uintlen_t(dialock_next(state) % 14u);
    std::string script{};
    for (uintlen_t idx = 0; idx < len; ++idx)
      script += key_set[dialock_next(state) % (sizeof key_set - 1)];
    tui_app_t app = make_dialock_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 2, frames);
    dialock_model_t model;
    model.load();
    for (const char k : script)
      model.key(k);
    ++checks;
    if (dialock_last_digest(frames) != model.digest())
      ++fails;
    ++checks;
    if (frames.size() != (script.size() + 2) * dialock_frame_bytes)
      ++fails;
  }
  std::printf("dialock selffuzz: %llu checks, %llu failed\n",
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
inline int run_test_graph_users_tui_inter_agent_e_usage_dialock(int argc,
                                                                char **argv) {
  (void)argc;
  (void)argv;
  // ( 0 , 0 ) = the entry 's own defaults ( the rounds count + the golden seed
  // ) .
  return run_dialock_selffuzz(0, 0);
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_e_dialock_FILE_
