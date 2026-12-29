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
#ifndef MJZ_TUI_COMP_agent_h_ferryloop_FILE_
#define MJZ_TUI_COMP_agent_h_ferryloop_FILE_
#include "../../../../opt/euler.hpp"
#include "agent_h_bits_.hpp"

namespace mjz::graph_ns::test_ns {
using namespace mjz;
using namespace mjz::graph_ns;
using namespace mjz::graph_ns::opt_ns;

inline std::vector<std::vector<uintlen_t>> ferryloop_harbor_rows_() noexcept {
  return {{1, 1, 2, 3, 4, 4}, {0, 0}, {0, 3}, {0, 2}, {0, 0, 4, 4}};
}

inline std::vector<std::vector<uintlen_t>> ferryloop_odd_rows_() noexcept {
  return {{1, 1, 2, 3, 4, 4}, {0, 0, 2}, {0, 1, 3}, {0, 2}, {0, 0, 4, 4}};
}

inline std::vector<std::vector<uintlen_t>> ferryloop_oneway_rows_() noexcept {
  return {{1, 3}, {2}, {0}, {4}, {0}};
}

inline std::vector<std::vector<uintlen_t>> ferryloop_lock_rows_() noexcept {
  return {{1}, {2}, {0, 3}, {}};
}

inline std::vector<uintlen_t>
ferryloop_degrees_(const std::vector<std::vector<uintlen_t>> &rows) noexcept {
  const uintlen_t n = uintlen_t(rows.size());
  std::vector<uintlen_t> deg(n, 0);
  for (uintlen_t u = 0; u < n; ++u)
    for (const auto &v : rows[u])
      if (uintlen_t(v) < n && uintlen_t(v) != u)
        ++deg[u];
  return deg;
}

inline std::vector<uintlen_t>
ferryloop_node_walk_(const traversal_result_t<> &g,
                     const euler_result_t<> &r) noexcept {
  std::vector<uintlen_t> walk{r.first_node};
  for (const auto &e : r.edges)
    walk.push_back(g.get_edge_to(e));
  return walk;
}

inline uintlen_t ferryloop_live_arcs_(const traversal_result_t<> &g) noexcept {
  const uintlen_t n = g.node_count();
  uintlen_t live = 0;
  for (uintlen_t e = 0; e < g.edge_count(); ++e)
    live += uintlen_t(g.get_edge_to(e) < n);
  return live;
}

inline bool ferryloop_und_tour_ok_(const traversal_result_t<> &g,
                                   const euler_result_t<> &r,
                                   uintlen_t end_want) noexcept {
  const uintlen_t n = g.node_count();
  const auto eids = g.edge_range();
  std::vector<char> used(g.edge_count(), 0);
  uintlen_t at = r.first_node;
  for (const auto &e : r.edges) {
    if (e >= g.edge_count() || used[e] || g.get_edge_from(e) != at)
      return false;
    const uintlen_t v = g.get_edge_to(e);
    if (v >= n)
      return false;
    used[e] = 1;
    bool twin = false;
    for (const auto &e2 : eids[v]) {
      if (!used[e2.index] && e2.to == at) {
        used[e2.index] = 1;
        twin = true;
        break;
      }
    }
    if (!twin)
      return false;
    at = v;
  }
  if (at != end_want)
    return false;
  const uintlen_t live = ferryloop_live_arcs_(g);
  uintlen_t usedc = 0;
  for (uintlen_t e = 0; e < g.edge_count(); ++e)
    usedc += uintlen_t(used[e]);
  return usedc == live && uintlen_t(r.edges.size()) * 2 == live;
}

inline bool ferryloop_dir_tour_ok_(const traversal_result_t<> &g,
                                   const euler_result_t<> &r,
                                   uintlen_t end_want) noexcept {
  const uintlen_t n = g.node_count();
  std::vector<char> used(g.edge_count(), 0);
  uintlen_t at = r.first_node;
  for (const auto &e : r.edges) {
    if (e >= g.edge_count() || used[e] || g.get_edge_from(e) != at)
      return false;
    const uintlen_t v = g.get_edge_to(e);
    if (v >= n)
      return false;
    used[e] = 1;
    at = v;
  }
  if (at != end_want)
    return false;
  const uintlen_t live = ferryloop_live_arcs_(g);
  uintlen_t usedc = 0;
  for (uintlen_t e = 0; e < g.edge_count(); ++e)
    usedc += uintlen_t(used[e]);
  return usedc == live && uintlen_t(r.edges.size()) == live;
}

inline bool
ferryloop_one_piece_mirror_(const std::vector<std::vector<uintlen_t>> &rows,
                            std::vector<char> &has_edge) noexcept {
  const uintlen_t n = uintlen_t(rows.size());
  std::vector<uintlen_t> par(n);
  for (uintlen_t i = 0; i < n; ++i)
    par[i] = i;
  const auto find = [&](uintlen_t x) noexcept {
    while (par[x] != x)
      x = par[x] = par[par[x]];
    return x;
  };
  has_edge.assign(n, 0);
  for (uintlen_t u = 0; u < n; ++u)
    for (const auto &v : rows[u]) {
      if (uintlen_t(v) >= n)
        continue;
      has_edge[u] = 1;
      if (uintlen_t(v) != u) {
        has_edge[uintlen_t(v)] = 1;
        par[find(u)] = find(uintlen_t(v));
      }
    }
  uintlen_t anchor = none_v;
  for (uintlen_t u = 0; u < n; ++u) {
    if (!has_edge[u])
      continue;
    if (anchor == none_v)
      anchor = u;
    else if (find(anchor) != find(u))
      return false;
  }
  return true;
}

struct ferryloop_und_plan_t_ {
  bool circ_ok{};
  bool odds_zero{};
  uintlen_t circ_start{};
  bool path_ok{};
  uintlen_t path_start{};
  uintlen_t path_end{};
};

inline ferryloop_und_plan_t_ ferryloop_und_oracle_(
    const std::vector<std::vector<uintlen_t>> &rows) noexcept {
  const uintlen_t n = uintlen_t(rows.size());
  const auto deg = ferryloop_degrees_(rows);
  std::vector<char> has_edge{};
  const bool one_piece = ferryloop_one_piece_mirror_(rows, has_edge);
  ferryloop_und_plan_t_ p{};
  std::vector<uintlen_t> odds{};
  for (uintlen_t u = 0; u < n; ++u)
    if (deg[u] % 2)
      odds.push_back(u);
  p.odds_zero = odds.empty();
  p.circ_ok = p.odds_zero && one_piece;
  p.circ_start = 0;
  for (uintlen_t u = 0; u < n; ++u)
    if (has_edge[u]) {
      p.circ_start = u;
      break;
    }
  if (p.odds_zero) {
    p.path_ok = p.circ_ok;
    p.path_start = p.circ_start;
    p.path_end = p.circ_start;
  } else if (odds.size() == 2) {
    p.path_ok = one_piece;
    p.path_start = odds[0];
    p.path_end = odds[1];
  }
  return p;
}

struct ferryloop_dir_plan_t_ {
  bool circ_ok{};
  bool balanced{};
  uintlen_t circ_start{};
  bool path_ok{};
  uintlen_t path_start{};
  uintlen_t path_end{};
};

inline ferryloop_dir_plan_t_ ferryloop_dir_oracle_(
    const std::vector<std::vector<uintlen_t>> &rows) noexcept {
  const uintlen_t n = uintlen_t(rows.size());
  std::vector<uintlen_t> indeg(n, 0), outdeg(n, 0);
  for (uintlen_t u = 0; u < n; ++u)
    for (const auto &v : rows[u])
      if (uintlen_t(v) < n) {
        ++outdeg[u];
        ++indeg[uintlen_t(v)];
      }
  std::vector<char> has_edge{};
  const bool one_piece = ferryloop_one_piece_mirror_(rows, has_edge);
  ferryloop_dir_plan_t_ p{};
  bool bad = false;
  uintlen_t starts = 0, ends = 0;
  p.balanced = true;
  for (uintlen_t u = 0; u < n; ++u) {
    if (indeg[u] == outdeg[u])
      continue;
    p.balanced = false;
    if (outdeg[u] == indeg[u] + 1) {
      ++starts;
      p.path_start = u;
    } else if (indeg[u] == outdeg[u] + 1) {
      ++ends;
      p.path_end = u;
    } else {
      bad = true;
    }
  }
  p.circ_ok = p.balanced && one_piece;
  p.circ_start = 0;
  for (uintlen_t u = 0; u < n; ++u)
    if (outdeg[u]) {
      p.circ_start = u;
      break;
    }
  if (bad || starts > 1 || ends > 1) {
    p.path_ok = false;
  } else if (p.balanced) {
    p.path_ok = p.circ_ok;
    p.path_start = p.circ_start;
    p.path_end = p.circ_start;
  } else {
    p.path_ok = one_piece;
  }
  return p;
}

inline int run_ferryloop() noexcept {
  static const char proj[] = "ferryloop";
  uintlen_t pass = 0, fail = 0;
  std::uint64_t fz = 0, fz_fail = 0;
  const uintlen_t N = none_v;

  const auto harbor_rows = ferryloop_harbor_rows_();
  const traversal_result_t<> harbor = make_basic_forest(harbor_rows);
  const auto circ = calculate_eulerian_circuit_undirected(harbor);
  const auto walk = ferryloop_node_walk_(harbor, circ);

  agent_h_fact_(proj, circ.ok && circ.first_node == 0,
                "the grand tour exists and starts at the PIER", pass, fail);
  agent_h_fact_(proj, circ.edges.size() == 8,
                "the captain crosses all eight spans", pass, fail);
  agent_h_fact_(proj,
                circ.edges == std::vector<uintlen_t>{0, 7, 2, 9, 10, 4, 14, 13},
                "the pinned crossing order holds", pass, fail);
  agent_h_fact_(proj, walk == std::vector<uintlen_t>{0, 1, 0, 2, 3, 0, 4, 4, 0},
                "the port log reads pier fort pier mill gate pier spit spit",
                pass, fail);
  agent_h_fact_(proj, !walk.empty() && walk.back() == 0,
                "the last span lands back at the PIER", pass, fail);
  agent_h_fact_(proj,
                ferryloop_und_tour_ok_(harbor, circ, 0) &&
                    ferryloop_live_arcs_(harbor) == 16,
                "the twin replay pairs all sixteen arcs, no span twice", pass,
                fail);
  {
    bool iron = false, cable = false;
    for (const auto &e : circ.edges) {
      iron |= e == 0;
      cable |= e == 7;
    }
    agent_h_fact_(proj,
                  iron && cable && harbor.get_edge_from(0) == 0 &&
                      harbor.get_edge_from(7) == 1,
                  "both twin bridges carry one crossing, opposite ways", pass,
                  fail);
  }
  agent_h_fact_(proj,
                ferryloop_degrees_(harbor_rows) ==
                    std::vector<uintlen_t>{6, 2, 2, 2, 2},
                "the turning circle never skews a degree", pass, fail);
  {
    std::vector<uintlen_t> stream{};
    const auto ev = calculate_eulerian_circuit_undirected_events(
        harbor, [&](uintlen_t e) noexcept { stream.push_back(e); });
    agent_h_fact_(proj,
                  ev.ok == circ.ok && ev.first_node == circ.first_node &&
                      ev.edges == circ.edges && stream == circ.edges,
                  "the events stream the tour arc for arc", pass, fail);
  }
  {
    const auto again = calculate_eulerian_circuit_undirected(harbor);
    agent_h_fact_(proj,
                  again.ok == circ.ok && again.first_node == circ.first_node &&
                      again.edges == circ.edges,
                  "the dispatcher is deterministic", pass, fail);
  }
  {
    const auto as_path = calculate_eulerian_path_undirected(harbor);
    agent_h_fact_(
        proj,
        as_path.ok == circ.ok && as_path.first_node == circ.first_node &&
            as_path.edges == circ.edges,
        "the path face on the even harbor is the circuit verbatim", pass, fail);
  }

  const auto odd_rows = ferryloop_odd_rows_();
  const traversal_result_t<> odd_harbor = make_basic_forest(odd_rows);
  const auto odd = calculate_eulerian_path_undirected(odd_harbor);
  const auto odd_walk = ferryloop_node_walk_(odd_harbor, odd);
  agent_h_fact_(proj,
                ferryloop_degrees_(odd_rows) ==
                    std::vector<uintlen_t>{6, 3, 3, 2, 2},
                "the shortcut turns FORT and MILL odd", pass, fail);
  agent_h_fact_(proj, odd.ok && odd.first_node == 1,
                "the odd tide sails from FORT", pass, fail);
  agent_h_fact_(
      proj, odd.edges.size() == 9 && !odd_walk.empty() && odd_walk.back() == 2,
      "nine crossings, landing at MILL", pass, fail);
  agent_h_fact_(
      proj, odd.edges == std::vector<uintlen_t>{6, 1, 8, 9, 4, 16, 15, 3, 13},
      "the odd-tide crossing order is pinned", pass, fail);
  {
    const auto refused = calculate_eulerian_circuit_undirected(odd_harbor);
    agent_h_fact_(proj, !refused.ok && refused.edges.empty(),
                  "the circuit face refuses the odd harbor", pass, fail);
  }
  {
    std::vector<uintlen_t> stream{};
    const auto ev = calculate_eulerian_path_undirected_events(
        odd_harbor, [&](uintlen_t e) noexcept { stream.push_back(e); });
    agent_h_fact_(
        proj, ev.ok == odd.ok && ev.edges == odd.edges && stream == odd.edges,
        "the odd tide streams its nine events", pass, fail);
  }

  {
    std::vector<std::vector<uintlen_t>> island_rows = harbor_rows;
    island_rows.push_back({5, 5});
    const traversal_result_t<> island = make_basic_forest(island_rows);
    const auto lone = calculate_eulerian_circuit_undirected(island);
    agent_h_fact_(proj, !lone.ok && lone.edges.empty(),
                  "a lone loop island is not one piece with the harbor", pass,
                  fail);
  }
  {
    const std::vector<std::vector<uintlen_t>> loop_only{{0, 0}};
    const traversal_result_t<> lo = make_basic_forest(loop_only);
    const auto solo = calculate_eulerian_circuit_undirected(lo);
    agent_h_fact_(proj,
                  solo.ok && solo.first_node == 0 &&
                      solo.edges == std::vector<uintlen_t>{0},
                  "a harbor of one turning circle answers one crossing", pass,
                  fail);
  }
  {
    std::vector<std::vector<uintlen_t>> free_rows = harbor_rows;
    free_rows.push_back({});
    const traversal_result_t<> freed = make_basic_forest(free_rows);
    const auto untouched = calculate_eulerian_circuit_undirected(freed);
    agent_h_fact_(proj, untouched.ok && untouched.edges == circ.edges,
                  "an arc-free island never disturbs the tour", pass, fail);
  }
  {
    const std::vector<std::vector<uintlen_t>> empty_rows{{}, {}};
    const traversal_result_t<> emp = make_basic_forest(empty_rows);
    const auto none_tour = calculate_eulerian_circuit_undirected(emp);
    agent_h_fact_(
        proj,
        none_tour.ok && none_tour.edges.empty() && none_tour.first_node == 0,
        "the empty harbor answers a trivially-ok empty tour", pass, fail);
  }

  const auto oneway_rows = ferryloop_oneway_rows_();
  const traversal_result_t<> oneway = make_basic_forest(oneway_rows);
  {
    const uintlen_t n = oneway.node_count();
    std::vector<uintlen_t> indeg(n, 0), outdeg(n, 0);
    for (uintlen_t u = 0; u < n; ++u)
      for (const auto &v : oneway_rows[u]) {
        ++outdeg[u];
        ++indeg[uintlen_t(v)];
      }
    bool balanced = true;
    for (uintlen_t u = 0; u < n; ++u)
      balanced &= indeg[u] == outdeg[u];
    agent_h_fact_(proj, balanced, "the one-way canals balance at every port",
                  pass, fail);
  }
  const auto dir_circ = calculate_eulerian_circuit_directed(oneway);
  agent_h_fact_(proj, dir_circ.ok && dir_circ.first_node == 0,
                "the one-way circuit exists from the PIER", pass, fail);
  agent_h_fact_(proj,
                dir_circ.edges == std::vector<uintlen_t>{0, 2, 3, 1, 4, 5},
                "the one-way crossing order is pinned", pass, fail);
  agent_h_fact_(proj,
                ferryloop_node_walk_(oneway, dir_circ) ==
                    std::vector<uintlen_t>{0, 1, 2, 0, 3, 4, 0},
                "the one-way walk returns to the PIER", pass, fail);
  {
    const auto lock_rows = ferryloop_lock_rows_();
    const traversal_result_t<> lock = make_basic_forest(lock_rows);
    const auto sail = calculate_eulerian_path_directed(lock);
    agent_h_fact_(proj,
                  sail.ok && sail.first_node == 2 &&
                      sail.edges == std::vector<uintlen_t>{2, 0, 1, 3} &&
                      ferryloop_node_walk_(lock, sail).back() == 3,
                  "the tide lock sails MILL and dies at GATE", pass, fail);
    const auto refused = calculate_eulerian_circuit_directed(lock);
    agent_h_fact_(proj, !refused.ok && refused.edges.empty(),
                  "the directed circuit refuses the tide lock", pass, fail);
  }
  {
    std::vector<std::vector<uintlen_t>> flotsam_rows{{N, 1}, {0}};
    const traversal_result_t<> flotsam = make_basic_forest(flotsam_rows);
    const auto skim = calculate_eulerian_circuit_directed(flotsam);
    agent_h_fact_(proj, skim.ok && skim.edges == std::vector<uintlen_t>{1, 2},
                  "flotsam arcs are skipped everywhere", pass, fail);
  }
  {
    std::vector<uintlen_t> stream{};
    const auto ev = calculate_eulerian_circuit_directed_events(
        oneway, [&](uintlen_t e) noexcept { stream.push_back(e); });
    agent_h_fact_(proj,
                  ev.ok == dir_circ.ok && ev.edges == dir_circ.edges &&
                      stream == dir_circ.edges,
                  "the one-way events fire the six arcs exactly", pass, fail);
  }
  {
    const auto again = calculate_eulerian_path_undirected(odd_harbor);
    agent_h_fact_(proj,
                  again.ok == odd.ok && again.first_node == odd.first_node &&
                      again.edges == odd.edges,
                  "the odd tide replays identically", pass, fail);
  }

  {
    agent_h_lcg_t_ lcg{};
    for (int case_i = 0; case_i < 80; ++case_i) {
      const uintlen_t n = uintlen_t(2 + lcg.below(6));
      std::vector<std::vector<uintlen_t>> rows(n);
      const auto add_sym = [&](uintlen_t u, uintlen_t v) noexcept {
        rows[u].push_back(v);
        rows[v].push_back(u);
      };
      for (uintlen_t v = 1; v < n; ++v)
        add_sym(uintlen_t(lcg.below(v)), v);
      const uintlen_t extra = uintlen_t(lcg.below(5));
      for (uintlen_t k = 0; k < extra; ++k) {
        const uintlen_t u = uintlen_t(lcg.below(n));
        const uintlen_t v = uintlen_t(lcg.below(n));
        if (u != v)
          add_sym(u, v);
      }
      const uintlen_t loops = uintlen_t(lcg.below(3));
      for (uintlen_t k = 0; k < loops; ++k) {
        const uintlen_t u = uintlen_t(lcg.below(n));
        rows[u].push_back(u);
        rows[u].push_back(u);
      }
      if (lcg.below(4) == 0)
        rows[uintlen_t(lcg.below(n))].push_back(N);
      for (auto &row : rows)
        std::sort(row.begin(), row.end());
      const traversal_result_t<> g = make_basic_forest(rows);
      const auto plan = ferryloop_und_oracle_(rows);
      const auto c1 = calculate_eulerian_circuit_undirected(g);
      const auto c2 = calculate_eulerian_circuit_undirected(g);
      bool ok = c1.ok == plan.circ_ok && c2.ok == c1.ok &&
                c2.edges == c1.edges && c2.first_node == c1.first_node;
      if (c1.ok) {
        ok &= c1.first_node == plan.circ_start;
        ok &= ferryloop_und_tour_ok_(g, c1, plan.circ_start);
      }
      const auto p1 = calculate_eulerian_path_undirected(g);
      ok &= p1.ok == plan.path_ok;
      if (p1.ok) {
        ok &= p1.first_node == plan.path_start;
        ok &= ferryloop_und_tour_ok_(g, p1, plan.path_end);
        if (plan.odds_zero)
          ok &= p1.first_node == c1.first_node && p1.edges == c1.edges;
      }
      std::vector<uintlen_t> stream{};
      const auto ev = calculate_eulerian_circuit_undirected_events(
          g, [&](uintlen_t e) noexcept { stream.push_back(e); });
      ok &= ev.ok == c1.ok && ev.first_node == c1.first_node &&
            ev.edges == c1.edges && stream == c1.edges;
      ++fz;
      if (!ok)
        ++fz_fail;
    }
  }

  {
    agent_h_lcg_t_ lcg{};
    for (int case_i = 0; case_i < 80; ++case_i) {
      const uintlen_t n = uintlen_t(2 + lcg.below(6));
      std::vector<std::vector<uintlen_t>> rows(n);
      const uintlen_t mode = uintlen_t(lcg.below(3));
      if (mode == 0 || mode == 1) {
        for (uintlen_t i = 0; i < n; ++i)
          rows[i].push_back((i + 1) % n);
        if (mode == 1) {
          const uintlen_t k = uintlen_t(lcg.below(5));
          for (uintlen_t j = 0; j < k; ++j) {
            const uintlen_t u = uintlen_t(lcg.below(n));
            const uintlen_t v = uintlen_t(lcg.below(n));
            if (u != v) {
              rows[u].push_back(v);
              rows[v].push_back(u);
            }
          }
          const uintlen_t selfs = uintlen_t(lcg.below(3));
          for (uintlen_t j = 0; j < selfs; ++j) {
            const uintlen_t u = uintlen_t(lcg.below(n));
            rows[u].push_back(u);
          }
        }
      } else {
        const uintlen_t k = uintlen_t(lcg.below(2 * n + 2));
        for (uintlen_t j = 0; j < k; ++j) {
          const uintlen_t u = uintlen_t(lcg.below(n));
          const uintlen_t v = uintlen_t(lcg.below(n));
          if (u != v)
            rows[u].push_back(v);
        }
        const uintlen_t selfs = uintlen_t(lcg.below(3));
        for (uintlen_t j = 0; j < selfs; ++j) {
          const uintlen_t u = uintlen_t(lcg.below(n));
          rows[u].push_back(u);
        }
      }
      if (lcg.below(4) == 0)
        rows[uintlen_t(lcg.below(n))].push_back(N);
      for (auto &row : rows)
        std::sort(row.begin(), row.end());
      const traversal_result_t<> g = make_basic_forest(rows);
      const auto plan = ferryloop_dir_oracle_(rows);
      const auto c1 = calculate_eulerian_circuit_directed(g);
      const auto c2 = calculate_eulerian_circuit_directed(g);
      bool ok = c1.ok == plan.circ_ok && c2.ok == c1.ok && c2.edges == c1.edges;
      if (c1.ok) {
        ok &= c1.first_node == plan.circ_start;
        ok &= ferryloop_dir_tour_ok_(g, c1, plan.circ_start);
      }
      const auto p1 = calculate_eulerian_path_directed(g);
      ok &= p1.ok == plan.path_ok;
      if (p1.ok) {
        ok &= p1.first_node == plan.path_start;
        ok &= ferryloop_dir_tour_ok_(g, p1, plan.path_end);
        if (plan.balanced)
          ok &= p1.first_node == c1.first_node && p1.edges == c1.edges;
      }
      std::vector<uintlen_t> stream{};
      const auto ev = calculate_eulerian_path_directed_events(
          g, [&](uintlen_t e) noexcept { stream.push_back(e); });
      ok &= ev.ok == p1.ok && ev.edges == p1.edges && stream == p1.edges;
      ++fz;
      if (!ok)
        ++fz_fail;
    }
  }

  agent_h_fuzz_(proj, fz, fz_fail);
  std::printf("%s: %llu facts, %llu failed\n", proj,
              (unsigned long long)(pass + fail), (unsigned long long)fail);
  return int(fail) + int(fz_fail != 0);
}

inline void tui_ferryloop_frame(uintlen_t frame, std::string &out) noexcept {
  if (frame > 11)
    frame = 11;
  const auto harbor_rows = ferryloop_harbor_rows_();
  const traversal_result_t<> harbor = make_basic_forest(harbor_rows);
  const auto circ = calculate_eulerian_circuit_undirected(harbor);
  const auto odd_rows = ferryloop_odd_rows_();
  const traversal_result_t<> odd_harbor = make_basic_forest(odd_rows);
  const auto odd = calculate_eulerian_path_undirected(odd_harbor);
  const auto oneway_rows = ferryloop_oneway_rows_();
  const traversal_result_t<> oneway = make_basic_forest(oneway_rows);
  const auto dir_circ = calculate_eulerian_circuit_directed(oneway);

  static const char *const port[5] = {"PIER", "FORT", "MILL", "GATE", "SPIT"};
  static const char *const span_name[8] = {
      "iron", "cable", "north", "millgate", "gate", "spitA", "circle", "spitB"};
  static const uintlen_t span_step[8] = {1, 2, 3, 4, 5, 6, 8, 7};
  static const uintlen_t harbor_deg[5] = {6, 2, 2, 2, 2};

  const char *act = "MAP";
  if (frame >= 1 && frame <= 8)
    act = "WALK";
  else if (frame == 9)
    act = "ODD TIDE";
  else if (frame == 10)
    act = "ONE-WAY";
  else if (frame == 11)
    act = "WIN";
  const uintlen_t done = frame < 8 ? frame : 8;

  std::array<std::string, 24> left{}, right{};
  left[0] = "FERRYLOOP == the harbor grand tour";
  right[0] = "[frame ";
  right[0] += agent_h_num_(frame);
  right[0] += "/12]";
  left[1] = "five ports, eight spans, one circle";
  right[1] = "operations made fun";
  left[2] = frame == 10 ? "+---- THE CANALS ---- one-way:"
                        : (frame == 11 ? "+---- THE LEDGER ---- closing:"
                                       : "+---- THE HARBOR ---- spans:");
  right[2] = "act: ";
  right[2] += act;
  right[3] = "DISPATCH LOG:";
  {
    static const char *const pairs[8] = {
        "PIER x---x FORT", "PIER x===x FORT",      "PIER x---x MILL",
        "MILL x---x GATE", "PIER x---x GATE",      "PIER x---x SPIT",
        "PIER x===x SPIT", "SPIT (turning circle)"};
    if (frame == 10) {
      static const char *const canals[8] = {
          " C1 PIER --> FORT  loopA1",  " C2 FORT --> MILL  loopA2",
          " C3 MILL --> PIER  loopA3",  " C4 PIER --> GATE  loopB1",
          " C5 GATE --> SPIT  loopB2",  " C6 SPIT --> PIER  loopB3",
          " tide lock: 0->1 1->2 2->0", "            2->3 (a side canal)"};
      for (uintlen_t k = 0; k < 8; ++k)
        left[3 + k] = canals[k];
    } else {
      for (uintlen_t k = 0; k < 8; ++k) {
        std::string ln = " S";
        ln += agent_h_num_(k + 1);
        ln += " ";
        ln += pairs[k];
        while (ln.size() < 30)
          ln += " ";
        ln += frame >= 9 || span_step[k] <= done ? "[=]" : "[ ]";
        left[3 + k] = ln;
      }
    }
  }
  if (frame == 10) {
    left[11] = "+---- port balance ----:";
    left[12] = " P0 PIER  in 2  out 2";
    left[13] = " P1 FORT  in 1  out 1";
    left[14] = " P2 MILL  in 1  out 2 (+lock)";
    left[15] = " P3 GATE  in 1  out 1 (+lock)";
    left[16] = " P4 SPIT  in 1  out 1";
  } else if (frame == 11) {
    left[3] = " == THE HARBOR LEDGER ==";
    left[4] = " 8 spans crossed, 8 crossings";
    left[5] = " 0 repeats, 16 arcs all paired";
    left[6] = " home at the PIER by dawn";
    left[7] = " the odd tide: 9 crossings";
    left[8] = " sail FORT, land MILL";
    left[9] = " the one-way night: 6 canals";
    left[10] = " inflow == outflow everywhere";
    left[11] = " the tide lock: MILL -> GATE";
    left[12] = " 30 facts, 160 fuzz checks";
    left[13] = " all green";
    left[14] = " thanks for sailing";
    left[15] = " ferryloop: the tours division";
    left[16] = " of the operations arcade";
  } else if (frame == 9) {
    left[11] = "+---- ports ---- deg parity:";
    left[12] = " P0 PIER deg 6 even";
    left[13] = " P1 FORT deg 3 ODD sail";
    left[14] = " P2 MILL deg 3 ODD land";
    left[15] = " P3 GATE deg 2 even";
    left[16] = " P4 SPIT deg 2 even";
  } else {
    left[11] = "+---- ports ---- deg parity:";
    for (uintlen_t k = 0; k < 5; ++k) {
      std::string ln = " P";
      ln += agent_h_num_(k);
      ln += " ";
      ln += port[k];
      ln += " deg ";
      ln += agent_h_num_(harbor_deg[k]);
      ln += " even";
      left[12 + k] = ln;
    }
  }
  {
    static const char *const tales[6] = {
        " the degree check: every port",  " reads even, so a closed grand",
        " tour is promised before the",   " first crossing. the pair",
        " contract: a span is two arcs,", " twins of one another"};
    static const char *const walk_tales[6] = {
        " hierholzer: greedy ahead, the",  " stack remembers; a spent top",
        " pops and splices its span into", " the growing answer, in order",
        " no span repeats, none missed",   ""};
    static const char *const tide_tales[6] = {
        " add the shortcut: FORT and",   " MILL go odd, the circuit is",
        " refused, the path sails from", " the low odd id (FORT) and",
        " must land at MILL, nine",      " crossings, still each span once"};
    static const char *const ow_tales[6] = {
        " canals run with the tide:",   " inflow == outflow at every",
        " port keeps the circuit; one", " extra exit breaks the law",
        " and only a path remains,",    " balance is the tide's parity"};
    static const char *const win_tales[6] = {
        " the circuit closed, the odd", " tide sailed, the lock kept",
        " its promise: every crossing", " exactly once, by one walker",
        " and four thin faces over it", " euler.hpp ran the whole show"};
    const char *const *tale = tales;
    if (frame >= 1 && frame <= 8)
      tale = walk_tales;
    else if (frame == 9)
      tale = tide_tales;
    else if (frame == 10)
      tale = ow_tales;
    else if (frame == 11)
      tale = win_tales;
    for (uintlen_t k = 0; k < 6; ++k)
      left[17 + k] = tale[k];
    if (frame >= 1 && frame <= 8) {
      left[21] = " crossing " + agent_h_num_(done) + " of 8 lit";
      left[22] = " visits: PIER 4, SPIT 2, rest 1";
    }
  }
  if (frame == 0)
    left[23] = " MAP studied. sail at frame 1";
  else if (frame <= 8)
    left[23] = " WALK act, frame " + agent_h_num_(frame);
  else if (frame == 9)
    left[23] = " ODD TIDE act, frame 9";
  else if (frame == 10)
    left[23] = " ONE-WAY act, frame 10";
  else
    left[23] = " == the harbor sleeps ==";

  if (frame <= 8 || frame == 11) {
    for (uintlen_t k = 0; k < 8; ++k) {
      std::string ln = " ";
      ln += agent_h_num_(k + 1);
      ln += ". ";
      ln += span_name[k];
      while (ln.size() < 13)
        ln += " ";
      const uintlen_t arc = circ.edges[k];
      ln += port[harbor.get_edge_from(arc)];
      ln += "->";
      ln += port[harbor.get_edge_to(arc)];
      right[4 + k] = ln;
    }
  } else if (frame == 9) {
    static const char *const odd_name[8] = {"iron",  "cable", "shortcut",
                                            "north", "spitA", "circle",
                                            "spitB", "gate"};
    for (uintlen_t k = 0; k < 8; ++k) {
      std::string ln = " ";
      ln += agent_h_num_(k + 1);
      ln += ". ";
      ln += odd_name[k];
      while (ln.size() < 13)
        ln += " ";
      const uintlen_t arc = odd.edges[k];
      ln += port[odd_harbor.get_edge_from(arc)];
      ln += "->";
      ln += port[odd_harbor.get_edge_to(arc)];
      right[4 + k] = ln;
    }
    right[13] = " 9. millgate GATE->MILL";
  } else {
    static const char *const ow_name[6] = {"loopA1", "loopA2", "loopA3",
                                           "loopB1", "loopB2", "loopB3"};
    for (uintlen_t k = 0; k < 6; ++k) {
      std::string ln = " ";
      ln += agent_h_num_(k + 1);
      ln += ". ";
      ln += ow_name[k];
      while (ln.size() < 13)
        ln += " ";
      const uintlen_t arc = dir_circ.edges[k];
      ln += port[oneway.get_edge_from(arc)];
      ln += "->";
      ln += port[oneway.get_edge_to(arc)];
      right[4 + k] = ln;
    }
    right[10] = "the tide lock path:";
    right[11] = " MILL->PIER->FORT->MILL";
    right[12] = " then MILL->GATE (stop)";
    right[13] = " 4 one-way arcs, all once";
  }
  if (frame <= 8) {
    right[12] = "stats: ";
    right[12] += agent_h_num_(done);
    right[12] += "/8 crossings done";
    right[13] = "route: 8 spans, 16 arcs";
  } else if (frame == 9) {
    right[12] = "odd tide: 9 crossings";
  } else if (frame == 11) {
    right[12] = "ledger: 8 spans, 0 repeats";
    right[13] = "odd 9 + lock 4 = green";
  }
  {
    static const char *const map_note[10] = {
        "the map act: five ports,",  "eight spans, one turning",
        "circle. the degree ledger", "reads all even: the circuit",
        "is promised before any",    "crossing. the captain",
        "starts at the lowest-id",   "port holding a span.",
        "fleet: hierholzer walker,", "twin arcs eat as one."};
    static const char *const walk_note[10] = {
        "the walk act: the walker",    "rides the first unused",
        "span out of each port,",      "stacking the route; a",
        "spent top pops and splices.", "parallel spans pair",
        "first-unused, the circle",    "pairs with its own twin.",
        "crossing k lights at",        "frame k: eight in all."};
    static const char *const tide_note[10] = {
        "the odd tide: one shortcut", "span FORT--MILL and two",
        "ports go odd. no closed",    "tour can exist; the path",
        "face sails the low odd id",  "(FORT) and lands at MILL.",
        "the circuit face refuses",   "the odd harbor outright.",
        "nine crossings, every span", "still exactly once."};
    static const char *const ow_note[10] = {
        "the one-way night: every",  "canal runs with the tide.",
        "inflow == outflow at all",  "ports: the directed circuit",
        "holds. the tide lock adds", "one exit: MILL is out-heavy,",
        "GATE a dead end; only the", "directed path remains,",
        "sailing MILL and dying at", "GATE. balance is parity."};
    static const char *const win_note[10] = {
        "the win: the grand tour",    "crossed every span once,",
        "spliced by backtracking,",   "home at dawn. the odd tide",
        "and the tide lock rode the", "same walker and the same",
        "pairing discipline. pinned", "facts and self-fuzz are",
        "all green. the harbor",      "sleeps until the next tide"};
    const char *const *note = map_note;
    if (frame >= 1 && frame <= 8)
      note = walk_note;
    else if (frame == 9)
      note = tide_note;
    else if (frame == 10)
      note = ow_note;
    else if (frame == 11)
      note = win_note;
    for (uintlen_t k = 0; k < 10; ++k)
      right[14 + k] = note[k];
  }

  std::array<std::string, 24> lines{};
  for (uintlen_t i = 0; i < 24; ++i) {
    std::string ln = left[i];
    while (ln.size() < 48)
      ln += " ";
    ln += "|";
    ln += right[i];
    lines[i] = ln;
  }
  agent_h_emit_(out, lines);
}

} // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_tui_comp_agent_h_usage_ferryloop(int argc,
                                                                 char **argv) {
  (void)argc;
  (void)argv;
  return run_ferryloop();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_TUI_COMP_agent_h_ferryloop_FILE_
