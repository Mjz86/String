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
// usage_depthcrawl.hpp -- group_d / b1 game 1 : DEPTHCRAWL , the
// lamplighter 's rope . eight caves off entry 0 ; the keeper reshapes the
// passage list ( j/k cursor , u/d target , x cut , a tie ) and EVERY step
// the real calculate_depth_first_intervals re-walks the live rows . win :
// all 8 lamps lit with the rope <= 4 ( the opening cave pays 5 ) .
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_buddy_comp_group_d_usage_depthcrawl_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_buddy_comp_group_d_usage_depthcrawl_FILE_
#include "../../../../search_depth_first.hpp"
#include "../../../tui_host.hpp"

namespace mjz::graph_ns::test_ns {
namespace depthcrawl_detail {
using namespace mjz;
using namespace mjz::graph_ns;
using dc_rows_t = std::vector<std::vector<uintlen_t>>;
inline constexpr uintlen_t dc_nodes = 8;
inline constexpr uintlen_t dc_rope_max = 4;
inline constexpr uintlen_t dc_frame_bytes = uintlen_t(7 + 24 * 81);
inline dc_rows_t dc_initial_rows() noexcept {
  dc_rows_t r(dc_nodes);
  r[0] = {1, 2};
  r[1] = {3};
  r[2] = {4};
  r[3] = {5};
  r[4] = {6};
  r[5] = {7};
  return r;
}
// THE LIVE KERNEL : the fresh DFS walk over the live rows .
struct dc_walk_t {
  std::vector<uintlen_t> begin{}, end{}, parent{};
  uintlen_t timer{}, trees{}, backs{}, fwds{}, crosses{}, visited{}, rope{};
  char outcome() const noexcept {
    return (visited == dc_nodes && rope <= dc_rope_max) ? 'W' : 'p';
  }
};
inline dc_walk_t dc_walk(const dc_rows_t &rows, uintlen_t entry = 0) noexcept {
  dc_walk_t w{};
  w.begin.assign(rows.size(), 0);
  w.end.assign(rows.size(), 0);
  w.parent.assign(
      rows.size(),
      uintlen_t(-1)); // unvisited keep -1 ( the oracle 's convention ; the
                      // kernel writes roots + children only )
  const auto forest = make_basic_forest<version_t{}>(rows);
  const std::vector<uintlen_t> order{entry};
  w.timer = calculate_depth_first_intervals<version_t{}>(
      w.begin, w.end, w.parent, forest, order, [](auto &&...) noexcept {},
      [&](auto &&) noexcept { ++w.trees; },
      [&](auto &&) noexcept { ++w.backs; },
      [&](auto &&) noexcept { ++w.crosses; },
      [&](auto &&) noexcept { ++w.fwds; }, [](auto &&...) noexcept {});
  for (uintlen_t v{}; v < rows.size(); ++v)
    if (w.begin[v])
      ++w.visited;
  std::vector<uintlen_t> depth(rows.size(), 0);
  for (uintlen_t u{}; u < rows.size(); ++u) {
    if (!w.begin[u] || depth[u])
      continue;
    std::vector<uintlen_t> path;
    uintlen_t v = u;
    while (v != uintlen_t(-1) && w.begin[v] && !depth[v]) {
      path.push_back(v);
      v = w.parent[v];
    }
    const uintlen_t base = (v == uintlen_t(-1)) ? 0 : depth[v];
    for (uintlen_t i{}; i < path.size(); ++i)
      depth[path[i]] = base + uintlen_t(path.size() - i);
  }
  for (uintlen_t v{}; v < rows.size(); ++v)
    w.rope = w.rope > depth[v] ? w.rope : depth[v];
  return w;
}
struct dc_state_t {
  dc_rows_t rows{dc_initial_rows()};
  uintlen_t cursor{}, target{1}, steps{};
  bool quit{};
  std::string msg{"cut and tie -- every lamp lit , the rope <= 4"};
  dc_walk_t walk{dc_walk(dc_initial_rows())};
};
inline void dc_apply_key(dc_state_t &st, char key) noexcept {
  auto &row = st.rows[size_t(st.cursor)];
  bool have{};
  for (uintlen_t v : row)
    have = have || v == st.target;
  switch (key) {
  case 'j':
  case 'k':
    st.cursor = (st.cursor + dc_nodes + (key == 'j' ? 1 : -1)) % dc_nodes;
    st.msg = "the cave cursor slides";
    break;
  case 'u':
  case 'd':
    st.target = (st.target + dc_nodes + (key == 'u' ? 1 : -1)) % dc_nodes;
    st.msg = "the thread target slides";
    break;
  case 'x':
    if (!row.empty()) {
      row.erase(row.begin());
      st.msg = "the front passage is cut";
    } else
      st.msg = "nothing to cut";
    break;
  case 'a':
    if (st.target == st.cursor)
      st.msg = "a passage cannot fold into its own cave";
    else if (have)
      st.msg = "that passage is already tied";
    else {
      row.push_back(st.target);
      st.msg = "a new passage is tied";
    }
    break;
  case 'r':
    st = dc_state_t{};
    break;
  case 'q':
    st.quit = true;
    break;
  default:
    st.msg = std::string("the key '") + key + "' is not in the cave";
    break;
  }
  ++st.steps;
  st.walk = dc_walk(st.rows);
}
inline void dc_pad(std::string &out, std::string t) noexcept {
  for (char &c : t)
    if (c < 32 || c > 126)
      c = '.';
  if (t.size() > 80)
    t.resize(80);
  t.append(80 - t.size(), ' ');
  out += t;
  out += '\n';
}
inline std::string dc_n(uintlen_t v) noexcept {
  return std::to_string(unsigned(v));
}
inline std::string dc_digest_of(uintlen_t c, uintlen_t t, const dc_walk_t &w,
                                uintlen_t s) noexcept {
  return "[D] c" + dc_n(c) + " t" + dc_n(t) + " v" + dc_n(w.visited) + " r" +
         dc_n(w.rope) + " T" + dc_n(w.trees) + " B" + dc_n(w.backs) + " F" +
         dc_n(w.fwds) + " C" + dc_n(w.crosses) + " s" + dc_n(s) + " o" +
         std::string(1, w.outcome());
}
inline void dc_render(const dc_state_t &st, std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const char pulse[4] = {'-', '\\', '|', '/'};
  std::string title = "DEPTHCRAWL -- the lamplighter's descent ";
  title += pulse[st.steps % 4];
  dc_pad(out, std::string(80, ' ').replace((80 - title.size()) / 2,
                                           title.size(), title));
  dc_pad(out, "");
  dc_pad(out, " keys: j/k=cave u/d=thread x=cut front a=tie r=reset q=quit");
  dc_pad(out, "");
  for (uintlen_t i{}; i < dc_nodes; ++i) {
    std::string l = " cave ";
    l += i == st.cursor ? '>' : ' ';
    l += char('0' + i);
    l += " [";
    if (st.rows[size_t(i)].empty())
      l += '.';
    for (uintlen_t k{}; k < st.rows[size_t(i)].size(); ++k) {
      if (k)
        l += ' ';
      l += char('0' + st.rows[size_t(i)][k]);
    }
    l += "]  lamp ";
    l += st.walk.begin[i] ? '*' : '.';
    if (i == st.target)
      l += "  <= thread";
    dc_pad(out, l);
  }
  dc_pad(out, "");
  {
    std::string g = " rope ";
    for (uintlen_t i{}; i < dc_nodes; ++i)
      g += i < st.walk.rope ? 'o' : '-';
    g += " " + dc_n(st.walk.rope) + "/" + dc_n(dc_rope_max);
    g += st.walk.rope <= dc_rope_max ? "  the rope holds" : "  TOO LONG";
    dc_pad(out, g);
  }
  dc_pad(out, " the walk: " + dc_n(st.walk.visited) + "/8 lamps , timer " +
                  dc_n(st.walk.timer) + " , tree " + dc_n(st.walk.trees) +
                  " back " + dc_n(st.walk.backs) + " fwd " +
                  dc_n(st.walk.fwds) + " cross " + dc_n(st.walk.crosses));
  dc_pad(out, " the law: the walk lights the caves in passage order and pays");
  dc_pad(out, " the rope out one parent a time -- all 8 lamps , rope <= 4 .");
  dc_pad(out, "");
  dc_pad(out, st.walk.outcome() == 'W' ? " ALL LAMPS LIT -- the rope held ( " +
                                             dc_n(st.steps) + " keys )"
                                       : " note: " + st.msg);
  dc_pad(out, dc_digest_of(st.cursor, st.target, st.walk, st.steps));
  while (out.size() < dc_frame_bytes)
    dc_pad(out, "");
  out.resize(dc_frame_bytes);
}
} // namespace depthcrawl_detail

inline tui_app_t make_depthcrawl_app() noexcept {
  depthcrawl_detail::dc_state_t st{};
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char k : io)
      depthcrawl_detail::dc_apply_key(st, k);
    depthcrawl_detail::dc_render(st, io);
    if (st.quit) {
      const std::string b = "DEPTHCRAWL closed -- the rope recoils";
      io.replace(
          uintlen_t(7), 80,
          std::string(80, ' ').replace((80 - b.size()) / 2, b.size(), b));
      return false;
    }
    return true;
  };
  return app;
}

namespace depthcrawl_detail {
inline int dc_fact(bool ok, const char *d, int &total, int &failed) {
  ++total;
  std::printf("depthcrawl: %s ... %s\n", d, ok ? "PASS" : "FAIL");
  if (!ok)
    ++failed;
  return ok ? 0 : 1;
}
inline bool dc_audit(const std::string &fr, uintlen_t expect,
                     const char *&why) noexcept {
  why = "";
  if (fr.size() % dc_frame_bytes || fr.size() / dc_frame_bytes != expect) {
    why = "frame count mismatch";
    return false;
  }
  for (uintlen_t f{}; f < fr.size() / dc_frame_bytes; ++f) {
    const std::string o = fr.substr(f * dc_frame_bytes, dc_frame_bytes);
    if (o.compare(0, 7, "\x1b[2J\x1b[H")) {
      why = "a frame misses the clear-screen lead";
      return false;
    }
    for (uintlen_t i = 7; i < o.size(); ++i) {
      const uintlen_t b = uintlen_t(static_cast<unsigned char>(o[i]));
      if (b == 0x1bu || (b < 0x20u && b != '\n')) {
        why = "a stray byte inside a frame";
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
inline std::string dc_last_digest(const std::string &fr) noexcept {
  if (fr.size() < dc_frame_bytes)
    return "";
  const std::string last = fr.substr(fr.size() - dc_frame_bytes);
  const uintlen_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  std::string out = last.substr(hit, last.find('\n', hit) - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}
inline void dc_sf(const char *script, uintlen_t settle, const std::string &want,
                  const char *d, int &t, int &f) noexcept {
  tui_app_t app = make_depthcrawl_app();
  std::string fr;
  tui_host_t::run_scripted(app, script, settle, fr);
  dc_fact(dc_last_digest(fr) == want, d, t, f);
}
// THE INDEPENDENT ORACLE : the textbook recursive DFS ( colors + ticks ,
// no ~--end cursor trick , no lib types ) .
struct dc_oracle_t {
  dc_rows_t rows{};
  std::vector<uintlen_t> b{}, e{}, p{};
  uintlen_t timer{}, trees{}, backs{}, fwds{}, crosses{};
  void dfs(uintlen_t u) noexcept {
    b[size_t(u)] = ++timer;
    for (uintlen_t v : rows[size_t(u)]) {
      if (!b[size_t(v)]) {
        ++trees;
        p[size_t(v)] = u;
        dfs(v);
      } else if (!e[size_t(v)])
        ++backs;
      else if (b[size_t(u)] <= b[size_t(v)])
        ++fwds;
      else
        ++crosses;
    }
    e[size_t(u)] = ++timer;
  }
  dc_walk_t run(uintlen_t entry) noexcept {
    b.assign(rows.size(), 0);
    e.assign(rows.size(), 0);
    p.assign(rows.size(), uintlen_t(-1));
    if (entry < rows.size())
      dfs(entry);
    dc_walk_t w{};
    w.begin = b;
    w.end = e;
    w.parent = p;
    w.timer = timer;
    w.trees = trees;
    w.backs = backs;
    w.fwds = fwds;
    w.crosses = crosses;
    for (uintlen_t v{}; v < rows.size(); ++v)
      if (b[size_t(v)])
        ++w.visited;
    return w;
  }
};
inline int run_depthcrawl_facts() noexcept {
  int total = 0, failed = 0;
  {
    const dc_walk_t w = dc_walk(dc_initial_rows());
    dc_fact(w.timer == 16 && w.visited == 8 && w.rope == 5 &&
                w.parent[7] == 5 && w.begin[7] == 5 && w.end[7] == 6 &&
                w.trees == 7 && !w.backs && !w.fwds && !w.crosses,
            "the opening walk : timer 16 , 8 lamps , rope 5 , 7 tree arcs",
            total, failed);
    dc_rows_t r = dc_initial_rows();
    r[5] = {7, 1};
    const dc_walk_t w3 = dc_walk(r);
    dc_fact(w3.trees == 7 && w3.backs == 1 && w3.begin[1] == 2 &&
                w3.end[1] == 9,
            "the passage back to a lit ancestor answers BACK", total, failed);
    r = dc_rows_t(dc_nodes);
    r[0] = {1, 1};
    const dc_walk_t w4 = dc_walk(r);
    dc_fact(w4.trees == 1 && w4.fwds == 1 && w4.timer == 4 && w4.visited == 2,
            "the doubled passage answers TREE then FORWARD", total, failed);
    r = dc_rows_t(dc_nodes);
    r[0] = {1, 2};
    r[2] = {1};
    const dc_walk_t w5 = dc_walk(r);
    dc_fact(w5.trees == 2 && w5.crosses == 1 && w5.timer == 6 &&
                !w5.parent[1] && w5.parent[2] == 0,
            "the passage into a finished cave answers CROSS", total, failed);
  }
  dc_sf("", 1, "[D] c0 t1 v8 r5 T7 B0 F0 C0 s0 op",
        "the idle opening frame : rope 5 , the puzzle unsolved", total, failed);
  dc_sf("jjx", 0, "[D] c2 t1 v6 r5 T5 B0 F0 C0 s3 op",
        "script jjx : the cut strands caves 4 and 6", total, failed);
  dc_sf("juuuajuuuajxjddajx", 0, "[D] c5 t5 v8 r4 T7 B0 F0 C1 s18 oW",
        "THE WIN : the 18-key script lights all 8 inside rope 4", total,
        failed);
  {
    tui_app_t app = make_depthcrawl_app();
    std::string a, b;
    tui_host_t::run_scripted(app, "jj", 0, a);
    tui_host_t::run_scripted(app, "r", 0, b);
    dc_fact(dc_last_digest(b) == "[D] c0 t1 v8 r5 T7 B0 F0 C0 s1 op",
            "'r' restores the opening cave ( one key in )", total, failed);
  }
  {
    tui_app_t app = make_depthcrawl_app();
    std::string f;
    const uintlen_t steps = tui_host_t::run_scripted(app, "hq", 0, f);
    dc_fact(steps == 1 && f.size() == dc_frame_bytes &&
                f.find("DEPTHCRAWL closed") == std::string::npos,
            "'hq' : the scripted face appends only the 'h' frame", total,
            failed);
    tui_host_t host;
    tui_app_t a2 = make_depthcrawl_app();
    std::string cap;
    host.run_piped(a2, "hq", 30, cap);
    dc_fact(cap.find("DEPTHCRAWL closed") != std::string::npos,
            "the piped face carries the goodbye frame", total, failed);
    tui_app_t a3 = make_depthcrawl_app();
    std::string none;
    dc_fact(tui_host_t::run_scripted(a3, "q", 0, none) == 0 && none.empty(),
            "the fresh-app lone 'q' : 0 steps , EMPTY frames", total, failed);
  }
  {
    tui_app_t a = make_depthcrawl_app(), b = make_depthcrawl_app();
    std::string fa, fb;
    tui_host_t::run_scripted(a, "jakudxa", 4, fa);
    tui_host_t::run_scripted(b, "jakudxa", 4, fb);
    const char *why = "";
    dc_fact(fa == fb && dc_audit(fa, 11, why),
            "determinism + THE FRAME AUDIT : 7 keys + 4 settles , 11 clean"
            " frames twice",
            total, failed);
  }
  std::printf("depthcrawl facts: %d facts, %d failed\n", total, failed);
  return failed ? 1 : 0;
}
inline uint64_t dc_next(uint64_t &s) noexcept {
  s = s * 6364136223846793005ULL + 1442695040888963407ULL;
  uint64_t z = s;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  return z ^ (z >> 31);
}
// >= 500 checks : random graphs , the kernel vs the recursive oracle .
inline int run_depthcrawl_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  uint64_t s = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks = 0, fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 1000;
  for (uintlen_t r{}; r < rounds; ++r) {
    const uintlen_t n = 4 + uintlen_t(dc_next(s) % 6);
    dc_rows_t rows(n);
    for (uintlen_t u{}; u < n; ++u)
      for (uintlen_t a{}, k = uintlen_t(dc_next(s) % 4); a < k; ++a)
        rows[size_t(u)].push_back(uintlen_t(dc_next(s) % n));
    const uintlen_t entry = uintlen_t(dc_next(s) % n);
    const dc_walk_t w = dc_walk(rows, entry);
    dc_oracle_t o;
    o.rows = rows;
    const dc_walk_t m = o.run(entry);
    ++checks;
    if (w.timer != m.timer || w.visited != m.visited || w.trees != m.trees ||
        w.backs != m.backs || w.fwds != m.fwds || w.crosses != m.crosses) {
      ++fails;
      continue;
    }
    for (uintlen_t v{}; v < n; ++v) {
      ++checks;
      if (w.begin[v] != m.begin[v] || w.end[v] != m.end[v] ||
          w.parent[v] != m.parent[v]) {
        ++fails;
        break;
      }
    }
  }
  std::printf("depthcrawl self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(fails);
}
} // namespace depthcrawl_detail

inline int run_depthcrawl() noexcept {
  return depthcrawl_detail::run_depthcrawl_facts() |
         depthcrawl_detail::run_depthcrawl_selffuzz(600, 0x64657074683132ULL);
}

} // namespace mjz::graph_ns::test_ns

namespace mjz::graph_ns::test_ns {
inline int
run_test_graph_users_tui_buddy_comp_group_d_usage_depthcrawl(int argc,
                                                             char **argv) {
  (void)argc;
  (void)argv;
  return depthcrawl_detail::run_depthcrawl_facts();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_buddy_comp_group_d_usage_depthcrawl_FILE_
