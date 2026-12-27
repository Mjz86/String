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
// agent_g_all.hpp -- THE MENAGERIE ARCADE ( round two : the interactivity
// re-run ) : the four creature games in ONE aggregate . the run face sums
// the four suites ( facts + self-fuzz + the frame audits ) , the factory
// face hands the four interactive apps to the tui_host 's three faces .
#ifndef MJZ_TUI_LIVE_agent_g_all_FILE_
#define MJZ_TUI_LIVE_agent_g_all_FILE_

#include "usage_batcave.hpp"
#include "usage_froghop.hpp"
#include "usage_moledig.hpp"
#include "usage_spiderloom.hpp"

namespace mjz::graph_ns::test_ns {

// the four factories in ONE struct ( the judge 's handle )
struct agent_g_apps_t {
  tui_app_t spiderloom{};
  tui_app_t froghop{};
  tui_app_t batcave{};
  tui_app_t moledig{};
};

inline agent_g_apps_t make_agent_g_apps() {
  return {make_spiderloom_app(), make_froghop_app(), make_batcave_app(),
          make_moledig_app()};
}

inline int run_agent_g_all() noexcept {
  const int rc =
      run_spiderloom() + run_froghop() + run_batcave() + run_moledig();
  std::printf("agent_g_all: the four seats summed -> %d ( 0 = the arcade is "
              "green )\n",
              rc);
  return rc;
}

} // namespace mjz::graph_ns::test_ns
#endif // MJZ_TUI_LIVE_agent_g_all_FILE_
