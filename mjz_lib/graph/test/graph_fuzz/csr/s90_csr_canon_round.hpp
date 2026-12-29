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

// the s90 round ( the 5896cfe collect ) : the author 's new csr faces --
// canonicalize / graphize ( the in-place row compaction : sort + dedup +
// junk drop vs the junk drop alone ) against the per-row oracles , the
// predicate family ( is_graph / is_sorted_unique_graph / is_canon_graph )
// against the brute scans , get_row_of vs get_toes_of , the filtered
// builders ( filtered_make_basic_forest / both
// filtered_make_basic_inv_forest faces / filtered_range_of_range with and
// without a pred ) against the hand-filtered oracles , the span-backed
// forest through the subspan branch of the shrink hook , and the shrink
// hook 's own four faces ( resize / subspan / the user hook / the -1
// fallback ) . the degenerate shapes ( the empty graph , the lone node )
// ride the SAME lambdas as the live draw . appended , the stream stays
// put .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_csr_s90_csr_canon_round_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_csr_s90_csr_canon_round_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_graph_gen.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

// the shrink hook 's user face : a type with neither resize nor subspan
struct s90_hook_rows_t {
  uintlen_t buf[9]{};
  uintlen_t *begin() noexcept { return buf; }
  uintlen_t *end() noexcept { return buf + 9; }
};
inline void user_index_range_shrink_to_impl_(s90_hook_rows_t &obj,
                                             uintlen_t sz) noexcept {
  obj.buf[8] = sz;
}
// the -1 fallback face : no resize , no subspan , no hook
struct s90_dead_rows_t {
  uintlen_t buf[4]{};
  uintlen_t *begin() noexcept { return buf; }
  uintlen_t *end() noexcept { return buf + 4; }
};

static void s90_csr_canon_round(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  std::printf("  [s90]\n");
  // ---- the dirty multigraph : valid targets + junk targets + none_v
  // padding + dups + unsorted rows + empty rows ( the builder copies
  // rows verbatim -- the dirty content rides straight in ) ----
  const uintlen_t nbn = 2 + uintlen_t(rng() % 5);
  const uintlen_t junk_v = nbn + uintlen_t(rng() % 3);
  std::vector<std::vector<uintlen_t>> rows(nbn);
  for (uintlen_t b = 0; b < nbn; ++b) {
    const uintlen_t k = rng() % 6;
    for (uintlen_t j = 0; j < k; ++j) {
      const uintlen_t r = rng() % 4;
      rows[b].push_back(r == 0   ? uintlen_t(-1)
                        : r == 1 ? junk_v
                                 : uintlen_t(rng() % nbn));
    }
  }
  // the degenerate shapes ride the same lambdas ( the empty-dead
  // instantiation lesson )
  auto faces_ = [&](const std::vector<std::vector<uintlen_t>> &rows_in,
                    const char *tag) {
    std::printf("  [s90:%s]\n", tag);
    const uintlen_t nb = uintlen_t(rows_in.size());
    std::vector<std::vector<uintlen_t>> cw(nb), gw(nb);
    uintlen_t ce{}, ge{}, verbatim_ec{};
    for (uintlen_t b = 0; b < nb; ++b) {
      verbatim_ec += uintlen_t(rows_in[b].size());
      for (uintlen_t to : rows_in[b])
        if (to < nb)
          gw[b].push_back(to);
      ge += uintlen_t(gw[b].size());
      cw[b] = gw[b];
      std::ranges::sort(cw[b]);
      cw[b].erase(std::unique(cw[b].begin(), cw[b].end()), cw[b].end());
      ce += uintlen_t(cw[b].size());
    }
    const auto g = make_basic_forest<pi_version_v>(rows_in);
    if (g.edge_count() != verbatim_ec)
      fail("s90-ec", seed);
    g_checks++;
    // the predicate family vs the brute scans ( the verbatim-copy
    // check rides the row walk -- get_row_of IS the row )
    bool brute_graph = g.invariant();
    bool brute_canon =
        g.invariant(); // the canon verdict : sorted , parallels allowed ( the
                       // author 's 9973b94 default )
    bool brute_strict = g.invariant(); // the strict face : sorted AND unique
    for (uintlen_t b = 0; b < nb; ++b) {
      const auto &row = g.get_row_of(b);
      const std::vector<uintlen_t> row_got(row.begin(), row.end());
      const std::vector<uintlen_t> want_row(rows_in[b].begin(),
                                            rows_in[b].end());
      if (row_got != want_row)
        fail("s90-verbatim", seed);
      g_checks++;
      for (uintlen_t to : row_got)
        if (nb <= to) {
          brute_graph = false;
          brute_canon = false;
          brute_strict = false;
        }
      if (!std::ranges::is_sorted(row_got, std::less{}))
        brute_canon = false;
      if (!std::ranges::is_sorted(row_got, std::less_equal{}))
        brute_strict = false;
    }
    if (g.is_graph() != brute_graph)
      fail("s90-is-graph", seed);
    g_checks++;
    if (g.is_canon_graph() != brute_canon ||
        g.is_sorted_unique_graph() != brute_strict)
      fail("s90-is-canon", seed);
    g_checks++;
    // canonicalize : sort + dedup + junk drop , in place
    auto fc = g;
    if (fc.canonicalize() != ce)
      fail("s90-can-ec", seed);
    g_checks++;
    if (!fc.is_canon_graph() || !fc.is_graph())
      fail("s90-can-flags", seed);
    g_checks++;
    uintlen_t walk{};
    for (uintlen_t b = 0; b < nb; ++b) {
      const auto &row = fc.get_row_of(b);
      const std::vector<uintlen_t> row_got(row.begin(), row.end());
      if (row_got != cw[b])
        fail("s90-can-row", seed);
      g_checks++;
      walk += uintlen_t(row_got.size());
    }
    if (walk != ce)
      fail("s90-can-walk", seed);
    g_checks++;
    // graphize : the junk drop alone ( dups and order stay )
    auto fg = g;
    if (fg.graphize() != ge)
      fail("s90-graphize-ec", seed);
    g_checks++;
    if (!fg.is_graph())
      fail("s90-graphize-flag", seed);
    g_checks++;
    for (uintlen_t b = 0; b < nb; ++b) {
      const auto &row = fg.get_row_of(b);
      const std::vector<uintlen_t> row_got(row.begin(), row.end());
      if (row_got != gw[b])
        fail("s90-graphize-row", seed);
      g_checks++;
    }
    // the span-backed forest : the subspan branch of the shrink hook
    std::vector<uintlen_t> raw_edges(g.edges.begin(), g.edges.end());
    std::vector<uintlen_t> raw_idx(g.nodes_index.begin(), g.nodes_index.end());
    basic_forest_t<pi_version_v, std::span<uintlen_t>> sf{
        std::span<uintlen_t>(raw_edges), std::span<uintlen_t>(raw_idx)};
    if (sf.canonicalize() != ce)
      fail("s90-span-ec", seed);
    g_checks++;
    for (uintlen_t b = 0; b < nb; ++b) {
      const auto &row = sf.get_row_of(b);
      const std::vector<uintlen_t> row_got(row.begin(), row.end());
      if (row_got != cw[b])
        fail("s90-span-row", seed);
      g_checks++;
    }
    // the filtered builders : the none_v default pred + the explicit pred
    std::vector<std::vector<uintlen_t>> kept_rows(nb);
    for (uintlen_t b = 0; b < nb; ++b)
      for (uintlen_t to : rows_in[b])
        if (to != uintlen_t(-1))
          kept_rows[b].push_back(to);
    const auto ff = filtered_make_basic_forest<pi_version_v>(rows_in);
    const auto ffw = make_basic_forest<pi_version_v>(kept_rows);
    if (ff.edges != ffw.edges || ff.nodes_index != ffw.nodes_index)
      fail("s90-filtered-forest", seed);
    g_checks++;
    // the no-count inv face : the default none_v pred rides the face
    // ( rows keep their none_v padding , drop only the junk -- the
    // transpose indexes rows by target , junk targets must not ride )
    std::vector<std::vector<uintlen_t>> pad_rows(nb);
    for (uintlen_t b = 0; b < nb; ++b)
      for (uintlen_t to : rows_in[b])
        if (to != uintlen_t(-1) && to < nb)
          pad_rows[b].push_back(to);
    for (uintlen_t b = 0; b < nb; ++b)
      for (uintlen_t to : rows_in[b])
        if (to == uintlen_t(-1) && pad_rows[b].size() < 4)
          pad_rows[b].push_back(to);
    const auto ffi = filtered_make_basic_inv_forest<pi_version_v>(pad_rows);
    std::vector<std::vector<uintlen_t>> pad_kept(nb);
    for (uintlen_t b = 0; b < nb; ++b)
      for (uintlen_t to : pad_rows[b])
        if (to != uintlen_t(-1))
          pad_kept[b].push_back(to);
    const auto ffiw = make_basic_inv_forest<pi_version_v>(pad_kept);
    if (ffi.edges != ffiw.edges || ffi.nodes_index != ffiw.nodes_index)
      fail("s90-filtered-inv", seed);
    g_checks++;
    // the counted inv face : the < node_count pred drops the junk too
    const auto ffi2 = filtered_make_basic_inv_forest<pi_version_v>(rows_in, nb);
    std::vector<std::vector<uintlen_t>> cnt_rows(nb);
    for (uintlen_t b = 0; b < nb; ++b)
      for (uintlen_t to : rows_in[b])
        if (to < nb)
          cnt_rows[b].push_back(to);
    const auto ffi2w = make_basic_inv_forest<pi_version_v>(cnt_rows, nb);
    if (ffi2.edges != ffi2w.edges || ffi2.nodes_index != ffi2w.nodes_index)
      fail("s90-filtered-inv-count", seed);
    g_checks++;
    // filtered_range_of_range : the default none_v pred face
    {
      std::vector<uintlen_t> flat{}, want{};
      for (uintlen_t x : filtered_range_of_range(rows_in) | std::views::join)
        flat.push_back(x);
      for (auto &&r : kept_rows)
        for (uintlen_t x : r)
          want.push_back(x);
      if (flat != want)
        fail("s90-filtered-rr", seed);
      g_checks++;
    }
  };
  faces_(rows, "s90-live");
  faces_(std::vector<std::vector<uintlen_t>>{}, "s90-empty");
  faces_(std::vector<std::vector<uintlen_t>>{{}}, "s90-lone");
  faces_(std::vector<std::vector<uintlen_t>>{{0, uintlen_t(-1)},
                                             {uintlen_t(-1)},
                                             {2, 2, uintlen_t(-1)}},
         "s90-sentinel");
  // ---- the shrink hook 's own four faces ----
  {
    std::vector<uintlen_t> vec{9, 8, 7, 6, 5};
    index_range_shrink_to_impl_(vec, 3);
    if (vec != std::vector<uintlen_t>{9, 8, 7})
      fail("s90-shrink-resize", seed);
    g_checks++;
    uintlen_t buf[4] = {1, 2, 3, 4};
    std::span<uintlen_t> sp{buf, 4};
    index_range_shrink_to_impl_(sp, 2);
    if (sp.data() != buf || sp.size() != 2 || sp[1] != 2)
      fail("s90-shrink-subspan", seed);
    g_checks++;
    s90_hook_rows_t hooked{};
    index_range_shrink_to_impl_(hooked, 5);
    if (hooked.buf[8] != 5)
      fail("s90-shrink-user-hook", seed);
    g_checks++;
    s90_dead_rows_t dead{};
    if (index_range_shrink_to_impl_(dead, 2) != -1)
      fail("s90-shrink-fallback", seed);
    g_checks++;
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
inline int run_test_graph_fuzz_csr_s90_csr_canon_round(int argc, char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s90_csr_canon_round",
      [](fn::fuzz_state_t &st) { fn::s90_csr_canon_round(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
