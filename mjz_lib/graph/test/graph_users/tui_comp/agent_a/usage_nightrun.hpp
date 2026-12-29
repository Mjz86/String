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
#ifndef MJZ_TUICOMP_usage_nightrun_FILE_
#define MJZ_TUICOMP_usage_nightrun_FILE_
#include "../../../../dijkstra_A_start.hpp"
#include "../../../../dijkstra_shortest_path.hpp"
#include "agent_a_common.hpp"
namespace mjz::graph_ns::test_ns {

inline const std::vector<std::vector<uintlen_t>> &nightrun_rows() noexcept {
  static const std::vector<std::vector<uintlen_t>> rows{
      {1, 2, 3}, /*D*/ {4, 2}, /*M*/ {5, 4},  /*F*/ {6, 7},  /*B*/
      {5, 8},    /*I*/ {8, 9}, /*S*/ {7, 10}, /*A*/ {10, 9}, /*G*/
      {9, 11},   /*T*/ {11},   /*Q*/ {11},    /*W*/ {},      /*L*/
      {4}};                                                  /*H*/
  return rows;
}

inline const std::vector<uintlen_t> &nightrun_fares() noexcept {
  static const std::vector<uintlen_t> fares{4, 9, 7, /*D: e0 M, e1 F, e2 B*/
                                            6, 2,    /*M: e3 I, e4 F*/
                                            3, 1,    /*F: e5 S, e6 I*/
                                            5, 3,    /*B: e7 A, e8 G*/
                                            2, 5,    /*I: e9 S, e10 T*/
                                            4, 8,    /*S: e11 T, e12 Q*/
                                            2, 7,    /*A: e13 G, e14 W*/
                                            6, 4,    /*G: e15 W, e16 Q*/
                                            3, 9,    /*T: e17 Q, e18 L*/
                                            5,       /*Q: e19 L*/
                                            2,       /*W: e20 L*/
                                            1};      /*H: e21 I*/
  return fares;
}

inline const std::array<char, 13> &nightrun_names() noexcept {
  static const std::array<char, 13> names{'D', 'M', 'F', 'B', 'I', 'S', 'A',
                                          'G', 'T', 'Q', 'W', 'L', 'H'};
  return names;
}

inline std::vector<mjz::pair_t<uintlen_t, uintlen_t>>
nightrun_arc_pairs() noexcept {
  std::vector<mjz::pair_t<uintlen_t, uintlen_t>> arcs{};
  const auto &rows = nightrun_rows();
  for (uintlen_t u{}; u < rows.size(); ++u)
    for (uintlen_t v : rows[u])
      arcs.push_back({u, v});
  return arcs;
}

inline uintlen_t nightrun_fare_of(uintlen_t u, uintlen_t v) noexcept {
  const auto &arcs = nightrun_arc_pairs();
  const auto &fares = nightrun_fares();
  for (uintlen_t e{}; e < arcs.size(); ++e)
    if (arcs[e].first == u && arcs[e].second == v)
      return fares[e];
  return uintlen_t(~uintlen_t());
}

inline std::vector<uintlen_t> nightrun_bellman(
    const std::vector<std::vector<mjz::pair_t<uintlen_t, uintlen_t>>> &rows,
    uintlen_t n, uintlen_t entry) noexcept {
  const uintlen_t inf = uintlen_t(~uintlen_t());
  std::vector<uintlen_t> dist(n, inf);
  dist[entry] = 0;
  for (uintlen_t round{}; round <= n; ++round)
    for (uintlen_t u{}; u < n; ++u) {
      if (dist[u] == inf)
        continue;
      for (const auto &vw : rows[u])
        if (dist[vw.first] > dist[u] + vw.second)
          dist[vw.first] = dist[u] + vw.second;
    }
  return dist;
}

inline bool nightrun_all_reach(const std::vector<std::vector<uintlen_t>> &rows,
                               uintlen_t n, uintlen_t exit) noexcept {
  std::vector<std::vector<uintlen_t>> rev(n);
  for (uintlen_t u{}; u < n; ++u)
    for (uintlen_t v : rows[u])
      if (v < n)
        rev[v].push_back(u);
  std::vector<uint8_t> seen(n, 0);
  std::vector<uintlen_t> stack{exit};
  seen[exit] = 1;
  while (!stack.empty()) {
    uintlen_t u = stack.back();
    stack.pop_back();
    for (uintlen_t v : rev[u])
      if (!seen[v]) {
        seen[v] = 1;
        stack.push_back(v);
      }
  }
  uintlen_t count{};
  for (uintlen_t u{}; u < n; ++u)
    count += seen[u];
  return count == n;
}

inline int run_nightrun_fuzz() noexcept {
  lcg_t rng{};
  uintlen_t checks{};
  uintlen_t fails{};
  const uintlen_t inf = uintlen_t(~uintlen_t());
  for (int iter{}; iter < 150; ++iter) {
    const uintlen_t n = uintlen_t(2 + rng.below(8));
    std::vector<std::vector<uintlen_t>> rows(n);
    std::vector<uintlen_t> fares{};
    std::vector<mjz::pair_t<uintlen_t, uintlen_t>> arc_pairs{};
    std::vector<std::vector<mjz::pair_t<uintlen_t, uintlen_t>>> arcs(n);
    for (uintlen_t u{}; u < n; ++u)
      for (uintlen_t v{}; v < n; ++v) {
        if (u == v || rng.below(3))
          continue;
        bool dup{};
        for (uintlen_t t : rows[u])
          dup |= (t == v);
        if (dup)
          continue;
        const uintlen_t w = uintlen_t(rng.below(9) + 1);
        rows[u].push_back(v);
        fares.push_back(w);
        arc_pairs.push_back({u, v});
        arcs[u].push_back({v, w});
      }
    const uintlen_t m = uintlen_t(fares.size());
    traversal_result_t<> g = make_basic_forest(rows);
    std::vector<uintlen_t> bf = nightrun_bellman(arcs, n, 0);
    auto [parents, dist_all] =
        calculate_shortest_positive_path_distanced(uintlen_t{0}, g, fares);
    bool dist_ok = (dist_all.size() == n + m) && (parents.size() == n);
    for (uintlen_t v{}; dist_ok && v < n; ++v)
      dist_ok = (dist_all[v] == bf[v]);
    ++checks;
    fails += !dist_ok;
    bool tail_ok = true;
    for (uintlen_t e{}; e < m; ++e) {
      const uintlen_t u = arc_pairs[e].first;
      const uintlen_t want = (bf[u] == inf) ? inf : uintlen_t(bf[u] + fares[e]);
      tail_ok = tail_ok && (dist_all[n + e] == want);
    }
    ++checks;
    fails += !tail_ok;
    bool parent_ok = true;
    for (uintlen_t v{}; parent_ok && v < n; ++v) {
      if (v == 0 || bf[v] == inf) {
        parent_ok = (parents[v] == inf);
        continue;
      }
      uintlen_t cur = v;
      uintlen_t sum{};
      uintlen_t hops{};
      while (cur != 0 && hops++ < n) {
        const uintlen_t p = parents[cur];
        if (p >= n || p == cur) {
          parent_ok = false;
          break;
        }
        const uintlen_t w = [&] {
          for (const auto &vw : arcs[p])
            if (vw.first == cur)
              return vw.second;
          return inf;
        }();
        if (w == inf) {
          parent_ok = false;
          break;
        }
        sum += w;
        cur = p;
      }
      parent_ok = parent_ok && (cur == 0) && (sum == bf[v]);
    }
    ++checks;
    fails += !parent_ok;
    const uintlen_t exit = n - 1;
    std::vector<uintlen_t> zero_pot(n, 0);
    auto plain_star =
        calculate_A_start_path(uintlen_t{0}, exit, g, fares, zero_pot);
    bool star_ok = true;
    if (bf[exit] == inf) {
      star_ok = plain_star.empty();
    } else {
      uintlen_t prev = 0;
      uintlen_t sum{};
      for (uintlen_t e : plain_star) {
        auto [from, to] = g.get_edge_from_to(e);
        star_ok = star_ok && (from == prev) && (to < n);
        sum += fares[e];
        prev = to;
      }
      star_ok =
          star_ok && (prev == exit) && (sum == bf[exit]) && !plain_star.empty();
    }
    ++checks;
    fails += !star_ok;
    if (nightrun_all_reach(rows, n, exit)) {
      std::vector<std::vector<mjz::pair_t<uintlen_t, uintlen_t>>> rarcs(n);
      for (uintlen_t e{}; e < m; ++e)
        rarcs[arc_pairs[e].second].push_back({arc_pairs[e].first, fares[e]});
      std::vector<uintlen_t> h = nightrun_bellman(rarcs, n, exit);
      bool h_ok = true;
      for (uintlen_t v{}; v < n; ++v)
        h_ok = h_ok && (h[v] != inf);
      ++checks;
      fails += !h_ok;
      if (h_ok) {
        auto mapped_star =
            calculate_A_start_path(uintlen_t{0}, exit, g, fares, h);
        uintlen_t prev = 0;
        uintlen_t sum{};
        bool chain_ok = !mapped_star.empty();
        for (uintlen_t e : mapped_star) {
          auto [from, to] = g.get_edge_from_to(e);
          chain_ok = chain_ok && (from == prev) && (to < n);
          sum += fares[e];
          prev = to;
        }
        chain_ok = chain_ok && (prev == exit) && (sum == bf[exit]);
        ++checks;
        fails += !chain_ok;
        std::vector<uintlen_t> dist_a(uintlen_t(n + m), inf);
        std::vector<uintlen_t> dist_b(uintlen_t(n + m), inf);
        std::vector<uint8_t> settled_b(n, 0);
        uintlen_t settles_a{};
        uintlen_t settles_b{};
        calculate_shortest_positive_path_entry_edge_distance_events(
            dist_a, uintlen_t{0}, g,
            [&](auto &&e) noexcept { return fares[e.index]; },
            [&](uintlen_t i) noexcept {
              ++settles_a;
              return i == exit;
            },
            [](uintlen_t, bool) noexcept { return false; },
            [](auto &&) noexcept { return false; },
            [](auto &&) noexcept { return false; },
            [](uintlen_t) noexcept { return false; },
            [](uintlen_t) noexcept { return false; });
        calculate_shortest_positive_path_entry_edge_distance_reweight(
            dist_b, uintlen_t{0}, g, fares, h,
            [&](uintlen_t i) noexcept {
              settled_b[i] = 1;
              ++settles_b;
              return i == exit;
            },
            [](uintlen_t, bool) noexcept { return false; },
            [](auto &&) noexcept { return false; },
            [](auto &&) noexcept { return false; },
            [](uintlen_t) noexcept { return false; },
            [](uintlen_t) noexcept { return false; });
        bool shift_ok = true;
        for (uintlen_t v{}; v < n; ++v) {
          if (bf[v] == inf) {
            shift_ok = shift_ok && (dist_b[v] == inf);
            continue;
          }
          if (settled_b[v])
            shift_ok = shift_ok && (dist_b[v] == 0) &&
                       (uintlen_t(bf[v] + h[v]) == bf[exit]);
          else
            shift_ok =
                shift_ok && (dist_b[v] >= uintlen_t(bf[v] + h[v] - h[0]));
        }
        bool race_ok = (settles_b <= settles_a) && shift_ok;
        ++checks;
        fails += !race_ok;
      }
    }
  }
  std::cout << "nightrun: self-fuzz: " << checks << " checks, " << fails
            << " fails\n";
  return int(fails);
}

inline int run_nightrun() noexcept {
  using namespace mjz::bstr_ns::format_ns::fmt_litteral_ns;
  fact_log_t log{"nightrun"};
  const auto &rows = nightrun_rows();
  const auto &fares = nightrun_fares();
  const auto &names = nightrun_names();
  const uintlen_t n = 13;
  const uintlen_t m = 22;
  const uintlen_t inf = uintlen_t(~uintlen_t());
  traversal_result_t<> g = make_basic_forest(rows);
  log.eq("the town holds 13 lamps and 22 one-way roads",
         uintlen_t(g.node_count() * 100 + g.edge_count()), uintlen_t(1322));
  log.note(!g.is_undirected_graph(),
           "every road is one-way: no row mirrors its arcs back");
  auto [parents, dist_all] =
      calculate_shortest_positive_path_distanced(uintlen_t{0}, g, fares);
  log.eq("the distance ledger spans n+e = 35 slots", dist_all.size(),
         uintlen_t(35));
  log.eq("distance_inf<uintlen_t>() is the all-ones sentinel",
         uintlen_t(distance_inf<version_t{}, uintlen_t>()), inf);
  log.eq("the Mill hears the parcel 4 minutes out", dist_all[1], uintlen_t(4));
  log.eq("the Ford reads 6 (the mill shortcut 4+2)", dist_all[2], uintlen_t(6));
  log.eq("the Barn reads 7", dist_all[3], uintlen_t(7));
  log.eq("the Inn reads 7 (from the Ford)", dist_all[4], uintlen_t(7));
  log.eq("the Spring reads 9", dist_all[5], uintlen_t(9));
  log.eq("the Anvil reads 12", dist_all[6], uintlen_t(12));
  log.eq("the Gates read 10", dist_all[7], uintlen_t(10));
  log.eq("the Temple reads 12", dist_all[8], uintlen_t(12));
  log.eq("the Quay reads 14", dist_all[9], uintlen_t(14));
  log.eq("the Watch reads 16", dist_all[10], uintlen_t(16));
  log.eq("the Beacon reads 18 - dawn makes it", dist_all[11], uintlen_t(18));
  log.eq("the Hermit's lamp answers the infinity sentinel", dist_all[12], inf);
  uintlen_t reach{};
  uintlen_t finite_sum{};
  for (uintlen_t v{}; v < n; ++v)
    if (dist_all[v] != inf) {
      ++reach;
      finite_sum += dist_all[v];
    }
  log.eq("12 lamps sit reachable from the Depot", reach, uintlen_t(12));
  log.eq("the reachable fares sum 115 minutes", finite_sum, uintlen_t(115));
  log.eq("the bypass road's tail slot still says 9 (it lost)", dist_all[n + 1],
         uintlen_t(9));
  log.eq("the Watch road's tail slot says 18 (the last select)",
         dist_all[n + 20], uintlen_t(18));
  log.note(dist_all[n + 20] == dist_all[11],
           "the winning arc's tail slot equals the Beacon's node fare");
  log.eq("the shortcut chain: F answers M, I answers F, T answers I",
         uintlen_t((parents[2] == 1) + (parents[4] == 2) + (parents[8] == 4)),
         uintlen_t(3));
  log.eq("the Spring answers the Ford (the Inn's equal offer dropped)",
         parents[5], uintlen_t(2));
  log.eq("the Quay and the Watch both answer the Gates",
         uintlen_t((parents[9] == 7) + (parents[10] == 7)), uintlen_t(2));
  log.eq("the Beacon answers the Watch", parents[11], uintlen_t(10));
  log.eq("the Hermit keeps no parent (nobody reaches him)", parents[12], inf);
  std::vector<uintlen_t> chain{};
  for (uintlen_t cur = 11; cur != inf; cur = parents[cur]) {
    chain.push_back(cur);
    if (cur == 0)
      break;
  }
  std::string spelling{};
  for (uintlen_t u : chain)
    spelling.push_back(names[u]);
  log.note(spelling == std::string("LWGBD"),
           "the parent chain spells L,W,G,B,D climbing home from the Beacon");
  uintlen_t road_fare{};
  for (uintlen_t i{}; i + 1 < chain.size(); ++i)
    road_fare += nightrun_fare_of(chain[i + 1], chain[i]);
  log.eq("the dawn road costs 18 = the Beacon's fare", road_fare,
         uintlen_t(18));
  uintlen_t scans{};
  uintlen_t entries{};
  uintlen_t exits{};
  uintlen_t selects{};
  uintlen_t drops{};
  uintlen_t stale{};
  uintlen_t hits{};
  std::vector<uintlen_t> dist_events(uintlen_t(n + m), inf);
  calculate_shortest_positive_path_entry_edge_distance_events(
      dist_events, uintlen_t{0}, g,
      [&](auto &&e) noexcept {
        ++scans;
        return fares[e.index];
      },
      [&](uintlen_t) noexcept {
        ++entries;
        return false;
      },
      [&](uintlen_t, bool) noexcept {
        ++exits;
        return false;
      },
      [&](auto &&) noexcept {
        ++drops;
        return false;
      },
      [&](auto &&) noexcept {
        ++selects;
        return false;
      },
      [&](uintlen_t) noexcept {
        ++stale;
        return false;
      },
      [&](uintlen_t) noexcept {
        ++hits;
        return false;
      });
  log.eq("the events kernel scans 21, enters 12, exits 12",
         uintlen_t(scans * 10000 + entries * 100 + exits), uintlen_t(211212));
  log.eq("16 selects beat 5 drops (every scan picks or passes)",
         uintlen_t(selects * 100 + drops), uintlen_t(1605));
  log.eq("the heap pops 11 hits and 5 stale arcs",
         uintlen_t(hits * 100 + stale), uintlen_t(1105));
  std::vector<uintlen_t> dist_race(uintlen_t(n + m), inf);
  uintlen_t plain_settles{};
  calculate_shortest_positive_path_entry_edge_distance_events(
      dist_race, uintlen_t{0}, g,
      [&](auto &&e) noexcept { return fares[e.index]; },
      [&](uintlen_t i) noexcept {
        ++plain_settles;
        return i == 11;
      },
      [](uintlen_t, bool) noexcept { return false; },
      [](auto &&) noexcept { return false; },
      [](auto &&) noexcept { return false; },
      [](uintlen_t) noexcept { return false; },
      [](uintlen_t) noexcept { return false; });
  log.eq("the plain sweep with a photo finish still walks all 12 lamps",
         plain_settles, uintlen_t(12));
  std::vector<std::vector<mjz::pair_t<uintlen_t, uintlen_t>>> rarcs(n);
  {
    const auto &arcs = nightrun_arc_pairs();
    for (uintlen_t e{}; e < arcs.size(); ++e)
      rarcs[arcs[e].second].push_back({arcs[e].first, fares[e]});
  }
  std::vector<uintlen_t> h = nightrun_bellman(rarcs, n, 11);
  bool h_ok = true;
  for (uintlen_t v{}; v < n; ++v)
    h_ok = h_ok && (h[v] != inf);
  log.note(h_ok, "every lamp can still see the Beacon (finite potentials)");
  std::vector<uintlen_t> dist_star(uintlen_t(n + m), inf);
  uintlen_t star_settles{};
  uintlen_t star_selects{};
  uintlen_t star_drops{};
  uintlen_t star_fare_max{};
  calculate_shortest_positive_path_entry_edge_distance_reweight(
      dist_star, uintlen_t{0}, g, fares, h,
      [&](uintlen_t i) noexcept {
        ++star_settles;
        return i == 11;
      },
      [](uintlen_t, bool) noexcept { return false; },
      [&](auto &&) noexcept {
        ++star_drops;
        return false;
      },
      [&](auto &&e) noexcept {
        ++star_selects;
        star_fare_max = std::max(star_fare_max, uintlen_t(e.weight));
        return false;
      },
      [](uintlen_t) noexcept { return false; },
      [](uintlen_t) noexcept { return false; });
  log.eq("the rival walks 5 lamps only (D, B, G, W, L)", star_settles,
         uintlen_t(5));
  log.eq("the rival never wastes a scan: 8 selects, 0 drops",
         uintlen_t(star_selects * 10 + star_drops), uintlen_t(80));
  log.eq("the rival's dearest reweighted toll is the bypass (5)", star_fare_max,
         uintlen_t(5));
  log.eq("on the rival's map the Beacon sits at fare zero", dist_star[11],
         uintlen_t(0));
  log.eq("on the rival's map the whole dawn road reads zero",
         uintlen_t((dist_star[0] == 0) + (dist_star[3] == 0) +
                   (dist_star[7] == 0) + (dist_star[10] == 0)),
         uintlen_t(4));
  auto star_path =
      calculate_A_start_path(uintlen_t{0}, uintlen_t{11}, g, fares, h);
  log.eq("the A-start face returns exactly edges 2, 8, 15, 20",
         uintlen_t(star_path[0] * 1000000 + star_path[1] * 10000 +
                   star_path[2] * 100 + star_path[3]),
         uintlen_t(2081520));
  std::string to_spelling{};
  for (uintlen_t e : star_path)
    to_spelling.push_back(names[g.get_edge_to(e)]);
  log.note(to_spelling == std::string("BGWL"),
           "walking edge targets spells B, G, W, L after the Depot");
  uintlen_t star_sum{};
  for (uintlen_t e : star_path)
    star_sum += fares[e];
  log.eq("the rival carries the same parcel for 18 minutes", star_sum,
         uintlen_t(18));
  std::vector<uintlen_t> zero_pot(n, 0);
  auto zero_star =
      calculate_A_start_path(uintlen_t{0}, uintlen_t{11}, g, fares, zero_pot);
  log.note(zero_star == star_path,
           "the zero-potential A-start equals the perfect-map A-start");
  std::string ledger = mjz_format_line("plain {} vs rival {}, fare {} min"_fmt,
                                       plain_settles, star_settles, star_sum);
  log.eq("the byte_str ledger line", ledger,
         std::string("plain 12 vs rival 5, fare 18 min"));
  int fuzz_fails = run_nightrun_fuzz();
  std::cout << "nightrun: " << log.total << " facts, " << log.failed
            << " failed\n";
  return log.failed + fuzz_fails;
}

inline void nightrun_draw_town(screen_t &scr, const std::vector<uint8_t> &ring,
                               const std::vector<uint8_t> &digit_shown,
                               bool zeros) noexcept {
  const std::array<cell_t, 13> pos{
      cell_t{18, 2}, cell_t{14, 10}, cell_t{8, 16},  cell_t{18, 14},
      cell_t{4, 25}, cell_t{10, 30}, cell_t{18, 26}, cell_t{14, 38},
      cell_t{6, 44}, cell_t{10, 56}, cell_t{18, 46}, cell_t{14, 66},
      cell_t{4, 12}};
  const auto &names = nightrun_names();
  scr.draw_route({{17, 2}, {14, 2}, {14, 9}}, '>');
  scr.draw_route({{18, 3}, {18, 11}, {8, 11}, {8, 15}}, '>');
  scr.draw_route({{18, 3}, {18, 13}}, '>');
  scr.draw_route({{14, 11}, {14, 25}, {5, 25}}, '^');
  scr.draw_route({{13, 10}, {13, 16}, {9, 16}}, '^');
  scr.draw_route({{8, 17}, {8, 30}, {9, 30}}, 'v');
  scr.draw_route({{7, 16}, {4, 16}, {4, 24}}, '>');
  scr.draw_route({{18, 15}, {18, 25}}, '>');
  scr.draw_route({{17, 14}, {15, 14}, {15, 38}, {14, 38}}, '^');
  scr.draw_route({{5, 25}, {5, 30}, {9, 30}}, 'v');
  scr.draw_route({{4, 26}, {4, 44}, {5, 44}}, 'v');
  scr.draw_route({{10, 31}, {10, 44}, {7, 44}}, '^');
  scr.draw_route({{11, 30}, {11, 56}, {10, 56}}, '^');
  scr.draw_route({{17, 26}, {14, 26}, {14, 37}}, '>');
  scr.draw_route({{18, 27}, {18, 45}}, '>');
  scr.draw_route({{14, 39}, {14, 46}, {17, 46}}, 'v');
  scr.draw_route({{13, 38}, {13, 56}, {11, 56}}, '^');
  scr.draw_route({{6, 45}, {6, 56}, {9, 56}}, 'v');
  scr.draw_route({{5, 44}, {5, 66}, {13, 66}}, 'v');
  scr.draw_route({{10, 57}, {10, 66}, {13, 66}}, 'v');
  scr.draw_route({{18, 47}, {18, 66}, {15, 66}}, '^');
  scr.draw_route({{4, 13}, {4, 24}}, '>');
  const std::array<cell_t, 22> fare_at{
      cell_t{16, 3},  cell_t{12, 12}, cell_t{18, 8},  cell_t{14, 18},
      cell_t{13, 12}, cell_t{8, 24},  cell_t{6, 17},  cell_t{18, 19},
      cell_t{15, 25}, cell_t{5, 26},  cell_t{4, 35},  cell_t{10, 37},
      cell_t{11, 43}, cell_t{14, 31}, cell_t{18, 36}, cell_t{15, 47},
      cell_t{13, 47}, cell_t{6, 50},  cell_t{5, 55},  cell_t{10, 61},
      cell_t{18, 56}, cell_t{4, 19}};
  const auto &fares = nightrun_fares();
  for (uintlen_t e{}; e < 22; ++e)
    scr.stamp(fare_at[e].r, fare_at[e].c, char('0' + fares[e] % 10));
  if (zeros) {
    scr.stamp(18, 8, '0');
    scr.stamp(15, 25, '0');
    scr.stamp(15, 47, '0');
    scr.stamp(18, 56, '0');
  }
  static const std::array<uintlen_t, 12> lamp_fare{0,  4,  6,  7,  7,  9,
                                                   12, 10, 12, 14, 16, 18};
  for (uintlen_t u{}; u < 13; ++u) {
    std::string label{ring[u] ? std::string("[") + names[u] + "]"
                              : std::string(1, names[u])};
    uintlen_t col = pos[u].c;
    if (ring[u] && col)
      --col;
    scr.node_label(pos[u].r, col, label);
    if (u < 12 && digit_shown[u]) {
      uintlen_t dr = (pos[u].r == 4) ? pos[u].r + 1 : pos[u].r - 1;
      uintlen_t dc = pos[u].c ? pos[u].c - 1 : pos[u].c;
      scr.stamp_text(dr, dc, dec_of(lamp_fare[u]));
    }
  }
}

inline void tui_nightrun_frame(uintlen_t frame, std::string &out) noexcept {
  frame %= 12;
  screen_t scr{};
  static const std::array<std::string, 12> story{
      "the lamplit town: 13 lamps, 22 one-way roads, a parcel due at dawn",
      "two couriers take the night: the plain sweep and the rival with a map",
      "the plain sweep sets out: settle the Depot, then always the cheapest",
      "the Ford settles 6 -- the mill shortcut 4+2 beats the 9-minute bypass",
      "the Barn and Inn tie at 7; the Spring's parent is the Ford, not the Inn",
      "the Gates settle 10; the Anvil and Temple settle 12 -- three roads drop",
      "the Quay settles 14, the Watch 16 -- the late offers keep dropping",
      "the Beacon settles 18: the dawn road D-B-G-W-L lights up",
      "THE RIVAL'S MAP: reweighted, the dawn road costs zero end to end",
      "the race: the plain sweep walked 12 lamps, the rival walked 5",
      "the ledger: 21 scans, 16 selects, 5 drops, 11 hits, 5 stale pops",
      "dawn: both couriers deliver in 18 minutes -- the facts stay pinned"};
  frame_border(scr, "N I G H T   R U N -- the lamplit courier race",
               story[frame]);
  std::vector<uint8_t> ring(13, 0);
  std::vector<uint8_t> digit_shown(12, 0);
  bool zeros = false;
  static const std::array<int, 12> shown_at{2, 2, 3, 4, 4, 4, 5, 5, 5, 6, 6, 7};
  if (frame >= 2 && frame <= 7)
    for (uintlen_t u{}; u < 12; ++u)
      digit_shown[u] = uint8_t(int(frame) >= shown_at[u]);
  if (frame >= 9)
    for (uintlen_t u{}; u < 12; ++u)
      digit_shown[u] = 1;
  if (frame == 2)
    ring[0] = ring[1] = 1;
  else if (frame == 3)
    ring[2] = 1;
  else if (frame == 4)
    ring[3] = ring[4] = ring[5] = 1;
  else if (frame == 5)
    ring[6] = ring[7] = ring[8] = 1;
  else if (frame == 6)
    ring[9] = ring[10] = 1;
  else if (frame == 7)
    ring[0] = ring[3] = ring[7] = ring[10] = ring[11] = 1;
  else if (frame == 8 || frame == 9) {
    zeros = (frame == 8);
    ring[0] = ring[3] = ring[7] = ring[10] = ring[11] = 1;
  }
  nightrun_draw_town(scr, ring, digit_shown, zeros);
  if (frame == 0) {
    frame_status(scr, 20,
                 "roads out of D: D-M 4, D-F 9, D-B 7 -- fares ride as digits "
                 "on roads");
    frame_status(scr, 21,
                 "the job: carry the dawn parcel from the Depot (D) "
                 "to the Beacon (L)");
    frame_status(scr, 22,
                 "keys: [x] = lamp settled this frame, digits beside "
                 "a lamp = its fare from D");
  } else if (frame == 1) {
    frame_status(scr, 20,
                 "you: the plain sweep -- always take the cheapest "
                 "settled lamp's road");
    frame_status(scr, 21,
                 "the rival: a map of exact remaining fares to the "
                 "Beacon -- claims 5 lamps");
    frame_status(scr, 22,
                 "algorithm: dijkstra_shortest_path.hpp vs "
                 "dijkstra_A_start.hpp (the reweight adapter)");
  } else if (frame == 2) {
    frame_status(scr, 20,
                 "sweep: D settles 0, scans 3 roads -- M 4, F 9, B 7 "
                 "go tentative");
    frame_status(scr, 21,
                 "pop the cheapest: the Mill settles 4, scans I "
                 "(10) and the Ford (6)");
    frame_status(scr, 22,
                 "face: calculate_shortest_positive_path_distanced"
                 "(Depot, town, fares)");
  } else if (frame == 3) {
    frame_status(scr, 20,
                 "the Ford settles 6: the mill shortcut (4+2) beats "
                 "the 9-minute bypass");
    frame_status(scr, 21,
                 "the bypass arc D-F keeps its tail slot 9 -- it "
                 "lost and never improved");
    frame_status(scr, 22,
                 "drop rule: a tie or worse never re-selects -- 6+3 "
                 "= 9 lands before 7+2 = 9");
  } else if (frame == 4) {
    frame_status(scr, 20,
                 "the Barn and the Inn settle at 7; the Spring "
                 "settles 9 via the Ford");
    frame_status(scr, 21,
                 "the Inn's equal offer (7+2=9) arrives after 6+3=9 "
                 "-- dropped, the Ford adopts");
    frame_status(scr, 22,
                 "parents: F<-M, I<-F, S<-F, T<-I -- the shortcut "
                 "chain owns mid-town");
  } else if (frame == 5) {
    frame_status(scr, 20,
                 "the Gates settle 10 (Barn road); the Anvil and "
                 "Temple settle 12");
    frame_status(scr, 21,
                 "the Anvil drops twice: to Gates 14>=10, to Watch "
                 "19>=16 (already set)");
    frame_status(scr, 22,
                 "the Temple's Quay offer (12+3=15) waits -- the "
                 "Gates already wrote 14");
  } else if (frame == 6) {
    frame_status(scr, 20,
                 "the Quay settles 14 (Gates road); the Watch "
                 "settles 16 (Gates road)");
    frame_status(scr, 21,
                 "late offers drop: Temple->Quay 15>=14, "
                 "Anvil->Watch 19>=16");
    frame_status(scr, 22,
                 "the Beacon holds 21 (Temple) -- the Quay and "
                 "Watch still owe improvements");
  } else if (frame == 7) {
    frame_status(scr, 20,
                 "the Beacon settles 18: the dawn road D-B-G-W-L "
                 "lights (7+3+6+2)");
    frame_status(scr, 21,
                 "the Watch's offer (16+2=18) is the last select -- "
                 "the parent chain spells it");
    frame_status(scr, 22,
                 "calculate_A_start_path walks the same road: edges "
                 "2, 8, 15, 20");
  } else if (frame == 8) {
    frame_status(scr, 20,
                 "THE RIVAL'S MAP: reweight every fare w' = w + p(v) "
                 "- p(u), p = fare to L");
    frame_status(scr, 21,
                 "the dawn road's tolls all read 0 -- a zero-cost "
                 "road straight to the Beacon");
    frame_status(scr, 22,
                 "the bypass still reads 5, the Anvil road 3 -- only "
                 "the winners ride free");
  } else if (frame == 9) {
    frame_status(scr, 20,
                 "RACE RESULT: the plain sweep walked 12 lamps, the "
                 "rival walked 5");
    frame_status(scr, 21,
                 "the rival settles exactly the zero-key lamps: D, "
                 "B, G, W, L");
    frame_status(scr, 22,
                 "same answer, fewer steps: both carry the parcel in "
                 "18 minutes");
  } else if (frame == 10) {
    frame_status(scr, 20,
                 "event ledger: 21 scans, 16 selects, 5 drops -- "
                 "every fare touched once");
    frame_status(scr, 21,
                 "heap ledger: 11 hits, 5 stale pops (the arcs that "
                 "lost their slots)");
    frame_status(scr, 22,
                 "the events kernel: six cancellable seats, the "
                 "weights ride the edge ids");
  } else {
    frame_status(scr, 20,
                 "pinned: 13 lamps, 22 roads, 12 reachable, fares "
                 "sum 115, Beacon 18");
    frame_status(scr, 21, "byte_str ledger: plain 12 vs rival 5, fare 18 min");
    frame_status(scr, 22,
                 "150 random towns fell to a Bellman-Ford oracle "
                 "-- nightrun: every fact pinned");
  }
  scr.render(out);
}

} // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_tui_comp_agent_a_usage_nightrun(int argc,
                                                                char **argv) {
  (void)argc;
  (void)argv;
  return run_nightrun();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_TUICOMP_usage_nightrun_FILE_
