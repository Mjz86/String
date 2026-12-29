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
// usage_stonebridge.hpp -- PROJECT 6 : the stone bridge . the bridge
// carries THE CRITERION -- the sweep 's words == the oracle 's words --
// across the two hard crossings : the UNREDUCIBLE-ARG BAND CUT ( a const
// with a live idom rides the chain , the band through it DIES -- else
// the climb leaks the mul into the add 's word ) + THE THREE-CYCLE ( the
// cyclic closure needs the full circle , the one-sweep local join can
// not close it -- the transitive walk is load-bearing ) .
#include "../../../../ssa_linear_analysis.hpp"

#ifndef MJZ_GUARD_test_graph_users_tui_lattice_comp_agent_b_usage_stonebridge_FILE_
#define MJZ_GUARD_test_graph_users_tui_lattice_comp_agent_b_usage_stonebridge_FILE_

namespace mjz::graph_ns::test_ns {

using sb_draft_t = def_linear_analysis_result_t<version_t{}>;
using sb_def_t = sb_draft_t::def_t;
using sb_op_t = sb_def_t::op_flag_e;
using sb_forest_t = traversal_result_t<version_t{}>;

// THE BAND-CUT CROSSING ( the pinned s101 draw ) : c = const ( z ) ,
// z = mul ( e ) , d = add ( c , w ) -- the band through the const dies .
inline std::vector<std::vector<uintlen_t>> sb_cut_rows() {
  return {{}, {0}, {1}, {0}, {2, 3}};
}

inline std::vector<sb_def_t> sb_cut_seeds() {
  return {
      sb_def_t::make_impure(),          sb_def_t::make_args_mult_by_consts(),
      sb_def_t::make_const(3),          sb_def_t::make_args_only_added(),
      sb_def_t::make_args_only_added(),
  };
}

// THE THREE-CYCLE CROSSING : add , add , mul around the impure anchor .
inline std::vector<std::vector<uintlen_t>> sb_cycle_rows() {
  return {{}, {0, 2}, {0, 3}, {0, 1}};
}

inline std::vector<sb_def_t> sb_cycle_seeds() {
  return {
      sb_def_t::make_impure(),
      sb_def_t::make_args_only_added(),
      sb_def_t::make_args_only_added(),
      sb_def_t::make_args_mult_by_consts(),
  };
}

inline sb_forest_t sb_forest_of(const std::vector<std::vector<uintlen_t>> &r) {
  return make_basic_forest<version_t{}>(r);
}

inline int sb_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  if (!ok) {
    ++failed;
    std::printf("stonebridge: %s ... FAIL\n", desc);
  } else {
    std::printf("stonebridge: %s ... PASS\n", desc);
  }
  return ok ? 0 : 1;
}

inline int run_stonebridge() {
  int total = 0;
  int failed = 0;

  // THE BAND-CUT CROSSING
  {
    const auto rows = sb_cut_rows();
    const auto seeds = sb_cut_seeds();
    const auto args = sb_forest_of(rows);
    const sb_draft_t r = sb_draft_t::make(args, seeds);
    sb_fact(r.analysis_of_def[1].op() == sb_op_t::args_mult_by_consts_op &&
                r.analysis_of_def[1].target() == 0,
            "the cut crossing : z keeps its MUL on the well 's floor", total,
            failed);
    sb_fact(r.analysis_of_def[2].op() == sb_op_t::value_alias_op &&
                !r.analysis_of_def[2].has_target(),
            "the const with the live idom answers the UNINIT word", total,
            failed);
    sb_fact(r.analysis_of_def[4].op() == sb_op_t::args_only_added_op &&
                r.analysis_of_def[4].target() == 0,
            "the add 's word stays ADD ( the band through the const DIES , w "
            "joined )",
            total, failed);
    sb_fact(sb_draft_t::make_oracle(args, seeds).analysis_of_def ==
                r.analysis_of_def,
            "the oracle walks the same cut ( ONE image )", total, failed);
    {
      sb_draft_t staged = sb_draft_t::make_copy_targets(args, seeds);
      const uintlen_t sc = staged.update_operations();
      sb_draft_t oracle_copy = sb_draft_t::make_copy_targets(args, seeds);
      const uintlen_t oc = oracle_copy.update_operation_oracle();
      sb_fact(sc == oc && sc == 0,
              "the cut crossing 's count : 0 re-dyed ( every word seated ) "
              "both faces agree",
              total, failed);
    }
  }

  // THE THREE-CYCLE CROSSING
  {
    const auto rows = sb_cycle_rows();
    const auto seeds = sb_cycle_seeds();
    const auto args = sb_forest_of(rows);
    const sb_draft_t r = sb_draft_t::make(args, seeds);
    sb_fact(r.analysis_of_def[1].op() == sb_op_t::linear_transformation_op &&
                r.analysis_of_def[2].op() ==
                    sb_op_t::linear_transformation_op &&
                r.analysis_of_def[3].op() == sb_op_t::linear_transformation_op,
            "the cycle closes ADD_MULT all around ( the closure spans the "
            "circle )",
            total, failed);
    sb_fact(sb_draft_t::make_oracle(args, seeds).analysis_of_def ==
                r.analysis_of_def,
            "the oracle closes the same circle ( ONE image )", total, failed);
    {
      sb_draft_t staged = sb_draft_t::make_copy_targets(args, seeds);
      const uintlen_t sc = staged.update_operations();
      sb_draft_t oracle_copy = sb_draft_t::make_copy_targets(args, seeds);
      const uintlen_t oc = oracle_copy.update_operation_oracle();
      sb_fact(sc == oc && sc == 3,
              "the circle 's count : all three re-dyed , both faces agree",
              total, failed);
    }
    {
      sb_draft_t again = r;
      sb_fact(!again.update_operations() && !again.update_operation_oracle(),
              "the settled circle : both valves price zero", total, failed);
    }
  }

  // the self-fuzz : the two crossings at LCG flood -- the criterion +
  // the count + the valve on every draw
  {
    uintlen_t checks = 0;
    uintlen_t fails = 0;
    uint64_t state = 12261230ull;
    const auto next = [&state]() noexcept {
      state = state * 6364136223846793005ull + 1442695040888963407ull;
      return state >> 33;
    };
    for (uintlen_t round{}; round < 400; ++round) {
      const uintlen_t n = 3 + uintlen_t(next() % 12);
      const bool cyclic = (next() % 5) == 0;
      std::vector<std::vector<uintlen_t>> rows(n);
      std::vector<sb_def_t> seeds(n);
      for (uintlen_t d = 0; d < n; ++d) {
        const uintlen_t argc = d ? uintlen_t(next() % 4) : uintlen_t{};
        for (uintlen_t a{}; a < argc; ++a)
          rows[size_t(d)].push_back(cyclic ? uintlen_t(next() % n)
                                           : uintlen_t(next() % d));
        seeds[size_t(d)] = d ? sb_def_t::make_def(sb_def_t::invalid_target,
                                                  sb_op_t(next() % 8))
                             : sb_def_t::make_impure();
      }
      const auto args = make_basic_forest<version_t{}>(rows);
      sb_draft_t sweep = sb_draft_t::make(args, seeds);
      const sb_draft_t oracle = sb_draft_t::make_oracle(args, seeds);
      ++checks;
      if (sweep.analysis_of_def != oracle.analysis_of_def) {
        ++fails;
        continue;
      }
      sb_draft_t staged = sb_draft_t::make_copy_targets(args, seeds);
      const uintlen_t sc = staged.update_operations();
      sb_draft_t oracle_copy = sb_draft_t::make_copy_targets(args, seeds);
      const uintlen_t oc = oracle_copy.update_operation_oracle();
      ++checks;
      if (sc != oc)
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

  std::printf("stonebridge: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}

// the frames : the two crossings .
inline void sb_pane(const std::string &left, const std::string &right,
                    std::string &out) {
  std::string l = left.substr(0, 48);
  std::string r = right.substr(0, 29);
  while (l.size() < 48)
    l += ' ';
  while (r.size() < 29)
    r += ' ';
  out += "|" + l + "|" + r + "|\n";
}

inline constexpr uintlen_t sb_frames = 12;

inline void tui_stonebridge_frame(uintlen_t frame, std::string &out) {
  out.clear();
  frame = frame % sb_frames;
  sb_pane("STONEBRIDGE -- the criterion span", "the two crossings:", out);
  sb_pane("the sweep + the oracle agree", "everywhere , always", out);
  sb_pane("", "", out);
  const char *cross[9] = {
      "the well anchors",  "the band climbs",     "the const blocks",
      "the cut dies",      "the add keeps ADD",   "the circle opens",
      "the closure spans", "the three close LIN", "the bridge holds"};
  for (uintlen_t i = 0; i < 9; ++i)
    sb_pane(std::string(i == frame % 9 ? "> " : "  ") + cross[i], "", out);
  sb_pane("", "", out);
  sb_pane("crossing 1 : the band cut", "word stays ADD", out);
  sb_pane("crossing 2 : the cycle", "closes ADD_MULT", out);
  sb_pane("criterion: ONE image", "count + valve agree", out);
  {
    uintlen_t lines{};
    for (char c : out)
      lines += uintlen_t(c == '\n');
    while (lines < 24) {
      sb_pane("", "", out);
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
run_test_graph_users_tui_lattice_comp_agent_b_usage_stonebridge(int argc,
                                                                char **argv) {
  (void)argc;
  (void)argv;
  return run_stonebridge();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GUARD_test_graph_users_tui_lattice_comp_agent_b_usage_stonebridge_FILE_
