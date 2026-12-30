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
// usage_threadrise.hpp -- GROUP B / BUDDY 2 : THREADRISE , the weaver 's
// ladder . every step re-runs the real Kahn faces over the live loom ; the
// opening ring b>0 curses all 12 -- cut it + flatten to <= 5 waves , 4 cuts .
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_buddy_comp_group_b_threadrise_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_buddy_comp_group_b_threadrise_FILE_
#include "../../../../toposort_acyclic.hpp"
#include "../../../tui_host.hpp"
namespace mjz::graph_ns::test_ns {
namespace threadrise_detail {
using namespace mjz;
using namespace mjz::graph_ns;
using thre_forest_t = traversal_result_t<version_t{}>;
inline constexpr uintlen_t thre_nodes = 12;
inline constexpr uintlen_t thre_frame_bytes = uintlen_t(7 + 24 * 81);
inline constexpr uintlen_t thre_wave_cap = 5, thre_cut_cap = 4,
                           thre_none = uintlen_t(-1);
inline char thre_hex(uintlen_t x) noexcept {
  return char(x < 10 ? '0' + x : 'a' + x - 10);
}
inline std::vector<std::vector<uintlen_t>>
thre_rows(const std::vector<uintlen_t> &arcs) noexcept {
  std::vector<std::vector<uintlen_t>> rows(thre_nodes);
  for (uintlen_t a : arcs)
    rows[a >> 4].push_back(a & 15u);
  return rows;
}
inline void thre_pad(std::string &out, const std::string &text) noexcept {
  std::string line = text;
  for (char &c : line)
    if (c < 32 || c > 126)
      c = '.';
  if (line.size() > 80)
    line.resize(80);
  out += line.append(80 - line.size(), ' ') += '\n';
}
inline std::string thre_digest(uintlen_t a, uintlen_t w, uintlen_t s,
                               uintlen_t u, uintlen_t v, uintlen_t k,
                               char o) noexcept {
  const uintlen_t f[4] = {a, w, s, thre_nodes - s};
  std::string d = "[D]";
  for (uintlen_t i{}; i < 4; ++i)
    (d += ' ') += "awsc"[i] + std::to_string(unsigned(f[i]));
  (d += " u") += thre_hex(u);
  (d += " v") += thre_hex(v);
  return d += " k" + std::to_string(unsigned(k)) + " o" + o;
}
// THE LIVE KERNEL : the fresh Kahn faces over the live arcs .
inline pair_t<std::vector<uintlen_t>, uintlen_t>
thre_sort(const std::vector<uintlen_t> &arcs) noexcept {
  return calculate_acyclic_graph_topological_sort_components<version_t{}>(
      make_basic_forest<version_t{}>(thre_rows(arcs)));
}
struct thre_state_t {
  std::vector<uintlen_t> arcs{}; // packed ( u << 4 ) | v , sorted
  uintlen_t u{}, v{1}, cuts{}, tick{};
  bool quit{}, won{}, jam{};
  std::string msg{"cut the curse , then flatten the ladder"};
};
inline void thre_load(thre_state_t &st) noexcept {
  st.arcs.clear();
  for (uintlen_t i{}; i + 1 < thre_nodes; ++i)
    st.arcs.push_back((i << 4) | (i + 1));
  st.arcs.push_back((thre_nodes - 1) << 4); // b>0 the curse
  st.arcs.push_back(0x37);                  // 3>7 the skip strand
  std::ranges::sort(st.arcs);
  st.u = st.cuts = st.tick = 0, st.v = 1, st.quit = st.won = st.jam = false;
  st.msg = "cut the curse , then flatten the ladder";
}
inline bool thre_has(const std::vector<uintlen_t> &arcs, uintlen_t p) noexcept {
  for (uintlen_t a : arcs)
    if (a == p)
      return true;
  return false;
}
inline void thre_apply_key(thre_state_t &st, char key) noexcept {
  if (key == 'q') {
    st.quit = true;
    return;
  }
  if (key == 'r') {
    thre_load(st);
    return;
  }
  if (st.won || st.jam) {
    st.msg = "the weave is set -- 'r' resets the loom";
    return;
  }
  const bool urow = key == 'h' || key == 'l';
  if (urow || key == 'j' || key == 'k') {
    uintlen_t &cur = urow ? st.u : st.v;
    const bool up = key == 'l' || key == 'j';
    if (up ? cur + 1 == thre_nodes : cur == 0)
      st.msg = "the cursor sits at the loom 's edge";
    else {
      cur += up ? 1u : uintlen_t(-1);
      st.msg = "the cursor walks";
    }
    return;
  }
  if (key != 't' || st.u == st.v) {
    st.msg =
        key == 't' ? "a strand needs two ends" : "not a loom key -- hjkl t r q";
    return;
  }
  const uintlen_t packed = (st.u << 4) | st.v;
  const bool cut = thre_has(st.arcs, packed);
  if (cut && st.cuts >= thre_cut_cap) {
    st.jam = true;
    st.msg = "the scissors are spent -- the loom jams";
    return;
  }
  if (cut) {
    st.arcs.erase(std::find(st.arcs.begin(), st.arcs.end(), packed));
    ++st.cuts;
  } else {
    st.arcs.push_back(packed);
    std::ranges::sort(st.arcs);
  }
  st.msg = (cut ? "cut " : "tied ") + std::string(1, thre_hex(st.u)) + '>' +
           thre_hex(st.v);
  const auto [order, wc] = thre_sort(st.arcs);
  uintlen_t woven{};
  for (uintlen_t x : order)
    woven += x != thre_none;
  if (woven == thre_nodes && wc <= thre_wave_cap) {
    st.won = true;
    st.msg = "the ladder tops out within the cap -- the weave holds";
  }
}
inline void thre_render(const thre_state_t &st, std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const auto [order, wc] = thre_sort(st.arcs);
  uintlen_t woven{}, woven_mark[thre_nodes]{};
  for (uintlen_t x : order)
    if (x != thre_none) {
      ++woven;
      woven_mark[x] = 1;
    }
  const char *pulse = "|/-\\";
  const std::string title = "THREADRISE -- the weaver 's ladder " +
                            std::string(1, pulse[st.tick % 4]);
  thre_pad(out, std::string(80, ' ').replace((80 - title.size()) / 2,
                                             title.size(), title));
  thre_pad(out, "");
  thre_pad(out,
           " keys: h/l from-thread  j/k to-thread  t cut/tie  r reset  q quit");
  thre_pad(out, "");
  std::string band(80, ' ');
  for (uintlen_t i{}; i < thre_nodes; ++i) {
    const uintlen_t col = 8 + i * 5;
    band[col] = i == st.u ? 'u' : woven_mark[i] ? '.' : 'X';
    if (i == st.v)
      band[col] = i == st.u ? 'x' : 'v';
  }
  thre_pad(out, band);
  thre_pad(out, " the loom: columns are threads 0..b , . woven , X cursed , "
                "u/v the ends");
  thre_pad(out, "");
  thre_pad(out, " strands " + std::to_string(unsigned(st.arcs.size())) +
                    " | waves " + std::to_string(unsigned(wc)) + "/5 | woven " +
                    std::to_string(unsigned(woven)) + "/12 | cursed " +
                    std::to_string(unsigned(thre_nodes - woven)) +
                    " | scissors " +
                    std::to_string(unsigned(thre_cut_cap - st.cuts)) +
                    " left | tick " + std::to_string(unsigned(st.tick)));
  thre_pad(out, std::string(" the strand under the cursors : ") +
                    thre_hex(st.u) + '>' + thre_hex(st.v) +
                    (thre_has(st.arcs, (st.u << 4) | st.v) ? " ( tied )"
                                                           : " ( open )"));
  if (st.won)
    thre_pad(out, " THE WEAVE TOPS OUT -- the ladder holds within 5 waves");
  else if (st.jam)
    thre_pad(out, " THE LOOM JAMS -- the scissors are spent , 'r' resets");
  else
    thre_pad(out, std::string(" note: ") + st.msg);
  thre_pad(out,
           " a thread weaves in wave 1 + the wave of its latest predecessor .");
  thre_pad(out, thre_digest(st.arcs.size(), wc, woven, st.u, st.v, st.cuts,
                            st.won   ? 'W'
                            : st.jam ? 'L'
                                     : 'p'));
  while (out.size() < thre_frame_bytes)
    thre_pad(out, "");
  out.resize(thre_frame_bytes);
}
inline bool thre_audit_frames(const std::string &frames,
                              uintlen_t expect) noexcept {
  if (frames.size() != expect * thre_frame_bytes)
    return false;
  for (uintlen_t f = 0; f < expect; ++f) {
    const std::string one =
        frames.substr(f * thre_frame_bytes, thre_frame_bytes);
    if (one.compare(0, 7, "\x1b[2J\x1b[H") != 0)
      return false;
    for (uintlen_t p = 7; p < one.size(); ++p) {
      const uintlen_t b = uintlen_t(static_cast<unsigned char>(one[p]));
      if (b == 0x1bu || (b < 0x20u && b != uintlen_t('\n')))
        return false;
    }
    for (uintlen_t r = 0; r < 24; ++r)
      if (one[7 + r * 81 + 80] != '\n')
        return false;
  }
  return true;
}
inline std::string thre_last_digest(const std::string &frames) noexcept {
  if (frames.size() < thre_frame_bytes)
    return "";
  const std::string last = frames.substr(frames.size() - thre_frame_bytes);
  const uintlen_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  std::string out = last.substr(hit, last.find('\n', hit) - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}
} // namespace threadrise_detail
inline tui_app_t make_threadrise_app() noexcept {
  threadrise_detail::thre_state_t st{};
  threadrise_detail::thre_load(st);
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      threadrise_detail::thre_apply_key(st, key);
    ++st.tick;
    threadrise_detail::thre_render(st, io);
    if (!st.quit)
      return true;
    const std::string bye = "THREADRISE closed -- the loom rests";
    io.replace(
        7, 80,
        std::string(80, ' ').replace((80 - bye.size()) / 2, bye.size(), bye));
    return false;
  };
  return app;
}
namespace threadrise_detail {
inline int thre_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  std::printf("threadrise: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  failed += !ok;
  return ok ? 0 : 1;
}
inline int thre_script_fact(const char *script, uintlen_t settle,
                            const char *want, const char *desc, int &t,
                            int &f) {
  tui_app_t app = make_threadrise_app();
  std::string s;
  tui_host_t::run_scripted(app, script, settle, s);
  return thre_fact(thre_last_digest(s) == want, desc, t, f);
}
inline int run_threadrise_facts() noexcept {
  int total = 0, failed = 0;
  thre_script_fact("", 3, "[D] a13 w0 s0 c12 u0 v1 k0 op",
                   "the opening : 13 strands , the ring curses all 12 threads",
                   total, failed);
  thre_script_fact("lllllllllllkt", 0, "[D] a12 w12 s12 c0 ub v0 k1 op",
                   "cutting b>0 : the chain + the skip weave 12 waves deep",
                   total, failed);
  thre_script_fact("tljtljtljtljt", 0, "[D] a9 w9 s12 c0 u4 v5 k4 oL",
                   "the jam : four cuts free the ladder to 9 waves , the"
                   " refused fifth jams the loom",
                   total, failed);
  thre_script_fact(
      "lllllllllllkthhhhhhhhjjjjtlllljjjjt", 0, "[D] a10 w5 s12 c0 u7 v8 k3 oW",
      "the 35-key win : three cuts , the ladder tops out at 5 waves", total,
      failed);
  thre_script_fact("lllllllllllkthhhhhhhhjjjjtlllljjjjtr", 0,
                   "[D] a13 w0 s0 c12 u0 v1 k0 op",
                   "'r' after the win restores the cursed opening", total,
                   failed);
  { // direct kernel answers : the empty loom + the two degree conventions
    const auto [o2, w2] = thre_sort({});
    const thre_forest_t wf =
        calculate_acyclic_graph_topological_sort_waves<version_t{}>(
            make_basic_forest<version_t{}>(thre_rows({})));
    bool empty = w2 == 1 && wf.node_count() == 1 && wf.edges.size() == 12;
    for (uintlen_t i{}; i < thre_nodes; ++i)
      empty = empty && o2[i] == i;
    thre_fact(empty, "the empty loom : one wave , the identity order , 12 rows",
              total, failed);
    const thre_forest_t forest = make_basic_forest<version_t{}>(
        std::vector<std::vector<uintlen_t>>{{1, 2}, {3}, {3}, {}});
    const auto dummy = [](auto &&...) noexcept -> bool { return false; };
    std::vector<uintlen_t> eto{}, edeg{}, nfound(4, 999);
    const auto ev = [&](auto e, auto d) noexcept -> bool {
      if constexpr (requires { e.to; }) {
        eto.push_back(e.to);
        edeg.push_back(uintlen_t(d));
      } else {
        nfound[uintlen_t(e)] = uintlen_t(d);
      }
      return false;
    };
    calculate_acyclic_graph_topological_sort_events<version_t{}>(
        forest, ev, ev, dummy, dummy, dummy, dummy, dummy);
    thre_fact(edeg.size() == 4 && eto[2] == 3 && edeg[2] == 0 && eto[3] == 3 &&
                  edeg[3] == 1 && nfound[0] == 0 && nfound[1] == 1 &&
                  nfound[2] == 1 && nfound[3] == 2,
              "the degree A/B : edge_found fires the 0-based arrival ordinals"
              " ( 0 then 1 into node 3 ) while node_found fires the finals"
              " ( 0/1/1/2 )",
              total, failed);
  }
  { // determinism + the frame audit + the fresh-app 'q'
    tui_app_t a = make_threadrise_app(), b = make_threadrise_app();
    std::string fa, fb;
    tui_host_t::run_scripted(a, "lljtlljjtr", 2, fa);
    tui_host_t::run_scripted(b, "lljtlljjtr", 2, fb);
    thre_fact(fa == fb && thre_audit_frames(fa, 12),
              "same script twice = byte-identical + the 12-frame audit", total,
              failed);
    tui_app_t app = make_threadrise_app();
    std::string s;
    thre_fact(tui_host_t::run_scripted(app, "q", 0, s) == 0 && s.empty(),
              "the fresh 'q' : 0 steps + an EMPTY capture ( the goodbye only"
              " escapes run_piped )",
              total, failed);
  }
  std::printf("threadrise facts: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}
inline uint64_t thre_next(uint64_t &state) noexcept {
  state = state * 6364136223846793005ULL + 1442695040888963407ULL;
  uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  return z ^ (z >> 31);
}
// THE INDEPENDENT MODEL : a plain-array Kahn with the same queue discipline
// ( index-ordered seeds , FIFO waves , enqueue on the in-degree hitting 0 )
// -- no lib types , no lib calls .
inline void thre_mkahn(const std::vector<uintlen_t> &arcs, uintlen_t n,
                       std::vector<uintlen_t> &order, uintlen_t &wave_count) {
  std::vector<uintlen_t> indeg(n, 0), queue;
  for (uintlen_t a : arcs)
    ++indeg[a & 15u];
  for (uintlen_t i{}; i < n; ++i)
    if (!indeg[i])
      queue.push_back(i);
  order.clear();
  wave_count = 0;
  for (uintlen_t tail{}; tail < queue.size();) {
    ++wave_count;
    const uintlen_t stop = uintlen_t(queue.size());
    for (; tail < stop; ++tail) {
      const uintlen_t x = queue[tail];
      order.push_back(x);
      for (uintlen_t a : arcs)
        if ((a >> 4) == x && !--indeg[a & 15u])
          queue.push_back(a & 15u);
    }
  }
}
// seeded checks : random digraphs ( self-loops + duplicate arcs included )
// through the faces vs the independent model .
inline int run_threadrise_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  uint64_t state = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks = 0, fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 500;
  for (uintlen_t round{}; round < rounds; ++round) {
    const uintlen_t n = 3 + uintlen_t(thre_next(state) % 12);
    std::vector<std::vector<uintlen_t>> rows(n);
    std::vector<uintlen_t> arcs; // row-ordered packed pairs
    for (uintlen_t u{}; u < n; ++u)
      for (uintlen_t v{}; v < n; ++v) {
        if (thre_next(state) % 100u < 11u ||
            (v != u && thre_next(state) % 100u < 3u)) {
          rows[u].push_back(v);
          arcs.push_back((u << 4) | v);
        }
      }
    const thre_forest_t forest = make_basic_forest<version_t{}>(rows);
    const auto [order, wc] =
        calculate_acyclic_graph_topological_sort_components<version_t{}>(
            forest);
    const thre_forest_t wf =
        calculate_acyclic_graph_topological_sort_waves<version_t{}>(forest);
    std::vector<uintlen_t> morder{};
    uintlen_t mwc{};
    thre_mkahn(arcs, n, morder, mwc);
    ++checks; // arm 1 : the order + the -1 padding + the wave count vs the
              // model
    bool same = wc == mwc;
    for (uintlen_t i{}; same && i < n; ++i)
      same = i < morder.size() ? order[i] == morder[i] : order[i] == thre_none;
    if (!same)
      ++fails;
    ++checks; // arm 2 : the waves-face rows are the order 's wave partition
    std::vector<uintlen_t> cat{};
    const auto wrows = wf.range();
    for (uintlen_t w{}; w < wf.node_count(); ++w)
      for (uintlen_t x : wrows[w])
        cat.push_back(x);
    if (!(wf.node_count() == wc && wf.edges.size() == morder.size() &&
          cat == morder))
      ++fails;
  }
  std::printf("threadrise self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(fails);
}
} // namespace threadrise_detail
inline int run_threadrise() noexcept {
  return threadrise_detail::run_threadrise_facts() |
         threadrise_detail::run_threadrise_selffuzz(500, 0x74687265616431ULL);
}
} // namespace mjz::graph_ns::test_ns
// THE NORMALIZED MAIN ( the 1b49d0d ask ) : the wrapper calls run_{PATH} .
namespace mjz::graph_ns::test_ns {
inline int
run_test_graph_users_tui_buddy_comp_group_b_usage_threadrise(int argc,
                                                             char **argv) {
  (void)argc;
  (void)argv;
  return threadrise_detail::run_threadrise_facts();
}
} // namespace mjz::graph_ns::test_ns
#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_buddy_comp_group_b_threadrise_FILE_
