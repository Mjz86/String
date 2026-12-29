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
// the s76 round : the 883c987 re-take 's new faces go under the
// fuzzer -- the callbacked iterated dominance frontiers ( idf.hpp )
// against the old canonical engine + the brute closure , the
// rewritten phi-block family ( ssa.hpp ) against the old plural
// engine , the entry / exit callback face of the dominance
// intervals ( search.hpp ) against an independent row-order DFS
// with the timers pinned to the arrays , and the unary + on the
// four edge-id types ( csr.hpp ) -- the copies the callbacks now
// receive . appended , the stream stays put .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_idf_s76_callbacked_idf_intervals_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_idf_s76_callbacked_idf_intervals_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

// ---------- the callbacked IDF kernel ( idf.hpp ) ----------
// the stream ( node , emission index ) vs the old canonical engine
// 's sorted row : same closure set , same count , the emission
// indices a bijection , and the self-cleaning buffer contract the
// cross-row reuse rides ( the second run answers on the same buffer
// without re-zeroing ) . junk defs ( -1 , past the end ) ride the
// enqueue guard like the s46e round .
static void s76a_callbacked_idf(fuzz_state_t &st) {
  std::printf("  [s76a]\n");
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  const uintlen_t n = st.n;
  const auto &df = f.df_;
  std::vector<uintlen_t> defs{};
  const uintlen_t dcount = uintlen_t(g_div.mod(rng(), n + 1, seed));
  for (uintlen_t k = 0; k < dcount; ++k)
    defs.push_back(uintlen_t(g_div.mod(rng(), n + 2, seed)));
  if (g_div.mod(rng(), 3, seed) == 0 && !defs.empty())
    defs[0] = g_div.mod(rng(), 4, seed) == 0 ? uintlen_t(-1) : uintlen_t(n + 3);
  // the old canonical engine : the sorted row ( the honest oracle )
  const auto want =
      calculate_iterated_dominance_frontiers_given_dominance_frontiers<
          pi_version_v>(df, defs);
  // the new callbacked engine : the stream + the count
  std::vector<uintlen_t> buf(n, 0);
  std::vector<uintlen_t> got_nodes{}, got_counts{};
  const uintlen_t got_count =
      calculate_iterated_dominance_frontiers_given_dominance_frontiers_callbacked<
          pi_version_v>(buf, df, defs,
                        [&](uintlen_t node, uintlen_t which) noexcept {
                          got_nodes.push_back(node);
                          got_counts.push_back(which);
                        });
  if (got_count != uintlen_t(want.size()))
    fail("s76a-count", seed);
  if (got_nodes.size() != want.size())
    fail("s76a-stream-size", seed);
  // the stream is a permutation of the old sorted row
  std::vector<uintlen_t> sorted_got(got_nodes);
  std::sort(sorted_got.begin(), sorted_got.end());
  if (sorted_got != want)
    fail("s76a-set", seed);
  // the emission indices : exactly 0 .. count-1 , once each
  std::vector<uintlen_t> sorted_counts(got_counts);
  std::sort(sorted_counts.begin(), sorted_counts.end());
  for (uintlen_t i = 0; i < sorted_counts.size(); ++i)
    if (sorted_counts[i] != i)
      fail("s76a-emission-ids", seed);
  // the self-cleaning contract : the buffer is all zero on return
  for (uintlen_t i = 0; i < n; ++i)
    if (buf[i] != uintlen_t(0))
      fail("s76a-zero-out", seed);
  // the cross-row reuse : a second def set on the SAME buffer (
  // no re-zero ) -- the contract for_each_phi_block_of_var rides
  std::vector<uintlen_t> defs2{};
  const uintlen_t dcount2 = uintlen_t(g_div.mod(rng(), n + 1, seed));
  for (uintlen_t k = 0; k < dcount2; ++k)
    defs2.push_back(uintlen_t(g_div.mod(rng(), n + 2, seed)));
  if (g_div.mod(rng(), 3, seed) == 0 && !defs2.empty())
    defs2[0] = uintlen_t(n + 7);
  const auto want2 =
      calculate_iterated_dominance_frontiers_given_dominance_frontiers<
          pi_version_v>(df, defs2);
  std::vector<uintlen_t> got2{};
  const uintlen_t got_count2 =
      calculate_iterated_dominance_frontiers_given_dominance_frontiers_callbacked<
          pi_version_v>(
          buf, df, defs2,
          [&](uintlen_t node, uintlen_t) noexcept { got2.push_back(node); });
  std::vector<uintlen_t> sorted_got2(got2);
  std::sort(sorted_got2.begin(), sorted_got2.end());
  if (got_count2 != uintlen_t(want2.size()) || sorted_got2 != want2)
    fail("s76a-reuse", seed);
  for (uintlen_t i = 0; i < n; ++i)
    if (buf[i] != uintlen_t(0))
      fail("s76a-reuse-zero-out", seed);
  g_checks++;
}

// ---------- the rewritten phi-block family ( ssa.hpp ) ----------
// the new singular face 's ( var , block ) stream vs the old plural
// engine 's per-row spans : the same pair set , the same total .
// then calculate_blocks_of_phis vs the CSR the old plural engine
// builds : the rows as sets ( the in-row order changed -- the
// discovery order replaced the sorted canonical one ) , the
// nodes_index and the row count stable .
static void s76b_phi_block_streams(fuzz_state_t &st) {
  std::printf("  [s76b]\n");
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  const auto &df = f.df_;
  const auto &wb = f.write_blocks_f;
  // the old plural engine : per-row sorted spans
  std::vector<std::vector<uintlen_t>> old_rows{};
  const uintlen_t old_total = for_each_phi_blocks_of_var<pi_version_v>(
      df, wb, make_edgeless_view_of<pi_version_v>(wb),
      [&](uintlen_t, std::span<uintlen_t> row) noexcept {
        old_rows.emplace_back(row.begin(), row.end());
      });
  // the new singular face : the stream , collected per var
  const uintlen_t var_count = wb.node_count();
  std::vector<std::vector<uintlen_t>> new_rows{size_t(var_count)};
  const uintlen_t new_total = for_each_phi_block_of_var<pi_version_v>(
      df, wb, make_edgeless_view_of<pi_version_v>(wb),
      [&](uintlen_t var, uintlen_t block) noexcept {
        if (var < var_count)
          new_rows[size_t(var)].push_back(block);
      });
  if (old_total != new_total)
    fail("s76b-total", seed);
  if (old_rows.size() != new_rows.size())
    fail("s76b-rows", seed);
  for (uintlen_t v = 0; v < old_rows.size() && v < new_rows.size(); ++v) {
    std::vector<uintlen_t> a(old_rows[size_t(v)]);
    std::vector<uintlen_t> b(new_rows[size_t(v)]);
    std::sort(a.begin(), a.end());
    std::sort(b.begin(), b.end());
    if (a != b)
      fail("s76b-set", seed);
  }
  // calculate_blocks_of_phis vs the plural-engine CSR reference :
  // the row spans as sets , the nodes_index stable
  const auto got = calculate_blocks_of_phis<pi_version_v>(
      df, wb, make_edgeless_view_of<pi_version_v>(wb));
  if (got.nodes_index.size() != old_rows.size())
    fail("s76b-csr-rows", seed);
  for (uintlen_t v = 0; v < old_rows.size() && v < got.nodes_index.size();
       ++v) {
    const uintlen_t row_begin = got.nodes_index[v];
    const uintlen_t row_end = v + 1 < got.nodes_index.size()
                                  ? got.nodes_index[v + 1]
                                  : got.edge_count();
    std::vector<uintlen_t> b(got.edges.begin() + std::ptrdiff_t(row_begin),
                             got.edges.begin() + std::ptrdiff_t(row_end));
    std::sort(b.begin(), b.end());
    std::vector<uintlen_t> a(old_rows[size_t(v)]);
    std::sort(a.begin(), a.end());
    if (a != b)
      fail("s76b-csr-set", seed);
    if (row_begin != row_end && b.size() != old_rows[size_t(v)].size())
      fail("s76b-csr-row-size", seed);
  }
  g_checks++;
}

// ---------- the entry / exit callback face ( search.hpp ) ----------
// the callbacked intervals vs an independent row-order DFS : the
// same begin / end arrays , the entry timer == begin [ node ] and
// the exit timer == end [ node ] ( the callbacks receive the values
// that land in the arrays ) , a valid forest walk ( every node
// entered once before its exit , the stack discipline holds ) ,
// the depth == 1 + the strict-dominator chain length ( 0 for the
// -1 unreachable singles ) , and the depth variant 's row matches
// the entry depth . the plain 5-param face ( the dummy-callback
// wrapper ) must answer the same arrays .
static void s76c_interval_callbacks(fuzz_state_t &st) {
  std::printf("  [s76c]\n");
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  const uintlen_t n = st.n;
  const auto &forest = f.dom_forest_;
  const auto &idoms = f.idoms_;
  const auto rows = forest.range();
  // the reference : a plain row-order DFS with the same timer
  // discipline ( ++timer at entry , ++timer at exit ) , the roots
  // taken in id order , the filter the kernel 's own ( self-root
  // or the -1 single ) , the depth = 1 + the idom chain length .
  std::vector<uintlen_t> ref_begin(n, 0), ref_end(n, 0), ref_depth(n, 0);
  {
    struct frame_t {
      uintlen_t node, child;
    };
    std::vector<frame_t> stack{};
    uintlen_t timer{};
    auto dfs = [&](uintlen_t root) noexcept {
      if (ref_begin[root])
        return;
      ref_begin[root] = ++timer;
      stack.push_back({root, 0});
      while (!stack.empty()) {
        frame_t &fr = stack.back();
        const uintlen_t v = fr.node;
        if (fr.child < uintlen_t(std::ranges::size(rows[v]))) {
          const uintlen_t c = rows[v][intlen_t(fr.child++)];
          if (!ref_begin[c]) {
            ref_begin[c] = ++timer;
            ref_depth[c] = ref_depth[v] + 1;
            stack.push_back({c, 0});
          }
          continue;
        }
        ref_end[v] = ++timer;
        stack.pop_back();
      }
    };
    for (uintlen_t v = 0; v < n; ++v) {
      if (idoms[v] == v)
        ref_depth[v] = 1;
      else if (idoms[v] == uintlen_t(-1))
        ref_depth[v] = 0;
    }
    // the walk roots are the kernel 's own filter : the self roots
    // and the -1 singles ( the non roots descend from them ) .
    for (uintlen_t v = 0; v < n; ++v)
      if (idoms[v] == v || idoms[v] == uintlen_t(-1))
        dfs(v);
    // the chain reference for the rest : 1 + the parent 's depth
    for (uintlen_t v = 0; v < n; ++v)
      if (idoms[v] != v && idoms[v] != uintlen_t(-1))
        ref_depth[v] = ref_depth[idoms[v]] + 1;
  }
  // the callbacked kernel : one interleaved event stream
  // ( is_exit , node , depth , timer ) in firing order
  struct ev_t {
    bool is_exit{};
    uintlen_t node{}, depth{}, timer{};
  };
  std::vector<ev_t> stream{};
  std::vector<uintlen_t> got_begin(n, 0), got_end(n, 0);
  const uintlen_t timer =
      calculate_dominance_intervals_given_dominators_and_forest<pi_version_v>(
          got_begin, got_end, forest, idoms, std::views::iota(uintlen_t(), n),
          [&](uintlen_t node, uintlen_t depth, uintlen_t t) noexcept {
            stream.push_back({false, node, depth, t});
          },
          [&](uintlen_t node, uintlen_t depth, uintlen_t t) noexcept {
            stream.push_back({true, node, depth, t});
          });
  // every node is entered and exited exactly once : 2n events
  if (stream.size() != size_t(2 * n))
    fail("s76c-once", seed);
  if (timer != 2 * n)
    fail("s76c-timer", seed);
  std::vector<uintlen_t> enter_count(n, 0), exit_count(n, 0);
  std::vector<uintlen_t> open{};
  for (const ev_t &ev : stream) {
    const uintlen_t v = ev.node;
    if (v >= n)
      continue;
    if (!ev.is_exit) {
      if (++enter_count[v] != 1)
        fail("s76c-enter-once", seed);
      open.push_back(v);
      // the entry timer IS the value that lands in begin [ v ]
      if (got_begin[v] != ev.timer)
        fail("s76c-entry-timer", seed);
      if (ev.depth != ref_depth[v])
        fail("s76c-depth", seed);
      continue;
    }
    if (++exit_count[v] != 1)
      fail("s76c-exit-once", seed);
    // the stack discipline : an exit closes the currently open node
    if (open.empty() || open.back() != v)
      fail("s76c-stack", seed);
    open.pop_back();
    // the exit timer IS the value that lands in end [ v ]
    if (got_end[v] != ev.timer)
      fail("s76c-exit-timer", seed);
    if (ev.depth != ref_depth[v])
      fail("s76c-exit-depth", seed);
  }
  for (uintlen_t v = 0; v < n; ++v) {
    if (got_begin[v] != ref_begin[v] || got_end[v] != ref_end[v])
      fail("s76c-intervals", seed);
  }
  // the depth variant : the row + the same intervals
  std::vector<uintlen_t> dep_begin(n, 0), dep_end(n, 0), dep_row(n, 0);
  calculate_dominance_intervals_and_depth_given_dominators_and_forest<
      pi_version_v>(dep_begin, dep_end, dep_row, forest, idoms,
                    std::views::iota(uintlen_t(), n));
  for (uintlen_t v = 0; v < n; ++v) {
    if (dep_row[v] != ref_depth[v] || dep_begin[v] != ref_begin[v] ||
        dep_end[v] != ref_end[v])
      fail("s76c-depth-row", seed);
  }
  // the plain 5-param face ( the dummy-callback wrapper ) : the
  // same arrays ( the callbacks must not change the walk )
  std::vector<uintlen_t> plain_begin(n, 0), plain_end(n, 0);
  calculate_dominance_intervals_given_dominators_and_forest<pi_version_v>(
      plain_begin, plain_end, forest, idoms, std::views::iota(uintlen_t(), n));
  for (uintlen_t v = 0; v < n; ++v)
    if (plain_begin[v] != ref_begin[v] || plain_end[v] != ref_end[v])
      fail("s76c-plain", seed);
  g_checks++;
}

// ---------- the unary + on the edge-id types ( csr.hpp ) ----------
// the four types ' operator+ : a prvalue copy ( the same type ,
// equal value , independent storage -- a scribbled copy leaves the
// original intact ) . the callbacks now receive +ids , so the
// copies are what the clients keep .
static void s76d_unary_plus_copies(fuzz_state_t &st) {
  std::printf("  [s76d]\n");
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  auto eids = f.succs_f.edge_range();
  const uintlen_t n = st.n;
  for (uintlen_t u = 0; u < n; ++u)
    for (const auto eid : eids[u]) {
      const auto b = eid.with_pred(+eid.index);
      const auto w = eid.with_weight(+int64_t(eid.to));
      const auto wb = w.with_pred(+eid.from);
      // edge_id_t
      {
        const edge_id_t<pi_version_v> id = eid;
        static_assert(std::is_same_v<decltype(+id), edge_id_t<pi_version_v>>);
        const auto c = +id;
        if (!(c == id))
          fail("s76d-edge-eq", seed);
        auto mut = +id;
        mut.index = ~uintlen_t(0);
        if (mut.index != ~uintlen_t(0) || id.index == ~uintlen_t(0))
          fail("s76d-edge-copy", seed);
      }
      // bi_edge_id_t
      {
        const bi_edge_id_t<pi_version_v> id = b;
        static_assert(
            std::is_same_v<decltype(+id), bi_edge_id_t<pi_version_v>>);
        if (!(+id == id))
          fail("s76d-bi-eq", seed);
        auto mut = +id;
        mut.pred_index = ~uintlen_t(0);
        if (mut.pred_index != ~uintlen_t(0) || id.pred_index == ~uintlen_t(0))
          fail("s76d-bi-copy", seed);
      }
      // weighted_edge_id_t
      {
        const weighted_edge_id_t<pi_version_v, int64_t> id = w;
        static_assert(
            std::is_same_v<decltype(+id),
                           weighted_edge_id_t<pi_version_v, int64_t>>);
        if (!(+id == id))
          fail("s76d-w-eq", seed);
        auto mut = +id;
        mut.weight = ~int64_t(0);
        if (mut.weight != ~int64_t(0) || id.weight == ~int64_t(0))
          fail("s76d-w-copy", seed);
      }
      // weighted_bi_edge_id_t
      {
        const weighted_bi_edge_id_t<pi_version_v, int64_t> id = wb;
        static_assert(
            std::is_same_v<decltype(+id),
                           weighted_bi_edge_id_t<pi_version_v, int64_t>>);
        if (!(+id == id))
          fail("s76d-wb-eq", seed);
        auto mut = +id;
        mut.weight = ~int64_t(0);
        if (mut.weight != ~int64_t(0) || id.weight == ~int64_t(0))
          fail("s76d-wb-copy", seed);
      }
    }
  g_checks++;
}

static void s76_callbacked_idf_intervals(fuzz_state_t &st) {
  s76a_callbacked_idf(st);
  s76b_phi_block_streams(st);
  s76c_interval_callbacks(st);
  s76d_unary_plus_copies(st);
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
inline int run_test_graph_fuzz_idf_s76_callbacked_idf_intervals(int argc,
                                                                char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s76_callbacked_idf_intervals",
      [](fn::fuzz_state_t &st) { fn::s76_callbacked_idf_intervals(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_fuzz_idf_s76_callbacked_idf_intervals_FILE_
