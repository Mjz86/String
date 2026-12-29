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
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_g_agent_g_all_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_g_agent_g_all_FILE_
#include "usage_calldom.hpp"
#include "usage_liverange.hpp"
#include "usage_loopnest.hpp"
#include "usage_phiwalk.hpp"

namespace mjz::graph_ns::test_ns {

// the four DEBUGGER-THEATER faces , one per graph family -- live program
// viewers you drive , every key a question and every frame the lib 's
// answer recomputed :
//   liverange  ( ssa_live.hpp -- the live-range theater : ranges birth
//                and die under the cursor )
//   calldom    ( dom_dominators.hpp -- the call-graph dominator ride )
//   phiwalk    ( idf.hpp -- the phi-frontier walk station )
//   loopnest   ( search_dominance_intervals.hpp -- the loop-nest explorer
//                , the dominator intervals re-answered per descent )
inline int run_liverange() noexcept {
  return int(run_liverange_facts() ? 0 : 1) |
         run_liverange_selffuzz(420, 0x6c69766531ULL);
}

inline int run_calldom() noexcept {
  return int(run_calldom_facts() ? 0 : 1) |
         run_calldom_selffuzz(420, 0x63616c6c31ULL);
}

inline int run_phiwalk() noexcept {
  return int(run_phiwalk_facts() ? 0 : 1) |
         run_phiwalk_selffuzz(420, 0x70686931ULL);
}

inline int run_loopnest() noexcept {
  return int(run_loopnest_facts() ? 0 : 1) |
         run_loopnest_selffuzz(420, 0x6c6f6f7031ULL);
}

inline int run_tui_inter_agent_g() noexcept {
  int failed = 0;
  const int liver = run_liverange();
  std::printf("agent_g: liverange ( ssa_live ) ... %s\n",
              liver ? "FAIL" : "ok");
  failed |= liver;
  const int call = run_calldom();
  std::printf("agent_g: calldom ( dom_dominators ) ... %s\n",
              call ? "FAIL" : "ok");
  failed |= call;
  const int phi = run_phiwalk();
  std::printf("agent_g: phiwalk ( idf ) ... %s\n", phi ? "FAIL" : "ok");
  failed |= phi;
  const int nest = run_loopnest();
  std::printf("agent_g: loopnest ( search_dominance_intervals ) ... %s\n",
              nest ? "FAIL" : "ok");
  failed |= nest;
  std::printf("agent_g: 4 projects ( liverange , calldom , phiwalk , "
              "loopnest ) , %s\n",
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
inline int run_test_graph_users_tui_inter_agent_g_agent_g_all(int argc,
                                                              char **argv) {
  (void)argc;
  (void)argv;
  return run_liverange();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_g_agent_g_all_FILE_
