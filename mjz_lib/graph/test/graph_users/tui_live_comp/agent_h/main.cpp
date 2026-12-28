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
// main.cpp -- THE MUSEUM OF SMALL MACHINES , the playable binary :
//   ( no args )                 the four suites ( facts + fuzz + frames )
//   --game=<name> --live        the tty face at 20 fps
//   --game=<name> --interact=<keys> ( alias --intract )  the piped face
//   --game=<name> --script=<keys>                       the direct face
//   unknown --game              the four names , exit 1
#include "agent_h_all.hpp"

namespace {

using namespace mjz::graph_ns::test_ns;

const char *const k_games[4] = {"camdrum", "elevator", "telegraph",
                                "gumdispenser"};

bool pick_app(const std::string &game, tui_app_t &app) noexcept {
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

void print_games() noexcept {
  std::printf("agent_h games:\n");
  for (const char *g : k_games)
    std::printf("  --game=%s\n", g);
  std::printf("faces: --live | --interact=<keys> | --script=<keys>\n");
}

} // namespace

int main(int argc, char **argv) {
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
  if (game.empty() || !pick_app(game, app)) {
    print_games();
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
  print_games();
  return 1;
}
