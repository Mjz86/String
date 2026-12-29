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
// the s97 round of the graph fuzz campaign ( the standing
// 7fb99b5 + f0c442d ask : the functions u add r fuzz tested -- the
// a80cb75 spsc ring ) . the rounds :
//   the deque-model round  -- random push/pop chunk streams on the
//                             random-capacity seats , the fifo oracle
//                             + the room/held clamps + the
//                             conservation seats
//   the threaded round      -- the live producer/consumer fifo
//                             oracle through the 16k seat at 1<<16
//                             units per round , sizes drawn from the
//                             stream rng before the threads launch
// appended at the stream 's end , the earlier sections ' draws stay
// put .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_base_s97_spsc_ring_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_base_s97_spsc_ring_FILE_

#include "../../spsc_ring.hpp"
#include "../fuzz_common.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace mjz;

static uint64_t s97_next(uint64_t &s) noexcept {
  s ^= s << 13;
  s ^= s >> 7;
  s ^= s << 17;
  return s;
}

// THE WIN TRAP ( the ring halt : a sub-millisecond sleep_for rounds
// up to the ~15.6 ms timer tick on win11 -- the sleep-poll loops
// crawl with zero load , the whole campaign halts at this seat ) .
// the ladder : the first misses YIELD , only the starved tail rides
// a coarse 1 ms sleep . progress on every os .
static void s97_backoff(uintlen_t &misses) noexcept {
  if (misses < 64) {
    ++misses;
    std::this_thread::yield();
  } else {
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
  }
}

template <uintlen_t capacity_v> static void s97_deque_round(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  basic_atomic_spsc_ring_t<version_t{}, capacity_v> r{};
  std::deque<uint8_t> model{};
  uint8_t buf[capacity_v + 9]{};
  uint8_t got[capacity_v + 9]{};
  for (uintlen_t op = 0; op < 260; ++op) {
    if (rng() % 100 < 55) {
      const uintlen_t n = 1 + uintlen_t(rng() % (capacity_v + 8));
      for (uintlen_t i = 0; i < n; ++i)
        buf[i] = uint8_t(rng());
      const uintlen_t room = r.capacity - r.size();
      const uintlen_t done = r.push(buf, n);
      const bool ok = done == std::min(n, room);
      for (uintlen_t i = 0; i < done; ++i)
        model.push_back(buf[i]);
      if (!ok)
        fail("s97-spsc-push-clamp", st.seed);
      g_checks++;
    } else {
      const uintlen_t n = 1 + uintlen_t(rng() % (capacity_v + 8));
      const uintlen_t held = uintlen_t(model.size());
      const uintlen_t done = r.pop(got, n);
      const bool ok = done == std::min(n, held);
      bool fifo = true;
      for (uintlen_t i = 0; i < done; ++i) {
        fifo = fifo && got[i] == model.front();
        model.pop_front();
      }
      if (!ok || !fifo)
        fail("s97-spsc-pop-fifo", st.seed);
      g_checks++;
    }
    if (r.size() != model.size() || r.capacity < r.size()) {
      fail("s97-spsc-conservation", st.seed);
      g_checks++;
    }
  }
  for (;;) {
    const uintlen_t done = r.pop(got, 8);
    if (!done)
      break;
    bool fifo = true;
    for (uintlen_t i = 0; i < done; ++i) {
      fifo = fifo && !model.empty() && got[i] == model.front();
      if (!model.empty())
        model.pop_front();
    }
    if (!fifo)
      fail("s97-spsc-drain-fifo", st.seed);
    g_checks++;
  }
  if (!r.is_empty() || !model.empty())
    fail("s97-spsc-end-empty", st.seed);
  g_checks++;
}

static void s97_threaded_round(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  basic_atomic_spsc_ring_t<> r{};
  constexpr uintlen_t total = 1u << 16;
  const uint64_t byte_seed = rng();
  const uint64_t p_size_seed = rng();
  const uint64_t c_size_seed = rng();
  std::thread producer{[&]() noexcept {
    uint64_t bytes = byte_seed | 1;
    uint64_t sizes = p_size_seed | 1;
    uint8_t chunk[93]{};
    uintlen_t sent{};
    uintlen_t misses{};
    while (sent < total) {
      uintlen_t n = 1 + uintlen_t(s97_next(sizes) % sizeof chunk);
      if (total - sent < n)
        n = total - sent;
      for (uintlen_t i = 0; i < n; ++i)
        chunk[i] = uint8_t(s97_next(bytes));
      uintlen_t off{};
      while (off < n) {
        const uintlen_t done = r.push(chunk + off, n - off);
        off += done;
        if (done)
          misses = 0;
        else
          s97_backoff(misses);
      }
      sent += n;
    }
  }};
  uint64_t bytes = byte_seed | 1;
  uint64_t sizes = c_size_seed | 1;
  uintlen_t received{};
  uintlen_t mismatches{};
  uintlen_t misses{};
  uint8_t chunk[131]{};
  while (received < total) {
    const uintlen_t want = 1 + uintlen_t(s97_next(sizes) % sizeof chunk);
    const uintlen_t got = r.pop(chunk, want);
    for (uintlen_t i = 0; i < got; ++i)
      mismatches += chunk[i] != uint8_t(s97_next(bytes));
    received += got;
    if (got)
      misses = 0;
    else
      s97_backoff(misses);
  }
  producer.join();
  if (received != total || mismatches || !r.is_empty())
    fail("s97-spsc-threaded-fifo", st.seed);
  g_checks++;
}

static void s97_spsc_ring(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  std::printf("  [s97]\n");
  {
    // the random-capacity seat table + the deque-model rounds
    for (uintlen_t round = 0; round < 4; ++round) {
      switch (rng() % 5) {
      case 0:
        s97_deque_round<3>(st);
        break;
      case 1:
        s97_deque_round<16>(st);
        break;
      case 2:
        s97_deque_round<64>(st);
        break;
      case 3:
        s97_deque_round<1024>(st);
        break;
      default:
        s97_deque_round<16384>(st);
        break;
      }
    }
    for (uintlen_t round = 0; round < 2; ++round)
      s97_threaded_round(st);
  }
}

} // namespace fuzz_ns
} // namespace graph_fuzz_detail_ns
} // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : a TU per fuzz
// file , every main = int run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv)
// with _ being / . the cmake wrapper ( the generated tus/<slug>.cpp )
// calls this face ; the driver rides fuzz_seat_main.hpp . the
// monolith graph_fuzz.hpp keeps the byte-identical campaign .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_fuzz_base_s97_spsc_ring(int argc, char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s97_spsc_ring",
      [](fn::fuzz_state_t &st) { fn::s97_spsc_ring(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_fuzz_base_s97_spsc_ring_FILE_
