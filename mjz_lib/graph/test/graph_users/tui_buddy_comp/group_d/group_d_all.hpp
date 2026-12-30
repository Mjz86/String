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
// group_d_all.hpp -- THE CURRENT ROUND 's aggregate door ( the agent_a_all
// shape ) : make_group_d_apps + run_group_d_all + the --game/--live/
// --interact/--intract/--script doors . the four consoles :
//   depthcrawl  DEPTHCRAWL , the lamplighter 's rope -- the fresh DFS walk
//               ( search_depth_first.hpp ) re-lights the caves every step .
//   whirlpool   WHIRLPOOL , the eddy nursery -- the real loop kernel
//               ( loop.hpp ) re-derives the eddies every step .
//   marionette  MARIONETTE , the string theater -- the real cd kernels
//               ( cd.hpp ) re-rig the control strings every step .
//   letterpress LETTERPRESS , the print shop -- the real dot kernels
//               ( dot.hpp ) re-print the page every step .
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_buddy_comp_group_d_group_d_all_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_buddy_comp_group_d_group_d_all_FILE_
#include "usage_depthcrawl.hpp"
#include "usage_letterpress.hpp"
#include "usage_marionette.hpp"
#include "usage_whirlpool.hpp"

namespace mjz::graph_ns::test_ns {
namespace group_d_all_detail {
using namespace mjz;

struct gd_entry_t {
  const char *name{};
  tui_app_t app{};
};

inline std::vector<gd_entry_t> make_group_d_apps() noexcept {
  std::vector<gd_entry_t> v;
  v.push_back({"depthcrawl", make_depthcrawl_app()});
  v.push_back({"whirlpool", make_whirlpool_app()});
  v.push_back({"marionette", make_marionette_app()});
  v.push_back({"letterpress", make_letterpress_app()});
  return v;
}

inline int run_group_d_all() noexcept {
  int r{};
  r |= run_depthcrawl();
  std::printf("group_d: depthcrawl ( the walk ) ... %s\n", r ? "FAIL" : "ok");
  const int w = run_whirlpool();
  r |= w;
  std::printf("group_d: whirlpool ( the eddy ) ... %s\n", w ? "FAIL" : "ok");
  const int m = run_marionette();
  r |= m;
  std::printf("group_d: marionette ( the hinge ) ... %s\n", m ? "FAIL" : "ok");
  const int l = run_letterpress();
  r |= l;
  std::printf("group_d: letterpress ( the ink ) ... %s\n", l ? "FAIL" : "ok");
  std::printf("group_d: 4 live consoles ( depthcrawl , whirlpool , marionette ,"
              " letterpress ) , %s\n",
              r ? "FAILED" : "all green");
  return r;
}
} // namespace group_d_all_detail

// THE PLAYABLE FRONT DOOR ( the agent_a_all shape ) : no args = the group
// suite ; --game=<name> --live / --interact=<keys> / --script=<keys> the
// app faces .
inline int
run_test_graph_users_tui_buddy_comp_group_d_group_d_all(int argc, char **argv) {
  using namespace group_d_all_detail;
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
    return run_group_d_all();
  const std::vector<gd_entry_t> apps = make_group_d_apps();
  int which = -1;
  for (mjz::uintlen_t i = 0; i < apps.size(); ++i)
    if (std::strcmp(game, apps[size_t(i)].name) == 0)
      which = int(i);
  if (which < 0) {
    std::printf("unknown --game=%s\n", game);
    std::printf("THE CURRENT ROUND 's four consoles :");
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
  return run_group_d_all();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_buddy_comp_group_d_group_d_all_FILE_
