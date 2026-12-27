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
// agent_f_all.hpp -- THE FOUNDRY & ASSAY OFFICE 's round-TWO aggregate :
// the four INTERACTIVE games in one header ( the one-TU gate ) . the
// guard prefixes r disjoint : ab_ / fg_ / sb_ / ar_ . the judged axis
// this round is INTERACTIVITY -- every game answers its keys , the input
// bytes mutate the closure-carried state , and the state effects the
// 24x80 frame on the very next step .
#ifndef MJZ_TUI_LIVE_agent_f_all_FILE_
#define MJZ_TUI_LIVE_agent_f_all_FILE_
#include "usage_alloybench.hpp"
#include "usage_annealrota.hpp"
#include "usage_fluegate.hpp"
#include "usage_shardbench.hpp"

namespace mjz::graph_ns::test_ns {

// the four playable seats .
inline constexpr const char *agent_f_game_names[4] = {
    "alloybench", "fluegate", "shardbench", "annealrota"};

// the four factories in ONE struct -- every app is a fresh closure with
// its own carried state ( cause : the keys ; effect : the frame ) .
struct agent_f_apps_t {
  tui_app_t alloybench{};
  tui_app_t fluegate{};
  tui_app_t shardbench{};
  tui_app_t annealrota{};
};

inline agent_f_apps_t make_agent_f_apps() noexcept {
  agent_f_apps_t apps{};
  apps.alloybench = make_alloybench_app();
  apps.fluegate = make_fluegate_app();
  apps.shardbench = make_shardbench_app();
  apps.annealrota = make_annealrota_app();
  return apps;
}

inline tui_app_t make_agent_f_app(const std::string &name, bool &ok) noexcept {
  ok = true;
  if (name == "alloybench")
    return make_alloybench_app();
  if (name == "fluegate")
    return make_fluegate_app();
  if (name == "shardbench")
    return make_shardbench_app();
  if (name == "annealrota")
    return make_annealrota_app();
  ok = false;
  return tui_app_t{};
}

// the four suites ( the round-one bar : facts + self-fuzz + the
// 12-frame audits ) .
inline int run_agent_f_all() noexcept {
  int fails = 0;
  fails += run_alloybench() != 0;
  fails += run_fluegate() != 0;
  fails += run_shardbench() != 0;
  fails += run_annealrota() != 0;
  std::printf("agent_f_all: %d of 4 suites failed\n", fails);
  return fails == 0 ? 0 : 1;
}

} // namespace mjz::graph_ns::test_ns
#endif // MJZ_TUI_LIVE_agent_f_all_FILE_
