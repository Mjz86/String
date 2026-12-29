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

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s36e_trivial_phis(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  MJZ_MAYBE_UNUSED const uintlen_t n = st.n;
  MJZ_MAYBE_UNUSED const uintlen_t first_entry = st.first_entry;
  MJZ_MAYBE_UNUSED auto &ref = st.ref;
  MJZ_MAYBE_UNUSED auto &rr = st.rr;
  {
    // the trivial phi chain and the cycle : the walker extends through
    // the chain and breaks on the cycle .
    {
      std::vector<std::vector<uintlen_t>> preds{{}, {0}};
      std::vector<std::vector<uintlen_t>> phis{{}, {0, 1}};
      auto pf = make_basic_forest<pi_version_v>(preds);
      auto phf = make_basic_forest<pi_version_v>(phis);
      const uintlen_t source_count = 1;
      struct call_rec_t {
        uintlen_t block{}, phi{}, var{}, repl{};
      };
      std::vector<call_rec_t> chain_calls{}, cycle_calls{};
      eliminate_trivial_phis<pi_version_v>(
          pf, phf, source_count,
          [&](uintlen_t phi, uintlen_t) noexcept {
            return phi == 0 ? source_count - 1 : source_count + 0;
          },
          [&](uintlen_t block, uintlen_t phi, uintlen_t var,
              uintlen_t repl) noexcept {
            chain_calls.push_back(call_rec_t{block, phi, var, repl});
          });
      eliminate_trivial_phis<pi_version_v>(
          pf, phf, source_count,
          [&](uintlen_t phi, uintlen_t) noexcept {
            return source_count + (phi == 0 ? 1 : 0);
          },
          [&](uintlen_t block, uintlen_t phi, uintlen_t var,
              uintlen_t repl) noexcept {
            cycle_calls.push_back(call_rec_t{block, phi, var, repl});
          });
      // the tuple faces ( the round-8 extension ) : both phis of the
      // join report exactly once , the block is the phi 's own , the
      // var rides along , and the replacement is the chain 's head /
      // the cycle 's none .
      if (chain_calls.size() != 2 || cycle_calls.size() != 2)
        fail("trivial-phi-count", seed);
      for (const auto &call : chain_calls)
        if (call.repl != source_count - 1 || call.block != 1 ||
            call.var != call.phi)
          fail("trivial-phi-chain", seed);
      for (const auto &call : cycle_calls)
        if (call.repl != uintlen_t(-1) || call.block != 1 ||
            call.var != call.phi)
          fail("trivial-phi-cycle", seed);
      for (const auto &calls : {&chain_calls, &cycle_calls}) {
        bool saw0 = false, saw1 = false;
        for (const auto &call : *calls) {
          if (call.phi == 0)
            saw0 = true;
          if (call.phi == 1)
            saw1 = true;
        }
        if (!saw0 || !saw1)
          fail("trivial-phi-coverage", seed);
      }
      g_checks += 9;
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
inline int run_test_graph_fuzz_ssa_opt_s36e_trivial_phis(int argc,
                                                         char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s36e_trivial_phis",
      [](fn::fuzz_state_t &st) { fn::s36e_trivial_phis(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
