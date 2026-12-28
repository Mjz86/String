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
// main.cpp -- THE FOUNDRY & ASSAY OFFICE 's playable main ( round two :
// the interactivity re-run ) . the four gates :
//   ( no args )                    the four suites ( facts + fuzz +
//                                  the 12-frame audits )
//   --game=<name> --live           the tty face at 20 fps
//   --game=<name> --interact=KEYS ( alias --intract=KEYS ) the piped
//                                  face -- the capture to stdout
//   --game=<name> --script=KEYS    the direct face -- the frames to
//                                  stdout
//   unknown --game                 the four names , exit 1
#include "agent_f_all.hpp"

int main(int argc, char **argv) {
  using namespace mjz::graph_ns::test_ns;
  std::string game{};
  std::string keys{};
  bool live = false;
  bool interact = false;
  bool script = false;
  for (int i = 1; i < argc; ++i) {
    const std::string arg = argv[i];
    if (arg.rfind("--game=", 0) == 0) {
      game = arg.substr(7);
    } else if (arg == "--live") {
      live = true;
    } else if (arg.rfind("--interact=", 0) == 0) {
      interact = true;
      keys = arg.substr(11);
    } else if (arg.rfind("--intract=", 0) == 0) {
      interact = true;
      keys = arg.substr(10);
    } else if (arg.rfind("--script=", 0) == 0) {
      script = true;
      keys = arg.substr(9);
    } else {
      std::printf("unknown arg: %s\n", arg.c_str());
      return 1;
    }
  }
  if (argc == 1)
    return run_agent_f_all();
  if (game.empty()) {
    std::printf("usage: <none> | --game=<name> --live | "
                "--game=<name> --interact=<keys> | --game=<name> "
                "--script=<keys>\n");
    return 1;
  }
  bool ok = false;
  tui_app_t app = make_agent_f_app(game, ok);
  if (!ok) {
    std::printf("unknown --game=%s\nthe four games:\n", game.c_str());
    for (const char *name : agent_f_game_names)
      std::printf("  %s\n", name);
    return 1;
  }
  if (live)
    return tui_host_t{}.run_interactive(app, 20);
  if (interact) {
    std::string capture{};
    tui_host_t{}.run_piped(app, keys, 30, capture);
    std::fwrite(capture.data(), 1, capture.size(), stdout);
    std::fflush(stdout);
    return 0;
  }
  if (script) {
    std::string frames{};
    tui_host_t::run_scripted(app, keys, 30, frames);
    std::fwrite(frames.data(), 1, frames.size(), stdout);
    std::fflush(stdout);
    return 0;
  }
  std::printf("usage: --game=%s [--live | --interact=<keys> | "
              "--script=<keys>]\n",
              game.c_str());
  return 1;
}
