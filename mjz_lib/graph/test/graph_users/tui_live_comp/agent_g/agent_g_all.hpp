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
// agent_g_all.hpp -- THE MENAGERIE ARCADE ( round two : the interactivity
// re-run ) : the four creature games in ONE aggregate . the run face sums
// the four suites ( facts + self-fuzz + the frame audits ) , the factory
// face hands the four interactive apps to the tui_host 's three faces .
#ifndef MJZ_TUI_LIVE_agent_g_all_FILE_
#define MJZ_TUI_LIVE_agent_g_all_FILE_

#include "usage_batcave.hpp"
#include "usage_froghop.hpp"
#include "usage_moledig.hpp"
#include "usage_spiderloom.hpp"

namespace mjz::graph_ns::test_ns {

// the four factories in ONE struct ( the judge 's handle )
struct agent_g_apps_t {
  tui_app_t spiderloom{};
  tui_app_t froghop{};
  tui_app_t batcave{};
  tui_app_t moledig{};
};

inline agent_g_apps_t make_agent_g_apps() {
  return {make_spiderloom_app(), make_froghop_app(), make_batcave_app(),
          make_moledig_app()};
}

inline int run_agent_g_all() noexcept {
  const int rc =
      run_spiderloom() + run_froghop() + run_batcave() + run_moledig();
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
// THE PLAYABLE FRONT DOOR ( the retired main.cpp 's whole
// post-include section , verbatim -- the author 's dd96ef2
// ask : no cpp files in the header-only repo ) : the helper
// section below + the dispatch inside the entry . no args =
// the agent 's suites ; --game=<name> --live /
// --interact=<keys> / --script=<keys> the app faces .

namespace {

using mjz::graph_ns::test_ns::tui_app_t;
using mjz::graph_ns::test_ns::tui_host_t;

const char *const agent_g_k_games_[4] = {"spiderloom", "froghop", "batcave",
                                         "moledig"};

int agent_g_print_games_() noexcept {
  std::printf("agent_g games: %s %s %s %s\n", agent_g_k_games_[0],
              agent_g_k_games_[1], agent_g_k_games_[2], agent_g_k_games_[3]);
  std::printf("usage: main [--game=<name> --live | --interact=<keys> | "
              "--script=<keys>]\n");
  return 1;
}

bool agent_g_pick_game_(const std::string &game, tui_app_t &app) noexcept {
  if (game == "spiderloom")
    app = mjz::graph_ns::test_ns::make_spiderloom_app();
  else if (game == "froghop")
    app = mjz::graph_ns::test_ns::make_froghop_app();
  else if (game == "batcave")
    app = mjz::graph_ns::test_ns::make_batcave_app();
  else if (game == "moledig")
    app = mjz::graph_ns::test_ns::make_moledig_app();
  else
    return false;
  return true;
}

} // namespace

inline int run_test_graph_users_tui_live_comp_agent_g_agent_g_all(int argc,
                                                                  char **argv) {
  std::string game{};
  std::string interact{};
  std::string script{};
  bool live = false;
  bool want_interact = false;
  bool want_script = false;
  for (int i = 1; i < argc; ++i) {
    const std::string a = argv[i];
    if (a.rfind("--game=", 0) == 0)
      game = a.substr(7);
    else if (a.rfind("--interact=", 0) == 0) {
      interact = a.substr(11);
      want_interact = true;
    } else if (a.rfind("--intract=", 0) == 0) {
      interact = a.substr(10);
      want_interact = true;
    } else if (a.rfind("--script=", 0) == 0) {
      script = a.substr(9);
      want_script = true;
    } else if (a == "--live")
      live = true;
    else if (a == "-h" || a == "--help")
      return agent_g_print_games_();
    else
      return agent_g_print_games_();
  }
  if (game.empty()) {
    if (!live && !want_interact && !want_script)
      return mjz::graph_ns::test_ns::run_agent_g_all();
    return agent_g_print_games_();
  }
  tui_app_t app{};
  if (!agent_g_pick_game_(game, app))
    return agent_g_print_games_();
  if (live) {
    tui_host_t host{};
    return host.run_interactive(app, 20);
  }
  if (want_interact) {
    tui_host_t host{};
    std::string capture{};
    std::ignore = host.run_piped(app, interact, 30, capture);
    std::fwrite(capture.data(), 1, capture.size(), stdout);
    return 0;
  }
  if (want_script) {
    std::string frames{};
    std::ignore = tui_host_t::run_scripted(app, script, 30, frames);
    std::fwrite(frames.data(), 1, frames.size(), stdout);
    return 0;
  }
  // --game=<name> alone : that game 's own suite
  if (game == "spiderloom")
    return mjz::graph_ns::test_ns::run_spiderloom();
  if (game == "froghop")
    return mjz::graph_ns::test_ns::run_froghop();
  if (game == "batcave")
    return mjz::graph_ns::test_ns::run_batcave();
  return mjz::graph_ns::test_ns::run_moledig();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_TUI_LIVE_agent_g_all_FILE_
