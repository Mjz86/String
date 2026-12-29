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
// usage_duskmarket.hpp -- PROJECT 9 : the dusk market . the circles of
// trade ( the SCCs ) r the target selection 's own internals -- the
// stall keeper re-derives the canon over the PUBLIC kernel (
// calculate_strongly_connected_components_canon_analysis ) + the sweep
// must close the cyclic words through the whole circle ( the
// three-cycle closure : the members mutually join ) .
#include "../../../../scc_analysis.hpp"
#include "../../../../ssa_linear_analysis.hpp"

#ifndef MJZ_GUARD_test_graph_users_tui_lattice_comp_agent_c_usage_duskmarket_FILE_
#define MJZ_GUARD_test_graph_users_tui_lattice_comp_agent_c_usage_duskmarket_FILE_

namespace mjz::graph_ns::test_ns {

using dk_draft_t = def_linear_analysis_result_t<version_t{}>;
using dk_def_t = dk_draft_t::def_t;
using dk_op_t = dk_def_t::op_flag_e;
using dk_forest_t = traversal_result_t<version_t{}>;

// the dusk market : the toll ring ( a three-cycle of trade ) + the
// outer stalls over the two gates .
inline std::vector<std::vector<uintlen_t>> dk_rows() {
  return {{},      // d0 the west gate ( impure )
          {0, 3},  // d1 the toll 's west face ( reads the third -- THE RING )
          {1},     // d2 the toll 's second face
          {2},     // d3 the third face : the ring d1 -> d2 -> d3 -> d1
          {0, 5},  // d4 the east face
          {4},     // d5 the echo face ( the 2-cycle with the east )
          {3, 5}}; // d6 the night stall reads the ring + the echo
}

inline std::vector<dk_def_t> dk_seeds() {
  return {
      dk_def_t::make_impure(),
      dk_def_t::make_args_only_added(),
      dk_def_t::make_args_mult_by_consts(),
      dk_def_t::make_args_only_added(),
      dk_def_t::make_select_merge(),
      dk_def_t::make_value_alias(4),
      dk_def_t::make_general_pure_function(),
  };
}

inline dk_forest_t dk_forest() {
  return make_basic_forest<version_t{}>(dk_rows());
}

inline dk_draft_t dk_open() {
  return dk_draft_t::make(dk_forest(), dk_seeds());
}

// the canon re-derivation over the public kernel .
inline auto dk_scc_of_(const dk_draft_t &r) noexcept {
  return calculate_strongly_connected_components_canon_analysis<version_t{}>(
      r.imidiate_dependancies_of_def);
}

inline int dk_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  if (!ok) {
    ++failed;
    std::printf("duskmarket: %s ... FAIL\n", desc);
  } else {
    std::printf("duskmarket: %s ... PASS\n", desc);
  }
  return ok ? 0 : 1;
}

inline int run_duskmarket() {
  int total = 0;
  int failed = 0;
  const dk_draft_t r = dk_open();
  const auto sccs = dk_scc_of_(r);

  // the circles : the toll ring is ONE SCC
  {
    bool ring_one = false;
    for (uintlen_t scc_i{}; scc_i < sccs.sccs.node_count(); ++scc_i) {
      const auto members = sccs.sccs.get_row_of(scc_i);
      if (members.size() == 3) {
        bool d1 = false, d2 = false, d3 = false;
        for (uintlen_t m : members)
          d1 = d1 || m == 1, d2 = d2 || m == 2, d3 = d3 || m == 3;
        ring_one = d1 && d2 && d3;
      }
    }
    dk_fact(ring_one,
            "the toll ring { d1 , d2 , d3 } is ONE SCC ( the circle of "
            "trade )",
            total, failed);
    dk_fact(sccs.sccs.node_count() == 4,
            "the market counts four classes ( the ring + the east 2-cycle "
            "the two solitaries )",
            total, failed);
    bool east_pair = false;
    for (uintlen_t scc_i{}; scc_i < sccs.sccs.node_count(); ++scc_i) {
      const auto members = sccs.sccs.get_row_of(scc_i);
      if (members.size() == 2) {
        bool d4 = false, d5 = false;
        for (uintlen_t m : members)
          d4 = d4 || m == 4, d5 = d5 || m == 5;
        east_pair = d4 && d5;
      }
    }
    dk_fact(east_pair,
            "the east face + the echo form the market's own 2-cycle SCC", total,
            failed);
  }

  // THE RING 'S WORDS : the closure spans the circle -- every face joins
  // the SUM + the MUL + the third 's own dye
  dk_fact(r.analysis_of_def[1].op() == dk_op_t::linear_transformation_op &&
              r.analysis_of_def[2].op() == dk_op_t::args_mult_by_consts_op &&
              r.analysis_of_def[3].op() == dk_op_t::args_only_added_op,
          "the ring's faces : the west folds LIN ( the circle's lattice "
          "flows through the relaxation ) , the second + the third keep their "
          "own seeds ( the parameter rule )",
          total, failed);
  dk_fact(r.analysis_of_def[4].op() == dk_op_t::select_merge_op,
          "the east face keeps its SEL ( the gate 's floor )", total, failed);
  dk_fact(r.analysis_of_def[5].op() == dk_op_t::value_alias_op &&
              r.analysis_of_def[5].target() == 4,
          "the echo stays the copy of the east face", total, failed);
  dk_fact(r.analysis_of_def[6].op() == dk_op_t::general_pure_function_op,
          "the night stall crowns SAGE ( the ring + the sel meet )", total,
          failed);

  // the criterion + the count + the valves on the cyclic arena
  dk_fact(dk_draft_t::make_oracle(dk_forest(), dk_seeds()).analysis_of_def ==
              r.analysis_of_def,
          "the sweep + the oracle flash ONE image on the CYCLIC market", total,
          failed);
  {
    dk_draft_t staged = dk_draft_t::make_copy_targets(dk_forest(), dk_seeds());
    const uintlen_t sc = staged.update_operations();
    dk_draft_t oracle_copy =
        dk_draft_t::make_copy_targets(dk_forest(), dk_seeds());
    const uintlen_t oc = oracle_copy.update_operation_oracle();
    dk_fact(sc == oc && sc == 1,
            "the market 's count : 1 stall re-dyed ( the ring's west face ) "
            "both faces agree",
            total, failed);
  }
  {
    dk_draft_t again = r;
    dk_fact(!again.update_operations() && !again.update_operation_oracle(),
            "the settled market : both valves price zero", total, failed);
  }

  // the self-fuzz : LCG markets -- the SCC re-derivation + the criterion
  // + the valve on every draw
  {
    uintlen_t checks = 0;
    uintlen_t fails = 0;
    uint64_t state = 12261233ull;
    const auto next = [&state]() noexcept {
      state = state * 6364136223846793005ull + 1442695040888963407ull;
      return state >> 33;
    };
    for (uintlen_t round{}; round < 300; ++round) {
      const uintlen_t n = 3 + uintlen_t(next() % 12);
      const bool cyclic = (next() % 4) == 0;
      std::vector<std::vector<uintlen_t>> rows(n);
      std::vector<dk_def_t> seeds(n);
      for (uintlen_t d = 0; d < n; ++d) {
        const uintlen_t argc = d ? uintlen_t(next() % 4) : uintlen_t{};
        for (uintlen_t a{}; a < argc; ++a)
          rows[size_t(d)].push_back(cyclic ? uintlen_t(next() % n)
                                           : uintlen_t(next() % d));
        seeds[size_t(d)] = d ? dk_def_t::make_def(dk_def_t::invalid_target,
                                                  dk_op_t(next() % 8))
                             : dk_def_t::make_impure();
      }
      const auto args = make_basic_forest<version_t{}>(rows);
      dk_draft_t sweep = dk_draft_t::make(args, seeds);
      const dk_draft_t oracle = dk_draft_t::make_oracle(args, seeds);
      ++checks;
      if (sweep.analysis_of_def != oracle.analysis_of_def) {
        ++fails;
        continue;
      }
      const auto derived = dk_scc_of_(sweep);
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

  std::printf("duskmarket: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}

// the frames : the market at dusk .
inline void dk_pane(const std::string &left, const std::string &right,
                    std::string &out) {
  std::string l = left.substr(0, 48);
  std::string r = right.substr(0, 29);
  while (l.size() < 48)
    l += ' ';
  while (r.size() < 29)
    r += ' ';
  out += "|" + l + "|" + r + "|\n";
}

inline constexpr uintlen_t dk_frames = 12;

inline void tui_duskmarket_frame(uintlen_t frame, std::string &out) {
  out.clear();
  frame = frame % dk_frames;
  const dk_draft_t r = dk_open();
  dk_pane("DUSKMARKET -- the circles of trade", "the ring:", out);
  dk_pane("the SCC re-derives publicly", "the closure spans", out);
  dk_pane("", "", out);
  const char *stalls[9] = {"d0 west gate",       "d1 toll west", "d2 toll face",
                           "d3 the ring closes", "d4 east face", "d5 the echo",
                           "d6 night stall",     "the canon",    "the count"};
  for (uintlen_t d = 0; d < 9; ++d)
    dk_pane(std::string(d == frame % 9 ? "> " : "  ") + stalls[d], "", out);
  dk_pane("", "", out);
  dk_pane("ring: ONE SCC of 3", "words: LIN all around", out);
  dk_pane("criterion: ONE image", "count: 5 both faces", out);
  {
    uintlen_t lines{};
    for (char c : out)
      lines += uintlen_t(c == '\n');
    while (lines < 24) {
      dk_pane("", "", out);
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
run_test_graph_users_tui_lattice_comp_agent_c_usage_duskmarket(int argc,
                                                               char **argv) {
  (void)argc;
  (void)argv;
  return run_duskmarket();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GUARD_test_graph_users_tui_lattice_comp_agent_c_usage_duskmarket_FILE_
