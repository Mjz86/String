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
#include <cstdio>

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
  treversal_result_t<pi_version_v> succs{};
  succs.nodes_index = {0, 2, 3, 4, 4};
  succs.edges = {1, 2, 3, 3, 0};
  // transform_remap : the fix branch's count changing transform . the
  // old_to_new node map is INPUT ( old -> new or -1 , one to one/none ) ,
  // the return is ( new forest , new_to_old ) , and edge_mapping fires
  // only for SURVIVING edges ( old edge -> new edge with all six ids :
  // old_edge , new_edge , old_src , new_src , old_dest , new_dest ) ,
  // in NEW edge order .
  // map : 0->0 , 1 dropped , 2->1 , 3->2 , 4 dropped .
  std::vector<std::pair<uintlen_t, uintlen_t>> kept_edges{};
  auto [kept, new_to_old] = succs.transform_remap(
      std::vector<uintlen_t>{0, uintlen_t(-1), 1, 2, uintlen_t(-1)},
      [&](uintlen_t old_e, uintlen_t new_e, uintlen_t old_s, uintlen_t new_s,
          uintlen_t old_d, uintlen_t new_d) noexcept {
        kept_edges.emplace_back(old_e, new_e);
        std::ignore = +old_s;
        std::ignore = +new_s;
        std::ignore = +old_d;
        std::ignore = +new_d;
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
      [](uintlen_t, uintlen_t, uintlen_t, uintlen_t, uintlen_t,
         uintlen_t) noexcept {});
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
      [](uintlen_t, uintlen_t, uintlen_t, uintlen_t, uintlen_t,
         uintlen_t) noexcept {});
  MJZ_TEST_CSR_TRANSFORM_CHECK(roundtrip.node_count() == 3);
  MJZ_TEST_CSR_TRANSFORM_CHECK((roundtrip.edges == kept.edges));
  MJZ_TEST_CSR_TRANSFORM_CHECK(
      (rt_new_to_old == std::vector<uintlen_t>{0, 1, 2}));
  // filter_edges : the callback fires for EVERY edge with the would be
  // new edge id and decides keep ( true ) / drop ( false ) :
  {
    uintlen_t dropped_edges = 0;
    auto filtered = succs.filter_edges(
        [&](uintlen_t old_e, uintlen_t, uintlen_t from, uintlen_t to) noexcept {
          const bool keep = from + to != 4;
          if (!keep)
            dropped_edges++;
          std::ignore = +old_e;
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
        [&](uintlen_t, uintlen_t, uintlen_t from, uintlen_t to) noexcept {
          return keep_flag[from] && keep_flag[to];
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
  treversal_result_t<pi_version_v> succs{};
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
        [&](uintlen_t dst, uintlen_t src, uintlen_t, uintlen_t) noexcept {
          moves.emplace_back(dst, src);
        });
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
        [&](uintlen_t dst, uintlen_t src, uintlen_t, uintlen_t) noexcept {
          moves.emplace_back(dst, src);
        });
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
        [&](uintlen_t dst, uintlen_t src, uintlen_t, uintlen_t) noexcept {
          moves.emplace_back(dst, src);
        });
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
        [&](uintlen_t, uintlen_t, uintlen_t, uintlen_t) noexcept { count++; });
    MJZ_TEST_CSR_TRANSFORM_CHECK(count == 1);
  }
  return true;
}

inline int run_csr_transform_test_impl() {
  fails = 0;
  transform_tests();
  multi_entry_tests();
  parallel_copy_tests();
  std::printf("csr transform test : %s\n", fails ? "FAILED" : "PASSED");
  return fails ? 1 : 0;
}

} // namespace csr_transform_test_detail_ns

inline int run_csr_transform_test() {
  return csr_transform_test_detail_ns::run_csr_transform_test_impl();
}

} // namespace mjz::graph_ns::test_ns

#undef MJZ_TEST_CSR_TRANSFORM_CHECK

#endif // MJZ_SRC_GRAPH_TEST_csr_transform_test_FILE_
