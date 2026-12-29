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
// usage_chainvault.hpp -- PROJECT 2 ( agent_d ) : the chain vault . the
// staircase families F_n ( every cell reads the one before + the well )
// -- the count law + the words law at the magnitudes : the pure chain
// seats every word ( the parameter rule ) , the reading-braid climbs .
#include "../../../../ssa_linear_analysis.hpp"

#ifndef MJZ_GUARD_test_graph_users_tui_lattice_comp_agent_d_usage_chainvault_FILE_
#define MJZ_GUARD_test_graph_users_tui_lattice_comp_agent_d_usage_chainvault_FILE_

namespace mjz::graph_ns::test_ns {

using cv_draft_t = def_linear_analysis_result_t<version_t{}>;
using cv_def_t = cv_draft_t::def_t;
using cv_op_t = cv_def_t::op_flag_e;

inline std::vector<std::vector<uintlen_t>> cv_chain_rows(uintlen_t n) {
  std::vector<std::vector<uintlen_t>> rows(n);
  for (uintlen_t d = 1; d < n; ++d)
    rows[size_t(d)].push_back(d - 1);
  return rows;
}

inline std::vector<cv_def_t> cv_chain_seeds(uintlen_t n) {
  std::vector<cv_def_t> seeds(n);
  seeds[0] = cv_def_t::make_impure();
  for (uintlen_t d = 1; d < n; ++d)
    seeds[size_t(d)] =
        cv_def_t::make_def(cv_def_t::invalid_target, cv_op_t(d % 8));
  return seeds;
}

inline std::vector<std::vector<uintlen_t>> cv_braid_rows(uintlen_t n) {
  std::vector<std::vector<uintlen_t>> rows(n);
  for (uintlen_t d = 1; d < n; ++d) {
    rows[size_t(d)].push_back(0);
    if (d > 1)
      rows[size_t(d)].push_back(d - 1);
  }
  return rows;
}

inline int cv_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  if (!ok)
    ++failed;
  std::printf("chainvault: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  return ok ? 0 : 1;
}

inline int run_chainvault() {
  int total = 0;
  int failed = 0;

  // THE PURE CHAIN at the magnitudes : the count is ZERO ( the
  // parameter rule seats every word ) + the criterion holds
  for (const uintlen_t n : {uintlen_t(8), uintlen_t(64), uintlen_t(512)}) {
    const auto rows = cv_chain_rows(n);
    const auto seeds = cv_chain_seeds(n);
    const auto args = make_basic_forest<version_t{}>(rows);
    cv_draft_t sweep = cv_draft_t::make(args, seeds);
    const cv_draft_t oracle = cv_draft_t::make_oracle(args, seeds);
    cv_fact(sweep.analysis_of_def == oracle.analysis_of_def &&
                sweep.dominance_max_depth == n,
            "the pure chain F_n : ONE image + the full staircase depth "
            "( the tower 's own height )",
            total, failed);
    cv_draft_t again = sweep;
    cv_fact(!again.update_operations() && !again.update_operation_oracle(),
            "the valves price zero over the seated chain", total, failed);
  }
  // THE READING BRAID : every cell reads the well + the one before --
  // the count climbs ( the closure runs down the braid )
  {
    const uintlen_t n = 64;
    const auto rows = cv_braid_rows(n);
    std::vector<cv_def_t> seeds(n);
    seeds[0] = cv_def_t::make_impure();
    for (uintlen_t d = 1; d < n; ++d)
      seeds[size_t(d)] =
          cv_def_t::make_def(cv_def_t::invalid_target, cv_op_t(1));
    const auto args = make_basic_forest<version_t{}>(rows);
    cv_draft_t sweep = cv_draft_t::make(args, seeds);
    const cv_draft_t oracle = cv_draft_t::make_oracle(args, seeds);
    cv_fact(sweep.analysis_of_def == oracle.analysis_of_def,
            "the reading braid : ONE image", total, failed);
    cv_fact(sweep.analysis_of_def[1].op() == cv_op_t::args_only_added_op,
            "the first cell keeps its SUM ( the ash is the join bottom )",
            total, failed);
    bool seated = true;
    for (uintlen_t d = 2; d < n; ++d)
      seated = seated && sweep.analysis_of_def[size_t(d)].op() ==
                             cv_op_t::args_only_added_op;
    cv_fact(seated,
            "the all-SUM braid seats every word ( the join stays "
            "SUM all the way )",
            total, failed);
  }

  // the self-fuzz : the chains + the braids on LCG lengths
  {
    uintlen_t checks = 0;
    uintlen_t fails = 0;
    uint64_t state = 12261238ull;
    const auto next = [&state]() noexcept {
      state = state * 6364136223846793005ull + 1442695040888963407ull;
      return state >> 33;
    };
    for (uintlen_t round{}; round < 120; ++round) {
      const uintlen_t n = 4 + uintlen_t(next() % 60);
      const bool chain = (next() % 2) == 0;
      const auto rows = chain ? cv_chain_rows(n) : cv_braid_rows(n);
      std::vector<cv_def_t> seeds(n);
      seeds[0] = cv_def_t::make_impure();
      for (uintlen_t d = 1; d < n; ++d)
        seeds[size_t(d)] =
            cv_def_t::make_def(cv_def_t::invalid_target, cv_op_t(next() % 8));
      const auto args = make_basic_forest<version_t{}>(rows);
      cv_draft_t sweep = cv_draft_t::make(args, seeds);
      const cv_draft_t oracle = cv_draft_t::make_oracle(args, seeds);
      ++checks;
      if (sweep.analysis_of_def != oracle.analysis_of_def)
        ++fails;
      ++checks;
      if (sweep.update_operations() || sweep.update_operation_oracle())
        ++fails;
      ++checks;
      if (chain && sweep.dominance_max_depth != n)
        ++fails;
    }
    std::printf("self-fuzz: %u checks, %u fails\n", unsigned(checks),
                unsigned(fails));
    if (fails)
      ++failed;
  }

  std::printf("chainvault: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}

inline void cv_pane(const std::string &left, const std::string &right,
                    std::string &out) {
  std::string l = left.substr(0, 48);
  std::string r = right.substr(0, 29);
  while (l.size() < 48)
    l += ' ';
  while (r.size() < 29)
    r += ' ';
  out += "|" + l + "|" + r + "|\n";
}

inline constexpr uintlen_t cv_frames = 12;

inline void tui_chainvault_frame(uintlen_t frame, std::string &out) {
  out.clear();
  frame = frame % cv_frames;
  cv_pane("CHAINVAULT -- the staircases", "the vault:", out);
  cv_pane("the pure chain seats all", "the braid climbs", out);
  cv_pane("", "", out);
  const char *steps[9] = {
      "the well burns",   "the first chain", "the cells seat",
      "the depth stacks", "the braid opens", "the closure runs",
      "the words climb",  "the valves rest", "the vault closes"};
  for (uintlen_t i = 0; i < 9; ++i)
    cv_pane(std::string(i == frame % 9 ? "> " : "  ") + steps[i], "", out);
  cv_pane("", "", out);
  cv_pane("F_8 / F_64 / F_512", "ONE image everywhere", out);
  cv_pane("the parameter rule", "seats the pure chain", out);
  {
    uintlen_t lines{};
    for (char c : out)
      lines += uintlen_t(c == '\n');
    while (lines < 24) {
      cv_pane("", "", out);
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
run_test_graph_users_tui_lattice_comp_agent_d_usage_chainvault(int argc,
                                                               char **argv) {
  (void)argc;
  (void)argv;
  return run_chainvault();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GUARD_test_graph_users_tui_lattice_comp_agent_d_usage_chainvault_FILE_
