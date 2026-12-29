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
// usage_duskhaven.hpp -- PROJECT 3 ( agent_d ) : the dusk haven . the
// dominator forest rides the PUBLIC kernel ( make_dominator_forest_
// given_dominators over the derived idoms ) + the words ride the sweep
// -- the haven 's moors + the mooring words .
#include "../../../../dom_forest.hpp"
#include "../../../../ssa_linear_analysis.hpp"

#ifndef MJZ_GUARD_test_graph_users_tui_lattice_comp_agent_d_usage_duskhaven_FILE_
#define MJZ_GUARD_test_graph_users_tui_lattice_comp_agent_d_usage_duskhaven_FILE_

namespace mjz::graph_ns::test_ns {

using dh_draft_t = def_linear_analysis_result_t<version_t{}>;
using dh_def_t = dh_draft_t::def_t;
using dh_op_t = dh_def_t::op_flag_e;

// the haven : one lighthouse + two moors + the harbour meet .
inline std::vector<std::vector<uintlen_t>> dh_rows() {
  return {{},     // d0 the lighthouse ( impure )
          {0},    // d1 moor one
          {0},    // d2 moor two
          {0, 1}, // d3 the first meet
          {2, 3}, // d4 the harbour meet
          {4}};   // d5 the quay
}

inline std::vector<dh_def_t> dh_seeds() {
  return {
      dh_def_t::make_impure(),
      dh_def_t::make_args_only_added(),
      dh_def_t::make_args_mult_by_consts(),
      dh_def_t::make_select_merge(),
      dh_def_t::make_linear_transformation(),
      dh_def_t::make_polynomial(),
  };
}

inline auto dh_args() { return make_basic_forest<version_t{}>(dh_rows()); }

inline std::vector<uintlen_t> dh_idoms_of_(const dh_draft_t &r) noexcept {
  const auto inv = r.imidiate_dependancies_of_def.make_inv();
  return calculate_dominators_from_entries<version_t{}>(
      inv.node_index_range() | std::views::filter([&r](uintlen_t def) noexcept {
        return r.analysis_of_def[def].is_impure();
      }),
      inv);
}

inline int dh_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  if (!ok)
    ++failed;
  std::printf("duskhaven: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  return ok ? 0 : 1;
}

inline int run_duskhaven() {
  int total = 0;
  int failed = 0;
  const dh_draft_t r = dh_draft_t::make(dh_args(), dh_seeds());
  const std::vector<uintlen_t> idoms = dh_idoms_of_(r);

  // the forest twin over the derived idoms
  const auto forest =
      make_dominator_forest_given_dominators<version_t{}>(idoms);
  dh_fact(forest.node_count() == 6,
          "the haven 's forest carries all six moorings", total, failed);
  // the idoms : the moors kneel to the lighthouse , the meets meet there
  dh_fact(idoms[1] == 0 && idoms[2] == 0, "both moors kneel to the lighthouse",
          total, failed);
  dh_fact(idoms[3] == 0,
          "the first meet kneels to the lighthouse ( both "
          "moors meet there )",
          total, failed);
  dh_fact(idoms[4] == 0, "the harbour meet kneels to the lighthouse too", total,
          failed);
  // the words : the meets join their moors ' dyes
  dh_fact(r.analysis_of_def[3].op() == dh_op_t::general_pure_function_op,
          "the first meet folds SEL x SUM x MUL into SAGE ( the own seed "
          "joins )",
          total, failed);
  dh_fact(r.analysis_of_def[4].op() == dh_op_t::general_pure_function_op,
          "the harbour meet joins MUL x SAGE into SAGE", total, failed);
  dh_fact(r.analysis_of_def[5].op() == dh_op_t::mul_by_nonconst_op &&
              r.analysis_of_def[5].target() == 4,
          "the quay keeps its POLY ( its arg IS its target )", total, failed);
  // the criterion + the valve
  dh_fact(dh_draft_t::make_oracle(dh_args(), dh_seeds()).analysis_of_def ==
              r.analysis_of_def,
          "ONE image of the haven", total, failed);
  {
    dh_draft_t again = r;
    dh_fact(!again.update_operations() && !again.update_operation_oracle(),
            "the settled haven : both valves price zero", total, failed);
  }

  // the self-fuzz : LCG havens
  {
    uintlen_t checks = 0;
    uintlen_t fails = 0;
    uint64_t state = 12261239ull;
    const auto next = [&state]() noexcept {
      state = state * 6364136223846793005ull + 1442695040888963407ull;
      return state >> 33;
    };
    for (uintlen_t round{}; round < 250; ++round) {
      const uintlen_t n = 3 + uintlen_t(next() % 11);
      std::vector<std::vector<uintlen_t>> rows(n);
      std::vector<dh_def_t> seeds(n);
      for (uintlen_t d = 0; d < n; ++d) {
        const uintlen_t argc = d ? uintlen_t(next() % 4) : uintlen_t{};
        for (uintlen_t a{}; a < argc; ++a)
          rows[size_t(d)].push_back(uintlen_t(next() % d));
        seeds[size_t(d)] = d ? dh_def_t::make_def(dh_def_t::invalid_target,
                                                  dh_op_t(next() % 8))
                             : dh_def_t::make_impure();
      }
      const auto args = make_basic_forest<version_t{}>(rows);
      dh_draft_t sweep = dh_draft_t::make(args, seeds);
      const dh_draft_t oracle = dh_draft_t::make_oracle(args, seeds);
      ++checks;
      if (sweep.analysis_of_def != oracle.analysis_of_def) {
        ++fails;
        continue;
      }
      const std::vector<uintlen_t> derived = dh_idoms_of_(sweep);
      const auto forest =
          make_dominator_forest_given_dominators<version_t{}>(derived);
      ++checks;
      if (forest.node_count() != n)
        ++fails;
      ++checks;
      if (sweep.update_operations())
        ++fails;
    }
    std::printf("self-fuzz: %u checks, %u fails\n", unsigned(checks),
                unsigned(fails));
    if (fails)
      ++failed;
  }

  std::printf("duskhaven: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}

inline void dh_pane(const std::string &left, const std::string &right,
                    std::string &out) {
  std::string l = left.substr(0, 48);
  std::string r = right.substr(0, 29);
  while (l.size() < 48)
    l += ' ';
  while (r.size() < 29)
    r += ' ';
  out += "|" + l + "|" + r + "|\n";
}

inline constexpr uintlen_t dh_frames = 12;

inline void tui_duskhaven_frame(uintlen_t frame, std::string &out) {
  out.clear();
  frame = frame % dh_frames;
  dh_pane("DUSKHAVEN -- the forest + the words", "the haven:", out);
  dh_pane("the forest re-derives", "the sweep lands the words", out);
  dh_pane("", "", out);
  const char *steps[9] = {
      "the lighthouse burns", "moor one kneels",  "moor two kneels",
      "the first meet",       "the harbour meet", "the quay rests",
      "the forest stands",    "the moors close",  "the haven rests"};
  for (uintlen_t i = 0; i < 9; ++i)
    dh_pane(std::string(i == frame % 9 ? "> " : "  ") + steps[i], "", out);
  dh_pane("", "", out);
  dh_pane("the idoms re-derive", "the forest carries all", out);
  dh_pane("criterion: ONE image", "valve: zero", out);
  {
    uintlen_t lines{};
    for (char c : out)
      lines += uintlen_t(c == '\n');
    while (lines < 24) {
      dh_pane("", "", out);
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
run_test_graph_users_tui_lattice_comp_agent_d_usage_duskhaven(int argc,
                                                              char **argv) {
  (void)argc;
  (void)argv;
  return run_duskhaven();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GUARD_test_graph_users_tui_lattice_comp_agent_d_usage_duskhaven_FILE_
