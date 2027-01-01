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
// usage_stewline.hpp -- AGENT F / project 1 of agent_f THE FEAST AND THE
// LABYRINTH : STEWLINE , the cook 's dependency bench . ten prep tasks
// hang on a fixed DAG ; a task begins ( b ) ONLY at wave 1 of the
// remaining line -- the fresh lib toposort ( calculate_acyclic_graph_
// sequenced_components ) re-runs over the live CSR every step . idle
// beats heat the stockpot , a false begin scorches the dish ; serve all
// ten clean .
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_f_stewline_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_f_stewline_FILE_
#include "../../../../toposort_acyclic.hpp"
#include "../../../tui_host.hpp"
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace mjz::graph_ns::test_ns {
namespace stewline_detail {
using namespace mjz;
using namespace mjz::graph_ns;

inline constexpr uintlen_t sw_tasks = 10;
inline constexpr uintlen_t sw_frame_bytes = uintlen_t(7 + 24 * 81);
inline constexpr uintlen_t sw_edges[11][2] = {{0, 4}, {0, 5}, {1, 5}, {3, 6},
                                              {4, 6}, {2, 7}, {4, 7}, {5, 8},
                                              {6, 8}, {7, 9}, {8, 9}};
inline constexpr const char *sw_names[sw_tasks] = {
    "kindle     ", "fill pot   ", "scrub      ", "chop       ", "salt pork  ",
    "boil       ", "soften     ", "roux       ", "ladle      ", "serve      "};

// the live CSR : done tasks drop their arcs ( they block nobody )
inline std::vector<std::vector<uintlen_t>>
sw_rows(const bool (&done)[sw_tasks]) noexcept {
  std::vector<std::vector<uintlen_t>> rows(sw_tasks);
  for (const auto &e : sw_edges)
    if (!done[e[0]] && !done[e[1]])
      rows[size_t(e[0])].push_back(e[1]);
  return rows;
}
// THE LIVE KERNEL : the fresh kahn wave sort over the remaining line .
inline std::pair<std::vector<uintlen_t>, uintlen_t>
sw_kernel(const bool (&done)[sw_tasks]) noexcept {
  auto [seq, waves] = calculate_acyclic_graph_sequenced_components<version_t{}>(
      make_basic_forest<version_t{}>(sw_rows(done)));
  std::vector<uintlen_t> out(seq.size());
  for (size_t i{}; i < seq.size(); ++i)
    out[i] = uintlen_t(seq[i]);
  return {std::move(out), uintlen_t(waves)};
}

struct sw_state_t {
  uintlen_t cursor{};
  bool done[sw_tasks]{};
  uintlen_t heat{}, scorch{}, tick{};
  bool began{false}, pane{false}, quit{false};
  std::string msg{"serve all ten -- begin only wave-1 tasks"};
};

inline uintlen_t sw_done_count(const sw_state_t &st) noexcept {
  uintlen_t d{};
  for (uintlen_t u{}; u < sw_tasks; ++u)
    d += uintlen_t(st.done[u]);
  return d;
}
inline char sw_outcome(const sw_state_t &st) noexcept {
  return sw_done_count(st) == sw_tasks ? (st.scorch ? 'd' : 'W') : 'p';
}
inline void sw_load(sw_state_t &st) noexcept {
  st.cursor = 0;
  for (uintlen_t u{}; u < sw_tasks; ++u)
    st.done[u] = false;
  st.heat = st.scorch = st.tick = 0;
  st.began = st.pane = st.quit = false;
  st.msg = "serve all ten -- begin only wave-1 tasks";
}
inline void sw_apply_key(sw_state_t &st, char key) noexcept {
  const bool live = sw_outcome(st) == 'p';
  switch (key) {
  case 'h':
  case 'a':
    st.cursor = (st.cursor + sw_tasks - 1) % sw_tasks;
    st.msg = std::string("the eye falls on ") + sw_names[st.cursor];
    return;
  case 'l':
  case 'd':
    st.cursor = (st.cursor + 1) % sw_tasks;
    st.msg = std::string("the eye falls on ") + sw_names[st.cursor];
    return;
  case 'b':
    if (!live)
      st.msg = "the service is over -- 'r' resets the bench";
    else if (st.done[st.cursor])
      st.msg = std::string(sw_names[st.cursor]) + " is already on the pass";
    else if (sw_kernel(st.done).first[size_t(st.cursor)] == 1) {
      st.done[st.cursor] = true;
      st.began = true;
      st.msg = std::string(sw_names[st.cursor]) + " hits the pass";
    } else {
      ++st.scorch;
      st.msg = std::string("the galley recoils -- ") + sw_names[st.cursor] +
               " is not ready";
    }
    return;
  case 'g':
    st.pane = !st.pane;
    st.msg = st.pane ? "the wave pane is up ( the fresh toposort )"
                     : "the wave pane is down";
    return;
  case 'r':
    sw_load(st);
    return;
  case 'q':
    st.quit = true;
    return;
  default:
    st.msg = (key == '.' || key == ' ')
                 ? "the beat passes ( the pot heats )"
                 : std::string("the key '") + key +
                       "' is not on the line -- try h l b . g r q";
    return;
  }
}
// one beat : the drum , the pot 's heat , the scorch
inline void sw_beat(sw_state_t &st) noexcept {
  ++st.tick;
  if (sw_outcome(st) != 'p')
    return;
  if (st.began)
    st.heat = st.heat > 2 ? st.heat - 2 : 0;
  else {
    const std::vector<uintlen_t> seq = sw_kernel(st.done).first;
    bool any_ready = false;
    for (uintlen_t u{}; u < sw_tasks; ++u)
      any_ready = any_ready || (!st.done[u] && seq[size_t(u)] == 1);
    if (any_ready)
      ++st.heat;
  }
  st.began = false;
  if (st.heat >= 8) {
    ++st.scorch;
    st.heat = 3;
  }
}
inline void sw_pad(std::string &out, const std::string &text) noexcept {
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
inline std::string sw_digest_of(uintlen_t c, uintlen_t w, uintlen_t r,
                                uintlen_t d, uintlen_t h, uintlen_t s,
                                uintlen_t t, char o) noexcept {
  std::string x = "[D] c";
  x += std::to_string(unsigned(c));
  x += " w";
  x += std::to_string(unsigned(w));
  x += " r";
  x += std::to_string(unsigned(r));
  x += " d";
  x += std::to_string(unsigned(d));
  x += " h";
  x += std::to_string(unsigned(h));
  x += " s";
  x += std::to_string(unsigned(s));
  x += " t";
  x += std::to_string(unsigned(t));
  x += " o";
  x += o;
  return x;
}
inline std::string sw_digest(const sw_state_t &st) noexcept {
  const auto [seq, waves] = sw_kernel(st.done);
  const uintlen_t d = sw_done_count(st);
  uintlen_t r{};
  for (uintlen_t u{}; u < sw_tasks; ++u)
    r += uintlen_t(!st.done[u] && seq[size_t(u)] == 1);
  return sw_digest_of(st.cursor, d == sw_tasks ? uintlen_t(0) : waves, r, d,
                      st.heat, st.scorch, st.tick, sw_outcome(st));
}
inline void sw_render(const sw_state_t &st, std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const auto [seq, waves] = sw_kernel(st.done);
  const uintlen_t d = sw_done_count(st);
  const char pulse[4] = {'|', '/', '-', '\\'};
  std::string L[24]{}, t = "STEWLINE -- the cook's dependency line ";
  t += pulse[st.tick % 4];
  L[0] = std::string(80, ' ').replace((80 - t.size()) / 2, t.size(), t);
  L[2] = " keys: h/l=the cook's eye ( a/d too ) b=begin .=pass g=wave pane"
         " r=reset q=quit";
  L[4] = " the line ( < the cook's eye , wave = the fresh toposort ):";
  for (uintlen_t u{}; u < sw_tasks; ++u)
    L[5 + u] = std::string(" ") + char('0' + u) + "  " + sw_names[u] + "wave " +
               std::to_string(unsigned(seq[size_t(u)])) +
               (st.done[u]            ? "  (done)"
                : seq[size_t(u)] == 1 ? "  READY"
                                      : "  wait") +
               (st.cursor == u ? " <" : "");
  L[15] = " beat " + std::to_string(unsigned(st.tick)) + " | heat " +
          std::to_string(unsigned(st.heat)) + "/8 | scorches " +
          std::to_string(unsigned(st.scorch)) + " | done " +
          std::to_string(unsigned(d)) + "/10 | waves " +
          std::to_string(unsigned(d == sw_tasks ? 0 : waves));
  L[16] = " kahn order:";
  for (uintlen_t u{}; u < sw_tasks; ++u) {
    const uintlen_t n = seq[size_t(sw_tasks + u)];
    L[16] += st.done[n] ? std::string(" [") + char('0' + n) + "]"
                        : std::string("  ") + char('0' + n) + " ";
  }
  if (st.pane) {
    L[18] = " pane: waves";
    for (uintlen_t u{}; u < sw_tasks; ++u)
      L[18] += " " + std::to_string(unsigned(seq[size_t(u)]));
    L[19] = " the kernel: calculate_acyclic_graph_sequenced_components";
    L[20] = " wave 1 of the remaining line = the ready set ( kahn )";
  } else {
    L[18] = " the law: a task begins only at wave 1 of the remaining line";
    L[19] = " -- the fresh toposort re-prices every undone task every beat";
    L[20] = " ; idle beats heat the pot to a scorch .";
  }
  L[22] =
      sw_outcome(st) == 'W' ? " THE CAPTAIN IS SERVED -- ten dishes , no scorch"
      : sw_outcome(st) == 'd' ? " SERVED , BUT SCORCHED -- 'r' resets the bench"
                              : " note: " + st.msg;
  L[23] = sw_digest(st);
  for (uintlen_t i{}; i < 24; ++i)
    sw_pad(out, L[i]);
  out.resize(sw_frame_bytes);
}
inline bool sw_audit_frames(const std::string &fr, uintlen_t want,
                            const char *&why) noexcept {
  why = "";
  if (fr.size() % sw_frame_bytes != 0 || fr.size() / sw_frame_bytes != want) {
    why = "frame count";
    return false;
  }
  for (uintlen_t f = 0, n = uintlen_t(fr.size() / sw_frame_bytes); f < n; ++f) {
    const std::string o = fr.substr(size_t(f) * sw_frame_bytes, sw_frame_bytes);
    if (o.compare(0, 7, "\x1b[2J\x1b[H")) {
      why = "clear-screen lead";
      return false;
    }
    for (size_t p = 7; p < o.size(); ++p) {
      const unsigned b = unsigned(static_cast<unsigned char>(o[p]));
      if (b == 0x1bu || (b < 0x20u && o[p] != '\n')) {
        why = "stray byte";
        return false;
      }
    }
    for (uintlen_t r = 0; r < 24; ++r)
      if (o[size_t(7 + r * 81 + 80)] != '\n') {
        why = "width";
        return false;
      }
  }
  return true;
}
inline std::string sw_last_digest(const std::string &frames) noexcept {
  if (frames.size() < sw_frame_bytes)
    return "";
  const std::string last =
      frames.substr(frames.size() - sw_frame_bytes, sw_frame_bytes);
  const size_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  const size_t end = last.find('\n', hit);
  std::string out = last.substr(hit, end - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}
inline uint64_t sw_next(uint64_t &state) noexcept {
  state = state * 6364136223846793005ULL + 1442695040888963407ULL;
  uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  return z ^ (z >> 31);
}

} // namespace stewline_detail

// the app face : the closure 's captures ARE the bench state .
inline tui_app_t make_stewline_app() noexcept {
  stewline_detail::sw_state_t st{};
  stewline_detail::sw_load(st);
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      stewline_detail::sw_apply_key(st, key);
    stewline_detail::sw_beat(st);
    stewline_detail::sw_render(st, io);
    if (st.quit) {
      const std::string bye = "STEWLINE closed -- the stockpot cools";
      io.replace(
          uintlen_t(7), 80,
          std::string(80, ' ').replace((80 - bye.size()) / 2, bye.size(), bye));
      return false;
    }
    return true;
  };
  return app;
}

namespace stewline_detail {

inline int sw_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  std::printf("stewline: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  if (!ok)
    ++failed;
  return ok ? 0 : 1;
}
inline std::string sw_run(const char *script, uintlen_t settle) noexcept {
  tui_app_t app = make_stewline_app();
  std::string frames;
  tui_host_t::run_scripted(app, std::string(script), settle, frames);
  return frames;
}
inline std::string sw_play(const char *script, uintlen_t settle) noexcept {
  return sw_last_digest(sw_run(script, settle));
}
inline int run_stewline_facts() noexcept {
  using namespace stewline_detail;
  int total = 0;
  int failed = 0;
  const char *why = "";
  {
    bool done[sw_tasks]{};
    const auto [seq, waves] = sw_kernel(done);
    const uintlen_t want[sw_tasks] = {1, 1, 1, 1, 2, 2, 3, 3, 4, 5};
    bool ok = waves == 5;
    for (uintlen_t u{}; u < sw_tasks; ++u)
      ok = ok && seq[size_t(u)] == want[u] && seq[size_t(sw_tasks + u)] == u;
    sw_fact(ok,
            "the virgin line : the toposort prices waves 1 1 1 1 2 2 3 3 4 5 , "
            "order 0..9",
            total, failed);
  }
  sw_fact(sw_play("", 1) == "[D] c0 w5 r4 d0 h1 s0 t1 op",
          "one idle beat : the ready set is 4 wide , the pot heats to 1", total,
          failed);
  sw_fact(sw_play("b", 0) == "[D] c0 w4 r4 d1 h0 s0 t1 op",
          "a single begin : kindle done , the line re-waves to 4", total,
          failed);
  sw_fact(sw_play("blblblb", 0) == "[D] c3 w4 r2 d4 h0 s0 t7 op",
          "four begins : the ready set narrows to salt pork + boil", total,
          failed);
  sw_fact(sw_play("llllb", 0) == "[D] c4 w5 r4 d0 h5 s1 t5 op",
          "a false begin : salt pork sits at wave 2 -- the dish scorches",
          total, failed);
  sw_fact(sw_play("........", 0) == "[D] c0 w5 r4 d0 h3 s1 t8 op",
          "eight idle beats : the pot hits 8 , scorch , heat falls to 3", total,
          failed);
  sw_fact(sw_play("blblblblblblblblblb", 0) == "[D] c9 w0 r0 d10 h1 s0 t19 oW",
          "the 19-key service : all ten done in dependency order ( W )", total,
          failed);
  sw_fact(sw_run("blblblblblblblblblb", 0).find("THE CAPTAIN IS SERVED") !=
              std::string::npos,
          "the win frames carry the THE CAPTAIN IS SERVED banner", total,
          failed);
  sw_fact(sw_play("llllbr", 0) == "[D] c0 w5 r4 d0 h1 s0 t1 op",
          "'r' restores the virgin bench ( one beat in )", total, failed);
  {
    const std::vector<std::vector<uintlen_t>> r1{{1}, {0}}, r2{{1}, {2}, {1}};
    auto [o1, w1] =
        calculate_acyclic_graph_topological_sort_components<version_t{}>(
            make_basic_forest<version_t{}>(r1));
    auto [o2, w2] =
        calculate_acyclic_graph_topological_sort_components<version_t{}>(
            make_basic_forest<version_t{}>(r2));
    sw_fact(w1 == 0 && o1[0] == uintlen_t(-1) && o1[1] == uintlen_t(-1) &&
                w2 == 1 && o2[0] == 0 && o2[1] == uintlen_t(-1) &&
                o2[2] == uintlen_t(-1),
            "the kernel 's guard : a 2-cycle blocks both nodes , a pendant "
            "cycle blocks only its own",
            total, failed);
  }
  sw_fact(sw_run("lb.gl", 4) == sw_run("lb.gl", 4) &&
              sw_audit_frames(sw_run("lb.gl", 4), 9, why),
          "the same script twice is byte-identical + the 9 frames audit clean",
          total, failed);
  sw_fact(sw_audit_frames(sw_run("llbblbgll.", 4), 14, why),
          "THE FRAME AUDIT : the 14-frame stream ( 10 keys + 4 settles ) is "
          "whole 24x80",
          total, failed);
  sw_fact(sw_run("h", 2) != sw_run("l", 2) && sw_run("l", 2) != sw_run("b", 2),
          "scripts h / l / b render three different frame streams", total,
          failed);
  {
    tui_host_t host;
    tui_app_t app = make_stewline_app();
    std::string cap;
    host.run_piped(app, "bq", 30, cap);
    sw_fact(cap.size() >= sw_frame_bytes &&
                cap.substr(cap.size() - sw_frame_bytes)
                        .compare(0, 7, "\x1b[2J\x1b[H") == 0 &&
                cap.find("STEWLINE closed") != std::string::npos,
            "the piped capture ends in the whole STEWLINE goodbye frame", total,
            failed);
    tui_app_t a2 = make_stewline_app();
    std::string f2;
    sw_fact(
        tui_host_t::run_scripted(a2, "bq", 0, f2) == 1,
        "'q' quits on the second key of bq ( the goodbye frame is the last )",
        total, failed);
  }
  std::printf("stewline facts: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}
// the independent model : own layering ( no lib types ) over the recipe .
struct sw_model_t {
  uintlen_t cursor{}, heat{}, scorch{}, tick{};
  uint32_t done{};
  bool began{false};
  static uintlen_t sw_m_layer(uint32_t m, uintlen_t u) noexcept {
    uintlen_t best = 1;
    for (const auto &e : sw_edges)
      if (e[1] == u && !((m >> e[0]) & 1u))
        best = std::max(best, sw_m_layer(m, e[0]) + 1);
    return best;
  }
  uintlen_t cnt() const noexcept {
    uintlen_t d{};
    for (uintlen_t u{}; u < sw_tasks; ++u)
      d += uintlen_t((done >> u) & 1u);
    return d;
  }
  char outcome() const noexcept {
    return cnt() == sw_tasks ? (scorch ? 'd' : 'W') : 'p';
  }
  void step(char k) noexcept {
    if (k == 'h' || k == 'a')
      cursor = (cursor + sw_tasks - 1) % sw_tasks;
    else if (k == 'l' || k == 'd')
      cursor = (cursor + 1) % sw_tasks;
    else if (k == 'b' && outcome() == 'p' && !((done >> cursor) & 1u)) {
      if (sw_m_layer(done, cursor) == 1) {
        done |= uint32_t(1) << cursor;
        began = true;
      } else
        ++scorch;
    } else if (k == 'r') {
      cursor = 0;
      done = 0;
      heat = 0;
      scorch = 0;
      tick = 0;
      began = false;
    }
    ++tick;
    if (outcome() != 'p')
      return;
    if (began)
      heat = heat > 2 ? heat - 2 : 0;
    else {
      uintlen_t r = 0;
      for (uintlen_t u{}; u < sw_tasks; ++u)
        r += uintlen_t(!((done >> u) & 1u) && sw_m_layer(done, u) == 1);
      if (r)
        ++heat;
    }
    began = false;
    if (heat >= 8) {
      ++scorch;
      heat = 3;
    }
  }
  std::string digest() const noexcept {
    uintlen_t w = 0, r = 0;
    for (uintlen_t u{}; u < sw_tasks; ++u)
      if (!((done >> u) & 1u)) {
        w = std::max(w, sw_m_layer(done, u));
        r += uintlen_t(sw_m_layer(done, u) == 1);
      }
    return sw_digest_of(cursor, cnt() == sw_tasks ? 0 : w, r, cnt(), heat,
                        scorch, tick, outcome());
  }
};

// >= 500 deterministic seeded checks : random key scripts through the
// real app vs the independent model + the frame audit on each stream .
inline int run_stewline_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  using namespace stewline_detail;
  uint64_t state = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks = 0, fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 1000;
  const std::string bag = "hlabd.,grx";
  for (uintlen_t round{}; round < rounds / 2; ++round) {
    sw_model_t model;
    std::string script;
    for (uintlen_t i = 6 + uintlen_t(sw_next(state) % 25); i--;)
      script += bag[size_t(sw_next(state) % bag.size())];
    std::string frames;
    tui_app_t app = make_stewline_app();
    tui_host_t::run_scripted(app, script, 3, frames);
    for (char k : script)
      model.step(k);
    for (uintlen_t i{}; i < 3; ++i)
      model.step(0);
    const char *why = "";
    ++checks;
    if (sw_last_digest(frames) != model.digest() ||
        !sw_audit_frames(frames, uintlen_t(script.size() + 3), why))
      ++fails;
  }
  std::printf("stewline self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(fails);
}

} // namespace stewline_detail

inline int run_stewline() noexcept {
  return stewline_detail::run_stewline_facts() |
         stewline_detail::run_stewline_selffuzz(1200, 0x737465776c31ULL);
}

} // namespace mjz::graph_ns::test_ns

// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : the cmake wrapper
// ( the generated tus/<slug>.cpp ) calls this face over this program 's
// own run entry ( the historical spelling stays ) .
namespace mjz::graph_ns::test_ns {
inline int
run_test_graph_users_tui_idea_comp_agent_f_usage_stewline(int argc,
                                                          char **argv) {
  (void)argc;
  (void)argv;
  return stewline_detail::run_stewline_facts();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_f_stewline_FILE_
