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
SOFTWARE.*/

// s105_dominator_pred_family.hpp -- THE PRED FAMILY ROUND ( the edeb2af
// ask batch + the adbb745 ruling ) : the predicate-driven dominator faces
// -- calculate_dominators_from_vroot_pred_impl ( the virtual root rides the
// views , the entries never materialized ) + the from_entries-like family
// + the post family , every member in the 2 forms ( range-of-range vs
// CSR , the CSR faces using the ror faces under the hood ) , fuzzed with
// THE GARBAGE EDGES ( the adbb745 skip rule : connection_node >=
// total_node_count ) :
// ( s105a ) the dom differential -- the ror face over the raw rows + the
//   CSR face over the forests + the value face , all three against the
//   s1 reference ( the same want-mapping : the virtual root maps to the
//   node itself , the unreached stay -1 ) ;
// ( s105b ) the post differential -- the same three faces of the post
//   family against the REVERSED-graph reference ( my own oracle instance
//   over the transposed rows + the drawn exits ) + the range post family
//   cross-checked ( the 4th face ) ;
// ( s105c ) THE GARBAGE EDGES -- junk rows on BOTH sides ( the -1 + the
//   out-of-range values n+1..n+4 + the huge bit ) , the idoms identical
//   to the clean draw 's ( the skip rule owns the junk ) ;
// ( s105d ) the append face -- the pre-filled ret keeps its prefix , the
//   idoms land after the offset ( the ret_offset contract ) ;
// ( s105e ) the empty-board draw -- no entry satisfies the predicate ,
//   every idom stays -1 ( the root row all garbage , no crash , the
//   oracle 's own empty-entries arm agrees ) .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_dom_s105_dominator_pred_family_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_dom_s105_dominator_pred_family_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_oracles.hpp"
#include "../fuzz_state.hpp"

#include "../dom/s01_dominators_from_entries.hpp"
#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s105_dominator_pred_family(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  MJZ_MAYBE_UNUSED const uintlen_t n = st.n;
  MJZ_MAYBE_UNUSED auto &ref = st.ref;
  std::printf("  [s105]\n");

  // the transposed pred rows ( my own independent transpose )
  std::vector<std::vector<uintlen_t>> pred_rows(n);
  for (uintlen_t u = 0; u < n; ++u)
    for (uintlen_t v : c.raw_succs[size_t(u)])
      if (v < n)
        pred_rows[size_t(v)].push_back(u);

  // the entry flags ( the predicate 's own board )
  std::vector<uint8_t> entry_flag(n, 0);
  for (uintlen_t e : c.entries)
    entry_flag[size_t(e)] = 1;
  auto is_entry = [&](uintlen_t b) noexcept { return !!entry_flag[size_t(b)]; };

  // ( s105a ) the dom differential : the ror + the CSR + the value faces
  std::vector<uintlen_t> clean_idp{};
  {
    std::vector<uintlen_t> idp{}; // the ror face ( the raw rows )
    calculate_dominators_from_entries_pred<pi_version_v>(
        idp, is_entry, c.raw_succs, pred_rows);
    auto preds_f = f.succs_f.make_inv(n); // the CSR pred forest
    std::vector<uintlen_t> idc{};         // the CSR face
    calculate_dominators_from_entries_pred<pi_version_v>(idc, is_entry,
                                                         f.succs_f, preds_f);
    auto val = calculate_dominators_from_entries_pred<pi_version_v>( // value
        is_entry, f.succs_f, preds_f);
    for (uintlen_t b = 0; b < n; ++b) {
      uintlen_t want = uintlen_t(-1);
      if (ref.idom[size_t(b)] != uintlen_t(-1))
        want = (ref.idom[size_t(b)] == ref.root) ? b : ref.idom[size_t(b)];
      if (idp[size_t(b)] != want)
        fail("pred-family-ror", seed);
      if (idc[size_t(b)] != want)
        fail("pred-family-csr", seed);
      if (val[size_t(b)] != want)
        fail("pred-family-value", seed);
      g_checks += 3;
    }
    clean_idp = idp;
  }

  // ( s105b ) the post differential : the same three faces + the range
  // post family , all against the reversed-graph oracle
  {
    std::vector<uintlen_t> exits{};
    for (uintlen_t b = 0; b < n; ++b)
      if (c.raw_succs[size_t(b)].empty())
        exits.push_back(b);
    if (g_div.mod(rng(), 4, seed) == 0)
      exits.clear(); // the empty-exits draw
    std::vector<uint8_t> exit_flag(n, 0);
    for (uintlen_t e : exits)
      exit_flag[size_t(e)] = 1;
    auto is_exit = [&](uintlen_t b) noexcept { return !!exit_flag[size_t(b)]; };

    ref_dominators_t post_ref(pred_rows, exits);
    auto preds_f = f.succs_f.make_inv(n);
    std::vector<uintlen_t> pp{}; // the ror face ( the swap inside )
    calculate_post_dominators_from_exits_pred<pi_version_v>(
        pp, is_exit, c.raw_succs, pred_rows);
    std::vector<uintlen_t> pc{}; // the CSR face
    calculate_post_dominators_from_exits_pred<pi_version_v>(pc, is_exit,
                                                            f.succs_f, preds_f);
    auto pv = calculate_post_dominators_from_exits_pred<pi_version_v>(
        is_exit, f.succs_f, preds_f);
    auto pr =
        calculate_post_dominators_from_exits<pi_version_v>(exits, f.succs_f);
    for (uintlen_t b = 0; b < n; ++b) {
      uintlen_t want = uintlen_t(-1);
      if (post_ref.idom[size_t(b)] != uintlen_t(-1))
        want = (post_ref.idom[size_t(b)] == post_ref.root)
                   ? b
                   : post_ref.idom[size_t(b)];
      if (pp[size_t(b)] != want)
        fail("post-pred-ror", seed);
      if (pc[size_t(b)] != want)
        fail("post-pred-csr", seed);
      if (pv[size_t(b)] != want)
        fail("post-pred-value", seed);
      if (pr[size_t(b)] != want)
        fail("post-range-family", seed);
      g_checks += 4;
    }
  }

  // ( s105c ) the garbage edges : junk rows on BOTH sides , the idoms
  // identical to the clean draw 's ( the >= total_node_count skip rule )
  {
    std::vector<std::vector<uintlen_t>> junk_succs = c.raw_succs;
    std::vector<std::vector<uintlen_t>> junk_preds = pred_rows;
    for (uintlen_t b = 0; b < n; ++b) {
      if (g_div.mod(rng(), 3, seed) != 0)
        continue;
      // the junk menu : -1 , n+1 , n+2 , the huge bit ( all >= the
      // extended total n+1 -- the virtual root 's own index n is NOT
      // garbage , a real edge to it stays legal )
      junk_succs[size_t(b)].push_back(uintlen_t(-1));
      junk_succs[size_t(b)].push_back(n + 1);
      junk_preds[size_t(b)].push_back(n + 2);
      junk_preds[size_t(b)].push_back(uintlen_t(1)
                                      << (sizeof(uintlen_t) * 8 - 1));
    }
    std::vector<uintlen_t> junk_idp{};
    calculate_dominators_from_entries_pred<pi_version_v>(
        junk_idp, is_entry, junk_succs, junk_preds);
    for (uintlen_t b = 0; b < n; ++b) {
      if (junk_idp[size_t(b)] != clean_idp[size_t(b)])
        fail("pred-garbage", seed);
      g_checks++;
    }
    // the CSR face over junk forests too ( the garbage rides the CSR
    // rows the same way -- the junk pred forest built straight from my
    // own junk rows , make_inv over junk targets would itself be UB )
    auto junk_forest = make_basic_forest<pi_version_v>(junk_succs);
    auto junk_preds_f = make_basic_forest<pi_version_v>(junk_preds);
    std::vector<uintlen_t> junk_idc{};
    calculate_dominators_from_entries_pred<pi_version_v>(
        junk_idc, is_entry, junk_forest, junk_preds_f);
    for (uintlen_t b = 0; b < n; ++b) {
      if (junk_idc[size_t(b)] != clean_idp[size_t(b)])
        fail("pred-garbage-csr", seed);
      g_checks++;
    }
  }

  // ( s105d ) the append face : the pre-filled ret keeps its prefix ,
  // the idoms land after the offset
  {
    std::vector<uintlen_t> pre{0xabc, 0xabd, 0xabe};
    calculate_dominators_from_entries_pred<pi_version_v>(
        pre, is_entry, c.raw_succs, pred_rows);
    if (pre.size() != 3 + n)
      fail("pred-append-size", seed);
    if (pre[0] != 0xabc || pre[1] != 0xabd || pre[2] != 0xabe)
      fail("pred-append-prefix", seed);
    g_checks += 2;
    for (uintlen_t b = 0; b < n; ++b) {
      if (pre[3 + b] != clean_idp[size_t(b)])
        fail("pred-append-tail", seed);
      g_checks++;
    }
  }

  // ( s105e ) the empty-board draw : no entry satisfies the predicate
  {
    std::vector<uintlen_t> none{};
    calculate_dominators_from_entries_pred<pi_version_v>(
        none, [](uintlen_t) noexcept { return false; }, c.raw_succs, pred_rows);
    for (uintlen_t b = 0; b < n; ++b) {
      if (none[size_t(b)] != uintlen_t(-1))
        fail("pred-empty-board", seed);
      g_checks++;
    }
  }
}

} // namespace fuzz_ns
} // namespace graph_fuzz_detail_ns
} // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : a TU per fuzz
// file , every main = int run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv)
// with _ being / . the cmake wrapper ( the generated tus/<slug>.cpp )
// calls this face ; the driver rides fuzz_seat_main.hpp . the
// monolith graph_fuzz.hpp keeps the byte-identical campaign .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_fuzz_dom_s105_dominator_pred_family(int argc,
                                                              char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s105_dominator_pred_family", [](fn::fuzz_state_t &st) {
        fn::s01_dominators_from_entries(st); // the s1 round 's filler : st.ref
        fn::s105_dominator_pred_family(st);
      });
}
} // namespace mjz::graph_ns::test_ns

#endif
