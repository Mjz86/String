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
// usage_fuseewind.hpp -- ROUND 2 / project 2 of agent_a THE CLOCKWORK
// ORRERY : FUSEEWIND , the chain-barrel balance duel . the mainspring 's
// torque T decays one tooth per beat , the fusee 's six rings ( each a
// node with its own chain bite + cone taper ) re-price the line , and the
// escape wheel 's beat stays TRUE only while the amplitude T*10/L rides
// the band . EVERY step re-runs the lib dijkstra
// ( calculate_shortest_positive_path_distanced ) over the live 8-node
// CSR -- the chain rides ONE ring at a time ( the ring row the player
// slides with h/l ) , the maintaining-power arc ( barrel->escape , weight
// 12 ) always stands behind it , and the kernel answers which path
// carries the train ( at the great ring the maintaining power wins -- the
// parents say so ) . the keys slide the chain ( h/l , a/d , j/k ) , wind
// ( 'w' : T back to 20 but the train stands 3 beats -- the maintaining
// power holds the time ) , toggle the distance pane ( 'g' ) , reset ,
// quit . cause : the keys move the chain head + the torque ; effect :
// the fresh dijkstra re-prices the line L , the amplitude answers , the
// beat column re-draws .
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_live_comp_agent_a_fuseewind_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_live_comp_agent_a_fuseewind_FILE_
#include "../../../../dijkstra.hpp"
#include "../../../tui_host.hpp"

namespace mjz::graph_ns::test_ns {
namespace fuseewind_detail {

using namespace mjz;
using namespace mjz::graph_ns;

using fw_forest_t = traversal_result_t<version_t{}>;
using fw_dist_t = uintlen_t;

inline constexpr uintlen_t fw_nodes = 8; // 0 barrel , 1..6 rings , 7 escape
inline constexpr uintlen_t fw_frame_bytes = uintlen_t(7 + 24 * 81);
inline constexpr fw_dist_t fw_maintain = 12; // the keeping-going arc 's cost

// the fusee 's own arithmetic : the chain bite per ring + the cone taper
// per ring ( the outer ring is fine + steep , the great ring is heavy ) .
// the line cost per ring if the chain rode it alone : 14 9 8 8 8 8 -- the
// maintaining power ( 12 ) wins ONLY at the great ring k=0 ( 14 > 12 ) .
inline constexpr fw_dist_t fw_bite[6] = {1, 2, 3, 4, 5, 6};
inline constexpr fw_dist_t fw_taper[6] = {13, 7, 5, 4, 3, 2};
inline constexpr fw_dist_t fw_line[6] = {12, 9, 8, 8, 8, 8};

// the live CSR : node 0 's row = [ the ridden ring node , 7 ] ( the chain
// arc then the maintaining-power arc ) , the ridden ring 's row = [ 7 ] .
// the chain head k ( 0..5 ) rides ring NODE k+1 .
inline std::vector<std::vector<uintlen_t>> fw_rows(uintlen_t ring) noexcept {
  std::vector<std::vector<uintlen_t>> rows(fw_nodes);
  rows[0].push_back(ring + 1);
  rows[0].push_back(7);
  rows[ring + 1].push_back(7);
  return rows;
}

// the edge weights in exactly the order make_basic_forest numbers them :
// node 0 's two arcs ( bite [ ring ] then the maintaining 12 ) , then the
// ring 's taper arc .
inline std::vector<fw_dist_t> fw_weights(uintlen_t ring) noexcept {
  return {fw_bite[ring], fw_maintain, fw_taper[ring]};
}

// THE LIVE KERNEL : the fresh dijkstra from the barrel over the live CSR .
inline std::pair<std::vector<uintlen_t>, std::vector<fw_dist_t>>
fw_price(uintlen_t ring) noexcept {
  const fw_forest_t forest = make_basic_forest<version_t{}>(fw_rows(ring));
  auto [parents, dists] =
      calculate_shortest_positive_path_distanced<version_t{}>(
          uintlen_t(0), forest, fw_weights(ring));
  return {std::move(parents), std::move(dists)};
}

inline fw_dist_t fw_line_of(uintlen_t ring) noexcept {
  return fw_price(ring).second[7];
}

struct fw_state_t {
  uintlen_t ring{0};    // the chain head : the ridden ring 0..5
  uintlen_t torque{20}; // T : the mainspring 's remaining teeth
  uintlen_t beats{};    // the true beats banked
  uintlen_t errs{};     // the out-of-band beats
  uintlen_t streak{};   // the consecutive out-of-band beats
  uintlen_t frozen{};   // the winding standstill ( beats of no decay )
  uintlen_t tick{};
  bool pane{false};
  bool quit{false};
  std::string msg{"wind the true beat -- the amplitude must hold the band"};

  fw_dist_t line() const noexcept { return fw_line_of(ring); }
  fw_dist_t ampl() const noexcept {
    return fw_dist_t(torque * 10 / fw_line_of(ring));
  }
  char outcome() const noexcept {
    if (streak >= 3 || torque == 0)
      return 'L';
    if (beats >= 16)
      return 'W';
    return 'p';
  }
};

inline void fw_load(fw_state_t &st) noexcept {
  st.ring = 0;
  st.torque = 20;
  st.beats = 0;
  st.errs = 0;
  st.streak = 0;
  st.frozen = 0;
  st.tick = 0;
  st.pane = false;
  st.quit = false;
  st.msg = "wind the true beat -- the amplitude must hold the band";
}

inline void fw_beat(fw_state_t &st) noexcept {
  if (st.outcome() != 'p')
    return;
  if (st.frozen) {
    --st.frozen;
    return;
  }
  if (st.torque)
    --st.torque;
  const fw_dist_t a = st.ampl();
  if (a >= 7 && a <= 15) {
    ++st.beats;
    st.streak = 0;
  } else {
    ++st.errs;
    ++st.streak;
  }
}

inline void fw_apply_key(fw_state_t &st, char key) noexcept {
  switch (key) {
  case 'h':
  case 'a':
  case 'j':
    if (st.ring) {
      --st.ring;
      st.msg = std::string("the chain slips to ring ") + char('0' + st.ring) +
               " ( the heavy end )";
    } else {
      st.msg = "the chain already rides the great ring";
    }
    return;
  case 'l':
  case 'd':
  case 'k':
    if (st.ring < 5) {
      ++st.ring;
      st.msg = std::string("the chain climbs to ring ") + char('0' + st.ring) +
               " ( the fine end )";
    } else {
      st.msg = "the chain already rides the fine ring";
    }
    return;
  case 'w':
    if (st.outcome() != 'p') {
      st.msg = "the duel is over -- 'r' resets the bench";
      return;
    }
    st.torque = 20;
    st.frozen = 3;
    st.streak = 0;
    st.msg = "WOUND -- the train stands 3 beats on the maintaining power";
    return;
  case 'g':
    st.pane = !st.pane;
    st.msg = st.pane ? "the distance pane is up ( the fresh dijkstra )"
                     : "the distance pane is down";
    return;
  case 'r':
    fw_load(st);
    return;
  case 'q':
    st.quit = true;
    return;
  default:
    if (key == '.' || key == ' ')
      st.msg = "the beat passes";
    else
      st.msg = std::string("the key '") + key +
               "' is not on the bench -- try hl w g r q";
    return;
  }
}

inline void fw_pad(std::string &out, const std::string &text) noexcept {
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

inline void fw_render(const fw_state_t &st, std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const char pulse[4] = {'|', '/', '-', '\\'};
  std::string title = "FUSEEWIND -- the chain-barrel balance duel ";
  title += pulse[st.tick % 4];
  fw_pad(out, std::string(80, ' ').replace((80 - title.size()) / 2,
                                           title.size(), title));
  fw_pad(out, "");
  fw_pad(out, " keys: h/l=slide chain ( a/d j/k too ) w=wind ( 3-beat stand )"
              " g=pane r=reset q=quit");
  fw_pad(out, "");
  const auto [parents, dists] = fw_price(st.ring);
  const fw_dist_t line = dists[7];
  const fw_dist_t ampl = fw_dist_t(st.torque * 10 / line);
  const bool maintaining = parents[7] == 0 && st.ring != 0;
  { // the fusee : the six rings , the chain 's ridden ring marked
    std::string band(80, ' ');
    for (uintlen_t k{}; k < 6; ++k) {
      const uintlen_t col = 4 + k * 12;
      band[col] = char('0' + k);
      band[col + 1] = st.ring == k ? '=' : '-';
      band[col + 2] = st.ring == k ? '=' : '-';
    }
    band[76] = '7';
    fw_pad(out, band);
    fw_pad(out, " the fusee: 0..5 the rings , == the ridden ring , 7 the"
                " escape wheel");
  }
  fw_pad(out, "");
  { // the beat dial : the amplitude against the band
    std::string dial(80, ' ');
    const uintlen_t acol = ampl > 19 ? 78 : uintlen_t(ampl * 4);
    dial[0] = '[';
    dial[29] = '|'; // the band floor 7*4=28 -- mark col 28
    dial[61] = '|'; // the band ceil 15*4=60 -- mark col 60
    dial[62] = ']';
    if (acol < 79)
      dial[acol] = ampl >= 7 && ampl <= 15 ? 'A' : 'x';
    fw_pad(out, dial);
    fw_pad(out, " the beat: A=amplitude in band |7..15| , x=out of band ( the"
                " escapement)");
    fw_pad(out,
           "        risks stoppage : 3 consecutive x beats stop the train");
  }
  fw_pad(out, "");
  fw_pad(out, " ring " + std::string(1, char('0' + st.ring)) + " | line L " +
                  std::to_string(unsigned(line)) + " | torque T " +
                  std::to_string(unsigned(st.torque)) + " | amplitude A " +
                  std::to_string(unsigned(ampl)) +
                  (st.frozen ? " | WINDING ( the train stands )" : ""));
  fw_pad(out, " true beats " + std::to_string(unsigned(st.beats)) +
                  "/16 |"
                  " err beats " +
                  std::to_string(unsigned(st.errs)) + " | streak " +
                  std::to_string(unsigned(st.streak)) + " | tick " +
                  std::to_string(unsigned(st.tick)));
  fw_pad(out, maintaining ? " the maintaining power carries the train ( the"
                            " barrel arc won )"
                          : " the chain path carries the train ( the ring arc"
                            " won )");
  fw_pad(out, "");
  if (st.pane) {
    std::string row = " pane: dist ";
    for (uintlen_t n{}; n < fw_nodes; ++n) {
      row += dists[n] == fw_dist_t(~fw_dist_t())
                 ? std::string("- ")
                 : std::to_string(unsigned(dists[n])) + " ";
    }
    fw_pad(out, row);
    std::string prow = "       parents ";
    for (uintlen_t n{}; n < fw_nodes; ++n)
      prow += std::to_string(unsigned(parents[n])) + " ";
    fw_pad(out, prow);
    fw_pad(out, " the kernel: calculate_shortest_positive_path_distanced");
  } else {
    fw_pad(out, " the fusee law: L(chain k) = bite + taper per ring , the");
    fw_pad(out, " maintaining arc ( 0->7 , 12 ) stands behind it -- at the");
    fw_pad(out, " great ring the maintaining power wins the dijkstra .");
  }
  fw_pad(out, "");
  if (st.outcome() == 'W')
    fw_pad(out, " THE PATRON IS SATISFIED -- 16 true beats , the watch rides");
  else if (st.outcome() == 'L')
    fw_pad(out, " THE TRAIN STOPPED -- the beat went false , 'r' resets");
  else
    fw_pad(out, std::string(" note: ") + st.msg);
  std::string digest = "[D] k";
  digest += char('0' + st.ring);
  digest += " T";
  digest += std::to_string(unsigned(st.torque));
  digest += " L";
  digest += std::to_string(unsigned(line));
  digest += " A";
  digest += std::to_string(unsigned(ampl));
  digest += " b";
  digest += std::to_string(unsigned(st.beats));
  digest += " e";
  digest += std::to_string(unsigned(st.errs));
  digest += " s";
  digest += std::to_string(unsigned(st.streak));
  digest += " f";
  digest += std::to_string(unsigned(st.frozen));
  digest += " o";
  digest += st.outcome();
  fw_pad(out, digest);
  while (out.size() < fw_frame_bytes)
    fw_pad(out, "");
  out.resize(fw_frame_bytes);
}

inline bool fw_audit_frames(const std::string &frames, uintlen_t expect_count,
                            const char *&why) noexcept {
  why = "";
  if (frames.size() % fw_frame_bytes != 0) {
    why = "frame stream is not a whole number of 1951-byte frames";
    return false;
  }
  const uintlen_t count = frames.size() / fw_frame_bytes;
  if (count != expect_count) {
    why = "frame count mismatch";
    return false;
  }
  for (uintlen_t frame = 0; frame < count; ++frame) {
    const std::string one =
        frames.substr(uintlen_t(frame) * fw_frame_bytes, fw_frame_bytes);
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

inline std::string fw_last_digest(const std::string &frames) noexcept {
  if (frames.size() < fw_frame_bytes)
    return "";
  const std::string last =
      frames.substr(frames.size() - fw_frame_bytes, fw_frame_bytes);
  const uintlen_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  const uintlen_t end = last.find('\n', hit);
  std::string out = last.substr(hit, end - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}

inline uint64_t fw_next(uint64_t &state) noexcept {
  constexpr uint64_t mul = 6364136223846793005ULL;
  constexpr uint64_t add = 1442695040888963407ULL;
  state = state * mul + add;
  uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  z = z ^ (z >> 31);
  return z;
}

// THE INDEPENDENT MODEL : the whole duel re-derived with the author 's own
// three-edge bellman-ford ( no lib types , no lib calls ) .
// the model 's own arithmetic tables ( literals , no shared state ) :
// the three-edge bellman-ford answers the same line the kernel does .
struct fw_model_t {
  static constexpr uint64_t mbite[6] = {1, 2, 3, 4, 5, 6};
  static constexpr uint64_t mtaper[6] = {13, 7, 5, 4, 3, 2};
  static constexpr uint64_t mmaintain = 12;

  uintlen_t ring{0};
  uintlen_t torque{20};
  uintlen_t beats{};
  uintlen_t errs{};
  uintlen_t streak{};
  uintlen_t frozen{};
  uintlen_t tick{};

  static uint64_t my_line(uint64_t r) noexcept {
    const uint64_t chain = mbite[r] + mtaper[r];
    return chain < mmaintain ? chain : mmaintain;
  }
  uint64_t ampl() const noexcept { return torque * 10 / my_line(ring); }
  char outcome() const noexcept {
    if (streak >= 3 || torque == 0)
      return 'L';
    if (beats >= 16)
      return 'W';
    return 'p';
  }
  void beat() noexcept {
    if (outcome() != 'p')
      return;
    if (frozen) {
      --frozen;
      return;
    }
    if (torque)
      --torque;
    const uint64_t a = ampl();
    if (a >= 7 && a <= 15) {
      ++beats;
      streak = 0;
    } else {
      ++errs;
      ++streak;
    }
  }
  void reset() noexcept {
    ring = 0;
    torque = 20;
    beats = 0;
    errs = 0;
    streak = 0;
    frozen = 0;
  }
  void step(char k) noexcept {
    switch (k) {
    case 'h':
    case 'a':
    case 'j':
      if (ring)
        --ring;
      break;
    case 'l':
    case 'd':
    case 'k':
      if (ring < 5)
        ++ring;
      break;
    case 'w':
      if (outcome() == 'p') {
        torque = 20;
        frozen = 3;
        streak = 0;
      }
      break;
    case 'r':
      reset();
      break;
    case 'g':
      break; // the pane carries no duel state
    default:
      break;
    }
    beat();
    ++tick;
  }
  std::string digest() const noexcept {
    std::string out = "[D] k";
    out += char('0' + ring);
    out += " T";
    out += std::to_string(unsigned(torque));
    out += " L";
    out += std::to_string(unsigned(my_line(ring)));
    out += " A";
    out += std::to_string(unsigned(ampl()));
    out += " b";
    out += std::to_string(unsigned(beats));
    out += " e";
    out += std::to_string(unsigned(errs));
    out += " s";
    out += std::to_string(unsigned(streak));
    out += " f";
    out += std::to_string(unsigned(frozen));
    out += " o";
    out += outcome();
    return out;
  }
};

} // namespace fuseewind_detail

// the app face : the closure 's captures ARE the duel state .
inline tui_app_t make_fuseewind_app() noexcept {
  fuseewind_detail::fw_state_t st{};
  fuseewind_detail::fw_load(st);
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      fuseewind_detail::fw_apply_key(st, key);
    ++st.tick;
    fuseewind_detail::fw_beat(st);
    fuseewind_detail::fw_render(st, io);
    if (st.quit) {
      const std::string bye_title = "FUSEEWIND closed -- the spring rests";
      const std::string bye_line = std::string(80, ' ').replace(
          (80 - bye_title.size()) / 2, bye_title.size(), bye_title);
      io.replace(uintlen_t(7), 80, bye_line);
      return false;
    }
    return true;
  };
  return app;
}

namespace fuseewind_detail {

inline int fw_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  if (!ok) {
    ++failed;
    std::printf("fuseewind: %s ... FAIL\n", desc);
  } else {
    std::printf("fuseewind: %s ... PASS\n", desc);
  }
  return ok ? 0 : 1;
}

inline int run_fuseewind_facts() noexcept {
  using namespace fuseewind_detail;
  int total = 0;
  int failed = 0;
  const fw_dist_t inf = fw_dist_t(~fw_dist_t());

  // the fusee arithmetic : the line per ring , the kernel vs the pinned
  // table ( the maintaining power wins only at the great ring )
  {
    bool table = true;
    for (uintlen_t k{}; k < 6; ++k)
      table = table && fw_line_of(k) == fw_line[k];
    fw_fact(table,
            "the line table : dijkstra prices the six rings 12 9 8 8 8 8 "
            "( the maintaining power carries the great ring )",
            total, failed);
  }
  {
    // the great ring : the maintaining power wins -- parents [ 7 ] == 0
    const auto [p0, d0] = fw_price(0);
    bool great = p0[7] == 0 && d0[7] == fw_maintain && d0[0] == 0;
    // every other ring : the chain arc wins -- parents [ 7 ] == ring+1
    bool chain = true;
    for (uintlen_t k = 1; k < 6; ++k) {
      const auto [pk, dk] = fw_price(k);
      chain = chain && pk[7] == k + 1 && dk[7] == fw_line[k];
    }
    fw_fact(great && chain,
            "the path law : at the great ring the maintaining power carries "
            "( parent 0 ) , elsewhere the chain arc ( parent = the ring "
            "node )",
            total, failed);
  }
  {
    // the census + the unreachables : only the ridden ring node + the
    // escape are reachable from the barrel
    const fw_forest_t forest = make_basic_forest<version_t{}>(fw_rows(3));
    fw_fact(forest.is_graph() && forest.node_count() == fw_nodes &&
                forest.edge_count() == 3,
            "the live CSR : 8 nodes over 3 arcs ( the chain , the taper , "
            "the maintaining power )",
            total, failed);
    const auto [p, d] = fw_price(3);
    bool unreach = d[1] == inf && d[2] == inf && d[3] == inf && d[5] == inf &&
                   d[6] == inf && d[4] == fw_bite[3] && d[7] == fw_line[3];
    fw_fact(unreach && d[0] == 0,
            "the unreachables : the ridden ring node sits at its bite ( 4 ) "
            "and the escape at the line ( 8 ) -- the idle ring nodes stay at "
            "the inf sentinel",
            total, failed);
  }
  {
    // the amplitude almanac : A = T*10/L at the pinned posts
    fw_state_t st;
    fw_load(st);
    fw_fact(st.ampl() == 16,
            "the opening amplitude : T20 over L12 ( the great ring ) = 16 "
            "-- just over the band 's ceiling , the opening beat errs",
            total, failed);
    st.ring = 2;
    fw_fact(st.ampl() == 25,
            "ring 2 at T20 : A = 200/8 = 25 ( the fine rings run hot )", total,
            failed);
    st.ring = 2;
    st.torque = 6;
    fw_fact(st.ampl() == 7,
            "ring 2 at T6 : A = 60/8 = 7 -- the mid cone holds the band 's "
            "floor",
            total, failed);
  }
  {
    // the idle duel : no keys , the spring decays into the stop
    tui_app_t app = make_fuseewind_app();
    std::string frames;
    tui_host_t::run_scripted(app, "", 5, frames);
    fw_fact(fw_last_digest(frames) == "[D] k0 T15 L12 A12 b5 e0 s0 f0 op",
            "5 idle beats : T15 , A12 in-band , five true beats banked", total,
            failed);
  }
  {
    tui_app_t app = make_fuseewind_app();
    std::string frames;
    tui_host_t::run_scripted(app, "l", 0, frames);
    fw_fact(fw_last_digest(frames) == "[D] k1 T19 L9 A21 b0 e1 s1 f0 op",
            "a single 'l' : the chain climbs ring 1 , A=21 out of band", total,
            failed);
  }
  {
    // the wind : the maintaining power holds the train 3 beats
    tui_app_t app = make_fuseewind_app();
    std::string frames;
    tui_host_t::run_scripted(app, "w...", 0, frames);
    fw_fact(fw_last_digest(frames) == "[D] k0 T19 L12 A15 b1 e0 s0 f0 op",
            "script w... : the wound spring stands 3 beats ( frozen 3->0 ) "
            "then the first true beat lands",
            total, failed);
  }
  {
    // the decay : ten idle beats stay true
    tui_app_t app = make_fuseewind_app();
    std::string frames;
    tui_host_t::run_scripted(app, "..........", 0, frames);
    fw_fact(fw_last_digest(frames) == "[D] k0 T10 L12 A8 b10 e0 s0 f0 op",
            "10 idle beats : T10 , A8 -- the whole decay stays in band", total,
            failed);
  }
  {
    tui_app_t app = make_fuseewind_app();
    std::string frames;
    tui_host_t::run_scripted(app, ".............", 0, frames);
    fw_fact(fw_last_digest(frames) == "[D] k0 T7 L12 A5 b11 e2 s2 f0 op",
            "13 idle beats : T7 , A5 out of band twice ( streak 2 , the "
            "stoppage one beat away )",
            total, failed);
    tui_app_t app2 = make_fuseewind_app();
    std::string frames2;
    tui_host_t::run_scripted(app2, "..............", 0, frames2);
    fw_fact(fw_last_digest(frames2) == "[D] k0 T6 L12 A5 b11 e3 s3 f0 oL",
            "14 idle beats : the stoppage ( 3 consecutive false beats , "
            "outcome L )",
            total, failed);
    const std::string last =
        frames2.substr(frames2.size() - fw_frame_bytes, fw_frame_bytes);
    fw_fact(last.find("THE TRAIN STOPPED") != std::string::npos,
            "the stopped frame carries the THE TRAIN STOPPED banner", total,
            failed);
  }
  {
    // THE WIN : ride the great ring while the spring is strong , slide the
    // cone as it decays , wind once at the tail , slide home , bank 16
    tui_app_t app = make_fuseewind_app();
    std::string frames;
    tui_host_t::run_scripted(app, "...........ll.w.hh..", 0, frames);
    fw_fact(fw_last_digest(frames) == "[D] k0 T18 L12 A15 b16 e0 s0 f0 oW",
            "the 19-key win script : 16 true beats , the watch rides ( W )",
            total, failed);
    bool banner = false;
    for (uintlen_t off = 0; off + fw_frame_bytes <= frames.size();
         off += fw_frame_bytes)
      banner = banner || frames.find("THE PATRON IS SATISFIED", off + 7) <
                             off + fw_frame_bytes;
    fw_fact(banner, "the win frames carry the THE PATRON IS SATISFIED banner",
            total, failed);
  }
  {
    // the pane : the fresh dijkstra 's own numbers on the frame
    tui_app_t app = make_fuseewind_app();
    std::string frames;
    tui_host_t::run_scripted(app, "g", 0, frames);
    const std::string last =
        frames.substr(frames.size() - fw_frame_bytes, fw_frame_bytes);
    fw_fact(last.find("pane: dist") != std::string::npos &&
                last.find("calculate_shortest_positive_path_distanced") !=
                    std::string::npos,
            "a single 'g' lifts the distance pane ( the kernel 's own name )",
            total, failed);
    fw_fact(fw_last_digest(frames) == "[D] k0 T19 L12 A15 b1 e0 s0 f0 op",
            "the pane key itself still beats ( T19 , A15 true )", total,
            failed);
  }
  {
    // determinism : the same script twice renders byte-identical frames
    tui_app_t app_a = make_fuseewind_app();
    tui_app_t app_b = make_fuseewind_app();
    std::string fa, fb;
    tui_host_t::run_scripted(app_a, "lwg.", 4, fa);
    tui_host_t::run_scripted(app_b, "lwg.", 4, fb);
    fw_fact(fa == fb, "the same script twice renders byte-identical streams",
            total, failed);
    const char *why = "";
    fw_fact(fw_audit_frames(fa, 8, why),
            "the 8-frame stream audits clean ( 24x80 , CSI-clean )", total,
            failed);
  }
  {
    // three DIFFERENT scripts render DIFFERENT frames
    tui_app_t a = make_fuseewind_app();
    tui_app_t b = make_fuseewind_app();
    tui_app_t c = make_fuseewind_app();
    std::string fa, fb, fc;
    tui_host_t::run_scripted(a, "h", 2, fa);
    tui_host_t::run_scripted(b, "l", 2, fb);
    tui_host_t::run_scripted(c, "w", 2, fc);
    fw_fact(fa != fb && fb != fc && fa != fc,
            "scripts h / l / w render three different frame streams", total,
            failed);
  }
  {
    // the reset
    tui_app_t app = make_fuseewind_app();
    std::string frames;
    tui_host_t::run_scripted(app, "lll.", 0, frames);
    std::string frames2;
    tui_host_t::run_scripted(app, "r", 0, frames2);
    fw_fact(fw_last_digest(frames2) == "[D] k0 T19 L12 A15 b1 e0 s0 f0 op",
            "'r' after four keys restores the opening duel ( one beat in )",
            total, failed);
  }
  {
    // THE FRAME AUDIT : 12 frames , 24x80 , via run_scripted
    tui_app_t app = make_fuseewind_app();
    std::string frames;
    tui_host_t::run_scripted(app, "lwg.rhlh", 4, frames);
    const char *why = "";
    fw_fact(fw_audit_frames(frames, 12, why),
            "THE FRAME AUDIT : the 12-frame stream ( 8 keys + 4 settles ) "
            "audits clean",
            total, failed);
  }
  {
    // the end-to-end piped face : both queues live
    tui_host_t host;
    tui_app_t app = make_fuseewind_app();
    std::string capture;
    host.run_piped(app, "lq", 30, capture);
    const bool whole = capture.size() >= fw_frame_bytes;
    fw_fact(whole &&
                capture.substr(capture.size() - fw_frame_bytes)
                        .compare(0, 7, "\x1b[2J\x1b[H") == 0 &&
                capture.find("FUSEEWIND closed") != std::string::npos,
            "the piped capture ends in the whole FUSEEWIND goodbye frame",
            total, failed);
  }
  {
    tui_app_t app = make_fuseewind_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app, "lq", 0, frames);
    fw_fact(steps == 1,
            "'q' quits on the second step of lq ( the goodbye frame is the "
            "last )",
            total, failed);
  }
  std::printf("fuseewind facts: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}

// >= 1000 deterministic seeded checks : the dijkstra vs a bellman-ford
// oracle on random weighted digraphs + the edge-optimality law + random
// key scripts replayed through the real app vs the independent model .
inline int run_fuseewind_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  using namespace fuseewind_detail;
  uint64_t state = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks = 0;
  uintlen_t fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 1000;
  // arm A : random weighted digraphs -- the kernel vs the bellman-ford
  // oracle + the optimality law ( every edge relaxes )
  for (uintlen_t round{}; round < rounds; ++round) {
    const uintlen_t n = 4 + uintlen_t(fw_next(state) % 8);
    std::vector<std::vector<uintlen_t>> rows(n);
    std::vector<fw_dist_t> weights;
    for (uintlen_t u{}; u < n; ++u) {
      const uintlen_t arcs = uintlen_t(fw_next(state) % 4);
      for (uintlen_t a{}; a < arcs; ++a) {
        const uintlen_t v = uintlen_t(fw_next(state) % n);
        if (v == u)
          continue;
        bool have{};
        for (uintlen_t w : rows[size_t(u)])
          have = have || w == v;
        if (have)
          continue;
        rows[size_t(u)].push_back(v);
        weights.push_back(fw_dist_t(1 + fw_next(state) % 9));
      }
    }
    const fw_forest_t forest = make_basic_forest<version_t{}>(rows);
    const uintlen_t entry = uintlen_t(fw_next(state) % n);
    const auto [parents, dists] =
        calculate_shortest_positive_path_distanced<version_t{}>(entry, forest,
                                                                weights);
    // the bellman-ford oracle ( the author 's own , no lib types )
    const fw_dist_t inf = fw_dist_t(~fw_dist_t());
    std::vector<fw_dist_t> od(n, inf);
    od[entry] = 0;
    for (uintlen_t pass{}; pass < n; ++pass) {
      bool moved = false;
      uintlen_t ei{};
      for (uintlen_t u{}; u < n; ++u) {
        const bool live = od[size_t(u)] != inf;
        for (uintlen_t v : rows[size_t(u)]) {
          if (live) {
            const fw_dist_t cand = fw_dist_t(od[size_t(u)] + weights[ei]);
            if (od[size_t(v)] == inf || cand < od[size_t(v)]) {
              od[size_t(v)] = cand;
              moved = true;
            }
          }
          ++ei; // every row 's arcs advance the counter , reached or not
        }
      }
      if (!moved)
        break;
    }
    ++checks;
    bool same = true;
    for (uintlen_t v{}; v < n; ++v)
      same = same && (dists[v] == inf) == (od[v] == inf) &&
             (dists[v] == inf || dists[v] == od[v]);
    if (!same)
      ++fails;
    // the optimality law : every edge relaxes ( or its head is stuck at inf )
    ++checks;
    bool relax = true;
    {
      uintlen_t ei{};
      for (uintlen_t u{}; u < n; ++u)
        for (uintlen_t v : rows[size_t(u)]) {
          relax = relax && (dists[v] == inf || dists[u] == inf ||
                            dists[v] <= dists[u] + weights[ei]);
          ++ei;
        }
    }
    if (!relax)
      ++fails;
    // the parent law : the tree arc prices exactly
    ++checks;
    bool tree = parents[entry] == uintlen_t(-1);
    {
      uintlen_t ei{};
      for (uintlen_t u{}; u < n; ++u)
        for (uintlen_t v : rows[size_t(u)]) {
          if (parents[v] == u && dists[v] != inf && dists[u] != inf)
            tree = tree && dists[v] == dists[u] + weights[ei];
          ++ei;
        }
    }
    if (!tree)
      ++fails;
  }
  // arm B : random key scripts through the real app vs the model
  const std::string key_bag = "hjkladl.wgr";
  for (uintlen_t round{}; round < 400; ++round) {
    fw_model_t model;
    std::string script;
    const uintlen_t len = uintlen_t(6 + fw_next(state) % 25);
    for (uintlen_t idx = 0; idx < len; ++idx)
      script += key_bag[uintlen_t(fw_next(state) % key_bag.size())];
    tui_app_t app = make_fuseewind_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 3, frames);
    for (char k : script)
      model.step(k);
    for (uintlen_t i{}; i < 3; ++i)
      model.step(0); // the settle steps carry no key
    ++checks;
    if (fw_last_digest(frames) != model.digest())
      ++fails;
    const char *why = "";
    ++checks;
    if (!fw_audit_frames(frames, uintlen_t(script.size() + 3), why))
      ++fails;
  }
  std::printf("fuseewind self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(fails);
}

} // namespace fuseewind_detail

inline int run_fuseewind() noexcept {
  return fuseewind_detail::run_fuseewind_facts() |
         fuseewind_detail::run_fuseewind_selffuzz(1500, 0x66757365315731ULL);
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
run_test_graph_users_tui_live_comp_agent_a_usage_fuseewind(int argc,
                                                           char **argv) {
  (void)argc;
  (void)argv;
  return fuseewind_detail::run_fuseewind_facts();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_live_comp_agent_a_fuseewind_FILE_
