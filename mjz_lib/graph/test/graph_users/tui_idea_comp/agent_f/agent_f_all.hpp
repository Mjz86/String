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
// agent_f_all.hpp -- AGENT F / THE FEAST AND THE LABYRINTH ( the
// tui_idea_comp round ) : the four consoles , one per graph kernel :
//   stewline    STEWLINE , the cook's dependency bench -- the fresh
//               toposort ( toposort_acyclic.hpp ) re-waves the recipe
//               every step .
//   portcullis  PORTCULLIS , the castle warden puzzle -- the fresh
//               dominator tree ( dom_dominators.hpp ) re-roots the plan
//               every step .
//   banquet     BANQUET , the herald's seating duel -- the fresh greedy
//               coloring ( color.hpp ) re-seats the feud web every
//               step .
//   theseus     THESEUS , the labyrinth gradient -- the fresh BFS field
//               ( search_breadth_first.hpp ) re-prices the maze every
//               step .
#ifndef MJZ_SRC_TUI_IDEA_agent_f_agent_f_all_FILE_
#define MJZ_SRC_TUI_IDEA_agent_f_agent_f_all_FILE_
#include "usage_banquet.hpp"
#include "usage_portcullis.hpp"
#include "usage_stewline.hpp"
#include "usage_theseus.hpp"
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace mjz::graph_ns::test_ns {

// the four factories in judge order
struct agent_f_app_entry_t {
  const char *name{};
  tui_app_t app{};
};

inline std::vector<agent_f_app_entry_t> make_agent_f_apps() {
  std::vector<agent_f_app_entry_t> apps{};
  apps.push_back({"stewline", make_stewline_app()});
  apps.push_back({"portcullis", make_portcullis_app()});
  apps.push_back({"banquet", make_banquet_app()});
  apps.push_back({"theseus", make_theseus_app()});
  return apps;
}

inline int run_agent_f_all() noexcept {
  int failed = 0;
  {
    const int r = run_stewline();
    std::printf("agent_f: stewline ( the dependency bench ) ... %s\n",
                r ? "FAIL" : "ok");
    failed |= r;
  }
  {
    const int r = run_portcullis();
    std::printf("agent_f: portcullis ( the warden puzzle ) ... %s\n",
                r ? "FAIL" : "ok");
    failed |= r;
  }
  {
    const int r = run_banquet();
    std::printf("agent_f: banquet ( the seating duel ) ... %s\n",
                r ? "FAIL" : "ok");
    failed |= r;
  }
  {
    const int r = run_theseus();
    std::printf("agent_f: theseus ( the labyrinth gradient ) ... %s\n",
                r ? "FAIL" : "ok");
    failed |= r;
  }
  std::printf("agent_f: 4 idea consoles ( stewline , portcullis , banquet ,"
              " theseus ) , %s\n",
              failed ? "FAILED" : "all green");
  return failed;
}

} // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
// THE PLAYABLE FRONT DOOR : no args = the agent 's suites ;
// --game=<name> --live / --interact=<keys> / --script=<keys> the faces .
inline int run_test_graph_users_tui_idea_comp_agent_f_agent_f_all(int argc,
                                                                  char **argv) {
  const char *game = nullptr;
  bool live = false;
  const char *interact = nullptr;
  const char *script = nullptr;
  for (int i = 1; i < argc; ++i) {
    const char *a = argv[i];
    if (std::strncmp(a, "--game=", 7) == 0)
      game = a + 7;
    else if (std::strcmp(a, "--live") == 0)
      live = true;
    else if (std::strncmp(a, "--interact=", 11) == 0)
      interact = a + 11;
    else if (std::strncmp(a, "--intract=", 10) == 0)
      interact = a + 10;
    else if (std::strncmp(a, "--script=", 9) == 0)
      script = a + 9;
    else
      std::printf("unknown argument : %s\n", a);
  }
  if (!game)
    return run_agent_f_all();
  const std::vector<agent_f_app_entry_t> apps = make_agent_f_apps();
  int which = -1;
  for (mjz::uintlen_t i = 0; i < apps.size(); ++i)
    if (std::strcmp(game, apps[size_t(i)].name) == 0)
      which = int(i);
  if (which < 0) {
    std::printf("unknown --game=%s\n", game);
    std::printf("THE FEAST AND THE LABYRINTH 's four consoles :");
    for (const auto &entry : apps)
      std::printf(" %s", entry.name);
    std::printf("\n");
    return 1;
  }
  tui_app_t app = apps[size_t(which)].app;
  if (live)
    return tui_host_t{}.run_interactive(app, 20);
  if (interact) {
    std::string capture{};
    tui_host_t host{};
    host.run_piped(app, std::string(interact), 30, capture);
    std::fwrite(capture.data(), 1, capture.size(), stdout);
    return 0;
  }
  if (script) {
    std::string frames{};
    tui_host_t::run_scripted(app, std::string(script), 30, frames);
    std::fwrite(frames.data(), 1, frames.size(), stdout);
    return 0;
  }
  return run_agent_f_all();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_TUI_IDEA_agent_f_agent_f_all_FILE_
