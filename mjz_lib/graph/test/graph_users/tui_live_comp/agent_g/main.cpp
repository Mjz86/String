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
// main.cpp -- THE MENAGERIE ARCADE 's playable binary ( agent_g , the
// round-two interactivity re-run ) :
//   ( no args )                     -> the four suites ( run_agent_g_all )
//   --game=<name> --live            -> the tty face ( 20 fps , q quits )
//   --game=<name> --interact=<keys> ( alias --intract ) -> run_piped ,
//                                      the capture printed to stdout
//   --game=<name> --script=<keys>   -> run_scripted , the frames printed
//   unknown --game                  -> the four names , exit 1
#include "agent_g_all.hpp"

namespace {

using mjz::graph_ns::test_ns::tui_app_t;
using mjz::graph_ns::test_ns::tui_host_t;

const char *const k_games[4] = {"spiderloom", "froghop", "batcave", "moledig"};

int print_games() noexcept {
  std::printf("agent_g games: %s %s %s %s\n", k_games[0], k_games[1],
              k_games[2], k_games[3]);
  std::printf("usage: main [--game=<name> --live | --interact=<keys> | "
              "--script=<keys>]\n");
  return 1;
}

bool pick_game(const std::string &game, tui_app_t &app) noexcept {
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

int main(int argc, char **argv) {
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
      return print_games();
    else
      return print_games();
  }
  if (game.empty()) {
    if (!live && !want_interact && !want_script)
      return mjz::graph_ns::test_ns::run_agent_g_all();
    return print_games();
  }
  tui_app_t app{};
  if (!pick_game(game, app))
    return print_games();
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
