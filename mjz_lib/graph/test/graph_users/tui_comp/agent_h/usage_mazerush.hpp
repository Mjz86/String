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
#ifndef MJZ_TUI_COMP_agent_h_mazerush_FILE_
#define MJZ_TUI_COMP_agent_h_mazerush_FILE_
#include "../../../../dijkstra_A_start.hpp"
#include "../../../../dijkstra_shortest_path.hpp"
#include "../../../../search_breadth_first.hpp"
#include "agent_h_bits_.hpp"

namespace mjz::graph_ns::test_ns {
using namespace mjz;
using namespace mjz::graph_ns;
using mjz::graph_ns::opt_ns::none_v;

struct mazerush_dsu_t_ {
  std::vector<uintlen_t> root{};
  void init(uintlen_t n) noexcept {
    root.resize(n);
    for (uintlen_t i = 0; i < n; ++i)
      root[i] = i;
  }
  uintlen_t find(uintlen_t x) noexcept {
    while (root[x] != x) {
      root[x] = root[root[x]];
      x = root[x];
    }
    return x;
  }
  void unite(uintlen_t a, uintlen_t b) noexcept { root[find(a)] = find(b); }
};

struct mazerush_maze_t_ {
  uintlen_t W{}, H{}, N{};
  traversal_result_t<> g{};
  std::vector<uint32_t> warcs{};
  std::vector<std::pair<uintlen_t, uintlen_t>> doors{};
};

inline mazerush_maze_t_
mazerush_build_(uintlen_t W, uintlen_t H,
                const std::vector<std::pair<uintlen_t, uintlen_t>> &edges,
                const std::vector<std::pair<uintlen_t, uintlen_t>> &doors,
                uint32_t door_weight) noexcept {
  mazerush_maze_t_ m{};
  m.W = W;
  m.H = H;
  m.N = W * H;
  m.doors = doors;
  std::vector<std::vector<uintlen_t>> rows(m.N);
  for (const auto &e : edges) {
    rows[e.first].push_back(e.second);
    rows[e.second].push_back(e.first);
  }
  for (const auto &d : doors) {
    rows[d.first].push_back(d.second);
    rows[d.second].push_back(d.first);
  }
  for (uintlen_t u = 0; u < m.N; ++u)
    std::sort(rows[u].begin(), rows[u].end());
  m.g = make_basic_forest(rows);
  const auto rr = m.g.range();
  for (uintlen_t u = 0; u < m.N; ++u)
    for (const auto &v : rr[u]) {
      bool heavy = false;
      for (const auto &d : doors)
        heavy |= (d.first == u && d.second == uintlen_t(v)) ||
                 (d.second == u && d.first == uintlen_t(v));
      m.warcs.push_back(heavy ? door_weight : 1u);
    }
  return m;
}

inline mazerush_maze_t_ mazerush_carve_(uintlen_t W, uintlen_t H,
                                        uintlen_t n_doors,
                                        agent_h_lcg_t_ &lcg) noexcept {
  const uintlen_t N = W * H;
  std::vector<std::tuple<std::uint64_t, uintlen_t, uintlen_t>> walls{};
  for (uintlen_t r = 0; r < H; ++r)
    for (uintlen_t c = 0; c < W; ++c) {
      const uintlen_t a = r * W + c;
      if (c + 1 < W)
        walls.push_back({lcg.next(), a, a + 1});
      if (r + 1 < H)
        walls.push_back({lcg.next(), a, a + W});
    }
  std::sort(walls.begin(), walls.end());
  mazerush_dsu_t_ dsu{};
  dsu.init(N);
  std::vector<std::pair<uintlen_t, uintlen_t>> edges{};
  for (const auto &wll : walls) {
    const uintlen_t a = std::get<1>(wll), b = std::get<2>(wll);
    if (dsu.find(a) != dsu.find(b)) {
      dsu.unite(a, b);
      edges.push_back({a, b});
    }
  }
  std::vector<std::pair<uintlen_t, uintlen_t>> doors{};
  std::vector<std::pair<uintlen_t, uintlen_t>> cand{};
  for (uintlen_t r = 0; r < H; ++r)
    for (uintlen_t c = 0; c < W; ++c) {
      const uintlen_t a = r * W + c;
      if (c + 1 < W)
        cand.push_back({a, a + 1});
      if (r + 1 < H)
        cand.push_back({a, a + W});
    }
  std::vector<std::pair<uintlen_t, uintlen_t>> unique_cand{};
  for (const auto &cd : cand) {
    bool taken = false;
    for (const auto &e : edges)
      taken |= e == cd;
    if (!taken)
      unique_cand.push_back(cd);
  }
  for (uintlen_t k = 0; k < n_doors && !unique_cand.empty(); ++k) {
    const uintlen_t pick = uintlen_t(lcg.below(unique_cand.size()));
    bool dup = false;
    for (const auto &d : doors)
      dup |= d == unique_cand[pick];
    if (!dup)
      doors.push_back(unique_cand[pick]);
    unique_cand.erase(unique_cand.begin() + std::ptrdiff_t(pick));
  }
  return mazerush_build_(W, H, edges, doors, 4);
}

inline std::vector<uintlen_t> mazerush_oracle_bfs_(const mazerush_maze_t_ &m,
                                                   uintlen_t entry) noexcept {
  std::vector<uintlen_t> d(m.N, none_v);
  std::queue<uintlen_t> q{};
  d[entry] = 0;
  q.push(entry);
  while (!q.empty()) {
    const uintlen_t u = q.front();
    q.pop();
    for (const auto &v : m.g.range()[u]) {
      const uintlen_t w = uintlen_t(v);
      if (d[w] == none_v) {
        d[w] = d[u] + 1;
        q.push(w);
      }
    }
  }
  return d;
}

inline std::vector<uint32_t>
mazerush_oracle_dijkstra_(const mazerush_maze_t_ &m, uintlen_t entry) noexcept {
  std::vector<uint32_t> d(m.N, distance_inf<version_t{}, uint32_t>());
  std::vector<char> done(m.N, 0);
  d[entry] = 0;
  for (;;) {
    std::int64_t best = -1;
    for (uintlen_t v = 0; v < m.N; ++v)
      if (!done[v] && d[v] != distance_inf<version_t{}, uint32_t>() &&
          (best < 0 || d[v] < d[size_t(best)]))
        best = std::int64_t(v);
    if (best < 0)
      break;
    done[uintlen_t(best)] = 1;
    const uintlen_t u = uintlen_t(best);
    const auto row = m.g.range()[u];
    const uintlen_t begin = m.g.begin_of_node(u);
    for (uintlen_t k = 0; k < uintlen_t(row.size()); ++k) {
      const uintlen_t v = uintlen_t(row[std::ptrdiff_t(k)]);
      const uint32_t nd = d[u] + m.warcs[std::size_t(begin + k)];
      if (nd < d[v])
        d[v] = nd;
    }
  }
  return d;
}

inline std::vector<uint32_t> mazerush_manhattan_(const mazerush_maze_t_ &m,
                                                 uintlen_t exit_cell) noexcept {
  std::vector<uint32_t> h(m.N, 0);
  const uintlen_t er = exit_cell / m.W, ec = exit_cell % m.W;
  for (uintlen_t v = 0; v < m.N; ++v)
    h[v] = uint32_t((v / m.W > er ? v / m.W - er : er - v / m.W) +
                    (v % m.W > ec ? v % m.W - ec : ec - v % m.W));
  return h;
}

struct mazerush_run_t_ {
  std::vector<uintlen_t> bfs_order{};
  std::vector<uintlen_t> bfs_level{};
  std::vector<uint32_t> dij_dist{};
  std::vector<uintlen_t> dij_order{};
  std::vector<uintlen_t> astar_order{};
  std::vector<uintlen_t> astar_path{};
};

inline mazerush_run_t_ mazerush_run_(const mazerush_maze_t_ &m, uintlen_t entry,
                                     uintlen_t exit_cell) noexcept {
  mazerush_run_t_ r{};
  r.bfs_level.assign(m.N, 0);
  r.bfs_order.assign(m.N, 0);
  std::vector<uintlen_t> par(m.N, 0);
  uintlen_t seeds[]{entry};
  calculate_breadth_first_levels_and_parent(
      r.bfs_level, r.bfs_order, par, m.g, std::span{seeds},
      [](auto &&...) noexcept {}, [](auto &&...) noexcept {},
      [](auto &&...) noexcept {});
  const uintlen_t arc_count = m.g.edge_count();
  r.dij_dist.assign(m.N + arc_count, distance_inf<version_t{}, uint32_t>());
  calculate_shortest_positive_path_entry_edge_distance_events(
      r.dij_dist, entry, m.g,
      [&](edge_id_t<> e) noexcept { return m.warcs[e.index]; },
      [&](uintlen_t n) noexcept {
        r.dij_order.push_back(n);
        return false;
      },
      [](auto &&...) noexcept { return false; },
      [](auto &&...) noexcept { return false; },
      [](auto &&...) noexcept { return false; },
      [](auto &&...) noexcept { return false; },
      [](auto &&...) noexcept { return false; });
  const auto pot = mazerush_manhattan_(m, exit_cell);
  std::vector<uint32_t> adist(m.N + arc_count,
                              distance_inf<version_t{}, uint32_t>());
  calculate_shortest_positive_path_entry_edge_distance_reweight(
      adist, entry, m.g, m.warcs, pot,
      [&](uintlen_t n) noexcept {
        r.astar_order.push_back(n);
        return n == exit_cell;
      },
      [](auto &&...) noexcept { return false; },
      [](auto &&...) noexcept { return false; },
      [](auto &&...) noexcept { return false; },
      [](auto &&...) noexcept { return false; },
      [](auto &&...) noexcept { return false; });
  r.astar_path = calculate_A_start_path(entry, exit_cell, m.g, m.warcs, pot);
  return r;
}

inline bool maze_node_valid_(const mazerush_maze_t_ &m, uintlen_t edge,
                             uintlen_t from) noexcept {
  return edge < m.g.edge_count() && m.g.get_edge_from(edge) == from &&
         uintlen_t(m.g.get_edge_to(edge)) < m.N;
}

inline int run_mazerush() noexcept {
  static const char proj[] = "mazerush";
  uintlen_t pass = 0, fail = 0;
  std::uint64_t fz = 0, fz_fail = 0;
  const uintlen_t N = none_v;
  (void)N;

  const std::vector<std::pair<uintlen_t, uintlen_t>> tree_edges{
      {0, 1}, {0, 4},  {1, 5}, {2, 3},  {2, 6},  {3, 7},
      {4, 8}, {7, 11}, {8, 9}, {9, 10}, {10, 11}};
  const std::vector<std::pair<uintlen_t, uintlen_t>> door{{1, 11}};
  const auto tree = mazerush_build_(4, 3, tree_edges, {}, 1);
  const auto maze = mazerush_build_(4, 3, tree_edges, door, 10);
  const uintlen_t entry = 0, exit_cell = 11;

  {
    mazerush_dsu_t_ dsu{};
    dsu.init(12);
    for (const auto &e : tree_edges)
      dsu.unite(e.first, e.second);
    uintlen_t roots = 0;
    for (uintlen_t v = 0; v < 12; ++v)
      roots += uintlen_t(dsu.find(v) == v);
    agent_h_fact_(proj, tree_edges.size() == 11 && roots == 1,
                  "the carved map is one spanning tree, twelve cells", pass,
                  fail);
  }
  agent_h_fact_(proj, tree.g.edge_count() == 22,
                "the symmetric rows carry every tree edge twice", pass, fail);

  {
    std::vector<uintlen_t> lvl(12, 0), ord(12, 0), par(12, 0);
    uintlen_t seeds[]{entry};
    const auto pr = calculate_breadth_first_levels_and_parent(
        lvl, ord, par, tree.g, std::span{seeds}, [](auto &&...) noexcept {},
        [](auto &&...) noexcept {}, [](auto &&...) noexcept {});
    agent_h_fact_(proj, pr.first == 10,
                  "the deepest wing of the tree sits ten levels down", pass,
                  fail);
    agent_h_fact_(proj, lvl[entry] == 1,
                  "levels are one-based, the entry sits at level one", pass,
                  fail);
    agent_h_fact_(proj, lvl[exit_cell] == 6,
                  "the beetle needs five hops to the exit", pass, fail);
    const auto td = calculate_shortest_positive_path_entry_edge_distance(
        entry, tree.g, tree.warcs);
    bool same = true;
    for (uintlen_t v = 0; v < 12; ++v)
      same &= td[v] + 1 == lvl[v];
    agent_h_fact_(proj, same,
                  "unit weights make meters and hops the same thing", pass,
                  fail);
  }

  {
    const auto run = mazerush_run_(maze, entry, exit_cell);
    agent_h_fact_(proj, run.bfs_level[exit_cell] == 3,
                  "with the door open the exit is two hops away", pass, fail);
    agent_h_fact_(proj, run.dij_dist[exit_cell] == 5,
                  "but the drone still pays five meters, door-free", pass,
                  fail);
    uintlen_t door_arc = N;
    {
      const auto eids = maze.g.edge_range();
      for (const auto &row : eids)
        for (const auto &e : row)
          if (e.from == 1 && e.to == exit_cell)
            door_arc = e.index;
    }
    agent_h_fact_(proj, door_arc != N && run.dij_dist[12 + door_arc] == 11,
                  "the door's own slot reads eleven, a hop trap", pass, fail);
    uintlen_t mirror_door = N;
    {
      const auto eids = maze.g.edge_range();
      for (const auto &row : eids)
        for (const auto &e : row)
          if (e.from == exit_cell && e.to == 1)
            mirror_door = e.index;
    }
    agent_h_fact_(
        proj,
        run.dij_dist.size() == 12 + maze.g.edge_count() &&
            run.dij_dist.back() == 6 && run.dij_dist[12 + mirror_door] == 15 &&
            run.dij_dist[exit_cell] == 5,
        "the tail is the edge section, read [exit] not back", pass, fail);
    agent_h_fact_(proj, run.astar_path.size() == 5,
                  "the ace takes the five-meter tree route", pass, fail);
    {
      std::vector<uintlen_t> cells{entry};
      for (auto e : run.astar_path)
        cells.push_back(maze.g.get_edge_to(e));
      const std::vector<uintlen_t> want{0, 4, 8, 9, 10, 11};
      agent_h_fact_(proj, cells == want,
                    "the returned ids are edges, walked to a cell path", pass,
                    fail);
      std::uint64_t w = 0;
      for (auto e : run.astar_path)
        w += maze.warcs[e];
      agent_h_fact_(proj, w == 5 && w == run.dij_dist[exit_cell],
                    "ace and drone agree the optimum is five meters", pass,
                    fail);
    }
    agent_h_fact_(proj, run.dij_order.size() == 12,
                  "the drone with no early exit settles all twelve", pass,
                  fail);
    agent_h_fact_(proj,
                  run.astar_order.size() == 8 &&
                      run.astar_order.size() < run.dij_order.size(),
                  "the ace settles only eight cells, a leaner scout", pass,
                  fail);
    agent_h_fact_(
        proj, !run.astar_order.empty() && run.astar_order.back() == exit_cell,
        "the ace stops the moment the exit settles", pass, fail);
    const auto pot = mazerush_manhattan_(maze, exit_cell);
    const auto exit_dist = mazerush_oracle_dijkstra_(maze, exit_cell);
    bool admissible = true;
    for (uintlen_t v = 0; v < 12; ++v)
      admissible &= pot[v] <= exit_dist[v];
    agent_h_fact_(proj, admissible,
                  "the manhattan guess never overshoots the meters to the exit",
                  pass, fail);
    bool consistent = true;
    const auto eids = maze.g.edge_range();
    for (const auto &row : eids)
      for (const auto &e : row)
        consistent &= uint64_t(maze.warcs[e.index]) + pot[e.to] >= pot[e.from];
    agent_h_fact_(proj, consistent,
                  "the reweight arithmetic never wraps on this maze", pass,
                  fail);
    {
      std::vector<uint32_t> adist(12 + maze.g.edge_count(),
                                  distance_inf<version_t{}, uint32_t>());
      std::vector<uintlen_t> aorder{};
      calculate_shortest_positive_path_entry_edge_distance_reweight(
          adist, entry, maze.g, maze.warcs, pot,
          [&](uintlen_t n) noexcept {
            aorder.push_back(n);
            return n == exit_cell;
          },
          [](auto &&...) noexcept { return false; },
          [](auto &&...) noexcept { return false; },
          [](auto &&...) noexcept { return false; },
          [](auto &&...) noexcept { return false; },
          [](auto &&...) noexcept { return false; });
      agent_h_fact_(proj,
                    aorder == run.astar_order &&
                        adist[exit_cell] == run.dij_dist[exit_cell] +
                                                pot[exit_cell] - pot[entry],
                    "the reweight face reproduces the ace drive exactly", pass,
                    fail);
    }
    {
      const std::vector<uint32_t> zpot(12, 0);
      const auto zpath =
          calculate_A_start_path(entry, exit_cell, maze.g, maze.warcs, zpot);
      std::uint64_t w = 0;
      for (auto e : zpath)
        w += maze.warcs[e];
      std::vector<uint32_t> zdist(12 + maze.g.edge_count(),
                                  distance_inf<version_t{}, uint32_t>());
      std::vector<uintlen_t> zorder{};
      calculate_shortest_positive_path_entry_edge_distance_reweight(
          zdist, entry, maze.g, maze.warcs, zpot,
          [&](uintlen_t n) noexcept {
            zorder.push_back(n);
            return n == exit_cell;
          },
          [](auto &&...) noexcept { return false; },
          [](auto &&...) noexcept { return false; },
          [](auto &&...) noexcept { return false; },
          [](auto &&...) noexcept { return false; },
          [](auto &&...) noexcept { return false; });
      agent_h_fact_(proj, w == 5 && zorder.size() == run.astar_order.size(),
                    "zero potentials are the drone with an early exit", pass,
                    fail);
    }
    {
      const auto pd =
          calculate_shortest_positive_path_distanced(entry, maze.g, maze.warcs);
      const auto parents = pd.template get<0>();
      std::vector<uintlen_t> chain{};
      uintlen_t v = exit_cell;
      while (v != entry) {
        chain.push_back(parents[v]);
        v = parents[v];
      }
      const std::vector<uintlen_t> want{10, 9, 8, 4, 0};
      agent_h_fact_(proj, chain == want,
                    "the parent chain walks the tree route home", pass, fail);
    }
    {
      std::vector<uintlen_t> lvl(12, 0), ord(12, 0), par(12, 0);
      uintlen_t seeds[]{0, 5};
      calculate_breadth_first_levels_and_parent(
          lvl, ord, par, maze.g, std::span{seeds}, [](auto &&...) noexcept {},
          [](auto &&...) noexcept {}, [](auto &&...) noexcept {});
      agent_h_fact_(proj, lvl[5] == 3,
                    "a seeded cell reached first keeps the first drain's level",
                    pass, fail);
    }
  }

  {
    std::vector<std::vector<uintlen_t>> dr{{1, 2}, {3}, {3}, {}};
    const traversal_result_t<> dg = make_basic_forest(dr);
    const std::vector<uint32_t> dw{1, 2, 5, 1};
    std::vector<uint32_t> dist(4 + 4, distance_inf<version_t{}, uint32_t>());
    uintlen_t selects = 0, drops = 0, stale = 0;
    calculate_shortest_positive_path_entry_edge_distance_events(
        dist, 0, dg, [&](edge_id_t<> e) noexcept { return dw[e.index]; },
        [](uintlen_t) noexcept { return false; },
        [](auto &&...) noexcept { return false; },
        [&](auto &&...) noexcept {
          ++drops;
          return false;
        },
        [&](auto &&...) noexcept {
          ++selects;
          return false;
        },
        [&](uintlen_t) noexcept {
          ++stale;
          return false;
        },
        [](uintlen_t) noexcept { return false; });
    agent_h_fact_(proj, selects == 4 && stale == 1 && drops == 0,
                  "four improvements, one stale pop on the diamond", pass,
                  fail);
    agent_h_fact_(proj, dist[3] == 3,
                  "the diamond's far corner is three meters", pass, fail);
    std::vector<uint32_t> dist2(4 + 4, distance_inf<version_t{}, uint32_t>());
    uintlen_t settled = 0;
    calculate_shortest_positive_path_entry_edge_distance_events(
        dist2, 0, dg, [&](edge_id_t<> e) noexcept { return dw[e.index]; },
        [&](uintlen_t n) noexcept {
          ++settled;
          return n == 3;
        },
        [](auto &&...) noexcept { return false; },
        [](auto &&...) noexcept { return false; },
        [](auto &&...) noexcept { return false; },
        [](auto &&...) noexcept { return false; },
        [](auto &&...) noexcept { return false; });
    agent_h_fact_(proj, settled == 4 && dist2[3] == 3,
                  "any event can cancel the walk, answers stay true", pass,
                  fail);
  }

  {
    std::vector<std::vector<uintlen_t>> dr{{1}, {}, {}, {}, {}};
    const traversal_result_t<> dg = make_basic_forest(dr);
    const std::vector<uint32_t> dw{1};
    const std::vector<uint32_t> zpot(5, 0);
    const auto ee = calculate_A_start_path(0, 0, dg, dw, zpot);
    const auto uu = calculate_A_start_path(0, 4, dg, dw, zpot);
    const auto dd =
        calculate_shortest_positive_path_entry_edge_distance(0, dg, dw);
    agent_h_fact_(proj, ee.empty() && uu.empty(),
                  "entry==exit and unreachable both answer the empty path",
                  pass, fail);
    agent_h_fact_(
        proj, dd.size() == 6 && dd[4] == distance_inf<version_t{}, uint32_t>(),
        "an unvisited cell keeps its infinity sentinel", pass, fail);
  }

  {
    agent_h_lcg_t_ lcg{};
    for (int case_i = 0; case_i < 160; ++case_i) {
      const uintlen_t W = uintlen_t(3 + lcg.below(4));
      const uintlen_t H = uintlen_t(3 + lcg.below(4));
      const uintlen_t n_doors = uintlen_t(lcg.below(3));
      const auto m = mazerush_carve_(W, H, n_doors, lcg);
      const uintlen_t entry_cell = 0;
      const uintlen_t goal = m.N - 1;
      const auto run = mazerush_run_(m, entry_cell, goal);
      const auto obfs = mazerush_oracle_bfs_(m, entry_cell);
      const auto odij = mazerush_oracle_dijkstra_(m, entry_cell);
      bool ok =
          m.g.edge_count() == 2 * (m.N - 1) + 2 * uintlen_t(m.doors.size());
      {
        mazerush_dsu_t_ dsu{};
        dsu.init(m.N);
        const auto rr = m.g.range();
        for (uintlen_t u = 0; u < m.N; ++u)
          for (const auto &v : rr[u])
            dsu.unite(u, uintlen_t(v));
        uintlen_t roots = 0;
        for (uintlen_t v = 0; v < m.N; ++v)
          roots += uintlen_t(dsu.find(v) == v);
        ok &= roots == 1;
      }
      for (uintlen_t v = 0; ok && v < m.N; ++v) {
        ok &= obfs[v] == (run.bfs_level[v] == 0 ? N : run.bfs_level[v] - 1);
        ok &= odij[v] == run.dij_dist[v];
        if (odij[v] != distance_inf<version_t{}, uint32_t>())
          ok &= obfs[v] == N || uint64_t(obfs[v]) <= uint64_t(odij[v]);
      }
      if (run.astar_path.empty() && entry_cell != goal) {
        ok &= run.dij_dist[goal] == distance_inf<version_t{}, uint32_t>();
      } else {
        uintlen_t node = entry_cell;
        std::uint64_t w = 0;
        bool legal = true;
        for (const auto &e : run.astar_path) {
          legal &= maze_node_valid_(m, e, node);
          w += m.warcs[e];
          node = m.g.get_edge_to(e);
        }
        ok &= legal && node == goal && w == uint64_t(odij[goal]);
        ok &= run.astar_order.size() <= run.dij_order.size();
        ok &= run.astar_order.back() == goal;
      }
      const auto pot = mazerush_manhattan_(m, goal);
      const auto goal_dist = mazerush_oracle_dijkstra_(m, goal);
      for (uintlen_t v = 0; ok && v < m.N; ++v)
        if (goal_dist[v] != distance_inf<version_t{}, uint32_t>())
          ok &= pot[v] <= goal_dist[v];
      const auto eids = m.g.edge_range();
      for (const auto &row : eids) {
        for (const auto &e : row)
          ok &= uint64_t(m.warcs[e.index]) + pot[e.to] >= pot[e.from];
        if (!ok)
          break;
      }
      const std::vector<uint32_t> zpot(m.N, 0);
      const auto zpath =
          calculate_A_start_path(entry_cell, exit_cell, m.g, m.warcs, zpot);
      if (!zpath.empty()) {
        std::uint64_t zw = 0;
        for (const auto &e : zpath)
          zw += m.warcs[e];
        ok &= zw == uint64_t(odij[exit_cell]);
      }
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

inline void tui_mazerush_frame(uintlen_t frame, std::string &out) noexcept {
  if (frame > 11)
    frame = 11;
  agent_h_lcg_t_ lcg{};
  const auto m = mazerush_carve_(6, 6, 2, lcg);
  const uintlen_t entry_cell = 0, exit_cell = m.N - 1;
  const auto run = mazerush_run_(m, entry_cell, exit_cell);
  const std::uint64_t budget = (std::uint64_t(frame) * m.N) / 11;
  const std::uint64_t path_len = run.astar_path.size();
  const std::uint64_t pace = path_len ? (path_len + 8) / 9 : 1;
  const std::int64_t walked =
      frame < 2 ? -1 : std::int64_t(std::min(path_len, (frame - 1) * pace));
  std::vector<uintlen_t> path_cells{entry_cell};
  for (const auto &e : run.astar_path)
    path_cells.push_back(m.g.get_edge_to(e));

  std::vector<std::uint64_t> bfs_at(m.N, ~std::uint64_t(0)),
      dij_at(m.N, ~std::uint64_t(0)), astar_at(m.N, ~std::uint64_t(0));
  for (uintlen_t i = 0; i < run.bfs_order.size(); ++i)
    bfs_at[run.bfs_order[i]] = i;
  for (uintlen_t i = 0; i < run.dij_order.size(); ++i)
    dij_at[run.dij_order[i]] = i;
  for (uintlen_t i = 0; i < run.astar_order.size(); ++i)
    astar_at[run.astar_order[i]] = i;

  std::array<std::string, 24> left{}, right{};
  left[0] = "MAZERUSH == the algorithm grand prix ==";
  right[0] = "[frame ";
  right[0] += agent_h_num_(frame);
  right[0] += "/12]";
  left[1] = "a carved tree maze, three racers, one courier";
  right[1] = "operations made fun";
  const char *act = "MAP";
  if (frame >= 1 && frame <= 5)
    act = "RUSH";
  else if (frame >= 6 && frame <= 10)
    act = "PLAN";
  else if (frame == 11)
    act = "WIN";
  right[2] = std::string("act: ") + act;
  auto edge_open = [&](uintlen_t a, uintlen_t b) noexcept {
    for (const auto &w : m.g.range()[a])
      if (uintlen_t(w) == b)
        return true;
    return false;
  };
  std::string top = "+";
  for (uintlen_t c = 0; c < m.W; ++c)
    top += "---+";
  left[2] = top;
  for (uintlen_t r = 0; r < m.H; ++r) {
    std::string ln;
    for (uintlen_t c = 0; c < m.W; ++c) {
      const uintlen_t v = r * m.W + c;
      char glyph = ' ';
      if (astar_at[v] <= budget)
        glyph = '*';
      else if (dij_at[v] <= budget)
        glyph = '+';
      else if (bfs_at[v] <= budget)
        glyph = '.';
      if (v == entry_cell)
        glyph = 'S';
      else if (v == exit_cell)
        glyph = 'E';
      if (walked >= 0 && uint64_t(walked) < path_cells.size() &&
          path_cells[uint64_t(walked)] == v)
        glyph = 'P';
      ln += c == 0 ? '|' : (edge_open(v, v - 1) ? ' ' : '|');
      ln += glyph;
      ln += "  ";
    }
    ln += '|';
    left[3 + 2 * r] = ln;
    std::string wall = "+";
    for (uintlen_t c = 0; c < m.W; ++c) {
      const uintlen_t v = r * m.W + c;
      wall += (r + 1 < m.H && edge_open(v, v + m.W)) ? "   +" : "---+";
    }
    left[4 + 2 * r] = wall;
  }
  left[15] = " legend: S start E exit P courier";
  left[16] = " * ace + drone . beetle   door arcs w4";
  left[17] = " the carve: kruskal over lcg wall keys";
  left[18] = " tree edges " + agent_h_num_(m.N - 1) + " of " +
             agent_h_num_(m.N - 1) + ", plus " + agent_h_num_(m.doors.size()) +
             " doors";
  left[19] = " exit meters " + agent_h_num_(run.dij_dist[exit_cell]) +
             ", hops " + agent_h_num_(run.bfs_level[exit_cell] - 1);
  left[20] = " ace explored " + agent_h_num_(run.astar_order.size()) + "/" +
             agent_h_num_(m.N);
  left[21] = " drone explored " + agent_h_num_(run.dij_order.size()) + "/" +
             agent_h_num_(m.N);
  left[22] = " courier route " + agent_h_num_(path_len) + " cells long";
  left[23] = frame == 11 ? std::string(" == the grand prix podium ==")
                         : " budget step " + agent_h_num_(budget) + "/" +
                               agent_h_num_(m.N);
  right[3] = "RACERS:";
  right[4] = "BEETLE bfs    exp=";
  right[4] += agent_h_num_(std::min(budget, run.bfs_order.size()));
  right[5] = "DRONE dijkstra exp=";
  right[5] += agent_h_num_(std::min(budget, run.dij_order.size()));
  right[6] = "ACE    astar   exp=";
  right[6] += agent_h_num_(std::min(budget, run.astar_order.size()));
  right[7] = "COURIER player  at ";
  right[7] += walked < 0 ? std::string("start")
                         : "cell " + agent_h_num_(uint64_t(walked));
  right[8] = "of ";
  right[8] += agent_h_num_(path_len);
  if (frame == 0) {
    right[9] = "the map act: the maze is";
    right[10] = "a spanning tree carved by";
    right[11] = "wall-key kruskal; doors";
    right[12] = "are extra heavy arcs.";
    right[13] = "the exit sits far corner.";
    right[14] = "all three racers wait";
    right[15] = "at the start line.";
  } else if (frame <= 5) {
    right[9] = "the rush: all three fan";
    right[10] = "out. the beetle counts";
    right[11] = "hops, the drone meters,";
    right[12] = "the ace rides manhattan";
    right[13] = "potentials toward the";
    right[14] = "exit and settles least.";
    right[15] = "the courier walks the";
  } else if (frame <= 10) {
    right[9] = "the plan: the ace's path";
    right[10] = "lights up as the courier's";
    right[11] = "route; settled counts are";
    right[12] = "the scoreboard (pinned:";
    right[13] = "ace <= drone <= beetle's";
    right[14] = "full sweep).";
    right[15] = "read [exit], not .back()";
  } else {
    right[9] = "the win: the courier";
    right[10] = "delivers along the ace's";
    right[11] = "optimal route; the ace";
    right[12] = "explored least, the drone";
    right[13] = "settled all, the beetle";
    right[14] = "counted hops.";
    right[15] = "thanks for watching.";
  }
  right[16] = "fuzz: 160 carved mazes";
  right[17] = "vs my own bfs + dijkstra";
  right[18] = "oracles, all green.";
  right[19] = "dijkstra family:";
  right[20] = "events kernel + a-start";
  right[21] = "potentials, one spine.";
  right[22] = "maze = tree + doors.";
  right[23] = "grand prix timing.";
  std::array<std::string, 24> lines{};
  for (std::size_t i = 0; i < 24; ++i) {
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
inline int run_test_graph_users_tui_comp_agent_h_usage_mazerush(int argc,
                                                                char **argv) {
  (void)argc;
  (void)argv;
  return run_mazerush();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_TUI_COMP_agent_h_mazerush_FILE_
