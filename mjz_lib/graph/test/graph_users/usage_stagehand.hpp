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
#ifndef MJZ_GRAPH_USERS_USAGE_STAGEHAND_FILE_
#define MJZ_GRAPH_USERS_USAGE_STAGEHAND_FILE_

/* UX-study file ( task "stagehand" ) : the opera 's 5-scene night loop and
   the LICM family ( opt/hoist.hpp + opt/inv.hpp ) , written by a FIRST-TIME
   user of the library ( no session context , only QUICKSTART.md + ALGO.md +
   the two family headers + one sibling example ) . Plain user code on
   purpose -- no macros , no main() .

   THE SCENARIO. The opera runs a 5-scene loop every night ; every scene
   re-does six "prep sites" ( set-dressing steps ) whose prop inputs either
   never change between scenes ( the same props from outside the loop =
   loop-invariant args ) or are produced fresh inside the loop ( variant
   args ) . The stagehand wants the invariant ones hoisted to the stage
   door ( the preheader ) -- done ONCE before the run instead of 5 times .

   THE THEATRE TABLES ( hand-derived , written BEFORE any library call ; the
   pins quote these derivations ) :
     blocks : 0 stage door ( entry + preheader ) , 1 scene head ( header ) ,
     2 dress floor , 3 rig gallery , 4 curtain call . CFG : 0->1 , 1->{2,4} ,
     2->3 , 3->1 ( the back edge ) . scene loop = {1,2,3} , in_loop mask
     {0,1,1,1,0} , member row {2,3} ( header scanned FIRST , then the row ) .
     props ( vars ) / def block : v0 moon_backdrop@0 , v1 star_wrench@0 ,
     v2 fog_juice@2 ( inside ) , v3 spot_gel@1 ( CONST , inside ) ,
     v4 trapeze_kit@0 ( CONST ) , v5 scene_number@1 ( inside ) ,
     v6 props_crate@0 .
     prep sites ( block , site ) in scan order / prop args :
       (1,0) hang the moon backdrop   {v0}
       (1,1) check the fog juice     {v2}   VARIANT -- must NOT hoist
       (2,2) rig the star truss      {v1,v3}
       (2,3) pin the scene board     {v5}   VARIANT -- must NOT hoist
       (3,4) stage the trapeze       {v4,v6}
       (3,5) arm the pyro            {v6}   INELIGIBLE ( my policy : pyros
       only fire inside the guarded scene region ) .

   HAND-DERIVED EXPECTATIONS ( before any library call ) :
   * my arg-scan over MY OWN table : a prop is invariant iff it is a Const ,
     or its def block is outside the loop AND dominates the preheader ( only
     the stage door 0 does -- it is the entry ) -> invariant {v0,v1,v3,v4,v6} ,
     variant {v2,v5} .
   * hand dominance : 0 dominates all ; 1 dominates {1,2,3,4} ; 2 dominates
     {2,3} ; idoms == [0,0,1,2,1] .
   * expected hoisted set ( scan order , header first ) : [(1,0) , (2,2) ,
     (3,4)] ; (1,1) and (2,3) stay ( scene-local args ) , (3,5) stays (
     ineligible ) .
   * expected FIRST invariant site : (1,0) , the header 's own first site .
   * expected dup rows : only planned site (2,2) rides one -- its arg v3 is
     a Const DEFINED INSIDE the loop , so the plan duplicates it into the
     preheader ; the dup CSR is BEGIN-only ( nodes_index {0,0,1} , the
     trailing total pops back ) with edges {3} = {v3} , rows 0 and 2 empty ;
     v4 ( a Const defined OUTSIDE ) rides NO dup row .
   * the payoff : 6 sites x 5 scenes = 30 step-runs before ; 3 hoisted once
     + 3 kept per scene x 5 = 18 after ( 12 saved ) .

   First-timer trail notes ( kept where they were hit ) :
   * QUICKSTART DID warn about opt_ns this time ( the combinatorics family
     lives one namespace deeper ) -- smooth , unlike the mailroute sibling 's
     report .
   * the banners are the real manual : hoist.hpp 's banner spells the
     11-parameter face , the header-first scan , the dup-row meaning and the
     BEGIN-only CSR pack ; inv.hpp 's banner spells the same face for the
     one-site kernel .
   * the dominance intervals are CLIENT-stated : the banners say " the
     dominance intervals " but never which kernel mints them -- I had to hunt
     ( grep dom_begin ) : dom.hpp 's calculate_dominators_from_entry ->
     make_dominator_forest_given_dominators -> search.hpp 's
     calculate_dominance_intervals_given_dominators_and_forest . THREE
     kernels across two headers to feed two of the eleven seats .
   * the block->sites / site->args relations are basic_forest_t CSRs (
     make_basic_forest over vector-of-vectors ) -- but their TARGET ids live
     in different index spaces ( sites , then vars ) , so is_graph() is
     FALSE for both and MEANINGLESS here : the row face is the contract ,
     not the graphness ( a pin I nearly wrote wrong before checking ) .
*/

#include "../../dom.hpp" // calculate_dominators_from_entry (feeds the intervals)
#include "../../opt/hoist.hpp" // the LICM plan + the round driver
#include "../../opt/inv.hpp"   // the first-invariant-site kernel
#include "../../search.hpp"    // the dominance-interval convenience face

namespace stagehand_usage {

namespace g = ::mjz::graph_ns;
using namespace mjz;                   // the scalars ( uintlen_t , version_t )
using namespace mjz::graph_ns;         // the graph family ( CSR , dominators )
using namespace mjz::graph_ns::opt_ns; // the LICM kernels (+ none_v), one
                                       // deeper
using mjz::uintlen_t;

// ---- the theatre , all hand-written before any library call --------------
inline constexpr uintlen_t N_BLOCKS = 5;
inline constexpr uintlen_t N_SITES = 6;
inline constexpr uintlen_t N_PROPS = 7;
inline constexpr uintlen_t SCENES = 5;    // the 5-scene loop each night
inline constexpr uintlen_t ENTRY = 0;     // the stage door is the entry...
inline constexpr uintlen_t PREHEADER = 0; // ...and the preheader too
inline constexpr uintlen_t HEADER = 1;    // the scene head

// the CFG rows ( the blocks ' successors )
inline const std::vector<std::vector<uintlen_t>> cfg_rows{
    {1}, {2, 4}, {3}, {1}, {}};
// the props ' defining block , the const mask , the loop mask , eligibility
inline const std::vector<uintlen_t> def_block{0, 0, 2, 1, 0, 1, 0};
inline const std::vector<char> const_mask{0, 0, 0, 1, 1, 0, 0};
inline const std::vector<char> in_loop{0, 1, 1, 1, 0};
inline const std::vector<char> eligible{1, 1, 1, 1, 1, 0}; // pyro stays
// the two relations the kernels eat : block -> its sites , site -> its args
inline const std::vector<std::vector<uintlen_t>> site_rows{
    {}, {0, 1}, {2, 3}, {4, 5}, {}};
inline const std::vector<std::vector<uintlen_t>> args_rows{{0}, {2},    {1, 3},
                                                           {5}, {4, 6}, {6}};
inline const std::vector<uintlen_t> loop_member_row{2, 3}; // minus the header

inline const char *const prop_name[N_PROPS] = {
    "moon_backdrop", "star_wrench",  "fog_juice",  "spot_gel",
    "trapeze_kit",   "scene_number", "props_crate"};
inline const char *const site_name[N_SITES] = {
    "hang the moon backdrop", "check the fog juice", "rig the star truss",
    "pin the scene board",    "stage the trapeze",   "arm the pyro"};

/* ---- my own oracle : the arg-scan over MY OWN tables , no library ------
   my_dominates is the textbook definition ( d dominates s iff d == s or no
   entry->s path survives removing d ) over MY cfg rows -- the oracle the
   pins cross-check the lib against . */
inline bool my_reach_avoiding(uintlen_t from, uintlen_t to,
                              uintlen_t avoid) noexcept {
  if (from == avoid || to == avoid)
    return false;
  bool seen[N_BLOCKS] = {};
  uintlen_t stack[N_BLOCKS], top = 0;
  seen[from] = true;
  stack[top++] = from;
  while (top) {
    const uintlen_t x = stack[--top];
    if (x == to)
      return true;
    for (uintlen_t y : cfg_rows[x])
      if (y != avoid && !seen[y]) {
        seen[y] = true;
        stack[top++] = y;
      }
  }
  return false;
}
inline bool my_dominates(uintlen_t d, uintlen_t s) noexcept {
  return d == s || !my_reach_avoiding(ENTRY, s, d);
}
// a prop is invariant iff it is a Const , or its def block is outside the
// loop AND dominates the preheader ( I know both -- I wrote the table ) .
inline bool my_arg_invariant(uintlen_t v) noexcept {
  if (const_mask[v])
    return true; // a Const's value is position-independent
  const uintlen_t d = def_block[v];
  return !in_loop[d] && my_dominates(d, PREHEADER);
}
inline bool my_site_hoistable(uintlen_t s) noexcept {
  if (!eligible[s])
    return false;
  for (uintlen_t v : args_rows[s])
    if (!my_arg_invariant(v))
      return false;
  return true;
}
// the kernels ' scan discipline replayed over MY tables : header first ,
// then the member row in order .
inline std::vector<std::pair<uintlen_t, uintlen_t>> my_scan_order() {
  std::vector<std::pair<uintlen_t, uintlen_t>> order{};
  const auto scan = [&](uintlen_t B) {
    for (uintlen_t s : site_rows[B])
      order.push_back({B, s});
  };
  scan(HEADER);
  for (uintlen_t B : loop_member_row)
    scan(B);
  return order;
}
inline std::vector<std::pair<uintlen_t, uintlen_t>> my_expected_plan() {
  std::vector<std::pair<uintlen_t, uintlen_t>> plan{};
  for (const auto &bs : my_scan_order())
    if (my_site_hoistable(bs.second))
      plan.push_back(bs);
  return plan;
}

// "{moon_backdrop=inv, ...}" -- a site 's operand row with MY verdicts
inline std::string args_str(uintlen_t s) {
  std::string t{"{"};
  bool first = true;
  for (uintlen_t v : args_rows[s]) {
    if (!first)
      t += ", ";
    first = false;
    t += prop_name[v];
    t += my_arg_invariant(v) ? "=inv" : "=VAR";
  }
  return t + "}";
}
inline unsigned long long ull(uintlen_t u) noexcept {
  return static_cast<unsigned long long>(u);
}

// ------------------------------------------------------------------ the demo
inline int run_stagehand() {
  int failures = 0;
  const auto pin = [&failures](bool ok, const std::string &fact) {
    std::printf("  [%s] %s\n", ok ? "PASS" : "FAIL", fact.c_str());
    if (!ok)
      ++failures;
  };

  std::printf("=== stagehand: the opera's 5-scene loop, prep sites hoisted "
              "(first-time user of mjz::graph_ns) ===\n");
  std::printf("scene loop = blocks {1,2,3} (header 1, back edge 3->1), "
              "preheader 0 = the stage door\n");

  /* ---- A: MY oracle over MY OWN tables ( zero library calls ) -------- */
  std::printf("--- my own arg-scan over my own site table (the oracle) ---\n");
  {
    bool inv_ok = true;
    for (uintlen_t v = 0; v < N_PROPS; ++v) {
      const bool want =
          v == 0 || v == 1 || v == 3 || v == 4 || v == 6; // hand table
      inv_ok = inv_ok && my_arg_invariant(v) == want;
    }
    pin(inv_ok, "A0 my arg-scan: invariant props == {v0 moon_backdrop, v1 "
                "star_wrench, v3 spot_gel, v4 trapeze_kit, v6 props_crate}; "
                "variant == {v2 fog_juice, v5 scene_number} (defs inside)");

    const std::vector<std::pair<uintlen_t, uintlen_t>> hand_plan{
        {1, 0}, {2, 2}, {3, 4}};
    pin(my_expected_plan() == hand_plan,
        "A1 my own scan-order walk over MY tables plans exactly "
        "[(1,0),(2,2),(3,4)] (== the hand-written plan)");

    pin(!my_site_hoistable(1) && !my_site_hoistable(3) && !eligible[5] &&
            my_arg_invariant(6),
        "A2 the three that stay: (1,1) and (2,3) FAIL my arg-scan "
        "(scene-local fog_juice / scene_number), (3,5) is ineligible by MY "
        "policy while its arg is invariant -- the mask, not the data");
  }
  std::printf("--- the prep-site table, scan order (header first) ---\n");
  for (const auto &bs : my_scan_order())
    std::printf("    (%llu,%llu) %-24s args %-46s -> %s\n", ull(bs.first),
                ull(bs.second), site_name[bs.second],
                args_str(bs.second).c_str(),
                my_site_hoistable(bs.second) ? "HOIST" : "keep");

  /* ---- B: the CFG face + the dominance tables the kernels eat ------- */
  std::printf("--- the CFG and the dominance intervals (the kernels' food) "
              "---\n");
  const g::traversal_result_t<> cfg = g::make_basic_forest(cfg_rows);
  const g::traversal_result_t<> preds = cfg.make_inv();
  pin(cfg.node_count() == N_BLOCKS && cfg.edge_count() == 5 && cfg.is_graph(),
      "B0 build: 5 blocks, 5 edges (0->1, 1->{2,4}, 2->3, 3->1), "
      "is_graph()");

  {
    // the preheader discovery: the header's pred row + the outside-pred test
    const auto hrow = preds.get_row_of(HEADER);
    bool has0 = false, has3 = false;
    uintlen_t n = 0;
    for (uintlen_t p : hrow) {
      ++n;
      has0 = has0 || p == 0;
      has3 = has3 || p == 3;
    }
    const std::pair<uintlen_t, uintlen_t> uniq =
        find_unique_outside_pred(preds.get_row_of(HEADER), in_loop);
    pin(n == 2 && has0 && has3 && uniq.first == PREHEADER && uniq.second == 1,
        "B1 make_inv gives the scene head's pred row {0,3}, and "
        "find_unique_outside_pred == {0,1}: the stage door is THE unique "
        "outside predecessor = the preheader");
  }

  const std::vector<uintlen_t> idoms =
      g::calculate_dominators_from_entry(ENTRY, cfg, preds);
  pin(idoms == std::vector<uintlen_t>{0, 0, 1, 2, 1},
      "B2 calculate_dominators_from_entry == hand table [0,0,1,2,1]");

  {
    const auto dom_forest = g::make_dominator_forest_given_dominators(idoms);
    const auto ivs =
        g::calculate_dominance_intervals_given_dominators_and_forest(dom_forest,
                                                                     idoms);
    const auto dom_of = g::is_superset_interval_of_fn(ivs.first, ivs.second);
    bool dom_ok = true;
    for (uintlen_t d = 0; d < N_BLOCKS; ++d)
      for (uintlen_t s = 0; s < N_BLOCKS; ++s)
        dom_ok = dom_ok && dom_of(d, s) == my_dominates(d, s);
    pin(dom_ok, "B3 the interval pair the LICM kernels eat (dom_begin/"
                "dom_end) answers my removal-based dominance for all 25 "
                "ordered pairs");

    /* ---- C: opt/inv.hpp -- the FIRST hoistable site ------------------ */
    std::printf("--- opt/inv.hpp: the FIRST hoistable site under the "
                "eligibility mask ---\n");
    const g::traversal_result_t<> sites_of_block =
        g::make_basic_forest(site_rows);
    const g::traversal_result_t<> args_of_site =
        g::make_basic_forest(args_rows);
    {
      // the two relations carry my rows verbatim ( the CSR re-face )
      auto srows = sites_of_block.range();
      auto arows = args_of_site.range();
      bool rows_ok = true;
      for (uintlen_t b = 0; b < N_BLOCKS; ++b) {
        const std::vector<uintlen_t> row(srows[b].begin(), srows[b].end());
        rows_ok = rows_ok && row == site_rows[b];
      }
      for (uintlen_t s = 0; s < N_SITES; ++s) {
        const std::vector<uintlen_t> row(arows[s].begin(), arows[s].end());
        rows_ok = rows_ok && row == args_rows[s];
      }
      pin(rows_ok, "C0 the block->sites and site->args relations ride the "
                   "lib's basic_forest_t rows verbatim (my tables, read back)");
    }

    const std::pair<uintlen_t, uintlen_t> first_site =
        calculate_first_invariant_site(
            loop_member_row, HEADER, PREHEADER, in_loop, def_block, const_mask,
            ivs.first, ivs.second, sites_of_block, args_of_site, eligible);
    {
      // my oracle 's first ( the same scan discipline over MY tables )
      std::pair<uintlen_t, uintlen_t> my_first{none_v, none_v};
      for (const auto &bs : my_scan_order())
        if (my_site_hoistable(bs.second)) {
          my_first = bs;
          break;
        }
      pin(first_site == my_first && first_site.first == HEADER &&
              first_site.second == 0,
          "C1 calculate_first_invariant_site == (1,0) == my own oracle's "
          "first: the moon backdrop, the header's own first site "
          "(header-first scan)");
    }

    {
      // the mask is client policy : mask the backdrop site out
      std::vector<char> masked = eligible;
      masked[0] = 0;
      const std::pair<uintlen_t, uintlen_t> first_masked =
          calculate_first_invariant_site(loop_member_row, HEADER, PREHEADER,
                                         in_loop, def_block, const_mask,
                                         ivs.first, ivs.second, sites_of_block,
                                         args_of_site, masked);
      pin(first_masked.first == 2 && first_masked.second == 2,
          "C2 mask site 0 out and the first becomes (2,2): eligibility is "
          "client policy, the scan skips on");
    }

    /* ---- D: opt/hoist.hpp -- the plan ( every invariant site ) -------- */
    std::printf("--- opt/hoist.hpp: the plan (all invariant sites of the "
                "round) ---\n");
    const hoist_plan_t P = calculate_hoist_plan(
        loop_member_row, HEADER, PREHEADER, in_loop, def_block, const_mask,
        ivs.first, ivs.second, sites_of_block, args_of_site, eligible);
    {
      const std::vector<std::pair<uintlen_t, uintlen_t>> hand_plan{
          {1, 0}, {2, 2}, {3, 4}};
      pin(P.sites == hand_plan,
          "D0 calculate_hoist_plan.sites == [(1,0),(2,2),(3,4)] exactly "
          "(scan order, header first) == my oracle's plan");

      const auto planned = [&](uintlen_t b, uintlen_t s) noexcept {
        for (const auto &bs : P.sites)
          if (bs.first == b && bs.second == s)
            return true;
        return false;
      };
      pin(!planned(1, 1) && !planned(2, 3) && !planned(3, 5),
          "D1 the scene-local sites (1,1),(2,3) and the ineligible pyro "
          "(3,5) are NOT planned");

      pin(P.dup_args.node_count() == 3 && P.dup_args.edge_count() == 1 &&
              P.dup_args.nodes_index == std::vector<uintlen_t>{0, 0, 1} &&
              P.dup_args.edges == std::vector<uintlen_t>{3},
          "D2 the dup CSR == the BEGIN-only pack: one row per planned site "
          "(3 rows), exactly one edge; nodes_index {0,0,1} (the trailing "
          "total popped back), edges {3} = {v3 spot_gel}");

      {
        const auto dup_rows = P.dup_args.range();
        const std::vector<uintlen_t> row1(dup_rows[1].begin(),
                                          dup_rows[1].end());
        pin(row1 == std::vector<uintlen_t>{3} && dup_rows[0].empty() &&
                dup_rows[2].empty(),
            "D3 reading the dup rows through the CSR face: row 1 == {v3} "
            "(the star truss's preheader clone), rows 0 and 2 empty (the "
            "last row's end IS the edges count)");
      }

      bool v4_dup = false;
      for (uintlen_t v : P.dup_args.edges)
        v4_dup = v4_dup || v == 4;
      pin(!v4_dup, "D4 the Const defined OUTSIDE (v4 trapeze_kit) rides NO "
                   "dup row -- only const-defined-INSIDE need the clone");

      std::printf("    hoisted to the stage door (done ONCE before the "
                  "run):\n");
      for (const auto &bs : P.sites)
        std::printf("      (%llu,%llu) %s -- args %s\n", ull(bs.first),
                    ull(bs.second), site_name[bs.second],
                    args_str(bs.second).c_str());
    }

    /* ---- E: opt/hoist.hpp -- run_hoist_rounds, the fixpoint driver ---- */
    std::printf("--- opt/hoist.hpp: run_hoist_rounds (the pass driver) ---\n");
    {
      // my working copy of the site table ( the client 's mutable state )
      std::vector<std::vector<uintlen_t>> work_rows = site_rows;
      g::traversal_result_t<> work_sites = g::make_basic_forest(work_rows);
      std::vector<std::pair<uintlen_t, uintlen_t>> applied{};
      const auto build = [&]() noexcept
          -> std::pair<std::vector<uintlen_t>, std::vector<char>> {
        return {def_block, const_mask}; // the client's rescan: my prop
                                        // defs do not move
      };
      const auto apply = [&](const hoist_plan_t &plan) noexcept {
        for (const auto &bs : plan.sites)
          applied.push_back(bs);
        // the surgery: the planned sites leave their loop blocks
        for (uintlen_t b = 0; b < N_BLOCKS; ++b) {
          std::vector<uintlen_t> kept{};
          for (uintlen_t s : work_rows[b]) {
            bool gone = false;
            for (const auto &bs : plan.sites)
              gone = gone || (bs.first == b && bs.second == s);
            if (!gone)
              kept.push_back(s);
          }
          work_rows[b] = std::move(kept);
        }
        work_sites = g::make_basic_forest(work_rows); // the refresh channel
      };
      const hoist_result_t R = run_hoist_rounds(
          loop_member_row, HEADER, PREHEADER, in_loop, build, apply, 10,
          ivs.first, ivs.second, work_sites, args_of_site, eligible);
      pin(R.rounds == 1 && R.hoists == 3,
          "E0 run_hoist_rounds: 1 round moves all 3 sites, the second round "
          "is quiet (empty plan)");

      const std::vector<std::pair<uintlen_t, uintlen_t>> hand_plan{
          {1, 0}, {2, 2}, {3, 4}};
      pin(applied == hand_plan,
          "E1 the driver's applied plan == my hand-derived set "
          "[(1,0),(2,2),(3,4)]");

      uintlen_t kept_in_loop = uintlen_t(work_rows[HEADER].size());
      for (uintlen_t B : loop_member_row)
        kept_in_loop += uintlen_t(work_rows[B].size());
      pin(kept_in_loop == 3,
          "E2 after the surgery the loop carries exactly the 3 un-hoistable "
          "sites (fog check, scene board, pyro)");

      const uintlen_t before = SCENES * N_SITES;
      const uintlen_t after = SCENES * kept_in_loop + uintlen_t(applied.size());
      pin(before == 30 && after == 18 && before - after == 12,
          "E3 the night's prep work: 5 scenes x 6 sites = 30 step-runs "
          "before -> 3 hoisted once + 3 x 5 = 18 after (12 saved)");
    }
  }

  std::printf(failures ? "RESULT: %d FACT(S) FAILED\n"
                       : "RESULT: ALL FACTS VERIFIED (0 failures)\n",
              failures);
  return failures;
}

} // namespace stagehand_usage

// the gate's plain TU calls run_stagehand() unqualified -- the lift ( the
// mailroute sibling's own discovery : the usage files tuck their entries
// into namespaces , the bare call needs this ) .
using stagehand_usage::run_stagehand;

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_usage_stagehand(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return run_stagehand();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GRAPH_USERS_USAGE_STAGEHAND_FILE_
