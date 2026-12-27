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
// main.cpp -- THE GREENHOUSE CONSERVATORY , agent_e 's playable binary :
//   ( no args )                    -> the four suites ( facts + fuzz )
//   --game=<name> --live           -> the tty face at 20 fps
//   --game=<name> --interact=<k>  -> run_piped ( the two-queue face ) ,
//                                    the capture printed to stdout
//   --game=<name> --intract=<k>   -> the alias
//   --game=<name> --script=<k>    -> run_scripted , the frames printed
//   unknown --game                -> the four names , exit 1
#include "agent_e_all.hpp"

namespace {

using namespace mjz::graph_ns::test_ns;

bool starts_with(const char *arg, const char *prefix, const char *&rest) {
  const size_t n = std::strlen(prefix);
  if (std::strncmp(arg, prefix, n) != 0)
    return false;
  rest = arg + n;
  return true;
}

mjz::graph_ns::test_ns::tui_app_t make_game_app(const char *name) {
  if (std::strcmp(name, "loomtrain") == 0)
    return make_loomtrain_app();
  if (std::strcmp(name, "mistbeds") == 0)
    return make_mistbeds_app();
  if (std::strcmp(name, "pollenguild") == 0)
    return make_pollenguild_app();
  if (std::strcmp(name, "sapmerge") == 0)
    return make_sapmerge_app();
  return tui_app_t{};
}

} // namespace

int main(int argc, char **argv) {
  const char *game = nullptr;
  const char *interact = nullptr;
  const char *script = nullptr;
  bool live = false;
  bool bad_flag = false;
  for (int i = 1; i < argc; ++i) {
    const char *rest = nullptr;
    if (starts_with(argv[i], "--game=", rest)) {
      game = rest;
    } else if (starts_with(argv[i], "--interact=", rest) ||
               starts_with(argv[i], "--intract=", rest)) {
      interact = rest;
    } else if (starts_with(argv[i], "--script=", rest)) {
      script = rest;
    } else if (std::strcmp(argv[i], "--live") == 0) {
      live = true;
    } else {
      bad_flag = true;
    }
  }
  if (game) {
    mjz::graph_ns::test_ns::tui_app_t app = make_game_app(game);
    if (!app.step) {
      std::printf("agent_e games: loomtrain mistbeds pollenguild sapmerge\n");
      return 1;
    }
    if (live) {
      mjz::graph_ns::test_ns::tui_host_t host{};
      return host.run_interactive(app, 20);
    }
    if (interact) {
      std::string capture;
      mjz::graph_ns::test_ns::tui_host_t host{};
      host.run_piped(app, std::string(interact), 30, capture);
      std::fwrite(capture.data(), 1, capture.size(), stdout);
      std::fflush(stdout);
      return 0;
    }
    if (script) {
      std::string frames;
      mjz::graph_ns::test_ns::tui_host_t::run_scripted(app, std::string(script),
                                                       30, frames);
      std::fwrite(frames.data(), 1, frames.size(), stdout);
      std::fflush(stdout);
      return 0;
    }
    std::printf("agent_e: --game=%s needs --live / --interact=<keys> / "
                "--script=<keys>\n",
                game);
    return 1;
  }
  if (bad_flag) {
    std::printf("agent_e: unknown flag ( games : loomtrain mistbeds "
                "pollenguild sapmerge )\n");
    return 1;
  }
  return run_agent_e_all();
}
