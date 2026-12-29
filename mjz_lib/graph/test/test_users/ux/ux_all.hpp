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
// === ux_all.hpp =========================================================
// the UX round 's aggregator : the sixteen first-time-user usage headers
// the contextless agents wrote ( the UX-purity rule : the agents read
// ONLY the public lib headers , never the test trees ) , wired into one
// suite . every entry returns its failed-check count ; the suite sums
// them . the two-TU ODR probe rides the same headers ( the integration
// gate for agent-written headers ) . the version_v-default round added
// the seventeenth entry ( usage_version_v_plain.hpp , the plain-call
// probe ) .
#pragma once
#include "usage_color_misc.hpp"
#include "usage_dominance.hpp"
#include "usage_loops.hpp"
#include "usage_opt_abstract.hpp"
#include "usage_opt_analysis.hpp"
#include "usage_opt_cfg.hpp"
#include "usage_opt_control.hpp"
#include "usage_opt_graphs.hpp"
#include "usage_opt_layout.hpp"
#include "usage_opt_memory.hpp"
#include "usage_opt_ssa.hpp"
#include "usage_ordering.hpp"
#include "usage_queries.hpp"
#include "usage_ssa.hpp"
#include "usage_substrate.hpp"
#include "usage_traversal.hpp"
#include "usage_version_v_plain.hpp"

namespace mjz::users_ns {
inline int run_ux_suite() {
  int total = 0;
  total += ux_substrate();
  total += ux_ordering();
  total += ux_dominance();
  total += ux_loops();
  total += ux_ssa();
  total += ux_queries();
  total += ux_traversal();
  total += ux_color_misc_ns::ux_color_misc();
  total += ux_opt_analysis();
  total += mjz_ux_opt_cfg::ux_opt_cfg();
  total += ux_opt_memory();
  total += ux_opt_abstract();
  total += ux_opt_control();
  total += ux_opt_graphs();
  total += ux_opt_layout();
  total += ux_opt_ssa();
  total += mjz_ux_version_v_ns::ux_version_v_plain();
  if (!total)
    std::printf("ux suite : 17 programs , 0 failed\n");
  else
    std::printf("ux suite : 17 programs , %d failed\n", total);
  return total;
}
} // namespace mjz::users_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_test_users_ux_ux_all(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return mjz::users_ns::run_ux_suite();
}
} // namespace mjz::graph_ns::test_ns
