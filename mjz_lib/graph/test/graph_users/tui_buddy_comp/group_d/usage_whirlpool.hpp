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
// usage_whirlpool.hpp -- group_d / b1 game 2 : WHIRLPOOL , the eddy nursery .
// seven nodes off the source 0 ; the keeper ties + cuts runs ( j/k bank ,
// u/d mark , a tie , x cut ) and EVERY step the real loop.hpp kernel
// re-derives the eddies . win : fry 1..5 in eddies , 2 eddies , drain 6 free .
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_buddy_comp_group_d_usage_whirlpool_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_buddy_comp_group_d_usage_whirlpool_FILE_
#include "../../../../loop.hpp"
#include "../../../../search_dominance_intervals.hpp"
#include "../../../tui_host.hpp"
namespace mjz::graph_ns::test_ns {
namespace whirlpool_detail {
using namespace mjz;
using namespace mjz::graph_ns;
using whp_rows_t = std::vector<std::vector<uintlen_t>>;
inline constexpr uintlen_t whp_nodes = 7,
                           whp_frame_bytes = uintlen_t(7 + 24 * 81);
inline whp_rows_t whp_initial_succ() noexcept {
  whp_rows_t s(whp_nodes);
  s[0] = {1};
  s[1] = {2};
  s[2] = {3};
  s[3] = {4};
  s[4] = {5};
  s[5] = {6};
  return s;
}
inline std::vector<uintlen_t>
whp_isect(const std::vector<uintlen_t> &a,
          const std::vector<uintlen_t> &b) noexcept {
  std::vector<uintlen_t> both;
  std::set_intersection(a.begin(), a.end(), b.begin(), b.end(),
                        std::back_inserter(both));
  return both;
}
// my dominator sets ( the input stage ) : dom(v) = {v} + the intersection over
// the reachable preds ( all-seeded : identical -- visited v has a seen pred ) .
inline auto whp_dom_sets(const whp_rows_t &succ) noexcept {
  const uintlen_t n = uintlen_t(succ.size());
  std::vector<uintlen_t> order{uintlen_t(0)}, seen(n, 0), all;
  seen[0] = 1;
  for (uintlen_t it{}; it < order.size(); ++it)
    for (uintlen_t v : succ[size_t(order[it])])
      if (!seen[v]) {
        seen[v] = 1;
        order.push_back(v);
      }
  whp_rows_t preds(n);
  std::vector<std::vector<uintlen_t>> dom(n);
  for (uintlen_t u{}; u < n; ++u)
    for (uintlen_t v : succ[size_t(u)])
      preds[size_t(v)].push_back(u);
  for (uintlen_t v{}; v < n; ++v)
    if (seen[v])
      all.push_back(v);
  dom[0].push_back(0);
  for (uintlen_t v = 1; v < n; ++v)
    if (seen[v])
      dom[size_t(v)] = all;
  for (bool go{true}; go;) {
    go = false;
    for (uintlen_t v : order) {
      if (!v)
        continue;
      std::vector<uintlen_t> next = all;
      for (uintlen_t p : preds[size_t(v)])
        if (seen[p])
          next = whp_isect(next, dom[size_t(p)]);
      next.push_back(v);
      std::sort(next.begin(), next.end());
      if (next != dom[size_t(v)]) {
        dom[size_t(v)] = next;
        go = true;
      }
    }
  }
  return dom;
}
// THE LIVE PIPELINE : sets -> idoms -> the interval kernel -> the loop kernel .
struct whp_analysis_t {
  std::vector<uintlen_t> ib{}, ie{}, idoms{}, in_loop{};
  whp_rows_t loop_rows{};
  uintlen_t loops{}, fry{}, arcs{};
  bool drain_free{true};
  char outcome() const noexcept {
    return (fry == 5 && loops >= 2 && drain_free) ? 'W' : 'p';
  }
};
inline whp_analysis_t whp_analyze(const whp_rows_t &succ) noexcept {
  const uintlen_t n = uintlen_t(succ.size());
  whp_analysis_t an;
  an.in_loop.assign(n, 0);
  an.ib.assign(n, 0);
  an.ie.assign(n, 0);
  an.idoms.assign(n, uintlen_t(-1));
  whp_rows_t preds(n);
  for (uintlen_t u{}; u < n; ++u)
    for (uintlen_t v : succ[size_t(u)]) {
      preds[size_t(v)].push_back(u);
      ++an.arcs;
    }
  const auto dom = whp_dom_sets(succ);
  for (uintlen_t v = 1; v < n; ++v) {
    if (dom[size_t(v)].empty())
      continue;
    uintlen_t pick = uintlen_t(-1), best{};
    for (uintlen_t u : dom[size_t(v)])
      if (u != v && dom[size_t(u)].size() > best)
        best = uintlen_t(dom[size_t(u)].size()), pick = u;
    an.idoms[v] = pick;
  }
  an.idoms[0] = 0;
  whp_rows_t children(n);
  for (uintlen_t v = 1; v < n; ++v)
    if (an.idoms[v] != uintlen_t(-1))
      children[size_t(an.idoms[v])].push_back(v);
  calculate_dominance_intervals_given_dominators_and_forest<version_t{}>(
      an.ib, an.ie, make_basic_forest<version_t{}>(children), an.idoms,
      std::views::iota(uintlen_t(), n));
  const auto loops =
      calculate_natural_loops_with_header_given_dominance_intervals<
          version_t{}>(an.ib, an.ie, make_basic_forest<version_t{}>(preds),
                       false);
  const uintlen_t lc = uintlen_t(loops.nodes_index.size());
  an.loops = lc;
  for (uintlen_t i{}; i < lc; ++i) {
    const uintlen_t to = i + 1 < lc ? uintlen_t(loops.nodes_index[i + 1])
                                    : uintlen_t(loops.edges.size());
    std::vector<uintlen_t> row;
    for (uintlen_t k = loops.nodes_index[i]; k < to; ++k)
      row.push_back(loops.edges[k]), an.in_loop[size_t(loops.edges[k])] = 1;
    an.loop_rows.push_back(std::move(row));
  }
  for (uintlen_t f = 1; f < 6; ++f)
    if (n > f && an.in_loop[f])
      ++an.fry;
  if (n > 6)
    an.drain_free = !an.in_loop[6];
  return an;
}
struct whp_state_t {
  whp_rows_t succ{whp_initial_succ()};
  uintlen_t cursor{}, target{1}, steps{};
  bool quit{};
  std::string msg{"tie the runs -- five fry in eddies , the drain free"};
  whp_analysis_t an{whp_analyze(whp_initial_succ())};
};
inline void whp_apply_key(whp_state_t &st, char key) noexcept {
  auto &row = st.succ[size_t(st.cursor)];
  bool have{};
  for (uintlen_t v : row)
    have = have || v == st.target;
  switch (key) {
  case 'j':
  case 'k':
    st.cursor = (st.cursor + whp_nodes + (key == 'j' ? 1 : -1)) % whp_nodes;
    st.msg = "the bank cursor slides";
    break;
  case 'u':
  case 'd':
    st.target = (st.target + whp_nodes + (key == 'u' ? 1 : -1)) % whp_nodes;
    st.msg = "the mark slides";
    break;
  case 'a':
    if (st.target == st.cursor)
      st.msg = "a run cannot fold into its own bank";
    else if (have)
      st.msg = "that run is already tied";
    else {
      row.push_back(st.target);
      st.msg = "a new run is tied";
    }
    break;
  case 'x': {
    bool cut{};
    for (uintlen_t i{}; i < row.size(); ++i)
      if (row[i] == st.target) {
        row.erase(row.begin() + intlen_t(i));
        cut = true;
        break;
      }
    st.msg = cut ? "the run is cut" : "no such run to cut";
    break;
  }
  case 'r':
    st = whp_state_t{};
    break;
  case 'q':
    st.quit = true;
    break;
  default:
    st.msg = std::string("the key '") + key + "' is not on the river";
    break;
  }
  ++st.steps;
  st.an = whp_analyze(st.succ);
}
inline void whp_pad(std::string &out, std::string t) noexcept {
  for (char &c : t)
    if (c < 32 || c > 126)
      c = '.';
  if (t.size() > 80)
    t.resize(80);
  t.append(80 - t.size(), ' ');
  out += t;
  out += '\n';
}
inline std::string whp_n(uintlen_t v) noexcept {
  return std::to_string(unsigned(v));
}
inline std::string whp_row_text(const std::vector<uintlen_t> &row) noexcept {
  std::string out;
  for (uintlen_t v : row) {
    if (!out.empty())
      out += ' ';
    out += char('0' + v);
  }
  return out;
}
inline std::string whp_digest_of(uintlen_t c, uintlen_t t,
                                 const whp_analysis_t &an,
                                 uintlen_t s) noexcept {
  return "[D] c" + whp_n(c) + " t" + whp_n(t) + " a" + whp_n(an.arcs) + " L" +
         whp_n(an.loops) + " f" + whp_n(an.fry) + " d" +
         whp_n(an.drain_free ? 0 : 1) + " s" + whp_n(s) + " o" +
         std::string(1, an.outcome());
}
inline void whp_render(const whp_state_t &st, std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const char pulse[4] = {'~', '-', '~', '='};
  std::string title = "WHIRLPOOL -- the eddy nursery ";
  title += pulse[st.steps % 4];
  whp_pad(out, std::string(80, ' ').replace((80 - title.size()) / 2,
                                            title.size(), title));
  whp_pad(out, " keys: j/k=bank u/d=mark a=tie run x=cut run r=reset q=quit");
  for (uintlen_t i{}; i < whp_nodes; ++i) {
    std::string l = " node ";
    l += i == st.cursor ? '>' : ' ';
    l += char('0' + i);
    l += " runs [";
    if (st.succ[size_t(i)].empty())
      l += '.';
    for (uintlen_t k{}; k < st.succ[size_t(i)].size(); ++k)
      l += (k ? " " : "") + std::string(1, char('0' + st.succ[size_t(i)][k]));
    l += "]";
    if (st.an.in_loop[i])
      l += " ~eddy~";
    if (i >= 1 && i <= 5)
      l += " fry";
    if (i == 6)
      l += " drain";
    if (i == st.target)
      l += " <=mark";
    whp_pad(out, l);
  }
  whp_pad(out, "");
  std::string e = " eddies " + whp_n(st.an.loops) + " :";
  for (uintlen_t i{}; i < st.an.loop_rows.size(); ++i)
    e += " h" + whp_n(st.an.loop_rows[i][0]) + " [" +
         whp_row_text(st.an.loop_rows[i]) + "]";
  whp_pad(out, e);
  whp_pad(out, " fry in eddies " + whp_n(st.an.fry) + "/5 , the drain " +
                   (st.an.drain_free ? "runs free" : "is CAUGHT") + " , runs " +
                   whp_n(st.an.arcs));
  whp_pad(
      out,
      " the law: a run u->h with h dominating u seeds an eddy that swallows");
  whp_pad(out, " every run feeding it back -- two eddies , five fry , the "
               "drain 6 free .");
  whp_pad(
      out,
      st.an.outcome() == 'W'
          ? " THE NURSERY THRIVES -- five fry in eddies , the drain runs free"
          : " note: " + st.msg);
  whp_pad(out, whp_digest_of(st.cursor, st.target, st.an, st.steps));
  while (out.size() < whp_frame_bytes)
    whp_pad(out, "");
  out.resize(whp_frame_bytes);
}
} // namespace whirlpool_detail

inline tui_app_t make_whirlpool_app() noexcept {
  whirlpool_detail::whp_state_t st{};
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char k : io)
      whirlpool_detail::whp_apply_key(st, k);
    whirlpool_detail::whp_render(st, io);
    if (st.quit) {
      const std::string b = "WHIRLPOOL closed -- the river runs on";
      io.replace(
          uintlen_t(7), 80,
          std::string(80, ' ').replace((80 - b.size()) / 2, b.size(), b));
      return false;
    }
    return true;
  };
  return app;
}

namespace whirlpool_detail {
inline int whp_fact(bool ok, const char *d, int &total, int &failed) {
  ++total;
  std::printf("whirlpool: %s ... %s\n", d, ok ? "PASS" : "FAIL");
  if (!ok)
    ++failed;
  return ok ? 0 : 1;
}
inline bool whp_audit(const std::string &fr, uintlen_t expect,
                      const char *&why) noexcept {
  why = "";
  if (fr.size() % whp_frame_bytes || fr.size() / whp_frame_bytes != expect) {
    why = "frame count mismatch";
    return false;
  }
  for (uintlen_t f{}; f < fr.size() / whp_frame_bytes; ++f) {
    const std::string o = fr.substr(f * whp_frame_bytes, whp_frame_bytes);
    if (o.compare(0, 7, "\x1b[2J\x1b[H")) {
      why = "a frame misses the clear-screen lead";
      return false;
    }
    for (uintlen_t i = 7; i < o.size(); ++i) {
      const uintlen_t b = uintlen_t(static_cast<unsigned char>(o[i]));
      if (b == 0x1bu || (b < 0x20u && b != '\n')) {
        why = "a stray byte";
        return false;
      }
    }
    for (uintlen_t r{}; r < 24; ++r)
      if (o[7 + r * 81 + 80] != '\n') {
        why = "a line is not 80 columns";
        return false;
      }
  }
  return true;
}
inline std::string whp_last_digest(const std::string &fr) noexcept {
  if (fr.size() < whp_frame_bytes)
    return "";
  const std::string last = fr.substr(fr.size() - whp_frame_bytes);
  const uintlen_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  std::string out = last.substr(hit, last.find('\n', hit) - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}
inline void whp_sf(const char *script, uintlen_t settle,
                   const std::string &want, const char *d, int &t,
                   int &f) noexcept {
  tui_app_t app = make_whirlpool_app();
  std::string fr;
  tui_host_t::run_scripted(app, script, settle, fr);
  whp_fact(whp_last_digest(fr) == want, d, t, f);
}
inline int run_whirlpool_facts() noexcept {
  int total = 0, failed = 0;
  whp_sf("", 1, "[D] c0 t1 a6 L0 f0 d0 s0 op",
         "the opening river : six runs , no eddies , no fry caught", total,
         failed);
  whp_sf("jjjjja", 0, "[D] c5 t1 a7 L1 f5 d0 s6 op",
         "one big tie 5->1 : one eddy swallows fry 1..5 ( not a nursery )",
         total, failed);
  whp_sf("jjjajjuuua", 0, "[D] c5 t4 a8 L2 f5 d0 s10 oW",
         "THE WIN : ties 3->1 and 5->4 make two eddies , all five fry caught",
         total, failed);
  whp_sf("jjjjjax", 0, "[D] c5 t1 a6 L0 f0 d0 s7 op",
         "the round trip : tie 5->1 then cut it -- the river straightens",
         total, failed);
  {
    whp_rows_t s(whp_nodes);
    s[0] = {1};
    s[1] = {2};
    s[2] = {3};
    s[3] = {1, 2};
    const whp_analysis_t an = whp_analyze(s);
    whp_fact(an.loops == 2 && whp_row_text(an.loop_rows[0]) == "1 3 2" &&
                 whp_row_text(an.loop_rows[1]) == "2 3",
             "the row layout : [ header | back-run sources | members ]", total,
             failed);
    s[3] = {2, 1};
    const whp_analysis_t nested = whp_analyze(s);
    std::vector<uintlen_t> ki(whp_nodes, 0), ko(2, 0), kn(2, 0);
    calculate_nesting_of_natural_loop_headers<version_t{}>(
        make_basic_forest<version_t{}>(nested.loop_rows), ki, ko, kn);
    whp_fact(nested.loops == 2 && ki[1] == 0 && ki[2] == 1 && ki[3] == 1 &&
                 ko[1] == 0 && kn[1] == 1 && kn[0] == 0,
             "the nested eddies : {2,3} inside {1,2,3} , nest depth 1", total,
             failed);
  }
  {
    tui_app_t app = make_whirlpool_app();
    std::string f, cap, none;
    const uintlen_t steps = tui_host_t::run_scripted(app, "hq", 0, f);
    whp_fact(steps == 1 && f.size() == whp_frame_bytes &&
                 f.find("WHIRLPOOL closed") == std::string::npos,
             "'hq' : the scripted face appends only the 'h' frame", total,
             failed);
    tui_host_t host;
    tui_app_t a2 = make_whirlpool_app();
    host.run_piped(a2, "hq", 30, cap);
    whp_fact(cap.find("WHIRLPOOL closed") != std::string::npos,
             "the piped face carries the goodbye frame", total, failed);
    tui_app_t a3 = make_whirlpool_app();
    whp_fact(tui_host_t::run_scripted(a3, "q", 0, none) == 0 && none.empty(),
             "the fresh-app lone 'q' : 0 steps , EMPTY frames", total, failed);
  }
  {
    tui_app_t app = make_whirlpool_app();
    tui_app_t a = make_whirlpool_app(), b = make_whirlpool_app();
    std::string r2, fa, fb;
    tui_host_t::run_scripted(app, "jj", 0, r2);
    tui_host_t::run_scripted(app, "r", 0, r2);
    whp_fact(whp_last_digest(r2) == "[D] c0 t1 a6 L0 f0 d0 s1 op",
             "'r' restores the straight river ( one key in )", total, failed);
    tui_host_t::run_scripted(a, "ajuakdxar", 2, fa);
    tui_host_t::run_scripted(b, "ajuakdxar", 2, fb);
    const char *why = "";
    whp_fact(fa == fb && whp_audit(fa, 11, why),
             "determinism + THE FRAME AUDIT : 9 keys + 2 settles , 11 clean "
             "frames twice",
             total, failed);
  }
  std::printf("whirlpool facts: %d facts, %d failed\n", total, failed);
  return failed ? 1 : 0;
}
inline uint64_t whp_next(uint64_t &s) noexcept {
  uint64_t z = (s = s * 6364136223846793005ULL + 1442695040888963407ULL);
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  return z ^ (z >> 31);
}
// THE INDEPENDENT MODEL : the dragon-book natural loops ( a back run u->h iff
// h sits in u 's dominator set ; the loop = h + the backward walk ) + pure
// containment .
struct whp_model_t {
  whp_rows_t loop_rows{};
  std::vector<uintlen_t> inner{}, outer{}, nest{};
  bool clean{true};
  static bool whp_has(const std::vector<uintlen_t> &r, uintlen_t x) noexcept {
    return std::find(r.begin(), r.end(), x) != r.end();
  }
  void run(const whp_rows_t &succ) noexcept {
    const uintlen_t n = uintlen_t(succ.size());
    const auto dom = whp_dom_sets(succ);
    whp_rows_t preds(n);
    for (uintlen_t u{}; u < n; ++u)
      for (uintlen_t v : succ[size_t(u)])
        preds[size_t(v)].push_back(u);
    for (uintlen_t h{}; h < n; ++h) {
      // the kernel opens a row on ANY dominated source , and the self-loop
      // u == h ALWAYS dominates itself ( reachable header OR NOT ) -- so a
      // self-looped header with no other source still yields the singleton
      // row { h } . unreachable preds of h can never be sources ( they
      // dominate nothing ) , so the dom [ u ] gate covers them .
      const bool self_src = whp_has(preds[size_t(h)], h);
      if (dom[size_t(h)].empty() && !self_src)
        continue;
      std::vector<uintlen_t> set{h}, stack;
      for (uintlen_t u : preds[size_t(h)])
        if (!dom[size_t(u)].empty() && whp_has(dom[size_t(u)], h) &&
            !whp_has(set, u)) {
          set.push_back(u);
          stack.push_back(u);
        }
      if (stack.empty() && !self_src)
        continue;
      while (!stack.empty()) {
        const uintlen_t x = stack.back();
        stack.pop_back();
        for (uintlen_t p : preds[size_t(x)])
          if (!whp_has(set, p) && !dom[size_t(p)].empty() &&
              whp_has(dom[size_t(p)], h)) {
            set.push_back(p);
            stack.push_back(p);
          } // undominated preds stay out ( the kernel 's filter )
      }
      std::sort(set.begin(), set.end());
      loop_rows.push_back(std::move(set));
    }
    const uintlen_t lc = uintlen_t(loop_rows.size());
    inner.assign(n, uintlen_t(-1));
    outer.assign(lc, 0);
    nest.assign(lc, 0);
    for (uintlen_t i{}; i < lc; ++i)
      outer[i] = i;
    std::vector<uintlen_t> osz(lc,
                               0); // the sweep lands outer on the largest-SIZE
                                   // container , not the largest index
    for (uintlen_t i{}; i < lc && clean; ++i)
      for (uintlen_t j{}; j < lc; ++j) {
        if (i == j)
          continue;
        const auto &a = loop_rows[size_t(i)], &b = loop_rows[size_t(j)];
        const bool a_in_b =
                       std::includes(b.begin(), b.end(), a.begin(), a.end()),
                   b_in_a =
                       std::includes(a.begin(), a.end(), b.begin(), b.end());
        if (a_in_b && b.size() > a.size()) {
          ++nest[i];
          if (b.size() > osz[size_t(i)]) {
            osz[size_t(i)] = b.size();
            outer[i] = j;
          }
        }
        for (uintlen_t x : a)
          if (!a_in_b && !b_in_a && whp_has(b, x))
            clean = false;
      }
    for (uintlen_t b{}; b < n; ++b) {
      uintlen_t best = uintlen_t(-1), bs = uintlen_t(-1);
      for (uintlen_t i{}; i < lc; ++i) {
        const auto &row = loop_rows[size_t(i)];
        if (!whp_has(row, b))
          continue;
        if (row.size() < bs ||
            (row.size() == bs && best != uintlen_t(-1) && i > best))
          bs = uintlen_t(row.size()), best = i;
      }
      inner[b] = best;
    }
  }
};
// >= 500 checks : random rivers -- the loop kernel vs the dragon-book model ,
// the nesting kernel vs containment when clean , innermost always .
inline int run_whirlpool_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  uint64_t s = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks = 0, fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 1000;
  for (uintlen_t r{}; r < rounds; ++r) {
    const uintlen_t n = 4 + uintlen_t(whp_next(s) % 4);
    whp_rows_t succ(n);
    for (uintlen_t u{}; u < n; ++u)
      for (uintlen_t v{}; v < n; ++v)
        if (whp_next(s) % 100 < (u == v ? 8u : 24u) &&
            std::find(succ[size_t(u)].begin(), succ[size_t(u)].end(), v) ==
                succ[size_t(u)].end())
          succ[size_t(u)].push_back(v);
    const whp_analysis_t an = whp_analyze(succ);
    whp_model_t model;
    model.run(succ);
    ++checks;
    if (an.loops != uintlen_t(model.loop_rows.size())) {
      ++fails;
      continue;
    }
    bool same = true;
    for (uintlen_t i{}; i < an.loops; ++i) {
      std::vector<uintlen_t> a = an.loop_rows[i];
      std::sort(a.begin(), a.end());
      ++checks;
      if (a != model.loop_rows[i]) {
        same = false;
        ++fails;
        break;
      }
    }
    if (!same || !an.loops)
      continue;
    std::vector<uintlen_t> ki(n, 0), ko(an.loops, 0), kn(an.loops, 0);
    calculate_nesting_of_natural_loop_headers<version_t{}>(
        make_basic_forest<version_t{}>(an.loop_rows), ki, ko, kn);
    ++checks;
    for (uintlen_t b{}; b < n; ++b)
      if (ki[b] != model.inner[b]) {
        ++fails;
        same = false;
        break;
      }
    if (same && model.clean)
      for (uintlen_t i{}; i < an.loops; ++i) {
        ++checks;
        if (ko[i] != model.outer[i] || kn[i] != model.nest[i]) {
          ++fails;
          break;
        }
      }
  }
  std::printf("whirlpool self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(fails);
}
} // namespace whirlpool_detail

inline int run_whirlpool() noexcept {
  return whirlpool_detail::run_whirlpool_facts() |
         whirlpool_detail::run_whirlpool_selffuzz(400, 0x776869726c3132ULL);
}
} // namespace mjz::graph_ns::test_ns

namespace mjz::graph_ns::test_ns {
inline int
run_test_graph_users_tui_buddy_comp_group_d_usage_whirlpool(int argc,
                                                            char **argv) {
  (void)argc;
  (void)argv;
  return whirlpool_detail::run_whirlpool_facts();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_buddy_comp_group_d_usage_whirlpool_FILE_
