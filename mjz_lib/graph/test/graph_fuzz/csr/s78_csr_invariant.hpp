/*MIT License

Copyright (c) 2026 Mjz86

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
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

// the s78 round : the author 's dc7b7df ask -- the entry/fuzz for
// csr 's invariant ( ) . the entry rode the catalog since the first
// pass ; the FUZZ was missing ( nothing in the corpus ever called
// it ) . this section rides the canonical builder 's constructive
// guarantee ( make_basic_forest output MUST hold the invariant ) and
// a hand-spelled brute twin of the four checks ( the empty-arm , the
// row-0 begin , the tail bound , the sortedness ) against a mutation
// battery : every broken face must answer EXACTLY the twin , true or
// false . appended at the stream 's end -- the earlier sections '
// draws stay put .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_csr_s78_csr_invariant_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_csr_s78_csr_invariant_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_graph_gen.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s78_csr_invariant(fuzz_state_t &st) {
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
      // the brute twin : the four checks spelled by hand , the
      // twin invariant ( ) must answer EXACTLY ( both faces )
      auto brute = [](const auto &edges_,
                      const auto &nodes_index_) noexcept -> bool {
        const uintlen_t nc_ = uintlen_t(nodes_index_.size());
        const uintlen_t ec_ = uintlen_t(edges_.size());
        if (!nc_)
          return !ec_;
        if (nodes_index_[0])
          return false;
        if (ec_ < nodes_index_[nc_ - 1])
          return false;
        return std::ranges::is_sorted(nodes_index_);
      };

      // the degenerate faces : the empty arm alone
      {
        basic_forest_t<pi_version_v, std::vector<uintlen_t>> e{};
        if (!e.invariant() || !brute(e.edges, e.nodes_index))
          fail("invariant-empty-empty", seed);
        e.edges = {1, 2, 3};
        if (e.invariant() || brute(e.edges, e.nodes_index))
          fail("invariant-empty-edges", seed);
      }

      // the constructive face : the canonical builder 's output
      // holds the invariant , always
      const uintlen_t gn = 2 + uintlen_t(rng() % 12);
      std::vector<std::vector<uintlen_t>> rows(gn);
      for (uintlen_t u = 0; u < gn; ++u) {
        const uintlen_t deg = uintlen_t(rng() % 5);
        for (uintlen_t k = 0; k < deg; ++k)
          rows[u].push_back(uintlen_t(rng() % gn));
      }
      const auto f_ = make_basic_forest<pi_version_v>(rows);
      if (!f_.invariant())
        fail("invariant-built", seed);
      if (f_.invariant() != brute(f_.edges, f_.nodes_index))
        fail("invariant-twin-built", seed);

      // the mutation battery : the row-0 arm
      {
        auto broken = f_;
        broken.nodes_index[0] += 1 + uintlen_t(rng() % 3);
        if (broken.invariant() != brute(broken.edges, broken.nodes_index))
          fail("invariant-twin-row0", seed);
      }
      // the tail arm : the last offset pushed past the edge count
      {
        auto broken = f_;
        broken.nodes_index[gn - 1] =
            uintlen_t(broken.edges.size() + 1 + rng() % 3);
        if (broken.invariant() != brute(broken.edges, broken.nodes_index))
          fail("invariant-twin-tail", seed);
      }
      // the sortedness arm : two adjacent entries swapped
      {
        auto broken = f_;
        const uintlen_t i = uintlen_t(rng() % (gn - 1));
        if (broken.nodes_index[i] != broken.nodes_index[i + 1]) {
          std::swap(broken.nodes_index[i], broken.nodes_index[i + 1]);
          if (broken.invariant() != brute(broken.edges, broken.nodes_index))
            fail("invariant-twin-unsorted", seed);
        }
      }
      // the interior bump : a middle entry moved ( may or may not
      // break -- the twin decides , invariant ( ) must agree )
      {
        auto broken = f_;
        const uintlen_t i = 1 + uintlen_t(rng() % (gn - 1));
        broken.nodes_index[i] =
            uintlen_t(rng() % (uintlen_t(broken.edges.size()) + 4));
        if (broken.invariant() != brute(broken.edges, broken.nodes_index))
          fail("invariant-twin-interior", seed);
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
inline int run_test_graph_fuzz_csr_s78_csr_invariant(int argc, char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s78_csr_invariant",
      [](fn::fuzz_state_t &st) { fn::s78_csr_invariant(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
