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
// agent_h_all.hpp -- THE MUSEUM OF SMALL MACHINES , round two : the
// interactivity wing -- the four live exhibits ( the pinned drum , the
// bridgehouse elevator , the telegraph key , the gum dispenser ) as one
// ticket , plus the four app factories for the playable main .
#ifndef MJZ_TUI_LIVE_agent_h_all_FILE_
#define MJZ_TUI_LIVE_agent_h_all_FILE_
#include "usage_camdrum.hpp"
#include "usage_elevator.hpp"
#include "usage_gumdispenser.hpp"
#include "usage_telegraph.hpp"

namespace mjz::graph_ns::test_ns {

// the four factories at one call : every app is a closure carrying its own
// machine state , every step eats the input chunk ( possibly empty ) and
// appends the 24x80 frame into the same io string .
struct agent_h_apps_t {
  tui_app_t camdrum{};
  tui_app_t elevator{};
  tui_app_t telegraph{};
  tui_app_t gumdispenser{};
};

inline agent_h_apps_t make_agent_h_apps() noexcept {
  agent_h_apps_t apps{};
  apps.camdrum = make_camdrum_app();
  apps.elevator = make_elevator_app();
  apps.telegraph = make_telegraph_app();
  apps.gumdispenser = make_gumdispenser_app();
  return apps;
}

// the ticket : every machine 's suite runs in the one TU -- pinned facts ,
// the LCG self-fuzz differentials , the 12-frame audits -- 0 fails or the
// exit tells .
inline int run_agent_h_all() noexcept {
  int fails = 0;
  fails += run_camdrum();
  fails += run_elevator();
  fails += run_telegraph();
  fails += run_gumdispenser();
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
// THE PLAYABLE FRONT DOOR ( the retired main.cpp 's whole
// post-include section , verbatim -- the author 's dd96ef2
// ask : no cpp files in the header-only repo ) : the helper
// section below + the dispatch inside the entry . no args =
// the agent 's suites ; --game=<name> --live /
// --interact=<keys> / --script=<keys> the app faces .

namespace {

using namespace mjz::graph_ns::test_ns;

const char *const agent_h_k_games_[4] = {"camdrum", "elevator", "telegraph",
                                         "gumdispenser"};

bool agent_h_pick_app_(const std::string &game, tui_app_t &app) noexcept {
  if (game == "camdrum") {
    app = make_camdrum_app();
    return true;
  }
  if (game == "elevator") {
    app = make_elevator_app();
    return true;
  }
  if (game == "telegraph") {
    app = make_telegraph_app();
    return true;
  }
  if (game == "gumdispenser") {
    app = make_gumdispenser_app();
    return true;
  }
  return false;
}

void agent_h_print_games_() noexcept {
  std::printf("agent_h games:\n");
  for (const char *g : agent_h_k_games_)
    std::printf("  --game=%s\n", g);
  std::printf("faces: --live | --interact=<keys> | --script=<keys>\n");
}

} // namespace

inline int run_test_graph_users_tui_live_comp_agent_h_agent_h_all(int argc,
                                                                  char **argv) {
  std::string game{}, interact{}, script{};
  bool live = false;
  bool face = false;
  for (int i = 1; i < argc; ++i) {
    const std::string a = argv[i];
    if (a.rfind("--game=", 0) == 0) {
      game = a.substr(7);
    } else if (a.rfind("--interact=", 0) == 0) {
      interact = a.substr(11);
      face = true;
    } else if (a.rfind("--intract=", 0) == 0) {
      interact = a.substr(10);
      face = true;
    } else if (a.rfind("--script=", 0) == 0) {
      script = a.substr(9);
      face = true;
    } else if (a == "--live") {
      live = true;
      face = true;
    }
  }
  if (!face && game.empty())
    return run_agent_h_all();
  tui_app_t app{};
  if (game.empty() || !agent_h_pick_app_(game, app)) {
    agent_h_print_games_();
    return 1;
  }
  if (live) {
    tui_host_t host{};
    return host.run_interactive(app, 20);
  }
  if (!interact.empty()) {
    tui_host_t host{};
    std::string capture{};
    host.run_piped(app, interact, 30, capture);
    std::fwrite(capture.data(), 1, capture.size(), stdout);
    return 0;
  }
  if (!script.empty()) {
    std::string frames{};
    tui_host_t::run_scripted(app, script, 30, frames);
    std::fwrite(frames.data(), 1, frames.size(), stdout);
    return 0;
  }
  agent_h_print_games_();
  return 1;
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_TUI_LIVE_agent_h_all_FILE_
