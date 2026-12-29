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
// usage_ledgerproud.hpp -- PROJECT 4 : the count wardens ' ledger . the
// retired total_update_count member left a DEBT : the count is a RETURN
// now -- the sweep 's return + the oracle 's return + the staged-words
// diff must all price the same entry ( the count is the changed-words
// set 's cardinality , the monotone joins move each word once ) .
#include "../../../../ssa_linear_analysis.hpp"

#ifndef MJZ_GUARD_test_graph_users_tui_lattice_comp_agent_b_usage_ledgerproud_FILE_
#define MJZ_GUARD_test_graph_users_tui_lattice_comp_agent_b_usage_ledgerproud_FILE_

namespace mjz::graph_ns::test_ns {

using lp_draft_t = def_linear_analysis_result_t<version_t{}>;
using lp_def_t = lp_draft_t::def_t;
using lp_op_t = lp_def_t::op_flag_e;
using lp_forest_t = traversal_result_t<version_t{}>;

// the counting house : a wide fan over two impure wells .
inline std::vector<std::vector<uintlen_t>> lp_rows() {
  return {{},     // d0 the north well ( impure )
          {0},    // d1 the first clerk
          {0, 1}, // d2 the tally join
          {1},    // d3 the runner
          {2, 3}, // d4 the cross-tally
          {4},    // d5 the auditor
          {0, 4}, // d6 the senior tally
          {6}};   // d7 the master 's line
}

inline std::vector<lp_def_t> lp_seeds() {
  return {
      lp_def_t::make_impure(),
      lp_def_t::make_args_only_added(),
      lp_def_t::make_args_mult_by_consts(),
      lp_def_t::make_linear_transformation(),
      lp_def_t::make_select_merge(),
      lp_def_t::make_polynomial(),
      lp_def_t::make_general_pure_function(),
      lp_def_t::make_args_only_added(),
  };
}

inline lp_forest_t lp_forest() {
  return make_basic_forest<version_t{}>(lp_rows());
}

inline int lp_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  if (!ok) {
    ++failed;
    std::printf("ledgerproud: %s ... FAIL\n", desc);
  } else {
    std::printf("ledgerproud: %s ... PASS\n", desc);
  }
  return ok ? 0 : 1;
}

inline int run_ledgerproud() {
  int total = 0;
  int failed = 0;
  const lp_draft_t r = lp_draft_t::make(lp_forest(), lp_seeds());

  // the words of the house : the closure climbs every tally
  lp_fact(r.analysis_of_def[2].op() == lp_op_t::linear_transformation_op,
          "d2 the tally joins SUM x MUL into LIN", total, failed);
  lp_fact(r.analysis_of_def[4].op() == lp_op_t::general_pure_function_op,
          "d4 the cross-tally meets the SEL : SAGE", total, failed);
  lp_fact(r.analysis_of_def[7].op() == lp_op_t::args_only_added_op &&
              r.analysis_of_def[7].target() == 6,
          "d7 the master 's line keeps its SUM ( its arg IS its target -- "
          "the parameter rule )",
          total, failed);

  // THE LEDGER 'S THREE COLUMNS : the sweep 's return , the oracle 's
  // return , the staged diff -- one price
  {
    lp_draft_t staged = lp_draft_t::make_copy_targets(lp_forest(), lp_seeds());
    const std::vector<lp_def_t> pre = staged.analysis_of_def;
    const uintlen_t sweep_count = staged.update_operations();
    lp_draft_t oracle_copy =
        lp_draft_t::make_copy_targets(lp_forest(), lp_seeds());
    const uintlen_t oracle_count = oracle_copy.update_operation_oracle();
    uintlen_t diff{};
    for (uintlen_t d = 0; d < 8; ++d)
      diff += uintlen_t(staged.analysis_of_def[size_t(d)] != pre[size_t(d)]);
    lp_fact(sweep_count == oracle_count && sweep_count == diff,
            "the ledger 's three columns price the same entry", total, failed);
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%u", unsigned(sweep_count));
    const std::string shown = buf;
    lp_fact(shown.size() <= 3, "the entry reads clean", total, failed);
  }

  // THE STAGED VS FINAL LEDGER : make_copy_targets holds the staged
  // words ( the copy pass alone ) , make adds the ops pass -- the diff
  // between the two pages IS the count
  {
    const lp_draft_t staged =
        lp_draft_t::make_copy_targets(lp_forest(), lp_seeds());
    const lp_draft_t final_ = lp_draft_t::make(lp_forest(), lp_seeds());
    uintlen_t diff{};
    for (uintlen_t d = 0; d < 8; ++d)
      diff += uintlen_t(final_.analysis_of_def[size_t(d)] !=
                        staged.analysis_of_def[size_t(d)]);
    lp_draft_t probe = lp_draft_t::make_copy_targets(lp_forest(), lp_seeds());
    const uintlen_t sc = probe.update_operations();
    lp_fact(diff == sc,
            "the staged page vs the final page : the diff == the "
            "sweep 's own return",
            total, failed);
  }

  // the criterion + the valve
  lp_fact(lp_draft_t::make_oracle(lp_forest(), lp_seeds()).analysis_of_def ==
              r.analysis_of_def,
          "the sweep + the oracle flash ONE image of the books", total, failed);
  {
    lp_draft_t again = r;
    lp_fact(!again.update_operations() && !again.update_operation_oracle(),
            "the valves : a second pass prices zero", total, failed);
  }

  // the self-fuzz : the LCG counting houses -- the three columns + the
  // criterion + the valve on every draw
  {
    uintlen_t checks = 0;
    uintlen_t fails = 0;
    uint64_t state = 12261228ull;
    const auto next = [&state]() noexcept {
      state = state * 6364136223846793005ull + 1442695040888963407ull;
      return state >> 33;
    };
    for (uintlen_t round{}; round < 400; ++round) {
      const uintlen_t n = 3 + uintlen_t(next() % 12);
      std::vector<std::vector<uintlen_t>> rows(n);
      std::vector<lp_def_t> seeds(n);
      for (uintlen_t d = 0; d < n; ++d) {
        const uintlen_t argc = d ? uintlen_t(next() % 4) : uintlen_t{};
        for (uintlen_t a{}; a < argc; ++a)
          rows[size_t(d)].push_back(uintlen_t(next() % d));
        seeds[size_t(d)] = d ? lp_def_t::make_def(lp_def_t::invalid_target,
                                                  lp_op_t(next() % 8))
                             : lp_def_t::make_impure();
      }
      const auto args = make_basic_forest<version_t{}>(rows);
      lp_draft_t sweep = lp_draft_t::make(args, seeds);
      const lp_draft_t oracle = lp_draft_t::make_oracle(args, seeds);
      ++checks;
      if (sweep.analysis_of_def != oracle.analysis_of_def) {
        ++fails;
        continue;
      }
      lp_draft_t staged = lp_draft_t::make_copy_targets(args, seeds);
      const std::vector<lp_def_t> pre = staged.analysis_of_def;
      const uintlen_t sc = staged.update_operations();
      lp_draft_t oracle_copy = lp_draft_t::make_copy_targets(args, seeds);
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
    }
    std::printf("self-fuzz: %u checks, %u fails\n", unsigned(checks),
                unsigned(fails));
    if (fails)
      ++failed;
  }

  std::printf("ledgerproud: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}

// the frames : the counting house 's three columns .
inline void lp_pane(const std::string &left, const std::string &right,
                    std::string &out) {
  std::string l = left.substr(0, 48);
  std::string r = right.substr(0, 29);
  while (l.size() < 48)
    l += ' ';
  while (r.size() < 29)
    r += ' ';
  out += "|" + l + "|" + r + "|\n";
}

inline constexpr uintlen_t lp_frames = 12;

inline void tui_ledgerproud_frame(uintlen_t frame, std::string &out) {
  out.clear();
  frame = frame % lp_frames;
  lp_pane("LEDGERPROUD -- the count wardens", "the books:", out);
  lp_pane("three columns , one price", "sweep == oracle == diff", out);
  lp_pane("", "", out);
  const char *cols[9] = {
      "the staged page opens", "the sweep prices it", "the oracle prices it",
      "the diff prices it",    "the columns agree",   "the entry is written",
      "the valve checks zero", "the books close",     "the house stands"};
  for (uintlen_t i = 0; i < 9; ++i)
    lp_pane(std::string(i == frame % 9 ? "> " : "  ") + cols[i], "", out);
  lp_pane("", "", out);
  lp_pane("count: the changed-words", "cardinality of the set", out);
  lp_pane("criterion: ONE image", "valve: zero on second", out);
  {
    uintlen_t lines{};
    for (char c : out)
      lines += uintlen_t(c == '\n');
    while (lines < 24) {
      lp_pane("", "", out);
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
run_test_graph_users_tui_lattice_comp_agent_b_usage_ledgerproud(int argc,
                                                                char **argv) {
  (void)argc;
  (void)argv;
  return run_ledgerproud();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GUARD_test_graph_users_tui_lattice_comp_agent_b_usage_ledgerproud_FILE_
