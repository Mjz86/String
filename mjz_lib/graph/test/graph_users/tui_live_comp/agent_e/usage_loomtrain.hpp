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
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_live_comp_agent_e_loomtrain_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_live_comp_agent_e_loomtrain_FILE_
#include "../../../../ssa_linear_analysis.hpp"
#include "../../../tui_host.hpp"

// THE GREENHOUSE CONSERVATORY , round two -- project 1 : THE ESPALIER LOOM
// ( the interactive lattice dyer ) . nine branch stations hang on a fixed
// espalier wall ; the gardener walks the shears over the 3x3 station grid
// ( hjkl / wasd ) and DYES each station 's seed word ( g cycles the eight
// growth words , 1-8 set one directly ) . EVERY frame the lib 's
// def_linear_analysis_result_t :: make ( the sweep face ) re-derives the
// whole trained wall from scratch -- the folded word of every branch repaints
// under your eyes ( cause : the keys dye the seeds ; effect : the wall 's
// fold changes ) . the loom BLOOMS when the crown branch folds to the
// day 's target word POL . the state rides the closure 's captures .
namespace mjz::graph_ns::test_ns {
namespace loomtrain_detail {

using namespace mjz;
using namespace mjz::graph_ns;

using loom_draft_t = def_linear_analysis_result_t<version_t{}>;
using loom_def_t = loom_draft_t::def_t;
using loom_op_t = loom_def_t::op_flag_e;

inline constexpr uintlen_t loom_wall = 10; // node 0 = the soil , 1..9 stations
inline constexpr uintlen_t loom_seats = 9; // the 3x3 station grid
inline constexpr uintlen_t loom_target_word = 6; // POL -- the day 's bloom
inline constexpr uintlen_t loom_frame_bytes = uintlen_t(7 + 24 * 81);

// the espalier wall : three cordons off the soil , three pair-splices ,
// three pair-splices again -- the crown is node 9 .
inline std::vector<std::vector<uintlen_t>> loom_rows() {
  std::vector<std::vector<uintlen_t>> rows(loom_wall);
  rows[1] = {0};
  rows[2] = {0};
  rows[3] = {0};
  rows[4] = {1, 2};
  rows[5] = {2, 3};
  rows[6] = {1, 3};
  rows[7] = {4, 5};
  rows[8] = {5, 6};
  rows[9] = {7, 8};
  return rows;
}

inline auto loom_forest() {
  return make_basic_forest<version_t{}>(loom_rows());
}

// the eight growth words , one letter each : R S M L C X P G
// ( X = SEL , P = POL , G = SAGE ) ; U answers an unpredictable fold .
inline constexpr char loom_letters[9] = {'R', 'S', 'M', 'L', 'C',
                                         'X', 'P', 'G', 'U'};

inline constexpr const char *loom_names[8] = {"ROT", "SUM", "MUL", "LIN",
                                              "CPY", "SEL", "POL", "SAGE"};

inline char loom_letter_of(const loom_def_t &def) noexcept {
  if (def.is_unpredictable())
    return 'U';
  return loom_letters[uintlen_t(def.op())];
}

inline std::vector<loom_def_t>
loom_seeds_of(const std::array<uintlen_t, loom_wall> &words) noexcept {
  std::vector<loom_def_t> seeds(
      loom_wall, loom_def_t::make_def(loom_def_t::invalid_target,
                                      loom_op_t::select_merge_op));
  seeds[0] = loom_def_t::make_impure();
  for (uintlen_t d = 1; d < loom_wall; ++d)
    seeds[d] =
        loom_def_t::make_def(loom_def_t::invalid_target, loom_op_t(words[d]));
  return seeds;
}

// the live fold : the sweep face over the fresh seeds ( the lib ride ,
// once per frame ) .
inline loom_draft_t loom_fold(const std::array<uintlen_t, loom_wall> &words) {
  return loom_draft_t::make(loom_forest(), loom_seeds_of(words));
}

struct loomtrain_state_t {
  std::array<uintlen_t, loom_wall> word{}; // the dyeing of every station
  int cur_r{0}, cur_c{0};                  // the shears on the 3x3 grid
  uintlen_t moves{};
  char last{'.'};
  char outcome{'p'}; // p playing , B bloomed
  std::string msg{"dye the wall -- the crown must fold to POL"};
  bool almanac{};
  bool quit{};
  uintlen_t tick{};
};

inline uintlen_t loom_station(int r, int c) noexcept {
  return 1 + uintlen_t(r * 3 + c);
}

inline void loomtrain_load(loomtrain_state_t &st) noexcept {
  // the opening dyeing : SEL SUM MUL ROT POL SEL SUM MUL SEL
  const uintlen_t opening[loom_wall] = {0, 5, 1, 2, 0, 6, 5, 1, 2, 5};
  for (uintlen_t d = 0; d < loom_wall; ++d)
    st.word[d] = opening[d];
  st.cur_r = 0;
  st.cur_c = 0;
  st.moves = 0;
  st.last = '.';
  st.outcome = 'p';
  st.msg = "dye the wall -- the crown must fold to POL";
  st.almanac = false;
  st.quit = false;
}

inline const char *loom_word_name(uintlen_t w) noexcept {
  return loom_names[w & 7u];
}

inline void loomtrain_apply_key(loomtrain_state_t &st, char key) noexcept {
  if (st.quit)
    return;
  if (key == 'q') {
    st.quit = true;
    return;
  }
  if (st.outcome != 'p') { // frozen after the bloom ( r still works )
    if (key == 'r') {
      loomtrain_load(st);
      st.msg = "the wall is stripped -- dye anew";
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
    if (nr < 0 || nc < 0 || nr > 2 || nc > 2) {
      st.msg = "the shears reach no further -- clamped";
      st.last = key;
      return;
    }
    st.cur_r = nr;
    st.cur_c = nc;
    ++st.moves;
    st.last = key;
    st.msg = std::string("the shears sit on station ") +
             std::to_string(unsigned(loom_station(nr, nc))) + " , word " +
             loom_word_name(st.word[loom_station(nr, nc)]);
    return;
  }
  if (key == 'g') {
    const uintlen_t seat = loom_station(st.cur_r, st.cur_c);
    st.word[seat] = (st.word[seat] + 1) & 7u;
    ++st.moves;
    st.last = 'g';
    st.msg = std::string("station ") + std::to_string(unsigned(seat) / 10u) +
             std::to_string(unsigned(seat) % 10u) + " dyed " +
             loom_word_name(st.word[seat]);
    return;
  }
  if (key >= '1' && key <= '8') {
    const uintlen_t seat = loom_station(st.cur_r, st.cur_c);
    st.word[seat] = uintlen_t(key - '1');
    ++st.moves;
    st.last = key;
    st.msg = std::string("station dyed straight to ") +
             loom_word_name(st.word[seat]);
    return;
  }
  switch (key) {
  case 'o':
    st.almanac = !st.almanac;
    st.msg = st.almanac ? "the almanac pane opens -- join rows"
                        : "the almanac pane closes";
    st.last = 'o';
    break;
  case 'r':
    loomtrain_load(st);
    st.msg = "the wall is stripped -- dye anew";
    st.last = 'r';
    break;
  default:
    break; // unknown keys are ignored ( no state , no flash )
  }
}

inline void loomtrain_pad(const std::string &line, std::string &out) noexcept {
  const std::string fixed = line.substr(0, 80);
  out += fixed;
  if (fixed.size() < 80)
    out.append(80 - fixed.size(), ' ');
  out += '\n';
}

inline std::string loom_seed_string(const loomtrain_state_t &st) noexcept {
  std::string s;
  for (uintlen_t d = 1; d < loom_wall; ++d)
    s += loom_letters[st.word[d]];
  return s;
}

inline std::string loom_fold_string(const std::array<uintlen_t, loom_wall> &w) {
  const loom_draft_t fold = loom_fold(w);
  std::string s;
  for (uintlen_t d = 1; d < loom_wall; ++d)
    s += loom_letter_of(fold.analysis_of_def[d]);
  return s;
}

inline std::string loomtrain_digest(const loomtrain_state_t &st,
                                    const loom_draft_t &fold) noexcept {
  std::string out = "[D] c";
  out += std::to_string(unsigned(st.cur_r));
  out += ',';
  out += std::to_string(unsigned(st.cur_c));
  out += " s";
  out += loom_seed_string(st);
  out += " w";
  out += loom_letter_of(fold.analysis_of_def[9]);
  out += " m";
  out += std::to_string(unsigned(st.moves));
  out += " k";
  out += st.last;
  out += " o";
  out += st.outcome;
  return out;
}

inline void loomtrain_render(loomtrain_state_t &st, std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const char pulse[4] = {'|', '/', '-', '\\'};
  std::string title = "THE ESPALIER LOOM -- the lattice dyer ";
  title += pulse[st.tick % 4];
  loomtrain_pad(std::string(80, ' ').replace((80 - title.size()) / 2,
                                             title.size(), title),
                out);
  loomtrain_pad(" move hjkl/wasd  g cycle word  1-8 dye word  o almanac  r "
                "strip  q quit",
                out);
  const loom_draft_t fold = loom_fold(st.word);
  {
    std::string hud = " seat ";
    hud += std::to_string(unsigned(st.cur_r));
    hud += ',';
    hud += std::to_string(unsigned(st.cur_c));
    hud += " station ";
    hud += std::to_string(unsigned(loom_station(st.cur_r, st.cur_c)));
    hud += " word ";
    hud += loom_word_name(st.word[loom_station(st.cur_r, st.cur_c)]);
    hud += "  moves ";
    hud += std::to_string(unsigned(st.moves));
    hud += "  crown folds to ";
    hud += loom_letter_of(fold.analysis_of_def[9]);
    hud += "  target ";
    hud += loom_word_name(loom_target_word);
    loomtrain_pad(" " + hud, out);
  }
  loomtrain_pad(std::string(" >> ") + st.msg.substr(0, 76), out);
  // the trained wall : the soil + the nine stations , seed -> folded word
  {
    const std::vector<std::vector<uintlen_t>> rows = loom_rows();
    for (uintlen_t d = 0; d < loom_wall; ++d) {
      const bool held = d == loom_station(st.cur_r, st.cur_c);
      const bool crown = d == 9;
      std::string row = held ? " >" : "  ";
      row += std::to_string(unsigned(d) / 10u);
      row += std::to_string(unsigned(d) % 10u);
      row += d == 0 ? " soil  " : " branch";
      row += crown ? "* " : "  ";
      row += "seed ";
      row += d == 0 ? std::string("IMPURE")
                    : std::string(loom_word_name(st.word[d]));
      row += " -> fold ";
      row += loom_letter_of(fold.analysis_of_def[d]);
      row += "  args ";
      if (rows[d].empty()) {
        row += "-";
      } else {
        for (uintlen_t i = 0; i < uintlen_t(rows[d].size()); ++i) {
          if (i)
            row += ',';
          row += std::to_string(unsigned(rows[d][i]));
        }
      }
      loomtrain_pad(row.substr(0, 80), out);
    }
  }
  loomtrain_pad(" " + loomtrain_digest(st, fold), out);
  loomtrain_pad(" words: 1 ROT 2 SUM 3 MUL 4 LIN 5 CPY 6 SEL 7 POL 8 SAGE "
                "( letters R S M L C X P G , U unpredictable )",
                out);
  if (st.almanac) {
    const uintlen_t w = st.word[loom_station(st.cur_r, st.cur_c)];
    std::string row = " join(";
    row += loom_letters[w];
    row += ",.) :";
    for (uintlen_t x = 0; x < 8; ++x)
      row += std::string(" ") + loom_letters[uintlen_t(loom_def_t::join_op(
                                    loom_op_t(w), loom_op_t(x)))];
    loomtrain_pad(row, out);
  } else {
    loomtrain_pad("", out);
  }
  if (st.outcome == 'B')
    loomtrain_pad(" >>> THE LOOM BLOOMS -- the crown folds to POL , the wall "
                  "is trained <<<",
                  out);
  else
    loomtrain_pad("", out);
  uintlen_t lines = 0;
  for (char c : out)
    lines += uintlen_t(c == '\n');
  while (lines < 24) {
    loomtrain_pad("", out);
    ++lines;
  }
  out.resize(loom_frame_bytes);
  // the win check rides the sweep 's own answer , re-derived this frame
  if (st.outcome == 'p' &&
      fold.analysis_of_def[9].op() == loom_op_t(loom_target_word) &&
      !fold.analysis_of_def[9].is_unpredictable()) {
    st.outcome = 'B';
    st.msg = "THE LOOM BLOOMS -- the crown folds to POL";
  }
}

} // namespace loomtrain_detail

// the app face : the closure 's captures ARE the state .
inline tui_app_t make_loomtrain_app() noexcept {
  loomtrain_detail::loomtrain_state_t st{};
  loomtrain_detail::loomtrain_load(st);
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      loomtrain_detail::loomtrain_apply_key(st, key);
    ++st.tick;
    loomtrain_detail::loomtrain_render(st, io);
    if (st.quit) {
      // one last disciplined frame : the goodbye face
      const std::string bye = "THE ESPALIER LOOM closed -- the wall keeps "
                              "its counsel";
      const std::string line =
          std::string(80, ' ').replace((80 - bye.size()) / 2, bye.size(), bye);
      io.replace(uintlen_t(7), 80, line);
      return false;
    }
    return true;
  };
  return app;
}

namespace loomtrain_detail {

inline bool loomtrain_audit_frames(const std::string &frames,
                                   uintlen_t expect_count,
                                   const char *&why) noexcept {
  why = "";
  if (frames.size() % loom_frame_bytes != 0) {
    why = "frame stream is not a whole number of 1951-byte frames";
    return false;
  }
  const uintlen_t count = frames.size() / loom_frame_bytes;
  if (count != expect_count) {
    why = "frame count mismatch";
    return false;
  }
  for (uintlen_t frame = 0; frame < count; ++frame) {
    const std::string one =
        frames.substr(uintlen_t(frame) * loom_frame_bytes, loom_frame_bytes);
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

inline std::string loomtrain_last_digest(const std::string &frames) noexcept {
  if (frames.size() < loom_frame_bytes)
    return "";
  const std::string last =
      frames.substr(frames.size() - loom_frame_bytes, loom_frame_bytes);
  const uintlen_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  const uintlen_t end = last.find('\n', hit);
  std::string out = last.substr(hit, end - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back(); // the 80-column pad is not part of the digest
  return out;
}

inline uint64_t loomtrain_next(uint64_t &state) noexcept {
  constexpr uint64_t mul = 6364136223846793005ULL;
  constexpr uint64_t add = 1442695040888963407ULL;
  state = state * mul + add;
  uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  z = z ^ (z >> 31);
  return z;
}

// the independent replay model ( the fuzz oracle ) : the shell is hand
// rolled , the crown 's fold comes from the lib 's eager oracle face (
// make_oracle ) -- a different lib face than the app 's sweep , so the
// digest comparison is a genuine cross-face differential .
struct loomtrain_model_t {
  std::array<uintlen_t, loom_wall> word{};
  int cur_r{0}, cur_c{0};
  uintlen_t moves{};
  char last{'.'};
  char outcome{'p'};

  void load() {
    const uintlen_t opening[loom_wall] = {0, 5, 1, 2, 0, 6, 5, 1, 2, 5};
    for (uintlen_t d = 0; d < loom_wall; ++d)
      word[d] = opening[d];
    cur_r = 0;
    cur_c = 0;
    moves = 0;
    last = '.';
    outcome = 'p';
  }
  char crown_letter() const {
    const loom_draft_t fold =
        loom_draft_t::make_oracle(loom_forest(), loom_seeds_of(word));
    return loom_letter_of(fold.analysis_of_def[9]);
  }
  void key(char k) {
    if (k == 'q')
      return;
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
      if (nr < 0 || nc < 0 || nr > 2 || nc > 2) {
        last = k; // clamped : the seat holds , the flash still lands
        return;
      }
      cur_r = nr;
      cur_c = nc;
      ++moves;
      last = k;
      settle();
      return;
    }
    if (k == 'g') {
      const uintlen_t seat = loom_station(cur_r, cur_c);
      word[seat] = (word[seat] + 1) & 7u;
      ++moves;
      last = 'g';
      settle();
      return;
    }
    if (k >= '1' && k <= '8') {
      const uintlen_t seat = loom_station(cur_r, cur_c);
      word[seat] = uintlen_t(k - '1');
      ++moves;
      last = k;
      settle();
      return;
    }
    if (k == 'o') {
      last = 'o';
      return; // the almanac pane is not part of the digest
    }
    if (k == 'r') {
      load();
      last = 'r';
      return;
    }
  }
  void settle() {
    if (outcome == 'p' && crown_letter() == loom_letters[loom_target_word])
      outcome = 'B';
  }
  std::string digest() const {
    std::string out = "[D] c";
    out += std::to_string(unsigned(cur_r));
    out += ',';
    out += std::to_string(unsigned(cur_c));
    out += " s";
    for (uintlen_t d = 1; d < loom_wall; ++d)
      out += loom_letters[word[d]];
    out += " w";
    out += crown_letter();
    out += " m";
    out += std::to_string(unsigned(moves));
    out += " k";
    out += last;
    out += " o";
    out += outcome;
    return out;
  }
};

} // namespace loomtrain_detail

inline bool run_loomtrain_facts() noexcept {
  using namespace loomtrain_detail;
  int total = 0;
  int failed = 0;
  auto fact = [&](bool ok, const char *why) noexcept {
    ++total;
    if (!ok) {
      ++failed;
      std::printf("loomtrain fact failed: %s\n", why);
    }
  };
  {
    // the opening frame : the sweep 's own fold of the opening dyeing
    tui_app_t app = make_loomtrain_app();
    std::string frames;
    tui_host_t::run_scripted(app, "", 1, frames);
    fact(loomtrain_last_digest(frames) == "[D] c0,0 sXSMRPXSMX wG m0 k. op",
         "the opening digest pins the seat , dyeing , crown fold G");
  }
  {
    // the fold table of the opening wall ( the sweep 's answer )
    const std::string folds = loom_fold_string([] {
      loomtrain_state_t st;
      loomtrain_load(st);
      return st.word;
    }());
    fact(folds == "XSMUPGPGG",
         "the opening dyeing folds to XSMUPGPGG ( the ROT station falls "
         "unpredictable )");
    // the oracle face trains the same wall
    const loom_draft_t sweep = loom_fold([] {
      loomtrain_state_t st;
      loomtrain_load(st);
      return st.word;
    }());
    const loom_draft_t oracle =
        loom_draft_t::make_oracle(loom_forest(), loom_seeds_of([] {
                                    loomtrain_state_t st;
                                    loomtrain_load(st);
                                    return st.word;
                                  }()));
    fact(sweep.analysis_of_def == oracle.analysis_of_def,
         "the sweep and the oracle train ONE wall ( the opening dyeing )");
  }
  {
    // the uniform dyeings : every word dyes the whole wall -- pinned crowns
    bool table = true;
    char crowns[8];
    for (uintlen_t w = 0; w < 8; ++w) {
      std::array<uintlen_t, loom_wall> words{};
      words[0] = 0;
      for (uintlen_t d = 1; d < loom_wall; ++d)
        words[d] = w;
      crowns[w] = loom_letter_of(loom_fold(words).analysis_of_def[9]);
    }
    const char want[8] = {'U', 'S', 'M', 'L', 'U', 'X', 'P', 'G'};
    for (uintlen_t w = 0; w < 8; ++w)
      table = table && crowns[w] == want[w];
    fact(table, "the uniform dyeings fold the crown to U S M L U X P G "
                "( ROT and CPY fall unpredictable )");
  }
  {
    // the keys : moves move the shears , dyes dye , digits set words
    tui_app_t app = make_loomtrain_app();
    std::string frames;
    tui_host_t::run_scripted(app, "l", 1, frames);
    fact(loomtrain_last_digest(frames) == "[D] c0,1 sXSMRPXSMX wG m1 kl op",
         "'l' walks the shears to seat 0,1");
    tui_app_t app2 = make_loomtrain_app();
    std::string frames2;
    tui_host_t::run_scripted(app2, "j", 1, frames2);
    fact(loomtrain_last_digest(frames2) == "[D] c1,0 sXSMRPXSMX wG m1 kj op",
         "'j' walks the shears to seat 1,0 ( a different stream )");
    tui_app_t app3 = make_loomtrain_app();
    std::string frames3;
    tui_host_t::run_scripted(app3, "7", 1, frames3);
    fact(loomtrain_last_digest(frames3) == "[D] c0,0 sPSMRPXSMX wG m1 k7 op",
         "'7' dyes station 1 straight to POL");
    tui_app_t app4 = make_loomtrain_app();
    std::string frames4;
    tui_host_t::run_scripted(app4, "g", 1, frames4);
    fact(loomtrain_last_digest(frames4) == "[D] c0,0 sPSMRPXSMX wG m1 kg op",
         "'g' cycles station 1 's word SEL -> POL");
    tui_app_t app5 = make_loomtrain_app();
    std::string frames5;
    tui_host_t::run_scripted(app5, "kk", 1, frames5);
    fact(loomtrain_last_digest(frames5) == "[D] c0,0 sXSMRPXSMX wG m0 kk op",
         "a clamped 'kk' moves nothing ( the shears stay )");
  }
  {
    // four DIFFERENT scripts render DIFFERENT frames
    tui_app_t a = make_loomtrain_app();
    tui_app_t b = make_loomtrain_app();
    tui_app_t c = make_loomtrain_app();
    tui_app_t d = make_loomtrain_app();
    std::string fa, fb, fc, fd;
    tui_host_t::run_scripted(a, "l", 2, fa);
    tui_host_t::run_scripted(b, "j", 2, fb);
    tui_host_t::run_scripted(c, "7", 2, fc);
    tui_host_t::run_scripted(d, "g", 2, fd);
    fact(fa != fb && fb != fc && fc != fd && fa != fc && fb != fd && fa != fd,
         "scripts l / j / 7 / g render four different frame streams");
  }
  {
    // the almanac pane : 'o' paints the join row of the seat 's word
    tui_app_t a = make_loomtrain_app();
    tui_app_t b = make_loomtrain_app();
    std::string fa, fb;
    tui_host_t::run_scripted(a, "o", 1, fa);
    tui_host_t::run_scripted(b, "", 1, fb);
    fact(fa != fb && fa.find("join(X,.)") != std::string::npos,
         "'o' opens the almanac pane ( the join row of the seat 's word )");
  }
  {
    // the win walk : nine '7's dye the whole wall POL , the crown folds POL
    const char *script = "7l7l7j7h7h7j7l7l7";
    tui_app_t app = make_loomtrain_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 2, frames);
    fact(loomtrain_last_digest(frames) == "[D] c2,2 sPPPPPPPPP wP m17 k7 oB",
         "the nine-dye walk blooms the loom ( crown folds to POL )");
    bool banner = false;
    for (uintlen_t frame = 0; frame + loom_frame_bytes <= frames.size();
         frame += loom_frame_bytes)
      banner = banner || frames.find("THE LOOM BLOOMS", frame + 7) <
                             frame + loom_frame_bytes;
    fact(banner, "the bloom frames carry the THE LOOM BLOOMS banner");
    tui_app_t app2 = make_loomtrain_app();
    std::string frames2;
    tui_host_t::run_scripted(app2, std::string(script) + "ljj", 0, frames2);
    fact(loomtrain_last_digest(frames2) == "[D] c2,2 sPPPPPPPPP wP m17 k7 oB",
         "after the bloom the wall is frozen ( keys land nowhere )");
  }
  {
    // determinism : the same script renders byte-identical frames
    tui_app_t a = make_loomtrain_app();
    tui_app_t b = make_loomtrain_app();
    std::string fa, fb;
    tui_host_t::run_scripted(a, "ljo7g", 4, fa);
    tui_host_t::run_scripted(b, "ljo7g", 4, fb);
    fact(fa == fb, "the same script twice renders byte-identical streams");
    const char *why = "";
    fact(loomtrain_audit_frames(fa, 9, why),
         "the 9-frame stream audits clean (24x80 , CSI-clean , prefix)");
  }
  {
    // the frame audit : 12 frames via run_scripted
    tui_app_t app = make_loomtrain_app();
    std::string frames;
    tui_host_t::run_scripted(app, "ggo7", 8, frames);
    const char *why = "";
    fact(loomtrain_audit_frames(frames, 12, why),
         "the 12-frame stream audits clean (24x80 , CSI-clean , prefix)");
  }
  {
    // the idle frames : empty input still renders a settled frame
    tui_app_t app = make_loomtrain_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app, "", 5, frames);
    fact(steps == 5 && frames.size() == 5 * loom_frame_bytes,
         "an empty script with settle 5 renders 5 idle frames");
    fact(frames.substr(0, loom_frame_bytes) !=
             frames.substr(3 * loom_frame_bytes),
         "idle frames animate ( the pulse char turns ) but the digest holds");
    fact(loomtrain_last_digest(frames) == "[D] c0,0 sXSMRPXSMX wG m0 k. op",
         "5 idle ticks leave the state untouched");
  }
  {
    // the strip key restores the opening digest
    tui_app_t app = make_loomtrain_app();
    std::string frames;
    tui_host_t::run_scripted(app, "l7gj8r", 0, frames);
    fact(loomtrain_last_digest(frames) == "[D] c0,0 sXSMRPXSMX wG m0 kr op",
         "'r' after five actions restores the opening dyeing");
  }
  {
    // unknown keys are ignored ( no state , no flash )
    tui_app_t app = make_loomtrain_app();
    std::string frames;
    tui_host_t::run_scripted(app, "zzz", 1, frames);
    fact(loomtrain_last_digest(frames) == "[D] c0,0 sXSMRPXSMX wG m0 k. op",
         "unknown keys change nothing");
  }
  {
    // 'q' quits on the first step
    tui_app_t app = make_loomtrain_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app, "lq", 0, frames);
    fact(steps == 1 && frames.size() == 1 * loom_frame_bytes,
         "'q' quits after one kept frame ( the goodbye frame is dropped )");
  }
  {
    // the end-to-end piped face : the capture ends in the goodbye frame
    tui_host_t host_a;
    tui_app_t app = make_loomtrain_app();
    std::string capture;
    host_a.run_piped(app, "lg7q", 2, capture);
    tui_host_t host_b;
    tui_app_t app2 = make_loomtrain_app();
    std::string capture2;
    host_b.run_piped(app2, "kq", 2, capture2);
    const bool whole = capture.size() >= loom_frame_bytes &&
                       capture2.size() >= loom_frame_bytes;
    fact(whole, "run_piped captures whole frames end-to-end ( both queues )");
    const std::string tail =
        whole ? capture.substr(capture.size() - loom_frame_bytes)
              : std::string();
    fact(whole && tail.compare(0, 7, "\x1b[2J\x1b[H") == 0 &&
             tail.find("THE ESPALIER LOOM closed") != std::string::npos,
         "the piped capture ends in the whole goodbye frame");
  }
  std::printf("loomtrain: %d facts, %d failed\n", total, failed);
  return failed == 0;
}

// >= 1000 deterministic seeded checks : the sweep vs the eager oracle on
// LCG walls and LCG dyeings of THIS wall ( the lattice laws along the
// way ) , then random key scripts replayed through the real app vs the
// independent model .
inline int run_loomtrain_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  using namespace loomtrain_detail;
  uint64_t state = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks = 0;
  uintlen_t fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 1000;
  // arm A : LCG dyeings of THIS wall -- sweep vs oracle + random walls
  for (uintlen_t round = 0; round < rounds; ++round) {
    std::array<uintlen_t, loom_wall> words{};
    for (uintlen_t d = 1; d < loom_wall; ++d)
      words[d] = uintlen_t(loomtrain_next(state) % 8u);
    const auto seeds = loom_seeds_of(words);
    const loom_draft_t sweep = loom_draft_t::make(loom_forest(), seeds);
    const loom_draft_t oracle = loom_draft_t::make_oracle(loom_forest(), seeds);
    ++checks;
    if (sweep.analysis_of_def != oracle.analysis_of_def)
      ++fails;
    // the random wall : LCG rows + LCG seeds , both faces
    const uintlen_t n = 4 + uintlen_t(loomtrain_next(state) % 13u);
    std::vector<std::vector<uintlen_t>> rows(n);
    std::vector<loom_def_t> wall_seeds(n);
    for (uintlen_t d = 0; d < n; ++d) {
      const uintlen_t argc =
          d ? uintlen_t(loomtrain_next(state) % 3u) + 1 : uintlen_t{};
      for (uintlen_t a = 0; a < argc; ++a)
        rows[size_t(d)].push_back(uintlen_t(loomtrain_next(state) % d));
      wall_seeds[size_t(d)] =
          d ? loom_def_t::make_def(loom_def_t::invalid_target,
                                   loom_op_t(loomtrain_next(state) % 8u))
            : loom_def_t::make_impure();
    }
    const auto forest = make_basic_forest<version_t{}>(rows);
    const loom_draft_t w_sweep = loom_draft_t::make(forest, wall_seeds);
    const loom_draft_t w_oracle = loom_draft_t::make_oracle(forest, wall_seeds);
    ++checks;
    if (w_sweep.analysis_of_def != w_oracle.analysis_of_def)
      ++fails;
    loom_draft_t staged = loom_draft_t::make_copy_targets(forest, wall_seeds);
    const uintlen_t sc = staged.update_operations();
    loom_draft_t oracle_copy =
        loom_draft_t::make_copy_targets(forest, wall_seeds);
    const uintlen_t oc = oracle_copy.update_operation_oracle();
    ++checks;
    if (sc != oc)
      ++fails;
    // the join law draws ( idem , comm , assoc , the mask fold )
    const uintlen_t a = uintlen_t(loomtrain_next(state) % 8u);
    const uintlen_t b = uintlen_t(loomtrain_next(state) % 8u);
    const uintlen_t c = uintlen_t(loomtrain_next(state) % 8u);
    const uintlen_t mask = uintlen_t(loomtrain_next(state) % 256u);
    loom_op_t folded = loom_op_t::value_alias_op;
    for (uintlen_t bit = 0; bit < 8; ++bit)
      if ((mask >> bit) & 1)
        folded = loom_def_t::join_op(folded, loom_op_t(bit));
    ++checks;
    if (loom_def_t::join_op(loom_op_t(a), loom_op_t(b)) !=
            loom_def_t::join_op(loom_op_t(b), loom_op_t(a)) ||
        loom_def_t::join_op(loom_def_t::join_op(loom_op_t(a), loom_op_t(b)),
                            loom_op_t(c)) !=
            loom_def_t::join_op(
                loom_op_t(a),
                loom_def_t::join_op(loom_op_t(b), loom_op_t(c))) ||
        loom_def_t::join_lattice(uint8_t(mask)) != folded)
      ++fails;
  }
  // arm B : random key scripts through the real app vs the model ( no 'q' )
  const char key_set[] = "hjklwasdg1234567or";
  for (uintlen_t round = 0; round < rounds; ++round) {
    const uintlen_t len = 1 + uintlen_t(loomtrain_next(state) % 14u);
    std::string script;
    for (uintlen_t idx = 0; idx < len; ++idx)
      script += key_set[loomtrain_next(state) % (sizeof key_set - 1)];
    tui_app_t app = make_loomtrain_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 2, frames);
    loomtrain_model_t model;
    model.load();
    for (char k : script)
      model.key(k);
    model.settle();
    ++checks;
    if (loomtrain_last_digest(frames) != model.digest())
      ++fails;
    ++checks;
    if (frames.size() != (script.size() + 2) * loom_frame_bytes)
      ++fails;
  }
  std::printf("loomtrain selffuzz: %llu checks, %llu failed\n",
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
run_test_graph_users_tui_live_comp_agent_e_usage_loomtrain(int argc,
                                                           char **argv) {
  (void)argc;
  (void)argv;
  // ( 0 , 0 ) = the entry 's own defaults ( the rounds count + the golden seed
  // ) .
  return run_loomtrain_selffuzz(0, 0);
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_live_comp_agent_e_loomtrain_FILE_
