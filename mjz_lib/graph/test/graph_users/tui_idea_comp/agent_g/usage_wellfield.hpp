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
// usage_wellfield.hpp -- AGENT G / project 1 : WELLFIELD , the aquifer
// drill . the 12x7 field is a soil-cell graph cut into 4 pockets by the
// bedrock ; every step the REAL lib multi-source BFS
// ( calculate_breadth_first_levels_and_parent ) re-floods the live CSR
// with the drill order as the visit order -- each well DRAINS its whole
// pocket before the next seeds ( a wet-pocket well is SKIPPED , levels
// seed at 1 , 0 = dry ) . the goal : wet all 63 soil cells .
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_g_wellfield_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_g_wellfield_FILE_
#include "../../../../search_breadth_first.hpp"
#include "../../../tui_host.hpp"
#include <cstdio>
#include <string>
#include <vector>
namespace mjz::graph_ns::test_ns {
namespace wellfield_detail {
using namespace mjz;
using namespace mjz::graph_ns;
using wf_forest_t = traversal_result_t<version_t{}>;
inline constexpr uintlen_t wf_w = 12, wf_h = 7, wf_nodes = 84;
inline constexpr uintlen_t wf_frame_bytes = uintlen_t(7 + 24 * 81);
inline constexpr char wf_map[wf_nodes + 1] = "...#....#..."
                                             "...#....#..."
                                             "...######..."
                                             "........#..."
                                             "...######..."
                                             "...#....#..."
                                             "...#....#...";
inline bool wf_soil(uintlen_t v) noexcept { return wf_map[v] == '.'; }
inline uintlen_t wf_cell(uintlen_t r, uintlen_t c) noexcept {
  return r * wf_w + c;
}
// the live CSR : 4-neighbour adjacency among the soil cells only .
inline std::vector<std::vector<uintlen_t>> wf_adj() noexcept {
  std::vector<std::vector<uintlen_t>> rows(wf_nodes);
  const int dr[4] = {0, 0, -1, 1}, dc[4] = {-1, 1, 0, 0};
  for (uintlen_t r{}; r < wf_h; ++r)
    for (uintlen_t c{}; c < wf_w; ++c)
      for (uintlen_t d{}; d < 4; ++d) {
        const int nr = int(r) + dr[d], nc = int(c) + dc[d];
        if (nr < 0 || nr >= int(wf_h) || nc < 0 || nc >= int(wf_w))
          continue;
        const uintlen_t v = wf_cell(r, c),
                        nv = wf_cell(uintlen_t(nr), uintlen_t(nc));
        if (wf_soil(v) && wf_soil(nv))
          rows[size_t(v)].push_back(nv);
      }
  return rows;
}
// THE LIVE KERNEL : the fresh multi-source BFS over the live rows with the
// drill order as the visit order , answering { levels , { max , visited } } .
inline std::pair<std::vector<uintlen_t>, std::pair<uintlen_t, uintlen_t>>
wf_flood(const std::vector<std::vector<uintlen_t>> &rows,
         const std::vector<uintlen_t> &wells) noexcept {
  std::vector<uintlen_t> level(rows.size(), 0), order(rows.size()),
      parent(rows.size());
  const auto res = calculate_breadth_first_levels_and_parent<version_t{}>(
      level, order, parent, make_basic_forest<version_t{}>(rows), wells,
      [](uintlen_t, uintlen_t, uintlen_t) noexcept {},
      [](edge_id_t<version_t{}>) noexcept {},
      [](edge_id_t<version_t{}>) noexcept {});
  return {std::move(level), {uintlen_t(res.first), uintlen_t(res.second)}};
}
inline auto wf_field_flood(const std::vector<uintlen_t> &wells) noexcept {
  return wf_flood(wf_adj(), wells);
}
inline std::string wf_digest_of(uintlen_t wells, uintlen_t dry, uintlen_t mx,
                                uintlen_t vis, uintlen_t tick) noexcept {
  return "[D] w" + std::to_string(unsigned(wells)) + " d" +
         std::to_string(unsigned(dry)) + " m" + std::to_string(unsigned(mx)) +
         " v" + std::to_string(unsigned(vis)) + " t" +
         std::to_string(unsigned(tick));
}
struct wf_state_t {
  uintlen_t row{}, col{}, tick{};
  std::vector<uintlen_t> wells{};
  bool pane{false}, quit{false};
  std::string msg{"one well per pocket -- drill the field dry"};
  bool is_well(uintlen_t v) const noexcept {
    for (size_t i = 0; i < wells.size(); ++i)
      if (wells[i] == v)
        return true;
    return false;
  }
};
inline void wf_apply_key(wf_state_t &st, char key) noexcept {
  int dr = 0, dc = 0;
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
  case 'x': {
    const uintlen_t v = wf_cell(st.row, st.col);
    for (size_t i = 0; i < st.wells.size(); ++i)
      if (st.wells[i] == v) {
        st.wells.erase(st.wells.begin() + long(i));
        st.msg = "the well is capped";
        return;
      }
    if (wf_soil(v)) {
      st.wells.push_back(v);
      st.msg = "a new well joins the order";
    } else
      st.msg = "bedrock -- no well here";
    break;
  }
  case 'g':
    st.pane = !st.pane;
    st.msg = st.pane ? "the pane is up ( the fresh BFS )" : "the pane is down";
    break;
  case 'r':
    st = wf_state_t{};
    break;
  case 'q':
    st.quit = true;
    break;
  default:
    st.msg = std::string("the key '") + key + "' is not on the drill";
    break;
  }
  if (dr || dc) {
    const int nr = int(st.row) + dr, nc = int(st.col) + dc;
    if (unsigned(nr) >= wf_h || unsigned(nc) >= wf_w)
      st.msg = "the field 's edge";
    else {
      st.row = uintlen_t(nr);
      st.col = uintlen_t(nc);
      st.msg = "the cursor rides on";
    }
  }
}
inline void wf_pad(std::string &out, const std::string &text) noexcept {
  std::string line = text;
  for (char &c : line)
    if (c < 32 || c > 126)
      c = '.';
  line.resize(80, ' ');
  out += line;
  out += '\n';
}
inline void wf_render(const wf_state_t &st, std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const std::string title = "WELLFIELD -- the aquifer drill";
  wf_pad(out, std::string(80, ' ').replace((80 - title.size()) / 2,
                                           title.size(), title));
  wf_pad(out, " keys: hjkl/wasd move x=drill/cap well g=pane r=reset q=quit");
  const auto flood = wf_field_flood(st.wells);
  const auto &lv = flood.first;
  const uintlen_t mx = flood.second.first, vis = flood.second.second,
                  dry = 63 - vis;
  for (uintlen_t r{}; r < wf_h; ++r) {
    std::string line = "  ";
    for (uintlen_t c{}; c < wf_w; ++c) {
      const uintlen_t v = wf_cell(r, c), l0 = lv[size_t(v)];
      char cell =
          wf_soil(v)
              ? (st.is_well(v)
                     ? '@'
                     : (l0 ? char(l0 < 10 ? '0' + l0 : 'a' + l0 - 10) : '.'))
              : '#';
      line += (st.row == r && st.col == c) ? std::string("[") + cell + "]"
                                           : std::string(" ") + cell + " ";
    }
    wf_pad(out, line);
  }
  wf_pad(out, " map: @ well . dry # bedrock 1-9a-z the level ( hops + 1 )");
  wf_pad(out, " wells " + std::to_string(unsigned(st.wells.size())) +
                  " | dry " + std::to_string(unsigned(dry)) + " | max " +
                  std::to_string(unsigned(mx)) + " | flooded " +
                  std::to_string(unsigned(vis)) + "/63 | tick " +
                  std::to_string(unsigned(st.tick)));
  wf_pad(out, " note: " + st.msg);
  if (st.pane) {
    std::string ord = " pane: drill order :";
    for (size_t i = 0; i < st.wells.size(); ++i)
      ord += " " + std::to_string(unsigned(st.wells[i]));
    if (st.wells.empty())
      ord += " none";
    wf_pad(out, ord);
    wf_pad(out, " pane: { max , visited } = { " + std::to_string(unsigned(mx)) +
                    " , " + std::to_string(unsigned(vis)) +
                    " } -- calculate_breadth_first_levels_and_parent");
  } else {
    wf_pad(out,
           " the law: a well drains its whole pocket before the next seeds");
  }
  if (dry == 0)
    wf_pad(out, " THE AQUIFER SINGS -- every soil cell is wet");
  wf_pad(out, wf_digest_of(uintlen_t(st.wells.size()), dry, mx, vis, st.tick));
  while (out.size() < wf_frame_bytes)
    wf_pad(out, "");
  out.resize(wf_frame_bytes);
}
inline bool wf_audit_frames(const std::string &frames, uintlen_t expect_count,
                            const char *&why) noexcept {
  why = "";
  if (frames.size() % wf_frame_bytes != 0 ||
      frames.size() / wf_frame_bytes != expect_count) {
    why = "bad frame count";
    return false;
  }
  for (uintlen_t frame = 0; frame < expect_count; ++frame) {
    const std::string one =
        frames.substr(uintlen_t(frame) * wf_frame_bytes, wf_frame_bytes);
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
inline std::string wf_last_digest(const std::string &frames) noexcept {
  if (frames.size() < wf_frame_bytes)
    return "";
  const std::string last =
      frames.substr(frames.size() - wf_frame_bytes, wf_frame_bytes);
  const uintlen_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  std::string out = last.substr(hit, last.find('\n', hit) - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}
inline uint64_t wf_next(uint64_t &state) noexcept {
  state = state * 6364136223846793005ULL + 1442695040888963407ULL;
  uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  return z ^ (z >> 31);
}
// THE INDEPENDENT MODEL : the author 's own sequential-well BFS + keys ,
// no lib types , no lib calls .
struct wf_model_t {
  static constexpr const char *m = "...#....#..."
                                   "...#....#..."
                                   "...######..."
                                   "........#..."
                                   "...######..."
                                   "...#....#..."
                                   "...#....#...";
  uintlen_t row{}, col{}, tick{};
  std::vector<uintlen_t> wells{};
  void mflood(std::vector<uintlen_t> &lv) const noexcept {
    lv.assign(84, 0);
    for (uintlen_t w : wells) {
      if (lv[size_t(w)])
        continue;
      lv[size_t(w)] = 1;
      std::vector<uintlen_t> q{w};
      for (size_t h = 0; h < q.size(); ++h) {
        const uintlen_t u = q[h], r = u / 12, c = u % 12;
        uintlen_t ns[4]{}, nn{};
        if (c && m[u - 1] == '.')
          ns[nn++] = u - 1;
        if (c + 1 < 12 && m[u + 1] == '.')
          ns[nn++] = u + 1;
        if (r && m[u - 12] == '.')
          ns[nn++] = u - 12;
        if (r + 1 < 7 && m[u + 12] == '.')
          ns[nn++] = u + 12;
        for (uintlen_t i{}; i < nn; ++i)
          if (!lv[size_t(ns[i])]) {
            lv[size_t(ns[i])] = lv[size_t(u)] + 1;
            q.push_back(ns[i]);
          }
      }
    }
  }
  void step(char k) noexcept {
    int dr = 0, dc = 0;
    if (k == 'h' || k == 'a')
      dc = -1;
    else if (k == 'l' || k == 'd')
      dc = 1;
    else if (k == 'k' || k == 'w')
      dr = -1;
    else if (k == 'j' || k == 's')
      dr = 1;
    else if (k == 'x' && m[row * 12 + col] == '.') {
      bool had{};
      for (size_t i = 0; i < wells.size() && !had; ++i)
        if (wells[i] == row * 12 + col) {
          wells.erase(wells.begin() + long(i));
          had = true;
        }
      if (!had)
        wells.push_back(row * 12 + col);
    } else if (k == 'r')
      *this = wf_model_t{};
    if ((dr || dc) && unsigned(int(row) + dr) < 7 &&
        unsigned(int(col) + dc) < 12) {
      row = uintlen_t(int(row) + dr);
      col = uintlen_t(int(col) + dc);
    }
    ++tick;
  }
  std::string digest() const noexcept {
    std::vector<uintlen_t> lv;
    mflood(lv);
    uintlen_t mx{}, vis{};
    for (uintlen_t v{}; v < 84; ++v)
      if (m[v] == '.') {
        vis += uintlen_t(!!lv[size_t(v)]);
        if (mx < lv[size_t(v)])
          mx = lv[size_t(v)];
      }
    return wf_digest_of(uintlen_t(wells.size()), 63 - vis, mx, vis, tick);
  }
};
} // namespace wellfield_detail
// the app face : the closure 's captures ARE the drill state .
inline tui_app_t make_wellfield_app() noexcept {
  wellfield_detail::wf_state_t st{};
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      wellfield_detail::wf_apply_key(st, key);
    ++st.tick;
    wellfield_detail::wf_render(st, io);
    if (st.quit) {
      const std::string bye = "WELLFIELD closed -- the aquifer rests";
      io.replace(
          uintlen_t(7), 80,
          std::string(80, ' ').replace((80 - bye.size()) / 2, bye.size(), bye));
      return false;
    }
    return true;
  };
  return app;
}
namespace wellfield_detail {
inline int wf_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  if (!ok)
    ++failed;
  std::printf("wellfield: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  return ok ? 0 : 1;
}
inline int run_wellfield_facts() noexcept {
  int total = 0, failed = 0;
  const auto pin = [&](const char *script, uintlen_t settle, const char *want,
                       const char *banner, const char *desc) noexcept {
    tui_app_t app = make_wellfield_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, settle, frames);
    const std::string last =
        frames.substr(frames.size() - wf_frame_bytes, wf_frame_bytes);
    wf_fact(wf_last_digest(frames) == want &&
                (!banner || last.find(banner) != std::string::npos),
            desc, total, failed);
  };
  {
    const std::vector<std::vector<uintlen_t>> prows{{1}, {0, 2}, {1, 3}, {2}};
    const auto a = wf_flood(prows, {0});
    const auto b = wf_flood(prows, {1});
    const auto c = wf_flood(prows, {0, 2});
    const auto d = wf_flood({{1}, {}, {1}}, {1});
    wf_fact(a.second.first == 4 && a.second.second == 4 && a.first[0] == 1 &&
                a.first[3] == 4 && b.second.first == 3 && b.first[0] == 2 &&
                c.second.second == 4 && c.first[2] == 3 && c.first[3] == 4 &&
                d.second.second == 1 && d.first[0] == 0,
            "the tiny graphs: the source seeds at level 1 ( {0} max 4 , {1} "
            "max 3 ) , the second well in a wet pocket is skipped , the "
            "directed row leaves upstream unvisited ( 0 )",
            total, failed);
  }
  {
    const auto f0 = wf_field_flood({0});
    const auto f9 = wf_field_flood({9});
    const auto fd = wf_field_flood({0, 1});
    const auto fr = wf_field_flood({1, 0});
    const auto fw = wf_field_flood({0, 4, 64, 9});
    wf_fact(f0.second.first == 11 && f0.second.second == 26 &&
                f0.first[43] == 11 && f0.first[15] == 0 &&
                f9.second.first == 9 && f9.second.second == 21,
            "the single wells: cell 0 floods the left pocket ( 26 cells , max "
            "11 , the corridor end at 43 ) , cell 9 the east ( 21 , max 9 )",
            total, failed);
    wf_fact(fd.second.second == 26 && fd.first[1] == 2 &&
                fr.second.second == 26 && fr.second.first == 10 &&
                fr.first[0] == 2 && fw.second.second == 63 &&
                fw.second.first == 11,
            "the drain law on the field: {0,1} == {0} ( 26 , the wasted well ) "
            "but {1,0} re-prices ( max 10 ) -- and one well per pocket floods "
            "all 63 soil cells",
            total, failed);
  }
  pin("", 5, "[D] w0 d63 m0 v0 t5", nullptr,
      "5 idle steps: no wells , the kernel answers { 0 , 0 }");
  pin("xlx", 0, "[D] w2 d37 m11 v26 t3", nullptr,
      "xlx: the second well into the wet pocket is wasted");
  pin("xllllxjjjjjxkkkkklllllx", 0, "[D] w4 d0 m11 v63 t23",
      "THE AQUIFER SINGS",
      "the 23-key win script: one well per pocket , all 63 cells wet");
  pin("xg", 0, "[D] w1 d37 m11 v26 t2", "pane: drill order : 0",
      "a single g lifts the pane ( the order + the kernel 's own name )");
  pin("xlxr", 0, "[D] w0 d63 m0 v0 t1", nullptr,
      "'r' restores the whole field ( the reset lands the tick back at 1 )");
  {
    tui_app_t a = make_wellfield_app(), b = make_wellfield_app(),
              c = make_wellfield_app();
    std::string fa, fb, fc;
    tui_host_t::run_scripted(a, "xlxg.jk", 4, fa);
    tui_host_t::run_scripted(b, "xlxg.jk", 4, fb);
    tui_host_t::run_scripted(c, "lllx", 2, fc);
    const char *why = "";
    wf_fact(fa == fb && wf_audit_frames(fa, 11, why) && fa != fc,
            "THE FRAME AUDIT: the 11-frame stream ( 7 keys + 4 settles ) audits"
            " clean , byte-identical twice , different scripts differ",
            total, failed);
  }
  {
    tui_app_t app = make_wellfield_app();
    std::string frames, capture;
    const uintlen_t steps = tui_host_t::run_scripted(app, "lq", 0, frames);
    const uintlen_t again = tui_host_t::run_scripted(app, "", 3, frames);
    wf_fact(steps == 1 && again == 0,
            "'q' quits on the second step , a previously-quit app returns 0 "
            "steps",
            total, failed);
    tui_host_t host;
    tui_app_t app2 = make_wellfield_app();
    host.run_piped(app2, "lq", 30, capture);
    wf_fact(capture.size() >= wf_frame_bytes &&
                capture.find("WELLFIELD closed") != std::string::npos,
            "the piped face ends in the whole WELLFIELD goodbye", total,
            failed);
  }
  std::printf("wellfield facts: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}
// >= 500 seeded checks : random key scripts ( the kernel re-runs each
// step ) vs the independent model + the frame audit .
inline int run_wellfield_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  uint64_t state = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks = 0, fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 300;
  const std::string bag = "hjkladsxg.r";
  for (uintlen_t round{}; round < rounds; ++round) {
    wf_model_t model;
    std::string script;
    const uintlen_t len = uintlen_t(6 + wf_next(state) % 25);
    for (uintlen_t idx = 0; idx < len; ++idx)
      script += bag[uintlen_t(wf_next(state) % bag.size())];
    tui_app_t app = make_wellfield_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 3, frames);
    for (char k : script)
      model.step(k);
    for (uintlen_t i{}; i < 3; ++i)
      model.step(0);
    const char *why = "";
    checks += 2;
    if (wf_last_digest(frames) != model.digest())
      ++fails;
    if (!wf_audit_frames(frames, uintlen_t(script.size() + 3), why))
      ++fails;
  }
  std::printf("wellfield self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(fails);
}
} // namespace wellfield_detail
inline int run_wellfield() noexcept {
  return wellfield_detail::run_wellfield_facts() |
         wellfield_detail::run_wellfield_selffuzz(350, 0x77656c6c6669656cULL);
}
} // namespace mjz::graph_ns::test_ns
// THE NORMALIZED MAIN : run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) .
namespace mjz::graph_ns::test_ns {
inline int
run_test_graph_users_tui_idea_comp_agent_g_usage_wellfield(int argc,
                                                           char **argv) {
  (void)argc;
  (void)argv;
  return wellfield_detail::run_wellfield_facts();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_g_wellfield_FILE_
