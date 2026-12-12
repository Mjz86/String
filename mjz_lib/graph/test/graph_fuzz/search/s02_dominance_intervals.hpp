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

// the s02 round of the graph fuzz campaign .
// part of the split of the graph_fuzz monolith ( session 10 ) ;
// a proper standalone header since the independence round : the
// section carries its own includes ( the shared fuzz harness and
// the std headers it uses ) ; ../graph_fuzz.hpp still pulls every
// section in the monolith order .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_search_s02_dominance_intervals_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_search_s02_dominance_intervals_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_state.hpp"
#include <cstdint>
#include <cstdio>

namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s02_dominance_intervals(fuzz_state_t &st) {
  [[maybe_unused]] auto &rng = st.rng;
  [[maybe_unused]] const uint64_t seed = st.seed;
  [[maybe_unused]] auto &c = st.c;
  [[maybe_unused]] auto &f = st.c.func;
  [[maybe_unused]] const uintlen_t n = st.n;
  [[maybe_unused]] const uintlen_t first_entry = st.first_entry;
  [[maybe_unused]] auto &ref = st.ref;
  [[maybe_unused]] auto &rr = st.rr;
  std::printf("  [s2]\n");
  {
    // 2. dominators through the lib 's own dominance intervals
    {
      auto [dom_begin, dom_end] =
          calculate_dominance_intervals_given_dominators_and_forest<
              pi_version_v>(f.dom_forest_, f.idoms_);
      // the superset test IS the lib 's own factory ( search.hpp '
      // s is_superset_interval_of_fn -- the same predicate the
      // structured edge classifier rides ) , not a hand rolled copy
      const auto dominates =
          is_superset_interval_of_fn<pi_version_v>(dom_begin, dom_end);
      for (uintlen_t a = 0; a < n; ++a) {
        for (uintlen_t b = 0; b < n; ++b) {
          if (f.idoms_[a] == uintlen_t(-1) || f.idoms_[b] == uintlen_t(-1))
            continue;
          const bool via_intervals = dominates(a, b);
          bool via_chain = false;
          uintlen_t runner = b;
          while (runner != uintlen_t(-1)) {
            if (runner == a) {
              via_chain = true;
              break;
            }
            if (f.idoms_[runner] == runner)
              break; // a root : stop
            runner = f.idoms_[runner];
          }
          if (via_intervals != via_chain)
            fail("dominance-intervals", seed);
          g_checks++;
        }
      }
    }
  }
}

} // namespace fuzz_ns
} // namespace graph_fuzz_detail_ns
} // namespace mjz::graph_ns::test_ns

#endif
