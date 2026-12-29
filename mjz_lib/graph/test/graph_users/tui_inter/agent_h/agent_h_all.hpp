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
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_h_agent_h_all_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_h_agent_h_all_FILE_
#include "usage_crewboard.hpp"
#include "usage_ferrydeck.hpp"
#include "usage_pairbay.hpp"
#include "usage_slotbin.hpp"

namespace mjz::graph_ns::test_ns {

// the four OPERATIONS DECK faces , one per graph family :
//   crewboard ( opt/schedule.hpp -- the crew dispatcher 's list schedule )
//   ferrydeck ( opt/flow.hpp -- the depot re-router 's max-flow )
//   slotbin   ( fold.hpp -- the bay 's fold / stable-sort manifest )
//   pairbay   ( opt/matching.hpp -- the shop 's maintenance rotation )
inline int run_crewboard() noexcept {
  return int(run_crewboard_facts() ? 0 : 1) |
         run_crewboard_selffuzz(300, 0x637265773148ULL);
}

inline int run_ferrydeck() noexcept {
  return int(run_ferrydeck_facts() ? 0 : 1) |
         run_ferrydeck_selffuzz(300, 0x666572723148ULL);
}

inline int run_slotbin() noexcept {
  return int(run_slotbin_facts() ? 0 : 1) |
         run_slotbin_selffuzz(300, 0x736c6f743148ULL);
}

inline int run_pairbay() noexcept {
  return int(run_pairbay_facts() ? 0 : 1) |
         run_pairbay_selffuzz(300, 0x706169723148ULL);
}

inline int run_tui_inter_agent_h() noexcept {
  int failed = 0;
  const int crew = run_crewboard();
  std::printf("agent_h: crewboard ( schedule ) ... %s\n", crew ? "FAIL" : "ok");
  failed |= crew;
  const int ferry = run_ferrydeck();
  std::printf("agent_h: ferrydeck ( flow ) ... %s\n", ferry ? "FAIL" : "ok");
  failed |= ferry;
  const int slot = run_slotbin();
  std::printf("agent_h: slotbin ( fold ) ... %s\n", slot ? "FAIL" : "ok");
  failed |= slot;
  const int pair = run_pairbay();
  std::printf("agent_h: pairbay ( matching ) ... %s\n", pair ? "FAIL" : "ok");
  failed |= pair;
  std::printf("agent_h: 4 projects ( crewboard , ferrydeck , slotbin , "
              "pairbay ) , %s\n",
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
inline int run_test_graph_users_tui_inter_agent_h_agent_h_all(int argc,
                                                              char **argv) {
  (void)argc;
  (void)argv;
  return run_crewboard();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_h_agent_h_all_FILE_
