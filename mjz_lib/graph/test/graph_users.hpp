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
// graph_users.hpp : the battery suite wrapper for the EIGHT
// real-world usages ( the author 's 5896cfe ask : " make many
// parralell agents write many diffrent real world usages like maybe
// 8 diffrent ones " ) . eight contextless agents -- no session
// context , direction only -- each wrote ONE usage program with the
// library as a first-time user : the package manager , the CI
// orchestrator , the social network , the deadlock monitor , the
// spreadsheet , the git DAG , the blast radius , the curriculum
// planner ( graph_users/usage_*.hpp , one header each , every
// expected fact self-verified , the honest UX reports in
// graph_users/reports/*.md ) .
//
// the suite face : run_graph_users_suite ( ) calls every entry in
// order and answers the count of FAILING usages ( 0 = all eight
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
