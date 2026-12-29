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

// s120_euler_rmas_family.hpp -- THE EULER + RMAS ROUND: the eulerian
// tour/event kernels ( the detail walkers -- the piece test , the two
// walkers , the twin consumer , the stream kernel -- driven directly
// beside their public faces ) and the reachability-matching-arc-set
// family ( the exact sweep , the guarded transposes , the ramachandran
// reducible engine , the DAG reduction , the equivalent arc set ) ,
// every member against a plain-c++ mirror over random boards :
// ( s120a ) the guaranteed-eulerian directed face -- a double cycle
//   cover ( the ring first , a shuffled permutation second ) : the
//   events face streams the tour , the plain face dummies it , the
//   shared walker + the stream kernel driven directly , all against
//   my own recursive hand walk ;
// ( s120b ) the random directed board ( self loops , parallel arcs ,
//   the junk tail ) -- the degree + piece mirrors decide ok for the
//   circuit + path faces , the one-piece kernel driven directly (
//   the bool AND the has-edge side effect ) ;
// ( s120c ) the undirected boards ( the all-even stub pairing , the
//   exactly-two-odd board ) -- the four faces vs the parity mirrors ,
//   the undirected walker + the twin consumer driven directly ;
// ( s120d ) THE GARBAGE EDGES -- junk appended at the row ends : the
//   tours ' ( from , to ) sequences byte-identical to the clean
//   runs ' ( the guards skip the junk without eating a twin ) ;
// ( s120e ) the degenerate boards -- edgeless , the lone node , the
//   lone self arc , the loop-only node , the ring , the undirected
//   path , the two-piece bail , the broken-symmetry twin ;
// ( s120f ) the guarded transposes -- make_guarded_preds_ +
//   make_guarded_forward_ vs my own junk-guarded transpose/filter (
//   the flat count-then-fill CSR , the phantom row quirk kept ) ;
// ( s120g ) the exact feedback arc set -- the events face vs the
//   range face vs my permutation sweep ( the least backward weight
//   over the node orders ) , the topological-order certificate , the
//   junk arm with the weights mapped along ;
// ( s120h ) the reducible engine -- the tree+back-arc board , the
//   four forms byte for byte , the exactness pin vs the sweep , the
//   packing bound , the irreducible verdict , the junk arm ;
// ( s120i ) cycle nodes vs my closure SCC mirror ;
// ( s120j ) the transitive reduction -- events vs plain ,
//   reachability preserved exactly , every kept arc load-bearing ;
// ( s120k ) the minimum equivalent arc set -- events vs plain ,
//   reachability preserved , the per-SCC bound + the one-arc-per-
//   condensed-pair rule against my own SCC classes ;
// ( s120l ) the empty boards of the whole family ( n == 0 -- the
//   euler faces never see it : their walk starts at node 0 ) + the
//   lone node with and without its self loop .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_euler_s120_euler_rmas_family_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_euler_s120_euler_rmas_family_FILE_

#include "../../../opt/euler.hpp"
#include "../../../opt/rmas.hpp"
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

static void s120_euler_rmas_family(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  MJZ_MAYBE_UNUSED const uintlen_t n = st.n;
  std::printf("  [s120]\n");

  // ---------- the shared plain-c++ mirrors ----------

  // the weak-piece oracle ( the one-piece kernel 's own contract :
  // junk skipped , a self loop marks but never unites ) -- fills the
  // has-edge board and answers pieces <= 1
  const auto one_piece_want_ =
      [&](const std::vector<std::vector<uintlen_t>> &rr,
          std::vector<uint8_t> &has) {
        const uintlen_t nn = uintlen_t(rr.size());
        std::vector<uintlen_t> par(nn);
        for (uintlen_t i = 0; i < nn; ++i)
          par[i] = i;
        const auto find_ = [&](uintlen_t x) {
          while (par[x] != x)
            x = std::exchange(par[x], par[par[x]]);
          return x;
        };
        has.assign(nn, 0);
        for (uintlen_t u = 0; u < nn; ++u)
          for (uintlen_t v : rr[u]) {
            if (v >= nn)
              continue; // junk slots are not arcs
            has[u] = 1;
            if (v == u)
              continue; // a self loop never unites
            has[v] = 1;
            const uintlen_t a = find_(u), b = find_(v);
            if (a != b)
              par[a] = b;
          }
        uintlen_t pieces = 0;
        for (uintlen_t u = 0; u < nn; ++u)
          if (has[u] && find_(u) == u)
            ++pieces;
        return pieces <= 1;
      };

  // my own recursive Hierholzer ( the directed hand walk ) -- arcs
  // emitted in post order , reversed into walk order ; junk skipped
  const auto hand_walk_dir_ = [&](const std::vector<std::vector<uintlen_t>> &rr,
                                  uintlen_t start) {
    const uintlen_t nn = uintlen_t(rr.size());
    std::vector<uintlen_t> rowbase(nn + 1, 0);
    for (uintlen_t u = 0; u < nn; ++u)
      rowbase[u + 1] = rowbase[u] + uintlen_t(rr[u].size());
    std::vector<uintlen_t> cur(nn, 0), tour{};
    std::function<void(uintlen_t)> go = [&](uintlen_t u) {
      while (cur[u] < rr[u].size()) {
        const uintlen_t k = cur[u]++;
        const uintlen_t v = rr[u][k];
        if (v >= nn)
          continue; // junk slots are not arcs
        go(v);
        tour.push_back(rowbase[u] + k);
      }
    };
    go(start);
    std::ranges::reverse(tour);
    return tour;
  };

  // my own recursive Hierholzer with the twin discipline ( the
  // undirected hand walk ) -- every walked arc eats its first-unused
  // twin , self pairs included
  const auto hand_walk_undir_ =
      [&](const std::vector<std::vector<uintlen_t>> &rr, uintlen_t start) {
        const uintlen_t nn = uintlen_t(rr.size());
        std::vector<uintlen_t> rowbase(nn + 1, 0);
        for (uintlen_t u = 0; u < nn; ++u)
          rowbase[u + 1] = rowbase[u] + uintlen_t(rr[u].size());
        std::vector<uint8_t> used(rowbase[nn], 0);
        std::vector<uintlen_t> cur(nn, 0), tour{};
        std::function<void(uintlen_t)> go = [&](uintlen_t u) {
          while (cur[u] < rr[u].size()) {
            const uintlen_t k = cur[u]++;
            const uintlen_t id = rowbase[u] + k;
            const uintlen_t v = rr[u][k];
            if (v >= nn || used[id])
              continue;
            used[id] = 1;
            for (uintlen_t k2 = 0; k2 < rr[v].size(); ++k2)
              if (!used[rowbase[v] + k2] && rr[v][k2] == u) {
                used[rowbase[v] + k2] = 1;
                break;
              }
            go(v);
            tour.push_back(id);
          }
        };
        go(start);
        std::ranges::reverse(tour);
        return tour;
      };

  // the ( from , to ) pair sequence of a tour -- the junk arms ' own
  // id-free comparison
  const auto pairs_of_ = [](const auto &gg, const std::vector<uintlen_t> &es) {
    std::vector<pair_t<uintlen_t, uintlen_t>> ps{};
    for (uintlen_t e : es)
      ps.push_back(gg.get_edge_from_to(e));
    return ps;
  };

  // the floyd closure over a kept arc subset ( the diagonal counts
  // as reached -- the who-reaches-whom convention )
  const auto closure_masked_ =
      [&](const std::vector<pair_t<uintlen_t, uintlen_t>> &es,
          const std::vector<char> &keep, uintlen_t nn) {
        std::vector<std::vector<uint8_t>> r(nn, std::vector<uint8_t>(nn, 0));
        for (uintlen_t u = 0; u < nn; ++u)
          r[u][u] = 1;
        for (uintlen_t e = 0; e < es.size(); ++e)
          if (keep[e])
            r[es[e].first][es[e].second] = 1;
        for (uintlen_t k = 0; k < nn; ++k)
          for (uintlen_t i = 0; i < nn; ++i)
            if (r[i][k])
              for (uintlen_t j = 0; j < nn; ++j)
                if (r[k][j])
                  r[i][j] = 1;
        return r;
      };

  // the floyd closure over the rows ' real arcs
  const auto closure_ = [&](const std::vector<std::vector<uintlen_t>> &rr) {
    const uintlen_t nn = uintlen_t(rr.size());
    std::vector<pair_t<uintlen_t, uintlen_t>> es{};
    for (uintlen_t u = 0; u < nn; ++u)
      for (uintlen_t v : rr[u])
        if (v < nn)
          es.push_back(pair_t<uintlen_t, uintlen_t>{u, v});
    return closure_masked_(es, std::vector<char>(uintlen_t(es.size()), 1), nn);
  };

  // ===== part one -- the eulerian tour / event family =====

  // ( s120a ) the guaranteed-eulerian directed face -- the double
  // cycle cover ( in == out everywhere , one piece by construction )
  {
    const uintlen_t en = uintlen_t(3 + g_div.mod(rng(), 6, seed));
    std::vector<std::vector<uintlen_t>> rows(en);
    for (uintlen_t u = 0; u < en; ++u)
      rows[u].push_back((u + 1) % en); // the first cover -- the ring
    std::vector<uintlen_t> perm(en);
    for (uintlen_t i = 0; i < en; ++i)
      perm[i] = i;
    if (g_div.mod(rng(), 2, seed) == 0) { // the second cover
      for (uintlen_t i = 0; i + 1 < en; ++i) {
        const uintlen_t j = uintlen_t(i + g_div.mod(rng(), en - i, seed));
        std::swap(perm[i], perm[j]);
      }
      for (uintlen_t u = 0; u < en; ++u)
        rows[u].push_back(perm[u]);
    }
    const auto g = make_basic_forest<pi_version_v>(rows);
    std::vector<uintlen_t> stream{};
    const auto ev =
        opt_ns::calculate_eulerian_circuit_directed_events<pi_version_v>(
            g, [&](uintlen_t e) noexcept { stream.push_back(e); });
    const auto pl =
        opt_ns::calculate_eulerian_circuit_directed<pi_version_v>(g);
    if (!ev.ok || !pl.ok || ev.first_node != pl.first_node ||
        ev.edges != pl.edges)
      fail("euler-dir-events-vs-plain", seed);
    if (stream != ev.edges)
      fail("euler-dir-stream-is-the-tour", seed);
    if (ev.edges.size() != g.edge_count())
      fail("euler-dir-covers-every-arc", seed);
    if (ev.first_node != 0)
      fail("euler-dir-canonical-start", seed);
    g_checks += 4;
    { // the chain -- each arc once , head to tail , closing on the start
      std::vector<uint8_t> used(g.edge_count(), 0);
      uintlen_t at = ev.first_node;
      for (uintlen_t e : ev.edges) {
        if (e >= g.edge_count() || used[e] || g.get_edge_from(e) != at) {
          fail("euler-dir-tour-shape", seed);
          break;
        }
        used[e] = 1;
        at = g.get_edge_to(e);
      }
      if (at != ev.first_node)
        fail("euler-dir-tour-closes", seed);
      g_checks++;
    }
    { // the path face forwards to the circuit on the balanced board
      const auto pth =
          opt_ns::calculate_eulerian_path_directed_events<pi_version_v>(
              g, [&](uintlen_t) noexcept {});
      if (pth.ok != ev.ok || pth.first_node != ev.first_node ||
          pth.edges != ev.edges)
        fail("euler-dir-path-forwards-to-circuit", seed);
      g_checks++;
    }
    { // my own hand walk -- the arc multiset of the tour
      const auto mine = hand_walk_dir_(rows, ev.first_node);
      std::vector<uintlen_t> a = mine, b = ev.edges;
      std::ranges::sort(a);
      std::ranges::sort(b);
      if (a != b)
        fail("euler-dir-vs-hand-walk", seed);
      g_checks++;
    }
    { // THE SHARED WALKER driven directly -- the same tour byte for byte
      std::vector<uintlen_t> direct{};
      opt_ns::detail::euler_walk_directed_<pi_version_v>(g, ev.first_node,
                                                         direct);
      if (direct != ev.edges)
        fail("euler-walker-direct-vs-face", seed);
      g_checks++;
    }
    { // THE STREAM KERNEL driven directly -- duplicates included
      std::vector<uintlen_t> hand = ev.edges;
      const uintlen_t first = hand.front();
      hand.push_back(first);
      std::vector<uintlen_t> replay{};
      opt_ns::detail::euler_stream_events_(
          hand, [&](uintlen_t e) noexcept { replay.push_back(e); });
      if (replay != hand)
        fail("euler-stream-kernel-replay", seed);
      g_checks++;
    }
  }

  // ( s120b ) the random directed board -- the degree + piece mirrors
  // decide ok for the circuit + path faces , the one-piece kernel
  // driven directly ( the bool AND the has-edge side effect )
  {
    const uintlen_t rn = uintlen_t(2 + g_div.mod(rng(), 7, seed));
    std::vector<std::vector<uintlen_t>> rows(rn);
    for (uintlen_t u = 0; u < rn; ++u) {
      const uintlen_t out = uintlen_t(g_div.mod(rng(), 4, seed));
      for (uintlen_t k = 0; k < out; ++k)
        rows[u].push_back(uintlen_t(g_div.mod(rng(), rn, seed)));
      if (g_div.mod(rng(), 3, seed) == 0) { // the junk tail
        rows[u].push_back(rn + 1);
        rows[u].push_back(uintlen_t(-1));
        rows[u].push_back(uintlen_t(1) << (sizeof(uintlen_t) * 8 - 1));
      }
    }
    const auto g = make_basic_forest<pi_version_v>(rows);
    std::vector<int64_t> deg(rn, 0);
    uintlen_t real_arcs = 0;
    for (uintlen_t u = 0; u < rn; ++u)
      for (uintlen_t v : rows[u])
        if (v < rn) {
          ++deg[u];
          --deg[v];
          ++real_arcs;
        }
    bool balanced = true;
    for (uintlen_t u = 0; u < rn; ++u)
      balanced = balanced && deg[u] == 0;
    uintlen_t starts = 0, ends = 0, the_start = uintlen_t(-1),
              the_end = uintlen_t(-1);
    bool bad = false;
    for (uintlen_t u = 0; u < rn; ++u) {
      if (deg[u] == 1) {
        ++starts;
        the_start = u;
      } else if (deg[u] == -1) {
        ++ends;
        the_end = u;
      } else if (deg[u] != 0)
        bad = true;
    }
    std::vector<uint8_t> want_has{};
    const bool want_one = one_piece_want_(rows, want_has);
    { // THE DIRECT DRIVE -- the weak-piece kernel
      std::vector<char> he(rn, 0);
      const bool one = opt_ns::detail::euler_one_piece_<pi_version_v>(g, he);
      if (one != want_one)
        fail("one-piece-bool-vs-mirror", seed);
      for (uintlen_t u = 0; u < rn; ++u)
        if (bool(he[size_t(u)]) != bool(want_has[size_t(u)]))
          fail("one-piece-has-edge-vs-mirror", seed);
      g_checks += 2;
    }
    const bool want_circ = balanced && want_one;
    {
      std::vector<uintlen_t> s1{};
      const auto ev =
          opt_ns::calculate_eulerian_circuit_directed_events<pi_version_v>(
              g, [&](uintlen_t e) noexcept { s1.push_back(e); });
      const auto pl =
          opt_ns::calculate_eulerian_circuit_directed<pi_version_v>(g);
      if (ev.ok != want_circ)
        fail("euler-dir-circuit-ok-vs-mirror", seed);
      if (pl.ok != ev.ok || pl.first_node != ev.first_node ||
          pl.edges != ev.edges)
        fail("euler-dir-circuit-plain-vs-events", seed);
      if (s1 != ev.edges)
        fail("euler-dir-circuit-stream", seed);
      if (ev.ok && ev.edges.size() != real_arcs)
        fail("euler-dir-circuit-covers", seed);
      g_checks += 4;
      if (ev.ok) { // the chain + the close , junk arcs never walked
        std::vector<uint8_t> used(g.edge_count(), 0);
        uintlen_t at = ev.first_node;
        for (uintlen_t e : ev.edges) {
          if (e >= g.edge_count() || used[e] || g.get_edge_from(e) != at) {
            fail("euler-dir-circuit-tour-shape", seed);
            break;
          }
          used[e] = 1;
          at = g.get_edge_to(e);
        }
        if (at != ev.first_node)
          fail("euler-dir-circuit-tour-closes", seed);
        g_checks++;
      }
    }
    const bool want_path =
        !bad && want_one &&
        ((starts == 0 && ends == 0) || (starts == 1 && ends == 1));
    {
      std::vector<uintlen_t> s1{};
      const auto ev =
          opt_ns::calculate_eulerian_path_directed_events<pi_version_v>(
              g, [&](uintlen_t e) noexcept { s1.push_back(e); });
      const auto pl = opt_ns::calculate_eulerian_path_directed<pi_version_v>(g);
      if (ev.ok != want_path)
        fail("euler-dir-path-ok-vs-mirror", seed);
      if (pl.ok != ev.ok || pl.first_node != ev.first_node ||
          pl.edges != ev.edges)
        fail("euler-dir-path-plain-vs-events", seed);
      if (s1 != ev.edges)
        fail("euler-dir-path-stream", seed);
      g_checks += 3;
      if (ev.ok) {
        if (ev.edges.size() != real_arcs)
          fail("euler-dir-path-covers", seed);
        else { // the chain + the landing node ( balanced closes ,
          // start-end lands on the end )
          uintlen_t at = ev.first_node;
          for (uintlen_t e : ev.edges) {
            if (g.get_edge_from(e) != at) {
              fail("euler-dir-path-tour-shape", seed);
              break;
            }
            at = g.get_edge_to(e);
          }
          if (starts == 0) {
            if (at != ev.first_node)
              fail("euler-dir-path-balanced-closes", seed);
          } else {
            if (ev.first_node != the_start)
              fail("euler-dir-path-starts-on-the-start", seed);
            if (at != the_end)
              fail("euler-dir-path-ends-on-the-end", seed);
          }
          g_checks++;
        }
      }
    }
    { // THE SHARED WALKER on the wild board -- the partial tour still
      // answers distinct valid REAL arcs ( the junk never walked )
      std::vector<uintlen_t> part{};
      const uintlen_t ws = uintlen_t(g_div.mod(rng(), rn, seed));
      opt_ns::detail::euler_walk_directed_<pi_version_v>(g, ws, part);
      std::vector<uint8_t> seen(g.edge_count(), 0);
      for (uintlen_t e : part) {
        if (e >= g.edge_count() || seen[e] || g.get_edge_to(e) >= rn) {
          fail("euler-walker-partial-shape", seed);
          break;
        }
        seen[e] = 1;
      }
      g_checks++;
    }
  }

  // ( s120c ) the undirected boards -- the all-even stub pairing (
  // the circuit + the forwarding path face ) and the exactly-two-odd
  // board ( the path face proper ) , the walker + the twin consumer
  // driven directly
  {
    // ---- the even board ( the pair representation , a self pair forced )
    const uintlen_t un = uintlen_t(3 + g_div.mod(rng(), 6, seed));
    std::vector<uintlen_t> stubs{};
    for (uintlen_t u = 0; u < un; ++u) {
      const uintlen_t deg = uintlen_t(2 * (g_div.mod(rng(), 2, seed) + 1));
      for (uintlen_t k = 0; k < deg; ++k)
        stubs.push_back(u);
    }
    for (uintlen_t i = 0; i + 1 < stubs.size(); i += 2) {
      const uintlen_t j =
          uintlen_t(i + g_div.mod(rng(), uintlen_t(stubs.size() - i), seed));
      std::swap(stubs[i + 1], stubs[j]);
    }
    std::vector<std::vector<uintlen_t>> urows(un);
    for (uintlen_t i = 0; i + 1 < stubs.size(); i += 2) {
      urows[stubs[i]].push_back(stubs[i + 1]);
      urows[stubs[i + 1]].push_back(stubs[i]);
    }
    const uintlen_t s = uintlen_t(g_div.mod(rng(), un, seed));
    urows[s].push_back(s); // a forced self pair -- the twins of each other
    urows[s].push_back(s);
    const auto ug = make_basic_forest<pi_version_v>(urows);
    std::vector<uintlen_t> udeg(un, 0);
    for (uintlen_t u = 0; u < un; ++u)
      for (uintlen_t v : urows[u])
        if (v < un && v != u)
          ++udeg[u]; // u 's own row minus the self targets
    bool even = true;
    for (uintlen_t u = 0; u < un; ++u)
      even = even && (udeg[u] % 2 == 0);
    std::vector<uint8_t> uhas{};
    const bool uone = one_piece_want_(urows, uhas);
    const bool want_ucirc = even && uone;
    std::vector<uintlen_t> s1{}, s2{};
    const auto circ_ev =
        opt_ns::calculate_eulerian_circuit_undirected_events<pi_version_v>(
            ug, [&](uintlen_t e) noexcept { s1.push_back(e); });
    const auto circ_pl =
        opt_ns::calculate_eulerian_circuit_undirected<pi_version_v>(ug);
    if (circ_ev.ok != want_ucirc)
      fail("euler-undir-circuit-ok-vs-mirror", seed);
    if (circ_pl.ok != circ_ev.ok || circ_pl.first_node != circ_ev.first_node ||
        circ_pl.edges != circ_ev.edges)
      fail("euler-undir-circuit-plain-vs-events", seed);
    if (s1 != circ_ev.edges)
      fail("euler-undir-circuit-stream", seed);
    g_checks += 3;
    const auto path_ev =
        opt_ns::calculate_eulerian_path_undirected_events<pi_version_v>(
            ug, [&](uintlen_t e) noexcept { s2.push_back(e); });
    if (path_ev.ok != circ_ev.ok || path_ev.first_node != circ_ev.first_node ||
        path_ev.edges != circ_ev.edges)
      fail("euler-undir-path-forwards-to-circuit", seed);
    if (s2 != path_ev.edges)
      fail("euler-undir-path-stream", seed);
    g_checks += 2;
    if (circ_ev.ok) {
      if (circ_ev.edges.size() != ug.edge_count() / 2)
        fail("euler-undir-circuit-covers-every-pair", seed);
      std::vector<uint8_t> used(ug.edge_count(), 0);
      uintlen_t at = circ_ev.first_node;
      for (uintlen_t e : circ_ev.edges) {
        const uintlen_t fu = ug.get_edge_from(e), tv = ug.get_edge_to(e);
        if (e >= ug.edge_count() || used[e] || (at != fu && at != tv)) {
          fail("euler-undir-tour-shape", seed);
          break;
        }
        used[e] = 1;
        at = at == fu ? tv : fu;
      }
      if (at != circ_ev.first_node)
        fail("euler-undir-tour-closes", seed);
      g_checks++;
      { // my own hand walk -- the sorted-pair multiset ( which twin
        // the walk records is the walker 's own choice -- the PAIR is
        // the contract )
        const auto mine = hand_walk_undir_(urows, circ_ev.first_node);
        if (mine.size() != circ_ev.edges.size())
          fail("euler-undir-vs-hand-walk-size", seed);
        std::vector<pair_t<uintlen_t, uintlen_t>> ka{}, kb{};
        for (uintlen_t e : circ_ev.edges) {
          const uintlen_t fu = ug.get_edge_from(e), tv = ug.get_edge_to(e);
          ka.push_back(pair_t<uintlen_t, uintlen_t>{fu < tv ? fu : tv,
                                                    fu < tv ? tv : fu});
        }
        for (uintlen_t e : mine) {
          const uintlen_t fu = ug.get_edge_from(e), tv = ug.get_edge_to(e);
          kb.push_back(pair_t<uintlen_t, uintlen_t>{fu < tv ? fu : tv,
                                                    fu < tv ? tv : fu});
        }
        std::ranges::sort(ka);
        std::ranges::sort(kb);
        if (ka != kb)
          fail("euler-undir-vs-hand-walk", seed);
        g_checks += 2;
      }
      { // THE SHARED UNDIRECTED WALKER driven directly -- byte for byte
        std::vector<uintlen_t> udirect{};
        opt_ns::detail::euler_walk_undirected_<pi_version_v>(
            ug, circ_ev.first_node, udirect);
        if (udirect != circ_ev.edges)
          fail("euler-undir-walker-direct-vs-face", seed);
        g_checks++;
      }
    }
    { // THE TWIN CONSUMER driven directly -- a random real arc , the
      // twin mask vs my own consume
      std::vector<uintlen_t> rowbase(un + 1, 0);
      for (uintlen_t u = 0; u < un; ++u)
        rowbase[u + 1] = rowbase[u] + uintlen_t(urows[u].size());
      std::vector<uintlen_t> real_ids{};
      for (uintlen_t u = 0; u < un; ++u)
        for (uintlen_t k = 0; k < urows[u].size(); ++k)
          if (urows[u][k] < un)
            real_ids.push_back(rowbase[u] + k);
      const uintlen_t e =
          real_ids[g_div.mod(rng(), uintlen_t(real_ids.size()), seed)];
      const uintlen_t eu = ug.get_edge_from(e), etv = ug.get_edge_to(e);
      std::vector<char> got_twin(ug.edge_count(), 0);
      opt_ns::detail::euler_consume_twin_<pi_version_v>(got_twin, ug, eu, e);
      std::vector<char> want_twin(ug.edge_count(), 0);
      want_twin[e] = 1;
      for (uintlen_t k2 = 0; k2 < urows[etv].size(); ++k2)
        if (!want_twin[rowbase[etv] + k2] && urows[etv][k2] == eu) {
          want_twin[rowbase[etv] + k2] = 1;
          break;
        }
      if (got_twin != want_twin)
        fail("euler-consume-twin-vs-mirror", seed);
      g_checks++;
    }
    // ---- the two-odd board ( exactly two odd degrees by parity )
    const uintlen_t vn = uintlen_t(3 + g_div.mod(rng(), 5, seed));
    const uintlen_t oa = uintlen_t(g_div.mod(rng(), vn, seed));
    const uintlen_t ob =
        uintlen_t((oa + 1 + g_div.mod(rng(), vn - 1, seed)) % vn);
    std::vector<uintlen_t> odd_stubs{};
    for (uintlen_t u = 0; u < vn; ++u) {
      const uintlen_t deg =
          (u == oa || u == ob) ? uintlen_t(1 + 2 * g_div.mod(rng(), 2, seed))
                               : uintlen_t(2 * (g_div.mod(rng(), 2, seed) + 1));
      for (uintlen_t k = 0; k < deg; ++k)
        odd_stubs.push_back(u);
    }
    for (uintlen_t i = 0; i + 1 < odd_stubs.size(); i += 2) {
      const uintlen_t j = uintlen_t(
          i + g_div.mod(rng(), uintlen_t(odd_stubs.size() - i), seed));
      std::swap(odd_stubs[i + 1], odd_stubs[j]);
    }
    std::vector<std::vector<uintlen_t>> vrows(vn);
    for (uintlen_t i = 0; i + 1 < odd_stubs.size(); i += 2) {
      vrows[odd_stubs[i]].push_back(odd_stubs[i + 1]);
      vrows[odd_stubs[i + 1]].push_back(odd_stubs[i]);
    }
    const auto vg = make_basic_forest<pi_version_v>(vrows);
    std::vector<uint8_t> vhas{};
    const bool vone = one_piece_want_(vrows, vhas);
    if (opt_ns::calculate_eulerian_circuit_undirected<pi_version_v>(vg).ok)
      fail("euler-undir-two-odd-circuit-refuses", seed);
    g_checks++;
    std::vector<uintlen_t> s3{};
    const auto vpath =
        opt_ns::calculate_eulerian_path_undirected_events<pi_version_v>(
            vg, [&](uintlen_t e) noexcept { s3.push_back(e); });
    const auto vpath_pl =
        opt_ns::calculate_eulerian_path_undirected<pi_version_v>(vg);
    if (vpath.ok != vone)
      fail("euler-undir-path-ok-vs-mirror", seed);
    if (vpath_pl.ok != vpath.ok || vpath_pl.first_node != vpath.first_node ||
        vpath_pl.edges != vpath.edges)
      fail("euler-undir-path-plain-vs-events", seed);
    if (s3 != vpath.edges)
      fail("euler-undir-path-stream", seed);
    g_checks += 3;
    if (vpath.ok) {
      if (vpath.first_node != (oa < ob ? oa : ob))
        fail("euler-undir-path-first-odd-start", seed);
      if (vpath.edges.size() != vg.edge_count() / 2)
        fail("euler-undir-path-covers-every-pair", seed);
      uintlen_t at = vpath.first_node;
      for (uintlen_t e : vpath.edges) {
        const uintlen_t fu = vg.get_edge_from(e), tv = vg.get_edge_to(e);
        if (at != fu && at != tv) {
          fail("euler-undir-path-tour-shape", seed);
          break;
        }
        at = at == fu ? tv : fu;
      }
      if (at != (oa < ob ? ob : oa))
        fail("euler-undir-path-lands-on-the-other-odd", seed);
      g_checks += 3;
    }
  }

  // ( s120d ) THE GARBAGE EDGES -- junk appended at the row ends : the
  // guards skip it without eating a twin or a degree , so the tours '
  // ( from , to ) sequences stay byte-identical to the clean runs '
  {
    { // the directed face
      const uintlen_t jn = uintlen_t(2 + g_div.mod(rng(), 5, seed));
      std::vector<std::vector<uintlen_t>> clean(jn);
      for (uintlen_t u = 0; u < jn; ++u) {
        const uintlen_t out = uintlen_t(g_div.mod(rng(), 4, seed));
        for (uintlen_t k = 0; k < out; ++k)
          clean[u].push_back(uintlen_t(g_div.mod(rng(), jn, seed)));
      }
      const auto cg = make_basic_forest<pi_version_v>(clean);
      const auto cln =
          opt_ns::calculate_eulerian_circuit_directed<pi_version_v>(cg);
      std::vector<std::vector<uintlen_t>> junk = clean;
      for (uintlen_t u = 0; u < jn; ++u)
        if (g_div.mod(rng(), 3, seed) == 0) {
          junk[u].push_back(jn + 1);
          junk[u].push_back(uintlen_t(-1));
          junk[u].push_back(jn + 4);
          junk[u].push_back(uintlen_t(1) << (sizeof(uintlen_t) * 8 - 1));
        }
      const auto jg = make_basic_forest<pi_version_v>(junk);
      const auto jrun =
          opt_ns::calculate_eulerian_circuit_directed<pi_version_v>(jg);
      if (jrun.ok != cln.ok || jrun.first_node != cln.first_node)
        fail("euler-dir-junk-verdict", seed);
      if (pairs_of_(jg, jrun.edges) != pairs_of_(cg, cln.edges))
        fail("euler-dir-junk-tour-pairs", seed);
      g_checks += 2;
    }
    { // the undirected face -- the triangle + a self pair , junk appended
      std::vector<std::vector<uintlen_t>> clean(3);
      clean[0].push_back(1);
      clean[0].push_back(2);
      clean[0].push_back(0); // the self pair 's first arc
      clean[0].push_back(0); // the self pair 's twin
      clean[1].push_back(0);
      clean[1].push_back(2);
      clean[2].push_back(0);
      clean[2].push_back(1);
      std::vector<std::vector<uintlen_t>> junk = clean;
      for (uintlen_t u = 0; u < 3; ++u)
        if (g_div.mod(rng(), 2, seed) == 0)
          junk[u].push_back(uintlen_t(-1));
      const auto cg = make_basic_forest<pi_version_v>(clean);
      const auto jg = make_basic_forest<pi_version_v>(junk);
      const auto cln =
          opt_ns::calculate_eulerian_circuit_undirected<pi_version_v>(cg);
      const auto jrun =
          opt_ns::calculate_eulerian_circuit_undirected<pi_version_v>(jg);
      if (jrun.ok != cln.ok || jrun.first_node != cln.first_node)
        fail("euler-undir-junk-verdict", seed);
      if (pairs_of_(jg, jrun.edges) != pairs_of_(cg, cln.edges))
        fail("euler-undir-junk-tour-pairs", seed);
      g_checks += 2;
    }
  }

  // ( s120e ) the degenerate boards -- edgeless , the lone node , the
  // lone self arc , the loop-only node , the ring , the undirected
  // path , the two-piece bail , the broken-symmetry twin
  {
    { // the edgeless board ( n >= 1 -- the walk 's start is real )
      std::vector<std::vector<uintlen_t>> rows(3);
      const auto g = make_basic_forest<pi_version_v>(rows);
      const auto dc =
          opt_ns::calculate_eulerian_circuit_directed<pi_version_v>(g);
      const auto dp = opt_ns::calculate_eulerian_path_directed<pi_version_v>(g);
      const auto uc =
          opt_ns::calculate_eulerian_circuit_undirected<pi_version_v>(g);
      const auto up =
          opt_ns::calculate_eulerian_path_undirected<pi_version_v>(g);
      if (!dc.ok || !dp.ok || !uc.ok || !up.ok || !dc.edges.empty() ||
          !dp.edges.empty() || !uc.edges.empty() || !up.edges.empty() ||
          dc.first_node != 0 || uc.first_node != 0)
        fail("euler-edgeless-board", seed);
      g_checks++;
    }
    { // the lone node with a lone self arc ( the undirected lone-arc face )
      std::vector<std::vector<uintlen_t>> rows(1);
      rows[0].push_back(0);
      const auto g = make_basic_forest<pi_version_v>(rows);
      const auto dc =
          opt_ns::calculate_eulerian_circuit_directed<pi_version_v>(g);
      if (!dc.ok || dc.edges.size() != 1 || dc.first_node != 0)
        fail("euler-lone-self-arc-directed", seed);
      const auto uc =
          opt_ns::calculate_eulerian_circuit_undirected<pi_version_v>(g);
      if (!uc.ok || uc.edges.size() != 1 || uc.first_node != 0)
        fail("euler-lone-self-arc-undirected", seed);
      g_checks++;
    }
    { // the loop-only node ( the self PAIR -- one tour arc for the pair )
      std::vector<std::vector<uintlen_t>> rows(1);
      rows[0].push_back(0);
      rows[0].push_back(0);
      const auto g = make_basic_forest<pi_version_v>(rows);
      const auto dc =
          opt_ns::calculate_eulerian_circuit_directed<pi_version_v>(g);
      if (!dc.ok || dc.edges.size() != 2)
        fail("euler-loop-only-directed", seed);
      const auto uc =
          opt_ns::calculate_eulerian_circuit_undirected<pi_version_v>(g);
      if (!uc.ok || uc.edges.size() != 1)
        fail("euler-loop-only-undirected", seed);
      g_checks++;
    }
    { // the ring -- the circuit and the path agree
      std::vector<std::vector<uintlen_t>> rows(3);
      rows[0].push_back(1);
      rows[1].push_back(2);
      rows[2].push_back(0);
      const auto g = make_basic_forest<pi_version_v>(rows);
      const auto cir =
          opt_ns::calculate_eulerian_circuit_directed<pi_version_v>(g);
      const auto pth =
          opt_ns::calculate_eulerian_path_directed<pi_version_v>(g);
      if (!cir.ok || cir.edges.size() != 3 || cir.edges != pth.edges ||
          pth.first_node != cir.first_node)
        fail("euler-ring-circuit-path-agree", seed);
      g_checks++;
    }
    { // the undirected path graph -- two odd ends , the circuit refuses
      std::vector<std::vector<uintlen_t>> rows(3);
      rows[0].push_back(1);
      rows[1].push_back(0);
      rows[1].push_back(2);
      rows[2].push_back(1);
      const auto g = make_basic_forest<pi_version_v>(rows);
      const auto p =
          opt_ns::calculate_eulerian_path_undirected<pi_version_v>(g);
      if (!p.ok || p.first_node != 0 || p.edges.size() != 2)
        fail("euler-undir-path-graph", seed);
      if (opt_ns::calculate_eulerian_circuit_undirected<pi_version_v>(g).ok)
        fail("euler-undir-path-graph-circuit-refuses", seed);
      g_checks++;
    }
    { // the two-piece bail -- the odd pair beside the even triangle
      std::vector<std::vector<uintlen_t>> rows(5);
      rows[0].push_back(1);
      rows[1].push_back(0);
      rows[2].push_back(3);
      rows[2].push_back(4);
      rows[3].push_back(2);
      rows[3].push_back(4);
      rows[4].push_back(2);
      rows[4].push_back(3);
      const auto g = make_basic_forest<pi_version_v>(rows);
      if (opt_ns::calculate_eulerian_path_undirected<pi_version_v>(g).ok)
        fail("euler-undir-two-piece-bail", seed);
      g_checks++;
    }
    { // the broken-symmetry twin -- the consumer marks only e itself
      std::vector<std::vector<uintlen_t>> rows(2);
      rows[0].push_back(1);
      const auto g = make_basic_forest<pi_version_v>(rows);
      std::vector<char> got(1, 0);
      opt_ns::detail::euler_consume_twin_<pi_version_v>(got, g, 0, 0);
      if (!got[0])
        fail("euler-consume-twin-broken-symmetry", seed);
      g_checks++;
    }
  }

  // ===== part two -- the reachability-matching-arc-set family =====

  // ( s120f ) the guarded transposes -- the flat count-then-fill CSR
  // kernels the reducible engine rides ( the transpose indexes rows
  // by target -- the junk guard is the point ) vs my own
  // junk-guarded transpose / filter
  {
    const uintlen_t gn = uintlen_t(2 + g_div.mod(rng(), 6, seed));
    std::vector<std::vector<uintlen_t>> rows(gn);
    for (uintlen_t u = 0; u < gn; ++u) {
      const uintlen_t out = uintlen_t(g_div.mod(rng(), 4, seed));
      for (uintlen_t k = 0; k < out; ++k)
        rows[u].push_back(uintlen_t(g_div.mod(rng(), gn, seed)));
      if (g_div.mod(rng(), 3, seed) == 0) { // self + parallels + junk
        rows[u].push_back(gn + 1);
        rows[u].push_back(uintlen_t(-1));
        rows[u].push_back(uintlen_t(1) << (sizeof(uintlen_t) * 8 - 1));
      }
    }
    const auto g = make_basic_forest<pi_version_v>(rows);
    { // make_guarded_preds_ vs my own transpose ( the u-ascending fill ,
      // the n+1 phantom row kept )
      const auto preds = opt_ns::detail::make_guarded_preds_<pi_version_v>(g);
      std::vector<std::vector<uintlen_t>> want(gn);
      for (uintlen_t u = 0; u < gn; ++u)
        for (uintlen_t v : rows[u])
          if (v < gn)
            want[v].push_back(u);
      std::vector<uintlen_t> wb(gn + 1, 0);
      for (uintlen_t v = 0; v < gn; ++v)
        wb[v + 1] = wb[v] + uintlen_t(want[v].size());
      std::vector<uintlen_t> we{};
      for (uintlen_t v = 0; v < gn; ++v)
        for (uintlen_t u : want[v])
          we.push_back(u);
      if (preds.nodes_index != wb)
        fail("guarded-preds-nodes-index", seed);
      if (preds.edges != we)
        fail("guarded-preds-edges", seed);
      g_checks += 2;
    }
    { // make_guarded_forward_ vs my own filtered rows ( the per-row
      // order kept , the forest 's own n-sized nodes_index )
      const auto fwd = opt_ns::detail::make_guarded_forward_<pi_version_v>(g);
      std::vector<std::vector<uintlen_t>> want(gn);
      for (uintlen_t u = 0; u < gn; ++u)
        for (uintlen_t v : rows[u])
          if (v < gn)
            want[u].push_back(v);
      std::vector<uintlen_t> wb(gn + 1, 0);
      for (uintlen_t u = 0; u < gn; ++u)
        wb[u + 1] = wb[u] + uintlen_t(want[u].size());
      std::vector<uintlen_t> we{};
      for (uintlen_t u = 0; u < gn; ++u)
        for (uintlen_t v : want[u])
          we.push_back(v);
      wb.pop_back(); // the phantom row is the transpose 's own quirk
      if (fwd.nodes_index != wb)
        fail("guarded-forward-nodes-index", seed);
      if (fwd.edges != we)
        fail("guarded-forward-edges", seed);
      g_checks += 2;
    }
    { // the degenerate boards -- the empty and the lone junk row
      const std::vector<std::vector<uintlen_t>> empty_rows{};
      const auto eg = make_basic_forest<pi_version_v>(empty_rows);
      const auto epreds = opt_ns::detail::make_guarded_preds_<pi_version_v>(eg);
      const auto efwd = opt_ns::detail::make_guarded_forward_<pi_version_v>(eg);
      if (epreds.nodes_index.size() != 1 || epreds.nodes_index[0] != 0 ||
          !epreds.edges.empty() || !efwd.nodes_index.empty() ||
          !efwd.edges.empty())
        fail("guarded-transposes-empty", seed);
      g_checks++;
      std::vector<std::vector<uintlen_t>> lone(1);
      lone[0].push_back(5); // a lone junk target
      const auto lg = make_basic_forest<pi_version_v>(lone);
      const auto lpreds = opt_ns::detail::make_guarded_preds_<pi_version_v>(lg);
      const auto lfwd = opt_ns::detail::make_guarded_forward_<pi_version_v>(lg);
      // the forward builder 's own row convention : nodes_index . size ( )
      // == n ( ONE row-begin word for the lone node , the n+1 phantom row
      // the transpose 's own quirk ) -- non-empty at n 1 , its [ 0 ] the
      // row begin 0 , the junk arc dropped from the edges
      if (lpreds.nodes_index.size() != 2 || lpreds.nodes_index[0] != 0 ||
          lpreds.nodes_index[1] != 0 || !lpreds.edges.empty() ||
          lfwd.nodes_index.size() != 1 || lfwd.nodes_index[0] != 0 ||
          !lfwd.edges.empty())
        fail("guarded-transposes-lone-junk", seed);
      g_checks++;
    }
  }

  // ( s120g ) the exact feedback arc set -- the events face vs the
  // range face vs my permutation sweep ( the least backward weight
  // over the node orders , a self loop backward under every order ) ,
  // the topological-order certificate , the junk arm
  {
    const uintlen_t fn = uintlen_t(2 + g_div.mod(rng(), 5, seed));
    std::vector<std::vector<uintlen_t>> rows(fn);
    std::vector<pair_t<uintlen_t, uintlen_t>> arcs{};
    for (uintlen_t u = 0; u < fn; ++u) {
      const uintlen_t out = uintlen_t(g_div.mod(rng(), 4, seed));
      for (uintlen_t k = 0; k < out; ++k) {
        const uintlen_t v = uintlen_t(g_div.mod(rng(), fn, seed));
        rows[u].push_back(v);
        arcs.push_back(pair_t<uintlen_t, uintlen_t>{u, v});
      }
    }
    const uintlen_t m = uintlen_t(arcs.size());
    std::vector<uintlen_t> w(m);
    for (uintlen_t e = 0; e < m; ++e)
      w[e] = uintlen_t(1 + g_div.mod(rng(), 9, seed));
    const auto g = make_basic_forest<pi_version_v>(rows);
    std::vector<uintlen_t> stream{};
    const auto ev =
        opt_ns::calculate_minimum_feedback_arc_set_events<pi_version_v>(
            g, [&](uintlen_t e) noexcept { return w[size_t(e)]; },
            [&](uintlen_t e) noexcept { stream.push_back(e); });
    const auto rgf =
        opt_ns::calculate_minimum_feedback_arc_set<pi_version_v>(g, w);
    if (ev.removed_arcs != rgf.removed_arcs || ev.order != rgf.order ||
        ev.total_weight != rgf.total_weight)
      fail("fas-events-vs-range", seed);
    if (stream != ev.removed_arcs)
      fail("fas-stream-is-removed-ascending", seed);
    g_checks += 2;
    std::vector<char> rm(m, 0); // the shape -- ids unique + in range ,
    uintlen_t rws = 0;          // the weight the removed sum , the self
    for (uintlen_t e : ev.removed_arcs) { // loops all removed
      if (e >= m || rm[e]) {
        fail("fas-removed-ids", seed);
        break;
      }
      rm[e] = 1;
      rws += w[e];
    }
    if (rws != ev.total_weight)
      fail("fas-weight-sum", seed);
    for (uintlen_t e = 0; e < m; ++e)
      if (arcs[e].first == arcs[e].second && !rm[e])
        fail("fas-self-loops-removed", seed);
    g_checks += 3;
    if (ev.order.size() == fn) {     // the certificate -- a permutation ,
      std::vector<char> seen(fn, 0); // the survivors forward under it
      bool perm = true;
      for (uintlen_t u : ev.order)
        if (u >= fn || seen[u])
          perm = false;
        else
          seen[u] = 1;
      if (!perm)
        fail("fas-order-permutation", seed);
      else {
        std::vector<uintlen_t> pos(fn, 0);
        for (uintlen_t i = 0; i < fn; ++i)
          pos[ev.order[i]] = i;
        for (uintlen_t e = 0; e < m; ++e)
          if (!rm[e] && arcs[e].first != arcs[e].second &&
              pos[arcs[e].first] >= pos[arcs[e].second])
            fail("fas-order-respects-survivors", seed);
      }
      g_checks++;
    } else
      fail("fas-order-shape", seed);
    { // THE SWEEP -- the least backward weight over every node order
      std::vector<uintlen_t> perm(fn);
      for (uintlen_t i = 0; i < fn; ++i)
        perm[i] = i;
      uintlen_t brute = ~uintlen_t(0);
      do {
        std::vector<uintlen_t> pos(fn, 0);
        for (uintlen_t i = 0; i < fn; ++i)
          pos[perm[i]] = i;
        uintlen_t bw = 0;
        for (uintlen_t e = 0; e < m; ++e)
          if (arcs[e].first == arcs[e].second ||
              pos[arcs[e].first] > pos[arcs[e].second])
            bw += w[e];
        brute = bw < brute ? bw : brute;
      } while (std::next_permutation(perm.begin(), perm.end()));
      if (ev.total_weight != brute)
        fail("fas-vs-permutation-sweep", seed);
      g_checks++;
    }
    { // the junk arm -- junk appended at the row ends , the weights
      // mapped along , the logical answer unchanged
      std::vector<std::vector<uintlen_t>> jrows = rows;
      for (uintlen_t u = 0; u < fn; ++u)
        if (g_div.mod(rng(), 3, seed) == 0) {
          jrows[u].push_back(fn + 2);
          jrows[u].push_back(uintlen_t(-1));
        }
      const auto jg = make_basic_forest<pi_version_v>(jrows);
      std::vector<uintlen_t> rowbase(fn + 1, 0), jrowbase(fn + 1, 0);
      for (uintlen_t u = 0; u < fn; ++u) {
        rowbase[u + 1] = rowbase[u] + uintlen_t(rows[u].size());
        jrowbase[u + 1] = jrowbase[u] + uintlen_t(jrows[u].size());
      }
      std::vector<uintlen_t> w2(jg.edge_count(), 1);
      for (uintlen_t u = 0; u < fn; ++u)
        for (uintlen_t k = 0; k < rows[u].size(); ++k)
          w2[jrowbase[u] + k] = w[rowbase[u] + k];
      const auto jrun =
          opt_ns::calculate_minimum_feedback_arc_set<pi_version_v>(jg, w2);
      if (jrun.order != ev.order || jrun.total_weight != ev.total_weight)
        fail("fas-junk-order-weight", seed);
      if (pairs_of_(jg, jrun.removed_arcs) != pairs_of_(g, ev.removed_arcs))
        fail("fas-junk-removed-pairs", seed);
      g_checks += 2;
    }
  }

  // ( s120h ) the ramachandran engine -- the reducible board ( a
  // rooted tree + back arcs climbing it , the idoms the tree parents ,
  // the self loops always removed ) : the four forms byte for byte ,
  // the exactness pin vs the sweep , the packing bound , the
  // certificate , the junk arm , the irreducible face
  {
    const uintlen_t rn = uintlen_t(3 + g_div.mod(rng(), 5, seed));
    std::vector<std::vector<uintlen_t>> rrows(rn);
    std::vector<uintlen_t> par(rn, uintlen_t(-1));
    for (uintlen_t u = 1; u < rn; ++u) {
      const uintlen_t p = uintlen_t(g_div.mod(rng(), u, seed));
      par[u] = p;
      rrows[p].push_back(u);
    }
    const uintlen_t back = uintlen_t(g_div.mod(rng(), 6, seed));
    for (uintlen_t k = 0; k < back; ++k) {
      uintlen_t u = uintlen_t(1 + g_div.mod(rng(), rn - 1, seed));
      uintlen_t a = u;
      for (uintlen_t step = g_div.mod(rng(), 3, seed); step--;)
        if (par[a] != uintlen_t(-1))
          a = par[a];
      if (a == u)
        continue; // not a back arc here -- the self loops ride below
      rrows[u].push_back(a);
    }
    for (uintlen_t u = 0; u < rn; ++u)
      if (g_div.mod(rng(), 3, seed) == 0)
        rrows[u].push_back(u); // a self loop -- backward under every order
    const auto g = make_basic_forest<pi_version_v>(rrows);
    const uintlen_t rm_count = g.edge_count();
    std::vector<uintlen_t> rw(rm_count);
    for (uintlen_t e = 0; e < rm_count; ++e)
      rw[e] = uintlen_t(1 + g_div.mod(rng(), 9, seed));
    std::vector<uintlen_t> idoms(rn, 0); // the tree parents , the root
    for (uintlen_t u = 1; u < rn; ++u)   // self-idomed ( the dominator
      idoms[u] = par[u];                 // chain walk 's own vocabulary )
    std::vector<pair_t<uintlen_t, uintlen_t>> rfarcs(rm_count);
    { // the forest 's own arc table ( row-major ids )
      auto redge_ids = g.index_range();
      for (uintlen_t u = 0; u < rn; ++u)
        for (uintlen_t e : redge_ids[u])
          rfarcs[e] = pair_t<uintlen_t, uintlen_t>{u, g.get_edge_to(e)};
    }
    std::vector<uintlen_t> s1{}, s2{};
    const auto ev_a =
        opt_ns::calculate_minimum_feedback_arc_set_reducible_events<
            pi_version_v>(
            0, g, [&](uintlen_t e) noexcept { return rw[size_t(e)]; },
            [&](uintlen_t e) noexcept { s1.push_back(e); });
    const auto ev_b = opt_ns::
        calculate_minimum_feedback_arc_set_reducible_given_dominators_events<
            pi_version_v>(
            0, g, [&](uintlen_t e) noexcept { return rw[size_t(e)]; }, idoms,
            [&](uintlen_t e) noexcept { s2.push_back(e); });
    const auto rg_a =
        opt_ns::calculate_minimum_feedback_arc_set_reducible<pi_version_v>(0, g,
                                                                           rw);
    const auto rg_b =
        opt_ns::calculate_minimum_feedback_arc_set_reducible_given_dominators<
            pi_version_v>(0, g, rw, idoms);
    if (ev_a.reducible != ev_b.reducible ||
        ev_a.total_weight != ev_b.total_weight ||
        ev_a.packing_weight != ev_b.packing_weight ||
        ev_a.removed_arcs != ev_b.removed_arcs || ev_a.order != ev_b.order)
      fail("rfas-events-two-forms", seed);
    if (ev_a.reducible != rg_a.reducible ||
        ev_a.total_weight != rg_a.total_weight ||
        ev_a.packing_weight != rg_a.packing_weight ||
        ev_a.removed_arcs != rg_a.removed_arcs || ev_a.order != rg_a.order)
      fail("rfas-events-vs-range", seed);
    if (ev_a.reducible != rg_b.reducible ||
        ev_a.total_weight != rg_b.total_weight ||
        ev_a.packing_weight != rg_b.packing_weight ||
        ev_a.removed_arcs != rg_b.removed_arcs || ev_a.order != rg_b.order)
      fail("rfas-given-range-face", seed);
    if (s1 != ev_a.removed_arcs || s2 != ev_a.removed_arcs)
      fail("rfas-stream-ascending", seed);
    g_checks += 4;
    if (!ev_a.reducible)
      fail("rfas-construction-not-reducible", seed);
    else {
      std::vector<char> rrm(rm_count, 0);
      uintlen_t rrws = 0;
      for (uintlen_t e : ev_a.removed_arcs) {
        if (e >= rm_count || rrm[e]) {
          fail("rfas-removed-ids", seed);
          break;
        }
        rrm[e] = 1;
        rrws += rw[e];
      }
      if (rrws != ev_a.total_weight)
        fail("rfas-weight-sum", seed);
      if (ev_a.packing_weight > ev_a.total_weight)
        fail("rfas-packing-bounds", seed);
      for (uintlen_t e = 0; e < rm_count; ++e)
        if (rfarcs[e].first == rfarcs[e].second && !rrm[e])
          fail("rfas-self-loops-removed", seed);
      g_checks += 4;
      if (ev_a.order.size() == rn) {
        std::vector<uintlen_t> pos(rn, 0);
        std::vector<char> seen(rn, 0);
        bool perm = true;
        for (uintlen_t u : ev_a.order)
          if (u >= rn || seen[u])
            perm = false;
          else
            seen[u] = 1;
        if (!perm)
          fail("rfas-order-permutation", seed);
        else {
          for (uintlen_t i = 0; i < rn; ++i)
            pos[ev_a.order[i]] = i;
          for (uintlen_t e = 0; e < rm_count; ++e)
            if (!rrm[e] && rfarcs[e].first != rfarcs[e].second &&
                rfarcs[e].second < rn &&
                pos[rfarcs[e].first] >= pos[rfarcs[e].second])
              fail("rfas-order-respects-survivors", seed);
        }
        g_checks++;
      }
      // THE EXACTNESS PIN -- the committed answer vs the exact sweep
      const auto sweep =
          opt_ns::calculate_minimum_feedback_arc_set<pi_version_v>(g, rw);
      if (ev_a.total_weight != sweep.total_weight)
        fail("rfas-vs-exact-sweep", seed);
      g_checks++;
    }
    { // the junk arm -- junk appended at the row ends , the weights
      // mapped along , the logical answer unchanged
      std::vector<std::vector<uintlen_t>> jrows = rrows;
      for (uintlen_t u = 0; u < rn; ++u)
        if (g_div.mod(rng(), 3, seed) == 0) {
          jrows[u].push_back(rn + 2);
          jrows[u].push_back(uintlen_t(-1));
        }
      const auto jg = make_basic_forest<pi_version_v>(jrows);
      std::vector<uintlen_t> rowbase(rn + 1, 0), jrowbase(rn + 1, 0);
      for (uintlen_t u = 0; u < rn; ++u) {
        rowbase[u + 1] = rowbase[u] + uintlen_t(rrows[u].size());
        jrowbase[u + 1] = jrowbase[u] + uintlen_t(jrows[u].size());
      }
      std::vector<uintlen_t> w2(jg.edge_count(), 1);
      for (uintlen_t u = 0; u < rn; ++u)
        for (uintlen_t k = 0; k < rrows[u].size(); ++k)
          w2[jrowbase[u] + k] = rw[rowbase[u] + k];
      const auto j_ev =
          opt_ns::calculate_minimum_feedback_arc_set_reducible_events<
              pi_version_v>(
              0, jg, [&](uintlen_t e) noexcept { return w2[size_t(e)]; },
              [&](uintlen_t) noexcept {});
      const auto j_rg =
          opt_ns::calculate_minimum_feedback_arc_set_reducible<pi_version_v>(
              0, jg, w2);
      if (j_ev.reducible != ev_a.reducible ||
          j_ev.total_weight != ev_a.total_weight ||
          j_ev.packing_weight != ev_a.packing_weight ||
          j_ev.order != ev_a.order)
        fail("rfas-junk-verdict", seed);
      if (j_rg.reducible != j_ev.reducible || j_rg.order != j_ev.order ||
          j_rg.total_weight != j_ev.total_weight ||
          j_rg.packing_weight != j_ev.packing_weight)
        fail("rfas-junk-two-forms", seed);
      if (pairs_of_(jg, j_ev.removed_arcs) != pairs_of_(g, ev_a.removed_arcs))
        fail("rfas-junk-removed-pairs", seed);
      g_checks += 3;
    }
    { // the irreducible face -- no dominator back arc strips the loop
      // 1 <-> 3 , the engine refuses and answers nothing
      std::vector<std::vector<uintlen_t>> irows(4);
      irows[0].push_back(1);
      irows[0].push_back(2);
      irows[1].push_back(3);
      irows[2].push_back(3);
      irows[3].push_back(1);
      const auto ig = make_basic_forest<pi_version_v>(irows);
      std::vector<uintlen_t> iw(5);
      for (uintlen_t e = 0; e < 5; ++e)
        iw[e] = uintlen_t(1 + g_div.mod(rng(), 9, seed));
      std::vector<uintlen_t> iidoms(4, 0); // the real idoms ( all 0 )
      std::vector<uintlen_t> is{};
      const auto ir =
          opt_ns::calculate_minimum_feedback_arc_set_reducible_events<
              pi_version_v>(
              0, ig, [&](uintlen_t e) noexcept { return iw[size_t(e)]; },
              [&](uintlen_t e) noexcept { is.push_back(e); });
      const auto ir2 = opt_ns::
          calculate_minimum_feedback_arc_set_reducible_given_dominators_events<
              pi_version_v>(
              0, ig, [&](uintlen_t e) noexcept { return iw[size_t(e)]; },
              iidoms, [&](uintlen_t) noexcept {});
      if (ir.reducible || ir2.reducible)
        fail("rfas-irreducible-verdict", seed);
      if (!ir.removed_arcs.empty() || !ir.order.empty() ||
          ir.total_weight != 0 || ir.packing_weight != 0 ||
          !ir2.removed_arcs.empty() || !ir2.order.empty())
        fail("rfas-irreducible-empties", seed);
      if (!is.empty())
        fail("rfas-irreducible-stream-silent", seed);
      g_checks += 3;
    }
  }

  // ( s120i ) cycle nodes vs my closure SCC mirror ( an SCC size over
  // 1 or a self loop -- the closure decides both directions )
  {
    const uintlen_t cn = uintlen_t(2 + g_div.mod(rng(), 5, seed));
    std::vector<std::vector<uintlen_t>> crows(cn);
    for (uintlen_t u = 0; u < cn; ++u) {
      const uintlen_t out = uintlen_t(g_div.mod(rng(), 4, seed));
      for (uintlen_t k = 0; k < out; ++k)
        crows[u].push_back(uintlen_t(g_div.mod(rng(), cn, seed)));
    }
    const auto cg = make_basic_forest<pi_version_v>(crows);
    const auto cyc = opt_ns::calculate_cycle_nodes<pi_version_v>(cg);
    const auto reach = closure_(crows);
    for (uintlen_t u = 0; u < cn; ++u) {
      bool self = false;
      for (uintlen_t v : crows[u])
        self = self || v == u;
      bool pair = false;
      for (uintlen_t v = 0; v < cn; ++v)
        if (v != u && reach[u][v] && reach[v][u])
          pair = true;
      if (bool(cyc[u]) != (self || pair))
        fail("cycle-nodes-vs-closure", seed);
    }
    g_checks++;
    { // the degenerate boards -- the empty and the lone self loop
      const std::vector<std::vector<uintlen_t>> erows{};
      const auto eg = make_basic_forest<pi_version_v>(erows);
      if (!opt_ns::calculate_cycle_nodes<pi_version_v>(eg).empty())
        fail("cycle-nodes-empty", seed);
      std::vector<std::vector<uintlen_t>> lrows(1);
      lrows[0].push_back(0);
      const auto lg = make_basic_forest<pi_version_v>(lrows);
      const auto lc = opt_ns::calculate_cycle_nodes<pi_version_v>(lg);
      if (lc.size() != 1 || !lc[0])
        fail("cycle-nodes-lone-self-loop", seed);
      g_checks++;
    }
  }

  // ( s120j ) the transitive reduction of a DAG -- events vs plain ,
  // reachability preserved exactly , every kept arc load-bearing ,
  // the keep list ascending
  {
    const uintlen_t dn = uintlen_t(2 + g_div.mod(rng(), 5, seed));
    std::vector<std::vector<uintlen_t>> drows(dn);
    std::vector<pair_t<uintlen_t, uintlen_t>> darcs{};
    for (uintlen_t u = 0; u + 1 < dn; ++u) {
      const uintlen_t out = uintlen_t(g_div.mod(rng(), 3, seed));
      for (uintlen_t k = 0; k < out; ++k) {
        const uintlen_t v =
            uintlen_t(1 + u + g_div.mod(rng(), dn - 1 - u, seed));
        drows[u].push_back(v);
        darcs.push_back(pair_t<uintlen_t, uintlen_t>{u, v});
      }
    }
    const uintlen_t dm = uintlen_t(darcs.size());
    const auto dg = make_basic_forest<pi_version_v>(drows);
    std::vector<uintlen_t> keep_stream{};
    const auto tev =
        opt_ns::calculate_transitive_reduction_dag_events<pi_version_v>(
            dg, [&](uintlen_t e) noexcept { keep_stream.push_back(e); });
    const auto tpl =
        opt_ns::calculate_transitive_reduction_dag<pi_version_v>(dg);
    if (tev.keep_edges != tpl.keep_edges)
      fail("tr-events-vs-plain", seed);
    if (keep_stream != tev.keep_edges)
      fail("tr-stream-keep-ascending", seed);
    g_checks += 2;
    std::vector<char> keep(dm, 0);
    for (uintlen_t e : tev.keep_edges) {
      if (e >= dm) {
        fail("tr-keep-ids", seed);
        break;
      }
      keep[e] = 1;
    }
    {
      bool asc = true;
      for (uintlen_t i = 1; i < tev.keep_edges.size(); ++i)
        asc = asc && tev.keep_edges[i - 1] < tev.keep_edges[i];
      if (!asc)
        fail("tr-keep-ascending", seed);
      g_checks++;
    }
    const auto want = closure_masked_(darcs, std::vector<char>(dm, 1), dn);
    const auto got = closure_masked_(darcs, keep, dn);
    for (uintlen_t i = 0; i < dn; ++i)
      for (uintlen_t j = 0; j < dn; ++j)
        if (got[i][j] != want[i][j])
          fail("tr-reachability-preserved", seed);
    g_checks++;
    for (uintlen_t e = 0; e < dm; ++e) // every kept arc is load-bearing :
      if (keep[e]) { // dropping it alone loses a reachability pair
        std::vector<char> minus = keep;
        minus[e] = 0;
        const auto got2 = closure_masked_(darcs, minus, dn);
        bool bearing = false;
        for (uintlen_t i = 0; i < dn && !bearing; ++i)
          for (uintlen_t j = 0; j < dn && !bearing; ++j)
            if (want[i][j] && !got2[i][j])
              bearing = true;
        if (!bearing)
          fail("tr-arc-not-load-bearing", seed);
      }
    g_checks++;
    { // the degenerate boards -- the empty and the lone DAG node
      const std::vector<std::vector<uintlen_t>> erows{};
      const auto eg = make_basic_forest<pi_version_v>(erows);
      if (!opt_ns::calculate_transitive_reduction_dag<pi_version_v>(eg)
               .keep_edges.empty())
        fail("tr-empty", seed);
      std::vector<std::vector<uintlen_t>> lrows(1);
      const auto lg = make_basic_forest<pi_version_v>(lrows);
      if (!opt_ns::calculate_transitive_reduction_dag<pi_version_v>(lg)
               .keep_edges.empty())
        fail("tr-lone-node", seed);
      g_checks++;
    }
  }

  // ( s120k ) the minimum equivalent arc set -- events vs plain ,
  // reachability preserved exactly , the per-SCC bound + the
  // one-arc-per-condensed-pair rule against my own SCC classes
  {
    const uintlen_t mn = uintlen_t(2 + g_div.mod(rng(), 5, seed));
    std::vector<std::vector<uintlen_t>> mrows(mn);
    std::vector<pair_t<uintlen_t, uintlen_t>> marcs{};
    for (uintlen_t u = 0; u < mn; ++u) {
      const uintlen_t out = uintlen_t(g_div.mod(rng(), 4, seed));
      for (uintlen_t k = 0; k < out; ++k) {
        const uintlen_t v = uintlen_t(g_div.mod(rng(), mn, seed));
        mrows[u].push_back(v);
        marcs.push_back(pair_t<uintlen_t, uintlen_t>{u, v});
      }
    }
    const uintlen_t mm = uintlen_t(marcs.size());
    const auto mg = make_basic_forest<pi_version_v>(mrows);
    std::vector<uintlen_t> keep_stream{};
    const auto mev =
        opt_ns::calculate_minimum_equivalent_arc_set_events<pi_version_v>(
            mg, [&](uintlen_t e) noexcept { keep_stream.push_back(e); });
    const auto mpl =
        opt_ns::calculate_minimum_equivalent_arc_set<pi_version_v>(mg);
    if (mev.keep_edges != mpl.keep_edges || mev.scc_count != mpl.scc_count ||
        mev.approx_scc_arcs != mpl.approx_scc_arcs)
      fail("meg-events-vs-plain", seed);
    if (keep_stream != mev.keep_edges)
      fail("meg-stream-keep-ascending", seed);
    g_checks += 2;
    std::vector<char> keep(mm, 0);
    for (uintlen_t e : mev.keep_edges) {
      if (e >= mm) {
        fail("meg-keep-ids", seed);
        break;
      }
      keep[e] = 1;
    }
    {
      bool asc = true;
      for (uintlen_t i = 1; i < mev.keep_edges.size(); ++i)
        asc = asc && mev.keep_edges[i - 1] < mev.keep_edges[i];
      if (!asc)
        fail("meg-keep-ascending", seed);
      g_checks++;
    }
    const auto want = closure_masked_(marcs, std::vector<char>(mm, 1), mn);
    const auto got = closure_masked_(marcs, keep, mn);
    for (uintlen_t i = 0; i < mn; ++i)
      for (uintlen_t j = 0; j < mn; ++j)
        if (got[i][j] != want[i][j])
          fail("meg-reachability-preserved", seed);
    g_checks++;
    { // my own SCC classes ( the closure leaders ) -- the count , the
      // per-SCC bound ( 2 * ( |S| - 1 ) ) , one arc per condensed pair
      std::vector<uintlen_t> comp(mn, 0);
      for (uintlen_t u = 0; u < mn; ++u)
        for (uintlen_t v = 0; v < mn; ++v)
          if (want[u][v] && want[v][u]) {
            comp[u] = v;
            break;
          }
      std::vector<char> leader(mn, 0);
      for (uintlen_t u = 0; u < mn; ++u)
        leader[comp[u]] = 1;
      uintlen_t ncomp = 0;
      for (uintlen_t u = 0; u < mn; ++u)
        if (leader[u])
          ++ncomp;
      if (mev.scc_count != ncomp)
        fail("meg-scc-count-vs-mirror", seed);
      g_checks++;
      std::vector<uintlen_t> csize(mn, 0);
      for (uintlen_t u = 0; u < mn; ++u)
        ++csize[comp[u]];
      std::vector<uintlen_t> kept_in(mn, 0);
      std::vector<std::vector<uint8_t>> seen(mn, std::vector<uint8_t>(mn, 0));
      for (uintlen_t e = 0; e < mm; ++e)
        if (keep[e]) {
          const uintlen_t cu = comp[marcs[e].first], cv = comp[marcs[e].second];
          if (cu == cv)
            ++kept_in[cu];
          else {
            if (seen[cu][cv])
              fail("meg-duplicate-condensed-arc", seed);
            seen[cu][cv] = 1;
          }
        }
      for (uintlen_t cu = 0; cu < mn; ++cu) {
        const uintlen_t bound = csize[cu] >= 2 ? 2 * (csize[cu] - 1) : 0;
        if (kept_in[cu] > bound)
          fail("meg-scc-bound", seed);
      }
      g_checks += 2;
    }
    { // the degenerate boards -- the empty board and the lone self
      // loop ( dropped : the diagonal already reaches )
      const std::vector<std::vector<uintlen_t>> erows{};
      const auto eg = make_basic_forest<pi_version_v>(erows);
      const auto emeg =
          opt_ns::calculate_minimum_equivalent_arc_set<pi_version_v>(eg);
      if (!emeg.keep_edges.empty() || emeg.scc_count != 0)
        fail("meg-empty", seed);
      std::vector<std::vector<uintlen_t>> lrows(1);
      lrows[0].push_back(0);
      const auto lg = make_basic_forest<pi_version_v>(lrows);
      const auto lmeg =
          opt_ns::calculate_minimum_equivalent_arc_set<pi_version_v>(lg);
      if (!lmeg.keep_edges.empty() || lmeg.scc_count != 1)
        fail("meg-lone-self-loop-dropped", seed);
      g_checks++;
    }
  }

  // ( s120l ) the empty boards of the whole family -- n == 0 ( the
  // euler faces never see it : their walk starts at node 0 ) + the
  // lone node with and without its self loop
  {
    const std::vector<std::vector<uintlen_t>> erows{};
    const auto eg = make_basic_forest<pi_version_v>(erows);
    const std::vector<uintlen_t> ew{};
    { // the exact FAS -- both faces answer nothing
      std::vector<uintlen_t> es{};
      const auto fev =
          opt_ns::calculate_minimum_feedback_arc_set_events<pi_version_v>(
              eg, [&](uintlen_t) noexcept { return uintlen_t(1); },
              [&](uintlen_t e) noexcept { es.push_back(e); });
      const auto frg =
          opt_ns::calculate_minimum_feedback_arc_set<pi_version_v>(eg, ew);
      if (!fev.removed_arcs.empty() || !fev.order.empty() ||
          fev.total_weight != 0 || !frg.removed_arcs.empty() ||
          !frg.order.empty() || frg.total_weight != 0 || !es.empty())
        fail("fas-empty-board", seed);
      g_checks++;
    }
    { // the reducible family -- the events + range forms answer
      // nothing , reducible held
      const auto a =
          opt_ns::calculate_minimum_feedback_arc_set_reducible_events<
              pi_version_v>(
              0, eg, [&](uintlen_t) noexcept { return uintlen_t(1); },
              [&](uintlen_t) noexcept {});
      const auto b =
          opt_ns::calculate_minimum_feedback_arc_set_reducible<pi_version_v>(
              0, eg, ew);
      if (!a.reducible || !a.removed_arcs.empty() || !a.order.empty() ||
          a.total_weight != 0 || a.packing_weight != 0 || !b.reducible ||
          b.total_weight != 0)
        fail("rfas-empty-board", seed);
      g_checks++;
    }
    { // the lone node + its self loop -- the FAS and the reducible
      // engine both pay for it , the exactness pin holds
      std::vector<std::vector<uintlen_t>> lrows(1);
      lrows[0].push_back(0);
      const auto lg = make_basic_forest<pi_version_v>(lrows);
      const std::vector<uintlen_t> lw{uintlen_t(1 + g_div.mod(rng(), 9, seed))};
      const auto f1 =
          opt_ns::calculate_minimum_feedback_arc_set<pi_version_v>(lg, lw);
      const auto r1 =
          opt_ns::calculate_minimum_feedback_arc_set_reducible<pi_version_v>(
              0, lg, lw);
      if (f1.removed_arcs.size() != 1 || f1.total_weight != lw[0] ||
          f1.order.size() != 1)
        fail("fas-lone-self-loop", seed);
      if (r1.removed_arcs.size() != 1 || r1.total_weight != lw[0] ||
          !r1.reducible || r1.total_weight != f1.total_weight)
        fail("rfas-lone-self-loop", seed);
      g_checks += 2;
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
inline int run_test_graph_fuzz_euler_s120_euler_rmas_family(int argc,
                                                            char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s120_euler_rmas_family",
      [](fn::fuzz_state_t &st) { fn::s120_euler_rmas_family(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
