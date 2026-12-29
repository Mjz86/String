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

// s107_csr_edge_ids_family.hpp -- THE CSR EDGE-ID FAMILY ROUND : the tiny id
// structs of csr.hpp ( the ~33-140 block ) -- bi_edge_id_t ,
// weighted_edge_id_t , weighted_bi_edge_id_t -- and their conversion family
// ( the succ / bi / weighted accessors + the explicit operators ) , fuzzed
// against an independent plain-C++ mirror of the header 's own field
// mapping -- which fields survive which conversion ( the pred_index and
// the weight drop along the way ) :
// ( s107a ) the drawn-id differential -- the succ_index / pred_index /
//   from / to / weight fields drawn through the division magic ( the junk
//   menu : in-range , 0 , n-1 , the out-of-range n+1..n+4 , the -1 ) ,
//   every conversion of the worklist applied to the drawn ids , every
//   result field checked against the drawn values in the header 's own
//   order , the explicit operators additionally cross-checked against
//   their named accessors ( the two faces agree ) ;
// ( s107b ) the dropped-field differential -- one field flipped at a time :
//   the conversions invariant under the dropped field ( a flipped
//   pred_index must not move succ ( ) / weighted ( ) / operator edge_id_t ,
//   a flipped weight must not move bi ( ) / operator bi_edge_id_t ) and
//   covariant under the kept ones ( the flipped pred_index moves the bi
//   side , the flipped weight moves the weighted side , a flipped
//   succ_index moves them all ) ;
// ( s107c ) the degenerate faces -- the weight 0 draw , the weight max
//   draw ( the all-bits word ) , the index == n-1 draw , the from == to
//   self loop -- the whole 9-conversion family over each face ( the
//   mirror unchanged : the dropped fields stay dropped at the corners ) ;
// ( s107d ) the real-edge anchor -- the ids anchored on the built CSR
//   forest 's own edges ( the ordinal edge + the forest 's own from/to
//   pair , the pred side anchored on the inverse forest 's own ordinal )
//   , the conversions preserving the anchor fields exactly.
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_csr_s107_csr_edge_ids_family_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_csr_s107_csr_edge_ids_family_FILE_

#include "../../../csr.hpp"
#include "../fuzz_common.hpp"
#include "../fuzz_graph_gen.hpp"
#include "../fuzz_oracles.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s107_csr_edge_ids_family(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  MJZ_MAYBE_UNUSED const uintlen_t n = st.n;
  std::printf("  [s107]\n");

  // the junk menu : in-range , 0 , n-1 , the out-of-range n+1..n+4 , -1
  auto draw_word = [&]() {
    const uint64_t menu = g_div.mod(rng(), 8, seed);
    if (menu == 0)
      return uintlen_t(-1);
    if (menu == 1)
      return uintlen_t(n + 1 + g_div.mod(rng(), 4, seed));
    if (menu == 2)
      return uintlen_t(n ? n - 1 : 0);
    if (menu == 3)
      return uintlen_t(0);
    return uintlen_t(g_div.mod(rng(), n ? n : 1, seed));
  };

  // ( s107a ) the drawn-id differential : every conversion of the family
  // over the drawn ids , each result field checked against the drawn
  // values ( the mirror : the succ_index rides as the edge index , the
  // pred_index and the weight drop where the header drops them )
  {
    const uintlen_t trials = uintlen_t(3 + g_div.mod(rng(), 6, seed));
    for (uintlen_t t = 0; t < trials; ++t) {
      const uintlen_t si = draw_word();
      const uintlen_t pidx = draw_word();
      const uintlen_t from = draw_word();
      const uintlen_t to = draw_word();
      const uint64_t wt = g_div.mod(rng(), uint64_t(1) << 20, seed);
      const bi_edge_id_t<pi_version_v> be{si, pidx, from, to};
      const weighted_edge_id_t<pi_version_v, uint64_t> we{si, from, to, wt};
      const weighted_bi_edge_id_t<pi_version_v, uint64_t> wbi{si, pidx, from,
                                                              to, wt};
      // bi_edge_id_t::succ ( ) : { succ_index , from , to } -- the pred_index
      // dropped
      const edge_id_t<pi_version_v> bs = be.succ();
      if (bs.index != si || bs.from != from || bs.to != to)
        fail("bi-succ-fields", seed);
      g_checks++;
      // bi_edge_id_t::operator edge_id_t : the same mapping , the two faces
      // agree
      const edge_id_t<pi_version_v> bc =
          static_cast<edge_id_t<pi_version_v>>(be);
      if (bc.index != si || bc.from != from || bc.to != to || !(bc == bs))
        fail("bi-conv-edge", seed);
      g_checks++;
      // weighted_edge_id_t::operator edge_id_t : { index , from , to } -- the
      // weight dropped
      const edge_id_t<pi_version_v> wc =
          static_cast<edge_id_t<pi_version_v>>(we);
      if (wc.index != si || wc.from != from || wc.to != to)
        fail("we-conv-edge", seed);
      g_checks++;
      // weighted_bi_edge_id_t::succ ( ) : { succ_index , from , to } -- the
      // pred_index AND the weight dropped
      const edge_id_t<pi_version_v> ws = wbi.succ();
      if (ws.index != si || ws.from != from || ws.to != to)
        fail("wbi-succ-fields", seed);
      g_checks++;
      // weighted_bi_edge_id_t::bi ( ) : the four fields , the weight dropped
      const bi_edge_id_t<pi_version_v> wb = wbi.bi();
      if (wb.succ_index != si || wb.pred_index != pidx || wb.from != from ||
          wb.to != to)
        fail("wbi-bi-fields", seed);
      g_checks++;
      // weighted_bi_edge_id_t::weighted ( ) : { succ_index , from , to , weight
      // } -- the pred_index dropped
      const weighted_edge_id_t<pi_version_v, uint64_t> ww = wbi.weighted();
      if (ww.index != si || ww.from != from || ww.to != to || ww.weight != wt)
        fail("wbi-weighted-fields", seed);
      g_checks++;
      // the three explicit operators of the weighted bi face : the mirror
      // + the agreement with the named accessors
      const bi_edge_id_t<pi_version_v> obi =
          static_cast<bi_edge_id_t<pi_version_v>>(wbi);
      if (obi.succ_index != si || obi.pred_index != pidx || obi.from != from ||
          obi.to != to || !(obi == wb))
        fail("wbi-conv-bi", seed);
      g_checks++;
      const weighted_edge_id_t<pi_version_v, uint64_t> oww =
          static_cast<weighted_edge_id_t<pi_version_v, uint64_t>>(wbi);
      if (oww.index != si || oww.from != from || oww.to != to ||
          oww.weight != wt || !(oww == ww))
        fail("wbi-conv-weighted", seed);
      g_checks++;
      const edge_id_t<pi_version_v> oe =
          static_cast<edge_id_t<pi_version_v>>(wbi);
      if (oe.index != si || oe.from != from || oe.to != to || !(oe == ws))
        fail("wbi-conv-edge", seed);
      g_checks++;
    }
  }

  // ( s107b ) the dropped-field differential : one field flipped at a
  // time -- the conversion results invariant under the dropped field ,
  // covariant under the kept ones
  {
    const uintlen_t si = draw_word();
    const uintlen_t pidx = draw_word();
    const uintlen_t from = draw_word();
    const uintlen_t to = draw_word();
    const uint64_t wt = g_div.mod(rng(), uint64_t(1) << 20, seed);
    const uintlen_t si2 = si ^ uintlen_t(1);
    const uintlen_t pidx2 = pidx ^ uintlen_t(1);
    const uint64_t wt2 = wt ^ uint64_t(1);
    const weighted_bi_edge_id_t<pi_version_v, uint64_t> base{si, pidx, from, to,
                                                             wt};
    const weighted_bi_edge_id_t<pi_version_v, uint64_t> flip_pred{si, pidx2,
                                                                  from, to, wt};
    const weighted_bi_edge_id_t<pi_version_v, uint64_t> flip_wt{si, pidx, from,
                                                                to, wt2};
    const weighted_bi_edge_id_t<pi_version_v, uint64_t> flip_si{si2, pidx, from,
                                                                to, wt};
    // the flipped pred_index : the succ side + the weighted side + the
    // edge conversions still ( the pred dropped ) , the bi side moves
    if (!(base.succ() == flip_pred.succ()) ||
        !(base.weighted() == flip_pred.weighted()) ||
        !(static_cast<edge_id_t<pi_version_v>>(base) ==
          static_cast<edge_id_t<pi_version_v>>(flip_pred)))
      fail("drop-pred-invariance", seed);
    if (base.bi() == flip_pred.bi() ||
        static_cast<bi_edge_id_t<pi_version_v>>(base) ==
            static_cast<bi_edge_id_t<pi_version_v>>(flip_pred))
      fail("drop-pred-covariance", seed);
    g_checks += 2;
    // the flipped weight : the bi side + the edge conversions still ( the
    // weight dropped ) , the weighted side moves
    if (!(base.bi() == flip_wt.bi()) ||
        !(static_cast<bi_edge_id_t<pi_version_v>>(base) ==
          static_cast<bi_edge_id_t<pi_version_v>>(flip_wt)) ||
        !(static_cast<edge_id_t<pi_version_v>>(base) ==
          static_cast<edge_id_t<pi_version_v>>(flip_wt)))
      fail("drop-weight-invariance", seed);
    if (base.weighted() == flip_wt.weighted() ||
        static_cast<weighted_edge_id_t<pi_version_v, uint64_t>>(base) ==
            static_cast<weighted_edge_id_t<pi_version_v, uint64_t>>(flip_wt))
      fail("drop-weight-covariance", seed);
    g_checks += 2;
    // the flipped succ_index : every face of the family moves ( the kept
    // field is covariant everywhere )
    if (base.succ() == flip_si.succ() || base.bi() == flip_si.bi() ||
        base.weighted() == flip_si.weighted() ||
        static_cast<edge_id_t<pi_version_v>>(base) ==
            static_cast<edge_id_t<pi_version_v>>(flip_si))
      fail("keep-succ-covariance", seed);
    g_checks++;
  }

  // ( s107c ) the degenerate faces : the whole 9-conversion family over
  // each corner , the mirror unchanged ( the dropped fields stay dropped
  // at the corners )
  {
    const auto mirror_family = [&](uintlen_t si, uintlen_t pidx, uintlen_t from,
                                   uintlen_t to, uint64_t wt) {
      const bi_edge_id_t<pi_version_v> be{si, pidx, from, to};
      const weighted_edge_id_t<pi_version_v, uint64_t> we{si, from, to, wt};
      const weighted_bi_edge_id_t<pi_version_v, uint64_t> wbi{si, pidx, from,
                                                              to, wt};
      const edge_id_t<pi_version_v> bs = be.succ();
      if (bs.index != si || bs.from != from || bs.to != to)
        fail("face-bi-succ", seed);
      const edge_id_t<pi_version_v> bc =
          static_cast<edge_id_t<pi_version_v>>(be);
      if (bc.index != si || bc.from != from || bc.to != to || !(bc == bs))
        fail("face-bi-conv", seed);
      const edge_id_t<pi_version_v> wc =
          static_cast<edge_id_t<pi_version_v>>(we);
      if (wc.index != si || wc.from != from || wc.to != to)
        fail("face-we-conv", seed);
      const edge_id_t<pi_version_v> ws = wbi.succ();
      if (ws.index != si || ws.from != from || ws.to != to)
        fail("face-wbi-succ", seed);
      const bi_edge_id_t<pi_version_v> wb = wbi.bi();
      if (wb.succ_index != si || wb.pred_index != pidx || wb.from != from ||
          wb.to != to)
        fail("face-wbi-bi", seed);
      const weighted_edge_id_t<pi_version_v, uint64_t> ww = wbi.weighted();
      if (ww.index != si || ww.from != from || ww.to != to || ww.weight != wt)
        fail("face-wbi-weighted", seed);
      const bi_edge_id_t<pi_version_v> obi =
          static_cast<bi_edge_id_t<pi_version_v>>(wbi);
      if (obi.succ_index != si || obi.pred_index != pidx || obi.from != from ||
          obi.to != to || !(obi == wb))
        fail("face-wbi-conv-bi", seed);
      const weighted_edge_id_t<pi_version_v, uint64_t> oww =
          static_cast<weighted_edge_id_t<pi_version_v, uint64_t>>(wbi);
      if (oww.index != si || oww.from != from || oww.to != to ||
          oww.weight != wt || !(oww == ww))
        fail("face-wbi-conv-weighted", seed);
      const edge_id_t<pi_version_v> oe =
          static_cast<edge_id_t<pi_version_v>>(wbi);
      if (oe.index != si || oe.from != from || oe.to != to || !(oe == ws))
        fail("face-wbi-conv-edge", seed);
      g_checks += 9;
    };
    const uintlen_t si = uintlen_t(g_div.mod(rng(), n + 5, seed));
    const uintlen_t pidx = uintlen_t(g_div.mod(rng(), n + 5, seed));
    const uintlen_t from = uintlen_t(g_div.mod(rng(), n + 5, seed));
    const uintlen_t to = uintlen_t(g_div.mod(rng(), n + 5, seed));
    const uint64_t wt = g_div.mod(rng(), uint64_t(1) << 20, seed);
    // the weight 0 face
    mirror_family(si, pidx, from, to, uint64_t(0));
    // the weight max face ( the all-bits word )
    mirror_family(si, pidx, from, to, ~uint64_t(0));
    // the index == n-1 face
    mirror_family(n ? n - 1 : 0, n ? n - 1 : 0, from, to, wt);
    // the from == to self loop face
    mirror_family(si, pidx, from, from, wt);
  }

  // ( s107d ) the real-edge anchor : the ids anchored on the built CSR
  // forest 's own edges , the conversions preserving the anchor fields
  // exactly ( the edge_id_t face == the forest 's own from/to pair )
  {
    const auto &forest = f.succs_f;
    const uintlen_t ec = forest.edge_count();
    if (ec) {
      const uintlen_t rounds = uintlen_t(1 + g_div.mod(rng(), 4, seed));
      for (uintlen_t t = 0; t < rounds; ++t) {
        const uintlen_t e = uintlen_t(g_div.mod(rng(), ec, seed));
        const auto [ff, tt] = forest.get_edge_from_to(e);
        const uint64_t wt = g_div.mod(rng(), uint64_t(1) << 16, seed);
        const bi_edge_id_t<pi_version_v> be{e, e, ff, tt};
        const weighted_edge_id_t<pi_version_v, uint64_t> we{e, ff, tt, wt};
        const weighted_bi_edge_id_t<pi_version_v, uint64_t> wbi{e, e, ff, tt,
                                                                wt};
        const edge_id_t<pi_version_v> got = wbi.succ();
        if (got.index != e || got.from != ff || got.to != tt)
          fail("anchor-succ", seed);
        if (!(static_cast<edge_id_t<pi_version_v>>(wbi) == got) ||
            !(static_cast<edge_id_t<pi_version_v>>(be) == got) ||
            !(static_cast<edge_id_t<pi_version_v>>(we) == got))
          fail("anchor-conv-edge", seed);
        const bi_edge_id_t<pi_version_v> obi =
            static_cast<bi_edge_id_t<pi_version_v>>(wbi);
        if (obi.succ_index != e || obi.pred_index != e || obi.from != ff ||
            obi.to != tt || !(obi == wbi.bi()))
          fail("anchor-conv-bi", seed);
        const weighted_edge_id_t<pi_version_v, uint64_t> oww =
            static_cast<weighted_edge_id_t<pi_version_v, uint64_t>>(wbi);
        if (oww.index != e || oww.from != ff || oww.to != tt ||
            oww.weight != wt || !(oww == wbi.weighted()))
          fail("anchor-conv-weighted", seed);
        g_checks += 4;
      }
    }
    // the pred-side anchor : the inverse forest 's own ordinal as the
    // pred_index , the succ side anchored on the forest 's own edge
    auto preds_f = forest.make_inv(n);
    const uintlen_t pec = preds_f.edge_count();
    if (ec && pec) {
      const uintlen_t pe = uintlen_t(g_div.mod(rng(), pec, seed));
      const uintlen_t e = uintlen_t(g_div.mod(rng(), ec, seed));
      const auto [ff, tt] = forest.get_edge_from_to(e);
      const bi_edge_id_t<pi_version_v> be{e, pe, ff, tt};
      const edge_id_t<pi_version_v> bs = be.succ();
      if (bs.index != e || bs.from != ff || bs.to != tt)
        fail("anchor-pred-succ", seed);
      const edge_id_t<pi_version_v> bc =
          static_cast<edge_id_t<pi_version_v>>(be);
      if (bc.index != e || bc.from != ff || bc.to != tt || !(bc == bs))
        fail("anchor-pred-conv", seed);
      g_checks += 2;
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
inline int run_test_graph_fuzz_csr_s107_csr_edge_ids_family(int argc,
                                                            char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s107_csr_edge_ids_family",
      [](fn::fuzz_state_t &st) { fn::s107_csr_edge_ids_family(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
