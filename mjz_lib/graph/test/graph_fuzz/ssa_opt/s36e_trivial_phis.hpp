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

// the s36 round of the graph fuzz campaign .
// part of the split of the graph_fuzz monolith ( session 10 ) ;
// a proper standalone header since the independence round : the
// section carries its own includes ( the shared fuzz harness and
// the std headers it uses ) ; ../graph_fuzz.hpp still pulls every
// section in the monolith order .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_ssa_opt_s36e_trivial_phis_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_ssa_opt_s36e_trivial_phis_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_state.hpp"
#include <cstdint>
#include <vector>

namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s36e_trivial_phis(fuzz_state_t &st) {
  [[maybe_unused]] auto &rng = st.rng;
  [[maybe_unused]] const uint64_t seed = st.seed;
  [[maybe_unused]] auto &c = st.c;
  [[maybe_unused]] auto &f = st.c.func;
  [[maybe_unused]] const uintlen_t n = st.n;
  [[maybe_unused]] const uintlen_t first_entry = st.first_entry;
  [[maybe_unused]] auto &ref = st.ref;
  [[maybe_unused]] auto &rr = st.rr;
  {
    // the trivial phi chain and the cycle : the walker extends through
    // the chain and breaks on the cycle .
    {
      std::vector<std::vector<uintlen_t>> preds{{}, {0}};
      std::vector<std::vector<uintlen_t>> phis{{}, {0, 1}};
      auto pf = make_basic_forest<pi_version_v>(preds);
      auto phf = make_basic_forest<pi_version_v>(phis);
      const uintlen_t source_count = 1;
      std::vector<uintlen_t> chain_calls{}, cycle_calls{};
      eliminate_trivial_phis<pi_version_v>(
          pf, phf, source_count,
          [&](uintlen_t phi, uintlen_t) noexcept {
            return phi == 0 ? source_count - 1 : source_count + 0;
          },
          [&](uintlen_t, uintlen_t, uintlen_t, uintlen_t repl) noexcept {
            chain_calls.push_back(repl);
          });
      eliminate_trivial_phis<pi_version_v>(
          pf, phf, source_count,
          [&](uintlen_t phi, uintlen_t) noexcept {
            return source_count + (phi == 0 ? 1 : 0);
          },
          [&](uintlen_t, uintlen_t, uintlen_t, uintlen_t repl) noexcept {
            cycle_calls.push_back(repl);
          });
      for (uintlen_t repl : chain_calls)
        if (repl != source_count - 1)
          fail("trivial-phi-chain", seed);
      for (uintlen_t repl : cycle_calls)
        if (repl != uintlen_t(-1))
          fail("trivial-phi-cycle", seed);
      g_checks++;
    }
  }
}

} // namespace fuzz_ns
} // namespace graph_fuzz_detail_ns
} // namespace mjz::graph_ns::test_ns

#endif
