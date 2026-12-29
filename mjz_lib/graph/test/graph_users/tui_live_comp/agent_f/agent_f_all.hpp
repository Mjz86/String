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
// agent_f_all.hpp -- THE FOUNDRY & ASSAY OFFICE 's round-TWO aggregate :
// the four INTERACTIVE games in one header ( the one-TU gate ) . the
// guard prefixes r disjoint : ab_ / fg_ / sb_ / ar_ . the judged axis
// this round is INTERACTIVITY -- every game answers its keys , the input
// bytes mutate the closure-carried state , and the state effects the
// 24x80 frame on the very next step .
#ifndef MJZ_TUI_LIVE_agent_f_all_FILE_
#define MJZ_TUI_LIVE_agent_f_all_FILE_
#include "usage_alloybench.hpp"
#include "usage_annealrota.hpp"
#include "usage_fluegate.hpp"
#include "usage_shardbench.hpp"

namespace mjz::graph_ns::test_ns {

// the four playable seats .
inline constexpr const char *agent_f_game_names[4] = {
    "alloybench", "fluegate", "shardbench", "annealrota"};

// the four factories in ONE struct -- every app is a fresh closure with
// its own carried state ( cause : the keys ; effect : the frame ) .
struct agent_f_apps_t {
  tui_app_t alloybench{};
  tui_app_t fluegate{};
  tui_app_t shardbench{};
  tui_app_t annealrota{};
};

inline agent_f_apps_t make_agent_f_apps() noexcept {
  agent_f_apps_t apps{};
  apps.alloybench = make_alloybench_app();
  apps.fluegate = make_fluegate_app();
  apps.shardbench = make_shardbench_app();
  apps.annealrota = make_annealrota_app();
  return apps;
}

inline tui_app_t make_agent_f_app(const std::string &name, bool &ok) noexcept {
  ok = true;
  if (name == "alloybench")
    return make_alloybench_app();
  if (name == "fluegate")
    return make_fluegate_app();
  if (name == "shardbench")
    return make_shardbench_app();
  if (name == "annealrota")
    return make_annealrota_app();
  ok = false;
  return tui_app_t{};
}

// the four suites ( the round-one bar : facts + self-fuzz + the
// 12-frame audits ) .
inline int run_agent_f_all() noexcept {
  int fails = 0;
  fails += run_alloybench() != 0;
  fails += run_fluegate() != 0;
  fails += run_shardbench() != 0;
  fails += run_annealrota() != 0;
  std::printf("agent_f_all: %d of 4 suites failed\n", fails);
  return fails == 0 ? 0 : 1;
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

inline int run_test_graph_users_tui_live_comp_agent_f_agent_f_all(int argc,
                                                                  char **argv) {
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
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_TUI_LIVE_agent_f_all_FILE_
