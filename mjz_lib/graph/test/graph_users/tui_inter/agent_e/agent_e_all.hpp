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
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_e_agent_e_all_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_e_agent_e_all_FILE_
#include "usage_dialock.hpp"
#include "usage_inkstroke.hpp"
#include "usage_mazerun.hpp"
#include "usage_tilewall.hpp"

namespace mjz::graph_ns::test_ns {

// the four PUZZLE SOLVER'S DESK faces , one per graph family :
//   mazerun   ( graph/dijkstra_A_start.hpp -- the live A* route preview )
//   dialock   ( graph/search_breadth_first.hpp -- the rust-core BFS verdict )
//   tilewall  ( graph/scc_analysis.hpp -- the chamber + parity verdicts )
//   inkstroke ( graph/opt/euler.hpp -- the one-stroke euler tour verdict )
inline int run_mazerun() noexcept {
  return int(run_mazerun_facts() ? 0 : 1) |
         run_mazerun_selffuzz(300, 0xE11EULL);
}

inline int run_dialock() noexcept {
  return int(run_dialock_facts() ? 0 : 1) |
         run_dialock_selffuzz(300, 0xD1210CULL);
}

inline int run_tilewall() noexcept {
  return int(run_tilewall_facts() ? 0 : 1) |
         run_tilewall_selffuzz(300, 0x71A2E5ULL);
}

inline int run_inkstroke() noexcept {
  return int(run_inkstroke_facts() ? 0 : 1) |
         run_inkstroke_selffuzz(300, 0x1DCA7ULL);
}

inline int run_tui_inter_agent_e() noexcept {
  int failed = 0;
  const int maze = run_mazerun();
  std::printf("agent_e: mazerun ( A* ) ... %s\n", maze ? "FAIL" : "ok");
  failed |= maze;
  const int dial = run_dialock();
  std::printf("agent_e: dialock ( bfs ) ... %s\n", dial ? "FAIL" : "ok");
  failed |= dial;
  const int wall = run_tilewall();
  std::printf("agent_e: tilewall ( scc ) ... %s\n", wall ? "FAIL" : "ok");
  failed |= wall;
  const int ink = run_inkstroke();
  std::printf("agent_e: inkstroke ( euler ) ... %s\n", ink ? "FAIL" : "ok");
  failed |= ink;
  std::printf("agent_e: 4 projects ( mazerun , dialock , tilewall , "
              "inkstroke ) , %s\n",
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
inline int run_test_graph_users_tui_inter_agent_e_agent_e_all(int argc,
                                                              char **argv) {
  (void)argc;
  (void)argv;
  return run_mazerun();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_e_agent_e_all_FILE_
