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

// ------------------------------------------------------------------
// graph_users.hpp : the battery suite wrapper for the SIXTEEN
// real-world usages ( the author 's 5896cfe ask : " make many
// parralell agents write many diffrent real world usages like maybe
// 8 diffrent ones " + the diverse-round ask : " try agents again
// but with diverse tasks , not just toposort " ) . EIGHT contextless
// agents -- no session context , direction only -- each wrote ONE
// usage program with the library as a first-time user : the package
// manager , the CI orchestrator , the social network , the deadlock
// monitor , the spreadsheet , the git DAG , the blast radius , the
// curriculum planner ( graph_users/usage_*.hpp , one header each ,
// every expected fact self-verified , the honest UX reports in
// graph_users/reports/*.md ) . THE DIVERSE ROUND : eight more
// contextless agents , eight DIFFERENT algorithm families ( zero
// toposort ) : the road network ( dijkstra ) , the archipelago ( dsu
// ) , the exam week ( coloring ) , the on-call roster ( matching )
// , the fiber rollout ( mst ) , the shipping day ( flow ) , the
// mail route ( euler ) , the backbone ( biconnect ) -- the same
// discipline ( usage_*.hpp + reports/*.md , every fact self-
// verified , -Wall -Wextra clean ) .
//
// the other-components round ( the author 's 9973b94 ask : " now do
// the tests but with other components diversely " ) : the dependency-
// query family ( stated / rdeps / udeps ) , the SSA family ( ssa +
// idf , ssa_destruct ) , regalloc , the profiler pair ( loop + cd )
// , and the export pair ( dot + bijective ) -- the same discipline .
//
// the suite face : run_graph_users_suite ( ) calls every entry in
// order and answers the count of FAILING usages ( 0 = all twenty-
// four verified ) . the programs are print-loud by their own design --
// the battery output carries their demos .
// ------------------------------------------------------------------

#ifndef MJZ_SRC_GRAPH_TEST_graph_users_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_FILE_

#include "graph_users/usage_blastradius.hpp"
#include "graph_users/usage_ciorch.hpp"
#include "graph_users/usage_curriculum.hpp"
#include "graph_users/usage_deadlock.hpp"
#include "graph_users/usage_gitdag.hpp"
#include "graph_users/usage_pkgmgr.hpp"
#include "graph_users/usage_sheet.hpp"
#include "graph_users/usage_social.hpp"
// the diverse round ( zero toposort )
#include "graph_users/usage_backbone.hpp" // biconnect
#include "graph_users/usage_dishes.hpp" // color_timeline + the current regalloc face
#include "graph_users/usage_exams.hpp" // coloring
#include "graph_users/usage_fiber.hpp" // mst
#include "graph_users/usage_filmset.hpp" // the toposort tuple face + the shoot-day waves
#include "graph_users/usage_filterworks.hpp" // the filtered builders + the closed-bridge week
#include "graph_users/usage_islands.hpp"   // dsu
#include "graph_users/usage_mailroute.hpp" // euler
#include "graph_users/usage_netlist.hpp" // deps/bdeps_query direct + the PCB revision churn
#include "graph_users/usage_oncall.hpp"  // matching
#include "graph_users/usage_roadnet.hpp" // dijkstra
#include "graph_users/usage_shipnet.hpp" // flow
#include "graph_users/usage_zeroedge.hpp" // the edgeless family + the maintenance-mode domain
// the other-components round ( the untouched families )
#include "graph_users/usage_deploy.hpp"     // stated_query
#include "graph_users/usage_hotloops.hpp"   // loop + cd
#include "graph_users/usage_lowering.hpp"   // ssa_destruct
#include "graph_users/usage_phis.hpp"       // ssa + idf
#include "graph_users/usage_recalc.hpp"     // udeps_query
#include "graph_users/usage_recycle.hpp"    // rdeps_query
#include "graph_users/usage_registers.hpp"  // regalloc
#include "graph_users/usage_servicemap.hpp" // dot + bijective

namespace mjz::graph_ns::test_ns {

// returns the number of FAILED usages ( 0 = everything verified ) .
inline int run_graph_users_suite() noexcept {
  struct usage_t {
    const char *name;
    int (*run)();
  };
  const usage_t usages[]{
      {"pkgmgr", [] { return pkgmgr_demo::run_pkgmgr(); }},
      {"ciorch", [] { return ciorch::run_ci_orchestration(); }},
      {"social", [] { return social_follow_graph_demo(); }},
      {"deadlock",
       [] { return mjz_usage_deadlock_ns::deadlock_monitor_run(); }},
      {"sheet", [] { return sheet_recalc_entry(); }},
      {"gitdag", [] { return gitdag_usage::gitdag_entry(); }},
      {"blastradius",
       [] { return blast_radius_ns::run_blastradius_analysis(); }},
      {"curriculum", [] { return curriculum_usage::run_curriculum_planner(); }},
      // the diverse round
      {"roadnet", [] { return run_roadnet(); }},
      {"islands", [] { return run_islands(); }},
      {"exams", [] { return run_exams(); }},
      {"oncall", [] { return run_oncall(); }},
      {"fiber", [] { return run_fiber(); }},
      {"shipnet", [] { return run_shipnet(); }},
      {"mailroute", [] { return run_mailroute(); }},
      {"backbone", [] { return run_backbone(); }},
      {"zeroedge", [] { return zeroedge_demo::run_zeroedge(); }},
      {"filterworks", [] { return filterworks_demo::run_filterworks(); }},
      {"filmset", [] { return filmset_demo::run_filmset(); }},
      {"netlist", [] { return netlist_demo::run_netlist(); }},
      {"dishes", [] { return dishes_demo::run_dishes(); }},
      // the other-components round
      {"deploy", [] { return run_deploy(); }},
      {"recycle", [] { return run_recycle(); }},
      {"recalc", [] { return run_recalc(); }},
      {"phis", [] { return run_phis(); }},
      {"lowering", [] { return run_lowering(); }},
      {"registers", [] { return run_registers(); }},
      {"hotloops", [] { return run_hotloops(); }},
      {"servicemap", [] { return run_servicemap(); }},
  };
  int failed = 0;
  for (const usage_t &u : usages) {
    const int r = u.run();
    std::printf("[graph_users:%s] %s\n", u.name,
                0 == r ? "verified" : "FAILED");
    failed += (0 != r);
  }
  return failed;
}

} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_FILE_
