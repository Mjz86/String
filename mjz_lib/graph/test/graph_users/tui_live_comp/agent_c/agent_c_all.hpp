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

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
// THE PLAYABLE FRONT DOOR ( the retired main.cpp 's whole
// post-include section , verbatim -- the author 's dd96ef2
// ask : no cpp files in the header-only repo ) : the helper
// section below + the dispatch inside the entry . no args =
// the agent 's suites ; --game=<name> --live /
// --interact=<keys> / --script=<keys> the app faces .

using namespace mjz::graph_ns::test_ns;

static tui_app_t agent_c_pick_app_(const std::string &name, bool &ok) noexcept {
  ok = true;
  if (name == "poleline")
    return make_poleline_app();
  if (name == "mergedesk")
    return make_mergedesk_app();
  if (name == "buzzbank")
    return make_buzzbank_app();
  if (name == "currentboard")
    return make_currentboard_app();
  ok = false;
  return tui_app_t{};
}

inline int run_test_graph_users_tui_live_comp_agent_c_agent_c_all(int argc,
                                                                  char **argv) {
  std::string game;
  std::string interact;
  std::string script;
  bool live = false;
  for (int i = 1; i < argc; ++i) {
    const std::string arg(argv[i]);
    if (arg.rfind("--game=", 0) == 0)
      game = arg.substr(7);
    else if (arg == "--live")
      live = true;
    else if (arg.rfind("--interact=", 0) == 0)
      interact = arg.substr(11);
    else if (arg.rfind("--intract=", 0) == 0)
      interact = arg.substr(10);
    else if (arg.rfind("--script=", 0) == 0)
      script = arg.substr(9);
  }
  if (game.empty() && interact.empty() && script.empty() && !live)
    return run_agent_c_all();
  bool ok = false;
  const tui_app_t app = agent_c_pick_app_(game, ok);
  if (!ok) {
    std::printf("unknown game '%s' -- the office runs:\n", game.c_str());
    for (const char *name : agent_c_game_names)
      std::printf("  %s\n", name);
    return 1;
  }
  if (live) {
    tui_app_t live_app = agent_c_pick_app_(game, ok);
    tui_host_t host{};
    return host.run_interactive(live_app, 20);
  }
  if (!interact.empty()) {
    tui_app_t piped_app = agent_c_pick_app_(game, ok);
    tui_host_t host{};
    std::string capture;
    host.run_piped(piped_app, interact, 30, capture);
    std::fwrite(capture.data(), 1, capture.size(), stdout);
    return 0;
  }
  if (!script.empty()) {
    tui_app_t scripted_app = agent_c_pick_app_(game, ok);
    std::string frames;
    tui_host_t::run_scripted(scripted_app, script, 30, frames);
    std::fwrite(frames.data(), 1, frames.size(), stdout);
    return 0;
  }
  return run_agent_c_all();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_TUI_live_agent_c_all_FILE_
