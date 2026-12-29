// MIT License ( same as the repo , see mjz_lib/... )
// the unit tests for the NAMED EDGE GRAPH layer in graph/csr.hpp :
//   graph_from_sparse_id_edges_t ( the named - edge builder : filtering ,
//   renumbering , the edge / node mapping callbacks , get_index_of /
//   checked_get_index_of / get_var_of ) , the csr edge - accessor family
//   ( get_edge_from / to / *_opt / from_to , batchy / cyclic / acyclic
//   ranges , the reversed range family ) and the two inverse - forest
//   bijections ( make_inverse_to_normal_bij / make_normal_to_inverse_bij ) .
//
// the oracle model : a small named graph is built by hand and every
// callback , row and index is compared against the expected renumbered
// adjacency , and the bijections are checked against the pred - edge
// <-> succ - edge pairing the contract states .

#ifndef MJZ_SRC_GRAPH_TEST_named_edge_test_FILE_
#define MJZ_SRC_GRAPH_TEST_named_edge_test_FILE_

#include "../../alllib_import.hpp"
#include "../alllib.hpp"

namespace mjz::graph_ns::test_ns {
namespace named_edge_test_detail_ns {

using namespace mjz;
using namespace mjz::graph_ns;
inline static constexpr version_t pv{};

static int fails = 0;
#define MJZ_TEST_NAMED_EDGE_CHECK(cond)                                        \
  do {                                                                         \
    if (!(cond)) {                                                             \
      std::printf("FAIL %s : %d\n", #cond, __LINE__);                          \
      fails++;                                                                 \
    }                                                                          \
  } while (0)

// ---------- 1 . the named edge builder : renumbering + mappings ----------
static void build_tests() {
  // vars 5 , 2 , 9 renumber to 0 ( 2 ) , 1 ( 5 ) , 2 ( 9 ) ; the kept
  // edges sort by ( src , dest , pair index ) and the new edge ids are
  // row - major in that order .
  {
    // the named arcs as the canonical ids : { pair index , src var ,
    // dest var } -- the structured bindings read them straight off .
    std::vector<edge_id_t<pv>> pairs{
        {0, 5, 2}, {1, 5, 9}, {2, 2, 9}, {3, 9, 2}};
    std::map<uintlen_t, uintlen_t> node_map{};
    std::map<uintlen_t, std::tuple<uintlen_t, uintlen_t, uintlen_t, uintlen_t,
                                   uintlen_t, uintlen_t>>
        edge_map{};
    graph_from_sparse_id_edges_t<pv> g(
        pairs, [](edge_id_t<pv>) noexcept { return true; },
        [&](edge_id_t<pv> old_edge, edge_id_t<pv> new_edge) noexcept {
          edge_map.emplace(old_edge.index,
                           std::tuple{new_edge.index, old_edge.from,
                                      new_edge.from, old_edge.to, new_edge.to,
                                      old_edge.index});
        },
        [&](uintlen_t var, uintlen_t new_index) noexcept {
          node_map.emplace(var, new_index);
        });
    MJZ_TEST_NAMED_EDGE_CHECK(g.graph.node_count() == 3);
    MJZ_TEST_NAMED_EDGE_CHECK(g.graph.edge_count() == 4);
    // every mentioned var becomes a node , renumbered ascending .
    MJZ_TEST_NAMED_EDGE_CHECK(
        (node_map == std::map<uintlen_t, uintlen_t>{{2, 0}, {5, 1}, {9, 2}}));
    // the rows of the renumbered graph .
    MJZ_TEST_NAMED_EDGE_CHECK(g.graph.range()[0].size() == 1 &&
                              g.graph.range()[0][0] == 2);
    MJZ_TEST_NAMED_EDGE_CHECK(g.graph.range()[1].size() == 2 &&
                              g.graph.range()[1][0] == 0 &&
                              g.graph.range()[1][1] == 2);
    MJZ_TEST_NAMED_EDGE_CHECK(g.graph.range()[2].size() == 1 &&
                              g.graph.range()[2][0] == 0);
    // the sorted pair table : { src , dest , old pair index } ascending .
    MJZ_TEST_NAMED_EDGE_CHECK(g.sorted_src_dest_pairs.size() == 4);
    {
      const auto &[pair_index, src, dest] = g.sorted_src_dest_pairs[0];
      MJZ_TEST_NAMED_EDGE_CHECK(src == 2 && dest == 9 && pair_index == 2);
    }
    {
      const auto &[pair_index, src, dest] = g.sorted_src_dest_pairs[1];
      MJZ_TEST_NAMED_EDGE_CHECK(src == 5 && dest == 2 && pair_index == 0);
    }
    {
      const auto &[pair_index, src, dest] = g.sorted_src_dest_pairs[2];
      MJZ_TEST_NAMED_EDGE_CHECK(src == 5 && dest == 9 && pair_index == 1);
    }
    {
      const auto &[pair_index, src, dest] = g.sorted_src_dest_pairs[3];
      MJZ_TEST_NAMED_EDGE_CHECK(src == 9 && dest == 2 && pair_index == 3);
    }
    // the edge mapping : new ids follow the sorted order ( 2 , 1 , 3 , 0 ) .
    MJZ_TEST_NAMED_EDGE_CHECK(std::get<0>(edge_map.at(0)) == 1);
    MJZ_TEST_NAMED_EDGE_CHECK(std::get<0>(edge_map.at(1)) == 2);
    MJZ_TEST_NAMED_EDGE_CHECK(std::get<0>(edge_map.at(2)) == 0);
    MJZ_TEST_NAMED_EDGE_CHECK(std::get<0>(edge_map.at(3)) == 3);
    // and the var / index sides of the mapping .
    MJZ_TEST_NAMED_EDGE_CHECK(std::get<1>(edge_map.at(0)) == 5 &&
                              std::get<2>(edge_map.at(0)) == 1);
    MJZ_TEST_NAMED_EDGE_CHECK(std::get<3>(edge_map.at(0)) == 2 &&
                              std::get<4>(edge_map.at(0)) == 0);
    // the index helpers .
    MJZ_TEST_NAMED_EDGE_CHECK(g.sorted_var_of_index.size() == 3);
    MJZ_TEST_NAMED_EDGE_CHECK(g.sorted_var_of_index[0] == 2 &&
                              g.sorted_var_of_index[1] == 5 &&
                              g.sorted_var_of_index[2] == 9);
    for (uintlen_t index = 0; index < 3; index++) {
      MJZ_TEST_NAMED_EDGE_CHECK(g.get_var_of(index) ==
                                g.sorted_var_of_index[index]);
      MJZ_TEST_NAMED_EDGE_CHECK(g.get_index_of(g.sorted_var_of_index[index]) ==
                                index);
      MJZ_TEST_NAMED_EDGE_CHECK(
          g.checked_get_index_of(g.sorted_var_of_index[index]) == index);
    }
    MJZ_TEST_NAMED_EDGE_CHECK(g.checked_get_index_of(uintlen_t(3)) ==
                              uintlen_t(-1));
    MJZ_TEST_NAMED_EDGE_CHECK(g.checked_get_index_of(uintlen_t(99)) ==
                              uintlen_t(-1));
    // a var absent from the table : lower_bound past the end .
    MJZ_TEST_NAMED_EDGE_CHECK(g.get_index_of(uintlen_t(100)) == 3);
  }
}

// ---------- 2 . filtering : dropped edges , kept nodes ----------
static void filter_tests() {
  {
    const std::vector<edge_id_t<pv>> pairs{
        {0, 7, 3}, {1, 3, 7}, {2, 7, 3}, {3, 3, 11}};
    std::set<uintlen_t> mapped_edges{};
    graph_from_sparse_id_edges_t<pv> g(
        pairs,
        [](edge_id_t<pv> edge_id) noexcept {
          return edge_id.from != edge_id.to &&
                 !(edge_id.from == 7 && edge_id.to == 3);
        },
        [&](edge_id_t<pv> old_edge, edge_id_t<pv> new_edge) noexcept {
          mapped_edges.insert(old_edge.index * 1000 + new_edge.index);
        },
        [](uintlen_t, uintlen_t) noexcept {});
    // the dropped pairs ( 0 and 2 ) never map ; the survivors renumber
    // from 0 . all FOUR mentioned vars ( 3 , 7 , 11 ) stay nodes .
    MJZ_TEST_NAMED_EDGE_CHECK(g.graph.node_count() == 3);
    MJZ_TEST_NAMED_EDGE_CHECK(g.graph.edge_count() == 2);
    MJZ_TEST_NAMED_EDGE_CHECK(
        (mapped_edges == std::set<uintlen_t>{1000, 3001}));
    // rows : node 3 ( var 3 ) -> 7 , 11 ; node 11 -> nothing ; node 7 ->
    // 3 ( from the 3 -> 7 pair reversed onto the pred rows ? no : the
    // succ rows ) . the kept edges are ( 3 , 7 ) and ( 3 , 11 ) so only
    // var 3 has out edges .
    MJZ_TEST_NAMED_EDGE_CHECK(g.graph.range()[0].size() == 2);
    MJZ_TEST_NAMED_EDGE_CHECK(g.graph.range()[1].size() == 0);
    MJZ_TEST_NAMED_EDGE_CHECK(g.graph.range()[2].size() == 0);
    // the two survivors point at the renumbered targets of vars 7 , 11 .
    MJZ_TEST_NAMED_EDGE_CHECK(g.graph.range()[0][0] == 1);
    MJZ_TEST_NAMED_EDGE_CHECK(g.graph.range()[0][1] == 2);
  }
  // the ssa_destruct pattern : self edges dropped , then scc over the
  // named layer finds the move cycles .
  {
    const std::vector<edge_id_t<pv>> pairs{
        {0, 4, 4}, {1, 4, 6}, {2, 6, 8}, {3, 8, 4}, {4, 6, 5}};
    graph_from_sparse_id_edges_t<pv> g(
        pairs,
        [](edge_id_t<pv> edge_id) noexcept {
          return edge_id.from != edge_id.to;
        },
        [](auto &&...) noexcept {}, [](auto &&...) noexcept {});
    MJZ_TEST_NAMED_EDGE_CHECK(g.graph.node_count() == 4);
    MJZ_TEST_NAMED_EDGE_CHECK(g.graph.edge_count() == 4);
    // vars 4 , 5 , 6 , 8 -> indices 0 , 1 , 2 , 3 ; edges 4->6 , 6->8 ,
    // 8->4 form the 3 cycle , 6->5 hangs off it .
    auto sccs = calculate_strongly_connected_components<pv>(g.graph);
    uintlen_t big_cycles{};
    for (auto &&scc : sccs.range())
      if (scc.size() > 1)
        big_cycles++;
    MJZ_TEST_NAMED_EDGE_CHECK(big_cycles == 1);
    // the cycle members are exactly indices 0 , 2 , 3 ( vars 4 , 6 , 8 ) .
    std::set<uintlen_t> members{};
    for (auto &&scc : sccs.range())
      if (scc.size() > 1)
        for (uintlen_t node : scc)
          members.insert(node);
    MJZ_TEST_NAMED_EDGE_CHECK((members == std::set<uintlen_t>{0, 2, 3}));
  }
  // duplicate kept edges : both land in the row , the graph is a
  // multigraph , the pair table keeps both with their own indices .
  {
    const std::vector<edge_id_t<pv>> pairs{{0, 1, 2}, {1, 1, 2}};
    graph_from_sparse_id_edges_t<pv> g(
        pairs, [](edge_id_t<pv>) noexcept { return true; },
        [](auto &&...) noexcept {}, [](auto &&...) noexcept {});
    MJZ_TEST_NAMED_EDGE_CHECK(g.graph.node_count() == 2);
    MJZ_TEST_NAMED_EDGE_CHECK(g.graph.edge_count() == 2);
    MJZ_TEST_NAMED_EDGE_CHECK(g.graph.range()[0].size() == 2);
    MJZ_TEST_NAMED_EDGE_CHECK(g.graph.range()[0][0] == 1);
    MJZ_TEST_NAMED_EDGE_CHECK(g.graph.range()[0][1] == 1);
    MJZ_TEST_NAMED_EDGE_CHECK(g.sorted_src_dest_pairs.size() == 2);
  }
  // empty and single .
  {
    std::vector<edge_id_t<pv>> pairs{};
    graph_from_sparse_id_edges_t<pv> g(
        pairs, [](edge_id_t<pv>) noexcept { return true; },
        [](auto &&...) noexcept {}, [](auto &&...) noexcept {});
    MJZ_TEST_NAMED_EDGE_CHECK(g.graph.node_count() == 0);
    MJZ_TEST_NAMED_EDGE_CHECK(g.graph.edge_count() == 0);
    MJZ_TEST_NAMED_EDGE_CHECK(g.checked_get_index_of(0) == uintlen_t(-1));
  }
  {
    const std::vector<edge_id_t<pv>> pairs{{0, 3, 3}};
    graph_from_sparse_id_edges_t<pv> g(
        pairs, [](edge_id_t<pv>) noexcept { return true; },
        [](auto &&...) noexcept {}, [](auto &&...) noexcept {});
    MJZ_TEST_NAMED_EDGE_CHECK(g.graph.node_count() == 1);
    MJZ_TEST_NAMED_EDGE_CHECK(g.graph.edge_count() == 1);
    MJZ_TEST_NAMED_EDGE_CHECK(g.graph.range()[0].size() == 1);
    MJZ_TEST_NAMED_EDGE_CHECK(g.get_index_of(3) == 0);
    MJZ_TEST_NAMED_EDGE_CHECK(g.get_var_of(0) == 3);
  }
}

// ---------- 3 . the csr edge accessors + the batchy ranges ----------
static void accessor_tests() {
  // rows : 0 -> { 1 , 2 } , 1 -> {} , 2 -> { 1 } , 3 -> { 1 , 2 , 0 } .
  const std::vector<std::vector<uintlen_t>> rows{{1, 2}, {}, {1}, {1, 2, 0}};
  auto f = make_basic_forest<pv>(rows);
  MJZ_TEST_NAMED_EDGE_CHECK(f.node_count() == 4);
  MJZ_TEST_NAMED_EDGE_CHECK(f.edge_count() == 6);
  // the global edge ids : 0 : 0->1 , 1 : 0->2 , 2 : 2->1 , 3 : 3->1 ,
  // 4 : 3->2 , 5 : 3->0 .
  const std::vector<pair_t<uintlen_t, uintlen_t>> expected{
      {0, 1}, {0, 2}, {2, 1}, {3, 1}, {3, 2}, {3, 0}};
  for (uintlen_t e = 0; e < 6; e++) {
    MJZ_TEST_NAMED_EDGE_CHECK(f.get_edge_from(e) == expected[e].first);
    MJZ_TEST_NAMED_EDGE_CHECK(f.get_edge_to(e) == expected[e].second);
    const auto ft = f.get_edge_from_to(e);
    MJZ_TEST_NAMED_EDGE_CHECK(ft.first == expected[e].first &&
                              ft.second == expected[e].second);
    MJZ_TEST_NAMED_EDGE_CHECK(f.get_edge_from_opt(e).has_value());
    MJZ_TEST_NAMED_EDGE_CHECK(f.get_edge_to_opt(e).has_value());
    MJZ_TEST_NAMED_EDGE_CHECK(f.get_edge_from_to_opt(e).has_value());
  }
  // out of range : nullopt across the family .
  MJZ_TEST_NAMED_EDGE_CHECK(!f.get_edge_from_opt(6).has_value());
  MJZ_TEST_NAMED_EDGE_CHECK(!f.get_edge_to_opt(6).has_value());
  MJZ_TEST_NAMED_EDGE_CHECK(!f.get_edge_from_to_opt(6).has_value());
  // the batchy / cyclic / acyclic row filters : the oracle is the row
  // CONTENT ( the filters keep the row order , the surviving rows are
  // materialized and compared one for one ) .
  {
    auto materialize = [](auto &&filtered) {
      std::vector<std::vector<uintlen_t>> out{};
      for (auto &&row : filtered) {
        out.emplace_back(std::ranges::begin(row), std::ranges::end(row));
      }
      return out;
    };
    const auto cyclic_rows = materialize(f.cyclic_range());
    const auto acyclic_rows = materialize(f.acyclic_range());
    const auto batchy_rows = materialize(f.batchy_range(2, 4));
    MJZ_TEST_NAMED_EDGE_CHECK(cyclic_rows.size() == 2);
    MJZ_TEST_NAMED_EDGE_CHECK((cyclic_rows[0] == std::vector<uintlen_t>{1, 2}));
    MJZ_TEST_NAMED_EDGE_CHECK(
        (cyclic_rows[1] == std::vector<uintlen_t>{1, 2, 0}));
    MJZ_TEST_NAMED_EDGE_CHECK(acyclic_rows.size() == 2);
    MJZ_TEST_NAMED_EDGE_CHECK(acyclic_rows[0].empty());
    MJZ_TEST_NAMED_EDGE_CHECK((acyclic_rows[1] == std::vector<uintlen_t>{1}));
    MJZ_TEST_NAMED_EDGE_CHECK(batchy_rows.size() == 2);
    MJZ_TEST_NAMED_EDGE_CHECK((batchy_rows[0] == std::vector<uintlen_t>{1, 2}));
    MJZ_TEST_NAMED_EDGE_CHECK(
        (batchy_rows[1] == std::vector<uintlen_t>{1, 2, 0}));
  }
  // the reversed range family : rrange reverses the row order ,
  // range_re reverses each row , rrange_re does both .
  {
    auto rr = f.rrange();
    auto it = std::ranges::begin(rr);
    MJZ_TEST_NAMED_EDGE_CHECK(std::ranges::size(*it) == 3); // row 3 first
    ++it;
    MJZ_TEST_NAMED_EDGE_CHECK(std::ranges::size(*it) == 1); // row 2 next
    // range_re : row contents reversed , row order kept .
    {
      uintlen_t row_i = 0;
      for (auto &&row : f.range_re()) {
        std::vector<uintlen_t> rev{std::ranges::begin(row),
                                   std::ranges::end(row)};
        std::vector<uintlen_t> straight{};
        for (uintlen_t v : f.range()[row_i])
          straight.push_back(v);
        std::ranges::reverse(straight);
        MJZ_TEST_NAMED_EDGE_CHECK(rev == straight);
        row_i++;
      }
    }
    // rrange_re : both .
    {
      uintlen_t seen = 0;
      for (auto &&row : f.rrange_re()) {
        if (seen == 0) { // row 3 , reversed : { 0 , 2 , 1 }
          std::vector<uintlen_t> rev{std::ranges::begin(row),
                                     std::ranges::end(row)};
          MJZ_TEST_NAMED_EDGE_CHECK((rev == std::vector<uintlen_t>{0, 2, 1}));
        }
        seen++;
      }
      MJZ_TEST_NAMED_EDGE_CHECK(seen == 4);
    }
  }
}

// ---------- 4 . the inverse forest bijections ----------
static void bijection_tests() {
  // rows : 0 -> { 1 , 2 } , 1 -> { 2 } , 2 -> { 0 } , 3 -> { 0 , 1 } .
  const std::vector<std::vector<uintlen_t>> rows{{1, 2}, {2}, {0}, {0, 1}};
  auto f = make_basic_forest<pv>(rows);
  const uintlen_t n = 4;
  // the succ edge ids : 0 : 0->1 , 1 : 0->2 , 2 : 1->2 , 3 : 2->0 ,
  // 4 : 3->0 , 5 : 3->1 .
  // ibij : pred edge -> succ edge ; fbij : succ edge -> pred edge .
  const auto [pf, ibij] = f.make_inverse_to_normal_bij(n);
  const auto [pf2, fbij] = f.make_normal_to_inverse_bij(n);
  MJZ_TEST_NAMED_EDGE_CHECK(pf.edge_count() == 6);
  MJZ_TEST_NAMED_EDGE_CHECK(pf.node_count() == 4);
  MJZ_TEST_NAMED_EDGE_CHECK(pf2.edge_count() == 6);
  // the pred rows : 0 <- { 2 , 3 } , 1 <- { 0 , 3 } , 2 <- { 0 , 1 } ,
  // 3 <- { } .
  MJZ_TEST_NAMED_EDGE_CHECK(pf.range()[0].size() == 2);
  MJZ_TEST_NAMED_EDGE_CHECK(pf.edges[0] == 2 && pf.edges[1] == 3);
  MJZ_TEST_NAMED_EDGE_CHECK(pf.range()[1].size() == 2);
  MJZ_TEST_NAMED_EDGE_CHECK(pf.edges[2] == 0 && pf.edges[3] == 3);
  MJZ_TEST_NAMED_EDGE_CHECK(pf.range()[2].size() == 2);
  MJZ_TEST_NAMED_EDGE_CHECK(pf.edges[4] == 0 && pf.edges[5] == 1);
  MJZ_TEST_NAMED_EDGE_CHECK(pf.range()[3].size() == 0);
  // the bijection contract : pred edge pe of node v with from u maps to
  // the succ edge of u whose target is v .
  for (uintlen_t v = 0; v < n; v++) {
    for (uintlen_t pe : pf.index_range()[v]) {
      const uintlen_t u = pf.edges[pe];
      const uintlen_t se = ibij[pe];
      MJZ_TEST_NAMED_EDGE_CHECK(se < f.edge_count());
      MJZ_TEST_NAMED_EDGE_CHECK(f.get_edge_from(se) == u);
      MJZ_TEST_NAMED_EDGE_CHECK(f.get_edge_to(se) == v);
      // the forward direction agrees .
      MJZ_TEST_NAMED_EDGE_CHECK(fbij[se] == pe);
    }
  }
  // both maps are permutations of the edge ids .
  {
    std::vector<uintlen_t> a(ibij);
    std::vector<uintlen_t> b(fbij);
    std::ranges::sort(a);
    std::ranges::sort(b);
    for (uintlen_t e = 0; e < 6; e++) {
      MJZ_TEST_NAMED_EDGE_CHECK(a[e] == e);
      MJZ_TEST_NAMED_EDGE_CHECK(b[e] == e);
    }
  }
  // the zero - argument overloads default node_count ( ) to the source 's .
  {
    const auto [pf3, ibij3] = f.make_inverse_to_normal_bij();
    MJZ_TEST_NAMED_EDGE_CHECK(pf3.edge_count() == 6);
    MJZ_TEST_NAMED_EDGE_CHECK(ibij3.size() == 6);
    MJZ_TEST_NAMED_EDGE_CHECK(std::ranges::size(pf3.range()[3]) == 0);
    const auto [pf4, fbij4] = f.make_normal_to_inverse_bij();
    MJZ_TEST_NAMED_EDGE_CHECK(pf4.edge_count() == 6);
    MJZ_TEST_NAMED_EDGE_CHECK(fbij4.size() == 6);
  }
}

// ---------- 0 . the id family : bindings , conversions , equality ----------
static void id_family_tests() {
  // the structured bindings ride the member order : edge { i , f , t }
  // , bi { s , p , f , t } , weighted { i , f , t , w } , the weighted
  // bi { s , p , f , t , w } .
  {
    edge_id_t<pv> e{7, 3, 9};
    auto [i, f, t] = e;
    auto &[ir, fr, tr] = e;
    MJZ_TEST_NAMED_EDGE_CHECK(i == 7 && f == 3 && t == 9);
    MJZ_TEST_NAMED_EDGE_CHECK(ir + fr + tr == 19);
    MJZ_TEST_NAMED_EDGE_CHECK((e == edge_id_t<pv>{7, 3, 9}));
    MJZ_TEST_NAMED_EDGE_CHECK(!(e == edge_id_t<pv>{7, 3, 8}));
    // the pair arc : pred ( ) spells the transpose row .
    bi_edge_id_t<pv> b{7, 4, 3, 9};
    auto [si, pi, bf, bt] = b;
    MJZ_TEST_NAMED_EDGE_CHECK(si == 7 && pi == 4 && bf == 3 && bt == 9);
    MJZ_TEST_NAMED_EDGE_CHECK(b.succ() == (edge_id_t<pv>{7, 3, 9}));
    MJZ_TEST_NAMED_EDGE_CHECK(b.pred() == (edge_id_t<pv>{4, 9, 3}));
    MJZ_TEST_NAMED_EDGE_CHECK(edge_id_t<pv>(b) == (edge_id_t<pv>{7, 3, 9}));
    MJZ_TEST_NAMED_EDGE_CHECK((e.with_pred(4) == b));
    // the weighted arc : the weight rides the id , the narrowing drops
    // it , the enrichment makes it .
    weighted_edge_id_t<pv, uintlen_t> w = e.with_weight(uintlen_t(42));
    auto [wi, wf, wt, ww] = w;
    MJZ_TEST_NAMED_EDGE_CHECK(wi == 7 && wf == 3 && wt == 9 && ww == 42);
    MJZ_TEST_NAMED_EDGE_CHECK(edge_id_t<pv>(w) == e);
    MJZ_TEST_NAMED_EDGE_CHECK((e.with_weight(uintlen_t(42)) == w));
    // the weighted pair : every projection at once .
    weighted_bi_edge_id_t<pv, uintlen_t> wb = b.with_weight(uintlen_t(42));
    auto [wsi, wpi, wbf, wbt, wbw] = wb;
    MJZ_TEST_NAMED_EDGE_CHECK(wsi == 7 && wpi == 4 && wbf == 3 && wbt == 9 &&
                              wbw == 42);
    MJZ_TEST_NAMED_EDGE_CHECK(wb.bi() == b);
    MJZ_TEST_NAMED_EDGE_CHECK(wb.weighted() == w);
    MJZ_TEST_NAMED_EDGE_CHECK(wb.succ() == e);
    MJZ_TEST_NAMED_EDGE_CHECK(wb.pred() == (edge_id_t<pv>{4, 9, 3}));
    MJZ_TEST_NAMED_EDGE_CHECK((bi_edge_id_t<pv>(wb) == b));
    MJZ_TEST_NAMED_EDGE_CHECK((weighted_edge_id_t<pv, uintlen_t>(wb) == w));
    MJZ_TEST_NAMED_EDGE_CHECK(edge_id_t<pv>(wb) == e);
    MJZ_TEST_NAMED_EDGE_CHECK((w.with_pred(4) == wb));
    // every kind answers its own equality .
    MJZ_TEST_NAMED_EDGE_CHECK((b == bi_edge_id_t<pv>{7, 4, 3, 9}));
    MJZ_TEST_NAMED_EDGE_CHECK(
        (w == weighted_edge_id_t<pv, uintlen_t>{7, 3, 9, 42}));
    MJZ_TEST_NAMED_EDGE_CHECK(
        (wb == weighted_bi_edge_id_t<pv, uintlen_t>{7, 4, 3, 9, 42}));
  }
}

inline int run_named_edge_test_impl() {
  fails = 0;
  id_family_tests();
  build_tests();
  filter_tests();
  accessor_tests();
  bijection_tests();
  if (fails) {
    std::printf("named_edge_test : %d FAILS\n", fails);
    return 1;
  }
  std::printf("named_edge_test : ALL PASSED\n");
  return 0;
}

} // namespace named_edge_test_detail_ns

inline int run_named_edge_test() {
  return named_edge_test_detail_ns::run_named_edge_test_impl();
}

} // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face .
// the historical run_* spellings stay ( the callers keep compiling ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_named_edge_test(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return run_named_edge_test();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_named_edge_test_FILE_
