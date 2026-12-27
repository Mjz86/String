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
// main.cpp -- THE TELEGRAPH SIGNAL OFFICE , the playable face :
//   ( no args )                  -> run_agent_c_all ( ) -- the four suites
//   --game=<name> --live         -> the tty face ( run_interactive , 20 )
//   --game=<name> --interact / --intract=<keys>
//                                 -> run_piped ( keys , 30 ) + the capture
//   --game=<name> --script=<keys> -> run_scripted ( keys , 30 ) + frames
//   unknown --game               -> print the four names , exit 1
#include "agent_c_all.hpp"

using namespace mjz::graph_ns::test_ns;

static tui_app_t pick_app(const std::string &name, bool &ok) noexcept {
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

int main(int argc, char **argv) {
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
  const tui_app_t app = pick_app(game, ok);
  if (!ok) {
    std::printf("unknown game '%s' -- the office runs:\n", game.c_str());
    for (const char *name : agent_c_game_names)
      std::printf("  %s\n", name);
    return 1;
  }
  if (live) {
    tui_app_t live_app = pick_app(game, ok);
    tui_host_t host{};
    return host.run_interactive(live_app, 20);
  }
  if (!interact.empty()) {
    tui_app_t piped_app = pick_app(game, ok);
    tui_host_t host{};
    std::string capture;
    host.run_piped(piped_app, interact, 30, capture);
    std::fwrite(capture.data(), 1, capture.size(), stdout);
    return 0;
  }
  if (!script.empty()) {
    tui_app_t scripted_app = pick_app(game, ok);
    std::string frames;
    tui_host_t::run_scripted(scripted_app, script, 30, frames);
    std::fwrite(frames.data(), 1, frames.size(), stdout);
    return 0;
  }
  return run_agent_c_all();
}
