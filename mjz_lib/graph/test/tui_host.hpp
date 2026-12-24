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
// the interactive tui host ( the author 's a80cb75 + 6b74daa asks ) :
// the io string carries the input chunk in ( POSSIBLY EMPTY -- the
// a80cb75 words ) and the 24x80 frame out , the internal state rides
// the std :: function 's captures ( the 6b74daa ask : cause and
// effect -- the input mutates the state , the state effects the
// frame ) , the non-blocking input rides the stdin pump thread -> the
// 16k spsc ring , and since the terminal is one device ( the input
// and the output can not run in parallel ) the render goes through
// the out ring -> the stdout sink thread -- the second queue of the
// a80cb75 tail . the ring itself is suite-proven before this host
// runs ( ring_test.hpp + the tsan gate + the s97 fuzz round ) .
//
// the faces :
//   run_interactive ( app , fps )       the tty face -- termios raw ,
//                                       the live pump + sink , q-app
//                                       decided quits inside the app
//   run_piped ( app , script , settle , the capture , the step count )
//                                       the deterministic end-to-end
//                                       face -- both queues , both
//                                       threads , real pipes , the
//                                       judge 's audit path ( no tty
//                                       needed )
//   run_scripted ( app , script , ... ) the direct face -- one step
//                                       per script byte + the settle
//                                       empty steps , no threads ,
//                                       the fastest pin
//
// the app contract ( the competition round 's shape ) :
//   tui_app_t app = make_foo_app ( ) ;   // the factory returns the
//                                        // closure-carried state
//   the step  : io carries the input chunk in ( possibly empty ) ,
//               renders the frame into the same io string , answers
//               whether to keep running
//   the frame : 24 lines x 80 visible columns , CSI-clean , starts
//               with the clear-screen escape ( the round-1 audit
//               discipline )
// ------------------------------------------------------------------

#ifndef MJZ_SRC_GRAPH_TEST_tui_host_FILE_
#define MJZ_SRC_GRAPH_TEST_tui_host_FILE_

#include "../../alllib_import.hpp"
#include "spsc_ring.hpp"

#include <fcntl.h>
#include <functional>
#include <poll.h>
#include <termios.h>
#include <thread>
#include <unistd.h>

namespace mjz::graph_ns::test_ns {
namespace tui_host_ns {

using namespace mjz;

using tui_byte_ring_t = basic_atomic_spsc_ring_t<>; // the 16k seat

struct stdin_pump_t {
  tui_byte_ring_t *ring{};
  std::atomic<bool> *eof{};
  int fd{0};
  std::atomic<bool> stop{};
  std::thread thread{};

  void start() noexcept {
    thread = std::thread([this] { pump_loop(); });
  }
  void shutdown() noexcept {
    stop.store(true, std::memory_order_relaxed);
    if (thread.joinable())
      thread.join();
  }
  ~stdin_pump_t() noexcept { shutdown(); }

  void pump_loop() const noexcept {
    uint8_t buf[512];
    for (;;) {
      if (stop.load(std::memory_order_relaxed))
        return;
      pollfd pfd{fd, POLLIN, 0};
      const int ready = ::poll(&pfd, 1, 100);
      if (ready <= 0)
        continue;
      const ssize_t got = ::read(fd, buf, sizeof buf);
      if (got <= 0) {
        if (eof)
          eof->store(true);
        return;
      }
      uintlen_t off{};
      while (off < uintlen_t(got)) {
        off += ring->push(buf + off, uintlen_t(got) - off);
        if (off < uintlen_t(got))
          std::this_thread::sleep_for(std::chrono::microseconds(200));
      }
    }
  }
};

struct stdout_sink_t {
  tui_byte_ring_t *ring{};
  int fd{1};
  std::atomic<bool> stop{};
  std::thread thread{};

  void start() noexcept {
    thread = std::thread([this] { sink_loop(); });
  }
  void shutdown() noexcept {
    stop.store(true, std::memory_order_relaxed);
    if (thread.joinable())
      thread.join();
  }
  ~stdout_sink_t() noexcept { shutdown(); }

  static void write_all(int fd_, const uint8_t *buf, uintlen_t n) noexcept {
    uintlen_t off{};
    while (off < n) {
      const ssize_t wrote = ::write(fd_, buf + off, n - off);
      if (wrote <= 0)
        return;
      off += uintlen_t(wrote);
    }
  }

  void sink_loop() const noexcept {
    uint8_t buf[4096];
    for (;;) {
      const uintlen_t n = ring->pop(buf, sizeof buf);
      if (n) {
        write_all(fd, buf, n);
        continue;
      }
      if (stop.load(std::memory_order_relaxed)) {
        const uintlen_t m = ring->pop(buf, sizeof buf);
        if (m) {
          write_all(fd, buf, m);
          continue;
        }
        return;
      }
      std::this_thread::sleep_for(std::chrono::microseconds(2000));
    }
  }
};

struct tui_app_t {
  std::function<bool(std::string &io)> step{};
};

struct tui_host_t {
  tui_byte_ring_t in{};
  tui_byte_ring_t out{};
  stdin_pump_t pump{};
  stdout_sink_t sink{};
  std::atomic<bool> saw_eof{};

  // the tty face : termios raw , the live pump + sink at fps ticks .
  int run_interactive(tui_app_t &app, uintlen_t fps) noexcept {
    if (!::isatty(0))
      return 2;
    termios cooked{}, raw{};
    if (::tcgetattr(0, &cooked))
      return 3;
    raw = cooked;
    raw.c_lflag &= ~(uint32_t(ICANON) | uint32_t(ECHO));
    raw.c_cc[VMIN] = 1;
    raw.c_cc[VTIME] = 0;
    if (::tcsetattr(0, TCSANOW, &raw))
      return 3;
    pump.ring = &in;
    pump.fd = 0;
    pump.eof = &saw_eof;
    pump.start();
    sink.ring = &out;
    sink.fd = 1;
    sink.start();
    const auto tick = std::chrono::microseconds(fps ? 1000000u / fps : 50000u);
    bool running = true;
    while (running) {
      const auto wake = std::chrono::steady_clock::now() + tick;
      std::string io{};
      uint8_t buf[512];
      const uintlen_t n = in.pop(buf, sizeof buf);
      io.append(reinterpret_cast<const char *>(buf), n);
      running = bool(app.step) && app.step(io);
      uintlen_t off{};
      while (off < io.size()) {
        off += out.push(reinterpret_cast<const uint8_t *>(io.data()) + off,
                        io.size() - off);
        if (off < io.size())
          std::this_thread::sleep_for(std::chrono::microseconds(500));
      }
      std::this_thread::sleep_until(wake);
    }
    pump.shutdown();
    sink.shutdown();
    ::tcsetattr(0, TCSANOW, &cooked);
    return 0;
  }

  // the deterministic end-to-end face : both queues , both threads ,
  // real pipes -- the script bytes land on the in pipe , the frames
  // drain from the out pipe . settles on the input EOF .
  uintlen_t run_piped(tui_app_t &app, const std::string &script,
                      uintlen_t settle, std::string &capture) noexcept {
    capture.clear();
    int in_pipe[2]{};
    int out_pipe[2]{};
    if (::pipe(in_pipe))
      return uintlen_t(-1);
    if (::pipe(out_pipe)) {
      ::close(in_pipe[0]);
      ::close(in_pipe[1]);
      return uintlen_t(-1);
    }
    uintlen_t written{};
    while (written < script.size()) {
      const ssize_t n =
          ::write(in_pipe[1], script.data() + written, script.size() - written);
      if (n <= 0)
        break;
      written += uintlen_t(n);
    }
    ::close(in_pipe[1]);
    const int flags = ::fcntl(out_pipe[0], F_GETFL, 0);
    ::fcntl(out_pipe[0], F_SETFL, flags | O_NONBLOCK);
    pump.ring = &in;
    pump.fd = in_pipe[0];
    pump.eof = &saw_eof;
    pump.start();
    sink.ring = &out;
    sink.fd = out_pipe[1];
    sink.start();
    uintlen_t idle{};
    uintlen_t steps{};
    uint8_t buf[4096];
    while (idle <= settle) {
      std::string io{};
      const uintlen_t n = in.pop(buf, sizeof buf);
      io.append(reinterpret_cast<const char *>(buf), n);
      const bool had_input = n != 0;
      const bool keep = bool(app.step) && app.step(io);
      idle = had_input ? 0 : idle + 1;
      steps++;
      uintlen_t off{};
      while (off < io.size()) {
        off += out.push(reinterpret_cast<const uint8_t *>(io.data()) + off,
                        io.size() - off);
        if (off < io.size())
          std::this_thread::sleep_for(std::chrono::microseconds(500));
      }
      pollfd pfd{out_pipe[0], POLLIN, 0};
      while (::poll(&pfd, 1, 0) > 0 && (pfd.revents & POLLIN)) {
        const ssize_t got = ::read(out_pipe[0], buf, sizeof buf);
        if (got <= 0)
          break;
        capture.append(reinterpret_cast<const char *>(buf), uintlen_t(got));
      }
      if (!keep)
        break;
      std::this_thread::sleep_for(std::chrono::microseconds(500));
    }
    pump.shutdown();
    sink.shutdown();
    ::close(in_pipe[0]);
    for (;;) {
      const ssize_t got = ::read(out_pipe[0], buf, sizeof buf);
      if (got <= 0)
        break;
      capture.append(reinterpret_cast<const char *>(buf), uintlen_t(got));
    }
    ::close(out_pipe[0]);
    ::close(out_pipe[1]);
    return steps;
  }

  // the direct face : one step per script byte , then the settle
  // empty steps -- no threads , the fastest pin . the frames land in
  // frames_out back to back .
  static uintlen_t run_scripted(tui_app_t &app, const std::string &script,
                                uintlen_t settle,
                                std::string &frames_out) noexcept {
    frames_out.clear();
    uintlen_t steps{};
    for (const char c : script) {
      std::string io(1, c);
      if (!bool(app.step) || !app.step(io))
        return steps;
      frames_out += io;
      steps++;
    }
    for (uintlen_t i = 0; i < settle; ++i) {
      std::string io{};
      if (!bool(app.step) || !app.step(io))
        return steps;
      frames_out += io;
      steps++;
    }
    return steps;
  }
};

} // namespace tui_host_ns

using tui_host_ns::tui_app_t;
using tui_host_ns::tui_byte_ring_t;
using tui_host_ns::tui_host_t;

} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_tui_host_FILE_
