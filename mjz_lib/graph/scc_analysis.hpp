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
#ifndef MJZ_SRC_GRAPH_scc_analysis_FILE_
#define MJZ_SRC_GRAPH_scc_analysis_FILE_

#include "scc_components.hpp"
MJZ_EXPORT
//
namespace mjz::graph_ns {
template <version_t version_v = version_t{}> struct scc_analysis_t {
  traversal_result_t<version_v> sccs{};
  // the DAG is in reverse topological partial order
  traversal_result_t<version_v> dag_of_sccs{};
  std::vector<uintlen_t> scc_indices_of_node{};
  std::vector<bool> scc_has_cycle{};
  MJZ_CX_FN void canonicalize() noexcept {
    // the edge order will be in reverse topological partial order
    dag_of_sccs.canonicalize();
  }

  MJZ_CX_FN uintlen_t partial_node_order(uintlen_t node) const noexcept {
    return dag_of_sccs.node_count() - scc_indices_of_node[node] - 1;
  }
  MJZ_CX_FN std::partial_ordering
  three_way_compare_order(uintlen_t lhs, uintlen_t rhs) const noexcept {
    return scc_indices_of_node[rhs] <=> scc_indices_of_node[lhs];
  }
  MJZ_CX_FN auto three_way_compare_fn() const noexcept {
    return
        [this](uintlen_t lhs, uintlen_t rhs) noexcept -> std::partial_ordering {
          return three_way_compare_order(lhs, rhs);
        };
  }

  MJZ_CX_FN auto compare_fn() const noexcept {
    return [this](uintlen_t lhs, uintlen_t rhs) noexcept -> bool {
      return three_way_compare_order(lhs, rhs) == std::partial_ordering::less;
    };
  }
};

template <version_t version_v = version_t{},
          class R = std::span<const uintlen_t>>
MJZ_CX_FN scc_analysis_t<version_v>
    calculate_strongly_connected_components_analysis(
        const basic_forest_t<version_v, R> &edge_of_node_) noexcept {
  scc_analysis_t<version_v> ret{};
  {
    auto [sccs, scc_indices] =
        calculate_strongly_connected_components_with_index(edge_of_node_);
    ret.scc_indices_of_node = std::move(scc_indices);
    ret.sccs = std::move(sccs);
  }

  ret.dag_of_sccs.nodes_index =
      std::vector<uintlen_t>(ret.sccs.node_count() + 1, 0);
  ret.scc_has_cycle = std::vector<bool>(ret.sccs.node_count());
  std::span<uintlen_t> nds = std::span(ret.dag_of_sccs.nodes_index).subspan(1);
  auto scc_edges =
      edge_of_node_.joined_edge_range() |
      std::views::transform([&](edge_id_t<version_v> edge) noexcept {
        return pair_t{ret.scc_indices_of_node[edge.from],
                      ret.scc_indices_of_node[edge.to]};
      });
  for (auto &&[from, to] : scc_edges)
    if (from != to) {
      nds[from]++;
    } else {
      ret.scc_has_cycle[from] = true;
    }
  uintlen_t edge_count{};
  for (uintlen_t &node_edge_index : nds)
    edge_count += std::exchange(node_edge_index, edge_count);
  ret.dag_of_sccs.edges = std::vector<uintlen_t>(edge_count, 0);
  for (auto &&[from, to] : scc_edges)
    if (from != to)
      ret.dag_of_sccs.edges[nds[from]++] = to;
  ret.dag_of_sccs.nodes_index.pop_back();
  return ret;
}

template <version_t version_v = version_t{},
          class R = std::span<const uintlen_t>>
MJZ_CX_FN scc_analysis_t<version_v>
    calculate_strongly_connected_components_canon_analysis(
        const basic_forest_t<version_v, R> &edge_of_node_) noexcept {
  scc_analysis_t<version_v> ret =
      calculate_strongly_connected_components_analysis<version_v>(
          edge_of_node_);
  ret.canonicalize();
  return ret;
}

template <version_t version_v = version_t{},
          class R = std::span<const uintlen_t>>
MJZ_CX_FN scc_analysis_t<version_v> make_condensation_dag(
    const basic_forest_t<version_v, R> &edge_of_node_) noexcept {
  return calculate_strongly_connected_components_canon_analysis<version_v>(
      edge_of_node_);
}

}; // namespace mjz::graph_ns

#endif // MJZ_SRC_GRAPH_scc_analysis_FILE_
