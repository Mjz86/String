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
// usage_escapewheel.hpp -- PROJECT 1 of agent_a THE CLOCKWORK ORRERY : the
// escapement . the escape wheel carries THE EIGHT TEETH ( the eight lattice
// ops ) and the anchor 's two pallets catch a pair per beat -- every beat 's
// sound is the join of the two teeth it catches . the two tables price every
// beat ( the 64-cell pair table + the 256-cell almanac fold ) , the class
// ladder prices every tooth 's family , and the tick train pins THE
// CRITERION ( make == make_oracle ) + the count + the valves .
#include "../../../../ssa_linear_analysis.hpp"

#ifndef MJZ_GUARD_test_graph_users_tui_wonder_comp_agent_a_usage_escapewheel_FILE_
#define MJZ_GUARD_test_graph_users_tui_wonder_comp_agent_a_usage_escapewheel_FILE_

namespace mjz::graph_ns::test_ns {

using ew_draft_t = def_linear_analysis_result_t<version_t{}>;
using ew_def_t = ew_draft_t::def_t;
using ew_op_t = ew_def_t::op_flag_e;
using ew_forest_t = traversal_result_t<version_t{}>;

// the tooth vocabulary : the eight teeth of the wheel .
inline const char *ew_tooth(ew_op_t op) noexcept {
  switch (op) {
  case ew_op_t::impure_or_constlike_op:
    return "ash";
  case ew_op_t::args_only_added_op:
    return "sum";
  case ew_op_t::args_mult_by_consts_op:
    return "mul";
  case ew_op_t::linear_transformation_op:
    return "lin";
  case ew_op_t::value_alias_op:
    return "cpy";
  case ew_op_t::select_merge_op:
    return "sel";
  case ew_op_t::mul_by_nonconst_op:
    return "poly";
  default:
    return "sage";
  }
}

// THE INDEPENDENT BEAT ORACLE : the author 's own ladder re-derived from the
// first principles ( the ash bottom , the transparent link , the sum-mul
// braid , the sel betrayal ) -- no table lookups , no impl walk .
inline ew_op_t ew_brute_join(ew_op_t a, ew_op_t b) noexcept {
  if (a == b)
    return a;
  if (a == ew_op_t::value_alias_op)
    return b;
  if (b == ew_op_t::value_alias_op)
    return a;
  if (a == ew_op_t::impure_or_constlike_op)
    return b;
  if (b == ew_op_t::impure_or_constlike_op)
    return a;
  if (a == ew_op_t::general_pure_function_op ||
      b == ew_op_t::general_pure_function_op)
    return ew_op_t::general_pure_function_op;
  if (a == ew_op_t::mul_by_nonconst_op || b == ew_op_t::mul_by_nonconst_op)
    return (a == ew_op_t::select_merge_op || b == ew_op_t::select_merge_op)
               ? ew_op_t::general_pure_function_op
               : ew_op_t::mul_by_nonconst_op;
  if (a == ew_op_t::select_merge_op || b == ew_op_t::select_merge_op)
    return ew_op_t::general_pure_function_op;
  return ew_op_t::linear_transformation_op;
}

// the folded beat over a lattice 's teeth -- the independent almanac fold .
inline ew_op_t ew_brute_fold(uint8_t lattice) noexcept {
  ew_op_t acc = ew_op_t::value_alias_op;
  for (uintlen_t bit{}; bit < 8; ++bit)
    if ((lattice >> bit) & 1)
      acc = ew_brute_join(acc, ew_op_t(bit));
  return acc;
}

// the tick train : the weight drops , the first tick counts ( SUM ) , the
// going train ratios ( MUL ) , the anchor chooses ( SEL ) , the pallet rides
// ( CPY ) , the crutch straightens ( LIN ) , the wide tick braids ( POLY ) ,
// the wheel 's face stays itself ( SAGE ) , the stamped hand cannot ride .
inline std::vector<std::vector<uintlen_t>> ew_rows() {
  return {{},        // d0 the driving weight ( impure )
          {0},       // d1 the first tick
          {1},       // d2 the going-train ratio
          {0, 2},    // d3 the anchor 's join
          {3},       // d4 the pallet ride
          {4},       // d5 the crutch
          {0, 1, 5}, // d6 the wide tick
          {6},       // d7 the wheel 's face
          {7}};      // d8 the stamped hand
}

inline std::vector<ew_def_t> ew_seeds() {
  return {ew_def_t::make_impure(),
          ew_def_t::make_args_only_added(),
          ew_def_t::make_args_mult_by_consts(),
          ew_def_t::make_select_merge(),
          ew_def_t::make_value_alias(3),
          ew_def_t::make_linear_transformation(),
          ew_def_t::make_polynomial(),
          ew_def_t::make_general_pure_function(),
          ew_def_t::make_const(7)};
}

inline ew_forest_t ew_forest() {
  return make_basic_forest<version_t{}>(ew_rows());
}

inline ew_draft_t ew_wind() {
  return ew_draft_t::make(ew_forest(), ew_seeds());
}

inline int ew_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  if (!ok) {
    ++failed;
    std::printf("escapewheel: %s ... FAIL\n", desc);
  } else {
    std::printf("escapewheel: %s ... PASS\n", desc);
  }
  return ok ? 0 : 1;
}

inline int run_escapewheel() {
  int total = 0;
  int failed = 0;
  const ew_draft_t r = ew_wind();

  // the words of the tick train ( the model is the referee )
  ew_fact(r.analysis_of_def[1].op() == ew_op_t::args_only_added_op &&
              r.analysis_of_def[1].target() == 0,
          "d1 the first tick counts SUM on the weight", total, failed);
  ew_fact(r.analysis_of_def[2].op() == ew_op_t::args_mult_by_consts_op &&
              r.analysis_of_def[2].target() == 1,
          "d2 the going train keeps MUL on its own arg ( the parameter rule )",
          total, failed);
  ew_fact(r.analysis_of_def[3].op() == ew_op_t::general_pure_function_op &&
              r.analysis_of_def[3].target() == 0,
          "d3 the anchor 's SEL rises SAGE over weight+ratio", total, failed);
  ew_fact(r.analysis_of_def[4].is_alias() && r.analysis_of_def[4].target() == 3,
          "d4 the pallet is a CPY of the anchor", total, failed);
  ew_fact(r.analysis_of_def[5].op() == ew_op_t::linear_transformation_op &&
              r.analysis_of_def[5].target() == 3,
          "d5 the crutch stays LIN on the anchor", total, failed);
  ew_fact(r.analysis_of_def[6].op() == ew_op_t::general_pure_function_op &&
              r.analysis_of_def[6].target() == 0,
          "d6 the wide tick 's POLY rises SAGE", total, failed);
  ew_fact(r.analysis_of_def[7].op() == ew_op_t::general_pure_function_op &&
              r.analysis_of_def[7].target() == 6,
          "d7 the wheel 's SAGE keeps its own arg ( the parameter rule )",
          total, failed);
  ew_fact(r.analysis_of_def[8].is_uninitialized(),
          "d8 the stamped CONST cannot ride the train -- the barrel dominates "
          "it into the uninitialized",
          total, failed);
  ew_fact(r.total_nonconst_count == 9,
          "all nine words price nonconst ( the barrel counts )", total, failed);

  // THE CRITERION + THE COUNT + THE VALVES
  ew_fact(ew_draft_t::make_oracle(ew_forest(), ew_seeds()).analysis_of_def ==
              r.analysis_of_def,
          "THE CRITERION : the sweep + the oracle flash ONE image of the tick",
          total, failed);
  {
    ew_draft_t staged = ew_draft_t::make_copy_targets(ew_forest(), ew_seeds());
    const std::vector<ew_def_t> pre = staged.analysis_of_def;
    const uintlen_t sweep_count = staged.update_operations();
    ew_draft_t oracle_copy =
        ew_draft_t::make_copy_targets(ew_forest(), ew_seeds());
    const uintlen_t oracle_count = oracle_copy.update_operation_oracle();
    uintlen_t diff{};
    for (uintlen_t d{}; d < 9; ++d)
      diff += uintlen_t(staged.analysis_of_def[d].op() != pre[d].op());
    ew_fact(sweep_count == oracle_count && sweep_count == diff &&
                sweep_count == 2,
            "the beat count : 2 words re-dyed ( the anchor + the wide tick ) , "
            "all three faces agree",
            total, failed);
    ew_fact(!staged.update_operations() && !staged.update_operation_oracle(),
            "the valves : the second sweep + the second oracle price zero",
            total, failed);
  }

  // THE TWO TABLES : the pair table + the almanac fold , both priced by the
  // independent brute beat
  {
    bool table_ok = true;
    for (uintlen_t a{}; a < 8; ++a)
      for (uintlen_t b{}; b < 8; ++b)
        table_ok = table_ok && ew_def_t::join_op(ew_op_t(a), ew_op_t(b)) ==
                                   ew_brute_join(ew_op_t(a), ew_op_t(b));
    ew_fact(table_ok,
            "the 64-cell beat table : every caught pair prices like the brute "
            "ladder",
            total, failed);
  }
  {
    bool fold_ok = true;
    for (uintlen_t lattice{}; lattice < 256; ++lattice)
      fold_ok = fold_ok && ew_def_t::join_lattice(uint8_t(lattice)) ==
                               ew_brute_fold(uint8_t(lattice));
    ew_fact(fold_ok,
            "the 256-cell almanac : every presence byte prices like the brute "
            "fold",
            total, failed);
  }
  {
    bool laws = true;
    for (uintlen_t a{}; a < 8; ++a)
      for (uintlen_t b{}; b < 8; ++b) {
        laws = laws && ew_def_t::join_op(ew_op_t(a), ew_op_t(b)) ==
                           ew_def_t::join_op(ew_op_t(b), ew_op_t(a));
        for (uintlen_t c{}; c < 8; ++c)
          laws = laws &&
                 ew_def_t::join_op(ew_def_t::join_op(ew_op_t(a), ew_op_t(b)),
                                   ew_op_t(c)) ==
                     ew_def_t::join_op(
                         ew_op_t(a), ew_def_t::join_op(ew_op_t(b), ew_op_t(c)));
      }
    ew_fact(laws, "the beat laws : commutative + associative", total, failed);
  }
  {
    bool idem = true;
    for (uintlen_t a{}; a < 8; ++a)
      idem = idem && ew_def_t::join_op(ew_op_t(a), ew_op_t(a)) == ew_op_t(a);
    ew_fact(idem, "the beat idempotence : every tooth joins itself", total,
            failed);
  }
  {
    bool identity = true;
    for (uintlen_t a{}; a < 8; ++a)
      identity =
          identity &&
          ew_def_t::join_op(ew_op_t(a), ew_op_t::value_alias_op) == ew_op_t(a);
    ew_fact(identity,
            "the transparent link : join(x, CPY) prices x for all eight "
            "teeth",
            total, failed);
  }
  {
    bool ash_identity = true;
    for (uintlen_t a{}; a < 8; ++a)
      if (a != uintlen_t(ew_op_t::value_alias_op))
        ash_identity =
            ash_identity &&
            ew_def_t::join_op(ew_op_t(a), ew_op_t::impure_or_constlike_op) ==
                ew_op_t(a);
    ew_fact(ash_identity &&
                ew_def_t::join_op(ew_op_t::value_alias_op,
                                  ew_op_t::impure_or_constlike_op) ==
                    ew_op_t::impure_or_constlike_op,
            "the ash bottom : join(x, ASH) prices x for seven teeth -- the CPY "
            "link is absorbed ( join(CPY,ASH)=ASH )",
            total, failed);
  }
  ew_fact(ew_def_t::join_op(ew_op_t::args_only_added_op,
                            ew_op_t::args_mult_by_consts_op) ==
              ew_op_t::linear_transformation_op,
          "the ruled braid : SUM x MUL answers LIN", total, failed);
  ew_fact(ew_def_t::join_op(ew_op_t::select_merge_op,
                            ew_op_t::mul_by_nonconst_op) ==
              ew_op_t::general_pure_function_op,
          "the ruled betrayal : SEL x POLY answers SAGE", total, failed);

  // THE CLASS LADDER : every tooth 's family membership ( the eight rows )
  {
    const uint8_t expect[8][8] = {{1, 1, 1, 1, 0, 1, 1, 1},  // ash
                                  {0, 1, 0, 1, 0, 0, 1, 1},  // sum
                                  {0, 0, 1, 1, 0, 0, 1, 1},  // mul
                                  {0, 0, 0, 1, 0, 0, 1, 1},  // lin
                                  {1, 1, 1, 1, 1, 1, 1, 1},  // cpy
                                  {0, 0, 0, 0, 0, 1, 0, 1},  // sel
                                  {0, 0, 0, 0, 0, 0, 1, 1},  // poly
                                  {0, 0, 0, 0, 0, 0, 0, 1}}; // sage
    bool ladder = true;
    for (uintlen_t d{}; d < 8; ++d)
      for (uintlen_t c{}; c < 8; ++c) {
        const ew_def_t tooth = ew_def_t::make_def(3, ew_op_t(d));
        ladder = ladder && tooth.is_in_class(ew_op_t(c)) == (expect[d][c] != 0);
      }
    ew_fact(ladder,
            "the 64-cell family ladder : every tooth 's class membership "
            "matches the brute matrix",
            total, failed);
  }
  {
    bool incls = true;
    for (uintlen_t d{}; d < 8; ++d)
      for (uintlen_t c{}; c < 8; ++c) {
        const ew_def_t tooth = ew_def_t::make_def(3, ew_op_t(d));
        const bool want =
            tooth.is_unpredictable()
                ? (ew_op_t::impure_or_constlike_op == ew_op_t(c))
                : ew_def_t::join_op(ew_op_t(c), ew_op_t(d)) == ew_op_t(c);
        incls = incls && tooth.is_in_class(ew_op_t(c)) == want;
      }
    ew_fact(incls,
            "the in-class law : a tooth sits in a class iff the class join "
            "absorbs it",
            total, failed);
  }
  {
    bool round = true;
    for (uintlen_t t{}; t < 8; ++t)
      for (uintlen_t o{}; o < 8; ++o) {
        const ew_def_t d = ew_def_t::make_def(t, ew_op_t(o));
        round = round && d.target() == t && d.op() == ew_op_t(o) &&
                d.get().first == t;
      }
    ew_fact(round,
            "the packing roundtrip : every word 's target + op read "
            "back through",
            total, failed);
  }
  {
    bool lat = true;
    for (uintlen_t o{}; o < 8; ++o) {
      const ew_def_t d = ew_def_t::make_def(3, ew_op_t(o));
      lat = lat && d.get_lattice() == uint8_t(uint8_t(1) << o) &&
            ew_def_t::join_lattice(d.get_lattice()) == d.op();
    }
    ew_fact(lat,
            "the lattice roundtrip : all eight teeth 's own bytes read back "
            "their own op -- the CPY byte prices CPY ( the fold 's alias "
            "start , the author 's e16175c seed )",
            total, failed);
  }

  // the self-fuzz : the LCG beat worlds -- the criterion + the counts + the
  // valves + the brute beat + the brute fold + the ladder cells on every draw
  {
    uintlen_t checks = 0;
    uintlen_t fails = 0;
    uint64_t state = 20270207ull;
    const auto next = [&state]() noexcept {
      state = state * 6364136223846793005ull + 1442695040888963407ull;
      return state >> 33;
    };
    for (uintlen_t round{}; round < 400; ++round) {
      const uintlen_t n = 3 + uintlen_t(next() % 8);
      std::vector<std::vector<uintlen_t>> rows(n);
      std::vector<ew_def_t> seeds(n);
      for (uintlen_t d = 0; d < n; ++d) {
        const uintlen_t argc = d ? uintlen_t(next() % 4) : uintlen_t{};
        for (uintlen_t a{}; a < argc; ++a)
          rows[size_t(d)].push_back(uintlen_t(next() % d));
        if (!argc) {
          switch (next() % 3) {
          case 0:
            seeds[size_t(d)] = ew_def_t::make_impure();
            break;
          case 1:
            seeds[size_t(d)] = ew_def_t::make_const(1 + next() % 8);
            break;
          default:
            seeds[size_t(d)] = ew_def_t::make_uninitialized();
            break;
          }
          continue;
        }
        if (argc == 1 && (next() % 4) == 0)
          seeds[size_t(d)] =
              ew_def_t::make_value_alias(uintlen_t(rows[size_t(d)].front()));
        else
          seeds[size_t(d)] =
              ew_def_t::make_def(uintlen_t(next() % 8), ew_op_t(next() % 8));
      }
      const auto args = make_basic_forest<version_t{}>(rows);
      const ew_draft_t sweep = ew_draft_t::make(args, seeds);
      const ew_draft_t oracle = ew_draft_t::make_oracle(args, seeds);
      ++checks;
      if (sweep.analysis_of_def != oracle.analysis_of_def)
        ++fails;
      ew_draft_t staged = ew_draft_t::make_copy_targets(args, seeds);
      const std::vector<ew_def_t> pre = staged.analysis_of_def;
      const uintlen_t sc = staged.update_operations();
      ew_draft_t oracle_copy = ew_draft_t::make_copy_targets(args, seeds);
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
      const uint8_t wick = uint8_t(next() % 256);
      ew_def_t w = ew_def_t::make_impure();
      w.set_lattice(wick);
      ++checks;
      if (w.op() != ew_brute_fold(wick))
        ++fails;
      const uintlen_t a = uintlen_t(next() % 8);
      const uintlen_t b = uintlen_t(next() % 8);
      ++checks;
      if (ew_def_t::join_op(ew_op_t(a), ew_op_t(b)) !=
          ew_def_t::join_op(ew_op_t(b), ew_op_t(a)))
        ++fails;
      ++checks;
      if (ew_def_t::join_op(ew_op_t(a), ew_op_t(b)) !=
          ew_brute_join(ew_op_t(a), ew_op_t(b)))
        ++fails;
      const ew_def_t tooth = ew_def_t::make_def(3, ew_op_t(a));
      const bool want =
          tooth.is_unpredictable()
              ? (ew_op_t::impure_or_constlike_op == ew_op_t(b))
              : ew_def_t::join_op(ew_op_t(b), ew_op_t(a)) == ew_op_t(b);
      ++checks;
      if (tooth.is_in_class(ew_op_t(b)) != want)
        ++fails;
    }
    std::printf("escapewheel self-fuzz: %u checks, %u fails\n",
                unsigned(checks), unsigned(fails));
    if (fails)
      ++failed;
  }

  std::printf("escapewheel: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}

// the frames : the escapement at work ( 24 lines x 80 cols , 12 beats ) .
inline void ew_line(std::string &out, const std::string &text) {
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

inline constexpr uintlen_t ew_frames = 12;

inline void tui_escapewheel_frame(uintlen_t frame, std::string &out) {
  out.clear();
  frame = frame % ew_frames;
  const ew_draft_t r = ew_wind();
  ew_line(out,
          "+----------------------------------------------------------------"
          "----------+");
  ew_line(out, "THE ESCAPEMENT -- the eight-tooth wheel + the anchor 's two "
               "pallets");
  const char *story[12] = {
      "the weight drops: the train winds, the beat begins",
      "tooth 0 ASH catches: the impure pallet, the bottom of the ladder",
      "tooth 1 SUM catches: the tick counter, the additive family",
      "tooth 2 MUL catches: the going-train ratio, the multiplicative family",
      "tooth 3 LIN catches: the affine crest of the sum-mul braid",
      "tooth 4 CPY catches: the transparent link, every family's member",
      "tooth 5 SEL catches: the anchor's own choice, the phi family",
      "tooth 6 POLY catches: the wide tick's braid, the polynomial family",
      "tooth 7 SAGE catches: the crown, the pure function family",
      "THE BEAT: join(SUM,MUL)=LIN -- the pair table + the fold agree",
      "the stamped CONST hand cannot ride: the barrel dominates it, UNINIT",
      "the beat ledger: criterion PASS, 2 re-dyed, valves 0"};
  ew_line(out, story[frame]);
  ew_line(out, "");

  // the wheel : the eight teeth ride eight clock positions , the frame
  // turns the wheel one tooth per beat . rows 4..22 carry the art .
  const uintlen_t grid_rows = 19;
  const uintlen_t center_r = 9;
  const uintlen_t center_c = 18;
  const int dr[8] = {-4, -3, 0, 3, 4, 3, 0, -3};
  const int dc[8] = {0, 6, 7, 6, 0, -6, -7, -6};
  std::vector<std::string> grid(grid_rows, std::string(80, ' '));
  for (uintlen_t t{}; t < 8; ++t) {
    const uintlen_t slot = (t + frame) % 8;
    const uintlen_t rr = uintlen_t(int(center_r) + dr[slot]);
    const uintlen_t cc = uintlen_t(int(center_c) + dc[slot]);
    const std::string glyph =
        std::string("[") + char('0' + t) + ew_tooth(ew_op_t(t)) + "]";
    for (uintlen_t k{}; k < glyph.size(); ++k)
      if (cc + k < 80)
        grid[rr][cc + k] = glyph[k];
  }
  grid[center_r][center_c] = 'o';
  grid[center_r][center_c + 2] = char('a' + int(frame % 26));
  // the anchor above the wheel : the two pallets alternate TICK / TOCK
  {
    const std::string anchor = (frame % 2) ? std::string("  \\_/   TOCK")
                                           : std::string("  /_\\   TICK");
    for (uintlen_t k{}; k < anchor.size(); ++k)
      grid[uintlen_t(center_r - 5)][uintlen_t(int(center_c) - 5 + int(k))] =
          anchor[k];
  }
  // the right panel : the engaging tooth 's family + the beat 's ledger
  const uintlen_t panel_c = 44;
  const auto put = [&](uintlen_t row, const std::string &text) {
    for (uintlen_t k{}; k < text.size() && panel_c + k < 80; ++k)
      grid[row][panel_c + k] = text[k];
  };
  if (frame <= 8) {
    const uintlen_t tooth = frame;
    const ew_def_t word = ew_def_t::make_def(3, ew_op_t(tooth));
    put(0, std::string("tooth ") + char('0' + tooth) + " : " +
               ew_tooth(ew_op_t(tooth)));
    put(2, "family:");
    put(3, std::string(" add: ") + (word.is_additive() ? "yes" : "no"));
    put(4, std::string(" mul: ") + (word.is_multiplicative() ? "yes" : "no"));
    put(5, std::string(" phi: ") + (word.is_phi() ? "yes" : "no"));
    put(6, std::string(" aff: ") + (word.is_affine() ? "yes" : "no"));
    put(7, std::string(" poly: ") + (word.is_polynomial() ? "yes" : "no"));
    put(8, std::string(" pure: ") + (word.is_pure_function() ? "yes" : "no"));
    put(10, std::string(" d1: ") + ew_tooth(r.analysis_of_def[1].op()) +
                " d2: " + ew_tooth(r.analysis_of_def[2].op()));
    put(12, "the pair table: 64 cells");
    put(13, "the almanac fold: 256");
    put(15, "beat word: the join of");
    put(16, "the caught pair");
  } else if (frame == 9) {
    put(0, "join(SUM, MUL) = LIN");
    put(2, "join(SEL, POLY) = SAGE");
    put(4, "join(ASH, CPY) = ASH");
    put(6, "join(CPY, x) = x");
    put(8, "every pair cell == the");
    put(9, "brute ladder + every");
    put(10, "presence byte == the");
    put(11, "brute fold -- 320 ok");
    put(13, "the 64-cell family");
    put(14, "ladder: 64 cells ok");
  } else if (frame == 10) {
    put(0, "the stamped hand d8:");
    put(2, "seed: CONST(7) -- a");
    put(3, "value the train cannot");
    put(4, "dominate as itself");
    put(6, "the sweep prices it:");
    put(7, r.analysis_of_def[8].is_uninitialized() ? "UNINITIALIZED" : "???");
    put(9, "the barrel dominates the");
    put(10, "word: the const quirk");
  } else {
    put(0, "criterion: sweep==oracle");
    put(2, "counts: sweep=oracle=diff=2");
    put(4, "valves: 0 / 0 over the");
    put(5, "      fixpoint");
    put(7, "words: 9 nonconst, 9 defs");
    put(9, "tables: 64 + 256 + laws");
    put(11, "the clock keeps time");
  }
  for (uintlen_t i{}; i < grid_rows; ++i)
    ew_line(out, grid[i]);
  ew_line(out, " [the escapement] beat " + std::to_string(frame + 1) +
                   "/12"
                   " | agent_a | THE CLOCKWORK ORRERY | project 1/4");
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
run_test_graph_users_tui_wonder_comp_agent_a_usage_escapewheel(int argc,
                                                               char **argv) {
  (void)argc;
  (void)argv;
  return run_escapewheel();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GUARD_test_graph_users_tui_wonder_comp_agent_a_usage_escapewheel_FILE_
