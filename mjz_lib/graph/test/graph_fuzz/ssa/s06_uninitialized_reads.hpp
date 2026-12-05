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

// the s06 round of the graph fuzz campaign .
// part of the split of the graph_fuzz monolith ( session 10 ) ;
// a proper standalone header since the independence round : the
// section carries its own includes ( the shared fuzz harness and
// the std headers it uses ) ; ../graph_fuzz.hpp still pulls every
// section in the monolith order .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_ssa_s06_uninitialized_reads_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_ssa_s06_uninitialized_reads_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_state.hpp"
#include <cstdint>
#include <cstdio>
#include <tuple>
#include <vector>

namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s06_uninitialized_reads(fuzz_state_t &st) {
  [[maybe_unused]] auto &rng = st.rng;
  [[maybe_unused]] const uint64_t seed = st.seed;
  [[maybe_unused]] auto &c = st.c;
  [[maybe_unused]] auto &f = st.c.func;
  [[maybe_unused]] const uintlen_t n = st.n;
  [[maybe_unused]] const uintlen_t first_entry = st.first_entry;
  [[maybe_unused]] auto &ref = st.ref;
  [[maybe_unused]] auto &rr = st.rr;
  std::printf("  [s6]\n");
  {
    // 6. uninitialized on some paths : no false positives
    {
      std::vector<std::tuple<uintlen_t, uintlen_t, uintlen_t>> reads{};
      std::vector<uintlen_t> scratch{};
      for_each_maybe_uninitialized_read<pi_version_v>(
          scratch, f.var_count, f.source_count, f.source_count, f.idoms_,
          f.dom_forest_, f.succs_f, f.preds_f, f.succ_to_pred, f.phis_f,
          f.events,
          [&](uintlen_t, uintlen_t event, uintlen_t block, uintlen_t) noexcept {
            reads.emplace_back(event, 0, block);
          },
          [](uintlen_t, uintlen_t, uintlen_t, uintlen_t, uintlen_t, uintlen_t,
             uintlen_t) noexcept {},
          [](uintlen_t, uintlen_t, uintlen_t) noexcept {});
      for (const auto &[event, marker, block] : reads) {
        std::ignore = marker;
        std::ignore = block;
        auto it = rr.read_reach.find({block, event});
        const uintlen_t want =
            (it == rr.read_reach.end()) ? uintlen_t(-1) : it->second;
        if (want != uintlen_t(-1))
          fail("uninit-read-false-positive", seed);
        g_checks++;
      }
    }
  }
}

} // namespace fuzz_ns
} // namespace graph_fuzz_detail_ns
} // namespace mjz::graph_ns::test_ns

#endif
