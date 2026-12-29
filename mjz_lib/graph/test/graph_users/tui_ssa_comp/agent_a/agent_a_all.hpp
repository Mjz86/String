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
// agent_a_all -- the aggregate face : the four games + the complexity
// bonus harness in ONE header , the one-TU gate . every run_<name> is
// self-contained in its usage_<name>.hpp ( the judge 's independent TU
// compiles the whole folder -- the guard prefixes are disjoint :
// lf_ / ws_ / mr_ / wf_ / cx_ ) .
#ifndef MJZ_TUI_SSA_agent_a_all_FILE_
#define MJZ_TUI_SSA_agent_a_all_FILE_

#include "usage_latticefall.hpp"
#include "usage_liftforge.hpp"
#include "usage_mirrors.hpp"
#include "usage_wellspring.hpp"
#include "usage_wordforge.hpp"

namespace mjz::graph_ns::test_ns {

// the five run faces are plain inline functions in this namespace ( the
// usage headers define them ) -- nothing to re-export , just the gate .
inline int run_agent_a_all() noexcept {
  int fails = 0;
  fails += run_latticefall() != 0;
  fails += run_wellspring() != 0;
  fails += run_mirrors() != 0;
  fails += run_wordforge() != 0;
  fails += run_liftforge() != 0;
  std::printf("agent_a_all: %d of 5 suites failed\n", fails);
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
inline int run_test_graph_users_tui_ssa_comp_agent_a_agent_a_all(int argc,
                                                                 char **argv) {
  (void)argc;
  (void)argv;
  return run_agent_a_all();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_TUI_SSA_agent_a_all_FILE_
