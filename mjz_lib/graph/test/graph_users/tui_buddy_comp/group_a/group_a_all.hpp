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
// group_a_all.hpp -- THE WEAVING ROUND ( group_a , tui_buddy_comp ) : the
// four consoles , one per focus kernel :
//   clanmoot    CLANMOOT , the pact-fire of the twelve hills -- the fresh
//               DSU ( dsu.hpp ) re-partitions the clans every step .
//   bannerloom  BANNERLOOM , the herald 's visit order -- the fresh greedy
//               first-fit ( color.hpp ) re-colors the field every step .
//   whisperway  WHISPERWAY , the bone oracle 's exam -- the fresh
//               reachability checker ( reach.hpp ) re-answers every step .
//   coven       COVEN , the canal city 's secret society -- the fresh SCC
//               partition ( scc_components.hpp ) re-bodies the city every
//               step .
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_buddy_comp_group_a_group_a_all_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_buddy_comp_group_a_group_a_all_FILE_
#include "usage_bannerloom.hpp"
#include "usage_clanmoot.hpp"
#include "usage_coven.hpp"
#include "usage_whisperway.hpp"

namespace mjz::graph_ns::test_ns {

// the four factories in judge order
struct group_a_app_entry_t {
  const char *name{};
  tui_app_t app{};
};

inline std::vector<group_a_app_entry_t> make_group_a_apps() {
  std::vector<group_a_app_entry_t> apps{};
  apps.push_back({"clanmoot", make_clanmoot_app()});
  apps.push_back({"bannerloom", make_bannerloom_app()});
  apps.push_back({"whisperway", make_whisperway_app()});
  apps.push_back({"coven", make_coven_app()});
  return apps;
}

inline int run_group_a_all() noexcept {
  int failed = 0;
  {
    const int r = run_clanmoot();
    std::printf("group_a: clanmoot ( the pact-fire ) ... %s\n",
                r ? "FAIL" : "ok");
    failed |= r;
  }
  {
    const int r = run_bannerloom();
    std::printf("group_a: bannerloom ( the visit order ) ... %s\n",
                r ? "FAIL" : "ok");
    failed |= r;
  }
  {
    const int r = run_whisperway();
    std::printf("group_a: whisperway ( the oracle 's exam ) ... %s\n",
                r ? "FAIL" : "ok");
    failed |= r;
  }
  {
    const int r = run_coven();
    std::printf("group_a: coven ( the secret society ) ... %s\n",
                r ? "FAIL" : "ok");
    failed |= r;
  }
  std::printf("group_a: 4 live consoles ( clanmoot , bannerloom , whisperway ,"
              " coven ) , %s\n",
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
// THE PLAYABLE FRONT DOOR ( the retired main.cpp 's whole
// post-include section , verbatim -- the author 's dd96ef2
// ask : no cpp files in the header-only repo ) : the helper
// section below + the dispatch inside the entry . no args =
// the group 's suites ; --game=<name> --live /
// --interact=<keys> / --script=<keys> the app faces .

inline int
run_test_graph_users_tui_buddy_comp_group_a_group_a_all(int argc, char **argv) {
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
    return run_group_a_all();
  const std::vector<group_a_app_entry_t> apps = make_group_a_apps();
  int which = -1;
  for (mjz::uintlen_t i = 0; i < apps.size(); ++i)
    if (std::strcmp(game, apps[size_t(i)].name) == 0)
      which = int(i);
  if (which < 0) {
    std::printf("unknown --game=%s\n", game);
    std::printf("THE WEAVING ROUND 's four consoles :");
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
  return run_group_a_all();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_buddy_comp_group_a_group_a_all_FILE_
