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
// usage_emberwake.hpp -- group_b / b1 EMBERWAKE : strike sparks on the
// night heath ; the multi-root bfs drains the strike list IN ORDER -- the
// ORDER is the puzzle . win = all lit , wave <= 3 , in 30 beats .
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_buddy_comp_group_b_usage_emberwake_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_buddy_comp_group_b_usage_emberwake_FILE_
#include "../../../../search_breadth_first.hpp"
#include "../../../tui_host.hpp"

namespace mjz::graph_ns::test_ns {
namespace emberwake_detail {
using namespace mjz;
using namespace mjz::graph_ns;

inline constexpr uintlen_t ew_nodes = 12, ew_arcs = 13;
inline constexpr uintlen_t ew_frame_bytes = uintlen_t(7 + 24 * 81);
inline constexpr uintlen_t ew_sparks = 4, ew_cap = 3, ew_clock = 30;
// the wind tunnels , row-major : row u 's arcs appear here in row order
inline constexpr uintlen_t ew_from[ew_arcs] = {0, 0, 1, 1, 2, 2, 4,
                                               5, 6, 4, 5, 8, 10};
inline constexpr uintlen_t ew_to[ew_arcs] = {1, 4, 2, 5, 3, 6, 5,
                                             6, 7, 8, 9, 9, 11};

struct ew_state_t {
  std::vector<uintlen_t> sparks{};
  uintlen_t cursor{}, tick{};
  bool quit{false};
};
struct ew_burn_t {
  std::vector<uintlen_t> level{}, parent{};
  uintlen_t head{}, max_level{}, tree{}, seen{};
};
// THE LIVE KERNEL : the fresh multi-root bfs over the strike list .
inline ew_burn_t ew_burn(const std::vector<uintlen_t> &sparks) noexcept {
  std::vector<std::vector<uintlen_t>> rows(ew_nodes);
  for (uintlen_t a{}; a < ew_arcs; ++a)
    rows[size_t(ew_from[a])].push_back(ew_to[a]);
  ew_burn_t b;
  b.level.assign(ew_nodes, 0);
  b.parent.assign(ew_nodes, 0);
  std::vector<uintlen_t> order(ew_nodes, 0);
  auto [mx, head] = calculate_breadth_first_levels_and_parent<version_t{}>(
      b.level, order, b.parent, make_basic_forest<version_t{}>(rows), sparks,
      [](uintlen_t, uintlen_t, uintlen_t) noexcept {},
      [&b](edge_id_t<version_t{}>) noexcept { ++b.tree; },
      [&b](edge_id_t<version_t{}>) noexcept { ++b.seen; });
  b.head = head;
  b.max_level = mx;
  return b;
}
inline char ew_outcome(const ew_state_t &st, const ew_burn_t &b) noexcept {
  if (b.head == ew_nodes && b.max_level <= ew_cap)
    return 'W';
  return st.tick < ew_clock ? 'p' : 'L';
}
inline void ew_apply_key(ew_state_t &st, char key) noexcept {
  const bool live = ew_outcome(st, ew_burn(st.sparks)) == 'p';
  const uintlen_t keep = st.tick;
  if (key == 'h' && st.cursor % 4)
    --st.cursor;
  if (key == 'l' && st.cursor % 4 < 3)
    ++st.cursor;
  if (key == 'k' && st.cursor >= 4)
    st.cursor -= 4;
  if (key == 'j' && st.cursor + 4 < ew_nodes)
    st.cursor += 4;
  if (live && key == 's' && st.sparks.size() < ew_sparks)
    st.sparks.push_back(st.cursor);
  if (live && key == 'x') {
    const auto it = std::find(st.sparks.begin(), st.sparks.end(), st.cursor);
    if (it != st.sparks.end())
      st.sparks.erase(it);
  }
  if (key == 'r')
    st = ew_state_t{}, st.tick = keep;
  if (key == 'q')
    st.quit = true;
}

inline void ew_pad(std::string &out, const std::string &text) noexcept {
  std::string line = text.substr(0, 80);
  out += line + std::string(80 - line.size(), ' ') + '\n';
}
inline void ew_render(const ew_state_t &st, std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const std::string title = "EMBERWAKE -- the night heath";
  ew_pad(out, std::string(80, ' ').replace((80 - title.size()) / 2,
                                           title.size(), title));
  ew_pad(out, " keys: h/j/k/l=cursor s=strike spark x=snuff r=reset q=quit");
  const ew_burn_t b = ew_burn(st.sparks);
  const uintlen_t bl = ew_clock > st.tick ? ew_clock - st.tick : 0;
  for (uintlen_t row{}; row < 3; ++row) {
    std::string line = "  ";
    for (uintlen_t c{}; c < 4; ++c) {
      const uintlen_t n = row * 4 + c, lv = b.level[n];
      const bool sp =
          std::find(st.sparks.begin(), st.sparks.end(), n) != st.sparks.end();
      line += n == st.cursor ? '>' : ' ';
      line += std::to_string(n / 10) + std::to_string(n % 10) +
              (lv ? std::string(1, char('0' + (lv > 9 ? 9 : lv))) : ".") +
              (sp ? "*" : " ");
    }
    ew_pad(out, line);
  }
  std::string line = " strikes:";
  for (uintlen_t s : st.sparks)
    line += " " + std::to_string(unsigned(s));
  ew_pad(out, line + "  ( the drain order )");
  ew_pad(out, " lit " + std::to_string(unsigned(b.head)) + "/12 | sparks " +
                  std::to_string(unsigned(st.sparks.size())) + "/4 | wave " +
                  std::to_string(unsigned(b.max_level)) + "/3 | dawn in " +
                  std::to_string(unsigned(bl)));
  const char oc = ew_outcome(st, b);
  ew_pad(out, oc == 'W'   ? " THE HEATH GLOWS -- all lit inside the wave cap"
              : oc == 'L' ? " THE DAWN WIND RISES -- 'r' resets"
                          : " light every tuft ; no wave deeper than 3");
  ew_pad(out, std::string("[D] c") + std::to_string(unsigned(st.cursor)) +
                  " u" + std::to_string(unsigned(st.sparks.size())) + " l" +
                  std::to_string(unsigned(b.head)) + " m" +
                  std::to_string(unsigned(b.max_level)) + " b" +
                  std::to_string(unsigned(bl)) + " o" + std::string(1, oc));
  while (out.size() < ew_frame_bytes)
    ew_pad(out, "");
  out.resize(ew_frame_bytes);
}
inline bool ew_audit_frames(const std::string &f, uintlen_t want) noexcept {
  if (f.size() != want * ew_frame_bytes)
    return false;
  for (uintlen_t i{}; i < f.size(); ++i) {  // frame-relative j : the escape ,
    const uintlen_t j = i % ew_frame_bytes; // the newlines , the printables
    const uintlen_t b = uintlen_t(static_cast<unsigned char>(f[i]));
    if (j < 7 ? b != uintlen_t("\x1b[2J\x1b[H"[j])
              : ((j - 7) % 81 == 80 ? b != '\n' : b < 0x20u))
      return false;
  }
  return true;
}
inline std::string ew_last_digest(const std::string &f) noexcept {
  if (f.size() < ew_frame_bytes || f.find("[D] ") == std::string::npos)
    return "";
  const std::string last = f.substr(f.size() - ew_frame_bytes);
  const uintlen_t hit = last.find("[D] ");
  std::string out = last.substr(hit, last.find('\n', hit) - hit);
  while (out.size() && out.back() == ' ')
    out.pop_back();
  return out;
}
inline uint64_t ew_next(uint64_t &state) noexcept {
  state = state * 6364136223846793005ULL + 1442695040888963407ULL;
  uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  return z ^ (z >> 31);
}
// THE INDEPENDENT MODEL : the sequential drain , the model 's own queue .
struct ew_model_t {
  static constexpr uint64_t mf[13] = {0, 0, 1, 1, 2, 2, 4, 5, 6, 4, 5, 8, 10};
  static constexpr uint64_t mt[13] = {1, 4, 2, 5, 3, 6, 5, 6, 7, 8, 9, 9, 11};
  std::vector<uint64_t> sparks{};
  uint64_t cursor{}, tick{};
  static void drain(const std::vector<std::vector<uint64_t>> &adj,
                    const std::vector<uint64_t> &sp, uint64_t *lv, uint64_t *pa,
                    uint64_t &head, uint64_t &mx, uint64_t &tree,
                    uint64_t &seen) noexcept {
    for (uint64_t i = 0; i < adj.size(); ++i)
      lv[i] = 0;
    head = mx = tree = seen = 0;
    for (uint64_t s : sp) {
      if (lv[s])
        continue;
      lv[s] = 1, pa[s] = ~uint64_t(0), ++head;
      std::vector<uint64_t> q{s};
      for (uint64_t qi = 0; qi < q.size(); ++qi) {
        const uint64_t u = q[qi];
        for (uint64_t v : adj[size_t(u)])
          if (lv[v])
            ++seen;
          else {
            lv[v] = lv[u] + 1, pa[v] = u, ++head, ++tree;
            q.push_back(v);
            if (lv[v] > mx)
              mx = lv[v];
          }
      }
      if (mx < 1)
        mx = 1;
    }
  }
  static std::vector<std::vector<uint64_t>> mrows() noexcept {
    std::vector<std::vector<uint64_t>> rows(12);
    for (uint64_t a = 0; a < 13; ++a)
      rows[size_t(mf[a])].push_back(mt[a]);
    return rows;
  }
  char burn_outcome() const noexcept {
    uint64_t lv[12], pa[12], head, mx, tree, seen;
    drain(mrows(), sparks, lv, pa, head, mx, tree, seen);
    return head == 12 && mx <= 3 ? 'W' : (tick < 30 ? 'p' : 'L');
  }
  void step(char k) noexcept {
    if (burn_outcome() != 'p' && (k == 's' || k == 'x'))
      k = 0;
    const uint64_t keep = tick;
    if (k == 'h' && cursor % 4)
      --cursor;
    if (k == 'l' && cursor % 4 < 3)
      ++cursor;
    if (k == 'k' && cursor >= 4)
      cursor -= 4;
    if (k == 'j' && cursor + 4 < 12)
      cursor += 4;
    if (k == 's' && sparks.size() < 4)
      sparks.push_back(cursor);
    if (k == 'x') {
      const auto it = std::find(sparks.begin(), sparks.end(), cursor);
      if (it != sparks.end())
        sparks.erase(it);
    }
    if (k == 'r')
      *this = ew_model_t{}, tick = keep;
    ++tick;
  }
  std::string digest() const noexcept {
    uint64_t lv[12], pa[12], head, mx, tree, seen;
    drain(mrows(), sparks, lv, pa, head, mx, tree, seen);
    const char oc = head == 12 && mx <= 3 ? 'W' : (tick < 30 ? 'p' : 'L');
    return std::string("[D] c") + std::to_string(unsigned(cursor)) + " u" +
           std::to_string(unsigned(sparks.size())) + " l" +
           std::to_string(unsigned(head)) + " m" +
           std::to_string(unsigned(mx)) + " b" +
           std::to_string(unsigned(tick < 30 ? 30 - tick : 0)) + " o" +
           std::string(1, oc);
  }
};
// the app face : the closure 's captures ARE the state .
inline tui_app_t make_emberwake_app() noexcept {
  ew_state_t st{};
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      ew_apply_key(st, key);
    ++st.tick;
    ew_render(st, io);
    if (st.quit) {
      io.replace(uintlen_t(7), 80,
                 std::string(80, ' ').replace(32, 16, "EMBERWAKE closed"));
      return false;
    }
    return true;
  };
  return app;
}
inline void ew_fact(bool ok, const char *d, int &t, int &f) {
  ++t;
  f += !ok;
  std::printf("emberwake: %s ... %s\n", d, ok ? "PASS" : "FAIL");
}
inline int run_emberwake_facts() noexcept {
  int total = 0, failed = 0;
  const ew_burn_t e = ew_burn({}), z = ew_burn({0}), t = ew_burn({10});
  std::string lv;
  for (uintlen_t n{}; n < ew_nodes; ++n)
    lv += std::to_string(z.level[n]) + " ";
  ew_fact(e.head == 0 && e.max_level == 0 && e.tree == 0 && e.seen == 0,
          "the empty heath : max 0 , head 0 , no edges walked", total, failed);
  ew_fact(z.head == 10 && z.max_level == 5 &&
              lv == "1 2 3 4 2 3 4 5 3 4 0 0 " && t.head == 2 &&
              t.max_level == 2 && t.level[11] == 2 &&
              ew_burn({0, 0}).head == 10,
          "one spark : at 0 head 10 , at 10 head 2 , a dup burns nothing",
          total, failed);
  const ew_burn_t a = ew_burn({0, 2}), b = ew_burn({2, 0});
  ew_fact(a.head == 10 && a.max_level == 5 && b.head == 10 && b.max_level == 4,
          "the order law : both light 10 , {0,2} runs 5 deep , {2,0} only 4",
          total, failed);
  const ew_burn_t w = ew_burn({2, 5, 0, 10}), n = ew_burn({0, 2, 5, 10});
  ew_fact(w.head == 12 && w.max_level == 3 && w.parent[0] == uintlen_t(-1) &&
              w.parent[8] == 4 && w.parent[11] == 10 && w.parent[7] == 6 &&
              w.parent[9] == 5 && w.parent[6] == 2 && w.tree == 8 &&
              w.seen == 5,
          "the win burn {2,5,0,10} : head 12 , wave 3 , 8 tree + 5 visited",
          total, failed);
  ew_fact(n.head == 12 && n.max_level == 5,
          "the near miss {0,2,5,10} : all lit , the first drain runs 5 deep",
          total, failed);
  tui_app_t r = make_emberwake_app(), s = make_emberwake_app(),
            c = make_emberwake_app(), d = make_emberwake_app(),
            g = make_emberwake_app(), u = make_emberwake_app();
  std::string fr, fs, fc, fd, fg, fq;
  tui_host_t::run_scripted(r, "llsjhskhsjjlls", 0, fr);
  tui_host_t::run_scripted(s, "sllsjhsjls", 0, fs);
  tui_host_t::run_scripted(c, "llsjhskhsx", 0, fc);
  tui_host_t::run_scripted(d, "sssss", 0, fd);
  tui_host_t::run_scripted(g, "", 5, fg);
  ew_fact(ew_last_digest(fr) == "[D] c10 u4 l12 m3 b16 oW" &&
              fr.find("THE HEATH GLOWS") != std::string::npos,
          "the 14-key win walk : strikes 2 5 0 10 in order , W at wave 3",
          total, failed);
  ew_fact(ew_last_digest(fs) == "[D] c10 u4 l12 m5 b20 op",
          "the near miss script : strikes 0 2 5 10 -- all lit , wave 5", total,
          failed);
  ew_fact(ew_last_digest(fc) == "[D] c0 u2 l6 m3 b20 op",
          "the snuff : the 0-spark dies mid-run , strikes 2 5 keep waves 3",
          total, failed);
  ew_fact(ew_last_digest(fd) == "[D] c0 u4 l10 m5 b25 op",
          "the budget : 4 strikes land ( 3 absorbed ) , the 5th is refused",
          total, failed);
  ew_fact(ew_last_digest(fg) == "[D] c0 u0 l0 m0 b25 op",
          "5 idle settles burn 5 beats , the heath stays dark", total, failed);
  ew_fact(tui_host_t::run_scripted(u, "q", 0, fq) == 0 && fq.empty(),
          "the fresh app quits on 'q' ( 0 steps , no goodbye )", total, failed);
  tui_app_t x = make_emberwake_app(), y = make_emberwake_app();
  std::string fx, fy;
  const uintlen_t nx = tui_host_t::run_scripted(x, "llsjhskhsj", 2, fx);
  tui_host_t::run_scripted(y, "llsjhskhsj", 2, fy);
  ew_fact(nx == 12 && fx == fy && ew_audit_frames(fx, 12),
          "THE FRAME AUDIT + determinism : the same script twice , 12 frames",
          total, failed);
  std::printf("emberwake facts: %d facts, %d failed\n", total, failed);
  return failed ? 1 : 0;
}
// >= 500 seeded checks : the kernel vs the model 's own drain + replays .
inline int run_emberwake_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  uint64_t state = seed ? seed : 0x656d6265ULL;
  uintlen_t checks = 0, fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 350;
  for (uintlen_t round{}; round < rounds; ++round) {
    const uintlen_t n = 4 + uintlen_t(ew_next(state) % 9);
    std::vector<std::vector<uintlen_t>> rows(n);
    for (uintlen_t u{}; u < n; ++u)
      for (uintlen_t a = uintlen_t(ew_next(state) % 4); a-- > 0;)
        rows[size_t(u)].push_back(uintlen_t(ew_next(state) % n));
    const auto forest = make_basic_forest<version_t{}>(rows);
    std::vector<uintlen_t> sparks;
    for (uintlen_t i = uintlen_t(ew_next(state) % 6); i-- > 0;)
      sparks.push_back(uintlen_t(ew_next(state) % n));
    std::vector<uintlen_t> level(n, 0), order(n, 0), parent(n, 0);
    uintlen_t tree{}, seen{};
    auto [mx, head] = calculate_breadth_first_levels_and_parent<version_t{}>(
        level, order, parent, forest, sparks,
        [](uintlen_t, uintlen_t, uintlen_t) noexcept {},
        [&tree](edge_id_t<version_t{}>) noexcept { ++tree; },
        [&seen](edge_id_t<version_t{}>) noexcept { ++seen; });
    std::vector<std::vector<uint64_t>> mrows{size_t(n)};
    for (uintlen_t u{}; u < n; ++u)
      for (uintlen_t v : rows[size_t(u)])
        mrows[size_t(u)].push_back(v);
    const std::vector<uint64_t> msp(sparks.begin(), sparks.end());
    uint64_t lv[16], pa[16], mhead, mmx, mtree, mseen;
    ew_model_t::drain(mrows, msp, lv, pa, mhead, mmx, mtree, mseen);
    bool same = head == mhead && mx == mmx && tree == mtree && seen == mseen;
    for (uintlen_t v{}; v < n; ++v)
      same = same && level[v] == lv[v] &&
             (!level[v] || parent[v] == uintlen_t(pa[v]));
    checks += 2;
    fails += !same;
  }
  const std::string key_bag = "hjklsxr.";
  for (uintlen_t round{}; round < 250; ++round) {
    ew_model_t model;
    std::string script;
    const uintlen_t len = uintlen_t(8 + ew_next(state) % 17);
    for (uintlen_t i{}; i < len; ++i)
      script += key_bag[uintlen_t(ew_next(state) % key_bag.size())];
    tui_app_t app = make_emberwake_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 3, frames);
    for (char k : script)
      model.step(k);
    for (uintlen_t i{}; i < 3; ++i)
      model.step(0);
    checks++;
    fails += ew_last_digest(frames) != model.digest();
  }
  std::printf("emberwake self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(fails);
}
inline int run_emberwake() noexcept {
  return run_emberwake_facts() | run_emberwake_selffuzz(350, 0x656d6265ULL);
}
} // namespace emberwake_detail
using emberwake_detail::make_emberwake_app;
using emberwake_detail::run_emberwake;
} // namespace mjz::graph_ns::test_ns
namespace mjz::graph_ns::test_ns {
inline int
run_test_graph_users_tui_buddy_comp_group_b_usage_emberwake(int argc,
                                                            char **argv) {
  (void)argc;
  (void)argv;
  return emberwake_detail::run_emberwake_facts();
}
} // namespace mjz::graph_ns::test_ns
#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_buddy_comp_group_b_usage_emberwake_FILE_
