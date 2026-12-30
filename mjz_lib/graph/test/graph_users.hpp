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
// THE OPT ROUND ( sixteen contextless agents , sixteen DISTINCT
// opt families none of the earlier rounds touched ) : the water
// utility ( cut ) , the campus hub ( distances ) , the metro
// timetable ( constraints ) , the packaging line ( dependence ) ,
// the photo desk ( rmas ) , the food truck ( schedule ) , the bus
// crush ( pressure ) , the film set ( liveness ) , the warehouse
// ( mark ) , the lost-property desk ( escape ) , the twin menus
// ( equi ) , the opera hoist ( hoist + inv ) , the parade detour
// ( region ) , the kart track ( shape ) , the museum ( layout +
// layoutb ) , the heating audit ( ai + interval ) -- the same
// discipline , and the round that surfaced ( and the maintainer
// then fixed ) the dependence distribution cut-inversion and the
// distances standalone-include .
//
// the suite face : run_graph_users_suite ( ) calls every entry in
// order and answers the count of FAILING usages ( 0 = all EIGHTY
// verified ) . the programs are print-loud by their own design --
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
// THE OPT ROUND ( sixteen contextless agents , sixteen DISTINCT opt
// families none of the earlier rounds touched ) : cut , distances ,
// constraints , dependence , rmas , schedule , pressure , liveness ,
// mark , escape , equi , hoist+inv , region , shape , layout+layoutb ,
// ai+interval -- the same discipline ( usage_*.hpp + reports/*.md ,
// every fact self-verified , -Wall -Wextra clean ) .
#include "graph_users/usage_beltline.hpp"  // dependence ( gcd + distribution )
#include "graph_users/usage_crowdlane.hpp" // pressure ( profile + splits )
#include "graph_users/usage_detourmap.hpp" // region ( skip + remap )
#include "graph_users/usage_gallerywalk.hpp" // layout + layoutb
#include "graph_users/usage_greenroom.hpp"   // liveness ( sets + interference )
#include "graph_users/usage_hubfinder.hpp"   // distances ( floyd + ecc )
#include "graph_users/usage_kitchensink.hpp" // schedule ( list + mii )
#include "graph_users/usage_lostproperty.hpp" // escape ( copy closure )
#include "graph_users/usage_metrotimes.hpp"   // constraints
#include "graph_users/usage_rankday.hpp"      // rmas ( min feedback arc set )
#include "graph_users/usage_roundtrack.hpp"   // shape ( loop shape + exits )
#include "graph_users/usage_stagehand.hpp"    // hoist + inv ( licm plan )
#include "graph_users/usage_stockroom.hpp"    // mark ( mark-sweep dce )
#include "graph_users/usage_thermostats.hpp"  // ai + interval
#include "graph_users/usage_twinmenu.hpp"   // equi ( refine_by_keys fixpoint )
#include "graph_users/usage_waterworks.hpp" // cut ( stoer-wagner + closure )
// THE TUI ROUND ( sixteen contextless agents , one GRAPH + one OPT family
// each : dijkstra-A* / reach / dom / scc / loop / bijective / search /
// color-regalloc + bits / dse / vn / cse / alias / census / route / apply
// -- the same discipline , plus the TUI frame renderers the showcase
// plays ) .
#include "graph_users/usage_baggage.hpp"  // vn ( the carousel value numbering )
#include "graph_users/usage_coldsnap.hpp" // alias ( the cold-chain audit )
#include "graph_users/usage_conveyor.hpp" // apply ( the belt row shifts )
#include "graph_users/usage_copydesk.hpp" // dse ( the dead-store print desk )
#include "graph_users/usage_evacmap.hpp"  // reach ( the smoke-reach audit )
#include "graph_users/usage_genomes.hpp"  // bijective ( the assembly reorder )
#include "graph_users/usage_gridfault.hpp" // dom ( the single-point-of-failure grid )
#include "graph_users/usage_liftcab.hpp" // route ( the supplier-routing dispatch )
#include "graph_users/usage_marquee.hpp" // bits ( the known/demanded marquee )
#include "graph_users/usage_mazeguard.hpp" // dijkstra ( the A* maze escape )
#include "graph_users/usage_metroload.hpp" // loop ( the metro natural loops )
#include "graph_users/usage_shaderjit.hpp" // color ( the compact linear-scan regalloc )
#include "graph_users/usage_stockzone.hpp"  // census ( the zone stocktake )
#include "graph_users/usage_streetfair.hpp" // scc ( the one-way festival tiers )
#include "graph_users/usage_vendomat.hpp"   // cse ( the pricing-formula dedup )
#include "graph_users/usage_watchtower.hpp" // search ( the BFS/DFS sightline survey )

// the 32-project TUI competition ( the a2b2af5 ask : 8 agents x 4
// projects , the fun-to-use competition , every file in the agent
// subfolders with true-relative includes + the self-fuzz bonus , the
// judge 's verdict in graph_users/tui_comp/JUDGMENT.md )
#include "graph_users/tui_comp/tui_comp_frames.hpp"

// the tui_buddy_comp round ( the buddy pairs -- the chat.md + the
// context.md ride the delivery , the author 's ask )
#include "graph_users/tui_buddy_comp/group_a/group_a_all.hpp"
#include "graph_users/tui_buddy_comp/group_b/group_b_all.hpp"
#include "graph_users/tui_buddy_comp/group_c/group_c_all.hpp"
#include "graph_users/tui_buddy_comp/group_d/group_d_all.hpp"

// the tui_idea_comp round ( the author 's live ask : the agents pick
// their OWN ideas , 4 TUI consoles each -- the battery rows below
// ride libtest through the alllib chain , the d30e071 ask )
#include "graph_users/tui_idea_comp/agent_a/agent_a_all.hpp"
#include "graph_users/tui_idea_comp/agent_b/agent_b_all.hpp"
#include "graph_users/tui_idea_comp/agent_c/agent_c_all.hpp"
#include "graph_users/tui_idea_comp/agent_d/agent_d_all.hpp"
#include "graph_users/tui_idea_comp/agent_e/agent_e_all.hpp"
#include "graph_users/tui_idea_comp/agent_f/agent_f_all.hpp"
#include "graph_users/tui_idea_comp/agent_g/agent_g_all.hpp"
#include "graph_users/tui_idea_comp/agent_h/agent_h_all.hpp"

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
      // the opt round ( sixteen distinct opt families )
      {"waterworks", [] { return run_waterworks(); }},
      {"hubfinder", [] { return run_hubfinder(); }},
      {"metrotimes", [] { return run_metrotimes(); }},
      {"beltline", [] { return run_beltline(); }},
      {"rankday", [] { return run_rankday(); }},
      {"kitchensink", [] { return run_kitchensink(); }},
      {"crowdlane", [] { return run_crowdlane(); }},
      {"greenroom", [] { return run_greenroom(); }},
      {"stockroom", [] { return run_stockroom(); }},
      {"lostproperty", [] { return run_lostproperty(); }},
      {"twinmenu", [] { return run_twinmenu(); }},
      {"stagehand", [] { return run_stagehand(); }},
      {"detourmap", [] { return run_detourmap(); }},
      {"roundtrack", [] { return run_roundtrack(); }},
      {"gallerywalk", [] { return run_gallerywalk(); }},
      {"thermostats", [] { return run_thermostats(); }},
      // the TUI round ( one graph + one opt project per agent )
      {"mazeguard", [] { return run_mazeguard(); }},
      {"evacmap", [] { return run_evacmap(); }},
      {"gridfault", [] { return run_gridfault(); }},
      {"streetfair", [] { return run_streetfair(); }},
      {"metroload", [] { return run_metroload(); }},
      {"genomes", [] { return run_genomes(); }},
      {"watchtower", [] { return run_watchtower(); }},
      // the 32-project TUI competition ( 8 agent aggregates , 33
      // projects , the JUDGMENT.md verdict )
      {"tui_comp_a", [] { return run_agent_a(); }},
      {"tui_comp_b", [] { return run_agent_b(); }},
      {"tui_comp_c", [] { return run_agent_c(); }},
      {"tui_comp_d", [] { return run_agent_d(); }},
      {"tui_comp_e", [] { return run_agent_e(); }},
      {"tui_comp_f", [] { return run_agent_f(); }},
      {"tui_comp_g", [] { return run_agent_g(); }},
      {"tui_comp_h", [] { return run_agent_h(); }},
      {"tui_buddy_a", [] { return run_group_a_all(); }},
      {"tui_buddy_b", [] { return run_group_b_all(); }},
      {"tui_buddy_c", [] { return run_group_c_all(); }},
      {"tui_buddy_d", [] { return group_d_all_detail::run_group_d_all(); }},
      {"tui_idea_a", [] { return run_agent_a_all(); }},
      {"tui_idea_b", [] { return run_agent_b_all(); }},
      {"tui_idea_c", [] { return run_agent_c_all(); }},
      {"tui_idea_d", [] { return run_agent_d_all(); }},
      {"tui_idea_e", [] { return run_agent_e_all(); }},
      {"tui_idea_f", [] { return run_agent_f_all(); }},
      {"tui_idea_g", [] { return run_agent_g_all(); }},
      {"tui_idea_h", [] { return run_agent_h_all(); }},
      {"shaderjit", [] { return run_shaderjit(); }},
      {"marquee", [] { return run_marquee(); }},
      {"copydesk", [] { return run_copydesk(); }},
      {"baggage", [] { return run_baggage(); }},
      {"vendomat", [] { return run_vendomat(); }},
      {"coldsnap", [] { return run_coldsnap(); }},
      {"stockzone", [] { return run_stockzone(); }},
      {"liftcab", [] { return run_liftcab(); }},
      {"conveyor", [] { return run_conveyor(); }},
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

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face .
// the historical run_* spellings stay ( the callers keep compiling ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return run_graph_users_suite();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_FILE_
