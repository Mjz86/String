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
// the s89 round : THE UNPACK-SEEDED PLACEMENT -- the two-range IDF
// faces ( the b7b49ab follow-up ask : one range of ordinary seeds ,
// one range of unpack writes , both plain index ranges ) . the contract
// pinned : the answer is IDF ( D u U ) u U -- the unpack blocks seed
// the walk AND are emitted as phi sites themselves ( the qhi unpacks ,
// the edge-defined vars ' forced phis ) , with the out-of-range skip
// and the duplicate dedup riding the seed discipline . the oracles :
// ( a ) the definition closure -- the brute DF rows ( the reference
// dominance , s03 's own oracle shape ) walked from D u U , then the
// u U union ; ( b ) the algebraic identity -- the ONE-RANGE callbacked
// kernel over concat ( D , U ) with the u U union . the faces ridden :
// the plain two-range kernel , the vector twin , the callbacked twin
// ( the returned count == the callback rides ) , the scc-condensed
// twin ( the member expansion ) , the blocks-of-phis / phis-of-block
// families with the aligned unpack forest , the for_each pair , and
// the default-empty third param 's back-compat identity . appended ,
// the stream stays put .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_idf_s89_unpack_seeded_placement_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_idf_s89_unpack_seeded_placement_FILE_

#include "../../../ssa.hpp"
#include "../fuzz_common.hpp"
#include "../fuzz_state.hpp"

#include "../dom/s01_dominators_from_entries.hpp"
#include "../fuzz_seat_main.hpp"
#include "../ssa/s04_rename.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s89_unpack_seeded_placement(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = c.func;
  MJZ_MAYBE_UNUSED const uintlen_t n = st.n;
  MJZ_MAYBE_UNUSED auto &ref = st.ref;
  MJZ_MAYBE_UNUSED auto &rr = st.rr;
  std::printf("  [s89]\n");
  {
    // the brute DF rows ( the definition oracle , s03 's own shape ) .
    std::vector<std::vector<uintlen_t>> preds(n);
    for (uintlen_t u = 0; u < n; ++u)
      for (uintlen_t v : c.raw_succs[size_t(u)])
        preds[size_t(v)].push_back(u);
    std::vector<std::set<uintlen_t>> brute_df(n);
    for (uintlen_t y = 0; y < n; ++y)
      for (uintlen_t p : preds[size_t(y)])
        for (uintlen_t x = 0; x < n; ++x) {
          if (!ref.dominates(x, p))
            continue;
          if (x != y && ref.dominates(x, y))
            continue;
          brute_df[size_t(x)].insert(y);
        }
    // the random unpack rows : per var a handful of blocks , the
    // duplicates and the out-of-range entries sprinkled in ( the
    // tolerance discipline : the seed guard + the bit dedup ) .
    std::vector<std::vector<uintlen_t>> unpack_rows(f.var_count);
    for (uintlen_t v = 0; v < f.var_count; ++v) {
      const uintlen_t ucount = uintlen_t(g_div.mod(rng(), n + 1, seed));
      for (uintlen_t k = 0; k < ucount; ++k) {
        uintlen_t u = uintlen_t(g_div.mod(rng(), n + 2, seed));
        if (g_div.mod(rng(), 11, seed) == 0)
          u = uintlen_t(-1);
        if (g_div.mod(rng(), 5, seed) == 0 && u < n)
          unpack_rows[size_t(v)].push_back(u); // a duplicate
        unpack_rows[size_t(v)].push_back(u);
      }
    }
    const auto unpacks_f = make_basic_forest<pi_version_v>(unpack_rows);
    const auto an =
        calculate_strongly_connected_components_canon_analysis<pi_version_v>(
            f.df_);
    // the families once per shape ( the per-var rows then compared
    // below ) .
    const auto phis_new = calculate_blocks_of_phis<pi_version_v>(
        f.df_, f.write_blocks_f, unpacks_f);
    const auto phis_cond = calculate_blocks_of_phis_scc_condensed<pi_version_v>(
        f.df_, f.write_blocks_f, unpacks_f);
    const auto phis_old = calculate_blocks_of_phis<pi_version_v>(
        f.df_, f.write_blocks_f,
        make_edgeless_view_of<pi_version_v>(f.write_blocks_f));
    for (uintlen_t v = 0; v < f.var_count; ++v) {
      const auto write_row = f.write_blocks_f.range()[v];
      const std::vector<uintlen_t> D{write_row.begin(), write_row.end()};
      const std::vector<uintlen_t> &Uv = unpack_rows[size_t(v)];
      std::set<uintlen_t> U{};
      for (uintlen_t u : Uv)
        if (u < n)
          U.insert(u);
      std::vector<uintlen_t> DU{D};
      DU.insert(DU.end(), U.begin(), U.end());
      // oracle ( a ) : the definition closure over the brute DF ,
      // walked from D u U ( the seeds walk , only frontier-found
      // nodes join -- brute_idf 's discipline ) , then the u U union .
      std::set<uintlen_t> want_a = U;
      {
        std::vector<uintlen_t> work{DU};
        std::set<uintlen_t> visited{};
        for (uintlen_t head = 0; head < work.size(); ++head)
          for (uintlen_t y : brute_df[size_t(work[head])])
            if (visited.insert(y).second)
              work.push_back(y);
        for (uintlen_t y : visited)
          want_a.insert(y);
      }
      // oracle ( b ) : the algebraic identity -- the one-range kernel
      // over concat ( D , U ) with the u U union .
      std::set<uintlen_t> want_b = U;
      {
        std::vector<uintlen_t> buf(n, 0);
        calculate_iterated_dominance_frontiers_given_dominance_frontiers_callbacked<
            pi_version_v>(
            buf, f.df_, DU,
            [&](uintlen_t node, uintlen_t) noexcept { want_b.insert(node); });
      }
      if (want_a != want_b) {
        fail("unpack-placement-oracles", seed);
      }
      g_checks++;
      // the plain two-range kernel ( the buffer face ) .
      {
        std::vector<uintlen_t> buf(n, 0);
        const uintlen_t count =
            calculate_iterated_dominance_frontiers_given_dominance_frontiers<
                pi_version_v>(buf, f.df_, D, Uv);
        std::set<uintlen_t> got{buf.begin(), buf.begin() + intlen_t(count)};
        if (got != want_a) {
          fail("unpack-placement-plain", seed);
          if (g_dump)
            std::printf("  var %u : got %zu want %zu\n", unsigned(v),
                        got.size(), want_a.size());
        }
        g_checks++;
      }
      // the vector twin .
      {
        const auto idf =
            calculate_iterated_dominance_frontiers_given_dominance_frontiers<
                pi_version_v>(f.df_, D, Uv);
        std::set<uintlen_t> got{idf.begin(), idf.end()};
        if (got != want_a)
          fail("unpack-placement-vector", seed);
        g_checks++;
      }
      // the callbacked twin : the set + the returned count == the
      // callback rides .
      {
        std::vector<uintlen_t> buf(n, 0);
        std::set<uintlen_t> got{};
        uintlen_t rides{};
        const uintlen_t count =
            calculate_iterated_dominance_frontiers_given_dominance_frontiers_callbacked<
                pi_version_v>(buf, f.df_, D, Uv,
                              [&](uintlen_t node, uintlen_t idx) noexcept {
                                got.insert(node);
                                rides = idx + 1;
                              });
        if (count != want_a.size() || rides != count || got != want_a) {
          fail("unpack-placement-callbacked", seed);
        }
        g_checks++;
      }
      // the scc-condensed twin ( the member expansion ) .
      {
        std::vector<uintlen_t> buf(2 * n, 0);
        std::set<uintlen_t> got{};
        calculate_iterated_dominance_frontiers_given_dominance_frontiers_callbacked_scc_condensed<
            pi_version_v>(buf, an, D, Uv,
                          [&](uintlen_t scc, uintlen_t) noexcept {
                            for (uintlen_t m : an.sccs.range()[scc])
                              got.insert(m);
                          });
        if (got != want_a)
          fail("unpack-placement-condensed", seed);
        g_checks++;
      }
      // the families : the aligned unpack forest , the per-var row .
      {
        std::set<uintlen_t> got{phis_new.range()[v].begin(),
                                phis_new.range()[v].end()};
        if (got != want_a)
          fail("unpack-placement-blocks-of-phis", seed);
        g_checks++;
      }
      {
        std::set<uintlen_t> got{phis_cond.range()[v].begin(),
                                phis_cond.range()[v].end()};
        if (got != want_a)
          fail("unpack-placement-blocks-of-phis-condensed", seed);
        g_checks++;
      }
      // the for_each pair with the unpack forest .
      {
        std::set<uintlen_t> fe_blocks{};
        std::set<uintlen_t> fe_singles{};
        std::ignore = for_each_phi_blocks_of_var<pi_version_v>(
            f.df_, f.write_blocks_f, unpacks_f,
            [&](uintlen_t vi, std::span<uintlen_t> blocks) noexcept {
              if (vi == v)
                fe_blocks.insert(blocks.begin(), blocks.end());
            });
        std::ignore = for_each_phi_block_of_var<pi_version_v>(
            f.df_, f.write_blocks_f, unpacks_f,
            [&](uintlen_t vi, uintlen_t block) noexcept {
              if (vi == v)
                fe_singles.insert(block);
            });
        if (fe_blocks != want_a || fe_singles != want_a)
          fail("unpack-placement-for-each", seed);
        g_checks++;
      }
      // the back-compat identity : the default-empty third param is
      // the pre-unpack family answer ( the one-range closure ) .
      {
        std::set<uintlen_t> want_old{};
        {
          std::vector<uintlen_t> buf(n, 0);
          calculate_iterated_dominance_frontiers_given_dominance_frontiers_callbacked<
              pi_version_v>(buf, f.df_, D,
                            [&](uintlen_t node, uintlen_t) noexcept {
                              want_old.insert(node);
                            });
        }
        std::set<uintlen_t> got{phis_old.range()[v].begin(),
                                phis_old.range()[v].end()};
        if (got != want_old)
          fail("unpack-placement-back-compat", seed);
        g_checks++;
      }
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
inline int run_test_graph_fuzz_idf_s89_unpack_seeded_placement(int argc,
                                                               char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s89_unpack_seeded_placement", [](fn::fuzz_state_t &st) {
        fn::s01_dominators_from_entries(st); // the s1 round 's filler : st.ref
        fn::s04_rename(st);                  // the s4 round 's filler : st.rr
        fn::s89_unpack_seeded_placement(st);
      });
}
} // namespace mjz::graph_ns::test_ns

#endif
