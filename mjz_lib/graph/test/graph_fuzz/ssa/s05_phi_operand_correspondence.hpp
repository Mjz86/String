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

// the s05 round of the graph fuzz campaign .
// part of the split of the graph_fuzz monolith ( session 10 ) ;
// a proper standalone header since the independence round : the
// section carries its own includes ( the shared fuzz harness and
// the std headers it uses ) ; ../graph_fuzz.hpp still pulls every
// section in the monolith order .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_ssa_s05_phi_operand_correspondence_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_ssa_s05_phi_operand_correspondence_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_state.hpp"
#include <cstdint>
#include <cstdio>

namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s05_phi_operand_correspondence(fuzz_state_t &st) {
  [[maybe_unused]] auto &rng = st.rng;
  [[maybe_unused]] const uint64_t seed = st.seed;
  [[maybe_unused]] auto &c = st.c;
  [[maybe_unused]] auto &f = st.c.func;
  [[maybe_unused]] const uintlen_t n = st.n;
  [[maybe_unused]] const uintlen_t first_entry = st.first_entry;
  [[maybe_unused]] auto &ref = st.ref;
  [[maybe_unused]] auto &rr = st.rr;
  std::printf("  [s5]\n");
  {
    // 5. exact edge -> phi operand correspondence ( duplicates included )
    for (const auto &[key, count] : f.slot_fire_count) {
      if (count != 1)
        fail("phi-operand-correspondence", seed);
      g_checks++;
    }
    for (uintlen_t b = 0; b < n; ++b) {
      for (uintlen_t phi : f.phis_f.index_range()[b])
        for (uintlen_t pe : f.preds_f.index_range()[b]) {
          const uintlen_t from = f.preds_f.edges[pe];
          auto it = rr.phi_operand.find({phi, pe});
          const uintlen_t want =
              (it == rr.phi_operand.end()) ? uintlen_t(-1) : it->second;
          const uintlen_t got = f.phi_operand_of(phi, pe);
          const bool unreachable_pred = f.idoms_[from] == uintlen_t(-1);
          if (!unreachable_pred && got != want)
            fail("rename-phi-operand", seed);
          if (unreachable_pred && got != uintlen_t(-1))
            fail("rename-phi-operand-unreachable", seed);
          g_checks++;
        }
    }
  }
}

} // namespace fuzz_ns
} // namespace graph_fuzz_detail_ns
} // namespace mjz::graph_ns::test_ns

#endif
