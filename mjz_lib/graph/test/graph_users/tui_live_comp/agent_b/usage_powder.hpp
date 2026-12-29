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
// usage_powder.hpp -- THE ABSURD ARITHMETIC BAZAAR stall 4 -- THE
// EXPONENT APOTHECARY ( the squaring-ladder shop ) . the potion starts
// at x^1 , the jar holds x^1 . every 's' SQUARES the jar ( x^e ->
// x^2e -- the values multiply , only the EXPONENTS add ) ; every 'm'
// MIXES the jar into the potion ( x^a * x^e = x^(a+e) ) . reach
// x^N exactly in as few moves as you can -- the house recipe ( the
// binary method ) is NOT always optimal : x^2 is one mix , x^8 costs
// FIVE ( the forced initial x^1 is dead weight on even targets ) .
// the lattice ( ssa_linear_analysis ) reads the whole recipe as the
// POLYNOMIAL class -- squarings and mixes are x*y products -- THE
// APOTHECARY NEVER ADDS VALUES ; the atoms x^1 stay impure .
// keys : s square , m mix , j/k the target dial , u undo the last
// move , h the house-recipe hint , l the scales , r reset , q quit .
#ifndef MJZ_SRC_TUI_LIVE_agent_b_powder_FILE_
#define MJZ_SRC_TUI_LIVE_agent_b_powder_FILE_
#include "../../../../ssa_linear_analysis.hpp"
#include "agent_b_live_common.hpp"

namespace mjz::graph_ns::test_ns {
namespace powder_ns {

using namespace mjz;
using pw_draft_t = def_linear_analysis_result_t<version_t{}>;
using pw_def_t = pw_draft_t::def_t;
using pw_op_t = pw_def_t::op_flag_e;

inline constexpr uintlen_t pw_target_min_v = 2;
inline constexpr uintlen_t pw_target_max_v = 63;
inline constexpr uintlen_t pw_jar_max_v = 64;
inline constexpr uintlen_t pw_potion_max_v = 63;

// ---------------------------------------------------------------------
// the shop state
struct pw_state_t {
  uintlen_t target{13};
  uintlen_t acc{1}; // the potion 's exponent ( starts at x^1 )
  uintlen_t jar{1}; // the jar 's exponent ( starts at x^1 )
  std::vector<std::array<uintlen_t, 2>> snaps{}; // ( acc , jar ) per move
  std::string moves{};                           // the recipe letters
  bool hint{true};
  bool scales{true};
  std::string msg{"brew x^13 : square the jar , mix it in"};
  uintlen_t tick{};
  bool quit{};
};

inline void pw_apply_key(pw_state_t &st, char key) noexcept {
  if (st.quit)
    return;
  if (key == 'q') {
    st.quit = true;
    st.msg = "the apothecary blows out the lamps -- the ladder stands";
    return;
  }
  if (key == 's') {
    if (st.jar * 2 > pw_jar_max_v) {
      st.msg = "the jar would burst past x^64 -- square something else";
      return;
    }
    st.snaps.push_back({{st.acc, st.jar}});
    st.jar *= 2;
    st.moves.push_back('s');
    st.msg = std::string("the jar squares : x^") + lv_num(st.jar) +
             " -- the values multiplied , the exponents doubled";
    return;
  }
  if (key == 'm') {
    if (st.acc + st.jar > pw_potion_max_v) {
      st.msg = "the cauldron holds x^63 at most -- the mix would spill";
      return;
    }
    st.snaps.push_back({{st.acc, st.jar}});
    st.acc += st.jar;
    st.moves.push_back('m');
    st.msg = std::string("the mix lands : x^") + lv_num(st.acc);
    return;
  }
  if (key == 'j' || key == 'k') {
    if (key == 'j') {
      if (st.target <= pw_target_min_v) {
        st.msg = "the target bottoms out at x^2";
        return;
      }
      --st.target;
    } else {
      if (st.target >= pw_target_max_v) {
        st.msg = "the target caps at x^63 -- the shelf ends there";
        return;
      }
      ++st.target;
    }
    st.msg = std::string("the order on the slate reads x^") + lv_num(st.target);
    return;
  }
  if (key == 'u') {
    if (st.snaps.empty()) {
      st.msg = "nothing to undo -- the brew is at its birth";
      return;
    }
    const auto top = st.snaps.back();
    st.snaps.pop_back();
    st.acc = top[0];
    st.jar = top[1];
    if (!st.moves.empty())
      st.moves.pop_back();
    st.msg = "the last move pours itself back out of the brew";
    return;
  }
  if (key == 'h') {
    st.hint = !st.hint;
    st.msg = st.hint ? "the house recipe shows ( the binary way )"
                     : "the recipe card goes face down";
    return;
  }
  if (key == 'l') {
    st.scales = !st.scales;
    st.msg = st.scales ? "the scales weigh the potion against the order"
                       : "the scales are shelved";
    return;
  }
  if (key == 'r') {
    const uintlen_t tick_keep = st.tick;
    const uintlen_t target_keep = st.target;
    st = pw_state_t{};
    st.tick = tick_keep;
    st.target = target_keep;
    st.msg = std::string("the brew resets to x^1 / x^1 for the order x^") +
             lv_num(st.target);
    return;
  }
}

// ---------------------------------------------------------------------
// the lattice ride : the recipe ladder . node 0 is the atom x^1 (
// impure ) ; every squaring is a node with the SAME arg twice ( a
// product x*y -- the POLYNOMIAL class ) ; every mix is a node with the
// potion and the jar as args ( x*y again ) . THE APOTHECARY NEVER ADDS
// VALUES -- only the exponents add .
struct pw_ladder_t {
  std::vector<std::vector<uintlen_t>> rows{};
  std::vector<pw_def_t> seeds{};
  std::vector<uintlen_t> expo{}; // node id -> the exponent it holds
};

inline pw_ladder_t pw_build_ladder(const pw_state_t &st) {
  pw_ladder_t L{};
  L.rows.assign(1, {});
  L.seeds.assign(1, pw_def_t::make_impure());
  L.expo.assign(1, 1);
  uintlen_t acc_node = 0, jar_node = 0, acc = 1, jar = 1;
  for (char c : st.moves) {
    if (c == 's') {
      L.rows.push_back({jar_node, jar_node});
      L.seeds.push_back(pw_def_t::make_polynomial());
      jar_node = uintlen_t(L.rows.size() - 1);
      jar *= 2;
      L.expo.push_back(jar);
    } else {
      L.rows.push_back({acc_node, jar_node});
      L.seeds.push_back(pw_def_t::make_polynomial());
      acc_node = uintlen_t(L.rows.size() - 1);
      acc += jar;
      L.expo.push_back(acc);
    }
  }
  return L;
}

inline std::string pw_digest(const pw_state_t &st) {
  std::string out = "[D] t";
  out += lv_num(st.target);
  out += " a";
  out += lv_num(st.acc);
  out += " e";
  out += lv_num(st.jar);
  out += " n";
  out += lv_num(st.moves.size());
  out += " h";
  out += lv_num(st.hint ? 1u : 0u);
  out += " l";
  out += lv_num(st.scales ? 1u : 0u);
  return out;
}

inline void pw_render(const pw_state_t &st, std::string &out) noexcept {
  const pw_ladder_t L = pw_build_ladder(st);
  const pw_draft_t view =
      pw_draft_t::make(make_basic_forest<version_t{}>(L.rows), L.seeds);
  std::vector<std::string> lines{};
  const char pulse[4] = {'|', '/', '-', '\\'};
  lines.push_back(lv_center(std::string("THE EXPONENT APOTHECARY -- the "
                                        "squaring-ladder shop ") +
                                pulse[st.tick % 4],
                            80));
  lines.push_back(" s=square jar m=mix j/k=target-/+ u=undo h=recipe "
                  "l=scales r=reset q=quit");
  lines.push_back(" " + st.msg);
  lines.push_back(std::string(" the potion x^") + lv_num(st.acc) +
                  "   the jar x^" + lv_num(st.jar) + "   the order x^" +
                  lv_num(st.target) + "   moves " + lv_num(st.moves.size()));
  if (st.scales) {
    if (st.acc < st.target)
      lines.push_back(std::string(" the scales : UNDER by x^") +
                      lv_num(st.target - st.acc));
    else if (st.acc == st.target)
      lines.push_back(std::string(" the scales : EXACT -- x^") +
                      lv_num(st.acc) + " served in " + lv_num(st.moves.size()) +
                      " moves");
    else
      lines.push_back(std::string(" the scales : CURDLED -- x^") +
                      lv_num(st.acc) +
                      " spills past the order ( 'u' pours "
                      "it back )");
  }
  if (st.hint) {
    // the house recipe ( the binary way ) for the CURRENT target
    std::string rec{};
    uintlen_t a = 1, e = 1;
    for (uintlen_t bit = 1; bit < 6; ++bit) {
      if (st.target < (uintlen_t(1) << bit))
        break;
      rec += "s";
      e *= 2;
      if (st.target & (uintlen_t(1) << bit)) {
        rec += "m";
        a += e;
      }
    }
    if (a == st.target && !rec.empty())
      lines.push_back(" the house recipe : " + rec + " ( " +
                      lv_num(uintlen_t(rec.size())) +
                      " ) -- your moves : " + lv_num(st.moves.size()));
    else
      lines.push_back(std::string(" the house recipe stumbles on x^") +
                      lv_num(st.target) +
                      " ( the forced initial x^1 ) -- your own way , "
                      "apothecary");
  }
  {
    std::string trail = " the recipe trail : x^1";
    uintlen_t jar = 1, acc = 1;
    for (char c : st.moves) {
      if (c == 's') {
        jar *= 2;
        trail += " s[x^" + lv_num(jar) + "]";
      } else {
        acc += jar;
        trail += " m[x^" + lv_num(acc) + "]";
      }
      if (trail.size() > 62)
        break;
    }
    lines.push_back(trail);
  }
  lines.push_back(" the lattice word : every squaring is x*y ( the SAME ");
  lines.push_back(" arg twice ) , every mix is x*y too -- the whole ");
  lines.push_back(" recipe is the POLYNOMIAL class . THE APOTHECARY");
  lines.push_back(" NEVER ADDS VALUES : the exponents add , the values");
  lines.push_back(" multiply . the atom x^1 stays impure .");
  lines.push_back(" the ladder ( the lattice words ) :");
  {
    uintlen_t shown = 0;
    for (uintlen_t i = 1; i < L.expo.size() && shown < 5; ++i, ++shown) {
      const pw_def_t &w = view.analysis_of_def[i];
      const char *word = w.is_impure()                             ? "impure"
                         : (w.op() == pw_op_t::mul_by_nonconst_op) ? "poly"
                                                                   : "other";
      std::string r = "   x^";
      r += lv_num(L.expo[i]);
      while (r.size() < 14)
        r += ' ';
      r += std::string("word ") + word + "  args ";
      r += lv_num(uintlen_t(L.rows[i].size()));
      lines.push_back(r);
    }
  }
  lines.push_back(" " + pw_digest(st));
  lv_render(out, lines);
}

} // namespace powder_ns

// the app face : the closure 's captures ARE the state .
inline tui_app_t make_powder_app() noexcept {
  powder_ns::pw_state_t st{};
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      powder_ns::pw_apply_key(st, key);
    ++st.tick;
    powder_ns::pw_render(st, io);
    return !st.quit;
  };
  return app;
}

namespace powder_ns {

// ---------------------------------------------------------------------
// the brute BFS oracle : the true minimal move count for x^N ( the
// state ( a , e ) from ( 1 , 1 ) , ops s / m -- independent of the
// app 's transition engine ) .
inline uintlen_t pw_bfs_min(uintlen_t target) {
  if (target == 1)
    return 0;
  const uintlen_t cap_a = pw_potion_max_v;
  const uintlen_t cap_e = pw_jar_max_v;
  std::vector<std::vector<uint8_t>> seen(cap_a + 1,
                                         std::vector<uint8_t>(cap_e + 1, 0));
  std::deque<std::array<uintlen_t, 3>> q{}; // ( a , e , depth )
  seen[1][1] = 1;
  q.push_back({{1, 1, 0}});
  while (!q.empty()) {
    const auto front = q.front();
    q.pop_front();
    const uintlen_t a = front[0], e = front[1], d = front[2];
    if (a == target)
      return d;
    if (2 * e <= cap_e && !seen[a][2 * e]) {
      seen[a][2 * e] = 1;
      q.push_back({{a, 2 * e, d + 1}});
    }
    if (a + e <= cap_a && !seen[a + e][e]) {
      seen[a + e][e] = 1;
      q.push_back({{a + e, e, d + 1}});
    }
  }
  return uintlen_t(-1);
}

// the house-recipe ( binary ) bound -- NOT always optimal in either
// direction ( x^2 costs 1 ; x^8 costs 5 )
inline uintlen_t pw_binary_bound(uintlen_t target) {
  uintlen_t sq = 0;
  while ((uintlen_t(1) << (sq + 1)) <= target)
    ++sq;
  uintlen_t pc = 0;
  for (uintlen_t i = 0; i < 6; ++i)
    pc += (target >> i) & 1u;
  return sq + pc - (target & 1u);
}

// ---------------------------------------------------------------------
// the independent replay model ( the fuzz oracle ) : mirrors the same
// shop rules with its own structures ( the deque-of-snaps undo etc. )
struct pw_model_t {
  uintlen_t target{13};
  uintlen_t acc{1};
  uintlen_t jar{1};
  std::vector<std::array<uintlen_t, 2>> snaps{};
  std::string moves{};
  bool hint{true};
  bool scales{true};
  bool quit{};

  void key(char k) {
    if (quit)
      return;
    if (k == 'q') {
      quit = true;
      return;
    }
    if (k == 's') {
      if (jar * 2 > pw_jar_max_v)
        return;
      snaps.push_back({{acc, jar}});
      jar *= 2;
      moves.push_back('s');
      return;
    }
    if (k == 'm') {
      if (acc + jar > pw_potion_max_v)
        return;
      snaps.push_back({{acc, jar}});
      acc += jar;
      moves.push_back('m');
      return;
    }
    if (k == 'j' || k == 'k') {
      if (k == 'j' && target > pw_target_min_v)
        --target;
      if (k == 'k' && target < pw_target_max_v)
        ++target;
      return;
    }
    if (k == 'u') {
      if (snaps.empty())
        return;
      const auto top = snaps.back();
      snaps.pop_back();
      acc = top[0];
      jar = top[1];
      if (!moves.empty())
        moves.pop_back();
      return;
    }
    if (k == 'h') {
      hint = !hint;
      return;
    }
    if (k == 'l') {
      scales = !scales;
      return;
    }
    if (k == 'r') {
      acc = 1;
      jar = 1;
      snaps.clear();
      moves.clear();
      hint = true;
      scales = true;
      return;
    }
  }
  std::string digest() const {
    std::string out = "[D] t";
    out += lv_num(target);
    out += " a";
    out += lv_num(acc);
    out += " e";
    out += lv_num(jar);
    out += " n";
    out += lv_num(moves.size());
    out += " h";
    out += lv_num(hint ? 1u : 0u);
    out += " l";
    out += lv_num(scales ? 1u : 0u);
    return out;
  }
};

// ---------------------------------------------------------------------
inline int run_powder() noexcept {
  lv_factlog_t log{"powder"};
  uint64_t state = 0x706f776465723111ull;

  { // the pinned facts
    {
      tui_app_t app = make_powder_app();
      std::string frames;
      tui_host_t::run_scripted(app, "", 1, frames);
      log.fact("the opening brew : potion x^1 , jar x^1 , the order x^13",
               lv_digest_of(frames) == "[D] t13 a1 e1 n0 h1 l1");
    }
    {
      // the house recipe for x^13 : s s m s m ( 5 moves )
      tui_app_t app = make_powder_app();
      std::string frames;
      tui_host_t::run_scripted(app, "ssmsm", 1, frames);
      log.fact("the house recipe ssmsm brews x^13 in 5 moves",
               lv_digest_of(frames) == "[D] t13 a13 e8 n5 h1 l1");
      const std::string last = frames.substr(frames.size() - lv_frame_bytes_v);
      log.fact("the scales read EXACT -- served in 5 moves",
               last.find("EXACT") != std::string::npos);
    }
    {
      // the one-mix wonder : x^2 in ONE move ( the house recipe says 2 )
      tui_app_t app = make_powder_app();
      std::string frames;
      tui_host_t::run_scripted(app, "jjjjjjjjjjjm", 1, frames);
      log.fact("target dialed to x^2 and ONE mix serves it ( beats the "
               "house recipe )",
               lv_digest_of(frames) == "[D] t2 a2 e1 n1 h1 l1");
      log.fact("the brute BFS agrees : x^2 needs exactly 1 move",
               pw_bfs_min(2) == 1 && pw_binary_bound(2) == 2);
    }
    {
      // the dead-weight power : x^8 costs FIVE ( the binary bound says 4 )
      tui_app_t app = make_powder_app();
      std::string frames;
      tui_host_t::run_scripted(app, "jjjjjmsmsm", 1, frames);
      log.fact("target x^8 : msmsm serves it in 5 ( the forced x^1 is "
               "dead weight )",
               lv_digest_of(frames) == "[D] t8 a8 e4 n5 h1 l1");
      log.fact("the brute BFS agrees : x^8 needs 5 , the bound only says 4",
               pw_bfs_min(8) == 5 && pw_binary_bound(8) == 4);
    }
    {
      // x^16 : SEVEN moves
      log.fact("the brute BFS : x^16 needs 7 ( the bound says 5 )",
               pw_bfs_min(16) == 7 && pw_binary_bound(16) == 5);
      log.fact("the brute BFS : x^63 needs 10 ( the bound says 10 )",
               pw_bfs_min(63) == 10 && pw_binary_bound(63) == 10);
      log.fact("the brute BFS : x^3 and x^5 need 2 and 3",
               pw_bfs_min(3) == 2 && pw_bfs_min(5) == 3);
    }
    {
      // the undo
      tui_app_t app = make_powder_app();
      std::string frames;
      tui_host_t::run_scripted(app, "smu", 1, frames);
      log.fact("'u' pours the mix back out ( back to x^1 / x^2 )",
               lv_digest_of(frames) == "[D] t13 a1 e2 n1 h1 l1");
    }
    {
      // THE LAW : the recipe ladder is the polynomial class
      pw_state_t st{};
      for (char c : std::string("ssmsm"))
        pw_apply_key(st, c);
      const pw_ladder_t L = pw_build_ladder(st);
      const auto forest = make_basic_forest<version_t{}>(L.rows);
      const pw_draft_t a = pw_draft_t::make(forest, L.seeds);
      const pw_draft_t o = pw_draft_t::make_oracle(forest, L.seeds);
      bool law = a.analysis_of_def == o.analysis_of_def;
      law = law && a.analysis_of_def[0].is_impure();
      for (uintlen_t i = 1; i < L.expo.size(); ++i)
        law = law && a.analysis_of_def[i].op() == pw_op_t::mul_by_nonconst_op;
      log.fact("THE LAW on ssmsm : make == oracle , every node POLYNOMIAL , "
               "the atom x^1 impure",
               law);
    }
    {
      // hjkl + the toggles all answer distinctly
      tui_app_t a1 = make_powder_app();
      tui_app_t a2 = make_powder_app();
      tui_app_t a3 = make_powder_app();
      tui_app_t a4 = make_powder_app();
      std::string f1, f2, f3, f4;
      tui_host_t::run_scripted(a1, "j", 1, f1);
      tui_host_t::run_scripted(a2, "k", 1, f2);
      tui_host_t::run_scripted(a3, "h", 1, f3);
      tui_host_t::run_scripted(a4, "l", 1, f4);
      log.fact("hjkl answers : target 12 / 14 , the recipe card , the "
               "scales",
               lv_digest_of(f1) == "[D] t12 a1 e1 n0 h1 l1" &&
                   lv_digest_of(f2) == "[D] t14 a1 e1 n0 h1 l1" &&
                   lv_digest_of(f3) == "[D] t13 a1 e1 n0 h0 l1" &&
                   lv_digest_of(f4) == "[D] t13 a1 e1 n0 h1 l0");
      log.fact("the hjkl quartet renders four distinct streams",
               f1 != f2 && f2 != f3 && f3 != f4 && f1 != f3 && f1 != f4 &&
                   f2 != f4);
    }
    {
      // the curdle + the caps
      tui_app_t app = make_powder_app();
      std::string frames;
      tui_host_t::run_scripted(app,
                               "kkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkk"
                               "kkkkkkkkkkkkkkkkkkkkkkkkkkkkkkk",
                               1, frames);
      log.fact("the target caps at x^63",
               lv_digest_of(frames) == "[D] t63 a1 e1 n0 h1 l1");
      tui_app_t app2 = make_powder_app();
      std::string frames2;
      tui_host_t::run_scripted(app2, "smm", 1, frames2);
      log.fact("the jar squares to x^2 , two mixes brew x^5",
               lv_digest_of(frames2) == "[D] t13 a5 e2 n3 h1 l1");
    }
    {
      // 'r' resets the brew ( the order stays )
      tui_app_t app = make_powder_app();
      std::string frames;
      tui_host_t::run_scripted(app, "sm kk r", 1, frames);
      log.fact("'r' pours the whole brew out ( order dialed then kept )",
               lv_digest_of(frames) == "[D] t15 a1 e1 n0 h1 l1");
      tui_app_t app2 = make_powder_app();
      std::string frames2;
      const uintlen_t steps = tui_host_t::run_scripted(app2, "q", 0, frames2);
      log.fact("a lone 'q' quits with no settled frame",
               steps == 0 && frames2.empty());
    }
    {
      // determinism + the frame audit
      tui_app_t a1 = make_powder_app();
      tui_app_t a2 = make_powder_app();
      std::string f1, f2;
      const std::string script = "smsmu h l kkq";
      tui_host_t::run_scripted(a1, script, 0, f1);
      tui_host_t::run_scripted(a2, script, 0, f2);
      log.fact("the same 13-key script twice renders byte-identical streams",
               f1 == f2);
      const char *why = "";
      log.fact("the 12-frame stream audits clean ( 24x80 CSI-clean )",
               lv_frames_ok(f1, uintlen_t(script.size() - 1), why));
      tui_app_t a3 = make_powder_app();
      std::string f3;
      tui_host_t::run_scripted(a3, "sm", 1, f3);
      log.fact("a 2-move ride + settle audits as 3 clean frames",
               lv_frames_ok(f3, 3, why));
    }
    {
      // the idle pulse
      tui_app_t app = make_powder_app();
      std::string frames;
      const uintlen_t steps = tui_host_t::run_scripted(app, "", 5, frames);
      log.fact("an empty script with settle 5 renders 5 idle frames",
               steps == 5 && frames.size() == 5 * lv_frame_bytes_v);
      log.fact("the idle frames animate ( the pulse ) but the digest holds",
               frames.substr(0, lv_frame_bytes_v) !=
                       frames.substr(3 * lv_frame_bytes_v) &&
                   lv_digest_of(frames) == "[D] t13 a1 e1 n0 h1 l1");
    }
    {
      // the piped face
      tui_host_t host{};
      tui_app_t app = make_powder_app();
      std::string capture;
      host.run_piped(app, "ssmsmq", 30, capture);
      log.fact("run_piped captures whole frames end-to-end",
               capture.size() >= lv_frame_bytes_v &&
                   capture.find("blows out the lamps") != std::string::npos);
    }
  }

  { // the self-fuzz : the LCG vs the brutes
    uintlen_t checks = 0, fails = 0;
    const std::string key_bag = "smjkulhr";
    // arm A : the BFS minimal vs the binary bound over random targets
    for (uintlen_t round = 0; round < 100; ++round) {
      const uintlen_t n = 2 + uintlen_t(lv_lcg(state) % 62u);
      const uintlen_t bfs = pw_bfs_min(n);
      const uintlen_t bound = pw_binary_bound(n);
      ++checks;
      if (bfs == uintlen_t(-1) || bfs > bound + 3)
        ++fails; // the BFS never strays past bound+3 ( the 2^k dead
                 // weight tops out at +3 for x^32 )
      ++checks;
      if (bfs + 1 < bound)
        ++fails; // ... and the bound never beats the BFS by more than 1
    }
    // arm B : the lattice differential on random recipes
    for (uintlen_t round = 0; round < 150; ++round) {
      pw_state_t st{};
      const uintlen_t len = uintlen_t(lv_lcg(state) % 24u);
      for (uintlen_t i = 0; i < len; ++i)
        pw_apply_key(st, lv_lcg(state) % 2u ? 's' : 'm');
      const pw_ladder_t L = pw_build_ladder(st);
      const auto forest = make_basic_forest<version_t{}>(L.rows);
      const pw_draft_t a = pw_draft_t::make(forest, L.seeds);
      const pw_draft_t o = pw_draft_t::make_oracle(forest, L.seeds);
      ++checks;
      if (a.analysis_of_def != o.analysis_of_def)
        ++fails;
      bool law = a.analysis_of_def[0].is_impure();
      for (uintlen_t i = 1; i < L.expo.size(); ++i)
        law = law && a.analysis_of_def[i].op() == pw_op_t::mul_by_nonconst_op;
      ++checks;
      if (!law)
        ++fails;
      // the ladder 's exponents match the state 's own arithmetic
      ++checks;
      uintlen_t acc = 1, jar = 1;
      for (char c : st.moves) {
        if (c == 's')
          jar *= 2;
        else
          acc += jar;
      }
      if (acc != st.acc || jar != st.jar)
        ++fails;
    }
    // arm C : the real app driven by random scripts vs the model
    for (uintlen_t round = 0; round < 120; ++round) {
      pw_model_t mo{};
      std::string script;
      const uintlen_t len = uintlen_t(4 + lv_lcg(state) % 20u);
      for (uintlen_t i = 0; i < len; ++i)
        script.push_back(key_bag[size_t(lv_lcg(state) % 8u)]);
      tui_app_t app = make_powder_app();
      std::string frames;
      tui_host_t::run_scripted(app, script, 2, frames);
      for (char k : script)
        mo.key(k);
      ++checks;
      if (lv_digest_of(frames) != mo.digest())
        ++fails;
      const char *why = "";
      ++checks;
      if (!lv_frames_ok(frames, uintlen_t(script.size() + 2), why))
        ++fails;
    }
    std::printf("powder self-fuzz: %llu checks, %llu fails\n",
                (unsigned long long)checks, (unsigned long long)fails);
    if (fails)
      log.failed++;
  }
  return log.finish() ? 0 : 1;
}
} // namespace powder_ns
using powder_ns::run_powder;
} // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int
run_test_graph_users_tui_live_comp_agent_b_usage_powder(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return run_powder();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_TUI_LIVE_agent_b_powder_FILE_
