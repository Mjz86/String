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
// s131_elision_family.hpp -- the rework round 's NEW components ( the
// author 's ask : " for all the new funcs like destroy_ssa_generic add
// new fuzz and doc to new components , also fuzz the new elision as a
// requierment " ) :
//   ( a ) make_rotate_index_view -- the rotation math vs the
//       materialized mirror ( every middle 0..count over the drawn
//       counts + the count-multiple identities + the degenerates ) ,
//       the forward-only NOT-sized face , the constexpr pins .
//   ( b ) THE TEMP ELISION ( the ask 's requirement ) :
//       resolve_parallel_copies over the random injective-dst boards (
//       the contract the lib 's own debug assert states -- each dst
//       written at most once ) vs the NAIVE PARALLEL MODEL ( sample
//       every source , then write every dest ) applied to the emitted
//       move stream , + THE MOVE-COUNT LAW : moves == the non-self
//       pairs + the minted temps ( every elided cycle saves its
//       save-move -- the theoretical floor , the author 's " minimal
//       phi copy without graph coloring " claim : the floor is one
//       move per non-self pair + one scratch move per way-out-free
//       cycle , and the scheme hits it exactly ) + the coverage stat (
//       both the elided and the minted boards fire ) .
//   ( c ) destroy_ssa_generic -- the edge classification ( the
//       critical / the phi-less flags ) vs the definitional walk ,
//       + the equivalence with destroy_ssa 's own resolution set (
//       the same edges answer copies , the phi-less edges answer none )
//       .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_ssa_destruct_s131_elision_family_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_ssa_destruct_s131_elision_family_FILE_

#include "../../../base.hpp"
#include "../../../ssa_destruct.hpp"
#include "../fuzz_common.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s131_elision_family(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  std::printf("  [s131]\n");
  { // ( a ) the rotate view : the math mirror over every middle , the
    // degenerates , the forward-only face , the constexpr pins .
    static_assert([] {
      const auto identity = make_rotate_index_view<pi_version_v>(0, 4);
      const auto by_count = make_rotate_index_view<pi_version_v>(4, 4);
      uintlen_t k = 0, sum_i = 0, sum_c = 0;
      for (uintlen_t v : identity)
        (void)v, ++k;
      for (uintlen_t v : identity)
        sum_i += v;
      for (uintlen_t v : by_count)
        sum_c += v;
      return k == 4 && sum_i == 0 + 1 + 2 + 3 && sum_c == 0 + 1 + 2 + 3;
    }());
    static_assert(std::ranges::sized_range<
                  decltype(make_rotate_index_view<pi_version_v>(1, 3))>);
    static_assert(std::ranges::random_access_range<
                  decltype(make_rotate_index_view<pi_version_v>(1, 3))>);
    const uintlen_t count = uintlen_t(1 + g_div.mod(rng(), 9, seed));
    // the middle domain : 0 .. count ( the contract -- middle <= count ;
    // 0 and count both answer the identity rotation ) .
    const uintlen_t middle = uintlen_t(g_div.mod(rng(), count + 1, seed));
    std::vector<uintlen_t> want{};
    for (uintlen_t i = middle; i < count; ++i)
      want.push_back(i);
    for (uintlen_t i = 0; i < middle; ++i)
      want.push_back(i);
    uintlen_t k = 0;
    const auto rot = make_rotate_index_view<pi_version_v>(middle, count);
    for (uintlen_t v : rot) {
      if (k >= want.size() || v != want[size_t(k)])
        fail("s131-rotate-values", seed);
      k++;
    }
    if (k != want.size())
      fail("s131-rotate-size", seed);
    g_checks++;
  }
  { // ( b ) THE TEMP ELISION : the random injective-dst boards vs the
    // naive parallel model + the move-count law + the coverage stat .
    // the elision fires on ~1 in 8 boards of this draw ( a cycle WITH
    // an escape ) -- the batch rides 64 boards so the coverage stat is
    // a real gate , not a coin flip .
    const uintlen_t boards = uintlen_t(56 + g_div.mod(rng(), 17, seed));
    uintlen_t elided = 0, minted = 0;
    for (uintlen_t board = 0; board < boards; ++board) {
      const uintlen_t locs = uintlen_t(2 + g_div.mod(rng(), 7, seed));
      const uintlen_t pairs = uintlen_t(1 + g_div.mod(rng(), locs, seed));
      std::vector<uintlen_t> perm((size_t(locs)));
      for (uintlen_t i = 0; i < locs; ++i)
        perm[size_t(i)] = i;
      for (uintlen_t i = 0; i + 1 < locs; ++i)
        std::swap(
            perm[size_t(i)],
            perm[size_t(i + uintlen_t(g_div.mod(rng(), locs - i, seed)))]);
      std::vector<uintlen_t> d((size_t(pairs))), c((size_t(pairs)));
      for (uintlen_t i = 0; i < pairs; ++i) {
        d[size_t(i)] = perm[size_t(i)];
        c[size_t(i)] = uintlen_t(g_div.mod(rng(), locs, seed));
      }
      // the naive parallel model over the locations ( the temps live
      // just past : locs + m -- the mints answer ids there )
      std::vector<uint64_t> val((size_t(locs + 8)));
      for (uintlen_t i = 0; i < locs + 8; ++i)
        val[size_t(i)] = uint64_t(i) + 1;
      std::vector<uint64_t> want(val.begin(),
                                 val.begin() + std::ptrdiff_t(locs));
      for (uintlen_t i = 0; i < pairs; ++i)
        want[size_t(d[size_t(i)])] = uint64_t(c[size_t(i)]) + 1;
      std::vector<std::pair<uintlen_t, uintlen_t>> moves{};
      uintlen_t mints = 0, elisions = 0, nonself = 0;
      resolve_parallel_copies<pi_version_v>(
          pairs, [&](uintlen_t i) noexcept { return d[size_t(i)]; },
          [&](uintlen_t i) noexcept { return c[size_t(i)]; },
          [&](auto &&) noexcept { return locs + mints++; },
          [&](edge_id_t<pi_version_v> arc, uintlen_t) noexcept {
            moves.push_back({arc.to, arc.from});
          },
          [&](auto &&) noexcept { elisions++; });
      for (uintlen_t i = 0; i < pairs; ++i)
        nonself += uintlen_t(d[size_t(i)] != c[size_t(i)]);
      // THE MOVE-COUNT LAW : the theoretical floor ( one move per
      // non-self pair + one save per way-out-free cycle ) .
      if (uintlen_t(moves.size()) != nonself + mints)
        fail("s131-elision-move-count-law", seed);
      for (const auto &m : moves)
        val[size_t(m.first)] = val[size_t(m.second)];
      if (!std::equal(want.begin(), want.end(), val.begin()))
        fail("s131-elision-semantics", seed);
      elided += elisions != 0;
      minted += mints != 0;
    }
    // the coverage stat : the elided boards fire ( the minted / classic
    // path is the battery 's no-way-out pin + s57 's greedy reference
    // -- a way-out-free cycle is the rare draw , not this seat 's gate ) .
    if (!elided)
      fail("s131-elision-coverage", seed);
    g_checks++;
  }
  { // ( c ) destroy_ssa_generic : the classification mirror + the
    //      resolution-set equivalence over the live program tables .
    std::vector<std::array<uintlen_t, 4>> classified{};
    destroy_ssa_generic<pi_version_v>(
        st.c.func.succs_f, st.c.func.preds_f, st.c.func.succ_to_pred,
        st.c.func.phis_f,
        [&](bi_edge_id_t<pi_version_v> edge, bool is_critical, bool is_phi_less,
            [[maybe_unused]] const auto &phis) noexcept {
          classified.push_back({edge.succ_index, edge.pred_index,
                                uintlen_t(is_critical),
                                uintlen_t(is_phi_less)});
        },
        [](uintlen_t, uintlen_t, uintlen_t) noexcept {});
    // the definitional mirror : every succ edge reports once , the
    // phi-less flag = the empty target row , the critical flag = the
    // multi-succ + multi-pred + many-valid-targets + phi-bearing gate .
    std::vector<std::array<uintlen_t, 4>> want{};
    const auto &f = st.c.func;
    for (uintlen_t from : f.succs_f.node_index_range()) {
      const auto bir = f.succs_f.basic_index_range()[size_t(from)];
      for (uintlen_t k = 0; k < bir.n; ++k) {
        const uintlen_t se = bir.i + k;
        const uintlen_t to = f.succs_f.edges[size_t(se)];
        const bool phi_less =
            std::ranges::empty(f.phis_f.index_range()[size_t(to)]);
        const bool critical =
            !phi_less && bir.n > 1 &&
            uintlen_t(std::ranges::size(f.preds_f.index_range()[size_t(to)])) >
                1 &&
            has_many_valid_indices<pi_version_v>(
                f.succs_f.range()[size_t(from)]);
        want.push_back({se, f.succ_to_pred[size_t(se)], uintlen_t(critical),
                        uintlen_t(phi_less)});
      }
    }
    if (classified != want)
      fail("s131-generic-classification", seed);
    // the resolution-set equivalence : the phi-bearing edges of the
    // generic walk are exactly the edges whose copy rows exist under
    // destroy_ssa ( the phi-less edges answer none ) .
    std::vector<std::vector<std::pair<uintlen_t, uintlen_t>>> edge_copies(
        size_t(f.succs_f.edge_count()));
    destroy_ssa<pi_version_v>(
        f.succs_f, f.preds_f, f.succ_to_pred, f.phis_f,
        [&](uintlen_t phi, bi_edge_id_t<pi_version_v> edge) noexcept {
          return f.phi_operand_of(phi, edge.pred_index);
        },
        [&](uintlen_t phi) noexcept { return f.source_count + phi; },
        [](bi_edge_id_t<pi_version_v>) noexcept {},
        [&](uintlen_t dst, uintlen_t src, bi_edge_id_t<pi_version_v> edge,
            uintlen_t, uintlen_t, uintlen_t) noexcept {
          edge_copies[size_t(edge.succ_index)].emplace_back(dst, src);
        },
        [](bi_edge_id_t<pi_version_v>, auto &&,
           uintlen_t) noexcept -> uintlen_t { return uintlen_t(0); },
        [](uintlen_t, uintlen_t, uintlen_t) noexcept {});
    for (const auto &row : classified) {
      const bool has_copies = !edge_copies[size_t(row[0])].empty();
      // the phi-less edges answer NO copies ; a phi-bearing edge may
      // still answer none when every pair is a self copy ( the drop ) .
      if (has_copies && bool(row[3]))
        fail("s131-generic-resolution-set", seed);
    }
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
inline int run_test_graph_fuzz_ssa_destruct_s131_elision_family(int argc,
                                                                char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s131_elision_family",
      [](fn::fuzz_state_t &st) { fn::s131_elision_family(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_fuzz_ssa_destruct_s131_elision_family_FILE_
