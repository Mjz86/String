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
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_d_agent_d_all_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_d_agent_d_all_FILE_
#include "usage_busbank.hpp"
#include "usage_depdoc.hpp"
#include "usage_gridflow.hpp"
#include "usage_linkops.hpp"

namespace mjz::graph_ns::test_ns {

// the four SYSTEMS-CONSOLE faces , one per graph family :
//   linkops  ( graph/opt/cut.hpp -- Stoer-Wagner + Gomory-Hu cuts )
//   gridflow ( graph/opt/flow.hpp -- the Dinic max flow + s-t min cut )
//   depdoc   ( graph/toposort_acyclic.hpp -- the Kahn order + waves )
//   busbank  ( graph/opt/distances.hpp -- Floyd all-pairs + BFS hops )
inline int run_linkops() noexcept {
  return int(run_linkops_facts() ? 0 : 1) |
         run_linkops_selffuzz(300, 0x6c696e6b31ULL);
}

inline int run_gridflow() noexcept {
  return int(run_gridflow_facts() ? 0 : 1) |
         run_gridflow_selffuzz(300, 0x6772696431ULL);
}

inline int run_depdoc() noexcept {
  return int(run_depdoc_facts() ? 0 : 1) |
         run_depdoc_selffuzz(300, 0x6465706431ULL);
}

inline int run_busbank() noexcept {
  return int(run_busbank_facts() ? 0 : 1) |
         run_busbank_selffuzz(300, 0x6275736231ULL);
}

inline int run_tui_inter_agent_d() noexcept {
  int failed = 0;
  const int link = run_linkops();
  std::printf("agent_d: linkops ( cut ) ... %s\n", link ? "FAIL" : "ok");
  failed |= link;
  const int grid = run_gridflow();
  std::printf("agent_d: gridflow ( flow ) ... %s\n", grid ? "FAIL" : "ok");
  failed |= grid;
  const int doc = run_depdoc();
  std::printf("agent_d: depdoc ( toposort ) ... %s\n", doc ? "FAIL" : "ok");
  failed |= doc;
  const int bus = run_busbank();
  std::printf("agent_d: busbank ( distances ) ... %s\n", bus ? "FAIL" : "ok");
  failed |= bus;
  std::printf("agent_d: 4 projects ( linkops , gridflow , depdoc , "
              "busbank ) , %s\n",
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
inline int run_test_graph_users_tui_inter_agent_d_agent_d_all(int argc,
                                                              char **argv) {
  (void)argc;
  (void)argv;
  return run_linkops();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_d_agent_d_all_FILE_
