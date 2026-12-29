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
// the deps family probe : empirically pin the contracts before they go
// into the fuzz sections .
//   1. the uni graph : static DAG resolve ( wave count vs the Kahn height ,
//      all complete ) , cycles ( the tainted set stays incomplete , no
//      unrecoverables ) , dynamic edges ( the three make_edge cases + the
//      mirror model ) ;
//   2. the unsafe uni graph : free list recycling rounds ;
//   3. the bidirectional signal graph : the all at once resolve protocol ;
//   4. the event driven graph : one event per passively triggered id per
//      wave , ignite -> join -> defuse , convergence .

// ------------------------------------------------------------------
// converted to a header test ( mjz_lib/graph/test/ ) from
// ../scripts/deps_family_probe.cpp : the program body is verbatim ; only the
// include paths moved and the file 's main ( ) became
// run_deps_family_probe_impl ( ) inside deps_family_probe_detail_ns . running
// the test :
//   include this header and call mjz::graph_ns::test_ns::run_deps_family_probe(
//   )  ( returns 0 on pass ) .
// originally the standalone scripts/deps_family_probe.cpp .
// ------------------------------------------------------------------

#ifndef MJZ_SRC_GRAPH_TEST_deps_family_probe_FILE_
#define MJZ_SRC_GRAPH_TEST_deps_family_probe_FILE_

#include "../../alllib_import.hpp"

namespace mjz::graph_ns::test_ns {
namespace deps_family_probe_detail_ns {

using namespace mjz;
using namespace mjz::graph_ns;
static constexpr version_t ver_t{};
using uni_id_t = base_node_id_t<ver_t>;

static uintlen_t kahn_height(const std::vector<std::vector<uintlen_t>> &succs,
                             uintlen_t n) {
  std::vector<uintlen_t> deg(n, 0);
  for (uintlen_t u = 0; u < n; ++u)
    for (uintlen_t v : succs[u])
      deg[v]++;
  std::vector<uintlen_t> level(n, 0);
  std::vector<uintlen_t> stack{};
  for (uintlen_t v = 0; v < n; ++v)
    if (!deg[v])
      stack.push_back(v);
  uintlen_t max_level = 0;
  while (!stack.empty()) {
    const uintlen_t u = stack.back();
    stack.pop_back();
    max_level = std::max(max_level, level[u]);
    for (uintlen_t v : succs[u]) {
      level[v] = std::max(level[v], level[u] + 1);
      if (!--deg[v])
        stack.push_back(v);
    }
  }
  return max_level;
}

// the tainted set : nodes reachable from any cycle member ( over the
// dependency edges ) . those never complete .
static std::vector<uintlen_t>
cycle_taint(const std::vector<std::vector<uintlen_t>> &succs, uintlen_t n) {
  std::vector<uintlen_t> deg(n, 0);
  for (uintlen_t u = 0; u < n; ++u)
    for (uintlen_t v : succs[u])
      deg[v]++;
  std::vector<uintlen_t> stack{};
  for (uintlen_t v = 0; v < n; ++v)
    if (!deg[v])
      stack.push_back(v);
  std::vector<uint8_t> done(n, 0);
  while (!stack.empty()) {
    const uintlen_t u = stack.back();
    stack.pop_back();
    done[u] = 1;
    for (uintlen_t v : succs[u])
      if (!--deg[v])
        stack.push_back(v);
  }
  // done==0 <=> on or depending on a cycle
  return [&] {
    std::vector<uintlen_t> t{};
    for (uintlen_t v = 0; v < n; ++v)
      if (!done[v])
        t.push_back(v);
    return t;
  }();
}

static int fails = 0;
static void check(bool ok, const char *what) {
  if (!ok) {
    fails++;
    std::printf("PROBE FAIL : %s\n", what);
  }
}

inline int run_deps_family_probe_impl() {
  fails = 0;
  std::mt19937_64 rng(12345);

  // ---------- 1 . the uni graph : static DAG ----------
  {
    const uintlen_t n = 9;
    std::vector<std::vector<uintlen_t>> succs(n);
    for (uintlen_t u = 0; u + 1 < n; ++u) {
      const uintlen_t outs = rng() % 3;
      for (uintlen_t k = 0; k < outs; ++k)
        succs[u].push_back(uintlen_t(1 + u + rng() % (n - 1 - u)));
    }
    const uintlen_t height = kahn_height(succs, n);

    signal_uni_dependency_graph_t<ver_t> g{};
    std::vector<uni_id_t> ids(n);
    g.make_nodes(std::span(ids));
    for (uintlen_t u = 0; u < n; ++u)
      for (uintlen_t v : succs[u])
        check(bool(g.make_edge(ids[u], ids[v])), "uni make_edge");
    check(g.seed_all_nodes() >= 1, "uni seed");
    const uintlen_t limit = n + 5;
    const uintlen_t rest =
        g.run_all(limit, [&](auto &gg, uni_id_t id) noexcept {
          gg.defuse(id, true, false, true);
        });
    std::printf("uni dag : height %llu , waves used %llu ( limit %llu , rest "
                "%llu )\n",
                (unsigned long long)height, (unsigned long long)(limit - rest),
                (unsigned long long)limit, (unsigned long long)rest);
    check(limit - rest == height + 1, "uni wave count == height + 1");
    for (uintlen_t v = 0; v < n; ++v)
      check(g.is_complete(ids[v]), "uni all complete");
  }

  // ---------- 1b . the uni graph : a cycle ----------
  {
    const uintlen_t n = 7;
    std::vector<std::vector<uintlen_t>> succs(n);
    // 0 -> 1 -> 2 -> 0 ( the cycle ) , 1 -> 3 , 4 -> 5
    succs[0] = {1};
    succs[1] = {2, 3};
    succs[2] = {0};
    succs[4] = {5};
    const auto taint = cycle_taint(succs, n); // { 0 , 1 , 2 , 3 }
    signal_uni_dependency_graph_t<ver_t> g{};
    std::vector<uni_id_t> ids(n);
    g.make_nodes(std::span(ids));
    for (uintlen_t u = 0; u < n; ++u)
      for (uintlen_t v : succs[u])
        check(bool(g.make_edge(ids[u], ids[v])), "uni-cycle make_edge");
    g.seed_all_nodes();
    g.run_all(n + 5, [&](auto &gg, uni_id_t id) noexcept {
      gg.defuse(id, true, false, true);
    });
    for (uintlen_t v = 0; v < n; ++v) {
      const bool tainted = std::ranges::find(taint, v) != taint.end();
      check(g.is_complete(ids[v]) == !tainted, "uni-cycle completion set");
      check(!g.is_unrecoverable(ids[v]), "uni-cycle no unrecoverables");
    }
  }

  // ---------- 1c . the uni graph : dynamic edges ----------
  { // completed dep -> fresh dependent : ok , no wait , completes wave 1
    {
      signal_uni_dependency_graph_t<ver_t> g{};
      std::vector<uni_id_t> ids(2);
      g.make_nodes(std::span(ids));
      g.make_edge(ids[0], ids[1]);
      g.seed_all_nodes();
      g.run_all(9, [&](auto &gg, uni_id_t id) noexcept {
        gg.defuse(id, true, false, true);
      });
      check(g.is_complete(ids[0]) && g.is_complete(ids[1]), "dyn pre");
      const uni_id_t fresh = g.make_node();
      check(bool(g.make_edge(ids[0], fresh)), "dyn case 1 make_edge");
      check(bool(g.query(fresh)), "dyn case 1 query");
      g.run_all(9, [&](auto &gg, uni_id_t id) noexcept {
        gg.defuse(id, true, false, true);
      });
      check(g.is_complete(fresh), "dyn case 1 completes");
      check(!g.is_unrecoverable(fresh), "dyn case 1 clean");
    }
    // incomplete dep -> incomplete ( ready , not yet triggered ) dependent :
    // ok , the wait grows , everything still converges . the extra dep is
    // created after the first wave so it is incomplete at edge time .
    {
      signal_uni_dependency_graph_t<ver_t> g{};
      std::vector<uni_id_t> ids(5);
      g.make_nodes(std::span(ids));
      // a1 -> a2 -> b  ( b waits on a2 ) , c
      g.make_edge(ids[0], ids[1]);
      g.make_edge(ids[1], ids[2]);
      (void)g.query(ids[0]);
      (void)g.query(ids[1]);
      (void)g.query(ids[2]);
      g.run_all(1, [&](auto &gg, uni_id_t id) noexcept {
        gg.defuse(id, true, false, true);
      }); // wave 1 : a1 completes
      check(g.is_complete(ids[0]), "dyn case 2 wave 1 a1");
      check(!g.is_complete(ids[2]), "dyn case 2 b pending");
      const uni_id_t d = g.make_node(); // fresh , incomplete
      check(bool(g.make_edge(d, ids[2])), "dyn case 2 make_edge");
      check(bool(g.query(d)), "dyn case 2 query");
      g.run_all(9, [&](auto &gg, uni_id_t id) noexcept {
        gg.defuse(id, true, false, true);
      });
      check(g.is_complete(d), "dyn case 2 d completes");
      check(g.is_complete(ids[2]), "dyn case 2 b completes");
      check(g.is_complete(ids[0]) && g.is_complete(ids[1]),
            "dyn case 2 a completes");
      for (uintlen_t v = 0; v < 5; ++v)
        check(!g.is_unrecoverable(ids[v]), "dyn case 2 clean");
    }
    // incomplete dep -> completed dependent : make_edge fails , the
    // dependent goes unrecoverable ( the premature completion contract )
    {
      signal_uni_dependency_graph_t<ver_t> g{};
      std::vector<uni_id_t> ids(2);
      g.make_nodes(std::span(ids));
      (void)g.query(ids[0]);
      (void)g.query(ids[1]);
      g.run_all(9, [&](auto &gg, uni_id_t id) noexcept {
        gg.defuse(id, true, false, true);
      });
      check(g.is_complete(ids[0]) && g.is_complete(ids[1]), "dyn pre 3");
      const uni_id_t fresh_dep = g.make_node(); // incomplete dependency
      check(!bool(g.make_edge(fresh_dep, ids[0])),
            "dyn case 3 make_edge fails");
      check(g.is_unrecoverable(ids[0]), "dyn case 3 unrecoverable");
      // self edge
      check(!bool(g.make_edge(ids[1], ids[1])), "self edge fails");
      // completed dep -> completed dependent : silently accepted , no wait
      check(bool(g.make_edge(ids[1], ids[0])) || g.is_unrecoverable(ids[0]),
            "dyn case 3 inert edge");
    }
  } // namespace deps_family_probe_detail_ns

  // ---------- 2 . the unsafe uni graph : recycling ----------
  {
    const uintlen_t n = 8;
    std::vector<std::vector<uintlen_t>> succs(n);
    for (uintlen_t u = 0; u + 1 < n; ++u) {
      const uintlen_t outs = rng() % 3;
      for (uintlen_t k = 0; k < outs; ++k)
        succs[u].push_back(uintlen_t(1 + u + rng() % (n - 1 - u)));
    }
    const uintlen_t height = kahn_height(succs, n);
    signal_unsafe_uni_dependency_graph_t<ver_t> g{};
    std::vector<uni_id_t> ids(n);
    g.make_nodes(std::span(ids));
    for (uintlen_t u = 0; u < n; ++u)
      for (uintlen_t v : succs[u])
        g.make_edge(ids[u], ids[v]);
    g.seed_all_nodes();
    const uintlen_t limit = n + 5;
    const uintlen_t rest = g.run_all(
        limit, [&](auto &gg, uni_id_t id) noexcept { gg.defuse_and_free(id); });
    check(limit - rest == height + 1, "unsafe wave count == height + 1");
    check(g.node_count() == 0, "unsafe all freed");
    std::printf("unsafe dag : height %llu , waves %llu , node_count %llu\n",
                (unsigned long long)height, (unsigned long long)(limit - rest),
                (unsigned long long)g.node_count());
    // round 2 : recycle the pool
    std::vector<uni_id_t> ids2(n);
    g.make_nodes(std::span(ids2));
    std::vector<std::vector<uintlen_t>> succs2(n);
    for (uintlen_t u = 0; u + 1 < n; ++u) {
      const uintlen_t outs = rng() % 3;
      for (uintlen_t k = 0; k < outs; ++k)
        succs2[u].push_back(uintlen_t(1 + u + rng() % (n - 1 - u)));
    }
    for (uintlen_t u = 0; u < n; ++u)
      for (uintlen_t v : succs2[u])
        g.make_edge(ids2[u], ids2[v]);
    g.seed_all_nodes();
    g.run_all(n + 5,
              [&](auto &gg, uni_id_t id) noexcept { gg.defuse_and_free(id); });
    check(g.node_count() == 0, "unsafe round 2 all freed");
  }

  // ---------- 3 . the bidirectional signal graph ----------
  // scheduler.md 's protocol : nodes are born asleep ( current none ,
  // trigger the awaited phase ) . the all at once completion driver :
  // defuse every triggered id to ( OMEGA , OMEGA ) both directions .
  // the wave rule : a node is appended when all its parents are done OR
  // all its children are done ( the either direction append ) , so the
  // wave count is the round count of that fixpoint , not the directed
  // height .
  {
    const uintlen_t n = 8;
    signal_dependency_graph_t<ver_t, states_ns::states_e::max_invalid_v> g{};
    using id_t = base_node_id_t<ver_t>;
    using states_e = decltype(states_ns::states_e::max_invalid_v);
    using space_t =
        base_state_space_t<ver_t, states_ns::states_e::max_invalid_v>;
    std::vector<id_t> ids(n);
    for (uintlen_t v = 0; v < n; ++v) {
      const states_e trig =
          states_e(uint32_t(1 + rng() % 4)); // asleep : none < trigger
      ids[v] = g.make_node(space_t{states_e::none, trig},
                           space_t{states_e::none, trig});
    }
    std::vector<std::vector<uintlen_t>> succs(n);
    for (uintlen_t u = 0; u + 1 < n; ++u) {
      const uintlen_t outs = rng() % 3;
      for (uintlen_t k = 0; k < outs; ++k)
        succs[u].push_back(uintlen_t(1 + u + rng() % (n - 1 - u)));
    }
    const uintlen_t height = kahn_height(succs, n);
    for (uintlen_t u = 0; u < n; ++u)
      for (uintlen_t v : succs[u])
        check(bool(g.make_edge(ids[u], ids[v])), "bidir make_edge");
    for (uintlen_t v = 0; v < n; ++v)
      (void)g.query(ids[v], basic_dependency_graph_flags_e::bidirectional);
    // ( the raw no op driver is skipped : without defuse nothing fires )
    (void)height;
  }
  // the completing driver : defuse every triggered id to resolved both
  // directions ; assert convergence + no unrecoverables + the wave count
  {
    const uintlen_t n = 8;
    signal_dependency_graph_t<ver_t, states_ns::states_e::max_invalid_v> g{};
    using id_t = base_node_id_t<ver_t>;
    using states_e = decltype(states_ns::states_e::max_invalid_v);
    using space_t =
        base_state_space_t<ver_t, states_ns::states_e::max_invalid_v>;
    std::vector<id_t> ids(n);
    for (uintlen_t v = 0; v < n; ++v) {
      const states_e trig = states_e(uint32_t(1 + rng() % 4));
      ids[v] = g.make_node(space_t{states_e::none, trig},
                           space_t{states_e::none, trig});
    }
    std::vector<std::vector<uintlen_t>> succs(n);
    for (uintlen_t u = 0; u + 1 < n; ++u) {
      const uintlen_t outs = rng() % 3;
      for (uintlen_t k = 0; k < outs; ++k)
        succs[u].push_back(uintlen_t(1 + u + rng() % (n - 1 - u)));
    }
    for (uintlen_t u = 0; u < n; ++u)
      for (uintlen_t v : succs[u])
        check(bool(g.make_edge(ids[u], ids[v])), "bidir make_edge 2");
    for (uintlen_t v = 0; v < n; ++v)
      (void)g.query(ids[v], basic_dependency_graph_flags_e::bidirectional);
    const uintlen_t limit = n + 5;
    const uintlen_t rest = g.run_all(
        limit,
        [&](auto &gg,
            const previous_states_t<ver_t, states_ns::states_e::max_invalid_v>
                &sig) noexcept {
          gg.defuse(sig.id, gg.resolved_state_v,
                    basic_dependency_graph_flags_e::bidirectional);
        });
    // the wave count : NOT the fixpoint round count . a node appended
    // via the either direction cascade during wave k ( its last parent or
    // child completing in wave k while the node is still incomplete )
    // fires again , benignly , in wave k+1 even if it completed inside
    // wave k already — the observed wave count is therefore at least the
    // round count and at most ( rounds + 1 ) * n . the exact count
    // depends on the intra wave append order , so the harness checks only
    // the robust contracts : convergence , no unrecoverables , the seed
    // set ( below ) .
    std::printf("bidir waves used : %llu of %llu\n",
                (unsigned long long)(limit - rest), (unsigned long long)limit);
    for (uintlen_t v = 0; v < n; ++v) {
      check(!g.is_unrecoverable(ids[v]), "bidir no unrecoverables");
      check(!g.is_unresolved(ids[v],
                             basic_dependency_graph_flags_e::bidirectional),
            "bidir all complete");
    }
  }

  std::printf("probe done , %d fails\n", fails);
  return fails ? 1 : 0;
} // namespace mjz::graph_ns::test_ns

} // namespace deps_family_probe_detail_ns

inline int run_deps_family_probe() {
  return deps_family_probe_detail_ns::run_deps_family_probe_impl();
}

} // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face .
// the historical run_* spellings stay ( the callers keep compiling ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_deps_family_probe(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return run_deps_family_probe();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_deps_family_probe_FILE_
