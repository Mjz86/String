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
// THE UNPACK / DUMMY-PHI VERIFICATION ROUND ( the edge-defined vars ask ) :
// a phi with just ONE arg ( a "dummy phi" -- the qhi unpack : the
// edge-specific value of a var , defined at a single-pred block that no
// iterated dominance frontier ever reaches ) and phis sitting at NON-IDF
// blocks in general , verified END TO END through the real engines --
// the two-range placement , the rename engine 's seat stream , the uninit
// face , the destruction 's per-edge copies , and the semantic equivalence
// of the SSA form and the destructed form on every path .
//
// the cfg ( the qhi shape -- the multi-exit instruction + its unpack
// homes ) :
//
//   B0 ( entry )                x := 7
//    |
//   BF ( the multi-exit )       reads x ( the branch condition -- the
//    / \                          "call" whose outputs are per-edge )
//   v   v   ( the normal edge ) ( the throw edge )
//  Un ( single-pred )     Ut ( single-pred )   <- THE UNPACK HOMES : the
//   print x ; y := 10      print x ; y := 20     one-arg dummy phis live
//    |                      |                    HERE ( never in IDF )
//    v______________________v
//   BM ( the merge )           print x ; print y   <- the ordinary merge
//    |                                                phis ( IDF-reached )
//   ( exit )
//
// the answer this round pins ( the ask : " is the new edge definition
// type of shit actually correct in ssa renamer , and callback thingy ,
// also ssa destruction ... both already handles phi with one arg , and
// phi on non iterated dominance frontier , right ? " ) :
//   - the PLACEMENT ( the callback thingy ) : the two-range face
//     IDF ( D u U ) u U puts x 's phis at EXACTLY { Un , Ut , BM } --
//     the unpack homes forced in FIRST ( the discovery order ) , the
//     ordinary merge riding the walk . a single-pred block is in NO
//     block 's DF ( X dom the only pred => X strictly dom the block ) ,
//     so without the U range the unpack homes are unreachable to
//     placement -- the u U term is load-bearing , and the round pins
//     both spellings ( plain buffer + the family faces ) .
//   - the RENAME : the engine is placement- and arity-agnostic -- the
//     one-arg phi fires set_phi_slot EXACTLY ONCE ( its single in-edge )
//     , becomes the reaching def below its home ( the print inside Un
//     reads the UNPACK PHI 's own source , not B0 's write ) , and
//     feeds the merge phi ( BM 's x-phi operands are the unpack phis '
//     sources , one per arm -- the chain B0 -> unpack -> merge ) .
//   - the UNINIT FACE : the only report is the merge phi 's own entry
//     ( y , the conservative idom-side report -- y IS defined on every
//     path but the dom-tree walk enters BM from BF , not through the
//     arms ) ; NO operand reports anywhere ( every seeded operand is
//     defined ) .
//   - the DESTRUCTION : destroy_ssa is per-edge and placement-agnostic
//     -- the one-arg phis resolve as single-pair copies ( no cycles , no
//     temps ) on their own edges . THE CRITICAL-EDGE GATE ANSWERS
//     " does it need adjustments " : the classical rule ( fan-out source
//     AND multi-pred target AND multi-dest ) fires NOTHING here -- the
//     unpack edge BF->Un has a fan-out source but a SINGLE-PRED target ,
//     so the kernel 's hint stays silent ( the copies have a safe home
//     at the TO-block 's head -- nothing else enters ) . an adapter
//     that places unsplit-edge moves at the FROM-block 's end ( the lox
//     discipline -- sound today because IDF-placed phis only sit at
//     multi-pred blocks ) is NOT sound for unpack homes : it must
//     either ride the to-head placement or pre-split . the lib 's own
//     calculate_edge_splits IS the conservative pre-split ( fan-out
//     source + phi-bearing target , regardless of the target 's pred
//     count -- the rule asymmetry is deliberate ) and the round pins it
//     minting the BF->Un / BF->Ut split blocks .
//   - the UNREACHABLE PRED ( BU -> BM appended ) : the rename walk
//     never visits BU , so its edge carries NO operand ( -1 -- the
//     unseeded entry ) ; the destructed form still matches ( the edge
//     never executes ) ; the uninit face reports NOTHING for it ( the
//     dom-tree walk cannot see unreachable pred edges -- consistent
//     with the destruct test 's own B6 face ) .

#ifndef MJZ_SRC_GRAPH_TEST_ssa_unpack_test_FILE_
#define MJZ_SRC_GRAPH_TEST_ssa_unpack_test_FILE_

#include "ssa_pipeline.hpp"

namespace mjz::graph_ns::test_ns {
namespace ssa_unpack_test_detail_ns {

using namespace pi_ns;

static int fails = 0;
#define MJZ_TEST_SSA_UNPACK_CHECK(cond)                                        \
  do {                                                                         \
    if (!(cond)) {                                                             \
      std::printf("FAIL %s : %d\n", #cond, __LINE__);                          \
      fails++;                                                                 \
    }                                                                          \
  } while (0)

// the block names ( stable ids for the whole round )
inline constexpr uintlen_t B0 = 0; // the entry
inline constexpr uintlen_t BF = 1; // the multi-exit "call"
inline constexpr uintlen_t Un = 2; // the normal-path unpack home ( 1 pred )
inline constexpr uintlen_t Ut = 3; // the throw-path unpack home ( 1 pred )
inline constexpr uintlen_t BM = 4; // the merge ( 2 preds )
inline constexpr uintlen_t x = 0;  // the "superposed" var
inline constexpr uintlen_t y = 1;  // the ordinary var

static pi_func_t make_unpack_func() {
  pi_func_t f{};
  f.node_count = 5;
  f.var_count = 2;
  f.entries = {B0};
  f.succs = {{BF}, {Un, Ut}, {BM}, {BM}, {}};
  using ev = pi_event_t;
  f.events = {
      /* B0 */ {ev{0, x, false, true, op_const_v, 7}},
      /* BF */ {ev{1, x, true, false, op_branch_v, 0}},
      /* Un */
      {ev{2, x, true, false, op_print_v, 0},
       ev{3, y, false, true, op_const_v, 10}},
      /* Ut */
      {ev{4, x, true, false, op_print_v, 0},
       ev{5, y, false, true, op_const_v, 20}},
      /* BM */
      {ev{6, x, true, false, op_print_v, 0},
       ev{7, y, true, false, op_print_v, 0}},
  };
  f.build();
  return f;
}

// the hand phi forest : the one-arg dummy phis at the single-pred homes ,
// the ordinary merges at BM . global phi ids ( block-major rows ) :
//   p0 = Un 's x ( the normal unpack ) , p1 = Ut 's x ( the throw unpack )
//   p2 = BM 's x ( the merge ) , p3 = BM 's y ( the ordinary merge )
static traversal_result_t<pi_version_v>
make_unpack_phi_forest(uintlen_t node_count) {
  std::vector<std::vector<uintlen_t>> rows(node_count);
  rows[Un] = {x};
  rows[Ut] = {x};
  rows[BM] = {x, y};
  return make_basic_forest<pi_version_v>(rows);
}

static bool run_unpack_tests() {
  pi_func_t f = make_unpack_func();
  const uintlen_t n = f.node_count;
  const uintlen_t p0 = 0, p1 = 1, p2 = 2, p3 = 3; // the global phi ids
  const uintlen_t sc = f.source_count;            // 8 : the event sources

  // ---- THE PLACEMENT ( the callback thingy ) : IDF ( D u U ) u U ----
  // the unpack forest ( the frontend 's own rows : which blocks unpack
  // which var ) -- x is edge-defined on the two homes , y is ordinary .
  {
    std::vector<std::vector<uintlen_t>> unpack_rows(f.var_count);
    unpack_rows[x] = {Un, Ut};
    const auto unpacks_f = make_basic_forest<pi_version_v>(unpack_rows);
    const auto placed = calculate_blocks_of_phis<pi_version_v>(
        f.df_, f.write_blocks_f, unpacks_f);
    const auto placed_rows = placed.range();
    // x : the unpack homes FIRST ( the discovery order : the u U term )
    // , then the merge the walk reaches -- [ Un , Ut , BM ] .
    const std::vector<uintlen_t> want_x{Un, Ut, BM};
    const std::vector<uintlen_t> got_x{placed_rows[x].begin(),
                                       placed_rows[x].end()};
    MJZ_TEST_SSA_UNPACK_CHECK(got_x == want_x);
    // y : the ordinary answer , untouched by the empty unpack row .
    const std::vector<uintlen_t> want_y{BM};
    const std::vector<uintlen_t> got_y{placed_rows[y].begin(),
                                       placed_rows[y].end()};
    MJZ_TEST_SSA_UNPACK_CHECK(got_y == want_y);
    // the inverted twin agrees ( the block-major spelling the rename
    // and the destruct actually ride ) .
    const auto placed_inv = placed.make_inv(n);
    const auto hand = make_unpack_phi_forest(n);
    for (uintlen_t b = 0; b < n; ++b) {
      const std::vector<uintlen_t> got{placed_inv.range()[b].begin(),
                                       placed_inv.range()[b].end()};
      const std::vector<uintlen_t> want{hand.range()[b].begin(),
                                        hand.range()[b].end()};
      MJZ_TEST_SSA_UNPACK_CHECK(got == want);
    }
    // the one-range back-compat : no unpacks , the pre-unpack answer .
    const auto plain = calculate_blocks_of_phis<pi_version_v>(
        f.df_, f.write_blocks_f,
        make_edgeless_view_of<pi_version_v>(f.write_blocks_f));
    const std::vector<uintlen_t> plain_x{plain.range()[x].begin(),
                                         plain.range()[x].end()};
    MJZ_TEST_SSA_UNPACK_CHECK(plain_x.empty()); // x writes only at B0
    const std::vector<uintlen_t> plain_y{plain.range()[y].begin(),
                                         plain.range()[y].end()};
    MJZ_TEST_SSA_UNPACK_CHECK(plain_y == want_y);
  }

  // ---- the hand forest rides the rest of the round ----
  f.phis_f = make_unpack_phi_forest(n);
  f.rename();

  // ---- THE RENAME : the one-arg phis fire exactly one slot ----
  {
    MJZ_TEST_SSA_UNPACK_CHECK(
        f.slot_fire_count.at({p0, f.succs_f.basic_index_range()[BF].i + 0}) ==
        1);
    MJZ_TEST_SSA_UNPACK_CHECK(
        f.slot_fire_count.at({p1, f.succs_f.basic_index_range()[BF].i + 1}) ==
        1);
    MJZ_TEST_SSA_UNPACK_CHECK(
        f.slot_fire_count.at({p2, f.succs_f.basic_index_range()[Un].i}) == 1);
    MJZ_TEST_SSA_UNPACK_CHECK(
        f.slot_fire_count.at({p2, f.succs_f.basic_index_range()[Ut].i}) == 1);
    MJZ_TEST_SSA_UNPACK_CHECK(
        f.slot_fire_count.at({p3, f.succs_f.basic_index_range()[Un].i}) == 1);
    MJZ_TEST_SSA_UNPACK_CHECK(
        f.slot_fire_count.at({p3, f.succs_f.basic_index_range()[Ut].i}) == 1);
    MJZ_TEST_SSA_UNPACK_CHECK(f.slot_fire_count.size() == 6);
  }
  // ---- THE RENAME : the operand chain ( B0 -> unpack -> merge ) ----
  {
    // the pred edge of `to` coming from `from` ( the global pred id )
    auto pred_edge_of = [&](uintlen_t from, uintlen_t to) noexcept {
      for (uintlen_t pe : f.preds_f.index_range()[to])
        if (f.preds_f.edges[pe] == from)
          return pe;
      return uintlen_t(-1);
    };
    const uintlen_t bf_un = pred_edge_of(BF, Un);
    const uintlen_t bf_ut = pred_edge_of(BF, Ut);
    const uintlen_t un_bm = pred_edge_of(Un, BM);
    const uintlen_t ut_bm = pred_edge_of(Ut, BM);
    MJZ_TEST_SSA_UNPACK_CHECK(bf_un != uintlen_t(-1));
    MJZ_TEST_SSA_UNPACK_CHECK(bf_ut != uintlen_t(-1));
    MJZ_TEST_SSA_UNPACK_CHECK(un_bm != uintlen_t(-1));
    MJZ_TEST_SSA_UNPACK_CHECK(ut_bm != uintlen_t(-1));
    // the unpack phis ' SINGLE operands : the reaching def at the edge
    // source ( the engine 's own answer -- the qhi frontend 's slot
    // override replaces it with the per-edge value INSIDE its tables
    // adapter , the engine stays the walk ) .
    MJZ_TEST_SSA_UNPACK_CHECK(f.phi_operand_of(p0, bf_un) == 0);
    MJZ_TEST_SSA_UNPACK_CHECK(f.phi_operand_of(p1, bf_ut) == 0);
    // the merge phi 's operands : the UNPACK PHIS ' own sources ( the
    // chain : the merge selects between the two edge values ) .
    MJZ_TEST_SSA_UNPACK_CHECK(f.phi_operand_of(p2, un_bm) == sc + p0);
    MJZ_TEST_SSA_UNPACK_CHECK(f.phi_operand_of(p2, ut_bm) == sc + p1);
    // the ordinary var 's merge : the arm writes .
    MJZ_TEST_SSA_UNPACK_CHECK(f.phi_operand_of(p3, un_bm) == 3);
    MJZ_TEST_SSA_UNPACK_CHECK(f.phi_operand_of(p3, ut_bm) == 5);
  }
  // ---- THE RENAME : the dummy phi IS the reaching def below its home ----
  {
    // the branch cond at BF reads B0 's write ; the prints inside the
    // homes read the UNPACK PHIS ; the prints at BM read the merges .
    MJZ_TEST_SSA_UNPACK_CHECK(f.read_reach_of(BF, 0) == 0);
    MJZ_TEST_SSA_UNPACK_CHECK(f.read_reach_of(Un, 0) == sc + p0);
    MJZ_TEST_SSA_UNPACK_CHECK(f.read_reach_of(Ut, 0) == sc + p1);
    MJZ_TEST_SSA_UNPACK_CHECK(f.read_reach_of(BM, 0) == sc + p2);
    MJZ_TEST_SSA_UNPACK_CHECK(f.read_reach_of(BM, 1) == sc + p3);
    // the phi ENTRY reaches : the idom-side defs ( the conservative
    // face -- y has no def on the idom chain to BM , so its merge
    // reports uninit AT ITS OWN ENTRY even though every path writes it
    // -- the documented engine behavior , the B1 v2 precedent ) .
    MJZ_TEST_SSA_UNPACK_CHECK(f.phi_entry_reach.at(p0) == 0);
    MJZ_TEST_SSA_UNPACK_CHECK(f.phi_entry_reach.at(p1) == 0);
    MJZ_TEST_SSA_UNPACK_CHECK(f.phi_entry_reach.at(p2) == 0);
    MJZ_TEST_SSA_UNPACK_CHECK(f.phi_entry_reach.at(p3) == uintlen_t(-1));
  }
  // ---- THE UNINIT FACE : only the merge 's own entry reports ----
  {
    std::vector<std::array<uintlen_t, 4>> reports{};
    std::vector<uintlen_t> scratch{};
    const uintlen_t nrep = for_each_maybe_uninitialized_read<pi_version_v>(
        scratch, f.var_count, f.source_count, f.source_count, f.idoms_,
        f.dom_forest_, f.succs_f, f.preds_f, f.succ_to_pred, f.phis_f, f.events,
        /*on_uninitialized_read*/
        [&](uintlen_t, uintlen_t, uintlen_t, uintlen_t) noexcept {
          reports.push_back({0, 0, 0, 0});
        },
        /*on_uninitialized_phi_operand*/
        [&](uintlen_t, bi_edge_id_t<pi_version_v>, uintlen_t,
            uintlen_t) noexcept { reports.push_back({1, 0, 0, 0}); },
        /*on_uninitialized_phi_entry*/
        [&](uintlen_t phi, uintlen_t, uintlen_t) noexcept {
          reports.push_back({2, phi, 0, 0});
        });
    MJZ_TEST_SSA_UNPACK_CHECK(nrep == 1);
    MJZ_TEST_SSA_UNPACK_CHECK(reports.size() == 1);
    MJZ_TEST_SSA_UNPACK_CHECK(reports[0][0] == 2 && reports[0][1] == p3);
  }
  // ---- THE DESTRUCTION : the per-edge copies + the critical gate ----
  const auto edge_copies = f.destroy();
  {
    auto copies_of = [&](uintlen_t from, uintlen_t to) noexcept {
      const uintlen_t se = [&] {
        for (uintlen_t e : f.succs_f.index_range()[from])
          if (f.succs_f.edges[e] == to)
            return e;
        return uintlen_t(-1);
      }();
      return std::pair{se, (se == uintlen_t(-1))
                               ? std::vector<std::pair<uintlen_t, uintlen_t>>{}
                               : edge_copies[se]};
    };
    // the unpack edges : ONE copy each ( the one-arg phi -- a single
    // pair , no cycle , no temp ) , keyed on the fan-out source .
    const auto [un_e, un_c] = copies_of(BF, Un);
    const auto [ut_e, ut_c] = copies_of(BF, Ut);
    MJZ_TEST_SSA_UNPACK_CHECK(un_e != uintlen_t(-1) && un_c.size() == 1);
    MJZ_TEST_SSA_UNPACK_CHECK((un_c[0] == std::pair{sc + p0, uintlen_t(0)}));
    MJZ_TEST_SSA_UNPACK_CHECK(ut_e != uintlen_t(-1) && ut_c.size() == 1);
    MJZ_TEST_SSA_UNPACK_CHECK((ut_c[0] == std::pair{sc + p1, uintlen_t(0)}));
    // the merge edges : the unpack phis feed the x merge , the arm
    // writes feed the y merge ( two pairs each , no cycle ) .
    const auto [bn_e, bn_c] = copies_of(Un, BM);
    const auto [bt_e, bt_c] = copies_of(Ut, BM);
    MJZ_TEST_SSA_UNPACK_CHECK(bn_e != uintlen_t(-1) && bn_c.size() == 2);
    MJZ_TEST_SSA_UNPACK_CHECK(bt_e != uintlen_t(-1) && bt_c.size() == 2);
    // the pair ORDER inside one edge is the resolver 's own ( the
    // assignment graph sorts by source id -- the cross-pair order is
    // irrelevant , the pairs are parallel and their dsts are distinct )
    // : check the two pairs as a set .
    {
      const std::vector<std::pair<uintlen_t, uintlen_t>> want_bn{
          {sc + p2, sc + p0}, {sc + p3, uintlen_t(3)}};
      const std::vector<std::pair<uintlen_t, uintlen_t>> want_bt{
          {sc + p2, sc + p1}, {sc + p3, uintlen_t(5)}};
      MJZ_TEST_SSA_UNPACK_CHECK(std::ranges::is_permutation(bn_c, want_bn));
      MJZ_TEST_SSA_UNPACK_CHECK(std::ranges::is_permutation(bt_c, want_bt));
    }
    // the entry edge carries nothing ( BF has no phis of its own ) .
    const auto [en_e, en_c] = copies_of(B0, BF);
    MJZ_TEST_SSA_UNPACK_CHECK(en_c.empty());
  }
  // ---- THE CRITICAL GATE : silent on the unpack edges ( the rule ) ----
  // the classical rule ( fan-out source AND multi-pred target AND
  // multi-dest ) fires NOTHING on this cfg : the unpack homes are
  // single-pred targets , so the BF->Un / BF->Ut copies have a safe
  // home at the TO-block 's head . an adapter placing unsplit-edge
  // moves at the FROM 's end must pre-split first -- see the splits
  // check below .
  // ---- THE PRE-SPLIT : calculate_edge_splits IS unpack-ready ----
  {
    std::vector<uintlen_t> has_phi(n, 0);
    for (uintlen_t b = 0; b < n; ++b)
      has_phi[b] = std::ranges::empty(f.phis_f.index_range()[b]) ? 0 : 1;
    std::vector<std::pair<uintlen_t, uintlen_t>> split_edges{};
    std::vector<std::pair<uintlen_t, uintlen_t>> plain_edges{};
    const uintlen_t new_count = calculate_edge_splits<pi_version_v>(
        f.succs_f, has_phi,
        [&](edge_id_t<pi_version_v> e, uintlen_t) noexcept {
          split_edges.emplace_back(e.from, e.to);
        },
        [&](edge_id_t<pi_version_v> e) noexcept {
          plain_edges.emplace_back(e.from, e.to);
        });
    // BOTH fan-out edges into the phi homes split ( the target 's pred
    // count does NOT gate the pre-split -- the conservative rule ) .
    MJZ_TEST_SSA_UNPACK_CHECK(new_count == n + 2);
    MJZ_TEST_SSA_UNPACK_CHECK(split_edges.size() == 2);
    MJZ_TEST_SSA_UNPACK_CHECK((split_edges[0] == std::pair{BF, Un}));
    MJZ_TEST_SSA_UNPACK_CHECK((split_edges[1] == std::pair{BF, Ut}));
    // the single-out edges pass through ( Un / Ut have one out edge --
    // their moves have the from-end home ) .
    MJZ_TEST_SSA_UNPACK_CHECK(plain_edges.size() == 3);
  }
  // ---- THE SEMANTICS : SSA == destructed on every path ----
  {
    std::vector<std::pair<uintlen_t, uint64_t>> ssa_prints, dst_prints;
    std::vector<uint64_t> ssa_values, dst_values;
    uintlen_t paths = 0;
    for (uintlen_t policy = 0; policy < 4; ++policy) {
      const auto path = f.make_path(
          B0,
          [&](uintlen_t step, uintlen_t k) noexcept {
            return (policy + step) % k;
          },
          8);
      MJZ_TEST_SSA_UNPACK_CHECK(path.blocks.size() == 4);
      ssa_prints.clear();
      dst_prints.clear();
      f.eval_ssa(path, ssa_prints, ssa_values);
      f.eval_destructed(path, edge_copies, dst_prints, dst_values);
      MJZ_TEST_SSA_UNPACK_CHECK(ssa_prints == dst_prints);
      MJZ_TEST_SSA_UNPACK_CHECK(std::equal(
          ssa_values.begin(), ssa_values.begin() + int64_t(f.source_count),
          dst_values.begin()));
      // the prints themselves : x is 7 on both arms ( the engine 's
      // operand is the reaching def ; the per-edge VALUE is the qhi
      // frontend 's slot-override business ) , y is 10 / 20 per arm .
      MJZ_TEST_SSA_UNPACK_CHECK(ssa_prints.size() == 3);
      MJZ_TEST_SSA_UNPACK_CHECK(ssa_prints[0].second == 7);
      MJZ_TEST_SSA_UNPACK_CHECK(ssa_prints[2].second ==
                                (path.blocks[2] == Un ? 10 : 20));
      paths++;
    }
    MJZ_TEST_SSA_UNPACK_CHECK(paths == 4);
  }

  // ---- THE UNREACHABLE PRED : the unseeded operand face ----
  {
    pi_func_t g = make_unpack_func();
    // BU : an unreachable block with an edge into the merge . the
    // rename walk never visits it , so its edge carries NO operand .
    const uintlen_t BU = 5;
    g.node_count = 6;
    g.succs.push_back({BM});
    g.events.push_back({});
    g.build();
    g.phis_f = make_unpack_phi_forest(g.node_count);
    g.rename();
    auto pred_edge_of = [&](uintlen_t from, uintlen_t to) noexcept {
      for (uintlen_t pe : g.preds_f.index_range()[to])
        if (g.preds_f.edges[pe] == from)
          return pe;
      return uintlen_t(-1);
    };
    const uintlen_t bu_bm = pred_edge_of(BU, BM);
    const uintlen_t un_bm = pred_edge_of(Un, BM);
    const uintlen_t ut_bm = pred_edge_of(Ut, BM);
    MJZ_TEST_SSA_UNPACK_CHECK(bu_bm != uintlen_t(-1));
    MJZ_TEST_SSA_UNPACK_CHECK(std::ranges::size(g.preds_f.index_range()[BM]) ==
                              3);
    // the merge now has THREE pred edges but only TWO seeded operands :
    // the unreachable edge 's lookups answer the none .
    MJZ_TEST_SSA_UNPACK_CHECK(g.phi_operand_of(p2, un_bm) ==
                              g.source_count + p0);
    MJZ_TEST_SSA_UNPACK_CHECK(g.phi_operand_of(p2, ut_bm) ==
                              g.source_count + p1);
    MJZ_TEST_SSA_UNPACK_CHECK(g.phi_operand_of(p2, bu_bm) == uintlen_t(-1));
    MJZ_TEST_SSA_UNPACK_CHECK(g.phi_operand_of(p3, bu_bm) == uintlen_t(-1));
    // the uninit face : the unreachable edge is INVISIBLE ( the
    // dom-tree walk cannot see it -- no operand report , only the
    // merge 's own conservative entry report stays ) .
    {
      std::vector<std::array<uintlen_t, 4>> reports{};
      std::vector<uintlen_t> scratch{};
      const uintlen_t nrep = for_each_maybe_uninitialized_read<pi_version_v>(
          scratch, g.var_count, g.source_count, g.source_count, g.idoms_,
          g.dom_forest_, g.succs_f, g.preds_f, g.succ_to_pred, g.phis_f,
          g.events,
          [&](uintlen_t, uintlen_t, uintlen_t, uintlen_t) noexcept {
            reports.push_back({0, 0, 0, 0});
          },
          [&](uintlen_t, bi_edge_id_t<pi_version_v>, uintlen_t,
              uintlen_t) noexcept { reports.push_back({1, 0, 0, 0}); },
          [&](uintlen_t phi, uintlen_t, uintlen_t) noexcept {
            reports.push_back({2, phi, 0, 0});
          });
      MJZ_TEST_SSA_UNPACK_CHECK(nrep == 1 && reports.size() == 1);
      MJZ_TEST_SSA_UNPACK_CHECK(reports[0][0] == 2 && reports[0][1] == p3);
    }
    // the destructed form still matches ( the BU edge never executes ;
    // its copies carry the unseeded none entries -- the lox adapter 's
    // -1 drop convention , " an unreachable pred edge never executes "
    // ) .
    const auto copies2 = g.destroy();
    uintlen_t bu_succ = uintlen_t(-1);
    for (uintlen_t e : g.succs_f.index_range()[BU])
      bu_succ = e;
    MJZ_TEST_SSA_UNPACK_CHECK(bu_succ != uintlen_t(-1));
    MJZ_TEST_SSA_UNPACK_CHECK(copies2[bu_succ].size() == 2);
    MJZ_TEST_SSA_UNPACK_CHECK(
        (copies2[bu_succ][0] == std::pair{g.source_count + p2, uintlen_t(-1)}));
    MJZ_TEST_SSA_UNPACK_CHECK(
        (copies2[bu_succ][1] == std::pair{g.source_count + p3, uintlen_t(-1)}));
    std::vector<std::pair<uintlen_t, uint64_t>> ssa_prints, dst_prints;
    std::vector<uint64_t> ssa_values, dst_values;
    for (uintlen_t policy = 0; policy < 4; ++policy) {
      const auto path = g.make_path(
          B0,
          [&](uintlen_t step, uintlen_t k) noexcept {
            return (policy + step) % k;
          },
          8);
      ssa_prints.clear();
      dst_prints.clear();
      g.eval_ssa(path, ssa_prints, ssa_values);
      g.eval_destructed(path, copies2, dst_prints, dst_values);
      MJZ_TEST_SSA_UNPACK_CHECK(ssa_prints == dst_prints);
      MJZ_TEST_SSA_UNPACK_CHECK(std::equal(
          ssa_values.begin(), ssa_values.begin() + int64_t(g.source_count),
          dst_values.begin()));
    }
  }
  return fails == 0;
}

} // namespace ssa_unpack_test_detail_ns

inline int run_ssa_unpack_test() {
  ssa_unpack_test_detail_ns::fails = 0;
  const int r = ssa_unpack_test_detail_ns::run_unpack_tests() ? 0 : 1;
  if (!r)
    std::printf("  unpack/dummy-phi round : all checks passed\n");
  return r;
}

} // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face .
// the historical run_* spellings stay ( the callers keep compiling ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_ssa_unpack_test(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return run_ssa_unpack_test();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_ssa_unpack_test_FILE_
