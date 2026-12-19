// === ux_all.hpp =========================================================
// the UX round 's aggregator : the sixteen first-time-user usage headers
// the contextless agents wrote ( the UX-purity rule : the agents read
// ONLY the public lib headers , never the test trees ) , wired into one
// suite . every entry returns its failed-check count ; the suite sums
// them . the two-TU ODR probe rides the same headers ( the integration
// gate for agent-written headers ) .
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
  if (!total)
    std::printf("ux suite : 16 programs , 0 failed\n");
  else
    std::printf("ux suite : 16 programs , %d failed\n", total);
  return total;
}
} // namespace mjz::users_ns
