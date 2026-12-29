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
#ifndef MJZ_TUI_agent_c_all_FILE_
#define MJZ_TUI_agent_c_all_FILE_
#include "usage_bastionbridge.hpp"
#include "usage_dominoforge.hpp"
#include "usage_magmagopher.hpp"
#include "usage_millrace.hpp"
#include "usage_wolfpine.hpp"

namespace mjz::graph_ns::test_ns {

inline int run_agent_c() {
  int rc = 0;
  rc |= run_magmagopher();
  rc |= run_dominoforge();
  rc |= run_bastionbridge();
  rc |= run_wolfpine();
  rc |= run_millrace();
  std::printf("agent_c: 5 projects, %s\n", rc == 0 ? "0 failed" : "FAILED");
  return rc;
}

inline void tui_agent_c_frame(uintlen_t frame, std::string &out) {
  constexpr uintlen_t total = magmagopher_frames + dominoforge_frames +
                              bastionbridge_frames + wolfpine_frames +
                              millrace_frames;
  frame %= total;
  if (frame < magmagopher_frames)
    tui_magmagopher_frame(frame, out);
  else if (frame < magmagopher_frames + dominoforge_frames)
    tui_dominoforge_frame(frame - magmagopher_frames, out);
  else if (frame <
           magmagopher_frames + dominoforge_frames + bastionbridge_frames)
    tui_bastionbridge_frame(frame - magmagopher_frames - dominoforge_frames,
                            out);
  else if (frame < magmagopher_frames + dominoforge_frames +
                       bastionbridge_frames + wolfpine_frames)
    tui_wolfpine_frame(frame - magmagopher_frames - dominoforge_frames -
                           bastionbridge_frames,
                       out);
  else
    tui_millrace_frame(frame - magmagopher_frames - dominoforge_frames -
                           bastionbridge_frames - wolfpine_frames,
                       out);
}

}; // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_tui_comp_agent_c_agent_c_all(int argc,
                                                             char **argv) {
  (void)argc;
  (void)argv;
  return run_agent_c();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_TUI_agent_c_all_FILE_
