/*MIT License

Copyright (c) 2026 Mjz86

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software") to deal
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
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_c_agent_c_all_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_c_agent_c_all_FILE_
#include "usage_bridgesiege.hpp"
#include "usage_matchlock.hpp"
#include "usage_ringwar.hpp"
#include "usage_tollroad.hpp"

namespace mjz::graph_ns::test_ns {

// the four TURN-BASED faces , one per graph family ( the board IS a
// graph , every move recomputes ) :
//   ringwar     ( graph/scc_components.hpp -- the tarjan-scc territory duel )
//   bridgesiege ( graph/opt/biconnect.hpp -- the low-link bridge siege )
//   tollroad    ( graph/opt/mst.hpp -- the three-engine toll audit )
//   matchlock   ( graph/opt/matching.hpp -- the kuhn pairing duel )
inline int run_ringwar() noexcept {
  return int(run_ringwar_facts() ? 0 : 1) |
         run_ringwar_selffuzz(300, 0x72696e6731ULL);
}

inline int run_bridgesiege() noexcept {
  return int(run_bridgesiege_facts() ? 0 : 1) |
         run_bridgesiege_selffuzz(300, 0x6272693731ULL);
}

inline int run_tollroad() noexcept {
  return int(run_tollroad_facts() ? 0 : 1) |
         run_tollroad_selffuzz(300, 0x746f6c6c31ULL);
}

inline int run_matchlock() noexcept {
  return int(run_matchlock_facts() ? 0 : 1) |
         run_matchlock_selffuzz(300, 0x6d6b6c6b31ULL);
}

inline int run_tui_inter_agent_c() noexcept {
  int failed = 0;
  const int ring = run_ringwar();
  std::printf("agent_c: ringwar ( scc ) ... %s\n", ring ? "FAIL" : "ok");
  failed |= ring;
  const int bridge = run_bridgesiege();
  std::printf("agent_c: bridgesiege ( biconnect ) ... %s\n",
              bridge ? "FAIL" : "ok");
  failed |= bridge;
  const int toll = run_tollroad();
  std::printf("agent_c: tollroad ( mst ) ... %s\n", toll ? "FAIL" : "ok");
  failed |= toll;
  const int lock = run_matchlock();
  std::printf("agent_c: matchlock ( matching ) ... %s\n", lock ? "FAIL" : "ok");
  failed |= lock;
  std::printf("agent_c: 4 projects ( ringwar , bridgesiege , tollroad , "
              "matchlock ) , %s\n",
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
inline int run_test_graph_users_tui_inter_agent_c_agent_c_all(int argc,
                                                              char **argv) {
  (void)argc;
  (void)argv;
  return run_ringwar();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_c_agent_c_all_FILE_
