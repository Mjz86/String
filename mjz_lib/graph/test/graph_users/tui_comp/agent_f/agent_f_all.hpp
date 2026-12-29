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
#ifndef MJZ_TUI_AGENT_F_all_FILE_
#define MJZ_TUI_AGENT_F_all_FILE_
#include "usage_cipherrings.hpp"
#include "usage_editdag.hpp"
#include "usage_ripplesheet.hpp"
#include "usage_wordladder.hpp"

namespace mjz::graph_ns::test_ns {

inline int run_agent_f() {
  int failed = 0;
  failed += run_wordladder();
  failed += run_editdag();
  failed += run_cipherrings();
  failed += run_ripplesheet();
  std::printf("agent_f: 4 projects, %d failed\n", failed);
  return failed;
}

inline void tui_agent_f_frame(uintlen_t project, uintlen_t frame,
                              std::string &out) {
  switch (project) {
  case 0:
    tui_wordladder_frame(frame, out);
    return;
  case 1:
    tui_editdag_frame(frame, out);
    return;
  case 2:
    tui_cipherrings_frame(frame, out);
    return;
  default:
    tui_ripplesheet_frame(frame, out);
    return;
  }
}

} // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_tui_comp_agent_f_agent_f_all(int argc,
                                                             char **argv) {
  (void)argc;
  (void)argv;
  return run_agent_f();
}
} // namespace mjz::graph_ns::test_ns

#endif
