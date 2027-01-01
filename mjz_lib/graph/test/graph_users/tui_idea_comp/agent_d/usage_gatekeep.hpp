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
// usage_gatekeep.hpp -- AGENT D / project 3 : GATEKEEP , the vault survey .
// twelve rooms ( 3x4 ) , the GATE at 00 , the VAULT at 11 ; the surveyor
// digs corridors east ( x ) , south ( z ) and back west ( b ) . EVERY step
// re-runs the lib dominators ( calculate_dominators_from_entry ) over the
// live CSR : the vault 's GATES are the rooms on EVERY path gate->vault ;
// the commission : all rooms reachable , vault behind the target 's gates .
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_d_gatekeep_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_d_gatekeep_FILE_
#include "../../../../dom_dominators.hpp"
#include "../../../tui_host.hpp"
#include <cstdio>
#include <string>
#include <vector>

namespace mjz::graph_ns::test_ns {
namespace gatekeep_detail {

using namespace mjz;
using namespace mjz::graph_ns;

using gk_rows_t = std::vector<std::vector<uintlen_t>>;
inline constexpr uintlen_t gk_rooms = 12; // 3 rows x 4 cols , k = row*4+col
inline constexpr uintlen_t gk_vault = 11, gk_npos = uintlen_t(-1);
inline constexpr uintlen_t gk_frame_bytes = uintlen_t(7 + 24 * 81);

// the live CSR from the three corridor masks ( bit k = room k digs it )
inline gk_rows_t gk_rows(uint16_t ge, uint16_t gs, uint16_t gw) noexcept {
  gk_rows_t rows(gk_rooms);
  for (uintlen_t k{}; k < gk_rooms; ++k) {
    if (((ge >> k) & 1u) && (k % 4) != 3)
      rows[size_t(k)].push_back(k + 1);
    if (((gs >> k) & 1u) && (k / 4) != 2)
      rows[size_t(k)].push_back(k + 4);
    if (((gw >> k) & 1u) && (k % 4) != 0)
      rows[size_t(k)].push_back(k - 1);
  }
  return rows;
}
// THE LIVE KERNEL : the fresh dominators from the gate over the live halls .
inline std::vector<uintlen_t> gk_kernel(uint16_t ge, uint16_t gs,
                                        uint16_t gw) noexcept {
  const traversal_result_t<version_t{}> forest =
      make_basic_forest<version_t{}>(gk_rows(ge, gs, gw));
  return calculate_dominators_from_entry<version_t{}>(uintlen_t(0), forest,
                                                      forest.make_inv());
}
inline std::string gk_two(uintlen_t v) noexcept {
  return v == gk_npos ? std::string("..")
                      : std::string(1, char('0' + v / 10)) + char('0' + v % 10);
}
inline std::string gk_idom_str(const std::vector<uintlen_t> &idoms) noexcept {
  std::string out;
  for (uintlen_t u{}; u < idoms.size(); ++u)
    out += idoms[size_t(u)] == gk_npos
               ? '.'
               : char(idoms[size_t(u)] < 10 ? '0' + idoms[size_t(u)]
                                            : 'A' + idoms[size_t(u)] - 10);
  return out;
}
// the derived board : the kernel 's answers + the vault 's gate count
struct gk_view_t {
  std::vector<uintlen_t> idoms{};
  uintlen_t gates{}, unreach{};
  char outcome{'p'};
};
inline gk_view_t gk_view(uint16_t ge, uint16_t gs, uint16_t gw,
                         uintlen_t target) noexcept {
  gk_view_t v{};
  v.idoms = gk_kernel(ge, gs, gw);
  if (v.idoms[gk_vault] != gk_npos)
    for (uintlen_t at = gk_vault; v.idoms[size_t(at)] != at;
         at = v.idoms[size_t(at)])
      ++v.gates;
  for (uintlen_t k{}; k < gk_rooms; ++k)
    if (v.idoms[size_t(k)] == gk_npos)
      ++v.unreach;
  v.outcome = (v.unreach == 0 && v.gates == target) ? 'W' : 'p';
  return v;
}
struct gk_state_t {
  uintlen_t cur{}, target{3}, tick{};
  bool quit{false};
  uint16_t ge{}, gs{}, gw{};
  std::string msg{"dig the halls -- every room must hang off the gate"};
};
inline void gk_apply_key(gk_state_t &st, char key) noexcept {
  const uint16_t bit = uint16_t(1u << st.cur);
  const std::string room = std::to_string(unsigned(st.cur));
  switch (key) {
  case 'h':
    if (st.cur % 4)
      --st.cur;
    else
      st.msg = "the surveyor already stands at the west wall";
    return;
  case 'l':
    if (st.cur % 4 != 3)
      ++st.cur;
    else
      st.msg = "the surveyor already stands at the east wall";
    return;
  case 'k':
    if (st.cur >= 4)
      st.cur -= 4;
    else
      st.msg = "the surveyor already stands at the north wall";
    return;
  case 'j':
    if (st.cur + 4 < gk_rooms)
      st.cur += 4;
    else
      st.msg = "the surveyor already stands at the south wall";
    return;
  case 'x':
    if (st.cur % 4 != 3) {
      st.ge = uint16_t(st.ge ^ bit);
      st.msg = "corridor " + room + "->" +
               std::to_string(unsigned(st.cur + 1)) +
               (((st.ge & bit) != 0u) ? " dug" : " filled");
    } else
      st.msg = "no corridor digs off the east wall";
    return;
  case 'z':
    if (st.cur / 4 != 2) {
      st.gs = uint16_t(st.gs ^ bit);
      st.msg = "corridor " + room + "->" +
               std::to_string(unsigned(st.cur + 4)) +
               (((st.gs & bit) != 0u) ? " dug" : " filled");
    } else
      st.msg = "no corridor digs off the south wall";
    return;
  case 'b':
    if (st.cur % 4 != 0) {
      st.gw = uint16_t(st.gw ^ bit);
      st.msg = "corridor " + room + "->" +
               std::to_string(unsigned(st.cur - 1)) +
               (((st.gw & bit) != 0u) ? " dug" : " filled");
    } else
      st.msg = "no corridor digs off the west wall";
    return;
  case 'g':
    st.target = st.target >= 5 ? 1 : st.target + 1;
    st.msg = "the commission turns to " + std::to_string(unsigned(st.target)) +
             " gates";
    return;
  case 'r':
    st = gk_state_t{};
    return;
  case 'q':
    st.quit = true;
    return;
  default:
    st.msg = std::string("the key '") + key +
             "' is not on the bench -- try hjkl xzb g r q";
    return;
  }
}
inline void gk_pad(std::string &out, const std::string &text) noexcept {
  std::string line = text;
  for (char &c : line)
    if (c < 32 || c > 126)
      c = '.';
  if (line.size() > 80)
    line.resize(80);
  line.append(80 - line.size(), ' ');
  out += line;
  out += '\n';
}
inline void gk_render(const gk_state_t &st, std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const char pulse[4] = {'|', '/', '-', '\\'};
  const gk_view_t v = gk_view(st.ge, st.gs, st.gw, st.target);
  std::string title = "GATEKEEP -- the vault survey ";
  title += pulse[st.tick % 4];
  gk_pad(out, std::string(80, ' ').replace((80 - title.size()) / 2,
                                           title.size(), title));
  gk_pad(out, "");
  gk_pad(
      out,
      " keys: h/j/k/l cursor x dig e z dig s b dig w g target r reset q quit");
  for (uintlen_t r{}; r < 3; ++r) { // the castle , three rows of four
    std::string line(80, ' ');
    for (uintlen_t c{}; c < 4; ++c) {
      const uintlen_t k = r * 4 + c;
      line.replace(size_t(7 + c * 16), 7,
                   (st.cur == k ? "[" : " ") + gk_two(k) + ':' +
                       gk_two(v.idoms[size_t(k)]) + (st.cur == k ? "]" : " "));
      if (c + 1 < 4) {
        const bool e = ((st.ge >> k) & 1u) != 0u,
                   w = ((st.gw >> (k + 1)) & 1u) != 0u;
        line.replace(size_t(7 + c * 16 + 9), 2,
                     std::string(1, e ? '>' : '.') + (w ? '<' : '.'));
      }
    }
    gk_pad(out, line);
    if (r + 1 < 3) {
      std::string gap(80, ' ');
      for (uintlen_t c{}; c < 4; ++c)
        gap[size_t(7 + c * 16 + 2)] = ((st.gs >> (r * 4 + c)) & 1u) ? '|' : '.';
      gk_pad(out, gap);
    }
  }
  gk_pad(out,
         " rooms nn:ii ( the room : its immediate dominator , .. cut off )");
  gk_pad(out, " cursor " + std::to_string(unsigned(st.cur)) + " | gates " +
                  std::to_string(unsigned(v.gates)) + " | target " +
                  std::to_string(unsigned(st.target)) + " | cut off " +
                  std::to_string(unsigned(v.unreach)));
  gk_pad(out,
         " the kernel: calculate_dominators_from_entry ( dom_dominators.hpp )");
  gk_pad(out, " the commission: every room reachable , the vault behind the "
              "target 's gates");
  if (v.outcome == 'W')
    gk_pad(out, " THE SURVEY HOLDS -- every room hangs off the gate , the "
                "gates sit right");
  else
    gk_pad(out, std::string(" note: ") + st.msg);
  gk_pad(out, std::string("[D] c") + std::to_string(unsigned(st.cur)) + " g" +
                  std::to_string(unsigned(v.gates)) + " u" +
                  std::to_string(unsigned(v.unreach)) + " t" +
                  std::to_string(unsigned(st.target)) + " i " +
                  gk_idom_str(v.idoms) + " o" + std::string(1, v.outcome));
  while (out.size() < gk_frame_bytes)
    gk_pad(out, "");
  out.resize(gk_frame_bytes);
}
inline bool gk_audit_frames(const std::string &frames, uintlen_t expect_count,
                            const char *&why) noexcept {
  why = "";
  if (frames.size() % gk_frame_bytes != 0) {
    why = "not whole 1951-byte frames";
    return false;
  }
  if (frames.size() / gk_frame_bytes != expect_count) {
    why = "frame count mismatch";
    return false;
  }
  for (uintlen_t frame{}; frame < expect_count; ++frame) {
    const std::string one =
        frames.substr(frame * gk_frame_bytes, gk_frame_bytes);
    if (one.compare(0, 7, "\x1b[2J\x1b[H") != 0) {
      why = "a frame misses the clear-screen lead";
      return false;
    }
    for (uintlen_t pass = 7; pass < one.size(); ++pass) {
      const uintlen_t byte = uintlen_t(static_cast<unsigned char>(one[pass]));
      if (byte == 0x1bu) {
        why = "a stray escape inside a frame";
        return false;
      }
      if (byte < 0x20u && byte != uintlen_t('\n')) {
        why = "a control byte inside a frame";
        return false;
      }
    }
    for (uintlen_t row{}; row < 24; ++row)
      if (one[uintlen_t(7) + row * 81 + 80] != '\n') {
        why = "a line is not 80 columns";
        return false;
      }
  }
  return true;
}
inline std::string gk_last_digest(const std::string &frames) noexcept {
  if (frames.size() < gk_frame_bytes)
    return "";
  const std::string last =
      frames.substr(frames.size() - gk_frame_bytes, gk_frame_bytes);
  const uintlen_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  std::string out = last.substr(hit, last.find('\n', hit) - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}
inline uint64_t gk_next(uint64_t &state) noexcept {
  constexpr uint64_t mul = 6364136223846793005ULL, add = 1442695040888963407ULL;
  state = state * mul + add;
  uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  return z ^ (z >> 31);
}
// the author 's own cooper-harvey-kennedy dominators ( the independent
// oracle ) over plain rows from entry 0 ( -1 = unreachable ) .
inline void gk_post_dfs(uintlen_t u, const gk_rows_t &rows,
                        std::vector<uint8_t> &seen,
                        std::vector<uintlen_t> &post,
                        uintlen_t &timer) noexcept {
  seen[size_t(u)] = 1;
  for (uintlen_t to : rows[size_t(u)])
    if (!seen[size_t(to)])
      gk_post_dfs(to, rows, seen, post, timer);
  post[size_t(u)] = timer++;
}
inline std::vector<int64_t> gk_own(const gk_rows_t &rows) noexcept {
  const uintlen_t n = uintlen_t(rows.size());
  std::vector<uint8_t> seen(size_t(n), 0);
  std::vector<uintlen_t> post(size_t(n), 0);
  uintlen_t timer{};
  gk_post_dfs(0, rows, seen, post, timer);
  std::vector<uintlen_t> rpo; // reverse postorder , no sort needed at n<=12
  for (uintlen_t t = timer; t-- > 0;)
    for (uintlen_t u{}; u < n; ++u)
      if (seen[size_t(u)] && post[size_t(u)] == t)
        rpo.push_back(u);
  std::vector<std::vector<uintlen_t>> preds{size_t(n)};
  for (uintlen_t u{}; u < n; ++u)
    for (uintlen_t t : rows[size_t(u)])
      preds[size_t(t)].push_back(u);
  std::vector<int64_t> idom(size_t(n), -1);
  idom[0] = 0;
  const auto meet = [&](uintlen_t a, uintlen_t b) noexcept -> uintlen_t {
    while (a != b) {
      while (post[size_t(a)] < post[size_t(b)])
        a = uintlen_t(idom[size_t(a)]);
      while (post[size_t(b)] < post[size_t(a)])
        b = uintlen_t(idom[size_t(b)]);
    }
    return a;
  };
  for (bool changed = true; changed;) {
    changed = false;
    for (uintlen_t v : rpo) {
      if (v == 0)
        continue;
      int64_t nd = -1;
      for (uintlen_t p : preds[size_t(v)])
        if (idom[size_t(p)] >= 0)
          nd = nd < 0 ? int64_t(p) : int64_t(meet(p, uintlen_t(nd)));
      if (nd >= 0 && idom[size_t(v)] != nd) {
        idom[size_t(v)] = nd;
        changed = true;
      }
    }
  }
  return idom;
}
// THE INDEPENDENT MODEL : the board re-derived with the author 's own
// dominators ( no lib types , no lib calls ) .
struct gk_model_t {
  uintlen_t cur{}, target{3};
  uint16_t ge{}, gs{}, gw{};
  void step(char key) noexcept {
    switch (key) {
    case 'h':
      if (cur % 4)
        --cur;
      return;
    case 'l':
      if (cur % 4 != 3)
        ++cur;
      return;
    case 'k':
      if (cur >= 4)
        cur -= 4;
      return;
    case 'j':
      if (cur + 4 < gk_rooms)
        cur += 4;
      return;
    case 'x':
      if (cur % 4 != 3)
        ge = uint16_t(ge ^ uint16_t(1u << cur));
      return;
    case 'z':
      if (cur / 4 != 2)
        gs = uint16_t(gs ^ uint16_t(1u << cur));
      return;
    case 'b':
      if (cur % 4 != 0)
        gw = uint16_t(gw ^ uint16_t(1u << cur));
      return;
    case 'g':
      target = target >= 5 ? 1 : target + 1;
      return;
    case 'r':
      *this = gk_model_t{};
      return;
    default:
      return; // q carries no board state
    }
  }
  std::string digest() const noexcept {
    const std::vector<int64_t> idom = gk_own(gk_rows(ge, gs, gw));
    std::vector<uintlen_t> uids;
    for (int64_t x : idom)
      uids.push_back(x < 0 ? gk_npos : uintlen_t(x));
    uintlen_t gates{}, unreach{};
    for (uintlen_t k{}; k < gk_rooms; ++k)
      if (idom[size_t(k)] < 0)
        ++unreach;
    if (idom[gk_vault] >= 0)
      for (uintlen_t at = gk_vault; idom[size_t(at)] != int64_t(at);
           at = uintlen_t(idom[size_t(at)]))
        ++gates;
    const char outcome = (unreach == 0 && gates == target) ? 'W' : 'p';
    return std::string("[D] c") + std::to_string(unsigned(cur)) + " g" +
           std::to_string(unsigned(gates)) + " u" +
           std::to_string(unsigned(unreach)) + " t" +
           std::to_string(unsigned(target)) + " i " + gk_idom_str(uids) + " o" +
           std::string(1, outcome);
  }
};
// the kernel probe : the fresh dominators over hand rows ( '.' cut off ) .
inline std::string gk_probe(const gk_rows_t &rows) noexcept {
  const traversal_result_t<version_t{}> forest =
      make_basic_forest<version_t{}>(rows);
  return gk_idom_str(calculate_dominators_from_entry<version_t{}>(
      uintlen_t(0), forest, forest.make_inv()));
}
} // namespace gatekeep_detail
// the app face : the closure 's captures ARE the board .
inline tui_app_t make_gatekeep_app() noexcept {
  gatekeep_detail::gk_state_t st{};
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      gatekeep_detail::gk_apply_key(st, key);
    ++st.tick;
    gatekeep_detail::gk_render(st, io);
    if (st.quit) {
      const std::string bye = "GATEKEEP closed -- the survey is filed";
      io.replace(
          uintlen_t(7), 80,
          std::string(80, ' ').replace((80 - bye.size()) / 2, bye.size(), bye));
      return false;
    }
    return true;
  };
  return app;
}
namespace gatekeep_detail {
inline std::string gk_play(const std::string &keys, uintlen_t settle) noexcept {
  tui_app_t app = make_gatekeep_app();
  std::string frames;
  tui_host_t::run_scripted(app, keys, settle, frames);
  return frames;
}
inline int gk_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  if (!ok)
    ++failed;
  std::printf("gatekeep: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  return ok ? 0 : 1;
}
inline int run_gatekeep_facts() noexcept {
  using namespace gatekeep_detail;
  int total = 0, failed = 0;
  {
    gk_rows_t rows(4);
    rows[0].push_back(1);
    rows[1].push_back(2);
    rows[2].push_back(3);
    gk_fact(gk_probe(rows) == "0012",
            "the chain : each room hangs off the one before", total, failed);
  }
  {
    gk_rows_t rows(4);
    rows[0].push_back(1);
    rows[0].push_back(2);
    rows[1].push_back(3);
    rows[2].push_back(3);
    gk_fact(gk_probe(rows) == "0000",
            "the diamond : the split meets again at the gate", total, failed);
  }
  {
    gk_rows_t rows(5);
    rows[0].push_back(1);
    gk_fact(gk_probe(rows) == "00...",
            "the cut-off rooms sit at '.' ( no path from the gate )", total,
            failed);
  }
  {
    gk_rows_t rows(3);
    rows[0].push_back(1);
    rows[1].push_back(2);
    rows[2].push_back(1);
    gk_fact(gk_probe(rows) == "001",
            "the whirl 1-2 : every path to 2 runs through 1", total, failed);
  }
  {
    uint16_t ge{}, gs{};
    for (uintlen_t k{}; k < gk_rooms; ++k) {
      if (k % 4 != 3)
        ge = uint16_t(ge | uint16_t(1u << k));
      if (k / 4 != 2)
        gs = uint16_t(gs | uint16_t(1u << k));
    }
    const gk_view_t v = gk_view(ge, gs, 0, 1);
    gk_fact(
        v.gates == 1 && v.unreach == 0 &&
            gk_idom_str(v.idoms) == "001200004000" && v.outcome == 'W',
        "the full grid : the vault sits behind the one gate ( the gate room )",
        total, failed);
  }
  gk_fact(gk_last_digest(gk_play("xlxlxzjz", 0)) ==
              "[D] c6 g0 u6 t3 i 0012..2...6. op",
          "the deep chain script : the fork south leaves the vault dark", total,
          failed);
  gk_fact(gk_last_digest(gk_play("xzlxzlxzlzjzkhhhjzlzlzgg", 0)) ==
              "[D] c6 g5 u0 t5 i 001201234567 oW",
          "the win script : side rooms wired in , target five , W", total,
          failed);
  {
    const std::string fa = gk_play("xg.zbhrxg", 4),
                      fb = gk_play("xg.zbhrxg", 4);
    const char *why = "";
    gk_fact(fa == fb && gk_audit_frames(fa, 13, why),
            "the same script twice is byte-identical + the 13-frame audit",
            total, failed);
  }
  gk_fact(gk_last_digest(gk_play("xzx.r", 0)) ==
                  "[D] c0 g0 u11 t3 i 0........... op" &&
              gk_last_digest(gk_play("xzx.", 0)) !=
                  "[D] c0 g0 u11 t3 i 0........... op",
          "'r' restores the bare keep after four digs", total, failed);
  {
    tui_host_t host;
    tui_app_t app = make_gatekeep_app();
    std::string capture;
    std::string frames;
    host.run_piped(app, "lq", 30, capture);
    gk_fact(capture.size() >= gk_frame_bytes &&
                capture.substr(capture.size() - gk_frame_bytes)
                        .compare(0, 7, "\x1b[2J\x1b[H") == 0 &&
                capture.find("GATEKEEP closed") != std::string::npos,
            "the piped capture ends in the whole GATEKEEP goodbye frame", total,
            failed);
    tui_app_t app2 =
        make_gatekeep_app(); // a FRESH app : the piped one already quit
    gk_fact(
        tui_host_t::run_scripted(app2, "lq", 0, frames) == 1,
        "'q' quits on the second step of lq ( steps == 1 on the fresh app )",
        total, failed);
  }
  std::printf("gatekeep facts: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}
// >= 500 seeded checks : arm A random digraphs -- the kernel vs the author 's
// own dominators ; arm B random scripts vs the model + the frame audit .
inline int run_gatekeep_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  using namespace gatekeep_detail;
  uint64_t state = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks = 0, fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 700;
  for (uintlen_t round{}; round < rounds; ++round) {
    const uintlen_t n = 4 + uintlen_t(gk_next(state) % 7);
    gk_rows_t rows(n);
    for (uintlen_t u{}; u < n; ++u)
      for (uintlen_t a{}, arcs = uintlen_t(gk_next(state) % 4); a < arcs; ++a) {
        const uintlen_t v2 = uintlen_t(gk_next(state) % n);
        bool have = v2 == u;
        for (uintlen_t tt : rows[size_t(u)])
          have = have || tt == v2;
        if (!have)
          rows[size_t(u)].push_back(v2);
      }
    const traversal_result_t<version_t{}> forest =
        make_basic_forest<version_t{}>(rows);
    const std::vector<uintlen_t> idoms =
        calculate_dominators_from_entry<version_t{}>(uintlen_t(0), forest,
                                                     forest.make_inv());
    const std::vector<int64_t> oidom = gk_own(rows);
    ++checks;
    bool same = true;
    for (uintlen_t u{}; u < n; ++u)
      same = same && (idoms[size_t(u)] == gk_npos) == (oidom[size_t(u)] < 0) &&
             (oidom[size_t(u)] < 0 ||
              idoms[size_t(u)] == uintlen_t(oidom[size_t(u)]));
    if (!same)
      ++fails;
  }
  const std::string key_bag = "hjklxzbgry";
  for (uintlen_t round{}; round < 350; ++round) {
    gk_model_t model;
    std::string script;
    const uintlen_t len = uintlen_t(6 + gk_next(state) % 25);
    for (uintlen_t idx = 0; idx < len; ++idx)
      script += key_bag[uintlen_t(gk_next(state) % key_bag.size())];
    tui_app_t app = make_gatekeep_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 3, frames);
    for (char k : script)
      model.step(k);
    ++checks;
    if (gk_last_digest(frames) != model.digest())
      ++fails;
    const char *why = "";
    ++checks;
    if (!gk_audit_frames(frames, uintlen_t(script.size() + 3), why))
      ++fails;
  }
  std::printf("gatekeep self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(fails);
}
} // namespace gatekeep_detail
inline int run_gatekeep() noexcept {
  return gatekeep_detail::run_gatekeep_facts() |
         gatekeep_detail::run_gatekeep_selffuzz(700, 0x676174656b656573ULL);
}
} // namespace mjz::graph_ns::test_ns
// THE NORMALIZED MAIN : int run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv)
// with _ being / -- the cmake wrapper calls this face over the run entry .
namespace mjz::graph_ns::test_ns {
inline int
run_test_graph_users_tui_idea_comp_agent_d_usage_gatekeep(int argc,
                                                          char **argv) {
  (void)argc;
  (void)argv;
  return gatekeep_detail::run_gatekeep_facts();
}
} // namespace mjz::graph_ns::test_ns
#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_d_gatekeep_FILE_
