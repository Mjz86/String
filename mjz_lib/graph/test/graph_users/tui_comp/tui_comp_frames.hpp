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
// the 32-project competition gallery ( the a2b2af5 ask : 8 agents x 4
// projects over the graph lib , the fun-to-use competition , the judge
// 's verdict in JUDGMENT.md ) . the renderers live in the agent
// folders , every frame 24 x 80 CSI-clean ( the judge 's audit : 462
// frames , 0 failures ) . the three-line driver ( the standing
// pattern , the absolute include , NO -I flags , call
// run_tui_comp_frames ) :
//   --list                 the thirty-three names
//   --frame <name> <n>    one frame ( the capture / CI face )
//   --play-all [cap]      every project 's frame 0 , then 1 , ...
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_comp_tui_comp_frames_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_comp_tui_comp_frames_FILE_

#include "agent_a/agent_a_all.hpp"
#include "agent_b/agent_b_all.hpp"
#include "agent_c/agent_c_all.hpp"
#include "agent_d/agent_d_all.hpp"
#include "agent_e/agent_e_all.hpp"
#include "agent_f/agent_f_all.hpp"
#include "agent_g/agent_g_all.hpp"
#include "agent_h/agent_h_all.hpp"

namespace mjz::graph_ns::test_ns {
namespace tui_comp_frames_ns {

using namespace mjz::graph_ns::test_ns;

struct frame_face_t {
  const char *name;
  void (*render)(uintlen_t, std::string &);
};

// the thirty-three ( the renderers live in the agent folders , each
// clamps its frame index -- every index up to 13 audited 24x80 )
inline const frame_face_t faces[] = {
    {"rumormill", &tui_rumormill_frame},
    {"bridgekeepers", &tui_bridgekeepers_frame},
    {"wayshrines", &tui_wayshrines_frame},
    {"nightrun", &tui_nightrun_frame},
    {"bfdom", &tui_bfdom_frame},
    {"phiforge", &tui_phiforge_frame},
    {"vncost", &tui_vncost_frame},
    {"livepulse", &tui_livepulse_frame},
    {"magmagopher", &tui_magmagopher_frame},
    {"dominoforge", &tui_dominoforge_frame},
    {"bastionbridge", &tui_bastionbridge_frame},
    {"wolfpine", &tui_wolfpine_frame},
    {"millrace", &tui_millrace_frame},
    {"stormgrid", &tui_stormgrid_frame},
    {"waferline", &tui_waferline_frame},
    {"aqueduct", &tui_aqueduct_frame},
    {"panicfall", &tui_panicfall_frame},
    {"bridgenight", &tui_bridgenight_frame},
    {"dancecard", &tui_dancecard_frame},
    {"nightbus", &tui_nightbus_frame},
    {"gridfeed", &tui_gridfeed_frame},
    {"wordladder", &tui_wordladder_frame},
    {"editdag", &tui_editdag_frame},
    {"cipherrings", &tui_cipherrings_frame},
    {"ripplesheet", &tui_ripplesheet_frame},
    {"domcrypt", &tui_domcrypt_frame},
    {"loopgp", &tui_loopgp_frame},
    {"ringfeud", &tui_ringfeud_frame},
    {"stonegaze", &tui_stonegaze_frame},
    {"skyvalet", &tui_skyvalet_frame},
    {"openoutcry", &tui_openoutcry_frame},
    {"mazerush", &tui_mazerush_frame},
    {"ferryloop", &tui_ferryloop_frame},
};

inline const frame_face_t *face_of(const char *name) noexcept {
  for (const auto &f : faces)
    if (!std::strcmp(f.name, name))
      return &f;
  return nullptr;
}

inline void show_frame(const frame_face_t &f, uintlen_t frame) noexcept {
  std::string out{};
  f.render(frame, out);
  std::printf("%s", out.c_str());
}

inline int run_tui_comp_frames(int argc, char **argv) noexcept {
  const uintlen_t face_count = uintlen_t(sizeof(faces) / sizeof(faces[0]));
  if (argc >= 2 && !std::strcmp(argv[1], "--list")) {
    for (const auto &f : faces)
      std::printf("%-14s\n", f.name);
    std::printf("tui comp frames : %llu projects\n",
                (unsigned long long)face_count);
    return 0;
  }
  if (argc >= 4 && !std::strcmp(argv[1], "--frame")) {
    const frame_face_t *f = face_of(argv[2]);
    if (!f) {
      std::printf("tui comp frames : unknown project '%s' ( try --list )\n",
                  argv[2]);
      return 2;
    }
    unsigned long long parsed = 0;
    if (1 != std::sscanf(argv[3], "%llu", &parsed)) {
      std::printf("tui comp frames : bad frame number '%s'\n", argv[3]);
      return 2;
    }
    show_frame(*f, uintlen_t(parsed));
    return 0;
  }
  if (argc >= 2 && !std::strcmp(argv[1], "--play-all")) {
    const uintlen_t cap =
        (argc >= 3) ? uintlen_t(std::atoi(argv[2])) : uintlen_t(14);
    for (uintlen_t frame = 0; frame < cap; ++frame)
      for (const auto &f : faces) {
        std::printf("\x1b[2J\x1b[H");
        show_frame(f, frame);
        std::printf("press enter for the next -- ");
        (void)!std::getchar();
      }
    return 0;
  }
  std::printf("tui comp frames : try --list / --frame <name> <n> / "
              "--play-all [cap]\n");
  return 2;
}

} // namespace tui_comp_frames_ns

using tui_comp_frames_ns::run_tui_comp_frames;

} // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_tui_comp_tui_comp_frames(int argc,
                                                         char **argv) {
  // no args = the frames battery ( every project 's frames , the
  // ctest face ) ; the flags ( --list / --frame <name> <n> /
  // --play-all [cap] ) pass through verbatim .
  if (argc < 2) {
    const char *args[] = {argv[0], "--play-all"};
    return run_tui_comp_frames(2, const_cast<char **>(args));
  }
  return run_tui_comp_frames(argc, argv);
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_comp_tui_comp_frames_FILE_
