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
// usage_roadwright.hpp -- group_b / b1 ROADWRIGHT : pave / roughen nine
// mire roads , the fresh dijkstra re-prices the hamlets every step .
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_buddy_comp_group_b_usage_roadwright_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_buddy_comp_group_b_usage_roadwright_FILE_
#include "../../../../dijkstra_shortest_path.hpp"
#include "../../../tui_host.hpp"
namespace mjz::graph_ns::test_ns {
namespace roadwright_detail {
using namespace mjz;
using namespace mjz::graph_ns;
using rw_dist_t = uintlen_t;
inline constexpr uintlen_t rw_nodes = 8, rw_roads = 9;
inline constexpr uintlen_t rw_frame_bytes = uintlen_t(7 + 24 * 81);
inline constexpr rw_dist_t rw_mire = 6, rw_target = 12; // the floor , R
inline constexpr uintlen_t rw_clock = 40; // the beats till the dawn
inline constexpr uintlen_t rw_road_a[rw_roads] = {0, 0, 1, 1, 2, 2, 3, 4, 5};
inline constexpr uintlen_t rw_road_b[rw_roads] = {1, 4, 2, 5, 3, 6, 6, 5, 6};
// the 18 arcs in make_basic_forest 's row-major order , each -> its road
inline constexpr uintlen_t rw_arc_road[18] = {0, 1, 0, 2, 3, 2, 4, 5, 4,
                                              6, 1, 7, 3, 7, 8, 5, 6, 8};
struct rw_state_t {
  uintlen_t notch[rw_roads]{}, cursor{}, stones{10}, tick{};
  bool quit{false};
  rw_dist_t weight(uintlen_t e) const noexcept {
    return rw_dist_t(rw_mire - 2 * notch[e]);
  }
};
inline rw_dist_t rw_farthest(const std::vector<rw_dist_t> &d) noexcept {
  rw_dist_t f = 0;
  for (uintlen_t h = 1; h + 1 < rw_nodes; ++h)
    f = std::max(f, d[h]);
  return f;
}
inline char rw_outcome(const rw_state_t &st,
                       const std::vector<rw_dist_t> &d) noexcept {
  for (uintlen_t h = 1; h + 1 < rw_nodes; ++h)
    if (d[h] > rw_target)
      return st.tick < rw_clock ? 'p' : 'L';
  return 'W';
}
// THE LIVE KERNEL : the fresh dijkstra from the keep over the live CSR .
inline std::pair<std::vector<uintlen_t>, std::vector<rw_dist_t>>
rw_price(const rw_state_t &st) noexcept {
  std::vector<std::vector<uintlen_t>> rows(rw_nodes);
  for (uintlen_t e{}; e < rw_roads; ++e)
    rows[size_t(rw_road_a[e])].push_back(rw_road_b[e]),
        rows[size_t(rw_road_b[e])].push_back(rw_road_a[e]);
  std::vector<rw_dist_t> w;
  for (uintlen_t a{}; a < 18; ++a)
    w.push_back(st.weight(rw_arc_road[a]));
  const auto forest = make_basic_forest<version_t{}>(rows);
  auto [parents, dists] =
      calculate_shortest_positive_path_distanced<version_t{}>(0, forest, w);
  return {std::move(parents), std::move(dists)};
}
inline void rw_apply_key(rw_state_t &st, char key) noexcept {
  const bool live = rw_outcome(st, rw_price(st).second) == 'p';
  const uintlen_t keep = st.tick;
  if (key == 'h' && st.cursor)
    --st.cursor;
  if (key == 'l' && st.cursor + 1 < rw_roads)
    ++st.cursor;
  if (live && key == 'p' && st.notch[st.cursor] < 2 && st.stones >= 2)
    ++st.notch[st.cursor], st.stones -= 2;
  if (live && key == 'o' && st.notch[st.cursor])
    --st.notch[st.cursor], ++st.stones;
  if (key == 'r')
    st = rw_state_t{}, st.tick = keep;
  if (key == 'q')
    st.quit = true;
}

inline void rw_pad(std::string &out, const std::string &text) noexcept {
  std::string line = text.substr(0, 80);
  out += line + std::string(80 - line.size(), ' ') + '\n';
}

inline void rw_render(const rw_state_t &st, std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const std::string title = "ROADWRIGHT -- the reeve 's day ride";
  rw_pad(out, std::string(80, ' ').replace((80 - title.size()) / 2,
                                           title.size(), title));
  rw_pad(out, " keys: h/l=road p=pave(-2 , 2 stones) o=roughen(+2 , 1 back)"
              " r=reset q=quit");
  const auto pd = rw_price(st);
  const auto &dists = pd.second;
  const uintlen_t bl = rw_clock > st.tick ? rw_clock - st.tick : 0;
  std::string rl[3] = {" ", " ", " "};
  for (uintlen_t e{}; e < rw_roads; ++e) {
    rl[e / 3] += e == st.cursor ? " >" : "  ";
    rl[e / 3] += " " + std::to_string(unsigned(e)) + ":" +
                 std::to_string(unsigned(rw_road_a[e])) + "-" +
                 std::to_string(unsigned(rw_road_b[e])) + "w" +
                 std::to_string(unsigned(st.weight(e)));
  }
  for (const auto &row : rl)
    rw_pad(out, row);
  std::string line = " the ride from the keep:";
  for (uintlen_t h = 1; h + 1 < rw_nodes; ++h)
    line += " " + std::to_string(unsigned(h)) + ":" +
            std::to_string(unsigned(dists[h])) +
            (dists[h] > rw_target ? "!" : " ");
  rw_pad(out, line + " crag:inf R=12");
  rw_pad(out, " stones " + std::to_string(unsigned(st.stones)) +
                  " | farthest"
                  " " +
                  std::to_string(unsigned(rw_farthest(dists))) + " | beats " +
                  std::to_string(unsigned(bl)));
  const char oc = rw_outcome(st, dists);
  rw_pad(out, oc == 'W'   ? " THE REEVE RIDES AT DAWN -- all inside R=12"
              : oc == 'L' ? " THE DAWN PASSES -- 'r' resets the ride"
                          : " pave on -- the crag keeps the inf sentinel");
  std::string n9;
  for (uintlen_t e{}; e < rw_roads; ++e)
    n9 += char('0' + st.notch[e]);
  rw_pad(out, std::string("[D] c") + char('0' + st.cursor) + " s" +
                  std::to_string(unsigned(st.stones)) + " n" + n9 + " b" +
                  std::to_string(unsigned(bl)) + " f" +
                  std::to_string(unsigned(rw_farthest(dists))) + " o" +
                  std::string(1, oc));
  while (out.size() < rw_frame_bytes)
    rw_pad(out, "");
  out.resize(rw_frame_bytes);
}
inline bool rw_audit_frames(const std::string &f, uintlen_t want) noexcept {
  if (f.size() != want * rw_frame_bytes)
    return false;
  for (uintlen_t i{}; i < f.size(); ++i) {  // frame-relative j : the escape ,
    const uintlen_t j = i % rw_frame_bytes; // the newlines , the printables
    const uintlen_t b = uintlen_t(static_cast<unsigned char>(f[i]));
    if (j < 7 ? b != uintlen_t("\x1b[2J\x1b[H"[j])
              : ((j - 7) % 81 == 80 ? b != '\n' : b < 0x20u))
      return false;
  }
  return true;
}
inline std::string rw_last_digest(const std::string &f) noexcept {
  if (f.size() < rw_frame_bytes || f.find("[D] ") == std::string::npos)
    return "";
  const std::string last = f.substr(f.size() - rw_frame_bytes);
  const uintlen_t hit = last.find("[D] ");
  std::string out = last.substr(hit, last.find('\n', hit) - hit);
  while (out.size() && out.back() == ' ')
    out.pop_back();
  return out;
}
inline uint64_t rw_next(uint64_t &state) noexcept {
  state = state * 6364136223846793005ULL + 1442695040888963407ULL;
  uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  return z ^ (z >> 31);
}
// THE INDEPENDENT MODEL : a bellman-ford over the model 's own literals .
struct rw_model_t {
  static constexpr uint64_t mra[9] = {0, 0, 1, 1, 2, 2, 3, 4, 5};
  static constexpr uint64_t mrb[9] = {1, 4, 2, 5, 3, 6, 6, 5, 6};
  uint64_t notch[9]{}, cursor{}, stones{10}, tick{};
  static uint64_t mprice(const uint64_t *nt, uint64_t h) noexcept {
    uint64_t d[8];
    std::fill(d, d + 8, ~uint64_t(0));
    d[0] = 0;
    for (uint64_t p = 0; p < 8; ++p)
      for (uint64_t e = 0; e < 9; ++e) {
        const uint64_t w = 6 - 2 * nt[e], a = mra[e], b = mrb[e];
        if (d[a] != ~uint64_t(0) && d[a] + w < d[b])
          d[b] = d[a] + w;
        if (d[b] != ~uint64_t(0) && d[b] + w < d[a])
          d[a] = d[b] + w;
      }
    return d[h];
  }
  char outcome() const noexcept {
    for (uint64_t h = 1; h < 7; ++h)
      if (mprice(notch, h) > 12)
        return tick < 40 ? 'p' : 'L';
    return 'W';
  }
  void step(char k) noexcept {
    if (outcome() != 'p' && (k == 'p' || k == 'o'))
      k = 0;
    const uint64_t keep = tick;
    if (k == 'h' && cursor)
      --cursor;
    if (k == 'l' && cursor < 8)
      ++cursor;
    if (k == 'p' && notch[cursor] < 2 && stones >= 2)
      ++notch[cursor], stones -= 2;
    if (k == 'o' && notch[cursor])
      --notch[cursor], ++stones;
    if (k == 'r')
      *this = rw_model_t{}, tick = keep;
    ++tick;
  }
  std::string digest() const noexcept {
    std::string n;
    uint64_t f = 0;
    for (uint64_t e = 0; e < 9; ++e)
      n += char('0' + notch[e]);
    for (uint64_t h = 1; h < 7; ++h)
      f = std::max(f, mprice(notch, h));
    return std::string("[D] c") + char('0' + cursor) + " s" +
           std::to_string(unsigned(stones)) + " n" + n + " b" +
           std::to_string(unsigned(tick < 40 ? 40 - tick : 0)) + " f" +
           std::to_string(unsigned(f)) + " o" + std::string(1, outcome());
  }
};

// the app face : the closure 's captures ARE the state .
inline tui_app_t make_roadwright_app() noexcept {
  rw_state_t st{};
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      rw_apply_key(st, key);
    ++st.tick;
    rw_render(st, io);
    if (st.quit) {
      io.replace(uintlen_t(7), 80,
                 std::string(80, ' ').replace(31, 17, "ROADWRIGHT closed"));
      return false;
    }
    return true;
  };
  return app;
}

inline void rw_fact(bool ok, const char *d, int &t, int &f) {
  ++t;
  f += !ok;
  std::printf("roadwright: %s ... %s\n", d, ok ? "PASS" : "FAIL");
}

inline int run_roadwright_facts() noexcept {
  int total = 0, failed = 0;
  const rw_dist_t inf = rw_dist_t(~rw_dist_t());
  const rw_state_t st;
  const auto pd = rw_price(st);
  rw_fact(pd.second[0] == 0 && pd.second[1] == 6 && pd.second[2] == 12 &&
              pd.second[3] == 18 && pd.second[4] == 6 && pd.second[5] == 12 &&
              pd.second[6] == 18 && pd.second[7] == inf &&
              pd.second.size() == 26 && pd.first[1] == 0 && pd.first[2] == 1 &&
              pd.first[3] == 2 && pd.first[4] == 0 &&
              pd.first[7] == uintlen_t(-1),
          "the opening census : prices 0 6 12 18 6 12 18 inf , 26 words ( N+E )"
          " , parents 1..4 = 0 1 2 0 , the crag -1",
          total, failed);
  rw_state_t st2;
  rw_apply_key(st2, 'p');
  const auto d1 = rw_price(st2).second;
  rw_fact(d1[1] == 4 && d1[2] == 10 && d1[3] == 16 && d1[5] == 10 &&
              d1[6] == 16 && st2.stones == 8,
          "one pave : road 0 to w4 re-prices 1:4 2:10 3:16 5:10 6:16", total,
          failed);
  for (char k : std::string("pllp"))
    rw_apply_key(st2, k);
  const auto pd2 = rw_price(st2);
  const auto &d = pd2.second;
  rw_fact(d[1] == 2 && d[2] == 6 && d[3] == 12 && d[4] == 6 && d[5] == 8 &&
              d[6] == 12 && d[7] == inf && st2.stones == 4 && d[8] == 2 &&
              d[8] == d[1] && pd2.first[5] == 1 && pd2.first[6] == 2,
          "the 5-key solve : road 0 x2 + road 2 -- all within R=12 ,"
          " dists[8+0] = 2 = d[1] ( the N+E law ) , the tree 5->1 6->2",
          total, failed);
  tui_app_t a = make_roadwright_app(), b = make_roadwright_app(),
            c = make_roadwright_app(), e = make_roadwright_app(),
            f = make_roadwright_app(), g = make_roadwright_app(),
            h = make_roadwright_app(), u = make_roadwright_app(),
            v = make_roadwright_app(), w = make_roadwright_app();
  std::string fa, fb, fw, fc, fe, ff, fg, fh, fu, fv;
  tui_host_t::run_scripted(a, "ppllp", 0, fa);
  tui_host_t::run_scripted(b, "ppllpho", 0, fb);
  tui_host_t::run_scripted(w, "po", 0, fw);
  tui_host_t::run_scripted(c, "o", 0, fc);
  tui_host_t::run_scripted(e, "plplplplplp", 0, fe);
  tui_host_t::run_scripted(f, "ppllr", 0, ff);
  tui_host_t::run_scripted(g, "", 5, fg);
  rw_fact(rw_last_digest(fa) == "[D] c2 s4 n201000000 b35 f12 oW" &&
              fa.find("THE REEVE RIDES AT DAWN") != std::string::npos,
          "the win script : W , 4 stones , worst 12 , the dawn banner", total,
          failed);
  rw_fact(rw_last_digest(fb) == "[D] c1 s4 n201000000 b33 f12 oW",
          "the settled yard refuses 'o' ( the W holds , the stones stay )",
          total, failed);
  rw_fact(rw_last_digest(fw) == "[D] c0 s9 n000000000 b38 f18 op",
          "the live roughen refunds one stone ( 10-2+1 = 9 )", total, failed);
  rw_fact(rw_last_digest(fc) == "[D] c0 s10 n000000000 b39 f18 op" &&
              rw_last_digest(fe) == "[D] c5 s0 n111110000 b29 f14 op",
          "the floors : roughen at mire refused , the 6th paving refused",
          total, failed);
  rw_fact(rw_last_digest(ff) == "[D] c0 s10 n000000000 b35 f18 op" &&
              rw_last_digest(fg) == "[D] c0 s10 n000000000 b35 f18 op",
          "'r' restores the yard ; 5 idle settles burn 5 beats only", total,
          failed);
  rw_fact(tui_host_t::run_scripted(h, "q", 0, fh) == 0 && fh.empty(),
          "the fresh app quits on 'q' ( 0 steps , no goodbye frame )", total,
          failed);
  const uintlen_t nu = tui_host_t::run_scripted(u, "ploploplo.", 2, fu);
  tui_host_t::run_scripted(v, "ploploplo.", 2, fv);
  rw_fact(nu == 12 && fu == fv && rw_audit_frames(fu, 12),
          "THE FRAME AUDIT : 10 keys + 2 settles = 12 frames , twice identical",
          total, failed);
  std::printf("roadwright facts: %d facts, %d failed\n", total, failed);
  return failed ? 1 : 0;
}

// >= 500 seeded checks : the oracle + the N+E law + the parent law + replays .
inline int run_roadwright_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  uint64_t state = seed ? seed : 0x726f61ULL;
  uintlen_t checks = 0, fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 350;
  for (uintlen_t round{}; round < rounds; ++round) {
    const uintlen_t n = 4 + uintlen_t(rw_next(state) % 8);
    std::vector<std::vector<uintlen_t>> rows(n);
    std::vector<rw_dist_t> weights;
    for (uintlen_t u{}; u < n; ++u)
      for (uintlen_t a = uintlen_t(rw_next(state) % 4); a-- > 0;)
        rows[size_t(u)].push_back(uintlen_t(rw_next(state) % n)),
            weights.push_back(rw_dist_t(1 + rw_next(state) % 9));
    const auto forest = make_basic_forest<version_t{}>(rows);
    const uintlen_t entry = uintlen_t(rw_next(state) % n);
    auto [parents, dists] =
        calculate_shortest_positive_path_distanced<version_t{}>(entry, forest,
                                                                weights);
    const rw_dist_t inf = rw_dist_t(~rw_dist_t());
    std::vector<rw_dist_t> od(n, inf); // the bellman-ford oracle
    od[entry] = 0;
    for (uintlen_t pass{}; pass < n; ++pass) {
      bool moved{};
      uintlen_t ei{};
      for (uintlen_t u{}; u < n; ++u)
        for (uintlen_t v : rows[size_t(u)]) {
          if (od[size_t(u)] != inf &&
              od[size_t(u)] + weights[ei] < od[size_t(v)])
            od[size_t(v)] = od[size_t(u)] + weights[ei], moved = true;
          ++ei;
        }
      if (!moved)
        break;
    }
    bool same = true, esec = true;
    std::vector<bool> pinned(n, false);
    uintlen_t ei{};
    for (uintlen_t u{}; u < n; ++u)
      for (uintlen_t v : rows[size_t(u)]) {
        same = same && (dists[v] == inf) == (od[v] == inf) &&
               (dists[v] == inf || dists[v] == od[v]);
        esec = esec && ((dists[u] == inf) == (dists[n + ei] == inf)) &&
               (dists[u] == inf || dists[n + ei] == dists[u] + weights[ei]);
        if (u == parents[v] && dists[u] != inf &&
            dists[v] == dists[u] + weights[ei])
          pinned[v] = true;
        ++ei;
      }
    bool tree = parents[entry] == uintlen_t(-1);
    for (uintlen_t v{}; v < n; ++v)
      tree = tree && (parents[v] == uintlen_t(-1) || pinned[v]);
    checks += 3;
    fails += !same + !esec + !tree;
  }
  const std::string key_bag = "hlopr.";
  for (uintlen_t round{}; round < 250; ++round) {
    rw_model_t model;
    std::string script;
    const uintlen_t len = uintlen_t(8 + rw_next(state) % 21);
    for (uintlen_t i{}; i < len; ++i)
      script += key_bag[uintlen_t(rw_next(state) % key_bag.size())];
    tui_app_t app = make_roadwright_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 3, frames);
    for (char k : script)
      model.step(k);
    for (uintlen_t i{}; i < 3; ++i)
      model.step(0);
    checks++;
    fails += rw_last_digest(frames) != model.digest();
  }
  std::printf("roadwright self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(fails);
}
inline int run_roadwright() noexcept {
  return run_roadwright_facts() | run_roadwright_selffuzz(350, 0x726f61ULL);
}
} // namespace roadwright_detail
using roadwright_detail::make_roadwright_app;
using roadwright_detail::run_roadwright;
} // namespace mjz::graph_ns::test_ns
namespace mjz::graph_ns::test_ns {
inline int
run_test_graph_users_tui_buddy_comp_group_b_usage_roadwright(int argc,
                                                             char **argv) {
  (void)argc;
  (void)argv;
  return roadwright_detail::run_roadwright_facts();
}
} // namespace mjz::graph_ns::test_ns
#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_buddy_comp_group_b_usage_roadwright_FILE_
