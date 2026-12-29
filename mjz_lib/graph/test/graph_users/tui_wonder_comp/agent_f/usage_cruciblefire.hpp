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
// usage_cruciblefire.hpp -- PROJECT 1 : THE ALLOY CRUCIBLE . the charge
// list is a def-use DAG ( every charge melts the charges beneath it ) and
// the star lattice folds every charge 's word : the running join of the
// bands beneath the floor -- the assay grades the melt BRASS / BELL / TOOL
// / POUR / MELD / WILD / BLACK , the fire + the pig + the void charges
// block the bands , and the criterion make ( ) == make_oracle ( ) is the
// assay 's own hallmark on every draw .
#include "../../../../ssa_linear_analysis.hpp"

#ifndef MJZ_GUARD_test_graph_users_tui_wonder_comp_agent_f_usage_cruciblefire_FILE_
#define MJZ_GUARD_test_graph_users_tui_wonder_comp_agent_f_usage_cruciblefire_FILE_

namespace mjz::graph_ns::test_ns {

using cf_draft_t = def_linear_analysis_result_t<version_t{}>;
using cf_def_t = cf_draft_t::def_t;
using cf_op_t = cf_def_t::op_flag_e;
using cf_forest_t = traversal_result_t<version_t{}>;

inline constexpr uintlen_t cf_charges = 12;

// the charge list : c00 the fire , then the charges , the pig , the cold
// mix , the void charge , the skim .
inline std::vector<std::vector<uintlen_t>> cf_rows() {
  return {{},     // c00 the fire ( impure )
          {0},    // c01 the first charge ( reads only the fire )
          {0, 1}, // c02 ( the fire + c01 )
          {1, 2}, // c03 ( c01 + c02 )
          {1},    // c04 the pure pour ( a copy of c01 )
          {},     // c05 the pig iron ( a const , never in the flame )
          {5},    // c06 the cold mix ( only the pig )
          {3},    // c07 the wild charge ( reads c03 )
          {2, 7}, // c08 the void charge ( the barrier )
          {2, 7}, // c09 ( reads c02 + c07 )
          {8},    // c10 ( reads the void charge )
          {0}};   // c11 the skim ( reads only the fire )
}

inline std::vector<cf_def_t> cf_seeds() {
  std::vector<cf_def_t> seeds(cf_charges);
  seeds[0] = cf_def_t::make_impure();
  seeds[1] =
      cf_def_t::make_def(cf_def_t::invalid_target, cf_op_t::args_only_added_op);
  seeds[2] = cf_def_t::make_def(cf_def_t::invalid_target,
                                cf_op_t::args_mult_by_consts_op);
  seeds[3] =
      cf_def_t::make_def(cf_def_t::invalid_target, cf_op_t::select_merge_op);
  seeds[4] = cf_def_t::make_value_alias(1);
  seeds[5] = cf_def_t::make_const(7);
  seeds[6] =
      cf_def_t::make_def(cf_def_t::invalid_target, cf_op_t::args_only_added_op);
  seeds[7] =
      cf_def_t::make_def(cf_def_t::invalid_target, cf_op_t::mul_by_nonconst_op);
  seeds[8] = cf_def_t::make_uninitialized();
  seeds[9] = cf_def_t::make_def(cf_def_t::invalid_target,
                                cf_op_t::linear_transformation_op);
  seeds[10] =
      cf_def_t::make_def(cf_def_t::invalid_target, cf_op_t::args_only_added_op);
  seeds[11] =
      cf_def_t::make_def(cf_def_t::invalid_target, cf_op_t::args_only_added_op);
  return seeds;
}

inline cf_forest_t cf_forest() {
  return make_basic_forest<version_t{}>(cf_rows());
}

inline cf_draft_t cf_melt() {
  return cf_draft_t::make(cf_forest(), cf_seeds());
}

// the assay 's grade names for the lattice words .
inline const char *cf_grade(uintlen_t op) noexcept {
  switch (op) {
  case uintlen_t(cf_op_t::impure_or_constlike_op):
    return "FIRE";
  case uintlen_t(cf_op_t::args_only_added_op):
    return "BRASS";
  case uintlen_t(cf_op_t::args_mult_by_consts_op):
    return "BELL";
  case uintlen_t(cf_op_t::linear_transformation_op):
    return "TOOL";
  case uintlen_t(cf_op_t::value_alias_op):
    return "POUR";
  case uintlen_t(cf_op_t::select_merge_op):
    return "MELD";
  case uintlen_t(cf_op_t::mul_by_nonconst_op):
    return "WILD";
  default:
    return "BLACK";
  }
}

// the independent brute : a naive fixpoint iterate over the staged
// copy-target state -- for every live charge , join the whole closure
// below its floor , repeat until the melt stills . no levels , no packed
// lattices , no worklist ordering -- just the closure , over and over .
inline std::vector<cf_def_t> cf_brute_words(const cf_draft_t &staged) noexcept {
  const uintlen_t n = staged.imidiate_dependancies_of_def.node_count();
  const auto depth = staged.dominance_depth();
  std::vector<cf_def_t> words = staged.analysis_of_def;
  bool again = true;
  while (again) {
    again = false;
    for (uintlen_t d{}; d < n; ++d) {
      const cf_def_t cur = words[size_t(d)];
      if (cur.is_unreducible_or_alias())
        continue;
      const uintlen_t floor_ =
          cur.has_target() ? depth[size_t(cur.target())] : uintlen_t();
      std::vector<uintlen_t> stack{d};
      std::vector<uint8_t> seen(n, uint8_t());
      seen[size_t(d)] = 1;
      cf_op_t acc = cur.op();
      while (!stack.empty()) {
        const uintlen_t x = stack.back();
        stack.pop_back();
        if (x != d && x != cur.target() && !words[size_t(x)].is_unreducible())
          acc = cf_def_t::join_op(acc, words[size_t(x)].op());
        for (uintlen_t dep :
             staged.imidiate_dependancies_of_def.get_row_of(x)) {
          if (seen[size_t(dep)] || words[size_t(dep)].is_unreducible() ||
              depth[size_t(dep)] <= floor_)
            continue;
          seen[size_t(dep)] = 1;
          stack.push_back(dep);
        }
      }
      cf_def_t next = cur;
      next.set_op(acc);
      if (!(next == words[size_t(d)])) {
        words[size_t(d)] = next;
        again = true;
      }
    }
  }
  return words;
}

inline int cf_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  if (!ok) {
    ++failed;
    std::printf("cruciblefire: %s ... FAIL\n", desc);
  } else {
    std::printf("cruciblefire: %s ... PASS\n", desc);
  }
  return ok ? 0 : 1;
}

inline int run_cruciblefire() {
  int total = 0;
  int failed = 0;
  const cf_draft_t r = cf_melt();

  // the flame + the barriers : the fire keeps the lowest seat , the pig
  // iron + the cold mix stay out of the flame ( depth 0 ) , the void
  // charge answers the uninitialized barrier .
  cf_fact(r.analysis_of_def[0].op() == cf_op_t::impure_or_constlike_op &&
              r.dominance_depth()[0] == 1,
          "c00 the fire keeps the lowest word + the depth-1 seat", total,
          failed);
  cf_fact(r.analysis_of_def[5].is_const() && r.dominance_depth()[5] == 0,
          "c05 the pig iron stays a const the flame never visits", total,
          failed);
  cf_fact(r.analysis_of_def[6].is_dependent_const() &&
              r.dominance_depth()[6] == 0,
          "c06 the cold mix ( only the pig ) freezes to a dependent const",
          total, failed);
  cf_fact(r.analysis_of_def[8].is_uninitialized(),
          "c08 the void charge answers the uninitialized barrier", total,
          failed);

  // the fold : the bands join through the live charges only .
  cf_fact(r.analysis_of_def[1].op() == cf_op_t::args_only_added_op,
          "c01 the first charge keeps BRASS ( the fire blocks the band )",
          total, failed);
  cf_fact(r.analysis_of_def[2].op() == cf_op_t::linear_transformation_op,
          "c02 BELL folds the BRASS band beneath into TOOL", total, failed);
  cf_fact(r.analysis_of_def[3].op() == cf_op_t::general_pure_function_op,
          "c03 the MELD seed folds to BLACK ( the join of BRASS + TOOL )",
          total, failed);
  cf_fact(r.analysis_of_def[4].is_alias() && r.analysis_of_def[4].target() == 1,
          "c04 the pure pour stays the copy of c01 ( POUR , target 1 )", total,
          failed);
  cf_fact(r.analysis_of_def[7].op() == cf_op_t::mul_by_nonconst_op,
          "c07 the WILD charge keeps its word ( its own floor blocks the "
          "band -- the depth gate )",
          total, failed);
  cf_fact(r.analysis_of_def[9].op() == cf_op_t::general_pure_function_op,
          "c09 the TOOL seed folds to BLACK ( the closure through TOOL + "
          "WILD )",
          total, failed);
  cf_fact(r.analysis_of_def[10].op() == cf_op_t::args_only_added_op,
          "c10 keeps BRASS ( the void barrier blocks the band through c08 )",
          total, failed);
  cf_fact(r.analysis_of_def[11].op() == cf_op_t::args_only_added_op,
          "c11 the skim keeps BRASS ( the fire blocks its band )", total,
          failed);

  // the depths : the fire at 1 , the wide weave at 2 , the deep seats
  // ( the pour + the wild + the void + the c10 ) at 3 .
  cf_fact(r.dominance_max_depth == 3,
          "the crucible 's deepest charge seat is depth 3", total, failed);
  cf_fact(r.total_nonconst_count == 10,
          "the melt counts 10 live charges ( the pig + the cold mix stay "
          "constlike )",
          total, failed);

  // the criterion + the count + the valves : the sweep , the oracle + the
  // brute agree on ONE image of the melt .
  cf_fact(cf_draft_t::make_oracle(cf_forest(), cf_seeds()).analysis_of_def ==
              r.analysis_of_def,
          "the criterion : make ( ) == make_oracle ( ) on the crucible", total,
          failed);
  cf_fact(cf_brute_words(cf_draft_t::make_copy_targets(
              cf_forest(), cf_seeds())) == r.analysis_of_def,
          "the brute : the naive closure fixpoint stills at the same melt",
          total, failed);
  {
    cf_draft_t staged = cf_draft_t::make_copy_targets(cf_forest(), cf_seeds());
    const std::vector<cf_def_t> pre = staged.analysis_of_def;
    const uintlen_t sc = staged.update_operations();
    cf_draft_t oracle_copy =
        cf_draft_t::make_copy_targets(cf_forest(), cf_seeds());
    const uintlen_t oc = oracle_copy.update_operation_oracle();
    uintlen_t diff{};
    for (uintlen_t d = 0; d < cf_charges; ++d)
      diff += uintlen_t(staged.analysis_of_def[size_t(d)] != pre[size_t(d)]);
    cf_fact(sc == oc && sc == diff && sc == 3,
            "the count : sweep == oracle == 3 re-graded words ( c02 + c03 + "
            "c09 )",
            total, failed);
  }
  {
    cf_draft_t again = r;
    cf_fact(!again.update_operations() && !again.update_operation_oracle(),
            "the valves : a second sweep over the stilled melt moves "
            "nothing",
            total, failed);
  }

  // the self-fuzz : LCG crucibles -- random charge DAGs , the criterion +
  // the brute + the count + the valves on every draw .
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
      std::vector<cf_def_t> seeds(n);
      for (uintlen_t d = 0; d < n; ++d) {
        const uintlen_t argc = d ? uintlen_t(next() % 3) + 1 : uintlen_t{};
        for (uintlen_t a{}; a < argc; ++a)
          rows[size_t(d)].push_back(uintlen_t(next() % d));
        const uintlen_t roll = uintlen_t(next() % 16);
        if (!d)
          seeds[size_t(d)] = cf_def_t::make_impure();
        else if (roll < 10)
          seeds[size_t(d)] =
              cf_def_t::make_def(cf_def_t::invalid_target, cf_op_t(roll % 8));
        else if (roll < 13 && !rows[size_t(d)].empty())
          seeds[size_t(d)] =
              cf_def_t::make_value_alias(rows[size_t(d)].front());
        else if (roll < 14)
          seeds[size_t(d)] = cf_def_t::make_const(1 + uintlen_t(next() % 7));
        else
          seeds[size_t(d)] = cf_def_t::make_uninitialized();
      }
      const auto args = make_basic_forest<version_t{}>(rows);
      cf_draft_t sweep = cf_draft_t::make(args, seeds);
      const cf_draft_t oracle = cf_draft_t::make_oracle(args, seeds);
      ++checks;
      if (sweep.analysis_of_def != oracle.analysis_of_def) {
        ++fails;
        continue;
      }
      ++checks;
      if (cf_brute_words(cf_draft_t::make_copy_targets(args, seeds)) !=
          sweep.analysis_of_def)
        ++fails;
      cf_draft_t staged = cf_draft_t::make_copy_targets(args, seeds);
      const std::vector<cf_def_t> pre = staged.analysis_of_def;
      const uintlen_t sc = staged.update_operations();
      cf_draft_t oracle_copy = cf_draft_t::make_copy_targets(args, seeds);
      const uintlen_t oc = oracle_copy.update_operation_oracle();
      uintlen_t diff{};
      for (uintlen_t d = 0; d < n; ++d)
        diff += uintlen_t(staged.analysis_of_def[size_t(d)] != pre[size_t(d)]);
      ++checks;
      if (sc != oc || sc != diff)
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

  std::printf("cruciblefire: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}

// the frames : the crucible 's twelve-hour melt -- the charge floor , the
// heat gauge , the pour , the hallmark .
inline void cf_pane(const std::string &left, const std::string &right,
                    std::string &out) {
  std::string l = left.substr(0, 48);
  std::string r = right.substr(0, 29);
  while (l.size() < 48)
    l += ' ';
  while (r.size() < 29)
    r += ' ';
  out += "|" + l + "|" + r + "|\n";
}

inline constexpr uintlen_t cf_frames = 12;

inline void tui_cruciblefire_frame(uintlen_t frame, std::string &out) {
  out.clear();
  frame = frame % cf_frames;
  const cf_draft_t r = cf_melt();
  const uintlen_t heat = 600 + frame * 55;
  char buf[64];

  cf_pane("CRUCIBLEFIRE -- the alloy crucible", "the melt clock", out);
  std::snprintf(buf, sizeof(buf), "T+%02u:00  heat %u C", unsigned(frame),
                unsigned(heat));
  cf_pane("the charge floor: 12 charges", buf, out);

  for (uintlen_t d = 0; d < cf_charges; ++d) {
    const uintlen_t depth = r.dominance_depth()[size_t(d)];
    const uintlen_t op = uintlen_t(r.analysis_of_def[size_t(d)].op());
    const bool molten = depth && frame >= depth + 1;
    char left[64];
    char right[48];
    std::snprintf(left, sizeof(left), "%sc%02u %-5s %s",
                  d == frame % 12 ? ">" : " ", unsigned(d), cf_grade(op),
                  !depth   ? "frozen"
                  : molten ? "molten"
                           : "solid ");
    std::snprintf(right, sizeof(right), "d%u word %u %s", unsigned(depth),
                  unsigned(op),
                  !depth   ? "cold"
                  : molten ? "oozing"
                           : "waiting");
    cf_pane(left, right, out);
  }

  cf_pane("", "", out);
  {
    std::string gauge = "heat [";
    for (uintlen_t i{}; i < 16; ++i)
      gauge += i <= frame * 16 / 11 ? '#' : '.';
    gauge += ']';
    cf_pane(gauge, "fire: the flux", out);
  }
  {
    std::string pour = "pour [";
    for (uintlen_t i{}; i < 16; ++i)
      pour += frame >= 10 ? '#' : '.';
    pour += ']';
    cf_pane(pour, frame >= 10 ? "POURING" : "holding", out);
  }
  cf_pane("graded: 3 words re-melted", "valves: 0 moves", out);
  cf_pane("criterion: sweep == oracle", "brute: same melt", out);
  cf_pane("barriers: fire + pig + void", "count: 3 == 3 == 3", out);
  cf_pane("the hallmark: press [ENTER]", "assay: PASS", out);

  {
    uintlen_t lines{};
    for (char c : out)
      lines += uintlen_t(c == '\n');
    while (lines < 24) {
      cf_pane("", "", out);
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
run_test_graph_users_tui_wonder_comp_agent_f_usage_cruciblefire(int argc,
                                                                char **argv) {
  (void)argc;
  (void)argv;
  return run_cruciblefire();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GUARD_test_graph_users_tui_wonder_comp_agent_f_usage_cruciblefire_FILE_
