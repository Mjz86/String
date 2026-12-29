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
// agent_b_all.hpp -- THE ABSURD ARITHMETIC BAZAAR 's aggregate : the four
// games in ONE translation unit ( the judge 's gate ) . the guard prefixes
// are disjoint : fs_ / fu_ / mr_ / pr_ , the wb_ rig shared .
#ifndef MJZ_SRC_TUI_WONDER_agent_b_all_FILE_
#define MJZ_SRC_TUI_WONDER_agent_b_all_FILE_
#include "usage_fracsplits.hpp"
#include "usage_funicular.hpp"
#include "usage_modring.hpp"
#include "usage_primery.hpp"
namespace mjz::graph_ns::test_ns {

inline int run_agent_b_all() noexcept {
  int fails = 0;
  fails += run_fracsplits() != 0;
  fails += run_funicular() != 0;
  fails += run_modring() != 0;
  fails += run_primery() != 0;
  std::printf("agent_b_all: %d of 4 suites failed\n", fails);
  return fails == 0 ? 0 : 1;
}

} // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int
run_test_graph_users_tui_wonder_comp_agent_b_agent_b_all(int argc,
                                                         char **argv) {
  (void)argc;
  (void)argv;
  return run_agent_b_all();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_TUI_WONDER_agent_b_all_FILE_
