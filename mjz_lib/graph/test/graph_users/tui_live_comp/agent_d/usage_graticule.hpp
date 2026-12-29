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
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
DEALINGS IN THE SOFTWARE.
*/
// usage_graticule.hpp -- GRATICULE ( the cartographer 's garret , the
// coloring desk ) : the province palette . twelve provinces on a 3x4
// map , the neighbor net plus two strait crossings ; THE KEYS paint
// ( every stroke mutates the palette ) and the desk re-answers live :
// the conflict sweep re-runs over the live CSR on EVERY keypress ,
// and the house brushes re-paint from scratch -- the lib 's greedy
// ( color_graph_greedy , the iota order ) and the chordal brush
// ( color_chordal_graph , the maximum-cardinality order ) . the game :
// paint all twelve with no two neighbors alike and BEAT the house 's
// greedy count .
#ifndef MJZ_SRC_TUI_LIVE_AGENT_D_GRATICULE_FILE_
#define MJZ_SRC_TUI_LIVE_AGENT_D_GRATICULE_FILE_
#include "../../../../color.hpp"
#include "../../../tui_host.hpp"
#include "agent_d_common.hpp"

//
namespace mjz::graph_ns::test_ns {
namespace gc_detail {

using namespace mjz;
using namespace mjz::graph_ns;

inline constexpr uintlen_t gc_rows_v = 3;
inline constexpr uintlen_t gc_cols_v = 4;
inline constexpr uintlen_t gc_provinces_v = gc_rows_v * gc_cols_v;
inline constexpr uintlen_t gc_palette_v = 5;
inline constexpr uintlen_t gc_diagonals_v = 2;

inline constexpr uintlen_t gc_node(uintlen_t r, uintlen_t c) noexcept {
  return r * gc_cols_v + c;
}
inline const char *const gc_names_v[gc_provinces_v] = {
    "cape", "dunes", "marsh", "fell",  "moor",   "wold",
    "down", "weald", "heath", "firth", "skerry", "bight"};
// the strait crossings : ( 0,0 )-( 1,1 ) and ( 1,1 )-( 2,2 )
inline constexpr uintlen_t gc_diag_v[gc_diagonals_v][2] = {{0, 5}, {5, 10}};

inline std::vector<std::vector<uintlen_t>> gc_map_rows() {
  std::vector<std::vector<uintlen_t>> rows(gc_provinces_v);
  for (uintlen_t r = 0; r < gc_rows_v; r++)
    for (uintlen_t c = 0; c + 1 < gc_cols_v; c++) {
      rows[gc_node(r, c)].push_back(gc_node(r, c + 1));
      rows[gc_node(r, c + 1)].push_back(gc_node(r, c));
    }
  for (uintlen_t r = 0; r + 1 < gc_rows_v; r++)
    for (uintlen_t c = 0; c < gc_cols_v; c++) {
      rows[gc_node(r, c)].push_back(gc_node(r + 1, c));
      rows[gc_node(r + 1, c)].push_back(gc_node(r, c));
    }
  for (const auto &d : gc_diag_v) {
    rows[size_t(d[0])].push_back(d[1]);
    rows[size_t(d[1])].push_back(d[0]);
  }
  return rows;
}

struct gc_state_t {
  uintlen_t r{1}, c{1}; // the painter cursor
  uintlen_t paint[gc_provinces_v]{};
  bool overlay{false};
  bool quit{};
  uintlen_t tick{};
  std::string msg{"the graticule opens -- twelve provinces , no paint yet"};
};

inline void gc_load(gc_state_t &st) noexcept {
  st.r = 1;
  st.c = 1;
  for (uintlen_t i = 0; i < gc_provinces_v; i++)
    st.paint[i] = 0;
  st.overlay = false;
  st.quit = false;
  st.tick = 0;
  st.msg = "the graticule opens -- twelve provinces , no paint yet";
}

/* the live view : the conflict sweep over the LIVE palette + the house
   brushes re-painted from scratch ( the lib ride ) */
struct gc_view_t {
  uintlen_t painted{};   // nonzero paints
  uintlen_t used{};      // distinct nonzero paints in use
  uintlen_t conflicts{}; // adjacent equal nonzero paints
  uintlen_t greedy_count{};
  uintlen_t chordal_count{};
  char outcome{'p'};
};

inline void gc_recompute(const gc_state_t &st, gc_view_t &v) noexcept {
  const std::vector<std::vector<uintlen_t>> rows = gc_map_rows();
  const traversal_result_t<> net = make_basic_forest(rows);
  const auto greedy = color_graph_greedy(net);
  const auto chordal = color_chordal_graph(net);
  v.greedy_count = greedy.second;
  v.chordal_count = chordal.second;
  v.painted = 0;
  for (uintlen_t i = 0; i < gc_provinces_v; i++)
    v.painted += uintlen_t(st.paint[i] != 0);
  uintlen_t seen_mask = 0;
  for (uintlen_t i = 0; i < gc_provinces_v; i++)
    if (st.paint[i])
      seen_mask |= uint32_t(1) << st.paint[i];
  v.used = uintlen_t(__builtin_popcount(seen_mask));
  v.conflicts = 0;
  for (uintlen_t i = 0; i < gc_provinces_v; i++)
    for (const uintlen_t j : rows[size_t(i)])
      if (i < j && st.paint[i] != 0 && st.paint[i] == st.paint[j])
        ++v.conflicts;
  v.outcome = (v.painted == gc_provinces_v && v.conflicts == 0) ? 'W' : 'p';
}

inline std::string gc_digest(const gc_state_t &st) noexcept {
  gc_view_t v;
  gc_recompute(st, v);
  char buf[96];
  std::string paints = "p";
  for (uintlen_t i = 0; i < gc_provinces_v; i++)
    paints += char('0' + int(st.paint[i]));
  std::snprintf(buf, sizeof buf, "[G] c%llu,%llu %s u%llu f%llu a%llu o%u O %c",
                (unsigned long long)st.r, (unsigned long long)st.c,
                paints.c_str(), (unsigned long long)v.used,
                (unsigned long long)v.conflicts,
                (unsigned long long)v.greedy_count,
                unsigned(st.overlay ? 1u : 0u), v.outcome);
  return std::string(buf);
}

inline void gc_apply_key(gc_state_t &st, char key) noexcept {
  if (st.quit)
    return;
  if (key == 'q') {
    st.quit = true;
    return;
  }
  if (key == 'r') {
    gc_load(st);
    st.msg = "the graticule resets -- the palette washed clean";
    return;
  }
  if (key == 'm') {
    st.overlay = !st.overlay;
    st.msg = st.overlay ? "the neighbor-net overlay on -- the straits marked"
                        : "the neighbor-net overlay off";
    return;
  }
  if (key == 'n') {
    for (uintlen_t i = 0; i < gc_provinces_v; i++)
      st.paint[i] = 0;
    st.msg = "the palette washes -- every province bare";
    return;
  }
  if (key == 'h' || key == 'a' || key == '4') {
    if (st.c == 0) {
      st.msg = "the map 's west edge -- no province further west";
      return;
    }
    --st.c;
    st.msg = "the brush walks west";
    return;
  }
  if (key == 'l' || key == 'd' || key == '6') {
    if (st.c + 1 >= gc_cols_v) {
      st.msg = "the map 's east edge -- no province further east";
      return;
    }
    ++st.c;
    st.msg = "the brush walks east";
    return;
  }
  if (key == 'k' || key == 'w' || key == '8') {
    if (st.r == 0) {
      st.msg = "the map 's north edge -- no province further north";
      return;
    }
    --st.r;
    st.msg = "the brush walks north";
    return;
  }
  if (key == 'j' || key == 's' || key == '2') {
    if (st.r + 1 >= gc_rows_v) {
      st.msg = "the map 's south edge -- no province further south";
      return;
    }
    ++st.r;
    st.msg = "the brush walks south";
    return;
  }
  if (key == 'c') { // the next paint on the palette
    st.paint[gc_node(st.r, st.c)] =
        (st.paint[gc_node(st.r, st.c)] + 1) % (gc_palette_v + 1);
    st.msg = std::string(gc_names_v[gc_node(st.r, st.c)]) + " takes paint " +
             std::to_string(unsigned(st.paint[gc_node(st.r, st.c)]));
    return;
  }
  if (key == 'v') { // the previous paint on the palette
    st.paint[gc_node(st.r, st.c)] =
        (st.paint[gc_node(st.r, st.c)] + gc_palette_v) % (gc_palette_v + 1);
    st.msg = std::string(gc_names_v[gc_node(st.r, st.c)]) + " takes paint " +
             std::to_string(unsigned(st.paint[gc_node(st.r, st.c)]));
    return;
  }
  if (key == 'g') { // the house 's greedy brush ( iota order )
    const std::vector<std::vector<uintlen_t>> rows = gc_map_rows();
    const auto greedy = color_graph_greedy(make_basic_forest(rows));
    for (uintlen_t i = 0; i < gc_provinces_v; i++)
      st.paint[i] = greedy.first[i] + 1;
    st.msg = "the greedy brush paints " +
             std::to_string(unsigned(greedy.second)) +
             " colors -- conflict-free";
    return;
  }
  if (key == 'p') { // the house 's chordal brush ( MCS order )
    const std::vector<std::vector<uintlen_t>> rows = gc_map_rows();
    const auto chordal = color_chordal_graph(make_basic_forest(rows));
    for (uintlen_t i = 0; i < gc_provinces_v; i++)
      st.paint[i] = chordal.first[i] + 1;
    st.msg = "the chordal brush paints " +
             std::to_string(unsigned(chordal.second)) + " colors";
    return;
  }
  // unknown keys are ignored ( no state , no flash )
}

/* ------------------------------------------------------------------ the
   independent brute : a plain greedy ( the iota order , the smallest
   free paint per province ) -- no shared code with the lib 's kernels */
inline std::pair<std::vector<uintlen_t>, uintlen_t>
gc_brute_greedy(const std::vector<std::vector<uintlen_t>> &rows) noexcept {
  const uintlen_t n = uintlen_t(rows.size());
  std::vector<uintlen_t> color(n, 0);
  uintlen_t count = 0;
  for (uintlen_t i = 0; i < n; i++) {
    bool used[64]{};
    for (const uintlen_t j : rows[size_t(i)])
      if (j < i)
        used[color[size_t(j)]] = true;
    uintlen_t pick = 0;
    while (pick < 64 && used[pick])
      ++pick;
    color[size_t(i)] = pick;
    if (pick + 1 > count)
      count = pick + 1;
  }
  return {color, count};
}

/* ------------------------------------------------------------------ the
   render : 24 rows x 80 columns , recomputed per step */
inline void gc_render(const gc_state_t &st, std::string &out) {
  out.clear();
  out += "\x1b[2J\x1b[H";
  char buf[96];
  std::snprintf(buf, sizeof buf,
                "GRATICULE -- the province coloring desk -- tick %llu",
                (unsigned long long)st.tick);
  dlv_row(out, buf);
  dlv_row(out, "keys: hjkl walk  c/v paint  g greedy brush  p chordal brush"
               "  n wash  m net  r reset  q quit");
  dlv_row(out, std::string(" >> ") + st.msg.substr(0, 72));
  gc_view_t v;
  gc_recompute(st, v);
  for (uintlen_t r = 0; r < gc_rows_v; r++) {
    std::string line = "  ";
    for (uintlen_t c = 0; c < gc_cols_v; c++) {
      const uintlen_t node = gc_node(r, c);
      line += char(r == st.r && c == st.c ? '[' : ' ');
      line += gc_names_v[node][0];
      line += char('0' + int(st.paint[node]));
      line += char(r == st.r && c == st.c ? ']' : ' ');
      if (c + 1 < gc_cols_v)
        line += '=';
    }
    dlv_row(out, line);
    if (r + 1 < gc_rows_v) {
      std::string vert = "  ";
      for (uintlen_t c = 0; c < gc_cols_v; c++) {
        vert +=
            char(st.overlay && gc_diag_v[0][0] == gc_node(r, c) ? '/' : '|');
        vert += "   ";
      }
      dlv_row(out, vert);
    }
  }
  dlv_row(out, "");
  {
    std::string cl = " straits:";
    for (const auto &d : gc_diag_v) {
      cl += " ";
      cl += gc_names_v[size_t(d[0])];
      cl += "-";
      cl += gc_names_v[size_t(d[1])];
    }
    dlv_row(out, st.overlay ? cl : " straits: ( m shows the crossings )");
  }
  std::snprintf(buf, sizeof buf,
                "census : painted %llu/12 , colors in use %llu , conflicts"
                " %llu -- house greedy %llu , chordal %llu",
                (unsigned long long)v.painted, (unsigned long long)v.used,
                (unsigned long long)v.conflicts,
                (unsigned long long)v.greedy_count,
                (unsigned long long)v.chordal_count);
  dlv_row(out, buf);
  dlv_row(out,
          v.outcome == 'W'
              ? "THE PALETTE SINGS -- the graticule is solved"
              : "the contract : paint all twelve , no two neighbors alike");
  dlv_bar(out, "the painted provinces", v.painted, gc_provinces_v, '#');
  dlv_bar(out, "the conflicts", v.conflicts, gc_provinces_v, '!');
  dlv_row(out, "paints: 0 bare  1..5 palette  = neighbor  | strait-adjacent");
  dlv_row(out, gc_digest(st));
  while (std::ranges::count(out, '\n') < int(dlv_frame_rows_v))
    dlv_row(out, "");
}

} // namespace gc_detail

/* the app face : the closure 's captures ARE the state . */
inline tui_app_t make_graticule_app() noexcept {
  gc_detail::gc_state_t st{};
  gc_detail::gc_load(st);
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (const char key : io)
      gc_detail::gc_apply_key(st, key);
    ++st.tick;
    gc_detail::gc_render(st, io);
    if (st.quit) {
      const std::string bye =
          "GRATICULE closed -- the palette keeps its paints";
      io.replace(
          uintlen_t(7), 80,
          std::string(80, ' ').replace((80 - bye.size()) / 2, bye.size(), bye));
      return false;
    }
    return true;
  };
  return app;
}

/* ------------------------------------------------------------------ the
   suite : the pinned facts + the self-fuzz + the frame audit */
inline int run_graticule() {
  using namespace gc_detail;
  dlv_facts_t facts{"graticule"};
  const gc_state_t base = [] {
    gc_state_t st{};
    gc_load(st);
    return st;
  }();
  const std::vector<std::vector<uintlen_t>> rows = gc_map_rows();
  const traversal_result_t<> net = make_basic_forest(rows);
  const auto greedy = color_graph_greedy(net);
  const auto chordal = color_chordal_graph(net);
  const auto brute = gc_brute_greedy(rows);
  gc_view_t v;
  gc_recompute(base, v);

  facts.check_val("the map holds twelve provinces", net.node_count(), 12);
  facts.check_val("the neighbor net holds 38 threads ( 19 pairs x 2 arcs )",
                  net.edge_count(), 38);
  facts.check("the neighbor net is a clean graph (is_graph)", net.is_graph());
  facts.check_val("the house greedy brush paints three colors", greedy.second,
                  3);
  facts.check("the lib greedy agrees with the plain brute greedy",
              greedy.first == brute.first && greedy.second == brute.second);
  facts.check_val("the chordal brush paints three colors", chordal.second, 3);
  facts.check("the greedy brush is conflict-free ( valid coloring )", [&] {
    for (uintlen_t i = 0; i < gc_provinces_v; i++)
      for (const uintlen_t j : rows[size_t(i)])
        if (greedy.first[i] == greedy.first[j])
          return false;
    return true;
  }());
  facts.check("the chordal brush is conflict-free too", [&] {
    for (uintlen_t i = 0; i < gc_provinces_v; i++)
      for (const uintlen_t j : rows[size_t(i)])
        if (chordal.first[i] == chordal.first[j])
          return false;
    return true;
  }());
  facts.check("the baseline digest is pinned",
              gc_digest(base) ==
                  std::string("[G] c1,1 p000000000000 u0 f0 a3 o0 O p"));

  /* the interactive gates */
  const char *why = "";
  {
    std::string fa{}, fb{}, fc{}, fd{}, fe{};
    tui_app_t a = make_graticule_app();
    tui_app_t b = make_graticule_app();
    tui_app_t c = make_graticule_app();
    tui_app_t d = make_graticule_app();
    tui_app_t e = make_graticule_app();
    tui_host_t::run_scripted(a, "c", 2, fa);
    tui_host_t::run_scripted(b, "g", 2, fb);
    tui_host_t::run_scripted(c, "p", 2, fc);
    tui_host_t::run_scripted(d, "n", 2, fd);
    tui_host_t::run_scripted(e, "m", 2, fe);
    facts.check("script 'c' vs 'g' answer different frame streams", fa != fb);
    facts.check("script 'c' vs 'p' answer different frame streams", fa != fc);
    facts.check("script 'g' vs 'n' answer different frame streams", fb != fd);
    facts.check("script 'p' vs 'm' answer different frame streams", fc != fe);
    facts.check("script 'c' audits as 3 clean 24x80 frames",
                dlv_audit_frames(fa, 3, why));
    facts.check("'c' paints the wold with paint one ( u lifts to 1 )",
                dlv_last_digest(fa, "G") ==
                    std::string("[G] c1,1 p000001000000 u1 f0 a3 o0 O p"));
    facts.check("'g' runs the greedy brush ( three colors , conflict-free )",
                dlv_last_digest(fb, "G") ==
                    std::string("[G] c1,1 p121223211212 u3 f0 a3 o0 O W"));
    facts.check("'p' runs the chordal brush ( three colors , same palette )",
                dlv_last_digest(fc, "G") ==
                    std::string("[G] c1,1 p121223211212 u3 f0 a3 o0 O W"));
    facts.check("'n' washes the palette ( nothing changes at zero )",
                dlv_last_digest(fd, "G") ==
                    std::string("[G] c1,1 p000000000000 u0 f0 a3 o0 O p"));
    facts.check("'m' flips the net overlay bit alone",
                dlv_last_digest(fe, "G") ==
                    std::string("[G] c1,1 p000000000000 u0 f0 a3 o1 O p"));
  }
  {
    /* the conflict lesson : paint two strait neighbors alike */
    std::string fcf{};
    tui_app_t a = make_graticule_app();
    tui_host_t::run_scripted(a, "kkcjc", 1, fcf); // dunes and wold both paint 1
    facts.check("painting two neighbors alike raises a conflict",
                dlv_last_digest(fcf, "G") ==
                    std::string("[G] c1,1 p010001000000 u1 f1 a3 o0 O p"));
  }
  {
    /* the played win : the chordal brush beats the greedy count */
    std::string fw{};
    tui_app_t a = make_graticule_app();
    tui_host_t::run_scripted(a, "p", 2, fw);
    facts.check("the chordal brush 's palette sings ( the graticule solved )",
                dlv_last_digest(fw, "G") ==
                    std::string("[G] c1,1 p121223211212 u3 f0 a3 o0 O W"));
  }
  {
    std::string fz{};
    tui_app_t a = make_graticule_app();
    tui_host_t::run_scripted(a, "zyz19", 1, fz);
    facts.check("unknown keys leave the state alone",
                dlv_last_digest(fz, "G") ==
                    std::string("[G] c1,1 p000000000000 u0 f0 a3 o0 O p"));
  }
  {
    std::string fq{};
    tui_app_t a = make_graticule_app();
    const uintlen_t steps = tui_host_t::run_scripted(a, "q", 0, fq);
    facts.check("'q' quits on its own step ( steps == 0 )", steps == 0);
    facts.check("the quitting step streams no frame", fq.empty());
  }
  {
    std::string fe{};
    tui_app_t a = make_graticule_app();
    tui_host_t::run_scripted(a, "", 3, fe);
    facts.check("three idle ticks render three clean frames",
                dlv_audit_frames(fe, 3, why));
    facts.check("idle ticks keep the baseline digest",
                dlv_last_digest(fe, "G") ==
                    std::string("[G] c1,1 p000000000000 u0 f0 a3 o0 O p"));
  }
  {
    std::string fr{};
    tui_app_t a = make_graticule_app();
    tui_host_t::run_scripted(a, "cvgpncjmrlh", 1, fr);
    facts.check("reset after an eleven-key scramble answers the baseline",
                dlv_last_digest(fr, "G") ==
                    std::string("[G] c1,1 p000000000000 u0 f0 a3 o0 O p"));
  }
  {
    std::string fs{};
    tui_app_t a = make_graticule_app();
    tui_host_t::run_scripted(a, "cc", 10, fs);
    facts.check("a two-stroke painting settles into 12 clean frames",
                dlv_audit_frames(fs, 12, why));
    facts.check("'cc' walks the wold 's paint to two",
                dlv_last_digest(fs, "G") ==
                    std::string("[G] c1,1 p000002000000 u1 f0 a3 o0 O p"));
  }
  {
    tui_app_t a = make_graticule_app();
    tui_host_t host{};
    std::string cap{};
    host.run_piped(a, "c", 12, cap);
    facts.check("the piped capture holds whole frames only",
                cap.size() % dlv_frame_bytes_v == 0);
    facts.check("the piped capture starts with the clear-screen escape",
                cap.compare(0, 7, "\x1b[2J\x1b[H") == 0);
    facts.check("the piped capture holds >= 3 frames",
                cap.size() / dlv_frame_bytes_v >= 3);
    facts.check("the piped last frame lands the paint or the pre-race "
                "baseline",
                dlv_last_digest(cap, "G") ==
                        std::string("[G] c1,1 p000001000000 u1 f0 a3 o0 O p") ||
                    dlv_last_digest(cap, "G") ==
                        std::string("[G] c1,1 p000000000000 u0 f0 a3 o0 O p"));
  }

  /* the self-fuzz : random maps -- the lib greedy vs the plain brute ,
     the chordal validity , and whole random key scripts replayed
     app-vs-model */
  {
    dlv_fuzz_t fuzz;
    dlv_rng_t rng;
    const char pool[13] = {'h', 'j', 'k', 'l', 'c', 'v', 'g',
                           'n', 'm', 'r', 'z', 'y', 'w'};
    for (uintlen_t trial = 0; trial < 320; ++trial) {
      const uintlen_t n = 12;
      std::vector<std::vector<uintlen_t>> frows(n);
      for (uintlen_t i = 0; i < n; i++)
        for (uintlen_t j = i + 1; j < n; j++)
          if (rng.pick(3) == 0) {
            frows[size_t(i)].push_back(j);
            frows[size_t(j)].push_back(i);
          }
      const traversal_result_t<> fnet = make_basic_forest(frows);
      const auto fgreedy = color_graph_greedy(fnet);
      const auto fchordal = color_chordal_graph(fnet);
      const auto fbrute = gc_brute_greedy(frows);
      fuzz.note(fgreedy.first == fbrute.first);
      fuzz.note(fgreedy.second == fbrute.second);
      /* validity : no adjacent provinces share a color ( both brushes ) */
      {
        bool ok_g = true, ok_c = true;
        for (uintlen_t i = 0; i < n; i++)
          for (const uintlen_t j : frows[size_t(i)]) {
            ok_g = ok_g && fgreedy.first[i] != fgreedy.first[j];
            ok_c = ok_c && fchordal.first[i] != fchordal.first[j];
          }
        fuzz.note(ok_g);
        fuzz.note(ok_c);
        fuzz.note(fchordal.second >= 1 && fchordal.second <= n);
      }
      /* the app-vs-model replay */
      if ((trial & 3u) == 0u) {
        std::string script{};
        const uintlen_t len = uintlen_t(1 + rng.pick(16));
        for (uintlen_t i = 0; i < len; i++)
          script += pool[rng.pick(13)];
        tui_app_t app = make_graticule_app();
        std::string frames{};
        tui_host_t::run_scripted(app, script, 1, frames);
        gc_state_t m{};
        gc_load(m);
        for (const char k : script) {
          if (k == 'r')
            gc_load(m);
          else if (k == 'q')
            m.quit = true;
          else if (k == 'm')
            m.overlay = !m.overlay;
          else if (k == 'n') {
            for (uintlen_t i = 0; i < gc_provinces_v; i++)
              m.paint[i] = 0;
          } else if (k == 'h' || k == 'a' || k == '4') {
            if (m.c)
              --m.c;
          } else if (k == 'l' || k == 'd' || k == '6') {
            if (m.c + 1 < gc_cols_v)
              ++m.c;
          } else if (k == 'k' || k == 'w' || k == '8') {
            if (m.r)
              --m.r;
          } else if (k == 'j' || k == 's' || k == '2') {
            if (m.r + 1 < gc_rows_v)
              ++m.r;
          } else if (k == 'c') {
            m.paint[gc_node(m.r, m.c)] =
                (m.paint[gc_node(m.r, m.c)] + 1) % (gc_palette_v + 1);
          } else if (k == 'v') {
            m.paint[gc_node(m.r, m.c)] =
                (m.paint[gc_node(m.r, m.c)] + gc_palette_v) %
                (gc_palette_v + 1);
          } else if (k == 'g') {
            const auto b2 = gc_brute_greedy(gc_map_rows());
            for (uintlen_t i = 0; i < gc_provinces_v; i++)
              m.paint[i] = b2.first[i] + 1;
          }
        }
        fuzz.note(dlv_last_digest(frames, "G") == gc_digest(m));
        fuzz.note(frames.size() % dlv_frame_bytes_v == 0);
      }
    }
    fuzz.finish("graticule");
    facts.check("the self-fuzz closes with zero fails", !fuzz.fails);
  }

  return int(facts.finish());
}

} // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int
run_test_graph_users_tui_live_comp_agent_d_usage_graticule(int argc,
                                                           char **argv) {
  (void)argc;
  (void)argv;
  return run_graticule();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_TUI_LIVE_AGENT_D_GRATICULE_FILE_
