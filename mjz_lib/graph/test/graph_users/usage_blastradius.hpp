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
// usage_blastradius.hpp -- service-cluster blast-radius analyzer (SRE
// scenario). First-time-user UX test of mjz::graph_ns: CSR build + transpose +
// BFS closures
// + dominators + SCC + the reachability oracle, pinned against facts derived
// by hand from the 7-service call graph below.
#ifndef MJZ_GRAPH_USERS_USAGE_BLASTRADIUS_FILE_
#define MJZ_GRAPH_USERS_USAGE_BLASTRADIUS_FILE_

#include "../../csr.hpp"
#include "../../dom.hpp"
#include "../../reach.hpp"
#include "../../scc.hpp"
#include "../../search.hpp"

namespace blast_radius_ns {
namespace gns = mjz::graph_ns;
using mjz::uintlen_t;
using mjz::version_t;

// ---- the cluster: 7 services, edge = "X calls Y" ------------------------
enum svc_t : uintlen_t {
  gateway = 0,
  auth,
  search,
  users_db,
  cache,
  reports,
  billing,
  svc_count
};
inline const char *svc_name(uintlen_t s) {
  static const char *const names[svc_count] = {
      "gateway", "auth", "search", "users-db", "cache", "reports", "billing"};
  return s < svc_count ? names[s] : "?";
}
inline std::vector<std::vector<uintlen_t>> call_rows() {
  std::vector<std::vector<uintlen_t>> rows(svc_count);
  rows[gateway] = {auth, search};   // gateway -> auth, search
  rows[auth] = {users_db};          // auth    -> users-db
  rows[search] = {users_db, cache}; // search  -> users-db, cache
  rows[users_db] = {};              // users-db calls nothing
  rows[cache] = {users_db};         // cache   -> users-db
  rows[reports] = {search};         // reports -> search
  rows[billing] = {users_db};       // billing -> users-db
  return rows;
}

// ---- tiny helpers --------------------------------------------------------
inline void expect(bool ok, int &failures, const char *what) {
  std::cout << (ok ? "  [PASS] " : "  [FAIL] ") << what << '\n';
  if (!ok)
    ++failures;
}
inline bool same_set(std::vector<uintlen_t> got,
                     std::initializer_list<uintlen_t> want) {
  std::vector<uintlen_t> w{want};
  std::sort(got.begin(), got.end());
  std::sort(w.begin(), w.end());
  return got == w;
}
inline void print_set(const std::vector<uintlen_t> &v) {
  std::cout << "{ ";
  for (size_t i = 0; i < v.size(); ++i)
    std::cout << (i ? ", " : "") << svc_name(v[i]);
  std::cout << " }";
}
// forward transitive closure of one seed = a BFS over the given CSR
inline std::vector<uintlen_t> closure_of(const auto &graph, uintlen_t seed) {
  std::vector<uintlen_t> level(graph.node_count(), 0); // 0 = unvisited
  std::vector<uintlen_t> order(graph.node_count(), 0);
  auto [max_level, visited] = gns::calculate_breadth_first_levels_no_parent(
      level, order, graph, std::views::single(seed), gns::dummy_lambda_t{},
      gns::dummy_lambda_t{}, gns::dummy_lambda_t{});
  (void)max_level;
  std::vector<uintlen_t> out(order.begin(),
                             order.begin() + std::ptrdiff_t(visited));
  std::sort(out.begin(), out.end());
  return out;
}
// v, idom(v), idom(idom(v)) ... up to the entry; -1 cuts unreached chains.
inline std::vector<uintlen_t>
dominator_chain(uintlen_t v, const std::vector<uintlen_t> &idom) {
  std::vector<uintlen_t> chain{v};
  uintlen_t cur = v;
  while (cur != idom[cur] && uintlen_t(-1) != idom[cur]) {
    cur = idom[cur];
    chain.push_back(cur);
  }
  return chain;
}

// ---- the entry point ------------------------------------------------------
inline int run_blastradius_analysis() {
  int failures = 0;
  std::cout << "=== service-cluster blast-radius report ===\n";

  // Build: forward CSR ("X calls Y") + transpose ("who calls X").
  const auto rows = call_rows();
  const auto calls = gns::make_basic_forest(rows); // version_t{} default
  const auto callers = calls.make_inv();
  expect(calls.node_count() == svc_count && calls.edge_count() == 8 &&
             calls.is_graph() && callers.edge_count() == 8,
         failures, "CSR built: 7 nodes / 8 edges / transpose ok");

  // [0] No cyclic call dependencies: SCC of the call graph must be 7
  // singletons. (The row views capture the CSR's `this`; the forest must
  // outlive the view,
  //  so it gets a name -- iterating a temporary's .range() is a dangling this.)
  const auto sccs =
      gns::calculate_strongly_connected_components<version_t{}>(calls);
  uintlen_t components = 0, members = 0, big = 0;
  for (auto &&row : sccs.range()) {
    ++components;
    members += uintlen_t(std::ranges::size(row));
    if (std::ranges::size(row) > 1)
      ++big;
  }
  expect(components == svc_count && members == svc_count && big == 0, failures,
         "call graph is a DAG (7 singleton SCCs)");

  // [1] users-db fails: blast radius = users-db + everyone who transitively
  // calls it = forward closure in the TRANSPOSE graph. Data implies ALL 7
  // (billing calls users-db directly, so billing IS affected).
  const auto br_users_db = closure_of(callers, users_db);
  std::cout << "[1] users-db fails -> blast radius ";
  print_set(br_users_db);
  std::cout << " (" << br_users_db.size() << "/7 services)\n";
  expect(same_set(br_users_db,
                  {users_db, auth, search, cache, gateway, reports, billing}),
         failures, "users-db blast radius == all 7 services (incl. billing)");

  // [2] gateway fails: direction matters, so we pin BOTH closures.
  //  (a) dependents: who transitively calls gateway? nothing does.
  //  (b) dependencies: what gateway itself needs to stay up.
  const auto br_gateway = closure_of(callers, gateway);
  const auto deps_gateway = closure_of(calls, gateway);
  std::cout << "[2] gateway fails -> dependents (who calls it)  ";
  print_set(br_gateway);
  std::cout << "\n             -> its dependencies (what it calls) ";
  print_set(deps_gateway);
  std::cout << "\n";
  expect(same_set(br_gateway, {gateway}), failures,
         "dependents of gateway == {gateway} alone (nothing calls it)");
  expect(same_set(deps_gateway, {gateway, auth, search, users_db, cache}),
         failures,
         "gateway dependency tree == 5 services (no reports/billing)");
  std::cout
      << "  (note: 'everything except billing' matches neither closure:\n"
         "   reports is an independent entry -- it calls search, never\n"
         "   gateway's tree, so a gateway outage leaves it working too.)\n";

  // [3] reverse view: who transitively calls cache?
  const auto callers_of_cache = closure_of(callers, cache);
  std::cout << "[3] transitive callers of cache: ";
  print_set(callers_of_cache);
  std::cout << '\n';
  expect(same_set(callers_of_cache, {cache, gateway, search, reports}),
         failures, "transitive callers of cache == {gateway, search, reports}");

  // [4] single points of failure on gateway->cache paths: dominators.
  const auto idom = gns::calculate_dominators_from_entry<version_t{}>(
      gateway, calls, callers);
  const auto chain_cache = dominator_chain(cache, idom);
  std::cout << "[4] dominator chain of cache (from gateway): ";
  print_set(chain_cache);
  std::cout << '\n';
  expect(same_set(chain_cache, {cache, search, gateway}), failures,
         "every gateway->cache path goes gateway -> search -> cache");
  expect(std::find(chain_cache.begin(), chain_cache.end(), auth) ==
             chain_cache.end(),
         failures, "auth is NOT a dominator of cache (path via auth exists)");
  expect(idom[users_db] == gateway, failures,
         "only gateway dominates users-db (auth/search share that job)");
  expect(idom[reports] == uintlen_t(-1) && idom[billing] == uintlen_t(-1),
         failures, "reports/billing unreachable from gateway (idom = -1)");

  // [5] cross-check closures against the reachability oracle (reach.hpp).
  gns::reachability_checker_t<version_t{}> oracle(rows);
  expect(oracle.can_reach(gateway, cache) &&
             oracle.can_reach(cache, users_db) &&
             oracle.can_reach(reports, cache) &&
             oracle.can_reach(billing, users_db),
         failures,
         "oracle: gateway->cache, cache->users-db, reports->cache, "
         "billing->users-db");
  expect(!oracle.can_reach(cache, gateway) &&
             !oracle.can_reach(users_db, gateway) &&
             !oracle.can_reach(gateway, reports),
         failures,
         "oracle: no reverse path cache->gateway / users-db->gateway / "
         "gateway->reports");

  std::cout << "=== " << (failures ? "FAILURES: " : "all facts verified, ")
            << (failures ? std::to_string(failures).c_str()
                         : "cluster is SPOF-light")
            << " ===\n";
  return failures ? 1 : 0;
}
} // namespace blast_radius_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_usage_blastradius(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return blast_radius_ns::run_blastradius_analysis();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GRAPH_USERS_USAGE_BLASTRADIUS_FILE_
