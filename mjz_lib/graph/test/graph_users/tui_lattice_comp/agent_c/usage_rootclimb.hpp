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
// usage_rootclimb.hpp -- PROJECT 4 ( agent_c ) : the root climb . the
// divers walk the WORD-LEVEL LAWS -- get_def_alias + the compression end
// state ( no alias 's target an alias , the one-hop retarget ) + the
// copy-chain 's idempotence ( the root never moves ) .
#include "../../../../ssa_linear_analysis.hpp"

#ifndef MJZ_GUARD_test_graph_users_tui_lattice_comp_agent_c_usage_rootclimb_FILE_
#define MJZ_GUARD_test_graph_users_tui_lattice_comp_agent_c_usage_rootclimb_FILE_

namespace mjz::graph_ns::test_ns {

using rc_draft_t = def_linear_analysis_result_t<version_t{}>;
using rc_def_t = rc_draft_t::def_t;
using rc_op_t = rc_def_t::op_flag_e;
using rc_forest_t = traversal_result_t<version_t{}>;

// the root garden : a deep copy chain over one impure spring + the
// live readers past it .
inline std::vector<std::vector<uintlen_t>> rc_rows() {
  return {{},      // d0 the spring ( impure )
          {0},     // d1 the first copy
          {1},     // d2 the second copy
          {2},     // d3 the third copy
          {3},     // d4 the ROOT non-copy above the chain
          {4},     // d5 the live reader
          {5, 2}}; // d6 the wide reader ( chain + live )
}

inline std::vector<rc_def_t> rc_seeds() {
  return {
      rc_def_t::make_impure(),
      rc_def_t::make_value_alias(0),
      rc_def_t::make_value_alias(1),
      rc_def_t::make_value_alias(2),
      rc_def_t::make_args_only_added(),
      rc_def_t::make_args_mult_by_consts(),
      rc_def_t::make_linear_transformation(),
  };
}

inline rc_forest_t rc_forest() {
  return make_basic_forest<version_t{}>(rc_rows());
}

inline rc_draft_t rc_climb() {
  return rc_draft_t::make(rc_forest(), rc_seeds());
}

inline int rc_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  if (!ok)
    ++failed;
  std::printf("rootclimb: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  return ok ? 0 : 1;
}

inline int run_rootclimb() {
  int total = 0;
  int failed = 0;
  const rc_draft_t r = rc_climb();

  // THE COMPRESSION END STATE : the three-deep chain retargets at the
  // root in ONE call ( no alias 's target an alias )
  rc_fact(r.analysis_of_def[1].is_alias() &&
              r.analysis_of_def[1].target() == 0 &&
              r.analysis_of_def[2].target() == 0 &&
              r.analysis_of_def[3].target() == 0,
          "the whole chain retargets at the SPRING ( the one-hop retarget "
          "-- the compression end state )",
          total, failed);
  {
    bool law = true;
    for (uintlen_t d = 0; d < 7; ++d)
      law = law && !(r.analysis_of_def[size_t(d)].is_alias() &&
                     r.analysis_of_def[size_t(d)].has_target() &&
                     r.analysis_of_def[r.analysis_of_def[size_t(d)].target()]
                         .is_alias());
    rc_fact(law,
            "THE WORD LAW : no alias 's target an alias ( the "
            "compression end state )",
            total, failed);
  }
  // get_def_alias : the chain 's idempotence ( the root never moves )
  rc_fact(r.get_def_alias(1) == 0 && r.get_def_alias(0) == 0,
          "get_def_alias walks the chain to the spring + the spring "
          "answers itself ( the idempotence )",
          total, failed);
  rc_fact(r.get_def_alias(4) == 4 && r.get_def_alias(5) == 5,
          "the live words alias themselves", total, failed);
  // the wide reader past the chain : the words
  rc_fact(r.analysis_of_def[5].op() == rc_op_t::args_mult_by_consts_op &&
              r.analysis_of_def[5].target() == 4,
          "the live reader keeps its MUL ( its arg IS its target )", total,
          failed);
  rc_fact(r.analysis_of_def[6].op() == rc_op_t::linear_transformation_op,
          "the wide reader folds LIN ( the copy arg stops the join -- the "
          "alias reads skip )",
          total, failed);
  // the criterion + the valve
  rc_fact(rc_draft_t::make_oracle(rc_forest(), rc_seeds()).analysis_of_def ==
              r.analysis_of_def,
          "ONE image of the root garden", total, failed);
  {
    rc_draft_t again = r;
    rc_fact(!again.update_operations() && !again.update_operation_oracle(),
            "the valves price zero over the settled garden", total, failed);
  }

  // the self-fuzz : the word laws on LCG gardens
  {
    uintlen_t checks = 0;
    uintlen_t fails = 0;
    uint64_t state = 12261236ull;
    const auto next = [&state]() noexcept {
      state = state * 6364136223846793005ull + 1442695040888963407ull;
      return state >> 33;
    };
    for (uintlen_t round{}; round < 300; ++round) {
      const uintlen_t n = 3 + uintlen_t(next() % 12);
      std::vector<std::vector<uintlen_t>> rows(n);
      std::vector<rc_def_t> seeds(n);
      for (uintlen_t d = 0; d < n; ++d) {
        const uintlen_t argc = d ? uintlen_t(next() % 4) : uintlen_t{};
        for (uintlen_t a{}; a < argc; ++a)
          rows[size_t(d)].push_back(uintlen_t(next() % d));
        if (!argc) {
          seeds[size_t(d)] = (next() % 2)
                                 ? rc_def_t::make_impure()
                                 : rc_def_t::make_const(1 + next() % 8);
          continue;
        }
        if (argc == 1 && (next() % 4) == 0)
          seeds[size_t(d)] =
              rc_def_t::make_value_alias(uintlen_t(rows[size_t(d)].front()));
        else
          seeds[size_t(d)] =
              rc_def_t::make_def(rc_def_t::invalid_target, rc_op_t(next() % 8));
      }
      const auto args = make_basic_forest<version_t{}>(rows);
      rc_draft_t sweep = rc_draft_t::make(args, seeds);
      const rc_draft_t oracle = rc_draft_t::make_oracle(args, seeds);
      ++checks;
      if (sweep.analysis_of_def != oracle.analysis_of_def) {
        ++fails;
        continue;
      }
      bool law = true;
      for (uintlen_t d = 0; d < n; ++d)
        law = law &&
              !(sweep.analysis_of_def[size_t(d)].is_alias() &&
                sweep.analysis_of_def[size_t(d)].has_target() &&
                sweep.analysis_of_def[sweep.analysis_of_def[size_t(d)].target()]
                    .is_alias());
      ++checks;
      if (!law)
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

  std::printf("rootclimb: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}

inline void rc_pane(const std::string &left, const std::string &right,
                    std::string &out) {
  std::string l = left.substr(0, 48);
  std::string r = right.substr(0, 29);
  while (l.size() < 48)
    l += ' ';
  while (r.size() < 29)
    r += ' ';
  out += "|" + l + "|" + r + "|\n";
}

inline constexpr uintlen_t rc_frames = 12;

inline void tui_rootclimb_frame(uintlen_t frame, std::string &out) {
  out.clear();
  frame = frame % rc_frames;
  rc_pane("ROOTCLIMB -- the word laws", "the garden:", out);
  rc_pane("the chain compresses once", "no alias targets an alias", out);
  rc_pane("", "", out);
  const char *steps[9] = {
      "the spring burns", "the first copy",  "the second copy",
      "the third copy",   "the root stands", "the live reader",
      "the wide reader",  "the law holds",   "the garden rests"};
  for (uintlen_t i = 0; i < 9; ++i)
    rc_pane(std::string(i == frame % 9 ? "> " : "  ") + steps[i], "", out);
  rc_pane("", "", out);
  rc_pane("get_def_alias idempotent", "the root never moves", out);
  rc_pane("criterion: ONE image", "valve: zero", out);
  {
    uintlen_t lines{};
    for (char c : out)
      lines += uintlen_t(c == '\n');
    while (lines < 24) {
      rc_pane("", "", out);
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
run_test_graph_users_tui_lattice_comp_agent_c_usage_rootclimb(int argc,
                                                              char **argv) {
  (void)argc;
  (void)argv;
  return run_rootclimb();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GUARD_test_graph_users_tui_lattice_comp_agent_c_usage_rootclimb_FILE_
