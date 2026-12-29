/*MIT License

Copyright (c) 2026 Mjz86

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software") to deal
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
// the count changing CSR transforms test : transform_nodes_remap ,
// compress_nodes , filter_edges , multi entry dominators , unreachable
// blocks and the parallel copy resolver .

// ------------------------------------------------------------------
// converted to a header test ( mjz_lib/graph/test/ ) from
// tests/csr_transform_test.cpp : the program body is verbatim ; only the
// include paths moved and the file 's main ( ) became
// run_csr_transform_test_impl ( ) inside csr_transform_test_detail_ns . running
// the test :
//   include this header and call
//   mjz::graph_ns::test_ns::run_csr_transform_test( )  ( returns 0 on pass ) .
// uses the shared ssa_pipeline.hpp harness from the same directory .
// ------------------------------------------------------------------

#ifndef MJZ_SRC_GRAPH_TEST_csr_transform_test_FILE_
#define MJZ_SRC_GRAPH_TEST_csr_transform_test_FILE_

#include "ssa_pipeline.hpp"

namespace mjz::graph_ns::test_ns {
namespace csr_transform_test_detail_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static int fails = 0;
#define MJZ_TEST_CSR_TRANSFORM_CHECK(cond)                                     \
  do {                                                                         \
    if (!(cond)) {                                                             \
      std::printf("FAIL %s : %d\n", #cond, __LINE__);                          \
      fails++;                                                                 \
    }                                                                          \
  } while (0)

static bool transform_tests() {
  // 0 -> {1,2} ; 1 -> {3} ; 2 -> {3} ; 3 -> {} ; 4 ( dropped ) -> {0}
  traversal_result_t<pi_version_v> succs{};
  succs.nodes_index = {0, 2, 3, 4, 4};
  succs.edges = {1, 2, 3, 3, 0};
  // transform_remap : the fix branch's count changing transform . the
  // old_to_new node map is INPUT ( old -> new or -1 , one to one/none ) ,
  // the return is ( new forest , new_to_old ) , and edge_mapping fires
  // only for SURVIVING edges ( the old edge id and the new edge id ,
  // each as a full edge_id_t { index , from , to } ) , in NEW edge order .
  // map : 0->0 , 1 dropped , 2->1 , 3->2 , 4 dropped .
  std::vector<std::pair<uintlen_t, uintlen_t>> kept_edges{};
  auto [kept, new_to_old] = succs.transform_remap(
      std::vector<uintlen_t>{0, uintlen_t(-1), 1, 2, uintlen_t(-1)},
      [&](edge_id_t<pi_version_v> old_e,
          edge_id_t<pi_version_v> new_e) noexcept {
        kept_edges.emplace_back(old_e.index, new_e.index);
      });
  // kept : 0,2,3 -> new 0,1,2 ; dropped 1 and 4 .
  // rows : old0 {1(dropped),2->1} => {1} ; old2 {3->2} => {2} ; old3 {} .
  MJZ_TEST_CSR_TRANSFORM_CHECK(kept.node_count() == 3);
  MJZ_TEST_CSR_TRANSFORM_CHECK((kept.edges == std::vector<uintlen_t>{1, 2}));
  MJZ_TEST_CSR_TRANSFORM_CHECK(
      (kept.nodes_index == std::vector<uintlen_t>{0, 1, 2}));
  // new_to_old : new node -> old node , -1 never happens ( every new
  // node has an old source ) .
  MJZ_TEST_CSR_TRANSFORM_CHECK((new_to_old == std::vector<uintlen_t>{0, 2, 3}));
  // surviving old edges : 1 (0->2 , new 0) and 3 (2->3 , new 1) only ;
  // edges to/from dropped nodes ( 0 , 2 , 4 ) never fire .
  const std::vector<std::pair<uintlen_t, uintlen_t>> want_kept_edges{{1, 0},
                                                                     {3, 1}};
  MJZ_TEST_CSR_TRANSFORM_CHECK(kept_edges == want_kept_edges);
  // compress_nodes : the same forest from a keep PREDICATE ( the
  // transform_remap wrapper ) :
  auto [compressed, c_new_to_old] = succs.compress_nodes(
      [&](uintlen_t block) noexcept { return block != 1 && block != 4; },
      [](edge_id_t<pi_version_v>, edge_id_t<pi_version_v>) noexcept {});
  MJZ_TEST_CSR_TRANSFORM_CHECK(compressed.node_count() == 3);
  MJZ_TEST_CSR_TRANSFORM_CHECK(
      (compressed.edges == std::vector<uintlen_t>{1, 2}));
  MJZ_TEST_CSR_TRANSFORM_CHECK(
      (c_new_to_old == std::vector<uintlen_t>{0, 2, 3}));
  // round trip : the kept forest maps back through the inverse node map
  // ( compress with the inverse = identity on kept ids ) :
  auto [roundtrip, rt_new_to_old] = kept.compress_nodes(
      [&](uintlen_t block) noexcept {
        std::ignore = +block;
        return true;
      },
      [](edge_id_t<pi_version_v>, edge_id_t<pi_version_v>) noexcept {});
  MJZ_TEST_CSR_TRANSFORM_CHECK(roundtrip.node_count() == 3);
  MJZ_TEST_CSR_TRANSFORM_CHECK((roundtrip.edges == kept.edges));
  MJZ_TEST_CSR_TRANSFORM_CHECK(
      (rt_new_to_old == std::vector<uintlen_t>{0, 1, 2}));
  // filter_edges : the callback fires for EVERY edge with the would be
  // new edge id and decides keep ( true ) / drop ( false ) -- the old
  // edge arrives as its full edge_id_t :
  {
    uintlen_t dropped_edges = 0;
    auto filtered = succs.filter_edges(
        [&](edge_id_t<pi_version_v> old_e, uintlen_t new_e) noexcept {
          const bool keep = old_e.from + old_e.to != 4;
          if (!keep)
            dropped_edges++;
          std::ignore = +new_e;
          return keep;
        });
    // dropped : 1->3 ( from+to == 4 ) and 4->0 ( from+to == 4 ) .
    MJZ_TEST_CSR_TRANSFORM_CHECK(dropped_edges == 2);
    MJZ_TEST_CSR_TRANSFORM_CHECK(filtered.node_count() == 5);
    MJZ_TEST_CSR_TRANSFORM_CHECK(filtered.edge_count() == 3);
  }
  // the original restricted to kept nodes and kept edges ( the same
  // filter with the keep flags from the remap above ) :
  {
    std::vector<uintlen_t> keep_flag(5, 0);
    keep_flag[0] = keep_flag[2] = keep_flag[3] = 1;
    auto restricted = succs.filter_edges(
        [&](edge_id_t<pi_version_v> old_e, uintlen_t) noexcept {
          return keep_flag[old_e.from] && keep_flag[old_e.to];
        });
    // surviving original edges : (0->2) and (2->3) :
    MJZ_TEST_CSR_TRANSFORM_CHECK(
        (restricted.edges == std::vector<uintlen_t>{2, 3}));
    MJZ_TEST_CSR_TRANSFORM_CHECK(restricted.edge_count() == 2);
  }
  return true;
}

static bool multi_entry_tests() {
  // 0 -> 1 -> 3 ; 2 -> 3 ; 4 unreachable
  traversal_result_t<pi_version_v> succs{};
  succs.nodes_index = {0, 1, 2, 3, 3};
  succs.edges = {1, 3, 3};
  auto preds = succs.make_inv(5);
  // the fix branch's entries form ( 2 args : entries + succ forest ) .
  // ( the branch now strips the synthetic root entry : the result is
  // exactly node_count long , one idom per node . )
  auto idoms_full = calculate_dominators_from_entries<pi_version_v>(
      std::vector<uintlen_t>{0, 2}, succs);
  MJZ_TEST_CSR_TRANSFORM_CHECK(idoms_full.size() == 5);
  const std::vector<uintlen_t> idoms(idoms_full.begin(), idoms_full.end());
  MJZ_TEST_CSR_TRANSFORM_CHECK(idoms[0] == 0); // entry keeps itself
  MJZ_TEST_CSR_TRANSFORM_CHECK(idoms[2] == 2); // entry keeps itself
  MJZ_TEST_CSR_TRANSFORM_CHECK(idoms[1] == 0);
  MJZ_TEST_CSR_TRANSFORM_CHECK(idoms[3] ==
                               3); // reachable from both : its own root
  MJZ_TEST_CSR_TRANSFORM_CHECK(idoms[4] ==
                               uintlen_t(-1)); // unreachable : no dominator
  // single entry agrees :
  auto idoms_single =
      calculate_dominators_from_entry<pi_version_v>(0, succs, preds);
  MJZ_TEST_CSR_TRANSFORM_CHECK(idoms[1] == 0);
  MJZ_TEST_CSR_TRANSFORM_CHECK(idoms_single[3] == 1);
  // duplicate entries behave like one ( first 5 entries agree ) :
  auto idoms_dup_full = calculate_dominators_from_entries<pi_version_v>(
      std::vector<uintlen_t>{0, 0}, succs);
  MJZ_TEST_CSR_TRANSFORM_CHECK(idoms_dup_full.size() == 5);
  MJZ_TEST_CSR_TRANSFORM_CHECK(std::equal(
      idoms_dup_full.begin(), idoms_dup_full.end(), idoms_single.begin()));
  // no entries : everything unreachable
  auto idoms_none = calculate_dominators_from_entries<pi_version_v>(
      std::vector<uintlen_t>{}, succs);
  MJZ_TEST_CSR_TRANSFORM_CHECK(idoms_none.size() == 5);
  for (uintlen_t b = 0; b < 5; ++b)
    MJZ_TEST_CSR_TRANSFORM_CHECK(idoms_none[b] == uintlen_t(-1));
  // unreachable blocks report ( multiple entries consistent ) :
  // from entry 0 : reachable {0,1,3} ; unreachable {2,4}
  std::vector<uintlen_t> unreachable{};
  uintlen_t count = for_each_unreachable_block<pi_version_v>(
      succs, std::vector<uintlen_t>{0},
      [&](uintlen_t block) noexcept { unreachable.push_back(block); });
  MJZ_TEST_CSR_TRANSFORM_CHECK(count == 2);
  MJZ_TEST_CSR_TRANSFORM_CHECK((unreachable == std::vector<uintlen_t>{2, 4}));
  unreachable.clear();
  count = for_each_unreachable_block<pi_version_v>(
      succs, std::vector<uintlen_t>{0, 2},
      [&](uintlen_t block) noexcept { unreachable.push_back(block); });
  MJZ_TEST_CSR_TRANSFORM_CHECK(count == 1);
  MJZ_TEST_CSR_TRANSFORM_CHECK((unreachable == std::vector<uintlen_t>{4}));
  return true;
}

static bool parallel_copy_tests() {
  { // chain a:=b , b:=c
    std::vector<std::pair<uintlen_t, uintlen_t>> pairs{{1, 2}, {2, 3}};
    std::vector<std::pair<uintlen_t, uintlen_t>> moves{};
    uintlen_t n = resolve_parallel_copies<pi_version_v>(
        uintlen_t(pairs.size()),
        [&](uintlen_t i) noexcept { return pairs[i].first; },
        [&](uintlen_t i) noexcept { return pairs[i].second; },
        [](auto &&) noexcept { return uintlen_t(99); },
        [&](edge_id_t<pi_version_v> arc, uintlen_t) noexcept {
          moves.emplace_back(arc.to, arc.from);
        },
        [](auto &&) noexcept {});
    MJZ_TEST_CSR_TRANSFORM_CHECK(n == 2);
    uint64_t mem[4] = {0, 0, 1, 2};
    for (auto &&[d, s] : moves)
      mem[d] = mem[s];
    MJZ_TEST_CSR_TRANSFORM_CHECK(mem[1] == 1 && mem[2] == 2);
  }
  { // swap a:=b , b:=a : one temp
    std::vector<std::pair<uintlen_t, uintlen_t>> pairs{{1, 2}, {2, 1}};
    std::vector<std::pair<uintlen_t, uintlen_t>> moves{};
    uintlen_t temps = 0;
    resolve_parallel_copies<pi_version_v>(
        uintlen_t(pairs.size()),
        [&](uintlen_t i) noexcept { return pairs[i].first; },
        [&](uintlen_t i) noexcept { return pairs[i].second; },
        [&](auto &&) noexcept {
          temps++;
          return uintlen_t(50 + temps);
        },
        [&](edge_id_t<pi_version_v> arc, uintlen_t) noexcept {
          moves.emplace_back(arc.to, arc.from);
        },
        [](auto &&) noexcept {});
    MJZ_TEST_CSR_TRANSFORM_CHECK(temps == 1);
    MJZ_TEST_CSR_TRANSFORM_CHECK(moves.size() == 3);
    uint64_t mem[64] = {};
    mem[1] = 11;
    mem[2] = 22;
    for (auto &&[d, s] : moves)
      mem[d] = mem[s];
    MJZ_TEST_CSR_TRANSFORM_CHECK(mem[1] == 22 && mem[2] == 11);
  }
  { // 3-cycle a:=b , b:=c , c:=a
    std::vector<std::pair<uintlen_t, uintlen_t>> pairs{{1, 2}, {2, 3}, {3, 1}};
    std::vector<std::pair<uintlen_t, uintlen_t>> moves{};
    uintlen_t temps = 0;
    resolve_parallel_copies<pi_version_v>(
        uintlen_t(pairs.size()),
        [&](uintlen_t i) noexcept { return pairs[i].first; },
        [&](uintlen_t i) noexcept { return pairs[i].second; },
        [&](auto &&) noexcept {
          temps++;
          return uintlen_t(60 + temps);
        },
        [&](edge_id_t<pi_version_v> arc, uintlen_t) noexcept {
          moves.emplace_back(arc.to, arc.from);
        },
        [](auto &&) noexcept {});
    MJZ_TEST_CSR_TRANSFORM_CHECK(temps == 1);
    MJZ_TEST_CSR_TRANSFORM_CHECK(moves.size() == 4);
    uint64_t mem[80] = {};
    mem[1] = 1;
    mem[2] = 2;
    mem[3] = 3;
    for (auto &&[d, s] : moves)
      mem[d] = mem[s];
    MJZ_TEST_CSR_TRANSFORM_CHECK(mem[1] == 2 && mem[2] == 3 && mem[3] == 1);
  }
  { // identities dropped
    std::vector<std::pair<uintlen_t, uintlen_t>> pairs{{5, 5}, {1, 2}};
    uintlen_t count = 0;
    resolve_parallel_copies<pi_version_v>(
        uintlen_t(pairs.size()),
        [&](uintlen_t i) noexcept { return pairs[i].first; },
        [&](uintlen_t i) noexcept { return pairs[i].second; },
        [](auto &&) noexcept { return uintlen_t(9); },
        [&](edge_id_t<pi_version_v>, uintlen_t) noexcept { count++; },
        [](auto &&) noexcept {});
    MJZ_TEST_CSR_TRANSFORM_CHECK(count == 1);
  }
  return true;
}

static bool edgeless_view_tests() {
  // the secondary edgeless graph view : the non-owning zero-arc face
  // of the CSR . the count form and the of-primary form agree with
  // the owning make_edgeless_graph face-by-face , the rows are all
  // empty , and the invariant holds -- with ZERO storage behind it .
  {
    // the primary : a 4-row forest the view borrows its node set from
    const std::vector<std::vector<uintlen_t>> rows{{1}, {2}, {0, 3}, {}};
    const auto primary = make_basic_forest<pi_version_v>(rows);
    const auto view = make_edgeless_view_of<pi_version_v>(primary);
    const auto owning = make_edgeless_graph<pi_version_v>(primary.node_count());
    MJZ_TEST_CSR_TRANSFORM_CHECK(view.node_count() == primary.node_count());
    MJZ_TEST_CSR_TRANSFORM_CHECK(view.node_count() == owning.node_count());
    MJZ_TEST_CSR_TRANSFORM_CHECK(view.edge_count() == 0);
    MJZ_TEST_CSR_TRANSFORM_CHECK(owning.edge_count() == 0);
    MJZ_TEST_CSR_TRANSFORM_CHECK(view.invariant());
    MJZ_TEST_CSR_TRANSFORM_CHECK(owning.invariant());
    for (uintlen_t u : view.node_index_range()) {
      MJZ_TEST_CSR_TRANSFORM_CHECK(view.begin_of_node(u) == 0);
      MJZ_TEST_CSR_TRANSFORM_CHECK(std::ranges::empty(view.range()[u]));
      MJZ_TEST_CSR_TRANSFORM_CHECK(std::ranges::empty(view.index_range()[u]));
      MJZ_TEST_CSR_TRANSFORM_CHECK(std::ranges::empty(view.get_toes_of(u)));
    }
    // the count form agrees with the of-primary form ( and the owning
    // face ) on every member the kernels read .
    const auto by_count = make_edgeless_view<pi_version_v>(uintlen_t(4));
    MJZ_TEST_CSR_TRANSFORM_CHECK(by_count.node_count() == view.node_count());
    MJZ_TEST_CSR_TRANSFORM_CHECK(by_count.edge_count() == view.edge_count());
    MJZ_TEST_CSR_TRANSFORM_CHECK(by_count.invariant());
    // the degenerate corners : zero nodes ( the invariant 's own
    // 0 == ec branch ) and the batchy/acyclic faces on an empty row
    // set ( acyclic_range stays the whole graph -- every row is a
    // singleton )
    const auto empty = make_edgeless_view<pi_version_v>(uintlen_t(0));
    MJZ_TEST_CSR_TRANSFORM_CHECK(empty.node_count() == 0);
    MJZ_TEST_CSR_TRANSFORM_CHECK(empty.edge_count() == 0);
    MJZ_TEST_CSR_TRANSFORM_CHECK(empty.invariant());
    MJZ_TEST_CSR_TRANSFORM_CHECK(std::ranges::empty(view.cyclic_range()));
  }
  { // the view AT a kernel seat : the secondary unpack forest of the
    // blocks-of-phis family -- the view and the owning graph answer
    // byte-identical phi rows ( the plain and the scc-condensed faces )
    const std::vector<std::vector<uintlen_t>> df_rows{{}, {2, 3}, {3},
                                                      {}, {3},    {2}};
    const std::vector<std::vector<uintlen_t>> wr_rows{{0}, {2}, {3}};
    const auto df = make_basic_forest<pi_version_v>(df_rows);
    const auto wr = make_basic_forest<pi_version_v>(wr_rows);
    const auto by_view = calculate_blocks_of_phis<pi_version_v>(
        df, wr, make_edgeless_view_of<pi_version_v>(wr));
    const auto by_owning = calculate_blocks_of_phis<pi_version_v>(
        df, wr, make_edgeless_graph<pi_version_v>(wr.node_count()));
    MJZ_TEST_CSR_TRANSFORM_CHECK(by_view.nodes_index == by_owning.nodes_index);
    MJZ_TEST_CSR_TRANSFORM_CHECK(by_view.edges == by_owning.edges);
    const auto by_view_scc =
        calculate_blocks_of_phis_scc_condensed<pi_version_v>(
            df, wr, make_edgeless_view_of<pi_version_v>(wr));
    const auto by_owning_scc =
        calculate_blocks_of_phis_scc_condensed<pi_version_v>(
            df, wr, make_edgeless_graph<pi_version_v>(wr.node_count()));
    MJZ_TEST_CSR_TRANSFORM_CHECK(by_view_scc.nodes_index ==
                                 by_owning_scc.nodes_index);
    MJZ_TEST_CSR_TRANSFORM_CHECK(by_view_scc.edges == by_owning_scc.edges);
  }
  return true;
}

// the compile-time story : the view is a constexpr prvalue ( the
// zeros row storage needs no runtime state ) , so the secondary seat
// is free even under constexpr evaluation .
static_assert(make_edgeless_view<pi_version_v>(uintlen_t(9)).node_count() == 9);
static_assert(make_edgeless_view<pi_version_v>(uintlen_t(9)).edge_count() == 0);
static_assert(make_edgeless_view<pi_version_v>(uintlen_t(9)).invariant());

inline int run_csr_transform_test_impl() {
  fails = 0;
  transform_tests();
  multi_entry_tests();
  parallel_copy_tests();
  edgeless_view_tests();
  std::printf("csr transform test : %s\n", fails ? "FAILED" : "PASSED");
  return fails ? 1 : 0;
}

} // namespace csr_transform_test_detail_ns

inline int run_csr_transform_test() {
  return csr_transform_test_detail_ns::run_csr_transform_test_impl();
}

} // namespace mjz::graph_ns::test_ns

#undef MJZ_TEST_CSR_TRANSFORM_CHECK

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face .
// the historical run_* spellings stay ( the callers keep compiling ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_csr_transform_test(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return run_csr_transform_test();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_csr_transform_test_FILE_
