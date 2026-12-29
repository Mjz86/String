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
// usage_espalier.hpp -- THE ESPALIER LATTICE : the conservatory 's wall
// trainer . every branch gets one of the eight growth words pressed flat
// onto the wires ; the wall 's own folding is the lattice join -- the graft
// wire ( CPY ) is the join identity , the compost ( impure ) eats the alias ,
// the canopy ( SAGE ) absorbs every word beneath it .
#include "../../../../ssa_linear_analysis.hpp"

#ifndef MJZ_GUARD_test_graph_users_tui_wonder_comp_agent_e_usage_espalier_FILE_
#define MJZ_GUARD_test_graph_users_tui_wonder_comp_agent_e_usage_espalier_FILE_

namespace mjz::graph_ns::test_ns {

using es_draft_t = def_linear_analysis_result_t<version_t{}>;
using es_def_t = es_draft_t::def_t;
using es_op_t = es_def_t::op_flag_e;

inline constexpr uintlen_t es_wall = 12;

// the espalier wall : the soil feeds three cordons ( SEL wires ) , the
// cordons carry the trained branches , the CPY wire d7 hangs dead off c2 .
inline std::vector<std::vector<uintlen_t>> es_rows() {
  std::vector<std::vector<uintlen_t>> rows(es_wall);
  rows[1] = {0};
  rows[2] = {0};
  rows[3] = {0};
  rows[4] = {1};
  rows[5] = {1};
  rows[6] = {4, 5};
  rows[7] = {2};
  rows[8] = {2, 7};
  rows[9] = {3};
  rows[10] = {9, 3};
  rows[11] = {8, 10};
  return rows;
}

inline std::vector<es_def_t> es_seeds() {
  std::vector<es_def_t> seeds(
      es_wall,
      es_def_t::make_def(es_def_t::invalid_target, es_op_t::select_merge_op));
  seeds[0] = es_def_t::make_impure();
  seeds[4] =
      es_def_t::make_def(es_def_t::invalid_target, es_op_t::args_only_added_op);
  seeds[5] = es_def_t::make_def(es_def_t::invalid_target,
                                es_op_t::args_mult_by_consts_op);
  seeds[7] =
      es_def_t::make_def(es_def_t::invalid_target, es_op_t::value_alias_op);
  seeds[9] =
      es_def_t::make_def(es_def_t::invalid_target, es_op_t::mul_by_nonconst_op);
  seeds[10] = es_def_t::make_def(es_def_t::invalid_target,
                                 es_op_t::linear_transformation_op);
  return seeds;
}

inline auto es_forest() { return make_basic_forest<version_t{}>(es_rows()); }

inline es_draft_t es_trained() {
  return es_draft_t::make(es_forest(), es_seeds());
}

// the whole 8x8 join wall , as the library folds it ( the referee 's grid )
inline constexpr uintlen_t es_join_wall[8][8] = {
    {0, 1, 2, 3, 0, 5, 6, 7}, {1, 1, 3, 3, 1, 7, 6, 7},
    {2, 3, 2, 3, 2, 7, 6, 7}, {3, 3, 3, 3, 3, 7, 6, 7},
    {0, 1, 2, 3, 4, 5, 6, 7}, {5, 7, 7, 7, 5, 5, 7, 7},
    {6, 6, 6, 6, 6, 7, 6, 7}, {7, 7, 7, 7, 7, 7, 7, 7}};

inline int es_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  if (!ok)
    ++failed;
  std::printf("espalier: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  return ok ? 0 : 1;
}

inline int run_espalier() {
  int total = 0;
  int failed = 0;
  const es_draft_t r = es_trained();

  // the lattice faces of the wall : the whole 64-cell join grid
  bool wall_ok = true;
  for (uintlen_t a{}; a < 8; ++a)
    for (uintlen_t b{}; b < 8; ++b)
      wall_ok =
          wall_ok && uintlen_t(es_def_t::join_op(es_op_t(a), es_op_t(b))) ==
                         es_join_wall[a][b];
  es_fact(wall_ok, "the 64-cell join wall matches the referee 's grid", total,
          failed);

  // the graft wire is the join identity
  bool identity = true;
  for (uintlen_t x{}; x < 8; ++x)
    identity =
        identity &&
        es_def_t::join_op(es_op_t::value_alias_op, es_op_t(x)) == es_op_t(x) &&
        es_def_t::join_op(es_op_t(x), es_op_t::value_alias_op) == es_op_t(x);
  es_fact(identity, "the graft wire ( CPY ) is the join identity , both hands",
          total, failed);

  // the canopy absorbs every word
  bool canopy = true;
  for (uintlen_t x{}; x < 8; ++x)
    canopy = canopy &&
             es_def_t::join_op(es_op_t::general_pure_function_op, es_op_t(x)) ==
                 es_op_t::general_pure_function_op;
  es_fact(canopy, "the canopy ( SAGE ) absorbs every word beneath it", total,
          failed);

  // the compost eats the alias ; itself it keeps
  es_fact(es_def_t::join_op(es_op_t::impure_or_constlike_op,
                            es_op_t::value_alias_op) ==
                  es_op_t::impure_or_constlike_op &&
              es_def_t::join_op(es_op_t::value_alias_op,
                                es_op_t::impure_or_constlike_op) ==
                  es_op_t::impure_or_constlike_op &&
              es_def_t::join_op(es_op_t::impure_or_constlike_op,
                                es_op_t::impure_or_constlike_op) ==
                  es_op_t::impure_or_constlike_op,
          "the compost eats the graft wire and keeps itself", total, failed);

  // the cordon weld : SUM x MUL folds to LIN
  es_fact(es_def_t::join_op(es_op_t::args_only_added_op,
                            es_op_t::args_mult_by_consts_op) ==
              es_op_t::linear_transformation_op,
          "the cordon weld : feeding x potting folds to LIN", total, failed);

  // the semilattice laws over every pair and triple
  {
    bool laws = true;
    for (uintlen_t a{}; a < 8; ++a) {
      laws = laws && es_def_t::join_op(es_op_t(a), es_op_t(a)) == es_op_t(a);
      for (uintlen_t b{}; b < 8; ++b) {
        laws = laws && es_def_t::join_op(es_op_t(a), es_op_t(b)) ==
                           es_def_t::join_op(es_op_t(b), es_op_t(a));
        for (uintlen_t c{}; c < 8; ++c)
          laws = laws &&
                 es_def_t::join_op(es_def_t::join_op(es_op_t(a), es_op_t(b)),
                                   es_op_t(c)) ==
                     es_def_t::join_op(
                         es_op_t(a), es_def_t::join_op(es_op_t(b), es_op_t(c)));
      }
    }
    es_fact(laws,
            "the lattice laws ( idem , comm , assoc ) hold over all "
            "512 triples",
            total, failed);
  }

  // the presence table : join_lattice folds the mask
  {
    bool masks = true;
    for (uintlen_t m{}; m < 256; ++m) {
      es_op_t acc = es_op_t::value_alias_op;
      for (uintlen_t bit{}; bit < 8; ++bit)
        if ((m >> bit) & 1)
          acc = es_def_t::join_op(acc, es_op_t(bit));
      masks = masks && es_def_t::join_lattice(uint8_t(m)) == acc;
    }
    es_fact(masks, "the presence table folds all 256 lattices to one word",
            total, failed);
    bool round = true;
    for (uintlen_t o{}; o < 8; ++o) {
      const es_def_t d =
          es_def_t::make_def(es_def_t::invalid_target, es_op_t(o));
      const uint8_t bit = uint8_t(uint8_t(1) << o);
      round = round && d.op() == es_op_t(o) &&
              es_def_t::join_lattice(bit) == es_op_t(o) &&
              (d.is_unpredictable()
                   ? d.get_lattice() == uint8_t()
                   : d.get_lattice() == bit &&
                         es_def_t::join_lattice(d.get_lattice()) == es_op_t(o));
    }
    es_fact(round,
            "every word carries its own presence bit + folds back "
            "there -- the true impure answers the EMPTY mask ( the "
            "unpredictable early-return , the author 's e16175c seat )",
            total, failed);
  }

  // the trained wall : three cordons keep their SEL word at depth 2
  {
    bool cordons = true;
    for (uintlen_t d = 1; d < 4; ++d)
      cordons = cordons &&
                r.analysis_of_def[size_t(d)].op() == es_op_t::select_merge_op &&
                r.dominance_depth()[size_t(d)] == 2;
    es_fact(cordons,
            "the three cordons keep their SEL word at depth 2 ( the "
            "wide weave )",
            total, failed);
  }

  // the wires retarget to their own cordon
  es_fact(r.analysis_of_def[4].op() == es_op_t::args_only_added_op &&
              r.analysis_of_def[4].target() == 1 &&
              r.analysis_of_def[5].op() == es_op_t::args_mult_by_consts_op &&
              r.analysis_of_def[5].target() == 1,
          "the SUM and MUL wires retarget to their cordon ( targets == c1 )",
          total, failed);

  // the splice over both wires climbs past LIN to SAGE
  es_fact(r.analysis_of_def[6].op() == es_op_t::general_pure_function_op,
          "the splice over SUM + MUL climbs past LIN to SAGE", total, failed);

  // the dead CPY wire : uninitialized , no stock , depth 3
  es_fact(r.analysis_of_def[7].is_uninitialized() &&
              r.analysis_of_def[7].target() == es_def_t::invalid_target &&
              r.dominance_depth()[size_t(7)] == 3,
          "the dead CPY wire answers UNINIT ( no stock ) at depth 3", total,
          failed);

  // the SEL above the barrier keeps its word ( the barrier flows around )
  es_fact(r.analysis_of_def[8].op() == es_op_t::select_merge_op &&
              r.analysis_of_def[8].target() == 2,
          "the SEL above the dead wire keeps its word + retargets the cordon",
          total, failed);

  // the two POL branches + the LIN seed climbing to POL
  es_fact(r.analysis_of_def[9].op() == es_op_t::mul_by_nonconst_op &&
              r.analysis_of_def[10].op() == es_op_t::mul_by_nonconst_op &&
              r.analysis_of_def[10].target() == 3,
          "the fan pair answers POL + the LIN seed climbs to POL", total,
          failed);

  // the top splice hangs from the soil itself
  es_fact(r.analysis_of_def[11].op() == es_op_t::general_pure_function_op &&
              r.dominance_depth()[size_t(11)] == 2 &&
              r.dominance_max_depth == 3 && r.total_nonconst_count == es_wall,
          "the top splice hangs from the soil ( depth 2 ) , the wall is 3 "
          "deep and wholly nonconst",
          total, failed);

  // the sweep 's count + the criterion + the valves
  {
    es_draft_t staged = es_draft_t::make_copy_targets(es_forest(), es_seeds());
    const uintlen_t sweep_count = staged.update_operations();
    es_draft_t oracle_copy =
        es_draft_t::make_copy_targets(es_forest(), es_seeds());
    const uintlen_t oracle_count = oracle_copy.update_operation_oracle();
    es_fact(sweep_count == oracle_count && sweep_count == 3,
            "the wall 's count : 3 re-dyed words ( the splice , the fan seed "
            ", the crown ) , both faces agree",
            total, failed);
    es_fact(es_draft_t::make_oracle(es_forest(), es_seeds()).analysis_of_def ==
                r.analysis_of_def,
            "the criterion : the sweep and the oracle train ONE wall", total,
            failed);
    es_draft_t again = r;
    es_fact(!again.update_operations() && !again.update_operation_oracle(),
            "the valves : a second sweep over the trained wall moves nothing",
            total, failed);
  }

  // the self-fuzz : LCG walls + the join law draws
  {
    uintlen_t checks = 0;
    uintlen_t fails = 0;
    uint64_t state = 9182736455ull;
    const auto next = [&state]() noexcept {
      state = state * 6364136223846793005ull + 1442695040888963407ull;
      return state >> 33;
    };
    for (uintlen_t round{}; round < 300; ++round) {
      const uintlen_t n = 4 + uintlen_t(next() % 13);
      std::vector<std::vector<uintlen_t>> rows(n);
      std::vector<es_def_t> seeds(n);
      for (uintlen_t d = 0; d < n; ++d) {
        const uintlen_t argc = d ? uintlen_t(next() % 3) + 1 : uintlen_t{};
        for (uintlen_t a{}; a < argc; ++a)
          rows[size_t(d)].push_back(uintlen_t(next() % d));
        seeds[size_t(d)] = d ? es_def_t::make_def(es_def_t::invalid_target,
                                                  es_op_t(next() % 8))
                             : es_def_t::make_impure();
      }
      const auto args = make_basic_forest<version_t{}>(rows);
      es_draft_t sweep = es_draft_t::make(args, seeds);
      const es_draft_t oracle = es_draft_t::make_oracle(args, seeds);
      ++checks;
      if (sweep.analysis_of_def != oracle.analysis_of_def) {
        ++fails;
        continue;
      }
      es_draft_t staged = es_draft_t::make_copy_targets(args, seeds);
      const std::vector<es_def_t> pre = staged.analysis_of_def;
      const uintlen_t sc = staged.update_operations();
      es_draft_t oracle_copy = es_draft_t::make_copy_targets(args, seeds);
      const uintlen_t oc = oracle_copy.update_operation_oracle();
      uintlen_t diff{};
      for (uintlen_t d = 0; d < n; ++d)
        diff += uintlen_t(staged.analysis_of_def[size_t(d)].op() !=
                          pre[size_t(d)].op());
      ++checks;
      if (sc != oc || sc != diff)
        ++fails;
      ++checks;
      if (sweep.update_operations())
        ++fails;
      // the join law draws
      const uintlen_t a = uintlen_t(next() % 8);
      const uintlen_t b = uintlen_t(next() % 8);
      const uintlen_t c = uintlen_t(next() % 8);
      const uintlen_t mask = uintlen_t(next() % 256);
      es_op_t folded = es_op_t::value_alias_op;
      for (uintlen_t bit{}; bit < 8; ++bit)
        if ((mask >> bit) & 1)
          folded = es_def_t::join_op(folded, es_op_t(bit));
      ++checks;
      if (es_def_t::join_op(es_op_t(a), es_op_t(b)) !=
              es_def_t::join_op(es_op_t(b), es_op_t(a)) ||
          es_def_t::join_op(es_def_t::join_op(es_op_t(a), es_op_t(b)),
                            es_op_t(c)) !=
              es_def_t::join_op(es_op_t(a),
                                es_def_t::join_op(es_op_t(b), es_op_t(c))) ||
          es_def_t::join_lattice(uint8_t(mask)) != folded)
        ++fails;
    }
    std::printf("self-fuzz: %u checks, %u fails\n", unsigned(checks),
                unsigned(fails));
    if (fails)
      ++failed;
  }

  std::printf("espalier: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}

// the frames : the wall being trained wire by wire
inline void es_pane(const std::string &left, const std::string &right,
                    std::string &out) {
  std::string l = left.substr(0, 48);
  std::string r = right.substr(0, 29);
  while (l.size() < 48)
    l += ' ';
  while (r.size() < 29)
    r += ' ';
  out += "|" + l + "|" + r + "|\n";
}

inline constexpr uintlen_t es_frames = 12;

inline void tui_espalier_frame(uintlen_t frame, std::string &out) {
  out.clear();
  frame = frame % es_frames;
  const es_draft_t r = es_trained();
  static constexpr const char *es_words[8] = {"ROT", "SUM", "MUL", "LIN",
                                              "CPY", "SEL", "POL", "SAGE"};
  es_pane("THE ESPALIER WALL -- the lattice trainer", "growth words:", out);
  es_pane("wires fold the branches flat", "join = the fold", out);
  es_pane("", "", out);
  const uintlen_t spot = frame % es_wall;
  for (uintlen_t d = 0; d < es_wall; ++d) {
    char left[64];
    char right[48];
    std::snprintf(left, sizeof(left), "%s%02u %s", d == spot ? ">" : " ",
                  unsigned(d),
                  d == 0    ? "the soil burns"
                  : d < 4   ? "cordon on the wall"
                  : d == 7  ? "the dead graft wire"
                  : d == 11 ? "the top splice"
                            : "a trained branch");
    std::snprintf(right, sizeof(right), "depth %u word %s",
                  unsigned(r.dominance_depth()[size_t(d)]),
                  es_words[r.analysis_of_def[size_t(d)].op()]);
    es_pane(left, right, out);
  }
  es_pane("", "", out);
  {
    const uintlen_t w = r.analysis_of_def[size_t(spot)].op();
    std::string row;
    for (uintlen_t x{}; x < 8; ++x)
      row += std::string(es_words[es_def_t::join_op(es_op_t(w), es_op_t(x))]) +
             " ";
    char joinrow[64];
    std::snprintf(joinrow, sizeof(joinrow), "join(%s,.) wall", es_words[w]);
    es_pane(joinrow, row.substr(0, 29), out);
    std::snprintf(joinrow, sizeof(joinrow),
                  "count: 3 re-dyed ( sweep == oracle )");
    es_pane(joinrow, "valve: 0 moves", out);
  }
  {
    uintlen_t lines{};
    for (char c : out)
      lines += uintlen_t(c == '\n');
    while (lines < 24) {
      es_pane("", "", out);
      ++lines;
    }
  }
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
run_test_graph_users_tui_wonder_comp_agent_e_usage_espalier(int argc,
                                                            char **argv) {
  (void)argc;
  (void)argv;
  return run_espalier();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GUARD_test_graph_users_tui_wonder_comp_agent_e_usage_espalier_FILE_
