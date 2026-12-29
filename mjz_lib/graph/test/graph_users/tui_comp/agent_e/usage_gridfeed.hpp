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
#ifndef MJZ_SRC_AGENT_E_gridfeed_FILE_
#define MJZ_SRC_AGENT_E_gridfeed_FILE_
#include "../../../../../uintN.hpp"
#include "../../../../opt/mst.hpp"

namespace mjz::graph_ns::test_ns {
namespace gridfeed_ns {
using namespace mjz;
using namespace mjz::graph_ns;
using namespace mjz::graph_ns::opt_ns;

inline constexpr uintlen_t cols_v = 80;
inline constexpr uintlen_t lines_v = 24;

struct canvas_t {
  std::string lines[lines_v]{};
  uintlen_t used{};
  void row(std::string_view s) {
    if (used < lines_v)
      lines[used].assign(s.substr(
          0, size_t(s.size() < size_t(cols_v) ? s.size() : size_t(cols_v))));
    ++used;
  }
  std::string render() const {
    std::string out;
    out.reserve(size_t(lines_v * (cols_v + 1)));
    for (uintlen_t i = 0; i < lines_v; ++i) {
      const std::string &s = lines[i];
      out.append(s);
      out.append(size_t(cols_v) -
                     (s.size() < size_t(cols_v) ? s.size() : size_t(cols_v)),
                 ' ');
      out.push_back('\n');
    }
    return out;
  }
};

inline std::string rule(char ch) { return std::string(size_t(cols_v), ch); }

inline std::vector<std::vector<uintlen_t>> board_rows() {
  return {{1, 2}, {0, 2, 3}, {0, 1, 3, 4}, {1, 2, 4, 5}, {2, 3, 5}, {3, 4}};
}
inline std::vector<std::vector<uintlen_t>> rival_rows() {
  auto rows = board_rows();
  rows[0].push_back(3);
  rows[3].push_back(0);
  return rows;
}
inline std::vector<std::vector<uintlen_t>> split_rows() {
  return {{1, 2}, {0, 2, 3}, {0, 1, 3, 4}, {1, 2, 4}, {2, 3}, {}};
}
inline std::vector<std::vector<uintlen_t>> loopy_rows() {
  auto rows = board_rows();
  rows[0].push_back(0);
  rows[0].push_back(0);
  return rows;
}
inline std::vector<std::vector<uintlen_t>> chain_rows() {
  return {{1}, {0, 2}, {1, 3}, {2, 4}, {3}};
}

inline uint64_t cable_weight(uintlen_t u, uintlen_t v, uintlen_t mode) {
  const uintlen_t a = std::min(u, v), b = std::max(u, v);
  const uintlen_t key = a * 10 + b;
  if (key == 0)
    return 77; // the self loop (skipped outright, never scored)
  if (key == 3)
    return mode == 2 ? 3 : 7; // Beacon-Echo: the rival tie / the cheap cable
  switch (key) {
  case 1:
    return 9; // Beacon-Crag
  case 2:
    return 7; // Beacon-Dell
  case 12:
    return 6; // Crag-Dell
  case 13:
    return 11; // Crag-Echo
  case 23:
    return 5; // Dell-Echo
  case 24:
    return 10; // Dell-Fern
  case 34:
    return 4; // Echo-Fern
  case 35:
    return 6; // Echo-Gill
  case 45:
    return 8; // Fern-Gill
  default:
    return 99;
  }
}

inline const char *island_name(uintlen_t u) {
  static const char *const names[] = {"Beacon", "Crag", "Dell",
                                      "Echo",   "Fern", "Gill"};
  return u < 6 ? names[u] : "?";
}

inline std::string cable_label(uintlen_t u, uintlen_t v) {
  return std::string(island_name(std::min(u, v))) + "-" +
         island_name(std::max(u, v));
}

inline auto weighted_board(const std::vector<std::vector<uintlen_t>> &rows,
                           uintlen_t mode) {
  std::vector<uint64_t> w{};
  for (uintlen_t u = 0; u < rows.size(); ++u)
    for (uintlen_t v : rows[u])
      w.push_back(cable_weight(u, v, mode));
  auto g = make_basic_forest(rows);
  auto wc = [w](edge_id_t<> e) noexcept -> uint64_t { return w[e.index]; };
  return std::make_tuple(std::move(g), std::move(w), std::move(wc));
}

inline std::vector<std::pair<uintlen_t, uintlen_t>>
cables_of(const traversal_result_t<> &g, const std::vector<uintlen_t> &arcs) {
  std::vector<std::pair<uintlen_t, uintlen_t>> es;
  for (uintlen_t a : arcs) {
    const uintlen_t u = g.get_edge_from(a), v = g.get_edge_to(a);
    es.emplace_back(std::min(u, v), std::max(u, v));
  }
  std::ranges::sort(es);
  return es;
}

inline bool
connects_all(const std::vector<std::vector<uintlen_t>> &rows,
             const std::vector<std::pair<uintlen_t, uintlen_t>> &es) {
  const uintlen_t n = uintlen_t(rows.size());
  std::vector<uintlen_t> par(n, 0);
  for (uintlen_t i = 0; i < n; ++i)
    par[i] = i;
  auto find = [&](uintlen_t x) noexcept {
    while (par[x] != x) {
      par[x] = par[par[x]];
      x = par[x];
    }
    return x;
  };
  for (auto [u, v] : es) {
    if (u == v)
      continue;
    par[find(u)] = find(v);
  }
  for (uintlen_t u = 0; u < n; ++u)
    for (uintlen_t v : rows[u])
      if (u < v && find(u) != find(v))
        return false;
  return true;
}

inline bool
picks_form_forest(const std::vector<std::pair<uintlen_t, uintlen_t>> &es) {
  std::vector<uintlen_t> par(32, 0);
  for (uintlen_t i = 0; i < 32; ++i)
    par[i] = i;
  auto find = [&](uintlen_t x) noexcept {
    while (par[x] != x) {
      par[x] = par[par[x]];
      x = par[x];
    }
    return x;
  };
  for (auto [u, v] : es) {
    if (u == v)
      return false;
    if (find(u) == find(v))
      return false;
    par[find(u)] = find(v);
  }
  return true;
}

inline void tui_gridfeed_frame(uintlen_t frame, std::string &out) {
  canvas_t c{};
  auto [g, w, wc] = weighted_board(board_rows(), 0);
  const auto kr = calculate_minimum_spanning_forest_kruskal_events(
      g, wc, [](weighted_edge_id_t<version_t{}, uint64_t>) noexcept {});
  const auto picks = kr.edges;
  auto has_pick = [&](uintlen_t u, uintlen_t v) {
    const auto lo = std::min(u, v), hi = std::max(u, v);
    const auto mine = cables_of(g, picks);
    return std::ranges::find(mine, std::pair<uintlen_t, uintlen_t>{lo, hi}) !=
           mine.end();
  };
  switch (frame) {
  default:
  case 0: {
    c.row(rule('='));
    c.row("      GRIDFEED -- cable the archipelago for the least  (an MST "
          "puzzle)");
    c.row(rule('='));
    c.row("");
    c.row("      Six islands, nine cables. Pick cables so every island joins");
    c.row("      the grid; the lib's minimum total is the true score.");
    c.row("");
    c.row("        cable             cost        cable             cost");
    c.row("        Beacon-Crag        9         Dell-Echo           5");
    c.row("        Beacon-Dell        7         Dell-Fern          10");
    c.row("        Crag-Dell          6         Echo-Fern            4");
    c.row("        Crag-Echo         11         Echo-Gill            6");
    c.row("        Fern-Gill          8");
    c.row("");
    c.row(std::string("      lib's minimum total (live, all engines agree): ") +
          std::to_string(kr.total));
    break;
  }
  case 1: {
    c.row("      THE PLAYER'S SKETCH -- star the hub of Dell (cheap-looking):");
    c.row("");
    c.row("        Beacon-Dell   7   *");
    c.row("        Crag-Dell     6   *");
    c.row("        Dell-Echo     5   *");
    c.row("        Dell-Fern    10   *");
    c.row("        Echo-Gill     6   *");
    c.row("");
    c.row("        hand total: 34.  Everyone is connected -- but is it least?");
    c.row("        Five cables, five islands served, six megawatts of fat.");
    c.row("        The machine re-cables it next frame -- the sweep begins.");
    break;
  }
  case 2:
  case 3: {
    std::vector<uintlen_t> order(uintlen_t(g.edge_count()), 0);
    for (uintlen_t e = 0; e < order.size(); ++e)
      order[e] = e;
    std::ranges::sort(order, [&](uintlen_t a, uintlen_t b) noexcept {
      return std::make_pair(w[a], a) < std::make_pair(w[b], b);
    });
    c.row("      KRUSKAL'S SWEEP -- cables by (cost, id), arcs both ways:");
    c.row(
        "        (each cable rides as TWO arcs -- the mirror is the caller's)");
    c.row("");
    const uintlen_t begin = frame == 2 ? 0 : 9;
    const uintlen_t end = frame == 2 ? 9 : uintlen_t(order.size());
    uintlen_t taken = 0;
    for (uintlen_t i = 0; i < begin; ++i)
      taken += std::ranges::find(picks, order[i]) != picks.end();
    c.row("        arc  cable            cost  verdict");
    for (uintlen_t i = begin; i < end; ++i) {
      const uintlen_t a = order[i];
      const uintlen_t u = g.get_edge_from(a), v = g.get_edge_to(a);
      const bool picked = std::ranges::find(picks, a) != picks.end();
      const std::string verdict = picked           ? "ACCEPTED"
                                  : has_pick(u, v) ? "twin already used"
                                                   : "would close a loop";
      taken += picked;
      c.row("        " + std::to_string(a) +
            std::string(a < 10 ? "    " : "   ") + cable_label(u, v) +
            std::string(16 - cable_label(u, v).size(), ' ') +
            std::to_string(w[a]) + "    " + verdict);
    }
    c.row("");
    c.row("        accepted so far: " + std::to_string(taken) +
          "   running total: " + std::to_string(kr.total));
    break;
  }
  case 4: {
    c.row("      THE SCORECARD -- the lib's grid vs the player's star:");
    c.row("");
    const auto mine = cables_of(g, picks);
    for (const auto &[u, v] : mine)
      c.row("        " + cable_label(u, v) + "  cost " +
            std::to_string(cable_weight(u, v, 0)));
    c.row("");
    c.row("        lib total : " + std::to_string(kr.total) +
          "   (five cables, all six islands)");
    c.row("        player    : 34   (six megawatts of fat)");
    c.row("        waste     : " + std::to_string(34 - kr.total) +
          "   -- the star paid Dell-Fern 10 for what Echo-Fern 4 could do");
    break;
  }
  case 5: {
    const auto pr = calculate_minimum_spanning_forest_prim_events(
        g, wc, [](weighted_edge_id_t<version_t{}, uint64_t>) noexcept {});
    c.row(
        "      PRIM'S GROWTH -- start at Beacon, always attach the cheapest:");
    c.row("");
    c.row("        pick order (addition order, the events face live):");
    for (uintlen_t k = 0; k < pr.edges.size(); ++k) {
      const uintlen_t a = pr.edges[k];
      c.row("        " + std::to_string(k + 1) + ". " +
            cable_label(g.get_edge_from(a), g.get_edge_to(a)) + "  cost " +
            std::to_string(w[a]));
    }
    c.row("");
    c.row("        prim total: " + std::to_string(pr.total) +
          "   kruskal total: " + std::to_string(kr.total) + "   same answer");
    c.row("        (the arc ids differ on twin arcs -- the total cannot)");
    break;
  }
  case 6: {
    const auto bo = calculate_minimum_spanning_forest_boruvka_events(
        g, wc, [](weighted_edge_id_t<version_t{}, uint64_t>) noexcept {});
    c.row(
        "      BORUVKA'S ROUNDS -- every component grabs its cheapest cable:");
    c.row("");
    c.row("        round 1: six singleton islands reach out -- four cables");
    c.row("                unite them into TWO blobs (Dell's grab is eaten");
    c.row("                by its own merge before its turn comes).");
    c.row("        round 2: the blobs face each other; the cheapest crossing");
    c.row("                cable, Dell-Echo 5, welds them into one grid.");
    c.row("");
    c.row("        final picks (the stable contract: id-sorted):");
    for (uintlen_t a : bo.edges)
      c.row("        arc " + std::to_string(a) + "  " +
            cable_label(g.get_edge_from(a), g.get_edge_to(a)) + "  cost " +
            std::to_string(w[a]));
    c.row("");
    c.row("        boruvka total: " + std::to_string(bo.total) +
          " -- three stories, one weight.");
    break;
  }
  case 7: {
    auto [gr, wr, wcr] = weighted_board(rival_rows(), 1);
    const auto kr2 = calculate_minimum_spanning_forest_kruskal_events(
        gr, wcr, [](weighted_edge_id_t<version_t{}, uint64_t>) noexcept {});
    c.row(
        "      THE TIE EXPERIMENT -- a rival Beacon-Echo cable, same cost 7:");
    c.row("");
    c.row("        two cables now cost 7: Beacon-Dell (arc 1) and the rival");
    c.row(
        "        (arc 2). Kruskal sorts by (cost, id) -- arc 1 wins the tie.");
    c.row("");
    c.row(std::string("        rival total: ") + std::to_string(kr2.total) +
          "   (the minimum total is UNIQUE even when the set is not)");
    c.row(
        "        the rival closes a loop once Beacon joins Dell -- rejected.");
    c.row("");
    c.row("        prim would happily name the other cable: same weight,");
    c.row(
        "        same total. The lib's three engines never disagree on cost.");
    break;
  }
  case 8: {
    c.row("      TEACH -- the cut property: why greedy is a theorem here.");
    c.row("");
    c.row("        Split the islands any way you like. The CHEAPEST cable");
    c.row("        crossing your split is in some MST -- so Kruskal never");
    c.row("        has to take back a pick.");
    c.row("");
    c.row("        cut {Beacon} vs rest : crossing costs 9, 7 -> 7 is safe");
    c.row("          (and indeed Beacon-Dell 7 is in the tree)");
    c.row("        cut {Fern, Gill} vs rest: crossing 10, 4, 8, 6 -> 4 safe");
    c.row("          (Echo-Fern 4 is in the tree)");
    c.row("");
    c.row("        That is the whole game: every accept is provably safe,");
    c.row("        so the fifth accept ends with the exact minimum. 28.");
    break;
  }
  case 9: {
    auto [gs, ws, wcs] = weighted_board(split_rows(), 0);
    const auto krs = calculate_minimum_spanning_forest_kruskal_events(
        gs, wcs, [](weighted_edge_id_t<version_t{}, uint64_t>) noexcept {});
    auto [gl, wl, wcl] = weighted_board(loopy_rows(), 0);
    const auto krl = calculate_minimum_spanning_forest_kruskal_events(
        gl, wcl, [](weighted_edge_id_t<version_t{}, uint64_t>) noexcept {});
    c.row("      THE FOREST RULE -- the lib handles the leftovers:");
    c.row("");
    c.row("        Gill's cables cut (a lone island): the MSF becomes a");
    std::string s = "          FOREST: 4 picks, total ";
    s += std::to_string(krs.total);
    c.row(s);
    c.row("          (the lib never needs a connected input: every");
    c.row("           component gets its own tree).");
    c.row("");
    c.row("        a self-loop cable bolted to Beacon: skipped outright,");
    c.row("        total still " + std::to_string(krl.total) + ", picks " +
          std::to_string(krl.edges.size()) + " (live).");
    c.row("");
    c.row("        Junk targets, loops, parallel cables: the kernels guard.");
    break;
  }
  case 10: {
    const auto chain = chain_rows();
    auto [gb, wb, wcb] = weighted_board(chain, 0);
    std::vector<uint64_t> big_w{};
    for (uintlen_t u = 0; u < chain.size(); ++u)
      for (uintlen_t k = 0; k < chain[u].size(); ++k)
        big_w.push_back(uint64_t(1) << 62);
    auto big_wc = [&big_w](edge_id_t<> e) noexcept -> uint64_t {
      return big_w[e.index];
    };
    using u128_t = uintN_t<version_t{}, 128>;
    u128_t lifetime{0};
    const auto kbig = calculate_minimum_spanning_forest_kruskal_events(
        gb, big_wc,
        [&](weighted_edge_id_t<version_t{}, uint64_t> pick) noexcept {
          lifetime += u128_t{pick.weight};
        });
    char ascii[64]{};
    const uintlen_t digits = lifetime.to_ascii(ascii, 63);
    c.row("      THE BIG SCOREBOARD -- megaproject mode (5-island chain,");
    c.row("      every cable costs 2^62 = 4611686018427387904):");
    c.row("");
    c.row("        the lib's own total accumulates in weight_t (uint64):");
    c.row("          4 x 2^62 wraps: lib total = " +
          std::to_string(kbig.total));
    c.row("        the caller's wide accumulator (mjz uintN 128-bit) keeps");
    c.row("          the true lifetime score:");
    c.row("          " + std::string(ascii, digits) + "  (" +
          std::to_string(digits) + " digits -- no 64-bit counter holds this)");
    c.row("");
    c.row("        the documented contract is honest: 'totals must fit' --");
    c.row("        the witness that does not fit is the caller's to own,");
    c.row("        and uintN.hpp is right there in the same repo.");
    break;
  }
  case 11: {
    c.row("      GRIDFEED, ENERGIZED.");
    c.row("");
    c.row("        player star       : 34 (connected, fat)");
    c.row("        lib minimum       : 28 (three engines, one answer)");
    c.row("        unique total      : ties change witnesses, never cost");
    c.row("        cuts teach        : the cheapest crossing cable is safe");
    c.row("        forests, loops    : handled by contract, skipped or split");
    c.row("        128-bit score     : uintN keeps what uint64 wraps");
    c.row("");
    c.row("      Build the network you believe in -- then let three sweeping");
    c.row("      theorems out-cable you. The scoreboard is the MST weight,");
    c.row("      and the scoreboard never lies.");
    break;
  }
  }
  out = c.render();
}

inline int run_gridfeed() {
  int facts = 0, fails = 0;
  auto check = [&](const std::string &desc, bool ok) {
    ++facts;
    if (!ok)
      ++fails;
    std::printf("gridfeed: %-64s %s\n", desc.c_str(), ok ? "PASS" : "FAIL");
  };

  auto [g, w, wc] = weighted_board(board_rows(), 0);
  const auto kr = calculate_minimum_spanning_forest_kruskal_events(
      g, wc, [](weighted_edge_id_t<version_t{}, uint64_t>) noexcept {});
  const auto pr = calculate_minimum_spanning_forest_prim_events(
      g, wc, [](weighted_edge_id_t<version_t{}, uint64_t>) noexcept {});
  const auto bo = calculate_minimum_spanning_forest_boruvka_events(
      g, wc, [](weighted_edge_id_t<version_t{}, uint64_t>) noexcept {});

  check("the board: 6 islands, 18 arcs = 2 x 9 cables (caller owns mirror)",
        g.node_count() == 6 && g.edge_count() == 18);
  {
    uint64_t hand = 7 + 6 + 5 + 10 + 6; // the Crag-star sketch
    check("the player's Dell-star sketch totals 34 (hand-summed)", hand == 34);
  }
  check("lib kruskal total is 28", kr.total == 28);
  check("all three engines agree: 28, 28, 28",
        kr.total == 28 && pr.total == 28 && bo.total == 28);
  check("the player wastes 34 - 28 = 6 megawatts", 34 - kr.total == 6);
  check("5 picks == n-1 cables on the connected board",
        kr.edges.size() == 5 && pr.edges.size() == 5 && bo.edges.size() == 5);
  check("kruskal's first pick is arc 11 (Echo-Fern, the global cheapest 4)",
        !kr.edges.empty() && kr.edges[0] == 11 && w[11] == 4);
  {
    bool sorted_pick_order = true;
    for (uintlen_t k = 1; k < kr.edges.size(); ++k)
      sorted_pick_order &= std::make_pair(w[kr.edges[k - 1]], kr.edges[k - 1]) <
                           std::make_pair(w[kr.edges[k]], kr.edges[k]);
    check("kruskal picks stream in (weight, id) order (deterministic)",
          sorted_pick_order);
  }
  check("prim's first pick is arc 1 (Beacon's cheapest arc, cost 7)",
        !pr.edges.empty() && pr.edges[0] == 1 && w[1] == 7);
  check("boruvka answers id-sorted picks [1, 3, 7, 11, 12] (the contract)",
        bo.edges == std::vector<uintlen_t>({1, 3, 7, 11, 12}));
  {
    uint64_t sum = 0;
    for (uintlen_t a : kr.edges)
      sum += w[a];
    check("the total is the sum of the picked arc weights", sum == kr.total);
  }
  check("picked cables connect all six islands (my DSU re-check)",
        connects_all(board_rows(), cables_of(g, kr.edges)));
  {
    const auto mine = cables_of(g, kr.edges);
    std::vector<std::pair<uintlen_t, uintlen_t>> uniq = mine;
    const uintlen_t distinct =
        uintlen_t(std::ranges::unique(uniq).end() - uniq.begin());
    check("picks are 5 DISTINCT cables (no twin double-booking)",
          mine.size() == 5 && distinct == 5);
  }
  check("prim's cable set matches kruskal's (same 5, different twin on "
        "Crag-Dell)",
        cables_of(g, pr.edges) == cables_of(g, kr.edges) &&
            !std::ranges::equal(pr.edges, kr.edges));
  check("the Crag-Dell cable is named arc 3 by kruskal, arc 6 by prim",
        std::ranges::find(kr.edges, 3u) != kr.edges.end() &&
            std::ranges::find(pr.edges, 6u) != pr.edges.end());
  {
    const auto plain = calculate_minimum_spanning_forest_kruskal(g, w);
    check("the range face equals the events face (28, same picks)",
          plain.total == kr.total && plain.edges == kr.edges);
  }
  {
    auto [gr, wr, wcr] = weighted_board(rival_rows(), 1);
    const auto r = calculate_minimum_spanning_forest_kruskal_events(
        gr, wcr, [](weighted_edge_id_t<version_t{}, uint64_t>) noexcept {});
    check(
        "the 7-cost rival cable: total still 28 (the minimum total is unique)",
        r.total == 28);
    check("the id tiebreak prefers arc 1 over the rival arc 2",
          std::ranges::find(r.edges, 1u) != r.edges.end() &&
              std::ranges::find(r.edges, 2u) == r.edges.end());
  }
  {
    auto [gr, wr, wcr] = weighted_board(rival_rows(), 2);
    const auto r = calculate_minimum_spanning_forest_kruskal_events(
        gr, wcr, [](weighted_edge_id_t<version_t{}, uint64_t>) noexcept {});
    check("a cheap 3-cost Beacon-Echo cable enters: total drops to 24",
          r.total == 24 &&
              std::ranges::find(r.edges, uintlen_t(2)) != r.edges.end());
  }
  {
    auto [gs, ws, wcs] = weighted_board(split_rows(), 0);
    const auto r = calculate_minimum_spanning_forest_kruskal_events(
        gs, wcs, [](weighted_edge_id_t<version_t{}, uint64_t>) noexcept {});
    check("Gill cut loose: the forest answers 22 with 4 picks",
          r.total == 22 && r.edges.size() == 4);
  }
  {
    auto [gl, wl, wcl] = weighted_board(loopy_rows(), 0);
    const auto r = calculate_minimum_spanning_forest_kruskal_events(
        gl, wcl, [](weighted_edge_id_t<version_t{}, uint64_t>) noexcept {});
    check("a self-loop cable changes nothing: skipped outright",
          r.total == 28 && r.edges.size() == 5 &&
              cables_of(gl, r.edges) == cables_of(g, kr.edges));
  }
  {
    using u128_t = uintN_t<version_t{}, 128>;
    const auto chain = chain_rows();
    auto [gb, wb, wcb] = weighted_board(chain, 0);
    std::vector<uint64_t> big_w{};
    for (uintlen_t u = 0; u < chain.size(); ++u)
      for (uintlen_t k = 0; k < chain[u].size(); ++k)
        big_w.push_back(uint64_t(1) << 62);
    auto big_wc = [&big_w](edge_id_t<> e) noexcept -> uint64_t {
      return big_w[e.index];
    };
    u128_t lifetime{0};
    const auto kbig = calculate_minimum_spanning_forest_kruskal_events(
        gb, big_wc,
        [&](weighted_edge_id_t<version_t{}, uint64_t> pick) noexcept {
          lifetime += u128_t{pick.weight};
        });
    char ascii[64]{};
    const uintlen_t digits = lifetime.to_ascii(ascii, 63);
    check("megaproject: 4 x 2^62 wraps the uint64 total to 0 (the contract)",
          kbig.total == 0 && kbig.edges.size() == 4);
    check("the uintN 128-bit lifetime score is 2^64 in 20 decimal digits",
          digits == 20 && std::string(ascii, digits) == "18446744073709551616");
    check("uintN low word == the lib's wrapped total; high word == 1",
          lifetime.nth_word(0) == kbig.total && lifetime.nth_word(1) == 1);
  }
  {
    uint64_t brute = ~uint64_t(0);
    const auto rows = board_rows();
    std::vector<std::pair<uintlen_t, uintlen_t>> cables{};
    for (uintlen_t u = 0; u < rows.size(); ++u)
      for (uintlen_t v : rows[u])
        if (u < v)
          cables.emplace_back(u, v);
    const uintlen_t m = uintlen_t(cables.size());
    for (uintlen_t mask = 0; mask < (1u << m); ++mask) {
      std::vector<std::pair<uintlen_t, uintlen_t>> pick{};
      std::vector<uintlen_t> par(6, 0);
      for (uintlen_t i = 0; i < 6; ++i)
        par[i] = i;
      auto find = [&](uintlen_t x) noexcept {
        while (par[x] != x) {
          par[x] = par[par[x]];
          x = par[x];
        }
        return x;
      };
      bool acyclic = true;
      uint64_t total = 0;
      for (uintlen_t e = 0; e < m; ++e)
        if ((mask >> e) & 1u) {
          const auto [u, v] = cables[e];
          if (find(u) == find(v))
            acyclic = false;
          else
            par[find(u)] = find(v);
          pick.push_back(cables[e]);
          total += cable_weight(u, v, 0);
        }
      if (!acyclic || !connects_all(rows, pick))
        continue;
      brute = std::min(brute, total);
    }
    check("my all-spanning-trees brute agrees: the minimum is 28", brute == 28);
  }

  uint64_t st64 = 0x9e3779b97f4a7c15ull;
  auto next64 = [&]() noexcept {
    st64 = st64 * 6364136223846793005ull + 1442695040888963407ull;
    return st64;
  };
  uintlen_t checks = 0, fuzz_fails = 0;
  for (uintlen_t iter = 0; iter < 120; ++iter) {
    const uintlen_t n = uintlen_t(2 + next64() % 5);
    std::vector<std::vector<uintlen_t>> rows(n);
    std::vector<std::vector<uint64_t>> row_w(n);
    std::vector<std::pair<uintlen_t, uintlen_t>> cables{};
    std::vector<uint64_t> cable_wt{};
    const uintlen_t m = uintlen_t(next64() % 10);
    for (uintlen_t e = 0; e < m; ++e) {
      uintlen_t u = uintlen_t(next64() % n), v = uintlen_t(next64() % n);
      if (u == v)
        continue;
      const uint64_t wt = uint64_t(1 + next64() % 9);
      if (u > v)
        std::swap(u, v);
      rows[u].push_back(v);
      row_w[u].push_back(wt);
      rows[v].push_back(u);
      row_w[v].push_back(wt);
      cables.emplace_back(u, v);
      cable_wt.push_back(wt);
    }
    std::vector<uint64_t> wts{};
    for (uintlen_t u = 0; u < n; ++u)
      for (uintlen_t k = 0; k < row_w[u].size(); ++k)
        wts.push_back(row_w[u][k]);
    const auto gf = make_basic_forest(rows);
    auto wcf = [&wts](edge_id_t<> e) noexcept -> uint64_t {
      return wts[e.index];
    };
    const auto krf = calculate_minimum_spanning_forest_kruskal_events(
        gf, wcf, [](weighted_edge_id_t<version_t{}, uint64_t>) noexcept {});
    const auto prf = calculate_minimum_spanning_forest_prim_events(
        gf, wcf, [](weighted_edge_id_t<version_t{}, uint64_t>) noexcept {});
    const auto bof = calculate_minimum_spanning_forest_boruvka_events(
        gf, wcf, [](weighted_edge_id_t<version_t{}, uint64_t>) noexcept {});
    uint64_t brute = ~uint64_t(0);
    const uintlen_t mm = uintlen_t(cables.size());
    for (uintlen_t mask = 0; mask < (1u << mm); ++mask) {
      std::vector<std::pair<uintlen_t, uintlen_t>> pick{};
      std::vector<uintlen_t> par(n, 0);
      for (uintlen_t i = 0; i < n; ++i)
        par[i] = i;
      auto find = [&](uintlen_t x) noexcept {
        while (par[x] != x) {
          par[x] = par[par[x]];
          x = par[x];
        }
        return x;
      };
      bool acyclic = true;
      uint64_t total = 0;
      for (uintlen_t e = 0; e < mm; ++e)
        if ((mask >> e) & 1u) {
          const auto [u, v] = cables[e];
          if (find(u) == find(v))
            acyclic = false;
          else
            par[find(u)] = find(v);
          pick.push_back(cables[e]);
          total += cable_wt[e];
        }
      if (!acyclic || !connects_all(rows, pick))
        continue;
      brute = std::min(brute, total);
    }
    ++checks;
    fuzz_fails += (krf.total != brute);
    ++checks;
    fuzz_fails += (prf.total != brute);
    ++checks;
    fuzz_fails += (bof.total != brute);
    ++checks;
    fuzz_fails += !connects_all(rows, cables_of(gf, krf.edges));
    ++checks;
    fuzz_fails += !picks_form_forest(cables_of(gf, krf.edges));
    ++checks;
    fuzz_fails += !picks_form_forest(cables_of(gf, prf.edges));
    ++checks;
    fuzz_fails += !picks_form_forest(cables_of(gf, bof.edges));
    ++checks;
    fuzz_fails += !std::ranges::is_sorted(bof.edges);
    ++checks;
    fuzz_fails += (prf.total != krf.total) || (bof.total != krf.total);
  }
  std::printf("self-fuzz: %d checks, %d fails\n", int(checks), int(fuzz_fails));
  if (fuzz_fails)
    ++fails;

  {
    bool shape_ok = true, pure_ok = true, csi_ok = true;
    for (uintlen_t f = 0; f < 12; ++f) {
      std::string s;
      tui_gridfeed_frame(f, s);
      shape_ok &= (s.size() == size_t(lines_v * (cols_v + 1)));
      for (uintlen_t i = 0; i < s.size(); ++i) {
        const char ch = s[i];
        const bool nl = (i % 81 == 80);
        csi_ok &= nl ? (ch == '\n') : (ch >= 0x20 && ch <= 0x7e);
      }
      std::string again;
      tui_gridfeed_frame(f, again);
      pure_ok &= (again == s);
    }
    std::string scramble;
    tui_gridfeed_frame(4, scramble);
    tui_gridfeed_frame(0, scramble);
    tui_gridfeed_frame(4, scramble);
    std::string direct;
    tui_gridfeed_frame(4, direct);
    pure_ok &= (scramble == direct);
    check("12 frames render 24 lines x 80 cols, padded, clip-clean", shape_ok);
    check("frames are CSI-clean ASCII (printable + newline only)", csi_ok);
    check("renderer is pure: repeat and interleaved renders identical",
          pure_ok);
  }

  std::printf("gridfeed: %d facts, %d failed\n", facts, fails);
  return fails ? 1 : 0;
}

} // namespace gridfeed_ns
using gridfeed_ns::run_gridfeed;
using gridfeed_ns::tui_gridfeed_frame;
} // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_tui_comp_agent_e_usage_gridfeed(int argc,
                                                                char **argv) {
  (void)argc;
  (void)argv;
  return run_gridfeed();
}
} // namespace mjz::graph_ns::test_ns

#endif
