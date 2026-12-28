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
// agent_h_all.hpp -- THE MUSEUM OF SMALL MACHINES , round two : the
// interactivity wing -- the four live exhibits ( the pinned drum , the
// bridgehouse elevator , the telegraph key , the gum dispenser ) as one
// ticket , plus the four app factories for the playable main .
#ifndef MJZ_TUI_LIVE_agent_h_all_FILE_
#define MJZ_TUI_LIVE_agent_h_all_FILE_
#include "usage_camdrum.hpp"
#include "usage_elevator.hpp"
#include "usage_gumdispenser.hpp"
#include "usage_telegraph.hpp"

namespace mjz::graph_ns::test_ns {

// the four factories at one call : every app is a closure carrying its own
// machine state , every step eats the input chunk ( possibly empty ) and
// appends the 24x80 frame into the same io string .
struct agent_h_apps_t {
  tui_app_t camdrum{};
  tui_app_t elevator{};
  tui_app_t telegraph{};
  tui_app_t gumdispenser{};
};

inline agent_h_apps_t make_agent_h_apps() noexcept {
  agent_h_apps_t apps{};
  apps.camdrum = make_camdrum_app();
  apps.elevator = make_elevator_app();
  apps.telegraph = make_telegraph_app();
  apps.gumdispenser = make_gumdispenser_app();
  return apps;
}

// the ticket : every machine 's suite runs in the one TU -- pinned facts ,
// the LCG self-fuzz differentials , the 12-frame audits -- 0 fails or the
// exit tells .
inline int run_agent_h_all() noexcept {
  int fails = 0;
  fails += run_camdrum();
  fails += run_elevator();
  fails += run_telegraph();
  fails += run_gumdispenser();
  std::printf("agent_h: 4 machines, %d failed\n", fails ? fails : 0);
  return fails ? 1 : 0;
}

} // namespace mjz::graph_ns::test_ns
#endif // MJZ_TUI_LIVE_agent_h_all_FILE_
