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
// usage_planetlattice.hpp -- ROUND 2 / project 1 of agent_a THE CLOCKWORK
// ORRERY : PLANETLATTICE , the gear-class lattice console . the orrery 's
// drive train is one SSA def graph riding the LINEAR header
// ( ssa_linear_analysis.hpp -- the round 's bonus seat ) : the barrel is
// the impure world input , every other gear is one def whose args are the
// gears that drive it , and the class of every def is the lattice join of
// its seed with the classes upstream . EVERY step re-runs
// def_linear_analysis_result_t::make ( the sweep ) and the 'g' pane runs
// make_oracle beside it -- THE CRITERION ( sweep == oracle ) is a live
// toggle , not a pinned promise . the keys re-dye the seeds ( 1-7 the
// seven families , 8 a stamped const ) , cut the clutch ( 'c' empties the
// gear 's args row -- the freewheel : the analysis prices it a dependent
// const , the freeze cascades down the train , the planets lock ) , wind
// the barrel ( 'w' a three-beat jump ) and watch the planets crawl at
// their class speeds . cause : the keys mutate the seed table + the arg
// graph ; effect : the re-run lattice re-dyes every gear + the sky band
// redraws at the new speeds .
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_live_comp_agent_a_planetlattice_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_live_comp_agent_a_planetlattice_FILE_
#include "../../../../ssa_linear_analysis.hpp"
#include "../../../tui_host.hpp"

namespace mjz::graph_ns::test_ns {
namespace planetlattice_detail {

using namespace mjz;
using namespace mjz::graph_ns;

using pl_draft_t = def_linear_analysis_result_t<version_t{}>;
using pl_def_t = pl_draft_t::def_t;
using pl_op_t = pl_def_t::op_flag_e;
using pl_forest_t = traversal_result_t<version_t{}>;

inline constexpr uintlen_t pl_gears = 10;
inline constexpr uintlen_t pl_frame_bytes = uintlen_t(7 + 24 * 81);

// the drive train : rows [ d ] = the gears whose motion feeds d ( the SSA
// args of the def ) . d0 is the barrel ( the impure mainspring ) , d8 the
// moon arbor , d9 saturn 's arbor -- the two planets the player watches .
inline std::vector<std::vector<uintlen_t>> pl_rows() {
  return {{},        // d0 the barrel ( impure -- the world 's input )
          {0},       // d1 the center pinion ( the first tick )
          {1},       // d2 the going-train ratio
          {0, 2},    // d3 the anchor 's join
          {3},       // d4 the pallet
          {4},       // d5 the crutch
          {0, 1, 5}, // d6 the wide tick
          {6},       // d7 the wheel 's face
          {2, 5},    // d8 the moon arbor ( a planet )
          {8}};      // d9 saturn 's arbor ( a planet )
}

// the opening seed table : the class each gear is BORN with ( before the
// lattice joins it with its args ) .
inline std::vector<pl_def_t> pl_seeds() {
  return {pl_def_t::make_impure(),
          pl_def_t::make_args_only_added(),
          pl_def_t::make_args_mult_by_consts(),
          pl_def_t::make_select_merge(),
          pl_def_t::make_value_alias(3),
          pl_def_t::make_linear_transformation(),
          pl_def_t::make_polynomial(),
          pl_def_t::make_general_pure_function(),
          pl_def_t::make_args_mult_by_consts(),
          pl_def_t::make_args_only_added()};
}

inline const char *pl_gear_name(uintlen_t d) noexcept {
  static const char *names[pl_gears] = {"the barrel",      "the center pinion",
                                        "the train ratio", "the anchor",
                                        "the pallet",      "the crutch",
                                        "the wide tick",   "the wheel face",
                                        "the moon arbor",  "saturn arbor"};
  return names[d];
}

// the class ladder 's vocabulary ( the non-constlike faces only -- the
// constlike faces are named from the def itself below ) .
inline const char *pl_family(pl_op_t op) noexcept {
  switch (op) {
  case pl_op_t::impure_or_constlike_op:
    return "ASH";
  case pl_op_t::args_only_added_op:
    return "SUM";
  case pl_op_t::args_mult_by_consts_op:
    return "MUL";
  case pl_op_t::linear_transformation_op:
    return "LIN";
  case pl_op_t::value_alias_op:
    return "CPY";
  case pl_op_t::select_merge_op:
    return "SEL";
  case pl_op_t::mul_by_nonconst_op:
    return "POLY";
  default:
    return "SAGE";
  }
}

// the class of one def as the console prints it ( constlike faces split :
// CONST the stamped , dcon the freewheel , unit the never-driven ) .
inline std::string pl_class_text(const pl_def_t &def) noexcept {
  if (def.is_impure())
    return std::string("ASH");
  if (def.is_const())
    return std::string("CONST");
  if (def.is_dependent_const())
    return std::string("dcon");
  if (def.is_uninitialized())
    return std::string("unit");
  return std::string(pl_family(def.op()));
}

// THE ALMANAC : the beats per tick a class turns the planets at . the
// ladder 's speed law : the lower families spin fast , the crown crawls ,
// the constlike faces lock .
inline uintlen_t pl_speed(const pl_def_t &def) noexcept {
  if (def.is_constlike() || def.is_uninitialized() || def.is_impure())
    return 0;
  switch (def.op()) {
  case pl_op_t::value_alias_op:
    return 5;
  case pl_op_t::args_only_added_op:
    return 4;
  case pl_op_t::args_mult_by_consts_op:
    return 3;
  case pl_op_t::linear_transformation_op:
    return 2;
  case pl_op_t::select_merge_op:
    return 2;
  case pl_op_t::mul_by_nonconst_op:
    return 1;
  default:
    return 1;
  }
}

// the live kernel : the whole console 's one question -- what does the
// sweep say about the train RIGHT NOW .
inline pl_draft_t pl_wind(const std::vector<std::vector<uintlen_t>> &rows,
                          const std::vector<pl_def_t> &seeds) noexcept {
  return pl_draft_t::make(make_basic_forest<version_t{}>(rows), seeds);
}

struct pl_state_t {
  std::vector<std::vector<uintlen_t>> rows{};
  std::vector<pl_def_t> seeds{};
  uintlen_t cursor{1};
  uintlen_t tick{};
  bool oracle{false};
  bool quit{false};
  std::string msg{"the bench is wound -- press the keys"};
};

inline void pl_load(pl_state_t &st) noexcept {
  st.rows = pl_rows();
  st.seeds = pl_seeds();
  st.cursor = 1;
  st.tick = 0;
  st.oracle = false;
  st.quit = false;
  st.msg = "the bench is wound -- press the keys";
}

inline void pl_apply_key(pl_state_t &st, char key) noexcept {
  switch (key) {
  case 'h':
  case 'j':
    st.cursor = (st.cursor + pl_gears - 1) % pl_gears;
    st.msg = std::string("cursor -> d") + char('0' + st.cursor) + " " +
             pl_gear_name(st.cursor);
    return;
  case 'l':
  case 'k':
    st.cursor = (st.cursor + 1) % pl_gears;
    st.msg = std::string("cursor -> d") + char('0' + st.cursor) + " " +
             pl_gear_name(st.cursor);
    return;
  case 'w':
    st.tick += 3;
    st.msg = "the mainspring winds a three-beat jump";
    return;
  case 'g':
    st.oracle = !st.oracle;
    st.msg = st.oracle ? "the oracle pane is up ( sweep vs flash )"
                       : "the oracle pane is down";
    return;
  case 'r':
    pl_load(st);
    st.msg = "the bench resets to the pinned opening train";
    return;
  case 'q':
    st.quit = true;
    return;
  case 'c': {
    if (st.cursor == 0) {
      st.msg = "the barrel cannot be unclutched ( it drives the world )";
      return;
    }
    if (st.rows[size_t(st.cursor)].empty()) {
      st.rows[size_t(st.cursor)] = pl_rows()[size_t(st.cursor)];
      st.msg = std::string("clutch ENGAGED -- d") + char('0' + st.cursor) +
               "'s drive returns";
    } else {
      st.rows[size_t(st.cursor)].clear();
      st.msg = std::string("clutch CUT -- d") + char('0' + st.cursor) +
               " freewheels , the train behind it freezes";
    }
    return;
  }
  default:
    break;
  }
  if (key >= '1' && key <= '8') {
    const uintlen_t pick = uintlen_t(key - '1'); // 0 cpy .. 6 sage , 7 const
    if (st.cursor == 0) {
      st.msg = "the barrel stays ASH -- the mainspring is the world's input";
      return;
    }
    static const pl_op_t table[8] = {
        pl_op_t::value_alias_op,           pl_op_t::args_only_added_op,
        pl_op_t::args_mult_by_consts_op,   pl_op_t::linear_transformation_op,
        pl_op_t::select_merge_op,          pl_op_t::mul_by_nonconst_op,
        pl_op_t::general_pure_function_op, pl_op_t::impure_or_constlike_op};
    if (pick == 7) {
      st.seeds[size_t(st.cursor)] = pl_def_t::make_const(7);
      st.msg = std::string("d") + char('0' + st.cursor) +
               " is stamped a CONST hand ( it cannot ride )";
      return;
    }
    if (pick == 0) {
      const auto &row = st.rows[size_t(st.cursor)];
      st.seeds[size_t(st.cursor)] =
          row.empty() ? pl_def_t::make_uninitialized()
                      : pl_def_t::make_value_alias(row.front());
      st.msg = std::string("d") + char('0' + st.cursor) +
               " re-dyed CPY ( the transparent link )";
      return;
    }
    st.seeds[size_t(st.cursor)] =
        pl_def_t::make_def(pl_def_t::invalid_target, table[pick]);
    st.msg = std::string("d") + char('0' + st.cursor) +
             std::string(" re-dyed ") + pl_family(table[pick]);
    return;
  }
  st.msg = std::string("the key '") + key +
           "' is not on the bench -- try hjkl 1-8 c w g r q";
}

inline void pl_pad(std::string &out, const std::string &text) noexcept {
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

inline void pl_render(const pl_state_t &st, std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const char pulse[4] = {'|', '/', '-', '\\'};
  std::string title = "PLANETLATTICE -- the gear-class lattice console ";
  title += pulse[st.tick % 4];
  pl_pad(out, std::string(80, ' ').replace((80 - title.size()) / 2,
                                           title.size(), title));
  pl_pad(out, "");
  pl_pad(out, " keys: hjkl=cursor 1-7=re-dye gear 8=const c=clutch w=wind"
              " g=oracle r=reset q=quit");
  pl_pad(out, "");
  const pl_draft_t r = pl_wind(st.rows, st.seeds);
  for (uintlen_t d{}; d < pl_gears; ++d) {
    std::string line = "  ";
    line += st.cursor == d ? ">>" : "  ";
    line += " d";
    line += char('0' + d);
    line += ' ';
    std::string name = pl_gear_name(d);
    line += name;
    line.append(uintlen_t(18 - name.size() < 1 ? 1 : 18 - name.size()), ' ');
    line += pl_class_text(r.analysis_of_def[size_t(d)]);
    line.append(6, ' ');
    std::string args = "args:";
    if (st.rows[size_t(d)].empty())
      args += " CUT";
    else
      for (uintlen_t a : st.rows[size_t(d)]) {
        args += ' ';
        args += char('0' + a);
      }
    args += "  seed:";
    args += st.seeds[size_t(d)].is_impure()
                ? std::string("ASH")
                : (st.seeds[size_t(d)].is_const()
                       ? std::string("CONST")
                       : pl_family(st.seeds[size_t(d)].op()));
    line += args;
    pl_pad(out, line);
  }
  pl_pad(out, "");
  { // the sky band : the sun + the two planets at their class speeds
    std::string sky(80, ' ');
    sky[39] = '(';
    sky[40] = ')';
    const uintlen_t moon_speed = pl_speed(r.analysis_of_def[8]);
    const uintlen_t ring_speed = pl_speed(r.analysis_of_def[9]);
    const uintlen_t mcol =
        moon_speed ? uintlen_t(1 + (moon_speed * st.tick) % 77) : 6;
    const uintlen_t scol =
        ring_speed ? uintlen_t(1 + (ring_speed * st.tick) % 77) : 72;
    sky[mcol] = moon_speed ? 'M' : 'o';
    sky[scol] = ring_speed ? 'S' : 'o';
    pl_pad(out, sky);
    pl_pad(out, " the sky: ()=the barrel sun , M=the moon arbor ( d8 ) , S="
                "saturn ( d9 ) ,");
    pl_pad(out, "        o=a locked planet ( constlike ) -- speed is the "
                "class almanac");
  }
  pl_pad(out, "");
  if (st.oracle) {
    const pl_draft_t oracle = pl_draft_t::make_oracle(
        make_basic_forest<version_t{}>(st.rows), st.seeds);
    bool same = oracle.analysis_of_def == r.analysis_of_def;
    pl_draft_t staged = pl_draft_t::make_copy_targets(
        make_basic_forest<version_t{}>(st.rows), st.seeds);
    const uintlen_t sweep_count = staged.update_operations();
    std::string pane = " oracle pane: THE CRITERION sweep==flash ... ";
    pane += same ? "PASS" : "FAIL";
    pane += " , nonconst ";
    pane += std::to_string(unsigned(r.total_nonconst_count));
    pane += " , re-dyed ";
    pane += std::to_string(unsigned(sweep_count));
    pl_pad(out, pane);
    pl_pad(out, " the lattice: join(cpy,X)=X join(ash,X)=X join(sum,mul)=LIN");
    pl_pad(out, " join(sel,X)=SAGE ( X!=cpy/ash ) -- the crown swallows");
  } else {
    pl_pad(out, " the lattice rides ssa_linear_analysis.hpp -- every step");
    pl_pad(out, " re-runs make () over the train ; 'g' runs make_oracle ()");
    pl_pad(out, " beside it ( THE CRITERION , the round 's bonus seat )");
  }
  pl_pad(out, std::string(" note: ") + st.msg);
  std::string digest = "[D] g";
  digest += char('0' + st.cursor);
  digest += " k";
  digest += st.seeds[size_t(st.cursor)].is_impure()
                ? '0'
                : char('1' + uint32_t(st.seeds[size_t(st.cursor)].op()));
  digest += " c";
  uintlen_t mask{};
  for (uintlen_t d{1}; d < pl_gears; ++d)
    if (st.rows[size_t(d)].empty())
      mask |= uintlen_t(1) << (d - 1);
  digest += std::to_string(unsigned(mask));
  digest += " t";
  digest += std::to_string(unsigned(st.tick));
  digest += " o";
  digest += char('0' + (st.oracle ? 1 : 0));
  pl_pad(out, digest);
  while (out.size() < pl_frame_bytes)
    pl_pad(out, "");
  out.resize(pl_frame_bytes);
}

inline bool pl_audit_frames(const std::string &frames, uintlen_t expect_count,
                            const char *&why) noexcept {
  why = "";
  if (frames.size() % pl_frame_bytes != 0) {
    why = "frame stream is not a whole number of 1951-byte frames";
    return false;
  }
  const uintlen_t count = frames.size() / pl_frame_bytes;
  if (count != expect_count) {
    why = "frame count mismatch";
    return false;
  }
  for (uintlen_t frame = 0; frame < count; ++frame) {
    const std::string one =
        frames.substr(uintlen_t(frame) * pl_frame_bytes, pl_frame_bytes);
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

inline std::string pl_last_digest(const std::string &frames) noexcept {
  if (frames.size() < pl_frame_bytes)
    return "";
  const std::string last =
      frames.substr(frames.size() - pl_frame_bytes, pl_frame_bytes);
  const uintlen_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  const uintlen_t end = last.find('\n', hit);
  std::string out = last.substr(hit, end - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}

inline uint64_t pl_next(uint64_t &state) noexcept {
  constexpr uint64_t mul = 6364136223846793005ULL;
  constexpr uint64_t add = 1442695040888963407ULL;
  state = state * mul + add;
  uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  z = z ^ (z >> 31);
  return z;
}

// THE INDEPENDENT JOIN ORACLE ( the author 's own ladder , re-derived from
// the first principles -- no table , no impl walk ) .
inline pl_op_t pl_brute_join(pl_op_t a, pl_op_t b) noexcept {
  if (a == b)
    return a;
  if (a == pl_op_t::value_alias_op)
    return b;
  if (b == pl_op_t::value_alias_op)
    return a;
  if (a == pl_op_t::impure_or_constlike_op)
    return b;
  if (b == pl_op_t::impure_or_constlike_op)
    return a;
  if (a == pl_op_t::general_pure_function_op ||
      b == pl_op_t::general_pure_function_op)
    return pl_op_t::general_pure_function_op;
  if (a == pl_op_t::mul_by_nonconst_op || b == pl_op_t::mul_by_nonconst_op)
    return (a == pl_op_t::select_merge_op || b == pl_op_t::select_merge_op)
               ? pl_op_t::general_pure_function_op
               : pl_op_t::mul_by_nonconst_op;
  if (a == pl_op_t::select_merge_op || b == pl_op_t::select_merge_op)
    return pl_op_t::general_pure_function_op;
  return pl_op_t::linear_transformation_op;
}

inline pl_op_t pl_brute_fold(uint8_t lattice) noexcept {
  pl_op_t acc = pl_op_t::value_alias_op;
  for (uintlen_t bit{}; bit < 8; ++bit)
    if ((lattice >> bit) & 1)
      acc = pl_brute_join(acc, pl_op_t(bit));
  return acc;
}

// THE INDEPENDENT SHADOW MODEL : the raw bench state the keys mutate --
// no lib calls at all . the fuzz compares the app 's embedded digest with
// the model 's own step-for-step transition ( per-gear seed digits , the
// clutch mask , the cursor , the tick , the pane bit ) .
struct pl_model_t {
  uintlen_t cursor{1};
  uintlen_t tick{};
  uintlen_t mask{};
  std::string kdigit{"0236547832"}; // d0..d9 : the opening seed digits
  bool oracle{false};

  void load() noexcept {
    cursor = 1;
    tick = 0;
    mask = 0;
    kdigit = "0236547832";
    oracle = false;
  }
  void step(char k) noexcept {
    switch (k) {
    case 'h':
    case 'j':
      cursor = (cursor + pl_gears - 1) % pl_gears;
      break;
    case 'l':
    case 'k':
      cursor = (cursor + 1) % pl_gears;
      break;
    case 'w':
      tick += 3;
      break;
    case 'g':
      oracle = !oracle;
      break;
    case 'r':
      load();
      break;
    case 'c':
      if (cursor != 0)
        mask ^= uintlen_t(1) << (cursor - 1);
      break;
    default:
      // '1'..'7' re-dye the cursor 's seed ( cpy sum mul lin sel poly sage )
      // , '8' stamps a CONST hand ; the barrel refuses both
      if (k >= '1' && k <= '8' && cursor != 0)
        kdigit[size_t(cursor)] = k == '8' ? '1' : char('1' + kdigit_of(k));
      break;
    }
    ++tick;
  }
  static uintlen_t kdigit_of(char k) noexcept {
    // the op digit each key stamps : 1->cpy(4) 2->sum(1) 3->mul(2) 4->lin(3)
    // 5->sel(5) 6->poly(6) 7->sage(7) ; the digit is '1'+op
    static const uintlen_t table[7] = {4, 1, 2, 3, 5, 6, 7};
    return table[uintlen_t(k - '1')];
  }
  std::string digest() const noexcept {
    std::string out = "[D] g";
    out += char('0' + cursor);
    out += " k";
    out += kdigit[size_t(cursor)];
    out += " c";
    out += std::to_string(unsigned(mask));
    out += " t";
    out += std::to_string(unsigned(tick));
    out += " o";
    out += char('0' + (oracle ? 1 : 0));
    return out;
  }
};

} // namespace planetlattice_detail

// the app face : the closure 's captures ARE the bench state .
inline tui_app_t make_planetlattice_app() noexcept {
  planetlattice_detail::pl_state_t st{};
  planetlattice_detail::pl_load(st);
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      planetlattice_detail::pl_apply_key(st, key);
    ++st.tick;
    planetlattice_detail::pl_render(st, io);
    if (st.quit) {
      const std::string bye_title = "PLANETLATTICE closed -- the lattice rests";
      const std::string bye_line = std::string(80, ' ').replace(
          (80 - bye_title.size()) / 2, bye_title.size(), bye_title);
      io.replace(uintlen_t(7), 80, bye_line);
      return false;
    }
    return true;
  };
  return app;
}

namespace planetlattice_detail {

inline int pl_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  if (!ok) {
    ++failed;
    std::printf("planetlattice: %s ... FAIL\n", desc);
  } else {
    std::printf("planetlattice: %s ... PASS\n", desc);
  }
  return ok ? 0 : 1;
}

inline int run_planetlattice_facts() noexcept {
  using namespace planetlattice_detail;
  int total = 0;
  int failed = 0;
  const auto rows = pl_rows();
  const auto seeds = pl_seeds();
  const pl_forest_t forest = make_basic_forest<version_t{}>(rows);
  const pl_draft_t r = pl_wind(rows, seeds);

  pl_fact(forest.is_graph() && forest.node_count() == pl_gears &&
              forest.edge_count() == 13,
          "the train : 10 gears over 13 drive arcs ( the def graph )", total,
          failed);
  {
    std::string classes;
    for (uintlen_t d{}; d < pl_gears; ++d)
      classes += pl_class_text(r.analysis_of_def[size_t(d)]) + " ";
    pl_fact(classes == "ASH SUM MUL SAGE CPY LIN SAGE SAGE SAGE SUM ",
            "the opening dye : ash sum mul , then the anchor 's join floods "
            "SAGE while the pallet CPY rides the anchor + the crutch LIN "
            "holds ( the copy-prop retargets keep the low families )",
            total, failed);
  }
  pl_fact(r.total_nonconst_count == 10,
          "all ten words price nonconst at the opening", total, failed);
  pl_fact(pl_draft_t::make_oracle(forest, seeds).analysis_of_def ==
              r.analysis_of_def,
          "THE CRITERION : the sweep + the oracle flash ONE image of the "
          "train",
          total, failed);
  {
    pl_draft_t staged = pl_draft_t::make_copy_targets(forest, seeds);
    const std::vector<pl_def_t> pre = staged.analysis_of_def;
    const uintlen_t sc = staged.update_operations();
    pl_draft_t oracle_copy = pl_draft_t::make_copy_targets(forest, seeds);
    const uintlen_t oc = oracle_copy.update_operation_oracle();
    uintlen_t diff{};
    for (uintlen_t d{}; d < pl_gears; ++d)
      diff += uintlen_t(staged.analysis_of_def[size_t(d)].op() !=
                        pre[size_t(d)].op());
    pl_fact(sc == oc && sc == diff,
            "the sweep 's re-dye count == the oracle 's == the true count",
            total, failed);
    pl_fact(!staged.update_operations() && !staged.update_operation_oracle(),
            "a second sweep re-dyes nothing ( the fixpoint )", total, failed);
  }
  {
    // the clutch : cutting d1 's args row freewheels the d1->d2 branch ,
    // the live branch re-prices ( d3 SEL , d8 MUL ) -- the observed split
    std::vector<std::vector<uintlen_t>> cut = rows;
    cut[1].clear();
    const pl_draft_t frozen = pl_wind(cut, seeds);
    pl_fact(frozen.analysis_of_def[1].is_dependent_const() &&
                frozen.analysis_of_def[2].is_dependent_const(),
            "THE FREEWHEEL : cutting d1 's clutch prices d1 + d2 both "
            "dependent consts ( the freeze stops at the branch )",
            total, failed);
    pl_fact(frozen.analysis_of_def[3].op() == pl_op_t::select_merge_op &&
                frozen.analysis_of_def[8].op() ==
                    pl_op_t::args_mult_by_consts_op &&
                frozen.total_nonconst_count == 8,
            "the LIVE branch re-prices under the cut : d3 SEL + d8 MUL ( 8 "
            "nonconst words -- the dominator retarget answers differently )",
            total, failed);
  }
  {
    // the moon cut : d8 's own clutch -- BOTH planets freeze ( d9 's only
    // arg is the moon arbor )
    std::vector<std::vector<uintlen_t>> mcut = rows;
    mcut[8].clear();
    const pl_draft_t mfrozen = pl_wind(mcut, seeds);
    pl_fact(mfrozen.analysis_of_def[8].is_constlike() &&
                mfrozen.analysis_of_def[9].is_constlike() &&
                mfrozen.total_nonconst_count == 8,
            "the moon-arbor cut freezes BOTH planets ( d8 + d9 constlike )",
            total, failed);
  }
  {
    // the restore : the pinned row back -- the dye returns
    std::vector<std::vector<uintlen_t>> cut = rows;
    cut[1].clear();
    cut[1].push_back(0);
    pl_draft_t back = pl_wind(cut, seeds);
    pl_fact(back.analysis_of_def == r.analysis_of_def,
            "re-engaging the clutch returns the exact opening dye", total,
            failed);
  }
  {
    // the almanac : the 256-mask fold vs the brute ladder
    uintlen_t agree{};
    for (uintlen_t m{}; m < 256; ++m)
      agree += uintlen_t(pl_def_t::join_lattice(uint8_t(m)) ==
                         pl_brute_fold(uint8_t(m)));
    pl_fact(agree == 256,
            "the almanac fold : join_lattice == the brute ladder on all 256 "
            "masks",
            total, failed);
  }
  {
    const pl_def_t moon = r.analysis_of_def[8];
    const pl_def_t ring = r.analysis_of_def[9];
    pl_fact(pl_speed(moon) == 1 && pl_speed(ring) == 4,
            "the opening speeds : the moon SAGE crawls ( 1 beat ) , saturn "
            "SUM strides ( 4 beats )",
            total, failed);
  }
  {
    // the keys : one key per step , the live re-run answers
    tui_app_t app = make_planetlattice_app();
    std::string frames;
    tui_host_t::run_scripted(app, "lll", 0, frames);
    pl_fact(pl_last_digest(frames) == "[D] g4 k5 c0 t3 o0",
            "script lll : the cursor walks to d4 ( the CPY seed , digit 5 )",
            total, failed);
  }
  {
    tui_app_t app = make_planetlattice_app();
    std::string frames;
    tui_host_t::run_scripted(app, "lll5", 0, frames);
    const pl_draft_t dyed = pl_wind(pl_rows(), [&] {
      std::vector<pl_def_t> s = pl_seeds();
      s[4] = pl_def_t::make_select_merge();
      return s;
    }());
    pl_fact(dyed.analysis_of_def[4].op() == pl_op_t::select_merge_op &&
                dyed.analysis_of_def[8].op() ==
                    pl_op_t::general_pure_function_op &&
                pl_last_digest(frames) == "[D] g4 k6 c0 t4 o0",
            "script lll5 : d4 re-dyed SEL ( the class column answers ) , d8 "
            "holds SAGE ( the moon keeps its class ) , digest k6",
            total, failed);
    const std::string last =
        frames.substr(frames.size() - pl_frame_bytes, pl_frame_bytes);
    pl_fact(last.find("d4 the pallet") != std::string::npos &&
                last.find("SEL") != std::string::npos,
            "the lll5 frame shows d4 's line carrying the SEL dye", total,
            failed);
  }
  {
    tui_app_t app = make_planetlattice_app();
    std::string frames;
    tui_host_t::run_scripted(app, "lc", 0, frames);
    pl_fact(pl_last_digest(frames) == "[D] g2 k3 c2 t2 o0",
            "script lc : the cursor cuts d2 's clutch ( mask 2 ) after one "
            "step",
            total, failed);
  }
  {
    // the moon-cut script : 7 l 's walk the cursor to d8 , the cut locks
    // BOTH planets -- the sky row shows o o with no M and no S
    tui_app_t app = make_planetlattice_app();
    std::string frames;
    tui_host_t::run_scripted(app, "lllllllc", 0, frames);
    const std::string sky = frames.substr(frames.size() - pl_frame_bytes)
                                .substr(uintlen_t(7 + 15 * 81), 80);
    pl_fact(pl_last_digest(frames) == "[D] g8 k3 c128 t8 o0" &&
                sky.find('M') == std::string::npos &&
                sky.find('S') == std::string::npos &&
                sky.find('o') != std::string::npos,
            "script lllllllc : the moon cut locks BOTH planets ( the sky row "
            "shows o o , no M , no S )",
            total, failed);
  }
  {
    tui_app_t app = make_planetlattice_app();
    std::string frames;
    tui_host_t::run_scripted(app, "ww", 0, frames);
    pl_fact(pl_last_digest(frames) == "[D] g1 k2 c0 t8 o0",
            "script ww : the two winds carry the tick to 8 ( 1+3 + 1+3 )",
            total, failed);
  }
  {
    tui_app_t app = make_planetlattice_app();
    std::string frames;
    tui_host_t::run_scripted(app, "g", 0, frames);
    pl_fact(pl_last_digest(frames) == "[D] g1 k2 c0 t1 o1",
            "a single 'g' lifts the oracle pane ( digest o1 )", total, failed);
    tui_app_t app2 = make_planetlattice_app();
    std::string frames2;
    tui_host_t::run_scripted(app2, "gww", 0, frames2);
    pl_fact(frames2.find("THE CRITERION sweep==flash ... PASS") !=
                std::string::npos,
            "the oracle pane prints THE CRITERION verdict PASS live", total,
            failed);
  }
  {
    // determinism : the same script twice renders byte-identical frames
    tui_app_t app_a = make_planetlattice_app();
    tui_app_t app_b = make_planetlattice_app();
    std::string fa, fb;
    tui_host_t::run_scripted(app_a, "lll5cw", 4, fa);
    tui_host_t::run_scripted(app_b, "lll5cw", 4, fb);
    pl_fact(fa == fb, "the same script twice renders byte-identical streams",
            total, failed);
    const char *why = "";
    pl_fact(pl_audit_frames(fa, 10, why),
            "the 10-frame stream audits clean ( 24x80 , CSI-clean )", total,
            failed);
  }
  {
    // three DIFFERENT scripts render DIFFERENT frames
    tui_app_t a = make_planetlattice_app();
    tui_app_t b = make_planetlattice_app();
    tui_app_t c = make_planetlattice_app();
    std::string fa, fb, fc;
    tui_host_t::run_scripted(a, "h", 2, fa);
    tui_host_t::run_scripted(b, "l", 2, fb);
    tui_host_t::run_scripted(c, "3", 2, fc);
    pl_fact(fa != fb && fb != fc && fa != fc,
            "scripts h / l / 3 render three different frame streams", total,
            failed);
  }
  {
    tui_app_t app = make_planetlattice_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app, "", 5, frames);
    pl_fact(steps == 5 && frames.size() == 5 * pl_frame_bytes,
            "an empty script with settle 5 renders 5 idle frames", total,
            failed);
    pl_fact(frames.substr(0, pl_frame_bytes) !=
                frames.substr(3 * pl_frame_bytes),
            "idle frames animate ( the pulse turns ) but the digest holds",
            total, failed);
    pl_fact(pl_last_digest(frames) == "[D] g1 k2 c0 t5 o0",
            "5 idle ticks advance only the tick ( the state holds )", total,
            failed);
  }
  {
    tui_app_t app = make_planetlattice_app();
    std::string frames;
    tui_host_t::run_scripted(app, "lll5", 0, frames);
    std::string frames2;
    tui_host_t::run_scripted(app, "r", 0, frames2);
    pl_fact(pl_last_digest(frames2) == "[D] g1 k2 c0 t1 o0",
            "'r' after four keys restores the opening digest", total, failed);
  }
  {
    // THE FRAME AUDIT : 12 frames , 24x80 , via run_scripted
    tui_app_t app = make_planetlattice_app();
    std::string frames;
    tui_host_t::run_scripted(app, "lll5cwgw", 4, frames);
    const char *why = "";
    pl_fact(pl_audit_frames(frames, 12, why),
            "THE FRAME AUDIT : the 12-frame stream ( 8 keys + 4 settles ) "
            "audits clean",
            total, failed);
    const uintlen_t distinct = frames.size() / pl_frame_bytes > 12
                                   ? 12
                                   : uintlen_t(frames.size() / pl_frame_bytes);
    pl_fact(distinct == 12, "exactly 12 frames ride the audit window", total,
            failed);
  }
  {
    // the end-to-end piped face : both queues live
    tui_host_t host;
    tui_app_t app = make_planetlattice_app();
    std::string capture;
    host.run_piped(app, "lq", 30, capture);
    const bool whole = capture.size() >= pl_frame_bytes;
    pl_fact(whole &&
                capture.substr(capture.size() - pl_frame_bytes)
                        .compare(0, 7, "\x1b[2J\x1b[H") == 0 &&
                capture.find("PLANETLATTICE closed") != std::string::npos,
            "the piped capture ends in the whole PLANETLATTICE goodbye frame",
            total, failed);
  }
  {
    tui_app_t app = make_planetlattice_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app, "lq", 0, frames);
    pl_fact(steps == 1,
            "'q' quits on the second step of lq ( the goodbye frame is the "
            "last )",
            total, failed);
  }
  std::printf("planetlattice facts: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}

// >= 1000 deterministic seeded checks : the lattice vs the brute ladder on
// random trains + random key scripts replayed through the real app vs the
// shadow model .
inline int run_planetlattice_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  using namespace planetlattice_detail;
  uint64_t state = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks = 0;
  uintlen_t fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 1000;
  // arm A : random trains -- the sweep vs the oracle + the fixpoint + the
  // join laws + the almanac fold
  for (uintlen_t round{}; round < rounds; ++round) {
    const uintlen_t n = 4 + uintlen_t(pl_next(state) % 8);
    std::vector<std::vector<uintlen_t>> rows(n);
    std::vector<pl_def_t> seeds(n);
    for (uintlen_t d = 0; d < n; ++d) {
      const uintlen_t argc = d ? uintlen_t(pl_next(state) % 4) : uintlen_t{};
      for (uintlen_t a{}; a < argc; ++a)
        rows[size_t(d)].push_back(uintlen_t(pl_next(state) % d));
      if (!argc) {
        switch (pl_next(state) % 3) {
        case 0:
          seeds[size_t(d)] = pl_def_t::make_impure();
          break;
        case 1:
          seeds[size_t(d)] = pl_def_t::make_const(1 + pl_next(state) % 8);
          break;
        default:
          seeds[size_t(d)] = pl_def_t::make_uninitialized();
          break;
        }
        continue;
      }
      if (argc == 1 && (pl_next(state) % 4) == 0)
        seeds[size_t(d)] =
            pl_def_t::make_value_alias(uintlen_t(rows[size_t(d)].front()));
      else
        seeds[size_t(d)] = pl_def_t::make_def(uintlen_t(pl_next(state) % 8),
                                              pl_op_t(pl_next(state) % 8));
    }
    const auto args = make_basic_forest<version_t{}>(rows);
    const pl_draft_t sweep = pl_draft_t::make(args, seeds);
    const pl_draft_t oracle = pl_draft_t::make_oracle(args, seeds);
    ++checks;
    if (sweep.analysis_of_def != oracle.analysis_of_def)
      ++fails;
    pl_draft_t staged = pl_draft_t::make_copy_targets(args, seeds);
    const std::vector<pl_def_t> pre = staged.analysis_of_def;
    const uintlen_t sc = staged.update_operations();
    pl_draft_t oracle_copy = pl_draft_t::make_copy_targets(args, seeds);
    const uintlen_t oc = oracle_copy.update_operation_oracle();
    uintlen_t diff{};
    for (uintlen_t d = 0; d < n; ++d)
      diff += uintlen_t(staged.analysis_of_def[size_t(d)].op() !=
                        pre[size_t(d)].op());
    ++checks;
    if (sc != oc || sc != diff)
      ++fails;
    ++checks;
    if (staged.update_operations() || staged.update_operation_oracle())
      ++fails;
    const uint8_t wick = uint8_t(pl_next(state) % 256);
    pl_def_t w = pl_def_t::make_impure();
    w.set_lattice(wick);
    ++checks;
    if (w.op() != pl_brute_fold(wick))
      ++fails;
    const uintlen_t a = uintlen_t(pl_next(state) % 8);
    const uintlen_t b = uintlen_t(pl_next(state) % 8);
    ++checks;
    if (pl_def_t::join_op(pl_op_t(a), pl_op_t(b)) !=
        pl_def_t::join_op(pl_op_t(b), pl_op_t(a)))
      ++fails;
    ++checks;
    if (pl_def_t::join_op(pl_op_t(a), pl_op_t(b)) !=
        pl_brute_join(pl_op_t(a), pl_op_t(b)))
      ++fails;
    const pl_def_t tooth = pl_def_t::make_def(3, pl_op_t(a));
    const bool want =
        tooth.is_unpredictable()
            ? (pl_op_t::impure_or_constlike_op == pl_op_t(b))
            : pl_def_t::join_op(pl_op_t(b), pl_op_t(a)) == pl_op_t(b);
    ++checks;
    if (tooth.is_in_class(pl_op_t(b)) != want)
      ++fails;
  }
  // arm B : random key scripts through the real app vs the shadow model
  const std::string key_bag = "hjkl1234567cgwr";
  for (uintlen_t round{}; round < 400; ++round) {
    pl_model_t model;
    model.load();
    std::string script;
    const uintlen_t len = uintlen_t(6 + pl_next(state) % 25);
    for (uintlen_t idx = 0; idx < len; ++idx)
      script += key_bag[uintlen_t(pl_next(state) % key_bag.size())];
    tui_app_t app = make_planetlattice_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 3, frames);
    for (char k : script)
      model.step(k);
    for (uintlen_t i{}; i < 3; ++i)
      model.step(0); // the settle steps carry no key
    ++checks;
    if (pl_last_digest(frames) != model.digest())
      ++fails;
    const char *why = "";
    ++checks;
    if (!pl_audit_frames(frames, uintlen_t(script.size() + 3), why))
      ++fails;
  }
  std::printf("planetlattice self-fuzz: %u checks, %u fails\n",
              unsigned(checks), unsigned(fails));
  return int(fails);
}

} // namespace planetlattice_detail

inline int run_planetlattice() noexcept {
  return planetlattice_detail::run_planetlattice_facts() |
         planetlattice_detail::run_planetlattice_selffuzz(1500,
                                                          0x706c616e657431ULL);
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
run_test_graph_users_tui_live_comp_agent_a_usage_planetlattice(int argc,
                                                               char **argv) {
  (void)argc;
  (void)argv;
  return planetlattice_detail::run_planetlattice_facts();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_live_comp_agent_a_planetlattice_FILE_
