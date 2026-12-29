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
// the interactive-competition gallery ( the 2d11cb4 re-run : eight
// agents x four projects over the a80cb75 interactive host -- the
// io string carries the input in + the frame out , the internal state
// rides the std :: function captures ) . the apps live in the agent
// folders , every frame 24x80 CSI-clean . the three-line driver ( the
// standing pattern , the absolute include , NO -I flags , call
// run_tui_inter_apps ) :
//   --list                          the thirty-two names
//   --script <name> <keys> [settle] the deterministic scripted drive
//                                   ( the capture / CI face )
//   --piped <name> <keys>           the two-queue end-to-end face
//   --interactive <name> [fps]      the live tty face ( the termios
//                                   raw mode , the stdin pump + the
//                                   stdout sink threads )
// the battery face is run_tui_inter_suite ( ) -- the eight agents '
// aggregates in one verdict . the judge 's round is JUDGMENT.md .
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_apps_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_apps_FILE_

#include "../../tui_host.hpp"
#include "agent_a/agent_a_all.hpp"
#include "agent_b/agent_b_all.hpp"
#include "agent_c/agent_c_all.hpp"
#include "agent_d/agent_d_all.hpp"
#include "agent_e/agent_e_all.hpp"
#include "agent_f/agent_f_all.hpp"
#include "agent_g/agent_g_all.hpp"
#include "agent_h/agent_h_all.hpp"

namespace mjz::graph_ns::test_ns {
namespace tui_inter_apps_ns {

using namespace mjz::graph_ns::test_ns;

struct app_face_t {
  const char *name;
  tui_app_t (*make)();
};

#define T(N) {#N, make_##N##_app}

// the thirty-two ( the factories live in the agent folders )
inline const app_face_t apps[] = {
    T(lavachase),  T(gravmire),   T(wyrmrace), T(tidelink),   T(phiq),
    T(pipeloom),   T(spillstage), T(rulefire), T(ringwar),    T(bridgesiege),
    T(tollroad),   T(matchlock),  T(linkops),  T(gridflow),   T(depdoc),
    T(busbank),    T(mazerun),    T(dialock),  T(tilewall),   T(inkstroke),
    T(keylattice), T(gramfold),   T(wordloom), T(cipherloom), T(liverange),
    T(calldom),    T(phiwalk),    T(loopnest), T(crewboard),  T(ferrydeck),
    T(slotbin),    T(pairbay),
};

#undef T

inline const app_face_t *app_of(const char *name) noexcept {
  for (const auto &a : apps)
    if (!std::strcmp(a.name, name))
      return &a;
  return nullptr;
}

inline int run_tui_inter_suite() noexcept {
  int failed = 0;
  failed += run_tui_inter_agent_a();
  failed += run_tui_inter_agent_b();
  failed += run_tui_inter_agent_c();
  failed += run_tui_inter_agent_d();
  failed += run_tui_inter_agent_e();
  failed += run_tui_inter_agent_f();
  failed += run_tui_inter_agent_g();
  failed += run_tui_inter_agent_h();
  std::printf("tui inter : eight agents , %d failed\n", failed);
  return failed;
}

inline int run_tui_inter_apps(int argc, char **argv) noexcept {
  const uintlen_t count = uintlen_t(sizeof(apps) / sizeof(apps[0]));
  if (argc >= 2 && !std::strcmp(argv[1], "--list")) {
    for (const auto &a : apps)
      std::printf("%-14s\n", a.name);
    std::printf("tui inter apps : %llu interactive projects\n",
                (unsigned long long)count);
    return 0;
  }
  if (argc >= 4 && !std::strcmp(argv[1], "--script")) {
    const app_face_t *a = app_of(argv[2]);
    if (!a) {
      std::printf("tui inter apps : unknown project '%s' ( try --list )\n",
                  argv[2]);
      return 2;
    }
    tui_app_t app = a->make();
    std::string frames{};
    const uintlen_t settle =
        (argc >= 5) ? uintlen_t(std::atoi(argv[4])) : uintlen_t(0);
    const uintlen_t steps =
        tui_host_t::run_scripted(app, argv[3], settle, frames);
    const std::size_t last = frames.rfind("\x1b[2J\x1b[H");
    std::printf("%s", last == std::string::npos ? frames.c_str()
                                                : frames.c_str() + last);
    std::printf("tui inter apps : %s scripted %llu steps\n", a->name,
                (unsigned long long)steps);
    return 0;
  }
  if (argc >= 4 && !std::strcmp(argv[1], "--piped")) {
    const app_face_t *a = app_of(argv[2]);
    if (!a) {
      std::printf("tui inter apps : unknown project '%s' ( try --list )\n",
                  argv[2]);
      return 2;
    }
    tui_host_t host{};
    tui_app_t app = a->make();
    std::string capture{};
    const uintlen_t steps = host.run_piped(app, argv[3], 2, capture);
    const std::size_t last = capture.rfind("\x1b[2J\x1b[H");
    std::printf("%s", last == std::string::npos ? capture.c_str()
                                                : capture.c_str() + last);
    std::printf("tui inter apps : %s piped %llu steps , %llu bytes through "
                "both queues\n",
                a->name, (unsigned long long)steps,
                (unsigned long long)capture.size());
    return 0;
  }
  if (argc >= 3 && !std::strcmp(argv[1], "--interactive")) {
    const app_face_t *a = app_of(argv[2]);
    if (!a) {
      std::printf("tui inter apps : unknown project '%s' ( try --list )\n",
                  argv[2]);
      return 2;
    }
    tui_host_t host{};
    tui_app_t app = a->make();
    const uintlen_t fps = (argc >= 4) ? uintlen_t(std::atoi(argv[3])) : 20;
    const int r = host.run_interactive(app, fps);
    if (r == 2)
      std::printf("tui inter apps : %s needs a tty ( try --script or "
                  "--piped for the CI faces )\n",
                  a->name);
    return r;
  }
  std::printf("tui inter apps : try --list / --script <name> <keys> [settle] "
              "/ --piped <name> <keys> / --interactive <name> [fps]\n");
  return 2;
}

} // namespace tui_inter_apps_ns

using tui_inter_apps_ns::run_tui_inter_apps;
using tui_inter_apps_ns::run_tui_inter_suite;

} // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_tui_inter_tui_inter_apps(int argc,
                                                         char **argv) {
  (void)argc;
  (void)argv;
  return run_tui_inter_suite();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_apps_FILE_
