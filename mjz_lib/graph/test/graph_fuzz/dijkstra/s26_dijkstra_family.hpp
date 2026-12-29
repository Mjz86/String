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

// the s26 round of the graph fuzz campaign .
// part of the split of the graph_fuzz monolith ( session 10 ) ;
// a proper standalone header since the independence round : the
// section carries its own includes ( the shared fuzz harness and
// the std headers it uses ) ; ../graph_fuzz.hpp still pulls every
// section in the monolith order .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_dijkstra_s26_dijkstra_family_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_dijkstra_s26_dijkstra_family_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_graph_gen.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s26_dijkstra_family(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  MJZ_MAYBE_UNUSED const uintlen_t n = st.n;
  MJZ_MAYBE_UNUSED const uintlen_t first_entry = st.first_entry;
  MJZ_MAYBE_UNUSED auto &ref = st.ref;
  MJZ_MAYBE_UNUSED auto &rr = st.rr;
  std::printf("  [s26]\n");
  {
    // 26. the dijkstra family : the parent returning variants against the
    //     Bellman Ford reference , the events kernel 's settle / drop /
    //     select / stale / hit stream against the reference distances , the
    //     early exit contract , the reweight wrapper ( a zero and a {0,1}
    //     potential keep the reduced weights positive , and the reduced
    //     distances telescope : d' = d + p(to) - p(from) ) , and the A star
    //     path ( the walked path length equals the reference shortest
    //     distance , potentials {0,1} with weights >= 2 keep it positive ) .
    {
      fuzz_graph_t g = make_fuzz_graph(rng, seed, 2, 12, 4);
      const uintlen_t nc = g.n;
      const uintlen_t entry = g.entries[0];
      const uintlen_t ec = g.succs_f.edge_count();
      std::vector<uint64_t> w(ec);
      for (uintlen_t se = 0; se < ec; ++se)
        w[se] = 2 + rng() % 48;
      const uint64_t inf = distance_inf<pi_version_v, uint64_t>();
      std::vector<uint64_t> dist(nc, inf);
      dist[entry] = 0;
      for (bool bf = true; bf;) {
        bf = false;
        for (uintlen_t u = 0; u < nc; ++u) {
          if (dist[u] == inf)
            continue;
          for (uintlen_t se : g.succs_f.index_range()[u]) {
            const uintlen_t v = g.succs_f.edges[se];
            if (dist[u] + w[se] < dist[v]) {
              dist[v] = dist[u] + w[se];
              bf = true;
            }
          }
        }
      }
      // the parents returning variant : distances match and every parent
      // edge is tight ( a shortest path tree edge )
      std::vector<uintlen_t> parents{};
      {
        auto [pars, ds] =
            calculate_shortest_positive_path_distanced<pi_version_v>(
                entry, g.succs_f, w);
        parents = std::move(pars);
        for (uintlen_t v = 0; v < nc; ++v)
          if (ds[v] != dist[v])
            fail("dijkstra-distanced-distance", seed);
        g_checks++;
        for (uintlen_t v = 0; v < nc; ++v) {
          if (v == entry || dist[v] == inf) {
            if (parents[v] != uintlen_t(-1))
              fail("dijkstra-parent-of-unreached", seed);
            g_checks++;
            continue;
          }
          bool tight = false;
          for (uintlen_t u = 0; u < nc && !tight; ++u)
            if (dist[u] != inf && parents[v] == u)
              for (auto se : g.succs_f.edge_range()[u])
                if (se.to == v && dist[u] + w[se.index] == dist[v])
                  tight = true;
          if (!tight)
            fail("dijkstra-parent-not-tight", seed);
          g_checks++;
        }
        // the parents only variant is the same kernel : identical parents
        auto pars2 =
            calculate_shortest_positive_path<pi_version_v>(entry, g.succs_f, w);
        for (uintlen_t v = 0; v < nc; ++v)
          if (pars2[v] != parents[v])
            fail("dijkstra-parents-variants-differ", seed);
        g_checks++;
      }
      // the events kernel : the settle order is non decreasing in the final
      // distance , every reachable non entry node is hit exactly once and
      // the hit edge is tight , drops and selects never violate the
      // distance invariant , stale + hit = the pop count
      {
        std::vector<uint64_t> buf(ec + nc, inf);
        std::vector<uintlen_t> settle_order{};
        std::vector<uintlen_t> hit_of(nc, uintlen_t(-1));
        std::vector<uintlen_t> drop_count(nc, 0), select_count(nc, 0);
        uintlen_t pops = 0, stales = 0;
        auto entry_ev = [&](uintlen_t i) noexcept {
          settle_order.push_back(i);
          return false;
        };
        auto exit_ev = [](auto &&...) noexcept { return false; };
        auto drop_ev =
            [&](weighted_edge_id_t<pi_version_v, uint64_t> e) noexcept {
              if (dist[e.from] + w[e.index] < dist[e.to])
                fail("dijkstra-drop-violates-distance", seed);
              drop_count[e.to]++;
              return false;
            };
        auto select_ev =
            [&](weighted_edge_id_t<pi_version_v, uint64_t> e) noexcept {
              if (dist[e.to] > dist[e.from] + w[e.index])
                fail("dijkstra-select-violates-distance", seed);
              select_count[e.to]++;
              return false;
            };
        auto stale_ev = [&](uintlen_t) noexcept {
          stales++;
          return false;
        };
        auto hit_ev = [&](uintlen_t se) noexcept {
          pops++;
          const auto [u, v] = g.succs_f.get_edge_from_to(se);
          if (hit_of[v] != uintlen_t(-1))
            fail("dijkstra-double-hit", seed);
          hit_of[v] = se;
          if (dist[u] + w[se] != dist[v])
            fail("dijkstra-hit-not-tight", seed);
          return false;
        };
        calculate_shortest_positive_path_entry_edge_distance_events<
            pi_version_v>(
            std::span<uint64_t>(buf), entry, g.succs_f,
            [&](edge_id_t<pi_version_v> e) noexcept { return w[e.index]; },
            entry_ev, exit_ev, drop_ev, select_ev, stale_ev, hit_ev);
        for (uintlen_t k = 0; k < settle_order.size(); ++k) {
          const uintlen_t i = settle_order[k];
          if (buf[i] != dist[i])
            fail("dijkstra-events-distance", seed);
          if (dist[i] == inf)
            fail("dijkstra-settles-unreached", seed);
          if (k && dist[settle_order[k - 1]] > dist[i])
            fail("dijkstra-settle-not-monotone", seed);
          g_checks++;
        }
        // the queue accounting : every select is one push and the drained
        // heap pops every push exactly once ( a hit or a stale ) , so the
        // pop events and the select events must balance .
        uintlen_t selects{};
        for (uintlen_t v = 0; v < nc; ++v)
          selects += select_count[v];
        if (stales + pops != selects)
          fail("dijkstra-pop-accounting", seed);
        for (uintlen_t v = 0; v < nc; ++v) {
          const bool expect_hit = v != entry && dist[v] != inf;
          if (expect_hit != (hit_of[v] != uintlen_t(-1)))
            fail("dijkstra-hit-set", seed);
          g_checks++;
        }
        // the early exit at the first entry event : nothing settles but the
        // entry itself stays at zero . the closures are HOISTED : the
        // SAME instantiation also walks a full pass below ( the
        // always-true entry alone keeps the kernel 's whole loop
        // dark ) -- the entry closure reads the flag live .
        {
          std::vector<uint64_t> buf2(ec + nc, inf);
          uintlen_t entries_ev = 0;
          bool stop_now = true;
          auto w_get = [&](edge_id_t<pi_version_v> e) noexcept {
            return w[e.index];
          };
          auto entry_gate = [&](uintlen_t) noexcept {
            entries_ev++;
            return stop_now;
          };
          auto go_on = [](auto &&...) noexcept { return false; };
          calculate_shortest_positive_path_entry_edge_distance_events<
              pi_version_v>(std::span<uint64_t>(buf2), entry, g.succs_f, w_get,
                            entry_gate, go_on, go_on, go_on, go_on, go_on);
          if (entries_ev != 1 || buf2[entry] != 0)
            fail("dijkstra-early-exit-first", seed);
          for (uintlen_t v = 0; v < nc; ++v)
            if (v != entry && buf2[v] != inf)
              fail("dijkstra-early-exit-untouched", seed);
          g_checks++;
          // the same closures over the full walk : the gate opens (
          // the flag flipped live ) , every reachable node settles at
          // its distance .
          stop_now = false;
          std::vector<uint64_t> buf3(ec + nc, inf);
          calculate_shortest_positive_path_entry_edge_distance_events<
              pi_version_v>(std::span<uint64_t>(buf3), entry, g.succs_f, w_get,
                            entry_gate, go_on, go_on, go_on, go_on, go_on);
          for (uintlen_t v = 0; v < nc; ++v)
            if (dist[v] != inf && buf3[v] != dist[v])
              fail("dijkstra-full-walk-distances", seed);
          g_checks++;
        }
      }
      // the reweight wrapper : zero potentials give the plain distances ,
      // {0,1} potentials telescope ( d'[v] == d[v] + p[v] - p[entry] )
      {
        std::vector<uint64_t> p(nc);
        for (uintlen_t v = 0; v < nc; ++v)
          p[v] = rng() % 2;
        std::vector<uint64_t> buf(ec + nc, inf);
        calculate_shortest_positive_path_entry_edge_distance_reweight<
            pi_version_v>(
            std::span<uint64_t>(buf), entry, g.succs_f, w, p,
            [](auto &&...) noexcept { return false; },
            [](auto &&...) noexcept { return false; },
            [](auto &&...) noexcept { return false; },
            [](auto &&...) noexcept { return false; },
            [](auto &&...) noexcept { return false; },
            [](auto &&...) noexcept { return false; });
        for (uintlen_t v = 0; v < nc; ++v) {
          const uint64_t want =
              dist[v] == inf ? inf : dist[v] + p[v] - p[entry];
          if (buf[v] != want)
            fail("dijkstra-reweight-telescoping", seed);
          g_checks++;
        }
        std::vector<uint64_t> zeros(nc, 0);
        std::vector<uint64_t> buf2(ec + nc, inf);
        calculate_shortest_positive_path_entry_edge_distance_reweight<
            pi_version_v>(
            std::span<uint64_t>(buf2), entry, g.succs_f, w, zeros,
            [](auto &&...) noexcept { return false; },
            [](auto &&...) noexcept { return false; },
            [](auto &&...) noexcept { return false; },
            [](auto &&...) noexcept { return false; },
            [](auto &&...) noexcept { return false; },
            [](auto &&...) noexcept { return false; });
        for (uintlen_t v = 0; v < nc; ++v)
          if (buf2[v] != dist[v])
            fail("dijkstra-reweight-zero-potential", seed);
        g_checks++;
      }
      // the A star path : the walked path length equals the reference
      // shortest distance ( {0,1} potentials keep the reduced weights
      // positive because every weight is >= 2 ) ; an unreachable exit
      // yields the empty path
      {
        const uintlen_t exit_i = uintlen_t(g_div.mod(rng(), nc, seed));
        std::vector<uint64_t> p(nc);
        for (uintlen_t v = 0; v < nc; ++v)
          p[v] = rng() % 2;
        auto path = calculate_A_start_path<pi_version_v>(entry, exit_i,
                                                         g.succs_f, w, p);
        if (dist[exit_i] == inf) {
          if (!path.empty())
            fail("dijkstra-astar-unreachable-path", seed);
          g_checks++;
        } else if (exit_i == entry) {
          if (!path.empty())
            fail("dijkstra-astar-self-path", seed);
          g_checks++;
        } else {
          uint64_t len = 0;
          uintlen_t at = entry;
          for (uintlen_t k = 0; k < path.size(); ++k) {
            const uintlen_t se = path[k];
            const auto [u, v] = g.succs_f.get_edge_from_to(se);
            if (u != at)
              fail("dijkstra-astar-path-not-walkable", seed);
            len += w[se];
            at = v;
          }
          if (at != exit_i)
            fail("dijkstra-astar-path-not-to-exit", seed);
          if (len != dist[exit_i])
            fail("dijkstra-astar-not-shortest", seed);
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
inline int run_test_graph_fuzz_dijkstra_s26_dijkstra_family(int argc,
                                                            char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s26_dijkstra_family",
      [](fn::fuzz_state_t &st) { fn::s26_dijkstra_family(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
