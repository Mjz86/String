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
// agent_g_all -- THE MENAGERIE ARCADE 's aggregate : the four creature
// games in ONE header ( the one-TU gate ) . the guard prefixes r disjoint :
// am_ / fg_ / fw_ / lr_ .
#ifndef MJZ_TUI_WONDER_agent_g_all_FILE_
#define MJZ_TUI_WONDER_agent_g_all_FILE_

#include "usage_antmarch.hpp"
#include "usage_fireflyglade.hpp"
#include "usage_flywaygate.hpp"
#include "usage_lemmingrace.hpp"

namespace mjz::graph_ns::test_ns {

// the four run faces r plain inline functions in this namespace ( the
// usage headers define them ) -- nothing to re-export , just the gate .
inline int run_agent_g_all() noexcept {
  const int rc = run_antmarch() + run_fireflyglade() + run_flywaygate() +
                 run_lemmingrace();
  std::printf("agent_g_all: the four seats summed -> %d ( 0 = the arcade is "
              "green )\n",
              rc);
  return rc;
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
run_test_graph_users_tui_wonder_comp_agent_g_agent_g_all(int argc,
                                                         char **argv) {
  (void)argc;
  (void)argv;
  return run_agent_g_all();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_TUI_WONDER_agent_g_all_FILE_
