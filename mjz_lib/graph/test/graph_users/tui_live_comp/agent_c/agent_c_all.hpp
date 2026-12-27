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
// agent_c_all.hpp -- THE TELEGRAPH SIGNAL OFFICE , round two ( the
// interactivity re-run ) , the four live desks and the aggregate :
//   poleline     ( graph/dijkstra.hpp -- the night survey over the ridge )
//   mergedesk   ( graph/ssa_phi_placement.hpp + idf_frontiers.hpp + dom
//                 -- the speaking sockets and the merge relays )
//   buzzbank    ( graph/color.hpp -- the interference cords and channels )
//   currentboard ( graph/ssa_linear_analysis.hpp -- the lattice words )
// every desk is a real app ( make_<name>_app ( ) , the closure IS the
// state ) and a real suite ( run_<name> ( ) -- facts + self-fuzz + the
// frame audit ) .
#ifndef MJZ_TUI_live_agent_c_all_FILE_
#define MJZ_TUI_live_agent_c_all_FILE_
#include "usage_buzzbank.hpp"
#include "usage_currentboard.hpp"
#include "usage_mergedesk.hpp"
#include "usage_poleline.hpp"

namespace mjz::graph_ns::test_ns {

// the four suites ( the round-one bar held : pinned facts , a self-fuzz
// differential , the frame audit )
inline int run_agent_c_all() noexcept {
  int rc = 0;
  rc |= run_poleline();
  rc |= run_mergedesk();
  rc |= run_buzzbank();
  rc |= run_currentboard();
  std::printf("agent_c ( the live desks ): 4 projects, %s\n",
              rc == 0 ? "0 failed" : "FAILED");
  return rc;
}

// the four factories ( the judged axis : the apps themselves )
inline std::vector<std::pair<const char *, tui_app_t>>
make_agent_c_apps() noexcept {
  return {std::pair<const char *, tui_app_t>{"poleline", make_poleline_app()},
          std::pair<const char *, tui_app_t>{"mergedesk", make_mergedesk_app()},
          std::pair<const char *, tui_app_t>{"buzzbank", make_buzzbank_app()},
          std::pair<const char *, tui_app_t>{"currentboard",
                                             make_currentboard_app()}};
}

inline constexpr const char *agent_c_game_names[4] = {
    "poleline", "mergedesk", "buzzbank", "currentboard"};

} // namespace mjz::graph_ns::test_ns
#endif // MJZ_TUI_live_agent_c_all_FILE_
