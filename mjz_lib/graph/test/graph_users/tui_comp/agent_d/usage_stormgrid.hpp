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
#ifndef MJZ_SRC_TUI_AGENT_D_stormgrid_FILE_
#define MJZ_SRC_TUI_AGENT_D_stormgrid_FILE_
#include "../../../../dijkstra_A_start.hpp"
#include "../../../../dijkstra_shortest_path.hpp"
#include "../../../../search_breadth_first.hpp"
#include "agent_d_common.hpp"

//
namespace mjz::graph_ns::test_ns {

/* STORMGRID -- the ice-storm ambulance dispatch . a 6x6 one-way district
   grid ( node = r*6+c ) , east and south arcs on every block , a west
   shuttle only on row 2 , a north avenue only on column 4 . the storm
   loads every east block 3 minutes and every south block 5 ; a falling
   power line walls the col3->col4 boundary ; crews reopen the r5
   underpass at dawn . A* ( calculate_A_start_path ) routes the ambulance
   with the L1-times-3 potential , plain dijkstra and BFS answer the
   reach clocks . */

inline constexpr uintlen_t storm_side_v = 6;
inline constexpr uintlen_t storm_nodes_v = 36;
inline constexpr uintlen_t storm_entry_v = 0;
inline constexpr uintlen_t storm_exit_v = 35;

struct storm_grid_t {
  traversal_result_t<> g{};
  std::vector<uint32_t> storm_w{};
  std::vector<uint32_t> clear_w{};
  std::vector<uint8_t> kind{}; // 0 east 1 south 2 west 3 north
};

inline storm_grid_t storm_make_grid(bool wall, bool underpass) {
  storm_grid_t ret{};
  std::vector<std::vector<uintlen_t>> rows(storm_nodes_v);
  for (uintlen_t r = 0; r < storm_side_v; r++) {
    for (uintlen_t c = 0; c < storm_side_v; c++) {
      const uintlen_t id = r * storm_side_v + c;
      auto &row = rows[id];
      auto add = [&](uintlen_t to, uintlen_t k) {
        row.push_back(to);
        ret.kind.push_back(uint8_t(k));
      };
      if (c + 1 < storm_side_v) {
        const bool walled = wall && c == 3 && !(underpass && r == 5);
        if (!walled)
          add(r * storm_side_v + c + 1, 0);
      }
      if (r + 1 < storm_side_v)
        add((r + 1) * storm_side_v + c, 1);
      if (r == 2 && c)
        add(2 * storm_side_v + c - 1, 2);
      if (c == 4 && r)
        add((r - 1) * storm_side_v + 4, 3);
    }
  }
  ret.g = make_basic_forest(rows);
  for (uintlen_t k : ret.kind) {
    ret.storm_w.push_back(k == 1 ? 5u : 3u);
    ret.clear_w.push_back(3u);
  }
  return ret;
}

inline std::vector<uint32_t> storm_potentials(const storm_grid_t &grid) {
  std::vector<uint32_t> h(storm_nodes_v, 0);
  for (uintlen_t r = 0; r < storm_side_v; r++)
    for (uintlen_t c = 0; c < storm_side_v; c++)
      h[r * storm_side_v + c] =
          3u * uint32_t((storm_side_v - 1 - r) + (storm_side_v - 1 - c));
  (void)grid;
  return h;
}

inline uint32_t storm_route_cost(const traversal_result_t<> &g,
                                 const std::vector<uint32_t> &w,
                                 const std::vector<uintlen_t> &path) {
  uint32_t sum = 0;
  for (uintlen_t e : path) {
    (void)g;
    sum += w[e];
  }
  return sum;
}

inline void storm_map_row(std::string &out, uintlen_t r,
                          const std::vector<char> &cells) {
  std::string line = "  r";
  line += char('0' + char(r));
  line += " |";
  for (uintlen_t c = 0; c < storm_side_v; c++) {
    line += " [";
    line += cells[r * storm_side_v + c];
    line += ']';
  }
  line += " |";
  ad_row(out, line);
}

inline void storm_level_row(std::string &out, uintlen_t r,
                            const std::vector<uintlen_t> &level) {
  std::string line = "  r";
  line += char('0' + char(r));
  line += " |";
  for (uintlen_t c = 0; c < storm_side_v; c++) {
    const uintlen_t lv = level[r * storm_side_v + c];
    char hi = ' ', lo = ' ';
    if (lv) {
      lo = char('0' + char(lv % 10));
      hi = lv / 10 ? char('0' + char(lv / 10)) : ' ';
    } else {
      hi = '-';
      lo = '-';
    }
    line += ' ';
    line += hi;
    line += lo;
  }
  line += " |";
  ad_row(out, line);
}

inline std::vector<char> storm_cells(char mark) {
  return std::vector<char>(storm_nodes_v, mark);
}

inline std::vector<uintlen_t>
storm_path_nodes(const traversal_result_t<> &g,
                 const std::vector<uintlen_t> &p) {
  std::vector<uintlen_t> nodes{storm_entry_v};
  for (uintlen_t e : p)
    nodes.push_back(g.get_edge_to(e));
  return nodes;
}

inline void storm_bfs(const traversal_result_t<> &g, uintlen_t seed,
                      std::vector<uintlen_t> &level, uintlen_t &reached,
                      uintlen_t &max_level) {
  level.assign(g.node_count(), 0);
  std::vector<uintlen_t> order(g.node_count(), 0);
  std::vector<uintlen_t> parent(g.node_count(), 0);
  auto nop = [](auto &&...) noexcept {};
  const std::vector<uintlen_t> seeds{seed};
  auto res = calculate_breadth_first_levels_and_parent(level, order, parent, g,
                                                       seeds, nop, nop, nop);
  reached = res.second;
  max_level = res.first;
}

inline int run_stormgrid() {
  ad_facts_t facts{"stormgrid"};
  const storm_grid_t base = storm_make_grid(false, false);
  const storm_grid_t walled = storm_make_grid(true, false);
  const storm_grid_t healed = storm_make_grid(true, true);
  const std::vector<uint32_t> h = storm_potentials(base);
  const std::vector<uint32_t> h0(storm_nodes_v, 0);

  facts.check_val("the district grid owns 36 intersections",
                  base.g.node_count(), 36);
  facts.check_val("and 70 one-way street arcs", base.g.edge_count(), 70);
  facts.check("every arc lands inside the grid (is_graph)", base.g.is_graph());
  facts.check_val("the station corner owns 2 arcs (east+south)",
                  uintlen_t(base.g.get_row_of(0).size()), 2);
  facts.check_val("the hospital corner owns none",
                  uintlen_t(base.g.get_row_of(35).size()), 0);
  facts.check_val("the crosstown corner (2,4) owns 4 arcs",
                  uintlen_t(base.g.get_row_of(16).size()), 4);

  const auto clear_path = calculate_A_start_path(storm_entry_v, storm_exit_v,
                                                 base.g, base.clear_w, h);
  const auto storm_path = calculate_A_start_path(storm_entry_v, storm_exit_v,
                                                 base.g, base.storm_w, h);
  const auto zero_h_path = calculate_A_start_path(storm_entry_v, storm_exit_v,
                                                  base.g, base.storm_w, h0);
  const uint32_t clear_cost =
      storm_route_cost(base.g, base.clear_w, clear_path);
  const uint32_t storm_cost =
      storm_route_cost(base.g, base.storm_w, storm_path);
  const uint32_t zero_cost =
      storm_route_cost(base.g, base.storm_w, zero_h_path);

  facts.check_val("clear night (3 min blocks): the A* route is 10 blocks",
                  clear_path.size(), 10);
  facts.check_val("and costs 30 minutes", clear_cost, 30);
  facts.check_val("storm load (east 3, south 5): still 10 blocks",
                  storm_path.size(), 10);
  facts.check_val("but the ride costs 40 minutes", storm_cost, 40);
  {
    uintlen_t easts = 0, souths = 0, others = 0;
    for (uintlen_t e : storm_path) {
      const auto kind = base.kind[e];
      if (kind == 0)
        easts++;
      else if (kind == 1)
        souths++;
      else
        others++;
    }
    facts.check_val("the storm route rides exactly 5 east blocks", easts, 5);
    facts.check_val("and exactly 5 south blocks", souths, 5);
    facts.check_val("and never a shuttle or avenue block", others, 0);
  }
  {
    const auto nodes = storm_path_nodes(base.g, storm_path);
    bool monotone = nodes.size() == 11 && nodes.front() == storm_entry_v &&
                    nodes.back() == storm_exit_v;
    for (uintlen_t i = 1; i < nodes.size(); i++)
      if (nodes[i - 1] / storm_side_v + nodes[i - 1] % storm_side_v + 1 !=
          nodes[i] / storm_side_v + nodes[i] % storm_side_v)
        monotone = false;
    facts.check("every storm-route block steps one step closer (monotone)",
                monotone);
  }

  const auto dists = calculate_shortest_positive_path_entry_edge_distance(
      storm_entry_v, base.g, base.storm_w);
  auto [parents, dists2] = calculate_shortest_positive_path_distanced(
      storm_entry_v, base.g, base.storm_w);
  facts.check_val("plain dijkstra agrees: dist[35] == 40", dists[storm_exit_v],
                  40u);
  facts.check_val(
      "the plain distance vector is 106 words (36 nodes + 70 edges)",
      dists.size(), 106);
  facts.check("the distanced twin carries the same [35]", dists2[35] == 40);
  facts.check(
      "the recorded parent of the hospital is a true in-neighbor (34 or 29)",
      parents[35] == 34 || parents[35] == 29);
  facts.check_val(
      "a zero potential rides the same cost (plain dijkstra behavior)",
      zero_cost, 40);

  std::vector<uintlen_t> level;
  uintlen_t reached = 0, max_level = 0;
  storm_bfs(base.g, storm_entry_v, level, reached, max_level);
  facts.check_val("BFS on the clear grid reaches all 36 blocks", reached, 36);
  facts.check_val("the station sits at level 1 (levels are 1-based)",
                  level[storm_entry_v], 1);
  facts.check_val("the hospital is 10 hops away (level 11)",
                  level[storm_exit_v], 11);
  facts.check_val("and level 11 is the deepest", max_level, 11);

  {
    uintlen_t zero_re = 0, two_re = 0, six_re = 0, min_re = 0xFFFFFFFFu;
    for (uintlen_t e = 0; e < base.g.edge_count(); e++) {
      const uintlen_t from = base.g.get_edge_from(e);
      const uintlen_t to = base.g.get_edge_to(e);
      const int64_t re =
          int64_t(base.storm_w[e]) + int64_t(h[to]) - int64_t(h[from]);
      min_re = re < int64_t(min_re) ? uintlen_t(re) : min_re;
      if (re == 0)
        zero_re++;
      else if (re == 2)
        two_re++;
      else if (re == 6)
        six_re++;
    }
    facts.check_val(
        "the L1x3 potential is consistent: the smallest reweight is 0", min_re,
        0);
    facts.check_val("30 east arcs reweight to exactly 0", zero_re, 30);
    facts.check_val("30 south arcs reweight to exactly 2", two_re, 30);
    facts.check_val("10 shuttle/avenue arcs reweight to exactly 6", six_re, 10);
  }
  facts.check_val("h(station) == 30 (10 blocks at the 3-minute floor)", h[0],
                  30u);
  facts.check_val("h(hospital) == 0", h[35], 0u);

  facts.check_val("the power-line wall cuts 6 blocks (64 arcs survive)",
                  walled.g.edge_count(), 64);
  {
    bool crosses = false;
    for (uintlen_t e = 0; e < walled.g.edge_count(); e++) {
      const uintlen_t from = walled.g.get_edge_from(e);
      const uintlen_t to = walled.g.get_edge_to(e);
      if (from % 6 <= 3 && to % 6 >= 4)
        crosses = true;
    }
    facts.check("no surviving arc jumps the wall from col 3 to col 4",
                !crosses);
  }
  const auto dead_path = calculate_A_start_path(storm_entry_v, storm_exit_v,
                                                walled.g, walled.storm_w, h);
  facts.check_val("A* answers no route behind the wall (empty edge list)",
                  dead_path.size(), 0);
  const auto wdist = calculate_shortest_positive_path_entry_edge_distance(
      storm_entry_v, walled.g, walled.storm_w);
  uintlen_t inf_count = 0;
  for (uintlen_t v = 0; v < walled.g.node_count(); v++)
    if (wdist[v] == 0xFFFFFFFFu)
      inf_count++;
  facts.check_val("dijkstra marks all 12 hospital-district blocks infinite",
                  inf_count, 12);
  facts.check("the infinite sentinel is the all-ones word (~0u)",
              wdist[35] == uint32_t(-1) && wdist[35] == 0xFFFFFFFFu);
  std::vector<uintlen_t> wlevel;
  uintlen_t wreached = 0, wmax = 0;
  storm_bfs(walled.g, storm_entry_v, wlevel, wreached, wmax);
  facts.check_val("BFS behind the wall reaches only the 24 west blocks",
                  wreached, 24);
  facts.check_val("the deepest survivor is the underpass corner at level 9",
                  wlevel[33], 9);
  facts.check_val("and that is the wall-side maximum", wmax, 9);
  facts.check_val("the reopened underpass grid owns 65 arcs",
                  healed.g.edge_count(), 65);
  const auto heal_path = calculate_A_start_path(storm_entry_v, storm_exit_v,
                                                healed.g, healed.storm_w, h);
  const uint32_t heal_cost =
      storm_route_cost(healed.g, healed.storm_w, heal_path);
  facts.check_val("the recovery route is 10 blocks again", heal_path.size(),
                  10);
  facts.check_val("and costs 40 minutes again", heal_cost, 40);
  bool uses_gap = false;
  for (uintlen_t e : heal_path)
    if (healed.g.get_edge_from(e) == 33 && healed.g.get_edge_to(e) == 34)
      uses_gap = true;
  facts.check("and it crosses the reopened underpass (33 -> 34)", uses_gap);
  const auto same_call = calculate_A_start_path(storm_exit_v, storm_exit_v,
                                                base.g, base.storm_w, h);
  facts.check_val("entry == exit also answers empty (the pinned ambiguity)",
                  same_call.size(), 0);
  facts.check_val("the night ledger: 3 calls x 40 minutes = 120 minutes saved",
                  storm_cost * 3, 120);

  ad_fuzz_t fuzz;
  ad_rng_t rng;
  for (uintlen_t trial = 0; trial < 150; trial++) {
    const uintlen_t n = 3 + rng.pick(7);
    std::vector<std::vector<uintlen_t>> rows(n);
    std::vector<uint32_t> w;
    uint32_t min_w = 0xFFFFFFFFu;
    for (uintlen_t v = 0; v < n; v++) {
      const uintlen_t out = rng.pick(4);
      for (uintlen_t k = 0; k < out; k++) {
        rows[v].push_back(rng.pick(n));
        const uint32_t wt = uint32_t(1 + rng.pick(9));
        w.push_back(wt);
        min_w = wt < min_w ? wt : min_w;
      }
    }
    const traversal_result_t<> g = make_basic_forest(rows);
    if (!g.is_graph())
      continue;
    const uintlen_t entry = rng.pick(n);
    const uintlen_t exit = rng.pick(n);
    std::vector<uint32_t> brute(n, 0xFFFFFFFFu);
    brute[entry] = 0;
    for (uintlen_t round = 0; round <= n; round++)
      for (uintlen_t v = 0; v < n; v++)
        if (brute[v] != 0xFFFFFFFFu)
          for (uintlen_t e : g.get_node_basic_index_range(v).iota())
            if (brute[v] + w[e] < brute[g.get_edge_to(e)])
              brute[g.get_edge_to(e)] = brute[v] + w[e];
    std::vector<uint32_t> hops(n, 0);
    {
      std::vector<std::vector<uintlen_t>> inv(n);
      for (uintlen_t v = 0; v < n; v++)
        for (uintlen_t e : g.get_node_basic_index_range(v).iota())
          inv[g.get_edge_to(e)].push_back(v);
      std::vector<uintlen_t> queue{exit};
      hops[exit] = 1;
      for (uintlen_t head = 0; head < queue.size(); head++) {
        const uintlen_t v = queue[head];
        for (uintlen_t u : inv[v])
          if (!hops[u]) {
            hops[u] = hops[v] + 1;
            queue.push_back(u);
          }
      }
    }
    std::vector<uint32_t> pot(n, 0);
    const uint32_t far_v = min_w * uint32_t(n + 1);
    for (uintlen_t v = 0; v < n; v++)
      pot[v] = hops[v] ? min_w * uint32_t(hops[v] - 1) : far_v;
    bool consistent = true;
    for (uintlen_t e = 0; e < g.edge_count(); e++) {
      const int64_t re = int64_t(w[e]) + int64_t(pot[g.get_edge_to(e)]) -
                         int64_t(pot[g.get_edge_from(e)]);
      if (re < 0)
        consistent = false;
    }
    fuzz.note(consistent);
    const auto astar = calculate_A_start_path(entry, exit, g, w, pot);
    const auto plain =
        calculate_A_start_path(entry, exit, g, w, std::vector<uint32_t>(n, 0));
    if (brute[exit] == 0xFFFFFFFFu) {
      fuzz.note(astar.empty());
      fuzz.note(plain.empty());
    } else {
      uint32_t cost = 0;
      bool chain = !astar.empty() && g.get_edge_from(astar.front()) == entry &&
                   g.get_edge_to(astar.back()) == exit;
      for (uintlen_t k = 0; k < astar.size(); k++) {
        cost += w[astar[k]];
        if (k && g.get_edge_to(astar[k - 1]) != g.get_edge_from(astar[k]))
          chain = false;
      }
      if (entry == exit)
        chain = astar.empty();
      fuzz.note(chain);
      fuzz.note(cost == brute[exit]);
      uint32_t pcost = 0;
      for (uintlen_t e : plain)
        pcost += w[e];
      fuzz.note(pcost == brute[exit]);
    }
    std::vector<uintlen_t> flevel(n, 0);
    std::vector<uintlen_t> order(n, 0), parent(n, 0);
    auto nop = [](auto &&...) noexcept {};
    const std::vector<uintlen_t> fseeds{entry};
    auto vis = calculate_breadth_first_levels_and_parent(
        flevel, order, parent, g, fseeds, nop, nop, nop);
    std::vector<uintlen_t> blevel(n, 0);
    std::vector<uintlen_t> queue{entry};
    uintlen_t bcount = 0;
    if (entry < n) {
      blevel[entry] = 1;
      bcount = 1;
    }
    for (uintlen_t head = 0; head < queue.size(); head++) {
      const uintlen_t v = queue[head];
      for (uintlen_t to : g.get_row_of(v))
        if (!blevel[to]) {
          blevel[to] = blevel[v] + 1;
          bcount++;
          queue.push_back(to);
        }
    }
    bool levels_ok = vis.second == bcount;
    uintlen_t bmax = 0, lmax = 0;
    for (uintlen_t v = 0; v < n; v++) {
      levels_ok = levels_ok && blevel[v] == flevel[v];
      bmax = bmax > blevel[v] ? bmax : blevel[v];
      lmax = lmax > flevel[v] ? lmax : flevel[v];
    }
    fuzz.note(levels_ok && bmax == lmax && lmax == vis.first);
  }
  fuzz.finish("stormgrid:");

  const uintlen_t failed = facts.finish();
  return int(failed + fuzz.fails);
}

inline void tui_stormgrid_frame(uintlen_t frame, std::string &out) {
  out.clear();
  const storm_grid_t base = storm_make_grid(false, false);
  const storm_grid_t walled = storm_make_grid(true, false);
  const storm_grid_t healed = storm_make_grid(true, true);
  const std::vector<uint32_t> h = storm_potentials(base);
  const auto storm_path = calculate_A_start_path(storm_entry_v, storm_exit_v,
                                                 base.g, base.storm_w, h);
  const auto heal_path = calculate_A_start_path(storm_entry_v, storm_exit_v,
                                                healed.g, healed.storm_w, h);
  std::vector<uintlen_t> level, wlevel;
  uintlen_t reached = 0, max_level = 0, wreached = 0, wmax = 0;
  storm_bfs(base.g, storm_entry_v, level, reached, max_level);
  storm_bfs(walled.g, storm_entry_v, wlevel, wreached, wmax);

  if (frame == 0) {
    ad_row(out,
           "=== STORMGRID "
           "=============================================================");
    ad_row(
        out,
        " the ice-storm ambulance dispatch over a 6x6 one-way district grid");
    ad_row(out, "");
    ad_row(out, " 22:00 -- the night shift opens : topology first");
    ad_row(out, "      c0   c1   c2   c3   c4   c5");
    for (uintlen_t r = 0; r < storm_side_v; r++) {
      auto cells = storm_cells('.');
      cells[storm_entry_v] = 'S';
      cells[storm_exit_v] = 'H';
      storm_map_row(out, r, cells);
    }
    ad_row(out, "");
    ad_row(out, " S the station (0,0)      H the hospital (5,5)");
    ad_row(out, " every block runs east and south ; a west shuttle rides only");
    ad_row(out, " row 2 ; a north avenue rides only column 4 .");
    ad_row(out, " 36 intersections , 70 one-way arcs .");
    ad_row(out, "");
    ad_row(out, " tonight : freezing rain at 23:30 , a line falls at 03:10 ,");
    ad_row(out, " the crews reopen the r5 underpass at 05:00 .");
    ad_row(out, "");
    ad_row(
        out,
        " families : dijkstra_A_start ( the route ) , dijkstra_shortest_path");
    ad_row(out,
           " ( the reach clocks ) , search_breadth_first ( the hop clock ) .");
    ad_row(out, "");
    ad_row(out, "");
  } else if (frame == 1) {
    ad_row(out,
           "=== STORMGRID "
           "=============================================================");
    ad_row(out, " 23:30 -- freezing rain : the storm load is on every block");
    ad_row(out, "");
    ad_row(out, " block class        storm minutes   count");
    ad_row(out, " east  ( r,c->r,c+1 )   3             30 arcs");
    ad_row(out, " south ( r,c->r+1,c )   5             30 arcs");
    ad_row(out, " west shuttle (row 2)  3              5 arcs");
    ad_row(out, " north avenue (col 4)  3              5 arcs");
    ad_row(out, "");
    ad_row(out,
           " the A* potential : h(v) = 3 x L1( v , hospital ) , the exact");
    ad_row(out, " admissible floor ( every block costs at least 3 minutes ) .");
    ad_row(out, "");
    ad_bar(out, "h(station)", h[0], 30);
    ad_bar(out, "h(2,4 corner)", h[16], 30);
    ad_bar(out, "h(hospital)", h[35], 30);
    ad_row(out, "");
    ad_row(out, " reweight profile w + h(to) - h(from) : east 0 , south 2 ,");
    ad_row(out, " shuttle and avenue 6 -- consistent on all 70 arcs .");
    ad_row(out, "");
    ad_row(out, " dispatch goal : route the ambulance S -> H under the load .");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
  } else if (frame == 2) {
    ad_row(out,
           "=== STORMGRID "
           "=============================================================");
    ad_row(out, " 23:31 -- call 1 : A* routes the ambulance through the storm");
    ad_row(out, "");
    ad_row(out, "      c0   c1   c2   c3   c4   c5");
    {
      auto cells = storm_cells('.');
      cells[storm_entry_v] = 'S';
      cells[storm_exit_v] = 'H';
      for (uintlen_t v : storm_path_nodes(base.g, storm_path))
        if (v != storm_entry_v && v != storm_exit_v)
          cells[v] = '#';
      for (uintlen_t r = 0; r < storm_side_v; r++)
        storm_map_row(out, r, cells);
    }
    ad_row(out, "");
    ad_row(out, " # the route blocks -- 10 blocks , 5 east + 5 south ,");
    ad_row(out, " no shuttle , no avenue : the storm route never regresses .");
    ad_row(out, "");
    ad_bar(out, "A* route minutes", 40, 60);
    ad_bar(out, "plain dijkstra dist", 40, 60);
    ad_row(out, "");
    ad_row(out, " route cost 40 minutes ; dijkstra dist[35] == 40 agrees ;");
    ad_row(out, " the L1x3 potential never over-promises (consistent) .");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
  } else if (frame == 3) {
    ad_row(out,
           "=== STORMGRID "
           "=============================================================");
    ad_row(out, " 23:40 -- the hop clock : BFS levels from the station");
    ad_row(out, "");
    ad_row(out, "      c0   c1   c2   c3   c4   c5");
    for (uintlen_t r = 0; r < storm_side_v; r++)
      storm_level_row(out, r, level);
    ad_row(out, "");
    ad_row(out, " levels are 1-based ; 0 ( shown -- ) means unreached .");
    ad_row(out, "");
    ad_row(out,
           " all 36 blocks reachable , deepest level 11 at the hospital .");
    ad_row(out, " the monotone diagonal r+c+1 is the level of every block .");
    ad_row(out, "");
    ad_bar(out, "blocks reached", 36, 36);
    ad_row(out, "");
    ad_row(out, " the fleet pre-positions on the level-3 ring for the next");
    ad_row(out, " calls -- two more tonight , same 40-minute run .");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
  } else if (frame == 4) {
    ad_row(out,
           "=== STORMGRID "
           "=============================================================");
    ad_row(out, " 03:10 -- a power line falls : the col3/col4 boundary walls");
    ad_row(out, "");
    ad_row(out, "      c0   c1   c2   c3   c4   c5");
    {
      auto cells = storm_cells('.');
      cells[storm_entry_v] = 'S';
      cells[storm_exit_v] = 'H';
      for (uintlen_t r = 0; r < storm_side_v; r++)
        cells[r * storm_side_v + 4] = 'X';
      for (uintlen_t r = 0; r < storm_side_v; r++)
        cells[r * storm_side_v + 5] = 'X';
      for (uintlen_t r = 0; r < storm_side_v; r++)
        storm_map_row(out, r, cells);
    }
    ad_row(out, "");
    ad_row(out, " X the severed hospital district -- all six (r,3)->(r,4)");
    ad_row(out, " blocks are closed . 64 arcs survive .");
    ad_row(out, "");
    ad_bar(out, "arcs before", 70, 70);
    ad_bar(out, "arcs after", 64, 70);
    ad_row(out, "");
    ad_row(out, " no surviving arc jumps the wall ( every col3->col4 east");
    ad_row(out, " block is gone ) . dispatch holds call 3 .");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
  } else if (frame == 5) {
    ad_row(out,
           "=== STORMGRID "
           "=============================================================");
    ad_row(out, " 03:12 -- severed : A* answers NO ROUTE");
    ad_row(out, "");
    ad_row(out, "      c0   c1   c2   c3   c4   c5");
    for (uintlen_t r = 0; r < storm_side_v; r++)
      storm_level_row(out, r, wlevel);
    ad_row(out, "");
    ad_row(out, " the wall-side BFS reaches only the 24 west blocks ,");
    ad_row(out, " deepest level 9 at the r5 underpass corner .");
    ad_row(out, "");
    ad_bar(out, "blocks reached", 24, 36);
    ad_bar(out, "blocks dark", 12, 36);
    ad_row(out, "");
    ad_row(out, " dijkstra marks all 12 district blocks infinite ( the");
    ad_row(out, " all-ones sentinel ) ; the A* edge list comes back empty .");
    ad_row(out, "");
    ad_row(out, " the empty answer is also what entry==exit returns -- the");
    ad_row(out, " contract the mazeguard caller pinned , kept as a fact .");
    ad_row(out, "");
    ad_row(out, "");
  } else if (frame == 6) {
    ad_row(out,
           "=== STORMGRID "
           "=============================================================");
    ad_row(out, " 05:00 -- the crews reopen the r5 underpass ( (5,3)->(5,4) )");
    ad_row(out, "");
    ad_row(out, "      c0   c1   c2   c3   c4   c5");
    {
      auto cells = storm_cells('.');
      cells[storm_entry_v] = 'S';
      cells[storm_exit_v] = 'H';
      cells[33] = 'U';
      for (uintlen_t r = 0; r < storm_side_v; r++)
        if (r != 5) {
          cells[r * storm_side_v + 4] = 'X';
          cells[r * storm_side_v + 5] = 'X';
        }
      for (uintlen_t r = 0; r < storm_side_v; r++)
        storm_map_row(out, r, cells);
    }
    ad_row(out, "");
    ad_row(out, " U the reopened underpass -- one gap through the wall ,");
    ad_row(out, " 65 arcs live again .");
    ad_row(out, "");
    ad_bar(out, "arcs live", 65, 70);
    ad_row(out, "");
    ad_row(out, " every S->H route must now cross at (5,3)->(5,4) : the");
    ad_row(out, " whole district funnels through one underpass .");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
  } else if (frame == 7) {
    ad_row(out,
           "=== STORMGRID "
           "=============================================================");
    ad_row(out, " 05:04 -- call 3 : A* threads the underpass");
    ad_row(out, "");
    ad_row(out, "      c0   c1   c2   c3   c4   c5");
    {
      auto cells = storm_cells('.');
      cells[storm_entry_v] = 'S';
      cells[storm_exit_v] = 'H';
      for (uintlen_t v : storm_path_nodes(healed.g, heal_path))
        if (v != storm_entry_v && v != storm_exit_v)
          cells[v] = '#';
      cells[33] = 'U';
      for (uintlen_t r = 0; r < storm_side_v; r++)
        if (r != 5) {
          cells[r * storm_side_v + 4] = 'X';
          cells[r * storm_side_v + 5] = 'X';
        }
      for (uintlen_t r = 0; r < storm_side_v; r++)
        storm_map_row(out, r, cells);
    }
    ad_row(out, "");
    ad_row(out, " # the recovered route -- 10 blocks , 40 minutes , and");
    ad_row(out, " the chain crosses the underpass block U (33 -> 34) .");
    ad_row(out, "");
    ad_bar(out, "recovered route", 40, 60);
    ad_row(out, "");
    ad_row(out, " dijkstra dist[35] == 40 again -- the same optimum the A*");
    ad_row(out, " potential proves admissible on the healed grid too .");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
  } else {
    ad_row(out,
           "=== STORMGRID "
           "=============================================================");
    ad_row(out, " 07:00 -- dawn ledger");
    ad_row(out, "");
    ad_row(out, " calls served           3        ( 40 min each )");
    ad_row(out,
           " blocks ridden          30       ( 5 east + 5 south per run )");
    ad_row(out, " minutes in the storm   120");
    ad_row(out, " district severed       12 blocks for 110 minutes");
    ad_row(out, " underpass reopened     05:00 , 1 arc");
    ad_row(out, "");
    ad_row(out, " families driven :");
    ad_row(out,
           " dijkstra_A_start  calculate_A_start_path -- the S->H route ,");
    ad_row(out,
           "                   twice under the storm , once behind the wall");
    ad_row(out, " dijkstra_shortest_path  entry_edge_distance + distanced --");
    ad_row(out, "                   the reach clock and the inf sentinel");
    ad_row(out, " search_breadth_first   levels_and_parent -- the hop clock");
    ad_row(out, "");
    ad_bar(out, "A* routes found", 2, 2);
    ad_bar(out, "routes blocked by the wall", 1, 2);
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
  }
}

} // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_tui_comp_agent_d_usage_stormgrid(int argc,
                                                                 char **argv) {
  (void)argc;
  (void)argv;
  return run_stormgrid();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_TUI_AGENT_D_stormgrid_FILE_
