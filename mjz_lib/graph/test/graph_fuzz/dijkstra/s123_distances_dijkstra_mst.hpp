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
SOFTWARE.*/

// s123_distances_dijkstra_mst.hpp -- THE SHORTEST-PATH / MST LEFTOVERS
// ROUND : the distance faces ( opt/distances.hpp -- the bellman family
// with its full poison rule , the floyd matrix , the dag wave pass , the
// unweighted eccentricities , every events face + its range twin ) , the
// dijkstra family ( dijkstra_shortest_path.hpp -- distance_inf , the
// events kernel with the settle / drop / select / stale / hit stream
// accounting , the impl_ engine with its select stream , the entry-edge
// / distanced / parents faces ) , the A star round ( dijkstra_A_start.hpp
// -- the reweight wrapper with its telescoping potentials ,
// calculate_A_start_path over admissible consistent heuristics ; the two
// private proxy helpers -- proxy::proxy + proxy::xor_inf -- have no
// public caller of their own : they are the xor-coded distance range
// EVERY A star call builds , so the ( s123g ) + ( s123j ) arms exercise
// them through that face ) and the mst kernels ( opt/mst.hpp -- kruskal
// + prim + boruvka , the events faces with their pick streams + the
// range twins ) -- every arm a plain-C++ differential against my own
// Bellman-Ford / Floyd / BFS / Kruskal mirrors over small random
// weighted boards : zero weights , negative boards , parallel arcs ,
// self loops , junk arcs , the disconnected / empty / single-node draws .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_dijkstra_s123_distances_dijkstra_mst_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_dijkstra_s123_distances_dijkstra_mst_FILE_

#include "../../../csr.hpp"
#include "../../../dijkstra_A_start.hpp"
#include "../../../dijkstra_shortest_path.hpp"
#include "../../../opt/distances.hpp"
#include "../../../opt/mst.hpp"
#include "../fuzz_common.hpp"
#include "../fuzz_graph_gen.hpp"
#include "../fuzz_oracles.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s123_distances_dijkstra_mst(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  MJZ_MAYBE_UNUSED const uintlen_t n = st.n;
  MJZ_MAYBE_UNUSED const uintlen_t first_entry = st.first_entry;
  MJZ_MAYBE_UNUSED auto &ref = st.ref;
  MJZ_MAYBE_UNUSED auto &rr = st.rr;
  using namespace mjz::graph_ns::opt_ns;
  std::printf("  [s123]\n");

  // the shared dijkstra board : nn 2..8 nodes , self loops + parallel
  // arcs legal ( the targets always < nn -- the events kernel indexes
  // the distance rows by the raw target , junk would be UB not a face
  // here , the junk diet lives in the mst + distances arms ) , weights
  // uint64 with zeros legal ( the negative-free zero face )
  const uintlen_t nn = uintlen_t(2 + g_div.mod(rng(), 7, seed));
  std::vector<std::vector<uintlen_t>> rows((size_t)(nn));
  for (uintlen_t u = 0; u < nn; ++u) {
    const uintlen_t out = uintlen_t(g_div.mod(rng(), 5, seed));
    for (uintlen_t k = 0; k < out; ++k)
      rows[size_t(u)].push_back(uintlen_t(g_div.mod(rng(), nn, seed)));
  }
  auto g = make_basic_forest<pi_version_v>(rows);
  const uintlen_t ec = g.edge_count();
  std::vector<uint64_t> w((size_t)(ec));
  for (auto &&wi : w)
    wi = uint64_t(g_div.mod(rng(), 9, seed)); // 0..8 : zero weights legal
  const uintlen_t entry = uintlen_t(g_div.mod(rng(), nn, seed));
  const uint64_t inf = distance_inf<pi_version_v, uint64_t>();

  // my own Bellman-Ford mirror ( the plain-C++ oracle , uint64 + the
  // inf sentinel )
  auto bf_mirror = [&](const std::vector<uint64_t> &ww, uintlen_t src) {
    std::vector<uint64_t> d((size_t)(nn), inf);
    d[size_t(src)] = 0;
    for (bool again = true; again;) {
      again = false;
      for (uintlen_t u = 0; u < nn; ++u) {
        if (d[size_t(u)] == inf)
          continue;
        for (auto eid : g.edge_range()[u]) {
          const uintlen_t v = eid.to;
          if (d[size_t(u)] + ww[size_t(eid.index)] < d[size_t(v)]) {
            d[size_t(v)] = d[size_t(u)] + ww[size_t(eid.index)];
            again = true;
          }
        }
      }
    }
    return d;
  };
  const std::vector<uint64_t> dist = bf_mirror(w, entry);

  // ( s123a ) the distance_inf family : the sentinels themselves , the
  // uints as the all-ones pattern , the floats as the true infinities
  {
    if (distance_inf<pi_version_v, uint64_t>() != ~uint64_t(0))
      fail("distance-inf-uint64", seed);
    if (distance_inf<pi_version_v, uint32_t>() != ~uint32_t(0))
      fail("distance-inf-uint32", seed);
    if (std::bit_cast<uint32_t>(distance_inf<pi_version_v, float>()) !=
        std::bit_cast<uint32_t>(std::numeric_limits<float>::infinity()))
      fail("distance-inf-float", seed);
    if (std::bit_cast<uint64_t>(distance_inf<pi_version_v, double>()) !=
        std::bit_cast<uint64_t>(std::numeric_limits<double>::infinity()))
      fail("distance-inf-double", seed);
    g_checks += 4;
  }

  // ( s123b ) the entry-edge distance face vs the mirror + the same
  // face over the harness board ( the st graph , its own fresh weights )
  {
    const auto d1 =
        calculate_shortest_positive_path_entry_edge_distance<pi_version_v>(
            entry, g, w);
    if (d1.size() != size_t(ec + nn))
      fail("entry-edge-shape", seed);
    for (uintlen_t v = 0; v < nn; ++v) {
      if (d1[size_t(v)] != dist[size_t(v)])
        fail("entry-edge-vs-mirror", seed);
      g_checks++;
    }
  }
  {
    const uintlen_t hn = n;
    const uintlen_t hec = f.succs_f.edge_count();
    std::vector<uint64_t> hw((size_t)(hec));
    for (auto &&wi : hw)
      wi = uint64_t(1 + g_div.mod(rng(), 50, seed));
    std::vector<uint64_t> hd = std::vector<uint64_t>(size_t(hn), inf);
    hd[size_t(first_entry)] = 0;
    for (bool again = true; again;) {
      again = false;
      for (uintlen_t u = 0; u < hn; ++u) {
        if (hd[size_t(u)] == inf)
          continue;
        for (auto eid : f.succs_f.edge_range()[u]) {
          const uintlen_t v = eid.to;
          if (hd[size_t(u)] + hw[size_t(eid.index)] < hd[size_t(v)]) {
            hd[size_t(v)] = hd[size_t(u)] + hw[size_t(eid.index)];
            again = true;
          }
        }
      }
    }
    const auto hlib =
        calculate_shortest_positive_path_entry_edge_distance<pi_version_v>(
            first_entry, f.succs_f, hw);
    for (uintlen_t v = 0; v < hn; ++v) {
      if (hlib[size_t(v)] != hd[size_t(v)])
        fail("entry-edge-harness-board", seed);
      g_checks++;
    }
  }

  // ( s123c ) the parents faces : the distanced twin ( the distances +
  // the tightness of every parent edge ) , the parents-only variant ,
  // and the impl_ engine driven direct -- its select stream must carry
  // the true weights on the weighted ids
  {
    auto [pars, ds] =
        calculate_shortest_positive_path_distanced<pi_version_v>(entry, g, w);
    for (uintlen_t v = 0; v < nn; ++v) {
      if (ds[size_t(v)] != dist[size_t(v)])
        fail("distanced-distance", seed);
      g_checks++;
    }
    for (uintlen_t v = 0; v < nn; ++v) {
      if (v == entry || dist[size_t(v)] == inf) {
        if (pars[size_t(v)] != uintlen_t(-1))
          fail("distanced-parent-of-unreached", seed);
        g_checks++;
        continue;
      }
      bool tight = false;
      for (uintlen_t u = 0; u < nn && !tight; ++u)
        if (dist[size_t(u)] != inf && pars[size_t(v)] == u)
          for (auto eid : g.edge_range()[u])
            if (eid.to == v &&
                dist[size_t(u)] + w[size_t(eid.index)] == dist[size_t(v)])
              tight = true;
      if (!tight)
        fail("distanced-parent-not-tight", seed);
      g_checks++;
    }
    const auto pars2 =
        calculate_shortest_positive_path<pi_version_v>(entry, g, w);
    for (uintlen_t v = 0; v < nn; ++v) {
      if (pars2[size_t(v)] != pars[size_t(v)])
        fail("parents-variants-differ", seed);
      g_checks++;
    }
    uintlen_t selects{};
    const auto d3 =
        calculate_shortest_positive_path_distanced_impl_<pi_version_v>(
            entry, g, w,
            [&](weighted_edge_id_t<pi_version_v, uint64_t> we) noexcept {
              if (we.weight != w[size_t(we.index)])
                fail("impl-select-weight", seed);
              selects++;
              return false;
            });
    for (uintlen_t v = 0; v < nn; ++v) {
      if (d3[size_t(v)] != dist[size_t(v)])
        fail("impl-distance", seed);
      g_checks++;
    }
    uintlen_t reached = 0;
    for (uintlen_t v = 0; v < nn; ++v)
      if (v != entry && dist[size_t(v)] != inf)
        reached++;
    if (selects < reached)
      fail("impl-select-count", seed);
    g_checks++;
  }

  // ( s123d ) the events kernel : the settle order is non-decreasing in
  // the final distance , every reached non-entry node is hit exactly
  // once with a tight edge , the drop / select candidates never beat
  // the final distances , the pops balance the pushes
  {
    std::vector<uint64_t> buf((size_t)(ec + nn), inf);
    std::vector<uintlen_t> settle{};
    std::vector<uintlen_t> hit_of((size_t)(nn), uintlen_t(-1));
    uintlen_t stales = 0, pops = 0, selects = 0;
    auto entry_ev = [&](uintlen_t i) noexcept {
      settle.push_back(i);
      return false;
    };
    auto exit_ev = [](auto &&...) noexcept { return false; };
    auto drop_ev = [&](weighted_edge_id_t<pi_version_v, uint64_t> e) noexcept {
      if (dist[size_t(e.from)] + w[size_t(e.index)] < dist[size_t(e.to)])
        fail("events-drop-beats-final", seed);
      return false;
    };
    auto select_ev =
        [&](weighted_edge_id_t<pi_version_v, uint64_t> e) noexcept {
          if (dist[size_t(e.to)] > dist[size_t(e.from)] + w[size_t(e.index)])
            fail("events-select-beats-final", seed);
          selects++;
          return false;
        };
    auto stale_ev = [&](uintlen_t) noexcept {
      stales++;
      return false;
    };
    auto hit_ev = [&](uintlen_t se) noexcept {
      pops++;
      const auto [u, v] = g.get_edge_from_to(se);
      if (hit_of[size_t(v)] != uintlen_t(-1))
        fail("events-double-hit", seed);
      hit_of[size_t(v)] = se;
      if (dist[size_t(u)] + w[size_t(se)] != dist[size_t(v)])
        fail("events-hit-not-tight", seed);
      return false;
    };
    calculate_shortest_positive_path_entry_edge_distance_events<pi_version_v>(
        std::span<uint64_t>(buf), entry, g,
        [&](edge_id_t<pi_version_v> e) noexcept { return w[size_t(e.index)]; },
        entry_ev, exit_ev, drop_ev, select_ev, stale_ev, hit_ev);
    for (uintlen_t k = 0; k < settle.size(); ++k) {
      const uintlen_t i = settle[size_t(k)];
      if (buf[size_t(i)] != dist[size_t(i)])
        fail("events-distance", seed);
      if (dist[size_t(i)] == inf)
        fail("events-settles-unreached", seed);
      if (k && dist[size_t(settle[size_t(k - 1)])] > dist[size_t(i)])
        fail("events-settle-not-monotone", seed);
      g_checks++;
    }
    if (stales + pops != selects)
      fail("events-pop-accounting", seed);
    g_checks++;
    for (uintlen_t v = 0; v < nn; ++v) {
      const bool expect_hit = v != entry && dist[size_t(v)] != inf;
      if (expect_hit != (hit_of[size_t(v)] != uintlen_t(-1)))
        fail("events-hit-set", seed);
      g_checks++;
    }
  }

  // ( s123e ) the negative-free zero-weight board : every weight 0 ,
  // the reachable read 0 and the rest the inf sentinel
  {
    std::vector<uint64_t> zw((size_t)(ec), 0);
    const std::vector<uint64_t> zm = bf_mirror(zw, entry);
    const auto zd =
        calculate_shortest_positive_path_entry_edge_distance<pi_version_v>(
            entry, g, zw);
    for (uintlen_t v = 0; v < nn; ++v) {
      if (zd[size_t(v)] != zm[size_t(v)])
        fail("zero-weight-distance", seed);
      g_checks++;
    }
  }

  // ( s123f ) the reweight wrapper : the zero potential is the plain
  // answer , the {0,1} potential telescopes ( the weights >= 2 board
  // keeps the reduced weights positive -- d' = d + p[v] - p[entry] )
  {
    std::vector<uint64_t> w2((size_t)(ec));
    for (auto &&wi : w2)
      wi = uint64_t(2 + g_div.mod(rng(), 8, seed));
    const std::vector<uint64_t> d2 = bf_mirror(w2, entry);
    std::vector<uint64_t> zeros((size_t)(nn), 0);
    std::vector<uint64_t> buf((size_t)(ec + nn), inf);
    calculate_shortest_positive_path_entry_edge_distance_reweight<pi_version_v>(
        std::span<uint64_t>(buf), entry, g, w2, zeros,
        [](auto &&...) noexcept { return false; },
        [](auto &&...) noexcept { return false; },
        [](auto &&...) noexcept { return false; },
        [](auto &&...) noexcept { return false; },
        [](auto &&...) noexcept { return false; },
        [](auto &&...) noexcept { return false; });
    for (uintlen_t v = 0; v < nn; ++v) {
      if (buf[size_t(v)] != d2[size_t(v)])
        fail("reweight-zero-potential", seed);
      g_checks++;
    }
    std::vector<uint64_t> pot((size_t)(nn));
    for (auto &&pv : pot)
      pv = uint64_t(g_div.mod(rng(), 2, seed));
    std::vector<uint64_t> buf2((size_t)(ec + nn), inf);
    calculate_shortest_positive_path_entry_edge_distance_reweight<pi_version_v>(
        std::span<uint64_t>(buf2), entry, g, w2, pot,
        [](auto &&...) noexcept { return false; },
        [](auto &&...) noexcept { return false; },
        [](auto &&...) noexcept { return false; },
        [](auto &&...) noexcept { return false; },
        [](auto &&...) noexcept { return false; },
        [](auto &&...) noexcept { return false; });
    for (uintlen_t v = 0; v < nn; ++v) {
      const uint64_t want = d2[size_t(v)] == inf
                                ? inf
                                : d2[size_t(v)] + pot[size_t(v)] - pot[entry];
      if (buf2[size_t(v)] != want)
        fail("reweight-telescoping", seed);
      g_checks++;
    }
  }

  // ( s123g ) the A star face : the potentials are TRUE admissible
  // consistent heuristics ( the exact remaining distance , its floor
  // half , and the all-zero -- the plain dijkstra equality ) -- the
  // walked path 's weight sum must equal the plain answer ; the two
  // private proxy helpers ( proxy::proxy + proxy::xor_inf -- the
  // xor-coded distance range ) are THIS face 's own plumbing , so every
  // call below runs them
  {
    const uintlen_t exit_i = uintlen_t(g_div.mod(rng(), nn, seed));
    // my reversed board : the distances TO the exit ( my own mirror )
    std::vector<std::vector<std::pair<uintlen_t, uint64_t>>> rrows(
        (size_t)(nn));
    for (uintlen_t u = 0; u < nn; ++u)
      for (auto eid : g.edge_range()[u])
        rrows[size_t(eid.to)].push_back({u, w[size_t(eid.index)]});
    std::vector<uint64_t> dexit((size_t)(nn), inf);
    dexit[size_t(exit_i)] = 0;
    for (bool again = true; again;) {
      again = false;
      for (uintlen_t x = 0; x < nn; ++x) {
        if (dexit[size_t(x)] == inf)
          continue;
        for (auto [y, wy] : rrows[size_t(x)])
          if (dexit[size_t(x)] + wy < dexit[size_t(y)]) {
            dexit[size_t(y)] = dexit[size_t(x)] + wy;
            again = true;
          }
      }
    }
    if (dexit[size_t(entry)] != dist[size_t(exit_i)])
      fail("astar-two-mirrors-disagree", seed);
    g_checks++;
    constexpr uint64_t big_v = uint64_t(1) << 40; // the unreached potential
    const auto run_astar = [&](std::vector<uint64_t> &pott) {
      return calculate_A_start_path<pi_version_v>(entry, exit_i, g, w, pott);
    };
    const auto check_path = [&](const std::vector<uintlen_t> &path) {
      uint64_t len = 0;
      uintlen_t at = entry;
      for (uintlen_t k = 0; k < path.size(); ++k) {
        const uintlen_t se = path[size_t(k)];
        const auto [u, v] = g.get_edge_from_to(se);
        if (u != at)
          fail("astar-not-walkable", seed);
        len += w[size_t(se)];
        at = v;
      }
      if (at != exit_i)
        fail("astar-not-to-exit", seed);
      if (len != dist[size_t(exit_i)])
        fail("astar-not-shortest", seed);
      g_checks++;
    };
    // the exact potential ( admissible + consistent by the triangle ,
    // the unreached cluster keeps the consistency : no successor of an
    // unreached node reaches the exit )
    {
      std::vector<uint64_t> pott((size_t)(nn));
      for (uintlen_t v = 0; v < nn; ++v)
        pott[size_t(v)] = dexit[size_t(v)] == inf ? big_v : dexit[size_t(v)];
      const auto path = run_astar(pott);
      if (dist[size_t(exit_i)] == inf || entry == exit_i) {
        if (!path.empty())
          fail("astar-exact-degenerate", seed);
        g_checks++;
      } else
        check_path(path);
    }
    // the floor-half potential ( still consistent , still admissible )
    {
      std::vector<uint64_t> pott((size_t)(nn));
      for (uintlen_t v = 0; v < nn; ++v)
        pott[size_t(v)] =
            dexit[size_t(v)] == inf ? big_v / 2 : dexit[size_t(v)] / 2;
      const auto path = run_astar(pott);
      if (dist[size_t(exit_i)] == inf || entry == exit_i) {
        if (!path.empty())
          fail("astar-half-degenerate", seed);
        g_checks++;
      } else
        check_path(path);
    }
    // the zero potential -- the plain dijkstra equality
    {
      std::vector<uint64_t> pott((size_t)(nn), 0);
      const auto path = run_astar(pott);
      if (dist[size_t(exit_i)] == inf || entry == exit_i) {
        if (!path.empty())
          fail("astar-zero-degenerate", seed);
        g_checks++;
      } else
        check_path(path);
    }
  }

  // ( s123h ) the distances family on the negative board : my own
  // Floyd as the all-pairs oracle , the bellman faces against the full
  // poison rule ( the on-cycle set off my diagonal , the flood = the
  // forward reach of the source-reached on-cycle nodes ) , the dag
  // faces on the acyclic twin ( negatives legal , my plain BF the
  // oracle -- a different method than the wave pass ) , the
  // eccentricities against my per-source BFS sweep
  {
    std::vector<int64_t> wneg((size_t)(ec));
    for (auto &&wi : wneg)
      wi = int64_t(g_div.mod(rng(), 21, seed)) - 10; // negatives legal
    constexpr int64_t unreached_v = 0x7fffffffffffffff;
    // my own Floyd ( the independent all-pairs oracle )
    std::vector<int64_t> ap((size_t)(nn)*size_t(nn), unreached_v);
    for (uintlen_t u = 0; u < nn; ++u)
      ap[size_t(u) * size_t(nn) + size_t(u)] = 0;
    for (auto eid_row : g.edge_range())
      for (auto eid : eid_row)
        if (wneg[size_t(eid.index)] <
            ap[size_t(eid.from) * size_t(nn) + size_t(eid.to)])
          ap[size_t(eid.from) * size_t(nn) + size_t(eid.to)] =
              wneg[size_t(eid.index)];
    for (uintlen_t k = 0; k < nn; ++k)
      for (uintlen_t i = 0; i < nn; ++i) {
        if (ap[size_t(i) * size_t(nn) + size_t(k)] == unreached_v)
          continue;
        for (uintlen_t j = 0; j < nn; ++j) {
          if (ap[size_t(k) * size_t(nn) + size_t(j)] == unreached_v)
            continue;
          if (ap[size_t(i) * size_t(nn) + size_t(k)] +
                  ap[size_t(k) * size_t(nn) + size_t(j)] <
              ap[size_t(i) * size_t(nn) + size_t(j)])
            ap[size_t(i) * size_t(nn) + size_t(j)] =
                ap[size_t(i) * size_t(nn) + size_t(k)] +
                ap[size_t(k) * size_t(nn) + size_t(j)];
        }
      }
    const bool neg_cycle = [&] {
      for (uintlen_t u = 0; u < nn; ++u)
        if (ap[size_t(u) * size_t(nn) + size_t(u)] < 0)
          return true;
      return false;
    }();
    // the floyd faces : the events settle stream rides the row order ,
    // the range twin agrees , the flag is my diagonal 's own
    {
      std::vector<std::pair<uintlen_t, int64_t>> stream{};
      const auto allp = calculate_all_pairs_shortest_paths_events<pi_version_v>(
          g,
          [&](edge_id_t<pi_version_v> e) noexcept {
            return wneg[size_t(e.index)];
          },
          [&](uintlen_t u, int64_t d) noexcept { stream.push_back({u, d}); });
      if (allp.dist.size() != size_t(nn) * size_t(nn))
        fail("floyd-shape", seed);
      if (allp.has_negative_cycle != neg_cycle)
        fail("floyd-negative-cycle-flag", seed);
      g_checks += 2;
      if (stream.size() != size_t(nn) * size_t(nn))
        fail("floyd-settle-count", seed);
      for (uintlen_t s = 0; s < nn; ++s)
        for (uintlen_t u = 0; u < nn; ++u) {
          const size_t at = size_t(s) * size_t(nn) + size_t(u);
          if (stream[at].first != u || stream[at].second != allp.dist[at])
            fail("floyd-settle-stream", seed);
        }
      g_checks++;
      if (!neg_cycle)
        for (uintlen_t i = 0; i < size_t(nn) * size_t(nn); ++i)
          if (allp.dist[size_t(i)] != ap[size_t(i)])
            fail("floyd-vs-own-floyd", seed);
      g_checks++;
      const auto allp2 =
          calculate_all_pairs_shortest_paths<pi_version_v>(g, wneg);
      if (allp2.dist != allp.dist ||
          allp2.has_negative_cycle != allp.has_negative_cycle)
        fail("floyd-range-vs-events", seed);
      g_checks++;
    }
    // the bellman faces : the poison oracle + the events twin
    {
      std::vector<uint8_t> onc((size_t)(nn), 0);
      for (uintlen_t u = 0; u < nn; ++u)
        onc[size_t(u)] = ap[size_t(u) * size_t(nn) + size_t(u)] < 0
                             ? uint8_t(1)
                             : uint8_t(0);
      const auto reach_from = [&](std::vector<uintlen_t> seeds) {
        std::vector<uint8_t> seen((size_t)(nn), 0);
        std::vector<uintlen_t> work{};
        for (uintlen_t s : seeds)
          if (!seen[size_t(s)]) {
            seen[size_t(s)] = 1;
            work.push_back(s);
          }
        for (uintlen_t qh = 0; qh < work.size(); ++qh)
          for (uintlen_t v : rows[size_t(work[size_t(qh)])])
            if (!seen[size_t(v)]) {
              seen[size_t(v)] = 1;
              work.push_back(v);
            }
        return seen;
      };
      for (uintlen_t src = 0; src < nn; ++src) {
        const std::vector<uintlen_t> srcs{src};
        const auto rsrc = reach_from(srcs);
        std::vector<uintlen_t> cseeds{};
        for (uintlen_t cc = 0; cc < nn; ++cc)
          if (onc[size_t(cc)] && rsrc[size_t(cc)])
            cseeds.push_back(cc);
        const auto flood = reach_from(cseeds);
        const auto bfr =
            calculate_shortest_path_maybe_negative<pi_version_v>(src, g, wneg);
        if (bfr.dist.size() != size_t(nn))
          fail("bellman-shape", seed);
        if (bfr.has_negative_cycle != !cseeds.empty())
          fail("bellman-negative-cycle-flag", seed);
        for (uintlen_t v = 0; v < nn; ++v) {
          const int64_t want = flood[size_t(v)]
                                   ? unreached_v
                                   : ap[size_t(src) * size_t(nn) + size_t(v)];
          if (bfr.dist[size_t(v)] != want)
            fail("bellman-vs-poison-oracle", seed);
          g_checks++;
        }
        g_checks++;
      }
      // the events twin : the settle stream + the range agreement
      {
        const uintlen_t src = uintlen_t(g_div.mod(rng(), nn, seed));
        std::vector<std::pair<uintlen_t, int64_t>> stream{};
        const auto bfe =
            calculate_shortest_path_maybe_negative_events<pi_version_v>(
                src, g,
                [&](edge_id_t<pi_version_v> e) noexcept {
                  return wneg[size_t(e.index)];
                },
                [&](uintlen_t u, int64_t d) noexcept {
                  stream.push_back({u, d});
                });
        if (stream.size() != size_t(nn))
          fail("bellman-settle-count", seed);
        for (uintlen_t u = 0; u < nn; ++u)
          if (stream[size_t(u)].first != u ||
              stream[size_t(u)].second != bfe.dist[size_t(u)])
            fail("bellman-settle-stream", seed);
        g_checks++;
        const auto bfr =
            calculate_shortest_path_maybe_negative<pi_version_v>(src, g, wneg);
        if (bfr.dist != bfe.dist ||
            bfr.has_negative_cycle != bfe.has_negative_cycle)
          fail("bellman-range-vs-events", seed);
        g_checks++;
      }
    }
    // the dag faces : the acyclic twin ( u < v only , duplicates legal )
    // -- negatives legal , my plain BF mirror the oracle
    {
      std::vector<std::vector<uintlen_t>> drows((size_t)(nn));
      for (uintlen_t u = 0; u + 1 < nn; ++u) {
        const uintlen_t out = uintlen_t(g_div.mod(rng(), 3, seed));
        for (uintlen_t k = 0; k < out; ++k)
          drows[size_t(u)].push_back(
              uintlen_t(1 + u + g_div.mod(rng(), nn - 1 - u, seed)));
      }
      auto dg = make_basic_forest<pi_version_v>(drows);
      std::vector<int64_t> dw((size_t)(dg.edge_count()));
      for (auto &&wi : dw)
        wi = int64_t(g_div.mod(rng(), 21, seed)) - 10;
      for (uintlen_t src = 0; src < nn; ++src) {
        std::vector<int64_t> m((size_t)(nn), unreached_v);
        m[size_t(src)] = 0;
        for (bool again = true; again;) {
          again = false;
          for (uintlen_t u = 0; u < nn; ++u) {
            if (m[size_t(u)] == unreached_v)
              continue;
            for (auto eid : dg.edge_range()[u])
              if (m[size_t(u)] + dw[size_t(eid.index)] < m[size_t(eid.to)]) {
                m[size_t(eid.to)] = m[size_t(u)] + dw[size_t(eid.index)];
                again = true;
              }
          }
        }
        const auto dsp =
            calculate_dag_shortest_paths<pi_version_v>(src, dg, dw);
        if (dsp.size() != size_t(nn))
          fail("dag-shape", seed);
        for (uintlen_t v = 0; v < nn; ++v)
          if (dsp[size_t(v)] != m[size_t(v)])
            fail("dag-vs-bf-mirror", seed);
        g_checks++;
      }
      // the events twin + the settle stream
      {
        const uintlen_t src = uintlen_t(g_div.mod(rng(), nn, seed));
        std::vector<std::pair<uintlen_t, int64_t>> stream{};
        const auto de = calculate_dag_shortest_paths_events<pi_version_v>(
            src, dg,
            [&](edge_id_t<pi_version_v> e) noexcept {
              return dw[size_t(e.index)];
            },
            [&](uintlen_t u, int64_t d) noexcept { stream.push_back({u, d}); });
        if (stream.size() != size_t(nn))
          fail("dag-settle-count", seed);
        for (uintlen_t u = 0; u < nn; ++u)
          if (stream[size_t(u)].first != u ||
              stream[size_t(u)].second != de[size_t(u)])
            fail("dag-settle-stream", seed);
        g_checks++;
        const auto dr = calculate_dag_shortest_paths<pi_version_v>(src, dg, dw);
        if (dr != de)
          fail("dag-range-vs-events", seed);
        g_checks++;
      }
    }
    // the eccentricity faces : unweighted , my per-source BFS sweep
    {
      std::vector<std::pair<uintlen_t, uintlen_t>> stream{};
      const auto ev = calculate_eccentricities_unweighted_events<pi_version_v>(
          g,
          [&](uintlen_t u, uintlen_t e) noexcept { stream.push_back({u, e}); });
      const auto er = calculate_eccentricities_unweighted<pi_version_v>(g);
      if (er.eccentricity != ev.eccentricity || er.diameter != ev.diameter ||
          er.radius != ev.radius || er.center != ev.center)
        fail("ecc-range-vs-events", seed);
      g_checks++;
      if (stream.size() != size_t(nn))
        fail("ecc-settle-count", seed);
      for (uintlen_t u = 0; u < nn; ++u)
        if (stream[size_t(u)].first != u ||
            stream[size_t(u)].second != er.eccentricity[size_t(u)])
          fail("ecc-settle-stream", seed);
      g_checks++;
      std::vector<uintlen_t> want((size_t)(nn), none_v);
      for (uintlen_t src = 0; src < nn; ++src) {
        std::vector<uintlen_t> lvl((size_t)(nn), none_v);
        std::vector<uintlen_t> work{src};
        lvl[size_t(src)] = 0;
        for (uintlen_t qh = 0; qh < work.size(); ++qh)
          for (uintlen_t v : rows[size_t(work[size_t(qh)])])
            if (lvl[size_t(v)] == none_v) {
              lvl[size_t(v)] = lvl[size_t(work[size_t(qh)])] + 1;
              work.push_back(v);
            }
        uintlen_t far = 0;
        bool all = true;
        for (uintlen_t v = 0; v < nn; ++v) {
          if (lvl[size_t(v)] == none_v)
            all = false; // an unreachable pair poisons the whole row
          else if (lvl[size_t(v)] > far)
            far = lvl[size_t(v)];
        }
        want[size_t(src)] = all ? far : none_v;
      }
      for (uintlen_t u = 0; u < nn; ++u)
        if (er.eccentricity[size_t(u)] != want[size_t(u)])
          fail("ecc-vs-bfs", seed);
      g_checks++;
      uintlen_t dmax = 0, rmin = none_v;
      bool any_finite = false;
      for (uintlen_t u = 0; u < nn; ++u) {
        if (want[size_t(u)] == none_v)
          continue;
        any_finite = true;
        if (want[size_t(u)] > dmax)
          dmax = want[size_t(u)];
        if (rmin == none_v || want[size_t(u)] < rmin)
          rmin = want[size_t(u)];
      }
      if (!any_finite) {
        dmax = none_v;
        rmin = none_v;
      }
      if (er.diameter != dmax || er.radius != rmin)
        fail("ecc-diameter-radius", seed);
      std::vector<uintlen_t> center{};
      for (uintlen_t u = 0; u < nn; ++u)
        if (rmin != none_v && want[size_t(u)] == rmin)
          center.push_back(u);
      if (er.center != center)
        fail("ecc-center", seed);
      g_checks++;
    }
  }

  // ( s123i ) the mst kernels : the symmetric twin board ( every pair
  // both arcs -- skips give the disconnected face , duplicates give the
  // parallel face , self loops + junk arcs sprinkled ) , my own Kruskal
  // mirror with my own union-find as the oracle , the cut replay on
  // prim 's pick stream , the totals + the partitions + the degree /
  // weight sums
  {
    const uintlen_t mn = uintlen_t(3 + g_div.mod(rng(), 4, seed));
    std::vector<std::vector<uintlen_t>> mrows((size_t)(mn));
    for (uintlen_t u = 0; u + 1 < mn; ++u)
      for (uintlen_t v = u + 1; v < mn; ++v) {
        if (g_div.mod(rng(), 4, seed) == 0)
          continue; // the disconnected face
        mrows[size_t(u)].push_back(v);
        mrows[size_t(v)].push_back(u);
        if (g_div.mod(rng(), 6, seed) == 0) { // the parallel face
          mrows[size_t(u)].push_back(v);
          mrows[size_t(v)].push_back(u);
        }
      }
    for (uintlen_t u = 0; u < mn; ++u)
      if (g_div.mod(rng(), 3, seed) == 0) { // the self loop face ( both arcs )
        mrows[size_t(u)].push_back(u);
        mrows[size_t(u)].push_back(u);
      }
    for (uintlen_t u = 0; u < mn; ++u) // the junk face ( -1 or n+1..n+3 )
      if (g_div.mod(rng(), 2, seed) == 0)
        mrows[size_t(u)].push_back(
            g_div.mod(rng(), 2, seed) == 0
                ? uintlen_t(-1)
                : mn + uintlen_t(g_div.mod(rng(), 3, seed)));
    auto mg = make_basic_forest<pi_version_v>(mrows);
    const uintlen_t mec = mg.edge_count();
    auto mids = mg.index_range();
    // the symmetric weights : one draw per undirected pair , on both arcs
    std::vector<uint32_t> w32((size_t)(mec));
    {
      std::map<pair_t<uintlen_t, uintlen_t>, uint32_t> pw{};
      for (uintlen_t u = 0; u < mn; ++u)
        for (auto ei : mids[size_t(u)]) {
          const uintlen_t v = mg.get_edge_to(ei);
          const uintlen_t lo = u < v ? u : v, hi = u < v ? v : u;
          const pair_t<uintlen_t, uintlen_t> key{lo, hi};
          const auto it = pw.find(key);
          if (it == pw.end()) {
            const uint32_t draw = uint32_t(1 + g_div.mod(rng(), 9, seed));
            pw.emplace(key, draw);
            w32[size_t(ei)] = draw;
          } else
            w32[size_t(ei)] = it->second;
        }
    }
    // my own Kruskal mirror ( my own union-find , the ( w , id ) order )
    struct uf_t {
      std::vector<uintlen_t> p;
      explicit uf_t(uintlen_t m) : p(size_t(m)) {
        for (uintlen_t i = 0; i < m; ++i)
          p[size_t(i)] = i;
      }
      uintlen_t find(uintlen_t x) noexcept {
        while (p[size_t(x)] != x) {
          p[size_t(x)] = p[size_t(p[size_t(x)])];
          x = p[size_t(x)];
        }
        return x;
      }
      bool unite(uintlen_t a, uintlen_t b) noexcept {
        a = find(a);
        b = find(b);
        if (a == b)
          return false;
        p[size_t(a)] = b;
        return true;
      }
    };
    std::vector<uintlen_t> order((size_t)(mec));
    for (uintlen_t e = 0; e < mec; ++e)
      order[size_t(e)] = e;
    std::ranges::sort(order, [&](uintlen_t a, uintlen_t b) noexcept {
      if (w32[size_t(a)] != w32[size_t(b)])
        return w32[size_t(a)] < w32[size_t(b)];
      return a < b;
    });
    uint32_t mtotal = 0;
    std::vector<uintlen_t> medges{};
    {
      uf_t uf(mn);
      for (uintlen_t e : order) {
        const uintlen_t u = mg.get_edge_from(e), v = mg.get_edge_to(e);
        if (u == v || v >= mn)
          continue; // self loop / junk arc : never a forest edge
        if (uf.unite(u, v)) {
          mtotal += w32[size_t(e)];
          medges.push_back(e);
        }
      }
    }
    const auto kr =
        calculate_minimum_spanning_forest_kruskal<pi_version_v>(mg, w32);
    const auto pr =
        calculate_minimum_spanning_forest_prim<pi_version_v>(mg, w32);
    const auto br =
        calculate_minimum_spanning_forest_boruvka<pi_version_v>(mg, w32);
    // ( a ) the totals : the unique minimum , the mirror 's own
    if (kr.total != mtotal || pr.total != mtotal || br.total != mtotal)
      fail("mst-totals-vs-kruskal-mirror", seed);
    g_checks++;
    // ( b ) kruskal 's list IS my mirror 's ( the same order , the same
    // decisions )
    if (kr.edges != medges)
      fail("mst-kruskal-list-vs-mirror", seed);
    g_checks++;
    // ( c ) the three forests : every union fresh ( acyclic ) , the same
    // partition as the whole graph , the size mn - components
    const auto partition_of = [&](const std::vector<uintlen_t> &es) {
      uf_t uf(mn);
      for (uintlen_t e : es) {
        const uintlen_t u = mg.get_edge_from(e), v = mg.get_edge_to(e);
        if (u != v && v < mn)
          (void)uf.unite(u, v);
      }
      std::vector<uintlen_t> roots((size_t)(mn));
      for (uintlen_t u = 0; u < mn; ++u)
        roots[size_t(u)] = uf.find(u);
      return roots;
    };
    const std::vector<uintlen_t> full = partition_of(order);
    const auto check_forest = [&](const std::vector<uintlen_t> &es,
                                  const char *tag) {
      uf_t uf(mn);
      bool fresh = true;
      for (uintlen_t e : es) {
        const uintlen_t u = mg.get_edge_from(e), v = mg.get_edge_to(e);
        if (u == v || v >= mn) {
          fresh = false;
          continue;
        }
        if (!uf.unite(u, v))
          fresh = false; // a closing arc : not a forest
      }
      if (!fresh) {
        fail(tag, seed);
        return;
      }
      for (uintlen_t u = 0; u < mn; ++u)
        for (uintlen_t v = u + 1; v < mn; ++v)
          if ((full[size_t(u)] == full[size_t(v)]) !=
              (uf.find(u) == uf.find(v)))
            fail(tag, seed);
    };
    check_forest(kr.edges, "mst-kruskal-not-spanning");
    check_forest(pr.edges, "mst-prim-not-spanning");
    check_forest(br.edges, "mst-boruvka-not-spanning");
    g_checks++;
    uintlen_t comps = 0;
    for (uintlen_t u = 0; u < mn; ++u)
      if (full[size_t(u)] == u)
        comps++;
    if (size_t(mn - comps) != medges.size() ||
        kr.edges.size() != medges.size() || pr.edges.size() != medges.size() ||
        br.edges.size() != medges.size())
      fail("mst-size-vs-components", seed);
    g_checks++;
    // ( d ) the degree / weight sums : every forest edge adds one degree
    // at each endpoint , the weight sum is the total
    {
      std::vector<uintlen_t> deg((size_t)(mn), 0);
      uint32_t wsum = 0;
      for (uintlen_t e : kr.edges) {
        deg[size_t(mg.get_edge_from(e))]++;
        deg[size_t(mg.get_edge_to(e))]++;
        wsum += w32[size_t(e)];
      }
      uintlen_t dsum = 0;
      for (uintlen_t u = 0; u < mn; ++u)
        dsum += deg[size_t(u)];
      if (dsum != 2 * uintlen_t(kr.edges.size()))
        fail("mst-degree-sum", seed);
      if (wsum != kr.total)
        fail("mst-weight-sum", seed);
      uint32_t wp = 0, wb = 0;
      for (uintlen_t e : pr.edges)
        wp += w32[size_t(e)];
      for (uintlen_t e : br.edges)
        wb += w32[size_t(e)];
      if (wp != pr.total || wb != br.total)
        fail("mst-totals-are-weight-sums", seed);
      g_checks += 3;
    }
    // ( e ) the kruskal events face : the pick stream rides the ids
    {
      std::vector<uintlen_t> kstream{};
      const auto ke =
          calculate_minimum_spanning_forest_kruskal_events<pi_version_v>(
              mg,
              [&](edge_id_t<pi_version_v> e) noexcept {
                return w32[size_t(e.index)];
              },
              [&](weighted_edge_id_t<pi_version_v, uint32_t> we) noexcept {
                if (we.weight != w32[size_t(we.index)])
                  fail("mst-kruskal-event-weight", seed);
                kstream.push_back(we.index);
              });
      if (ke.total != mtotal || ke.edges != medges)
        fail("mst-kruskal-events-vs-mirror", seed);
      if (kstream.size() != ke.edges.size())
        fail("mst-kruskal-event-count", seed);
      for (uintlen_t i = 0; i < kstream.size(); ++i)
        if (kstream[size_t(i)] != ke.edges[size_t(i)])
          fail("mst-kruskal-event-order", seed);
      g_checks++;
    }
    // ( f ) the prim events face + the cut replay : plant the
    // never-picked seeds ( the restarts ) , then every pick crosses
    // in-tree -> out with the light crossing weight ( no valid crossing
    // arc strictly beats it )
    {
      std::vector<weighted_edge_id_t<pi_version_v, uint32_t>> pstream{};
      const auto pe =
          calculate_minimum_spanning_forest_prim_events<pi_version_v>(
              mg,
              [&](edge_id_t<pi_version_v> e) noexcept {
                return w32[size_t(e.index)];
              },
              [&](weighted_edge_id_t<pi_version_v, uint32_t> we) noexcept {
                if (we.weight != w32[size_t(we.index)])
                  fail("mst-prim-event-weight", seed);
                pstream.push_back(we);
              });
      if (pe.total != mtotal)
        fail("mst-prim-events-total", seed);
      if (pstream.size() != pe.edges.size())
        fail("mst-prim-event-count", seed);
      g_checks++;
      std::vector<uint8_t> in((size_t)(mn), 0), picked((size_t)(mn), 0);
      for (auto &&we : pstream)
        picked[size_t(we.to)] = 1;
      for (uintlen_t u = 0; u < mn; ++u)
        if (!picked[size_t(u)])
          in[size_t(u)] = 1; // the seeds ( the planted restarts )
      for (auto &&we : pstream) {
        if (!in[size_t(we.from)])
          fail("mst-prim-replay-from-not-planted", seed);
        if (in[size_t(we.to)])
          fail("mst-prim-replay-double-plant", seed);
        for (uintlen_t u = 0; u < mn; ++u) {
          if (!in[size_t(u)])
            continue;
          for (auto ei : mids[size_t(u)]) {
            const uintlen_t v = mg.get_edge_to(ei);
            if (v >= mn || in[size_t(v)])
              continue;
            if (w32[size_t(ei)] < we.weight)
              fail("mst-prim-cut-not-light", seed);
          }
        }
        in[size_t(we.to)] = 1;
      }
      g_checks++;
    }
    // ( g ) the boruvka events face : the pick stream ( round ,
    // component ) order , the sorted stream IS the edge list
    {
      std::vector<uintlen_t> bstream{};
      const auto be =
          calculate_minimum_spanning_forest_boruvka_events<pi_version_v>(
              mg,
              [&](edge_id_t<pi_version_v> e) noexcept {
                return w32[size_t(e.index)];
              },
              [&](weighted_edge_id_t<pi_version_v, uint32_t> we) noexcept {
                if (we.weight != w32[size_t(we.index)])
                  fail("mst-boruvka-event-weight", seed);
                bstream.push_back(we.index);
              });
      if (be.total != mtotal)
        fail("mst-boruvka-events-total", seed);
      if (bstream.size() != be.edges.size())
        fail("mst-boruvka-event-count", seed);
      std::vector<uintlen_t> sorted_stream = bstream;
      std::ranges::sort(sorted_stream);
      if (sorted_stream != be.edges)
        fail("mst-boruvka-events-vs-edges", seed);
      g_checks++;
    }
  }

  // ( s123j ) the degenerate boards : the empty one ( only the faces
  // that tolerate a 0 board -- the dijkstra family asserts entry < n ,
  // so it sits the empty draw out and takes the single-node face below )
  // and the single node with a self loop
  {
    // the empty board
    {
      std::vector<std::vector<uintlen_t>> erows{};
      auto eg = make_basic_forest<pi_version_v>(erows);
      const auto eap = calculate_all_pairs_shortest_paths<pi_version_v>(
          eg, std::vector<int64_t>{});
      if (!eap.dist.empty() || eap.has_negative_cycle)
        fail("empty-all-pairs", seed);
      const auto ebf = calculate_shortest_path_maybe_negative<pi_version_v>(
          0, eg, std::vector<int64_t>{});
      if (!ebf.dist.empty() || ebf.has_negative_cycle)
        fail("empty-bellman", seed);
      const auto edag = calculate_dag_shortest_paths<pi_version_v>(
          0, eg, std::vector<int64_t>{});
      if (!edag.empty())
        fail("empty-dag", seed);
      const auto eecc = calculate_eccentricities_unweighted<pi_version_v>(eg);
      if (!eecc.eccentricity.empty() || eecc.diameter != none_v ||
          eecc.radius != none_v || !eecc.center.empty())
        fail("empty-eccentricities", seed);
      const auto ek = calculate_minimum_spanning_forest_kruskal<pi_version_v>(
          eg, std::vector<uint32_t>{});
      const auto ep = calculate_minimum_spanning_forest_prim<pi_version_v>(
          eg, std::vector<uint32_t>{});
      const auto eb = calculate_minimum_spanning_forest_boruvka<pi_version_v>(
          eg, std::vector<uint32_t>{});
      if (ek.total != 0 || !ek.edges.empty() || ep.total != 0 ||
          !ep.edges.empty() || eb.total != 0 || !eb.edges.empty())
        fail("empty-mst", seed);
      g_checks += 6;
    }
    // the single node with a self loop ( the self loop is dropped , the
    // entry answers 0 , the A star self-exit is the empty path )
    {
      std::vector<std::vector<uintlen_t>> srows{{0}};
      auto sg = make_basic_forest<pi_version_v>(srows);
      std::vector<uint64_t> sw{uint64_t(g_div.mod(rng(), 9, seed))};
      const auto sd =
          calculate_shortest_positive_path_entry_edge_distance<pi_version_v>(
              0, sg, sw);
      if (sd.size() != 2 || sd[size_t(0)] != 0)
        fail("single-node-distance", seed);
      auto [sp, sd2] =
          calculate_shortest_positive_path_distanced<pi_version_v>(0, sg, sw);
      if (sd2.size() != 2 || sd2[size_t(0)] != 0 ||
          sp[size_t(0)] != uintlen_t(-1))
        fail("single-node-distanced", seed);
      std::vector<uint64_t> spot{0};
      const auto sa = calculate_A_start_path<pi_version_v>(0, 0, sg, sw, spot);
      if (!sa.empty())
        fail("single-node-astar-self", seed);
      const auto secc = calculate_eccentricities_unweighted<pi_version_v>(sg);
      if (secc.eccentricity.size() != 1 || secc.eccentricity[size_t(0)] != 0 ||
          secc.diameter != 0 || secc.radius != 0 || secc.center.size() != 1 ||
          secc.center[size_t(0)] != 0)
        fail("single-node-ecc", seed);
      const auto sk =
          calculate_minimum_spanning_forest_kruskal<pi_version_v>(sg, sw);
      if (sk.total != 0 || !sk.edges.empty())
        fail("single-node-mst", seed);
      g_checks += 5;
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
run_test_graph_fuzz_dijkstra_s123_distances_dijkstra_mst(int argc,
                                                         char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s123_distances_dijkstra_mst",
      [](fn::fuzz_state_t &st) { fn::s123_distances_dijkstra_mst(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
