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
// usage_kilnorder.hpp -- AGENT B / project 2 : KILNORDER , the kiln load
// order . the toposort kernel ( toposort_acyclic.hpp ) re-sorts the nine
// glaze stages EVERY shift ; 3 loads or fewer with 6 laws ships the
// commission , 3 snarled shifts crack the kiln ( W / L ) .
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_b_kilnorder_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_b_kilnorder_FILE_
#include "../../../../toposort_acyclic.hpp"
#include "../../../tui_host.hpp"
#include <cstdio>
#include <string>
#include <vector>

namespace mjz::graph_ns::test_ns {
namespace kilnorder_detail {

using namespace mjz;
using namespace mjz::graph_ns;

using ko_forest_t = traversal_result_t<version_t{}>;
inline constexpr uintlen_t ko_nodes = 9;
inline constexpr uintlen_t ko_frame_bytes = uintlen_t(7 + 24 * 81);

// the live bench : the ring law i->i+1 and the skip law i->i+4 ( mod 9 ) .
// THE LIVE KERNEL : the wave toposort , every shift .
inline std::vector<std::vector<uintlen_t>> ko_rows(const bool *ring,
                                                   const bool *far) noexcept {
  std::vector<std::vector<uintlen_t>> rows(ko_nodes);
  for (uintlen_t i{}; i < ko_nodes; ++i) {
    if (ring[i])
      rows[i].push_back((i + 1) % ko_nodes);
    if (far[i])
      rows[i].push_back((i + 4) % ko_nodes);
  }
  return rows;
}

inline std::pair<std::vector<uintlen_t>, uintlen_t>
ko_sort(const bool *ring, const bool *far) noexcept {
  auto [order, waves] =
      calculate_acyclic_graph_topological_sort_components<version_t{}>(
          make_basic_forest<version_t{}>(ko_rows(ring, far)));
  return {std::move(order), waves};
}

inline std::string ko_digest_of(uintlen_t cursor, uintlen_t arcs,
                                uintlen_t waves, uintlen_t blocked,
                                uintlen_t streak, uintlen_t tick,
                                char o) noexcept {
  return "[D] c" + std::to_string(unsigned(cursor)) + " a" +
         std::to_string(unsigned(arcs)) + " W" +
         std::to_string(unsigned(waves)) + " B" +
         std::to_string(unsigned(blocked)) + " s" +
         std::to_string(unsigned(streak)) + " t" +
         std::to_string(unsigned(tick)) + " o" + std::string(1, o);
}

struct ko_state_t {
  bool ring[9]{true, true, true, true, true, true, true, true, false};
  bool far[9]{};
  uintlen_t cursor{}, streak{}, tick{};
  bool won{false}, pane{false}, quit{false};
  uintlen_t arcs() const noexcept {
    uintlen_t n{};
    for (uintlen_t i{}; i < ko_nodes; ++i)
      n += uintlen_t(ring[i]) + uintlen_t(far[i]);
    return n;
  }
  char outcome() const noexcept { return streak >= 3 ? 'L' : won ? 'W' : 'p'; }
};

inline void ko_load(ko_state_t &st) noexcept { st = ko_state_t{}; }

// the shift : the fresh toposort answers the load , the snarl counts .
inline void ko_shift(ko_state_t &st) noexcept {
  if (st.outcome() != 'p')
    return;
  const auto [order, waves] = ko_sort(st.ring, st.far);
  uintlen_t blocked{};
  for (uintlen_t i{}; i < ko_nodes; ++i)
    blocked += uintlen_t(order[i] == uintlen_t(~uintlen_t()));
  if (blocked)
    ++st.streak;
  else
    st.streak = 0;
  if (!blocked && waves <= 3 && st.arcs() >= 6)
    st.won = true;
}

inline void ko_apply_key(ko_state_t &st, char key) noexcept {
  switch (key) {
  case 'h':
  case 'a':
    st.cursor = (st.cursor + ko_nodes - 1) % ko_nodes;
    break;
  case 'l':
  case 'd':
    st.cursor = (st.cursor + 1) % ko_nodes;
    break;
  case 'x':
    st.ring[st.cursor] = !st.ring[st.cursor];
    break;
  case 'z':
    st.far[st.cursor] = !st.far[st.cursor];
    break;
  case 'g':
    st.pane = !st.pane;
    break;
  case 'r':
    ko_load(st);
    break;
  case 'q':
    st.quit = true;
    break;
  default:
    break;
  }
}

inline void ko_pad(std::string &out, const std::string &text) noexcept {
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

inline void ko_render(const ko_state_t &st, std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const char pulse[4] = {'|', '/', '-', '\\'};
  std::string title = "KILNORDER -- the kiln load order ";
  title += pulse[st.tick % 4];
  ko_pad(out, std::string(80, ' ').replace((80 - title.size()) / 2,
                                           title.size(), title));
  ko_pad(out,
         " keys: h/l=stage (a/d) x=ring law z=skip law g=pane r=reset q=quit");
  const auto [order, waves] = ko_sort(st.ring, st.far);
  uintlen_t blocked{};
  for (uintlen_t i{}; i < ko_nodes; ++i)
    blocked += uintlen_t(order[i] == uintlen_t(~uintlen_t()));
  std::string row = " stages", rr = " ring  ", fr = " far   ", ld = " load: ";
  for (uintlen_t i{}; i < ko_nodes; ++i) {
    row += st.cursor == i ? " [" : "  ";
    row += char('0' + i);
    row += st.cursor == i ? ']' : ' ';
    rr += st.ring[i] ? '=' : '.';
    rr += ' ';
    fr += st.far[i] ? '=' : '.';
    fr += ' ';
    ld += order[i] == uintlen_t(~uintlen_t()) ? '#' : char('0' + order[i]);
    ld += ' ';
  }
  ko_pad(out, row);
  ko_pad(out, rr);
  ko_pad(out, fr);
  ko_pad(out, ld);
  ko_pad(out, " waves " + std::to_string(unsigned(waves)) + " | arcs " +
                  std::to_string(unsigned(st.arcs())) + " | snarled " +
                  std::to_string(unsigned(blocked)) + " | tick " +
                  std::to_string(unsigned(st.tick)));
  ko_pad(
      out,
      " the commission: 3 loads or fewer , 6 laws standing , nothing snarled");
  if (st.pane)
    ko_pad(out,
           " the kernel: calculate_acyclic_graph_topological_sort_components");
  if (st.outcome() == 'W')
    ko_pad(out, " THE COMMISSION SHIPS -- the kiln loads in three waves");
  else if (st.outcome() == 'L')
    ko_pad(out, " THE KILN CRACKS -- 3 snarled shifts , 'r' resets the bench");
  else
    ko_pad(out, " note: cut two ring laws to batch the bench into three loads");
  ko_pad(out, ko_digest_of(st.cursor, st.arcs(), waves, blocked, st.streak,
                           st.tick, st.outcome()));
  while (out.size() < ko_frame_bytes)
    ko_pad(out, "");
  out.resize(ko_frame_bytes);
}

inline bool ko_audit_frames(const std::string &frames, uintlen_t expect_count,
                            const char *&why) noexcept {
  why = "";
  if (frames.size() % ko_frame_bytes != 0 ||
      frames.size() / ko_frame_bytes != expect_count) {
    why = "bad frame count";
    return false;
  }
  for (uintlen_t frame = 0; frame < expect_count; ++frame) {
    const std::string one =
        frames.substr(uintlen_t(frame) * ko_frame_bytes, ko_frame_bytes);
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

inline std::string ko_last_digest(const std::string &frames) noexcept {
  if (frames.size() < ko_frame_bytes)
    return "";
  const std::string last =
      frames.substr(frames.size() - ko_frame_bytes, ko_frame_bytes);
  const uintlen_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  std::string out = last.substr(hit, last.find('\n', hit) - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}

inline uint64_t ko_next(uint64_t &state) noexcept {
  constexpr uint64_t mul = 6364136223846793005ULL, add = 1442695040888963407ULL;
  state = state * mul + add;
  uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  return z ^ (z >> 31);
}

// THE INDEPENDENT MODEL : the bench re-derived with the author 's own
// wave kahn ( no lib types , no lib calls ) .
struct ko_model_t {
  bool mring[9]{true, true, true, true, true, true, true, true, false};
  bool mfar[9]{};
  uintlen_t cursor{}, streak{}, tick{};
  bool won{false};
  static void m_sort(const bool *ring, const bool *far, uintlen_t &waves,
                     uintlen_t &blocked) noexcept {
    uintlen_t tg[9][2], tn[9]{}, ideg[9]{}, q[9]{}, head{}, tail{};
    for (uintlen_t i{}; i < 9; ++i) {
      if (ring[i]) {
        tg[i][tn[i]++] = (i + 1) % 9;
        ++ideg[(i + 1) % 9];
      }
      if (far[i]) {
        tg[i][tn[i]++] = (i + 4) % 9;
        ++ideg[(i + 4) % 9];
      }
    }
    for (uintlen_t i{}; i < 9; ++i)
      if (!ideg[i])
        q[head++] = i;
    waves = 0;
    while (head != tail) {
      ++waves;
      const uintlen_t end = head;
      for (uintlen_t k = tail; k < end; ++k)
        for (uintlen_t e{}; e < tn[q[k]]; ++e)
          if (--ideg[tg[q[k]][e]] == 0)
            q[head++] = tg[q[k]][e];
      tail = end;
    }
    blocked = 9 - head;
  }
  uintlen_t m_arcs() const noexcept {
    uintlen_t n{};
    for (uintlen_t i{}; i < 9; ++i)
      n += uintlen_t(mring[i]) + uintlen_t(mfar[i]);
    return n;
  }
  char outcome() const noexcept { return streak >= 3 ? 'L' : won ? 'W' : 'p'; }
  void step(char k) noexcept {
    switch (k) {
    case 'h':
    case 'a':
      cursor = (cursor + 8) % 9;
      break;
    case 'l':
    case 'd':
      cursor = (cursor + 1) % 9;
      break;
    case 'x':
      mring[cursor] = !mring[cursor];
      break;
    case 'z':
      mfar[cursor] = !mfar[cursor];
      break;
    case 'r':
      *this = ko_model_t{};
      break;
    default:
      break;
    }
    if (outcome() == 'p') {
      uintlen_t waves{}, blocked{};
      m_sort(mring, mfar, waves, blocked);
      if (blocked)
        ++streak;
      else
        streak = 0;
      if (!blocked && waves <= 3 && m_arcs() >= 6)
        won = true;
    }
    ++tick;
  }
  std::string digest() const noexcept {
    uintlen_t waves{}, blocked{};
    m_sort(mring, mfar, waves, blocked);
    return ko_digest_of(cursor, m_arcs(), waves, blocked, streak, tick,
                        outcome());
  }
};

} // namespace kilnorder_detail

// the app face : the closure 's captures ARE the bench state .
inline tui_app_t make_kilnorder_app() noexcept {
  kilnorder_detail::ko_state_t st{};
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      kilnorder_detail::ko_apply_key(st, key);
    ++st.tick;
    kilnorder_detail::ko_shift(st);
    kilnorder_detail::ko_render(st, io);
    if (st.quit) {
      const std::string bye = "KILNORDER closed -- the kiln cools";
      io.replace(
          uintlen_t(7), 80,
          std::string(80, ' ').replace((80 - bye.size()) / 2, bye.size(), bye));
      return false;
    }
    return true;
  };
  return app;
}

namespace kilnorder_detail {

inline int ko_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  if (!ok)
    ++failed;
  std::printf("kilnorder: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  return ok ? 0 : 1;
}

inline int run_kilnorder_facts() noexcept {
  using namespace kilnorder_detail;
  int total = 0, failed = 0;
  const bool nofar[9] = {};
  const auto pin = [&](const char *script, const char *want, const char *banner,
                       const char *desc) noexcept {
    tui_app_t app = make_kilnorder_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 0, frames);
    const std::string last =
        frames.substr(frames.size() - ko_frame_bytes, ko_frame_bytes);
    ko_fact(ko_last_digest(frames) == want &&
                (!banner || last.find(banner) != std::string::npos),
            desc, total, failed);
  };
  {
    const bool loading[9] = {true, true, true, true, true,
                             true, true, true, false};
    const auto [order, waves] = ko_sort(loading, nofar);
    bool ok = waves == 9;
    for (uintlen_t i{}; i < ko_nodes; ++i)
      ok = ok && order[i] == i;
    ko_fact(ok, "the load bench: the chain 0..8 sorts in order over 9 waves",
            total, failed);
  }
  {
    std::vector<std::vector<uintlen_t>> dia(4);
    dia[0] = {1, 2};
    dia[1] = {3};
    dia[2] = {3};
    const auto [dorder, dwaves] =
        calculate_acyclic_graph_topological_sort_components<version_t{}>(
            make_basic_forest<version_t{}>(dia));
    std::vector<std::vector<uintlen_t>> cyc(3);
    cyc[0] = {1};
    cyc[1] = {0};
    const auto [corder, cwaves] =
        calculate_acyclic_graph_topological_sort_components<version_t{}>(
            make_basic_forest<version_t{}>(cyc));
    const uintlen_t w2[3] = {2, uintlen_t(~uintlen_t()),
                             uintlen_t(~uintlen_t())};
    bool ok = dwaves == 3 && cwaves == 1;
    for (uintlen_t i{}; i < 4; ++i)
      ok = ok && dorder[i] == i && (i >= 3 || corder[i] == w2[i]);
    ko_fact(ok,
            "the kernel census: the diamond sorts 0 1 2 3 over 3 waves , the"
            " two-cycle snarls and only node 2 rides ( 1 wave )",
            total, failed);
  }
  {
    const bool wonring[9] = {true,  true, false, true, true,
                             false, true, true,  false};
    const auto [order, waves] = ko_sort(wonring, nofar);
    const uintlen_t want[9] = {0, 3, 6, 1, 4, 7, 2, 5, 8};
    bool ok = waves == 3;
    for (uintlen_t i{}; i < ko_nodes; ++i)
      ok = ok && order[i] == want[i];
    ko_fact(ok,
            "the win bench: cutting ring laws 2 and 5 batches the load into"
            " 0 3 6 / 1 4 7 / 2 5 8 over 3 waves",
            total, failed);
  }
  pin(".", "[D] c0 a8 W9 B0 s0 t1 op", nullptr,
      "one idle shift: the chain rides 9 waves , 8 laws standing");
  pin("lllx", "[D] c3 a7 W5 B0 s0 t4 op", nullptr,
      "cut ring law 3: two chains batch the load into 5 waves");
  pin("llxlllx", "[D] c5 a6 W3 B0 s0 t7 oW", "THE COMMISSION SHIPS",
      "the 7-key win script: cut ring laws 2 and 5 ( 3 loads , W )");
  pin("lllllz", "[D] c5 a9 W0 B9 s1 t6 op", nullptr,
      "add skip law 5 ( 5->0 ): the whole bench snarls ( 9 blocked , 0 waves "
      ")");
  pin("lllllz...", "[D] c5 a9 W0 B9 s3 t9 oL", "THE KILN CRACKS",
      "the snarl held 3 shifts: the kiln cracks ( L )");
  {
    tui_app_t a = make_kilnorder_app(), b = make_kilnorder_app();
    std::string fa, fb;
    tui_host_t::run_scripted(a, "xxzzllgz..", 3, fa);
    tui_host_t::run_scripted(b, "xxzzllgz..", 3, fb);
    const std::string last =
        fa.substr(fa.size() - ko_frame_bytes, ko_frame_bytes);
    const char *why = "";
    ko_fact(fa == fb,
            "determinism: the same 10-key script twice is byte-identical",
            total, failed);
    ko_fact(
        ko_audit_frames(fa, 13, why) &&
            last.find("calculate_acyclic_graph_topological_sort_components") !=
                std::string::npos,
        "THE FRAME AUDIT: the 13-frame stream ( 10 keys + 3 settles ) audits"
        " clean and carries the kernel 's own name",
        total, failed);
  }
  {
    tui_host_t host;
    tui_app_t app = make_kilnorder_app();
    std::string capture;
    host.run_piped(app, "lq", 30, capture);
    tui_app_t app2 = make_kilnorder_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app2, "lq", 0, frames);
    ko_fact(capture.size() >= ko_frame_bytes &&
                capture.substr(capture.size() - ko_frame_bytes)
                        .compare(0, 7, "\x1b[2J\x1b[H") == 0 &&
                capture.find("KILNORDER closed") != std::string::npos &&
                steps == 1,
            "the piped face ends in the whole goodbye frame , 'q' quits on lq",
            total, failed);
  }
  std::printf("kilnorder facts: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}

// >= 500 deterministic seeded checks : random key scripts through the
// real app ( the kernel re-runs every shift ) vs the independent model .
inline int run_kilnorder_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  using namespace kilnorder_detail;
  uint64_t state = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks = 0, fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 300;
  const std::string bag = "hlxzgr.d";
  for (uintlen_t round{}; round < rounds; ++round) {
    ko_model_t model;
    std::string script;
    const uintlen_t len = uintlen_t(6 + ko_next(state) % 25);
    for (uintlen_t idx = 0; idx < len; ++idx)
      script += bag[uintlen_t(ko_next(state) % bag.size())];
    tui_app_t app = make_kilnorder_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 3, frames);
    for (char k : script)
      model.step(k);
    for (uintlen_t i{}; i < 3; ++i)
      model.step(0);
    ++checks;
    if (ko_last_digest(frames) != model.digest())
      ++fails;
    const char *why = "";
    ++checks;
    if (!ko_audit_frames(frames, uintlen_t(script.size() + 3), why))
      ++fails;
  }
  std::printf("kilnorder self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(fails);
}

} // namespace kilnorder_detail

inline int run_kilnorder() noexcept {
  return kilnorder_detail::run_kilnorder_facts() |
         kilnorder_detail::run_kilnorder_selffuzz(300, 0x6b696c6e31ULL);
}

} // namespace mjz::graph_ns::test_ns

// THE NORMALIZED MAIN : run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) .
namespace mjz::graph_ns::test_ns {
inline int
run_test_graph_users_tui_idea_comp_agent_b_usage_kilnorder(int argc,
                                                           char **argv) {
  (void)argc;
  (void)argv;
  return kilnorder_detail::run_kilnorder_facts();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_b_kilnorder_FILE_
