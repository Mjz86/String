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
// group_b_all.hpp -- THE AMENDED FOUR ( group_b , the tui_buddy_comp round )
// : four consoles on four families nobody else focused :
//   roadwright  ROADWRIGHT , the reeve 's day ride -- the fresh dijkstra
//              re-prices the hamlets from the keep every step .
//   emberwake   EMBERWAKE , the night heath -- the multi-root bfs drains the
//              strike list in order , the order is the puzzle .
//   threadrise THREADRISE ( b2 , toposort_acyclic.hpp ) -- the Kahn waves .
//   nightpost  NIGHTPOST ( b2 , deps_query.hpp ) -- the state lattice .
// all four consoles are wired in below ( b2 's two landed last ) .
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_buddy_comp_group_b_group_b_all_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_buddy_comp_group_b_group_b_all_FILE_
#include "usage_emberwake.hpp"
#include "usage_nightpost.hpp"
#include "usage_roadwright.hpp"
#include "usage_threadrise.hpp"

namespace mjz::graph_ns::test_ns {

// the four factories in judge order ( b1 's two first , b2 's two appended )
struct group_b_app_entry_t {
  const char *name{};
  tui_app_t app{};
};

inline std::vector<group_b_app_entry_t> make_group_b_apps() {
  std::vector<group_b_app_entry_t> apps{};
  apps.push_back({"roadwright", make_roadwright_app()});
  apps.push_back({"emberwake", make_emberwake_app()});
  apps.push_back({"threadrise", make_threadrise_app()});
  apps.push_back({"nightpost", make_nightpost_app()});
  return apps;
}

inline int run_group_b_all() noexcept {
  int failed = 0;
  {
    const int r = run_roadwright();
    std::printf("group_b: roadwright ( the day ride ) ... %s\n",
                r ? "FAIL" : "ok");
    failed |= r;
  }
  {
    const int r = run_emberwake();
    std::printf("group_b: emberwake ( the night heath ) ... %s\n",
                r ? "FAIL" : "ok");
    failed |= r;
  }
  {
    const int r = run_threadrise();
    std::printf("group_b: threadrise ( the weaver 's ladder ) ... %s\n",
                r ? "FAIL" : "ok");
    failed |= r;
  }
  {
    const int r = run_nightpost();
    std::printf("group_b: nightpost ( the relay lattice ) ... %s\n",
                r ? "FAIL" : "ok");
    failed |= r;
  }
  std::printf("group_b: the amended four consoles ( roadwright , emberwake , "
              "threadrise , nightpost ) , %s\n",
              failed ? "FAILED" : "all green");
  return failed;
}

} // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN + THE PLAYABLE FRONT DOOR ( the retired main.cpp 's
// whole post-include section , the agent_a_all.hpp shape ) : no args = the
// group 's suites ; --game=<name> --live / --interact=<keys> /
// --script=<keys> the app faces .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int
run_test_graph_users_tui_buddy_comp_group_b_group_b_all(int argc, char **argv) {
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
    return run_group_b_all();
  const std::vector<group_b_app_entry_t> apps = make_group_b_apps();
  int which = -1;
  for (mjz::uintlen_t i = 0; i < apps.size(); ++i)
    if (std::strcmp(game, apps[size_t(i)].name) == 0)
      which = int(i);
  if (which < 0) {
    std::printf("unknown --game=%s\n", game);
    std::printf("group_b 's consoles :");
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
  return run_group_b_all();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_buddy_comp_group_b_group_b_all_FILE_
