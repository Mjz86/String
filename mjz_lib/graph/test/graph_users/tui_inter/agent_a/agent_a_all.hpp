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
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_a_agent_a_all_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_a_agent_a_all_FILE_
#include "usage_gravmire.hpp"
#include "usage_lavachase.hpp"
#include "usage_tidelink.hpp"
#include "usage_wyrmrace.hpp"

namespace mjz::graph_ns::test_ns {

// the four LIVE-ARCADE faces , one per graph family :
//   lavachase  ( graph/search_breadth_first.hpp -- the pursuit BFS field )
//   gravmire   ( graph/dijkstra_shortest_path.hpp -- the weighted pursuit )
//   wyrmrace   ( graph/dijkstra_A_start.hpp -- the moving-goal A* hunt )
//   tidelink   ( graph/dsu.hpp -- the union-find partition game )
inline int run_lavachase() noexcept {
  return int(run_lavachase_facts() ? 0 : 1) |
         run_lavachase_selffuzz(300, 0x6c61766131ULL);
}

inline int run_gravmire() noexcept {
  return int(run_gravmire_facts() ? 0 : 1) |
         run_gravmire_selffuzz(300, 0x6772617631ULL);
}

inline int run_wyrmrace() noexcept {
  return int(run_wyrmrace_facts() ? 0 : 1) |
         run_wyrmrace_selffuzz(300, 0x7779726d31ULL);
}

inline int run_tidelink() noexcept {
  return int(run_tidelink_facts() ? 0 : 1) |
         run_tidelink_selffuzz(300, 0x7469646531ULL);
}

inline int run_tui_inter_agent_a() noexcept {
  int failed = 0;
  const int lava = run_lavachase();
  std::printf("agent_a: lavachase ( bfs ) ... %s\n", lava ? "FAIL" : "ok");
  failed |= lava;
  const int grav = run_gravmire();
  std::printf("agent_a: gravmire ( dijkstra ) ... %s\n", grav ? "FAIL" : "ok");
  failed |= grav;
  const int wyrm = run_wyrmrace();
  std::printf("agent_a: wyrmrace ( A* ) ... %s\n", wyrm ? "FAIL" : "ok");
  failed |= wyrm;
  const int tide = run_tidelink();
  std::printf("agent_a: tidelink ( dsu ) ... %s\n", tide ? "FAIL" : "ok");
  failed |= tide;
  std::printf("agent_a: 4 projects ( lavachase , gravmire , wyrmrace , "
              "tidelink ) , %s\n",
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
inline int run_test_graph_users_tui_inter_agent_a_agent_a_all(int argc,
                                                              char **argv) {
  (void)argc;
  (void)argv;
  return run_lavachase();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_a_agent_a_all_FILE_
