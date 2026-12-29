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
// usage_phis.hpp -- a first-time user's mini SSA front end: phi placement on a
// hardcoded 8-block CFG, built on mjz::graph_ns 's idf.hpp ( the dominance
// frontier family ) + ssa.hpp ( phi placement , the trivial-phi pick ,
// edge-class regrouping ) , with dom.hpp 's dominators and csr.hpp 's CSRs as
// glue .
//
// Scenario ( drawn on paper BEFORE any code ran ) :
//
//        0 entry ---> 1 branch --+-> 2 then ----+
//                                 |             v
//                                 +-> 3 else --> 4 join ---> 5 loop-hdr --+-->
//                                 7 exit
//                                              ^             ^            |
//                                              |             +--> 6 body --+
//                                              +----------------------------
//
//   succ rows : 0:{1} 1:{2,3} 2:{4} 3:{4} 4:{5} 5:{6,7} 6:{5} 7:{} ; vars :
//   x ( entry+then+else ) , y ( loop body only ) , z ( entry only ) , t ( then
//   only , PLUS an edge-carried " unpack " on the back edge 6->5 -- the merge
//   at the successor rides an ordinary phi , the forced-phi site is block 5 ) .
// Every expected answer was HAND-DERIVED first ; a naive bitset oracle ( own
// dominator dataflow + own frontier definition + own worklist ) re-derives it
// all independently . run_phis() returns the FAILED-check count ( 0 = pass ) .

#ifndef MJZ_GRAPH_USERS_USAGE_PHIS_FILE_
#define MJZ_GRAPH_USERS_USAGE_PHIS_FILE_

#include "../../scc.hpp" // the canon analysis ( the condensed twins' prepass )
#include "../../ssa.hpp" // pulls csr.hpp + dom.hpp + idf.hpp

namespace phis_demo {
using namespace mjz;           // the scalars ( uintlen_t , version_t ... )
using namespace mjz::graph_ns; // the graph family

// ------------------------------------------------------------ the scenario
inline constexpr uintlen_t n_blocks = 8;
// the CFG rows , single source of truth : { out-degree , succ0 , succ1 } .
inline constexpr std::array<std::array<uintlen_t, 3>, n_blocks> cfg_rows{
    {{1, 1, 0},
     {2, 2, 3},
     {1, 4, 0},
     {1, 4, 0},
     {1, 5, 0},
     {2, 6, 7},
     {1, 5, 0},
     {0, 0, 0}}};
// the IR : per-block event rows ( source id , var , reads , writes ) .
using event_t = std::tuple<uintlen_t, uintlen_t, bool, bool>;
//   sources : 0:x@b0 1:x@b2 2:x@b3 3:y@b6 4:z@b0 5:t@b2
//             10:x-read@b7 11:y-read@b7 12:z-read@b4 13:t-read@b6
inline const std::array<std::vector<event_t>, n_blocks> events{
    std::vector<event_t>{{0, 0, 0, 1}, {4, 2, 0, 1}},  // 0 entry : x=.. ; z=..
    std::vector<event_t>{},                            // 1 branch
    std::vector<event_t>{{1, 0, 0, 1}, {5, 3, 0, 1}},  // 2 then : x=.. ; t=..
    std::vector<event_t>{{2, 0, 0, 1}},                // 3 else : x=..
    std::vector<event_t>{{12, 2, 1, 0}},               // 4 join : read z
    std::vector<event_t>{},                            // 5 loop header
    std::vector<event_t>{{3, 1, 0, 1}, {13, 3, 1, 0}}, // 6 body : y=.. ; read t
    std::vector<event_t>{{10, 0, 1, 0}, {11, 1, 1, 0}}}; // 7 exit : read x,y
inline constexpr uintlen_t var_x = 0, var_y = 1, var_z = 2, var_t = 3;
inline constexpr uintlen_t var_count = 4;

// ------------------------------------------------- HAND DERIVATION ( paper )
//  dom sets : 0{0} 1{0,1} 2{0,1,2} 3{0,1,3} 4{0,1,4} 5{0,1,4,5} 6{+6} 7{+7}
//  idoms    : [0 0 1 1 1 4 5 5]
//  DF       : 2:{4} 3:{4} 5:{5} 6:{5}   ( all other rows empty )
//  IDF(x:{0,2,3}) = {4}   IDF(y:{6}) = {5}   IDF(z:{0}) = {}
//  IDF(t:{2}) = {4} ;  IDF(t defs u unpack{5}) = {4,5}  ( = IDF(D u U) u U )
//  inverse-DF rows : row 4 = {2,3} ( the join's arg feeders ) , row 5 = {5,6}

// ------------------------------------------------ the naive bitset oracle
struct oracle_t {
  bool pred[n_blocks][n_blocks]{}; // pred[y][p] : edge p -> y
  unsigned dom[n_blocks]{};
  unsigned df[n_blocks]{};
  uintlen_t idom[n_blocks]{};

  oracle_t() noexcept {
    for (uintlen_t b = 0; b < n_blocks; ++b)
      for (uintlen_t i = 0; i < cfg_rows[b][0]; ++i)
        pred[cfg_rows[b][i + 1]][b] = true;
    for (uintlen_t v = 0; v < n_blocks; ++v)
      dom[v] = (v == 0) ? 1u : 0xFFu;
    for (bool go = true; go;) { // dom(v) = {v} u INTERSECTION dom(preds(v))
      go = false;
      for (uintlen_t v = 1; v < n_blocks; ++v) {
        unsigned d = 0xFFu;
        for (uintlen_t p = 0; p < n_blocks; ++p)
          if (pred[v][p])
            d &= dom[p];
        d |= (1u << v);
        if (d != dom[v]) {
          dom[v] = d;
          go = true;
        }
      }
    }
    for (uintlen_t v = 0; v < n_blocks; ++v) { // closest strict dominator
      uintlen_t best = v, cnt = 0;
      for (uintlen_t d = 0; d < n_blocks; ++d) {
        if (d == v || !((dom[v] >> d) & 1u))
          continue;
        uintlen_t c = uintlen_t(__builtin_popcount(dom[d]));
        if (c >= cnt)
          cnt = c, best = d;
      }
      idom[v] = best;
    }
    // DF(x) = { y : x dominates a pred of y but not strictly y }
    for (uintlen_t x = 0; x < n_blocks; ++x)
      for (uintlen_t y = 0; y < n_blocks; ++y)
        for (uintlen_t p = 0; p < n_blocks; ++p)
          if (pred[y][p] && ((dom[p] >> x) & 1u) &&
              (x == y || !((dom[y] >> x) & 1u))) {
            df[x] |= (1u << y);
            break;
          }
  }
  // naive worklist : defs walk-only , unpacks walk+emit , frontier hits emit .
  void idf(const uintlen_t *defs, uintlen_t dn, const uintlen_t *un,
           uintlen_t un_n, uintlen_t *out, uintlen_t &out_n) const noexcept {
    bool in[n_blocks]{}, emit[n_blocks]{};
    uintlen_t q[n_blocks]{}, qh = 0, qt = 0;
    auto enq = [&](uintlen_t v) noexcept {
      if (!in[v]) {
        in[v] = true, q[qt++] = v;
      }
    };
    for (uintlen_t i = 0; i < dn; ++i)
      enq(defs[i]);
    for (uintlen_t i = 0; i < un_n; ++i) {
      enq(un[i]), emit[un[i]] = true;
    }
    while (qh < qt) {
      const uintlen_t x = q[qh++];
      for (uintlen_t y = 0; y < n_blocks; ++y)
        if ((df[x] >> y) & 1u) {
          emit[y] = true, enq(y);
        }
    }
    for (out_n = 0, qh = 0; qh < n_blocks; ++qh)
      if (emit[qh])
        out[out_n++] = qh; // qh recycled as the node index
  }
};

// ------------------------------------------------------------ check helpers
struct checker_t {
  uintlen_t fails{}, n{};
  void operator()(bool ok, const char *what) noexcept {
    std::printf("[%s] check %2u : %s\n", ok ? "PASS" : "FAIL", unsigned(++n),
                what);
    fails += uintlen_t(!ok);
  }
};
// exact-order row compare ( pass a NAMED forest , never a temporary )
inline bool row_is(const auto &forest, uintlen_t node,
                   std::initializer_list<uintlen_t> want) noexcept {
  auto row = forest.range()[node];
  if (row.size() != want.size())
    return false;
  for (uintlen_t i = 0; uintlen_t v : row) // index rides the loop header
    if (v != want.begin()[i++])
      return false;
  return true;
}
inline bool vec_is(const auto &got,
                   std::initializer_list<uintlen_t> want) noexcept {
  if (got.size() != want.size())
    return false;
  uintlen_t i{};
  for (uintlen_t v : got)
    if (v != want.begin()[i++])
      return false;
  return true;
}

// ------------------------------------------------------------- the driver
inline int run_phis() noexcept {
  checker_t ck{};
  const oracle_t orc{};

  // 1 -- build the CSR ( rows = per-block successors )
  std::vector<std::vector<uintlen_t>> succ_rows;
  for (const auto &r : cfg_rows)
    succ_rows.emplace_back(r.begin() + 1, r.begin() + 1 + intlen_t(r[0]));
  const traversal_result_t<> succ = make_basic_forest(succ_rows);
  const traversal_result_t<> preds = succ.make_inv();
  ck(succ.is_graph() && succ.node_count() == 8 && succ.edge_count() == 9,
     "succ CSR: is_graph, 8 blocks, 9 edges");
  ck(row_is(preds, 0, {}) && row_is(preds, 1, {0}) && row_is(preds, 2, {1}) &&
         row_is(preds, 3, {1}) && row_is(preds, 4, {2, 3}) &&
         row_is(preds, 5, {4, 6}) && row_is(preds, 6, {5}) &&
         row_is(preds, 7, {5}),
     "pred CSR rows == hand table ( join 4 fed by 2,3 ; header 5 fed by 4,6 )");

  // 2 -- dominators ( library vs hand vs oracle )
  const std::vector<uintlen_t> idoms =
      calculate_dominators_from_entry<version_t{}>(0, succ, preds);
  ck(vec_is(idoms, {0, 0, 1, 1, 1, 4, 5, 5}),
     "library idoms == hand [0 0 1 1 1 4 5 5] ( the join 's idom is the branch "
     ")");
  {
    bool ok = true;
    const uintlen_t hand[8]{0, 0, 1, 1, 1, 4, 5, 5};
    for (uintlen_t b = 0; b < 8; ++b)
      ok = ok && orc.idom[b] == hand[b];
    ck(ok, "oracle ( naive bitset dataflow ) idoms == hand idoms");
  }

  // 3 -- the dominance frontier family ( idf.hpp )
  const traversal_result_t<> df =
      calculate_dominance_frontiers_given_dominators<version_t{}>(idoms, preds);
  ck(row_is(df, 0, {}) && row_is(df, 1, {}) && row_is(df, 2, {4}) &&
         row_is(df, 3, {4}) && row_is(df, 4, {}) && row_is(df, 5, {5}) &&
         row_is(df, 6, {5}) && row_is(df, 7, {}),
     "library DF table == hand : DF(2)={4} DF(3)={4} DF(5)={5} DF(6)={5}");
  {
    bool ok = true;
    for (uintlen_t b = 0; b < 8; ++b) {
      uintlen_t want[8]{}, wn{};
      for (uintlen_t v = 0; v < 8; ++v)
        if ((orc.df[b] >> v) & 1u)
          want[wn++] = v;
      auto row = df.range()[b];
      ok = ok && row.size() == wn;
      uintlen_t i{};
      for (uintlen_t v : row)
        ok = ok && (i < wn) && (v == want[i++]);
    }
    ck(ok, "oracle DF ( brute definition ) == library DF , block by block");
  }
  const traversal_result_t<> idf =
      calculate_inverse_dominance_frontiers_given_dominators<version_t{}>(
          idoms, preds);
  ck(row_is(idf, 4, {3, 2}),
     "inverse-DF row 4 == [3,2] : the join 's arg feeders ( LIFO pop order )");
  ck(row_is(idf, 5, {5, 6}),
     "inverse-DF row 5 == [5,6] : the header fed by itself and the body");

  // 4 -- iterated DF , the vector face ( the phi set of each variable )
  const std::vector<uintlen_t> defs_x{0, 2, 3}, defs_y{6}, defs_z{0}, defs_t{2},
      unpack_t{5}, no_rows{};
  const auto idf_of = [&](const std::vector<uintlen_t> &d,
                          const std::vector<uintlen_t> &u) noexcept {
    return calculate_iterated_dominance_frontiers_given_dominance_frontiers<
        version_t{}>(df, d, std::span<const uintlen_t>{u});
  };
  ck(vec_is(idf_of(defs_x, no_rows), {4}),
     "IDF(x:{0,2,3}) == {4} : x gets ONE phi , at the join");
  ck(vec_is(idf_of(defs_y, no_rows), {5}),
     "IDF(y:{6}) == {5} : loop-local y gets a phi at the header");
  ck(vec_is(idf_of(defs_z, no_rows), {}),
     "IDF(z:{0}) == {} : an entry-only var needs no phi");
  ck(vec_is(idf_of(defs_t, no_rows), {4}),
     "IDF(t:{2}) == {4} : then-only t merges at the join");
  ck(vec_is(idf_of(defs_t, unpack_t), {4, 5}),
     "IDF(t defs u unpack{5}) == {4,5} : the forced-phi site joins the set");
  {
    bool ok = true;
    auto run = [&](const std::vector<uintlen_t> &d,
                   const std::vector<uintlen_t> &u,
                   std::initializer_list<uintlen_t> want) noexcept {
      uintlen_t out[8]{}, wn{};
      orc.idf(d.data(), uintlen_t(d.size()), u.data(), uintlen_t(u.size()), out,
              wn);
      ok = ok && wn == want.size();
      uintlen_t i{};
      for (uintlen_t w : want)
        ok = ok && (i < wn) && (out[i++] == w);
    };
    run(defs_x, no_rows, {4}), run(defs_y, no_rows, {5});
    run(defs_z, no_rows, {}), run(defs_t, no_rows, {4});
    run(defs_t, unpack_t, {4, 5});
    ck(ok, "oracle worklist IDF == library vector face , all five cases");
  }

  // 5 -- def/read blocks straight from the event rows ( ssa.hpp faces )
  const traversal_result_t<> writes = calculate_write_blocks_of_var(4, events);
  const traversal_result_t<> reads = calculate_read_blocks_of_var(4, events);
  const traversal_result_t<> rw =
      calculate_read_or_write_blocks_of_var(4, events);
  ck(row_is(writes, var_x, {0, 2, 3}) && row_is(writes, var_y, {6}) &&
         row_is(writes, var_z, {0}) && row_is(writes, var_t, {2}),
     "write blocks from events == x{0,2,3} y{6} z{0} t{2}");
  ck(row_is(reads, var_x, {7}) && row_is(reads, var_y, {7}) &&
         row_is(reads, var_z, {4}) && row_is(reads, var_t, {6}),
     "read blocks from events == x{7} y{7} z{4} t{6}");
  ck(row_is(rw, var_x, {0, 2, 3, 7}) && row_is(rw, var_y, {6, 7}) &&
         row_is(rw, var_z, {0, 4}) && row_is(rw, var_t, {2, 6}),
     "read-or-write blocks == the union rows");

  // 6 -- phi placement , the plain ( edgeless-unpack ) seat
  const auto edgeless = make_edgeless_view_of(writes);
  const traversal_result_t<> phis =
      calculate_blocks_of_phis<version_t{}>(df, writes, edgeless);
  ck(row_is(phis, var_x, {4}),
     "phi(x) == {4} ( the classic iterated-DF seat )");
  ck(row_is(phis, var_y, {5}), "phi(y) == {5}");
  ck(row_is(phis, var_z, {}), "phi(z) == {}");
  ck(row_is(phis, var_t, {4}), "phi(t) == {4} ( no unpack yet )");

  // 7 -- the unpack seat : the forced-phi face
  const traversal_result_t<> unpack =
      make_basic_forest(std::vector<std::vector<uintlen_t>>{{}, {}, {}, {5}});
  const traversal_result_t<> phis_u =
      calculate_blocks_of_phis<version_t{}>(df, writes, unpack);
  ck(row_is(phis_u, var_t, {5, 4}), "phi(t)+unpack row == [5,4] : DISCOVERY "
                                    "order ( unpack first ) , not sorted");
  ck(row_is(phis_u, var_x, {4}) && row_is(phis_u, var_y, {5}) &&
         row_is(phis_u, var_z, {}),
     "phi(x/y/z) rows unchanged by the unpack seat");
  {
    bool rows_ok = true; // x [4] , y [5] , z [] , t SORTED [4,5]
    uintlen_t total = for_each_phi_blocks_of_var<version_t{}>(
        df, writes, unpack,
        [&](uintlen_t v, std::span<uintlen_t> row) noexcept {
          rows_ok =
              rows_ok &&
              ((v == var_x && row.size() == 1 && row[0] == 4) ||
               (v == var_y && row.size() == 1 && row[0] == 5) ||
               (v == var_z && row.empty()) ||
               (v == var_t && row.size() == 2 && row[0] == 4 && row[1] == 5));
        });
    ck(rows_ok && total == 4,
       "for_each_phi_blocks_of_var : rows x{4} y{5} z{} t{4,5} -- t 's span "
       "is the SORTED row -- total pairs 4");
  }
  {
    std::vector<uintlen_t> stream{};
    const uintlen_t total = for_each_phi_block_of_var<version_t{}>(
        df, writes, unpack,
        [&](uintlen_t, uintlen_t b) noexcept { stream.push_back(b); });
    ck(total == 4 && vec_is(stream, {4, 5, 5, 4}),
       "for_each_phi_block_of_var flat stream == 4,5,5,4 ( var-major , "
       "unpack-first discovery )");
  }

  // 8 -- the per-block phi view ( join + loop header )
  const traversal_result_t<> pob =
      calculate_phis_of_block<version_t{}>(df, writes, edgeless);
  const traversal_result_t<> pob_u =
      calculate_phis_of_block<version_t{}>(df, writes, unpack);
  ck(row_is(pob, 4, {var_x, var_t}), "phis_of_block(join 4) == {x,t}");
  ck(row_is(pob, 5, {var_y}), "phis_of_block(header 5) == {y}");
  ck(row_is(pob, 0, {}) && row_is(pob, 1, {}) && row_is(pob, 2, {}) &&
         row_is(pob, 3, {}) && row_is(pob, 6, {}) && row_is(pob, 7, {}),
     "no other block holds a phi ( plain seat )");
  ck(row_is(pob_u, 4, {var_x, var_t}) && row_is(pob_u, 5, {var_y, var_t}) &&
         row_is(pob_u, 0, {}) && row_is(pob_u, 7, {}),
     "with unpack : join holds {x,t} , header holds {y,t}");

  // 9 -- the SCC-condensed twins ( " condensed " hand-checked )
  const scc_analysis_t<> scca =
      calculate_strongly_connected_components_canon_analysis<version_t{}>(df);
  {
    bool ok = scca.sccs.node_count() == 8 && scca.dag_of_sccs.edge_count() == 3;
    uintlen_t cyclic{};
    for (uintlen_t c = 0; c < scca.sccs.node_count(); ++c)
      cyclic += uintlen_t(scca.scc_has_cycle[c]);
    for (uintlen_t b = 0; b < 8; ++b) {
      auto row = scca.sccs.range()[scca.scc_indices_of_node[b]];
      ok = ok && row.size() == 1 && *row.begin() == b;
    }
    ok = ok && cyclic == 1 && scca.scc_has_cycle[scca.scc_indices_of_node[5]];
    ck(ok, "DF-forest condensation : 8 singleton comps , only node 5 's cyclic "
           "( the DF(5)={5} self-loop ) , 3 dag edges");
  }
  const traversal_result_t<> phis_c =
      calculate_blocks_of_phis_scc_condensed<version_t{}>(df, writes, edgeless);
  const traversal_result_t<> phis_cu =
      calculate_blocks_of_phis_scc_condensed<version_t{}>(df, writes, unpack);
  const traversal_result_t<> pob_cu =
      calculate_phis_of_block_scc_condensed<version_t{}>(df, writes, unpack);
  ck(phis_c.edges == phis.edges && phis_c.nodes_index == phis.nodes_index &&
         phis_cu.edges == phis_u.edges &&
         phis_cu.nodes_index == phis_u.nodes_index &&
         pob_cu.edges == pob_u.edges && pob_cu.nodes_index == pob_u.nodes_index,
     "the condensed twins == the plain faces , byte for byte ( both seats )");
  ck(row_is(phis_cu, var_t, {5, 4}),
     "condensed t row == [5,4] : the cyclic comp(5) emits first ( the cycle "
     "rule ) , comp(4) via the relaxed dag edge second");

  // 10 -- the trivial-phi pick ( ssa.hpp )
  {
    const std::array<uintlen_t, 2> join_t{5, uintlen_t(-1)}, join_x{1, 2},
        loop_t{8, 8},
        self_feed{11, 10}; // undef-arm ; conflict ; same-both ; self
    ck(calculate_trivial_phi_picked(join_t, 8) == 5,
       "trivial pick : t 's join phi {5,undef} -> 5 ( none_v ignored )");
    ck(calculate_trivial_phi_picked(join_x, 6) == uintlen_t(-1),
       "trivial pick : x 's join phi {1,2} -> none ( conflict , phi stays )");
    ck(calculate_trivial_phi_picked(loop_t, 9) == 8,
       "trivial pick : t 's loop phi {8,8} -> 8 ( same from both sides )");
    ck(calculate_trivial_phi_picked(self_feed, 10) == 11,
       "trivial pick : {11,dst} -> 11 ( dst ignored )");
  }

  // 11 -- the edge-class grouping face ( class 1 = the arm re-defines t )
  {
    std::array<bool, n_blocks> arm_defs_t{};
    for (uintlen_t b : writes.range()[var_t])
      arm_defs_t[b] = true;
    const auto grouped = make_edge_class_grouped_forest<version_t{}>(
        succ,
        [&](edge_id_t<version_t{}> e) noexcept -> uintlen_t {
          return arm_defs_t[e.to] ? 1u : 0u;
        },
        2);
    ck(row_is(grouped.result, 0, {1}) && row_is(grouped.result, 1, {3, 2}) &&
           row_is(grouped.result, 2, {4}) && row_is(grouped.result, 3, {4}) &&
           row_is(grouped.result, 4, {5}) &&
           row_is(grouped.result, 5, {6, 7}) &&
           row_is(grouped.result, 6, {5}) && row_is(grouped.result, 7, {}),
       "regrouped rows : block 1 's two arms SWAP to [3,2] ( class 0 first )");
    const std::vector<uintlen_t> want_o2n{0, 2, 1, 3, 4, 5, 6, 7, 8};
    ck(grouped.old_edge_to_new == want_o2n,
       "old_edge_to_new == [0,2,1,3,4,5,6,7,8] ( only the 1->2 arm moves )");
    const std::vector<uintlen_t> want_starts{0, 1, 1, 2, 3, 4, 4, 5,
                                             5, 6, 6, 8, 8, 9, 9, 9};
    ck(grouped.class_start == want_starts,
       "class_start grid == the 16 pinned ( block , class ) begins");
    const std::vector<uintlen_t> want_nodes{0, 1, 3, 4, 5, 6, 8, 9};
    ck(grouped.result.nodes_index == want_nodes,
       "grouped result nodes_index == [0,1,3,4,5,6,8,9]");
    ck(grouped.class_of_slot(1) == 0 && grouped.class_of_slot(2) == 1 &&
           grouped.class_of_slot(1, 1) == 0 && grouped.class_of_slot(2, 1) == 1,
       "class_of_slot : block 1 's plain arm class 0 , t-defining arm class 1 "
       "( both forms )");
    ck(grouped.slot_in_class(2, 1) == 0 && grouped.slot_in_class(1, 0) == 0 &&
           grouped.class_of_slot(0) == 0 && grouped.class_of_slot(8) == 0,
       "slot_in_class ranks within its class ; every other edge is class 0");
  }

  // 12 -- the ONE-buffer arena discipline of the idf.hpp kernels
  {
    std::vector<uintlen_t> buf(df.node_count(), 0); // exactly n , all zero
    const uintlen_t cnt =
        calculate_iterated_dominance_frontiers_given_dominance_frontiers<
            version_t{}>(buf, df, std::span<const uintlen_t>{defs_t},
                         std::span<const uintlen_t>{unpack_t});
    bool ok = cnt == 2 && buf[0] == 4 && buf[1] == 5;
    for (uintlen_t i = 2; i < uintlen_t(buf.size()); ++i)
      ok = ok && !buf[i];
    ck(ok, "in-place kernel : t 's answer compacts SORTED into the buf prefix "
           "[4,5] , tail stays zero");
    std::ranges::fill(buf, uintlen_t());
    bool clean = true;
    const std::array<const std::vector<uintlen_t> *, var_count> dvs{
        &defs_x, &defs_y, &defs_z, &defs_t};
    for (uintlen_t v = 0; v < var_count; ++v) {
      const std::vector<uintlen_t> up = (v == var_t) ? unpack_t : no_rows;
      std::vector<uintlen_t> got{};
      calculate_iterated_dominance_frontiers_given_dominance_frontiers_callbacked<
          version_t{}>(
          buf, df, std::span<const uintlen_t>{*dvs[v]},
          std::span<const uintlen_t>{up},
          [&](uintlen_t b, uintlen_t) noexcept { got.push_back(b); });
      for (uintlen_t w : buf)
        clean = clean && !w;
      clean = clean && ((v == var_x && vec_is(got, {4})) ||
                        (v == var_y && vec_is(got, {5})) ||
                        (v == var_z && vec_is(got, {})) ||
                        (v == var_t && vec_is(got, {5, 4})));
    }
    ck(clean, "callbacked kernel : ONE buffer reused row after row , "
              "self-cleaned to zero every time");
  }

  // 13 -- the post-dominance frontier twin ( the control-dependence table )
  const std::vector<uintlen_t> ipdoms =
      calculate_post_dominators_from_exit<version_t{}>(7, succ, preds);
  ck(vec_is(ipdoms, {1, 4, 4, 4, 5, 7, 5, 7}),
     "post-dominators from exit 7 == [1,4,4,4,5,7,5,7]");
  {
    const traversal_result_t<> pdf =
        calculate_post_dominance_frontiers_given_post_dominators<version_t{}>(
            ipdoms, succ);
    ck(row_is(pdf, 0, {}) && row_is(pdf, 1, {}) && row_is(pdf, 2, {1}) &&
           row_is(pdf, 3, {1}) && row_is(pdf, 4, {}) && row_is(pdf, 5, {5}) &&
           row_is(pdf, 6, {5}) && row_is(pdf, 7, {}),
       "post-DF : then/else depend on the branch ( row 2,3 -> {1} ) ; "
       "body/header on the header ( rows 5,6 -> {5} )");
  }

  std::printf("%s\n",
              ck.fails == 0 ? "RESULT: ALL CHECKS PASSED" : "RESULT: FAILED");
  return int(ck.fails); // 0 iff every pinned fact passed
}
} // namespace phis_demo
using phis_demo::run_phis;

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_usage_phis(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return run_phis();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GRAPH_USERS_USAGE_PHIS_FILE_
