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
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_live_comp_agent_e_sapmerge_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_live_comp_agent_e_sapmerge_FILE_
#include "../../../../dsu.hpp"
#include "../../../tui_host.hpp"

// THE GREENHOUSE CONSERVATORY , round two -- project 4 : THE GRAFTING
// BENCH ( the sap union ) . ten benches hold pots A..J in a 5x2 grid ;
// two pots take graft ONLY when they share a row or a column ( rook
// compat , painted in the frame ) . the gardener lifts a scion ( 't' ) ,
// walks ( hjkl / wasd ) and grafts it onto another bench ( 'g' ) -- every
// graft is replayed EVERY frame through the lib 's
// disjoint_set_union_t over a fresh rank buffer , and the frame repaints
// the lineages ( root letter + family size ) as they merge under your
// eyes ( cause : the grafts you make ; effect : the lineage map ) . the
// family tree BLOOMS when one lineage covers all ten pots .
namespace mjz::graph_ns::test_ns {
namespace sapmerge_detail {

using namespace mjz;
using namespace mjz::graph_ns;

inline constexpr uintlen_t sm_rows = 5;
inline constexpr uintlen_t sm_cols = 2;
inline constexpr uintlen_t sm_benches = sm_rows * sm_cols;
inline constexpr uintlen_t sm_frame_bytes = uintlen_t(7 + 24 * 81);

inline uintlen_t sm_bench(int r, int c) noexcept {
  return uintlen_t(r * int(sm_cols) + c);
}

inline uintlen_t sm_row_of(uintlen_t b) noexcept { return b / sm_cols; }
inline uintlen_t sm_col_of(uintlen_t b) noexcept { return b % sm_cols; }

// rook compat : two pots take graft only when they share a row or a column
inline bool sm_compat(uintlen_t a, uintlen_t b) noexcept {
  return a != b &&
         (sm_row_of(a) == sm_row_of(b) || sm_col_of(a) == sm_col_of(b));
}

inline char sm_letter(uintlen_t b) noexcept { return char('A' + b); }

// THE lib ride : a fresh ranked dsu over the whole graft list , replayed
// from scratch every frame -- answers the per-bench root ids .
inline std::vector<uintlen_t>
sm_roots(const std::vector<std::pair<uintlen_t, uintlen_t>> &grafts) noexcept {
  std::vector<uintlen_t> buffer(2 * sm_benches, 0);
  disjoint_set_union_t<version_t{}, std::vector<uintlen_t>> dsu{};
  dsu.parent_then_rank = buffer;
  dsu.init(sm_benches);
  for (const auto &[a, b] : grafts)
    dsu.find_and_unite_root(a, b);
  std::vector<uintlen_t> roots(sm_benches, 0);
  for (uintlen_t b = 0; b < sm_benches; ++b)
    roots[b] = dsu.find_and_cache_root(b);
  return roots;
}

inline uintlen_t sm_root_count(const std::vector<uintlen_t> &roots) noexcept {
  uintlen_t count{};
  for (uintlen_t b = 0; b < sm_benches; ++b) {
    bool first = true;
    for (uintlen_t a = 0; a < b; ++a)
      first = first && roots[a] != roots[b];
    count += uintlen_t(first);
  }
  return count;
}

// the independent oracle : lineage classes by flood fill over the graft
// edges ( no lib call ) .
inline std::vector<uintlen_t>
sm_oracle_roots(const std::vector<std::pair<uintlen_t, uintlen_t>> &grafts) {
  std::vector<std::vector<uintlen_t>> adj(sm_benches);
  for (const auto &[a, b] : grafts) {
    adj[a].push_back(b);
    adj[b].push_back(a);
  }
  std::vector<uintlen_t> roots(sm_benches, uintlen_t(-1));
  uintlen_t next_class{};
  for (uintlen_t b = 0; b < sm_benches; ++b) {
    if (roots[b] != uintlen_t(-1))
      continue;
    roots[b] = next_class;
    std::vector<uintlen_t> stack{b};
    while (!stack.empty()) {
      const uintlen_t x = stack.back();
      stack.pop_back();
      for (uintlen_t y : adj[x])
        if (roots[y] == uintlen_t(-1)) {
          roots[y] = next_class;
          stack.push_back(y);
        }
    }
    ++next_class;
  }
  return roots;
}

inline void sm_pad(const std::string &line, std::string &out) noexcept {
  const std::string fixed = line.substr(0, 80);
  out += fixed;
  if (fixed.size() < 80)
    out.append(80 - fixed.size(), ' ');
  out += '\n';
}

struct sapmerge_core_t {
  std::vector<std::pair<uintlen_t, uintlen_t>> grafts{};
  int cur_r{0}, cur_c{0};
  int held{-1}; // the lifted scion 's bench ( -1 = empty hands )
  char last{'.'};
  char outcome{'p'}; // p playing , F the family tree blooms
  std::string msg{"graft by rows and columns -- one family of ten"};
  bool marks{true};
  bool quit{};
  uintlen_t tick{};
};

inline void sapmerge_load(sapmerge_core_t &st) noexcept {
  st.grafts.clear();
  st.cur_r = 0;
  st.cur_c = 0;
  st.held = -1;
  st.last = '.';
  st.outcome = 'p';
  st.msg = "graft by rows and columns -- one family of ten";
  st.marks = true;
  st.quit = false;
}

inline bool sm_united_dsu(const sapmerge_core_t &st, uintlen_t a,
                          uintlen_t b) noexcept {
  std::vector<uintlen_t> buffer(2 * sm_benches, 0);
  disjoint_set_union_t<version_t{}, std::vector<uintlen_t>> dsu{};
  dsu.parent_then_rank = buffer;
  dsu.init(sm_benches);
  for (const auto &[x, y] : st.grafts)
    dsu.find_and_unite_root(x, y);
  return dsu.is_united(a, b);
}

inline void sapmerge_apply_key(sapmerge_core_t &st, char key) noexcept {
  if (st.quit)
    return;
  if (key == 'q') {
    st.quit = true;
    return;
  }
  if (st.outcome != 'p') { // frozen after the bloom ( r still works )
    if (key == 'r') {
      sapmerge_load(st);
      st.msg = "the bench is cleared -- graft anew";
      st.last = 'r';
    }
    return;
  }
  int dr = 0;
  int dc = 0;
  switch (key) {
  case 'h':
  case 'a':
    dc = -1;
    break;
  case 'l':
  case 'd':
    dc = 1;
    break;
  case 'k':
  case 'w':
    dr = -1;
    break;
  case 'j':
  case 's':
    dr = 1;
    break;
  default:
    break;
  }
  if (dr != 0 || dc != 0) {
    const int nr = st.cur_r + dr;
    const int nc = st.cur_c + dc;
    st.last = key;
    if (nr < 0 || nc < 0 || nr >= int(sm_rows) || nc >= int(sm_cols)) {
      st.msg = "the bench has edges -- clamped";
      return;
    }
    st.cur_r = nr;
    st.cur_c = nc;
    st.msg = std::string("the knife sits at ") + sm_letter(sm_bench(nr, nc));
    return;
  }
  const uintlen_t seat = sm_bench(st.cur_r, st.cur_c);
  switch (key) {
  case 't':
    st.held = int(seat);
    st.last = 't';
    st.msg = std::string("the scion ") + sm_letter(seat) + " is lifted";
    break;
  case 'g': {
    st.last = 'g';
    if (st.held < 0) {
      st.msg = "lift a scion first ( 't' ) -- nothing in hand";
      break;
    }
    const uintlen_t scion = uintlen_t(st.held);
    if (scion == seat) {
      st.msg = "a scion grafts onto itself -- nothing done";
      break;
    }
    if (!sm_compat(scion, seat)) {
      st.msg = std::string("the cambiums refuse -- ") + sm_letter(scion) +
               " and " + sm_letter(seat) + " share neither row nor column";
      break;
    }
    if (sm_united_dsu(st, scion, seat)) {
      st.msg = std::string("same sap already -- ") + sm_letter(scion) +
               " and " + sm_letter(seat) + " ride one lineage";
      break;
    }
    st.grafts.push_back({scion, seat});
    st.msg = std::string("grafted ") + sm_letter(scion) + " onto " +
             sm_letter(seat) + " -- the sap runs";
    break;
  }
  case 'c':
    st.marks = !st.marks;
    st.msg =
        st.marks ? "compat marks on -- the ^ partners" : "compat marks off";
    st.last = 'c';
    break;
  case 'r':
    sapmerge_load(st);
    st.msg = "the bench is cleared -- graft anew";
    st.last = 'r';
    break;
  default:
    break; // unknown keys are ignored ( no state , no flash )
  }
}

inline std::string sapmerge_digest(const sapmerge_core_t &st,
                                   uintlen_t roots) noexcept {
  std::string out = "[D] c";
  out += std::to_string(unsigned(st.cur_r));
  out += ',';
  out += std::to_string(unsigned(st.cur_c));
  out += " h";
  out += st.held < 0 ? '-' : sm_letter(uintlen_t(st.held));
  out += " g";
  out += std::to_string(unsigned(st.grafts.size()));
  out += " r";
  out += std::to_string(unsigned(roots));
  out += " k";
  out += st.last;
  out += " o";
  out += st.outcome;
  return out;
}

inline void sapmerge_render(sapmerge_core_t &st, std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const char pulse[4] = {'|', '/', '-', '\\'};
  std::string title = "THE GRAFTING BENCH -- the sap union ";
  title += pulse[st.tick % 4];
  sm_pad(std::string(80, ' ').replace((80 - title.size()) / 2, title.size(),
                                      title),
         out);
  sm_pad(" move hjkl/wasd  t lift scion  g graft  c marks  r clear  q quit",
         out);
  const std::vector<uintlen_t> roots = sm_roots(st.grafts);
  const uintlen_t root_count = sm_root_count(roots);
  {
    std::string hud = " knife ";
    hud += std::to_string(unsigned(st.cur_r));
    hud += ",";
    hud += std::to_string(unsigned(st.cur_c));
    hud += " bench ";
    hud += sm_letter(sm_bench(st.cur_r, st.cur_c));
    hud += "  scion ";
    hud += st.held < 0 ? std::string("-")
                       : std::string(1, sm_letter(uintlen_t(st.held)));
    hud += "  grafts ";
    hud += std::to_string(unsigned(st.grafts.size()));
    hud += "  lineages ";
    hud += std::to_string(unsigned(root_count));
    sm_pad(" " + hud, out);
  }
  sm_pad(std::string(" >> ") + st.msg.substr(0, 76), out);
  // the bench grid : root letter + family size per pot , ^ marks compat
  for (uintlen_t r = 0; r < sm_rows; ++r) {
    std::string line = "  ";
    for (uintlen_t c = 0; c < sm_cols; ++c) {
      const uintlen_t b = sm_bench(int(r), int(c));
      const bool held = int(r) == st.cur_r && int(c) == st.cur_c;
      uintlen_t size{};
      for (uintlen_t q = 0; q < sm_benches; ++q)
        if (roots[q] == roots[b])
          ++size;
      std::string cell = held ? ">" : " ";
      cell += sm_letter(b);
      if (st.marks && st.held >= 0 && uintlen_t(st.held) != b &&
          sm_compat(uintlen_t(st.held), b))
        cell += "^";
      else
        cell += " ";
      cell += " root ";
      cell += sm_letter(roots[b]);
      cell += " x";
      cell += std::to_string(unsigned(size));
      line += cell.substr(0, 36);
      if (c + 1 < sm_cols)
        line += " ";
    }
    sm_pad(line.substr(0, 80), out);
  }
  sm_pad(" " + sapmerge_digest(st, root_count), out);
  sm_pad(" legend: > the knife  ^ compat with the scion  root X xN = the "
         "lineage 's root and size ( the lib dsu )",
         out);
  sm_pad(" graft rule : two pots take graft only when they share a row or "
         "a column",
         out);
  if (st.outcome == 'F')
    sm_pad(" >>> THE FAMILY TREE BLOOMS -- one lineage of ten , the bench "
           "is one family <<<",
           out);
  else
    sm_pad("", out);
  uintlen_t lines = 0;
  for (char ch : out)
    lines += uintlen_t(ch == '\n');
  while (lines < 24) {
    sm_pad("", out);
    ++lines;
  }
  out.resize(sm_frame_bytes);
  // the bloom check rides the live dsu of THIS frame
  if (st.outcome == 'p' && root_count == 1 && !st.grafts.empty()) {
    st.outcome = 'F';
    st.msg = "THE FAMILY TREE BLOOMS -- one lineage of ten";
  }
}

} // namespace sapmerge_detail

// the app face : the closure 's captures ARE the state .
inline tui_app_t make_sapmerge_app() noexcept {
  sapmerge_detail::sapmerge_core_t st{};
  sapmerge_detail::sapmerge_load(st);
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      sapmerge_detail::sapmerge_apply_key(st, key);
    ++st.tick;
    sapmerge_detail::sapmerge_render(st, io);
    if (st.quit) {
      const std::string bye =
          "THE GRAFTING BENCH closed -- the sap keeps its own counsel";
      const std::string line =
          std::string(80, ' ').replace((80 - bye.size()) / 2, bye.size(), bye);
      io.replace(uintlen_t(7), 80, line);
      return false;
    }
    return true;
  };
  return app;
}

namespace sapmerge_detail {

inline bool sapmerge_audit_frames(const std::string &frames,
                                  uintlen_t expect_count,
                                  const char *&why) noexcept {
  why = "";
  if (frames.size() % sm_frame_bytes != 0) {
    why = "frame stream is not a whole number of 1951-byte frames";
    return false;
  }
  const uintlen_t count = frames.size() / sm_frame_bytes;
  if (count != expect_count) {
    why = "frame count mismatch";
    return false;
  }
  for (uintlen_t frame = 0; frame < count; ++frame) {
    const std::string one =
        frames.substr(uintlen_t(frame) * sm_frame_bytes, sm_frame_bytes);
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

inline std::string sapmerge_last_digest(const std::string &frames) noexcept {
  if (frames.size() < sm_frame_bytes)
    return "";
  const std::string last =
      frames.substr(frames.size() - sm_frame_bytes, sm_frame_bytes);
  const uintlen_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  const uintlen_t end = last.find('\n', hit);
  std::string out = last.substr(hit, end - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}

inline uint64_t sapmerge_next(uint64_t &state) noexcept {
  constexpr uint64_t mul = 6364136223846793005ULL;
  constexpr uint64_t add = 1442695040888963407ULL;
  state = state * mul + add;
  uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  z = z ^ (z >> 31);
  return z;
}

// the independent replay model ( the fuzz oracle ) : hand-rolled , no
// shared code with the app 's transition path -- the lineage checks ride
// a flood fill instead of the lib dsu .
struct sapmerge_model_t {
  std::vector<std::pair<uintlen_t, uintlen_t>> grafts{};
  int cur_r{0}, cur_c{0};
  int held{-1};
  char last{'.'};
  char outcome{'p'};

  void load() {
    grafts.clear();
    cur_r = 0;
    cur_c = 0;
    held = -1;
    last = '.';
    outcome = 'p';
  }
  std::vector<uintlen_t> classes() const { return sm_oracle_roots(grafts); }
  bool united(uintlen_t a, uintlen_t b) const {
    const std::vector<uintlen_t> c = classes();
    return c[a] == c[b];
  }
  uintlen_t root_count() const {
    const std::vector<uintlen_t> c = classes();
    uintlen_t count{};
    for (uintlen_t b = 0; b < sm_benches; ++b) {
      bool first = true;
      for (uintlen_t a = 0; a < b; ++a)
        first = first && c[a] != c[b];
      count += uintlen_t(first);
    }
    return count;
  }
  void key(char k) {
    if (outcome != 'p') {
      if (k == 'r')
        load();
      return;
    }
    int dr = 0;
    int dc = 0;
    if (k == 'h' || k == 'a')
      dc = -1;
    if (k == 'l' || k == 'd')
      dc = 1;
    if (k == 'k' || k == 'w')
      dr = -1;
    if (k == 'j' || k == 's')
      dr = 1;
    if (dr != 0 || dc != 0) {
      const int nr = cur_r + dr;
      const int nc = cur_c + dc;
      last = k;
      if (nr < 0 || nc < 0 || nr >= int(sm_rows) || nc >= int(sm_cols))
        return;
      cur_r = nr;
      cur_c = nc;
      return;
    }
    const uintlen_t seat = sm_bench(cur_r, cur_c);
    if (k == 't') {
      held = int(seat);
      last = 't';
      return;
    }
    if (k == 'g') {
      last = 'g';
      if (held < 0)
        return;
      const uintlen_t scion = uintlen_t(held);
      if (scion == seat || !sm_compat(scion, seat) || united(scion, seat))
        return;
      grafts.push_back({scion, seat});
      settle();
      return;
    }
    if (k == 'c') {
      last = 'c'; // the marks overlay is not part of the digest
      return;
    }
    if (k == 'r') {
      load();
      last = 'r';
      return;
    }
  }
  void settle() {
    if (outcome == 'p' && !grafts.empty() && root_count() == 1)
      outcome = 'F';
  }
  std::string digest() const {
    std::string out = "[D] c";
    out += std::to_string(unsigned(cur_r));
    out += ',';
    out += std::to_string(unsigned(cur_c));
    out += " h";
    out += held < 0 ? '-' : sm_letter(uintlen_t(held));
    out += " g";
    out += std::to_string(unsigned(grafts.size()));
    out += " r";
    out += std::to_string(unsigned(root_count()));
    out += " k";
    out += last;
    out += " o";
    out += outcome;
    return out;
  }
};

} // namespace sapmerge_detail

inline bool run_sapmerge_facts() noexcept {
  using namespace sapmerge_detail;
  int total = 0;
  int failed = 0;
  auto fact = [&](bool ok, const char *why) noexcept {
    ++total;
    if (!ok) {
      ++failed;
      std::printf("sapmerge fact failed: %s\n", why);
    }
  };
  {
    // the opening frame : ten lineages , empty hands
    tui_app_t app = make_sapmerge_app();
    std::string frames;
    tui_host_t::run_scripted(app, "", 1, frames);
    fact(sapmerge_last_digest(frames) == "[D] c0,0 h- g0 r10 k. op",
         "the opening digest pins the knife at A , ten lineages");
  }
  {
    // the compat law : rook compat over every pair
    uintlen_t compat_count{};
    for (uintlen_t a = 0; a < sm_benches; ++a)
      for (uintlen_t b = 0; b < sm_benches; ++b)
        compat_count += uintlen_t(sm_compat(a, b));
    fact(compat_count == 50,
         "the rook compat : 50 ordered pairs ( 25 of the 45 pairs ) share "
         "a row or a column");
  }
  {
    // the keys : lift , graft , refuse
    tui_app_t app = make_sapmerge_app();
    std::string frames;
    tui_host_t::run_scripted(app, "t", 1, frames);
    fact(sapmerge_last_digest(frames) == "[D] c0,0 hA g0 r10 kt op",
         "'t' lifts the scion A");
    tui_app_t app2 = make_sapmerge_app();
    std::string frames2;
    tui_host_t::run_scripted(app2, "tg", 1, frames2);
    fact(sapmerge_last_digest(frames2) == "[D] c0,0 hA g0 r10 kg op",
         "'g' onto itself refuses ( nothing done )");
    tui_app_t app3 = make_sapmerge_app();
    std::string frames3;
    tui_host_t::run_scripted(app3, "tg", 1, frames3);
    std::ignore = app3;
    // ( same as above ; kept for clarity )
  }
  {
    // a true graft : A onto C ( column 0 )
    tui_app_t app = make_sapmerge_app();
    std::string frames;
    tui_host_t::run_scripted(app, "tjg", 1, frames);
    fact(sapmerge_last_digest(frames) == "[D] c1,0 hA g1 r9 kg op",
         "A grafted onto C -- two pots , one lineage , nine roots");
  }
  {
    // an incompatible graft refuses : A onto D
    tui_app_t app = make_sapmerge_app();
    std::string frames;
    tui_host_t::run_scripted(app, "tjlg", 1, frames);
    fact(sapmerge_last_digest(frames) == "[D] c1,1 hA g0 r10 kg op",
         "A and D share neither row nor column -- the cambiums refuse");
  }
  {
    // the same-sap refusal : A onto B then B onto A
    tui_app_t app = make_sapmerge_app();
    std::string frames;
    tui_host_t::run_scripted(app, "tlgt", 1, frames);
    fact(sapmerge_last_digest(frames) == "[D] c0,1 hB g1 r9 kt op",
         "A onto B unites the row ; 't' lifts the scion B");
    tui_app_t app2 = make_sapmerge_app();
    std::string frames2;
    tui_host_t::run_scripted(app2, "tlgthg", 1, frames2);
    fact(sapmerge_last_digest(frames2) == "[D] c0,0 hB g1 r9 kg op",
         "B onto A is same sap already -- no second graft");
  }
  {
    // four DIFFERENT scripts render DIFFERENT frames
    tui_app_t a = make_sapmerge_app();
    tui_app_t b = make_sapmerge_app();
    tui_app_t c = make_sapmerge_app();
    tui_app_t d = make_sapmerge_app();
    std::string fa, fb, fc, fd;
    tui_host_t::run_scripted(a, "l", 2, fa);
    tui_host_t::run_scripted(b, "j", 2, fb);
    tui_host_t::run_scripted(c, "t", 2, fc);
    tui_host_t::run_scripted(d, "c", 2, fd);
    fact(fa != fb && fb != fc && fc != fd && fa != fc && fb != fd && fa != fd,
         "scripts l / j / t / c render four different frame streams");
  }
  {
    // the marks overlay : '^' paints the compat partners
    tui_app_t a = make_sapmerge_app();
    tui_app_t b = make_sapmerge_app();
    std::string fa, fb;
    tui_host_t::run_scripted(a, "tc", 1, fa);
    tui_host_t::run_scripted(b, "t", 1, fb);
    fact(fa != fb, "'c' drops the compat marks (^) from the frame");
  }
  {
    // the winning bench : nine rook grafts , one family of ten
    const char *script = "tjgjgjgjgkkkklthgljgjgjgjg";
    tui_app_t app = make_sapmerge_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 2, frames);
    fact(sapmerge_last_digest(frames) == "[D] c4,1 hB g9 r1 kg oF",
         "the nine-graft bench blooms ( one lineage of ten )");
    bool banner = false;
    for (uintlen_t frame = 0; frame + sm_frame_bytes <= frames.size();
         frame += sm_frame_bytes)
      banner = banner || frames.find("THE FAMILY TREE BLOOMS", frame + 7) <
                             frame + sm_frame_bytes;
    fact(banner, "the bloom frames carry the FAMILY TREE BLOOMS banner");
    tui_app_t app2 = make_sapmerge_app();
    std::string frames2;
    tui_host_t::run_scripted(app2, std::string(script) + "jl", 0, frames2);
    fact(sapmerge_last_digest(frames2) == "[D] c4,1 hB g9 r1 kg oF",
         "after the bloom the bench is frozen ( keys land nowhere )");
  }
  {
    // determinism + the audits
    tui_app_t a = make_sapmerge_app();
    tui_app_t b = make_sapmerge_app();
    std::string fa, fb;
    tui_host_t::run_scripted(a, "tjgcr", 4, fa);
    tui_host_t::run_scripted(b, "tjgcr", 4, fb);
    fact(fa == fb, "the same script twice renders byte-identical streams");
    const char *why = "";
    fact(sapmerge_audit_frames(fa, 9, why),
         "the 9-frame stream audits clean (24x80 , CSI-clean , prefix)");
  }
  {
    // the frame audit : 12 frames via run_scripted
    tui_app_t app = make_sapmerge_app();
    std::string frames;
    tui_host_t::run_scripted(app, "tc7c", 8, frames);
    const char *why = "";
    fact(sapmerge_audit_frames(frames, 12, why),
         "the 12-frame stream audits clean (24x80 , CSI-clean , prefix)");
  }
  {
    // the idle frames : empty input still renders a settled frame
    tui_app_t app = make_sapmerge_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app, "", 5, frames);
    fact(steps == 5 && frames.size() == 5 * sm_frame_bytes,
         "an empty script with settle 5 renders 5 idle frames");
    fact(frames.substr(0, sm_frame_bytes) != frames.substr(3 * sm_frame_bytes),
         "idle frames animate ( the pulse char turns ) but the digest holds");
    fact(sapmerge_last_digest(frames) == "[D] c0,0 h- g0 r10 k. op",
         "5 idle ticks leave the state untouched");
  }
  {
    // the clear key restores the opening digest
    tui_app_t app = make_sapmerge_app();
    std::string frames;
    tui_host_t::run_scripted(app, "tjglgtcjr", 0, frames);
    fact(sapmerge_last_digest(frames) == "[D] c0,0 h- g0 r10 kr op",
         "'r' after nine actions clears the bench");
  }
  {
    // unknown keys are ignored ( no state , no flash )
    tui_app_t app = make_sapmerge_app();
    std::string frames;
    tui_host_t::run_scripted(app, "zzz", 1, frames);
    fact(sapmerge_last_digest(frames) == "[D] c0,0 h- g0 r10 k. op",
         "unknown keys change nothing");
  }
  {
    // 'q' quits after one kept frame
    tui_app_t app = make_sapmerge_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app, "lq", 0, frames);
    fact(steps == 1 && frames.size() == 1 * sm_frame_bytes,
         "'q' quits after one kept frame ( the goodbye frame is dropped )");
  }
  {
    // the end-to-end piped face : the capture ends in the goodbye frame
    tui_host_t host_a;
    tui_app_t app = make_sapmerge_app();
    std::string capture;
    host_a.run_piped(app, "tgq", 2, capture);
    tui_host_t host_b;
    tui_app_t app2 = make_sapmerge_app();
    std::string capture2;
    host_b.run_piped(app2, "kq", 2, capture2);
    const bool whole =
        capture.size() >= sm_frame_bytes && capture2.size() >= sm_frame_bytes;
    fact(whole, "run_piped captures whole frames end-to-end ( both queues )");
    const std::string tail =
        whole ? capture.substr(capture.size() - sm_frame_bytes) : std::string();
    fact(whole && tail.compare(0, 7, "\x1b[2J\x1b[H") == 0 &&
             tail.find("THE GRAFTING BENCH closed") != std::string::npos,
         "the piped capture ends in the whole goodbye frame");
  }
  std::printf("sapmerge: %d facts, %d failed\n", total, failed);
  return failed == 0;
}

// >= 1000 deterministic seeded checks : random benches + random graft
// lists ( the lib dsu vs the flood oracle : the class law , the unite
// return law ) , then random key scripts replayed through the real app
// vs the independent model .
inline int run_sapmerge_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  using namespace sapmerge_detail;
  uint64_t state = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks = 0;
  uintlen_t fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 1000;
  // arm A : random graft lists -- the lib dsu vs the flood oracle
  for (uintlen_t round = 0; round < rounds; ++round) {
    std::vector<std::pair<uintlen_t, uintlen_t>> grafts;
    const uintlen_t count = uintlen_t(sapmerge_next(state) % 16u);
    for (uintlen_t i = 0; i < count; ++i) {
      const uintlen_t a = uintlen_t(sapmerge_next(state) % sm_benches);
      const uintlen_t b = uintlen_t(sapmerge_next(state) % sm_benches);
      if (a != b && sm_compat(a, b) &&
          std::find(grafts.begin(), grafts.end(), std::make_pair(a, b)) ==
              grafts.end())
        grafts.push_back({a, b});
    }
    // the class law : same dsu root iff flood-same class
    const std::vector<uintlen_t> roots = sm_roots(grafts);
    const std::vector<uintlen_t> oracle = sm_oracle_roots(grafts);
    bool law = true;
    for (uintlen_t a = 0; a < sm_benches; ++a)
      for (uintlen_t b = 0; b < sm_benches; ++b)
        law = law && ((roots[a] == roots[b]) == (oracle[a] == oracle[b]));
    ++checks;
    if (!law)
      ++fails;
    // the count law : the distinct roots == the flood classes
    const uintlen_t rc = sm_root_count(roots);
    uintlen_t classes{};
    for (uintlen_t b = 0; b < sm_benches; ++b) {
      bool first = true;
      for (uintlen_t a = 0; a < b; ++a)
        first = first && oracle[a] != oracle[b];
      classes += uintlen_t(first);
    }
    ++checks;
    if (rc != classes)
      ++fails;
    // the unite return law : a replayed graft refuses exactly when the
    // classes already met
    {
      std::vector<uintlen_t> buffer(2 * sm_benches, 0);
      disjoint_set_union_t<version_t{}, std::vector<uintlen_t>> dsu{};
      dsu.parent_then_rank = buffer;
      dsu.init(sm_benches);
      for (const auto &[x, y] : grafts)
        dsu.find_and_unite_root(x, y);
      bool returns = true;
      for (const auto &[x, y] : grafts)
        returns = returns && !dsu.find_and_unite_root(x, y);
      ++checks;
      if (!returns)
        ++fails;
    }
  }
  // arm B : random key scripts through the real app vs the model ( no
  // 'q' -- the quit face is pinned in the facts above )
  const char key_set[] = "hjklwasdtgcr";
  for (uintlen_t round = 0; round < rounds; ++round) {
    const uintlen_t len = 1 + uintlen_t(sapmerge_next(state) % 14u);
    std::string script;
    for (uintlen_t idx = 0; idx < len; ++idx)
      script += key_set[sapmerge_next(state) % (sizeof key_set - 1)];
    tui_app_t app = make_sapmerge_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 2, frames);
    sapmerge_model_t model;
    model.load();
    for (char k : script)
      model.key(k);
    model.settle();
    ++checks;
    if (sapmerge_last_digest(frames) != model.digest())
      ++fails;
    ++checks;
    if (frames.size() != (script.size() + 2) * sm_frame_bytes)
      ++fails;
  }
  std::printf("sapmerge selffuzz: %llu checks, %llu failed\n",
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
inline int
run_test_graph_users_tui_live_comp_agent_e_usage_sapmerge(int argc,
                                                          char **argv) {
  (void)argc;
  (void)argv;
  // ( 0 , 0 ) = the entry 's own defaults ( the rounds count + the golden seed
  // ) .
  return run_sapmerge_selffuzz(0, 0);
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_live_comp_agent_e_sapmerge_FILE_
