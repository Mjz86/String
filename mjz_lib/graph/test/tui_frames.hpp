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

// ------------------------------------------------------------------
// tui_frames.hpp : the TUI gallery of the sixteen TUI-round projects
// ( the 9403fa9 ask : the contextless agents' 16 TUI projects over the
// graph + opt families ) . every project's usage header carries a
// deterministic frame renderer -- tui_<name>_frame ( frame , out ) -- a
// pure function answering EXACTLY 24 lines of 80 visible columns ; this
// header is the playable face over them .
//
// the command line ( the driver pattern : the three-line .cpp wrapper ,
// the absolute include , NO -I flags , call run_tui_frames ) :
//   --list                 the sixteen names
//   --frame <name> <n>     one frame ( the capture / CI face )
//   --play <name> [fps]    the frames cycling at fps ( default 8 ) ,
//                          forever or until the argument cap
//   --play-all [cap]       every project 's frame 0 , then 1 , ... the
//                          whole gallery one round ( default cap 16 )
//   ( no args )            the interactive gallery : termios raw , the
//                          arrows walk the projects , n / p step the
//                          frame , q quits ; a non-tty stdin falls
//                          back to --play-all so the CI faces never
//                          block .
// ------------------------------------------------------------------
#ifndef MJZ_SRC_GRAPH_TEST_tui_frames_FILE_
#define MJZ_SRC_GRAPH_TEST_tui_frames_FILE_
#include "graph_users.hpp"

#include <termios.h>
#include <unistd.h>

namespace mjz::graph_ns::test_ns {
namespace tui_frames_ns {

struct frame_face_t {
  const char *name;
  uintlen_t frame_count;
  void (*render)(uintlen_t, std::string &);
};

// the sixteen ( the renderers live in their usage headers )
inline const frame_face_t faces[] = {
    {"mazeguard", 14, &tui_mazeguard_frame},
    {"evacmap", 10, &tui_evacmap_frame},
    {"gridfault", 10, &tui_gridfault_frame},
    {"streetfair", 12, &tui_streetfair_frame},
    {"metroload", 8, &tui_metroload_frame},
    {"genomes", 11, &tui_genomes_frame},
    {"watchtower", 12, &tui_watchtower_frame},
    {"shaderjit", 9, &tui_shaderjit_frame},
    {"marquee", 14, &tui_marquee_frame},
    {"copydesk", 14, &tui_copydesk_frame},
    {"baggage", 11, &tui_baggage_frame},
    {"vendomat", 10, &tui_vendomat_frame},
    {"coldsnap", 8, &tui_coldsnap_frame},
    {"stockzone", 10, &tui_stockzone_frame},
    {"liftcab", 9, &tui_liftcab_frame},
    {"conveyor", 10, &tui_conveyor_frame},
};

inline const frame_face_t *face_of(const char *name) {
  for (const auto &f : faces)
    if (!std::strcmp(f.name, name))
      return &f;
  return nullptr;
}

inline void show_frame(const frame_face_t &f, uintlen_t frame) {
  std::string out{};
  f.render(frame % f.frame_count, out);
  std::fwrite(out.data(), 1, out.size(), stdout);
  std::fflush(stdout);
}

inline void play_ms(int ms) {
  timespec ts{time_t(ms / 1000), long(ms % 1000) * 1000000L};
  nanosleep(&ts, nullptr);
}

inline int run_tui_frames_impl(int argc, char **argv) {
  const uintlen_t face_count = uintlen_t(sizeof(faces) / sizeof(faces[0]));
  if (argc >= 2 && !std::strcmp(argv[1], "--list")) {
    for (const auto &f : faces)
      std::printf("%-12s %2llu frames\n", f.name,
                  (unsigned long long)f.frame_count);
    return 0;
  }
  if (argc >= 4 && !std::strcmp(argv[1], "--frame")) {
    const frame_face_t *f = face_of(argv[2]);
    if (!f) {
      std::printf("tui frames : unknown project '%s' ( try --list )\n",
                  argv[2]);
      return 2;
    }
    unsigned long long parsed = 0;
    if (1 != std::sscanf(argv[3], "%llu", &parsed)) {
      std::printf("tui frames : bad frame number '%s'\n", argv[3]);
      return 2;
    }
    show_frame(*f, uintlen_t(parsed));
    return 0;
  }
  if (argc >= 3 && !std::strcmp(argv[1], "--play")) {
    const frame_face_t *f = face_of(argv[2]);
    if (!f) {
      std::printf("tui frames : unknown project '%s' ( try --list )\n",
                  argv[2]);
      return 2;
    }
    const int fps = (argc >= 4) ? std::atoi(argv[3]) : 8;
    const int ms = fps > 0 ? 1000 / fps : 125;
    for (uintlen_t frame = 0;; ++frame) {
      std::printf("\x1b[2J\x1b[H");
      show_frame(*f, frame);
      play_ms(ms);
    }
  }
  if (argc >= 2 && !std::strcmp(argv[1], "--play-all")) {
    const uintlen_t cap =
        (argc >= 3) ? uintlen_t(std::atoi(argv[2])) : uintlen_t(16);
    for (uintlen_t frame = 0; frame < cap; ++frame)
      for (const auto &f : faces) {
        std::printf("\x1b[2J\x1b[H");
        show_frame(f, frame);
        play_ms(120);
      }
    return 0;
  }
  // the interactive gallery ( the previous showcase 's shape : termios
  // raw + the escape codes , no ncurses ) -- a non-tty stdin falls
  // back to --play-all so nothing blocks in CI .
  if (!isatty(0)) {
    char fallback[] = "--play-all";
    char *args[] = {argv[0], fallback, nullptr};
    return run_tui_frames_impl(2, args);
  }
  termios cooked{}, raw{};
  tcgetattr(0, &cooked);
  raw = cooked;
  raw.c_lflag &= ~(uint32_t(ICANON) | uint32_t(ECHO));
  raw.c_cc[VMIN] = 1;
  raw.c_cc[VTIME] = 0;
  tcsetattr(0, TCSANOW, &raw);
  uintlen_t face_i = 0;
  uintlen_t frame = 0;
  int quit = 0;
  while (!quit) {
    std::printf("\x1b[2J\x1b[H");
    const frame_face_t &f = faces[face_i];
    std::string out{};
    f.render(frame % f.frame_count, out);
    std::string banner{};
    banner += "\x1b[7m TUI GALLERY : ";
    banner += f.name;
    banner += " -- frame ";
    banner += std::to_string(frame % f.frame_count);
    banner += " / ";
    banner += std::to_string(f.frame_count);
    banner += " , project ";
    banner += std::to_string(face_i + 1);
    banner += " / ";
    banner += std::to_string(face_count);
    banner += " \x1b[0m n/p frame , left/right project , q quit ";
    std::fwrite(out.data(), 1, out.size(), stdout);
    std::printf("%s\n", banner.c_str());
    std::fflush(stdout);
    char key = 0;
    if (1 == read(0, &key, 1)) {
      if (key == 'q')
        quit = 1;
      else if (key == 'n')
        ++frame;
      else if (key == 'p' && frame)
        --frame;
      else if (key == '\x1b') {
        char seq[2]{};
        if (read(0, seq, 2) == 2 && seq[0] == '[') {
          if (seq[1] == 'C') {
            face_i = (face_i + 1) % face_count;
            frame = 0;
          } else if (seq[1] == 'D' && face_i) {
            --face_i;
            frame = 0;
          }
        }
      }
    } else {
      quit = 1;
    }
  }
  tcsetattr(0, TCSANOW, &cooked);
  return 0;
}

} // namespace tui_frames_ns

// returns nonzero only on a bad command line ( the gallery itself runs
// until the user quits -- the --frame / --play-all faces are the CI
// smoke ) .
inline int run_tui_frames(int argc, char **argv) {
  return tui_frames_ns::run_tui_frames_impl(argc, argv);
}

} // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face .
// the historical run_* spellings stay ( the callers keep compiling ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_tui_frames(int argc, char **argv) {
  return run_tui_frames(argc, argv);
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_tui_frames_FILE_
