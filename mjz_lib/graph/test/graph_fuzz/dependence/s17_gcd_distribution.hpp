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

// the s17 round of the graph fuzz campaign .
// part of the split of the graph_fuzz monolith ( session 10 ) ;
// a proper standalone header since the independence round : the
// section carries its own includes ( the shared fuzz harness and
// the std headers it uses ) ; ../graph_fuzz.hpp still pulls every
// section in the monolith order .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_dependence_s17_gcd_distribution_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_dependence_s17_gcd_distribution_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s17_gcd_distribution(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  MJZ_MAYBE_UNUSED const uintlen_t n = st.n;
  MJZ_MAYBE_UNUSED const uintlen_t first_entry = st.first_entry;
  MJZ_MAYBE_UNUSED auto &ref = st.ref;
  MJZ_MAYBE_UNUSED auto &rr = st.rr;
  std::printf("  [s17]\n");
  {
    // 17. the gcd dependence test + the loop distribution cuts .
    {
      for (uintlen_t round = 0; round < 16; ++round) {
        const uintlen_t depth = uintlen_t(1 + g_div.mod(rng(), 2, seed));
        int64_t gcd{};
        // the two accesses a . I + ca and b . I + cb : the dependence
        // equation is ( a − b ) . I = cb − ca , so the constant difference
        // is the offsets ' difference ( the model , not a free draw ) .
        const int64_t ca = int64_t(g_div.mod(rng(), 80, seed)) - 40;
        const int64_t cb = int64_t(g_div.mod(rng(), 80, seed)) - 40;
        std::vector<int64_t> a(depth), b(depth);
        for (uintlen_t d = 0; d < depth; ++d) {
          a[d] = int64_t(g_div.mod(rng(), 9, seed));
          b[d] = int64_t(g_div.mod(rng(), 9, seed));
          gcd = std::gcd(gcd, a[d] - b[d]);
        }
        const int64_t delta = cb - ca;
        const bool want = (!gcd && delta) || (gcd && (delta % gcd));
        const bool have = gcd_dependence_impossible<pi_version_v>(a, b, delta);
        if (want != have)
          fail("gcd-dependence", seed);
        // the box search : an impossible answer must have no solution in the
        // searched box ( the depth 1 case is the fully swept one ) .
        if (have && depth == 1) {
          for (int64_t i0 = -96; i0 <= 96; ++i0)
            if ((a[0] - b[0]) * i0 == delta)
              fail("gcd-dependence-box", seed);
        }
        g_checks++;
      }
      const uintlen_t stmt_count = uintlen_t(2 + g_div.mod(rng(), 7, seed));
      std::vector<std::vector<uintlen_t>> rows(stmt_count);
      for (uintlen_t s = 0; s < stmt_count; ++s)
        for (uintlen_t t = 0; t < stmt_count; ++t)
          if (t != s && g_div.mod(rng(), 100, seed) < 22)
            rows[s].push_back(t);
      auto depf = make_basic_forest<pi_version_v>(rows);
      auto seg = calculate_dependence_distribution<pi_version_v>(depf);
      for (uintlen_t s = 1; s < stmt_count; ++s) {
        // does a backward edge span the cut at s ? ( the cut-inversion
        // fix : the flipped oracle -- a cut happens iff the cut is
        // ALLOWED , i.e. NO backward edge spans it ; the pre-fix round
        // had codified the inverted pole ) .
        bool forced = false;
        for (uintlen_t stmt = 0; stmt < stmt_count && !forced; ++stmt)
          for (uintlen_t dep : rows[stmt])
            if (dep > stmt && stmt < s && s <= dep)
              forced = true;
        if (seg[s] != seg[s - 1]) {
          // a cut at s : it must be ALLOWED -- no backward edge spans it .
          if (seg[s] != seg[s - 1] + 1)
            fail("distribution-segment-order", seed);
          if (forced)
            fail("distribution-forced-cut", seed);
        } else {
          // no cut at s : the cut is FORBIDDEN -- some backward edge
          // spans it .
          if (!forced)
            fail("distribution-missing-cut", seed);
        }
        g_checks++;
      }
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
inline int run_test_graph_fuzz_dependence_s17_gcd_distribution(int argc,
                                                               char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s17_gcd_distribution",
      [](fn::fuzz_state_t &st) { fn::s17_gcd_distribution(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
