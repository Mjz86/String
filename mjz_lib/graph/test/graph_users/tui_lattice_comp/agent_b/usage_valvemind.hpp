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
// usage_valvemind.hpp -- PROJECT 5 : the valve minds . every face ends
// at a FIXPOINT and the valves prove it : the second sweep prices
// zero , the second oracle prices zero , the three-pass composite over
// the settled words moves nothing ( the monotone ladder climbs one way
// -- a settled word never re-dyes ) .
#include "../../../../ssa_linear_analysis.hpp"

#ifndef MJZ_GUARD_test_graph_users_tui_lattice_comp_agent_b_usage_valvemind_FILE_
#define MJZ_GUARD_test_graph_users_tui_lattice_comp_agent_b_usage_valvemind_FILE_

namespace mjz::graph_ns::test_ns {

using vm_draft_t = def_linear_analysis_result_t<version_t{}>;
using vm_def_t = vm_draft_t::def_t;
using vm_op_t = vm_def_t::op_flag_e;
using vm_forest_t = traversal_result_t<version_t{}>;

// the valve garden : the wells + the const seeds + the copies + the
// loop -- every settled face of the model in one bed .
inline std::vector<std::vector<uintlen_t>> vm_rows() {
  return {{},      // d0 the spring ( impure )
          {0},     // d1 the conduit
          {1},     // d2 the rise
          {0, 0},  // d3 the wide gate
          {2, 3},  // d4 the meeting
          {},      // d5 the sealed vault ( const seed )
          {5},     // d6 the vault 's echo ( a copy )
          {6, 6},  // d7 the broken echo ( 2-arg copy = uninit )
          {4, 7}}; // d8 the last gate ( reads the uninit )
}

inline std::vector<vm_def_t> vm_seeds() {
  return {
      vm_def_t::make_impure(),
      vm_def_t::make_args_only_added(),
      vm_def_t::make_args_mult_by_consts(),
      vm_def_t::make_select_merge(),
      vm_def_t::make_linear_transformation(),
      vm_def_t::make_const(5),
      vm_def_t::make_value_alias(5),
      vm_def_t::make_value_alias(6),
      vm_def_t::make_general_pure_function(),
  };
}

inline vm_forest_t vm_forest() {
  return make_basic_forest<version_t{}>(vm_rows());
}

inline int vm_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  if (!ok) {
    ++failed;
    std::printf("valvemind: %s ... FAIL\n", desc);
  } else {
    std::printf("valvemind: %s ... PASS\n", desc);
  }
  return ok ? 0 : 1;
}

inline int run_valvemind() {
  int total = 0;
  int failed = 0;
  const vm_draft_t r = vm_draft_t::make(vm_forest(), vm_seeds());

  // the words of the garden
  vm_fact(r.analysis_of_def[2].op() == vm_op_t::args_mult_by_consts_op &&
              r.analysis_of_def[2].target() == 1,
          "d2 the rise keeps its MUL ( its arg IS its target -- the "
          "parameter rule )",
          total, failed);
  vm_fact(!r.analysis_of_def[6].has_target() &&
              r.analysis_of_def[6].op() == vm_op_t::impure_or_constlike_op,
          "d6 the vault 's echo folds to the DEPENDENT-CONST ( the const's "
          "copy )",
          total, failed);
  vm_fact(!r.analysis_of_def[7].has_target() &&
              r.analysis_of_def[7].op() == vm_op_t::impure_or_constlike_op,
          "d7 the broken echo answers the same terminal word ( the arity "
          "break folds the dependent const )",
          total, failed);
  vm_fact(r.analysis_of_def[8].op() == vm_op_t::general_pure_function_op,
          "d8 the last gate reads the uninit + the meeting : SAGE", total,
          failed);

  // THE VALVES : every second pass prices zero
  {
    vm_draft_t again = r;
    vm_fact(!again.update_operations(),
            "the sweep valve : the second pass prices zero", total, failed);
  }
  {
    vm_draft_t again = r;
    vm_fact(!again.update_operation_oracle(),
            "the oracle valve : the second pass prices zero", total, failed);
  }
  {
    vm_draft_t again = r;
    again.update_all_copy_targets();
    const bool words_same = again.analysis_of_def == r.analysis_of_def;
    vm_fact(words_same, "the copy valve : the settled targets never move",
            total, failed);
  }

  // THE CRITERION : the two faces flash ONE image
  vm_fact(vm_draft_t::make_oracle(vm_forest(), vm_seeds()).analysis_of_def ==
              r.analysis_of_def,
          "the sweep + the oracle flash ONE image of the garden", total,
          failed);

  // the self-fuzz : LCG gardens -- the three valves + the criterion
  {
    uintlen_t checks = 0;
    uintlen_t fails = 0;
    uint64_t state = 12261229ull;
    const auto next = [&state]() noexcept {
      state = state * 6364136223846793005ull + 1442695040888963407ull;
      return state >> 33;
    };
    for (uintlen_t round{}; round < 350; ++round) {
      const uintlen_t n = 3 + uintlen_t(next() % 11);
      std::vector<std::vector<uintlen_t>> rows(n);
      std::vector<vm_def_t> seeds(n);
      for (uintlen_t d = 0; d < n; ++d) {
        const uintlen_t argc = d ? uintlen_t(next() % 4) : uintlen_t{};
        for (uintlen_t a{}; a < argc; ++a)
          rows[size_t(d)].push_back(uintlen_t(next() % d));
        if (!argc) {
          seeds[size_t(d)] = (next() % 2)
                                 ? vm_def_t::make_impure()
                                 : vm_def_t::make_const(1 + next() % 8);
          continue;
        }
        if (argc == 1 && (next() % 4) == 0)
          seeds[size_t(d)] =
              vm_def_t::make_value_alias(uintlen_t(rows[size_t(d)].front()));
        else
          seeds[size_t(d)] =
              vm_def_t::make_def(vm_def_t::invalid_target, vm_op_t(next() % 8));
      }
      const auto args = make_basic_forest<version_t{}>(rows);
      vm_draft_t sweep = vm_draft_t::make(args, seeds);
      const vm_draft_t oracle = vm_draft_t::make_oracle(args, seeds);
      ++checks;
      if (sweep.analysis_of_def != oracle.analysis_of_def) {
        ++fails;
        continue;
      }
      ++checks;
      if (sweep.update_operations() || sweep.update_operation_oracle())
        ++fails;
      ++checks;
      vm_draft_t composite = sweep;
      composite.update_all_copy_targets();
      if (composite.analysis_of_def != sweep.analysis_of_def)
        ++fails;
    }
    std::printf("self-fuzz: %u checks, %u fails\n", unsigned(checks),
                unsigned(fails));
    if (fails)
      ++failed;
  }

  std::printf("valvemind: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}

// the frames : the valves at rest .
inline void vm_pane(const std::string &left, const std::string &right,
                    std::string &out) {
  std::string l = left.substr(0, 48);
  std::string r = right.substr(0, 29);
  while (l.size() < 48)
    l += ' ';
  while (r.size() < 29)
    r += ' ';
  out += "|" + l + "|" + r + "|\n";
}

inline constexpr uintlen_t vm_frames = 12;

inline void tui_valvemind_frame(uintlen_t frame, std::string &out) {
  out.clear();
  frame = frame % vm_frames;
  vm_pane("VALVEMIND -- the fixpoint minds", "the garden:", out);
  vm_pane("the settled words never move", "every valve prices zero", out);
  vm_pane("", "", out);
  const char *valves[9] = {
      "the spring settles", "the conduit settles", "the rise settles",
      "the gate settles",   "the meeting settles", "the vault holds",
      "the echo stays",     "the broken stays",    "the last gate rests"};
  for (uintlen_t i = 0; i < 9; ++i)
    vm_pane(std::string(i == frame % 9 ? "> " : "  ") + valves[i], "", out);
  vm_pane("", "", out);
  vm_pane("sweep valve: 0", "oracle valve: 0", out);
  vm_pane("copy valve: same", "criterion: ONE image", out);
  {
    uintlen_t lines{};
    for (char c : out)
      lines += uintlen_t(c == '\n');
    while (lines < 24) {
      vm_pane("", "", out);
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
run_test_graph_users_tui_lattice_comp_agent_b_usage_valvemind(int argc,
                                                              char **argv) {
  (void)argc;
  (void)argv;
  return run_valvemind();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GUARD_test_graph_users_tui_lattice_comp_agent_b_usage_valvemind_FILE_
