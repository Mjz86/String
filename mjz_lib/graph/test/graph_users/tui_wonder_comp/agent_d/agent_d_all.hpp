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
// agent_d_all.hpp -- the cartographer 's garret aggregate : the four maps (
// the contour loom , the atoll glass , the fen lamp , the ridge watch ) in
// ONE translation unit , one ledger line at the end .
#ifndef MJZ_SRC_TUI_WONDER_AGENT_D_all_FILE_
#define MJZ_SRC_TUI_WONDER_AGENT_D_all_FILE_
#include "agent_d_common.hpp"
#include "usage_atollglass.hpp"
#include "usage_contourloom.hpp"
#include "usage_fenlamp.hpp"
#include "usage_ridgewatch.hpp"
//
namespace mjz::graph_ns::test_ns {

/* the aggregate gate : every run in the pinned order , one ledger line at
   the end ( "agent_d: 4 projects, 0 failed" -- the judge 's one line ) . */
inline int run_agent_d_all() {
  uintlen_t failed_projects{};
  failed_projects += uintlen_t(run_contourloom() != 0);
  failed_projects += uintlen_t(run_atollglass() != 0);
  failed_projects += uintlen_t(run_fenlamp() != 0);
  failed_projects += uintlen_t(run_ridgewatch() != 0);
  const uintlen_t project_count = 4;
  std::printf("agent_d: %llu projects, %llu failed\n",
              (unsigned long long)project_count,
              (unsigned long long)failed_projects);
  return int(failed_projects);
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
run_test_graph_users_tui_wonder_comp_agent_d_agent_d_all(int argc,
                                                         char **argv) {
  (void)argc;
  (void)argv;
  return run_agent_d_all();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_TUI_WONDER_AGENT_D_all_FILE_
