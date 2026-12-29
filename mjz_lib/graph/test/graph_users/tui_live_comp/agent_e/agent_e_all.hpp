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

namespace {

using namespace mjz::graph_ns::test_ns;

bool agent_e_starts_with_(const char *arg, const char *prefix,
                          const char *&rest) {
  const size_t n = std::strlen(prefix);
  if (std::strncmp(arg, prefix, n) != 0)
    return false;
  rest = arg + n;
  return true;
}

mjz::graph_ns::test_ns::tui_app_t agent_e_make_game_app_(const char *name) {
  if (std::strcmp(name, "loomtrain") == 0)
    return make_loomtrain_app();
  if (std::strcmp(name, "mistbeds") == 0)
    return make_mistbeds_app();
  if (std::strcmp(name, "pollenguild") == 0)
    return make_pollenguild_app();
  if (std::strcmp(name, "sapmerge") == 0)
    return make_sapmerge_app();
  return tui_app_t{};
}

} // namespace

inline int run_test_graph_users_tui_live_comp_agent_e_agent_e_all(int argc,
                                                                  char **argv) {
  const char *game = nullptr;
  const char *interact = nullptr;
  const char *script = nullptr;
  bool live = false;
  bool bad_flag = false;
  for (int i = 1; i < argc; ++i) {
    const char *rest = nullptr;
    if (agent_e_starts_with_(argv[i], "--game=", rest)) {
      game = rest;
    } else if (agent_e_starts_with_(argv[i], "--interact=", rest) ||
               agent_e_starts_with_(argv[i], "--intract=", rest)) {
      interact = rest;
    } else if (agent_e_starts_with_(argv[i], "--script=", rest)) {
      script = rest;
    } else if (std::strcmp(argv[i], "--live") == 0) {
      live = true;
    } else {
      bad_flag = true;
    }
  }
  if (game) {
    mjz::graph_ns::test_ns::tui_app_t app = agent_e_make_game_app_(game);
    if (!app.step) {
      std::printf("agent_e games: loomtrain mistbeds pollenguild sapmerge\n");
      return 1;
    }
    if (live) {
      mjz::graph_ns::test_ns::tui_host_t host{};
      return host.run_interactive(app, 20);
    }
    if (interact) {
      std::string capture;
      mjz::graph_ns::test_ns::tui_host_t host{};
      host.run_piped(app, std::string(interact), 30, capture);
      std::fwrite(capture.data(), 1, capture.size(), stdout);
      std::fflush(stdout);
      return 0;
    }
    if (script) {
      std::string frames;
      mjz::graph_ns::test_ns::tui_host_t::run_scripted(app, std::string(script),
                                                       30, frames);
      std::fwrite(frames.data(), 1, frames.size(), stdout);
      std::fflush(stdout);
      return 0;
    }
    std::printf("agent_e: --game=%s needs --live / --interact=<keys> / "
                "--script=<keys>\n",
                game);
    return 1;
  }
  if (bad_flag) {
    std::printf("agent_e: unknown flag ( games : loomtrain mistbeds "
                "pollenguild sapmerge )\n");
    return 1;
  }
  return run_agent_e_all();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_TUI_LIVE_agent_e_all_FILE_
