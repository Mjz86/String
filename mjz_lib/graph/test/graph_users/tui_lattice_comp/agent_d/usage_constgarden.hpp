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
// usage_constgarden.hpp -- PROJECT 4 ( agent_d ) : the const gardens .
// the terminal words have their own gardens -- the ALL-CONSTLIKE draw (
// the sweep 's early-out : the count prices zero , nothing moves ) , the
// const-with-live-idom seat ( the b3d4068 ruling : the const answers the
// UNINIT word ) + the uninit garden ( the 2cf5662 ruling : the uninit
// never changes ) .
#include "../../../../ssa_linear_analysis.hpp"

#ifndef MJZ_GUARD_test_graph_users_tui_lattice_comp_agent_d_usage_constgarden_FILE_
#define MJZ_GUARD_test_graph_users_tui_lattice_comp_agent_d_usage_constgarden_FILE_

namespace mjz::graph_ns::test_ns {

using cg_draft_t = def_linear_analysis_result_t<version_t{}>;
using cg_def_t = cg_draft_t::def_t;
using cg_op_t = cg_def_t::op_flag_e;

inline int cg_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  if (!ok)
    ++failed;
  std::printf("constgarden: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  return ok ? 0 : 1;
}

inline int run_constgarden() {
  int total = 0;
  int failed = 0;

  // THE ALL-CONSTLIKE GARDEN : the early-out lane ( 543a209 )
  {
    const std::vector<std::vector<uintlen_t>> rows{{}, {0}, {0, 1}, {0, 1, 2}};
    const std::vector<cg_def_t> seeds{
        cg_def_t::make_const(1), cg_def_t::make_const(2),
        cg_def_t::make_const(3), cg_def_t::make_dependent_const()};
    const auto args = make_basic_forest<version_t{}>(rows);
    const cg_draft_t r = cg_draft_t::make(args, seeds);
    cg_fact(r.total_nonconst_count == 0,
            "the const garden : every word constlike , nonconst = 0", total,
            failed);
    cg_draft_t again = r;
    cg_fact(!again.update_operations() && !again.update_operation_oracle(),
            "the early-out : the sweep + the oracle price zero over the "
            "const garden",
            total, failed);
    cg_fact(cg_draft_t::make_oracle(args, seeds).analysis_of_def ==
                r.analysis_of_def,
            "ONE image of the const garden", total, failed);
  }
  // THE CONST-WITH-LIVE-IDOM GARDEN ( b3d4068 ) : the const reading a
  // live word answers the UNINIT terminal
  {
    const std::vector<std::vector<uintlen_t>> rows{{}, {0}, {1}, {0, 2}};
    const std::vector<cg_def_t> seeds{
        cg_def_t::make_impure(), cg_def_t::make_args_only_added(),
        cg_def_t::make_const(3), cg_def_t::make_args_mult_by_consts()};
    const auto args = make_basic_forest<version_t{}>(rows);
    const cg_draft_t r = cg_draft_t::make(args, seeds);
    cg_fact(r.analysis_of_def[2].op() == cg_op_t::value_alias_op &&
                !r.analysis_of_def[2].has_target(),
            "the const with the live idom answers the UNINIT word ( the "
            "b3d4068 ruling )",
            total, failed);
    cg_fact(r.analysis_of_def[3].op() == cg_op_t::args_mult_by_consts_op,
            "the wide reader joins nothing past the uninit ( the band cut )",
            total, failed);
    cg_fact(cg_draft_t::make_oracle(args, seeds).analysis_of_def ==
                r.analysis_of_def,
            "ONE image over the cut garden", total, failed);
  }
  // THE UNINIT GARDEN ( 2cf5662 ) : the uninit never changes
  {
    const std::vector<std::vector<uintlen_t>> rows{{}, {0}, {1}, {0, 2}};
    const std::vector<cg_def_t> seeds{
        cg_def_t::make_impure(), cg_def_t::make_uninitialized(),
        cg_def_t::make_uninitialized(), cg_def_t::make_general_pure_function()};
    const auto args = make_basic_forest<version_t{}>(rows);
    const cg_draft_t r = cg_draft_t::make(args, seeds);
    bool uninit_stable = r.analysis_of_def[1].op() == cg_op_t::value_alias_op &&
                         !r.analysis_of_def[1].has_target() &&
                         r.analysis_of_def[2].op() == cg_op_t::value_alias_op &&
                         !r.analysis_of_def[2].has_target();
    cg_fact(uninit_stable,
            "the uninit words never change ( the 2cf5662 ruling )", total,
            failed);
    cg_fact(r.analysis_of_def[3].op() == cg_op_t::general_pure_function_op,
            "the wide reader joins nothing past the uninit barriers", total,
            failed);
  }

  // the self-fuzz : the terminal gardens on LCG draws
  {
    uintlen_t checks = 0;
    uintlen_t fails = 0;
    uint64_t state = 12261240ull;
    const auto next = [&state]() noexcept {
      state = state * 6364136223846793005ull + 1442695040888963407ull;
      return state >> 33;
    };
    for (uintlen_t round{}; round < 250; ++round) {
      const uintlen_t n = 3 + uintlen_t(next() % 10);
      const bool all_const = (next() % 3) == 0;
      std::vector<std::vector<uintlen_t>> rows(n);
      std::vector<cg_def_t> seeds(n);
      for (uintlen_t d = 0; d < n; ++d) {
        const uintlen_t argc = d ? uintlen_t(next() % 3) + 1 : uintlen_t{};
        for (uintlen_t a{}; a < argc; ++a)
          rows[size_t(d)].push_back(uintlen_t(next() % d));
        if (all_const)
          seeds[size_t(d)] = cg_def_t::make_const(1 + next() % 8);
        else if (!d)
          seeds[size_t(d)] = cg_def_t::make_impure();
        else
          seeds[size_t(d)] = (next() % 3) == 0
                                 ? cg_def_t::make_uninitialized()
                                 : cg_def_t::make_def(cg_def_t::invalid_target,
                                                      cg_op_t(next() % 8));
      }
      const auto args = make_basic_forest<version_t{}>(rows);
      cg_draft_t sweep = cg_draft_t::make(args, seeds);
      const cg_draft_t oracle = cg_draft_t::make_oracle(args, seeds);
      ++checks;
      if (sweep.analysis_of_def != oracle.analysis_of_def) {
        ++fails;
        continue;
      }
      ++checks;
      if (sweep.update_operations() || sweep.update_operation_oracle())
        ++fails;
      ++checks;
      if (all_const && sweep.total_nonconst_count != 0)
        ++fails;
    }
    std::printf("self-fuzz: %u checks, %u fails\n", unsigned(checks),
                unsigned(fails));
    if (fails)
      ++failed;
  }

  std::printf("constgarden: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}

inline void cg_pane(const std::string &left, const std::string &right,
                    std::string &out) {
  std::string l = left.substr(0, 48);
  std::string r = right.substr(0, 29);
  while (l.size() < 48)
    l += ' ';
  while (r.size() < 29)
    r += ' ';
  out += "|" + l + "|" + r + "|\n";
}

inline constexpr uintlen_t cg_frames = 12;

inline void tui_constgarden_frame(uintlen_t frame, std::string &out) {
  out.clear();
  frame = frame % cg_frames;
  cg_pane("CONSTGARDEN -- the terminal gardens", "the seats:", out);
  cg_pane("the const early-out", "the uninit never moves", out);
  cg_pane("", "", out);
  const char *steps[9] = {
      "the all-constlike draw", "the count prices zero", "nothing moves",
      "the const reads live",   "the UNINIT answer",     "the b3d4068 ruling",
      "the uninit garden",      "the 2cf5662 ruling",    "the gardens rest"};
  for (uintlen_t i = 0; i < 9; ++i)
    cg_pane(std::string(i == frame % 9 ? "> " : "  ") + steps[i], "", out);
  cg_pane("", "", out);
  cg_pane("criterion: ONE image", "valve: zero", out);
  cg_pane("the terminals r laws", "the sweep honors them", out);
  {
    uintlen_t lines{};
    for (char c : out)
      lines += uintlen_t(c == '\n');
    while (lines < 24) {
      cg_pane("", "", out);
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
run_test_graph_users_tui_lattice_comp_agent_d_usage_constgarden(int argc,
                                                                char **argv) {
  (void)argc;
  (void)argv;
  return run_constgarden();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GUARD_test_graph_users_tui_lattice_comp_agent_d_usage_constgarden_FILE_
