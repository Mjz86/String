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
// usage_backbone.hpp -- regional network backbone audit: the single
// points of failure of a 9-router topology (bridges + articulation
// points). First-time-user UX test of mjz::graph_ns: symmetric CSR build
// + the biconnectivity layer ( calculate_biconnectivity /
// calculate_bridges / calculate_articulation_points / the
// calculate_biconnectivity_events callback ride ), pinned against facts
// derived BY HAND from the map below and verified against removal
// oracles written from scratch: cut each link instance / remove each
// router, count components with my own BFS (no library code in the
// oracles).
//
// ---- the backbone map (hand-derived facts first, then the code) -----
//
//  links ( undirected = both directions in the rows ):
//    ring  : core-a--core-b, core-b--core-c, core-c--core-d,
//            core-d--core-a            ( the 4-router core ring )
//    pair  : core-b==agg-1             ( TWO parallel links -- the
//                                         redundancy; each direction is
//                                         listed TWICE in both rows )
//    tail  : agg-1--dist-1             ( single link into the tail )
//    ring2 : dist-1--leaf-a, dist-1--leaf-b, leaf-a--leaf-b
//                                   ( a small cycle -- a mini ring )
//    leaf  : core-a--metro-edge   ( degree-1 leaf on the core )
//
//  arc ids ( the CSR builder copies the rows verbatim, row-major ):
//    row core-a(0) :  0->core-b   1->core-d   2->metro-edge
//    row core-b(1) :  3->core-a   4->core-c   5->agg-1   6->agg-1
//    row core-c(2) :  7->core-b   8->core-d
//    row core-d(3) :  9->core-c  10->core-a
//    row agg-1(4)  : 11->core-b  12->core-b  13->dist-1
//    row dist-1(5) : 14->agg-1   15->leaf-a  16->leaf-b
//    row leaf-a(6) : 17->dist-1   18->leaf-b
//    row leaf-b(7) : 19->dist-1   20->leaf-a
//    row metro(8)  : 21->core-a
//
//  HAND-DERIVED, BRIDGE 1: agg-1--dist-1 (arcs 13, 14) -- the ONLY path
//    from the tail ring {dist-1, leaf-a, leaf-b} to the rest; cutting it
//    strands those 3 routers. The tail ring's own links are each on the
//    dist-1/leaf-a/leaf-b cycle, and the core ring links are on the core
//    cycle -- never bridges. The parallel pair core-b==agg-1 is two
//    instances, so cutting one leaves the other -- never a bridge.
//  HAND-DERIVED, BRIDGE 2: core-a--metro-edge (arcs 2, 21) -- metro-edge
//    is degree-1, its single link is a bridge by definition.
//  HAND-DERIVED, ARTICULATION 1: core-b (1) -- removing it leaves the
//    ring-minus-core-b side {core-a, core-c, core-d, metro-edge} and the
//    tail side {agg-1, dist-1, leaf-a, leaf-b}: 2 components.
//  HAND-DERIVED, ARTICULATION 2: dist-1 (5) -- removing it strands the
//    pair {leaf-a, leaf-b} ( leaf-a--leaf-b keeps them together ).
//  Same argument: core-a (0) ( strands metro-edge ) and agg-1 (4)
//    ( strands the whole tail ring ) are articulation points too;
//    core-c, core-d, leaf-a, leaf-b, metro-edge are NOT.
//  PINNED TOTALS: 2 bridge links ( arcs {2, 13, 14, 21} ),
//    4 articulation points {core-a, core-b, agg-1, dist-1} = {0,1,4,5},
//    and 5 biconnected pieces: core ring | parallel pair | bridge |
//    tail ring | leaf bridge.
#ifndef MJZ_GRAPH_USERS_USAGE_BACKBONE_FILE_
#define MJZ_GRAPH_USERS_USAGE_BACKBONE_FILE_

#include "../../csr.hpp"
#include "../../opt/biconnect.hpp"

namespace backbone_audit_ns {
using namespace mjz;                   // the scalars (uintlen_t, version_t)
using namespace mjz::graph_ns;         // the graph family
using namespace mjz::graph_ns::opt_ns; // the biconnectivity faces

// ---- the backbone: 9 routers, 11 undirected links -------------------------
enum router_t : uintlen_t {
  core_a = 0,     // 0 : core ring
  core_b = 1,     // 1 : core ring, hub of the dual-homed agg router
  core_c = 2,     // 2 : core ring
  core_d = 3,     // 3 : core ring
  agg_1 = 4,      // 4 : aggregation, TWO parallel links up to core_b
  dist_1 = 5,     // 5 : distribution, one single bridge up to agg_1
  leaf_a = 6,     // 6 : access ring (with dist_1 and leaf_b)
  leaf_b = 7,     // 7 : access ring
  metro_edge = 8, // 8 : degree-1 leaf hanging off core_a
  router_count
};

inline const char *router_name(uintlen_t r) {
  static const char *const names[router_count] = {
      "core-a", "core-b", "core-c", "core-d",    "agg-1",
      "dist-1", "leaf-a", "leaf-b", "metro-edge"};
  return r < router_count ? names[r] : "?";
}

// an undirected link = the partner in BOTH endpoint rows (the redundant
// pair core_b<->agg_1 lands twice in both rows -- two independent
// instances of the same link).
inline std::vector<std::vector<uintlen_t>> backbone_rows() {
  std::vector<std::vector<uintlen_t>> rows(router_count);
  rows[core_a] = {core_b, core_d, metro_edge};
  rows[core_b] = {core_a, core_c, agg_1, agg_1}; // agg_1 twice: redundancy
  rows[core_c] = {core_b, core_d};
  rows[core_d] = {core_c, core_a};
  rows[agg_1] = {core_b, core_b, dist_1}; // the other half of the pair
  rows[dist_1] = {agg_1, leaf_a, leaf_b};
  rows[leaf_a] = {dist_1, leaf_b};
  rows[leaf_b] = {dist_1, leaf_a};
  rows[metro_edge] = {core_a};
  return rows;
}

// ---- my oracles (plain C++: no library types, no library calls) ----------
// one undirected link INSTANCE = one row slot in each endpoint's row.
struct link_t {
  uintlen_t u, slot_u;      // the smaller endpoint and its row slot
  uintlen_t v, slot_v;      // the larger endpoint and its row slot
  uintlen_t arc_uv, arc_vu; // the CSR arc ids of both directions
};

// pair up the two directions: the k-th "v" slot in row u belongs with
// the k-th "u" slot in row v (each parallel instance gets its own twin,
// so the redundant pair can be cut ONE instance at a time).
inline std::vector<link_t>
pair_links(const std::vector<std::vector<uintlen_t>> &rows) {
  std::vector<link_t> links{};
  std::vector<uintlen_t> begin(rows.size() + 1, 0);
  for (size_t u = 0; u < rows.size(); ++u)
    begin[u + 1] = begin[u] + uintlen_t(rows[u].size());
  for (uintlen_t u = 0; u < rows.size(); ++u)
    for (uintlen_t i = 0; i < rows[u].size(); ++i) {
      const uintlen_t v = rows[u][i];
      if (v <= u)
        continue;      // each instance is listed from its smaller endpoint
      uintlen_t k = 0; // which occurrence of v in row u this slot is
      for (uintlen_t p = 0; p < i; ++p)
        if (rows[u][p] == v)
          ++k;
      uintlen_t j = uintlen_t(-1); // the k-th occurrence of u in row v
      uintlen_t seen = 0;
      for (uintlen_t p = 0; p < rows[v].size(); ++p)
        if (rows[v][p] == u) {
          if (seen == k) {
            j = p;
            break;
          }
          ++seen;
        }
      links.push_back(link_t{u, i, v, j, begin[u] + i, begin[v] + j});
    }
  return links;
}

// count connected components of the undirected rows-graph with my own
// BFS: one router optionally removed (vis[x]=1 up front), one link
// instance optionally cut (skip exactly its two slots).
inline uintlen_t
components_with(const std::vector<std::vector<uintlen_t>> &rows,
                uintlen_t removed_router = uintlen_t(-1),
                const link_t *cut_link = nullptr) {
  const uintlen_t n = uintlen_t(rows.size());
  std::vector<uint8_t> vis(n, 0);
  if (removed_router != uintlen_t(-1))
    vis[removed_router] = 1;
  uintlen_t comps = 0;
  std::vector<uintlen_t> work{};
  for (uintlen_t s = 0; s < n; ++s) {
    if (vis[s])
      continue;
    ++comps;
    vis[s] = 1;
    work.push_back(s);
    while (!work.empty()) {
      const uintlen_t u = work.back();
      work.pop_back();
      for (uintlen_t k = 0; k < rows[u].size(); ++k) {
        if (cut_link && ((u == cut_link->u && k == cut_link->slot_u) ||
                         (u == cut_link->v && k == cut_link->slot_v)))
          continue; // this one link instance is cut
        const uintlen_t w = rows[u][k];
        if (!vis[w]) {
          vis[w] = 1;
          work.push_back(w);
        }
      }
    }
  }
  return comps;
}

// indices of the set flags, ascending by construction
inline std::vector<uintlen_t> flagged(const std::vector<char> &mask) {
  std::vector<uintlen_t> out{};
  for (uintlen_t i = 0; i < mask.size(); ++i)
    if (mask[i])
      out.push_back(i);
  return out;
}
} // namespace backbone_audit_ns

// ---- main-like entry: 0 iff every pinned fact passes ----------------------
inline int run_backbone() {
  using namespace backbone_audit_ns;
  int failures = 0;
  int checks = 0;
  const auto expect = [&](bool ok, const char *what) {
    std::cout << (ok ? "  [PASS] " : "  [FAIL] ") << what << '\n';
    ++checks;
    if (!ok)
      ++failures;
  };
  std::cout << "=== regional backbone audit: bridges + articulation points "
               "===\n";

  // -- build the symmetric CSR (undirected = both directions in rows)
  const auto rows = backbone_rows();
  const auto net = make_basic_forest(rows); // NAMED: views below capture it
  const uintlen_t n = net.node_count(), m = net.edge_count();
  expect(n == router_count && m == 22 && net.is_graph(),
         "CSR built: 9 routers, 22 arcs (11 links x both directions), "
         "is_graph()");

  // the row views capture the CSR -- iterating a named forest's view is
  // the safe pattern (never a temporary's .range()).
  auto arcs = net.edge_range();
  bool verbatim = true;
  uintlen_t arc_id = 0;
  for (uintlen_t u = 0; u < n; ++u) {
    uintlen_t slot = 0;
    for (auto e : arcs[u]) {
      verbatim =
          verbatim && e.index == arc_id && e.from == u && e.to == rows[u][slot];
      ++arc_id;
      ++slot;
    }
  }
  expect(verbatim && arc_id == 22,
         "edge_range() walk: arcs 0..21 row-major, from/to copied verbatim "
         "(the arc-id table above is real)");

  // -- pair the 22 arcs into 11 link instances (the redundancy = 2 of them)
  const auto links = pair_links(rows);
  std::vector<char> covered(m, 0);
  bool pairing_ok = links.size() == 11;
  for (const link_t &l : links) {
    pairing_ok =
        pairing_ok && l.slot_v != uintlen_t(-1) && l.arc_uv < m && l.arc_vu < m;
    if (l.arc_uv < m && l.arc_vu < m) {
      covered[l.arc_uv] = 1;
      covered[l.arc_vu] = 1;
    }
  }
  for (char c : covered)
    pairing_ok = pairing_ok && c != 0;
  uintlen_t pair_instances = 0;
  for (const link_t &l : links)
    if (l.u == core_b && l.v == agg_1)
      ++pair_instances;
  expect(pairing_ok && pair_instances == 2,
         "oracle pairing: 11 link instances cover all 22 arcs exactly once "
         "(redundant pair = 2 independent instances)");

  // -- my removal oracles: base connectivity, bridge links, cut routers
  const uintlen_t base_comps = components_with(rows);
  expect(base_comps == 1,
         "oracle baseline: the backbone is ONE component (my own BFS)");

  std::vector<uintlen_t> oracle_bridge_arcs{}, oracle_bridge_codes{};
  for (const link_t &l : links)
    if (components_with(rows, uintlen_t(-1), &l) > base_comps) {
      oracle_bridge_arcs.push_back(l.arc_uv);
      oracle_bridge_arcs.push_back(l.arc_vu);
      oracle_bridge_codes.push_back(l.u * 1000 + l.v);
    }
  std::sort(oracle_bridge_arcs.begin(), oracle_bridge_arcs.end());
  std::sort(oracle_bridge_codes.begin(), oracle_bridge_codes.end());
  expect(oracle_bridge_codes ==
             std::vector<uintlen_t>{core_a * 1000 + metro_edge,
                                    agg_1 * 1000 + dist_1},
         "oracle: cutting exactly 2 links splits the network -- "
         "agg-1--dist-1 and core-a--metro-edge (the other 9 never do)");

  std::vector<uintlen_t> oracle_arts{};
  for (uintlen_t x = 0; x < n; ++x)
    if (components_with(rows, x) > base_comps)
      oracle_arts.push_back(x);
  expect(oracle_arts == std::vector<uintlen_t>{core_a, core_b, agg_1, dist_1},
         "oracle: removing exactly {core-a, core-b, agg-1, dist-1} splits "
         "the network (the other 5 routers never do)");

  // -- the library answers ( plain faces )
  const auto bi = calculate_biconnectivity<version_t{}>(net);
  const auto bridge_arcs = calculate_bridges<version_t{}>(net);
  const auto art_mask = calculate_articulation_points<version_t{}>(net);

  // bridges: the two hand-derived ones, then totals, then vs the oracle
  const bool b45 = bi.is_bridge_edge[13] && bi.is_bridge_edge[14] &&
                   std::find(bridge_arcs.begin(), bridge_arcs.end(),
                             uintlen_t(13)) != bridge_arcs.end() &&
                   std::find(bridge_arcs.begin(), bridge_arcs.end(),
                             uintlen_t(14)) != bridge_arcs.end();
  expect(b45, "[hand] bridge agg-1--dist-1 = arcs 13, 14 flagged (the only "
              "path into the tail ring {dist-1, leaf-a, leaf-b})");
  const bool b08 = bi.is_bridge_edge[2] && bi.is_bridge_edge[21] &&
                   std::find(bridge_arcs.begin(), bridge_arcs.end(),
                             uintlen_t(2)) != bridge_arcs.end() &&
                   std::find(bridge_arcs.begin(), bridge_arcs.end(),
                             uintlen_t(21)) != bridge_arcs.end();
  expect(b08, "[hand] bridge core-a--metro-edge = arcs 2, 21 flagged "
              "(metro-edge is degree-1)");
  expect(bridge_arcs == std::vector<uintlen_t>{2, 13, 14, 21},
         "[hand] totals: calculate_bridges == {2, 13, 14, 21} -- 2 bridge "
         "links, 4 bridge arcs, ascending");

  std::vector<uintlen_t> lib_bridge_arcs{};
  for (uintlen_t e = 0; e < m; ++e)
    if (bi.is_bridge_edge[e])
      lib_bridge_arcs.push_back(e);
  expect(lib_bridge_arcs == oracle_bridge_arcs,
         "library bridge arcs == oracle bridge arcs (arc for arc)");

  // articulation: the two hand-derived ones, totals, non-points, oracle
  const bool a1 = bi.is_articulation[core_b] && art_mask[core_b];
  expect(a1, "[hand] articulation core-b = router 1 (cutting it splits the "
             "ring side {core-a, core-c, core-d, metro-edge} from the tail "
             "side {agg-1, dist-1, leaf-a, leaf-b})");
  const bool a5 = bi.is_articulation[dist_1] && art_mask[dist_1];
  expect(a5, "[hand] articulation dist-1 = router 5 (cutting it strands the "
             "pair {leaf-a, leaf-b})");
  expect(flagged(art_mask) ==
                 std::vector<uintlen_t>{core_a, core_b, agg_1, dist_1} &&
             flagged(bi.is_articulation) ==
                 std::vector<uintlen_t>{core_a, core_b, agg_1, dist_1},
         "[hand] totals: articulation set == {core-a, core-b, agg-1, "
         "dist-1} (4 routers, both faces)");
  expect(!art_mask[core_c] && !art_mask[core_d] && !art_mask[leaf_a] &&
             !art_mask[leaf_b] && !art_mask[metro_edge],
         "core-c, core-d, leaf-a, leaf-b, metro-edge are NOT articulation "
         "points");
  expect(flagged(art_mask) == oracle_arts,
         "library articulation == oracle articulation (router for router)");

  // -- the events ride: on_bridge_edge / on_articulation_node callbacks
  std::vector<uintlen_t> ev_bridge_arcs{}, ev_art_routers{};
  const auto bi_ev = calculate_biconnectivity_events<version_t{}>(
      net, [&](uintlen_t arc) noexcept { ev_bridge_arcs.push_back(arc); },
      [&](uintlen_t node) noexcept { ev_art_routers.push_back(node); });
  expect(ev_bridge_arcs == std::vector<uintlen_t>{2, 13, 14, 21},
         "events ride: on_bridge_edge fired arcs {2, 13, 14, 21} ascending");
  expect(ev_art_routers ==
             std::vector<uintlen_t>{core_a, core_b, agg_1, dist_1},
         "events ride: on_articulation_node fired routers {0, 1, 4, 5} "
         "ascending");
  expect(bi_ev.is_bridge_edge == bi.is_bridge_edge &&
             bi_ev.is_articulation == bi.is_articulation &&
             bi_ev.bcc_count == bi.bcc_count,
         "events result == plain-face result (same flags, same bcc_count)");

  // -- the biconnected pieces
  expect(bi.bcc_count == 5,
         "[hand] bcc_count == 5 (core ring | parallel pair | bridge | tail "
         "ring | leaf bridge)");
  bool bcc_ok = true;
  for (const link_t &l : links)
    bcc_ok = bcc_ok && bi.bcc_of_edge[l.arc_uv] == bi.bcc_of_edge[l.arc_vu] &&
             bi.bcc_of_edge[l.arc_uv] != uintlen_t(-1);
  expect(bcc_ok, "both directions of every link share one bcc id (11/11, "
                 "none unassigned)");

  // -- findings summary
  std::cout << "bridges         :";
  for (const auto &l : links)
    if (std::find(oracle_bridge_codes.begin(), oracle_bridge_codes.end(),
                  l.u * 1000 + l.v) != oracle_bridge_codes.end())
      std::cout << ' ' << router_name(l.u) << "--" << router_name(l.v);
  std::cout << "\narticulation    :";
  for (uintlen_t x : oracle_arts)
    std::cout << ' ' << router_name(x);
  std::cout << "  (single points of failure: " << oracle_arts.size()
            << " routers, " << oracle_bridge_codes.size() << " links)\n";

  if (failures)
    std::cout << "backbone audit: " << failures << " of " << checks
              << " facts FAILED\n";
  else
    std::cout << "backbone audit: all " << checks << " facts [PASS]\n";
  return failures;
}

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_usage_backbone(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return run_backbone();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GRAPH_USERS_USAGE_BACKBONE_FILE_
