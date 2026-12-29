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

// the s132 round : THE AUTHOR 'S 4d258cc ASK ( " fuzz test and cocument
// the changes since 84543521837b365169a4b17402f931a70c2802c8 " ) --
// the three changed faces , each against an independent oracle :
//   ( a ) basic_forest_t::make_from_of_edges -- the REVERSE-walk
//       from-array ( from_end shrinking through begin_of_node ) vs the
//       FORWARD oracle ( each node 's row range stamped in node order )
//       + the -1 init discipline ( a well-formed forest owns every
//       edge exactly once , no -1 survivor ) ;
//   ( b ) make_source_of_edges -- the alias identity , bit for bit ;
//   ( c ) the dedup_worklist_t REWORK ( the wrapper DIED , the public
//       face now INHERITS basic_dedup_worklist_t -- the .kernel member
//       is GONE ) + the new pop () alias : the class driven through
//       its inherited face on the FIFO mirror , the pops alternating
//       pop () / pop_next () so BOTH spellings pin the same discipline .
// the degenerate shapes ride the same lambdas : the empty forest , the
// lone node , the no-edge board , the trailing-empty-rows board .
// appended , the stream stays put .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_csr_s132_forest_edge_sources_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_csr_s132_forest_edge_sources_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_oracles.hpp"
#include "../fuzz_seat_main.hpp"
#include "../fuzz_state.hpp"

namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;
using namespace mjz::graph_ns::opt_ns;

// the forward oracle : every node 's edge row stamped in node order .
static std::vector<uintlen_t>
s132_from_oracle_(const traversal_result_t<pi_version_v> &forest) {
  const uintlen_t ec = forest.edge_count();
  std::vector<uintlen_t> want(size_t(ec), uintlen_t(-1));
  const uintlen_t n = forest.node_count();
  for (uintlen_t u = 0; u < n; ++u) {
    const uintlen_t b = forest.begin_of_node(u);
    const uintlen_t e = (u + 1 < n) ? forest.begin_of_node(u + 1) : ec;
    for (uintlen_t edge = b; edge < e; ++edge)
      want[size_t(edge)] = u;
  }
  return want;
}

static void s132_forest_edge_sources(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  MJZ_MAYBE_UNUSED const uintlen_t n = st.n;
  MJZ_MAYBE_UNUSED auto &ref = st.ref;
  MJZ_MAYBE_UNUSED auto &rr = st.rr;
  std::printf("  [s132]\n");
  {
    // ( s132a + s132b ) the from-of-edges pair on the LIVE cfg draw +
    // a fresh board + the degenerate shapes ( the empty forest , the
    // lone node , the no-edge board , the trailing empties ) .
    const auto round = [&](const traversal_result_t<pi_version_v> &forest,
                           const char *tag) noexcept {
      const std::vector<uintlen_t> want = s132_from_oracle_(forest);
      const std::vector<uintlen_t> got = forest.make_from_of_edges();
      if (got != want)
        fail("s132-from-of-edges", seed);
      // the -1 survivor : a well-formed forest owns every edge exactly
      // once -- the init discipline , the reverse walk writes them all .
      for (uintlen_t e = 0; e < forest.edge_count(); ++e)
        if (got[size_t(e)] == uintlen_t(-1))
          fail("s132-from-unwritten", seed);
      // ( s132b ) the alias identity , bit for bit .
      if (forest.make_source_of_edges() != got)
        fail("s132-source-alias", seed);
      g_checks += uintlen_t(forest.edge_count()) + 2;
      (void)tag;
    };
    round(f.succs_f, "cfg");
    {
      fuzz_graph_t g = make_fuzz_graph(rng, seed, 2, 12, 4);
      round(g.succs_f, "fresh");
    }
    { // the degenerate shapes on the same lambda
      traversal_result_t<pi_version_v> empty{};
      round(empty, "empty");
      round(make_basic_forest<pi_version_v>(
                std::vector<std::vector<uintlen_t>>{{}}),
            "lone");
      round(make_basic_forest<pi_version_v>(
                std::vector<std::vector<uintlen_t>>{{}, {}, {}, {}, {}}),
            "no-edges");
      // the trailing empties : the edges live only in the early rows ,
      // the reverse walk must still reach them all .
      round(make_basic_forest<pi_version_v>(
                std::vector<std::vector<uintlen_t>>{{1, 2}, {0}, {}, {}, {}}),
            "trailing-empty");
    }
    // ( s132c ) the dedup rework + the pop alias : the class driven
    // through its INHERITED face on the FIFO mirror , the pops
    // alternating pop () / pop_next () -- both spellings , one law .
    {
      const uintlen_t kn = uintlen_t(2 + g_div.mod(rng(), 6, seed));
      dedup_worklist_t<pi_version_v> wl{kn};
      std::vector<uintlen_t> order{}; // the FIFO mirror
      std::vector<uint8_t> pending(size_t(kn), 0);
      uintlen_t q_head{};
      const uintlen_t steps = uintlen_t(24 + g_div.mod(rng(), 48, seed));
      for (uintlen_t step = 0; step < steps; ++step) {
        if (g_div.mod(rng(), 2, seed)) {
          const uintlen_t id = uintlen_t(g_div.mod(rng(), kn, seed));
          const bool want_new = !pending[size_t(id)];
          if (wl.push(id) != want_new)
            fail("s132-dedup-push", seed);
          if (want_new) {
            pending[size_t(id)] = 1;
            order.push_back(id);
          }
        } else if (wl.has_next()) {
          const uintlen_t want = order[size_t(q_head)];
          ++q_head;
          pending[size_t(want)] = 0;
          // the alternating spelling : the alias + the long form pin
          // the SAME discipline ( FIFO , the flag clears first ) .
          const uintlen_t got = (step & 1) ? wl.pop() : wl.pop_next();
          if (got != want)
            fail("s132-dedup-pop", seed);
          if (wl.size() != order.size() - size_t(q_head))
            fail("s132-dedup-size", seed);
          // the mid-drain re push of the just popped id -- the flag
          // cleared BEFORE the pop returned , the re push re queues .
          if (g_div.mod(rng(), 3, seed) == 0) {
            if (!wl.push(want))
              fail("s132-dedup-repush", seed);
            pending[size_t(want)] = 1;
            order.push_back(want);
          }
        } else if (!wl.is_empty() || wl.size() != 0) {
          fail("s132-dedup-empty-lie", seed);
        }
        if (wl.max_size() != kn)
          fail("s132-dedup-max-size", seed);
        g_checks += 3;
      }
      // drain the rest through the alias alone
      while (wl.has_next()) {
        const uintlen_t want = order[size_t(q_head)];
        ++q_head;
        if (wl.pop() != want)
          fail("s132-dedup-drain", seed);
        g_checks++;
      }
      if (!wl.is_empty() || wl.size() != 0)
        fail("s132-dedup-not-drained", seed);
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
inline int run_test_graph_fuzz_csr_s132_forest_edge_sources(int argc,
                                                            char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s132_forest_edge_sources",
      [](fn::fuzz_state_t &st) { fn::s132_forest_edge_sources(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_fuzz_csr_s132_forest_edge_sources_FILE_
