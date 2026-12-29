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
// usage_tideforge.hpp -- PROJECT 1 ( agent_d ) : the tide forge . the
// callers r ENCOURAGED to build around the linear thingy -- this forge
// rides the SCC canon kernel ( calculate_strongly_connected_components_
// canon_analysis ) ALONGSIDE the sweep : the tide 's circles ( the
// strongly-tied stalls ) + the words the sweep lands over them .
#include "../../../../scc_analysis.hpp"
#include "../../../../ssa_linear_analysis.hpp"

#ifndef MJZ_GUARD_test_graph_users_tui_lattice_comp_agent_d_usage_tideforge_FILE_
#define MJZ_GUARD_test_graph_users_tui_lattice_comp_agent_d_usage_tideforge_FILE_

namespace mjz::graph_ns::test_ns {

using tf_draft_t = def_linear_analysis_result_t<version_t{}>;
using tf_def_t = tf_draft_t::def_t;
using tf_op_t = tf_def_t::op_flag_e;

// the tide yard : a three-stall tide circle + the moorings .
inline std::vector<std::vector<uintlen_t>> tf_rows() {
  return {{},     // d0 the shore ( impure )
          {0, 3}, // d1 stall one ( reads the third -- the circle )
          {1},    // d2 stall two
          {2},    // d3 stall three
          {0},    // d4 the mooring
          {4}};   // d5 the beached reader
}

inline std::vector<tf_def_t> tf_seeds() {
  return {
      tf_def_t::make_impure(),
      tf_def_t::make_args_only_added(),
      tf_def_t::make_args_mult_by_consts(),
      tf_def_t::make_linear_transformation(),
      tf_def_t::make_select_merge(),
      tf_def_t::make_general_pure_function(),
  };
}

inline auto tf_args() { return make_basic_forest<version_t{}>(tf_rows()); }

inline auto tf_scc_of_(const tf_draft_t &r) noexcept {
  return calculate_strongly_connected_components_canon_analysis<version_t{}>(
      r.imidiate_dependancies_of_def);
}

inline int tf_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  if (!ok)
    ++failed;
  std::printf("tideforge: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  return ok ? 0 : 1;
}

inline int run_tideforge() {
  int total = 0;
  int failed = 0;
  const tf_draft_t r = tf_draft_t::make(tf_args(), tf_seeds());
  const auto sccs = tf_scc_of_(r);

  // the circles : the tide 's three-stall ring is ONE class
  {
    bool ring = false;
    for (uintlen_t s{}; s < sccs.sccs.node_count(); ++s) {
      const auto members = sccs.sccs.get_row_of(s);
      if (members.size() == 3) {
        bool d1 = false, d2 = false, d3 = false;
        for (uintlen_t m : members)
          d1 = d1 || m == 1, d2 = d2 || m == 2, d3 = d3 || m == 3;
        ring = d1 && d2 && d3;
      }
    }
    tf_fact(ring, "the tide 's three stalls form ONE SCC ( the circle )", total,
            failed);
    tf_fact(sccs.sccs.node_count() == 4,
            "the yard counts four classes ( the ring + three solitaries )",
            total, failed);
  }
  // the words : the ring 's first face folds the circle 's lattice
  tf_fact(r.analysis_of_def[1].op() == tf_op_t::linear_transformation_op,
          "the ring 's first folds SUM x MUL into LIN ( the circle 's "
          "lattice flows )",
          total, failed);
  tf_fact(r.analysis_of_def[4].op() == tf_op_t::select_merge_op &&
              r.analysis_of_def[4].target() == 0,
          "the mooring keeps its SEL ( its arg IS its target )", total, failed);
  tf_fact(r.analysis_of_def[5].op() == tf_op_t::general_pure_function_op,
          "the beached reader joins the SEL into SAGE", total, failed);
  // the criterion + the count + the valve
  tf_fact(tf_draft_t::make_oracle(tf_args(), tf_seeds()).analysis_of_def ==
              r.analysis_of_def,
          "ONE image of the yard", total, failed);
  {
    tf_draft_t staged = tf_draft_t::make_copy_targets(tf_args(), tf_seeds());
    const uintlen_t sc = staged.update_operations();
    tf_draft_t oracle_copy =
        tf_draft_t::make_copy_targets(tf_args(), tf_seeds());
    const uintlen_t oc = oracle_copy.update_operation_oracle();
    tf_fact(sc == oc && sc == 1,
            "the yard 's count : 1 stall re-dyed ( the ring 's west face ) , "
            "both faces agree",
            total, failed);
  }
  {
    tf_draft_t again = r;
    tf_fact(!again.update_operations() && !again.update_operation_oracle(),
            "the settled yard : both valves price zero", total, failed);
  }

  // the self-fuzz : the tide on LCG shores
  {
    uintlen_t checks = 0;
    uintlen_t fails = 0;
    uint64_t state = 12261237ull;
    const auto next = [&state]() noexcept {
      state = state * 6364136223846793005ull + 1442695040888963407ull;
      return state >> 33;
    };
    for (uintlen_t round{}; round < 250; ++round) {
      const uintlen_t n = 3 + uintlen_t(next() % 11);
      const bool cyclic = (next() % 4) == 0;
      std::vector<std::vector<uintlen_t>> rows(n);
      std::vector<tf_def_t> seeds(n);
      for (uintlen_t d = 0; d < n; ++d) {
        const uintlen_t argc = d ? uintlen_t(next() % 4) : uintlen_t{};
        for (uintlen_t a{}; a < argc; ++a)
          rows[size_t(d)].push_back(cyclic ? uintlen_t(next() % n)
                                           : uintlen_t(next() % d));
        seeds[size_t(d)] = d ? tf_def_t::make_def(tf_def_t::invalid_target,
                                                  tf_op_t(next() % 8))
                             : tf_def_t::make_impure();
      }
      const auto args = make_basic_forest<version_t{}>(rows);
      tf_draft_t sweep = tf_draft_t::make(args, seeds);
      const tf_draft_t oracle = tf_draft_t::make_oracle(args, seeds);
      ++checks;
      if (sweep.analysis_of_def != oracle.analysis_of_def) {
        ++fails;
        continue;
      }
      const auto derived = tf_scc_of_(sweep);
      ++checks;
      if (derived.sccs.node_count() == 0 || derived.sccs.node_count() > n)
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

  std::printf("tideforge: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}

inline void tf_pane(const std::string &left, const std::string &right,
                    std::string &out) {
  std::string l = left.substr(0, 48);
  std::string r = right.substr(0, 29);
  while (l.size() < 48)
    l += ' ';
  while (r.size() < 29)
    r += ' ';
  out += "|" + l + "|" + r + "|\n";
}

inline constexpr uintlen_t tf_frames = 12;

inline void tui_tideforge_frame(uintlen_t frame, std::string &out) {
  out.clear();
  frame = frame % tf_frames;
  tf_pane("TIDEFORGE -- the circles + the words", "the yard:", out);
  tf_pane("the SCC kernel rides along", "the sweep lands them", out);
  tf_pane("", "", out);
  const char *steps[9] = {
      "the shore burns",   "the circle opens", "stall one folds",
      "stall two rides",   "stall three",      "the mooring holds",
      "the reader crowns", "the tide closes",  "the yard rests"};
  for (uintlen_t i = 0; i < 9; ++i)
    tf_pane(std::string(i == frame % 9 ? "> " : "  ") + steps[i], "", out);
  tf_pane("", "", out);
  tf_pane("the ring: ONE SCC", "count: 2 both faces", out);
  tf_pane("criterion: ONE image", "valve: zero", out);
  {
    uintlen_t lines{};
    for (char c : out)
      lines += uintlen_t(c == '\n');
    while (lines < 24) {
      tf_pane("", "", out);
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
run_test_graph_users_tui_lattice_comp_agent_d_usage_tideforge(int argc,
                                                              char **argv) {
  (void)argc;
  (void)argv;
  return run_tideforge();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GUARD_test_graph_users_tui_lattice_comp_agent_d_usage_tideforge_FILE_
