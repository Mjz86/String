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
// usage_wellsdeep.hpp -- PROJECT 7 : the deep wells . the depth-only
// ruling ( 0c26adc ) : the struct answers DEPTH -- the idoms r the
// target selection 's own internals -- and the diver re-derives them
// over the PUBLIC kernel ( calculate_dominators_from_entries with the
// impure-only entry set + calculate_depth_given_immediate_dominators )
// , the derived depths must equal the struct 's own depth section .
#include "../../../../ssa_linear_analysis.hpp"

#ifndef MJZ_GUARD_test_graph_users_tui_lattice_comp_agent_c_usage_wellsdeep_FILE_
#define MJZ_GUARD_test_graph_users_tui_lattice_comp_agent_c_usage_wellsdeep_FILE_

namespace mjz::graph_ns::test_ns {

using wd_draft_t = def_linear_analysis_result_t<version_t{}>;
using wd_def_t = wd_draft_t::def_t;
using wd_op_t = wd_def_t::op_flag_e;
using wd_forest_t = traversal_result_t<version_t{}>;

// the well field : two impure wells + the deep chains + the junction .
inline std::vector<std::vector<uintlen_t>> wd_rows() {
  return {{},         // d0 the north well ( impure )
          {},         // d1 the south well ( impure )
          {0},        // d2 the north chain 1
          {2},        // d3 the north chain 2
          {3},        // d4 the north deep
          {1},        // d5 the south chain
          {5},        // d6 the south deep
          {0, 1},     // d7 the junction ( both wells )
          {7, 4, 6}}; // d8 the confluence
}

inline std::vector<wd_def_t> wd_seeds() {
  return {
      wd_def_t::make_impure(),
      wd_def_t::make_impure(),
      wd_def_t::make_args_only_added(),
      wd_def_t::make_args_mult_by_consts(),
      wd_def_t::make_linear_transformation(),
      wd_def_t::make_select_merge(),
      wd_def_t::make_polynomial(),
      wd_def_t::make_args_only_added(),
      wd_def_t::make_general_pure_function(),
  };
}

inline wd_forest_t wd_forest() {
  return make_basic_forest<version_t{}>(wd_rows());
}

inline wd_draft_t wd_dive() {
  return wd_draft_t::make(wd_forest(), wd_seeds());
}

// the re-derivation : the idoms over the PUBLIC kernel ( the impure
// entry set = d0 + d1 ) .
inline std::vector<uintlen_t> wd_idoms_of_(const wd_draft_t &r) noexcept {
  const auto inv = r.imidiate_dependancies_of_def.make_inv();
  return calculate_dominators_from_entries<version_t{}>(
      inv.node_index_range() | std::views::filter([&r](uintlen_t def) noexcept {
        return r.analysis_of_def[def].is_impure();
      }),
      inv);
}

inline int wd_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  if (!ok) {
    ++failed;
    std::printf("wellsdeep: %s ... FAIL\n", desc);
  } else {
    std::printf("wellsdeep: %s ... PASS\n", desc);
  }
  return ok ? 0 : 1;
}

inline int run_wellsdeep() {
  int total = 0;
  int failed = 0;
  const wd_draft_t r = wd_dive();
  const std::vector<uintlen_t> idoms = wd_idoms_of_(r);

  // the derived idoms : the wells root their own chains + the junction
  wd_fact(idoms[0] == 0 && idoms[1] == 1,
          "the wells r their own idoms ( the roots )", total, failed);
  wd_fact(idoms[2] == 0 && idoms[5] == 1,
          "each chain 's first link kneels to its own well", total, failed);
  wd_fact(idoms[7] == 7,
          "the junction is its OWN idom ( the two-well meet -- the virtual "
          "root 's child , the invalid target )",
          total, failed);
  wd_fact(idoms[8] == 8,
          "the confluence is its OWN idom too ( the three-way meet )", total,
          failed);

  // THE DEPTH SECTION vs THE KERNEL 'S OWN DEPTH PASS : re-derive the
  // depths over the public kernel + compare with the struct 's own
  {
    const uintlen_t sz = 9;
    std::vector<uintlen_t> depth(sz, 0);
    wd_draft_t probe = wd_draft_t::make_copy_targets(wd_forest(), wd_seeds());
    std::vector<uintlen_t> staged_idoms = wd_idoms_of_(probe);
    calculate_depth_given_immediate_dominators<version_t{}>(
        std::span<uintlen_t>(depth), std::span<const uintlen_t>(staged_idoms));
    bool agree = true;
    for (uintlen_t d = 0; d < sz; ++d)
      agree = agree && depth[size_t(d)] == probe.dominance_depth()[size_t(d)];
    wd_fact(agree,
            "the derived depths == the struct 's own depth section ( the "
            "0c26adc discipline )",
            total, failed);
    wd_fact(probe.dominance_depth()[8] == 1 && probe.dominance_depth()[4] == 4,
            "the confluence sits at depth 1 ( the virtual root's child ) "
            "the north deep at 4",
            total, failed);
    wd_fact(probe.dominance_max_depth == 4,
            "the field 's max depth is 4 ( the north chain )", total, failed);
  }

  // the words : the confluence joins every chain 's closure
  wd_fact(r.analysis_of_def[8].op() == wd_op_t::general_pure_function_op &&
              !r.analysis_of_def[8].has_target(),
          "the confluence keeps its SAGE seed ( the virtual-root word , no "
          "target )",
          total, failed);
  wd_fact(r.analysis_of_def[4].op() == wd_op_t::linear_transformation_op,
          "the north deep keeps LIN ( SUM x MUL x LIN )", total, failed);
  wd_fact(r.analysis_of_def[6].op() == wd_op_t::mul_by_nonconst_op &&
              r.analysis_of_def[6].target() == 5,
          "the south deep keeps its POLY ( its arg IS its target )", total,
          failed);

  // the criterion + the valve
  wd_fact(wd_draft_t::make_oracle(wd_forest(), wd_seeds()).analysis_of_def ==
              r.analysis_of_def,
          "the sweep + the oracle flash ONE image of the field", total, failed);
  {
    wd_draft_t again = r;
    wd_fact(!again.update_operations() && !again.update_operation_oracle(),
            "the settled field : both valves price zero", total, failed);
  }

  // the self-fuzz : LCG fields -- the derived depths == the struct 's
  // own + the criterion on every draw
  {
    uintlen_t checks = 0;
    uintlen_t fails = 0;
    uint64_t state = 12261231ull;
    const auto next = [&state]() noexcept {
      state = state * 6364136223846793005ull + 1442695040888963407ull;
      return state >> 33;
    };
    for (uintlen_t round{}; round < 300; ++round) {
      const uintlen_t n = 3 + uintlen_t(next() % 12);
      std::vector<std::vector<uintlen_t>> rows(n);
      std::vector<wd_def_t> seeds(n);
      for (uintlen_t d = 0; d < n; ++d) {
        const uintlen_t argc = d ? uintlen_t(next() % 4) : uintlen_t{};
        for (uintlen_t a{}; a < argc; ++a)
          rows[size_t(d)].push_back(uintlen_t(next() % d));
        seeds[size_t(d)] = d ? wd_def_t::make_def(wd_def_t::invalid_target,
                                                  wd_op_t(next() % 8))
                             : wd_def_t::make_impure();
      }
      const auto args = make_basic_forest<version_t{}>(rows);
      wd_draft_t sweep = wd_draft_t::make(args, seeds);
      const wd_draft_t oracle = wd_draft_t::make_oracle(args, seeds);
      ++checks;
      if (sweep.analysis_of_def != oracle.analysis_of_def) {
        ++fails;
        continue;
      }
      const std::vector<uintlen_t> derived = wd_idoms_of_(sweep);
      std::vector<uintlen_t> depth(n, 0);
      calculate_depth_given_immediate_dominators<version_t{}>(
          std::span<uintlen_t>(depth), std::span<const uintlen_t>(derived));
      bool agree = true;
      for (uintlen_t d = 0; d < n; ++d)
        agree = agree && depth[size_t(d)] == sweep.dominance_depth()[size_t(d)];
      ++checks;
      if (!agree)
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

  std::printf("wellsdeep: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}

// the frames : the field 's wells + chains .
inline void wd_pane(const std::string &left, const std::string &right,
                    std::string &out) {
  std::string l = left.substr(0, 48);
  std::string r = right.substr(0, 29);
  while (l.size() < 48)
    l += ' ';
  while (r.size() < 29)
    r += ' ';
  out += "|" + l + "|" + r + "|\n";
}

inline constexpr uintlen_t wd_frames = 12;

inline void tui_wellsdeep_frame(uintlen_t frame, std::string &out) {
  out.clear();
  frame = frame % wd_frames;
  const wd_draft_t r = wd_dive();
  wd_pane("WELLSDEEP -- the depth divers", "the field:", out);
  wd_pane("the idoms re-derive publicly", "the depths agree", out);
  wd_pane("", "", out);
  const char *names[9] = {"d0 north well", "d1 south well", "d2 north 1",
                          "d3 north 2",    "d4 north deep", "d5 south 1",
                          "d6 south deep", "d7 junction",   "d8 confluence"};
  for (uintlen_t d = 0; d < 9; ++d) {
    char left[64];
    char right[48];
    std::snprintf(left, sizeof(left), "%s%s", d == frame % 9 ? "> " : "  ",
                  names[d]);
    std::snprintf(right, sizeof(right), "depth %u word %u",
                  unsigned(r.dominance_depth()[size_t(d)]),
                  unsigned(r.analysis_of_def[size_t(d)].op()));
    wd_pane(left, right, out);
  }
  wd_pane("", "", out);
  wd_pane("the derived == the own", "0c26adc discipline", out);
  wd_pane("criterion: ONE image", "valve: zero", out);
  {
    uintlen_t lines{};
    for (char c : out)
      lines += uintlen_t(c == '\n');
    while (lines < 24) {
      wd_pane("", "", out);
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
run_test_graph_users_tui_lattice_comp_agent_c_usage_wellsdeep(int argc,
                                                              char **argv) {
  (void)argc;
  (void)argv;
  return run_wellsdeep();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GUARD_test_graph_users_tui_lattice_comp_agent_c_usage_wellsdeep_FILE_
