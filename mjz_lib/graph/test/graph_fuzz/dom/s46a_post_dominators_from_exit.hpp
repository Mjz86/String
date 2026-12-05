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

// 46. the misc kernels round : calculate_post_dominators_from_exit vs
// the brute reversed-graph dominators , the scc with_entry wrapper
// ( the partition invariance under the entry ) , the inverse
// post / iterated dominance frontier kernels vs the brute walks ,
// and calculate_nesting_of_natural_loop_headers over generated
// well-nested loop trees ( the innermost per block , the outermost
// root , the nest depth ) .

// the s46 round of the graph fuzz campaign .
// part of the split of the graph_fuzz monolith ( session 10 ) ;
// a proper standalone header since the independence round : the
// section carries its own includes ( the shared fuzz harness and
// the std headers it uses ) ; ../graph_fuzz.hpp still pulls every
// section in the monolith order .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_dom_s46a_post_dominators_from_exit_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_dom_s46a_post_dominators_from_exit_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_graph_gen.hpp"
#include "../fuzz_oracles.hpp"
#include "../fuzz_state.hpp"
#include <cstddef>
#include <cstdint>
#include <vector>

namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s46a_post_dominators_from_exit(fuzz_state_t &st,
                                           const fuzz_graph_t &g) {
  [[maybe_unused]] auto &rng = st.rng;
  [[maybe_unused]] const uint64_t seed = st.seed;
  [[maybe_unused]] auto &c = st.c;
  [[maybe_unused]] auto &f = st.c.func;
  [[maybe_unused]] const uintlen_t n = st.n;
  [[maybe_unused]] const uintlen_t first_entry = st.first_entry;
  [[maybe_unused]] auto &ref = st.ref;
  [[maybe_unused]] auto &rr = st.rr;
  {
    {
      // the post dominators from a single exit : the dominators of the
      // reversed graph from that node
      const uintlen_t pe = uintlen_t(g_div.mod(rng(), g.n, seed));
      const auto pd = calculate_post_dominators_from_exit<pi_version_v>(
          pe, g.succs_f, g.preds_f);
      if (pd.size() != size_t(g.n))
        fail("pdom-exit-size", seed);
      std::vector<std::vector<uintlen_t>> rsuccs(g.n);
      for (uintlen_t v = 0; v < g.n; ++v)
        for (uintlen_t u : g.preds_f.range()[v])
          rsuccs[v].push_back(u);
      const ref_dominators_t rref(rsuccs, std::vector<uintlen_t>{pe});
      for (uintlen_t b = 0; b < g.n; ++b) {
        uintlen_t want = uintlen_t(-1);
        if (rref.idom[b] != uintlen_t(-1))
          want = (rref.idom[b] == rref.root) ? b : rref.idom[b];
        if (pd[b] != want)
          fail("pdom-exit", seed);
      }
      g_checks++;
    }
  }
}

} // namespace fuzz_ns
} // namespace graph_fuzz_detail_ns
} // namespace mjz::graph_ns::test_ns

#endif
