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
// usage_graftbench.hpp -- THE GRAFTING BENCH : the conservatory 's compiler
// of scions . every scion is a copy word ( an alias ) pressed onto a root
// stock ; the bench 's own pass is the copy-target fold -- the whole chain
// flattens so every scion names its stock in ONE hop . a scion bound to two
// stocks takes no stock at all .
#include "../../../../ssa_linear_analysis.hpp"

#ifndef MJZ_GUARD_test_graph_users_tui_wonder_comp_agent_e_usage_graftbench_FILE_
#define MJZ_GUARD_test_graph_users_tui_wonder_comp_agent_e_usage_graftbench_FILE_

namespace mjz::graph_ns::test_ns {

using gb_draft_t = def_linear_analysis_result_t<version_t{}>;
using gb_def_t = gb_draft_t::def_t;
using gb_op_t = gb_def_t::op_flag_e;

// the soil chain : five scions , each pressed on the one below
inline std::vector<std::vector<uintlen_t>> gb_soil_rows() {
  std::vector<std::vector<uintlen_t>> rows(6);
  for (uintlen_t d = 1; d < 6; ++d)
    rows[size_t(d)].push_back(d - 1);
  return rows;
}

inline std::vector<gb_def_t> gb_soil_seeds() {
  std::vector<gb_def_t> seeds(6);
  seeds[0] = gb_def_t::make_impure();
  for (uintlen_t d = 1; d < 6; ++d)
    seeds[size_t(d)] = gb_def_t::make_value_alias(d - 1);
  return seeds;
}

// the two stocks : the third scion bound to both
inline std::vector<std::vector<uintlen_t>> gb_twin_rows() {
  std::vector<std::vector<uintlen_t>> rows(4);
  rows[2] = {0, 1};
  rows[3] = {2};
  return rows;
}

inline std::vector<gb_def_t> gb_twin_seeds() {
  std::vector<gb_def_t> seeds(4);
  seeds[0] = gb_def_t::make_impure();
  seeds[1] = gb_def_t::make_impure();
  seeds[2] = gb_def_t::make_value_alias(0);
  seeds[3] = gb_def_t::make_value_alias(2);
  return seeds;
}

// the wire-crossing chain : the scions pressed through a SUM + MUL wire
inline std::vector<std::vector<uintlen_t>> gb_wire_rows() {
  std::vector<std::vector<uintlen_t>> rows(7);
  for (uintlen_t d = 1; d < 7; ++d)
    rows[size_t(d)].push_back(d - 1);
  return rows;
}

inline std::vector<gb_def_t> gb_wire_seeds() {
  std::vector<gb_def_t> seeds(7);
  seeds[0] = gb_def_t::make_impure();
  seeds[1] =
      gb_def_t::make_def(gb_def_t::invalid_target, gb_op_t::args_only_added_op);
  seeds[2] = gb_def_t::make_def(gb_def_t::invalid_target,
                                gb_op_t::args_mult_by_consts_op);
  seeds[3] = gb_def_t::make_value_alias(2);
  seeds[4] = gb_def_t::make_value_alias(3);
  seeds[5] = gb_def_t::make_value_alias(4);
  seeds[6] =
      gb_def_t::make_def(gb_def_t::invalid_target, gb_op_t::select_merge_op);
  return seeds;
}

inline int gb_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  if (!ok)
    ++failed;
  std::printf("graftbench: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  return ok ? 0 : 1;
}

inline int run_graftbench() {
  int total = 0;
  int failed = 0;

  // the soil chain : every scion names the soil in ONE hop
  {
    const gb_draft_t bench = gb_draft_t::make_copy_targets(
        make_basic_forest<version_t{}>(gb_soil_rows()), gb_soil_seeds());
    bool flat = true;
    for (uintlen_t d = 1; d < 6; ++d) {
      flat = flat && bench.analysis_of_def[size_t(d)].target() == 0 &&
             bench.get_def_alias(d) == 0 &&
             !bench.analysis_of_def[size_t(0)].is_alias();
    }
    gb_fact(flat,
            "the soil chain flattens : every scion names the soil in "
            "ONE hop",
            total, failed);
    bool hunt = true;
    for (uintlen_t d = 1; d < 6; ++d)
      hunt = hunt && !bench
                          .analysis_of_def[size_t(
                              bench.analysis_of_def[size_t(d)].target())]
                          .is_alias();
    gb_fact(hunt,
            "no scion points at another scion ( the chain is flat , no "
            "two-hop hunt )",
            total, failed);
    bool depths = true;
    for (uintlen_t d = 0; d < 6; ++d)
      depths = depths && bench.dominance_depth()[size_t(d)] == d + 1;
    gb_fact(depths, "the chain descends : depth 1..6 , one step a scion", total,
            failed);
    gb_fact(bench.total_nonconst_count == 6,
            "the whole bench is nonconst ( 6 scions + the soil )", total,
            failed);
  }

  // the chain onto a const stock : every scion answers the dependent-const
  {
    std::vector<gb_def_t> seeds = gb_soil_seeds();
    seeds[0] = gb_def_t::make_const(9);
    const gb_draft_t bench = gb_draft_t::make_copy_targets(
        make_basic_forest<version_t{}>(gb_soil_rows()), seeds);
    bool dead = true;
    for (uintlen_t d = 1; d < 6; ++d)
      dead = dead && bench.analysis_of_def[size_t(d)].is_dependent_const() &&
             !bench.analysis_of_def[size_t(d)].has_target() &&
             bench.dominance_depth()[size_t(d)] == 0 &&
             bench.get_def_alias(d) == d;
    gb_fact(dead,
            "grafting onto a const stock ( no soil ) : every scion "
            "answers the dependent-const word , depth 0",
            total, failed);
    gb_fact(!bench.total_nonconst_count,
            "a const stock keeps the whole bench const", total, failed);
  }

  // the two stocks : a scion bound to two stocks takes no stock at all
  {
    const gb_draft_t bench = gb_draft_t::make_copy_targets(
        make_basic_forest<version_t{}>(gb_twin_rows()), gb_twin_seeds());
    gb_fact(bench.analysis_of_def[2].is_uninitialized() &&
                !bench.analysis_of_def[2].is_alias(),
            "the scion bound to TWO stocks answers UNINIT ( no stock at all )",
            total, failed);
    gb_fact(bench.analysis_of_def[3].is_alias() &&
                bench.analysis_of_def[3].target() == 2 &&
                bench.get_def_alias(3) == 2,
            "the scion above the dead graft keeps the dead scion as its "
            "stock",
            total, failed);
  }

  // the wire-crossing chain : the scions flatten onto the WIRE
  {
    const auto args = make_basic_forest<version_t{}>(gb_wire_rows());
    const gb_draft_t r = gb_draft_t::make(args, gb_wire_seeds());
    bool onto_wire = true;
    for (uintlen_t d = 3; d < 6; ++d)
      onto_wire = onto_wire && r.analysis_of_def[size_t(d)].is_alias() &&
                  r.analysis_of_def[size_t(d)].target() == 2 &&
                  r.get_def_alias(d) == 2;
    gb_fact(onto_wire,
            "the scions past the wires flatten onto the WIRE "
            "( one hop to d2 )",
            total, failed);
    gb_fact(r.analysis_of_def[1].op() == gb_op_t::args_only_added_op &&
                r.analysis_of_def[2].op() == gb_op_t::args_mult_by_consts_op,
            "the SUM + MUL wires keep their own words through the pass", total,
            failed);
    gb_fact(r.analysis_of_def[6].op() == gb_op_t::select_merge_op,
            "the SEL crown above the graft wires keeps its word ( the graft "
            "wire is the join identity )",
            total, failed);
    gb_draft_t staged = gb_draft_t::make_copy_targets(args, gb_wire_seeds());
    const uintlen_t sweep_count = staged.update_operations();
    gb_draft_t oracle_copy =
        gb_draft_t::make_copy_targets(args, gb_wire_seeds());
    const uintlen_t oracle_count = oracle_copy.update_operation_oracle();
    gb_fact(sweep_count == oracle_count && sweep_count == 0,
            "the count : nothing re-dyed on the bench ( both faces agree "
            "on zero )",
            total, failed);
    gb_fact(gb_draft_t::make_oracle(args, gb_wire_seeds()).analysis_of_def ==
                r.analysis_of_def,
            "the criterion : the sweep and the oracle graft ONE bench", total,
            failed);
    gb_draft_t again = r;
    gb_fact(!again.update_operations() && !again.update_operation_oracle(),
            "the valves : a second pass over the bench moves nothing", total,
            failed);
    gb_fact(r.total_nonconst_count == 7,
            "the wire bench is wholly nonconst ( 7 words )", total, failed);
  }

  // the self-fuzz : LCG benches , the compression laws + the criterion
  {
    uintlen_t checks = 0;
    uintlen_t fails = 0;
    uint64_t state = 555333111ull;
    const auto next = [&state]() noexcept {
      state = state * 6364136223846793005ull + 1442695040888963407ull;
      return state >> 33;
    };
    for (uintlen_t round{}; round < 400; ++round) {
      const uintlen_t n = 4 + uintlen_t(next() % 12);
      std::vector<std::vector<uintlen_t>> rows(n);
      std::vector<gb_def_t> seeds(n);
      seeds[0] = gb_def_t::make_impure();
      for (uintlen_t d = 1; d < n; ++d) {
        const uintlen_t argc = uintlen_t(next() % 3) + 1;
        for (uintlen_t a{}; a < argc; ++a)
          rows[size_t(d)].push_back(uintlen_t(next() % d));
        if (next() % 2)
          seeds[size_t(d)] = gb_def_t::make_value_alias(uintlen_t(next() % d));
        else
          seeds[size_t(d)] =
              gb_def_t::make_def(gb_def_t::invalid_target, gb_op_t(next() % 8));
      }
      const auto args = make_basic_forest<version_t{}>(rows);
      gb_draft_t sweep = gb_draft_t::make(args, seeds);
      const gb_draft_t oracle = gb_draft_t::make_oracle(args, seeds);
      ++checks;
      if (sweep.analysis_of_def != oracle.analysis_of_def)
        ++fails;
      ++checks;
      if (sweep.update_operations())
        ++fails;
      for (uintlen_t d = 0; d < n; ++d) {
        uintlen_t x = d;
        for (uintlen_t guard{}; guard <= n; ++guard) {
          if (!sweep.analysis_of_def[size_t(x)].is_alias())
            break;
          x = sweep.analysis_of_def[size_t(x)].target();
        }
        ++checks;
        if (sweep.get_def_alias(d) != x)
          ++fails;
        ++checks;
        if (sweep.analysis_of_def[size_t(d)].is_alias() &&
            sweep
                .analysis_of_def[size_t(
                    sweep.analysis_of_def[size_t(d)].target())]
                .is_alias())
          ++fails;
      }
    }
    std::printf("self-fuzz: %u checks, %u fails\n", unsigned(checks),
                unsigned(fails));
    if (fails)
      ++failed;
  }

  std::printf("graftbench: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}

// the frames : the bench pressing the chain flat scion by scion
inline void gb_pane(const std::string &left, const std::string &right,
                    std::string &out) {
  std::string l = left.substr(0, 48);
  std::string r = right.substr(0, 29);
  while (l.size() < 48)
    l += ' ';
  while (r.size() < 29)
    r += ' ';
  out += "|" + l + "|" + r + "|\n";
}

inline constexpr uintlen_t gb_frames = 12;

inline void tui_graftbench_frame(uintlen_t frame, std::string &out) {
  out.clear();
  frame = frame % gb_frames;
  const bool pressed = frame >= 6;
  const uintlen_t spot = frame % 6;
  gb_draft_t bench;
  if (pressed)
    bench = gb_draft_t::make_copy_targets(
        make_basic_forest<version_t{}>(gb_soil_rows()), gb_soil_seeds());
  else {
    bench = gb_draft_t::make_copy_targets(
        make_basic_forest<version_t{}>(gb_soil_rows()), gb_soil_seeds());
    // the raw bench : the scion chain as seeded
    for (uintlen_t d = 1; d < 6; ++d)
      bench.analysis_of_def[size_t(d)] = gb_def_t::make_value_alias(d - 1);
  }
  gb_pane("THE GRAFTING BENCH -- the scion compiler",
          "round: " + std::string(pressed ? "pressed flat" : "raw chain"), out);
  gb_pane("copy words flatten onto root stocks", "get_def_alias", out);
  gb_pane("", "", out);
  for (uintlen_t d = 0; d < 10; ++d) {
    char left[64];
    char right[48];
    if (d < 6) {
      std::snprintf(left, sizeof(left), "%s%02u %s", d == spot ? ">" : " ",
                    unsigned(d), d == 0 ? "the soil" : "a scion");
      std::snprintf(right, sizeof(right), "stock %llu depth %u",
                    (unsigned long long)bench.get_def_alias(d),
                    unsigned(bench.dominance_depth()[size_t(d)]));
    } else {
      std::snprintf(left, sizeof(left), "  %02u %s", unsigned(d),
                    d == 6   ? "the bench presses"
                    : d == 7 ? "the wire pass ( count 0 )"
                    : d == 8 ? "criterion: sweep == oracle"
                             : "valve: second pass moves 0");
      std::snprintf(right, sizeof(right), "%s",
                    d == 6   ? "one hop to stock"
                    : d == 7 ? "graft wire = identity"
                    : d == 8 ? "ONE bench"
                             : "idempotent");
    }
    gb_pane(left, right, out);
  }
  gb_pane("", "", out);
  gb_pane("two stocks -> UNINIT ( no stock )", "dead graft kept", out);
  gb_pane("const stock -> dependent-const", "whole bench const", out);
  {
    uintlen_t lines{};
    for (char c : out)
      lines += uintlen_t(c == '\n');
    while (lines < 24) {
      gb_pane("", "", out);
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
run_test_graph_users_tui_wonder_comp_agent_e_usage_graftbench(int argc,
                                                              char **argv) {
  (void)argc;
  (void)argv;
  return run_graftbench();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GUARD_test_graph_users_tui_wonder_comp_agent_e_usage_graftbench_FILE_
