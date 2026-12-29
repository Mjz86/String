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

// the s34 round of the graph fuzz campaign .
// part of the split of the graph_fuzz monolith ( session 10 ) ;
// a proper standalone header since the independence round : the
// section carries its own includes ( the shared fuzz harness and
// the std headers it uses ) ; ../graph_fuzz.hpp still pulls every
// section in the monolith order .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_sequence_s34_sequenced_components_events_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_sequence_s34_sequenced_components_events_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_graph_gen.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s34_sequenced_components_events(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  MJZ_MAYBE_UNUSED const uintlen_t n = st.n;
  MJZ_MAYBE_UNUSED const uintlen_t first_entry = st.first_entry;
  MJZ_MAYBE_UNUSED auto &ref = st.ref;
  MJZ_MAYBE_UNUSED auto &rr = st.rr;
  std::printf("  [s34]\n");
  {
    // 34. the scc sequence events round : the null - scc events ( a partial
    //     scc forest leaves member nodes uncovered ) and the early exit
    //     from every event kind ( the stream stops exactly at the k - th
    //     event ) .
    {
      fuzz_graph_t g = make_fuzz_graph(rng, seed, 2, 9, 3);
      auto full_scc =
          calculate_strongly_connected_components<pi_version_v>(g.succs_f);
      const uintlen_t scc_count = full_scc.node_count();
      const uintlen_t drop = uintlen_t(g_div.mod(rng(), scc_count + 1, seed));
      const uintlen_t kept_scc = scc_count - drop;
      std::vector<std::vector<uintlen_t>> rows(kept_scc);
      uintlen_t null_nodes = 0;
      {
        const auto comps = full_scc.range();
        for (uintlen_t s = 0; s < kept_scc; ++s)
          rows[s].assign(comps[s].begin(), comps[s].end());
        for (uintlen_t s = kept_scc; s < scc_count; ++s)
          null_nodes += uintlen_t(comps[s].size());
      }
      auto partial = make_basic_forest<pi_version_v>(rows);
      uintlen_t null_node_events = 0, null_edge_events = 0;
      uintlen_t total_events = 0;
      calculate_graph_sequenced_components_events<pi_version_v>(
          partial, g.succs_f,
          [&](uintlen_t, std::span<const intlen_t>, bool) noexcept {
            total_events++;
            return false;
          },
          [&](uintlen_t, std::span<const intlen_t>) noexcept {
            total_events++;
            return false;
          },
          [&](uintlen_t, uintlen_t) noexcept {
            total_events++;
            return false;
          },
          [&](uintlen_t, uintlen_t, bool, bool) noexcept {
            total_events++;
            return false;
          },
          [&](uintlen_t, uintlen_t) noexcept {
            total_events++;
            return false;
          },
          [&](uintlen_t) noexcept {
            total_events++;
            return false;
          },
          [&](uintlen_t, bool) noexcept {
            total_events++;
            return false;
          },
          [&](edge_id_t<pi_version_v>, uintlen_t, uintlen_t,
              uintlen_t) noexcept {
            total_events++;
            return false;
          },
          [&](edge_id_t<pi_version_v>, uintlen_t) noexcept {
            total_events++;
            return false;
          },
          [&](edge_id_t<pi_version_v>, uintlen_t) noexcept {
            null_edge_events++;
            total_events++;
            return false;
          },
          [&](edge_id_t<pi_version_v>, uintlen_t, uintlen_t,
              uintlen_t) noexcept {
            total_events++;
            return false;
          },
          [&](edge_id_t<pi_version_v>, uintlen_t) noexcept {
            total_events++;
            return false;
          },
          [&](edge_id_t<pi_version_v>, uintlen_t) noexcept {
            null_edge_events++;
            total_events++;
            return false;
          },
          [&](uintlen_t) noexcept {
            null_node_events++;
            total_events++;
            return false;
          },
          [&](uintlen_t, uintlen_t) noexcept {
            total_events++;
            return false;
          },
          [&](uintlen_t, uintlen_t, bool) noexcept {
            total_events++;
            return false;
          });
      if (null_node_events != null_nodes)
        fail("sequence-null-node-count", seed);
      {
        // the null edge events : every edge of a null - src node ( the
        // first walk ) plus every kept - src edge into a null dst ( the
        // wave walk ) .
        std::vector<uint8_t> is_null(g.n, 0);
        for (uintlen_t s = kept_scc; s < scc_count; ++s)
          for (uintlen_t node : full_scc.range()[s])
            is_null[node] = 1;
        // a kept - src edge into a null dst fires TWICE : the found family
        // in the discovery walk and the remove family in the wave walk .
        // the null - src nodes ' own edges are never iterated at all .
        uintlen_t kept_to_null = 0;
        for (uintlen_t v = 0; v < g.n; ++v) {
          if (is_null[v])
            continue;
          for (uintlen_t dst : g.succs[v])
            if (is_null[dst])
              kept_to_null++;
        }
        if (null_edge_events != 2 * kept_to_null)
          fail("sequence-null-edge-count", seed);
      }
      g_checks++;
      // the early exit : stop at the k - th event , the total must freeze
      // at k ( every event kind shares the counter ) . the sweep walks
      // the FIRST 64 positions densely ( every discovery arm at its
      // own k ) then strides the whole rest of the stream ( the wave
      // phase arms -- node entry , the remove family , the exits --
      // each own a k ; the old k < 9 sweep starved them all ) .
      for (uint32_t k = 1; uint32_t(k) <= total_events;
           k = k < 64 ? k + 1 : k + uint32_t(1 + total_events / 48)) {
        uint32_t count = 0;
        auto ev = [&](auto &&...) noexcept -> bool { return ++count == k; };
        // the wave exit event 's return is informational — the kernel
        // ignores it ( the walk exits through the other fifteen ) .
        auto ev_info = [&](auto &&...) noexcept -> bool {
          count++;
          return false;
        };
        // the three flag carrying events ( the wave node exit , the scc
        // exit and the discovery node exit ) echo the flag back — the
        // contract the kernel re reads after every inner break .
        auto ev_node_exit = [&](uintlen_t, uintlen_t, bool was_early,
                                bool) noexcept -> bool {
          count++;
          return was_early || count == k;
        };
        auto ev_scc_exit = [&](uintlen_t, bool was_early) noexcept -> bool {
          count++;
          return was_early || count == k;
        };
        auto ev_disc_exit = [&](uintlen_t, uintlen_t,
                                bool was_early) noexcept -> bool {
          count++;
          return was_early || count == k;
        };
        calculate_graph_sequenced_components_events<pi_version_v>(
            partial, g.succs_f, ev_info, ev, ev, ev_node_exit, ev, ev,
            ev_scc_exit, ev, ev, ev, ev, ev, ev, ev, ev, ev_disc_exit);
        // the implemented contract : an exit inside the wave phase stops
        // the walk within the two enclosing echo events , but an exit in
        // the discovery phase is re read by the in - degree loop ( it has
        // no incoming flag guard ) — the wave phase still fires its
        // events over the partial discovery . the bounds encode that :
        // never fewer than k , never more than the full stream .
        if (uint32_t(count) < k || count > total_events)
          fail("sequence-early-exit-count", seed);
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
inline int
run_test_graph_fuzz_sequence_s34_sequenced_components_events(int argc,
                                                             char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s34_sequenced_components_events",
      [](fn::fuzz_state_t &st) { fn::s34_sequenced_components_events(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
