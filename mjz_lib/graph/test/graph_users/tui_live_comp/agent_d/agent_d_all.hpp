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
// agent_d_all.hpp -- THE CARTOGRAPHER'S GARRET , ROUND TWO ( the live
// re-run ) : the aggregate . four desks , every one a REAL app whose
// state rides the closure 's captures and whose cloth re-folds on every
// keypress :
//   trianglenet -- the lattice desk ( ssa_linear_analysis.hpp : the
//                  def-use lattice cloth , make + make_oracle + the
//                  removal-dominance brute , re-folded live )
//   atlasfolio -- the ferryweb desk ( opt/mst.hpp : the kruskal /
//                 prim / boruvka trio over the live weighted CSR )
//   stormward  -- the pass desk ( dsu.hpp : the open-pass census +
//                 the flood clock over the sealed ridge )
//   graticule  -- the coloring desk ( color.hpp : the greedy brush +
//                 the chordal brush over the live CSR )
#ifndef MJZ_SRC_TUI_LIVE_AGENT_D_ALL_FILE_
#define MJZ_SRC_TUI_LIVE_AGENT_D_ALL_FILE_
#include "usage_atlasfolio.hpp"
#include "usage_graticule.hpp"
#include "usage_stormward.hpp"
#include "usage_trianglenet.hpp"

//
namespace mjz::graph_ns::test_ns {

/* the four suites ( the round-one bar : pinned facts + the self-fuzz
   differential + the frame audit ) */
inline int run_agent_d_all() noexcept {
  int failed = 0;
  const int tri = run_trianglenet();
  std::printf("agent_d: trianglenet ( the lattice desk ) ... %s\n",
              tri ? "FAIL" : "ok");
  failed |= tri;
  const int fol = run_atlasfolio();
  std::printf("agent_d: atlasfolio ( the ferryweb desk ) ... %s\n",
              fol ? "FAIL" : "ok");
  failed |= fol;
  const int ward = run_stormward();
  std::printf("agent_d: stormward ( the pass desk ) ... %s\n",
              ward ? "FAIL" : "ok");
  failed |= ward;
  const int grat = run_graticule();
  std::printf("agent_d: graticule ( the coloring desk ) ... %s\n",
              grat ? "FAIL" : "ok");
  failed |= grat;
  std::printf("agent_d: 4 desks ( trianglenet , atlasfolio , stormward ,"
              " graticule ) , %s\n",
              failed ? "FAILED" : "all green");
  return failed;
}

/* the four factories : every app IS a real std::function-carried state
   ( the cause-and-effect law : the input bytes mutate the state , the
   state effects the frame ) */
struct agent_d_apps_t {
  std::array<tui_app_t, 4> apps{};
  std::array<const char *, 4> names{"trianglenet", "atlasfolio", "stormward",
                                    "graticule"};
};

inline agent_d_apps_t make_agent_d_apps() noexcept {
  agent_d_apps_t ret{};
  ret.apps[0] = make_trianglenet_app();
  ret.apps[1] = make_atlasfolio_app();
  ret.apps[2] = make_stormward_app();
  ret.apps[3] = make_graticule_app();
  return ret;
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

inline int run_test_graph_users_tui_live_comp_agent_d_agent_d_all(int argc,
                                                                  char **argv) {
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
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_TUI_LIVE_AGENT_D_ALL_FILE_
