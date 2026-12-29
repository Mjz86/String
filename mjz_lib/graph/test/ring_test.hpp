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
// the spsc ring suite ( the a80cb75 ask : the stdin pump publishes
// into a big atomic ring -- TEST IT BEFORE U RUN ) . the faces :
//   the quiescent seats   -- the fill/drain/overflow/underflow and
//                           the boundary contracts on the 16k seat
//   the tiny + wide seats -- the % wraparound and the uint32_t unit
//   the bulk twins        -- push/pop chunks vs the deque model
//   the live-thread seat  -- the producer/consumer fifo oracle at
//                            2M units through the 16k ring
//   the interactive seat  -- the two-ring three-thread shape ( the
//                            user thread -> in ring -> the app ->
//                            out ring -> the sink thread )
// running the suite : the three-line driver includes this header and
// calls mjz::graph_ns::test_ns::run_ring_test ( ) -- 0 on pass .
// the thread seats run under -fsanitize=thread as their own gate .
// ------------------------------------------------------------------

#ifndef MJZ_SRC_GRAPH_TEST_ring_test_FILE_
#define MJZ_SRC_GRAPH_TEST_ring_test_FILE_

#include "../../alllib_import.hpp"
#include "spsc_ring.hpp"

namespace mjz::graph_ns::test_ns {
namespace ring_test_detail_ns {

using namespace mjz;

inline uint64_t ring_next(uint64_t &s) noexcept {
  s ^= s << 13;
  s ^= s >> 7;
  s ^= s << 17;
  return s;
}

// THE WIN TRAP ( the ring halt : " my win PC just waits here idel no
// load " ) : a sub-millisecond sleep_for rounds UP to the coarse
// timer tick ( ~15.6 ms on win11 unless timeBeginPeriod ran ) , so a
// 20-us poll nap costs a full tick , the sleep-poll loops crawl at a
// few hundred units a second with zero cpu load . the ladder : the
// first misses YIELD ( the peer thread runs NOW -- the scheduler ,
// never the timer ) , only the starved tail rides a coarse 1 ms
// sleep . progress everywhere , every os .
inline void ring_backoff(uintlen_t &misses) noexcept {
  if (misses < 64) {
    ++misses;
    std::this_thread::yield();
  } else {
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
  }
}

inline int run_ring_test_impl() {
  uintlen_t checks{};
  uintlen_t fails{};
  const auto seat = [&](bool ok) noexcept {
    checks++;
    if (!ok)
      fails++;
  };

  { // the quiescent seats on the 16k byte ring
    basic_atomic_spsc_ring_t<> r{};
    seat(r.is_empty());
    seat(r.size() == 0);
    seat(r.has_invariant());
    uintlen_t pushed{};
    for (uintlen_t i = 0; i < r.capacity + 7; ++i)
      pushed += r.try_push(uint8_t(i * 7 + 3));
    seat(pushed == r.capacity);
    seat(r.is_full());
    seat(!r.try_push(0));
    seat(r.size() == r.capacity);
    seat(r.has_invariant());
    uintlen_t popped{};
    uint8_t unit{};
    bool fifo = true;
    for (uintlen_t i = 0; r.try_pop(unit); ++i) {
      popped++;
      fifo = fifo && unit == uint8_t(i * 7 + 3);
    }
    seat(popped == r.capacity);
    seat(fifo);
    seat(r.is_empty());
    seat(!r.try_pop(unit));
    seat(r.has_invariant());
    // the bulk faces fill and drain the full seat at once
    std::array<uint8_t, 256> src{};
    for (uintlen_t i = 0; i < src.size(); ++i)
      src[i] = uint8_t(i);
    seat(r.push(src.data(), src.size()) == src.size());
    std::array<uint8_t, 256> dst{};
    seat(r.pop(dst.data(), dst.size()) == dst.size());
    seat(src == dst);
    seat(r.pop(dst.data(), dst.size()) == 0);
    seat(r.is_empty());
    // the partial push : the room clamp
    for (uintlen_t i = 0; i < r.capacity - 10; ++i)
      r.try_push(uint8_t(i));
    seat(r.push(src.data(), src.size()) == 10);
    seat(r.size() == r.capacity);
  }

  { // the tiny seat : the monotonic wraparound at capacity 3
    basic_atomic_spsc_ring_t<version_t{}, 3> r{};
    seat(r.capacity == 3);
    bool fifo = true;
    uint8_t unit{};
    for (uintlen_t cycle = 0; cycle < 400; ++cycle) {
      seat(r.try_push(uint8_t(cycle)));
      seat(r.try_push(uint8_t(cycle + 1)));
      seat(r.try_push(uint8_t(cycle + 2)));
      seat(r.is_full());
      seat(!r.try_push(uint8_t(cycle)));
      fifo = fifo && r.try_pop(unit) && unit == uint8_t(cycle);
      fifo = fifo && r.try_pop(unit) && unit == uint8_t(cycle + 1);
      fifo = fifo && r.try_pop(unit) && unit == uint8_t(cycle + 2);
      seat(r.is_empty());
    }
    seat(fifo);
    // the bulk wraparound : three at a time through capacity 3
    const uint8_t chunk[3] = {11, 22, 33};
    uint8_t out[3]{};
    for (uintlen_t i = 0; i < 100; ++i) {
      seat(r.push(chunk, 3) == 3);
      seat(r.pop(out, 3) == 3);
      seat(out[0] == 11 && out[1] == 22 && out[2] == 33);
    }
  }

  { // the wide seat : uint32_t units
    basic_atomic_spsc_ring_t<version_t{}, 5, uint32_t> r{};
    seat(r.capacity == 5);
    uint64_t s = 0xC0FFEE;
    std::array<uint32_t, 5> src{};
    std::array<uint32_t, 5> dst{};
    for (uintlen_t round = 0; round < 300; ++round) {
      for (auto &v : src)
        v = uint32_t(ring_next(s));
      seat(r.push(src.data(), 4 + (round & 1)) == 4 + (round & 1));
      const uintlen_t held = r.pop(dst.data(), 5);
      seat(held == 4 + (round & 1));
      seat(std::equal(dst.begin(), dst.begin() + intlen_t(held), src.begin()));
    }
    seat(r.is_empty());
  }

  { // the bulk twins : random chunk streams vs the deque model
    basic_atomic_spsc_ring_t<version_t{}, 64> r{};
    std::deque<uint8_t> model{};
    uint64_t s = 0x5EED5;
    uint8_t buf[70]{};
    uint8_t got[70]{};
    for (uintlen_t op = 0; op < 3000; ++op) {
      const uintlen_t draw = uintlen_t(ring_next(s) % 100);
      if (draw < 55) { // a push chunk ( may clamp at the room )
        const uintlen_t n = 1 + uintlen_t(ring_next(s) % 70);
        for (uintlen_t i = 0; i < n; ++i)
          buf[i] = uint8_t(ring_next(s));
        const uintlen_t room = r.capacity - r.size();
        const uintlen_t done = r.push(buf, n);
        seat(done == std::min(n, room));
        for (uintlen_t i = 0; i < done; ++i)
          model.push_back(buf[i]);
      } else { // a pop chunk ( may clamp at the held )
        const uintlen_t n = 1 + uintlen_t(ring_next(s) % 70);
        const uintlen_t held = uintlen_t(model.size());
        const uintlen_t done = r.pop(got, n);
        seat(done == std::min(n, held));
        bool fifo = true;
        for (uintlen_t i = 0; i < done; ++i) {
          fifo = fifo && got[i] == model.front();
          model.pop_front();
        }
        seat(fifo);
      }
      seat(r.size() == model.size());
      seat(r.size() <= r.capacity);
    }
    seat(r.size() == model.size());
  }

  { // the live-thread seat : the fifo oracle at 2M units
    basic_atomic_spsc_ring_t<> r{};
    constexpr uintlen_t total = 1u << 21;
    std::thread producer{[&]() noexcept {
      uint64_t bytes = 0xAB12CD34EF56;
      uint64_t sizes = 0x9911AA55CC33;
      uint8_t chunk[97]{};
      uintlen_t sent{};
      uintlen_t misses{};
      while (sent < total) {
        uintlen_t n = 1 + uintlen_t(ring_next(sizes) % sizeof chunk);
        if (total - sent < n)
          n = total - sent;
        for (uintlen_t i = 0; i < n; ++i)
          chunk[i] = uint8_t(ring_next(bytes));
        uintlen_t off{};
        while (off < n) {
          const uintlen_t done = r.push(chunk + off, n - off);
          off += done;
          if (done)
            misses = 0;
          else
            ring_backoff(misses);
        }
        sent += n;
      }
    }};
    uint64_t bytes = 0xAB12CD34EF56;
    uint64_t sizes = 0x77EE33BB11AA;
    uintlen_t received{};
    uintlen_t mismatches{};
    uintlen_t misses{};
    uint8_t chunk[131]{};
    while (received < total) {
      const uintlen_t want = 1 + uintlen_t(ring_next(sizes) % sizeof chunk);
      const uintlen_t got = r.pop(chunk, want);
      for (uintlen_t i = 0; i < got; ++i)
        mismatches += chunk[i] != uint8_t(ring_next(bytes));
      received += got;
      if (got)
        misses = 0;
      else
        ring_backoff(misses);
    }
    producer.join();
    seat(received == total);
    seat(mismatches == 0);
    seat(r.is_empty());
  }

  { // the interactive seat : the two-ring three-thread a80cb75 shape
    basic_atomic_spsc_ring_t<> in{};
    basic_atomic_spsc_ring_t<> out{};
    constexpr uintlen_t total = 1u << 18;
    std::atomic<uintlen_t> echoed{};
    std::thread user{[&]() noexcept { // the user : keys into the in ring
      uint64_t s = 0x1234ABCDEF;
      uint8_t c{};
      uintlen_t misses{};
      for (uintlen_t i = 0; i < total;) {
        c = uint8_t(ring_next(s)); // one draw per PUSHED byte : the
        while (!in.try_push(c))    // sink 's lockstep sequence stays
          ring_backoff(misses);    // exact ( a redraw after a failed
        i++;                       // push would eat a value )
        misses = 0;
      }
    }};
    std::thread sink{[&]() noexcept { // the sink : drains the out ring
      uint64_t s = 0x1234ABCDEF;
      uint8_t c{};
      uintlen_t seen{};
      uintlen_t misses{};
      while (seen < total) {
        if (!out.try_pop(c)) {
          ring_backoff(misses);
          continue;
        }
        misses = 0;
        seen++;
        echoed += c == uint8_t(uint8_t(ring_next(s)) - uint8_t(32));
      }
    }};
    uint8_t c{}; // the app : uppercases each key , routes to the out ring
    uintlen_t handled{};
    uintlen_t misses{};
    while (handled < total) {
      if (in.try_pop(c)) {
        c = uint8_t(c - 32);
        while (!out.try_push(c))
          ring_backoff(misses);
        handled++;
        misses = 0;
      } else {
        ring_backoff(misses);
      }
    }
    user.join();
    sink.join();
    seat(handled == total);
    seat(echoed == total);
    seat(in.is_empty());
    seat(out.is_empty());
  }

  std::printf("ring test : %llu checks , %llu fails\n",
              (unsigned long long)checks, (unsigned long long)fails);
  return int(fails);
}

} // namespace ring_test_detail_ns

inline int run_ring_test() { return ring_test_detail_ns::run_ring_test_impl(); }

} // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face .
// the historical run_* spellings stay ( the callers keep compiling ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_ring_test(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return run_ring_test();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_ring_test_FILE_
