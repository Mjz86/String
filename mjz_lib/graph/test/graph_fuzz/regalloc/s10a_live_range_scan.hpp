/*MIT License

Copyright (c) 2026 Mjz86

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software") to deal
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

// 10. live ranges + register allocation validity

// the s10 round of the graph fuzz campaign .
// part of the split of the graph_fuzz monolith ( session 10 ) ;
// a proper standalone header since the independence round : the
// section carries its own includes ( the shared fuzz harness and
// the std headers it uses ) ; ../graph_fuzz.hpp still pulls every
// section in the monolith order .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_regalloc_s10a_live_range_scan_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_regalloc_s10a_live_range_scan_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static std::vector<std::array<uintlen_t, 3>>
s10a_live_range_scan(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  MJZ_MAYBE_UNUSED const uintlen_t n = st.n;
  MJZ_MAYBE_UNUSED const uintlen_t first_entry = st.first_entry;
  MJZ_MAYBE_UNUSED auto &ref = st.ref;
  MJZ_MAYBE_UNUSED auto &rr = st.rr;
  std::printf("  [s10]\n");
  std::vector<uintlen_t> head_counts(n, 0);
  traversal_result_t<pi_version_v> after_counts{};
  after_counts.nodes_index.assign(n, 0);
  for (uintlen_t b = 0; b < n; ++b) {
    after_counts.nodes_index[b] = f.event_begin[b];
    for (uintlen_t e = 0; e < f.events[b].size(); ++e)
      after_counts.edges.push_back(0);
  }
  auto plan = calculate_reflow_plan<pi_version_v>(head_counts, after_counts);
  std::vector<std::array<uintlen_t, 3>> ranges{};
  for_each_source_live_range<pi_version_v>(
      f.succs_f, f.preds_f, f.succ_to_pred, f.phis_f, f.events, f.source_count,
      plan,
      [&](uintlen_t b, uintlen_t e) noexcept { return f.read_reach_of(b, e); },
      [&](uintlen_t b, uintlen_t e) noexcept {
        return f.events[b][e].writes ? uintlen_t(f.events[b][e].source)
                                     : uintlen_t(-1);
      },
      [&](uintlen_t phi, bi_edge_id_t<pi_version_v> edge) noexcept {
        return f.phi_operand_of(phi, edge.pred_index);
      },
      [&](uintlen_t source, uintlen_t first, uintlen_t span) noexcept {
        ranges.push_back({source, first, span});
      });
  std::map<uintlen_t, std::pair<uintlen_t, uintlen_t>> assigned_of{};
  uintlen_t assigned_count = 0;
  assign_locations_linear_scan<pi_version_v>(
      ranges, 3,
      [&](uintlen_t, uintlen_t, uintlen_t source, bool is_reg,
          uintlen_t idx) noexcept {
        assigned_of[source] = {is_reg ? 1u : 0u, idx};
        assigned_count++;
      });
  if (assigned_count != ranges.size())
    fail("regalloc-assignment-count", seed);
  for (uintlen_t i = 0; i < ranges.size(); ++i)
    for (uintlen_t j = i + 1; j < ranges.size(); ++j) {
      const basic_index_range_t<pi_version_v> ri{.i = ranges[i][1],
                                                 .n = ranges[i][2]};
      const basic_index_range_t<pi_version_v> rj{.i = ranges[j][1],
                                                 .n = ranges[j][2]};
      if (!ri.overlaps(rj))
        continue;
      const auto &ai = assigned_of[ranges[i][0]];
      const auto &aj = assigned_of[ranges[j][0]];
      if (ai.first == aj.first && ai.second == aj.second)
        fail("regalloc-conflict", seed);
      g_checks++;
    }
  return ranges;
}

} // namespace fuzz_ns
} // namespace graph_fuzz_detail_ns
} // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : a TU per fuzz
// file , every main = int run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv)
// with _ being / . the cmake wrapper ( the generated tus/<slug>.cpp )
// calls this face ; the driver rides fuzz_seat_main.hpp . the
// monolith graph_fuzz.hpp keeps the byte-identical campaign .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_fuzz_regalloc_s10a_live_range_scan(int argc,
                                                             char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s10a_live_range_scan", [](fn::fuzz_state_t &st) {
        fn::s10a_live_range_scan(
            st); // the ranges feed the s10b consumer ( its own TU )
      });
}
} // namespace mjz::graph_ns::test_ns

#endif
