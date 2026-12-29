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
#ifndef MJZ_TUICOMP_usage_bridgekeepers_FILE_
#define MJZ_TUICOMP_usage_bridgekeepers_FILE_
#include "../../../../opt/biconnect.hpp"
#include "agent_a_common.hpp"
namespace mjz::graph_ns::test_ns {

inline const std::vector<std::vector<uintlen_t>> &
bridgekeepers_rows() noexcept {
  static const std::vector<std::vector<uintlen_t>> rows{
      {1, 2},       /*A*/ {0, 2},    /*B*/ {0, 1, 3}, /*C*/
      {2, 4, 5, 6}, /*D*/ {3, 5, 6}, /*E*/ {3, 4, 6}, /*F*/
      {3, 4, 5, 7}, /*G*/ {6, 8, 9}, /*H*/ {7, 9},    /*I*/
      {7, 8}};                                        /*J*/
  return rows;
}

inline const std::array<char, 10> &bridgekeepers_names() noexcept {
  static const std::array<char, 10> names{'A', 'B', 'C', 'D', 'E',
                                          'F', 'G', 'H', 'I', 'J'};
  return names;
}

inline std::vector<uintlen_t> bridgekeepers_arc_offsets(
    const std::vector<std::vector<uintlen_t>> &rows) noexcept {
  std::vector<uintlen_t> off(rows.size() + 1, 0);
  for (uintlen_t u{}; u < rows.size(); ++u)
    off[u + 1] = off[u] + uintlen_t(rows[u].size());
  return off;
}

inline uintlen_t
bridgekeepers_components(const std::vector<std::vector<uintlen_t>> &rows,
                         const std::vector<uintlen_t> &off,
                         const std::vector<uint8_t> &dead_arc,
                         const std::vector<uint8_t> &dead_node) noexcept {
  const uintlen_t n = uintlen_t(rows.size());
  std::vector<uint8_t> seen(n, 0);
  uintlen_t count{};
  for (uintlen_t s{}; s < n; ++s) {
    if (seen[s] || dead_node[s])
      continue;
    ++count;
    std::vector<uintlen_t> stack{s};
    seen[s] = 1;
    while (!stack.empty()) {
      uintlen_t u = stack.back();
      stack.pop_back();
      for (uintlen_t j{}; j < rows[u].size(); ++j) {
        const uintlen_t arc = off[u] + j;
        if (dead_arc.size() <= arc || dead_arc[arc])
          continue;
        const uintlen_t v = rows[u][j];
        if (v >= n || dead_node[v] || seen[v])
          continue;
        seen[v] = 1;
        stack.push_back(v);
      }
    }
  }
  return count;
}

inline int run_bridgekeepers_fuzz() noexcept {
  lcg_t rng{};
  uintlen_t checks{};
  uintlen_t fails{};
  for (int iter{}; iter < 150; ++iter) {
    const uintlen_t n = uintlen_t(2 + rng.below(7));
    std::vector<std::vector<uintlen_t>> rows(n);
    std::vector<std::vector<mjz::pair_t<uintlen_t, uintlen_t>>> meta(n);
    uintlen_t next_eid{};
    for (uintlen_t u{}; u < n; ++u) {
      for (uintlen_t v = u + 1; v < n; ++v) {
        if (rng.below(3)) {
          continue;
        }
        const uintlen_t eid = next_eid++;
        rows[u].push_back(v);
        rows[v].push_back(u);
        meta[u].push_back({v, eid});
        meta[v].push_back({u, eid});
        if (!rng.below(12)) {
          rows[u].push_back(v);
          rows[v].push_back(u);
          meta[u].push_back({v, eid});
          meta[v].push_back({u, eid});
        }
      }
      if (!rng.below(12)) {
        rows[u].push_back(u);
        meta[u].push_back({u, uintlen_t(-1)});
      }
    }
    std::vector<uintlen_t> off = bridgekeepers_arc_offsets(rows);
    std::vector<mjz::pair_t<uintlen_t, uintlen_t>> arcs{};
    std::vector<uintlen_t> edge_of_arc{};
    for (uintlen_t u{}; u < n; ++u)
      for (const auto &entry : meta[u]) {
        arcs.push_back({u, entry.first});
        edge_of_arc.push_back(entry.second);
      }
    traversal_result_t<> g = make_basic_forest(rows);
    auto res = opt_ns::calculate_biconnectivity_events(
        g, [](uintlen_t) noexcept {}, [](uintlen_t) noexcept {});
    const uintlen_t m = uintlen_t(arcs.size());
    std::vector<uint8_t> no_arc(m, 0);
    std::vector<uint8_t> no_node(n, 0);
    const uintlen_t base_comps =
        bridgekeepers_components(rows, off, no_arc, no_node);
    bool bridges_ok = (res.is_bridge_edge.size() == m);
    for (uintlen_t a{}; bridges_ok && a < m; ++a) {
      const uintlen_t u = arcs[a].first;
      const uintlen_t v = arcs[a].second;
      if (u == v) {
        bridges_ok = !res.is_bridge_edge[a];
        continue;
      }
      uintlen_t mult{};
      for (uintlen_t b{}; b < m; ++b)
        mult += (arcs[b].first == u && arcs[b].second == v);
      bool oracle = false;
      if (mult == 1) {
        std::vector<uint8_t> dead_arc(m, 0);
        for (uintlen_t b{}; b < m; ++b)
          dead_arc[b] = uint8_t((arcs[b].first == u && arcs[b].second == v) ||
                                (arcs[b].first == v && arcs[b].second == u));
        oracle =
            bridgekeepers_components(rows, off, dead_arc, no_node) > base_comps;
      }
      bridges_ok = (res.is_bridge_edge[a] == oracle);
    }
    ++checks;
    fails += !bridges_ok;
    std::vector<char> lib_art = opt_ns::calculate_articulation_points(g);
    bool artic_ok = (lib_art.size() == n);
    for (uintlen_t w{}; artic_ok && w < n; ++w) {
      std::vector<uint8_t> dead_node(n, 0);
      dead_node[w] = 1;
      const uintlen_t after =
          bridgekeepers_components(rows, off, no_arc, dead_node);
      artic_ok = (lib_art[w] == (after > base_comps));
    }
    ++checks;
    fails += !artic_ok;
    std::vector<uintlen_t> core = opt_ns::calculate_k_cores(g);
    std::vector<uintlen_t> brute_core(n, 0);
    for (uintlen_t mask{}; mask < (uintlen_t(1) << n); ++mask) {
      uintlen_t mind = n;
      for (uintlen_t u{}; u < n; ++u) {
        if (!(mask >> u & 1))
          continue;
        uintlen_t deg{};
        for (uintlen_t v : rows[u])
          deg += (v < n && v != u && (mask >> v & 1));
        mind = std::min(mind, deg);
      }
      if (mind == n)
        mind = 0;
      for (uintlen_t u{}; u < n; ++u)
        if (mask >> u & 1)
          brute_core[u] = std::max(brute_core[u], mind);
    }
    bool cores_ok = (core.size() == n);
    for (uintlen_t u{}; cores_ok && u < n; ++u)
      cores_ok = (core[u] == brute_core[u]);
    ++checks;
    fails += !cores_ok;
    const uintlen_t edge_total = next_eid;
    std::vector<uintlen_t> uf(edge_total, 0);
    for (uintlen_t e{}; e < edge_total; ++e)
      uf[e] = e;
    auto uf_find = [&](uintlen_t e) noexcept {
      while (uf[e] != e)
        e = uf[e] = uf[uf[e]];
      return e;
    };
    for (uintlen_t s{}; s < n; ++s) {
      struct walk_t {
        uintlen_t node;
        uintlen_t cursor;
        uint64_t used_edges;
        uint64_t visited;
      };
      std::vector<walk_t> stack{{s, 0, 0, uint64_t(1) << s}};
      while (!stack.empty()) {
        walk_t &fr = stack.back();
        const uintlen_t u = fr.node;
        bool descended = false;
        while (fr.cursor < rows[u].size()) {
          const uintlen_t j = fr.cursor++;
          const uintlen_t arc = off[u] + j;
          const uintlen_t v = rows[u][j];
          if (v >= n || v == u)
            continue;
          const uintlen_t eid = edge_of_arc[arc];
          if (fr.used_edges >> eid & 1)
            continue;
          if (v == s) {
            uintlen_t root = uf_find(eid);
            uint64_t used = fr.used_edges;
            while (used) {
              const uintlen_t bit = uintlen_t(std::countr_zero(used));
              const uintlen_t e2 = uf_find(bit);
              if (e2 != root) {
                uf[e2] = root;
                root = uf_find(root);
              }
              used &= used - 1;
            }
            continue;
          }
          if (v <= s || (fr.visited >> v & 1))
            continue;
          descended = true;
          stack.push_back({v, 0, fr.used_edges | (uint64_t(1) << eid),
                           fr.visited | (uint64_t(1) << v)});
          break;
        }
        if (!descended)
          stack.pop_back();
      }
    }
    std::vector<uintlen_t> class_of(edge_total, uintlen_t(-1));
    uintlen_t class_count{};
    for (uintlen_t e{}; e < edge_total; ++e) {
      const uintlen_t r = uf_find(e);
      if (class_of[r] == uintlen_t(-1))
        class_of[r] = class_count++;
    }
    bool bcc_ok = (res.bcc_count == class_count);
    for (uintlen_t a{}; bcc_ok && a < m; ++a) {
      if (arcs[a].first == arcs[a].second) {
        bcc_ok = (res.bcc_of_edge[a] == uintlen_t(-1));
        continue;
      }
      if (res.bcc_of_edge[a] == uintlen_t(-1)) {
        bcc_ok = false;
        continue;
      }
      for (uintlen_t b = a + 1; bcc_ok && b < m; ++b) {
        if (arcs[b].first == arcs[b].second)
          continue;
        const bool oracle_same =
            (uf_find(edge_of_arc[a]) == uf_find(edge_of_arc[b]));
        bcc_ok = oracle_same == (res.bcc_of_edge[a] == res.bcc_of_edge[b]);
      }
    }
    ++checks;
    fails += !bcc_ok;
  }
  std::cout << "bridgekeepers: self-fuzz: " << checks << " checks, " << fails
            << " fails\n";
  return int(fails);
}

inline int run_bridgekeepers() noexcept {
  fact_log_t log{"bridgekeepers"};
  const auto &rows = bridgekeepers_rows();
  traversal_result_t<> g = make_basic_forest(rows);
  log.eq("ten islands ride twenty-eight directed arc slots",
         uintlen_t(g.node_count() * 100 + g.edge_count()), uintlen_t(1028));
  log.note(g.is_undirected_graph(),
           "the span table is a true symmetric CSR (every arc mirrored once)");
  std::vector<uintlen_t> bridge_arcs = opt_ns::calculate_bridges(g);
  log.eq("the bridge face answers four arcs (two spans, both directions)",
         bridge_arcs.size(), uintlen_t(4));
  log.eq("the bridge arcs are exactly 6, 7, 20 and 21 (C-D and G-H)",
         uintlen_t(bridge_arcs[0] * 1000000 + bridge_arcs[1] * 10000 +
                   bridge_arcs[2] * 100 + bridge_arcs[3]),
         uintlen_t(6072021));
  uintlen_t bridge_events{};
  std::vector<uintlen_t> bridge_stream{};
  uintlen_t artic_events{};
  std::vector<uintlen_t> artic_stream{};
  auto res = opt_ns::calculate_biconnectivity_events(
      g,
      [&](uintlen_t e) noexcept {
        ++bridge_events;
        bridge_stream.push_back(e);
      },
      [&](uintlen_t v) noexcept {
        ++artic_events;
        artic_stream.push_back(v);
      });
  log.eq("the bridge event streams four arcs", bridge_events, uintlen_t(4));
  bool stream_sorted = true;
  for (uintlen_t i{}; i < bridge_stream.size(); ++i)
    stream_sorted = stream_sorted &&
                    bridge_stream[i] == std::vector<uintlen_t>{6, 7, 20, 21}[i];
  log.note(stream_sorted,
           "the bridge stream fires 6, 7, 20, 21 in ascending id order");
  log.eq("the articulation event streams four islands", artic_events,
         uintlen_t(4));
  log.note(artic_stream == std::vector<uintlen_t>{2, 3, 6, 7},
           "the articulation stream fires C, D, G, H in ascending id order");
  uintlen_t artic_mask{};
  for (uintlen_t u{}; u < 10; ++u)
    artic_mask |= uintlen_t(!!res.is_articulation[u]) << u;
  log.eq("the keeper islands (articulation points) are C, D, G, H", artic_mask,
         uintlen_t(4 + 8 + 64 + 128));
  log.note(!res.is_articulation[0] && !res.is_articulation[1] &&
               !res.is_articulation[4] && !res.is_articulation[5] &&
               !res.is_articulation[8] && !res.is_articulation[9],
           "leaf and inner keep islands never become articulation points");
  log.eq("the archipelago parts into five biconnected pieces", res.bcc_count,
         uintlen_t(5));
  std::vector<uintlen_t> bcc_sizes(res.bcc_count, 0);
  for (uintlen_t a{}; a < res.bcc_of_edge.size(); ++a)
    if (res.bcc_of_edge[a] != uintlen_t(-1))
      ++bcc_sizes[res.bcc_of_edge[a]];
  uintlen_t two_slot_pieces{};
  uintlen_t six_slot_pieces{};
  uintlen_t twelve_slot_pieces{};
  for (uintlen_t sz : bcc_sizes) {
    two_slot_pieces += (sz == 2);
    six_slot_pieces += (sz == 6);
    twelve_slot_pieces += (sz == 12);
  }
  log.eq("the pieces carry 2, 6, 6, 2, 12 arc slots (two bridges, two "
         "hamlets, one keep)",
         uintlen_t(two_slot_pieces * 100 + six_slot_pieces * 10 +
                   twelve_slot_pieces),
         uintlen_t(221));
  log.note(res.bcc_of_edge[6] == res.bcc_of_edge[7] &&
               res.bcc_of_edge[20] == res.bcc_of_edge[21],
           "both halves of a bridge share one piece (the twin-mirror rule)");
  log.eq("a bridge is a two-slot piece of its own",
         bcc_sizes[res.bcc_of_edge[6]], uintlen_t(2));
  log.eq("the keep piece carries all twelve keep arcs",
         bcc_sizes[res.bcc_of_edge[8]], uintlen_t(12));
  log.note(res.bcc_of_edge[8] == res.bcc_of_edge[19],
           "arcs D-E and F-G sit in the same keep piece");
  log.note(res.bcc_of_edge[0] != res.bcc_of_edge[22],
           "the west hamlet piece and the east hamlet piece are distinct");
  uintlen_t core_events{};
  uintlen_t core_three_events{};
  std::vector<uintlen_t> core =
      opt_ns::calculate_k_cores_events(g, [&](uintlen_t, uintlen_t k) noexcept {
        ++core_events;
        core_three_events += (k == 3);
      });
  uintlen_t core_twos{};
  uintlen_t core_threes{};
  uintlen_t keeper_sum{};
  for (uintlen_t u{}; u < 10; ++u) {
    core_twos += (core[u] == 2);
    core_threes += (core[u] == 3);
    keeper_sum += (core[u] == 3) * u;
  }
  log.eq("no island peels at k=0 or k=1 (the sea has no loners)",
         uintlen_t(std::ranges::count_if(
             core, [](uintlen_t k) noexcept { return k <= 1; })),
         uintlen_t(0));
  log.eq("six islands peel at core 2 (both hamlets and their keepers C, H)",
         core_twos, uintlen_t(6));
  log.eq("four islands hold at core 3: the keep D, E, F, G", core_threes,
         uintlen_t(4));
  log.eq("the core-3 islands are exactly D, E, F, G (ids 3+4+5+6)", keeper_sum,
         uintlen_t(18));
  log.eq("the k-core events fire ten (island, core) pairs", core_events,
         uintlen_t(10));
  log.eq("the k=3 events are exactly the four keep islands", core_three_events,
         uintlen_t(4));
  log.eq("the degeneracy of the sea is 3",
         uintlen_t(*std::ranges::max_element(core)), uintlen_t(3));
  std::vector<uintlen_t> off = bridgekeepers_arc_offsets(rows);
  std::vector<uint8_t> no_arc(g.edge_count(), 0);
  std::vector<uint8_t> no_node(10, 0);
  std::vector<uint8_t> dead_arc(g.edge_count(), 0);
  dead_arc[6] = dead_arc[7] = 1;
  log.eq("one rope span down splits the sea into two fleets",
         bridgekeepers_components(rows, off, dead_arc, no_node), uintlen_t(2));
  dead_arc[20] = dead_arc[21] = 1;
  log.eq("both rope spans down strand three fleets",
         bridgekeepers_components(rows, off, dead_arc, no_node), uintlen_t(3));
  bool single_keeper_splits = true;
  bool soft_islands_never_split = true;
  for (uintlen_t w{}; w < 10; ++w) {
    std::vector<uint8_t> dead_node(10, 0);
    dead_node[w] = 1;
    const uintlen_t after =
        bridgekeepers_components(rows, off, no_arc, dead_node);
    single_keeper_splits =
        single_keeper_splits && (!res.is_articulation[w] || after == 2);
    soft_islands_never_split =
        soft_islands_never_split && (res.is_articulation[w] || after == 1);
  }
  log.note(single_keeper_splits,
           "evacuating any single keeper island splits the sea in two");
  log.note(soft_islands_never_split,
           "evacuating any soft island leaves one connected fleet");
  uintlen_t keepers{};
  uintlen_t keeper_arcs{};
  for (uintlen_t u{}; u < 10; ++u)
    if (core[u] == 3) {
      ++keepers;
      for (uintlen_t v : rows[u])
        keeper_arcs += (core[v] == 3);
    }
  log.eq("the core-3 survivors are the four keep islands", keepers,
         uintlen_t(4));
  log.eq("the survivors still hold all twelve mutual keep arcs", keeper_arcs,
         uintlen_t(12));
  int fuzz_fails = run_bridgekeepers_fuzz();
  std::cout << "bridgekeepers: " << log.total << " facts, " << log.failed
            << " failed\n";
  return log.failed + fuzz_fails;
}

inline void bridgekeepers_draw_sea(screen_t &scr, uintlen_t mode,
                                   uintlen_t level,
                                   const std::vector<uint8_t> &mark) noexcept {
  const std::array<cell_t, 10> pos{cell_t{5, 6},  cell_t{11, 6}, cell_t{8, 16},
                                   cell_t{8, 30}, cell_t{5, 38}, cell_t{11, 38},
                                   cell_t{8, 48}, cell_t{8, 62}, cell_t{5, 70},
                                   cell_t{11, 70}};
  const auto &names = bridgekeepers_names();
  scr.draw_route({{6, 6}, {10, 6}}, '|');
  scr.draw_route({{5, 7}, {5, 16}, {7, 16}}, 'v');
  scr.draw_route({{11, 7}, {11, 16}, {9, 16}}, '^');
  scr.draw_route({{8, 17}, {8, 29}}, '>');
  scr.draw_route({{7, 30}, {5, 30}, {5, 37}}, '>');
  scr.draw_route({{9, 30}, {11, 30}, {11, 37}}, '>');
  scr.draw_route({{6, 38}, {10, 38}}, '|');
  scr.draw_route({{8, 31}, {8, 47}}, '>');
  scr.draw_route({{5, 39}, {5, 48}, {7, 48}}, 'v');
  scr.draw_route({{11, 39}, {11, 48}, {9, 48}}, '^');
  scr.draw_route({{8, 49}, {8, 61}}, '>');
  scr.draw_route({{7, 62}, {5, 62}, {5, 69}}, '>');
  scr.draw_route({{9, 62}, {11, 62}, {11, 69}}, '>');
  scr.draw_route({{6, 70}, {10, 70}}, '|');
  if (mode == 1) {
    for (uintlen_t c = 18; c <= 28; ++c)
      scr.stamp(8, c, '=');
    for (uintlen_t c = 50; c <= 60; ++c)
      scr.stamp(8, c, '=');
    scr.stamp(8, 23, 'B');
    scr.stamp(8, 55, 'B');
  }
  const uintlen_t core_hold[10] = {2, 2, 2, 3, 3, 3, 3, 2, 2, 2};
  for (uintlen_t u{}; u < 10; ++u) {
    std::string label(1, names[u]);
    if (mark[u]) {
      label = std::string("[") + names[u] + "]";
      if (mode == 2)
        label = std::string(1, '*') + names[u] + "*";
    }
    uintlen_t col = pos[u].c;
    if (label.size() == 3)
      col = pos[u].c ? pos[u].c - 1 : pos[u].c;
    scr.node_label(pos[u].r, col, label);
    if (mode == 3 && core_hold[u] <= level && level <= 2)
      scr.stamp(pos[u].r - 1, pos[u].c, '~');
  }
}

inline void tui_bridgekeepers_frame(uintlen_t frame,
                                    std::string &out) noexcept {
  frame %= 12;
  screen_t scr{};
  static const std::array<std::string, 12> story{
      "the Ten-Span Sea: ten islands, fourteen rope spans, one storm rising",
      "the storm makes landfall - the keeper must triage the whole sea",
      "SPAN SCAN: a span is a bridge iff burning it strands a fleet",
      "only two spans are bridges: the C-D mooring and the G-H mooring",
      "ISLAND SCAN: four islands hold the sea together (touch 2+ pieces)",
      "keep islands C, D, G, H - burn any one and the sea comes apart",
      "PIECES: five biconnected blocks - two hamlets, two bridges, one keep",
      "THE PEEL k=2: both hamlets and keepers C, H wash away first",
      "THE PEEL k=3: only the keep D-E-F-G holds the storm - core 3",
      "CUT TRIAGE: one keeper island down = two fleets, both spans = three",
      "the morning count: 2 bridges, 4 keepers, 5 pieces, degeneracy 3",
      "the keep never fell - triage complete, all facts pinned"};
  frame_border(scr, "B R I D G E K E E P E R S -- the Ten-Span Sea triage",
               story[frame]);
  std::vector<uint8_t> mark(10, 0);
  uintlen_t mode{};
  uintlen_t level{};
  if (frame == 2) {
    mode = 1;
  } else if (frame == 3) {
    mode = 1;
    mark[2] = mark[3] = mark[6] = mark[7] = 1;
  } else if (frame == 4 || frame == 5) {
    mode = 2;
    mark[2] = mark[3] = mark[6] = mark[7] = 1;
  } else if (frame == 7) {
    mode = 3;
    level = 2;
  } else if (frame == 8) {
    mode = 3;
    level = 3;
    mark[3] = mark[4] = mark[5] = mark[6] = 1;
  } else if (frame == 9) {
    mode = 1;
    mark[2] = mark[3] = mark[6] = mark[7] = 1;
  } else if (frame == 10) {
    mark[3] = mark[4] = mark[5] = mark[6] = 1;
  }
  bridgekeepers_draw_sea(scr, mode, level, mark);
  if (frame == 0) {
    frame_status(scr, 20,
                 "spans: A-B A-C B-C C-D D-E D-F D-G E-F E-G F-G G-H H-I H-J "
                 "I-J (x2 arcs)");
    frame_status(scr, 21,
                 "triage faces: bridges / articulation / pieces / "
                 "k-cores -- one Tarjan sweep");
    frame_status(scr, 22,
                 "keys: [] = flagged this frame, B = bridge span, ~ "
                 "= peeled island");
  } else if (frame <= 5) {
    frame_status(scr, 20,
                 "algorithm: opt/biconnect.hpp -- "
                 "calculate_bridges + calculate_articulation_points");
    frame_status(scr, 21,
                 "bridge arcs 6,7,20,21 | keeper islands 2,3,6,7 (C,D,G,H)");
    frame_status(scr, 22,
                 "the events face streams bridge arcs then keeper "
                 "islands, ascending ids");
  } else if (frame == 6) {
    frame_status(scr, 20,
                 "the five pieces: {A,B,C} {C-D} {D,E,F,G} {G-H} "
                 "{H,I,J}");
    frame_status(scr, 21,
                 "piece sizes in arc slots: 6, 2, 12, 2, 6 -- the "
                 "keep is the big block");
    frame_status(scr, 22,
                 "a keeper island touches two or more pieces by "
                 "construction");
  } else if (frame == 7 || frame == 8) {
    frame_status(scr, 20,
                 "k-core peel via calculate_k_cores_events: level k "
                 "removes deg<=k islands");
    frame_status(scr, 21,
                 frame == 7
                     ? "k=2: A,B,C,H,I,J peel (the hamlets were only 2-strong)"
                     : "k=3: only D,E,F,G survive -- the 3-core IS the keep");
    frame_status(scr, 22,
                 "core numbers: A B C H I J = 2, D E F G = 3, "
                 "degeneracy 3");
  } else {
    frame_status(scr, 20,
                 "cuts: one keeper down = 2 fleets, one span down = 2 "
                 "fleets, both spans = 3");
    frame_status(scr, 21,
                 "12 mutual arcs survive inside the core-3 keep "
                 "(all of D-E D-F D-G E-F E-G F-G twice)");
    frame_status(scr, 22,
                 "the morning ledger: 10 islands, 28 arc slots, "
                 "2 bridges, 4 keepers");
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
inline int
run_test_graph_users_tui_comp_agent_a_usage_bridgekeepers(int argc,
                                                          char **argv) {
  (void)argc;
  (void)argv;
  return run_bridgekeepers();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_TUICOMP_usage_bridgekeepers_FILE_
