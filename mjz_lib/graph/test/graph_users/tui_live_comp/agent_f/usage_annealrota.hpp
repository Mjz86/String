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
// usage_annealrota.hpp -- FOUNDRY project 4 : THE ANNEAL ROTA ( the
// color.hpp seat ) . the assay office 's annealing rota -- 12 jobs with
// clash edges ( jobs that may never share an oven ) . the keys move the
// clerk 's pen ( j/k ) , 'x' drops / restores a job from the rota , 'e'
// toggles the clash between the pen 's job and the next one -- and every
// keystroke re-runs the lib 's greedy graph coloring kernel over the
// live jobs : the ovens needed + every job 's oven letter re-shuffle on
// the very next frame . the K4 quartet pins the 4-oven floor ; dropping
// its jobs walks the chromatic count down 4 -> 3 -> 2 .
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_live_comp_agent_f_annealrota_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_live_comp_agent_f_annealrota_FILE_
#include "../../../../color.hpp"
#include "../../../tui_host.hpp"

namespace mjz::graph_ns::test_ns {
namespace annealrota_detail {

using namespace mjz;
using namespace mjz::graph_ns;

inline constexpr uintlen_t ar_jobs = 12;
inline constexpr uintlen_t ar_frame_bytes = uintlen_t(7 + 24 * 81);

struct ar_state_t {
  uintlen_t cursor{};
  bool clash[ar_jobs][ar_jobs]{};
  bool live[ar_jobs]{};
  uintlen_t tick{};
  bool quit{};
  std::string msg{"drop jobs + toggle clashes -- the ovens re-shuffle"};
};

inline void ar_reset(ar_state_t &st) noexcept {
  st.cursor = 0;
  for (uintlen_t a{}; a < ar_jobs; ++a) {
    st.live[a] = true;
    for (uintlen_t b{}; b < ar_jobs; ++b)
      st.clash[a][b] = false;
  }
  // the pinned rota : the J00-J02 triangle , the J04-J07 K4 quartet ( the
  // 4-oven floor ) , the J08-J11 path , the J02-J03 + J03-J04 links .
  const uintlen_t edges[][2] = {{0, 1},  {1, 2},   {0, 2}, {4, 5}, {4, 6},
                                {4, 7},  {5, 6},   {5, 7}, {6, 7}, {8, 9},
                                {9, 10}, {10, 11}, {2, 3}, {3, 4}};
  for (const auto &e : edges) {
    st.clash[e[0]][e[1]] = true;
    st.clash[e[1]][e[0]] = true;
  }
  st.msg = "the rota resets -- the K4 quartet pins 4 ovens";
}

// the live rota : the compacted live jobs + the lib greedy coloring .
struct ar_view_t {
  std::vector<uintlen_t> map{};   // compact -> job
  std::vector<uintlen_t> unmap{}; // job -> compact ( -1 when out )
  std::vector<uintlen_t> colors{};
  uintlen_t ovens{};
  uintlen_t live_count{};
  uintlen_t clash_edges{};
  std::vector<uintlen_t> per_oven{}; // jobs per oven
};

inline void ar_recompute(const ar_state_t &st, ar_view_t &v) noexcept {
  v.map.clear();
  v.unmap.assign(ar_jobs, uintlen_t(-1));
  for (uintlen_t j{}; j < ar_jobs; ++j)
    if (st.live[j]) {
      v.unmap[size_t(j)] = uintlen_t(v.map.size());
      v.map.push_back(j);
    }
  v.live_count = uintlen_t(v.map.size());
  const uintlen_t n = v.live_count;
  std::vector<std::vector<uintlen_t>> rows(n);
  v.clash_edges = 0;
  for (uintlen_t a{}; a < n; ++a)
    for (uintlen_t b{}; b < n; ++b)
      if (st.clash[v.map[size_t(a)]][v.map[size_t(b)]]) {
        rows[size_t(a)].push_back(b);
        ++v.clash_edges;
      }
  v.clash_edges /= 2;
  const auto forest = make_basic_forest<version_t{}>(rows);
  auto [colors, ovens] = color_graph_greedy<version_t{}>(forest);
  v.colors = std::move(colors);
  v.ovens = ovens;
  v.per_oven.assign(n ? n : 1, 0);
  for (uintlen_t a{}; a < n; ++a)
    ++v.per_oven[size_t(v.colors[size_t(a)])];
}

inline void ar_apply_key(ar_state_t &st, char key) noexcept {
  if (st.quit)
    return;
  if (key == 'q') {
    st.quit = true;
    st.msg = "the office closes -- the rota holds its ovens";
    return;
  }
  switch (key) {
  case 'j':
    st.cursor = (st.cursor + 1) % ar_jobs;
    st.msg = "the pen steps down the rota";
    return;
  case 'k':
    st.cursor = (st.cursor + ar_jobs - 1) % ar_jobs;
    st.msg = "the pen steps up the rota";
    return;
  case 'x': {
    st.live[st.cursor] = !st.live[st.cursor];
    st.msg = st.live[st.cursor]
                 ? std::string("the job re-enters the rota")
                 : std::string("the job drops out -- one oven seat "
                               "frees");
    return;
  }
  case 'e': {
    const uintlen_t other = (st.cursor + 1) % ar_jobs;
    st.clash[st.cursor][other] = !st.clash[st.cursor][other];
    st.clash[other][st.cursor] = st.clash[st.cursor][other];
    st.msg = st.clash[st.cursor][other]
                 ? std::string("a clash lands -- the ovens re-shuffle")
                 : std::string("the clash lifts -- the ovens re-shuffle");
    return;
  }
  case '0':
    ar_reset(st);
    return;
  default:
    return; // unknown keys : no state , no flash
  }
}

inline void ar_pad(const std::string &line, std::string &out) noexcept {
  const std::string fixed = line.substr(0, 80);
  out += fixed;
  if (fixed.size() < 80)
    out.append(80 - fixed.size(), ' ');
  out += '\n';
}

inline std::string ar_digest(const ar_state_t &st,
                             const ar_view_t &v) noexcept {
  std::string out = "[D] j";
  out += st.cursor < 10 ? "0" : "";
  out += std::to_string(st.cursor);
  out += " o";
  if (!st.live[st.cursor]) {
    out += "X";
  } else {
    out += std::to_string(v.colors[size_t(v.unmap[size_t(st.cursor)])]);
  }
  out += " O";
  out += std::to_string(v.ovens);
  out += " l";
  out += std::to_string(v.live_count);
  out += " e";
  out += std::to_string(v.clash_edges);
  return out;
}

inline void ar_render(ar_state_t &st, std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  ar_view_t v;
  ar_recompute(st, v);
  const char pulse[4] = {'|', '/', '-', '\\'};
  std::string title = "ANNEALROTA -- the annealing ovens desk ";
  title += pulse[st.tick % 4];
  ar_pad(title, out);
  ar_pad(" keys: j/k=pen  x=drop/restore job  e=toggle clash with next  "
         "0=reset  q=quit",
         out);
  {
    char buf[96];
    std::snprintf(buf, sizeof buf,
                  " pen J%02u   ovens needed %u   live jobs %u   clash edges "
                  "%u   tick %u",
                  unsigned(st.cursor), unsigned(v.ovens),
                  unsigned(v.live_count), unsigned(v.clash_edges),
                  unsigned(st.tick));
    ar_pad(std::string(" ") + buf, out);
  }
  ar_pad(" >> " + st.msg, out);
  for (uintlen_t j{}; j < ar_jobs; ++j) {
    std::string line = " ";
    line += j == st.cursor ? ">" : " ";
    line += " J";
    line += j < 10 ? "0" : "";
    line += std::to_string(j);
    if (!st.live[j]) {
      line += "  OUT        ";
    } else {
      const uintlen_t color = v.colors[size_t(v.unmap[size_t(j)])];
      line += "  oven ";
      line += char('A' + char(color % 26));
      line += "   ";
    }
    // the clash roster ( live neighbors only )
    std::string roster;
    for (uintlen_t b{}; b < ar_jobs; ++b)
      if (st.clash[j][b] && st.live[b] && b != j) {
        roster += "J";
        roster += b < 10 ? "0" : "";
        roster += std::to_string(b);
        roster += " ";
      }
    line += roster;
    ar_pad(line, out);
  }
  ar_pad(" legend: oven A.. the greedy slots  OUT the dropped jobs  the "
         "clashes sit right",
         out);
  {
    std::string ovens = " oven load: ";
    for (uintlen_t c{}; c < v.ovens; ++c) {
      ovens += char('A' + char(c % 26));
      ovens += ":";
      ovens += std::to_string(v.per_oven[size_t(c)]);
      ovens += " ";
    }
    if (v.ovens == 0)
      ovens += "none -- the bench is empty";
    ar_pad(ovens, out);
  }
  {
    std::string gauge = "ovens [";
    for (uintlen_t i{}; i < 16; ++i)
      gauge += i < v.ovens * 2 ? '#' : '.';
    gauge += "]";
    ar_pad(" " + gauge, out);
  }
  ar_pad(" the kernel : color_graph_greedy over the live clash graph ( "
         "undirected CSR )",
         out);
  ar_pad(" " + ar_digest(st, v), out);
  while (out.size() < ar_frame_bytes)
    ar_pad("", out);
  out.resize(ar_frame_bytes);
}

} // namespace annealrota_detail

// the app face : the closure 's captures ARE the state .
inline tui_app_t make_annealrota_app() noexcept {
  annealrota_detail::ar_state_t st{};
  annealrota_detail::ar_reset(st);
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      annealrota_detail::ar_apply_key(st, key);
    ++st.tick;
    annealrota_detail::ar_render(st, io);
    if (st.quit) {
      const std::string bye = "ANNEALROTA closed -- the ovens bank their "
                              "fires ";
      io.replace(uintlen_t(7), 80, bye + std::string(80 - bye.size(), ' '));
      return false;
    }
    return true;
  };
  return app;
}

namespace annealrota_detail {

inline bool ar_audit_frames(const std::string &frames, uintlen_t expect_count,
                            const char *&why) noexcept {
  why = "";
  if (frames.size() % ar_frame_bytes != 0) {
    why = "the frame stream is not whole 1951-byte frames";
    return false;
  }
  const uintlen_t count = uintlen_t(frames.size() / ar_frame_bytes);
  if (count != expect_count) {
    why = "frame count mismatch";
    return false;
  }
  for (uintlen_t frame = 0; frame < count; ++frame) {
    const std::string one =
        frames.substr(size_t(frame) * ar_frame_bytes, ar_frame_bytes);
    if (one.compare(0, 7, "\x1b[2J\x1b[H") != 0) {
      why = "a frame misses the clear-screen prefix";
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
    for (uintlen_t row = 0; row < 24; ++row)
      if (one[uintlen_t(7) + row * 81 + 80] != '\n') {
        why = "a line is not exactly 80 columns";
        return false;
      }
  }
  return true;
}

inline std::string ar_last_digest(const std::string &frames) noexcept {
  if (frames.size() < ar_frame_bytes)
    return "";
  const std::string last =
      frames.substr(frames.size() - ar_frame_bytes, ar_frame_bytes);
  const uintlen_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  const uintlen_t end = last.find('\n', hit);
  std::string out = last.substr(hit, end - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}

// the independent brute : a textbook greedy coloring in the same job
// order -- smallest free slot per job , no lib faces .
inline std::pair<std::vector<uintlen_t>, uintlen_t>
ar_brute_color(const ar_state_t &st) noexcept {
  ar_view_t v;
  ar_recompute(st, v);
  const uintlen_t n = v.live_count;
  std::vector<uintlen_t> colors(n, uintlen_t(-1));
  uintlen_t used = 0;
  for (uintlen_t a{}; a < n; ++a) {
    std::vector<uint8_t> taken(n ? n : 1, 0);
    for (uintlen_t b{}; b < n; ++b)
      if (b != a && st.clash[v.map[size_t(a)]][v.map[size_t(b)]] &&
          colors[size_t(b)] != uintlen_t(-1))
        taken[size_t(colors[size_t(b)])] = 1;
    uintlen_t pick = 0;
    while (pick < n && taken[size_t(pick)])
      ++pick;
    colors[size_t(a)] = pick;
    used = std::max(used, pick + 1);
  }
  return {std::move(colors), used};
}

// the coloring laws : proper ( no clash pair shares an oven ) + the
// count == 1 + the max color + the brute agrees .
inline bool ar_coloring_valid(const ar_state_t &st) noexcept {
  ar_view_t v;
  ar_recompute(st, v);
  const uintlen_t n = v.live_count;
  const auto [brute_colors, brute_used] = ar_brute_color(st);
  if (brute_colors != v.colors || brute_used != v.ovens)
    return false;
  uintlen_t max_color = 0;
  for (uintlen_t a{}; a < n; ++a) {
    for (uintlen_t b = a + 1; b < n; ++b)
      if (st.clash[v.map[size_t(a)]][v.map[size_t(b)]] &&
          v.colors[size_t(a)] == v.colors[size_t(b)])
        return false;
    max_color = std::max(max_color, v.colors[size_t(a)]);
  }
  return v.ovens == (n ? max_color + 1 : uintlen_t(0));
}

inline int ar_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  if (!ok) {
    ++failed;
    std::printf("annealrota: %s ... FAIL\n", desc);
  } else {
    std::printf("annealrota: %s ... PASS\n", desc);
  }
  return ok ? 0 : 1;
}

inline int run_annealrota() {
  int total = 0;
  int failed = 0;
  ar_state_t st{};
  ar_reset(st);
  ar_view_t v;
  ar_recompute(st, v);

  // the pinned rota : the K4 quartet pins the 4-oven floor .
  ar_fact(v.ovens == 4 && v.live_count == 12,
          "the initial rota needs 4 ovens ( the K4 floor )", total, failed);
  ar_fact(v.clash_edges == 14, "the initial rota pins 14 clash edges", total,
          failed);
  {
    bool k4_distinct = true;
    for (uintlen_t a = 4; a < 8; ++a)
      for (uintlen_t b = a + 1; b < 8; ++b)
        k4_distinct = k4_distinct && v.colors[size_t(v.unmap[size_t(a)])] !=
                                         v.colors[size_t(v.unmap[size_t(b)])];
    ar_fact(k4_distinct, "the K4 quartet answers 4 pairwise distinct ovens",
            total, failed);
  }
  {
    bool tri_distinct = true;
    for (uintlen_t a{}; a < 3; ++a)
      for (uintlen_t b = a + 1; b < 3; ++b)
        tri_distinct = tri_distinct && v.colors[size_t(v.unmap[size_t(a)])] !=
                                           v.colors[size_t(v.unmap[size_t(b)])];
    ar_fact(tri_distinct,
            "the J00-J02 triangle answers 3 pairwise distinct ovens", total,
            failed);
  }
  ar_fact(ar_coloring_valid(st),
          "the coloring is proper + the brute greedy agrees ( colors + "
          "count )",
          total, failed);

  // the drop cause-and-effect : dropping one K4 job walks 4 -> 3 .
  {
    ar_state_t t{};
    ar_reset(t);
    t.live[4] = false;
    ar_view_t w;
    ar_recompute(t, w);
    ar_fact(w.ovens == 3 && w.live_count == 11,
            "dropping J04 walks the ovens 4 -> 3", total, failed);
    ar_fact(ar_coloring_valid(t), "the 3-oven rota stays proper + brute-agreed",
            total, failed);
  }
  // dropping the whole quartet walks 3 -> 2 ( the triangle + the path ) .
  {
    ar_state_t t{};
    ar_reset(t);
    for (uintlen_t j = 4; j < 8; ++j)
      t.live[j] = false;
    ar_view_t w;
    ar_recompute(t, w);
    ar_fact(w.ovens == 3 && w.live_count == 8,
            "dropping the whole quartet holds 3 ovens ( the J00-J02 "
            "triangle floor )",
            total, failed);
  }
  // the clash cause-and-effect : on the bare path ( the others dropped )
  // a clash J08-J11 closes a 4-cycle -- 2 ovens still hold it ; a
  // further clash J08-J10 lifts it to 3 .
  {
    ar_state_t t{};
    ar_reset(t);
    for (uintlen_t j = 0; j < 8; ++j)
      t.live[j] = false;
    t.clash[8][11] = true;
    t.clash[11][8] = true;
    ar_view_t w;
    ar_recompute(t, w);
    ar_fact(w.ovens == 2 && ar_coloring_valid(t),
            "the closed 4-cycle ( J08-J09-J10-J11-J08 ) holds at 2 ovens",
            total, failed);
    t.clash[8][10] = true;
    t.clash[10][8] = true;
    ar_view_t w2;
    ar_recompute(t, w2);
    ar_fact(w2.ovens == 3, "clashing J08-J10 lifts the cycle to 3 ovens", total,
            failed);
  }

  // the interactivity gate : the frames CHANGE under the keys .
  {
    tui_app_t app_a = make_annealrota_app();
    tui_app_t app_b = make_annealrota_app();
    std::string fa{}, fb{};
    tui_host_t::run_scripted(app_a, "jjjjx", 0, fa);
    tui_host_t::run_scripted(app_b, "jjjje", 0, fb);
    ar_fact(fa != fb,
            "a drop key apart from a clash key answers "
            "different frames",
            total, failed);
    const std::string da = ar_last_digest(fa);
    const std::string db = ar_last_digest(fb);
    ar_fact(da.find("oX") != std::string::npos &&
                db.find("O4") != std::string::npos,
            "the drop script ends with J04 OUT + the clash script holds 4 "
            "ovens",
            total, failed);
  }
  {
    tui_app_t app = make_annealrota_app();
    std::string f0{}, f1{};
    tui_host_t::run_scripted(app, "", 1, f0);
    tui_host_t::run_scripted(app, "x", 0, f1);
    ar_fact(f0 != f1,
            "the drop key changes the frame ( one key , one "
            "re-color )",
            total, failed);
  }

  // the frame audit : 12 frames , 24x80 , CSI-clean .
  {
    tui_app_t app = make_annealrota_app();
    std::string frames{};
    const uintlen_t steps =
        tui_host_t::run_scripted(app, "jjjjxjjjjxjj", 0, frames);
    const char *why = "";
    ar_fact(steps == 12 && ar_audit_frames(frames, 12, why),
            "the 12-frame audit ( 24x80 , clear-screen , CSI-clean )", total,
            failed);
    if (steps != 12 || !ar_audit_frames(frames, 12, why))
      std::printf("annealrota: audit why: %s ( steps %u )\n", why,
                  unsigned(steps));
    const std::string dig = ar_last_digest(frames);
    ar_fact(dig.find("l10") != std::string::npos &&
                dig.find("O3") != std::string::npos,
            "the last frame pins 10 live jobs + 3 ovens", total, failed);
  }

  // the self-fuzz : LCG rotas -- random key scripts vs the state model
  // + the coloring laws ( proper + brute-agreed ) + the frame law .
  {
    uintlen_t checks = 0;
    uintlen_t fails = 0;
    uint64_t state = 0x616e6e65616cull;
    const auto next = [&state]() noexcept {
      state = state * 6364136223846793005ull + 1442695040888963407ull;
      return state >> 33;
    };
    for (uintlen_t round{}; round < 300; ++round) {
      std::string script;
      const uintlen_t n = 4 + uintlen_t(next() % 12);
      for (uintlen_t i{}; i < n; ++i) {
        static const char pool[8] = {'j', 'k', 'x', 'e', '0', 'z', 'a', 'q'};
        script += pool[next() % 8];
      }
      ar_state_t model{};
      ar_reset(model);
      uintlen_t applied{};
      for (char key : script) {
        if (key == 'q')
          break;
        ar_apply_key(model, key);
        ++applied;
      }
      tui_app_t app = make_annealrota_app();
      std::string frames{};
      tui_host_t::run_scripted(app, script, 0, frames);
      // arm A : the frame law ( count + 24x80 + CSI-clean ) .
      const char *why = "";
      ++checks;
      if (!ar_audit_frames(frames, applied, why))
        ++fails;
      // arm B : the app 's last digest vs the model 's fields .
      const std::string dig = ar_last_digest(frames);
      ar_view_t w;
      ar_recompute(model, w);
      const std::string want = ar_digest(model, w);
      ++checks;
      if (applied && dig != want)
        ++fails;
      // arm C : the coloring laws on the final rota .
      ++checks;
      if (!ar_coloring_valid(model))
        ++fails;
    }
    std::printf("self-fuzz: %u checks, %u fails\n", unsigned(checks),
                unsigned(fails));
    if (fails)
      ++failed;
  }

  std::printf("annealrota: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}

} // namespace annealrota_detail

using annealrota_detail::run_annealrota;
} // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int
run_test_graph_users_tui_live_comp_agent_f_usage_annealrota(int argc,
                                                            char **argv) {
  (void)argc;
  (void)argv;
  return run_annealrota();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_live_comp_agent_f_annealrota_FILE_
