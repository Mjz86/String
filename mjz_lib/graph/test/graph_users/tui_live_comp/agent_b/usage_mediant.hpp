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
// usage_mediant.hpp -- THE ABSURD ARITHMETIC BAZAAR stall 1 -- THE MEDIANT
// BAZAAR ( the fraction flea-market ) . the buyer walks the Stern-Brocot
// tree : every stall between the two aisle bounds sells exactly ONE rational
// -- the MEDIANT ( a+c ) / ( b+d ) -- so the whole market only ever ADDS .
// the lattice ( ssa_linear_analysis ) certifies the law live : every stall
// def on the walk is args_only_added , the two atoms ( 0/1 and the
// infinity stall 1/0 ) stay impure . the receipt of a stall is its continued
// fraction ( the Euclid run ) ; the neighbors ' determinant stays +-1 (
// the untouchable-certificate ) . the basket 's bill is the bazaar 's own
// fresh-sum : a/b + c/d is priced ( a+c ) / ( b+d ) -- two halves make a
// half . the state rides the closure 's captures : the keys j / k walk ,
// h climbs up , b buys , l listens to the barker , ! resets , q quits .
#ifndef MJZ_SRC_TUI_LIVE_agent_b_mediant_FILE_
#define MJZ_SRC_TUI_LIVE_agent_b_mediant_FILE_
#include "../../../../ssa_linear_analysis.hpp"
#include "agent_b_live_common.hpp"

namespace mjz::graph_ns::test_ns {
namespace mediant_ns {

using namespace mjz;
using md_draft_t = def_linear_analysis_result_t<version_t{}>;
using md_def_t = md_draft_t::def_t;
using md_op_t = md_def_t::op_flag_e;

inline constexpr uintlen_t md_max_depth_v = 16;
inline constexpr uintlen_t md_basket_max_v = 8;

// ---------------------------------------------------------------------
// the walk state ( also the fuzz model 's mirror target )
struct md_state_t {
  uintlen_t la{0}, lb{1}, ra{1}, rb{0};          // the aisle bounds L and R
  std::vector<std::array<uintlen_t, 4>> stack{}; // saved bounds per depth
  std::string path{}; // 'L' per left descent , 'R' per right
  std::vector<std::array<uintlen_t, 2>> basket{}; // the bought rationals
  std::string msg{"welcome -- every stall sells the mediant"};
  uintlen_t tick{};
  uintlen_t barked{};
  bool quit{};

  uintlen_t na() const noexcept { return la + ra; }
  uintlen_t nb() const noexcept { return lb + rb; }
  void reset() noexcept {
    la = 0;
    lb = 1;
    ra = 1;
    rb = 0;
    stack.clear();
    path.clear();
    basket.clear();
    msg = "welcome -- every stall sells the mediant";
    barked = 0;
    quit = false;
  }
};

inline void md_apply_key(md_state_t &st, char key) noexcept {
  if (st.quit)
    return;
  if (key == 'q') {
    st.quit = true;
    st.msg = "the bazaar closes -- the fractions keep mediating";
    return;
  }
  if (key == 'j' || key == 'k') {
    if (st.path.size() >= md_max_depth_v) {
      st.msg = "the flea-market is 16 aisles deep -- climb up first";
      return;
    }
    st.stack.push_back({{st.la, st.lb, st.ra, st.rb}});
    const uintlen_t na = st.na(), nb = st.nb();
    if (key == 'j') {
      st.ra = na;
      st.rb = nb;
      st.path.push_back('L');
      st.msg = "left -- the smaller neighbor moves in";
    } else {
      st.la = na;
      st.lb = nb;
      st.path.push_back('R');
      st.msg = "right -- the larger neighbor moves in";
    }
    return;
  }
  if (key == 'h' || key == 'u') {
    if (st.stack.empty()) {
      st.msg = "at the mint gate -- no aisle above to climb";
      return;
    }
    const auto top = st.stack.back();
    st.stack.pop_back();
    st.la = top[0];
    st.lb = top[1];
    st.ra = top[2];
    st.rb = top[3];
    if (!st.path.empty())
      st.path.pop_back();
    st.msg = "climbing up one aisle toward the mint";
    return;
  }
  if (key == 'b' || key == '\n') {
    if (st.basket.size() >= md_basket_max_v) {
      st.msg = "the basket holds 8 -- the bazaar stops selling";
      return;
    }
    st.basket.push_back({{st.na(), st.nb()}});
    st.msg = "bought the mediant -- the bill adds the bazaar way";
    return;
  }
  if (key == 'l') {
    ++st.barked;
    st.msg = "the barker cries : two neighbors , one price , never a product";
    return;
  }
  if (key == '!') {
    const uintlen_t tick_keep = st.tick;
    st.reset();
    st.tick = tick_keep;
    st.msg = "the bazaar resets -- back between the two atoms";
    return;
  }
}

// the Euclid continued fraction of the stall a/b ( the receipt )
inline std::vector<uintlen_t> md_cf(uintlen_t a, uintlen_t b) {
  std::vector<uintlen_t> terms{};
  while (b) {
    terms.push_back(a / b);
    const uintlen_t r = a % b;
    a = b;
    b = r;
  }
  if (terms.empty())
    terms.push_back(0);
  return terms;
}

inline std::string md_cf_str(const std::vector<uintlen_t> &terms) {
  std::string s = "[";
  for (uintlen_t i = 0; i < terms.size(); ++i) {
    if (i)
      s += ",";
    s += lv_num(terms[i]);
  }
  s += "]";
  return s;
}

inline uintlen_t md_cf_sum(const std::vector<uintlen_t> &terms) {
  uintlen_t s{};
  for (uintlen_t t : terms)
    s += t;
  return s;
}

// ---------------------------------------------------------------------
// the lattice ride : the walk 's stall ladder as a def-graph . the atoms
// 0/1 and 1/0 are impure seeds ; every mediant stall has the two aisle
// bounds as args and an args_only_added seed -- THE BAZAAR NEVER
// MULTIPLIES is exactly the lattice 's verdict .
struct md_ladder_t {
  std::vector<std::vector<uintlen_t>> rows{};
  std::vector<md_def_t> seeds{};
  std::vector<std::array<uintlen_t, 2>> frac{}; // node id -> ( a , b )
};

inline md_ladder_t md_build_ladder(const md_state_t &st) {
  md_ladder_t L{};
  L.rows.assign(2, {});
  L.seeds.assign(2, md_def_t::make_impure());
  L.frac.assign(2, {});
  L.frac[0] = {{0, 1}}; // the zero atom
  L.frac[1] = {{1, 0}}; // the infinity atom
  uintlen_t la = st.la, lb = st.lb, ra = st.ra, rb = st.rb;
  uintlen_t il = 0, ir = 1;
  auto node_of = [&](uintlen_t a, uintlen_t b) {
    for (uintlen_t i = 0; i < L.frac.size(); ++i)
      if (L.frac[i][0] == a && L.frac[i][1] == b)
        return i;
    L.frac.push_back({{a, b}});
    L.rows.push_back({{il, ir}});
    L.seeds.push_back(md_def_t::make_args_only_added());
    return uintlen_t(L.frac.size() - 1);
  };
  for (char c : st.path) {
    const uintlen_t na = la + ra, nb = lb + rb;
    const uintlen_t idm = node_of(na, nb);
    if (c == 'L') {
      ra = na;
      rb = nb;
      ir = idm;
    } else {
      la = na;
      lb = nb;
      il = idm;
    }
  }
  // the shop window itself : the current mediant stall
  (void)node_of(la + ra, lb + rb);
  return L;
}

inline md_draft_t md_analyze(const md_state_t &st) {
  const md_ladder_t L = md_build_ladder(st);
  return md_draft_t::make(make_basic_forest<version_t{}>(L.rows), L.seeds);
}

inline md_draft_t md_analyze_oracle(const md_state_t &st) {
  const md_ladder_t L = md_build_ladder(st);
  return md_draft_t::make_oracle(make_basic_forest<version_t{}>(L.rows),
                                 L.seeds);
}

// the one-line digest riding every frame
inline std::string md_digest(const md_state_t &st) {
  const std::vector<uintlen_t> cf = md_cf(st.na(), st.nb());
  uintlen_t bill_a = 0, bill_b = 0;
  for (const auto &f : st.basket) {
    bill_a += f[0];
    bill_b += f[1];
  }
  std::string out = "[D] d";
  out += lv_num(st.path.size());
  out += " s";
  out += lv_num(st.na());
  out += "/";
  out += lv_num(st.nb());
  out += " c";
  out += lv_num(md_cf_sum(cf));
  out += " b";
  out += lv_num(st.basket.size());
  out += " m";
  out += lv_num(bill_a);
  out += "/";
  out += lv_num(bill_b);
  out += " k";
  out += lv_num(st.barked);
  return out;
}

inline void md_render(const md_state_t &st, std::string &out) noexcept {
  md_draft_t view = md_analyze(st);
  const std::vector<uintlen_t> cf = md_cf(st.na(), st.nb());
  std::vector<std::string> lines{};
  const char pulse[4] = {'|', '/', '-', '\\'};
  lines.push_back(lv_center(std::string("THE MEDIANT BAZAAR -- the "
                                        "fraction flea-market ") +
                                pulse[st.tick % 4],
                            80));
  lines.push_back(" j=left k=right h=up b=buy l=listen !=reset q=quit");
  lines.push_back(std::string(" depth ") + lv_num(st.path.size()) + "/" +
                  lv_num(md_max_depth_v) + "   path \"" + st.path + "\"");
  lines.push_back(" " + st.msg);
  lines.push_back(std::string(" the aisle :  [") + lv_num(st.la) + "/" +
                  lv_num(st.lb) + "] --- MEDIANT [" + lv_num(st.na()) + "/" +
                  lv_num(st.nb()) + "] --- [" + lv_num(st.ra) + "/" +
                  lv_num(st.rb) + "]");
  const long long det =
      (static_cast<long long>(st.la) * static_cast<long long>(st.rb)) -
      (static_cast<long long>(st.lb) * static_cast<long long>(st.ra));
  lines.push_back(std::string(" the untouchable certificate :  ad - bc = ") +
                  (det < 0 ? std::string("-") : std::string()) +
                  lv_num(uintlen_t(det < 0 ? -det : det)) +
                  " ( the neighbors never touch )");
  lines.push_back(" the receipt :  " + lv_num(st.na()) + "/" + lv_num(st.nb()) +
                  " = " + md_cf_str(cf));
  lines.push_back(" the walk ladder -- the lattice words :");
  {
    const md_ladder_t L = md_build_ladder(st);
    uintlen_t shown = 0;
    for (uintlen_t i = 2; i < L.frac.size() && shown < 6; ++i, ++shown) {
      const md_def_t &w = view.analysis_of_def[i];
      const char *word = "added";
      if (w.is_impure())
        word = "impure";
      else if (w.op() == md_op_t::args_only_added_op)
        word = "added";
      else
        word = "other";
      std::string r = "   stall ";
      r += lv_num(L.frac[i][0]) + "/" + lv_num(L.frac[i][1]);
      while (r.size() < 18)
        r += ' ';
      r += std::string("word ") + word + "  args 2";
      lines.push_back(r);
    }
  }
  lines.push_back(" the law : every stall is args_only_added -- the");
  lines.push_back(" bazaar NEVER multiplies ; only the two atoms stay");
  lines.push_back(" impure ( 0/1 and the infinity stall 1/0 ).");
  lines.push_back(" the basket ( the fresh-sum bill ) :");
  {
    std::string r = " ";
    uintlen_t bill_a = 0, bill_b = 0;
    for (const auto &f : st.basket) {
      if (r.size() > 66)
        break;
      r += lv_num(f[0]) + "/" + lv_num(f[1]) + " ";
      bill_a += f[0];
      bill_b += f[1];
    }
    if (st.basket.empty()) {
      r += "( empty )";
    } else {
      r += "=> bill " + lv_num(bill_a) + "/" + lv_num(bill_b);
    }
    lines.push_back(r);
  }
  lines.push_back(" two halves make a half : 1/2 + 1/2 prices as 2/4 .");
  lines.push_back(" " + md_digest(st));
  lv_render(out, lines);
}

} // namespace mediant_ns

// the app face : the closure 's captures ARE the state .
inline tui_app_t make_mediant_app() noexcept {
  mediant_ns::md_state_t st{};
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      mediant_ns::md_apply_key(st, key);
    ++st.tick;
    mediant_ns::md_render(st, io);
    return !st.quit;
  };
  return app;
}

namespace mediant_ns {

// ---------------------------------------------------------------------
// the independent replay model ( the fuzz oracle ) : the same walking
// rules but the stall is computed by CONTINUED FRACTIONS over the path
// run-lengths ( convergents via the multiply recurrence ) -- zero shared
// code with the app 's fresh-sum transition path .
struct md_model_t {
  std::string path{};
  std::vector<std::array<uintlen_t, 2>> basket{};
  uintlen_t barked{};
  bool quit{};

  void key(char k) {
    if (quit)
      return;
    if (k == 'q') {
      quit = true;
      return;
    }
    if ((k == 'j' || k == 'k') && path.size() < md_max_depth_v) {
      path.push_back(k == 'j' ? 'L' : 'R');
      return;
    }
    if (k == 'h' || k == 'u') {
      if (!path.empty())
        path.pop_back();
      return;
    }
    if (k == 'b' || k == '\n') {
      if (basket.size() < md_basket_max_v)
        basket.push_back({{na(), nb()}});
      return;
    }
    if (k == 'l') {
      ++barked;
      return;
    }
    if (k == '!') {
      path.clear();
      basket.clear();
      barked = 0;
      return;
    }
  }

  // the run-lengths of the path ( alternating L / R runs )
  std::vector<uintlen_t> runs() const {
    std::vector<uintlen_t> r{};
    uintlen_t i = 0;
    while (i < path.size()) {
      uintlen_t j = i;
      while (j < path.size() && path[j] == path[i])
        ++j;
      r.push_back(j - i);
      i = j;
    }
    return r;
  }

  // the stall by CF convergents : a0 = the leading R-run ( or 0 ) , the
  // last run +1 ( the standard Stern-Brocot path <-> CF bridge ) .
  std::array<uintlen_t, 2> stall() const {
    const std::vector<uintlen_t> rn = runs();
    std::vector<uintlen_t> terms{};
    if (rn.empty())
      terms.push_back(1); // the root stall 1/1
    else {
      const bool starts_r = path[0] == 'R';
      const uintlen_t lead = starts_r ? rn[0] : 0;
      terms.push_back(lead);
      for (uintlen_t i = starts_r ? 1 : 0; i < rn.size(); ++i)
        terms.push_back(rn[i]);
      terms.back() += 1;
      if (terms.back() == 0)
        terms.back() = 1;
    }
    // the convergents : p_i = a_i p_{i-1} + p_{i-2} ( multiply-recurrence )
    long long p0 = 1, q0 = 0, p1 = static_cast<long long>(terms[0]), q1 = 1;
    for (uintlen_t i = 1; i < terms.size(); ++i) {
      const long long p = static_cast<long long>(terms[i]) * p1 + p0;
      const long long q = static_cast<long long>(terms[i]) * q1 + q0;
      p0 = p1;
      q0 = q1;
      p1 = p;
      q1 = q;
    }
    return {{uintlen_t(p1), uintlen_t(q1)}};
  }
  uintlen_t na() const { return stall()[0]; }
  uintlen_t nb() const { return stall()[1]; }
  uintlen_t cf_sum() const {
    std::vector<uintlen_t> terms{};
    if (!path.empty()) {
      const bool starts_r = path[0] == 'R';
      terms.push_back(starts_r ? runs()[0] : 0);
      for (uintlen_t i = starts_r ? 1 : 0; i < runs().size(); ++i)
        terms.push_back(runs()[i]);
      terms.back() += 1;
    } else {
      terms.push_back(1);
    }
    uintlen_t s{};
    for (uintlen_t t : terms)
      s += t;
    return s;
  }
  std::string digest() const {
    uintlen_t bill_a = 0, bill_b = 0;
    for (const auto &f : basket) {
      bill_a += f[0];
      bill_b += f[1];
    }
    std::string out = "[D] d";
    out += lv_num(path.size());
    out += " s";
    out += lv_num(na());
    out += "/";
    out += lv_num(nb());
    out += " c";
    out += lv_num(cf_sum());
    out += " b";
    out += lv_num(basket.size());
    out += " m";
    out += lv_num(bill_a);
    out += "/";
    out += lv_num(bill_b);
    out += " k";
    out += lv_num(barked);
    return out;
  }
};

// ---------------------------------------------------------------------
inline int run_mediant() noexcept {
  lv_factlog_t log{"mediant"};
  uint64_t state = 0x6d656469616e7431ull;

  { // the pinned facts
    {
      tui_app_t app = make_mediant_app();
      std::string frames;
      tui_host_t::run_scripted(app, "", 1, frames);
      log.fact("the opening board : the root stall 1/1 between the atoms",
               lv_digest_of(frames) == "[D] d0 s1/1 c1 b0 m0/0 k0");
    }
    {
      tui_app_t app = make_mediant_app();
      std::string frames;
      tui_host_t::run_scripted(app, "jjj", 1, frames);
      log.fact("path LLL prices the stall 1/4 ( receipt [0;4] )",
               lv_digest_of(frames) == "[D] d3 s1/4 c4 b0 m0/0 k0");
    }
    {
      tui_app_t app = make_mediant_app();
      std::string frames;
      tui_host_t::run_scripted(app, "kkk", 1, frames);
      log.fact("path RRR prices the stall 4/1 ( receipt [4] )",
               lv_digest_of(frames) == "[D] d3 s4/1 c4 b0 m0/0 k0");
    }
    {
      tui_app_t app = make_mediant_app();
      std::string frames;
      tui_host_t::run_scripted(app, "jk", 1, frames);
      log.fact("path LR prices the stall 2/3 ( receipt [0;1,2] )",
               lv_digest_of(frames) == "[D] d2 s2/3 c3 b0 m0/0 k0");
    }
    {
      tui_app_t app = make_mediant_app();
      std::string frames;
      tui_host_t::run_scripted(app, "kjj", 1, frames);
      log.fact("path RLL prices the stall 4/3 ( receipt [1;3] )",
               lv_digest_of(frames) == "[D] d3 s4/3 c4 b0 m0/0 k0");
    }
    {
      // the fresh-sum bill : two halves make a half
      tui_app_t app = make_mediant_app();
      std::string frames;
      tui_host_t::run_scripted(app, "jbb", 1, frames);
      log.fact("buying 1/2 twice bills the bazaar way : 2/4 ( = 1/2 )",
               lv_digest_of(frames) == "[D] d1 s1/2 c2 b2 m2/4 k0");
    }
    {
      // the climb and the reset
      tui_app_t app_a = make_mediant_app();
      std::string fa;
      tui_host_t::run_scripted(app_a, "jj", 1, fa);
      tui_app_t app_b = make_mediant_app();
      std::string fb;
      tui_host_t::run_scripted(app_b, "jjjh", 1, fb);
      log.fact("'h' climbs one aisle : jjjh answers the jj board exactly",
               lv_digest_of(fa) == lv_digest_of(fb));
      tui_app_t app_c = make_mediant_app();
      std::string fc;
      tui_host_t::run_scripted(app_c, "jjjk!", 1, fc);
      log.fact("'!' resets to the root stall 1/1",
               lv_digest_of(fc) == "[D] d0 s1/1 c1 b0 m0/0 k0");
    }
    {
      // 'l' the barker -- a distinct sixth verb
      tui_app_t app = make_mediant_app();
      std::string frames;
      tui_host_t::run_scripted(app, "ll", 1, frames);
      log.fact("'l' wakes the barker twice ( k2 on the digest )",
               lv_digest_of(frames) == "[D] d0 s1/1 c1 b0 m0/0 k2");
    }
    {
      // 'q' quits ; a typed prefix still renders the quit frame
      tui_app_t app = make_mediant_app();
      std::string frames;
      const uintlen_t steps = tui_host_t::run_scripted(app, "q", 0, frames);
      log.fact("a lone 'q' quits with no settled frame",
               steps == 0 && frames.empty());
      tui_app_t app2 = make_mediant_app();
      std::string frames2;
      const uintlen_t steps2 = tui_host_t::run_scripted(app2, "jq", 0, frames2);
      log.fact("'q' after a walk stops the stream at the walk frame",
               steps2 == 1 && frames2.size() == lv_frame_bytes_v);
    }
    {
      // the lattice law on a hand walk
      md_state_t st{};
      for (char c : std::string("jkjjkjjk"))
        md_apply_key(st, c);
      const md_draft_t a = md_analyze(st);
      const md_draft_t o = md_analyze_oracle(st);
      bool law = a.analysis_of_def == o.analysis_of_def;
      for (uintlen_t i = 2; i < uintlen_t(a.analysis_of_def.size()); ++i)
        law = law && a.analysis_of_def[i].op() == md_op_t::args_only_added_op;
      law = law && a.analysis_of_def[0].is_impure() &&
            a.analysis_of_def[1].is_impure();
      log.fact("THE LAW on jkjjkjjk : make == oracle and every stall "
               "additive , the atoms impure",
               law);
    }
    {
      // the untouchable certificate + the Euclid receipt
      md_state_t st{};
      for (char c : std::string("kjjkhjkk"))
        md_apply_key(st, c);
      const long long det =
          (static_cast<long long>(st.la) * static_cast<long long>(st.rb)) -
          (static_cast<long long>(st.lb) * static_cast<long long>(st.ra));
      const std::vector<uintlen_t> cf = md_cf(st.na(), st.nb());
      // fold [a0;a1..] from the tail back to the fraction
      std::vector<uintlen_t> t = cf;
      long long num = static_cast<long long>(t.back()), den = 1;
      for (uintlen_t i = t.size() - 1; i-- > 0;) {
        const long long nn = static_cast<long long>(t[i]) * num + den;
        const long long dd = num;
        num = nn;
        den = dd;
      }
      log.fact("the neighbors stay untouchable : |ad - bc| == 1",
               det == 1 || det == -1);
      log.fact("the receipt re-folds to the stall : [CF] == a/b",
               num == static_cast<long long>(st.na()) &&
                   den == static_cast<long long>(st.nb()));
    }
    {
      // three DIFFERENT scripts render DIFFERENT streams
      tui_app_t a1 = make_mediant_app();
      tui_app_t a2 = make_mediant_app();
      tui_app_t a3 = make_mediant_app();
      std::string f1, f2, f3;
      tui_host_t::run_scripted(a1, "jj", 1, f1);
      tui_host_t::run_scripted(a2, "kk", 1, f2);
      tui_host_t::run_scripted(a3, "jk", 1, f3);
      log.fact("the hjkl trio answers : 'jj' / 'kk' / 'jk' differ",
               f1 != f2 && f2 != f3 && f1 != f3);
      tui_app_t a4 = make_mediant_app();
      tui_app_t a5 = make_mediant_app();
      tui_app_t a6 = make_mediant_app();
      tui_app_t a7 = make_mediant_app();
      std::string f4, f5, f6, f7;
      tui_host_t::run_scripted(a4, "j", 1, f4);
      tui_host_t::run_scripted(a5, "k", 1, f5);
      tui_host_t::run_scripted(a6, "h", 1, f6);
      tui_host_t::run_scripted(a7, "l", 1, f7);
      log.fact("the raw keys j / k / h / l each render distinct frames",
               f4 != f5 && f5 != f6 && f6 != f7 && f4 != f6 && f4 != f7 &&
                   f5 != f7);
    }
    {
      // determinism + the 12-frame audit
      tui_app_t a1 = make_mediant_app();
      tui_app_t a2 = make_mediant_app();
      std::string f1, f2;
      const std::string script = "jjkkjhjbb!jkq";
      tui_host_t::run_scripted(a1, script, 0, f1);
      tui_host_t::run_scripted(a2, script, 0, f2);
      log.fact("the same 13-key script twice renders byte-identical streams",
               f1 == f2);
      const char *why = "";
      log.fact("the 12-frame stream audits clean ( 24x80 CSI-clean )",
               lv_frames_ok(f1, uintlen_t(script.size() - 1), why));
      tui_app_t a3 = make_mediant_app();
      std::string f3;
      tui_host_t::run_scripted(a3, "jj", 1, f3);
      log.fact("a 3-key walk + settle audits as 3 clean frames",
               lv_frames_ok(f3, 3, why));
    }
    {
      // the idle pulse + the empty tick
      tui_app_t app = make_mediant_app();
      std::string frames;
      const uintlen_t steps = tui_host_t::run_scripted(app, "", 5, frames);
      log.fact("an empty script with settle 5 renders 5 idle frames",
               steps == 5 && frames.size() == 5 * lv_frame_bytes_v);
      log.fact("the idle frames animate ( the pulse ) but the digest holds",
               frames.substr(0, lv_frame_bytes_v) !=
                       frames.substr(3 * lv_frame_bytes_v) &&
                   lv_digest_of(frames) == "[D] d0 s1/1 c1 b0 m0/0 k0");
    }
    {
      // the piped face ( the two queues , both threads , real pipes )
      tui_host_t host{};
      tui_app_t app = make_mediant_app();
      std::string capture;
      host.run_piped(app, "jkq", 30, capture);
      log.fact("run_piped captures whole frames end-to-end",
               capture.size() >= lv_frame_bytes_v &&
                   capture.find("closes") != std::string::npos);
    }
  }

  { // the self-fuzz : the LCG vs the brutes
    uintlen_t checks = 0, fails = 0;
    const std::string key_bag = "jkhbl!";
    // arm A : random walks -- the app 's fresh-sum transition vs the
    // model 's CF-convergent stall ( two disjoint code paths )
    for (uintlen_t round = 0; round < 300; ++round) {
      md_state_t st{};
      md_model_t mo{};
      const uintlen_t len = uintlen_t(lv_lcg(state) % 14u);
      std::string script;
      for (uintlen_t i = 0; i < len; ++i) {
        const char k = key_bag[size_t(lv_lcg(state) % 7u)];
        script.push_back(k);
      }
      for (char k : script) {
        md_apply_key(st, k);
        mo.key(k);
      }
      ++checks;
      if (md_digest(st) != mo.digest())
        ++fails;
      ++checks;
      const long long det =
          (static_cast<long long>(st.la) * static_cast<long long>(st.rb)) -
          (static_cast<long long>(st.lb) * static_cast<long long>(st.ra));
      if (det != 1 && det != -1)
        ++fails;
      // the Euclid receipt vs the folded convergents of the model
      ++checks;
      const std::array<uintlen_t, 2> stall = mo.stall();
      const std::vector<uintlen_t> cf = md_cf(stall[0], stall[1]);
      long long num = static_cast<long long>(cf.back()), den = 1;
      for (uintlen_t i = cf.size() - 1; i-- > 0;) {
        const long long nn = static_cast<long long>(cf[i]) * num + den;
        const long long dd = num;
        num = nn;
        den = dd;
      }
      if (num != static_cast<long long>(stall[0]) ||
          den != static_cast<long long>(stall[1]))
        ++fails;
    }
    // arm B : the lattice differential -- make vs make_oracle + the law
    for (uintlen_t round = 0; round < 150; ++round) {
      md_state_t st{};
      const uintlen_t len = uintlen_t(lv_lcg(state) % 16u);
      for (uintlen_t i = 0; i < len; ++i)
        md_apply_key(st, lv_lcg(state) % 2u ? 'j' : 'k');
      const md_ladder_t L = md_build_ladder(st);
      const auto forest = make_basic_forest<version_t{}>(L.rows);
      const md_draft_t a = md_draft_t::make(forest, L.seeds);
      const md_draft_t o = md_draft_t::make_oracle(forest, L.seeds);
      ++checks;
      if (a.analysis_of_def != o.analysis_of_def)
        ++fails;
      bool law = true;
      for (uintlen_t i = 2; i < uintlen_t(a.analysis_of_def.size()); ++i)
        law = law && a.analysis_of_def[i].op() == md_op_t::args_only_added_op;
      law = law && a.analysis_of_def[0].is_impure() &&
            a.analysis_of_def[1].is_impure();
      ++checks;
      if (!law)
        ++fails;
      // the walk 's stall count == the walk length + the window
      ++checks;
      if (a.analysis_of_def.size() != L.frac.size())
        ++fails;
    }
    // arm C : the real app driven by random scripts vs the model
    for (uintlen_t round = 0; round < 120; ++round) {
      md_model_t mo{};
      std::string script;
      const uintlen_t len = uintlen_t(4 + lv_lcg(state) % 20u);
      for (uintlen_t i = 0; i < len; ++i)
        script.push_back(key_bag[size_t(lv_lcg(state) % 6u)]);
      tui_app_t app = make_mediant_app();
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
    std::printf("mediant self-fuzz: %llu checks, %llu fails\n",
                (unsigned long long)checks, (unsigned long long)fails);
    if (fails)
      log.failed++;
  }
  return log.finish() ? 0 : 1;
}
} // namespace mediant_ns
using mediant_ns::run_mediant;
} // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int
run_test_graph_users_tui_live_comp_agent_b_usage_mediant(int argc,
                                                         char **argv) {
  (void)argc;
  (void)argv;
  return run_mediant();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_TUI_LIVE_agent_b_mediant_FILE_
