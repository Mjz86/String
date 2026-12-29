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

// the s46 round of the graph fuzz campaign .
// part of the split of the graph_fuzz monolith ( session 10 ) ;
// a proper standalone header since the independence round : the
// section carries its own includes ( the shared fuzz harness and
// the std headers it uses ) ; ../graph_fuzz.hpp still pulls every
// section in the monolith order .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_idf_s46e_iterated_dominance_frontiers_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_idf_s46e_iterated_dominance_frontiers_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_graph_gen.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s46e_iterated_dominance_frontiers(fuzz_state_t &st,
                                              const fuzz_graph_t &g) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  MJZ_MAYBE_UNUSED const uintlen_t n = st.n;
  MJZ_MAYBE_UNUSED const uintlen_t first_entry = st.first_entry;
  MJZ_MAYBE_UNUSED auto &ref = st.ref;
  MJZ_MAYBE_UNUSED auto &rr = st.rr;
  {
    {
      // the iterated dominance frontiers : the closure of DF from the
      // def set ( one or more applications )
      auto idoms =
          calculate_dominators_from_entries<pi_version_v>(g.entries, g.succs_f);
      idoms.resize(g.n);
      const auto df =
          calculate_dominance_frontiers_given_dominators<pi_version_v>(
              idoms, g.preds_f);
      std::vector<uintlen_t> defs{};
      const uintlen_t dcount = uintlen_t(g_div.mod(rng(), g.n + 1, seed));
      for (uintlen_t k = 0; k < dcount; ++k)
        defs.push_back(uintlen_t(g_div.mod(rng(), g.n + 2, seed)));
      // the odd ids exercise the kernel 's guards ( -1 and past the end )
      if (g_div.mod(rng(), 3, seed) == 0 && !defs.empty())
        defs[0] =
            g_div.mod(rng(), 4, seed) == 0 ? uintlen_t(-1) : uintlen_t(g.n + 3);
      const auto got =
          calculate_iterated_dominance_frontiers_given_dominance_frontiers<
              pi_version_v>(df, defs);
      // the brute closure : the nodes one or more DF edges away from the
      // def set
      std::vector<uint8_t> enqueued(g.n, 0);
      std::vector<uint8_t> in_closure(g.n, 0);
      std::vector<uintlen_t> work{};
      for (uintlen_t d : defs)
        if (d < g.n && !enqueued[d]) {
          enqueued[d] = 1;
          work.push_back(d);
        }
      for (uintlen_t wi = 0; wi < work.size(); ++wi) {
        const uintlen_t x = work[wi];
        for (uintlen_t y : df.range()[x])
          if (!in_closure[y]) {
            in_closure[y] = 1;
            if (!enqueued[y]) {
              enqueued[y] = 1;
              work.push_back(y);
            }
          }
      }
      std::vector<uintlen_t> want{};
      for (uintlen_t i = 0; i < g.n; ++i)
        if (in_closure[i])
          want.push_back(i);
      if (got != want)
        fail("iterated-df", seed);
      // the zero-init form : the sorted prefix + the zeroed tail
      std::vector<uintlen_t> zero_ret(g.n, 0);
      const uintlen_t zcount =
          calculate_iterated_dominance_frontiers_given_dominance_frontiers<
              pi_version_v>(zero_ret, df, defs);
      if (zcount != uintlen_t(want.size()))
        fail("iterated-df-zero-count", seed);
      for (uintlen_t i = 0; i < g.n; ++i) {
        const uintlen_t want_cell = (i < want.size()) ? want[i] : uintlen_t(0);
        if (zero_ret[i] != want_cell)
          fail("iterated-df-zero-cells", seed);
      }
      g_checks++;
    }
  }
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
inline int
run_test_graph_fuzz_idf_s46e_iterated_dominance_frontiers(int argc,
                                                          char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s46e_iterated_dominance_frontiers",
      [](fn::fuzz_state_t &st) {
        auto &rng = st.rng;
        const uint64_t seed = st.seed;
        fn::fuzz_graph_t g = fn::make_fuzz_graph(rng, seed, 3, 11, 4);
        fn::s46e_iterated_dominance_frontiers(st, g);
      });
}
} // namespace mjz::graph_ns::test_ns

#endif
