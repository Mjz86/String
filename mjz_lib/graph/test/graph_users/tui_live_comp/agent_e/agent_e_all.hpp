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
// agent_e_all -- THE GREENHOUSE CONSERVATORY 's round-two aggregate : the
// four interactive games in ONE header ( the one-TU gate ) . the guard
// prefixes r disjoint : loomtrain_ / mistbeds_ / pollenguild_ /
// sapmerge_ ride in their own detail namespaces .
#ifndef MJZ_TUI_LIVE_agent_e_all_FILE_
#define MJZ_TUI_LIVE_agent_e_all_FILE_
#include "usage_loomtrain.hpp"
#include "usage_mistbeds.hpp"
#include "usage_pollenguild.hpp"
#include "usage_sapmerge.hpp"

namespace mjz::graph_ns::test_ns {

// the four game suites ( facts + self-fuzz , the round-one bar ) :
inline int run_loomtrain() noexcept {
  return int(run_loomtrain_facts() ? 0 : 1) |
         run_loomtrain_selffuzz(300, 0xE11EULL);
}

inline int run_mistbeds() noexcept {
  return int(run_mistbeds_facts() ? 0 : 1) |
         run_mistbeds_selffuzz(300, 0x51B2DULL);
}

inline int run_pollenguild() noexcept {
  return int(run_pollenguild_facts() ? 0 : 1) |
         run_pollenguild_selffuzz(300, 0x9017DULL);
}

inline int run_sapmerge() noexcept {
  return int(run_sapmerge_facts() ? 0 : 1) |
         run_sapmerge_selffuzz(300, 0x5A971ULL);
}

inline int run_agent_e_all() noexcept {
  int failed = 0;
  const int loom = run_loomtrain();
  std::printf("agent_e: loomtrain ( the lattice dyer ) ... %s\n",
              loom ? "FAIL" : "ok");
  failed |= loom;
  const int mist = run_mistbeds();
  std::printf("agent_e: mistbeds ( the valve grid ) ... %s\n",
              mist ? "FAIL" : "ok");
  failed |= mist;
  const int guild = run_pollenguild();
  std::printf("agent_e: pollenguild ( the clump wheel ) ... %s\n",
              guild ? "FAIL" : "ok");
  failed |= guild;
  const int sap = run_sapmerge();
  std::printf("agent_e: sapmerge ( the sap union ) ... %s\n",
              sap ? "FAIL" : "ok");
  failed |= sap;
  std::printf("agent_e: 4 games ( loomtrain , mistbeds , pollenguild , "
              "sapmerge ) , %s\n",
              failed ? "FAILED" : "all green");
  return failed;
}

// the four app factories in ONE bundle ( the live faces 's entry ) :
struct agent_e_apps_t {
  tui_app_t loomtrain{};
  tui_app_t mistbeds{};
  tui_app_t pollenguild{};
  tui_app_t sapmerge{};
};

inline agent_e_apps_t make_agent_e_apps() noexcept {
  agent_e_apps_t apps{};
  apps.loomtrain = make_loomtrain_app();
  apps.mistbeds = make_mistbeds_app();
  apps.pollenguild = make_pollenguild_app();
  apps.sapmerge = make_sapmerge_app();
  return apps;
}

inline constexpr const char *agent_e_game_names[4] = {
    "loomtrain", "mistbeds", "pollenguild", "sapmerge"};

} // namespace mjz::graph_ns::test_ns
#endif // MJZ_TUI_LIVE_agent_e_all_FILE_
