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
// agent_a_all.hpp -- THE CLOCKWORK ORRERY ( agent_a , round TWO -- the
// interactivity re-run ) : the four consoles , one per graph family :
//   planetlattice PLANETLATTICE , the gear-class lattice console -- the
//                   lattice sweep ( ssa_linear_analysis.hpp , the round 's
//                   bonus seat ) re-runs over the drive train every step .
//   fuseewind     FUSEEWIND , the chain-barrel balance duel -- the fresh
//                   dijkstra ( dijkstra.hpp ) re-prices the fusee line .
//   tidebell      TIDEBELL , the harbor tide lock -- the fresh DSU
//                   ( dsu.hpp ) re-partitions the coves every tide .
//   syzygy        SYZYGY , the eclipse train -- the fresh SCC
//                   ( scc_components.hpp ) re-bodies the dial every beat .
#ifndef MJZ_SRC_TUI_LIVE_agent_a_agent_a_all_FILE_
#define MJZ_SRC_TUI_LIVE_agent_a_agent_a_all_FILE_
#include "usage_fuseewind.hpp"
#include "usage_planetlattice.hpp"
#include "usage_syzygy.hpp"
#include "usage_tidebell.hpp"

namespace mjz::graph_ns::test_ns {

// the four factories in judge order
struct agent_a_app_entry_t {
  const char *name{};
  tui_app_t app{};
};

inline std::vector<agent_a_app_entry_t> make_agent_a_apps() {
  std::vector<agent_a_app_entry_t> apps{};
  apps.push_back({"planetlattice", make_planetlattice_app()});
  apps.push_back({"fuseewind", make_fuseewind_app()});
  apps.push_back({"tidebell", make_tidebell_app()});
  apps.push_back({"syzygy", make_syzygy_app()});
  return apps;
}

inline int run_agent_a_all() noexcept {
  int failed = 0;
  {
    const int r = run_planetlattice();
    std::printf("agent_a: planetlattice ( the lattice console ) ... %s\n",
                r ? "FAIL" : "ok");
    failed |= r;
  }
  {
    const int r = run_fuseewind();
    std::printf("agent_a: fuseewind ( the balance duel ) ... %s\n",
                r ? "FAIL" : "ok");
    failed |= r;
  }
  {
    const int r = run_tidebell();
    std::printf("agent_a: tidebell ( the tide lock ) ... %s\n",
                r ? "FAIL" : "ok");
    failed |= r;
  }
  {
    const int r = run_syzygy();
    std::printf("agent_a: syzygy ( the eclipse train ) ... %s\n",
                r ? "FAIL" : "ok");
    failed |= r;
  }
  std::printf("agent_a: 4 live consoles ( planetlattice , fuseewind , "
              "tidebell , syzygy ) , %s\n",
              failed ? "FAILED" : "all green");
  return failed;
}

} // namespace mjz::graph_ns::test_ns
#endif // MJZ_SRC_TUI_LIVE_agent_a_agent_a_all_FILE_
