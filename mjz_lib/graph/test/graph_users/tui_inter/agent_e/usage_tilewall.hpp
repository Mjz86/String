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
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_e_tilewall_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_e_tilewall_FILE_
#include "../../../../../byte_str/formatting/format.hpp"
#include "../../../../scc_analysis.hpp"
#include "../../../tui_host.hpp"

// PUZZLE SOLVER'S DESK project 3 -- TILEWALL ( agent_e , the SCC family ) :
// a five-tile slide on a 3x2 board . every slide is a swap along an arc
// of the move digraph , and every frame the lib 's
// calculate_strongly_connected_components_canon_analysis re-runs over the
// live cell digraph : the condensation answers the CHAMBER question ( a
// split board can never bring the tiles together ) and on the pristine
// board the classic inversion-parity criterion ( the 15-puzzle theorem ,
// pinned against a full 720-state BFS oracle in the facts ) answers the
// PARITY question . raise walls with ' w ' and watch the SCC condensation
// tear the board into chambers under your eyes . the state rides the
// closure 's captures ( cause : the keys ; effect : the frame ) .
namespace mjz::graph_ns::test_ns {
namespace tilewall_detail {

using namespace mjz;
using namespace mjz::graph_ns;

inline constexpr uintlen_t tilewall_cells = 6;
inline constexpr uintlen_t tilewall_frame_bytes = uintlen_t(7 + 24 * 81);
inline constexpr uintlen_t tilewall_pairs = 7;
// the adjacency canon : 4 horizontal pairs then 3 vertical pairs
inline constexpr uintlen_t tilewall_pair_a[tilewall_pairs] = {0, 1, 3, 4,
                                                              0, 1, 2};
inline constexpr uintlen_t tilewall_pair_b[tilewall_pairs] = {1, 2, 4, 5,
                                                              3, 4, 5};
inline constexpr const char *tilewall_goal = "ABCDEF"; // F = the blank

inline void tilewall_pad(const std::string &line, std::string &out) noexcept {
  const std::string fixed = line.substr(0, 80);
  out += fixed;
  if (fixed.size() < 80)
    out.append(80 - fixed.size(), ' ');
  out += '\n';
}

template <class StrT>
inline std::string tilewall_std_str(const StrT &s) noexcept {
  return std::string(s.data(), s.data() + s.length());
}

// the blank sits on the cell whose glyph is F
inline uintlen_t tilewall_blank_of(const std::string &tiles) noexcept {
  return uintlen_t(tiles.find('F'));
}

// the classic inversion count over the TILE letters ( the blank skipped )
inline uintlen_t tilewall_inversions(const std::string &tiles) noexcept {
  uintlen_t inv = 0;
  for (uintlen_t i = 0; i < tiles.size(); ++i) {
    if (tiles[i] == 'F')
      continue;
    for (uintlen_t j = i + 1; j < tiles.size(); ++j) {
      if (tiles[j] == 'F')
        continue;
      if (tiles[i] > tiles[j])
        ++inv;
    }
  }
  return inv;
}

// the shared move map : dir 0 left , 1 down , 2 right , 3 up ( hjkl )
inline constexpr int tilewall_dirs[4][2] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}};

inline bool tilewall_adjacent(uintlen_t a, uintlen_t b) noexcept {
  for (uintlen_t p = 0; p < tilewall_pairs; ++p)
    if ((tilewall_pair_a[p] == a && tilewall_pair_b[p] == b) ||
        (tilewall_pair_a[p] == b && tilewall_pair_b[p] == a))
      return true;
  return false;
}

inline bool
tilewall_walled(const std::array<unsigned char, tilewall_pairs> &walls,
                uintlen_t a, uintlen_t b) noexcept {
  for (uintlen_t p = 0; p < tilewall_pairs; ++p)
    if ((tilewall_pair_a[p] == a && tilewall_pair_b[p] == b) ||
        (tilewall_pair_a[p] == b && tilewall_pair_b[p] == a))
      return walls[p] != 0;
  return false;
}

struct tilewall_state_t {
  std::string tiles{"BAEDCF"};
  std::array<unsigned char, tilewall_pairs> walls{};
  uintlen_t slides{};
  uintlen_t walls_up{};
  bool wall_mode{};
  bool overlay{};
  char outcome{
      'p'}; // p open , W solved , L parity-locked , C chamber , w walled
  std::string msg{"slide to ABC/DE_ -- the SCC watches the chambers"};
  bool quit{};
  uintlen_t tick{};
};

inline void tilewall_load(tilewall_state_t &st) noexcept {
  st.tiles = "BAEDCF";
  st.walls.fill(0);
  st.slides = 0;
  st.walls_up = 0;
  st.wall_mode = false;
  st.overlay = false;
  st.outcome = 'p';
  st.msg = "slide to ABC/DE_ -- the SCC watches the chambers";
  st.quit = false;
}

// the live recompute : the cell digraph + one lib SCC canon ride .
struct tilewall_view_t {
  scc_analysis_t<> an{};
  std::vector<std::vector<uintlen_t>> rows{};
  uintlen_t comps{};
  uintlen_t cond_arcs{};
};

inline void tilewall_recompute(const tilewall_state_t &st,
                               tilewall_view_t &v) noexcept {
  v.rows.assign(tilewall_cells, {});
  for (uintlen_t p = 0; p < tilewall_pairs; ++p)
    if (!st.walls[p]) {
      v.rows[tilewall_pair_a[p]].push_back(tilewall_pair_b[p]);
      v.rows[tilewall_pair_b[p]].push_back(tilewall_pair_a[p]);
    }
  v.an = calculate_strongly_connected_components_canon_analysis(
      make_basic_forest(v.rows));
  v.comps = v.an.sccs.node_count();
  v.cond_arcs = v.an.dag_of_sccs.edge_count();
}

// the verdict : solved > chamber ( SCC ) > parity ( pristine only ) .
inline char tilewall_verdict(const tilewall_state_t &st,
                             const tilewall_view_t &v) noexcept {
  if (st.tiles == tilewall_goal)
    return 'W';
  if (v.comps > 1)
    return 'C';
  if (st.walls_up == 0)
    return tilewall_inversions(st.tiles) % 2 == 0 ? 'p' : 'L';
  return 'w';
}

inline std::string tilewall_digest(const tilewall_state_t &st,
                                   const tilewall_view_t &v) noexcept {
  std::string out = "[D] b";
  out += st.tiles;
  out += " s";
  out += std::to_string(unsigned(st.slides));
  out += " w";
  out += std::to_string(unsigned(st.walls_up));
  out += " n";
  out += std::to_string(unsigned(v.comps));
  out += " c";
  out += tilewall_verdict(st, v);
  out += " o";
  out += std::to_string(unsigned(st.overlay ? 1u : 0u));
  out += " m";
  out += std::to_string(unsigned(st.wall_mode ? 1u : 0u));
  return out;
}

inline void tilewall_apply_key(tilewall_state_t &st, char key) noexcept {
  if (st.quit)
    return;
  if (key == 'q') {
    st.quit = true;
    return;
  }
  if (st.outcome == 'W')
    return; // solved -- the frame freezes
  int dir = -1;
  if (key == 'h')
    dir = 0;
  if (key == 'j')
    dir = 1;
  if (key == 'l')
    dir = 2;
  if (key == 'k')
    dir = 3;
  if (dir >= 0) {
    const uintlen_t blank = tilewall_blank_of(st.tiles);
    const int nr = int(blank / 3) + tilewall_dirs[dir][0];
    const int nc = int(blank % 3) + tilewall_dirs[dir][1];
    if (nr < 0 || nc < 0 || nr >= 2 || nc >= 3) {
      st.msg = "the board has edges -- nothing slides";
      return;
    }
    const uintlen_t other = uintlen_t(nr) * 3 + uintlen_t(nc);
    if (st.wall_mode) {
      for (uintlen_t p = 0; p < tilewall_pairs; ++p)
        if ((tilewall_pair_a[p] == blank && tilewall_pair_b[p] == other) ||
            (tilewall_pair_a[p] == other && tilewall_pair_b[p] == blank)) {
          st.walls[p] = static_cast<unsigned char>(st.walls[p] ? 0 : 1);
          st.walls_up += st.walls[p] ? 1u : uintlen_t(-1);
          st.msg = st.walls[p]
                       ? "a wall rises between the cells ( SCC re-runs )"
                       : "the wall falls ( the chambers may merge )";
          return;
        }
      return;
    }
    if (tilewall_walled(st.walls, blank, other)) {
      st.msg = "a wall blocks that slide";
      return;
    }
    std::swap(st.tiles[blank], st.tiles[other]);
    ++st.slides;
    st.msg =
        std::string("the ") + st.tiles[blank] + " tile slides into the gap";
    tilewall_view_t v;
    tilewall_recompute(st, v);
    if (tilewall_verdict(st, v) == 'W') {
      st.outcome = 'W';
      st.msg = "SOLVED -- ABC/DE_ , the desk is clear";
    }
    return;
  }
  switch (key) {
  case 'w':
    st.wall_mode = !st.wall_mode;
    st.msg = st.wall_mode ? "wall mode : hjkl raises/lowers walls at the gap"
                          : "wall mode off : hjkl slides again";
    break;
  case 'p':
    st.overlay = !st.overlay;
    st.msg = st.overlay ? "parity overlay on -- the inversion digits"
                        : "parity overlay off";
    break;
  case 'r':
    tilewall_load(st);
    st.msg = "the desk resets -- every wall falls";
    break;
  default:
    break; // unknown keys are ignored ( no state , no flash )
  }
}

inline void tilewall_render(const tilewall_state_t &st,
                            std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const char pulse[4] = {'|', '/', '-', '\\'};
  std::string title = "TILEWALL -- the SCC chambers of the slide desk ";
  title += pulse[st.tick % 4];
  tilewall_pad(std::string(80, ' ').replace((80 - title.size()) / 2,
                                            title.size(), title),
               out);
  tilewall_pad(" keys: hjkl=slide ( w mode : walls )  w=wall mode  p=parity  "
               "r=reset  q=quit",
               out);
  tilewall_view_t v;
  tilewall_recompute(st, v);
  const char verdict = tilewall_verdict(st, v);
  const std::string hud = tilewall_std_str(mjz::bstr_ns::format_ns::format(
      mjz::bstr_ns::format_ns::fmt_litteral_ns::operator_fmt<
          version_t{},
          " slides {}  walls {}  SCC {} comps  cond {} arcs  inversions "
          "{}">(),
      unsigned(st.slides), unsigned(st.walls_up), unsigned(v.comps),
      unsigned(v.cond_arcs), unsigned(tilewall_inversions(st.tiles))));
  tilewall_pad(" " + hud, out);
  tilewall_pad(std::string(" >> ") + st.msg, out);
  // the board : 3x2 with the wall glyphs between the cells
  std::string row0 = "   ";
  for (uintlen_t c = 0; c < 3; ++c) {
    row0 += st.tiles[c] == 'F' ? '_' : st.tiles[c];
    if (c < 2)
      row0 += tilewall_walled(st.walls, c, c + 1) ? '=' : ' ';
  }
  std::string row1 = "   ";
  for (uintlen_t c = 0; c < 3; ++c) {
    row1 += st.tiles[3 + c] == 'F' ? '_' : st.tiles[3 + c];
    if (c < 2)
      row1 += tilewall_walled(st.walls, 3 + c, 4 + c) ? '=' : ' ';
  }
  std::string mid = "   ";
  for (uintlen_t c = 0; c < 3; ++c)
    mid += tilewall_walled(st.walls, c, 3 + c) ? '#' : '.';
  tilewall_pad(row0, out);
  tilewall_pad(mid, out);
  tilewall_pad(row1, out);
  if (st.overlay) {
    std::string par = "   ";
    for (uintlen_t c = 0; c < 3; ++c) {
      uintlen_t inv = 0;
      for (uintlen_t j = c + 1; j < tilewall_cells; ++j)
        if (st.tiles[c] != 'F' && st.tiles[j] != 'F' &&
            st.tiles[c] > st.tiles[j])
          ++inv;
      par += char('0' + inv);
      par += "  ";
    }
    tilewall_pad(" inversions per tile: " + par.substr(3), out);
  } else {
    tilewall_pad("", out);
  }
  // the condensation : each SCC 's members , the cycle bit
  std::string cond = " SCC:";
  for (uintlen_t c = 0; c < v.comps; ++c) {
    cond += " {";
    const auto row = v.an.sccs.get_row_of(c);
    bool first_member = true;
    for (const auto member : row) {
      if (!first_member)
        cond += ",";
      first_member = false;
      cond += char('0' + member);
    }
    cond += v.an.scc_has_cycle[c] ? "}" : " (acyclic)}";
  }
  tilewall_pad(cond, out);
  if (verdict == 'W')
    tilewall_pad(" verdict: SOLVED -- ABC/DE_ , the desk is clear", out);
  else if (verdict == 'C')
    tilewall_pad(" verdict: CHAMBER-LOCK -- tiles split across " +
                     std::to_string(unsigned(v.comps)) +
                     " SCCs , the goal is unreachable",
                 out);
  else if (verdict == 'L')
    tilewall_pad(" verdict: PARITY-LOCKED -- odd inversions , half the "
                 "720 states are closed to you",
                 out);
  else if (verdict == 'w')
    tilewall_pad(" verdict: WALLED one piece -- walls void the classic "
                 "criterion , the desk abstains",
                 out);
  else
    tilewall_pad(" verdict: OPEN -- even inversions , the goal class is "
                 "yours",
                 out);
  tilewall_pad(" " + tilewall_digest(st, v), out);
  tilewall_pad(
      " legend: _ the gap  = | walls  . open slide  # walled vertical  "
      "digits = inversions",
      out);
  if (verdict == 'W')
    tilewall_pad(" >>> SOLVED -- the tiles fall in line , the SCC retires <<<",
                 out);
  else
    tilewall_pad("", out);
  while (out.size() < tilewall_frame_bytes)
    tilewall_pad("", out);
  out.resize(tilewall_frame_bytes);
}

} // namespace tilewall_detail

// the app face : the closure 's captures ARE the state .
inline tui_app_t make_tilewall_app() noexcept {
  tilewall_detail::tilewall_state_t st{};
  tilewall_detail::tilewall_load(st);
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      tilewall_detail::tilewall_apply_key(st, key);
    ++st.tick;
    tilewall_detail::tilewall_render(st, io);
    if (st.quit) {
      // one last disciplined frame : the goodbye face
      const std::string bye_title =
          "TILEWALL closed -- the tiles keep their own counsel";
      const std::string bye_line = std::string(80, ' ').replace(
          (80 - bye_title.size()) / 2, bye_title.size(), bye_title);
      io.replace(uintlen_t(7), 80, bye_line);
      return false;
    }
    return true;
  };
  return app;
}

namespace tilewall_detail {

inline bool tilewall_audit_frames(const std::string &frames,
                                  uintlen_t expect_count, const char *&why) {
  why = "";
  if (frames.size() % tilewall_frame_bytes != 0) {
    why = "frame stream is not a whole number of 1951-byte frames";
    return false;
  }
  const uintlen_t count = frames.size() / tilewall_frame_bytes;
  if (count != expect_count) {
    why = "frame count mismatch";
    return false;
  }
  for (uintlen_t frame = 0; frame < count; ++frame) {
    const std::string one = frames.substr(
        uintlen_t(frame) * tilewall_frame_bytes, tilewall_frame_bytes);
    if (one.compare(0, 7, "\x1b[2J\x1b[H") != 0) {
      why = "a frame misses the clear-screen prefix";
      return false;
    }
    for (uintlen_t pass = 7; pass < one.size(); ++pass) {
      const uintlen_t byte = uintlen_t(static_cast<unsigned char>(one[pass]));
      if (byte == 0x1bu) {
        why = "a stray escape sequence inside a frame";
        return false;
      }
      if (byte < 0x20u && byte != uintlen_t('\n')) {
        why = "a control byte inside a frame";
        return false;
      }
    }
    for (uintlen_t row = 0; row < 24; ++row)
      if (one[uintlen_t(7) + row * 81 + 80] != '\n') {
        why = "a line is not exactly 80 visible columns";
        return false;
      }
  }
  return true;
}

inline std::string tilewall_last_digest(const std::string &frames) {
  if (frames.size() < tilewall_frame_bytes)
    return "";
  const std::string last =
      frames.substr(frames.size() - tilewall_frame_bytes, tilewall_frame_bytes);
  const uintlen_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  const uintlen_t end = last.find('\n', hit);
  std::string out = last.substr(hit, end - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back(); // the 80-column pad is not part of the digest
  return out;
}

inline uint64_t tilewall_next(uint64_t &state) noexcept {
  constexpr uint64_t mul = 6364136223846793005ULL;
  constexpr uint64_t add = 1442695040888963407ULL;
  state = state * mul + add;
  uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  z = z ^ (z >> 31);
  return z;
}

// the independent 720-state oracle : a plain queue BFS over the PRISTINE
// slide rules ( no walls , no lib ) from the goal -- answers the set of
// reachable arrangements and their true distances .
inline std::map<std::string, uintlen_t> tilewall_reachable() {
  std::map<std::string, uintlen_t> dist;
  dist[tilewall_goal] = 0;
  std::vector<std::string> queue{tilewall_goal};
  for (uintlen_t head = 0; head < queue.size(); ++head) {
    const std::string cur = queue[head];
    const uintlen_t blank = tilewall_blank_of(cur);
    for (uintlen_t p = 0; p < tilewall_pairs; ++p) {
      uintlen_t other = uintlen_t(-1);
      if (tilewall_pair_a[p] == blank)
        other = tilewall_pair_b[p];
      if (tilewall_pair_b[p] == blank)
        other = tilewall_pair_a[p];
      if (other == uintlen_t(-1))
        continue;
      std::string next = cur;
      std::swap(next[blank], next[other]);
      if (dist.find(next) == dist.end()) {
        dist[next] = dist[cur] + 1;
        queue.push_back(next);
      }
    }
  }
  return dist;
}

// the independent replay model ( the fuzz oracle ) : hand-rolled , no
// shared code with the app 's transition path -- an own DSU stands in
// for the lib SCC .
struct tilewall_model_t {
  std::string tiles{"BAEDCF"};
  std::array<unsigned char, tilewall_pairs> walls{};
  uintlen_t slides{};
  uintlen_t walls_up{};
  bool wall_mode{};
  bool overlay{};
  char outcome{'p'};

  void load() {
    tiles = "BAEDCF";
    walls.fill(0);
    slides = 0;
    walls_up = 0;
    wall_mode = false;
    overlay = false;
    outcome = 'p';
  }
  uintlen_t comps() const {
    uintlen_t par[tilewall_cells];
    for (uintlen_t i = 0; i < tilewall_cells; ++i)
      par[i] = i;
    auto find = [&](uintlen_t x) {
      while (par[x] != x)
        x = par[x];
      return x;
    };
    for (uintlen_t p = 0; p < tilewall_pairs; ++p)
      if (!walls[p]) {
        const uintlen_t ra = find(tilewall_pair_a[p]);
        const uintlen_t rb = find(tilewall_pair_b[p]);
        if (ra != rb)
          par[ra] = rb;
      }
    uintlen_t n = 0;
    for (uintlen_t i = 0; i < tilewall_cells; ++i)
      if (find(i) == i)
        ++n;
    return n;
  }
  char verdict() const {
    if (tiles == tilewall_goal)
      return 'W';
    if (comps() > 1)
      return 'C';
    if (walls_up == 0)
      return tilewall_inversions(tiles) % 2 == 0 ? 'p' : 'L';
    return 'w';
  }
  void key(char k) {
    if (k == 'q' || outcome == 'W')
      return;
    int dir = -1;
    if (k == 'h')
      dir = 0;
    if (k == 'j')
      dir = 1;
    if (k == 'l')
      dir = 2;
    if (k == 'k')
      dir = 3;
    if (dir >= 0) {
      const uintlen_t blank = tilewall_blank_of(tiles);
      const int nr = int(blank / 3) + tilewall_dirs[dir][0];
      const int nc = int(blank % 3) + tilewall_dirs[dir][1];
      if (nr < 0 || nc < 0 || nr >= 2 || nc >= 3)
        return;
      const uintlen_t other = uintlen_t(nr) * 3 + uintlen_t(nc);
      if (wall_mode) {
        for (uintlen_t p = 0; p < tilewall_pairs; ++p)
          if ((tilewall_pair_a[p] == blank && tilewall_pair_b[p] == other) ||
              (tilewall_pair_a[p] == other && tilewall_pair_b[p] == blank)) {
            walls[p] = static_cast<unsigned char>(walls[p] ? 0 : 1);
            walls_up += walls[p] ? 1u : uintlen_t(-1);
            return;
          }
        return;
      }
      if (tilewall_walled(walls, blank, other))
        return;
      std::swap(tiles[blank], tiles[other]);
      ++slides;
      if (verdict() == 'W')
        outcome = 'W';
      return;
    }
    if (k == 'w')
      wall_mode = !wall_mode;
    if (k == 'p')
      overlay = !overlay;
    if (k == 'r')
      load();
  }
  std::string digest() const {
    std::string out = "[D] b";
    out += tiles;
    out += " s";
    out += std::to_string(unsigned(slides));
    out += " w";
    out += std::to_string(unsigned(walls_up));
    out += " n";
    out += std::to_string(unsigned(comps()));
    out += " c";
    out += verdict();
    out += " o";
    out += std::to_string(unsigned(overlay ? 1u : 0u));
    out += " m";
    out += std::to_string(unsigned(wall_mode ? 1u : 0u));
    return out;
  }
};

} // namespace tilewall_detail

inline bool run_tilewall_facts() noexcept {
  using namespace tilewall_detail;
  int total = 0;
  int failed = 0;
  auto fact = [&](bool ok, const char *why) noexcept {
    ++total;
    if (!ok) {
      ++failed;
      std::printf("tilewall fact failed: %s\n", why);
    }
  };
  {
    // the opening digest : even inversions , one SCC , open verdict
    tui_app_t app = make_tilewall_app();
    std::string frames;
    tui_host_t::run_scripted(app, "", 1, frames);
    fact(tilewall_last_digest(frames) == "[D] bBAEDCF s0 w0 n1 cp o0 m0",
         "the opening board : 4 inversions EVEN , ONE chamber , OPEN");
  }
  {
    // the pristine SCC : one strong chamber over all six cells
    tilewall_state_t st;
    tilewall_load(st);
    tilewall_view_t v;
    tilewall_recompute(st, v);
    fact(v.comps == 1 && v.an.sccs.get_row_of(0).size() == 6,
         "no walls : the six cells form ONE strong component");
    fact(v.an.scc_has_cycle[0] && v.cond_arcs == 0,
         "the chamber carries the cycle bit , the condensation has 0 "
         "arcs");
    fact(v.an.dag_of_sccs.node_count() == 1,
         "the condensation DAG is the single node");
  }
  {
    // one wall is not enough : the chamber holds
    tilewall_state_t st;
    tilewall_load(st);
    st.walls[5] = 1; // the (1,4) vertical
    st.walls_up = 1;
    tilewall_view_t v;
    tilewall_recompute(st, v);
    fact(v.comps == 1,
         "one wall ( the middle vertical ) keeps ONE chamber ( the ring "
         "routes around )");
  }
  {
    // the full split : three vertical walls tear the board in two
    tilewall_state_t st;
    tilewall_load(st);
    st.walls[4] = 1;
    st.walls[5] = 1;
    st.walls[6] = 1; // (0,3) (1,4) (2,5)
    st.walls_up = 3;
    tilewall_view_t v;
    tilewall_recompute(st, v);
    fact(v.comps == 2 && v.an.scc_has_cycle[0] && v.an.scc_has_cycle[1],
         "three vertical walls : TWO chambers , each a 3-cycle "
         "( has_cycle both )");
    fact(v.cond_arcs == 0 && v.an.dag_of_sccs.node_count() == 2,
         "the condensation DAG : two nodes , zero arcs");
    fact(tilewall_verdict(st, v) == 'C',
         "a split board answers CHAMBER-LOCK ( the goal is beyond reach "
         "unless solved )");
    tilewall_model_t model;
    model.walls = st.walls;
    model.walls_up = st.walls_up;
    fact(model.comps() == 2 && v.comps == 2,
         "the model DSU agrees the split board is two pieces");
  }
  {
    // the parity theorem : the full 720-state BFS oracle vs the verdict
    const std::map<std::string, uintlen_t> reach = tilewall_reachable();
    fact(reach.size() == 360,
         "the pristine slide graph reaches exactly 360 of the 720 "
         "arrangements");
    bool parity_holds = true;
    for (const auto &entry : reach)
      if (tilewall_inversions(entry.first) % 2 != 0)
        parity_holds = false;
    fact(parity_holds,
         "every reachable arrangement has EVEN inversions ( the 15-puzzle "
         "theorem on 3x2 )");
    bool even_all_reachable = true;
    std::string probe = tilewall_goal;
    for (uintlen_t perm = 0; perm < 720; ++perm) {
      if (reach.find(probe) == reach.end() &&
          tilewall_inversions(probe) % 2 == 0)
        even_all_reachable = false;
      std::next_permutation(probe.begin(), probe.end());
    }
    fact(even_all_reachable,
         "every EVEN arrangement is reachable ( 360 = the parity class )");
    tilewall_state_t st;
    tilewall_load(st);
    fact(reach.find(st.tiles) != reach.end(),
         "the opening board BAE/DC_ sits inside the reachable class");
  }
  {
    // the L verdict : an odd board is locked ( by the theorem )
    tilewall_state_t st;
    tilewall_load(st);
    st.tiles = "ABEDCF"; // A B E D C _ : inversions 3 ( odd )
    tilewall_view_t v;
    tilewall_recompute(st, v);
    fact(tilewall_inversions(st.tiles) == 3 && tilewall_verdict(st, v) == 'L',
         "an odd board answers PARITY-LOCKED live");
    const std::map<std::string, uintlen_t> reach = tilewall_reachable();
    fact(reach.find(st.tiles) == reach.end(),
         "the oracle confirms the odd board is unreachable");
  }
  {
    // the W state : the goal frame says SOLVED
    tilewall_state_t st;
    tilewall_load(st);
    st.tiles = tilewall_goal;
    tilewall_view_t v;
    tilewall_recompute(st, v);
    fact(tilewall_verdict(st, v) == 'W', "the goal arrangement is SOLVED");
    tui_app_t app = make_tilewall_app();
    std::string frames;
    tui_host_t::run_scripted(app, "r", 0, frames);
    tui_host_t::run_scripted(app, "", 1, frames);
    fact(frames.find("SOLVED") == std::string::npos,
         "the reset board renders no SOLVED banner");
  }
  {
    // slides : the gap walks , walls block
    tilewall_state_t st;
    tilewall_load(st);
    tilewall_apply_key(st, 'h');
    fact(st.tiles == "BAEDFC" && st.slides == 1,
         "'h' slides the C into the gap ( BAEDFC )");
    tilewall_apply_key(st, 'k');
    fact(st.slides == 2 && st.tiles == "BFEDAC",
         "'k' slides the A down ( BFEDAC , two slides )");
    tilewall_apply_key(st, 'w');
    tilewall_apply_key(st, 'h');
    fact(st.wall_mode && st.walls_up == 1,
         "wall mode : 'h' raises the wall at the west of the gap");
    tilewall_apply_key(st, 'h');
    fact(st.walls_up == 0, "the second 'h' lowers it again");
    tilewall_apply_key(st, 'w');
    tilewall_apply_key(st, 'z');
    fact(st.slides == 2, "an unknown key slides nothing");
  }
  {
    // four DIFFERENT scripts render DIFFERENT frames ( pinned >= 3 )
    tui_app_t app_a = make_tilewall_app();
    tui_app_t app_b = make_tilewall_app();
    tui_app_t app_c = make_tilewall_app();
    tui_app_t app_d = make_tilewall_app();
    std::string fa, fb, fc, fd;
    tui_host_t::run_scripted(app_a, "h", 2, fa);
    tui_host_t::run_scripted(app_b, "j", 2, fb);
    tui_host_t::run_scripted(app_c, "wk", 2, fc);
    tui_host_t::run_scripted(app_d, "p", 2, fd);
    fact(fa != fb && fb != fc && fc != fd && fa != fc && fb != fd && fa != fd,
         "scripts h / j / wk / p render four different frame streams");
    fact(tilewall_last_digest(fa) == "[D] bBAEDFC s1 w0 n1 cp o0 m0",
         "script h : one slide , the digest counts s1");
    fact(tilewall_last_digest(fc) == "[D] bBAEDCF s0 w1 n1 cw o0 m1",
         "script wk : a vertical wall up , the verdict turns WALLED");
  }
  {
    // determinism : the same script renders byte-identical frames
    tui_app_t app_a = make_tilewall_app();
    tui_app_t app_b = make_tilewall_app();
    std::string frames_a, frames_b;
    tui_host_t::run_scripted(app_a, "hjkpwr", 4, frames_a);
    tui_host_t::run_scripted(app_b, "hjkpwr", 4, frames_b);
    fact(frames_a == frames_b,
         "the same script twice renders byte-identical frame streams");
    const char *why = "";
    fact(tilewall_audit_frames(frames_a, 10, why),
         "the 10-frame stream audits clean (24x80 , CSI-clean , prefix)");
  }
  {
    // the idle frames : empty input still renders a settled frame
    tui_app_t app = make_tilewall_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app, "", 5, frames);
    fact(steps == 5 && frames.size() == 5 * tilewall_frame_bytes,
         "an empty script with settle 5 renders 5 idle frames");
    fact(frames.substr(0, tilewall_frame_bytes) !=
             frames.substr(3 * tilewall_frame_bytes),
         "idle frames animate (the pulse char turns) but the digest holds");
    fact(tilewall_last_digest(frames) == "[D] bBAEDCF s0 w0 n1 cp o0 m0",
         "5 idle ticks leave the state untouched");
  }
  {
    // the reset key restores the opening digest
    tui_app_t app = make_tilewall_app();
    std::string frames;
    tui_host_t::run_scripted(app, "hjkpwwh", 0, frames);
    std::string frames2;
    tui_host_t::run_scripted(app, "r", 0, frames2);
    fact(tilewall_last_digest(frames2) == "[D] bBAEDCF s0 w0 n1 cp o0 m0",
         "'r' after seven actions restores the opening digest");
  }
  {
    // the end-to-end piped face : the capture ends in the goodbye frame
    // ( a fresh host per ride : one host , one piped drive )
    tui_host_t host_a;
    tui_app_t app = make_tilewall_app();
    std::string capture;
    host_a.run_piped(app, "hjkq", 2, capture);
    tui_host_t host_b;
    tui_app_t app2 = make_tilewall_app();
    std::string capture2;
    host_b.run_piped(app2, "wq", 2, capture2);
    const bool whole_frames = capture.size() >= tilewall_frame_bytes &&
                              capture2.size() >= tilewall_frame_bytes;
    fact(whole_frames,
         "run_piped captures whole frames end-to-end (both queues live)");
    const std::string tail1 =
        whole_frames ? capture.substr(capture.size() - tilewall_frame_bytes)
                     : std::string();
    const std::string tail2 =
        whole_frames ? capture2.substr(capture2.size() - tilewall_frame_bytes)
                     : std::string();
    fact(whole_frames && tail1.compare(0, 7, "\x1b[2J\x1b[H") == 0 &&
             tail1.find("TILEWALL closed") != std::string::npos,
         "the piped capture ends in the whole TILEWALL goodbye frame");
    fact(whole_frames && tail1.compare(0, 87, tail2, 0, 87) == 0,
         "both piped scripts end on the same goodbye title line "
         "(clear + 80 cols , byte one)");
  }
  {
    tui_app_t app = make_tilewall_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app, "hq", 0, frames);
    fact(steps == 1,
         "'q' quits on the first step (the goodbye frame is the last)");
  }
  std::printf("tilewall: %d facts, %d failed\n", total, failed);
  return failed == 0;
}

// >= 1000 deterministic seeded checks : the lib SCC vs an own-DSU oracle
// on random wall sets , the parity verdict vs the 720-state oracle , and
// random key scripts replayed through the real app vs the model .
inline int run_tilewall_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  using namespace tilewall_detail;
  uint64_t state = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks = 0;
  uintlen_t fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 1000;
  // arm A : random wall sets -- the lib SCC vs the model DSU
  for (uintlen_t round = 0; round < rounds; ++round) {
    tilewall_state_t st;
    tilewall_load(st);
    for (uintlen_t p = 0; p < tilewall_pairs; ++p) {
      st.walls[p] = static_cast<unsigned char>(
          tilewall_next(state) % 100u < 40u ? 1u : 0u);
      st.walls_up += st.walls[p];
    }
    tilewall_view_t v;
    tilewall_recompute(st, v);
    tilewall_model_t model;
    model.tiles = st.tiles;
    model.walls = st.walls;
    model.walls_up = st.walls_up;
    ++checks;
    if (v.comps != model.comps())
      ++fails;
    // the condensation of an undirected cell graph is arc-free between
    // distinct comps and every multi-cell comp carries the cycle bit
    ++checks;
    bool cond_ok = v.cond_arcs == 0;
    for (uintlen_t c = 0; c < v.comps; ++c)
      if (v.an.sccs.get_row_of(c).size() > 1 && !v.an.scc_has_cycle[c])
        cond_ok = false;
    if (!cond_ok)
      ++fails;
    // the member rows partition the cells
    ++checks;
    std::array<unsigned char, tilewall_cells> seen{};
    for (uintlen_t c = 0; c < v.comps; ++c)
      for (const uintlen_t m : v.an.sccs.get_row_of(c))
        seen[m] = 1;
    bool part_ok = true;
    for (uintlen_t i = 0; i < tilewall_cells; ++i)
      if (!seen[i])
        part_ok = false;
    if (!part_ok)
      ++fails;
  }
  // arm B : random pristine arrangements -- the parity verdict vs the
  // 720-state oracle set ( computed once , 360 states )
  const std::map<std::string, uintlen_t> reach = tilewall_reachable();
  for (uintlen_t round = 0; round < rounds; ++round) {
    tilewall_state_t st;
    tilewall_load(st);
    std::string shuffle = tilewall_goal;
    for (uintlen_t i = tilewall_cells; i > 1; --i) {
      const uintlen_t j = uintlen_t(tilewall_next(state) % i);
      std::swap(shuffle[i - 1], shuffle[j]);
    }
    st.tiles = shuffle;
    tilewall_view_t v;
    tilewall_recompute(st, v);
    ++checks;
    const bool reachable = reach.find(st.tiles) != reach.end();
    if (v.comps == 1 && ((tilewall_inversions(st.tiles) % 2 == 0) != reachable))
      ++fails;
    ++checks;
    if (v.comps != 1)
      ++fails;
  }
  // arm C : random key scripts through the real app vs the model
  const char key_set[] = "hjklwprz";
  for (uintlen_t round = 0; round < rounds; ++round) {
    const uintlen_t len = 1 + uintlen_t(tilewall_next(state) % 14u);
    std::string script{};
    for (uintlen_t idx = 0; idx < len; ++idx)
      script += key_set[tilewall_next(state) % (sizeof key_set - 1)];
    tui_app_t app = make_tilewall_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 2, frames);
    tilewall_model_t model;
    model.load();
    for (const char k : script)
      model.key(k);
    ++checks;
    if (tilewall_last_digest(frames) != model.digest())
      ++fails;
    ++checks;
    if (frames.size() != (script.size() + 2) * tilewall_frame_bytes)
      ++fails;
  }
  std::printf("tilewall selffuzz: %llu checks, %llu failed\n",
              (unsigned long long)(checks), (unsigned long long)(fails));
  return fails == 0 ? 0 : 1;
}

} // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_tui_inter_agent_e_usage_tilewall(int argc,
                                                                 char **argv) {
  (void)argc;
  (void)argv;
  // ( 0 , 0 ) = the entry 's own defaults ( the rounds count + the golden seed
  // ) .
  return run_tilewall_selffuzz(0, 0);
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_e_tilewall_FILE_
