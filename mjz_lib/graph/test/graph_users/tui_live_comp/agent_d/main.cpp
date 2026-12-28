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
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
DEALINGS IN THE SOFTWARE.
*/
// main.cpp -- THE CARTOGRAPHER'S GARRET , ROUND TWO : the playable
// binary . the faces :
//   ( no args )                    -> the four suites ( run_agent_d_all )
//   --game=<name> --live           -> the tty face ( run_interactive 20fps )
//   --game=<name> --interact=<keys> ( alias --intract ) -> the piped face
//                                      ( run_piped settle 30 , the capture
//                                      printed to stdout )
//   --game=<name> --script=<keys>  -> the direct face ( run_scripted settle
//                                      30 , the frames printed )
//   unknown --game                 -> the four game names , exit 1
#include "agent_d_all.hpp"

int main(int argc, char **argv) {
  std::string game{}, interact{}, script{};
  bool live = false;
  for (int i = 1; i < argc; ++i) {
    const std::string a = argv[i];
    if (a.rfind("--game=", 0) == 0)
      game = a.substr(7);
    else if (a == "--live")
      live = true;
    else if (a.rfind("--interact=", 0) == 0)
      interact = a.substr(11);
    else if (a.rfind("--intract=", 0) == 0)
      interact = a.substr(10);
    else if (a.rfind("--script=", 0) == 0)
      script = a.substr(9);
    else {
      std::fprintf(stderr, "agent_d main: unknown argument '%s'\n", a.c_str());
      return 2;
    }
  }
  if (game.empty() && !live && interact.empty() && script.empty())
    return mjz::graph_ns::test_ns::run_agent_d_all();

  const auto apps = mjz::graph_ns::test_ns::make_agent_d_apps();
  int idx = -1;
  for (mjz::uintlen_t i = 0; i < 4; ++i)
    if (game == apps.names[i])
      idx = int(i);
  if (idx < 0) {
    std::printf("agent_d main: unknown --game '%s' -- the four games:\n",
                game.c_str());
    for (mjz::uintlen_t i = 0; i < 4; ++i)
      std::printf("  %s\n", apps.names[i]);
    return 1;
  }
  mjz::graph_ns::test_ns::tui_app_t app = apps.apps[mjz::uintlen_t(idx)];
  if (live) {
    mjz::graph_ns::test_ns::tui_host_t host{};
    return host.run_interactive(app, 20);
  }
  if (!interact.empty()) {
    mjz::graph_ns::test_ns::tui_host_t host{};
    std::string cap{};
    host.run_piped(app, interact, 30, cap);
    std::fwrite(cap.data(), 1, cap.size(), stdout);
    return 0;
  }
  if (!script.empty()) {
    std::string frames{};
    mjz::graph_ns::test_ns::tui_host_t::run_scripted(app, script, 30, frames);
    std::fwrite(frames.data(), 1, frames.size(), stdout);
    return 0;
  }
  // --game=<name> alone : that desk 's own suite
  switch (idx) {
  case 0:
    return mjz::graph_ns::test_ns::run_trianglenet();
  case 1:
    return mjz::graph_ns::test_ns::run_atlasfolio();
  case 2:
    return mjz::graph_ns::test_ns::run_stormward();
  default:
    return mjz::graph_ns::test_ns::run_graticule();
  }
}
