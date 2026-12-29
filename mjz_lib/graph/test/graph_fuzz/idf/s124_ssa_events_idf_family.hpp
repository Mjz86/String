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

// s124_ssa_events_idf_family.hpp -- THE SSA EVENTS / IDF LEFTOVER
// ROUND : the leftover faces of the ssa event / rename / destruct /
// edge-class / idf / phi-placement families , one seat , every face
// direct-called : ( s124a ) the event predicates --
// calculate_pred_blocks_of_var
// + the six rw wrappers ( the noop face the generated programs never
// draw ) over the live event board AND a drawn junk board ( all four
// rw combos , duplicates , out-of-range vars , the none , empty rows ) ;
// ( s124b ) the frontiers family -- the inverse / the plain / the post
// faces , each in the plain and the keep-filtered callbacked form ,
// against the definitional DF scans over MY OWN reference dominance (
// the transposed-row post reference included ) plus the crafted
// mini-cfgs ( the self-loop single , the straight line , the
// loop-with-a-back-edge + an unreachable tail , the empty board ) ;
// ( s124c ) the iterated family -- the zero-init buffer + the vector
// twins , the callbacked 5- and 4-arg faces ( the count == the rides )
// , the scc-condensed twins against my own BFS mirror over the scc
// dag ( the cyclic-scc always-included rule pinned ) + the identity face ;
// ( s124d ) the phi placement family -- blocks-of-phis / phis-of-block ,
// plain + condensed , the for_each pair , against my own closure walk
// over the brute DF rows ( the unpack-seeded contract ) ; ( s124e ) the
// rename family -- rename_ssa ( the vector face ) and rename_ssa_callbacks
// ( the raw word-allocator face ) over the live tables vs my own
// reference-walker instance + the push/pop def-stack discipline + the
// observer/visit-set mirror + the slot-fire census , a crafted
// branch-join program ( the real uninit faces ) for the
// for_each_maybe_uninitialized_read both variants vs the hand oracle ,
// the reflow plan vs the prefix-sum partition oracle , the trivial
// phi pick vs the distinct-args brute ; ( s124f ) the destruct family --
// has_many_valid_indices vs my own distinct-count , destroy_ssa with my
// own capture ( the definitional critical gate , the copy stream
// invariants , the temp + removed-phi censuses , the SSA-vs-destructed
// round trip ) , the edge split graph vs my own row rebuild ; ( s124g )
// the edge class regroup -- make_edge_class_grouped_forest vs the
// bucket rebuild ( the rows , the per-( block , class ) prefix table ,
// the old-to-new map ) + the slot round trips . the junk boards ride
// the out-of-range / none / duplicate / huge-bit disciplines , the
// degenerate boards the empty / single / straight-line / loop shapes .
// NOTE calculate_edge_splits ( ssa_destruct.hpp ) rides INSIDE
// calculate_edge_split_graph -- the split callbacks ARE its stream .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_idf_s124_ssa_events_idf_family_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_idf_s124_ssa_events_idf_family_FILE_

#include "../../../dom.hpp"
#include "../../../idf_frontiers.hpp"
#include "../../../idf_iterated.hpp"
#include "../../../ssa_destruct.hpp"
#include "../../../ssa_edge_class.hpp"
#include "../../../ssa_events.hpp"
#include "../../../ssa_phi_placement.hpp"
#include "../../../ssa_rename.hpp"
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

static void s124_ssa_events_idf_family(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  MJZ_MAYBE_UNUSED const uintlen_t n = st.n;
  MJZ_MAYBE_UNUSED const uintlen_t first_entry = st.first_entry;
  MJZ_MAYBE_UNUSED auto &ref = st.ref;
  MJZ_MAYBE_UNUSED auto &rr = st.rr;
  std::printf("  [s124]\n");

  // ---- my own oracle instances ( the seat stays order-free : no lean
  // on the earlier seats ' shared state ) : the reference dominators ,
  // the reference renaming , the transposed pred rows + the plain (
  // ungrouped ) pred forest , the oracle 's idoms .
  const ref_dominators_t ref2(c.raw_succs, c.entries);
  ref_rename_t rr2{};
  rr2.run(f, ref2);
  std::vector<std::vector<uintlen_t>> pred_rows((size_t)(n));
  for (uintlen_t u = 0; u < n; ++u)
    for (uintlen_t v : c.raw_succs[size_t(u)])
      if (v < n)
        pred_rows[size_t(v)].push_back(u);
  const auto preds_f2 = f.succs_f.make_inv(n);
  std::vector<uintlen_t> want_idoms((size_t)(n), uintlen_t(-1));
  for (uintlen_t b = 0; b < n; ++b)
    if (ref2.idom[size_t(b)] != uintlen_t(-1))
      want_idoms[size_t(b)] =
          (ref2.idom[size_t(b)] == ref2.root) ? b : ref2.idom[size_t(b)];

  // ---- the brute dominance frontiers ( the definitional scan over the
  // reference dominance , s03 's own oracle shape ) + the brute idf
  // rows ( the transpose ) .
  std::vector<std::set<uintlen_t>> brute_df((size_t)(n));
  for (uintlen_t y = 0; y < n; ++y)
    for (uintlen_t p : pred_rows[size_t(y)])
      for (uintlen_t x = 0; x < n; ++x) {
        if (!ref2.dominates(x, p))
          continue;
        if (x != y && ref2.dominates(x, y))
          continue;
        brute_df[size_t(x)].insert(y);
      }
  std::vector<std::vector<uintlen_t>> brute_df_rows((size_t)(n));
  for (uintlen_t x = 0; x < n; ++x)
    brute_df_rows[size_t(x)] = {brute_df[size_t(x)].begin(),
                                brute_df[size_t(x)].end()};
  const auto brute_df_f = make_basic_forest<pi_version_v>(brute_df_rows);
  std::vector<std::set<uintlen_t>> brute_idf((size_t)(n));
  for (uintlen_t x = 0; x < n; ++x)
    for (uintlen_t y : brute_df[size_t(x)])
      brute_idf[size_t(y)].insert(x);

  // ---- the shared helpers : the row compare , the iterated closure
  // oracle , the scc analysis of the brute DF forest + the condensed
  // mirror ( the cyclic-scc always-included rule ) .
  auto forest_rows_eq = [&](const auto &forest,
                            const std::vector<std::vector<uintlen_t>> &want) {
    if (forest.node_count() != uintlen_t(want.size()))
      return false;
    for (uintlen_t i = 0; i < uintlen_t(want.size()); ++i) {
      const auto row = forest.range()[size_t(i)];
      if (uintlen_t(std::ranges::distance(row)) !=
          uintlen_t(want[size_t(i)].size()))
        return false;
      uintlen_t k = 0;
      for (uintlen_t v : row)
        if (v != want[size_t(i)][size_t(k++)])
          return false;
    }
    return true;
  };
  auto brute_idf_closure = [&](const std::vector<uintlen_t> &defs,
                               const std::vector<uintlen_t> &unpacks) {
    std::set<uintlen_t> want{};
    std::vector<uint8_t> enq((size_t)(n), 0);
    std::vector<uintlen_t> work{};
    auto enq_node = [&](uintlen_t x) {
      if (x >= n || enq[size_t(x)])
        return;
      enq[size_t(x)] = 1;
      work.push_back(x);
    };
    for (uintlen_t u : unpacks)
      if (u < n) {
        want.insert(u);
        enq_node(u);
      }
    for (uintlen_t d : defs)
      if (d < n)
        enq_node(d);
    for (uintlen_t wi = 0; wi < work.size(); ++wi)
      for (uintlen_t y : brute_df_rows[size_t(work[wi])]) {
        want.insert(y);
        enq_node(y);
      }
    return want;
  };
  const auto an =
      calculate_strongly_connected_components_canon_analysis<pi_version_v>(
          brute_df_f);
  const uintlen_t scc_count = an.dag_of_sccs.node_count();
  auto condensed_mirror = [&](const std::vector<uintlen_t> &defs,
                              const std::vector<uintlen_t> &unpacks)
      -> std::pair<std::set<uintlen_t>, bool> {
    std::set<uintlen_t> want{};
    bool cyclic = false;
    std::vector<uint8_t> bits((size_t)(scc_count), 0);
    std::vector<uintlen_t> work{};
    auto enq = [&](uintlen_t s, bool incl) {
      incl = incl || an.scc_has_cycle[size_t(s)];
      if (bits[size_t(s)] & 2)
        return;
      if (incl) {
        bits[size_t(s)] |= 2;
        for (uintlen_t m : an.sccs.range()[size_t(s)])
          want.insert(m);
      }
      if (bits[size_t(s)] & 1)
        return;
      bits[size_t(s)] |= 1;
      if (an.scc_has_cycle[size_t(s)])
        cyclic = true;
      work.push_back(s);
    };
    for (uintlen_t d : defs)
      if (d < n)
        enq(an.scc_indices_of_node[size_t(d)], false);
    for (uintlen_t u : unpacks)
      if (u < n)
        enq(an.scc_indices_of_node[size_t(u)], true);
    for (uintlen_t wi = 0; wi < work.size(); ++wi)
      for (uintlen_t nb : an.dag_of_sccs.range()[size_t(work[wi])])
        enq(nb, true);
    return {want, cyclic};
  };

  // ( s124a ) THE EVENTS FAMILY -- the seven rw faces over the live
  // board , the drawn junk board and the degenerate boards , every row
  // against the brute event scan ( blocks ascending , the event order
  // within -- the inv-forest fill discipline ) .
  auto events_family = [&](const auto &board, uintlen_t vcount) {
    using pred_fn_t = bool (*)(bool, bool);
    const pred_fn_t preds_[7] = {[](bool r, bool w) { return r == w; },
                                 [](bool r, bool) { return r; },
                                 [](bool, bool w) { return w; },
                                 [](bool r, bool w) { return !(r || w); },
                                 [](bool r, bool w) { return r && w; },
                                 [](bool r, bool w) { return r || w; },
                                 [](bool r, bool w) { return r != w; }};
    const char *tags_[7] = {"s124-events-xnor",  "s124-events-read",
                            "s124-events-write", "s124-events-noop",
                            "s124-events-and",   "s124-events-or",
                            "s124-events-xor"};
    std::vector<traversal_result_t<pi_version_v>> got{};
    got.push_back(calculate_pred_blocks_of_var<pi_version_v>(
        vcount, board, [](bool r, bool w) noexcept { return r == w; }));
    got.push_back(calculate_read_blocks_of_var<pi_version_v>(vcount, board));
    got.push_back(calculate_write_blocks_of_var<pi_version_v>(vcount, board));
    got.push_back(calculate_noop_blocks_of_var<pi_version_v>(vcount, board));
    got.push_back(
        calculate_read_and_write_blocks_of_var<pi_version_v>(vcount, board));
    got.push_back(
        calculate_read_or_write_blocks_of_var<pi_version_v>(vcount, board));
    got.push_back(
        calculate_read_xor_write_blocks_of_var<pi_version_v>(vcount, board));
    const uintlen_t nb = uintlen_t(board.size());
    for (uintlen_t k = 0; k < 7; ++k) {
      std::vector<std::vector<uintlen_t>> want((size_t)(vcount));
      for (uintlen_t b = 0; b < nb; ++b)
        for (const pi_event_t &e : board[size_t(b)])
          if (e.var < vcount && preds_[k](e.reads, e.writes))
            want[size_t(e.var)].push_back(b);
      if (!forest_rows_eq(got[size_t(k)], want))
        fail(tags_[k], seed);
      g_checks++;
    }
  };
  events_family(f.events, f.var_count);
  events_family(f.events, 0); // the var-less board : every row empty
  events_family(std::vector<std::vector<pi_event_t>>{},
                f.var_count); // the block-less board
  {
    // the junk board : all four rw combos ( the noop included ) ,
    // duplicates , out-of-range vars , the none , empty rows .
    const uintlen_t jvars = uintlen_t(2 + g_div.mod(rng(), 3, seed));
    const uintlen_t jn = uintlen_t(g_div.mod(rng(), 7, seed));
    std::vector<std::vector<pi_event_t>> jboard((size_t)(jn));
    uintlen_t jsrc = 0;
    for (uintlen_t b = 0; b < jn; ++b) {
      const uintlen_t cnt = uintlen_t(g_div.mod(rng(), 5, seed));
      for (uintlen_t k = 0; k < cnt; ++k) {
        pi_event_t e{};
        e.source = jsrc++;
        e.var = uintlen_t(g_div.mod(rng(), jvars, seed));
        if (g_div.mod(rng(), 9, seed) == 0)
          e.var = jvars; // the out-of-range var
        if (g_div.mod(rng(), 11, seed) == 0)
          e.var = uintlen_t(-1); // the none
        const uint32_t rw = uint32_t(g_div.mod(rng(), 4, seed));
        e.reads = (rw & 1) != 0;
        e.writes = (rw & 2) != 0;
        jboard[size_t(b)].push_back(e);
        if (g_div.mod(rng(), 5, seed) == 0)
          jboard[size_t(b)].push_back(e); // a duplicate
      }
    }
    events_family(jboard, jvars);
  }

  // ( s124b ) THE FRONTIERS FAMILY -- the inverse / the plain / the
  // post faces , each in the plain and the callbacked ( keep-filtered )
  // form , against the definitional brute scans .
  {
    // the inverse face : row y = { x : y in DF ( x ) }
    const auto idf_plain =
        calculate_inverse_dominance_frontiers_given_dominators<pi_version_v>(
            want_idoms, preds_f2);
    const auto idf_keep_all =
        calculate_inverse_dominance_frontiers_given_dominators<pi_version_v>(
            want_idoms, preds_f2,
            [](uintlen_t, uintlen_t, uintlen_t, uintlen_t) noexcept {
              return true;
            });
    const auto idf_even =
        calculate_inverse_dominance_frontiers_given_dominators<pi_version_v>(
            want_idoms, preds_f2,
            [](uintlen_t, uintlen_t, uintlen_t head, uintlen_t) noexcept {
              return (head & 1) == 0;
            });
    for (uintlen_t y = 0; y < n; ++y) {
      std::vector<uintlen_t> want{brute_idf[size_t(y)].begin(),
                                  brute_idf[size_t(y)].end()};
      {
        const auto row = idf_plain.range()[size_t(y)];
        std::vector<uintlen_t> got{row.begin(), row.end()};
        std::sort(got.begin(), got.end());
        if (got != want)
          fail("s124-idf-plain", seed);
      }
      { // the always-true callback twin : the same rows verbatim ( the
        // walk is input-deterministic , the order included )
        const auto row_a = idf_keep_all.range()[size_t(y)];
        const auto row_p = idf_plain.range()[size_t(y)];
        std::vector<uintlen_t> got_a{row_a.begin(), row_a.end()};
        std::vector<uintlen_t> got_p{row_p.begin(), row_p.end()};
        if (got_a != got_p)
          fail("s124-idf-callback-twin", seed);
      }
      { // the filtered twin : a subsequence of the plain row
        const auto row_e = idf_even.range()[size_t(y)];
        const auto row_p = idf_plain.range()[size_t(y)];
        std::vector<uintlen_t> got_e{row_e.begin(), row_e.end()};
        std::vector<uintlen_t> want_e{};
        for (uintlen_t x : row_p)
          if ((x & 1) == 0)
            want_e.push_back(x);
        if (got_e != want_e)
          fail("s124-idf-filtered", seed);
      }
      g_checks += 3;
    }
  }
  {
    // the plain face : row x = DF ( x ) ( the make_inv of the idf -- the
    // rows land ascending ) + the filtered callbacked twin
    const auto df_plain =
        calculate_dominance_frontiers_given_dominators<pi_version_v>(want_idoms,
                                                                     preds_f2);
    const auto df_even =
        calculate_dominance_frontiers_given_dominators<pi_version_v>(
            want_idoms, preds_f2,
            [](uintlen_t owner, uintlen_t member) noexcept {
              return ((owner + member) & 1) == 0;
            });
    for (uintlen_t x = 0; x < n; ++x) {
      std::vector<uintlen_t> want{brute_df[size_t(x)].begin(),
                                  brute_df[size_t(x)].end()};
      {
        const auto row = df_plain.range()[size_t(x)];
        std::vector<uintlen_t> got{row.begin(), row.end()};
        if (got != want)
          fail("s124-df-plain", seed);
      }
      {
        const auto row = df_even.range()[size_t(x)];
        std::vector<uintlen_t> got{row.begin(), row.end()};
        std::vector<uintlen_t> want_f{};
        for (uintlen_t y : brute_df[size_t(x)])
          if (((x + y) & 1) == 0)
            want_f.push_back(y);
        if (got != want_f)
          fail("s124-df-filtered", seed);
      }
      g_checks += 2;
    }
  }
  {
    // the post face : the reversed-graph reference ( the transposed
    // rows + the empty-succ exits , the empty-exits draw included ) ,
    // the succ forest as the " preds "
    std::vector<uintlen_t> exits{};
    for (uintlen_t b = 0; b < n; ++b)
      if (c.raw_succs[size_t(b)].empty())
        exits.push_back(b);
    if (g_div.mod(rng(), 4, seed) == 0)
      exits.clear(); // the empty-exits draw : every pdom the none
    const ref_dominators_t post_ref(pred_rows, exits);
    std::vector<uintlen_t> pdoms((size_t)(n), uintlen_t(-1));
    for (uintlen_t b = 0; b < n; ++b)
      if (post_ref.idom[size_t(b)] != uintlen_t(-1))
        pdoms[size_t(b)] = (post_ref.idom[size_t(b)] == post_ref.root)
                               ? b
                               : post_ref.idom[size_t(b)];
    std::vector<std::set<uintlen_t>> brute_pdf((size_t)(n));
    for (uintlen_t y = 0; y < n; ++y)
      for (uintlen_t s : c.raw_succs[size_t(y)])
        if (s < n)
          for (uintlen_t x = 0; x < n; ++x) {
            if (!post_ref.dominates(x, s))
              continue;
            if (x != y && post_ref.dominates(x, y))
              continue;
            brute_pdf[size_t(x)].insert(y);
          }
    const auto pdf =
        calculate_post_dominance_frontiers_given_post_dominators<pi_version_v>(
            pdoms, f.succs_f);
    const auto pdf_even =
        calculate_post_dominance_frontiers_given_post_dominators<pi_version_v>(
            pdoms, f.succs_f, [](uintlen_t owner, uintlen_t member) noexcept {
              return ((owner + member) & 1) == 0;
            });
    for (uintlen_t x = 0; x < n; ++x) {
      {
        const auto row = pdf.range()[size_t(x)];
        std::vector<uintlen_t> got{row.begin(), row.end()};
        std::vector<uintlen_t> want{brute_pdf[size_t(x)].begin(),
                                    brute_pdf[size_t(x)].end()};
        if (got != want)
          fail("s124-pdf-plain", seed);
      }
      {
        const auto row = pdf_even.range()[size_t(x)];
        std::vector<uintlen_t> got{row.begin(), row.end()};
        std::vector<uintlen_t> want_f{};
        for (uintlen_t y : brute_pdf[size_t(x)])
          if (((x + y) & 1) == 0)
            want_f.push_back(y);
        if (got != want_f)
          fail("s124-pdf-filtered", seed);
      }
      g_checks += 2;
    }
  }
  {
    // the crafted boards : the self-loop single , the straight line ,
    // the loop-with-a-back-edge + an unreachable tail , the empty
    // board -- a chain idom tree ( the contract differential holds for
    // ANY forest-shaped idoms , the brute walks the crafted tree ) .
    std::vector<std::vector<uintlen_t>> craft_succs{};
    std::vector<uintlen_t> craft_idoms{};
    const uintlen_t menu = uintlen_t(g_div.mod(rng(), 4, seed));
    if (menu == 0) {
      craft_succs = {{0}};
      craft_idoms = {0};
    } else if (menu == 1) {
      craft_succs = {{1}, {2}, {}};
      craft_idoms = {0, 0, 1};
    } else if (menu == 2) {
      craft_succs = {{1}, {2}, {3}, {4}, {1}, {}};
      craft_idoms = {0, 0, 1, 2, 3, uintlen_t(-1)};
    }
    const uintlen_t cn = uintlen_t(craft_succs.size());
    const auto cf = make_basic_forest<pi_version_v>(craft_succs);
    std::vector<std::vector<uintlen_t>> cpred((size_t)(cn));
    for (uintlen_t u = 0; u < cn; ++u)
      for (uintlen_t v : craft_succs[size_t(u)])
        if (v < cn)
          cpred[size_t(v)].push_back(u);
    const auto cpf = cf.make_inv(cn);
    auto cdom = [&](uintlen_t a, uintlen_t b) {
      uintlen_t runner = b;
      while (runner != uintlen_t(-1)) {
        if (runner == a)
          return true;
        if (craft_idoms[size_t(runner)] == runner)
          return false;
        runner = craft_idoms[size_t(runner)];
      }
      return false;
    };
    std::vector<std::set<uintlen_t>> cbrute((size_t)(cn));
    for (uintlen_t y = 0; y < cn; ++y)
      for (uintlen_t p : cpred[size_t(y)])
        for (uintlen_t x = 0; x < cn; ++x) {
          if (!cdom(x, p))
            continue;
          if (x != y && cdom(x, y))
            continue;
          cbrute[size_t(x)].insert(y);
        }
    std::vector<std::set<uintlen_t>> cidf((size_t)(cn));
    for (uintlen_t x = 0; x < cn; ++x)
      for (uintlen_t y : cbrute[size_t(x)])
        cidf[size_t(y)].insert(x);
    const auto cidf_got =
        calculate_inverse_dominance_frontiers_given_dominators<pi_version_v>(
            craft_idoms, cpf);
    const auto cdf_got =
        calculate_dominance_frontiers_given_dominators<pi_version_v>(
            craft_idoms, cpf);
    for (uintlen_t y = 0; y < cn; ++y) {
      const auto row = cidf_got.range()[size_t(y)];
      std::vector<uintlen_t> got{row.begin(), row.end()};
      std::sort(got.begin(), got.end());
      std::vector<uintlen_t> want{cidf[size_t(y)].begin(),
                                  cidf[size_t(y)].end()};
      if (got != want)
        fail("s124-idf-crafted", seed);
      g_checks++;
    }
    for (uintlen_t x = 0; x < cn; ++x) {
      const auto row = cdf_got.range()[size_t(x)];
      std::vector<uintlen_t> got{row.begin(), row.end()};
      std::vector<uintlen_t> want{cbrute[size_t(x)].begin(),
                                  cbrute[size_t(x)].end()};
      if (got != want)
        fail("s124-df-crafted", seed);
      g_checks++;
    }
  }

  // ( s124c ) THE ITERATED FAMILY -- the plain buffer + vector twins ,
  // the callbacked 5- and 4-arg faces , the scc-condensed twins , all
  // against my own closure walk ( the unpack-seeded contract : the
  // answer is the closure of D u U u U , the out-of-range seeds skip ,
  // the duplicates dedup ) .
  {
    auto draw_seeds = [&]() {
      std::vector<uintlen_t> seeds{};
      const uintlen_t cnt = uintlen_t(g_div.mod(rng(), n + 2, seed));
      for (uintlen_t k = 0; k < cnt; ++k) {
        uintlen_t s = uintlen_t(g_div.mod(rng(), n + 1, seed));
        if (g_div.mod(rng(), 9, seed) == 0)
          s = uintlen_t(-1);
        if (g_div.mod(rng(), 7, seed) == 0)
          s = n + 3; // the out-of-range face
        if (g_div.mod(rng(), 6, seed) == 0 && !seeds.empty())
          seeds.push_back(seeds.back()); // a duplicate
        seeds.push_back(s);
      }
      return seeds;
    };
    const std::vector<uintlen_t> D = draw_seeds();
    const std::vector<uintlen_t> U = draw_seeds();
    const std::set<uintlen_t> want_a = brute_idf_closure(D, U);
    const std::set<uintlen_t> want_d = brute_idf_closure(D, {});
    const std::vector<uintlen_t> want_a_vec{want_a.begin(), want_a.end()};
    { // the zero-init buffer face : the count + the sorted prefix
      std::vector<uintlen_t> buf((size_t)(n), 0);
      const uintlen_t cnt =
          calculate_iterated_dominance_frontiers_given_dominance_frontiers<
              pi_version_v>(buf, brute_df_f, D, U);
      if (cnt != uintlen_t(want_a_vec.size()))
        fail("s124-idfex-buf-count", seed);
      const std::vector<uintlen_t> got{buf.begin(),
                                       buf.begin() + intlen_t(cnt)};
      if (got != want_a_vec)
        fail("s124-idfex-buf-cells", seed);
      g_checks += 2;
    }
    { // the vector twin
      const auto vec =
          calculate_iterated_dominance_frontiers_given_dominance_frontiers<
              pi_version_v>(brute_df_f, D, U);
      if (vec != want_a_vec)
        fail("s124-idfex-vector", seed);
      g_checks++;
    }
    { // the callbacked twin : the set + the returned count == the
      // rides + the discovery ordinals
      std::vector<uintlen_t> buf((size_t)(n), 0);
      std::vector<std::pair<uintlen_t, uintlen_t>> rides{};
      const uintlen_t cnt =
          calculate_iterated_dominance_frontiers_given_dominance_frontiers_callbacked<
              pi_version_v>(buf, brute_df_f, D, U,
                            [&](uintlen_t node, uintlen_t idx) noexcept {
                              rides.push_back({node, idx});
                            });
      if (cnt != uintlen_t(rides.size()) ||
          uintlen_t(rides.size()) != uintlen_t(want_a.size()))
        fail("s124-idfex-cb-count", seed);
      std::set<uintlen_t> got{};
      bool ordinals_ok = true;
      for (uintlen_t i = 0; i < rides.size(); ++i) {
        got.insert(rides[size_t(i)].first);
        if (rides[size_t(i)].second != i)
          ordinals_ok = false;
      }
      if (got != want_a || !ordinals_ok)
        fail("s124-idfex-cb-stream", seed);
      g_checks += 2;
    }
    { // the 4-arg callbacked face : the one-range ( back-compat )
      // contract -- the unpacks stay empty
      std::vector<uintlen_t> buf((size_t)(n), 0);
      std::set<uintlen_t> got{};
      calculate_iterated_dominance_frontiers_given_dominance_frontiers_callbacked<
          pi_version_v>(
          buf, brute_df_f, D,
          [&](uintlen_t node, uintlen_t) noexcept { got.insert(node); });
      if (got != want_d)
        fail("s124-idfex-cb4", seed);
      g_checks++;
    }
    { // the scc-condensed twin : the callback rides per scc , the
      // members expanded -- vs my own condensed mirror + the identity
      // face when no cyclic scc was touched
      std::vector<uintlen_t> buf((size_t)(scc_count), 0);
      std::set<uintlen_t> got{};
      calculate_iterated_dominance_frontiers_given_dominance_frontiers_callbacked_scc_condensed<
          pi_version_v>(buf, an, D, U, [&](uintlen_t scc, uintlen_t) noexcept {
        for (uintlen_t m : an.sccs.range()[size_t(scc)])
          got.insert(m);
      });
      const auto [want_m, cyclic] = condensed_mirror(D, U);
      if (got != want_m)
        fail("s124-idfex-condensed", seed);
      if (!cyclic && got != want_a)
        fail("s124-idfex-condensed-identity", seed);
      g_checks += 2;
    }
    { // the 4-arg condensed twin ( the one-range contract )
      std::vector<uintlen_t> buf((size_t)(scc_count), 0);
      std::set<uintlen_t> got{};
      calculate_iterated_dominance_frontiers_given_dominance_frontiers_callbacked_scc_condensed<
          pi_version_v>(buf, an, D, [&](uintlen_t scc, uintlen_t) noexcept {
        for (uintlen_t m : an.sccs.range()[size_t(scc)])
          got.insert(m);
      });
      const auto [want_m, cyclic] = condensed_mirror(D, {});
      if (got != want_m)
        fail("s124-idfex-condensed4", seed);
      if (!cyclic && got != want_d)
        fail("s124-idfex-condensed4-identity", seed);
      g_checks += 2;
    }
  }

  // ( s124d ) THE PHI PLACEMENT FAMILY -- the write rows from my own
  // event scan + the drawn unpack rows , the four table faces + the
  // for_each pair , against my own closure walk over the brute DF rows .
  {
    std::vector<std::vector<uintlen_t>> write_rows((size_t)(f.var_count));
    for (uintlen_t b = 0; b < n; ++b)
      for (const pi_event_t &e : f.events[size_t(b)])
        if (e.writes && e.var < f.var_count)
          write_rows[size_t(e.var)].push_back(b);
    const auto writes_f = make_basic_forest<pi_version_v>(write_rows);
    std::vector<std::vector<uintlen_t>> unpack_rows((size_t)(f.var_count));
    for (uintlen_t v = 0; v < f.var_count; ++v) {
      const uintlen_t cnt = uintlen_t(g_div.mod(rng(), n + 1, seed));
      for (uintlen_t k = 0; k < cnt; ++k) {
        uintlen_t u = uintlen_t(g_div.mod(rng(), n + 2, seed));
        if (g_div.mod(rng(), 8, seed) == 0)
          u = uintlen_t(-1);
        if (g_div.mod(rng(), 5, seed) == 0 && u < n)
          unpack_rows[size_t(v)].push_back(u); // a duplicate
        unpack_rows[size_t(v)].push_back(u);
      }
    }
    const auto unpacks_f = make_basic_forest<pi_version_v>(unpack_rows);
    std::vector<std::set<uintlen_t>> want_plain((size_t)(f.var_count));
    for (uintlen_t v = 0; v < f.var_count; ++v)
      want_plain[size_t(v)] =
          brute_idf_closure(write_rows[size_t(v)], unpack_rows[size_t(v)]);
    const auto blocks_new =
        calculate_blocks_of_phis<pi_version_v>(brute_df_f, writes_f, unpacks_f);
    const auto blocks_cond =
        calculate_blocks_of_phis_scc_condensed<pi_version_v>(
            brute_df_f, writes_f, unpacks_f);
    const auto phis_new =
        calculate_phis_of_block<pi_version_v>(brute_df_f, writes_f, unpacks_f);
    const auto phis_cond = calculate_phis_of_block_scc_condensed<pi_version_v>(
        brute_df_f, writes_f, unpacks_f);
    auto row_set = [&](const auto &forest, uintlen_t i) {
      const auto row = forest.range()[size_t(i)];
      return std::set<uintlen_t>(row.begin(), row.end());
    };
    std::vector<std::set<uintlen_t>> want_phis((size_t)(n));
    std::vector<std::set<uintlen_t>> want_phis_cond((size_t)(n));
    uintlen_t want_total = 0;
    for (uintlen_t v = 0; v < f.var_count; ++v) {
      want_total += uintlen_t(want_plain[size_t(v)].size());
      for (uintlen_t b : want_plain[size_t(v)])
        want_phis[size_t(b)].insert(v);
      const auto [cw, cyc] =
          condensed_mirror(write_rows[size_t(v)], unpack_rows[size_t(v)]);
      for (uintlen_t b : cw)
        want_phis_cond[size_t(b)].insert(v);
      if (row_set(blocks_new, v) != want_plain[size_t(v)])
        fail("s124-phis-blocks-new", seed);
      if (row_set(blocks_cond, v) != cw)
        fail("s124-phis-blocks-condensed", seed);
      if (!cyc && row_set(blocks_cond, v) != want_plain[size_t(v)])
        fail("s124-phis-blocks-condensed-identity", seed);
      g_checks += 3;
    }
    for (uintlen_t b = 0; b < n; ++b) {
      if (row_set(phis_new, b) != want_phis[size_t(b)])
        fail("s124-phis-of-block", seed);
      if (row_set(phis_cond, b) != want_phis_cond[size_t(b)])
        fail("s124-phis-of-block-condensed", seed);
      g_checks += 2;
    }
    { // the for_each pair : the span face + the single face
      std::vector<std::set<uintlen_t>> fe_blocks((size_t)(f.var_count));
      const uintlen_t total0 = for_each_phi_blocks_of_var<pi_version_v>(
          brute_df_f, writes_f, unpacks_f,
          [&](uintlen_t v, std::span<uintlen_t> blocks) noexcept {
            if (v < f.var_count)
              for (uintlen_t b : blocks)
                fe_blocks[size_t(v)].insert(b);
          });
      std::vector<std::set<uintlen_t>> fe_singles((size_t)(f.var_count));
      const uintlen_t total1 = for_each_phi_block_of_var<pi_version_v>(
          brute_df_f, writes_f, unpacks_f,
          [&](uintlen_t v, uintlen_t b) noexcept {
            if (v < f.var_count)
              fe_singles[size_t(v)].insert(b);
          });
      for (uintlen_t v = 0; v < f.var_count; ++v) {
        if (fe_blocks[size_t(v)] != want_plain[size_t(v)] ||
            fe_singles[size_t(v)] != want_plain[size_t(v)])
          fail("s124-phis-for-each", seed);
        g_checks++;
      }
      if (total0 != want_total || total1 != want_total)
        fail("s124-phis-for-each-totals", seed);
      g_checks++;
    }
  }

  // ( s124e ) THE RENAME FAMILY -- rename_ssa ( the vector face ) and
  // rename_ssa_callbacks ( the raw word-allocator face ) over the live
  // tables vs my own reference-walker instance , the push/pop def-stack
  // discipline + the observer/visit-set mirror + the slot-fire census ;
  // the crafted branch-join program feeds the uninit faces ; the
  // reflow plan + the trivial phi pick round out the family .
  {
    struct rename_rec_t {
      std::map<std::pair<uintlen_t, uintlen_t>, uintlen_t> read{};
      std::map<std::pair<uintlen_t, uintlen_t>, uintlen_t> phi_op{};
      std::map<uintlen_t, uintlen_t> phi_entry{};
      std::map<uintlen_t, uintlen_t> phi_src{};
      std::map<std::pair<uintlen_t, uintlen_t>, uintlen_t> write_src{};
      std::map<std::pair<uintlen_t, uintlen_t>, uintlen_t> slot_fires{};
      std::vector<uintlen_t> start{}, children{}, end{}, evb{}, eve{},
          edge_obs{};
      std::vector<std::array<uintlen_t, 4>> log{};
      explicit rename_rec_t(uintlen_t nb)
          : start(size_t(nb), 0), children(size_t(nb), 0), end(size_t(nb), 0),
            evb(size_t(nb), 0), eve(size_t(nb), 0), edge_obs(size_t(nb), 0) {}
    };
    // the 12-callback pack ( std::apply splats it into the call ) -- the
    // exact parameter order of the engine 's tail
    auto pack = [&](rename_rec_t &R) {
      return std::tuple{
          /* set_phi_source */
          [&](auto &&, uintlen_t src, uintlen_t phi, uintlen_t, uintlen_t reach,
              uintlen_t) noexcept {
            R.phi_entry[phi] = reach;
            R.phi_src[phi] = src;
          },
          /* set_phi_slot */
          [&](auto &&, uintlen_t phi, bi_edge_id_t<pi_version_v> edge,
              uintlen_t, uintlen_t reach, uintlen_t) noexcept {
            R.phi_op[{phi, edge.pred_index}] = reach;
            R.slot_fires[{phi, edge.succ_index}]++;
          },
          /* set_read_source */
          [&](auto &&, uintlen_t, uintlen_t event, uintlen_t block,
              uintlen_t reach,
              uintlen_t) noexcept { R.read[{block, event}] = reach; },
          /* set_write_source */
          [&](auto &&, uintlen_t src, uintlen_t event, uintlen_t block,
              uintlen_t) noexcept { R.write_src[{block, event}] = src; },
          /* observe_node_event_begin_view */
          [&](auto &&, uintlen_t block) noexcept { ++R.evb[size_t(block)]; },
          /* observe_node_event_end_view */
          [&](auto &&, uintlen_t block) noexcept { ++R.eve[size_t(block)]; },
          /* observe_edge_view */
          [&](auto &&, bi_edge_id_t<pi_version_v> edge, uintlen_t) noexcept {
            ++R.edge_obs[size_t(edge.from)];
          },
          /* start_block */
          [&](auto &&, uintlen_t block) noexcept { ++R.start[size_t(block)]; },
          /* children_block */
          [&](auto &&, uintlen_t block) noexcept {
            ++R.children[size_t(block)];
          },
          /* end_block */
          [&](auto &&, uintlen_t block) noexcept { ++R.end[size_t(block)]; },
          /* push_log : ( var , the new source , the old top ) */
          [&](auto &&, uintlen_t var, uintlen_t new_src,
              uintlen_t old_top) noexcept {
            R.log.push_back({1, var, new_src, old_top});
          },
          /* pop_log : ( var , the popped source , the restored top ) */
          [&](auto &&, uintlen_t var, uintlen_t popped,
              uintlen_t restored) noexcept {
            R.log.push_back({0, var, popped, restored});
          }};
    };
    // the visit set : my own DFS over the dominator forest from the
    // self-idom roots
    std::vector<uint8_t> want_visit((size_t)(n), 0);
    {
      std::vector<uintlen_t> stack{};
      for (uintlen_t b = 0; b < n; ++b)
        if (f.idoms_[size_t(b)] == b)
          stack.push_back(b);
      while (!stack.empty()) {
        const uintlen_t b = stack.back();
        stack.pop_back();
        if (want_visit[size_t(b)])
          continue;
        want_visit[size_t(b)] = 1;
        for (uintlen_t ch : f.dom_forest_.range()[size_t(b)])
          stack.push_back(ch);
      }
    }
    auto check_rec = [&](const rename_rec_t &R) {
      if (R.read != rr2.read_reach)
        fail("s124-rename-reads", seed);
      if (R.phi_entry != rr2.phi_entry)
        fail("s124-rename-entries", seed);
      if (R.phi_op != rr2.phi_operand)
        fail("s124-rename-operands", seed);
      g_checks += 3;
      { // the write face : every visited write event 's own source
        uintlen_t want_writes = 0;
        for (uintlen_t b = 0; b < n; ++b) {
          if (!want_visit[size_t(b)])
            continue;
          for (uintlen_t e = 0; e < f.events[size_t(b)].size(); ++e) {
            const pi_event_t &ev = f.events[size_t(b)][size_t(e)];
            if (!ev.writes)
              continue;
            ++want_writes;
            const auto it = R.write_src.find({b, e});
            if (it == R.write_src.end() || it->second != ev.source)
              fail("s124-rename-write-src", seed);
          }
        }
        if (R.write_src.size() != want_writes)
          fail("s124-rename-write-count", seed);
        g_checks += 2;
      }
      { // the phi source face : the phi 's own minted source
        for (const auto &kv : R.phi_src)
          if (kv.second != f.source_count + kv.first)
            fail("s124-rename-phi-src", seed);
        g_checks++;
      }
      { // the log discipline : the push/pop stack mirror ( the old top
        // before the push , the popped source , the restored top )
        std::vector<std::vector<uintlen_t>> stacks((size_t)(f.var_count));
        for (const auto &rec : R.log) {
          auto &S = stacks[size_t(rec[1])];
          if (rec[0]) {
            const uintlen_t want_old = S.empty() ? uintlen_t(-1) : S.back();
            if (rec[3] != want_old)
              fail("s124-rename-push-old", seed);
            S.push_back(rec[2]);
          } else {
            if (S.empty() || S.back() != rec[2])
              fail("s124-rename-pop-top", seed);
            S.pop_back();
            const uintlen_t want_restored =
                S.empty() ? uintlen_t(-1) : S.back();
            if (rec[3] != want_restored)
              fail("s124-rename-pop-restored", seed);
          }
        }
        for (uintlen_t v = 0; v < f.var_count; ++v)
          if (!stacks[size_t(v)].empty())
            fail("s124-rename-log-balance", seed);
        g_checks++;
      }
      { // the observers : exactly one start/children/end/event-begin/
        // event-end per visited block , one edge view per succ edge
        for (uintlen_t b = 0; b < n; ++b) {
          const uintlen_t want_c = want_visit[size_t(b)] ? 1u : 0u;
          if (R.start[size_t(b)] != want_c || R.children[size_t(b)] != want_c ||
              R.end[size_t(b)] != want_c || R.evb[size_t(b)] != want_c ||
              R.eve[size_t(b)] != want_c)
            fail("s124-rename-observers", seed);
          const uintlen_t want_e = want_visit[size_t(b)]
                                       ? uintlen_t(std::ranges::distance(
                                             f.succs_f.range()[size_t(b)]))
                                       : 0;
          if (R.edge_obs[size_t(b)] != want_e)
            fail("s124-rename-edge-observer", seed);
        }
        g_checks++;
      }
      { // the slot census : every ( phi , succ edge ) of a visited
        // source fired exactly once
        uintlen_t want_fires = 0;
        for (uintlen_t b = 0; b < n; ++b) {
          if (!want_visit[size_t(b)])
            continue;
          for (auto e : f.succs_f.edge_range()[size_t(b)])
            for (uintlen_t phi : f.phis_f.index_range()[size_t(e.to)]) {
              ++want_fires;
              const auto it = R.slot_fires.find({phi, e.index});
              if (it == R.slot_fires.end() || it->second != 1)
                fail("s124-rename-slot-fire", seed);
            }
        }
        if (R.slot_fires.size() != want_fires)
          fail("s124-rename-slot-total", seed);
        g_checks++;
      }
    };
    { // the live run : the vector face
      rename_rec_t R(n);
      std::vector<uintlen_t> scratch{};
      std::apply(
          [&](auto &&...cb) {
            rename_ssa<pi_version_v>(scratch, f.var_count, f.source_count,
                                     f.source_count, f.idoms_, f.dom_forest_,
                                     f.succs_f, f.preds_f, f.succ_to_pred,
                                     f.phis_f, f.events, cb...);
          },
          pack(R));
      check_rec(R);
    }
    { // the raw allocator face : my own zero-init word arena , the
      // pointer returned straight into the engine 's call
      rename_rec_t R2(n);
      std::vector<uintlen_t> arena{};
      std::apply(
          [&](auto &&...cb) {
            rename_ssa_callbacks<pi_version_v>(
                [&](uintlen_t sz) noexcept {
                  arena.assign(size_t(sz), uintlen_t(0));
                  return arena.data();
                },
                [](auto &&, uintlen_t) noexcept {}, f.var_count, f.source_count,
                f.source_count, f.idoms_, f.dom_forest_, f.succs_f, f.preds_f,
                f.succ_to_pred, f.phis_f, f.events, cb...);
          },
          pack(R2));
      check_rec(R2);
    }
    { // the live uninit face ( the vector variant ) : the reports vs
      // the reference none-sets , both directions , no dups
      struct urec_t {
        uintlen_t source{}, event{}, block{}, var{};
      };
      struct oprec_t {
        uintlen_t phi{}, pe{}, se{}, from{}, to{}, var{};
      };
      std::vector<uintlen_t> phi_block((size_t)(f.phis_f.edge_count()),
                                       uintlen_t(-1));
      for (uintlen_t b = 0; b < n; ++b)
        for (uintlen_t phi : f.phis_f.index_range()[size_t(b)])
          phi_block[size_t(phi)] = b;
      std::vector<urec_t> urs{};
      std::vector<oprec_t> ops{};
      std::vector<std::array<uintlen_t, 3>> ents{};
      std::vector<uintlen_t> scratch{};
      const auto cnt = for_each_maybe_uninitialized_read<pi_version_v>(
          scratch, f.var_count, f.source_count, f.source_count, f.idoms_,
          f.dom_forest_, f.succs_f, f.preds_f, f.succ_to_pred, f.phis_f,
          f.events,
          [&](uintlen_t s, uintlen_t e, uintlen_t b, uintlen_t v) noexcept {
            urs.push_back(urec_t{s, e, b, v});
          },
          [&](uintlen_t phi, bi_edge_id_t<pi_version_v> edge, uintlen_t,
              uintlen_t v) noexcept {
            ops.push_back(oprec_t{phi, edge.pred_index, edge.succ_index,
                                  edge.from, edge.to, v});
          },
          [&](uintlen_t phi, uintlen_t b, uintlen_t v) noexcept {
            ents.push_back({phi, b, v});
          });
      if (cnt != urs.size() + ops.size() + ents.size())
        fail("s124-uninit-count", seed);
      std::set<std::pair<uintlen_t, uintlen_t>> got_reads{}, want_reads{};
      for (const auto &r : urs) {
        if (r.block >= f.events.size() ||
            r.event >= f.events[size_t(r.block)].size() ||
            !f.events[size_t(r.block)][size_t(r.event)].reads ||
            f.events[size_t(r.block)][size_t(r.event)].source != r.source ||
            f.events[size_t(r.block)][size_t(r.event)].var != r.var)
          fail("s124-uninit-read-tuple", seed);
        if (!got_reads.insert({r.block, r.event}).second)
          fail("s124-uninit-read-dup", seed);
      }
      for (const auto &kv : rr2.read_reach)
        if (kv.second == uintlen_t(-1))
          want_reads.insert(kv.first);
      if (got_reads != want_reads)
        fail("s124-uninit-reads", seed);
      std::set<std::pair<uintlen_t, uintlen_t>> got_ops{}, want_ops{};
      for (const auto &o : ops) {
        if (o.var != f.phis_f.edges[size_t(o.phi)] ||
            phi_block[size_t(o.phi)] != o.to ||
            f.succs_f.get_edge_from(size_t(o.se)) != o.from ||
            f.succs_f.get_edge_to(size_t(o.se)) != o.to ||
            f.succ_to_pred[size_t(o.se)] != o.pe ||
            f.preds_f.get_edge_from(size_t(o.pe)) != o.to)
          fail("s124-uninit-operand-tuple", seed);
        if (!got_ops.insert({o.phi, o.pe}).second)
          fail("s124-uninit-operand-dup", seed);
      }
      for (const auto &kv : rr2.phi_operand)
        if (kv.second == uintlen_t(-1))
          want_ops.insert(kv.first);
      if (got_ops != want_ops)
        fail("s124-uninit-operands", seed);
      std::set<uintlen_t> got_ents{}, want_ents{};
      for (const auto &e : ents) {
        if (e[2] != f.phis_f.edges[size_t(e[0])] ||
            phi_block[size_t(e[0])] != e[1])
          fail("s124-uninit-entry-tuple", seed);
        if (!got_ents.insert(e[0]).second)
          fail("s124-uninit-entry-dup", seed);
      }
      for (const auto &kv : rr2.phi_entry)
        if (kv.second == uintlen_t(-1))
          want_ents.insert(kv.first);
      if (got_ents != want_ents)
        fail("s124-uninit-entries", seed);
      g_checks += 4;
    }
    {
      // the crafted program : the branch join , one var written on one
      // arm only -- the rename tables vs my hand oracle , the uninit
      // faces ( both variants ) vs the three hand rides
      std::vector<std::vector<uintlen_t>> csuccs{{1, 2}, {3}, {3}, {}};
      const auto csuccs_f = make_basic_forest<pi_version_v>(csuccs);
      auto [cpreds_f, cbij] = csuccs_f.make_inv_bij(4, false);
      const std::vector<uintlen_t> cidoms{0, 0, 0, 0};
      const auto cdom_f =
          make_dominator_forest_given_dominators<pi_version_v>(cidoms);
      const std::vector<std::vector<uintlen_t>> cphi_rows{{}, {}, {}, {0}};
      const auto cphis_f = make_basic_forest<pi_version_v>(cphi_rows);
      std::vector<std::vector<pi_event_t>> cevents{
          {},
          std::vector<pi_event_t>{pi_event_t{0, 0, false, true, op_const_v, 0}},
          std::vector<pi_event_t>{pi_event_t{1, 0, true, false, op_print_v, 0}},
          std::vector<pi_event_t>{
              pi_event_t{2, 0, true, false, op_print_v, 0}}};
      {
        rename_rec_t R(4);
        std::vector<uintlen_t> scratch{};
        std::apply(
            [&](auto &&...cb) {
              rename_ssa<pi_version_v>(scratch, 1, 3, 3, cidoms, cdom_f,
                                       csuccs_f, cpreds_f, cbij, cphis_f,
                                       cevents, cb...);
            },
            pack(R));
        // the hand oracle : the B2 read uninit , the B3 read the phi ,
        // the phi entry uninit , the B1/B2 operands
        const std::map<std::pair<uintlen_t, uintlen_t>, uintlen_t> want_reads{
            {{2, 0}, uintlen_t(-1)}, {{3, 0}, uintlen_t(3)}};
        const std::map<uintlen_t, uintlen_t> want_entries{{0, uintlen_t(-1)}};
        const std::map<std::pair<uintlen_t, uintlen_t>, uintlen_t> want_ops{
            {{0, cbij[2]}, uintlen_t(0)}, {{0, cbij[3]}, uintlen_t(-1)}};
        if (R.read != want_reads)
          fail("s124-crafted-rename-reads", seed);
        if (R.phi_entry != want_entries)
          fail("s124-crafted-rename-entries", seed);
        if (R.phi_op != want_ops)
          fail("s124-crafted-rename-operands", seed);
        g_checks += 3;
      }
      struct urec_t {
        uintlen_t source{}, event{}, block{}, var{};
      };
      struct oprec_t {
        uintlen_t phi{}, pe{}, var{};
      };
      auto crafted_uninit =
          [&](uintlen_t cnt, const std::vector<urec_t> &urs,
              const std::vector<oprec_t> &ops,
              const std::vector<std::array<uintlen_t, 3>> &ents) {
            if (cnt != 3 || urs.size() != 1 || ops.size() != 1 ||
                ents.size() != 1)
              fail("s124-crafted-uninit-count", seed);
            if (urs.size() == 1 && !(urs[0].source == 1 && urs[0].event == 0 &&
                                     urs[0].block == 2 && urs[0].var == 0))
              fail("s124-crafted-uninit-read", seed);
            if (ops.size() == 1 &&
                !(ops[0].phi == 0 && ops[0].pe == cbij[3] && ops[0].var == 0))
              fail("s124-crafted-uninit-operand", seed);
            if (ents.size() == 1 &&
                !(ents[0][0] == 0 && ents[0][1] == 3 && ents[0][2] == 0))
              fail("s124-crafted-uninit-entry", seed);
            g_checks++;
          };
      { // the vector variant over the crafted program
        std::vector<urec_t> urs{};
        std::vector<oprec_t> ops{};
        std::vector<std::array<uintlen_t, 3>> ents{};
        std::vector<uintlen_t> cscratch{};
        const uintlen_t c1 = for_each_maybe_uninitialized_read<pi_version_v>(
            cscratch, 1, 3, 3, cidoms, cdom_f, csuccs_f, cpreds_f, cbij,
            cphis_f, cevents,
            [&](uintlen_t s, uintlen_t e, uintlen_t b, uintlen_t v) noexcept {
              urs.push_back(urec_t{s, e, b, v});
            },
            [&](uintlen_t phi, bi_edge_id_t<pi_version_v> edge, uintlen_t,
                uintlen_t v) noexcept {
              ops.push_back(oprec_t{phi, edge.pred_index, v});
            },
            [&](uintlen_t phi, uintlen_t b, uintlen_t v) noexcept {
              ents.push_back({phi, b, v});
            });
        crafted_uninit(c1, urs, ops, ents);
      }
      { // the allocator variant over the crafted program
        std::vector<urec_t> urs{};
        std::vector<oprec_t> ops{};
        std::vector<std::array<uintlen_t, 3>> ents{};
        std::vector<uintlen_t> carena{};
        const uintlen_t c2 = for_each_maybe_uninitialized_read<pi_version_v>(
            [&](uintlen_t sz) noexcept {
              carena.assign(size_t(sz), uintlen_t(0));
              return carena.data();
            },
            [](auto &&, uintlen_t) noexcept {}, 1, 3, 3, cidoms, cdom_f,
            csuccs_f, cpreds_f, cbij, cphis_f, cevents,
            [&](uintlen_t s, uintlen_t e, uintlen_t b, uintlen_t v) noexcept {
              urs.push_back(urec_t{s, e, b, v});
            },
            [&](uintlen_t phi, bi_edge_id_t<pi_version_v> edge, uintlen_t,
                uintlen_t v) noexcept {
              ops.push_back(oprec_t{phi, edge.pred_index, v});
            },
            [&](uintlen_t phi, uintlen_t b, uintlen_t v) noexcept {
              ents.push_back({phi, b, v});
            });
        crafted_uninit(c2, urs, ops, ents);
      }
    }
    { // the reflow plan : the prefix-sum partition oracle ( the block
      // spans tile , the edge instructions sit inside their block 's
      // span , the total ) -- the degenerate boards included
      const uintlen_t rn = uintlen_t(g_div.mod(rng(), 8, seed));
      std::vector<std::vector<uintlen_t>> rrows((size_t)(rn));
      std::vector<uintlen_t> heads((size_t)(rn), 0);
      for (uintlen_t b = 0; b < rn; ++b) {
        heads[size_t(b)] = uintlen_t(g_div.mod(rng(), 4, seed));
        const uintlen_t out = uintlen_t(g_div.mod(rng(), 4, seed));
        for (uintlen_t k = 0; k < out; ++k)
          rrows[size_t(b)].push_back(uintlen_t(g_div.mod(rng(), 5, seed)));
      }
      if (g_div.mod(rng(), 2, seed) == 0)
        for (uintlen_t b = 0; b < rn; ++b)
          heads[size_t(b)] = 0; // the all-zero degenerate
      const auto rforest = make_basic_forest<pi_version_v>(rrows);
      const auto plan = calculate_reflow_plan<pi_version_v>(heads, rforest);
      uintlen_t total_edges = 0;
      for (const auto &row : rrows)
        total_edges += uintlen_t(row.size());
      if (plan.size() != rn + 1 + total_edges)
        fail("s124-reflow-size", seed);
      uintlen_t my_total = 0;
      for (uintlen_t b = 0; b < rn; ++b) {
        my_total += heads[size_t(b)];
        for (uintlen_t k : rrows[size_t(b)])
          my_total += 1 + k;
      }
      if (plan[size_t(rn)] != my_total)
        fail("s124-reflow-total", seed);
      uintlen_t idx = 0;
      uintlen_t eid = 0;
      bool walk_ok = true;
      for (uintlen_t b = 0; b < rn; ++b) {
        if (plan[size_t(b)] != idx)
          walk_ok = false;
        idx += heads[size_t(b)];
        for (uintlen_t k = 0; k < rrows[size_t(b)].size(); ++k, ++eid) {
          if (plan[size_t(rn + 1 + eid)] != idx)
            walk_ok = false;
          idx += 1 + rrows[size_t(b)][size_t(k)];
        }
      }
      if (!walk_ok)
        fail("s124-reflow-walk", seed);
      // the partition oracle : every edge instruction inside its own
      // block 's span
      {
        uintlen_t span = 0;
        bool part_ok = true;
        uintlen_t eidx = 0;
        for (uintlen_t b = 0; b < rn; ++b) {
          const uintlen_t span_end = [&]() {
            uintlen_t s = span + heads[size_t(b)];
            for (uintlen_t k : rrows[size_t(b)])
              s += 1 + k;
            return s;
          }();
          for (uintlen_t k = 0; k < rrows[size_t(b)].size(); ++k, ++eidx) {
            const uintlen_t off = plan[size_t(rn + 1 + eidx)];
            if (off < span + heads[size_t(b)] || off >= span_end)
              part_ok = false;
          }
          span = span_end;
        }
        if (span != my_total)
          part_ok = false;
        if (!part_ok)
          fail("s124-reflow-partition", seed);
      }
      g_checks += 4;
    }
    { // the trivial phi pick : the unique non-none non-dst arg ( the
      // none when zero / many ) , the drawn arg rows + the degenerates
      const uintlen_t picks = uintlen_t(2 + g_div.mod(rng(), 4, seed));
      for (uintlen_t t = 0; t < picks; ++t) {
        const uintlen_t len = uintlen_t(g_div.mod(rng(), 9, seed));
        const uintlen_t dst = uintlen_t(g_div.mod(rng(), 6, seed));
        std::vector<uintlen_t> args{};
        for (uintlen_t k = 0; k < len; ++k) {
          uintlen_t a = uintlen_t(g_div.mod(rng(), 6, seed));
          if (g_div.mod(rng(), 6, seed) == 0)
            a = uintlen_t(-1);
          if (g_div.mod(rng(), 7, seed) == 0)
            a = dst;
          if (g_div.mod(rng(), 5, seed) == 0 && !args.empty())
            args.push_back(args.back()); // a duplicate
          args.push_back(a);
        }
        std::set<uintlen_t> distinct{};
        for (uintlen_t a : args)
          if (a != uintlen_t(-1) && a != dst)
            distinct.insert(a);
        const uintlen_t want =
            distinct.size() == 1 ? *distinct.begin() : uintlen_t(-1);
        if (calculate_trivial_phi_picked<pi_version_v>(args, dst) != want)
          fail("s124-trivial-pick", seed);
        std::set<uintlen_t> distinct2{};
        for (uintlen_t a : args)
          if (a != uintlen_t(-1))
            distinct2.insert(a);
        const uintlen_t want2 =
            distinct2.size() == 1 ? *distinct2.begin() : uintlen_t(-1);
        if (calculate_trivial_phi_picked<pi_version_v>(args) != want2)
          fail("s124-trivial-pick-default", seed);
        g_checks += 2;
      }
      // the degenerates : the empty and the all-none rows
      if (calculate_trivial_phi_picked<pi_version_v>(
              std::vector<uintlen_t>{}) != uintlen_t(-1) ||
          calculate_trivial_phi_picked<pi_version_v>(std::vector<uintlen_t>{
              uintlen_t(-1), uintlen_t(-1)}) != uintlen_t(-1))
        fail("s124-trivial-pick-degenerate", seed);
      g_checks++;
    }
  }

  // the junk forest ( shared by the destruct + the class rounds ) : the
  // out-of-range targets n+1..n+4 , the none , the huge bit
  std::vector<std::vector<uintlen_t>> junk_rows((size_t)(n));
  for (uintlen_t b = 0; b < n; ++b) {
    const uintlen_t out = uintlen_t(g_div.mod(rng(), 4, seed));
    for (uintlen_t k = 0; k < out; ++k) {
      uintlen_t t = uintlen_t(g_div.mod(rng(), n + 5, seed));
      if (g_div.mod(rng(), 9, seed) == 0)
        t = uintlen_t(-1);
      if (g_div.mod(rng(), 13, seed) == 0)
        t = uintlen_t(1) << (sizeof(uintlen_t) * 8 - 1);
      junk_rows[size_t(b)].push_back(t);
    }
  }
  const auto junk_f = make_basic_forest<pi_version_v>(junk_rows);

  // ( s124f ) THE DESTRUCT FAMILY -- has_many_valid_indices , the
  // destroy_ssa stream + the semantic round trip , the edge split graph
  {
    { // the predicate : >= 2 distinct non-none members ( my own set
      // count ) -- the live rows , the drawn junk rows , the degenerates
      auto many_brute = [](const std::vector<uintlen_t> &row) {
        std::set<uintlen_t> s{};
        for (uintlen_t v : row)
          if (v != uintlen_t(-1))
            s.insert(v);
        return s.size() >= 2;
      };
      for (uintlen_t b = 0; b < n; ++b) {
        const std::vector<uintlen_t> row{c.raw_succs[size_t(b)].begin(),
                                         c.raw_succs[size_t(b)].end()};
        if (has_many_valid_indices<pi_version_v>(
                f.succs_f.range()[size_t(b)]) != many_brute(row))
          fail("s124-many-indices-live", seed);
      }
      g_checks++;
      const uintlen_t rows = uintlen_t(1 + g_div.mod(rng(), 6, seed));
      for (uintlen_t r = 0; r < rows; ++r) {
        const uintlen_t len = uintlen_t(g_div.mod(rng(), 7, seed));
        std::vector<uintlen_t> row{};
        for (uintlen_t k = 0; k < len; ++k) {
          uintlen_t v = uintlen_t(g_div.mod(rng(), n + 3, seed));
          if (g_div.mod(rng(), 6, seed) == 0)
            v = uintlen_t(-1);
          if (g_div.mod(rng(), 4, seed) == 0 && !row.empty())
            row.push_back(row.back()); // a duplicate
          row.push_back(v);
        }
        if (has_many_valid_indices<pi_version_v>(row) != many_brute(row))
          fail("s124-many-indices-junk", seed);
        g_checks++;
      }
      if (has_many_valid_indices<pi_version_v>(std::vector<uintlen_t>{}) ||
          has_many_valid_indices<pi_version_v>(std::vector<uintlen_t>{7}))
        fail("s124-many-indices-degenerate", seed);
      g_checks++;
    }
    {
      // destroy_ssa over the live tables : my own capture , the
      // definitional critical gate , the copy-stream invariants , the
      // temp + removed-phi censuses , the SSA-vs-destructed round trip
      std::vector<std::vector<std::pair<uintlen_t, uintlen_t>>> edge_copies(
          size_t(f.succs_f.edge_count()));
      std::vector<std::array<uintlen_t, 4>> critical{};
      std::vector<std::array<uintlen_t, 9>> copies{};
      std::vector<std::vector<uintlen_t>> temp_cycles{};
      std::vector<uintlen_t> temp_edges{};
      // the elided cycles ( the -1 tell ) : { the edge , the head , the
      // elision slot } -- no mint , the saves/restores ride the slot .
      std::vector<std::array<uintlen_t, 3>> elisions{};
      std::vector<std::array<uintlen_t, 3>> removed{};
      const uintlen_t first_temp = f.source_count * 2 + f.phis_f.edge_count();
      const auto [copy_ret, temp_ret] = destroy_ssa<pi_version_v>(
          f.succs_f, f.preds_f, f.succ_to_pred, f.phis_f,
          /* phi_operand_source_of */
          [&](uintlen_t phi, bi_edge_id_t<pi_version_v> edge) noexcept {
            return f.phi_operand_of(phi, edge.pred_index);
          },
          /* phi_source_of */
          [&](uintlen_t phi) noexcept { return f.source_count + phi; },
          /* critical_edge_callback */
          [&](bi_edge_id_t<pi_version_v> edge) noexcept {
            critical.push_back(
                {edge.succ_index, edge.pred_index, edge.from, edge.to});
          },
          /* copy_callback */
          [&](uintlen_t dst, uintlen_t src, bi_edge_id_t<pi_version_v> edge,
              uintlen_t phi, uintlen_t var, uintlen_t seq) noexcept {
            edge_copies[size_t(edge.succ_index)].emplace_back(dst, src);
            copies.push_back({dst, src, edge.succ_index, edge.pred_index,
                              edge.from, edge.to, phi, var, seq});
          },
          /* temp_callback */
          [&](bi_edge_id_t<pi_version_v> edge, auto &&cycle_locations,
              uintlen_t sequence) noexcept -> uintlen_t {
            std::vector<uintlen_t> members{};
            for (uintlen_t v : cycle_locations)
              members.push_back(v);
            if (sequence == uintlen_t(-1)) {
              // THE ELISION TELL : no mint -- the head 's value escapes
              // to an out-of-cycle dst ( the elision slot ) .
              uintlen_t slot = uintlen_t(-1);
              for (uintlen_t phi : f.phis_f.index_range()[size_t(edge.to)]) {
                const uintlen_t op = f.phi_operand_of(phi, edge.pred_index);
                if (op != members[size_t(0)])
                  continue;
                const uintlen_t dst = f.source_count + phi;
                bool dst_member = false;
                for (uintlen_t m : members)
                  dst_member = dst_member || m == dst;
                if (!dst_member) {
                  slot = dst;
                  break;
                }
              }
              elisions.push_back({edge.succ_index, members[size_t(0)], slot});
              return uintlen_t(0);
            }
            temp_cycles.push_back(std::move(members));
            const uintlen_t temp_id = first_temp + uintlen_t(temp_edges.size());
            temp_edges.push_back(edge.succ_index);
            return temp_id;
          },
          /* remove_phi_callback */
          [&](uintlen_t phi, uintlen_t block, uintlen_t var) noexcept {
            removed.push_back({phi, block, var});
          });
      { // the critical set : the definitional gate ( the phi-bearing
        // target , the fan-out source , the multi-pred target , the
        // multi-DEST source -- my own distinct count )
        std::vector<std::array<uintlen_t, 4>> want{};
        for (uintlen_t from : f.succs_f.node_index_range()) {
          const auto bir = f.succs_f.basic_index_range()[size_t(from)];
          std::set<uintlen_t> distinct{};
          for (uintlen_t t : f.succs_f.range()[size_t(from)])
            if (t != uintlen_t(-1))
              distinct.insert(t);
          const bool multi_dest = distinct.size() >= 2;
          for (uintlen_t k = 0; k < bir.n; ++k) {
            const uintlen_t se = bir.i + k;
            const uintlen_t to = f.succs_f.edges[size_t(se)];
            if (std::ranges::empty(f.phis_f.index_range()[size_t(to)]))
              continue;
            if (bir.n > 1 &&
                uintlen_t(std::ranges::size(
                    f.preds_f.index_range()[size_t(to)])) > 1 &&
                multi_dest)
              want.push_back({se, f.succ_to_pred[size_t(se)], from, to});
          }
        }
        if (critical != want)
          fail("s124-destroy-critical", seed);
        g_checks++;
      }
      { // the copy stream : the running sequence , the edge
        // consistency , the location discipline ( the phi 's own slot
        // or a minted temp as dst , the operand / the none / a temp as
        // src )
        const auto is_temp = [&](uintlen_t loc) noexcept {
          return first_temp <= loc && loc < first_temp + temp_edges.size();
        };
        uintlen_t seq = 0;
        for (const auto &r : copies) {
          if (r[8] != seq)
            fail("s124-destroy-copy-seq", seed);
          ++seq;
          if (f.succ_to_pred[size_t(r[2])] != r[3] ||
              f.succs_f.get_edge_from(size_t(r[2])) != r[4] ||
              f.succs_f.get_edge_to(size_t(r[2])) != r[5])
            fail("s124-destroy-copy-edges", seed);
          if (r[6] == uintlen_t(-1)) {
            if (r[7] != uintlen_t(-1) || !is_temp(r[0]) ||
                r[1] == uintlen_t(-1))
              fail("s124-destroy-copy-save", seed);
            continue;
          }
          if (r[7] != f.phis_f.edges[size_t(r[6])])
            fail("s124-destroy-copy-var", seed);
          if (r[0] != f.source_count + r[6] && !is_temp(r[0]))
            fail("s124-destroy-copy-dst", seed);
          const uintlen_t operand = f.phi_operand_of(r[6], r[3]);
          // the elision face : the restore may read THE ELISION SLOT
          // ( an out-of-cycle phi slot doubling as the save ) -- the
          // row 's phi must still read the elided cycle 's head and
          // the save row must precede it .
          uintlen_t elision_head = uintlen_t(-2);
          for (const auto &el : elisions)
            if (el[0] == r[2] && el[2] == r[1])
              elision_head = el[1];
          if (r[1] != operand && r[1] != uintlen_t(-1) && !is_temp(r[1]) &&
              !(elision_head != uintlen_t(-2) && elision_head == operand))
            fail("s124-destroy-copy-src", seed);
          if (elision_head != uintlen_t(-2) && r[1] != operand) {
            bool save_seen = false;
            for (const auto &s : copies)
              if (s[2] == r[2] && s[0] == r[1] && s[8] < r[8]) {
                save_seen = true;
                break;
              }
            if (!save_seen)
              fail("s124-destroy-copy-elision-save", seed);
          }
          if (is_temp(r[0]) && is_temp(r[1]))
            fail("s124-destroy-copy-both-temps", seed);
          if (is_temp(r[1]) && r[0] != f.source_count + r[6])
            fail("s124-destroy-copy-restore", seed);
        }
        if (uintlen_t(copies.size()) != copy_ret)
          fail("s124-destroy-copy-count", seed);
        g_checks++;
      }
      { // the temps : minted sequentially , each on a real succ edge ,
        // each rode a real cycle ( >= 2 locations ) -- the ELIDED cycles
        // mint nothing ( the -1 tell ) : the slot IS the temp
        if (uintlen_t(temp_edges.size()) != temp_ret)
          fail("s124-destroy-temp-count", seed);
        for (uintlen_t i = 0; i < temp_edges.size(); ++i) {
          if (temp_edges[size_t(i)] >= f.succs_f.edge_count())
            fail("s124-destroy-temp-edge", seed);
          if (temp_cycles[size_t(i)].size() < 2)
            fail("s124-destroy-temp-cycle", seed);
        }
        for (const auto &el : elisions) {
          if (el[0] >= f.succs_f.edge_count())
            fail("s124-destroy-elision-edge", seed);
          if (el[2] == uintlen_t(-1))
            fail("s124-destroy-elision-slot", seed);
          bool slot_is_phi = false;
          for (uintlen_t block : f.phis_f.node_index_range())
            for (uintlen_t phi : f.phis_f.index_range()[size_t(block)])
              slot_is_phi = slot_is_phi || el[2] == f.source_count + phi;
          if (!slot_is_phi)
            fail("s124-destroy-elision-slot-kind", seed);
        }
        g_checks++;
      }
      { // the removed-phi census : every phi exactly once , the block
        // and the var along
        uintlen_t i = 0;
        for (uintlen_t block : f.phis_f.node_index_range())
          for (uintlen_t phi : f.phis_f.index_range()[size_t(block)]) {
            if (i >= removed.size() || removed[size_t(i)][0] != phi ||
                removed[size_t(i)][1] != block ||
                removed[size_t(i)][2] != f.phis_f.edges[size_t(phi)])
              fail("s124-destroy-removed-census", seed);
            ++i;
          }
        if (i != removed.size())
          fail("s124-destroy-removed-count", seed);
        g_checks++;
      }
      { // THE ROUND TRIP : the SSA walk vs my own destructed walk over
        // MY edge copy program , drawn-free fixed policies ( the loops
        // + the exits ride the path walk )
        const uintlen_t span = first_temp + uintlen_t(temp_edges.size()) + 8;
        for (uint32_t policy = 0; policy < 5; ++policy) {
          const auto path = f.make_path(
              first_entry,
              [&](uintlen_t step, uintlen_t k) noexcept {
                return (policy * 13 + step * 5 + 7) % k;
              },
              40);
          std::vector<std::pair<uintlen_t, uint64_t>> ssa_prints{},
              dst_prints{};
          std::vector<uint64_t> ssa_values{};
          f.eval_ssa(path, ssa_prints, ssa_values);
          std::vector<uint64_t> values((size_t)(span), 0);
          for (uintlen_t i = 0; i < path.blocks.size(); ++i) {
            const uintlen_t block = path.blocks[size_t(i)];
            for (uintlen_t e = 0; e < f.events[size_t(block)].size(); ++e) {
              const pi_event_t &ev = f.events[size_t(block)][size_t(e)];
              uint64_t read = 0;
              if (ev.reads) {
                const uintlen_t reach = f.read_reach_of(block, e);
                read = (reach == uintlen_t(-1)) ? 0 : values[size_t(reach)];
              }
              if (ev.op == op_print_v) {
                dst_prints.emplace_back(f.event_id(block, e), read);
                continue;
              }
              values[size_t(ev.source)] = pi_eval_event(ev, read);
            }
            const uintlen_t out = path.out_edges[size_t(i)];
            // the FINAL out edge is the cap-cut continuation -- its
            // target is never entered on the recorded path ( eval_ssa
            // assigns no phis there ) , so its copies stay unapplied .
            if (out == uintlen_t(-1) || i + 1 == path.blocks.size())
              continue;
            for (const auto &[dst, src] : edge_copies[size_t(out)])
              values[size_t(dst)] =
                  (src == uintlen_t(-1)) ? 0 : values[size_t(src)];
          }
          if (ssa_prints != dst_prints)
            fail("s124-destroy-semantics-prints", seed);
          const uintlen_t cmp_span = f.source_count + f.phis_f.edge_count();
          for (uintlen_t w = 0; w < cmp_span; ++w)
            if (ssa_values[size_t(w)] != values[size_t(w)])
              fail("s124-destroy-semantics-values", seed);
          g_checks++;
        }
      }
    }
    {
      // the edge split graph : the split-node insertion ( the fan-out
      // sources into phi rows only ) vs my own row rebuild + the
      // callback streams ; calculate_edge_splits rides INSIDE ( its
      // split callbacks ARE this stream )
      auto run_split = [&](const auto &forest,
                           const std::vector<uint8_t> &phi_flag) {
        const uintlen_t nc = forest.node_count();
        const uintlen_t orig_ec = forest.edge_count();
        std::vector<std::vector<uintlen_t>> want_rows((size_t)(nc));
        std::vector<std::vector<uintlen_t>> pending{};
        std::vector<std::array<uintlen_t, 3>> want_split{};
        std::vector<uintlen_t> want_plain_edges{};
        uintlen_t eid = 0;
        for (uintlen_t b = 0; b < nc; ++b) {
          const std::vector<uintlen_t> row{forest.range()[size_t(b)].begin(),
                                           forest.range()[size_t(b)].end()};
          want_rows[size_t(b)] = row;
          std::set<uintlen_t> distinct{};
          for (uintlen_t t : row)
            if (t != uintlen_t(-1))
              distinct.insert(t);
          const bool many = distinct.size() >= 2;
          for (uintlen_t k = 0; k < row.size(); ++k, ++eid) {
            const uintlen_t to = row[size_t(k)];
            if (many && to < nc && phi_flag[size_t(to)]) {
              const uintlen_t new_node = nc + uintlen_t(pending.size());
              want_rows[size_t(b)][size_t(k)] = new_node;
              want_split.push_back(
                  {eid, new_node, orig_ec + uintlen_t(pending.size())});
              pending.push_back({to});
            } else {
              want_plain_edges.push_back(eid);
            }
          }
        }
        for (const auto &p : pending)
          want_rows.push_back(p);
        std::vector<std::array<uintlen_t, 3>> got_split{};
        std::vector<uintlen_t> got_plain{};
        const auto sg = calculate_edge_split_graph<pi_version_v>(
            forest, phi_flag,
            [&](edge_id_t<pi_version_v> e, uintlen_t new_node,
                uintlen_t new_edge) noexcept {
              got_split.push_back({e.index, new_node, new_edge});
            },
            [&](edge_id_t<pi_version_v> e) noexcept {
              got_plain.push_back(e.index);
            });
        if (!forest_rows_eq(sg, want_rows))
          fail("s124-edge-split-rows", seed);
        if (got_split != want_split)
          fail("s124-edge-split-stream", seed);
        if (got_plain != want_plain_edges)
          fail("s124-edge-split-plain-stream", seed);
        g_checks += 3;
      };
      { // the live forest + the drawn phi flags
        std::vector<uint8_t> flags((size_t)(n), 0);
        for (uintlen_t b = 0; b < n; ++b)
          flags[size_t(b)] = uint8_t(g_div.mod(rng(), 2, seed));
        run_split(f.succs_f, flags);
      }
      run_split(junk_f, std::vector<uint8_t>(size_t(n), 1));
      // the crafted split shape : a real split every iteration
      {
        const std::vector<std::vector<uintlen_t>> rows{{1, 2}, {3}, {3}, {}};
        run_split(make_basic_forest<pi_version_v>(rows),
                  std::vector<uint8_t>{0, 0, 1, 0});
      }
      // the degenerates : the self-loop single ( no split -- one
      // distinct target ) and the empty board
      run_split(make_basic_forest<pi_version_v>(
                    std::vector<std::vector<uintlen_t>>{{0}}),
                std::vector<uint8_t>{1});
      run_split(make_basic_forest<pi_version_v>(
                    std::vector<std::vector<uintlen_t>>{}),
                std::vector<uint8_t>{});
    }
  }

  // ( s124g ) THE EDGE CLASS FAMILY -- make_edge_class_grouped_forest
  // vs my own bucket rebuild ( the regrouped rows , the per-( block ,
  // class ) prefix table , the old-to-new edge map ) + the slot round
  // trips over the grouped forest .
  {
    auto run_classes = [&](const auto &forest, uintlen_t classes,
                           uintlen_t kind) {
      auto classer = [&](edge_id_t<pi_version_v> e) noexcept {
        return kind ? uintlen_t(e.to % classes)
                    : uintlen_t((e.to + e.index) % classes);
      };
      const uintlen_t nc = forest.node_count();
      const auto got = make_edge_class_grouped_forest<pi_version_v>(
          forest, classer, classes);
      // my rebuild : the buckets per ( block , class ) , the prefix
      // table , the fill order
      std::vector<std::vector<uintlen_t>> buckets((size_t)(nc)*classes);
      std::vector<std::vector<uintlen_t>> want_rows((size_t)(nc));
      std::vector<uintlen_t> want_start((size_t)(nc)*classes, 0);
      std::vector<uintlen_t> want_old2new((size_t)(forest.edge_count()),
                                          uintlen_t(-1));
      {
        uintlen_t old_eid = 0;
        for (uintlen_t b = 0; b < nc; ++b)
          for (uintlen_t t : forest.range()[size_t(b)]) {
            buckets[size_t(b) * classes +
                    classer(edge_id_t<pi_version_v>{old_eid, b, t})]
                .push_back(t);
            ++old_eid;
          }
        uintlen_t total = 0;
        for (uintlen_t b = 0; b < nc; ++b)
          for (uintlen_t cls = 0; cls < classes; ++cls) {
            want_start[size_t(b) * classes + cls] = total;
            total += uintlen_t(buckets[size_t(b) * classes + cls].size());
          }
        std::vector<uintlen_t> fill(want_start);
        old_eid = 0;
        for (uintlen_t b = 0; b < nc; ++b)
          for (uintlen_t t : forest.range()[size_t(b)]) {
            const uintlen_t cls =
                classer(edge_id_t<pi_version_v>{old_eid, b, t});
            want_old2new[size_t(old_eid)] = fill[size_t(b) * classes + cls]++;
            ++old_eid;
          }
        for (uintlen_t b = 0; b < nc; ++b)
          for (uintlen_t cls = 0; cls < classes; ++cls)
            for (uintlen_t t : buckets[size_t(b) * classes + cls])
              want_rows[size_t(b)].push_back(t);
      }
      if (got.class_count != classes)
        fail("s124-edge-class-count", seed);
      if (!forest_rows_eq(got.result, want_rows))
        fail("s124-edge-class-rows", seed);
      if (got.class_start != want_start)
        fail("s124-edge-class-starts", seed);
      if (got.old_edge_to_new != want_old2new)
        fail("s124-edge-class-map", seed);
      g_checks += 4;
      // the slot round trips : class_of_slot inverse of slot_in_class ,
      // and the class matches the classer on the original edge
      std::vector<uintlen_t> new2old(want_old2new.size(), uintlen_t(-1));
      for (uintlen_t j = 0; j < want_old2new.size(); ++j)
        if (want_old2new[size_t(j)] != uintlen_t(-1))
          new2old[size_t(want_old2new[size_t(j)])] = j;
      for (uintlen_t ne = 0; ne < got.result.edge_count(); ++ne) {
        const uintlen_t from = got.result.get_edge_from(size_t(ne));
        const uintlen_t cls = got.class_of_slot(size_t(ne));
        if (cls >= classes) {
          fail("s124-edge-class-of-slot", seed);
          continue;
        }
        const uintlen_t start = got.class_start[size_t(from) * classes + cls];
        if (ne < start || got.slot_in_class(size_t(ne), cls) != ne - start)
          fail("s124-edge-slot-in-class", seed);
        const uintlen_t old_eid = new2old[size_t(ne)];
        if (classer(edge_id_t<pi_version_v>{
                old_eid, forest.get_edge_from(size_t(old_eid)),
                forest.get_edge_to(size_t(old_eid))}) != cls)
          fail("s124-edge-class-round-trip", seed);
      }
      g_checks++;
    };
    run_classes(f.succs_f, uintlen_t(1 + g_div.mod(rng(), 3, seed)),
                uintlen_t(g_div.mod(rng(), 2, seed)));
    run_classes(junk_f, uintlen_t(2 + g_div.mod(rng(), 2, seed)),
                uintlen_t(g_div.mod(rng(), 2, seed)));
    run_classes(f.succs_f, 1, 0); // the single-class identity face
    run_classes(
        make_basic_forest<pi_version_v>(std::vector<std::vector<uintlen_t>>{}),
        2, 0); // the empty board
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
inline int run_test_graph_fuzz_idf_s124_ssa_events_idf_family(int argc,
                                                              char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s124_ssa_events_idf_family",
      [](fn::fuzz_state_t &st) { fn::s124_ssa_events_idf_family(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
