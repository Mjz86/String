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
// agent_b_all.hpp -- THE ABSURD ARITHMETIC BAZAAR ( agent_b , round TWO --
// the interactivity re-run ) : the four LIVE stalls , one per lattice
// class of the star header ( ssa_linear_analysis ) :
//   mediant    THE MEDIANT BAZAAR ( the Stern-Brocot flea-market ) --
//              every price is a fresh-sum : the ADDITIVE class .
//   carousel   THE MODULO CAROUSEL ( the residue merry-go-round ) -- the
//              song of g is a pure power chain : the MULTIPLICATIVE
//              ( mult-by-consts ) class .
//   changedesk THE GREEDY CHANGE DESK ( greedy vs the DP inspector ) --
//              both receipts are coin-sum chains : the ADDITIVE class
//              over constlike coin atoms ( the economy is not in the
//              algebra ) .
//   powder     THE EXPONENT APOTHECARY ( the squaring ladder ) -- the
//              recipe is all x*y products : the POLYNOMIAL class .
#ifndef MJZ_SRC_TUI_LIVE_agent_b_agent_b_all_FILE_
#define MJZ_SRC_TUI_LIVE_agent_b_agent_b_all_FILE_
#include "usage_carousel.hpp"
#include "usage_changedesk.hpp"
#include "usage_mediant.hpp"
#include "usage_powder.hpp"

namespace mjz::graph_ns::test_ns {

// the four factories in judge order
struct agent_b_app_entry_t {
  const char *name{};
  tui_app_t app{};
};

inline std::vector<agent_b_app_entry_t> make_agent_b_apps() {
  std::vector<agent_b_app_entry_t> apps{};
  apps.push_back({"mediant", make_mediant_app()});
  apps.push_back({"carousel", make_carousel_app()});
  apps.push_back({"changedesk", make_changedesk_app()});
  apps.push_back({"powder", make_powder_app()});
  return apps;
}

inline int run_agent_b_all() noexcept {
  int failed = 0;
  {
    const int r = run_mediant();
    std::printf("agent_b: mediant ( the mediant bazaar ) ... %s\n",
                r ? "FAIL" : "ok");
    failed |= r;
  }
  {
    const int r = run_carousel();
    std::printf("agent_b: carousel ( the modulo carousel ) ... %s\n",
                r ? "FAIL" : "ok");
    failed |= r;
  }
  {
    const int r = run_changedesk();
    std::printf("agent_b: changedesk ( the greedy change desk ) ... %s\n",
                r ? "FAIL" : "ok");
    failed |= r;
  }
  {
    const int r = run_powder();
    std::printf("agent_b: powder ( the exponent apothecary ) ... %s\n",
                r ? "FAIL" : "ok");
    failed |= r;
  }
  std::printf("agent_b: 4 live stalls ( mediant , carousel , changedesk , "
              "powder ) , %s\n",
              failed ? "FAILED" : "all green");
  return failed;
}

} // namespace mjz::graph_ns::test_ns
#endif // MJZ_SRC_TUI_LIVE_agent_b_agent_b_all_FILE_
