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
// usage_gatehall.hpp -- AGENT C project 4 : GATEHOLD , the vault guard
// drill . 12 chambers on a 3x4 keep plan , 34 candidate corridors , and
// the lib dominators ( calculate_dominators_from_entry ) re-run from the
// keep every step : the idom chain of the vault names the doors every
// keep-to-vault road must cross . keys hl jk df g r q .
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_c_gatehall_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_c_gatehall_FILE_
#include "../../../../dom_dominators.hpp"
#include "../../../tui_host.hpp"
#include <cstdio>
#include <string>
#include <vector>
namespace mjz::graph_ns::test_ns {
namespace gatehall_detail {
using namespace mjz;
using namespace mjz::graph_ns;
inline constexpr uintlen_t gt_nodes = 12, gt_chans = 34, gt_keep = 0,
                           gt_vault = 11;
inline constexpr uintlen_t gt_goal = 3;
inline constexpr uintlen_t gt_frame_bytes = uintlen_t(7 + 24 * 81);
inline constexpr uint64_t gt_init_mask =
    uint64_t(1) << 0 | uint64_t(1) << 1 | uint64_t(1) << 2 | uint64_t(1) << 5 |
    uint64_t(1) << 8 | uint64_t(1) << 11 | uint64_t(1) << 21 |
    uint64_t(1) << 24 | uint64_t(1) << 26 | uint64_t(1) << 29;
// the corridor table : per chamber ( id order ) the slots run right down left
// up
inline void gt_chan(uintlen_t idx, uintlen_t &u, uintlen_t &v) noexcept {
  uintlen_t k{};
  for (uintlen_t n{}; n < gt_nodes; ++n) {
    const uintlen_t cand[4] = {n + 1, n + 4, n - 1, n - 4};
    const bool ok[4] = {(n & 3u) < 3u, (n >> 2) < 2u, (n & 3u) > 0u,
                        (n >> 2) > 0u};
    for (uintlen_t d{}; d < 4; ++d)
      if (ok[d] && k++ == idx) {
        u = n;
        v = cand[d];
        return;
      }
  }
  u = v = 0;
}
inline uintlen_t gt_open_of(uint64_t m) noexcept {
  uintlen_t n{};
  for (uintlen_t i{}; i < gt_chans; ++i)
    n += uintlen_t(((m >> i) & 1) != 0);
  return n;
}
// THE LIVE KERNEL : the fresh dominator tree from the keep .
inline std::vector<uintlen_t> gt_price(uint64_t mask) noexcept {
  std::vector<std::vector<uintlen_t>> rows(gt_nodes);
  uintlen_t u{}, v{};
  for (uintlen_t i{}; i < gt_chans; ++i)
    if ((mask >> i) & uint64_t(1)) {
      gt_chan(i, u, v);
      rows[size_t(u)].push_back(v);
    }
  traversal_result_t<version_t{}> forest = make_basic_forest<version_t{}>(rows);
  return calculate_dominators_from_entry<version_t{}>(
      uintlen_t(gt_keep), forest, forest.make_inv());
}
// the guard count of v : the strict idom chain length above the keep .
inline uintlen_t gt_guards(const std::vector<uintlen_t> &idom,
                           uintlen_t v) noexcept {
  uintlen_t g{}, d = idom[size_t(v)];
  while (d != gt_keep && d != uintlen_t(-1)) {
    ++g;
    d = idom[size_t(d)];
  }
  return g;
}
inline uintlen_t gt_reach(const std::vector<uintlen_t> &idom) noexcept {
  uintlen_t n{};
  for (uintlen_t v{}; v < gt_nodes; ++v)
    n += uintlen_t(idom[size_t(v)] != uintlen_t(-1));
  return n;
}
struct gt_state_t {
  uint64_t mask{gt_init_mask};
  uintlen_t cur{}, tick{};
  bool pane{false}, quit{false};
  std::string msg{"run the drill -- three doors before the vault"};
  char outcome() const noexcept {
    const std::vector<uintlen_t> idom = gt_price(mask);
    if (idom[gt_vault] == uintlen_t(-1))
      return 'L';
    return gt_guards(idom, gt_vault) == gt_goal && gt_reach(idom) == gt_nodes
               ? 'W'
               : 'p';
  }
};
inline void gt_load(gt_state_t &st) noexcept { st = gt_state_t{}; }
inline void gt_apply_key(gt_state_t &st, char key) noexcept {
  switch (key) {
  case 'h':
    st.cur = (st.cur + gt_chans - 1) % gt_chans;
    st.msg = "back one";
    return;
  case 'l':
    st.cur = (st.cur + 1) % gt_chans;
    st.msg = "on one";
    return;
  case 'j':
    st.cur = (st.cur + gt_chans - 6) % gt_chans;
    st.msg = "back six";
    return;
  case 'k':
    st.cur = (st.cur + 6) % gt_chans;
    st.msg = "on six";
    return;
  case 'd':
  case 'f': {
    const bool open = ((st.mask >> st.cur) & uint64_t(1)) != 0,
               dig = key == 'd';
    if (open == dig) {
      st.msg = open ? "already dug" : "already filled";
      return;
    }
    st.mask = dig ? st.mask | (uint64_t(1) << st.cur)
                  : st.mask & ~(uint64_t(1) << st.cur);
    st.msg = dig ? "dug -- the drill re-runs" : "filled -- the drill re-runs";
    return;
  }
  case 'g':
    st.pane = !st.pane;
    st.msg = st.pane ? "pane up" : "pane down";
    return;
  case 'r':
    gt_load(st);
    return;
  case 'q':
    st.quit = true;
    return;
  default:
    st.msg = key == '.' || key == ' '
                 ? std::string("the keep stands")
                 : std::string("the key '") + key + "' ? try hl jk df g r q";
    return;
  }
}
inline void gt_pad(std::string &out, const std::string &text) noexcept {
  std::string line = text.size() > 80 ? text.substr(0, 80) : text;
  for (char &c : line)
    if (c < 32 || c > 126)
      c = '.';
  line.append(80 - line.size(), ' ');
  out += line;
  out += '\n';
}
inline std::string gt_digest_of(uintlen_t cur, uintlen_t open, uintlen_t reach,
                                uintlen_t guards, char o) noexcept {
  std::string d = "[D] k" + std::to_string(unsigned(cur)) + " c" +
                  std::to_string(unsigned(open));
  return d + " r" + std::to_string(unsigned(reach)) + " g" +
         std::to_string(unsigned(guards)) + " o" + o;
}
inline void gt_render(const gt_state_t &st, std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const auto bit = [&st](uintlen_t i) noexcept {
    return ((st.mask >> i) & 1) != 0;
  };
  const char pulse[4] = {'|', '/', '-', '\\'};
  const std::string title =
      std::string("GATEHOLD -- the vault guard drill ") + pulse[st.tick % 4];
  gt_pad(out, std::string(80, ' ').replace((80 - title.size()) / 2,
                                           title.size(), title));
  gt_pad(out, "");
  gt_pad(out, " keys: h/l=slide j/k=jump d=dig f=fill g=pane r=reset q=quit");
  gt_pad(out,
         " the drill: every chamber lit AND three doors before vault [11]");
  const std::vector<uintlen_t> idom = gt_price(st.mask);
  uintlen_t cu{}, cv{};
  gt_chan(st.cur, cu, cv);
  for (uintlen_t r{}; r < 3; ++r) { // the keep plan : the live guard depths
    std::string row = "  ";
    for (uintlen_t c{}; c < 4; ++c) {
      const uintlen_t n = r * 4 + c, e = uintlen_t(n == cu || n == cv);
      const uintlen_t g =
          idom[size_t(n)] == uintlen_t(-1) ? uintlen_t(99) : gt_guards(idom, n);
      row += e ? "{" : "[";
      row += n == gt_keep ? 'K' : (n == gt_vault ? 'V' : ' ');
      row += g == 99 ? std::string("--")
                     : (g < 10 ? std::string(" ") + char('0' + g)
                               : std::to_string(unsigned(g)));
      row += e ? "} " : "] ";
    }
    gt_pad(out, row);
  }
  for (uintlen_t g{}; g < 3; ++g) { // the corridor board : all 34 corridors
    std::string row = std::string("  co") + char('0' + g) + "  ";
    for (uintlen_t i = g * 12; i < (g + 1) * 12 && i < gt_chans; ++i)
      row += st.cur == i ? (bit(i) ? '*' : 'o') : (bit(i) ? '-' : '.');
    gt_pad(out, row);
  }
  std::string sealed = " :";
  for (uintlen_t v{}; v < gt_nodes; ++v)
    if (idom[size_t(v)] == uintlen_t(-1))
      sealed += std::string(" ") + char(v < 10 ? '0' + v : 'a' + (v - 10));
  const char o =
      idom[gt_vault] == uintlen_t(-1)
          ? 'L'
          : (gt_guards(idom, gt_vault) == gt_goal && gt_reach(idom) == gt_nodes
                 ? 'W'
                 : 'p');
  gt_pad(out, " cursor #" + std::to_string(unsigned(st.cur)) + ": chamber " +
                  std::to_string(unsigned(cu)) + "->" +
                  std::to_string(unsigned(cv)) +
                  (bit(st.cur) ? " OPEN |" : " walled |") +
                  " board: - open . dry , o / * cursor | corridors " +
                  std::to_string(unsigned(gt_open_of(st.mask))) + "/34 | lit " +
                  std::to_string(unsigned(gt_reach(idom))) + "/12 | sealed" +
                  sealed + " | vault doors " +
                  std::to_string(unsigned(gt_guards(idom, gt_vault))) + "/3");
  gt_pad(out, std::string(" note: ") + st.msg);
  if (st.pane) {
    std::string t = " pane: idoms ";
    for (uintlen_t v{}; v < gt_nodes; ++v)
      t += idom[size_t(v)] == uintlen_t(-1)
               ? std::string("- ")
               : std::to_string(unsigned(idom[size_t(v)])) + " ";
    gt_pad(out, t + "( dominators )");
  } else
    gt_pad(out, " the law: every keep-to-vault road crosses the idom chain .");
  if (o == 'W')
    gt_pad(out, " THREE DOORS HOLD -- the vault is a keep behind the keep");
  else if (o == 'L')
    gt_pad(out, " THE VAULT IS SEALED -- no road from the keep");
  else
    gt_pad(out, " keep digging -- the drill re-runs .");
  gt_pad(out, gt_digest_of(st.cur, gt_open_of(st.mask), gt_reach(idom),
                           gt_guards(idom, gt_vault), o));
  while (out.size() < gt_frame_bytes)
    gt_pad(out, "");
  out.resize(gt_frame_bytes);
}
inline bool gt_audit_frames(const std::string &frames, uintlen_t expect,
                            const char *&why) noexcept {
  why = "";
  if (frames.size() % gt_frame_bytes ||
      frames.size() / gt_frame_bytes != expect) {
    why = "the stream is not the expected count of whole 1951-byte frames";
    return false;
  }
  for (uintlen_t f{}; f < expect; ++f) {
    const std::string one = frames.substr(f * gt_frame_bytes, gt_frame_bytes);
    if (one.compare(0, 7, "\x1b[2J\x1b[H")) {
      why = "a broken frame lead";
      return false;
    }
    for (uintlen_t p = 7; p < one.size(); ++p) {
      const uintlen_t b = uintlen_t(static_cast<unsigned char>(one[size_t(p)]));
      if (b == 0x1bu || (b < 0x20u && b != uintlen_t('\n')) ||
          ((p - 7) % 81 == 80 && b != uintlen_t('\n'))) {
        why = "a stray escape , control byte , or ragged line";
        return false;
      }
    }
  }
  return true;
}
inline std::string gt_last_digest(const std::string &frames) noexcept {
  if (frames.size() < gt_frame_bytes)
    return "";
  const std::string last =
      frames.substr(frames.size() - gt_frame_bytes, gt_frame_bytes);
  const uintlen_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  std::string out = last.substr(hit, last.find('\n', hit) - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}
inline uint64_t gt_next(uint64_t &s) noexcept {
  s = s * 6364136223846793005ULL + 1442695040888963407ULL;
  uint64_t z = (s ^ (s >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  return z ^ (z >> 31);
}
} // namespace gatehall_detail

// the app face : the closure 's captures ARE the keep state .
inline tui_app_t make_gatehall_app() noexcept {
  gatehall_detail::gt_state_t st{};
  gatehall_detail::gt_load(st);
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      gatehall_detail::gt_apply_key(st, key);
    ++st.tick;
    gatehall_detail::gt_render(st, io);
    if (st.quit) {
      const std::string bye = "GATEHOLD closed -- the keep rests";
      io.replace(
          uintlen_t(7), 80,
          std::string(80, ' ').replace((80 - bye.size()) / 2, bye.size(), bye));
      return false;
    }
    return true;
  };
  return app;
}
namespace gatehall_detail {
// THE INDEPENDENT MODEL : my own bitset dataflow dominators ( the
// classic iterative intersection ) -- no lib types , no lib calls .
inline uintlen_t gt_popcount(uint16_t x) noexcept {
  uintlen_t n{};
  while (x) {
    n += uintlen_t(x & 1u);
    x = uint16_t(x >> 1);
  }
  return n;
}
inline std::vector<uintlen_t> gt_oracle(uint64_t mask) noexcept {
  std::vector<std::vector<uintlen_t>> preds(gt_nodes);
  uintlen_t u{}, v{};
  for (uintlen_t i{}; i < gt_chans; ++i)
    if ((mask >> i) & uint64_t(1)) {
      gt_chan(i, u, v);
      preds[size_t(v)].push_back(u);
    }
  std::vector<uint8_t> reach(gt_nodes, 0);
  std::vector<uintlen_t> q;
  reach[gt_keep] = 1;
  q.push_back(gt_keep);
  for (uintlen_t head{}; head < q.size(); ++head)
    for (uintlen_t w{}; w < gt_nodes; ++w) {
      bool edge = false;
      for (uintlen_t p : preds[size_t(w)])
        edge = edge || p == q[head];
      if (edge && !reach[size_t(w)]) {
        reach[size_t(w)] = 1;
        q.push_back(w);
      }
    }
  uint16_t all = 0;
  for (uintlen_t w{}; w < gt_nodes; ++w)
    all = uint16_t(all | uint16_t(reach[size_t(w)] ? (1u << w) : 0u));
  std::vector<uint16_t> dom(gt_nodes, 0);
  for (uintlen_t w{}; w < gt_nodes; ++w)
    dom[size_t(w)] = reach[size_t(w)] ? all : uint16_t(0);
  dom[gt_keep] = uint16_t(1u << gt_keep);
  for (bool changed = true; changed;) {
    changed = false;
    for (uintlen_t w{}; w < gt_nodes; ++w) {
      if (!reach[size_t(w)] || w == gt_keep)
        continue;
      uint16_t nd = uint16_t(0xffffu);
      for (uintlen_t p : preds[size_t(w)])
        if (reach[size_t(p)])
          nd &= dom[size_t(p)];
      nd = uint16_t(nd | uint16_t(1u << w));
      if (nd != dom[size_t(w)]) {
        dom[size_t(w)] = nd;
        changed = true;
      }
    }
  }
  std::vector<uintlen_t> idom(gt_nodes, uintlen_t(-1));
  idom[gt_keep] = gt_keep;
  for (uintlen_t w{}; w < gt_nodes; ++w) {
    if (!reach[size_t(w)] || w == gt_keep)
      continue;
    uintlen_t best = gt_keep, bestsz = 0;
    for (uintlen_t x{}; x < gt_nodes; ++x)
      if (x != w && ((dom[size_t(w)] >> x) & 1u)) {
        const uintlen_t sz = gt_popcount(dom[size_t(x)]);
        if (sz > bestsz) {
          bestsz = sz;
          best = x;
        }
      }
    idom[size_t(w)] = best;
  }
  return idom;
}
inline void gt_model_step(uint64_t &mask, uintlen_t &cur, char key) noexcept {
  switch (key) {
  case 'h':
    cur = (cur + gt_chans - 1) % gt_chans;
    return;
  case 'l':
    cur = (cur + 1) % gt_chans;
    return;
  case 'j':
    cur = (cur + gt_chans - 6) % gt_chans;
    return;
  case 'k':
    cur = (cur + 6) % gt_chans;
    return;
  case 'd':
    mask |= uint64_t(1) << cur;
    return;
  case 'f':
    mask &= ~(uint64_t(1) << cur);
    return;
  case 'r':
    mask = gt_init_mask;
    cur = 0;
    return;
  default:
    return;
  }
}
inline std::string gt_model_digest(uint64_t mask, uintlen_t cur) noexcept {
  const std::vector<uintlen_t> idom = gt_oracle(mask);
  const char o =
      idom[gt_vault] == uintlen_t(-1)
          ? 'L'
          : (gt_guards(idom, gt_vault) == gt_goal && gt_reach(idom) == gt_nodes
                 ? 'W'
                 : 'p');
  return gt_digest_of(cur, gt_open_of(mask), gt_reach(idom),
                      gt_guards(idom, gt_vault), o);
}
inline int gt_fact(bool ok, const char *d, int &t, int &f) {
  ++t;
  if (ok) {
    std::printf("gatehall: %s ... PASS\n", d);
    return 0;
  }
  ++f;
  std::printf("gatehall: %s ... FAIL\n", d);
  return 1;
}
inline int run_gatehall_facts() noexcept {
  using namespace gatehall_detail;
  int total = 0, failed = 0;
  const std::vector<uintlen_t> spine =
      gt_price(uint64_t(1) << 0 | uint64_t(1) << 2 | uint64_t(1) << 5 |
               uint64_t(1) << 8 | uint64_t(1) << 21);
  gt_fact(spine[1] == 0 && spine[2] == 1 && spine[3] == 2 && spine[7] == 3 &&
              spine[11] == 7 && spine[4] == uintlen_t(-1) &&
              gt_guards(spine, 11) == 4 && gt_reach(spine) == 6,
          "the lone spine 0-1-2-3-7-11: four doors before the vault", total,
          failed);
  const std::vector<uintlen_t> diam =
      gt_price(uint64_t(1) << 0 | uint64_t(1) << 1 | uint64_t(1) << 3 |
               uint64_t(1) << 10);
  gt_fact(diam[1] == 0 && diam[4] == 0 && diam[5] == 0 &&
              gt_guards(diam, 5) == 0 && gt_reach(diam) == 4,
          "the diamond 0-{1,4}-5: two roads leave chamber 5 doorless", total,
          failed);
  const std::vector<uintlen_t> by =
      gt_price(uint64_t(1) << 0 | uint64_t(1) << 1 | uint64_t(1) << 2 |
               uint64_t(1) << 6 | uint64_t(1) << 10 | uint64_t(1) << 13 |
               uint64_t(1) << 18);
  gt_fact(by[6] == 0 && by[10] == 6 && gt_guards(by, 10) == 1 && by[2] == 1 &&
              by[5] == 4,
          "the bypass: 2->6 and 5->6 merge at 6 , only 6 guards 10", total,
          failed);
  std::vector<std::vector<uintlen_t>> rows(gt_nodes);
  uintlen_t u{}, v{};
  const uintlen_t spine_idx[5] = {0, 2, 5, 8, 21};
  for (uintlen_t i : spine_idx) {
    gt_chan(i, u, v);
    rows[size_t(u)].push_back(v);
  }
  traversal_result_t<version_t{}> forest = make_basic_forest<version_t{}>(rows);
  const std::vector<uintlen_t> pdom =
      calculate_post_dominators_from_exit<version_t{}>(uintlen_t(11), forest,
                                                       forest.make_inv());
  gt_fact(
      pdom[7] == 11 && pdom[3] == 7 && pdom[2] == 3 && pdom[1] == 2 &&
          pdom[0] == 1 && pdom[4] == uintlen_t(-1),
      "the exit face: post-dominators from the vault walk the spine backwards",
      total, failed);
  const std::vector<uintlen_t> id0 = gt_price(gt_init_mask);
  gt_fact(
      id0[11] == 0 && gt_guards(id0, 11) == 0 && gt_reach(id0) == 10 &&
          id0[5] == uintlen_t(-1) && id0[6] == uintlen_t(-1),
      "the opening keep: two parallel roads , vault doorless , 5 and 6 sealed",
      total, failed);
  tui_app_t app = make_gatehall_app();
  std::string fr;
  tui_host_t::run_scripted(app, "f", 0, fr);
  gt_fact(gt_last_digest(fr) == "[D] k0 c9 r6 g4 op",
          "script f: filling 0->1 strands the upper road ( four doors )", total,
          failed);
  tui_host_t::run_scripted(app, "r", 0, fr);
  tui_host_t::run_scripted(app, "kd", 0, fr);
  gt_fact(gt_last_digest(fr) == "[D] k6 c11 r11 g0 op",
          "script kd: digging 2->6 lights chamber 6 but adds no door", total,
          failed);
  const uint64_t win = uint64_t(1) << 0 | uint64_t(1) << 1 | uint64_t(1) << 2 |
                       uint64_t(1) << 3 | uint64_t(1) << 5 | uint64_t(1) << 8 |
                       uint64_t(1) << 10 | uint64_t(1) << 11 |
                       uint64_t(1) << 13 | uint64_t(1) << 14 |
                       uint64_t(1) << 26 | uint64_t(1) << 29;
  gt_state_t st;
  st.mask = win;
  const std::vector<uintlen_t> idw = gt_price(win);
  std::string buf;
  gt_render(st, buf);
  gt_fact(idw[11] == 10 && idw[10] == 9 && idw[9] == 5 && idw[5] == 0 &&
              gt_guards(idw, 11) == 3 && gt_reach(idw) == 12 &&
              st.outcome() == 'W' &&
              buf.find("THREE DOORS HOLD") != std::string::npos,
          "THE WIN: the funnel 0-{1,4}-5-9-10-11 holds exactly three doors",
          total, failed);
  tui_app_t app2 = make_gatehall_app();
  tui_host_t::run_scripted(app2, "g", 0, fr);
  gt_fact(fr.find("pane: idoms") != std::string::npos &&
              gt_last_digest(fr) == "[D] k0 c10 r10 g0 op",
          "a single 'g' lifts the idom pane ( the kernel 's own chain )", total,
          failed);
  tui_app_t a2 = make_gatehall_app(), a3 = make_gatehall_app();
  std::string fa, fb;
  tui_host_t::run_scripted(a2, "lkdgfrhlh.", 4, fa);
  tui_host_t::run_scripted(a3, "lkdgfrhlh.", 4, fb);
  const char *why = "";
  gt_fact(fa == fb && gt_audit_frames(fa, 14, why),
          "the 10-key play twice: byte-identical , 14 frames audit clean",
          total, failed);
  tui_app_t app3 = make_gatehall_app();
  tui_host_t::run_scripted(app3, "lldd", 0, fr);
  tui_host_t::run_scripted(app3, "r", 0, fr);
  gt_fact(gt_last_digest(fr) == "[D] k0 c10 r10 g0 op",
          "'r' restores the opening keep after four keys", total, failed);
  tui_host_t host;
  tui_app_t a4 = make_gatehall_app();
  std::string cap;
  host.run_piped(a4, "lq", 30, cap);
  gt_fact(cap.size() >= gt_frame_bytes &&
              cap.find("GATEHOLD closed") != std::string::npos &&
              cap.substr(cap.size() - gt_frame_bytes)
                      .compare(0, 7, "\x1b[2J\x1b[H") == 0,
          "the piped face: the capture ends in the whole goodbye frame", total,
          failed);
  std::printf("gatehall facts: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}
// >= 500 deterministic seeded checks : the kernel idoms vs my own bitset
// dataflow oracle + the chain law over random corridor masks , and
// random key scripts replayed through the real app vs the model .
inline int run_gatehall_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  using namespace gatehall_detail;
  uint64_t state = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks = 0, fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 1000;
  for (uintlen_t round{}; round < rounds; ++round) {
    uint64_t mask{};
    for (uintlen_t i{}; i < gt_chans; ++i)
      if (gt_next(state) % 8 < 4)
        mask |= uint64_t(1) << i;
    const std::vector<uintlen_t> ki = gt_price(mask);
    const std::vector<uintlen_t> oi = gt_oracle(mask);
    ++checks;
    bool ok = true;
    for (uintlen_t v{}; v < gt_nodes && ok; ++v)
      ok = ki[size_t(v)] == oi[size_t(v)];
    for (uintlen_t v{}; v < gt_nodes && ok; ++v) {
      if (ki[size_t(v)] == uintlen_t(-1) || v == gt_keep)
        continue;
      uintlen_t d = ki[size_t(v)], steps{};
      while (d != gt_keep && d != uintlen_t(-1) && steps <= gt_nodes) {
        d = ki[size_t(d)];
        ++steps;
      }
      ok = steps <= gt_nodes && d == gt_keep;
    }
    if (!ok)
      ++fails;
  }
  const std::string key_bag = "hjkl dfrg.";
  for (uintlen_t round{}; round < 200; ++round) {
    uint64_t mask = gt_init_mask;
    uintlen_t cur{};
    std::string script;
    const uintlen_t len = uintlen_t(6 + gt_next(state) % 25);
    for (uintlen_t idx{}; idx < len; ++idx)
      script += key_bag[size_t(gt_next(state) % key_bag.size())];
    tui_app_t app = make_gatehall_app();
    std::string fr;
    tui_host_t::run_scripted(app, script, 3, fr);
    for (char k : script)
      gt_model_step(mask, cur, k);
    ++checks;
    if (gt_last_digest(fr) != gt_model_digest(mask, cur))
      ++fails;
    const char *why = "";
    ++checks;
    if (!gt_audit_frames(fr, uintlen_t(script.size() + 3), why))
      ++fails;
  }
  std::printf("gatehall self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(fails);
}
} // namespace gatehall_detail
inline int run_gatehall() noexcept {
  return gatehall_detail::run_gatehall_facts() |
         gatehall_detail::run_gatehall_selffuzz(600, 0x67617465316fULL);
}
} // namespace mjz::graph_ns::test_ns
// THE NORMALIZED MAIN : the cmake wrapper ( tus/<slug>.cpp ) calls this face .
namespace mjz::graph_ns::test_ns {
inline int
run_test_graph_users_tui_idea_comp_agent_c_usage_gatehall(int argc,
                                                          char **argv) {
  (void)argc;
  (void)argv;
  return gatehall_detail::run_gatehall_facts();
}
} // namespace mjz::graph_ns::test_ns
#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_c_gatehall_FILE_
