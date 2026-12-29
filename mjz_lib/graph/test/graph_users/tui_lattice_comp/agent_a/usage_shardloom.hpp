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
// usage_shardloom.hpp -- PROJECT 3 : the shard lanes . the packed
// lattices store EIGHT shard-bytes per word -- and the loom 's warp
// crosses the lane borders ( the shards at index 4..7 mod 8 ride the
// HIGH byte lanes of the packed words ) : the shift must stay in its
// own lane ( the packed-lattice UB memorial -- the uint8_t operand 's
// int promotion once wrote a NEIGHBOR 's byte on this box , the
// uintlen_t ( joinee ) widening keeps every shard in its lane ) .
#include "../../../../ssa_linear_analysis.hpp"

#ifndef MJZ_GUARD_test_graph_users_tui_lattice_comp_agent_a_usage_shardloom_FILE_
#define MJZ_GUARD_test_graph_users_tui_lattice_comp_agent_a_usage_shardloom_FILE_

namespace mjz::graph_ns::test_ns {

using sl_draft_t = def_linear_analysis_result_t<version_t{}>;
using sl_def_t = sl_draft_t::def_t;
using sl_op_t = sl_def_t::op_flag_e;
using sl_forest_t = traversal_result_t<version_t{}>;

inline constexpr uintlen_t sl_shards = 16;

// the shard loom : d0 the forge fire , then shards whose args ride the
// low lanes ( 0..3 ) and the HIGH lanes ( 4..7 ) alike -- the packing
// must keep every shard 's byte in its own lane .
inline std::vector<std::vector<uintlen_t>> sl_rows() {
  return {{},      // d0 the forge fire ( impure )
          {0},     // d1 low lane
          {0, 1},  // d2 low lane join
          {2},     // d3 the carry
          {1},     // d4 the FIRST high lane
          {4, 2},  // d5 high joins low
          {5},     // d6 the second high lane
          {6, 3},  // d7 high joins the carry
          {0},     // d8 the fresh low lane
          {8, 7},  // d9 fresh meets high
          {9},     // d10 the lone shard
          {10, 4}, // d11 the reach across
          {11},    // d12 the high lane of word 1
          {12, 6}, // d13 word 1 meets word 0
          {13},    // d14 the tail lane
          {14}};   // d15 the last shard
}

inline std::vector<sl_def_t> sl_seeds() {
  return {
      sl_def_t::make_impure(),
      sl_def_t::make_args_only_added(),
      sl_def_t::make_args_mult_by_consts(),
      sl_def_t::make_linear_transformation(),
      sl_def_t::make_select_merge(),
      sl_def_t::make_args_only_added(),
      sl_def_t::make_polynomial(),
      sl_def_t::make_args_mult_by_consts(),
      sl_def_t::make_general_pure_function(),
      sl_def_t::make_args_only_added(),
      sl_def_t::make_linear_transformation(),
      sl_def_t::make_select_merge(),
      sl_def_t::make_polynomial(),
      sl_def_t::make_args_mult_by_consts(),
      sl_def_t::make_general_pure_function(),
      sl_def_t::make_args_only_added(),
  };
}

inline sl_forest_t sl_forest() {
  return make_basic_forest<version_t{}>(sl_rows());
}

inline sl_draft_t sl_weave() {
  return sl_draft_t::make(sl_forest(), sl_seeds());
}

inline int sl_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  if (!ok) {
    ++failed;
    std::printf("shardloom: %s ... FAIL\n", desc);
  } else {
    std::printf("shardloom: %s ... PASS\n", desc);
  }
  return ok ? 0 : 1;
}

inline int run_shardloom() {
  int total = 0;
  int failed = 0;
  const sl_draft_t r = sl_weave();

  // THE LANE CONTRACT : the shards at the high lanes ( d4..d7 , d12..d15 )
  // hold their OWN words -- the packing never leaks a byte across the
  // warp ( the pre-fix UB wrote d0 's byte when d4 joined )
  sl_fact(r.analysis_of_def[0].op() == sl_op_t::impure_or_constlike_op,
          "d0 the forge fire stays ASH ( the low byte lane untouched )", total,
          failed);
  sl_fact(r.analysis_of_def[4].op() == sl_op_t::select_merge_op &&
              r.analysis_of_def[4].target() == 1,
          "d4 the first high-lane shard keeps its SEL ( its arg IS its "
          "target -- the parameter rule )",
          total, failed);
  sl_fact(r.analysis_of_def[5].op() == sl_op_t::general_pure_function_op &&
              r.analysis_of_def[5].target() == 0,
          "d5 the cross-lane join rises SAGE", total, failed);
  sl_fact(r.analysis_of_def[7].op() == sl_op_t::general_pure_function_op &&
              r.analysis_of_def[7].target() == 0,
          "d7 the lane pair rises SAGE ( the running closure )", total, failed);
  sl_fact(r.analysis_of_def[12].op() == sl_op_t::mul_by_nonconst_op &&
              r.analysis_of_def[12].target() == 11,
          "d12 the word-1 high lane keeps its POLY ( the parameter rule )",
          total, failed);
  sl_fact(r.analysis_of_def[15].op() == sl_op_t::args_only_added_op &&
              r.analysis_of_def[15].target() == 14,
          "d15 the last shard keeps its SUM ( the tail lane parameter )", total,
          failed);

  // the depth wiring : the lanes r the loom 's own geometry
  sl_fact(r.dominance_depth()[4] == 3 && r.dominance_depth()[12] == 3 &&
              r.dominance_max_depth == 4,
          "the lane depths : d4 at 3 , d12 at 3 , the loom 4 deep", total,
          failed);

  // the criterion + the count on the cross-warp draw
  sl_fact(sl_draft_t::make_oracle(sl_forest(), sl_seeds()).analysis_of_def ==
              r.analysis_of_def,
          "the sweep + the oracle flash ONE image of the loom", total, failed);
  {
    sl_draft_t staged = sl_draft_t::make_copy_targets(sl_forest(), sl_seeds());
    const std::vector<sl_def_t> pre = staged.analysis_of_def;
    const uintlen_t sweep_count = staged.update_operations();
    sl_draft_t oracle_copy =
        sl_draft_t::make_copy_targets(sl_forest(), sl_seeds());
    const uintlen_t oracle_count = oracle_copy.update_operation_oracle();
    uintlen_t diff{};
    for (uintlen_t d = 0; d < sl_shards; ++d)
      diff += uintlen_t(staged.analysis_of_def[size_t(d)].op() !=
                        pre[size_t(d)].op());
    sl_fact(sweep_count == oracle_count && sweep_count == diff &&
                sweep_count == 6,
            "the loom 's count : 6 shards re-dyed , both faces + the staged "
            "diff agree",
            total, failed);
  }

  // the self-fuzz : the wide worlds -- 8..40 shards so the packing spans
  // many words , every shard 's lane visited , the criterion + count
  // + valve on every draw
  {
    uintlen_t checks = 0;
    uintlen_t fails = 0;
    uint64_t state = 12261227ull;
    const auto next = [&state]() noexcept {
      state = state * 6364136223846793005ull + 1442695040888963407ull;
      return state >> 33;
    };
    for (uintlen_t round{}; round < 350; ++round) {
      const uintlen_t n = 8 + uintlen_t(next() % 33);
      std::vector<std::vector<uintlen_t>> rows(n);
      std::vector<sl_def_t> seeds(n);
      for (uintlen_t d = 0; d < n; ++d) {
        const uintlen_t argc = d ? uintlen_t(next() % 4) : uintlen_t{};
        for (uintlen_t a{}; a < argc; ++a)
          rows[size_t(d)].push_back(uintlen_t(next() % d));
        seeds[size_t(d)] = d ? sl_def_t::make_def(sl_def_t::invalid_target,
                                                  sl_op_t(next() % 8))
                             : sl_def_t::make_impure();
      }
      const auto args = make_basic_forest<version_t{}>(rows);
      sl_draft_t sweep = sl_draft_t::make(args, seeds);
      const sl_draft_t oracle = sl_draft_t::make_oracle(args, seeds);
      ++checks;
      if (sweep.analysis_of_def != oracle.analysis_of_def) {
        ++fails;
        continue;
      }
      sl_draft_t staged = sl_draft_t::make_copy_targets(args, seeds);
      const std::vector<sl_def_t> pre = staged.analysis_of_def;
      const uintlen_t sc = staged.update_operations();
      sl_draft_t oracle_copy = sl_draft_t::make_copy_targets(args, seeds);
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

  std::printf("shardloom: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}

// the frames : the loom 's warp crossing the lanes .
inline void sl_pane(const std::string &left, const std::string &right,
                    std::string &out) {
  std::string l = left.substr(0, 48);
  std::string r = right.substr(0, 29);
  while (l.size() < 48)
    l += ' ';
  while (r.size() < 29)
    r += ' ';
  out += "|" + l + "|" + r + "|\n";
}

inline constexpr uintlen_t sl_frames = 12;

inline void tui_shardloom_frame(uintlen_t frame, std::string &out) {
  out.clear();
  frame = frame % sl_frames;
  const sl_draft_t r = sl_weave();
  sl_pane("SHARDLOOM -- the packed lanes", "the warp:", out);
  sl_pane("eight shard-bytes per word", "every lane its own", out);
  sl_pane("", "", out);
  for (uintlen_t d = 0; d < 10; ++d) {
    char left[64];
    std::snprintf(left, sizeof(left), "%sshard %02u lane %u",
                  d == frame % 10 ? ">" : " ", unsigned(d), unsigned(d % 8));
    sl_pane(left, "word " + std::to_string(d / 8), out);
  }
  sl_pane("", "", out);
  sl_pane("the widening keeps the lane", "UB: the old neighbor write", out);
  sl_pane("criterion: sweep == oracle", "count: both faces agree", out);
  sl_pane("d0 stays ash forever", "the warp holds", out);
  {
    uintlen_t lines{};
    for (char c : out)
      lines += uintlen_t(c == '\n');
    while (lines < 24) {
      sl_pane("", "", out);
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
run_test_graph_users_tui_lattice_comp_agent_a_usage_shardloom(int argc,
                                                              char **argv) {
  (void)argc;
  (void)argv;
  return run_shardloom();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GUARD_test_graph_users_tui_lattice_comp_agent_a_usage_shardloom_FILE_
