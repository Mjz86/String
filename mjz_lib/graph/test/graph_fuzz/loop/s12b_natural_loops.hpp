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

// the s12 round of the graph fuzz campaign .
// part of the split of the graph_fuzz monolith ( session 10 ) ;
// a proper standalone header since the independence round : the
// section carries its own includes ( the shared fuzz harness and
// the std headers it uses ) ; ../graph_fuzz.hpp still pulls every
// section in the monolith order .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_loop_s12b_natural_loops_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_loop_s12b_natural_loops_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_oracles.hpp"
#include "../fuzz_state.hpp"
#include <cstdint>

namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s12b_natural_loops(fuzz_state_t &st) {
  [[maybe_unused]] auto &rng = st.rng;
  [[maybe_unused]] const uint64_t seed = st.seed;
  [[maybe_unused]] auto &c = st.c;
  [[maybe_unused]] auto &f = st.c.func;
  [[maybe_unused]] const uintlen_t n = st.n;
  [[maybe_unused]] const uintlen_t first_entry = st.first_entry;
  [[maybe_unused]] auto &ref = st.ref;
  [[maybe_unused]] auto &rr = st.rr;
  // the closure oracle replaces the s12a-local matrix
  // ( no draws , the identical closure ) :
  const auto reach = brute_reach_closure(f.succs_f);
  {
    // natural loops : every member of a loop row reaches its header
    {
      auto [db, de] = calculate_dominance_intervals_given_dominators_and_forest<
          pi_version_v>(f.dom_forest_, f.idoms_);
      auto loops =
          calculate_natural_loops_with_header_given_dominance_intervals<
              pi_version_v>(db, de, f.preds_f, false);
      for (auto &&row : loops.range()) {
        if (row.empty())
          continue;
        const uintlen_t header = row[0];
        for (uintlen_t m = 1; m < row.size(); ++m)
          if (!reach[*(std::ranges::begin(row) + intlen_t(m))][header])
            fail("natural-loop", seed);
        g_checks++;
      }
    }
  }
}

} // namespace fuzz_ns
} // namespace graph_fuzz_detail_ns
} // namespace mjz::graph_ns::test_ns

#endif
