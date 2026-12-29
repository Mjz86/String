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
// agent_c_all.hpp -- the telegraph signal office , the four wonders and
// the aggregate : morserelay ( the lattice words down the relay cascade )
// , switchyard ( the copy-target tracer ) , tickertape ( the multiplex
// waves ) , sparewire ( the strongholds and the storm ) .
#ifndef MJZ_TUI_agent_c_wonder_all_FILE_
#define MJZ_TUI_agent_c_wonder_all_FILE_
#include "usage_morserelay.hpp"
#include "usage_sparewire.hpp"
#include "usage_switchyard.hpp"
#include "usage_tickertape.hpp"

namespace mjz::graph_ns::test_ns {

inline int run_agent_c_all() {
  int rc = 0;
  rc |= run_morserelay();
  rc |= run_switchyard();
  rc |= run_tickertape();
  rc |= run_sparewire();
  std::printf("agent_c ( wonder fleet ): 4 projects, %s\n",
              rc == 0 ? "0 failed" : "FAILED");
  return rc;
}

inline void tui_agent_c_all_frame(uintlen_t frame, std::string &out) {
  constexpr uintlen_t total = morserelay_frames + switchyard_frames +
                              tickertape_frames + sparewire_frames;
  frame %= total;
  if (frame < morserelay_frames)
    tui_morserelay_frame(frame, out);
  else if (frame < morserelay_frames + switchyard_frames)
    tui_switchyard_frame(frame - morserelay_frames, out);
  else if (frame < morserelay_frames + switchyard_frames + tickertape_frames)
    tui_tickertape_frame(frame - morserelay_frames - switchyard_frames, out);
  else
    tui_sparewire_frame(
        frame - morserelay_frames - switchyard_frames - tickertape_frames, out);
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
run_test_graph_users_tui_wonder_comp_agent_c_agent_c_all(int argc,
                                                         char **argv) {
  (void)argc;
  (void)argv;
  return run_agent_c_all();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_TUI_agent_c_wonder_all_FILE_
