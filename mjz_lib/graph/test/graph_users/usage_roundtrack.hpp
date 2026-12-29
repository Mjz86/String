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
#ifndef MJZ_GRAPH_USERS_USAGE_ROUNDTRACK_FILE_
#define MJZ_GRAPH_USERS_USAGE_ROUNDTRACK_FILE_

/* UX-study file ( task "roundtrack" ) : kart-track telemetry as a CFG --
   each lap a natural loop , the analysis wants the canonical shape of
   each lap ( the loop header , the header 's predecessors , the
   canonical test-first form of the body , the exits ) -- written by a
   FIRST-TIME user of the library ( no session context , only
   QUICKSTART.md + the ALGO.md opt/shape catalog + opt/shape.hpp + the
   mailroute sibling ) . Plain user code on purpose -- no macros , no
   main() .

   THE CIRCUIT ( hand-drawn FIRST , before any library call ) :

     node  name                         row ( the arcs out of it )
     0     GRID ( formation straight )  { 1 }
     1     START LINE  <- L1 header     { 2 , 5 }   ( the final-lap test )
     2     T1 HAIRPIN                    { 3 , 6 }   ( racing line | the
                                                    chicane shortcut )
     3     T2 ESSES                     { 4 }
     4     T3 LONG RIGHT <- L1 latch    { 1 }       ( back over the line )
     5     PIT LANE                     { 0 }       ( pit exit -> next
                                                    stint , merges to GRID )
     6     CHICANE     <- L2 header     { 7 , 5 }   ( attack | bail out )
     7     KERB RUN    <- L2 latch      { 6 , 3 }   ( re-attack | rejoin
                                                    the lap at T2 )

     flat row-major arc ids ( hand-counted , the CSR discipline ) :
        e0 0->1 | e1 1->2 , e2 1->5 | e3 2->3 , e4 2->6 | e5 3->4 |
        e6 4->1 | e7 5->0 | e8 6->7 , e9 6->5 | e10 7->6 , e11 7->3

   HAND-DERIVED NATURAL LOOPS ( the pred-walk from the latch , stopping
   at the header -- my own paper derivation ) :
     L1 THE LAP     : back edge e6 ( 4->1 ) . preds of 4 = {3} , of 3 =
                      {2,7} , of 7 = {6} , of 6 = {2,7} -- the walk closes
                      on {1,2,3,4,6,7} : THE CHICANE SITS INSIDE THE LAP
                      ( a nested loop ) . The masks fed to the kernels are
                      exactly these derivations .
     L2 THE CHICANE : back edge e10 ( 7->6 ) . preds of 7 = {6} = the
                      header -- the walk closes on {6,7} exactly .
     ( a THIRD outer cycle exists : e7 ( 5->0 ) closes the whole stint ,
       grid -> laps -> pit -> grid over all 8 nodes . Noted , not pinned :
       only the two lap loops are the scenario 's ask . )

   HAND-DERIVED EXPECTATIONS ( written BEFORE any library call ran -- the
   pins below quote these derivations ) :

     L1 header = 1 ( the start line ) :
       header preds ( which nodes feed the start line ) : pre == 0
         ( GRID , from outside the lap -- the launch straight ) ,
         latch == 4 ( T3 , from inside -- the corner that crosses the
         line ) , n_in == 1 , n_out == 1 .
       the shape verdict ( the loop form ladder / the canonical
         test-first form ) : ok == true -- pre 0 -> header 1 , unique
         latch 4 , the start-line branch two-armed : body == 2 ( T1 ,
         the arm that STAYS in the lap ) , X == 5 ( the PIT LANE , the
         arm that LEAVES ) .
       the exits ( my own row-table enumeration : u in the loop , v out )
         : e2 ( 1->5 , the primary -- the final-lap pit entry ) and e9
         ( 6->5 , the chicane bail-out ) -- TWO exit arcs , both into
         the pit lane . Minus the primary ( skipped by its own flat id ) :
         exactly { e9 } .

     L2 header = 6 ( the chicane ) :
       header preds : pre == 2 ( T1 -- the corner that feeds the chicane
         entry ) , latch == 7 ( the kerb run ) , n_in == 1 , n_out == 1 .
       shape verdict : ok == true -- canonical test-first too : body == 7
         ( the kerb run , stays ) , X == 5 ( the pit lane , leaves ) .
       the exits : e9 ( 6->5 , the primary -- the bail-out ) and e11
         ( 7->3 , the rejoin at T2 ) -- the chicane loop has TWO exits
         BY DESIGN . Minus the primary : exactly { e11 } .

     THE OVERRUN degeneracy ( a third , tiny CFG ) : rows { {1,1} , {} } ,
       mask {0} -- both valid slots of row 0 land on the ONE outside
       target 1 ( both arms out the same door -- the banner 's
       degeneracy rule ) : for_each_exit_edge must answer FALSE with
       NOTHING recorded .

   THE ORACLE : my own row table -- the exits are enumerated by my own
   scan ( I know them because I wrote them ) , the preds by my own scan ,
   the masks by my own pred-walk above . No library answer is trusted
   until it agrees with these .

   First-timer trail notes ( kept where they were hit ) :
     * QUICKSTART 's page-one preamble ( mjz + graph_ns ) is NOT enough
       for this family : the shape kernels live one namespace deeper ,
       mjz::graph_ns::opt_ns . QUICKSTART does say so in the fine print
       ( the combinatorics-family note ) , so I added the using-directive
       up front and dodged the mailroute-style 'not declared' error .
     * ALGO.md 's re-face note for for_each_exit_edge spells the callback
       " on_exit_edge(from, edge, to) " -- THREE arguments . The header 's
       real face is ONE argument , the edge_id_t triple { index , from ,
       to } ( nothing is lost , but the catalog text is stale ) . My
       probe , following ALGO.md first , failed with :
         error: no matching function for call to 'for_each_exit_edge(...)'
         note:  constraints not satisfied
         note:  the required expression 'on_exit_edge((+ edge_id))' is
         invalid
     * the pred ROW is MY job : the kernels want " the header 's pred
       row " but nothing in this family builds one -- the hand-off is
       QUICKSTART #1 's make_inv() ( the transpose 's row of the header
       IS the pred row , in increasing pred order , verified below ) .
       ALGO.md never says where a pred row comes from .
     * none_v ( the skip-nothing / no-forbid sentinel ) lives in opt_ns
       too -- it arrives with the opt_ns using-directive or not at all .
     * callbacks must be noexcept ( QUICKSTART warned ; true here too ) .
*/

#include "../../opt/shape.hpp" // the natural-loop shape family
// ( transitively also the whole CSR face ; std::vector/std::string/
// std::printf all ride along unasked -- worked , but I did not write it . )

namespace roundtrack_usage {

namespace g = ::mjz::graph_ns;
using namespace mjz::graph_ns::opt_ns; // see the trail note: one deeper
using mjz::uintlen_t;                  // the scalar lives in PARENT ns mjz

/* ---- my own oracle over MY row table ( no library call ) --------------
   the exits I know because I wrote them : every (u,v) with u in the loop
   and v outside it , listed by MY OWN flat row-major count ( the sizes of
   all rows before u + the slot ) -- the same id discipline the CSR
   builder states . */
inline std::vector<uintlen_t>
my_exit_ids(const std::vector<std::vector<uintlen_t>> &rows,
            const std::vector<char> &in_loop) {
  std::vector<uintlen_t> r{};
  uintlen_t flat = 0;
  for (uintlen_t u = 0; u < rows.size(); ++u)
    for (uintlen_t v : rows[u]) {
      if (in_loop[u] && !(v < in_loop.size() && in_loop[v]))
        r.push_back(flat);
      ++flat;
    }
  return r;
}

// my own pred scan : the nodes that point at target , increasing u order
inline std::vector<uintlen_t>
my_pred_ids(const std::vector<std::vector<uintlen_t>> &rows, uintlen_t target) {
  std::vector<uintlen_t> r{};
  for (uintlen_t u = 0; u < rows.size(); ++u)
    for (uintlen_t v : rows[u])
      if (v == target)
        r.push_back(u);
  return r;
}

// "[2 9]" -- an id list , for the printed demo
inline std::string ids_str(const std::vector<uintlen_t> &ids) {
  std::string s{"["};
  for (uintlen_t i = 0; i < ids.size(); ++i) {
    if (i)
      s += ' ';
    s += std::to_string(ids[i]);
  }
  return s + "]";
}

// the circuit vocabulary ( the printed table )
inline const char *const node_names[8] = {"GRID",
                                          "START LINE(L1 hdr)",
                                          "T1 HAIRPIN",
                                          "T2 ESSES",
                                          "T3 LONG RIGHT(L1 lat)",
                                          "PIT LANE",
                                          "CHICANE(L2 hdr)",
                                          "KERB RUN(L2 lat)"};

inline int run_roundtrack() {
  int failures = 0;
  const auto pin = [&failures](bool ok, const std::string &fact) {
    std::printf("  [%s] %s\n", ok ? "PASS" : "FAIL", fact.c_str());
    if (!ok)
      ++failures;
  };

  std::printf("=== roundtrack: kart-circuit laps as natural loops (first-time "
              "user of mjz::graph_ns) ===\n");

  /* ---- the circuit CFG ( 8 nodes , 12 arcs ) ------------------------ */
  const std::vector<std::vector<uintlen_t>> rows{
      {1},     // 0 GRID          -> the start line
      {2, 5},  // 1 START LINE   -> T1 ( stays in the lap ) | PIT LANE
      {3, 6},  // 2 T1 HAIRPIN   -> T2 | the CHICANE shortcut
      {4},     // 3 T2 ESSES     -> T3
      {1},     // 4 T3 LONG RIGHT-> back over the line ( the L1 latch )
      {0},     // 5 PIT LANE     -> the pit exit merges to the grid
      {7, 5},  // 6 CHICANE      -> KERB RUN ( attack ) | PIT ( bail out )
      {6, 3}}; // 7 KERB RUN     -> re-attack | rejoin the lap at T2
  const g::traversal_result_t<> track = g::make_basic_forest(rows);

  // the printed circuit : MY rows , MY flat ids ( my own count )
  {
    uintlen_t flat = 0;
    std::printf("--- the circuit CFG: 8 blocks, 12 arcs (my own rows, my own "
                "flat ids) ---\n");
    for (uintlen_t u = 0; u < rows.size(); ++u) {
      std::string s = "    ";
      s += std::to_string(u) + ' ' + node_names[u] + "  -> ";
      for (uintlen_t v : rows[u])
        s += "e" + std::to_string(flat++) + ":" + std::to_string(u) + "->" +
             std::to_string(v) + ' ';
      std::printf("%s\n", s.c_str());
    }
  }

  pin(track.node_count() == 8 && track.edge_count() == 12 && track.is_graph(),
      "R0 build: 8 telemetry blocks, 12 arcs, is_graph() (rows copied "
      "verbatim, no junk to detonate)");

  // the flat arc table vs MY hand-counted table ( e0..e11 above )
  {
    const std::vector<std::pair<uintlen_t, uintlen_t>> hand_table{
        {0, 1}, {1, 2}, {1, 5}, {2, 3}, {2, 6}, {3, 4},
        {4, 1}, {5, 0}, {6, 7}, {6, 5}, {7, 6}, {7, 3}};
    bool table_ok = track.edge_count() == hand_table.size();
    for (uintlen_t e = 0; table_ok && e < hand_table.size(); ++e)
      table_ok = track.get_edge_from(e) == hand_table[e].first &&
                 track.get_edge_to(e) == hand_table[e].second;
    pin(table_ok,
        "R1 flat arc ids == hand table e0..e11 (row-major: 0->1, 1->2, 1->5, "
        "2->3, 2->6, 3->4, 4->1, 5->0, 6->7, 6->5, 7->6, 7->3)");
  }

  // the transpose : the pred rows ( named forest , named views -- the
  // QUICKSTART 's lazy-view warning , obeyed )
  const g::traversal_result_t<> inv = track.make_inv();
  const auto inv_row1_view = inv.get_row_of(1); // preds of the start line
  const auto inv_row6_view = inv.get_row_of(6); // preds of the chicane
  const std::vector<uintlen_t> inv_row1{inv_row1_view.begin(),
                                        inv_row1_view.end()};
  const std::vector<uintlen_t> inv_row6{inv_row6_view.begin(),
                                        inv_row6_view.end()};
  {
    const std::vector<uintlen_t> hand_pred1{0, 4}; // my scan: GRID + T3
    const std::vector<uintlen_t> hand_pred6{2, 7}; // my scan: T1 + KERB
    pin(inv_row1 == hand_pred1 && my_pred_ids(rows, 1) == hand_pred1 &&
            inv_row6 == hand_pred6 && my_pred_ids(rows, 6) == hand_pred6,
        "R2 the transpose agrees with my own pred scan: preds of the START "
        "LINE == {0,4} (GRID + T3), preds of the CHICANE == {2,7} (T1 + KERB "
        "RUN)");
    std::printf("    pred rows (make_inv): START LINE <- %s , CHICANE <- %s\n",
                ids_str(inv_row1).c_str(), ids_str(inv_row6).c_str());
  }

  /* ---- L1 : the lap loop = {1,2,3,4,6,7} ( back edge e6 : 4->1 ) ----- */
  std::printf("--- lap L1 = {1,2,3,4,6,7} (back edge e6: T3 -> START LINE) "
              "---\n");
  const std::vector<char> in_l1{0, 1, 1, 1, 1, 0, 1, 1};
  {
    const header_preds_t hp = calculate_header_preds(inv.get_row_of(1), in_l1);
    const bool l1a_ok =
        hp.pre == 0 && hp.latch == 4 && hp.n_in == 1 && hp.n_out == 1;
    pin(l1a_ok,
        "L1a header preds: pre == 0 (GRID feeds the line from outside), "
        "latch == 4 (T3 feeds it from inside), n_in == n_out == 1");
    if (l1a_ok)
      std::printf("    the start line is fed by %s (pre) and %s (latch)\n",
                  node_names[hp.pre], node_names[hp.latch]);

    const loop_shape_t sh =
        calculate_loop_shape(inv.get_row_of(1), in_l1, /*arm0=*/2, /*arm1=*/5);
    const bool l1b_ok =
        sh.ok && sh.pre == 0 && sh.latch == 4 && sh.body == 2 && sh.X == 5;
    pin(l1b_ok,
        "L1b shape verdict: ok == true -- the lap IS canonical test-first: "
        "pre 0 -> header 1, unique latch 4, the line branch two-armed: body 2 "
        "(T1 stays) / X 5 (PIT LANE leaves)");
    if (l1b_ok)
      std::printf("    shape: pre=%s latch=%s body=%s X=%s\n",
                  node_names[sh.pre], node_names[sh.latch], node_names[sh.body],
                  node_names[sh.X]);

    // the exits minus the primary : the primary is e2 ( 1->5 ) by its OWN id
    std::vector<uintlen_t> exits{};
    const bool walk_ok = for_each_exit_edge(
        track, in_l1, /*skip_edge=*/2, none_v, none_v,
        [&](g::edge_id_t<> e) noexcept { exits.push_back(e.index); });
    const std::vector<uintlen_t> hand_l1{9};
    pin(walk_ok && exits == hand_l1 && track.get_edge_from(9) == 6 &&
            track.get_edge_to(9) == 5,
        "L1c exits minus the primary (skip e2 = 1->5, the final-lap pit "
        "entry): exactly {e9}, e9 == 6->5 (the chicane bail-out into the "
        "pits); the walk answers ok");
    std::printf("    exits minus the primary: %s (e9 = 6->5)\n",
                ids_str(exits).c_str());

    // the full exit set ( skip nothing ) vs my own enumeration
    std::vector<uintlen_t> all{};
    for_each_exit_edge(
        track, in_l1, none_v, none_v, none_v,
        [&](g::edge_id_t<> e) noexcept { all.push_back(e.index); });
    const std::vector<uintlen_t> hand_all_l1{2, 9};
    pin(all == hand_all_l1 && all == my_exit_ids(rows, in_l1) &&
            all.size() == 2,
        "L1d the full exit set (skip nothing) == {e2, e9} == MY own row-table "
        "enumeration: the lap has TWO exit arcs, both into the pit lane");
    std::printf("    all exits: %s (primary e2 = 1->5 + collected e9 = 6->5)\n",
                ids_str(all).c_str());
  }

  /* ---- L2 : the chicane loop = {6,7} ( back edge e10 : 7->6 ) -------- */
  std::printf("--- chicane L2 = {6,7} (back edge e10: KERB RUN -> CHICANE) "
              "---\n");
  const std::vector<char> in_l2{0, 0, 0, 0, 0, 0, 1, 1};
  {
    const header_preds_t hp = calculate_header_preds(inv.get_row_of(6), in_l2);
    const bool l2a_ok =
        hp.pre == 2 && hp.latch == 7 && hp.n_in == 1 && hp.n_out == 1;
    pin(l2a_ok,
        "L2a header preds: pre == 2 (T1 -- the corner that feeds the chicane "
        "entry), latch == 7 (the kerb run), n_in == n_out == 1");
    if (l2a_ok)
      std::printf("    the chicane is fed by %s (pre) and %s (latch)\n",
                  node_names[hp.pre], node_names[hp.latch]);

    const loop_shape_t sh =
        calculate_loop_shape(inv.get_row_of(6), in_l2, /*arm0=*/7, /*arm1=*/5);
    const bool l2b_ok =
        sh.ok && sh.pre == 2 && sh.latch == 7 && sh.body == 7 && sh.X == 5;
    pin(l2b_ok,
        "L2b shape verdict: ok == true -- the chicane IS canonical "
        "test-first: pre 2 -> header 6, unique latch 7, body 7 (the kerb run "
        "stays) / X 5 (the pit lane leaves)");
    if (l2b_ok)
      std::printf("    shape: pre=%s latch=%s body=%s X=%s\n",
                  node_names[sh.pre], node_names[sh.latch], node_names[sh.body],
                  node_names[sh.X]);

    // the exits minus the primary : the primary is e9 ( 6->5 ) by its OWN id
    std::vector<uintlen_t> exits{};
    const bool walk_ok = for_each_exit_edge(
        track, in_l2, /*skip_edge=*/9, none_v, none_v,
        [&](g::edge_id_t<> e) noexcept { exits.push_back(e.index); });
    const std::vector<uintlen_t> hand_l2{11};
    pin(walk_ok && exits == hand_l2 && track.get_edge_from(11) == 7 &&
            track.get_edge_to(11) == 3,
        "L2c exits minus the primary (skip e9 = 6->5, the bail-out): exactly "
        "{e11}, e11 == 7->3 (the rejoin of the lap at T2); the walk answers "
        "ok");
    std::printf("    exits minus the primary: %s (e11 = 7->3)\n",
                ids_str(exits).c_str());

    // the full exit set : the chicane 's TWO exits , by design
    std::vector<uintlen_t> all{};
    for_each_exit_edge(
        track, in_l2, none_v, none_v, none_v,
        [&](g::edge_id_t<> e) noexcept { all.push_back(e.index); });
    const std::vector<uintlen_t> hand_all_l2{9, 11};
    pin(all == hand_all_l2 && all == my_exit_ids(rows, in_l2) &&
            all.size() == 2,
        "L2d the full exit set == {e9, e11} == MY own enumeration: the "
        "chicane loop has TWO exits (the pit bail-out + the T2 rejoin)");
    std::printf("    all exits: %s (primary e9 = 6->5 + collected e11 = "
                "7->3)\n",
                ids_str(all).c_str());
  }

  /* ---- the overrun : the degeneracy verdict ------------------------- */
  std::printf("--- the overrun: the degeneracy verdict ---\n");
  const std::vector<std::vector<uintlen_t>> rows_d{{1, 1}, {}};
  const g::traversal_result_t<> overrun = g::make_basic_forest(rows_d);
  {
    pin(overrun.node_count() == 2 && overrun.edge_count() == 2 &&
            overrun.is_graph(),
        "D0 build: 2 blocks, 2 parallel arcs (both slots of row 0 -> node 1), "
        "is_graph()");

    std::vector<uintlen_t> dead{};
    const std::vector<char> in_d{1, 0};
    const bool ok = for_each_exit_edge(
        overrun, in_d, none_v, none_v, none_v,
        [&](g::edge_id_t<> e) noexcept { dead.push_back(e.index); });
    pin(!ok && dead.empty(),
        "D1 degeneracy: both valid slots on the ONE outside target -> the "
        "walk answers FALSE with NOTHING recorded (both arms out the same "
        "door: bypass threading cannot represent per-arm values)");
    std::printf("    degeneracy verdict: walk_ok=%d, edges recorded=%llu\n",
                (int)ok, (unsigned long long)dead.size());
  }

  if (failures)
    std::printf("RESULT: %d FACT(S) FAILED\n", failures);
  else
    std::printf("RESULT: ALL FACTS VERIFIED (0 failures)\n");
  return failures;
}

} // namespace roundtrack_usage

// the entry must also be visible UNQUALIFIED for a plain TU that just
// includes this header and calls run_roundtrack() ( the gate 's shape ) --
// the sibling usage files tuck their entries into namespaces , so a bare
// run_roundtrack() in main() needs this lift ( mailroute 's discovery ,
// copied on purpose ) .
using roundtrack_usage::run_roundtrack;

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_usage_roundtrack(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return run_roundtrack();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GRAPH_USERS_USAGE_ROUNDTRACK_FILE_
