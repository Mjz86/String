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
// usage_pkgmgr.hpp -- a first-time user's package-manager dependency solver
// built on mjz::graph_ns (CSR graphs + SCC + toposort + search).
//
// Repo semantics: an edge P -> D means "package P depends on package D".
// The solver finds circular dependency groups (SCCs), an install order
// (deps before dependents), the blocked set (the cycle plus everything
// transitively depending on it), and parallel download waves (Kahn layers).
//
// A compile-time known-answer test pins the facts, then a runtime report
// re-verifies them three independent ways: Kahn leftovers, BFS from the
// cycle, and a plain std-only fixpoint oracle.

#ifndef MJZ_GRAPH_USERS_USAGE_PKGMGR_HPP_
#define MJZ_GRAPH_USERS_USAGE_PKGMGR_HPP_

#include "../../csr.hpp"
#include "../../scc.hpp"
#include "../../search.hpp"
#include "../../toposort.hpp"

namespace pkgmgr_demo {
using mjz::uintlen_t;
using namespace mjz::graph_ns;

// ---------------------------------------------------------------- repo data
inline constexpr uintlen_t pkg_count = 12;
inline constexpr const char *pkg_names[pkg_count] = {
    "libstdc", "libssl", "libcurl", "json",    "xml",  "curlxml",
    "appA",    "appB",   "pluginA", "pluginB", "appC", "tools"};
// every dependency edge as { package, dependency } name pairs
inline constexpr const char *pkg_dep_edges[][2] = {
    {"libcurl", "libssl"}, {"libcurl", "libstdc"}, {"json", "libstdc"},
    {"xml", "json"},       {"curlxml", "xml"},     {"curlxml", "libcurl"},
    {"appA", "libcurl"},   {"appA", "json"},       {"appB", "curlxml"},
    {"appB", "pluginB"},   {"pluginA", "appB"},    {"pluginB", "pluginA"},
    {"appC", "appA"},      {"appC", "appB"},       {"tools", "appC"}};
inline constexpr uintlen_t dep_edge_count = 15;

constexpr bool str_eq(const char *a, const char *b) noexcept {
  while (*a || *b)
    if (*a++ != *b++)
      return false;
  return true;
}
constexpr uintlen_t find_pkg(const char *name) noexcept {
  for (uintlen_t i = 0; i < pkg_count; ++i)
    if (str_eq(name, pkg_names[i]))
      return i;
  return uintlen_t(-1);
}
constexpr bool repo_names_ok() noexcept { // every declared name resolves
  for (auto &e : pkg_dep_edges)
    if (find_pkg(e[0]) == uintlen_t(-1) || find_pkg(e[1]) == uintlen_t(-1))
      return false;
  return true;
}
// rows[p] = dependency ids of package p  (the "package -> deps" CSR rows)
constexpr std::vector<std::vector<uintlen_t>> build_dep_rows() noexcept {
  std::vector<std::vector<uintlen_t>> rows(pkg_count);
  for (auto &e : pkg_dep_edges)
    rows[find_pkg(e[0])].push_back(find_pkg(e[1]));
  return rows;
}

// -------------------------------------------------- compile-time known answer
struct facts_t {
  int scc_count, dag_edges, circular, members, installable, blocked, waves;
  int wave_total;
  unsigned mask;
  bool order_ok, bfs_ok;
};
constexpr facts_t compute_facts() noexcept {
  facts_t f{};
  const auto rows = build_dep_rows();
  const auto fwd = make_basic_forest(rows);   // package -> deps
  const auto an = make_condensation_dag(fwd); // SCC + condensation DAG
  f.scc_count = int(an.sccs.node_count());
  f.dag_edges = int(an.dag_of_sccs.edge_count());
  auto scc_rows = an.sccs.range();
  for (uintlen_t s = 0; s < an.sccs.node_count(); ++s)
    if (an.scc_has_cycle[s]) { // a genuine circular group
      ++f.circular;
      f.members += int(std::ranges::size(scc_rows[s]));
      for (auto m : scc_rows[s])
        f.mask |= 1u << m;
    }
  const auto inv = fwd.make_inv(); // dependency -> dependents ("who needs me")
  auto [order, wc] = calculate_acyclic_graph_topological_sort_components(inv);
  for (auto v : order) // installable prefix, then uintlen_t(-1) padding
    if (v != uintlen_t(-1))
      ++f.installable;
  f.blocked = int(pkg_count) - f.installable;
  auto waves = calculate_acyclic_graph_topological_sort_waves(inv);
  f.waves = int(waves.node_count());
  f.wave_total = int(waves.edge_count());
  std::array<uintlen_t, pkg_count> pos{};
  pos.fill(uintlen_t(-1));
  for (uintlen_t i = 0; i < uintlen_t(f.installable); ++i)
    pos[order[i]] = i;
  f.order_ok = true;
  for (uintlen_t i = 0; i < uintlen_t(f.installable); ++i)
    for (auto d : rows[order[i]])
      if (pos[d] == uintlen_t(-1) || pos[d] >= i)
        f.order_ok = false;       // a dep must be installed strictly earlier
  std::vector<uintlen_t> seeds{}; // BFS from the cycle over "who needs me"
  for (uintlen_t m = 0; m < pkg_count; ++m)
    if (f.mask >> m & 1)
      seeds.push_back(m);
  std::vector<uintlen_t> level(pkg_count, 0), bfs_order(pkg_count, 0);
  MJZ_MAYBE_UNUSED auto [max_lvl, visited] =
      calculate_breadth_first_levels_no_parent(
          level, bfs_order, inv, seeds, dummy_lambda_t{}, dummy_lambda_t{},
          dummy_lambda_t{});
  f.bfs_ok = (visited == uintlen_t(f.blocked));
  return f;
}
static_assert(repo_names_ok(), "repo has a typo: unresolvable package name");
inline constexpr facts_t cx = compute_facts();
static_assert(cx.scc_count == 10 && cx.dag_edges == 12, "condensation shape");
static_assert(cx.circular == 1 && cx.members == 3, "one circular group of 3");
static_assert(cx.mask == ((1u << 7) | (1u << 8) | (1u << 9)),
              "cycle = { appB, pluginA, pluginB }");
static_assert(cx.installable == 7 && cx.blocked == 5,
              "7 installable, 5 blocked (the brief guessed 8/4; the data "
              "implies tools->appC->appB is blocked too)");
static_assert(cx.waves == 4 && cx.wave_total == 7, "4 waves covering 7");
static_assert(cx.order_ok && cx.bfs_ok, "order + BFS cross-checks");

// ------------------------------------------------------------- runtime report
static void check(int &failures, bool ok, const char *what) noexcept {
  std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", what);
  if (!ok)
    ++failures;
}

inline int run_pkgmgr() noexcept {
  int failures = 0;
  std::printf("== mjz::graph_ns package-manager demo ==\n");
  std::map<std::string, uintlen_t> id_of;
  for (uintlen_t i = 0; i < pkg_count; ++i)
    id_of[pkg_names[i]] = i;
  check(failures, repo_names_ok(), "repo: all 15 dependency names resolve");

  std::vector<std::vector<uintlen_t>> rows = build_dep_rows();
  const auto fwd = make_basic_forest(rows);
  const auto an = make_condensation_dag(fwd);
  std::printf("repo: %u packages, %u dependency edges, %u SCCs, %u "
              "condensation arcs\n",
              unsigned(fwd.node_count()), unsigned(fwd.edge_count()),
              unsigned(an.sccs.node_count()),
              unsigned(an.dag_of_sccs.edge_count()));

  // [1] circular dependency groups
  std::printf("[1] circular dependency groups:\n");
  int circular = 0;
  std::vector<uintlen_t> cycle;
  auto scc_rows = an.sccs.range();
  for (uintlen_t s = 0; s < an.sccs.node_count(); ++s)
    if (an.scc_has_cycle[s]) {
      ++circular;
      cycle.assign(scc_rows[s].begin(), scc_rows[s].end());
      std::printf("    group #%d: { ", circular);
      for (auto m : scc_rows[s])
        std::printf("%s ", pkg_names[m]);
      std::printf("}\n");
    }
  check(failures, circular == 1, "exactly one circular dependency group");
  check(failures, cx.mask == ((1u << 7) | (1u << 8) | (1u << 9)),
        "the group is { appB, pluginA, pluginB }");

  // [2] install order (toposort on the inverted "who needs me" graph)
  const auto inv = fwd.make_inv();
  auto [order, wc] = calculate_acyclic_graph_topological_sort_components(inv);
  std::vector<uintlen_t> install;
  for (auto v : order)
    if (v != uintlen_t(-1))
      install.push_back(v);
  std::printf("[2] install order (%u installable of %u):\n    ",
              unsigned(install.size()), unsigned(pkg_count));
  for (auto p : install)
    std::printf("%s ", pkg_names[p]);
  std::printf("\n");
  check(failures, install.size() == 7, "7 installable packages");
  bool deps_first = true;
  std::map<uintlen_t, uintlen_t> pos;
  for (uintlen_t i = 0; i < install.size(); ++i)
    pos[install[i]] = i;
  for (uintlen_t i = 0; i < install.size(); ++i)
    for (auto d : rows[install[i]])
      if (pos.count(d) == 0 || pos[d] >= i)
        deps_first = false;
  check(failures, deps_first, "every package comes strictly after its deps");

  // [3] blocked set: Kahn leftovers + BFS from the cycle + std-only oracle
  std::printf("[3] blocked packages (%u):\n    ",
              unsigned(pkg_count - install.size()));
  std::vector<std::string> blocked_names;
  for (uintlen_t p = 0; p < pkg_count; ++p)
    if (!pos.count(p)) {
      blocked_names.push_back(pkg_names[p]);
      std::printf("%s ", pkg_names[p]);
    }
  std::printf("\n");
  std::vector<uintlen_t> level(pkg_count, 0), bfs_order(pkg_count, 0);
  auto [max_lvl, visited] = calculate_breadth_first_levels_no_parent(
      level, bfs_order, inv, cycle, dummy_lambda_t{}, dummy_lambda_t{},
      dummy_lambda_t{});
  std::printf("    BFS from the cycle: %u reachable, max distance %u\n",
              unsigned(visited), unsigned(max_lvl));
  check(failures, visited == pkg_count - install.size(),
        "blocked == BFS-reachable-from-the-cycle (5)");
  std::vector<bool> oracle(pkg_count, false); // fixpoint, no library at all
  for (bool changed = true; changed;) {
    changed = false;
    for (uintlen_t p = 0; p < pkg_count; ++p) {
      if (oracle[p])
        continue;
      bool ready = true;
      for (auto d : rows[p])
        ready = ready && oracle[d];
      if (ready)
        oracle[p] = changed = true;
    }
  }
  bool oracle_agrees = true;
  for (uintlen_t p = 0; p < pkg_count; ++p)
    oracle_agrees = oracle_agrees && oracle[p] == (pos.count(p) != 0);
  std::vector<std::string> expect_blocked{"appB", "appC", "pluginA", "pluginB",
                                          "tools"};
  std::sort(blocked_names.begin(), blocked_names.end());
  check(failures, blocked_names == expect_blocked && oracle_agrees,
        "blocked = { appB, pluginA, pluginB, appC, tools }, oracle agrees");

  // [4] parallel download waves
  auto waves = calculate_acyclic_graph_topological_sort_waves(inv);
  std::printf("[4] parallel download waves (%u):\n", unsigned(wc));
  std::map<uintlen_t, uintlen_t> wave_of;
  uintlen_t w = 0;
  for (auto row : waves.range()) {
    std::printf("    ");
    for (auto p : row) {
      wave_of[p] = w;
      std::printf("%s ", pkg_names[p]);
    }
    std::printf(" <- wave %u\n", unsigned(w++));
  }
  bool waves_ok = (w == 4) && (waves.edge_count() == install.size());
  for (auto [p, wi] : wave_of)
    for (auto d : rows[p])
      waves_ok = waves_ok && wave_of.count(d) && wave_of[d] < wi;
  check(failures, waves_ok, "4 waves; each wave only needs earlier waves");
  bool same = waves.edge_count() == install.size();
  for (uintlen_t i = 0; same && i < install.size(); ++i)
    same = waves.edges[i] == install[i];
  check(failures, same, "waves face and order face agree node-for-node");

  std::printf("%s (7 compile-time static_asserts hold)\n",
              failures ? "RESULT: FAILED" : "RESULT: ALL CHECKS PASSED");
  std::printf("note: the scenario brief guessed 8 installable / 4 blocked;\n"
              "the repo data implies 7 / 5 -- tools depends on appC\n"
              "depends on appB, so tools is blocked too.\n");
  return failures ? 1 : 0;
}
} // namespace pkgmgr_demo

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_usage_pkgmgr(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return pkgmgr_demo::run_pkgmgr();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GRAPH_USERS_USAGE_PKGMGR_HPP_
