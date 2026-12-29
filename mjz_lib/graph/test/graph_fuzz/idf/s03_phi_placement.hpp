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

// the s03 round of the graph fuzz campaign .
// part of the split of the graph_fuzz monolith ( session 10 ) ;
// a proper standalone header since the independence round : the
// section carries its own includes ( the shared fuzz harness and
// the std headers it uses ) ; ../graph_fuzz.hpp still pulls every
// section in the monolith order .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_idf_s03_phi_placement_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_idf_s03_phi_placement_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_state.hpp"

#include "../dom/s01_dominators_from_entries.hpp"
#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s03_phi_placement(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  MJZ_MAYBE_UNUSED const uintlen_t n = st.n;
  MJZ_MAYBE_UNUSED const uintlen_t first_entry = st.first_entry;
  MJZ_MAYBE_UNUSED auto &ref = st.ref;
  MJZ_MAYBE_UNUSED auto &rr = st.rr;
  std::printf("  [s3]\n");
  {
    // 3. phi placement vs the brute force IDF closure
    // ( y in DF(x) iff x dominates some PREDECESSOR p of y and x does not
    //   strictly dominate y )
    {
      std::vector<std::vector<uintlen_t>> preds{size_t(n)};
      for (uintlen_t u = 0; u < n; ++u)
        for (uintlen_t v : c.raw_succs[size_t(u)])
          preds[size_t(v)].push_back(u);
      std::vector<std::set<uintlen_t>> ref_phi(size_t(f.var_count));
      for (uintlen_t v = 0; v < f.var_count; ++v) {
        std::set<uintlen_t> writes;
        for (uintlen_t b = 0; b < n; ++b)
          for (const pi_event_t &e : f.events[b])
            if (e.writes && e.var == v)
              writes.insert(b);
        std::set<uintlen_t> closure;
        std::set<uintlen_t> work(writes);
        while (!work.empty()) {
          const uintlen_t x = *work.begin();
          work.erase(work.begin());
          for (uintlen_t y = 0; y < n; ++y) {
            bool in_df = false;
            for (uintlen_t p : preds[size_t(y)])
              if (ref.dominates(x, p) && !ref.strict_dominates(x, y))
                in_df = true;
            if (!in_df)
              continue;
            if (!closure.count(y)) {
              closure.insert(y);
              work.insert(y);
            }
          }
        }
        ref_phi[size_t(v)] = closure;
      }
      std::vector<std::set<uintlen_t>> got_phi(size_t(f.var_count));
      for_each_phi_block_of_var<pi_version_v>(
          f.df_, f.write_blocks_f,
          make_edgeless_view_of<pi_version_v>(f.write_blocks_f),
          [&](uintlen_t var, uintlen_t block) noexcept {
            if (var < f.var_count)
              got_phi[size_t(var)].insert(block);
          });
      for (uintlen_t v = 0; v < f.var_count; ++v) {
        if (got_phi[size_t(v)] != ref_phi[size_t(v)]) {
          fail("phi-placement", seed);
          if (g_dump) {
            std::printf("  var %u : nodes %u vars %u\n", unsigned(v),
                        unsigned(n), unsigned(f.var_count));
            std::printf("  succs :");
            for (uintlen_t b = 0; b < n; ++b) {
              std::printf(" B%u:{", unsigned(b));
              for (uintlen_t t : c.raw_succs[size_t(b)])
                std::printf("%u,", unsigned(t));
              std::printf("}");
            }
            std::printf("\n  entries :");
            for (uintlen_t e : c.entries)
              std::printf(" %u", unsigned(e));
            std::printf("\n  idoms(lib) :");
            for (uintlen_t b = 0; b < n; ++b)
              std::printf(" %d", int(f.idoms_[b]));
            std::printf("\n  ref idom :");
            for (uintlen_t b = 0; b < n; ++b)
              std::printf(" %d", int(ref.idom[size_t(b)]));
            std::printf("\n  writes of var %u :", unsigned(v));
            for (uintlen_t b = 0; b < n; ++b)
              for (const pi_event_t &e : f.events[b])
                if (e.writes && e.var == v)
                  std::printf(" B%u", unsigned(b));
            std::printf("\n  ref phi :");
            for (uintlen_t b : ref_phi[size_t(v)])
              std::printf(" %u", unsigned(b));
            std::printf("\n  got phi :");
            for (uintlen_t b : got_phi[size_t(v)])
              std::printf(" %u", unsigned(b));
            std::printf("\n  DF(lib) :");
            for (uintlen_t x = 0; x < n; ++x) {
              std::printf(" B%u:{", unsigned(x));
              for (uintlen_t y : f.df_.range()[x])
                std::printf("%u,", unsigned(y));
              std::printf("}");
            }
            std::printf("\n");
          }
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
inline int run_test_graph_fuzz_idf_s03_phi_placement(int argc, char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s03_phi_placement", [](fn::fuzz_state_t &st) {
        fn::s01_dominators_from_entries(st); // the s1 round 's filler : st.ref
        fn::s03_phi_placement(st);
      });
}
} // namespace mjz::graph_ns::test_ns

#endif
