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
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_b_agent_b_all_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_b_agent_b_all_FILE_
#include "usage_phiq.hpp"
#include "usage_pipeloom.hpp"
#include "usage_rulefire.hpp"
#include "usage_spillstage.hpp"

namespace mjz::graph_ns::test_ns {

// the four LIVE COMPILER REPL faces , one per graph/opt family :
//   phiq       ( dom_dominators + idf_frontiers + ssa_phi_placement
//                -- the live SSA phi REPL )
//   pipeloom   ( opt/schedule -- the step-the-pipeline console )
//   spillstage ( color -- the spill-cost coloring theater )
//   rulefire   ( toposort -- the rule-typing automaton )
inline int run_phiq() noexcept {
  return int(run_phiq_facts() ? 0 : 1) |
         run_phiq_selffuzz(300, 0x7068697131ULL);
}

inline int run_pipeloom() noexcept {
  return int(run_pipeloom_facts() ? 0 : 1) |
         run_pipeloom_selffuzz(300, 0x7069706531ULL);
}

inline int run_spillstage() noexcept {
  return int(run_spillstage_facts() ? 0 : 1) |
         run_spillstage_selffuzz(300, 0x7370696c31ULL);
}

inline int run_rulefire() noexcept {
  return int(run_rulefire_facts() ? 0 : 1) |
         run_rulefire_selffuzz(300, 0x72756c6531ULL);
}

inline int run_tui_inter_agent_b() noexcept {
  int failed = 0;
  const int phi = run_phiq();
  std::printf("agent_b: phiq ( ssa phi repl ) ... %s\n", phi ? "FAIL" : "ok");
  failed |= phi;
  const int pipe = run_pipeloom();
  std::printf("agent_b: pipeloom ( opt schedule ) ... %s\n",
              pipe ? "FAIL" : "ok");
  failed |= pipe;
  const int spill = run_spillstage();
  std::printf("agent_b: spillstage ( color regalloc ) ... %s\n",
              spill ? "FAIL" : "ok");
  failed |= spill;
  const int rule = run_rulefire();
  std::printf("agent_b: rulefire ( toposort ) ... %s\n", rule ? "FAIL" : "ok");
  failed |= rule;
  std::printf("agent_b: 4 projects ( phiq , pipeloom , spillstage , "
              "rulefire ) , %s\n",
              failed ? "FAILED" : "all green");
  return failed;
}

} // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_tui_inter_agent_b_agent_b_all(int argc,
                                                              char **argv) {
  (void)argc;
  (void)argv;
  return run_phiq();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_b_agent_b_all_FILE_
