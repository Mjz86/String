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
// agent_h_all.hpp -- AGENT H , THE NIGHT CIVIC ATLAS : the four consoles ,
// one per graph kernel :
//   hearsay  RUMORMILL , the court rumor flood -- the fresh multi-source
//              BFS ( search.hpp ) drains each ranked gossip 's flood fully
//              before the next seeds over the live hall grid .
//   peckorder  PECKORDER , the aviary coop painter -- the fresh greedy
//              painter ( color.hpp ) walks the live peck order over the
//              feud graph , lowest free coop each bird .
//   redtape    REDTAPE , the records-office stamp desk -- the fresh cohort
//              toposort ( toposort.hpp ) rides the feeds out in kahn waves
//              and sticks cycles behind the -1 sentinel .
//   turnstile  TURNSTILE , the night metro choke map -- the fresh
//              dominators ( dom.hpp ) crown the gates the depot 's every
//              path passes through over the live one-way track grid .
#ifndef MJZ_SRC_TUI_IDEA_agent_h_agent_h_all_FILE_
#define MJZ_SRC_TUI_IDEA_agent_h_agent_h_all_FILE_
#include "usage_hearsay.hpp"
#include "usage_peckorder.hpp"
#include "usage_redtape.hpp"
#include "usage_turnstile.hpp"

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace mjz::graph_ns::test_ns {

// the four factories in judge order
struct agent_h_app_entry_t {
  const char *name{};
  tui_app_t app{};
};

inline std::vector<agent_h_app_entry_t> make_agent_h_apps() {
  std::vector<agent_h_app_entry_t> apps{};
  apps.push_back({"hearsay", make_hearsay_app()});
  apps.push_back({"peckorder", make_peckorder_app()});
  apps.push_back({"redtape", make_redtape_app()});
  apps.push_back({"turnstile", make_turnstile_app()});
  return apps;
}

inline int run_agent_h_all() noexcept {
  int failed = 0;
  {
    const int r = run_hearsay();
    std::printf("agent_h: hearsay ( the court rumor flood ) ... %s\n",
                r ? "FAIL" : "ok");
    failed |= r;
  }
  {
    const int r = run_peckorder();
    std::printf("agent_h: peckorder ( the aviary coop painter ) ... %s\n",
                r ? "FAIL" : "ok");
    failed |= r;
  }
  {
    const int r = run_redtape();
    std::printf("agent_h: redtape ( the records-office stamp desk ) ... %s\n",
                r ? "FAIL" : "ok");
    failed |= r;
  }
  {
    const int r = run_turnstile();
    std::printf("agent_h: turnstile ( the night metro choke map ) ... %s\n",
                r ? "FAIL" : "ok");
    failed |= r;
  }
  std::printf("agent_h: 4 live consoles ( hearsay , peckorder , redtape , "
              "turnstile ) , %s\n",
              failed ? "FAILED" : "all green");
  return failed;
}

} // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN + THE PLAYABLE FRONT DOOR : no args = the agent 's
// suites ; --game=<name> --live / --interact=<keys> / --script=<keys> the
// app faces .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_tui_idea_comp_agent_h_agent_h_all(int argc,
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
    return run_agent_h_all();
  const std::vector<agent_h_app_entry_t> apps = make_agent_h_apps();
  int which = -1;
  for (mjz::uintlen_t i = 0; i < apps.size(); ++i)
    if (std::strcmp(game, apps[size_t(i)].name) == 0)
      which = int(i);
  if (which < 0) {
    std::printf("unknown --game=%s\n", game);
    std::printf("THE NIGHT CIVIC ATLAS 's four consoles :");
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
  return run_agent_h_all();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_TUI_IDEA_agent_h_agent_h_all_FILE_
