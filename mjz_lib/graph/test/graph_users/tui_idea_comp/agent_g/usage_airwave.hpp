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
// usage_airwave.hpp -- AGENT G / project 2 : AIRWAVE , the ridge channel
// bench . twelve broadcast towers on two ridges , the crown interference
// ( a_i feuds with every b_j but its own pair ) . every step the REAL
// lib greedy coloring ( color_graph_greedy_by_order , color.hpp ) re-runs
// over the live ORDER -- the player 's picks ride first , the rest follow
// in index order . the clerk 's order chokes 12 towers onto 6 channels ;
// the right order clears the ridge at 2 ( the crown is bipartite ) .
// keys : hjkl/wasd move , t takes/returns an order slot , g pane , r
// reset , q quit . the goal : every tower on air at 2 channels .
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_g_airwave_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_g_airwave_FILE_
#include "../../../../color.hpp"
#include "../../../tui_host.hpp"
#include <cstdio>
#include <string>
#include <vector>
namespace mjz::graph_ns::test_ns {
namespace airwave_detail {
using namespace mjz;
using namespace mjz::graph_ns;
using aw_forest_t = traversal_result_t<version_t{}>;
inline constexpr uintlen_t aw_nodes = 12;
inline constexpr uintlen_t aw_frame_bytes = uintlen_t(7 + 24 * 81);
// the crown interference : tower 2i ( north ) feuds with 2j+1 ( south )
// for i != j -- every tower bleeds into exactly five across the pass .
inline std::vector<std::vector<uintlen_t>> aw_rows() noexcept {
  std::vector<std::vector<uintlen_t>> rows(aw_nodes);
  for (uintlen_t i{}; i < 6; ++i)
    for (uintlen_t j{}; j < 6; ++j)
      if (i != j) {
        rows[size_t(2 * i)].push_back(2 * j + 1);
        rows[size_t(2 * j + 1)].push_back(2 * i);
      }
  return rows;
}
// the live order : the player 's picks first , the rest in index order .
inline std::vector<uintlen_t>
aw_order(const std::vector<uintlen_t> &picks) noexcept {
  std::vector<uintlen_t> order = picks;
  bool in[aw_nodes]{};
  for (uintlen_t p : picks)
    in[p] = true;
  for (uintlen_t v{}; v < aw_nodes; ++v)
    if (!in[v])
      order.push_back(v);
  return order;
}
// THE LIVE KERNEL : the fresh greedy coloring over the live order .
inline std::pair<std::vector<uintlen_t>, uintlen_t>
aw_price(const std::vector<uintlen_t> &picks) noexcept {
  const aw_forest_t forest = make_basic_forest<version_t{}>(aw_rows());
  auto r = color_graph_greedy_by_order<version_t{}>(forest, aw_order(picks));
  return {std::move(r.first), uintlen_t(r.second)};
}
inline uintlen_t aw_checksum(const std::vector<uintlen_t> &cols) noexcept {
  uintlen_t s{};
  for (uintlen_t i{}; i < cols.size(); ++i)
    s += (cols[i] + 1) * (i + 1);
  return s % 10000;
}
inline std::string aw_digest_of(uintlen_t cnt, uintlen_t picks, uintlen_t cur,
                                uintlen_t sum, uintlen_t tick) noexcept {
  return "[D] c" + std::to_string(unsigned(cnt)) + " p" +
         std::to_string(unsigned(picks)) + " k" +
         std::to_string(unsigned(cur)) + " s" + std::to_string(unsigned(sum)) +
         " t" + std::to_string(unsigned(tick));
}
struct aw_state_t {
  uintlen_t row{}, col{}, tick{};
  std::vector<uintlen_t> picks{};
  bool pane{false}, quit{false};
  std::string msg{"the clerk 's order chokes the ridge -- reorder it"};
  uintlen_t node() const noexcept { return col * 2 + row; }
};
inline void aw_apply_key(aw_state_t &st, char key) noexcept {
  switch (key) {
  case 'h':
  case 'a':
    if (st.col) {
      --st.col;
      st.msg = "the cursor rides west";
    } else
      st.msg = "the west spur -- no tower further";
    break;
  case 'l':
  case 'd':
    if (st.col < 5) {
      ++st.col;
      st.msg = "the cursor rides east";
    } else
      st.msg = "the east spur -- no tower further";
    break;
  case 'k':
  case 'w':
    if (st.row) {
      st.row = 0;
      st.msg = "the north ridge";
    } else
      st.msg = "already on the north ridge";
    break;
  case 'j':
  case 's':
    if (!st.row) {
      st.row = 1;
      st.msg = "the south ridge";
    } else
      st.msg = "already on the south ridge";
    break;
  case 't': {
    const uintlen_t v = st.node();
    for (size_t i = 0; i < st.picks.size(); ++i)
      if (st.picks[i] == v) {
        st.picks.erase(st.picks.begin() + long(i));
        st.msg = "the tower returns its slot";
        return;
      }
    st.picks.push_back(v);
    st.msg = "the tower takes the next slot";
    break;
  }
  case 'g':
    st.pane = !st.pane;
    st.msg =
        st.pane ? "the pane is up ( the fresh order )" : "the pane is down";
    break;
  case 'r':
    st = aw_state_t{};
    break;
  case 'q':
    st.quit = true;
    break;
  default:
    st.msg = std::string("the key '") + key + "' is not on the bench";
    break;
  }
}
inline void aw_pad(std::string &out, const std::string &text) noexcept {
  std::string line = text;
  for (char &c : line)
    if (c < 32 || c > 126)
      c = '.';
  line.resize(80, ' ');
  out += line;
  out += '\n';
}
inline void aw_render(const aw_state_t &st, std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const std::string title = "AIRWAVE -- the ridge channel bench";
  aw_pad(out, std::string(80, ' ').replace((80 - title.size()) / 2,
                                           title.size(), title));
  aw_pad(
      out,
      " keys: hjkl/wasd move t=take/return order slot g=pane r=reset q=quit");
  const auto price = aw_price(st.picks);
  const auto &cols = price.first;
  const uintlen_t cnt = price.second;
  for (uintlen_t row{}; row < 2; ++row) {
    std::string line = row ? " S " : " N ";
    for (uintlen_t c{}; c < 6; ++c) {
      const uintlen_t node = c * 2 + row;
      std::string cell =
          std::string(1, char(node < 10 ? '0' + node : 'a' + node - 10)) + ":" +
          char('A' + cols[size_t(node)]) + (st.node() == node ? "*" : " ");
      line += st.node() == node ? "[" + cell + "]" : " " + cell + " ";
    }
    aw_pad(out, line);
  }
  aw_pad(out, " towers N/S , letter = channel A.. , * = the cursor 's tower");
  aw_pad(out, " channels " + std::to_string(unsigned(cnt)) + " | picks " +
                  std::to_string(unsigned(st.picks.size())) + "/12 | cursor " +
                  std::to_string(unsigned(st.node())) + " | tick " +
                  std::to_string(unsigned(st.tick)));
  aw_pad(out, " note: " + st.msg);
  if (st.pane) {
    std::string ord = " pane: order :";
    for (uintlen_t v : aw_order(st.picks))
      ord += " " + std::to_string(unsigned(v));
    aw_pad(out, ord);
    aw_pad(out,
           " the kernel: color_graph_greedy_by_order ( exactly this order )");
  } else {
    aw_pad(out, " the law: greedy colors the towers in YOUR order -- each");
    aw_pad(out, " tower takes the lowest channel its colored feuders left");
  }
  if (cnt == 2)
    aw_pad(out, " THE RIDGE IS CLEAR -- two channels carry all twelve");
  aw_pad(out, aw_digest_of(cnt, uintlen_t(st.picks.size()), st.node(),
                           aw_checksum(cols), st.tick));
  while (out.size() < aw_frame_bytes)
    aw_pad(out, "");
  out.resize(aw_frame_bytes);
}
inline bool aw_audit_frames(const std::string &frames, uintlen_t expect_count,
                            const char *&why) noexcept {
  why = "";
  if (frames.size() % aw_frame_bytes != 0 ||
      frames.size() / aw_frame_bytes != expect_count) {
    why = "bad frame count";
    return false;
  }
  for (uintlen_t frame = 0; frame < expect_count; ++frame) {
    const std::string one =
        frames.substr(uintlen_t(frame) * aw_frame_bytes, aw_frame_bytes);
    if (one.compare(0, 7, "\x1b[2J\x1b[H") != 0) {
      why = "no clear-screen lead";
      return false;
    }
    for (uintlen_t row = 0; row < 24; ++row)
      if (one[uintlen_t(7) + row * 81 + 80] != '\n') {
        why = "not 80 columns";
        return false;
      }
    for (uintlen_t pass = 7; pass < one.size(); ++pass) {
      const uintlen_t byte = uintlen_t(static_cast<unsigned char>(one[pass]));
      if (byte == 0x1bu || (byte < 0x20u && byte != uintlen_t('\n'))) {
        why = "a stray escape or control byte inside a frame";
        return false;
      }
    }
  }
  return true;
}
inline std::string aw_last_digest(const std::string &frames) noexcept {
  if (frames.size() < aw_frame_bytes)
    return "";
  const std::string last =
      frames.substr(frames.size() - aw_frame_bytes, aw_frame_bytes);
  const uintlen_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  std::string out = last.substr(hit, last.find('\n', hit) - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}
inline uint64_t aw_next(uint64_t &state) noexcept {
  state = state * 6364136223846793005ULL + 1442695040888963407ULL;
  uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  return z ^ (z >> 31);
}
// THE INDEPENDENT MODEL : the author 's own crown greedy + key handling ,
// no lib types , no lib calls .
struct aw_model_t {
  uintlen_t row{}, col{}, tick{};
  std::vector<uintlen_t> picks{};
  static void mc(const std::vector<uintlen_t> &ps, uintlen_t col[12],
                 uintlen_t &cnt) noexcept {
    uintlen_t order[12], n{};
    bool in[12]{};
    for (uintlen_t p : ps) {
      order[n++] = p;
      in[p] = true;
    }
    for (uintlen_t v{}; v < 12; ++v)
      if (!in[v])
        order[n++] = v;
    bool colored[12]{};
    cnt = 0;
    for (uintlen_t idx{}; idx < 12; ++idx) {
      const uintlen_t u = order[idx];
      bool used[13]{};
      for (uintlen_t j{}; j < 6; ++j) {
        const uintlen_t nb = u % 2 ? 2 * j : 2 * j + 1;
        if (u % 2 ? nb == u - 1 : nb == u + 1)
          continue;
        if (colored[nb])
          used[col[nb]] = true;
      }
      uintlen_t c{};
      while (used[c])
        ++c;
      col[u] = c;
      colored[u] = true;
      if (c + 1 > cnt)
        cnt = c + 1;
    }
  }
  void step(char k) noexcept {
    if (k == 'h' || k == 'a') {
      if (col)
        --col;
    } else if (k == 'l' || k == 'd') {
      if (col < 5)
        ++col;
    } else if (k == 'k' || k == 'w')
      row = 0;
    else if (k == 'j' || k == 's')
      row = 1;
    else if (k == 't') {
      const uintlen_t v = col * 2 + row;
      bool had{};
      for (size_t i = 0; i < picks.size() && !had; ++i)
        if (picks[i] == v) {
          picks.erase(picks.begin() + long(i));
          had = true;
        }
      if (!had)
        picks.push_back(v);
    } else if (k == 'r')
      *this = aw_model_t{};
    ++tick;
  }
  std::string digest() const noexcept {
    uintlen_t cl[12], cnt{}, s{};
    mc(picks, cl, cnt);
    for (uintlen_t i{}; i < 12; ++i)
      s += (cl[i] + 1) * (i + 1);
    return aw_digest_of(cnt, uintlen_t(picks.size()), col * 2 + row, s % 10000,
                        tick);
  }
};
} // namespace airwave_detail
// the app face : the closure 's captures ARE the bench state .
inline tui_app_t make_airwave_app() noexcept {
  airwave_detail::aw_state_t st{};
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      airwave_detail::aw_apply_key(st, key);
    ++st.tick;
    airwave_detail::aw_render(st, io);
    if (st.quit) {
      const std::string bye = "AIRWAVE closed -- the ridge goes quiet";
      io.replace(
          uintlen_t(7), 80,
          std::string(80, ' ').replace((80 - bye.size()) / 2, bye.size(), bye));
      return false;
    }
    return true;
  };
  return app;
}
namespace airwave_detail {
inline int aw_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  if (!ok)
    ++failed;
  std::printf("airwave: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  return ok ? 0 : 1;
}
inline int run_airwave_facts() noexcept {
  int total = 0, failed = 0;
  const auto pin = [&](const char *script, uintlen_t settle, const char *want,
                       const char *banner, const char *desc) noexcept {
    tui_app_t app = make_airwave_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, settle, frames);
    const std::string last =
        frames.substr(frames.size() - aw_frame_bytes, aw_frame_bytes);
    aw_fact(aw_last_digest(frames) == want &&
                (!banner || last.find(banner) != std::string::npos),
            desc, total, failed);
  };
  auto price = [](const std::vector<uintlen_t> &order) {
    const aw_forest_t forest = make_basic_forest<version_t{}>(aw_rows());
    auto r = color_graph_greedy_by_order<version_t{}>(forest, order);
    return std::pair<std::vector<uintlen_t>, uintlen_t>(std::move(r.first),
                                                        uintlen_t(r.second));
  };
  {
    const aw_forest_t forest = make_basic_forest<version_t{}>(aw_rows());
    const auto nat =
        price(std::vector<uintlen_t>{0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11});
    const auto nor =
        price(std::vector<uintlen_t>{0, 2, 4, 6, 8, 10, 1, 3, 5, 7, 9, 11});
    bool ok = forest.is_undirected_graph() && forest.node_count() == 12 &&
              forest.edge_count() == 60 && nat.second == 6 && nor.second == 2;
    for (uintlen_t i{}; i < 12; ++i)
      ok = ok && nat.first[i] == i / 2 && nor.first[i] == i % 2;
    aw_fact(ok,
            "the pinned colorings: the clerk 's order 6 channels ( colors "
            "i/2 ) , the north-first order 2 ( alternating ) over the "
            "5-regular crown ( 60 arcs )",
            total, failed);
  }
  {
    const auto p2 = aw_price({2});
    const auto p1 = aw_price({1});
    const auto p3 = aw_price({3});
    bool ok = p2.second == 2 && p1.second == 6 && p3.second == 2;
    for (uintlen_t i{}; i < 12; ++i)
      ok = ok && p2.first[i] == i % 2 && p1.first[i] == i / 2 &&
           p3.first[i] == (i + 1) % 2;
    aw_fact(ok,
            "the first pick decides: a1 ( node 2 ) clears the ridge at 2 "
            "( alternating ) , b0 ( node 1 ) still chokes at 6 , b1 ( 3 ) "
            "clears at 2 inverted",
            total, failed);
  }
  pin("", 5, "[D] c6 p0 k0 s343 t5", nullptr,
      "5 idle steps: the clerk 's order holds the ridge at 6 channels");
  pin("t", 0, "[D] c6 p1 k0 s343 t1", nullptr,
      "picking tower 0 first leaves the order unchanged ( 6 )");
  pin("lt", 0, "[D] c2 p1 k2 s120 t2", "THE RIDGE IS CLEAR",
      "lt: one pick -- tower a1 first -- clears the ridge at 2");
  pin("jt", 0, "[D] c6 p1 k1 s343 t2", nullptr,
      "jt: picking b0 first still chokes the ridge at 6");
  pin("ltt", 0, "[D] c6 p0 k2 s343 t3", nullptr,
      "ltt: the second t returns the slot , back to 6");
  pin("ltlt", 0, "[D] c2 p2 k4 s120 t4", nullptr,
      "ltlt: picks a1 then a2 -- the north ridge first , 2 channels");
  pin("ltjt", 0, "[D] c6 p2 k3 s339 t4", nullptr,
      "ltjt: picks a1 then b1 -- a feuding diagonal still needs 6");
  pin("ltjr", 0, "[D] c6 p0 k0 s343 t1", nullptr,
      "'r' restores the whole bench ( the reset lands the tick back at 1 )");
  pin("g", 0, "[D] c6 p0 k0 s343 t1", "pane: order : 0 1 2",
      "a single g lifts the pane ( the live order + the kernel 's name )");
  {
    tui_app_t a = make_airwave_app(), b = make_airwave_app(),
              c = make_airwave_app();
    std::string fa, fb, fc;
    tui_host_t::run_scripted(a, "ltjtkg", 4, fa);
    tui_host_t::run_scripted(b, "ltjtkg", 4, fb);
    tui_host_t::run_scripted(c, "jjjj", 2, fc);
    const char *why = "";
    aw_fact(fa == fb && aw_audit_frames(fa, 10, why) && fa != fc,
            "THE FRAME AUDIT: the 10-frame stream ( 6 keys + 4 settles ) audits"
            " clean , byte-identical twice , different scripts differ",
            total, failed);
  }
  {
    tui_app_t app = make_airwave_app();
    std::string frames, capture;
    const uintlen_t steps = tui_host_t::run_scripted(app, "lq", 0, frames);
    const uintlen_t again = tui_host_t::run_scripted(app, "", 3, frames);
    aw_fact(steps == 1 && again == 0,
            "'q' quits on the second step , a previously-quit app returns 0 "
            "steps",
            total, failed);
    tui_host_t host;
    tui_app_t app2 = make_airwave_app();
    host.run_piped(app2, "lq", 30, capture);
    aw_fact(capture.size() >= aw_frame_bytes &&
                capture.find("AIRWAVE closed") != std::string::npos,
            "the piped face ends in the whole AIRWAVE goodbye", total, failed);
  }
  std::printf("airwave facts: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}
// >= 500 seeded checks : random key scripts ( the kernel re-runs each
// step ) vs the independent model + the frame audit .
inline int run_airwave_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  uint64_t state = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks = 0, fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 300;
  const std::string bag = "hjklawstg.r";
  for (uintlen_t round{}; round < rounds; ++round) {
    aw_model_t model;
    std::string script;
    const uintlen_t len = uintlen_t(6 + aw_next(state) % 25);
    for (uintlen_t idx = 0; idx < len; ++idx)
      script += bag[uintlen_t(aw_next(state) % bag.size())];
    tui_app_t app = make_airwave_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 3, frames);
    for (char k : script)
      model.step(k);
    for (uintlen_t i{}; i < 3; ++i)
      model.step(0);
    const char *why = "";
    checks += 2;
    if (aw_last_digest(frames) != model.digest())
      ++fails;
    if (!aw_audit_frames(frames, uintlen_t(script.size() + 3), why))
      ++fails;
  }
  std::printf("airwave self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(fails);
}
} // namespace airwave_detail
inline int run_airwave() noexcept {
  return airwave_detail::run_airwave_facts() |
         airwave_detail::run_airwave_selffuzz(350, 0x61697277617665ULL);
}
} // namespace mjz::graph_ns::test_ns
// THE NORMALIZED MAIN : run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) .
namespace mjz::graph_ns::test_ns {
inline int
run_test_graph_users_tui_idea_comp_agent_g_usage_airwave(int argc,
                                                         char **argv) {
  (void)argc;
  (void)argv;
  return airwave_detail::run_airwave_facts();
}
} // namespace mjz::graph_ns::test_ns
#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_g_airwave_FILE_
