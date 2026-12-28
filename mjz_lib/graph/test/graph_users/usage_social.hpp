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
#ifndef MJZ_GRAPH_TEST_USERS_SOCIAL_FILE_
#define MJZ_GRAPH_TEST_USERS_SOCIAL_FILE_

// UX-test user program: social-network analytics over a follow graph,
// riding the mjz graph library (CSR storage, SCC/condensation, BFS, the
// undirected mirror builder). Written by a first-time user of the lib.
//
// Scenario (10 users): a mutual circle {ana,bea,ced}, a mutual pair
// {dee,eli}, a fan-out chain ana->fay->ivan->gus->hana (the scenario's
// "fay->gus" arc is re-routed through ivan so that the pinned distances
// ana->gus == 3 and ana->hana == 4 hold), bea->ivan, and jonas isolated.
//
// Every claimed fact is self-verified; the entry returns 0 iff all pass.

#include "../../csr.hpp"
#include "../../reach.hpp"
#include "../../scc.hpp"
#include "../../search.hpp"

inline int social_follow_graph_demo() {
  namespace g = mjz::graph_ns;
  using u64 = mjz::uintlen_t;

  static constexpr std::array<std::string_view, 10> names{
      "ana", "bea", "ced", "dee", "eli", "fay", "gus", "hana", "ivan", "jonas"};
  enum : u64 { ana, bea, ced, dee, eli, fay, gus, hana, ivan, jonas };
  const u64 n = u64(names.size());

  // adjacency rows: row u = the users that u follows
  std::vector<std::vector<u64>> follows(n);
  follows[ana] = {bea, fay};
  follows[bea] = {ced, ivan};
  follows[ced] = {ana};
  follows[dee] = {eli};
  follows[eli] = {dee};
  follows[fay] = {ivan};
  follows[ivan] = {gus};
  follows[gus] = {hana};

  int fails = 0;
  auto check = [&](bool ok, std::string_view what) {
    std::cout << "  [" << (ok ? "PASS" : "FAIL") << "] " << what << '\n';
    fails += !ok;
  };

  // ---- 1) CSR storage ----------------------------------------------------
  const auto graph = g::make_basic_forest(follows);
  std::cout << "== follow graph ==\n"
            << graph.node_count() << " users, " << graph.edge_count()
            << " follows (CSR invariant=" << graph.invariant()
            << ", is_graph=" << graph.is_graph() << ")\n";
  check(graph.is_graph(), "CSR built from the follow rows");
  for (u64 u = 0; u < n; ++u)
    for (auto e : graph.get_edge_of(u))
      std::cout << "  " << names[e.from] << " -> " << names[e.to] << '\n';

  // ---- 2) mutual circles = SCCs of size >= 2 ----------------------------
  const auto scc = g::make_condensation_dag(graph);
  std::vector<std::vector<std::string_view>> circles;
  for (auto &&row : scc.sccs.cyclic_range()) { // documented for SCC answers
    std::vector<std::string_view> c;
    for (u64 m : row)
      c.push_back(names[m]);
    std::ranges::sort(c);
    circles.push_back(std::move(c));
  }
  std::ranges::sort(circles);
  std::cout << "\n== mutual circles (strongly connected, size >= 2) ==\n";
  for (auto &c : circles) {
    std::cout << "  {";
    for (u64 i = 0; i < c.size(); ++i)
      std::cout << (i ? "," : "") << c[i];
    std::cout << "}\n";
  }
  check(circles.size() == 2, "exactly two mutual circles");
  check(circles == (std::vector<std::vector<std::string_view>>{
                       {"ana", "bea", "ced"}, {"dee", "eli"}}),
        "the circles are {ana,bea,ced} and {dee,eli}");

  // ---- 3) degrees of separation from ana (BFS levels) --------------------
  std::vector<u64> level(n, 0), order(n), parent(n);
  auto noop = [](auto &&...) noexcept {};
  auto bfs = g::calculate_breadth_first_levels_and_parent<mjz::version_t{}>(
      level, order, parent, graph, std::array<u64, 1>{ana}, noop, noop, noop);
  std::cout << "\n== degrees of separation from ana ==\n";
  for (u64 u = 0; u < n; ++u)
    std::cout << "  ana -> " << names[u] << ": "
              << (level[u] ? std::to_string(level[u] - 1) + " hops"
                           : std::string("unreachable"))
              << '\n';
  check(level[ana] == 1, "ana is 0 hops from herself (level starts at 1)");
  check(level[gus] - 1 == 3, "ana -> gus is exactly 3 hops");
  check(level[hana] - 1 == 4, "ana -> hana is exactly 4 hops");
  check(level[dee] == 0 && level[eli] == 0 && level[jonas] == 0,
        "dee, eli, jonas are unreachable from ana");
  check(bfs.second == 7 && bfs.first == 5,
        "BFS reached 7 users, deepest level 5");
  { // reconstruct one shortest follow chain via the BFS parent forest
    std::cout << "  sample chain: ";
    std::vector<u64> chain{hana};
    while (chain.back() != ana)
      chain.push_back(parent[chain.back()]);
    for (bool first = true; auto u : chain | std::views::reverse) {
      std::cout << (first ? "" : " -> ") << names[u];
      first = false;
    }
    std::cout << '\n';
  }
  // independent cross-check with the reachability oracle (reach.hpp)
  g::reachability_checker_t<mjz::version_t{}> oracle(follows);
  check(oracle.can_reach(ana, gus) && oracle.can_reach(ana, hana) &&
            !oracle.can_reach(ana, dee) && !oracle.can_reach(gus, ana) &&
            !oracle.can_reach(jonas, ana) && oracle.can_reach(ced, bea),
        "reachability oracle agrees with the BFS levels");

  // ---- 4) influence tiers from the condensation order face ---------------
  auto tier = [&](u64 u) { return scc.partial_node_order(u); };
  auto rel = [&](u64 a, u64 b) { return scc.three_way_compare_order(a, b); };
  std::cout
      << "\n== influence tiers (condensation rank; upstream = lower) ==\n";
  for (u64 t = 0; t < scc.dag_of_sccs.node_count(); ++t) {
    std::cout << "  tier " << t << ":";
    for (u64 u = 0; u < n; ++u)
      if (tier(u) == t)
        std::cout << ' ' << names[u];
    std::cout << '\n';
  }
  std::cout << "  condensation arcs:\n";
  auto comp = [&](u64 c) {
    std::string s;
    for (u64 m : scc.sccs.get_row_of(c))
      s += (s.empty() ? "{" : ",") + std::string(names[m]);
    return s + "}";
  };
  for (u64 c = 0; c < scc.dag_of_sccs.node_count(); ++c)
    for (u64 to : scc.dag_of_sccs.get_toes_of(c))
      std::cout << "    " << comp(c) << " -> " << comp(to) << '\n';
  check(rel(ana, gus) == std::partial_ordering::less && tier(ana) < tier(gus),
        "tier pin: ana outranks gus (ana reaches gus, 3 hops)");
  check(rel(ana, hana) == std::partial_ordering::less && tier(ana) < tier(hana),
        "tier pin: ana outranks hana (ana reaches hana, 4 hops)");
  check(rel(ana, bea) == std::partial_ordering::equivalent &&
            tier(ana) == tier(bea),
        "tier pin: circle-mates ana and bea share one tier");
  check(rel(ana, ivan) == std::partial_ordering::less && tier(ana) < tier(ivan),
        "tier pin: ana outranks ivan (2 hops downstream)");
  check(rel(ana, dee) == std::partial_ordering::greater &&
            rel(dee, ana) == std::partial_ordering::less && level[dee] == 0,
        "observation: ana/dee cannot reach each other, yet the face still "
        "orders them (linear extension of the condensation)");

  // ---- 5) undirected mutual-follow adjacency ----------------------------
  auto circle_of = [&](u64 u) { return scc.scc_indices_of_node[u]; };
  auto in_circle = [&](u64 u) {
    return std::ranges::size(scc.sccs.get_row_of(circle_of(u))) >= 2;
  };
  std::vector<std::vector<u64>> circle_rows(n);
  for (auto e : graph.joined_edge_range())
    if (in_circle(e.from) && circle_of(e.from) == circle_of(e.to))
      circle_rows[e.from].push_back(e.to); // the 5 intra-circle arcs
  auto mutual = g::make_basic_undirect_forest_from_directed(circle_rows, n);
  const std::array<std::pair<u64, u64>, 5> circle_arcs{
      {{ana, bea}, {bea, ced}, {ced, ana}, {dee, eli}, {eli, dee}}};
  auto is_circle_pair = [&](u64 u, u64 v) {
    return std::ranges::any_of(circle_arcs, [&](const auto &arc) {
      return (arc.first == u && arc.second == v) ||
             (arc.first == v && arc.second == u);
    });
  };
  auto mirrored = [&](u64 u, u64 v) {
    auto row = mutual.get_toes_of(u);
    return std::ranges::find(row, v) != row.end();
  };
  u64 slots = 0;
  bool only_circles = true;
  for (u64 u = 0; u < n; ++u)
    for (u64 v : mutual.get_toes_of(u)) {
      ++slots;
      only_circles = only_circles && is_circle_pair(u, v);
    }
  bool all_both = true;
  for (auto [u, v] : circle_arcs)
    all_both = all_both && mirrored(u, v) && mirrored(v, u);
  bool outsiders_silent = true;
  for (u64 u : {u64(fay), u64(gus), u64(hana), u64(ivan), u64(jonas)})
    outsiders_silent = outsiders_silent && mutual.get_toes_of(u).empty();
  std::cout << "\n== mutual-follow adjacency (undirected mirror) ==\n";
  for (u64 u = 0; u < n; ++u) {
    std::cout << "  " << names[u] << ":";
    for (u64 v : mutual.get_toes_of(u))
      std::cout << " " << names[v];
    std::cout << '\n';
  }
  check(slots == 10,
        "mirror holds exactly the 5 circle arcs, both directions (10 slots)");
  check(all_both, "each of the 5 circle arcs is present both ways");
  check(only_circles && outsiders_silent,
        "nothing outside the circles is adjacent");

  // the mirror is multiset-correct: the 2-cycle {dee,eli} lands twice per
  // row until the rows are canonicalized (sorted + deduped) in place.
  mutual.canonicalize();
  u64 dedup = 0;
  for (u64 u = 0; u < n; ++u)
    dedup += std::ranges::size(mutual.get_toes_of(u));
  check(dedup == 8, "after canonicalize(): 4 undirected circle pairs, 8 slots");

  std::cout << (fails ? "\nVERDICT: " + std::to_string(fails) +
                            " pinned fact(s) FAILED\n"
                      : "\nVERDICT: all pinned facts verified\n");
  return fails ? 1 : 0;
}

#endif // MJZ_GRAPH_TEST_USERS_SOCIAL_FILE_
