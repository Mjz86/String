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
#ifndef MJZ_TUI_agent_c_bastionbridge_FILE_
#define MJZ_TUI_agent_c_bastionbridge_FILE_
#include "../../../../opt/biconnect.hpp"
#include "../../../../opt/cut.hpp"
#include "../../../../search_breadth_first.hpp"

namespace mjz::graph_ns::test_ns {
using namespace mjz;
using namespace mjz::graph_ns;
using namespace mjz::graph_ns::opt_ns;

inline constexpr uintlen_t bastionbridge_frames = 12;
inline constexpr const char *bastionbridge_isles[10] = {
    "SHORE",  "MILL",   "CROSS", "KEEP", "PIKE",
    "SHRINE", "HERMIT", "REED",  "TOR",  "WHELP"};

inline std::vector<std::vector<uintlen_t>> bastionbridge_realm() {
  return std::vector<std::vector<uintlen_t>>{
      {1, 2},       {0, 2}, {0, 1, 3, 4}, {2, 5, 6}, {2, 5, 8},
      {3, 4, 7, 8}, {3},    {5, 8, 9},    {4, 5, 7}, {7}};
}

inline std::vector<std::vector<uintlen_t>> bastionbridge_blasted() {
  return std::vector<std::vector<uintlen_t>>{
      {1, 2},       {0, 2}, {0, 1},    {5, 6},    {5, 8},
      {3, 4, 7, 8}, {3},    {5, 8, 9}, {4, 5, 7}, {7}};
}

inline uintlen_t bastionbridge_lcb_next(uint64_t &state) {
  constexpr uint64_t mul = 6364136223846793005ULL;
  constexpr uint64_t add = 1442695040888963407ULL;
  state = state * mul + add;
  uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  z = z ^ (z >> 31);
  return uintlen_t(z);
}

inline int bastionbridge_fact(bool ok, const char *desc, int &total,
                              int &failed) {
  ++total;
  failed += !ok;
  std::printf("bastionbridge: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  return 0;
}

inline std::vector<std::pair<uintlen_t, uintlen_t>>
bastionbridge_bridge_pairs(const std::vector<uintlen_t> &arc_list,
                           const traversal_result_t<> &realm) {
  std::vector<std::pair<uintlen_t, uintlen_t>> pairs;
  for (uintlen_t arc : arc_list) {
    const uintlen_t from = realm.get_edge_from(arc);
    const uintlen_t to = realm.get_edge_to(arc);
    pairs.emplace_back(std::min(from, to), std::max(from, to));
  }
  std::sort(pairs.begin(), pairs.end());
  pairs.erase(std::unique(pairs.begin(), pairs.end()), pairs.end());
  return pairs;
}

inline uintlen_t
bastionbridge_uf_components(const std::vector<std::vector<uintlen_t>> &rows,
                            uintlen_t drop_node) {
  const uintlen_t n = uintlen_t(rows.size());
  std::vector<uintlen_t> parent(n);
  for (uintlen_t i = 0; i < n; ++i)
    parent[i] = i;
  auto find = [&](uintlen_t x) {
    while (parent[x] != x)
      x = parent[x];
    return x;
  };
  for (uintlen_t u = 0; u < n; ++u) {
    if (u == drop_node)
      continue;
    for (uintlen_t v : rows[u]) {
      if (v == drop_node)
        continue;
      parent[find(u)] = find(v);
    }
  }
  uintlen_t comps = 0;
  for (uintlen_t i = 0; i < n; ++i)
    comps += i == drop_node ? 0 : parent[i] == i;
  return comps;
}

inline bool
bastionbridge_uf_connected(const std::vector<std::vector<uintlen_t>> &rows,
                           uintlen_t drop_node, uintlen_t a, uintlen_t b) {
  const uintlen_t n = uintlen_t(rows.size());
  std::vector<uintlen_t> parent(n);
  for (uintlen_t i = 0; i < n; ++i)
    parent[i] = i;
  auto find = [&](uintlen_t x) {
    while (parent[x] != x)
      x = parent[x];
    return x;
  };
  for (uintlen_t u = 0; u < n; ++u) {
    if (u == drop_node)
      continue;
    for (uintlen_t v : rows[u]) {
      if (v == drop_node)
        continue;
      parent[find(u)] = find(v);
    }
  }
  return find(a) == find(b);
}

inline uintlen_t bastionbridge_bfs_sweep(const traversal_result_t<> &realm,
                                         uintlen_t seed, uintlen_t probe,
                                         uintlen_t &visited) {
  const uintlen_t n = realm.node_count();
  std::vector<uintlen_t> level(n, 0), order(n, 0), parent(n, 0);
  auto dumb_entry = [](uintlen_t, uintlen_t, uintlen_t) noexcept {};
  auto dumb_edge = [](edge_id_t<>) noexcept {};
  auto ans = calculate_breadth_first_levels_and_parent(
      level, order, parent, realm, std::vector<uintlen_t>{seed}, dumb_entry,
      dumb_edge, dumb_edge);
  visited = ans.second;
  return level[probe];
}

inline int run_bastionbridge() {
  int total = 0;
  int failed = 0;
  const traversal_result_t<> realm = make_basic_forest(bastionbridge_realm());
  const traversal_result_t<> damaged =
      make_basic_forest(bastionbridge_blasted());

  bastionbridge_fact(
      realm.is_graph() && realm.node_count() == 10 && realm.edge_count() == 26,
      "the realm: 10 isles, 13 bridges mirrored as 26 arcs", total, failed);
  bastionbridge_fact(realm.is_undirected_graph(),
                     "the mirror discipline holds (is_undirected_graph)", total,
                     failed);
  const auto bridge_arcs = calculate_bridges(realm);
  const auto bridge_pairs = bastionbridge_bridge_pairs(bridge_arcs, realm);
  bastionbridge_fact(
      bridge_pairs.size() == 2 && bridge_pairs[0] == std::make_pair(3u, 6u) &&
          bridge_pairs[1] == std::make_pair(7u, 9u),
      "true bridges: only KEEP-HERMIT and REED-WHELP", total, failed);
  bastionbridge_fact(bridge_arcs.size() == 4,
                     "each bridge answers BOTH of its twin arcs", total,
                     failed);
  const auto artic = calculate_articulation_points(realm);
  bool artic_ok = artic.size() == 10;
  for (uintlen_t isle = 0; isle < 10 && artic_ok; ++isle)
    artic_ok =
        artic_ok && (artic[isle] == char(isle == 2 || isle == 3 || isle == 7));
  bastionbridge_fact(artic_ok,
                     "articulation isles: CROSS, KEEP, REED (the joints)",
                     total, failed);
  const auto bicon = calculate_biconnectivity(realm);
  bastionbridge_fact(bicon.bcc_count == 4,
                     "4 biconnected pieces: shore triangle, the welded heart, "
                     "hermit arm, whelp arm",
                     total, failed);
  uintlen_t visited = 0;
  bastionbridge_bfs_sweep(realm, 0, 5, visited);
  bastionbridge_fact(visited == 10,
                     "one landmass: the flood BFS from SHORE visits all 10",
                     total, failed);

  const std::vector<uintlen_t> unit(realm.edge_count(), 1);
  const auto gh_tree = calculate_gomory_hu_tree(realm, unit);
  bastionbridge_fact(gomory_hu_query(gh_tree, 0, 5) == 2,
                     "the oracle: exactly 2 blasts sever SHORE from SHRINE",
                     total, failed);
  bastionbridge_fact(gomory_hu_query(gh_tree, 3, 6) == 1 &&
                         gomory_hu_query(gh_tree, 7, 9) == 1,
                     "the fragile folk: HERMIT and WHELP hang by one bridge",
                     total, failed);
  bastionbridge_fact(gomory_hu_query(gh_tree, 2, 5) == 2 &&
                         gomory_hu_query(gh_tree, 0, 1) == 2 &&
                         gomory_hu_query(gh_tree, 1, 5) == 2,
                     "CROSS/SHRINE, SHORE/MILL, MILL/SHRINE all sit 2 bridges "
                     "apart",
                     total, failed);
  bastionbridge_fact(gh_tree.parent.size() == 10 && gh_tree.parent[0] == 0,
                     "the Gomory-Hu tree is rooted at SHORE with 9 tree edges",
                     total, failed);

  const auto gmc = calculate_global_min_cut_undirected(realm, unit);
  uintlen_t side_size = 0;
  for (char c : gmc.side)
    side_size += c != 0;
  bastionbridge_fact(gmc.weight == 1 && side_size == 1,
                     "the realm's cheapest split is ONE bridge isolating ONE "
                     "isle (Stoer-Wagner)",
                     total, failed);

  const std::vector<int> unit_i(realm.edge_count(), 1);
  const auto brute_cut = calculate_max_cut_bruteforce(realm, unit_i);
  uintlen_t my_best = 0;
  for (uint32_t mask = 1; mask < (1u << 10); ++mask) {
    uintlen_t crossing = 0;
    for (uintlen_t u = 0; u < 10; ++u)
      for (uintlen_t v : realm.get_row_of(u))
        crossing += ((mask >> u) & 1) != ((mask >> v) & 1);
    my_best = std::max(my_best, crossing);
  }
  bastionbridge_fact(brute_cut.weight == 22 &&
                         uintlen_t(brute_cut.weight) == my_best,
                     "max-cut brute 22 == my own 2^10 enumeration (11 of 13 "
                     "bridges crossing, arcs double-counted as documented)",
                     total, failed);
  const auto greedy_cut = calculate_max_cut_greedy(realm, unit_i);
  uintlen_t greedy_check = 0;
  for (uintlen_t u = 0; u < 10; ++u)
    for (uintlen_t v : realm.get_row_of(u))
      greedy_check += (greedy_cut.side[u] != greedy_cut.side[v]);
  bastionbridge_fact(greedy_cut.weight == 22 && greedy_check == 22 &&
                         greedy_cut.weight * 2 >= brute_cut.weight,
                     "greedy max-cut hits the exact optimum, side/weight "
                     "twins agree, half-optimality holds",
                     total, failed);

  bool spared = true;
  for (uintlen_t arc : bridge_arcs)
    spared =
        spared && realm.get_edge_from(arc) != 2 && realm.get_edge_to(arc) != 2;
  bastionbridge_fact(spared,
                     "the warden's targets CROSS-KEEP and CROSS-PIKE are cycle "
                     "arcs, NOT true bridges (the folk bridges are spared)",
                     total, failed);
  uintlen_t want_arcs = 0;
  for (const auto &row : bastionbridge_realm())
    want_arcs += uintlen_t(row.size());
  bastionbridge_fact(damaged.edge_count() == want_arcs - 4,
                     "two kegs blow exactly 4 arcs (2 bridges, both twins)",
                     total, failed);

  const auto damaged_arcs = calculate_bridges(damaged);
  const auto damaged_pairs = bastionbridge_bridge_pairs(damaged_arcs, damaged);
  bastionbridge_fact(damaged_pairs.size() == 3 &&
                         damaged_pairs[0] == std::make_pair(3u, 5u) &&
                         damaged_pairs[1] == std::make_pair(3u, 6u) &&
                         damaged_pairs[2] == std::make_pair(7u, 9u),
                     "after the blast three bridges: KEEP-SHRINE (new!), "
                     "KEEP-HERMIT, REED-WHELP",
                     total, failed);
  const auto damaged_artic = calculate_articulation_points(damaged);
  bool damaged_artic_ok = damaged_artic.size() == 10;
  for (uintlen_t isle = 0; isle < 10 && damaged_artic_ok; ++isle)
    damaged_artic_ok =
        damaged_artic_ok &&
        (damaged_artic[isle] == char(isle == 3 || isle == 5 || isle == 7));
  bastionbridge_fact(damaged_artic_ok,
                     "newly fragile: SHRINE joins KEEP and REED as the realm's "
                     "joints",
                     total, failed);
  const auto damaged_bicon = calculate_biconnectivity(damaged);
  bastionbridge_fact(damaged_bicon.bcc_count == 5,
                     "the wounded realm falls into 5 biconnected pieces", total,
                     failed);

  const auto damaged_gh = calculate_gomory_hu_tree(
      damaged, std::vector<uintlen_t>(damaged.edge_count(), 1));
  bastionbridge_fact(gomory_hu_query(damaged_gh, 0, 5) == 0,
                     "the oracle now answers 0: SHORE can no longer reach the "
                     "SHRINE at any price",
                     total, failed);
  uintlen_t shore_visits = 0;
  const uintlen_t shrine_level =
      bastionbridge_bfs_sweep(damaged, 0, 5, shore_visits);
  bastionbridge_fact(shore_visits == 3 && shrine_level == 0,
                     "the patrol BFS from SHORE lights exactly 3 isles; the "
                     "SHRINE stays level 0",
                     total, failed);
  uintlen_t keep_visits = 0;
  const uintlen_t heart_level =
      bastionbridge_bfs_sweep(damaged, 3, 5, keep_visits);
  bastionbridge_fact(keep_visits == 7 && heart_level == 2,
                     "the heart still beats: KEEP's BFS reaches the SHRINE at "
                     "level 2 with 7 isles lit",
                     total, failed);
  const auto rows = bastionbridge_blasted();
  bastionbridge_fact(
      !bastionbridge_uf_connected(rows, ~uintlen_t(0), 0, 5) &&
          bastionbridge_uf_connected(rows, ~uintlen_t(0), 3, 5) &&
          bastionbridge_uf_connected(rows, ~uintlen_t(0), 3, 6) &&
          bastionbridge_uf_connected(rows, ~uintlen_t(0), 7, 9),
      "my union-find agrees: shore cut off, keep-shrine, keep-hermit and "
      "reed-whelp all alive",
      total, failed);
  {
    const auto realm_rows = bastionbridge_realm();
    uintlen_t my_min = ~uintlen_t(0);
    for (uint32_t mask = 1; mask < (1u << 9); ++mask) {
      const bool shore_in = (mask & 1) != 0;
      const bool shrine_in = (mask & (1u << 5)) != 0;
      if (shore_in == shrine_in)
        continue;
      uintlen_t crossing = 0;
      for (uintlen_t u = 0; u < 10; ++u)
        if ((mask >> u) & 1)
          for (uintlen_t v : realm_rows[u])
            crossing += !((mask >> v) & 1);
      my_min = std::min(my_min, crossing);
    }
    bastionbridge_fact(my_min == 2 && gomory_hu_query(gh_tree, 0, 5) == 2,
                       "my brute subset enumeration also says 2 (the kegs "
                       "were exactly enough)",
                       total, failed);
  }

  {
    uint64_t state = 0x9e3779b97f4a7c15ULL;
    uintlen_t checks = 0;
    uintlen_t fails = 0;
    for (uintlen_t graph_i = 0; graph_i < 150; ++graph_i) {
      const uintlen_t n = 2 + bastionbridge_lcb_next(state) % 7;
      std::vector<std::vector<uintlen_t>> fuzz_rows(n);
      for (uintlen_t u = 0; u < n; ++u)
        for (uintlen_t v = u + 1; v < n; ++v)
          if (bastionbridge_lcb_next(state) % 3 == 0) {
            fuzz_rows[u].push_back(v);
            fuzz_rows[v].push_back(u);
          }
      const traversal_result_t<> fuzz = make_basic_forest(fuzz_rows);
      const std::vector<uintlen_t> fuzz_unit(fuzz.edge_count(), 1);
      const auto lib_bridges =
          bastionbridge_bridge_pairs(calculate_bridges(fuzz), fuzz);
      std::vector<std::pair<uintlen_t, uintlen_t>> my_bridges;
      for (uintlen_t u = 0; u < n; ++u)
        for (uintlen_t v = u + 1; v < n; ++v) {
          bool linked = false;
          for (uintlen_t w : fuzz_rows[u])
            linked = linked || w == v;
          if (!linked)
            continue;
          std::vector<std::vector<uintlen_t>> minus = fuzz_rows;
          auto strip = [&](uintlen_t a, uintlen_t b) {
            auto &row_ref = minus[a];
            row_ref.erase(std::remove(row_ref.begin(), row_ref.end(), b),
                          row_ref.end());
          };
          strip(u, v);
          strip(v, u);
          if (!bastionbridge_uf_connected(minus, ~uintlen_t(0), u, v))
            my_bridges.emplace_back(u, v);
        }
      fails += lib_bridges != my_bridges;
      ++checks;
      const auto lib_artic = calculate_articulation_points(fuzz);
      const uintlen_t comps_before =
          bastionbridge_uf_components(fuzz_rows, ~uintlen_t(0));
      for (uintlen_t x = 0; x < n; ++x) {
        const bool split =
            bastionbridge_uf_components(fuzz_rows, x) > comps_before;
        fails += lib_artic[x] != char(split);
        ++checks;
      }
      const auto gh = calculate_gomory_hu_tree(fuzz, fuzz_unit);
      for (uintlen_t q = 0; q < 4; ++q) {
        const uintlen_t a = bastionbridge_lcb_next(state) % n;
        const uintlen_t b = bastionbridge_lcb_next(state) % n;
        if (a == b)
          continue;
        uintlen_t my_min = ~uintlen_t(0);
        for (uint32_t mask = 0; mask < (1u << n); ++mask) {
          if (((mask >> a) & 1) == ((mask >> b) & 1))
            continue;
          uintlen_t crossing = 0;
          for (uintlen_t u = 0; u < n; ++u)
            if ((mask >> u) & 1)
              for (uintlen_t v : fuzz_rows[u])
                crossing += !((mask >> v) & 1);
          my_min = std::min(my_min, crossing);
        }
        fails += gomory_hu_query(gh, a, b) != my_min;
        ++checks;
      }
      const auto lib_gmc = calculate_global_min_cut_undirected(fuzz, fuzz_unit);
      uintlen_t my_gmc = ~uintlen_t(0);
      for (uint32_t mask = 1; mask + 1 < (1u << n); ++mask) {
        uintlen_t crossing = 0;
        for (uintlen_t u = 0; u < n; ++u)
          if ((mask >> u) & 1)
            for (uintlen_t v : fuzz_rows[u])
              crossing += !((mask >> v) & 1);
        my_gmc = std::min(my_gmc, crossing);
      }
      fails += lib_gmc.weight != my_gmc;
      ++checks;
    }
    std::printf("self-fuzz: %u checks, %u fails\n", unsigned(checks),
                unsigned(fails));
    failed += fails != 0;
  }

  std::printf("bastionbridge: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}

inline void bastionbridge_pad(const std::string &line, std::string &out) {
  out += line;
  if (line.size() < 80)
    out.append(80 - line.size(), ' ');
  out += '\n';
}

inline void tui_bastionbridge_frame(uintlen_t frame, std::string &out) {
  out.clear();
  frame = frame % bastionbridge_frames;
  const bool blasted = frame >= 6;
  const std::string title =
      "BASTION & BRIDGES   --   the tide brings longships";
  bastionbridge_pad(std::string(80, ' ').replace((80 - title.size()) / 2,
                                                 title.size(), title),
                    out);
  bastionbridge_pad("", out);
  if (frame == 0) {
    bastionbridge_pad("  Ten isles, thirteen plank bridges. Longships have",
                      out);
    bastionbridge_pad("  been sighted off the SHORE. The warden holds two",
                      out);
    bastionbridge_pad("  powder kegs. The oracle (Gomory-Hu) must tell her",
                      out);
    bastionbridge_pad("  the fewest bridges whose fall severs SHORE from the",
                      out);
    bastionbridge_pad("  SHRINE -- and the true bridges must be SPARED.", out);
    bastionbridge_pad("", out);
  }
  const char *phase[12] = {
      "the realm at dusk. all thirteen bridges stand.",
      "longships sighted! the war-band rows for the SHORE isle.",
      "the fragility report: 2 true bridges, 3 joint isles.",
      "the oracle table: GH queries and the realm's cheapest split.",
      "the plan: blast CROSS-KEEP and CROSS-PIKE. two kegs, no more.",
      "KEG ONE FIRES. CROSS-KEEP is blown.",
      "KEG TWO FIRES. CROSS-PIKE is blown. the SHORE trio is cut off.",
      "aftermath: the war-band rages on their three isles.",
      "the patrol sweep: BFS from SHORE lights 3 isles. SHRINE dark.",
      "the heart check: KEEP's sweep reaches SHRINE at level 2.",
      "the folk check: HERMIT and WHELP still hold their crossings.",
      "the shrine sleeps safe. the warden naps in the KEEP."};
  bastionbridge_pad("  " + std::string(phase[frame]), out);
  bastionbridge_pad("", out);
  const std::vector<std::pair<uintlen_t, uintlen_t>> ledger{
      {0, 1}, {0, 2}, {1, 2}, {2, 3}, {2, 4}, {3, 5}, {4, 5},
      {3, 6}, {5, 7}, {5, 8}, {7, 8}, {7, 9}, {4, 8}};
  for (uintlen_t row = 0; row < ledger.size(); row += 2) {
    std::string line = "   ";
    for (uintlen_t col = 0; col < 2; ++col) {
      if (row + col >= ledger.size())
        break;
      const auto &b = ledger[row + col];
      std::string left = bastionbridge_isles[b.first];
      std::string right = bastionbridge_isles[b.second];
      while (left.size() < 7)
        left += ' ';
      while (right.size() < 7)
        right += ' ';
      bool gone = blasted &&
                  (b == std::make_pair(2u, 3u) || b == std::make_pair(2u, 4u));
      bool planned = frame == 4 && (b == std::make_pair(2u, 3u) ||
                                    b == std::make_pair(2u, 4u));
      bool true_bridge =
          (b == std::make_pair(3u, 6u) || b == std::make_pair(7u, 9u));
      bool new_bridge = blasted && b == std::make_pair(3u, 5u);
      std::string mark = gone ? "XX" : planned ? "><" : "--";
      line += left + " " + mark + " " + right;
      if (true_bridge)
        line += "  (true bridge)";
      if (new_bridge)
        line += "  (new bridge!)";
      if (gone)
        line += "  (blasted)";
      if (col == 0) {
        while (line.size() < 39)
          line += ' ';
        line += "  ";
      }
    }
    bastionbridge_pad(line, out);
  }
  bastionbridge_pad("", out);
  if (frame >= 2 && frame <= 3) {
    bastionbridge_pad(
        "   true bridges : KEEP-HERMIT, REED-WHELP (one plank each)", out);
    bastionbridge_pad(
        "   joint isles   : CROSS (shore meets heart), KEEP, REED", out);
    bastionbridge_pad("   cheapest realm split: 1 blast isolates a lone isle",
                      out);
  }
  if (frame == 3 || frame == 4) {
    bastionbridge_pad("   oracle answers: SHORE->SHRINE = 2   KEEP->HERMIT = 1",
                      out);
    bastionbridge_pad("                   REED->WHELP = 1   CROSS->SHRINE = 2",
                      out);
    bastionbridge_pad(
        "   max-cut drill: 11 of 13 bridges can face both ways (22 arcs)", out);
  }
  if (frame >= 6) {
    bastionbridge_pad("   the landmass now:", out);
    bastionbridge_pad("     [SHORE]-[MILL]-[CROSS]        cut off, raging",
                      out);
    bastionbridge_pad(
        "     [KEEP]-[PIKE]-[SHRINE]-[REED]-[TOR]-[WHELP]-[HERMIT]", out);
    bastionbridge_pad(
        "     the wounded realm: 5 pieces, 3 true bridges, 3 joints", out);
  }
  if (frame >= 8) {
    bastionbridge_pad(
        "   BFS sweep from SHORE : 3 isles lit, SHRINE at level 0", out);
    bastionbridge_pad(
        "   BFS sweep from KEEP  : 7 isles lit, SHRINE at level 2", out);
  }
  if (frame == 11) {
    bastionbridge_pad(
        "  driven faces: calculate_bridges / calculate_articulation_", out);
    bastionbridge_pad(
        "  points / calculate_biconnectivity / gomory_hu + Stoer-", out);
    bastionbridge_pad("  Wagner min cut / max-cut brute+greedy + BFS patrols.",
                      out);
    bastionbridge_pad(
        "  24 facts, 1476 fuzz checks vs union-find and enumeration.", out);
  }
  while (out.size() < 24 * 81)
    bastionbridge_pad("", out);
  out.resize(24 * 81);
}

}; // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int
run_test_graph_users_tui_comp_agent_c_usage_bastionbridge(int argc,
                                                          char **argv) {
  (void)argc;
  (void)argv;
  return run_bastionbridge();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_TUI_agent_c_bastionbridge_FILE_
