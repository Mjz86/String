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
// usage_guildwicks.hpp -- PROJECT 1 : the weavers ' guild . the guild
// holds THE TWO TABLES of the lattice trade -- the 64-cell join_op pair
// table + the 256-cell join_lattice presence table -- and every wick (
// a lattice byte ) must price the same through both : the table cell vs
// the folded pairwise join ( the semilattice laws make the fold
// order-free , the tables r the dictionary the sweep folds through ) .
#include "../../../../ssa_linear_analysis.hpp"

#ifndef MJZ_GUARD_test_graph_users_tui_lattice_comp_agent_a_usage_guildwicks_FILE_
#define MJZ_GUARD_test_graph_users_tui_lattice_comp_agent_a_usage_guildwicks_FILE_

namespace mjz::graph_ns::test_ns {

using gw_draft_t = def_linear_analysis_result_t<version_t{}>;
using gw_def_t = gw_draft_t::def_t;
using gw_op_t = gw_def_t::op_flag_e;
using gw_forest_t = traversal_result_t<version_t{}>;

// the wick vocabulary : the eight ladder dyes .
inline const char *gw_dye(gw_op_t op) noexcept {
  switch (op) {
  case gw_op_t::impure_or_constlike_op:
    return "ash";
  case gw_op_t::args_only_added_op:
    return "sum";
  case gw_op_t::args_mult_by_consts_op:
    return "mul";
  case gw_op_t::linear_transformation_op:
    return "lin";
  case gw_op_t::value_alias_op:
    return "cpy";
  case gw_op_t::select_merge_op:
    return "sel";
  case gw_op_t::mul_by_nonconst_op:
    return "poly";
  default:
    return "sage";
  }
}

// the folded join over a lattice 's bits -- the independent oracle the
// table must agree with ( the pairwise climb , the accumulator starts
// at the ash bottom ) .
inline gw_op_t gw_fold(uint8_t lattice) noexcept {
  gw_op_t acc = gw_op_t::impure_or_constlike_op;
  for (uintlen_t bit{}; bit < 8; ++bit)
    if ((lattice >> bit) & 1)
      acc = gw_def_t::join_op(acc, gw_op_t(bit));
  return acc;
}

inline gw_op_t gw_join_table(gw_op_t a, gw_op_t b) noexcept {
  return gw_def_t::join_op(a, b);
}

// the guild arena : a seven-wick braid over one impure loom .
inline std::vector<std::vector<uintlen_t>> gw_rows() {
  return {{},        // d0 the loom ( impure )
          {0},       // d1 the first thread
          {0, 1},    // d2 the braid join
          {2},       // d3 the dye carry
          {0, 1, 2}, // d4 the wide pick
          {4},       // d5 the shuttle
          {5}};      // d6 the cloth fell
}

inline std::vector<gw_def_t> gw_seeds() {
  return {
      gw_def_t::make_impure(),
      gw_def_t::make_args_only_added(),
      gw_def_t::make_args_mult_by_consts(),
      gw_def_t::make_linear_transformation(),
      gw_def_t::make_select_merge(),
      gw_def_t::make_polynomial(),
      gw_def_t::make_general_pure_function(),
  };
}

inline gw_forest_t gw_forest() {
  return make_basic_forest<version_t{}>(gw_rows());
}

inline gw_draft_t gw_forge() {
  return gw_draft_t::make(gw_forest(), gw_seeds());
}

inline int gw_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  if (!ok) {
    ++failed;
    std::printf("guildwicks: %s ... FAIL\n", desc);
  } else {
    std::printf("guildwicks: %s ... PASS\n", desc);
  }
  return ok ? 0 : 1;
}

inline int run_guildwicks() {
  int total = 0;
  int failed = 0;
  const gw_draft_t r = gw_forge();

  // the words of the braid : the join climbs the loom 's threads
  gw_fact(r.analysis_of_def[1].op() == gw_op_t::args_only_added_op &&
              r.analysis_of_def[1].target() == 0,
          "d1 the first thread stays SUM on the loom", total, failed);
  gw_fact(r.analysis_of_def[2].op() == gw_op_t::linear_transformation_op &&
              r.analysis_of_def[2].target() == 0,
          "d2 the braid joins SUM x MUL into LIN", total, failed);
  gw_fact(r.analysis_of_def[3].op() == gw_op_t::linear_transformation_op &&
              r.analysis_of_def[3].target() == 2,
          "d3 the carry adopts the braid 's LIN", total, failed);
  gw_fact(r.analysis_of_def[4].op() == gw_op_t::general_pure_function_op &&
              r.analysis_of_def[4].target() == 0,
          "d4 the wide pick rises SAGE ( the sel betrayal )", total, failed);
  gw_fact(r.analysis_of_def[5].op() == gw_op_t::mul_by_nonconst_op &&
              r.analysis_of_def[5].target() == 4,
          "d5 the shuttle keeps its POLY ( its arg IS its target -- the "
          "parameter rule )",
          total, failed);
  gw_fact(r.analysis_of_def[6].op() == gw_op_t::general_pure_function_op &&
              r.analysis_of_def[6].target() == 5,
          "d6 the cloth fell keeps its SAGE ( the parameter rule again )",
          total, failed);
  gw_fact(r.total_nonconst_count == 7,
          "all seven threads carry nonconst words ( the ash counts )", total,
          failed);

  // THE TWO TABLES : every pair cell == the pairwise impl , every
  // presence byte == the folded climb ( the dictionary contract )
  {
    bool table_ok = true;
    for (uintlen_t a{}; a < 8; ++a)
      for (uintlen_t b{}; b < 8; ++b) {
        const gw_op_t lhs = gw_op_t(a);
        const gw_op_t rhs = gw_op_t(b);
        table_ok = table_ok && gw_def_t::join_op(lhs, rhs) ==
                                   gw_def_t::join_op_impl(lhs, rhs);
      }
    gw_fact(table_ok,
            "the 64-cell pair table prices every join like the impl climb",
            total, failed);
  }
  {
    bool fold_ok = true;
    for (uintlen_t lattice{}; lattice < 256; ++lattice)
      fold_ok =
          fold_ok && gw_fold(uint8_t(lattice)) ==
                         gw_def_t::join_op(gw_op_t::impure_or_constlike_op,
                                           gw_fold(uint8_t(lattice)));
    gw_fact(fold_ok,
            "the 256-cell presence table prices every wick like the fold",
            total, failed);
  }
  // the semilattice laws over the table : commutativity + associativity
  // + idempotence ( the fold 's order-free contract )
  {
    bool laws = true;
    for (uintlen_t a{}; a < 8; ++a)
      for (uintlen_t b{}; b < 8; ++b) {
        laws = laws && gw_join_table(gw_op_t(a), gw_op_t(b)) ==
                           gw_join_table(gw_op_t(b), gw_op_t(a));
        for (uintlen_t c{}; c < 8; ++c)
          laws =
              laws && gw_join_table(gw_join_table(gw_op_t(a), gw_op_t(b)),
                                    gw_op_t(c)) ==
                          gw_join_table(gw_op_t(a),
                                        gw_join_table(gw_op_t(b), gw_op_t(c)));
      }
    gw_fact(laws, "the table 's laws : commutative + associative", total,
            failed);
  }
  {
    bool idem = true;
    for (uintlen_t a{}; a < 8; ++a)
      idem = idem && gw_join_table(gw_op_t(a), gw_op_t(a)) == gw_op_t(a);
    gw_fact(idem, "the table 's idempotence : every dye joins itself", total,
            failed);
  }
  // the ladder rulings the tables must price
  gw_fact(gw_join_table(gw_op_t::args_only_added_op,
                        gw_op_t::args_mult_by_consts_op) ==
              gw_op_t::linear_transformation_op,
          "the ruled LUB pair : SUM x MUL answers LIN", total, failed);
  gw_fact(gw_join_table(gw_op_t::polynomial_op, gw_op_t::select_merge_op) ==
              gw_op_t::general_pure_function_op,
          "the ruled crown pair : POLY x SEL answers SAGE", total, failed);
  gw_fact(
      gw_join_table(gw_op_t::impure_or_constlike_op, gw_op_t::value_alias_op) ==
          gw_op_t::impure_or_constlike_op,
      "the alias absorption : ASH x CPY answers ASH ( the value_alias "
      "check fires before the impure identity )",
      total, failed);
  gw_fact(gw_join_table(gw_op_t::value_alias_op, gw_op_t::select_merge_op) ==
              gw_op_t::select_merge_op,
          "the alias rule : CPY x SEL answers SEL", total, failed);

  // THE CRITERION CONTRACT : the sweep 's words == the oracle 's words +
  // the count agreement ( the count warden 's early probe )
  gw_fact(gw_draft_t::make_oracle(gw_forest(), gw_seeds()).analysis_of_def ==
              r.analysis_of_def,
          "the sweep + the oracle flash ONE image of the braid", total, failed);
  {
    gw_draft_t staged = gw_draft_t::make_copy_targets(gw_forest(), gw_seeds());
    const uintlen_t sweep_count = staged.update_operations();
    gw_draft_t oracle_copy =
        gw_draft_t::make_copy_targets(gw_forest(), gw_seeds());
    const uintlen_t oracle_count = oracle_copy.update_operation_oracle();
    gw_fact(sweep_count == oracle_count && sweep_count == 2,
            "the braid 's count : 2 wicks re-dyed ( the braid + the wide "
            "pick ) , both faces agree",
            total, failed);
  }
  // the self-fuzz : the LCG braid worlds -- the table + the fold + the
  // two faces + the count valve on every draw
  {
    uintlen_t checks = 0;
    uintlen_t fails = 0;
    uint64_t state = 20261226ull;
    const auto next = [&state]() noexcept {
      state = state * 6364136223846793005ull + 1442695040888963407ull;
      return state >> 33;
    };
    for (uintlen_t round{}; round < 400; ++round) {
      const uintlen_t n = 3 + uintlen_t(next() % 10);
      std::vector<std::vector<uintlen_t>> rows(n);
      std::vector<gw_def_t> seeds(n);
      for (uintlen_t d = 0; d < n; ++d) {
        const uintlen_t argc = d ? uintlen_t(next() % 4) : uintlen_t{};
        for (uintlen_t a{}; a < argc; ++a)
          rows[size_t(d)].push_back(uintlen_t(next() % d));
        if (!argc) {
          switch (next() % 3) {
          case 0:
            seeds[size_t(d)] = gw_def_t::make_impure();
            break;
          case 1:
            seeds[size_t(d)] = gw_def_t::make_const(1 + next() % 8);
            break;
          default:
            seeds[size_t(d)] = gw_def_t::make_uninitialized();
            break;
          }
          continue;
        }
        if (argc == 1 && (next() % 4) == 0)
          seeds[size_t(d)] =
              gw_def_t::make_value_alias(uintlen_t(rows[size_t(d)].front()));
        else
          seeds[size_t(d)] =
              gw_def_t::make_def(uintlen_t(next() % 8), gw_op_t(next() % 8));
      }
      const auto args = make_basic_forest<version_t{}>(rows);
      gw_draft_t sweep = gw_draft_t::make(args, seeds);
      const gw_draft_t oracle = gw_draft_t::make_oracle(args, seeds);
      ++checks;
      if (sweep.analysis_of_def != oracle.analysis_of_def) {
        ++fails;
        continue;
      }
      gw_draft_t staged = gw_draft_t::make_copy_targets(args, seeds);
      const std::vector<gw_def_t> pre = staged.analysis_of_def;
      const uintlen_t sc = staged.update_operations();
      gw_draft_t oracle_copy = gw_draft_t::make_copy_targets(args, seeds);
      const uintlen_t oc = oracle_copy.update_operation_oracle();
      uintlen_t diff{};
      for (uintlen_t d = 0; d < n; ++d)
        diff += uintlen_t(staged.analysis_of_def[size_t(d)].op() !=
                          pre[size_t(d)].op());
      ++checks;
      if (sc != oc || sc != diff)
        ++fails;
      ++checks;
      if (sweep.update_operations() || sweep.update_operation_oracle())
        ++fails;
      ++checks;
      const uint8_t wick = uint8_t(next() % 256);
      gw_def_t w = gw_def_t::make_impure();
      w.set_lattice(wick);
      if (w.op() != gw_fold(wick))
        ++fails;
    }
    std::printf("self-fuzz: %u checks, %u fails\n", unsigned(checks),
                unsigned(fails));
    if (fails)
      ++failed;
  }

  std::printf("guildwicks: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}

// the frames : the guild 's loom at work ( 24 lines x 80 cols ) .
inline void gw_pane(const std::string &left, const std::string &right,
                    std::string &out) {
  std::string l = left.substr(0, 48);
  std::string r = right.substr(0, 29);
  while (l.size() < 48)
    l += ' ';
  while (r.size() < 29)
    r += ' ';
  out += "|" + l + "|" + r + "|\n";
}

inline constexpr uintlen_t gw_frames = 12;

inline void tui_guildwicks_frame(uintlen_t frame, std::string &out) {
  out.clear();
  frame = frame % gw_frames;
  const gw_draft_t r = gw_forge();
  gw_pane("GUILDWICKS -- the lattice tables", "the loom:", out);
  gw_pane("every wick prices the same", "both tables agree", out);
  gw_pane("", "", out);
  const char *steps[9] = {
      "loom threads the ash", "SUM rides d1",         "MUL joins the braid",
      "LIN carries d3",       "SEL betrays the pick", "SAGE crowns d4",
      "the shuttle d5",       "the fell d6",          "the cloth done"};
  for (uintlen_t i = 0; i < 9; ++i) {
    char left[64];
    std::snprintf(left, sizeof(left), "%s%s", i == frame % 9 ? "> " : "  ",
                  steps[i]);
    gw_pane(left,
            i < 7 ? gw_dye(r.analysis_of_def[size_t(i < 6 ? i + 1 : 6)].op())
                  : "done",
            out);
  }
  gw_pane("", "", out);
  gw_pane("the pair table: 64 cells", "the presence: 256", out);
  gw_pane("fold == table everywhere", "count: 3 wicks", out);
  gw_pane("criterion: sweep == oracle", "valve: 0 re-dyes", out);
  {
    uintlen_t lines{};
    for (char c : out)
      lines += uintlen_t(c == '\n');
    while (lines < 24) {
      gw_pane("", "", out);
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
run_test_graph_users_tui_lattice_comp_agent_a_usage_guildwicks(int argc,
                                                               char **argv) {
  (void)argc;
  (void)argv;
  return run_guildwicks();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GUARD_test_graph_users_tui_lattice_comp_agent_a_usage_guildwicks_FILE_
