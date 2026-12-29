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
// usage_recycle.hpp -- a first-time user's package-registry impact-analysis
// workbench over a long editing session, built on graph/rdeps_query.hpp (the
// node-recycling unidirectional DAG, basic_unsafe_uni_dependency_graph_base_t).
// 12 packages with a natural dependency DAG; make_edge(P, D) means "D depends
// on P": P's slab lists P's dependents, D's in-degree counts unmet providers.
// Pinned, hand-derived first: reverse closure of orm (the re-test set), the
// forward closure (what orm needs), a full resolution run with every wave
// pinned, the recycling story (defuse_and_free archives slots, make_node /
// make_nodes reuse them LIFO, node_size_limit vs node_count), an interrupted
// session and its fail view, and a defuse_and_yield micro-session.  All facts
// cross-checked against a naive oracle (plain BFS / Kahn over the raw rows).

#ifndef MJZ_GRAPH_USERS_USAGE_RECYCLE_FILE_
#define MJZ_GRAPH_USERS_USAGE_RECYCLE_FILE_

#include "../../rdeps_query.hpp"

namespace recycle_demo {
using namespace mjz;
using namespace mjz::graph_ns;

using registry_t = basic_unsafe_uni_dependency_graph_base_t<version_t{}>;
using rid_t = registry_t::node_id_t;

enum : uintlen_t {
  pkg_fmt = 0,
  pkg_json = 1,
  pkg_log = 2,
  pkg_http = 3,
  pkg_db = 4,
  pkg_orm = 5,
  pkg_auth = 6,
  pkg_cache = 7,
  pkg_api = 8,
  pkg_cli = 9,
  pkg_testkit = 10,
  pkg_app = 11,
  pkg_count = 12
};
inline constexpr const char *pkg_names[pkg_count] = {
    "fmt",  "json",  "log", "http", "db",      "orm",
    "auth", "cache", "api", "cli",  "testkit", "app"};

// raw registry rows: dep_pairs[i] = { dependent , provider } ("[0] needs [1]");
// 29 edges; this exact insertion order feeds both engine and oracle.
inline constexpr uintlen_t dep_pairs[29][2] = {
    {pkg_json, pkg_fmt},     {pkg_log, pkg_fmt},    {pkg_http, pkg_json},
    {pkg_http, pkg_log},     {pkg_db, pkg_log},     {pkg_db, pkg_json},
    {pkg_orm, pkg_db},       {pkg_orm, pkg_json},   {pkg_auth, pkg_http},
    {pkg_auth, pkg_db},      {pkg_auth, pkg_json},  {pkg_cache, pkg_db},
    {pkg_cache, pkg_json},   {pkg_api, pkg_orm},    {pkg_api, pkg_auth},
    {pkg_api, pkg_http},     {pkg_api, pkg_log},    {pkg_cli, pkg_api},
    {pkg_cli, pkg_json},     {pkg_cli, pkg_log},    {pkg_testkit, pkg_api},
    {pkg_testkit, pkg_http}, {pkg_testkit, pkg_db}, {pkg_app, pkg_api},
    {pkg_app, pkg_cli},      {pkg_app, pkg_auth},   {pkg_app, pkg_cache},
    {pkg_app, pkg_testkit},  {pkg_app, pkg_log}};

// the live registry after archiving orm/auth/cache and adding the three new
// packages (slot-keyed, unmet providers only): metrics on slot 7 (cache's old
// slot), web on 6 (auth's), mobile on 5 (orm's).
inline constexpr uintlen_t live_pairs[10][2] = {
    {pkg_cli, pkg_api},     {pkg_testkit, pkg_api},
    {pkg_app, pkg_api},     {pkg_app, pkg_cli},
    {pkg_app, pkg_testkit}, {7, pkg_api},
    {7, pkg_cli},           {6, 7},
    {6, pkg_app},           {5, 6}};

// ------------------------------------------------------------ hand-derived
// pins
inline constexpr uintlen_t pinned_in_degs[pkg_count] = {0, 1, 1, 2, 2, 2,
                                                        3, 2, 4, 3, 3, 6};
inline constexpr uintlen_t pinned_slabs[pkg_count][6] = {
    {1, 2},             // fmt     -> json, log
    {3, 4, 5, 6, 7, 9}, // json    -> http, db, orm, auth, cache, cli
    {3, 4, 8, 9, 11},   // log     -> http, db, api, cli, app
    {6, 8, 10},         // http    -> auth, api, testkit
    {5, 6, 7, 10},      // db      -> orm, auth, cache, testkit
    {8},                // orm     -> api
    {8, 11},            // auth    -> api, app
    {11},               // cache   -> app
    {9, 10, 11},        // api     -> cli, testkit, app
    {11},               // cli     -> app
    {11},               // testkit -> app
    {}};                // app     -> (none)
inline constexpr uintlen_t pinned_slab_lens[pkg_count] = {2, 6, 5, 3, 4, 1,
                                                          2, 1, 3, 1, 1, 0};
inline constexpr uintlen_t pinned_api_slab_final[4] = {9, 10, 11, 7};
inline constexpr uintlen_t pinned_rdeps_of_orm[4] = {8, 9, 10, 11};
inline constexpr uintlen_t pinned_fdeps_of_orm[4] = {0, 1, 2, 4};
inline constexpr uintlen_t pinned_rdeps_of_api_final[6] = {5, 6, 7, 9, 10, 11};
inline constexpr uintlen_t pinned_full_waves[7][4] = {
    {0}, {1, 2}, {3, 4}, {5, 6, 7}, {8}, {9, 10}, {11}};
inline constexpr uintlen_t pinned_full_wave_lens[7] = {1, 2, 2, 3, 1, 2, 1};
inline constexpr uintlen_t pinned_slot_pops[3] = {11, 10, 9};
inline constexpr uintlen_t pinned_batch2[2] = {8, 7};
inline constexpr uintlen_t pinned_batch12[12] = {12, 13, 14, 15, 16, 6,
                                                 5,  4,  3,  2,  1,  0};
inline constexpr uintlen_t pinned_fail_after3[7] = {5, 6, 7, 8, 9, 10, 11};
inline constexpr uintlen_t pinned_fail_selective[5] = {7, 8, 9, 10, 11};
inline constexpr uintlen_t pinned_fail_manual[4] = {8, 9, 10, 11};
inline constexpr uintlen_t pinned_resume_waves[5][4] = {
    {8}, {9, 10}, {7, 11}, {6}, {5}};
inline constexpr uintlen_t pinned_resume_wave_lens[5] = {1, 2, 2, 1, 1};
inline constexpr uintlen_t pinned_visit_all[15] = {0, 1, 2,  3, 4,  5, 6, 7,
                                                   8, 9, 10, 7, 11, 6, 5};

// ------------------------------------------------------------------ the oracle
// naive closures + a plain Kahn loop over raw rows; never touches the engine.
struct oracle_t {
  uintlen_t n{};
  std::vector<std::vector<uintlen_t>> rows{};       // rows[s] = providers of s
  std::vector<std::vector<uintlen_t>> dependents{}; // insertion-ordered slabs
  void init(uintlen_t n_, const uintlen_t (*pairs)[2], uintlen_t pc) noexcept {
    n = n_;
    rows.assign(n, {});
    dependents.assign(n, {});
    for (uintlen_t i = 0; i < pc; ++i) {
      rows[pairs[i][0]].push_back(pairs[i][1]);
      dependents[pairs[i][1]].push_back(pairs[i][0]);
    }
  }
  // rev=true: who transitively depends on seed; rev=false: what seed needs.
  std::vector<uintlen_t> closure(uintlen_t seed, bool rev) const noexcept {
    std::vector<uintlen_t> q{seed}, out;
    std::vector<uint8_t> seen(n, 0);
    seen[seed] = 1;
    for (uintlen_t qi = 0; qi < q.size(); ++qi) {
      const std::vector<uintlen_t> &row = rev ? dependents[q[qi]] : rows[q[qi]];
      for (uintlen_t d : row)
        if (!seen[d]) {
          seen[d] = 1;
          q.push_back(d);
          out.push_back(d);
        }
    }
    return out;
  }
  // plain Kahn mirroring the wave machine: one queue per wave, dependents
  // walked in insertion order, freshly-unblocked pushed in walk order.
  std::vector<std::vector<uintlen_t>>
  run_waves(std::vector<uintlen_t> queue) const noexcept {
    std::vector<uint8_t> completed(n, 0);
    std::vector<uintlen_t> pending(n, 0);
    for (uintlen_t s = 0; s < n; ++s)
      for (uintlen_t p : rows[s])
        pending[s] += uintlen_t(!completed[p]);
    std::vector<std::vector<uintlen_t>> waves;
    while (!queue.empty()) {
      waves.push_back(queue);
      std::vector<uintlen_t> next;
      for (uintlen_t id : queue) {
        completed[id] = 1;
        for (uintlen_t d : dependents[id])
          if (!completed[d] && pending[d] && !--pending[d])
            next.push_back(d);
      }
      queue = next;
    }
    return waves;
  }
};

// ------------------------------------------------------------------ comparison
inline bool ids_eq(const std::vector<uintlen_t> &a, const uintlen_t *b,
                   uintlen_t bn) noexcept {
  if (a.size() != bn)
    return false;
  for (uintlen_t i = 0; i < bn; ++i)
    if (a[i] != b[i])
      return false;
  return true;
}
inline bool ids_set_eq(const std::vector<uintlen_t> &a, const uintlen_t *b,
                       uintlen_t bn) noexcept {
  if (a.size() != bn)
    return false;
  for (uintlen_t i = 0; i < bn; ++i) {
    bool found = false;
    for (uintlen_t v : a)
      found = found || (v == b[i]);
    if (!found)
      return false;
  }
  return true;
}
inline std::vector<uintlen_t>
flatten(const std::vector<std::vector<uintlen_t>> &w) noexcept {
  std::vector<uintlen_t> out;
  for (const auto &row : w)
    for (uintlen_t v : row)
      out.push_back(v);
  return out;
}

// -------------------------------------------------------------------- harness
inline uintlen_t g_checks = 0, g_fails = 0;
inline void check(const char *what, bool ok) noexcept {
  ++g_checks;
  std::printf("[%s] check %2zu: %s\n", ok ? "PASS" : "FAIL", (size_t)g_checks,
              what);
  if (!ok)
    ++g_fails;
}
struct wave_recorder_t {
  std::vector<std::vector<uintlen_t>> waves{};
  void record(auto &&id_view) noexcept {
    waves.emplace_back();
    for (rid_t id : id_view)
      waves.back().push_back(id.index());
  }
};

// ------------------------------------------------------------------- builders
inline void build_registry(registry_t &g) noexcept {
  g.reserve(pkg_count, 29);
  rid_t ids[pkg_count]{};
  g.make_nodes(std::span<rid_t, pkg_count>(ids));
  for (const auto &pr : dep_pairs)
    g.make_edge(rid_t(pr[1]), rid_t(pr[0])); // (provider, dependent)
}
inline std::vector<uintlen_t> engine_slab(const registry_t &g,
                                          uintlen_t s) noexcept {
  std::vector<uintlen_t> out;
  for (uintlen_t d :
       g.get_node_cref(rid_t(s)).get_connections(g.get_connections_view()))
    out.push_back(uintlen_t(d));
  return out;
}
inline std::vector<uintlen_t> engine_reverse_closure(const registry_t &g,
                                                     uintlen_t seed) noexcept {
  std::vector<uintlen_t> q{seed}, out;
  std::vector<uint8_t> seen(g.node_size_limit(), 0);
  seen[seed] = 1;
  for (uintlen_t qi = 0; qi < q.size(); ++qi)
    for (uintlen_t d : engine_slab(g, q[qi]))
      if (!seen[d]) {
        seen[d] = 1;
        q.push_back(d);
        out.push_back(d);
      }
  return out;
}
inline std::vector<uintlen_t> engine_forward_closure(const registry_t &g,
                                                     uintlen_t seed) noexcept {
  // forward edges are not stored per node: p is a provider of d iff d is in
  // p's slab -- the forward walk is the transpose of the slab scan.
  std::vector<uintlen_t> work{seed}, out;
  std::vector<uint8_t> seen(g.node_size_limit(), 0);
  seen[seed] = 1;
  for (uintlen_t wi = 0; wi < work.size(); ++wi)
    for (uintlen_t s = 0; s < g.node_size_limit(); ++s)
      for (uintlen_t d : engine_slab(g, s))
        if (d == work[wi] && !seen[s]) {
          seen[s] = 1;
          work.push_back(s);
          out.push_back(s);
        }
  return out;
}

// ======================================================================= the
// run
inline int run_recycle() noexcept {
  std::printf(
      "===== rdeps_query.hpp: the package-registry recycle workbench =====\n");
  oracle_t oracle; // the raw 12-package rows
  oracle.init(pkg_count, dep_pairs, 29);
  oracle_t live_oracle; // rebuilt after the session mutation
  live_oracle.init(pkg_count, live_pairs, 10);
  registry_t g;
  build_registry(g);
  std::vector<uintlen_t> session_visits{}; // every package completed, in order

  // -- A. registry snapshot ---------------------------------------------------
  check("build: node_count==12 && node_size_limit==12",
        g.node_count() == 12 && g.node_size_limit() == 12);
  {
    bool ok = true;
    for (uintlen_t s = 0; s < pkg_count; ++s)
      ok = ok && g.get_node(rid_t(s)).in_degree() == pinned_in_degs[s] &&
           g.get_node(rid_t(s)).in_degree() == oracle.rows[s].size();
    check("in-degrees (unmet-provider counts) match pins and oracle rows", ok);
  }
  {
    bool ok = true;
    for (uintlen_t s = 0; s < pkg_count; ++s)
      ok =
          ok && ids_eq(engine_slab(g, s), pinned_slabs[s], pinned_slab_lens[s]);
    check("per-package slabs (direct dependents, insertion order) match pins",
          ok);
  }
  check("direct dependents of orm == api",
        ids_eq(engine_slab(g, pkg_orm), pinned_slabs[pkg_orm], 1));
  check("reverse closure of orm (engine connection views) == "
        "{api,cli,testkit,app}",
        ids_set_eq(engine_reverse_closure(g, pkg_orm), pinned_rdeps_of_orm, 4));
  check("reverse closure of orm (oracle over raw rows) == same pin",
        ids_set_eq(oracle.closure(pkg_orm, true), pinned_rdeps_of_orm, 4));
  check("forward closure of orm (what orm needs) == {fmt,json,log,db}",
        ids_set_eq(engine_forward_closure(g, pkg_orm), pinned_fdeps_of_orm, 4));
  check("forward closure of orm (oracle) == same pin",
        ids_set_eq(oracle.closure(pkg_orm, false), pinned_fdeps_of_orm, 4));

  // -- B. the full resolution run
  // ----------------------------------------------
  check("seed_all_nodes() == 1 (only fmt has no providers)",
        g.seed_all_nodes() == 1);
  {
    wave_recorder_t rec;
    const uintlen_t ret = g.run_all_callback(100, [&](auto &&w) noexcept {
      rec.record(w);
      for (rid_t id : w)
        g.defuse_and_free(id);
    });
    bool ok = ret == 93 && rec.waves.size() == 8;
    for (uintlen_t i = 0; ok && i < 7; ++i)
      ok = ids_eq(rec.waves[i], pinned_full_waves[i], pinned_full_wave_lens[i]);
    ok = ok && rec.waves[7].empty();
    check("run_all_callback(100): ret 93, 8 invocations, waves [fmt] [json,log]"
          " [http,db] [orm,auth,cache] [api] [cli,testkit] [app] []",
          ok);
    const auto ow = oracle.run_waves(std::vector<uintlen_t>{pkg_fmt});
    bool ok2 = ow.size() == 7;
    for (uintlen_t i = 0; ok2 && i < 7; ++i)
      ok2 = ids_eq(rec.waves[i], ow[i].data(), uintlen_t(ow[i].size()));
    check("oracle full-run waves == engine waves (order-exact)", ok2);
    const std::vector<uintlen_t> visit = flatten(rec.waves);
    std::vector<uintlen_t> pos(pkg_count, 0);
    for (uintlen_t i = 0; i < visit.size(); ++i)
      pos[visit[i]] = i;
    bool topo = true;
    for (const auto &pr : dep_pairs)
      topo = topo && pos[pr[1]] < pos[pr[0]]; // providers complete first
    check("concatenated visit order is topological over the raw rows", topo);
    check("after full run: node_count==0 && node_size_limit==12 (all 12 slots"
          " archived, none deallocated)",
          g.node_count() == 0 && g.node_size_limit() == 12);
    bool alldone = true;
    for (uintlen_t s = 0; s < 12; ++s)
      alldone = alldone && !g.is_unresolved(rid_t(s)) && !g.is_failed(rid_t(s));
    check("after full run: every freed slot reads complete (is_unresolved /"
          " is_failed false)",
          alldone);
    uintlen_t fails = 0;
    for (MJZ_MAYBE_UNUSED rid_t id : g.view_all_fail_ids())
      ++fails;
    check("after full run: view_all_fail_ids() is empty", fails == 0);
  }

  // -- C. the recycling story
  // ---------------------------------------------------
  {
    const uintlen_t a =
        g.make_node().index(); // sequenced: no unsequenced traps
    const uintlen_t b = g.make_node().index();
    const uintlen_t c = g.make_node().index();
    check(
        "make_node() recycles LIFO: pops 11, 10, 9 (reverse completion order)",
        a == pinned_slot_pops[0] && b == pinned_slot_pops[1] &&
            c == pinned_slot_pops[2]);
    rid_t two[2]{};
    g.make_nodes(std::span<rid_t, 2>(two));
    check("make_nodes(2) recycles both: 8, 7",
          two[0].index() == pinned_batch2[0] &&
              two[1].index() == pinned_batch2[1]);
    rid_t twelve[12]{};
    g.make_nodes(std::span<rid_t, 12>(twelve));
    bool ok = true;
    for (uintlen_t i = 0; i < 12; ++i)
      ok = ok && twelve[i].index() == pinned_batch12[i];
    check("make_nodes(12): fresh ids first [12..16], then recycled LIFO"
          " [6,5,4,3,2,1,0]",
          ok);
    check("node_size_limit grew 12->17 only on fresh allocs; node_count==17",
          g.node_size_limit() == 17 && g.node_count() == 17);
    g.clear();
    check(
        "clear(): node_size_limit==0 && node_count==0 (free list dropped too)",
        g.node_size_limit() == 0 && g.node_count() == 0);
  }

  // -- D. the interrupted session + the fail view
  // -------------------------------
  registry_t g2;
  build_registry(g2);
  g2.seed_all_nodes();
  {
    wave_recorder_t rec;
    const uintlen_t ret = g2.run_all_callback(3, [&](auto &&w) noexcept {
      rec.record(w);
      for (rid_t id : w) {
        g2.defuse_and_free(id);
        session_visits.push_back(id.index());
      }
    });
    const bool ok = ret == 0 && rec.waves.size() == 3 &&
                    ids_eq(rec.waves[0], pinned_full_waves[0], 1) &&
                    ids_eq(rec.waves[1], pinned_full_waves[1], 2) &&
                    ids_eq(rec.waves[2], pinned_full_waves[2], 2);
    check(
        "run_all_callback(3): limit exhausted -> ret 0; waves [fmt] [json,log]"
        " [http,db]",
        ok);
    check("interrupted: node_count==7 (5 slots archived), limit==12",
          g2.node_count() == 7 && g2.node_size_limit() == 12);
    std::vector<uintlen_t> fails;
    for (rid_t id : g2.view_all_fail_ids())
      fails.push_back(id.index());
    check("fail view after interruption == orm,auth,cache,api,cli,testkit,app"
          " (ids 5..11, ascending slot order)",
          ids_eq(fails, pinned_fail_after3, 7));
    check(
        "is_failed(orm) == is_unresolved(orm) == true; is_failed(fmt) == false"
        " (freed slots read complete)",
        g2.is_failed(rid_t(pkg_orm)) && g2.is_unresolved(rid_t(pkg_orm)) &&
            !g2.is_failed(rid_t(pkg_fmt)));
    check("is_failed is an alias of is_unresolved in rdeps (same answer for "
          "auth)",
          g2.is_failed(rid_t(pkg_auth)) == g2.is_unresolved(rid_t(pkg_auth)));
    check(
        "re-seeding the interrupted registry selects nothing (queued nodes are"
        " active, not ready; the rest still has degree)",
        g2.seed_all_nodes() == 0);
    check("query(app) rejected: app is ready but has 5 unmet providers",
          !g2.query(rid_t(pkg_app)));
    std::vector<uintlen_t> done(pkg_count, 0);
    const auto ow = oracle.run_waves(std::vector<uintlen_t>{pkg_fmt});
    bool ok2 = ow.size() == 7;
    for (uintlen_t i = 0; ok2 && i < 3; ++i)
      for (uintlen_t v : ow[i])
        done[v] = 1;
    for (uintlen_t s = 0; ok2 && s < pkg_count; ++s)
      ok2 = ok2 && (done[s] == !g2.is_unresolved(rid_t(s)));
    check("oracle 3-wave completion set == engine's non-failed set", ok2);
  }

  // -- E. mid-session selective archive (run_one_callback)
  // ----------------------
  {
    wave_recorder_t rec;
    const bool ret = g2.run_one_callback([&](auto &&w) noexcept {
      rec.record(w);
      for (rid_t id : w)
        if (id.index() != pkg_cache) { // archive orm + auth, strand cache
          g2.defuse_and_free(id);
          session_visits.push_back(id.index());
        }
    });
    const bool ok = ret && rec.waves.size() == 1 &&
                    ids_eq(rec.waves[0], pinned_full_waves[3], 3);
    check("run_one_callback: wave [orm,auth,cache], returns true (non-empty)",
          ok);
    check(
        "after selective archive: node_count==5, cache stranded passive+failed",
        g2.node_count() == 5 && g2.is_failed(rid_t(pkg_cache)) &&
            g2.get_node(rid_t(pkg_cache)).in_degree() == 0);
    std::vector<uintlen_t> fails;
    for (rid_t id : g2.view_all_fail_ids())
      fails.push_back(id.index());
    check("fail view == cache,api,cli,testkit,app (ids 7..11)",
          ids_eq(fails, pinned_fail_selective, 5));
    g2.defuse_and_free(rid_t(pkg_cache)); // manual archive of the stranded node
    session_visits.push_back(pkg_cache);
    check("manual defuse_and_free(stranded passive cache) works: count==4",
          g2.node_count() == 4);
    fails.clear();
    for (rid_t id : g2.view_all_fail_ids())
      fails.push_back(id.index());
    check("fail view after manual archive == api,cli,testkit,app",
          ids_eq(fails, pinned_fail_manual, 4));
  }

  // -- F. new packages land on the recycled slots
  // --------------------------------
  {
    const uintlen_t metrics = g2.make_node().index();
    rid_t pair2[2]{};
    g2.make_nodes(std::span<rid_t, 2>(pair2));
    const uintlen_t web = pair2[0].index(), mobile = pair2[1].index();
    check("new packages reuse freed slots LIFO: metrics=7 (cache's), web=6"
          " (auth's), mobile=5 (orm's)",
          metrics == 7 && web == 6 && mobile == 5);
    check("full reuse: node_count==7, node_size_limit still 12 (zero growth)",
          g2.node_count() == 7 && g2.node_size_limit() == 12);
    g2.make_edge(rid_t(pkg_api), rid_t(metrics)); // metrics needs api
    g2.make_edge(rid_t(pkg_cli), rid_t(metrics)); // ...and cli
    g2.make_edge(rid_t(metrics), rid_t(web));     // web needs metrics
    g2.make_edge(rid_t(pkg_app), rid_t(web));     // ...and app
    g2.make_edge(rid_t(web), rid_t(mobile));      // mobile needs web
    check("api's slab grew in insertion order: cli,testkit,app,metrics",
          ids_eq(engine_slab(g2, pkg_api), pinned_api_slab_final, 4));
    check("in-degrees of the new packages: metrics 2, web 2, mobile 1",
          g2.get_node(rid_t(metrics)).in_degree() == 2 &&
              g2.get_node(rid_t(web)).in_degree() == 2 &&
              g2.get_node(rid_t(mobile)).in_degree() == 1);
    check("reverse closure of api after mutation (engine views) == cli,testkit,"
          "app,metrics,web,mobile",
          ids_set_eq(engine_reverse_closure(g2, pkg_api),
                     pinned_rdeps_of_api_final, 6));
    check("reverse closure of api after mutation (oracle rebuilt on the mutated"
          " rows) == same pin",
          ids_set_eq(live_oracle.closure(pkg_api, true),
                     pinned_rdeps_of_api_final, 6));
  }

  // -- G. resume the session to completion
  // ---------------------------------------
  {
    wave_recorder_t rec;
    const uintlen_t ret = g2.run_all_callback(100, [&](auto &&w) noexcept {
      rec.record(w);
      for (rid_t id : w) {
        g2.defuse_and_free(id);
        session_visits.push_back(id.index());
      }
    });
    bool ok = ret == 95 && rec.waves.size() == 6;
    for (uintlen_t i = 0; ok && i < 5; ++i)
      ok = ids_eq(rec.waves[i], pinned_resume_waves[i],
                  pinned_resume_wave_lens[i]);
    ok = ok && rec.waves[5].empty();
    check("resume run_all_callback(100): ret 95, 6 invocations, waves [api]"
          " [cli,testkit] [metrics,app] [web] [mobile] []",
          ok);
    const auto ow = live_oracle.run_waves(std::vector<uintlen_t>{pkg_api});
    bool ok2 = ow.size() == 5;
    for (uintlen_t i = 0; ok2 && i < 5; ++i)
      ok2 = ids_eq(rec.waves[i], ow[i].data(), uintlen_t(ow[i].size()));
    check("oracle resume (live registry, queue api) == engine waves", ok2);
    uintlen_t fails = 0;
    for (MJZ_MAYBE_UNUSED rid_t id : g2.view_all_fail_ids())
      ++fails;
    check("final state: node_count==0, limit==12, fail view empty (every slot"
          " archived exactly once per life)",
          g2.node_count() == 0 && g2.node_size_limit() == 12 && fails == 0);
    check("the whole session completed 15 packages (12 original + 3 new) in"
          " pinned order; slots 5/6/7 completed twice (two lives)",
          ids_eq(session_visits, pinned_visit_all, 15));
  }

  // -- H. defuse_and_yield micro-session
  // -----------------------------------------
  {
    registry_t g3;
    rid_t ids[2]{};
    g3.make_nodes(std::span<rid_t, 2>(ids));
    g3.make_edge(rid_t(0), rid_t(1)); // pkg B depends on pkg A
    check("yield: query(A) accepted (degree 0, ready)", g3.query(rid_t(0)));
    wave_recorder_t rec;
    const bool r1 = g3.run_one_callback([&](auto &&w) noexcept {
      rec.record(w);
      for (rid_t id : w)
        g3.defuse_and_yield(id);
    });
    check("yield: wave [A] ran, returned true; A re-queued as active (query(A)"
          " now false) and still unresolved",
          r1 && rec.waves.size() == 1 && rec.waves[0].size() == 1 &&
              rec.waves[0][0] == 0 && !g3.query(rid_t(0)) &&
              g3.is_unresolved(rid_t(0)));
    wave_recorder_t rec2;
    const uintlen_t r2 = g3.run_all_callback(5, [&](auto &&w) noexcept {
      rec2.record(w);
      for (rid_t id : w)
        g3.defuse_and_free(id);
    });
    check(
        "after yield: waves [A][B][] (A re-visits), run_all_callback(5) ret 3",
        r2 == 3 && rec2.waves.size() == 3 && rec2.waves[0].size() == 1 &&
            rec2.waves[0][0] == 0 && rec2.waves[1].size() == 1 &&
            rec2.waves[1][0] == 1 && rec2.waves[2].empty());
  }

  std::printf(
      "RESULT: recycle workbench -- %zu/%zu pinned facts PASS, %zu FAIL\n",
      (size_t)(g_checks - g_fails), (size_t)g_checks, (size_t)g_fails);
  return int(g_fails);
}

} // namespace recycle_demo

using recycle_demo::run_recycle;

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_usage_recycle(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return run_recycle();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GRAPH_USERS_USAGE_RECYCLE_FILE_
