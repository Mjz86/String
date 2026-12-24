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
// UX usage exercise for mjz_lib/graph/toposort.hpp + mjz_lib/graph/scc.hpp
// Written by a first-time user who only read the two headers (and the
// csr.hpp/base.hpp they include). True-relative includes, no -I flags.
#ifndef MJZ_UX_ORDERING_USAGE_FILE_
#define MJZ_UX_ORDERING_USAGE_FILE_

#include "../../../scc.hpp"
#include "../../../toposort.hpp"

namespace ux_ordering_ns {
using namespace mjz::graph_ns;

// The version_t template parameter has no default on the algorithm faces,
// so every call needs an explicit value. version_t{} is the only spelling a
// header-only reader can find (used as default NTTP in base.hpp/csr.hpp).
inline constexpr version_t ux_v{};

using graph_t = traversal_result_t<ux_v>;

struct ux_stat_t {
  unsigned p{}, f{};
  void check(bool ok, const char *what) {
    unsigned n = p + f + 1u;
    if (ok) {
      ++p;
      printf("[PASS] check %u: %s\n", n, what);
    } else {
      ++f;
      printf("[FAIL] check %u: %s\n", n, what);
    }
  }
};

// rows-of-targets builder the headers' CSR (basic_forest_t) is built from.
inline graph_t build(const std::vector<std::vector<uintlen_t>> &rows) {
  return make_basic_forest<ux_v>(rows);
}

inline std::vector<std::vector<uintlen_t>> rows_of(const graph_t &g) {
  std::vector<std::vector<uintlen_t>> out{};
  for (auto &&row : g.range())
    out.emplace_back(row.begin(), row.end());
  return out;
}

// order-insensitive row comparison (partition equality)
inline std::vector<std::vector<uintlen_t>>
canon_rows(std::vector<std::vector<uintlen_t>> rs) {
  for (auto &r : rs)
    std::ranges::sort(r);
  std::ranges::sort(rs);
  return rs;
}

inline auto all_inv(size_t n) {
  return std::vector<uintlen_t>(n, uintlen_t(-1));
}

// ---------------- scc.hpp faces ----------------
inline void scc_faces(ux_stat_t &st) {
  auto G1 =
      build({{1u, 2u}, {3u}, {3u}, {4u}, {}}); // DAG 0->{1,2},1->3,2->3,3->4
  auto G2 = build({{1u}, {2u}, {0u, 3u}, {}}); // cycle 0-1-2 plus tail 3
  auto G3 = build({});                         // empty graph
  auto G4 = build({{}});                       // lone node
  auto G6 = build({{1u, 1u}, {2u}, {}});       // duplicate edges 0->1 x2

  // face: calculate_strongly_connected_components
  {
    auto s1 = calculate_strongly_connected_components<ux_v>(G1);
    st.check(canon_rows(rows_of(s1)) ==
                 canon_rows({{0u}, {1u}, {2u}, {3u}, {4u}}),
             "scc: DAG G1 -> five singleton sccs");
    auto s2 = calculate_strongly_connected_components<ux_v>(G2);
    st.check(canon_rows(rows_of(s2)) == canon_rows({{0u, 1u, 2u}, {3u}}),
             "scc: cyclic G2 -> sccs {0,1,2} and {3}");
    auto s3 = calculate_strongly_connected_components<ux_v>(G3);
    st.check(s3.node_count() == 0 && s3.edge_count() == 0,
             "scc: empty graph -> 0 sccs");
    auto s4 = calculate_strongly_connected_components<ux_v>(G4);
    st.check(rows_of(s4) == std::vector<std::vector<uintlen_t>>{{0u}},
             "scc: lone node -> one scc {0}");
  }

  // face: calculate_strongly_connected_components_with_index
  {
    auto [sccs, idx] =
        calculate_strongly_connected_components_with_index<ux_v>(G2);
    st.check(idx == std::vector<uintlen_t>{1u, 1u, 1u, 0u},
             "scc_with_index: G2 node->scc map = [1,1,1,0]");
  }

  // face: calculate_strongly_connected_components_with_entry
  {
    auto se = calculate_strongly_connected_components_with_entry<ux_v>(
        uintlen_t(3), G2);
    st.check(canon_rows(rows_of(se)) == canon_rows({{0u, 1u, 2u}, {3u}}),
             "scc_with_entry(3): same partition as default entry 0");
  }

  // face: calculate_strongly_connected_components_with_order
  {
    auto s2 = calculate_strongly_connected_components<ux_v>(G2);
    auto so = calculate_strongly_connected_components_with_order<ux_v>(
        G2, std::views::iota(uintlen_t(0), uintlen_t(4)));
    st.check(rows_of(so) == rows_of(s2),
             "scc_with_order(iota 0..4): identical to default order");
  }

  // face: calculate_strongly_connected_components_with_order_get_scc_count
  {
    std::vector<uintlen_t> ret{};
    auto cnt =
        calculate_strongly_connected_components_with_order_get_scc_count<ux_v>(
            ret, G2, std::views::iota(uintlen_t(0), uintlen_t(4)));
    st.check(cnt == 2 && ret == std::vector<uintlen_t>{0u, 1u, 3u, 0u, 1u, 2u},
             "scc_get_scc_count: G2 packed [scc starts | members] = "
             "[0,1,3,0,1,2], count 2");
  }

  // face: calculate_strongly_connected_components_with_order_iota
  {
    std::vector<uintlen_t> ret{};
    auto iota_f = calculate_strongly_connected_components_with_order_iota<ux_v>(
        ret, G2, std::views::iota(uintlen_t(0), uintlen_t(4)));
    st.check(ret == std::vector<uintlen_t>{0u, 1u, 3u, 0u, 1u, 2u},
             "scc_iota: backing ret packed [0,1,3,0,1,2]");
    auto [eb, ee] = iota_f.edges_index.bounds();
    auto [nb, ne] = iota_f.nodes_index_index.bounds();
    st.check(eb == 0 && ee == 2 && nb == 2 && ne == 6,
             "scc_iota: iota bounds edges (0,2) members (2,6)");
  }

  // face: calculate_strongly_connected_components_analysis + scc_analysis_t
  {
    auto an = calculate_strongly_connected_components_analysis<ux_v>(G2);
    st.check(an.scc_indices_of_node == std::vector<uintlen_t>{1u, 1u, 1u, 0u},
             "analysis: G2 scc_indices_of_node [1,1,1,0]");
    st.check(an.scc_has_cycle == std::vector<bool>{false, true},
             "analysis: G2 scc_has_cycle [false,true]");
    st.check(
        an.dag_of_sccs.edges == std::vector<uintlen_t>{0u} &&
            an.dag_of_sccs.nodes_index == std::vector<uintlen_t>{0u, 0u},
        "analysis: G2 condensation dag edges [0] (scc1->scc0), starts [0,0]");
    st.check(an.partial_node_order(0) == 0 && an.partial_node_order(3) == 1,
             "analysis: partial_node_order cycle=0 tail=1");
    st.check(an.compare_fn()(0u, 3u) && !an.compare_fn()(3u, 0u),
             "analysis: compare_fn orders cycle nodes before tail");
    st.check(an.three_way_compare_order(0u, 3u) ==
                     std::partial_ordering::less &&
                 an.three_way_compare_order(3u, 3u) ==
                     std::partial_ordering::equivalent,
             "analysis: three_way_compare_order less/equivalent");

    auto an6 = calculate_strongly_connected_components_analysis<ux_v>(G6);
    st.check(an6.dag_of_sccs.edges == std::vector<uintlen_t>{0u, 1u, 1u},
             "analysis: G6 duplicate dag edges kept [0,1,1]");
    auto an6c = an6;
    an6c.canonicalize();
    st.check(an6c.dag_of_sccs.edges == std::vector<uintlen_t>{0u, 1u} &&
                 an6c.dag_of_sccs.nodes_index ==
                     std::vector<uintlen_t>{0u, 0u, 1u},
             "scc_analysis_t::canonicalize: dedup dag edges [0,1]");
  }

  // face: calculate_strongly_connected_components_canon_analysis
  {
    auto ca6 = calculate_strongly_connected_components_canon_analysis<ux_v>(G6);
    st.check(ca6.dag_of_sccs.edges == std::vector<uintlen_t>{0u, 1u},
             "canon_analysis: G6 canonical dag edges [0,1]");
  }

  // face: make_condensation_dag
  {
    auto cd = make_condensation_dag<ux_v>(G2);
    st.check(cd.dag_of_sccs.edges == std::vector<uintlen_t>{0u},
             "make_condensation_dag: G2 one dag edge");
  }
}

// ---------------- toposort.hpp faces ----------------
inline void topo_faces(ux_stat_t &st) {
  auto G1 = build({{1u, 2u}, {3u}, {3u}, {4u}, {}});
  auto G2 = build({{1u}, {2u}, {0u, 3u}, {}});
  auto G3 = build({});
  auto G4 = build({{}});

  // face: calculate_acyclic_graph_topological_sort_components
  {
    auto [o1, w1] =
        calculate_acyclic_graph_topological_sort_components<ux_v>(G1);
    st.check(o1 == std::vector<uintlen_t>{0u, 1u, 2u, 3u, 4u} && w1 == 4,
             "topo_components: G1 order [0,1,2,3,4], 4 waves");
    auto [o2, w2] =
        calculate_acyclic_graph_topological_sort_components<ux_v>(G2);
    st.check(o2 == all_inv(4) && w2 == 0,
             "topo_components: cyclic G2 all uintlen_t(-1), 0 waves");
    auto [o3, w3] =
        calculate_acyclic_graph_topological_sort_components<ux_v>(G3);
    st.check(o3.empty() && w3 == 0, "topo_components: empty graph, 0 waves");
    auto [o4, w4] =
        calculate_acyclic_graph_topological_sort_components<ux_v>(G4);
    st.check(o4 == std::vector<uintlen_t>{0u} && w4 == 1,
             "topo_components: lone node [0], 1 wave");
  }

  // face: calculate_acyclic_graph_sequenced_components (intlen_t)
  {
    auto [seq, waves] = calculate_acyclic_graph_sequenced_components<ux_v>(G1);
    st.check(seq == std::vector<intlen_t>{1, 2, 2, 3, 4, 0, 1, 2, 3, 4} &&
                 waves == 4,
             "acyclic_sequenced: G1 waves [1,2,2,3,4] + order tail [0..4]");
  }

  // face: calculate_acyclic_graph_topological_sort_sequenced_components
  // (uintlen_t)
  {
    auto [seq, waves] =
        calculate_acyclic_graph_topological_sort_sequenced_components<ux_v>(G1);
    st.check(
        seq == std::vector<uintlen_t>{1u, 2u, 2u, 3u, 4u, 0u, 1u, 2u, 3u, 4u} &&
            waves == 4,
        "topo_seq_components: G1 waves [1,2,2,3,4] + order tail");
  }

  // face: calculate_acyclic_graph_topological_sort_waves
  {
    auto w = calculate_acyclic_graph_topological_sort_waves<ux_v>(G1);
    st.check(w.nodes_index == std::vector<uintlen_t>{0u, 1u, 3u, 4u} &&
                 w.edges == std::vector<uintlen_t>{0u, 1u, 2u, 3u, 4u},
             "topo_waves: G1 wave offsets [0,1,3,4], flat order [0..4]");
    auto wc = calculate_acyclic_graph_topological_sort_waves<ux_v>(G2);
    st.check(wc.nodes_index.empty() && wc.edges.empty(),
             "topo_waves: cyclic G2 -> no waves");
  }

  // face: calculate_acyclic_graph_topological_sort_events (7 callbacks)
  {
    auto dummy = [](auto &&...) noexcept -> bool { return false; };
    std::vector<uintlen_t> wave_sizes{};
    unsigned node_e{}, node_x{}, edge_f{}, edge_r{}, node_f{};
    auto [order, waves] = calculate_acyclic_graph_topological_sort_events<ux_v>(
        G1,
        /*edge_found*/
        [&](edge_id_t<ux_v>, uintlen_t) noexcept -> bool {
          ++edge_f;
          return false;
        },
        /*node_found*/
        [&](uintlen_t, uintlen_t) noexcept -> bool {
          ++node_f;
          return false;
        },
        /*node_entry*/
        [&](uintlen_t) noexcept -> bool {
          ++node_e;
          return false;
        },
        /*node_exit*/
        [&](uintlen_t, bool) noexcept -> bool {
          ++node_x;
          return false;
        },
        /*edge_remove*/
        [&](edge_id_t<ux_v>, uintlen_t) noexcept -> bool {
          ++edge_r;
          return false;
        },
        /*wave_entry*/
        [&](uintlen_t, std::span<const uintlen_t> sp) noexcept -> bool {
          wave_sizes.push_back(uintlen_t(sp.size()));
          return false;
        },
        /*wave_exit*/
        dummy);
    st.check(order == std::vector<uintlen_t>{0u, 1u, 2u, 3u, 4u} && waves == 4,
             "topo_events: G1 order + 4 waves via 7-callback face");
    st.check(wave_sizes == std::vector<uintlen_t>{1u, 2u, 1u, 1u},
             "topo_events: wave sizes [1,2,1,1]");
    st.check(node_e == 5 && node_x == 5 && edge_f == 5 && edge_r == 5 &&
                 node_f == 5,
             "topo_events: event counts node_entry/exit, edge_found/removed, "
             "node_found all 5");
  }

  // face: calculate_acyclic_graph_topological_sort_events early-exit contract
  {
    auto dummy = [](auto &&...) noexcept -> bool { return false; };
    auto [order, waves] = calculate_acyclic_graph_topological_sort_events<ux_v>(
        G1, dummy, dummy, dummy, dummy, dummy,
        /*wave_entry*/
        [&](uintlen_t w, std::span<const uintlen_t>) noexcept -> bool {
          return w == 2;
        },
        dummy);
    st.check(order.size() == 5 && order[0] == 0 && order[1] == uintlen_t(-1) &&
                 waves == 2,
             "topo_events: early-exit at wave 2 -> [0,-1,-1,-1,-1], wave "
             "counter still 2");
  }

  auto s2 = calculate_strongly_connected_components<ux_v>(G2);

  // face: calculate_graph_sequenced_components_events (16 callbacks)
  {
    auto dummy = [](auto &&...) noexcept -> bool { return false; };
    unsigned scc_e{}, node_e{}, same_f{}, cross_f{}, same_r{}, cross_r{};
    auto [seq, waves] = calculate_graph_sequenced_components_events<ux_v>(
        s2, G2,
        /*wave_exit*/ dummy,
        /*wave_entry*/ dummy,
        /*scc_found*/ dummy,
        /*node_exit*/ dummy,
        /*node_entry*/
        [&](uintlen_t, uintlen_t) noexcept -> bool {
          ++node_e;
          return false;
        },
        /*scc_entry*/
        [&](uintlen_t) noexcept -> bool {
          ++scc_e;
          return false;
        },
        /*scc_exit*/ dummy,
        /*edge_remove*/
        [&](edge_id_t<ux_v>, uintlen_t, uintlen_t, uintlen_t) noexcept -> bool {
          ++cross_r;
          return false;
        },
        /*same_scc_edge_remove*/
        [&](edge_id_t<ux_v>, uintlen_t) noexcept -> bool {
          ++same_r;
          return false;
        },
        /*null_scc_edge_remove*/ dummy,
        /*edge_found*/
        [&](edge_id_t<ux_v>, uintlen_t, uintlen_t, uintlen_t) noexcept -> bool {
          ++cross_f;
          return false;
        },
        /*same_scc_edge_found*/
        [&](edge_id_t<ux_v>, uintlen_t) noexcept -> bool {
          ++same_f;
          return false;
        },
        /*null_scc_edge_found*/ dummy,
        /*null_scc_node_found*/ dummy,
        /*scc_node_found_entry*/ dummy,
        /*scc_node_found_exit*/ dummy);
    st.check(waves == 2 && scc_e == 2 && node_e == 4,
             "graph_seq_events: 2 scc entries, 4 node entries, 2 waves");
    st.check(
        same_f == 3 && cross_f == 1 && same_r == 3 && cross_r == 1,
        "graph_seq_events: same/cross found (3/1), same/cross removed (3/1)");
  }

  // face: calculate_graph_sequenced_components
  {
    auto [seq, waves] = calculate_graph_sequenced_components<ux_v>(s2, G2);
    st.check(waves == 2 && seq.size() == 10 && seq[0] == -1 && seq[1] == -1 &&
                 seq[2] == -1 && seq[3] == 2,
             "graph_seq: G2 node waves [-1,-1,-1,2] (1-based), 2 waves");
    st.check(seq[4] == -2 && seq[5] == -2 && seq[6] == -2 && seq[7] == -1,
             "graph_seq: complement scc map [-2,-2,-2,-1]");
    st.check(seq[8] == 1 && seq[9] == 0,
             "graph_seq: scc topological order [1,0]");
  }

  // face: calculate_graph_sequenced_components_tuple
  {
    auto [seqn, compl_map, topo, waves] =
        calculate_graph_sequenced_components_tuple<ux_v>(s2, G2);
    st.check(seqn == std::vector<intlen_t>{-1, -1, -1, 2} && waves == 2,
             "graph_seq_tuple: node waves [-1,-1,-1,2] (1-based), 2 waves");
    st.check(compl_map == std::vector<intlen_t>{-2, -2, -2, -1},
             "graph_seq_tuple: complement map [-2,-2,-2,-1]");
    st.check(topo == std::vector<intlen_t>{1, 0},
             "graph_seq_tuple: scc topo order [1,0]");
  }

  // face: calculate_graph_topo_sequenced_components
  {
    auto [ordered, seqn, waves] =
        calculate_graph_topo_sequenced_components<ux_v>(s2, G2);
    st.check(ordered.nodes_index == std::vector<uintlen_t>{0u, 3u} &&
                 ordered.edges == std::vector<uintlen_t>{0u, 1u, 2u, 3u},
             "graph_topo_seq: scc forest reordered [cycle, {3}] nodes [0,3]");
    st.check(seqn == std::vector<intlen_t>{-1, -1, -1, 2} && waves == 2,
             "graph_topo_seq: node wave numbers [-1,-1,-1,2]");
  }

  // face: calculate_graph_topo_scc_order
  {
    auto ordered = calculate_graph_topo_scc_order<ux_v>(s2, G2);
    auto r = rows_of(ordered);
    st.check(canon_rows(r) == canon_rows({{0u, 1u, 2u}, {3u}}),
             "graph_topo_scc_order: partition preserved");
    st.check(r.size() == 2 && r[0] == std::vector<uintlen_t>{0u, 1u, 2u} &&
                 r[1] == std::vector<uintlen_t>{3u},
             "graph_topo_scc_order: cycle scc first, tail second");
  }

  // face: node_to_scc_map
  {
    std::vector<uintlen_t> m(4, uintlen_t(-1));
    node_to_scc_map<ux_v>(m, s2);
    st.check(m == std::vector<uintlen_t>{1u, 1u, 1u, 0u},
             "node_to_scc_map: G2 map [1,1,1,0]");
  }

  // graph_* faces on acyclic / degenerate shapes
  {
    auto s1 = calculate_strongly_connected_components<ux_v>(G1);
    auto [seq, waves] = calculate_graph_sequenced_components<ux_v>(s1, G1);
    st.check(seq.size() >= 5 && seq[0] == 1 && seq[1] == 2 && seq[2] == 2 &&
                 seq[3] == 3 && seq[4] == 4 && waves == 4,
             "graph_seq: DAG G1 singleton sccs get positive waves [1,2,2,3,4]");
    auto s4 = calculate_strongly_connected_components<ux_v>(G4);
    auto [seq4, waves4] = calculate_graph_sequenced_components<ux_v>(s4, G4);
    st.check(seq4.size() == 3 && seq4[0] == 1 && waves4 == 1,
             "graph_seq: lone node wave 1, packed size nc*2+scc_count=3");
    auto s3 = calculate_strongly_connected_components<ux_v>(G3);
    auto [seq3, waves3] = calculate_graph_sequenced_components<ux_v>(s3, G3);
    st.check(seq3.empty() && waves3 == 0, "graph_seq: empty graph, 0 waves");
  }
}

inline int ux_ordering() {
  ux_stat_t st{};
  scc_faces(st);
  topo_faces(st);
  printf("ux_ordering: %u/%u checks passed, %u failed\n", st.p, st.p + st.f,
         st.f);
  return int(st.f);
}
} // namespace ux_ordering_ns

using ux_ordering_ns::ux_ordering;

#endif // MJZ_UX_ORDERING_USAGE_FILE_
