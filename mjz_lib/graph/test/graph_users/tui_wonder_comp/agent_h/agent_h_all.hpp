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
// agent_h_all.hpp -- THE MUSEUM OF SMALL MACHINES : the aggregate wing ,
// the four automata ( the marble adder , the domino delay line , the
// semaphore cpu , the coin-sorting brass works ) run as one ticket .
#ifndef MJZ_TUI_WONDER_agent_h_all_FILE_
#define MJZ_TUI_WONDER_agent_h_all_FILE_
#include "usage_coinbrass.hpp"
#include "usage_delayline.hpp"
#include "usage_marblefall.hpp"
#include "usage_semaphoreworks.hpp"

namespace mjz::graph_ns::test_ns {

// the ticket : every machine 's suite runs in the one TU -- 60 facts ,
// 4860 self-fuzz checks , 48 plaques -- 0 failures or the exit tells .
inline int run_agent_h_all() noexcept {
  int fails = 0;
  fails += run_marblefall();
  fails += run_delayline();
  fails += run_semaphoreworks();
  fails += run_coinbrass();
  std::printf("agent_h: 4 machines, %d failed\n", fails ? fails : 0);
  return fails ? 1 : 0;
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
run_test_graph_users_tui_wonder_comp_agent_h_agent_h_all(int argc,
                                                         char **argv) {
  (void)argc;
  (void)argv;
  return run_agent_h_all();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_TUI_WONDER_agent_h_all_FILE_
