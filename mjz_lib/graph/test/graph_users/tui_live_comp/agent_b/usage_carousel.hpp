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
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.*/
// usage_carousel.hpp -- THE ABSURD ARITHMETIC BAZAAR stall 2 -- THE MODULO
// CAROUSEL ( the residue merry-go-round ) . a ring of m seats ; the horse
// rides the residues ; every GALLOP multiplies the seat by g and the
// ticket-shredder ( the mod ) cuts the product back into the ring . the
// orbit 1 , g , g^2 , ... is the carousel 's song : if g is a unit the song
// closes at the multiplicative ORDER ( the harmonic case ) ; if not , the
// rider is thrown into the zero bin ( the tangled case ) . the lattice (
// ssa_linear_analysis ) reads the song as a pure mult-by-consts chain --
// THE CAROUSEL ONLY MULTIPLIES -- with the atom 1 impure at the mint .
// keys : j / k walk the seats , h / l tune the multiplier , [ ] bend the
// modulus , space gallops , r resets , q quits .
#ifndef MJZ_SRC_TUI_LIVE_agent_b_carousel_FILE_
#define MJZ_SRC_TUI_LIVE_agent_b_carousel_FILE_
#include "../../../../ssa_linear_analysis.hpp"
#include "agent_b_live_common.hpp"

namespace mjz::graph_ns::test_ns {
namespace carousel_ns {

using namespace mjz;
using cr_draft_t = def_linear_analysis_result_t<version_t{}>;
using cr_def_t = cr_draft_t::def_t;
using cr_op_t = cr_def_t::op_flag_e;

inline constexpr uintlen_t cr_m_min_v = 3;
inline constexpr uintlen_t cr_m_max_v = 40;

// ---------------------------------------------------------------------
// the carousel state
struct cr_state_t {
  uintlen_t m{13};
  uintlen_t g{2};
  uintlen_t r{1}; // the horse 's seat
  uintlen_t gallops{};
  uintlen_t walks{};
  std::string msg{"the carousel turns -- every gallop multiplies"};
  uintlen_t tick{};
  bool quit{};

  void clamp_g() noexcept {
    if (g > m - 1)
      g = m - 1;
    if (g < 2)
      g = 2;
  }
};

// the song : the distinct prefix of 1 , g , g^2 , ... ( the app 's
// iterative engine -- the fuzz model uses binary exponentiation instead )
inline std::vector<uintlen_t> cr_orbit(uintlen_t m, uintlen_t g) {
  std::vector<uintlen_t> vals{};
  uintlen_t v = 1 % m;
  for (uintlen_t i = 0; i <= m + 1; ++i) {
    bool seen = false;
    for (uintlen_t u : vals)
      if (u == v) {
        seen = true;
        break;
      }
    if (seen)
      break;
    vals.push_back(v);
    v = (v * g) % m;
  }
  return vals;
}

// the song closes on 1 ( the harmonic / unit case ) iff the repeated
// value was the atom 1 itself .
inline bool cr_harmonic(uintlen_t m, uintlen_t g) {
  const std::vector<uintlen_t> vals = cr_orbit(m, g);
  const uintlen_t v = (vals.back() * g) % m;
  return v == 1 % m && !vals.empty();
}

inline uintlen_t cr_order(uintlen_t m, uintlen_t g) {
  const std::vector<uintlen_t> vals = cr_orbit(m, g);
  return uintlen_t(vals.size());
}

inline void cr_apply_key(cr_state_t &st, char key) noexcept {
  if (st.quit)
    return;
  if (key == 'q') {
    st.quit = true;
    st.msg = "the carousel coasts to a stop -- the song keeps ringing";
    return;
  }
  if (key == 'j' || key == 'k') {
    st.r = (st.r + st.m + (key == 'k' ? 1u : st.m - 1u)) % st.m;
    ++st.walks;
    st.msg = "one seat over -- the walk costs nothing but time";
    return;
  }
  if (key == 'h' || key == 'l') {
    if (key == 'h') {
      if (st.g > 2) {
        --st.g;
        st.msg = "the multiplier drops -- the song shortens";
      } else {
        st.msg = "the multiplier bottoms out at 2";
      }
    } else {
      if (st.g < st.m - 1) {
        ++st.g;
        st.msg = "the multiplier climbs -- the song stretches";
      } else {
        st.msg = "the multiplier caps at m-1 -- bend the ring first";
      }
    }
    return;
  }
  if (key == '[' || key == ']') {
    if (key == '[') {
      if (st.m > cr_m_min_v) {
        --st.m;
        st.r = st.r % st.m;
        st.clamp_g();
        st.msg = "the ring shrinks -- fewer seats , shorter song";
      } else {
        st.msg = "the ring bottoms out at 3 seats";
      }
    } else {
      if (st.m < cr_m_max_v) {
        ++st.m;
        st.clamp_g();
        st.msg = "the ring grows -- more seats , longer song";
      } else {
        st.msg = "the ring caps at 40 seats -- the tent is only so big";
      }
    }
    return;
  }
  if (key == ' ' || key == 'f') {
    st.r = (st.r * st.g) % st.m;
    ++st.gallops;
    st.msg = "GALLOP -- the seat multiplies , the shredder cuts";
    return;
  }
  if (key == 'r') {
    st.r = 1 % st.m;
    st.gallops = 0;
    st.walks = 0;
    st.msg = "the carousel resets -- the horse back at the mint";
    return;
  }
}

// ---------------------------------------------------------------------
// the lattice ride : the song 's recipe ladder . node 0 is the atom 1
// ( impure ) ; node i is the seat g^i with the single arg node i-1 and a
// mult-by-consts seed -- the whole song is the multiplicative class .
struct cr_ladder_t {
  std::vector<std::vector<uintlen_t>> rows{};
  std::vector<cr_def_t> seeds{};
  std::vector<uintlen_t> vals{};
};

inline cr_ladder_t cr_build_ladder(const cr_state_t &st) {
  cr_ladder_t L{};
  L.vals = cr_orbit(st.m, st.g);
  L.rows.assign(1, {});
  L.seeds.assign(1, cr_def_t::make_impure());
  for (uintlen_t i = 1; i < L.vals.size(); ++i) {
    L.rows.push_back({i - 1});
    L.seeds.push_back(cr_def_t::make_args_mult_by_consts());
  }
  return L;
}

inline std::string cr_digest(const cr_state_t &st) {
  std::string out = "[D] m";
  out += lv_num(st.m);
  out += " g";
  out += lv_num(st.g);
  out += " r";
  out += lv_num(st.r);
  out += " o";
  out += lv_num(cr_order(st.m, st.g));
  out += " h";
  out += lv_num(cr_harmonic(st.m, st.g) ? 1u : 0u);
  out += " s";
  out += lv_num(st.gallops);
  out += " t";
  out += lv_num(st.walks);
  return out;
}

inline void cr_render(const cr_state_t &st, std::string &out) noexcept {
  const cr_ladder_t L = cr_build_ladder(st);
  const cr_draft_t view =
      cr_draft_t::make(make_basic_forest<version_t{}>(L.rows), L.seeds);
  const bool harm = cr_harmonic(st.m, st.g);
  std::vector<std::string> lines{};
  const char pulse[4] = {'|', '/', '-', '\\'};
  lines.push_back(lv_center(std::string("THE MODULO CAROUSEL -- the residue "
                                        "merry-go-round ") +
                                pulse[st.tick % 4],
                            80));
  lines.push_back(" j/k=seat-/+ h/l=mult-/+ [ ]=mod-/+ space=gallop "
                  "r=reset q=quit");
  lines.push_back(" " + st.msg);
  lines.push_back(std::string(" ring m=") + lv_num(st.m) +
                  "  multiplier g=" + lv_num(st.g) + "  horse at seat " +
                  lv_num(st.r) + "  gallops " + lv_num(st.gallops) +
                  "  walks " + lv_num(st.walks));
  lines.push_back(std::string(" the song : ") +
                  (harm ? std::string("HARMONIC -- g is a unit , the period "
                                      "is the multiplicative order ")
                        : std::string("TANGLED -- g is no unit , the rider "
                                      "falls into the zero bin ")) +
                  "o=" + lv_num(cr_order(st.m, st.g)));
  lines.push_back(" the seats ( * = song seat , @ = the horse ) :");
  for (uintlen_t half = 0; half < 2; ++half) {
    std::string row = "  ";
    for (uintlen_t seat = half * 20; seat < st.m && seat < (half + 1) * 20;
         ++seat) {
      char mark = '.';
      for (uintlen_t v : L.vals)
        if (v == seat) {
          mark = '*';
          break;
        }
      if (seat == st.r)
        mark = '@';
      std::string cell = lv_num(seat);
      while (cell.size() < 2)
        cell = " " + cell;
      row += cell + mark;
    }
    if (row.size() > 3 || half == 0)
      lines.push_back(row);
  }
  {
    std::string trail = " the trail : ";
    for (uintlen_t i = 0; i < L.vals.size() && trail.size() < 72; ++i) {
      if (i)
        trail += " -> ";
      trail += lv_num(L.vals[i]);
    }
    lines.push_back(trail);
  }
  lines.push_back(" the lattice word : every song seat is mult-by-consts");
  lines.push_back(" in the seat before it -- THE CAROUSEL ONLY");
  lines.push_back(" MULTIPLIES ; the atom 1 stays impure at the mint .");
  lines.push_back(" the recipe ladder ( the lattice words ) :");
  {
    uintlen_t shown = 0;
    for (uintlen_t i = 1; i < L.vals.size() && shown < 5; ++i, ++shown) {
      const cr_def_t &w = view.analysis_of_def[i];
      const char *word = w.op() == cr_op_t::args_mult_by_consts_op
                             ? "mult"
                             : (w.is_impure() ? "impure" : "other");
      std::string r = "   g^";
      r += lv_num(i);
      r += " = ";
      r += lv_num(L.vals[i]);
      while (r.size() < 18)
        r += ' ';
      r += std::string("word ") + word;
      lines.push_back(r);
    }
  }
  lines.push_back(" " + cr_digest(st));
  lv_render(out, lines);
}

} // namespace carousel_ns

// the app face : the closure 's captures ARE the state .
inline tui_app_t make_carousel_app() noexcept {
  carousel_ns::cr_state_t st{};
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      carousel_ns::cr_apply_key(st, key);
    ++st.tick;
    carousel_ns::cr_render(st, io);
    return !st.quit;
  };
  return app;
}

namespace carousel_ns {

// ---------------------------------------------------------------------
// the independent replay model ( the fuzz oracle ) : the song is computed
// by BINARY EXPONENTIATION per step ( pow by squaring ) -- no shared code
// with the app 's iterative multiply loop .
struct cr_model_t {
  uintlen_t m{13};
  uintlen_t g{2};
  uintlen_t r{1};
  uintlen_t gallops{};
  uintlen_t walks{};
  bool quit{};

  static uintlen_t cr_pow(uintlen_t base, uintlen_t e, uintlen_t mod) {
    uintlen_t acc = 1 % mod;
    while (e) {
      if (e & 1u)
        acc = (acc * base) % mod;
      base = (base * base) % mod;
      e >>= 1u;
    }
    return acc;
  }
  void clamp_g() {
    if (g > m - 1)
      g = m - 1;
    if (g < 2)
      g = 2;
  }
  std::vector<uintlen_t> song() const {
    std::vector<uintlen_t> vals{};
    for (uintlen_t i = 0; i <= m + 1; ++i) {
      const uintlen_t v = cr_pow(g, i, m);
      bool seen = false;
      for (uintlen_t u : vals)
        if (u == v) {
          seen = true;
          break;
        }
      if (seen)
        break;
      vals.push_back(v);
    }
    return vals;
  }
  bool harmonic() const {
    const std::vector<uintlen_t> vals = song();
    if (vals.empty())
      return false;
    return cr_pow(g, uintlen_t(vals.size()), m) == 1 % m;
  }
  void key(char k) {
    if (quit)
      return;
    if (k == 'q') {
      quit = true;
      return;
    }
    if (k == 'j' || k == 'k') {
      r = (r + m + (k == 'k' ? 1u : m - 1u)) % m;
      ++walks;
      return;
    }
    if (k == 'h' || k == 'l') {
      if (k == 'h' && g > 2)
        --g;
      if (k == 'l' && g < m - 1)
        ++g;
      return;
    }
    if (k == '[' || k == ']') {
      if (k == '[' && m > cr_m_min_v) {
        --m;
        r = r % m;
        clamp_g();
      }
      if (k == ']' && m < cr_m_max_v) {
        ++m;
        clamp_g();
      }
      return;
    }
    if (k == ' ' || k == 'f') {
      r = (r * g) % m;
      ++gallops;
      return;
    }
    if (k == 'r') {
      r = 1 % m;
      gallops = 0;
      walks = 0;
      return;
    }
  }
  std::string digest() const {
    const std::vector<uintlen_t> vals = song();
    std::string out = "[D] m";
    out += lv_num(m);
    out += " g";
    out += lv_num(g);
    out += " r";
    out += lv_num(r);
    out += " o";
    out += lv_num(vals.size());
    out += " h";
    out += lv_num(harmonic() ? 1u : 0u);
    out += " s";
    out += lv_num(gallops);
    out += " t";
    out += lv_num(walks);
    return out;
  }
};

// ---------------------------------------------------------------------
inline int run_carousel() noexcept {
  lv_factlog_t log{"carousel"};
  uint64_t state = 0x6361726f7565311ull;

  { // the pinned facts
    {
      tui_app_t app = make_carousel_app();
      std::string frames;
      tui_host_t::run_scripted(app, "", 1, frames);
      log.fact("the opening ring : m=13 g=2 , the song runs 12 seats "
               "( 2 is a primitive root )",
               lv_digest_of(frames) == "[D] m13 g2 r1 o12 h1 s0 t0");
    }
    {
      tui_app_t app = make_carousel_app();
      std::string frames;
      tui_host_t::run_scripted(app, "   ", 1, frames);
      log.fact("three gallops seat the horse at 2^3 = 8 mod 13",
               lv_digest_of(frames) == "[D] m13 g2 r8 o12 h1 s3 t0");
    }
    {
      tui_app_t app = make_carousel_app();
      std::string frames;
      tui_host_t::run_scripted(app, "kkk", 1, frames);
      log.fact("three seat-walks land on seat 4",
               lv_digest_of(frames) == "[D] m13 g2 r4 o12 h1 s0 t3");
    }
    {
      tui_app_t app = make_carousel_app();
      std::string frames;
      tui_host_t::run_scripted(app, "j", 1, frames);
      log.fact("one walk down from seat 1 wraps to seat 0",
               lv_digest_of(frames) == "[D] m13 g2 r0 o12 h1 s0 t1");
    }
    {
      tui_app_t app = make_carousel_app();
      std::string frames;
      tui_host_t::run_scripted(app, "[[[l", 1, frames);
      log.fact("m=10 g=3 : the song 1,3,9,7 closes at order 4",
               lv_digest_of(frames) == "[D] m10 g3 r1 o4 h1 s0 t0");
    }
    {
      tui_app_t app = make_carousel_app();
      std::string frames;
      tui_host_t::run_scripted(app, "[[[[[", 1, frames);
      log.fact("m=8 g=2 : the non-unit tangles -- 1,2,4,0 , the zero bin",
               lv_digest_of(frames) == "[D] m8 g2 r1 o4 h0 s0 t0");
    }
    {
      tui_app_t app = make_carousel_app();
      std::string frames;
      tui_host_t::run_scripted(app, "ll", 1, frames);
      log.fact("the multiplier climbs 2 -> 4 : order 6 mod 13",
               lv_digest_of(frames) == "[D] m13 g4 r1 o6 h1 s0 t0");
    }
    {
      // the seat-walk + gallop commute the hard way : 5 walks + 1 gallop
      tui_app_t app = make_carousel_app();
      std::string frames;
      tui_host_t::run_scripted(app, "kkkkk ", 1, frames);
      log.fact("five walks to seat 6 then one gallop : 6*2 = 12 mod 13",
               lv_digest_of(frames) == "[D] m13 g2 r12 o12 h1 s1 t5");
    }
    {
      // THE LAW : the song 's lattice
      cr_state_t st{};
      const cr_ladder_t L = cr_build_ladder(st);
      const auto forest = make_basic_forest<version_t{}>(L.rows);
      const cr_draft_t a = cr_draft_t::make(forest, L.seeds);
      const cr_draft_t o = cr_draft_t::make_oracle(forest, L.seeds);
      bool law = a.analysis_of_def == o.analysis_of_def;
      law = law && a.analysis_of_def[0].is_impure();
      for (uintlen_t i = 1; i < L.vals.size(); ++i)
        law = law &&
              a.analysis_of_def[i].op() == cr_op_t::args_mult_by_consts_op &&
              a.analysis_of_def[i].target() == i - 1;
      log.fact("THE LAW on m=13 g=2 : make == oracle , every song seat "
               "mult-by-consts in the seat before it , the atom impure",
               law);
    }
    {
      // the zero-bin recipe still multiplies
      cr_state_t st{};
      st.m = 8;
      const cr_ladder_t L = cr_build_ladder(st);
      const auto forest = make_basic_forest<version_t{}>(L.rows);
      const cr_draft_t a = cr_draft_t::make(forest, L.seeds);
      bool law = true;
      for (uintlen_t i = 1; i < L.vals.size(); ++i)
        law =
            law && a.analysis_of_def[i].op() == cr_op_t::args_mult_by_consts_op;
      log.fact("the tangled song 1,2,4,0 is still pure multiplication",
               law && L.vals.size() == 4);
    }
    {
      // hjkl + the ring keys each answer distinctly
      tui_app_t a1 = make_carousel_app();
      tui_app_t a2 = make_carousel_app();
      tui_app_t a3 = make_carousel_app();
      tui_app_t a4 = make_carousel_app();
      std::string f1, f2, f3, f4;
      tui_host_t::run_scripted(a1, "l", 1, f1); // safe base g=3
      tui_host_t::run_scripted(a2, "lh", 1, f2);
      tui_host_t::run_scripted(a3, "lj", 1, f3);
      tui_host_t::run_scripted(a4, "ll", 1, f4);
      log.fact("the hjkl quartet answers : lh / lj / ll all differ",
               f1 != f2 && f2 != f3 && f3 != f4 && f1 != f3 && f1 != f4 &&
                   f2 != f4);
      tui_app_t a5 = make_carousel_app();
      tui_app_t a6 = make_carousel_app();
      tui_app_t a7 = make_carousel_app();
      std::string f5, f6, f7;
      tui_host_t::run_scripted(a5, "[", 1, f5);
      tui_host_t::run_scripted(a6, "]", 1, f6);
      tui_host_t::run_scripted(a7, " ", 1, f7);
      log.fact("the ring keys [ ] and the gallop space differ",
               f5 != f6 && f6 != f7 && f5 != f7);
    }
    {
      // 'r' resets , 'q' quits , determinism
      tui_app_t app = make_carousel_app();
      std::string frames;
      tui_host_t::run_scripted(app, " kk r", 1, frames);
      log.fact("'r' parks the horse back at the mint ( gallops 0 )",
               lv_digest_of(frames) == "[D] m13 g2 r1 o12 h1 s0 t0");
      tui_app_t app2 = make_carousel_app();
      std::string frames2;
      const uintlen_t steps = tui_host_t::run_scripted(app2, "q", 0, frames2);
      log.fact("a lone 'q' quits with no settled frame",
               steps == 0 && frames2.empty());
      tui_app_t a1 = make_carousel_app();
      tui_app_t a2 = make_carousel_app();
      std::string f1, f2;
      const std::string script = " k[]lhkk[] r kq";
      tui_host_t::run_scripted(a1, script, 0, f1);
      tui_host_t::run_scripted(a2, script, 0, f2);
      log.fact("the same 15-key script twice renders byte-identical streams",
               f1 == f2);
      const char *why = "";
      log.fact("the 14-frame stream audits clean ( 24x80 CSI-clean )",
               lv_frames_ok(f1, uintlen_t(script.size() - 1), why));
      tui_app_t a3 = make_carousel_app();
      std::string f3;
      tui_host_t::run_scripted(a3, "  ", 1, f3);
      log.fact("a 2-gallop ride + settle audits as 3 clean frames",
               lv_frames_ok(f3, 3, why));
    }
    {
      // the idle pulse
      tui_app_t app = make_carousel_app();
      std::string frames;
      const uintlen_t steps = tui_host_t::run_scripted(app, "", 5, frames);
      log.fact("an empty script with settle 5 renders 5 idle frames",
               steps == 5 && frames.size() == 5 * lv_frame_bytes_v);
      log.fact("the idle frames animate ( the pulse ) but the digest holds",
               frames.substr(0, lv_frame_bytes_v) !=
                       frames.substr(3 * lv_frame_bytes_v) &&
                   lv_digest_of(frames) == "[D] m13 g2 r1 o12 h1 s0 t0");
    }
    {
      // the piped face
      tui_host_t host{};
      tui_app_t app = make_carousel_app();
      std::string capture;
      host.run_piped(app, " k q", 30, capture);
      log.fact("run_piped captures whole frames end-to-end",
               capture.size() >= lv_frame_bytes_v &&
                   capture.find("coasts to a stop") != std::string::npos);
    }
  }

  { // the self-fuzz : the LCG vs the brutes
    uintlen_t checks = 0, fails = 0;
    const std::string key_bag = "jkhl[] fr";
    // arm A : random rings -- the app 's iterative song vs the model 's
    // binary-exponentiation song , plus the order minimality brute
    for (uintlen_t round = 0; round < 300; ++round) {
      cr_state_t st{};
      st.m = 3 + uintlen_t(lv_lcg(state) % 38u);
      st.g = 2 + uintlen_t(lv_lcg(state) % (st.m - 2u));
      st.clamp_g();
      cr_model_t mo{};
      mo.m = st.m;
      mo.g = st.g;
      ++checks;
      const std::vector<uintlen_t> a_vals = cr_orbit(st.m, st.g);
      const std::vector<uintlen_t> b_vals = mo.song();
      if (a_vals != b_vals)
        ++fails;
      ++checks;
      if (cr_harmonic(st.m, st.g) != mo.harmonic())
        ++fails;
      if (mo.harmonic()) {
        // minimality : no smaller positive k with g^k == 1
        const uintlen_t k = uintlen_t(a_vals.size());
        bool minimal = true;
        for (uintlen_t i = 1; i < k; ++i)
          if (cr_model_t::cr_pow(st.g, i, st.m) == 1 % st.m)
            minimal = false;
        ++checks;
        if (!minimal)
          ++fails;
        ++checks;
        if (cr_model_t::cr_pow(st.g, k, st.m) != 1 % st.m)
          ++fails;
      } else {
        // the tangle : the repeat lands past the atom -- the song 's
        // tail never revisits 1
        ++checks;
        const uintlen_t tail =
            cr_model_t::cr_pow(st.g, uintlen_t(a_vals.size() + 1u), st.m);
        if (tail == 1 % st.m)
          ++fails;
      }
    }
    // arm B : the lattice differential on random rings
    for (uintlen_t round = 0; round < 150; ++round) {
      cr_state_t st{};
      st.m = 3 + uintlen_t(lv_lcg(state) % 38u);
      st.g = 2 + uintlen_t(lv_lcg(state) % (st.m - 2u));
      st.clamp_g();
      const cr_ladder_t L = cr_build_ladder(st);
      const auto forest = make_basic_forest<version_t{}>(L.rows);
      const cr_draft_t a = cr_draft_t::make(forest, L.seeds);
      const cr_draft_t o = cr_draft_t::make_oracle(forest, L.seeds);
      ++checks;
      if (a.analysis_of_def != o.analysis_of_def)
        ++fails;
      bool law = a.analysis_of_def[0].is_impure();
      for (uintlen_t i = 1; i < L.vals.size(); ++i)
        law =
            law && a.analysis_of_def[i].op() == cr_op_t::args_mult_by_consts_op;
      ++checks;
      if (!law)
        ++fails;
    }
    // arm C : the real app driven by random scripts vs the model
    for (uintlen_t round = 0; round < 120; ++round) {
      cr_model_t mo{};
      std::string script;
      const uintlen_t len = uintlen_t(4 + lv_lcg(state) % 20u);
      for (uintlen_t i = 0; i < len; ++i)
        script.push_back(key_bag[size_t(lv_lcg(state) % 9u)]);
      tui_app_t app = make_carousel_app();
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
    std::printf("carousel self-fuzz: %llu checks, %llu fails\n",
                (unsigned long long)checks, (unsigned long long)fails);
    if (fails)
      log.failed++;
  }
  return log.finish() ? 0 : 1;
}
} // namespace carousel_ns
using carousel_ns::run_carousel;
} // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int
run_test_graph_users_tui_live_comp_agent_b_usage_carousel(int argc,
                                                          char **argv) {
  (void)argc;
  (void)argv;
  return run_carousel();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_TUI_LIVE_agent_b_carousel_FILE_
