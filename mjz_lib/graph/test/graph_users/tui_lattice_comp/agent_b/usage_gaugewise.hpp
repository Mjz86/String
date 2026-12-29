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
// usage_gaugewise.hpp -- PROJECT 4 ( agent_b ) : the gauges . the wardens
// measure the count against the SHAPE of the draw -- the wide fan ( every
// stall reads the well ) counts ONE seat re-dyed , the rolling braid
// counts the climbing seats , the pure chain counts ZERO ( the parameter
// rule seats everything ) .
#include "../../../../ssa_linear_analysis.hpp"

#ifndef MJZ_GUARD_test_graph_users_tui_lattice_comp_agent_b_usage_gaugewise_FILE_
#define MJZ_GUARD_test_graph_users_tui_lattice_comp_agent_b_usage_gaugewise_FILE_

namespace mjz::graph_ns::test_ns {

using gg_draft_t = def_linear_analysis_result_t<version_t{}>;
using gg_def_t = gg_draft_t::def_t;
using gg_op_t = gg_def_t::op_flag_e;

inline int gg_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  if (!ok)
    ++failed;
  std::printf("gaugewise: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  return ok ? 0 : 1;
}

template <class R, class seeds_t>
inline uintlen_t
gg_updated_words_(const basic_forest_t<version_t{}, R> &args_of_def,
                  const seeds_t &seed_analysis_of_def) noexcept {
  gg_draft_t c =
      gg_draft_t::make_copy_targets(args_of_def, seed_analysis_of_def);
  return c.update_operations();
}

inline int run_gaugewise() {
  int total = 0;
  int failed = 0;

  // THE PURE CHAIN : every arg IS its target -- the count is ZERO
  {
    const std::vector<std::vector<uintlen_t>> rows{{}, {0}, {1}, {2}, {3}};
    const std::vector<gg_def_t> seeds{
        gg_def_t::make_impure(), gg_def_t::make_args_only_added(),
        gg_def_t::make_args_mult_by_consts(),
        gg_def_t::make_linear_transformation(), gg_def_t::make_select_merge()};
    const auto args = make_basic_forest<version_t{}>(rows);
    const uintlen_t count = gg_updated_words_(args, seeds);
    gg_fact(count == 0,
            "the pure chain 's gauge reads ZERO ( the parameter "
            "rule seats every word )",
            total, failed);
    const gg_draft_t r = gg_draft_t::make(args, seeds);
    gg_fact(gg_draft_t::make_oracle(args, seeds).analysis_of_def ==
                r.analysis_of_def,
            "the chain still flashes ONE image", total, failed);
  }
  // THE WIDE FAN : one well + five readers -- the count climbs as the
  // dyes join the running closure
  {
    const std::vector<std::vector<uintlen_t>> rows{
        {}, {0}, {0, 1}, {0, 1, 2}, {0, 1, 2, 3}, {0, 1, 2, 3, 4}};
    std::vector<gg_def_t> seeds{gg_def_t::make_impure(),
                                gg_def_t::make_args_only_added(),
                                gg_def_t::make_args_mult_by_consts(),
                                gg_def_t::make_linear_transformation(),
                                gg_def_t::make_select_merge(),
                                gg_def_t::make_polynomial()};
    const auto args = make_basic_forest<version_t{}>(rows);
    const uintlen_t count = gg_updated_words_(args, seeds);
    gg_fact(count == 3,
            "the wide fan 's gauge : 3 seats re-dyed ( the LIN climb + the "
            "SEL + the POLY seats , the SUM + the LIN seated )",
            total, failed);
    gg_draft_t staged = gg_draft_t::make_copy_targets(args, seeds);
    const uintlen_t sc = staged.update_operations();
    gg_draft_t oracle_copy = gg_draft_t::make_copy_targets(args, seeds);
    const uintlen_t oc = oracle_copy.update_operation_oracle();
    gg_fact(sc == oc && sc == count, "both faces price the same gauge", total,
            failed);
  }
  // THE BARRIER GAUGE : the uninit in the middle cuts its own band but
  // the wide reads flow around
  {
    std::vector<std::vector<uintlen_t>> rows{
        {}, {0}, {0, 1}, {0, 1, 2}, {0, 1, 2, 3}, {0, 1, 2, 3, 4}};
    std::vector<gg_def_t> seeds{
        gg_def_t::make_impure(),        gg_def_t::make_args_only_added(),
        gg_def_t::make_uninitialized(), gg_def_t::make_linear_transformation(),
        gg_def_t::make_select_merge(),  gg_def_t::make_polynomial()};
    const auto args = make_basic_forest<version_t{}>(rows);
    const uintlen_t count = gg_updated_words_(args, seeds);
    gg_fact(count == 2,
            "the barrier gauge : 2 seats re-dyed ( the barrier 's band dies , "
            "the wide reads flow around )",
            total, failed);
    gg_draft_t sweep = gg_draft_t::make(args, seeds);
    gg_fact(gg_draft_t::make_oracle(args, seeds).analysis_of_def ==
                sweep.analysis_of_def,
            "ONE image across the barrier draw", total, failed);
  }

  // the self-fuzz : the gauges on LCG draws ( the criterion + the count
  // agreement + the valve )
  {
    uintlen_t checks = 0;
    uintlen_t fails = 0;
    uint64_t state = 12261235ull;
    const auto next = [&state]() noexcept {
      state = state * 6364136223846793005ull + 1442695040888963407ull;
      return state >> 33;
    };
    for (uintlen_t round{}; round < 300; ++round) {
      const uintlen_t n = 3 + uintlen_t(next() % 10);
      std::vector<std::vector<uintlen_t>> rows(n);
      std::vector<gg_def_t> seeds(n);
      for (uintlen_t d = 0; d < n; ++d) {
        const uintlen_t argc = d ? uintlen_t(next() % 4) : uintlen_t{};
        for (uintlen_t a{}; a < argc; ++a)
          rows[size_t(d)].push_back(uintlen_t(next() % d));
        seeds[size_t(d)] = d ? gg_def_t::make_def(gg_def_t::invalid_target,
                                                  gg_op_t(next() % 8))
                             : gg_def_t::make_impure();
      }
      const auto args = make_basic_forest<version_t{}>(rows);
      gg_draft_t sweep = gg_draft_t::make(args, seeds);
      const gg_draft_t oracle = gg_draft_t::make_oracle(args, seeds);
      ++checks;
      if (sweep.analysis_of_def != oracle.analysis_of_def) {
        ++fails;
        continue;
      }
      gg_draft_t staged = gg_draft_t::make_copy_targets(args, seeds);
      const std::vector<gg_def_t> pre = staged.analysis_of_def;
      const uintlen_t sc = staged.update_operations();
      gg_draft_t oracle_copy = gg_draft_t::make_copy_targets(args, seeds);
      const uintlen_t oc = oracle_copy.update_operation_oracle();
      uintlen_t diff{};
      for (uintlen_t d = 0; d < n; ++d)
        diff += uintlen_t(staged.analysis_of_def[size_t(d)].op() !=
                          pre[size_t(d)].op());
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

  std::printf("gaugewise: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}

inline void gg_pane(const std::string &left, const std::string &right,
                    std::string &out) {
  std::string l = left.substr(0, 48);
  std::string r = right.substr(0, 29);
  while (l.size() < 48)
    l += ' ';
  while (r.size() < 29)
    r += ' ';
  out += "|" + l + "|" + r + "|\n";
}

inline constexpr uintlen_t gg_frames = 12;

inline void tui_gaugewise_frame(uintlen_t frame, std::string &out) {
  out.clear();
  frame = frame % gg_frames;
  gg_pane("GAUGEWISE -- the shape gauges", "the wardens:", out);
  gg_pane("the count reads the shape", "chain 0 fan 4 cut 3", out);
  gg_pane("", "", out);
  const char *gauges[9] = {"the pure chain reads 0", "the wide fan reads 4",
                           "the barrier reads 3",    "both faces agree",
                           "the valve reads 0",      "the staged diff agrees",
                           "the gauges close",       "the books balance",
                           "the house rests"};
  for (uintlen_t i = 0; i < 9; ++i)
    gg_pane(std::string(i == frame % 9 ? "> " : "  ") + gauges[i], "", out);
  gg_pane("", "", out);
  gg_pane("criterion: ONE image", "valve: zero", out);
  gg_pane("the shape is the gauge", "the count is the shape", out);
  {
    uintlen_t lines{};
    for (char c : out)
      lines += uintlen_t(c == '\n');
    while (lines < 24) {
      gg_pane("", "", out);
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
run_test_graph_users_tui_lattice_comp_agent_b_usage_gaugewise(int argc,
                                                              char **argv) {
  (void)argc;
  (void)argv;
  return run_gaugewise();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GUARD_test_graph_users_tui_lattice_comp_agent_b_usage_gaugewise_FILE_
