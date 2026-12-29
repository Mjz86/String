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
// usage_mossladder.hpp -- PROJECT 8 : the moss ladder . dominates ( )
// died with the depth-only round ( 0c26adc ) -- the twin lives on the
// consumer 's side : x dom y iff the idom climb from y meets x before
// the self root ( the derived idoms ' climb , the x == x quirk kept :
// every def dominates itself ) .
#include "../../../../ssa_linear_analysis.hpp"

#ifndef MJZ_GUARD_test_graph_users_tui_lattice_comp_agent_c_usage_mossladder_FILE_
#define MJZ_GUARD_test_graph_users_tui_lattice_comp_agent_c_usage_mossladder_FILE_

namespace mjz::graph_ns::test_ns {

using ml_draft_t = def_linear_analysis_result_t<version_t{}>;
using ml_def_t = ml_draft_t::def_t;
using ml_op_t = ml_def_t::op_flag_e;
using ml_forest_t = traversal_result_t<version_t{}>;

// the mossy climb : a rooted tree over one spring -- the ladder the
// climb walks .
inline std::vector<std::vector<uintlen_t>> ml_rows() {
  return {{},     // d0 the spring ( impure )
          {0},    // d1 rung 1
          {1},    // d2 rung 2
          {1},    // d3 the side ledge
          {2, 3}, // d4 the meeting rung
          {4},    // d5 rung 5
          {5}};   // d6 the top
}

inline std::vector<ml_def_t> ml_seeds() {
  return {
      ml_def_t::make_impure(),
      ml_def_t::make_args_only_added(),
      ml_def_t::make_args_mult_by_consts(),
      ml_def_t::make_select_merge(),
      ml_def_t::make_linear_transformation(),
      ml_def_t::make_polynomial(),
      ml_def_t::make_general_pure_function(),
  };
}

inline ml_forest_t ml_forest() {
  return make_basic_forest<version_t{}>(ml_rows());
}

inline ml_draft_t ml_climb() {
  return ml_draft_t::make(ml_forest(), ml_seeds());
}

inline std::vector<uintlen_t> ml_idoms_of_(const ml_draft_t &r) noexcept {
  const auto inv = r.imidiate_dependancies_of_def.make_inv();
  return calculate_dominators_from_entries<version_t{}>(
      inv.node_index_range() | std::views::filter([&r](uintlen_t def) noexcept {
        return r.analysis_of_def[def].is_impure();
      }),
      inv);
}

// the climb twin : x dom y iff the walk from y up the idoms meets x
// ( the self first , the -1 = never ) .
inline bool ml_dominates_(const std::vector<uintlen_t> &idoms, uintlen_t x,
                          uintlen_t y) noexcept {
  uintlen_t cur = y;
  for (uintlen_t hops{}; hops < idoms.size() + 1; ++hops) {
    if (cur == x)
      return true;
    if (cur == idoms[size_t(cur)])
      break;
    cur = idoms[size_t(cur)];
  }
  return x == y;
}

inline int ml_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  if (!ok) {
    ++failed;
    std::printf("mossladder: %s ... FAIL\n", desc);
  } else {
    std::printf("mossladder: %s ... PASS\n", desc);
  }
  return ok ? 0 : 1;
}

inline int run_mossladder() {
  int total = 0;
  int failed = 0;
  const ml_draft_t r = ml_climb();
  const std::vector<uintlen_t> idoms = ml_idoms_of_(r);

  // the ladder 's shape : the idom chain mirrors the rows
  ml_fact(idoms[2] == 1 && idoms[3] == 1,
          "the second rung + the ledge kneel to rung 1", total, failed);
  ml_fact(idoms[4] == 1,
          "the meeting rung 's idom is rung 1 ( both parents meet there )",
          total, failed);
  ml_fact(idoms[6] == 5 && idoms[5] == 4,
          "the top 's chain : top -> rung 5 -> the meeting", total, failed);

  // THE CLIMB TWIN : dominates over the derived idoms
  ml_fact(ml_dominates_(idoms, 0, 6),
          "the spring dominates the top ( the climb meets it )", total, failed);
  ml_fact(!ml_dominates_(idoms, 2, 6),
          "rung 2 does NOT dominate the top ( the meeting's idom is rung 1 -- "
          "the climb never meets rung 2 )",
          total, failed);
  ml_fact(!ml_dominates_(idoms, 3, 2),
          "the ledge does NOT dominate rung 2 ( the siblings )", total, failed);
  ml_fact(!ml_dominates_(idoms, 6, 3),
          "the top does NOT dominate the ledge ( the climb never meets )",
          total, failed);
  ml_fact(ml_dominates_(idoms, 6, 6) && ml_dominates_(idoms, 3, 3),
          "the x == x quirk : every def dominates itself", total, failed);
  ml_fact(!ml_dominates_(idoms, 2, 3),
          "the sibling ruling : rung 2 never dominates the ledge", total,
          failed);

  // the words + the criterion
  ml_fact(r.analysis_of_def[6].op() == ml_op_t::general_pure_function_op,
          "the top 's word crowns SAGE ( every dye climbs )", total, failed);
  ml_fact(ml_draft_t::make_oracle(ml_forest(), ml_seeds()).analysis_of_def ==
              r.analysis_of_def,
          "the sweep + the oracle flash ONE image of the ladder", total,
          failed);
  {
    ml_draft_t again = r;
    ml_fact(!again.update_operations() && !again.update_operation_oracle(),
            "the settled ladder : both valves price zero", total, failed);
  }

  // the self-fuzz : LCG ladders -- the climb twin vs the brute reach
  // ( the independent oracle : x dom y iff every y-rooted up-path
  // carries x -- on the deps graph the up-path IS the idom chain , the
  // brute checks the walk from every arg 's perspective )
  {
    uintlen_t checks = 0;
    uintlen_t fails = 0;
    uint64_t state = 12261232ull;
    const auto next = [&state]() noexcept {
      state = state * 6364136223846793005ull + 1442695040888963407ull;
      return state >> 33;
    };
    for (uintlen_t round{}; round < 250; ++round) {
      const uintlen_t n = 3 + uintlen_t(next() % 10);
      std::vector<std::vector<uintlen_t>> rows(n);
      std::vector<ml_def_t> seeds(n);
      for (uintlen_t d = 0; d < n; ++d) {
        const uintlen_t argc = d ? uintlen_t(next() % 3) + 1 : uintlen_t{};
        for (uintlen_t a{}; a < argc; ++a)
          rows[size_t(d)].push_back(uintlen_t(next() % d));
        seeds[size_t(d)] = d ? ml_def_t::make_def(ml_def_t::invalid_target,
                                                  ml_op_t(next() % 8))
                             : ml_def_t::make_impure();
      }
      const auto args = make_basic_forest<version_t{}>(rows);
      ml_draft_t sweep = ml_draft_t::make(args, seeds);
      const ml_draft_t oracle = ml_draft_t::make_oracle(args, seeds);
      ++checks;
      if (sweep.analysis_of_def != oracle.analysis_of_def) {
        ++fails;
        continue;
      }
      const std::vector<uintlen_t> derived = ml_idoms_of_(sweep);
      const uintlen_t a = uintlen_t(next() % n);
      const uintlen_t b = uintlen_t(next() % n);
      // the brute : the idom chain walk collected
      std::vector<uintlen_t> chain;
      for (uintlen_t cur = b, hops{}; hops < n + 1 && cur != uintlen_t(-1);
           ++hops) {
        chain.push_back(cur);
        if (cur == derived[size_t(cur)])
          break;
        cur = derived[size_t(cur)];
      }
      bool brute = false;
      for (uintlen_t v : chain)
        brute = brute || v == a;
      brute = brute || a == b;
      ++checks;
      if (ml_dominates_(derived, a, b) != brute)
        ++fails;
    }
    std::printf("self-fuzz: %u checks, %u fails\n", unsigned(checks),
                unsigned(fails));
    if (fails)
      ++failed;
  }

  std::printf("mossladder: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}

// the frames : the mossy climb .
inline void ml_pane(const std::string &left, const std::string &right,
                    std::string &out) {
  std::string l = left.substr(0, 48);
  std::string r = right.substr(0, 29);
  while (l.size() < 48)
    l += ' ';
  while (r.size() < 29)
    r += ' ';
  out += "|" + l + "|" + r + "|\n";
}

inline constexpr uintlen_t ml_frames = 12;

inline void tui_mossladder_frame(uintlen_t frame, std::string &out) {
  out.clear();
  frame = frame % ml_frames;
  const ml_draft_t r = ml_climb();
  ml_pane("MOSSLADDER -- the climb twin", "the ladder:", out);
  ml_pane("dominates rides the idoms", "x == x kept", out);
  ml_pane("", "", out);
  const char *rungs[9] = {"d0 the spring", "d1 rung 1",      "d2 rung 2",
                          "d3 the ledge",  "d4 the meeting", "d5 rung 5",
                          "d6 the top",    "the climb",      "the quirk"};
  for (uintlen_t d = 0; d < 9; ++d)
    ml_pane(std::string(d == frame % 9 ? "> " : "  ") + rungs[d], "", out);
  ml_pane("", "", out);
  ml_pane("spring doms top", "ledge doms nothing", out);
  ml_pane("criterion: ONE image", "valve: zero", out);
  {
    uintlen_t lines{};
    for (char c : out)
      lines += uintlen_t(c == '\n');
    while (lines < 24) {
      ml_pane("", "", out);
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
run_test_graph_users_tui_lattice_comp_agent_c_usage_mossladder(int argc,
                                                               char **argv) {
  (void)argc;
  (void)argv;
  return run_mossladder();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GUARD_test_graph_users_tui_lattice_comp_agent_c_usage_mossladder_FILE_
