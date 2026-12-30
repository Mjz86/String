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
// usage_ghostwrite.hpp -- group_c / b2 : GHOSTWRITE , the scribes and the
// shades ( ssa_rename.hpp ) : six halls , one tracked word , locked reads +
// the conclave phi at b4 . every step rename_ssa re-answers every read .
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_buddy_comp_group_c_ghostwrite_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_buddy_comp_group_c_ghostwrite_FILE_
#include "../../../../ssa_rename.hpp"
#include "../../../tui_host.hpp"

namespace mjz::graph_ns::test_ns {
namespace ghostwrite_detail {
using namespace mjz;
using namespace mjz::graph_ns;
inline constexpr uintlen_t ghw_blocks = 6;
inline constexpr uintlen_t ghw_frame_bytes = uintlen_t(7 + 24 * 81);
inline constexpr uintlen_t ghw_none = uintlen_t(-1);
// the halls ( the fixed CFG ) + their hand-derived idoms : b0->b1 ; b1->b2 b3 ;
// b2->b4 ; b3->b4 ; b4->b1 b5 ( ids >= 6 = none )
inline constexpr uintlen_t ghw_succs[ghw_blocks][3] = {
    {1, 6, 6}, {2, 3, 6}, {4, 6, 6}, {4, 6, 6}, {1, 5, 6}, {6, 6, 6}};
inline constexpr uintlen_t ghw_idoms[ghw_blocks] = {0, 0, 1, 1, 1, 4};
// the fixed engine inputs : the forests + the succ->pred bijection + the dom
// forest .
struct ghw_cfg_t {
  traversal_result_t<version_t{}> succs{}, preds{}, domf{};
  std::vector<uintlen_t> bij{}, idoms{};
};
inline const ghw_cfg_t &ghw_cfg() noexcept {
  static const ghw_cfg_t cfg = [] {
    ghw_cfg_t c{};
    std::vector<std::vector<uintlen_t>> rows(ghw_blocks);
    for (uintlen_t u{}; u < ghw_blocks; ++u)
      for (uintlen_t j{}; j < 3; ++j)
        if (ghw_succs[u][j] < ghw_blocks)
          rows[u].push_back(ghw_succs[u][j]);
    c.succs = make_basic_forest<version_t{}>(rows);
    auto [preds, bij] = c.succs.make_normal_to_inverse_bij();
    c.preds = std::move(preds), c.bij = std::move(bij);
    c.idoms.assign(ghw_idoms, ghw_idoms + ghw_blocks);
    c.domf = make_forest_given_parents_includes<version_t{}>(
        c.idoms, [](uintlen_t p, uintlen_t ch) noexcept {
          return p != ch && p != ghw_none;
        });
    return c;
  }();
  return cfg;
}
struct ghw_slot_t {
  char kind;
  bool locked;
};
struct ghw_ledger_t {
  std::vector<ghw_slot_t> line[ghw_blocks]{};
  bool phi[ghw_blocks]{};
};
inline void ghw_open(ghw_ledger_t &led) noexcept {
  led = ghw_ledger_t{};
  for (uintlen_t b{2}; b < ghw_blocks; ++b)
    led.line[b].push_back({'r', true});
  led.line[4].push_back({'r', true});
  led.phi[4] = true;
}
// THE LIVE WALK : the fresh events + phis off the ledger , then the engine .
struct ghw_walk_t {
  uintlen_t ghosts{}, writes{}, pushes{}, pops{}, picked{ghw_none},
      phi_src0{ghw_none};
  uintlen_t phi_entry[ghw_blocks]{};
  std::vector<uintlen_t> reach{}, end_top{}, walk{}, slots[ghw_blocks]{};
};
inline ghw_walk_t ghw_walk(const ghw_ledger_t &led) noexcept {
  const ghw_cfg_t &c = ghw_cfg();
  std::vector<std::vector<std::array<uintlen_t, 4>>> events(ghw_blocks);
  std::vector<std::vector<uintlen_t>> phi_rows(ghw_blocks);
  uintlen_t source_count{}, write_count{};
  for (uintlen_t b{}; b < ghw_blocks; ++b) {
    if (led.phi[b])
      phi_rows[b].push_back(0);
    for (const ghw_slot_t &s :
         led.line[b]) { // the events ( source , var , reads , writes )
      events[b].push_back({source_count, 0, uintlen_t(s.kind == 'r'),
                           uintlen_t(s.kind == 'w')});
      write_count += s.kind == 'w' ? 1 : 0, ++source_count;
    }
  }
  const traversal_result_t<version_t{}> phis =
      make_basic_forest<version_t{}>(phi_rows);
  ghw_walk_t w{};
  w.reach.assign(source_count, ghw_none),
      w.end_top.assign(ghw_blocks, ghw_none);
  std::vector<uintlen_t> scratch{};
  rename_ssa<version_t{}>(
      scratch, 1, source_count, write_count, c.idoms, c.domf, c.succs, c.preds,
      c.bij, phis, events,
      /*set_phi_source*/
      [&](auto &&, uintlen_t, uintlen_t, uintlen_t b, uintlen_t r,
          uintlen_t) noexcept { w.phi_entry[b] = r; },
      /*set_phi_slot*/
      [&](auto &&, uintlen_t phi, auto &&, uintlen_t, uintlen_t r,
          uintlen_t) noexcept { w.slots[phi].push_back(r); },
      /*set_read_source*/
      [&](auto &&, uintlen_t src, uintlen_t, uintlen_t, uintlen_t r,
          uintlen_t) noexcept { w.reach[src] = r; },
      /*set_write_source*/
      [&](auto &&, uintlen_t, uintlen_t, uintlen_t, uintlen_t) noexcept {
        ++w.writes;
      },
      /*observe_node_event_begin_view*/ [](auto &&...) noexcept {},
      /*observe_node_event_end_view*/ [](auto &&...) noexcept {},
      /*observe_edge_view*/ [](auto &&...) noexcept {},
      /*start_block*/
      [&](auto &&, uintlen_t b) noexcept { w.walk.push_back(b); },
      /*children_block*/ [](auto &&...) noexcept {},
      /*end_block*/
      [&](auto &&view, uintlen_t b) noexcept {
        w.end_top[b] = view[uintlen_t(0)];
      },
      /*push_log*/ [&](auto &&...) noexcept { ++w.pushes; },
      /*pop_log*/ [&](auto &&...) noexcept { ++w.pops; });
  w.ghosts = for_each_maybe_uninitialized_read<version_t{}>(
      scratch, 1, source_count, write_count, c.idoms, c.domf, c.succs, c.preds,
      c.bij, phis, events,
      [](uintlen_t, uintlen_t, uintlen_t, uintlen_t) noexcept {},
      [](uintlen_t, bi_edge_id_t<version_t{}>, uintlen_t, uintlen_t) noexcept {
      },
      [](uintlen_t, uintlen_t, uintlen_t) noexcept {});
  if (phis.edge_count())
    w.picked = calculate_trivial_phi_picked<version_t{}>(
        w.slots[0], w.phi_src0 = source_count);
  return w;
}
struct ghw_state_t {
  ghw_ledger_t led{};
  uintlen_t block{1}, slot{}, tick{};
  bool quit{};
  std::string msg{"seal the shades -- a quill at the fork holds all"};
};
inline void ghw_apply_key(ghw_state_t &st, char key) noexcept {
  auto &line = st.led.line[st.block];
  switch (key) {
  case 'h':
  case 'l':
    if ((key == 'h' && st.slot) || (key == 'l' && st.slot < line.size()))
      st.slot = uintlen_t(int(st.slot) + (key == 'l' ? 1 : -1));
    else
      st.msg = "the line 's end";
    return;
  case 'j':
  case 'k': {
    const int d = key == 'j' ? 1 : -1;
    if ((d < 0 && st.block) || (d > 0 && st.block + 1 < ghw_blocks)) {
      st.block = uintlen_t(int(st.block) + d);
      st.slot = std::min(st.slot, uintlen_t(st.led.line[st.block].size()));
      st.msg = "you walk the halls";
    } else
      st.msg = "the court 's edge";
    return;
  }
  case 'w':
  case 'e':
    line.insert(line.begin() + intlen_t(st.slot),
                {char(key == 'w' ? 'w' : 'r'), false});
    ++st.slot;
    st.msg =
        key == 'w' ? "a quill writes the word" : "a new read begs the word";
    return;
  case 'x':
    if (st.slot < line.size() && !line[st.slot].locked) {
      line.erase(line.begin() + intlen_t(st.slot));
      st.msg = "the line is struck";
    } else
      st.msg = st.slot < line.size() ? "the court 's line stands"
                                     : "nothing to strike";
    return;
  case 'p':
    if (st.block == 4)
      st.msg = "the conclave 's phi is the court 's own";
    else {
      st.led.phi[st.block] = !st.led.phi[st.block];
      st.msg =
          st.led.phi[st.block] ? "a phi is seated" : "the phi is dismissed";
    }
    return;
  case 'r':
    st = ghw_state_t{}, ghw_open(st.led);
    return;
  case 'q':
    st.quit = true;
    return;
  default:
    st.msg = std::string("the key '") + key + "' is not in the scriptorium";
    return;
  }
}
inline void ghw_pad(std::string &out, const std::string &text) noexcept {
  std::string line = text;
  for (char &ch : line)
    if (ch < 32 || ch > 126)
      ch = '.';
  if (line.size() > 80)
    line.resize(80);
  (out += line.append(80 - line.size(), ' ')) += '\n';
}
inline char ghw_pick_char(uintlen_t p) noexcept {
  return char(p == ghw_none ? '-' : p < 10 ? '0' + p : 'a' + p - 10);
}
inline void ghw_render(const ghw_state_t &st, std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const ghw_walk_t w = ghw_walk(st.led);
  uintlen_t reads{}, quills{}, phis{};
  for (uintlen_t b{}; b < ghw_blocks; ++b) {
    phis += st.led.phi[b] ? 1 : 0;
    for (const ghw_slot_t &s : st.led.line[b])
      reads += s.kind == 'r' ? 1 : 0,
          quills += (s.kind == 'w' && !s.locked) ? 1 : 0;
  }
  char b[96];
  ghw_pad(out, std::string(80, ' ').replace(
                   19, 41, "GHOSTWRITE -- the scribes and the shades"));
  ghw_pad(out, "");
  ghw_pad(
      out,
      " keys: h/l line j/k hall w quill e read x strike p phi r reset q quit");
  ghw_pad(out, " the halls: b0->b1 ; b1->b2 b3 ( the fork ) ; b2 b3->b4 ( the "
               "join ) ; b4->b1 b5");
  for (uintlen_t b{}; b < ghw_blocks; ++b) { // the ledger
    std::string row = " b";
    row += char('0' + b), row += st.led.phi[b] ? " P: " : "   ";
    for (uintlen_t i{}; i < st.led.line[b].size(); ++i) {
      const ghw_slot_t s = st.led.line[b][size_t(i)];
      const char ch = char(s.locked ? s.kind - 32 : s.kind);
      if (b == st.block && i == st.slot) {
        row += '[', row += ch, row += ']';
      } else
        row += ' ', row += ch, row += ' ';
    }
    if (b == st.block && st.slot == st.led.line[b].size())
      row += "[]";
    ghw_pad(out, row);
  }
  ghw_pad(out, " R/W the court 's locked lines , r/w yours , P a seated phi , "
               "[] the cursor");
  std::snprintf(b, sizeof b,
                " ghosts %u | reads %u | quills %u | phis %u | pushes %u",
                unsigned(w.ghosts), unsigned(reads), unsigned(quills),
                unsigned(phis), unsigned(w.pushes));
  ghw_pad(out, b);
  ghw_pad(out, " the shade law: a read is a ghost when no def rides its "
               "dominator path .");
  if (w.ghosts == 0)
    ghw_pad(out, " THE LEDGER IS SEALED -- every read reaches a living def");
  else
    ghw_pad(out, " note: " + st.msg);
  std::snprintf(b, sizeof b, "[D] c%u s%u g%u R%u q%u P%u X%c o%c t%u",
                unsigned(st.block), unsigned(st.slot), unsigned(w.ghosts),
                unsigned(reads), unsigned(quills), unsigned(phis),
                ghw_pick_char(w.picked), w.ghosts ? 'p' : 'W',
                unsigned(st.tick));
  ghw_pad(out, b);
  while (out.size() < ghw_frame_bytes)
    ghw_pad(out, "");
  out.resize(ghw_frame_bytes);
}
inline std::string ghw_last_digest(const std::string &frames) noexcept {
  if (frames.size() < ghw_frame_bytes)
    return "";
  const std::string last =
      frames.substr(frames.size() - ghw_frame_bytes, ghw_frame_bytes);
  const uintlen_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  std::string out = last.substr(hit, last.find('\n', hit) - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}
inline uint64_t ghw_next(uint64_t &state) noexcept {
  state = state * 6364136223846793005ULL + 1442695040888963407ULL;
  uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  return z ^ (z >> 31);
}
} // namespace ghostwrite_detail
// the app face : the closure 's captures ARE the ledger state .
inline tui_app_t make_ghostwrite_app() noexcept {
  ghostwrite_detail::ghw_state_t st{};
  ghostwrite_detail::ghw_open(st.led);
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      ghostwrite_detail::ghw_apply_key(st, key);
    ++st.tick, ghostwrite_detail::ghw_render(st, io);
    if (st.quit) {
      io.replace(uintlen_t(7), 80,
                 std::string(80, ' ').replace(31, 18, "GHOSTWRITE closed"));
      return false;
    }
    return true;
  };
  return app;
}
namespace ghostwrite_detail {
inline int ghw_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total, failed += ok ? 0 : 1;
  std::printf("ghostwrite: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  return ok ? 0 : 1;
}
inline void ghw_pin(const char *desc, const char *script, uintlen_t settle,
                    const char *want, const char *needle, int &total,
                    int &failed) {
  tui_app_t app = make_ghostwrite_app();
  std::string frames;
  const std::string scr = script;
  tui_host_t::run_scripted(app, scr, settle, frames);
  bool ok = frames.size() == (scr.size() + settle) * ghw_frame_bytes &&
            ghw_last_digest(frames) == want &&
            (!needle || frames.find(needle) != std::string::npos);
  for (uintlen_t f = 0; ok && f < scr.size() + settle; ++f) {
    const std::string one = frames.substr(f * ghw_frame_bytes, ghw_frame_bytes);
    ok = one.compare(0, 7, "\x1b[2J\x1b[H") == 0;
    for (uintlen_t row = 0; ok && row < 24; ++row)
      ok = one[size_t(7 + row * 81 + 80)] == '\n';
    for (uintlen_t i = 7; ok && i < one.size(); ++i)
      ok = !((static_cast<unsigned char>(one[size_t(i)])) == 0x1bu ||
             ((static_cast<unsigned char>(one[size_t(i)])) < 0x20u &&
              one[size_t(i)] != '\n'));
  }
  ghw_fact(ok, desc, total, failed);
}
inline int run_ghostwrite_facts() noexcept {
  int total = 0, failed = 0;
  {
    ghw_ledger_t led;
    ghw_open(led);
    const ghw_walk_t w = ghw_walk(led);
    const uintlen_t want[5] = {ghw_none, ghw_none, 5, 5, 5};
    const uintlen_t tops[6] = {ghw_none, ghw_none, ghw_none,
                               ghw_none, ghw_none, 5};
    bool ok = w.ghosts == 5 && w.reach.size() == 5 && w.writes == 0 &&
              w.phi_src0 == 5;
    for (uintlen_t i{}; i < 6; ++i)
      ok = ok && (i >= 5 || w.reach[i] == want[i]) && w.end_top[i] == tops[i];
    ghw_fact(ok,
             "the dawn walk : 5 ghosts , the reaches - - 5 5 5 , the tops - - "
             "- - - 5"
             " ( the log unwinds before the end view )",
             total, failed);
    ghw_fact(w.phi_entry[4] == ghw_none &&
                 w.slots[0] == std::vector<uintlen_t>{ghw_none, ghw_none} &&
                 w.picked == ghw_none &&
                 w.walk == std::vector<uintlen_t>{0, 1, 2, 3, 4, 5} &&
                 w.pushes == 1 && w.pops == 1,
             "the conclave at dawn : entry + both slots none , picked none , "
             "walk 012345",
             total, failed);
  }
  ghw_pin("one quill at the fork ( b1 ) seals the ledger -- zero ghosts", "w",
          0, "[D] c1 s1 g0 R5 q1 P1 X0 oW t1", "THE LEDGER IS SEALED", total,
          failed);
  ghw_pin("a quill in the sibling hall b2 leaves three shades", "jw", 0,
          "[D] c2 s1 g3 R5 q1 P1 X0 op t2", nullptr, total, failed);
  ghw_pin(
      "a read under the conclave phi is covered -- 6 reads , still 5 ghosts",
      "jjje", 0, "[D] c4 s1 g5 R6 q0 P1 X- op t4", nullptr, total, failed);
  ghw_pin("striking your own quill restores the dawn ledger", "whx", 0,
          "[D] c1 s0 g5 R5 q0 P1 X- op t3", nullptr, total, failed);
  ghw_pin("a phi at b2 trades two shades for two -- still 5 ghosts , 2 phis",
          "jp", 0, "[D] c2 s0 g5 R5 q0 P2 X- op t2", nullptr, total, failed);
  ghw_pin("THE FRAME AUDIT : 10 keys ( quill , phi , strike , the clamps ) "
          "audit clean",
          "jkwhjpehxl", 0, "[D] c2 s1 g0 R5 q1 P2 X0 oW t10", nullptr, total,
          failed);
  {
    tui_app_t a = make_ghostwrite_app(), b = make_ghostwrite_app();
    std::string fa, fb;
    tui_host_t::run_scripted(a, "wjpexkhgl.", 2, fa);
    tui_host_t::run_scripted(b, "wjpexkhgl.", 2, fb);
    ghw_fact(fa == fb, "the same script twice renders byte-identical streams",
             total, failed);
  }
  {
    tui_app_t app = make_ghostwrite_app(), app2 = make_ghostwrite_app(),
              app3 = make_ghostwrite_app();
    std::string frames, frames2, capture;
    const uintlen_t steps = tui_host_t::run_scripted(app, "q", 0, frames);
    tui_host_t::run_scripted(app2, "wq", 0, frames2);
    tui_host_t{}.run_piped(app3, "wq", 30, capture);
    ghw_fact(steps == 0 && frames.empty() &&
                 frames2.size() == ghw_frame_bytes &&
                 capture.find("GHOSTWRITE closed") != std::string::npos,
             "the fresh app quits on 'q' ( lone q = 0 steps + empty frames , "
             "piped goodbye )",
             total, failed);
  }
  std::printf("ghostwrite facts: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}
// THE INDEPENDENT MODEL : the top = the last def on the dom path ( the root 's
// entry = none ) .
struct ghw_mwalk_t {
  uintlen_t ghosts{};
  std::vector<uintlen_t> reach{}, phi_entry{}, slot_reach{};
};
inline ghw_mwalk_t ghw_model(const ghw_ledger_t &led) noexcept {
  ghw_mwalk_t m;
  uintlen_t sc{};
  for (uintlen_t b{}; b < ghw_blocks; ++b)
    sc += uintlen_t(led.line[b].size());
  std::vector<uintlen_t> base(ghw_blocks), last(ghw_blocks, ghw_none),
      psrc(ghw_blocks, ghw_none);
  uintlen_t src{}, e{};
  for (uintlen_t b{}; b < ghw_blocks; ++b) {
    base[b] = src, psrc[b] = led.phi[b] ? sc + e++ : ghw_none;
    uintlen_t ld = psrc[b];
    for (const ghw_slot_t &s : led.line[b]) {
      if (s.kind == 'w')
        ld = src;
      ++src;
    }
    last[b] = ld;
  }
  const auto entry_top = [&](uintlen_t b) noexcept {
    for (uintlen_t a = ghw_idoms[b];; a = ghw_idoms[a])
      if (a == b || (a == ghw_idoms[a] && last[a] == ghw_none))
        return ghw_none;
      else if (last[a] != ghw_none)
        return last[a];
  };
  m.reach.assign(sc, ghw_none);
  for (uintlen_t b{}; b < ghw_blocks; ++b)
    for (uintlen_t i{}; i < led.line[b].size(); ++i) {
      if (led.line[b][size_t(i)].kind != 'r')
        continue;
      uintlen_t r = ghw_none;
      for (uintlen_t j{}; j < i; ++j)
        if (led.line[b][size_t(j)].kind == 'w')
          r = base[b] + j;
      if (r == ghw_none && psrc[b] != ghw_none)
        r = psrc[b];
      if ((m.reach[base[b] + i] = r == ghw_none ? entry_top(b) : r) == ghw_none)
        ++m.ghosts;
    }
  for (uintlen_t b{}; b < ghw_blocks; ++b)
    if (led.phi[b]) {
      m.phi_entry.push_back(entry_top(b));
      if (entry_top(b) == ghw_none)
        ++m.ghosts;
      for (uintlen_t p{}; p < ghw_blocks; ++p)
        for (uintlen_t j{}; j < 3; ++j)
          if (ghw_succs[p][j] == b) {
            m.slot_reach.push_back(last[p] != ghw_none ? last[p]
                                                       : entry_top(p));
            if (m.slot_reach.back() == ghw_none)
              ++m.ghosts;
          }
    }
  return m;
}
// >= 500 checks : random ledgers -- the ghost count , the read reaches + the
// phi data vs the model .
inline int run_ghostwrite_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  uint64_t state = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks{}, fails{};
  const uintlen_t rounds = iters ? uintlen_t(iters) : 180;
  for (uintlen_t round{}; round < rounds; ++round) {
    ghw_ledger_t led;
    for (uintlen_t b{}; b < ghw_blocks; ++b) {
      led.phi[b] = ghw_next(state) % 3 == 0;
      for (uintlen_t n = uintlen_t(ghw_next(state) % 5); n--;)
        led.line[b].push_back(
            {char(ghw_next(state) & 1 ? 'r' : 'w'), bool(ghw_next(state) & 1)});
    }
    const ghw_walk_t w = ghw_walk(led);
    const ghw_mwalk_t m = ghw_model(led);
    ++checks;
    if (w.ghosts != m.ghosts)
      ++fails, std::printf("ghostwrite FIND: ghosts %u vs the model %u\n",
                           unsigned(w.ghosts), unsigned(m.ghosts));
    ++checks;
    if (w.reach != m.reach)
      ++fails, std::printf("ghostwrite FIND: a read reach disagrees\n");
    ++checks;
    uintlen_t want_push{};
    std::vector<uintlen_t> eslots, eentry;
    for (uintlen_t b{}; b < ghw_blocks; ++b) {
      for (const ghw_slot_t &s : led.line[b])
        want_push += s.kind == 'w' ? 1 : 0;
      if (led.phi[b])
        ++want_push, eentry.push_back(w.phi_entry[b]);
    }
    for (uintlen_t e{}; e < ghw_blocks; ++e)
      eslots.insert(eslots.end(), w.slots[e].begin(), w.slots[e].end());
    if (w.pushes != want_push || eentry != m.phi_entry ||
        eslots != m.slot_reach)
      ++fails, std::printf("ghostwrite FIND: the phi data ( entry/slots/pushes "
                           ") disagrees\n");
  }
  std::printf("ghostwrite self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(fails);
}
} // namespace ghostwrite_detail
inline int run_ghostwrite() noexcept {
  return ghostwrite_detail::run_ghostwrite_facts() |
         ghostwrite_detail::run_ghostwrite_selffuzz(180, 0x67686f737431ULL);
}
} // namespace mjz::graph_ns::test_ns
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : the cmake wrapper 's face
// .
namespace mjz::graph_ns::test_ns {
inline int
run_test_graph_users_tui_buddy_comp_group_c_usage_ghostwrite(int argc,
                                                             char **argv) {
  (void)argc, (void)argv; // the facts face over the program 's own run entry
  return ghostwrite_detail::run_ghostwrite_facts();
}
} // namespace mjz::graph_ns::test_ns
#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_buddy_comp_group_c_ghostwrite_FILE_
