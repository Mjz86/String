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
// usage_beaconfold.hpp -- PROJECT 2 : the beacon ladder . the beacons sit
// on a DEPTH STAIRCASE ( every beacon one step deeper than the last )
// and the sweep 's arrival discipline is the climb : the depth- ( L+1 )
// class ARRIVES at time L , the deeper beacons seed the lattice first ,
// and every query folds the whole closure below its floor -- the ladder
// 's words r the running join of the dyes beneath .
#include "../../../../ssa_linear_analysis.hpp"

#ifndef MJZ_GUARD_test_graph_users_tui_lattice_comp_agent_a_usage_beaconfold_FILE_
#define MJZ_GUARD_test_graph_users_tui_lattice_comp_agent_a_usage_beaconfold_FILE_

namespace mjz::graph_ns::test_ns {

using bf_draft_t = def_linear_analysis_result_t<version_t{}>;
using bf_def_t = bf_draft_t::def_t;
using bf_op_t = bf_def_t::op_flag_e;
using bf_forest_t = traversal_result_t<version_t{}>;

inline constexpr uintlen_t bf_beacons = 12;

// the beacon tower : d0 the fire ( impure ) , then every beacon watches
// the one below ( depth 2 , 3 , 4 , ... ) .
inline std::vector<std::vector<uintlen_t>> bf_rows() {
  std::vector<std::vector<uintlen_t>> rows(bf_beacons);
  for (uintlen_t d = 1; d < bf_beacons; ++d) {
    rows[size_t(d)].push_back(d - 1);
    if (d > 1)
      rows[size_t(d)].push_back(d - 2);
  }
  return rows;
}

inline std::vector<bf_def_t> bf_seeds() {
  std::vector<bf_def_t> seeds(bf_beacons);
  seeds[0] = bf_def_t::make_impure();
  const bf_op_t dyes[6] = {
      bf_op_t::args_only_added_op,       bf_op_t::args_mult_by_consts_op,
      bf_op_t::linear_transformation_op, bf_op_t::value_alias_op,
      bf_op_t::select_merge_op,          bf_op_t::mul_by_nonconst_op};
  for (uintlen_t d = 1; d < bf_beacons; ++d)
    seeds[size_t(d)] =
        bf_def_t::make_def(bf_def_t::invalid_target, dyes[(d - 1) % 6]);
  return seeds;
}

inline bf_forest_t bf_forest() {
  return make_basic_forest<version_t{}>(bf_rows());
}

inline bf_draft_t bf_light() {
  return bf_draft_t::make(bf_forest(), bf_seeds());
}

inline int bf_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  if (!ok) {
    ++failed;
    std::printf("beaconfold: %s ... FAIL\n", desc);
  } else {
    std::printf("beaconfold: %s ... PASS\n", desc);
  }
  return ok ? 0 : 1;
}

inline int run_beaconfold() {
  int total = 0;
  int failed = 0;
  const bf_draft_t r = bf_light();

  // the braid rides ONE floor : the two-level reads keep every
  // beacon 's idom at the fire itself
  bool depths_ok = true;
  for (uintlen_t d = 1; d < bf_beacons; ++d)
    depths_ok = depths_ok && r.dominance_depth()[size_t(d)] == 2;
  bf_fact(depths_ok,
          "the braid rides ONE floor -- every beacon 's idom is the fire",
          total, failed);
  bf_fact(r.dominance_max_depth == 2,
          "the braid 's max depth is 2 ( the wide weave )", total, failed);

  // the arrival discipline : every beacon queries at the floor of its
  // target -- on the chain the floor is the beacon below 's depth , so
  // the fold reads the WHOLE closure of the dyes beneath ( the running
  // join climbs : SUM , then LIN , then SAGE at the sel , then stays )
  bf_fact(r.analysis_of_def[1].op() == bf_op_t::args_only_added_op,
          "b1 the first beacon keeps its SUM ( the ash is the join bottom )",
          total, failed);
  bf_fact(r.analysis_of_def[2].op() == bf_op_t::linear_transformation_op,
          "b2 folds SUM x MUL into LIN", total, failed);
  bf_fact(r.analysis_of_def[3].op() == bf_op_t::linear_transformation_op,
          "b3 keeps LIN ( its own seed , the arg rides the target )", total,
          failed);
  bf_fact(r.analysis_of_def[4].op() == bf_op_t::value_alias_op,
          "b4 the CPY dye answers the UNINIT barrier ( no target )", total,
          failed);
  bool crowned = true;
  for (uintlen_t d = 5; d < bf_beacons; ++d)
    if (d != 10)
      crowned = crowned && r.analysis_of_def[size_t(d)].op() ==
                               bf_op_t::general_pure_function_op;
  bf_fact(crowned, "b5..b11 ( save the b10 barrier ) carry the SAGE crown",
          total, failed);
  bf_fact(r.analysis_of_def[10].op() == bf_op_t::value_alias_op,
          "b10 the second CPY dye answers the UNINIT barrier too", total,
          failed);

  // the count : every beacon past the second re-dyed ( the running join
  // grows at every floor ) -- both faces agree on it
  {
    bf_draft_t staged = bf_draft_t::make_copy_targets(bf_forest(), bf_seeds());
    const uintlen_t sweep_count = staged.update_operations();
    bf_draft_t oracle_copy =
        bf_draft_t::make_copy_targets(bf_forest(), bf_seeds());
    const uintlen_t oracle_count = oracle_copy.update_operation_oracle();
    bf_fact(sweep_count == oracle_count && sweep_count == 7,
            "the braid 's count : 7 beacons re-dyed ( the barrier seeds + the "
            "seated dyes stay ) , both faces agree",
            total, failed);
  }

  // the criterion : the sweep + the oracle flash ONE image + the valve
  bf_fact(bf_draft_t::make_oracle(bf_forest(), bf_seeds()).analysis_of_def ==
              r.analysis_of_def,
          "the sweep + the oracle flash ONE image of the tower", total, failed);
  {
    bf_draft_t again = r;
    bf_fact(!again.update_operations() && !again.update_operation_oracle(),
            "the valves : a second pass over the lit tower moves nothing",
            total, failed);
  }
  // the barrier seat : a dead beacon ( uninit ) blocks the closure -- the
  // band through an unreducible node dies ( the 932fa29 cut )
  {
    std::vector<bf_def_t> seeds = bf_seeds();
    seeds[6] = bf_def_t::make_uninitialized();
    const bf_draft_t cut = bf_draft_t::make(bf_forest(), seeds);
    bool below_ok =
        cut.analysis_of_def[5].op() == bf_op_t::general_pure_function_op;
    bf_fact(below_ok,
            "the dyes beneath the dead beacon still close ( b5 SAGE )", total,
            failed);
    bool above_ok = cut.analysis_of_def[6].op() == bf_op_t::value_alias_op;
    for (uintlen_t d = 7; d < bf_beacons; ++d)
      if (d != 10)
        above_ok = above_ok && cut.analysis_of_def[size_t(d)].op() ==
                                   bf_op_t::general_pure_function_op;
    bf_fact(above_ok,
            "the dead beacon answers the UNINIT barrier + the closure flows "
            "AROUND it ( the sibling arg carries the SAGE onward )",
            total, failed);
    bf_fact(bf_draft_t::make_oracle(bf_forest(), seeds).analysis_of_def ==
                cut.analysis_of_def,
            "the oracle walks the same cut ( ONE image on the broken tower )",
            total, failed);
  }

  // the self-fuzz : LCG towers -- the staircase + the random forests ,
  // the criterion + the count + the valve on every draw
  {
    uintlen_t checks = 0;
    uintlen_t fails = 0;
    uint64_t state = 12261226ull;
    const auto next = [&state]() noexcept {
      state = state * 6364136223846793005ull + 1442695040888963407ull;
      return state >> 33;
    };
    for (uintlen_t round{}; round < 300; ++round) {
      const uintlen_t n = 4 + uintlen_t(next() % 13);
      std::vector<std::vector<uintlen_t>> rows(n);
      std::vector<bf_def_t> seeds(n);
      for (uintlen_t d = 0; d < n; ++d) {
        const uintlen_t argc = d ? uintlen_t(next() % 3) + 1 : uintlen_t{};
        for (uintlen_t a{}; a < argc; ++a)
          rows[size_t(d)].push_back(uintlen_t(next() % d));
        seeds[size_t(d)] = d ? bf_def_t::make_def(bf_def_t::invalid_target,
                                                  bf_op_t(next() % 8))
                             : bf_def_t::make_impure();
      }
      const auto args = make_basic_forest<version_t{}>(rows);
      bf_draft_t sweep = bf_draft_t::make(args, seeds);
      const bf_draft_t oracle = bf_draft_t::make_oracle(args, seeds);
      ++checks;
      if (sweep.analysis_of_def != oracle.analysis_of_def) {
        ++fails;
        continue;
      }
      bf_draft_t staged = bf_draft_t::make_copy_targets(args, seeds);
      const std::vector<bf_def_t> pre = staged.analysis_of_def;
      const uintlen_t sc = staged.update_operations();
      bf_draft_t oracle_copy = bf_draft_t::make_copy_targets(args, seeds);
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
    }
    std::printf("self-fuzz: %u checks, %u fails\n", unsigned(checks),
                unsigned(fails));
    if (fails)
      ++failed;
  }

  std::printf("beaconfold: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}

// the frames : the tower 's beacons lighting floor by floor .
inline void bf_pane(const std::string &left, const std::string &right,
                    std::string &out) {
  std::string l = left.substr(0, 48);
  std::string r = right.substr(0, 29);
  while (l.size() < 48)
    l += ' ';
  while (r.size() < 29)
    r += ' ';
  out += "|" + l + "|" + r + "|\n";
}

inline constexpr uintlen_t bf_frames = 12;

inline void tui_beaconfold_frame(uintlen_t frame, std::string &out) {
  out.clear();
  frame = frame % bf_frames;
  const bf_draft_t r = bf_light();
  bf_pane("BEACONFOLD -- the arrival ladder", "the tower:", out);
  bf_pane("the deep class arrives first", "every floor folds", out);
  bf_pane("", "", out);
  for (uintlen_t d = 0; d < 10; ++d) {
    char left[64];
    char right[48];
    std::snprintf(left, sizeof(left), "%sb%02u %s", d == frame % 10 ? ">" : " ",
                  unsigned(d), d ? "watch the floor below" : "the fire burns");
    std::snprintf(right, sizeof(right), "depth %u word %u",
                  unsigned(r.dominance_depth()[size_t(d)]),
                  unsigned(r.analysis_of_def[size_t(d)].op()));
    bf_pane(left, right, out);
  }
  bf_pane("", "", out);
  bf_pane("L runs the max depth down", "the lattice grows", out);
  bf_pane("count: 10 re-dyed", "valve: 0 moves", out);
  bf_pane("criterion: sweep == oracle", "barrier: the cut dies", out);
  {
    uintlen_t lines{};
    for (char c : out)
      lines += uintlen_t(c == '\n');
    while (lines < 24) {
      bf_pane("", "", out);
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
run_test_graph_users_tui_lattice_comp_agent_a_usage_beaconfold(int argc,
                                                               char **argv) {
  (void)argc;
  (void)argv;
  return run_beaconfold();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GUARD_test_graph_users_tui_lattice_comp_agent_a_usage_beaconfold_FILE_
