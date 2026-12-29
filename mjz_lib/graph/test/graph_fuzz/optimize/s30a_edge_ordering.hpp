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

// the s30 round of the graph fuzz campaign .
// part of the split of the graph_fuzz monolith ( session 10 ) ;
// a proper standalone header since the independence round : the
// section carries its own includes ( the shared fuzz harness and
// the std headers it uses ) ; ../graph_fuzz.hpp still pulls every
// section in the monolith order .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_optimize_s30a_edge_ordering_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_optimize_s30a_edge_ordering_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_graph_gen.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s30a_edge_ordering(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  MJZ_MAYBE_UNUSED const uintlen_t n = st.n;
  MJZ_MAYBE_UNUSED const uintlen_t first_entry = st.first_entry;
  MJZ_MAYBE_UNUSED auto &ref = st.ref;
  MJZ_MAYBE_UNUSED auto &rr = st.rr;
  std::printf("  [s30]\n");
  {
    // 30. the graph edge ordering kernels : trim_to_directed_graph_edges
    //     keeps exactly the comp satisfied edges in row order for the
    //     less / greater / a key projection comparator , and
    //     organize_graph_edges sorts each row per the comparator with the
    //     edge multiset preserved . plus the regalloc compact linear scan :
    //     every live range is assigned once , register locations stay under
    //     the register count and no two overlapping ranges share a location .
    {
      fuzz_graph_t g = make_fuzz_graph(rng, seed, 1, 10, 4);
      const uintlen_t nc = g.n;
      const uintlen_t key_mod = uintlen_t(1 + g_div.mod(rng(), 3, seed));
      auto key_comp = [key_mod](uintlen_t a, uintlen_t b) noexcept {
        return (a % key_mod) < (b % key_mod);
      };
      {
        auto trimmed = trim_to_directed_graph_edges<pi_version_v>(
            g.succs_f, std::ranges::less{});
        uintlen_t idx = 0;
        bool ok = true;
        for (uintlen_t v = 0; v < nc && ok; ++v) {
          if (trimmed.nodes_index[v] != idx) {
            ok = false;
            break;
          }
          for (uintlen_t succ : g.succs[v]) {
            if (!(v < succ))
              continue;
            if (idx >= trimmed.edges.size() || trimmed.edges[idx] != succ) {
              ok = false;
              break;
            }
            idx++;
          }
        }
        if (!ok || idx != trimmed.edges.size())
          fail("trim-less-keep-set", seed);
        g_checks++;
      }
      {
        auto trimmed = trim_to_directed_graph_edges<pi_version_v>(
            g.succs_f, std::ranges::greater{});
        uintlen_t idx = 0;
        bool ok = true;
        for (uintlen_t v = 0; v < nc && ok; ++v) {
          if (trimmed.nodes_index[v] != idx) {
            ok = false;
            break;
          }
          for (uintlen_t succ : g.succs[v]) {
            if (!(v > succ))
              continue;
            if (idx >= trimmed.edges.size() || trimmed.edges[idx] != succ) {
              ok = false;
              break;
            }
            idx++;
          }
        }
        if (!ok || idx != trimmed.edges.size())
          fail("trim-greater-keep-set", seed);
        g_checks++;
      }
      {
        auto trimmed =
            trim_to_directed_graph_edges<pi_version_v>(g.succs_f, key_comp);
        for (uintlen_t v = 0; v < nc; ++v) {
          std::vector<uintlen_t> want{};
          for (uintlen_t succ : g.succs[v])
            if (key_comp(v, succ))
              want.push_back(succ);
          const auto row = trimmed.range()[v];
          if (std::ranges::size(row) != want.size()) {
            fail("trim-key-row-size", seed);
            break;
          }
          for (uintlen_t k = 0; k < want.size(); ++k)
            if (*(std::ranges::begin(row) + intlen_t(k)) != want[k]) {
              fail("trim-key-row-order", seed);
              break;
            }
          g_checks++;
        }
      }
      {
        auto organized =
            organize_graph_edges<pi_version_v>(g.succs_f, std::ranges::less{});
        for (uintlen_t v = 0; v < nc; ++v) {
          std::vector<uintlen_t> want(g.succs[v]);
          std::ranges::sort(want);
          const auto row = organized.range()[v];
          if (std::ranges::size(row) != want.size()) {
            fail("organize-less-row-size", seed);
            break;
          }
          for (uintlen_t k = 0; k < want.size(); ++k)
            if (*(std::ranges::begin(row) + intlen_t(k)) != want[k]) {
              fail("organize-less-row-sorted", seed);
              break;
            }
          g_checks++;
        }
      }
      {
        auto organized =
            organize_graph_edges<pi_version_v>(g.succs_f, key_comp);
        for (uintlen_t v = 0; v < nc; ++v) {
          std::vector<uintlen_t> want(g.succs[v]);
          std::ranges::sort(want, key_comp);
          const auto row = organized.range()[v];
          if (std::ranges::size(row) != want.size()) {
            fail("organize-key-row-size", seed);
            break;
          }
          if (!std::ranges::is_sorted(row, key_comp)) {
            fail("organize-key-row-sorted", seed);
            break;
          }
          std::vector<uintlen_t> got(std::ranges::begin(row),
                                     std::ranges::end(row));
          std::ranges::sort(got);
          std::vector<uintlen_t> have(want);
          std::ranges::sort(have);
          if (got != have) {
            fail("organize-key-row-multiset", seed);
            break;
          }
          g_checks++;
        }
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
inline int run_test_graph_fuzz_optimize_s30a_edge_ordering(int argc,
                                                           char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s30a_edge_ordering",
      [](fn::fuzz_state_t &st) { fn::s30a_edge_ordering(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
