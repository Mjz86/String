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
// usage_alloybench.hpp -- FOUNDRY project 1 : THE ALLOY BENCH ( the star
// seat : ssa_linear_analysis.hpp ) . the assay charge ledger is a live
// def-use melt -- the keys TEMPER a seat 's seed word ( the 10-word
// wheel FIRE / BRASS / BELL / TOOL / MELD / WILD / BLACK / POUR / PIG /
// VOID ) , the keys FLUX a seat 's band ( a second read two seats down ,
// the extra dep edge ) , and every keystroke re-runs the star sweep :
// the level-ordered lattice re-grades EVERY charge above ( the closure
// join beneath the floor -- cause : the keys ; effect : the graded frame
// ) . the sweep == make_oracle ( ) criterion + a naive closure brute
// both ride the audit , and the pour meter stamps the melt .
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_live_comp_agent_f_alloybench_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_live_comp_agent_f_alloybench_FILE_
#include "../../../../ssa_linear_analysis.hpp"
#include "../../../tui_host.hpp"

namespace mjz::graph_ns::test_ns {
namespace alloybench_detail {

using namespace mjz;
using namespace mjz::graph_ns;

using ab_draft_t = def_linear_analysis_result_t<version_t{}>;
using ab_def_t = ab_draft_t::def_t;
using ab_op_t = ab_def_t::op_flag_e;
using ab_forest_t = traversal_result_t<version_t{}>;

inline constexpr uintlen_t ab_seats = 12;
inline constexpr uintlen_t ab_frame_bytes = uintlen_t(7 + 24 * 81);
inline constexpr uintlen_t ab_words = 10;
inline constexpr uintlen_t ab_pour_max = 6;

// the seed word wheel : FIRE / BRASS / BELL / TOOL / MELD / WILD / BLACK
// / POUR / PIG / VOID .
inline const char *ab_word_name(uintlen_t w) noexcept {
  static const char *names[ab_words] = {"FIRE", "BRASS", "BELL",  "TOOL",
                                        "MELD", "WILD",  "BLACK", "POUR",
                                        "PIG",  "VOID"};
  return names[w % ab_words];
}

// the seat rows : c00 the fire , the charges , the pig , the cold mix ,
// the void charge , the skim .
inline std::vector<std::vector<uintlen_t>> ab_base_rows() {
  return {{},     // c00 the fire
          {0},    // c01
          {0, 1}, // c02
          {1, 2}, // c03
          {1},    // c04
          {},     // c05 the pig iron
          {5},    // c06 the cold mix
          {3},    // c07
          {2, 7}, // c08 the void charge
          {2, 7}, // c09
          {8},    // c10
          {0}};   // c11 the skim
}

// the initial word per seat ( round-one 's pinned melt ) .
inline const uintlen_t ab_initial_words[ab_seats] = {0, 1, 2, 4, 7, 8,
                                                     1, 5, 9, 3, 1, 1};

inline std::vector<ab_def_t>
ab_seed_of(const uintlen_t words[ab_seats],
           const std::vector<std::vector<uintlen_t>> &rows) noexcept {
  std::vector<ab_def_t> seeds(ab_seats);
  for (uintlen_t d{}; d < ab_seats; ++d) {
    switch (words[d]) {
    case 0:
      seeds[size_t(d)] = ab_def_t::make_impure();
      break;
    case 1:
      seeds[size_t(d)] = ab_def_t::make_def(ab_def_t::invalid_target,
                                            ab_op_t::args_only_added_op);
      break;
    case 2:
      seeds[size_t(d)] = ab_def_t::make_def(ab_def_t::invalid_target,
                                            ab_op_t::args_mult_by_consts_op);
      break;
    case 3:
      seeds[size_t(d)] = ab_def_t::make_def(ab_def_t::invalid_target,
                                            ab_op_t::linear_transformation_op);
      break;
    case 4:
      seeds[size_t(d)] = ab_def_t::make_def(ab_def_t::invalid_target,
                                            ab_op_t::select_merge_op);
      break;
    case 5:
      seeds[size_t(d)] = ab_def_t::make_def(ab_def_t::invalid_target,
                                            ab_op_t::mul_by_nonconst_op);
      break;
    case 6:
      seeds[size_t(d)] = ab_def_t::make_def(ab_def_t::invalid_target,
                                            ab_op_t::general_pure_function_op);
      break;
    case 7: // POUR : alias the seat 's first dep
      seeds[size_t(d)] =
          rows[size_t(d)].empty()
              ? ab_def_t::make_uninitialized()
              : ab_def_t::make_value_alias(rows[size_t(d)].front());
      break;
    case 8:
      seeds[size_t(d)] = ab_def_t::make_const(7);
      break;
    default: // VOID
      seeds[size_t(d)] = ab_def_t::make_uninitialized();
      break;
    }
  }
  return seeds;
}

// the grade names for the folded words ( the assay 's own hallmark ) .
inline const char *ab_grade(uintlen_t op) noexcept {
  switch (op) {
  case uintlen_t(ab_op_t::impure_or_constlike_op):
    return "FIRE";
  case uintlen_t(ab_op_t::args_only_added_op):
    return "BRASS";
  case uintlen_t(ab_op_t::args_mult_by_consts_op):
    return "BELL";
  case uintlen_t(ab_op_t::linear_transformation_op):
    return "TOOL";
  case uintlen_t(ab_op_t::value_alias_op):
    return "POUR";
  case uintlen_t(ab_op_t::select_merge_op):
    return "MELD";
  case uintlen_t(ab_op_t::mul_by_nonconst_op):
    return "WILD";
  default:
    return "BLACK";
  }
}

// the naive closure brute : for every live charge join the closure
// beneath its floor until the melt stills ( round one 's oracle ) .
inline std::vector<ab_def_t> ab_brute_words(const ab_draft_t &staged) noexcept {
  const uintlen_t n = staged.imidiate_dependancies_of_def.node_count();
  const auto depth = staged.dominance_depth();
  std::vector<ab_def_t> words = staged.analysis_of_def;
  bool again = true;
  while (again) {
    again = false;
    for (uintlen_t d{}; d < n; ++d) {
      const ab_def_t cur = words[size_t(d)];
      if (cur.is_unreducible_or_alias())
        continue;
      const uintlen_t floor_ =
          cur.has_target() ? depth[size_t(cur.target())] : uintlen_t();
      std::vector<uintlen_t> stack{d};
      std::vector<uint8_t> seen(n, uint8_t());
      seen[size_t(d)] = 1;
      ab_op_t acc = cur.op();
      while (!stack.empty()) {
        const uintlen_t x = stack.back();
        stack.pop_back();
        if (x != d && x != cur.target() && !words[size_t(x)].is_unreducible())
          acc = ab_def_t::join_op(acc, words[size_t(x)].op());
        for (uintlen_t dep :
             staged.imidiate_dependancies_of_def.get_row_of(x)) {
          if (seen[size_t(dep)] || words[size_t(dep)].is_unreducible() ||
              depth[size_t(dep)] <= floor_)
            continue;
          seen[size_t(dep)] = 1;
          stack.push_back(dep);
        }
      }
      ab_def_t next = cur;
      next.set_op(acc);
      if (!(next == words[size_t(d)])) {
        words[size_t(d)] = next;
        again = true;
      }
    }
  }
  return words;
}

struct ab_state_t {
  uintlen_t cursor{1};
  uintlen_t words[ab_seats]{};
  bool flux[ab_seats]{};
  uintlen_t pour{};
  uintlen_t tick{};
  bool quit{};
  std::string msg{"temper the seats -- the lattice re-grades the melt"};
};

inline void ab_reset(ab_state_t &st) noexcept {
  st.cursor = 1;
  for (uintlen_t d{}; d < ab_seats; ++d)
    st.words[d] = ab_initial_words[d];
  for (uintlen_t d{}; d < ab_seats; ++d)
    st.flux[d] = false;
  st.pour = 0;
  st.msg = "the bench resets to the pinned melt";
}

// the live melt : the rows + the seeds of the state , folded by the star .
struct ab_view_t {
  std::vector<std::vector<uintlen_t>> rows{};
  std::vector<ab_def_t> seeds{};
  std::unique_ptr<ab_draft_t> sweep{};
  std::unique_ptr<ab_draft_t> oracle{};
  uintlen_t flux_count{};
  uintlen_t remelt{};
};

inline void ab_recompute(const ab_state_t &st, ab_view_t &v) noexcept {
  v.rows = ab_base_rows();
  v.flux_count = 0;
  for (uintlen_t d = 2; d < ab_seats; ++d)
    if (st.flux[d]) {
      ++v.flux_count;
      if (std::find(v.rows[size_t(d)].begin(), v.rows[size_t(d)].end(),
                    d - 2) == v.rows[size_t(d)].end())
        v.rows[size_t(d)].push_back(d - 2);
    }
  v.seeds = ab_seed_of(st.words, v.rows);
  const auto forest = make_basic_forest<version_t{}>(v.rows);
  v.sweep = std::make_unique<ab_draft_t>(ab_draft_t::make(forest, v.seeds));
  v.oracle =
      std::make_unique<ab_draft_t>(ab_draft_t::make_oracle(forest, v.seeds));
  ab_draft_t staged = ab_draft_t::make_copy_targets(forest, v.seeds);
  const std::vector<ab_def_t> pre = staged.analysis_of_def;
  v.remelt = staged.update_operations();
  uintlen_t diff{};
  for (uintlen_t d = 0; d < ab_seats; ++d)
    diff += uintlen_t(staged.analysis_of_def[size_t(d)] != pre[size_t(d)]);
  v.remelt = diff;
}

inline void ab_apply_key(ab_state_t &st, char key) noexcept {
  if (st.quit)
    return;
  if (key == 'q') {
    st.quit = true;
    st.msg = "the bench closes -- the melt keeps its words";
    return;
  }
  switch (key) {
  case 'j':
    st.cursor = (st.cursor + 1) % ab_seats;
    st.msg = "the assay pen steps down the ledger";
    return;
  case 'k':
    st.cursor = (st.cursor + ab_seats - 1) % ab_seats;
    st.msg = "the assay pen steps up the ledger";
    return;
  case 't': {
    st.words[st.cursor] = (st.words[st.cursor] + 1) % ab_words;
    st.msg = std::string("c") + (st.cursor < 10 ? "0" : "") +
             std::to_string(st.cursor) + " tempered to " +
             ab_word_name(st.words[st.cursor]) + " -- the lattice re-grades";
    return;
  }
  case 'x': {
    if (st.cursor < 2) {
      st.msg = "no band beneath the fire to flux";
      return;
    }
    st.flux[st.cursor] = !st.flux[st.cursor];
    st.msg = st.flux[st.cursor]
                 ? std::string("the band fluxes : the seat reads two down")
                 : std::string("the band settles : the seat reads its rows");
    return;
  }
  case 'p':
    st.pour = st.pour + 1;
    if (st.pour > ab_pour_max) {
      st.pour = 0;
      st.msg = "the ladle pours the melt -- a fresh charge cycle";
    } else {
      st.msg = "the ladle pours -- the pour meter climbs";
    }
    return;
  case '0':
    ab_reset(st);
    return;
  default:
    return; // unknown keys : no state , no flash
  }
}

inline void ab_pad(const std::string &line, std::string &out) noexcept {
  const std::string fixed = line.substr(0, 80);
  out += fixed;
  if (fixed.size() < 80)
    out.append(80 - fixed.size(), ' ');
  out += '\n';
}

inline std::string ab_digest(const ab_state_t &st,
                             const ab_view_t &v) noexcept {
  const ab_def_t def = v.sweep->analysis_of_def[st.cursor];
  std::string out = "[D] c";
  out += st.cursor < 10 ? "0" : "";
  out += std::to_string(st.cursor);
  out += " w";
  out += std::to_string(st.words[st.cursor]);
  out += " o";
  out += std::to_string(unsigned(def.op()));
  out += " d";
  out += std::to_string(v.sweep->dominance_depth()[st.cursor]);
  out += " x";
  out += std::to_string(v.flux_count);
  out += " p";
  out += std::to_string(st.pour);
  out += " M";
  out += std::to_string(v.sweep->total_nonconst_count);
  out += " D";
  out += std::to_string(v.sweep->dominance_max_depth);
  out += " C";
  out += std::to_string(
      v.sweep->analysis_of_def == v.oracle->analysis_of_def ? 1u : 0u);
  out += " B";
  out += std::to_string(
      ab_brute_words(*v.sweep) == v.sweep->analysis_of_def ? 1u : 0u);
  return out;
}

inline void ab_render(ab_state_t &st, std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const char pulse[4] = {'|', '/', '-', '\\'};
  std::string title = "ALLOYBENCH -- the assay charge ledger ";
  title += pulse[st.tick % 4];
  ab_pad(title, out);
  ab_pad(" keys: j/k=pen  t=temper word  x=flux band  p=pour  0=reset  "
         "q=quit",
         out);
  ab_view_t v;
  ab_recompute(st, v);
  {
    char buf[96];
    std::snprintf(buf, sizeof buf,
                  " pen c%02u  word %-5s  flux %u  pour "
                  "%u/6  tick %u",
                  unsigned(st.cursor), ab_word_name(st.words[st.cursor]),
                  unsigned(v.flux_count), unsigned(st.pour), unsigned(st.tick));
    ab_pad(std::string(" ") + buf, out);
  }
  ab_pad(" >> " + st.msg, out);
  for (uintlen_t d{}; d < ab_seats; ++d) {
    const ab_def_t def = v.sweep->analysis_of_def[size_t(d)];
    const uintlen_t depth = v.sweep->dominance_depth()[size_t(d)];
    const char *grade = def.is_uninitialized()     ? "VOID"
                        : !depth && def.is_const() ? "PIG"
                        : !depth && def.is_dependent_const()
                            ? "COLD"
                            : ab_grade(unsigned(def.op()));
    std::string deps = "{";
    for (uintlen_t dep : v.rows[size_t(d)]) {
      deps += std::to_string(dep);
      deps += ",";
    }
    if (deps.size() > 1)
      deps.back() = '}';
    else
      deps += "}";
    const bool poured = st.pour == ab_pour_max;
    char buf[96];
    std::snprintf(buf, sizeof buf, " %s c%02u %-5s %-5s d%u %-6s %-9s",
                  d == st.cursor ? ">" : " ", unsigned(d),
                  ab_word_name(st.words[d]), grade, unsigned(depth),
                  deps.c_str(),
                  !depth                 ? "frozen"
                  : poured               ? "poured"
                  : def.is_unreducible() ? "barrier"
                                         : "molten");
    ab_pad(std::string(" ") + buf, out);
  }
  {
    std::string gauge = "heat [";
    for (uintlen_t i{}; i < 16; ++i)
      gauge += i <= st.pour * 16 / ab_pour_max ? '#' : '.';
    gauge += "]  pour [";
    for (uintlen_t i{}; i < 16; ++i)
      gauge += i <= st.tick % 16 ? '~' : '.';
    gauge += "]";
    ab_pad(" " + gauge, out);
  }
  ab_pad(
      std::string(" re-melted words this sweep: ") + std::to_string(v.remelt) +
          "   live charges: " + std::to_string(v.sweep->total_nonconst_count),
      out);
  ab_pad(std::string(" criterion sweep==oracle: ") +
             (v.sweep->analysis_of_def == v.oracle->analysis_of_def
                  ? "HALLMARK HOLDS"
                  : "DRIFT"),
         out);
  ab_pad(std::string(" brute closure == sweep: ") +
             (ab_brute_words(*v.sweep) == v.sweep->analysis_of_def ? "SAME MELT"
                                                                   : "SPLIT"),
         out);
  ab_pad(" the deepest seat: d" + std::to_string(v.sweep->dominance_max_depth) +
             "   the assay stamps every tempered seat",
         out);
  ab_pad(" " + ab_digest(st, v), out);
  while (out.size() < ab_frame_bytes)
    ab_pad("", out);
  out.resize(ab_frame_bytes);
}

} // namespace alloybench_detail

// the app face : the closure 's captures ARE the state .
inline tui_app_t make_alloybench_app() noexcept {
  alloybench_detail::ab_state_t st{};
  alloybench_detail::ab_reset(st);
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      alloybench_detail::ab_apply_key(st, key);
    ++st.tick;
    alloybench_detail::ab_render(st, io);
    if (st.quit) {
      const std::string bye = "ALLOYBENCH closed -- the melt keeps its words ";
      io.replace(uintlen_t(7), 80, bye + std::string(80 - bye.size(), ' '));
      return false;
    }
    return true;
  };
  return app;
}

namespace alloybench_detail {

inline std::string ab_model_digest(const ab_state_t &st) noexcept {
  ab_view_t v;
  ab_recompute(st, v);
  return ab_digest(st, v);
}

inline bool ab_audit_frames(const std::string &frames, uintlen_t expect_count,
                            const char *&why) noexcept {
  why = "";
  if (frames.size() % ab_frame_bytes != 0) {
    why = "the frame stream is not whole 1951-byte frames";
    return false;
  }
  const uintlen_t count = uintlen_t(frames.size() / ab_frame_bytes);
  if (count != expect_count) {
    why = "frame count mismatch";
    return false;
  }
  for (uintlen_t frame = 0; frame < count; ++frame) {
    const std::string one =
        frames.substr(size_t(frame) * ab_frame_bytes, ab_frame_bytes);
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

inline std::string ab_last_digest(const std::string &frames) noexcept {
  if (frames.size() < ab_frame_bytes)
    return "";
  const std::string last =
      frames.substr(frames.size() - ab_frame_bytes, ab_frame_bytes);
  const uintlen_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  const uintlen_t end = last.find('\n', hit);
  std::string out = last.substr(hit, end - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}

inline int ab_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  if (!ok) {
    ++failed;
    std::printf("alloybench: %s ... FAIL\n", desc);
  } else {
    std::printf("alloybench: %s ... PASS\n", desc);
  }
  return ok ? 0 : 1;
}

inline int run_alloybench() {
  int total = 0;
  int failed = 0;
  ab_state_t st{};
  ab_reset(st);
  ab_view_t v;
  ab_recompute(st, v);
  const ab_draft_t &r = *v.sweep;

  // the pinned melt ( the round-one bar , re-pinned on the fresh bench ) .
  ab_fact(r.analysis_of_def[0].op() == ab_op_t::impure_or_constlike_op &&
              r.dominance_depth()[0] == 1,
          "c00 the fire keeps FIRE + the depth-1 seat", total, failed);
  ab_fact(r.analysis_of_def[1].op() == ab_op_t::args_only_added_op,
          "c01 keeps BRASS ( the fire blocks the band )", total, failed);
  ab_fact(r.analysis_of_def[2].op() == ab_op_t::linear_transformation_op,
          "c02 BELL folds the BRASS band beneath into TOOL", total, failed);
  ab_fact(r.analysis_of_def[3].op() == ab_op_t::general_pure_function_op,
          "c03 MELD folds to BLACK ( join of BRASS + TOOL )", total, failed);
  ab_fact(r.analysis_of_def[4].is_alias() && r.analysis_of_def[4].target() == 1,
          "c04 the pour stays POUR ( target 1 )", total, failed);
  ab_fact(r.analysis_of_def[5].is_const() && r.dominance_depth()[5] == 0,
          "c05 the pig iron stays a const ( depth 0 )", total, failed);
  ab_fact(r.analysis_of_def[6].is_dependent_const() &&
              r.dominance_depth()[6] == 0,
          "c06 the cold mix freezes to a dependent const", total, failed);
  ab_fact(r.analysis_of_def[8].is_uninitialized(),
          "c08 the void charge answers the uninit barrier", total, failed);
  ab_fact(r.analysis_of_def[10].op() == ab_op_t::args_only_added_op,
          "c10 keeps BRASS through the void barrier", total, failed);
  ab_fact(r.dominance_max_depth == 3 && r.total_nonconst_count == 10,
          "the melt pins depth 3 + 10 live charges", total, failed);
  ab_fact(v.oracle->analysis_of_def == r.analysis_of_def,
          "the criterion : make ( ) == make_oracle ( )", total, failed);
  ab_fact(ab_brute_words(r) == r.analysis_of_def,
          "the brute closure stills at the same melt", total, failed);

  // the temper cause-and-effect : c01 BRASS -> BELL refolds the melt .
  {
    ab_state_t t{};
    ab_reset(t);
    t.words[1] = 2; // temper c01 to BELL
    ab_view_t w;
    ab_recompute(t, w);
    ab_fact(w.sweep->analysis_of_def[2].op() ==
                    ab_op_t::args_mult_by_consts_op &&
                w.sweep->analysis_of_def[3].op() ==
                    ab_op_t::general_pure_function_op,
            "tempering c01 to BELL keeps c02 BELL ( like words join flat ) "
            "+ c03 MELD still folds to BLACK",
            total, failed);
    ab_fact(w.sweep->analysis_of_def[1].op() == ab_op_t::args_mult_by_consts_op,
            "the tempered seat itself answers BELL", total, failed);
  }
  // the flux cause-and-effect : the c04 band fluxes down to c02 + fire .
  {
    ab_state_t t{};
    ab_reset(t);
    t.flux[4] = true; // c04 reads { 1 } + flux { 2 }
    ab_view_t w;
    ab_recompute(t, w);
    const uintlen_t dep_count = uintlen_t(w.rows[4].size());
    ab_fact(dep_count == 2 &&
                w.sweep->analysis_of_def[4].op() == ab_op_t::value_alias_op &&
                !w.sweep->analysis_of_def[4].has_target(),
            "the fluxed c04 reads 2 rows -- the extra band VOIDS the pure "
            "pour ( the multi-read kills the alias )",
            total, failed);
  }

  // the interactivity gate : the frames CHANGE under the keys .
  {
    tui_app_t app_a = make_alloybench_app();
    tui_app_t app_b = make_alloybench_app();
    std::string fa{}, fb{};
    tui_host_t::run_scripted(app_a, "jjtt", 0, fa);
    tui_host_t::run_scripted(app_b, "kkxx", 0, fb);
    ab_fact(fa != fb, "different key scripts answer different frame streams",
            total, failed);
    const std::string da = ab_last_digest(fa);
    const std::string db = ab_last_digest(fb);
    ab_fact(da.find("c03") != std::string::npos &&
                db.find("c11") != std::string::npos,
            "the pen rides to c03 under jj + back to c11 under kk", total,
            failed);
  }
  {
    tui_app_t app = make_alloybench_app();
    std::string f0{}, f1{};
    tui_host_t::run_scripted(app, "", 1, f0);
    tui_host_t::run_scripted(app, "t", 0, f1);
    ab_fact(f0 != f1,
            "the temper key changes the frame ( one key , one "
            "re-grade )",
            total, failed);
  }

  // the frame audit : 12 frames , 24x80 , CSI-clean .
  {
    tui_app_t app = make_alloybench_app();
    std::string frames{};
    const uintlen_t steps = tui_host_t::run_scripted(app, "jjxjxt", 6, frames);
    const char *why = "";
    ab_fact(steps == 12 && ab_audit_frames(frames, 12, why),
            "the 12-frame audit ( 24x80 , clear-screen , CSI-clean )", total,
            failed);
    if (steps != 12 || !ab_audit_frames(frames, 12, why))
      std::printf("alloybench: audit why: %s ( steps %u )\n", why,
                  unsigned(steps));
    const std::string dig = ab_last_digest(frames);
    ab_fact(dig.find("c04 w8") != std::string::npos &&
                dig.find("x2") != std::string::npos,
            "the last frame pins the tempered c04 PIG + the two fluxes", total,
            failed);
  }

  // the self-fuzz : LCG benches -- random key scripts vs the state model
  // + the star differential ( sweep == oracle == brute ) + the frame law .
  {
    uintlen_t checks = 0;
    uintlen_t fails = 0;
    uint64_t state = 0x616c6c6f7962ull;
    const auto next = [&state]() noexcept {
      state = state * 6364136223846793005ull + 1442695040888963407ull;
      return state >> 33;
    };
    for (uintlen_t round{}; round < 300; ++round) {
      std::string script;
      const uintlen_t n = 4 + uintlen_t(next() % 12);
      for (uintlen_t i{}; i < n; ++i) {
        static const char pool[8] = {'j', 'k', 't', 'x', 'p', '0', 'z', 'q'};
        script += pool[next() % 8];
      }
      // the model : a mirror state machine in the fuzz 's own hands .
      // the frames stop at the first quit key -- the model applies the
      // same prefix ( every key before the first 'q' ) .
      ab_state_t model{};
      ab_reset(model);
      uintlen_t applied{};
      for (char key : script) {
        if (key == 'q')
          break;
        ab_apply_key(model, key);
        ++applied;
      }
      tui_app_t app = make_alloybench_app();
      std::string frames{};
      tui_host_t::run_scripted(app, script, 0, frames);
      // arm A : the frame law ( count + 24x80 + CSI-clean ) .
      const char *why = "";
      ++checks;
      if (!ab_audit_frames(frames, applied, why))
        ++fails;
      // arm B : the app 's last digest vs the model 's fields ( the
      // quit key 's own frame never lands -- an empty stream when the
      // script opens with the quit key ) .
      const std::string dig = ab_last_digest(frames);
      const std::string want = ab_model_digest(model);
      ++checks;
      if (applied && dig != want)
        ++fails;
      // arm C : the star differential on the final state .
      {
        ab_view_t w;
        ab_recompute(model, w);
        ++checks;
        if (w.sweep->analysis_of_def != w.oracle->analysis_of_def)
          ++fails;
        ++checks;
        if (ab_brute_words(*w.sweep) != w.sweep->analysis_of_def)
          ++fails;
      }
    }
    std::printf("self-fuzz: %u checks, %u fails\n", unsigned(checks),
                unsigned(fails));
    if (fails)
      ++failed;
  }

  std::printf("alloybench: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}

} // namespace alloybench_detail

using alloybench_detail::run_alloybench;
} // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int
run_test_graph_users_tui_live_comp_agent_f_usage_alloybench(int argc,
                                                            char **argv) {
  (void)argc;
  (void)argv;
  return run_alloybench();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_live_comp_agent_f_alloybench_FILE_
