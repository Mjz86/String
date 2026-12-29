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

// the s33 round of the graph fuzz campaign .
// part of the split of the graph_fuzz monolith ( session 10 ) ;
// a proper standalone header since the independence round : the
// section carries its own includes ( the shared fuzz harness and
// the std headers it uses ) ; ../graph_fuzz.hpp still pulls every
// section in the monolith order .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_dijkstra_s33_early_exit_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_dijkstra_s33_early_exit_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_graph_gen.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s33_early_exit(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  MJZ_MAYBE_UNUSED const uintlen_t n = st.n;
  MJZ_MAYBE_UNUSED const uintlen_t first_entry = st.first_entry;
  MJZ_MAYBE_UNUSED auto &ref = st.ref;
  MJZ_MAYBE_UNUSED auto &rr = st.rr;
  std::printf("  [s33]\n");
  {
    // 33. the dijkstra early exit round : the events kernel stopped at the
    //     k - th event — every event kind shares the counter , the stopped
    //     run must count exactly k events and keep the entry at zero .
    {
      fuzz_graph_t g = make_fuzz_graph(rng, seed, 2, 10, 4);
      const uintlen_t nc = g.n;
      const uintlen_t entry = g.entries[0];
      const uintlen_t ec = g.succs_f.edge_count();
      std::vector<uint64_t> w(ec);
      for (uintlen_t se = 0; se < ec; ++se)
        w[se] = 1 + g_div.mod(rng(), 40, seed);
      const uint64_t inf = distance_inf<pi_version_v, uint64_t>();
      // the full stream first : every event kind appends its kind tag .
      uintlen_t full_count = 0;
      {
        std::vector<uint64_t> buf(ec + nc, inf);
        auto ev = [&](auto &&...) noexcept {
          full_count++;
          return false;
        };
        calculate_shortest_positive_path_entry_edge_distance_events<
            pi_version_v>(
            std::span<uint64_t>(buf), entry, g.succs_f,
            [&](edge_id_t<pi_version_v> e) noexcept { return w[e.index]; }, ev,
            ev, ev, ev, ev, ev);
      }
      if (full_count == 0)
        fail("dijkstra-early-exit-no-stream", seed);
      // the early exits : stop at the k - th event , k spread over the
      // stream ( the exit fires from every event kind the stream reaches ) .
      for (uintlen_t k = 1; k <= full_count; k += 1 + full_count / 6) {
        std::vector<uint64_t> buf2(ec + nc, inf);
        uintlen_t count = 0;
        auto ev = [&](auto &&...) noexcept { return ++count == k; };
        // the node exit event carries the early exit flag and must echo
        // it back ( the contract ) — an exit at an inner event fires the
        // node exit once more with the flag set , the echo breaks the walk .
        auto ev_exit = [&](uintlen_t, bool was_early) noexcept {
          ++count;
          return was_early || count == k;
        };
        calculate_shortest_positive_path_entry_edge_distance_events<
            pi_version_v>(
            std::span<uint64_t>(buf2), entry, g.succs_f,
            [&](edge_id_t<pi_version_v> e) noexcept { return w[e.index]; }, ev,
            ev_exit, ev, ev, ev, ev);
        // the stopped stream : at most one extra event ( the exit carrying
        // node exit ) , and the early exits really stop early .
        if (count < k || count > k + 1)
          fail("dijkstra-early-exit-count", seed);
        if (k * 2 < full_count && count > 1 + full_count / 2)
          fail("dijkstra-early-exit-not-early", seed);
        if (count < full_count && buf2[entry] != 0)
          fail("dijkstra-early-exit-entry", seed);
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
inline int run_test_graph_fuzz_dijkstra_s33_early_exit(int argc, char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s33_early_exit",
      [](fn::fuzz_state_t &st) { fn::s33_early_exit(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
